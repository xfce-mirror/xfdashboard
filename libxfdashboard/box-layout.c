/*
 * box-layout: A layout manager for arranging children in a single row or column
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
 * SECTION:box-layout
 * @short_description: A layout manager arranging children on a single row or
 *   column
 * @include: libxfdashboard/libxfdashboard.h
 *
 * The #XfdashboardBoxLayout layout manager is a layout manager arranging
 * children on a single row or column.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/box-layout.h>

#include <glib/gi18n-lib.h>
#include <math.h>

#include <libxfdashboard/actor.h>
#include <libxfdashboard/utils.h>


/* Define this class in GObject system */
struct _XfdashboardBoxLayoutPrivate
{
	/* Properties related */
	gboolean				homogeneous;
	gint					spacing;
	GtkOrientation			orientation;

	/* Instance related */
	GtkWidget				*widget;
};

G_DEFINE_TYPE_WITH_PRIVATE(XfdashboardBoxLayout,
							xfdashboard_box_layout,
							XFDASHBOARD_TYPE_LAYOUT_MANAGER)

/* Properties */
enum
{
	PROP_0,

	PROP_ORIENTATION,
	PROP_HOMOGENEOUS,
	PROP_SPACING,

	PROP_LAST
};

static GParamSpec* XfdashboardBoxLayoutProperties[PROP_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Update widgets's request mode depending on orientation */
static void _xfdashboard_box_layout_orientation_updated(XfdashboardBoxLayout *self)
{
	XfdashboardBoxLayoutPrivate		*priv;
	GtkSizeRequestMode				requestMode;

	g_return_if_fail(XFDASHBOARD_IS_BOX_LAYOUT(self));

	priv=self->priv;

	/* We set up request mode of widget depending on current orientation,
	 * if an actor was set as container widget.
	 */
	if(priv->widget && XFDASHBOARD_IS_ACTOR(priv->widget))
	{
		/* Determine request mode */
		if(priv->orientation==GTK_ORIENTATION_VERTICAL) requestMode=GTK_SIZE_REQUEST_HEIGHT_FOR_WIDTH;
			else requestMode=GTK_SIZE_REQUEST_WIDTH_FOR_HEIGHT;

		/* Set actor's request mode */
		xfdashboard_actor_set_request_mode(XFDASHBOARD_ACTOR(priv->widget), requestMode);
	}
}

/* Count visible and to-expand children */
static void _xfdashboard_box_layout_count_visible_and_expand_children(XfdashboardBoxLayout *self,
																		GtkWidget *inWidget,
																		gint *outVisibleChildren,
																		gint *outExpandChildren)
{
	XfdashboardBoxLayoutPrivate				*priv;
	GtkWidget								*child;

	g_return_if_fail(XFDASHBOARD_IS_BOX_LAYOUT(self));
	g_return_if_fail(GTK_IS_WIDGET(inWidget));
	g_return_if_fail(outVisibleChildren!=NULL);
	g_return_if_fail(outExpandChildren!=NULL);

	priv=self->priv;

	/* Initialize counters */
	*outVisibleChildren=0;
	*outExpandChildren=0;

	/* Iterate through children and count visible and to-expand children */
	for(child=gtk_widget_get_first_child(priv->widget); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Skip hidden widgets */
		if(!xfdashboard_actor_should_layout(GTK_WIDGET(child))) continue;

		/* Count visible widget */
		*outVisibleChildren+=1;

		/* Check if widget should be expanded in requested orientation */
		if(gtk_widget_compute_expand(child, priv->orientation))
		{
			/* Count to-expand widget */
			*outExpandChildren+=1;
		}
	}
}

/* Get preferred size in orientation, i.e. width request of horizontal box */
static void _xfdashboard_box_layout_get_preferred_size_for_orientation(XfdashboardBoxLayout *self,
																		GtkWidget *inWidget,
																		gint inForSize,
																		gint *outMinimumSize,
																		gint *outNaturalSize)
{
	XfdashboardBoxLayoutPrivate		*priv;
	gint							minimumSize;
	gint							naturalSize;
	GtkWidget						*child;
	gint							numberChildren;
	gint							childMinimumSize;
	gint							childNaturalSize;

	g_return_if_fail(XFDASHBOARD_IS_BOX_LAYOUT(self));
	g_return_if_fail(GTK_IS_WIDGET(inWidget));

	priv=self->priv;
	minimumSize=0;
	naturalSize=0;
	numberChildren=0;

	/* Iterate through children of widget and get preferred size in opposite
	 * direction of visible ones.
	 */
	for(child=gtk_widget_get_first_child(priv->widget); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Skip invisible children */
		if(!xfdashboard_actor_should_layout(GTK_WIDGET(child))) continue;

		/* Count visible children */
		numberChildren++;

		/* Get preferred size of child in opposite direction */
		childMinimumSize=0;
		childNaturalSize=0;
		gtk_widget_measure(child, priv->orientation, inForSize, &childMinimumSize, &childNaturalSize, NULL, NULL);

		/* Determine new minimum and natural size of the widget */
		minimumSize+=childMinimumSize;
		naturalSize+=childNaturalSize;
	}

	/* Apply spacing if more than one child is visible */
	if(numberChildren>1)
	{
		minimumSize+=priv->spacing*(numberChildren-1);
		naturalSize+=priv->spacing*(numberChildren-1);
	}

	/* Store result */
	if(outMinimumSize) *outMinimumSize=minimumSize;
	if(outNaturalSize) *outNaturalSize=naturalSize;
}

/* Get base size in opposite direction of orientation, i.e. preferred width or
 * height without a specific height or width.
 */
static void _xfdashboard_box_layout_get_base_size_for_opposite_orientation(XfdashboardBoxLayout *self,
																			GtkWidget *inWidget,
																			gint *outMinimumSize,
																			gint *outNaturalSize)
{
	XfdashboardBoxLayoutPrivate		*priv;
	gint							minimumSize;
	gint							naturalSize;
	GtkOrientation					oppositeOrientation;
	GtkWidget						*child;
	gint							numberChildren;
	gint							childMinimumSize;
	gint							childNaturalSize;

	g_return_if_fail(XFDASHBOARD_IS_BOX_LAYOUT(self));
	g_return_if_fail(GTK_IS_WIDGET(inWidget));

	priv=self->priv;
	minimumSize=0;
	naturalSize=0;
	numberChildren=0;

	/* Get opposite direction */
	if(priv->orientation==GTK_ORIENTATION_HORIZONTAL) oppositeOrientation=GTK_ORIENTATION_VERTICAL;
		else oppositeOrientation=GTK_ORIENTATION_HORIZONTAL;

	/* Iterate through children of widget and get preferred size in opposite
	 * direction of visible ones.
	 */
	for(child=gtk_widget_get_first_child(priv->widget); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Skip invisible children */
		if(!xfdashboard_actor_should_layout(GTK_WIDGET(child))) continue;

		/* Count visible children */
		numberChildren++;

		/* Get preferred size of child in opposite direction */
		childMinimumSize=0;
		childNaturalSize=0;
		gtk_widget_measure(child, oppositeOrientation, -1, &childMinimumSize, &childNaturalSize, NULL, NULL);

		/* Determine new minimum and natural size of the widget */
		minimumSize=MAX(minimumSize, childMinimumSize);
		naturalSize=MAX(naturalSize, childNaturalSize);
	}

	/* Store result */
	if(outMinimumSize) *outMinimumSize=minimumSize;
	if(outNaturalSize) *outNaturalSize=naturalSize;
}

/* Get preferred size in opposite direction of orientation for requested size */
static void _xfdashboard_box_layout_get_preferred_size_for_opposite_orientation(XfdashboardBoxLayout *self,
																				GtkWidget *inWidget,
																				gint inForSize,
																				gint *outMinimumSize,
																				gint *outNaturalSize)
{
	XfdashboardBoxLayoutPrivate		*priv;
	gint							minimumSize;
	gint							naturalSize;
	GtkOrientation					oppositeOrientation;
	gint							numberVisibleChildren;
	gint							numberExpandingChildren;
	GtkRequestedSize				*sizes;
	gint							size;
	gint							i;
	GtkWidget						*child;
	gint							extraSpace;
	gint							numberExtraWidgets;
	gint							childMinimumSize;
	gint							childNaturalSize;

	g_return_if_fail(XFDASHBOARD_IS_BOX_LAYOUT(self));
	g_return_if_fail(GTK_IS_WIDGET(inWidget));

	priv=self->priv;
	minimumSize=0;
	naturalSize=0;
	numberVisibleChildren=0;
	numberExpandingChildren=0;
	extraSpace=0;
	numberExtraWidgets=0;

	/* Get opposite direction */
	if(priv->orientation==GTK_ORIENTATION_HORIZONTAL) oppositeOrientation=GTK_ORIENTATION_VERTICAL;
		else oppositeOrientation=GTK_ORIENTATION_HORIZONTAL;

	/* Count visible children and the ones to expand */
	_xfdashboard_box_layout_count_visible_and_expand_children(self, inWidget, &numberVisibleChildren, &numberExpandingChildren);

	/* If no child in widget is visible, return here with zero size */
	if(numberVisibleChildren<1)
	{
		/* Store zero size result */
		if(outMinimumSize) *outMinimumSize=0;
		if(outNaturalSize) *outNaturalSize=0;

		return;
	}

	/* First collect the requested sizes in the natural orientation */
	sizes=g_newa(GtkRequestedSize, numberVisibleChildren);
	size=inForSize;

	i=0;
	for(child=gtk_widget_get_first_child(priv->widget); child; child=gtk_widget_get_next_sibling(child))
    {
		/* Skip invisible children */
		if(!xfdashboard_actor_should_layout(GTK_WIDGET(child))) continue;

		/* Get sizes of child in orientation and store at index */
		gtk_widget_measure(child, priv->orientation, -1, &sizes[i].minimum_size, &sizes[i].natural_size, NULL, NULL);

		/* Update remaining size by reducing it by minimum size */
		size-=sizes[i].minimum_size;

		/* Move to next index to store sizes */
		i++;
	}

	/* Calculate size and extra space to distribute among children */
	if(priv->homogeneous)
	{
		size=inForSize-((numberVisibleChildren-1)*priv->spacing);
		extraSpace=size/numberVisibleChildren;
		numberExtraWidgets=size % numberVisibleChildren;
	}
		else
		{
			/* Bring children up to size first */
			size=gtk_distribute_natural_allocation(MAX(0, size), numberVisibleChildren, sizes);

			/* Calculate space which hasn't distributed yet, and is available
			 * for expanding children.
			 */
			if(numberExpandingChildren>0)
			{
				extraSpace=size/numberExpandingChildren;
				numberExtraWidgets=size % numberExpandingChildren;
			}
		}

	/* Distribute expand space to children */
	i=0;
	for(child=gtk_widget_get_first_child(priv->widget); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Skip invisible children */
		if(!xfdashboard_actor_should_layout(GTK_WIDGET(child))) continue;

		/* If all children should have the same size, then set minimum size to
		 * extra space to distribute.
		 */
		if(priv->homogeneous)
		{
			/* All children should have the same size, so set extra space to
			 * distribute among all children as minimum size at child.
			 */
			sizes[i].minimum_size=extraSpace;

			/* Add extra space to distribute among children */
			if(numberExtraWidgets>0)
			{
				sizes[i].minimum_size++;
				numberExtraWidgets--;
			}
		}
			else
			{
				/* If child should be expanded, then add extra space to
				 * distribute to minimum size of all children to expand.
				 */
				if(gtk_widget_compute_expand(child, priv->orientation))
				{
					/* This child should be expanded, so add extra space to
					 * distribute among all children to expand to minimum size
					 * of child.
					 */
					sizes[i].minimum_size+=extraSpace;

					/* Add extra space to distribute among children */
					if(numberExtraWidgets>0)
					{
						sizes[i].minimum_size++;
						numberExtraWidgets--;
					}
				}
			}

		/* Move to next index of stored sizes of visible children */
		i++;
	}

	/* Virtual allocation finished, now we can finally ask for the right size in
	 * opposite direction for requested size.
	 */
	i=0;
	for(child=gtk_widget_get_first_child(priv->widget); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Skip invisible children */
		if(!xfdashboard_actor_should_layout(GTK_WIDGET(child))) continue;

		/* Get preferred size of child in opposite direction for virtual
		 * allocated size.
		 */
		childMinimumSize=0;
		childNaturalSize=0;
		gtk_widget_measure(child, oppositeOrientation, sizes[i].minimum_size, &childMinimumSize, &childNaturalSize, NULL, NULL);

		/* Determine new minimum and natural size of the widget */
		minimumSize=MAX(minimumSize, childMinimumSize);
		naturalSize=MAX(naturalSize, childNaturalSize);

		/* Move to next index of stored sizes of visible children */
		i++;
	}

	/* Store result */
	if(outMinimumSize) *outMinimumSize=minimumSize;
	if(outNaturalSize) *outNaturalSize=naturalSize;
}


/* IMPLEMENTATION: XfdashboardLayoutManager */

/* Get preferred width of widget from its children */
static void _xfdashboard_box_layout_get_preferred_width(XfdashboardLayoutManager *inLayoutManager,
														GtkWidget *inWidget,
														gint inForHeight,
														gint *outMinimumWidth,
														gint *outNaturalWidth)
{
	XfdashboardBoxLayout			*self;
	XfdashboardBoxLayoutPrivate		*priv;
	gint							minimumSize;
	gint							naturalSize;

	g_return_if_fail(XFDASHBOARD_IS_BOX_LAYOUT(inLayoutManager));
	g_return_if_fail(GTK_IS_WIDGET(inWidget));

	self=XFDASHBOARD_BOX_LAYOUT(inLayoutManager);
	priv=self->priv;

	/* Depending on orientation call the appropriate method to determine size */
	if(priv->orientation==GTK_ORIENTATION_VERTICAL)
	{
		if(inForHeight<0)
		{
			_xfdashboard_box_layout_get_base_size_for_opposite_orientation(self, inWidget, &minimumSize, &naturalSize);
		}
			else
			{
				_xfdashboard_box_layout_get_preferred_size_for_opposite_orientation(self, inWidget, inForHeight, &minimumSize, &naturalSize);
			}
	}
		else
		{
			_xfdashboard_box_layout_get_preferred_size_for_orientation(self, inWidget, inForHeight, &minimumSize, &naturalSize);
		}

	/* Store result */
	if(outMinimumWidth) *outMinimumWidth=minimumSize;
	if(outNaturalWidth) *outNaturalWidth=naturalSize;
}

/* Get preferred height of widget from its children */
static void _xfdashboard_box_layout_get_preferred_height(XfdashboardLayoutManager *inLayoutManager,
															GtkWidget *inWidget,
															gint inForWidth,
															gint *outMinimumHeight,
															gint *outNaturalHeight)
{
	XfdashboardBoxLayout			*self;
	XfdashboardBoxLayoutPrivate		*priv;
	gint							minimumSize;
	gint							naturalSize;

	g_return_if_fail(XFDASHBOARD_IS_BOX_LAYOUT(inLayoutManager));
	g_return_if_fail(GTK_IS_WIDGET(inWidget));

	self=XFDASHBOARD_BOX_LAYOUT(inLayoutManager);
	priv=self->priv;

	/* Depending on orientation call the appropriate method to determine size */
	if(priv->orientation==GTK_ORIENTATION_HORIZONTAL)
	{
		if(inForWidth<0)
		{
			_xfdashboard_box_layout_get_base_size_for_opposite_orientation(self, inWidget, &minimumSize, &naturalSize);
		}
			else
			{
				_xfdashboard_box_layout_get_preferred_size_for_opposite_orientation(self, inWidget, inForWidth, &minimumSize, &naturalSize);
			}
	}
		else
		{
			_xfdashboard_box_layout_get_preferred_size_for_orientation(self, inWidget, inForWidth, &minimumSize, &naturalSize);
		}

	/* Store result */
	if(outMinimumHeight) *outMinimumHeight=minimumSize;
	if(outNaturalHeight) *outNaturalHeight=naturalSize;
}

/* Re-layout and allocate children of widget we manage */
static void _xfdashboard_box_layout_allocate(XfdashboardLayoutManager *inLayoutManager,
												GtkWidget *inWidget,
												const GtkAllocation *inAllocation,
												gint inBaseline)
{
	XfdashboardBoxLayout			*self;
	XfdashboardBoxLayoutPrivate		*priv;
	gint							numberVisibleChildren;
	gint							numberExpandingChildren;
	gint							childrenMinimumSize;
	GtkTextDirection				direction;
	GtkRequestedSize				*sizes;
	gint							extraSpace;
	gint							sizeGivenToChild;
	gint							numberExtraWidgets;
	GtkWidget						*child;
	gint							i;
	gint							x, y;
	gint							childSize;
	GtkAllocation					childAllocation;

	g_return_if_fail(XFDASHBOARD_IS_BOX_LAYOUT(inLayoutManager));
	g_return_if_fail(GTK_IS_WIDGET(inWidget));
	g_return_if_fail(inAllocation);
	g_return_if_fail(inBaseline>=-1);

	self=XFDASHBOARD_BOX_LAYOUT(inLayoutManager);
	priv=self->priv;

	/* Get number of visible and to-expand children */
	numberVisibleChildren=0;
	numberExpandingChildren=0;
	_xfdashboard_box_layout_count_visible_and_expand_children(self,
																inWidget,
																&numberVisibleChildren,
																&numberExpandingChildren);

	/* If no child is visible, stop here and return */
	if(numberVisibleChildren<=0) return;

	/* Get text direction of this wiget. If none is set, use default one */
	direction=gtk_widget_get_direction(inWidget);;
	if(direction==GTK_TEXT_DIR_NONE) direction=gtk_widget_get_default_direction();

	/* Set up array to collect sizes of children.
	 * As we use g_newa(), a wrapper around alloca(), we MUST NOT free the
	 * returned pointer as it was created on stack and will be cleaned up
	 * automatically on function return.
	 */
	sizes=g_newa(GtkRequestedSize, numberVisibleChildren);
	memset(sizes, 0, numberVisibleChildren*sizeof(GtkRequestedSize));

	/* Determine extra space */
	if(priv->orientation==GTK_ORIENTATION_HORIZONTAL)
	{
		extraSpace=inAllocation->width-((numberVisibleChildren-1)*priv->spacing);
	}
		else
		{
			extraSpace=inAllocation->height-((numberVisibleChildren-1)*priv->spacing);
		}

	/* Retrieve desired size for visible children */
	childrenMinimumSize=0;
	for(i=0, child=gtk_widget_get_first_child(priv->widget); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Skip invisible children */
		if(!xfdashboard_actor_should_layout(GTK_WIDGET(child))) continue;

		/* Get desired size for child */
		if(priv->orientation==GTK_ORIENTATION_HORIZONTAL)
		{
			gtk_widget_measure(child,
								GTK_ORIENTATION_HORIZONTAL,
								inAllocation->height,
								&sizes[i].minimum_size,
								&sizes[i].natural_size,
								NULL,
								NULL);
		}
			else
			{
				gtk_widget_measure(child,
									GTK_ORIENTATION_VERTICAL,
									inAllocation->width,
									&sizes[i].minimum_size,
									&sizes[i].natural_size,
									NULL,
									NULL);
			}

		/* Remember more data about sizes and child */
		childrenMinimumSize+=sizes[i].minimum_size;
		sizes[i].data=child;

		/* Move index to next size entry */
		i++;
	}

	/* Calculate extra space to distribute among children */
	numberExtraWidgets=0;
	if(priv->homogeneous)
	{
		sizeGivenToChild=extraSpace / numberVisibleChildren;
		numberExtraWidgets=extraSpace % numberVisibleChildren;
	}
		else
		{
			/* Bring children up to size first */
			extraSpace-=childrenMinimumSize;
			extraSpace=MAX(0, extraSpace);
			extraSpace=gtk_distribute_natural_allocation(extraSpace, numberVisibleChildren, sizes);

			/* Calculate space which hasn't distributed yet and is available
			 * for expanding children.
			 */
			if(numberExpandingChildren>0)
			{
				sizeGivenToChild=extraSpace / numberExpandingChildren;
				numberExtraWidgets=extraSpace % numberExpandingChildren;
			}
				else sizeGivenToChild=0;
		}

	/* Allocate children */
	for(i=0, child=gtk_widget_get_first_child(priv->widget); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Skip invisible children */
		if(!xfdashboard_actor_should_layout(GTK_WIDGET(child))) continue;

		/* Assign child's size depending on homogenous state and child should
		 * be expanded.
		 */
		if(priv->homogeneous)
		{
			childSize=sizeGivenToChild;
			if(numberExtraWidgets>0)
			{
				childSize++;
				numberExtraWidgets--;
			}
		}
			else
			{
				childSize=sizes[i].minimum_size;
				if(gtk_widget_compute_expand(child, priv->orientation))
				{
					childSize+=sizeGivenToChild;
					if(numberExtraWidgets>0)
					{
						childSize++;
						numberExtraWidgets--;
					}
				}
			}

		sizes[i].natural_size=childSize;

		/* Move index to next size entry */
		i++;
	}

	/* Allocate child positions */
	x=0;
	y=0;

	if(priv->orientation==GTK_ORIENTATION_HORIZONTAL)
	{
		childAllocation.y=inAllocation->y;
		childAllocation.height=inAllocation->height;
	}
		else
		{
			childAllocation.x=inAllocation->x;
			childAllocation.width=inAllocation->width;
		}

	for(i=0, child=gtk_widget_get_first_child(priv->widget); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Skip invisible children */
		if(!xfdashboard_actor_should_layout(GTK_WIDGET(child))) continue;

		/* Use natural size */
		childSize=sizes[i].natural_size;

		/* Assign the child's position. */
		if(priv->orientation==GTK_ORIENTATION_HORIZONTAL)
		{
			childAllocation.width=childSize;
			childAllocation.x=inAllocation->x+x;

			x+=childSize+priv->spacing;

			if(direction==GTK_TEXT_DIR_RTL)
			{
				childAllocation.x=inAllocation->width-childAllocation.x-childAllocation.width;
			}
		}
			else
			{
				childAllocation.height=childSize;
				childAllocation.y=inAllocation->y+y;

				y+=childSize+priv->spacing;
			}

		/* Allocate position and size now to child */
		gtk_widget_size_allocate(child, &childAllocation, -1);

		/* Move index to next size entry */
		i++;
	}
}

/* Set container of this layout manager */
static void _xfdashboard_box_layout_set_widget(XfdashboardLayoutManager *inLayoutManager,
												GtkWidget *inWidget)
{
	XfdashboardBoxLayout			*self;
	XfdashboardBoxLayoutPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_BOX_LAYOUT(inLayoutManager));

	self=XFDASHBOARD_BOX_LAYOUT(inLayoutManager);
	priv=self->priv;

	/* Chain up to set container at layout manager */
	XFDASHBOARD_LAYOUT_MANAGER_CLASS(xfdashboard_box_layout_parent_class)->set_widget(inLayoutManager, inWidget);

	/* Remember the container to update request mode on orientation changes */
	priv->widget=inWidget;

	/* Set request mode on container initially */
	_xfdashboard_box_layout_orientation_updated(self);
}


/* IMPLEMENTATION: GObject */

/* Set properties */
static void _xfdashboard_box_layout_set_property(GObject *inObject,
													guint inPropID,
													const GValue *inValue,
													GParamSpec *inSpec)
{
	XfdashboardBoxLayout	*self=XFDASHBOARD_BOX_LAYOUT(inObject);

	switch(inPropID)
	{
		case PROP_ORIENTATION:
			xfdashboard_box_layout_set_orientation(self, g_value_get_enum(inValue));
			break;

		case PROP_HOMOGENEOUS:
			xfdashboard_box_layout_set_homogeneous(self, g_value_get_boolean(inValue));
			break;

		case PROP_SPACING:
			xfdashboard_box_layout_set_spacing(self, g_value_get_int(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_box_layout_get_property(GObject *inObject,
													guint inPropID,
													GValue *outValue,
													GParamSpec *inSpec)
{
	XfdashboardBoxLayout	*self=XFDASHBOARD_BOX_LAYOUT(inObject);

	switch(inPropID)
	{
		case PROP_ORIENTATION:
			g_value_set_enum(outValue, self->priv->orientation);
			break;

		case PROP_HOMOGENEOUS:
			g_value_set_boolean(outValue, self->priv->homogeneous);
			break;

		case PROP_SPACING:
			g_value_set_int(outValue, self->priv->spacing);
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
static void xfdashboard_box_layout_class_init(XfdashboardBoxLayoutClass *klass)
{
	XfdashboardLayoutManagerClass	*layoutClass=XFDASHBOARD_LAYOUT_MANAGER_CLASS(klass);
	GObjectClass					*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	layoutClass->get_preferred_width=_xfdashboard_box_layout_get_preferred_width;
	layoutClass->get_preferred_height=_xfdashboard_box_layout_get_preferred_height;
	layoutClass->allocate=_xfdashboard_box_layout_allocate;
	layoutClass->set_widget=_xfdashboard_box_layout_set_widget;

	gobjectClass->set_property=_xfdashboard_box_layout_set_property;
	gobjectClass->get_property=_xfdashboard_box_layout_get_property;

	/* Define properties */
	/**
	 * XfdashboardBoxLayout:orientation:
	 *
	 * The orientation of the #XfdashboardBoxLayout. It is either
	 * #GTK_ORIENTATION_HORIZONTAL for a horizontal layout of the children or
	 * #GTK_ORIENTATION_VERTICAL for a vertical layout.
	 */
	XfdashboardBoxLayoutProperties[PROP_ORIENTATION]=
		g_param_spec_enum("orientation",
							"Orientation",
							"The orientation of the layout",
							GTK_TYPE_ORIENTATION,
							GTK_ORIENTATION_HORIZONTAL,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

	/**
	 * XfdashboardBoxLayout:homogeneous:
	 *
	 * Whether the #XfdashboardBoxLayout should arrange its children
	 * homogeneously, i.e. all children get the same size.
	 */
	XfdashboardBoxLayoutProperties[PROP_HOMOGENEOUS]=
		g_param_spec_boolean("homogeneous",
								"Homogeneous",
								"Whether the children should all be the same size",
								FALSE,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

	/**
	 * XfdashboardBoxLayout:spacing:
	 *
	 * The spacing between children of the #XfdashboardBoxLayout in pixels
	 */
	XfdashboardBoxLayoutProperties[PROP_SPACING]=
		g_param_spec_int("spacing",
							"Spacing",
							"The amount of space between children",
							0, G_MAXINT,
							0,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardBoxLayoutProperties);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_box_layout_init(XfdashboardBoxLayout *self)
{
	XfdashboardBoxLayoutPrivate			*priv;

	priv=self->priv=xfdashboard_box_layout_get_instance_private(self);

	/* Set default values */
	priv->orientation=GTK_ORIENTATION_HORIZONTAL;
	priv->homogeneous=FALSE;
	priv->spacing=0;
	priv->widget=NULL;
}


/* IMPLEMENTATION: Public API */

/* Create new instance */
/**
 * xfdashboard_box_layout_new:
 *
 * Creates a new #XfdashboardBoxLayout layout manager with a horizontal
 * orientation.
 *
 * Returns: (transfer full): The newly created #XfdashboardBoxLayout
 */
XfdashboardLayoutManager* xfdashboard_box_layout_new(void)
{
	return(XFDASHBOARD_LAYOUT_MANAGER(g_object_new(XFDASHBOARD_TYPE_BOX_LAYOUT, NULL)));
}

/**
 * xfdashboard_box_layout_get_orientation:
 * @self: A #XfdashboardBoxLayout
 *
 * Retrieves the orientation of the layout manager at @self.
 *
 * Returns: The orientation
 */
GtkOrientation xfdashboard_box_layout_get_orientation(XfdashboardBoxLayout *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_BOX_LAYOUT(self), GTK_ORIENTATION_HORIZONTAL);

	return(self->priv->orientation);
}

/**
 * xfdashboard_box_layout_set_orientation:
 * @self: A #XfdashboardBoxLayout
 * @inOrientation: The new orientation
 *
 * Sets the orientation to @inOrientation of layout manager at @self.
 */
void xfdashboard_box_layout_set_orientation(XfdashboardBoxLayout *self, GtkOrientation inOrientation)
{
	XfdashboardBoxLayoutPrivate			*priv;

	g_return_if_fail(XFDASHBOARD_IS_BOX_LAYOUT(self));

	priv=self->priv;

	/* Set new values if changed */
	if(priv->orientation!=inOrientation)
	{
		/* Set new values and notify about properties changes */
		priv->orientation=inOrientation;
		_xfdashboard_box_layout_orientation_updated(self);
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardBoxLayoutProperties[PROP_ORIENTATION]);

		/* Notify for upcoming layout changes */
		xfdashboard_layout_manager_layout_changed(XFDASHBOARD_LAYOUT_MANAGER(self));
	}
}

/**
 * xfdashboard_box_layout_get_homogeneous:
 * @self: A #XfdashboardBoxLayout
 *
 * Determines if all children layouted by @self should be all the same size.
 *
 * Returns: %TRUE if all children should be the same size or %FALSE if not
 */
gboolean xfdashboard_box_layout_get_homogeneous(XfdashboardBoxLayout *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_BOX_LAYOUT(self), FALSE);

	return(self->priv->homogeneous);
}

/**
 * xfdashboard_box_layout_set_homogeneous:
 * @self: A #XfdashboardBoxLayout
 * @inHomogeneous: %TRUE to set the box layout as homogeneous
 *
 * Sets whether the box layout at @self will allocate the same size to all
 * children.
 */
void xfdashboard_box_layout_set_homogeneous(XfdashboardBoxLayout *self, gboolean inHomogeneous)
{
	XfdashboardBoxLayoutPrivate			*priv;

	g_return_if_fail(XFDASHBOARD_IS_BOX_LAYOUT(self));

	priv=self->priv;

	/* Set new values if changed */
	if(priv->homogeneous!=inHomogeneous)
	{
		/* Set new values and notify about properties changes */
		priv->homogeneous=inHomogeneous;
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardBoxLayoutProperties[PROP_HOMOGENEOUS]);

		/* Notify for upcoming layout changes */
		xfdashboard_layout_manager_layout_changed(XFDASHBOARD_LAYOUT_MANAGER(self));
	}
}

/**
 * xfdashboard_box_layout_get_spacing:
 * @self: A #XfdashboardBoxLayout
 *
 * Determines the space between all children layouted by @self.
 *
 * Returns: The space between children
 */
gint xfdashboard_box_layout_get_spacing(XfdashboardBoxLayout *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_BOX_LAYOUT(self), 0);

	return(self->priv->spacing);
}

/**
 * xfdashboard_box_layout_set_spacing:
 * @self: A #XfdashboardBoxLayout
 * @inSpacing: The spacing to apply between children
 *
 * Sets how much spacing as provided at @inSpacing to put between children by
 * layout manager at @self.
 */
void xfdashboard_box_layout_set_spacing(XfdashboardBoxLayout *self, gint inSpacing)
{
	XfdashboardBoxLayoutPrivate			*priv;

	g_return_if_fail(XFDASHBOARD_IS_BOX_LAYOUT(self));
	g_return_if_fail(inSpacing>=0);

	priv=self->priv;

	/* Set new values if changed */
	if(priv->spacing!=inSpacing)
	{
		/* Set new values and notify about properties changes */
		priv->spacing=inSpacing;
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardBoxLayoutProperties[PROP_SPACING]);

		/* Notify for upcoming layout changes */
		xfdashboard_layout_manager_layout_changed(XFDASHBOARD_LAYOUT_MANAGER(self));
	}
}
