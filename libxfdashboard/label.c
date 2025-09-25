/*
 * label: A widget representing a label and an icon (both optional)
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
 * SECTION:label
 * @title: Label
 * @short_description: A label
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardLabel is a widget that displays custom text. Optionally it can
 * show an icon at any position with the xfdashboard_label_set_icon_*()
 * function family.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/label.h>

#include <glib/gi18n-lib.h>
#include <math.h>

#include <libxfdashboard/enums.h>
#include <libxfdashboard/image-content.h>
#include <libxfdashboard/param-spec-rgba.h>
#include <libxfdashboard/stylable.h>


/* Define this class in GObject system */
struct _XfdashboardLabelPrivate
{
	/* Properties related */
	gint						spacing;
	XfdashboardLabelStyle		style;

	GtkAlign					iconAlign;
	XfdashboardImageInfo		*imageInfo;
	gboolean					syncIconSize;
	gint						iconSize;
	GtkPositionType				iconPosition;

	GtkAlign					labelAlign;
	PangoFontDescription		*labelFont;
	GdkRGBA						*labelColor;
	PangoEllipsizeMode			labelEllipsize;
	gboolean					isSingleLineMode;
	GtkJustification			labelJustification;

	/* Instance related */
	GtkWidget					*widgetIcon;
	GtkWidget					*widgetLabel;

	gchar						*markupText;
	PangoAttrList				*markupAttrs;

	XfdashboardContent			*imageContent;
	guint						imageContentInvalidateID;
};

G_DEFINE_TYPE_WITH_PRIVATE(XfdashboardLabel,
							xfdashboard_label,
							XFDASHBOARD_TYPE_ACTOR)

/* Properties */
enum
{
	PROP_0,

	PROP_SPACING,
	PROP_STYLE,

	PROP_ICON,
	PROP_SYNC_ICON_SIZE,
	PROP_ICON_SIZE,
	PROP_ICON_POSITION,
	PROP_ICON_ALIGN,

	PROP_TEXT,
	PROP_TEXT_FONT,
	PROP_TEXT_COLOR,
	PROP_TEXT_ELLIPSIZE_MODE,
	PROP_TEXT_SINGLE_LINE,
	PROP_TEXT_JUSTIFY,
	PROP_TEXT_ALIGN,

	PROP_LAST
};

static GParamSpec* XfdashboardLabelProperties[PROP_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Default text color */
static GdkRGBA		_xfdashboard_label_default_text_color={ 0.0f, 0.0f, 0.0f, 1.0f };

/* A locally used structure to represent a rectangle by two X/Y-coordinates */
typedef struct
{
	/* Top-left point */
	gint		x1;
	gint		y1;

	/* Bottom-right point */
	gint		x2;
	gint		y2;
} XfdashboardLabelRect;

/* Update the pango attributes to style text in label */
static void _xfdashboard_label_update_pango_attrs(XfdashboardLabel *self)
{
	XfdashboardLabelPrivate		*priv;
	PangoAttrList				*attrList;
	PangoAttribute				*attr;
	GSList						*markupAttrList;
	GSList						*iter;

	g_return_if_fail(XFDASHBOARD_IS_LABEL(self));

	priv=self->priv;

	/* Create empty attribute list */
	attrList=pango_attr_list_new();

	/* Set font at pango attributes if explicitely set */
	if(priv->labelFont)
	{
		/* Create an empty attribute list if no one was created */
		if(!attrList) attrList=pango_attr_list_new();

		/* Create font description attribute and add to attribute list */
		attr=pango_attr_font_desc_new(priv->labelFont);
		pango_attr_list_insert(attrList, attr);
	}

	/* Add foreground color to color attribute list if not transparent */
	if(gdk_rgba_is_opaque(priv->labelColor))
	{
		attr=pango_attr_foreground_new(priv->labelColor->red * 0xffff, priv->labelColor->green * 0xffff, priv->labelColor->blue * 0xffff);
		pango_attr_list_insert(attrList, attr);

		attr=pango_attr_foreground_alpha_new(priv->labelColor->alpha * 0xffff);
		pango_attr_list_insert(attrList, attr);
	}

	/* Merge pango attributes of parsed markup text into list */
	if(priv->markupAttrs)
	{
		/* Get list of attributes */
		markupAttrList=pango_attr_list_get_attributes(priv->markupAttrs);

		/* Iterate through list of attribute and add a copy of each one */
		for(iter=markupAttrList; iter; iter=g_slist_next(iter))
		{
			/* Skip empty entry (should not happen) */
			if(!iter->data) continue;

			/* Create copy of currently iterated attribute */
			attr=pango_attribute_copy(iter->data);

			/* Add copy of attribute to target attribute list. Use the pango
			 * function pango_attr_list_change() to modify the ranges of the
			 * initial font and color attributes.
			 */
			pango_attr_list_change(attrList, attr);
		}

		/* Release allocated resources */
		g_slist_free_full(markupAttrList, (GDestroyNotify)pango_attribute_destroy);
	}

	/* Set new pango attributes at text box */
	gtk_label_set_attributes(GTK_LABEL(priv->widgetLabel), attrList);
}

/* Determine the effective state of "sync-icon-size" as it can only be handled
 * if it is set and both widgets, icon and label, are visible, i.e. the style of
 * label is "both".
 */
static gboolean _xfdashboard_label_should_sync_icon_size(XfdashboardLabel *self)
{
	XfdashboardLabelPrivate			*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_LABEL(self), FALSE);

	priv=self->priv;

	/* "sync-icon-size" must be set and style must be "both" */
	if(priv->syncIconSize &&
		priv->style==XFDASHBOARD_LABEL_STYLE_BOTH)
	{
		return(TRUE);
	}

	return(FALSE);
}

/* Get orientation (horizontal, vertical) from requested position (left, right,
 * top, bottom).
 */
static GtkOrientation _xfdashboard_label_get_orientation_from_position(XfdashboardLabel *self,
																		GtkPositionType inPosition)
{
	switch(inPosition)
	{
		/* Left and right are horizontal */
		case GTK_POS_LEFT:
		case GTK_POS_RIGHT:
			return(GTK_ORIENTATION_HORIZONTAL);

		/* Top and bottom are vertical */
		case GTK_POS_TOP:
		case GTK_POS_BOTTOM:
			return(GTK_ORIENTATION_VERTICAL);
	}

	/* We should never get here */
	g_assert_not_reached();
}

/* Scale preferred icon size proportional to the requested size in requested
 * orientation. If icon is visible and set, it will return TRUE and set the
 * width and height appropiate. If icon is either not visible or not set, then
 * it will return FALSE and width and height will be set to zero.
 */
static gboolean _xfdashboard_label_get_scaled_icon_size(XfdashboardLabel *self,
														GtkOrientation inOrientation,
														gint inForSize,
														gint *outWidth,
														gint *outHeight)
{
	XfdashboardLabelPrivate			*priv;
	gboolean						success;
	gint							w, h;
	XfdashboardContent				*content;

	g_return_val_if_fail(XFDASHBOARD_IS_LABEL(self), FALSE);

	priv=self->priv;
	content=NULL;

	/* Initialize with no size for icon and fail state */
	w=0;
	h=0;
	success=FALSE;

	/* If icon widget is visible, get the content set at icon widget */
	if(gtk_widget_get_visible(priv->widgetIcon))
	{
		/* Get (image) content of icon widget to determine its size */
		content=xfdashboard_actor_get_content(XFDASHBOARD_ACTOR(priv->widgetIcon));
		if(!XFDASHBOARD_IS_IMAGE_CONTENT(content))
		{
			/* Content is not an image, so set to NULL to prevent to determine
			 * sizes of unsupported content types.
			 */
			 content=NULL;
		}
	}

	/* If we got a content, get its preferred size and scale it */
	if(content &&
		xfdashboard_content_get_preferred_size(content, priv->widgetIcon, &w, &h))
	{
		gfloat					aspect;

		/* Scale icon size to requested size in requested orientation */
		if(inOrientation==GTK_ORIENTATION_HORIZONTAL)
		{
			aspect=((gfloat)w)/((gfloat)h);
			w=inForSize;
			h=w/aspect;
		}
			else
			{
				aspect=((gfloat)h)/((gfloat)w);
				h=inForSize;
				w=h/aspect;
			}

		/* If we get here, getting size of icon succeeded */
		success=TRUE;
	}

	/* Store icon size */
	if(outWidth) *outWidth=w;
	if(outHeight) *outHeight=h;

	/* Return success state */
	return(success);
}

/* Get size of icon if visible and an icon is set. Returns FALSE and sets
 * width and height to zero if icon is either hidden or not set. Returns TRUE
 * if icon is visible and set. The width and height is set icons origin size
 * if icon size synchronisation was turned on or icon size is set to -1.
 * Otherwise the width and height is set to icon size set but keeps the aspect
 * ratio.
 */
static gboolean _xfdashboard_label_get_preferred_icon_size(XfdashboardLabel *self,
															gint *outWidth,
															gint *outHeight)
{
	XfdashboardLabelPrivate			*priv;
	gboolean						success;
	gint							w, h;
	XfdashboardContent				*content;

	g_return_val_if_fail(XFDASHBOARD_IS_LABEL(self), FALSE);

	priv=self->priv;
	content=NULL;

	/* Initialize with no size for icon and fail state */
	w=0;
	h=0;
	success=FALSE;

	/* If icon widget is visible, get the content set at icon widget */
	if(gtk_widget_get_visible(priv->widgetIcon))
	{
		/* Get (image) content of icon widget to determine its size */
		content=xfdashboard_actor_get_content(XFDASHBOARD_ACTOR(priv->widgetIcon));
		if(!XFDASHBOARD_IS_IMAGE_CONTENT(content))
		{
			/* Content is not an image, so set to NULL to prevent to determine
			 * sizes of unsupported content types.
			 */
			 content=NULL;
		}
	}

	/* If we got a content, get its preferred size */
	if(content &&
		xfdashboard_content_get_preferred_size(content, priv->widgetIcon, &w, &h))
	{
		/* If no icon size synchronisation is turned on and icon size is not set
		 * to -1, scale size of content to icon size. Otherwise keep determined
		 * content size unmodified.
		 */
		if(!_xfdashboard_label_should_sync_icon_size(self) &&
			priv->iconSize>=0)
		{
			gfloat					aspect;

			if(w>h)
			{
				aspect=((gfloat)w)/((gfloat)h);
				w=priv->iconSize;
				h=w/aspect;
			}
				else
				{
					aspect=((gfloat)h)/((gfloat)w);
					h=priv->iconSize;
					w=h/aspect;
				}
		}

		/* If we get here, getting size of icon succeeded */
		success=TRUE;
	}

	/* Store icon size */
	if(outWidth) *outWidth=w;
	if(outHeight) *outHeight=h;

	/* Return success state */
	return(success);
}

/* Get minimum and natural sizes of label and icon depending on provided size
 * in provided orientation.
 */
static void _xfdashboard_label_compute_size(XfdashboardLabel *self,
											GtkOrientation inOrientation,
											gint inForSize,
											gint *outMinimumLabelSize,
											gint *outNaturalLabelSize,
											gint *outMinimumIconSize,
											gint *outNaturalIconSize)
{
	XfdashboardLabelPrivate		*priv;
	gint						minLabelSize, naturalLabelSize;
	gint						minIconSize, naturalIconSize;
	gint						iconWidth, iconHeight;
	GtkOrientation				iconOrientation;

	g_return_if_fail(XFDASHBOARD_IS_LABEL(self));
	g_return_if_fail(inForSize>=-1);

	priv=self->priv;
	minLabelSize=naturalLabelSize=0;
	minIconSize=naturalIconSize=0;

	/* Get minimum and natural size of label in orientation */
	gtk_widget_measure(priv->widgetLabel,
						inOrientation,
						inForSize,
						&minLabelSize, &naturalLabelSize,
						NULL, NULL);

	/* If icon synchronisation is turned on, adjust icon size to label size */
	if(_xfdashboard_label_should_sync_icon_size(self))
	{
		/* If orientation of icon is the same as the requested orientation then
		 * we can to determine the minimum and natural size of label in the
		 * opposite orientation and use these values to get minimum and natural
		 * size of icon.
		 */
		iconOrientation=_xfdashboard_label_get_orientation_from_position(self, priv->iconPosition);
		if(iconOrientation==inOrientation)
		{
			GtkOrientation		oppositeOrientation;
			gint				minOppositeLabelSize, naturalOppositeLabelSize;

			/* Get minimum and natural size of label in opposite orientation */
			oppositeOrientation=(inOrientation==GTK_ORIENTATION_HORIZONTAL ? GTK_ORIENTATION_VERTICAL : GTK_ORIENTATION_HORIZONTAL);
			gtk_widget_measure(priv->widgetLabel,
								oppositeOrientation,
								minLabelSize,
								&minOppositeLabelSize, NULL,
								NULL, NULL);
			gtk_widget_measure(priv->widgetLabel,
								oppositeOrientation,
								naturalLabelSize,
								NULL, &naturalOppositeLabelSize,
								NULL, NULL);

			/* Get preferred icon size */
			_xfdashboard_label_get_preferred_icon_size(self, &iconWidth, &iconHeight);

			/* Get minimum size of icon from minimum size of label in opposite
			 * orientation and natural size of icon from natural size of label
			 * in opposite orientation. Scaling icon size depends on orientation
			 * of icon position.
			 */
			if(iconOrientation==GTK_ORIENTATION_HORIZONTAL)
			{
				minIconSize=((gfloat)iconHeight)/((gfloat)iconWidth)*minOppositeLabelSize;
				naturalIconSize=((gfloat)iconHeight)/((gfloat)iconWidth)*naturalOppositeLabelSize;
			}
				else
				{
					minIconSize=((gfloat)iconWidth)/((gfloat)iconHeight)*minOppositeLabelSize;
					naturalIconSize=((gfloat)iconWidth)/((gfloat)iconHeight)*naturalOppositeLabelSize;
				}
		}
			/* Otherwise if orientation of icon is in opposize orientation as
			 * the requested one, use minimum and natural size of label for icon
			 * as well.
			 */
			else
			{
				minIconSize=minLabelSize;
				naturalIconSize=naturalLabelSize;
			} 
	}
		/* If icon synchronisation is turned off, we can return the calculated
		 * icon size unmodified.
		 */
		else
		{
			/* Get minimum and natural size of icon in orientation */
			_xfdashboard_label_get_preferred_icon_size(self, &iconWidth, &iconHeight);
			if(inOrientation==GTK_ORIENTATION_HORIZONTAL)
			{
				minIconSize=iconWidth;
				naturalIconSize=iconWidth;
			}
				else
				{
					minIconSize=iconHeight;
					naturalIconSize=iconHeight;
				}
		}

	/* Store sizes computed */
	if(outMinimumLabelSize) *outMinimumLabelSize=minLabelSize;
	if(outNaturalLabelSize) *outNaturalLabelSize=naturalLabelSize;
	if(outMinimumIconSize) *outMinimumIconSize=minIconSize;
	if(outNaturalIconSize) *outNaturalIconSize=naturalIconSize;
}

/* The image content for icon of label was invalidated */
static void _xfdashboard_label_on_image_content_invalidated(XfdashboardLabel *self, gpointer inUserData)
{
	g_return_if_fail(XFDASHBOARD_IS_LABEL(self));

	/* Queue redraw of label actor */
	xfdashboard_actor_queue_redraw(XFDASHBOARD_ACTOR(self));
}


/* IMPLEMENTATION: XfdashboardActor */

/* Allocate position and size of actor and its children */
static void _xfdashboard_label_allocate(XfdashboardActor *inActor,
										const GtkAllocation *inAllocation,
										gint inBaseline)
{
	XfdashboardLabel			*self;
	XfdashboardLabelPrivate		*priv;
	GtkTextDirection			direction;
	GtkPositionType				iconPosition;
	gint						spacing;
	gint						forSize;
	GtkOrientation				labelIconOrientation;
	GtkRequisition				minLabel, naturalLabel;
	GtkRequisition				minIcon, naturalIcon;
	GtkAllocation				labelAllocation;
	GtkAllocation				iconAllocation;
	XfdashboardLabelRect		boundingBox;
	XfdashboardLabelRect		centerBox;

	g_return_if_fail(XFDASHBOARD_IS_LABEL(inActor));
	g_return_if_fail(inAllocation);
	g_return_if_fail(inBaseline>=-1);

	self=XFDASHBOARD_LABEL(inActor);
	priv=self->priv;

	/* Determine if we need to add spacing between label and icon. If either
	 * icon or label is not visible reset spacing to zero.
	 */
	spacing=priv->spacing;
	if(!gtk_widget_get_visible(priv->widgetIcon) ||
		!gtk_widget_get_visible(priv->widgetLabel))
	{
		spacing=0;
	}

	/* Determine orientation of label and icon */
	labelIconOrientation=_xfdashboard_label_get_orientation_from_position(self, priv->iconPosition);

	/* Adjust icon position temporary depending on text direction */
	direction=gtk_widget_get_direction(GTK_WIDGET(self));
	if(direction==GTK_TEXT_DIR_NONE) direction=gtk_widget_get_default_direction();

	iconPosition=priv->iconPosition;
	if(direction==GTK_TEXT_DIR_RTL)
	{
		switch(iconPosition)
		{
			case GTK_POS_LEFT:
				iconPosition=GTK_POS_RIGHT;
				break;

			case GTK_POS_RIGHT:
				iconPosition=GTK_POS_LEFT;
				break;

			default:
				break;
		}
	}

	/* Get preferred size of text and icon in orientation of request mode of
	 * this widget.
	 */
	switch(gtk_widget_get_request_mode(GTK_WIDGET(self)))
	{
		/* Handle request mode height-for-width (handle constant size as
		 * heigh-for-width as well).
		 */
		case GTK_SIZE_REQUEST_HEIGHT_FOR_WIDTH:
		case GTK_SIZE_REQUEST_CONSTANT_SIZE:
			/* Reduce allocation width by spacing if icon position is horizontal
			 * orientation.
			 */
			forSize=inAllocation->width;
			if(labelIconOrientation==GTK_ORIENTATION_HORIZONTAL) forSize-=spacing;

			/* Get height for (reduced) allocation width of label and icon */
			_xfdashboard_label_compute_size(self, GTK_ORIENTATION_VERTICAL, forSize, &minLabel.height, &naturalLabel.height, &minIcon.height, &naturalIcon.height);

			/* Get real width for determined heights of each one, the label and
			 * the icon.
			 */
			_xfdashboard_label_compute_size(self, GTK_ORIENTATION_HORIZONTAL, naturalLabel.height, &minLabel.width, &naturalLabel.width, NULL, NULL);

			if(!_xfdashboard_label_should_sync_icon_size(self) ||
				labelIconOrientation==GTK_ORIENTATION_VERTICAL)
			{
				_xfdashboard_label_get_scaled_icon_size(self, GTK_ORIENTATION_VERTICAL, minIcon.height, &minIcon.width, NULL);
				if(minIcon.width>forSize) _xfdashboard_label_get_scaled_icon_size(self, GTK_ORIENTATION_HORIZONTAL, forSize, &minIcon.width, &minIcon.height);

				_xfdashboard_label_get_scaled_icon_size(self, GTK_ORIENTATION_VERTICAL, naturalIcon.height, &naturalIcon.width, NULL);
				if(naturalIcon.width>forSize) _xfdashboard_label_get_scaled_icon_size(self, GTK_ORIENTATION_HORIZONTAL, forSize, &naturalIcon.width, &naturalIcon.height);
			}
				else
				{
					_xfdashboard_label_get_scaled_icon_size(self, GTK_ORIENTATION_VERTICAL, minLabel.height, &minIcon.width, &minIcon.height);
					_xfdashboard_label_get_scaled_icon_size(self, GTK_ORIENTATION_VERTICAL, naturalLabel.height, &naturalIcon.width, &naturalIcon.height);
				}
			break;

		/* Handle request mode width-for-height */
		case GTK_SIZE_REQUEST_WIDTH_FOR_HEIGHT:
			/* Reduce allocation height by spacing if icon position is vertical
			 * orientation.
			 */
			forSize=inAllocation->height;
			if(labelIconOrientation==GTK_ORIENTATION_VERTICAL) forSize-=spacing;

			/* Get width for (reduced) allocation height of label and icon */
			_xfdashboard_label_compute_size(self, GTK_ORIENTATION_HORIZONTAL, forSize, &minLabel.width, &naturalLabel.width, &minIcon.width, &naturalIcon.width);

			/* Get real height for determined widths of each one, the label and
			 * the icon.
			 */
			_xfdashboard_label_compute_size(self, GTK_ORIENTATION_VERTICAL, naturalLabel.width, &minLabel.height, &naturalLabel.height, NULL, NULL);

			if(!_xfdashboard_label_should_sync_icon_size(self) ||
				labelIconOrientation==GTK_ORIENTATION_HORIZONTAL)
			{
				_xfdashboard_label_get_scaled_icon_size(self, GTK_ORIENTATION_HORIZONTAL, minIcon.width, NULL, &minIcon.height);
				if(minIcon.width>forSize) _xfdashboard_label_get_scaled_icon_size(self, GTK_ORIENTATION_VERTICAL, forSize, &minIcon.width, &minIcon.height);

				_xfdashboard_label_get_scaled_icon_size(self, GTK_ORIENTATION_HORIZONTAL, naturalIcon.width, NULL, &naturalIcon.height);
				if(naturalIcon.width>forSize) _xfdashboard_label_get_scaled_icon_size(self, GTK_ORIENTATION_VERTICAL, forSize, &naturalIcon.width, &naturalIcon.height);
			}
				else
				{
					_xfdashboard_label_get_scaled_icon_size(self, GTK_ORIENTATION_HORIZONTAL, minLabel.width, &minIcon.width, &minIcon.height);
					_xfdashboard_label_get_scaled_icon_size(self, GTK_ORIENTATION_HORIZONTAL, naturalLabel.width, &naturalIcon.width, &naturalIcon.height);
				}
			break;
	}

	/* If label is not visible, reset its minimum and natural to zero for
	 * further calculations.
	 */
	if(!gtk_widget_get_visible(priv->widgetLabel))
	{
		minLabel.width=minLabel.height=0;
		naturalLabel.width=naturalLabel.height=0;
	}
	
	/* If icon is not visible, reset its minimum and natural to zero for further
	 * calculations.
	 */
	if(!gtk_widget_get_visible(priv->widgetIcon))
	{
		minIcon.width=minIcon.height=0;
		naturalIcon.width=naturalIcon.height=0;
	}

	/* Calculate allocation of label if visible but we prefer that the icon is
	 * fully visible over the label.
	 */
	labelAllocation.x=labelAllocation.y=0;
	labelAllocation.width=labelAllocation.height=0;

	if(gtk_widget_get_visible(priv->widgetLabel))
	{
		if(labelIconOrientation==GTK_ORIENTATION_HORIZONTAL)
		{
			labelAllocation.width=inAllocation->width-naturalIcon.width;
			labelAllocation.width-=spacing;
			labelAllocation.width=MAX(0, labelAllocation.width);
			labelAllocation.width=MIN(naturalLabel.width, labelAllocation.width);

			labelAllocation.height=MAX(0, naturalLabel.height);
			labelAllocation.height=MIN(naturalLabel.height, inAllocation->height);
		}
			else
			{
				labelAllocation.width=MAX(0, naturalLabel.width);
				labelAllocation.width=MIN(naturalLabel.width, inAllocation->width);

				labelAllocation.height=inAllocation->height-naturalIcon.height;
				labelAllocation.height-=spacing;
				labelAllocation.height=MAX(0, labelAllocation.height);
				labelAllocation.height=MIN(naturalLabel.height, labelAllocation.height);
			}
	}

	/* Calculate allocation of icon if visible */
	iconAllocation.x=iconAllocation.y=0;
	iconAllocation.width=iconAllocation.height=0;

	if(gtk_widget_get_visible(priv->widgetIcon))
	{
		iconAllocation.width=naturalIcon.width;
		iconAllocation.height=naturalIcon.height;
	}

	/* Move allocation of label and icon depending on icon position if both are
	 * visible. If any is not visible then use the allocation calculated so far
	 * as they are at origin (0,0) coordiante.
	 */
	if(gtk_widget_get_visible(priv->widgetLabel) &&
		gtk_widget_get_visible(priv->widgetIcon))
	{
		switch(iconPosition)
		{
			case GTK_POS_LEFT:
				iconAllocation.x=labelAllocation.x-spacing-iconAllocation.width;
				iconAllocation.y=labelAllocation.y+((labelAllocation.height-iconAllocation.height)/2);
				break;

			case GTK_POS_RIGHT:
				iconAllocation.x=labelAllocation.x+labelAllocation.width+spacing;
				iconAllocation.y=labelAllocation.y+((labelAllocation.height-iconAllocation.height)/2);
				break;

			case GTK_POS_TOP:
				iconAllocation.x=labelAllocation.x+((labelAllocation.width-iconAllocation.width)/2);
				iconAllocation.y=labelAllocation.y-spacing-iconAllocation.height;
				break;

			case GTK_POS_BOTTOM:
				iconAllocation.x=labelAllocation.x+((labelAllocation.width-iconAllocation.width)/2);
				iconAllocation.y=labelAllocation.y+labelAllocation.height+spacing;
				break;
		}
	}

	/* Calculate bounding box of visible widgets */
	boundingBox.x1=boundingBox.y1=G_MAXINT;
	boundingBox.x2=boundingBox.y2=-G_MAXINT;

	if(gtk_widget_get_visible(priv->widgetLabel))
	{
		boundingBox.x1=MIN(boundingBox.x1, labelAllocation.x);
		boundingBox.y1=MIN(boundingBox.y1, labelAllocation.y);
		boundingBox.x2=MAX(boundingBox.x2, (labelAllocation.x+labelAllocation.width));
		boundingBox.y2=MAX(boundingBox.y2, (labelAllocation.y+labelAllocation.height));
	}

	if(gtk_widget_get_visible(priv->widgetIcon))
	{
		boundingBox.x1=MIN(boundingBox.x1, iconAllocation.x);
		boundingBox.y1=MIN(boundingBox.y1, iconAllocation.y);
		boundingBox.x2=MAX(boundingBox.x2, (iconAllocation.x+iconAllocation.width));
		boundingBox.y2=MAX(boundingBox.y2, (iconAllocation.y+iconAllocation.height));
	}

	/* Align the visible widgets in available space and orientation, expand if
	 * necessary and set allocation of visible widgets.
	 */
	if(gtk_widget_compute_expand(GTK_WIDGET(self), GTK_ORIENTATION_HORIZONTAL))
	{
		centerBox.x1=0;
		centerBox.x2=inAllocation->width;
	}
		else
		{
			centerBox.x1=(inAllocation->width-(boundingBox.x2-boundingBox.x1))/2;
			centerBox.x2=centerBox.x1+(boundingBox.x2-boundingBox.x1);
		}

	if(gtk_widget_compute_expand(GTK_WIDGET(self), GTK_ORIENTATION_VERTICAL))
	{
		centerBox.y1=0;
		centerBox.y2=inAllocation->height;
	}
		else
		{
			centerBox.y1=(inAllocation->height-(boundingBox.y2-boundingBox.y1))/2;
			centerBox.y2=centerBox.y1+(boundingBox.y2-boundingBox.y1);
		}

	if(gtk_widget_get_visible(priv->widgetLabel))
	{
		/* Align label horizontal if icon-label orientation is vertical */
		if(labelIconOrientation==GTK_ORIENTATION_VERTICAL)
		{
			switch(priv->labelAlign)
			{
				case GTK_ALIGN_START:
					labelAllocation.x=centerBox.x1;
					break;

				case GTK_ALIGN_END:
					labelAllocation.x=(centerBox.x2-labelAllocation.width);
					break;

				default:
					labelAllocation.x=((centerBox.x1+centerBox.x2)/2)-(labelAllocation.width/2);
					break;
			}
		}
			else labelAllocation.x=centerBox.x1+(labelAllocation.x-boundingBox.x1);

		if(direction==GTK_TEXT_DIR_RTL) labelAllocation.x=inAllocation->width-((boundingBox.x2-boundingBox.x1)-labelAllocation.x);
		labelAllocation.x+=inAllocation->x;

		/* Align label vertically if icon-label orientation is horizontal */
		if(labelIconOrientation==GTK_ORIENTATION_HORIZONTAL)
		{
			switch(priv->labelAlign)
			{
				case GTK_ALIGN_START:
					labelAllocation.y=centerBox.y1+inAllocation->y;
					break;
					
				case GTK_ALIGN_END:
					labelAllocation.y=(centerBox.y2-labelAllocation.height)+inAllocation->y;
					break;

				default:
					labelAllocation.y=((centerBox.y1+centerBox.y2)/2)-(labelAllocation.height/2)+inAllocation->y;
					break;
			}
		}
			else labelAllocation.y=centerBox.y1+(labelAllocation.y-boundingBox.y1)+inAllocation->y;

		/* Set (aligned) allocation at label */
		gtk_widget_size_allocate(priv->widgetLabel, &labelAllocation, inBaseline);
	}

	if(gtk_widget_get_visible(priv->widgetIcon))
	{
		/* Align icon horizontal if icon-label orientation is vertical */
		if(labelIconOrientation==GTK_ORIENTATION_VERTICAL)
		{
			switch(priv->iconAlign)
			{
				case GTK_ALIGN_START:
					iconAllocation.x=centerBox.x1;
					break;

				case GTK_ALIGN_END:
					iconAllocation.x=(centerBox.x2-iconAllocation.width);
					break;

				default:
					iconAllocation.x=((centerBox.x1+centerBox.x2)/2)-(iconAllocation.width/2);
					break;
			}
		}
			else iconAllocation.x=centerBox.x1+(iconAllocation.x-boundingBox.x1);

		if(direction==GTK_TEXT_DIR_RTL) iconAllocation.x=inAllocation->width-((boundingBox.x2-boundingBox.x1)-iconAllocation.x);
		iconAllocation.x+=inAllocation->x;

		/* Align icon vertically if icon-label orientation is horizontal */
		if(labelIconOrientation==GTK_ORIENTATION_HORIZONTAL)
		{
			switch(priv->iconAlign)
			{
				case GTK_ALIGN_START:
					iconAllocation.y=centerBox.y1+inAllocation->y;
					break;

				case GTK_ALIGN_END:
					iconAllocation.y=(centerBox.y2-iconAllocation.height)+inAllocation->y;
					break;

				default:
					iconAllocation.y=((centerBox.y1+centerBox.y2)/2)-(iconAllocation.height/2)+inAllocation->y;
					break;
			}
		}
			else iconAllocation.y=centerBox.y1+(iconAllocation.y-boundingBox.y1)+inAllocation->y;

		/* Set (aligned) allocation at icon */
		gtk_widget_size_allocate(priv->widgetIcon, &iconAllocation, inBaseline);
	}
}

/* Get preferred height of widget */
static void _xfdashboard_label_get_preferred_height(XfdashboardActor *inActor,
													gint inForWidth,
													gint *outMinimumHeight,
													gint *outNaturalHeight)
{
	XfdashboardLabel			*self;
	XfdashboardLabelPrivate		*priv;
	gint						minHeight, naturalHeight;
	gint						minIconHeight, naturalIconHeight;
	gint						minLabelHeight, naturalLabelHeight;
	gint						spacing;

	g_return_if_fail(XFDASHBOARD_IS_LABEL(inActor));

	self=XFDASHBOARD_LABEL(inActor);
	priv=self->priv;

	/* Initialize sizes */
	minHeight=naturalHeight=0;
	minIconHeight=naturalIconHeight=0;
	minLabelHeight=naturalLabelHeight=0;
	spacing=priv->spacing;

	/* Calculate sizes for label and icon */
	_xfdashboard_label_compute_size(self,
									GTK_ORIENTATION_VERTICAL,
									inForWidth,
									&minLabelHeight,
									&naturalLabelHeight,
									&minIconHeight,
									&naturalIconHeight);

	/* Calculate minimum and natural size of this widget. Also add spacing if
	 * orientation is left or right but only if both icon and label are visible.
	 */
	if(!gtk_widget_get_visible(priv->widgetLabel) ||
		!gtk_widget_get_visible(priv->widgetIcon))
	{
		spacing=0;
	}

	switch(priv->iconPosition)
	{
		case GTK_POS_TOP:
		case GTK_POS_BOTTOM:
			minHeight=minLabelHeight+minIconHeight+spacing;
			naturalHeight=naturalLabelHeight+naturalIconHeight+spacing;
			break;

		default:
			minHeight=MAX(minLabelHeight, minIconHeight);
			naturalHeight=MAX(naturalLabelHeight, naturalIconHeight);
			break;
	}

	/* Store sizes computed */
	if(outMinimumHeight) *outMinimumHeight=minHeight;
	if(outNaturalHeight) *outNaturalHeight=naturalHeight;
}

/* Get preferred width of widget */
static void _xfdashboard_label_get_preferred_width(XfdashboardActor *inActor,
													gint inForHeight,
													gint *outMinimumWidth,
													gint *outNaturalWidth)
{
	XfdashboardLabel			*self;
	XfdashboardLabelPrivate		*priv;
	gint						minWidth, naturalWidth;
	gint						minLabelWidth, naturalLabelWidth;
	gint						minIconWidth, naturalIconWidth;
	gint						spacing;

	g_return_if_fail(XFDASHBOARD_IS_LABEL(inActor));

	self=XFDASHBOARD_LABEL(inActor);
	priv=self->priv;

	/* Initialize sizes */
	minWidth=naturalWidth=0;
	minLabelWidth=naturalLabelWidth=0;
	minIconWidth=naturalIconWidth=0;
	spacing=priv->spacing;

	/* Calculate sizes for label and icon */
	_xfdashboard_label_compute_size(self,
									GTK_ORIENTATION_HORIZONTAL,
									inForHeight,
									&minLabelWidth,
									&naturalLabelWidth,
									&minIconWidth,
									&naturalIconWidth);

	/* Calculate minimum and natural size of this widget. Also add spacing if
	 * orientation is left or right but only if both icon and label are visible.
	 */
	if(!gtk_widget_get_visible(priv->widgetLabel) ||
		!gtk_widget_get_visible(priv->widgetIcon))
	{
		spacing=0;
	}

	switch(priv->iconPosition)
	{
		case GTK_POS_LEFT:
		case GTK_POS_RIGHT:
			minWidth=minLabelWidth+minIconWidth+spacing;
			naturalWidth=naturalLabelWidth+naturalIconWidth+spacing;
			break;

		default:
			minWidth=MAX(minLabelWidth, minIconWidth);
			naturalWidth=MAX(naturalLabelWidth, naturalIconWidth);
			break;
	}

	/* Store sizes computed */
	if(outMinimumWidth) *outMinimumWidth=minWidth;
	if(outNaturalWidth) *outNaturalWidth=naturalWidth;
}


/* IMPLEMENTATION: GtkWidget */

/* Show all children of this widget */
static void _xfdashboard_label_show(GtkWidget *inWidget)
{
	XfdashboardLabel			*self;
	XfdashboardLabelPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_LABEL(inWidget));

	self=XFDASHBOARD_LABEL(inWidget);
	priv=self->priv;

	/* Show icon widget if style includes icon, otherwise hide */
	if(priv->style==XFDASHBOARD_LABEL_STYLE_ICON ||
		priv->style==XFDASHBOARD_LABEL_STYLE_BOTH)
	{
		gtk_widget_set_visible(priv->widgetIcon, TRUE);
	}
		else gtk_widget_set_visible(priv->widgetIcon, FALSE);

	/* Show text widget if style includes text, otherwise hide */
	if(priv->style==XFDASHBOARD_LABEL_STYLE_TEXT ||
		priv->style==XFDASHBOARD_LABEL_STYLE_BOTH)
	{
		gtk_widget_set_visible(priv->widgetLabel, TRUE);
	}
		else gtk_widget_set_visible(priv->widgetLabel, FALSE);

	/* Chain up to get default signal handler to do its work */
	GTK_WIDGET_CLASS(xfdashboard_label_parent_class)->show(inWidget);
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_label_dispose(GObject *inObject)
{
	XfdashboardLabel			*self=XFDASHBOARD_LABEL(inObject);
	XfdashboardLabelPrivate		*priv=self->priv;

	/* Release our allocated variables */
	if(priv->imageContent)
	{
		if(priv->imageContentInvalidateID)
		{
			g_signal_handler_disconnect(priv->imageContent, priv->imageContentInvalidateID);
			priv->imageContentInvalidateID=0;
		}

		g_object_unref(priv->imageContent);
		priv->imageContent=NULL;

		xfdashboard_actor_set_content(XFDASHBOARD_ACTOR(priv->widgetIcon), NULL);
	}

	if(priv->imageInfo)
	{
		xfdashboard_image_info_unref(priv->imageInfo);
		priv->imageInfo=NULL;
	}

	if(priv->labelFont)
	{
		pango_font_description_free(priv->labelFont);
		priv->labelFont=NULL;
	}

	if(priv->labelColor)
	{
		gdk_rgba_free(priv->labelColor);
		priv->labelColor=NULL;
	}

	if(priv->markupAttrs)
	{
		pango_attr_list_unref(priv->markupAttrs);
		priv->markupAttrs=NULL;
	}

	if(priv->markupText)
	{
		g_free(priv->markupText);
		priv->markupText=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_label_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_label_set_property(GObject *inObject,
											guint inPropID,
											const GValue *inValue,
											GParamSpec *inSpec)
{
	XfdashboardLabel			*self=XFDASHBOARD_LABEL(inObject);
	
	switch(inPropID)
	{
		case PROP_SPACING:
			xfdashboard_label_set_spacing(self, g_value_get_int(inValue));
			break;

		case PROP_STYLE:
			xfdashboard_label_set_style(self, g_value_get_enum(inValue));
			break;

		case PROP_ICON:
			xfdashboard_label_set_icon(self, xfdashboard_value_get_image_info(inValue));
			break;

		case PROP_SYNC_ICON_SIZE:
			xfdashboard_label_set_sync_icon_size(self, g_value_get_boolean(inValue));
			break;

		case PROP_ICON_SIZE:
			xfdashboard_label_set_icon_size(self, g_value_get_int(inValue));
			break;

		case PROP_ICON_POSITION:
			xfdashboard_label_set_icon_position(self, g_value_get_enum(inValue));
			break;

		case PROP_ICON_ALIGN:
			xfdashboard_label_set_icon_align(self, g_value_get_enum(inValue));
			break;

		case PROP_TEXT:
			xfdashboard_label_set_text(self, g_value_get_string(inValue));
			break;

		case PROP_TEXT_FONT:
			xfdashboard_label_set_font(self, g_value_get_boxed(inValue));
			break;

		case PROP_TEXT_COLOR:
			xfdashboard_label_set_text_color(self, g_value_get_boxed(inValue));
			break;

		case PROP_TEXT_ELLIPSIZE_MODE:
			xfdashboard_label_set_ellipsize_mode(self, g_value_get_enum(inValue));
			break;

		case PROP_TEXT_SINGLE_LINE:
			xfdashboard_label_set_single_line_mode(self, g_value_get_boolean(inValue));
			break;

		case PROP_TEXT_JUSTIFY:
			xfdashboard_label_set_text_justification(self, g_value_get_enum(inValue));
			break;

		case PROP_TEXT_ALIGN:
			xfdashboard_label_set_text_align(self, g_value_get_enum(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_label_get_property(GObject *inObject,
											guint inPropID,
											GValue *outValue,
											GParamSpec *inSpec)
{
	XfdashboardLabel			*self=XFDASHBOARD_LABEL(inObject);
	XfdashboardLabelPrivate		*priv=self->priv;

	switch(inPropID)
	{
		case PROP_SPACING:
			g_value_set_int(outValue, priv->spacing);
			break;

		case PROP_STYLE:
			g_value_set_enum(outValue, priv->style);
			break;

		case PROP_ICON:
			xfdashboard_value_set_image_info(outValue, priv->imageInfo);
			break;

		case PROP_SYNC_ICON_SIZE:
			g_value_set_boolean(outValue, priv->syncIconSize);
			break;

		case PROP_ICON_SIZE:
			g_value_set_int(outValue, priv->iconSize);
			break;

		case PROP_ICON_POSITION:
			g_value_set_enum(outValue, priv->iconPosition);
			break;

		case PROP_ICON_ALIGN:
			g_value_set_enum(outValue, priv->iconAlign);
			break;

		case PROP_TEXT:
			g_value_set_string(outValue, gtk_label_get_label(GTK_LABEL(priv->widgetLabel)));
			break;

		case PROP_TEXT_FONT:
			g_value_set_boxed(outValue, priv->labelFont);
			break;

		case PROP_TEXT_COLOR:
			g_value_set_boxed(outValue, priv->labelColor);
			break;

		case PROP_TEXT_ELLIPSIZE_MODE:
			g_value_set_enum(outValue, priv->labelEllipsize);
			break;

		case PROP_TEXT_SINGLE_LINE:
			g_value_set_boolean(outValue, priv->isSingleLineMode);
			break;

		case PROP_TEXT_JUSTIFY:
			g_value_set_enum(outValue, priv->labelJustification);
			break;

		case PROP_TEXT_ALIGN:
			g_value_set_enum(outValue, priv->labelAlign);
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
static void xfdashboard_label_class_init(XfdashboardLabelClass *klass)
{
	XfdashboardActorClass		*actorClass=XFDASHBOARD_ACTOR_CLASS(klass);
	GtkWidgetClass				*widgetClass=GTK_WIDGET_CLASS(klass);
	GObjectClass				*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	actorClass->allocate=_xfdashboard_label_allocate;
	actorClass->get_preferred_width=_xfdashboard_label_get_preferred_width;
	actorClass->get_preferred_height=_xfdashboard_label_get_preferred_height;

	widgetClass->show=_xfdashboard_label_show;

	gobjectClass->dispose=_xfdashboard_label_dispose;
	gobjectClass->set_property=_xfdashboard_label_set_property;
	gobjectClass->get_property=_xfdashboard_label_get_property;

	/* Define properties */
	/**
	 * XfdashboardLabel:spacing:
	 *
	 * The space in pixels between text and icon. It will only applied if label
	 * shows both: text and icon.
	 */
	XfdashboardLabelProperties[PROP_SPACING]=
		g_param_spec_int("spacing",
							"Spacing",
							"Spacing between text and icon",
							0, G_MAXINT,
							0,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_CONSTRUCT);

	/**
	 * XfdashboardLabel:label-style:
	 *
	 * Determines if text or icon or both of label should be displayed.
	 */
	XfdashboardLabelProperties[PROP_STYLE]=
		g_param_spec_enum("label-style",
							"Label style",
							"Whether to show text or icon or both of label",
							XFDASHBOARD_TYPE_LABEL_STYLE,
							XFDASHBOARD_LABEL_STYLE_TEXT,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_CONSTRUCT);

	/**
	* XfdashboardLabel:icon:
	*
	* The image info used to load and to display as icon of label.
	*/
	XfdashboardLabelProperties[PROP_ICON]=
		xfdashboard_param_spec_image_info("icon",
											"Icon",
											"The image info for the icon",
											G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardLabel:sync-icon-size:
	 *
	 * Whether to synchronize icon size with text size.
	 */
	XfdashboardLabelProperties[PROP_SYNC_ICON_SIZE]=
		g_param_spec_boolean("sync-icon-size",
								"Synchronize icon size",
								"Synchronize icon size with text size",
								TRUE,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardLabel:icon-size:
	 *
	 * The size in pixels of icon (if type of image info is icon) used at image
	 * info which is loaded and displayed as icon of label.
	 */
	XfdashboardLabelProperties[PROP_ICON_SIZE]=
		g_param_spec_int("icon-size",
							"Icon size",
							"Size of icon if image info type is icon",
							-1, G_MAXINT,
							16,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardLabel:icon-position:
	 *
	 * The position of icon to text.
	 */
	XfdashboardLabelProperties[PROP_ICON_POSITION]=
		g_param_spec_enum("icon-position",
							"Icon position",
							"Position of icon to label",
							GTK_TYPE_POSITION_TYPE,
							GTK_POS_LEFT,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_CONSTRUCT);

	/**
	 * XfdashboardLabel:icon-align:
	 *
	 * How to position icon in available space and in opposition orientation as
	 * the icon-to-label orientation, i.e. how to position icon horizontally if
	 * icon position is top or bottom which means the icon-to-label orientation
	 * is vertical.. Only GTK_ALIGN_START and GTK_ALIGN_END are handled and all
	 * other values are treated as GTK_ALIGN_CENTER.
	 */
	XfdashboardLabelProperties[PROP_ICON_ALIGN]=
		g_param_spec_enum("icon-align",
							"Icon align",
							"Position of icon in available space in opposite orientation",
							GTK_TYPE_ALIGN,
							GTK_ALIGN_FILL,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_CONSTRUCT);

	/**
	 * XfdashboardLabel:text:
	 *
	 * The text of label which can be marked up with the Pango text markup
	 * language.
	 */
	XfdashboardLabelProperties[PROP_TEXT]=
		g_param_spec_string("text",
							"Label text",
							"Text of label",
							N_(""),
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardLabel:font:
	 *
	 * The font of label as font description in string representation.
	 * See xfdashboard_label_get_font() and xfdashboard_label_set_font() for
	 * more information. 
	 */
	XfdashboardLabelProperties[PROP_TEXT_FONT]=
		g_param_spec_boxed("font",
							"Font",
							"Font of label",
							PANGO_TYPE_FONT_DESCRIPTION,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardLabel:color:
	 *
	 * The foreground color of label.
	 */
	XfdashboardLabelProperties[PROP_TEXT_COLOR]=
		xfdashboard_param_spec_rgba("text-color",
									"Text color",
									"Text color of label",
									&_xfdashboard_label_default_text_color,
									G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardLabel:ellipsize-mode:
	 *
	 * The preferred place to ellipsize the string, if the label does not have
	 * enough room to display the entire string.
	 */
	XfdashboardLabelProperties[PROP_TEXT_ELLIPSIZE_MODE]=
		g_param_spec_enum("ellipsize-mode",
							"Ellipsize mode",
							"Mode of ellipsize if text in label is too long",
							PANGO_TYPE_ELLIPSIZE_MODE,
							PANGO_ELLIPSIZE_MIDDLE,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardLabel:single-line:
	 *
	 * Whether the label is in a single line or can be in one or multiple lines.
	 */
	XfdashboardLabelProperties[PROP_TEXT_SINGLE_LINE]=
		g_param_spec_boolean("single-line",
								"Single line",
								"Flag to determine if text can only be in one or multiple lines",
								TRUE,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardLabel:text-justify:
	 *
	 * The alignment of the lines in the text of the label relative to each other.
	 */
	XfdashboardLabelProperties[PROP_TEXT_JUSTIFY]=
		g_param_spec_enum("text-justify",
							"Text justify",
							"Justification (line alignment) of label",
							GTK_TYPE_JUSTIFICATION,
							GTK_JUSTIFY_LEFT,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardLabel:text-align:
	 *
	 * How to position text in available space and in opposition orientation as
	 * the icon-to-label orientation, i.e. how to position text horizontally if
	 * icon position is top or bottom which means the icon-to-label orientation
	 * is vertical.. Only GTK_ALIGN_START and GTK_ALIGN_END are handled and all
	 * other values are treated as GTK_ALIGN_CENTER.
	 */
	XfdashboardLabelProperties[PROP_TEXT_ALIGN]=
		g_param_spec_enum("text-align",
							"Text align",
							"Position of label in available space in opposite orientation",
							GTK_TYPE_ALIGN,
							GTK_ALIGN_FILL,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_CONSTRUCT);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardLabelProperties);

	/* Define stylable properties */
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardLabelProperties[PROP_SPACING]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardLabelProperties[PROP_STYLE]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardLabelProperties[PROP_ICON]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardLabelProperties[PROP_SYNC_ICON_SIZE]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardLabelProperties[PROP_ICON_SIZE]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardLabelProperties[PROP_ICON_POSITION]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardLabelProperties[PROP_ICON_ALIGN]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardLabelProperties[PROP_TEXT]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardLabelProperties[PROP_TEXT_FONT]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardLabelProperties[PROP_TEXT_COLOR]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardLabelProperties[PROP_TEXT_ELLIPSIZE_MODE]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardLabelProperties[PROP_TEXT_SINGLE_LINE]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardLabelProperties[PROP_TEXT_JUSTIFY]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardLabelProperties[PROP_TEXT_ALIGN]);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_label_init(XfdashboardLabel *self)
{
	XfdashboardLabelPrivate	*priv;

	priv=self->priv=xfdashboard_label_get_instance_private(self);

	/* Set up default values */
	priv->spacing=0;
	priv->style=-1;
	priv->syncIconSize=TRUE;
	priv->iconSize=16;
	priv->iconPosition=-1;
	priv->labelFont=NULL;
	priv->labelColor=gdk_rgba_copy(&_xfdashboard_label_default_text_color);
	priv->labelEllipsize=PANGO_ELLIPSIZE_MIDDLE;
	priv->isSingleLineMode=TRUE;
	priv->labelJustification=GTK_JUSTIFY_LEFT;
	priv->markupText=g_strdup("");
	priv->markupAttrs=NULL;
	priv->iconAlign=GTK_ALIGN_FILL;
	priv->labelAlign=GTK_ALIGN_FILL;
	priv->imageContent=NULL;
	priv->imageContentInvalidateID=0;

	/* Set up this widget */
	gtk_widget_set_sensitive(GTK_WIDGET(self), TRUE);

	/* Create widgets */
	priv->widgetIcon=xfdashboard_actor_new();
	xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(priv->widgetIcon), "icon");
	xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), priv->widgetIcon);
	gtk_widget_set_sensitive(priv->widgetIcon, FALSE);

	priv->widgetLabel=gtk_label_new(NULL);
	gtk_widget_add_css_class(priv->widgetLabel, "label");
	xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), priv->widgetLabel);
	gtk_widget_set_sensitive(priv->widgetLabel, FALSE);
	gtk_label_set_selectable(GTK_LABEL(priv->widgetLabel), FALSE);
	gtk_label_set_wrap(GTK_LABEL(priv->widgetLabel), TRUE);
	gtk_label_set_single_line_mode(GTK_LABEL(priv->widgetLabel), priv->isSingleLineMode);
	gtk_label_set_ellipsize(GTK_LABEL(priv->widgetLabel), priv->labelEllipsize);

	/* Update style of label */
	_xfdashboard_label_update_pango_attrs(self);
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_label_new:
 *
 * Creates a new empty label.
 *
 * Returns: (transfer full): A newly #XfdashboardLabel
 */
GtkWidget* xfdashboard_label_new(void)
{
	return(g_object_new(XFDASHBOARD_TYPE_LABEL,
						"text", N_(""),
						"label-style", XFDASHBOARD_LABEL_STYLE_TEXT,
						NULL));
}

/**
 * xfdashboard_label_new_with_text:
 * @inText: The text of the label
 *
 * Creates a new label displaying only the given text at @inText. The text can
 * be marked up with the Pango text markup language.
 *
 * Returns: (transfer full): A newly #XfdashboardLabel displaying a label
 */
GtkWidget* xfdashboard_label_new_with_text(const gchar *inText)
{
	return(g_object_new(XFDASHBOARD_TYPE_LABEL,
						"text", inText,
						"label-style", XFDASHBOARD_LABEL_STYLE_TEXT,
						NULL));
}

/**
 * xfdashboard_label_new_with_icon:
 * @inImageInfo: A #XfdashboardImageInfo
 *
 * Creates a new label displaying an icon or image as specified at @inImageInfo.
 *
 * Returns: (transfer full): A newly #XfdashboardLabel displaying an icon
 */
GtkWidget* xfdashboard_label_new_with_icon(XfdashboardImageInfo *inImageInfo)
{
	return(g_object_new(XFDASHBOARD_TYPE_LABEL,
						"icon", inImageInfo,
						"label-style", XFDASHBOARD_LABEL_STYLE_ICON,
						NULL));
}

/**
 * xfdashboard_label_new_full:
 * @inText: The text of the label
 * @inImageInfo: A #XfdashboardImageInfo
 *
 * Creates a new label displaying the given text at @inText and an icon or image
 * as specified at @inImageInfo. The text can be marked up with the Pango text
 * markup language.
 *
 * Returns: (transfer full): A newly #XfdashboardLabel displaying a label and
 *   an icon
 */
GtkWidget* xfdashboard_label_new_full(const gchar *inText, XfdashboardImageInfo *inImageInfo)
{
	return(g_object_new(XFDASHBOARD_TYPE_LABEL,
						"text", inText,
						"icon", inImageInfo,
						"label-style", XFDASHBOARD_LABEL_STYLE_BOTH,
						NULL));
}

/**
 * xfdashboard_label_get_spacing:
 * @self: A #XfdashboardLabel
 *
 * Gets the spacing in pixels at @self between icon and label.
 *
 * Returns: The spacing between label and icon
 */
gint xfdashboard_label_get_spacing(XfdashboardLabel *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_LABEL(self), 0);

	return(self->priv->spacing);
}

/**
 * xfdashboard_label_set_spacing:
 * @self: A #XfdashboardLabel
 * @inSpacing: The spacing between label and icon in pixels
 *
 * Sets the spacing @inSpacing in pixels at @self used between icon and label.
 */
void xfdashboard_label_set_spacing(XfdashboardLabel *self, const gint inSpacing)
{
	XfdashboardLabelPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_LABEL(self));
	g_return_if_fail(inSpacing>=0);

	priv=self->priv;

	/* Set value if changed */
	if(priv->spacing!=inSpacing)
	{
		/* Set value */
		priv->spacing=inSpacing;
		xfdashboard_actor_queue_resize(XFDASHBOARD_ACTOR(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardLabelProperties[PROP_SPACING]);
	}
}

/**
 * xfdashboard_label_get_style:
 * @self: A #XfdashboardLabel
 *
 * Gets style of label at @self.
 *
 * Returns: The style of label of type #XfdashboardLabelStyle
 */
XfdashboardLabelStyle xfdashboard_label_get_style(XfdashboardLabel *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_LABEL(self), XFDASHBOARD_LABEL_STYLE_TEXT);

	return(self->priv->style);
}

/**
 * xfdashboard_label_set_style:
 * @self: A #XfdashboardLabel
 * @inStyle: The style of type #XfdashboardLabelStyle
 *
 * Sets the style of label at @self to @inStyle to display either a label or an
 * icon or both.
 */
void xfdashboard_label_set_style(XfdashboardLabel *self, const XfdashboardLabelStyle inStyle)
{
	XfdashboardLabelPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_LABEL(self));

	priv=self->priv;

	/* Set value if changed */
	if(priv->style!=inStyle)
	{
		/* Set value */
		priv->style=inStyle;

		/* Show widgets depending on style */
		if(priv->style==XFDASHBOARD_LABEL_STYLE_TEXT ||
			priv->style==XFDASHBOARD_LABEL_STYLE_BOTH)
		{
			gtk_widget_set_visible(priv->widgetLabel, TRUE);
		}
			else gtk_widget_set_visible(priv->widgetLabel, FALSE);

		if(priv->style==XFDASHBOARD_LABEL_STYLE_ICON ||
			priv->style==XFDASHBOARD_LABEL_STYLE_BOTH)
		{
			gtk_widget_set_visible(priv->widgetIcon, TRUE);
		}
			else gtk_widget_set_visible(priv->widgetIcon, FALSE);

		xfdashboard_actor_queue_resize(XFDASHBOARD_ACTOR(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardLabelProperties[PROP_STYLE]);
	}
}

/**
 * xfdashboard_label_get_icon:
 * @self: A #XfdashboardLabel
 *
 * Gets image info for icon used at @self.
 *
 * Returns: The image info of type #XfdashboardImageInfo
 */
XfdashboardImageInfo* xfdashboard_label_get_icon(XfdashboardLabel *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_LABEL(self), NULL);

	return(self->priv->imageInfo);
}

/**
 * xfdashboard_label_set_icon:
 * @self: A #XfdashboardLabel
 * @inImageInfo: A #XfdashboardImageInfo for icon
 *
 * Sets the icon at @self from image info at @inImageInfo.
 *
 * If @inImageInfo is %NULL, the icon will be cleared and no icon will be
 * displayed.
 */
void xfdashboard_label_set_icon(XfdashboardLabel *self, XfdashboardImageInfo *inImageInfo)
{
	XfdashboardLabelPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_LABEL(self));

	priv=self->priv;

	/* Set value if changed */
	if(!xfdashboard_image_info_equal(priv->imageInfo, inImageInfo))
	{
		/* Release old values and unset content */
		if(priv->imageInfo)
		{
			/* Release image info */
			xfdashboard_image_info_unref(priv->imageInfo);
			priv->imageInfo=NULL;
		}

		if(priv->imageContent)
		{
			/* Release and disconnect signals from image content */
			if(priv->imageContentInvalidateID)
			{
				g_signal_handler_disconnect(priv->imageContent, priv->imageContentInvalidateID);
				priv->imageContentInvalidateID=0;
			}

			g_object_unref(priv->imageContent);
			priv->imageContent=NULL;

			/* Unset content at icon actor */
			xfdashboard_actor_set_content(XFDASHBOARD_ACTOR(priv->widgetIcon), NULL);
		}

		/* Set new value and set up content */
		if(inImageInfo)
		{
			/* Create image info */
			priv->imageInfo=xfdashboard_image_info_ref(inImageInfo);

			/* Create image content and connect signal */
			priv->imageContent=xfdashboard_image_content_new(inImageInfo);

			priv->imageContentInvalidateID=
				g_signal_connect_swapped(priv->imageContent,
											"invalidate",
											G_CALLBACK(_xfdashboard_label_on_image_content_invalidated),
											self);

			/* Set content at icon actor */
			xfdashboard_actor_set_content(XFDASHBOARD_ACTOR(priv->widgetIcon), priv->imageContent);
		}

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardLabelProperties[PROP_ICON]);
	}
}

/**
 * xfdashboard_label_get_icon_size:
 * @self: A #XfdashboardLabel
 *
 * Gets size of icon in pixels of label at @self.
 *
 * Returns: The size of icon
 */
gint xfdashboard_label_get_icon_size(XfdashboardLabel *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_LABEL(self), 0);

	return(self->priv->iconSize);
}

/**
 * xfdashboard_label_set_icon_size:
 * @self: A #XfdashboardLabel
 * @inSize: The size of icon in pixels or -1 to default to original size
 *
 * Sets size of icon of label at @self to @inSize pixels. If -1 is passed, the
 * icon will not scaled to a requested size but the original size of icon is
 * used.
 */
void xfdashboard_label_set_icon_size(XfdashboardLabel *self, gint inSize)
{
	XfdashboardLabelPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_LABEL(self));
	g_return_if_fail(inSize==-1 || inSize>0);

	priv=self->priv;

	/* Set value if changed */
	if(priv->iconSize!=inSize)
	{
		/* Set value */
		priv->iconSize=inSize;
		xfdashboard_actor_queue_resize(XFDASHBOARD_ACTOR(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardLabelProperties[PROP_ICON_SIZE]);
	}
}

/**
 * xfdashboard_label_get_sync_icon_size:
 * @self: A #XfdashboardLabel
 *
 * Whether the size of icon will be synchronized with size of label at @self.
 *
 * Returns: %TRUE if icon size will be synchronized, otherwise %FALSE
 */
gboolean xfdashboard_label_get_sync_icon_size(XfdashboardLabel *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_LABEL(self), FALSE);

	return(self->priv->syncIconSize);
}

/**
 * xfdashboard_label_set_sync_icon_size:
 * @self: A #XfdashboardLabel
 * @inSync: %TRUE if icon size should be synchronized or %FALSE if not
 *
 * If @inSync is %TRUE, the size of icon at @self will be synchronized with
 * the size of label. If @inSync is %FALSE the icon size set with function
 * xfdashboard_label_set_icon_size() will be used instead.
 */
void xfdashboard_label_set_sync_icon_size(XfdashboardLabel *self, gboolean inSync)
{
	XfdashboardLabelPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_LABEL(self));

	priv=self->priv;

	/* Set value if changed */
	if(priv->syncIconSize!=inSync)
	{
		/* Set value */
		priv->syncIconSize=inSync;
		xfdashboard_actor_queue_resize(XFDASHBOARD_ACTOR(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardLabelProperties[PROP_SYNC_ICON_SIZE]);
	}
}

/**
 * xfdashboard_label_get_icon_position:
 * @self: A #XfdashboardLabel
 *
 * Gets the position of the icon relative to the text inside the label at @self.
 *
 * Returns: The position of icon of type #GtkPositionType
 */
GtkPositionType xfdashboard_label_get_icon_position(XfdashboardLabel *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_LABEL(self), GTK_POS_LEFT);

	return(self->priv->iconPosition);
}

/**
 * xfdashboard_label_set_icon_position:
 * @self: A #XfdashboardLabel
 * @inPosition: The position of icon of type #GtkPositionType
 *
 * Sets the position of the icon relative to the text inside the label at @self
 * to provided position at @inPosition.
 */
void xfdashboard_label_set_icon_position(XfdashboardLabel *self, const GtkPositionType inPosition)
{
	XfdashboardLabelPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_LABEL(self));

	priv=self->priv;

	/* Set value if changed */
	if(priv->iconPosition!=inPosition)
	{
		/* Set value */
		priv->iconPosition=inPosition;

		xfdashboard_actor_queue_resize(XFDASHBOARD_ACTOR(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardLabelProperties[PROP_ICON_POSITION]);
	}
}

/**
 * xfdashboard_label_get_icon_align:
 * @self: A #XfdashboardLabel
 *
 * Gets the alignment of the icon widget at @self in available space and in
 * opposition orientation as the icon-to-label orientation.
 *
 * Returns: The alignment of icon of type #GtkAlign
 */
GtkAlign xfdashboard_label_get_icon_align(XfdashboardLabel *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_LABEL(self), GTK_ALIGN_FILL);

	return(self->priv->iconAlign);
}

/**
 * xfdashboard_label_set_icon_align:
 * @self: A #XfdashboardLabel
 * @inAlign: The alignment of type äGtkAlign
 *
 * Sets the alignment of icon widget at label at @self. That means how to
 * position the icon widget in available space and in opposition orientation as
 * the icon-to-label orientation, i.e. how to position icon horizontally if
 * icon position is top or bottom which means the icon-to-label orientation
 * is vertical.. Only GTK_ALIGN_START and GTK_ALIGN_END are handled and all
 * other values are treated as GTK_ALIGN_CENTER.
 */
void xfdashboard_label_set_icon_align(XfdashboardLabel *self, const GtkAlign inAlign)
{
	XfdashboardLabelPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_LABEL(self));

	priv=self->priv;

	/* Set value if changed */
	if(priv->iconAlign!=inAlign)
	{
		/* Set value */
		priv->iconAlign=inAlign;

		xfdashboard_actor_queue_redraw(XFDASHBOARD_ACTOR(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardLabelProperties[PROP_ICON_ALIGN]);
	}
}

/**
 * xfdashboard_label_get_text:
 * @self: A #XfdashboardLabel
 *
 * Gets the text of label at @self.
 *
 * Returns: The text of label
 */
const gchar* xfdashboard_label_get_text(XfdashboardLabel *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_LABEL(self), NULL);

	return(self->priv->markupText);
}

/**
 * xfdashboard_label_set_text:
 * @self: A #XfdashboardLabel
 * @inMarkupText: The text to set at label
 *
 * Sets the text to display of label at @self. The text can be marked up with
 * the Pango text markup language.
 */
void xfdashboard_label_set_text(XfdashboardLabel *self, const gchar *inMarkupText)
{
	XfdashboardLabelPrivate		*priv;
	PangoAttrList				*markupAttrs;
	gchar						*plainText;
	GError						*error;

	g_return_if_fail(XFDASHBOARD_IS_LABEL(self));

	priv=self->priv;
	markupAttrs=NULL;
	plainText=NULL;
	error=NULL;

	/* If markup text is NULL, set empty string */
	if(!inMarkupText) inMarkupText="";

	/* Set value if changed */
	if(!priv->markupText ||
		g_strcmp0(priv->markupText, inMarkupText)!=0)
	{
		/* Parse markup text and get plain text and the pango attribute list */
		if(!pango_parse_markup(inMarkupText,
								-1,
								0,
								&markupAttrs,
								&plainText,
								NULL,
								&error))
		{
			/* Show critical warning at console */
			g_critical("Cannot parse markup to set text at label: %s",
						error && error->message ? error->message : "Unknown error");

			/* Release allocated resources */
			if(error!=NULL) g_error_free(error);

			return;
		}

		/* Release old values */
		if(priv->markupAttrs)
		{
			pango_attr_list_unref(priv->markupAttrs);
			priv->markupAttrs=NULL;
		}

		if(priv->markupText)
		{
			g_free(priv->markupText);
			priv->markupText=NULL;
		}

		/* Set new values */
		priv->markupText=g_strdup(inMarkupText);
		priv->markupAttrs=markupAttrs;

		/* Set plain text at label and update pango attributes list at label */
		gtk_label_set_text(GTK_LABEL(priv->widgetLabel), plainText);
		_xfdashboard_label_update_pango_attrs(self);

		/* Release allocated resources not needed anymore */
		g_free(plainText);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardLabelProperties[PROP_TEXT]);
	}
}

/**
 * xfdashboard_label_set_text_va:
 * @self: A #XfdashboardLabel
 * @inFormat: A standard printf() format string for text
 * @...: The parameters to insert into the text format string
 *
 * Set the formatted text as specified in @inFormat and its parameters as text
 * at @self.
 */
void xfdashboard_label_set_text_va(XfdashboardLabel *self, const gchar *inFormat, ...)
{
	gchar		*text;
	va_list		args;

	g_return_if_fail(XFDASHBOARD_IS_LABEL(self));

	/* Build formatted text to set */
	va_start(args, inFormat);
	text=g_strdup_vprintf(inFormat, args);
	va_end(args);

	/* Set formatted text */
	xfdashboard_label_set_text(self, text);

	/* Release allocated resources */
	g_free(text);
}

/**
 * xfdashboard_label_get_font:
 * @self: A #XfdashboardLabel
 *
 * Gets the explicitely set font of label at @self.
 *
 * Returns: (nullable): The font of type #PangoFontDescription explicitely set
 *   at label or %NULL if the default font is used.
 */
PangoFontDescription* xfdashboard_label_get_font(XfdashboardLabel *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_LABEL(self), NULL);

	return(self->priv->labelFont);
}

/**
 * xfdashboard_label_set_font:
 * @self: A #XfdashboardLabel
 * @inFontDescription: The font description
 *
 * Set the font of label at @self to the font description at @inFontDescription.
 * If @inFontDescription is %NULL, the default font will be used.
 */
void xfdashboard_label_set_font(XfdashboardLabel *self, PangoFontDescription *inFontDescription)
{
	XfdashboardLabelPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_LABEL(self));

	priv=self->priv;

	/* Set value if changed */
	if(priv->labelFont!=inFontDescription ||
		(inFontDescription &&
			priv->labelFont &&
			!pango_font_description_equal(inFontDescription, priv->labelFont)))
	{
		/* Set value */
		if(priv->labelFont)
		{
			pango_font_description_free(priv->labelFont);
			priv->labelFont=NULL;
		}

		if(inFontDescription)
		{
			priv->labelFont=pango_font_description_copy(inFontDescription);
		}

		/* Update attributes at label widget to apply new color attribute lists
		 * and to queue a redraw of actor.
		 */
		_xfdashboard_label_update_pango_attrs(self);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardLabelProperties[PROP_TEXT_FONT]);
	}
}

/**
 * xfdashboard_label_get_text_color:
 * @self: A #XfdashboardLabel
 *
 * Gets the foreground color of label at @self.
 *
 * Returns: The foreground color of label
 */
const GdkRGBA* xfdashboard_label_get_text_color(XfdashboardLabel *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_LABEL(self), NULL);

	return(self->priv->labelColor);
}

/**
 * xfdashboard_label_set_text_color:
 * @self: A #XfdashboardLabel
 * @inColor: The foreground color to set
 *
 * Set the foreground color of label at @self to @inColor.
 */
void xfdashboard_label_set_text_color(XfdashboardLabel *self, const GdkRGBA *inColor)
{
	XfdashboardLabelPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_LABEL(self));
	g_return_if_fail(inColor);

	priv=self->priv;

	/* Set value if changed */
	if(!priv->labelColor ||
		!gdk_rgba_equal(inColor, priv->labelColor))
	{
		/* Set value */
		if(priv->labelColor) gdk_rgba_free(priv->labelColor);
		priv->labelColor=gdk_rgba_copy(inColor);

		/* Update attributes at label widget to apply new color attribute lists
		 * and to queue a redraw of actor.
		 */
		_xfdashboard_label_update_pango_attrs(self);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardLabelProperties[PROP_TEXT_COLOR]);
	}
}

/**
 * xfdashboard_label_set_ellipsize_mode:
 * @self: A #XfdashboardLabel
 *
 * Gets the mode how to ellipsize the text at label at @self if there is not
 * enough space to render the entire string.
 *
 * Returns: The ellipsize mode of type #PangoEllipsizeMode
 */
PangoEllipsizeMode xfdashboard_label_get_ellipsize_mode(XfdashboardLabel *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_LABEL(self), PANGO_ELLIPSIZE_NONE);

	return(self->priv->labelEllipsize);
}

/**
 * xfdashboard_label_set_ellipsize_mode:
 * @self: A #XfdashboardLabel
 * @inMode: A #PangoEllipsizeMode
 *
 * Sets the mode used to ellipsize (add an ellipsis: "...") to the text 
 * if there is not enough space to render the entire string to @inMode
 * at label at @self.
 */
void xfdashboard_label_set_ellipsize_mode(XfdashboardLabel *self, const PangoEllipsizeMode inMode)
{
	XfdashboardLabelPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_LABEL(self));

	priv=self->priv;

	/* Set value if changed */
	if(priv->labelEllipsize!=inMode)
	{
		/* Set value */
		priv->labelEllipsize=inMode;

		gtk_label_set_ellipsize(GTK_LABEL(priv->widgetLabel), priv->labelEllipsize);
		xfdashboard_actor_queue_resize(XFDASHBOARD_ACTOR(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardLabelProperties[PROP_TEXT_ELLIPSIZE_MODE]);
	}
}

/**
 * xfdashboard_label_get_single_line_mode:
 * @self: A #XfdashboardLabel
 *
 * Returns if the label at @self is in single line mode.
 *
 * Returns: %TRUE if label is in single line mode and displays only one line or
 *   %FALSE if label shows one or more lines.
 */
gboolean xfdashboard_label_get_single_line_mode(XfdashboardLabel *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_LABEL(self), FALSE);

	return(self->priv->isSingleLineMode);
}

/**
 * xfdashboard_label_set_single_line_mode:
 * @self: A #XfdashboardLabel
 * @inSingleLineMode: %TRUE if the label should be in single line mode
 *
 * Sets whether the label at @self is in single line mode. If %TRUE is passed
 * at @inSingleLineMode then the label will one show one line. Pass %FALSE to
 * allow one or more lines.
 */
void xfdashboard_label_set_single_line_mode(XfdashboardLabel *self, const gboolean inSingleLineMode)
{
	XfdashboardLabelPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_LABEL(self));

	priv=self->priv;

	/* Set value if changed */
	if(priv->isSingleLineMode!=inSingleLineMode)
	{
		/* Set value */
		priv->isSingleLineMode=inSingleLineMode;

		gtk_label_set_single_line_mode(GTK_LABEL(priv->widgetLabel), priv->isSingleLineMode);
		xfdashboard_actor_queue_resize(XFDASHBOARD_ACTOR(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardLabelProperties[PROP_TEXT_SINGLE_LINE]);
	}
}

/**
 * xfdashboard_label_get_text_justification:
 * @self: A #XfdashboardLabel
 *
 * Returns the alignment of the lines relative to each other from label
 * at @self.
 *
 * Returns: The text justification of type #GtkJustification
 */
GtkJustification xfdashboard_label_get_text_justification(XfdashboardLabel *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_LABEL(self), GTK_JUSTIFY_LEFT);

	return(self->priv->labelJustification);
}

/**
 * xfdashboard_label_set_text_justification:
 * @self: A #XfdashboardLabel
 * @inJustification: The text justification of type #GtkJustification
 *
 * Sets the alignment of the lines in the text to @inJustification of the label
 * at @self relative to each other. It has no effects on labels containing only
 * a single line.
 */
void xfdashboard_label_set_text_justification(XfdashboardLabel *self, const GtkJustification inJustification)
{
	XfdashboardLabelPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_LABEL(self));

	priv=self->priv;

	/* Set value if changed */
	if(priv->labelJustification!=inJustification)
	{
		/* Set value */
		priv->labelJustification=inJustification;

		gtk_label_set_justify(GTK_LABEL(priv->widgetLabel), priv->labelJustification);

		/* Queue resize/relayout */
		xfdashboard_actor_queue_resize(XFDASHBOARD_ACTOR(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardLabelProperties[PROP_TEXT_JUSTIFY]);
	}
}

/**
 * xfdashboard_label_get_text_align:
 * @self: A #XfdashboardLabel
 *
 * Gets the alignment of the text widget at @self in available space and in
 * opposition orientation as the icon-to-label orientation.
 *
 * Returns: The alignment of icon of type #GtkAlign
 */
GtkAlign xfdashboard_label_get_text_align(XfdashboardLabel *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_LABEL(self), GTK_ALIGN_FILL);

	return(self->priv->labelAlign);
}

/**
 * xfdashboard_label_set_text_align:
 * @self: A #XfdashboardLabel
 * @inAlign: The alignment of type äGtkAlign
 *
 * Sets the alignment of text widget at label at @self. That means how to
 * position the text widget in available space and in opposition orientation as
 * the icon-to-label orientation, i.e. how to position icon horizontally if
 * icon position is top or bottom which means the icon-to-label orientation
 * is vertical.. Only GTK_ALIGN_START and GTK_ALIGN_END are handled and all
 * other values are treated as GTK_ALIGN_CENTER.
 */
void xfdashboard_label_set_text_align(XfdashboardLabel *self, const GtkAlign inAlign)
{
	XfdashboardLabelPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_LABEL(self));

	priv=self->priv;

	/* Set value if changed */
	if(priv->labelAlign!=inAlign)
	{
		/* Set value */
		priv->labelAlign=inAlign;

		xfdashboard_actor_queue_redraw(XFDASHBOARD_ACTOR(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardLabelProperties[PROP_TEXT_ALIGN]);
	}
}
