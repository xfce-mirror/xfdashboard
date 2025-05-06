/*
 * notification-area: An actor to display notifications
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
 * SECTION:notification-area
 * @short_description: A widget showing notifications
 * @include: libxfdashboard/libxfdashboard.h
 *
 * The #XfdashboardNotificationArea is a widget that displays notifications for
 * at least a configurable duration as set at #XfdashboardSettings, see
 * #XfdashboardSettings:min-notification-timeout, or when the notification was
 * closed, see xfdashboard_notification_close().
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/notification-area.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/box-layout.h>
#include <libxfdashboard/button.h>
#include <libxfdashboard/core.h>
#include <libxfdashboard/flow-layout.h>
#include <libxfdashboard/label.h>


/* Define this class in GObject system */
struct _XfdashboardNotificationAreaPrivate
{
	/* Properties related */
	gint						spacing;

	/* Instance related */
	GList						*notifications;
	guint						newNotificationSignalID;

	XfdashboardLayoutManager	*layout;
};

G_DEFINE_TYPE_WITH_PRIVATE(XfdashboardNotificationArea,
							xfdashboard_notification_area,
							XFDASHBOARD_TYPE_ACTOR)

/* Properties */
enum
{
	PROP_0,

	PROP_SPACING,

	PROP_LAST
};

static GParamSpec* XfdashboardNotificationAreaProperties[PROP_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* A notification mapping entry */
typedef struct
{
	XfdashboardNotificationArea		*self;
	XfdashboardNotification			*notification;
	GtkWidget						*actor;
	GtkWidget						*label;
	GtkWidget						*close;
	guint							timeoutID;
} XfdashboardNotificationAreaNotificationMapping;

/* The notification will be closed, so clean up all resources of it */
static void _xfdashboard_notification_area_on_notification_close(XfdashboardNotificationAreaNotificationMapping *inMapping,
																	gpointer inUserData)
{
	XfdashboardNotificationArea						*self;
	XfdashboardNotificationAreaPrivate				*priv;

	g_return_if_fail(inMapping);
	g_return_if_fail(inMapping->self && XFDASHBOARD_IS_NOTIFICATION_AREA(inMapping->self));
	g_return_if_fail(inMapping->notification && XFDASHBOARD_IS_NOTIFICATION(inMapping->notification));
	g_return_if_fail(XFDASHBOARD_IS_NOTIFICATION(inUserData));
	g_return_if_fail(inMapping->notification==inUserData);

	self=inMapping->self;
	priv=self->priv;

	/* Find mapping in list of notification mappings and remove it */
	priv->notifications=g_list_remove(priv->notifications, inMapping);

	/* Remove timeout source */
	if(inMapping->timeoutID) g_source_remove(inMapping->timeoutID);

	/* Destroy widget for notification to close */
	if(inMapping->actor) gtk_widget_unparent(inMapping->actor);

	/* Now release the extra reference on notification we took when creating the
	 * widget for this notification.
	 */
	if(inMapping->notification) g_object_unref(inMapping->notification);

	/* Free mapping */
	g_slice_free(XfdashboardNotificationAreaNotificationMapping, inMapping);
}

/* The timeout of a notification has been reached, so clean up all resources
 * it used.
 */
static void _xfdashboard_notification_area_on_notification_changed(XfdashboardNotificationAreaNotificationMapping *inMapping,
																	gpointer inUserData)
{
	XfdashboardLabelStyle							style;
	gchar											*subject;
	gchar											*message;

	g_return_if_fail(inMapping);
	g_return_if_fail(inMapping->self && XFDASHBOARD_IS_NOTIFICATION_AREA(inMapping->self));
	g_return_if_fail(inMapping->notification && XFDASHBOARD_IS_NOTIFICATION(inMapping->notification));
	g_return_if_fail(inMapping->label && GTK_IS_WIDGET(inMapping->label));

	subject=NULL;
	message=NULL;

	/* Set icon (if set) and text at label */
	style=XFDASHBOARD_LABEL_STYLE_TEXT;
	if(xfdashboard_notification_has_icon(inMapping->notification))
	{
		xfdashboard_label_set_icon(XFDASHBOARD_LABEL(inMapping->label),
									xfdashboard_notification_get_icon(inMapping->notification));
		style=XFDASHBOARD_LABEL_STYLE_BOTH;
	}

	if(xfdashboard_notification_has_subject(inMapping->notification))
	{
		subject=g_strdup_printf("<b>%s</b>", xfdashboard_notification_get_subject(inMapping->notification));
	}

	if(xfdashboard_notification_has_message(inMapping->notification))
	{
		message=g_strdup_printf("<i>%s</i>", xfdashboard_notification_get_message(inMapping->notification));
	}

	xfdashboard_label_set_text_va(XFDASHBOARD_LABEL(inMapping->label),
									"%s%s%s",
									subject ? subject : "",
									(subject && message) ? "\n\n" : "",
									message ? message : "");
	xfdashboard_label_set_style(XFDASHBOARD_LABEL(inMapping->label), style);

}

/* The timeout of a notification has been reached, so clean up all resources
 * it used.
 */
static gboolean _xfdashboard_notification_area_on_notification_timeout(XfdashboardNotificationAreaNotificationMapping *inMapping)
{
	g_return_val_if_fail(inMapping, G_SOURCE_REMOVE);
	g_return_val_if_fail(inMapping->self && XFDASHBOARD_IS_NOTIFICATION_AREA(inMapping->self), G_SOURCE_REMOVE);
	g_return_val_if_fail(inMapping->notification && XFDASHBOARD_IS_NOTIFICATION(inMapping->notification), G_SOURCE_REMOVE);

	/* Unset timeout ID as we will return G_SOURCE_REMOVE as result to get it
	 * removed and unsetting now will prevent this source being removed in
	 * notification "close" signal handler.
	 */
	inMapping->timeoutID=0;

	/* Request notification to close */
	xfdashboard_notification_close(inMapping->notification);

	/* Return G_SOURCE_REMOVE to get this timeout source removed */
	return(G_SOURCE_REMOVE);
}

/* The close button was clicked, so request notification to close */
static void _xfdashboard_notification_area_on_close_clicked(XfdashboardNotificationAreaNotificationMapping *inMapping,
															gpointer inUserData)
{
	g_return_if_fail(inMapping);
	g_return_if_fail(inMapping->self && XFDASHBOARD_IS_NOTIFICATION_AREA(inMapping->self));
	g_return_if_fail(inMapping->notification && XFDASHBOARD_IS_NOTIFICATION(inMapping->notification));
	g_return_if_fail(XFDASHBOARD_IS_BUTTON(inUserData));

	/* Request notification to close */
	xfdashboard_notification_close(inMapping->notification);
}

/* An action button was clicked, so emit action on notification */
static void _xfdashboard_notification_area_on_action_clicked(XfdashboardNotificationAction *inAction,
																gpointer inUserData)
{
	XfdashboardNotification					*notification;

	g_return_if_fail(inAction);
	g_return_if_fail(XFDASHBOARD_IS_BUTTON(inUserData));

	/* Get notification of action */
	notification=xfdashboard_notification_action_get_notification(inAction);

	/* Emit action signal of notification */
	xfdashboard_notification_emit_action(notification, inAction);
}

/* A new notification was created and should be shown */
static void _xfdashboard_notification_area_on_new_notification(XfdashboardNotificationArea *self,
																XfdashboardNotification	*inNotification,
																gpointer inUserData)
{
	XfdashboardNotificationAreaPrivate				*priv;
	XfdashboardNotificationAreaNotificationMapping	*mapping;
	XfdashboardLayoutManager						*layout;
	XfdashboardLabelStyle							style;
	gchar											*subject;
	gchar											*message;
	GSList											*actions;
	GtkWidget										*actionsArea;
	XfdashboardSettings								*settings;
	gint											timeoutMinInterval;
	gint											timeoutInterval;
	gboolean										needCloseAction;
	XfdashboardNotificationHints					notificationHints;
	GSList											*iter;

	g_return_if_fail(XFDASHBOARD_IS_NOTIFICATION_AREA(self));
	g_return_if_fail(XFDASHBOARD_IS_NOTIFICATION(inNotification));
	g_return_if_fail(XFDASHBOARD_IS_NOTIFICATION_MANAGER(inUserData));

	priv=self->priv;
	subject=NULL;
	message=NULL;

	/* Get hints of notification */
	notificationHints=xfdashboard_notification_get_hints(inNotification);

	/* Create a notification-widget-timeout mapping entry and add to list */
	mapping=g_slice_new0(XfdashboardNotificationAreaNotificationMapping);
	mapping->self=self;
	priv->notifications=g_list_prepend(priv->notifications, mapping);

	/* Create notification actor */
	mapping->actor=xfdashboard_actor_new();
	xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(mapping->actor), "notification");

	layout=xfdashboard_box_layout_new();
	xfdashboard_box_layout_set_orientation(XFDASHBOARD_BOX_LAYOUT(layout), GTK_ORIENTATION_VERTICAL);
	xfdashboard_actor_set_layout_manager(XFDASHBOARD_ACTOR(mapping->actor), layout);

	/* Build notification text from subject and message from notification */
	if(xfdashboard_notification_has_subject(inNotification))
	{
		subject=g_strdup_printf("<b>%s</b>", xfdashboard_notification_get_subject(inNotification));
	}

	if(xfdashboard_notification_has_message(inNotification))
	{
		message=g_strdup_printf("<i>%s</i>", xfdashboard_notification_get_message(inNotification));
	}

	/* Add label with icon (if set) and text to notification actor */
	mapping->label=xfdashboard_label_new();
	xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(mapping->label), "message");

	style=XFDASHBOARD_LABEL_STYLE_TEXT;
	if(xfdashboard_notification_has_icon(inNotification))
	{
		xfdashboard_label_set_icon(XFDASHBOARD_LABEL(mapping->label),
									xfdashboard_notification_get_icon(inNotification));
		style=XFDASHBOARD_LABEL_STYLE_BOTH;
	}

	xfdashboard_label_set_text_va(XFDASHBOARD_LABEL(mapping->label),
									"%s%s%s",
									subject ? subject : "",
									(subject && message) ? "\n\n" : "",
									message ? message : "");
	xfdashboard_label_set_style(XFDASHBOARD_LABEL(mapping->label), style);

	xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(mapping->actor), mapping->label);

	/* Add action area */
	actionsArea=xfdashboard_actor_new();
	xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(actionsArea), "action-area");

	layout=xfdashboard_box_layout_new();
	xfdashboard_box_layout_set_orientation(XFDASHBOARD_BOX_LAYOUT(layout), GTK_ORIENTATION_HORIZONTAL);
	xfdashboard_actor_set_layout_manager(XFDASHBOARD_ACTOR(actionsArea), layout);

	xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(mapping->actor), actionsArea);

	/* Determine if close button should be added. If so, add close button and
	 * connect "click" signal to request closing this notification.
	 */
	needCloseAction=TRUE;
	if(notificationHints & XFDASHBOARD_NOTIFICATION_HINT_NO_CLOSE)
	{
		needCloseAction=FALSE;

		/* We cannot allow to exclude the close button if no action was added
		 * and XFDASHBOARD_NOTIFICATION_HINT_PERSISTENT is set as the
		 * notification will never go away in any way.
		 */
		if(!xfdashboard_notification_has_actions(inNotification) &&
			(notificationHints & XFDASHBOARD_NOTIFICATION_HINT_PERSISTENT))
		{
			g_critical("Ignoring hint 'no-close' of notification with subject '%s' as hint 'persistent' is set as well and no action was added resulting in a never-closing notification",
						subject ? subject : "");

			needCloseAction=TRUE;
		}
	}

	if(needCloseAction)
	{
		/* Add close button */
		mapping->close=xfdashboard_button_new();
		xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(mapping->close), "action");
		xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(mapping->close), "close");
		xfdashboard_label_set_style(XFDASHBOARD_LABEL(mapping->close), XFDASHBOARD_LABEL_STYLE_TEXT);
		xfdashboard_label_set_text(XFDASHBOARD_LABEL(mapping->close), _("Close"));
		xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(actionsArea), mapping->close);

		/* Connect signal to close button */
		g_signal_connect_swapped(mapping->close,
									"clicked",
									G_CALLBACK(_xfdashboard_notification_area_on_close_clicked),
									mapping);
	}

	/* Add button for each action of notification */
	actions=xfdashboard_notification_get_actions(inNotification);
	for(iter=actions; iter; iter=g_slist_next(iter))
	{
		XfdashboardNotificationAction				*action;
		GtkWidget									*actionActor;
		gchar										*actionActorClass;

		/* Skip invalid action entries */
		if(!iter->data) continue;

		/* Get action */
		action=(XfdashboardNotificationAction*)iter->data;

		/* Add action button */
		actionActor=xfdashboard_button_new();

		xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(actionActor), "action");

		actionActorClass=g_strdup_printf("action-id-%s", xfdashboard_notification_action_get_id(action));
		xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(actionActor), actionActorClass);
		g_free(actionActorClass);

		xfdashboard_label_set_style(XFDASHBOARD_LABEL(actionActor), XFDASHBOARD_LABEL_STYLE_BOTH);
		xfdashboard_label_set_text(XFDASHBOARD_LABEL(actionActor), xfdashboard_notification_action_get_title(action));
		xfdashboard_label_set_icon(XFDASHBOARD_LABEL(actionActor), xfdashboard_notification_action_get_icon(action));
		gtk_widget_insert_after(actionActor, GTK_WIDGET(actionsArea), NULL);

		/* Connect signal to action button */
		g_signal_connect_swapped(actionActor,
									"clicked",
									G_CALLBACK(_xfdashboard_notification_area_on_action_clicked),
									action);
	}

	/* Hide action area if no action button was added */
	if(!gtk_widget_get_first_child(actionsArea))
	{
		gtk_widget_set_visible(actionsArea, FALSE);
	}

	/* Add notification widget to this notification area */
	xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), mapping->actor);

	/* Connect signal at notification to get notified when to destroy the widget
	 * for this notification and when it was updated to reflect the changes.
	 */
	g_signal_connect_swapped(inNotification,
								"close",
								G_CALLBACK(_xfdashboard_notification_area_on_notification_close),
								mapping);

	g_signal_connect_swapped(inNotification,
								"changed",
								G_CALLBACK(_xfdashboard_notification_area_on_notification_changed),
								mapping);

	/* Set up and add timeout source for this notification when to request
	 * closing this notification at last. The timeout interval differs and
	 * depends on the length of the notification text to show but never drops
	 * below the minimum timeout configured. The interval is calculated by one
	 * second for 30 characters.
	 */
	if(!(notificationHints & XFDASHBOARD_NOTIFICATION_HINT_PERSISTENT))
	{
		settings=xfdashboard_core_get_settings();

		timeoutMinInterval=xfdashboard_settings_get_notification_timeout(settings);

		timeoutInterval=0;
		if(subject) timeoutInterval+=strlen(subject);
		if(message) timeoutInterval+=strlen(message);

		timeoutInterval=MAX((gint)(timeoutInterval*0.3f), timeoutMinInterval);

		mapping->timeoutID=g_timeout_add(timeoutInterval,
											(GSourceFunc)_xfdashboard_notification_area_on_notification_timeout,
											mapping);
	}

	/* Now take an extra reference on notification object to keep it alive,
	 * otherwise it would be closed directly.
	 */
	mapping->notification=g_object_ref(inNotification);

	/* Release allocated resources */
	if(message) g_free(message);
	if(subject) g_free(subject);
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_notification_area_dispose_free_mapping(XfdashboardNotificationAreaNotificationMapping *inMapping)
{
	g_return_if_fail(inMapping);

	/* Remove timeout source */
	if(inMapping->timeoutID) g_source_remove(inMapping->timeoutID);

	/* Destroy widget for notification to close */
	if(inMapping->actor) gtk_widget_unparent(inMapping->actor);

	/* Now release the extra reference on notification we took when creating the
	 * widget for this notification.
	 */
	if(inMapping->notification) g_object_unref(inMapping->notification);

	/* Free mapping */
	g_slice_free(XfdashboardNotificationAreaNotificationMapping, inMapping);
}

static void _xfdashboard_notification_area_dispose(GObject *inObject)
{
	XfdashboardNotificationArea			*self=XFDASHBOARD_NOTIFICATION_AREA(inObject);
	XfdashboardNotificationAreaPrivate	*priv=self->priv;

	/* Release allocated resources */
	if(priv->newNotificationSignalID)
	{
		g_signal_handler_disconnect(xfdashboard_core_get_notification_manager(),
									priv->newNotificationSignalID);
		priv->newNotificationSignalID=0;
	}

	if(priv->notifications)
	{
		g_list_free_full(priv->notifications, (GDestroyNotify)_xfdashboard_notification_area_dispose_free_mapping);
		priv->notifications=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_notification_area_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_notification_area_set_property(GObject *inObject,
												guint inPropID,
												const GValue *inValue,
												GParamSpec *inSpec)
{
	XfdashboardNotificationArea			*self=XFDASHBOARD_NOTIFICATION_AREA(inObject);

	switch(inPropID)
	{
		case PROP_SPACING:
			xfdashboard_notification_area_set_spacing(self, g_value_get_int(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_notification_area_get_property(GObject *inObject,
												guint inPropID,
												GValue *outValue,
												GParamSpec *inSpec)
{
	XfdashboardNotificationArea			*self=XFDASHBOARD_NOTIFICATION_AREA(inObject);
	XfdashboardNotificationAreaPrivate	*priv=self->priv;

	switch(inPropID)
	{
		case PROP_SPACING:
			g_value_set_int(outValue, priv->spacing);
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
static void xfdashboard_notification_area_class_init(XfdashboardNotificationAreaClass *klass)
{
	GObjectClass			*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	gobjectClass->dispose=_xfdashboard_notification_area_dispose;
	gobjectClass->set_property=_xfdashboard_notification_area_set_property;
	gobjectClass->get_property=_xfdashboard_notification_area_get_property;

	/* Define properties */
	/**
	 * XfdashboardNotificationArea:spacing:
	 *
	 * The space in pixels between notifications.
	 */
	XfdashboardNotificationAreaProperties[PROP_SPACING]=
		g_param_spec_int("spacing",
							"Spacing",
							"The spacing between children",
							0, G_MAXINT,
							0,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardNotificationAreaProperties);

	/* Define stylable properties */
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardNotificationAreaProperties[PROP_SPACING]);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_notification_area_init(XfdashboardNotificationArea *self)
{
	XfdashboardNotificationAreaPrivate	*priv;

	priv=self->priv=xfdashboard_notification_area_get_instance_private(self);

	/* Set up default values */
	priv->notifications=NULL;
	priv->spacing=0;

	/* Set up this widget */
	priv->layout=xfdashboard_box_layout_new();
	xfdashboard_box_layout_set_orientation(XFDASHBOARD_BOX_LAYOUT(priv->layout), GTK_ORIENTATION_VERTICAL);
	xfdashboard_actor_set_layout_manager(XFDASHBOARD_ACTOR(self), priv->layout);

	/* Connect to notification manager to get notified about new notifications */
	priv->newNotificationSignalID=
		g_signal_connect_swapped(xfdashboard_core_get_notification_manager(),
									"send",
									G_CALLBACK(_xfdashboard_notification_area_on_new_notification),
									self);
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_notification_area_new:
 *
 * Creates a new notification area.
 *
 * Returns: (transfer full): A newly #XfdashboardNotificationArea
 */
GtkWidget* xfdashboard_notification_area_new(void)
{
	return(g_object_new(XFDASHBOARD_TYPE_NOTIFICATION_AREA, NULL));
}

/**
 * xfdashboard_notification_area_get_spacing:
 * @self: A #XfdashboardNotificationArea
 *
 * Gets the spacing in pixels at @self between notifications.
 *
 * Returns: The spacing between notifications
 */
gint xfdashboard_notification_area_get_spacing(XfdashboardNotificationArea *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_NOTIFICATION_AREA(self), 0);

	return(self->priv->spacing);
}

/**
 * xfdashboard_notification_area_set_spacing:
 * @self: A #XfdashboardNotificationArea
 * @inSpacing: The spacing between notifications in pixels
 *
 * Sets the spacing between notifications to @inSpacing in pixels at @self.
 */
void xfdashboard_notification_area_set_spacing(XfdashboardNotificationArea *self, const gint inSpacing)
{
	XfdashboardNotificationAreaPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_NOTIFICATION_AREA(self));
	g_return_if_fail(inSpacing>=0);

	priv=self->priv;

	/* Set value if changed */
	if(priv->spacing!=inSpacing)
	{
		/* Set value */
		priv->spacing=inSpacing;

		/* Update layout manager */
		xfdashboard_box_layout_set_spacing(XFDASHBOARD_BOX_LAYOUT(priv->layout), priv->spacing);

		/* Queue a resize and relayout */
		gtk_widget_queue_resize(GTK_WIDGET(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardNotificationAreaProperties[PROP_SPACING]);
	}
}
