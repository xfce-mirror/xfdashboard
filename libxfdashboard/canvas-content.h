/*
 * canvas-content: A content to perform custom drawing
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

#ifndef __LIBXFDASHBOARD_CANVAS_CONTENT__
#define __LIBXFDASHBOARD_CANVAS_CONTENT__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <libxfdashboard/content.h>

G_BEGIN_DECLS

/* Object declaration */
#define XFDASHBOARD_TYPE_CANVAS_CONTENT				(xfdashboard_canvas_content_get_type())
#define XFDASHBOARD_CANVAS_CONTENT(obj)				(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_CANVAS_CONTENT, XfdashboardCanvasContent))
#define XFDASHBOARD_IS_CANVAS_CONTENT(obj)			(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_CANVAS_CONTENT))
#define XFDASHBOARD_CANVAS_CONTENT_CLASS(klass)		(G_TYPE_CHECK_CLASS_CAST((klass), XFDASHBOARD_TYPE_CANVAS_CONTENT, XfdashboardCanvasContentClass))
#define XFDASHBOARD_IS_CANVAS_CONTENT_CLASS(klass)	(G_TYPE_CHECK_CLASS_TYPE((klass), XFDASHBOARD_TYPE_CANVAS_CONTENT))
#define XFDASHBOARD_CANVAS_CONTENT_GET_CLASS(obj)	(G_TYPE_INSTANCE_GET_CLASS((obj), XFDASHBOARD_TYPE_CANVAS_CONTENT, XfdashboardCanvasContentClass))

typedef struct _XfdashboardCanvasContent			XfdashboardCanvasContent;
typedef struct _XfdashboardCanvasContentClass		XfdashboardCanvasContentClass;
typedef struct _XfdashboardCanvasContentPrivate		XfdashboardCanvasContentPrivate;

/**
 * XfdashboardCanvasContent:
 *
 * The #XfdashboardCanvasContent structure contains only private data and
 * should be accessed using the provided API
 */
struct _XfdashboardCanvasContent
{
	/*< private >*/
	/* Parent instance */
	GObject									parent_instance;

	/* Private structure */
	XfdashboardCanvasContentPrivate			*priv;
};

/**
 * XfdashboardCanvasContentClass:
 * @draw: class handler for the #XfdashboardCanvasContent::draw signal
 *
 * The #XfdashboardCanvasContentClass structure contains only private data
 */
struct _XfdashboardCanvasContentClass
{
	/*< private >*/
	/* Parent class */
	GObjectClass							parent_class;

	/*< public >*/
	/* Virtual functions */
	gboolean (*draw)(XfdashboardCanvasContent *self,
						cairo_t *inCairoContext,
						gint inWidth,
						gint inHeight);
};

/* Public API */
GType xfdashboard_canvas_content_get_type(void) G_GNUC_CONST;

XfdashboardContent* xfdashboard_canvas_content_new(void);

gboolean xfdashboard_canvas_content_set_size(XfdashboardCanvasContent *self,
												gint inWidth,
												gint inHeight);

G_END_DECLS

#endif
