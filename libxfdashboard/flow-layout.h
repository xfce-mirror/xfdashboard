/*
 * flow-layout: A reflowing layout manager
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

#ifndef __LIBXFDASHBOARD_FLOW_LAYOUT__
#define __LIBXFDASHBOARD_FLOW_LAYOUT__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <libxfdashboard/layout-manager.h>


G_BEGIN_DECLS

/* Object declaration */
#define XFDASHBOARD_TYPE_FLOW_LAYOUT				(xfdashboard_flow_layout_get_type())
#define XFDASHBOARD_FLOW_LAYOUT(obj)				(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_FLOW_LAYOUT, XfdashboardFlowLayout))
#define XFDASHBOARD_IS_FLOW_LAYOUT(obj)				(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_FLOW_LAYOUT))
#define XFDASHBOARD_FLOW_LAYOUT_CLASS(klass)		(G_TYPE_CHECK_CLASS_CAST((klass), XFDASHBOARD_TYPE_FLOW_LAYOUT, XfdashboardFlowLayoutClass))
#define XFDASHBOARD_IS_FLOW_LAYOUT_CLASS(klass)		(G_TYPE_CHECK_CLASS_TYPE((klass), XFDASHBOARD_TYPE_FLOW_LAYOUT))
#define XFDASHBOARD_FLOW_LAYOUT_GET_CLASS(obj)		(G_TYPE_INSTANCE_GET_CLASS((obj), XFDASHBOARD_TYPE_FLOW_LAYOUT, XfdashboardFlowLayoutClass))

typedef struct _XfdashboardFlowLayout				XfdashboardFlowLayout;
typedef struct _XfdashboardFlowLayoutClass			XfdashboardFlowLayoutClass;
typedef struct _XfdashboardFlowLayoutPrivate		XfdashboardFlowLayoutPrivate;

/**
 * XfdashboardFlowLayout:
 *
 * The #XfdashboardFlowLayout structure contains only private data and
 * should be accessed using the provided API
 */
struct _XfdashboardFlowLayout
{
	/*< private >*/
	/* Parent instance */
	XfdashboardLayoutManager			parent_instance;

	/* Private structure */
	XfdashboardFlowLayoutPrivate		*priv;
};

/**
 * XfdashboardFlowLayoutClass:
 *
 * The #XfdashboardFlowLayoutClass structure contains only private data
 */
struct _XfdashboardFlowLayoutClass
{
	/*< private >*/
	/* Parent class */
	XfdashboardLayoutManagerClass		parent_class;
};


/* Public API */
GType xfdashboard_flow_layout_get_type(void) G_GNUC_CONST;

XfdashboardLayoutManager* xfdashboard_flow_layout_new(void);

GtkOrientation xfdashboard_flow_layout_get_orientation(XfdashboardFlowLayout *self);
void xfdashboard_flow_layout_set_orientation(XfdashboardFlowLayout *self, GtkOrientation inOrientation);

gboolean xfdashboard_flow_layout_get_homogeneous(XfdashboardFlowLayout *self);
void xfdashboard_flow_layout_set_homogeneous(XfdashboardFlowLayout *self, gboolean inHomogeneous);

gint xfdashboard_flow_layout_get_row_spacing(XfdashboardFlowLayout *self);
void xfdashboard_flow_layout_set_row_spacing(XfdashboardFlowLayout *self, gint inSpacing);

gint xfdashboard_flow_layout_get_column_spacing(XfdashboardFlowLayout *self);
void xfdashboard_flow_layout_set_column_spacing(XfdashboardFlowLayout *self, gint inSpacing);

void xfdashboard_flow_layout_get_row_height(XfdashboardFlowLayout *self, gint *outMinHeight, gint *outMaxHeight);
void xfdashboard_flow_layout_set_row_height(XfdashboardFlowLayout *self, gint inMinHeight, gint inMaxHeight);

void xfdashboard_flow_layout_get_column_width(XfdashboardFlowLayout *self, gint *outMinWidth, gint *outMaxWidth);
void xfdashboard_flow_layout_set_column_width(XfdashboardFlowLayout *self, gint inMinWidth, gint inMaxWidth);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_FLOW_LAYOUT__ */
