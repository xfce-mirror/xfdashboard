/*
 * popup-menu-item-app-action: A pop-up menu item for an action of application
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

#ifndef __LIBXFDASHBOARD_POPUP_MENU_ITEM_APP_ACTION__
#define __LIBXFDASHBOARD_POPUP_MENU_ITEM_APP_ACTION__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <libxfdashboard/label.h>
#include <libxfdashboard/window-tracker-window.h>

G_BEGIN_DECLS

/* Object declaration */
#define XFDASHBOARD_TYPE_POPUP_MENU_ITEM_APP_ACTION				(xfdashboard_popup_menu_item_app_action_get_type())
#define XFDASHBOARD_POPUP_MENU_ITEM_APP_ACTION(obj)				(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_POPUP_MENU_ITEM_APP_ACTION, XfdashboardPopupMenuItemAppAction))
#define XFDASHBOARD_IS_POPUP_MENU_ITEM_APP_ACTION(obj)			(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_POPUP_MENU_ITEM_APP_ACTION))
#define XFDASHBOARD_POPUP_MENU_ITEM_APP_ACTION_CLASS(klass)		(G_TYPE_CHECK_CLASS_CAST((klass), XFDASHBOARD_TYPE_POPUP_MENU_ITEM_APP_ACTION, XfdashboardPopupMenuItemAppActionClass))
#define XFDASHBOARD_IS_POPUP_MENU_ITEM_APP_ACTION_CLASS(klass)	(G_TYPE_CHECK_CLASS_TYPE((klass), XFDASHBOARD_TYPE_POPUP_MENU_ITEM_APP_ACTION))
#define XFDASHBOARD_POPUP_MENU_ITEM_APP_ACTION_GET_CLASS(obj)	(G_TYPE_INSTANCE_GET_CLASS((obj), XFDASHBOARD_TYPE_POPUP_MENU_ITEM_APP_ACTION, XfdashboardPopupMenuItemAppActionClass))

typedef struct _XfdashboardPopupMenuItemAppAction				XfdashboardPopupMenuItemAppAction;
typedef struct _XfdashboardPopupMenuItemAppActionClass			XfdashboardPopupMenuItemAppActionClass;
typedef struct _XfdashboardPopupMenuItemAppActionPrivate		XfdashboardPopupMenuItemAppActionPrivate;

/**
 * XfdashboardPopupMenuItemAppAction:
 *
 * The #XfdashboardPopupMenuItemAppAction structure contains only private data and
 * should be accessed using the provided API
 */
struct _XfdashboardPopupMenuItemAppAction
{
	/*< private >*/
	/* Parent instance */
	XfdashboardLabel							parent_instance;

	/* Private structure */
	XfdashboardPopupMenuItemAppActionPrivate	*priv;
};

/**
 * XfdashboardPopupMenuItemAppActionClass:
 *
 * The #XfdashboardPopupMenuItemAppActionClass structure contains only private data
 */
struct _XfdashboardPopupMenuItemAppActionClass
{
	/*< private >*/
	/* Parent class */
	XfdashboardLabelClass						parent_class;

	/*< public >*/
	/* Virtual functions */
};

/* Public API */
GType xfdashboard_popup_menu_item_app_action_get_type(void) G_GNUC_CONST;

GtkWidget* xfdashboard_popup_menu_item_app_action_new(GAppInfo *inAppInfo, const gchar *inAction);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_POPUP_MENU_ITEM_APP_ACTION__ */
