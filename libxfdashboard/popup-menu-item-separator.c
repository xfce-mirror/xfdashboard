/*
 * popup-menu-item-separator: A separator pop-up menu item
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
 * SECTION:popup-menu-item-separator
 * @short_description: A pop-up menu item separating menu items to group them
 *   visually by seperation
 * @include: libxfdashboard/libxfdashboard.h
 *
 * The #XfdashboardPopupMenuItemSeparator is a pop-up menu item to be used in a
 * #XfdashboardPopupMenu to group pop-up menu items within a menu. It displays a
 * horizontal line to separate the groups of pop-up menu items.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/popup-menu-item-separator.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/popup-menu-item.h>
#include <libxfdashboard/stylable.h>


/* Define this class in GObject system */
static void _xfdashboard_popup_menu_item_separator_popup_menu_item_iface_init(XfdashboardPopupMenuItemInterface *iface);

struct _XfdashboardPopupMenuItemSeparatorPrivate
{
	/* Properties related */
	gint						minHeight;

	gfloat						lineHorizontalAlign;
	gfloat						lineVerticalAlign;
	gfloat						lineLength;
	gfloat						lineWidth;
	XfdashboardGradientColor	*lineColor;

	/* Instance related */
	// TODO: XfdashboardContent			*lineCanvas;
};

G_DEFINE_TYPE_WITH_CODE(XfdashboardPopupMenuItemSeparator,
						xfdashboard_popup_menu_item_separator,
						XFDASHBOARD_TYPE_ACTOR,
						G_ADD_PRIVATE(XfdashboardPopupMenuItemSeparator)
						G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_POPUP_MENU_ITEM, _xfdashboard_popup_menu_item_separator_popup_menu_item_iface_init))

/* Properties */
enum
{
	PROP_0,

	PROP_MINIMUM_HEIGHT,

	PROP_LINE_HORIZONTAL_ALIGNMENT,
	PROP_LINE_VERTICAL_ALIGNMENT,
	PROP_LINE_LENGTH,
	PROP_LINE_WIDTH,
	PROP_LINE_COLOR,

	/* Overriden properties of interface: XfdashboardPopupMenuItem */
	PROP_ENABLED,

	PROP_LAST
};

static GParamSpec* XfdashboardPopupMenuItemSeparatorProperties[PROP_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

static XfdashboardGradientColor *_xfdashboard_popup_menu_item_separator_default_color=NULL;

/* Rectangle canvas should be redrawn */
// TODO: static gboolean _xfdashboard_popup_menu_item_separator_on_draw_line_canvas(XfdashboardPopupMenuItemSeparator *self,
																			// TODO: cairo_t *inContext,
																			// TODO: int inWidth,
																			// TODO: int inHeight,
																			// TODO: gpointer inUserData)
// TODO: {
	// TODO: XfdashboardPopupMenuItemSeparatorPrivate	*priv;
	// TODO: ClutterPoint								beginPosition, endPosition;
	// TODO: gfloat										lineLength;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM_SEPARATOR(self), CLUTTER_EVENT_PROPAGATE);
	// TODO: g_return_val_if_fail(CLUTTER_IS_CANVAS(inUserData), CLUTTER_EVENT_PROPAGATE);

	// TODO: priv=self->priv;

	// TODO: /* Clear current contents of the canvas */
	// TODO: cairo_save(inContext);
	// TODO: cairo_set_operator(inContext, CAIRO_OPERATOR_CLEAR);
	// TODO: cairo_paint(inContext);
	// TODO: cairo_restore(inContext);

	// TODO: cairo_set_operator(inContext, CAIRO_OPERATOR_SOURCE);

	// TODO: /* Do nothing if line width or line length is zero */
	// TODO: if(priv->lineLength<=0.0f || priv->lineWidth<=0.0f) return(CLUTTER_EVENT_PROPAGATE);

	// TODO: /* Determine line length for canvas size */
	// TODO: lineLength=priv->lineLength*inWidth;

	// TODO: /* Determine start and end position of line depending on alignment, line's length
	 // TODO: * and width etc.
	 // TODO: */
	// TODO: beginPosition.x=MAX(0, (inWidth*priv->lineHorizontalAlign)-(lineLength/2.0f));
	// TODO: beginPosition.y=MIN(inHeight, (inHeight*priv->lineVerticalAlign)+(priv->lineWidth/2.0f));

	// TODO: endPosition.x=MIN(inWidth, inWidth*priv->lineHorizontalAlign)+(lineLength/2.0f);
	// TODO: endPosition.y=beginPosition.y;

	// TODO: /* Draw line */
	// TODO: cairo_move_to(inContext, beginPosition.x, beginPosition.y);
	// TODO: cairo_line_to(inContext, endPosition.x, endPosition.y);


	// TODO: if(priv->lineColor) clutter_cairo_set_source_color(inContext, priv->lineColor);
	// TODO: cairo_set_line_width(inContext, priv->lineWidth);

	// TODO: cairo_stroke(inContext);

	// TODO: /* Done drawing */
	// TODO: cairo_close_path(inContext);

	// TODO: return(CLUTTER_EVENT_PROPAGATE);
// TODO: }


/* IMPLEMENTATION: Interface XfdashboardPopupMenuItem */

/* Get enable state of this pop-up menu item */
static gboolean _xfdashboard_popup_menu_item_separator_popup_menu_item_get_enabled(XfdashboardPopupMenuItem *inMenuItem)
{
	g_return_val_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM_SEPARATOR(inMenuItem), FALSE);

	/* Pop-up menu item separators are always disabled, so return FALSE */
	return(FALSE);
}

/* Set enable state of this pop-up menu item */
static void _xfdashboard_popup_menu_item_separator_popup_menu_item_set_enabled(XfdashboardPopupMenuItem *inMenuItem, gboolean inEnabled)
{
	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM_SEPARATOR(inMenuItem));

	/* Pop-up menu item separators are always disabled, so warn if someone tries
	 * to enabled it, otherwise ignore silently and do nothing.
	 */
	if(inEnabled)
	{
		g_warning("Object of type %s is always disabled and cannot be enabled.",
					G_OBJECT_TYPE_NAME(inMenuItem));
	}
}

/* Interface initialization
 * Set up default functions
 */
void _xfdashboard_popup_menu_item_separator_popup_menu_item_iface_init(XfdashboardPopupMenuItemInterface *iface)
{
	iface->get_enabled=_xfdashboard_popup_menu_item_separator_popup_menu_item_get_enabled;
	iface->set_enabled=_xfdashboard_popup_menu_item_separator_popup_menu_item_set_enabled;
}


/* IMPLEMENTATION: XfdashboardActor */

/* Get preferred width */
static void _xfdashboard_popup_menu_item_separator_get_preferred_width(XfdashboardActor *inActor,
																		gint inForHeight,
																		gint *outMinWidth,
																		gint *outNaturalWidth)
{
	gint										minWidth, naturalWidth;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM_SEPARATOR(inActor));

	/* The minimum and natural width is always at least one pixel. The widget
	 * should be expanded in horizontal orientation.
	 */
	minWidth=naturalWidth=1;

	/* Store sizes computed */
	if(outMinWidth) *outMinWidth=minWidth;
	if(outNaturalWidth) *outNaturalWidth=minWidth;
}

/* Get preferred height */
static void _xfdashboard_popup_menu_item_separator_get_preferred_height(XfdashboardActor *inActor,
																		gint inForWidth,
																		gint *outMinHeight,
																		gint *outNaturalHeight)
{
	XfdashboardPopupMenuItemSeparator			*self;
	XfdashboardPopupMenuItemSeparatorPrivate	*priv;
	gint										minHeight, naturalHeight;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM_SEPARATOR(inActor));

	self=XFDASHBOARD_POPUP_MENU_ITEM_SEPARATOR(inActor);
	priv=self->priv;

	/* The minimum and natural height is determined by the width of line but at
	 * least the configured minimum height from the properties of this
	 * instance.
	 */
	minHeight=naturalHeight=MAX(priv->lineWidth, priv->minHeight);

	/* Store sizes computed */
	if(outMinHeight) *outMinHeight=minHeight;
	if(outNaturalHeight) *outNaturalHeight=naturalHeight;
}

/* Allocate position and size of widget and its children */
static void _xfdashboard_popup_menu_item_separator_allocate(XfdashboardActor *inActor,
															const GtkAllocation *inAllocation,
															gint inBaseline)
{
	XfdashboardPopupMenuItemSeparator			*self;
	XfdashboardPopupMenuItemSeparatorPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM_SEPARATOR(inActor));
	g_return_if_fail(inAllocation);

	self=XFDASHBOARD_POPUP_MENU_ITEM_SEPARATOR(inActor);
	priv=self->priv;

	// TODO: /* Set size of canvas */
	// TODO: if(priv->lineCanvas)
	// TODO: {
		// TODO: clutter_canvas_set_size(CLUTTER_CANVAS(priv->lineCanvas),
									// TODO: clutter_actor_box_get_width(inBox),
									// TODO: clutter_actor_box_get_height(inBox));
	// TODO: }
}

// TODO: /* Paint actor */
// TODO: static void _xfdashboard_popup_menu_item_separator_paint_node(ClutterActor *self,
																// TODO: ClutterPaintNode *inRootNode)
// TODO: {
	// TODO: XfdashboardPopupMenuItemSeparatorPrivate	*priv=XFDASHBOARD_POPUP_MENU_ITEM_SEPARATOR(self)->priv;
	// TODO: ClutterContentIface							*iface;

	// TODO: /* Chain up to draw the actor */
	// TODO: if(CLUTTER_ACTOR_CLASS(xfdashboard_popup_menu_item_separator_parent_class)->paint_node)
	// TODO: {
		// TODO: CLUTTER_ACTOR_CLASS(xfdashboard_popup_menu_item_separator_parent_class)->paint_node(self, inRootNode);
	// TODO: }

	// TODO: /* Now draw canvas for line */
	// TODO: if(priv->lineCanvas)
	// TODO: {
		// TODO: iface=CLUTTER_CONTENT_GET_IFACE(priv->lineCanvas);
		// TODO: if(iface->paint_content) iface->paint_content(priv->lineCanvas, self, inRootNode);
	// TODO: }
// TODO: }


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_popup_menu_item_separator_dispose(GObject *inObject)
{
	/* Release allocated variables */
	XfdashboardPopupMenuItemSeparatorPrivate	*priv=XFDASHBOARD_POPUP_MENU_ITEM_SEPARATOR(inObject)->priv;

	// TODO: if(priv->lineCanvas)
	// TODO: {
		// TODO: g_object_unref(priv->lineCanvas);
		// TODO: priv->lineCanvas=NULL;
	// TODO: }

	if(priv->lineColor)
	{
		xfdashboard_gradient_color_free(priv->lineColor);
		priv->lineColor=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_popup_menu_item_separator_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_popup_menu_item_separator_set_property(GObject *inObject,
																guint inPropID,
																const GValue *inValue,
																GParamSpec *inSpec)
{
	XfdashboardPopupMenuItemSeparator			*self=XFDASHBOARD_POPUP_MENU_ITEM_SEPARATOR(inObject);

	switch(inPropID)
	{
		case PROP_MINIMUM_HEIGHT:
			xfdashboard_popup_menu_item_separator_set_minimum_height(self, g_value_get_int(inValue));
			break;

		case PROP_LINE_HORIZONTAL_ALIGNMENT:
			xfdashboard_popup_menu_item_separator_set_line_horizontal_alignment(self, g_value_get_float(inValue));
			break;

		case PROP_LINE_VERTICAL_ALIGNMENT:
			xfdashboard_popup_menu_item_separator_set_line_vertical_alignment(self, g_value_get_float(inValue));
			break;

		case PROP_LINE_LENGTH:
			xfdashboard_popup_menu_item_separator_set_line_length(self, g_value_get_float(inValue));
			break;

		case PROP_LINE_WIDTH:
			xfdashboard_popup_menu_item_separator_set_line_width(self, g_value_get_float(inValue));
			break;

		case PROP_LINE_COLOR:
			xfdashboard_popup_menu_item_separator_set_line_color(self, xfdashboard_value_get_gradient_color(inValue));
			break;

		case PROP_ENABLED:
			xfdashboard_popup_menu_item_set_enabled(XFDASHBOARD_POPUP_MENU_ITEM(inObject), g_value_get_boolean(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_popup_menu_item_separator_get_property(GObject *inObject,
																guint inPropID,
																GValue *outValue,
																GParamSpec *inSpec)
{
	XfdashboardPopupMenuItemSeparator			*self=XFDASHBOARD_POPUP_MENU_ITEM_SEPARATOR(inObject);
	XfdashboardPopupMenuItemSeparatorPrivate	*priv=self->priv;

	switch(inPropID)
	{
		case PROP_MINIMUM_HEIGHT:
			g_value_set_int(outValue, priv->minHeight);
			break;

		case PROP_LINE_HORIZONTAL_ALIGNMENT:
			g_value_set_float(outValue, priv->lineHorizontalAlign);
			break;

		case PROP_LINE_VERTICAL_ALIGNMENT:
			g_value_set_float(outValue, priv->lineVerticalAlign);
			break;

		case PROP_LINE_LENGTH:
			g_value_set_float(outValue, priv->lineLength);
			break;

		case PROP_LINE_WIDTH:
			g_value_set_float(outValue, priv->lineWidth);
			break;

		case PROP_LINE_COLOR:
			xfdashboard_value_set_gradient_color(outValue, priv->lineColor);
			break;

		case PROP_ENABLED:
			g_value_set_boolean(outValue, xfdashboard_popup_menu_item_get_enabled(XFDASHBOARD_POPUP_MENU_ITEM(inObject)));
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
static void xfdashboard_popup_menu_item_separator_class_init(XfdashboardPopupMenuItemSeparatorClass *klass)
{
	XfdashboardActorClass				*actorClass=XFDASHBOARD_ACTOR_CLASS(klass);
	GObjectClass						*gobjectClass=G_OBJECT_CLASS(klass);
	XfdashboardPopupMenuItemInterface	*popupMenuItemIface;

	/* Set up default value for param spec */
	if(G_UNLIKELY(!_xfdashboard_popup_menu_item_separator_default_color))
	{
		_xfdashboard_popup_menu_item_separator_default_color=xfdashboard_gradient_color_from_string("solid white");
	}

	/* Get interface class of XfdashboardStylable */
	popupMenuItemIface=g_type_default_interface_ref(XFDASHBOARD_TYPE_POPUP_MENU_ITEM);

	/* Override functions */
	actorClass->get_preferred_width=_xfdashboard_popup_menu_item_separator_get_preferred_width;
	actorClass->get_preferred_height=_xfdashboard_popup_menu_item_separator_get_preferred_height;
	// TODO: actorClass->paint_node=_xfdashboard_popup_menu_item_separator_paint_node;
	actorClass->allocate=_xfdashboard_popup_menu_item_separator_allocate;

	gobjectClass->dispose=_xfdashboard_popup_menu_item_separator_dispose;
	gobjectClass->set_property=_xfdashboard_popup_menu_item_separator_set_property;
	gobjectClass->get_property=_xfdashboard_popup_menu_item_separator_get_property;

	/* Define properties */
	/**
	 * XfdashboardPopupMenuItemSeparator:minimum-height:
	 *
	 * A forced minimum height for the pop-up menu item separator, in pixels.
	 */
	XfdashboardPopupMenuItemSeparatorProperties[PROP_MINIMUM_HEIGHT]=
		g_param_spec_int("minimum-height",
							"Minimum height",
							"Forced minimum height request for the seperator menu item",
							0, G_MAXINT,
							4,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardPopupMenuItemSeparator:line-horizontal-alignment:
	 *
	 * The alignment of this pop-up menu item separator on the X axis given as
	 * fraction between 0.0 and 1.0
	 */
	XfdashboardPopupMenuItemSeparatorProperties[PROP_LINE_HORIZONTAL_ALIGNMENT]=
		g_param_spec_float("line-horizontal-alignment",
							"Line horizontal alignment",
							"The horizontal alignment of the seperator line within its allocation",
							0.0f, 1.0f,
							0.5f,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardPopupMenuItemSeparator:line-vertical-alignment:
	 *
	 * The alignment of this pop-up menu item separator on the Y axis given as
	 * fraction between 0.0 and 1.0
	 */
	XfdashboardPopupMenuItemSeparatorProperties[PROP_LINE_VERTICAL_ALIGNMENT]=
		g_param_spec_float("line-vertical-alignment",
							"Line vertical alignment",
							"The vertical alignment of the seperator line within its allocation",
							0.0f, 1.0f,
							0.5f,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardPopupMenuItemSeparator:line-length:
	 *
	 * The line's length at this pop-up menu item separator given as fraction
	 * between 0.0 and 1.0 of actor's allocation width.
	 */
	XfdashboardPopupMenuItemSeparatorProperties[PROP_LINE_LENGTH]=
		g_param_spec_float("line-length",
							"Line length",
							"Fraction of length of line",
							0.0f, 1.0f,
							1.0f,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardPopupMenuItemSeparator:line-width:
	 *
	 * The width of line at the pop-up menu item separator, in pixels.
	 */
	XfdashboardPopupMenuItemSeparatorProperties[PROP_LINE_WIDTH]=
		g_param_spec_float("line-width",
							"Line width",
							"Width of line",
							0.0f, G_MAXFLOAT,
							1.0f,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardPopupMenuItemSeparator:line-color:
	 *
	 * The color of line at the pop-up menu item separator
	 */
	XfdashboardPopupMenuItemSeparatorProperties[PROP_LINE_COLOR]=
		xfdashboard_param_spec_gradient_color("line-color",
												"Line color",
												"Color to draw line with",
												_xfdashboard_popup_menu_item_separator_default_color,
												G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardPopupMenuItemLabel:enabled:
	 *
	 * Whether this menu item is enabled (if %TRUE) or disabled (if %FALSE).
	 */
	XfdashboardPopupMenuItemSeparatorProperties[PROP_ENABLED]=
		g_param_spec_override("enabled",
								g_object_interface_find_property(popupMenuItemIface, "enabled"));

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardPopupMenuItemSeparatorProperties);

	/* Define stylable properties */
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardPopupMenuItemSeparatorProperties[PROP_MINIMUM_HEIGHT]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardPopupMenuItemSeparatorProperties[PROP_LINE_HORIZONTAL_ALIGNMENT]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardPopupMenuItemSeparatorProperties[PROP_LINE_VERTICAL_ALIGNMENT]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardPopupMenuItemSeparatorProperties[PROP_LINE_LENGTH]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardPopupMenuItemSeparatorProperties[PROP_LINE_WIDTH]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardPopupMenuItemSeparatorProperties[PROP_LINE_COLOR]);

	/* Release allocated resources */
	g_type_default_interface_unref(popupMenuItemIface);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_popup_menu_item_separator_init(XfdashboardPopupMenuItemSeparator *self)
{
	XfdashboardPopupMenuItemSeparatorPrivate	*priv;

	priv=self->priv=xfdashboard_popup_menu_item_separator_get_instance_private(self);

	/* Set up default values */
	priv->minHeight=4;

	// TODO: priv->lineCanvas=clutter_canvas_new();
	priv->lineVerticalAlign=0.5f;
	priv->lineHorizontalAlign=0.5f;
	priv->lineLength=1.0f;
	priv->lineWidth=1.0f;
	priv->lineColor=xfdashboard_gradient_color_copy(_xfdashboard_popup_menu_item_separator_default_color);

	/* Set up this widget */
	gtk_widget_set_sensitive(GTK_WIDGET(self), FALSE);
	xfdashboard_actor_set_request_mode(XFDASHBOARD_ACTOR(self), GTK_SIZE_REQUEST_WIDTH_FOR_HEIGHT);

	/* Connect signals */
	// TODO: g_signal_connect_swapped(priv->lineCanvas,
								// TODO: "draw",
								// TODO: G_CALLBACK(_xfdashboard_popup_menu_item_separator_on_draw_line_canvas),
								// TODO: self);
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_popup_menu_item_separator_new:
 *
 * Creates a new #XfdashboardPopupMenuItemSeparator pop-up menu item
 *
 * Return value: The newly created #XfdashboardPopupMenuItemSeparator
 */
GtkWidget* xfdashboard_popup_menu_item_separator_new(void)
{
	return(g_object_new(XFDASHBOARD_TYPE_POPUP_MENU_ITEM_SEPARATOR,
						NULL));
}

/**
 * xfdashboard_popup_menu_item_separator_get_minimum_height:
 * @self: A #XfdashboardPopupMenuItemSeparator
 *
 * Retrieves the minimum height in pixels forced at pop-up menu item separator
 * at @self.
 *
 * Return value: Returns forced minimum height in pixels.
 */
gint xfdashboard_popup_menu_item_separator_get_minimum_height(XfdashboardPopupMenuItemSeparator *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM_SEPARATOR(self), 0);

	return(self->priv->minHeight);
}

/**
 * xfdashboard_popup_menu_item_separator_set_minimum_height:
 * @self: A #XfdashboardPopupMenuItemSeparator
 * @inMinimumHeight: The forced minimum height to be set at this pop-up menu item separator
 *
 * Forces a minimum height of @inMinimumHeight to be set at the pop-up menu item
 * separator at @self. The height at @inMinimumHeight must be zero or higher.
 */
void xfdashboard_popup_menu_item_separator_set_minimum_height(XfdashboardPopupMenuItemSeparator *self, gint inMinimumHeight)
{
	XfdashboardPopupMenuItemSeparatorPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM_SEPARATOR(self));
	g_return_if_fail(inMinimumHeight>=0);

	priv=self->priv;

	/* Set value if changed */
	if(priv->minHeight!=inMinimumHeight)
	{
		/* Set value */
		priv->minHeight=inMinimumHeight;

		/* Relayout actor because its (minimum) size has changed */
		xfdashboard_actor_queue_resize(XFDASHBOARD_ACTOR(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardPopupMenuItemSeparatorProperties[PROP_MINIMUM_HEIGHT]);
	}
}

/**
 * xfdashboard_popup_menu_item_separator_get_line_horizontal_alignment:
 * @self: A #XfdashboardPopupMenuItemSeparator
 *
 * Retrieves the horizontal alignment of line of pop-up menu item separator at
 * @self as fraction between 0 and 1. A value of 0 means the line is aligned to
 * the left side of the actor's allocation and a value of 1 means it is aligned
 * to the right side.
 *
 * Return value: Returns the horizontal alignment as fraction.
 */
gfloat xfdashboard_popup_menu_item_separator_get_line_horizontal_alignment(XfdashboardPopupMenuItemSeparator *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM_SEPARATOR(self), 0.0f);

	return(self->priv->lineHorizontalAlign);
}

/**
 * xfdashboard_popup_menu_item_separator_set_line_horizontal_alignment:
 * @self: A #XfdashboardPopupMenuItemSeparator
 * @inAlignment: The horizontal alignment
 *
 * Sets the horizontal alignment of line of pop-up menu item separator at @self.
 * The alignment value at @inAlignment is a fraction between 0 and 1 whereby a
 * value of 0 means the line should be aligned to the left side of the actor's
 * allocation and a value of 1 aligns to the right side.
 */
void xfdashboard_popup_menu_item_separator_set_line_horizontal_alignment(XfdashboardPopupMenuItemSeparator *self, gfloat inAlignment)
{
	XfdashboardPopupMenuItemSeparatorPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM_SEPARATOR(self));
	g_return_if_fail(inAlignment>=0.0f && inAlignment<=1.0f);

	priv=self->priv;

	/* Set value if changed */
	if(priv->lineHorizontalAlign!=inAlignment)
	{
		/* Set value */
		priv->lineHorizontalAlign=inAlignment;

		/* Invalidate canvas to get it redrawn */
		// TODO: if(priv->lineCanvas) clutter_content_invalidate(priv->lineCanvas);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardPopupMenuItemSeparatorProperties[PROP_LINE_HORIZONTAL_ALIGNMENT]);
	}
}

/**
 * xfdashboard_popup_menu_item_separator_get_line_vertical_alignment:
 * @self: A #XfdashboardPopupMenuItemSeparator
 *
 * Retrieves the vertical alignment of line of pop-up menu item separator at
 * @self as fraction between 0 and 1. A value of 0 means the line is aligned to
 * the top side of the actor's allocation and a value of 1 means it is aligned
 * to the bottom side.
 *
 * Return value: Returns the vertical alignment as fraction.
 */
gfloat xfdashboard_popup_menu_item_separator_get_line_vertical_alignment(XfdashboardPopupMenuItemSeparator *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM_SEPARATOR(self), 0.0f);

	return(self->priv->lineVerticalAlign);
}

/**
 * xfdashboard_popup_menu_item_separator_set_line_vertical_alignment:
 * @self: A #XfdashboardPopupMenuItemSeparator
 * @inAlignment: The vertical alignment
 *
 * Sets the vertical alignment of line of pop-up menu item separator at @self.
 * The alignment value at @inAlignment is a fraction between 0 and 1 whereby a
 * value of 0 means the line should be aligned to the top side of the actor's
 * allocation box and a value of 1 aligns to the bottom side.
 */
void xfdashboard_popup_menu_item_separator_set_line_vertical_alignment(XfdashboardPopupMenuItemSeparator *self, gfloat inAlignment)
{
	XfdashboardPopupMenuItemSeparatorPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM_SEPARATOR(self));
	g_return_if_fail(inAlignment>=0.0f && inAlignment<=1.0f);

	priv=self->priv;

	/* Set value if changed */
	if(priv->lineVerticalAlign!=inAlignment)
	{
		/* Set value */
		priv->lineVerticalAlign=inAlignment;

		/* Invalidate canvas to get it redrawn */
		// TODO: if(priv->lineCanvas) clutter_content_invalidate(priv->lineCanvas);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardPopupMenuItemSeparatorProperties[PROP_LINE_VERTICAL_ALIGNMENT]);
	}
}

/**
 * xfdashboard_popup_menu_item_separator_get_line_length:
 * @self: A #XfdashboardPopupMenuItemSeparator
 *
 * Retrieves the length of line of pop-up menu item separator at @self as a
 * fraction between 0.0 and 1.0. This value can be interpreted as percentage of
 * available width the line should cover, e.g. a value of 1.0 (100%) means the
 * line should cover the available width fully.
 *
 * Return value: Returns the lenght of line.
 */
gfloat xfdashboard_popup_menu_item_separator_get_line_length(XfdashboardPopupMenuItemSeparator *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM_SEPARATOR(self), 0.0f);

	return(self->priv->lineLength);
}

/**
 * xfdashboard_popup_menu_item_separator_set_line_length:
 * @self: A #XfdashboardPopupMenuItemSeparator
 * @inLength: The length of line at pop-up menu item separator
 *
 * Sets the lenght of line to @inLength which must a fraction between 0.0 and
 * 1.0 and which is interpreted as a percentage value of the available width
 * the line should cover at the pop-up menu item separator at @self.
 */
void xfdashboard_popup_menu_item_separator_set_line_length(XfdashboardPopupMenuItemSeparator *self, gfloat inLength)
{
	XfdashboardPopupMenuItemSeparatorPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM_SEPARATOR(self));
	g_return_if_fail(inLength>=0.0f && inLength<=1.0f);

	priv=self->priv;

	/* Set value if changed */
	if(priv->lineLength!=inLength)
	{
		/* Set value */
		priv->lineLength=inLength;

		/* Invalidate canvas to get it redrawn */
		// TODO: if(priv->lineCanvas) clutter_content_invalidate(priv->lineCanvas);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardPopupMenuItemSeparatorProperties[PROP_LINE_LENGTH]);
	}
}

/**
 * xfdashboard_popup_menu_item_separator_get_line_width:
 * @self: A #XfdashboardPopupMenuItemSeparator
 *
 * Retrieves the line's width of pop-up menu item separator at @self.
 *
 * Return value: Returns the width of line in pixels.
 */
gfloat xfdashboard_popup_menu_item_separator_get_line_width(XfdashboardPopupMenuItemSeparator *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM_SEPARATOR(self), 0.0f);

	return(self->priv->lineWidth);
}

/**
 * xfdashboard_popup_menu_item_separator_set_minimum_height:
 * @self: A #XfdashboardPopupMenuItemSeparator
 * @inWidth: The width of line at pop-up menu item separator
 *
 * Set the width of line to @inWidth at the pop-up menu item separator at @self.
 */
void xfdashboard_popup_menu_item_separator_set_line_width(XfdashboardPopupMenuItemSeparator *self, gfloat inWidth)
{
	XfdashboardPopupMenuItemSeparatorPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM_SEPARATOR(self));
	g_return_if_fail(inWidth>=0.0f);

	priv=self->priv;

	/* Set value if changed */
	if(priv->lineWidth!=inWidth)
	{
		/* Set value */
		priv->lineWidth=inWidth;

		/* Invalidate canvas to get it redrawn */
		// TODO: if(priv->lineCanvas) clutter_content_invalidate(priv->lineCanvas);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardPopupMenuItemSeparatorProperties[PROP_LINE_WIDTH]);
	}
}

/**
 * xfdashboard_popup_menu_item_separator_get_line_color:
 * @self: A #XfdashboardPopupMenuItemSeparator
 *
 * Retrieves the color used when the line of pop-up menu item separator at @self
 * is drawn.
 *
 * Return value: (transfer none): Returns #XfdashboardGradientColor containing
 *   the color of line.
 */
const XfdashboardGradientColor* xfdashboard_popup_menu_item_separator_get_line_color(XfdashboardPopupMenuItemSeparator *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM_SEPARATOR(self), NULL);

	return(self->priv->lineColor);
}

/**
 * xfdashboard_popup_menu_item_separator_set_line_color:
 * @self: A #XfdashboardPopupMenuItemSeparator
 * @inColor: The #XfdashboardGradientColor for line of separator
 *
 * Sets the color to @inColor to be used when the pop-up menu item separator at
 * @self is drawn.
 */
void xfdashboard_popup_menu_item_separator_set_line_color(XfdashboardPopupMenuItemSeparator *self, const XfdashboardGradientColor *inColor)
{
	XfdashboardPopupMenuItemSeparatorPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM_SEPARATOR(self));
	g_return_if_fail(inColor);

	priv=self->priv;

	/* Set value if changed */
	if(priv->lineColor==NULL ||
		!xfdashboard_gradient_color_equal(inColor, priv->lineColor))
	{
		/* Set value */
		if(priv->lineColor) xfdashboard_gradient_color_free(priv->lineColor);
		priv->lineColor=xfdashboard_gradient_color_copy(inColor);

		/* Invalidate canvas to get it redrawn */
		// TODO: if(priv->lineCanvas) clutter_content_invalidate(priv->lineCanvas);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardPopupMenuItemSeparatorProperties[PROP_LINE_COLOR]);
	}
}
