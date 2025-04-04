/*
 * flow-layout: A reflowing layout manager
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
 * SECTION:flow-layout
 * @short_description: A reflowing layout manager
 * @include: libxfdashboard/libxfdashboard.h
 *
 * The #XfdashboardFlowLayout layout manager is a layout manager arranging
 * children on a single row or column.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/flow-layout.h>

#include <glib/gi18n-lib.h>
#include <math.h>

#include <libxfdashboard/actor.h>


/* Define this class in GObject system */
struct _XfdashboardFlowLayoutPrivate
{
	/* Properties related */
	GtkOrientation			orientation;
	gboolean				homogeneous;
	gint					rowSpacing;
	gint					columnSpacing;
	gint					minRowHeight;
	gint					maxRowHeight;
	gint					minColumnWidth;
	gint					maxColumnWidth;

	/* Instance related */
	GtkWidget				*widget;
};

G_DEFINE_TYPE_WITH_PRIVATE(XfdashboardFlowLayout,
							xfdashboard_flow_layout,
							XFDASHBOARD_TYPE_LAYOUT_MANAGER)

/* Properties */
enum
{
	PROP_0,

	PROP_ORIENTATION,
	PROP_HOMOGENEOUS,
	PROP_ROW_SPACING,
	PROP_COLUMN_SPACING,
	PROP_MIN_ROW_HEIGHT,
	PROP_MAX_ROW_HEIGHT,
	PROP_MIN_COLUMN_WIDTH,
	PROP_MAX_COLUMN_WIDTH,

	PROP_LAST
};

static GParamSpec* XfdashboardFlowLayoutProperties[PROP_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Update widgets's request mode depending on orientation */
static void _xfdashboard_flow_layout_orientation_updated(XfdashboardFlowLayout *self)
{
	XfdashboardFlowLayoutPrivate		*priv;
	GtkSizeRequestMode					requestMode;

	g_return_if_fail(XFDASHBOARD_IS_FLOW_LAYOUT(self));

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

/* Get preferred size in orientation, i.e. width request of horizontal box */
static void _xfdashboard_flow_layout_get_preferred_size_for_orientation(XfdashboardFlowLayout *self,
																		GtkWidget *inWidget,
																		gint inForSize,
																		gint *outMinimumSize,
																		gint *outNaturalSize)
{
	XfdashboardFlowLayoutPrivate		*priv;
	gint								minimumSize;
	gint								naturalSize;
	GtkWidget							*child;
	gint								numberChildren;
	gint								childMinimumSize;
	gint								childNaturalSize;
	gint								largestMinimumSize;
	gint								largestNaturalSize;

	g_return_if_fail(XFDASHBOARD_IS_FLOW_LAYOUT(self));
	g_return_if_fail(GTK_IS_WIDGET(inWidget));

	priv=self->priv;
	minimumSize=naturalSize=0;
	largestMinimumSize=largestNaturalSize=0;
	numberChildren=0;

	/* Iterate through children of container and get preferred size in opposite
	 * direction of visible ones.
	 */
	for(child=gtk_widget_get_first_child(inWidget); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Skip invisible children */
		if(!gtk_widget_get_visible(child)) continue;

		/* Count visible children */
		numberChildren++;

		/* Get preferred size of child in opposite direction */
		childMinimumSize=0;
		childNaturalSize=0;
		gtk_widget_measure(child, priv->orientation, inForSize, &childMinimumSize, &childNaturalSize, NULL, NULL);

		/* Keep sizes within min-max row and column sizes depending on its
		 * orientation.
		 */
		if(priv->orientation==GTK_ORIENTATION_HORIZONTAL)
		{
			if(priv->minColumnWidth>=0)
			{
				childMinimumSize=MAX(priv->minColumnWidth, childMinimumSize);
				childNaturalSize=MAX(priv->minColumnWidth, childNaturalSize);
			}

			if(priv->maxColumnWidth>=0)
			{
				childMinimumSize=MIN(priv->maxColumnWidth, childMinimumSize);
				childNaturalSize=MIN(priv->maxColumnWidth, childNaturalSize);
			}
		}
			else
			{
				if(priv->minRowHeight>=0)
				{
					childMinimumSize=MAX(priv->minRowHeight, childMinimumSize);
					childNaturalSize=MAX(priv->minRowHeight, childNaturalSize);
				}

				if(priv->maxRowHeight>=0)
				{
					childMinimumSize=MIN(priv->maxRowHeight, childMinimumSize);
					childNaturalSize=MIN(priv->maxRowHeight, childNaturalSize);
				}
			}

		/* Determine new minimum and natural size of the container */
		minimumSize+=childMinimumSize;
		naturalSize+=childNaturalSize;

		/* Determine new largest minimum and natural sizes of all children */
		largestMinimumSize=MAX(largestMinimumSize, childMinimumSize);
		largestNaturalSize=MAX(largestNaturalSize, childNaturalSize);
	}

	/* If all children should be arranged homogeneously, adjust minimum and
	 * natural size to largest minimum and natural sizes of all children.
	 */
	if(priv->homogeneous)
	{
		minimumSize=numberChildren*largestMinimumSize;
		naturalSize=numberChildren*largestNaturalSize;
	}

	/* Apply spacing if more than one child is visible */
	if(numberChildren>1)
	{
		if(priv->orientation==GTK_ORIENTATION_HORIZONTAL)
		{
			minimumSize+=priv->columnSpacing*(numberChildren-1);
			naturalSize+=priv->columnSpacing*(numberChildren-1);
		}
			else
			{
				minimumSize+=priv->rowSpacing*(numberChildren-1);
				naturalSize+=priv->rowSpacing*(numberChildren-1);
			}
	}

	/* Store result */
	if(outMinimumSize) *outMinimumSize=minimumSize;
	if(outNaturalSize) *outNaturalSize=naturalSize;
}

/* Get base size in opposite direction of orientation, i.e. preferred width or
 * height without a specific height or width.
 */
static void _xfdashboard_flow_layout_get_base_size_for_opposite_orientation(XfdashboardFlowLayout *self,
																			GtkWidget *inWidget,
																			gint *outMinimumSize,
																			gint *outNaturalSize)
{
	XfdashboardFlowLayoutPrivate		*priv;
	gint								minimumSize;
	gint								naturalSize;
	GtkOrientation						oppositeOrientation;
	GtkWidget							*child;
	gint								numberChildren;
	gint								childMinimumSize;
	gint								childNaturalSize;

	g_return_if_fail(XFDASHBOARD_IS_FLOW_LAYOUT(self));
	g_return_if_fail(GTK_IS_WIDGET(inWidget));

	priv=self->priv;
	minimumSize=0;
	naturalSize=0;
	numberChildren=0;

	/* Get opposite direction */
	if(priv->orientation==GTK_ORIENTATION_HORIZONTAL) oppositeOrientation=GTK_ORIENTATION_VERTICAL;
		else oppositeOrientation=GTK_ORIENTATION_HORIZONTAL;

	/* Iterate through children of container and get maximum size in opposite
	 * direction of visible ones.
	 */
	for(child=gtk_widget_get_first_child(inWidget); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Skip invisible children */
		if(!gtk_widget_get_visible(child)) continue;

		/* Count visible children */
		numberChildren++;

		/* Get preferred size of child in opposite direction */
		childMinimumSize=0;
		childNaturalSize=0;
		gtk_widget_measure(child, oppositeOrientation, -1, &childMinimumSize, &childNaturalSize, NULL, NULL);

		/* Determine new minimum and natural size of the container */
		minimumSize=MAX(minimumSize, childMinimumSize);
		naturalSize=MAX(naturalSize, childNaturalSize);
	}

	/* Depending on orientation the sizes for row or column must be within
	 * the configured min-max sizes if set.
	 */
	if(oppositeOrientation==GTK_ORIENTATION_HORIZONTAL)
	{
		if(priv->minColumnWidth>=0)
		{
			minimumSize=MAX(priv->minColumnWidth, minimumSize);
			naturalSize=MAX(priv->minColumnWidth, naturalSize);
		}

		if(priv->maxColumnWidth>=0)
		{
			minimumSize=MIN(priv->maxColumnWidth, minimumSize);
			naturalSize=MIN(priv->maxColumnWidth, naturalSize);
		}
	}
		else
		{
			if(priv->minRowHeight>=0)
			{
				minimumSize=MAX(priv->minRowHeight, minimumSize);
				naturalSize=MAX(priv->minRowHeight, naturalSize);
			}

			if(priv->maxRowHeight>=0)
			{
				minimumSize=MIN(priv->maxRowHeight, minimumSize);
				naturalSize=MIN(priv->maxRowHeight, naturalSize);
			}
		}

	/* As no specific width or height was specified and it is preferred to put
	 * all children in one row or column (depends on orientation), we do not
	 * need to add any spacing between them, so just store result.
	 */
	if(outMinimumSize) *outMinimumSize=minimumSize;
	if(outNaturalSize) *outNaturalSize=naturalSize;
}

/* Get preferred size in opposite direction of orientation for requested size */
typedef struct
{
	GtkWidget			*child;
	GtkRequisition		minimumSize;
	GtkRequisition		naturalSize;
	GtkAllocation		allocation;
} XfdashboardFlowLayoutChildData;

static void _xfdashboard_flow_layout_get_preferred_size_for_opposite_orientation(XfdashboardFlowLayout *self,
																					GtkWidget *inWidget,
																					gint inForSize,
																					gint *outMinimumSize,
																					gint *outNaturalSize)
{
	XfdashboardFlowLayoutPrivate		*priv;
	gint								minimumSize;
	gint								naturalSize;
	GtkWidget							*child;
	gint								numberChildren;
	XfdashboardFlowLayoutChildData		collectData;
	XfdashboardFlowLayoutChildData		*childData;
	GArray								*sizes;
	GtkRequisition						largestMinimumSize={ 0, };
	GtkRequisition						largestNaturalSize={ 0, };
	guint								i;
	gint								lines;
	gboolean							firstInLine;
	gint								lineMinimumSize;
	gint								lineNaturalSize;
	gint								largestLineMinimumSize;
	gint								largestLineNaturalSize;

	g_return_if_fail(XFDASHBOARD_IS_FLOW_LAYOUT(self));
	g_return_if_fail(GTK_IS_WIDGET(inWidget));

	priv=self->priv;
	minimumSize=0;
	naturalSize=0;
	numberChildren=0;
	sizes=g_array_new(FALSE, FALSE, sizeof(XfdashboardFlowLayoutChildData));
	lines=0;
	firstInLine=TRUE;
	lineMinimumSize=0;
	lineNaturalSize=0;
	largestLineMinimumSize=0;
	largestLineNaturalSize=0;

	/* Collect the size of each child but keep the sizes within the configured
	 * min-max sizes of rows and columns if set.
	 */
	for(child=gtk_widget_get_first_child(inWidget); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Skip invisible children */
		if(!gtk_widget_get_visible(child)) continue;

		/* Count visible children */
		numberChildren++;

		/* Get preferred sizes of child */
		collectData.child=child;
		gtk_widget_get_preferred_size(child, &collectData.minimumSize, &collectData.naturalSize);

		/* Keep sizes within min-max row and column sizes if set */
		if(priv->minColumnWidth>=0)
		{
			collectData.minimumSize.width=MAX(priv->minColumnWidth, collectData.minimumSize.width);
			collectData.naturalSize.width=MAX(priv->minColumnWidth, collectData.naturalSize.width);
		}

		if(priv->maxColumnWidth>=0)
		{
			collectData.minimumSize.width=MIN(priv->maxColumnWidth, collectData.minimumSize.width);
			collectData.naturalSize.width=MIN(priv->maxColumnWidth, collectData.naturalSize.width);
		}

		if(priv->minRowHeight>=0)
		{
			collectData.minimumSize.height=MAX(priv->minRowHeight, collectData.minimumSize.height);
			collectData.naturalSize.height=MAX(priv->minRowHeight, collectData.naturalSize.height);
		}

		if(priv->maxRowHeight>=0)
		{
			collectData.minimumSize.height=MIN(priv->maxRowHeight, collectData.minimumSize.height);
			collectData.naturalSize.height=MIN(priv->maxRowHeight, collectData.naturalSize.height);
		}

		/* Store collected (and adjusted) child size */
		g_array_append_val(sizes, collectData);

		/* Determine new largest minimum and natural sizes of all children */
		largestMinimumSize.width=MAX(largestMinimumSize.width, collectData.minimumSize.width);
		largestMinimumSize.height=MAX(largestMinimumSize.height, collectData.minimumSize.height);

		largestNaturalSize.width=MAX(largestNaturalSize.width, collectData.naturalSize.width);
		largestNaturalSize.height=MAX(largestNaturalSize.height, collectData.naturalSize.height);
	}

	/* Arrange all children in rows or columns depending on orientation */
	for(i=0; i<sizes->len; i++)
	{
		/* Get current size */
		childData=&g_array_index(sizes, XfdashboardFlowLayoutChildData, i);

		/* If all children should get the same size, set size of currently
		 * iterated child to largest size seen while collecting.
		 */
		if(priv->homogeneous)
		{
			/* Adjust to largest size found */
			childData->minimumSize.width=largestMinimumSize.width;
			childData->minimumSize.height=largestMinimumSize.height;

			childData->naturalSize.width=largestNaturalSize.width;
			childData->naturalSize.height=largestNaturalSize.height;
		}

		/* Add child to current row or column and add row or column spacing
		 * if child is not the first one in row or column.
		 */
		if(priv->orientation==GTK_ORIENTATION_HORIZONTAL)
		{
			lineMinimumSize+=childData->minimumSize.width;
			largestLineMinimumSize=MAX(largestLineMinimumSize, childData->minimumSize.height);

			lineNaturalSize+=childData->naturalSize.width;
			largestLineNaturalSize=MAX(largestLineNaturalSize, childData->naturalSize.height);

			if(!firstInLine)
			{
				lineMinimumSize+=priv->columnSpacing;
				lineNaturalSize+=priv->columnSpacing;
			}
		}
			else
			{
				lineMinimumSize+=childData->minimumSize.height;
				largestLineMinimumSize=MAX(largestLineMinimumSize, childData->minimumSize.width);

				lineNaturalSize+=childData->naturalSize.height;
				largestLineNaturalSize=MAX(largestLineNaturalSize, childData->naturalSize.width);

				if(!firstInLine)
				{
					lineMinimumSize+=priv->rowSpacing;
					lineNaturalSize+=priv->rowSpacing;
				}
			}
		firstInLine=FALSE;

		/* Check if current child fits into row or column. If not begin with
		 * next row or column.
		 */
		if(lineNaturalSize>inForSize)
		{
			minimumSize+=largestLineMinimumSize;
			lineMinimumSize=0;
			largestLineMinimumSize=0;

			naturalSize+=largestLineNaturalSize;
			lineNaturalSize=0;
			largestLineNaturalSize=0;

			firstInLine=TRUE;

			lines++;
		}
	}

	/* If we get here and the "first-child-in-line" flag is not set, then at
	 * least one child is in current row but the line's width or height was
	 * not added yet. So increase line counter and add the largest size in
	 * line found.
	 */
	if(!firstInLine)
	{
		minimumSize+=largestLineMinimumSize;
		naturalSize+=largestLineNaturalSize;
		lines++;
	}

	/* Add spacing between lines */
	if(lines>1)
	{
		if(priv->orientation==GTK_ORIENTATION_HORIZONTAL)
		{
			minimumSize+=(lines-1)*priv->rowSpacing;
			naturalSize+=(lines-1)*priv->rowSpacing;
		}
			else
			{
				minimumSize+=(lines-1)*priv->columnSpacing;
				naturalSize+=(lines-1)*priv->columnSpacing;
			}
	}

	/* Store result */
	if(outMinimumSize) *outMinimumSize=minimumSize;
	if(outNaturalSize) *outNaturalSize=naturalSize;
}


/* IMPLEMENTATION: GtkLayoutManager */

/* Get preferred width of widget from its children */
static void _xfdashboard_flow_layout_get_preferred_width(XfdashboardLayoutManager *inLayoutManager,
															GtkWidget *inWidget,
															gint inForHeight,
															gint *outMinimumWidth,
															gint *outNaturalWidth)
{
	XfdashboardFlowLayout			*self;
	XfdashboardFlowLayoutPrivate	*priv;
	gint							minimumSize;
	gint							naturalSize;

	g_return_if_fail(XFDASHBOARD_IS_FLOW_LAYOUT(inLayoutManager));
	g_return_if_fail(GTK_IS_WIDGET(inWidget));

	self=XFDASHBOARD_FLOW_LAYOUT(inLayoutManager);
	priv=self->priv;

	/* Depending on orientation call the appropriate method to determine size */
	if(priv->orientation==GTK_ORIENTATION_VERTICAL)
	{
		if(inForHeight<0)
		{
			_xfdashboard_flow_layout_get_base_size_for_opposite_orientation(self, inWidget, &minimumSize, &naturalSize);
		}
			else
			{
				_xfdashboard_flow_layout_get_preferred_size_for_opposite_orientation(self, inWidget, inForHeight, &minimumSize, &naturalSize);
			}
	}
		else
		{
			_xfdashboard_flow_layout_get_preferred_size_for_orientation(self, inWidget, inForHeight, &minimumSize, &naturalSize);
		}

	/* Store result */
	if(outMinimumWidth) *outMinimumWidth=minimumSize;
	if(outNaturalWidth) *outNaturalWidth=naturalSize;
}

/* Get preferred height of widget from its children */
static void _xfdashboard_flow_layout_get_preferred_height(XfdashboardLayoutManager *inLayoutManager,
															GtkWidget *inWidget,
															gint inForWidth,
															gint *outMinimumHeight,
															gint *outNaturalHeight)
{
	XfdashboardFlowLayout			*self;
	XfdashboardFlowLayoutPrivate	*priv;
	gint							minimumSize;
	gint							naturalSize;

	g_return_if_fail(XFDASHBOARD_IS_FLOW_LAYOUT(inLayoutManager));
	g_return_if_fail(GTK_IS_WIDGET(inWidget));

	self=XFDASHBOARD_FLOW_LAYOUT(inLayoutManager);
	priv=self->priv;

	/* Depending on orientation call the appropriate method to determine size */
	if(priv->orientation==GTK_ORIENTATION_HORIZONTAL)
	{
		if(inForWidth<0)
		{
			_xfdashboard_flow_layout_get_base_size_for_opposite_orientation(self, inWidget, &minimumSize, &naturalSize);
		}
			else
			{
				_xfdashboard_flow_layout_get_preferred_size_for_opposite_orientation(self, inWidget, inForWidth, &minimumSize, &naturalSize);
			}
	}
		else
		{
			_xfdashboard_flow_layout_get_preferred_size_for_orientation(self, inWidget, inForWidth, &minimumSize, &naturalSize);
		}

	/* Store result */
	if(outMinimumHeight) *outMinimumHeight=minimumSize;
	if(outNaturalHeight) *outNaturalHeight=naturalSize;
}


/* Re-layout and allocate children of container we manage */
static guint _xfdashboard_flow_layout_allocate_line(XfdashboardFlowLayout *self,
													GtkAllocation *ioAllocation,
													gint inForSize,
													guint inStartIndex,
													XfdashboardFlowLayoutChildData *inChildDatas,
													guint inChildDataLength)
{
	XfdashboardFlowLayoutPrivate		*priv;
	guint								endIndex, i;
	gint								x, y;
	GtkRequestedSize					*sizes;
	gint								numberChildren;
	gint								numberExpanding;
	gint								childSize;
	gint								extraSpace;
	gint								sizeGivenToChild;
	gint								numberExtraWidgets;
	gint								largestOppositeSize;

	g_return_val_if_fail(XFDASHBOARD_IS_FLOW_LAYOUT(self), G_MAXUINT);
	g_return_val_if_fail(ioAllocation, G_MAXUINT);
	g_return_val_if_fail(inChildDatas, G_MAXUINT);
	g_return_val_if_fail(inStartIndex<inChildDataLength, G_MAXUINT);

	priv=self->priv;
	numberChildren=0;
	numberExpanding=0;
	numberExtraWidgets=0;

	/* Set up array to collect requested size for using helper function to
	 * distribute extra space to widgets.
	 */
	sizes=g_newa(GtkRequestedSize, inChildDataLength);
	memset(sizes, 0, inChildDataLength*sizeof(GtkRequestedSize));

	/* Find range within children data of children fitting into line */
	x=y=0;
	endIndex=inStartIndex;
	do
	{
		/* Add spacing if it not the first child we allocate */
		if(endIndex!=inStartIndex) x+=priv->columnSpacing;

		/* Check if child fits into line */
		if((x+inChildDatas[endIndex].minimumSize.width)>inForSize) break;

		/* Adjust position for next child in line */
		x+=inChildDatas[endIndex].minimumSize.width;

		/* Collect sizes of affected children */
		sizes[endIndex].minimum_size=inChildDatas[endIndex].minimumSize.width;
		sizes[endIndex].natural_size=inChildDatas[endIndex].naturalSize.width;

		/* Check if child would expand if extra space is available */
		if(gtk_widget_compute_expand(inChildDatas[endIndex].child, priv->orientation)) numberExpanding++;

		/* Count affected children */
		numberChildren++;
	}
	while(++endIndex<inChildDataLength);

	/* Distribute affected children by allocating extra space to their minimum
	 * sizes up to natural sizes and determine remaining extra space.
	 */
	extraSpace=MAX(0, inForSize-x);
	extraSpace=gtk_distribute_natural_allocation(extraSpace, numberChildren, sizes+inStartIndex);

	/* Calculate extra space to distribute to children which would expand
	 * but only if this one is not the last line in layout, i.e. last index
	 * handled is not equal to total number of children.
	 */
	if(endIndex<inChildDataLength && numberExpanding>0)
	{
		sizeGivenToChild=extraSpace / numberExpanding;
		numberExtraWidgets=extraSpace % numberExpanding;
	}
		else sizeGivenToChild=0;

	/* Set up allocation of affected children */
	x=y=0;
	largestOppositeSize=0;
	for(i=inStartIndex; i<endIndex; i++)
	{
		/* Set up allocation position */
		inChildDatas[i].allocation.x=ioAllocation->x+x;
		inChildDatas[i].allocation.y=ioAllocation->y+y;

		/* Set up allocation size (keep opposite side's size untouched) */
		childSize=sizes[i].minimum_size;
		if(gtk_widget_compute_expand(inChildDatas[i].child, priv->orientation))
		{
			childSize+=sizeGivenToChild;
			if(numberExtraWidgets>0)
			{
				childSize++;
				numberExtraWidgets--;
			}
		}

		inChildDatas[i].allocation.width=childSize;

		/* Adjust position for next child in line */
		x+=inChildDatas[i].allocation.width+priv->columnSpacing;

		/* Determine largest opposite size so far */
		largestOppositeSize=MAX(largestOppositeSize, inChildDatas[i].allocation.height);
	}

	/* Adjust position for next line */
	ioAllocation->y+=largestOppositeSize;

	/* Return last index handled */
	return(endIndex);
}

static void _xfdashboard_flow_layout_allocate_homogeneous(XfdashboardFlowLayout *self,
															const GtkAllocation *inAllocation,
															GtkRequestedSize *inLargestWidth,
															GtkRequestedSize *inLargestHeight,
															XfdashboardFlowLayoutChildData *inChildDatas,
															guint inChildDataLength)
{
	XfdashboardFlowLayoutPrivate		*priv;
	gint								forSize;
	gint								x, y;
	guint								columns;
	guint								i, j;
	gint								numberExpanding;
	gint								childSize;
	gint								extraSpace;
	gint								sizeGivenToChild;
	gint								numberExtraWidgets;
	gint								width;

	g_return_if_fail(XFDASHBOARD_IS_FLOW_LAYOUT(self));
	g_return_if_fail(inAllocation);
	g_return_if_fail(inLargestWidth);
	g_return_if_fail(inLargestHeight);
	g_return_if_fail(inChildDatas);

	priv=self->priv;
	numberExpanding=0;
	numberExtraWidgets=0;

	/* Count expandable widgets */
	for(i=0; i<inChildDataLength; i++)
	{
		/* Check if child would expand if extra space is available */
		if(gtk_widget_compute_expand(inChildDatas[i].child, priv->orientation)) numberExpanding++;
	}

	/* Determine the number of columns to fill in a line */
	columns=(guint)ceilf(((gfloat)inAllocation->width) / ((gfloat)inLargestWidth->minimum_size+priv->columnSpacing));

	/* Get remaining width after applying spacing */
	forSize=inAllocation->width-((columns-1)*priv->columnSpacing);

	/* Determine size of each child depending on number of columns */
	childSize=forSize / columns;

	/* Determine extra space to distribute among all children */
	extraSpace=forSize-(columns*childSize);
	if(numberExpanding>0)
	{
		sizeGivenToChild=extraSpace / numberExpanding;
		numberExtraWidgets=extraSpace % numberExpanding;
	}
		else sizeGivenToChild=0;

	/* Set up allocation of affected children */
	x=inAllocation->x;
	y=inAllocation->y;
	j=0;
	for(i=0; i<inChildDataLength; i++)
	{
		/* Set up allocation position */
		inChildDatas[i].allocation.x=x;
		inChildDatas[i].allocation.y=y;

		/* Set up allocation size */
		width=childSize;
		if(gtk_widget_compute_expand(inChildDatas[i].child, priv->orientation))
		{
			width+=sizeGivenToChild;
			if(numberExtraWidgets>0)
			{
				width++;
				numberExtraWidgets--;
			}
		}

		inChildDatas[i].allocation.width=width;
		inChildDatas[i].allocation.height=inLargestHeight->minimum_size;

		/* Adjust position for next child in line */
		x+=inChildDatas[i].allocation.width+priv->columnSpacing;

		/* Increase line's column counter and if end of line is reached,
		 * set up allocation position for next line.
		 */
		if(++j==columns)
		{
			/* Reset X coordinate of allocation to begin of next line */
			x=inAllocation->x;

			/* Move Y coordinate of allocation to next line with spacing */
			y+=inLargestHeight->minimum_size+priv->rowSpacing;

			/* Reset line's column counter */
			j=0;
		}
	}
}

static void _xfdashboard_flow_layout_allocate(XfdashboardLayoutManager *inLayoutManager,
												GtkWidget *inWidget,
												const GtkAllocation *inAllocation,
												gint inBaseline)
{
	XfdashboardFlowLayout				*self;
	XfdashboardFlowLayoutPrivate		*priv;
	GtkWidget							*child;
	gint								numberChildren;
	XfdashboardFlowLayoutChildData		collectData;
	XfdashboardFlowLayoutChildData		*childData;
	GArray								*sizes;
	GtkRequestedSize					largestWidth={ 0, };
	GtkRequestedSize					largestHeight={ 0, };
	guint								i;
	GtkAllocation						baseAllocation;

	g_return_if_fail(XFDASHBOARD_IS_FLOW_LAYOUT(inLayoutManager));
	g_return_if_fail(GTK_IS_WIDGET(inWidget));

	self=XFDASHBOARD_FLOW_LAYOUT(inLayoutManager);
	priv=self->priv;
	numberChildren=0;
	sizes=g_array_new(FALSE, FALSE, sizeof(XfdashboardFlowLayoutChildData));

	/* Collect the size of each child but keep the sizes within the configured
	 * min-max sizes of rows and columns if set.
	 */
	for(child=gtk_widget_get_first_child(inWidget); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Skip invisible children */
		if(!gtk_widget_get_visible(child)) continue;

		/* Count visible children */
		numberChildren++;

		/* Get preferred sizes of child */
		collectData.child=child;
		gtk_widget_get_preferred_size(child, &collectData.minimumSize, &collectData.naturalSize);

		/* Keep sizes within min-max row and column sizes if set */
		if(priv->minColumnWidth>=0)
		{
			collectData.minimumSize.width=MAX(priv->minColumnWidth, collectData.minimumSize.width);
			collectData.naturalSize.width=MAX(priv->minColumnWidth, collectData.naturalSize.width);
		}

		if(priv->maxColumnWidth>=0)
		{
			collectData.minimumSize.width=MIN(priv->maxColumnWidth, collectData.minimumSize.width);
			collectData.naturalSize.width=MIN(priv->maxColumnWidth, collectData.naturalSize.width);
		}

		if(priv->minRowHeight>=0)
		{
			collectData.minimumSize.height=MAX(priv->minRowHeight, collectData.minimumSize.height);
			collectData.naturalSize.height=MAX(priv->minRowHeight, collectData.naturalSize.height);
		}

		if(priv->maxRowHeight>=0)
		{
			collectData.minimumSize.height=MIN(priv->maxRowHeight, collectData.minimumSize.height);
			collectData.naturalSize.height=MIN(priv->maxRowHeight, collectData.naturalSize.height);
		}

		/* Store collected (and adjusted) child size */
		g_array_append_val(sizes, collectData);

		/* Determine new largest minimum and natural sizes of all children */
		largestWidth.minimum_size=MAX(largestWidth.minimum_size, collectData.minimumSize.width);
		largestHeight.minimum_size=MAX(largestHeight.minimum_size, collectData.minimumSize.height);

		largestWidth.natural_size=MAX(largestWidth.natural_size, collectData.naturalSize.width);
		largestHeight.natural_size=MAX(largestHeight.natural_size, collectData.naturalSize.height);
	}

	/* Arrange all children in lines */
	i=0;
	baseAllocation.x=inAllocation->x;
	baseAllocation.y=inAllocation->y;
	if(!priv->homogeneous)
	{
		while(i<sizes->len)
		{
			/* Arrange as many children in this line as possible */
			i=_xfdashboard_flow_layout_allocate_line(self, &baseAllocation, inAllocation->width, i, (XfdashboardFlowLayoutChildData*)sizes->data, sizes->len);

			/* Adjust base allocation for next line */
			baseAllocation.x=inAllocation->x;
			baseAllocation.y+=priv->rowSpacing;
		}
	}
		else
		{
			_xfdashboard_flow_layout_allocate_homogeneous(self, inAllocation, &largestWidth, &largestHeight, (XfdashboardFlowLayoutChildData*)sizes->data, sizes->len);
		}

	/* Apply allocation calculating when arranging to all children */
	for(i=0; i<sizes->len; i++)
	{
		/* Get current child data */
		childData=&g_array_index(sizes, XfdashboardFlowLayoutChildData, i);

		/* Apply allocation */
		gtk_widget_size_allocate(childData->child, &childData->allocation, inBaseline);
	}
}

/* Set container of this layout manager */
static void _xfdashboard_flow_layout_set_widget(XfdashboardLayoutManager *inLayoutManager,
												GtkWidget *inWidget)
{
	XfdashboardFlowLayout			*self;
	XfdashboardFlowLayoutPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_FLOW_LAYOUT(inLayoutManager));

	self=XFDASHBOARD_FLOW_LAYOUT(inLayoutManager);
	priv=self->priv;

	/* Chain up to set container at layout manager */
	XFDASHBOARD_LAYOUT_MANAGER_CLASS(xfdashboard_flow_layout_parent_class)->set_widget(inLayoutManager, inWidget);

	/* Remember the container to update request mode on orientation changes */
	priv->widget=inWidget;

	/* Set request mode on container initially */
	_xfdashboard_flow_layout_orientation_updated(self);
}


/* IMPLEMENTATION: GObject */

/* Set properties */
static void _xfdashboard_flow_layout_set_property(GObject *inObject,
													guint inPropID,
													const GValue *inValue,
													GParamSpec *inSpec)
{
	XfdashboardFlowLayout	*self=XFDASHBOARD_FLOW_LAYOUT(inObject);

	switch(inPropID)
	{
		case PROP_ORIENTATION:
			xfdashboard_flow_layout_set_orientation(self, g_value_get_enum(inValue));
			break;

		case PROP_HOMOGENEOUS:
			xfdashboard_flow_layout_set_homogeneous(self, g_value_get_boolean(inValue));
			break;

		case PROP_ROW_SPACING:
			xfdashboard_flow_layout_set_row_spacing(self, g_value_get_int(inValue));
			break;

		case PROP_COLUMN_SPACING:
			xfdashboard_flow_layout_set_column_spacing(self, g_value_get_int(inValue));
			break;

		case PROP_MIN_ROW_HEIGHT:
			xfdashboard_flow_layout_set_row_height(self, g_value_get_int(inValue), self->priv->maxRowHeight);
			break;

		case PROP_MAX_ROW_HEIGHT:
			xfdashboard_flow_layout_set_row_height(self, self->priv->minRowHeight, g_value_get_int(inValue));
			break;

		case PROP_MIN_COLUMN_WIDTH:
			xfdashboard_flow_layout_set_column_width(self, g_value_get_int(inValue), self->priv->maxColumnWidth);
			break;

		case PROP_MAX_COLUMN_WIDTH:
			xfdashboard_flow_layout_set_column_width(self, self->priv->minColumnWidth, g_value_get_int(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_flow_layout_get_property(GObject *inObject,
													guint inPropID,
													GValue *outValue,
													GParamSpec *inSpec)
{
	XfdashboardFlowLayout	*self=XFDASHBOARD_FLOW_LAYOUT(inObject);

	switch(inPropID)
	{
		case PROP_ORIENTATION:
			g_value_set_enum(outValue, self->priv->orientation);
			break;

		case PROP_HOMOGENEOUS:
			g_value_set_boolean(outValue, self->priv->homogeneous);
			break;

		case PROP_ROW_SPACING:
			g_value_set_int(outValue, self->priv->rowSpacing);
			break;

		case PROP_COLUMN_SPACING:
			g_value_set_int(outValue, self->priv->columnSpacing);
			break;

		case PROP_MIN_ROW_HEIGHT:
			g_value_set_int(outValue, self->priv->minRowHeight);
			break;

		case PROP_MAX_ROW_HEIGHT:
			g_value_set_int(outValue, self->priv->maxRowHeight);
			break;

		case PROP_MIN_COLUMN_WIDTH:
			g_value_set_int(outValue, self->priv->minColumnWidth);
			break;

		case PROP_MAX_COLUMN_WIDTH:
			g_value_set_int(outValue, self->priv->maxColumnWidth);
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
static void xfdashboard_flow_layout_class_init(XfdashboardFlowLayoutClass *klass)
{
	XfdashboardLayoutManagerClass		*layoutClass=XFDASHBOARD_LAYOUT_MANAGER_CLASS(klass);
	GObjectClass						*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	layoutClass->get_preferred_width=_xfdashboard_flow_layout_get_preferred_width;
	layoutClass->get_preferred_height=_xfdashboard_flow_layout_get_preferred_height;
	layoutClass->allocate=_xfdashboard_flow_layout_allocate;
	layoutClass->set_widget=_xfdashboard_flow_layout_set_widget;

	gobjectClass->set_property=_xfdashboard_flow_layout_set_property;
	gobjectClass->get_property=_xfdashboard_flow_layout_get_property;

	/* Define properties */
	/**
	 * XfdashboardFlowLayout:orientation:
	 *
	 * The orientation of the #XfdashboardFlowLayout. It is either
	 * #GTK_ORIENTATION_HORIZONTAL for a horizontal layout of the children or
	 * #GTK_ORIENTATION_VERTICAL for a vertical layout.
	 */
	XfdashboardFlowLayoutProperties[PROP_ORIENTATION]=
		g_param_spec_enum("orientation",
							"Orientation",
							"The orientation of the layout",
							GTK_TYPE_ORIENTATION,
							GTK_ORIENTATION_HORIZONTAL,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

	/**
	 * XfdashboardFlowLayout:homogeneous:
	 *
	 * Whether the #XfdashboardFlowLayout should arrange its children
	 * homogeneously, i.e. all children get the same size.
	 */
	XfdashboardFlowLayoutProperties[PROP_HOMOGENEOUS]=
		g_param_spec_boolean("homogeneous",
								"Homogeneous",
								"Whether the children should all be the same size",
								FALSE,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

	/**
	 * XfdashboardFlowLayout:row-spacing:
	 *
	 * The spacing between rows, in pixels; the value of this property is
	 * honoured by vertical non-overflowing layouts and by horizontal
	 * overflowing layouts.
	 */
	XfdashboardFlowLayoutProperties[PROP_ROW_SPACING]=
		g_param_spec_int("row-spacing",
							"Row spacing",
							"The spacing between rows",
							0, G_MAXINT,
							0,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

	/**
	 * XfdashboardFlowLayout:column-spacing:
	 *
	 * The spacing between columns, in pixels; the value of this property is
	 * honoured by horizontal non-overflowing layouts and by vertical
	 * overflowing layouts.
	 */
	XfdashboardFlowLayoutProperties[PROP_COLUMN_SPACING]=
		g_param_spec_int("column-spacing",
							"Column spacing",
							"The spacing between columns",
							0, G_MAXINT,
							0,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

	/**
	 * XfdashboardFlowLayout:min-row-height:
	 *
	 * The minimum height for each row in the layout, in pixels.
	 */
	XfdashboardFlowLayoutProperties[PROP_MIN_ROW_HEIGHT]=
		g_param_spec_int("min-row-height",
							"Minimum row height",
							"Minimum height for each row",
							-1, G_MAXINT,
							-1,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

	/**
	 * XfdashboardFlowLayout:max-row-height:
	 *
	 * The maximum height for each row in the layout, in pixels.
	 */
	XfdashboardFlowLayoutProperties[PROP_MAX_ROW_HEIGHT]=
		g_param_spec_int("max-row-height",
							"Maximum row height",
							"Maximum height for each row",
							-1, G_MAXINT,
							-1,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

	/**
	 * XfdashboardFlowLayout:min-column-width:
	 *
	 * The minimum width for each column in the layout, in pixels.
	 */
	XfdashboardFlowLayoutProperties[PROP_MIN_COLUMN_WIDTH]=
		g_param_spec_int("min-column-width",
							"Minimum column width",
							"Minimum width for each column",
							-1, G_MAXINT,
							-1,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

	/**
	 * XfdashboardFlowLayout:max-column-width:
	 *
	 * The maximum width for each column in the layout, in pixels.
	 */
	XfdashboardFlowLayoutProperties[PROP_MAX_COLUMN_WIDTH]=
		g_param_spec_int("max-column-width",
							"Maximum column width",
							"Maximum width for each column",
							-1, G_MAXINT,
							-1,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardFlowLayoutProperties);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_flow_layout_init(XfdashboardFlowLayout *self)
{
	XfdashboardFlowLayoutPrivate			*priv;

	priv=self->priv=xfdashboard_flow_layout_get_instance_private(self);

	/* Set default values */
	priv->orientation=GTK_ORIENTATION_HORIZONTAL;
	priv->homogeneous=FALSE;
	priv->rowSpacing=0;
	priv->columnSpacing=0;
	priv->minRowHeight=-1;
	priv->maxRowHeight=-1;
	priv->minColumnWidth=-1;
	priv->maxColumnWidth=-1;
	priv->widget=NULL;
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_flow_layout_new:
 *
 * Creates a new #XfdashboardFlowLayout layout manager with a horizontal
 * orientation.
 *
 * Returns: (transfer full): The newly created #XfdashboardFlowLayout
 */
XfdashboardLayoutManager* xfdashboard_flow_layout_new(void)
{
	return(XFDASHBOARD_LAYOUT_MANAGER(g_object_new(XFDASHBOARD_TYPE_FLOW_LAYOUT, NULL)));
}

/**
 * xfdashboard_flow_layout_get_orientation:
 * @self: A #XfdashboardFlowLayout
 *
 * Retrieves the orientation of the layout manager at @self.
 *
 * Returns: the orientation
 */
GtkOrientation xfdashboard_flow_layout_get_orientation(XfdashboardFlowLayout *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_FLOW_LAYOUT(self), GTK_ORIENTATION_HORIZONTAL);

	return(self->priv->orientation);
}

/**
 * xfdashboard_flow_layout_set_orientation:
 * @self: A #XfdashboardFlowLayout
 * @inOrientation: The new orientation
 *
 * Sets the orientation to @inOrientation of layout manager at @self.
 */
void xfdashboard_flow_layout_set_orientation(XfdashboardFlowLayout *self, GtkOrientation inOrientation)
{
	XfdashboardFlowLayoutPrivate			*priv;

	g_return_if_fail(XFDASHBOARD_IS_FLOW_LAYOUT(self));

	priv=self->priv;

	/* Set new values if changed */
	if(priv->orientation!=inOrientation)
	{
		/* Set new values and notify about properties changes */
		priv->orientation=inOrientation;
		_xfdashboard_flow_layout_orientation_updated(self);
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardFlowLayoutProperties[PROP_ORIENTATION]);

		/* Notify for upcoming layout changes */
		xfdashboard_layout_manager_layout_changed(XFDASHBOARD_LAYOUT_MANAGER(self));
	}
}

/**
 * xfdashboard_flow_layout_get_homogeneous:
 * @self: A #XfdashboardFlowLayout
 *
 * Determines if all children layouted by @self should be all the same size.
 *
 * Returns: %TRUE if all children should be the same size or %FALSE if not
 */
gboolean xfdashboard_flow_layout_get_homogeneous(XfdashboardFlowLayout *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_FLOW_LAYOUT(self), FALSE);

	return(self->priv->homogeneous);
}

/**
 * xfdashboard_flow_layout_set_homogeneous:
 * @self: A #XfdashboardFlowLayout
 * @inHomogeneous: %TRUE to set the box layout as homogeneous
 *
 * Sets whether the box layout at @self will allocate the same size to all
 * children.
 */
void xfdashboard_flow_layout_set_homogeneous(XfdashboardFlowLayout *self, gboolean inHomogeneous)
{
	XfdashboardFlowLayoutPrivate			*priv;

	g_return_if_fail(XFDASHBOARD_IS_FLOW_LAYOUT(self));

	priv=self->priv;

	/* Set new values if changed */
	if(priv->homogeneous!=inHomogeneous)
	{
		/* Set new values and notify about properties changes */
		priv->homogeneous=inHomogeneous;
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardFlowLayoutProperties[PROP_HOMOGENEOUS]);

		/* Notify for upcoming layout changes */
		xfdashboard_layout_manager_layout_changed(XFDASHBOARD_LAYOUT_MANAGER(self));
	}
}

/**
 * xfdashboard_flow_layout_get_row_spacing:
 * @self: A #XfdashboardFlowLayout
 *
 * Determines the space between the rows layouted by @self.
 *
 * Returns: The space between rows
 */
gint xfdashboard_flow_layout_get_row_spacing(XfdashboardFlowLayout *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_FLOW_LAYOUT(self), 0);

	return(self->priv->rowSpacing);
}

/**
 * xfdashboard_flow_layout_set_row_spacing:
 * @self: A #XfdashboardFlowLayout
 * @inSpacing: The spacing to apply between rows
 *
 * Sets how much spacing as provided at @inSpacing to put between the rows by
 * layout manager at @self.
 */
void xfdashboard_flow_layout_set_row_spacing(XfdashboardFlowLayout *self, gint inSpacing)
{
	XfdashboardFlowLayoutPrivate			*priv;

	g_return_if_fail(XFDASHBOARD_IS_FLOW_LAYOUT(self));
	g_return_if_fail(inSpacing>=0);

	priv=self->priv;

	/* Set new values if changed */
	if(priv->rowSpacing!=inSpacing)
	{
		/* Set new values and notify about properties changes */
		priv->rowSpacing=inSpacing;
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardFlowLayoutProperties[PROP_ROW_SPACING]);

		/* Notify for upcoming layout changes */
		xfdashboard_layout_manager_layout_changed(XFDASHBOARD_LAYOUT_MANAGER(self));
	}
}

/**
 * xfdashboard_flow_layout_get_column_spacing:
 * @self: A #XfdashboardFlowLayout
 *
 * Determines the space between the columns layouted by @self.
 *
 * Returns: The space between columns
 */
gint xfdashboard_flow_layout_get_column_spacing(XfdashboardFlowLayout *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_FLOW_LAYOUT(self), 0);

	return(self->priv->columnSpacing);
}

/**
 * xfdashboard_flow_layout_set_column_spacing:
 * @self: A #XfdashboardFlowLayout
 * @inSpacing: The spacing to apply between columns
 *
 * Sets how much spacing as provided at @inSpacing to put between the columns by
 * layout manager at @self.
 */
void xfdashboard_flow_layout_set_column_spacing(XfdashboardFlowLayout *self, gint inSpacing)
{
	XfdashboardFlowLayoutPrivate			*priv;

	g_return_if_fail(XFDASHBOARD_IS_FLOW_LAYOUT(self));
	g_return_if_fail(inSpacing>=0);

	priv=self->priv;

	/* Set new values if changed */
	if(priv->columnSpacing!=inSpacing)
	{
		/* Set new values and notify about properties changes */
		priv->columnSpacing=inSpacing;
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardFlowLayoutProperties[PROP_COLUMN_SPACING]);

		/* Notify for upcoming layout changes */
		xfdashboard_layout_manager_layout_changed(XFDASHBOARD_LAYOUT_MANAGER(self));
	}
}

/**
 * xfdashboard_flow_layout_get_row_height:
 * @self: A #XfdashboardFlowLayout
 * @outMinHeight: (out): Return location for the minimum row height, or %NULL
 * @outMaxHeight: (out): Return location for the maximum row height, or %NULL
 *
 * Retrieves the minimum row height at @outMinHeight, if not %NULL, and maximum
 * row height at @outMaxHeight, if not %NULL, from layout at @self.
 */
void xfdashboard_flow_layout_get_row_height(XfdashboardFlowLayout *self, gint *outMinHeight, gint *outMaxHeight)
{
	XfdashboardFlowLayoutPrivate			*priv;

	g_return_if_fail(XFDASHBOARD_IS_FLOW_LAYOUT(self));

	priv=self->priv;

	/* Store values */
	if(outMinHeight) *outMinHeight=priv->minRowHeight;
	if(outMaxHeight) *outMaxHeight=priv->maxRowHeight;
}

/**
 * xfdashboard_flow_layout_set_row_height:
 * @layout: A #ClutterFlowLayout
 * @inMinHeight: The minimum height of a row or -1
 * @inMaxHeight: the maximum height of a row or -1
 *
 * Sets the minimum row height from @inMinHeight and the maximum row height
 * from @inMaxHeight that a row can have at layout at @self. A value of -1
 * lets the layout manager ignore this limitation.
 */
void xfdashboard_flow_layout_set_row_height(XfdashboardFlowLayout *self, gint inMinHeight, gint inMaxHeight)
{
	XfdashboardFlowLayoutPrivate			*priv;

	g_return_if_fail(XFDASHBOARD_IS_FLOW_LAYOUT(self));
	g_return_if_fail(inMinHeight>=-1);
	g_return_if_fail(inMaxHeight>=-1);

	priv=self->priv;

	/* Set new values if changed */
	if(priv->minRowHeight!=inMinHeight ||
		priv->maxRowHeight!=inMaxHeight)
	{
		/* Freeze notification */
		g_object_freeze_notify(G_OBJECT(self));

		/* Set new values and queue notification about properties changes */
		if(priv->minRowHeight!=inMinHeight)
		{
			priv->minRowHeight=inMinHeight;
			g_object_notify_by_pspec(G_OBJECT(self), XfdashboardFlowLayoutProperties[PROP_MIN_ROW_HEIGHT]);
		}

		if(priv->maxRowHeight!=inMaxHeight)
		{
			priv->maxRowHeight=inMaxHeight;
			g_object_notify_by_pspec(G_OBJECT(self), XfdashboardFlowLayoutProperties[PROP_MAX_ROW_HEIGHT]);
		}

		/* Thaw notifications to get them send now */
		g_object_thaw_notify(G_OBJECT(self));

		/* Notify for upcoming layout changes */
		xfdashboard_layout_manager_layout_changed(XFDASHBOARD_LAYOUT_MANAGER(self));
	}
}

/**
 * xfdashboard_flow_layout_get_column_width:
 * @self: A #XfdashboardFlowLayout
 * @outMinWidth: (out): Return location for the minimum column width, or %NULL
 * @outMaxWidth: (out): Return location for the maximum column width, or %NULL
 *
 * Retrieves the minimum column width at @outMinWidth, if not %NULL, and maximum
 * column width at @outMaxWidth, if not %NULL, from layout at @self.
 */
void xfdashboard_flow_layout_get_column_width(XfdashboardFlowLayout *self, gint *outMinWidth, gint *outMaxWidth)
{
	XfdashboardFlowLayoutPrivate			*priv;

	g_return_if_fail(XFDASHBOARD_IS_FLOW_LAYOUT(self));

	priv=self->priv;

	/* Store values */
	if(outMinWidth) *outMinWidth=priv->minColumnWidth;
	if(outMaxWidth) *outMaxWidth=priv->maxColumnWidth;
}

/**
 * xfdashboard_flow_layout_set_column_width:
 * @layout: A #ClutterFlowLayout
 * @inMinWidth: The minimum width of a column or -1
 * @inMaxWidth: the maximum width of a column or -1
 *
 * Sets the minimum column width from @inMinWidth and the maximum column width
 * from @inMaxWidth that a column can have at layout at @self. A value of -1
 * lets the layout manager ignore this limitation.
 */
void xfdashboard_flow_layout_set_column_width(XfdashboardFlowLayout *self, gint inMinWidth, gint inMaxWidth)
{
	XfdashboardFlowLayoutPrivate			*priv;

	g_return_if_fail(XFDASHBOARD_IS_FLOW_LAYOUT(self));
	g_return_if_fail(inMinWidth>=-1);
	g_return_if_fail(inMaxWidth>=-1);

	priv=self->priv;

	/* Set new values if changed */
	if(priv->minColumnWidth!=inMinWidth ||
		priv->maxColumnWidth!=inMaxWidth)
	{
		/* Freeze notification */
		g_object_freeze_notify(G_OBJECT(self));

		/* Set new values and queue notification about properties changes */
		if(priv->minColumnWidth!=inMinWidth)
		{
			priv->minColumnWidth=inMinWidth;
			g_object_notify_by_pspec(G_OBJECT(self), XfdashboardFlowLayoutProperties[PROP_MIN_COLUMN_WIDTH]);
		}

		if(priv->maxColumnWidth!=inMaxWidth)
		{
			priv->maxColumnWidth=inMaxWidth;
			g_object_notify_by_pspec(G_OBJECT(self), XfdashboardFlowLayoutProperties[PROP_MAX_COLUMN_WIDTH]);
		}

		/* Thaw notifications to get them send now */
		g_object_thaw_notify(G_OBJECT(self));

		/* Notify for upcoming layout changes */
		xfdashboard_layout_manager_layout_changed(XFDASHBOARD_LAYOUT_MANAGER(self));
	}
}
