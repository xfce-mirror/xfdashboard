/*
 * stage-interface: A top-level actor for a monitor at stage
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
 * SECTION:stage-interface
 * @short_description: A top-level actor for a monitor at stage
 * @include: libxfdashboard/libxfdashboard.h
 *
 * TODO: tbd
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/stage-interface.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/enums.h>
#include <libxfdashboard/stage.h>
#include <libxfdashboard/stylable.h>
#include <libxfdashboard/debug.h>


/* Define this class in GObject system */
struct _XfdashboardStageInterfacePrivate
{
	/* Properties related */
	XfdashboardWindowTrackerMonitor			*monitor;

	// TODO: XfdashboardStageBackgroundImageType		backgroundType;
	// TODO: ClutterColor							*backgroundColor;

	/* Instance related */
	GBinding								*bindingBackgroundImageType;
	GBinding								*bindingBackgroundColor;

	guint									geometryChangedID;
	guint									primaryChangedID;
};

G_DEFINE_TYPE_WITH_PRIVATE(XfdashboardStageInterface,
							xfdashboard_stage_interface,
							XFDASHBOARD_TYPE_ACTOR)

/* Properties */
enum
{
	PROP_0,

	PROP_MONITOR,

	// TODO: PROP_BACKGROUND_IMAGE_TYPE,
	// TODO: PROP_BACKGROUND_COLOR,

	PROP_LAST
};

static GParamSpec* XfdashboardStageInterfaceProperties[PROP_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Monitor size changed */
static void _xfdashboard_stage_interface_on_geometry_changed(XfdashboardStageInterface *self, gpointer inUserData)
{
	XfdashboardStageInterfacePrivate	*priv;
	gint								x, y, w, h;
	// TODO: GtkAllocation						allocation;

	g_return_if_fail(XFDASHBOARD_IS_STAGE_INTERFACE(self));

	priv=self->priv;

	/* Resize actor to new monitor */
	xfdashboard_window_tracker_monitor_get_geometry(priv->monitor, &x, &y, &w, &h);

	// TODO: allocation.x=x;
	// TODO: allocation.y=y;
	// TODO: allocation.width=w;
	// TODO: allocation.height=h;
	// TODO: gtk_widget_size_allocate(GTK_WIDGET(self), &allocation, -1);
	xfdashboard_actor_set_fixed_position(XFDASHBOARD_ACTOR(self), x, y);
	// TODO: Reactivate this line: xfdashboard_actor_set_fixed_size(XFDASHBOARD_ACTOR(self), w, h);

	XFDASHBOARD_DEBUG(self, ACTOR,
						"Stage interface moved to %d,%d and resized to %dx%d because %s monitor %d changed geometry",
						x, y,
						w, h,
						xfdashboard_window_tracker_monitor_is_primary(priv->monitor) ? "primary" : "non-primary",
						xfdashboard_window_tracker_monitor_get_number(priv->monitor));
}

/* Monitor changed primary state */
static void _xfdashboard_stage_interface_on_primary_changed(XfdashboardStageInterface *self, gpointer inUserData)
{
	XfdashboardStageInterfacePrivate	*priv;
	gboolean							isPrimary;

	g_return_if_fail(XFDASHBOARD_IS_STAGE_INTERFACE(self));

	priv=self->priv;

	/* Get new primary state of monitor */
	isPrimary=xfdashboard_window_tracker_monitor_is_primary(priv->monitor);

	/* Depending on primary state set CSS class */
	if(isPrimary) xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(self), "primary-monitor");
		else xfdashboard_stylable_remove_class(XFDASHBOARD_STYLABLE(self), "primary-monitor");

	XFDASHBOARD_DEBUG(self, ACTOR,
						"Stage interface changed primary state to %s because monitor %d changed state",
						xfdashboard_window_tracker_monitor_is_primary(priv->monitor) ? "primary" : "non-primary",
						xfdashboard_window_tracker_monitor_get_number(priv->monitor));
}

/* Actor was (re)parented */
static void _xfdashboard_stage_interface_on_parent_changed(GObject *inObject,
															GParamSpec *inSpec,
															gpointer inUserData)
{
	XfdashboardStageInterface			*self;
	XfdashboardStageInterfacePrivate	*priv;
	GtkWidget							*newParent;

	g_return_if_fail(XFDASHBOARD_IS_STAGE_INTERFACE(inObject));

	self=XFDASHBOARD_STAGE_INTERFACE(inObject);
	priv=self->priv;

	/* Set up property bindings to new parent actor */
	newParent=gtk_widget_get_parent(GTK_WIDGET(self));

	if(priv->bindingBackgroundImageType)
	{
		g_object_unref(priv->bindingBackgroundImageType);
		priv->bindingBackgroundImageType=NULL;
	}

	if(priv->bindingBackgroundColor)
	{
		g_object_unref(priv->bindingBackgroundColor);
		priv->bindingBackgroundColor=NULL;
	}

	if(newParent && XFDASHBOARD_IS_STAGE(newParent))
	{
		priv->bindingBackgroundImageType=
			g_object_bind_property(self, "background-image-type",
									newParent, "background-image-type",
									G_BINDING_DEFAULT);

		priv->bindingBackgroundColor=
			g_object_bind_property(self, "background-color",
									newParent, "background-color",
									G_BINDING_DEFAULT);
	}
}


/* IMPLEMENTATION: XfdashboardActor */

/* Get preferred height */
static void _xfdashboard_stage_interface_get_preferred_height(XfdashboardActor *inActor,
																gint inForWidth,
																gint *outMinHeight,
																gint *outNaturalHeight)
{
	XfdashboardStageInterface			*self=XFDASHBOARD_STAGE_INTERFACE(inActor);
	XfdashboardStageInterfacePrivate	*priv=self->priv;
	gfloat								minHeight, naturalHeight;
	gint								h;
	XfdashboardStage					*stage;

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
			stage=xfdashboard_actor_get_stage(inActor);
			minHeight=naturalHeight=gtk_widget_get_height(GTK_WIDGET(stage));
		}

	/* TODO: Remove this block BEGIN */
	{
		GtkWidget *parent=gtk_widget_get_parent(GTK_WIDGET(self));
		gfloat    pw, ph;

		if(parent)
		{
			pw=gtk_widget_get_width(parent);
			ph=gtk_widget_get_height(parent);

			minHeight=(ph/h)*minHeight;
			naturalHeight=(ph/h)*naturalHeight;
		}
	}
	/* TODO: Remove this block END */

	/* Store sizes computed */
	if(outMinHeight) *outMinHeight=minHeight;
	if(outNaturalHeight) *outNaturalHeight=naturalHeight;
}

/* Get preferred width */
static void _xfdashboard_stage_interface_get_preferred_width(XfdashboardActor *inActor,
																gint inForHeight,
																gint *outMinWidth,
																gint *outNaturalWidth)
{
	XfdashboardStageInterface			*self=XFDASHBOARD_STAGE_INTERFACE(inActor);
	XfdashboardStageInterfacePrivate	*priv=self->priv;
	gfloat								minWidth, naturalWidth;
	gint								w;
	XfdashboardStage					*stage;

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
			stage=xfdashboard_actor_get_stage(inActor);
			minWidth=naturalWidth=gtk_widget_get_width(GTK_WIDGET(stage));
		}

	/* TODO: Remove this block BEGIN */
	{
		GtkWidget *parent=gtk_widget_get_parent(GTK_WIDGET(self));
		gfloat     pw, ph;

		if(parent)
		{
			pw=gtk_widget_get_width(parent);
			ph=gtk_widget_get_height(parent);

			minWidth=(pw/w)*minWidth;
			naturalWidth=(pw/w)*naturalWidth;
		}
	}
	/* TODO: Remove this block END */

	/* Store sizes computed */
	if(outMinWidth) *outMinWidth=minWidth;
	if(outNaturalWidth) *outNaturalWidth=naturalWidth;
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_stage_interface_dispose(GObject *inObject)
{
	XfdashboardStageInterface			*self=XFDASHBOARD_STAGE_INTERFACE(inObject);
	XfdashboardStageInterfacePrivate	*priv=self->priv;

	/* Release allocated resources */
	if(priv->bindingBackgroundImageType)
	{
		g_object_unref(priv->bindingBackgroundImageType);
		priv->bindingBackgroundImageType=NULL;
	}

	if(priv->bindingBackgroundColor)
	{
		g_object_unref(priv->bindingBackgroundColor);
		priv->bindingBackgroundColor=NULL;
	}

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

	// TODO: if(priv->backgroundColor)
	// TODO: {
		// TODO: clutter_color_free(priv->backgroundColor);
		// TODO: priv->backgroundColor=NULL;
	// TODO: }

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_stage_interface_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_stage_interface_set_property(GObject *inObject,
														guint inPropID,
														const GValue *inValue,
														GParamSpec *inSpec)
{
	XfdashboardStageInterface			*self=XFDASHBOARD_STAGE_INTERFACE(inObject);

	switch(inPropID)
	{
		case PROP_MONITOR:
			xfdashboard_stage_interface_set_monitor(self, XFDASHBOARD_WINDOW_TRACKER_MONITOR(g_value_get_object(inValue)));
			break;

		// TODO: case PROP_BACKGROUND_IMAGE_TYPE:
			// TODO: xfdashboard_stage_interface_set_background_image_type(self, g_value_get_enum(inValue));
			// TODO: break;

		// TODO: case PROP_BACKGROUND_COLOR:
			// TODO: xfdashboard_stage_interface_set_background_color(self, clutter_value_get_color(inValue));
			// TODO: break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_stage_interface_get_property(GObject *inObject,
														guint inPropID,
														GValue *outValue,
														GParamSpec *inSpec)
{
	XfdashboardStageInterface			*self=XFDASHBOARD_STAGE_INTERFACE(inObject);
	XfdashboardStageInterfacePrivate	*priv=self->priv;

	switch(inPropID)
	{
		case PROP_MONITOR:
			g_value_set_object(outValue, priv->monitor);
			break;

		// TODO: case PROP_BACKGROUND_IMAGE_TYPE:
			// TODO: g_value_set_enum(outValue, priv->backgroundType);
			// TODO: break;

		// TODO: case PROP_BACKGROUND_COLOR:
			// TODO: clutter_value_set_color(outValue, priv->backgroundColor);
			// TODO: break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Class initialization
 * Override functions in parent classes and define properties
 * and signals
 */
static void xfdashboard_stage_interface_class_init(XfdashboardStageInterfaceClass *klass)
{
	XfdashboardActorClass			*actorClass=XFDASHBOARD_ACTOR_CLASS(klass);
	GObjectClass					*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	actorClass->get_preferred_width=_xfdashboard_stage_interface_get_preferred_width;
	actorClass->get_preferred_height=_xfdashboard_stage_interface_get_preferred_height;

	gobjectClass->dispose=_xfdashboard_stage_interface_dispose;
	gobjectClass->set_property=_xfdashboard_stage_interface_set_property;
	gobjectClass->get_property=_xfdashboard_stage_interface_get_property;

	/* Define properties */
	/**
	 * XfdashboardStageInterface:monitor:
	 *
	 * The #XfdashboardWindowTrackerMonitor this stage interface handles and is
	 * placed on.
	 */
	XfdashboardStageInterfaceProperties[PROP_MONITOR]=
		g_param_spec_object("monitor",
							"Monitor",
							"The monitor where this stage interface is connected to",
							XFDASHBOARD_TYPE_WINDOW_TRACKER_MONITOR,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	// TODO: XfdashboardStageInterfaceProperties[PROP_BACKGROUND_IMAGE_TYPE]=
		// TODO: g_param_spec_enum("background-image-type",
							// TODO: "Background image type",
							// TODO: "Background image type",
							// TODO: XFDASHBOARD_TYPE_STAGE_BACKGROUND_IMAGE_TYPE,
							// TODO: XFDASHBOARD_STAGE_BACKGROUND_IMAGE_TYPE_NONE,
							// TODO: G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	// TODO: XfdashboardStageInterfaceProperties[PROP_BACKGROUND_COLOR]=
		// TODO: clutter_param_spec_color("background-color",
									// TODO: "Background color",
									// TODO: "Color of stage's background",
									// TODO: NULL,
									// TODO: G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardStageInterfaceProperties);

	/* Define stylable properties */
	// TODO: xfdashboard_actor_install_stylable_property(actorClass, XfdashboardStageInterfaceProperties[PROP_BACKGROUND_IMAGE_TYPE]);
	// TODO: xfdashboard_actor_install_stylable_property(actorClass, XfdashboardStageInterfaceProperties[PROP_BACKGROUND_COLOR]);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_stage_interface_init(XfdashboardStageInterface *self)
{
	XfdashboardStageInterfacePrivate	*priv;

	priv=self->priv=xfdashboard_stage_interface_get_instance_private(self);

	/* Set default values */
	priv->monitor=NULL;
	priv->geometryChangedID=0;
	priv->primaryChangedID=0;
	// TODO: priv->backgroundType=XFDASHBOARD_STAGE_BACKGROUND_IMAGE_TYPE_NONE;
	// TODO: priv->backgroundColor=NULL;
	priv->bindingBackgroundImageType=NULL;
	priv->bindingBackgroundColor=NULL;

	/* Connect to notification when property "parent" of widget has changed to
	 * update this actor for new parent.
	 */
	g_signal_connect(self, "notify::parent", G_CALLBACK(_xfdashboard_stage_interface_on_parent_changed), NULL);
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_stage_interface_new:
 *
 * Creates a new stage interface widget.
 *
 * Returns: (transfer full): A newly #XfdashboardStageInterface
 */
GtkWidget* xfdashboard_stage_interface_new(void)
{
	return(GTK_WIDGET(g_object_new(XFDASHBOARD_TYPE_STAGE_INTERFACE, NULL)));
}

/**
 * xfdashboard_stage_interface_get_monitor:
 * @self: A #XfdashboardStageInterface
 *
 * Gets the monitor of type #XfdashboardWindowTrackerMonitor the widget at @self
 * handles and is placed on.
 *
 * Returns: (nullable) (transfer none): The #XfdashboardWindowTrackerMonitor
 */
XfdashboardWindowTrackerMonitor* xfdashboard_stage_interface_get_monitor(XfdashboardStageInterface *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_STAGE_INTERFACE(self), NULL);

	return(self->priv->monitor);
}

/**
 * xfdashboard_stage_interface_set_monitor:
 * @self: A #XfdashboardStageInterface
 * @inMonitor: A #XfdashboardWindowTrackerMonitor
 *
 * Sets the monitor to handle at @self to @inMonitor and places the widget on
 * this monitor.
 */
void xfdashboard_stage_interface_set_monitor(XfdashboardStageInterface *self, XfdashboardWindowTrackerMonitor *inMonitor)
{
	XfdashboardStageInterfacePrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_STAGE_INTERFACE(self));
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
															G_CALLBACK(_xfdashboard_stage_interface_on_geometry_changed),
															self);
		priv->primaryChangedID=g_signal_connect_swapped(priv->monitor,
															"primary-changed",
															G_CALLBACK(_xfdashboard_stage_interface_on_primary_changed),
															self);

		/* Resize actor to new monitor */
		_xfdashboard_stage_interface_on_geometry_changed(self, priv->monitor);

		/* Update actor from primary state */
		_xfdashboard_stage_interface_on_primary_changed(self, priv->monitor);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardStageInterfaceProperties[PROP_MONITOR]);
	}
}

// TODO: /* Get/set background type */
// TODO: XfdashboardStageBackgroundImageType xfdashboard_stage_interface_get_background_image_type(XfdashboardStageInterface *self)
// TODO: {
	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_STAGE_INTERFACE(self), XFDASHBOARD_STAGE_BACKGROUND_IMAGE_TYPE_NONE);

	// TODO: return(self->priv->backgroundType);
// TODO: }

// TODO: void xfdashboard_stage_interface_set_background_image_type(XfdashboardStageInterface *self, XfdashboardStageBackgroundImageType inType)
// TODO: {
	// TODO: XfdashboardStageInterfacePrivate	*priv;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_STAGE_INTERFACE(self));
	// TODO: g_return_if_fail(inType<=XFDASHBOARD_STAGE_BACKGROUND_IMAGE_TYPE_DESKTOP);

	// TODO: priv=self->priv;

	// TODO: /* Set value if changed */
	// TODO: if(priv->backgroundType!=inType)
	// TODO: {
		// TODO: /* Set value */
		// TODO: priv->backgroundType=inType;

		// TODO: /* Notify about property change */
		// TODO: g_object_notify_by_pspec(G_OBJECT(self), XfdashboardStageInterfaceProperties[PROP_BACKGROUND_IMAGE_TYPE]);
	// TODO: }
// TODO: }

// TODO: /* Get/set background color */
// TODO: ClutterColor* xfdashboard_stage_interface_get_background_color(XfdashboardStageInterface *self)
// TODO: {
	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_STAGE_INTERFACE(self), NULL);

	// TODO: return(self->priv->backgroundColor);
// TODO: }

// TODO: void xfdashboard_stage_interface_set_background_color(XfdashboardStageInterface *self, const ClutterColor *inColor)
// TODO: {
	// TODO: XfdashboardStageInterfacePrivate	*priv;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_STAGE_INTERFACE(self));

	// TODO: priv=self->priv;


	// TODO: /* Set value if changed */
	// TODO: if((priv->backgroundColor && !inColor) ||
		// TODO: (!priv->backgroundColor && inColor) ||
		// TODO: (inColor && clutter_color_equal(inColor, priv->backgroundColor)==FALSE))
	// TODO: {
		// TODO: /* Set value */
		// TODO: if(priv->backgroundColor)
		// TODO: {
			// TODO: clutter_color_free(priv->backgroundColor);
			// TODO: priv->backgroundColor=NULL;
		// TODO: }

		// TODO: if(inColor) priv->backgroundColor=clutter_color_copy(inColor);

		// TODO: /* Notify about property change */
		// TODO: g_object_notify_by_pspec(G_OBJECT(self), XfdashboardStageInterfaceProperties[PROP_BACKGROUND_COLOR]);
	// TODO: }
// TODO: }
