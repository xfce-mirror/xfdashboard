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

#ifndef __LIBXFDASHBOARD_ACTION__
#define __LIBXFDASHBOARD_ACTION__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <gtk/gtk.h>

G_BEGIN_DECLS

/* Object declaration */
#define XFDASHBOARD_TYPE_ACTION					(xfdashboard_action_get_type())
#define XFDASHBOARD_ACTION(obj)					(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_ACTION, XfdashboardAction))
#define XFDASHBOARD_IS_ACTION(obj)				(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_ACTION))
#define XFDASHBOARD_ACTION_CLASS(klass)			(G_TYPE_CHECK_CLASS_CAST((klass), XFDASHBOARD_TYPE_ACTION, XfdashboardActionClass))
#define XFDASHBOARD_IS_ACTION_CLASS(klass)		(G_TYPE_CHECK_CLASS_TYPE((klass), XFDASHBOARD_TYPE_ACTION))
#define XFDASHBOARD_ACTION_GET_CLASS(obj)		(G_TYPE_INSTANCE_GET_CLASS((obj), XFDASHBOARD_TYPE_ACTION, XfdashboardActionClass))

typedef struct _XfdashboardAction				XfdashboardAction;
typedef struct _XfdashboardActionClass			XfdashboardActionClass;
typedef struct _XfdashboardActionPrivate		XfdashboardActionPrivate;

/**
 * XfdashboardAction:
 *
 * The #XfdashboardAction structure contains only private data and
 * should be accessed using the provided API
 */
struct _XfdashboardAction
{
	/*< private >*/
	/* Parent instance */
	GInitiallyUnowned				parent_instance;

	/* Private structure */
	XfdashboardActionPrivate		*priv;
};

/**
 * XfdashboardActionClass:
 * @set_widget: virtual function; invoked when attaching and detaching a
 *   #XfdashboardAction instance to a #GtkWidget
 * @attached: Class handler for the #XfdashboardAction::attached signal
 * @detached: Class handler for the #XfdashboardAction::detached signal
 *
 * The #XfdashboardActionClass structure contains only private data
 */
struct _XfdashboardActionClass
{
	/*< private >*/
	/* Parent class */
	GInitiallyUnownedClass			parent_class;

	/*< public >*/
	/* Virtual functions */
	void (*attached)(XfdashboardAction *self);
	void (*detached)(XfdashboardAction *self);

	void (*enable)(XfdashboardAction *self);
	void (*disable)(XfdashboardAction *self);

	/**
	 * XfdashboardActionClass::set_widget:
	 * @self: a #XfdashboardAction
	 * @inWidget: (nullable): The widget attached to @self, or %NULL when
	 *  detached.
	 *
	 * Virtual function, called by #XfdashboardActor when @self is attached or
	 * detached from a #GtkWidget.
	 *
	 * Action implementations should not implement this virtual function but
	 * implement a default signal handler for ::attached and ::detached signals.
	 */
	void (*set_widget)(XfdashboardAction *self, GtkWidget *inWidget);
};

/* Public API */
GType xfdashboard_action_get_type(void) G_GNUC_CONST;

GtkWidget* xfdashboard_action_get_widget(XfdashboardAction *self);

gboolean xfdashboard_action_get_enabled(XfdashboardAction *self);
void xfdashboard_action_set_enabled(XfdashboardAction *self, gboolean inEnabled);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_ACTION__ */
