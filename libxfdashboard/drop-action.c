/*
 * drop-action: Drop action for drop targets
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
 * SECTION:drop-action
 * @short_description: A action for drop targets of drag'n'drop
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardDropAction is a sub-class of #XfdashboardAction that allows a
 * #GtkWidget to control what happens when a widget being dragged using a
 * #XfdashboardDragAction crosses the target area or when a dragged widget
 * is dropped on the target area.
 *
 * A trivial use of #XfdashboardDropAction consists in connecting to the
 * #XfdashboardDropAction::drop signal and handling the drop from there,
 * for instance:
 *
 * |[<!-- language="C" -->
 *   XfdashboardAction *action=xfdashboard_drop_action_new();
 *
 *   g_signal_connect(action, "drop", G_CALLBACK(on_drop), NULL);
 *   xfdashboard_action_set_widget(action, GTK_WIDGET(drop_target_widget));
 * ]|
 *
 * The #XfdashboardDropAction::can-drop can be used to control whether the
 * #XfdashboardDropAction::drop signal is going to be emitted; returning %FALSE
 * from a handler connected to the #XfdashboardDropAction::can-drop signal will
 * cause the #XfdashboardDropAction::drop signal to be skipped when the input
 * device button is released but receives the #XfdashboardDropAction::end
 * signal as all other drop targets receive on which the drop not happened.
 *
 * It's important to note that #XfdashboardDropAction will only work with
 * widgets dragged using #XfdashboardDragAction.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/drop-action.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/marshal.h>
#include <libxfdashboard/stylable.h>
#include <libxfdashboard/debug.h>


/* Define this class in GObject system */
struct _XfdashboardDropActionPrivate
{
	/* Instance related */
	GtkWidget		*widget;
	guint			destroySignalID;
};

G_DEFINE_TYPE_WITH_PRIVATE(XfdashboardDropAction,
							xfdashboard_drop_action,
							XFDASHBOARD_TYPE_ACTION)

/* Signals */
enum
{
	SIGNAL_BEGIN,
	SIGNAL_CAN_DROP,
	SIGNAL_DROP,
	SIGNAL_END,

	SIGNAL_DRAG_ENTER,
	SIGNAL_DRAG_MOTION,
	SIGNAL_DRAG_LEAVE,

	SIGNAL_LAST
};

guint XfdashboardDropActionSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

static GSList		*_xfdashboard_drop_action_targets=NULL;

/* Register a new drop target */
static void _xfdashboard_drop_action_register_target(XfdashboardDropAction *self)
{
	XfdashboardDropActionPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_DROP_ACTION(self));

	priv=self->priv;

	/* Check if target is already registered */
	if(g_slist_find(_xfdashboard_drop_action_targets, self))
	{
		g_warning("Target %s is already registered", G_OBJECT_TYPE_NAME(self));
		return;
	}

	/* Add object to list of dropable targets */
	_xfdashboard_drop_action_targets=g_slist_prepend(_xfdashboard_drop_action_targets, self);
	XFDASHBOARD_DEBUG(self, ACTION,
						"Registered drop target %s",
						priv->widget ? G_OBJECT_TYPE_NAME(priv->widget) : "<nil>");
}

/* Unregister a drop target */
static void _xfdashboard_drop_action_unregister_target(XfdashboardDropAction *self)
{
	XfdashboardDropActionPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_DROP_ACTION(self));

	priv=self->priv;

	/* Unset style */
	if(priv->widget)
	{
		xfdashboard_stylable_remove_class(XFDASHBOARD_STYLABLE(priv->widget), "drop-target");
		xfdashboard_stylable_remove_pseudo_class(XFDASHBOARD_STYLABLE(priv->widget), "active");
	}

	/* Remove target from list of dropable targets */
	_xfdashboard_drop_action_targets=g_slist_remove(_xfdashboard_drop_action_targets, self);
	XFDASHBOARD_DEBUG(self, ACTION,
						"Unregistered drop target %s",
						priv->widget ? G_OBJECT_TYPE_NAME(priv->widget) : "<nil>");
}

/* Signal accumulator which stops further signal emission on first signal
 * handler returning FALSE.
 */
static gboolean _xfdashboard_drop_action_stop_signal_on_first_false(GSignalInvocationHint *inHint,
																		GValue *outAccumulator,
																		const GValue *inSignalResult,
																		gpointer inUserData)
{
	gboolean		continueEmission;

	continueEmission=g_value_get_boolean(inSignalResult);
	g_value_set_boolean(outAccumulator, continueEmission);

	return(continueEmission);
}

/* Target widget will be destroyed */
static void _xfdashboard_drop_action_on_target_widget_destroy(XfdashboardDropAction *self, GtkWidget *inTarget)
{
	XfdashboardDropActionPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_DROP_ACTION(self));
	g_return_if_fail(GTK_IS_WIDGET(inTarget));

	priv=self->priv;

	/* Check that destroyed widget matches drop action's target widget */
	g_return_if_fail(inTarget==priv->widget);

	/* Disconnect signals */
	if(priv->destroySignalID)
	{
		g_signal_handler_disconnect(priv->widget, priv->destroySignalID);
		priv->destroySignalID=0;
	}

	/* Unregister drop target */
	_xfdashboard_drop_action_unregister_target(self);

	priv->widget=NULL;
}

/* Default signal handler for "begin" */
static gboolean _xfdashboard_drop_action_class_real_begin(XfdashboardDropAction *self,
															XfdashboardDragAction *inDragAction)
{
	XfdashboardDropActionPrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_DROP_ACTION(self), FALSE);
	g_return_val_if_fail(self->priv->widget, FALSE);

	priv=self->priv;

	/* Return TRUE means we can handle dragged widget on this drop target. This
	 * is only possible if drop target is active, visible and sensitive.
	 * Otherwise we have to return FALSE to indicate that we cannot handle the
	 * dragged widget.
	 */
	return(xfdashboard_action_get_enabled(XFDASHBOARD_ACTION(self)) &&
			gtk_widget_is_visible(priv->widget) &&
			gtk_widget_get_sensitive(priv->widget));
}

/* Default signal handler for "end" */
static void _xfdashboard_drop_action_class_real_end(XfdashboardDropAction *self,
													XfdashboardDragAction *inDragAction)
{
	XfdashboardDropActionPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_DROP_ACTION(self));

	priv=self->priv;

	/* Unset style */
	if(priv->widget)
	{
		xfdashboard_stylable_remove_class(XFDASHBOARD_STYLABLE(priv->widget), "drop-target");
		xfdashboard_stylable_remove_pseudo_class(XFDASHBOARD_STYLABLE(priv->widget), "active");
	}
}

/* Default signal handler for "can-drop" */
static gboolean _xfdashboard_drop_action_class_real_can_drop(XfdashboardDropAction *self,
																XfdashboardDragAction *inDragAction,
																gint inX,
																gint inY)
{
	XfdashboardDropActionPrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_DROP_ACTION(self), FALSE);
	g_return_val_if_fail(self->priv->widget, FALSE);

	priv=self->priv;

	/* Return TRUE means we can handle dragged widget on this drop target. This
	 * is only possible if drop target is active, visible and sensitive.
	 * Otherwise we have to return FALSE.
	 */
	return(xfdashboard_action_get_enabled(XFDASHBOARD_ACTION(self)) &&
			gtk_widget_is_visible(priv->widget) &&
			gtk_widget_get_sensitive(priv->widget));
}

/* Default signal handler for "drop" */
static void _xfdashboard_drop_action_class_real_drop(XfdashboardDropAction *self,
														XfdashboardDragAction *inDragAction,
														gint inX,
														gint inY)
{
	XfdashboardDropActionPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_DROP_ACTION(self));

	priv=self->priv;

	/* Unset style */
	if(priv->widget)
	{
		xfdashboard_stylable_remove_class(XFDASHBOARD_STYLABLE(priv->widget), "drop-target");
		xfdashboard_stylable_remove_pseudo_class(XFDASHBOARD_STYLABLE(priv->widget), "active");
	}
}

/* Default signal handler for "drag-enter" */
static void _xfdashboard_drop_action_class_real_drag_enter(XfdashboardDropAction *self,
															XfdashboardDragAction *inDragAction)
{
	XfdashboardDropActionPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_DROP_ACTION(self));

	priv=self->priv;

	/* Set style */
	if(priv->widget)
	{
		xfdashboard_stylable_add_pseudo_class(XFDASHBOARD_STYLABLE(priv->widget), "active");
	}
}

/* Default signal handler for "drag-leave" */
static void _xfdashboard_drop_action_class_real_drag_leave(XfdashboardDropAction *self,
															XfdashboardDragAction *inDragAction)
{
	XfdashboardDropActionPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_DROP_ACTION(self));

	priv=self->priv;

	/* Unset style */
	if(priv->widget)
	{
		xfdashboard_stylable_remove_pseudo_class(XFDASHBOARD_STYLABLE(priv->widget), "active");
	}
}


/* IMPLEMENTATION: XfdashboardAction */

/* This action was detached from a widget */
static void _xfdashboard_drop_action_detached(XfdashboardAction *inAction)
{
	XfdashboardDropAction			*self;
	XfdashboardDropActionPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_DROP_ACTION(inAction));

	self=XFDASHBOARD_DROP_ACTION(inAction);
	priv=self->priv;

	/* Unregister current drop target */
	if(priv->widget)
	{
		/* Disconnect signals */
		if(priv->destroySignalID)
		{
			g_signal_handler_disconnect(priv->widget, priv->destroySignalID);
			priv->destroySignalID=0;
		}

		/* Unset style */
		xfdashboard_stylable_remove_class(XFDASHBOARD_STYLABLE(priv->widget), "drop-target");
		xfdashboard_stylable_remove_pseudo_class(XFDASHBOARD_STYLABLE(priv->widget), "active");

		/* Unregister drop target */
		_xfdashboard_drop_action_unregister_target(self);

		priv->widget=NULL;
	}
}


/* This action was attached to a widget */
static void _xfdashboard_drop_action_attached(XfdashboardAction *inAction)
{
	XfdashboardDropAction			*self;
	XfdashboardDropActionPrivate	*priv;
	GtkWidget						*widget;

	g_return_if_fail(XFDASHBOARD_IS_DROP_ACTION(inAction));

	self=XFDASHBOARD_DROP_ACTION(inAction);
	priv=self->priv;

	/* Get current widget this action will be attached to */
	widget=xfdashboard_action_get_widget(XFDASHBOARD_ACTION(self));

	/* Unregister current drop target */
	if(priv->widget)
	{
		/* Disconnect signals */
		if(priv->destroySignalID)
		{
			g_signal_handler_disconnect(priv->widget, priv->destroySignalID);
			priv->destroySignalID=0;
		}

		/* Unset style */
		xfdashboard_stylable_remove_class(XFDASHBOARD_STYLABLE(priv->widget), "drop-target");
		xfdashboard_stylable_remove_pseudo_class(XFDASHBOARD_STYLABLE(priv->widget), "active");

		/* Unregister drop target */
		_xfdashboard_drop_action_unregister_target(self);

		priv->widget=NULL;
	}

	/* Register new drop target */
	if(widget)
	{
		priv->widget=widget;

		/* Register drop target */
		_xfdashboard_drop_action_register_target(self);

		/* Connect signals */
		priv->destroySignalID=g_signal_connect_swapped(priv->widget,
														"destroy",
														G_CALLBACK(_xfdashboard_drop_action_on_target_widget_destroy),
														self);
	}

	XFDASHBOARD_DEBUG(self, ACTION,
						"Assingned drop action %s to widget %s",
						G_OBJECT_TYPE_NAME(self),
						widget ? G_OBJECT_TYPE_NAME(widget) : "<nil>");
}


/* IMPLEMENTATION: GObject */

/* Class initialization
 * Override functions in parent classes and define properties
 * and signals
 */
void xfdashboard_drop_action_class_init(XfdashboardDropActionClass *klass)
{
	XfdashboardActionClass	*actionClass=XFDASHBOARD_ACTION_CLASS(klass);

	/* Override functions */
	actionClass->attached=_xfdashboard_drop_action_attached;
	actionClass->detached=_xfdashboard_drop_action_detached;

	klass->begin=_xfdashboard_drop_action_class_real_begin;
	klass->end=_xfdashboard_drop_action_class_real_end;
	klass->can_drop=_xfdashboard_drop_action_class_real_can_drop;
	klass->drop=_xfdashboard_drop_action_class_real_drop;
	klass->drag_enter=_xfdashboard_drop_action_class_real_drag_enter;
	klass->drag_leave=_xfdashboard_drop_action_class_real_drag_leave;

	/* Define signals */
	/**
	 * XfdashboardDropAction::begin:
	 * @self: The drop action receiving this signal
	 * @inDragAction: The #XfdashboardDragAction sending this signal
	 *
	 * This signal is emitted by the #XfdashboardDragAction at @inDragAction
	 * to signal the beginning of a drag. The sending #XfdashboardDragAction
	 * will send this signal to all drop action registered when the drag begins
	 * to determine which ones can handle the dragged widget or the source
	 * of #XfdashboardDragAction. The connected signal handlers should return
	 * %TRUE if they can handle it and %FALSE if not. If any connected signal
	 * handler returns %FALSE the drop target will not be considered.
	 *
	 * The default implementation of #XfdashboardDropAction returns %TRUE
	 * if the action is enabled and the drop target widget of this action
	 * is visible and sensitive. Otherwise %FALSE.
	 *
	 * Returns: %TRUE if the drop would be accepted, and %FALSE otherwise
	 */
	XfdashboardDropActionSignals[SIGNAL_BEGIN]=
		g_signal_new("begin",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardDropActionClass, begin),
						_xfdashboard_drop_action_stop_signal_on_first_false,
						NULL,
						_xfdashboard_marshal_BOOLEAN__OBJECT,
						G_TYPE_BOOLEAN,
						1,
						XFDASHBOARD_TYPE_DRAG_ACTION);

	/**
	 * XfdashboardDropAction::can-drop:
	 * @self: The drop action receiving this signal
	 * @inDragAction: The #XfdashboardDragAction sending this signal
	 * @inX: The X coordinate (in widget's space) where drag ended
	 * @inY: The Y coordinate (in widget's space) where drag ended
	 *
	 * This signal is emitted by the #XfdashboardDragAction at @inDragAction
	 * to determine if the dragged widget dropped on the drop target's widget
	 * of #XfdashboardDropAction at @self can be handled. The drop coordinates
	 * at @inX and @inY are in the coordinate space of the drop target's widget.
	 * The connected signal handlers should return %TRUE if they can handle the
	 * drop and %FALSE if not. If any connected signal handler returns %FALSE
	 * the drop will not be accepted.
	 *
	 * The default implementation of #XfdashboardDropAction returns %TRUE
	 * if the action is enabled and the drop target widget of this action
	 * is visible and sensitive. Otherwise %FALSE.
	 *
	 * Returns: %TRUE if the drop is accepted, and %FALSE otherwise
	 */
	XfdashboardDropActionSignals[SIGNAL_CAN_DROP]=
		g_signal_new("can-drop",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardDropActionClass, can_drop),
						_xfdashboard_drop_action_stop_signal_on_first_false,
						NULL,
						_xfdashboard_marshal_BOOLEAN__OBJECT_INT_INT,
						G_TYPE_BOOLEAN,
						3,
						XFDASHBOARD_TYPE_DRAG_ACTION,
						G_TYPE_INT,
						G_TYPE_INT);

	/**
	 * XfdashboardDropAction::drop:
	 * @self: The drop action receiving this signal
	 * @inDragAction: The #XfdashboardDragAction sending this signal
	 * @inX: The X coordinate (in widget's space) where drag ended
	 * @inY: The Y coordinate (in widget's space) where drag ended
	 *
	 * This signal is emitted by the #XfdashboardDragAction at @inDragAction
	 * when the dragged widget is dropped on the drop target's widget of
	 * #XfdashboardDropAction at @self. This signal is only emitted if
	 * the previous signal emission of XfdashboardDropAction::can-drop
	 * returned %TRUE and this action at @self will never receive the
	 * signal XfdashboardDropAction::end.
	 *
	 * The drop coordinates at @inX and @inY are in the coordinate space of the
	 * drop target's widget.
	 */
	XfdashboardDropActionSignals[SIGNAL_DROP]=
		g_signal_new("drop",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardDropActionClass, drop),
						NULL,
						NULL,
						_xfdashboard_marshal_VOID__OBJECT_INT_INT,
						G_TYPE_NONE,
						3,
						XFDASHBOARD_TYPE_DRAG_ACTION,
						G_TYPE_INT,
						G_TYPE_INT);

	/**
	 * XfdashboardDropAction::end:
	 * @self: The drop action receiving this signal
	 * @inDragAction: The #XfdashboardDragAction sending this signal
	 *
	 * This signal is emitted by the #XfdashboardDragAction at @inDragAction
	 * when the dragged widget is dropped on a different drop target's widget
	 * or the drag action at @inDragAction was cancelled. If this signal
	 * is emitted, the signal XfdashboardDropAction::drop will never received
	 * by this #XfdashboardDropAction at @self.
	 */
	XfdashboardDropActionSignals[SIGNAL_END]=
		g_signal_new("end",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardDropActionClass, end),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__OBJECT,
						G_TYPE_NONE,
						1,
						XFDASHBOARD_TYPE_DRAG_ACTION);

	/**
	 * XfdashboardDropAction::drag-enter:
	 * @self: The drop action receiving this signal
	 * @inDragAction: The #XfdashboardDragAction sending this signal
	 *
	 * This signal is emitted by the #XfdashboardDragAction at @inDragAction
	 * when the dragged widget crosses into drop target's widget of this
	 * #XfdashboardDropAction at @self.
	 */
	XfdashboardDropActionSignals[SIGNAL_DRAG_ENTER]=
		g_signal_new("drag-enter",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardDropActionClass, drag_enter),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__OBJECT,
						G_TYPE_NONE,
						1,
						XFDASHBOARD_TYPE_DRAG_ACTION);

	/**
	 * XfdashboardDropAction::drag-motion:
	 * @self: The drop action receiving this signal
	 * @inDragAction: The #XfdashboardDragAction sending this signal
	 * @inX: The X coordinate (in widget's space)
	 * @inY: The Y coordinate (in widget's space)
	 *
	 * This signal is emitted by the #XfdashboardDragAction at @inDragAction
	 * whenever the dragged widget moves inside the drop target's widget of
	 * #XfdashboardDropAction at @self. The motion coordinates at @inX and @inY
	 * are in the coordinate space of the drop target's widget.
	 */
	XfdashboardDropActionSignals[SIGNAL_DRAG_MOTION]=
		g_signal_new("drag-motion",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardDropActionClass, drag_motion),
						NULL,
						NULL,
						_xfdashboard_marshal_VOID__OBJECT_INT_INT,
						G_TYPE_NONE,
						3,
						XFDASHBOARD_TYPE_DRAG_ACTION,
						G_TYPE_INT,
						G_TYPE_INT);

	/**
	 * XfdashboardDropAction::drag-leave:
	 * @self: The drop action receiving this signal
	 * @inDragAction: The #XfdashboardDragAction sending this signal
	 *
	 * This signal is emitted by the #XfdashboardDragAction at @inDragAction
	 * when the dragged widget crosses out of drop target's widget of this
	 * #XfdashboardDropAction at @self.
	 */
	XfdashboardDropActionSignals[SIGNAL_DRAG_LEAVE]=
		g_signal_new("drag-leave",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardDropActionClass, drag_leave),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__OBJECT,
						G_TYPE_NONE,
						1,
						XFDASHBOARD_TYPE_DRAG_ACTION);
}

/* Object initialization
 * Create private structure and set up default values
 */
void xfdashboard_drop_action_init(XfdashboardDropAction *self)
{
	XfdashboardDropActionPrivate	*priv;

	priv=self->priv=xfdashboard_drop_action_get_instance_private(self);

	/* Set up default values */
	priv->destroySignalID=0;
	priv->widget=NULL;
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_drop_action_new:
 *
 * Returns a newly created #XfdashboardDropAction that registers the widget, to
 * which this action is bound to, as drop targets for drag actions.
 *
 * Returns: (transfer full): A newly #XfdashboardAction
 */
XfdashboardAction* xfdashboard_drop_action_new(void)
{
	return(g_object_new(XFDASHBOARD_TYPE_DROP_ACTION, NULL));
}

/**
 * xfdashboard_drop_action_get_targets:
 *
 * Returns a deep copy of all drop targets registered. The caller is responsible
 * to drop reference on each drop target in the returned list and to free the
 * list with g_slist_free(), e.g. g_slist_free_full(returned_list, g_object_unref);
 *
 * Returns: (element-type XfdashboardDropAction) (transfer full):
 *   A newly created #GSList with entries of type #XfdashboardDropAction
 */
GSList* xfdashboard_drop_action_get_targets(void)
{
	GSList	*entry;
	GSList	*copy=NULL;

	/* Create a deeply copied list of currently registered drop targets */
	for(entry=_xfdashboard_drop_action_targets; entry; entry=g_slist_next(entry))
	{
		copy=g_slist_prepend(copy, g_object_ref(entry->data));
	}

	return(copy);
}
