/*
 * window-tracker-monitor: A monitor object tracked by window tracker.
 *                         It provides information about position and
 *                         size of monitor within screen and also a flag
 *                         if this monitor is the primary one.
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
 * SECTION:window-tracker-monitor
 * @short_description: An interface for monitors of window tracker backends
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardWindowTrackerMonitor is the interface implemented by all objects
 * handling monitors in their windowing system. It provides a generic and common
 * way to access all information about a monitor needed in Xfdashboard.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/window-tracker-monitor.h>

#include <glib/gi18n-lib.h>


/* Define this class in GObject system */
G_DEFINE_INTERFACE(XfdashboardWindowTrackerMonitor,
					xfdashboard_window_tracker_monitor,
					G_TYPE_OBJECT)


/* Signals */
enum
{
	SIGNAL_PRIMARY_CHANGED,
	SIGNAL_GEOMETRY_CHANGED,

	SIGNAL_LAST
};

static guint XfdashboardWindowTrackerMonitorSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */
#define XFDASHBOARD_WINDOWS_TRACKER_MONITOR_WARN_NOT_IMPLEMENTED(self, vfunc)\
	g_warning("Object of type %s does not implement required virtual function XfdashboardWindowTrackerMonitor::%s",\
				G_OBJECT_TYPE_NAME(self), \
				vfunc);

/* Default implementation of virtual function "is_equal" */
static gboolean _xfdashboard_window_tracker_monitor_real_is_equal(XfdashboardWindowTrackerMonitor *inLeft,
																	XfdashboardWindowTrackerMonitor *inRight)
{
	gint			leftIndex, rightIndex;

	g_return_val_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_MONITOR(inLeft), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_MONITOR(inRight), FALSE);

	/* Check if both are the same workspace or refer to same one */
	leftIndex=xfdashboard_window_tracker_monitor_get_number(inLeft);
	rightIndex=xfdashboard_window_tracker_monitor_get_number(inRight);
	if(inLeft==inRight || leftIndex==rightIndex) return(TRUE);

	/* If we get here then they cannot be considered equal */
	return(FALSE);
}


/* IMPLEMENTATION: GObject */

/* Interface initialization
 * Set up default functions
 */
static void xfdashboard_window_tracker_monitor_default_init(XfdashboardWindowTrackerMonitorInterface *iface)
{
	static gboolean		initialized=FALSE;

	/* The following virtual functions should be overriden if default
	 * implementation does not fit.
	 */
	iface->is_equal=_xfdashboard_window_tracker_monitor_real_is_equal;

	/* Define properties, signals and actions */
	if(!initialized)
	{
		/* Define signals */
		/**
		 * XfdashboardWindowTrackerMonitor::primary-changed:
		 * @self: The monitor
		 *
		 * The ::primary-changed signal is emitted when another monitor was
		 * configured to be the primary monitor.
		 */
		XfdashboardWindowTrackerMonitorSignals[SIGNAL_PRIMARY_CHANGED]=
			g_signal_new("primary-changed",
							G_TYPE_FROM_INTERFACE(iface),
							G_SIGNAL_RUN_LAST,
							G_STRUCT_OFFSET(XfdashboardWindowTrackerMonitorInterface, primary_changed),
							NULL,
							NULL,
							g_cclosure_marshal_VOID__VOID,
							G_TYPE_NONE,
							0);

		/**
		 * XfdashboardWindowTrackerMonitor::geometry-changed:
		 * @self: The monitor
		 *
		 * The ::geometry-changed signal is emitted when the size of a monitor
		 * or its position has changed.
		 */
		XfdashboardWindowTrackerMonitorSignals[SIGNAL_GEOMETRY_CHANGED]=
			g_signal_new("geometry-changed",
							G_TYPE_FROM_INTERFACE(iface),
							G_SIGNAL_RUN_LAST,
							G_STRUCT_OFFSET(XfdashboardWindowTrackerMonitorInterface, geometry_changed),
							NULL,
							NULL,
							g_cclosure_marshal_VOID__VOID,
							G_TYPE_NONE,
							0);

		/* Set flag that base initialization was done for this interface */
		initialized=TRUE;
	}
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_window_tracker_monitor_is_equal:
 * @inLeft: A #XfdashboardWindowTrackerMonitor
 * @inRight: Another #XfdashboardWindowTrackerMonitor
 *
 * Check if both monitors at @inLeft and @inRight are the same.
 *
 * Returns: %TRUE if both monitors are the same, otherwise %FALSE.
 */
gboolean xfdashboard_window_tracker_monitor_is_equal(XfdashboardWindowTrackerMonitor *inLeft,
														XfdashboardWindowTrackerMonitor *inRight)
{
	XfdashboardWindowTrackerMonitorInterface		*iface;

	g_return_val_if_fail(!inLeft || XFDASHBOARD_IS_WINDOW_TRACKER_MONITOR(inLeft), FALSE);
	g_return_val_if_fail(!inRight || XFDASHBOARD_IS_WINDOW_TRACKER_MONITOR(inRight), FALSE);

	/* If any of both monitor objects is NULL, then they cannot be equal */
	if(!inLeft || !inRight) return(FALSE);

	/* Call virtual function */
	iface=XFDASHBOARD_WINDOW_TRACKER_MONITOR_GET_IFACE(inLeft);

	if(iface->is_equal)
	{
		return(iface->is_equal(inLeft, inRight));
	}

	/* If we get here the virtual function was not overridden */
	XFDASHBOARD_WINDOWS_TRACKER_MONITOR_WARN_NOT_IMPLEMENTED(inLeft, "is_equal");
	return(FALSE);
}

/**
 * xfdashboard_window_tracker_monitor_get_number:
 * @self: A #XfdashboardWindowTrackerMonitor
 *
 * Retrieves the index of monitor at @self, i.e. the position in the ordered
 * list of monitors.
 *
 * Returns: The index
 */
gint xfdashboard_window_tracker_monitor_get_number(XfdashboardWindowTrackerMonitor *self)
{
	XfdashboardWindowTrackerMonitorInterface		*iface;

	g_return_val_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_MONITOR(self), 0);

	iface=XFDASHBOARD_WINDOW_TRACKER_MONITOR_GET_IFACE(self);

	/* Call virtual function */
	if(iface->get_number)
	{
		return(iface->get_number(self));
	}

	/* If we get here the virtual function was not overridden */
	XFDASHBOARD_WINDOWS_TRACKER_MONITOR_WARN_NOT_IMPLEMENTED(self, "get_number");
	return(0);
}

/**
 * xfdashboard_window_tracker_monitor_is_primary:
 * @self: A #XfdashboardWindowTrackerMonitor
 *
 * Determines if the monitor at @self is the primary one of all monitors.
 *
 * Returns: %TRUE if this monitor is the primary one, otherwise %FALSE.
 */
gboolean xfdashboard_window_tracker_monitor_is_primary(XfdashboardWindowTrackerMonitor *self)
{
	XfdashboardWindowTrackerMonitorInterface		*iface;

	g_return_val_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_MONITOR(self), FALSE);

	iface=XFDASHBOARD_WINDOW_TRACKER_MONITOR_GET_IFACE(self);

	/* Call virtual function */
	if(iface->is_primary)
	{
		return(iface->is_primary(self));
	}

	/* If we get here the virtual function was not overridden */
	XFDASHBOARD_WINDOWS_TRACKER_MONITOR_WARN_NOT_IMPLEMENTED(self, "is_primary");
	return(FALSE);
}

/**
 * xfdashboard_window_tracker_monitor_get_geometry:
 * @self: A #XfdashboardWindowTrackerMonitor
 * @outX: (out): Return location for x-coordinate of monitor on screen.
 * @outY: (out): Return location for y-coordinate of monitor on screen.
 * @outWidth: (out): Return location for width of monitor.
 * @outHeight: (out): Return location for height of monitor.
 *
 * Retrieves the position of monitor at @self in @outX and @outY within screen's
 * dimension and its size in @outWidth and @outHeight.
 */
void xfdashboard_window_tracker_monitor_get_geometry(XfdashboardWindowTrackerMonitor *self,
														gint *outX,
														gint *outY,
														gint *outWidth,
														gint *outHeight)
{
	XfdashboardWindowTrackerMonitorInterface		*iface;
	gint											x, y, w, h;

	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_MONITOR(self));

	iface=XFDASHBOARD_WINDOW_TRACKER_MONITOR_GET_IFACE(self);

	/* Get monitor geometry */
	if(iface->get_geometry)
	{
		/* Get geometry */
		iface->get_geometry(self, &x, &y, &w, &h);

		/* Set result */
		if(outX) *outX=x;
		if(outX) *outY=y;
		if(outWidth) *outWidth=w;
		if(outHeight) *outHeight=h;

		return;
	}

	/* If we get here the virtual function was not overridden */
	XFDASHBOARD_WINDOWS_TRACKER_MONITOR_WARN_NOT_IMPLEMENTED(self, "get_geometry");
}

/**
 * xfdashboard_window_tracker_monitor_contains:
 * @self: A #XfdashboardWindowTrackerMonitor
 * @inX: The x-coordinates of screen to test
 * @inY: The y-coordinates of screen to test
 *
 * Determines if the requested position at @inX and @inY is within the geometry
 * of monitor at @self.
 *
 * Returns: %TRUE if the position is within the monitor, otherwise %FALSE.
 */
gboolean xfdashboard_window_tracker_monitor_contains(XfdashboardWindowTrackerMonitor *self,
														gint inX,
														gint inY)
{
	gint										x, y, width, height;

	g_return_val_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_MONITOR(self), FALSE);

	/* Get monitor's geometry */
	xfdashboard_window_tracker_monitor_get_geometry(self, &x, &y, &width, &height);

	/* Check if requested position is inside monitor's geometry */
	if(inX>=x &&
		inX<(x+width) &&
		inY>=y &&
		inY<(y+height))
	{
		return(TRUE);
	}

	/* If we get here the requested position is not inside this monitor's geometry,
	 * so return FALSE.
	 */
	return(FALSE);
}
