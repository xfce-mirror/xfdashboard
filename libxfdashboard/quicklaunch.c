/*
 * quicklaunch: Quicklaunch box
 *
 * Copyright 2012-2026 Stephan Haller <nomad@froevel.de>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston,
 * MA 02110-1301, USA.
 *
 *
 */

/**
 * SECTION:quicklaunch
 * @short_description: Quicklaunch box
 * @include: libxfdashboard/libxfdashboard.h
 *
 * The #XfdashboardQuicklaunch actor is an actor showing application buttons
 * for application marked as favourite or are running but not a favourite. The
 * list of applications marked as favourite is retrieved from the property
 * #XfdashboardSettings:favourites.
 *
 * This actor allows to reorder the favourites by drag-and-drop operation and by
 * action signals (key bindings) as well as to add and remove favourites, and
 * saves all changes at the property #XfdashboardSettings:favourites.
 *
 * A #XfdashboardQuicklaunch is usually created in the layout definition of a
 * theme but it can also be created with the xfdashboard_quicklaunch_new()
 * function family.
 */


#include <libxfdashboard/quicklaunch.h>

#include <glib/gi18n-lib.h>
#include <math.h>
#include <gtk/gtk.h>
#include <gio/gdesktopappinfo.h>

#include <libxfdashboard/application-button.h>
#include <libxfdashboard/core.h>
#include <libxfdashboard/desktop-app-info.h>
#include <libxfdashboard/drag-action.h>
#include <libxfdashboard/drop-action.h>
#include <libxfdashboard/enums.h>
#include <libxfdashboard/marshal.h>
#include <libxfdashboard/popup-action.h>
#include <libxfdashboard/popup-menu-item-label.h>
#include <libxfdashboard/popup-menu-item-separator.h>
#include <libxfdashboard/settings.h>
#include <libxfdashboard/tooltip-action.h>
#include <libxfdashboard/utils.h>
#include <libxfdashboard/view-embeddable.h>
#include <libxfdashboard/debug.h>


/* Forward declarations */
static void _xfdashboard_quicklaunch_update_property_from_icons(XfdashboardQuicklaunch *self);
static GtkWidget* _xfdashboard_quicklaunch_create_dynamic_widget(XfdashboardQuicklaunch *self, GAppInfo *inAppInfo);
static GtkWidget* _xfdashboard_quicklaunch_create_favourite_widget(XfdashboardQuicklaunch *self, GAppInfo *inAppInfo);


/* Define this class in GObject system */
static void _xfdashboard_quicklaunch_focusable_iface_init(XfdashboardFocusableInterface *iface);

struct _XfdashboardQuicklaunchPrivate
{
	/* Properties related */
	gchar							**favourites;

	gint							unscaledIconSize;
	gint							spacing;
	GtkOrientation					orientation;

	gboolean						appsButtonEnabled;
	XfdashboardViewEmbeddable		*appsButtonViewEmbedder;
	gchar							*applicationsViewID;
	gchar							*windowsViewID;
	gchar							*searchViewID;

	gchar							*searchContextID;

	/* Instance related */
	GBinding						*settingsFavouritesBinding;

	GtkWidget						*appsButton;
	guint							appsButtonActiveViewChangedID;

	GtkWidget						*trashButton;

	guint							dragMode;
	GtkWidget						*dragPreviewIcon;

	GtkWidget						*separatorFavouritesToDynamic;

	XfdashboardApplicationDatabase	*appDB;
	XfdashboardApplicationTracker	*appTracker;

	XfdashboardSearchContext		*searchContext;

	XfdashboardSettings				*settings;
};

G_DEFINE_TYPE_WITH_CODE(XfdashboardQuicklaunch,
						xfdashboard_quicklaunch,
						XFDASHBOARD_TYPE_ACTOR,
						G_ADD_PRIVATE(XfdashboardQuicklaunch)
						G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_FOCUSABLE, _xfdashboard_quicklaunch_focusable_iface_init))


/* Properties */
enum
{
	PROP_0,

	PROP_FAVOURITES,
	PROP_UNSCALED_ICON_SIZE,
	PROP_SPACING,
	PROP_ORIENTATION,

	PROP_SHOW_APPS_ENABLED,
	PROP_SHOW_APPS_VIEW_EMBEDDER,
	PROP_APPLICATIONS_VIEW_ID,
	PROP_WINDOWS_VIEW_ID,
	PROP_SEARCH_VIEW_ID,
	PROP_SEARCH_CONTEXT_ID,

	PROP_LAST
};

static GParamSpec* XfdashboardQuicklaunchProperties[PROP_LAST]={ 0, };

/* Signals */
enum
{
	SIGNAL_FAVOURITE_ADDED,
	SIGNAL_FAVOURITE_REMOVED,

	ACTION_SELECTION_ADD_FAVOURITE,
	ACTION_SELECTION_REMOVE_FAVOURITE,
	ACTION_FAVOURITE_REORDER_LEFT,
	ACTION_FAVOURITE_REORDER_RIGHT,
	ACTION_FAVOURITE_REORDER_UP,
	ACTION_FAVOURITE_REORDER_DOWN,


	SIGNAL_LAST
};

static guint XfdashboardQuicklaunchSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

#define DEFAULT_SCALE_MIN			0.1
#define DEFAULT_SCALE_MAX			1.0
#define DEFAULT_SCALE_STEP			0.1

/* Drag modes used when drag-and-drop is active */
enum
{
	DRAG_MODE_NONE,
	DRAG_MODE_CREATE,
	DRAG_MODE_MOVE_EXISTING
};

/* Check if child of this quicklaunch is being dragged in an active drag action
 * and drag mode is 'move-existing' as this would require to skip this widget
 * at all layout and display operation (layout, size requests, size allocation,
 * etc.).
 */
static gboolean _xfdashboard_quicklaunch_child_is_dragged(XfdashboardQuicklaunch *self,
															GtkWidget *inChild)
{
	XfdashboardQuicklaunchPrivate	*priv;
	gboolean						isDragged;

	g_return_val_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self), FALSE);
	g_return_val_if_fail(GTK_IS_WIDGET(inChild), FALSE);
	g_return_val_if_fail(gtk_widget_get_parent(inChild)==GTK_WIDGET(self), FALSE);

	priv=self->priv;

	/* If drag mode is not 'move-existing' do not need to check for drag state
	 * of widget as it is unnecessary.
	 */
	if(priv->dragMode!=DRAG_MODE_MOVE_EXISTING) return(FALSE);

	/* Drag mode is 'move-existing' so check CSS class of widget for the
	 * CSS class "dragged" which is set by drag action if this widget is
	 * the one where the drag began.
	 */
	isDragged=FALSE;
	if(XFDASHBOARD_IS_STYLABLE(inChild))
	{
		isDragged=xfdashboard_stylable_has_class(XFDASHBOARD_STYLABLE(inChild), "dragged");
	}

	/* Return drag state of widget */
	return(isDragged);
}

/* Determine if show application should and can be shown */
static gboolean _xfdashboard_quicklaunch_should_show_apps_visible(XfdashboardQuicklaunch *self)
{
	XfdashboardQuicklaunchPrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self), FALSE);

	priv=self->priv;

	/* If trash button is visible, then applications button cannot be visible */
	if(priv->trashButton && gtk_widget_get_visible(priv->trashButton)) return(FALSE);

	/* If show applications button is not enabled, then it cannot be visible */
	if(!priv->appsButtonEnabled) return(FALSE);

	/* If no view embedder is set for show applications button, then it cannot
	 * be visible.
	 */
	if(!priv->appsButtonViewEmbedder) return(FALSE);

	/* If we get here, all check are passed successfully, so it can be visible */
	return(TRUE);
}

/* Get GtkWidget for desktop application information */
static GtkWidget* _xfdashboard_quicklaunch_get_widget_for_appinfo(XfdashboardQuicklaunch *self,
																	GAppInfo *inAppInfo)
{
	XfdashboardQuicklaunchPrivate	*priv;
	GtkWidget						*child;
	GtkWidget						*foundChild;
	GAppInfo						*desktopAppInfo;
	GFile							*desktopFile;

	g_return_val_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self), NULL);
	g_return_val_if_fail(G_IS_APP_INFO(inAppInfo), NULL);

	priv=self->priv;

	/* If requested application information does not contain a desktop file
	 * (means it must derive from XfdashboardDesktopAppInfo) then assume
	 * no widget exists for it.
	 */
	if(!XFDASHBOARD_IS_DESKTOP_APP_INFO(inAppInfo))
	{
		XFDASHBOARD_DEBUG(self, ACTOR,
							"%s is derived from %s but not derived %s",
							G_OBJECT_TYPE_NAME(inAppInfo),
							g_type_name(G_TYPE_APP_INFO),
							g_type_name(XFDASHBOARD_TYPE_DESKTOP_APP_INFO));
		return(NULL);
	}

	/* Check if application information is valid and provides a desktop file */
	desktopFile=xfdashboard_desktop_app_info_get_file(XFDASHBOARD_DESKTOP_APP_INFO(inAppInfo));
	if(!desktopFile)
	{
		g_critical("Could not check for duplicates for invalid %s object so assume no widget exists",
					G_OBJECT_TYPE_NAME(inAppInfo));
		return(NULL);
	}

	/* Iterate through widgets and check each application button if it
	 * provides the requested desktop file of application information.
	 */
	foundChild=NULL;
	for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child && !foundChild; child=gtk_widget_get_next_sibling(child))
	{
		/* Only check application buttons */
 		if(!XFDASHBOARD_IS_APPLICATION_BUTTON(child)) continue;

		/* Do not check preview icon for drag if available */
		if(priv->dragPreviewIcon && child==priv->dragPreviewIcon) continue;

		/* Check if application button provides requested desktop file */
		desktopAppInfo=xfdashboard_application_button_get_app_info(XFDASHBOARD_APPLICATION_BUTTON(child));
		if(desktopAppInfo &&
			g_app_info_equal(desktopAppInfo, inAppInfo))
		{
			/* Found widget */
			foundChild=child;
		}
	}

	/* Return found child or NULL */
	return(foundChild);
}

/* Check for duplicate application buttons */
static gboolean _xfdashboard_quicklaunch_has_favourite_appinfo(XfdashboardQuicklaunch *self, GAppInfo *inAppInfo)
{
	XfdashboardQuicklaunchPrivate	*priv;
	guint							i;
	GFile							*desktopFile;

	g_return_val_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self), TRUE);
	g_return_val_if_fail(G_IS_APP_INFO(inAppInfo), TRUE);

	priv=self->priv;

	/* If requested application information does not contain a desktop file
	 * (means it must derive from XfdashboardDesktopAppInfo) then assume
	 * it exists already.
	 */
	if(!XFDASHBOARD_IS_DESKTOP_APP_INFO(inAppInfo))
	{
		XFDASHBOARD_DEBUG(self, ACTOR,
							"%s is derived from %s but not derived %s",
							G_OBJECT_TYPE_NAME(inAppInfo),
							g_type_name(G_TYPE_APP_INFO),
							g_type_name(XFDASHBOARD_TYPE_DESKTOP_APP_INFO));
		return(TRUE);
	}

	/* Check if application information is valid and provides a desktop file */
	desktopFile=xfdashboard_desktop_app_info_get_file(XFDASHBOARD_DESKTOP_APP_INFO(inAppInfo));
	if(!desktopFile)
	{
		g_critical("Could not check for duplicates for invalid %s object so assume it exists",
					G_OBJECT_TYPE_NAME(inAppInfo));
		return(TRUE);
	}

	/* Iterate through favourites and check if already a favourite for
	 * requested desktop file exists.
	 */
	for(i=0; i<g_strv_length(priv->favourites); i++)
	{
		gchar						*value;
		GAppInfo					*valueAppInfo;

		valueAppInfo=NULL;

		/* Get favourite value and the string it contains */
		value=priv->favourites[i];
		if(value)
		{
			/* Get application information for string */
			if(g_path_is_absolute(value))
			{
				valueAppInfo=xfdashboard_desktop_app_info_new_from_path(value);
			}
				else
				{
					valueAppInfo=xfdashboard_application_database_lookup_desktop_id(priv->appDB, value);
				}
		}

		/* Check if favourite value matches application information */
		if(valueAppInfo &&
			g_app_info_equal(valueAppInfo, inAppInfo))
		{

			/* Release allocated resources */
			if(valueAppInfo) g_object_unref(valueAppInfo);

			return(TRUE);
		}

		/* Release allocated resources */
		if(valueAppInfo) g_object_unref(valueAppInfo);
	}

	/* If we get here then this quicklaunch does not have any item
	 * which matches the requested application information so return FALSE.
	 */
	return(FALSE);
}

/* An application icon (favourite or dynamic) in quicklaunch was clicked */
static void _xfdashboard_quicklaunch_on_application_button_clicked(XfdashboardQuicklaunch *self, gpointer inUserData)
{
	XfdashboardQuicklaunchPrivate			*priv;
	XfdashboardApplicationButton			*button;
	gboolean								launchNewInstance;
	XfdashboardNotification					*notification;
	XfdashboardImageInfo					*icon;

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));
	g_return_if_fail(XFDASHBOARD_IS_APPLICATION_BUTTON(inUserData));

	priv=self->priv;
	button=XFDASHBOARD_APPLICATION_BUTTON(inUserData);

	/* If user wants to activate the last active windows for a running instance
	 * of application whose button was clicked, then check if a window exists
	 * and activate it. Otherwise launch a new instance.
	 */
	launchNewInstance=xfdashboard_settings_get_always_launch_new_instance(priv->settings);
	if(!launchNewInstance)
	{
		GAppInfo							*appInfo;
		const GList							*windows;
		XfdashboardWindowTrackerWindow		*lastActiveWindow;
		XfdashboardWindowTrackerWorkspace	*lastActiveWorkspace;

		/* Get application information of application button */
		appInfo=xfdashboard_application_button_get_app_info(button);
		if(!appInfo)
		{
			/* Send notification about failure */
			notification=xfdashboard_notification_new();

			icon=xfdashboard_image_info_new_from_icon_name("dialog-error");
			xfdashboard_notification_set_icon(notification, icon);
			xfdashboard_image_info_unref(icon);

			xfdashboard_notification_set_subject_va(notification,
													"Launching application '%s' failed",
													xfdashboard_application_button_get_display_name(button));
			xfdashboard_notification_set_message(notification,
													_("No information available"));

			xfdashboard_notification_send(notification);
			g_object_unref(notification);

			/* Print failure */
			g_warning("Launching application '%s' failed: %s",
						xfdashboard_application_button_get_display_name(button),
						"No information available");

			return;
		}

		/* Get list of windows for application */
		windows=xfdashboard_application_tracker_get_window_list_by_app_info(priv->appTracker, appInfo);
		if(windows)
		{
			/* Get last active window for application which is the first one in
			 * list of windows of application.
			 */
			lastActiveWindow=XFDASHBOARD_WINDOW_TRACKER_WINDOW(windows->data);

			/* If last active window for application is available, wwitch to
			 * the workspace where it is placed on and activate it.
			 */
			if(lastActiveWindow)
			{
				/* Switch to workspace where window is placed on */
				lastActiveWorkspace=xfdashboard_window_tracker_window_get_workspace(lastActiveWindow);
				xfdashboard_window_tracker_workspace_activate(lastActiveWorkspace);

				/* Activate window */
				xfdashboard_window_tracker_window_activate(lastActiveWindow);

				/* Activating last active window of application seems to be
				 * successfully, so request core to quit.
				 */
				xfdashboard_core_quit(NULL);

				return;
			}
		}

		/* If we get here we found the application but no active window, so
		 * check if application is running. If it is running, it will display a
		 * warning message as notification and return from this function. If it
		 * is not running, continue to start a new instance.
		 */
		if(xfdashboard_application_tracker_is_running_by_app_info(priv->appTracker, appInfo))
		{
			/* Send notification about failure */
			notification=xfdashboard_notification_new();

			icon=xfdashboard_image_info_new_from_icon_name("dialog-error");
			xfdashboard_notification_set_icon(notification, icon);
			xfdashboard_image_info_unref(icon);

			xfdashboard_notification_set_subject_va(notification,
													"Launching application '%s' failed",
													xfdashboard_application_button_get_display_name(button));
			xfdashboard_notification_set_message(notification,
													_("No windows to activate for application"));

			xfdashboard_notification_send(notification);
			g_object_unref(notification);

			/* Print failure */
			g_warning("Launching application '%s' failed: %s",
						xfdashboard_application_button_get_display_name(button),
						"No windows to activate for application");

			return;
		}
	}

	/* Launch a new instance of application whose button was clicked */
	if(xfdashboard_application_button_execute(button, NULL))
	{
		/* Launching application seems to be successfully, so request core to
		 * quit.
		 */
		xfdashboard_core_quit(NULL);

		return;
	}
}

/* User selected to open a new window or to launch that application at pop-up menu */
static void _xfdashboard_quicklaunch_on_favourite_popup_menu_item_launch(XfdashboardPopupMenuItem *inMenuItem,
																			gpointer inUserData)
{
	GAppInfo							*appInfo;
	XfdashboardApplicationTracker		*appTracker;
	XfdashboardImageInfo				*icon;
	XfdashboardNotification				*notification;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM(inMenuItem));
	g_return_if_fail(G_IS_APP_INFO(inUserData));

	appInfo=G_APP_INFO(inUserData);

	/* Check if we should launch that application or to open a new window */
	appTracker=xfdashboard_core_get_application_tracker();
	if(!xfdashboard_application_tracker_is_running_by_app_info(appTracker, appInfo))
	{
		GAppLaunchContext			*context;
		GError						*error;

		/* Create context to start application at */
		context=xfdashboard_create_app_context(NULL);

		/* Try to launch application */
		error=NULL;
		if(!g_app_info_launch(appInfo, NULL, context, &error))
		{
			/* Send notification about failed application launch */
			notification=xfdashboard_notification_new();
			xfdashboard_notification_set_subject_va(notification,
													_("Launching application '%s' failed"),
													g_app_info_get_display_name(appInfo));
			xfdashboard_notification_set_message(notification,
													(error && error->message) ? error->message : _("Unknown error"));

			icon=xfdashboard_image_info_new_from_gicon(g_app_info_get_icon(appInfo));
			xfdashboard_notification_set_icon(notification, icon);
			xfdashboard_image_info_unref(icon);

			xfdashboard_notification_send(notification);
			g_object_unref(notification);

			/* Show warning */
			g_warning("Launching application '%s' failed: %s",
						g_app_info_get_display_name(appInfo),
						error ? error->message : "Unknown error");
			if(error) g_error_free(error);
		}
			else
			{
				/* Send notification about successful application launch */
				notification=xfdashboard_notification_new();
				xfdashboard_notification_set_subject_va(notification,
														_("Application '%s' launched"),
														g_app_info_get_display_name(appInfo));

				icon=xfdashboard_image_info_new_from_gicon(g_app_info_get_icon(appInfo));
				xfdashboard_notification_set_icon(notification, icon);
				xfdashboard_image_info_unref(icon);

				xfdashboard_notification_send(notification);
				g_object_unref(notification);

				/* Emit signal for successful application launch */
				g_signal_emit_by_name(xfdashboard_core_get_default(), "application-launched", appInfo);

				/* Request core to quit */
				xfdashboard_core_quit(NULL);
			}

		/* Release allocated resources */
		g_object_unref(context);
	}

	/* Release allocated resources */
	g_object_unref(appTracker);
}

/* User selected to remove application from favourites via pop-up menu */
static void _xfdashboard_quicklaunch_on_favourite_popup_menu_item_remove_from_favourite(XfdashboardPopupMenuItem *inMenuItem,
																						gpointer inUserData)
{
	XfdashboardQuicklaunch				*self;
	XfdashboardQuicklaunchPrivate		*priv;
	XfdashboardApplicationButton		*appButton;
	GAppInfo							*appInfo;
	GtkWidget							*menuSource;
	XfdashboardNotification				*notification;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM(inMenuItem));
	g_return_if_fail(XFDASHBOARD_IS_APPLICATION_BUTTON(inUserData));

	appButton=XFDASHBOARD_APPLICATION_BUTTON(inUserData);

	/* Find quicklaunch from source of pop-up menu */
	menuSource=xfdashboard_popup_menu_item_get_source(inMenuItem);
	if(!menuSource || !XFDASHBOARD_IS_QUICKLAUNCH(menuSource))
	{
		g_critical("Cannot find quicklaunch for application button.");
		return;
	}

	self=XFDASHBOARD_QUICKLAUNCH(menuSource);
	priv=self->priv;

	/* Send notification about removal of favourite icon */
	notification=xfdashboard_notification_new();
	xfdashboard_notification_set_subject_va(notification,
											_("Favourite '%s' removed"),
											xfdashboard_application_button_get_display_name(appButton));
	xfdashboard_notification_set_icon(notification, xfdashboard_label_get_icon(XFDASHBOARD_LABEL(appButton)));
	xfdashboard_notification_send(notification);
	g_object_unref(notification);

	/* Emit signal and re-add removed favourite application button as
	 * dynamically added application button for non-favourites apps when it is
	 * still running.
	 */
	appInfo=xfdashboard_application_button_get_app_info(appButton);
	if(appInfo)
	{
		/* Emit signal */
		g_signal_emit(self, XfdashboardQuicklaunchSignals[SIGNAL_FAVOURITE_REMOVED], 0, appInfo);

		/* Re-add removed favourite as dynamically added application button
		 * for non-favourites apps when it is still running.
		 */
		if(xfdashboard_application_tracker_is_running_by_app_info(priv->appTracker, appInfo))
		{
			GtkWidget					*newAppButton;

			newAppButton=_xfdashboard_quicklaunch_create_dynamic_widget(self, appInfo);
			gtk_widget_set_visible(newAppButton, TRUE);
			xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), newAppButton);
		}
	}

	/* Destroy favourite icon before updating property */
	gtk_widget_unparent(GTK_WIDGET(appButton));

	/* Update favourites from icon order */
	_xfdashboard_quicklaunch_update_property_from_icons(self);
}

/* User selected to add application to favourites via pop-up menu */
static void _xfdashboard_quicklaunch_on_favourite_popup_menu_item_add_to_favourite(XfdashboardPopupMenuItem *inMenuItem,
																					gpointer inUserData)
{
	XfdashboardQuicklaunch				*self;
	XfdashboardQuicklaunchPrivate		*priv;
	XfdashboardApplicationButton		*appButton;
	GAppInfo							*appInfo;
	GtkWidget							*menuSource;
	XfdashboardNotification				*notification;
	XfdashboardImageInfo				*icon;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM(inMenuItem));
	g_return_if_fail(XFDASHBOARD_IS_APPLICATION_BUTTON(inUserData));

	appButton=XFDASHBOARD_APPLICATION_BUTTON(inUserData);

	/* Find quicklaunch from source of pop-up menu */
	menuSource=xfdashboard_popup_menu_item_get_source(inMenuItem);
	if(!menuSource || !XFDASHBOARD_IS_QUICKLAUNCH(menuSource))
	{
		g_critical("Cannot find quicklaunch for application button.");
		return;
	}

	self=XFDASHBOARD_QUICKLAUNCH(menuSource);
	priv=self->priv;

	/* Check if application button provides all information needed to add
	 * favourite and also check for duplicates.
	 */
	appInfo=xfdashboard_application_button_get_app_info(XFDASHBOARD_APPLICATION_BUTTON(appButton));
	if(appInfo &&
		!_xfdashboard_quicklaunch_has_favourite_appinfo(self, appInfo))
	{
		GtkWidget						*favouriteActor;

		/* If a widget for current selection to add to favourites already
		 * exists, destroy and remove it regardless if it is a widget, a
		 * favourite app or dynamic non-favourite app. It will be re-added.
		 */
		favouriteActor=_xfdashboard_quicklaunch_get_widget_for_appinfo(self, appInfo);
		if(favouriteActor)
		{
			/* Remove existing widget from this quicklaunch */
			gtk_widget_unparent(favouriteActor);
		}

		/* Now (re-)add current selection to favourites but hidden as it will
		 * become visible and properly set up when the update function
		 *  _xfdashboard_quicklaunch_update_property_from_icons is called.
		 */
		favouriteActor=xfdashboard_application_button_new_from_app_info(appInfo);
		gtk_widget_set_visible(favouriteActor, FALSE);
		xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(favouriteActor), "favourite-app");
		xfdashboard_actor_insert_child_before(XFDASHBOARD_ACTOR(self), favouriteActor, priv->separatorFavouritesToDynamic);

		/* Update favourites from icon order */
		_xfdashboard_quicklaunch_update_property_from_icons(self);

		/* Send notification about newly added favourite icon */
		notification=xfdashboard_notification_new();
		xfdashboard_notification_set_subject_va(notification,
												_("Favourite '%s' added"),
												g_app_info_get_display_name(appInfo));

		icon=xfdashboard_image_info_new_from_gicon(g_app_info_get_icon(appInfo));
		xfdashboard_notification_set_icon(notification, icon);
		xfdashboard_image_info_unref(icon);

		xfdashboard_notification_send(notification);
		g_object_unref(notification);

		/* Notify about new favourite */
		g_signal_emit(self, XfdashboardQuicklaunchSignals[SIGNAL_FAVOURITE_ADDED], 0, appInfo);
	}
}

/* A pop-up menu for an application icon (favourite) in quicklaunch will be
 * shown.
 */
static gboolean _xfdashboard_quicklaunch_on_favourite_popup_menu(XfdashboardQuicklaunch *self,
																	XfdashboardPopupMenu *inMenu,
																	gpointer inUserData)
{
	XfdashboardQuicklaunchPrivate				*priv;
	XfdashboardPopupAction						*action;
	XfdashboardApplicationButton				*appButton;
	GAppInfo									*appInfo;
	XfdashboardImageInfo						*imageInfo;
	GtkWidget									*menuItem;

	g_return_val_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_POPUP_MENU(inMenu), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_POPUP_ACTION(inUserData), FALSE);

	priv=self->priv;
	action=XFDASHBOARD_POPUP_ACTION(inUserData);

	/* Get the application button where the pop-up menu was triggered */
	appButton=XFDASHBOARD_APPLICATION_BUTTON(xfdashboard_action_get_widget(XFDASHBOARD_ACTION(action)));

	/* Get app info for application button as it is needed most the time */
	appInfo=xfdashboard_application_button_get_app_info(appButton);
	if(!appInfo)
	{
		g_critical("No application information available for clicked application button.");
		return(FALSE);
	}

	/* Set up pop-up menu */
	xfdashboard_popup_menu_set_source(inMenu, GTK_WIDGET(self));

	xfdashboard_popup_menu_set_title(inMenu, g_app_info_get_display_name(appInfo));

	imageInfo=xfdashboard_image_info_new_from_gicon(g_app_info_get_icon(appInfo));
	xfdashboard_popup_menu_set_title_icon(inMenu, imageInfo);
	xfdashboard_image_info_unref(imageInfo);

	/* Add each open window to pop-up of application */
	if(xfdashboard_populate_popup_window_menu_items_for_app_info(inMenu, appInfo)>0)
	{
		/* Add a separator to split windows from other actions in pop-up menu */
		menuItem=xfdashboard_popup_menu_item_separator_new();
		gtk_widget_set_hexpand(menuItem, TRUE);
		xfdashboard_popup_menu_add_item(inMenu, XFDASHBOARD_POPUP_MENU_ITEM(menuItem));
	}

	/* Add menu item to launch application if it is not running */
	if(!xfdashboard_application_tracker_is_running_by_app_info(priv->appTracker, appInfo))
	{
		menuItem=xfdashboard_popup_menu_item_label_new();
		xfdashboard_label_set_text(XFDASHBOARD_LABEL(menuItem), _("Launch"));
		gtk_widget_set_hexpand(menuItem, TRUE);
		xfdashboard_popup_menu_add_item(inMenu, XFDASHBOARD_POPUP_MENU_ITEM(menuItem));

		g_signal_connect(menuItem,
							"activate",
							G_CALLBACK(_xfdashboard_quicklaunch_on_favourite_popup_menu_item_launch),
							appInfo);
	}

	/* Add application actions */
	if(xfdashboard_populate_popup_window_menu_items_for_desktop_action(inMenu, appInfo)>0)
	{
		/* Add a separator to split windows from other actions in pop-up menu */
		menuItem=xfdashboard_popup_menu_item_separator_new();
		gtk_widget_set_hexpand(menuItem, TRUE);
		xfdashboard_popup_menu_add_item(inMenu, XFDASHBOARD_POPUP_MENU_ITEM(menuItem));
	}

	/* Add "Remove favourites" if application button is a favourite */
	if(xfdashboard_stylable_has_class(XFDASHBOARD_STYLABLE(appButton), "favourite-app"))
	{
		menuItem=xfdashboard_popup_menu_item_label_new();
		xfdashboard_label_set_text(XFDASHBOARD_LABEL(menuItem), _("Remove from favourites"));
		gtk_widget_set_hexpand(menuItem, TRUE);
		xfdashboard_popup_menu_add_item(inMenu, XFDASHBOARD_POPUP_MENU_ITEM(menuItem));

		g_signal_connect(menuItem,
							"activate",
							G_CALLBACK(_xfdashboard_quicklaunch_on_favourite_popup_menu_item_remove_from_favourite),
							appButton);
	}

	/* Add "Add favourites" if application button is a non-favourite */
	if(xfdashboard_stylable_has_class(XFDASHBOARD_STYLABLE(appButton), "dynamic-app"))
	{
		menuItem=xfdashboard_popup_menu_item_label_new();
		xfdashboard_label_set_text(XFDASHBOARD_LABEL(menuItem), _("Add to favourites"));
		gtk_widget_set_hexpand(menuItem, TRUE);
		xfdashboard_popup_menu_add_item(inMenu, XFDASHBOARD_POPUP_MENU_ITEM(menuItem));

		g_signal_connect(menuItem,
							"activate",
							G_CALLBACK(_xfdashboard_quicklaunch_on_favourite_popup_menu_item_add_to_favourite),
							appButton);
	}

	/* Pop-up menu is populated, so signal the action that we allow the pop-up
	 * menu to be shown.
	 */
	return(TRUE);
}

/* Drag of a quicklaunch icon begins */
static void _xfdashboard_quicklaunch_on_favourite_drag_begin(XfdashboardDragAction *inAction,
																GtkWidget *inWidget,
																gint inStageX,
																gint inStageY,
																gpointer inUserData)
{
	XfdashboardQuicklaunch			*self;
	XfdashboardQuicklaunchPrivate	*priv;
	XfdashboardImageInfo			*imageInfo;
	gint							iconSize;

	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inAction));
	g_return_if_fail(XFDASHBOARD_IS_APPLICATION_BUTTON(inWidget));
	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(inUserData));

	self=XFDASHBOARD_QUICKLAUNCH(inUserData);
	priv=self->priv;

	/* Prevent signal "clicked" from being emitted on dragged icon */
	g_signal_handlers_block_by_func(inWidget, _xfdashboard_quicklaunch_on_application_button_clicked, inUserData);

	/* Set up drag handle from application button being dragged */
	imageInfo=xfdashboard_label_get_icon(XFDASHBOARD_LABEL(inWidget));

	iconSize=xfdashboard_label_get_icon_size(XFDASHBOARD_LABEL(inWidget));
	if(iconSize<=0) iconSize=priv->unscaledIconSize;

	xfdashboard_drag_action_set_drag_icon(inAction, imageInfo);
	xfdashboard_drag_action_set_drag_icon_size(inAction, iconSize);
}

/* Drag of a quicklaunch icon ends */
static void _xfdashboard_quicklaunch_on_favourite_drag_end(XfdashboardDragAction *inAction,
															GtkWidget *inWidget,
															gint inX,
															gint inY,
															gpointer inUserData)
{
	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inAction));
	g_return_if_fail(XFDASHBOARD_IS_APPLICATION_BUTTON(inWidget));
	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(inUserData));

	/* Allow signal "clicked" from being emitted again */
	g_signal_handlers_unblock_by_func(inWidget, _xfdashboard_quicklaunch_on_application_button_clicked, inUserData);
}

/* Drag of an widget to quicklaunch as drop target begins */
static gboolean _xfdashboard_quicklaunch_on_drop_begin(XfdashboardQuicklaunch *self,
														XfdashboardDragAction *inDragAction,
														gpointer inUserData)
{
	XfdashboardQuicklaunchPrivate	*priv;
	GtkWidget						*dragSource;
	GtkWidget						*draggedWidget;
	GAppInfo						*appInfo;
	GtkWidget						*child;

	g_return_val_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inDragAction), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_DROP_ACTION(inUserData), FALSE);

	priv=self->priv;

	/* Get source where dragging started and widget being dragged */
	dragSource=xfdashboard_drag_action_get_source(inDragAction);
	draggedWidget=xfdashboard_drag_action_get_dragged_widget(inDragAction);

	/* Reset drag mode to nothing */
	priv->dragMode=DRAG_MODE_NONE;

	/* Quicklaunch can only handle drops of application buttons */
	if(!XFDASHBOARD_IS_APPLICATION_BUTTON(draggedWidget) &&
		!XFDASHBOARD_IS_APPLICATION_BUTTON(dragSource))
	{
		XFDASHBOARD_DEBUG(self, ACTION,
							"Dragged widget of type %s cannot be dropped on %s because widget of type %s is expected",
							G_OBJECT_TYPE_NAME(draggedWidget),
							G_OBJECT_TYPE_NAME(self),
							g_type_name(XFDASHBOARD_TYPE_APPLICATION_BUTTON));

		/* Return FALSE as we cannot handle this dragged widget because it is
		 * not an application button.
		 */
		return(FALSE);
	}

	/* An application button is dragged, so fetch application information.
	 * If it is invalid, it cannot be dropped here and we return FALSE.
	 */
	if(XFDASHBOARD_IS_APPLICATION_BUTTON(draggedWidget))
	{
		appInfo=xfdashboard_application_button_get_app_info(XFDASHBOARD_APPLICATION_BUTTON(draggedWidget));
	}
		else
		{
			appInfo=xfdashboard_application_button_get_app_info(XFDASHBOARD_APPLICATION_BUTTON(dragSource));
		}

	if(!appInfo)
	{
		XFDASHBOARD_DEBUG(self, ACTION,
							"The dragged widget of type %s cannot be dropped on %s because it has invalid info",
							G_OBJECT_TYPE_NAME(draggedWidget),
							G_OBJECT_TYPE_NAME(self));

		/* Return FALSE as we cannot handle this dragged widget because its
		 * application information is invalid.
		 */
		return(FALSE);
	}

	/* If source of dragged widget is this quicklaunch then set drag mode to
	 * 'move-existing' ...
	 */
	if(dragSource && XFDASHBOARD_IS_QUICKLAUNCH(dragSource))
	{
		priv->dragMode=DRAG_MODE_MOVE_EXISTING;
	}
		/* ... otherwise a new application will be dropped here, so check if
		 * already exists to avoid duplicates. If it exists, keep drag mode
		 * set to nothing and return FALSE as we cannot handle it. If it does
		 * not exist, set drag mode to 'create' for a new application.
		 */
		else
		{
			if(_xfdashboard_quicklaunch_has_favourite_appinfo(self, appInfo))
			{
				XFDASHBOARD_DEBUG(self, ACTION,
									"Dragged widget of type %s cannot be dropped on %s as application '%s' is already in favourites",
									G_OBJECT_TYPE_NAME(draggedWidget),
									G_OBJECT_TYPE_NAME(self),
									g_app_info_get_display_name(appInfo));

				/* Return FALSE as this application is already in quicklaunch */
				return(FALSE);
			}

			/* Set drag mode to 'create' */
			priv->dragMode=DRAG_MODE_CREATE;
		}

	XFDASHBOARD_DEBUG(self, ACTION,
						"Begin drag of widget %s for source %s on drop target %s with mode '%s'",
						draggedWidget ? G_OBJECT_TYPE_NAME(draggedWidget) : "<nil>",
						dragSource ? G_OBJECT_TYPE_NAME(dragSource) : "<nil>",
						G_OBJECT_TYPE_NAME(self),
						priv->dragMode==DRAG_MODE_CREATE ? "create" : priv->dragMode==DRAG_MODE_MOVE_EXISTING ? "move-existing" : "none");

	/* Create a visible copy of dragged application button and insert it after
	 * the dragged icon in quicklaunch. This one is the one which is moved in
	 * quicklaunch. It is used as preview how quicklaunch will look like if the
	 * drop will be successful. It is also needed to restore the original order
	 * of all favourite icons if drag will be cancelled by just destroying this
	 * preview icon. If dragging a favourite icon, we will hide the the preview
	 * icon and leave it untouched when drag is cancelled.
	 */
	priv->dragPreviewIcon=xfdashboard_application_button_new_from_app_info(appInfo);
	xfdashboard_label_set_icon_size(XFDASHBOARD_LABEL(priv->dragPreviewIcon), priv->unscaledIconSize);
	xfdashboard_label_set_sync_icon_size(XFDASHBOARD_LABEL(priv->dragPreviewIcon), FALSE);
	xfdashboard_label_set_style(XFDASHBOARD_LABEL(priv->dragPreviewIcon), XFDASHBOARD_LABEL_STYLE_ICON);
	xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), priv->dragPreviewIcon);
	if(priv->dragMode==DRAG_MODE_CREATE) gtk_widget_set_visible(priv->dragPreviewIcon, FALSE);

	if(priv->dragMode==DRAG_MODE_MOVE_EXISTING)
	{
		/* Insert preview icon after application button being dragged */
		xfdashboard_actor_insert_child_after(XFDASHBOARD_ACTOR(self),
												priv->dragPreviewIcon,
												draggedWidget);

		/* Hide application button being dragged */
		gtk_widget_set_visible(draggedWidget, FALSE);
	}

	/* Hide all dynamically added application button for non-favourite apps */
	for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Only check application buttons */
		if(!XFDASHBOARD_IS_APPLICATION_BUTTON(child)) continue;

		/* If widget is an application button for non-favourite apps,
		 * hide it now.
		 */
		if(xfdashboard_stylable_has_class(XFDASHBOARD_STYLABLE(child), "dynamic-app"))
		{
			gtk_widget_set_visible(child, FALSE);
		}
	}

	/* If we get here we could handle the drop of dragged widget here */
	return(TRUE);
}

/* Dragged widget was dropped on this drop target */
static void _xfdashboard_quicklaunch_on_drop_drop(XfdashboardQuicklaunch *self,
													XfdashboardDragAction *inDragAction,
													gint inX,
													gint inY,
													gpointer inUserData)
{
	XfdashboardQuicklaunchPrivate		*priv;
	GtkWidget							*dragSource;
	GtkWidget							*draggedWidget;
	GtkWidget							*child;

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));
	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inDragAction));
	g_return_if_fail(XFDASHBOARD_IS_DROP_ACTION(inUserData));

	priv=self->priv;

	/* Get source where dragging started and widget being dragged */
	dragSource=xfdashboard_drag_action_get_source(inDragAction);
	draggedWidget=xfdashboard_drag_action_get_dragged_widget(inDragAction);

	/* Remove dynamically added non-favourite application buttons and emit
	 * signal when a favourite icon was added.
	 */
	if(priv->dragMode==DRAG_MODE_CREATE)
	{
		GAppInfo						*appInfo;
		GtkWidget						*widget;
		XfdashboardNotification			*notification;
		XfdashboardImageInfo			*icon;

		if(XFDASHBOARD_IS_APPLICATION_BUTTON(draggedWidget))
		{
			appInfo=xfdashboard_application_button_get_app_info(XFDASHBOARD_APPLICATION_BUTTON(draggedWidget));
		}
			else
			{
				appInfo=xfdashboard_application_button_get_app_info(XFDASHBOARD_APPLICATION_BUTTON(dragSource));
			}

		if(appInfo)
		{
			/* Remove any application button marked as dynamically added for
			 * non-favourite apps for the newly added favourite if available.
			 */
			widget=_xfdashboard_quicklaunch_get_widget_for_appinfo(self, appInfo);
			if(widget) gtk_widget_unparent(widget);

			/* Notify about new favourite */
			notification=xfdashboard_notification_new();

			icon=xfdashboard_image_info_new_from_gicon(g_app_info_get_icon(appInfo));
			xfdashboard_notification_set_icon(notification, icon);
			xfdashboard_image_info_unref(icon);

			xfdashboard_notification_set_subject(notification,
													_("Favourite added"));
			xfdashboard_notification_set_message_va(notification,
													_("Added '%s' to favourites."),
													g_app_info_get_display_name(appInfo));

			xfdashboard_notification_send(notification);
			g_object_unref(notification);

			/* Emit signal for newly added favourite */
			g_signal_emit(self, XfdashboardQuicklaunchSignals[SIGNAL_FAVOURITE_ADDED], 0, appInfo);
		}

		/* Set CSS class for favourite to get it included when property is
		 * updated in _xfdashboard_quicklaunch_update_property_from_icons().
		 */
		xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(priv->dragPreviewIcon), "favourite-app");
	}

	/* If drag mode is reorder move originally dragged application icon to its
	 * final position and destroy preview application icon.
	 */
	if(priv->dragMode==DRAG_MODE_MOVE_EXISTING)
	{
		xfdashboard_actor_insert_child_after(XFDASHBOARD_ACTOR(self),
												draggedWidget,
												priv->dragPreviewIcon);
		gtk_widget_set_visible(draggedWidget, TRUE);

		if(priv->dragPreviewIcon)
		{
			gtk_widget_unparent(priv->dragPreviewIcon);
			priv->dragPreviewIcon=NULL;
		}
	}

	/* Show (remaining) hidden application buttons for non-favourites again */
	for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Only check application buttons */
		if(!XFDASHBOARD_IS_APPLICATION_BUTTON(child)) continue;

		/* If widget is an application button for non-favourite apps, hide it */
		if(xfdashboard_stylable_has_class(XFDASHBOARD_STYLABLE(child), "dynamic-app"))
		{
			gtk_widget_set_visible(child, TRUE);
		}
	}

	/* Update favourites from icon order */
	_xfdashboard_quicklaunch_update_property_from_icons(self);

	/* Reset drag mode */
	priv->dragMode=DRAG_MODE_NONE;
}

/* Drag of an widget to this drop target ended without widget being dropped here */
static void _xfdashboard_quicklaunch_on_drop_end(XfdashboardQuicklaunch *self,
													XfdashboardDragAction *inDragAction,
													gpointer inUserData)
{
	XfdashboardQuicklaunchPrivate		*priv;
	GtkWidget							*draggedWidget;
	GtkWidget							*child;

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));
	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inDragAction));
	g_return_if_fail(XFDASHBOARD_IS_DROP_ACTION(inUserData));

	priv=self->priv;

	/* Get dragged widget */
	draggedWidget=xfdashboard_action_get_widget(XFDASHBOARD_ACTION(inDragAction));

	/* Show hidden application buttons for non-favourite apps again */
	for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Only check application buttons */
		if(!XFDASHBOARD_IS_APPLICATION_BUTTON(child)) continue;

		/* If widget is an application button for non-favourite apps, hide it */
		if(xfdashboard_stylable_has_class(XFDASHBOARD_STYLABLE(child), "dynamic-app"))
		{
			gtk_widget_set_visible(child, TRUE);
		}
	}

	/* Destroy preview icon and show originally dragged favourite icon.
	 * Doing it this way will restore the order of favourite icons.
	 */
	if(priv->dragPreviewIcon)
	{
		gtk_widget_unparent(priv->dragPreviewIcon);
		priv->dragPreviewIcon=NULL;
	}

	if(priv->dragMode==DRAG_MODE_MOVE_EXISTING)
	{
		gtk_widget_set_visible(draggedWidget, TRUE);
	}

	/* Reset drag mode */
	priv->dragMode=DRAG_MODE_NONE;
}

/* Drag of an widget entered this drop target */
static void _xfdashboard_quicklaunch_on_drop_enter(XfdashboardQuicklaunch *self,
													XfdashboardDragAction *inDragAction,
													gpointer inUserData)
{
	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));
	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inDragAction));
	g_return_if_fail(XFDASHBOARD_IS_DROP_ACTION(inUserData));

	/* Hide drag handle in this quicklaunch */
	xfdashboard_drag_action_set_drag_icon_visible(inDragAction, FALSE);
}

/* Drag of an widget moves over this drop target */
static void _xfdashboard_quicklaunch_on_drop_motion(XfdashboardQuicklaunch *self,
													XfdashboardDragAction *inDragAction,
													gint inX,
													gint inY,
													gpointer inUserData)
{
	XfdashboardQuicklaunchPrivate	*priv;
	GtkWidget						*dragSource;
	GtkWidget						*draggedWidget;

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));
	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inDragAction));
	g_return_if_fail(XFDASHBOARD_IS_DROP_ACTION(inUserData));

	priv=self->priv;

	/* Get source where dragging started and widget being dragged */
	dragSource=xfdashboard_drag_action_get_source(inDragAction);
	draggedWidget=xfdashboard_drag_action_get_dragged_widget(inDragAction);

	/* Get new position of preview application icon in quicklaunch
	 * if dragged widget is an application icon
	 */
	if(XFDASHBOARD_IS_APPLICATION_BUTTON(draggedWidget) ||
		XFDASHBOARD_IS_APPLICATION_BUTTON(dragSource))
	{
		GtkWidget					*child;
		graphene_point_t			childCoords;
		gint						deltaX, deltaY;

		/* Find widget at position */
		for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
		{
			/* Only check application buttons */
			if(!XFDASHBOARD_IS_APPLICATION_BUTTON(child)) continue;

			/* Skip the preview icon */
			if(child==priv->dragPreviewIcon) continue;

			/* Transform quicklaunch widget coordinates into widget coordinates
			 * of currently iterated child widget and test if transformed widget
			 * coordinate fit into currenlty iterated child. If it does, it is
			 * the widget we are looking for, so move preview icon.
			 */
			if(gtk_widget_compute_point(GTK_WIDGET(self), child, &GRAPHENE_POINT_INIT(inX, inY), &childCoords) &&
				gtk_widget_contains(child, childCoords.x, childCoords.y))
			{
				/* Get direction of this drag motion */
				xfdashboard_drag_action_get_motion_delta(inDragAction, &deltaX, &deltaY);

				/* Move preview icon according to direction */
				if((priv->orientation==GTK_ORIENTATION_HORIZONTAL && deltaX<0) ||
					(priv->orientation==GTK_ORIENTATION_VERTICAL && deltaY<0))
				{
					xfdashboard_actor_insert_child_before(XFDASHBOARD_ACTOR(self),
															priv->dragPreviewIcon,
															child);
				}
					else
					{
						xfdashboard_actor_insert_child_after(XFDASHBOARD_ACTOR(self),
																priv->dragPreviewIcon,
																child);
					}

				/* Show preview icon now if drag mode is "new". Doing it earlier
				 * will show preview icon at wrong position when entering the
				 * quicklaunch.
				 */
				if(priv->dragMode==DRAG_MODE_CREATE)
				{
					gtk_widget_set_visible(priv->dragPreviewIcon, TRUE);
				}
			}
		}
	}
}

/* Drag of an widget entered this drop target */
static void _xfdashboard_quicklaunch_on_drop_leave(XfdashboardQuicklaunch *self,
													XfdashboardDragAction *inDragAction,
													gpointer inUserData)
{
	XfdashboardQuicklaunchPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));
	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inDragAction));
	g_return_if_fail(XFDASHBOARD_IS_DROP_ACTION(inUserData));

	priv=self->priv;

	/* Show drag handle outside this quicklaunch */
	xfdashboard_drag_action_set_drag_icon_visible(inDragAction, TRUE);

	/* Hide preview icon if drag mode is "create new" favourite */
	if(priv->dragMode==DRAG_MODE_CREATE)
	{
		gtk_widget_set_visible(priv->dragPreviewIcon, FALSE);
	}
}

/* Drag of an widget to trash drop target begins */
static gboolean _xfdashboard_quicklaunch_on_trash_drop_begin(XfdashboardQuicklaunch *self,
																XfdashboardDragAction *inDragAction,
																gpointer inUserData)
{
	XfdashboardQuicklaunchPrivate	*priv;
	GtkWidget						*dragSource;
	GtkWidget						*draggedWidget;

	g_return_val_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inDragAction), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_DROP_ACTION(inUserData), FALSE);

	priv=self->priv;

	/* Get source where dragging started and widget being dragged */
	dragSource=xfdashboard_drag_action_get_source(inDragAction);
	draggedWidget=xfdashboard_action_get_widget(XFDASHBOARD_ACTION(inDragAction));

	/* Check if we can handle dragged widget from given source */
	if(XFDASHBOARD_IS_QUICKLAUNCH(dragSource) &&
		XFDASHBOARD_IS_APPLICATION_BUTTON(draggedWidget))
	{
		/* Dragged widget is a favourite icon from quicklaunch. So hide
		 * "applications" button and show an unhighlited trash button instead.
		 * Trash button will be hidden and "applications" button shown again
		 * when drag ends.
		 */
		gtk_widget_set_visible(priv->appsButton, FALSE);
		gtk_widget_set_visible(priv->trashButton, TRUE);

		return(TRUE);
	}

	/* If we get here we cannot handle dragged widget at trash drop target */
	return(FALSE);
}

/* Dragged widget was dropped on trash drop target */
static void _xfdashboard_quicklaunch_on_trash_drop_drop(XfdashboardQuicklaunch *self,
															XfdashboardDragAction *inDragAction,
															gint inX,
															gint inY,
															gpointer inUserData)
{
	XfdashboardQuicklaunchPrivate	*priv;
	GtkWidget						*draggedWidget;
	GAppInfo						*appInfo;
	XfdashboardNotification			*notification;
	XfdashboardImageInfo			*icon;

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));
	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inDragAction));
	g_return_if_fail(XFDASHBOARD_IS_DROP_ACTION(inUserData));

	priv=self->priv;

	/* Get dragged favourite icon */
	draggedWidget=xfdashboard_action_get_widget(XFDASHBOARD_ACTION(inDragAction));

	/* Emit signal and re-add removed favourite as dynamically added
	 * application button for non-favourites apps when it is still running.
	 */
	appInfo=xfdashboard_application_button_get_app_info(XFDASHBOARD_APPLICATION_BUTTON(draggedWidget));
	if(appInfo)
	{
		/* Notify about removal of favourite icon */
		notification=xfdashboard_notification_new();

		icon=xfdashboard_image_info_new_from_gicon(g_app_info_get_icon(appInfo));
		xfdashboard_notification_set_icon(notification, icon);
		xfdashboard_image_info_unref(icon);

		xfdashboard_notification_set_subject(notification,
												_("Favourite removed"));
		xfdashboard_notification_set_message_va(notification,
												_("Removed '%s' from favourites."),
												xfdashboard_application_button_get_display_name(XFDASHBOARD_APPLICATION_BUTTON(draggedWidget)));

		xfdashboard_notification_send(notification);
		g_object_unref(notification);

		/* Emit signal */
		g_signal_emit(self, XfdashboardQuicklaunchSignals[SIGNAL_FAVOURITE_REMOVED], 0, appInfo);

		/* Re-add removed favourite as dynamically added application button
		 * for non-favourites apps when it is still running.
		 */
		if(xfdashboard_application_tracker_is_running_by_app_info(priv->appTracker, appInfo))
		{
			GtkWidget				*widget;

			widget=_xfdashboard_quicklaunch_create_dynamic_widget(self, appInfo);
			xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), widget);
			gtk_widget_set_visible(widget, TRUE);
		}
	}

	/* Destroy dragged favourite icon before updating property */
	gtk_widget_unparent(draggedWidget);

	/* Destroy preview icon before updating property */
	if(priv->dragPreviewIcon)
	{
		gtk_widget_unparent(priv->dragPreviewIcon);
		priv->dragPreviewIcon=NULL;
	}

	/* Show "applications" button again and hide trash button instead */
	gtk_widget_set_visible(priv->trashButton, FALSE);
	gtk_widget_set_visible(priv->appsButton, TRUE);

	/* Update favourites from icon order */
	_xfdashboard_quicklaunch_update_property_from_icons(self);

	/* Reset drag mode */
	priv->dragMode=DRAG_MODE_NONE;
}

/* Drag of an widget to trash drop target ended without widget being dropped here */
static void _xfdashboard_quicklaunch_on_trash_drop_end(XfdashboardQuicklaunch *self,
														XfdashboardDragAction *inDragAction,
														gpointer inUserData)
{
	XfdashboardQuicklaunchPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));
	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inDragAction));
	g_return_if_fail(XFDASHBOARD_IS_DROP_ACTION(inUserData));

	priv=self->priv;

	/* Show "applications" button again and hide trash button instead */
	gtk_widget_set_visible(priv->trashButton, FALSE);
	gtk_widget_set_visible(priv->appsButton, _xfdashboard_quicklaunch_should_show_apps_visible(self));
}

/* Drag of an widget entered trash drop target */
static void _xfdashboard_quicklaunch_on_trash_drop_enter(XfdashboardQuicklaunch *self,
															XfdashboardDragAction *inDragAction,
															gpointer inUserData)
{
	XfdashboardQuicklaunchPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));
	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inDragAction));
	g_return_if_fail(XFDASHBOARD_IS_DROP_ACTION(inUserData));

	priv=self->priv;

	/* Set toggle state on trash drop target as dragged widget is over it */
	xfdashboard_toggle_button_set_toggle_state(XFDASHBOARD_TOGGLE_BUTTON(priv->trashButton), TRUE);
}

/* Drag of an widget leaves trash drop target */
static void _xfdashboard_quicklaunch_on_trash_drop_leave(XfdashboardQuicklaunch *self,
															XfdashboardDragAction *inDragAction,
															gpointer inUserData)
{
	XfdashboardQuicklaunchPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));
	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inDragAction));
	g_return_if_fail(XFDASHBOARD_IS_DROP_ACTION(inUserData));

	priv=self->priv;

	/* Set toggle state on trash drop target as dragged widget is over it */
	xfdashboard_toggle_button_set_toggle_state(XFDASHBOARD_TOGGLE_BUTTON(priv->trashButton), FALSE);
}

/* A tooltip for a favourite will be activated */
static void _xfdashboard_quicklaunch_on_tooltip_activating(XfdashboardAction *inAction, gpointer inUserData)
{
	XfdashboardTooltipAction		*action;
	XfdashboardApplicationButton	*button;

	g_return_if_fail(XFDASHBOARD_IS_TOOLTIP_ACTION(inAction));
	g_return_if_fail(XFDASHBOARD_IS_APPLICATION_BUTTON(inUserData));

	action=XFDASHBOARD_TOOLTIP_ACTION(inAction);
	button=XFDASHBOARD_APPLICATION_BUTTON(inUserData);

	/* Update tooltip text to reflect favourites current display name */
	xfdashboard_tooltip_action_set_text(action, xfdashboard_application_button_get_display_name(button));
}

/* Create widget for a dynamically added non-favourite application */
static GtkWidget* _xfdashboard_quicklaunch_create_dynamic_widget(XfdashboardQuicklaunch *self,
																	GAppInfo *inAppInfo)
{
	XfdashboardQuicklaunchPrivate	*priv;
	GtkWidget						*widget;
	XfdashboardAction				*action;

	g_return_val_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self), NULL);
	g_return_val_if_fail(G_IS_APP_INFO(inAppInfo), NULL);

	priv=self->priv;

	/* Create and set up widget */
	widget=xfdashboard_application_button_new_from_app_info(inAppInfo);
	xfdashboard_label_set_icon_size(XFDASHBOARD_LABEL(widget), priv->unscaledIconSize);
	xfdashboard_label_set_sync_icon_size(XFDASHBOARD_LABEL(widget), FALSE);
	xfdashboard_label_set_style(XFDASHBOARD_LABEL(widget), XFDASHBOARD_LABEL_STYLE_ICON);
	xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(widget), "dynamic-app");

	/* Set up click action */
	g_signal_connect_swapped(widget, "clicked", G_CALLBACK(_xfdashboard_quicklaunch_on_application_button_clicked), self);

	/* Set up and add pop-up menu click action */
	action=xfdashboard_popup_action_new();
	g_signal_connect_swapped(action, "popup", G_CALLBACK(_xfdashboard_quicklaunch_on_favourite_popup_menu), self);
	xfdashboard_actor_add_action(XFDASHBOARD_ACTOR(widget), action);

	/* Set up and add tooltip action */
	action=xfdashboard_tooltip_action_new();
	g_signal_connect(action, "activating", G_CALLBACK(_xfdashboard_quicklaunch_on_tooltip_activating), widget);
	xfdashboard_actor_add_action(XFDASHBOARD_ACTOR(widget), action);

	/* Return newly created widget */
	return(widget);
}

/* Create widget for a favourite application */
static GtkWidget* _xfdashboard_quicklaunch_create_favourite_widget(XfdashboardQuicklaunch *self,
																	GAppInfo *inAppInfo)
{
	XfdashboardQuicklaunchPrivate	*priv;
	GtkWidget						*widget;
	XfdashboardAction				*action;

	g_return_val_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self), NULL);
	g_return_val_if_fail(G_IS_APP_INFO(inAppInfo), NULL);

	priv=self->priv;

	/* Create and set up widget */
	widget=xfdashboard_application_button_new_from_app_info(inAppInfo);
	xfdashboard_label_set_icon_size(XFDASHBOARD_LABEL(widget), priv->unscaledIconSize);
	xfdashboard_label_set_sync_icon_size(XFDASHBOARD_LABEL(widget), FALSE);
	xfdashboard_label_set_style(XFDASHBOARD_LABEL(widget), XFDASHBOARD_LABEL_STYLE_ICON);
	xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(widget), "favourite-app");

	/* Set up click action */
	g_signal_connect_swapped(widget, "clicked", G_CALLBACK(_xfdashboard_quicklaunch_on_application_button_clicked), self);

	/* Set up and add pop-up menu click action */
	action=xfdashboard_popup_action_new();
	g_signal_connect_swapped(action, "popup", G_CALLBACK(_xfdashboard_quicklaunch_on_favourite_popup_menu), self);
	xfdashboard_actor_add_action(XFDASHBOARD_ACTOR(widget), action);

	/* Set up and add drag'n'drop action */
	action=xfdashboard_drag_action_new_with_source(GTK_WIDGET(self));
	g_signal_connect(action, "drag-begin", G_CALLBACK(_xfdashboard_quicklaunch_on_favourite_drag_begin), self);
	g_signal_connect(action, "drag-end", G_CALLBACK(_xfdashboard_quicklaunch_on_favourite_drag_end), self);
	xfdashboard_actor_add_action(XFDASHBOARD_ACTOR(widget), action);

	/* Set up and add tooltip action */
	action=xfdashboard_tooltip_action_new();
	g_signal_connect(action, "activating", G_CALLBACK(_xfdashboard_quicklaunch_on_tooltip_activating), widget);
	xfdashboard_actor_add_action(XFDASHBOARD_ACTOR(widget), action);

	/* Return newly created widget */
	return(widget);
}

/* Update property from icons in quicklaunch */
static void _xfdashboard_quicklaunch_update_property_from_icons(XfdashboardQuicklaunch *self)
{
	XfdashboardQuicklaunchPrivate	*priv;
	GtkWidget						*child;
	GAppInfo						*desktopAppInfo;
	gchar							*desktopFile;
	GArray							*newFavourites;

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));

	priv=self->priv;

	/* Free current list of desktop files */
	if(priv->favourites)
	{
		g_strfreev(priv->favourites);
		priv->favourites=NULL;
	}

	/* Create array of strings pointing to desktop files for new order,
	 * update quicklaunch and store settings
	 */
	newFavourites=g_array_new(TRUE, TRUE, sizeof(gchar*));

	for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
	{
		desktopFile=NULL;

		/* Only handle application buttons */
		if(!XFDASHBOARD_IS_APPLICATION_BUTTON(child)) continue;

		/* Only add desktop file if it is an application button for
		 * a favourite and provides a desktop ID or desktop file name
		 * and is not going to be destroyed
		 */
		if(xfdashboard_stylable_has_class(XFDASHBOARD_STYLABLE(child), "destroying")) continue;
		if(!xfdashboard_stylable_has_class(XFDASHBOARD_STYLABLE(child), "favourite-app")) continue;

		desktopAppInfo=xfdashboard_application_button_get_app_info(XFDASHBOARD_APPLICATION_BUTTON(child));
		if(desktopAppInfo &&
			XFDASHBOARD_IS_DESKTOP_APP_INFO(desktopAppInfo))
		{
			desktopFile=g_strdup(g_app_info_get_id(desktopAppInfo));
			if(!desktopFile)
			{
				GFile				*file;

				file=xfdashboard_desktop_app_info_get_file(XFDASHBOARD_DESKTOP_APP_INFO(desktopAppInfo));
				if(file) desktopFile=g_file_get_path(file);
			}
		}
		if(!desktopFile) continue;

		/* Add desktop file name to array but do not free memory allocated
		 * by desktop file name as it will stored in array and will not
		 * be duplicated.
		 */
		g_array_append_val(newFavourites, desktopFile);
	}

	/* Store new favourites list */
	priv->favourites=(gchar**)(gpointer)g_array_free(newFavourites, FALSE);

	/* Notify about property change */
	g_object_notify_by_pspec(G_OBJECT(self), XfdashboardQuicklaunchProperties[PROP_FAVOURITES]);
}

/* Update icons in quicklaunch from property */
static void _xfdashboard_quicklaunch_update_icons_from_property(XfdashboardQuicklaunch *self)
{
	XfdashboardQuicklaunchPrivate	*priv;
	GtkWidget						*child;
	guint							i;
	GtkWidget						*widget;
	GAppInfo						*currentSelectionAppInfo;
	const gchar						*desktopFilename;
	GAppInfo						*appInfo;
	GtkWidget						*selectedItem;

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));

	priv=self->priv;
	currentSelectionAppInfo=NULL;

	/* If current selection is an application button then remember it
	 * to reselect it after favourites are re-setup.
	 */
	selectedItem=xfdashboard_focusable_get_selection(XFDASHBOARD_FOCUSABLE(self));
	if(selectedItem &&
		XFDASHBOARD_IS_APPLICATION_BUTTON(selectedItem))
	{
		currentSelectionAppInfo=xfdashboard_application_button_get_app_info(XFDASHBOARD_APPLICATION_BUTTON(selectedItem));

		XFDASHBOARD_DEBUG(self, ACTOR,
							"Going to destroy current selection %p (%s) for desktop ID '%s'",
							selectedItem, G_OBJECT_TYPE_NAME(selectedItem),
							g_app_info_get_id(xfdashboard_application_button_get_app_info(XFDASHBOARD_APPLICATION_BUTTON(selectedItem))));
	}

	/* Remove all application buttons. It is safe to destroy the currently
	 * iterated widget as the list is a simple copy of all children of the
	 * container which needs to be freed after use. As long as we just
	 * iterate forward and use the list and each of its entries once,
	 * it is safe.
	 */
	child=gtk_widget_get_first_child(GTK_WIDGET(self));
	while(child)
	{
		GtkWidget					*next;

		/* Get next child now as we may the currently iterate widget and then
		 * we cannot get the next widget anymore.
		 */
		next=gtk_widget_get_next_sibling(child);

		/* Remove only favourite application buttons */
		if(XFDASHBOARD_IS_APPLICATION_BUTTON(child))
		{
			if(xfdashboard_stylable_has_class(XFDASHBOARD_STYLABLE(child), "favourite-app"))
			{
				gtk_widget_unparent(child);
			}
		}

		/* Continue with next widget */
		child=next;
	}

	/* Now re-add all application icons for current favourites */
	for(i=0; i<g_strv_length(priv->favourites); i++)
	{
		gboolean					unavailableApp;

		/* At the beginning we assume the application information for desktop ID
		 * is available and can be used.
		 */
		unavailableApp=FALSE;

		/* Get desktop file to create application button for in quicklaunch */
		desktopFilename=priv->favourites[i];
		if(g_path_is_absolute(desktopFilename)) appInfo=xfdashboard_desktop_app_info_new_from_path(desktopFilename);
			else
			{
				appInfo=xfdashboard_application_database_lookup_desktop_id(priv->appDB, desktopFilename);
				if(!appInfo) appInfo=xfdashboard_desktop_app_info_new_from_desktop_id(desktopFilename);
			}

		/* If we could not get application information for desktop file, create
		 * a dummy and incomplete key-file to load from it instead.
		 */
		if(!appInfo)
		{
			GKeyFile				*brokenKeyFile;

			/* We could not get application information for applicaion, so set
			 * flag that we handle an unavailable application.
			 */
			unavailableApp=TRUE;

			/* Set up a incomplete key file for unavailable application */
			brokenKeyFile=g_key_file_new();
			g_key_file_set_string(brokenKeyFile,
									G_KEY_FILE_DESKTOP_GROUP,
									G_KEY_FILE_DESKTOP_KEY_TYPE,
									G_KEY_FILE_DESKTOP_TYPE_APPLICATION);
			g_key_file_set_string(brokenKeyFile,
									G_KEY_FILE_DESKTOP_GROUP,
									G_KEY_FILE_DESKTOP_KEY_NAME,
									desktopFilename);

			/* Get application from broken key file, we created */
			appInfo=G_APP_INFO(g_desktop_app_info_new_from_keyfile(brokenKeyFile));

			/* Release allocated memory */
			g_key_file_unref(brokenKeyFile);
		}

		/* Create application button from desktop file */
		widget=_xfdashboard_quicklaunch_create_favourite_widget(self, appInfo);
		xfdashboard_actor_insert_child_before(XFDASHBOARD_ACTOR(self), widget, priv->separatorFavouritesToDynamic);
		if(unavailableApp)
		{
			xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(widget), "unavailable-app");
		}

		/* Select this item if it matches the previously selected item
		 * which was destroyed in the meantime.
		 */
		if(currentSelectionAppInfo)
		{
			/* Check if newly created application button matches current selection
			 * then reselect newly create widget as current selection.
			 */
			if(g_app_info_equal(G_APP_INFO(appInfo), currentSelectionAppInfo))
			{
				xfdashboard_focusable_set_selection(XFDASHBOARD_FOCUSABLE(self), widget);

				XFDASHBOARD_DEBUG(self, ACTOR,
									"Select newly created widget %p (%s) because it matches desktop ID '%s'",
									widget, G_OBJECT_TYPE_NAME(widget),
									g_app_info_get_id(xfdashboard_application_button_get_app_info(XFDASHBOARD_APPLICATION_BUTTON(widget))));
			}
		}

		/* Release allocated resources */
		g_object_unref(appInfo);
	}
}

/* Set up favourites array from string array value */
static void _xfdashboard_quicklaunch_set_favourites(XfdashboardQuicklaunch *self, const GValue *inValue)
{
	XfdashboardQuicklaunchPrivate	*priv;
	guint							i;
	gchar							**desktopFiles;
	guint							numberElements;

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));
	g_return_if_fail(G_IS_VALUE(inValue));

	priv=self->priv;

	/* Free current list of favourites */
	if(priv->favourites)
	{
		g_strfreev(priv->favourites);
		priv->favourites=NULL;
	}

	/* Copy new array of strings pointing to desktop files */
	desktopFiles=g_value_get_boxed(inValue);
	if(desktopFiles)
	{
		numberElements=g_strv_length(desktopFiles);
		priv->favourites=g_new0(gchar*, numberElements+1);
		for(i=0; i<numberElements; ++i)
		{
			priv->favourites[i]=g_strdup(desktopFiles[i]);
		}
	}
		else priv->favourites=g_new0(gchar*, 1);

	/* Update list of icons for desktop files */
	_xfdashboard_quicklaunch_update_icons_from_property(self);
}

/* Get previous selectable widget in quicklaunch */
static GtkWidget* _xfdashboard_quicklaunch_get_previous_selectable(XfdashboardQuicklaunch *self,
																	GtkWidget *inSelection)
{
	GtkWidget			*iter;

	g_return_val_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self), NULL);

	/* If no selected widget is provided, begin at last child */
	if(!inSelection) inSelection=gtk_widget_get_last_child(GTK_WIDGET(self));

	/* If selected widget is not a child of this widget, return NULL */
	if(!xfdashboard_actor_contains_child(XFDASHBOARD_ACTOR(self), inSelection))
	{
		GtkWidget						*parent;

		parent=gtk_widget_get_parent(inSelection);
		g_warning("%s is a child of %s and cannot be selected at %s",
					G_OBJECT_TYPE_NAME(inSelection),
					parent ? G_OBJECT_TYPE_NAME(parent) : "<nil>",
					G_OBJECT_TYPE_NAME(self));

		return(NULL);
	}

	/* Iterate through children beginning at selected widget and return the
	 * first selectable item before the selected widget.
	 */
	for(iter=inSelection; iter; iter=gtk_widget_get_prev_sibling(iter))
	{
		/* If currently iterated child is visible, return it as selectable one */
		if(iter!=inSelection && gtk_widget_get_visible(iter)) return(iter);
	}

	/* If we get here there is no selectable item, so return NULL */
	return(NULL);
}

/* Get next selectable widget in quicklaunch */
static GtkWidget* _xfdashboard_quicklaunch_get_next_selectable(XfdashboardQuicklaunch *self,
																GtkWidget *inSelection)
{
	GtkWidget			*iter;

	g_return_val_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self), NULL);

	/* If no selected widget is provided, begin at first child */
	if(!inSelection) inSelection=gtk_widget_get_first_child(GTK_WIDGET(self));

	/* If selected widget is not a child of this widget, return NULL */
	if(!xfdashboard_actor_contains_child(XFDASHBOARD_ACTOR(self), inSelection))
	{
		GtkWidget						*parent;

		parent=gtk_widget_get_parent(inSelection);
		g_warning("%s is a child of %s and cannot be selected at %s",
					G_OBJECT_TYPE_NAME(inSelection),
					parent ? G_OBJECT_TYPE_NAME(parent) : "<nil>",
					G_OBJECT_TYPE_NAME(self));

		return(NULL);
	}

	/* Iterate through children beginning at selected widget and return the
	 * first selectable item after the selected widget.
	 */
	for(iter=inSelection; iter; iter=gtk_widget_get_next_sibling(iter))
	{
		/* If currently iterated child is visible, return it as selectable one */
		if(iter!=inSelection && gtk_widget_get_visible(iter)) return(iter);
	}

	/* If we get here there is no selectable item, so return NULL */
	return(NULL);
}

/* Action signal to add current selected item as favourite was emitted */
static gboolean _xfdashboard_quicklaunch_selection_add_favourite(XfdashboardQuicklaunch *self,
																	XfdashboardFocusable *inSource,
																	const gchar *inAction)
{
	XfdashboardQuicklaunchPrivate	*priv;
	GtkWidget						*currentSelection;
	GAppInfo						*appInfo;
	XfdashboardNotification			*notification;
	XfdashboardImageInfo			*icon;

	g_return_val_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self), GDK_EVENT_PROPAGATE);
	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inSource), GDK_EVENT_PROPAGATE);

	priv=self->priv;

	/* Get current selection of focusable widget and check if it is an widget
	 * derived from XfdashboardApplicationButton.
	 */
	currentSelection=xfdashboard_focusable_get_selection(inSource);
	if(!currentSelection)
	{
		XFDASHBOARD_DEBUG(self, ACTOR,
							"Source widget %s has no selection and no favourite can be added.",
							G_OBJECT_TYPE_NAME(inSource));
		return(GDK_EVENT_STOP);
	}

	if(!XFDASHBOARD_IS_APPLICATION_BUTTON(currentSelection))
	{
		XFDASHBOARD_DEBUG(self, ACTOR,
							"Current selection at source widget %s has type %s but only selections of type %s can be added.",
							G_OBJECT_TYPE_NAME(inSource),
							G_OBJECT_TYPE_NAME(currentSelection),
							g_type_name(XFDASHBOARD_TYPE_APPLICATION_BUTTON));
		return(GDK_EVENT_STOP);
	}

	/* Check if application button provides all information needed to add
	 * favourite and also check for duplicates.
	 */
	appInfo=xfdashboard_application_button_get_app_info(XFDASHBOARD_APPLICATION_BUTTON(currentSelection));
	if(appInfo &&
		!_xfdashboard_quicklaunch_has_favourite_appinfo(self, appInfo))
	{
		GtkWidget					*favouriteWidget;

		/* If an widget for current selection to add to favourites already
		 * exists, destroy and remove it regardless if it is a widget or a
		 * favourite app or dynamic non-favourite app. It will be re-added.
		 */
		favouriteWidget=_xfdashboard_quicklaunch_get_widget_for_appinfo(self, appInfo);
		if(favouriteWidget)
		{
			/* Remove existing widget from this quicklaunch */
			gtk_widget_unparent(favouriteWidget);
		}

		/* Now (re-)add current selection to favourites but hidden as it will
		 * become visible and properly set up when function
		 * _xfdashboard_quicklaunch_update_property_from_icons is called.
		 */
		favouriteWidget=xfdashboard_application_button_new_from_app_info(appInfo);
		gtk_widget_set_visible(favouriteWidget, FALSE);
		xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(favouriteWidget), "favourite-app");
		xfdashboard_actor_insert_child_before(XFDASHBOARD_ACTOR(self), favouriteWidget, priv->separatorFavouritesToDynamic);

		/* Update favourites from icon order */
		_xfdashboard_quicklaunch_update_property_from_icons(self);

		/* Send notification about new favourite added */
		notification=xfdashboard_notification_new();

		icon=xfdashboard_image_info_new_from_gicon(g_app_info_get_icon(appInfo));
		xfdashboard_notification_set_icon(notification, icon);
		xfdashboard_image_info_unref(icon);

		xfdashboard_notification_set_subject(notification,
												_("Favourite added"));
		xfdashboard_notification_set_message_va(notification,
												_("Added '%s' to favourites."),
												g_app_info_get_display_name(appInfo));

		xfdashboard_notification_send(notification);
		g_object_unref(notification);

		g_signal_emit(self, XfdashboardQuicklaunchSignals[SIGNAL_FAVOURITE_ADDED], 0, appInfo);
	}

	return(GDK_EVENT_STOP);
}

/* Action signal to remove current selected item as favourite was emitted */
static gboolean _xfdashboard_quicklaunch_selection_remove_favourite(XfdashboardQuicklaunch *self,
																	XfdashboardFocusable *inSource,
																	const gchar *inAction)
{
	XfdashboardQuicklaunchPrivate	*priv;
	GtkWidget						*currentSelection;
	GtkWidget						*newSelection;
	GAppInfo						*appInfo;
	XfdashboardNotification			*notification;
	XfdashboardImageInfo			*icon;

	g_return_val_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self), GDK_EVENT_PROPAGATE);
	g_return_val_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(inSource), GDK_EVENT_PROPAGATE);

	priv=self->priv;

	/* If this binding action was not emitted on this quicklaunch then propagate
	 * event because there might be another quicklaunch which will handle it.
	 */
	if(XFDASHBOARD_QUICKLAUNCH(inSource)!=self) return(GDK_EVENT_PROPAGATE);

	/* Check if current selection in this quicklaunch is a favourite */
	currentSelection=xfdashboard_focusable_get_selection(inSource);
	if(!currentSelection)
	{
		XFDASHBOARD_DEBUG(self, ACTOR,
							"Source widget %s has no selection so no favourite can be removed.",
							G_OBJECT_TYPE_NAME(inSource));
		return(GDK_EVENT_STOP);
	}

	if(!XFDASHBOARD_IS_APPLICATION_BUTTON(currentSelection))
	{
		XFDASHBOARD_DEBUG(self, ACTOR,
							"Current selection at source widget %s has type %s but only selections of type %s can be removed.",
							G_OBJECT_TYPE_NAME(inSource),
							G_OBJECT_TYPE_NAME(currentSelection),
							g_type_name(XFDASHBOARD_TYPE_APPLICATION_BUTTON));
		return(GDK_EVENT_STOP);
	}

	if(priv->dragPreviewIcon && currentSelection==priv->dragPreviewIcon)
	{
		XFDASHBOARD_DEBUG(self, ACTOR,
							"Current selection at source widget %s is %s which is the drag preview icon which cannot be removed.",
							G_OBJECT_TYPE_NAME(inSource),
							G_OBJECT_TYPE_NAME(currentSelection));
		return(GDK_EVENT_STOP);
	}

	/* Get application information */
	appInfo=xfdashboard_application_button_get_app_info(XFDASHBOARD_APPLICATION_BUTTON(currentSelection));

	if(appInfo)
	{
		/* Notify about removal of favourite icon */
		notification=xfdashboard_notification_new();

		icon=xfdashboard_image_info_new_from_gicon(g_app_info_get_icon(appInfo));
		xfdashboard_notification_set_icon(notification, icon);
		xfdashboard_image_info_unref(icon);

		xfdashboard_notification_set_subject(notification,
												_("Favourite removed"));
		xfdashboard_notification_set_message_va(notification,
												_("Removed '%s' from favourites."),
												g_app_info_get_display_name(appInfo));

		xfdashboard_notification_send(notification);
		g_object_unref(notification);

		/* Emit signal */
		g_signal_emit(self, XfdashboardQuicklaunchSignals[SIGNAL_FAVOURITE_REMOVED], 0, appInfo);
	}

	/* Select previous or next widget in quicklaunch if the favourite going to
	 * be removed is the currently selected one.
	 */
	newSelection=gtk_widget_get_next_sibling(currentSelection);
	if(!newSelection) newSelection=gtk_widget_get_prev_sibling(currentSelection);
	if(!newSelection) newSelection=gtk_widget_get_last_child(GTK_WIDGET(self));

	if(newSelection)
	{
		xfdashboard_focusable_set_selection(XFDASHBOARD_FOCUSABLE(self), newSelection);
	}

	/* Remove widget from this quicklaunch */
	gtk_widget_unparent(currentSelection);

	/* Re-add removed favourite as dynamically added application button
	 * for non-favourites apps when it is still running.
	 */
	if(appInfo &&
		xfdashboard_application_tracker_is_running_by_app_info(priv->appTracker, appInfo))
	{
		GtkWidget					*widget;

		widget=_xfdashboard_quicklaunch_create_dynamic_widget(self, appInfo);
		gtk_widget_set_visible(widget, TRUE);
		xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), widget);
	}

	/* Update favourites from icon order */
	_xfdashboard_quicklaunch_update_property_from_icons(self);

	/* Action handled */
	return(GDK_EVENT_STOP);
}

/* Action signal to move current selected item to reorder items was emitted */
static gboolean _xfdashboard_quicklaunch_favourite_reorder_selection(XfdashboardQuicklaunch *self,
																		GtkPositionType inDirection)
{
	XfdashboardQuicklaunchPrivate	*priv;
	GtkWidget						*currentSelection;
	GtkWidget						*newSelection;
	GtkOrientation					orientation;

	g_return_val_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self), GDK_EVENT_PROPAGATE);
	g_return_val_if_fail(inDirection<=GTK_POS_BOTTOM, GDK_EVENT_PROPAGATE);

	priv=self->priv;

	/* Determine expected orientation of quicklaunch */
	if(inDirection==GTK_POS_LEFT ||
		inDirection==GTK_POS_RIGHT)
	{
		orientation=GTK_ORIENTATION_HORIZONTAL;
	}
		else orientation=GTK_ORIENTATION_VERTICAL;

	/* Orientation of quicklaunch must match orientation of direction to which
	 * we should reorder item.
	 */
	if(priv->orientation!=orientation)
	{
		XFDASHBOARD_DEBUG(self, ACTOR,
							"Source widget %s does not have expected orientation.",
							G_OBJECT_TYPE_NAME(self));
		return(GDK_EVENT_STOP);
	}

	/* Check if current selection in this quicklaunch is a favourite */
	currentSelection=xfdashboard_focusable_get_selection(XFDASHBOARD_FOCUSABLE(self));
	if(!currentSelection)
	{
		XFDASHBOARD_DEBUG(self, ACTOR,
							"Source widget %s has no selection so no favourite can be reordered.",
							G_OBJECT_TYPE_NAME(self));
		return(GDK_EVENT_STOP);
	}

	if(!XFDASHBOARD_IS_APPLICATION_BUTTON(currentSelection))
	{
		XFDASHBOARD_DEBUG(self, ACTOR,
							"Current selection at source widget %s has type %s but only selections of type %s can be reordered.",
							G_OBJECT_TYPE_NAME(self),
							G_OBJECT_TYPE_NAME(currentSelection),
							g_type_name(XFDASHBOARD_TYPE_APPLICATION_BUTTON));
		return(GDK_EVENT_STOP);
	}

	if(!xfdashboard_stylable_has_class(XFDASHBOARD_STYLABLE(currentSelection), "favourite-app"))
	{
		XFDASHBOARD_DEBUG(self, ACTOR,
							"Current selection at source widget %s is not a favourite and cannot be reordered.",
							G_OBJECT_TYPE_NAME(self));
		return(GDK_EVENT_STOP);
	}

	if(priv->dragPreviewIcon && currentSelection==priv->dragPreviewIcon)
	{
		XFDASHBOARD_DEBUG(self, ACTOR,
							"Current selection at source widget %s is %s which is the drag preview icon which cannot be reordered.",
							G_OBJECT_TYPE_NAME(self),
							G_OBJECT_TYPE_NAME(currentSelection));
		return(GDK_EVENT_STOP);
	}

	/* Find new position and check if current selection can be moved to this new
	 * position. The current selection cannot be moved if it is already at the
	 * beginning or the end and it cannot bypass a widget of type
	 * XfdashboardButton which is used by any non favourite widget like "switch"
	 * button, trash button etc. or GtkWidget used by separators. Favourites or
	 * dynamic non-favourites use widgets of type XfdashboardApplicationButton.
	 * So each non-favourite button cannot get into favourites area and vice
	 * versa.
	 */
	if(inDirection==GTK_POS_LEFT ||
		inDirection==GTK_POS_TOP)
	{
		newSelection=gtk_widget_get_prev_sibling(currentSelection);
	}
		else newSelection=gtk_widget_get_next_sibling(currentSelection);

	if(!newSelection)
	{
		XFDASHBOARD_DEBUG(self, ACTOR,
							"Current selection %s at source widget %s is already at end of list",
							G_OBJECT_TYPE_NAME(currentSelection),
							G_OBJECT_TYPE_NAME(self));
		return(GDK_EVENT_STOP);
	}

	if(!XFDASHBOARD_IS_APPLICATION_BUTTON(newSelection))
	{
		XFDASHBOARD_DEBUG(self, ACTOR,
							"Current selection %s at source widget %s cannot be moved because it is blocked by %s.",
							G_OBJECT_TYPE_NAME(currentSelection),
							G_OBJECT_TYPE_NAME(self),
							G_OBJECT_TYPE_NAME(newSelection));
		return(GDK_EVENT_STOP);
	}

	/* Move current selection to new position */
	if(inDirection==GTK_POS_LEFT ||
		inDirection==GTK_POS_TOP)
	{
		xfdashboard_actor_insert_child_before(XFDASHBOARD_ACTOR(self),
												currentSelection,
												newSelection);
	}
		else
		{
			xfdashboard_actor_insert_child_after(XFDASHBOARD_ACTOR(self),
													currentSelection,
													newSelection);
		}

	/* Update favourites from icon order */
	_xfdashboard_quicklaunch_update_property_from_icons(self);

	/* Action handled */
	return(GDK_EVENT_STOP);
}

static gboolean _xfdashboard_quicklaunch_favourite_reorder_left(XfdashboardQuicklaunch *self,
																XfdashboardFocusable *inSource,
																const gchar *inAction)
{
	return(_xfdashboard_quicklaunch_favourite_reorder_selection(self, GTK_POS_LEFT));
}

static gboolean _xfdashboard_quicklaunch_favourite_reorder_right(XfdashboardQuicklaunch *self,
																	XfdashboardFocusable *inSource,
																	const gchar *inAction)
{
	return(_xfdashboard_quicklaunch_favourite_reorder_selection(self, GTK_POS_RIGHT));
}

static gboolean _xfdashboard_quicklaunch_favourite_reorder_up(XfdashboardQuicklaunch *self,
																XfdashboardFocusable *inSource,
																const gchar *inAction)
{
	return(_xfdashboard_quicklaunch_favourite_reorder_selection(self, GTK_POS_TOP));
}

static gboolean _xfdashboard_quicklaunch_favourite_reorder_down(XfdashboardQuicklaunch *self,
																XfdashboardFocusable *inSource,
																const gchar *inAction)
{
	return(_xfdashboard_quicklaunch_favourite_reorder_selection(self, GTK_POS_BOTTOM));
}

/* An application was started or quitted */
static void _xfdashboard_quicklaunch_on_app_tracker_state_changed(XfdashboardQuicklaunch *self,
																	const gchar *inDesktopID,
																	gboolean inIsRunning,
																	gpointer inUserData)
{
	XfdashboardQuicklaunchPrivate	*priv;
	GAppInfo						*appInfo;
	GtkWidget						*widget;

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));
	g_return_if_fail(XFDASHBOARD_IS_APPLICATION_TRACKER(inUserData));

	priv=self->priv;

	/* Get application information for desktop id */
	appInfo=xfdashboard_application_database_lookup_desktop_id(priv->appDB, inDesktopID);
	if(!appInfo)
	{
		XFDASHBOARD_DEBUG(self, APPLICATIONS,
							"Unknown desktop ID '%s' changed state to '%s'",
							inDesktopID,
							inIsRunning ? "running" : "stopped");
		return;
	}

	/* If application is now running and no widget exists for it,
	 * then create an application button but mark it as dynamically added.
	 */
	if(inIsRunning)
	{
		/* Find widget for application which changed running state */
		widget=_xfdashboard_quicklaunch_get_widget_for_appinfo(self, appInfo);

		/* Create application button, mark it as dynamically added and
		 * add it to quicklaunch.
		 */
		if(!widget)
		{
			widget=_xfdashboard_quicklaunch_create_dynamic_widget(self, appInfo);
			xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), widget);

			XFDASHBOARD_DEBUG(self, ACTOR,
								"Created dynamic widget %p for newly running desktop ID '%s'",
								widget,
								inDesktopID);
		}
	}

	/* If application is now stopped and an widget exists for it and it is
	 * marked as dynamically added, then destroy it.
	 */
	if(!inIsRunning)
	{
		/* Find widget for application which changed running state */
		widget=_xfdashboard_quicklaunch_get_widget_for_appinfo(self, appInfo);

		/* If widget exists and is marked as dynamically added, destroy it */
		if(widget)
		{
			if(xfdashboard_stylable_has_class(XFDASHBOARD_STYLABLE(widget), "dynamic-app"))
			{
				XFDASHBOARD_DEBUG(self, ACTOR,
									"Destroying dynamic widget %p for stopped desktop ID '%s'",
									widget,
									inDesktopID);

				gtk_widget_unparent(widget);
			}
		}
	}
}

/* Get preferred size in same orientation as quicklaunch */
static void _xfdashboard_quicklaunch_get_preferred_same_orientation(XfdashboardQuicklaunch *self,
																	GtkOrientation inOrientation,
																	gint inForOppositeSize,
																	gint *outMinimumSize,
																	gint *outNaturalSize,
																	gfloat *outMininumScale,
																	gfloat *outNaturalScale)
{
	XfdashboardQuicklaunchPrivate	*priv;
	gint							minSize, naturalSize;
	GtkOrientation					oppositeOrientation;
	gint							numberChildren;
	gfloat							scaleMin, scaleNatural;
	gint							maxUnscaledMinSize, maxUnscaledNaturalSize;
	GtkWidget						*child;
	gint							childMinSize, childNaturalSize;

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));
	g_return_if_fail(inOrientation==GTK_ORIENTATION_HORIZONTAL || inOrientation==GTK_ORIENTATION_VERTICAL);
	g_return_if_fail(inForOppositeSize>=-1);

	priv=self->priv;

	/* Initialize scaling for minimum and natural size */
	scaleMin=scaleNatural=1.0f;

	/* Determine opposite orientation of given orientation */
	oppositeOrientation=(inOrientation==GTK_ORIENTATION_HORIZONTAL ? GTK_ORIENTATION_VERTICAL : GTK_ORIENTATION_HORIZONTAL);

	/* If a size was requested, iterate through all children and count all
	 * visible children and determine the maximum of their unscaled minimum and
	 * natural size to calculate scaling.
	 */
	if(inForOppositeSize>=0)
	{
		/* Iterate through all children and count all visible ones and determine
		 * the maximum of minimum and natural size.
		 */
		numberChildren=0;
		maxUnscaledMinSize=maxUnscaledNaturalSize=0;
		for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
		{
			/* Only check visible children */
			if(!xfdashboard_actor_should_layout(GTK_WIDGET(child))) continue;

			/* Skip children being dragged */
			if(_xfdashboard_quicklaunch_child_is_dragged(self, child)) continue;

			/* Get sizes of child */
			gtk_widget_measure(child, oppositeOrientation, -1, &childMinSize, &childNaturalSize, NULL, NULL);

			/* Determine current unscaled minimum and natural size */
			maxUnscaledMinSize=MAX(maxUnscaledMinSize, childMinSize);
			maxUnscaledNaturalSize=MAX(maxUnscaledNaturalSize, childNaturalSize);

			/* Count visible children */
			numberChildren++;
		}

		/* Calculate scaling for minimum and natural size */
		scaleMin=MIN((gfloat)maxUnscaledMinSize/(gfloat)inForOppositeSize, 1.0f);
		scaleNatural=MIN((gfloat)maxUnscaledNaturalSize/(gfloat)inForOppositeSize, 1.0f);
	}

	/* Iterate through visible children and determine minimum and natural size
	 * but respect scaling.
	 */
	numberChildren=0;
	minSize=naturalSize=0;
	for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Only check visible children */
		if(!xfdashboard_actor_should_layout(GTK_WIDGET(child))) continue;

		/* Skip children being dragged */
		if(_xfdashboard_quicklaunch_child_is_dragged(self, child)) continue;

		/* Get sizes of child */
		gtk_widget_measure(child, inOrientation, -1, &childMinSize, &childNaturalSize, NULL, NULL);

		/* Determine heights */
		minSize+=(childMinSize*scaleMin);
		naturalSize+=(childNaturalSize*scaleNatural);

		/* Count visible children */
		numberChildren++;
	}

	/* Add spacing between children */
	if(numberChildren>0)
	{
		minSize+=(numberChildren-1)*priv->spacing;
		naturalSize+=(numberChildren-1)*priv->spacing;
	}

	/* Store sizes and scales computed */
	if(outMinimumSize) *outMinimumSize=minSize;
	if(outNaturalSize) *outNaturalSize=naturalSize;
	if(outMininumScale) *outMininumScale=scaleMin;
	if(outNaturalScale) *outNaturalScale=scaleNatural;
}

/* Get preferred size in opposite orientation of quicklaunch */
static void _xfdashboard_quicklaunch_get_preferred_opposite_orientation(XfdashboardQuicklaunch *self,
																		GtkOrientation inOrientation,
																		gint inForOppositeSize,
																		gint *outMinimumSize,
																		gint *outNaturalSize,
																		gfloat *outMininumScale,
																		gfloat *outNaturalScale)
{
	XfdashboardQuicklaunchPrivate	*priv;
	gint							minSize, naturalSize;
	GtkOrientation					oppositeOrientation;
	gint							numberChildren;
	gfloat							scaleMin, scaleNatural;
	gint							unscaledMinSize, unscaledNaturalSize;
	GtkWidget						*child;
	gint							childMinSize, childNaturalSize;

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));
	g_return_if_fail(inOrientation==GTK_ORIENTATION_HORIZONTAL || inOrientation==GTK_ORIENTATION_VERTICAL);
	g_return_if_fail(inForOppositeSize>=-1);

	priv=self->priv;

	/* Initialize scaling for minimum and natural size */
	scaleMin=scaleNatural=1.0f;

	/* Determine opposite orientation of given orientation */
	oppositeOrientation=(inOrientation==GTK_ORIENTATION_HORIZONTAL ? GTK_ORIENTATION_VERTICAL : GTK_ORIENTATION_HORIZONTAL);

	/* If a size was requested, iterate through all children and count all
	 * visible children and determine their total unscaled minimum and natural
	 * size to calculate scaling.
	 */
	if(inForOppositeSize>=0)
	{
		/* Iterate through all children and count all visible ones and determine
		 * the maximum of minimum and natural size.
		 */
		numberChildren=0;
		unscaledMinSize=unscaledNaturalSize=0;
		for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
		{
			/* Only check visible children */
			if(!xfdashboard_actor_should_layout(GTK_WIDGET(child))) continue;

			/* Skip children being dragged */
			if(_xfdashboard_quicklaunch_child_is_dragged(self, child)) continue;

			/* Get sizes of child */
			gtk_widget_measure(child, inOrientation, -1, &childMinSize, &childNaturalSize, NULL, NULL);

			/* Determine current unscaled minimum and natural size */
			unscaledMinSize+=childMinSize;
			unscaledNaturalSize+=childNaturalSize;

			/* Count visible children */
			numberChildren++;
		}

		/* Remove spacing between children from requested size which is the real
		 * space all items of quicklaunch occupy.
		 */
		if(numberChildren>0)
		{
			inForOppositeSize-=(numberChildren-1)*priv->spacing;
			inForOppositeSize=MAX(inForOppositeSize, 1);
		}

		/* Calculate scaling for minimum and natural size */
		scaleMin=MIN((gfloat)inForOppositeSize/(gfloat)unscaledMinSize, 1.0f);
		scaleNatural=MIN((gfloat)inForOppositeSize/(gfloat)unscaledNaturalSize, 1.0f);
	}

	/* Iterate through visible children and determine minimum and natural size
	 * but respect scaling.
	 */
	numberChildren=0;
	minSize=naturalSize=0;
	for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Only check visible children */
		if(!xfdashboard_actor_should_layout(GTK_WIDGET(child))) continue;

		/* Skip children being dragged */
		if(_xfdashboard_quicklaunch_child_is_dragged(self, child)) continue;

		/* Get sizes of child */
		gtk_widget_measure(child, oppositeOrientation, -1, &childMinSize, &childNaturalSize, NULL, NULL);

		/* Determine heights */
		minSize=MAX(minSize, childMinSize*scaleMin);
		naturalSize=MAX(naturalSize, childNaturalSize*scaleNatural);

		/* Count visible children */
		numberChildren++;
	}

	/* Store sizes and scales computed */
	if(outMinimumSize) *outMinimumSize=minSize;
	if(outNaturalSize) *outNaturalSize=naturalSize;
	if(outMininumScale) *outMininumScale=scaleMin;
	if(outNaturalScale) *outNaturalScale=scaleNatural;
}

/* Update visibility of show applications button */
static void _xfdashboard_quicklaunch_update_show_apps_visibility(XfdashboardQuicklaunch *self)
{
	XfdashboardQuicklaunchPrivate		*priv;
	gboolean							visible;

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));

	priv=self->priv;

	/* Determine if show application button should be shown or hidden */
	visible=_xfdashboard_quicklaunch_should_show_apps_visible(self);
	gtk_widget_set_visible(priv->appsButton, visible);
}

/* Update state of show applications button */
static void _xfdashboard_quicklaunch_update_show_apps_state(XfdashboardQuicklaunch *self)
{
	XfdashboardQuicklaunchPrivate		*priv;
	XfdashboardView						*activeView;
	gboolean							toggleState;

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));

	priv=self->priv;

	/* Update stete only if a view embedder was set to retrieve current view */
	if(priv->appsButtonViewEmbedder)
	{
		/* Determine which view is current active */
		activeView=xfdashboard_view_embeddable_get_active_view(priv->appsButtonViewEmbedder);

		/* If active view is the application view then set toggle state of
		 * applications button otherwise unset it.
		 */
		if(g_strcmp0(xfdashboard_view_get_id(activeView), priv->applicationsViewID)==0) toggleState=TRUE;
			else toggleState=FALSE;
		xfdashboard_toggle_button_set_toggle_state(XFDASHBOARD_TOGGLE_BUTTON(priv->appsButton), toggleState);

		/* If a search is in progress, add class for running search. Otherwise
		 * remove the class.
		 */
		if(xfdashboard_search_context_get_active(priv->searchContext))
		{
			xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(priv->appsButton), "search-active");
		}
			else
			{
				xfdashboard_stylable_remove_class(XFDASHBOARD_STYLABLE(priv->appsButton), "search-active");
			}
	}
}

/* Called whenever the active search state at search manager changed */
static void _xfdashboard_quicklaunch_on_search_active_state_changed(XfdashboardQuicklaunch *self,
																	gpointer inUserData)
{
	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));

	_xfdashboard_quicklaunch_update_show_apps_state(self);
}

/* Called whenever the toggle state of application buttons changed */
static void _xfdashboard_quicklaunch_on_apps_button_toggle(XfdashboardQuicklaunch *self,
															gpointer inUserData)
{
	XfdashboardQuicklaunchPrivate		*priv;
	gboolean							toggled;
	gboolean							newToggleState;
	const gchar							*switchToView;
	GList								*views;
	GList								*iter;
	XfdashboardView						*view;

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));

	priv=self->priv;

	/* We can only toggle the state, if a view embedder for applications button
	 * was set.
	 */
	if(!priv->appsButtonViewEmbedder)
	{
		g_warning("Cannot toggle state of applications button at %s because no view embedder was set",
					G_OBJECT_TYPE_NAME(self));
		return;
	}

	/* Get current state of toggle */
	toggled=xfdashboard_toggle_button_get_toggle_state(XFDASHBOARD_TOGGLE_BUTTON(priv->appsButton));

	/* If toggle state is set, then unset it and determine if windows or search
	 * view should be shown.
	 */
	if(toggled)
	{
		/* Unset toggle state */
		newToggleState=FALSE;

		/* If search is in progress, switch to search view, otherwise switch to
		 * windows view.
		 */
		if(xfdashboard_search_context_get_active(priv->searchContext)) switchToView=priv->searchViewID;
			else switchToView=priv->windowsViewID;
	}
		/* Otherwise the toggle state is unset and should be set, which will
		 * activate the applications view.
		 */
		else
		{
			/* Set toggle state */
			newToggleState=TRUE;

			/* Switch to applications view */
			switchToView=priv->applicationsViewID;
		}

	/* Iterate through list of views of view embedder of applications buttons
	 * and lookup the view to switch to and activate this view.
	 */
	views=xfdashboard_view_embeddable_get_views(priv->appsButtonViewEmbedder);
	for(iter=views; iter; iter=g_list_next(iter))
	{
		/* Get currently iterated view */
		if(!iter->data || !XFDASHBOARD_IS_VIEW(iter->data)) continue;

		/* Check if the currently iterated view is the one to switch to */
		view=XFDASHBOARD_VIEW(iter->data);
		if(g_strcmp0(xfdashboard_view_get_id(view), switchToView)==0)
		{
			/* Switch to view as it was found */
			xfdashboard_view_embeddable_set_active_view(priv->appsButtonViewEmbedder, view);

			/* Also set toggle state now as we have switch to new view */
			xfdashboard_toggle_button_set_toggle_state(XFDASHBOARD_TOGGLE_BUTTON(priv->appsButton), newToggleState);
			break;
		}
	}
	g_list_free(views);
}

/* Called whenever the views in view-embeding actor changes, i.e. a view was
 * added or removed.
 */
static void _xfdashboard_quicklaunch_on_apps_button_views_changed(XfdashboardQuicklaunch *self,
																gpointer inUserData)
{
	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));

	_xfdashboard_quicklaunch_update_show_apps_state(self);
}

/* Sets the XfdashboardViewEmbeddable whose views to manage and to get notified
 * about changes for show application button.
 */
static void _xfdashboard_quicklaunch_set_show_apps_view_embedder(XfdashboardQuicklaunch *self, XfdashboardViewEmbeddable *inViewEmbedder)
{
	XfdashboardQuicklaunchPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));
	g_return_if_fail(XFDASHBOARD_IS_VIEW_EMBEDDABLE(inViewEmbedder));

	priv=self->priv;

	/* Only set new value if it differs from current value */
	if(priv->appsButtonViewEmbedder!=inViewEmbedder)
	{
		/* Release old view embedder actor if available */
		if(priv->appsButtonViewEmbedder)
		{
			XFDASHBOARD_DEBUG(self, ACTOR,
								"Disonnecting quicklaunch %s from view-embedding actor %s as it will be replaced",
								G_OBJECT_TYPE_NAME(self),
								G_OBJECT_TYPE_NAME(priv->appsButtonViewEmbedder));

			/* Release old view-embedding actor */
			if(priv->appsButtonActiveViewChangedID)
			{
				g_signal_handler_disconnect(priv->appsButtonViewEmbedder, priv->appsButtonActiveViewChangedID);
				priv->appsButtonActiveViewChangedID=0;
			}

			g_object_unref(priv->appsButtonViewEmbedder);
			priv->appsButtonViewEmbedder=NULL;
		}

		/* Set new value */
		priv->appsButtonViewEmbedder=XFDASHBOARD_VIEW_EMBEDDABLE(g_object_ref(inViewEmbedder));
		priv->appsButtonActiveViewChangedID=
			g_signal_connect_swapped(priv->appsButtonViewEmbedder,
										"active-view-changed",
										G_CALLBACK(_xfdashboard_quicklaunch_on_apps_button_views_changed),
										self);

		XFDASHBOARD_DEBUG(self, ACTOR,
							"Connecting quicklaunch %s to new view-embedding actor %s",
							G_OBJECT_TYPE_NAME(self),
							G_OBJECT_TYPE_NAME(priv->appsButtonViewEmbedder));

		/* Update show applications button state and visibility */
		_xfdashboard_quicklaunch_update_show_apps_visibility(self);
		_xfdashboard_quicklaunch_update_show_apps_state(self);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardQuicklaunchProperties[PROP_SHOW_APPS_VIEW_EMBEDDER]);
	}
}

/* Set applications view ID to manage */
static void _xfdashboard_quicklaunch_set_applications_view_id(XfdashboardQuicklaunch *self,
																const gchar *inID)
{
	XfdashboardQuicklaunchPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));
	g_return_if_fail(inID && *inID);

	priv=self->priv;

	/* Set value if changed */
	if(g_strcmp0(priv->applicationsViewID, inID)!=0)
	{
		/* Release old value */
		if(priv->applicationsViewID)
		{
			g_free(priv->applicationsViewID);
			priv->applicationsViewID=NULL;
		}

		/* Set new value */
		priv->applicationsViewID=g_strdup(inID);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardQuicklaunchProperties[PROP_APPLICATIONS_VIEW_ID]);
	}
}

/* Set windows view ID to manage */
static void _xfdashboard_quicklaunch_set_windows_view_id(XfdashboardQuicklaunch *self,
															const gchar *inID)
{
	XfdashboardQuicklaunchPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));
	g_return_if_fail(inID && *inID);

	priv=self->priv;

	/* Set value if changed */
	if(g_strcmp0(priv->windowsViewID, inID)!=0)
	{
		/* Release old value */
		if(priv->windowsViewID)
		{
			g_free(priv->windowsViewID);
			priv->windowsViewID=NULL;
		}

		/* Set new value */
		priv->windowsViewID=g_strdup(inID);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardQuicklaunchProperties[PROP_WINDOWS_VIEW_ID]);
	}
}

/* Set search view ID to manage */
static void _xfdashboard_quicklaunch_set_search_view_id(XfdashboardQuicklaunch *self,
														const gchar *inID)
{
	XfdashboardQuicklaunchPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));
	g_return_if_fail(inID && *inID);

	priv=self->priv;

	/* Set value if changed */
	if(g_strcmp0(priv->searchViewID, inID)!=0)
	{
		/* Release old value */
		if(priv->searchViewID)
		{
			g_free(priv->searchViewID);
			priv->searchViewID=NULL;
		}

		/* Set new value */
		priv->searchViewID=g_strdup(inID);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardQuicklaunchProperties[PROP_SEARCH_VIEW_ID]);
	}
}

/* Set search context ID this quicklaunch is associated to which is used to
 * determine if a search request is running or not.
 */
static void _xfdashboard_quicklaunch_set_search_context_id(XfdashboardQuicklaunch *self,
															const gchar *inID)
{
	XfdashboardQuicklaunchPrivate		*priv;
	XfdashboardSearchManager			*searchManager;

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));
	g_return_if_fail(inID);

	priv=self->priv;

	/* Set value if changed */
	if(g_strcmp0(priv->searchContextID, inID)!=0)
	{
		/* Release old value */
		if(priv->searchContext)
		{
			g_signal_handlers_disconnect_by_data(priv->searchContext, self);
			g_object_unref(priv->searchContext);
			priv->searchContext=NULL;
		}

		if(priv->searchContextID)
		{
			g_free(priv->searchContextID);
			priv->searchContextID=NULL;
		}

		/* Set new value */
		priv->searchContextID=g_strdup(inID);

		/* Get new search context from search manager and connect signals to get
		 * notified about active state changes.
		 */
		searchManager=xfdashboard_core_get_search_manager();

		priv->searchContext=xfdashboard_search_manager_get_context_for_widget(searchManager,
																				priv->searchContextID,
																				GTK_WIDGET(self));
		g_signal_connect_swapped(priv->searchContext,
									"active-changed",
									G_CALLBACK(_xfdashboard_quicklaunch_on_search_active_state_changed),
									self);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardQuicklaunchProperties[PROP_SEARCH_CONTEXT_ID]);
	}
}


/* IMPLEMENTATION: XfdashboardActor */

/* Get preferred width of widget */
static void _xfdashboard_quicklaunch_get_preferred_width(XfdashboardActor *inActor,
															gint inForHeight,
															gint *outMinimumWidth,
															gint *outNaturalWidth)
{
	XfdashboardQuicklaunch			*self;
	XfdashboardQuicklaunchPrivate	*priv;
	gint							minWidth, naturalWidth;

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(inActor));
	g_return_if_fail(inForHeight>=-1);

	self=XFDASHBOARD_QUICKLAUNCH(inActor);
	priv=self->priv;

	/* Set up default values */
	minWidth=naturalWidth=0;

	/* Determine width for horizontal (same) orientation ... */
	if(priv->orientation==GTK_ORIENTATION_HORIZONTAL)
	{
		_xfdashboard_quicklaunch_get_preferred_same_orientation(self, priv->orientation, inForHeight, &minWidth, &naturalWidth, NULL, NULL);
	}
		/* ... otherwise determine width for vertical (opposite) orientation */
		else
		{
			_xfdashboard_quicklaunch_get_preferred_opposite_orientation(self, priv->orientation, inForHeight, &minWidth, &naturalWidth, NULL, NULL);
		}

	/* Store sizes computed */
	if(outMinimumWidth) *outMinimumWidth=minWidth;
	if(outNaturalWidth) *outNaturalWidth=naturalWidth;
}

/* Get preferred height of widget */
static void _xfdashboard_quicklaunch_get_preferred_height(XfdashboardActor *inActor,
															gint inForWidth,
															gint *outMinimumHeight,
															gint *outNaturalHeight)
{
	XfdashboardQuicklaunch			*self;
	XfdashboardQuicklaunchPrivate	*priv;
	gint							minHeight, naturalHeight;

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(inActor));
	g_return_if_fail(inForWidth>=-1);

	self=XFDASHBOARD_QUICKLAUNCH(inActor);
	priv=self->priv;

	/* Set up default values */
	minHeight=naturalHeight=0;

	/* Determine height for horizontal orientation ... */
	if(priv->orientation==GTK_ORIENTATION_HORIZONTAL)
	{
		_xfdashboard_quicklaunch_get_preferred_opposite_orientation(self, priv->orientation, inForWidth, &minHeight, &naturalHeight, NULL, NULL);
	}
		/* ... otherwise determine width for vertical (opposite) orientation */
		else
		{
			_xfdashboard_quicklaunch_get_preferred_same_orientation(self, priv->orientation, inForWidth, &minHeight, &naturalHeight, NULL, NULL);
		}

	/* Store sizes computed */
	if(outMinimumHeight) *outMinimumHeight=minHeight;
	if(outNaturalHeight) *outNaturalHeight=naturalHeight;
}

/* Allocate position and size of widget and its children */
static void _xfdashboard_quicklaunch_allocate(XfdashboardActor *inActor,
												const GtkAllocation *inAllocation,
												gint inBaseline)
{
	XfdashboardQuicklaunch			*self;
	XfdashboardQuicklaunchPrivate	*priv;
	gint							numberChildren;
	gint							unscaledMinSize, unscaledNaturalSize;
	gfloat							scale;
	GtkWidget						*child;
	gint							childMinSize, childNaturalSize;
	gint							allocationSize;
	GtkAllocation					childAllocation;
	GtkRequisition					childSize;

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(inActor));
	g_return_if_fail(inAllocation!=NULL);

	self=XFDASHBOARD_QUICKLAUNCH(inActor);
	priv=self->priv;

	/* Iterate through all children, count all visible children and determine
	 * their total unscaled minimum and natural size to calculate scaling.
	 */
	numberChildren=0;
	unscaledMinSize=unscaledNaturalSize=0;
	for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Only check visible children */
		if(!xfdashboard_actor_should_layout(GTK_WIDGET(child))) continue;

		/* Skip children being dragged */
		if(_xfdashboard_quicklaunch_child_is_dragged(self, child)) continue;

		/* Get sizes of child */
		gtk_widget_measure(child, priv->orientation, -1, &childMinSize, &childNaturalSize, NULL, NULL);

		/* Determine current unscaled minimum and natural size */
		unscaledMinSize+=childMinSize;
		unscaledNaturalSize+=childNaturalSize;

		/* Count visible children */
		numberChildren++;
	}

	/* Remove spacing between children from allocation size which is the real
	 * space all items of quicklaunch can occupy.
	 */
	if(priv->orientation==GTK_ORIENTATION_HORIZONTAL) allocationSize=inAllocation->width;
		else allocationSize=inAllocation->height;

	if(numberChildren>0)
	{
		allocationSize-=(numberChildren-1)*priv->spacing;
		allocationSize=MAX(allocationSize, 1);
	}

	/* Calculate scaling for minimum and natural size */
	scale=MIN((gfloat)allocationSize/(gfloat)unscaledNaturalSize, 1.0f);

	/* Iterate through all visible children and calculate their new position and
	 * size with scaling.
	 */
	childAllocation.x=inAllocation->x;
	childAllocation.y=inAllocation->y;

	for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Only handle visible children */
		if(!xfdashboard_actor_should_layout(GTK_WIDGET(child))) continue;

		/* Skip children being dragged */
		if(_xfdashboard_quicklaunch_child_is_dragged(self, child)) continue;

		/* Calculate new size of child and apply scale factor */
		gtk_widget_get_preferred_size(child, NULL, &childSize);
		childAllocation.width=childSize.width*scale;
		childAllocation.height=childSize.height*scale;

		/* Allocate child and set up for next child */
		if(priv->orientation==GTK_ORIENTATION_HORIZONTAL)
		{
			/* Center child vertically */
			childAllocation.y=inAllocation->y+(inAllocation->height/2)-(childAllocation.height/2);

			/* Allocate child */
			gtk_widget_size_allocate(child, &childAllocation, inBaseline);

			/* Set up for next child */
			childAllocation.x+=childAllocation.width+priv->spacing;
		}
			else
			{
				/* Center child horizontally */
				childAllocation.x=inAllocation->x+(inAllocation->width/2)-(childAllocation.width/2);

				/* Allocate child */
				gtk_widget_size_allocate(child, &childAllocation, inBaseline);

				/* Set up for next child */
				childAllocation.y+=childAllocation.height+priv->spacing;
			}
	}
}


/* IMPLEMENTATION: GtkWidget */

/* Determine width-for-height or height-for-width request mode */
static GtkSizeRequestMode _xfdashboard_quicklaunch_get_request_mode(GtkWidget *inWidget)
{
	XfdashboardQuicklaunch			*self=XFDASHBOARD_QUICKLAUNCH(inWidget);
	XfdashboardQuicklaunchPrivate	*priv=self->priv;
	GtkSizeRequestMode				requestMode;

	/* Determine request mode */
	if(priv->orientation==GTK_ORIENTATION_HORIZONTAL) requestMode=GTK_SIZE_REQUEST_HEIGHT_FOR_WIDTH;
		else requestMode=GTK_SIZE_REQUEST_WIDTH_FOR_HEIGHT;

	return(requestMode);
}


/* IMPLEMENTATION: Interface XfdashboardFocusable */

/* Determine if this widget supports selection */
static gboolean _xfdashboard_quicklaunch_focusable_supports_selection(XfdashboardFocusable *inFocusable)
{
	g_return_val_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(inFocusable), FALSE);

	/* This widget supports selection */
	return(TRUE);
}

/* Set new selection */
static gboolean _xfdashboard_quicklaunch_focusable_set_selection(XfdashboardFocusable *inFocusable,
																	GtkWidget *inSelection)
{
	XfdashboardQuicklaunch				*self;

	g_return_val_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(inFocusable), FALSE);
	g_return_val_if_fail(!inSelection || GTK_IS_WIDGET(inSelection), FALSE);

	self=XFDASHBOARD_QUICKLAUNCH(inFocusable);

	/* Check that selection is a child of this widget */
	if(inSelection &&
		!xfdashboard_actor_contains_child(XFDASHBOARD_ACTOR(self), inSelection))
	{
		GtkWidget						*parent;

		parent=gtk_widget_get_parent(inSelection);
		g_warning("%s is a child of %s and cannot be selected at %s",
					G_OBJECT_TYPE_NAME(inSelection),
					parent ? G_OBJECT_TYPE_NAME(parent) : "<nil>",
					G_OBJECT_TYPE_NAME(self));
	}

	/* Chain up to set new selection */
	XFDASHBOARD_FOCUSABLE_PARENT_IFACE(XFDASHBOARD_TYPE_QUICKLAUNCH)->set_selection(inFocusable, inSelection);

	/* New selection was set successfully */
	return(TRUE);
}

/* Find requested selection target depending of current selection */
static GtkWidget* _xfdashboard_quicklaunch_focusable_find_selection(XfdashboardFocusable *inFocusable,
																	GtkWidget *inSelection,
																	XfdashboardSelectionTarget inDirection)
{
	XfdashboardQuicklaunch				*self;
	XfdashboardQuicklaunchPrivate		*priv;
	GtkWidget							*selection;
	GtkWidget							*newSelection;
	gchar								*valueName;

	g_return_val_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(inFocusable), FALSE);
	g_return_val_if_fail(!inSelection || GTK_IS_WIDGET(inSelection), NULL);
	g_return_val_if_fail(inDirection>=0 && inDirection<=XFDASHBOARD_SELECTION_TARGET_NEXT, NULL);

	self=XFDASHBOARD_QUICKLAUNCH(inFocusable);
	priv=self->priv;
	selection=inSelection;
	newSelection=NULL;

	/* If there is nothing selected, select first widget and return */
	if(!inSelection)
	{
		selection=gtk_widget_get_first_child(GTK_WIDGET(self));

		valueName=xfdashboard_get_enum_value_name(XFDASHBOARD_TYPE_SELECTION_TARGET, inDirection);
		XFDASHBOARD_DEBUG(self, ACTOR,
							"No selection at %s, so select first child %s for direction %s",
							G_OBJECT_TYPE_NAME(self),
							selection ? G_OBJECT_TYPE_NAME(selection) : "<nil>",
							valueName);
		g_free(valueName);

		return(selection);
	}

	/* Check that selection is a child of this widget otherwise return NULL */
	if(!xfdashboard_actor_contains_child(XFDASHBOARD_ACTOR(self), inSelection))
	{
		GtkWidget						*parent;

		parent=gtk_widget_get_parent(inSelection);
		g_warning("Cannot lookup selection target at %s because %s is a child of %s",
					G_OBJECT_TYPE_NAME(self),
					G_OBJECT_TYPE_NAME(inSelection),
					parent ? G_OBJECT_TYPE_NAME(parent) : "<nil>");

		return(NULL);
	}

	/* Find target selection */
	switch(inDirection)
	{
		case XFDASHBOARD_SELECTION_TARGET_LEFT:
			if(priv->orientation==GTK_ORIENTATION_HORIZONTAL)
			{
				newSelection=_xfdashboard_quicklaunch_get_previous_selectable(self, inSelection);
			}
			break;

		case XFDASHBOARD_SELECTION_TARGET_RIGHT:
			if(priv->orientation==GTK_ORIENTATION_HORIZONTAL)
			{
				newSelection=_xfdashboard_quicklaunch_get_next_selectable(self, inSelection);
			}
			break;

		case XFDASHBOARD_SELECTION_TARGET_UP:
			if(priv->orientation==GTK_ORIENTATION_VERTICAL)
			{
				newSelection=_xfdashboard_quicklaunch_get_previous_selectable(self, inSelection);
			}
			break;

		case XFDASHBOARD_SELECTION_TARGET_DOWN:
			if(priv->orientation==GTK_ORIENTATION_VERTICAL)
			{
				newSelection=_xfdashboard_quicklaunch_get_next_selectable(self, inSelection);
			}
			break;

		case XFDASHBOARD_SELECTION_TARGET_FIRST:
		case XFDASHBOARD_SELECTION_TARGET_PAGE_UP:
		case XFDASHBOARD_SELECTION_TARGET_PAGE_LEFT:
			if(inDirection==XFDASHBOARD_SELECTION_TARGET_FIRST ||
				(inDirection==XFDASHBOARD_SELECTION_TARGET_PAGE_UP && priv->orientation==GTK_ORIENTATION_VERTICAL) ||
				(inDirection==XFDASHBOARD_SELECTION_TARGET_PAGE_LEFT && priv->orientation==GTK_ORIENTATION_HORIZONTAL))
			{
				newSelection=_xfdashboard_quicklaunch_get_next_selectable(self, NULL);
			}
			break;

		case XFDASHBOARD_SELECTION_TARGET_LAST:
		case XFDASHBOARD_SELECTION_TARGET_PAGE_DOWN:
		case XFDASHBOARD_SELECTION_TARGET_PAGE_RIGHT:
			if(inDirection==XFDASHBOARD_SELECTION_TARGET_LAST ||
				(inDirection==XFDASHBOARD_SELECTION_TARGET_PAGE_DOWN && priv->orientation==GTK_ORIENTATION_VERTICAL) ||
				(inDirection==XFDASHBOARD_SELECTION_TARGET_PAGE_RIGHT && priv->orientation==GTK_ORIENTATION_HORIZONTAL))
			{
				newSelection=_xfdashboard_quicklaunch_get_previous_selectable(self, NULL);
			}
			break;

		case XFDASHBOARD_SELECTION_TARGET_NEXT:
			newSelection=_xfdashboard_quicklaunch_get_next_selectable(self, inSelection);
			if(!newSelection) newSelection=_xfdashboard_quicklaunch_get_previous_selectable(self, NULL);
			break;

		default:
			{
				valueName=xfdashboard_get_enum_value_name(XFDASHBOARD_TYPE_SELECTION_TARGET, inDirection);
				g_critical("Focusable object %s does not handle selection direction of type %s.",
							G_OBJECT_TYPE_NAME(self),
							valueName);
				g_free(valueName);
			}
			break;
	}

	/* If new selection could be found override current selection with it */
	if(newSelection) selection=newSelection;

	/* Return new selection found */
	XFDASHBOARD_DEBUG(self, ACTOR,
						"Selecting %s at %s for current selection %s in direction %u",
						selection ? G_OBJECT_TYPE_NAME(selection) : "<nil>",
						G_OBJECT_TYPE_NAME(self),
						inSelection ? G_OBJECT_TYPE_NAME(inSelection) : "<nil>",
						inDirection);

	return(selection);
}

/* Activate selection */
static gboolean _xfdashboard_quicklaunch_focusable_activate_selection(XfdashboardFocusable *inFocusable,
																		GtkWidget *inSelection)
{
	XfdashboardQuicklaunch			*self;

	g_return_val_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(inFocusable), FALSE);
	g_return_val_if_fail(GTK_IS_WIDGET(inSelection), FALSE);

	self=XFDASHBOARD_QUICKLAUNCH(inFocusable);

	/* Check that selection is a child of this widget */
	if(!xfdashboard_actor_contains_child(XFDASHBOARD_ACTOR(self), inSelection))
	{
		GtkWidget					*parent;

		parent=gtk_widget_get_parent(inSelection);
		g_warning("%s is a child of %s and cannot be activated at %s",
					G_OBJECT_TYPE_NAME(inSelection),
					parent ? G_OBJECT_TYPE_NAME(parent) : "<nil>",
					G_OBJECT_TYPE_NAME(self));

		return(FALSE);
	}

	/* Activate selection */
	g_signal_emit_by_name(inSelection, "clicked");

	return(TRUE);
}

/* Interface initialization
 * Set up default functions
 */
void _xfdashboard_quicklaunch_focusable_iface_init(XfdashboardFocusableInterface *iface)
{
	iface->supports_selection=_xfdashboard_quicklaunch_focusable_supports_selection;
	iface->set_selection=_xfdashboard_quicklaunch_focusable_set_selection;
	iface->find_selection=_xfdashboard_quicklaunch_focusable_find_selection;
	iface->activate_selection=_xfdashboard_quicklaunch_focusable_activate_selection;
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_quicklaunch_dispose(GObject *inObject)
{
	XfdashboardQuicklaunch			*self=XFDASHBOARD_QUICKLAUNCH(inObject);
	XfdashboardQuicklaunchPrivate	*priv=self->priv;

	/* Release our allocated variables */
	if(priv->appsButtonViewEmbedder)
	{
		if(priv->appsButtonActiveViewChangedID)
		{
			g_signal_handler_disconnect(priv->appsButtonViewEmbedder, priv->appsButtonActiveViewChangedID);
			priv->appsButtonActiveViewChangedID=0;
		}

		g_object_unref(priv->appsButtonViewEmbedder);
		priv->appsButtonViewEmbedder=NULL;
	}

	if(priv->searchViewID)
	{
		g_free(priv->searchViewID);
		priv->searchViewID=NULL;
	}

	if(priv->windowsViewID)
	{
		g_free(priv->windowsViewID);
		priv->windowsViewID=NULL;
	}

	if(priv->applicationsViewID)
	{
		g_free(priv->applicationsViewID);
		priv->applicationsViewID=NULL;
	}

	if(priv->settingsFavouritesBinding)
	{
		g_object_unref(priv->settingsFavouritesBinding);
		priv->settingsFavouritesBinding=NULL;
	}

	if(priv->searchContext)
	{
		g_signal_handlers_disconnect_by_data(priv->searchContext, self);
		g_object_unref(priv->searchContext);
		priv->searchContext=NULL;
	}

	if(priv->searchContextID)
	{
		g_free(priv->searchContextID);
		priv->searchContextID=NULL;
	}

	if(priv->appTracker)
	{
		g_object_unref(priv->appTracker);
		priv->appTracker=NULL;
	}

	if(priv->appDB)
	{
		g_object_unref(priv->appDB);
		priv->appDB=NULL;
	}

	if(priv->favourites)
	{
		g_strfreev(priv->favourites);
		priv->favourites=NULL;
	}

	if(priv->separatorFavouritesToDynamic)
	{
		gtk_widget_unparent(priv->separatorFavouritesToDynamic);
		priv->separatorFavouritesToDynamic=NULL;
	}

	if(priv->settings)
	{
		g_object_unref(priv->settings);
		priv->settings=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_quicklaunch_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_quicklaunch_set_property(GObject *inObject,
													guint inPropID,
													const GValue *inValue,
													GParamSpec *inSpec)
{
	XfdashboardQuicklaunch			*self=XFDASHBOARD_QUICKLAUNCH(inObject);

	switch(inPropID)
	{
		case PROP_FAVOURITES:
			_xfdashboard_quicklaunch_set_favourites(self, inValue);
			break;

		case PROP_UNSCALED_ICON_SIZE:
			xfdashboard_quicklaunch_set_unscaled_icon_size(self, g_value_get_int(inValue));
			break;

		case PROP_SPACING:
			xfdashboard_quicklaunch_set_spacing(self, g_value_get_int(inValue));
			break;

		case PROP_ORIENTATION:
			xfdashboard_quicklaunch_set_orientation(self, g_value_get_enum(inValue));
			break;

		case PROP_SHOW_APPS_ENABLED:
			xfdashboard_quicklaunch_set_show_apps_enabled(self, g_value_get_boolean(inValue));
			break;

		case PROP_SHOW_APPS_VIEW_EMBEDDER:
			_xfdashboard_quicklaunch_set_show_apps_view_embedder(self, XFDASHBOARD_VIEW_EMBEDDABLE(g_value_get_object(inValue)));
			break;

		case PROP_APPLICATIONS_VIEW_ID:
			_xfdashboard_quicklaunch_set_applications_view_id(self, g_value_get_string(inValue));
			break;

		case PROP_WINDOWS_VIEW_ID:
			_xfdashboard_quicklaunch_set_windows_view_id(self, g_value_get_string(inValue));
			break;

		case PROP_SEARCH_VIEW_ID:
			_xfdashboard_quicklaunch_set_search_view_id(self, g_value_get_string(inValue));
			break;

		case PROP_SEARCH_CONTEXT_ID:
			_xfdashboard_quicklaunch_set_search_context_id(self, g_value_get_string(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_quicklaunch_get_property(GObject *inObject,
													guint inPropID,
													GValue *outValue,
													GParamSpec *inSpec)
{
	XfdashboardQuicklaunch			*self=XFDASHBOARD_QUICKLAUNCH(inObject);
	XfdashboardQuicklaunchPrivate	*priv=self->priv;

	switch(inPropID)
	{
		case PROP_FAVOURITES:
			g_value_set_boxed(outValue, priv->favourites);
			break;

		case PROP_UNSCALED_ICON_SIZE:
			g_value_set_int(outValue, priv->unscaledIconSize);
			break;

		case PROP_SPACING:
			g_value_set_int(outValue, priv->spacing);
			break;

		case PROP_ORIENTATION:
			g_value_set_enum(outValue, priv->orientation);
			break;

		case PROP_SHOW_APPS_ENABLED:
			g_value_set_boolean(outValue, priv->appsButtonEnabled);
			break;

		case PROP_SHOW_APPS_VIEW_EMBEDDER:
			g_value_set_object(outValue, priv->appsButtonViewEmbedder);
			break;

		case PROP_APPLICATIONS_VIEW_ID:
			g_value_set_string(outValue, priv->applicationsViewID);
			break;

		case PROP_WINDOWS_VIEW_ID:
			g_value_set_string(outValue, priv->windowsViewID);
			break;

		case PROP_SEARCH_VIEW_ID:
			g_value_set_string(outValue, priv->searchViewID);
			break;

		case PROP_SEARCH_CONTEXT_ID:
			g_value_set_string(outValue, priv->searchContextID);
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Class initialization
 * Override functions in parent classes and define properties
 * and signals
 */
static void xfdashboard_quicklaunch_class_init(XfdashboardQuicklaunchClass *klass)
{
	XfdashboardActorClass		*actorClass=XFDASHBOARD_ACTOR_CLASS(klass);
	GtkWidgetClass				*widgetClass=GTK_WIDGET_CLASS(klass);
	GObjectClass				*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	klass->selection_add_favourite=_xfdashboard_quicklaunch_selection_add_favourite;
	klass->selection_remove_favourite=_xfdashboard_quicklaunch_selection_remove_favourite;
	klass->favourite_reorder_left=_xfdashboard_quicklaunch_favourite_reorder_left;
	klass->favourite_reorder_right=_xfdashboard_quicklaunch_favourite_reorder_right;
	klass->favourite_reorder_up=_xfdashboard_quicklaunch_favourite_reorder_up;
	klass->favourite_reorder_down=_xfdashboard_quicklaunch_favourite_reorder_down;

	actorClass->allocate=_xfdashboard_quicklaunch_allocate;
	actorClass->get_preferred_width=_xfdashboard_quicklaunch_get_preferred_width;
	actorClass->get_preferred_height=_xfdashboard_quicklaunch_get_preferred_height;

	widgetClass->get_request_mode=_xfdashboard_quicklaunch_get_request_mode;

	gobjectClass->dispose=_xfdashboard_quicklaunch_dispose;
	gobjectClass->set_property=_xfdashboard_quicklaunch_set_property;
	gobjectClass->get_property=_xfdashboard_quicklaunch_get_property;

	/* Define properties */
	/**
	 * XfdashboardQuicklaunch:favourites:
	 *
	 * A %NULL-terminated list of strings where each one contains either the desktop ID
	 * or an absolute file path to the desktop file of a favourite.
	 */
	XfdashboardQuicklaunchProperties[PROP_FAVOURITES]=
		g_param_spec_boxed("favourites",
							"Favourites",
							"An array of strings pointing to desktop files shown as icons",
							G_TYPE_STRV,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardQuicklaunch:unscaled-icon-size:
	 *
	 * The normal and unscaled size in pixels of icons at children. If this
	 * widget has too many children to fit into allocation the icon size will be
	 * decreased until all icons fit into this widget. But the icon size will
	 * never become greater than this size.
	 */
	XfdashboardQuicklaunchProperties[PROP_UNSCALED_ICON_SIZE]=
		g_param_spec_int("unscaled-icon-size",
							"Unscaled icon size",
							"Unscaled size of icon",
							1, G_MAXINT,
							64,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardQuicklaunch:spacing:
	 *
	 * The space in pixels between children.
	 */
	XfdashboardQuicklaunchProperties[PROP_SPACING]=
		g_param_spec_int("spacing",
							"Spacing",
							"The spacing between children",
							0, G_MAXINT,
							0,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardQuicklaunch:orientation:
	 *
	 * The orientation how children at this widget will be arrange.
	 */
	XfdashboardQuicklaunchProperties[PROP_ORIENTATION]=
		g_param_spec_enum("orientation",
							"Orientation",
							"The orientation how to arrange children",
							GTK_TYPE_ORIENTATION,
							GTK_ORIENTATION_VERTICAL,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);


	/**
	* XfdashboardQuicklaunch:show-apps-enabled:
	*
	* Whether the icon to toggle between applications view and other active view
	* should be shown (if %TRUE) or hidden (if %FALSE). Needs also a reference
	* to a #XfdashboardViewEmbeddable, like #XfdashboardViewpad, at
	* XfdashboardQuicklaunch:show-apps-view-embedder.
	*/
	XfdashboardQuicklaunchProperties[PROP_SHOW_APPS_ENABLED] =
		g_param_spec_boolean("show-apps-enabled",
								"Show applications enabled",
								"Whether the icon to toggle between applications view and other active view should be shown",
								TRUE,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardQuicklaunch:show-apps-view-embedder:
	 *
	 * The view-embedding actor implementing the #XfdashboardViewEmbeddable
	 * interface and whose views to manage and get notified of changes to
	 * display the "show application" button if enabled at
	 * XfdashboardQuicklaunch:show-apps-enabled.
	 */
	XfdashboardQuicklaunchProperties[PROP_SHOW_APPS_VIEW_EMBEDDER]=
		g_param_spec_object("show-apps-view-embedder",
								"Show applications view embedder",
								"The view-embedding actor the show application button manages",
								XFDASHBOARD_TYPE_VIEW_EMBEDDABLE,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	* XfdashboardQuicklaunch:applications-view-id:
	*
	* The view ID of applications view to manage.
	*/
	XfdashboardQuicklaunchProperties[PROP_APPLICATIONS_VIEW_ID]=
		g_param_spec_string("applications-view-id",
								"Applications view ID",
								"The view ID of applications view to manage",
								"builtin.applications",
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_CONSTRUCT);

	/**
	* XfdashboardQuicklaunch:windows-view-id:
	*
	* The view ID of windows view to manage.
	*/
	XfdashboardQuicklaunchProperties[PROP_WINDOWS_VIEW_ID]=
		g_param_spec_string("windows-view-id",
								"Windows view ID",
								"The view ID of windows view to manage",
								"builtin.windows",
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_CONSTRUCT);

	/**
	* XfdashboardQuicklaunch:search-view-id:
	*
	* The view ID of search view to manage.
	*/
	XfdashboardQuicklaunchProperties[PROP_SEARCH_VIEW_ID]=
		g_param_spec_string("search-view-id",
								"Search view ID",
								"The view ID of search view to manage",
								"builtin.search",
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_CONSTRUCT);

	/**
	* XfdashboardQuicklaunch:search-context-id:
	*
	* The search context ID this quicklaunch is associated to and which is used
	* to determine an active search request.
	*/
	XfdashboardQuicklaunchProperties[PROP_SEARCH_CONTEXT_ID]=
		g_param_spec_string("search-context-id",
								"Search context ID",
								"The search context ID this quicklaunch is associated to",
								"",
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_CONSTRUCT);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardQuicklaunchProperties);

	/* Define stylable properties */
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardQuicklaunchProperties[PROP_UNSCALED_ICON_SIZE]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardQuicklaunchProperties[PROP_SPACING]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardQuicklaunchProperties[PROP_ORIENTATION]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardQuicklaunchProperties[PROP_SHOW_APPS_ENABLED]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardQuicklaunchProperties[PROP_APPLICATIONS_VIEW_ID]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardQuicklaunchProperties[PROP_WINDOWS_VIEW_ID]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardQuicklaunchProperties[PROP_SEARCH_VIEW_ID]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardQuicklaunchProperties[PROP_SEARCH_CONTEXT_ID]);

	/* Define signals */
	/**
	 * XfdashboardQuicklaunch::favourite-added:
	 * @self: The #XfdashboardQuicklaunch
	 * @inAppInfo: The #GAppInfo of the application added to favourites
	 *
	 * The ::favourite-added signal is emitted when a new favourite application
	 * was added to quicklaunch.
	 */
	XfdashboardQuicklaunchSignals[SIGNAL_FAVOURITE_ADDED]=
		g_signal_new("favourite-added",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardQuicklaunchClass, favourite_added),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__OBJECT,
						G_TYPE_NONE,
						1,
						G_TYPE_APP_INFO);

	/**
	 * XfdashboardQuicklaunch::favourite-removed:
	 * @self: The #XfdashboardQuicklaunch
	 * @inAppInfo: The #GAppInfo of the application removed from favourites
	 *
	 * The ::favourite-removed signal is emitted when a favourite application
	 * was removed from quicklaunch.
	 */
	XfdashboardQuicklaunchSignals[SIGNAL_FAVOURITE_REMOVED]=
		g_signal_new("favourite-removed",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardQuicklaunchClass, favourite_removed),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__OBJECT,
						G_TYPE_NONE,
						1,
						G_TYPE_APP_INFO);

	/* Define actions */
	/**
	 * XfdashboardQuicklaunch::selection-add-favourite:
	 * @self: A #XfdashboardFocusable
	 * @inFocusable: The source #XfdashboardFocusable which send this signal
	 * @inAction: A string containing the action (that is this signal name)
	 *
	 * The ::selection-add-favourite signal is an action and when emitted it
	 * causes the current selection at @self to be added as a new favourite
	 * application if the current selection is not already a stored
	 * favourite application.
	 *
	 * Note: This action can be used at key bindings.
	 */
	XfdashboardQuicklaunchSignals[ACTION_SELECTION_ADD_FAVOURITE]=
		g_signal_new("selection-add-favourite",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
						G_STRUCT_OFFSET(XfdashboardQuicklaunchClass, selection_add_favourite),
						g_signal_accumulator_true_handled,
						NULL,
						_xfdashboard_marshal_BOOLEAN__OBJECT_STRING,
						G_TYPE_BOOLEAN,
						2,
						XFDASHBOARD_TYPE_FOCUSABLE,
						G_TYPE_STRING);

	/**
	 * XfdashboardQuicklaunch::selection-remove-favourite:
	 * @self: A #XfdashboardFocusable
	 * @inFocusable: The source #XfdashboardFocusable which send this signal
	 * @inAction: A string containing the action (that is this signal name)
	 *
	 * The ::selection-remove-favourite signal is an action and when emitted it
	 * causes the current selection at @self to be removed from list of
	 * favourite applications if the current selection is an already stored
	 * favourite application.
	 *
	 * Note: This action can be used at key bindings.
	 */
	XfdashboardQuicklaunchSignals[ACTION_SELECTION_REMOVE_FAVOURITE]=
		g_signal_new("selection-remove-favourite",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
						G_STRUCT_OFFSET(XfdashboardQuicklaunchClass, selection_remove_favourite),
						g_signal_accumulator_true_handled,
						NULL,
						_xfdashboard_marshal_BOOLEAN__OBJECT_STRING,
						G_TYPE_BOOLEAN,
						2,
						XFDASHBOARD_TYPE_FOCUSABLE,
						G_TYPE_STRING);

	/**
	 * XfdashboardQuicklaunch::favourite-reorder-left:
	 * @self: A #XfdashboardFocusable
	 * @inFocusable: The source #XfdashboardFocusable which send this signal
	 * @inAction: A string containing the action (that is this signal name)
	 *
	 * The ::favourite-reorder-left signal is an action and when emitted it
	 * causes the current selection at @self to be moved one entry to the left
	 * of the list of favourite applications if the current selection is an
	 * already stored favourite application.
	 *
	 * Note: This action can be used at key bindings.
	 */
	XfdashboardQuicklaunchSignals[ACTION_FAVOURITE_REORDER_LEFT]=
		g_signal_new("favourite-reorder-left",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
						G_STRUCT_OFFSET(XfdashboardQuicklaunchClass, favourite_reorder_left),
						g_signal_accumulator_true_handled,
						NULL,
						_xfdashboard_marshal_BOOLEAN__OBJECT_STRING,
						G_TYPE_BOOLEAN,
						2,
						XFDASHBOARD_TYPE_FOCUSABLE,
						G_TYPE_STRING);

	/**
	 * XfdashboardQuicklaunch::favourite-reorder-right:
	 * @self: A #XfdashboardFocusable
	 * @inFocusable: The source #XfdashboardFocusable which send this signal
	 * @inAction: A string containing the action (that is this signal name)
	 *
	 * The ::favourite-reorder-right signal is an action and when emitted it
	 * causes the current selection at @self to be moved one entry to the right
	 * of the list of favourite applications if the current selection is an
	 * already stored favourite application.
	 *
	 * Note: This action can be used at key bindings.
	 */
	XfdashboardQuicklaunchSignals[ACTION_FAVOURITE_REORDER_RIGHT]=
		g_signal_new("favourite-reorder-right",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
						G_STRUCT_OFFSET(XfdashboardQuicklaunchClass, favourite_reorder_right),
						g_signal_accumulator_true_handled,
						NULL,
						_xfdashboard_marshal_BOOLEAN__OBJECT_STRING,
						G_TYPE_BOOLEAN,
						2,
						XFDASHBOARD_TYPE_FOCUSABLE,
						G_TYPE_STRING);

	/**
	 * XfdashboardQuicklaunch::favourite-reorder-up:
	 * @self: A #XfdashboardFocusable
	 * @inFocusable: The source #XfdashboardFocusable which send this signal
	 * @inAction: A string containing the action (that is this signal name)
	 *
	 * The ::favourite-reorder-up signal is an action and when emitted it
	 * causes the current selection at @self to be moved one entry to the up
	 * of the list of favourite applications if the current selection is an
	 * already stored favourite application.
	 *
	 * Note: This action can be used at key bindings.
	 */
	XfdashboardQuicklaunchSignals[ACTION_FAVOURITE_REORDER_UP]=
		g_signal_new("favourite-reorder-up",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
						G_STRUCT_OFFSET(XfdashboardQuicklaunchClass, favourite_reorder_up),
						g_signal_accumulator_true_handled,
						NULL,
						_xfdashboard_marshal_BOOLEAN__OBJECT_STRING,
						G_TYPE_BOOLEAN,
						2,
						XFDASHBOARD_TYPE_FOCUSABLE,
						G_TYPE_STRING);

	/**
	 * XfdashboardQuicklaunch::favourite-reorder-down:
	 * @self: A #XfdashboardFocusable
	 * @inFocusable: The source #XfdashboardFocusable which send this signal
	 * @inAction: A string containing the action (that is this signal name)
	 *
	 * The ::favourite-reorder-down signal is an action and when emitted it
	 * causes the current selection at @self to be moved one entry to the down
	 * of the list of favourite applications if the current selection is an
	 * already stored favourite application.
	 *
	 * Note: This action can be used at key bindings.
	 */
	XfdashboardQuicklaunchSignals[ACTION_FAVOURITE_REORDER_DOWN]=
		g_signal_new("favourite-reorder-down",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
						G_STRUCT_OFFSET(XfdashboardQuicklaunchClass, favourite_reorder_down),
						g_signal_accumulator_true_handled,
						NULL,
						_xfdashboard_marshal_BOOLEAN__OBJECT_STRING,
						G_TYPE_BOOLEAN,
						2,
						XFDASHBOARD_TYPE_FOCUSABLE,
						G_TYPE_STRING);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_quicklaunch_init(XfdashboardQuicklaunch *self)
{
	XfdashboardQuicklaunchPrivate	*priv;
	GtkSizeRequestMode				requestMode;
	XfdashboardAction				*dropAction;
	XfdashboardImageInfo			*imageInfo;

	priv=self->priv=xfdashboard_quicklaunch_get_instance_private(self);

	/* Set up default values */
	priv->favourites=NULL;
	priv->spacing=0;
	priv->orientation=GTK_ORIENTATION_VERTICAL;
	priv->unscaledIconSize=64;
	priv->appsButtonEnabled=TRUE;
	priv->appsButtonViewEmbedder=NULL;
	priv->applicationsViewID=NULL;
	priv->windowsViewID=NULL;
	priv->searchViewID=NULL;
	priv->dragMode=DRAG_MODE_NONE;
	priv->dragPreviewIcon=NULL;
	priv->appsButtonActiveViewChangedID=0;
	priv->searchContext=NULL;
	priv->searchContextID=NULL;

	/* Get application database but take an extra reference because it is saved
	 * as instance variable.
	 */
	priv->appDB=xfdashboard_core_get_application_database();
	g_object_ref(priv->appDB);

	/* Get settings but take an extra reference because it is saved as instance
	 * variable.
	 */
	priv->settings=xfdashboard_core_get_settings();
	g_object_ref(priv->settings);

	/* Set up this widget */
	gtk_widget_set_sensitive(GTK_WIDGET(self), TRUE);
	gtk_widget_set_hexpand(GTK_WIDGET(self), priv->orientation==GTK_ORIENTATION_HORIZONTAL ? TRUE : FALSE);
	gtk_widget_set_vexpand(GTK_WIDGET(self), priv->orientation==GTK_ORIENTATION_VERTICAL ? TRUE : FALSE);

	requestMode=(priv->orientation==GTK_ORIENTATION_HORIZONTAL ? GTK_SIZE_REQUEST_HEIGHT_FOR_WIDTH : GTK_SIZE_REQUEST_WIDTH_FOR_HEIGHT);
	xfdashboard_actor_set_request_mode(XFDASHBOARD_ACTOR(self), requestMode);

	dropAction=xfdashboard_drop_action_new();
	g_signal_connect_swapped(dropAction, "begin", G_CALLBACK(_xfdashboard_quicklaunch_on_drop_begin), self);
	g_signal_connect_swapped(dropAction, "drop", G_CALLBACK(_xfdashboard_quicklaunch_on_drop_drop), self);
	g_signal_connect_swapped(dropAction, "end", G_CALLBACK(_xfdashboard_quicklaunch_on_drop_end), self);
	g_signal_connect_swapped(dropAction, "drag-enter", G_CALLBACK(_xfdashboard_quicklaunch_on_drop_enter), self);
	g_signal_connect_swapped(dropAction, "drag-motion", G_CALLBACK(_xfdashboard_quicklaunch_on_drop_motion), self);
	g_signal_connect_swapped(dropAction, "drag-leave", G_CALLBACK(_xfdashboard_quicklaunch_on_drop_leave), self);
	xfdashboard_actor_add_action(XFDASHBOARD_ACTOR(self), dropAction);

	/* Add "applications" button but also update its visibility and state */
	imageInfo=xfdashboard_image_info_new_from_icon_name("go-home-symbolic");

	priv->appsButton=xfdashboard_toggle_button_new_full(_("Applications"), imageInfo);
	xfdashboard_label_set_icon_size(XFDASHBOARD_LABEL(priv->appsButton), priv->unscaledIconSize);
	xfdashboard_label_set_sync_icon_size(XFDASHBOARD_LABEL(priv->appsButton), FALSE);
	xfdashboard_label_set_style(XFDASHBOARD_LABEL(priv->appsButton), XFDASHBOARD_LABEL_STYLE_ICON);
	xfdashboard_toggle_button_set_auto_toggle(XFDASHBOARD_TOGGLE_BUTTON(priv->appsButton), FALSE);
	xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(priv->appsButton), "applications-button");
	xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), priv->appsButton);

	xfdashboard_image_info_unref(imageInfo);

	_xfdashboard_quicklaunch_update_show_apps_visibility(self);
	_xfdashboard_quicklaunch_update_show_apps_state(self);

	g_signal_connect_swapped(priv->appsButton, "clicked", G_CALLBACK(_xfdashboard_quicklaunch_on_apps_button_toggle), self);

	/* Next add trash button to box but initially hidden and register as drop
	 * target.
	 */
	imageInfo=xfdashboard_image_info_new_from_icon_name("user-trash-symbolic");

	priv->trashButton=xfdashboard_toggle_button_new_full(_("Remove"), imageInfo);
	xfdashboard_label_set_icon_size(XFDASHBOARD_LABEL(priv->trashButton), priv->unscaledIconSize);
	xfdashboard_label_set_sync_icon_size(XFDASHBOARD_LABEL(priv->trashButton), FALSE);
	xfdashboard_label_set_style(XFDASHBOARD_LABEL(priv->trashButton), XFDASHBOARD_LABEL_STYLE_ICON);
	xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), priv->trashButton);
	xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(priv->trashButton), "trash-button");
	gtk_widget_set_visible(priv->trashButton, FALSE);

	xfdashboard_image_info_unref(imageInfo);

	dropAction=xfdashboard_drop_action_new();
	g_signal_connect_swapped(dropAction, "begin", G_CALLBACK(_xfdashboard_quicklaunch_on_trash_drop_begin), self);
	g_signal_connect_swapped(dropAction, "drop", G_CALLBACK(_xfdashboard_quicklaunch_on_trash_drop_drop), self);
	g_signal_connect_swapped(dropAction, "end", G_CALLBACK(_xfdashboard_quicklaunch_on_trash_drop_end), self);
	g_signal_connect_swapped(dropAction, "drag-enter", G_CALLBACK(_xfdashboard_quicklaunch_on_trash_drop_enter), self);
	g_signal_connect_swapped(dropAction, "drag-leave", G_CALLBACK(_xfdashboard_quicklaunch_on_trash_drop_leave), self);
	xfdashboard_actor_add_action(XFDASHBOARD_ACTOR(priv->trashButton), dropAction);

	/* Add a hidden widget used as separator between application buttons for
	 * favourites and dynamically added one (for running non-favourite
	 * applications). It used to add application buttons for favourites before
	 * dynamically added ones.
	 */
	priv->separatorFavouritesToDynamic=gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
	xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), priv->separatorFavouritesToDynamic);
	gtk_widget_set_visible(priv->separatorFavouritesToDynamic, FALSE);

	/* Bind to settings to react on changes */
	priv->settingsFavouritesBinding=
		g_object_bind_property(priv->settings,
								"favourites",
								self,
								"favourites",
								G_BINDING_SYNC_CREATE | G_BINDING_BIDIRECTIONAL);

	/* Get application tracker but take an extra reference because it is saved
	 * as instance variable. Also connect signals to recognize other running
	 * application which are not known favourites.
	 */
	priv->appTracker=xfdashboard_core_get_application_tracker();
	g_object_ref(priv->appTracker);

	g_signal_connect_swapped(priv->appTracker,
								"state-changed",
								G_CALLBACK(_xfdashboard_quicklaunch_on_app_tracker_state_changed),
								self);
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_quicklaunch_new:
 *
 * Creates a new quicklaunch widget with default orientation.
 *
 * Returns: (transfer full): A newly #XfdashboardQuicklaunch
 */
GtkWidget* xfdashboard_quicklaunch_new(void)
{
	return(g_object_new(XFDASHBOARD_TYPE_QUICKLAUNCH, NULL));
}

/**
 * xfdashboard_quicklaunch_new:
 * @inOrientation: The orientation how to arrange children
 *
 * Creates a new quicklaunch widget with orientation of @inOrientation
 *
 * Returns: (transfer full): A newly #XfdashboardQuicklaunch
 */
GtkWidget* xfdashboard_quicklaunch_new_with_orientation(GtkOrientation inOrientation)
{
	g_return_val_if_fail(inOrientation==GTK_ORIENTATION_HORIZONTAL || inOrientation==GTK_ORIENTATION_VERTICAL, NULL);

	return(g_object_new(XFDASHBOARD_TYPE_QUICKLAUNCH,
						"orientation", inOrientation,
						NULL));
}

/**
 * xfdashboard_quicklaunch_get_unscaled_icon_size:
 * @self: A #XfdashboardQuicklaunch
 *
 * Gets normal unscaled size of icons at children in pixels at @self.
 *
 * Returns: The normal unscaled size of icons
 */
gint xfdashboard_quicklaunch_get_unscaled_icon_size(XfdashboardQuicklaunch *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self), 0);

	return(self->priv->unscaledIconSize);
}

/**
 * xfdashboard_quicklaunch_set_unscaled_icon_size:
 * @self: A #XfdashboardQuicklaunch
 * @inIconSize: The size of icon in pixels
 *
 * Sets normal and unscaled size of icons at chidren of @self to @inSize pixels.
 * If too many children are added to this widget the icon size will be decreased
 * until all icons fit into widget. But the icon size will never become greater
 * than the size at @inIconSize.
 */
void xfdashboard_quicklaunch_set_unscaled_icon_size(XfdashboardQuicklaunch *self, const gint inIconSize)
{
	XfdashboardQuicklaunchPrivate	*priv;
	GtkWidget						*child;

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));
	g_return_if_fail(inIconSize>=0);

	priv=self->priv;

	/* Set value if changed */
	if(priv->unscaledIconSize!=inIconSize)
	{
		/* Set value */
		priv->unscaledIconSize=inIconSize;

		/* Set new unscaled icon size at all current widget derived from
		 * XfdashboardLabel. All new those widget will get the correct icon size
		 * on creation.
		 */
		for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
		{
			/* Skip widgets not derived from XfdashboardLabel as we cannot set
			 * the unscaled icon size.
			 */
			if(!XFDASHBOARD_IS_LABEL(child)) continue;

			/* Set new unscaled icon size as icon size of label */
			xfdashboard_label_set_icon_size(XFDASHBOARD_LABEL(child), priv->unscaledIconSize);
		}

		/* Queue a resize and relayout */
		xfdashboard_actor_queue_resize(GTK_WIDGET(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardQuicklaunchProperties[PROP_UNSCALED_ICON_SIZE]);
	}
}

/**
 * xfdashboard_quicklaunch_get_spacing:
 * @self: A #XfdashboardQuicklaunch
 *
 * Gets the spacing in pixels at @self between children.
 *
 * Returns: The spacing between children
 */
gint xfdashboard_quicklaunch_get_spacing(XfdashboardQuicklaunch *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self), 0);

	return(self->priv->spacing);
}

/**
 * xfdashboard_quicklaunch_set_spacing:
 * @self: A #XfdashboardQuicklaunch
 * @inSpacing: The spacing between children in pixels
 *
 * Sets the spacing between children to @inSpacing in pixels at @self.
 */
void xfdashboard_quicklaunch_set_spacing(XfdashboardQuicklaunch *self, const gint inSpacing)
{
	XfdashboardQuicklaunchPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));
	g_return_if_fail(inSpacing>=0);

	priv=self->priv;

	/* Set value if changed */
	if(priv->spacing!=inSpacing)
	{
		/* Set value */
		priv->spacing=inSpacing;

		/* Queue a resize and relayout */
		xfdashboard_actor_queue_resize(GTK_WIDGET(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardQuicklaunchProperties[PROP_SPACING]);
	}
}

/**
 * xfdashboard_quicklaunch_get_orientation:
 * @self: A #XfdashboardQuicklaunch
 *
 * Gets the orienation how the children at @self are arranged.
 *
 * Returns: The orientation how children are arraged
 */
GtkOrientation xfdashboard_quicklaunch_get_orientation(XfdashboardQuicklaunch *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self), GTK_ORIENTATION_VERTICAL);

	return(self->priv->orientation);
}

/**
 * xfdashboard_quicklaunch_set_orientation:
 * @self: A #XfdashboardQuicklaunch
 * @inOrientation: The orientation how to arrange children
 *
 * Sets the orientation how to arrage children at @self to @inOrientation.
 */
void xfdashboard_quicklaunch_set_orientation(XfdashboardQuicklaunch *self, GtkOrientation inOrientation)
{
	XfdashboardQuicklaunchPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));
	g_return_if_fail(inOrientation==GTK_ORIENTATION_HORIZONTAL ||
						inOrientation==GTK_ORIENTATION_VERTICAL);

	priv=self->priv;

	/* Set value if changed */
	if(priv->orientation!=inOrientation)
	{
		/* Set value */
		priv->orientation=inOrientation;

		/* Set expand flags depending on orientation */
		gtk_widget_set_hexpand(GTK_WIDGET(self), priv->orientation==GTK_ORIENTATION_HORIZONTAL ? TRUE : FALSE);
		gtk_widget_set_vexpand(GTK_WIDGET(self), priv->orientation==GTK_ORIENTATION_VERTICAL ? TRUE : FALSE);

		/* Queue a resize and relayout */
		xfdashboard_actor_queue_resize(GTK_WIDGET(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardQuicklaunchProperties[PROP_ORIENTATION]);
	}
}

/**
 * xfdashboard_quicklaunch_get_show_apps_enabled:
 * @self: A #XfdashboardQuicklaunch
 *
 * Determine if the "show applications" button is enabled and should be shown or
 * is disabled and hidden.
 *
 * Returns: %TRUE if "show applications" button is enabled, otherwise %FALSE.
 */
gboolean xfdashboard_quicklaunch_get_show_apps_enabled(XfdashboardQuicklaunch *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self), FALSE);

	return(self->priv->appsButtonEnabled);
}

/**
 * xfdashboard_quicklaunch_set_show_apps_enabled:
 * @self: A #XfdashboardQuicklaunch
 *
 * Set whether the "show applications" button is enabled (if %TRUE) and should
 * be shown or is disabled and hidden (if %FALSE).
 */
void xfdashboard_quicklaunch_set_show_apps_enabled(XfdashboardQuicklaunch *self, gboolean inEnabled)
{
	XfdashboardQuicklaunchPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));

	priv=self->priv;

	/* Set value if changed */
	if(priv->appsButtonEnabled!=inEnabled)
	{
		/* Set new value */
		priv->appsButtonEnabled=inEnabled;

		/* Update show applications button state and visibility */
		_xfdashboard_quicklaunch_update_show_apps_visibility(self);
		_xfdashboard_quicklaunch_update_show_apps_state(self);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardQuicklaunchProperties[PROP_SHOW_APPS_ENABLED]);
	}
}
