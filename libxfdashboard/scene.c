/*
 * scene: A top-level actor for a monitor on stage
 * 
 * Copyright 2012-2021 Stephan Haller <nomad@froevel.de>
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
 * SECTION:scene
 * @short_description: A top-level actor for a monitor on stage
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardScene is a top-level actor for a monitor on the
 * #XfdashboardStage. One scene is created for each monitor if multi-monitor
 * is supported, see
 * xfdashboard_window_tracker_supports_multiple_monitors(). Otherwise, exactly
 * one scene exists for the whole display.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/scene.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/enums.h>
#include <libxfdashboard/stage.h>
#include <libxfdashboard/stylable.h>
#include <libxfdashboard/utils.h>
#include <libxfdashboard/debug.h>


/* Define this class in GObject system */
struct _XfdashboardScenePrivate
{
	/* Properties related */
	XfdashboardWindowTrackerMonitor			*monitor;

	/* Instance related */
	guint									geometryChangedID;
	guint									primaryChangedID;
};

G_DEFINE_TYPE_WITH_PRIVATE(XfdashboardScene,
							xfdashboard_scene,
							XFDASHBOARD_TYPE_ACTOR)

/* Properties */
enum
{
	PROP_0,

	PROP_MONITOR,

	PROP_LAST
};

static GParamSpec* XfdashboardSceneProperties[PROP_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Monitor size changed */
static void _xfdashboard_scene_on_geometry_changed(XfdashboardScene *self, gpointer inUserData)
{
	XfdashboardScenePrivate		*priv;
	XfdashboardStage			*stage;
	gint						x, y, w, h;

	g_return_if_fail(XFDASHBOARD_IS_SCENE(self));

	priv=self->priv;

	/* Inform stage to relayout all its children because the geometry of this
	 * scene (or its monitor) has changed, i.e. to reallocate all its children.
	 */
	stage=xfdashboard_stage_of_widget(GTK_WIDGET(self));
	if(stage) xfdashboard_actor_queue_resize(GTK_WIDGET(stage));

	/* Print debug message, if requested */
	xfdashboard_window_tracker_monitor_get_geometry(priv->monitor, &x, &y, &w, &h);

	XFDASHBOARD_DEBUG(self, ACTOR,
						"Scene moved to %d,%d and resized to %dx%d because %s monitor %d changed geometry",
						x, y,
						w, h,
						xfdashboard_window_tracker_monitor_is_primary(priv->monitor) ? "primary" : "non-primary",
						xfdashboard_window_tracker_monitor_get_number(priv->monitor));
}

/* Monitor changed primary state */
static void _xfdashboard_scene_on_primary_changed(XfdashboardScene *self, gpointer inUserData)
{
	XfdashboardScenePrivate		*priv;
	gboolean					isPrimary;

	g_return_if_fail(XFDASHBOARD_IS_SCENE(self));

	priv=self->priv;

	/* Get new primary state of monitor */
	isPrimary=xfdashboard_window_tracker_monitor_is_primary(priv->monitor);

	/* Depending on primary state set CSS class */
	if(isPrimary) xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(self), "primary-monitor");
		else xfdashboard_stylable_remove_class(XFDASHBOARD_STYLABLE(self), "primary-monitor");

	XFDASHBOARD_DEBUG(self, ACTOR,
						"Scene changed primary state to %s because monitor %d changed state",
						xfdashboard_window_tracker_monitor_is_primary(priv->monitor) ? "primary" : "non-primary",
						xfdashboard_window_tracker_monitor_get_number(priv->monitor));
}


/* IMPLEMENTATION: XfdashboardActor */

/* Allocate position and size of actor and its children */
static void _xfdashboard_scene_allocate(XfdashboardActor *inActor,
										const GtkAllocation *inAllocation,
										gint inBaseline)
{
	XfdashboardScene			*self;
	GdkRectangle				clip;

	g_return_if_fail(XFDASHBOARD_IS_SCENE(inActor));
	g_return_if_fail(inAllocation!=NULL);
	g_return_if_fail(inBaseline>=-1);

	self=XFDASHBOARD_SCENE(inActor);

	/* Chain up to call default allocation function first */
	XFDASHBOARD_ACTOR_CLASS(xfdashboard_scene_parent_class)->allocate(inActor, inAllocation, inBaseline);

	/* Tell actor to clip this widget to its allocation */
	clip.x=inAllocation->x;
	clip.y=inAllocation->y;
	clip.width=inAllocation->width;
	clip.height=inAllocation->height;

	xfdashboard_actor_set_clip(XFDASHBOARD_ACTOR(self), &clip);
}

/* Get preferred height */
static void _xfdashboard_scene_get_preferred_height(XfdashboardActor *inActor,
													gint inForWidth,
													gint *outMinHeight,
													gint *outNaturalHeight)
{
	XfdashboardScene			*self=XFDASHBOARD_SCENE(inActor);
	XfdashboardScenePrivate		*priv=self->priv;
	gfloat						minHeight, naturalHeight;
	gint						h;
	XfdashboardStage			*stage;

	/* Set up default values */
	minHeight=naturalHeight=0.0f;

	/* Get monitor size if available otherwise get stage size */
	if(priv->monitor)
	{
		xfdashboard_window_tracker_monitor_get_geometry(priv->monitor, NULL, NULL, NULL, &h);
		minHeight=naturalHeight=h;
	}
		else
		{
			stage=xfdashboard_stage_of_widget(GTK_WIDGET(inActor));
			minHeight=naturalHeight=gtk_widget_get_height(GTK_WIDGET(stage));
		}

	/* Store sizes computed */
	if(outMinHeight) *outMinHeight=minHeight;
	if(outNaturalHeight) *outNaturalHeight=naturalHeight;
}

/* Get preferred width */
static void _xfdashboard_scene_get_preferred_width(XfdashboardActor *inActor,
													gint inForHeight,
													gint *outMinWidth,
													gint *outNaturalWidth)
{
	XfdashboardScene			*self=XFDASHBOARD_SCENE(inActor);
	XfdashboardScenePrivate		*priv=self->priv;
	gfloat						minWidth, naturalWidth;
	gint						w;
	XfdashboardStage			*stage;

	/* Set up default values */
	minWidth=naturalWidth=0.0f;

	/* Get monitor size if available otherwise get stage size */
	if(priv->monitor)
	{
		xfdashboard_window_tracker_monitor_get_geometry(priv->monitor, NULL, NULL, &w, NULL);
		minWidth=naturalWidth=w;
	}
		else
		{
			stage=xfdashboard_stage_of_widget(GTK_WIDGET(inActor));
			minWidth=naturalWidth=gtk_widget_get_width(GTK_WIDGET(stage));
		}

	/* Store sizes computed */
	if(outMinWidth) *outMinWidth=minWidth;
	if(outNaturalWidth) *outNaturalWidth=naturalWidth;
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_scene_dispose(GObject *inObject)
{
	XfdashboardScene			*self=XFDASHBOARD_SCENE(inObject);
	XfdashboardScenePrivate		*priv=self->priv;

	/* Release allocated resources */
	if(priv->monitor)
	{
		if(priv->geometryChangedID)
		{
			g_signal_handler_disconnect(priv->monitor, priv->geometryChangedID);
			priv->geometryChangedID=0;
		}

		if(priv->primaryChangedID)
		{
			g_signal_handler_disconnect(priv->monitor, priv->primaryChangedID);
			priv->primaryChangedID=0;
		}

		g_object_unref(priv->monitor);
		priv->monitor=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_scene_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_scene_set_property(GObject *inObject,
											guint inPropID,
											const GValue *inValue,
											GParamSpec *inSpec)
{
	XfdashboardScene			*self=XFDASHBOARD_SCENE(inObject);

	switch(inPropID)
	{
		case PROP_MONITOR:
			xfdashboard_scene_set_monitor(self, XFDASHBOARD_WINDOW_TRACKER_MONITOR(g_value_get_object(inValue)));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_scene_get_property(GObject *inObject,
											guint inPropID,
											GValue *outValue,
											GParamSpec *inSpec)
{
	XfdashboardScene			*self=XFDASHBOARD_SCENE(inObject);
	XfdashboardScenePrivate		*priv=self->priv;

	switch(inPropID)
	{
		case PROP_MONITOR:
			g_value_set_object(outValue, priv->monitor);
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
static void xfdashboard_scene_class_init(XfdashboardSceneClass *klass)
{
	XfdashboardActorClass			*actorClass=XFDASHBOARD_ACTOR_CLASS(klass);
	GObjectClass					*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	actorClass->allocate=_xfdashboard_scene_allocate;
	actorClass->get_preferred_width=_xfdashboard_scene_get_preferred_width;
	actorClass->get_preferred_height=_xfdashboard_scene_get_preferred_height;

	gobjectClass->dispose=_xfdashboard_scene_dispose;
	gobjectClass->set_property=_xfdashboard_scene_set_property;
	gobjectClass->get_property=_xfdashboard_scene_get_property;

	/* Define properties */
	/**
	 * XfdashboardScene:monitor:
	 *
	 * The #XfdashboardWindowTrackerMonitor this scene handles and is placed on.
	 */
	XfdashboardSceneProperties[PROP_MONITOR]=
		g_param_spec_object("monitor",
							"Monitor",
							"The monitor where this scene is connected to",
							XFDASHBOARD_TYPE_WINDOW_TRACKER_MONITOR,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardSceneProperties);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_scene_init(XfdashboardScene *self)
{
	XfdashboardScenePrivate		*priv;

	priv=self->priv=xfdashboard_scene_get_instance_private(self);

	/* Set default values */
	priv->monitor=NULL;
	priv->geometryChangedID=0;
	priv->primaryChangedID=0;
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_scene_new:
 *
 * Creates a new scene widget.
 *
 * Returns: (transfer full): A newly #XfdashboardScene
 */
GtkWidget* xfdashboard_scene_new(void)
{
	return(GTK_WIDGET(g_object_new(XFDASHBOARD_TYPE_SCENE, NULL)));
}

/**
 * xfdashboard_scene_get_monitor:
 * @self: A #XfdashboardScene
 *
 * Gets the monitor of type #XfdashboardWindowTrackerMonitor the widget at @self
 * handles and is placed on.
 *
 * Returns: (nullable) (transfer none): The #XfdashboardWindowTrackerMonitor
 */
XfdashboardWindowTrackerMonitor* xfdashboard_scene_get_monitor(XfdashboardScene *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SCENE(self), NULL);

	return(self->priv->monitor);
}

/**
 * xfdashboard_scene_set_monitor:
 * @self: A #XfdashboardScene
 * @inMonitor: A #XfdashboardWindowTrackerMonitor
 *
 * Sets the monitor to handle at @self to @inMonitor and places the widget on
 * this monitor.
 */
void xfdashboard_scene_set_monitor(XfdashboardScene *self, XfdashboardWindowTrackerMonitor *inMonitor)
{
	XfdashboardScenePrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_SCENE(self));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_MONITOR(inMonitor));

	priv=self->priv;

	/* Set value if changed */
	if(priv->monitor!=inMonitor)
	{
		/* Set value */
		if(priv->monitor)
		{
			if(priv->geometryChangedID)
			{
				g_signal_handler_disconnect(priv->monitor, priv->geometryChangedID);
				priv->geometryChangedID=0;
			}

			if(priv->primaryChangedID)
			{
				g_signal_handler_disconnect(priv->monitor, priv->primaryChangedID);
				priv->primaryChangedID=0;
			}

			g_object_unref(priv->monitor);
			priv->monitor=NULL;
		}

		priv->monitor=XFDASHBOARD_WINDOW_TRACKER_MONITOR(g_object_ref(inMonitor));

		/* Connect signals */
		priv->geometryChangedID=g_signal_connect_swapped(priv->monitor,
															"geometry-changed",
															G_CALLBACK(_xfdashboard_scene_on_geometry_changed),
															self);
		priv->primaryChangedID=g_signal_connect_swapped(priv->monitor,
															"primary-changed",
															G_CALLBACK(_xfdashboard_scene_on_primary_changed),
															self);

		/* Resize actor to new monitor */
		_xfdashboard_scene_on_geometry_changed(self, priv->monitor);

		/* Update actor from primary state */
		_xfdashboard_scene_on_primary_changed(self, priv->monitor);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardSceneProperties[PROP_MONITOR]);
	}
}
