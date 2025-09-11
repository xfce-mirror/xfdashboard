/*
 * live-window: An actor showing the content of a window which will
 *              be updated if changed and visible on active workspace.
 *              It also provides controls to manipulate it.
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

#ifndef __LIBXFDASHBOARD_LIVE_WINDOW__
#define __LIBXFDASHBOARD_LIVE_WINDOW__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <gtk/gtk.h>

#include <libxfdashboard/live-window-simple.h>
#include <libxfdashboard/window-tracker.h>

G_BEGIN_DECLS

/* Object declaration */
#define XFDASHBOARD_TYPE_LIVE_WINDOW				(xfdashboard_live_window_get_type())
#define XFDASHBOARD_LIVE_WINDOW(obj)				(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_LIVE_WINDOW, XfdashboardLiveWindow))
#define XFDASHBOARD_IS_LIVE_WINDOW(obj)				(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_LIVE_WINDOW))
#define XFDASHBOARD_LIVE_WINDOW_CLASS(klass)		(G_TYPE_CHECK_CLASS_CAST((klass), XFDASHBOARD_TYPE_LIVE_WINDOW, XfdashboardLiveWindowClass))
#define XFDASHBOARD_IS_LIVE_WINDOW_CLASS(klass)		(G_TYPE_CHECK_CLASS_TYPE((klass), XFDASHBOARD_TYPE_LIVE_WINDOW))
#define XFDASHBOARD_LIVE_WINDOW_GET_CLASS(obj)		(G_TYPE_INSTANCE_GET_CLASS((obj), XFDASHBOARD_TYPE_LIVE_WINDOW, XfdashboardLiveWindowClass))

typedef struct _XfdashboardLiveWindow				XfdashboardLiveWindow;
typedef struct _XfdashboardLiveWindowClass			XfdashboardLiveWindowClass;
typedef struct _XfdashboardLiveWindowPrivate		XfdashboardLiveWindowPrivate;

/**
 * XfdashboardLiveWindow:
 *
 * The #XfdashboardLiveWindow structure contains only private data and
 * should be accessed using the provided API
 */
struct _XfdashboardLiveWindow
{
	/*< private >*/
	/* Parent instance */
	XfdashboardLiveWindowSimple			parent_instance;

	/* Private structure */
	XfdashboardLiveWindowPrivate		*priv;
};

/**
 * XfdashboardLiveWindowClass:
 * @clicked: Class handler for the #XfdashboardLiveWindowClass::clicked signal
 * @close: Class handler for the #XfdashboardLiveWindowClass::close signal
 *
 * The #XfdashboardLiveWindowClass structure contains only private data
 */
struct _XfdashboardLiveWindowClass
{
	/*< private >*/
	/* Parent class */
	XfdashboardLiveWindowSimpleClass	parent_class;

	/*< public >*/
	/* Virtual functions */
	void (*clicked)(XfdashboardLiveWindow *self);
	void (*close)(XfdashboardLiveWindow *self);
};


/* Public API */
GType xfdashboard_live_window_get_type(void) G_GNUC_CONST;

GtkWidget* xfdashboard_live_window_new(void);
GtkWidget* xfdashboard_live_window_new_for_window(XfdashboardWindowTrackerWindow *inWindow);

gboolean xfdashboard_live_window_get_show_subwindows(XfdashboardLiveWindow *self);
void xfdashboard_live_window_set_show_subwindows(XfdashboardLiveWindow *self, gboolean inShowSubwindows);

gboolean xfdashboard_live_window_get_allow_subwindows(XfdashboardLiveWindow *self);
void xfdashboard_live_window_set_allow_subwindows(XfdashboardLiveWindow *self, gboolean inAllowSubwindows);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_LIVE_WINDOW__ */
