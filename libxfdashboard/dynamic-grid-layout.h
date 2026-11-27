/*
 * dynamic-grid-layout: Layouts children in a dynamic table grid, i.e. rows and
 *                      columns are inserted and deleted automatically depending
 *                      on the number of children.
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

#ifndef __LIBXFDASHBOARD_DYNAMIC_GRID_LAYOUT__
#define __LIBXFDASHBOARD_DYNAMIC_GRID_LAYOUT__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <libxfdashboard/layout-manager.h>

G_BEGIN_DECLS

/* Object declaration */
#define XFDASHBOARD_TYPE_DYNAMIC_GRID_LAYOUT				(xfdashboard_dynamic_grid_layout_get_type())
#define XFDASHBOARD_DYNAMIC_GRID_LAYOUT(obj)				(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_DYNAMIC_GRID_LAYOUT, XfdashboardDynamicGridLayout))
#define XFDASHBOARD_IS_DYNAMIC_GRID_LAYOUT(obj)				(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_DYNAMIC_GRID_LAYOUT))
#define XFDASHBOARD_DYNAMIC_GRID_LAYOUT_CLASS(klass)		(G_TYPE_CHECK_CLASS_CAST((klass), XFDASHBOARD_TYPE_DYNAMIC_GRID_LAYOUT, XfdashboardDynamicGridLayoutClass))
#define XFDASHBOARD_IS_DYNAMIC_GRID_LAYOUT_CLASS(klass)		(G_TYPE_CHECK_CLASS_TYPE((klass), XFDASHBOARD_TYPE_DYNAMIC_GRID_LAYOUT))
#define XFDASHBOARD_DYNAMIC_GRID_LAYOUT_GET_CLASS(obj)		(G_TYPE_INSTANCE_GET_CLASS((obj), XFDASHBOARD_TYPE_DYNAMIC_GRID_LAYOUT, XfdashboardDynamicGridLayoutClass))

typedef struct _XfdashboardDynamicGridLayout				XfdashboardDynamicGridLayout;
typedef struct _XfdashboardDynamicGridLayoutPrivate			XfdashboardDynamicGridLayoutPrivate;
typedef struct _XfdashboardDynamicGridLayoutClass			XfdashboardDynamicGridLayoutClass;

struct _XfdashboardDynamicGridLayout
{
	/*< private >*/
	/* Parent instance */
	XfdashboardLayoutManager				parent_instance;

	/* Private structure */
	XfdashboardDynamicGridLayoutPrivate		*priv;
};

struct _XfdashboardDynamicGridLayoutClass
{
	/*< private >*/
	/* Parent class */
	XfdashboardLayoutManagerClass			parent_class;
};

/* Public API */
GType xfdashboard_dynamic_grid_layout_get_type(void) G_GNUC_CONST;

XfdashboardLayoutManager* xfdashboard_dynamic_grid_layout_new(void);

gint xfdashboard_dynamic_grid_layout_get_number_children(XfdashboardDynamicGridLayout *self);
gint xfdashboard_dynamic_grid_layout_get_rows(XfdashboardDynamicGridLayout *self);
gint xfdashboard_dynamic_grid_layout_get_columns(XfdashboardDynamicGridLayout *self);

void xfdashboard_dynamic_grid_layout_set_spacing(XfdashboardDynamicGridLayout *self, gint inSpacing);

gint xfdashboard_dynamic_grid_layout_get_row_spacing(XfdashboardDynamicGridLayout *self);
void xfdashboard_dynamic_grid_layout_set_row_spacing(XfdashboardDynamicGridLayout *self, gint inSpacing);

gint xfdashboard_dynamic_grid_layout_get_column_spacing(XfdashboardDynamicGridLayout *self);
void xfdashboard_dynamic_grid_layout_set_column_spacing(XfdashboardDynamicGridLayout *self, gint inSpacing);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_DYNAMIC_GRID_LAYOUT__ */
