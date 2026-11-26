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

#ifndef __LIBXFDASHBOARD_NOTIFICATION_MANAGER__
#define __LIBXFDASHBOARD_NOTIFICATION_MANAGER__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <glib-object.h>

#include <libxfdashboard/notification.h>

G_BEGIN_DECLS

/* Object declaration */
#define XFDASHBOARD_TYPE_NOTIFICATION_MANAGER				(xfdashboard_notification_manager_get_type())
#define XFDASHBOARD_NOTIFICATION_MANAGER(obj)				(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_NOTIFICATION_MANAGER, XfdashboardNotificationManager))
#define XFDASHBOARD_IS_NOTIFICATION_MANAGER(obj)			(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_NOTIFICATION_MANAGER))
#define XFDASHBOARD_NOTIFICATION_MANAGER_CLASS(klass)		(G_TYPE_CHECK_CLASS_CAST((klass), XFDASHBOARD_TYPE_NOTIFICATION_MANAGER, XfdashboardNotificationManagerClass))
#define XFDASHBOARD_IS_NOTIFICATION_MANAGER_CLASS(klass)	(G_TYPE_CHECK_CLASS_TYPE((klass), XFDASHBOARD_TYPE_NOTIFICATION_MANAGER))
#define XFDASHBOARD_NOTIFICATION_MANAGER_GET_CLASS(obj)		(G_TYPE_INSTANCE_GET_CLASS((obj), XFDASHBOARD_TYPE_NOTIFICATION_MANAGER, XfdashboardNotificationManagerClass))

typedef struct _XfdashboardNotificationManager				XfdashboardNotificationManager;
typedef struct _XfdashboardNotificationManagerClass			XfdashboardNotificationManagerClass;

/**
 * XfdashboardNotificationManager:
 *
 * The #XfdashboardNotificationManager structure contains only private data and
 * should be accessed using the provided API
 */
struct _XfdashboardNotificationManager
{
	/*< private >*/
	/* Parent instance */
	GObject									parent_instance;
};

/**
 * XfdashboardNotificationManagerClass:
 *
 * The #XfdashboardNotificationManagerClass structure contains only private data
 */
struct _XfdashboardNotificationManagerClass
{
	/*< private >*/
	/* Parent class */
	GObjectClass							parent_class;

	/*< public >*/
	/* Signals */
	void (*send)(XfdashboardNotificationManager *self, XfdashboardNotification *inNotification);
};


/* Public API */
GType xfdashboard_notification_manager_get_type(void) G_GNUC_CONST;

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_NOTIFICATION_MANAGER__ */
