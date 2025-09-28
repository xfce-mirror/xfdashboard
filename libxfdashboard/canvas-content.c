/*
 * canvas-content: A content to perform custom drawing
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
 * SECTION:canvas-content
 * @short_description: A content to perform custom drawing
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardCanvasContent is a #XfdashboardContent to delegate painting
 * solid or gradient colors over the entire area convered by the widget this
 * content is attached to. Optionally the corners can be drawn rounded.
 *
 * This color content will be mostly used as background color of widgets.
 *
 * The color of this content is a #XfdashboardGradientColor and can be set with
 * xfdashboard_canvas_content_set_color(). For rounded corners the corners, which
 * should be drawn rounded, must be set with xfdashboard_canvas_content_set_corners()
 * and also the radius for these corners must be set with
 * xfdashboard_canvas_content_set_corners_radius().
 *
 * To get the current settings of this content use the
 * xfdashboard_canvas_content_get_*() function family.
 *
 * Multiple widgets can use the same #XfdashboardCanvasContent instance,
 * in order to share resources.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/canvas-content.h>

#include <cairo/cairo-gobject.h>

#include <libxfdashboard/marshal.h>
#include <libxfdashboard/debug.h>


/* Define this class in GObject system */
static void _xfdashboard_canvas_content_content_iface_init(XfdashboardContentInterface *iface);

struct _XfdashboardCanvasContentPrivate
{
	/* Properties related */
	gint				width;
	gint				height;
};

G_DEFINE_TYPE_WITH_CODE(XfdashboardCanvasContent,
						xfdashboard_canvas_content,
						G_TYPE_OBJECT,
						G_ADD_PRIVATE(XfdashboardCanvasContent)
						G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_CONTENT, _xfdashboard_canvas_content_content_iface_init))

/* Properties */
enum
{
	PROP_0,

	PROP_WIDTH,
	PROP_HEIGHT,

	PROP_LAST
};

static GParamSpec* XfdashboardCanvasContentProperties[PROP_LAST]={ 0, };

/* Signals */
enum
{
	SIGNAL_DRAW,

	SIGNAL_LAST
};

static guint XfdashboardCanvasContentSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Signal marshaller for "draw" signal to save and restore cairo context before
 * and after each signals handler is called.
 */
static void _xfdashboard_canvas_content_draw_marshaller(GClosure *inClosure,
														GValue *ioReturnValue,
														guint inNumberParams,
														const GValue *inParams,
														gpointer inInvocationHint,
														gpointer inMarshalData)
{
	cairo_t		*cairoContext;

	g_return_if_fail(inClosure);
	g_return_if_fail(G_IS_VALUE(ioReturnValue));
	g_return_if_fail(inNumberParams==4);
	g_return_if_fail(inParams);

	/* Get cairo context from first parameter */
	cairoContext=g_value_get_boxed(&inParams[1]);

	/* Save cairo context */
	cairo_save(cairoContext);

	/* Call the real signal marshaller */
	_xfdashboard_marshal_BOOLEAN__BOXED_INT_INT(inClosure,
												ioReturnValue,
												inNumberParams,
												inParams,
												inInvocationHint,
												inMarshalData);

	/* Restore cairo context */
	cairo_restore(cairoContext);
}

/* Set width of canvas */
static void _xfdashboard_canvas_content_set_width(XfdashboardCanvasContent *self, gint inWidth)
{
	XfdashboardCanvasContentPrivate			*priv;

	g_return_if_fail(XFDASHBOARD_IS_CANVAS_CONTENT(self));
	g_return_if_fail(inWidth>=-1);

	priv=self->priv;

	/* Set value if changed */
	if(priv->width!=inWidth)
	{
		/* Set new value */
		priv->width=inWidth;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardCanvasContentProperties[PROP_WIDTH]);
	}
}

/* Set height of canvas */
static void _xfdashboard_canvas_content_set_height(XfdashboardCanvasContent *self, gint inHeight)
{
	XfdashboardCanvasContentPrivate			*priv;

	g_return_if_fail(XFDASHBOARD_IS_CANVAS_CONTENT(self));
	g_return_if_fail(inHeight>=-1);

	priv=self->priv;

	/* Set value if changed */
	if(priv->height!=inHeight)
	{
		/* Set new value */
		priv->height=inHeight;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardCanvasContentProperties[PROP_HEIGHT]);
	}
}


/* IMPLEMENTATION: XfdashboardContent */

/* Get preferred size of content */
static gboolean _xfdashboard_canvas_content_content_iface_get_preferred_size(XfdashboardContent *inContent,
																				GtkWidget *inWidget,
																				gint *outWidth,
																				gint *outHeight)
{
	XfdashboardCanvasContent				*self;
	XfdashboardCanvasContentPrivate			*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_CONTENT(inContent), FALSE);
	g_return_val_if_fail(!inWidget || GTK_IS_WIDGET(inWidget), FALSE);

	self=XFDASHBOARD_CANVAS_CONTENT(inContent);
	priv=self->priv;

	/* If canvas content has no size, return FALSE */
	if(priv->width<0 ||
		priv->height<0)
	{
		return(FALSE);
	}

	/* Set sizes and return TRUE */
	if(outWidth) *outWidth=priv->width;
	if(outHeight) *outHeight=priv->height;

	return(TRUE);
}

/* Draw content */
static void _xfdashboard_canvas_content_content_iface_draw(XfdashboardContent *inContent,
															GtkWidget *inWidget,
															gint inWidth,
															gint inHeight,
															GtkSnapshot *inSnapshot)
{
	XfdashboardCanvasContent				*self;
	XfdashboardCanvasContentPrivate			*priv;
	cairo_t									*cairoContext;
	gboolean								result;
	graphene_rect_t							clip;
	gboolean								hasClip;

	g_return_if_fail(XFDASHBOARD_IS_CANVAS_CONTENT(inContent));
	g_return_if_fail(GTK_IS_WIDGET(inWidget));
	g_return_if_fail(inWidth>0);
	g_return_if_fail(inHeight>0);
	g_return_if_fail(GTK_IS_SNAPSHOT(inSnapshot));

	self=XFDASHBOARD_CANVAS_CONTENT(inContent);
	priv=self->priv;
	hasClip=FALSE;

	/* Do not draw content if width or height of content was not set */
	if(priv->width<=0 || priv->height<=0) return;

	/* If content does not fit into provided size, then clip content */
	if(priv->width>inWidth || priv->height>inHeight)
	{
		graphene_rect_init(&clip, 0, 0, inWidth, inHeight);
		gtk_snapshot_push_clip(inSnapshot, &clip);
		hasClip=TRUE;
	}

	/* Get cairo context of draw into */
	cairoContext=gtk_snapshot_append_cairo(inSnapshot,
											&GRAPHENE_RECT_INIT(0, 0, priv->width, priv->height));

	/* Emit signal to let signal handlers draw into cairo context */
	g_signal_emit(self, XfdashboardCanvasContentSignals[SIGNAL_DRAW], 0, cairoContext, priv->width, priv->height, &result);

	/* Release allocated resources */
	cairo_destroy(cairoContext);

	/* If we set a clip, restore snapshot */
	if(hasClip) gtk_snapshot_pop(inSnapshot);
}

/* Interface initialization
 * Set up default functions
 */
static void _xfdashboard_canvas_content_content_iface_init(XfdashboardContentInterface *iface)
{
	iface->get_preferred_size=_xfdashboard_canvas_content_content_iface_get_preferred_size;
	iface->draw=_xfdashboard_canvas_content_content_iface_draw;
}


/* IMPLEMENTATION: GObject */

/* Set properties */
static void _xfdashboard_canvas_content_set_property(GObject *inObject,
														guint inPropID,
														const GValue *inValue,
														GParamSpec *inSpec)
{
	XfdashboardCanvasContent			*self=XFDASHBOARD_CANVAS_CONTENT(inObject);

	switch(inPropID)
	{
		case PROP_WIDTH:
			_xfdashboard_canvas_content_set_width(self, g_value_get_int(inValue));
			break;

		case PROP_HEIGHT:
			_xfdashboard_canvas_content_set_height(self, g_value_get_int(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_canvas_content_get_property(GObject *inObject,
														guint inPropID,
														GValue *outValue,
														GParamSpec *inSpec)
{
	XfdashboardCanvasContent			*self=XFDASHBOARD_CANVAS_CONTENT(inObject);
	XfdashboardCanvasContentPrivate		*priv=self->priv;

	switch(inPropID)
	{
		case PROP_WIDTH:
			g_value_set_int(outValue, priv->width);
			break;

		case PROP_HEIGHT:
			g_value_set_int(outValue, priv->height);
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
void xfdashboard_canvas_content_class_init(XfdashboardCanvasContentClass *klass)
{
	GObjectClass					*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	gobjectClass->set_property=_xfdashboard_canvas_content_set_property;
	gobjectClass->get_property=_xfdashboard_canvas_content_get_property;

	/* Define properties */
	/**
	 * XfdashboardCanvasContent:width:
	 *
	 * The width of the canvas.
	 */
	XfdashboardCanvasContentProperties[PROP_WIDTH]=
		g_param_spec_int("width",
							"Width",
							"The width of the canvas",
							-1, G_MAXINT,
							-1,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardCanvasContent:width:
	 *
	 * The height of the canvas.
	 */
	XfdashboardCanvasContentProperties[PROP_HEIGHT]=
		g_param_spec_int("height",
							"Height",
							"The height of the canvas",
							-1, G_MAXINT,
							-1,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardCanvasContentProperties);

	/* Define signals */
	/**
	 * XfdashboardCanvasContent::draw:
	 * @self: The #XfdashboardCanvasContent emitting this signal
	 * @inCairoContext: The Cairo context used to draw
	 * @inWidth: The width of canvas content in pixels
	 * @inHeight: The height of canvas content in pixels
	 *
	 * The #XfdashboardCanvasContent::draw signal is emitted each time the
	 * canvas is invalidated.
	 *
	 * It is safe to connect multiple handlers to this signal as each handler
	 * invocation will be automatically protected by cairo_save() and
	 * cairo_restore() pairs.
	 *
	 * Return value: %TRUE if the signal emission should stop, and
	 *   %FALSE otherwise
	 */
	XfdashboardCanvasContentSignals[SIGNAL_DRAW]=
		g_signal_new("draw",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardCanvasContentClass, draw),
						g_signal_accumulator_true_handled,
						NULL,
						_xfdashboard_canvas_content_draw_marshaller,
						G_TYPE_BOOLEAN,
						3,
						CAIRO_GOBJECT_TYPE_CONTEXT,
						G_TYPE_INT,
						G_TYPE_INT);
}

/* Object initialization
 * Create private structure and set up default values
 */
void xfdashboard_canvas_content_init(XfdashboardCanvasContent *self)
{
	XfdashboardCanvasContentPrivate		*priv;

	priv=self->priv=xfdashboard_canvas_content_get_instance_private(self);

	/* Set default values */
	priv->width=-1;
	priv->height=-1;
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_canvas_content_new:
 *
 * Creates a new #XfdashboardContent to display a solid color or a gradient,
 * optionally with rounded corners.
 *
 * Returns: (transfer full): A newly created #XfdashboardContent
 */
XfdashboardContent* xfdashboard_canvas_content_new(void)
{
	XfdashboardContent		*content;

	/* Create color content */
	content=XFDASHBOARD_CONTENT(g_object_new(XFDASHBOARD_TYPE_CANVAS_CONTENT,
												NULL));

	return(content);
}


/**
 * xfdashboard_canvas_content_set_size:
 * @self: A #ClutterCanvas
 * @inWidth: The width of the canvas in pixels
 * @inHeight: The height of the canvas in pixels
 *
 * Sets the size of the canvas content at @self to width at @inWidth and height
 * at @inHeigt and invalidates the content.
 *
 * This function will cause the canvas content at @self to be invalidated only
 * if the size of the canvas surface has changed.
 *
 * If you want to invalidate the contents of the @canvas when setting
 * the size, you can use the return value of the function to conditionally
 * call clutter_content_invalidate():
 *
 * |[
 *   if(!xfdashboard_canvas_content_set_size(canvas, width, height))
 *     xfdashboard_content_invalidate(XFDASHBOARD_CONTENT(self));
 * ]|
 *
 * Return value: %TRUE if the size change caused a content invalidation of
 *   canvas content at @self, otherwise %FALSE
 */
gboolean xfdashboard_canvas_content_set_size(XfdashboardCanvasContent *self,
												gint inWidth,
												gint inHeight)
{
	XfdashboardCanvasContentPrivate		*priv;
	gboolean							changed;

	g_return_val_if_fail(XFDASHBOARD_IS_CANVAS_CONTENT(self), FALSE);
	g_return_val_if_fail(inWidth>=-1 && inHeight>=-1, FALSE);

	priv=self->priv;
	changed=FALSE;

	/* The 'property-changed' notification will be freezed and thawed (fired
	 * at once) after all properties of this instance are set as image info
	 * may also be changed.
	 */
	g_object_freeze_notify(G_OBJECT(self));

	/* Set values if changed */
	if(priv->width!=inWidth)
	{
		/* Set new value */
		priv->width=inWidth;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardCanvasContentProperties[PROP_WIDTH]);

		/* Set flag that size has changed */
		changed=TRUE;
	}

	if(priv->height!=inHeight)
	{
		/* Set new value */
		priv->height=inHeight;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardCanvasContentProperties[PROP_HEIGHT]);

		/* Set flag that size has changed */
		changed=TRUE;
	}

	/* If size has changed, invalidate content */
	if(changed) xfdashboard_content_invalidate(XFDASHBOARD_CONTENT(self));

	/* All properties are set now. So thaw 'property-changed' notification
	 * now to fire all notifications at once.
	 */
	g_object_thaw_notify(G_OBJECT(self));

	/* Return flag if size has changed as result */
	return(changed);
}
