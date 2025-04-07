/*
 * overlay-layout: A layout manager arranging children in layers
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

/**
 * SECTION:box-layout
 * @short_description: A layout manager arranging children on a single row or
 *   column
 * @include: libxfdashboard/libxfdashboard.h
 *
 * The #XfdashboardOverlayLayout layout manager is a layout manager arranging
 * children on a single row or column.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/overlay-layout.h>

#include <glib/gi18n-lib.h>
#include <math.h>

#include <libxfdashboard/actor.h>
#include <libxfdashboard/utils.h>


/* Define this class in GObject system */
G_DEFINE_TYPE(XfdashboardOverlayLayout,
				xfdashboard_overlay_layout,
				XFDASHBOARD_TYPE_LAYOUT_MANAGER)


/* IMPLEMENTATION: XfdashboardLayoutManager */

/* Get preferred width of widget from its children */
static void _xfdashboard_overlay_layout_get_preferred_width(XfdashboardLayoutManager *inLayoutManager,
															GtkWidget *inWidget,
															gint inForHeight,
															gint *outMinimumWidth,
															gint *outNaturalWidth)
{
	gint								minimumSize;
	gint								naturalSize;
	GtkWidget							*child;
	gint								childMinSize;
	gint								childNaturalSize;

	g_return_if_fail(XFDASHBOARD_IS_OVERLAY_LAYOUT(inLayoutManager));
	g_return_if_fail(GTK_IS_WIDGET(inWidget));

	minimumSize=0;
	naturalSize=0;

	/* Iterate through all visible children and find largest minimum and
	 * natural height.
	 */
	for(child=gtk_widget_get_first_child(inWidget); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Skip invisible children */
		if(!gtk_widget_get_visible(child)) continue;

		/* Get minimum and natural size of currently iterated child */
		gtk_widget_measure(child, GTK_ORIENTATION_HORIZONTAL, inForHeight, &childMinSize, &childNaturalSize, NULL, NULL);

		/* Determine the largest minimum and natural size so far */
		minimumSize=MAX(minimumSize, childMinSize);
		naturalSize=MAX(minimumSize, childNaturalSize);
	}

	/* Store result */
	if(outMinimumWidth) *outMinimumWidth=minimumSize;
	if(outNaturalWidth) *outNaturalWidth=naturalSize;
}

/* Get preferred height of widget from its children */
static void _xfdashboard_overlay_layout_get_preferred_height(XfdashboardLayoutManager *inLayoutManager,
																GtkWidget *inWidget,
																gint inForWidth,
																gint *outMinimumHeight,
																gint *outNaturalHeight)
{
	gint								minimumSize;
	gint								naturalSize;
	GtkWidget							*child;
	gint								childMinSize;
	gint								childNaturalSize;

	g_return_if_fail(XFDASHBOARD_IS_OVERLAY_LAYOUT(inLayoutManager));
	g_return_if_fail(GTK_IS_WIDGET(inWidget));

	minimumSize=0;
	naturalSize=0;

	/* Iterate through all visible children and find largest minimum and
	 * natural height.
	 */
	for(child=gtk_widget_get_first_child(inWidget); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Skip invisible children */
		if(!gtk_widget_get_visible(child)) continue;

		/* Get minimum and natural size of currently iterated child */
		gtk_widget_measure(child, GTK_ORIENTATION_VERTICAL, inForWidth, &childMinSize, &childNaturalSize, NULL, NULL);

		/* Determine the largest minimum and natural size so far */
		minimumSize=MAX(minimumSize, childMinSize);
		naturalSize=MAX(minimumSize, childNaturalSize);
	}

	/* Store result */
	if(outMinimumHeight) *outMinimumHeight=minimumSize;
	if(outNaturalHeight) *outNaturalHeight=naturalSize;
}

/* Re-layout and allocate children of widget we manage */
static void _xfdashboard_overlay_layout_allocate(XfdashboardLayoutManager *inLayoutManager,
													GtkWidget *inWidget,
													const GtkAllocation *inAllocation,
													gint inBaseline)
{
	GtkWidget							*child;

	g_return_if_fail(XFDASHBOARD_IS_OVERLAY_LAYOUT(inLayoutManager));
	g_return_if_fail(GTK_IS_WIDGET(inWidget));
	g_return_if_fail(inAllocation);
	g_return_if_fail(inBaseline>=-1);

	/* Iterate through all visible children and find largest minimum and
	 * natural height.
	 */
g_message("%s - BEGIN", __FUNCTION__);
	for(child=gtk_widget_get_first_child(inWidget); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Skip invisible children */
		if(!gtk_widget_get_visible(child)) continue;

		/* Allocate position and size at currently iterated child */
g_message("%s: child=%s@%p (%s) -> allocation=(%d,%d)-[%dx%d]", __FUNCTION__, G_OBJECT_TYPE_NAME(child), child, gtk_widget_get_name(child), inAllocation->x, inAllocation->y, inAllocation->width, inAllocation->height);
		gtk_widget_size_allocate(child, inAllocation, -1);
	}
g_message("%s - END", __FUNCTION__);
}


/* IMPLEMENTATION: GObject */

/* Class initialization
 * Override functions in parent classes and define properties
 * and signals
 */
static void xfdashboard_overlay_layout_class_init(XfdashboardOverlayLayoutClass *klass)
{
	XfdashboardLayoutManagerClass	*layoutClass=XFDASHBOARD_LAYOUT_MANAGER_CLASS(klass);

	/* Override functions */
	layoutClass->get_preferred_width=_xfdashboard_overlay_layout_get_preferred_width;
	layoutClass->get_preferred_height=_xfdashboard_overlay_layout_get_preferred_height;
	layoutClass->allocate=_xfdashboard_overlay_layout_allocate;
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_overlay_layout_init(XfdashboardOverlayLayout *self)
{
}


/* IMPLEMENTATION: Public API */

/* Create new instance */
/**
 * xfdashboard_overlay_layout_new:
 *
 * Creates a new #XfdashboardOverlayLayout layout manager with a horizontal
 * orientation.
 *
 * Returns: (transfer full): The newly created #XfdashboardOverlayLayout
 */
XfdashboardLayoutManager* xfdashboard_overlay_layout_new(void)
{
	return(XFDASHBOARD_LAYOUT_MANAGER(g_object_new(XFDASHBOARD_TYPE_OVERLAY_LAYOUT, NULL)));
}
