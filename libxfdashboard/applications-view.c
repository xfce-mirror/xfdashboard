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

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/applications-view.h>

#include <glib/gi18n-lib.h>
#include <gtk/gtk.h>

#include <libxfdashboard/application-button.h>
#include <libxfdashboard/applications-menu-model.h>
#include <libxfdashboard/click-action.h>
#include <libxfdashboard/core.h>
#include <libxfdashboard/desktop-app-info.h>
#include <libxfdashboard/enums.h>
#include <libxfdashboard/flow-layout.h>
#include <libxfdashboard/model.h>
#include <libxfdashboard/utils.h>
// TODO: #include <libxfdashboard/types.h>
// TODO: #include <libxfdashboard/drag-action.h>
// TODO: #include <libxfdashboard/stylable.h>
// TODO: #include <libxfdashboard/focusable.h>
// TODO: #include <libxfdashboard/focus-manager.h>
// TODO: #include <libxfdashboard/dynamic-table-layout.h>
// TODO: #include <libxfdashboard/utils.h>
// TODO: #include <libxfdashboard/application-database.h>
// TODO: #include <libxfdashboard/popup-menu.h>
// TODO: #include <libxfdashboard/popup-menu-item-button.h>
// TODO: #include <libxfdashboard/popup-menu-item-separator.h>
// TODO: #include <libxfdashboard/application-tracker.h>
// TODO: #include <libxfdashboard/compat.h>
// TODO: #include <libxfdashboard/debug.h>


/* Forward declarations */
static void _xfdashboard_applications_view_on_item_clicked(XfdashboardApplicationsView *self, gpointer inUserData);


/* Define this class in GObject system */
// TODO: static void _xfdashboard_applications_view_focusable_iface_init(XfdashboardFocusableInterface *iface);

struct _XfdashboardApplicationsViewPrivate
{
	/* Properties related */
	XfdashboardViewMode					viewMode;
	gint								spacing;
	XfdashboardImageInfo				*parentMenuIcon;
	gchar								*formatTitleOnly;
	gchar								*formatTitleDescription;

	/* Instance related */
	GtkLayoutManager					*layout;
	XfdashboardApplicationsMenuModel	*appsModel;
	GarconMenuElement					*currentRootMenuElement;

	gpointer							selectedItem;

	gboolean							showAllAppsMenu;
	GBinding							*settingsShowAllAppsMenuBinding;
};

G_DEFINE_TYPE_WITH_CODE(XfdashboardApplicationsView,
						xfdashboard_applications_view,
						XFDASHBOARD_TYPE_VIEW,
						G_ADD_PRIVATE(XfdashboardApplicationsView))
						// TODO: G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_FOCUSABLE, _xfdashboard_applications_view_focusable_iface_init))

/* Properties */
enum
{
	PROP_0,

	PROP_VIEW_MODE,
	PROP_SPACING,

	PROP_PARENT_MENU_ICON,
	PROP_FORMAT_TITLE_ONLY,
	PROP_FORMAT_TITLE_DESCRIPTION,

	PROP_SHOW_ALL_APPS,

	PROP_LAST
};

static GParamSpec* XfdashboardApplicationsViewProperties[PROP_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */
#define ALL_APPLICATIONS_MENU_ICON		"applications-other"

/* Set up child actor for current view mode */
static void _xfdashboard_applications_view_setup_widget_for_view_mode(XfdashboardApplicationsView *self, GtkWidget *inWidget)
{
	XfdashboardApplicationsViewPrivate	*priv;
	const gchar							*addClass;
	const gchar							*removeClass;
	GtkAlign							halign;
	GtkAlign							valign;
	gboolean							hexpand;
	gboolean							vexpand;

	g_return_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(self));
	g_return_if_fail(GTK_IS_WIDGET(inWidget));

	priv=self->priv;

	/* In list mode just fill all available space in direction of orientation
	 * (and that is a fixed value of "vertical") and align to top-left corner.
	 */
	if(priv->viewMode==XFDASHBOARD_VIEW_MODE_LIST)
	{
		/* Set up widget properties */
		hexpand=TRUE;
		vexpand=FALSE;
		halign=GTK_ALIGN_FILL;
		valign=GTK_ALIGN_FILL;

		/* Set up widget style classes */
		addClass="view-mode-list";
		removeClass="view-mode-icon";
	}
		/* In icon mode do not fill all available space and align to top-center
		 * corner or middle-left corner depending on request mode of actor.
		 */
		else
		{
			/* Set up widget properties */
			hexpand=vexpand=FALSE;
			if(gtk_widget_get_request_mode(inWidget)==GTK_SIZE_REQUEST_HEIGHT_FOR_WIDTH)
			{
				halign=GTK_ALIGN_CENTER;
				valign=GTK_ALIGN_START;
			}
				else
				{
					halign=GTK_ALIGN_START;
					valign=GTK_ALIGN_CENTER;
				}

			/* Set up widget style classes */
			removeClass="view-mode-list";
			addClass="view-mode-icon";
		}

	/* Set widget properties */
	gtk_widget_set_halign(inWidget, halign);
	gtk_widget_set_valign(inWidget, valign);
	gtk_widget_set_hexpand(inWidget, hexpand);
	gtk_widget_set_vexpand(inWidget, vexpand);

	/* Set classes of widget */
	if(XFDASHBOARD_IS_STYLABLE(inWidget))
	{
		xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(inWidget), addClass);
		xfdashboard_stylable_remove_class(XFDASHBOARD_STYLABLE(inWidget), removeClass);
	}
		else
		{
			gtk_widget_add_css_class(GTK_WIDGET(inWidget), addClass);
			gtk_widget_remove_css_class(GTK_WIDGET(inWidget), removeClass);
		}
}

/* Drag of an menu item begins */
// TODO: static void _xfdashboard_applications_view_on_drag_begin(XfdashboardDragAction *inAction,
															// TODO: GtkWidget *inWidget,
															// TODO: gint inStageX,
															// TODO: gint inStageY,
															// TODO: gpointer inUserData)
// TODO: {
	// TODO: GAppInfo							*appInfo;
	// TODO: GtkWidget							*dragHandle;
	// TODO: XfdashboardStage					*stage;
	// TODO: GtkWidget							*container;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inAction));
	// TODO: g_return_if_fail(XFDASHBOARD_IS_APPLICATION_BUTTON(inWidget));
	// TODO: g_return_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(inUserData));

	// TODO: /* Prevent signal "clicked" from being emitted on dragged icon */
	// TODO: g_signal_handlers_block_by_func(inWidget, _xfdashboard_applications_view_on_item_clicked, inUserData);

	// TODO: /* Get stage and its container */
	// TODO: stage=xfdashboard_core_get_stage(NULL);
	// TODO: container=gtk_bin_get_child(GTK_BIN(stage));

	// TODO: /* Create a application icon for drag handle */
	// TODO: appInfo=xfdashboard_application_button_get_app_info(XFDASHBOARD_APPLICATION_BUTTON(inWidget));

	// TODO: dragHandle=xfdashboard_application_button_new_from_app_info(appInfo);
	// TODO: xfdashboard_label_set_icon_size(XFDASHBOARD_LABEL(dragHandle), priv->normalIconSize);
	// TODO: xfdashboard_label_set_sync_icon_size(XFDASHBOARD_LABEL(dragHandle), FALSE);
	// TODO: xfdashboard_label_set_style(XFDASHBOARD_LABEL(dragHandle), XFDASHBOARD_LABEL_STYLE_ICON);
	// TODO: xfdashboard_container_add(XFDASHBOARD_CONTAINER(container), dragHandle);

	// TODO: xfdashboard_drag_action_set_drag_handle(inAction, dragHandle);
// TODO: }

/* Drag of an menu item ends */
// TODO: static void _xfdashboard_applications_view_on_drag_end(XfdashboardDragAction *inAction,
														// TODO: GtkWidget *inWidget,
														// TODO: gint inEndX,
														// TODO: gint inEndY,
														// TODO: gpointer inUserData)
// TODO: {
	// TODO: GtkWidget							*dragHandle;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inAction));
	// TODO: g_return_if_fail(XFDASHBOARD_IS_APPLICATION_BUTTON(inWidget));
	// TODO: g_return_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(inUserData));

	// TODO: /* Destroy clone of application icon used as drag handle */
	// TODO: dragHandle=xfdashboard_drag_action_get_drag_handle(inAction);
	// TODO: if(dragHandle) gtk_widget_destroy(dragHandle);

	// TODO: /* Allow signal "clicked" from being emitted again */
	// TODO: g_signal_handlers_unblock_by_func(inWidget, _xfdashboard_applications_view_on_item_clicked, inUserData);
// TODO: }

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
	// TODO: xfdashboard_view_scroll_to(XFDASHBOARD_VIEW(self), -1, 0);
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
		// TODO: xfdashboard_view_scroll_to(XFDASHBOARD_VIEW(self), -1, 0);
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
// TODO: static void _xfdashboard_applications_view_on_popup_menu_item_launch(XfdashboardPopupMenuItem *inMenuItem,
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

				// TODO: /* Quit application */
				// TODO: xfdashboard_core_quit(NULL);
			// TODO: }

		// TODO: /* Release allocated resources */
		// TODO: g_object_unref(context);
	// TODO: }

	// TODO: /* Release allocated resources */
	// TODO: g_object_unref(appTracker);
	// TODO: g_object_unref(gicon);
// TODO: }

/* A right-click might have happened on an application icon */
// TODO: static void _xfdashboard_applications_view_on_popup_menu(XfdashboardApplicationsView *self,
															// TODO: ClutterActor *inActor,
															// TODO: gpointer inUserData)
// TODO: {
	// TODO: XfdashboardApplicationButton				*button;
	// TODO: XfdashboardClickAction						*action;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(self));
	// TODO: g_return_if_fail(XFDASHBOARD_IS_APPLICATION_BUTTON(inActor));
	// TODO: g_return_if_fail(XFDASHBOARD_IS_CLICK_ACTION(inUserData));

	// TODO: button=XFDASHBOARD_APPLICATION_BUTTON(inActor);
	// TODO: action=XFDASHBOARD_CLICK_ACTION(inUserData);

	// TODO: /* Check if right button was used when the application button was clicked */
	// TODO: if(xfdashboard_click_action_get_button(action)==XFDASHBOARD_CLICK_ACTION_RIGHT_BUTTON)
	// TODO: {
		// TODO: ClutterActor							*popup;
		// TODO: ClutterActor							*menuItem;
		// TODO: GAppInfo								*appInfo;
		// TODO: XfdashboardApplicationTracker			*appTracker;

		// TODO: /* Get app info for application button as it is needed most the time */
		// TODO: appInfo=xfdashboard_application_button_get_app_info(button);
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
		// TODO: if(xfdashboard_application_button_add_popup_menu_items_for_windows(button, XFDASHBOARD_POPUP_MENU(popup))>0)
		// TODO: {
			// TODO: /* Add a separator to split windows from other actions in pop-up menu */
			// TODO: menuItem=xfdashboard_popup_menu_item_separator_new();
			// TODO: clutter_actor_set_x_expand(menuItem, TRUE);
			// TODO: xfdashboard_popup_menu_add_item(XFDASHBOARD_POPUP_MENU(popup), XFDASHBOARD_POPUP_MENU_ITEM(menuItem));
		// TODO: }

		// TODO: /* Add menu item to launch application if it is not running */
		// TODO: appTracker=xfdashboard_core_get_application_tracker(NULL);
		// TODO: if(!xfdashboard_application_tracker_is_running_by_app_info(appTracker, appInfo))
		// TODO: {
			// TODO: menuItem=xfdashboard_popup_menu_item_button_new();
			// TODO: xfdashboard_label_set_text(XFDASHBOARD_LABEL(menuItem), _("Launch"));
			// TODO: clutter_actor_set_x_expand(menuItem, TRUE);
			// TODO: xfdashboard_popup_menu_add_item(XFDASHBOARD_POPUP_MENU(popup), XFDASHBOARD_POPUP_MENU_ITEM(menuItem));

			// TODO: g_signal_connect(menuItem,
								// TODO: "activated",
								// TODO: G_CALLBACK(_xfdashboard_applications_view_on_popup_menu_item_launch),
								// TODO: appInfo);
		// TODO: }
		// TODO: g_object_unref(appTracker);

		// TODO: /* Add application actions */
		// TODO: xfdashboard_application_button_add_popup_menu_items_for_actions(button, XFDASHBOARD_POPUP_MENU(popup));

		// TODO: /* Activate pop-up menu */
		// TODO: xfdashboard_popup_menu_activate(XFDASHBOARD_POPUP_MENU(popup));
	// TODO: }
// TODO: }

/* Parent menu of "All applications" was clicked */
static void _xfdashboard_applications_view_on_all_applications_menu_parent_menu_clicked(XfdashboardApplicationsView *self, gpointer inUserData)
{
	XfdashboardApplicationsViewPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(self));

	priv=self->priv;

	/* Go to root menu */
	priv->currentRootMenuElement=NULL;
	xfdashboard_applications_menu_model_filter_by_section(priv->appsModel, NULL);
	// TODO: xfdashboard_view_scroll_to(XFDASHBOARD_VIEW(self), -1, 0);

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
	gchar			*leftValue;
	gchar			*rightValue;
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

	leftValue=g_utf8_strdown(g_app_info_get_name(leftAppInfo), -1);
	rightValue=g_utf8_strdown(g_app_info_get_name(rightAppInfo), -1);
	result=g_strcmp0(leftValue, rightValue);
	g_free(rightValue);
	g_free(leftValue);
	if(result!=0) return(result);

	leftValue=g_utf8_strdown(g_app_info_get_display_name(leftAppInfo), -1);
	rightValue=g_utf8_strdown(g_app_info_get_display_name(rightAppInfo), -1);
	result=g_strcmp0(leftValue, rightValue);
	g_free(rightValue);
	g_free(leftValue);
	if(result!=0) return(result);

	leftValue=g_utf8_strdown(g_app_info_get_description(leftAppInfo), -1);
	rightValue=g_utf8_strdown(g_app_info_get_description(rightAppInfo), -1);
	result=g_strcmp0(leftValue, rightValue);
	g_free(rightValue);
	g_free(leftValue);
	if(result!=0) return(result);

	leftValue=g_utf8_strdown(g_app_info_get_executable(leftAppInfo), -1);
	rightValue=g_utf8_strdown(g_app_info_get_executable(rightAppInfo), -1);
	result=g_strcmp0(leftValue, rightValue);
	g_free(rightValue);
	g_free(leftValue);
	if(result!=0) return(result);

	leftValue=g_utf8_strdown(g_app_info_get_commandline(leftAppInfo), -1);
	rightValue=g_utf8_strdown(g_app_info_get_commandline(rightAppInfo), -1);
	result=g_strcmp0(leftValue, rightValue);
	g_free(rightValue);
	g_free(leftValue);
	if(result!=0) return(result);

	/* If we get here both desktop app infos are equal because all checks passed */
	return(0);
}

static void _xfdashboard_applications_view_on_all_applications_menu_clicked(XfdashboardApplicationsView *self, gpointer inUserData)
{
	XfdashboardApplicationsViewPrivate	*priv;
	GtkWidget							*widget;
	GList								*allApps;
	GList								*iter;
	XfdashboardDesktopAppInfo			*appInfo;
	XfdashboardApplicationDatabase		*appDB;
	// TODO: XfdashboardAction					*clickAction;
	// TODO: XfdashboardAction					*dragAction;
	gchar								*widgetText;

	g_return_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(self));

	priv=self->priv;

	/* Destroy all children */
	// TODO: xfdashboard_focusable_set_selection(XFDASHBOARD_FOCUSABLE(self), NULL);
	xfdashboard_actor_remove_all_children(XFDASHBOARD_ACTOR(self));
	gtk_layout_manager_layout_changed(priv->layout);

	/* Create parent menu item */
	widget=xfdashboard_button_new();

	if(priv->parentMenuIcon)
	{
		xfdashboard_label_set_icon(XFDASHBOARD_LABEL(widget), priv->parentMenuIcon);
		xfdashboard_label_set_style(XFDASHBOARD_LABEL(widget), XFDASHBOARD_LABEL_STYLE_BOTH);
	}

	if(priv->viewMode==XFDASHBOARD_VIEW_MODE_LIST) widgetText=g_markup_printf_escaped(priv->formatTitleDescription, _("Back"), _("Go back to previous menu"));
		else widgetText=g_markup_printf_escaped(priv->formatTitleOnly, _("Back"));
	xfdashboard_label_set_text(XFDASHBOARD_LABEL(widget), widgetText);
	g_free(widgetText);

	/* Add to view and layout */
	_xfdashboard_applications_view_setup_widget_for_view_mode(self, GTK_WIDGET(widget));
	xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), GTK_WIDGET(widget));

	g_signal_connect_swapped(widget,
								"clicked",
								G_CALLBACK(_xfdashboard_applications_view_on_all_applications_menu_parent_menu_clicked),
								self);

	/* Refocus "parent menu" automatically if view has focus */
	// TODO: if(xfdashboard_view_has_focus(XFDASHBOARD_VIEW(self)))
	// TODO: {
		// TODO: xfdashboard_focusable_set_selection(XFDASHBOARD_FOCUSABLE(self), CLUTTER_ACTOR(actor));
	// TODO: }

	/* Create menu items for all installed applications */
	appDB=xfdashboard_core_get_application_database(NULL);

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

		/* Create actor for app info */
		widget=xfdashboard_application_button_new_from_app_info(G_APP_INFO(appInfo));
		if(priv->viewMode==XFDASHBOARD_VIEW_MODE_LIST) xfdashboard_application_button_set_show_description(XFDASHBOARD_APPLICATION_BUTTON(widget), TRUE);
			else xfdashboard_application_button_set_show_description(XFDASHBOARD_APPLICATION_BUTTON(widget), FALSE);
		g_signal_connect_swapped(widget, "clicked", G_CALLBACK(_xfdashboard_applications_view_on_item_clicked), self);

		/* Set up and add pop-up menu click action */
		// TODO: clickAction=xfdashboard_click_action_new();
		// TODO: g_signal_connect_swapped(clickAction, "clicked", G_CALLBACK(_xfdashboard_applications_view_on_popup_menu), self);
		// TODO: xfdashboard_action_set_widget(clickAction, widget);

		/* Add to view and layout */
		_xfdashboard_applications_view_setup_widget_for_view_mode(self, GTK_WIDGET(widget));
		xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), GTK_WIDGET(widget));

		/* Add drag action to actor */
		// TODO: dragAction=xfdashboard_drag_action_new_with_source(GTK_WIDGET(self));
		// TODO: xfdashboard_action_set_widget(dragAction, widget);
		// TODO: g_signal_connect(dragAction, "drag-begin", G_CALLBACK(_xfdashboard_applications_view_on_drag_begin), self);
		// TODO: g_signal_connect(dragAction, "drag-end", G_CALLBACK(_xfdashboard_applications_view_on_drag_end), self);

		/* If no item was selected (i.e. no "parent menu" item) select this one
		 * which is usually the first menu item.
		 */
		// TODO: if(xfdashboard_view_has_focus(XFDASHBOARD_VIEW(self)) &&
			// TODO: !xfdashboard_focusable_get_selection(XFDASHBOARD_FOCUSABLE(self)))
		// TODO: {
			// TODO: xfdashboard_focusable_set_selection(XFDASHBOARD_FOCUSABLE(self), CLUTTER_ACTOR(actor));
		// TODO: }
	}

	g_list_free_full(allApps, g_object_unref);
	g_object_unref(appDB);
}

/* Filter to display applications has changed */
static void _xfdashboard_applications_view_on_filter_changed(XfdashboardApplicationsView *self, gpointer inUserData)
{
	XfdashboardApplicationsViewPrivate	*priv;
	XfdashboardModelIter				*iterator;
	GtkWidget							*widget;
	GarconMenuElement					*menuElement=NULL;
	GarconMenu							*parentMenu=NULL;
	// TODO: XfdashboardAction					*clickAction;
	// TODO: XfdashboardAction					*dragAction;
	GAppInfo							*appInfo;

	g_return_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(self));

	priv=XFDASHBOARD_APPLICATIONS_VIEW(self)->priv;

	/* Destroy all children */
	// TODO: xfdashboard_focusable_set_selection(XFDASHBOARD_FOCUSABLE(self), NULL);
	xfdashboard_actor_remove_all_children(XFDASHBOARD_ACTOR(self));
	gtk_layout_manager_layout_changed(priv->layout);

	/* Get parent menu */
	if(priv->currentRootMenuElement &&
		GARCON_IS_MENU(priv->currentRootMenuElement))
	{
		parentMenu=garcon_menu_get_parent(GARCON_MENU(priv->currentRootMenuElement));
	}

	/* If menu element to filter by is not the root menu element, add an "up ..." entry */
	if(parentMenu)
	{
		gchar							*widgetText;

		/* Create and adjust of "parent menu" button to application buttons */
		widget=xfdashboard_button_new();

		if(priv->parentMenuIcon)
		{
			xfdashboard_label_set_icon(XFDASHBOARD_LABEL(widget), priv->parentMenuIcon);
			xfdashboard_label_set_style(XFDASHBOARD_LABEL(widget), XFDASHBOARD_LABEL_STYLE_BOTH);
		}

		if(priv->viewMode==XFDASHBOARD_VIEW_MODE_LIST) widgetText=g_markup_printf_escaped(priv->formatTitleDescription, _("Back"), _("Go back to previous menu"));
			else widgetText=g_markup_printf_escaped(priv->formatTitleOnly, _("Back"));
		xfdashboard_label_set_text(XFDASHBOARD_LABEL(widget), widgetText);
		g_free(widgetText);

		/* Add to view and layout */
		_xfdashboard_applications_view_setup_widget_for_view_mode(self, widget);
		xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), widget);

		g_signal_connect_swapped(widget, "clicked", G_CALLBACK(_xfdashboard_applications_view_on_parent_menu_clicked), self);

		/* Refocus "parent menu" automatically if view has focus */
		// TODO: if(xfdashboard_view_has_focus(XFDASHBOARD_VIEW(self)))
		// TODO: {
			// TODO: xfdashboard_focusable_set_selection(XFDASHBOARD_FOCUSABLE(self), widget);
		// TODO: }
	}

	if(priv->showAllAppsMenu &&
		(!priv->currentRootMenuElement || !parentMenu))
	{
		gchar							*widgetText;
		XfdashboardImageInfo			*imageInfo;

		/* Create and adjust "parent menu" button to application buttons */
		widget=xfdashboard_button_new();

		imageInfo=xfdashboard_image_info_new_from_icon_name(ALL_APPLICATIONS_MENU_ICON);
		xfdashboard_label_set_icon(XFDASHBOARD_LABEL(widget), imageInfo);
		xfdashboard_image_info_unref(imageInfo);

		xfdashboard_label_set_style(XFDASHBOARD_LABEL(widget), XFDASHBOARD_LABEL_STYLE_BOTH);

		if(priv->viewMode==XFDASHBOARD_VIEW_MODE_LIST) widgetText=g_markup_printf_escaped(priv->formatTitleDescription, _("All applications"), _("List of all installed applications"));
			else widgetText=g_markup_printf_escaped(priv->formatTitleOnly, _("All applications"));
		xfdashboard_label_set_text(XFDASHBOARD_LABEL(widget), widgetText);
		g_free(widgetText);

		/* Add to view and layout */
		_xfdashboard_applications_view_setup_widget_for_view_mode(self, widget);
		xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), widget);

		g_signal_connect_swapped(widget, "clicked", G_CALLBACK(_xfdashboard_applications_view_on_all_applications_menu_clicked), self);

		/* Refocus "all applications" automatically if view has focus */
		// TODO: if(xfdashboard_view_has_focus(XFDASHBOARD_VIEW(self)))
		// TODO: {
			// TODO: xfdashboard_focusable_set_selection(XFDASHBOARD_FOCUSABLE(self), widget);
		// TODO: }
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

			/* Create widget for menu element. Support drag'n'drop at widget if
			 * menu element is a menu item.
			 */
			if(GARCON_IS_MENU_ITEM(menuElement))
			{
				appInfo=xfdashboard_desktop_app_info_new_from_menu_item(GARCON_MENU_ITEM(menuElement));
				widget=xfdashboard_application_button_new_from_app_info(appInfo);
				g_object_unref(appInfo);

				if(priv->viewMode==XFDASHBOARD_VIEW_MODE_LIST) xfdashboard_application_button_set_show_description(XFDASHBOARD_APPLICATION_BUTTON(widget), TRUE);
					else xfdashboard_application_button_set_show_description(XFDASHBOARD_APPLICATION_BUTTON(widget), FALSE);

				g_signal_connect_swapped(widget, "clicked", G_CALLBACK(_xfdashboard_applications_view_on_item_clicked), self);
			}
				else
				{
					gchar				*widgetText;
					const gchar			*iconName;
					const gchar			*title;
					const gchar			*description;

					widget=xfdashboard_button_new();

					iconName=garcon_menu_element_get_icon_name(menuElement);
					if(iconName)
					{
						XfdashboardImageInfo	*imageInfo;

						imageInfo=xfdashboard_image_info_new_from_icon_name(iconName);
						xfdashboard_label_set_icon(XFDASHBOARD_LABEL(widget), imageInfo);
						xfdashboard_image_info_unref(imageInfo);

						xfdashboard_label_set_style(XFDASHBOARD_LABEL(widget), XFDASHBOARD_LABEL_STYLE_BOTH);
					}

					title=garcon_menu_element_get_name(menuElement);
					description=garcon_menu_element_get_comment(menuElement);

					if(priv->viewMode==XFDASHBOARD_VIEW_MODE_LIST)
					{
						widgetText=g_markup_printf_escaped(priv->formatTitleDescription,
															title ? title : "",
															description ? description : "");
					}
						else
						{
							widgetText=g_markup_printf_escaped(priv->formatTitleOnly,
																title ? title : "");
						}
					xfdashboard_label_set_text(XFDASHBOARD_LABEL(widget), widgetText);
					g_free(widgetText);

					g_signal_connect(widget, "clicked", G_CALLBACK(_xfdashboard_applications_view_on_menu_clicked), menuElement);
				}

			/* Add to view and layout */
			_xfdashboard_applications_view_setup_widget_for_view_mode(self, widget);
			xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), widget);

			/* Set up and add pop-up menu click action and drag action */
			if(GARCON_IS_MENU_ITEM(menuElement))
			{
				// TODO: clickAction=xfdashboard_click_action_new();
				// TODO: g_signal_connect_swapped(clickAction, "clicked", G_CALLBACK(_xfdashboard_applications_view_on_popup_menu), self);
				// TODO: xfdashboard_action_set_widget(clickAction, widget);

				// TODO: dragAction=xfdashboard_drag_action_new_with_source(GTK_WIDGET(self));
				// TODO: xfdashboard_action_set_widget(dragAction, widget);
				// TODO: g_signal_connect(dragAction, "drag-begin", G_CALLBACK(_xfdashboard_applications_view_on_drag_begin), self);
				// TODO: g_signal_connect(dragAction, "drag-end", G_CALLBACK(_xfdashboard_applications_view_on_drag_end), self);
			}

			/* If no item was selected (i.e. no "parent menu" item) select this one
			 * which is usually the first menu item.
			 */
			// TODO: if(xfdashboard_view_has_focus(XFDASHBOARD_VIEW(self)) &&
				// TODO: !xfdashboard_focusable_get_selection(XFDASHBOARD_FOCUSABLE(self)))
			// TODO: {
				// TODO: xfdashboard_focusable_set_selection(XFDASHBOARD_FOCUSABLE(self), widget);
			// TODO: }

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


/* IMPLEMENTATION: Interface XfdashboardFocusable */

/* Determine if actor can get the focus */
// TODO: static gboolean _xfdashboard_applications_view_focusable_can_focus(XfdashboardFocusable *inFocusable)
// TODO: {
	// TODO: XfdashboardApplicationsView			*self;
	// TODO: XfdashboardFocusableInterface		*selfIface;
	// TODO: XfdashboardFocusableInterface		*parentIface;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), FALSE);
	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(inFocusable), FALSE);

	// TODO: self=XFDASHBOARD_APPLICATIONS_VIEW(inFocusable);

	// TODO: /* Call parent class interface function */
	// TODO: selfIface=XFDASHBOARD_FOCUSABLE_GET_IFACE(inFocusable);
	// TODO: parentIface=g_type_interface_peek_parent(selfIface);

	// TODO: if(parentIface && parentIface->can_focus)
	// TODO: {
		// TODO: if(!parentIface->can_focus(inFocusable)) return(FALSE);
	// TODO: }

	// TODO: /* If this view is not enabled it is not focusable */
	// TODO: if(!xfdashboard_view_get_enabled(XFDASHBOARD_VIEW(self))) return(FALSE);

	// TODO: /* If we get here this actor can be focused */
	// TODO: return(TRUE);
// TODO: }

/* Determine if this actor supports selection */
// TODO: static gboolean _xfdashboard_applications_view_focusable_supports_selection(XfdashboardFocusable *inFocusable)
// TODO: {
	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), FALSE);
	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(inFocusable), FALSE);

	// TODO: /* This actor supports selection */
	// TODO: return(TRUE);
// TODO: }

/* Get current selection */
// TODO: static ClutterActor* _xfdashboard_applications_view_focusable_get_selection(XfdashboardFocusable *inFocusable)
// TODO: {
	// TODO: XfdashboardApplicationsView				*self;
	// TODO: XfdashboardApplicationsViewPrivate		*priv;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), NULL);
	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(inFocusable), NULL);

	// TODO: self=XFDASHBOARD_APPLICATIONS_VIEW(inFocusable);
	// TODO: priv=self->priv;

	// TODO: /* Return current selection */
	// TODO: return(priv->selectedItem);
// TODO: }

/* Set new selection */
// TODO: static gboolean _xfdashboard_applications_view_focusable_set_selection(XfdashboardFocusable *inFocusable,
																		// TODO: ClutterActor *inSelection)
// TODO: {
	// TODO: XfdashboardApplicationsView				*self;
	// TODO: XfdashboardApplicationsViewPrivate		*priv;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), FALSE);
	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(inFocusable), FALSE);
	// TODO: g_return_val_if_fail(!inSelection || CLUTTER_IS_ACTOR(inSelection), FALSE);

	// TODO: self=XFDASHBOARD_APPLICATIONS_VIEW(inFocusable);
	// TODO: priv=self->priv;

	// TODO: /* Check that selection is a child of this actor */
	// TODO: if(inSelection &&
		// TODO: !clutter_actor_contains(CLUTTER_ACTOR(self), inSelection))
	// TODO: {
		// TODO: g_warning("%s is not a child of %s and cannot be selected",
					// TODO: G_OBJECT_TYPE_NAME(inSelection),
					// TODO: G_OBJECT_TYPE_NAME(self));

		// TODO: return(FALSE);
	// TODO: }

	// TODO: /* Remove weak reference at current selection */
	// TODO: if(priv->selectedItem)
	// TODO: {
		// TODO: g_object_remove_weak_pointer(G_OBJECT(priv->selectedItem), &priv->selectedItem);
	// TODO: }

	// TODO: /* Set new selection */
	// TODO: priv->selectedItem=inSelection;
	// TODO: if(priv->selectedItem)
	// TODO: {
		// TODO: /* Add weak reference at new selection */
		// TODO: g_object_add_weak_pointer(G_OBJECT(priv->selectedItem), &priv->selectedItem);

		// TODO: /* Ensure new selection is visible */
		// TODO: xfdashboard_view_child_ensure_visible(XFDASHBOARD_VIEW(self), priv->selectedItem);
	// TODO: }

	// TODO: /* New selection was set successfully */
	// TODO: return(TRUE);
// TODO: }

/* Find requested selection target depending of current selection */
// TODO: static ClutterActor* _xfdashboard_applications_view_get_selection_from_icon_mode(XfdashboardApplicationsView *self,
																				// TODO: ClutterActor *inSelection,
																				// TODO: XfdashboardSelectionTarget inDirection)
// TODO: {
	// TODO: XfdashboardApplicationsViewPrivate		*priv;
	// TODO: ClutterActor							*selection;
	// TODO: ClutterActor							*newSelection;
	// TODO: gint									numberChildren;
	// TODO: gint									rows;
	// TODO: gint									columns;
	// TODO: gint									currentSelectionIndex;
	// TODO: gint									currentSelectionRow;
	// TODO: gint									currentSelectionColumn;
	// TODO: gint									newSelectionIndex;
	// TODO: ClutterActorIter						iter;
	// TODO: ClutterActor							*child;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(self), NULL);
	// TODO: g_return_val_if_fail(CLUTTER_IS_ACTOR(inSelection), NULL);

	// TODO: priv=self->priv;
	// TODO: selection=inSelection;
	// TODO: newSelection=NULL;

	// TODO: /* Get number of rows and columns and also get number of children
	 // TODO: * of layout manager.
	 // TODO: */
	// TODO: numberChildren=xfdashboard_flow_layout_get_number_children(XFDASHBOARD_FLOW_LAYOUT(priv->layout));
	// TODO: rows=xfdashboard_flow_layout_get_rows(XFDASHBOARD_FLOW_LAYOUT(priv->layout));
	// TODO: columns=xfdashboard_flow_layout_get_columns(XFDASHBOARD_FLOW_LAYOUT(priv->layout));

	// TODO: /* Get index of current selection */
	// TODO: currentSelectionIndex=0;
	// TODO: clutter_actor_iter_init(&iter, CLUTTER_ACTOR(self));
	// TODO: while(clutter_actor_iter_next(&iter, &child) &&
			// TODO: child!=inSelection)
	// TODO: {
		// TODO: currentSelectionIndex++;
	// TODO: }

	// TODO: currentSelectionRow=(currentSelectionIndex / columns);
	// TODO: currentSelectionColumn=(currentSelectionIndex % columns);

	// TODO: /* Find target selection */
	// TODO: switch(inDirection)
	// TODO: {
		// TODO: case XFDASHBOARD_SELECTION_TARGET_LEFT:
			// TODO: currentSelectionColumn--;
			// TODO: if(currentSelectionColumn<0)
			// TODO: {
				// TODO: currentSelectionRow++;
				// TODO: newSelectionIndex=(currentSelectionRow*columns)-1;
			// TODO: }
				// TODO: else newSelectionIndex=currentSelectionIndex-1;

			// TODO: newSelectionIndex=MIN(newSelectionIndex, numberChildren-1);
			// TODO: newSelection=clutter_actor_get_child_at_index(CLUTTER_ACTOR(self), newSelectionIndex);
			// TODO: break;

		// TODO: case XFDASHBOARD_SELECTION_TARGET_RIGHT:
			// TODO: currentSelectionColumn++;
			// TODO: if(currentSelectionColumn==columns ||
				// TODO: currentSelectionIndex==numberChildren)
			// TODO: {
				// TODO: newSelectionIndex=(currentSelectionRow*columns);
			// TODO: }
				// TODO: else newSelectionIndex=currentSelectionIndex+1;

			// TODO: newSelectionIndex=MIN(newSelectionIndex, numberChildren-1);
			// TODO: newSelection=clutter_actor_get_child_at_index(CLUTTER_ACTOR(self), newSelectionIndex);
			// TODO: break;

		// TODO: case XFDASHBOARD_SELECTION_TARGET_UP:
			// TODO: currentSelectionRow--;
			// TODO: if(currentSelectionRow<0) currentSelectionRow=rows-1;
			// TODO: newSelectionIndex=(currentSelectionRow*columns)+currentSelectionColumn;

			// TODO: newSelectionIndex=MIN(newSelectionIndex, numberChildren-1);
			// TODO: newSelection=clutter_actor_get_child_at_index(CLUTTER_ACTOR(self), newSelectionIndex);
			// TODO: break;

		// TODO: case XFDASHBOARD_SELECTION_TARGET_DOWN:
			// TODO: currentSelectionRow++;
			// TODO: if(currentSelectionRow>=rows) currentSelectionRow=0;
			// TODO: newSelectionIndex=(currentSelectionRow*columns)+currentSelectionColumn;

			// TODO: newSelectionIndex=MIN(newSelectionIndex, numberChildren-1);
			// TODO: newSelection=clutter_actor_get_child_at_index(CLUTTER_ACTOR(self), newSelectionIndex);
			// TODO: break;

		// TODO: case XFDASHBOARD_SELECTION_TARGET_PAGE_LEFT:
			// TODO: newSelectionIndex=(currentSelectionRow*columns);
			// TODO: newSelectionIndex=MIN(newSelectionIndex, numberChildren-1);
			// TODO: newSelection=clutter_actor_get_child_at_index(CLUTTER_ACTOR(self), newSelectionIndex);
			// TODO: break;

		// TODO: case XFDASHBOARD_SELECTION_TARGET_PAGE_RIGHT:
			// TODO: newSelectionIndex=((currentSelectionRow+1)*columns)-1;
			// TODO: newSelectionIndex=MIN(newSelectionIndex, numberChildren-1);
			// TODO: newSelection=clutter_actor_get_child_at_index(CLUTTER_ACTOR(self), newSelectionIndex);
			// TODO: break;

		// TODO: case XFDASHBOARD_SELECTION_TARGET_PAGE_UP:
			// TODO: newSelectionIndex=currentSelectionColumn;
			// TODO: newSelectionIndex=MIN(newSelectionIndex, numberChildren-1);
			// TODO: newSelection=clutter_actor_get_child_at_index(CLUTTER_ACTOR(self), newSelectionIndex);
			// TODO: break;

		// TODO: case XFDASHBOARD_SELECTION_TARGET_PAGE_DOWN:
			// TODO: newSelectionIndex=((rows-1)*columns)+currentSelectionColumn;
			// TODO: newSelectionIndex=MIN(newSelectionIndex, numberChildren-1);
			// TODO: newSelection=clutter_actor_get_child_at_index(CLUTTER_ACTOR(self), newSelectionIndex);
			// TODO: break;

		// TODO: default:
			// TODO: {
				// TODO: gchar					*valueName;

				// TODO: valueName=xfdashboard_get_enum_value_name(XFDASHBOARD_TYPE_SELECTION_TARGET, inDirection);
				// TODO: g_critical("Focusable object %s does not handle selection direction of type %s in icon mode.",
							// TODO: G_OBJECT_TYPE_NAME(self),
							// TODO: valueName);
				// TODO: g_free(valueName);
			// TODO: }
			// TODO: break;
	// TODO: }

	// TODO: /* If new selection could be found override current selection with it */
	// TODO: if(newSelection) selection=newSelection;

	// TODO: /* Return new selection */
	// TODO: XFDASHBOARD_DEBUG(self, ACTOR,
						// TODO: "Selecting %s at %s for current selection %s in direction %u",
						// TODO: selection ? G_OBJECT_TYPE_NAME(selection) : "<nil>",
						// TODO: G_OBJECT_TYPE_NAME(self),
						// TODO: inSelection ? G_OBJECT_TYPE_NAME(inSelection) : "<nil>",
						// TODO: inDirection);
	// TODO: return(selection);
// TODO: }

// TODO: static ClutterActor* _xfdashboard_applications_view_get_selection_from_list_mode(XfdashboardApplicationsView *self,
																				// TODO: ClutterActor *inSelection,
																				// TODO: XfdashboardSelectionTarget inDirection)
// TODO: {
	// TODO: ClutterActor							*selection;
	// TODO: ClutterActor							*newSelection;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(self), NULL);
	// TODO: g_return_val_if_fail(CLUTTER_IS_ACTOR(inSelection), NULL);

	// TODO: selection=inSelection;
	// TODO: newSelection=NULL;

	// TODO: /* Find target selection */
	// TODO: switch(inDirection)
	// TODO: {
		// TODO: case XFDASHBOARD_SELECTION_TARGET_LEFT:
		// TODO: case XFDASHBOARD_SELECTION_TARGET_RIGHT:
		// TODO: case XFDASHBOARD_SELECTION_TARGET_PAGE_LEFT:
		// TODO: case XFDASHBOARD_SELECTION_TARGET_PAGE_RIGHT:
			// TODO: /* Do nothing here in list mode */
			// TODO: break;

		// TODO: case XFDASHBOARD_SELECTION_TARGET_UP:
			// TODO: newSelection=clutter_actor_get_previous_sibling(inSelection);
			// TODO: if(!newSelection) newSelection=clutter_actor_get_last_child(CLUTTER_ACTOR(self));
			// TODO: break;

		// TODO: case XFDASHBOARD_SELECTION_TARGET_DOWN:
			// TODO: newSelection=clutter_actor_get_next_sibling(inSelection);
			// TODO: if(!newSelection) newSelection=clutter_actor_get_first_child(CLUTTER_ACTOR(self));
			// TODO: break;

		// TODO: case XFDASHBOARD_SELECTION_TARGET_PAGE_UP:
		// TODO: case XFDASHBOARD_SELECTION_TARGET_PAGE_DOWN:
			// TODO: {
				// TODO: ClutterActor				*child;
				// TODO: gfloat						topY;
				// TODO: gfloat						bottomY;
				// TODO: gfloat						pageSize;
				// TODO: gfloat						currentY;
				// TODO: gfloat						limitY;
				// TODO: gfloat						childY1, childY2;
				// TODO: ClutterActorIter			iter;

				// TODO: /* Beginning from current selection go up and first child which needs scrolling */
				// TODO: child=clutter_actor_get_previous_sibling(inSelection);
				// TODO: while(child && !xfdashboard_view_child_needs_scroll(XFDASHBOARD_VIEW(self), child))
				// TODO: {
					// TODO: child=clutter_actor_get_previous_sibling(child);
				// TODO: }
				// TODO: if(!child) child=clutter_actor_get_first_child(CLUTTER_ACTOR(self));
				// TODO: topY=clutter_actor_get_y(child);

				// TODO: /* Beginning from current selection go down and first child which needs scrolling */
				// TODO: child=clutter_actor_get_next_sibling(inSelection);
				// TODO: while(child && !xfdashboard_view_child_needs_scroll(XFDASHBOARD_VIEW(self), child))
				// TODO: {
					// TODO: child=clutter_actor_get_next_sibling(child);
				// TODO: }
				// TODO: if(!child) child=clutter_actor_get_last_child(CLUTTER_ACTOR(self));
				// TODO: bottomY=clutter_actor_get_y(child);

				// TODO: /* Get distance between top and bottom actor we found because that's the page size */
				// TODO: pageSize=bottomY-topY;

				// TODO: /* Find child in distance of page size from current selection */
				// TODO: currentY=clutter_actor_get_y(inSelection);

				// TODO: if(inDirection==XFDASHBOARD_SELECTION_TARGET_PAGE_UP) limitY=currentY-pageSize;
					// TODO: else limitY=currentY+pageSize;

				// TODO: clutter_actor_iter_init(&iter, CLUTTER_ACTOR(self));
				// TODO: while(!newSelection && clutter_actor_iter_next(&iter, &child))
				// TODO: {
					// TODO: childY1=clutter_actor_get_y(child);
					// TODO: childY2=childY1+clutter_actor_get_height(child);
					// TODO: if(childY1>limitY || childY2>limitY) newSelection=child;
				// TODO: }

				// TODO: /* If no child could be found select last one */
				// TODO: if(!newSelection)
				// TODO: {
					// TODO: if(inDirection==XFDASHBOARD_SELECTION_TARGET_PAGE_UP)
					// TODO: {
						// TODO: newSelection=clutter_actor_get_first_child(CLUTTER_ACTOR(self));
					// TODO: }
						// TODO: else
						// TODO: {
							// TODO: newSelection=clutter_actor_get_last_child(CLUTTER_ACTOR(self));
						// TODO: }
				// TODO: }
			// TODO: }
			// TODO: break;

		// TODO: default:
			// TODO: {
				// TODO: gchar					*valueName;

				// TODO: valueName=xfdashboard_get_enum_value_name(XFDASHBOARD_TYPE_SELECTION_TARGET, inDirection);
				// TODO: g_critical("Focusable object %s does not handle selection direction of type %s in list mode.",
							// TODO: G_OBJECT_TYPE_NAME(self),
							// TODO: valueName);
				// TODO: g_free(valueName);
			// TODO: }
			// TODO: break;
	// TODO: }

	// TODO: /* If new selection could be found override current selection with it */
	// TODO: if(newSelection) selection=newSelection;

	// TODO: /* Return new selection */
	// TODO: XFDASHBOARD_DEBUG(self, ACTOR,
						// TODO: "Selecting %s at %s for current selection %s in direction %u",
						// TODO: selection ? G_OBJECT_TYPE_NAME(selection) : "<nil>",
						// TODO: G_OBJECT_TYPE_NAME(self),
						// TODO: inSelection ? G_OBJECT_TYPE_NAME(inSelection) : "<nil>",
						// TODO: inDirection);
	// TODO: return(selection);
// TODO: }

// TODO: static ClutterActor* _xfdashboard_applications_view_focusable_find_selection(XfdashboardFocusable *inFocusable,
																				// TODO: ClutterActor *inSelection,
																				// TODO: XfdashboardSelectionTarget inDirection)
// TODO: {
	// TODO: XfdashboardApplicationsView				*self;
	// TODO: XfdashboardApplicationsViewPrivate		*priv;
	// TODO: ClutterActor							*selection;
	// TODO: ClutterActor							*newSelection;
	// TODO: gchar									*valueName;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), NULL);
	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(inFocusable), NULL);
	// TODO: g_return_val_if_fail(!inSelection || CLUTTER_IS_ACTOR(inSelection), NULL);
	// TODO: g_return_val_if_fail(inDirection>=0 && inDirection<=XFDASHBOARD_SELECTION_TARGET_NEXT, NULL);

	// TODO: self=XFDASHBOARD_APPLICATIONS_VIEW(inFocusable);
	// TODO: priv=self->priv;
	// TODO: selection=inSelection;
	// TODO: newSelection=NULL;

	// TODO: /* If there is nothing selected, select first actor and return */
	// TODO: if(!inSelection)
	// TODO: {
		// TODO: newSelection=clutter_actor_get_first_child(CLUTTER_ACTOR(self));

		// TODO: valueName=xfdashboard_get_enum_value_name(XFDASHBOARD_TYPE_SELECTION_TARGET, inDirection);
		// TODO: XFDASHBOARD_DEBUG(self, ACTOR,
							// TODO: "No selection at %s, so select first child %s for direction %s",
							// TODO: G_OBJECT_TYPE_NAME(self),
							// TODO: newSelection ? G_OBJECT_TYPE_NAME(newSelection) : "<nil>",
							// TODO: valueName);
		// TODO: g_free(valueName);

		// TODO: return(newSelection);
	// TODO: }

	// TODO: /* Check that selection is a child of this actor otherwise return NULL */
	// TODO: if(!clutter_actor_contains(CLUTTER_ACTOR(self), inSelection))
	// TODO: {
		// TODO: ClutterActor						*parent;

		// TODO: parent=clutter_actor_get_parent(inSelection);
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
		// TODO: case XFDASHBOARD_SELECTION_TARGET_RIGHT:
		// TODO: case XFDASHBOARD_SELECTION_TARGET_UP:
		// TODO: case XFDASHBOARD_SELECTION_TARGET_DOWN:
		// TODO: case XFDASHBOARD_SELECTION_TARGET_PAGE_LEFT:
		// TODO: case XFDASHBOARD_SELECTION_TARGET_PAGE_RIGHT:
		// TODO: case XFDASHBOARD_SELECTION_TARGET_PAGE_UP:
		// TODO: case XFDASHBOARD_SELECTION_TARGET_PAGE_DOWN:
			// TODO: if(priv->viewMode==XFDASHBOARD_VIEW_MODE_LIST)
			// TODO: {
				// TODO: newSelection=_xfdashboard_applications_view_get_selection_from_list_mode(self, inSelection, inDirection);
			// TODO: }
				// TODO: else
				// TODO: {
					// TODO: newSelection=_xfdashboard_applications_view_get_selection_from_icon_mode(self, inSelection, inDirection);
				// TODO: }
			// TODO: break;

		// TODO: case XFDASHBOARD_SELECTION_TARGET_FIRST:
			// TODO: newSelection=clutter_actor_get_first_child(CLUTTER_ACTOR(self));
			// TODO: break;

		// TODO: case XFDASHBOARD_SELECTION_TARGET_LAST:
			// TODO: newSelection=clutter_actor_get_last_child(CLUTTER_ACTOR(self));
			// TODO: break;

		// TODO: case XFDASHBOARD_SELECTION_TARGET_NEXT:
			// TODO: newSelection=clutter_actor_get_next_sibling(inSelection);
			// TODO: if(!newSelection) newSelection=clutter_actor_get_previous_sibling(inSelection);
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

/* Activate selection */
// TODO: static gboolean _xfdashboard_applications_view_focusable_activate_selection(XfdashboardFocusable *inFocusable,
																			// TODO: ClutterActor *inSelection)
// TODO: {
	// TODO: XfdashboardApplicationsView				*self;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), FALSE);
	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(inFocusable), FALSE);
	// TODO: g_return_val_if_fail(CLUTTER_IS_ACTOR(inSelection), FALSE);

	// TODO: self=XFDASHBOARD_APPLICATIONS_VIEW(inFocusable);

	// TODO: /* Check that selection is a child of this actor */
	// TODO: if(!clutter_actor_contains(CLUTTER_ACTOR(self), inSelection))
	// TODO: {
		// TODO: ClutterActor						*parent;

		// TODO: parent=clutter_actor_get_parent(inSelection);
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

/* Interface initialization
 * Set up default functions
 */
// TODO: void _xfdashboard_applications_view_focusable_iface_init(XfdashboardFocusableInterface *iface)
// TODO: {
	// TODO: iface->can_focus=_xfdashboard_applications_view_focusable_can_focus;

	// TODO: iface->supports_selection=_xfdashboard_applications_view_focusable_supports_selection;
	// TODO: iface->get_selection=_xfdashboard_applications_view_focusable_get_selection;
	// TODO: iface->set_selection=_xfdashboard_applications_view_focusable_set_selection;
	// TODO: iface->find_selection=_xfdashboard_applications_view_focusable_find_selection;
	// TODO: iface->activate_selection=_xfdashboard_applications_view_focusable_activate_selection;
// TODO: }


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_applications_view_dispose(GObject *inObject)
{
	XfdashboardApplicationsView			*self=XFDASHBOARD_APPLICATIONS_VIEW(inObject);
	XfdashboardApplicationsViewPrivate	*priv=self->priv;

	/* Release allocated resources */
	if(priv->selectedItem)
	{
		g_object_remove_weak_pointer(G_OBJECT(priv->selectedItem), &priv->selectedItem);
		priv->selectedItem=NULL;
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
		case PROP_VIEW_MODE:
			xfdashboard_applications_view_set_view_mode(self, g_value_get_enum(inValue));
			break;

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
		case PROP_VIEW_MODE:
			g_value_set_enum(outValue, priv->viewMode);
			break;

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
	GObjectClass			*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	gobjectClass->dispose=_xfdashboard_applications_view_dispose;
	gobjectClass->set_property=_xfdashboard_applications_view_set_property;
	gobjectClass->get_property=_xfdashboard_applications_view_get_property;

	/* Define properties */
	XfdashboardApplicationsViewProperties[PROP_VIEW_MODE]=
		g_param_spec_enum("view-mode",
							"View mode",
							"The view mode used in this view",
							XFDASHBOARD_TYPE_VIEW_MODE,
							XFDASHBOARD_VIEW_MODE_LIST,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	XfdashboardApplicationsViewProperties[PROP_SPACING]=
		g_param_spec_int("spacing",
							"Spacing",
							"Spacing between each element in view",
							0, G_MAXINT,
							0,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	* XfdashboardApplicationsView:parent-menu-icon:
	*
	* The image info used for entries to go back to parent menu.
	*/
	XfdashboardApplicationsViewProperties[PROP_PARENT_MENU_ICON]=
		xfdashboard_param_spec_image_info("parent-menu-icon",
											"Parent menu icon",
											"The image info for entries to go back to parent menu",
											G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	XfdashboardApplicationsViewProperties[PROP_FORMAT_TITLE_ONLY]=
		g_param_spec_string("format-title-only",
								"Format title only",
								"Format string used when only title is display",
								NULL,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	XfdashboardApplicationsViewProperties[PROP_FORMAT_TITLE_DESCRIPTION]=
		g_param_spec_string("format-title-description",
								"Format title and description",
								"Format string used when title and description is display. First argument is title and second one is description.",
								NULL,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	XfdashboardApplicationsViewProperties[PROP_SHOW_ALL_APPS]=
		g_param_spec_boolean("show-all-apps",
								"Show all applications",
								"Whether to show a menu for all installed applications at root menu",
								FALSE,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardApplicationsViewProperties);

	/* Define stylable properties */
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardApplicationsViewProperties[PROP_VIEW_MODE]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardApplicationsViewProperties[PROP_SPACING]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardApplicationsViewProperties[PROP_PARENT_MENU_ICON]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardApplicationsViewProperties[PROP_FORMAT_TITLE_ONLY]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardApplicationsViewProperties[PROP_FORMAT_TITLE_DESCRIPTION]);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_applications_view_init(XfdashboardApplicationsView *self)
{
	XfdashboardApplicationsViewPrivate	*priv;
	XfdashboardCore						*core;
	XfdashboardSettings					*settings;
	XfdashboardImageInfo				*imageInfo;

	self->priv=priv=xfdashboard_applications_view_get_instance_private(self);

	/* Set up default values */
	priv->appsModel=XFDASHBOARD_APPLICATIONS_MENU_MODEL(xfdashboard_applications_menu_model_new());
	priv->currentRootMenuElement=NULL;
	priv->viewMode=-1;
	priv->spacing=0;
	priv->parentMenuIcon=NULL;
	priv->formatTitleOnly=g_strdup("%s");
	priv->formatTitleDescription=g_strdup("%s\n%s");
	priv->selectedItem=NULL;
	priv->showAllAppsMenu=FALSE;
	priv->settingsShowAllAppsMenuBinding=NULL;

	/* Set up view */
	xfdashboard_view_set_name(XFDASHBOARD_VIEW(self), _("Applications"));

	imageInfo=xfdashboard_image_info_new_from_icon_name("go-home");
	xfdashboard_view_set_icon(XFDASHBOARD_VIEW(self), imageInfo);
	xfdashboard_image_info_unref(imageInfo);

	/* Set up actor */
	gtk_widget_set_can_focus(GTK_WIDGET(self), TRUE);

	xfdashboard_view_set_view_fit_mode(XFDASHBOARD_VIEW(self), XFDASHBOARD_VIEW_FIT_MODE_HORIZONTAL);
	xfdashboard_applications_view_set_view_mode(self, XFDASHBOARD_VIEW_MODE_LIST);

	/* Connect signals */
	g_signal_connect_swapped(priv->appsModel, "filter-changed", G_CALLBACK(_xfdashboard_applications_view_on_filter_changed), self);
	g_signal_connect_swapped(priv->appsModel, "loaded", G_CALLBACK(_xfdashboard_applications_view_on_model_loaded), self);

	/* Connect signal to core */
	core=xfdashboard_core_get_default();
	g_signal_connect_swapped(core, "resume", G_CALLBACK(_xfdashboard_applications_view_on_application_resume), self);

	/* Bind to settings to react on changes */
	settings=xfdashboard_core_get_settings(NULL);
	priv->settingsShowAllAppsMenuBinding=
		g_object_bind_property(settings,
								"show-all-applications",
								self,
								"show-all-apps",
								G_BINDING_SYNC_CREATE);
}


/* IMPLEMENTATION: Public API */

/* Get/set view mode of view */
XfdashboardViewMode xfdashboard_applications_view_get_view_mode(XfdashboardApplicationsView *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(self), XFDASHBOARD_VIEW_MODE_LIST);

	return(self->priv->viewMode);
}

void xfdashboard_applications_view_set_view_mode(XfdashboardApplicationsView *self, const XfdashboardViewMode inMode)
{
	XfdashboardApplicationsViewPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(self));
	g_return_if_fail(inMode<=XFDASHBOARD_VIEW_MODE_ICON);

	priv=self->priv;

	/* Set value if changed */
	if(priv->viewMode!=inMode)
	{
		/* Set value */
		if(priv->layout)
		{
			gtk_widget_set_layout_manager(GTK_WIDGET(self), NULL);
			priv->layout=NULL;
		}

		priv->viewMode=inMode;

		/* Set new layout manager */
		switch(priv->viewMode)
		{
			case XFDASHBOARD_VIEW_MODE_LIST:
				priv->layout=gtk_box_layout_new(GTK_ORIENTATION_VERTICAL);
				gtk_box_layout_set_spacing(GTK_BOX_LAYOUT(priv->layout), priv->spacing);
				gtk_widget_set_layout_manager(GTK_WIDGET(self), priv->layout);
				break;

			case XFDASHBOARD_VIEW_MODE_ICON:
				priv->layout=xfdashboard_flow_layout_new();
				xfdashboard_flow_layout_set_orientation(XFDASHBOARD_FLOW_LAYOUT(priv->layout), GTK_ORIENTATION_HORIZONTAL);
				xfdashboard_flow_layout_set_row_spacing(XFDASHBOARD_FLOW_LAYOUT(priv->layout), priv->spacing);
				xfdashboard_flow_layout_set_column_spacing(XFDASHBOARD_FLOW_LAYOUT(priv->layout), priv->spacing);
				xfdashboard_flow_layout_set_homogeneous(XFDASHBOARD_FLOW_LAYOUT(priv->layout), TRUE);
				gtk_widget_set_layout_manager(GTK_WIDGET(self), priv->layout);
				break;

			default:
				g_assert_not_reached();
		}

		/* Rebuild view */
		_xfdashboard_applications_view_on_filter_changed(self, NULL);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardApplicationsViewProperties[PROP_VIEW_MODE]);
	}
}

/* Get/set spacing between elements */
gint xfdashboard_applications_view_get_spacing(XfdashboardApplicationsView *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(self), 0);

	return(self->priv->spacing);
}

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

		/* Update layout manager */
		switch(priv->viewMode)
		{
			case XFDASHBOARD_VIEW_MODE_LIST:
				gtk_box_layout_set_spacing(GTK_BOX_LAYOUT(priv->layout), priv->spacing);
				break;

			case XFDASHBOARD_VIEW_MODE_ICON:
				xfdashboard_flow_layout_set_row_spacing(XFDASHBOARD_FLOW_LAYOUT(priv->layout), priv->spacing);
				xfdashboard_flow_layout_set_column_spacing(XFDASHBOARD_FLOW_LAYOUT(priv->layout), priv->spacing);
				break;

			default:
				g_assert_not_reached();
		}

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardApplicationsViewProperties[PROP_SPACING]);
	}
}

/* Get/set icon name for 'go-back-to-parent-menu' entries */
XfdashboardImageInfo* xfdashboard_applications_view_get_parent_menu_icon(XfdashboardApplicationsView *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(self), NULL);

	return(self->priv->parentMenuIcon);
}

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

		/* Update actor */
		_xfdashboard_applications_view_on_filter_changed(self, NULL);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardApplicationsViewProperties[PROP_PARENT_MENU_ICON]);
	}
}

/* Get/set format string to use when displaying only title */
const gchar* xfdashboard_applications_view_get_format_title_only(XfdashboardApplicationsView *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(self), NULL);

	return(self->priv->formatTitleOnly);
}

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

		/* Update view only if view mode is list which uses this format string */
		if(priv->viewMode==XFDASHBOARD_VIEW_MODE_ICON) _xfdashboard_applications_view_on_filter_changed(self, NULL);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardApplicationsViewProperties[PROP_FORMAT_TITLE_ONLY]);
	}
}

/* Get/set format string to use when displaying title and description */
const gchar* xfdashboard_applications_view_get_format_title_description(XfdashboardApplicationsView *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(self), NULL);

	return(self->priv->formatTitleDescription);
}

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

		/* Update view only if view mode is list which uses this format string */
		if(priv->viewMode==XFDASHBOARD_VIEW_MODE_LIST) _xfdashboard_applications_view_on_filter_changed(self, NULL);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardApplicationsViewProperties[PROP_FORMAT_TITLE_DESCRIPTION]);
	}
}

/* Get/set flag whether to show an "all applications" menu at root menu */
gboolean xfdashboard_applications_view_get_show_all_apps(XfdashboardApplicationsView *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_VIEW(self), FALSE);

	return(self->priv->showAllAppsMenu);
}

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
