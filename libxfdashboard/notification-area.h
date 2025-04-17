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

#ifndef __LIBXFDASHBOARD_NOTIFICATION_AREA__
#define __LIBXFDASHBOARD_NOTIFICATION_AREA__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <libxfdashboard/actor.h>

G_BEGIN_DECLS

/* Object declaration */
#define XFDASHBOARD_TYPE_NOTIFICATION_AREA					(xfdashboard_notification_area_get_type())
#define XFDASHBOARD_NOTIFICATION_AREA(obj)					(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_NOTIFICATION_AREA, XfdashboardNotificationArea))
#define XFDASHBOARD_IS_NOTIFICATION_AREA(obj)				(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_NOTIFICATION_AREA))
#define XFDASHBOARD_NOTIFICATION_AREA_CLASS(klass)			(G_TYPE_CHECK_CLASS_CAST((klass), XFDASHBOARD_TYPE_NOTIFICATION_AREA, XfdashboardNotificationAreaClass))
#define XFDASHBOARD_IS_NOTIFICATION_AREA_CLASS(klass)		(G_TYPE_CHECK_CLASS_TYPE((klass), XFDASHBOARD_TYPE_NOTIFICATION_AREA))
#define XFDASHBOARD_NOTIFICATION_AREA_GET_CLASS(obj)		(G_TYPE_INSTANCE_GET_CLASS((obj), XFDASHBOARD_TYPE_NOTIFICATION_AREA, XfdashboardNotificationAreaClass))

typedef struct _XfdashboardNotificationArea					XfdashboardNotificationArea;
typedef struct _XfdashboardNotificationAreaClass			XfdashboardNotificationAreaClass;
typedef struct _XfdashboardNotificationAreaPrivate			XfdashboardNotificationAreaPrivate;

/**
 * XfdashboardNotificationArea:
 *
 * The #XfdashboardNotificationArea structure contains only private data and
 * should be accessed using the provided API
 */
struct _XfdashboardNotificationArea
{
	/*< private >*/
	/* Parent instance */
	XfdashboardActor					parent_instance;

	/* Private structure */
	XfdashboardNotificationAreaPrivate	*priv;
};

/**
 * XfdashboardNotificationAreaClass:
 * @clicked: Class handler for the #XfdashboardNotificationAreaClass::clicked signal
 *
 * The #XfdashboardNotificationAreaClass structure contains only private data
 */
struct _XfdashboardNotificationAreaClass
{
	/*< private >*/
	/* Parent class */
	XfdashboardActorClass				parent_class;
};

/* Public API */
GType xfdashboard_notification_area_get_type(void) G_GNUC_CONST;

GtkWidget* xfdashboard_notification_area_new(void);

gint xfdashboard_notification_area_get_spacing(XfdashboardNotificationArea *self);
void xfdashboard_notification_area_set_spacing(XfdashboardNotificationArea *self, const gint inSpacing);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_NOTIFICATION_AREA__ */
