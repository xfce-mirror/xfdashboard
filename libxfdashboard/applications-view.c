/*
 * applications-view: A view showing all installed applications as menu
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

/**
 * SECTION:applications-view
 * @short_description: A view showing all installed applications as menu
 * @include: libxfdashboard/libxfdashboard.h
 *
 * A view showing all installed applications grouped in categories. It can
 * optionally add a sub-menu showing all installed applications at once and
 * ungrouped.
 *
 * The view uses #XfdashboardApplicationButton for each menu item and can
 * therefore show either only the name of the application or its name and its
 * description depending on the active view mode. The appearance of name and
 * description can be formatted with
 * xfdashboard_applications_view_set_format_title_only() and
 * xfdashboard_applications_view_set_format_title_description().
 *
 * This view supports view modes. Custom view modes should return actors
 * subcalling #XfdashboardButton when their creation function is called for
 * proper signal connection.
 *
 * <note><para>
 * This view is an internal view and registered by #XfdashboardCore. You should
 * not register an additional instance of this view at #XfdashboardViewManager.
 * </para></note>
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/applications-view.h>

#include <glib/gi18n-lib.h>
#include <gtk/gtk.h>

#include <libxfdashboard/application-button.h>
#include <libxfdashboard/applications-menu-model.h>
#include <libxfdashboard/box-layout.h>
#include <libxfdashboard/click-action.h>
#include <libxfdashboard/core.h>
#include <libxfdashboard/desktop-app-info.h>
#include <libxfdashboard/drag-action.h>
#include <libxfdashboard/dynamic-grid-layout.h>
#include <libxfdashboard/enums.h>
#include <libxfdashboard/model.h>
#include <libxfdashboard/popup-action.h>
#include <libxfdashboard/popup-menu-item-label.h>
#include <libxfdashboard/popup-menu-item-separator.h>
#include <libxfdashboard/selection-controller.h>
#include <libxfdashboard/utils.h>
#include <libxfdashboard/view-modable.h>
#include <libxfdashboard/debug.h>


/* Forward declarations */
static void _xfdashboard_applications_view_on_item_clicked(XfdashboardApplicationsView *self, gpointer inUserData);


/* Define this class in GObject system */
static void _xfdashboard_applications_view_focusable_iface_init(XfdashboardFocusableInterface *iface);
static void _xfdashboard_applications_view_view_modable_iface_init(XfdashboardViewModableInterface *iface);

struct _XfdashboardApplicationsViewPrivate
{
	/* Properties related */
	gint								spacing;
	XfdashboardImageInfo				*parentMenuIcon;
	gchar								*formatTitleOnly;
	gchar								*formatTitleDescription;

	/* Instance related */
	XfdashboardLayoutManager			*layout;
	XfdashboardApplicationsMenuModel	*appsModel;
	GarconMenuElement					*currentRootMenuElement;
	gboolean							inAllAppsMenu;

	XfdashboardSelectionController		*selectionController;

	gboolean							showAllAppsMenu;
	GBinding							*settingsShowAllAppsMenuBinding;
};

G_DEFINE_TYPE_WITH_CODE(XfdashboardApplicationsView,
						xfdashboard_applications_view,
						XFDASHBOARD_TYPE_VIEW,
						G_ADD_PRIVATE(XfdashboardApplicationsView)
						G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_FOCUSABLE, _xfdashboard_applications_view_focusable_iface_init)
						G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_VIEW_MODABLE, _xfdashboard_applications_view_view_modable_iface_init))

/* Properties */
enum
{
	PROP_0,

	PROP_SPACING,

	PROP_PARENT_MENU_ICON,
	PROP_FORMAT_TITLE_ONLY,
	PROP_FORMAT_TITLE_DESCRIPTION,

	PROP_SHOW_ALL_APPS,

	/* Overriden properties of interface: XfdashboardViewModable */
	PROP_ACTIVE_VIEW_MODE,

	PROP_LAST
};

static GParamSpec* XfdashboardApplicationsViewProperties[PROP_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

#define ALL_APPLICATIONS_MENU_ICON		"applications-other"
#define DND_FALLBACK_SIZE				32

/* Drag of an menu item begins */
static void _xfdashboard_applications_view_on_drag_begin(XfdashboardDragAction *inAction,
															GtkWidget *inWidget,
															gint inStageX,
															gint inStageY,
															gpointer inUserData)
{
	XfdashboardImageInfo			*imageInfo;
	gint							iconSize;

	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inAction));
	g_return_if_fail(XFDASHBOARD_IS_APPLICATION_BUTTON(inWidget));
	g_return_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(inUserData));

	/* Prevent signal "clicked" from being emitted on dragged icon */
	g_signal_handlers_block_by_func(inWidget, _xfdashboard_applications_view_on_item_clicked, inUserData);

	/* Set up drag handle from application button being dragged */
	imageInfo=xfdashboard_label_get_icon(XFDASHBOARD_LABEL(inWidget));

	iconSize=xfdashboard_label_get_icon_size(XFDASHBOARD_LABEL(inWidget));
	if(iconSize<=0) iconSize=DND_FALLBACK_SIZE;

	xfdashboard_drag_action_set_drag_icon(inAction, imageInfo);
	xfdashboard_drag_action_set_drag_icon_size(inAction, iconSize);
}

/* Drag of an menu item ends */
static void _xfdashboard_applications_view_on_drag_end(XfdashboardDragAction *inAction,
														GtkWidget *inWidget,
														gint inEndX,
														gint inEndY,
														gpointer inUserData)
{
	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inAction));
	g_return_if_fail(XFDASHBOARD_IS_APPLICATION_BUTTON(inWidget));
	g_return_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(inUserData));

	/* Allow signal "clicked" from being emitted again */
	g_signal_handlers_unblock_by_func(inWidget, _xfdashboard_applications_view_on_item_clicked, inUserData);
}

/* Filter of applications data model has changed */
static void _xfdashboard_applications_view_on_menu_clicked(XfdashboardButton *inButton, gpointer inUserData)
{
	XfdashboardApplicationsView			*self;
	XfdashboardApplicationsViewPrivate	*priv;
	GtkWidget							*parent;
	GarconMenu							*menu;

	g_return_if_fail(XFDASHBOARD_IS_BUTTON(inButton));
	g_return_if_fail(GARCON_IS_MENU(inUserData));

	menu=GARCON_MENU(inUserData);

	/* Find this view's object */
	parent=gtk_widget_get_parent(GTK_WIDGET(inButton));
	while(parent && !XFDASHBOARD_IS_APPLICATIONS_VIEW(parent))
	{
		parent=gtk_widget_get_parent(parent);
	}

	if(!parent)
	{
		g_warning("Could not find view of type %s for menu '%s'",
					g_type_name(XFDASHBOARD_TYPE_APPLICATIONS_VIEW),
					garcon_menu_element_get_name(GARCON_MENU_ELEMENT(menu)));
		return;
	}

	/* Get this view's object */
	self=XFDASHBOARD_APPLICATIONS_VIEW(parent);
	priv=self->priv;

	/* Change menu */
	priv->currentRootMenuElement=GARCON_MENU_ELEMENT(menu);
	xfdashboard_applications_menu_model_filter_by_section(priv->appsModel, menu);
	xfdashboard_view_scroll_to(XFDASHBOARD_VIEW(self), 0, 0);
}

/* Parent menu item to go up in menus was clicked */
static void _xfdashboard_applications_view_on_parent_menu_clicked(XfdashboardApplicationsView *self, gpointer inUserData)
{
	XfdashboardApplicationsViewPrivate	*priv;
	GarconMenuElement					*element;

	g_return_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(self));

	priv=self->priv;

	/* Get associated menu element of button */
	if(priv->currentRootMenuElement &&
		GARCON_IS_MENU(priv->currentRootMenuElement))
	{
		element=GARCON_MENU_ELEMENT(garcon_menu_get_parent(GARCON_MENU(priv->currentRootMenuElement)));

		priv->currentRootMenuElement=element;
		xfdashboard_applications_menu_model_filter_by_section(priv->appsModel, GARCON_MENU(element));
		xfdashboard_view_scroll_to(XFDASHBOARD_VIEW(self), 0, 0);
	}
}

/* An application menu item was clicked */
static void _xfdashboard_applications_view_on_item_clicked(XfdashboardApplicationsView *self, gpointer inUserData)
{
	XfdashboardApplicationButton		*button;

	g_return_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(self));
	g_return_if_fail(XFDASHBOARD_IS_APPLICATION_BUTTON(inUserData));

	button=XFDASHBOARD_APPLICATION_BUTTON(inUserData);

	/* A menu item was clicked so execute command and quit application */
	if(xfdashboard_application_button_execute(button, NULL))
	{
		/* Launching application seems to be successfuly so quit application */
		xfdashboard_core_quit(NULL);
		return;
	}
}

/* User selected to open a new window or to launch that application at pop-up menu */
static void _xfdashboard_applications_view_on_popup_menu_item_launch(XfdashboardPopupMenuItem *inMenuItem,
																		gpointer inUserData)
{
	GAppInfo							*appInfo;
	XfdashboardApplicationTracker		*appTracker;
	GIcon								*appIcon;
	XfdashboardNotification				*notification;
	XfdashboardImageInfo				*imageInfo;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM(inMenuItem));
	g_return_if_fail(G_IS_APP_INFO(inUserData));

	appInfo=G_APP_INFO(inUserData);

	/* Get icon of application */
	appIcon=g_app_info_get_icon(appInfo);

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
			/* Send notification about failure */
			notification=xfdashboard_notification_new();

			if(appIcon) imageInfo=xfdashboard_image_info_new_from_gicon(appIcon);
				else imageInfo=xfdashboard_image_info_new_from_icon_name("dialog-error");
			xfdashboard_notification_set_icon(notification, imageInfo);
			xfdashboard_image_info_unref(imageInfo);

			xfdashboard_notification_set_subject_va(notification,
													"Launching application '%s' failed",
													g_app_info_get_display_name(appInfo));
			xfdashboard_notification_set_message(notification,
													(error && error->message) ? error->message : _("No information available for application"));
			xfdashboard_notification_send(notification);
			g_object_unref(notification);

			/* Release allocated resources */
			if(error) g_error_free(error);
		}
			else
			{
				/* Show notification about successful application launch */
				notification=xfdashboard_notification_new();

				if(appIcon) imageInfo=xfdashboard_image_info_new_from_gicon(appIcon);
					else imageInfo=xfdashboard_image_info_new_from_icon_name("dialog-info");
				xfdashboard_notification_set_icon(notification, imageInfo);
				xfdashboard_image_info_unref(imageInfo);

				xfdashboard_notification_set_subject_va(notification,
														"Application '%s' launched",
														g_app_info_get_display_name(appInfo));
				xfdashboard_notification_send(notification);
				g_object_unref(notification);

				/* Emit signal for successful application launch */
				g_signal_emit_by_name(xfdashboard_core_get_default(), "application-launched", appInfo);

				/* Quit application */
				xfdashboard_core_quit(NULL);
			}

		/* Release allocated resources */
		g_object_unref(context);
	}
}

/* Populate pop-up menu */
static gboolean _xfdashboard_applications_view_on_popup_menu(XfdashboardApplicationsView *self,
																XfdashboardPopupMenu *inMenu,
																gpointer inUserData)
{
	XfdashboardPopupAction					*action;
	GtkWidget								*button;
	GAppInfo								*appInfo;
	XfdashboardImageInfo					*imageInfo;
	GtkWidget								*menuItem;
	XfdashboardApplicationTracker			*appTracker;

	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(self), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_POPUP_MENU(inMenu), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_POPUP_ACTION(inUserData), FALSE);

	action=XFDASHBOARD_POPUP_ACTION(inUserData);

	/* Get application button which send the pop-up action */
	button=xfdashboard_action_get_widget(XFDASHBOARD_ACTION(action));

	/* Get app info for application button as it is needed most the time */
	appInfo=xfdashboard_application_button_get_app_info(XFDASHBOARD_APPLICATION_BUTTON(button));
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
	appTracker=xfdashboard_core_get_application_tracker();
	if(!xfdashboard_application_tracker_is_running_by_app_info(appTracker, appInfo))
	{
		menuItem=xfdashboard_popup_menu_item_label_new();
		xfdashboard_label_set_text(XFDASHBOARD_LABEL(menuItem), _("Launch"));
		gtk_widget_set_hexpand(menuItem, TRUE);
		xfdashboard_popup_menu_add_item(inMenu, XFDASHBOARD_POPUP_MENU_ITEM(menuItem));

		g_signal_connect(menuItem,
							"activate",
							G_CALLBACK(_xfdashboard_applications_view_on_popup_menu_item_launch),
							appInfo);
	}

	/* Add application actions */
	xfdashboard_populate_popup_window_menu_items_for_desktop_action(inMenu, appInfo);

	/* Pop-up menu is populated, so signal the action that we allow the pop-up
	 * menu to be shown.
	 */
	return(TRUE);
}

/* Parent menu of "All applications" was clicked */
static void _xfdashboard_applications_view_on_all_applications_menu_parent_menu_clicked(XfdashboardApplicationsView *self, gpointer inUserData)
{
	XfdashboardApplicationsViewPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(self));

	priv=self->priv;

	/* Go to root menu */
	priv->currentRootMenuElement=NULL;
	xfdashboard_applications_menu_model_filter_by_section(priv->appsModel, NULL);
	xfdashboard_view_scroll_to(XFDASHBOARD_VIEW(self), 0, 0);

	/* Force signal emission of "filter-changed" signal at application menu
	 * model. The problem is that the "all applications" menu can only be
	 * called from root section. Setting the section to root section again
	 * by calling the model's filtering function with NULL parameter, see
	 * xfdashboard_applications_menu_model_filter_by_section(..., NULL) above,
	 * this signal is not emitted as nothing changes. So force it here.
	 */
	g_signal_emit_by_name(priv->appsModel, "filter-changed");
}

/* Show sub-menu with all installed applications */
static gint _xfdashboard_applications_view_on_all_applications_sort_app_info(XfdashboardDesktopAppInfo *inLeft, XfdashboardDesktopAppInfo *inRight)
{
	GAppInfo		*leftAppInfo;
	GAppInfo		*rightAppInfo;
	GFile			*leftFile;
	GFile			*rightFile;
	gint			result;

	g_return_val_if_fail(XFDASHBOARD_IS_DESKTOP_APP_INFO(inLeft), 1);
	g_return_val_if_fail(XFDASHBOARD_IS_DESKTOP_APP_INFO(inRight), -1);

	/* Check if both desktop app info are valid */
	if(!xfdashboard_desktop_app_info_is_valid(inLeft)) return(1);
	if(!xfdashboard_desktop_app_info_is_valid(inRight)) return(-1);

	/* If both desktop app info share the same file they are equal */
	leftFile=xfdashboard_desktop_app_info_get_file(inLeft);
	rightFile=xfdashboard_desktop_app_info_get_file(inRight);
	if(g_file_equal(leftFile, rightFile)) return(0);

	/* Both desktop app info have different files so check if they differ in
	 * name, display name, description or command.
	 */
	leftAppInfo=G_APP_INFO(inLeft);
	rightAppInfo=G_APP_INFO(inRight);

	result=xfdashboard_strcmp0_utf8_nocase(g_app_info_get_name(leftAppInfo),
											g_app_info_get_name(rightAppInfo));
	if(result!=0) return(result);

	result=xfdashboard_strcmp0_utf8_nocase(g_app_info_get_display_name(leftAppInfo),
											g_app_info_get_display_name(rightAppInfo));
	if(result!=0) return(result);

	result=xfdashboard_strcmp0_utf8_nocase(g_app_info_get_description(leftAppInfo),
											g_app_info_get_description(rightAppInfo));
	if(result!=0) return(result);

	result=xfdashboard_strcmp0_utf8_nocase(g_app_info_get_executable(leftAppInfo),
											g_app_info_get_executable(rightAppInfo));
	if(result!=0) return(result);

	result=xfdashboard_strcmp0_utf8_nocase(g_app_info_get_commandline(leftAppInfo),
											g_app_info_get_commandline(rightAppInfo));
	if(result!=0) return(result);

	/* If we get here both desktop app infos are equal because all checks passed */
	return(0);
}

/* Determine if provided object supports the "clicked" signal */
static gboolean _xfdashboard_applications_view_widget_supports_clicked(GtkWidget *inWidget)
{
	guint					signalID;

	g_return_val_if_fail(GTK_IS_WIDGET(inWidget), FALSE);

	/* Lookup signal ID of signal "clicked" at object */
	signalID=g_signal_lookup("clicked", G_TYPE_FROM_INSTANCE(inWidget));

	/* If we got a signal ID, return TRUE; otherwise FALSE */
	return(signalID ? TRUE : FALSE);
}

/* Create plain widget based on creation hints */
static GtkWidget* _xfdashboard_applications_view_create_view_mode_widget(XfdashboardApplicationsView *self,
																			XfdashboardApplicationsViewCreationHints *inCreationHints)
{
	XfdashboardApplicationsViewPrivate		*priv;
	GtkWidget								*widget;
	XfdashboardImageInfo					*imageInfo;
	const gchar								*iconName;

	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(self), NULL);
	g_return_val_if_fail(inCreationHints, NULL);

	priv=self->priv;
	widget=NULL;

	/* Create widget based on creation hints */
	switch(inCreationHints->type)
	{
		/* Create a menu item widget based on desktop app info */
		case XFDASHBOARD_APPLICATIONS_VIEW_CREATION_HINTS_TYPE_APP_INFO:
			widget=xfdashboard_application_button_new_from_app_info(inCreationHints->appInfo);
			xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(widget), "menu-item");
			break;

		/* Create (sub-)menu entry based on garcon menu */
		case XFDASHBOARD_APPLICATIONS_VIEW_CREATION_HINTS_TYPE_MENU:
			widget=xfdashboard_button_new();
			iconName=garcon_menu_element_get_icon_name(GARCON_MENU_ELEMENT(inCreationHints->menu));
			if(iconName)
			{
				imageInfo=xfdashboard_image_info_new_from_icon_name(iconName);
				xfdashboard_label_set_icon(XFDASHBOARD_LABEL(widget), imageInfo);
				xfdashboard_image_info_unref(imageInfo);

				xfdashboard_label_set_style(XFDASHBOARD_LABEL(widget), XFDASHBOARD_LABEL_STYLE_BOTH);
			}
			xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(widget), "menu-item");
			break;

		/* Create a parent menu entry widget */
		case XFDASHBOARD_APPLICATIONS_VIEW_CREATION_HINTS_TYPE_PARENT_MENU:
			widget=xfdashboard_button_new();
			if(priv->parentMenuIcon)
			{
				xfdashboard_label_set_icon(XFDASHBOARD_LABEL(widget), priv->parentMenuIcon);
				xfdashboard_label_set_style(XFDASHBOARD_LABEL(widget), XFDASHBOARD_LABEL_STYLE_BOTH);
			}
			xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(widget), "parent-menu");
			break;

		/* Create a menu widget for "all applications" */
		case XFDASHBOARD_APPLICATIONS_VIEW_CREATION_HINTS_TYPE_ALL_APPLICATIONS_MENU:
			widget=xfdashboard_button_new();

			imageInfo=xfdashboard_image_info_new_from_icon_name(ALL_APPLICATIONS_MENU_ICON);
			xfdashboard_label_set_icon(XFDASHBOARD_LABEL(widget), imageInfo);
			xfdashboard_image_info_unref(imageInfo);

			xfdashboard_label_set_style(XFDASHBOARD_LABEL(widget), XFDASHBOARD_LABEL_STYLE_BOTH);
			xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(widget), "all-applications-menu");
			break;
	}

	/* If no widget was created, it either failed or an invalid type was set */
	if(!widget)
	{
		g_critical("CANNOT CREATE");
		return(NULL);
	}

	/* Return the widget created */
	return(widget);
}

/* The "all-apps" menu was clicked and all applications should be shown */
static void _xfdashboard_applications_view_on_all_applications_menu_clicked(XfdashboardApplicationsView *self, gpointer inUserData)
{
	XfdashboardApplicationsViewPrivate			*priv;
	GtkWidget									*widget;
	GList										*allApps;
	GList										*iter;
	XfdashboardDesktopAppInfo					*appInfo;
	XfdashboardApplicationDatabase				*appDB;
	XfdashboardAction							*action;
	XfdashboardApplicationsViewCreationHints	hints;

	g_return_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(self));

	priv=self->priv;

	/* Destroy all children and set flag that we are in the "all-apps" menu */
	xfdashboard_focusable_set_selection(XFDASHBOARD_FOCUSABLE(self), NULL);
	xfdashboard_actor_remove_all_children(XFDASHBOARD_ACTOR(self));
	xfdashboard_layout_manager_layout_changed(priv->layout);
	priv->inAllAppsMenu=TRUE;

	/* Create parent menu item and add to view */
	memset(&hints, 0, sizeof(hints));
	hints.type=XFDASHBOARD_APPLICATIONS_VIEW_CREATION_HINTS_TYPE_PARENT_MENU;

	widget=xfdashboard_view_modable_create_child(XFDASHBOARD_VIEW_MODABLE(self), &hints);
	xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), GTK_WIDGET(widget));

	if(_xfdashboard_applications_view_widget_supports_clicked(widget))
	{
		g_signal_connect_swapped(widget,
									"clicked",
									G_CALLBACK(_xfdashboard_applications_view_on_all_applications_menu_parent_menu_clicked),
									self);
	}

	/* Refocus "parent menu" automatically if view has focus */
	if(xfdashboard_view_has_focus(XFDASHBOARD_VIEW(self)))
	{
		xfdashboard_focusable_set_selection(XFDASHBOARD_FOCUSABLE(self), widget);
	}

	/* Create menu items for all installed applications */
	appDB=xfdashboard_core_get_application_database();

	allApps=xfdashboard_application_database_get_all_applications(appDB);
	allApps=g_list_sort(allApps, (GCompareFunc)_xfdashboard_applications_view_on_all_applications_sort_app_info);

	for(iter=allApps; iter; iter=g_list_next(iter))
	{
		/* Get app info of application currently iterated */
		appInfo=XFDASHBOARD_DESKTOP_APP_INFO(iter->data);

		/* If desktop app info should be hidden then continue with next one */
		if(!g_app_info_should_show(G_APP_INFO(appInfo)))
		{
			continue;
		}

		/* Create actor for app info and add to view */
		memset(&hints, 0, sizeof(hints));
		hints.type=XFDASHBOARD_APPLICATIONS_VIEW_CREATION_HINTS_TYPE_APP_INFO;
		hints.appInfo=G_APP_INFO(appInfo);

		widget=xfdashboard_view_modable_create_child(XFDASHBOARD_VIEW_MODABLE(self), &hints);
		xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), GTK_WIDGET(widget));

		if(_xfdashboard_applications_view_widget_supports_clicked(widget))
		{
			g_signal_connect_swapped(widget,
										"clicked",
										G_CALLBACK(_xfdashboard_applications_view_on_item_clicked),
										self);
		}

		/* Set up and add pop-up menu click action */
		action=xfdashboard_popup_action_new();
		xfdashboard_actor_add_action(XFDASHBOARD_ACTOR(widget), action);
		g_signal_connect_swapped(action, "popup", G_CALLBACK(_xfdashboard_applications_view_on_popup_menu), self);

		/* Add drag action to actor */
		action=xfdashboard_drag_action_new_with_source(GTK_WIDGET(self));
		xfdashboard_actor_add_action(XFDASHBOARD_ACTOR(widget), action);
		g_signal_connect(action, "drag-begin", G_CALLBACK(_xfdashboard_applications_view_on_drag_begin), self);
		g_signal_connect(action, "drag-end", G_CALLBACK(_xfdashboard_applications_view_on_drag_end), self);

		/* If no item was selected (i.e. no "parent menu" item) select this one
		 * which is usually the first menu item.
		 */
		if(xfdashboard_view_has_focus(XFDASHBOARD_VIEW(self)) &&
			!xfdashboard_focusable_get_selection(XFDASHBOARD_FOCUSABLE(self)))
		{
			xfdashboard_focusable_set_selection(XFDASHBOARD_FOCUSABLE(self), widget);
		}
	}

	g_list_free_full(allApps, g_object_unref);
}

/* Filter to display applications has changed */
static void _xfdashboard_applications_view_on_filter_changed(XfdashboardApplicationsView *self, gpointer inUserData)
{
	XfdashboardApplicationsViewPrivate			*priv;
	XfdashboardModelIter						*iterator;
	GtkWidget									*widget;
	GarconMenuElement							*menuElement;
	GarconMenu									*parentMenu;
	XfdashboardAction							*action;
	XfdashboardApplicationsViewCreationHints	hints;

	g_return_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(self));

	priv=XFDASHBOARD_APPLICATIONS_VIEW(self)->priv;
	menuElement=NULL;
	parentMenu=NULL;

	/* Destroy all children and unset flag that we are in the "all-apps" menu */
	xfdashboard_focusable_set_selection(XFDASHBOARD_FOCUSABLE(self), NULL);
	xfdashboard_actor_remove_all_children(XFDASHBOARD_ACTOR(self));
	if(priv->layout) xfdashboard_layout_manager_layout_changed(priv->layout);
	priv->inAllAppsMenu=FALSE;

	/* Get parent menu */
	if(priv->currentRootMenuElement &&
		GARCON_IS_MENU(priv->currentRootMenuElement))
	{
		parentMenu=garcon_menu_get_parent(GARCON_MENU(priv->currentRootMenuElement));
	}

	/* If menu element to filter by is not the root menu element, add an "up ..." entry */
	if(parentMenu)
	{
		/* Create "parent menu" widget and add to view */
		memset(&hints, 0, sizeof(hints));
		hints.type=XFDASHBOARD_APPLICATIONS_VIEW_CREATION_HINTS_TYPE_PARENT_MENU;

		widget=xfdashboard_view_modable_create_child(XFDASHBOARD_VIEW_MODABLE(self), &hints);
		xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), GTK_WIDGET(widget));

		if(_xfdashboard_applications_view_widget_supports_clicked(widget))
		{
			g_signal_connect_swapped(widget,
										"clicked",
										G_CALLBACK(_xfdashboard_applications_view_on_parent_menu_clicked),
										self);
		}

		/* Refocus "parent menu" automatically if view has focus */
		if(xfdashboard_view_has_focus(XFDASHBOARD_VIEW(self)))
		{
			xfdashboard_focusable_set_selection(XFDASHBOARD_FOCUSABLE(self), widget);
		}
	}

	if(priv->showAllAppsMenu &&
		(!priv->currentRootMenuElement || !parentMenu))
	{
		/* Create "all applications" widget and add to view */
		memset(&hints, 0, sizeof(hints));
		hints.type=XFDASHBOARD_APPLICATIONS_VIEW_CREATION_HINTS_TYPE_ALL_APPLICATIONS_MENU;

		widget=xfdashboard_view_modable_create_child(XFDASHBOARD_VIEW_MODABLE(self), &hints);
		xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), GTK_WIDGET(widget));

		if(_xfdashboard_applications_view_widget_supports_clicked(widget))
		{
			g_signal_connect_swapped(widget,
										"clicked",
										G_CALLBACK(_xfdashboard_applications_view_on_all_applications_menu_clicked),
										self);
		}

		/* Refocus "all applications" automatically if view has focus */
		if(xfdashboard_view_has_focus(XFDASHBOARD_VIEW(self)))
		{
			xfdashboard_focusable_set_selection(XFDASHBOARD_FOCUSABLE(self), widget);
		}
	}

	/* Iterate through (filtered) data model and create widget for each entry */
	iterator=xfdashboard_model_iter_new(XFDASHBOARD_MODEL(priv->appsModel));
	if(iterator)
	{
		while(xfdashboard_model_iter_next(iterator))
		{
			/* If row is filtered continue with next one immediately */
			if(!xfdashboard_model_iter_filter(iterator)) continue;

			/* Get data from model */
			xfdashboard_applications_menu_model_get(iterator,
													XFDASHBOARD_APPLICATIONS_MENU_MODEL_COLUMN_MENU_ELEMENT, &menuElement,
													-1);

			if(!menuElement) continue;

			/* Create widget for menu element or menu item and add to view */
			memset(&hints, 0, sizeof(hints));
			if(GARCON_IS_MENU_ITEM(menuElement))
			{
				hints.type=XFDASHBOARD_APPLICATIONS_VIEW_CREATION_HINTS_TYPE_APP_INFO;
				hints.appInfo=xfdashboard_desktop_app_info_new_from_menu_item(GARCON_MENU_ITEM(menuElement));

				widget=xfdashboard_view_modable_create_child(XFDASHBOARD_VIEW_MODABLE(self), &hints);
				xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), GTK_WIDGET(widget));

				if(_xfdashboard_applications_view_widget_supports_clicked(widget))
				{
					g_signal_connect_swapped(widget,
												"clicked",
												G_CALLBACK(_xfdashboard_applications_view_on_item_clicked),
												self);
				}

				g_object_unref(hints.appInfo);
			}
				else
				{
					hints.type=XFDASHBOARD_APPLICATIONS_VIEW_CREATION_HINTS_TYPE_MENU;
					hints.menu=GARCON_MENU(menuElement);

					widget=xfdashboard_view_modable_create_child(XFDASHBOARD_VIEW_MODABLE(self), &hints);
					xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), GTK_WIDGET(widget));

					if(_xfdashboard_applications_view_widget_supports_clicked(widget))
					{
						g_signal_connect(widget,
											"clicked",
											G_CALLBACK(_xfdashboard_applications_view_on_menu_clicked),
											menuElement);
					}
				}

			/* Add pop-up menu click action and drag action to menu item */
			if(GARCON_IS_MENU_ITEM(menuElement))
			{
				action=xfdashboard_popup_action_new();
				xfdashboard_actor_add_action(XFDASHBOARD_ACTOR(widget), action);
				g_signal_connect_swapped(action, "popup", G_CALLBACK(_xfdashboard_applications_view_on_popup_menu), self);

				action=xfdashboard_drag_action_new_with_source(GTK_WIDGET(self));
				xfdashboard_actor_add_action(XFDASHBOARD_ACTOR(widget), action);
				g_signal_connect(action, "drag-begin", G_CALLBACK(_xfdashboard_applications_view_on_drag_begin), self);
				g_signal_connect(action, "drag-end", G_CALLBACK(_xfdashboard_applications_view_on_drag_end), self);
			}

			/* If no item was selected (i.e. no "parent menu" item) select this one
			 * which is usually the first menu item.
			 */
			if(xfdashboard_view_has_focus(XFDASHBOARD_VIEW(self)) &&
				!xfdashboard_focusable_get_selection(XFDASHBOARD_FOCUSABLE(self)))
			{
				xfdashboard_focusable_set_selection(XFDASHBOARD_FOCUSABLE(self), widget);
			}

			/* Release allocated resources */
			g_object_unref(menuElement);
			menuElement=NULL;
		}
		g_object_unref(iterator);
	}
}

/* Application model has fully loaded */
static void _xfdashboard_applications_view_on_model_loaded(XfdashboardApplicationsView *self, gpointer inUserData)
{
	XfdashboardApplicationsViewPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(self));

	priv=XFDASHBOARD_APPLICATIONS_VIEW(self)->priv;

	/* Reset to root menu as menu referenced will not be available anymore
	 * and re-filter to update view
	 */
	priv->currentRootMenuElement=NULL;
	xfdashboard_applications_menu_model_filter_by_section(priv->appsModel, GARCON_MENU(priv->currentRootMenuElement));
}

/* The application will be resumed */
static void _xfdashboard_applications_view_on_application_resume(XfdashboardApplicationsView *self, gpointer inUserData)
{
	XfdashboardApplicationsViewPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(self));
	g_return_if_fail(XFDASHBOARD_IS_CORE(inUserData));

	priv=self->priv;

	/* Go to top-level entry */
	priv->currentRootMenuElement=NULL;
	xfdashboard_applications_menu_model_filter_by_section(priv->appsModel, NULL);
}

/* Find nearest child to provided child beyond the Y coordinate of a border */
static GtkWidget* _xfdashboard_applications_view_find_child_beyond_y(XfdashboardApplicationsView *self,
																		GtkWidget *inChild,
																		gint inDistanceY)
{
	graphene_rect_t							bounds;
	graphene_point_t						borderPoint;
	graphene_point_t						childCenter;
	GtkWidget								*iter;
	graphene_point_t						iterPoint;

	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(self), NULL);
	g_return_val_if_fail(GTK_IS_WIDGET(inChild), NULL);

	/* Check that provided child is a child of this view */
	if(!xfdashboard_actor_contains_child(XFDASHBOARD_ACTOR(self), inChild))
	{
		GtkWidget						*parent;

		parent=gtk_widget_get_parent(inChild);
		g_warning("%s is a child of %s but must be a child of %s",
					G_OBJECT_TYPE_NAME(inChild),
					parent ? G_OBJECT_TYPE_NAME(parent) : "<nil>",
					G_OBJECT_TYPE_NAME(self));

		return(NULL);
	}

	/* If distance is zero, then it will find itself */
	if(inDistanceY==0) return(inChild);

	/* Get reference point (depending on distance) of child where to begin the
	 * iteration from to find the requested child in distance and adjust by
	 * requested distance.
	 */
	if(!gtk_widget_compute_bounds(inChild, GTK_WIDGET(self), &bounds))
	{
		g_warning("Could not determine center coordinates of child %s in its parent %s",
					G_OBJECT_TYPE_NAME(inChild),
					G_OBJECT_TYPE_NAME(self));

		return(NULL);
	}

	if(inDistanceY<0) graphene_rect_get_bottom_left(&bounds, &borderPoint);
		else graphene_rect_get_top_left(&bounds, &borderPoint);

	borderPoint.y+=inDistanceY;

	/* Get center point of child to detect if we are still in same row while
	 * iterating through children.
	 */
	graphene_rect_get_center(&bounds, &childCenter);

	/* Iterate through children in backwards and find the first child whose
	 * bottom Y coordindate is lower than the border Y coordinate, if we are
	 * moving up, or iterate forward through children and find the first child
	 * whose top Y coordindate is greater than the border Y coordinate, if we
	 * are moving down. That is the row to lookup child which is in the same
	 * column, i.e. the X coordinate of center point is within top/bottom-left
	 * and top/bottom-right coordinate.
	 */
	iter=inChild;
	do
	{
		/* Get next child in direction to iterate */
		if(inDistanceY<0) iter=gtk_widget_get_prev_sibling(iter);
			else iter=gtk_widget_get_next_sibling(iter);

		/* Check if currently iterated child is in first row beyond Y coordinate
		 * of border in direction to iterate.
		 */
		if(iter && gtk_widget_compute_bounds(iter, GTK_WIDGET(self), &bounds))
		{
			/* Get top-left (moving down) or bottom-left (mocving up) point of
			 * bounds of currently iterated child depending on direction of
			 * iteration.
			 */
			if(inDistanceY<0) graphene_rect_get_bottom_left(&bounds, &iterPoint);
				else graphene_rect_get_top_left(&bounds, &iterPoint);

			/* Check if determined point is beyond Y coordinate of border in
			 * respect of direction of iteration.
			 */
			if((inDistanceY<0 && iterPoint.y<=borderPoint.y) ||
				(inDistanceY>0 && iterPoint.y>=borderPoint.y))
			{
				/* We are now in a row beyond border coordinate, so lookup now
				 * the child in the same column as the provided child or the
				 * first one beyond the X coordinate of center point in
				 * direction of iteration.
				 */
				if(bounds.origin.x<=childCenter.x &&
					(bounds.origin.x+bounds.size.width)>=childCenter.x)
				{
					return(iter);
				}

				if((inDistanceY<0 && (bounds.origin.x+bounds.size.width)<=childCenter.x) ||
					(inDistanceY>0 && bounds.origin.x>=childCenter.x))
				{
					return(iter);
				}
			}
		}
	}
	while(iter);

	/* If we get here, we did not find a matching child */
	return(NULL);
}

/* Determine the page size of view */
static gint _xfdashboard_applications_view_get_page_size(XfdashboardApplicationsView *self,
															GtkWidget *inChild)
{
	GtkWidget					*child;
	graphene_rect_t				bounds;
	gint						topY;
	gint						bottomY;
	gint						pageSize;

	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(self), 0);
	g_return_val_if_fail(GTK_IS_WIDGET(inChild), 0);

	/* Beginning from provided child go up and find first child which needs
	 * scrolling. If no child is found, use the first child of view.
	 */
	child=gtk_widget_get_prev_sibling(inChild);
	while(child && !xfdashboard_view_need_scroll_for_child(XFDASHBOARD_VIEW(self), child, NULL, NULL))
	{
		child=gtk_widget_get_prev_sibling(child);
	}
	if(!child) child=gtk_widget_get_first_child(GTK_WIDGET(self));

	topY=0;
	if(gtk_widget_compute_bounds(child, GTK_WIDGET(self), &bounds))
	{
		topY=graphene_rect_get_y(&bounds);
	}

	/* Beginning from provided child go down and find first child which needs
	 * scrolling. If no child is found, use the last child of view.
	 */
	child=gtk_widget_get_next_sibling(inChild);
	while(child && !xfdashboard_view_need_scroll_for_child(XFDASHBOARD_VIEW(self), child, NULL, NULL))
	{
		child=gtk_widget_get_next_sibling(child);
	}
	if(!child) child=gtk_widget_get_last_child(GTK_WIDGET(self));

	bottomY=0;
	if(gtk_widget_compute_bounds(child, GTK_WIDGET(self), &bounds))
	{
		bottomY=graphene_rect_get_y(&bounds);
	}

	/* Get distance between top and bottom child we found, because that is the
	 * page size to return.
	 */
	pageSize=bottomY-topY;

	/* Return page size */
	return(pageSize);
}

/* Prepare view for activated "list" mode */
static void _xfdashboard_applications_view_list_view_mode_activate(XfdashboardViewModable *inViewModable, gpointer inUserData)
{
	XfdashboardApplicationsView			*self;
	XfdashboardApplicationsViewPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(inViewModable));
	g_return_if_fail(XFDASHBOARD_IS_VIEW_MODE(inUserData));

	self=XFDASHBOARD_APPLICATIONS_VIEW(inViewModable);
	priv=self->priv;

	/* Set up view for view mode "list" */
	priv->layout=xfdashboard_box_layout_new();
	xfdashboard_box_layout_set_orientation(XFDASHBOARD_BOX_LAYOUT(priv->layout), GTK_ORIENTATION_VERTICAL);
	xfdashboard_box_layout_set_spacing(XFDASHBOARD_BOX_LAYOUT(priv->layout), priv->spacing);
	xfdashboard_actor_set_layout_manager(XFDASHBOARD_ACTOR(self), priv->layout);
}

/* Clean up view for deactivated "list" mode */
static void _xfdashboard_applications_view_list_view_mode_deactivate(XfdashboardViewModable *inViewModable, gpointer inUserData)
{
	XfdashboardApplicationsView			*self;
	XfdashboardApplicationsViewPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(inViewModable));
	g_return_if_fail(XFDASHBOARD_IS_VIEW_MODE(inUserData));

	self=XFDASHBOARD_APPLICATIONS_VIEW(inViewModable);
	priv=self->priv;

	/* Reset view */
	xfdashboard_actor_set_layout_manager(XFDASHBOARD_ACTOR(self), NULL);
	priv->layout=NULL;
}

/* Update view for layout changes in "list" mode */
static void _xfdashboard_applications_view_list_view_mode_layout_changed(XfdashboardViewModable *inViewModable, gpointer inUserData)
{
	XfdashboardApplicationsView			*self;
	XfdashboardApplicationsViewPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(inViewModable));
	g_return_if_fail(XFDASHBOARD_IS_VIEW_MODE(inUserData));

	self=XFDASHBOARD_APPLICATIONS_VIEW(inViewModable);
	priv=self->priv;

	/* Layout changed of view mode "list" */
	xfdashboard_box_layout_set_spacing(XFDASHBOARD_BOX_LAYOUT(priv->layout), priv->spacing);

	/* Update children by filtering */
	if(priv->inAllAppsMenu) _xfdashboard_applications_view_on_all_applications_menu_clicked(self, NULL);
		else _xfdashboard_applications_view_on_filter_changed(self, NULL);
}

/* Child child for "list" mode */
static GtkWidget* _xfdashboard_applications_view_list_view_mode_create_child(XfdashboardViewModable *inViewModable,
																				gpointer inHints,
																				gpointer inUserData)
{
	XfdashboardApplicationsView					*self;
	XfdashboardApplicationsViewPrivate			*priv;
	XfdashboardApplicationsViewCreationHints	*hints;
	GtkWidget									*widget;
	gchar										*text;

	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(inViewModable), NULL);
	g_return_val_if_fail(inHints, NULL);
	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_MODE(inUserData), NULL);

	self=XFDASHBOARD_APPLICATIONS_VIEW(inViewModable);
	priv=self->priv;
	hints=(XfdashboardApplicationsViewCreationHints*)inHints;

	/* Create plain widget */
	widget=_xfdashboard_applications_view_create_view_mode_widget(self, hints);
	if(!widget)
	{
		g_critical("Could not create widget for list view mode at %s",
					G_OBJECT_TYPE_NAME(self));
		return(NULL);
	}

	/* Check if widget is the parent menu and prepare it */
	if(hints->type==XFDASHBOARD_APPLICATIONS_VIEW_CREATION_HINTS_TYPE_PARENT_MENU)
	{
		/* Set text at parent menu button */
		text=g_markup_printf_escaped(priv->formatTitleDescription, _("Back"), _("Go back to previous menu"));
		xfdashboard_label_set_text(XFDASHBOARD_LABEL(widget), text);
		g_free(text);
	}

	/* Check if widget is the "all applications" menu and prepare it */
	if(hints->type==XFDASHBOARD_APPLICATIONS_VIEW_CREATION_HINTS_TYPE_ALL_APPLICATIONS_MENU)
	{
		/* Set text at "all applications" menu button */
		text=g_markup_printf_escaped(priv->formatTitleDescription, _("All applications"), _("List of all installed applications"));
		xfdashboard_label_set_text(XFDASHBOARD_LABEL(widget), text);
		g_free(text);
	}

	/* Check if widget is a menu item */
	if(hints->type==XFDASHBOARD_APPLICATIONS_VIEW_CREATION_HINTS_TYPE_APP_INFO)
	{
		xfdashboard_application_button_set_show_description(XFDASHBOARD_APPLICATION_BUTTON(widget), TRUE);
	}

	if(hints->type==XFDASHBOARD_APPLICATIONS_VIEW_CREATION_HINTS_TYPE_MENU)
	{
		const gchar								*title;
		const gchar								*description;

		/* Get title and description to set up menu item */
		title=garcon_menu_element_get_name(GARCON_MENU_ELEMENT(hints->menu));
		description=garcon_menu_element_get_comment(GARCON_MENU_ELEMENT(hints->menu));

		/* Set text at menu item */
		text=g_markup_printf_escaped(priv->formatTitleDescription,
										title ? title : "",
										description ? description : "");
		xfdashboard_label_set_text(XFDASHBOARD_LABEL(widget), text);
		g_free(text);
	}

	/* Set widget properties for list entries */
	gtk_widget_set_halign(widget, GTK_ALIGN_FILL);
	gtk_widget_set_valign(widget, GTK_ALIGN_FILL);
	gtk_widget_set_hexpand(widget, TRUE);
	gtk_widget_set_vexpand(widget, FALSE);

	/* Return created widget */
	return(widget);
}

/* Find next child in target direction in "list" mode */
static GtkWidget* _xfdashboard_applications_view_list_view_mode_find_child(XfdashboardViewModable *inViewModable,
																			GtkWidget *inChild,
																			XfdashboardSelectionTarget inDirection,
																			gpointer inUserData)
{
	XfdashboardApplicationsView			*self;
	XfdashboardViewMode					*viewMode;
	GtkWidget							*currentChild;
	GtkWidget							*newChild;

	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(inViewModable), NULL);
	g_return_val_if_fail(GTK_IS_WIDGET(inChild), NULL);
	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_MODE(inUserData), NULL);

	self=XFDASHBOARD_APPLICATIONS_VIEW(inViewModable);
	viewMode=XFDASHBOARD_VIEW_MODE(inUserData);
	currentChild=inChild;
	newChild=NULL;

	/* Find target selection */
	switch(inDirection)
	{
		case XFDASHBOARD_SELECTION_TARGET_LEFT:
		case XFDASHBOARD_SELECTION_TARGET_RIGHT:
		case XFDASHBOARD_SELECTION_TARGET_PAGE_LEFT:
		case XFDASHBOARD_SELECTION_TARGET_PAGE_RIGHT:
			/* Do nothing here in list mode */
			break;

		case XFDASHBOARD_SELECTION_TARGET_UP:
			newChild=gtk_widget_get_prev_sibling(inChild);
			if(!newChild) newChild=gtk_widget_get_last_child(GTK_WIDGET(self));
			break;

		case XFDASHBOARD_SELECTION_TARGET_DOWN:
			newChild=gtk_widget_get_next_sibling(inChild);
			if(!newChild) newChild=gtk_widget_get_first_child(GTK_WIDGET(self));
			break;

		case XFDASHBOARD_SELECTION_TARGET_PAGE_UP:
		case XFDASHBOARD_SELECTION_TARGET_PAGE_DOWN:
			{
				gint						pageSize;

				/* Get page size */
				pageSize=_xfdashboard_applications_view_get_page_size(self, inChild);
				if(pageSize<0)
				{
					g_warning("Could not determine page size for %s",
								G_OBJECT_TYPE_NAME(self));
					break;
				}

				/* Find child in distance of page size from current selection */
				if(inDirection==XFDASHBOARD_SELECTION_TARGET_PAGE_UP) pageSize=-pageSize;

				newChild=_xfdashboard_applications_view_find_child_beyond_y(self, inChild, pageSize);

				/* If no child could be found, select first or last one
				 * depending on direction.
				 */
				if(!newChild)
				{
					if(inDirection==XFDASHBOARD_SELECTION_TARGET_PAGE_UP)
					{
						newChild=gtk_widget_get_first_child(GTK_WIDGET(self));
					}
						else
						{
							newChild=gtk_widget_get_last_child(GTK_WIDGET(self));
						}
				}
			}
			break;

		default:
			{
				gchar					*valueName;

				valueName=xfdashboard_get_enum_value_name(XFDASHBOARD_TYPE_SELECTION_TARGET, inDirection);
				g_critical("Object %s does not handle direction of type %s in view-mode '%s'.",
							G_OBJECT_TYPE_NAME(self),
							valueName,
							xfdashboard_view_mode_get_id(viewMode));
				g_free(valueName);
			}
			break;
	}

	/* If new selection could be found override current selection with it */
	if(newChild) currentChild=newChild;

	/* Return new child found */
	XFDASHBOARD_DEBUG(self, ACTOR,
						"Found child %s at %s for current child %s in direction %u",
						currentChild ? G_OBJECT_TYPE_NAME(currentChild) : "<nil>",
						G_OBJECT_TYPE_NAME(self),
						inChild ? G_OBJECT_TYPE_NAME(inChild) : "<nil>",
						inDirection);
	return(currentChild);
}

/* Prepare view for activated "icon" mode */
static void _xfdashboard_applications_view_icon_view_mode_activate(XfdashboardViewModable *inViewModable, gpointer inUserData)
{
	XfdashboardApplicationsView			*self;
	XfdashboardApplicationsViewPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(inViewModable));
	g_return_if_fail(XFDASHBOARD_IS_VIEW_MODE(inUserData));

	self=XFDASHBOARD_APPLICATIONS_VIEW(inViewModable);
	priv=self->priv;

	/* Set up view for view mode "icon" */
	priv->layout=xfdashboard_dynamic_grid_layout_new();
	xfdashboard_dynamic_grid_layout_set_row_spacing(XFDASHBOARD_DYNAMIC_GRID_LAYOUT(priv->layout), priv->spacing);
	xfdashboard_dynamic_grid_layout_set_column_spacing(XFDASHBOARD_DYNAMIC_GRID_LAYOUT(priv->layout), priv->spacing);
	xfdashboard_actor_set_layout_manager(XFDASHBOARD_ACTOR(self), priv->layout);
}

/* Update view for layout changes in "icon" mode */
static void _xfdashboard_applications_view_icon_view_mode_layout_changed(XfdashboardViewModable *inViewModable, gpointer inUserData)
{
	XfdashboardApplicationsView			*self;
	XfdashboardApplicationsViewPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(inViewModable));
	g_return_if_fail(XFDASHBOARD_IS_VIEW_MODE(inUserData));

	self=XFDASHBOARD_APPLICATIONS_VIEW(inViewModable);
	priv=self->priv;

	/* Layout changed of view mode "icon" */
	xfdashboard_dynamic_grid_layout_set_row_spacing(XFDASHBOARD_DYNAMIC_GRID_LAYOUT(priv->layout), priv->spacing);
	xfdashboard_dynamic_grid_layout_set_column_spacing(XFDASHBOARD_DYNAMIC_GRID_LAYOUT(priv->layout), priv->spacing);

	/* Update children by filtering */
	if(priv->inAllAppsMenu) _xfdashboard_applications_view_on_all_applications_menu_clicked(self, NULL);
		else _xfdashboard_applications_view_on_filter_changed(self, NULL);
}

/* Clean up view for deactivated "icon" mode */
static void _xfdashboard_applications_view_icon_view_mode_deactivate(XfdashboardViewModable *inViewModable, gpointer inUserData)
{
	XfdashboardApplicationsView			*self;
	XfdashboardApplicationsViewPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(inViewModable));
	g_return_if_fail(XFDASHBOARD_IS_VIEW_MODE(inUserData));

	self=XFDASHBOARD_APPLICATIONS_VIEW(inViewModable);
	priv=self->priv;

	/* Reset view */
	xfdashboard_actor_set_layout_manager(XFDASHBOARD_ACTOR(self), NULL);
	priv->layout=NULL;
}

/* Prepare the provided child for "icon" mode */
static GtkWidget* _xfdashboard_applications_view_icon_view_mode_create_child(XfdashboardViewModable *inViewModable,
																				gpointer inHints,
																				gpointer inUserData)
{
	XfdashboardApplicationsView					*self;
	XfdashboardApplicationsViewPrivate			*priv;
	XfdashboardApplicationsViewCreationHints	*hints;
	GtkWidget									*widget;
	gchar										*text;

	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(inViewModable), NULL);
	g_return_val_if_fail(inHints, NULL);
	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_MODE(inUserData), NULL);

	self=XFDASHBOARD_APPLICATIONS_VIEW(inViewModable);
	priv=self->priv;
	hints=(XfdashboardApplicationsViewCreationHints*)inHints;

	/* Create plain widget */
	widget=_xfdashboard_applications_view_create_view_mode_widget(self, hints);
	if(!widget)
	{
		g_critical("Could not create widget for list view mode at %s",
					G_OBJECT_TYPE_NAME(self));
		return(NULL);
	}

	/* Check if widget is the parent menu and prepare it */
	if(hints->type==XFDASHBOARD_APPLICATIONS_VIEW_CREATION_HINTS_TYPE_PARENT_MENU)
	{
		/* Set text at parent menu button */
		text=g_markup_printf_escaped(priv->formatTitleOnly, _("Back"));
		xfdashboard_label_set_text(XFDASHBOARD_LABEL(widget), text);
		g_free(text);
	}

	/* Check if widget is the "all applications" menu and prepare it */
	if(hints->type==XFDASHBOARD_APPLICATIONS_VIEW_CREATION_HINTS_TYPE_ALL_APPLICATIONS_MENU)
	{
		/* Set text at "all applications" menu button */
		text=g_markup_printf_escaped(priv->formatTitleOnly, _("All applications"));
		xfdashboard_label_set_text(XFDASHBOARD_LABEL(widget), text);
		g_free(text);
	}

	/* Check if widget is a menu item */
	if(hints->type==XFDASHBOARD_APPLICATIONS_VIEW_CREATION_HINTS_TYPE_APP_INFO)
	{
		xfdashboard_application_button_set_show_description(XFDASHBOARD_APPLICATION_BUTTON(widget), FALSE);
	}

	if(hints->type==XFDASHBOARD_APPLICATIONS_VIEW_CREATION_HINTS_TYPE_MENU)
	{
		const gchar								*title;

		/* Get title to set up menu item */
		title=garcon_menu_element_get_name(GARCON_MENU_ELEMENT(hints->menu));

		/* Set text at menu item */
		text=g_markup_printf_escaped(priv->formatTitleOnly,
										title ? title : "");
		xfdashboard_label_set_text(XFDASHBOARD_LABEL(widget), text);
		g_free(text);
	}

	/* Set widget properties for icon entries */
	gtk_widget_set_hexpand(widget, TRUE);
	gtk_widget_set_vexpand(widget, TRUE);
	gtk_widget_set_halign(widget, GTK_ALIGN_FILL);
	gtk_widget_set_valign(widget, GTK_ALIGN_FILL);
	xfdashboard_label_set_icon_align(XFDASHBOARD_LABEL(widget), GTK_ALIGN_CENTER);
	xfdashboard_label_set_text_align(XFDASHBOARD_LABEL(widget), GTK_ALIGN_CENTER);

	/* Return created widget */
	return(widget);
}

/* Find next child in target direction in "icon" mode */
static GtkWidget* _xfdashboard_applications_view_icon_view_mode_find_child(XfdashboardViewModable *inViewModable,
																			GtkWidget *inChild,
																			XfdashboardSelectionTarget inDirection,
																			gpointer inUserData)
{
	XfdashboardApplicationsView			*self;
	XfdashboardViewMode					*viewMode;
	GtkWidget							*currentChild;
	GtkWidget							*newChild;
	GtkWidget							*iter;

	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(inViewModable), NULL);
	g_return_val_if_fail(GTK_IS_WIDGET(inChild), NULL);
	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_MODE(inUserData), NULL);

	self=XFDASHBOARD_APPLICATIONS_VIEW(inViewModable);
	currentChild=inChild;
	newChild=NULL;
	viewMode=XFDASHBOARD_VIEW_MODE(inUserData);

	/* Find target selection */
	switch(inDirection)
	{
		case XFDASHBOARD_SELECTION_TARGET_LEFT:
			/* Iterate through children in reverse order until the first visible
			 * child was found beginning at current child.
			 */
			for(iter=gtk_widget_get_prev_sibling(inChild); !newChild && iter; iter=gtk_widget_get_prev_sibling(iter))
			{
				if(gtk_widget_get_visible(iter)) newChild=iter;
			}

			/* If no previous visible child was found, restart iteration from
			 * last child and end at current child.
			 */
			for(iter=gtk_widget_get_last_child(GTK_WIDGET(self)); !newChild && iter && iter!=inChild; iter=gtk_widget_get_prev_sibling(iter))
			{
				if(gtk_widget_get_visible(iter)) newChild=iter;
			}
			break;

		case XFDASHBOARD_SELECTION_TARGET_RIGHT:
			/* Iterate through children in normal order until the first visible
			 * child was found beginning at current child.
			 */
			for(iter=gtk_widget_get_next_sibling(inChild); !newChild && iter; iter=gtk_widget_get_next_sibling(iter))
			{
				if(gtk_widget_get_visible(iter)) newChild=iter;
			}

			/* If no next visible child was found, restart iteration from
			 * first child and end at current child.
			 */
			for(iter=gtk_widget_get_first_child(GTK_WIDGET(self)); !newChild && iter && iter!=inChild; iter=gtk_widget_get_next_sibling(iter))
			{
				if(gtk_widget_get_visible(iter)) newChild=iter;
			}
			break;

		case XFDASHBOARD_SELECTION_TARGET_UP:
		case XFDASHBOARD_SELECTION_TARGET_DOWN:
			{
				graphene_rect_t				bounds;
				gint						distanceY;

				/* Find child from current selection in target direction */
				if(!gtk_widget_compute_bounds(inChild, GTK_WIDGET(self), &bounds))
				{
					g_warning("Could not get bounding box coordinates of widget %s in its parent %s",
								G_OBJECT_TYPE_NAME(inChild),
								G_OBJECT_TYPE_NAME(self));
					break;
				}

				if(inDirection==XFDASHBOARD_SELECTION_TARGET_UP) distanceY=-1;
					else distanceY=bounds.size.height+1;

				newChild=_xfdashboard_applications_view_find_child_beyond_y(self, inChild, distanceY);
			}
			break;

		case XFDASHBOARD_SELECTION_TARGET_PAGE_LEFT:
			// TODO: Page-left is the same as selecting the first child in row
			break;

		case XFDASHBOARD_SELECTION_TARGET_PAGE_RIGHT:
			// TODO: Page-right is the same as selecting the last child in row
			break;

		case XFDASHBOARD_SELECTION_TARGET_PAGE_UP:
		case XFDASHBOARD_SELECTION_TARGET_PAGE_DOWN:
			{
				gint						pageSize;

				/* Get page size */
				pageSize=_xfdashboard_applications_view_get_page_size(self, inChild);
				if(pageSize<0)
				{
					g_warning("Could not determine page size for %s",
								G_OBJECT_TYPE_NAME(self));
					break;
				}

				/* Find child in distance of page size from current selection in
				 * target direction.
				 */
				if(inDirection==XFDASHBOARD_SELECTION_TARGET_PAGE_UP) pageSize=-pageSize;

				newChild=_xfdashboard_applications_view_find_child_beyond_y(self, inChild, pageSize);
			}
			break;

		default:
			{
				gchar					*valueName;

				valueName=xfdashboard_get_enum_value_name(XFDASHBOARD_TYPE_SELECTION_TARGET, inDirection);
				g_critical("Object %s does not handle direction of type %s in view-mode '%s'.",
							G_OBJECT_TYPE_NAME(self),
							valueName,
							xfdashboard_view_mode_get_id(viewMode));
				g_free(valueName);
			}
			break;
	}

	/* If new selection could be found override current selection with it */
	if(newChild) currentChild=newChild;

	/* Return new selection */
	XFDASHBOARD_DEBUG(self, ACTOR,
						"Found child %s at %s for current child %s in direction %u",
						currentChild ? G_OBJECT_TYPE_NAME(currentChild) : "<nil>",
						G_OBJECT_TYPE_NAME(self),
						inChild ? G_OBJECT_TYPE_NAME(inChild) : "<nil>",
						inDirection);
	return(currentChild);
}


/* IMPLEMENTATION: Interface XfdashboardFocusable */

/* Determine if actor can get the focus */
static gboolean _xfdashboard_applications_view_focusable_can_focus(XfdashboardFocusable *inFocusable)
{
	XfdashboardApplicationsView			*self;
	XfdashboardFocusableInterface		*selfIface;
	XfdashboardFocusableInterface		*parentIface;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(inFocusable), FALSE);

	self=XFDASHBOARD_APPLICATIONS_VIEW(inFocusable);

	/* Call parent class interface function */
	selfIface=XFDASHBOARD_FOCUSABLE_GET_IFACE(inFocusable);
	parentIface=g_type_interface_peek_parent(selfIface);

	if(parentIface && parentIface->can_focus)
	{
		if(!parentIface->can_focus(inFocusable)) return(FALSE);
	}

	/* If this view is not enabled, it is not focusable */
	if(!xfdashboard_view_get_enabled(XFDASHBOARD_VIEW(self))) return(FALSE);

	/* If we get here this actor can be focused */
	return(TRUE);
}

/* Determine if this actor supports selection */
static gboolean _xfdashboard_applications_view_focusable_supports_selection(XfdashboardFocusable *inFocusable)
{
	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(inFocusable), FALSE);

	/* This actor supports selection */
	return(TRUE);
}

/* Get current selection */
static GtkWidget* _xfdashboard_applications_view_focusable_get_selection(XfdashboardFocusable *inFocusable)
{
	XfdashboardApplicationsView				*self;
	XfdashboardApplicationsViewPrivate		*priv;
	GtkWidget								*selection;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), NULL);
	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(inFocusable), NULL);

	self=XFDASHBOARD_APPLICATIONS_VIEW(inFocusable);
	priv=self->priv;

	/* Get current selection */
	selection=xfdashboard_selection_controller_get_selection(priv->selectionController);

	/* Return current selection */
	return(selection);
}

/* Set new selection */
static gboolean _xfdashboard_applications_view_focusable_set_selection(XfdashboardFocusable *inFocusable,
																		GtkWidget *inSelection)
{
	XfdashboardApplicationsView				*self;
	XfdashboardApplicationsViewPrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(inFocusable), FALSE);
	g_return_val_if_fail(!inSelection || GTK_IS_WIDGET(inSelection), FALSE);

	self=XFDASHBOARD_APPLICATIONS_VIEW(inFocusable);
	priv=self->priv;

	/* Check that selection is a child of this actor */
	if(inSelection &&
		!xfdashboard_actor_contains_child(XFDASHBOARD_ACTOR(self), inSelection))
	{
		g_warning("%s is not a child of %s and cannot be selected",
					G_OBJECT_TYPE_NAME(inSelection),
					G_OBJECT_TYPE_NAME(self));

		return(FALSE);
	}

	/* Set new selection */
	xfdashboard_selection_controller_set_selection(priv->selectionController, inSelection);

	/* Ensure selection is visible if we have any selection */
	if(inSelection &&
		xfdashboard_view_need_scroll_for_child(XFDASHBOARD_VIEW(self), inSelection, NULL, NULL))
	{
		xfdashboard_view_child_ensure_visible(XFDASHBOARD_VIEW(self), inSelection);
	}

	/* New selection was set successfully */
	return(TRUE);
}

/* Find requested selection target depending of current selection */
static GtkWidget* _xfdashboard_applications_view_focusable_find_selection(XfdashboardFocusable *inFocusable,
																			GtkWidget *inSelection,
																			XfdashboardSelectionTarget inDirection)
{
	XfdashboardApplicationsView				*self;
	GtkWidget								*selection;
	GtkWidget								*newSelection;
	gchar									*valueName;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), NULL);
	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(inFocusable), NULL);
	g_return_val_if_fail(!inSelection || GTK_IS_WIDGET(inSelection), NULL);
	g_return_val_if_fail(inDirection>=0 && inDirection<=XFDASHBOARD_SELECTION_TARGET_NEXT, NULL);

	self=XFDASHBOARD_APPLICATIONS_VIEW(inFocusable);
	selection=inSelection;
	newSelection=NULL;

	/* If there is nothing selected, select first actor and return */
	if(!inSelection)
	{
		newSelection=gtk_widget_get_first_child(GTK_WIDGET(self));

		valueName=xfdashboard_get_enum_value_name(XFDASHBOARD_TYPE_SELECTION_TARGET, inDirection);
		XFDASHBOARD_DEBUG(self, ACTOR,
							"No selection at %s, so select first child %s for direction %s",
							G_OBJECT_TYPE_NAME(self),
							newSelection ? G_OBJECT_TYPE_NAME(newSelection) : "<nil>",
							valueName);
		g_free(valueName);

		return(newSelection);
	}

	/* Check that selection is a child of this actor otherwise return NULL */
	if(!xfdashboard_actor_contains_child(XFDASHBOARD_ACTOR(self), inSelection))
	{
		GtkWidget							*parent;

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
		case XFDASHBOARD_SELECTION_TARGET_RIGHT:
		case XFDASHBOARD_SELECTION_TARGET_UP:
		case XFDASHBOARD_SELECTION_TARGET_DOWN:
		case XFDASHBOARD_SELECTION_TARGET_PAGE_LEFT:
		case XFDASHBOARD_SELECTION_TARGET_PAGE_RIGHT:
		case XFDASHBOARD_SELECTION_TARGET_PAGE_UP:
		case XFDASHBOARD_SELECTION_TARGET_PAGE_DOWN:
			newSelection=xfdashboard_view_modable_find_child(XFDASHBOARD_VIEW_MODABLE(self), inSelection, inDirection);
			break;

		case XFDASHBOARD_SELECTION_TARGET_FIRST:
			newSelection=gtk_widget_get_first_child(GTK_WIDGET(self));
			break;

		case XFDASHBOARD_SELECTION_TARGET_LAST:
			newSelection=gtk_widget_get_last_child(GTK_WIDGET(self));
			break;

		case XFDASHBOARD_SELECTION_TARGET_NEXT:
			newSelection=gtk_widget_get_next_sibling(inSelection);
			if(!newSelection) newSelection=gtk_widget_get_prev_sibling(inSelection);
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
static gboolean _xfdashboard_applications_view_focusable_activate_selection(XfdashboardFocusable *inFocusable,
																			GtkWidget *inSelection)
{
	XfdashboardApplicationsView				*self;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(inFocusable), FALSE);
	g_return_val_if_fail(GTK_IS_WIDGET(inSelection), FALSE);

	self=XFDASHBOARD_APPLICATIONS_VIEW(inFocusable);

	/* Check that selection is a child of this actor */
	if(!xfdashboard_actor_contains_child(XFDASHBOARD_ACTOR(self), inSelection))
	{
		GtkWidget							*parent;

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
void _xfdashboard_applications_view_focusable_iface_init(XfdashboardFocusableInterface *iface)
{
	iface->can_focus=_xfdashboard_applications_view_focusable_can_focus;

	iface->supports_selection=_xfdashboard_applications_view_focusable_supports_selection;
	iface->get_selection=_xfdashboard_applications_view_focusable_get_selection;
	iface->set_selection=_xfdashboard_applications_view_focusable_set_selection;
	iface->find_selection=_xfdashboard_applications_view_focusable_find_selection;
	iface->activate_selection=_xfdashboard_applications_view_focusable_activate_selection;
}


/* IMPLEMENTATION: Interface XfdashboardViewModable */

/* The active view mode changed */
static void _xfdashboard_applications_view_view_modable_view_mode_changed(XfdashboardViewModable *inViewModable,
																			XfdashboardViewMode *inOldViewMode)
{
	XfdashboardApplicationsView				*self;
	XfdashboardApplicationsViewPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_FOCUSABLE(inViewModable));
	g_return_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(inViewModable));

	self=XFDASHBOARD_APPLICATIONS_VIEW(inViewModable);
	priv=self->priv;

	/* Update children by filtering as the view mode has changed */
	if(priv->inAllAppsMenu) _xfdashboard_applications_view_on_all_applications_menu_clicked(self, NULL);
		else _xfdashboard_applications_view_on_filter_changed(self, NULL);
}

/* Interface initialization
 * Set up default functions
 */
void _xfdashboard_applications_view_view_modable_iface_init(XfdashboardViewModableInterface *iface)
{
	iface->view_mode_changed=_xfdashboard_applications_view_view_modable_view_mode_changed;
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_applications_view_dispose(GObject *inObject)
{
	XfdashboardApplicationsView			*self=XFDASHBOARD_APPLICATIONS_VIEW(inObject);
	XfdashboardApplicationsViewPrivate	*priv=self->priv;

	/* Unset current active view mode */
	xfdashboard_view_modable_set_active_view_mode(XFDASHBOARD_VIEW_MODABLE(self), NULL);

	/* Release allocated resources */
	if(priv->selectionController)
	{
		g_object_unref(priv->selectionController);
		priv->selectionController=NULL;
	}

	if(priv->layout)
	{
		priv->layout=NULL;
	}

	if(priv->settingsShowAllAppsMenuBinding)
	{
		g_object_unref(priv->settingsShowAllAppsMenuBinding);
		priv->settingsShowAllAppsMenuBinding=NULL;
	}

	if(priv->appsModel)
	{
		g_object_unref(priv->appsModel);
		priv->appsModel=NULL;
	}

	if(priv->parentMenuIcon)
	{
		xfdashboard_image_info_unref(priv->parentMenuIcon);
		priv->parentMenuIcon=NULL;
	}

	if(priv->formatTitleDescription)
	{
		g_free(priv->formatTitleDescription);
		priv->formatTitleDescription=NULL;
	}

	if(priv->formatTitleOnly)
	{
		g_free(priv->formatTitleOnly);
		priv->formatTitleOnly=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_applications_view_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_applications_view_set_property(GObject *inObject,
														guint inPropID,
														const GValue *inValue,
														GParamSpec *inSpec)
{
	XfdashboardApplicationsView				*self;

	self=XFDASHBOARD_APPLICATIONS_VIEW(inObject);

	switch(inPropID)
	{
		case PROP_SPACING:
			xfdashboard_applications_view_set_spacing(self, g_value_get_int(inValue));
			break;

		case PROP_PARENT_MENU_ICON:
			xfdashboard_applications_view_set_parent_menu_icon(self, xfdashboard_value_get_image_info(inValue));
			break;

		case PROP_FORMAT_TITLE_ONLY:
			xfdashboard_applications_view_set_format_title_only(self, g_value_get_string(inValue));
			break;

		case PROP_FORMAT_TITLE_DESCRIPTION:
			xfdashboard_applications_view_set_format_title_description(self, g_value_get_string(inValue));
			break;

		case PROP_SHOW_ALL_APPS:
			xfdashboard_applications_view_set_show_all_apps(self, g_value_get_boolean(inValue));
			break;

		/* Overriden properties of interface: XfdashboardViewModable */
		case PROP_ACTIVE_VIEW_MODE:
			xfdashboard_view_modable_set_active_view_mode(XFDASHBOARD_VIEW_MODABLE(self), g_value_get_object(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_applications_view_get_property(GObject *inObject,
														guint inPropID,
														GValue *outValue,
														GParamSpec *inSpec)
{
	XfdashboardApplicationsView				*self;
	XfdashboardApplicationsViewPrivate		*priv;

	self=XFDASHBOARD_APPLICATIONS_VIEW(inObject);
	priv=self->priv;

	switch(inPropID)
	{
		case PROP_SPACING:
			g_value_set_int(outValue, priv->spacing);
			break;

		case PROP_PARENT_MENU_ICON:
			xfdashboard_value_set_image_info(outValue, priv->parentMenuIcon);
			break;

		case PROP_FORMAT_TITLE_ONLY:
			g_value_set_string(outValue, priv->formatTitleOnly);
			break;

		case PROP_FORMAT_TITLE_DESCRIPTION:
			g_value_set_string(outValue, priv->formatTitleDescription);
			break;

		case PROP_SHOW_ALL_APPS:
			g_value_set_boolean(outValue, priv->showAllAppsMenu);
			break;

		/* Overriden properties of interface: XfdashboardViewModable */
		case PROP_ACTIVE_VIEW_MODE:
			g_value_set_object(outValue, xfdashboard_view_modable_get_active_view_mode(XFDASHBOARD_VIEW_MODABLE(self)));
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
static void xfdashboard_applications_view_class_init(XfdashboardApplicationsViewClass *klass)
{
	GObjectClass						*gobjectClass=G_OBJECT_CLASS(klass);
	XfdashboardViewModableInterface		*viewModableIface;

	/* Get interface class of XfdashboardViewModable */
	viewModableIface=g_type_default_interface_ref(XFDASHBOARD_TYPE_VIEW_MODABLE);

	/* Override functions */
	gobjectClass->dispose=_xfdashboard_applications_view_dispose;
	gobjectClass->set_property=_xfdashboard_applications_view_set_property;
	gobjectClass->get_property=_xfdashboard_applications_view_get_property;

	/* Define properties */
	/**
	 * XfdashboardApplicationsView:spacing:
	 *
	 * The space in pixels between the children layouted by this view.
	 */
	XfdashboardApplicationsViewProperties[PROP_SPACING]=
		g_param_spec_int("spacing",
							"Spacing",
							"Spacing between each child in view",
							0, G_MAXINT,
							0,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	* XfdashboardApplicationsView:parent-menu-icon:
	*
	* The image info used for menu entries to go back to parent menu.
	*/
	XfdashboardApplicationsViewProperties[PROP_PARENT_MENU_ICON]=
		xfdashboard_param_spec_image_info("parent-menu-icon",
											"Parent menu icon",
											"The image info for entries to go back to parent menu",
											G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	* XfdashboardApplicationsView:format-title-only:
	*
	* The markup format string used when only to show the title of menu items
	* only.
	*/
	XfdashboardApplicationsViewProperties[PROP_FORMAT_TITLE_ONLY]=
		g_param_spec_string("format-title-only",
								"Format title only",
								"Format string used when only title to display",
								NULL,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	* XfdashboardApplicationsView:format-title-description:
	*
	* The markup format string used when to show the title and the description
	* at menu items.
	*/
	XfdashboardApplicationsViewProperties[PROP_FORMAT_TITLE_DESCRIPTION]=
		g_param_spec_string("format-title-description",
								"Format title and description",
								"Format string used when title and description to display. First argument is title and second one is description.",
								NULL,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	* XfdashboardApplicationsView:show-all-app:
	*
	* Whether to show a menu for all installed applications at root menu.
	*/
	XfdashboardApplicationsViewProperties[PROP_SHOW_ALL_APPS]=
		g_param_spec_boolean("show-all-apps",
								"Show all applications",
								"Whether to show a menu for all installed applications at root menu",
								FALSE,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardApplicationsView:active-view-mode:
	 *
	 * The current active view mode of type #XfdashnoardViewMode
	 */
	XfdashboardApplicationsViewProperties[PROP_ACTIVE_VIEW_MODE]=
		g_param_spec_override("active-view-mode",
								g_object_interface_find_property(viewModableIface, "active-view-mode"));

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardApplicationsViewProperties);

	/* Define stylable properties */
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardApplicationsViewProperties[PROP_SPACING]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardApplicationsViewProperties[PROP_PARENT_MENU_ICON]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardApplicationsViewProperties[PROP_FORMAT_TITLE_ONLY]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardApplicationsViewProperties[PROP_FORMAT_TITLE_DESCRIPTION]);

	/* Release allocated resources */
	g_type_default_interface_unref(viewModableIface);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_applications_view_init(XfdashboardApplicationsView *self)
{
	XfdashboardApplicationsViewPrivate	*priv;
	XfdashboardImageInfo				*imageInfo;
	XfdashboardCore						*core;
	XfdashboardSettings					*settings;
	XfdashboardViewMode					*viewMode;

	self->priv=priv=xfdashboard_applications_view_get_instance_private(self);

	/* Set up default values */
	priv->appsModel=XFDASHBOARD_APPLICATIONS_MENU_MODEL(xfdashboard_applications_menu_model_new());
	priv->currentRootMenuElement=NULL;
	priv->inAllAppsMenu=FALSE;
	priv->spacing=0;
	priv->parentMenuIcon=NULL;
	priv->formatTitleOnly=g_strdup("%s");
	priv->formatTitleDescription=g_strdup("%s\n%s");
	priv->selectionController=xfdashboard_selection_controller_new(XFDASHBOARD_FOCUSABLE(self));
	priv->showAllAppsMenu=FALSE;
	priv->settingsShowAllAppsMenuBinding=NULL;

	/* Set up view */
	imageInfo=xfdashboard_image_info_new_from_icon_name("go-home");

	xfdashboard_view_set_name(XFDASHBOARD_VIEW(self), _("Applications"));
	xfdashboard_view_set_icon(XFDASHBOARD_VIEW(self), imageInfo);
	xfdashboard_view_set_view_fit_mode(XFDASHBOARD_VIEW(self), XFDASHBOARD_VIEW_FIT_MODE_HORIZONTAL);

	xfdashboard_image_info_unref(imageInfo);

	/* Initialize default view modes and activate the default one */
	viewMode=xfdashboard_view_modable_add_view_mode(XFDASHBOARD_VIEW_MODABLE(self),
													"list",
													_("List"),
													NULL);
	g_signal_connect_swapped(viewMode, "activate", G_CALLBACK(_xfdashboard_applications_view_list_view_mode_activate), self);
	g_signal_connect_swapped(viewMode, "deactivate", G_CALLBACK(_xfdashboard_applications_view_list_view_mode_deactivate), self);
	g_signal_connect_swapped(viewMode, "layout-changed", G_CALLBACK(_xfdashboard_applications_view_list_view_mode_layout_changed), self);
	g_signal_connect_swapped(viewMode, "create-child", G_CALLBACK(_xfdashboard_applications_view_list_view_mode_create_child), self);
	g_signal_connect_swapped(viewMode, "find-child", G_CALLBACK(_xfdashboard_applications_view_list_view_mode_find_child), self);

	xfdashboard_view_modable_set_active_view_mode(XFDASHBOARD_VIEW_MODABLE(self), viewMode);

	viewMode=xfdashboard_view_modable_add_view_mode(XFDASHBOARD_VIEW_MODABLE(self),
													"icon",
													_("Icon"),
													NULL);
	g_signal_connect_swapped(viewMode, "activate", G_CALLBACK(_xfdashboard_applications_view_icon_view_mode_activate), self);
	g_signal_connect_swapped(viewMode, "deactivate", G_CALLBACK(_xfdashboard_applications_view_icon_view_mode_deactivate), self);
	g_signal_connect_swapped(viewMode, "layout-changed", G_CALLBACK(_xfdashboard_applications_view_icon_view_mode_layout_changed), self);
	g_signal_connect_swapped(viewMode, "create-child", G_CALLBACK(_xfdashboard_applications_view_icon_view_mode_create_child), self);
	g_signal_connect_swapped(viewMode, "find-child", G_CALLBACK(_xfdashboard_applications_view_icon_view_mode_find_child), self);

	/* Connect signals */
	g_signal_connect_swapped(priv->appsModel, "filter-changed", G_CALLBACK(_xfdashboard_applications_view_on_filter_changed), self);
	g_signal_connect_swapped(priv->appsModel, "loaded", G_CALLBACK(_xfdashboard_applications_view_on_model_loaded), self);

	/* Connect signal to core */
	core=xfdashboard_core_get_default();
	g_signal_connect_swapped(core, "resume", G_CALLBACK(_xfdashboard_applications_view_on_application_resume), self);

	/* Bind to settings to react on changes */
	settings=xfdashboard_core_get_settings();
	priv->settingsShowAllAppsMenuBinding=
		g_object_bind_property(settings,
								"show-all-applications",
								self,
								"show-all-apps",
								G_BINDING_SYNC_CREATE);
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_applications_view_get_spacing:
 * @self: A #XfdashboardApplicationsView
 *
 * Determines the space between the children layouted by @self.
 *
 * Returns: The space between children
 */
gint xfdashboard_applications_view_get_spacing(XfdashboardApplicationsView *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(self), 0);

	return(self->priv->spacing);
}

/**
 * xfdashboard_applications_view_set_spacing:
 * @self: A #XfdashboardApplicationsView
 * @inSpacing: The spacing to apply between children
 *
 * Sets how much spacing as provided at @inSpacing to put between the children
 * layouted by @self.
 */
void xfdashboard_applications_view_set_spacing(XfdashboardApplicationsView *self, const gint inSpacing)
{
	XfdashboardApplicationsViewPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(self));
	g_return_if_fail(inSpacing>=0);

	priv=self->priv;

	/* Set value if changed */
	if(priv->spacing!=inSpacing)
	{
		/* Set value */
		priv->spacing=inSpacing;

		/* Update layout of view mode */
		xfdashboard_view_modable_layout_changed(XFDASHBOARD_VIEW_MODABLE(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardApplicationsViewProperties[PROP_SPACING]);
	}
}

/**
 * xfdashboard_applications_view_get_parent_menu_icon:
 * @self: A #XfdashboardApplicationsView
 *
 * Gets image info used at menu entries to go back to parent menu at @self.
 *
 * Returns: (nullable): The image info of type #XfdashboardImageInfo or %NULL
 *   if no icon should be set.
 */
XfdashboardImageInfo* xfdashboard_applications_view_get_parent_menu_icon(XfdashboardApplicationsView *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(self), NULL);

	return(self->priv->parentMenuIcon);
}

/**
 * xfdashboard_applications_view_set_parent_menu_icon:
 * @self: A #XfdashboardLabel
 * @inImageInfo: A #XfdashboardImageInfo
 *
 * Sets the icon used at menu entries to go back to parent menu at @self from
 * image info at @inImageInfo.
 *
 * If @inImageInfo is %NULL or its type is %XFDASHBOARD_IMAGE_INFO_TYPE_NONE,
 * this icon will be cleared and no icon will be displayed.
 */
void xfdashboard_applications_view_set_parent_menu_icon(XfdashboardApplicationsView *self, XfdashboardImageInfo *inIcon)
{
	XfdashboardApplicationsViewPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(self));

	priv=self->priv;

	/* Set value if changed */
	if(!xfdashboard_image_info_equal(priv->parentMenuIcon, inIcon))
	{
		/* Set value */
		if(priv->parentMenuIcon)
		{
			xfdashboard_image_info_unref(priv->parentMenuIcon);
			priv->parentMenuIcon=NULL;
		}

		if(inIcon)
		{
			priv->parentMenuIcon=xfdashboard_image_info_ref(inIcon);
		}

		/* Update children by filtering the parent menu icon has changed */
		if(priv->inAllAppsMenu) _xfdashboard_applications_view_on_all_applications_menu_clicked(self, NULL);
			else _xfdashboard_applications_view_on_filter_changed(self, NULL);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardApplicationsViewProperties[PROP_PARENT_MENU_ICON]);
	}
}

/**
 * xfdashboard_applications_view_get_format_title_only:
 * @self: A #XfdashboardApplicationsView
 *
 * Returns the markup format sring used at menu items at @self if only the title
 * should be displayed.
 *
 * Returns: (transfer none): The markup format string
 */
const gchar* xfdashboard_applications_view_get_format_title_only(XfdashboardApplicationsView *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(self), NULL);

	return(self->priv->formatTitleOnly);
}

/**
 * xfdashboard_applications_view_set_format_title_only:
 * @self: A #XfdashboardApplicationsView
 * @inFormat: A markup format string
 *
 * Sets the markup format sring used at menu items of @self if only the title
 * should be displayed.
 */
void xfdashboard_applications_view_set_format_title_only(XfdashboardApplicationsView *self, const gchar *inFormat)
{
	XfdashboardApplicationsViewPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(self));
	g_return_if_fail(inFormat);

	priv=self->priv;

	/* Set value if changed */
	if(g_strcmp0(priv->formatTitleOnly, inFormat)!=0)
	{
		/* Set value */
		if(priv->formatTitleOnly) g_free(priv->formatTitleOnly);
		priv->formatTitleOnly=g_strdup(inFormat);

		/* Update layout of view mode */
		xfdashboard_view_modable_layout_changed(XFDASHBOARD_VIEW_MODABLE(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardApplicationsViewProperties[PROP_FORMAT_TITLE_ONLY]);
	}
}


/**
 * xfdashboard_applications_view_get_format_title_description:
 * @self: A #XfdashboardApplicationsView
 *
 * Returns the markup format sring used at menu items at @self if the title and
 * the description should be displayed.
 *
 * Returns: (transfer none): The markup format string
 */
const gchar* xfdashboard_applications_view_get_format_title_description(XfdashboardApplicationsView *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(self), NULL);

	return(self->priv->formatTitleDescription);
}

/**
 * xfdashboard_applications_view_set_format_title_description:
 * @self: A #XfdashboardApplicationsView
 * @inFormat: A markup format string
 *
 * Sets the markup format sring used at menu items of @self if the title and the
 * description should be displayed.
 */
void xfdashboard_applications_view_set_format_title_description(XfdashboardApplicationsView *self, const gchar *inFormat)
{
	XfdashboardApplicationsViewPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(self));
	g_return_if_fail(inFormat);

	priv=self->priv;

	/* Set value if changed */
	if(g_strcmp0(priv->formatTitleDescription, inFormat)!=0)
	{
		/* Set value */
		if(priv->formatTitleDescription) g_free(priv->formatTitleDescription);
		priv->formatTitleDescription=g_strdup(inFormat);

		/* Update layout of view mode */
		xfdashboard_view_modable_layout_changed(XFDASHBOARD_VIEW_MODABLE(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardApplicationsViewProperties[PROP_FORMAT_TITLE_DESCRIPTION]);
	}
}

/**
 * xfdashboard_applications_view_get_show_all_apps:
 * @self: A #XfdashboardApplicationsView
 *
 * Returns whether to show a menu for all installed applications at root menu
 * of @self.
 *
 * Returns: %TRUE if such a menu item should be inserted, otherwise %FALSE
 */
gboolean xfdashboard_applications_view_get_show_all_apps(XfdashboardApplicationsView *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(self), FALSE);

	return(self->priv->showAllAppsMenu);
}

/**
 * xfdashboard_applications_view_set_show_all_apps:
 * @self: A #XfdashboardApplicationsView
 * @inShowAllApps: %TRUE to insert a "show all apps" menu item, otherwise %FALSE
 *
 * Sets whether a menu item to show a menu with all installed applications
 * should be inserted at root menu of @self. If %TRUE is passed at
 * @inShowAllApps, this menu item will be inserted at first position. If %FALSE
 * is passed this menu item will not be inserted.
 */
void xfdashboard_applications_view_set_show_all_apps(XfdashboardApplicationsView *self, gboolean inShowAllApps)
{
	XfdashboardApplicationsViewPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(self));

	priv=self->priv;

	/* Set value if changed */
	if(priv->showAllAppsMenu!=inShowAllApps)
	{
		/* Set value */
		priv->showAllAppsMenu=inShowAllApps;

		/* Update view if currently at root menu */
		if(!priv->currentRootMenuElement ||
			!garcon_menu_get_parent(GARCON_MENU(priv->currentRootMenuElement)))
		{
			_xfdashboard_applications_view_on_filter_changed(self, NULL);
		}

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardApplicationsViewProperties[PROP_SHOW_ALL_APPS]);
	}
}
