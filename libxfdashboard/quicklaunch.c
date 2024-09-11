/*
 * quicklaunch: Quicklaunch box
 *
 * Copyright 2012-2022 Stephan Haller <nomad@froevel.de>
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

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif


#include <libxfdashboard/quicklaunch.h>

#include <glib/gi18n-lib.h>
#include <math.h>
#include <gtk/gtk.h>
#include <gio/gdesktopappinfo.h>

#include <libxfdashboard/application-button.h>
#include <libxfdashboard/core.h>
#include <libxfdashboard/desktop-app-info.h>
#include <libxfdashboard/enums.h>
#include <libxfdashboard/marshal.h>
#include <libxfdashboard/settings.h>
#include <libxfdashboard/tooltip-action.h>
#include <libxfdashboard/utils.h>
#include <libxfdashboard/debug.h>

// TODO: #include <libxfdashboard/application-database.h>
// TODO: #include <libxfdashboard/application-tracker.h>
// TODO: #include <libxfdashboard/applications-view.h>
// TODO: #include <libxfdashboard/click-action.h>
// TODO: #include <libxfdashboard/focusable.h>
// TODO: #include <libxfdashboard/desktop-app-info-action.h>
// TODO: #include <libxfdashboard/drag-action.h>
// TODO: #include <libxfdashboard/drop-action.h>
// TODO: #include <libxfdashboard/popup-menu.h>
// TODO: #include <libxfdashboard/popup-menu-item-button.h>
// TODO: #include <libxfdashboard/popup-menu-item-separator.h>
// TODO: #include <libxfdashboard/window-tracker.h>
// TODO: #include <libxfdashboard/window-tracker-window.h>


/* Forward declarations */
static void _xfdashboard_quicklaunch_update_property_from_icons(XfdashboardQuicklaunch *self);
static GtkWidget* _xfdashboard_quicklaunch_create_dynamic_widget(XfdashboardQuicklaunch *self, GAppInfo *inAppInfo);
static GtkWidget* _xfdashboard_quicklaunch_create_favourite_widget(XfdashboardQuicklaunch *self, GAppInfo *inAppInfo);


/* Define this class in GObject system */
// TODO: static void _xfdashboard_quicklaunch_focusable_iface_init(XfdashboardFocusableInterface *iface);

struct _XfdashboardQuicklaunchPrivate
{
	/* Properties related */
	gchar							**favourites;

	gint							unscaledIconSize;
	gfloat							scaleMin;
	gfloat							scaleMax;
	gfloat							scaleStep;

	gint							spacing;

	GtkOrientation					orientation;

	/* Instance related */
	GBinding						*settingsFavouritesBinding;

	gfloat							scaleCurrent;

	GtkWidget						*appsButton;
	GtkWidget						*trashButton;

	guint							dragMode;
	GtkWidget						*dragPreviewIcon;

	GtkWidget						*selectedItem;

	GtkWidget						*separatorFavouritesToDynamic;

	XfdashboardApplicationDatabase	*appDB;
	XfdashboardApplicationTracker	*appTracker;

	XfdashboardSettings				*settings;
};

G_DEFINE_TYPE_WITH_CODE(XfdashboardQuicklaunch,
						xfdashboard_quicklaunch,
						XFDASHBOARD_TYPE_ACTOR,
						G_ADD_PRIVATE(XfdashboardQuicklaunch))
						// TODO: G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_FOCUSABLE, _xfdashboard_quicklaunch_focusable_iface_init))


/* Properties */
enum
{
	PROP_0,

	PROP_FAVOURITES,
	PROP_UNSCALED_ICON_SIZE,
	PROP_SPACING,
	PROP_ORIENTATION,

	PROP_LAST
};

static GParamSpec* XfdashboardQuicklaunchProperties[PROP_LAST]={ 0, };

/* Signals */
enum
{
	SIGNAL_FAVOURITE_ADDED,
	SIGNAL_FAVOURITE_REMOVED,

	// TODO: ACTION_SELECTION_ADD_FAVOURITE,
	// TODO: ACTION_SELECTION_REMOVE_FAVOURITE,
	// TODO: ACTION_FAVOURITE_REORDER_LEFT,
	// TODO: ACTION_FAVOURITE_REORDER_RIGHT,
	// TODO: ACTION_FAVOURITE_REORDER_UP,
	// TODO: ACTION_FAVOURITE_REORDER_DOWN,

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

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));
	g_return_if_fail(XFDASHBOARD_IS_APPLICATION_BUTTON(inUserData));

	priv=self->priv;
	button=XFDASHBOARD_APPLICATION_BUTTON(inUserData);

/* TODO: Remove return; */
g_message("%s: Suppressing click action signal handler at %s@%p", __FUNCTION__, G_OBJECT_TYPE_NAME(button), button);
return;
/* TODO: Remove return; */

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
			// TODO: xfdashboard_notify(CLUTTER_ACTOR(self),
								// TODO: "dialog-error",
								// TODO: _("Launching application '%s' failed: %s"),
								// TODO: xfdashboard_application_button_get_display_name(button),
								// TODO: _("No information available for application"));

			g_warning("Launching application '%s' failed: %s",
						xfdashboard_application_button_get_display_name(button),
						"No information available for application");

			return;
		}

		/* Get list of windows for application */
		windows=xfdashboard_application_tracker_get_window_list_by_app_info(priv->appTracker, appInfo);
		if(windows)
		{
			/* Get last active window for application which is the first one in list */
			lastActiveWindow=XFDASHBOARD_WINDOW_TRACKER_WINDOW(windows->data);

			/* If last active window for application if available, wwitch to workspace
			 * where it is placed at and activate it.
			 */
			if(lastActiveWindow)
			{
				/* Switch to workspace where window is placed at */
				lastActiveWorkspace=xfdashboard_window_tracker_window_get_workspace(lastActiveWindow);
				xfdashboard_window_tracker_workspace_activate(lastActiveWorkspace);

				/* Activate window */
				xfdashboard_window_tracker_window_activate(lastActiveWindow);

				/* Activating last active window of application seems to be successfully
				 * so request core to quit.
				 */
				xfdashboard_core_quit(NULL);

				return;
			}
		}

		/* If we get here we found the application but no active window,
		 * so check if application is running. If it is display a warning
		 * message as notification and return from this function. If it
		 * is not running, continue to start a new instance.
		 */
		if(xfdashboard_application_tracker_is_running_by_app_info(priv->appTracker, appInfo))
		{
			// TODO: xfdashboard_notify(CLUTTER_ACTOR(self),
								// TODO: "dialog-error",
								// TODO: _("Launching application '%s' failed: %s"),
								// TODO: xfdashboard_application_button_get_display_name(button),
								// TODO: _("No windows to activate for application"));

			g_warning("Launching application '%s' failed: %s",
						xfdashboard_application_button_get_display_name(button),
						"No windows to activate for application");

			return;
		}
	}

	/* Launch a new instance of application whose button was clicked */
	if(xfdashboard_application_button_execute(button, NULL))
	{
		/* Launching application seems to be successfully so request core to quit */
		xfdashboard_core_quit(NULL);

		return;
	}
}

/* User selected to open a new window or to launch that application at pop-up menu */
// TODO: static void _xfdashboard_quicklaunch_on_favourite_popup_menu_item_launch(XfdashboardPopupMenuItem *inMenuItem,
																			// TODO: gpointer inUserData)
// TODO: {
	// TODO: GAppInfo							*appInfo;
	// TODO: XfdashboardApplicationTracker		*appTracker;
	// TODO: GIcon								*gicon;
	// TODO: const gchar							*iconName;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM(inMenuItem));
	// TODO: g_return_if_fail(G_IS_APP_INFO(inUserData));

	// TODO: appInfo=G_APP_INFO(inUserData);
	// TODO: iconName=NULL;

	// TODO: /* Get icon of application */
	// TODO: gicon=g_app_info_get_icon(appInfo);
	// TODO: if(gicon) iconName=g_icon_to_string(gicon);

	// TODO: /* Check if we should launch that application or to open a new window */
	// TODO: appTracker=xfdashboard_core_get_application_tracker(NULL);
	// TODO: if(!xfdashboard_application_tracker_is_running_by_app_info(appTracker, appInfo))
	// TODO: {
		// TODO: GAppLaunchContext			*context;
		// TODO: GError						*error;

		// TODO: /* Create context to start application at */
		// TODO: context=xfdashboard_create_app_context(NULL);

		// TODO: /* Try to launch application */
		// TODO: error=NULL;
		// TODO: if(!g_app_info_launch(appInfo, NULL, context, &error))
		// TODO: {
			// TODO: /* Show notification about failed application launch */
			// TODO: xfdashboard_notify(CLUTTER_ACTOR(inMenuItem),
								// TODO: iconName,
								// TODO: _("Launching application '%s' failed: %s"),
								// TODO: g_app_info_get_display_name(appInfo),
								// TODO: (error && error->message) ? error->message : _("unknown error"));
			// TODO: g_warning("Launching application '%s' failed: %s",
						// TODO: g_app_info_get_display_name(appInfo),
						// TODO: (error && error->message) ? error->message : "unknown error");
			// TODO: if(error) g_error_free(error);
		// TODO: }
			// TODO: else
			// TODO: {
				// TODO: /* Show notification about successful application launch */
				// TODO: xfdashboard_notify(CLUTTER_ACTOR(inMenuItem),
									// TODO: iconName,
									// TODO: _("Application '%s' launched"),
									// TODO: g_app_info_get_display_name(appInfo));

				// TODO: /* Emit signal for successful application launch */
				// TODO: g_signal_emit_by_name(xfdashboard_core_get_default(), "application-launched", appInfo);

				// TODO: /* Request core to quit */
				// TODO: xfdashboard_core_quit(NULL);
			// TODO: }

		// TODO: /* Release allocated resources */
		// TODO: g_object_unref(context);
	// TODO: }

	// TODO: /* Release allocated resources */
	// TODO: g_object_unref(appTracker);
	// TODO: g_object_unref(gicon);
// TODO: }

/* User selected to remove application from favourites via pop-up menu */
// TODO: static void _xfdashboard_quicklaunch_on_favourite_popup_menu_item_remove_from_favourite(XfdashboardPopupMenuItem *inMenuItem,
																						// TODO: gpointer inUserData)
// TODO: {
	// TODO: XfdashboardApplicationButton		*appButton;
	// TODO: GAppInfo							*appInfo;
	// TODO: ClutterActor						*widget;
	// TODO: XfdashboardQuicklaunch				*self;
	// TODO: XfdashboardQuicklaunchPrivate		*priv;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM(inMenuItem));
	// TODO: g_return_if_fail(XFDASHBOARD_IS_APPLICATION_BUTTON(inUserData));

	// TODO: appButton=XFDASHBOARD_APPLICATION_BUTTON(inUserData);

	// TODO: /* Find quicklaunch for application button */
	// TODO: widget=CLUTTER_ACTOR(appButton);
	// TODO: do
	// TODO: {
		// TODO: widget=clutter_widget_get_parent(widget);
	// TODO: }
	// TODO: while(widget && !XFDASHBOARD_IS_QUICKLAUNCH(widget));

	// TODO: if(!widget)
	// TODO: {
		// TODO: g_critical("Cannot find quicklaunch for application button.");
		// TODO: return;
	// TODO: }

	// TODO: self=XFDASHBOARD_QUICKLAUNCH(widget);
	// TODO: priv=self->priv;

	// TODO: /* Notify about removal of favourite icon */
	// TODO: xfdashboard_notify(CLUTTER_ACTOR(self),
						// TODO: xfdashboard_application_button_get_icon_name(appButton),
						// TODO: _("Favourite '%s' removed"),
						// TODO: xfdashboard_application_button_get_display_name(appButton));

	// TODO: /* Emit signal and re-add removed favourite as dynamically added
	 // TODO: * application button for non-favourites apps when it is still running.
	 // TODO: */
	// TODO: appInfo=xfdashboard_application_button_get_app_info(appButton);
	// TODO: if(appInfo)
	// TODO: {
		// TODO: /* Emit signal */
		// TODO: g_signal_emit(self, XfdashboardQuicklaunchSignals[SIGNAL_FAVOURITE_REMOVED], 0, appInfo);

		// TODO: /* Re-add removed favourite as dynamically added application button
		 // TODO: * for non-favourites apps when it is still running.
		 // TODO: */
		// TODO: if(xfdashboard_application_tracker_is_running_by_app_info(priv->appTracker, appInfo))
		// TODO: {
			// TODO: ClutterActor				*newAppButton;

			// TODO: newAppButton=_xfdashboard_quicklaunch_create_dynamic_widget(self, appInfo);
			// TODO: clutter_widget_show(newAppButton);
			// TODO: clutter_widget_add_child(CLUTTER_ACTOR(self), newAppButton);
		// TODO: }
	// TODO: }

	// TODO: /* Destroy favourite icon before updating property */
	// TODO: xfdashboard_widget_destroy(CLUTTER_ACTOR(appButton));

	// TODO: /* Update favourites from icon order */
	// TODO: _xfdashboard_quicklaunch_update_property_from_icons(self);
// TODO: }

/* User selected to add application to favourites via pop-up menu */
// TODO: static void _xfdashboard_quicklaunch_on_favourite_popup_menu_item_add_to_favourite(XfdashboardPopupMenuItem *inMenuItem,
																					// TODO: gpointer inUserData)
// TODO: {
	// TODO: XfdashboardApplicationButton		*appButton;
	// TODO: GAppInfo							*appInfo;
	// TODO: ClutterActor						*widget;
	// TODO: XfdashboardQuicklaunch				*self;
	// TODO: XfdashboardQuicklaunchPrivate		*priv;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM(inMenuItem));
	// TODO: g_return_if_fail(XFDASHBOARD_IS_APPLICATION_BUTTON(inUserData));

	// TODO: appButton=XFDASHBOARD_APPLICATION_BUTTON(inUserData);

	// TODO: /* Find quicklaunch for application button */
	// TODO: widget=CLUTTER_ACTOR(appButton);
	// TODO: do
	// TODO: {
		// TODO: widget=clutter_widget_get_parent(widget);
	// TODO: }
	// TODO: while(widget && !XFDASHBOARD_IS_QUICKLAUNCH(widget));

	// TODO: if(!widget)
	// TODO: {
		// TODO: g_critical("Cannot find quicklaunch for application button.");
		// TODO: return;
	// TODO: }

	// TODO: self=XFDASHBOARD_QUICKLAUNCH(widget);
	// TODO: priv=self->priv;

	// TODO: /* Check if application button provides all information needed to add favourite
	 // TODO: * and also check for duplicates.
	 // TODO: */
	// TODO: appInfo=xfdashboard_application_button_get_app_info(XFDASHBOARD_APPLICATION_BUTTON(appButton));
	// TODO: if(appInfo &&
		// TODO: !_xfdashboard_quicklaunch_has_favourite_appinfo(self, appInfo))
	// TODO: {
		// TODO: ClutterActor					*favouriteActor;

		// TODO: /* If an widget for current selection to add to favourites already exists,
		 // TODO: * destroy and remove it regardless if it an widget or a favourite app or
		 // TODO: * dynamic non-favourite app. It will be re-added later.
		 // TODO: */
		// TODO: favouriteActor=_xfdashboard_quicklaunch_get_widget_for_appinfo(self, appInfo);
		// TODO: if(favouriteActor)
		// TODO: {
			// TODO: /* Remove existing widget from this quicklaunch */
			// TODO: xfdashboard_widget_destroy(favouriteActor);
		// TODO: }

		// TODO: /* Now (re-)add current selection to favourites but hidden as
		 // TODO: * it will become visible and properly set up when function
		 // TODO: * _xfdashboard_quicklaunch_update_property_from_icons is called.
		 // TODO: */
		// TODO: favouriteActor=xfdashboard_application_button_new_from_app_info(appInfo);
		// TODO: clutter_widget_hide(favouriteActor);
		// TODO: xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(favouriteActor), "favourite-app");
		// TODO: clutter_widget_insert_child_below(CLUTTER_ACTOR(self), favouriteActor, priv->separatorFavouritesToDynamic);

		// TODO: /* Update favourites from icon order */
		// TODO: _xfdashboard_quicklaunch_update_property_from_icons(self);

		// TODO: /* Notify about new favourite */
		// TODO: xfdashboard_notify(CLUTTER_ACTOR(self),
							// TODO: xfdashboard_application_button_get_icon_name(XFDASHBOARD_APPLICATION_BUTTON(favouriteActor)),
							// TODO: _("Favourite '%s' added"),
							// TODO: xfdashboard_application_button_get_display_name(XFDASHBOARD_APPLICATION_BUTTON(favouriteActor)));

		// TODO: g_signal_emit(self, XfdashboardQuicklaunchSignals[SIGNAL_FAVOURITE_ADDED], 0, appInfo);
	// TODO: }
// TODO: }

/* A right-click might have happened on an application icon (favourite) in quicklaunch */
// TODO: static void _xfdashboard_quicklaunch_on_favourite_popup_menu(XfdashboardQuicklaunch *self,
																// TODO: ClutterActor *inActor,
																// TODO: gpointer inUserData)
// TODO: {
	// TODO: XfdashboardQuicklaunchPrivate				*priv;
	// TODO: XfdashboardApplicationButton				*appButton;
	// TODO: XfdashboardClickAction						*action;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));
	// TODO: g_return_if_fail(XFDASHBOARD_IS_APPLICATION_BUTTON(inActor));
	// TODO: g_return_if_fail(XFDASHBOARD_IS_CLICK_ACTION(inUserData));

	// TODO: priv=self->priv;
	// TODO: appButton=XFDASHBOARD_APPLICATION_BUTTON(inActor);
	// TODO: action=XFDASHBOARD_CLICK_ACTION(inUserData);

	// TODO: /* Check if right button was used when the application button was clicked */
	// TODO: if(xfdashboard_click_action_get_button(action)==XFDASHBOARD_CLICK_ACTION_RIGHT_BUTTON)
	// TODO: {
		// TODO: ClutterActor							*popup;
		// TODO: ClutterActor							*menuItem;
		// TODO: GAppInfo								*appInfo;

		// TODO: /* Get app info for application button as it is needed most the time */
		// TODO: appInfo=xfdashboard_application_button_get_app_info(appButton);
		// TODO: if(!appInfo)
		// TODO: {
			// TODO: g_critical("No application information available for clicked application button.");
			// TODO: return;
		// TODO: }

		// TODO: /* Create pop-up menu */
		// TODO: popup=xfdashboard_popup_menu_new_for_source(CLUTTER_ACTOR(self));
		// TODO: xfdashboard_popup_menu_set_destroy_on_cancel(XFDASHBOARD_POPUP_MENU(popup), TRUE);
		// TODO: xfdashboard_popup_menu_set_title(XFDASHBOARD_POPUP_MENU(popup), g_app_info_get_display_name(appInfo));
		// TODO: xfdashboard_popup_menu_set_title_gicon(XFDASHBOARD_POPUP_MENU(popup), g_app_info_get_icon(appInfo));

		// TODO: /* Add each open window to pop-up of application */
		// TODO: if(xfdashboard_application_button_add_popup_menu_items_for_windows(appButton, XFDASHBOARD_POPUP_MENU(popup))>0)
		// TODO: {
			// TODO: /* Add a separator to split windows from other actions in pop-up menu */
			// TODO: menuItem=xfdashboard_popup_menu_item_separator_new();
			// TODO: clutter_widget_set_x_expand(menuItem, TRUE);
			// TODO: xfdashboard_popup_menu_add_item(XFDASHBOARD_POPUP_MENU(popup), XFDASHBOARD_POPUP_MENU_ITEM(menuItem));
		// TODO: }

		// TODO: /* Add menu item to launch application if it is not running */
		// TODO: if(!xfdashboard_application_tracker_is_running_by_app_info(priv->appTracker, appInfo))
		// TODO: {
			// TODO: menuItem=xfdashboard_popup_menu_item_button_new();
			// TODO: xfdashboard_label_set_text(XFDASHBOARD_LABEL(menuItem), _("Launch"));
			// TODO: clutter_widget_set_x_expand(menuItem, TRUE);
			// TODO: xfdashboard_popup_menu_add_item(XFDASHBOARD_POPUP_MENU(popup), XFDASHBOARD_POPUP_MENU_ITEM(menuItem));

			// TODO: g_signal_connect(menuItem,
								// TODO: "activated",
								// TODO: G_CALLBACK(_xfdashboard_quicklaunch_on_favourite_popup_menu_item_launch),
								// TODO: appInfo);
		// TODO: }

		// TODO: /* Add application actions */
		// TODO: if(xfdashboard_application_button_add_popup_menu_items_for_actions(appButton, XFDASHBOARD_POPUP_MENU(popup))>0)
		// TODO: {
			// TODO: /* Add a separator to split windows from other actions in pop-up menu */
			// TODO: menuItem=xfdashboard_popup_menu_item_separator_new();
			// TODO: clutter_widget_set_x_expand(menuItem, TRUE);
			// TODO: xfdashboard_popup_menu_add_item(XFDASHBOARD_POPUP_MENU(popup), XFDASHBOARD_POPUP_MENU_ITEM(menuItem));
		// TODO: }

		// TODO: /* Add "Remove from favourites" if application button is for a favourite application */
		// TODO: if(xfdashboard_stylable_has_class(XFDASHBOARD_STYLABLE(appButton), "favourite-app"))
		// TODO: {
			// TODO: menuItem=xfdashboard_popup_menu_item_button_new();
			// TODO: xfdashboard_label_set_text(XFDASHBOARD_LABEL(menuItem), _("Remove from favourites"));
			// TODO: clutter_widget_set_x_expand(menuItem, TRUE);
			// TODO: xfdashboard_popup_menu_add_item(XFDASHBOARD_POPUP_MENU(popup), XFDASHBOARD_POPUP_MENU_ITEM(menuItem));

			// TODO: g_signal_connect(menuItem,
								// TODO: "activated",
								// TODO: G_CALLBACK(_xfdashboard_quicklaunch_on_favourite_popup_menu_item_remove_from_favourite),
								// TODO: appButton);
		// TODO: }

		// TODO: /* Add "Add to favourites" if application button is for a non-favourite application */
		// TODO: if(xfdashboard_stylable_has_class(XFDASHBOARD_STYLABLE(appButton), "dynamic-app"))
		// TODO: {
			// TODO: menuItem=xfdashboard_popup_menu_item_button_new();
			// TODO: xfdashboard_label_set_text(XFDASHBOARD_LABEL(menuItem), _("Add to favourites"));
			// TODO: clutter_widget_set_x_expand(menuItem, TRUE);
			// TODO: xfdashboard_popup_menu_add_item(XFDASHBOARD_POPUP_MENU(popup), XFDASHBOARD_POPUP_MENU_ITEM(menuItem));

			// TODO: g_signal_connect(menuItem,
								// TODO: "activated",
								// TODO: G_CALLBACK(_xfdashboard_quicklaunch_on_favourite_popup_menu_item_add_to_favourite),
								// TODO: appButton);
		// TODO: }

		// TODO: /* Activate pop-up menu */
		// TODO: xfdashboard_popup_menu_activate(XFDASHBOARD_POPUP_MENU(popup));
	// TODO: }
// TODO: }

/* Drag of a quicklaunch icon begins */
// TODO: static void _xfdashboard_quicklaunch_on_favourite_drag_begin(XfdashboardDragAction *inAction,
																// TODO: GtkWidget *inWidget,
																// TODO: gint inStageX,
																// TODO: gint inStageY,
																// TODO: gpointer inUserData)
// TODO: {
	// TODO: XfdashboardQuicklaunch			*self;
	// TODO: XfdashboardQuicklaunchPrivate	*priv;
	// TODO: XfdashboardStage				*stage;
	// TODO: GtkWidget						*container;
	// TODO: GtkWidget						*dragHandle;
	// TODO: GAppInfo						*appInfo;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inAction));
	// TODO: g_return_if_fail(XFDASHBOARD_IS_APPLICATION_BUTTON(inWidget));
	// TODO: g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(inUserData));

	// TODO: self=XFDASHBOARD_QUICKLAUNCH(inUserData);
	// TODO: priv=self->priv;

	// TODO: /* Prevent signal "clicked" from being emitted on dragged icon */
	// TODO: g_signal_handlers_block_by_func(inWidget, _xfdashboard_quicklaunch_on_application_button_clicked, inUserData);

	// TODO: /* Get stage and its container */
	// TODO: stage=xfdashboard_core_get_stage(NULL);
	// TODO: container=gtk_bin_get_child(GTK_BIN(stage));

	// TODO: /* Create a clone of application icon for drag handle and hide it
	 // TODO: * initially. It is only shown if pointer is outside of quicklaunch.
	 // TODO: */
	// TODO: appInfo=xfdashboard_application_button_get_app_info(XFDASHBOARD_APPLICATION_BUTTON(inWidget));

	// TODO: dragHandle=xfdashboard_application_button_new_from_app_info(appInfo);
	// TODO: xfdashboard_label_set_icon_size(XFDASHBOARD_LABEL(dragHandle), priv->unscaledIconSize);
	// TODO: xfdashboard_label_set_sync_icon_size(XFDASHBOARD_LABEL(dragHandle), FALSE);
	// TODO: xfdashboard_label_set_style(XFDASHBOARD_LABEL(dragHandle), XFDASHBOARD_LABEL_STYLE_ICON);
	// TODO: xfdashboard_container_add(XFDASHBOARD_CONTAINER(container), dragHandle);
	// TODO: gtk_widget_hide(dragHandle);

	// TODO: xfdashboard_drag_action_set_drag_handle(inAction, dragHandle);
// TODO: }

/* Drag of a quicklaunch icon ends */
// TODO: static void _xfdashboard_quicklaunch_on_favourite_drag_end(XfdashboardDragAction *inAction,
															// TODO: GtkWidget *inWidget,
															// TODO: gint inStageX,
															// TODO: gint inStageY,
															// TODO: gpointer inUserData)
// TODO: {
	// TODO: GtkWidget						*dragHandle;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inAction));
	// TODO: g_return_if_fail(XFDASHBOARD_IS_APPLICATION_BUTTON(inWidget));
	// TODO: g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(inUserData));

	// TODO: /* Destroy clone of application icon used as drag handle */
	// TODO: dragHandle=xfdashboard_drag_action_get_drag_handle(inAction);
	// TODO: if(dragHandle) gtk_widget_unparent(dragHandle);

	// TODO: /* Allow signal "clicked" from being emitted again */
	// TODO: g_signal_handlers_unblock_by_func(inWidget, _xfdashboard_quicklaunch_on_application_button_clicked, inUserData);
// TODO: }

/* Prevent the origin dragged widget to be drawn, i.e. to be pseudo-hidden */
// TODO: static gboolean _xfdashboard_quicklaunch_on_drop_draw_hidden_dragged_widget(XfdashboardQuicklaunch *self,
																			// TODO: cairo_t *inContext,
																			// TODO: gpointer inUserData)
// TODO: {
	// TODO: return(GDK_EVENT_STOP);
// TODO: }

/* Drag of an widget to quicklaunch as drop target begins */
// TODO: static gboolean _xfdashboard_quicklaunch_on_drop_begin(XfdashboardQuicklaunch *self,
														// TODO: XfdashboardDragAction *inDragAction,
														// TODO: gpointer inUserData)
// TODO: {
	// TODO: XfdashboardQuicklaunchPrivate	*priv;
	// TODO: GtkWidget						*dragSource;
	// TODO: GtkWidget						*draggedWidget;
	// TODO: GAppInfo						*appInfo;
	// TODO: GList							*children;
	// TODO: GList							*iter;
	// TODO: GtkWidget						*child;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self), FALSE);
	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inDragAction), FALSE);
	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_DROP_ACTION(inUserData), FALSE);

	// TODO: priv=self->priv;

	// TODO: /* Get source where dragging started and widget being dragged */
	// TODO: dragSource=xfdashboard_drag_action_get_source(inDragAction);
	// TODO: draggedWidget=xfdashboard_drag_action_get_dragged_widget(inDragAction);

	// TODO: /* Reset drag mode to nothing */
	// TODO: priv->dragMode=DRAG_MODE_NONE;

	// TODO: /* Quicklaunch can only handle drops of application buttons */
	// TODO: if(!XFDASHBOARD_IS_APPLICATION_BUTTON(draggedWidget))
	// TODO: {
		// TODO: XFDASHBOARD_DEBUG(self, ACTION,
							// TODO: "Dragged widget of type %s cannot be dropped on %s because widget of type %s is expected",
							// TODO: G_OBJECT_TYPE_NAME(draggedWidget),
							// TODO: G_OBJECT_TYPE_NAME(self),
							// TODO: g_type_name(XFDASHBOARD_TYPE_APPLICATION_BUTTON));

		// TODO: /* Return FALSE as we cannot handle this dragged widget because it is
		 // TODO: * not an application button.
		 // TODO: */
		// TODO: return(FALSE);
	// TODO: }

	// TODO: /* An application button is dragged, so fetch application information.
	 // TODO: * If it is invalid, it cannot be dropped here and we return FALSE.
	 // TODO: */
	// TODO: appInfo=xfdashboard_application_button_get_app_info(XFDASHBOARD_APPLICATION_BUTTON(draggedWidget));
	// TODO: if(!appInfo)
	// TODO: {
		// TODO: XFDASHBOARD_DEBUG(self, ACTION,
							// TODO: "The dragged widget of type %s cannot be dropped on %s because it has invalid info",
							// TODO: G_OBJECT_TYPE_NAME(draggedWidget),
							// TODO: G_OBJECT_TYPE_NAME(self));

		// TODO: /* Return FALSE as we cannot handle this dragged widget because its
		 // TODO: * application information is invalid.
		 // TODO: */
		// TODO: return(FALSE);
	// TODO: }

	// TODO: /* If source of dragged widget is this quicklaunch then set drag mode to
	 // TODO: * to 'move-existing' ...
	 // TODO: */
	// TODO: if(dragSource && XFDASHBOARD_IS_QUICKLAUNCH(dragSource))
	// TODO: {
		// TODO: priv->dragMode=DRAG_MODE_MOVE_EXISTING;
	// TODO: }
		// TODO: /* ... otherwise a new application will be dropped here, so check if
		 // TODO: * already exists to avoid duplicates. If it exists, keep drag mode
		 // TODO: * set to nothing and return FALSE as we cannot handle it. If it does
		 // TODO: * not exist, set drag mode to 'create' for a new application.
		 // TODO: */
		// TODO: else if(_xfdashboard_quicklaunch_has_favourite_appinfo(self, appInfo))
		// TODO: {
			// TODO: XFDASHBOARD_DEBUG(self, ACTION,
								// TODO: "Dragged widget of type %s cannot be dropped on %s as application '%s' is already in favourites",
								// TODO: G_OBJECT_TYPE_NAME(draggedWidget),
								// TODO: G_OBJECT_TYPE_NAME(self),
								// TODO: g_app_info_get_display_name(appInfo));

			// TODO: /* Return FALSE as this application is already in quicklaunch */
			// TODO: return(FALSE);
		// TODO: }

	// TODO: XFDASHBOARD_DEBUG(self, ACTION,
						// TODO: "Begin drag of widget %s@%p for source %s@%p on drop target %s@%p with mode '%s'",
						// TODO: G_OBJECT_TYPE_NAME(draggedWidget), draggedWidget,
						// TODO: G_OBJECT_TYPE_NAME(dragSource), dragSource,
						// TODO: G_OBJECT_TYPE_NAME(self), self,
						// TODO: priv->dragMode==DRAG_MODE_CREATE ? "create" : priv->dragMode==DRAG_MODE_MOVE_EXISTING ? "move-existing" : "none");

	// TODO: /* Create a visible copy of dragged application button and insert it
	 // TODO: * after dragged icon in quicklaunch. This one is the one which is
	 // TODO: * moved within quicklaunch. It is used as preview how quicklaunch
	 // TODO: * will look like if drop will be successful. It is also needed to
	 // TODO: * restore original order of all favourite icons if drag was
	 // TODO: * cancelled by just destroying this preview icon.
	 // TODO: * If dragging an favourite icon we will do nothing as all layout
	 // TODO: * and display function will check if a favourite icon is being
	 // TODO: * by checking for CSS class "dragged" which will be set by drag
	 // TODO: * action and will neither count the widget as a visible one and
	 // TODO: * allocating the smallest possible allocation to it to get it
	 // TODO: * not drawn - it will be pseudo-hidden. In addition we connect
	 // TODO: * to the "draw" signal of dragged widget to prevent it being
	 // TODO: * drawn - to be (pseudo-)hidden. The problem is that if we hide
	 // TODO: * the favourite icon - the dragged widget to which the drag action
	 // TODO: * is bound to - the drag action will be cancelled by GTK+.
	 // TODO: */
	// TODO: priv->dragPreviewIcon=xfdashboard_application_button_new_from_app_info(appInfo);
	// TODO: xfdashboard_label_set_icon_size(XFDASHBOARD_LABEL(priv->dragPreviewIcon), priv->unscaledIconSize);
	// TODO: xfdashboard_label_set_sync_icon_size(XFDASHBOARD_LABEL(priv->dragPreviewIcon), FALSE);
	// TODO: xfdashboard_label_set_style(XFDASHBOARD_LABEL(priv->dragPreviewIcon), XFDASHBOARD_LABEL_STYLE_ICON);
	// TODO: xfdashboard_container_add(XFDASHBOARD_CONTAINER(self), priv->dragPreviewIcon);
	// TODO: if(priv->dragMode==DRAG_MODE_CREATE) gtk_widget_hide(priv->dragPreviewIcon);

	// TODO: if(priv->dragMode==DRAG_MODE_MOVE_EXISTING)
	// TODO: {
		// TODO: xfdashboard_container_set_child_below(XFDASHBOARD_CONTAINER(self),
												// TODO: priv->dragPreviewIcon,
												// TODO: draggedWidget);

		// TODO: /* Prevent the dragged widget to be drawn */
		// TODO: g_signal_connect_swapped(draggedWidget, "draw", G_CALLBACK(_xfdashboard_quicklaunch_on_drop_draw_hidden_dragged_widget), self);
	// TODO: }

	// TODO: /* Hide all dynamically added application button for non-favourite apps */
	// TODO: children=gtk_container_get_children(GTK_CONTAINER(self));
	// TODO: for(iter=children; iter; iter=g_list_next(iter))
	// TODO: {
		// TODO: /* Only check application buttons */
		// TODO: if(!iter->data || !XFDASHBOARD_IS_APPLICATION_BUTTON(iter->data)) continue;
		// TODO: child=GTK_WIDGET(iter->data);

		// TODO: /* If widget is an application button for non-favourite apps,
		 // TODO: * hide it now.
		 // TODO: */
		// TODO: if(xfdashboard_widget_has_class(child, "dynamic-app"))
		// TODO: {
			// TODO: gtk_widget_hide(child);
		// TODO: }
	// TODO: }
	// TODO: g_list_free(children);

	// TODO: /* If we get here we could handle the drop of dragged widget here */
	// TODO: return(TRUE);
// TODO: }

/* Dragged widget was dropped on this drop target */
// TODO: static void _xfdashboard_quicklaunch_on_drop_drop(XfdashboardQuicklaunch *self,
													// TODO: XfdashboardDragAction *inDragAction,
													// TODO: gint inX,
													// TODO: gint inY,
													// TODO: gpointer inUserData)
// TODO: {
	// TODO: XfdashboardQuicklaunchPrivate		*priv;
	// TODO: GtkWidget							*draggedWidget;
	// TODO: GList								*children;
	// TODO: GList								*iter;
	// TODO: GtkWidget							*child;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));
	// TODO: g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inDragAction));
	// TODO: g_return_if_fail(XFDASHBOARD_IS_DROP_ACTION(inUserData));

	// TODO: priv=self->priv;

	// TODO: /* Get dragged widget */
	// TODO: draggedWidget=xfdashboard_action_get_widget(XFDASHBOARD_ACTION(inDragAction));

	// TODO: /* Allow the dragged widget to be drawn again */
	// TODO: g_signal_handlers_disconnect_by_func(draggedWidget, G_CALLBACK(_xfdashboard_quicklaunch_on_drop_draw_hidden_dragged_widget), self);

	// TODO: /* Remove dynamically added non-favourite application buttons and
	 // TODO: * emit signal when a favourite icon was added.
	 // TODO: */
	// TODO: if(priv->dragMode==DRAG_MODE_CREATE)
	// TODO: {
		// TODO: GAppInfo						*appInfo;
		// TODO: GtkWidget						*widget;

		// TODO: xfdashboard_notify(CLUTTER_ACTOR(self),
							// TODO: xfdashboard_application_button_get_icon_name(XFDASHBOARD_APPLICATION_BUTTON(draggedWidget)),
							// TODO: _("Favourite '%s' added"),
							// TODO: xfdashboard_application_button_get_display_name(XFDASHBOARD_APPLICATION_BUTTON(draggedWidget)));

		// TODO: appInfo=xfdashboard_application_button_get_app_info(XFDASHBOARD_APPLICATION_BUTTON(draggedWidget));
		// TODO: if(appInfo)
		// TODO: {
			// TODO: /* Remove any application button marked as dynamically added for non-favourite
			 // TODO: * apps for the newly added favourite if available.
			 // TODO: */
			// TODO: widget=_xfdashboard_quicklaunch_get_widget_for_appinfo(self, appInfo);
			// TODO: if(widget) gtk_widget_unparent(widget);

			// TODO: /* Emit signal for newly added favourite */
			// TODO: g_signal_emit(self, XfdashboardQuicklaunchSignals[SIGNAL_FAVOURITE_ADDED], 0, appInfo);
		// TODO: }

		// TODO: /* Set CSS class for favourite to get it included when property is updated
		 // TODO: * in function _xfdashboard_quicklaunch_update_property_from_icons.
		 // TODO: */
		// TODO: xfdashboard_widget_add_class(priv->dragPreviewIcon, "favourite-app");
	// TODO: }

	// TODO: /* If drag mode is reorder move originally dragged application icon
	 // TODO: * to its final position and destroy preview application icon.
	 // TODO: */
	// TODO: if(priv->dragMode==DRAG_MODE_MOVE_EXISTING)
	// TODO: {
		// TODO: xfdashboard_container_set_child_below(XFDASHBOARD_CONTAINER(self),
												// TODO: draggedWidget,
												// TODO: priv->dragPreviewIcon);
		// TODO: gtk_widget_show(draggedWidget);

		// TODO: if(priv->dragPreviewIcon)
		// TODO: {
			// TODO: gtk_widget_unparent(priv->dragPreviewIcon);
			// TODO: priv->dragPreviewIcon=NULL;
		// TODO: }
	// TODO: }

	// TODO: /* Show (remaining) hidden application buttons for non-favourite apps again */
	// TODO: children=gtk_container_get_children(GTK_CONTAINER(self));
	// TODO: for(iter=children; iter; iter=g_list_next(iter))
	// TODO: {
		// TODO: /* Only check application buttons */
		// TODO: if(!iter->data || !XFDASHBOARD_IS_APPLICATION_BUTTON(iter->data)) continue;
		// TODO: child=GTK_WIDGET(iter->data);

		// TODO: /* If widget is an application button for non-favourite apps,
		 // TODO: * hide it now.
		 // TODO: */
		// TODO: if(xfdashboard_widget_has_class(child, "dynamic-app"))
		// TODO: {
			// TODO: gtk_widget_show(child);
		// TODO: }
	// TODO: }
	// TODO: g_list_free(children);

	// TODO: /* Update favourites from icon order */
	// TODO: _xfdashboard_quicklaunch_update_property_from_icons(self);

	// TODO: /* Reset drag mode */
	// TODO: priv->dragMode=DRAG_MODE_NONE;
// TODO: }

/* Drag of an widget to this drop target ended without widget being dropped here */
// TODO: static void _xfdashboard_quicklaunch_on_drop_end(XfdashboardQuicklaunch *self,
													// TODO: XfdashboardDragAction *inDragAction,
													// TODO: gpointer inUserData)
// TODO: {
	// TODO: XfdashboardQuicklaunchPrivate		*priv;
	// TODO: GtkWidget							*draggedWidget;
	// TODO: GList								*children;
	// TODO: GList								*iter;
	// TODO: GtkWidget							*child;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));
	// TODO: g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inDragAction));
	// TODO: g_return_if_fail(XFDASHBOARD_IS_DROP_ACTION(inUserData));

	// TODO: priv=self->priv;

	// TODO: /* Get dragged widget */
	// TODO: draggedWidget=xfdashboard_action_get_widget(XFDASHBOARD_ACTION(inDragAction));

	// TODO: /* Allow the dragged widget to be drawn again */
	// TODO: g_signal_handlers_disconnect_by_func(draggedWidget, G_CALLBACK(_xfdashboard_quicklaunch_on_drop_draw_hidden_dragged_widget), self);

	// TODO: /* Show hidden application buttons for non-favourite apps again */
	// TODO: children=gtk_container_get_children(GTK_CONTAINER(self));
	// TODO: for(iter=children; iter; iter=g_list_next(iter))
	// TODO: {
		// TODO: /* Only check application buttons */
		// TODO: if(!iter->data || !XFDASHBOARD_IS_APPLICATION_BUTTON(iter->data)) continue;
		// TODO: child=GTK_WIDGET(iter->data);

		// TODO: /* If widget is an application button for non-favourite apps,
		 // TODO: * hide it now.
		 // TODO: */
		// TODO: if(xfdashboard_widget_has_class(child, "dynamic-app"))
		// TODO: {
			// TODO: gtk_widget_show(child);
		// TODO: }
	// TODO: }
	// TODO: g_list_free(children);

	// TODO: /* Destroy preview icon and show originally dragged favourite icon.
	 // TODO: * Doing it this way will restore the order of favourite icons.
	 // TODO: */
	// TODO: if(priv->dragPreviewIcon)
	// TODO: {
		// TODO: gtk_widget_unparent(priv->dragPreviewIcon);
		// TODO: priv->dragPreviewIcon=NULL;
	// TODO: }

	// TODO: if(priv->dragMode==DRAG_MODE_MOVE_EXISTING) gtk_widget_show(draggedWidget);
	// TODO: priv->dragMode=DRAG_MODE_NONE;
// TODO: }

/* Drag of an widget entered this drop target */
// TODO: static void _xfdashboard_quicklaunch_on_drop_enter(XfdashboardQuicklaunch *self,
													// TODO: XfdashboardDragAction *inDragAction,
													// TODO: gpointer inUserData)
// TODO: {
	// TODO: GtkWidget					*dragHandle;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));
	// TODO: g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inDragAction));
	// TODO: g_return_if_fail(XFDASHBOARD_IS_DROP_ACTION(inUserData));

	// TODO: /* Get drag handle and hide it in this quicklaunch */
	// TODO: dragHandle=xfdashboard_drag_action_get_drag_handle(XFDASHBOARD_DRAG_ACTION(inDragAction));
	// TODO: gtk_widget_hide(dragHandle);
// TODO: }

/* Drag of an widget moves over this drop target */
// TODO: static void _xfdashboard_quicklaunch_on_drop_motion(XfdashboardQuicklaunch *self,
													// TODO: XfdashboardDragAction *inDragAction,
													// TODO: gint inX,
													// TODO: gint inY,
													// TODO: gpointer inUserData)
// TODO: {
	// TODO: XfdashboardQuicklaunchPrivate	*priv;
	// TODO: GtkWidget						*draggedWidget;
	// TODO: GtkWidget						*dragHandle;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));
	// TODO: g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inDragAction));
	// TODO: g_return_if_fail(XFDASHBOARD_IS_DROP_ACTION(inUserData));

	// TODO: priv=self->priv;

	// TODO: /* Get widget being dragged and the drag handle */
	// TODO: draggedWidget=xfdashboard_action_get_widget(XFDASHBOARD_ACTION(inDragAction));
	// TODO: dragHandle=xfdashboard_drag_action_get_drag_handle(inDragAction);

	// TODO: /* Get new position of preview application icon in quicklaunch
	 // TODO: * if dragged widget is an application icon
	 // TODO: */
	// TODO: if(XFDASHBOARD_IS_APPLICATION_BUTTON(draggedWidget))
	// TODO: {
		// TODO: XfdashboardStage			*stage;
		// TODO: gboolean					oldPreviewSensitive;
		// TODO: gboolean					oldHandleSensitive;
		// TODO: gint						stageX, stageY;
		// TODO: gint						deltaX, deltaY;
		// TODO: GtkWidget					*widgetUnderMouse;

		// TODO: /* Preview icon and drag handle should not be reactive to prevent
		 // TODO: * xfdashboard_stage_get_widget_at_position() choosing one of both
		 // TODO: * as the widget under mouse. But remember their state to reset it later.
		 // TODO: */
		// TODO: oldPreviewSensitive=gtk_widget_get_sensitive(priv->dragPreviewIcon);
		// TODO: gtk_widget_set_sensitive(priv->dragPreviewIcon, FALSE);

		// TODO: oldHandleSensitive=gtk_widget_get_sensitive(dragHandle);
		// TODO: gtk_widget_set_sensitive(dragHandle, FALSE);

		// TODO: /* Get new position and move preview icon */
		// TODO: xfdashboard_drag_action_get_motion_coords(inDragAction, &stageX, &stageY);
		// TODO: xfdashboard_drag_action_get_motion_delta(inDragAction, &deltaX, &deltaY);

		// TODO: stage=xfdashboard_core_get_stage(NULL);
		// TODO: widgetUnderMouse=xfdashboard_stage_get_widget_at_position(stage, stageX, stageY);
		// TODO: if(G_LIKELY(widgetUnderMouse) &&
			// TODO: XFDASHBOARD_IS_APPLICATION_BUTTON(widgetUnderMouse) &&
			// TODO: widgetUnderMouse!=priv->dragPreviewIcon)
		// TODO: {
			// TODO: if((priv->orientation==GTK_ORIENTATION_HORIZONTAL && deltaX<0) ||
				// TODO: (priv->orientation==GTK_ORIENTATION_VERTICAL && deltaY<0))
			// TODO: {
				// TODO: xfdashboard_container_set_child_below(XFDASHBOARD_CONTAINER(self),
														// TODO: priv->dragPreviewIcon,
														// TODO: widgetUnderMouse);
			// TODO: }
				// TODO: else
				// TODO: {
					// TODO: xfdashboard_container_set_child_above(XFDASHBOARD_CONTAINER(self),
															// TODO: priv->dragPreviewIcon,
															// TODO: widgetUnderMouse);
				// TODO: }

			// TODO: /* Show preview icon now if drag mode is "new". Doing it earlier will
			 // TODO: * show preview icon at wrong position when entering quicklaunch
			 // TODO: */
			// TODO: if(priv->dragMode==DRAG_MODE_CREATE) gtk_widget_show(priv->dragPreviewIcon);
		// TODO: }

		// TODO: /* Reset reactive state of preview icon and drag handle */
		// TODO: gtk_widget_set_sensitive(priv->dragPreviewIcon, oldPreviewSensitive);
		// TODO: gtk_widget_set_sensitive(dragHandle, oldHandleSensitive);
	// TODO: }
// TODO: }

/* Drag of an widget entered this drop target */
// TODO: static void _xfdashboard_quicklaunch_on_drop_leave(XfdashboardQuicklaunch *self,
													// TODO: XfdashboardDragAction *inDragAction,
													// TODO: gpointer inUserData)
// TODO: {
	// TODO: XfdashboardQuicklaunchPrivate	*priv;
	// TODO: GtkWidget						*dragHandle;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));
	// TODO: g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inDragAction));
	// TODO: g_return_if_fail(XFDASHBOARD_IS_DROP_ACTION(inUserData));

	// TODO: priv=self->priv;

	// TODO: /* Get drag handle and show drag handle outside this quicklaunch */
	// TODO: dragHandle=xfdashboard_drag_action_get_drag_handle(XFDASHBOARD_DRAG_ACTION(inDragAction));
	// TODO: gtk_widget_show(dragHandle);

	// TODO: /* Hide preview icon if drag mode is "create new" favourite */
	// TODO: if(priv->dragMode==DRAG_MODE_CREATE) gtk_widget_hide(priv->dragPreviewIcon);
// TODO: }

/* Drag of an widget to trash drop target begins */
// TODO: static gboolean _xfdashboard_quicklaunch_on_trash_drop_begin(XfdashboardQuicklaunch *self,
																// TODO: XfdashboardDragAction *inDragAction,
																// TODO: gpointer inUserData)
// TODO: {
	// TODO: XfdashboardQuicklaunchPrivate	*priv;
	// TODO: GtkWidget						*dragSource;
	// TODO: GtkWidget						*draggedWidget;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self), FALSE);
	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inDragAction), FALSE);
	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_DROP_ACTION(inUserData), FALSE);

	// TODO: priv=self->priv;

	// TODO: /* Get source where dragging started and widget being dragged */
	// TODO: dragSource=xfdashboard_drag_action_get_source(inDragAction);
	// TODO: draggedWidget=xfdashboard_action_get_widget(XFDASHBOARD_ACTION(inDragAction));

	// TODO: /* Check if we can handle dragged widget from given source */
	// TODO: if(XFDASHBOARD_IS_QUICKLAUNCH(dragSource) &&
		// TODO: XFDASHBOARD_IS_APPLICATION_BUTTON(draggedWidget))
	// TODO: {
		// TODO: /* Dragged widget is a favourite icon from quicklaunch. So hide
		 // TODO: * "applications" button and show an unhighlited trash button instead.
		 // TODO: * Trash button will be hidden and "applications" button shown again
		 // TODO: * when drag ends.
		 // TODO: */
		// TODO: gtk_widget_hide(priv->appsButton);
		// TODO: gtk_widget_show(priv->trashButton);

		// TODO: return(TRUE);
	// TODO: }

	// TODO: /* If we get here we cannot handle dragged widget at trash drop target */
	// TODO: return(FALSE);
// TODO: }

/* Dragged widget was dropped on trash drop target */
// TODO: static void _xfdashboard_quicklaunch_on_trash_drop_drop(XfdashboardQuicklaunch *self,
															// TODO: XfdashboardDragAction *inDragAction,
															// TODO: gfloat inX,
															// TODO: gfloat inY,
															// TODO: gpointer inUserData)
// TODO: {
	// TODO: XfdashboardQuicklaunchPrivate	*priv;
	// TODO: GtkWidget						*draggedWidget;
	// TODO: GAppInfo						*appInfo;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));
	// TODO: g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inDragAction));
	// TODO: g_return_if_fail(XFDASHBOARD_IS_DROP_ACTION(inUserData));

	// TODO: priv=self->priv;

	// TODO: /* Get dragged favourite icon */
	// TODO: draggedWidget=xfdashboard_action_get_widget(XFDASHBOARD_ACTION(inDragAction));

	// TODO: /* Notify about removal of favourite icon */
	// TODO: xfdashboard_notify(CLUTTER_ACTOR(self),
						// TODO: xfdashboard_application_button_get_icon_name(XFDASHBOARD_APPLICATION_BUTTON(draggedWidget)),
						// TODO: _("Favourite '%s' removed"),
						// TODO: xfdashboard_application_button_get_display_name(XFDASHBOARD_APPLICATION_BUTTON(draggedWidget)));

	// TODO: /* Emit signal and re-add removed favourite as dynamically added
	 // TODO: * application button for non-favourites apps when it is still running.
	 // TODO: */
	// TODO: appInfo=xfdashboard_application_button_get_app_info(XFDASHBOARD_APPLICATION_BUTTON(draggedWidget));
	// TODO: if(appInfo)
	// TODO: {
		// TODO: /* Emit signal */
		// TODO: g_signal_emit(self, XfdashboardQuicklaunchSignals[SIGNAL_FAVOURITE_REMOVED], 0, appInfo);

		// TODO: /* Re-add removed favourite as dynamically added application button
		 // TODO: * for non-favourites apps when it is still running.
		 // TODO: */
		// TODO: if(xfdashboard_application_tracker_is_running_by_app_info(priv->appTracker, appInfo))
		// TODO: {
			// TODO: GtkWidget				*widget;

			// TODO: widget=_xfdashboard_quicklaunch_create_dynamic_widget(self, appInfo);
			// TODO: xfdashboard_container_add(XFDASHBOARD_CONTAINER(self), widget);
			// TODO: gtk_widget_show(widget);
		// TODO: }
	// TODO: }

	// TODO: /* Destroy dragged favourite icon before updating property */
	// TODO: gtk_widget_unparent(draggedWidget);

	// TODO: /* Destroy preview icon before updating property */
	// TODO: if(priv->dragPreviewIcon)
	// TODO: {
		// TODO: gtk_widget_unparent(priv->dragPreviewIcon);
		// TODO: priv->dragPreviewIcon=NULL;
	// TODO: }

	// TODO: /* Show "applications" button again and hide trash button instead */
	// TODO: gtk_widget_hide(priv->trashButton);
	// TODO: gtk_widget_show(priv->appsButton);

	// TODO: /* Update favourites from icon order */
	// TODO: _xfdashboard_quicklaunch_update_property_from_icons(self);

	// TODO: /* Reset drag mode */
	// TODO: priv->dragMode=DRAG_MODE_NONE;
// TODO: }

/* Drag of an widget to trash drop target ended without widget being dropped here */
// TODO: static void _xfdashboard_quicklaunch_on_trash_drop_end(XfdashboardQuicklaunch *self,
														// TODO: XfdashboardDragAction *inDragAction,
														// TODO: gpointer inUserData)
// TODO: {
	// TODO: XfdashboardQuicklaunchPrivate	*priv;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));
	// TODO: g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inDragAction));
	// TODO: g_return_if_fail(XFDASHBOARD_IS_DROP_ACTION(inUserData));

	// TODO: priv=self->priv;

	// TODO: /* Show "applications" button again and hide trash button instead */
	// TODO: gtk_widget_hide(priv->trashButton);
	// TODO: gtk_widget_show(priv->appsButton);
// TODO: }

/* Drag of an widget entered trash drop target */
// TODO: static void _xfdashboard_quicklaunch_on_trash_drop_enter(XfdashboardQuicklaunch *self,
															// TODO: XfdashboardDragAction *inDragAction,
															// TODO: gpointer inUserData)
// TODO: {
	// TODO: XfdashboardQuicklaunchPrivate	*priv;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));
	// TODO: g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inDragAction));
	// TODO: g_return_if_fail(XFDASHBOARD_IS_DROP_ACTION(inUserData));

	// TODO: priv=self->priv;

	// TODO: /* Set toggle state on trash drop target as dragged widget is over it */
	// TODO: xfdashboard_toggle_button_set_toggle_state(XFDASHBOARD_TOGGLE_BUTTON(priv->trashButton), TRUE);
// TODO: }

/* Drag of an widget leaves trash drop target */
// TODO: static void _xfdashboard_quicklaunch_on_trash_drop_leave(XfdashboardQuicklaunch *self,
															// TODO: XfdashboardDragAction *inDragAction,
															// TODO: gpointer inUserData)
// TODO: {
	// TODO: XfdashboardQuicklaunchPrivate	*priv;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));
	// TODO: g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inDragAction));
	// TODO: g_return_if_fail(XFDASHBOARD_IS_DROP_ACTION(inUserData));

	// TODO: priv=self->priv;

	// TODO: /* Set toggle state on trash drop target as dragged widget is over it */
	// TODO: xfdashboard_toggle_button_set_toggle_state(XFDASHBOARD_TOGGLE_BUTTON(priv->trashButton), FALSE);
// TODO: }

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
	// TODO: action=xfdashboard_click_action_new();
	// TODO: g_signal_connect_swapped(action, "clicked", G_CALLBACK(_xfdashboard_quicklaunch_on_favourite_popup_menu), self);
	// TODO: xfdashboard_actor_add_action(XFDASHBOARD_ACTOR(widget), action);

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
	// TODO: action=xfdashboard_click_action_new();
	// TODO: g_signal_connect_swapped(action, "clicked", G_CALLBACK(_xfdashboard_quicklaunch_on_favourite_popup_menu), self);
	// TODO: xfdashboard_actor_add_action(XFDASHBOARD_ACTOR(widget), action);

	/* Set up and add drag'n'drop action */
	// TODO: action=xfdashboard_drag_action_new_with_source(GTK_WIDGET(self));
	// TODO: g_signal_connect(action, "drag-begin", G_CALLBACK(_xfdashboard_quicklaunch_on_favourite_drag_begin), self);
	// TODO: g_signal_connect(action, "drag-end", G_CALLBACK(_xfdashboard_quicklaunch_on_favourite_drag_end), self);
	// TODO: xfdashboard_actor_add_action(XFDASHBOARD_ACTOR(widget), action);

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
	// TODO: g_object_notify_by_pspec(G_OBJECT(self), XfdashboardQuicklaunchProperties[PROP_FAVOURITES]);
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

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));

	priv=self->priv;
	currentSelectionAppInfo=NULL;

	/* If current selection is an application button then remember it
	 * to reselect it after favourites are re-setup.
	 */
	if(priv->selectedItem &&
		XFDASHBOARD_IS_APPLICATION_BUTTON(priv->selectedItem))
	{
		currentSelectionAppInfo=xfdashboard_application_button_get_app_info(XFDASHBOARD_APPLICATION_BUTTON(priv->selectedItem));

		XFDASHBOARD_DEBUG(self, ACTOR,
							"Going to destroy current selection %p (%s) for desktop ID '%s'",
							priv->selectedItem, G_OBJECT_TYPE_NAME(priv->selectedItem),
							g_app_info_get_id(xfdashboard_application_button_get_app_info(XFDASHBOARD_APPLICATION_BUTTON(priv->selectedItem))));
	}

	/* Remove all application buttons. It is safe to destroy the currently
	 * iterated widget as the list is a simple copy of all children of the
	 * container which needs to be freed after use. As long as we just
	 * iterate forward and use the list and each of its entries once,
	 * it is safe.
	 */
	for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Remove only favourite application buttons */
		if(XFDASHBOARD_IS_APPLICATION_BUTTON(child))
		{
			if(xfdashboard_stylable_has_class(XFDASHBOARD_STYLABLE(child), "favourite-app"))
			{
				gtk_widget_unparent(child);
			}
		}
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
				// TODO: xfdashboard_focusable_set_selection(XFDASHBOARD_FOCUSABLE(self), widget);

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

/* Get scale factor to fit all children into given width */
static void _xfdashboard_quicklaunch_get_scale_for_width(XfdashboardQuicklaunch *self,
															gint inForWidth,
															gfloat *outMinimumScale,
															gfloat *outNaturalScale)
{
	XfdashboardQuicklaunchPrivate	*priv;
	GtkWidget						*child;
	gint							numberChildren;
	gint							totalMinimum, totalNatural;
	gint							scalableMinimum, scalableNatural;
	gint							childSize;
	gint							childMinimum, childNatural;
	gfloat							scaleMinimum, scaleNatural;
	gboolean						recheck;

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));
	g_return_if_fail(inForWidth>=0);

	priv=self->priv;

	/* Count visible children and determine their total height */
	numberChildren=0;
	totalMinimum=totalNatural=0;
	for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Only check visible children */
		if(!gtk_widget_is_visible(child)) continue;

		/* Skip children being dragged */
		if(_xfdashboard_quicklaunch_child_is_dragged(self, child)) continue;

		/* Get height of child */
		gtk_widget_measure(child,
							GTK_ORIENTATION_HORIZONTAL,
							-1,
							&childMinimum, &childNatural,
							NULL, NULL);

		/* Determine total size so far */
		totalMinimum+=ceil(childMinimum);
		totalNatural+=ceil(childNatural);

		/* Count visible children */
		numberChildren++;
	}

	/* If no visible child was detected, return maximum scale for minimum and
	 * natural scale.
	 */
	if(numberChildren==0)
	{
		/* Store maximum scale factor */
		if(outMinimumScale) *outMinimumScale=priv->scaleMax;
		if(outNaturalScale) *outNaturalScale=priv->scaleMax;

		return;
	}

	/* Determine scalable height. That is the height without spacing
	 * between children and the spacing used as padding.
	 */
	scalableMinimum=scalableNatural=inForWidth-((numberChildren-1)*priv->spacing);

	/* Get scale factors */
	scaleMinimum=priv->scaleMax;
	if(totalMinimum>0)
	{
		scaleMinimum=floor((scalableMinimum/totalMinimum)/priv->scaleStep)*priv->scaleStep;
		scaleMinimum=MIN(scaleMinimum, priv->scaleMax);
		scaleMinimum=MAX(scaleMinimum, priv->scaleMin);
	}

	scaleNatural=priv->scaleMax;
	if(totalMinimum>0)
	{
		scaleNatural=floor((scalableNatural/totalNatural)/priv->scaleStep)*priv->scaleStep;
		scaleNatural=MIN(scaleNatural, priv->scaleMax);
		scaleNatural=MAX(scaleNatural, priv->scaleMin);
	}

	/* Check if all visible children would really fit into height
	 * otherwise we need to decrease scale factor one step down
	 */
	if(scaleMinimum>priv->scaleMin)
	{
		do
		{
			recheck=FALSE;
			totalMinimum=0;

			/* Iterate through visible children and sum their scaled widths */
			for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
			{
				/* Only check visible children */
				if(!gtk_widget_is_visible(child)) continue;

				/* Skip children being dragged */
				if(_xfdashboard_quicklaunch_child_is_dragged(self, child)) continue;

				/* Add scaled size of child to total height */
				gtk_widget_measure(child,
									GTK_ORIENTATION_HORIZONTAL,
									-1,
									&childSize, NULL,
									NULL, NULL);

				totalMinimum+=ceil(childSize*scaleMinimum)+priv->spacing;
			}

			/* Add spacing between children */
			if(numberChildren>0) totalMinimum+=(numberChildren-1)*priv->spacing;

			/* If total width is greater than given width, decrease scale factor
			 * by one step and recheck
			 */
			if(totalMinimum>inForWidth && scaleMinimum>priv->scaleMin)
			{
				scaleMinimum-=priv->scaleStep;
				recheck=TRUE;
			}
		}
		while(recheck==TRUE);
	}

	if(scaleNatural>priv->scaleMin)
	{
		do
		{
			recheck=FALSE;
			totalNatural=0;

			/* Iterate through visible children and sum their scaled widths */
			for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
			{
				/* Only check visible children */
				if(!gtk_widget_is_visible(child)) continue;

				/* Skip children being dragged */
				if(_xfdashboard_quicklaunch_child_is_dragged(self, child)) continue;

				/* Add scaled size of child to total width */
				gtk_widget_measure(child,
									GTK_ORIENTATION_HORIZONTAL,
									-1,
									NULL, &childSize,
									NULL, NULL);

				totalNatural+=ceil(childSize*scaleNatural);
			}

			/* Add spacing between children */
			if(numberChildren>0) totalNatural+=(numberChildren-1)*priv->spacing;

			/* If total width is greater than given width, decrease scale factor
			 * by one step and recheck.
			 */
			if(totalNatural>inForWidth && scaleNatural>priv->scaleMin)
			{
				scaleNatural-=priv->scaleStep;
				recheck=TRUE;
			}
		}
		while(recheck==TRUE);
	}

	/* Store found scale factors */
	if(outMinimumScale) *outMinimumScale=scaleMinimum;
	if(outNaturalScale) *outNaturalScale=scaleNatural;
}


/* Get scale factor to fit all children into given height */
static void _xfdashboard_quicklaunch_get_scale_for_height(XfdashboardQuicklaunch *self,
															gint inForHeight,
															gfloat *outMinimumScale,
															gfloat *outNaturalScale)
{
	XfdashboardQuicklaunchPrivate	*priv;
	GtkWidget						*child;
	gint							numberChildren;
	gint							totalMinimum, totalNatural;
	gint							scalableMinimum, scalableNatural;
	gint							childSize;
	gint							childMinimum, childNatural;
	gfloat							scaleMinimum, scaleNatural;
	gboolean						recheck;

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));
	g_return_if_fail(inForHeight>=0);

	priv=self->priv;


	/* Count visible children and determine their total height */
	numberChildren=0;
	totalMinimum=totalNatural=0;
	for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Only check visible children */
		if(!gtk_widget_is_visible(child)) continue;

		/* Skip children being dragged */
		if(_xfdashboard_quicklaunch_child_is_dragged(self, child)) continue;

		/* Get height of child */
		gtk_widget_measure(child,
							GTK_ORIENTATION_VERTICAL,
							-1,
							&childMinimum, &childNatural,
							NULL, NULL);

		/* Determine total size so far */
		totalMinimum+=ceil(childMinimum);
		totalNatural+=ceil(childNatural);

		/* Count visible children */
		numberChildren++;
	}

	/* If no visible child was detected, return maximum scale for minimum and
	 * natural scale.
	 */
	if(numberChildren==0)
	{
		/* Store maximum scale factor */
		if(outMinimumScale) *outMinimumScale=priv->scaleMax;
		if(outNaturalScale) *outNaturalScale=priv->scaleMax;

		return;
	}

	/* Determine scalable height. That is the height without spacing
	 * between children and the spacing used as padding.
	 */
	scalableMinimum=scalableNatural=inForHeight-((numberChildren-1)*priv->spacing);

	/* Get scale factors */
	scaleMinimum=priv->scaleMax;
	if(totalMinimum>0)
	{
		scaleMinimum=floor(((gfloat)scalableMinimum/totalMinimum)/priv->scaleStep)*priv->scaleStep;
		scaleMinimum=MIN(scaleMinimum, priv->scaleMax);
		scaleMinimum=MAX(scaleMinimum, priv->scaleMin);
	}

	scaleNatural=priv->scaleMax;
	if(totalMinimum>0)
	{
		scaleNatural=floor(((gfloat)scalableNatural/totalNatural)/priv->scaleStep)*priv->scaleStep;
		scaleNatural=MIN(scaleNatural, priv->scaleMax);
		scaleNatural=MAX(scaleNatural, priv->scaleMin);
	}

	/* Check if all visible children would really fit into height
	 * otherwise we need to decrease scale factor one step down
	 */
	if(scaleMinimum>priv->scaleMin)
	{
		do
		{
			recheck=FALSE;
			totalMinimum=0;

			/* Iterate through visible children and sum their scaled heights */
			for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
			{
				/* Only check visible children */
				if(!gtk_widget_is_visible(child)) continue;

				/* Skip children being dragged */
				if(_xfdashboard_quicklaunch_child_is_dragged(self, child)) continue;

				/* Add scaled size of child to total height */
				gtk_widget_measure(child,
									GTK_ORIENTATION_VERTICAL,
									-1,
									&childSize, NULL,
									NULL, NULL);

				totalMinimum+=ceil(childSize*scaleMinimum);
			}

			/* Add spacing between children */
			if(numberChildren>0) totalMinimum+=(numberChildren-1)*priv->spacing;

			/* If total height is greater than given height, decrease scale
			 * factor by one step and recheck.
			 */
			if(totalMinimum>inForHeight && scaleMinimum>priv->scaleMin)
			{
				scaleMinimum-=priv->scaleStep;
				recheck=TRUE;
			}
		}
		while(recheck==TRUE);
	}

	if(scaleNatural>priv->scaleMin)
	{
		do
		{
			recheck=FALSE;
			totalNatural=0;

			/* Iterate through visible children and sum their scaled heights */
			for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
			{
				/* Only check visible children */
				if(!gtk_widget_is_visible(child)) continue;

				/* Skip children being dragged */
				if(_xfdashboard_quicklaunch_child_is_dragged(self, child)) continue;

				/* Add scaled size of child to total height */
				gtk_widget_measure(child,
									GTK_ORIENTATION_VERTICAL,
									-1,
									NULL, &childSize,
									NULL, NULL);

				totalNatural+=ceil(childSize*scaleNatural);
			}

			/* Add spacing between children */
			if(numberChildren>0) totalNatural+=(numberChildren-1)*priv->spacing;

			/* If total height is greater than given height, decrease scale
			 * factor by one step and recheck.
			 */
			if(totalNatural>inForHeight && scaleNatural>priv->scaleMin)
			{
				scaleNatural-=priv->scaleStep;
				recheck=TRUE;
			}
		}
		while(recheck==TRUE);
	}

	/* Store found scale factors */
	if(outMinimumScale) *outMinimumScale=scaleMinimum;
	if(outNaturalScale) *outNaturalScale=scaleNatural;
}

/* Get previous selectable widget in quicklaunch */
// TODO: static GtkWidget* _xfdashboard_quicklaunch_get_previous_selectable(XfdashboardQuicklaunch *self,
																	// TODO: GtkWidget *inSelection)
// TODO: {
	// TODO: GtkWidget			*child;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self), NULL);

	// TODO: child=NULL;


	// TODO: /* Find position of provided selected widget and begin with previous one or
	 // TODO: * start at end of list of children if no selected widget was provided.
	 // TODO: */
	// TODO: if(inSelection)
	// TODO: {
		// TODO: iter=g_list_find(children, inSelection);
		// TODO: iter=g_list_previous(iter);
	// TODO: }
		// TODO: else
		// TODO: {
			// TODO: iter=g_list_last(children);
		// TODO: }

	// TODO: /* If a position to start lookup was found, iterate through remaining
	 // TODO: * children and get the first previous selectable widget.
	 // TODO: */
	// TODO: if(iter)
	// TODO: {
		// TODO: /* Iterate through remaining children and lookup new selectable widget */
		// TODO: do
		// TODO: {
			// TODO: /* If currently iterated child is visible, remember it as new
			 // TODO: * selectable one.
			 // TODO: */
			// TODO: if(iter->data &&
				// TODO: GTK_IS_WIDGET(iter->data) &&
				// TODO: gtk_widget_is_visible(GTK_WIDGET(iter->data)))
			// TODO: {
				// TODO: child=GTK_WIDGET(iter->data);
			// TODO: }

			// TODO: /* Continue with previous child */
			// TODO: iter=g_list_previous(iter);
		// TODO: }
		// TODO: while(!child && iter);
	// TODO: }

	// TODO: /* Return found previous selectable widget */
	// TODO: return(child);
// TODO: }

/* Get next selectable widget in quicklaunch */
// TODO: static GtkWidget* _xfdashboard_quicklaunch_get_next_selectable(XfdashboardQuicklaunch *self,
																// TODO: GtkWidget *inSelection)
// TODO: {
	// TODO: GtkWidget			*child;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self), NULL);
	// TODO: g_return_val_if_fail(!inSelection || GTK_IS_WIDGET(inSelection), NULL);

	// TODO: child=NULL;

	// TODO: /* Find position of provided selected widget and begin with next one or
	 // TODO: * start at beginning of list of children if no selected widget was provided
	 // TODO: */
	// TODO: if(inSelection)
	// TODO: {
		// TODO: iter=g_list_find(children, inSelection);
		// TODO: iter=g_list_next(iter);
	// TODO: }
		// TODO: else
		// TODO: {
			// TODO: iter=children;
		// TODO: }

	// TODO: /* If a position to start lookup was found, iterate through remaining
	 // TODO: * children and get the first next selectable widget.
	 // TODO: */
	// TODO: if(iter)
	// TODO: {
		// TODO: /* Iterate through remaining children and lookup new selectable widget */
		// TODO: do
		// TODO: {
			// TODO: /* If currently iterated child is visible, remember it as new
			 // TODO: * selectable one.
			 // TODO: */
			// TODO: if(iter->data &&
				// TODO: GTK_IS_WIDGET(iter->data) &&
				// TODO: gtk_widget_is_visible(GTK_WIDGET(iter->data)))
			// TODO: {
				// TODO: child=GTK_WIDGET(iter->data);
			// TODO: }

			// TODO: /* Continue with next child */
			// TODO: iter=g_list_next(iter);
		// TODO: }
		// TODO: while(!child && iter);
	// TODO: }

	// TODO: /* Return found previous selectable widget */
	// TODO: return(child);
// TODO: }

/* Action signal to add current selected item as favourite was emitted */
// TODO: static gboolean _xfdashboard_quicklaunch_selection_add_favourite(XfdashboardQuicklaunch *self,
																	// TODO: XfdashboardFocusable *inSource,
																	// TODO: const gchar *inAction,
																	// TODO: GdkEvent *inEvent)
// TODO: {
	// TODO: XfdashboardQuicklaunchPrivate	*priv;
	// TODO: GtkWidget						*currentSelection;
	// TODO: GAppInfo						*appInfo;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self), GDK_EVENT_PROPAGATE);
	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inSource), GDK_EVENT_PROPAGATE);
	// TODO: g_return_val_if_fail(inEvent, GDK_EVENT_PROPAGATE);

	// TODO: priv=self->priv;

	// TODO: /* Get current selection of focusable widget and check if it is an widget
	 // TODO: * derived from XfdashboardApplicationButton.
	 // TODO: */
	// TODO: currentSelection=xfdashboard_focusable_get_selection(inSource);
	// TODO: if(!currentSelection)
	// TODO: {
		// TODO: XFDASHBOARD_DEBUG(self, ACTOR,
							// TODO: "Source widget %s has no selection and no favourite can be added.",
							// TODO: G_OBJECT_TYPE_NAME(inSource));
		// TODO: return(GDK_EVENT_STOP);
	// TODO: }

	// TODO: if(!XFDASHBOARD_IS_APPLICATION_BUTTON(currentSelection))
	// TODO: {
		// TODO: XFDASHBOARD_DEBUG(self, ACTOR,
							// TODO: "Current selection at source widget %s has type %s but only selections of type %s can be added.",
							// TODO: G_OBJECT_TYPE_NAME(inSource),
							// TODO: G_OBJECT_TYPE_NAME(currentSelection),
							// TODO: g_type_name(XFDASHBOARD_TYPE_APPLICATION_BUTTON));
		// TODO: return(GDK_EVENT_STOP);
	// TODO: }

	// TODO: /* Check if application button provides all information needed to add
	 // TODO: * favourite and also check for duplicates.
	 // TODO: */
	// TODO: appInfo=xfdashboard_application_button_get_app_info(XFDASHBOARD_APPLICATION_BUTTON(currentSelection));
	// TODO: if(appInfo &&
		// TODO: !_xfdashboard_quicklaunch_has_favourite_appinfo(self, appInfo))
	// TODO: {
		// TODO: GtkWidget					*favouriteWidget;

		// TODO: /* If an widget for current selection to add to favourites already
		 // TODO: * exists, destroy and remove it regardless if it is a widget or a
		 // TODO: * favourite app or dynamic non-favourite app. It will be re-added.
		 // TODO: */
		// TODO: favouriteWidget=_xfdashboard_quicklaunch_get_widget_for_appinfo(self, appInfo);
		// TODO: if(favouriteWidget)
		// TODO: {
			// TODO: /* Remove existing widget from this quicklaunch */
			// TODO: gtk_widget_unparent(favouriteWidget);
		// TODO: }

		// TODO: /* Now (re-)add current selection to favourites but hidden as it will
		 // TODO: * become visible and properly set up when function
		 // TODO: * _xfdashboard_quicklaunch_update_property_from_icons is called.
		 // TODO: */
		// TODO: favouriteWidget=xfdashboard_application_button_new_from_app_info(appInfo);
		// TODO: gtk_widget_hide(favouriteWidget);
		// TODO: xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(favouriteWidget), "favourite-app");
		// TODO: xfdashboard_actor_insert_child_before(XFDASHBOARD_ACTOR(self), favouriteWidget, priv->separatorFavouritesToDynamic);

		// TODO: /* Update favourites from icon order */
		// TODO: _xfdashboard_quicklaunch_update_property_from_icons(self);

		// TODO: /* Notify about new favourite */
		// TODO: xfdashboard_notify(CLUTTER_ACTOR(self),
							// TODO: xfdashboard_application_button_get_icon_name(XFDASHBOARD_APPLICATION_BUTTON(favouriteWidget)),
							// TODO: _("Favourite '%s' added"),
							// TODO: xfdashboard_application_button_get_display_name(XFDASHBOARD_APPLICATION_BUTTON(favouriteWidget)));

		// TODO: g_signal_emit(self, XfdashboardQuicklaunchSignals[SIGNAL_FAVOURITE_ADDED], 0, appInfo);
	// TODO: }

	// TODO: return(GDK_EVENT_STOP);
// TODO: }

/* Action signal to remove current selected item as favourite was emitted */
// TODO: static gboolean _xfdashboard_quicklaunch_selection_remove_favourite(XfdashboardQuicklaunch *self,
																	// TODO: XfdashboardFocusable *inSource,
																	// TODO: const gchar *inAction,
																	// TODO: GdkEvent *inEvent)
// TODO: {
	// TODO: XfdashboardQuicklaunchPrivate	*priv;
	// TODO: GtkWidget						*currentSelection;
	// TODO: GtkWidget						*newSelection;
	// TODO: GAppInfo						*appInfo;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self), GDK_EVENT_PROPAGATE);
	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(inSource), GDK_EVENT_PROPAGATE);
	// TODO: g_return_val_if_fail(inEvent, GDK_EVENT_PROPAGATE);

	// TODO: priv=self->priv;

	// TODO: /* If this binding action was not emitted on this quicklaunch then propagate
	 // TODO: * event because there might be another quicklaunch which will handle it.
	 // TODO: */
	// TODO: if(XFDASHBOARD_QUICKLAUNCH(inSource)!=self) return(GDK_EVENT_PROPAGATE);

	// TODO: /* Check if current selection in this quicklaunch is a favourite */
	// TODO: currentSelection=xfdashboard_focusable_get_selection(inSource);
	// TODO: if(!currentSelection)
	// TODO: {
		// TODO: XFDASHBOARD_DEBUG(self, ACTOR,
							// TODO: "Source widget %s has no selection so no favourite can be removed.",
							// TODO: G_OBJECT_TYPE_NAME(inSource));
		// TODO: return(GDK_EVENT_STOP);
	// TODO: }

	// TODO: if(!XFDASHBOARD_IS_APPLICATION_BUTTON(currentSelection))
	// TODO: {
		// TODO: XFDASHBOARD_DEBUG(self, ACTOR,
							// TODO: "Current selection at source widget %s has type %s but only selections of type %s can be removed.",
							// TODO: G_OBJECT_TYPE_NAME(inSource),
							// TODO: G_OBJECT_TYPE_NAME(currentSelection),
							// TODO: g_type_name(XFDASHBOARD_TYPE_APPLICATION_BUTTON));
		// TODO: return(GDK_EVENT_STOP);
	// TODO: }

	// TODO: if(priv->dragPreviewIcon && currentSelection==priv->dragPreviewIcon)
	// TODO: {
		// TODO: XFDASHBOARD_DEBUG(self, ACTOR,
							// TODO: "Current selection at source widget %s is %s which is the drag preview icon which cannot be removed.",
							// TODO: G_OBJECT_TYPE_NAME(inSource),
							// TODO: G_OBJECT_TYPE_NAME(currentSelection));
		// TODO: return(GDK_EVENT_STOP);
	// TODO: }

	// TODO: /* Get application information */
	// TODO: appInfo=xfdashboard_application_button_get_app_info(XFDASHBOARD_APPLICATION_BUTTON(currentSelection));

	// TODO: /* Notify about removed favourite */
	// TODO: xfdashboard_notify(CLUTTER_ACTOR(self),
						// TODO: xfdashboard_application_button_get_icon_name(XFDASHBOARD_APPLICATION_BUTTON(currentSelection)),
						// TODO: _("Favourite '%s' removed"),
						// TODO: xfdashboard_application_button_get_display_name(XFDASHBOARD_APPLICATION_BUTTON(currentSelection)));

	// TODO: if(appInfo) g_signal_emit(self, XfdashboardQuicklaunchSignals[SIGNAL_FAVOURITE_REMOVED], 0, appInfo);

	// TODO: /* Select previous or next widget in quicklaunch if the favourite
	 // TODO: * going to be removed is the currently selected one.
	 // TODO: */
	// TODO: newSelection=xfdashboard_container_get_next_child(XFDASHBOARD_CONTAINER(self), currentSelection);
	// TODO: if(!newSelection) newSelection=xfdashboard_container_get_previous_child(XFDASHBOARD_CONTAINER(self), currentSelection);
	// TODO: if(!newSelection) newSelection=xfdashboard_container_get_last_child(XFDASHBOARD_CONTAINER(self));

	// TODO: if(newSelection)
	// TODO: {
		// TODO: xfdashboard_focusable_set_selection(XFDASHBOARD_FOCUSABLE(self), newSelection);
	// TODO: }

	// TODO: /* Remove widget from this quicklaunch */
	// TODO: gtk_widget_unparent(currentSelection);

	// TODO: /* Re-add removed favourite as dynamically added application button
	 // TODO: * for non-favourites apps when it is still running.
	 // TODO: */
	// TODO: if(appInfo &&
		// TODO: xfdashboard_application_tracker_is_running_by_app_info(priv->appTracker, appInfo))
	// TODO: {
		// TODO: GtkWidget					*widget;

		// TODO: widget=_xfdashboard_quicklaunch_create_dynamic_widget(self, appInfo);
		// TODO: gtk_widget_show(widget);
		// TODO: xfdashboard_container_add(XFDASHBOARD_CONTAINER(self), widget);
	// TODO: }

	// TODO: /* Update favourites from icon order */
	// TODO: _xfdashboard_quicklaunch_update_property_from_icons(self);

	// TODO: /* Action handled */
	// TODO: return(GDK_EVENT_STOP);
// TODO: }

/* Action signal to move current selected item to reorder items was emitted */
// TODO: static gboolean _xfdashboard_quicklaunch_favourite_reorder_selection(XfdashboardQuicklaunch *self,
																		// TODO: GtkPositionType inDirection)
// TODO: {
	// TODO: XfdashboardQuicklaunchPrivate	*priv;
	// TODO: GtkWidget						*currentSelection;
	// TODO: GtkWidget						*newSelection;
	// TODO: GtkOrientation					orientation;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self), GDK_EVENT_PROPAGATE);
	// TODO: g_return_val_if_fail(inDirection<=GTK_POS_BOTTOM, GDK_EVENT_PROPAGATE);

	// TODO: priv=self->priv;

	// TODO: /* Determine expected orientation of quicklaunch */
	// TODO: if(inDirection==GTK_POS_LEFT ||
		// TODO: inDirection==GTK_POS_RIGHT)
	// TODO: {
		// TODO: orientation=GTK_ORIENTATION_HORIZONTAL;
	// TODO: }
		// TODO: else orientation=GTK_ORIENTATION_VERTICAL;

	// TODO: /* Orientation of quicklaunch must match orientation of direction to which
	 // TODO: * we should reorder item.
	 // TODO: */
	// TODO: if(priv->orientation!=orientation)
	// TODO: {
		// TODO: XFDASHBOARD_DEBUG(self, ACTOR,
							// TODO: "Source widget %s does not have expected orientation.",
							// TODO: G_OBJECT_TYPE_NAME(self));
		// TODO: return(GDK_EVENT_STOP);
	// TODO: }

	// TODO: /* Check if current selection in this quicklaunch is a favourite */
	// TODO: currentSelection=xfdashboard_focusable_get_selection(XFDASHBOARD_FOCUSABLE(self));
	// TODO: if(!currentSelection)
	// TODO: {
		// TODO: XFDASHBOARD_DEBUG(self, ACTOR,
							// TODO: "Source widget %s has no selection so no favourite can be reordered.",
							// TODO: G_OBJECT_TYPE_NAME(self));
		// TODO: return(GDK_EVENT_STOP);
	// TODO: }

	// TODO: if(!XFDASHBOARD_IS_APPLICATION_BUTTON(currentSelection))
	// TODO: {
		// TODO: XFDASHBOARD_DEBUG(self, ACTOR,
							// TODO: "Current selection at source widget %s has type %s but only selections of type %s can be reordered.",
							// TODO: G_OBJECT_TYPE_NAME(self),
							// TODO: G_OBJECT_TYPE_NAME(currentSelection),
							// TODO: g_type_name(XFDASHBOARD_TYPE_APPLICATION_BUTTON));
		// TODO: return(GDK_EVENT_STOP);
	// TODO: }

	// TODO: if(!xfdashboard_stylable_has_class(XFDASHBOARD_STYLABLE(currentSelection), "favourite-app"))
	// TODO: {
		// TODO: XFDASHBOARD_DEBUG(self, ACTOR,
							// TODO: "Current selection at source widget %s is not a favourite and cannot be reordered.",
							// TODO: G_OBJECT_TYPE_NAME(self));
		// TODO: return(GDK_EVENT_STOP);
	// TODO: }

	// TODO: if(priv->dragPreviewIcon && currentSelection==priv->dragPreviewIcon)
	// TODO: {
		// TODO: XFDASHBOARD_DEBUG(self, ACTOR,
							// TODO: "Current selection at source widget %s is %s which is the drag preview icon which cannot be reordered.",
							// TODO: G_OBJECT_TYPE_NAME(self),
							// TODO: G_OBJECT_TYPE_NAME(currentSelection));
		// TODO: return(GDK_EVENT_STOP);
	// TODO: }

	// TODO: /* Find new position and check if current selection can be moved to this new
	 // TODO: * position. The current selection cannot be moved if it is already at the
	 // TODO: * beginning or the end and it cannot bypass a widget of type
	 // TODO: * XfdashboardButton which is used by any non favourite widget like "switch"
	 // TODO: * button, trash button etc. or GtkWidget used by separators. Favourites or
	 // TODO: * dynamic non-favourites use widgets of type XfdashboardApplicationButton.
	 // TODO: * So each non-favourite button cannot get into favourites area and vice
	 // TODO: * versa.
	 // TODO: */
	// TODO: if(inDirection==GTK_POS_LEFT ||
		// TODO: inDirection==GTK_POS_TOP)
	// TODO: {
		// TODO: newSelection=xfdashboard_container_get_previous_child(XFDASHBOARD_CONTAINER(self), currentSelection);
	// TODO: }
		// TODO: else newSelection=xfdashboard_container_get_next_child(XFDASHBOARD_CONTAINER(self), currentSelection);

	// TODO: if(!newSelection)
	// TODO: {
		// TODO: XFDASHBOARD_DEBUG(self, ACTOR,
							// TODO: "Current selection %s at source widget %s is already at end of list",
							// TODO: G_OBJECT_TYPE_NAME(currentSelection),
							// TODO: G_OBJECT_TYPE_NAME(self));
		// TODO: return(GDK_EVENT_STOP);
	// TODO: }

	// TODO: if(!XFDASHBOARD_IS_APPLICATION_BUTTON(newSelection))
	// TODO: {
		// TODO: XFDASHBOARD_DEBUG(self, ACTOR,
							// TODO: "Current selection %s at source widget %s cannot be moved because it is blocked by %s.",
							// TODO: G_OBJECT_TYPE_NAME(currentSelection),
							// TODO: G_OBJECT_TYPE_NAME(self),
							// TODO: G_OBJECT_TYPE_NAME(newSelection));
		// TODO: return(GDK_EVENT_STOP);
	// TODO: }

	// TODO: /* Move current selection to new position */
	// TODO: if(inDirection==GTK_POS_LEFT ||
		// TODO: inDirection==GTK_POS_TOP)
	// TODO: {
		// TODO: xfdashboard_container_set_child_below(XFDASHBOARD_CONTAINER(self),
												// TODO: currentSelection,
												// TODO: newSelection);
	// TODO: }
		// TODO: else
		// TODO: {
			// TODO: xfdashboard_container_set_child_above(XFDASHBOARD_CONTAINER(self),
													// TODO: currentSelection,
													// TODO: newSelection);
		// TODO: }

	// TODO: /* Update favourites from icon order */
	// TODO: _xfdashboard_quicklaunch_update_property_from_icons(self);

	// TODO: /* Action handled */
	// TODO: return(GDK_EVENT_STOP);
// TODO: }

// TODO: static gboolean _xfdashboard_quicklaunch_favourite_reorder_left(XfdashboardQuicklaunch *self,
																// TODO: XfdashboardFocusable *inSource,
																// TODO: const gchar *inAction,
																// TODO: GdkEvent *inEvent)
// TODO: {
	// TODO: return(_xfdashboard_quicklaunch_favourite_reorder_selection(self, GTK_POS_LEFT));
// TODO: }

// TODO: static gboolean _xfdashboard_quicklaunch_favourite_reorder_right(XfdashboardQuicklaunch *self,
																	// TODO: XfdashboardFocusable *inSource,
																	// TODO: const gchar *inAction,
																	// TODO: GdkEvent *inEvent)
// TODO: {
	// TODO: return(_xfdashboard_quicklaunch_favourite_reorder_selection(self, GTK_POS_RIGHT));
// TODO: }

// TODO: static gboolean _xfdashboard_quicklaunch_favourite_reorder_up(XfdashboardQuicklaunch *self,
																// TODO: XfdashboardFocusable *inSource,
																// TODO: const gchar *inAction,
																// TODO: GdkEvent *inEvent)
// TODO: {
	// TODO: return(_xfdashboard_quicklaunch_favourite_reorder_selection(self, GTK_POS_TOP));
// TODO: }

// TODO: static gboolean _xfdashboard_quicklaunch_favourite_reorder_down(XfdashboardQuicklaunch *self,
																// TODO: XfdashboardFocusable *inSource,
																// TODO: const gchar *inAction,
																// TODO: GdkEvent *inEvent)
// TODO: {
	// TODO: return(_xfdashboard_quicklaunch_favourite_reorder_selection(self, GTK_POS_BOTTOM));
// TODO: }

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


/* IMPLEMENTATION: XfdashboardActor */

/* Get preferred height of widget */
static void _xfdashboard_quicklaunch_get_preferred_height(XfdashboardActor *inActor,
															gint inForWidth,
															gint *outMinimumHeight,
															gint *outNaturalHeight)
{
	XfdashboardQuicklaunch			*self;
	XfdashboardQuicklaunchPrivate	*priv;
	gint							minHeight, naturalHeight;
	GtkWidget						*child;
	gint							childSize;
	gint							childMinHeight, childNaturalHeight;
	gint							numberChildren;
	gfloat							minScale, naturalScale;

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(inActor));

	self=XFDASHBOARD_QUICKLAUNCH(inActor);
	priv=self->priv;

	/* Set up default values */
	minHeight=naturalHeight=0;

	/* Determine height for horizontal orientation ... */
	if(priv->orientation==GTK_ORIENTATION_HORIZONTAL)
	{
		/* Iterate through visible children and determine heights */
		numberChildren=0;
		for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
		{
			/* Only check visible children */
			if(!gtk_widget_is_visible(child)) continue;

			/* Skip children being dragged */
			if(_xfdashboard_quicklaunch_child_is_dragged(self, child)) continue;

			/* Get sizes of child */
			childSize=inForWidth;
			if(childSize<0) gtk_widget_measure(child, GTK_ORIENTATION_HORIZONTAL, -1, &childSize, NULL, NULL, NULL);
			gtk_widget_measure(child, GTK_ORIENTATION_VERTICAL, childSize, &childMinHeight, &childNaturalHeight, NULL, NULL);

			/* Determine heights */
			minHeight=MAX(minHeight, childMinHeight);
			naturalHeight=MAX(naturalHeight, childNaturalHeight);

			/* Count visible children */
			numberChildren++;
		}

		/* Check if we need to scale width because of the need to fit
		 * all visible children into given limiting width
		 */
		if(inForWidth>=0)
		{
			_xfdashboard_quicklaunch_get_scale_for_width(self, inForWidth, &minScale, &naturalScale);
			minHeight*=minScale;
			naturalHeight*=naturalScale;
		}
	}
		/* ... otherwise determine height for vertical orientation */
		else
		{
			/* Iterate through visible children and determine height */
			numberChildren=0;
			for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
			{
				/* Only check visible children */
				if(!gtk_widget_is_visible(child)) continue;

				/* Skip children being dragged */
				if(_xfdashboard_quicklaunch_child_is_dragged(self, child)) continue;

				/* Get child's size */
				childSize=inForWidth;
				if(childSize<0) gtk_widget_measure(child, GTK_ORIENTATION_HORIZONTAL, -1, &childSize, NULL, NULL, NULL);
				gtk_widget_measure(child, GTK_ORIENTATION_VERTICAL, childSize, &childMinHeight, &childNaturalHeight, NULL, NULL);

				/* Determine heights */
				minHeight+=childMinHeight;
				naturalHeight+=childNaturalHeight;

				/* Count visible children */
				numberChildren++;
			}

			/* Add spacing between children */
			if(numberChildren>0)
			{
				minHeight+=(numberChildren-1)*priv->spacing;
				naturalHeight+=(numberChildren-1)*priv->spacing;
			}
		}

	/* Store sizes computed */
	if(outMinimumHeight) *outMinimumHeight=minHeight;
	if(outNaturalHeight) *outNaturalHeight=naturalHeight;
}

/* Get preferred width of widget */
static void _xfdashboard_quicklaunch_get_preferred_width(XfdashboardActor *inActor,
															gint inForHeight,
															gint *outMinimumWidth,
															gint *outNaturalWidth)
{
	XfdashboardQuicklaunch			*self;
	XfdashboardQuicklaunchPrivate	*priv;
	gint							minWidth, naturalWidth;
	GtkWidget						*child;
	gint							childSize;
	gint							childMinWidth, childNaturalWidth;
	gint							numberChildren;
	gfloat							minScale, naturalScale;

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(inActor));

	self=XFDASHBOARD_QUICKLAUNCH(inActor);
	priv=self->priv;

	/* Set up default values */
	minWidth=naturalWidth=0;

	/* Determine width for horizontal orientation ... */
	if(priv->orientation==GTK_ORIENTATION_HORIZONTAL)
	{
		/* Iterate through visible children and determine width */
		numberChildren=0;
		for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
		{
			/* Only check visible children */
			if(!gtk_widget_is_visible(child)) continue;

			/* Skip children being dragged */
			if(_xfdashboard_quicklaunch_child_is_dragged(self, child)) continue;

			/* Get child's size */
			childSize=inForHeight;
			if(childSize<0) gtk_widget_measure(child, GTK_ORIENTATION_VERTICAL, -1, &childSize, NULL, NULL, NULL);
			gtk_widget_measure(child, GTK_ORIENTATION_HORIZONTAL, childSize, &childMinWidth, &childNaturalWidth, NULL, NULL);

			/* Determine widths */
			minWidth+=childMinWidth;
			naturalWidth+=childNaturalWidth;

			/* Count visible children */
			numberChildren++;
		}

		/* Add spacing between children */
		if(numberChildren>0)
		{
			minWidth+=(numberChildren-1)*priv->spacing;
			naturalWidth+=(numberChildren-1)*priv->spacing;
		}
	}
		/* ... otherwise determine width for vertical orientation */
		else
		{
			/* Iterate through visible children and determine widths */
			numberChildren=0;
			for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
			{
				/* Only check visible children */
				if(!gtk_widget_is_visible(child)) continue;

				/* Skip children being dragged */
				if(_xfdashboard_quicklaunch_child_is_dragged(self, child)) continue;

				/* Get sizes of child */
				childSize=inForHeight;
				if(childSize<0) gtk_widget_measure(child, GTK_ORIENTATION_VERTICAL, -1, &childSize, NULL, NULL, NULL);
				gtk_widget_measure(child, GTK_ORIENTATION_HORIZONTAL, childSize, &childMinWidth, &childNaturalWidth, NULL, NULL);

				/* Determine widths */
				minWidth=MAX(minWidth, childMinWidth);
				naturalWidth=MAX(naturalWidth, childNaturalWidth);

				/* Count visible children */
				numberChildren++;
			}

			/* Check if we need to scale width because of the need to fit
			 * all visible children into given limiting height
			 */
			if(inForHeight>=0)
			{
				_xfdashboard_quicklaunch_get_scale_for_height(self, inForHeight, &minScale, &naturalScale);
				minWidth*=minScale;
				naturalWidth*=naturalScale;
			}
		}

	/* Store sizes computed */
	if(outMinimumWidth) *outMinimumWidth=minWidth;
	if(outNaturalWidth) *outNaturalWidth=naturalWidth;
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

/* Allocate position and size of widget and its children */
static void _xfdashboard_quicklaunch_size_allocate(GtkWidget *inWidget,
													gint inWidth,
													gint inHeight,
													gint inBaseline)
{
	XfdashboardQuicklaunch			*self;
	XfdashboardQuicklaunchPrivate	*priv;
	GtkRequisition					childSize;
	GtkWidget						*child;
	gint							iconSize;
	GtkAllocation					childAllocation={ 0, };

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(inWidget));

	self=XFDASHBOARD_QUICKLAUNCH(inWidget);
	priv=self->priv;

	/* Find scaling to get all children fit the allocation */
	if(priv->orientation==GTK_ORIENTATION_HORIZONTAL)
	{
		_xfdashboard_quicklaunch_get_scale_for_width(self, inWidth, &priv->scaleCurrent, NULL);
	}
		else
		{
			_xfdashboard_quicklaunch_get_scale_for_height(self, inHeight, &priv->scaleCurrent, NULL);
		}

	/* Calculate new position and size of visible children */
	for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Only handle visible children */
		if(!gtk_widget_is_visible(child)) continue;

		/* Skip children being dragged */
		if(_xfdashboard_quicklaunch_child_is_dragged(self, child)) continue;

		/* Calculate new position and size of child and apply scale factor */
		gtk_widget_get_preferred_size(child, NULL, &childSize);

		childAllocation.width=childSize.width*priv->scaleCurrent;
		childAllocation.height=childSize.height*priv->scaleCurrent;

		/* Set icon size depending on allocation */
		iconSize=floor((gfloat)priv->unscaledIconSize*priv->scaleCurrent);
		xfdashboard_label_set_icon_size(XFDASHBOARD_LABEL(child), iconSize);

		/* Allocate child */
		gtk_widget_size_allocate(child, &childAllocation, inBaseline);

		/* Set up for next child */
		if(priv->orientation==GTK_ORIENTATION_HORIZONTAL) childAllocation.x+=childAllocation.width+priv->spacing;
			else childAllocation.y+=childAllocation.height+priv->spacing;
	}
}


/* IMPLEMENTATION: Interface XfdashboardFocusable */

// TODO: /* Determine if this widget supports selection */
// TODO: static gboolean _xfdashboard_quicklaunch_focusable_supports_selection(XfdashboardFocusable *inFocusable)
// TODO: {
	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), FALSE);
	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(inFocusable), FALSE);

	// TODO: /* This widget supports selection */
	// TODO: return(TRUE);
// TODO: }

// TODO: /* Get current selection */
// TODO: static GtkWidget* _xfdashboard_quicklaunch_focusable_get_selection(XfdashboardFocusable *inFocusable)
// TODO: {
	// TODO: XfdashboardQuicklaunch				*self;
	// TODO: XfdashboardQuicklaunchPrivate		*priv;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), NULL);
	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(inFocusable), NULL);

	// TODO: self=XFDASHBOARD_QUICKLAUNCH(inFocusable);
	// TODO: priv=self->priv;

	// TODO: /* Return current selection */
	// TODO: return(priv->selectedItem);
// TODO: }

// TODO: /* Set new selection */
// TODO: static gboolean _xfdashboard_quicklaunch_focusable_set_selection(XfdashboardFocusable *inFocusable,
																	// TODO: GtkWidget *inSelection)
// TODO: {
	// TODO: XfdashboardQuicklaunch				*self;
	// TODO: XfdashboardQuicklaunchPrivate		*priv;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), FALSE);
	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(inFocusable), FALSE);
	// TODO: g_return_val_if_fail(!inSelection || GTK_IS_WIDGET(inSelection), FALSE);

	// TODO: self=XFDASHBOARD_QUICKLAUNCH(inFocusable);
	// TODO: priv=self->priv;

	// TODO: /* Check that selection is a child of this widget */
	// TODO: if(inSelection &&
		// TODO: !xfdashboard_container_contains(XFDASHBOARD_CONTAINER(self), inSelection))
	// TODO: {
		// TODO: GtkWidget						*parent;

		// TODO: parent=gtk_widget_get_parent(inSelection);
		// TODO: g_warning("%s is a child of %s and cannot be selected at %s",
					// TODO: G_OBJECT_TYPE_NAME(inSelection),
					// TODO: parent ? G_OBJECT_TYPE_NAME(parent) : "<nil>",
					// TODO: G_OBJECT_TYPE_NAME(self));
	// TODO: }

	// TODO: /* Set new selection */
	// TODO: priv->selectedItem=inSelection;

	// TODO: /* New selection was set successfully */
	// TODO: return(TRUE);
// TODO: }

// TODO: /* Find requested selection target depending of current selection */
// TODO: static GtkWidget* _xfdashboard_quicklaunch_focusable_find_selection(XfdashboardFocusable *inFocusable,
																	// TODO: GtkWidget *inSelection,
																	// TODO: XfdashboardSelectionTarget inDirection)
// TODO: {
	// TODO: XfdashboardQuicklaunch				*self;
	// TODO: XfdashboardQuicklaunchPrivate		*priv;
	// TODO: GtkWidget							*selection;
	// TODO: GtkWidget							*newSelection;
	// TODO: gchar								*valueName;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), FALSE);
	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(inFocusable), FALSE);
	// TODO: g_return_val_if_fail(!inSelection || GTK_IS_WIDGET(inSelection), NULL);
	// TODO: g_return_val_if_fail(inDirection>=0 && inDirection<=XFDASHBOARD_SELECTION_TARGET_NEXT, NULL);

	// TODO: self=XFDASHBOARD_QUICKLAUNCH(inFocusable);
	// TODO: priv=self->priv;
	// TODO: selection=inSelection;
	// TODO: newSelection=NULL;

	// TODO: /* If there is nothing selected, select first widget and return */
	// TODO: if(!inSelection)
	// TODO: {
		// TODO: selection=xfdashboard_container_get_first_child(XFDASHBOARD_CONTAINER(self));

		// TODO: valueName=xfdashboard_get_enum_value_name(XFDASHBOARD_TYPE_SELECTION_TARGET, inDirection);
		// TODO: XFDASHBOARD_DEBUG(self, ACTOR,
							// TODO: "No selection at %s, so select first child %s for direction %s",
							// TODO: G_OBJECT_TYPE_NAME(self),
							// TODO: selection ? G_OBJECT_TYPE_NAME(selection) : "<nil>",
							// TODO: valueName);
		// TODO: g_free(valueName);

		// TODO: return(selection);
	// TODO: }

	// TODO: /* Check that selection is a child of this widget otherwise return NULL */
	// TODO: if(!xfdashboard_container_contains(XFDASHBOARD_CONTAINER(self), inSelection))
	// TODO: {
		// TODO: GtkWidget						*parent;

		// TODO: parent=gtk_widget_get_parent(inSelection);
		// TODO: g_warning("Cannot lookup selection target at %s because %s is a child of %s",
					// TODO: G_OBJECT_TYPE_NAME(self),
					// TODO: G_OBJECT_TYPE_NAME(inSelection),
					// TODO: parent ? G_OBJECT_TYPE_NAME(parent) : "<nil>");

		// TODO: return(NULL);
	// TODO: }

	// TODO: /* Find target selection */
	// TODO: switch(inDirection)
	// TODO: {
		// TODO: case XFDASHBOARD_SELECTION_TARGET_LEFT:
			// TODO: if(priv->orientation==GTK_ORIENTATION_HORIZONTAL)
			// TODO: {
				// TODO: newSelection=_xfdashboard_quicklaunch_get_previous_selectable(self, inSelection);
			// TODO: }
			// TODO: break;

		// TODO: case XFDASHBOARD_SELECTION_TARGET_RIGHT:
			// TODO: if(priv->orientation==GTK_ORIENTATION_HORIZONTAL)
			// TODO: {
				// TODO: newSelection=_xfdashboard_quicklaunch_get_next_selectable(self, inSelection);
			// TODO: }
			// TODO: break;

		// TODO: case XFDASHBOARD_SELECTION_TARGET_UP:
			// TODO: if(priv->orientation==GTK_ORIENTATION_VERTICAL)
			// TODO: {
				// TODO: newSelection=_xfdashboard_quicklaunch_get_previous_selectable(self, inSelection);
			// TODO: }
			// TODO: break;

		// TODO: case XFDASHBOARD_SELECTION_TARGET_DOWN:
			// TODO: if(priv->orientation==GTK_ORIENTATION_VERTICAL)
			// TODO: {
				// TODO: newSelection=_xfdashboard_quicklaunch_get_next_selectable(self, inSelection);
			// TODO: }
			// TODO: break;

		// TODO: case XFDASHBOARD_SELECTION_TARGET_FIRST:
		// TODO: case XFDASHBOARD_SELECTION_TARGET_PAGE_UP:
		// TODO: case XFDASHBOARD_SELECTION_TARGET_PAGE_LEFT:
			// TODO: if(inDirection==XFDASHBOARD_SELECTION_TARGET_FIRST ||
				// TODO: (inDirection==XFDASHBOARD_SELECTION_TARGET_PAGE_UP && priv->orientation==GTK_ORIENTATION_VERTICAL) ||
				// TODO: (inDirection==XFDASHBOARD_SELECTION_TARGET_PAGE_LEFT && priv->orientation==GTK_ORIENTATION_HORIZONTAL))
			// TODO: {
				// TODO: newSelection=_xfdashboard_quicklaunch_get_next_selectable(self, NULL);
			// TODO: }
			// TODO: break;

		// TODO: case XFDASHBOARD_SELECTION_TARGET_LAST:
		// TODO: case XFDASHBOARD_SELECTION_TARGET_PAGE_DOWN:
		// TODO: case XFDASHBOARD_SELECTION_TARGET_PAGE_RIGHT:
			// TODO: if(inDirection==XFDASHBOARD_SELECTION_TARGET_LAST ||
				// TODO: (inDirection==XFDASHBOARD_SELECTION_TARGET_PAGE_DOWN && priv->orientation==GTK_ORIENTATION_VERTICAL) ||
				// TODO: (inDirection==XFDASHBOARD_SELECTION_TARGET_PAGE_RIGHT && priv->orientation==GTK_ORIENTATION_HORIZONTAL))
			// TODO: {
				// TODO: newSelection=_xfdashboard_quicklaunch_get_previous_selectable(self, NULL);
			// TODO: }
			// TODO: break;

		// TODO: case XFDASHBOARD_SELECTION_TARGET_NEXT:
			// TODO: newSelection=_xfdashboard_quicklaunch_get_next_selectable(self, inSelection);
			// TODO: if(!newSelection) newSelection=_xfdashboard_quicklaunch_get_previous_selectable(self, NULL);
			// TODO: break;

		// TODO: default:
			// TODO: {
				// TODO: valueName=xfdashboard_get_enum_value_name(XFDASHBOARD_TYPE_SELECTION_TARGET, inDirection);
				// TODO: g_critical("Focusable object %s does not handle selection direction of type %s.",
							// TODO: G_OBJECT_TYPE_NAME(self),
							// TODO: valueName);
				// TODO: g_free(valueName);
			// TODO: }
			// TODO: break;
	// TODO: }

	// TODO: /* If new selection could be found override current selection with it */
	// TODO: if(newSelection) selection=newSelection;

	// TODO: /* Return new selection found */
	// TODO: XFDASHBOARD_DEBUG(self, ACTOR,
						// TODO: "Selecting %s at %s for current selection %s in direction %u",
						// TODO: selection ? G_OBJECT_TYPE_NAME(selection) : "<nil>",
						// TODO: G_OBJECT_TYPE_NAME(self),
						// TODO: inSelection ? G_OBJECT_TYPE_NAME(inSelection) : "<nil>",
						// TODO: inDirection);

	// TODO: return(selection);
// TODO: }

// TODO: /* Activate selection */
// TODO: static gboolean _xfdashboard_quicklaunch_focusable_activate_selection(XfdashboardFocusable *inFocusable,
																		// TODO: GtkWidget *inSelection)
// TODO: {
	// TODO: XfdashboardQuicklaunch			*self;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), FALSE);
	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(inFocusable), FALSE);
	// TODO: g_return_val_if_fail(GTK_IS_WIDGET(inSelection), FALSE);

	// TODO: self=XFDASHBOARD_QUICKLAUNCH(inFocusable);

	// TODO: /* Check that selection is a child of this widget */
	// TODO: if(!xfdashboard_container_contains(XFDASHBOARD_CONTAINER(self), inSelection))
	// TODO: {
		// TODO: GtkWidget					*parent;

		// TODO: parent=gtk_widget_get_parent(inSelection);
		// TODO: g_warning("%s is a child of %s and cannot be activated at %s",
					// TODO: G_OBJECT_TYPE_NAME(inSelection),
					// TODO: parent ? G_OBJECT_TYPE_NAME(parent) : "<nil>",
					// TODO: G_OBJECT_TYPE_NAME(self));

		// TODO: return(FALSE);
	// TODO: }

	// TODO: /* Activate selection */
	// TODO: g_signal_emit_by_name(inSelection, "clicked");

	// TODO: return(TRUE);
// TODO: }

// TODO: /* Interface initialization
 // TODO: * Set up default functions
 // TODO: */
// TODO: void _xfdashboard_quicklaunch_focusable_iface_init(XfdashboardFocusableInterface *iface)
// TODO: {
	// TODO: iface->supports_selection=_xfdashboard_quicklaunch_focusable_supports_selection;
	// TODO: iface->get_selection=_xfdashboard_quicklaunch_focusable_get_selection;
	// TODO: iface->set_selection=_xfdashboard_quicklaunch_focusable_set_selection;
	// TODO: iface->find_selection=_xfdashboard_quicklaunch_focusable_find_selection;
	// TODO: iface->activate_selection=_xfdashboard_quicklaunch_focusable_activate_selection;
// TODO: }


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_quicklaunch_dispose(GObject *inObject)
{
	XfdashboardQuicklaunchPrivate	*priv=XFDASHBOARD_QUICKLAUNCH(inObject)->priv;

	/* Release our allocated variables */
	if(priv->settingsFavouritesBinding)
	{
		g_object_unref(priv->settingsFavouritesBinding);
		priv->settingsFavouritesBinding=NULL;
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
	// TODO: klass->selection_add_favourite=_xfdashboard_quicklaunch_selection_add_favourite;
	// TODO: klass->selection_remove_favourite=_xfdashboard_quicklaunch_selection_remove_favourite;
	// TODO: klass->favourite_reorder_left=_xfdashboard_quicklaunch_favourite_reorder_left;
	// TODO: klass->favourite_reorder_right=_xfdashboard_quicklaunch_favourite_reorder_right;
	// TODO: klass->favourite_reorder_up=_xfdashboard_quicklaunch_favourite_reorder_up;
	// TODO: klass->favourite_reorder_down=_xfdashboard_quicklaunch_favourite_reorder_down;

	actorClass->get_preferred_width=_xfdashboard_quicklaunch_get_preferred_width;
	actorClass->get_preferred_height=_xfdashboard_quicklaunch_get_preferred_height;

	widgetClass->get_request_mode=_xfdashboard_quicklaunch_get_request_mode;
	widgetClass->size_allocate=_xfdashboard_quicklaunch_size_allocate;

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

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardQuicklaunchProperties);

	/* Define stylable properties */
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardQuicklaunchProperties[PROP_UNSCALED_ICON_SIZE]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardQuicklaunchProperties[PROP_SPACING]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardQuicklaunchProperties[PROP_ORIENTATION]);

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

	// TODO: XfdashboardQuicklaunchSignals[ACTION_SELECTION_ADD_FAVOURITE]=
		// TODO: g_signal_new("selection-add-favourite",
						// TODO: G_TYPE_FROM_CLASS(klass),
						// TODO: G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
						// TODO: G_STRUCT_OFFSET(XfdashboardQuicklaunchClass, selection_add_favourite),
						// TODO: g_signal_accumulator_true_handled,
						// TODO: NULL,
						// TODO: _xfdashboard_marshal_BOOLEAN__OBJECT_STRING_BOXED,
						// TODO: G_TYPE_BOOLEAN,
						// TODO: 3,
						// TODO: XFDASHBOARD_TYPE_FOCUSABLE,
						// TODO: G_TYPE_STRING,
						// TODO: GDK_TYPE_EVENT);

	// TODO: XfdashboardQuicklaunchSignals[ACTION_SELECTION_REMOVE_FAVOURITE]=
		// TODO: g_signal_new("selection-remove-favourite",
						// TODO: G_TYPE_FROM_CLASS(klass),
						// TODO: G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
						// TODO: G_STRUCT_OFFSET(XfdashboardQuicklaunchClass, selection_remove_favourite),
						// TODO: g_signal_accumulator_true_handled,
						// TODO: NULL,
						// TODO: _xfdashboard_marshal_BOOLEAN__OBJECT_STRING_BOXED,
						// TODO: G_TYPE_BOOLEAN,
						// TODO: 3,
						// TODO: XFDASHBOARD_TYPE_FOCUSABLE,
						// TODO: G_TYPE_STRING,
						// TODO: GDK_TYPE_EVENT);

	// TODO: XfdashboardQuicklaunchSignals[ACTION_FAVOURITE_REORDER_LEFT]=
		// TODO: g_signal_new("favourite-reorder-left",
						// TODO: G_TYPE_FROM_CLASS(klass),
						// TODO: G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
						// TODO: G_STRUCT_OFFSET(XfdashboardQuicklaunchClass, favourite_reorder_left),
						// TODO: g_signal_accumulator_true_handled,
						// TODO: NULL,
						// TODO: _xfdashboard_marshal_BOOLEAN__OBJECT_STRING_BOXED,
						// TODO: G_TYPE_BOOLEAN,
						// TODO: 3,
						// TODO: XFDASHBOARD_TYPE_FOCUSABLE,
						// TODO: G_TYPE_STRING,
						// TODO: GDK_TYPE_EVENT);

	// TODO: XfdashboardQuicklaunchSignals[ACTION_FAVOURITE_REORDER_RIGHT]=
		// TODO: g_signal_new("favourite-reorder-right",
						// TODO: G_TYPE_FROM_CLASS(klass),
						// TODO: G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
						// TODO: G_STRUCT_OFFSET(XfdashboardQuicklaunchClass, favourite_reorder_right),
						// TODO: g_signal_accumulator_true_handled,
						// TODO: NULL,
						// TODO: _xfdashboard_marshal_BOOLEAN__OBJECT_STRING_BOXED,
						// TODO: G_TYPE_BOOLEAN,
						// TODO: 3,
						// TODO: XFDASHBOARD_TYPE_FOCUSABLE,
						// TODO: G_TYPE_STRING,
						// TODO: GDK_TYPE_EVENT);

	// TODO: XfdashboardQuicklaunchSignals[ACTION_FAVOURITE_REORDER_UP]=
		// TODO: g_signal_new("favourite-reorder-up",
						// TODO: G_TYPE_FROM_CLASS(klass),
						// TODO: G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
						// TODO: G_STRUCT_OFFSET(XfdashboardQuicklaunchClass, favourite_reorder_up),
						// TODO: g_signal_accumulator_true_handled,
						// TODO: NULL,
						// TODO: _xfdashboard_marshal_BOOLEAN__OBJECT_STRING_BOXED,
						// TODO: G_TYPE_BOOLEAN,
						// TODO: 3,
						// TODO: XFDASHBOARD_TYPE_FOCUSABLE,
						// TODO: G_TYPE_STRING,
						// TODO: GDK_TYPE_EVENT);

	// TODO: XfdashboardQuicklaunchSignals[ACTION_FAVOURITE_REORDER_DOWN]=
		// TODO: g_signal_new("favourite-reorder-down",
						// TODO: G_TYPE_FROM_CLASS(klass),
						// TODO: G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
						// TODO: G_STRUCT_OFFSET(XfdashboardQuicklaunchClass, favourite_reorder_down),
						// TODO: g_signal_accumulator_true_handled,
						// TODO: NULL,
						// TODO: _xfdashboard_marshal_BOOLEAN__OBJECT_STRING_BOXED,
						// TODO: G_TYPE_BOOLEAN,
						// TODO: 3,
						// TODO: XFDASHBOARD_TYPE_FOCUSABLE,
						// TODO: G_TYPE_STRING,
						// TODO: GDK_TYPE_EVENT);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_quicklaunch_init(XfdashboardQuicklaunch *self)
{
	XfdashboardQuicklaunchPrivate	*priv;
	XfdashboardAction				*dropAction;
	XfdashboardImageInfo			*imageInfo;

	priv=self->priv=xfdashboard_quicklaunch_get_instance_private(self);

	/* Set up default values */
	priv->favourites=NULL;
	priv->spacing=0;
	priv->orientation=GTK_ORIENTATION_VERTICAL;
	priv->unscaledIconSize=64;
	priv->scaleCurrent=DEFAULT_SCALE_MAX;
	priv->scaleMin=DEFAULT_SCALE_MIN;
	priv->scaleMax=DEFAULT_SCALE_MAX;
	priv->scaleStep=DEFAULT_SCALE_STEP;
	priv->dragMode=DRAG_MODE_NONE;
	priv->dragPreviewIcon=NULL;
	priv->selectedItem=NULL;
	priv->appDB=xfdashboard_core_get_application_database(NULL);
	priv->settings=g_object_ref(xfdashboard_core_get_settings(NULL));

	/* Set up this widget */
	gtk_widget_set_sensitive(GTK_WIDGET(self), TRUE);
	gtk_widget_set_hexpand(GTK_WIDGET(self), priv->orientation==GTK_ORIENTATION_HORIZONTAL ? TRUE : FALSE);
	gtk_widget_set_vexpand(GTK_WIDGET(self), priv->orientation==GTK_ORIENTATION_VERTICAL ? TRUE : FALSE);

	// TODO: dropAction=xfdashboard_drop_action_new();
	// TODO: g_signal_connect_swapped(dropAction, "begin", G_CALLBACK(_xfdashboard_quicklaunch_on_drop_begin), self);
	// TODO: g_signal_connect_swapped(dropAction, "drop", G_CALLBACK(_xfdashboard_quicklaunch_on_drop_drop), self);
	// TODO: g_signal_connect_swapped(dropAction, "end", G_CALLBACK(_xfdashboard_quicklaunch_on_drop_end), self);
	// TODO: g_signal_connect_swapped(dropAction, "drag-enter", G_CALLBACK(_xfdashboard_quicklaunch_on_drop_enter), self);
	// TODO: g_signal_connect_swapped(dropAction, "drag-motion", G_CALLBACK(_xfdashboard_quicklaunch_on_drop_motion), self);
	// TODO: g_signal_connect_swapped(dropAction, "drag-leave", G_CALLBACK(_xfdashboard_quicklaunch_on_drop_leave), self);
	// TODO: xfdashboard_actor_add_action(GTK_WIDGET(self), dropAction);

	/* Add "applications" button */
	// TODO: priv->appsButton=xfdashboard_toggle_button_new_full_with_icon_name(_("Applications"), "go-home-symbolic");
	imageInfo=xfdashboard_image_info_new_from_icon_name("go-home-symbolic", priv->unscaledIconSize);

	priv->appsButton=xfdashboard_toggle_button_new_full(_("Applications"), imageInfo);
	gtk_widget_set_name(priv->appsButton, "applications-button");
	// TODO: xfdashboard_label_set_icon_size(XFDASHBOARD_LABEL(priv->appsButton), priv->unscaledIconSize);
	xfdashboard_label_set_sync_icon_size(XFDASHBOARD_LABEL(priv->appsButton), FALSE);
	xfdashboard_label_set_style(XFDASHBOARD_LABEL(priv->appsButton), XFDASHBOARD_LABEL_STYLE_ICON);
	xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), priv->appsButton);

	xfdashboard_image_info_unref(imageInfo);

	/* Next add trash button to box but initially hidden and register as drop target */
	// TODO: priv->trashButton=xfdashboard_toggle_button_new_full_with_icon_name(_("Remove"), "user-trash-symbolic");
	// TODO: gtk_widget_set_name(priv->trashButton, "trash-button");
	// TODO: xfdashboard_label_set_icon_size(XFDASHBOARD_LABEL(priv->trashButton), priv->unscaledIconSize);
	// TODO: xfdashboard_label_set_sync_icon_size(XFDASHBOARD_LABEL(priv->trashButton), FALSE);
	// TODO: xfdashboard_label_set_style(XFDASHBOARD_LABEL(priv->trashButton), XFDASHBOARD_LABEL_STYLE_ICON);
	// TODO: xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), priv->trashButton);
	// TODO: gtk_widget_hide(priv->trashButton);

	// TODO: dropAction=xfdashboard_drop_action_new();
	// TODO: g_signal_connect_swapped(dropAction, "begin", G_CALLBACK(_xfdashboard_quicklaunch_on_trash_drop_begin), self);
	// TODO: g_signal_connect_swapped(dropAction, "drop", G_CALLBACK(_xfdashboard_quicklaunch_on_trash_drop_drop), self);
	// TODO: g_signal_connect_swapped(dropAction, "end", G_CALLBACK(_xfdashboard_quicklaunch_on_trash_drop_end), self);
	// TODO: g_signal_connect_swapped(dropAction, "drag-enter", G_CALLBACK(_xfdashboard_quicklaunch_on_trash_drop_enter), self);
	// TODO: g_signal_connect_swapped(dropAction, "drag-leave", G_CALLBACK(_xfdashboard_quicklaunch_on_trash_drop_leave), self);
	// TODO: xfdashboard_actor_add_action(priv->trashButton, dropAction);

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
								G_BINDING_SYNC_CREATE);

	/* Connect to application tracker to recognize other running application
	 * which are not known favourites.
	 */
	priv->appTracker=xfdashboard_core_get_application_tracker(NULL);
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

	g_return_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self));
	g_return_if_fail(inIconSize>=0);

	priv=self->priv;

	/* Set value if changed */
	if(priv->unscaledIconSize!=inIconSize)
	{
		/* Set value */
		priv->unscaledIconSize=inIconSize;
		gtk_widget_queue_resize(GTK_WIDGET(self));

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
		gtk_widget_queue_resize(GTK_WIDGET(self));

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
		gtk_widget_queue_resize(GTK_WIDGET(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardQuicklaunchProperties[PROP_ORIENTATION]);
	}
}

/* Get apps button */
// TODO: XfdashboardToggleButton* xfdashboard_quicklaunch_get_apps_button(XfdashboardQuicklaunch *self)
// TODO: {
	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_QUICKLAUNCH(self), NULL);

	// TODO: return(XFDASHBOARD_TOGGLE_BUTTON(self->priv->appsButton));
// TODO: }
