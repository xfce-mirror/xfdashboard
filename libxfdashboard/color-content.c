/*
 * color-content: A content to draw background with gradient colors optionally
 *                with rounded corners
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
 * SECTION:color-content
 * @short_description: A content to draw a solid or gradient (background) color
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardColorContent is a #XfdashboardContent to delegate painting
 * solid or gradient colors over the entire area convered by the widget this
 * content is attached to. Optionally the corners can be drawn rounded.
 *
 * This color content will be mostly used as background color of widgets.
 *
 * The color of this content is a #XfdashboardGradientColor and can be set with
 * xfdashboard_color_content_set_color(). For rounded corners the corners, which
 * should be drawn rounded, must be set with xfdashboard_color_content_set_corners()
 * and also the radius for these corners must be set with
 * xfdashboard_color_content_set_corners_radius().
 *
 * To get the current settings of this content use the
 * xfdashboard_color_content_get_*() function family.
 *
 * Multiple widgets can use the same #XfdashboardColorContent instance,
 * in order to share resources.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/color-content.h>

#include <math.h>

#include <libxfdashboard/enums.h>
#include <libxfdashboard/debug.h>


/* Define this class in GObject system */
static void _xfdashboard_color_content_xfdashboard_content_iface_init(XfdashboardContentInterface *iface);

struct _XfdashboardColorContentPrivate
{
	/* Properties related */
	XfdashboardGradientColor			*color;
	XfdashboardCorners					corners;
	gfloat								cornersRadius;
};

G_DEFINE_TYPE_WITH_CODE(XfdashboardColorContent,
						xfdashboard_color_content,
						G_TYPE_OBJECT,
						G_ADD_PRIVATE(XfdashboardColorContent)
						G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_CONTENT, _xfdashboard_color_content_xfdashboard_content_iface_init))

/* Properties */
enum
{
	PROP_0,

	PROP_COLOR,
	PROP_CORNERS,
	PROP_CORNERS_RADIUS,

	PROP_LAST
};

static GParamSpec* XfdashboardColorContentProperties[PROP_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

static XfdashboardGradientColor	*_xfdashboard_color_content_default_color=NULL;

/* Create pattern for simple canvas fill function */
static cairo_pattern_t* _xfdashboard_color_content_create_fill_pattern(XfdashboardColorContent *self,
																		cairo_t *inContext,
																		int inWidth,
																		int inHeight)
{
	XfdashboardColorContentPrivate	*priv;
	XfdashboardGradientType			type;
	cairo_pattern_t					*pattern;

	g_return_val_if_fail(XFDASHBOARD_IS_COLOR_CONTENT(self), NULL);

	priv=self->priv;
	pattern=NULL;

	/* Get type of gradient to create pattern for */
	type=xfdashboard_gradient_color_get_gradient_type(priv->color);

	/* Create solid pattern if gradient is solid type */
	if(type==XFDASHBOARD_GRADIENT_TYPE_SOLID)
	{
		const GdkRGBA			*color;

		color=xfdashboard_gradient_color_get_solid_color(priv->color);
		pattern=cairo_pattern_create_rgba(color->red, color->green, color->blue, color->alpha);
	}

	/* Create linear gradient pattern if gradient is linear */
	if(type==XFDASHBOARD_GRADIENT_TYPE_LINEAR_GRADIENT)
	{
		gdouble					width, height;
		gdouble					midX, midY;
		gdouble					startX, startY;
		gdouble					endX, endY;
		gdouble					angle;
		gdouble					atanRectangle;
		gdouble					tanAngle;
		guint					i, stops;

		/* Adjust angle to find region */
		angle=(2*M_PI)-xfdashboard_gradient_color_get_angle(priv->color);
		while(angle<-M_PI) angle+=(2*M_PI);
		while(angle>M_PI) angle-=(2*M_PI);

		/* I do not know why but exactly at radians of 0.0 and M_PI the
		 * start and end points are mirrored so this is a dirty workaround
		 * to swap angles. Maybe it is because tan(angle) resolves to -0.0
		 * instead of 0.0. Looks like a sign error.
		 */
		if(angle==0.0) angle=M_PI;
			else if(angle==M_PI) angle=0.0;

		/* Get size of region */
		width=inWidth;
		height=inHeight;

		/* Find region and calculates points */
		atanRectangle=atan2(height, width);
		tanAngle=tan(angle);

		midX=(width/2.0);
		midY=(height/2.0);

		if(angle!=0.0 && (angle>-atanRectangle) && (angle<=atanRectangle))
		{
			/* Region 1 */
			startX=midX+(width/2.0);
			startY=midY-((width/2.0)*tanAngle);

			endX=midX-(width/2.0);
			endY=midY+((width/2.0)*tanAngle);
		}
			else if((angle>atanRectangle) && (angle<=(M_PI-atanRectangle)))
			{
				/* Region 2 */
				startX=midX+(height/(2.0*tanAngle));
				startY=midY-(height/2.0);

				endX=midX-(height/(2.0*tanAngle));
				endY=midY+(height/2.0);
			}
			else if(angle==0.0 || (angle>(M_PI-atanRectangle)) || (angle<=-(M_PI-atanRectangle)))
			{
				/* Region 3 */
				startX=midX-(width/2.0);
				startY=midY+((width/2.0)*tanAngle);

				endX=midX+(width/2.0);
				endY=midY-((width/2.0)*tanAngle);
			}
			else
			{
				/* Region 4 */
				startX=midX-(height/(2.0*tanAngle));
				startY=midY+(height/2.0);

				endX=midX+(height/(2.0*tanAngle));
				endY=midY-(height/2.0);
			}

		/* Reduce full length to requested length if gradient should be repeated */
		if(xfdashboard_gradient_color_get_repeat(priv->color))
		{
			gdouble				vectorX, vectorY;
			gdouble				distance;
			gdouble				requestedLength;

			/* Calculate distance between start and end point as this is the current
			 * length of pattern.
			 */
			vectorX=endX-startX;
			vectorY=endY-startY;
			distance=sqrt((vectorX*vectorX) + (vectorY*vectorY));

			/* Reduce distance by percentage or absolute length */
			requestedLength=xfdashboard_gradient_color_get_length(priv->color);
			if(requestedLength<0.0)
			{
				vectorX*=-requestedLength;
				vectorY*=-requestedLength;
			}
				else
				{
					vectorX=(vectorX/distance)*requestedLength;
					vectorY=(vectorY/distance)*requestedLength;
				}

			endX=startX+vectorX;
			endY=startY+vectorY;
		}

		/* Create pattern based on calculated points */
		pattern=cairo_pattern_create_linear(startX, startY, endX, endY);

		stops=xfdashboard_gradient_color_get_number_stops(priv->color);
		for(i=0; i<stops; i++)
		{
			gdouble				offset;
			GdkRGBA				color;

			xfdashboard_gradient_color_get_stop(priv->color, i, &offset, &color);
			cairo_pattern_add_color_stop_rgba(pattern,
												offset,
												color.red,
												color.green,
												color.blue,
												color.alpha);
		}

		cairo_pattern_set_extend(pattern, xfdashboard_gradient_color_get_repeat(priv->color) ? CAIRO_EXTEND_REPEAT : CAIRO_EXTEND_PAD);
	}

	/* Return created pattern */
	return(pattern);
}

/* Simple fill function which can use a cairo pattern */
static void _xfdashboard_color_content_draw_simple_color(XfdashboardColorContent *self,
															cairo_t *inContext,
															int inWidth,
															int inHeight)
{
	XfdashboardColorContentPrivate	*priv;
	cairo_pattern_t					*pattern;

	g_return_if_fail(XFDASHBOARD_IS_COLOR_CONTENT(self));

	priv=self->priv;

	/* Create pattern for filling */
	pattern=_xfdashboard_color_content_create_fill_pattern(self, inContext, inWidth, inHeight);

	/* Draw rectangle with or without rounded corners. We consider to draw
	 * rounded corners if any corner is set and the corner radius is above 0.
	 */
	if((priv->corners & XFDASHBOARD_CORNERS_ALL) &&
		priv->cornersRadius>0.0f)
	{
		/* Determine radius for rounded corners */
		gdouble						radius;

		radius=MIN(priv->cornersRadius, inWidth/2.0f);
		radius=MIN(radius, inHeight/2.0f);

		/* Top-left */
		if(priv->corners & XFDASHBOARD_CORNERS_TOP_LEFT)
		{
			cairo_move_to(inContext, 0, radius);
			cairo_arc(inContext, radius, radius, radius, G_PI, G_PI*1.5);
		}
			else cairo_move_to(inContext, 0, 0);

		/* Top-right */
		if(priv->corners & XFDASHBOARD_CORNERS_TOP_RIGHT)
		{
			cairo_line_to(inContext, inWidth-radius, 0);
			cairo_arc(inContext, inWidth-radius, radius, radius, G_PI*1.5, 0);
		}
			else cairo_line_to(inContext, inWidth, 0);

		/* Bottom-right */
		if(priv->corners & XFDASHBOARD_CORNERS_BOTTOM_RIGHT)
		{
			cairo_line_to(inContext, inWidth, inHeight-radius);
			cairo_arc(inContext, inWidth-radius, inHeight-radius, radius, 0, G_PI/2.0);
		}
			else cairo_line_to(inContext, inWidth, inHeight);

		/* Bottom-left */
		if(priv->corners & XFDASHBOARD_CORNERS_BOTTOM_LEFT)
		{
			cairo_line_to(inContext, radius, inHeight);
			cairo_arc(inContext, radius, inHeight-radius, radius, G_PI/2.0, G_PI);
		}
			else cairo_line_to(inContext, 0, inHeight);

		/* Close to top-left */
		if(priv->corners & XFDASHBOARD_CORNERS_TOP_LEFT) cairo_line_to(inContext, 0, radius);
			else cairo_line_to(inContext, 0, 0);
	}
		else
		{
			cairo_rectangle(inContext, 0, 0, inWidth, inHeight);
		}

	/* Set up pattern for filling and fill pattern */
	if(pattern) cairo_set_source(inContext, pattern);
	cairo_fill_preserve(inContext);

	/* Done drawing */
	if(pattern) cairo_pattern_destroy(pattern);
	cairo_close_path(inContext);
}

/* More complex fill function for path gradient colors */
static void _xfdashboard_color_content_draw_path_gradient(XfdashboardColorContent *self,
															cairo_t *inContext,
															int inWidth,
															int inHeight)
{
	XfdashboardColorContentPrivate	*priv;
	gfloat							offset;
	gfloat							maxOffset;
	gfloat							progress;
	gfloat							radius;
	GdkRGBA							progressColor;

	g_return_if_fail(XFDASHBOARD_IS_COLOR_CONTENT(self));

	priv=self->priv;

	/* Set line width */
	cairo_set_line_width(inContext, 1.0f);

	/* Draw rounded or flat rectangle in 0.5 pixel steps from inner to outer
	 * in color matching the progress. 0.5 pixel is chosen to mostly ensure
	 * that the lines drawn will slightly overlap to prevent "holes". As
	 * width or height of canvas to fill are integer and therefore
	 * "round/non-floating" numbers we chose that the loop will continue
	 * as long as it is above -0.1 so that 0.0 as last line will be drawn
	 * for sure.
	 */
	offset=maxOffset=MIN(inWidth, inHeight)/2.0;

	while(offset>-0.1)
	{
		/* Calculate progress */
		progress=(MAX(0.0f, offset)/maxOffset);

		/* Interpolate color according to progress */
		xfdashboard_gradient_color_interpolate(priv->color, progress, &progressColor);

		/* Set line color */
		gdk_cairo_set_source_rgba(inContext, &progressColor);

		/* Determine radius for rounded corners */
		radius=MIN(priv->cornersRadius, maxOffset);
		radius=MAX(0.0f, radius-offset);

		/* Draw rectangle with or without rounded corners. We consider to draw
		 * rounded corners if any corner is set and corner radius is above 0.
		 */
		if((priv->corners & XFDASHBOARD_CORNERS_ALL) &&
			priv->cornersRadius>0.0f &&
			radius>0.0f)
		{
			/* Top-left */
			if(priv->corners & XFDASHBOARD_CORNERS_TOP_LEFT)
			{
				cairo_move_to(inContext, 0+offset, 0+offset+radius);
				cairo_arc(inContext, 0+offset+radius, 0+offset+radius, radius, G_PI, G_PI*1.5);
			}
				else cairo_move_to(inContext, 0+offset, 0+offset);

			/* Top-right */
			if(priv->corners & XFDASHBOARD_CORNERS_TOP_RIGHT)
			{
				cairo_line_to(inContext, inWidth-radius-offset, 0+offset);
				cairo_arc(inContext, inWidth-radius-offset, 0+offset+radius, radius, G_PI*1.5, 0);
			}
				else cairo_line_to(inContext, inWidth-offset, 0+offset);

			/* Bottom-right */
			if(priv->corners & XFDASHBOARD_CORNERS_BOTTOM_RIGHT)
			{
				cairo_line_to(inContext, inWidth-offset, inHeight-offset-radius);
				cairo_arc(inContext, inWidth-offset-radius, inHeight-offset-radius, radius, 0, G_PI/2.0);
			}
				else cairo_line_to(inContext, inWidth-offset, inHeight-offset);

			/* Bottom-left */
			if(priv->corners & XFDASHBOARD_CORNERS_BOTTOM_LEFT)
			{
				cairo_line_to(inContext, 0+offset+radius, inHeight-offset);
				cairo_arc(inContext, 0+offset+radius, inHeight-offset-radius, radius, G_PI/2.0, G_PI);
			}
				else cairo_line_to(inContext, 0+offset, inHeight-offset);

			/* Close to top-left */
			if(priv->corners & XFDASHBOARD_CORNERS_TOP_LEFT) cairo_line_to(inContext, 0+offset, 0+offset+radius);
				else cairo_line_to(inContext, 0+offset, 0+offset);
		}
			else
			{
				cairo_rectangle(inContext, offset, offset, inWidth-offset-offset, inHeight-offset-offset);
			}

		/* Draw line for fill */
		cairo_stroke(inContext);

		/* Adjust offset for next path gradient line to draw */
		offset-=0.5f;
	}
}


/* IMPLEMENTATION: XfdashboardContent */

/* Draw content */
static void _xfdashboard_color_content_xfdashboard_content_iface_draw(XfdashboardContent *inContent,
																		GtkWidget *inWidget,
																		GtkSnapshot *inSnapshot)
{
	XfdashboardColorContent					*self;
	gint									w, h;
	cairo_t									*cairoContext;

	g_return_if_fail(XFDASHBOARD_IS_COLOR_CONTENT(inContent));
	g_return_if_fail(GTK_IS_WIDGET(inWidget));
	g_return_if_fail(GTK_IS_SNAPSHOT(inSnapshot));

	self=XFDASHBOARD_COLOR_CONTENT(inContent);

	/* Do not draw content if width or height of widget is below 1 pixel as it
	 * does not make sense to draw anything and it may cause trouble (like
	 * crashes) because neither width or height (or both) must be 0 pixels.
	 */
	w=gtk_widget_get_width(inWidget);
	h=gtk_widget_get_height(inWidget);
	if(w<1 || h<1) return;

	/* Get cairo context of widget to draw color into */
	cairoContext=gtk_snapshot_append_cairo(inSnapshot, &GRAPHENE_RECT_INIT(0, 0, w, h));

	/* Draw content into provided cairo context */
	cairo_set_operator(cairoContext, CAIRO_OPERATOR_OVER);
	xfdashboard_color_content_draw_into_cairo(self, cairoContext, w, h);

	/* Release allocated resources */
	cairo_destroy(cairoContext);
}

/* Interface initialization
 * Set up default functions
 */
static void _xfdashboard_color_content_xfdashboard_content_iface_init(XfdashboardContentInterface *iface)
{
	iface->draw=_xfdashboard_color_content_xfdashboard_content_iface_draw;
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_color_content_dispose(GObject *inObject)
{
	XfdashboardColorContent				*self=XFDASHBOARD_COLOR_CONTENT(inObject);
	XfdashboardColorContentPrivate		*priv=self->priv;

	/* Release allocated resources */
	if(priv->color)
	{
		xfdashboard_gradient_color_free(priv->color);
		priv->color=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_color_content_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_color_content_set_property(GObject *inObject,
													guint inPropID,
													const GValue *inValue,
													GParamSpec *inSpec)
{
	XfdashboardColorContent		*self=XFDASHBOARD_COLOR_CONTENT(inObject);

	switch(inPropID)
	{
		case PROP_COLOR:
			xfdashboard_color_content_set_color(self, xfdashboard_value_get_gradient_color(inValue));
			break;

		case PROP_CORNERS:
			xfdashboard_color_content_set_corners(self, g_value_get_flags(inValue));
			break;

		case PROP_CORNERS_RADIUS:
			xfdashboard_color_content_set_corners_radius(self, g_value_get_float(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_color_content_get_property(GObject *inObject,
															guint inPropID,
															GValue *outValue,
															GParamSpec *inSpec)
{
	XfdashboardColorContent				*self=XFDASHBOARD_COLOR_CONTENT(inObject);
	XfdashboardColorContentPrivate		*priv=self->priv;

	switch(inPropID)
	{
		case PROP_COLOR:
			xfdashboard_value_set_gradient_color(outValue, priv->color);
			break;

		case PROP_CORNERS:
			g_value_set_flags(outValue, priv->corners);
			break;

		case PROP_CORNERS_RADIUS:
			g_value_set_float(outValue, priv->cornersRadius);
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
void xfdashboard_color_content_class_init(XfdashboardColorContentClass *klass)
{
	GObjectClass					*gobjectClass=G_OBJECT_CLASS(klass);

	/* Set up default value for param spec */
	if(G_UNLIKELY(!_xfdashboard_color_content_default_color))
	{
		_xfdashboard_color_content_default_color=xfdashboard_gradient_color_from_string("solid black");
	}

	/* Override functions */
	gobjectClass->dispose=_xfdashboard_color_content_dispose;
	gobjectClass->set_property=_xfdashboard_color_content_set_property;
	gobjectClass->get_property=_xfdashboard_color_content_get_property;

	/* Define properties */
	/**
	 * XfdashboardColorContent:color:
	 *
	 * The color of type #XfdashboardGradientColor to fill the background with.
	 */
	XfdashboardColorContentProperties[PROP_COLOR]=
		xfdashboard_param_spec_gradient_color("color",
												"Color",
												"Color to fill background with",
												_xfdashboard_color_content_default_color,
												G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardColorContent:corners:
	 *
	 * Determines which corners are rounded.
	 */
	XfdashboardColorContentProperties[PROP_CORNERS]=
		g_param_spec_flags("corners",
							"Corners",
							"Determines which corners are rounded ",
							XFDASHBOARD_TYPE_CORNERS,
							XFDASHBOARD_CORNERS_ALL,
							G_PARAM_WRITABLE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardColorContent:corners-radius:
	 *
	 * The radius of rounded corners.
	 */
	XfdashboardColorContentProperties[PROP_CORNERS_RADIUS]=
		g_param_spec_float("corners-radius",
							"Corners radius",
							"Radius of rounded corners",
							0.0f, G_MAXFLOAT,
							0.0f,
							G_PARAM_WRITABLE | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardColorContentProperties);
}

/* Object initialization
 * Create private structure and set up default values
 */
void xfdashboard_color_content_init(XfdashboardColorContent *self)
{
	XfdashboardColorContentPrivate		*priv;

	priv=self->priv=xfdashboard_color_content_get_instance_private(self);

	/* Set default values */
	priv->color=xfdashboard_gradient_color_copy(_xfdashboard_color_content_default_color);
	priv->corners=XFDASHBOARD_CORNERS_ALL;
	priv->cornersRadius=0.0f;
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_color_content_new:
 *
 * Creates a new #XfdashboardContent to display a solid color or a gradient,
 * optionally with rounded corners.
 *
 * Returns: (transfer full): A newly created #XfdashboardContent
 */
XfdashboardContent* xfdashboard_color_content_new(void)
{
	XfdashboardContent		*content;

	/* Create color content */
	content=XFDASHBOARD_CONTENT(g_object_new(XFDASHBOARD_TYPE_COLOR_CONTENT,
												NULL));

	return(content);
}

/**
 * xfdashboard_color_content_get_color:
 * @self: A #XfdashboardColorContent
 *
 * Gets the #XfdashboardGradientColor of color content at @self.
 *
 * Return value: (transfer none): The gradient color of color content
 */
const XfdashboardGradientColor* xfdashboard_color_content_get_color(XfdashboardColorContent *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_COLOR_CONTENT(self), NULL);

	return(self->priv->color);
}

/**
 * xfdashboard_color_content_set_color:
 * @self: A #XfdashboardColorContent
 * @inColor: The color to set
 *
 * Sets the color of type #XfdashboardGradientColor at color contents at @self.
 */
void xfdashboard_color_content_set_color(XfdashboardColorContent *self, const XfdashboardGradientColor *inColor)
{
	XfdashboardColorContentPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_COLOR_CONTENT(self));
	g_return_if_fail(inColor);

	priv=self->priv;

	/* Set value if changed */
	if(priv->color==NULL ||
		!xfdashboard_gradient_color_equal(inColor, priv->color))
	{
		/* Set value */
		if(priv->color) xfdashboard_gradient_color_free(priv->color);
		priv->color=xfdashboard_gradient_color_copy(inColor);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardColorContentProperties[PROP_COLOR]);

		/* Force redraw of content */
		xfdashboard_content_invalidate(XFDASHBOARD_CONTENT(self));
	}
}

/**
 * xfdashboard_color_content_get_corners:
 * @self: A #XfdashboardColorContent
 *
 * Gets the corners as flags of type #XfdashboardCorners of color content at
 * @self which should be rounded. The radius can be fetched with
 * xfdashboard_color_content_get_corners_radius().
 *
 * Return value: The corners of color content which be rounded
 */
XfdashboardCorners xfdashboard_color_content_get_corners(XfdashboardColorContent *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_COLOR_CONTENT(self), XFDASHBOARD_CORNERS_NONE);

	return(self->priv->corners);
}

/**
 * xfdashboard_color_content_set_corners:
 * @self: A #XfdashboardColorContent
 * @inCorners: The corners of content to draw rounded
 *
 * Sets the corners of type #XfdashboardCorners at color contents at @self which
 * should be drawn rounded. The radius of the corners at @inCorners can be set
 * with xfdashboard_color_content_set_corners_radius().
 */
void xfdashboard_color_content_set_corners(XfdashboardColorContent *self, const XfdashboardCorners inCorners)
{
	XfdashboardColorContentPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_COLOR_CONTENT(self));

	priv=self->priv;

	/* Set value if changed */
	if(priv->corners!=inCorners)
	{
		/* Set value */
		priv->corners=inCorners;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardColorContentProperties[PROP_CORNERS]);

		/* Force redraw of content */
		xfdashboard_content_invalidate(XFDASHBOARD_CONTENT(self));
	}
}

/**
 * xfdashboard_color_content_get_corners_radius:
 * @self: A #XfdashboardColorContent
 *
 * Gets the radius of the rounded corners at color contents at @self. Which
 * corners of @self are rounded can be fetched with
 * xfdashboard_color_content_get_corners().
 *
 * Return value: The corners of color content which be rounded
 */
gfloat xfdashboard_color_content_get_corners_radius(XfdashboardColorContent *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_COLOR_CONTENT(self), 0.0f);

	return(self->priv->cornersRadius);
}

/**
 * xfdashboard_color_content_set_corners_radius:
 * @self: A #XfdashboardColorContent
 * @inRadius: The radius of rounded corners
 *
 * Sets the radius to @inRadius of the rounded corners at color contents at
 * @self. Which corners of @self should be drawn rounded can be set with
 * xfdashboard_color_content_set_corners().
 */
void xfdashboard_color_content_set_corners_radius(XfdashboardColorContent *self, const gfloat inRadius)
{
	XfdashboardColorContentPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_COLOR_CONTENT(self));
	g_return_if_fail(inRadius>=0.0f);

	priv=self->priv;

	/* Set value if changed */
	if(priv->cornersRadius!=inRadius)
	{
		/* Set value */
		priv->cornersRadius=inRadius;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardColorContentProperties[PROP_CORNERS_RADIUS]);

		/* Force redraw of content */
		xfdashboard_content_invalidate(XFDASHBOARD_CONTENT(self));
	}
}

/**
 * xfdashboard_color_content_draw_into_cairo:
 * @self: A #XfdashboardColorContent
 * @inCairoContext: The cairo context to draw into
 * @inWidth: The width of cairo surface in cairo context
 * @inHeight: The height of cairo surface in cairo context
 *
 * Draws the content at @self into the cairo context and its surface at
 * @inCairContext with requested width at @inWidth and height at @inHeight.
 */
void xfdashboard_color_content_draw_into_cairo(XfdashboardColorContent *self,
												cairo_t *inCairoContext,
												gint inWidth,
												gint inHeight)
{
	XfdashboardColorContentPrivate			*priv;

	g_return_if_fail(XFDASHBOARD_IS_COLOR_CONTENT(self));
	g_return_if_fail(inCairoContext);
	g_return_if_fail(inWidth>0);
	g_return_if_fail(inHeight>0);

	priv=self->priv;

	/* Depending on color type call draw function */
	switch(xfdashboard_gradient_color_get_gradient_type(priv->color))
	{
		case XFDASHBOARD_GRADIENT_TYPE_SOLID:
		case XFDASHBOARD_GRADIENT_TYPE_LINEAR_GRADIENT:
			_xfdashboard_color_content_draw_simple_color(self, inCairoContext, inWidth, inHeight);
			break;

		case XFDASHBOARD_GRADIENT_TYPE_PATH_GRADIENT:
			_xfdashboard_color_content_draw_path_gradient(self, inCairoContext, inWidth, inHeight);
			break;

		default:
			XFDASHBOARD_DEBUG(self, ACTOR,
								"Cannot draw color content of unknown gradient color type %d into cairo",
								xfdashboard_gradient_color_get_gradient_type(priv->color));
			break;
	}
}
