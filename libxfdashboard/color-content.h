/*
 * color-content: A content to draw background with gradient colors optionally
 *                with rounded corners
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

#ifndef __LIBXFDASHBOARD_COLOR_CONTENT__
#define __LIBXFDASHBOARD_COLOR_CONTENT__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <libxfdashboard/content.h>
#include <libxfdashboard/gradient-color.h>
#include <libxfdashboard/types.h>

G_BEGIN_DECLS

/* Object declaration */
#define XFDASHBOARD_TYPE_COLOR_CONTENT				(xfdashboard_color_content_get_type())
#define XFDASHBOARD_COLOR_CONTENT(obj)				(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_COLOR_CONTENT, XfdashboardColorContent))
#define XFDASHBOARD_IS_COLOR_CONTENT(obj)			(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_COLOR_CONTENT))
#define XFDASHBOARD_COLOR_CONTENT_CLASS(klass)		(G_TYPE_CHECK_CLASS_CAST((klass), XFDASHBOARD_TYPE_COLOR_CONTENT, XfdashboardColorContentClass))
#define XFDASHBOARD_IS_COLOR_CONTENT_CLASS(klass)	(G_TYPE_CHECK_CLASS_TYPE((klass), XFDASHBOARD_TYPE_COLOR_CONTENT))
#define XFDASHBOARD_COLOR_CONTENT_GET_CLASS(obj)	(G_TYPE_INSTANCE_GET_CLASS((obj), XFDASHBOARD_TYPE_COLOR_CONTENT, XfdashboardColorContentClass))

typedef struct _XfdashboardColorContent				XfdashboardColorContent;
typedef struct _XfdashboardColorContentClass		XfdashboardColorContentClass;
typedef struct _XfdashboardColorContentPrivate		XfdashboardColorContentPrivate;

/**
 * XfdashboardColorContent:
 *
 * The #XfdashboardColorContent structure contains only private data and
 * should be accessed using the provided API
 */
struct _XfdashboardColorContent
{
	/*< private >*/
	/* Parent instance */
	GObject									parent_instance;

	/* Private structure */
	XfdashboardColorContentPrivate			*priv;
};

/**
 * XfdashboardColorContentClass:
 *
 * The #XfdashboardColorContentClass structure contains only private data
 */
struct _XfdashboardColorContentClass
{
	/*< private >*/
	/* Parent class */
	GObjectClass							parent_class;

	/*< public >*/
	/* Virtual functions */
};

/* Public API */
GType xfdashboard_color_content_get_type(void) G_GNUC_CONST;

XfdashboardContent* xfdashboard_color_content_new(void);

const XfdashboardGradientColor* xfdashboard_color_content_get_color(XfdashboardColorContent *self);
void xfdashboard_color_content_set_color(XfdashboardColorContent *self, const XfdashboardGradientColor *inColor);

XfdashboardCorners xfdashboard_color_content_get_corners(XfdashboardColorContent *self);
void xfdashboard_color_content_set_corners(XfdashboardColorContent *self, const XfdashboardCorners inCorners);

gfloat xfdashboard_color_content_get_corners_radius(XfdashboardColorContent *self);
void xfdashboard_color_content_set_corners_radius(XfdashboardColorContent *self, const gfloat inRadius);

void xfdashboard_color_content_draw_into_cairo(XfdashboardColorContent *self,
												cairo_t *inCairoContext,
												gint inWidth,
												gint inHeight);

G_END_DECLS

#endif
