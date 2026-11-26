/*
 * view-embeddable: A view embedding interface 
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
 * SECTION:view-embeddable
 * @short_description: A view embedding interface 
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardViewEmbeddable is an interface which all actors should implement
 * displaying and managing views of type #XfdashboardView like the provided
 * actor of type #XfdashboardViewpad.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/view-embeddable.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/marshal.h>
#include <libxfdashboard/debug.h>


/* Define this interface in GObject system */

G_DEFINE_INTERFACE(XfdashboardViewEmbeddable,
					xfdashboard_view_embeddable,
					G_TYPE_OBJECT)

/* Signals */
enum
{
	/* Signals */
	SIGNAL_VIEWS_CHANGED,
	SIGNAL_ACTIVE_VIEW_CHANGED,

	SIGNAL_LAST
};

static guint XfdashboardViewEmbeddableSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

#define XFDASHBOARD_VIEW_EMBEDDABLE_WARN_NOT_IMPLEMENTED(self, vfunc) \
	g_warning("Object of type %s does not implement required virtual function XfdashboardViewEmbeddable::%s",\
				G_OBJECT_TYPE_NAME(self), \
				vfunc);


/* IMPLEMENTATION: GObject */

/* Interface initialization
 * Set up default functions
 */
void xfdashboard_view_embeddable_default_init(XfdashboardViewEmbeddableInterface *iface)
{
	static gboolean		initialized=FALSE;

	/* Define properties, signals and actions */
	if(!initialized)
	{
		/* Define signals */
		/**
		 * XfdashboardViewEmbeddable::views-changed:
		 * @self: A #XfdashboardViewEmbeddable
		 *
		 * This signal is emitted when any changes to the registered views at
		 * the view embeddable at @self happens, i.e. when  a view was added or
		 * removed.
		 */
		XfdashboardViewEmbeddableSignals[SIGNAL_VIEWS_CHANGED]=
			g_signal_new("views-changed",
							G_TYPE_FROM_INTERFACE(iface),
							G_SIGNAL_RUN_LAST,
							G_STRUCT_OFFSET(XfdashboardViewEmbeddableInterface, views_changed),
							NULL,
							NULL,
							g_cclosure_marshal_VOID__VOID,
							G_TYPE_NONE,
							0);

		/**
		 * XfdashboardViewEmbeddable::active-view-changed:
		 * @self: A #XfdashboardViewEmbeddable
		 *
		 * This signal is emitted whenever the active view at the view
		 * emabeddable actor at @self has changed.
		 */
		XfdashboardViewEmbeddableSignals[SIGNAL_ACTIVE_VIEW_CHANGED]=
			g_signal_new("active-view-changed",
							G_TYPE_FROM_INTERFACE(iface),
							G_SIGNAL_RUN_LAST,
							G_STRUCT_OFFSET(XfdashboardViewEmbeddableInterface, active_view_changed),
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
 * xfdashboard_view_embeddable_get_views:
 * @self: A #XfdashboardViewEmbeddable
 *
 * Returns a list of all registered views of type #XfdashboardView at @self.
 * The list is owned by caller but the objects in this list are owned by
 * Xfdashboard and should neither be modified nor freed. The caller is
 * responsible to free this list, e.g. with g_list_free(list)
 *
 * Returns: (element-type XfdashboardView*) (transfer full):
 *   A newly created #GList with entries of type #XfdashboardView
 */
GList* xfdashboard_view_embeddable_get_views(XfdashboardViewEmbeddable *self)
{
	XfdashboardViewEmbeddableInterface		*iface;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_EMBEDDABLE(self), NULL);

	iface=XFDASHBOARD_VIEW_EMBEDDABLE_GET_IFACE(self);

	/* Call virtual function */
	if(iface->get_views)
	{
		return(iface->get_views(self));
	}

	/* If we get here the virtual function was not overridden */
	XFDASHBOARD_VIEW_EMBEDDABLE_WARN_NOT_IMPLEMENTED(self, "get_views");
	return(NULL);
}

/**
 * xfdashboard_view_embeddable_has_view:
 * @self: A #XfdashboardViewEmbeddable
 * @inView: The #XfdashboardView to check
 *
 * Determines if the view actor at @inView exists in view embeddable actor
 * at @self.
 *
 * Returns: %TRUE if view is exists or %FALSE if not
 */
gboolean xfdashboard_view_embeddable_has_view(XfdashboardViewEmbeddable *self, XfdashboardView *inView)
{
	XfdashboardViewEmbeddableInterface		*iface;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_EMBEDDABLE(self), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_VIEW(inView), FALSE);

	iface=XFDASHBOARD_VIEW_EMBEDDABLE_GET_IFACE(self);

	/* Call virtual function */
	if(iface->has_view)
	{
		return(iface->has_view(self, inView));
	}

	/* If we get here the virtual function was not overridden */
	XFDASHBOARD_VIEW_EMBEDDABLE_WARN_NOT_IMPLEMENTED(self, "has_view");
	return(FALSE);
}

/**
 * xfdashboard_view_embeddable_get_active_view:
 * @self: A #XfdashboardViewEmbeddable
 *
 * Determine the currently active view of type #XfdashboardView at view
 * embeddable actor at @self.
 *
 * Returns: (transfer none): The currently active view of type #XfdashboardView
 *   or %NULL if no view is active
 */
XfdashboardView* xfdashboard_view_embeddable_get_active_view(XfdashboardViewEmbeddable *self)
{
	XfdashboardViewEmbeddableInterface		*iface;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_EMBEDDABLE(self), NULL);

	iface=XFDASHBOARD_VIEW_EMBEDDABLE_GET_IFACE(self);

	/* Call virtual function */
	if(iface->get_active_view)
	{
		return(iface->get_active_view(self));
	}

	/* If we get here the virtual function was not overridden */
	XFDASHBOARD_VIEW_EMBEDDABLE_WARN_NOT_IMPLEMENTED(self, "get_active_view");
	return(NULL);
}

/**
 * xfdashboard_view_embeddable_set_active_view:
 * @self: A #XfdashboardViewEmbeddable
 * @inView: A #XfdashboardView
 *
 * Set the active view at view embeddable actor at @self to view at @inView.
 * The view at @inView must be a child of @self.
 */
void xfdashboard_view_embeddable_set_active_view(XfdashboardViewEmbeddable *self, XfdashboardView *inView)
{
	XfdashboardViewEmbeddableInterface		*iface;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_EMBEDDABLE(self));
	g_return_if_fail(XFDASHBOARD_IS_VIEW(inView));

	iface=XFDASHBOARD_VIEW_EMBEDDABLE_GET_IFACE(self);

	/* Check if view to active exists */
	if(!xfdashboard_view_embeddable_has_view(self, inView))
	{
		g_warning("View %s is not a child of %s and cannot be activated",
					G_OBJECT_TYPE_NAME(inView), G_OBJECT_TYPE_NAME(self));
		return;
	}

	/* Call virtual function */
	if(iface->set_active_view)
	{
		iface->set_active_view(self, inView);
		return;
	}

	/* If we get here the virtual function was not overridden */
	XFDASHBOARD_VIEW_EMBEDDABLE_WARN_NOT_IMPLEMENTED(self, "set_active_view");
}

/**
 * xfdashboard_view_embeddable_scroll_to:
 * @self: A #XfdashboardViewEmbeddable
 * @inView: (nullable): The #XfdashboardView to scroll or %NULL for active view
 * @inX: The X coordinate in view to scroll viewport to
 * @inY: The Y coordinate in view to scroll viewport to
 *
 * Moves the upper-left of current active view as specified by the position
 * @inX,@inY into the upper-left corner of the view embeddable actor at @self.
 */
void xfdashboard_view_embeddable_scroll_to(XfdashboardViewEmbeddable *self,
											XfdashboardView *inView,
											gint inX,
											gint inY)
{
	XfdashboardViewEmbeddableInterface		*iface;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_EMBEDDABLE(self));
	g_return_if_fail(!inView || XFDASHBOARD_IS_VIEW(inView));
	g_return_if_fail(inX>=0);
	g_return_if_fail(inY>=0);

	iface=XFDASHBOARD_VIEW_EMBEDDABLE_GET_IFACE(self);

	/* If no view is provided, use the current active view */
	if(!inView) inView=xfdashboard_view_embeddable_get_active_view(self);

	/* Call virtual function */
	if(iface->scroll_to)
	{
		iface->scroll_to(self, inView, inX, inY);
		return;
	}

	/* If we get here the virtual function was not overridden */
	XFDASHBOARD_VIEW_EMBEDDABLE_WARN_NOT_IMPLEMENTED(self, "scroll_to");
}

/**
 * xfdashboard_view_embeddable_need_scroll_for_child:
 * @self: A #XfdashboardViewEmbeddable
 * @inView: (nullable): The #XfdashboardView to scroll or %NULL for active view
 * @inChild: The #GtkWidget to check for need of scrolling
 * @outX: (out) (nullable): Return location for the X coordinate to scroll to
 * @outY: (out) (nullable): Return location for the Y coordinate to scroll to
 *
 * Determines if scrolling is needed to get the widget at @inChild of view at
 * @inView visible in view embeddable actor at @self. If scrolling is needed,
 * %TRUE will be returned and the position to scroll to is stored at @outX and
 * @outY. The widget at @inChild must be a decendant widget of the view at
 * @inView or it will return %FALSE.
 *
 * Returns: %TRUE if scrolling will be needed to get widget visible, otherwise
 *   %FALSE
 */
gboolean xfdashboard_view_embeddable_need_scroll_for_child(XfdashboardViewEmbeddable *self,
															XfdashboardView *inView,
															GtkWidget *inChild,
															gint *outX,
															gint *outY)
{
	XfdashboardViewEmbeddableInterface		*iface;
	gboolean								needScrolling;
	gint									x,y;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_EMBEDDABLE(self), FALSE);
	g_return_val_if_fail(!inView || XFDASHBOARD_IS_VIEW(inView), FALSE);
	g_return_val_if_fail(GTK_IS_WIDGET(inChild), FALSE);

	iface=XFDASHBOARD_VIEW_EMBEDDABLE_GET_IFACE(self);

	/* If no view is provided, use the current active view */
	if(!inView) inView=xfdashboard_view_embeddable_get_active_view(self);

	/* Check if child is somewhere within the view to scroll */
	if(!gtk_widget_is_ancestor(inChild, GTK_WIDGET(inView)))
	{
		g_warning("Cannot determine need for scrolling view of type %s in %s to widget %s as is not a decendant of the view",
					G_OBJECT_TYPE_NAME(inView),
					G_OBJECT_TYPE_NAME(self),
					G_OBJECT_TYPE_NAME(inChild));
		return(FALSE);
	}

	/* Call virtual function */
	if(iface->need_scroll_for_child)
	{
		/* Call virtual function and fetch results */
		needScrolling=iface->need_scroll_for_child(self, inView, inChild, &x, &y);

		/* Store scrolling position */
		if(outX) *outX=x;
		if(outY) *outY=y;

		/* Return result if scrolling is needed */
		return(needScrolling);
	}

	/* If we get here the virtual function was not overridden */
	XFDASHBOARD_VIEW_EMBEDDABLE_WARN_NOT_IMPLEMENTED(self, "need_scroll_for_child");
	return(FALSE);
}

/**
 * xfdashboard_view_embeddable_child_ensure_visible:
 * @self: A #XfdashboardViewEmbeddable
 * @inView: (nullable): The #XfdashboardView to scroll or %NULL for active view
 * @inChild: The #GtkWidget to scroll to
 *
 * Ensures that the widget at @inChild of view at @inView is visible in view
 * embeddable actor at @self by scrolling the view if needed. The widget at
 * @inChild must be a decendant widget of the view at @inView or it will return
 * %FALSE.
 *
 * Returns: %TRUE if scrolling was needed to get widget visible or %FALSE if not
 */
gboolean xfdashboard_view_embeddable_child_ensure_visible(XfdashboardViewEmbeddable *self,
															XfdashboardView *inView,
															GtkWidget *inChild)
{
	XfdashboardViewEmbeddableInterface		*iface;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_EMBEDDABLE(self), FALSE);
	g_return_val_if_fail(!inView || XFDASHBOARD_IS_VIEW(inView), FALSE);
	g_return_val_if_fail(GTK_IS_WIDGET(inChild), FALSE);

	iface=XFDASHBOARD_VIEW_EMBEDDABLE_GET_IFACE(self);

	/* If no view is provided, use the current active view */
	if(!inView) inView=xfdashboard_view_embeddable_get_active_view(self);

	/* Check if child is somewhere within the view to scroll */
	if(!gtk_widget_is_ancestor(inChild, GTK_WIDGET(inView)))
	{
		g_warning("Cannot scroll view of type %s in %s to widget %s as is not a decendant of the view",
					G_OBJECT_TYPE_NAME(inView),
					G_OBJECT_TYPE_NAME(self),
					G_OBJECT_TYPE_NAME(inChild));
		return(FALSE);
	}

	/* Call virtual function */
	if(iface->child_ensure_visible)
	{
		return(iface->child_ensure_visible(self, inView, inChild));
	}

	/* If we get here the virtual function was not overridden */
	XFDASHBOARD_VIEW_EMBEDDABLE_WARN_NOT_IMPLEMENTED(self, "child_ensure_visible");
	return(FALSE);
}

/**
 * xfdashboard_view_embeddable_views_changed:
 * @self: A #XfdashboardViewEmbeddable
 *
 * This is helper function to emit the ::views-changed signal. It should be
 * called the class implementing this interface to notify that the list of
 * registered views in this view embeddable actor has changed, i.e. a view was
 * added or removed.
 */
void xfdashboard_view_embeddable_views_changed(XfdashboardViewEmbeddable *self)
{
	g_return_if_fail(XFDASHBOARD_IS_VIEW_EMBEDDABLE(self));

	/* Emit "views-changed" signal */
	g_signal_emit(self, XfdashboardViewEmbeddableSignals[SIGNAL_VIEWS_CHANGED], 0);
}

/**
 * xfdashboard_view_embeddable_active_view_changed:
 * @self: A #XfdashboardViewEmbeddable
 *
 * This is helper function to emit the ::active-view-changed signal. It should
 * be called the class implementing this interface to notify that the active
 * view in this view embeddable actor has changed.
 */
void xfdashboard_view_embeddable_active_view_changed(XfdashboardViewEmbeddable *self)
{
	g_return_if_fail(XFDASHBOARD_IS_VIEW_EMBEDDABLE(self));

	/* Emit "active-view-changed" signal */
	g_signal_emit(self, XfdashboardViewEmbeddableSignals[SIGNAL_ACTIVE_VIEW_CHANGED], 0);
}
