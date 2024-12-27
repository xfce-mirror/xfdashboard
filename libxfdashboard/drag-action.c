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

/**
 * SECTION:drag-action
 * @short_description: A action handling the drag of drag'n'drop
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardDragAction is a sub-class of #XfdashboardAction that implements
 * all the necessary logic for dragging widgets.
 *
 * The #XfdashboardDragAction will signal the begin and the end of a dragging
 * through the #XfdashboardDragAction::drag-begin and
 * #XfdashboardDragAction::drag-end or #XfdashboardDragAction::drag-cancel
 * signals, respectively. Each pointer motion during a drag will also result in
 * the #XfdashboardDragAction::drag-progress signal to be emitted.
 *
 * To visualize a running drag action, it is also possible to set an icon as
 * drag handle through xfdashboard_drag_action_set_icon() and
 * xfdashboard_drag_action_set_icon_size().
 *
 * It is also possible to set a different source widget as the one this action
 * is bound to. Therefore the #XfdashboardDragAction action must be created
 * by calling xfdashboard_drag_action_new_with_source(). The source can be
 * retrieved with xfdashboard_drag_action_get_source(). If no source was set
 * at creation time the dragged actor will be returned instead.
 *
 * The dragged actor should be retrieved by calling
 * xfdashboard_drag_action_get_dragged_widget() as it will return the correct
 * widget, even - although unusual - if the action was bound to a different
 * widget during drag.
 *
 * The simplest usage of #XfdashboardDragAction consists in adding it to
 * a #GtkWidget and setting it as sensitive; for instance, the following
 * code:
 *
 * |[<!-- language="C" -->
 *   XfdashboardAction *action;
 *
 *   action=xfdashboard_drag_action_new();
 *   xfdashboard_actor_add_action(actor, action);
 *   gtk_widget_set_sensitive(actor, TRUE);
 * ]|
 *
 * Remember that no drag handle will be drawn with this simple code above.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/drag-action.h>

#include <glib/gi18n-lib.h>
#include <math.h>

#include <libxfdashboard/drop-action.h>
#include <libxfdashboard/label.h>
#include <libxfdashboard/marshal.h>
#include <libxfdashboard/stylable.h>
#include <libxfdashboard/utils.h>
#include <libxfdashboard/debug.h>


/* Forward declarations */
static gboolean _xfdashboard_drag_action_on_drag_update(XfdashboardDragAction *self,
														GdkEvent *inEvent,
														gpointer inUserData);


/* Define this class in GObject system */
struct _XfdashboardDragActionPrivate
{
	/* Properties related */
	GtkWidget				*source;
	XfdashboardImageInfo	*dragImageInfo;
	gint					dragIconSize;
	gboolean				dragIconVisible;
	gint					thresholdX;
	gint					thresholdY;

	/* Instance related */
	GtkGesture				*dragAction;
	GdkDrag					*dragContext;
	GdkSurface				*dragContextSurface;
	guint					dragMotionEventSignalID;
	guint					dragEndDropSignalID;
	guint 					dragEndCancelSignalID;
	gint					dragStartX, dragStartY;
	gint					dragLastMotionX, dragLastMotionY;
	gint					dragLastMotionDeltaX, dragLastMotionDeltaY;
	gboolean				dragBeginEmitted;
	gboolean				dragCancelled;

	GtkWidget				*draggedWidget;
	guint					draggedWidgetDestroySignalID;

	GSList					*targets;
	XfdashboardDropAction	*lastDropTarget;
};

G_DEFINE_TYPE_WITH_PRIVATE(XfdashboardDragAction,
							xfdashboard_drag_action,
							XFDASHBOARD_TYPE_ACTION)

/* Properties */
enum
{
	PROP_0,

	PROP_SOURCE,
	PROP_SOURCE_SET,
	PROP_DRAG_ICON,
	PROP_DRAG_ICON_SIZE,
	PROP_DRAG_ICON_VISIBLE,
	PROP_DRAG_THRESHOLD_X,
	PROP_DRAG_THRESHOLD_Y,

	PROP_LAST
};

GParamSpec* XfdashboardDragActionProperties[PROP_LAST]={ 0, };

/* Signals */
enum
{
	SIGNAL_DRAG_BEGIN,
	SIGNAL_DRAG_END,
	SIGNAL_DRAG_CANCEL,
	SIGNAL_DRAG_PROGRESS,

	SIGNAL_LAST
};

static guint XfdashboardDragActionSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Get the threshold in x and y coordinates either from properties or from
 * GTK+ settings.
 */
static void _xfdashboard_drag_action_get_threshold(XfdashboardDragAction *self,
													gint *outThresholdX,
													gint *outThresholdY)
{
	XfdashboardDragActionPrivate	*priv;
	GtkSettings						*gtkSettings;
	gint							defaultThreshold;
	gint							thresholdX;
	gint							thresholdY;

	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(self));

	priv=self->priv;

	/* Get default threshold from GTK+ settings */
	gtkSettings=gtk_settings_get_default();
	g_object_get(gtkSettings, "gtk-dnd-drag-threshold", &defaultThreshold, NULL);

	/* Setup threshold in x coordinate either from properties or GTK+*/
	if(priv->thresholdX<0) thresholdX=defaultThreshold;
		else thresholdX=priv->thresholdX;

	/* Setup threshold in y coordinate either from properties or GTK+*/
	if(priv->thresholdY<0) thresholdY=defaultThreshold;
		else thresholdY=priv->thresholdY;

	/* Store result */
	if(outThresholdX) *outThresholdX=thresholdX;
	if(outThresholdY) *outThresholdY=thresholdY;
}

/* Set source widget */
static void _xfdashboard_drag_action_set_source(XfdashboardDragAction *self, GtkWidget *inSource)
{
	XfdashboardDragActionPrivate	*priv;
	gboolean						wasSet, isSet;

	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(self));
	g_return_if_fail(inSource==NULL || GTK_IS_WIDGET(inSource));

	priv=self->priv;

	/* Set value if changed */
	if(priv->source!=inSource)
	{
		wasSet=FALSE;
		isSet=FALSE;

		/* Release old source widget */
		if(priv->source)
		{
			/* Remember that an old source widget was set */
			wasSet=TRUE;

			/* Release source widget */
			g_object_unref(priv->source);
			priv->source=NULL;
		}

		/* Set new source widget */
		if(inSource)
		{
			/* Set source widget */
			priv->source=GTK_WIDGET(g_object_ref(inSource));

			/* Set flags that a new source widget was set */
			isSet=TRUE;
		}

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardDragActionProperties[PROP_SOURCE]);
		if(wasSet!=isSet) g_object_notify_by_pspec(G_OBJECT(self), XfdashboardDragActionProperties[PROP_SOURCE_SET]);
	}
}

/* Sort drop action targets */
static gboolean _xfdashboard_drag_action_box_contains_point(gint inBoxX1,
															gint inBoxY1,
															gint inBoxX2,
															gint inBoxY2,
															gint inPointX,
															gint inPointY)
{
	return(inPointX>=inBoxX1 && inPointX<=inBoxX2 && inPointY>=inBoxY1 && inPointY<=inBoxY2);
}

static gint _xfdashboard_drag_action_sort_targets_callback(gconstpointer inLeft, gconstpointer inRight)
{
	GtkWidget			*widget[2];
	gint				left[2], right[2], top[2], bottom[2];
	gint				counted[2], countedDiff;
	gint				i, x, y;

	g_return_val_if_fail(XFDASHBOARD_IS_DROP_ACTION(inLeft) && XFDASHBOARD_IS_DROP_ACTION(inRight), 0);

	widget[0]=xfdashboard_action_get_widget(XFDASHBOARD_ACTION(inLeft));
	widget[1]=xfdashboard_action_get_widget(XFDASHBOARD_ACTION(inRight));


	/* Return -1 if widget in inLeft should be inserted before widget in inRight
	 * and return 1 if otherwise. If both widgets can be handled equal then
	 * return 0. But how to decide?
	 * The widget with the most edge points within the other widget (overlap)
	 * should be inserted before. Edge points are: [left,top], [right,top],
	 * [left,bottom] and [right, bottom].
	 */
	for(i=0; i<2; i++)
	{
		xfdashboard_transform_coords_from_widget_to_stage(widget[i], 0, 0, &x, &y);
		left[i]=x;
		top[i]=y;
		right[i]=left[i]+gtk_widget_get_width(widget[i]);
		bottom[i]=top[i]+gtk_widget_get_height(widget[i]);
	}

	for(i=0; i<2; i++)
	{
		counted[i]=0;
		if(_xfdashboard_drag_action_box_contains_point(left[i], top[i], right[i], bottom[i], left[1-i], top[1-i])) counted[i]++;
		if(_xfdashboard_drag_action_box_contains_point(left[i], top[i], right[i], bottom[i], right[1-i], top[1-i])) counted[i]++;
		if(_xfdashboard_drag_action_box_contains_point(left[i], top[i], right[i], bottom[i], left[1-i], bottom[1-i])) counted[i]++;
		if(_xfdashboard_drag_action_box_contains_point(left[i], top[i], right[i], bottom[i], right[1-i], bottom[1-i])) counted[i]++;
	}

	countedDiff=counted[0]-counted[1];
	if(countedDiff!=0) return(countedDiff);

	/* If we get here, both are equal and we return 0 here */
	return(0);
}

static void _xfdashboard_drag_action_sort_targets(XfdashboardDragAction *self)
{
	XfdashboardDragActionPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(self));

	priv=self->priv;

	/* Sort targets */
	priv->targets=g_slist_sort(priv->targets, _xfdashboard_drag_action_sort_targets_callback);
}

/* Allocation of a drop target changed */
// TODO: static void _xfdashboard_drag_on_drop_target_allocation_changed(XfdashboardDragAction *self,
																// TODO: GdkRectangle *inAllocation,
																// TODO: gpointer inUserData)
// TODO: {
	// TODO: g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(self));

	// TODO: /* Resort list as overlapping of widgets might have changed */
	// TODO: _xfdashboard_drag_action_sort_targets(self);
// TODO: }

/* Find drop target at position */
static XfdashboardDropAction* _xfdashboard_drag_action_find_drop_target_at_coord(XfdashboardDragAction *self,
																					gint inStageX,
																					gint inStageY)
{
	XfdashboardDragActionPrivate	*priv;
	GSList							*iter;
	XfdashboardDropAction			*dropAction;
	GtkWidget						*widget;
	gint							widgetX, widgetY;

	g_return_val_if_fail(XFDASHBOARD_IS_DRAG_ACTION(self), NULL);

	priv=self->priv;

	/* Iterate through iter and return first drop target in iter
	 * where coordinates fit in.
	 */
	for(iter=priv->targets; iter; iter=g_slist_next(iter))
	{
		/* Get currently iterated action */
		if(!iter->data || !XFDASHBOARD_IS_DROP_ACTION(iter->data)) continue;
		dropAction=XFDASHBOARD_DROP_ACTION(iter->data);

		/* Get widget of drop action */
		widget=xfdashboard_action_get_widget(XFDASHBOARD_ACTION(dropAction));
		if(G_UNLIKELY(!widget)) continue;

		/* Get bounding box of action's widget in stage coordinates and check
		 * if tranformed widget coordinates fit in widget.
		 */
		if(xfdashboard_transform_coords_from_stage_to_widget(widget, inStageX, inStageY, &widgetX, &widgetY) &&
			gtk_widget_contains(widget, widgetX, widgetY))
		{
			return(dropAction);
		}
	}

	/* If we get here no drop target was found */
	return(NULL);
}

/* The dragged widget is going to be destroy. Cancel drag action */
static void _xfdashboard_drag_action_on_dragged_widget_destroyed(XfdashboardDragAction *self,
																	gpointer inUserData)
{
	XfdashboardDragActionPrivate	*priv;
	gdouble							deltaX, deltaY;

	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(self));

	priv=self->priv;

	/* Remove signal from dragged widget although it is going to be destroyed now */
	g_signal_handler_disconnect(priv->draggedWidget, priv->draggedWidgetDestroySignalID);
	priv->draggedWidgetDestroySignalID=0;

	/* Mark drag action being cancelled */
	priv->dragCancelled=TRUE;

	/* Emit "drag-end" signal */
	deltaX=priv->dragLastMotionX-priv->dragStartX;
	deltaY=priv->dragLastMotionY-priv->dragStartY;
	g_signal_emit_by_name(self, "drag-end", priv->draggedWidget, deltaX, deltaY, 0, NULL);

	XFDASHBOARD_DEBUG(self, ACTION,
						"Drag marked cancelled because the dragged widget %s was destroyed",
						G_OBJECT_TYPE_NAME(priv->draggedWidget));
}

/* Dragging of widget ended */
static void _xfdashboard_drag_action_emit_end(XfdashboardDragAction *self)
{
	XfdashboardDragActionPrivate	*priv;
	GSList							*iter;
	XfdashboardDropAction			*dropTarget;
	gint							dropX, dropY;
	gboolean						canDrop;

	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(self));

g_message("%s: HANDLING 'on-drag-end'", __FUNCTION__);

	priv=self->priv;
	canDrop=FALSE;
	dropTarget=NULL;

	/* Hold a reference on ourselve as the widget where we are bound to may be
	 * destroyed in this function. We need to keep alive this action until
	 * function ends.
	 */
	g_object_ref(self);

	/* Unset styles */
	if(priv->source && XFDASHBOARD_IS_STYLABLE(priv->source))
	{
		xfdashboard_stylable_remove_class(XFDASHBOARD_STYLABLE(priv->source), "drag-source");
	}

	if(priv->draggedWidget && XFDASHBOARD_IS_STYLABLE(priv->draggedWidget))
	{
		xfdashboard_stylable_remove_class(XFDASHBOARD_STYLABLE(priv->draggedWidget), "drag-source");
		xfdashboard_stylable_remove_class(XFDASHBOARD_STYLABLE(priv->draggedWidget), "dragged");
	}

	/* Remove 'destroy' signal handler on dragged widget */
	if(priv->draggedWidgetDestroySignalID)
	{
		g_signal_handler_disconnect(priv->draggedWidget, priv->draggedWidgetDestroySignalID);
		priv->draggedWidgetDestroySignalID=0;
	}

	/* Remove our listerners for allocation changes and unset styles */
	for(iter=priv->targets; iter; iter=g_slist_next(iter))
	{
		XfdashboardAction			*target;
		GtkWidget					*widget;

		/* Get currently iterated drop target */
		if(!iter->data || !XFDASHBOARD_IS_ACTION(iter->data)) continue;
		target=XFDASHBOARD_ACTION(iter->data);

		/* Get widget of currently iterated drop target */
		widget=xfdashboard_action_get_widget(target);
		if(G_UNLIKELY(!widget)) continue;

		/* Unset styles */
		xfdashboard_stylable_remove_class(XFDASHBOARD_STYLABLE(widget), "drop-target");
		xfdashboard_stylable_remove_pseudo_class(XFDASHBOARD_STYLABLE(widget), "active");

		/* Remove signal handler */
		// TODO: g_signal_handlers_disconnect_by_func(widget, G_CALLBACK(_xfdashboard_drag_on_drop_target_allocation_changed), self);
	}

	/* Find drop target at stage coordinate if dragged widget was not destroyed
	 * and if drag really has begun.
	 */
	if(!priv->dragCancelled &&
		priv->dragBeginEmitted)
	{
		dropTarget=_xfdashboard_drag_action_find_drop_target_at_coord(self, priv->dragLastMotionX, priv->dragLastMotionY);
		XFDASHBOARD_DEBUG(self, ACTION,
							"Drag action %s for widget %s and source %s was not cancelled, found drop target %s with widget %s for stage coordinates [%d,%d]",
							G_OBJECT_TYPE_NAME(self),
							G_OBJECT_TYPE_NAME(priv->draggedWidget),
							priv->source ? G_OBJECT_TYPE_NAME(priv->source) : "<nil>",
							dropTarget ? G_OBJECT_TYPE_NAME(dropTarget) : "<nil>",
							xfdashboard_action_get_widget(XFDASHBOARD_ACTION(dropTarget)) ? G_OBJECT_TYPE_NAME(xfdashboard_action_get_widget(XFDASHBOARD_ACTION(dropTarget))) : "<nil>",
							priv->dragLastMotionX, priv->dragLastMotionY);
	}

	/* If drop target was found, check if we are allowed to drop on it. */
	if(dropTarget)
	{
		/* Transform event coordinates relative to drop target */
		xfdashboard_transform_coords_from_stage_to_widget(xfdashboard_action_get_widget(XFDASHBOARD_ACTION(dropTarget)),
															priv->dragLastMotionX, priv->dragLastMotionY,
															&dropX, &dropY);

		/* Ask drop target if we are allowed to drop dragged widget on it */
		g_signal_emit_by_name(dropTarget, "can-drop", self, dropX, dropY, &canDrop);
	}

	/* If we cannot drop the draggged widget emit "drag-cancel" on dragged widget */
	if(!canDrop)
	{
		g_signal_emit(self, XfdashboardDragActionSignals[SIGNAL_DRAG_CANCEL], 0, priv->draggedWidget, priv->dragLastMotionX, priv->dragLastMotionY);
	}

	/* Iterate through list of drop targets to emit the "end" signal to the ones
	* on which the dragged widget will not be drop (either they were not the target
	* or it did not allow to drop on it). The real drop target gets the "drop"
	* signal.
	*/
	for(iter=priv->targets; iter; iter=g_slist_next(iter))
	{
		XfdashboardDropAction		*target;
		GtkWidget					*targetWidget;

		/* Get currently iterated drop target */
		if(!iter->data || !XFDASHBOARD_IS_DROP_ACTION(iter->data)) continue;
		target=XFDASHBOARD_DROP_ACTION(iter->data);

		/* Get widget of drop target */
		targetWidget=xfdashboard_action_get_widget(XFDASHBOARD_ACTION(target));

		/* Emit "drop" on found drop target under pointer if it can handle it,
		 * otherwise emit just "end".
		 */
		if(canDrop && target==dropTarget)
		{
			g_signal_emit_by_name(target, "drop", self, dropX, dropY, NULL);
			XFDASHBOARD_DEBUG(self, ACTION,
								"Emit 'drop' on drop action %s with target %s for drag action %s with widget %s and source %s",
								G_OBJECT_TYPE_NAME(target),
								targetWidget ? G_OBJECT_TYPE_NAME(targetWidget) : "<nil>",
								G_OBJECT_TYPE_NAME(self),
								G_OBJECT_TYPE_NAME(priv->draggedWidget),
								priv->source ? G_OBJECT_TYPE_NAME(priv->source) : "<nil>");
		}
			else
			{
				g_signal_emit_by_name(target, "end", self, NULL);
				XFDASHBOARD_DEBUG(self, ACTION,
									"Emit 'end' on drop action %s with target %s for drag action %s with widget %s and source %s",
									G_OBJECT_TYPE_NAME(target),
									targetWidget ? G_OBJECT_TYPE_NAME(targetWidget) : "<nil>",
									G_OBJECT_TYPE_NAME(self),
									G_OBJECT_TYPE_NAME(priv->draggedWidget),
									priv->source ? G_OBJECT_TYPE_NAME(priv->source) : "<nil>");
			}
	}

	/* End drag context */
	if(priv->dragContext)
	{
		/* End the drag */
		g_signal_handler_disconnect(priv->dragContext, priv->dragEndDropSignalID);
		priv->dragEndDropSignalID=0;

		g_signal_handler_disconnect(priv->dragContext, priv->dragEndCancelSignalID);
		priv->dragEndCancelSignalID=0;

		g_signal_handler_disconnect(priv->dragContextSurface, priv->dragMotionEventSignalID);
		priv->dragMotionEventSignalID=0;
		priv->dragContextSurface=NULL;

		gdk_drag_drop_done(priv->dragContext, canDrop);

		/* Release allocated resources */
		g_object_unref(priv->dragContext);
		priv->dragContext=NULL;
	}

	/* Emit "drag-end" signal before we release all references but only if we
	 * emitted the 'drag-begin' signal.
	 */
	if(priv->dragBeginEmitted)
	{
		g_signal_emit(self, XfdashboardDragActionSignals[SIGNAL_DRAG_END], 0, priv->draggedWidget, priv->dragLastMotionX, priv->dragLastMotionY);
	}

	/* Forget dragged widget as dragging has ended now */
	priv->draggedWidget=NULL;

	/* Free list of drop targets and unref each drop target */
	if(priv->targets) g_slist_free_full(priv->targets, g_object_unref);
	priv->targets=NULL;

	/* Reset variables */
	priv->lastDropTarget=NULL;
	priv->dragStartX=0;
	priv->dragStartY=0;
	priv->dragLastMotionX=0;
	priv->dragLastMotionY=0;
	priv->dragLastMotionDeltaX=0;
	priv->dragLastMotionDeltaY=0;
	priv->dragBeginEmitted=FALSE;
	priv->dragCancelled=FALSE;

	/* Release the reference we took at function beginning */
	g_object_unref(self);
}

/* Drag ended because drop was performed or cancelled */
static void _xfdashboard_drag_action_on_drag_preend_drop(XfdashboardDragAction *self, gpointer inUserData)
{
	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(self));

	/* End drag now */
	_xfdashboard_drag_action_emit_end(self);
}

static void _xfdashboard_drag_action_on_drag_preend_cancel(XfdashboardDragAction *self, GdkDragCancelReason inReason, gpointer inUserData)
{
	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(self));

	/* End drag now */
	_xfdashboard_drag_action_emit_end(self);
}

/* Emit beginning of drag and set up for drag */
static void _xfdashboard_drag_action_emit_begin(XfdashboardDragAction *self)
{
	XfdashboardDragActionPrivate	*priv;
	GdkDevice						*device;
	GdkSeat							*seat;
	GdkDevice						*pointer;
	GtkNative						*native;
	graphene_point_t				startPoint;
	gdouble							pointerX, pointerY;
	GdkContentProvider				*content;
	GtkWidget						*dragHandle;
	GtkWidget						*dragIcon;
	GSList							*iter;

g_message("%s: EMITTING 'drag-begin'", __FUNCTION__);

	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(self));
	g_return_if_fail(self->priv->dragBeginEmitted==FALSE);

	priv=self->priv;

	/* Remember dragged widget while dragging and listen to possible 'destroy'
	 * signal emissions
	 */
	priv->draggedWidget=xfdashboard_action_get_widget(XFDASHBOARD_ACTION(self));
	priv->draggedWidgetDestroySignalID=g_signal_connect_swapped(priv->draggedWidget,
																"destroy",
																G_CALLBACK(_xfdashboard_drag_action_on_dragged_widget_destroyed),
																self);

	/* Emit "drag-begin" signal before we set up everything */
	priv->dragBeginEmitted=TRUE;
	g_signal_emit(self, XfdashboardDragActionSignals[SIGNAL_DRAG_BEGIN], 0, priv->draggedWidget, priv->dragStartX, priv->dragStartY);

	/* Set up drag context */
	device=gtk_gesture_get_device(GTK_GESTURE(priv->dragAction));
	seat=gdk_device_get_seat(device);

	if(device==gdk_seat_get_keyboard(seat)) pointer=gdk_seat_get_pointer(seat);
		else pointer=device;

	native=gtk_widget_get_native(priv->draggedWidget);
	priv->dragContextSurface=gtk_native_get_surface(native);

	if(!gtk_widget_compute_point(priv->draggedWidget,
									GTK_WIDGET(native),
									&GRAPHENE_POINT_INIT(priv->dragStartX, priv->dragStartY),
									&startPoint))
	{
		return;
	}
	gdk_surface_get_device_position(priv->dragContextSurface, pointer, &pointerX, &pointerY, NULL);

	content=gdk_content_provider_new_typed(XFDASHBOARD_TYPE_DRAG_ACTION, self);
	priv->dragContext=gdk_drag_begin(priv->dragContextSurface,
										pointer,
										content,
										GDK_ACTION_COPY,
										round(pointerX-startPoint.x), round(pointerY-startPoint.y));
	g_object_unref(content);

	priv->dragMotionEventSignalID=g_signal_connect_swapped(priv->dragContextSurface, "event", G_CALLBACK(_xfdashboard_drag_action_on_drag_update), self);
	priv->dragEndDropSignalID=g_signal_connect_swapped(priv->dragContext, "drop-performed", G_CALLBACK(_xfdashboard_drag_action_on_drag_preend_drop), self);
	priv->dragEndCancelSignalID=g_signal_connect_swapped(priv->dragContext, "cancel", G_CALLBACK(_xfdashboard_drag_action_on_drag_preend_cancel), self);


	/* Set up drag icon for drag context. We have to set the visibility of the
	 * drag icon first after its creation before adding a widget to it to avoid
	 * visual glitches.
	 */
	dragHandle=xfdashboard_label_new_with_icon(priv->dragImageInfo);
	xfdashboard_label_set_icon_size(XFDASHBOARD_LABEL(dragHandle), priv->dragIconSize);

	dragIcon=gtk_drag_icon_get_for_drag(priv->dragContext);
	gtk_widget_set_visible(dragIcon, priv->dragIconVisible);
	gtk_drag_icon_set_child(GTK_DRAG_ICON(dragIcon), dragHandle);

	/* Get list of drop targets. It is a new list with all current drop targets
	 * already taken extra reference. So drop targets will be valid while drag.
	 */
	priv->targets=xfdashboard_drop_action_get_targets();
	XFDASHBOARD_DEBUG(self, ACTION,
						"Checking %u possible drop targets for drag action %s with widget %s and source %s",
						g_slist_length(priv->targets),
						G_OBJECT_TYPE_NAME(self),
						G_OBJECT_TYPE_NAME(priv->draggedWidget),
						priv->source ? G_OBJECT_TYPE_NAME(priv->source) : "<nil>");

	/* Emit "begin" signal on all drop targets to determine if they
	 * can handle dragged widget and to prepare them for dragging.
	 * All targets returning TRUE (and therefore telling us they
	 * can handle dragged widget and are prepared for drag'n'drop)
	 * will be sorted.
	 */
	iter=priv->targets;
	while(iter)
	{
		XfdashboardDropAction			*dropTarget=XFDASHBOARD_DROP_ACTION(iter->data);
		gboolean						canHandle=FALSE;

		g_signal_emit_by_name(dropTarget, "begin", self, &canHandle);
		if(!canHandle)
		{
			GSList						*next;
			GtkWidget					*targetWidget;

			targetWidget=xfdashboard_action_get_widget(XFDASHBOARD_ACTION(dropTarget));

			/* Drop target cannot handle dragged widget so unref it and
			 * remove it from list of drop targets
			 */
			next=g_slist_next(iter);
			priv->targets=g_slist_remove_link(priv->targets, iter);
			XFDASHBOARD_DEBUG(self, ACTION,
								"Drop action %s with target %s cannot handle this drag action %s with widget %s and source %s, so remove from target list",
								G_OBJECT_TYPE_NAME(dropTarget),
								G_OBJECT_TYPE_NAME(targetWidget),
								G_OBJECT_TYPE_NAME(self),
								G_OBJECT_TYPE_NAME(priv->draggedWidget),
								priv->source ? G_OBJECT_TYPE_NAME(priv->source) : "<nil>");
			g_object_unref(iter->data);
			g_slist_free_1(iter);
			iter=next;
		}
			else iter=g_slist_next(iter);
	}
	_xfdashboard_drag_action_sort_targets(self);
	XFDASHBOARD_DEBUG(self, ACTION,
						"Sorted %u remaining drop targets for drag action %s with widget %s and source %s",
						g_slist_length(priv->targets),
						G_OBJECT_TYPE_NAME(self),
						G_OBJECT_TYPE_NAME(priv->draggedWidget),
						priv->source ? G_OBJECT_TYPE_NAME(priv->source) : "<nil>");

	/* Set up drop targets by setting the CSS class "drop-target" at all
	 * collected drop target which could handle this drag. We should also listen
	 * to allocation changes for each widget which is an active drop target to
	 * resort their order as they might overlap.
	 */
	for(iter=priv->targets; iter; iter=g_slist_next(iter))
	{
		XfdashboardAction			*target;
		GtkWidget					*widget;

		/* Get currently iterated drop target */
		if(!iter->data || !XFDASHBOARD_IS_ACTION(iter->data)) continue;
		target=XFDASHBOARD_ACTION(iter->data);

		/* Get widget of currently iterated drop target */
		widget=xfdashboard_action_get_widget(target);
		if(G_UNLIKELY(!widget)) continue;

		/* Set style */
		xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(widget), "drop-target");

		/* Connect signal handlers */
		// TODO: g_signal_connect_swapped(widget, "size-allocate", G_CALLBACK(_xfdashboard_drag_on_drop_target_allocation_changed), self);
	}

	/* Setup for dragging */
	priv->dragCancelled=FALSE;
	priv->lastDropTarget=NULL;

	/* Set styles */
	if(priv->source && XFDASHBOARD_IS_STYLABLE(priv->source))
	{
		xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(priv->source), "drag-source");
	}

	if(priv->draggedWidget && XFDASHBOARD_IS_STYLABLE(priv->draggedWidget))
	{
		/* If no drag source was set explicitely then the dragged widget is the
		 * source and we have to set the "drag-source" at it.
		 */
		if(!priv->source)
		{
			xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(priv->draggedWidget), "drag-source");
		}

		xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(priv->draggedWidget), "dragged");
	}
}

/* Dragged widget moved */
static gboolean _xfdashboard_drag_action_on_drag_update(XfdashboardDragAction *self,
														GdkEvent *inEvent,
														gpointer inUserData)
{
	XfdashboardDragActionPrivate	*priv;
	XfdashboardDropAction			*dropTarget;
	GtkWidget						*dropWidget;
	gdouble							eventX, eventY;
	gint							deltaX, deltaY;
	gint							thresholdX, thresholdY;

	g_return_val_if_fail(XFDASHBOARD_IS_DRAG_ACTION(self), GDK_EVENT_PROPAGATE);
	g_return_val_if_fail(inEvent, GDK_EVENT_PROPAGATE);
	g_return_val_if_fail(GDK_IS_SURFACE(inUserData), GDK_EVENT_PROPAGATE);

	priv=self->priv;

	/* Do not handle this event if event is not a drag motion event */
	if(gdk_event_get_event_type(inEvent)!=GDK_DRAG_MOTION) return(GDK_EVENT_PROPAGATE);

	/* Get event coordinates relative to stage as last motion coordinates */
	gdk_event_get_position(inEvent, &eventX, &eventY);
	priv->dragLastMotionDeltaX=eventX-priv->dragLastMotionX;
	priv->dragLastMotionDeltaY=eventY-priv->dragLastMotionY;
	priv->dragLastMotionX=eventX;
	priv->dragLastMotionY=eventY;

	/* Get delta between start and last motion coordinates */
	deltaX=priv->dragLastMotionX-priv->dragStartX;
	deltaY=priv->dragLastMotionY-priv->dragStartY;

	/* If no 'drag-begin' signal was emitted yet, check if threshold was reached
	 * and return from here if not or begin the drag before continue.
	 */
	if(!priv->dragBeginEmitted)
	{
		/* Get threshold */
		thresholdX=thresholdY=0;
		_xfdashboard_drag_action_get_threshold(self, &thresholdX, &thresholdY);

		/* Check if threshold was reached */
		if(ABS(deltaX)<thresholdX &&
			ABS(deltaY)<thresholdY)
		{
			/* Threshold was not reached, so return from here */
			return(GDK_EVENT_PROPAGATE);
		}

		/* Threshold reached, so begin drag now */
		_xfdashboard_drag_action_emit_begin(self);
	}

	/* Find drop target at stage coordinate */
	dropTarget=_xfdashboard_drag_action_find_drop_target_at_coord(self, priv->dragLastMotionX, priv->dragLastMotionY);

	/* If found drop target is not the same as the last one, emit "drag-leave"
	 * signal at last drop target and "drag-enter" in new drop target
	 */
	if(priv->lastDropTarget!=dropTarget)
	{
		/* Emit "drag-leave" signal on last drop target */
		if(priv->lastDropTarget)
		{
			g_signal_emit_by_name(priv->lastDropTarget, "drag-leave", self, NULL);
			priv->lastDropTarget=NULL;
		}

		/* Check if new drop target is active and emit "drag-enter" signal */
		if(dropTarget)
		{
			dropWidget=xfdashboard_action_get_widget(XFDASHBOARD_ACTION(dropTarget));
			if(xfdashboard_action_get_enabled(XFDASHBOARD_ACTION(dropTarget)) &&
				G_LIKELY(dropWidget) &&
				gtk_widget_is_visible(dropWidget) &&
				gtk_widget_get_sensitive(dropWidget))
			{
				g_signal_emit_by_name(dropTarget, "drag-enter", self, NULL);
				priv->lastDropTarget=dropTarget;
			}
		}
	}

	/* Emit "drag-motion" signal on drop action if any active but translate
	 * stage coordinates to widget's coordinates before.
	 */
	if(priv->lastDropTarget)
	{
		gint						widgetX, widgetY;

		xfdashboard_transform_coords_from_stage_to_widget(xfdashboard_action_get_widget(XFDASHBOARD_ACTION(priv->lastDropTarget)),
															priv->dragLastMotionX, priv->dragLastMotionY,
															&widgetX, &widgetY);
		g_signal_emit_by_name(priv->lastDropTarget, "drag-motion", self, widgetX, widgetY);
	}

	/* Emit "drag-progress" signal on this drag action */
	g_signal_emit(self, XfdashboardDragActionSignals[SIGNAL_DRAG_PROGRESS], 0,
					priv->draggedWidget,
					priv->dragLastMotionX,
					priv->dragLastMotionY);

	/* Popagate event to all other handlers */
	return(GDK_EVENT_PROPAGATE);
}

/* Dragging event of widget begun but not the drag itself */
static void _xfdashboard_drag_action_on_drag_begin(XfdashboardDragAction *self,
													gdouble inStartX,
													gdouble inStartY,
													gpointer inUserData)
{
	XfdashboardDragActionPrivate	*priv;
	GtkWidget						*widget;
	gint							thresholdX, thresholdY;

	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(self));
	g_return_if_fail(GTK_IS_GESTURE_DRAG(inUserData));

	priv=self->priv;

	/* Get start coordinates of drag in stage coordinate space and set them
	 * also as last motion coordinates.
	 */
	widget=xfdashboard_action_get_widget(XFDASHBOARD_ACTION(self));
	xfdashboard_transform_coords_from_widget_to_stage(widget,
														(gint)inStartX, (gint)inStartY,
														&priv->dragStartX, &priv->dragStartY);
	priv->dragLastMotionX=priv->dragStartX;
	priv->dragLastMotionY=priv->dragStartY;
	priv->dragLastMotionDeltaX=0;
	priv->dragLastMotionDeltaY=0;

	/* If threshold is zero than begin drag immediately */
	thresholdX=thresholdY=0;
	_xfdashboard_drag_action_get_threshold(self, &thresholdX, &thresholdY);
	if(thresholdX<=0 && thresholdY<=0)
	{
		_xfdashboard_drag_action_emit_begin(self);
	}
}

/* Dragged widget has moved before the drag itself has begun */
static void _xfdashboard_drag_action_on_drag_preupdate(XfdashboardDragAction *self,
														gdouble inOffsetX,
														gdouble inOffsetY,
														gpointer inUserData)
{
	XfdashboardDragActionPrivate	*priv;
	gint							thresholdX, thresholdY;

	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(self));
	g_return_if_fail(GTK_IS_GESTURE_DRAG(inUserData));

	priv=self->priv;

	/* Get event coordinates relative to stage */
	priv->dragLastMotionX=priv->dragStartX+inOffsetX;
	priv->dragLastMotionY=priv->dragStartY+inOffsetY;
	priv->dragLastMotionDeltaX=inOffsetX;
	priv->dragLastMotionDeltaY=inOffsetY;

	/* If 'drag-begin' signal was emitted already, do not handle this signal */
	if(priv->dragBeginEmitted) return;

	/* Get threshold and check if threshold was reached. If not, return from
	 * here and do not begin the drag.
	 */
	thresholdX=thresholdY=0;
	_xfdashboard_drag_action_get_threshold(self, &thresholdX, &thresholdY);

	if(ABS(inOffsetX)>=thresholdX ||
			ABS(inOffsetY)>=thresholdY)
	{
		/* Threshold reached, so begin drag now */
		_xfdashboard_drag_action_emit_begin(self);
	}
}


/* IMPLEMENTATION: XfdashboardAction */

/* This action was detached from a widget */
static void _xfdashboard_drag_action_detached(XfdashboardAction *inAction)
{
	XfdashboardDragAction			*self;
	XfdashboardDragActionPrivate	*priv;
	GtkWidget						*widget;

	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inAction));

	self=XFDASHBOARD_DRAG_ACTION(inAction);
	priv=self->priv;

	/* Get current widget this action is deteched from */
	widget=xfdashboard_action_get_widget(XFDASHBOARD_ACTION(self));

	/* If we have any click gesture created and connected, destroy it */
	if(priv->dragAction)
	{
		XFDASHBOARD_DEBUG(self, ACTION,
							"Destroying gesture %s of drag action %s as widget %s was detached",
							G_OBJECT_TYPE_NAME(priv->dragAction),
							G_OBJECT_TYPE_NAME(self),
							widget ? G_OBJECT_TYPE_NAME(widget) : "<nil>");

		/* Remove gesture from widget */
		gtk_widget_remove_controller(widget, GTK_EVENT_CONTROLLER(priv->dragAction));

		/* Remove gesture */
		g_signal_handlers_disconnect_by_data(priv->dragAction, self);
		g_object_unref(priv->dragAction);
		priv->dragAction=NULL;
	}
}

/* This action was attached to a widget */
static void _xfdashboard_drag_action_attached(XfdashboardAction *inAction)
{
	XfdashboardDragAction			*self;
	XfdashboardDragActionPrivate	*priv;
	GtkWidget						*widget;
	GtkPropagationPhase				phase;

	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inAction));

	self=XFDASHBOARD_DRAG_ACTION(inAction);
	priv=self->priv;

	/* Get current widget this action will be attached to */
	widget=xfdashboard_action_get_widget(XFDASHBOARD_ACTION(self));

	/* If we have any drag gesture created and connected, destroy it */
	if(priv->dragAction)
	{
		GtkEventController			*eventController;
		GtkWidget					*eventControllerWidget;

		/* Get event controller of gesture and the widget it relates to for
		 * removal.
		 */
		eventController=GTK_EVENT_CONTROLLER(priv->dragAction);
		eventControllerWidget=gtk_event_controller_get_widget(eventController);

		XFDASHBOARD_DEBUG(self, ACTION,
							"Destroying gesture %s for drag action %s as widget will change from %s to %s",
							G_OBJECT_TYPE_NAME(priv->dragAction),
							G_OBJECT_TYPE_NAME(self),
							eventControllerWidget ? G_OBJECT_TYPE_NAME(eventControllerWidget) : "<nil>",
							widget ? G_OBJECT_TYPE_NAME(widget) : "<nil>");

		/* Remove gesture from widget */
		if(eventControllerWidget) gtk_widget_remove_controller(eventControllerWidget, eventController);

		/* Remove gesture */
		g_signal_handlers_disconnect_by_data(priv->dragAction, self);
		g_object_unref(priv->dragAction);
		priv->dragAction=NULL;
	}

	/* Set up drag gesture and connect signals if a widget was provided */
	if(widget)
	{
		/* Set up click gesture */
		priv->dragAction=gtk_gesture_drag_new();
		gtk_gesture_single_set_touch_only(GTK_GESTURE_SINGLE(priv->dragAction), FALSE);
		gtk_gesture_single_set_exclusive(GTK_GESTURE_SINGLE(priv->dragAction), TRUE);
		gtk_gesture_single_set_button(GTK_GESTURE_SINGLE(priv->dragAction), GDK_BUTTON_PRIMARY);
		g_signal_connect_swapped(priv->dragAction, "drag-begin", G_CALLBACK(_xfdashboard_drag_action_on_drag_begin), self);
		g_signal_connect_swapped(priv->dragAction, "drag-update", G_CALLBACK(_xfdashboard_drag_action_on_drag_preupdate), self);

		/* Depending on if action is enabled or disabled set phase when to
		 * deliver events from gesture whereby GTK_PHASE_NONE means at no time.
		 */
		if(xfdashboard_action_get_enabled(inAction)) phase=GTK_PHASE_BUBBLE;
			else phase=GTK_PHASE_NONE;
		gtk_event_controller_set_propagation_phase(GTK_EVENT_CONTROLLER(priv->dragAction), phase);

		/* Add gesture to widget and take an extra reference because
		 * gtk_widget_add_controller() does not take a reference but
		 * gtk_widget_remove_controller() will release a reference. It makes
		 * handling the gesture harder if we would not take an extra reference.
		 */
		g_object_ref(priv->dragAction);
		gtk_widget_add_controller(widget, GTK_EVENT_CONTROLLER(priv->dragAction));

		XFDASHBOARD_DEBUG(self, ACTION,
							"Assigned drag gesture %s for drag action %s as widget %s was attached",
							G_OBJECT_TYPE_NAME(priv->dragAction),
							G_OBJECT_TYPE_NAME(self),
							widget ? G_OBJECT_TYPE_NAME(widget) : "<nil>");
	}
}

/* Enable action */
static void _xfdashboard_drag_action_enable(XfdashboardAction *inAction)
{
	XfdashboardDragAction			*self;
	XfdashboardDragActionPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inAction));

	self=XFDASHBOARD_DRAG_ACTION(inAction);
	priv=self->priv;

	/* If drag gesture was set up then depending on if action is enabled or
	 * disabled set phase when to deliver events from gesture.
	 */
	if(priv->dragAction)
	{
		gtk_event_controller_set_propagation_phase(GTK_EVENT_CONTROLLER(priv->dragAction), GTK_PHASE_BUBBLE);
	}
}

/* Disable action */
static void _xfdashboard_drag_action_disable(XfdashboardAction *inAction)
{
	XfdashboardDragAction			*self;
	XfdashboardDragActionPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inAction));

	self=XFDASHBOARD_DRAG_ACTION(inAction);
	priv=self->priv;

	/* If drag gesture was set up then set phase when to deliver events from
	 * gesture to GTK_PHASE_NONE which means at no time.
	 */
	if(priv->dragAction)
	{
		gtk_event_controller_set_propagation_phase(GTK_EVENT_CONTROLLER(priv->dragAction), GTK_PHASE_NONE);
	}
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_drag_action_dispose(GObject *inObject)
{
	XfdashboardDragAction			*self=XFDASHBOARD_DRAG_ACTION(inObject);
	XfdashboardDragActionPrivate	*priv=self->priv;

	/* Release allocated resources */
	if(priv->source)
	{
		g_object_unref(priv->source);
		priv->source=NULL;
	}

	if(priv->dragContext)
	{
		/* Clean up */
		g_signal_handler_disconnect(priv->dragContext, priv->dragEndDropSignalID);
		priv->dragEndDropSignalID=0;

		g_signal_handler_disconnect(priv->dragContext, priv->dragEndCancelSignalID);
		priv->dragEndCancelSignalID=0;

		g_signal_handler_disconnect(priv->dragContextSurface, priv->dragMotionEventSignalID);
		priv->dragMotionEventSignalID=0;
		priv->dragContextSurface=NULL;

		gdk_drag_drop_done(priv->dragContext, FALSE);

		/* Release resources */
		g_object_unref(priv->dragContext);
		priv->dragContext=NULL;
	}

	if(priv->dragAction)
	{
		g_object_unref(priv->dragAction);
		priv->dragAction=NULL;
	}

	if(priv->dragImageInfo)
	{
		xfdashboard_image_info_unref(priv->dragImageInfo);
		priv->dragImageInfo=NULL;
	}

	if(priv->targets)
	{
		g_slist_free_full(priv->targets, g_object_unref);
		priv->targets=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_drag_action_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_drag_action_set_property(GObject *inObject,
													guint inPropID,
													const GValue *inValue,
													GParamSpec *inSpec)
{
	XfdashboardDragAction			*self=XFDASHBOARD_DRAG_ACTION(inObject);
	XfdashboardDragActionPrivate	*priv=self->priv;

	switch(inPropID)
	{
		case PROP_SOURCE:
			_xfdashboard_drag_action_set_source(self, g_value_get_object(inValue));
			break;

		case PROP_DRAG_ICON:
			xfdashboard_drag_action_set_drag_icon(self, xfdashboard_value_get_image_info(inValue));
			break;

		case PROP_DRAG_ICON_SIZE:
			xfdashboard_drag_action_set_drag_icon_size(self, g_value_get_int(inValue));
			break;

		case PROP_DRAG_THRESHOLD_X:
			xfdashboard_drag_action_set_drag_threshold(self, g_value_get_int(inValue), priv->thresholdY);
			break;

		case PROP_DRAG_THRESHOLD_Y:
			xfdashboard_drag_action_set_drag_threshold(self, priv->thresholdX, g_value_get_int(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_drag_action_get_property(GObject *inObject,
													guint inPropID,
													GValue *outValue,
													GParamSpec *inSpec)
{
	XfdashboardDragAction			*self=XFDASHBOARD_DRAG_ACTION(inObject);
	XfdashboardDragActionPrivate	*priv=self->priv;

	switch(inPropID)
	{
		case PROP_SOURCE:
			g_value_set_object(outValue, xfdashboard_drag_action_get_source(self));
			break;

		case PROP_SOURCE_SET:
			g_value_set_boolean(outValue, priv->source ? TRUE : FALSE);
			break;

		case PROP_DRAG_ICON:
			xfdashboard_value_set_image_info(outValue, priv->dragImageInfo);
			break;

		case PROP_DRAG_ICON_SIZE:
			g_value_set_int(outValue, priv->dragIconSize);
			break;

		case PROP_DRAG_THRESHOLD_X:
			{
				gint				threshold;

				_xfdashboard_drag_action_get_threshold(self, &threshold, NULL);
				g_value_set_int(outValue, threshold);
			}
			break;

		case PROP_DRAG_THRESHOLD_Y:
			{
				gint				threshold;

				_xfdashboard_drag_action_get_threshold(self, NULL, &threshold);
				g_value_set_int(outValue, threshold);
			}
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
static void xfdashboard_drag_action_class_init(XfdashboardDragActionClass *klass)
{
	GObjectClass			*gobjectClass=G_OBJECT_CLASS(klass);
	XfdashboardActionClass	*actionClass=XFDASHBOARD_ACTION_CLASS(klass);

	/* Override functions */
	actionClass->attached=_xfdashboard_drag_action_attached;
	actionClass->detached=_xfdashboard_drag_action_detached;
	actionClass->enable=_xfdashboard_drag_action_enable;
	actionClass->disable=_xfdashboard_drag_action_disable;

	gobjectClass->dispose=_xfdashboard_drag_action_dispose;
	gobjectClass->set_property=_xfdashboard_drag_action_set_property;
	gobjectClass->get_property=_xfdashboard_drag_action_get_property;

	/* Define properties */
	/**
	 * XfdashboardDragAction:source:
	 *
	 * The #GtkWidget returned as source where drag began which may
	 * be not the one this action was bound to. See also
	 * xfdashboard_drag_action_new_with_source().
	 */
	XfdashboardDragActionProperties[PROP_SOURCE]=
		g_param_spec_object("source",
							"Source",
							"The source widget where drag began",
							GTK_TYPE_WIDGET,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_CONSTRUCT_ONLY);

	/**
	 * XfdashboardDragAction:source-set:
	 *
	 * A flag whether a source widget was set.
	 */
	XfdashboardDragActionProperties[PROP_SOURCE_SET]=
		g_param_spec_boolean("source-set",
							"Source set",
							"Whether a source widget was set",
							FALSE,
							G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

	/**
	* XfdashboardDragAction:drag-icon:
	*
	* The image info used to display as icon of the drag handle while a drag is
	* active.
	*/
	XfdashboardDragActionProperties[PROP_DRAG_ICON]=
		xfdashboard_param_spec_image_info("drag-icon",
											"rag icon",
											"The image info for the drag icon",
											G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardDragAction:drag-icon-size:
	 *
	 * The size in pixels of icon used at drag handle.
	 */
	XfdashboardDragActionProperties[PROP_DRAG_ICON_SIZE]=
		g_param_spec_int("drag-icon-size",
							"Drag icon size",
							"Size of icon if image info type for drag icon is icon",
							-1, G_MAXINT,
							32,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardDragAction:drag-icon-visible:
	 *
	 * Whether to show the icon at drag handle when a drag operation is active.
	 */
	XfdashboardDragActionProperties[PROP_DRAG_ICON_VISIBLE]=
		g_param_spec_boolean("drag-icon-visible",
								"Drag icon visible",
								"Whether to show the icon at drag handle",
								TRUE,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardDragAction:drag-threshold-x:
	 *
	 * The horizontal threshold, in pixels, that the cursor must travel in order
	 * to begin a drag action.
	 *
	 * When set to a positive value, #XfdashboardDragAction will only emit the
	 * #XfdashboardDragAction::drag-begin signal if the pointer has moved
	 * horizontally at least of the given amount of pixels since the button press
	 * event.
	 *
	 * When set to -1, #XfdashboardDragAction will use the default threshold
	 * stored in the #GtkSettings:gtk-dnd-drag-threshold property of
	 * #GtkSettings.
	 *
	 * When read, this property will always return a valid drag
	 * threshold, either as set or the default one.
	 */
	XfdashboardDragActionProperties[PROP_DRAG_THRESHOLD_X]=
		g_param_spec_int("drag-threshold-x",
							"Horizontal drag threshold",
							"The horizontal amount of pixels required to start dragging",
							-1, G_MAXINT,
							-1,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardDragAction:drag-threshold-y:
	 *
	 * The vertical threshold, in pixels, that the cursor must travel in order
	 * to begin a drag action.
	 *
	 * When set to a positive value, #XfdashboardDragAction will only emit the
	 * #XfdashboardDragAction::drag-begin signal if the pointer has moved
	 * vertically at least of the given amount of pixels since the button press
	 * event.
	 *
	 * When set to -1, #XfdashboardDragAction will use the default threshold
	 * stored in the #GtkSettings:gtk-dnd-drag-threshold property of
	 * #GtkSettings.
	 *
	 * When read, this property will always return a valid drag
	 * threshold, either as set or the default one.
	 */
	XfdashboardDragActionProperties[PROP_DRAG_THRESHOLD_Y]=
		g_param_spec_int("drag-threshold-y",
							"Vertical drag threshold",
							"The vertical amount of pixels required to start dragging",
							-1, G_MAXINT,
							-1,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardDragActionProperties);

	/* Define signals */
	/**
	 * XfdashboardDragAction::drag-begin:
	 * @self: The drag action sending this signal
	 * @inWidget: The #GtkWidget attached to the action when drag began
	 * @inStartX: The X coordinate (in stage space) when drag began
	 * @inStartY: The Y coordinate (in stage space) when drag began
	 *
	 * This signal is emitted when the #XfdashboardDragAction starts the
	 * dragging.
	 */
	XfdashboardDragActionSignals[SIGNAL_DRAG_BEGIN]=
		g_signal_new("drag-begin",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardDragActionClass, drag_begin),
						NULL,
						NULL,
						_xfdashboard_marshal_VOID__OBJECT_INT_INT,
						G_TYPE_NONE,
						3,
						GTK_TYPE_WIDGET,
						G_TYPE_INT,
						G_TYPE_INT);

	/**
	 * XfdashboardDragAction::drag-end:
	 * @self: The drag action sending this signal
	 * @inWidget: The #GtkWidget attached to the action when drag began
	 * @inEndX: The X coordinate (in stage space) when drag ended
	 * @inEndY: The Y coordinate (in stage space) when drag ended
	 *
	 * This signal is emitted when the #XfdashboardDragAction ended the
	 * dragging.
	 */
	XfdashboardDragActionSignals[SIGNAL_DRAG_END]=
		g_signal_new("drag-end",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardDragActionClass, drag_end),
						NULL,
						NULL,
						_xfdashboard_marshal_VOID__OBJECT_INT_INT,
						G_TYPE_NONE,
						3,
						GTK_TYPE_WIDGET,
						G_TYPE_INT,
						G_TYPE_INT);

	/**
	 * XfdashboardDragAction::drag-cancel:
	 * @self: The drag action sending this signal
	 * @inWidget: The #GtkWidget attached to the action when drag began
	 * @inEndX: The X coordinate (in stage space) when drag ended
	 * @inEndY: The Y coordinate (in stage space) when drag ended
	 *
	 * This signal is emitted when the #XfdashboardDragAction ended the
	 * dragging but was cancelled. That means the drag did not end on a drop
	 * target or the drop target cannot handle the drop of this drag action.
	 */
	XfdashboardDragActionSignals[SIGNAL_DRAG_CANCEL]=
		g_signal_new("drag-cancel",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardDragActionClass, drag_cancel),
						NULL,
						NULL,
						_xfdashboard_marshal_VOID__OBJECT_INT_INT,
						G_TYPE_NONE,
						3,
						GTK_TYPE_WIDGET,
						G_TYPE_INT,
						G_TYPE_INT);

	/**
	 * XfdashboardDragAction::drag-progress:
	 * @self: The drag action sending this signal
	 * @inWidget: The #GtkWidget attached to the action when drag began
	 * @inDeltaX: The X component of the distance between the start point
	 *   where drag began and the current position of the pointer.
	 * @inOffsetY: The Y component of the distance between the start point
	 *   where drag began and the current position of the pointer.
	 *
	 * This signal is emitted for each motion event after the
	 * #XfdashboardDragAction::drag-begin signal has been emitted.
	 */
	XfdashboardDragActionSignals[SIGNAL_DRAG_PROGRESS]=
		g_signal_new("drag-progress",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardDragActionClass, drag_progress),
						NULL,
						NULL,
						_xfdashboard_marshal_VOID__OBJECT_INT_INT,
						G_TYPE_NONE,
						3,
						GTK_TYPE_WIDGET,
						G_TYPE_INT,
						G_TYPE_INT);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_drag_action_init(XfdashboardDragAction *self)
{
	XfdashboardDragActionPrivate	*priv;

	priv=self->priv=xfdashboard_drag_action_get_instance_private(self);

	/* Set up default values */
	priv->source=NULL;
	priv->dragImageInfo=xfdashboard_image_info_new_from_icon_name("image-missing");
	priv->dragIconSize=32;
	priv->dragIconVisible=TRUE;
	priv->thresholdX=-1;
	priv->thresholdY=-1;

	priv->dragAction=NULL;
	priv->dragContext=NULL;
	priv->dragContextSurface=NULL;
	priv->dragMotionEventSignalID=0;
	priv->dragStartX=0;
	priv->dragStartY=0;
	priv->dragLastMotionX=0;
	priv->dragLastMotionY=0;
	priv->dragLastMotionDeltaX=0;
	priv->dragLastMotionDeltaY=0;
	priv->dragBeginEmitted=FALSE;
	priv->dragCancelled=FALSE;
	priv->draggedWidget=NULL;
	priv->draggedWidgetDestroySignalID=0;
	priv->targets=NULL;
	priv->lastDropTarget=NULL;
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_drag_action_new:
 *
 * Returns a newly created #XfdashboardDragAction that recognizes drag actions
 * for widgets.
 *
 * Returns: (transfer full): A newly #XfdashboardAction
 */
XfdashboardAction* xfdashboard_drag_action_new(void)
{
	return(g_object_new(XFDASHBOARD_TYPE_DRAG_ACTION, NULL));
}

/**
 * xfdashboard_drag_action_new_with_source:
 * @inSource: A #GtkWidget
 *
 * Returns a newly created #XfdashboardDragAction that recognizes drag actions
 * for widgets but will return the widget @inSource as source. This is useful
 * if a drag action is assigned to a child widget of a group of widgets, e.g.
 * application buttons in quicklaunch.
 *
 * Returns: (transfer full): A newly #XfdashboardAction
 */
XfdashboardAction* xfdashboard_drag_action_new_with_source(GtkWidget *inSource)
{
	g_return_val_if_fail(GTK_IS_WIDGET(inSource), NULL);

	return(g_object_new(XFDASHBOARD_TYPE_DRAG_ACTION,
						"source", inSource,
						NULL));
}

/**
 * xfdashboard_drag_action_get_source:
 * @self: A #XfdashboardDragAction
 *
 * Returns the source where the drag action at @self happens. If no source
 * was set with xfdashboard_drag_action_new_with_source() when creating this
 * action, then it will return the widget this action is assigned to which
 * may be %NULL if this action was not assigned yet.
 *
 * Returns: (transfer none): The #GtkWidget set as source
 */
GtkWidget* xfdashboard_drag_action_get_source(XfdashboardDragAction *self)
{
	XfdashboardDragActionPrivate	*priv;
	GtkWidget						*widget;

	g_return_val_if_fail(XFDASHBOARD_IS_DRAG_ACTION(self), NULL);

	priv=self->priv;
	widget=NULL;

	/* If a source widget was set, return it */
	if(priv->source) return(priv->source);

	/* Get widget this action is assigned to */
	widget=xfdashboard_action_get_widget(XFDASHBOARD_ACTION(self));
	return(widget);
}

/**
 * xfdashboard_drag_action_get_dragged_widget:
 * @self: A #XfdashboardDragAction
 *
 * Returns the widget where the drag action of @self began, even if this action
 * was assigned to a different widget while a drag is active which may result
 * in unexpected behaviour. If no drag is active, %NULL will be returned.
 *
 * Returns: (transfer none): The #GtkWidget where the drag began
 */
GtkWidget* xfdashboard_drag_action_get_dragged_widget(XfdashboardDragAction *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_DRAG_ACTION(self), NULL);

	return(self->priv->draggedWidget);
}

/**
 * xfdashboard_drag_action_get_drag_icon:
 * @self: A #XfdashboardDragAction
 *
 * Returns the image info used as icon of drag handle of drag action at @self.
 * The icon is shown while a drag is active.
 *
 * Returns: (transfer none): The #XfdashboardImageInfo used for icon of drag
 *   handle
 */
XfdashboardImageInfo* xfdashboard_drag_action_get_drag_icon(XfdashboardDragAction *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_DRAG_ACTION(self), NULL);

	return(self->priv->dragImageInfo);
}

/**
 * xfdashboard_drag_action_set_drag_icon:
 * @self: A #XfdashboardDragAction
 * @inImageInfo: A #XfdashboardImageInfo for icon of drag handle
 *
 * Sets the icon of drag handle of drag action at @self from image info at
 * @inImageInfo. The icon is shown while a drag is active.

 */
void xfdashboard_drag_action_set_drag_icon(XfdashboardDragAction *self, XfdashboardImageInfo *inImageInfo)
{
	XfdashboardDragActionPrivate	*priv;
	GtkWidget						*dragIcon;
	GtkWidget						*dragHandle;

	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(self));
	g_return_if_fail(inImageInfo);

	priv=self->priv;

	/* Set value if changed */
	if(!xfdashboard_image_info_equal(priv->dragImageInfo, inImageInfo))
	{
		/* Release old values and unset content */
		if(priv->dragImageInfo)
		{
			xfdashboard_image_info_unref(priv->dragImageInfo);
			priv->dragImageInfo=NULL;
		}

		/* Set new value and set up content */
		if(inImageInfo)
		{
			/* Set value */
			priv->dragImageInfo=xfdashboard_image_info_ref(inImageInfo);

			/* Update drag handle if available */
			if(priv->dragContext)
			{
				/* Get drag icon for drag */
				dragIcon=gtk_drag_icon_get_for_drag(priv->dragContext);

				/* Get drag handle */
				dragHandle=gtk_drag_icon_get_child(GTK_DRAG_ICON(dragIcon));

				/* Update icon size of drag handle */
				xfdashboard_label_set_icon(XFDASHBOARD_LABEL(dragHandle), priv->dragImageInfo);
			}
		}

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardDragActionProperties[PROP_DRAG_ICON]);
	}
}

/**
 * xfdashboard_drag_action_get_drag_icon_size:
 * @self: A #XfdashboardDragAction
 *
 * Returns the size of icon used in drag handle of drag action at @self.
 *
 * Returns: The size of icon used in drag handle
 */
gint xfdashboard_drag_action_get_drag_icon_size(XfdashboardDragAction *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_DRAG_ACTION(self), 0);

	return(self->priv->dragIconSize);
}

/**
 * xfdashboard_drag_action_set_drag_icon_size:
 * @self: A #XfdashboardDragAction
 * @inSize: The size of icon in pixels or -1 to default to original size
 *
 * Sets size of icon used in drag handle of drag action at @self to @inSize
 * pixels. If -1 is passed, the icon will not scaled to a requested size but
 * the original size of icon is used.
 */
void xfdashboard_drag_action_set_drag_icon_size(XfdashboardDragAction *self, gint inSize)
{
	XfdashboardDragActionPrivate	*priv;
	GtkWidget						*dragIcon;
	GtkWidget						*dragHandle;

	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(self));
	g_return_if_fail(inSize==-1 || inSize>0);

	priv=self->priv;

	/* Set value if changed */
	if(priv->dragIconSize!=inSize)
	{
		/* Set value */
		priv->dragIconSize=inSize;

		/* Update drag handle if available */
		if(priv->dragContext)
		{
			/* Get drag icon for drag */
			dragIcon=gtk_drag_icon_get_for_drag(priv->dragContext);

			/* Get drag handle */
			dragHandle=gtk_drag_icon_get_child(GTK_DRAG_ICON(dragIcon));

			/* Update icon size of drag handle */
			xfdashboard_label_set_icon_size(XFDASHBOARD_LABEL(dragHandle), priv->dragIconSize);
		}

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardDragActionProperties[PROP_DRAG_ICON_SIZE]);
	}
}

/**
 * xfdashboard_drag_action_get_drag_icon_visible:
 * @self: A #XfdashboardDragAction
 *
 * Determines whether the drag icon at @self will be visible when a drag
 * operation is active.
 *
 * Return value: %TRUE if the drag icon will be visible, otherwise %FALSE.
 */
gboolean xfdashboard_drag_action_get_drag_icon_visible(XfdashboardDragAction *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_DRAG_ACTION(self), 0);

	return(self->priv->dragIconVisible);
}

/**
 * xfdashboard_drag_action_set_drag_icon_visible:
 * @self: A #XfdashboardDragAction
 * @inVisible: %TRUE if drag icon should be shown or %FALSE
 *
 * Sets the visibility of the drag icon at @self if a drag operation is active.
 * If @inVisible is %TRUE it will be shown and if %FALSE it will be hidden.
 */
void xfdashboard_drag_action_set_drag_icon_visible(XfdashboardDragAction *self, gboolean inVisible)
{
	XfdashboardDragActionPrivate	*priv;
	GtkWidget						*dragIcon;

	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(self));

	priv=self->priv;

	/* Set value if changed */
	if(priv->dragIconVisible!=inVisible)
	{
		/* Set value */
		priv->dragIconVisible=inVisible;

		/* Update drag handle if available */
		if(priv->dragContext)
		{
			/* Get drag icon for drag */
			dragIcon=gtk_drag_icon_get_for_drag(priv->dragContext);

			/* Update icon visibility of drag handle */
			gtk_widget_set_visible(dragIcon, priv->dragIconVisible);
		}

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardDragActionProperties[PROP_DRAG_ICON_VISIBLE]);
	}
}


/**
 * xfdashboard_drag_action_get_motion_coords:
 * @self: A #XfdashboardDragAction
 * @outX: (out): Return location for the latest motion event's X coordinate
 * @outY: (out): Return location for the latest motion event's Y coordinate
 *
 * Retrieves the coordinates, in stage space, of the latest motion event during
 * the dragging.
 */
void xfdashboard_drag_action_get_motion_coords(XfdashboardDragAction *self, gint *outX, gint *outY)
{
	XfdashboardDragActionPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(self));

	priv=self->priv;

	/* Set result values */
	if(outX) *outX=priv->dragLastMotionX;
	if(outY) *outY=priv->dragLastMotionY;
}

/**
 * xfdashboard_drag_action_get_motion_delta:
 * @self: A #XfdashboardDragAction
 * @outX: (out): Return location for the latest motion event's X delta
 * @outY: (out): Return location for the latest motion event's Y delta
 *
 * Retrieves the delta coordinates relative to start coordinate of the latest
 * motion event during the dragging.
 */
void xfdashboard_drag_action_get_motion_delta(XfdashboardDragAction *self, gint *outX, gint *outY)
{
	XfdashboardDragActionPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(self));

	priv=self->priv;

	/* Set result values */
	if(outX) *outX=priv->dragLastMotionDeltaX;
	if(outY) *outY=priv->dragLastMotionDeltaY;
}

/**
 * xfdashboard_drag_action_get_drag_threshold:
 * @action: A #XfdashboardDragAction
 * @outThresholdX: (out): Return location for the horizontal drag threshold
 *   value, in pixels, or %NULL
 * @outThresholdY: (out): Return location for the vertical drag threshold
 *   value, in pixels, or %NULL
 *
 * Retrieves the values set by xfdashboard_drag_action_set_drag_threshold().
 *
 * If the #XfdashboardDragAction:drag-threshold-x property or the
 * #XfdashboardDragAction:drag-threshold-y property have been set to -1, then
 * this function will return the default drag threshold value as stored
 * by the #GtkSettings:gtk-dnd-drag-threshold property of #GtkSettings.
 */
void xfdashboard_drag_action_get_drag_threshold(XfdashboardDragAction *self,
												gint *outThresholdX,
												gint *outThresholdY)
{
	gint		thresholdX, thresholdY;

	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(self));

	/* Get threshold */
	thresholdX=thresholdY=-1;
	_xfdashboard_drag_action_get_threshold(self, &thresholdX, &thresholdY);

	/* Store result */
	if(outThresholdX) *outThresholdX=thresholdX;
	if(outThresholdY) *outThresholdY=thresholdY;
}

/**
 * xfdashboard_drag_action_set_drag_threshold:
 * @self: A #XfdashboardDragAction
 * @inThresholdX: A distance on the horizontal axis, in pixels, or -1 to use
 *   the default drag threshold from #GtkSettings
 * @inThresholdY: A distance on the vertical axis, in pixels, or -1 to use
 *   the default drag threshold from #GtkSettings
 *
 * Sets the horizontal drag threshold to @inThresholdX and vertical drag
 * threshold to @inThresholdY that must be cleared by the pointer before
 * the drag action at @self can begin the dragging.
 *
 * If @inThresholdX or @inThresholdY are set to -1 then the default
 * drag threshold stored in the #GtkSettings:gtk-dnd-drag-threshold
 * property of #Gtkettings will be used. Otherwise the values must be
 * 1 or higher.
 */
void xfdashboard_drag_action_set_drag_threshold(XfdashboardDragAction *self,
												gint inThresholdX,
												gint inThresholdY)
{
	XfdashboardDragActionPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(self));
	g_return_if_fail(inThresholdX==-1 || inThresholdX>0);
	g_return_if_fail(inThresholdY==-1 || inThresholdY>0);

	priv=self->priv;

	/* Freeze notification */
	g_object_freeze_notify(G_OBJECT(self));

	/* Set value if changed */
	if(priv->thresholdX!=inThresholdX)
	{
		/* Set new value */
		priv->thresholdX=inThresholdX;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardDragActionProperties[PROP_DRAG_THRESHOLD_X]);
	}

	if(priv->thresholdY!=inThresholdY)
	{
		/* Set new value */
		priv->thresholdY=inThresholdY;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardDragActionProperties[PROP_DRAG_THRESHOLD_Y]);
	}

	/* Freeze notification */
	g_object_thaw_notify(G_OBJECT(self));
}
