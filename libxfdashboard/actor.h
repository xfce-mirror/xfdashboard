/*
 * actor: Abstract base actor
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

#ifndef __LIBXFDASHBOARD_ACTOR__
#define __LIBXFDASHBOARD_ACTOR__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <gtk/gtk.h>

#include <libxfdashboard/action.h>
#include <libxfdashboard/content.h>
#include <libxfdashboard/layout-manager.h>
#include <libxfdashboard/stage.h>

G_BEGIN_DECLS

/* Public definitions */

/**
 * XfdashboardActorBackgroundType:
 * @XFDASHBOARD_ACTOR_BACKGROUND_TYPE_NONE: The widget will be displayed unmodified.
 * @XFDASHBOARD_ACTOR_BACKGROUND_TYPE_FILL: The widget background will be filled with a color.
 * @XFDASHBOARD_ACTOR_BACKGROUND_TYPE_BORDER: The widget will get a border.
 *
 * Determines how the background of an widget will be displayed and if it get an styled outline.
 */
typedef enum /*< flags,prefix=XFDASHBOARD_ACTOR_BACKGROUND_TYPE >*/
{
	XFDASHBOARD_ACTOR_BACKGROUND_TYPE_NONE=0,

	XFDASHBOARD_ACTOR_BACKGROUND_TYPE_FILL=1 << 0,
	XFDASHBOARD_ACTOR_BACKGROUND_TYPE_BORDER=1 << 1,
} XfdashboardActorBackgroundType;


/* Object declaration */
#define XFDASHBOARD_TYPE_ACTOR					(xfdashboard_actor_get_type())
#define XFDASHBOARD_ACTOR(obj)					(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_ACTOR, XfdashboardActor))
#define XFDASHBOARD_IS_ACTOR(obj)				(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_ACTOR))
#define XFDASHBOARD_ACTOR_CLASS(klass)			(G_TYPE_CHECK_CLASS_CAST((klass), XFDASHBOARD_TYPE_ACTOR, XfdashboardActorClass))
#define XFDASHBOARD_IS_ACTOR_CLASS(klass)		(G_TYPE_CHECK_CLASS_TYPE((klass), XFDASHBOARD_TYPE_ACTOR))
#define XFDASHBOARD_ACTOR_GET_CLASS(obj)		(G_TYPE_INSTANCE_GET_CLASS((obj), XFDASHBOARD_TYPE_ACTOR, XfdashboardActorClass))

typedef struct _XfdashboardActor				XfdashboardActor;
typedef struct _XfdashboardActorClass			XfdashboardActorClass;
typedef struct _XfdashboardActorPrivate			XfdashboardActorPrivate;

/**
 * XfdashboardActor:
 *
 * The #XfdashboardActor structure contains only private data and
 * should be accessed using the provided API
 */
struct _XfdashboardActor
{
	/*< private >*/
	/* Parent instance */
	GtkWidget					parent_instance;

	/* Private structure */
	XfdashboardActorPrivate		*priv;
};

/**
 * XfdashboardActorClass:
 * @get_preferred_width: Called to obtain the minimum and natural width of
 *   actor for the requested height.
 * @get_preferred_height: Called to obtain the minimum and natural height of
 *   actor for the requested width.
 * @allocate: Called to layout children when no layout manager was set
 * @snapshot_children: Called to snapshot the children of actor after background
 *   content and before foreground content.
 *
 * The #XfdashboardActorClass structure contains only private data
 */
struct _XfdashboardActorClass
{
	/*< private >*/
	/* Parent class */
	GtkWidgetClass				parent_class;

	/*< public >*/
	/* Virtual functions */
	void (*get_preferred_width)(XfdashboardActor *self,
								gint inForHeight,
								gint *outMinWidth,
								gint *outNaturalWidth);
	void (*get_preferred_height)(XfdashboardActor *self,
									gint inForWidth,
									gint *outMinHeight,
									gint *outNaturalHeight);

	void (*allocate)(XfdashboardActor *self,
						const GtkAllocation *inAllocation,
						gint inBaseline);

	void (*snapshot_children)(XfdashboardActor *self,
								GtkSnapshot *inSnapshot);

	/* Signals */
	void (*child_added)(XfdashboardActor *self, GtkWidget *inChild);
	void (*child_removed)(XfdashboardActor *self, GtkWidget *inChild);

	void (*enter)(XfdashboardActor *self);
	void (*leave)(XfdashboardActor *self);
};


/* Public API */
GType xfdashboard_actor_get_type(void) G_GNUC_CONST;

GtkWidget* xfdashboard_actor_new(void);

XfdashboardStage* xfdashboard_actor_get_stage(XfdashboardActor *self);

void xfdashboard_actor_add_child(XfdashboardActor *self, GtkWidget *inChild);
void xfdashboard_actor_insert_child_after(XfdashboardActor *self,
											 GtkWidget *inChild,
											 GtkWidget *inPreviousSibling);
void xfdashboard_actor_insert_child_before(XfdashboardActor *self,
											 GtkWidget *inChild,
											 GtkWidget *inNextSibling);
void xfdashboard_actor_insert_child_at_index(XfdashboardActor *self,
											 GtkWidget *inChild,
											 gint inIndex);
void xfdashboard_actor_remove_child(XfdashboardActor *self, GtkWidget *inChild);
void xfdashboard_actor_remove_all_children(XfdashboardActor *self);
gboolean xfdashboard_actor_contains_child(XfdashboardActor *self, GtkWidget *inDescendant);

XfdashboardLayoutManager* xfdashboard_actor_get_layout_manager(XfdashboardActor *self);
void xfdashboard_actor_set_layout_manager(XfdashboardActor *self, XfdashboardLayoutManager *inManager);

GtkSizeRequestMode xfdashboard_actor_get_request_mode(XfdashboardActor *self);
void xfdashboard_actor_set_request_mode(XfdashboardActor *self, GtkSizeRequestMode inRequestMode);

gboolean xfdashboard_actor_get_fixed_position_set(XfdashboardActor *self);
void xfdashboard_actor_set_fixed_position_set(XfdashboardActor *self, gboolean inSet);
gint xfdashboard_actor_get_fixed_x(XfdashboardActor *self);
void xfdashboard_actor_set_fixed_x(XfdashboardActor *self, gint inX);
gint xfdashboard_actor_get_fixed_y(XfdashboardActor *self);
void xfdashboard_actor_set_fixed_y(XfdashboardActor *self, gint inY);

gboolean xfdashboard_actor_get_fixed_size_set(XfdashboardActor *self);
void xfdashboard_actor_set_fixed_size_set(XfdashboardActor *self, gboolean inSet);
gint xfdashboard_actor_get_fixed_width(XfdashboardActor *self);
void xfdashboard_actor_set_fixed_width(XfdashboardActor *self, gint inWidth);
gint xfdashboard_actor_get_fixed_height(XfdashboardActor *self);
void xfdashboard_actor_set_fixed_height(XfdashboardActor *self, gint inHeight);

void xfdashboard_actor_set_padding(XfdashboardActor *self, gint inPadding);
gint xfdashboard_actor_get_padding_left(XfdashboardActor *self);
void xfdashboard_actor_set_padding_left(XfdashboardActor *self, gint inPadding);
gint xfdashboard_actor_get_padding_right(XfdashboardActor *self);
void xfdashboard_actor_set_padding_right(XfdashboardActor *self, gint inPadding);
gint xfdashboard_actor_get_padding_top(XfdashboardActor *self);
void xfdashboard_actor_set_padding_top(XfdashboardActor *self, gint inPadding);
gint xfdashboard_actor_get_padding_bottom(XfdashboardActor *self);
void xfdashboard_actor_set_padding_bottom(XfdashboardActor *self, gint inPadding);

gboolean xfdashboard_actor_has_clip(XfdashboardActor *self);
gboolean xfdashboard_actor_get_clip(XfdashboardActor *self,
									GdkRectangle *outClip);
void xfdashboard_actor_set_clip(XfdashboardActor *self,
								GdkRectangle *inClip);

XfdashboardContent* xfdashboard_actor_get_content(XfdashboardActor *self);
void xfdashboard_actor_set_content(XfdashboardActor *self, XfdashboardContent *inContent);
XfdashboardContentFitting xfdashboard_actor_get_content_fitting(XfdashboardActor *self);
void xfdashboard_actor_set_content_fitting(XfdashboardActor *self, XfdashboardContentFitting inFitting);
gfloat xfdashboard_actor_get_content_x_align(XfdashboardActor *self);
void xfdashboard_actor_set_content_x_align(XfdashboardActor *self, gfloat inAlign);
gfloat xfdashboard_actor_get_content_y_align(XfdashboardActor *self);
void xfdashboard_actor_set_content_y_align(XfdashboardActor *self, gfloat inAlign);

void xfdashboard_actor_add_action(XfdashboardActor *self, XfdashboardAction *inAction);
void xfdashboard_actor_remove_action(XfdashboardActor *self, XfdashboardAction *inAction);
GList* xfdashboard_actor_get_actions(XfdashboardActor *self);
void xfdashboard_actor_clear_actions(XfdashboardActor *self);

gboolean xfdashboard_actor_should_layout(GtkWidget *inWidget);
void xfdashboard_actor_queue_redraw(GtkWidget *inWidget);
void xfdashboard_actor_queue_resize(GtkWidget *inWidget);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_ACTOR__ */
