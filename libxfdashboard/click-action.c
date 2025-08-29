/*
 * click-action: An action handling single and multiple button presses
 *               as well as touchpad presses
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
 * SECTION:click-action
 * @short_description: An action handling single and multiple button
 *   and touch pressed
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardClickAction is an action that recognized a sequence of a single
 * button or touch press as well as a sequence of multiple button or touch
 * presses. It may be limited to a specific button on creation with
 * xfdashboard_click_action_new_for_button().
 *
 * To handle this action at a widget, just create an object instance of
 * #XfdashboardClickAction and assign it to the widget.
 *
 * |[<!-- language="C" -->
 *   XfdashboardAction *action;
 *
 *   action=xfdashboard_click_action_new();
 *   xfdashboard_actor_add_action(action, widget);
 *   g_signal_connect(action, "clicked", my_clicked_callback, data);
 * ]|
 *
 * To check which button and how often it was pressed and released the
 * signal handler can call xfdashboard_click_action_get_button() and
 * xfdashboard_click_action_get_press_count() can be used.
 *
 * |[<!-- language="C" -->
 *   static void my_clicked_callback(XfdashboardClickAction *action, gpointer user_data)
 *   {
 *     guint button=xfdashboard_click_action_get_button(action);
 *     guint count=xfdashboard_click_action_get_press_count(action);
 *
 *     ...
 *   }
 * ]|
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/click-action.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/utils.h>
#include <libxfdashboard/debug.h>


/* Define this class in GObject system */
struct _XfdashboardClickActionPrivate
{
	/* Properties related */
	guint					limitButton;

	/* Instance related */
	GtkGesture				*clickAction;
	gboolean				clickActive;
	gboolean				clickCanEmitSignal;
	guint					clickPressCount;
	guint					clickReleaseCount;
	gdouble					clickInitialX;
	gdouble					clickInitialY;
	gdouble					clickLastX;
	gdouble					clickLastY;
	gint					clickLastSignalEmissionX;
	gint					clickLastSignalEmissionY;
	guint					clickButton;
};

G_DEFINE_TYPE_WITH_PRIVATE(XfdashboardClickAction,
							xfdashboard_click_action,
							XFDASHBOARD_TYPE_ACTION)

/* Properties */
enum
{
	PROP_0,

	PROP_LIMIT_BUTTON,

	PROP_LAST
};

static GParamSpec* XfdashboardClickActionProperties[PROP_LAST]={ 0, };

/* Signals */
enum
{
	SIGNAL_CLICKED,
	SIGNAL_FINAL_CLICKED,

	SIGNAL_LAST
};

static guint XfdashboardClickActionSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Emit "clicked" signal if possible and reset click data */
static void _xfdashboard_click_action_click_emit_signal(XfdashboardClickAction *self)
{
	XfdashboardClickActionPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_CLICK_ACTION(self));

	priv=self->priv;

	/* Emit signal if we can emit it */

	if(priv->clickCanEmitSignal)
	{
		g_signal_emit(self, XfdashboardClickActionSignals[SIGNAL_FINAL_CLICKED], 0);
	}

	/* Reset click data */
	priv->clickCanEmitSignal=FALSE;
	priv->clickReleaseCount=0;
	priv->clickButton=0;
}

/* Check if we can emit "clicked" signal and update internal emission-possible
 * state if requested.
 */
static gboolean _xfdashboard_click_action_click_could_emit_signal(XfdashboardClickAction *self,
																	gboolean inUpdateInternalEmitState)
{
	XfdashboardClickActionPrivate	*priv;
	gboolean						canEmit;
	GtkWidget						*widget;
	graphene_rect_t					allocation={ 0, };

	g_return_val_if_fail(XFDASHBOARD_IS_CLICK_ACTION(self), FALSE);

	priv=self->priv;
	canEmit=priv->clickCanEmitSignal;

	/* If number of pressed and released buttons do not match, then we cannot
	 * emit eignal when gesture stops.
	 */
	if(priv->clickPressCount!=0 &&
		priv->clickPressCount!=priv->clickReleaseCount)
	{
		canEmit=FALSE;
	}

	/* If x and y coordinate of last event is not within widget, then we cannot
	 * emit eignal when gesture stops.
	 */
	widget=xfdashboard_action_get_widget(XFDASHBOARD_ACTION(self));
	if(!widget ||
		!gtk_widget_compute_bounds(widget, widget, &allocation) ||
		priv->clickLastX<0 || priv->clickLastX>=allocation.size.width ||
		priv->clickLastY<0 || priv->clickLastY>=allocation.size.height)
	{
		canEmit=FALSE;
	}

	/* Store result if we can emit signal when gesture stops if requested */
	if(inUpdateInternalEmitState) priv->clickCanEmitSignal=canEmit;

	/* Return result */
	return(canEmit);
}

/* A button was pressed */
static void _xfdashboard_click_action_on_click_pressed(XfdashboardClickAction *self,
														guint inPressCount,
														gdouble inX,
														gdouble inY,
														gpointer inUserData)
{
	XfdashboardClickActionPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_CLICK_ACTION(self));

	priv=self->priv;

	/* If no click is active then set flag that an click action started
	 * and set up.
	 */
	if(!priv->clickActive)
	{
		priv->clickActive=TRUE;
		priv->clickCanEmitSignal=TRUE;
		priv->clickPressCount=0;
		priv->clickReleaseCount=0;
		priv->clickInitialX=priv->clickLastX=inX;
		priv->clickInitialY=priv->clickLastY=inY;
		_xfdashboard_click_action_click_could_emit_signal(self, TRUE);
	}

	/* Remember press-count */
	priv->clickPressCount=inPressCount;
}

/* A button was released */
static void _xfdashboard_click_action_on_click_released(XfdashboardClickAction *self,
														guint inPressCount,
														gdouble inX,
														gdouble inY,
														gpointer inUserData)
{
	XfdashboardClickActionPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_CLICK_ACTION(self));
	g_return_if_fail(GTK_IS_GESTURE_CLICK(inUserData));

	priv=self->priv;

	/* Only handle button releases if a click is active */
	if(priv->clickActive)
	{
		/* Remember release-count */
		priv->clickReleaseCount=inPressCount;

		/* Emit "clicked" signal for each button release */
		priv->clickLastSignalEmissionX=inX;
		priv->clickLastSignalEmissionY=inY;
		g_signal_emit(self, XfdashboardClickActionSignals[SIGNAL_CLICKED], 0);

		/* Once the first "clicked" signal was emitted, we claim the event sequence
		 * to stop other gestures to react to this event sequences anymore.
		 */
		if(inPressCount==1)
		{
			gtk_gesture_set_state(GTK_GESTURE(priv->clickAction), GTK_EVENT_SEQUENCE_CLAIMED);
		}
	}

	/* If no click is active then check if can emit signal and emit it
	 * if possible.
	 */
	if(!priv->clickActive)
	{
		priv->clickLastX=inX;
		priv->clickLastY=inY;

		/* Check for last click and emit signal if we should */
		if(_xfdashboard_click_action_click_could_emit_signal(self, TRUE))
		{
			_xfdashboard_click_action_click_emit_signal(self);
		}
	}
}

/* A recognition of button presses and releases was stopped at gesture */
static void _xfdashboard_click_action_on_click_stopped(XfdashboardClickAction *self,
														gpointer inUserData)
{
	XfdashboardClickActionPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_CLICK_ACTION(self));
	g_return_if_fail(GTK_IS_GESTURE_CLICK(inUserData));

	priv=self->priv;

	/* If click is active then check if can emit signal and emit it
	 * if possible.
	 */
	if(priv->clickActive)
	{
		if(_xfdashboard_click_action_click_could_emit_signal(self, FALSE))
		{
			_xfdashboard_click_action_click_emit_signal(self);
		}
	}

	/* With "stop" event no click is active anymore */
	priv->clickActive=FALSE;
}

/* A recognition of button presses and releases has begun at gesture */
static void _xfdashboard_click_action_on_click_begin(XfdashboardClickAction *self,
														GdkEventSequence *inSequence,
														gpointer inUserData)
{
	XfdashboardClickActionPrivate	*priv;
	GtkGestureClick					*gesture;
	GdkEvent						*event;

	g_return_if_fail(XFDASHBOARD_IS_CLICK_ACTION(self));
	g_return_if_fail(GTK_IS_GESTURE_CLICK(inUserData));

	priv=self->priv;
	gesture=GTK_GESTURE_CLICK(inUserData);

	/* Get last event from gesture which has just begun */
	event=gtk_gesture_get_last_event(GTK_GESTURE(gesture), inSequence);
	if(gdk_event_get_event_type(event)==GDK_BUTTON_PRESS) priv->clickButton=gdk_button_event_get_button(event);
		else if(gdk_event_get_event_type(event)==GDK_TOUCH_BEGIN) priv->clickButton=GDK_BUTTON_PRIMARY;
}


/* IMPLEMENTATION: XfdashboardAction */

/* This action was detached from a widget */
static void _xfdashboard_click_action_detached(XfdashboardAction *inAction)
{
	XfdashboardClickAction			*self;
	XfdashboardClickActionPrivate	*priv;
	GtkWidget						*widget;

	g_return_if_fail(XFDASHBOARD_IS_CLICK_ACTION(inAction));

	self=XFDASHBOARD_CLICK_ACTION(inAction);
	priv=self->priv;

	/* Get current widget this action is detached from */
	widget=xfdashboard_action_get_widget(XFDASHBOARD_ACTION(self));

	/* If we have any click gesture created and connected, destroy it */
	if(priv->clickAction)
	{
		XFDASHBOARD_DEBUG(self, ACTION,
							"Destroying gesture %s of click action %s as widget %s was detached",
							G_OBJECT_TYPE_NAME(priv->clickAction),
							G_OBJECT_TYPE_NAME(self),
							widget ? G_OBJECT_TYPE_NAME(widget) : "<nil>");

		/* Remove gesture from widget */
		gtk_widget_remove_controller(widget, GTK_EVENT_CONTROLLER(priv->clickAction));

		/* Remove gesture */
		g_signal_handlers_disconnect_by_data(priv->clickAction, self);
		g_object_unref(priv->clickAction);
		priv->clickAction=NULL;
	}
}

/* This action was attached to a widget */
static void _xfdashboard_click_action_attached(XfdashboardAction *inAction)
{
	XfdashboardClickAction			*self;
	XfdashboardClickActionPrivate	*priv;
	GtkWidget						*widget;
	GtkPropagationPhase				phase;

	g_return_if_fail(XFDASHBOARD_IS_CLICK_ACTION(inAction));

	self=XFDASHBOARD_CLICK_ACTION(inAction);
	priv=self->priv;

	/* Get current widget this action will be attached to */
	widget=xfdashboard_action_get_widget(XFDASHBOARD_ACTION(self));

	/* If we have any click gesture created and connected, destroy it */
	if(priv->clickAction)
	{
		GtkEventController			*eventController;
		GtkWidget					*eventControllerWidget;

		/* Get event controller of gesture and the widget it relates to for
		 * removal.
		 */
		eventController=GTK_EVENT_CONTROLLER(priv->clickAction);
		eventControllerWidget=gtk_event_controller_get_widget(eventController);

		XFDASHBOARD_DEBUG(self, ACTION,
							"Destroying gesture %s for click action %s as widget will change from %s to %s",
							G_OBJECT_TYPE_NAME(priv->clickAction),
							G_OBJECT_TYPE_NAME(self),
							eventControllerWidget ? G_OBJECT_TYPE_NAME(eventControllerWidget) : "<nil>",
							widget ? G_OBJECT_TYPE_NAME(widget) : "<nil>");

		/* Remove gesture from widget */
		if(eventControllerWidget) gtk_widget_remove_controller(eventControllerWidget, eventController);

		/* Remove gesture */
		g_signal_handlers_disconnect_by_data(priv->clickAction, self);
		g_object_unref(priv->clickAction);
		priv->clickAction=NULL;
	}

	/* Set up click gesture and connect signals if a widget was provided */
	if(widget)
	{
		/* Set up click gesture */
		priv->clickAction=gtk_gesture_click_new();
		gtk_gesture_single_set_touch_only(GTK_GESTURE_SINGLE(priv->clickAction), FALSE);
		gtk_gesture_single_set_exclusive(GTK_GESTURE_SINGLE(priv->clickAction), TRUE);
		gtk_gesture_single_set_button(GTK_GESTURE_SINGLE(priv->clickAction), priv->limitButton);
		g_signal_connect_swapped(priv->clickAction, "begin", G_CALLBACK(_xfdashboard_click_action_on_click_begin), self);
		g_signal_connect_swapped(priv->clickAction, "pressed", G_CALLBACK(_xfdashboard_click_action_on_click_pressed), self);
		g_signal_connect_swapped(priv->clickAction, "released", G_CALLBACK(_xfdashboard_click_action_on_click_released), self);
		g_signal_connect_swapped(priv->clickAction, "stopped", G_CALLBACK(_xfdashboard_click_action_on_click_stopped), self);

		/* Depending on if action is enabled or disabled set phase when to
		 * deliver events from gesture whereby GTK_PHASE_NONE means at no time.
		 */
		if(xfdashboard_action_get_enabled(inAction)) phase=GTK_PHASE_BUBBLE;
			else phase=GTK_PHASE_NONE;
		gtk_event_controller_set_propagation_phase(GTK_EVENT_CONTROLLER(priv->clickAction), phase);

		/* Add gesture to widget and take an extra reference because
		 * gtk_widget_add_controller() does not take a reference but
		 * gtk_widget_remove_controller() will release a reference. It makes
		 * handling the gesture harder if we would not take an extra reference.
		 */
		g_object_ref(priv->clickAction);
		gtk_widget_add_controller(widget, GTK_EVENT_CONTROLLER(priv->clickAction));

		XFDASHBOARD_DEBUG(self, ACTION,
							"Assigned gesture %s to click action %s as widget %s was attached",
							G_OBJECT_TYPE_NAME(priv->clickAction),
							G_OBJECT_TYPE_NAME(self),
							widget ? G_OBJECT_TYPE_NAME(widget) : "<nil>");
	}
}

/* Enable action */
static void _xfdashboard_click_action_enable(XfdashboardAction *inAction)
{
	XfdashboardClickAction			*self;
	XfdashboardClickActionPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_CLICK_ACTION(inAction));

	self=XFDASHBOARD_CLICK_ACTION(inAction);
	priv=self->priv;

	/* If click gesture was set up then depending on if action is enabled or
	 * disabled set phase when to deliver events from gesture.
	 */
	if(priv->clickAction)
	{
		gtk_event_controller_set_propagation_phase(GTK_EVENT_CONTROLLER(priv->clickAction), GTK_PHASE_BUBBLE);
	}
}

/* Disable action */
static void _xfdashboard_click_action_disable(XfdashboardAction *inAction)
{
	XfdashboardClickAction			*self;
	XfdashboardClickActionPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_CLICK_ACTION(inAction));

	self=XFDASHBOARD_CLICK_ACTION(inAction);
	priv=self->priv;

	/* If click gesture was set up then set phase when to deliver events from
	 * gesture to GTK_PHASE_NONE which means at no time.
	 */
	if(priv->clickAction)
	{
		gtk_event_controller_set_propagation_phase(GTK_EVENT_CONTROLLER(priv->clickAction), GTK_PHASE_NONE);
	}
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_click_action_dispose(GObject *inObject)
{
	XfdashboardClickAction			*self=XFDASHBOARD_CLICK_ACTION(inObject);
	XfdashboardClickActionPrivate	*priv=self->priv;

	/* Release allocated resources */
	if(priv->clickAction)
	{
		GtkWidget					*widget;

		/* Remove gesture from widget */
		widget=gtk_event_controller_get_widget(GTK_EVENT_CONTROLLER(priv->clickAction));
		gtk_widget_remove_controller(widget, GTK_EVENT_CONTROLLER(priv->clickAction));

		/* Remove gesture */
		g_signal_handlers_disconnect_by_data(priv->clickAction, self);
		g_object_unref(priv->clickAction);
		priv->clickAction=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_click_action_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_click_action_set_property(GObject *inObject,
													guint inPropID,
													const GValue *inValue,
													GParamSpec *inSpec)
{
	XfdashboardClickAction			*self;
	XfdashboardClickActionPrivate	*priv;

	self=XFDASHBOARD_CLICK_ACTION(inObject);
	priv=self->priv;

	switch(inPropID)
	{
		case PROP_LIMIT_BUTTON:
			priv->limitButton=g_value_get_uint(inValue);
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_click_action_get_property(GObject *inObject,
													guint inPropID,
													GValue *outValue,
													GParamSpec *inSpec)
{
	XfdashboardClickAction			*self;
	XfdashboardClickActionPrivate	*priv;

	self=XFDASHBOARD_CLICK_ACTION(inObject);
	priv=self->priv;

	switch(inPropID)
	{
		case PROP_LIMIT_BUTTON:
			g_value_set_uint(outValue, priv->limitButton);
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
static void xfdashboard_click_action_class_init(XfdashboardClickActionClass *klass)
{
	GObjectClass			*gobjectClass=G_OBJECT_CLASS(klass);
	XfdashboardActionClass	*actionClass=XFDASHBOARD_ACTION_CLASS(klass);

	/* Override functions */
	actionClass->attached=_xfdashboard_click_action_attached;
	actionClass->detached=_xfdashboard_click_action_detached;
	actionClass->enable=_xfdashboard_click_action_enable;
	actionClass->disable=_xfdashboard_click_action_disable;

	gobjectClass->dispose=_xfdashboard_click_action_dispose;
	gobjectClass->set_property=_xfdashboard_click_action_set_property;
	gobjectClass->get_property=_xfdashboard_click_action_get_property;

	/* Define properties */
	/**
	* XfdashboardClickAction:limit-button:
	*
	* The button this action was limited to on creation. If it is zero, then
	* all button and touch presses of all buttons are recognized.
	*/
	XfdashboardClickActionProperties[PROP_LIMIT_BUTTON]=
		g_param_spec_uint("limit-button",
							"Limit button",
							"The button to limit this action to",
							0, G_MAXUINT,
							0,
							G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardClickActionProperties);

	/* Define signals */
	/**
	 * XfdashboardClickAction::clicked:
	 * @self: The click action sending this signal
	 *
	 * Emitted when a single or multiple click has been recognized (pressed
	 * and released once or multiple times within a duration).
	 */
	XfdashboardClickActionSignals[SIGNAL_CLICKED]=
		g_signal_new("clicked",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardClickActionClass, clicked),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);

	/**
	 * XfdashboardClickAction::final-clicked:
	 * @self: The click action sending this signal
	 *
	 * Emitted when the last click has been recognized (pressed and released
	 * once or multiple times within a duration) and no further recognition
	 * will happen for this sequence.
	 *
	 * This signal will be emitted once and a short time time after the last
	 * click occured while for each button "release" a ::clicked signal will
	 * be emitted always and immediately.
	 */
	XfdashboardClickActionSignals[SIGNAL_FINAL_CLICKED]=
		g_signal_new("final-clicked",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardClickActionClass, final_clicked),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_click_action_init(XfdashboardClickAction *self)
{
	XfdashboardClickActionPrivate	*priv;

	priv=self->priv=xfdashboard_click_action_get_instance_private(self);

	/* Set up default values */
	priv->limitButton=0;
	priv->clickAction=NULL;
	priv->clickActive=FALSE;
	priv->clickCanEmitSignal=FALSE;
	priv->clickPressCount=0;
	priv->clickReleaseCount=0;
	priv->clickInitialX=priv->clickLastX=0.0;
	priv->clickInitialY=priv->clickLastX=0.0;
	priv->clickLastSignalEmissionX=priv->clickLastSignalEmissionY=0;
	priv->clickButton=0;
}

/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_click_action_new:
 *
 * Returns a newly created #XfdashboardClickAction that recognizes single and
 * multiple button or touch presses for widget at @inWidget.
 *
 * Returns: (transfer full): A newly #XfdashboardAction
 */
XfdashboardAction* xfdashboard_click_action_new(void)
{
	return(g_object_new(XFDASHBOARD_TYPE_CLICK_ACTION, NULL));
}

/**
 * xfdashboard_click_action_new_for_button:
 * @inButton: The button to limit this action to
 *
 * Returns a newly created #XfdashboardClickAction that recognizes single and
 * multiple button of the specified button at @inButton for widget at @inWidget.
 *
 * If @inButton is zero, then button presses of all buttons are recognized and
 * is the same as creating this action with xfdashboard_click_action_new()
 * including touch presses.
 *
 * Returns: (transfer full): A newly #XfdashboardAction
 */
XfdashboardAction* xfdashboard_click_action_new_for_button(guint inButton)
{
	return(g_object_new(XFDASHBOARD_TYPE_CLICK_ACTION,
						"limit-button", inButton,
						NULL));
}

/**
 * xfdashboard_click_action_get_limit_button:
 * @self: A #XfdashboardClickAction
 *
 * Returns the button the action at @self was limited to. If it returns zero,
 * then button and touch presses of all buttons are recognized and the action
 * was not limited to any button.
 *
 * Returns: The button the action was limited to
 */
guint xfdashboard_click_action_get_limit_button(XfdashboardClickAction *self)
{
	XfdashboardClickActionPrivate	*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_CLICK_ACTION(self), 0);

	priv=self->priv;

	/* Return button this action is limited to */
	return(priv->limitButton);
}

/**
 * xfdashboard_click_action_get_button:
 * @self: A #XfdashboardClickAction
 *
 * Returns the button that was pressed or released at click action at @self.
 * The value returned is only valid while the ::clicked signal is handled by
 * a signal handler. Touch presses always return %GDK_BUTTON_PRIMARY.
 *
 * Returns: The button that was pressed and released
 */
guint xfdashboard_click_action_get_button(XfdashboardClickAction *self)
{
	XfdashboardClickActionPrivate	*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_CLICK_ACTION(self), 0);

	priv=self->priv;

	/* Return button pressed */
	return(priv->clickButton);
}

/**
 * xfdashboard_click_action_get_press_count:
 * @self: A #XfdashboardClickAction
 *
 * Returns the number of press and releases of button at click action at @self.
 * The value returned is only valid while the ::clicked signal is handled by
 * a signal handler.
 *
 * Returns: The number of press and releases of the button
 */
guint xfdashboard_click_action_get_press_count(XfdashboardClickAction *self)
{
	XfdashboardClickActionPrivate	*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_CLICK_ACTION(self), 0);

	priv=self->priv;

	/* Return number of button presses */
	return(priv->clickReleaseCount);
}

/**
 * xfdashboard_click_action_get_coords:
 * @self: A #XfdashboardClickAction
 * @outX: (out): Return location for the latest click event's X coordinate in
 *   widget coordinate space
 * @outY: (out): Return location for the latest click event's Y coordinate in
 *   widget coordinate space
 *
 * Retrieves the coordinates in widget coordinate space of the latest ::click
 * signal. The value returned is only valid while the ::clicked signal is
 * handled by a signal handler.
 */
void xfdashboard_click_action_get_coords(XfdashboardClickAction *self, gint *outX, gint *outY)
{
	XfdashboardClickActionPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_CLICK_ACTION(self));

	priv=self->priv;

	/* Set result values */
	if(outX) *outX=priv->clickLastSignalEmissionX;
	if(outY) *outY=priv->clickLastSignalEmissionY;
}
