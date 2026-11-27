/*
 * layout-manager: Base class for layout manager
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

#ifndef __LIBXFDASHBOARD_LAYOUT_MANAGER__
#define __LIBXFDASHBOARD_LAYOUT_MANAGER__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <gtk/gtk.h>

G_BEGIN_DECLS

/* Object declaration */
#define XFDASHBOARD_TYPE_LAYOUT_MANAGER					(xfdashboard_layout_manager_get_type())
#define XFDASHBOARD_LAYOUT_MANAGER(obj)					(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_LAYOUT_MANAGER, XfdashboardLayoutManager))
#define XFDASHBOARD_IS_LAYOUT_MANAGER(obj)				(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_LAYOUT_MANAGER))
#define XFDASHBOARD_LAYOUT_MANAGER_CLASS(klass)			(G_TYPE_CHECK_CLASS_CAST((klass), XFDASHBOARD_TYPE_LAYOUT_MANAGER, XfdashboardLayoutManagerClass))
#define XFDASHBOARD_IS_LAYOUT_MANAGER_CLASS(klass)		(G_TYPE_CHECK_CLASS_TYPE((klass), XFDASHBOARD_TYPE_LAYOUT_MANAGER))
#define XFDASHBOARD_LAYOUT_MANAGER_GET_CLASS(obj)		(G_TYPE_INSTANCE_GET_CLASS((obj), XFDASHBOARD_TYPE_LAYOUT_MANAGER, XfdashboardLayoutManagerClass))

typedef struct _XfdashboardLayoutManager				XfdashboardLayoutManager;
typedef struct _XfdashboardLayoutManagerClass			XfdashboardLayoutManagerClass;
typedef struct _XfdashboardLayoutManagerPrivate			XfdashboardLayoutManagerPrivate;

/**
 * XfdashboardLayoutManager:
 *
 * The #XfdashboardLayoutManager structure contains only private data and
 * should be accessed using the provided API
 */
struct _XfdashboardLayoutManager
{
	/*< private >*/
	/* Parent instance */
	GInitiallyUnowned					parent_instance;

	/* Private structure */
	XfdashboardLayoutManagerPrivate		*priv;
};

/**
 * XfdashboardLayoutManagerClass:
 * @get_preferred_width: virtual function; override to provide a preferred
 *   width for the layout manager
 * @get_preferred_height: virtual function; override to provide a preferred
 *   height for the layout manager
 * @allocate: virtual function; override to allocate the children of the
 *   layout manager
 * @set_widget: virtual function; override to set a back pointer on the
 *   #GtkWidget using the layout manager. The implementation should not take
 *   a reference on the widget, but it should just take a weak reference,
 *   to avoid potential leaks due to reference cycles
 * @layout_changed: class handler for #XfdashboardLayoutManager::layout-changed
 *   signal
 *
 * The #XfdashboardCoreClass structure contains only private data
 */
struct _XfdashboardLayoutManagerClass
{
	/*< private >*/
	/* Parent interface */
	GInitiallyUnownedClass				parent_interface;

	/*< public >*/
	/* Virtual functions */
	void (*get_preferred_width)(XfdashboardLayoutManager *self,
								GtkWidget *inWidget,
								gint inForHeight,
								gint *outMinimumWidth,
								gint *outNaturalWidth);
	void (*get_preferred_height)(XfdashboardLayoutManager *self,
									GtkWidget *inWidget,
									gint inForWidth,
									gint *outMinimumHeight,
									gint *outNaturalHeight);
	void (*allocate)(XfdashboardLayoutManager *self,
						GtkWidget *inWidget,
						const GtkAllocation *inAllocation,
						gint inBaseline);

	void (*set_widget)(XfdashboardLayoutManager *self,
							GtkWidget *inWidget);

	/* Signals */
	void (*layout_changed)(XfdashboardLayoutManager *self);
};

/* Public API */
GType xfdashboard_layout_manager_get_type(void) G_GNUC_CONST;

void xfdashboard_layout_manager_set_widget(XfdashboardLayoutManager *self,
											GtkWidget *inWidget);

void xfdashboard_layout_manager_layout_changed(XfdashboardLayoutManager *self);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_LAYOUT_MANAGER__ */
