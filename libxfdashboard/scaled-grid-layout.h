/*
 * scaled-grid-layout: Layouts children in a dynamic table grid (rows and
 *                     columns are inserted and deleted automatically depending
 *                     on the number of child widgets) and scaled to fit the
 *                     allocation of the widget holding all children.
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

#ifndef __LIBXFDASHBOARD_SCALED_GRID_LAYOUT__
#define __LIBXFDASHBOARD_SCALED_GRID_LAYOUT__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <libxfdashboard/layout-manager.h>

G_BEGIN_DECLS

/* Object declaration */
#define XFDASHBOARD_TYPE_SCALED_GRID_LAYOUT				(xfdashboard_scaled_grid_layout_get_type())
#define XFDASHBOARD_SCALED_GRID_LAYOUT(obj)				(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_SCALED_GRID_LAYOUT, XfdashboardScaledGridLayout))
#define XFDASHBOARD_IS_SCALED_GRID_LAYOUT(obj)			(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_SCALED_GRID_LAYOUT))
#define XFDASHBOARD_SCALED_GRID_LAYOUT_CLASS(klass)		(G_TYPE_CHECK_CLASS_CAST((klass), XFDASHBOARD_TYPE_SCALED_GRID_LAYOUT, XfdashboardScaledGridLayoutClass))
#define XFDASHBOARD_IS_SCALED_GRID_LAYOUT_CLASS(klass)	(G_TYPE_CHECK_CLASS_TYPE((klass), XFDASHBOARD_TYPE_SCALED_GRID_LAYOUT))
#define XFDASHBOARD_SCALED_GRID_LAYOUT_GET_CLASS(obj)	(G_TYPE_INSTANCE_GET_CLASS((obj), XFDASHBOARD_TYPE_SCALED_GRID_LAYOUT, XfdashboardScaledGridLayoutClass))

typedef struct _XfdashboardScaledGridLayout				XfdashboardScaledGridLayout;
typedef struct _XfdashboardScaledGridLayoutClass		XfdashboardScaledGridLayoutClass;
typedef struct _XfdashboardScaledGridLayoutPrivate		XfdashboardScaledGridLayoutPrivate;

/**
 * XfdashboardScaledGridLayout:
 *
 * The #XfdashboardScaledGridLayout structure contains only private data and
 * should be accessed using the provided API
 */
struct _XfdashboardScaledGridLayout
{
	/*< private >*/
	/* Parent instance */
	XfdashboardLayoutManager			parent_instance;

	/* Private structure */
	XfdashboardScaledGridLayoutPrivate	*priv;
};

/**
 * XfdashboardScaledGridLayoutClass:
 *
 * The #XfdashboardScaledGridLayoutClass structure contains only private data
 */
struct _XfdashboardScaledGridLayoutClass
{
	/*< private >*/
	/* Parent class */
	XfdashboardLayoutManagerClass		parent_class;
};


/* Public API */
GType xfdashboard_scaled_grid_layout_get_type(void) G_GNUC_CONST;

XfdashboardLayoutManager* xfdashboard_scaled_grid_layout_new(void);

gint xfdashboard_scaled_grid_layout_get_number_children(XfdashboardScaledGridLayout *self);
gint xfdashboard_scaled_grid_layout_get_rows(XfdashboardScaledGridLayout *self);
gint xfdashboard_scaled_grid_layout_get_columns(XfdashboardScaledGridLayout *self);

gboolean xfdashboard_scaled_grid_layout_get_relative_scale(XfdashboardScaledGridLayout *self);
void xfdashboard_scaled_grid_layout_set_relative_scale(XfdashboardScaledGridLayout *self, gboolean inScaling);

gboolean xfdashboard_scaled_grid_layout_get_allow_upscaling(XfdashboardScaledGridLayout *self);
void xfdashboard_scaled_grid_layout_set_allow_upscaling(XfdashboardScaledGridLayout *self, gboolean inAlloWUpscaling);

void xfdashboard_scaled_grid_layout_set_spacing(XfdashboardScaledGridLayout *self, gint inSpacing);

gint xfdashboard_scaled_grid_layout_get_row_spacing(XfdashboardScaledGridLayout *self);
void xfdashboard_scaled_grid_layout_set_row_spacing(XfdashboardScaledGridLayout *self, gint inSpacing);

gint xfdashboard_scaled_grid_layout_get_column_spacing(XfdashboardScaledGridLayout *self);
void xfdashboard_scaled_grid_layout_set_column_spacing(XfdashboardScaledGridLayout *self, gint inSpacing);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_SCALED_GRID_LAYOUT__ */
