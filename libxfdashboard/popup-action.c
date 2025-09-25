/*
 * popup-action: An action handling a single right button click and a long touch
 *               press to provide a pop-up menu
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
 * SECTION:popup-action
 * @short_description: An action combining handling single secondary button
 *   presses and long touch presses to set up and activate a pop-up menu
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardPopupAction is an action that recognized a sequence of a single
 * button but limited to the secondary button, the so-called right click. It
 * also recognizes long touch presses. If either the secondary button was
 * pressed and released for the first time in the sequence or a long touch press
 * was recognized, the ::popup signal is emitted and a #XfdashboardPopupMenu is
 * passed to the connected signals handler to set up the pop-up menu before it
 * is activated.
 *
 * To handle this action at an actor, just create an object instance of
 * #XfdashboardPopupAction and assign it to the widget. Also connect a signal
 * handler to the ::popup signal to set up the provided pop-up menu which gets
 * activated.
 *
 * |[<!-- language="C" -->
 *   static gboolean my_popup_callback(XfdashboardPopupAction *action,
 *                                     XfdashboardPopupMenu *inMenu,
 *                                     gpointer user_data)
 *   {
 *     ... add menu items to pop-up menu at inMenu ...
 *
 *     // Return TRUE to show the populated pop-up menu
 *     return(TRUE);
 *   }
 *
 *   static void setup_popup_action(XfdashboardActor *actor)
 *   {
 *     XfdashboardAction *action;
 *     gpointer           data=NULL;
 *
 *     action=xfdashboard_popup_action_new();
 *     xfdashboard_actor_add_action(actor, action);
 *     g_signal_connect(action, "popup", my_popup_callback, data);
 *   }
 * ]|
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/popup-action.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/marshal.h>
#include <libxfdashboard/utils.h>
#include <libxfdashboard/debug.h>


/* Define this class in GObject system */
struct _XfdashboardPopupActionPrivate
{
	/* Instance related */
	GtkGesture				*clickAction;
	GtkGesture				*longpressAction;
};

G_DEFINE_TYPE_WITH_PRIVATE(XfdashboardPopupAction,
							xfdashboard_popup_action,
							XFDASHBOARD_TYPE_ACTION)

/* Signals */
enum
{
	SIGNAL_POPUP,

	SIGNAL_LAST
};

static guint XfdashboardPopupActionSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Emit "clicked" signal if possible and reset click data */
static void _xfdashboard_popup_action_emit_popup_signal(XfdashboardPopupAction *self,
														gint inX,
														gint inY)
{
	GtkWidget						*popup;
	GtkWidget						*source;
	gboolean						doShow;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_ACTION(self));

	/* Create pop-up menu */
	source=xfdashboard_action_get_widget(XFDASHBOARD_ACTION(self));
	popup=xfdashboard_popup_menu_new(source);

	/* Emit signal */
	doShow=FALSE;
	g_signal_emit(self, XfdashboardPopupActionSignals[SIGNAL_POPUP], 0, popup, &doShow);

	/* Activate popup menu if it should be shown. We do not need to unref the
	 * pop-up menu object after activation because it will destroy itself when
	 * it is done. But if it should not be shown then unref the pop-up menu.
	 */
	if(doShow) xfdashboard_popup_menu_activate(XFDASHBOARD_POPUP_MENU(popup), inX, inY);
		else g_object_unref(popup);
}

/* A button was released */
static void _xfdashboard_popup_action_on_click_released(XfdashboardPopupAction *self,
														guint inPressCount,
														gdouble inX,
														gdouble inY,
														gpointer inUserData)
{
	GtkWidget						*source;
	gint							popupX, popupY;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_ACTION(self));
	g_return_if_fail(GTK_IS_GESTURE_CLICK(inUserData));

	/* Only emit "popup" signal if this is the first button release at the
	 * click action.
	 */
	if(inPressCount!=1)
	{
		g_print("%s: Do not emit 'popup' signal as this is not the first button release but %u\n", __FUNCTION__, inPressCount);
		return;
	}

	/* Translate coordinates where click happened to stage coordinates */
	source=xfdashboard_action_get_widget(XFDASHBOARD_ACTION(self));
	if(!xfdashboard_transform_coords_from_widget_to_stage(source, inX, inY, &popupX, &popupY))
	{
		/* Fallback to use pointer coordinates determined by pop-up menu */
		popupX=-1;
		popupY=-1;
	}

	/* Emit "popup" signal for the first button release */
	_xfdashboard_popup_action_emit_popup_signal(self, popupX, popupY);
}

/* A long touch press happened */
static void _xfdashboard_popup_action_on_longpress_pressed(XfdashboardPopupAction *self,
															gdouble inX,
															gdouble inY,
															gpointer inUserData)
{
	GtkWidget						*source;
	gint							popupX, popupY;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_ACTION(self));
	g_return_if_fail(GTK_IS_GESTURE_LONG_PRESS(inUserData));

	/* Translate coordinates where click happened to stage coordinates */
	source=xfdashboard_action_get_widget(XFDASHBOARD_ACTION(self));
	if(!xfdashboard_transform_coords_from_widget_to_stage(source, inX, inY, &popupX, &popupY))
	{
		/* Fallback to use pointer coordinates determined by pop-up menu */
		popupX=-1;
		popupY=-1;
	}

	/* Emit "popup" signal for the first button release */
	_xfdashboard_popup_action_emit_popup_signal(self, popupX, popupY);
}


/* IMPLEMENTATION: XfdashboardAction */

/* This action was detached from a widget */
static void _xfdashboard_popup_action_detached(XfdashboardAction *inAction)
{
	XfdashboardPopupAction			*self;
	XfdashboardPopupActionPrivate	*priv;
	GtkWidget						*widget;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_ACTION(inAction));

	self=XFDASHBOARD_POPUP_ACTION(inAction);
	priv=self->priv;

	/* Get current widget this action is detached from */
	widget=xfdashboard_action_get_widget(XFDASHBOARD_ACTION(self));

	/* If we have any click gesture or longpress gesture created and connected,
	 * destroy them.
	 */
	if(priv->clickAction)
	{
		XFDASHBOARD_DEBUG(self, ACTION,
							"Destroying click gesture %s of popup action %s as widget %s was detached",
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

	if(priv->longpressAction)
	{
		XFDASHBOARD_DEBUG(self, ACTION,
							"Destroying longpress gesture %s of popup action %s as widget %s was detached",
							G_OBJECT_TYPE_NAME(priv->longpressAction),
							G_OBJECT_TYPE_NAME(self),
							widget ? G_OBJECT_TYPE_NAME(widget) : "<nil>");

		/* Remove gesture from widget */
		gtk_widget_remove_controller(widget, GTK_EVENT_CONTROLLER(priv->longpressAction));

		/* Remove gesture */
		g_signal_handlers_disconnect_by_data(priv->longpressAction, self);
		g_object_unref(priv->longpressAction);
		priv->longpressAction=NULL;
	}
}

/* This action was attached to a widget */
static void _xfdashboard_popup_action_attached(XfdashboardAction *inAction)
{
	XfdashboardPopupAction			*self;
	XfdashboardPopupActionPrivate	*priv;
	GtkWidget						*widget;
	GtkEventController				*eventController;
	GtkWidget						*eventControllerWidget;
	GtkPropagationPhase				phase;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_ACTION(inAction));

	self=XFDASHBOARD_POPUP_ACTION(inAction);
	priv=self->priv;

	/* Get current widget this action will be attached to */
	widget=xfdashboard_action_get_widget(XFDASHBOARD_ACTION(self));

	/* If we have any click gesture or longpress gesture created and connected,
	 * destroy them.
	 */
	if(priv->clickAction)
	{
		/* Get event controller of gesture and the widget it relates to for
		 * removal.
		 */
		eventController=GTK_EVENT_CONTROLLER(priv->clickAction);
		eventControllerWidget=gtk_event_controller_get_widget(eventController);

		XFDASHBOARD_DEBUG(self, ACTION,
							"Destroying click gesture %s for popup action %s as widget will change from %s to %s",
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

	if(priv->longpressAction)
	{
		/* Get event controller of gesture and the widget it relates to for
		 * removal.
		 */
		eventController=GTK_EVENT_CONTROLLER(priv->longpressAction);
		eventControllerWidget=gtk_event_controller_get_widget(eventController);

		XFDASHBOARD_DEBUG(self, ACTION,
							"Destroying longpress gesture %s for popup action %s as widget will change from %s to %s",
							G_OBJECT_TYPE_NAME(priv->longpressAction),
							G_OBJECT_TYPE_NAME(self),
							eventControllerWidget ? G_OBJECT_TYPE_NAME(eventControllerWidget) : "<nil>",
							widget ? G_OBJECT_TYPE_NAME(widget) : "<nil>");

		/* Remove gesture from widget */
		if(eventControllerWidget) gtk_widget_remove_controller(eventControllerWidget, eventController);

		/* Remove gesture */
		g_signal_handlers_disconnect_by_data(priv->longpressAction, self);
		g_object_unref(priv->longpressAction);
		priv->longpressAction=NULL;
	}

	/* Set up click gesture and longpress gesture and connect signals if a
	 * widget was provided.
	 */
	if(widget)
	{
		/* Set up click gesture */
		priv->clickAction=gtk_gesture_click_new();
		gtk_gesture_single_set_touch_only(GTK_GESTURE_SINGLE(priv->clickAction), FALSE);
		gtk_gesture_single_set_exclusive(GTK_GESTURE_SINGLE(priv->clickAction), TRUE);
		gtk_gesture_single_set_button(GTK_GESTURE_SINGLE(priv->clickAction), GDK_BUTTON_SECONDARY);
		g_signal_connect_swapped(priv->clickAction, "released", G_CALLBACK(_xfdashboard_popup_action_on_click_released), self);

		/* Set up longpress gesture */
		priv->longpressAction=gtk_gesture_long_press_new();
		gtk_gesture_single_set_exclusive(GTK_GESTURE_SINGLE(priv->longpressAction), TRUE);
		g_signal_connect_swapped(priv->longpressAction, "pressed", G_CALLBACK(_xfdashboard_popup_action_on_longpress_pressed), self);

		/* Depending on if action is enabled or disabled set phase when to
		 * deliver events from gesture whereby GTK_PHASE_NONE means at no time.
		 */
		if(xfdashboard_action_get_enabled(inAction)) phase=GTK_PHASE_BUBBLE;
			else phase=GTK_PHASE_NONE;
		gtk_event_controller_set_propagation_phase(GTK_EVENT_CONTROLLER(priv->clickAction), phase);
		gtk_event_controller_set_propagation_phase(GTK_EVENT_CONTROLLER(priv->longpressAction), phase);

		/* Add gesture to widget and take an extra reference because
		 * gtk_widget_add_controller() does not take a reference but
		 * gtk_widget_remove_controller() will release a reference. It makes
		 * handling the gesture harder if we would not take an extra reference.
		 */
		g_object_ref(priv->clickAction);
		gtk_widget_add_controller(widget, GTK_EVENT_CONTROLLER(priv->clickAction));

		XFDASHBOARD_DEBUG(self, ACTION,
							"Assigned click gesture %s to popup action %s as widget %s was attached",
							G_OBJECT_TYPE_NAME(priv->clickAction),
							G_OBJECT_TYPE_NAME(self),
							widget ? G_OBJECT_TYPE_NAME(widget) : "<nil>");

		g_object_ref(priv->longpressAction);
		gtk_widget_add_controller(widget, GTK_EVENT_CONTROLLER(priv->longpressAction));

		XFDASHBOARD_DEBUG(self, ACTION,
							"Assigned longpress gesture %s to popup action %s as widget %s was attached",
							G_OBJECT_TYPE_NAME(priv->longpressAction),
							G_OBJECT_TYPE_NAME(self),
							widget ? G_OBJECT_TYPE_NAME(widget) : "<nil>");

	}
}

/* Enable action */
static void _xfdashboard_popup_action_enable(XfdashboardAction *inAction)
{
	XfdashboardPopupAction			*self;
	XfdashboardPopupActionPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_ACTION(inAction));

	self=XFDASHBOARD_POPUP_ACTION(inAction);
	priv=self->priv;

	/* If click gesture was set up then depending on if action is enabled or
	 * disabled set phase when to deliver events from gesture. Do the same at
	 * the longpress gesture for touch presses.
	 */
	if(priv->clickAction)
	{
		gtk_event_controller_set_propagation_phase(GTK_EVENT_CONTROLLER(priv->clickAction), GTK_PHASE_BUBBLE);
	}

	if(priv->longpressAction)
	{
		gtk_event_controller_set_propagation_phase(GTK_EVENT_CONTROLLER(priv->longpressAction), GTK_PHASE_BUBBLE);
	}
}

/* Disable action */
static void _xfdashboard_popup_action_disable(XfdashboardAction *inAction)
{
	XfdashboardPopupAction			*self;
	XfdashboardPopupActionPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_ACTION(inAction));

	self=XFDASHBOARD_POPUP_ACTION(inAction);
	priv=self->priv;

	/* If click gesture was set up then set phase when to deliver events from
	 * gesture to GTK_PHASE_NONE which means at no time. Do the same at the
	 * longpress gesture for touch presses.
	 */
	if(priv->clickAction)
	{
		gtk_event_controller_set_propagation_phase(GTK_EVENT_CONTROLLER(priv->clickAction), GTK_PHASE_NONE);
	}

	if(priv->longpressAction)
	{
		gtk_event_controller_set_propagation_phase(GTK_EVENT_CONTROLLER(priv->longpressAction), GTK_PHASE_NONE);
	}
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_popup_action_dispose(GObject *inObject)
{
	XfdashboardPopupAction			*self=XFDASHBOARD_POPUP_ACTION(inObject);
	XfdashboardPopupActionPrivate	*priv=self->priv;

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

	if(priv->longpressAction)
	{
		GtkWidget					*widget;

		/* Remove gesture from widget */
		widget=gtk_event_controller_get_widget(GTK_EVENT_CONTROLLER(priv->longpressAction));
		gtk_widget_remove_controller(widget, GTK_EVENT_CONTROLLER(priv->longpressAction));

		/* Remove gesture */
		g_signal_handlers_disconnect_by_data(priv->longpressAction, self);
		g_object_unref(priv->longpressAction);
		priv->longpressAction=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_popup_action_parent_class)->dispose(inObject);
}

/* Class initialization
 * Override functions in parent classes and define properties
 * and signals
 */
static void xfdashboard_popup_action_class_init(XfdashboardPopupActionClass *klass)
{
	GObjectClass			*gobjectClass=G_OBJECT_CLASS(klass);
	XfdashboardActionClass	*actionClass=XFDASHBOARD_ACTION_CLASS(klass);

	/* Override functions */
	actionClass->attached=_xfdashboard_popup_action_attached;
	actionClass->detached=_xfdashboard_popup_action_detached;
	actionClass->enable=_xfdashboard_popup_action_enable;
	actionClass->disable=_xfdashboard_popup_action_disable;

	gobjectClass->dispose=_xfdashboard_popup_action_dispose;

	/* Define signals */
	/**
	 * XfdashboardPopupAction::popup:
	 * @self: The popup action sending this signal
	 *
	 * Emitted when a single right click or a long touch press has been
	 * recognized. The connected signal handlers get a popup menu to set up
	 * which is activated after it was set up.
	 */
	XfdashboardPopupActionSignals[SIGNAL_POPUP]=
		g_signal_new("popup",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardPopupActionClass, popup),
						NULL,
						NULL,
						_xfdashboard_marshal_BOOLEAN__OBJECT,
						G_TYPE_BOOLEAN,
						1,
						XFDASHBOARD_TYPE_POPUP_MENU);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_popup_action_init(XfdashboardPopupAction *self)
{
	XfdashboardPopupActionPrivate	*priv;

	priv=self->priv=xfdashboard_popup_action_get_instance_private(self);

	/* Set up default values */
	priv->clickAction=NULL;
}

/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_popup_action_new:
 *
 * Returns a newly created #XfdashboardPopupAction that recognizes single and
 * multiple button or touch presses for widget at @inWidget.
 *
 * Returns: (transfer full): A newly #XfdashboardAction
 */
XfdashboardAction* xfdashboard_popup_action_new(void)
{
	return(g_object_new(XFDASHBOARD_TYPE_POPUP_ACTION, NULL));
}
