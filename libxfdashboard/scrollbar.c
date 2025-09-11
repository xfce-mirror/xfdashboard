/*
 * scrollbar: A scroll bar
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
 * SECTION:scrollbar
 * @short_description: A scroll bar
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardScrollbar is a widget for a horizontal or vertical scrollbar. It
 * contains a slider whose position and size represents the current value within
 * the range and the value range it covers.
 *
 * The scrollbar gets the .horizontal or .vertical class applied, depending on
 * the scrollbar's orientation. The slider gets the class .slider applied and
 * while dragging the slider the pseudo-class :dragged is set.
 */
 
#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/scrollbar.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/stylable.h>
#include <libxfdashboard/debug.h>


/* Define this class in GObject system */
struct _XfdashboardScrollbarPrivate
{
	/* Properties related */
	GtkOrientation				orientation;

	gfloat						value;
	gfloat						valueRange;
	gfloat						range;
	gfloat						pageSizeFraction;

	gint						spacing;
	gint						sliderWidth;

	/* Instance related */
	GtkWidget					*slider;

	gboolean					canDrag;
	gdouble						dragStartX;
	gdouble						dragStartY;
	gfloat						dragAlignment;
};

G_DEFINE_TYPE_WITH_PRIVATE(XfdashboardScrollbar,
							xfdashboard_scrollbar,
							XFDASHBOARD_TYPE_ACTOR)

/* Properties */
enum
{
	PROP_0,

	PROP_ORIENTATION,
	PROP_VALUE,
	PROP_RANGE,
	PROP_VALUE_RANGE,
	PROP_PAGE_SIZE_FRACTION,
	PROP_SPACING,
	PROP_SLIDER_WIDTH,

	PROP_LAST
};

static GParamSpec* XfdashboardScrollbarProperties[PROP_LAST]={ 0, };

/* Signals */
enum
{
	SIGNAL_VALUE_CHANGED,

	SIGNAL_LAST
};

static guint XfdashboardScrollbarSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Get value from coord */
static gfloat _xfdashboard_scrollbar_get_value_from_coord(XfdashboardScrollbar *self,
															gint inX,
															gint inY,
															gfloat inAlignment)
{
	XfdashboardScrollbarPrivate		*priv;
	gint							coord;
	gint							width;
	gint							value;

	g_return_val_if_fail(XFDASHBOARD_IS_SCROLLBAR(self), 0);
	g_return_val_if_fail(inAlignment>=0.0f && inAlignment<=1.0f, 0);

	priv=self->priv;
	value=0;

	/* Get coordinate for calculation depending on orientation and
	 * subtract spacing
	 */
	if(priv->orientation==GTK_ORIENTATION_HORIZONTAL)
	{
		coord=inX;
		width=gtk_widget_get_width(GTK_WIDGET(self));
	}
		else
		{
			coord=inY;
			width=gtk_widget_get_height(GTK_WIDGET(self));
		}

	coord-=priv->spacing;

	/* Calculate new value by coordinate and apply alignment */
	value=((gfloat)coord/(gfloat)width)*priv->range;
	value-=(priv->valueRange*inAlignment);

	/* Ensure value is within (selectable) range */
	value=MAX(0.0f, value);
	value=MIN(value, priv->range-priv->valueRange);

	/* Return calculated value */
	return(value);
}

/* Drag ends at scroll bar (will only be called if drag has begun) */
static void _xfdashboard_scrollbar_on_drag_end(XfdashboardScrollbar* self,
												gdouble inOffsetX,
												gdouble inOffsetY,
												gpointer inUserData)
{
	XfdashboardScrollbarPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_SCROLLBAR(self));

	priv=self->priv;

	/* Prevent further drag'n'drop updates as it ended now */
	priv->canDrag=FALSE;

	/* Remove style */
	xfdashboard_stylable_remove_pseudo_class(XFDASHBOARD_STYLABLE(priv->slider), "dragged");
}

/* Drag begun and was updated at scroll bar */
static void _xfdashboard_scrollbar_on_drag_update(XfdashboardScrollbar* self,
													gdouble inOffsetX,
													gdouble inOffsetY,
													gpointer inUserData)
{
	XfdashboardScrollbarPrivate		*priv;
	gdouble							widgetX, widgetY;
	gfloat							value;

	g_return_if_fail(XFDASHBOARD_IS_SCROLLBAR(self));

	priv=self->priv;

	/* Check if drag'n'drop was allowed by button press event handler */
	if(!priv->canDrag) return;

	/* Translate coordinate where drag update into value but respect alignment */
	widgetX=priv->dragStartX+inOffsetX;
	widgetY=priv->dragStartY+inOffsetY;

	value=_xfdashboard_scrollbar_get_value_from_coord(self, widgetX, widgetY, priv->dragAlignment);

	/* Set value from motion */
	xfdashboard_scrollbar_set_value(self, value);
}

/* Drag begins at scroll bar */
static void _xfdashboard_scrollbar_on_drag_begin(XfdashboardScrollbar* self,
													gdouble inStartX,
													gdouble inStartY,
													gpointer inUserData)
{
	XfdashboardScrollbarPrivate		*priv;
	gfloat							value;

	g_return_if_fail(XFDASHBOARD_IS_SCROLLBAR(self));

	priv=self->priv;

	/* Check if drag'n'drop was allowed by button press event handler */
	if(!priv->canDrag) return;

	/* Remember where drag begun */
	priv->dragStartX=inStartX;
	priv->dragStartY=inStartY;

	/* Translate coordinate where click into value */
	value=_xfdashboard_scrollbar_get_value_from_coord(self, inStartX, inStartY, 0.0f);

	/* Calculate alignment to keep slider to same distance to pointer while
	 * drag'n'drop of slider.
	 */
	priv->dragAlignment=(value-priv->value)/priv->valueRange;

	/* Add style */
	xfdashboard_stylable_add_pseudo_class(XFDASHBOARD_STYLABLE(priv->slider), "dragged");
}

/* Button press and release events started in scroll bar */
static void _xfdashboard_scrollbar_on_button_pressed(XfdashboardScrollbar *self,
														guint inNumberPress,
														gdouble inX,
														gdouble inY,
														gpointer inUserData)
{
	XfdashboardScrollbarPrivate		*priv;
	GtkGestureClick					*gesture;
	gfloat							value;

	g_return_if_fail(XFDASHBOARD_IS_SCROLLBAR(self));
	g_return_if_fail(GTK_IS_GESTURE_CLICK(inUserData));

	priv=self->priv;
	gesture=GTK_GESTURE_CLICK(inUserData);

	/* If user did not clicked into scroll bar with primary button or clicked
	 * more than once into scrollbar, do nothing.
	 */
	if(gtk_gesture_single_get_button(GTK_GESTURE_SINGLE(gesture))!=GDK_BUTTON_PRIMARY ||
		inNumberPress>1)
	{
		return;
	}

	/* Translate coordinate where click into value */
	value=_xfdashboard_scrollbar_get_value_from_coord(self, inX, inY, 0.0f);

	/* If value translated from coordinates is within the values covered by
	 * slider, just set new value.
	 */
	if(value<priv->value || value>=(priv->value+priv->valueRange))
	{
		/* Set new value */
		value=_xfdashboard_scrollbar_get_value_from_coord(self, inX, inY, 0.5f);
		xfdashboard_scrollbar_set_value(self, value);

		/* Prevent drag'n'drop until button was released */
		priv->canDrag=FALSE;
		return;
	}

	/* If we get here, drag'n'drop of slider is possible as event happened in
	 * slider.
	 */
	priv->canDrag=TRUE;
}

/* A scroll event occured in scroll bar (e.g. by mouse-wheel) */
static gboolean _xfdashboard_scrollbar_on_scroll_event(XfdashboardScrollbar *self,
														gdouble inDeltaX,
														gdouble inDeltaY,
														GtkEventControllerScroll *inEventController)
{
	XfdashboardScrollbarPrivate		*priv;
	GdkModifierType					state;
	gboolean						fineScrolling;
	GdkScrollUnit					unit;
	gdouble							delta;
	gdouble							value;

	g_return_val_if_fail(XFDASHBOARD_IS_SCROLLBAR(self), GDK_EVENT_STOP);
	g_return_val_if_fail(GTK_IS_EVENT_CONTROLLER(inEventController), GDK_EVENT_STOP);

	priv=self->priv;
	fineScrolling=FALSE;

	/* Check if fine scrolling by pressing the SHIFT key is requested */
	state=gtk_event_controller_get_current_event_state(GTK_EVENT_CONTROLLER(inEventController));
	if(state & GDK_SHIFT_MASK) fineScrolling=TRUE;

	/* Get scroll unit */
	unit=gtk_event_controller_scroll_get_unit(inEventController);

	/* Depending on orientation get the delta to handle */
	if(priv->orientation==GTK_ORIENTATION_HORIZONTAL) delta=inDeltaX;
		else delta=inDeltaY;

	/* If delta is not zero, update this scrollbar by delta */
	if(delta!=0.0f)
	{
		/* Get current value of scrollbar */
		value=priv->value;

		/* Adjust value of scrollbar by delta depending on unit */
		if(unit==GDK_SCROLL_UNIT_WHEEL)
		{
			if(fineScrolling) value+=delta*(priv->valueRange*MIN(0.1f, priv->pageSizeFraction));
				else value+=delta*(priv->valueRange*priv->pageSizeFraction);
		}
			else
			{
				value+=delta;
			}

		value=MAX(value, 0.0f);

		/* Set new value at scrollbar */
		xfdashboard_scrollbar_set_value(self, value);
	}

	return(GDK_EVENT_STOP);
}


/* IMPLEMENTATION: XfdashboardActor */

/* Allocate position and size of actor and its children */
static void _xfdashboard_scrollbar_allocate(XfdashboardActor *inActor,
											const GtkAllocation *inAllocation,
											gint inBaseline)
{
	XfdashboardScrollbar			*self;
	XfdashboardScrollbarPrivate		*priv;
	gfloat							valueRange;
	gint							barSize;
	GtkAllocation					barAllocation;
	gint							sliderAllocationWidth, sliderAllocationHeight;

	g_return_if_fail(XFDASHBOARD_IS_SCROLLBAR(inActor));
	g_return_if_fail(inAllocation!=NULL);
	g_return_if_fail(inBaseline>=-1);

	self=XFDASHBOARD_SCROLLBAR(inActor);
	priv=self->priv;
	valueRange=0;

	/* Calculate position and size of slider depending on value, range and
	 * allocation of this widget (which will be reduced by spacing).
	 */
	sliderAllocationWidth=MAX(0, inAllocation->width-(2*priv->spacing));
	sliderAllocationHeight=MAX(0, inAllocation->height-(2*priv->spacing));

	if(priv->orientation==GTK_ORIENTATION_HORIZONTAL)
	{
		valueRange=(gfloat)sliderAllocationWidth;
		valueRange+=xfdashboard_actor_get_padding_left(XFDASHBOARD_ACTOR(self));
		valueRange+=xfdashboard_actor_get_padding_right(XFDASHBOARD_ACTOR(self));

		barSize=(valueRange/priv->range)*sliderAllocationWidth;
		barSize=MAX(barSize, priv->sliderWidth);

		barAllocation.x=((priv->value/priv->range)*sliderAllocationWidth)+priv->spacing;
		barAllocation.y=priv->spacing;
		barAllocation.width=barSize;
		barAllocation.height=sliderAllocationHeight;
	}
		else
		{
			valueRange=(gfloat)sliderAllocationHeight;
			valueRange+=xfdashboard_actor_get_padding_top(XFDASHBOARD_ACTOR(self));
			valueRange+=xfdashboard_actor_get_padding_bottom(XFDASHBOARD_ACTOR(self));

			barSize=(valueRange/priv->range)*sliderAllocationHeight;
			barSize=MAX(barSize, priv->sliderWidth);

			barAllocation.x=priv->spacing;
			barAllocation.y=((priv->value/priv->range)*sliderAllocationHeight)+priv->spacing;
			barAllocation.width=sliderAllocationWidth;
			barAllocation.height=barSize;
		}

	barAllocation.x+=inAllocation->x;
	barAllocation.y+=inAllocation->y;

	gtk_widget_size_allocate(priv->slider, &barAllocation, inBaseline);

	/* Only set value range only if changed */
	if(valueRange!=priv->valueRange)
	{
		/* Freeze notification */
		g_object_freeze_notify(G_OBJECT(self));

		/* Set new value */
		priv->valueRange=valueRange;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardScrollbarProperties[PROP_VALUE_RANGE]);

		/* Now as value range has changed, check if value is still in range by
		 * setting the current value again.
		 */
		xfdashboard_scrollbar_set_value(self, priv->value);

		/* Thaw notification */
		g_object_thaw_notify(G_OBJECT(self));
	}
}

/* Get preferred width */
static void _xfdashboard_scrollbar_get_preferred_width(XfdashboardActor *inActor,
														gint inForHeight,
														gint *outMinWidth,
														gint *outNaturalWidth)
{
	XfdashboardScrollbar				*self;
	XfdashboardScrollbarPrivate			*priv;
	gint								minWidth, naturalWidth;
	XfdashboardActorClass				*actorClass;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(inActor));
	g_return_if_fail(inForHeight>=-1);

	self=XFDASHBOARD_SCROLLBAR(inActor);
	priv=self->priv;
	minWidth=naturalWidth=0;

	/* Determine sizes */
	if(priv->orientation==GTK_ORIENTATION_VERTICAL)
	{
		minWidth=naturalWidth=(2*priv->spacing)+priv->sliderWidth;
	}
		else
		{
			/* Call parent's class method to determine sizes */
			actorClass=XFDASHBOARD_ACTOR_CLASS(xfdashboard_scrollbar_parent_class);
			if(actorClass->get_preferred_width)
			{
				actorClass->get_preferred_width(inActor,
												inForHeight,
												&minWidth,
												&naturalWidth);
			}
		}

	/* Store sizes computed */
	if(outMinWidth) *outMinWidth=minWidth;
	if(outNaturalWidth) *outNaturalWidth=naturalWidth;
}

/* Get preferred width/height */
static void _xfdashboard_scrollbar_get_preferred_height(XfdashboardActor *inActor,
														gint inForWidth,
														gint *outMinHeight,
														gint *outNaturalHeight)
{
	XfdashboardScrollbar				*self;
	XfdashboardScrollbarPrivate			*priv;
	gint								minHeight, naturalHeight;
	XfdashboardActorClass				*actorClass;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(inActor));
	g_return_if_fail(inForWidth>=-1);

	self=XFDASHBOARD_SCROLLBAR(inActor);
	priv=self->priv;
	minHeight=naturalHeight=0;

	/* Determine sizes */
	if(priv->orientation==GTK_ORIENTATION_HORIZONTAL)
	{
		minHeight=naturalHeight=(2*priv->spacing)+priv->sliderWidth;
	}
		else
		{
			/* Call parent's class method to determine sizes */
			actorClass=XFDASHBOARD_ACTOR_CLASS(xfdashboard_scrollbar_parent_class);
			if(actorClass->get_preferred_height)
			{
				actorClass->get_preferred_height(inActor,
													inForWidth,
													&minHeight,
													&naturalHeight);
			}
		}

	/* Store sizes computed */
	if(outMinHeight) *outMinHeight=minHeight;
	if(outNaturalHeight) *outNaturalHeight=naturalHeight;
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_scrollbar_dispose(GObject *inObject)
{
	XfdashboardScrollbar			*self=XFDASHBOARD_SCROLLBAR(inObject);
	XfdashboardScrollbarPrivate		*priv=self->priv;

	/* Release allocated resources */
	if(priv->slider)
	{
		gtk_widget_unparent(priv->slider);
		priv->slider=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_scrollbar_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_scrollbar_set_property(GObject *inObject,
												guint inPropID,
												const GValue *inValue,
												GParamSpec *inSpec)
{
	XfdashboardScrollbar		*self=XFDASHBOARD_SCROLLBAR(inObject);

	switch(inPropID)
	{
		case PROP_ORIENTATION:
			xfdashboard_scrollbar_set_orientation(self, g_value_get_enum(inValue));
			break;

		case PROP_VALUE:
			xfdashboard_scrollbar_set_value(self, g_value_get_float(inValue));
			break;

		case PROP_RANGE:
			xfdashboard_scrollbar_set_range(self, g_value_get_float(inValue));
			break;

		case PROP_PAGE_SIZE_FRACTION:
			xfdashboard_scrollbar_set_page_size_fraction(self, g_value_get_float(inValue));
			break;

		case PROP_SPACING:
			xfdashboard_scrollbar_set_spacing(self, g_value_get_int(inValue));
			break;

		case PROP_SLIDER_WIDTH:
			xfdashboard_scrollbar_set_slider_width(self, g_value_get_int(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_scrollbar_get_property(GObject *inObject,
												guint inPropID,
												GValue *outValue,
												GParamSpec *inSpec)
{
	XfdashboardScrollbar		*self=XFDASHBOARD_SCROLLBAR(inObject);

	switch(inPropID)
	{
		case PROP_ORIENTATION:
			g_value_set_enum(outValue, self->priv->orientation);
			break;

		case PROP_VALUE:
			g_value_set_float(outValue, self->priv->value);
			break;

		case PROP_RANGE:
			g_value_set_float(outValue, self->priv->range);
			break;

		case PROP_VALUE_RANGE:
			g_value_set_float(outValue, self->priv->valueRange);
			break;

		case PROP_PAGE_SIZE_FRACTION:
			g_value_set_float(outValue, self->priv->pageSizeFraction);
			break;

		case PROP_SPACING:
			g_value_set_int(outValue, self->priv->spacing);
			break;

		case PROP_SLIDER_WIDTH:
			g_value_set_int(outValue, self->priv->sliderWidth);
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
static void xfdashboard_scrollbar_class_init(XfdashboardScrollbarClass *klass)
{
	XfdashboardActorClass	*actorClass=XFDASHBOARD_ACTOR_CLASS(klass);
	GObjectClass			*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	gobjectClass->set_property=_xfdashboard_scrollbar_set_property;
	gobjectClass->get_property=_xfdashboard_scrollbar_get_property;
	gobjectClass->dispose=_xfdashboard_scrollbar_dispose;

	actorClass->allocate=_xfdashboard_scrollbar_allocate;
	actorClass->get_preferred_width=_xfdashboard_scrollbar_get_preferred_width;
	actorClass->get_preferred_height=_xfdashboard_scrollbar_get_preferred_height;

	/* Define properties */
	/**
	 * XfdashboardScrollbar:orientation:
	 *
	 * The orientation of scrollbar.
	 */
	XfdashboardScrollbarProperties[PROP_ORIENTATION]=
		g_param_spec_enum("orientation",
							"Orientation",
							"Defines if scrollbar is horizontal or vertical",
							GTK_TYPE_ORIENTATION,
							GTK_ORIENTATION_HORIZONTAL,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardScrollbar:value:
	 *
	 * The current value of scrollbar.
	 *
	 * Note that values will be restricted to `range` minus `value-range`.
	 */
	XfdashboardScrollbarProperties[PROP_VALUE]=
		g_param_spec_float("value",
							"Value",
							"Current value of scroll bar within range",
							0.0f, G_MAXFLOAT,
							0.0f,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardScrollbar:range:
	 *
	 * The maximum value of scrollbar.
	 */
	XfdashboardScrollbarProperties[PROP_RANGE]=
		g_param_spec_float("range",
							"Range",
							"Range to scroll within",
							0.0f, G_MAXFLOAT,
							1.0f,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardScrollbar:value-range:
	 *
	 * The range the slider of scrollbar covers.
	 */
	XfdashboardScrollbarProperties[PROP_VALUE_RANGE]=
		g_param_spec_float("value-range",
							"Value range",
							"The range the slider of scroll bar covers",
							0.0f, G_MAXFLOAT,
							1.0f,
							G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardScrollbar:page-size-fraction:
	 *
	 * The page fraction of scrollbar which is the fraction of the value range
	 * the slider covers to increase or decrease the value of scrollbar on
	 * pointer scroll events, i.e. by mouse wheel.
	 */
	XfdashboardScrollbarProperties[PROP_PAGE_SIZE_FRACTION]=
		g_param_spec_float("page-size-fraction",
							"Page size fraction",
							"The page fraction of value range to increase or decrease value by on pointer scroll events.",
							0.0f, 1.0f,
							0.5f,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardScrollbar:spacing:
	 *
	 * The space in pixels between scrollbar and slider.
	 */
	XfdashboardScrollbarProperties[PROP_SPACING]=
		g_param_spec_int("spacing",
							"Spacing",
							"The spacing between scrollbar and background",
							0, G_MAXINT,
							0,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardScrollbar:spacing:
	 *
	 * The width in pixels of slider.
	 */
	XfdashboardScrollbarProperties[PROP_SLIDER_WIDTH]=
		g_param_spec_int("slider-width",
							"Slider width",
							"The width of slider",
							1, G_MAXINT,
							1,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardScrollbarProperties);

	/* Define stylable properties */
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardScrollbarProperties[PROP_ORIENTATION]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardScrollbarProperties[PROP_PAGE_SIZE_FRACTION]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardScrollbarProperties[PROP_SPACING]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardScrollbarProperties[PROP_SLIDER_WIDTH]);

	/* Define signals */
	/**
	 * XfdashboardScrollbar::value-changed:
	 * @self: A #XfdashboardScrollbar
	 *
	 * Emitted when the value at @self has been changed.
	 */
	XfdashboardScrollbarSignals[SIGNAL_VALUE_CHANGED]=
		g_signal_new("value-changed",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardScrollbarClass, value_changed),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_scrollbar_init(XfdashboardScrollbar *self)
{
	XfdashboardScrollbarPrivate		*priv;
	GtkGesture						*gesture;
	GtkEventController				*controller;

	priv=self->priv=xfdashboard_scrollbar_get_instance_private(self);

	/* Set up default values */
	priv->orientation=GTK_ORIENTATION_HORIZONTAL;
	priv->value=0.0f;
	priv->valueRange=1.0f;
	priv->range=1.0f;
	priv->pageSizeFraction=0.5f;
	priv->spacing=0.0f;
	priv->sliderWidth=1.0f;
	priv->canDrag=FALSE;

	/* Set up actor */
	if(priv->orientation==GTK_ORIENTATION_HORIZONTAL) xfdashboard_actor_set_request_mode(XFDASHBOARD_ACTOR(self), GTK_SIZE_REQUEST_HEIGHT_FOR_WIDTH);
		else xfdashboard_actor_set_request_mode(XFDASHBOARD_ACTOR(self), GTK_SIZE_REQUEST_WIDTH_FOR_HEIGHT);

	/* Connect signals (order is important as gestures are handled in reverse
	 * order, so drag must be first added to be called last and drag gesture
	 * relies on click gestures).
	 */
	gesture=gtk_gesture_drag_new();
	g_signal_connect_swapped(gesture, "drag-begin", G_CALLBACK(_xfdashboard_scrollbar_on_drag_begin), self);
	g_signal_connect_swapped(gesture, "drag-update", G_CALLBACK(_xfdashboard_scrollbar_on_drag_update), self);
	g_signal_connect_swapped(gesture, "drag-end", G_CALLBACK(_xfdashboard_scrollbar_on_drag_end), self);
	gtk_widget_add_controller(GTK_WIDGET(self), GTK_EVENT_CONTROLLER(gesture));

	gesture=gtk_gesture_click_new();
	gtk_gesture_single_set_button(GTK_GESTURE_SINGLE(gesture), GDK_BUTTON_PRIMARY);
	g_signal_connect_swapped(gesture, "pressed", G_CALLBACK(_xfdashboard_scrollbar_on_button_pressed), self);
	gtk_widget_add_controller(GTK_WIDGET(self), GTK_EVENT_CONTROLLER(gesture));

	controller=gtk_event_controller_scroll_new(GTK_EVENT_CONTROLLER_SCROLL_BOTH_AXES);
	g_signal_connect_swapped(controller, "scroll", G_CALLBACK(_xfdashboard_scrollbar_on_scroll_event), self);
	gtk_widget_add_controller(GTK_WIDGET(self), controller);

	/* Set up slider */
	priv->slider=xfdashboard_actor_new();
	xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(priv->slider), "slider");
	xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), priv->slider);
}

/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_scrollbar_new:
 * @inOrientation: The orientation of scrollbar
 *
 * Creates a new scrollbar widget with orientation of @inOrientation
 *
 * Returns: (transfer full): A newly #XfdashboardScrollbar
 */
GtkWidget* xfdashboard_scrollbar_new(GtkOrientation inOrientation)
{
	return(g_object_new(XFDASHBOARD_TYPE_SCROLLBAR,
							"orientation", inOrientation,
							NULL));
}

/**
 * xfdashboard_scrollbar_get_orientation:
 * @self: A #XfdashboardScrollbar
 *
 * Gets the orienation of scrollbar at @self.
 *
 * Returns: The orientation of scrollbar
 */
GtkOrientation xfdashboard_scrollbar_get_orientation(XfdashboardScrollbar *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SCROLLBAR(self), GTK_ORIENTATION_HORIZONTAL);

	return(self->priv->spacing);
}

/**
 * xfdashboard_scrollbar_set_orientation:
 * @self: A #XfdashboardScrollbar
 * @inOrientation: The orientation of scrollbar
 *
 * Sets the orientation of scrollbar at @self to @inOrientation.
 */
void xfdashboard_scrollbar_set_orientation(XfdashboardScrollbar *self, GtkOrientation inOrientation)
{
	XfdashboardScrollbarPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_SCROLLBAR(self));
	g_return_if_fail(inOrientation==GTK_ORIENTATION_HORIZONTAL || inOrientation==GTK_ORIENTATION_VERTICAL);

	priv=self->priv;

	/* Only set value if it changes */
	if(inOrientation!=priv->orientation)
	{
		/* Set new value */
		priv->orientation=inOrientation;

		if(priv->orientation==GTK_ORIENTATION_HORIZONTAL)
		{
			xfdashboard_actor_set_request_mode(XFDASHBOARD_ACTOR(self), GTK_SIZE_REQUEST_HEIGHT_FOR_WIDTH);
			xfdashboard_stylable_remove_class(XFDASHBOARD_STYLABLE(self), "vertical");
			xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(self), "horizontal");
		}
			else
			{
				xfdashboard_actor_set_request_mode(XFDASHBOARD_ACTOR(self), GTK_SIZE_REQUEST_WIDTH_FOR_HEIGHT);
				xfdashboard_stylable_remove_class(XFDASHBOARD_STYLABLE(self), "horizontal");
				xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(self), "vertical");
			}

		xfdashboard_actor_queue_resize(XFDASHBOARD_ACTOR(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardScrollbarProperties[PROP_ORIENTATION]);
	}
}

/**
 * xfdashboard_scrollbar_get_value:
 * @self: A #XfdashboardScrollbar
 *
 * Gets the current value of scrollbar at @self.
 *
 * Note that values will be restricted to `range` minus `value-range`.
 *
 * Returns: The current value
 */
gfloat xfdashboard_scrollbar_get_value(XfdashboardScrollbar *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SCROLLBAR(self), 0.0f);

	return(self->priv->value);
}

/**
 * xfdashboard_scrollbar_set_value:
 * @self: A #XfdashboardScrollbar
 * @inValue: The new value
 *
 * Sets the current value of scrollbar at @self to @inValue.
 */
void xfdashboard_scrollbar_set_value(XfdashboardScrollbar *self, gfloat inValue)
{
	XfdashboardScrollbarPrivate		*priv;
	gboolean						enforceNewValue;
	gfloat							oldValue;

	g_return_if_fail(XFDASHBOARD_IS_SCROLLBAR(self));
	g_return_if_fail(inValue>=0.0f);

	priv=self->priv;

	/* Check if value is within range */
	enforceNewValue=FALSE;
	if((inValue+priv->valueRange)>priv->range)
	{
		oldValue=inValue;
		inValue=MAX(0.0f, priv->range-priv->valueRange);
		XFDASHBOARD_DEBUG(self, ACTOR,
							"Adjusting value %.2f to %.2f in scrollbar to fit into range [0-%.2f]",
							oldValue,
							inValue,
							priv->range);
		enforceNewValue=TRUE;
	}

	/* Only set value if it changes */
	if(inValue!=priv->value ||
		enforceNewValue)
	{
		/* Set new value */
		priv->value=inValue;
		xfdashboard_actor_queue_resize(XFDASHBOARD_ACTOR(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardScrollbarProperties[PROP_VALUE]);
		g_signal_emit(self, XfdashboardScrollbarSignals[SIGNAL_VALUE_CHANGED], 0);
	}
}

/**
 * xfdashboard_scrollbar_get_value_range:
 * @self: A #XfdashboardScrollbar
 *
 * Gets the value range the slider of scrollbar at @self covers.
 *
 * Returns: The value range of slider
 */
gfloat xfdashboard_scrollbar_get_value_range(XfdashboardScrollbar *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SCROLLBAR(self), 0.0f);

	return(self->priv->valueRange);
}

/**
 * xfdashboard_scrollbar_get_range:
 * @self: A #XfdashboardScrollbar
 *
 * Gets the maximum value of scrollbar at @self.
 *
 * Returns: The current value
 */
gfloat xfdashboard_scrollbar_get_range(XfdashboardScrollbar *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SCROLLBAR(self), 0.0f);

	return(self->priv->range);
}

/**
 * xfdashboard_scrollbar_set_range:
 * @self: A #XfdashboardScrollbar
 * @inValue: The new value
 *
 * Sets the maximum value of scrollbar at @self to @inValue.
 */
void xfdashboard_scrollbar_set_range(XfdashboardScrollbar *self, gfloat inRange)
{
	XfdashboardScrollbarPrivate		*priv;
	gfloat							oldValue;

	g_return_if_fail(XFDASHBOARD_IS_SCROLLBAR(self));
	g_return_if_fail(inRange>=0.0f);

	priv=self->priv;

	/* Only set value if it changes */
	if(inRange!=priv->range)
	{
		/* Freeze notification */
		g_object_freeze_notify(G_OBJECT(self));

		/* Set new value */
		priv->range=inRange;
		xfdashboard_actor_queue_resize(XFDASHBOARD_ACTOR(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardScrollbarProperties[PROP_RANGE]);

		/* Check if value is still within new range otherwise adjust value */
		if((priv->value+priv->valueRange)>priv->range)
		{
			oldValue=priv->value;
			xfdashboard_scrollbar_set_value(self, MAX(0, priv->range-priv->valueRange));
			XFDASHBOARD_DEBUG(self, ACTOR,
								"Adjusted value %.2f to %.2f in scrollbar to fit into new range %.2f",
								oldValue,
								priv->value,
								priv->range);
		}

		/* Thaw notification */
		g_object_thaw_notify(G_OBJECT(self));
	}
}

/**
 * xfdashboard_scrollbar_get_page_size_fraction:
 * @self: A #XfdashboardScrollbar
 *
 * Gets the page fraction of scrollbar at @self. The page fraction is the
 * fraction of `value-range` the slider covers which is used to scroll by page.
 *
 * Returns: The page fraction between 0.0 and 1.0.
 */
gfloat xfdashboard_scrollbar_get_page_size_fraction(XfdashboardScrollbar *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SCROLLBAR(self), 0.0f);

	return(self->priv->pageSizeFraction);
}

/**
 * xfdashboard_scrollbar_set_page_size_fraction:
 * @self: A #XfdashboardScrollbar
 * @inFraction: The page fraction between 0.0 and 1.0
 *
 * Set the page fraction at scrollbar at @self to @inFraction. The page fraction is the
 * fraction of `value-range` the slider covers which is used to scroll by page.
 * The page fraction must be between 0.0 and 1.0.
 */
void xfdashboard_scrollbar_set_page_size_fraction(XfdashboardScrollbar *self, gfloat inFraction)
{
	XfdashboardScrollbarPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_SCROLLBAR(self));
	g_return_if_fail(inFraction>=0.1f && inFraction<=1.0f);

	priv=self->priv;

	/* Only set value if it changes */
	if(inFraction!=priv->pageSizeFraction)
	{
		/* Set new value */
		priv->pageSizeFraction=inFraction;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardScrollbarProperties[PROP_PAGE_SIZE_FRACTION]);
	}
}

/**
 * xfdashboard_scrollbar_get_spacing:
 * @self: A #XfdashboardScrollbar
 *
 * Gets the spacing in pixels between scrollbar at @self and the slider.
 *
 * Returns: The spacing
 */
gint xfdashboard_scrollbar_get_spacing(XfdashboardScrollbar *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SCROLLBAR(self), 0);

	return(self->priv->spacing);
}

/**
 * xfdashboard_scrollbar_set_spacing:
 * @self: A #XfdashboardScrollbar
 * @inSpacing: The spacing between scrollbar and slider in pixels
 *
 * Sets the spacing between scrollbar at @self and slider to @inSpacing in
 * pixels.
 */
void xfdashboard_scrollbar_set_spacing(XfdashboardScrollbar *self, gint inSpacing)
{
	XfdashboardScrollbarPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_SCROLLBAR(self));
	g_return_if_fail(inSpacing>=0);

	priv=self->priv;

	/* Only set value if it changes */
	if(inSpacing!=priv->spacing)
	{
		/* Set new value */
		priv->spacing=inSpacing;
		xfdashboard_actor_queue_resize(XFDASHBOARD_ACTOR(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardScrollbarProperties[PROP_SPACING]);
	}
}

/**
 * xfdashboard_scrollbar_get_slider_width:
 * @self: A #XfdashboardScrollbar
 *
 * Gets the width (thickness) of slider in pixels of scrollbar at @self.
 *
 * Returns: The width (thickness) of slider
 */
gint xfdashboard_scrollbar_get_slider_width(XfdashboardScrollbar *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SCROLLBAR(self), 0);

	return(self->priv->sliderWidth);
}

/**
 * xfdashboard_scrollbar_set_slider_width:
 * @self: A #XfdashboardScrollbar
 * @inWidth: The width of slider in pixels
 *
 * Sets the width (thickness) of slider to @inWidth in pixels at @self.
 */
void xfdashboard_scrollbar_set_slider_width(XfdashboardScrollbar *self, gint inWidth)
{
	XfdashboardScrollbarPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_SCROLLBAR(self));
	g_return_if_fail(inWidth>=1);

	priv=self->priv;

	/* Only set value if it changes */
	if(inWidth!=priv->sliderWidth)
	{
		/* Set new value */
		priv->sliderWidth=inWidth;
		xfdashboard_actor_queue_resize(XFDASHBOARD_ACTOR(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardScrollbarProperties[PROP_SLIDER_WIDTH]);
	}
}
