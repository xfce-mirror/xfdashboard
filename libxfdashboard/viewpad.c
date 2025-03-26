/*
 * viewpad: A viewpad managing views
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

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/viewpad.h>

#include <glib/gi18n-lib.h>
#include <gtk/gtk.h>
#include <math.h>

#include <libxfdashboard/core.h>
#include <libxfdashboard/scrollbar.h>
#include <libxfdashboard/stylable.h>
#include <libxfdashboard/view-manager.h>
#include <libxfdashboard/debug.h>

// TODO: #include <libxfdashboard/enums.h>
// TODO: #include <libxfdashboard/utils.h>
// TODO: #include <libxfdashboard/focusable.h>
// TODO: #include <libxfdashboard/focus-manager.h>
// TODO: #include <libxfdashboard/compat.h>

/* Forward declarations */
// TODO: static void _xfdashboard_viewpad_allocate(ClutterActor *self, const ClutterActorBox *inBox, ClutterAllocationFlags inFlags);


/* Define this class in GObject system */
static void _xfdashboard_viewpad_focusable_iface_init(XfdashboardFocusableInterface *iface);

struct _XfdashboardViewpadPrivate
{
	/* Properties related */
	gint							spacing;
	XfdashboardView					*activeView;
	GtkPolicyType					hScrollbarPolicy;
	gboolean						hScrollbarVisible;
	GtkPolicyType					vScrollbarPolicy;
	gboolean						vScrollbarVisible;

	/* Instance related */
	XfdashboardViewManager			*viewManager;

	GtkWidget						*hScrollbar;
	GtkWidget						*vScrollbar;

	guint							scrollbarUpdateID;

	gboolean						doRegisterFocusableViews;
};

G_DEFINE_TYPE_WITH_CODE(XfdashboardViewpad,
						xfdashboard_viewpad,
						XFDASHBOARD_TYPE_ACTOR,
						G_ADD_PRIVATE(XfdashboardViewpad)
						G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_FOCUSABLE, _xfdashboard_viewpad_focusable_iface_init))

/* Properties */
enum
{
	PROP_0,

	PROP_SPACING,
	PROP_ACTIVE_VIEW,
	PROP_HSCROLLBAR_POLICY,
	PROP_HSCROLLBAR_VISIBLE,
	PROP_VSCROLLBAR_POLICY,
	PROP_VSCROLLBAR_VISIBLE,

	PROP_LAST
};

static GParamSpec* XfdashboardViewpadProperties[PROP_LAST]={ 0, };

/* Signals */
enum
{
	SIGNAL_VIEW_ADDED,
	SIGNAL_VIEW_REMOVED,

	SIGNAL_VIEW_ACTIVATING,
	SIGNAL_VIEW_ACTIVATED,
	SIGNAL_VIEW_DEACTIVATING,
	SIGNAL_VIEW_DEACTIVATED,

	SIGNAL_LAST
};

static guint XfdashboardViewpadSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Set new active view and deactive current one */
static void _xfdashboard_viewpad_activate_view(XfdashboardViewpad *self, XfdashboardView *inView)
{
	XfdashboardViewpadPrivate	*priv;
	gint						x, y;
	XfdashboardFocusManager		*focusManager;
	gboolean					hasFocus;
	gboolean					signalResult;

	g_return_if_fail(XFDASHBOARD_IS_VIEWPAD(self));
	g_return_if_fail(inView==NULL || XFDASHBOARD_IS_VIEW(inView));

	priv=self->priv;
	hasFocus=FALSE;

	/* Only set value if it changes */
	if(inView==priv->activeView) return;

	/* Check if view is a child of this actor */
	if(inView &&
		!xfdashboard_actor_contains_child(XFDASHBOARD_ACTOR(self), GTK_WIDGET(inView)))
	{
		g_warning("View %s is not a child of %s and cannot be activated",
					G_OBJECT_TYPE_NAME(inView), G_OBJECT_TYPE_NAME(self));
		return;
	}

	/* Only allow enabled views to be activated */
	if(inView &&
		!xfdashboard_view_get_enabled(inView))
	{
		g_warning("Cannot activate disabled view %s at %s",
					G_OBJECT_TYPE_NAME(inView), G_OBJECT_TYPE_NAME(self));
		return;
	}

	/* Determine if this viewpad has the focus because, in this case, we have to
	 * move focus from current active view to the new activated view.
	 */
	focusManager=xfdashboard_core_get_focus_manager(NULL);

	/* Deactivate current view */
	if(priv->activeView)
	{
		/* Determine if the current active view has the focus */
		hasFocus=xfdashboard_focus_manager_has_focus(focusManager, XFDASHBOARD_FOCUSABLE(priv->activeView));

/* TODO: */ g_print("%s: current-active-view=%s@%p -> has-focus=%s\n", __FUNCTION__, G_OBJECT_TYPE_NAME(priv->activeView), priv->activeView, hasFocus ? "yes" : "no");

		/* Hide current view and emit signal before and after deactivation */
		g_signal_emit(self, XfdashboardViewpadSignals[SIGNAL_VIEW_DEACTIVATING], 0, priv->activeView);
		g_signal_emit_by_name(priv->activeView, "deactivating", &signalResult);

		gtk_widget_set_visible(GTK_WIDGET(priv->activeView), FALSE);
		XFDASHBOARD_DEBUG(self, ACTOR,
							"Deactivated view %s",
							G_OBJECT_TYPE_NAME(priv->activeView));

		g_signal_emit_by_name(priv->activeView, "deactivated", &signalResult);
		g_signal_emit(self, XfdashboardViewpadSignals[SIGNAL_VIEW_DEACTIVATED], 0, priv->activeView);

		g_object_unref(priv->activeView);
		priv->activeView=NULL;
	}

	/* Activate new view (if available) by showing new view, setting up
	 * scrollbars and emitting signal before and after activation. Prevent
	 * signal handling for scrollbars' "value-changed" as it will mess up with
	 * clipping and viewport. We only need to set value of scrollbars but we do
	 * not need to handle the changed value.
	 */
	if(inView)
	{
		priv->activeView=g_object_ref(inView);

		g_signal_emit(self, XfdashboardViewpadSignals[SIGNAL_VIEW_ACTIVATING], 0, priv->activeView);
		g_signal_emit_by_name(priv->activeView, "activating", &signalResult);

		x=y=0;
		// TODO: clutter_actor_get_clip(CLUTTER_ACTOR(priv->activeView), &x, &y, NULL, NULL);
		// TODO: _xfdashboard_viewpad_update_scrollbars(self);
		xfdashboard_scrollbar_set_value(XFDASHBOARD_SCROLLBAR(priv->hScrollbar), x);
		xfdashboard_scrollbar_set_value(XFDASHBOARD_SCROLLBAR(priv->vScrollbar), y);
		// TODO: _xfdashboard_viewpad_update_view_viewport(self);
		gtk_widget_set_visible(GTK_WIDGET(priv->activeView), TRUE);
		XFDASHBOARD_DEBUG(self, ACTOR,
							"Activated view %s",
							G_OBJECT_TYPE_NAME(priv->activeView));

		g_signal_emit_by_name(priv->activeView, "activated", &signalResult);
		g_signal_emit(self, XfdashboardViewpadSignals[SIGNAL_VIEW_ACTIVATED], 0, priv->activeView);

		/* Set focus to new active view if this viewpad has the focus */
		if(hasFocus)
		{
/* TODO: */ g_print("%s: new-active-view=%s@%p -> got-focus\n", __FUNCTION__, G_OBJECT_TYPE_NAME(priv->activeView), priv->activeView);
			xfdashboard_focus_manager_set_focus(focusManager, XFDASHBOARD_FOCUSABLE(priv->activeView));
			XFDASHBOARD_DEBUG(self, ACTOR,
								"The previous active view at viewpad had focus so set focus to new active view '%s'",
								xfdashboard_view_get_name(priv->activeView));
		}
	}

	/* If no view is active at this time move focus to next focusable actor
	 * if this viewpad has the focus.
	 */
	if(hasFocus &&
		!priv->activeView)
	{
		XfdashboardFocusable	*newFocusable;

		newFocusable=xfdashboard_focus_manager_get_next_focusable(focusManager, XFDASHBOARD_FOCUSABLE(self));
/* TODO: */ g_print("%s: no-active-view => new-focusable=%s@%p -> got-focus\n", __FUNCTION__, G_OBJECT_TYPE_NAME(newFocusable), newFocusable);
		if(newFocusable)
		{
			xfdashboard_focus_manager_set_focus(focusManager, newFocusable);
			XFDASHBOARD_DEBUG(self, ACTOR,
								"Viewpad has focus but no view is active so move focus to next focusable actor of type '%s'",
								G_OBJECT_TYPE_NAME(newFocusable));
		}
	}

	/* Release allocated resources */
	if(focusManager) g_object_unref(focusManager);

	/* Notify about property change */
	g_object_notify_by_pspec(G_OBJECT(self), XfdashboardViewpadProperties[PROP_ACTIVE_VIEW]);
}

/* A view was disabled */
static void _xfdashboard_viewpad_on_view_disabled(XfdashboardViewpad *self, XfdashboardView *inView)
{
	XfdashboardViewpadPrivate	*priv;
	GtkWidget					*child;
	XfdashboardView				*firstActivatableView;

	g_return_if_fail(XFDASHBOARD_IS_VIEWPAD(self));
	g_return_if_fail(XFDASHBOARD_IS_VIEW(inView));

	priv=self->priv;
	firstActivatableView=NULL;

	/* If the currently disabled view is the active one, activate a next available view */
	if(inView==priv->activeView)
	{
		/* Iterate through create views and lookup view of given type */
		for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
		{
			/* Check if child is a view otherwise continue iterating */
			if(XFDASHBOARD_IS_VIEW(child)!=TRUE) continue;

			/* If child is not the view being disabled check if it could
			 * become the next activatable view
			 * the first activatable view after we destroyed all views found.
			 */
			if(XFDASHBOARD_VIEW(child)!=inView &&
				xfdashboard_view_get_enabled(XFDASHBOARD_VIEW(child)))
			{
				firstActivatableView=XFDASHBOARD_VIEW(child);
			}
		}

		/* Now activate the first activatable view we found during iteration.
		 * It can also be no view (NULL pointer).
		 */
		XFDASHBOARD_DEBUG(self, ACTOR,
							"Disabled view %s was the active view in %s - will activate %s",
							G_OBJECT_TYPE_NAME(inView),
							G_OBJECT_TYPE_NAME(self),
							firstActivatableView ? G_OBJECT_TYPE_NAME(firstActivatableView) : "no other view");
		_xfdashboard_viewpad_activate_view(self, firstActivatableView);
	}
}

/* A view was enabled */
static void _xfdashboard_viewpad_on_view_enabled(XfdashboardViewpad *self, XfdashboardView *inView)
{
	XfdashboardViewpadPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_VIEWPAD(self));
	g_return_if_fail(XFDASHBOARD_IS_VIEW(inView));

	priv=self->priv;

	/* If no view is active this new enabled view will be activated  */
	if(!priv->activeView) _xfdashboard_viewpad_activate_view(self, inView);
}

/* Scroll to requested position in view */
static void _xfdashboard_viewpad_on_view_scroll_to(XfdashboardViewpad *self,
													gint inX,
													gint inY,
													gpointer inUserData)
{
	XfdashboardViewpadPrivate	*priv;
	XfdashboardView				*view;
	GdkRectangle				clip;

	g_return_if_fail(XFDASHBOARD_IS_VIEWPAD(self));
	g_return_if_fail(XFDASHBOARD_IS_VIEW(inUserData));

	priv=self->priv;
	view=XFDASHBOARD_VIEW(inUserData);

	/* If to-scroll view is the active view in viewpad, just set scrollbar value
	 * to the new ones.
	 */
	if(view==priv->activeView)
	{
		if(inX>=0) xfdashboard_scrollbar_set_value(XFDASHBOARD_SCROLLBAR(priv->hScrollbar), inX);
		if(inY>=0) xfdashboard_scrollbar_set_value(XFDASHBOARD_SCROLLBAR(priv->vScrollbar), inY);
	}
		/* If to-scroll view is not the active one, update its clipping only */
		else
		{
			if(xfdashboard_actor_has_clip(XFDASHBOARD_ACTOR(view)))
			{
				xfdashboard_actor_get_clip(XFDASHBOARD_ACTOR(view), &clip);
				if(inX>=0) clip.x=inX;
				if(inY>=0) clip.y=inY;
			}
				else
				{
					clip.x=clip.y=0;
					clip.width=gtk_widget_get_width(GTK_WIDGET(view));
					clip.height=gtk_widget_get_height(GTK_WIDGET(view));
				}

			xfdashboard_actor_set_clip(XFDASHBOARD_ACTOR(view), &clip);
		}
}

/* Determine if scrolling is needed to get requested actor visible in viewpad
 * and return the distance in x and y direction if scrolling is needed.
 */
static gboolean _xfdashboard_viewpad_view_needs_scrolling_for_child(XfdashboardViewpad *self,
																	XfdashboardView *inView,
																	GtkWidget *inViewChild,
																	gfloat *outScrollX,
																	gfloat *outScrollY)
{
	XfdashboardViewpadPrivate	*priv;
	// TODO: ClutterVertex				origin;
	// TODO: ClutterVertex				transformedUpperLeft;
	// TODO: ClutterVertex				transformedLowerRight;
	gfloat						x, y, w, h;
	gboolean					viewFitsIntoViewpad;
	gboolean					needScrolling;
	gfloat						scrollX, scrollY;
	gfloat						viewpadWidth, viewpadHeight;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEWPAD(self), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_VIEW(inView), FALSE);
	g_return_val_if_fail(GTK_IS_WIDGET(inViewChild), FALSE);

g_critical("%s: not implemented yet!", __FUNCTION__);

	priv=self->priv;
	viewFitsIntoViewpad=FALSE;
	needScrolling=FALSE;
	scrollX=scrollY=0.0f;

	// TODO: /* Check if view would fit into this viewpad completely */
	// TODO: if(priv->lastAllocation)
	// TODO: {
		// TODO: viewpadWidth=clutter_actor_box_get_width(priv->lastAllocation);
		// TODO: viewpadHeight=clutter_actor_box_get_height(priv->lastAllocation);

		// TODO: clutter_actor_get_size(CLUTTER_ACTOR(inView), &w, &h);
		// TODO: if(w<=viewpadWidth && h<=viewpadHeight) viewFitsIntoViewpad=TRUE;
	// TODO: }
		// TODO: else
		// TODO: {
			// TODO: clutter_actor_get_size(CLUTTER_ACTOR(self), &viewpadWidth, &viewpadHeight);
		// TODO: }

	// TODO: /* Get position and size of view but respect scrolled position */
	// TODO: if(inView==priv->activeView)
	// TODO: {
		// TODO: x=xfdashboard_scrollbar_get_value(XFDASHBOARD_SCROLLBAR(priv->hScrollbar));
		// TODO: y=xfdashboard_scrollbar_get_value(XFDASHBOARD_SCROLLBAR(priv->vScrollbar));
		// TODO: w=viewpadWidth;
		// TODO: h=viewpadHeight;
	// TODO: }
		// TODO: else
		// TODO: {
			// TODO: if(clutter_actor_has_clip(CLUTTER_ACTOR(inView)))
			// TODO: {
				// TODO: clutter_actor_get_clip(CLUTTER_ACTOR(inView), &x, &y, &w, &h);
			// TODO: }
				// TODO: else
				// TODO: {
					// TODO: x=y=0.0f;
					// TODO: clutter_actor_get_size(CLUTTER_ACTOR(inView), &w, &h);
				// TODO: }
		// TODO: }

	// TODO: /* Check that upper left point of actor is visible otherwise set flag for scrolling */
	// TODO: if(!viewFitsIntoViewpad)
	// TODO: {
		// TODO: origin.x=origin.y=origin.z=0.0f;
		// TODO: clutter_actor_apply_relative_transform_to_point(inViewChild, CLUTTER_ACTOR(inView), &origin, &transformedUpperLeft);
	// TODO: }
		// TODO: else
		// TODO: {
			// TODO: origin.x=origin.y=origin.z=0.0f;
			// TODO: clutter_actor_apply_relative_transform_to_point(CLUTTER_ACTOR(inView), CLUTTER_ACTOR(self), &origin, &transformedUpperLeft);
		// TODO: }

	// TODO: if(transformedUpperLeft.x<x ||
		// TODO: transformedUpperLeft.x>(x+w) ||
		// TODO: transformedUpperLeft.y<y ||
		// TODO: transformedUpperLeft.y>(y+h))
	// TODO: {
		// TODO: needScrolling=TRUE;
	// TODO: }

	// TODO: /* Check that lower right point of actor is visible otherwise set flag for scrolling */
	// TODO: if(!viewFitsIntoViewpad)
	// TODO: {
		// TODO: origin.z=0.0f;
		// TODO: clutter_actor_get_size(inViewChild, &origin.x, &origin.y);
		// TODO: clutter_actor_apply_relative_transform_to_point(inViewChild, CLUTTER_ACTOR(inView), &origin, &transformedLowerRight);
	// TODO: }
		// TODO: else
		// TODO: {
			// TODO: origin.x=clutter_actor_box_get_width(priv->lastAllocation);
			// TODO: origin.y=clutter_actor_box_get_height(priv->lastAllocation);
			// TODO: origin.z=0.0f;
			// TODO: clutter_actor_apply_relative_transform_to_point(CLUTTER_ACTOR(inView), CLUTTER_ACTOR(self), &origin, &transformedLowerRight);
		// TODO: }

	// TODO: if(transformedLowerRight.x<x ||
		// TODO: transformedLowerRight.x>(x+w) ||
		// TODO: transformedLowerRight.y<y ||
		// TODO: transformedLowerRight.y>(y+h))
	// TODO: {
		// TODO: needScrolling=TRUE;
	// TODO: }

	// TODO: /* Check if we need to scroll */
	// TODO: if(needScrolling)
	// TODO: {
		// TODO: gfloat					distanceUpperLeft;
		// TODO: gfloat					distanceLowerRight;

		// TODO: /* Find shortest way to scroll and then scroll */
		// TODO: distanceUpperLeft=sqrtf(powf(transformedUpperLeft.x-x, 2.0f)+powf(transformedUpperLeft.y-y, 2.0f));
		// TODO: distanceLowerRight=sqrtf(powf(transformedLowerRight.x-(x+w), 2.0f)+powf(transformedLowerRight.y-(y+h), 2.0f));

		// TODO: if(distanceUpperLeft<=distanceLowerRight)
		// TODO: {
			// TODO: scrollX=transformedUpperLeft.x;
			// TODO: scrollY=transformedUpperLeft.y;
		// TODO: }
			// TODO: else
			// TODO: {
				// TODO: scrollX=transformedUpperLeft.x;
				// TODO: scrollY=transformedLowerRight.y-h;
			// TODO: }
	// TODO: }

	/* Store values computed */
	if(outScrollX) *outScrollX=scrollX;
	if(outScrollY) *outScrollY=scrollY;

	/* Return TRUE if scrolling is needed otherwise FALSE */
	return(needScrolling);
}

/* Determine if scrolling is needed to get requested actor visible in viewpad */
static gboolean _xfdashboard_viewpad_on_view_child_needs_scroll(XfdashboardViewpad *self,
																GtkWidget *inWidget,
																gpointer inUserData)
{
	XfdashboardView				*view;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEWPAD(self), FALSE);
	g_return_val_if_fail(GTK_IS_WIDGET(inWidget), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_VIEW(inUserData), FALSE);

	view=XFDASHBOARD_VIEW(inUserData);

	/* Determine if scrolling is needed and return result */
	return(_xfdashboard_viewpad_view_needs_scrolling_for_child(self, view, inWidget, NULL, NULL));
}

/* Ensure that a child of a view is visible by scrolling if needed */
static void _xfdashboard_viewpad_on_view_child_ensure_visible(XfdashboardViewpad *self,
																GtkWidget *inWidget,
																gpointer inUserData)
{
	XfdashboardView				*view;
	gfloat						scrollX, scrollY;

	g_return_if_fail(XFDASHBOARD_IS_VIEWPAD(self));
	g_return_if_fail(GTK_IS_WIDGET(inWidget));
	g_return_if_fail(XFDASHBOARD_IS_VIEW(inUserData));

	view=XFDASHBOARD_VIEW(inUserData);

	/* Check if scrolling is needed to scroll in direction and amount determined */
	if(_xfdashboard_viewpad_view_needs_scrolling_for_child(self, view, inWidget, &scrollX, &scrollY))
	{
		_xfdashboard_viewpad_on_view_scroll_to(self, scrollX, scrollY, view);
	}
}

/* Create view of given type and add to this actor */
static void _xfdashboard_viewpad_add_view(XfdashboardViewpad *self, const gchar *inID)
{
	XfdashboardViewpadPrivate	*priv;
	XfdashboardView				*view;

	g_return_if_fail(XFDASHBOARD_IS_VIEWPAD(self));
	g_return_if_fail(inID && *inID);

	priv=self->priv;

	/* Create instance and check if it is a view */
	XFDASHBOARD_DEBUG(self, ACTOR,
						"Creating view %s for viewpad",
						inID);

	view=xfdashboard_view_manager_create_view(priv->viewManager, inID);
	if(!view)
	{
		g_critical("Failed to create view %s for viewpad", inID);
		return;
	}

	if(!XFDASHBOARD_IS_VIEW(view))
	{
		g_critical("View %s of type %s is not a %s and cannot be added to %s",
					inID,
					G_OBJECT_TYPE_NAME(view),
					g_type_name(XFDASHBOARD_TYPE_VIEW),
					G_OBJECT_TYPE_NAME(self));
		return;
	}

	/* Add new view instance to this actor but hidden */
	gtk_widget_set_visible(GTK_WIDGET(view), FALSE);
	xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), GTK_WIDGET(view));
	g_signal_connect_swapped(view,
								"scroll-to",
								G_CALLBACK(_xfdashboard_viewpad_on_view_scroll_to),
								self);
	g_signal_connect_swapped(view,
								"child-needs-scroll",
								G_CALLBACK(_xfdashboard_viewpad_on_view_child_needs_scroll),
								self);
	g_signal_connect_swapped(view,
								"child-ensure-visible",
								G_CALLBACK(_xfdashboard_viewpad_on_view_child_ensure_visible),
								self);
	g_signal_connect_swapped(view,
								"disabled",
								G_CALLBACK(_xfdashboard_viewpad_on_view_disabled),
								self);
	g_signal_connect_swapped(view,
								"enabled",
								G_CALLBACK(_xfdashboard_viewpad_on_view_enabled),
								self);
	g_signal_emit(self, XfdashboardViewpadSignals[SIGNAL_VIEW_ADDED], 0, view);

	/* Set active view if none active (usually it is the first view created) */
	if(priv->activeView==NULL &&
		xfdashboard_view_get_enabled(XFDASHBOARD_VIEW(view)))
	{
		_xfdashboard_viewpad_activate_view(self, XFDASHBOARD_VIEW(view));
	}

	/* If we should register newly added views immediately, check if this newly
	 * added view is focusable and register it to focus manager but after this
	 * viewpad to keep the order, the focus manager will always first check this
	 * viewpad and then each registered view.
	 */
	if(priv->doRegisterFocusableViews &&
		XFDASHBOARD_IS_FOCUSABLE(view))
	{
		XfdashboardFocusManager	*focusManager;

		/* Get focus manager */
		focusManager=xfdashboard_core_get_focus_manager(NULL);

		/* If view is focusable, register it to focus manager but insert the
		 * child after this viewpad.
		 */
		xfdashboard_focus_manager_register_after(focusManager,
													XFDASHBOARD_FOCUSABLE(view),
													XFDASHBOARD_FOCUSABLE(self));

		/* Release allocated resources */
		g_object_unref(focusManager);
	}
}

/* Called when a new view type was registered */
static void _xfdashboard_viewpad_on_view_registered(XfdashboardViewpad *self,
													const gchar *inID,
													gpointer inUserData)
{
	g_return_if_fail(XFDASHBOARD_IS_VIEWPAD(self));
	g_return_if_fail(inID && *inID);

	_xfdashboard_viewpad_add_view(self, inID);
}

/* Called when a view type was unregistered */
static void _xfdashboard_viewpad_on_view_unregistered(XfdashboardViewpad *self,
														const gchar *inID,
														gpointer inUserData)
{
	XfdashboardViewpadPrivate	*priv;
	GtkWidget					*child;
	XfdashboardView				*firstActivatableView;

	g_return_if_fail(XFDASHBOARD_IS_VIEWPAD(self));
	g_return_if_fail(inID && *inID);

	priv=self->priv;
	firstActivatableView=NULL;

	/* Iterate through create views and lookup view of given type */
	for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Check if child is a view otherwise continue iterating */
		if(XFDASHBOARD_IS_VIEW(child)!=TRUE) continue;

		/* If this child is not the one being unregistered and is not
		 * disabled then it will get the first activatable view after
		 * we destroyed all views found.
		 */
		if(!xfdashboard_view_has_id(XFDASHBOARD_VIEW(child), inID))
		{
			if(xfdashboard_view_get_enabled(XFDASHBOARD_VIEW(child)))
			{
				firstActivatableView=XFDASHBOARD_VIEW(child);
			}
		}
			else
			{
				if(G_OBJECT(child)==G_OBJECT(priv->activeView)) _xfdashboard_viewpad_activate_view(self, NULL);
				g_signal_emit(self, XfdashboardViewpadSignals[SIGNAL_VIEW_REMOVED], 0, child);
				gtk_widget_unparent(child);
			}
	}

	/* Now activate the first activatable view we found during iteration */
	if(firstActivatableView) _xfdashboard_viewpad_activate_view(self, firstActivatableView);
}

/* Scroll event happened at this actor because it was not handled by any child */
static void _xfdashboard_viewpad_on_scroll_begin(XfdashboardViewpad *self,
													GtkEventControllerScroll *inEventController)
{
	g_return_if_fail(XFDASHBOARD_IS_VIEWPAD(self));
	g_return_if_fail(GTK_IS_EVENT_CONTROLLER(inEventController));
}

static gboolean _xfdashboard_viewpad_on_scroll_event(XfdashboardViewpad *self,
														gdouble inDeltaX,
														gdouble inDeltaY,
														GtkEventControllerScroll *inEventController)
{
	XfdashboardViewpadPrivate		*priv;
	GdkModifierType					state;
	GdkScrollUnit					unit;
	gdouble							value;
	gdouble							pageSize;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEWPAD(self), GDK_EVENT_STOP);
	g_return_val_if_fail(GTK_IS_EVENT_CONTROLLER(inEventController), GDK_EVENT_STOP);

	priv=self->priv;

	/* Check if delta X and delta Y should be swapped because the SHIFT key was
	 * pressed while scrolling.
	 */
	state=gtk_event_controller_get_current_event_state(GTK_EVENT_CONTROLLER(inEventController));
	if(state & GDK_SHIFT_MASK)
	{
		gdouble						swap;

		swap=inDeltaX;
		inDeltaX=inDeltaY;
		inDeltaY=swap;
	}

	/* Get scroll unit */
	unit=gtk_event_controller_scroll_get_unit(inEventController);

	/* If delta X is not zero and horizotal scrollbar is visible, update this
	 * scrollbar by delta.
	 */
	if(inDeltaX!=0.0 &&
		priv->hScrollbarVisible)
	{
		/* Get current value of scrollbar */
		value=xfdashboard_scrollbar_get_value(XFDASHBOARD_SCROLLBAR(priv->hScrollbar));

		/* Adjust value of scrollbar by delta depending on unit */
		if(unit==GDK_SCROLL_UNIT_WHEEL)
		{
			pageSize=xfdashboard_scrollbar_get_value_range(XFDASHBOARD_SCROLLBAR(priv->hScrollbar));
			pageSize*=xfdashboard_scrollbar_get_page_size_fraction(XFDASHBOARD_SCROLLBAR(priv->hScrollbar));
			value+=(inDeltaX*pageSize);
		}
			else
			{
				value+=inDeltaX;
			}

		value=MAX(value, 0.0f);

		/* Set new value at scrollbar */
		xfdashboard_scrollbar_set_value(XFDASHBOARD_SCROLLBAR(priv->hScrollbar), value);
	}

	/* If delta Y is not zero and vertival scrollbar is visible, update this
	 * scrollbar by delta.
	 */
	if(inDeltaY!=0.0 &&
		priv->vScrollbarVisible)
	{
		/* Get current value of scrollbar */
		value=xfdashboard_scrollbar_get_value(XFDASHBOARD_SCROLLBAR(priv->vScrollbar));

		/* Adjust value of scrollbar by delta depending on unit */
		if(unit==GDK_SCROLL_UNIT_WHEEL)
		{
			pageSize=xfdashboard_scrollbar_get_value_range(XFDASHBOARD_SCROLLBAR(priv->vScrollbar));
			pageSize*=xfdashboard_scrollbar_get_page_size_fraction(XFDASHBOARD_SCROLLBAR(priv->vScrollbar));
			value+=(inDeltaY*pageSize);
		}
			else
			{
				value+=inDeltaY;
			}

		value=MAX(value, 0.0f);

		/* Set new value at scrollbar */
		xfdashboard_scrollbar_set_value(XFDASHBOARD_SCROLLBAR(priv->vScrollbar), value);
	}

	return(GDK_EVENT_STOP);
}

static void _xfdashboard_viewpad_on_scroll_end(XfdashboardViewpad *self,
													GtkEventControllerScroll *inEventController)
{
	g_return_if_fail(XFDASHBOARD_IS_VIEWPAD(self));
	g_return_if_fail(GTK_IS_EVENT_CONTROLLER(inEventController));
}


/* IMPLEMENTATION: XfdashboardActor */

/* Allocate position and size of actor and its children */
static void _xfdashboard_viewpad_allocate(XfdashboardActor *inActor,
											const GtkAllocation *inAllocation,
											gint inBaseline)
{
	XfdashboardViewpad			*self;
	XfdashboardViewpadPrivate	*priv;
	XfdashboardViewFitMode		viewFitMode;
	gint						viewWidth, viewHeight;
	gint						vScrollbarWidth, vScrollbarHeight;
	gint						hScrollbarWidth, hScrollbarHeight;
	gboolean					hScrollbarVisible, vScrollbarVisible;
	GtkAllocation				allocation;
	GdkRectangle				clip;
	GtkRequisition				viewNaturalSize;

	g_return_if_fail(XFDASHBOARD_IS_VIEWPAD(inActor));
	g_return_if_fail(inAllocation!=NULL);
	g_return_if_fail(inBaseline>=-1);

	self=XFDASHBOARD_VIEWPAD(inActor);
	priv=self->priv;

	/* If viewpad has no active view, hide scrollbars and do not update any
	 * values or allocate any widgets.
	 */
	if(!priv->activeView)
	{
		/* Set visibility of scrollbars to FALSE (hidden) */
		hScrollbarVisible=FALSE;
		vScrollbarVisible=FALSE;

		/* Only set scrollbar visibility if it changes */
		if(priv->hScrollbarVisible!=hScrollbarVisible)
		{
			/* Set new value */
			priv->hScrollbarVisible=hScrollbarVisible;

			/* Notify about property change */
			g_object_notify_by_pspec(G_OBJECT(self), XfdashboardViewpadProperties[PROP_HSCROLLBAR_VISIBLE]);
		}

		if(priv->vScrollbarVisible!=vScrollbarVisible)
		{
			/* Set new value */
			priv->vScrollbarVisible=vScrollbarVisible;

			/* Notify about property change */
			g_object_notify_by_pspec(G_OBJECT(self), XfdashboardViewpadProperties[PROP_VSCROLLBAR_VISIBLE]);
		}

		/* Do not allocate any widget and return from here */
		return;
	}

	/* Initialize largest possible allocation for view in viewpad, i.e. the
	 * passed width and height when no scrollbars are visible.
	 */
	viewWidth=inAllocation->width;
	viewHeight=inAllocation->height;

	/* Get real size of active view to show. The real size is used to determine
	 * scroll bar visibility if policy is automatic.
	 */
	viewFitMode=xfdashboard_view_get_view_fit_mode(priv->activeView);
	switch(viewFitMode)
	{
		case XFDASHBOARD_VIEW_FIT_MODE_BOTH:
			viewNaturalSize.width=viewWidth;
			viewNaturalSize.height=viewHeight;
			break;

		case XFDASHBOARD_VIEW_FIT_MODE_HORIZONTAL:
			viewNaturalSize.width=viewWidth;
			gtk_widget_measure(GTK_WIDGET(priv->activeView),
								GTK_ORIENTATION_VERTICAL,
								viewNaturalSize.width,
								NULL, &viewNaturalSize.height,
								NULL, NULL);
			break;

		case XFDASHBOARD_VIEW_FIT_MODE_VERTICAL:
			viewNaturalSize.height=viewHeight;
			gtk_widget_measure(GTK_WIDGET(priv->activeView),
								GTK_ORIENTATION_HORIZONTAL,
								viewNaturalSize.height,
								NULL, &viewNaturalSize.width,
								NULL, NULL);
			break;

		default:
			gtk_widget_get_preferred_size(GTK_WIDGET(priv->activeView), NULL, &viewNaturalSize);
			break;
	}

	/* Determine visibility of scroll bars */
	hScrollbarVisible=FALSE;
	if(priv->hScrollbarPolicy==GTK_POLICY_ALWAYS ||
		(priv->hScrollbarPolicy==GTK_POLICY_AUTOMATIC && viewNaturalSize.width>viewWidth))
	{
		hScrollbarVisible=TRUE;
	}
	if(viewFitMode==XFDASHBOARD_VIEW_FIT_MODE_HORIZONTAL ||
		viewFitMode==XFDASHBOARD_VIEW_FIT_MODE_BOTH)
	{
		hScrollbarVisible=FALSE;
	}

	vScrollbarVisible=FALSE;
	if(priv->vScrollbarPolicy==GTK_POLICY_ALWAYS ||
		(priv->vScrollbarPolicy==GTK_POLICY_AUTOMATIC && viewNaturalSize.height>viewHeight))
	{
		vScrollbarVisible=TRUE;
	}
	if(viewFitMode==XFDASHBOARD_VIEW_FIT_MODE_VERTICAL ||
		viewFitMode==XFDASHBOARD_VIEW_FIT_MODE_BOTH)
	{
		vScrollbarVisible=FALSE;
	}

	/* Set allocation for visible scroll bars and also update view sizes
	 * depending on visible scrollbars.
	 */
	vScrollbarWidth=0;
	vScrollbarHeight=viewHeight;
	gtk_widget_measure(GTK_WIDGET(priv->vScrollbar),
						GTK_ORIENTATION_HORIZONTAL,
						-1,
						NULL, &vScrollbarWidth,
						NULL, NULL);

	hScrollbarWidth=viewWidth;
	hScrollbarHeight=0;
	gtk_widget_measure(GTK_WIDGET(priv->hScrollbar),
						GTK_ORIENTATION_VERTICAL,
						-1,
						NULL, &hScrollbarHeight,
						NULL, NULL);

	if(hScrollbarVisible && vScrollbarVisible)
	{
		vScrollbarHeight-=hScrollbarHeight;
		hScrollbarWidth-=vScrollbarWidth;
	}

	if(vScrollbarVisible)
	{
		allocation.x=inAllocation->x+(viewWidth-vScrollbarWidth);
		allocation.y=inAllocation->y;
		allocation.width=vScrollbarWidth;
		allocation.height=vScrollbarHeight;

		gtk_widget_size_allocate(priv->vScrollbar, &allocation, inBaseline);

		/* Reduce visible view width (used for clip) by width of vertical
		 * scrollbar.
		 */
		viewWidth-=vScrollbarWidth;
		viewNaturalSize.width-=vScrollbarWidth;
	}

	if(hScrollbarVisible)
	{
		allocation.x=inAllocation->x;
		allocation.y=inAllocation->y+(viewHeight-hScrollbarHeight);
		allocation.width=hScrollbarWidth;
		allocation.height=hScrollbarHeight;

		gtk_widget_size_allocate(priv->hScrollbar, &allocation, inBaseline);

		/* Reduce visible view height (used for clip) by height of horizontal
		 * scrollbar.
		 */
		viewHeight-=vScrollbarWidth;
		viewNaturalSize.height-=hScrollbarHeight;
	}

	/* Update scrollbar ranges before setting allocation of active view */
	xfdashboard_scrollbar_set_range(XFDASHBOARD_SCROLLBAR(priv->hScrollbar), viewNaturalSize.width);
	xfdashboard_scrollbar_set_range(XFDASHBOARD_SCROLLBAR(priv->vScrollbar), viewNaturalSize.height);

	/* Set allocation and clip of active view */
	clip.x=allocation.x=0;
	if(hScrollbarVisible)
	{
		clip.x=xfdashboard_scrollbar_get_value(XFDASHBOARD_SCROLLBAR(priv->hScrollbar));
		allocation.x-=clip.x;
	}

	clip.y=allocation.y=0;
	if(vScrollbarVisible)
	{
		clip.y=xfdashboard_scrollbar_get_value(XFDASHBOARD_SCROLLBAR(priv->vScrollbar));
		allocation.y-=clip.y;
	}

	clip.width=viewWidth;
	allocation.width=viewNaturalSize.width;

	clip.height=viewHeight;
	allocation.height=viewNaturalSize.height;

	clip.x+=inAllocation->x;
	clip.y+=inAllocation->y;
	xfdashboard_actor_set_clip(XFDASHBOARD_ACTOR(priv->activeView), &clip);

	allocation.x+=inAllocation->x;
	allocation.y+=inAllocation->y;
	gtk_widget_size_allocate(GTK_WIDGET(priv->activeView), &allocation, inBaseline);

	/* Only set scrollbar visibility if it changes */
	if(priv->hScrollbarVisible!=hScrollbarVisible)
	{
		/* Set new value */
		priv->hScrollbarVisible=hScrollbarVisible;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardViewpadProperties[PROP_HSCROLLBAR_VISIBLE]);
	}

	if(priv->vScrollbarVisible!=vScrollbarVisible)
	{
		/* Set new value */
		priv->vScrollbarVisible=vScrollbarVisible;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardViewpadProperties[PROP_VSCROLLBAR_VISIBLE]);
	}
}

/* Get preferred width */
static void _xfdashboard_viewpad_get_preferred_width(XfdashboardActor *inActor,
														gint inForHeight,
														gint *outMinWidth,
														gint *outNaturalWidth)
{
	gint							minWidth, naturalWidth;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(inActor));
	g_return_if_fail(inForHeight>=-1);

	/* Do not set any minimum or natural sizes. The parent actor is responsible
	 * to set this actor's sizes as viewport.
	 */
	minWidth=naturalWidth=0;

	/* Store sizes computed */
	if(outMinWidth) *outMinWidth=minWidth;
	if(outNaturalWidth) *outNaturalWidth=naturalWidth;
}

/* Get preferred height */
static void _xfdashboard_viewpad_get_preferred_height(XfdashboardActor *inActor,
														gint inForWidth,
														gint *outMinHeight,
														gint *outNaturalHeight)
{
	gint							minHeight, naturalHeight;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(inActor));
	g_return_if_fail(inForWidth>=-1);

	/* Do not set any minimum or natural sizes. The parent actor is responsible
	 * to set this actor's sizes as viewport.
	 */
	minHeight=naturalHeight=0;

	/* Store sizes computed */
	if(outMinHeight) *outMinHeight=minHeight;
	if(outNaturalHeight) *outNaturalHeight=naturalHeight;
}

/* Snapshot the children of this widget */
static void _xfdashboard_viewpad_snapshot_children(XfdashboardActor *inActor,
													GtkSnapshot *inSnapshot)
{
	XfdashboardViewpad			*self;
	XfdashboardViewpadPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_VIEWPAD(inActor));
	g_return_if_fail(GTK_IS_SNAPSHOT(inSnapshot));

	self=XFDASHBOARD_VIEWPAD(inActor);
	priv=self->priv;

	/* Snapshot active view */
	if(priv->activeView)
	{
		gtk_widget_snapshot_child(GTK_WIDGET(self), GTK_WIDGET(priv->activeView), inSnapshot);
	}

	/* Snapshot visible scrollbars and keep them above active view
	 * (just in case).
	 */
	if(priv->hScrollbarVisible)
	{
		gtk_widget_snapshot_child(GTK_WIDGET(self), GTK_WIDGET(priv->hScrollbar), inSnapshot);
	}

	if(priv->vScrollbarVisible)
	{
		gtk_widget_snapshot_child(GTK_WIDGET(self), GTK_WIDGET(priv->vScrollbar), inSnapshot);
	}
}


/* IMPLEMENTATION: GtkWidget */

// TODO: /* Show this actor and the current active view */
// TODO: static void _xfdashboard_viewpad_show(ClutterActor *self)
// TODO: {
	// TODO: XfdashboardViewpadPrivate	*priv=XFDASHBOARD_VIEWPAD(self)->priv;
	// TODO: ClutterActorClass			*actorClass=CLUTTER_ACTOR_CLASS(xfdashboard_viewpad_parent_class);

	// TODO: /* Only show active view again */
	// TODO: if(priv->activeView) clutter_actor_show(CLUTTER_ACTOR(priv->activeView));

	// TODO: /* Call parent's class show method */
	// TODO: if(actorClass->show) actorClass->show(self);
// TODO: }


/* IMPLEMENTATION: Interface XfdashboardFocusable */

/* Determine if actor can get the focus */
static gboolean _xfdashboard_viewpad_focusable_can_focus(XfdashboardFocusable *inFocusable)
{
	XfdashboardViewpad			*self;
	XfdashboardViewpadPrivate	*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_VIEWPAD(inFocusable), FALSE);

	self=XFDASHBOARD_VIEWPAD(inFocusable);
	priv=self->priv;

	/* If it is the first time this viewpad is checked to be focusable, iterate
	 * through all registered views (so far) and check each view to be focusable.
	 * If a view is focusable, register it to the focus manager but ask focus
	 * manager to insert the view after this viewpad to keep the order, i.e.
	 * the focus manager will always first check this viewpad and then each
	 * registered view.
	 * If this is the first time this viewpad is checked for its focusability is
	 * determined by by checking if the "do-register-view" flag is still not set.
	 */
	if(!priv->doRegisterFocusableViews)
	{
		XfdashboardFocusManager		*focusManager;
		GtkWidget					*child;

		/* Get focus manager */
		focusManager=xfdashboard_core_get_focus_manager(NULL);

		/* Iterate through children of this viewpad and register each focusable view found */
		for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
		{
			/* Skip children that are not a view */
			if(!XFDASHBOARD_IS_VIEW(child)) continue;

			/* If view is focusable, register it to focus manager but insert the
			 * child after this viewpad.
			 */
			if(XFDASHBOARD_IS_FOCUSABLE(child))
			{
				xfdashboard_focus_manager_register_after(focusManager,
															XFDASHBOARD_FOCUSABLE(child),
															XFDASHBOARD_FOCUSABLE(self));
			}
		}

		/* Release allocated resources */
		if(focusManager) g_object_unref(focusManager);

		/* Set flag that this viewpad was checked focusability and does not need
		 * to be done again in this functions. But this flag also causes that
		 * each newly added view will be registered immediately to the focus
		 * manager and the same way as it was done here.
		 */
		priv->doRegisterFocusableViews=TRUE;
	}

	/* This viewpad cannot be focused. It is only registered at focus manager as
	 * a placeholder to register focusable views just after this viewpad to keep
	 * order of focusable actors.
	 */
	return(FALSE);
}

/* Interface initialization
 * Set up default functions
 */
void _xfdashboard_viewpad_focusable_iface_init(XfdashboardFocusableInterface *iface)
{
	iface->can_focus=_xfdashboard_viewpad_focusable_can_focus;
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_viewpad_dispose(GObject *inObject)
{
	XfdashboardViewpad			*self=XFDASHBOARD_VIEWPAD(inObject);
	XfdashboardViewpadPrivate	*priv=self->priv;

	/* Prevent further registers of views */
	priv->doRegisterFocusableViews=FALSE;

	/* Deactivate current view */
	if(priv->activeView) _xfdashboard_viewpad_activate_view(self, NULL);

	/* Disconnect signals handlers */
	if(priv->viewManager)
	{
		g_signal_handlers_disconnect_by_data(priv->viewManager, self);
		g_object_unref(priv->viewManager);
		priv->viewManager=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_viewpad_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_viewpad_set_property(GObject *inObject,
												guint inPropID,
												const GValue *inValue,
												GParamSpec *inSpec)
{
	XfdashboardViewpad		*self=XFDASHBOARD_VIEWPAD(inObject);
	
	switch(inPropID)
	{
		case PROP_SPACING:
			xfdashboard_viewpad_set_spacing(self, g_value_get_int(inValue));
			break;

		case PROP_HSCROLLBAR_POLICY:
			xfdashboard_viewpad_set_horizontal_scrollbar_policy(self, (GtkPolicyType)g_value_get_enum(inValue));
			break;

		case PROP_VSCROLLBAR_POLICY:
			xfdashboard_viewpad_set_vertical_scrollbar_policy(self, (GtkPolicyType)g_value_get_enum(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_viewpad_get_property(GObject *inObject,
												guint inPropID,
												GValue *outValue,
												GParamSpec *inSpec)
{
	XfdashboardViewpad		*self=XFDASHBOARD_VIEWPAD(inObject);

	switch(inPropID)
	{
		case PROP_SPACING:
			g_value_set_int(outValue, self->priv->spacing);
			break;

		case PROP_ACTIVE_VIEW:
			g_value_set_object(outValue, self->priv->activeView);
			break;

		case PROP_HSCROLLBAR_POLICY:
			g_value_set_enum(outValue, self->priv->hScrollbarPolicy);
			break;

		case PROP_HSCROLLBAR_VISIBLE:
			g_value_set_boolean(outValue, self->priv->hScrollbarVisible);
			break;

		case PROP_VSCROLLBAR_POLICY:
			g_value_set_enum(outValue, self->priv->vScrollbarPolicy);
			break;

		case PROP_VSCROLLBAR_VISIBLE:
			g_value_set_boolean(outValue, self->priv->vScrollbarVisible);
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
static void xfdashboard_viewpad_class_init(XfdashboardViewpadClass *klass)
{
	XfdashboardActorClass	*actorClass=XFDASHBOARD_ACTOR_CLASS(klass);
	// TODO: GtkWidgetClass			*widgetClass=GTK_WIDGET_CLASS(klass);
	GObjectClass			*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	gobjectClass->set_property=_xfdashboard_viewpad_set_property;
	gobjectClass->get_property=_xfdashboard_viewpad_get_property;
	gobjectClass->dispose=_xfdashboard_viewpad_dispose;

	// TODO: widgetClass->show=_xfdashboard_viewpad_show;

	actorClass->allocate=_xfdashboard_viewpad_allocate;
	actorClass->get_preferred_width=_xfdashboard_viewpad_get_preferred_width;
	actorClass->get_preferred_height=_xfdashboard_viewpad_get_preferred_height;
	actorClass->snapshot_children=_xfdashboard_viewpad_snapshot_children;

	/* Define properties */
	XfdashboardViewpadProperties[PROP_SPACING]=
		g_param_spec_int("spacing",
							"Spacing",
							"The spacing between views and scrollbars",
							0, G_MAXINT,
							0,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	XfdashboardViewpadProperties[PROP_ACTIVE_VIEW]=
		g_param_spec_object("active-view",
								"Active view",
								"The current active view in viewpad",
								XFDASHBOARD_TYPE_VIEW,
								G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

	XfdashboardViewpadProperties[PROP_HSCROLLBAR_VISIBLE]=
		g_param_spec_boolean("horizontal-scrollbar-visible",
								"Horizontal scrollbar visibility",
								"This flag indicates if horizontal scrollbar is visible",
								FALSE,
								G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

	XfdashboardViewpadProperties[PROP_HSCROLLBAR_POLICY]=
		g_param_spec_enum("horizontal-scrollbar-policy",
							"Horizontal scrollbar policy",
							"The policy for horizontal scrollbar controlling when it is displayed",
							GTK_TYPE_POLICY_TYPE,
							GTK_POLICY_AUTOMATIC,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	XfdashboardViewpadProperties[PROP_VSCROLLBAR_VISIBLE]=
		g_param_spec_boolean("vertical-scrollbar-visible",
								"Vertical scrollbar visibility",
								"This flag indicates if vertical scrollbar is visible",
								FALSE,
								G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

	XfdashboardViewpadProperties[PROP_VSCROLLBAR_POLICY]=
		g_param_spec_enum("vertical-scrollbar-policy",
							"Vertical scrollbar policy",
							"The policy for vertical scrollbar controlling when it is displayed",
							GTK_TYPE_POLICY_TYPE,
							GTK_POLICY_AUTOMATIC,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardViewpadProperties);

	/* Define stylable properties */
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardViewpadProperties[PROP_SPACING]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardViewpadProperties[PROP_HSCROLLBAR_POLICY]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardViewpadProperties[PROP_VSCROLLBAR_POLICY]);

	/* Define signals */
	XfdashboardViewpadSignals[SIGNAL_VIEW_ADDED]=
		g_signal_new("view-added",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardViewpadClass, view_added),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__OBJECT,
						G_TYPE_NONE,
						1,
						XFDASHBOARD_TYPE_VIEW);

	XfdashboardViewpadSignals[SIGNAL_VIEW_REMOVED]=
		g_signal_new("view-removed",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardViewpadClass, view_removed),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__OBJECT,
						G_TYPE_NONE,
						1,
						XFDASHBOARD_TYPE_VIEW);

	XfdashboardViewpadSignals[SIGNAL_VIEW_ACTIVATING]=
		g_signal_new("view-activating",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardViewpadClass, view_activating),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__OBJECT,
						G_TYPE_NONE,
						1,
						XFDASHBOARD_TYPE_VIEW);

	XfdashboardViewpadSignals[SIGNAL_VIEW_ACTIVATED]=
		g_signal_new("view-activated",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardViewpadClass, view_activated),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__OBJECT,
						G_TYPE_NONE,
						1,
						XFDASHBOARD_TYPE_VIEW);

	XfdashboardViewpadSignals[SIGNAL_VIEW_DEACTIVATING]=
		g_signal_new("view-deactivating",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardViewpadClass, view_deactivating),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__OBJECT,
						G_TYPE_NONE,
						1,
						XFDASHBOARD_TYPE_VIEW);

	XfdashboardViewpadSignals[SIGNAL_VIEW_DEACTIVATED]=
		g_signal_new("view-deactivated",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardViewpadClass, view_deactivated),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__OBJECT,
						G_TYPE_NONE,
						1,
						XFDASHBOARD_TYPE_VIEW);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_viewpad_init(XfdashboardViewpad *self)
{
	XfdashboardViewpadPrivate	*priv;
	GList						*views, *viewEntry;
	GtkEventController			*controller;

	priv=self->priv=xfdashboard_viewpad_get_instance_private(self);

	/* Set up default values */
	priv->viewManager=xfdashboard_core_get_view_manager(NULL);
	priv->activeView=NULL;
	priv->spacing=0;
	priv->hScrollbarVisible=FALSE;
	priv->hScrollbarPolicy=GTK_POLICY_AUTOMATIC;
	priv->vScrollbarVisible=FALSE;
	priv->vScrollbarPolicy=GTK_POLICY_AUTOMATIC;
	priv->scrollbarUpdateID=0;
	priv->doRegisterFocusableViews=FALSE;

	/* Set up this actor */
	gtk_widget_set_sensitive(GTK_WIDGET(self), TRUE);

	controller=gtk_event_controller_scroll_new(GTK_EVENT_CONTROLLER_SCROLL_BOTH_AXES);
	g_signal_connect_swapped(controller, "scroll-begin", G_CALLBACK(_xfdashboard_viewpad_on_scroll_begin), self);
	g_signal_connect_swapped(controller, "scroll", G_CALLBACK(_xfdashboard_viewpad_on_scroll_event), self);
	g_signal_connect_swapped(controller, "scroll-end", G_CALLBACK(_xfdashboard_viewpad_on_scroll_end), self);
	gtk_widget_add_controller(GTK_WIDGET(self), controller);

	/* Set up child actors */
	priv->hScrollbar=xfdashboard_scrollbar_new(GTK_ORIENTATION_HORIZONTAL);
	xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), priv->hScrollbar);

	priv->vScrollbar=xfdashboard_scrollbar_new(GTK_ORIENTATION_VERTICAL);
	xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), priv->vScrollbar);

	/* Create instance of each registered view type and add it to this actor
	 * and connect signals
	 */
	views=viewEntry=xfdashboard_view_manager_get_registered(priv->viewManager);
	for(; viewEntry; viewEntry=g_list_next(viewEntry))
	{
		const gchar				*viewID;

		viewID=(const gchar*)viewEntry->data;
		_xfdashboard_viewpad_add_view(self, viewID);
	}
	g_list_free_full(views, g_free);

	g_signal_connect_swapped(priv->viewManager, "registered", G_CALLBACK(_xfdashboard_viewpad_on_view_registered), self);
	g_signal_connect_swapped(priv->viewManager, "unregistered", G_CALLBACK(_xfdashboard_viewpad_on_view_unregistered), self);
}


/* IMPLEMENTATION: Public API */

/* Create new instance */
GtkWidget* xfdashboard_viewpad_new(void)
{
	return(GTK_WIDGET(g_object_new(XFDASHBOARD_TYPE_VIEWPAD, NULL)));
}

/* Get/set spacing */
gint xfdashboard_viewpad_get_spacing(XfdashboardViewpad *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_VIEWPAD(self), 0);

	return(self->priv->spacing);
}

void xfdashboard_viewpad_set_spacing(XfdashboardViewpad *self, gint inSpacing)
{
	XfdashboardViewpadPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_VIEWPAD(self));
	g_return_if_fail(inSpacing>=0);

	priv=self->priv;

	/* Only set value if it changes */
	if(inSpacing!=priv->spacing)
	{
		/* Set new value */
		priv->spacing=inSpacing;
		gtk_widget_queue_resize(GTK_WIDGET(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardViewpadProperties[PROP_SPACING]);
	}
}

/* Get list of views */
GList* xfdashboard_viewpad_get_views(XfdashboardViewpad *self)
{
	GtkWidget					*child;
	GList						*list;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEWPAD(self), NULL);

	list=NULL;

	/* Iterate through children and create list of views */
	for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Check if child is a view and add to list */
		if(XFDASHBOARD_IS_VIEW(child)) list=g_list_prepend(list, child);
	}
	list=g_list_reverse(list);

	return(list);
}

/* Determine if viewpad contains requested view */
gboolean xfdashboard_viewpad_has_view(XfdashboardViewpad *self, XfdashboardView *inView)
{
	GtkWidget					*child;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEWPAD(self), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_VIEW(inView), FALSE);

	/* Iterate through children and check if child is requested view */
	for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
	{
		if(XFDASHBOARD_IS_VIEW(child) &&
			XFDASHBOARD_VIEW(child)==inView)
		{
			return(TRUE);
		}
	}

	/* If we get here the requested view could not be found
	 * so return FALSE.
	 */
	return(FALSE);
}

/* Find view by type */
XfdashboardView* xfdashboard_viewpad_find_view_by_type(XfdashboardViewpad *self, GType inType)
{
	GtkWidget					*child;
	XfdashboardView				*view;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEWPAD(self), NULL);

	view=NULL;

	/* Iterate through children and create list of views */
	for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); !view && child; child=gtk_widget_get_next_sibling(child))
	{
		/* Check if child is a view and of type looking for */
		if(XFDASHBOARD_IS_VIEW(child)==TRUE &&
			G_OBJECT_TYPE(child)==inType)
		{
			view=XFDASHBOARD_VIEW(child);
		}
	}

	/* Return view found which may be NULL if no view of requested type was found */
	return(view);
}

/* Find view by ID */
XfdashboardView* xfdashboard_viewpad_find_view_by_id(XfdashboardViewpad *self, const gchar *inID)
{
	GtkWidget					*child;
	XfdashboardView				*view;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEWPAD(self), NULL);
	g_return_val_if_fail(inID && *inID, NULL);

	view=NULL;

	/* Iterate through children and lookup view matching requested name */
	for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); !view && child; child=gtk_widget_get_next_sibling(child))
	{
		/* Check if child is a view and its internal name matches requested name */
		if(XFDASHBOARD_IS_VIEW(child)==TRUE &&
			xfdashboard_view_has_id(XFDASHBOARD_VIEW(child), inID))
		{
			view=XFDASHBOARD_VIEW(child);
		}
	}

	/* Return view found which may be NULL if no view of requested type was found */
	return(view);
}

/* Get/set active view */
XfdashboardView* xfdashboard_viewpad_get_active_view(XfdashboardViewpad *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_VIEWPAD(self), NULL);

	return(self->priv->activeView);
}

void xfdashboard_viewpad_set_active_view(XfdashboardViewpad *self, XfdashboardView *inView)
{
	XfdashboardViewpadPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_VIEWPAD(self));
	g_return_if_fail(XFDASHBOARD_IS_VIEW(inView));

	priv=self->priv;

	/* Only activate view if it changes */
	if(priv->activeView!=inView) _xfdashboard_viewpad_activate_view(self, inView);
}

/* Get/set scroll bar visibility */
gboolean xfdashboard_viewpad_get_horizontal_scrollbar_visible(XfdashboardViewpad *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_VIEWPAD(self), FALSE);

	return(self->priv->hScrollbarVisible);
}

gboolean xfdashboard_viewpad_get_vertical_scrollbar_visible(XfdashboardViewpad *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_VIEWPAD(self), FALSE);

	return(self->priv->vScrollbarVisible);
}

/* Get/set scroll bar policy */
GtkPolicyType xfdashboard_viewpad_get_horizontal_scrollbar_policy(XfdashboardViewpad *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_VIEWPAD(self), GTK_POLICY_AUTOMATIC);

	return(self->priv->hScrollbarPolicy);
}

void xfdashboard_viewpad_set_horizontal_scrollbar_policy(XfdashboardViewpad *self, GtkPolicyType inPolicy)
{
	XfdashboardViewpadPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_VIEWPAD(self));

	priv=self->priv;

	/* Only set new value if it differs from current value */
	if(priv->hScrollbarPolicy!=inPolicy)
	{
		/* Set new value */
		priv->hScrollbarPolicy=inPolicy;
		gtk_widget_queue_resize(GTK_WIDGET(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardViewpadProperties[PROP_HSCROLLBAR_POLICY]);
	}
}

GtkPolicyType xfdashboard_viewpad_get_vertical_scrollbar_policy(XfdashboardViewpad *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_VIEWPAD(self), GTK_POLICY_AUTOMATIC);

	return(self->priv->vScrollbarPolicy);
}

void xfdashboard_viewpad_set_vertical_scrollbar_policy(XfdashboardViewpad *self, GtkPolicyType inPolicy)
{
	XfdashboardViewpadPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_VIEWPAD(self));

	priv=self->priv;

	/* Only set new value if it differs from current value */
	if(priv->vScrollbarPolicy!=inPolicy)
	{
		/* Set new value */
		priv->vScrollbarPolicy=inPolicy;
		gtk_widget_queue_resize(GTK_WIDGET(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardViewpadProperties[PROP_VSCROLLBAR_POLICY]);
	}
}
