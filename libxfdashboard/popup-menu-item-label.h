/*
 * popup-menu-item-label: A pop-up menu item with label and optionally an icon
 * 
 * Copyright 2012-2021 Stephan Haller <nomad@froevel.de>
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

#ifndef __LIBXFDASHBOARD_POPUP_MENU_ITEM_LABEL__
#define __LIBXFDASHBOARD_POPUP_MENU_ITEM_LABEL__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <libxfdashboard/label.h>

G_BEGIN_DECLS

/* Object declaration */
#define XFDASHBOARD_TYPE_POPUP_MENU_ITEM_LABEL				(xfdashboard_popup_menu_item_label_get_type())
#define XFDASHBOARD_POPUP_MENU_ITEM_LABEL(obj)				(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_POPUP_MENU_ITEM_LABEL, XfdashboardPopupMenuItemLabel))
#define XFDASHBOARD_IS_POPUP_MENU_ITEM_LABEL(obj)			(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_POPUP_MENU_ITEM_LABEL))
#define XFDASHBOARD_POPUP_MENU_ITEM_LABEL_CLASS(klass)		(G_TYPE_CHECK_CLASS_CAST((klass), XFDASHBOARD_TYPE_POPUP_MENU_ITEM_LABEL, XfdashboardPopupMenuItemLabelClass))
#define XFDASHBOARD_IS_POPUP_MENU_ITEM_LABEL_CLASS(klass)	(G_TYPE_CHECK_CLASS_TYPE((klass), XFDASHBOARD_TYPE_POPUP_MENU_ITEM_LABEL))
#define XFDASHBOARD_POPUP_MENU_ITEM_LABEL_GET_CLASS(obj)	(G_TYPE_INSTANCE_GET_CLASS((obj), XFDASHBOARD_TYPE_POPUP_MENU_ITEM_LABEL, XfdashboardPopupMenuItemLabelClass))

typedef struct _XfdashboardPopupMenuItemLabel				XfdashboardPopupMenuItemLabel;
typedef struct _XfdashboardPopupMenuItemLabelClass			XfdashboardPopupMenuItemLabelClass;
typedef struct _XfdashboardPopupMenuItemLabelPrivate		XfdashboardPopupMenuItemLabelPrivate;

/**
 * XfdashboardPopupMenuItemLabel:
 *
 * The #XfdashboardPopupMenuItemLabel structure contains only private data and
 * should be accessed using the provided API
 */
struct _XfdashboardPopupMenuItemLabel
{
	/*< private >*/
	/* Parent instance */
	XfdashboardLabel							parent_instance;

	/* Private structure */
	XfdashboardPopupMenuItemLabelPrivate		*priv;
};

/**
 * XfdashboardPopupMenuItemLabelClass:
 *
 * The #XfdashboardPopupMenuItemLabelClass structure contains only private data
 */
struct _XfdashboardPopupMenuItemLabelClass
{
	/*< private >*/
	/* Parent class */
	XfdashboardLabelClass						parent_class;

	/*< public >*/
	/* Virtual functions */
};

/* Public API */
GType xfdashboard_popup_menu_item_label_get_type(void) G_GNUC_CONST;

GtkWidget* xfdashboard_popup_menu_item_label_new(void);
GtkWidget* xfdashboard_popup_menu_item_label_new_with_text(const gchar *inText);
GtkWidget* xfdashboard_popup_menu_item_label_new_with_icon(XfdashboardImageInfo *inImageInfo);
GtkWidget* xfdashboard_popup_menu_item_label_new_full(const gchar *inText, XfdashboardImageInfo *inImageInfo);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_POPUP_MENU_ITEM_LABEL__ */
