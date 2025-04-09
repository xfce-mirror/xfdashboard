/*
 * notification-manager: Single-instance notification proxy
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

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/notification-manager.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/marshal.h>
#include <libxfdashboard/notification.h>
#include <libxfdashboard/debug.h>


/* Define this class in GObject system */

G_DEFINE_TYPE(XfdashboardNotificationManager,
				xfdashboard_notification_manager,
				G_TYPE_OBJECT)

/* Signals */
enum
{
	ACTION_SEND,

	SIGNAL_LAST
};

static guint XfdashboardNotificationManagerSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Default signal handler for notifications using this manager as proxy for
 * their creation signal.
 */
static void _xfdashboard_notification_manager_send(XfdashboardNotificationManager *self,
													XfdashboardNotification *inNotification)
{
	XfdashboardImageInfo		*imageInfo;
	gchar						*iconRepr;

	g_return_if_fail(XFDASHBOARD_IS_NOTIFICATION_MANAGER(self));
	g_return_if_fail(XFDASHBOARD_IS_NOTIFICATION(inNotification));

	iconRepr=NULL;

	/* For debugging purposes a message is printed which notification requests
	 * to be shown.
	 */
	imageInfo=xfdashboard_notification_get_icon(inNotification);
	if(imageInfo) iconRepr=xfdashboard_image_info_to_string(imageInfo);
	g_message("Send notification -> subject='%s', message='%s', icon='%s'",
				xfdashboard_notification_get_subject(inNotification),
				xfdashboard_notification_get_message(inNotification),
				iconRepr);
	if(iconRepr) g_free(iconRepr);
}


/* IMPLEMENTATION: GObject */

/* Class initialization
 * Override functions in parent classes and define properties
 * and signals
 */
static void xfdashboard_notification_manager_class_init(XfdashboardNotificationManagerClass *klass)
{
	/* Override functions */
	klass->send=_xfdashboard_notification_manager_send;

	/* Define action */
	/**
	 * XfdashboardNotificationManager::send:
	 * @self: The notification manager proxying this signal
	 * @inNotification: The source notification sending this signal
	 *
	 * This signal is emitted by the notification manager at @self as proxy for
	 * the source notification at @inNofification when it asks to be shown.
	 */
	XfdashboardNotificationManagerSignals[ACTION_SEND]=
		g_signal_new("send",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_FIRST | G_SIGNAL_ACTION,
						G_STRUCT_OFFSET(XfdashboardNotificationManagerClass, send),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__OBJECT,
						G_TYPE_NONE,
						1,
						XFDASHBOARD_TYPE_NOTIFICATION);

}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_notification_manager_init(XfdashboardNotificationManager *self)
{
}


/* IMPLEMENTATION: Public API */
