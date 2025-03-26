/*
 * selection-controller: Selection management helper for focusable object
 *                       supporting selections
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

#ifndef __LIBXFDASHBOARD_SELECTION_CONTROLLER__
#define __LIBXFDASHBOARD_SELECTION_CONTROLLER__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <gtk/gtk.h>

#include <libxfdashboard/focusable.h>


G_BEGIN_DECLS

/* Object declaration */
#define XFDASHBOARD_TYPE_SELECTION_CONTROLLER				(xfdashboard_selection_controller_get_type())
#define XFDASHBOARD_SELECTION_CONTROLLER(obj)				(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_SELECTION_CONTROLLER, XfdashboardSelectionController))
#define XFDASHBOARD_IS_SELECTION_CONTROLLER(obj)			(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_SELECTION_CONTROLLER))
#define XFDASHBOARD_SELECTION_CONTROLLER_CLASS(klass)		(G_TYPE_CHECK_CLASS_CAST((klass), XFDASHBOARD_TYPE_SELECTION_CONTROLLER, XfdashboardSelectionControllerClass))
#define XFDASHBOARD_IS_SELECTION_CONTROLLER_CLASS(klass)	(G_TYPE_CHECK_CLASS_TYPE((klass), XFDASHBOARD_TYPE_SELECTION_CONTROLLER))
#define XFDASHBOARD_SELECTION_CONTROLLER_GET_CLASS(obj)		(G_TYPE_INSTANCE_GET_CLASS((obj), XFDASHBOARD_TYPE_SELECTION_CONTROLLER, XfdashboardSelectionControllerClass))

typedef struct _XfdashboardSelectionController				XfdashboardSelectionController;
typedef struct _XfdashboardSelectionControllerClass			XfdashboardSelectionControllerClass;
typedef struct _XfdashboardSelectionControllerPrivate		XfdashboardSelectionControllerPrivate;

/**
 * XfdashboardSelectionController:
 *
 * The #XfdashboardSelectionController structure contains only private data and
 * should be accessed using the provided API
 */
struct _XfdashboardSelectionController
{
	/*< private >*/
	/* Parent instance */
	GObject							parent_instance;

	/* Private structure */
	XfdashboardSelectionControllerPrivate	*priv;
};

/**
 * XfdashboardSelectionControllerClass:
 * @selection_lost: Class handler for the #XfdashboardSelectionControllerClass::selection-lost signal
 *
 * The #XfdashboardSelectionControllerClass structure contains only private data
 */
struct _XfdashboardSelectionControllerClass
{
	/*< private >*/
	/* Parent class */
	GObjectClass					parent_class;

	/*< public >*/
	/* Virtual functions */
	void (*selection_lost)(XfdashboardSelectionController *self, GtkWidget *inOldSelection);
};


/* Public API */
GType xfdashboard_selection_controller_get_type(void) G_GNUC_CONST;

XfdashboardSelectionController* xfdashboard_selection_controller_new(XfdashboardFocusable *inController);

XfdashboardFocusable* xfdashboard_selection_controller_get_controller(XfdashboardSelectionController *self);

GtkWidget* xfdashboard_selection_controller_get_selection(XfdashboardSelectionController *self);
void xfdashboard_selection_controller_set_selection(XfdashboardSelectionController *self, GtkWidget *inSelection);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_SELECTION_CONTROLLER__ */
