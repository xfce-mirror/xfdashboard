/*
 * view-embeddable: A view embedding interface 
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

#ifndef __LIBXFDASHBOARD_VIEW_EMBEDDABLE__
#define __LIBXFDASHBOARD_VIEW_EMBEDDABLE__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <gtk/gtk.h>

#include <libxfdashboard/view.h>

G_BEGIN_DECLS

/* Interface declaration */
#define XFDASHBOARD_TYPE_VIEW_EMBEDDABLE				(xfdashboard_view_embeddable_get_type())
#define XFDASHBOARD_VIEW_EMBEDDABLE(obj)				(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_VIEW_EMBEDDABLE, XfdashboardViewEmbeddable))
#define XFDASHBOARD_IS_VIEW_EMBEDDABLE(obj)				(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_VIEW_EMBEDDABLE))
#define XFDASHBOARD_VIEW_EMBEDDABLE_GET_IFACE(obj)		(G_TYPE_INSTANCE_GET_INTERFACE((obj), XFDASHBOARD_TYPE_VIEW_EMBEDDABLE, XfdashboardViewEmbeddableInterface))

typedef struct _XfdashboardViewEmbeddable				XfdashboardViewEmbeddable;
typedef struct _XfdashboardViewEmbeddableInterface		XfdashboardViewEmbeddableInterface;

/**
 * XfdashboardViewEmbeddableInterface:
 * @get_views: Virtual function to get list of views of a view-embeddable actor
 * @has_view: Virtual function to determine if a specific view exists at a view-embeddable actor
 * @get_active_view: Virtual function to get current active view of a view-embeddable actor
 * @set_active_view: Virtual function to set current active view at a view-embeddable actor
 * @scroll_to: Virtual function to set scrolling offset at a view-embeddable actor
 * @need_scroll_for_child: Virtual function to determine if a scrolling offset is needed for a child of a view-embeddable actor
 * @child_ensure_visible: Virtual function to ensure a child is visible by scrolling at a view-embeddable actor
 * @views_changed: Class handler for the #XfdashboardViewEmbeddableInterface::views-changed signal
 * @active_view_changed: Class handler for the #XfdashboardViewEmbeddableInterface::active-view-changed signal
 *
 * The #XfdashboardViewEmbeddableInterface structure contains only private data
 */
struct _XfdashboardViewEmbeddableInterface
{
	/*< private >*/
	/* Parent interface */
	GTypeInterface				parent_interface;

	/*< public >*/
	/* Virtual functions */
	GList* (*get_views)(XfdashboardViewEmbeddable *self);
	gboolean (*has_view)(XfdashboardViewEmbeddable *self, XfdashboardView *inView);

	XfdashboardView* (*get_active_view)(XfdashboardViewEmbeddable *self);
	void (*set_active_view)(XfdashboardViewEmbeddable *self, XfdashboardView *inView);

	void (*scroll_to)(XfdashboardViewEmbeddable *self,
						XfdashboardView *inView,
						gint inX,
						gint inY);
	gboolean (*need_scroll_for_child)(XfdashboardViewEmbeddable *self,
										XfdashboardView *inView,
										GtkWidget *inChild,
										gint *outX,
										gint *outY);
	gboolean (*child_ensure_visible)(XfdashboardViewEmbeddable *self,
										XfdashboardView *inView,
										GtkWidget *inChild);

	/* Signals */
	void (*views_changed)(XfdashboardViewEmbeddable *self);
	void (*active_view_changed)(XfdashboardViewEmbeddable *self);
};


/* Public API */
GType xfdashboard_view_embeddable_get_type(void) G_GNUC_CONST;

GList* xfdashboard_view_embeddable_get_views(XfdashboardViewEmbeddable *self);
gboolean xfdashboard_view_embeddable_has_view(XfdashboardViewEmbeddable *self, XfdashboardView *inView);

XfdashboardView* xfdashboard_view_embeddable_get_active_view(XfdashboardViewEmbeddable *self);
void xfdashboard_view_embeddable_set_active_view(XfdashboardViewEmbeddable *self, XfdashboardView *inView);

void xfdashboard_view_embeddable_scroll_to(XfdashboardViewEmbeddable *self,
											XfdashboardView *inView,
											gint inX,
											gint inY);
gboolean xfdashboard_view_embeddable_need_scroll_for_child(XfdashboardViewEmbeddable *self,
															XfdashboardView *inView,
															GtkWidget *inChild,
															gint *outX,
															gint *outY);
gboolean xfdashboard_view_embeddable_child_ensure_visible(XfdashboardViewEmbeddable *self,
															XfdashboardView *inView,
															GtkWidget *inChild);

void xfdashboard_view_embeddable_views_changed(XfdashboardViewEmbeddable *self);
void xfdashboard_view_embeddable_active_view_changed(XfdashboardViewEmbeddable *self);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_VIEW_EMBEDDABLE__ */
