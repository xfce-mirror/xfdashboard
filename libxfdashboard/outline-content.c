/*
 * outline-content: A content to draw outlines with gradient colors optionally
 *                  with rounded corners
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
 * SECTION:outline-content
 * @short_description: A content to display an outline
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardOutlineContent is a #XfdashboardContent to delegate painting
 * a solid or gradient outline along the borders of the area convered by the
 * widget this content is attached to. Optionally the sides to draw can be
 * specified as well as the corners which should be drawn rounded.
 *
 * The color of this content is a #XfdashboardGradientColor and can be set with
 * xfdashboard_outline_content_set_color(). For rounded corners the corners,
 * which should be drawn rounded, must be set with
 * xfdashboard_outline_content_set_corners() and also the radius for these
 * corners must be set with xfdashboard_outline_content_set_corners_radius().
 * To specify which sides of the outline should be drawn, set the sides with
 * xfdashboard_outline_content_set_borders(). The line width of outline can be
 * set with xfdashboard_outline_content_set_width().
 *
 * To get the current settings of this content use the
 * xfdashboard_outline_content_get_*() function family.
 *
 * Multiple widgets can use the same #XfdashboardOutlineContent instance,
 * in order to share resources.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/outline-content.h>

#include <math.h>

#include <libxfdashboard/enums.h>
#include <libxfdashboard/debug.h>


/* Define this class in GObject system */
static void _xfdashboard_outline_content_xfdashboard_content_iface_init(XfdashboardContentInterface *iface);

struct _XfdashboardOutlineContentPrivate
{
	/* Properties related */
	XfdashboardGradientColor			*color;
	gfloat								width;
	XfdashboardBorders					borders;
	XfdashboardCorners					corners;
	gfloat								cornersRadius;

	/* Instance related */
	gint								drawLineWidth;
	gfloat								drawRadius;
};

G_DEFINE_TYPE_WITH_CODE(XfdashboardOutlineContent,
						xfdashboard_outline_content,
						G_TYPE_OBJECT,
						G_ADD_PRIVATE(XfdashboardOutlineContent)
						G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_CONTENT, _xfdashboard_outline_content_xfdashboard_content_iface_init))

/* Properties */
enum
{
	PROP_0,

	PROP_COLOR,
	PROP_WIDTH,
	PROP_BORDERS,
	PROP_CORNERS,
	PROP_CORNERS_RADIUS,

	PROP_LAST
};

static GParamSpec* XfdashboardOutlineContentProperties[PROP_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

static XfdashboardGradientColor	*_xfdashboard_outline_content_default_color=NULL;

/* Create pattern for simple outline drawing function */
static cairo_pattern_t* _xfdashboard_outline_content_create_pattern(XfdashboardOutlineContent *self,
																	cairo_t *inContext,
																	int inWidth,
																	int inHeight)
{
	XfdashboardOutlineContentPrivate		*priv;
	XfdashboardGradientType					type;
	cairo_pattern_t							*pattern;

	g_return_val_if_fail(XFDASHBOARD_IS_OUTLINE_CONTENT(self), NULL);

	priv=self->priv;
	pattern=NULL;

	/* Get type of gradient to create pattern for */
	type=xfdashboard_gradient_color_get_gradient_type(priv->color);

	/* Create solid pattern if gradient is solid type */
	if(type==XFDASHBOARD_GRADIENT_TYPE_SOLID)
	{
		const GdkRGBA						*color;

		color=xfdashboard_gradient_color_get_solid_color(priv->color);
		pattern=cairo_pattern_create_rgba(color->red, color->green, color->blue, color->alpha);
	}

	/* Create linear gradient pattern if gradient is linear */
	if(type==XFDASHBOARD_GRADIENT_TYPE_LINEAR_GRADIENT)
	{
		gdouble								width, height;
		gdouble								midX, midY;
		gdouble								startX, startY;
		gdouble								endX, endY;
		gdouble								angle;
		gdouble								atanRectangle;
		gdouble								tanAngle;
		guint								i, stops;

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
			gdouble							vectorX, vectorY;
			gdouble							distance;
			gdouble							requestedLength;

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
			gdouble							offset;
			GdkRGBA							color;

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

	/* Create solid pattern if gradient is a path gradient as this should only
	 * happen if using the complex drawing function for outline with path gradients
	 * will not match and that's the line width is too small usually. Because of
	 * this small line width we will draw a single line with the end color of
	 * the path gradient.
	 */
	if(type==XFDASHBOARD_GRADIENT_TYPE_PATH_GRADIENT)
	{
		guint								lastIndex;
		GdkRGBA								color;

		/* Get last index */
		lastIndex=xfdashboard_gradient_color_get_number_stops(priv->color);

		/* Set color from last color stop */
		xfdashboard_gradient_color_get_stop(priv->color, lastIndex-1, NULL, &color);
		pattern=cairo_pattern_create_rgba(color.red, color.green, color.blue, color.alpha);
	}

	/* Return created pattern */
	return(pattern);
}

/* Draw a single outline with current cairo context (line width, pattern etc.) */
static void _xfdashboard_outline_content_draw_intern(XfdashboardOutlineContent *self,
														cairo_t *inContext,
														gint inWidth,
														gint inHeight,
														gfloat inOffset,
														gboolean inIsGradient)
{
	XfdashboardOutlineContentPrivate		*priv;
	gfloat									penOffset;

	g_return_if_fail(XFDASHBOARD_IS_OUTLINE_CONTENT(self));
	g_return_if_fail(inWidth>0);
	g_return_if_fail(inHeight>0);
	g_return_if_fail(inOffset>=0.0f && inOffset<=self->priv->drawLineWidth);

	priv=self->priv;

	/* Calculate offset for pen width */
	if(inIsGradient) penOffset=0.0f;
		else penOffset=(priv->drawLineWidth / 2.0f);

	/* Set path for rounded borders and corners */
	if((priv->corners & XFDASHBOARD_CORNERS_ALL) &&
		priv->drawRadius>0.0f)
	{
		/* Top-left corner */
		if((priv->corners & XFDASHBOARD_CORNERS_TOP_LEFT) &&
			(priv->borders & XFDASHBOARD_BORDERS_LEFT) &&
			(priv->borders & XFDASHBOARD_BORDERS_TOP))
		{
			cairo_arc(inContext,
						priv->drawRadius+penOffset, priv->drawRadius+penOffset,
						priv->drawRadius-inOffset,
						M_PI, M_PI*1.5f);
			cairo_stroke(inContext);
		}

		/* Top border */
		if(priv->borders & XFDASHBOARD_BORDERS_TOP)
		{
			gfloat		offset1=0.0f;
			gfloat		offset2=0.0f;

			if(priv->corners & XFDASHBOARD_CORNERS_TOP_LEFT) offset1=priv->drawRadius;
			if(priv->corners & XFDASHBOARD_CORNERS_TOP_RIGHT) offset2=priv->drawRadius;

			cairo_move_to(inContext, offset1+penOffset, inOffset+penOffset);
			cairo_line_to(inContext, inWidth-offset2-penOffset, inOffset+penOffset);
			cairo_stroke(inContext);
		}

		/* Top-right corner */
		if((priv->corners & XFDASHBOARD_CORNERS_TOP_RIGHT) &&
			(priv->borders & XFDASHBOARD_BORDERS_TOP) &&
			(priv->borders & XFDASHBOARD_BORDERS_RIGHT))
		{
			cairo_arc(inContext,
						inWidth-priv->drawRadius-penOffset, priv->drawRadius+penOffset,
						priv->drawRadius-inOffset,
						M_PI*1.5f, M_PI*2.0f);
			cairo_stroke(inContext);
			cairo_stroke(inContext);
		}

		/* Right border */
		if(priv->borders & XFDASHBOARD_BORDERS_RIGHT)
		{
			gfloat		offset1=0.0f;
			gfloat		offset2=0.0f;

			if(priv->corners & XFDASHBOARD_CORNERS_TOP_RIGHT) offset1=priv->drawRadius;
			if(priv->corners & XFDASHBOARD_CORNERS_BOTTOM_RIGHT) offset2=priv->drawRadius;

			cairo_move_to(inContext, inWidth-inOffset-penOffset, offset1+penOffset);
			cairo_line_to(inContext, inWidth-inOffset-penOffset, inHeight-offset2-penOffset);
			cairo_stroke(inContext);
		}

		/* Bottom-right corner */
		if((priv->corners & XFDASHBOARD_CORNERS_BOTTOM_RIGHT) &&
			(priv->borders & XFDASHBOARD_BORDERS_RIGHT) &&
			(priv->borders & XFDASHBOARD_BORDERS_BOTTOM))
		{
			cairo_arc(inContext,
						inWidth-priv->drawRadius-penOffset, inHeight-priv->drawRadius-penOffset,
						priv->drawRadius-inOffset,
						0.0f, M_PI*0.5f);
			cairo_stroke(inContext);
		}

		/* Bottom border */
		if(priv->borders & XFDASHBOARD_BORDERS_BOTTOM)
		{
			gfloat		offset1=0.0f;
			gfloat		offset2=0.0f;

			if(priv->corners & XFDASHBOARD_CORNERS_BOTTOM_LEFT) offset1=priv->drawRadius;
			if(priv->corners & XFDASHBOARD_CORNERS_BOTTOM_RIGHT) offset2=priv->drawRadius;

			cairo_move_to(inContext, offset1+penOffset, inHeight-inOffset-penOffset);
			cairo_line_to(inContext, inWidth-offset2-penOffset, inHeight-inOffset-penOffset);
			cairo_stroke(inContext);
		}

		/* Bottom-left corner */
		if((priv->corners & XFDASHBOARD_CORNERS_BOTTOM_LEFT) &&
			(priv->borders & XFDASHBOARD_BORDERS_BOTTOM) &&
			(priv->borders & XFDASHBOARD_BORDERS_LEFT))
		{
			cairo_arc(inContext,
						priv->drawRadius+penOffset, inHeight-priv->drawRadius-penOffset,
						priv->drawRadius-inOffset,
						M_PI*0.5f, M_PI);
			cairo_stroke(inContext);
		}

		/* Left border */
		if(priv->borders & XFDASHBOARD_BORDERS_LEFT)
		{
			gfloat		offset1=0.0f;
			gfloat		offset2=0.0f;

			if(priv->corners & XFDASHBOARD_CORNERS_TOP_LEFT) offset1=priv->drawRadius;
			if(priv->corners & XFDASHBOARD_CORNERS_BOTTOM_LEFT) offset2=priv->drawRadius;

			cairo_move_to(inContext, inOffset+penOffset, offset1+penOffset);
			cairo_line_to(inContext, inOffset+penOffset, inHeight-offset2-penOffset);
			cairo_stroke(inContext);
		}
	}
		/* Set up path for flat lines without rounded corners */
		else
		{
			/* Top border */
			if(priv->borders & XFDASHBOARD_BORDERS_TOP)
			{
				cairo_move_to(inContext, inOffset+penOffset, inOffset+penOffset);
				cairo_line_to(inContext, inWidth-inOffset-penOffset, inOffset+penOffset);
				cairo_stroke(inContext);
			}

			/* Right border */
			if(priv->borders & XFDASHBOARD_BORDERS_RIGHT)
			{
				cairo_move_to(inContext, inWidth-inOffset-penOffset, inOffset+penOffset);
				cairo_line_to(inContext, inWidth-inOffset-penOffset, inHeight-inOffset-penOffset);
				cairo_stroke(inContext);
			}

			/* Bottom border */
			if(priv->borders & XFDASHBOARD_BORDERS_BOTTOM)
			{
				cairo_move_to(inContext, inOffset+penOffset, inHeight-inOffset-penOffset);
				cairo_line_to(inContext, inWidth-inOffset-penOffset, inHeight-inOffset-penOffset);
				cairo_stroke(inContext);
			}

			/* Left border */
			if(priv->borders & XFDASHBOARD_BORDERS_LEFT)
			{
				cairo_move_to(inContext, inOffset+penOffset, inOffset+penOffset);
				cairo_line_to(inContext, inOffset+penOffset, inHeight-inOffset-penOffset);
				cairo_stroke(inContext);
			}
		}
}

/* Simple draw outline function which can use a cairo pattern */
static void _xfdashboard_outline_content_draw_simple(XfdashboardOutlineContent *self,
														cairo_t *inContext,
														gint inWidth,
														gint inHeight)
{
	XfdashboardOutlineContentPrivate		*priv;
	cairo_pattern_t							*pattern;

	g_return_if_fail(XFDASHBOARD_IS_OUTLINE_CONTENT(self));
	g_return_if_fail(inWidth>0);
	g_return_if_fail(inHeight>0);

	priv=self->priv;

	/* Set line width */
	cairo_set_line_width(inContext, priv->drawLineWidth);

	/* Create pattern for line color or gradient */
	pattern=_xfdashboard_outline_content_create_pattern(self, inContext, inWidth, inHeight);

	/* Set line pattern */
	if(pattern) cairo_set_source(inContext, pattern);

	/* Draw outline */
	cairo_set_operator(inContext, CAIRO_OPERATOR_OVER);
	_xfdashboard_outline_content_draw_intern(self, inContext, inWidth, inHeight, 0.0f, FALSE);

	/* Release allocated resources */
	if(pattern) cairo_pattern_destroy(pattern);
}

/* More complex drawing outline function for path gradient colors */
static void _xfdashboard_outline_content_draw_path_gradient(XfdashboardOutlineContent *self,
															cairo_t *inContext,
															gint inWidth,
															gint inHeight)
{
	XfdashboardOutlineContentPrivate		*priv;
	GdkRGBA									progressColor;
	gfloat									offset;
	gdouble									progress;

	g_return_if_fail(XFDASHBOARD_IS_OUTLINE_CONTENT(self));
	g_return_if_fail(inWidth>0);
	g_return_if_fail(inHeight>0);

	priv=self->priv;

	/* Set line width */
	cairo_set_line_width(inContext, 1.0f);

	/* Draw rounded or flat rectangle in 0.5 pixel steps in line width and
	 * in color matching the progress. 0.5 pixel is chosen to mostly ensure
	 * that the lines drawn will slightly overlap to prevent "holes".
	 */
	cairo_set_operator(inContext, CAIRO_OPERATOR_OVER);

	offset=0.0f;
	while(offset<priv->drawLineWidth)
	{
		/* Calculate progress */
		progress=(offset/priv->drawLineWidth);

		/* Interpolate color according to progress */
		xfdashboard_gradient_color_interpolate(priv->color, progress, &progressColor);

		/* Set line color */
		gdk_cairo_set_source_rgba(inContext, &progressColor);

		/* Draw outline */
		_xfdashboard_outline_content_draw_intern(self, inContext, inWidth, inHeight, offset, TRUE);

		/* Adjust offset for next outline to draw */
		offset+=0.5f;
	}

	/* Draw last outline in final color at final position to ensure its visible */
	xfdashboard_gradient_color_interpolate(priv->color, 1.0, &progressColor);
	gdk_cairo_set_source_rgba(inContext, &progressColor);
	_xfdashboard_outline_content_draw_intern(self, inContext, inWidth, inHeight, priv->drawLineWidth, TRUE);
}


/* IMPLEMENTATION: XfdashboardContent */

/* Draw content */
static void _xfdashboard_outline_content_xfdashboard_content_iface_draw(XfdashboardContent *inContent,
																		GtkWidget *inWidget,
																		GtkSnapshot *inSnapshot)
{
	XfdashboardOutlineContent					*self;
	XfdashboardOutlineContentPrivate			*priv;
	gint										w, h;
	cairo_t									*cairoContext;

	g_return_if_fail(XFDASHBOARD_IS_OUTLINE_CONTENT(inContent));
	g_return_if_fail(GTK_IS_WIDGET(inWidget));
	g_return_if_fail(GTK_IS_SNAPSHOT(inSnapshot));

	self=XFDASHBOARD_OUTLINE_CONTENT(inContent);
	priv=self->priv;

	/* Do not draw content if width or height of widget is below 1 pixel as it
	 * does not make sense to draw anything and it may cause trouble (like
	 * crashes) because neither width or height (or both) must be 0 pixels.
	 */
	w=gtk_widget_get_width(inWidget);
	h=gtk_widget_get_height(inWidget);
	if(w<1 || h<1) return;

	/* Get cairo context of widget to draw color into */
	cairoContext=gtk_snapshot_append_cairo(inSnapshot, &GRAPHENE_RECT_INIT(0, 0, w, h));

	/* Depending on color type call draw function */
	cairo_set_operator(cairoContext, CAIRO_OPERATOR_OVER);

	priv->drawLineWidth=floor(priv->width+0.5f);
	priv->drawRadius=MAX(priv->cornersRadius, priv->drawLineWidth);

	switch(xfdashboard_gradient_color_get_gradient_type(priv->color))
	{
		case XFDASHBOARD_GRADIENT_TYPE_SOLID:
		case XFDASHBOARD_GRADIENT_TYPE_LINEAR_GRADIENT:
			_xfdashboard_outline_content_draw_simple(self, cairoContext, w, h);
			break;

		case XFDASHBOARD_GRADIENT_TYPE_PATH_GRADIENT:
			if(priv->drawLineWidth<2) _xfdashboard_outline_content_draw_simple(self, cairoContext, w, h);
				else _xfdashboard_outline_content_draw_path_gradient(self, cairoContext, w, h);
			break;

		default:
			XFDASHBOARD_DEBUG(self, ACTOR,
								"Cannot draw color content of unknown gradient outline type %d for widget of type %s",
								xfdashboard_gradient_color_get_gradient_type(priv->color),
								G_OBJECT_TYPE_NAME(inWidget));
			break;
	}

	/* Release allocated resources*/
	cairo_destroy(cairoContext);
}

/* Interface initialization
 * Set up default functions
 */
static void _xfdashboard_outline_content_xfdashboard_content_iface_init(XfdashboardContentInterface *iface)
{
	iface->draw=_xfdashboard_outline_content_xfdashboard_content_iface_draw;
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_outline_content_dispose(GObject *inObject)
{
	XfdashboardOutlineContent				*self=XFDASHBOARD_OUTLINE_CONTENT(inObject);
	XfdashboardOutlineContentPrivate		*priv=self->priv;

	/* Release allocated resources */
	if(priv->color)
	{
		xfdashboard_gradient_color_free(priv->color);
		priv->color=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_outline_content_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_outline_content_set_property(GObject *inObject,
														guint inPropID,
														const GValue *inValue,
														GParamSpec *inSpec)
{
	XfdashboardOutlineContent		*self=XFDASHBOARD_OUTLINE_CONTENT(inObject);

	switch(inPropID)
	{
		case PROP_COLOR:
			xfdashboard_outline_content_set_color(self, xfdashboard_value_get_gradient_color(inValue));
			break;

		case PROP_WIDTH:
			xfdashboard_outline_content_set_width(self, g_value_get_float(inValue));
			break;

		case PROP_BORDERS:
			xfdashboard_outline_content_set_borders(self, g_value_get_flags(inValue));
			break;

		case PROP_CORNERS:
			xfdashboard_outline_content_set_corners(self, g_value_get_flags(inValue));
			break;

		case PROP_CORNERS_RADIUS:
			xfdashboard_outline_content_set_corners_radius(self, g_value_get_float(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_outline_content_get_property(GObject *inObject,
														guint inPropID,
														GValue *outValue,
														GParamSpec *inSpec)
{
	XfdashboardOutlineContent				*self=XFDASHBOARD_OUTLINE_CONTENT(inObject);
	XfdashboardOutlineContentPrivate		*priv=self->priv;

	switch(inPropID)
	{
		case PROP_COLOR:
			xfdashboard_value_set_gradient_color(outValue, priv->color);
			break;

		case PROP_WIDTH:
			g_value_set_float(outValue, priv->width);
			break;

		case PROP_BORDERS:
			g_value_set_flags(outValue, priv->borders);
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
void xfdashboard_outline_content_class_init(XfdashboardOutlineContentClass *klass)
{
	GObjectClass					*gobjectClass=G_OBJECT_CLASS(klass);

	/* Set up default value for param spec */
	if(G_UNLIKELY(!_xfdashboard_outline_content_default_color))
	{
		_xfdashboard_outline_content_default_color=xfdashboard_gradient_color_from_string("#00000000");
	}

	/* Override functions */
	gobjectClass->dispose=_xfdashboard_outline_content_dispose;
	gobjectClass->set_property=_xfdashboard_outline_content_set_property;
	gobjectClass->get_property=_xfdashboard_outline_content_get_property;

	/* Define properties */
	/**
	 * XfdashboardOutlineContent:color:
	 *
	 * The color of type #XfdashboardGradientColor to draw the outline with.
	 */
	XfdashboardOutlineContentProperties[PROP_COLOR]=
		xfdashboard_param_spec_gradient_color("color",
												"Color",
												"Color to fill background with",
												_xfdashboard_outline_content_default_color,
												G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardOutlineContent:width:
	 *
	 * The width of line used to draw outline in pixels.
	 */
	XfdashboardOutlineContentProperties[PROP_WIDTH]=
		g_param_spec_float("width",
							"Width",
							"Width of line used to draw outline",
							0.0f, G_MAXFLOAT,
							1.0f,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardOutlineContent:borders:
	 *
	 * Determines which sides of border to draw.
	 */
	XfdashboardOutlineContentProperties[PROP_BORDERS]=
		g_param_spec_flags("borders",
							"Borders",
							"Determines which sides of the border to draw",
							XFDASHBOARD_TYPE_BORDERS,
							XFDASHBOARD_BORDERS_ALL,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardOutlineContent:corners:
	 *
	 * Determines which corners are rounded.
	 */
	XfdashboardOutlineContentProperties[PROP_CORNERS]=
		g_param_spec_flags("corners",
							"Corners",
							"Determines which corners are rounded ",
							XFDASHBOARD_TYPE_CORNERS,
							XFDASHBOARD_CORNERS_ALL,
							G_PARAM_WRITABLE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardOutlineContent:corners-radius:
	 *
	 * The radius of rounded corners.
	 */
	XfdashboardOutlineContentProperties[PROP_CORNERS_RADIUS]=
		g_param_spec_float("corners-radius",
							"Corners radius",
							"Radius of rounded corners",
							0.0f, G_MAXFLOAT,
							0.0f,
							G_PARAM_WRITABLE | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardOutlineContentProperties);
}

/* Object initialization
 * Create private structure and set up default values
 */
void xfdashboard_outline_content_init(XfdashboardOutlineContent *self)
{
	XfdashboardOutlineContentPrivate		*priv;

	priv=self->priv=xfdashboard_outline_content_get_instance_private(self);

	/* Set default values */
	priv->color=xfdashboard_gradient_color_copy(_xfdashboard_outline_content_default_color);
	priv->width=1.0f;
	priv->borders=XFDASHBOARD_BORDERS_ALL;
	priv->corners=XFDASHBOARD_CORNERS_ALL;
	priv->cornersRadius=0.0f;
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_outline_content_new:
 *
 * Creates a new #XfdashboardContent to display an outline, optionally with
 * rounded corners and different line widths.
 *
 * Returns: (transfer full): A newly created #XfdashboardContent
 */
XfdashboardContent* xfdashboard_outline_content_new(void)
{
	XfdashboardContent		*content;

	/* Create color content */
	content=XFDASHBOARD_CONTENT(g_object_new(XFDASHBOARD_TYPE_OUTLINE_CONTENT,
												NULL));

	return(content);
}

/**
 * xfdashboard_outline_content_get_width:
 * @self: A #XfdashboardOutlineContent
 *
 * Gets the line width of outline contents at @self.
 *
 * Return value: The line width of outline content
 */
gfloat xfdashboard_outline_content_get_width(XfdashboardOutlineContent *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_OUTLINE_CONTENT(self), 0.0f);

	return(self->priv->width);
}

/**
 * xfdashboard_outline_content_set_width:
 * @self: A #XfdashboardOutlineContent
 * @inWidth: The line width
 *
 * Sets the line width to @inWidth at outline contents at @self.
 */
void xfdashboard_outline_content_set_width(XfdashboardOutlineContent *self, gfloat inWidth)
{
	XfdashboardOutlineContentPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_OUTLINE_CONTENT(self));
	g_return_if_fail(inWidth>=0.0f);

	priv=self->priv;

	/* Set value if changed */
	if(priv->width!=inWidth)
	{
		/* Set value */
		priv->width=inWidth;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardOutlineContentProperties[PROP_WIDTH]);

		/* Force redraw of content */
		xfdashboard_content_invalidate(XFDASHBOARD_CONTENT(self));
	}
}

/**
 * xfdashboard_outline_content_get_color:
 * @self: A #XfdashboardOutlineContent
 *
 * Gets the #XfdashboardGradientColor of outline content at @self.
 *
 * Return value: (transfer none): The gradient color of outline content
 */
const XfdashboardGradientColor* xfdashboard_outline_content_get_color(XfdashboardOutlineContent *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_OUTLINE_CONTENT(self), NULL);

	return(self->priv->color);
}

/**
 * xfdashboard_outline_content_set_color:
 * @self: A #XfdashboardOutlineContent
 * @inColor: The color to set
 *
 * Sets the color of type #XfdashboardGradientColor at outline contents at @self.
 */
void xfdashboard_outline_content_set_color(XfdashboardOutlineContent *self, const XfdashboardGradientColor *inColor)
{
	XfdashboardOutlineContentPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_OUTLINE_CONTENT(self));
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
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardOutlineContentProperties[PROP_COLOR]);

		/* Force redraw of content */
		xfdashboard_content_invalidate(XFDASHBOARD_CONTENT(self));
	}
}

/**
 * xfdashboard_outline_content_get_borders:
 * @self: A #XfdashboardOutlineContent
 *
 * Gets the borders as flags of type #XfdashboardBorders of outline content at
 * @self which should be drawn.
 *
 * Return value: The borders of outline content to draw
 */
XfdashboardBorders xfdashboard_outline_content_get_borders(XfdashboardOutlineContent *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_OUTLINE_CONTENT(self), XFDASHBOARD_BORDERS_NONE);

	return(self->priv->borders);
}

/**
 * xfdashboard_outline_content_set_borders:
 * @self: A #XfdashboardOutlineContent
 * @inBorders: The borders of content to draw
 *
 * Sets the borders of type #XfdashboardBorders at outline contents at @self
 * which should be drawn.
 */
void xfdashboard_outline_content_set_borders(XfdashboardOutlineContent *self, const XfdashboardBorders inBorders)
{
	XfdashboardOutlineContentPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_OUTLINE_CONTENT(self));

	priv=self->priv;

	/* Set value if changed */
	if(priv->borders!=inBorders)
	{
		/* Set value */
		priv->borders=inBorders;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardOutlineContentProperties[PROP_BORDERS]);

		/* Force redraw of content */
		xfdashboard_content_invalidate(XFDASHBOARD_CONTENT(self));
	}
}

/**
 * xfdashboard_outline_content_get_corners:
 * @self: A #XfdashboardOutlineContent
 *
 * Gets the corners as flags of type #XfdashboardCorners of outline content at
 * @self which should be rounded. The radius can be fetched with
 * xfdashboard_outline_content_get_corners_radius().
 *
 * Return value: The corners of outline content which be rounded
 */
XfdashboardCorners xfdashboard_outline_content_get_corners(XfdashboardOutlineContent *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_OUTLINE_CONTENT(self), XFDASHBOARD_CORNERS_NONE);

	return(self->priv->corners);
}

/**
 * xfdashboard_outline_content_set_corners:
 * @self: A #XfdashboardOutlineContent
 * @inCorners: The corners of content to draw rounded
 *
 * Sets the corners of type #XfdashboardCorners at outline contents at @self
 * which should be drawn rounded. The radius of the corners at @inCorners can be
 * set with xfdashboard_outline_content_set_corners_radius().
 */
void xfdashboard_outline_content_set_corners(XfdashboardOutlineContent *self, const XfdashboardCorners inCorners)
{
	XfdashboardOutlineContentPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_OUTLINE_CONTENT(self));

	priv=self->priv;

	/* Set value if changed */
	if(priv->corners!=inCorners)
	{
		/* Set value */
		priv->corners=inCorners;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardOutlineContentProperties[PROP_CORNERS]);

		/* Force redraw of content */
		xfdashboard_content_invalidate(XFDASHBOARD_CONTENT(self));
	}
}

/**
 * xfdashboard_outline_content_get_corners_radius:
 * @self: A #XfdashboardOutlineContent
 *
 * Gets the radius of the rounded corners at outline contents at @self. Which
 * corners of @self are rounded can be fetched with
 * xfdashboard_outline_content_get_corners().
 *
 * Return value: The corners of color content which be rounded
 */
gfloat xfdashboard_outline_content_get_corners_radius(XfdashboardOutlineContent *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_OUTLINE_CONTENT(self), 0.0f);

	return(self->priv->cornersRadius);
}

/**
 * xfdashboard_outline_content_set_corners_radius:
 * @self: A #XfdashboardOutlineContent
 * @inRadius: The radius of rounded corners
 *
 * Sets the radius to @inRadius of the rounded corners at outline contents at
 * @self. Which corners of @self should be drawn rounded can be set with
 * xfdashboard_outline_content_set_corners().
 */
void xfdashboard_outline_content_set_corners_radius(XfdashboardOutlineContent *self, const gfloat inRadius)
{
	XfdashboardOutlineContentPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_OUTLINE_CONTENT(self));
	g_return_if_fail(inRadius>=0.0f);

	priv=self->priv;

	/* Set value if changed */
	if(priv->cornersRadius!=inRadius)
	{
		/* Set value */
		priv->cornersRadius=inRadius;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardOutlineContentProperties[PROP_CORNERS_RADIUS]);

		/* Force redraw of content */
		xfdashboard_content_invalidate(XFDASHBOARD_CONTENT(self));
	}
}
