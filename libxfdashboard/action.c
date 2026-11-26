/*
 * action: An abstract base class for actions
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
 * SECTION:action
 * @short_description: An abstract base class for actions
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardAction is an abstract base class for use in actions. It manages
 * which widget the actions should be connected to, enables and disables actions
 * and manages blocks of other action if one is running, e.g. that no click
 * action emits a "clicked" signal if a drag action at the same widget is in
 * progress.
 *
 * This base class destroys action object instances automatically when the
 * widget is destroyed.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/action.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/debug.h>


/* Define this class in GObject system */
struct _XfdashboardActionPrivate
{
	/* Properties related */
	GtkWidget				*widget;
	gboolean				enabled;
};

G_DEFINE_ABSTRACT_TYPE_WITH_PRIVATE(XfdashboardAction,
									xfdashboard_action,
									G_TYPE_INITIALLY_UNOWNED)

/* Properties */
enum
{
	PROP_0,

	PROP_WIDGET,
	PROP_ENABLED,

	PROP_LAST
};

static GParamSpec* XfdashboardActionProperties[PROP_LAST]={ 0, };

/* Signals */
enum
{
	SIGNAL_ATTACHED,
	SIGNAL_DETACHED,

	SIGNAL_LAST
};

static guint XfdashboardActionSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Enable action */
static void _xfdashboard_action_enable(XfdashboardAction *self)
{
	XfdashboardActionClass		*klass;

	g_return_if_fail(XFDASHBOARD_IS_ACTION(self));

	klass=XFDASHBOARD_ACTION_GET_CLASS(self);
	if(klass->enable)
	{
		(klass->enable)(self);
	}
}

/* Disable action */
static void _xfdashboard_action_disable(XfdashboardAction *self)
{
	XfdashboardActionClass		*klass;

	g_return_if_fail(XFDASHBOARD_IS_ACTION(self));

	klass=XFDASHBOARD_ACTION_GET_CLASS(self);
	if(klass->disable)
	{
		(klass->disable)(self);
	}
}

/* Deconfigure old widget and configure new widget for observation by this
 * action.
 */
static void _xfdashboard_action_set_widget(XfdashboardAction *self,
											GtkWidget *inWidget)
{
	XfdashboardActionPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_ACTION(self));
	g_return_if_fail(inWidget==NULL || GTK_IS_WIDGET(inWidget));

	priv=self->priv;

	/* If no widget was provided then this action will be unbound (detached) */
	if(!inWidget)
	{
		/* Unbind from current widget */
		if(priv->widget)
		{
			/* Disable action for removal from current widget */
			if(priv->enabled) _xfdashboard_action_disable(self);

			/* Emit 'detached' signal to deconfigure action. This signal must
			 * be emitted before the widget is set to NULL and property changed
			 * notification is sent to keep xfdashboard_action_get_widget()
			 * returning a valid widget. But the signal must also emitted after
			 * it was disabled.
			 */
			g_signal_emit(self, XfdashboardActionSignals[SIGNAL_DETACHED], 0);

			/* Unset widget */
			priv->widget=NULL;

			/* Notify about property change */
			g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActionProperties[PROP_WIDGET]);
		}
	}
		/* Otherwise a widget was provided and this action should be bound to
		 * this widget (attached).
		 */
		 else
		 {
			/* An action can only be bound to one widget, so no widget must be
			 * bound to this action.
			 */
			if(priv->widget)
			{
				/* Show warning if it is not the same widget as already bound */
				if(priv->widget!=inWidget)
				{
					g_warning("The action of type '%s' is already attached to widget '%s' and cannot be attached to widget '%s'",
								G_OBJECT_TYPE_NAME(self),
								gtk_widget_get_name(priv->widget) ? gtk_widget_get_name(priv->widget) : G_OBJECT_TYPE_NAME(priv->widget),
								gtk_widget_get_name(inWidget) ? gtk_widget_get_name(inWidget) : G_OBJECT_TYPE_NAME(inWidget));
				}

				return;
			}

			/* Set widget */
			priv->widget=inWidget;

			/* Emit 'attached' signal to set up action for use with new widget.
			 * This signal must be emitted after the widget is set but before
			 * the property changed notification is sent and the action is
			 * enabled (if it is enabled).
			 */
			g_signal_emit(self, XfdashboardActionSignals[SIGNAL_ATTACHED], 0);

			/* Enable action again if it was enabled for use with new widget */
			if(priv->enabled) _xfdashboard_action_enable(self);

			/* Notify about property change */
			g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActionProperties[PROP_WIDGET]);
		}
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_action_dispose(GObject *inObject)
{
	XfdashboardAction			*self=XFDASHBOARD_ACTION(inObject);
	XfdashboardActionPrivate	*priv=self->priv;

	/* Release our allocated variables, order is important */
	if(priv->enabled)
	{
		_xfdashboard_action_disable(self);
		priv->enabled=FALSE;
	}

	if(priv->widget)
	{
		/* Deconfigure action for use with current widget */
		_xfdashboard_action_set_widget(self, NULL);

		/* Release pointer to widget */
		priv->widget=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_action_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_action_set_property(GObject *inObject,
												guint inPropID,
												const GValue *inValue,
												GParamSpec *inSpec)
{
	XfdashboardAction			*self=XFDASHBOARD_ACTION(inObject);

	switch(inPropID)
	{
		case PROP_ENABLED:
			xfdashboard_action_set_enabled(self, g_value_get_boolean(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_action_get_property(GObject *inObject,
												guint inPropID,
												GValue *outValue,
												GParamSpec *inSpec)
{
	XfdashboardAction			*self=XFDASHBOARD_ACTION(inObject);
	XfdashboardActionPrivate	*priv=self->priv;

	switch(inPropID)
	{
		case PROP_WIDGET:
			g_value_set_object(outValue, priv->widget);
			break;

		case PROP_ENABLED:
			g_value_set_boolean(outValue, priv->enabled);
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
static void xfdashboard_action_class_init(XfdashboardActionClass *klass)
{
	GObjectClass			*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	klass->set_widget=_xfdashboard_action_set_widget;

	gobjectClass->dispose=_xfdashboard_action_dispose;
	gobjectClass->set_property=_xfdashboard_action_set_property;
	gobjectClass->get_property=_xfdashboard_action_get_property;

	/* Define properties */
	/**
	* XfdashboardAction:widget:
	*
	* The widget receiving the #GdkEvents that this gesture will handle.
	*/
	XfdashboardActionProperties[PROP_WIDGET] =
	  g_param_spec_object("widget",
							"Widget",
							"Widget this action relates to",
							GTK_TYPE_WIDGET,
							G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

	/**
	* XfdashboardAction:enabled:
	*
	* Whether this action is enabled (if %TRUE) or disabled (if %FALSE)
	*/
	XfdashboardActionProperties[PROP_ENABLED] =
	  g_param_spec_boolean("enabled",
							"Enabled",
							"Whether this action is enabled",
							TRUE,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardActionProperties);

	/* Define signals */
	/**
	 * XfdashboardAction::attached:
	 * @self: A #XfdashboardAction
	 *
	 * This signal is emitted when the #XfdashboardAction implementation
	 * at @self was assigned to a #GtkWidget. The widget can be retrieved
	 * from XfdashboardAction:widget or xfdashboard_action_get_widget().
	 */
	XfdashboardActionSignals[SIGNAL_ATTACHED] =
		g_signal_new("attached",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_FIRST,
						G_STRUCT_OFFSET(XfdashboardActionClass, attached),
						NULL, NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);

	/**
	 * XfdashboardAction::detached:
	 * @self: A #XfdashboardAction
	 *
	 * This signal is emitted when the #XfdashboardAction implementation
	 * at @self will be removed from a #GtkWidget. The widget can be still be
	 * retrieved from XfdashboardAction:widget or xfdashboard_action_get_widget().
	 */
	XfdashboardActionSignals[SIGNAL_DETACHED] =
		g_signal_new("detached",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_FIRST,
						G_STRUCT_OFFSET(XfdashboardActionClass, detached),
						NULL, NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_action_init(XfdashboardAction *self)
{
	XfdashboardActionPrivate	*priv;

	priv=self->priv=xfdashboard_action_get_instance_private(self);

	/* Set up default values */
	priv->widget=NULL;
	priv->enabled=TRUE;
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_action_get_widget:
 * @self: A #XfdashboardAction
 *
 * Returns the widget being observed by the action at @self.
 *
 * Returns: (transfer none): The #GtkWidget being observed
 */
GtkWidget* xfdashboard_action_get_widget(XfdashboardAction *self)
{
	XfdashboardActionPrivate	*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_ACTION(self), NULL);

	priv=self->priv;

	/* Return widget this action handles */
	return(priv->widget);
}

/**
 * xfdashboard_action_get_enabled:
 * @self: A #XfdashboardAction
 *
 * Returns %TRUE if the action at @self is enabled or %FALSE if it is disabled.
 *
 * Returns: %TRUE if action is enabled or %FALSE if disabled
 */
gboolean xfdashboard_action_get_enabled(XfdashboardAction *self)
{
	XfdashboardActionPrivate	*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_ACTION(self), FALSE);

	priv=self->priv;

	/* Return enabled state */
	return(priv->enabled);
}

/**
 * xfdashboard_action_set_enabled:
 * @self: A #XfdashboardAction
 * @inEnabled: %TRUE to enable action, %FALSE to disable
 *
 * Enables or disables action at @self. If @inEnabled is set to %TRUE the action
 * will be enabled and if set to %FALSE it will be disabled.
 */
void xfdashboard_action_set_enabled(XfdashboardAction *self,
									gboolean inEnabled)
{
	XfdashboardActionPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_ACTION(self));

	priv=self->priv;

	/* Set value if changed */
	if(priv->enabled!=inEnabled)
	{
		/* Remember enable state */
		priv->enabled=inEnabled;

		/* Enable or disable action if a widget is set */
		if(priv->widget)
		{
			if(priv->enabled) _xfdashboard_action_enable(self);
				else _xfdashboard_action_disable(self);
		}

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActionProperties[PROP_ENABLED]);
	}
}
