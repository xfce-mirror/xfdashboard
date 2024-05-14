/*
 * actor: Abstract base actor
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
 * SECTION:actor
 * @short_description: The base widget class for all other widgets
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardActor is an abstract basic GTK+ widget class, providing an API
 * which is as much as possible similar to the API of Clutter which should allow
 * an easier migration to GTK4. It also provides API functions not available in
 * GTK4 (not in this way at least).

 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/actor.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/core.h>
// TODO: #include <libxfdashboard/focusable.h>
#include <libxfdashboard/stylable.h>
#include <libxfdashboard/utils.h>
#include <libxfdashboard/debug.h>
#include <math.h>


/* Define this class in GObject system */
// TODO: static void _xfdashboard_actor_focusable_iface_init(XfdashboardFocusableInterface *iface);
static void _xfdashboard_actor_stylable_iface_init(XfdashboardStylableInterface *iface);

struct _XfdashboardActorPrivate
{
	/* Properties related */
	GtkSizeRequestMode				requestMode;
};

G_DEFINE_TYPE_WITH_CODE(XfdashboardActor,
						xfdashboard_actor,
						GTK_TYPE_WIDGET,
						G_ADD_PRIVATE(XfdashboardActor)
						// TODO: G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_FOCUSABLE, _xfdashboard_actor_focusable_iface_init)
						G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_STYLABLE, _xfdashboard_actor_stylable_iface_init))

/* Properties */
enum
{
	PROP_0,

	PROP_REQUEST_MODE,

	PROP_X_ALIGN,
	PROP_Y_ALIGN,

	PROP_X_EXPAND,
	PROP_Y_EXPAND,

	/* Overriden properties of interface: XfdashboardStylable */
	PROP_STYLE_CLASSES,
	PROP_STYLE_PSEUDO_CLASSES,

	PROP_LAST
};

static GParamSpec* XfdashboardActorProperties[PROP_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

#define XFDASHBOARD_ACTOR_WARN_NOT_IMPLEMENTED(self, vfunc)           \
	g_warning("Object of type %s does not implement required virtual function XfdashboardActor::%s", \
				G_OBJECT_TYPE_NAME(self), \
				vfunc);

/* The default implementation to determine minimum and natural widths */
static void _xfdashboard_actor_get_preferred_width(XfdashboardActor *self,
													gint inForHeight,
													gint *outMinWidth,
													gint *outNaturalWidth)
{
	GtkWidgetClass				*widgetClass;
	gint						minimum;
	gint						natural;
	gint						minimumBaseline;
	gint						naturalBaseline;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(inForHeight>=-1);

	minimum=0;
	natural=0;
	minimumBaseline=-1;
	naturalBaseline=-1;

	/* Get parent class to use its virtual functions */
	widgetClass=GTK_WIDGET_CLASS(xfdashboard_actor_parent_class);

	/* Call measure function of GtkWidget to get minimum and natural sizes */
	if(widgetClass->measure)
	{
		widgetClass->measure(GTK_WIDGET(self),
								GTK_ORIENTATION_HORIZONTAL,
								inForHeight,
								&minimum,
								&natural,
								&minimumBaseline,
								&naturalBaseline);
	}

	/* Set minimum and natural sizes */
	if(outMinWidth) *outMinWidth=minimum;
	if(outNaturalWidth) *outNaturalWidth=natural;
}

/* The default implementation to determine minimum and natural heights */
static void _xfdashboard_actor_get_preferred_height(XfdashboardActor *self,
													gint inForWidth,
													gint *outMinHeight,
													gint *outNaturalHeight)
{
	GtkWidgetClass				*widgetClass;
	gint						minimum;
	gint						natural;
	gint						minimumBaseline;
	gint						naturalBaseline;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(inForWidth>=-1);

	minimum=0;
	natural=0;
	minimumBaseline=-1;
	naturalBaseline=-1;

	/* Get parent class to use its virtual functions */
	widgetClass=GTK_WIDGET_CLASS(xfdashboard_actor_parent_class);

	/* Call measure function of GtkWidget to get minimum and natural sizes */
	if(widgetClass->measure)
	{
		widgetClass->measure(GTK_WIDGET(self),
								GTK_ORIENTATION_VERTICAL,
								inForWidth,
								&minimum,
								&natural,
								&minimumBaseline,
								&naturalBaseline);
	}

	/* Set minimum and natural sizes */
	if(outMinHeight) *outMinHeight=minimum;
	if(outNaturalHeight) *outNaturalHeight=natural;
}

/* Implementation of virtual function "get_request_mode" */
static GtkSizeRequestMode _xfdashboard_actor_get_request_mode(GtkWidget *inWidget)
{
	XfdashboardActor			*self;

	g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(inWidget), GTK_SIZE_REQUEST_HEIGHT_FOR_WIDTH);

	self=XFDASHBOARD_ACTOR(inWidget);

	/* Return request mode set at actor */
	return(self->priv->requestMode);
}


/* IMPLEMENTATION: Interface XfdashboardFocusable */

// TODO: /* Check if actor can get focus */
// TODO: static gboolean _xfdashboard_actor_focusable_can_focus(XfdashboardFocusable *inFocusable)
// TODO: {
	// TODO: XfdashboardActor			*self;
	// TODO: XfdashboardActorPrivate		*priv;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), FALSE);
	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(inFocusable), FALSE);

	// TODO: self=XFDASHBOARD_ACTOR(inFocusable);
	// TODO: priv=self->priv;

	// TODO: /* This actor can only be focused if it is mapped, visible and reactive */
	// TODO: if(priv->canFocus &&
		// TODO: clutter_actor_is_mapped(CLUTTER_ACTOR(self)) &&
		// TODO: clutter_actor_is_visible(CLUTTER_ACTOR(self)) &&
		// TODO: clutter_actor_get_reactive(CLUTTER_ACTOR(self)))
	// TODO: {
		// TODO: return(TRUE);
	// TODO: }

	// TODO: /* If we get here this actor does not fulfill the requirements to get focus */
	// TODO: return(FALSE);
// TODO: }

// TODO: /* Interface initialization
 // TODO: * Set up default functions
 // TODO: */
// TODO: static void _xfdashboard_actor_focusable_iface_init(XfdashboardFocusableInterface *iface)
// TODO: {
	// TODO: iface->can_focus=_xfdashboard_actor_focusable_can_focus;
// TODO: }


/* IMPLEMENTATION: Interface XfdashboardStylable */

/* Interface initialization
 * Set up default functions
 */
static void _xfdashboard_actor_stylable_iface_init(XfdashboardStylableInterface *iface)
{
}


/* IMPLEMENTATION: GtkWidget */

/* Implementation of virtual function "measure" which is called only if widget
 * does not use any layout manager.
 */
static void _xfdashboard_actor_measure(GtkWidget *inWidget,
										GtkOrientation inOrientation,
										gint inForSize,
										gint *outMinimumSize,
										gint *outNaturalSize,
										gint *outMinimumBaseline,
										gint *outNaturalBaseline)
{
	XfdashboardActor			*self;
	XfdashboardActorClass		*klass;
	GtkWidgetClass				*widgetClass;
	gint						minimum;
	gint						natural;
	gint						minimumBaseline;
	gint						naturalBaseline;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(inWidget));
	g_return_if_fail(inForSize>=-1);

	self=XFDASHBOARD_ACTOR(inWidget);
	klass=XFDASHBOARD_ACTOR_GET_CLASS(self);
	minimum=0;
	natural=0;
	minimumBaseline=-1;
	naturalBaseline=-1;

	/* Depending on orientation call get_preferred_width or get_preferred_height
	 * to retrieve the minimum and natural sizes of opposite site for requested
	 * size in given orientation.
	 */
	if(inOrientation==GTK_ORIENTATION_HORIZONTAL && klass->get_preferred_height)
	{
		klass->get_preferred_height(self, inForSize, &minimum, &natural);
	}
		else if(inOrientation==GTK_ORIENTATION_VERTICAL && klass->get_preferred_width)
		{
			klass->get_preferred_width(self, inForSize, &minimum, &natural);
		}
		else
		{
			/* Get parent class to use its virtual functions because this class
			 * does not provide get_preferred_width and get_preferred_height
			 * virtual function.
			 */
			widgetClass=GTK_WIDGET_CLASS(xfdashboard_actor_parent_class);

			/* Call measure function of GtkWidget to get minimum and natural sizes */
			widgetClass->measure(inWidget,
									inOrientation,
									inForSize,
									&minimum,
									&natural,
									&minimumBaseline,
									&naturalBaseline);
		}

	/* Set minimum and natural sizes */
	if(outMinimumSize) *outMinimumSize=minimum;
	if(outNaturalSize) *outNaturalSize=natural;
	if(outMinimumBaseline) *outMinimumBaseline=minimumBaseline;
	if(outNaturalBaseline) *outNaturalBaseline=naturalBaseline;

}

/* Allocate position and size of children which is called only if widget does
 * not use any layout manager.
 */
static void _xfdashboard_actor_size_allocate(GtkWidget *inWidget,
												gint inWidth,
												gint inHeight,
												gint inBaseline)
{
	GtkWidget							*child;
	GtkAllocation						childAllocation;
	GtkRequisition						childMinSize, childNaturalSize;
	gint								baseline;
	graphene_rect_t						childBounds;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(inWidget));
	g_return_if_fail(inWidth>=0);
	g_return_if_fail(inHeight>=0);
	g_return_if_fail(inBaseline>=-1);

	/* Iterate through children and set their allocation */
	for(child=gtk_widget_get_first_child(inWidget); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Skip hidden widgets */
		if(!gtk_widget_get_visible(child)) continue;

		/* Get position from allocation and the preferred size */
		if(!gtk_widget_compute_bounds(child, inWidget, &childBounds))
		{
			graphene_rect_init(&childBounds, 0, 0, gtk_widget_get_width(child), gtk_widget_get_height(child));
		}

		gtk_widget_get_preferred_size(child, &childMinSize, &childNaturalSize);

		/* GTK+4 ensures a minimum allocation of 0x0. So if we get such
		 * an allocation from the child we interpret this that the child
		 * has no allocation at all and we use the preferred minimum
		 * size of child we have got by gtk_widget_get_preferred_size().
		 */
		if(childBounds.size.width<=0 && childBounds.size.height<=0)
		{
			childBounds.size.width=MIN(childNaturalSize.width, inWidth-childBounds.origin.x);
			childBounds.size.width=MAX(childBounds.size.width, childMinSize.width);
			childBounds.size.width=MAX(childBounds.size.width, 0);

			childBounds.size.height=MIN(childNaturalSize.height, inHeight-childBounds.origin.y);
			childBounds.size.height=MAX(childBounds.size.height, childMinSize.height);
			childBounds.size.height=MAX(childBounds.size.height, 0);
		}

		/* Respect expand flags */
		if(gtk_widget_compute_expand(child, GTK_ORIENTATION_HORIZONTAL))
		{
			childBounds.size.width=inWidth-childBounds.origin.x;
		}

		if(gtk_widget_compute_expand(child, GTK_ORIENTATION_VERTICAL))
		{
			childBounds.size.height=inHeight-childBounds.origin.y;
		}

		/* Apply child's (maybe new) allocation */
		baseline=gtk_widget_get_baseline(child);

		childAllocation.x=childBounds.origin.x;
		childAllocation.y=childBounds.origin.y;
		childAllocation.width=childBounds.size.width;
		childAllocation.height=childBounds.size.height;

		gtk_widget_size_allocate(child, &childAllocation, baseline);
	}
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_actor_dispose(GObject *inObject)
{
	XfdashboardActor			*self=XFDASHBOARD_ACTOR(inObject);
	XfdashboardActorPrivate		*priv=self->priv;
	GtkWidget					*child;

	/* Release allocated variables */

	/* Remove all children added to this actor */
	xfdashboard_actor_remove_all_children(self);

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_actor_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_actor_set_property(GObject *inObject,
											guint inPropID,
											const GValue *inValue,
											GParamSpec *inSpec)
{
	XfdashboardActor			*self=XFDASHBOARD_ACTOR(inObject);

	switch(inPropID)
	{
		case PROP_REQUEST_MODE:
			xfdashboard_actor_set_request_mode(self, g_value_get_enum(inValue));
			break;

		case PROP_X_ALIGN:
			gtk_widget_set_halign(GTK_WIDGET(self), g_value_get_enum(inValue));
			break;

		case PROP_Y_ALIGN:
			gtk_widget_set_valign(GTK_WIDGET(self), g_value_get_enum(inValue));
			break;

		case PROP_X_EXPAND:
			gtk_widget_set_hexpand(GTK_WIDGET(self), g_value_get_boolean(inValue));
			break;

		case PROP_Y_EXPAND:
			gtk_widget_set_vexpand(GTK_WIDGET(self), g_value_get_boolean(inValue));
			break;

		case PROP_STYLE_CLASSES:
			xfdashboard_stylable_set_classes(XFDASHBOARD_STYLABLE(self),
												g_value_get_string(inValue));
			break;

		case PROP_STYLE_PSEUDO_CLASSES:
			xfdashboard_stylable_set_pseudo_classes(XFDASHBOARD_STYLABLE(self),
													g_value_get_string(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_actor_get_property(GObject *inObject,
											guint inPropID,
											GValue *outValue,
											GParamSpec *inSpec)
{
	XfdashboardActor			*self=XFDASHBOARD_ACTOR(inObject);
	XfdashboardActorPrivate		*priv=self->priv;

	switch(inPropID)
	{
		case PROP_REQUEST_MODE:
			g_value_set_enum(outValue, priv->requestMode);
			break;

		case PROP_X_ALIGN:
			g_value_set_enum(outValue, gtk_widget_get_halign(GTK_WIDGET(self)));
			break;

		case PROP_Y_ALIGN:
			g_value_set_enum(outValue, gtk_widget_get_valign(GTK_WIDGET(self)));
			break;

		case PROP_X_EXPAND:
			g_value_set_boolean(outValue, gtk_widget_get_hexpand(GTK_WIDGET(self)));
			break;

		case PROP_Y_EXPAND:
			g_value_set_boolean(outValue, gtk_widget_get_vexpand(GTK_WIDGET(self)));
			break;

		case PROP_STYLE_CLASSES:
			g_value_set_string(outValue, xfdashboard_stylable_get_classes(XFDASHBOARD_STYLABLE(inObject)));
			break;

		case PROP_STYLE_PSEUDO_CLASSES:
			g_value_set_string(outValue, xfdashboard_stylable_get_pseudo_classes(XFDASHBOARD_STYLABLE(inObject)));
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
void xfdashboard_actor_class_init(XfdashboardActorClass *klass)
{
	GtkWidgetClass					*widgetClass=GTK_WIDGET_CLASS(klass);
	GObjectClass					*gobjectClass=G_OBJECT_CLASS(klass);
	XfdashboardStylableInterface	*stylableIface;

	/* Get interface class of XfdashboardStylable */
	stylableIface=g_type_default_interface_ref(XFDASHBOARD_TYPE_STYLABLE);

	/* Override functions */
	klass->get_preferred_width=_xfdashboard_actor_get_preferred_width;
	klass->get_preferred_height=_xfdashboard_actor_get_preferred_height;

	widgetClass->get_request_mode=_xfdashboard_actor_get_request_mode;
	widgetClass->measure=_xfdashboard_actor_measure;
	widgetClass->size_allocate=_xfdashboard_actor_size_allocate;

	gobjectClass->dispose=_xfdashboard_actor_dispose;
	gobjectClass->set_property=_xfdashboard_actor_set_property;
	gobjectClass->get_property=_xfdashboard_actor_get_property;

	/* Define properties */
	/**
	 * XfdashboardActor:request-mode:
	 *
	 * Request mode for the #XfdashboardActor. The request mode determines the
	 * type of geometry management used by the actor, either height for width
	 * (the default) or width for height.
	 */
	XfdashboardActorProperties[PROP_REQUEST_MODE]=
		g_param_spec_enum("request-mode",
							"Request Mode",
							"The actor’s request mode",
							GTK_TYPE_SIZE_REQUEST_MODE,
							GTK_SIZE_REQUEST_HEIGHT_FOR_WIDTH,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardActor:x-align:
	 *
	 * How to distribute horizontal space if widget gets extra space, see
	 * #GtkAlign. This property is just an alias for #GtkWidget:halign.
	 */
	XfdashboardActorProperties[PROP_X_ALIGN]=
		g_param_spec_override("x-align",
								g_object_class_find_property(gobjectClass, "halign"));

	/**
	 * XfdashboardActor:y-align:
	 *
	 * How to distribute vertical space if widget gets extra space, see
	 * #GtkAlign. This property is just an alias for #GtkWidget:valign.
	 */
	XfdashboardActorProperties[PROP_Y_ALIGN]=
		g_param_spec_override("y-align",
								g_object_class_find_property(gobjectClass, "valign"));

	/**
	 * XfdashboardActor:x-expand:
	 *
	 * Whether to expand horizontally. This property is just an alias for
	 * #GtkWidget:hexpand.
	 */
	XfdashboardActorProperties[PROP_X_EXPAND]=
		g_param_spec_override("x-expand",
								g_object_class_find_property(gobjectClass, "hexpand"));

	/**
	 * XfdashboardActor:y-expand:
	 *
	 * Whether to expand vertically. This property is just an alias for
	 * #GtkWidget:vexpand.
	 */
	XfdashboardActorProperties[PROP_Y_EXPAND]=
		g_param_spec_override("y-expand",
								g_object_class_find_property(gobjectClass, "vexpand"));

	/**
	 * XfdashboardActor:style-classes:
	 *
	 * A string containing the CSS classes set at this actor. If this actor has
	 * multiple classes set, each class is seperated with a dot. Only the first
	 * class is not prefixed by a dot.
	 */
	XfdashboardActorProperties[PROP_STYLE_CLASSES]=
		g_param_spec_override("style-classes",
								g_object_interface_find_property(stylableIface, "style-classes"));

	/**
	 * XfdashboardActor:style-pseudo-classes:
	 *
	 * A string containing the CSS pseudo classes set at this actor. If this
	 * actor has multiple pseudo classes set, each pseudo class is seperated
	 * with a colon. Only the first pseudo class is not prefixed by a colon.
	 */
	XfdashboardActorProperties[PROP_STYLE_PSEUDO_CLASSES]=
		g_param_spec_override("style-pseudo-classes",
								g_object_interface_find_property(stylableIface, "style-pseudo-classes"));

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardActorProperties);

	/* Define stylable properties */
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardActorProperties[PROP_X_ALIGN]);
	xfdashboard_stylable_install_property_by_name(gobjectClass, "halign");

	xfdashboard_stylable_install_property(gobjectClass, XfdashboardActorProperties[PROP_Y_ALIGN]);
	xfdashboard_stylable_install_property_by_name(gobjectClass, "valign");

	xfdashboard_stylable_install_property(gobjectClass, XfdashboardActorProperties[PROP_X_EXPAND]);
	xfdashboard_stylable_install_property_by_name(gobjectClass, "hexpand");

	xfdashboard_stylable_install_property(gobjectClass, XfdashboardActorProperties[PROP_Y_EXPAND]);
	xfdashboard_stylable_install_property_by_name(gobjectClass, "vexpand");

	/* Release allocated resources */
	g_type_default_interface_unref(stylableIface);
}

/* Object initialization
 * Create private structure and set up default values
 */
void xfdashboard_actor_init(XfdashboardActor *self)
{
	XfdashboardActorPrivate		*priv;

	priv=self->priv=xfdashboard_actor_get_instance_private(self);

	/* Set up default values */
	priv->requestMode=GTK_SIZE_REQUEST_HEIGHT_FOR_WIDTH;
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_actor_new:
 *
 * Creates a new base actor widget.
 *
 * Returns: (transfer full) a newly #XfdashboardButton
 */
GtkWidget* xfdashboard_actor_new(void)
{
	return(GTK_WIDGET(g_object_new(XFDASHBOARD_TYPE_ACTOR, NULL)));
}

/**
 * xfdashboard_actor_get_stage:
 * @self: A #XfdashboardActor
 *
 * Determine the stage of type #XfdashboardStage the actor at @self belongs to.
 * If the stage cannot be determined, %NULL is returned.
 *
 * Returns: (nullable) (transfer none): The #XfdashboardStage or %NULL
 */
XfdashboardStage* xfdashboard_actor_get_stage(XfdashboardActor *self)
{
	GtkWidget					*parent;

	g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(self), NULL);

	/* Iterate through all parent widget and return the first one matching
	 * the type of a stage.
	 */
	parent=gtk_widget_get_parent(GTK_WIDGET(self));
	while(parent)
	{
		/* Check if currently iterated parent widget is a stage and return it
		 * if it matches.
		 */
		if(XFDASHBOARD_IS_STAGE(parent)) return(XFDASHBOARD_STAGE(parent));

		/* The currently iterated parent widget is not a stage, so check next
		 * parent widget.
		 */
		parent=gtk_widget_get_parent(parent);
	}

	/* If we get here, we did not find any stage, so return NULL */
	return(NULL);
}

/**
 * xfdashboard_actor_get_request_mode:
 * @widget: a `GtkWidget` instance
 *
 * Gets whether the widget prefers a height-for-width layout
 * or a width-for-height layout.
 *
 * Single-child widgets generally propagate the preference of
 * their child, more complex widgets need to request something
 * either in context of their children or in context of their
 * allocation capabilities.
 *
 * Returns: The `GtkSizeRequestMode` preferred by @widget.
 */

GtkSizeRequestMode xfdashboard_actor_get_request_mode(XfdashboardActor *self)
{
	XfdashboardActorPrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(self), GTK_SIZE_REQUEST_HEIGHT_FOR_WIDTH);

	priv=self->priv;

	/* Return request mode of this actor */
	return(priv->requestMode);
}

/**
 * xfdashboard_actor_set_request_mode:
 * @self: A #XfdashboardActor
 * @inRequestMode: The #GtkSizeRequestMode with the request mode to set
 *
 * Sets the request mode to @inRequestMode at actor at @self which controls
 * if a height-for-width or a width-for-height layout is preferred.
 */
void xfdashboard_actor_set_request_mode(XfdashboardActor *self, GtkSizeRequestMode inRequestMode)
{
	XfdashboardActorPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(inRequestMode>=GTK_SIZE_REQUEST_HEIGHT_FOR_WIDTH && inRequestMode<=GTK_SIZE_REQUEST_CONSTANT_SIZE);

	priv=self->priv;

	/* Set value if changed */
	if(priv->requestMode!=inRequestMode)
	{
		/* Set new value */
		priv->requestMode=inRequestMode;

		/* Force relayout of this actor */
		gtk_widget_queue_resize(GTK_WIDGET(self));
	}
}

/**
 * xfdashboard_actor_add_child:
 * @self: A #XfdashboardActor
 * @inChild: The child of type #GtkWidget to add
 *
 * Adds @inChild to the children of actor at @self.
 */
void xfdashboard_actor_add_child(XfdashboardActor *self, GtkWidget *inChild)
{
	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(GTK_IS_WIDGET(inChild));

	/* Add child to end of list of children */
	gtk_widget_insert_before(inChild, GTK_WIDGET(self), NULL);
}

/**
 * xfdashboard_actor_remove_child:
 * @self: A #XfdashboardActor
 * @inChild: The child of type #GtkWidget to add
 *
 * Removes @inChild from actor at @self.
 *
 * It decreases the reference on the widget at @inChild and if it reaches zero,
 * the widget will be destroyed. If the widget should be kept, a reference must
 * be taken with g_object_ref() before calling this function to avoid its
 * destruction.
 */
void xfdashboard_actor_remove_child(XfdashboardActor *self, GtkWidget *inChild)
{
	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(GTK_IS_WIDGET(inChild));

	/* Only remove the child if this actor is its parent */
	if(gtk_widget_get_parent(inChild)!=GTK_WIDGET(self)) return;

	/* Unparent the child as this actor is still its parent */
	gtk_widget_unparent(inChild);
}

/**
 * xfdashboard_actor_remove_all_children:
 * @self: A #XfdashboardActor
 *
 * Removes all children from actor at @self.
 *
 * It decreases the reference on each widget removed and if it any reaches zero,
 * that widget will be destroyed. If any widget should be kept, a reference must
 * be taken with g_object_ref() before calling this function to avoid its
 * destruction.
 */
void xfdashboard_actor_remove_all_children(XfdashboardActor *self)
{
	GtkWidget					*child;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));

	/* Unparent all children of this actor */
	while((child=gtk_widget_get_first_child(GTK_WIDGET(self))))
	{
		gtk_widget_unparent(child);
	}
}

/**
 * xfdashboard_actor_get_preferred_width:
 * @self: A #XfdashboardActor
 * @inForHeight: The height to determine the width for or -1 if size is unknown
 * @outMinWidth: (out) (optional): Location to store the minimum width
 * @outNaturalWidth: (out) (optional): Location to store the natural width
 * 
 * Determines the minimum and natural width of actor at @self for the requested
 * height at @inForHeight. If the height is unknown, -1 can be passed.
 *
 * The determined minimum width is stored at @outMinWidth and the natural width
 * is stored at @outNaturalWidth.
 */
void xfdashboard_actor_get_preferred_width(XfdashboardActor *self,
											gint inForHeight,
											gint *outMinWidth,
											gint *outNaturalWidth)
{
	XfdashboardActorClass		*klass;
	gint						minimum;
	gint						natural;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(inForHeight>=-1);

	klass=XFDASHBOARD_ACTOR_GET_CLASS(self);
	minimum=0;
	natural=0;

	/* Call virtual function to get minimum and natural sizes */
	if(klass->get_preferred_width)
	{
		klass->get_preferred_width(self, inForHeight, &minimum, &natural);
	}
		else
		{
			/* Warn as the virtual function was not overridden */
			XFDASHBOARD_ACTOR_WARN_NOT_IMPLEMENTED(self, "get_preferred_width");
		}

	/* Set minimum and natural sizes */
	if(outMinWidth) *outMinWidth=minimum;
	if(outNaturalWidth) *outNaturalWidth=natural;
}

/**
 * xfdashboard_actor_get_preferred_height:
 * @self: A #XfdashboardActor
 * @inForWidth: The width to determine the width for or -1 if size is unknown
 * @outMinHeight: (out) (optional): Location to store the minimum height
 * @outNaturalHeight: (out) (optional): Location to store the natural height
 * 
 * Determines the minimum and natural height of actor at @self for the requested
 * width at @inForWidth. If the width is unknown, -1 can be passed.
 *
 * The determined minimum height is stored at @outMinHeight and the natural
 * height is stored at @outNaturalHeight.
 */
void xfdashboard_actor_get_preferred_height(XfdashboardActor *self,
											gint inForWidth,
											gint *outMinHeight,
											gint *outNaturalHeight)
{
	XfdashboardActorClass		*klass;
	gint						minimum;
	gint						natural;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(inForWidth>=-1);

	klass=XFDASHBOARD_ACTOR_GET_CLASS(self);
	minimum=0;
	natural=0;

	/* Call virtual function to get minimum and natural sizes */
	if(klass->get_preferred_height)
	{
		klass->get_preferred_height(self, inForWidth, &minimum, &natural);
	}
		else
		{
			/* Warn as the virtual function was not overridden */
			XFDASHBOARD_ACTOR_WARN_NOT_IMPLEMENTED(self, "get_preferred_height");
		}

	/* Set minimum and natural sizes */
	if(outMinHeight) *outMinHeight=minimum;
	if(outNaturalHeight) *outNaturalHeight=natural;
}
