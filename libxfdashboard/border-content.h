/*
 * border-content: A content to draw borders with gradient colors optionally
 *                  with rounded corners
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

#ifndef __LIBXFDASHBOARD_BORDER_CONTENT__
#define __LIBXFDASHBOARD_BORDER_CONTENT__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <libxfdashboard/content.h>
#include <libxfdashboard/gradient-color.h>
#include <libxfdashboard/types.h>

G_BEGIN_DECLS

/* Object declaration */
#define XFDASHBOARD_TYPE_BORDER_CONTENT				(xfdashboard_border_content_get_type())
#define XFDASHBOARD_BORDER_CONTENT(obj)				(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_BORDER_CONTENT, XfdashboardBorderContent))
#define XFDASHBOARD_IS_BORDER_CONTENT(obj)			(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_BORDER_CONTENT))
#define XFDASHBOARD_BORDER_CONTENT_CLASS(klass)		(G_TYPE_CHECK_CLASS_CAST((klass), XFDASHBOARD_TYPE_BORDER_CONTENT, XfdashboardBorderContentClass))
#define XFDASHBOARD_IS_BORDER_CONTENT_CLASS(klass)	(G_TYPE_CHECK_CLASS_TYPE((klass), XFDASHBOARD_TYPE_BORDER_CONTENT))
#define XFDASHBOARD_BORDER_CONTENT_GET_CLASS(obj)	(G_TYPE_INSTANCE_GET_CLASS((obj), XFDASHBOARD_TYPE_BORDER_CONTENT, XfdashboardBorderContentClass))

typedef struct _XfdashboardBorderContent			XfdashboardBorderContent;
typedef struct _XfdashboardBorderContentClass		XfdashboardBorderContentClass;
typedef struct _XfdashboardBorderContentPrivate		XfdashboardBorderContentPrivate;

/**
 * XfdashboardBorderContent:
 *
 * The #XfdashboardBorderContent structure contains only private data and
 * should be accessed using the provided API
 */
struct _XfdashboardBorderContent
{
	/*< private >*/
	/* Parent instance */
	GObject									parent_instance;

	/* Private structure */
	XfdashboardBorderContentPrivate			*priv;
};

/**
 * XfdashboardBorderContentClass:
 *
 * The #XfdashboardBorderContentClass structure contains only private data
 */
struct _XfdashboardBorderContentClass
{
	/*< private >*/
	/* Parent class */
	GObjectClass							parent_class;

	/*< public >*/
	/* Virtual functions */
};

/* Public API */
GType xfdashboard_border_content_get_type(void) G_GNUC_CONST;

XfdashboardContent* xfdashboard_border_content_new(void);

const XfdashboardGradientColor* xfdashboard_border_content_get_color(XfdashboardBorderContent *self);
void xfdashboard_border_content_set_color(XfdashboardBorderContent *self, const XfdashboardGradientColor *inColor);

gfloat xfdashboard_border_content_get_width(XfdashboardBorderContent *self);
void xfdashboard_border_content_set_width(XfdashboardBorderContent *self, const gfloat inWidth);

XfdashboardBorders xfdashboard_border_content_get_borders(XfdashboardBorderContent *self);
void xfdashboard_border_content_set_borders(XfdashboardBorderContent *self, const XfdashboardBorders inBorders);

XfdashboardCorners xfdashboard_border_content_get_corners(XfdashboardBorderContent *self);
void xfdashboard_border_content_set_corners(XfdashboardBorderContent *self, const XfdashboardCorners inCorners);

gfloat xfdashboard_border_content_get_corners_radius(XfdashboardBorderContent *self);
void xfdashboard_border_content_set_corners_radius(XfdashboardBorderContent *self, const gfloat inRadius);

G_END_DECLS

#endif
