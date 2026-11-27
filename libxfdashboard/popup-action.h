/*
 * popup-action: An action handling a single right button click and a long touch
 *               press to provide a pop-up menu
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

#ifndef __LIBXFDASHBOARD_POPUP_ACTION__
#define __LIBXFDASHBOARD_POPUP_ACTION__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <libxfdashboard/action.h>
#include <libxfdashboard/popup-menu.h>

#include <gtk/gtk.h>

G_BEGIN_DECLS

/* Object declaration */
#define XFDASHBOARD_TYPE_POPUP_ACTION				(xfdashboard_popup_action_get_type())
#define XFDASHBOARD_POPUP_ACTION(obj)				(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_POPUP_ACTION, XfdashboardPopupAction))
#define XFDASHBOARD_IS_POPUP_ACTION(obj)			(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_POPUP_ACTION))
#define XFDASHBOARD_POPUP_ACTION_CLASS(klass)		(G_TYPE_CHECK_CLASS_CAST((klass), XFDASHBOARD_TYPE_POPUP_ACTION, XfdashboardPopupActionClass))
#define XFDASHBOARD_IS_POPUP_ACTION_CLASS(klass)	(G_TYPE_CHECK_CLASS_TYPE((klass), XFDASHBOARD_TYPE_POPUP_ACTION))
#define XFDASHBOARD_POPUP_ACTION_GET_CLASS(obj)		(G_TYPE_INSTANCE_GET_CLASS((obj), XFDASHBOARD_TYPE_POPUP_ACTION, XfdashboardPopupActionClass))

typedef struct _XfdashboardPopupAction				XfdashboardPopupAction;
typedef struct _XfdashboardPopupActionClass			XfdashboardPopupActionClass;
typedef struct _XfdashboardPopupActionPrivate		XfdashboardPopupActionPrivate;

/**
 * XfdashboardPopupAction:
 *
 * The #XfdashboardPopupAction structure contains only private data and
 * should be accessed using the provided API
 */
struct _XfdashboardPopupAction
{
	/*< private >*/
	/* Parent instance */
	XfdashboardAction				parent_instance;

	/* Private structure */
	XfdashboardPopupActionPrivate	*priv;
};

/**
 * XfdashboardPopupActionClass:
 * @clicked: Class handler for the #XfdashboardPopupActionClass::clicked signal
 * @final_clicked: Class handler for the #XfdashboardPopupActionClass::final-clicked signal
 *
 * The #XfdashboardQuicklaunchClass structure contains only private data
 */
struct _XfdashboardPopupActionClass
{
	/*< private >*/
	/* Parent class */
	XfdashboardActionClass			parent_class;

	/*< public >*/
	/* Signals */
	gboolean (*popup)(XfdashboardPopupAction *self, XfdashboardPopupMenu *inMenu);
};

/* Public API */
GType xfdashboard_popup_action_get_type(void) G_GNUC_CONST;

XfdashboardAction* xfdashboard_popup_action_new(void);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_POPUP_ACTION__ */
