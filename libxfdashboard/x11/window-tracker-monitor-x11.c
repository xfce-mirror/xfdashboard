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

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/x11/window-tracker-monitor-x11.h>

#include <glib/gi18n-lib.h>
#include <gtk/gtk.h>
#include <gdk/x11/gdkx.h>

#include <libxfdashboard/window-tracker-monitor.h>
#include <libxfdashboard/debug.h>


/* Define this class in GObject system */
static void _xfdashboard_window_tracker_monitor_x11_x11_window_tracker_monitor_iface_init(XfdashboardWindowTrackerMonitorInterface *iface);

struct _XfdashboardWindowTrackerMonitorX11Private
{
	/* Instance related */
	GdkMonitor			*gdkMonitor;
	gboolean			isPrimary;
	GdkRectangle		geometry;
};

G_DEFINE_TYPE_WITH_CODE(XfdashboardWindowTrackerMonitorX11,
						xfdashboard_window_tracker_monitor_x11,
						G_TYPE_OBJECT,
						G_ADD_PRIVATE(XfdashboardWindowTrackerMonitorX11)
						G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_WINDOW_TRACKER_MONITOR, _xfdashboard_window_tracker_monitor_x11_x11_window_tracker_monitor_iface_init))

/* Properties */
enum
{
	PROP_0,

	PROP_MONITOR,

	PROP_LAST
};

static GParamSpec* XfdashboardWindowTrackerMonitorX11Properties[PROP_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Get monitor index */
static guint _xfdashboard_window_tracker_monitor_x11_get_monitor_index(XfdashboardWindowTrackerMonitorX11 *self)
{
	XfdashboardWindowTrackerMonitorX11Private	*priv;
	GdkDisplay									*display;
	GListModel									*monitors;
	guint										index;

	g_return_val_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_MONITOR(self), 0);
	g_return_val_if_fail(self->priv->gdkMonitor, 0);

	priv=self->priv;

	/* Get list of monitors from display */
	display=GDK_X11_DISPLAY(gdk_monitor_get_display(priv->gdkMonitor));
	monitors=gdk_display_get_monitors(display);

	/* Iterate through list of monitor and lookup the monitor this objects
	 * references. If found, return the index of currently iterated item.
	 */
	for(index=0; index<g_list_model_get_n_items(monitors); index++)
	{
		GdkMonitor								*monitor;

		/* Get monitor at currently iterated item */
		monitor=g_list_model_get_item(monitors, index);
		if(!monitor) continue;

		/* Return index if currently iterated monitor matches this one */
		if(monitor==priv->gdkMonitor)
		{
			/* Release allocated resources */
			g_object_unref(monitor);

			/* Return index of currently iterate monitor */
			return(index);
		}

		/* Release allocated resources */
		g_object_unref(monitor);
	}

	/* If we get here, we did not find the index and return 0 instead */
	return(0);
}

/* Set primary monitor flag */
static void _xfdashboard_window_tracker_monitor_x11_on_primary_changed(XfdashboardWindowTrackerMonitorX11 *self,
																		GParamSpec *inParamSpec,
																		gpointer inUserData)
{
	XfdashboardWindowTrackerMonitorX11Private	*priv;
	GdkDisplay									*display;
	gboolean									isPrimary;
	GdkMonitor									*primaryMonitor;

	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_MONITOR(self));
	g_return_if_fail(self->priv->gdkMonitor);

	priv=self->priv;
	isPrimary=FALSE;

	/* Get primary flag */
	display=GDK_X11_DISPLAY(gdk_monitor_get_display(priv->gdkMonitor));
	primaryMonitor=gdk_x11_display_get_primary_monitor(display);
	if(primaryMonitor)
	{
		isPrimary=(primaryMonitor==priv->gdkMonitor ? TRUE : FALSE);
		g_object_unref(primaryMonitor);
	}

	/* Set value if changed */
	if(priv->isPrimary!=isPrimary)
	{
		XFDASHBOARD_DEBUG(self, WINDOWS,
							"Monitor %d changes primary state from %s to %s",
							_xfdashboard_window_tracker_monitor_x11_get_monitor_index(self),
							priv->isPrimary ? "yes" : "no",
							isPrimary ? "yes" : "no");

		/* Set value */
		priv->isPrimary=isPrimary;

		/* Emit signal */
		g_signal_emit_by_name(self, "primary-changed");
	}
}

/* Signal handler for geometry of monitor has chaned */
static void _xfdashboard_window_tracker_monitor_x11_on_geometry_changed(XfdashboardWindowTrackerMonitorX11 *self,
																		GParamSpec *inParamSpec,
																		gpointer inUserData)
{
	XfdashboardWindowTrackerMonitorX11Private	*priv;
	GdkRectangle								geometry;

	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_MONITOR_X11(self));
	g_return_if_fail(self->priv->gdkMonitor);

	priv=self->priv;

	/* Get geometry of window and update screen size */
	gdk_monitor_get_geometry(priv->gdkMonitor, &geometry);

	/* Set value if changed */
	if(geometry.x!=priv->geometry.x ||
		geometry.y!=priv->geometry.y ||
		geometry.width!=priv->geometry.width ||
		geometry.height!=priv->geometry.height)
	{
		/* Set value */
		priv->geometry.x=geometry.x;
		priv->geometry.y=geometry.y;
		priv->geometry.width=geometry.width;
		priv->geometry.height=geometry.height;

		/* Emit signal */
		g_signal_emit_by_name(self, "geometry-changed");
		XFDASHBOARD_DEBUG(self, WINDOWS,
							"Monitor %d moved to %d,%d and resized to %dx%d",
							_xfdashboard_window_tracker_monitor_x11_get_monitor_index(self),
							priv->geometry.x, priv->geometry.y,
							priv->geometry.width, priv->geometry.height);
	}
}

/* Set monitor this object belongs to which it should monitor */
static void _xfdashboard_window_tracker_monitor_x11_set_monitor(XfdashboardWindowTrackerMonitorX11 *self,
																GdkMonitor *inMonitor)
{
	XfdashboardWindowTrackerMonitorX11Private		*priv;

	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_MONITOR_X11(self));
	g_return_if_fail(GDK_IS_MONITOR(inMonitor));

	priv=self->priv;

	/* Freeze notification */
	g_object_freeze_notify(G_OBJECT(self));

	/* Set value if changed */
	if(priv->gdkMonitor!=inMonitor)
	{
		/* Release old value if set */
		if(priv->gdkMonitor)
		{
			/* Disconnect signal handlers */
			g_signal_handlers_disconnect_by_data(priv->gdkMonitor, self);

			/* Release allocated resources */
			g_object_unref(priv->gdkMonitor);
			priv->gdkMonitor=NULL;
		}

		/* Set value */
		priv->gdkMonitor=g_object_ref(inMonitor);

		/* Update primary monitor flag */
		_xfdashboard_window_tracker_monitor_x11_on_primary_changed(self, NULL, NULL);

		/* Update geometry of monitor */
		_xfdashboard_window_tracker_monitor_x11_on_geometry_changed(self, NULL, NULL);

		/* Connect signals now we have a valid monitor set */
		g_signal_connect_swapped(priv->gdkMonitor,
									"notify::geometry",
									G_CALLBACK(_xfdashboard_window_tracker_monitor_x11_on_geometry_changed),
									self);
		/* TODO: Find a way to get notified that primary monitor has changed */

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardWindowTrackerMonitorX11Properties[PROP_MONITOR]);
	}

	/* Thaw notification */
	g_object_thaw_notify(G_OBJECT(self));
}


/* IMPLEMENTATION: Interface XfdashboardWindowTrackerMonitor */

/* Determine if monitor is primary one */
static gboolean _xfdashboard_window_tracker_monitor_x11_x11_window_tracker_monitor_is_primary(XfdashboardWindowTrackerMonitor *inMonitor)
{
	XfdashboardWindowTrackerMonitorX11			*self;
	XfdashboardWindowTrackerMonitorX11Private	*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_MONITOR_X11(inMonitor), FALSE);

	self=XFDASHBOARD_WINDOW_TRACKER_MONITOR_X11(inMonitor);
	priv=self->priv;

	return(priv->isPrimary);
}

/* Get monitor index */
static gint _xfdashboard_window_tracker_monitor_x11_x11_window_tracker_monitor_get_number(XfdashboardWindowTrackerMonitor *inMonitor)
{
	XfdashboardWindowTrackerMonitorX11			*self;

	g_return_val_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_MONITOR_X11(inMonitor), 0);

	self=XFDASHBOARD_WINDOW_TRACKER_MONITOR_X11(inMonitor);

	return(_xfdashboard_window_tracker_monitor_x11_get_monitor_index(self));
}

/* Get geometry of monitor */
static void _xfdashboard_window_tracker_monitor_x11_x11_window_tracker_monitor_get_geometry(XfdashboardWindowTrackerMonitor *inMonitor,
																							gint *outX,
																							gint *outY,
																							gint *outWidth,
																							gint *outHeight)
{
	XfdashboardWindowTrackerMonitorX11			*self;
	XfdashboardWindowTrackerMonitorX11Private	*priv;

	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_MONITOR_X11(inMonitor));

	self=XFDASHBOARD_WINDOW_TRACKER_MONITOR_X11(inMonitor);
	priv=self->priv;

	/* Set position and size of monitor */
	if(outX) *outX=priv->geometry.x;
	if(outY) *outY=priv->geometry.y;
	if(outWidth) *outWidth=priv->geometry.width;
	if(outHeight) *outHeight=priv->geometry.height;
}

/* Interface initialization
 * Set up default functions
 */
static void _xfdashboard_window_tracker_monitor_x11_x11_window_tracker_monitor_iface_init(XfdashboardWindowTrackerMonitorInterface *iface)
{
	iface->is_primary=_xfdashboard_window_tracker_monitor_x11_x11_window_tracker_monitor_is_primary;
	iface->get_number=_xfdashboard_window_tracker_monitor_x11_x11_window_tracker_monitor_get_number;
	iface->get_geometry=_xfdashboard_window_tracker_monitor_x11_x11_window_tracker_monitor_get_geometry;
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_window_tracker_monitor_x11_dispose(GObject *inObject)
{
	XfdashboardWindowTrackerMonitorX11			*self=XFDASHBOARD_WINDOW_TRACKER_MONITOR_X11(inObject);
	XfdashboardWindowTrackerMonitorX11Private	*priv=self->priv;

	/* Release allocated resources */
	if(priv->gdkMonitor)
	{
		/* Disconnect signal handlers */
		g_signal_handlers_disconnect_by_data(priv->gdkMonitor, self);

		/* Release allocated resources */
		g_object_unref(priv->gdkMonitor);
		priv->gdkMonitor=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_window_tracker_monitor_x11_parent_class)->dispose(inObject);
}

/* Set/get properties */
static void _xfdashboard_window_tracker_monitor_x11_set_property(GObject *inObject,
																	guint inPropID,
																	const GValue *inValue,
																	GParamSpec *inSpec)
{
	XfdashboardWindowTrackerMonitorX11			*self=XFDASHBOARD_WINDOW_TRACKER_MONITOR_X11(inObject);

	switch(inPropID)
	{
		case PROP_MONITOR:
			_xfdashboard_window_tracker_monitor_x11_set_monitor(self, g_value_get_object(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

static void _xfdashboard_window_tracker_monitor_x11_get_property(GObject *inObject,
																	guint inPropID,
																	GValue *outValue,
																	GParamSpec *inSpec)
{
	XfdashboardWindowTrackerMonitorX11			*self=XFDASHBOARD_WINDOW_TRACKER_MONITOR_X11(inObject);
	XfdashboardWindowTrackerMonitorX11Private	*priv=self->priv;

	switch(inPropID)
	{
		case PROP_MONITOR:
			g_value_set_object(outValue, priv->gdkMonitor);
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Class initialization
 * Override functions in parent classes and define properties
 * and signals
 */
static void xfdashboard_window_tracker_monitor_x11_class_init(XfdashboardWindowTrackerMonitorX11Class *klass)
{
	GObjectClass						*gobjectClass=G_OBJECT_CLASS(klass);
	XfdashboardWindowTrackerMonitor		*monitorIface;

	/* Reference interface type to lookup properties etc. */
	monitorIface=g_type_default_interface_ref(XFDASHBOARD_TYPE_WINDOW_TRACKER_MONITOR);

	/* Override functions */
	gobjectClass->dispose=_xfdashboard_window_tracker_monitor_x11_dispose;
	gobjectClass->set_property=_xfdashboard_window_tracker_monitor_x11_set_property;
	gobjectClass->get_property=_xfdashboard_window_tracker_monitor_x11_get_property;

	/* Define properties */
	XfdashboardWindowTrackerMonitorX11Properties[PROP_MONITOR]=
		g_param_spec_object("monitor",
							"Monitor",
							"The wrapped GDK monitor",
							GDK_TYPE_MONITOR,
							G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardWindowTrackerMonitorX11Properties);

	/* Release allocated resources */
	g_type_default_interface_unref(monitorIface);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_window_tracker_monitor_x11_init(XfdashboardWindowTrackerMonitorX11 *self)
{
	XfdashboardWindowTrackerMonitorX11Private		*priv;

	priv=self->priv=xfdashboard_window_tracker_monitor_x11_get_instance_private(self);

	/* Set default values */
	priv->gdkMonitor=NULL;
	priv->geometry.x=0;
	priv->geometry.y=0;
	priv->geometry.width=0;
	priv->geometry.height=0;
}
