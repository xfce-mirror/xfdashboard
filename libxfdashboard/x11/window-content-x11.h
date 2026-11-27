/*
 * window-content: A content to share image of a window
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

#ifndef __LIBXFDASHBOARD_WINDOW_CONTENT_X11__
#define __LIBXFDASHBOARD_WINDOW_CONTENT_X11__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <libxfdashboard/x11/window-tracker-window-x11.h>
#include <libxfdashboard/window-content.h>
#include <libxfdashboard/window-tracker-window.h>

G_BEGIN_DECLS

/* Object declaration */
#define XFDASHBOARD_TYPE_WINDOW_CONTENT_X11				(xfdashboard_window_content_x11_get_type())
#define XFDASHBOARD_WINDOW_CONTENT_X11(obj)				(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_WINDOW_CONTENT_X11, XfdashboardWindowContentX11))
#define XFDASHBOARD_IS_WINDOW_CONTENT_X11(obj)			(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_WINDOW_CONTENT_X11))
#define XFDASHBOARD_WINDOW_CONTENT_X11_CLASS(klass)		(G_TYPE_CHECK_CLASS_CAST((klass), XFDASHBOARD_TYPE_WINDOW_CONTENT_X11, XfdashboardWindowContentX11Class))
#define XFDASHBOARD_IS_WINDOW_CONTENT_X11_CLASS(klass)	(G_TYPE_CHECK_CLASS_TYPE((klass), XFDASHBOARD_TYPE_WINDOW_CONTENT_X11))
#define XFDASHBOARD_WINDOW_CONTENT_X11_GET_CLASS(obj)	(G_TYPE_INSTANCE_GET_CLASS((obj), XFDASHBOARD_TYPE_WINDOW_CONTENT_X11, XfdashboardWindowContentX11Class))

typedef struct _XfdashboardWindowContentX11				XfdashboardWindowContentX11;
typedef struct _XfdashboardWindowContentX11Class		XfdashboardWindowContentX11Class;
typedef struct _XfdashboardWindowContentX11Private		XfdashboardWindowContentX11Private;

/**
 * XfdashboardWindowContentX11:
 *
 * The #XfdashboardWindowContentX11 structure contains only private data and
 * should be accessed using the provided API
 */
struct _XfdashboardWindowContentX11
{
	/*< private >*/
	/* Parent instance */
	XfdashboardWindowContent					parent_instance;

	/* Private structure */
	XfdashboardWindowContentX11Private			*priv;
};

/**
 * XfdashboardWindowContentX11Class:
 *
 * The #XfdashboardWindowContentX11Class structure contains only private data
 */
struct _XfdashboardWindowContentX11Class
{
	/*< private >*/
	/* Parent class */
	XfdashboardWindowContentClass				parent_class;

	/*< public >*/
	/* Virtual functions */
};

/* Public API */
GType xfdashboard_window_content_x11_get_type(void) G_GNUC_CONST;

XfdashboardContent* xfdashboard_window_content_x11_new_for_window(XfdashboardWindowTrackerWindowX11 *inWindow);

XfdashboardWindowTrackerWindow* xfdashboard_window_content_x11_get_window(XfdashboardWindowContentX11 *self);

gboolean xfdashboard_window_content_x11_is_mapped(XfdashboardWindowContentX11 *self);

gboolean xfdashboard_window_content_x11_get_include_window_frame(XfdashboardWindowContentX11 *self);
void xfdashboard_window_content_x11_set_include_window_frame(XfdashboardWindowContentX11 *self, gboolean inIncludeFrame);

G_END_DECLS

#endif
