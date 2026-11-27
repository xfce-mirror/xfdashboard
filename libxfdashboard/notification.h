/*
 * notification: A informational object for notifications
 *
 * Copyright 2012-2026 Stephan Haller <nomad@froevel.de>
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

#ifndef __LIBXFDASHBOARD_NOTIFICATION__
#define __LIBXFDASHBOARD_NOTIFICATION__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <glib-object.h>

#include <libxfdashboard/image-info.h>

G_BEGIN_DECLS

/* Public definitions */
/**
 * XfdashboardNotificationHints:
 * @XFDASHBOARD_NOTIFICATION_HINT_NO_CLOSE: The default "close" action should not be shown
 * @XFDASHBOARD_NOTIFICATION_HINT_PERSISTENT: The notification should not be closed automatically by a timeout
 *
 * Specifies hints how the notification should be presented.
 */
typedef enum /*< flags,prefix=XFDASHBOARD_NOTIFICATION_HINT >*/
{
	XFDASHBOARD_NOTIFICATION_HINT_NO_CLOSE   = 1 << 0,
	XFDASHBOARD_NOTIFICATION_HINT_PERSISTENT = 1 << 1
} XfdashboardNotificationHints;


/* Object declaration (XfdashboardNotification) */
#define XFDASHBOARD_TYPE_NOTIFICATION				(xfdashboard_notification_get_type())
#define XFDASHBOARD_NOTIFICATION(obj)				(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_NOTIFICATION, XfdashboardNotification))
#define XFDASHBOARD_IS_NOTIFICATION(obj)			(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_NOTIFICATION))
#define XFDASHBOARD_NOTIFICATION_CLASS(klass)		(G_TYPE_CHECK_CLASS_CAST((klass), XFDASHBOARD_TYPE_NOTIFICATION, XfdashboardNotificationClass))
#define XFDASHBOARD_IS_NOTIFICATION_CLASS(klass)	(G_TYPE_CHECK_CLASS_TYPE((klass), XFDASHBOARD_TYPE_NOTIFICATION))
#define XFDASHBOARD_NOTIFICATION_GET_CLASS(obj)		(G_TYPE_INSTANCE_GET_CLASS((obj), XFDASHBOARD_TYPE_NOTIFICATION, XfdashboardNotificationClass))

typedef struct _XfdashboardNotification				XfdashboardNotification;
typedef struct _XfdashboardNotificationClass		XfdashboardNotificationClass;
typedef struct _XfdashboardNotificationPrivate		XfdashboardNotificationPrivate;

/**
 * XfdashboardNotification:
 *
 * The #XfdashboardNotification structure contains only private data and
 * should be accessed using the provided API
 */
struct _XfdashboardNotification
{
	/*< private >*/
	/* Parent instance */
	GObject									parent_instance;

	XfdashboardNotificationPrivate			*priv;
};

/**
 * XfdashboardNotificationClass:
 *
 * The #XfdashboardNotificationClass structure contains only private data
 */
struct _XfdashboardNotificationClass
{
	/*< private >*/
	/* Parent class */
	GObjectClass							parent_class;

	/*< public >*/
	/* Signals */
	void (*changed)(XfdashboardNotification *self);
	void (*close)(XfdashboardNotification *self);
	void (*destroy)(XfdashboardNotification *self);
};


/* Object declaration (XfdashboardNotificationAction) */
typedef struct _XfdashboardNotificationAction		XfdashboardNotificationAction;


/* Public API (XfdashboardNotification) */
GType xfdashboard_notification_get_type(void) G_GNUC_CONST;

XfdashboardNotification* xfdashboard_notification_new(void);

void xfdashboard_notification_send(XfdashboardNotification *self);
void xfdashboard_notification_close(XfdashboardNotification *self);

gboolean xfdashboard_notification_has_subject(XfdashboardNotification *self);
const gchar* xfdashboard_notification_get_subject(XfdashboardNotification *self);
void xfdashboard_notification_set_subject(XfdashboardNotification *self, const gchar *inSubject);
void xfdashboard_notification_set_subject_va(XfdashboardNotification *self, const gchar *inFormat, ...) G_GNUC_PRINTF(2, 3);

gboolean xfdashboard_notification_has_message(XfdashboardNotification *self);
const gchar* xfdashboard_notification_get_message(XfdashboardNotification *self);
void xfdashboard_notification_set_message(XfdashboardNotification *self, const gchar *inMessage);
void xfdashboard_notification_set_message_va(XfdashboardNotification *self, const gchar *inFormat, ...) G_GNUC_PRINTF(2, 3);

gboolean xfdashboard_notification_has_icon(XfdashboardNotification *self);
XfdashboardImageInfo* xfdashboard_notification_get_icon(XfdashboardNotification *self);
void xfdashboard_notification_set_icon(XfdashboardNotification *self, XfdashboardImageInfo *inImageInfo);

XfdashboardNotificationHints xfdashboard_notification_get_hints(XfdashboardNotification *self);
void xfdashboard_notification_set_hints(XfdashboardNotification *self, XfdashboardNotificationHints inHints);

gboolean xfdashboard_notification_has_actions(XfdashboardNotification *self);
GSList* xfdashboard_notification_get_actions(XfdashboardNotification *self);
gboolean xfdashboard_notification_add_action(XfdashboardNotification *self,
												const gchar *inID,
												const gchar *inTitle,
												XfdashboardImageInfo *inIcon);
gboolean xfdashboard_notification_emit_action(XfdashboardNotification *self,
												XfdashboardNotificationAction *inAction);


/* Public API (XfdashboardNotificationAction) */
XfdashboardNotification* xfdashboard_notification_action_get_notification(XfdashboardNotificationAction *self);
const gchar* xfdashboard_notification_action_get_id(XfdashboardNotificationAction *self);
const gchar* xfdashboard_notification_action_get_title(XfdashboardNotificationAction *self);
XfdashboardImageInfo* xfdashboard_notification_action_get_icon(XfdashboardNotificationAction *self);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_NOTIFICATION__ */
