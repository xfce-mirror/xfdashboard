/*
 * layout-manager: Base class for layout manager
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
 * SECTION:xfdashboard-layout-manager
 * @short_description: Layout managers base class
 *
 * #XfdashboardLayoutManager is a base abstract class for layout managers.
 * A layout manager implements the layouting policy for a container widget:
 * it controls the preferred size of the widget to which it has been bound to,
 * and it controls the allocation of its children.
 *
 * Any widget of #XfdashboardActor subclass can delegate the layouting of its
 * children to a #XfdashboardLayoutManager. Xfdashboard provides some simple
 * #XfdashboardLayoutManager sub-classes.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/layout-manager.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/marshal.h>


/* Define this class in GObject system */
struct _XfdashboardLayoutManagerPrivate
{
	/* Instance related */
	GtkWidget			*widget;
};

G_DEFINE_ABSTRACT_TYPE_WITH_PRIVATE(XfdashboardLayoutManager,
									xfdashboard_layout_manager,
									G_TYPE_INITIALLY_UNOWNED)


/* Signals */
enum
{
	SIGNAL_LAYOUT_CHANGED,

	SIGNAL_LAST
};

static guint XfdashboardLayoutManagerSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */
#define XFDASHBOARD_LAYOUT_MANAGER_WARN_NOT_IMPLEMENTED(self, vfunc)           \
	g_warning("Object of type %s does not implement required virtual function XfdashboardLayoutManager::%s",\
				G_OBJECT_TYPE_NAME(self), \
				vfunc);

/* Default implementation of get_preferred_width() which should be overridden
 * by sub-classes.
 */
static void _xfdashboard_layout_manager_get_preferred_width(XfdashboardLayoutManager *self,
															GtkWidget *inWidget,
															gint inForHeight,
															gint *outMinimumWidth,
															gint *outNaturalWidth)
{
	g_return_if_fail(XFDASHBOARD_IS_LAYOUT_MANAGER(self));
	g_return_if_fail(GTK_IS_WIDGET(inWidget));

	XFDASHBOARD_LAYOUT_MANAGER_WARN_NOT_IMPLEMENTED(self, "get_preferred_width");

	if(outMinimumWidth) *outMinimumWidth=0;
	if(outNaturalWidth) *outNaturalWidth=0;
}

/* Default implementation of get_preferred_height() which should be overridden
 * by sub-classes.
 */
static void _xfdashboard_layout_manager_get_preferred_height(XfdashboardLayoutManager *self,
																GtkWidget *inWidget,
																gint inForWidth,
																gint *outMinimumHeight,
																gint *outNaturalHeight)
{
	g_return_if_fail(XFDASHBOARD_IS_LAYOUT_MANAGER(self));
	g_return_if_fail(GTK_IS_WIDGET(inWidget));

	XFDASHBOARD_LAYOUT_MANAGER_WARN_NOT_IMPLEMENTED(self, "get_preferred_height");

	if(outMinimumHeight) *outMinimumHeight=0;
	if(outNaturalHeight) *outNaturalHeight=0;
}

/* Default implementation of allocate() which should be overridden by
 * sub-classes.
 */
static void _xfdashboard_layout_manager_allocate(XfdashboardLayoutManager *self,
													GtkWidget *inWidget,
													const GtkAllocation *inAllocation,
													gint inBaseline)
{
	g_return_if_fail(XFDASHBOARD_IS_LAYOUT_MANAGER(self));
	g_return_if_fail(GTK_IS_WIDGET(inWidget));
	g_return_if_fail(inAllocation);
	g_return_if_fail(inBaseline>=-1);

	XFDASHBOARD_LAYOUT_MANAGER_WARN_NOT_IMPLEMENTED(self, "allocate");
}

/* Default implementation of set_widget(). Sub-classes overriding this function
 * should chain up to get this function also called.
 */
static void _xfdashboard_layout_manager_set_widget(XfdashboardLayoutManager *self,
													GtkWidget *inWidget)
{
	XfdashboardLayoutManagerPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_LAYOUT_MANAGER(self));
	g_return_if_fail(inWidget==NULL || GTK_IS_WIDGET(inWidget));

	priv=self->priv;

	/* Set value if changed */
	if(priv->widget!=inWidget)
	{
		/* Release old widget */
		if(priv->widget)
		{
			g_object_remove_weak_pointer(G_OBJECT(priv->widget), (gpointer*)&priv->widget);
			priv->widget=NULL;
		}

		/* Set new widget if any */
		if(inWidget)
		{
			priv->widget=inWidget;
			g_object_add_weak_pointer(G_OBJECT(priv->widget), (gpointer*)&priv->widget);
		}
	}
}

/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_layout_manager_dispose(GObject *inObject)
{
	XfdashboardLayoutManager			*self=XFDASHBOARD_LAYOUT_MANAGER(inObject);
	XfdashboardLayoutManagerPrivate		*priv=self->priv;

	/* Release allocated resources */
	if(priv->widget)
	{
		g_object_remove_weak_pointer(G_OBJECT(priv->widget), (gpointer*)&priv->widget);
		priv->widget=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_layout_manager_parent_class)->dispose(inObject);
}

/* Class initialization
 * Override functions in parent classes and define properties
 * and signals
 */
static void xfdashboard_layout_manager_class_init(XfdashboardLayoutManagerClass *klass)
{
	GObjectClass			*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	gobjectClass->dispose=_xfdashboard_layout_manager_dispose;

	klass->get_preferred_width=_xfdashboard_layout_manager_get_preferred_width;
	klass->get_preferred_height=_xfdashboard_layout_manager_get_preferred_height;
	klass->allocate=_xfdashboard_layout_manager_allocate;
	klass->set_widget=_xfdashboard_layout_manager_set_widget;

	/* Define signals */
	/**
	 * XfdashboardLayoutManager::layout-changed:
	 * @self: the #XfdashboardLayoutManager that emitted the signal
	 *
	 * The ::layout-changed signal is emitted each time a layout manager
	 * has been changed. Every #XfdashboardContainer using the @self instance
	 * as a layout manager should connect a handler to the ::layout-changed
	 * signal and queue a relayout on themselves:
	 *
	 * |[
	 *   static void layout_changed(XfdashboardLayoutManager *inManager,
	 *                              XfdashboardContainer *self)
	 *   {
	 *     gtk_widget_queue_resize(GTK_WIDGET(self));
	 *   }
	 *   ...
	 *   self->manager=g_object_ref_sink(manager);
	 *   g_signal_connect(self->manager,
	 *                       "layout-changed",
	 *                       G_CALLBACK(layout_changed),
	 *                       self);
	 * ]|
	 *
	 * Sub-classes of #XfdashboardLayoutManager that implement a layout that
	 * can be controlled or changed using parameters should emit the
	 * ::layout-changed signal whenever one of the parameters changes,
	 * by using xfdashboard_layout_manager_layout_changed().
	*/
	XfdashboardLayoutManagerSignals[SIGNAL_LAYOUT_CHANGED]=
		g_signal_new("layout-changed",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_FIRST,
						G_STRUCT_OFFSET(XfdashboardLayoutManagerClass, layout_changed),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_layout_manager_init(XfdashboardLayoutManager *self)
{
	XfdashboardLayoutManagerPrivate		*priv;

	priv=self->priv=xfdashboard_layout_manager_get_instance_private(self);

	/* Set default values */
	priv->widget=NULL;
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_layout_manager_set_widget:
 * @self: a #XfdashboardLayoutManager
 * @inWidget: (allow-none): a #GtkWidget using @self
 *
 * If the #XfdashboardLayoutManager sub-class allows it, allow adding a weak
 * reference of the @inWidget using @self from within the layout at @self.
 *
 * The layout self should not increase the reference count of the @inWidget.
 */
void xfdashboard_layout_manager_set_widget(XfdashboardLayoutManager *self,
											GtkWidget *inWidget)
{
	XfdashboardLayoutManagerClass		*klass;

	g_return_if_fail(XFDASHBOARD_IS_LAYOUT_MANAGER(self));
	g_return_if_fail(inWidget==NULL || GTK_IS_WIDGET(inWidget));

	klass=XFDASHBOARD_LAYOUT_MANAGER_GET_CLASS(self);
	if(klass->set_widget) klass->set_widget(self, inWidget);
}

/**
 * xfdashboard_layout_manager_layout_changed:
 * @self: a #XfdashboardLayoutManager
 *
 * Emits the #XfdashboardLayoutManager::layout-changed signal on @self
 *
 * This function should only be called by implementations of the
 * #XfdashboardLayoutManager class
 */
void xfdashboard_layout_manager_layout_changed(XfdashboardLayoutManager *self)
{
	g_signal_emit(self, XfdashboardLayoutManagerSignals[SIGNAL_LAYOUT_CHANGED], 0);
}
