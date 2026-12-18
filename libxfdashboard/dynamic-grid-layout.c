/*
 * dynamic-grid-layout: Layouts children in a dynamic table grid, i.e. rows and
 *                      columns are inserted and deleted automatically depending
 *                      on the number of children.
 * 
 * Copyright 2012-2026 Stephan Haller <nomad@froevel.de>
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
 * SECTION:dynamic-grid-layout
 * @short_description: A layout manager arranging child widgets in rows and
 *   columns.
 * @include: libxfdashboard/libxfdashboard.h
 *
 * The #XfdashboardDynamicGridLayout layout manager is a layout manager
 * arranging the child widgets in rows or columns whereby the number of rows
 * and columns will be inserted or deleted automatically depending on the number
 * of visible children. All cells in the rows and columns will get the same size
 * determined dynamically by the largest of their minimum sizes.
 */

#include <libxfdashboard/dynamic-grid-layout.h>

#include <glib/gi18n-lib.h>
#include <math.h>

#include <libxfdashboard/actor.h>


/* Define this class in GObject system */
struct _XfdashboardDynamicGridLayoutPrivate
{
	/* Properties related */
	gint				rowSpacing;
	gint				columnSpacing;

	/* Instance related */
	gint				numberChildren;
	gint				rows;
	gint				columns;

	GArray				*columnCoords;
	GArray				*rowCoords;

	GtkWidget			*widget;
};

G_DEFINE_TYPE_WITH_CODE(XfdashboardDynamicGridLayout,
						xfdashboard_dynamic_grid_layout,
						XFDASHBOARD_TYPE_LAYOUT_MANAGER,
						G_ADD_PRIVATE(XfdashboardDynamicGridLayout))

/* Properties */
enum
{
	PROP_0,

	PROP_ROW_SPACING,
	PROP_COLUMN_SPACING,

	PROP_NUMBER_CHILDREN,
	PROP_ROWS,
	PROP_COLUMNS,

	PROP_LAST
};

static GParamSpec* XfdashboardDynamicGridLayoutProperties[PROP_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Updates data needed for layout in dynamic number of columns */
static void _xfdashboard_dynamic_grid_layout_update_data_horizontal(XfdashboardDynamicGridLayout *self,
																	GtkWidget *inWidget,
																	gint inWidth,
																	gint inHeight)
{
	XfdashboardDynamicGridLayoutPrivate		*priv;
	GtkWidget								*child;
	gint									numberChildren;
	gint									rows, columns;
	GtkRequisition							childSize;
	GtkRequisition							largestSize;
	gint									i;
	gint									x, y;
	GtkSizeRequestMode						requestMode;
	gint									occupiedSpace;
	gint									extraSpace;
	gint									extraSpaceToChild;
	gint									extraSpaceRemaining;

	g_return_if_fail(XFDASHBOARD_IS_DYNAMIC_GRID_LAYOUT(self));
	g_return_if_fail(GTK_IS_WIDGET(inWidget));

	priv=self->priv;

	/* Freeze notification */
	g_object_freeze_notify(G_OBJECT(self));

	/* Step one: Get number of visible child actors and determine largest width
	 * and height of all visible child actors' natural size.
	 */
	numberChildren=0;
	largestSize.width=largestSize.height=0;
	for(child=gtk_widget_get_first_child(inWidget); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Handle only visible children */
		if(!xfdashboard_actor_should_layout(GTK_WIDGET(child))) continue;

		/* Count visible children */
		numberChildren++;

		/* Check if either width and/or height of child is the largest one */
		gtk_widget_get_preferred_size(child, &childSize, NULL);
		largestSize.width=MAX(largestSize.width, childSize.width);
		largestSize.height=MAX(largestSize.height, childSize.height);
	}

	if(numberChildren!=priv->numberChildren)
	{
		priv->numberChildren=numberChildren;
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardDynamicGridLayoutProperties[PROP_NUMBER_CHILDREN]);
	}

	/* Step two: Get request mode of container to layout. The request will be
	 *           overriden if any of given width or height is not set (< 0)
	 */
	requestMode=gtk_widget_get_request_mode(inWidget);

	if(inWidth<0) requestMode=GTK_SIZE_REQUEST_WIDTH_FOR_HEIGHT;
		else if(inHeight<0) requestMode=GTK_SIZE_REQUEST_HEIGHT_FOR_WIDTH;

	/* Step three: Determine number of rows and columns */
	if(inWidth<0 && inHeight<0)
	{
		columns=priv->numberChildren;
		rows=1;
	}
		else if(requestMode==GTK_SIZE_REQUEST_HEIGHT_FOR_WIDTH)
		{
			columns=MIN(ceil((gfloat)inWidth/(gfloat)largestSize.width), priv->numberChildren)+1;
			do
			{
				columns--;
				childSize.width=(columns*largestSize.width)+((columns-1)*priv->columnSpacing);
			}
			while(columns>1 && childSize.width>inWidth);

			largestSize.width=(inWidth-((columns-1)*priv->columnSpacing)) / columns;
			rows=ceil((gfloat)priv->numberChildren / (gfloat)columns);
		}
		else if(requestMode==GTK_SIZE_REQUEST_WIDTH_FOR_HEIGHT)
		{
			rows=MIN(ceil((gfloat)inHeight/(gfloat)largestSize.height), priv->numberChildren)+1;
			do
			{
				rows--;
				childSize.height=(rows*largestSize.height)+((rows-1)*priv->rowSpacing);
			}
			while(rows>1 && childSize.height>inHeight);

			largestSize.height=(inHeight-((rows-1)*priv->rowSpacing)) / rows;
			columns=ceil((gfloat)priv->numberChildren / (gfloat)rows);
		}
		else
		{
			g_assert_not_reached();
		}

	if(rows!=priv->rows)
	{
		priv->rows=rows;
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardDynamicGridLayoutProperties[PROP_ROWS]);
	}

	if(columns!=priv->columns)
	{
		priv->columns=columns;
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardDynamicGridLayoutProperties[PROP_COLUMNS]);
	}

	/* Step four: Determine column coordinates but take case of extra space to
	 * distribute to children at each row.
	 */
	if(priv->columnCoords)
	{
		g_array_free(priv->columnCoords, TRUE);
		priv->columnCoords=NULL;
	}

	occupiedSpace=columns*largestSize.width;
	occupiedSpace+=(priv->columns-1)*priv->columnSpacing;

	extraSpace=extraSpaceToChild=extraSpaceRemaining=0;
	if(numberChildren>0)
	{
		extraSpace=inWidth-occupiedSpace;
		extraSpaceToChild=extraSpace / numberChildren;
		extraSpaceRemaining=extraSpace % numberChildren;
	}

	priv->columnCoords=g_array_new(FALSE, FALSE, sizeof(gint));
	x=0;
	for(i=0, child=gtk_widget_get_first_child(inWidget); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Handle only visible children */
		if(!xfdashboard_actor_should_layout(GTK_WIDGET(child))) continue;

		/* Store columns coordinate */
		g_array_append_val(priv->columnCoords, x);

		/* Calculate next column coordinate */
		x+=(largestSize.width+priv->columnSpacing);
		if(extraSpace>0)
		{
			x+=extraSpaceToChild;
			if(extraSpaceRemaining>0)
			{
				x++;
				extraSpaceRemaining--;
			}
		}

		/* Increase counter of visible children */
		i++;
	}

	g_array_append_val(priv->columnCoords, x);

	/* Step five: Determine row coordinates */
	if(priv->rowCoords)
	{
		g_array_free(priv->rowCoords, TRUE);
		priv->rowCoords=NULL;
	}

	largestSize.height=0;
	if(priv->columns>0)
	{
		for(i=0, child=gtk_widget_get_first_child(inWidget); child; child=gtk_widget_get_next_sibling(child))
		{
			/* Handle only visible children */
			if(!xfdashboard_actor_should_layout(GTK_WIDGET(child))) continue;

			/* Get height of currently iterated child for column width */
			childSize.width=g_array_index(priv->columnCoords, gint, (i % priv->columns)+1);
			childSize.width-=g_array_index(priv->columnCoords, gint, i % priv->columns);
			childSize.width-=priv->columnSpacing;
			gtk_widget_measure(child, GTK_ORIENTATION_VERTICAL, childSize.width, &childSize.height, NULL, NULL, NULL);

			/* Determine the largest height of all child widgets */
			largestSize.height=MAX(largestSize.height, childSize.height);

			/* Increase counter of visible children */
			i++;
		}
	}

	priv->rowCoords=g_array_new(FALSE, FALSE, sizeof(gint));
	y=0;
	for(i=0; i<=priv->rows; i++)
	{
		/* Store columns coordinate */
		g_array_append_val(priv->rowCoords, y);

		/* Calculate next row coordinate */
		y+=(largestSize.height+priv->rowSpacing);
	}

	/* Thaw notification */
	g_object_thaw_notify(G_OBJECT(self));
}


/* IMPLEMENTATION: XfdashboardLayoutManager */

/* Get preferred width of widget from its children */
static void _xfdashboard_dynamic_grid_layout_get_preferred_width(XfdashboardLayoutManager *inLayoutManager,
																	GtkWidget *inWidget,
																	gint inForHeight,
																	gint *outMinimumWidth,
																	gint *outNaturalWidth)
{
	XfdashboardDynamicGridLayout			*self;
	XfdashboardDynamicGridLayoutPrivate		*priv;
	gint									minimumWidth, naturalWidth;

	g_return_if_fail(XFDASHBOARD_IS_DYNAMIC_GRID_LAYOUT(inLayoutManager));
	g_return_if_fail(GTK_IS_WIDGET(inWidget));

	self=XFDASHBOARD_DYNAMIC_GRID_LAYOUT(inLayoutManager);
	priv=self->priv;
	minimumWidth=0;
	naturalWidth=0;

	/* Update data needed for layout */
	_xfdashboard_dynamic_grid_layout_update_data_horizontal(self, inWidget, -1, inForHeight);

	/* Calculate width */
	if(priv->columns>0)
	{
		minimumWidth=(priv->columns-1)*priv->columnSpacing;
		naturalWidth=g_array_index(priv->columnCoords, gint, priv->columns);
	}

	/* Set return values */
	if(outMinimumWidth) *outMinimumWidth=minimumWidth;
	if(outNaturalWidth) *outNaturalWidth=naturalWidth;
}

/* Get preferred height of widget from its children */
static void _xfdashboard_dynamic_grid_layout_get_preferred_height(XfdashboardLayoutManager *inLayoutManager,
																	GtkWidget *inWidget,
																	gint inForWidth,
																	gint *outMinimumHeight,
																	gint *outNaturalHeight)
{
	XfdashboardDynamicGridLayout			*self;
	XfdashboardDynamicGridLayoutPrivate		*priv;
	gint									minimumHeight, naturalHeight;

	g_return_if_fail(XFDASHBOARD_IS_DYNAMIC_GRID_LAYOUT(inLayoutManager));
	g_return_if_fail(GTK_IS_WIDGET(inWidget));

	self=XFDASHBOARD_DYNAMIC_GRID_LAYOUT(inLayoutManager);
	priv=self->priv;
	minimumHeight=0;
	naturalHeight=0;

	/* Update data needed for layout */
	_xfdashboard_dynamic_grid_layout_update_data_horizontal(self, inWidget, inForWidth, -1);

	/* Calculate height */
	if(priv->rows>0)
	{
		minimumHeight=(priv->rows-1)*priv->rowSpacing;
		naturalHeight=g_array_index(priv->rowCoords, gint, priv->rows);
	}

	/* Set return values */
	if(outMinimumHeight) *outMinimumHeight=minimumHeight;
	if(outNaturalHeight) *outNaturalHeight=naturalHeight;
}

/* Re-layout and allocate children of container we manage */
static void _xfdashboard_dynamic_grid_layout_allocate(XfdashboardLayoutManager *inLayoutManager,
														GtkWidget *inWidget,
														const GtkAllocation *inAllocation,
														gint inBaseline)
{
	XfdashboardDynamicGridLayout			*self;
	XfdashboardDynamicGridLayoutPrivate		*priv;
	GtkWidget								*child;
	gint									column, row, i;
	GtkAllocation							childAllocation;
	GtkRequisition							childSize;

	g_return_if_fail(XFDASHBOARD_IS_DYNAMIC_GRID_LAYOUT(inLayoutManager));
	g_return_if_fail(GTK_IS_WIDGET(inWidget));

	self=XFDASHBOARD_DYNAMIC_GRID_LAYOUT(inLayoutManager);
	priv=self->priv;

	/* Update data needed for layout */
	_xfdashboard_dynamic_grid_layout_update_data_horizontal(self, inWidget, inAllocation->width, inAllocation->height);

	/* Determine allocation for each visible child */
	i=0;
	for(child=gtk_widget_get_first_child(inWidget); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Handle only visible children */
		if(!xfdashboard_actor_should_layout(GTK_WIDGET(child))) continue;

		/* Get column and row for child */
		column=i % priv->columns;
		row=i / priv->columns;

		/* Get available allocation space for child */
		childAllocation.x=g_array_index(priv->columnCoords, gint, column);
		childAllocation.y=g_array_index(priv->rowCoords, gint, row);
		childAllocation.width=g_array_index(priv->columnCoords, gint, column+1)-childAllocation.x-priv->columnSpacing;
		childAllocation.height=g_array_index(priv->rowCoords, gint, row+1)-childAllocation.y-priv->rowSpacing;

		/* If child should not be expanded, center it in available allocation
		 * space for child.
		 */
		gtk_widget_get_preferred_size(child, &childSize, NULL);

		if(!gtk_widget_compute_expand(child, GTK_ORIENTATION_HORIZONTAL))
		{
			childAllocation.x+=(childAllocation.width-childSize.width)/2;
			childAllocation.width=childSize.width;
		}

		if(!gtk_widget_compute_expand(child, GTK_ORIENTATION_VERTICAL))
		{
			childAllocation.y+=(childAllocation.height-childSize.height)/2;
			childAllocation.height=childSize.height;
		}

		/* Set allocation at child */
		gtk_widget_size_allocate(child, &childAllocation, inBaseline);

		/* Increase counter for visible children */
		i++;
	}
}

/* Set container of this layout manager */
static void _xfdashboard_dynamic_grid_layout_set_widget(XfdashboardLayoutManager *inLayoutManager,
														GtkWidget *inWidget)
{
	XfdashboardDynamicGridLayout			*self;
	XfdashboardDynamicGridLayoutPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_DYNAMIC_GRID_LAYOUT(inLayoutManager));

	self=XFDASHBOARD_DYNAMIC_GRID_LAYOUT(inLayoutManager);
	priv=self->priv;

	/* Chain up to set container at layout manager */
	XFDASHBOARD_LAYOUT_MANAGER_CLASS(xfdashboard_dynamic_grid_layout_parent_class)->set_widget(inLayoutManager, inWidget);

	/* Remember the container to update request mode on orientation changes */
	priv->widget=inWidget;
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_dynamic_grid_layout_dispose(GObject *inObject)
{
	XfdashboardDynamicGridLayout			*self=XFDASHBOARD_DYNAMIC_GRID_LAYOUT(inObject);
	XfdashboardDynamicGridLayoutPrivate		*priv=self->priv;

	/* Dispose allocated resources */
	if(priv->columnCoords)
	{
		g_array_free(priv->columnCoords, TRUE);
		priv->columnCoords=NULL;
	}

	if(priv->rowCoords)
	{
		g_array_free(priv->rowCoords, TRUE);
		priv->rowCoords=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_dynamic_grid_layout_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_dynamic_grid_layout_set_property(GObject *inObject,
															guint inPropID,
															const GValue *inValue,
															GParamSpec *inSpec)
{
	XfdashboardDynamicGridLayout	*self=XFDASHBOARD_DYNAMIC_GRID_LAYOUT(inObject);
	
	switch(inPropID)
	{
		case PROP_ROW_SPACING:
			xfdashboard_dynamic_grid_layout_set_row_spacing(self, g_value_get_int(inValue));
			break;

		case PROP_COLUMN_SPACING:
			xfdashboard_dynamic_grid_layout_set_column_spacing(self, g_value_get_int(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_dynamic_grid_layout_get_property(GObject *inObject,
															guint inPropID,
															GValue *outValue,
															GParamSpec *inSpec)
{
	XfdashboardDynamicGridLayout	*self=XFDASHBOARD_DYNAMIC_GRID_LAYOUT(inObject);

	switch(inPropID)
	{
		case PROP_ROW_SPACING:
			g_value_set_int(outValue, self->priv->rowSpacing);
			break;

		case PROP_COLUMN_SPACING:
			g_value_set_int(outValue, self->priv->columnSpacing);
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
static void xfdashboard_dynamic_grid_layout_class_init(XfdashboardDynamicGridLayoutClass *klass)
{
	XfdashboardLayoutManagerClass		*layoutClass=XFDASHBOARD_LAYOUT_MANAGER_CLASS(klass);
	GObjectClass						*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	layoutClass->get_preferred_width=_xfdashboard_dynamic_grid_layout_get_preferred_width;
	layoutClass->get_preferred_height=_xfdashboard_dynamic_grid_layout_get_preferred_height;
	layoutClass->allocate=_xfdashboard_dynamic_grid_layout_allocate;
	layoutClass->set_widget=_xfdashboard_dynamic_grid_layout_set_widget;

	gobjectClass->dispose=_xfdashboard_dynamic_grid_layout_dispose;
	gobjectClass->set_property=_xfdashboard_dynamic_grid_layout_set_property;
	gobjectClass->get_property=_xfdashboard_dynamic_grid_layout_get_property;

	/* Define properties */
	/**
	 * XfdashboardDynamicGridLayout:row-spacing:
	 *
	 * The spacing between rows, in pixels.
	 */
	XfdashboardDynamicGridLayoutProperties[PROP_ROW_SPACING]=
		g_param_spec_int("row-spacing",
							"Row spacing",
							"The spacing between rows",
							0,
							G_MAXINT,
							0,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardDynamicGridLayout:column-spacing:
	 *
	 * The spacing between columns, in pixels.
	 */
	XfdashboardDynamicGridLayoutProperties[PROP_COLUMN_SPACING]=
		g_param_spec_int("column-spacing",
							"Column spacing",
							"The spacing between columns",
							0,
							G_MAXINT,
							0,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardDynamicGridLayout:number-children:
	 *
	 * The current number of children layouted by layout manager, i.e. all
	 * visible child widgets.
	 */
	XfdashboardDynamicGridLayoutProperties[PROP_NUMBER_CHILDREN]=
		g_param_spec_int("number-children",
							"Number children",
							"Current number of child actors",
							0,
							G_MAXINT,
							0,
							G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardDynamicGridLayout:rows:
	 *
	 * The current number of rows in layout.
	 */
	XfdashboardDynamicGridLayoutProperties[PROP_ROWS]=
		g_param_spec_int("rows",
							"Rows",
							"Current number of rows",
							0,
							G_MAXINT,
							0,
							G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardDynamicGridLayout:columns:
	 *
	 * The current number of columns in layout.
	 */
	XfdashboardDynamicGridLayoutProperties[PROP_COLUMNS]=
		g_param_spec_int("columns",
							"Columns",
							"Current number of columns",
							0,
							G_MAXINT,
							0,
							G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardDynamicGridLayoutProperties);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_dynamic_grid_layout_init(XfdashboardDynamicGridLayout *self)
{
	XfdashboardDynamicGridLayoutPrivate	*priv;

	priv=self->priv=xfdashboard_dynamic_grid_layout_get_instance_private(self);

	/* Set default values */
	priv->rowSpacing=0;
	priv->columnSpacing=0;

	priv->numberChildren=0;
	priv->rows=0;
	priv->columns=0;
	priv->columnCoords=NULL;
	priv->rowCoords=NULL;
	priv->widget=NULL;
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_dynamic_grid_layout_new:
 *
 * Creates a new #XfdashboardDynamicGridLayout layout manager.
 *
 * Returns: (transfer full): The newly created #XfdashboardDynamicGridLayout
 */
XfdashboardLayoutManager* xfdashboard_dynamic_grid_layout_new(void)
{
	return(XFDASHBOARD_LAYOUT_MANAGER(g_object_new(XFDASHBOARD_TYPE_DYNAMIC_GRID_LAYOUT, NULL)));
}

/**
 * xfdashboard_dynamic_grid_layout_get_number_children:
 * @self: A #XfdashboardDynamicGridLayout
 *
 * Determines the number of child widgets layouted by layout manager at @self,
 * i.e. all visible widgets.
 *
 * Returns: The number of visible widgets
 */
gint xfdashboard_dynamic_grid_layout_get_number_children(XfdashboardDynamicGridLayout *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_DYNAMIC_GRID_LAYOUT(self), 0);

	return(self->priv->numberChildren);
}

/**
 * xfdashboard_dynamic_grid_layout_get_rows:
 * @self: A #XfdashboardDynamicGridLayout
 *
 * Determines the number of rows the child widgets are layouted in by layout
 * manager at @self.
 *
 * Returns: The number of rows
 */
gint xfdashboard_dynamic_grid_layout_get_rows(XfdashboardDynamicGridLayout *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_DYNAMIC_GRID_LAYOUT(self), 0);

	return(self->priv->rows);
}

/**
 * xfdashboard_dynamic_grid_layout_get_number_children:
 * @self: A #XfdashboardDynamicGridLayout
 *
 * Determines the number of columns the child widgets are layouted in by layout
 * manager at @self.
 *
 * Returns: The number of columns
 */
gint xfdashboard_dynamic_grid_layout_get_columns(XfdashboardDynamicGridLayout *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_DYNAMIC_GRID_LAYOUT(self), 0);

	return(self->priv->columns);
}

/**
 * xfdashboard_dynamic_grid_layout_set_spacing:
 * @self: A #XfdashboardDynamicGridLayout
 * @inSpacing: The spacing to apply between rows and columns
 *
 * Sets how much spacing as provided at @inSpacing to put between the rows and
 * the columns by layout manager at @self.
 */
void xfdashboard_dynamic_grid_layout_set_spacing(XfdashboardDynamicGridLayout *self, gint inSpacing)
{
	XfdashboardDynamicGridLayoutPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_DYNAMIC_GRID_LAYOUT(self));
	g_return_if_fail(inSpacing>=0);

	priv=self->priv;

	/* Set new values if changed */
	if(priv->rowSpacing!=inSpacing || priv->columnSpacing!=inSpacing)
	{
		/* Set new values and notify about properties changes */
		priv->rowSpacing=inSpacing;
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardDynamicGridLayoutProperties[PROP_ROW_SPACING]);

		priv->columnSpacing=inSpacing;
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardDynamicGridLayoutProperties[PROP_COLUMN_SPACING]);

		/* Notify for upcoming layout changes */
		xfdashboard_layout_manager_layout_changed(XFDASHBOARD_LAYOUT_MANAGER(self));
	}
}

/**
 * xfdashboard_flow_layout_get_row_spacing:
 * @self: A #XfdashboardDynamicGridLayout
 *
 * Determines the space between the rows layouted by @self.
 *
 * Returns: The space between rows
 */
gint xfdashboard_dynamic_grid_layout_get_row_spacing(XfdashboardDynamicGridLayout *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_DYNAMIC_GRID_LAYOUT(self), 0);

	return(self->priv->rowSpacing);
}

/**
 * xfdashboard_dynamic_grid_layout_set_row_spacing:
 * @self: A #XfdashboardDynamicGridLayout
 * @inSpacing: The spacing to apply between rows
 *
 * Sets how much spacing as provided at @inSpacing to put between the rows by
 * layout manager at @self.
 */
void xfdashboard_dynamic_grid_layout_set_row_spacing(XfdashboardDynamicGridLayout *self, gint inSpacing)
{
	XfdashboardDynamicGridLayoutPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_DYNAMIC_GRID_LAYOUT(self));
	g_return_if_fail(inSpacing>=0);

	priv=self->priv;

	/* Set new value if changed */
	if(priv->rowSpacing!=inSpacing)
	{
		/* Set new value and notify about property change */
		priv->rowSpacing=inSpacing;
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardDynamicGridLayoutProperties[PROP_ROW_SPACING]);

		/* Notify for upcoming layout changes */
		xfdashboard_layout_manager_layout_changed(XFDASHBOARD_LAYOUT_MANAGER(self));
	}
}

/**
 * xfdashboard_dynamic_grid_layout_get_column_spacing:
 * @self: A #XfdashboardDynamicGridLayout
 *
 * Determines the space between the columns layouted by @self.
 *
 * Returns: The space between columns
 */
gint xfdashboard_dynamic_grid_layout_get_column_spacing(XfdashboardDynamicGridLayout *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_DYNAMIC_GRID_LAYOUT(self), 0);

	return(self->priv->columnSpacing);
}

/**
 * xfdashboard_dynamic_grid_layout_set_column_spacing:
 * @self: A #XfdashboardDynamicGridLayout
 * @inSpacing: The spacing to apply between columns
 *
 * Sets how much spacing as provided at @inSpacing to put between the columns by
 * layout manager at @self.
 */
void xfdashboard_dynamic_grid_layout_set_column_spacing(XfdashboardDynamicGridLayout *self, gint inSpacing)
{
	XfdashboardDynamicGridLayoutPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_DYNAMIC_GRID_LAYOUT(self));
	g_return_if_fail(inSpacing>=0);

	priv=self->priv;

	/* Set new value if changed */
	if(priv->columnSpacing!=inSpacing)
	{
		/* Set new value and notify about property change */
		priv->columnSpacing=inSpacing;
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardDynamicGridLayoutProperties[PROP_COLUMN_SPACING]);

		/* Notify for upcoming layout changes */
		xfdashboard_layout_manager_layout_changed(XFDASHBOARD_LAYOUT_MANAGER(self));
	}
}
