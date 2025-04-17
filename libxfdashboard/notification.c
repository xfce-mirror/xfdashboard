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
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/notification.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/core.h>
#include <libxfdashboard/marshal.h>
#include <libxfdashboard/debug.h>


/* Define this class in GObject system */
struct _XfdashboardNotificationPrivate
{
	/* Properties related */
	gchar							*subject;
	gchar							*message;
	XfdashboardImageInfo			*icon;

	/* Instance related */
	gboolean						wasSent;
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

	PROP_LAST
};

static GParamSpec* XfdashboardNotificationProperties[PROP_LAST]={ 0, };

/* Signals */
enum
{
	SIGNAL_CHANGED,
	SIGNAL_CLOSE,
	SIGNAL_DESTROY,

	SIGNAL_LAST
};

static guint XfdashboardNotificationSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: GObject */

/* Dispose this object */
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
	priv->wasSent=FALSE;
}


/* IMPLEMENTATION: Public API */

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
		g_warning("The notification with subject '%s' was sent already.",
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
