/*
 * view-modable: An interface which can be inherited by views to support
 *               selectable view modes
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

#ifndef __LIBXFDASHBOARD_VIEW_MODABLE__
#define __LIBXFDASHBOARD_VIEW_MODABLE__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <glib-object.h>

#include <libxfdashboard/focusable.h>
#include <libxfdashboard/image-info.h>
#include <libxfdashboard/view-mode.h>

G_BEGIN_DECLS

/* Interface declaration */
#define XFDASHBOARD_TYPE_VIEW_MODABLE					(xfdashboard_view_modable_get_type())
#define XFDASHBOARD_VIEW_MODABLE(obj)					(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_VIEW_MODABLE, XfdashboardViewModable))
#define XFDASHBOARD_IS_VIEW_MODABLE(obj)				(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_VIEW_MODABLE))
#define XFDASHBOARD_VIEW_MODABLE_GET_IFACE(obj)			(G_TYPE_INSTANCE_GET_INTERFACE((obj), XFDASHBOARD_TYPE_VIEW_MODABLE, XfdashboardViewModableInterface))

typedef struct _XfdashboardViewModable					XfdashboardViewModable;
typedef struct _XfdashboardViewModableInterface			XfdashboardViewModableInterface;

/**
 * XfdashboardViewModableInterface:
 * @view_mode_added: Class handler for the #XfdashboardViewModableInterface::view-mode-added signal
 * @view_mode_removed: Class handler for the #XfdashboardViewModableInterface::view-mode-removed signal
 * @view_mode_activated: Class handler for the #XfdashboardViewModableInterface::view-mode-activated signal
 * @view_mode_deactivated: Class handler for the #XfdashboardViewModableInterface::view-mode-deactived signal
 * @view_mode_changed: Class handler for the #XfdashboardViewModableInterface::view-mode-changed signal
 * @view_mode_activate: Class handler for the #XfdashboardViewModableInterface::view-mode-activate action signal
 *
 * The #XfdashboardViewModableInterface structure contains only private data
 */
struct _XfdashboardViewModableInterface
{
	/*< private >*/
	/* Parent interface */
	GTypeInterface				parent_interface;

	/*< public >*/
	/* Virtual functions */

	/* Signals */
	void (*view_mode_added)(XfdashboardViewModable *self, XfdashboardViewMode *inViewMode);
	void (*view_mode_removed)(XfdashboardViewModable *self, XfdashboardViewMode *inViewMode);

	void (*view_mode_activated)(XfdashboardViewModable *self, XfdashboardViewMode *inViewMode);
	void (*view_mode_deactivated)(XfdashboardViewModable *self, XfdashboardViewMode *inViewMode);

	void (*view_mode_changed)(XfdashboardViewModable *self, XfdashboardViewMode *inOldViewMode);

	/* Binding actions */
	gboolean (*view_mode_activate)(XfdashboardViewModable *self,
									XfdashboardFocusable *inSource,
									const gchar *inAction,
									const gchar *inDetail);
};


/* Public API */
GType xfdashboard_view_modable_get_type(void) G_GNUC_CONST;

GList* xfdashboard_view_modable_get_view_modes(XfdashboardViewModable *self);
XfdashboardViewMode* xfdashboard_view_modable_get_view_mode_by_id(XfdashboardViewModable *self,
																	const gchar *inID);
XfdashboardViewMode* xfdashboard_view_modable_add_view_mode(XfdashboardViewModable *self,
																const gchar *inID,
																const gchar *inName,
																XfdashboardImageInfo *inIcon);
void xfdashboard_view_modable_remove_view_mode(XfdashboardViewModable *self,
												XfdashboardViewMode *inViewMode);

XfdashboardViewMode* xfdashboard_view_modable_get_active_view_mode(XfdashboardViewModable *self);
void xfdashboard_view_modable_set_active_view_mode(XfdashboardViewModable *self, XfdashboardViewMode *inViewMode);

void xfdashboard_view_modable_layout_changed(XfdashboardViewModable *self);
void xfdashboard_view_modable_prepare_child(XfdashboardViewModable *self,
											GtkWidget *inChild,
											gpointer inHint);
GtkWidget* xfdashboard_view_modable_find_child(XfdashboardViewModable *self,
												GtkWidget *inChild,
												XfdashboardSelectionTarget inDirection);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_VIEW_MODABLE__ */
