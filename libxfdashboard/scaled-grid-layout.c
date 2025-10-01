/*
 * scaled-grid-layout: Layouts children in a dynamic table grid (rows and
 *                     columns are inserted and deleted automatically depending
 *                     on the number of child widgets) and scaled to fit the
 *                     allocation of the widget holding all children.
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
 * SECTION:scaled-grid-layout
 * @short_description: A scaling layout manager
 * @include: libxfdashboard/libxfdashboard.h
 *
 * The #XfdashboardScaledGridLayout layout manager is a layout manager which
 * distributes all children in cells.
 *
 * As each child must fit into the allocation of its cell, it will scale down
 * or up the children. Children whose natural size does not fit into allocation
 * will be scaled down and it can scale down much further if all children should
 * be scaled down relatively to the largest one. See function
 * xfdashboard_scaled_grid_layout_set_relative_scale().
 *
 * Children whose natural size is smaller than the allocation of its cell will
 * be scaled up but it can also prevent this upscaling . See function
 * xfdashboard_scaled_grid_layout_set_allow_upscaling().
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/scaled-grid-layout.h>

#include <glib/gi18n-lib.h>
#include <math.h>

#include <libxfdashboard/actor.h>


/* Define this class in GObject system */
struct _XfdashboardScaledGridLayoutPrivate
{
	/* Properties related */
	gint		rowSpacing;
	gint		columnSpacing;
	gboolean	relativeScale;
	gboolean	allowUpscaling;

	/* Instance related */
	gint		rows;
	gint		columns;
	gint		numberChildren;
};

G_DEFINE_TYPE_WITH_PRIVATE(XfdashboardScaledGridLayout,
							xfdashboard_scaled_grid_layout,
							XFDASHBOARD_TYPE_LAYOUT_MANAGER)

/* Properties */
enum
{
	PROP_0,

	PROP_ROW_SPACING,
	PROP_COLUMN_SPACING,
	PROP_RELATIVE_SCALE,
	PROP_ALLOW_UPSCALING,

	PROP_NUMBER_CHILDREN,
	PROP_ROWS,
	PROP_COLUMNS,

	PROP_LAST
};

static GParamSpec* XfdashboardScaledGridLayoutProperties[PROP_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Updates the minimum number of rows and columns needed for layout */
static void _xfdashboard_scaled_grid_layout_update_rows_and_columns(XfdashboardScaledGridLayout *self,
																		GtkWidget *inWidget)
{
	XfdashboardScaledGridLayoutPrivate		*priv;
	GtkSizeRequestMode						requestMode;
	GtkWidget								*child;
	gint									numberChildren;
	gint									rows;
	gint									columns;

	g_return_if_fail(XFDASHBOARD_IS_SCALED_GRID_LAYOUT(self));
	g_return_if_fail(GTK_IS_WIDGET(inWidget));

	priv=self->priv;

	/* Freeze notification */
	g_object_freeze_notify(G_OBJECT(self));

	/* Get number of visible child actors */
	numberChildren=0;
	for(child=gtk_widget_get_first_child(inWidget); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Count visible children */
		if(xfdashboard_actor_should_layout(GTK_WIDGET(child))) numberChildren++;
	}

	if(numberChildren!=priv->numberChildren)
	{
		priv->numberChildren=numberChildren;
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardScaledGridLayoutProperties[PROP_NUMBER_CHILDREN]);
	}

	/* Get request mode to determine if more rows than columns are needed
	 * or the opposite
	 */
	requestMode=gtk_widget_get_request_mode(inWidget);

	/* Calculate and update number of rows and columns */
	rows=columns=0;
	if(priv->numberChildren>0)
	{
		if(requestMode==GTK_SIZE_REQUEST_HEIGHT_FOR_WIDTH)
		{
			rows=ceil(sqrt((double)priv->numberChildren));
			columns=ceil((double)priv->numberChildren / (double)rows);
		}
			else
			{
				columns=ceil(sqrt((double)priv->numberChildren));
				rows=ceil((double)priv->numberChildren / (double)columns);
			}
	}

	if(rows!=priv->rows)
	{
		priv->rows=rows;
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardScaledGridLayoutProperties[PROP_ROWS]);
	}

	if(columns!=priv->columns)
	{
		priv->columns=columns;
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardScaledGridLayoutProperties[PROP_COLUMNS]);
	}

	/* Thaw notification */
	g_object_thaw_notify(G_OBJECT(self));
}


/* IMPLEMENTATION: XfdashboardLayoutManager */

/* Get preferred width of container from its children */
static void _xfdashboard_scaled_grid_layout_get_preferred_width(XfdashboardLayoutManager *inLayoutManager,
																GtkWidget *inWidget,
																gint inForHeight,
																gint *outMinimumWidth,
																gint *outNaturalWidth)
{
	XfdashboardScaledGridLayout				*self;
	XfdashboardScaledGridLayoutPrivate		*priv;
	GtkWidget								*child;
	GtkRequestedSize						childSize;
	GtkRequestedSize						largestSize;
	gint									heightRequest;
	gint									minimumWidth;
	gint									naturalWidth;

	g_return_if_fail(XFDASHBOARD_IS_SCALED_GRID_LAYOUT(inLayoutManager));
	g_return_if_fail(GTK_IS_WIDGET(inWidget));

	self=XFDASHBOARD_SCALED_GRID_LAYOUT(inLayoutManager);
	priv=self->priv;
	minimumWidth=naturalWidth=0;

	/* Update number of rows and columns needed for layout */
	_xfdashboard_scaled_grid_layout_update_rows_and_columns(self, inWidget);

	/* Only determine size of layout if any child is to be considered */
	if(priv->numberChildren>0)
	{
		/* If a height was provided than adjust to number of rows but exclude
		 * row spacing.
		 */
		heightRequest=-1;
		if(inForHeight>=0)
		{
			heightRequest=(inForHeight/priv->rows)-((priv->rows-1)*priv->rowSpacing);
			heightRequest=MAX(0, heightRequest);
		}

		/* Get size of largest child */
		largestSize.minimum_size=largestSize.natural_size=0;

		for(child=gtk_widget_get_first_child(inWidget); child; child=gtk_widget_get_next_sibling(child))
		{
			/* Get preferred width of child */
			gtk_widget_measure(child, GTK_ORIENTATION_HORIZONTAL, heightRequest,  &childSize.minimum_size, &childSize.natural_size, NULL, NULL);

			/* Remember largest width */
			largestSize.minimum_size=MAX(childSize.minimum_size, largestSize.minimum_size);
			largestSize.natural_size=MAX(childSize.natural_size, largestSize.natural_size);
		}

		/* Calculate width */
		minimumWidth=largestSize.minimum_size+((priv->columns-1)*priv->columnSpacing);
		naturalWidth=largestSize.natural_size+((priv->columns-1)*priv->columnSpacing);
	}

	/* Set return values */
	if(outMinimumWidth) *outMinimumWidth=minimumWidth;
	if(outNaturalWidth) *outNaturalWidth=naturalWidth;
}

/* Get preferred height of container from its children */
static void _xfdashboard_scaled_grid_layout_get_preferred_height(XfdashboardLayoutManager *inLayoutManager,
																	GtkWidget *inWidget,
																	gint inForWidth,
																	gint *outMinimumHeight,
																	gint *outNaturalHeight)
{
	XfdashboardScaledGridLayout				*self;
	XfdashboardScaledGridLayoutPrivate		*priv;
	GtkWidget								*child;
	GtkRequestedSize						childSize;
	GtkRequestedSize						largestSize;
	gint									widthRequest;
	gint									minimumHeight;
	gint									naturalHeight;

	g_return_if_fail(XFDASHBOARD_IS_SCALED_GRID_LAYOUT(inLayoutManager));
	g_return_if_fail(GTK_IS_WIDGET(inWidget));

	self=XFDASHBOARD_SCALED_GRID_LAYOUT(inLayoutManager);
	priv=self->priv;
	minimumHeight=naturalHeight=0;

	/* Update number of rows and columns needed for layout */
	_xfdashboard_scaled_grid_layout_update_rows_and_columns(self, inWidget);

	/* Only determine size of layout if any child is to be considered */
	if(priv->numberChildren>0)
	{
		/* If a width was provided than adjust to number of column but exclude
		 * column spacing.
		 */
		widthRequest=-1;
		if(inForWidth>=0)
		{
			widthRequest=(inForWidth/priv->columns)-((priv->columns-1)*priv->columnSpacing);
			widthRequest=MAX(0, widthRequest);
		}

		/* Get size of largest child */
		largestSize.minimum_size=largestSize.natural_size=0;

		for(child=gtk_widget_get_first_child(inWidget); child; child=gtk_widget_get_next_sibling(child))
		{
			/* Get preferred height of child */
			gtk_widget_measure(child, GTK_ORIENTATION_VERTICAL, widthRequest, &childSize.minimum_size, &childSize.natural_size, NULL, NULL);

			/* Remember largest height */
			largestSize.minimum_size=MAX(childSize.minimum_size, largestSize.minimum_size);
			largestSize.natural_size=MAX(childSize.natural_size, largestSize.natural_size);
		}

		/* Calculate width */
		minimumHeight=largestSize.minimum_size+((priv->rows-1)*priv->rowSpacing);
		naturalHeight=largestSize.natural_size+((priv->rows-1)*priv->rowSpacing);
	}

	/* Set return values */
	if(outMinimumHeight) *outMinimumHeight=minimumHeight;
	if(outNaturalHeight) *outNaturalHeight=naturalHeight;
}

/* Re-layout and allocate children of container we manage */
static void _xfdashboard_scaled_grid_layout_allocate(XfdashboardLayoutManager *inLayoutManager,
														GtkWidget *inWidget,
														const GtkAllocation *inAllocation,
														gint inBaseline)

{
	XfdashboardScaledGridLayout				*self;
	XfdashboardScaledGridLayoutPrivate		*priv;
	GtkWidget								*child;
	GtkRequisition							allocationSize;
	GtkRequisition							cellSize;
	GtkRequisition							childSize;
	GtkRequisition							scaledChildSize;
	GtkRequisition							largestSize;
	gint									filledLastCells;
	gint									adjustLineBegin;
	gint									unfilledPadding;
	gint									row, col;
	gint									x, y;
	gint									adjusting;
	gint									cellPadding;
	gfloat									scaleWidth, scaleHeight;
	gfloat									aspectRatio;
	GtkAllocation							childAllocation;

	g_return_if_fail(XFDASHBOARD_IS_SCALED_GRID_LAYOUT(inLayoutManager));
	g_return_if_fail(GTK_IS_WIDGET(inWidget));
	g_return_if_fail(inAllocation);

	self=XFDASHBOARD_SCALED_GRID_LAYOUT(inLayoutManager);
	priv=self->priv;

	/* Update number of rows and columns needed for layout */
	_xfdashboard_scaled_grid_layout_update_rows_and_columns(self, inWidget);

	/* Do nothing if no child is to layout */
	if(priv->numberChildren==0) return;

	g_assert(priv->rows>0);
	g_assert(priv->columns>0);

	/* Get size of each cell in allocation */
	allocationSize.width=inAllocation->width-((priv->columns-1)*priv->columnSpacing);
	allocationSize.height=inAllocation->height-((priv->rows-1)*priv->rowSpacing);

	cellSize.width=allocationSize.width / priv->columns;
	cellSize.height=allocationSize.height / priv->rows;

	/* Iterate through children and find largest one if relative scale is set */
	largestSize.width=largestSize.height=0;
	if(priv->relativeScale)
	{
		for(child=gtk_widget_get_first_child(inWidget); child; child=gtk_widget_get_next_sibling(child))
		{
			/* Only handle visible children */
			if(!xfdashboard_actor_should_layout(GTK_WIDGET(child))) continue;

			/* Get natural size of child and remember the largest one */
			gtk_widget_get_preferred_size(child, NULL, &childSize);

			if(childSize.width>largestSize.width) largestSize.width=childSize.width;
			if(childSize.height>largestSize.height) largestSize.height=childSize.height;
		}
	}

	/* Determine how many columns in last row would not be filled, spread them
	 * over the last rows and calculate padding for each row.
	 */
	filledLastCells=priv->numberChildren % priv->columns;
	adjustLineBegin=(filledLastCells==0 ? 0 : priv->rows-priv->columns+filledLastCells);
	unfilledPadding=cellSize.width/2;

	/* Iterate through child actors and set their new allocation */
	row=col=adjusting=0;
	x=y=cellPadding=0;

	for(child=gtk_widget_get_first_child(inWidget); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Only handle visible children */
		if(!xfdashboard_actor_should_layout(GTK_WIDGET(child))) continue;

		/* Get natural size of child */
		gtk_widget_get_preferred_size(child, NULL, &childSize);

		/* If either width or height is 0 then it is visually hidden and we
		 * skip expensive calculation. This also has the nice effect that
		 * do not perform invalid divisions by zero ;)
		 */
		if(childSize.width>0 && childSize.height>0)
		{
			/* Get scale factor needed to apply to width and height. If no
			 * relative scaling should be performed the scale is always 1.0,
			 * otherwise it is the scale factor of child to the largest one.
			 */
			if(priv->relativeScale)
			{
				/* Get scale factors */
				scaleWidth=(gfloat)childSize.width/(gfloat)largestSize.width;
				scaleHeight=(gfloat)childSize.height/(gfloat)largestSize.height;
			}
				else scaleWidth=scaleHeight=1.0f;

			/* Get aspect ratio factor */
			aspectRatio=(gfloat)childSize.height/(gfloat)childSize.width;

			/* Calculate new size of child */
			scaledChildSize.width=(gfloat)cellSize.width*scaleWidth;
			scaledChildSize.height=(gfloat)scaledChildSize.width*aspectRatio;
			if(scaledChildSize.height>cellSize.height)
			{
				scaledChildSize.height=(gfloat)cellSize.height*scaleHeight;
				scaledChildSize.width=(gfloat)scaledChildSize.height/aspectRatio;
			}

			/* If upscaling should be not be allowed, check if we are upscaling
			 * now and scale back to its size if neccessary.
			 */
			if(!priv->allowUpscaling)
			{
				if(scaledChildSize.width>childSize.width)
				{
					scaledChildSize.width=childSize.width;
					scaledChildSize.height=(gfloat)childSize.width*aspectRatio;
				}

				if(scaledChildSize.height>childSize.height)
				{
					scaledChildSize.height=childSize.height;
					scaledChildSize.width=(gfloat)childSize.height/aspectRatio;
				}
			}
		}
			else
			{
				/* Visually hidden so do not allocate any space */
				scaledChildSize.width=0;
				scaledChildSize.height=0;
			}

		/* Set new allocation of child but respect fixed position of actor */
		childAllocation.x=inAllocation->x+x+((cellSize.width-scaledChildSize.width)/2);
		childAllocation.y=inAllocation->y+y+((cellSize.height-scaledChildSize.height)/2);
		childAllocation.width=scaledChildSize.width;
		childAllocation.height=scaledChildSize.height;

		gtk_widget_size_allocate(child, &childAllocation, inBaseline);

		/* Set up for next child */
		col=(col+1) % (priv->columns-adjusting);
		if(col==0)
		{
			row++;
			if(adjusting==0 && row==adjustLineBegin)
			{
				adjusting=1;
			}
		}

		x=(col*(cellSize.width+priv->columnSpacing))+(adjusting*unfilledPadding);
		y=row*(cellSize.height+priv->rowSpacing);
	}
}


/* IMPLEMENTATION: GObject */

/* Set properties */
static void _xfdashboard_scaled_grid_layout_set_property(GObject *inObject,
															guint inPropID,
															const GValue *inValue,
															GParamSpec *inSpec)
{
	XfdashboardScaledGridLayout			*self=XFDASHBOARD_SCALED_GRID_LAYOUT(inObject);
	
	switch(inPropID)
	{
		case PROP_ROW_SPACING:
			xfdashboard_scaled_grid_layout_set_row_spacing(self, g_value_get_float(inValue));
			break;

		case PROP_COLUMN_SPACING:
			xfdashboard_scaled_grid_layout_set_column_spacing(self, g_value_get_float(inValue));
			break;

		case PROP_RELATIVE_SCALE:
			xfdashboard_scaled_grid_layout_set_relative_scale(self, g_value_get_boolean(inValue));
			break;

		case PROP_ALLOW_UPSCALING:
			xfdashboard_scaled_grid_layout_set_allow_upscaling(self, g_value_get_boolean(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_scaled_grid_layout_get_property(GObject *inObject,
															guint inPropID,
															GValue *outValue,
															GParamSpec *inSpec)
{
	XfdashboardScaledGridLayout	*self=XFDASHBOARD_SCALED_GRID_LAYOUT(inObject);

	switch(inPropID)
	{
		case PROP_ROW_SPACING:
			g_value_set_float(outValue, self->priv->rowSpacing);
			break;

		case PROP_COLUMN_SPACING:
			g_value_set_float(outValue, self->priv->columnSpacing);
			break;

		case PROP_RELATIVE_SCALE:
			g_value_set_boolean(outValue, self->priv->relativeScale);
			break;

		case PROP_ALLOW_UPSCALING:
			g_value_set_boolean(outValue, self->priv->allowUpscaling);
			break;

		case PROP_NUMBER_CHILDREN:
			g_value_set_int(outValue, self->priv->numberChildren);
			break;

		case PROP_ROWS:
			g_value_set_int(outValue, self->priv->rows);
			break;

		case PROP_COLUMNS:
			g_value_set_int(outValue, self->priv->columns);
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
static void xfdashboard_scaled_grid_layout_class_init(XfdashboardScaledGridLayoutClass *klass)
{
	XfdashboardLayoutManagerClass	*layoutClass=XFDASHBOARD_LAYOUT_MANAGER_CLASS(klass);
	GObjectClass					*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	layoutClass->get_preferred_width=_xfdashboard_scaled_grid_layout_get_preferred_width;
	layoutClass->get_preferred_height=_xfdashboard_scaled_grid_layout_get_preferred_height;
	layoutClass->allocate=_xfdashboard_scaled_grid_layout_allocate;

	gobjectClass->set_property=_xfdashboard_scaled_grid_layout_set_property;
	gobjectClass->get_property=_xfdashboard_scaled_grid_layout_get_property;

	/* Define properties */
	/**
	 * XfdashboardScaledGridLayout:row-spacing:
	 *
	 * The spacing between rows, in pixels.
	 */
	XfdashboardScaledGridLayoutProperties[PROP_ROW_SPACING]=
		g_param_spec_float("row-spacing",
								"Row spacing",
								"The spacing between rows in table",
								0.0f,
								G_MAXFLOAT,
								0.0f,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardScaledGridLayout:column-spacing:
	 *
	 * The spacing between columns, in pixels.
	 */
	XfdashboardScaledGridLayoutProperties[PROP_COLUMN_SPACING]=
		g_param_spec_float("column-spacing",
								"Column spacing",
								"The spacing between columns in table",
								0.0f,
								G_MAXFLOAT,
								0.0f,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardScaledGridLayout:relative-scale:
	 *
	 * Whether this layout manager should scale down all children appropriately
	 * and relative to largest child.
	 */
	XfdashboardScaledGridLayoutProperties[PROP_RELATIVE_SCALE]=
		g_param_spec_boolean("relative-scale",
								"Relative scale",
								"Whether all children should be scaled relatively to largest child",
								FALSE,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardScaledGridLayout:allow-upscaling:
	 *
	 * Whether this layout manager is allowed to upscale any child beyond its
	 * natural size.
	 */
	XfdashboardScaledGridLayoutProperties[PROP_ALLOW_UPSCALING]=
		g_param_spec_boolean("allow-upscaling",
								"Allow upscaling",
								"Whether this layout manager is allowed to upscale any child beyond its natural size",
								FALSE,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardScaledGridLayout:number-children:
	 *
	 * Current number of widgets in this layout.
	 */
	XfdashboardScaledGridLayoutProperties[PROP_NUMBER_CHILDREN]=
		g_param_spec_int("number-children",
								"Number children",
								"Current number of widgets in this layout",
								0,
								G_MAXINT,
								0,
								G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardScaledGridLayout:rows:
	 *
	 * Current number of rows in this layout.
	 */
	XfdashboardScaledGridLayoutProperties[PROP_ROWS]=
		g_param_spec_int("rows",
								"Rows",
								"Current number of rows in this layout",
								0,
								G_MAXINT,
								0,
								G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardScaledGridLayout:columns:
	 *
	 * Current number of columns in this layout.
	 */
	XfdashboardScaledGridLayoutProperties[PROP_COLUMNS]=
		g_param_spec_int("columns",
								"Columns",
								"Current number of columns in this layout",
								0,
								G_MAXINT,
								0,
								G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);
	
	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardScaledGridLayoutProperties);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_scaled_grid_layout_init(XfdashboardScaledGridLayout *self)
{
	XfdashboardScaledGridLayoutPrivate	*priv;

	priv=self->priv=xfdashboard_scaled_grid_layout_get_instance_private(self);

	/* Set default values */
	priv->rowSpacing=0;
	priv->columnSpacing=0;
	priv->relativeScale=FALSE;
	priv->allowUpscaling=FALSE;

	priv->rows=0;
	priv->columns=0;
	priv->numberChildren=0;
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_scaled_grid_layout_new:
 *
 * Creates a new #XfdashboardScaledGridLayout layout manager.
 *
 * Returns: (transfer full): The newly created #XfdashboardFlowLayout
 */
XfdashboardLayoutManager* xfdashboard_scaled_grid_layout_new(void)
{
	return(XFDASHBOARD_LAYOUT_MANAGER(g_object_new(XFDASHBOARD_TYPE_SCALED_GRID_LAYOUT, NULL)));
}

/**
 * xfdashboard_scaled_grid_layout_get_number_children:
 * @self: A #XfdashboardScaledGridLayout
 *
 * Retrieves number of visible widgets of the layout manager at @self.
 *
 * Returns: The number of widgets
 */
gint xfdashboard_scaled_grid_layout_get_number_children(XfdashboardScaledGridLayout *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SCALED_GRID_LAYOUT(self), 0);

	return(self->priv->numberChildren);
}

/**
 * xfdashboard_scaled_grid_layout_get_rows:
 * @self: A #XfdashboardScaledGridLayout
 *
 * Retrieves number of rows of the layout manager at @self.
 *
 * Returns: The number of rows
 */
gint xfdashboard_scaled_grid_layout_get_rows(XfdashboardScaledGridLayout *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SCALED_GRID_LAYOUT(self), 0);

	return(self->priv->rows);
}

/**
 * xfdashboard_scaled_grid_layout_get_columns:
 * @self: A #XfdashboardScaledGridLayout
 *
 * Retrieves number of columns of the layout manager at @self.
 *
 * Returns: The number of columns
 */
gint xfdashboard_scaled_grid_layout_get_columns(XfdashboardScaledGridLayout *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SCALED_GRID_LAYOUT(self), 0);

	return(self->priv->columns);
}

/**
 * xfdashboard_scaled_grid_layout_get_relative_scale:
 * @self: A #XfdashboardScaledGridLayout
 *
 * Retrieves whether all children at layout manager at @self should be scaled
 * down relatively to largest child.
 *
 * It returns %TRUE if children should be scaled down relatively to largest
 * child at the layout manager.
 *
 * It returns %FALSE if all children should fit into their allocation including
 * upscaling if necessary.
 *
 * Returns: %TRUE if children should be scaled down or %FALSE if not
 */
gboolean xfdashboard_scaled_grid_layout_get_relative_scale(XfdashboardScaledGridLayout *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SCALED_GRID_LAYOUT(self), FALSE);

	return(self->priv->relativeScale);
}

/**
 * xfdashboard_scaled_grid_layout_set_relative_scale:
 * @self: A #XfdashboardScaledGridLayout
 * @inScaling: %TRUE to scale down children relatively to largest one
 *
 * Sets whether all children at layout manager at @self should be scaled down
 * relatively to largest child.
 *
 * If @inScaling is set to %TRUE all children will be scaled down appropriately
 * and relatively to the largest child at the layout manager.
 *
 * It @inScaline is set to %FALSE all children will fit into their allocation
 * calculated, including upscaling if necessary. To prevent any child to get
 * upscaled beyond their natural size, see
 * xfdashboard_scaled_grid_layout_set_allow_upscaling().
 */
void xfdashboard_scaled_grid_layout_set_relative_scale(XfdashboardScaledGridLayout *self, gboolean inScaling)
{
	XfdashboardScaledGridLayoutPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_SCALED_GRID_LAYOUT(self));

	priv=self->priv;

	/* Set new value if changed */
	if(priv->relativeScale!=inScaling)
	{
		/* Set new value and notify about property change */
		priv->relativeScale=inScaling;
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardScaledGridLayoutProperties[PROP_RELATIVE_SCALE]);

		/* Notify for upcoming layout changes */
		xfdashboard_layout_manager_layout_changed(XFDASHBOARD_LAYOUT_MANAGER(self));
	}
}

/**
 * xfdashboard_scaled_grid_layout_get_allow_upscaling:
 * @self: A #XfdashboardScaledGridLayout
 *
 * Retrieves whether the layout manager at @self is allowed to upscale any child
 * beyond its natural size.
 *
 * Returns: %TRUE if it is allowed upscale any child or %FALSE if not
 */
gboolean xfdashboard_scaled_grid_layout_get_allow_upscaling(XfdashboardScaledGridLayout *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SCALED_GRID_LAYOUT(self), FALSE);

	return(self->priv->allowUpscaling);
}

/**
 * xfdashboard_scaled_grid_layout_set_allow_upscaling:
 * @self: A #XfdashboardScaledGridLayout
 * @inAllowUpscaling: %TRUE to allow upscaling of any child
 *
 * Sets whether the layout manager at @self is allowed that any child is
 * upscaled beyond their natural size.
 */
void xfdashboard_scaled_grid_layout_set_allow_upscaling(XfdashboardScaledGridLayout *self, gboolean inAllowUpscaling)
{
	XfdashboardScaledGridLayoutPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_SCALED_GRID_LAYOUT(self));

	priv=self->priv;

	/* Set new value if changed */
	if(priv->allowUpscaling!=inAllowUpscaling)
	{
		/* Set new value and notify about property change */
		priv->allowUpscaling=inAllowUpscaling;
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardScaledGridLayoutProperties[PROP_ALLOW_UPSCALING]);

		/* Notify for upcoming layout changes */
		xfdashboard_layout_manager_layout_changed(XFDASHBOARD_LAYOUT_MANAGER(self));
	}
}

/**
 * xfdashboard_scaled_grid_layout_set_spacing:
 * @self: A #XfdashboardScaledGridLayout
 * @inSpacing: The spacing to apply between rows and columns
 *
 * Sets how much spacing as provided at @inSpacing to put between the rows and
 * columns by layout manager at @self.
 *
 * This function is the logical equivalent of:
 *
 * |[<!-- language="C" -->
 *   xfdashboard_scaled_grid_layout_set_row_spacing(self, inSpacing);
 *   xfdashboard_scaled_grid_layout_set_column_spacing(self, inSpacing);
 * ]|
 */
void xfdashboard_scaled_grid_layout_set_spacing(XfdashboardScaledGridLayout *self, gint inSpacing)
{
	XfdashboardScaledGridLayoutPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_SCALED_GRID_LAYOUT(self));
	g_return_if_fail(inSpacing>=0);

	priv=self->priv;

	/* Set new values if changed */
	if(priv->rowSpacing!=inSpacing || priv->columnSpacing!=inSpacing)
	{
		/* Set new values and notify about properties changes */
		priv->rowSpacing=inSpacing;
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardScaledGridLayoutProperties[PROP_ROW_SPACING]);

		priv->columnSpacing=inSpacing;
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardScaledGridLayoutProperties[PROP_COLUMN_SPACING]);

		/* Notify for upcoming layout changes */
		xfdashboard_layout_manager_layout_changed(XFDASHBOARD_LAYOUT_MANAGER(self));
	}
}

/**
 * xfdashboard_scaled_grid_layout_get_row_spacing:
 * @self: A #XfdashboardScaledGridLayout
 *
 * Determines the space between the rows layouted by @self.
 *
 * Returns: The space between rows
 */
gint xfdashboard_scaled_grid_layout_get_row_spacing(XfdashboardScaledGridLayout *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SCALED_GRID_LAYOUT(self), 0);

	return(self->priv->rowSpacing);
}

/**
 * xfdashboard_scaled_grid_layout_set_row_spacing:
 * @self: A #XfdashboardScaledGridLayout
 * @inSpacing: The spacing to apply between rows
 *
 * Sets how much spacing as provided at @inSpacing to put between the rows by
 * layout manager at @self.
 */
void xfdashboard_scaled_grid_layout_set_row_spacing(XfdashboardScaledGridLayout *self, gint inSpacing)
{
	XfdashboardScaledGridLayoutPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_SCALED_GRID_LAYOUT(self));
	g_return_if_fail(inSpacing>=0);

	priv=self->priv;

	/* Set new value if changed */
	if(priv->rowSpacing!=inSpacing)
	{
		/* Set new value and notify about property change */
		priv->rowSpacing=inSpacing;
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardScaledGridLayoutProperties[PROP_ROW_SPACING]);

		/* Notify for upcoming layout changes */
		xfdashboard_layout_manager_layout_changed(XFDASHBOARD_LAYOUT_MANAGER(self));
	}
}

/**
 * xfdashboard_scaled_grid_layout_get_column_spacing:
 * @self: A #XfdashboardScaledGridLayout
 *
 * Determines the space between the columns layouted by @self.
 *
 * Returns: The space between columns
 */
gint xfdashboard_scaled_grid_layout_get_column_spacing(XfdashboardScaledGridLayout *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SCALED_GRID_LAYOUT(self), 0.0f);

	return(self->priv->columnSpacing);
}

/**
 * xfdashboard_scaled_grid_layout_set_column_spacing:
 * @self: A #XfdashboardScaledGridLayout
 * @inSpacing: The spacing to apply between columns
 *
 * Sets how much spacing as provided at @inSpacing to put between the columns by
 * layout manager at @self.
 */
void xfdashboard_scaled_grid_layout_set_column_spacing(XfdashboardScaledGridLayout *self, gint inSpacing)
{
	XfdashboardScaledGridLayoutPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_SCALED_GRID_LAYOUT(self));
	g_return_if_fail(inSpacing>=0);

	priv=self->priv;

	/* Set new value if changed */
	if(priv->columnSpacing!=inSpacing)
	{
		/* Set new value and notify about property change */
		priv->columnSpacing=inSpacing;
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardScaledGridLayoutProperties[PROP_COLUMN_SPACING]);

		/* Notify for upcoming layout changes */
		xfdashboard_layout_manager_layout_changed(XFDASHBOARD_LAYOUT_MANAGER(self));
	}
}
