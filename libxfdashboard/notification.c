/*
 * notification: A informational object for notifications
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
 * SECTION:notification
 * @short_description: A informational object for notifications
 * @include: libxfdashboard/libxfdashboard.h
 *
 * The #XfdashboardNotification is an informational object for notifications
 * which provides information like the subject, the message and the icon for
 * a notification. An object interested in this information can use them to
 * display a notification widget.
 *
 * A #XfdashboardNotification can be created with xfdashboard_notification_new()
 * and set up with the xfdashboard_notification_set_*() family. Althrough all
 * information are optional, at least a message should be set. After setting
 * up the notification, it can be send with xfdashboard_notification_send()
 * which emits the #XfdashboardNotificationManager::send signal through
 * #XfdashboardNotificationManager to which each object interested in
 * notifications are connected to. Then at last the notification should be
 * released by calling g_object_unef().
 *
 * |[<!-- language="C" -->
 *   XfdashboardNotification *notification;
 *
 *   notification=xfdashboard_notification_new();
 *   xfdashboard_notification_set_message(notification, "my message");
 *   // Set up notification as required
 *   xfdashboard_notification_send(notification);
 *   g_object_unref(notification);
 * ]|
 *
 * The last step with releasing the reference on the notification after sending
 * it can be skipped if the notification object is still needed, e.g. for
 * updating any information like the subject, the message or the icon. In this
 * case a signal handler must be connected to the ::close signal of the
 * notification and the signal handler must release its reference on this object
 * with g_object_unref() when called.
 *
 * |[<!-- language="C" -->
 *   static void on_close(XfdashboardNotification *notification,
 *                        gpointer inUserData)
 *   {
 *      // Release the reference now as the notification wants to be close
 *      g_object_unref(notification);
 *   }
 *
 *   XfdashboardNotification *notification;
 *
 *   notification=xfdashboard_notification_new();
 *   xfdashboard_notification_set_message(notification, "my message");
 *   // Set up notification as required
 *   g_signal_connect(inNotification, "close", on_close, NULL);
 *   xfdashboard_notification_send(notification);
 * ]|
 *
 * Signal handlers to any signal of a notification should be connected before
 * it it send.
 *
 * It is possible to set hints for a notification which specify how it should
 * should be presented. Hints can only be set before a notification was sent.
 * See #XfdashboardNotificationHints and xfdashboard_notification_set_hints().
 *
 * Also actions add be added to nofitications. Actions allow an user to perform
 * tasks on specific notification as long as it displayed. See
 * xfdashboard_notification_add_action() for adding actions to a notification
 * and xfdashboard_notification_get_actions() to retrieve them.
 *
 * |[<!-- language="C" -->
 *   static void on_myaction(XfdashboardNotification *notification,
 *                           const gchar *inID,
 *                           gpointer inUserData)
 *   {
 *      // Perform the action
 *   }
 *
 *   XfdashboardNotification *notification;
 *
 *   notification=xfdashboard_notification_new();
 *   xfdashboard_notification_set_message(notification, "my message");
 *   // Set up notification as required
 *   xfdashboard_notification_add_action(notification, "myaction", "My action title", NULL);
 *   g_signal_connect(inNotification, "action::myaction", on_myaction, NULL);
 *   xfdashboard_notification_send(notification);
 * ]| */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/notification.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/core.h>
#include <libxfdashboard/enums.h>
#include <libxfdashboard/marshal.h>
#include <libxfdashboard/debug.h>


/* Define this class in GObject system */
struct _XfdashboardNotificationPrivate
{
	/* Properties related */
	gchar							*subject;
	gchar							*message;
	XfdashboardImageInfo			*icon;

	XfdashboardNotificationHints	hints;

	/* Instance related */
	gboolean						wasSent;
	GSList							*actions;
};

G_DEFINE_TYPE_WITH_PRIVATE(XfdashboardNotification,
							xfdashboard_notification,
							G_TYPE_OBJECT)

/* Properties */
enum
{
	PROP_0,

	PROP_SUBGJECT,
	PROP_MESSAGE,
	PROP_ICON,

	PROP_HINTS,

	PROP_LAST
};

static GParamSpec* XfdashboardNotificationProperties[PROP_LAST]={ 0, };

/* Signals */
enum
{
	SIGNAL_CHANGED,
	SIGNAL_CLOSE,
	SIGNAL_DESTROY,
	SIGNAL_ACTION,

	SIGNAL_LAST
};

static guint XfdashboardNotificationSignals[SIGNAL_LAST]={ 0, };


/* Object declaration (XfdashboardNotificationAction) */
struct _XfdashboardNotificationAction
{
	XfdashboardNotification		*notification;
	gchar						*id;
	gchar						*title;
	XfdashboardImageInfo		*icon;
};


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_notification_dispose_free_action(XfdashboardNotificationAction *inAction)
{
	g_return_if_fail(inAction);

	/* Free data of action */
	if(inAction->id) g_free(inAction->id);
	if(inAction->title) g_free(inAction->title);
	if(inAction->icon) xfdashboard_image_info_unref(inAction->icon);

	/* Free action data entry */
	g_free(inAction);
}

static void _xfdashboard_notification_dispose(GObject *inObject)
{
	XfdashboardNotification			*self=XFDASHBOARD_NOTIFICATION(inObject);
	XfdashboardNotificationPrivate	*priv=self->priv;

	/* Emit destroy signal for this notification before any resources is
	 * released to be still available in signal handlers for this signal.
	 * Usually no signal handlers should be connected anymore and no object
	 * should hold a reference to this object as otherwise this virtual dispose
	 * function should not have been called.
	 */
	g_signal_emit(self, XfdashboardNotificationSignals[SIGNAL_DESTROY], 0);

	/* Release allocated resources */
	if(priv->actions)
	{
		g_slist_free_full(priv->actions, (GDestroyNotify)_xfdashboard_notification_dispose_free_action);
		priv->actions=NULL;
	}

	if(priv->icon)
	{
		xfdashboard_image_info_unref(priv->icon);
		priv->icon=NULL;
	}

	if(priv->message)
	{
		g_free(priv->message);
		priv->message=NULL;
	}

	if(priv->subject)
	{
		g_free(priv->subject);
		priv->subject=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_notification_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_notification_set_property(GObject *inObject,
														guint inPropID,
														const GValue *inValue,
														GParamSpec *inSpec)
{
	XfdashboardNotification				*self;

	self=XFDASHBOARD_NOTIFICATION(inObject);

	switch(inPropID)
	{
		case PROP_SUBGJECT:
			xfdashboard_notification_set_subject(self, g_value_get_string(inValue));
			break;

		case PROP_MESSAGE:
			xfdashboard_notification_set_message(self, g_value_get_string(inValue));
			break;

		case PROP_ICON:
			xfdashboard_notification_set_icon(self, xfdashboard_value_get_image_info(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_notification_get_property(GObject *inObject,
														guint inPropID,
														GValue *outValue,
														GParamSpec *inSpec)
{
	XfdashboardNotification				*self;
	XfdashboardNotificationPrivate		*priv;

	self=XFDASHBOARD_NOTIFICATION(inObject);
	priv=self->priv;

	switch(inPropID)
	{
		case PROP_SUBGJECT:
			g_value_set_string(outValue, priv->subject);
			break;

		case PROP_MESSAGE:
			g_value_set_string(outValue, priv->message);
			break;

		case PROP_ICON:
			xfdashboard_value_set_image_info(outValue, priv->icon);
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
static void xfdashboard_notification_class_init(XfdashboardNotificationClass *klass)
{
	GObjectClass			*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	gobjectClass->dispose=_xfdashboard_notification_dispose;
	gobjectClass->set_property=_xfdashboard_notification_set_property;
	gobjectClass->get_property=_xfdashboard_notification_get_property;

	/* Define properties */
	/**
	* XfdashboardNotification:subject:
	*
	* The subject of notification in markup format.
	*/
	XfdashboardNotificationProperties[PROP_SUBGJECT]=
		g_param_spec_string("subject",
								"Subject",
								"Subject of notification",
								"",
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	* XfdashboardNotification:message:
	*
	* The message of notification in markup format.
	*/
	XfdashboardNotificationProperties[PROP_MESSAGE]=
		g_param_spec_string("message",
								"Message",
								"Message of notification",
								"",
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	* XfdashboardNotification:icon:
	*
	* The image info used for icon of notification.
	*/
	XfdashboardNotificationProperties[PROP_ICON]=
		xfdashboard_param_spec_image_info("icon",
											"Icon",
											"The image info for icon of notification",
											G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardNotification:hints:
	 *
	 * Specifies hints of type #XfdashboardNotificationHints how the
	 * notification should be presented.
	 */
	XfdashboardNotificationProperties[PROP_HINTS]=
		g_param_spec_flags("hints",
							"Hints",
							"Specifies hints how the notification should be presented",
							XFDASHBOARD_TYPE_NOTIFICATION_HINTS,
							0,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardNotificationProperties);

	/* Define signals */
	/**
	 * XfdashboardNotification::changed:
	 * @self: The notification sending this signal
	 *
	 * This signal is emitted by the notification at @self whenever any value,
	 * e.g. subject, message or icon, has changed after it was sent.
	 */
	XfdashboardNotificationSignals[SIGNAL_CHANGED]=
		g_signal_new("changed",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardNotificationClass, changed),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);

	/**
	 * XfdashboardNotification::close:
	 * @self: The notification sending this signal
	 *
	 * This signal is emitted by the notification at @self when it requests
	 * to be closed, i.e. should not be shown to user anymore.
	 */
	XfdashboardNotificationSignals[SIGNAL_CLOSE]=
		g_signal_new("close",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardNotificationClass, close),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);

	/**
	 * XfdashboardNotification::destroy:
	 * @self: The notification sending this signal
	 *
	 * This signal is emitted by the notification at @self when it the last
	 * reference is dropped and the notification is going to be finalized.
	 */
	XfdashboardNotificationSignals[SIGNAL_DESTROY]=
		g_signal_new("destroy",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardNotificationClass, destroy),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);

	/**
	 * XfdashboardNotification::action:
	 * @self: The notification sending this signal
	 * @inID: The ID of action to perform
	 *
	 * This signal is emitted by the notification at @self, e.g. by
	 * xfdashboard_notification_emit_action(), or can be used as action signal
	 * by any other instance when the installed action identified by its ID
	 * at @inID should be performed.
	 */
	XfdashboardNotificationSignals[SIGNAL_ACTION]=
		g_signal_new("action",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION | G_SIGNAL_DETAILED,
						0,
						NULL,
						NULL,
						g_cclosure_marshal_VOID__STRING,
						G_TYPE_NONE,
						1,
						G_TYPE_STRING);

}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_notification_init(XfdashboardNotification *self)
{
	XfdashboardNotificationPrivate		*priv;

	priv=self->priv=xfdashboard_notification_get_instance_private(self);

	/* Set up default values */
	priv->subject=g_strdup("");
	priv->message=g_strdup("");
	priv->icon=NULL;
	priv->hints=0;
	priv->wasSent=FALSE;
	priv->actions=NULL;
}


/* IMPLEMENTATION: Public API (XfdashboardNotification) */

/**
 * xfdashboard_notification_new:
 *
 * Creates a new empty notification with a default subject.
 *
 * Returns: (transfer full): a newly #XfdashboardNotification
 */
XfdashboardNotification* xfdashboard_notification_new(void)
{
	return(g_object_new(XFDASHBOARD_TYPE_NOTIFICATION, NULL));
}

/**
 * xfdashboard_notification_send:
 * @self: A #XfdashboardNotification
 *
 * Emits the ::send signal through #XfdashboardNotificationManager to inform
 * each object connected to this signal about this new notification. Rach
 * notification can be sent once, so subsequent calls on this function for a
 * notification already sent will be silently ignored and this signal will not
 * be emitted again.
 */
void xfdashboard_notification_send(XfdashboardNotification *self)
{
	XfdashboardNotificationPrivate		*priv;
	XfdashboardNotificationManager		*notificationManager;

	g_return_if_fail(XFDASHBOARD_IS_NOTIFICATION(self));

	priv=self->priv;

	/* Check if notification was not already sent */
	if(priv->wasSent)
	{
		g_critical("The notification with subject '%s' was sent already.",
					priv->subject);
		return;
	}

	/* Set flag that notification was sent now and before it will be sent in any
	 * next step.
	 */
	priv->wasSent=TRUE;

	/* Connect to notification manager and use it as proxy to emit creation
	 * signal and to notify any connected actor to this signal of notification
	 * manager to show the information of this notification object.
	 */
	notificationManager=xfdashboard_core_get_notification_manager();
	g_signal_emit_by_name(notificationManager, "send", self);
}

/**
 * xfdashboard_notification_close:
 * @self: A #XfdashboardNotification
 *
 * Sends the ::close signal to inform all notification handling objects to
 * destroy the widget for notification at @self and to release their reference
 * to this notification which will destroy the notification at @self when the
 * reference counter drops to zero.
 */
void xfdashboard_notification_close(XfdashboardNotification *self)
{
	XfdashboardNotificationPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_NOTIFICATION(self));

	priv=self->priv;

	/* Set flag that notification was sent to prevent that this notification is
	 * sent if not done yet and as it should be closed now.
	 */
	priv->wasSent=TRUE;

	/* Emit close signal for this notification */
	g_signal_emit(self, XfdashboardNotificationSignals[SIGNAL_CLOSE], 0);
}

/**
 * xfdashboard_notification_has_subject:
 * @self: A #XfdashboardNotification
 *
 * Retrieves whether the subject of notification at @self is empty.
 *
 * Returns: %TRUE if subject is empty or %FALSE if not
 */
gboolean xfdashboard_notification_has_subject(XfdashboardNotification *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_NOTIFICATION(self), TRUE);

	return((self->priv->subject && *self->priv->subject) ? TRUE : FALSE);
}

/**
 * xfdashboard_notification_get_subject:
 * @self: A #XfdashboardNotification
 *
 * Returns the subject of notification at @self.
 *
 * Returns: (transfer none): The subject of notification
 */
const gchar* xfdashboard_notification_get_subject(XfdashboardNotification *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_NOTIFICATION(self), NULL);

	return(self->priv->subject);
}

/**
 * xfdashboard_notification_set_subject:
 * @self: A #XfdashboardNotification
 * @inSubject: The subject
 *
 * Sets the subject of notification at @self to @inSubject. The subject can be
 * marked up with the Pango text markup language.
 */
void xfdashboard_notification_set_subject(XfdashboardNotification *self, const gchar *inSubject)
{
	XfdashboardNotificationPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_NOTIFICATION(self));
	g_return_if_fail(inSubject);

	priv=self->priv;

	/* Set value if changed */
	if(g_strcmp0(priv->subject, inSubject)!=0)
	{
		/* Set value */
		if(priv->subject) g_free(priv->subject);
		priv->subject=g_strdup(inSubject);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardNotificationProperties[PROP_SUBGJECT]);

		/* Emit signal that values at notification has changed but only if
		 * notification was sent.
		 */
		if(priv->wasSent)
		{
			g_signal_emit(self, XfdashboardNotificationSignals[SIGNAL_CHANGED], 0);
		}
	}
}

/**
 * xfdashboard_notification_set_subject_va:
 * @self: A #XfdashboardNotification
 * @inFormat: A standard printf() format string for subject of notification
 * @...: The parameters to insert into the message format string
 *
 * Set the formatted text as specified in @inFormat and its parameters as
 * subject at notification at @self.
 */
void xfdashboard_notification_set_subject_va(XfdashboardNotification *self, const gchar *inFormat, ...)
{
	gchar		*text;
	va_list		args;

	g_return_if_fail(XFDASHBOARD_IS_NOTIFICATION(self));

	/* Build formatted text to set */
	va_start(args, inFormat);
	text=g_strdup_vprintf(inFormat, args);
	va_end(args);

	/* Set formatted text at subject */
	xfdashboard_notification_set_subject(self, text);

	/* Release allocated resources */
	g_free(text);
}

/**
 * xfdashboard_notification_has_message:
 * @self: A #XfdashboardNotification
 *
 * Retrieves whether the message of notification at @self is empty.
 *
 * Returns: %TRUE if message is empty or %FALSE if not
 */
gboolean xfdashboard_notification_has_message(XfdashboardNotification *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_NOTIFICATION(self), TRUE);

	return((self->priv->message && *self->priv->message) ? TRUE : FALSE);
}

/**
 * xfdashboard_notification_get_message:
 * @self: A #XfdashboardNotification
 *
 * Returns the message of notification at @self.
 *
 * Returns: (transfer none): The message of notification
 */
const gchar* xfdashboard_notification_get_message(XfdashboardNotification *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_NOTIFICATION(self), NULL);

	return(self->priv->message);
}

/**
 * xfdashboard_notification_set_message:
 * @self: A #XfdashboardNotification
 * @inMessage: The message
 *
 * Sets the message of notification at @self to @inSubject. The message can be
 * marked up with the Pango text markup language.
 */
void xfdashboard_notification_set_message(XfdashboardNotification *self, const gchar *inMessage)
{
	XfdashboardNotificationPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_NOTIFICATION(self));
	g_return_if_fail(inMessage);

	priv=self->priv;

	/* Set value if changed */
	if(g_strcmp0(priv->message, inMessage)!=0)
	{
		/* Set value */
		if(priv->message) g_free(priv->message);
		priv->message=g_strdup(inMessage);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardNotificationProperties[PROP_MESSAGE]);

		/* Emit signal that values at notification has changed but only if
		 * notification was sent.
		 */
		if(priv->wasSent)
		{
			g_signal_emit(self, XfdashboardNotificationSignals[SIGNAL_CHANGED], 0);
		}
	}
}

/**
 * xfdashboard_notification_set_message_va:
 * @self: A #XfdashboardNotification
 * @inFormat: A standard printf() format string for message of notification
 * @...: The parameters to insert into the message format string
 *
 * Set the formatted text as specified in @inFormat and its parameters as
 * message at notification at @self.
 */
void xfdashboard_notification_set_message_va(XfdashboardNotification *self, const gchar *inFormat, ...)
{
	gchar		*text;
	va_list		args;

	g_return_if_fail(XFDASHBOARD_IS_NOTIFICATION(self));

	/* Build formatted text to set */
	va_start(args, inFormat);
	text=g_strdup_vprintf(inFormat, args);
	va_end(args);

	/* Set formatted text at subject */
	xfdashboard_notification_set_message(self, text);

	/* Release allocated resources */
	g_free(text);
}

/**
 * xfdashboard_notification_has_icon:
 * @self: A #XfdashboardNotification
 *
 * Retrieves whether an icon at notification at @self is set.
 *
 * Returns: %TRUE if an icon is set or %FALSE if not
 */
gboolean xfdashboard_notification_has_icon(XfdashboardNotification *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_NOTIFICATION(self), TRUE);

	return(self->priv->icon ? TRUE : FALSE);
}

/**
 * xfdashboard_notification_get_icon:
 * @self: A #XfdashboardNotification
 *
 * Gets image info for icon used at notification at @self.
 *
 * Returns: The image info of type #XfdashboardImageInfo
 */
XfdashboardImageInfo* xfdashboard_notification_get_icon(XfdashboardNotification *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_NOTIFICATION(self), NULL);

	return(self->priv->icon);
}

/**
 * xfdashboard_notification_set_icon:
 * @self: A #XfdashboardNotification
 * @inImageInfo: A #XfdashboardImageInfo for icon
 *
 * Sets the icon for notification at @self from image info at @inImageInfo.
 *
 * If @inImageInfo is %NULL, the icon will be cleared and no icon should be
 * displayed.
 */
void xfdashboard_notification_set_icon(XfdashboardNotification *self, XfdashboardImageInfo *inImageInfo)
{
	XfdashboardNotificationPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_NOTIFICATION(self));

	priv=self->priv;

	/* Set value if changed */
	if(!xfdashboard_image_info_equal(priv->icon, inImageInfo))
	{
		/* Release old values */
		if(priv->icon)
		{
			xfdashboard_image_info_unref(priv->icon);
			priv->icon=NULL;
		}

		/* Set new value */
		if(inImageInfo)
		{
			priv->icon=xfdashboard_image_info_ref(inImageInfo);
		}

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardNotificationProperties[PROP_ICON]);

		/* Emit signal that values at notification has changed but only if
		 * notification was sent.
		 */
		if(priv->wasSent)
		{
			g_signal_emit(self, XfdashboardNotificationSignals[SIGNAL_CHANGED], 0);
		}
	}
}

/**
 * xfdashboard_notification_get_hints:
 * @self: A #XfdashboardNotification
 *
 * Gets the hints set at notification at @self.
 *
 * Returns: The hints at notification of type #XfdashboardNotificationHints
 */
XfdashboardNotificationHints xfdashboard_notification_get_hints(XfdashboardNotification *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_NOTIFICATION(self), 0);

	return(self->priv->hints);
}

/**
 * xfdashboard_notification_set_hints:
 * @self: A #XfdashboardNotification
 * @inHints: The hints of type #XfdashboardNotificationHints to set
 *
 * Sets the hints for notification at @self to @inHints. Hints specify how the
 * notification should be presented.
 *
 * The hints can only be set before the notification at @self was sent.
 */
void xfdashboard_notification_set_hints(XfdashboardNotification *self, XfdashboardNotificationHints inHints)
{
	XfdashboardNotificationPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_NOTIFICATION(self));

	priv=self->priv;

	/* Value can only changed if notification was not sent */
	if(priv->wasSent)
	{
		g_critical("Cannot change hints for notification with subject '%s' as it was sent already.",
					priv->subject);
		return;
	}

	/* Set value if changed */
	if(priv->hints!=inHints)
	{
		/* Set new value */
		priv->hints=inHints;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardNotificationProperties[PROP_HINTS]);
	}
}

/**
 * xfdashboard_notification_has_actions:
 * @self: A #XfdashboardNotification
 *
 * Retrieves whether any action at notification at @self was added.
 *
 * Returns: %TRUE if any action was added or %FALSE if not
 */
gboolean xfdashboard_notification_has_actions(XfdashboardNotification *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_NOTIFICATION(self), TRUE);

	return((self->priv->actions && g_slist_length(self->priv->actions)>0) ? TRUE : FALSE);
}

/**
 * xfdashboard_notification_get_actions:
 * @self: A #XfdashboardNotification
 *
 * Returns a list of all actions added to the notification at @self in the order
 * as they were added.
 *
 * This list is owned by the notification at @self and should not be modified
 * or freed.
 *
 * Returns: (element-type XfdashboardNotificationAction) (transfer none):
 *   A #GSList with entries of type #XfdashboardNotificationAction
 */
GSList* xfdashboard_notification_get_actions(XfdashboardNotification *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_NOTIFICATION(self), NULL);

	return(self->priv->actions);
}

/**
 * xfdashboard_notification_add_action:
 * @self: A #XfdashboardNotification
 * @inID: The ID of new notification action
 * @inTitle: The titl of new notification action
 * @inIcon: (nullable): The optional icon of new notification action
 *
 * Add a new action with the ID at @inID, the title at @inTitle and optionally
 * an icon at @inIcon to the notification at @self to the end of list of actions.
 *
 * The ID is used when an action signal is emitted to recognized the action to
 * perform and therefore must be a valid signal name. Each action must have a
 * unique ID.
 *
 * The title should be used by actors displaying notifications as name or title
 * for their action actors.
 *
 * The icon is optionally and can be used by actors displaying notifications.
 *
 * Actions can only be added before the notification at @self was sent.
 *
 * Returns: %TRUE if new action could be created and added to notification.
 *   Otherwise %FALSE will be returned.
 */
gboolean xfdashboard_notification_add_action(XfdashboardNotification *self,
												const gchar *inID,
												const gchar *inTitle,
												XfdashboardImageInfo *inIcon)
{
	XfdashboardNotificationPrivate		*priv;
	GSList								*iter;
	XfdashboardNotificationAction		*action;

	g_return_val_if_fail(XFDASHBOARD_IS_NOTIFICATION(self), FALSE);
	g_return_val_if_fail(inID && *inID, FALSE);
	g_return_val_if_fail(inTitle && *inTitle, FALSE);

	priv=self->priv;

	/* Actions can only added if notification was not sent */
	if(priv->wasSent)
	{
		g_critical("Cannot add action '%s' with ID '%s' to notification with subject '%s' as it was sent already.",
					inTitle,
					inID,
					priv->subject);
		return(FALSE);
	}

	/* Check that ID of new action is valid and can be used in signals */
	if(!g_signal_is_valid_name(inID))
	{
		g_critical("Cannot add action '%s' with ID '%s' to notification with subject '%s' as the ID consists of invalid characters.",
					inTitle,
					inID,
					priv->subject);
		return(FALSE);
	}

	/* Iterate through current list of actions and check for duplicate ID or
	 * duplicate title. If a duplicate ID was found, return with FALSE. If a
	 * duplicate title was found, print warning.
	 */
	for(iter=priv->actions; iter; iter=g_slist_next(iter))
	{
		/* Get currently iterated action data */
		action=(XfdashboardNotificationAction*)iter->data;
		if(!action) continue;

		/* Check if currently iterated action has the same ID as to the one to
		 * add and return FALSE if a duplicate was found.
		 */
		if(g_strcmp0(action->id, inID)==0)
		{
			g_critical("Cannot add action '%s' with ID '%s' to notification with subject '%s' as an action with this ID was already added.",
						inTitle,
						inID,
						priv->subject);
			return(FALSE);
		}

		/* Check if currently iterated action has the same title as the one to
		 * add and print just a warning as only the IDs must differ.
		 */
		if(g_strcmp0(action->title, inTitle)==0)
		{
			g_warning("Found duplicate action with title '%s' with IDs '%s' and '%s' were found at notification with subject '%s'.",
						inTitle,
						action->id,
						inID,
						priv->subject);
		}
	}

	/* Build action data and add to list of actions */
	action=g_new0(XfdashboardNotificationAction, 1);
	action->notification=self;
	action->id=g_strdup(inID);
	action->title=g_strdup(inTitle);
	if(inIcon) action->icon=xfdashboard_image_info_ref(inIcon);

	priv->actions=g_slist_append(priv->actions, action);

	/* If we get here, we could add the new action to list of action, so return
	 * TRUE here.
	 */
	return(TRUE);
}

/**
 * xfdashboard_notification_emit_action:
 * @self: A #XfdashboardNotification
 * @inAction: The #XfdashboardNotificationAction
 *
 * Emits the detail signal at the notification at @self to perform the action
 * at @inAction. The signal will be detailed signal with the ID of action in the
 * signal name as well as the ID as parameter.
 *
 * After the detailed signal of the notification was emitted and handled, the
 * notification will be closed.
 *
 * Returns: %TRUE if the signal for the action could be emitted. Otherwise
 *   %FALSE will be returned.
 */
gboolean xfdashboard_notification_emit_action(XfdashboardNotification *self,
												XfdashboardNotificationAction *inAction)
{
	XfdashboardNotificationPrivate		*priv;
	GQuark								detail;

	g_return_val_if_fail(XFDASHBOARD_IS_NOTIFICATION(self), FALSE);
	g_return_val_if_fail(inAction, FALSE);

	priv=self->priv;

	/* Check for valid notification action, i.e. is an action of this
	 * notification.
	 */
	if(!g_slist_find(priv->actions, inAction))
	{
		g_critical("Cannot emit signal for action '%s' with ID '%s' as it is not an action of notification with subject '%s'.",
					inAction->title,
					inAction->id,
					priv->subject);
		return(FALSE);
	}

	/* We can only emit a signal for an action when the notification was sent */
	if(!priv->wasSent)
	{
		g_critical("Cannot emit signal for action '%s' with ID '%s' for notification with subject '%s' as it was not sent.",
					inAction->title,
					inAction->id,
					priv->subject);
		return(FALSE);
	}

	/* Emit signal */
	detail=g_quark_from_string(inAction->id);
	g_signal_emit(self, XfdashboardNotificationSignals[SIGNAL_ACTION], detail, inAction->id);

	/* If we get here, we have emitted the signal, so close notification and
	 * return TRUE here.
	 */
	xfdashboard_notification_close(self);
	return(TRUE);
}


/* IMPLEMENTATION: Public API (XfdashboardNotificationAction) */

/**
 * xfdashboard_notification_action_get_notification:
 * @self: A #XfdashboardNotificationAction
 *
 * Returns the notification the notification action at @self belongs to.
 *
 * Returns: (transfer none): The notification of type #XfdashboardNotification
 */
XfdashboardNotification* xfdashboard_notification_action_get_notification(XfdashboardNotificationAction *self)
{
	g_return_val_if_fail(self, NULL);

	return(self->notification);
}

/**
 * xfdashboard_notification_action_get_id:
 * @self: A #XfdashboardNotificationAction
 *
 * Returns the ID of notification action at @self.
 *
 * Returns: (transfer none): The ID of notification action
 */
const gchar* xfdashboard_notification_action_get_id(XfdashboardNotificationAction *self)
{
	g_return_val_if_fail(self, NULL);

	return(self->id);
}

/**
 * xfdashboard_notification_action_get_title:
 * @self: A #XfdashboardNotificationAction
 *
 * Returns the title of notification action at @self.
 *
 * Returns: (transfer none): The title of notification action
 */
const gchar* xfdashboard_notification_action_get_title(XfdashboardNotificationAction *self)
{
	g_return_val_if_fail(self, NULL);

	return(self->title);
}

/**
 * xfdashboard_notification_action_get_icon:
 * @self: A #XfdashboardNotificationAction
 *
 * Gets image info for icon used at notification action at @self.
 *
 * Returns: The image info of type #XfdashboardImageInfo
 */
XfdashboardImageInfo* xfdashboard_notification_action_get_icon(XfdashboardNotificationAction *self)
{
	g_return_val_if_fail(self, NULL);

	return(self->icon);
}
