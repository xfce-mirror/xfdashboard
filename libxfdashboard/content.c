/*
 * content: Delegates painting the content of a widget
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
 * SECTION:content
 * @short_description: A draw delegation interface
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardContent is an interface to delegate painting the content of a
 * widget. To use this interface this widget must explicitly call the drawing
 * function, e.g. xfdashboard_content_draw(), of the #XfdashboardContent.
 *
 * Multiple widgets can use the same #XfdashboardContent instance, in order
 * to share resources.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/content.h>


/* Define this class in GObject system */
G_DEFINE_INTERFACE(XfdashboardContent,
					xfdashboard_content,
					G_TYPE_OBJECT)

/* Signals */
enum
{
	SIGNAL_ATTACHED,
	SIGNAL_DETACHED,
	SIGNAL_INVALIDATE,

	SIGNAL_LAST
};

static guint XfdashboardContentSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */
#define XFDASHBOARD_CONTENT_WARN_NOT_IMPLEMENTED(self, vfunc)\
	g_warning("Object of type %s does not implement required virtual function XfdashboardContent::%s",\
				G_OBJECT_TYPE_NAME(self), \
				vfunc);

/* Default implementation of virtual function "get_preferred_size" */
static gboolean _xfdashboard_content_real_get_preferred_size(XfdashboardContent *self,
																gint inWidth,
																gint inHeight,
																gint *outPreferredWidth,
																gint *outPreferredHeight)
{
	g_return_val_if_fail(XFDASHBOARD_IS_CONTENT(self), FALSE);
	g_return_val_if_fail((inWidth==-1 && inHeight==-1) || (inWidth>0 && inHeight>0), FALSE);

	XFDASHBOARD_CONTENT_WARN_NOT_IMPLEMENTED(self, "get_preferred_size");

	/* Set up default preferred size */
	if(outPreferredWidth!=NULL) *outPreferredWidth=0;
	if(outPreferredHeight!=NULL) *outPreferredHeight=0;

	/* The default implementation does not have a preferred size, so return
	 * FALSE here.
	 */
	return(FALSE);
}

/* Default implementation of virtual function "draw" */
static void _xfdashboard_content_real_draw(XfdashboardContent *self,
											gint inWidth,
											gint inHeight,
											GtkSnapshot *inSnapshot)
{
	g_return_if_fail(XFDASHBOARD_IS_CONTENT(self));
	g_return_if_fail(inWidth>0);
	g_return_if_fail(inHeight>0);
	g_return_if_fail(GTK_IS_SNAPSHOT(inSnapshot));

	XFDASHBOARD_CONTENT_WARN_NOT_IMPLEMENTED(self, "draw");
}

/* Default implementation of virtual function "attached" */
static void _xfdashboard_content_real_attached(XfdashboardContent *self, GtkWidget *inWidget)
{
}

/* Default implementation of virtual function "detached" */
static void _xfdashboard_content_real_detached(XfdashboardContent *self, GtkWidget *inWidget)
{
}

/* Default implementation of virtual function "invalidate" */
static void _xfdashboard_content_real_invalidate(XfdashboardContent *self)
{
}


/* IMPLEMENTATION: GObject */

/* Interface initialization
 * Set up default functions
 */
static void xfdashboard_content_default_init(XfdashboardContentInterface *iface)
{
	static gboolean			initialized=FALSE;

	/* The following virtual functions should be overriden if default
	 * implementation does not fit.
	 */
	iface->get_preferred_size=_xfdashboard_content_real_get_preferred_size;
	iface->draw=_xfdashboard_content_real_draw;
	iface->attached=_xfdashboard_content_real_attached;
	iface->detached=_xfdashboard_content_real_detached;
	iface->invalidate=_xfdashboard_content_real_invalidate;

	/* Define properties, signals and actions */
	if(!initialized)
	{
		/* Define signals */
		/**
		 * XfdashboardContent::attached:
		 * @self: The #XfdashboardContent sending this signal
		 * @inWidget: A #GtkWidget
		 *
		 * This signal is emitted when the #XfdashboardContent implementation
		 * at @self was assigned to a #GtkWidget. The widget is provided at
		 * @inWidget.
		 */
		XfdashboardContentSignals[SIGNAL_ATTACHED] =
			g_signal_new("attached",
							G_TYPE_FROM_INTERFACE(iface),
							G_SIGNAL_RUN_FIRST,
							G_STRUCT_OFFSET(XfdashboardContentInterface, attached),
							NULL, NULL,
							g_cclosure_marshal_VOID__OBJECT,
							G_TYPE_NONE,
							1,
							GTK_TYPE_WIDGET);

		/**
		 * XfdashboardContent::detached:
		 * @self: The #XfdashboardContent sending this signal
		 * @inWidget: A #GtkWidget
		 *
		 * This signal is emitted when the #XfdashboardContent implementation
		 * at @self was removed from a #GtkWidget. The widget is provided at
		 * @inWidget.
		 */
		XfdashboardContentSignals[SIGNAL_DETACHED] =
			g_signal_new("detached",
							G_TYPE_FROM_INTERFACE(iface),
							G_SIGNAL_RUN_FIRST,
							G_STRUCT_OFFSET(XfdashboardContentInterface, detached),
							NULL, NULL,
							g_cclosure_marshal_VOID__OBJECT,
							G_TYPE_NONE,
							1,
							GTK_TYPE_WIDGET);

		/**
		 * XfdashboardContent::invalidate:
		 * @self: The #XfdashboardContent sending this signal
		 *
		 * Emitting this signal causes #XfdashboardContent implementations to
		 * invalidate because they changed the way their content should be
		 * painted. See xfdashboard_content_invalidate() for details.
		 */
		XfdashboardContentSignals[SIGNAL_INVALIDATE]=
			g_signal_new("invalidate",
							G_TYPE_FROM_INTERFACE(iface),
							G_SIGNAL_RUN_LAST,
							G_STRUCT_OFFSET(XfdashboardContentInterface, invalidate),
							NULL,
							NULL,
							g_cclosure_marshal_VOID__VOID,
							G_TYPE_NONE,
							0);

		/* Set flag that base initialization was done for this interface */
		initialized=TRUE;
	}
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_content_get_preferred_size:
 * @self: A #XfdashboardContent
 * @outWidth: (out) (nullable): Return location for the natural width of the
 *   content or %NULL
 * @outHeight: (out) (nullable): Return location for the natural height of the
 *   content or %NULL
 *
 * Retrieves the natural size of the @content, if any.
 *
 * The natural size of the #XfdashboardContent at @self is defined as the size
 * the content would have regardless of the allocation of the widget that is
 * painting it, for instance the size of an image data. The size will be
 * stored at the pointers provived at @outWidth and @outHeight or omitted
 * if %NULL is provided.
 *
 * Returns: %TRUE if the content has a preferred size and %FALSE otherwise
 */
gboolean xfdashboard_content_get_preferred_size(XfdashboardContent *self,
												gint inWidth,
												gint inHeight,
												gint *outPreferredWidth,
												gint *outPreferredHeight)
{
	XfdashboardContentInterface		*iface;

	g_return_val_if_fail(XFDASHBOARD_IS_CONTENT(self), FALSE);
	g_return_val_if_fail((inWidth==-1 && inHeight==-1) || (inWidth>0 && inHeight>0), FALSE);

	iface=XFDASHBOARD_CONTENT_GET_IFACE(self);

	/* Call virtual function */
	if(iface->get_preferred_size)
	{
		return(iface->get_preferred_size(self,
											inWidth,
											inHeight,
											outPreferredWidth,
											outPreferredHeight));
	}

	/* If we get here the virtual function was not overridden, so we call
	 * the default one.
	 */
	return(_xfdashboard_content_real_get_preferred_size(self,
															inWidth,
															inHeight,
															outPreferredWidth,
															outPreferredHeight));
}

/**
 * xfdashboard_content_draw:
 * @self: A #ClutterContent
 * @inWidth: The width of area this content can draw into
 * @inHeight: The height of area this content can draw into
 * @inSnapshot: The #GtkSnapshot as passed to widget
 *
 * Draws the content of @self into the provided snapshot context at @inSnapshot.
 * The width and height of the area the content at @self can draw into has to be
 * provided at @inWidth and @inHeight, in pixels, whereby both sizes must be
 * greater than zero. @inWidget must be set to the widget requesting the draw of
 * this content.
 */
void xfdashboard_content_draw(XfdashboardContent *self,
								gint inWidth,
								gint inHeight,
								GtkSnapshot *inSnapshot)
{
	XfdashboardContentInterface		*iface;

	g_return_if_fail(XFDASHBOARD_IS_CONTENT(self));
	g_return_if_fail(inWidth>0);
	g_return_if_fail(inHeight>0);
	g_return_if_fail(GTK_IS_SNAPSHOT(inSnapshot));

	iface=XFDASHBOARD_CONTENT_GET_IFACE(self);

	/* Call virtual function */
	if(iface->draw)
	{
		iface->draw(self, inWidth, inHeight, inSnapshot);
		return;
	}

	/* If we get here the virtual function was not overridden, so we call
	 * the default one.
	 */
	_xfdashboard_content_real_draw(self, inWidth, inHeight, inSnapshot);
}

/**
 * xfdashboard_content_invalidate:
 * @self: A #XfdashboardContent
 *
 * Invalidates the #XfdashboardContent at @self.
 *
 * This function should be called by #XfdashboardContent implementations when
 * they change the way a the content should be painted. Each widget using
 * #XfdashboardContent object should connect to the object's signal
 * XfdashboardContent::invalidate to handle the changed state of the content,
 * e.g. redrawing itself.
 */
void xfdashboard_content_invalidate(XfdashboardContent *self)
{
	g_return_if_fail(XFDASHBOARD_IS_CONTENT(self));

	/* Emit 'invalidate' signal on content object */
	g_signal_emit(self, XfdashboardContentSignals[SIGNAL_INVALIDATE], 0);
}
