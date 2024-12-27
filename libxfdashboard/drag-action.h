/*
 * drag-action: An action handling dragging a widget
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

#ifndef __LIBXFDASHBOARD_DRAG_ACTION__
#define __LIBXFDASHBOARD_DRAG_ACTION__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <libxfdashboard/action.h>
#include <libxfdashboard/image-info.h>

#include <gtk/gtk.h>

G_BEGIN_DECLS

/* Object declaration */
#define XFDASHBOARD_TYPE_DRAG_ACTION				(xfdashboard_drag_action_get_type())
#define XFDASHBOARD_DRAG_ACTION(obj)				(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_DRAG_ACTION, XfdashboardDragAction))
#define XFDASHBOARD_IS_DRAG_ACTION(obj)				(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_DRAG_ACTION))
#define XFDASHBOARD_DRAG_ACTION_CLASS(klass)		(G_TYPE_CHECK_CLASS_CAST((klass), XFDASHBOARD_TYPE_DRAG_ACTION, XfdashboardDragActionClass))
#define XFDASHBOARD_IS_DRAG_ACTION_CLASS(klass)		(G_TYPE_CHECK_CLASS_TYPE((klass), XFDASHBOARD_TYPE_DRAG_ACTION))
#define XFDASHBOARD_DRAG_ACTION_GET_CLASS(obj)		(G_TYPE_INSTANCE_GET_CLASS((obj), XFDASHBOARD_TYPE_DRAG_ACTION, XfdashboardDragActionClass))

typedef struct _XfdashboardDragAction				XfdashboardDragAction;
typedef struct _XfdashboardDragActionClass			XfdashboardDragActionClass;
typedef struct _XfdashboardDragActionPrivate		XfdashboardDragActionPrivate;

/**
 * XfdashboardDragAction:
 *
 * The #XfdashboardDragAction structure contains only private data and
 * should be accessed using the provided API
 */
struct _XfdashboardDragAction
{
	/*< private >*/
	/* Parent instance */
	XfdashboardAction				parent_instance;

	/* Private structure */
	XfdashboardDragActionPrivate	*priv;
};

/**
 * XfdashboardDragActionClass:
 * @drag_begin: Class handler for the #XfdashboardDragActionClass::drag-begin signal
 * @drag_end: Class handler for the #XfdashboardDragActionClass::drag-end signal
 * @drag_cancel: Class handler for the #XfdashboardDragActionClass::drag-cancel signal
 * @drag_progress: Class handler for the #XfdashboardDragActionClass::drag-progress signal
 *
 * The #XfdashboardDragActionClass structure contains only private data
 */
struct _XfdashboardDragActionClass
{
	/*< private >*/
	/* Parent class */
	XfdashboardActionClass			parent_class;

	/*< public >*/
	/* Virtual functions */
	void (*drag_begin)(XfdashboardDragAction *self, GtkWidget *inWidget, gint inStartX, gint inStartY);
	void (*drag_end)(XfdashboardDragAction *self, GtkWidget *inWidget, gint inEndX, gint inEndY);
	void (*drag_cancel)(XfdashboardDragAction *self, GtkWidget *inWidget, gint inEndX, gint inEndY);
	void (*drag_progress)(XfdashboardDragAction *self, GtkWidget *inWidget, gint inOffsetX, gint inOffsetY);
};

/* Public API */
GType xfdashboard_drag_action_get_type(void) G_GNUC_CONST;

XfdashboardAction* xfdashboard_drag_action_new(void);
XfdashboardAction* xfdashboard_drag_action_new_with_source(GtkWidget *inSource);

GtkWidget* xfdashboard_drag_action_get_source(XfdashboardDragAction *self);

GtkWidget* xfdashboard_drag_action_get_dragged_widget(XfdashboardDragAction *self);

XfdashboardImageInfo* xfdashboard_drag_action_get_drag_icon(XfdashboardDragAction *self);
void xfdashboard_drag_action_set_drag_icon(XfdashboardDragAction *self, XfdashboardImageInfo *inImageInfo);
gint xfdashboard_drag_action_get_drag_icon_size(XfdashboardDragAction *self);
void xfdashboard_drag_action_set_drag_icon_size(XfdashboardDragAction *self, gint inSize);
gboolean xfdashboard_drag_action_get_drag_icon_visible(XfdashboardDragAction *self);
void xfdashboard_drag_action_set_drag_icon_visible(XfdashboardDragAction *self, gboolean inVisible);

void xfdashboard_drag_action_get_motion_coords(XfdashboardDragAction *self, gint *outX, gint *outY);
void xfdashboard_drag_action_get_motion_delta(XfdashboardDragAction *self, gint *outX, gint *outY);

void xfdashboard_drag_action_get_drag_threshold(XfdashboardDragAction *self,
												gint *outThresholdX,
												gint *outThresholdY);
void xfdashboard_drag_action_set_drag_threshold(XfdashboardDragAction *self,
												gint inThresholdX,
												gint inThresholdY);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_DRAG_ACTION__ */
