/*
 * tooltip-action: An action to display a tooltip after a short timeout
 *                 without movement at the referred wigets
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
 * SECTION:tooltip-action
 * @short_description: An action showing a tooltip for a widget
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardTooltipAction is an action that waits for a timeout to expire
 * without moving the pointer on a widget. When the timeout expired without
 * moving the pointer the signal #XfdashboardTooltipAction::activating will be
 * emitted to offer a last chance to update the text the tooltip should show.
 * The text of this action can be set with xfdashboard_tooltip_action_set_text().
 *
 * To handle this action at a widget, just create an object instace of
 * #XfdashboardTooltipAction, set up the text to show in tooltip and assign it
 * to the widget.
 *
 * |[<!-- language="C" -->
 *   XfdashboardAction *action;
 *
 *   action=xfdashboard_tooltip_action_new();
 *   xfdashboard_tooltip_action_set_text(action, "my tooltip text");
 *   xfdashboard_actor_add_action(widget, action);
 * ]|
 *
 * As described above the signal #XfdashboardTooltipAction::activating will be
 * emitted before the tooltip is shown with the last chance to update the text
 * to show in tooltip.
 *
 * |[<!-- language="C" -->
 *   static void my_tooltip_callback(XfdashboardTooltipAction *action, gpointer user_data)
 *   {
 *     xfdashboard_tooltip_action_set_text(action, "my tooltip text");
 *   }
 *
 *   static void create_tooltip()
 *   {
 *     XfdashboardAction *action;
 *
 *     action=xfdashboard_tooltip_action_new();
 *     xfdashboard_actor_add_action(widget, action);
 *     g_signal_connect(action, "activating", my_tooltip_callback, NULL);
 *   }
 * ]|
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/tooltip-action.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/utils.h>
#include <libxfdashboard/debug.h>


/* Define this class in GObject system */
struct _XfdashboardTooltipActionPrivate
{
	/* Properties related */
	gchar					*tooltipText;

	/* Instance related */
	gulong					queryTooltipSignalID;
};

G_DEFINE_TYPE_WITH_PRIVATE(XfdashboardTooltipAction,
							xfdashboard_tooltip_action,
							XFDASHBOARD_TYPE_ACTION)

/* Properties */
enum
{
	PROP_0,

	PROP_TOOLTIP_TEXT,

	PROP_LAST
};

GParamSpec* XfdashboardTooltipActionProperties[PROP_LAST]={ 0, };

/* Signals */
enum
{
	SIGNAL_ACTIVATING,

	SIGNAL_LAST
};

static guint XfdashboardTooltipActionSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Checks if tooltip has to be shown and update tooltip text at provided tooltip */
gboolean _xfdashboard_tooltip_on_query_tooltip(XfdashboardTooltipAction *self,
												gint inX,
												gint inY,
												gboolean inKeyboardMode,
												GtkTooltip *inTooltip,
												gpointer inUserData)
{
	XfdashboardTooltipActionPrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_TOOLTIP_ACTION(self), FALSE);
	g_return_val_if_fail(GTK_IS_TOOLTIP(inTooltip), FALSE);
	g_return_val_if_fail(GTK_IS_WIDGET(inUserData), FALSE);

	priv=self->priv;

	/* If action was disabled, return FALSE to prevent tooltip shown */
	if(!xfdashboard_action_get_enabled(XFDASHBOARD_ACTION(self)))
	{
		/* Return FALSE to prevent tooltip shown */
		return(FALSE);
	}

	/* If we get here, we are going to show the tooltip. So emit "activating"
	 * signal to offer last chance to update the tooltip text before setting
	 * it and showing the tooltip.
	 */
	g_signal_emit(self, XfdashboardTooltipActionSignals[SIGNAL_ACTIVATING], 0);

	/* If no tooltip text was set, return FALSE to prevent tooltip shown */
	if(!priv->tooltipText)
	{
		/* Return FALSE to prevent tooltip shown */
		return(FALSE);
	}

	/* Set tooltip text at provided tooltip object */
	gtk_tooltip_set_markup(inTooltip, priv->tooltipText);

	/* Return TRUE to show tooltip for widget */
	return(TRUE);
}


/* IMPLEMENTATION: XfdashboardAction */

/* This action was detached to a widget */
static void _xfdashboard_tooltip_action_detached(XfdashboardAction *inAction)
{
	XfdashboardTooltipAction			*self;
	XfdashboardTooltipActionPrivate		*priv;
	GtkWidget							*widget;

	g_return_if_fail(XFDASHBOARD_IS_TOOLTIP_ACTION(inAction));

	self=XFDASHBOARD_TOOLTIP_ACTION(inAction);
	priv=self->priv;

	/* Get current widget this action will be detached from */
	widget=xfdashboard_action_get_widget(XFDASHBOARD_ACTION(self));

	/* Disable tooltips at widget */
	gtk_widget_set_has_tooltip(widget, FALSE);

	/* Disconnect signal handler from widget */
	if(priv->queryTooltipSignalID)
	{
		XFDASHBOARD_DEBUG(self, ACTION,
							"Removed 'query-tootip' signal handler at tooltip action %s@%p as widget %s@%p detached",
							G_OBJECT_TYPE_NAME(self), self,
							widget ? G_OBJECT_TYPE_NAME(widget) : "<nil>", widget);

		g_signal_handler_disconnect(widget, priv->queryTooltipSignalID);
		priv->queryTooltipSignalID=0L;
	}
}

/* This action was attached to a widget */
static void _xfdashboard_tooltip_action_attached(XfdashboardAction *inAction)
{
	XfdashboardTooltipAction			*self;
	XfdashboardTooltipActionPrivate		*priv;
	GtkWidget							*widget;

	g_return_if_fail(XFDASHBOARD_IS_TOOLTIP_ACTION(inAction));

	self=XFDASHBOARD_TOOLTIP_ACTION(inAction);
	priv=self->priv;

	/* Get current widget this action is attached to */
	widget=xfdashboard_action_get_widget(inAction);

	/* Connect signals if a widget was provided */
	if(widget)
	{
		/* Connect signals on new widget */
		priv->queryTooltipSignalID=g_signal_connect_swapped(widget,
															"query-tooltip",
															G_CALLBACK(_xfdashboard_tooltip_on_query_tooltip),
															self);

		/* Disconnect signal handler from widget */
		XFDASHBOARD_DEBUG(self, ACTION,
							"Connected 'query-tooltip' signal handler for tooltip action %s@%p as widget %s@%p was attached",
							G_OBJECT_TYPE_NAME(self), self,
							widget ? G_OBJECT_TYPE_NAME(widget) : "<nil>", widget);

		/* Enable tooltips on new widget */
		gtk_widget_set_has_tooltip(widget, TRUE);
	}
}

/* Enable action */
static void _xfdashboard_tooltip_action_enable(XfdashboardAction *inAction)
{
	XfdashboardTooltipAction			*self;
	GtkWidget							*widget;

	g_return_if_fail(XFDASHBOARD_IS_TOOLTIP_ACTION(inAction));

	self=XFDASHBOARD_TOOLTIP_ACTION(inAction);

	/* Get current widget this action is attached to */
	widget=xfdashboard_action_get_widget(inAction);

	/* Enable tooltip to get signal handler triggered if a widget was set */
	if(widget)
	{
		/* Enable tooltips on widget (again) */
		gtk_widget_set_has_tooltip(widget, TRUE);
	}
}

/* Disable action */
static void _xfdashboard_tooltip_action_disable(XfdashboardAction *inAction)
{
	XfdashboardTooltipAction			*self;
	GtkWidget							*widget;

	g_return_if_fail(XFDASHBOARD_IS_TOOLTIP_ACTION(inAction));

	self=XFDASHBOARD_TOOLTIP_ACTION(inAction);

	/* Get current widget this action is attached to */
	widget=xfdashboard_action_get_widget(inAction);

	/* Disable tooltip to prevent our signal handler gets triggered if a widget
	 * was set.
	 */
	if(widget)
	{
		/* Disable tooltips on widget */
		gtk_widget_set_has_tooltip(widget, FALSE);
	}
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_tooltip_action_dispose(GObject *inObject)
{
	XfdashboardTooltipAction			*self=XFDASHBOARD_TOOLTIP_ACTION(inObject);
	XfdashboardTooltipActionPrivate		*priv=self->priv;

	/* Release allocated resources */
	if(priv->queryTooltipSignalID)
	{
		GtkWidget						*widget;

		/* Get current widget this action is attached to */
		widget=xfdashboard_action_get_widget(XFDASHBOARD_ACTION(self));
		if(widget)
		{
			/* Disable tooltips at widget */
			gtk_widget_set_has_tooltip(widget, FALSE);

			XFDASHBOARD_DEBUG(self, ACTION,
								"Removed 'query-tootip' signal handler at tooltip action %s@%p as widget %s@%p detached",
								G_OBJECT_TYPE_NAME(self), self,
								widget ? G_OBJECT_TYPE_NAME(widget) : "<nil>", widget);

			g_signal_handler_disconnect(widget, priv->queryTooltipSignalID);
			priv->queryTooltipSignalID=0L;
		}
			else
			{
				g_critical("Could not remove 'query-tootip' signal handler on dispose of %s as no widget is attached.",
							G_OBJECT_TYPE_NAME(self));
			}
	}

	if(priv->tooltipText)
	{
		g_free(priv->tooltipText);
		priv->tooltipText=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_tooltip_action_parent_class)->dispose(inObject);
}

/* Class initialization
 * Override functions in parent classes and define properties
 * and signals
 */
static void xfdashboard_tooltip_action_class_init(XfdashboardTooltipActionClass *klass)
{
	GObjectClass			*gobjectClass=G_OBJECT_CLASS(klass);
	XfdashboardActionClass	*actionClass=XFDASHBOARD_ACTION_CLASS(klass);

	/* Override functions */
	actionClass->attached=_xfdashboard_tooltip_action_attached;
	actionClass->detached=_xfdashboard_tooltip_action_detached;
	actionClass->enable=_xfdashboard_tooltip_action_enable;
	actionClass->disable=_xfdashboard_tooltip_action_disable;

	gobjectClass->dispose=_xfdashboard_tooltip_action_dispose;

	/* Define properties */
	/**
	 * XfdashboardTooltipAction:tooltip-text:
	 *
	 * The markup text to show at tooltip.
	 */
	XfdashboardTooltipActionProperties[PROP_TOOLTIP_TEXT]=
		g_param_spec_string("tooltip-text",
							"Tooltip text",
							"The text to display in a tooltip",
							NULL,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

	/* Define signals */
	/**
	 * XfdashboardTooltipAction::clicked:
	 * @self: The click action sending this signal
	 *
	 * Emitted when a single or multiple click has been recognized (pressed
	 * and released once or multiple times within a duration).
	 */
	XfdashboardTooltipActionSignals[SIGNAL_ACTIVATING]=
		g_signal_new("activating",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardTooltipActionClass, activating),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_tooltip_action_init(XfdashboardTooltipAction *self)
{
	XfdashboardTooltipActionPrivate	*priv;

	priv=self->priv=xfdashboard_tooltip_action_get_instance_private(self);

	/* Set up default values */
	priv->tooltipText=NULL;
	priv->queryTooltipSignalID=0L;
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_tooltip_action_new:
 *
 * Returns a newly created #XfdashboardTooltipAction that shows a tooltip.
 *
 * Returns: (transfer full) a newly #XfdashboardAction
 */
XfdashboardAction* xfdashboard_tooltip_action_new(void)
{
	return(g_object_new(XFDASHBOARD_TYPE_TOOLTIP_ACTION, NULL));
}

/**
 * xfdashboard_tooltip_action_get_text:
 * @self: A #XfdashboardTooltipAction
 *
 * Returns the text for the tooltip stored at @self and used to display the
 * tooltip.
 *
 * Returns: The tooltip text or %NULL is no text was set.
 */
const gchar* xfdashboard_tooltip_action_get_text(XfdashboardTooltipAction *self)
{
	XfdashboardTooltipActionPrivate	*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_TOOLTIP_ACTION(self), NULL);

	priv=self->priv;

	/* Return tooltip text */
	return(priv->tooltipText);
}

/**
 * xfdashboard_tooltip_action_set_text:
 * @self: A #XfdashboardTooltipAction
 * @inTooltipText: The tooltip text
 *
 * Sets the tooltip text at @self to @inTooltipText. If set to %NULL, no tooltip
 * text will be shown for the widget of this action.
 */
void xfdashboard_tooltip_action_set_text(XfdashboardTooltipAction *self, const gchar *inTooltipText)
{
	XfdashboardTooltipActionPrivate         *priv;

	g_return_if_fail(XFDASHBOARD_IS_TOOLTIP_ACTION(self));

	priv=self->priv;

	/* Set value if changed */
	if(g_strcmp0(priv->tooltipText, inTooltipText)!=0)
	{
		/* Set value */
		if(priv->tooltipText)
		{
			g_free(priv->tooltipText);
			priv->tooltipText=NULL;
		}

		if(inTooltipText) priv->tooltipText=g_strdup(inTooltipText);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardTooltipActionProperties[PROP_TOOLTIP_TEXT]);
	}
}
