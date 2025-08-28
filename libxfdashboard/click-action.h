/*
 * click-action: An action handling single and multiple button presses
 *               as well as touchpad presses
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

#ifndef __LIBXFDASHBOARD_CLICK_ACTION__
#define __LIBXFDASHBOARD_CLICK_ACTION__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <libxfdashboard/action.h>

#include <gtk/gtk.h>

G_BEGIN_DECLS

/* Object declaration */
#define XFDASHBOARD_TYPE_CLICK_ACTION				(xfdashboard_click_action_get_type())
#define XFDASHBOARD_CLICK_ACTION(obj)				(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_CLICK_ACTION, XfdashboardClickAction))
#define XFDASHBOARD_IS_CLICK_ACTION(obj)			(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_CLICK_ACTION))
#define XFDASHBOARD_CLICK_ACTION_CLASS(klass)		(G_TYPE_CHECK_CLASS_CAST((klass), XFDASHBOARD_TYPE_CLICK_ACTION, XfdashboardClickActionClass))
#define XFDASHBOARD_IS_CLICK_ACTION_CLASS(klass)	(G_TYPE_CHECK_CLASS_TYPE((klass), XFDASHBOARD_TYPE_CLICK_ACTION))
#define XFDASHBOARD_CLICK_ACTION_GET_CLASS(obj)		(G_TYPE_INSTANCE_GET_CLASS((obj), XFDASHBOARD_TYPE_CLICK_ACTION, XfdashboardClickActionClass))

typedef struct _XfdashboardClickAction				XfdashboardClickAction;
typedef struct _XfdashboardClickActionClass			XfdashboardClickActionClass;
typedef struct _XfdashboardClickActionPrivate		XfdashboardClickActionPrivate;

/**
 * XfdashboardClickAction:
 *
 * The #XfdashboardClickAction structure contains only private data and
 * should be accessed using the provided API
 */
struct _XfdashboardClickAction
{
	/*< private >*/
	/* Parent instance */
	XfdashboardAction				parent_instance;

	/* Private structure */
	XfdashboardClickActionPrivate	*priv;
};

/**
 * XfdashboardClickActionClass:
 * @clicked: Class handler for the #XfdashboardClickActionClass::clicked signal
 * @final_clicked: Class handler for the #XfdashboardClickActionClass::final-clicked signal
 *
 * The #XfdashboardQuicklaunchClass structure contains only private data
 */
struct _XfdashboardClickActionClass
{
	/*< private >*/
	/* Parent class */
	XfdashboardActionClass			parent_class;

	/*< public >*/
	/* Signals */
	void (*clicked)(XfdashboardClickAction *self);
	void (*final_clicked)(XfdashboardClickAction *self);
};

/* Public API */
GType xfdashboard_click_action_get_type(void) G_GNUC_CONST;

XfdashboardAction* xfdashboard_click_action_new(void);
XfdashboardAction* xfdashboard_click_action_new_for_button(guint inButton);

guint xfdashboard_click_action_get_limit_button(XfdashboardClickAction *self);

guint xfdashboard_click_action_get_button(XfdashboardClickAction *self);
guint xfdashboard_click_action_get_press_count(XfdashboardClickAction *self);
void xfdashboard_click_action_get_coords(XfdashboardClickAction *self, gint *outX, gint *outY);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_CLICK_ACTION__ */
