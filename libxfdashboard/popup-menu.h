/*
 * popup-menu: A pop-up menu with menu items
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

#ifndef __LIBXFDASHBOARD_POPUP_MENU__
#define __LIBXFDASHBOARD_POPUP_MENU__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <libxfdashboard/actor.h>
#include <libxfdashboard/image-info.h>
#include <libxfdashboard/popup-menu-item.h>

G_BEGIN_DECLS

/* Object declaration */
#define XFDASHBOARD_TYPE_POPUP_MENU				(xfdashboard_popup_menu_get_type())
#define XFDASHBOARD_POPUP_MENU(obj)				(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_POPUP_MENU, XfdashboardPopupMenu))
#define XFDASHBOARD_IS_POPUP_MENU(obj)			(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_POPUP_MENU))
#define XFDASHBOARD_POPUP_MENU_CLASS(klass)		(G_TYPE_CHECK_CLASS_CAST((klass), XFDASHBOARD_TYPE_POPUP_MENU, XfdashboardPopupMenuClass))
#define XFDASHBOARD_IS_POPUP_MENU_CLASS(klass)	(G_TYPE_CHECK_CLASS_TYPE((klass), XFDASHBOARD_TYPE_POPUP_MENU))
#define XFDASHBOARD_POPUP_MENU_GET_CLASS(obj)	(G_TYPE_INSTANCE_GET_CLASS((obj), XFDASHBOARD_TYPE_POPUP_MENU, XfdashboardPopupMenuClass))

typedef struct _XfdashboardPopupMenu			XfdashboardPopupMenu;
typedef struct _XfdashboardPopupMenuClass		XfdashboardPopupMenuClass;
typedef struct _XfdashboardPopupMenuPrivate		XfdashboardPopupMenuPrivate;

/**
 * XfdashboardPopupMenu:
 *
 * The #XfdashboardPopupMenu structure contains only private data and
 * should be accessed using the provided API
 */
struct _XfdashboardPopupMenu
{
	/*< private >*/
	/* Parent instance */
	XfdashboardActor					parent_instance;

	/* Private structure */
	XfdashboardPopupMenuPrivate			*priv;
};

/**
 * XfdashboardPopupMenuClass:
 *
 * The #XfdashboardPopupMenuClass structure contains only private data
 */
struct _XfdashboardPopupMenuClass
{
	/*< private >*/
	/* Parent class */
	XfdashboardActorClass				parent_class;

	/*< public >*/
	/* Virtual functions */
	void (*activated)(XfdashboardPopupMenu *self);
	void (*done)(XfdashboardPopupMenu *self);
};

/* Public API */
GType xfdashboard_popup_menu_get_type(void) G_GNUC_CONST;

GtkWidget* xfdashboard_popup_menu_new(GtkWidget *inSource);

GtkWidget* xfdashboard_popup_menu_get_source(XfdashboardPopupMenu *self);
void xfdashboard_popup_menu_set_source(XfdashboardPopupMenu *self, GtkWidget *inSource);

gboolean xfdashboard_popup_menu_get_show_title(XfdashboardPopupMenu *self);
void xfdashboard_popup_menu_set_show_title(XfdashboardPopupMenu *self, gboolean inShowTitle);

const gchar* xfdashboard_popup_menu_get_title(XfdashboardPopupMenu *self);
void xfdashboard_popup_menu_set_title(XfdashboardPopupMenu *self, const gchar *inTitle);

XfdashboardImageInfo* xfdashboard_popup_menu_get_title_icon(XfdashboardPopupMenu *self);
void xfdashboard_popup_menu_set_title_icon(XfdashboardPopupMenu *self, XfdashboardImageInfo *inImageInfo);

void xfdashboard_popup_menu_add_item(XfdashboardPopupMenu *self, XfdashboardPopupMenuItem *inMenuItem);
void xfdashboard_popup_menu_insert_item_after(XfdashboardPopupMenu *self,
												 XfdashboardPopupMenuItem *inMenuItem,
												 XfdashboardPopupMenuItem *inPreviousItem);
void xfdashboard_popup_menu_insert_item_before(XfdashboardPopupMenu *self,
												 XfdashboardPopupMenuItem *inMenuItem,
												 XfdashboardPopupMenuItem *inNextItem);
void xfdashboard_popup_menu_insert_item_at_index(XfdashboardPopupMenu *self,
												 XfdashboardPopupMenuItem *inMenuItem,
												 gint inIndex);
void xfdashboard_popup_menu_remove_item(XfdashboardPopupMenu *self, XfdashboardPopupMenuItem *inMenuItem);
void xfdashboard_popup_menu_remove_all_items(XfdashboardPopupMenu *self);

void xfdashboard_popup_menu_activate(XfdashboardPopupMenu *self, gint inX, gint inY);
void xfdashboard_popup_menu_done(XfdashboardPopupMenu *self);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_POPUP_MENU__ */
