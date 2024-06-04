/*
 * outline-content: A content to draw outlines with gradient colors optionally
 *                  with rounded corners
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

#ifndef __LIBXFDASHBOARD_OUTLINE_CONTENT__
#define __LIBXFDASHBOARD_OUTLINE_CONTENT__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <libxfdashboard/content.h>
#include <libxfdashboard/gradient-color.h>
#include <libxfdashboard/types.h>

G_BEGIN_DECLS

/* Object declaration */
#define XFDASHBOARD_TYPE_OUTLINE_CONTENT				(xfdashboard_outline_content_get_type())
#define XFDASHBOARD_OUTLINE_CONTENT(obj)				(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_OUTLINE_CONTENT, XfdashboardOutlineContent))
#define XFDASHBOARD_IS_OUTLINE_CONTENT(obj)				(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_OUTLINE_CONTENT))
#define XFDASHBOARD_OUTLINE_CONTENT_CLASS(klass)		(G_TYPE_CHECK_CLASS_CAST((klass), XFDASHBOARD_TYPE_OUTLINE_CONTENT, XfdashboardOutlineContentClass))
#define XFDASHBOARD_IS_OUTLINE_CONTENT_CLASS(klass)		(G_TYPE_CHECK_CLASS_TYPE((klass), XFDASHBOARD_TYPE_OUTLINE_CONTENT))
#define XFDASHBOARD_OUTLINE_CONTENT_GET_CLASS(obj)		(G_TYPE_INSTANCE_GET_CLASS((obj), XFDASHBOARD_TYPE_OUTLINE_CONTENT, XfdashboardOutlineContentClass))

typedef struct _XfdashboardOutlineContent				XfdashboardOutlineContent;
typedef struct _XfdashboardOutlineContentClass			XfdashboardOutlineContentClass;
typedef struct _XfdashboardOutlineContentPrivate		XfdashboardOutlineContentPrivate;

/**
 * XfdashboardOutlineContent:
 *
 * The #XfdashboardOutlineContent structure contains only private data and
 * should be accessed using the provided API
 */
struct _XfdashboardOutlineContent
{
	/*< private >*/
	/* Parent instance */
	GObject									parent_instance;

	/* Private structure */
	XfdashboardOutlineContentPrivate			*priv;
};

/**
 * XfdashboardOutlineContentClass:
 *
 * The #XfdashboardOutlineContentClass structure contains only private data
 */
struct _XfdashboardOutlineContentClass
{
	/*< private >*/
	/* Parent class */
	GObjectClass							parent_class;

	/*< public >*/
	/* Virtual functions */
};

/* Public API */
GType xfdashboard_outline_content_get_type(void) G_GNUC_CONST;

XfdashboardContent* xfdashboard_outline_content_new(void);

const XfdashboardGradientColor* xfdashboard_outline_content_get_color(XfdashboardOutlineContent *self);
void xfdashboard_outline_content_set_color(XfdashboardOutlineContent *self, const XfdashboardGradientColor *inColor);

gfloat xfdashboard_outline_content_get_width(XfdashboardOutlineContent *self);
void xfdashboard_outline_content_set_width(XfdashboardOutlineContent *self, const gfloat inWidth);

XfdashboardBorders xfdashboard_outline_content_get_borders(XfdashboardOutlineContent *self);
void xfdashboard_outline_content_set_borders(XfdashboardOutlineContent *self, const XfdashboardBorders inBorders);

XfdashboardCorners xfdashboard_outline_content_get_corners(XfdashboardOutlineContent *self);
void xfdashboard_outline_content_set_corners(XfdashboardOutlineContent *self, const XfdashboardCorners inCorners);

gfloat xfdashboard_outline_content_get_corners_radius(XfdashboardOutlineContent *self);
void xfdashboard_outline_content_set_corners_radius(XfdashboardOutlineContent *self, const gfloat inRadius);

G_END_DECLS

#endif
