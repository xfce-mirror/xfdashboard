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

/**
 * SECTION:viewoad
 * @short_description: A viewpad managing views
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardViewpad is an actor to manage and show all registered views at
 * #XfdashboardViewManager.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/viewpad.h>

#include <glib/gi18n-lib.h>
#include <gtk/gtk.h>
#include <math.h>

#include <libxfdashboard/core.h>
#include <libxfdashboard/enums.h>
#include <libxfdashboard/scrollbar.h>
#include <libxfdashboard/stylable.h>
#include <libxfdashboard/types.h>
#include <libxfdashboard/utils.h>
#include <libxfdashboard/view-embeddable.h>
#include <libxfdashboard/view-manager.h>
#include <libxfdashboard/debug.h>


/* Define this class in GObject system */
static void _xfdashboard_viewpad_focusable_iface_init(XfdashboardFocusableInterface *iface);
static void _xfdashboard_viewpad_view_embeddable_iface_init(XfdashboardViewEmbeddableInterface *iface);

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
						G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_FOCUSABLE, _xfdashboard_viewpad_focusable_iface_init)
						G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_VIEW_EMBEDDABLE, _xfdashboard_viewpad_view_embeddable_iface_init))

/* Properties */
enum
{
	PROP_0,

	PROP_ACTIVE_VIEW,

	PROP_SPACING,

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
	GdkRectangle				clip;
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
	focusManager=xfdashboard_core_get_focus_manager();

	/* Deactivate current view */
	if(priv->activeView)
	{
		/* Determine if the current active view has the focus */
		hasFocus=xfdashboard_focus_manager_has_focus(focusManager, XFDASHBOARD_FOCUSABLE(priv->activeView));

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
		if(xfdashboard_actor_has_clip(XFDASHBOARD_ACTOR(priv->activeView)) &&
			xfdashboard_actor_get_clip(XFDASHBOARD_ACTOR(priv->activeView), &clip))
		{
			x=clip.x;
			y=clip.y;
		}
		xfdashboard_scrollbar_set_value(XFDASHBOARD_SCROLLBAR(priv->hScrollbar), x);
		xfdashboard_scrollbar_set_value(XFDASHBOARD_SCROLLBAR(priv->vScrollbar), y);
		gtk_widget_set_visible(GTK_WIDGET(priv->activeView), TRUE);
		XFDASHBOARD_DEBUG(self, ACTOR,
							"Activated view %s",
							G_OBJECT_TYPE_NAME(priv->activeView));

		g_signal_emit_by_name(priv->activeView, "activated", &signalResult);
		g_signal_emit(self, XfdashboardViewpadSignals[SIGNAL_VIEW_ACTIVATED], 0, priv->activeView);

		/* Set focus to new active view if this viewpad has the focus */
		if(hasFocus)
		{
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
		if(newFocusable)
		{
			xfdashboard_focus_manager_set_focus(focusManager, newFocusable);
			XFDASHBOARD_DEBUG(self, ACTOR,
								"Viewpad has focus but no view is active so move focus to next focusable actor of type '%s'",
								G_OBJECT_TYPE_NAME(newFocusable));
		}
	}

	/* Notify about property change */
	g_object_notify_by_pspec(G_OBJECT(self), XfdashboardViewpadProperties[PROP_ACTIVE_VIEW]);
	xfdashboard_view_embeddable_active_view_changed(XFDASHBOARD_VIEW_EMBEDDABLE(self));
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


/* Determine if scrolling is needed to get requested actor visible in viewpad
 * and return the distance in x and y direction if scrolling is needed.
 */
static gboolean _xfdashboard_viewpad_needs_scrolling_for_child_in_view(XfdashboardViewpad *self,
																	XfdashboardView *inView,
																	GtkWidget *inChild,
																	gint *outScrollX,
																	gint *outScrollY)
{
	XfdashboardViewpadPrivate	*priv;
	graphene_rect_t				viewpadBounds;
	graphene_rect_t				viewportBounds;
	graphene_rect_t				childBounds;
	graphene_point_t			point;
	graphene_point_t			viewportPoint;
	XfdashboardCorners			needScrolling;
	XfdashboardCorners			fullyFitCorners;
	gfloat						distance;
	gfloat						shortestDistance;
	gfloat						scrollX, scrollY;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEWPAD(self), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_VIEW(inView), FALSE);
	g_return_val_if_fail(GTK_IS_WIDGET(inChild), FALSE);

	priv=self->priv;
	needScrolling=XFDASHBOARD_CORNERS_NONE;
	fullyFitCorners=XFDASHBOARD_CORNERS_NONE;
	shortestDistance=
	scrollX=scrollY=0.0f;

	/* Check if view would fit into this viewpad completely, then there is no
	 * need to scroll.
	 */
	graphene_rect_init(&viewpadBounds,
						xfdashboard_actor_get_padding_left(XFDASHBOARD_ACTOR(self)),
						xfdashboard_actor_get_padding_top(XFDASHBOARD_ACTOR(self)),
						gtk_widget_get_width(GTK_WIDGET(self))-xfdashboard_actor_get_padding_left(XFDASHBOARD_ACTOR(self))-xfdashboard_actor_get_padding_right(XFDASHBOARD_ACTOR(self)),
						gtk_widget_get_height(GTK_WIDGET(self))-xfdashboard_actor_get_padding_top(XFDASHBOARD_ACTOR(self))-xfdashboard_actor_get_padding_bottom(XFDASHBOARD_ACTOR(self)));

	if(gtk_widget_compute_bounds(GTK_WIDGET(inView), GTK_WIDGET(self), &viewportBounds) &&
		graphene_rect_contains_rect(&viewpadBounds, &viewportBounds))
	{
		return(FALSE);
	}

	/* Get position and size of clipped/transformed view - the viewport*/
	if(inView==priv->activeView)
	{
		graphene_rect_init(&viewportBounds,
							xfdashboard_scrollbar_get_value(XFDASHBOARD_SCROLLBAR(priv->hScrollbar)),
							xfdashboard_scrollbar_get_value(XFDASHBOARD_SCROLLBAR(priv->vScrollbar)),
							graphene_rect_get_width(&viewpadBounds),
							graphene_rect_get_height(&viewpadBounds));
	}
		else
		{
			GdkRectangle		clip;

			clip.x=0;
			clip.y=0;
			clip.width=gtk_widget_get_width(GTK_WIDGET(inView));
			clip.height=gtk_widget_get_height(GTK_WIDGET(inView));

			if(xfdashboard_actor_has_clip(XFDASHBOARD_ACTOR(inView)))
			{
				xfdashboard_actor_get_clip(XFDASHBOARD_ACTOR(inView), &clip);
			}

			graphene_rect_init(&viewportBounds,
								clip.x,
								clip.y,
								clip.width,
								clip.height);
		}

	/* Get bounds of child in view in view coordinates and check if it fully
	 * fits into current viewport of view.
	 */
	if(!gtk_widget_compute_bounds(GTK_WIDGET(inChild), GTK_WIDGET(inView), &childBounds))
	{
		childBounds=GRAPHENE_RECT_INIT_ZERO;
	}

	if(graphene_rect_contains_rect(&viewportBounds, &childBounds)) return(FALSE);

	/* From this point on we know that scrolling is needed and we can return
	 * TRUE from this point on. Only perform the next calculations if the caller
	 * is interested in the scroll positions, otherwise just return TRUE here.
	 */
	if(!outScrollX && !outScrollY) return(TRUE);

	/* Determine corners of child which do not fit into viewport. In addition
	 * we will also determine the shortest distance of all corners of the child,
	 * which do not fit, to their corresponding corner of current viewport, i.e.
	 * get distance from top-left corner of child (if it does not fit) to the
	 * top-left corner of viewport and the top-right corner of child to the
	 * top-right corner of viewport and so on. The corner with the* shortest
	 * distance, sets the new points which we need to scroll to, i.e. the
	 * top-left corner set XFDASHBOARD_CORNERS_TOP and XFDASHBOARD_CORNERS_LEFT
	 * and bottom-right corner set then XFDASHBOARD_CORNERS_BOTTOM and
	 * XFDASHBOARD_CORNERS_RIGHT etc.
	 */
	shortestDistance=-1.0f;

	graphene_rect_get_top_left(&childBounds, &point);
	if(!graphene_rect_contains_point(&viewportBounds, &point)) 
	{
		/* Set corner which does not fit into viewport */
		needScrolling|=XFDASHBOARD_CORNERS_TOP_LEFT;

		/* Get distance to corresponding corner of viewport and if it is the
		 * shortest distance we found so far, set the corners to scroll to.
		 */
		graphene_rect_get_top_left(&viewportBounds, &viewportPoint);
		distance=graphene_point_distance(&point, &viewportPoint, NULL, NULL);
		if(shortestDistance<0.0f || distance<shortestDistance)
		{
			shortestDistance=distance;
			fullyFitCorners=XFDASHBOARD_CORNERS_TOP | XFDASHBOARD_CORNERS_LEFT;
		}
	}

	graphene_rect_get_top_right(&childBounds, &point);
	if(!graphene_rect_contains_point(&viewportBounds, &point)) 
	{
		/* Set corner which does not fit into viewport */
		needScrolling|=XFDASHBOARD_CORNERS_TOP_RIGHT;

		/* Get distance to corresponding corner of viewport and if it is the
		 * shortest distance we found so far, set the corners to scroll to.
		 */
		graphene_rect_get_top_right(&viewportBounds, &viewportPoint);
		distance=graphene_point_distance(&point, &viewportPoint, NULL, NULL);
		if(shortestDistance<0.0f || distance<shortestDistance)
		{
			shortestDistance=distance;
			fullyFitCorners=XFDASHBOARD_CORNERS_TOP | XFDASHBOARD_CORNERS_RIGHT;
		}
	}

	graphene_rect_get_bottom_left(&childBounds, &point);
	if(!graphene_rect_contains_point(&viewportBounds, &point)) 
	{
		/* Set corner which does not fit into viewport */
		needScrolling|=XFDASHBOARD_CORNERS_BOTTOM_LEFT;

		/* Get distance to corresponding corner of viewport and if it is the
		 * shortest distance we found so far, set the corners to scroll to.
		 */
		graphene_rect_get_bottom_left(&viewportBounds, &viewportPoint);
		distance=graphene_point_distance(&point, &viewportPoint, NULL, NULL);
		if(shortestDistance<0.0f || distance<shortestDistance)
		{
			shortestDistance=distance;
			fullyFitCorners=XFDASHBOARD_CORNERS_BOTTOM | XFDASHBOARD_CORNERS_LEFT;
		}
	}

	graphene_rect_get_bottom_right(&childBounds, &point);
	if(!graphene_rect_contains_point(&viewportBounds, &point)) 
	{
		/* Set corner which does not fit into viewport */
		needScrolling|=XFDASHBOARD_CORNERS_BOTTOM_RIGHT;

		/* Get distance to corresponding corner of viewport and if it is the
		 * shortest distance we found so far, set the corners to scroll to.
		 */
		graphene_rect_get_bottom_right(&viewportBounds, &viewportPoint);
		distance=graphene_point_distance(&point, &viewportPoint, NULL, NULL);
		if(shortestDistance<0.0f || distance<shortestDistance)
		{
			shortestDistance=distance;
			fullyFitCorners=XFDASHBOARD_CORNERS_BOTTOM | XFDASHBOARD_CORNERS_RIGHT;
		}
	}

	/* If all corners do not fit into viewport, find the shortest distance to
	 * scroll by checking the distance of each corner of child 
	 */
	if((needScrolling & XFDASHBOARD_CORNERS_ALL)==XFDASHBOARD_CORNERS_ALL)
	{
		needScrolling=fullyFitCorners;
	}

	/* Determine where to scroll to and how far but initialize with current
	 * scroll position.
	 */
	graphene_rect_get_top_left(&viewportBounds, &point);
	scrollX=point.x;
	scrollY=point.y;

	if(needScrolling & XFDASHBOARD_CORNERS_LEFT)
	{
		graphene_rect_get_top_left(&childBounds, &point);
		scrollX=point.x;
	}

	if(needScrolling & XFDASHBOARD_CORNERS_RIGHT)
	{
		graphene_rect_get_bottom_right(&childBounds, &point);
		scrollX=point.x;
		scrollX-=graphene_rect_get_width(&viewportBounds);
		scrollX=MAX(scrollX, 0);
	}

	if(needScrolling & XFDASHBOARD_CORNERS_TOP)
	{
		graphene_rect_get_top_left(&childBounds, &point);
		scrollY=point.y;
	}

	if(needScrolling & XFDASHBOARD_CORNERS_BOTTOM)
	{
		graphene_rect_get_bottom_right(&childBounds, &point);
		scrollY=point.y;
		scrollY-=graphene_rect_get_height(&viewportBounds);
		scrollY=MAX(scrollY, 0);
	}

	/* Store values computed */
	if(outScrollX) *outScrollX=scrollX;
	if(outScrollY) *outScrollY=scrollY;

	/* Return TRUE as scrolling is needed */
	return(TRUE);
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
								"disabled",
								G_CALLBACK(_xfdashboard_viewpad_on_view_disabled),
								self);
	g_signal_connect_swapped(view,
								"enabled",
								G_CALLBACK(_xfdashboard_viewpad_on_view_enabled),
								self);
	g_signal_emit(self, XfdashboardViewpadSignals[SIGNAL_VIEW_ADDED], 0, view);
	xfdashboard_view_embeddable_views_changed(XFDASHBOARD_VIEW_EMBEDDABLE(self));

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
		/* If view is focusable, register it to focus manager but insert the
		 * child after this viewpad.
		 */
		xfdashboard_focus_manager_register_after(xfdashboard_core_get_focus_manager(),
													XFDASHBOARD_FOCUSABLE(view),
													XFDASHBOARD_FOCUSABLE(self));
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
				xfdashboard_view_embeddable_views_changed(XFDASHBOARD_VIEW_EMBEDDABLE(self));
				gtk_widget_unparent(child);
			}
	}

	/* Now activate the first activatable view we found during iteration */
	if(firstActivatableView) _xfdashboard_viewpad_activate_view(self, firstActivatableView);
}

/* Scroll event happened at this actor because it was not handled by any child */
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


/* IMPLEMENTATION: XfdashboardActor */

/* Allocate position and size of actor and its children */
static void _xfdashboard_viewpad_allocate(XfdashboardActor *inActor,
											const GtkAllocation *inAllocation,
											gint inBaseline)
{
	XfdashboardViewpad			*self;
	XfdashboardViewpadPrivate	*priv;
	XfdashboardViewFitMode		viewFitMode;
	GtkRequisition				viewSize;
	GtkRequisition				vScrollbarSize;
	GtkRequisition				hScrollbarSize;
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
	viewSize.width=inAllocation->width;
	viewSize.height=inAllocation->height;

	/* Get real size of active view to show. The real size is used to determine
	 * scroll bar visibility if policy is automatic.
	 */
	viewFitMode=xfdashboard_view_get_view_fit_mode(priv->activeView);
	switch(viewFitMode)
	{
		case XFDASHBOARD_VIEW_FIT_MODE_BOTH:
			viewNaturalSize.width=viewSize.width;
			viewNaturalSize.height=viewSize.height;
			break;

		case XFDASHBOARD_VIEW_FIT_MODE_HORIZONTAL:
			viewNaturalSize.width=viewSize.width;
			gtk_widget_measure(GTK_WIDGET(priv->activeView),
								GTK_ORIENTATION_VERTICAL,
								viewNaturalSize.width,
								NULL, &viewNaturalSize.height,
								NULL, NULL);
			break;

		case XFDASHBOARD_VIEW_FIT_MODE_VERTICAL:
			viewNaturalSize.height=viewSize.height;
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
		(priv->hScrollbarPolicy==GTK_POLICY_AUTOMATIC && viewNaturalSize.width>viewSize.width))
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
		(priv->vScrollbarPolicy==GTK_POLICY_AUTOMATIC && viewNaturalSize.height>viewSize.height))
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
	vScrollbarSize.width=0;
	vScrollbarSize.height=viewSize.height;
	gtk_widget_measure(GTK_WIDGET(priv->vScrollbar),
						GTK_ORIENTATION_HORIZONTAL,
						-1,
						NULL, &vScrollbarSize.width,
						NULL, NULL);

	hScrollbarSize.width=viewSize.width;
	hScrollbarSize.height=0;
	gtk_widget_measure(GTK_WIDGET(priv->hScrollbar),
						GTK_ORIENTATION_VERTICAL,
						-1,
						NULL, &hScrollbarSize.height,
						NULL, NULL);

	if(hScrollbarVisible && vScrollbarVisible)
	{
		vScrollbarSize.height-=hScrollbarSize.height;
		hScrollbarSize.width-=vScrollbarSize.width;
	}

	if(vScrollbarVisible)
	{
		allocation.x=inAllocation->x+(viewSize.width-vScrollbarSize.width);
		allocation.y=inAllocation->y;
		allocation.width=vScrollbarSize.width;
		allocation.height=vScrollbarSize.height;

		gtk_widget_size_allocate(priv->vScrollbar, &allocation, inBaseline);

		/* Reduce visible view width (used for clip) by width of vertical
		 * scrollbar.
		 */
		viewSize.width-=vScrollbarSize.width;
		viewNaturalSize.width-=vScrollbarSize.width;

		/* If view schould fit only horizontally, get the new preferred height
		 * of view as the width has changed because of the scrollbar. It may
		 * happen that the height shrinks instead of getting higher and fits
		 * into the viewpad again which should usually cause the vertical
		 * scrollbar to be hidden as it not neede anymore. But then we would
		 * stick in a loop, so we ignore this case.
		 */
		if(viewFitMode==XFDASHBOARD_VIEW_FIT_MODE_HORIZONTAL)
		{
			gtk_widget_measure(GTK_WIDGET(priv->activeView),
								GTK_ORIENTATION_VERTICAL,
								viewNaturalSize.width,
								NULL, &viewNaturalSize.height,
								NULL, NULL);
		}
	}

	if(hScrollbarVisible)
	{
		allocation.x=inAllocation->x;
		allocation.y=inAllocation->y+(viewSize.height-hScrollbarSize.height);
		allocation.width=hScrollbarSize.width;
		allocation.height=hScrollbarSize.height;

		gtk_widget_size_allocate(priv->hScrollbar, &allocation, inBaseline);

		/* Reduce visible view height (used for clip) by height of horizontal
		 * scrollbar.
		 */
		viewSize.height-=vScrollbarSize.width;
		viewNaturalSize.height-=hScrollbarSize.height;

		/* If view schould fit only vertically, get the new preferred width
		 * of view as the height has changed because of the scrollbar. It may
		 * happen that the width shrinks instead of getting higher and fits
		 * into the viewpad again which should usually cause the horizontal
		 * scrollbar to be hidden as it not neede anymore. But then we would
		 * stick in a loop, so we ignore this case.
		 */
		if(viewFitMode==XFDASHBOARD_VIEW_FIT_MODE_VERTICAL)
		{
			gtk_widget_measure(GTK_WIDGET(priv->activeView),
								GTK_ORIENTATION_HORIZONTAL,
								viewNaturalSize.height,
								NULL, &viewNaturalSize.width,
								NULL, NULL);
		}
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

	clip.width=viewSize.width;
	allocation.width=viewNaturalSize.width;

	clip.height=viewSize.height;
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

/* Show this actor and the current active view */
static void _xfdashboard_viewpad_show(GtkWidget *self)
{
	XfdashboardViewpadPrivate	*priv=XFDASHBOARD_VIEWPAD(self)->priv;
	GtkWidgetClass				*widgetClass=GTK_WIDGET_CLASS(xfdashboard_viewpad_parent_class);

	/* Only show active view again */
	if(priv->activeView)
	{
		gtk_widget_set_visible(GTK_WIDGET(priv->activeView), TRUE);
	}

	/* Call parent's class show method */
	if(widgetClass->show) widgetClass->show(self);
}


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
		focusManager=xfdashboard_core_get_focus_manager();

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


/* IMPLEMENTATION: Interface XfdashboardViewEmbeddable */

/* Get available views */
static GList* _xfdashboard_viewpad_view_embeddable_get_views(XfdashboardViewEmbeddable *inViewEmbeddable)
{
	XfdashboardViewpad			*self;
	GList						*list;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEWPAD(inViewEmbeddable), NULL);

	self=XFDASHBOARD_VIEWPAD(inViewEmbeddable);

	/* Get list of views in this viewpad */
	list=xfdashboard_viewpad_get_views(self);

	/* Return list of views */
	return(list);
}

/* Determine if this view embeddable actor has requested view */
static gboolean _xfdashboard_viewpad_view_embeddable_has_view(XfdashboardViewEmbeddable *inViewEmbeddable,
																XfdashboardView *inView)
{
	XfdashboardViewpad			*self;
	gboolean					result;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEWPAD(inViewEmbeddable), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_VIEW(inView), FALSE);

	self=XFDASHBOARD_VIEWPAD(inViewEmbeddable);

	/* Determine if this viewpad has requested view */
	result=xfdashboard_viewpad_has_view(self, inView);

	/* Return result */
	return(result);
}

/* Get current active view */
static XfdashboardView* _xfdashboard_viewpad_view_embeddable_get_active_view(XfdashboardViewEmbeddable *inViewEmbeddable)
{
	XfdashboardViewpad			*self;
	XfdashboardView				*view;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEWPAD(inViewEmbeddable), NULL);

	self=XFDASHBOARD_VIEWPAD(inViewEmbeddable);

	/* Get active view in this viewpad */
	view=xfdashboard_viewpad_get_active_view(self);

	/* Return active view */
	return(view);
}

/* Set active view at this view embeddable actor to requested view */
static void _xfdashboard_viewpad_view_embeddable_set_active_view(XfdashboardViewEmbeddable *inViewEmbeddable,
																	XfdashboardView *inView)
{
	XfdashboardViewpad			*self;

	g_return_if_fail(XFDASHBOARD_IS_VIEWPAD(inViewEmbeddable));
	g_return_if_fail(XFDASHBOARD_IS_VIEW(inView));

	self=XFDASHBOARD_VIEWPAD(inViewEmbeddable);

	/* Set active view at this viewpad to requested view */
	xfdashboard_viewpad_set_active_view(self, inView);
}

/* Scroll to requested position in view */
static void _xfdashboard_viewpad_view_embeddable_scroll_to(XfdashboardViewEmbeddable *inViewEmbeddable,
															XfdashboardView *inView,
															gint inX,
															gint inY)
{
	XfdashboardViewpad			*self;
	XfdashboardViewpadPrivate	*priv;
	GdkRectangle				clip;

	g_return_if_fail(XFDASHBOARD_IS_VIEWPAD(inViewEmbeddable));
	g_return_if_fail(XFDASHBOARD_IS_VIEW(inView));
	g_return_if_fail(inX>=0);
	g_return_if_fail(inY>=0);

	self=XFDASHBOARD_VIEWPAD(inViewEmbeddable);
	priv=self->priv;

	/* If to-scroll view is the active view in viewpad, just set scrollbar value
	 * to the new ones.
	 */
	if(inView==priv->activeView)
	{
		if(inX>=0) xfdashboard_scrollbar_set_value(XFDASHBOARD_SCROLLBAR(priv->hScrollbar), inX);
		if(inY>=0) xfdashboard_scrollbar_set_value(XFDASHBOARD_SCROLLBAR(priv->vScrollbar), inY);
	}
		/* If to-scroll view is not the active one, update its clipping only */
		else
		{
			if(xfdashboard_actor_has_clip(XFDASHBOARD_ACTOR(inView)))
			{
				xfdashboard_actor_get_clip(XFDASHBOARD_ACTOR(inView), &clip);
				clip.x=inX;
				clip.y=inY;
			}
				else
				{
					clip.x=clip.y=0;
					clip.width=gtk_widget_get_width(GTK_WIDGET(inView));
					clip.height=gtk_widget_get_height(GTK_WIDGET(inView));
				}

			xfdashboard_actor_set_clip(XFDASHBOARD_ACTOR(inView), &clip);
		}
}

/* Determine if scrolling is needed to get child of view visible and where to
 * scroll to.
 */
static gboolean _xfdashboard_viewpad_view_embeddable_need_scroll_for_child(XfdashboardViewEmbeddable *inViewEmbeddable,
																			XfdashboardView *inView,
																			GtkWidget *inChild,
																			gint *outX,
																			gint *outY)
{
	XfdashboardViewpad			*self;
	gboolean					needScrolling;
	gint						scrollX, scrollY;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEWPAD(inViewEmbeddable), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_VIEW(inView), FALSE);
	g_return_val_if_fail(GTK_IS_WIDGET(inChild), FALSE);

	self=XFDASHBOARD_VIEWPAD(inViewEmbeddable);

	/* Check if scrolling is needed and fetch direction and amount to scroll */
	needScrolling=_xfdashboard_viewpad_needs_scrolling_for_child_in_view(self, inView, inChild, &scrollX, &scrollY);

	/* Store scroll position if scrolling is needed */
	if(needScrolling)
	{
		if(outX) *outX=scrollX;
		if(outY) *outX=scrollY;
	}

	/* Return state if scrolling was needed or not */
	return(needScrolling);
}

/* Ensure that a child of a view is visible by scrolling if needed */
static gboolean _xfdashboard_viewpad_view_embeddable_child_ensure_visible(XfdashboardViewEmbeddable *inViewEmbeddable,
																			XfdashboardView *inView,
																			GtkWidget *inChild)
{
	XfdashboardViewpad			*self;
	gboolean					needScrolling;
	gint						scrollX, scrollY;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEWPAD(inViewEmbeddable), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_VIEW(inView), FALSE);
	g_return_val_if_fail(GTK_IS_WIDGET(inChild), FALSE);

	self=XFDASHBOARD_VIEWPAD(inViewEmbeddable);

	/* Check if scrolling is needed and scroll in direction and amount we got */
	needScrolling=_xfdashboard_viewpad_needs_scrolling_for_child_in_view(self, inView, inChild, &scrollX, &scrollY);
	if(needScrolling)
	{
		_xfdashboard_viewpad_view_embeddable_scroll_to(inViewEmbeddable, inView, scrollX, scrollY);
	}

	/* Return state if scrolling was needed or not */
	return(needScrolling);
}

/* Interface initialization
 * Set up default functions
 */
void _xfdashboard_viewpad_view_embeddable_iface_init(XfdashboardViewEmbeddableInterface *iface)
{
	iface->get_views=_xfdashboard_viewpad_view_embeddable_get_views;
	iface->has_view=_xfdashboard_viewpad_view_embeddable_has_view;
	iface->get_active_view=_xfdashboard_viewpad_view_embeddable_get_active_view;
	iface->set_active_view=_xfdashboard_viewpad_view_embeddable_set_active_view;
	iface->scroll_to=_xfdashboard_viewpad_view_embeddable_scroll_to;
	iface->need_scroll_for_child=_xfdashboard_viewpad_view_embeddable_need_scroll_for_child;
	iface->child_ensure_visible=_xfdashboard_viewpad_view_embeddable_child_ensure_visible;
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
	XfdashboardViewpad				*self;

	self=XFDASHBOARD_VIEWPAD(inObject);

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
	XfdashboardViewpad				*self;
	XfdashboardViewpadPrivate		*priv;

	self=XFDASHBOARD_VIEWPAD(inObject);
	priv=self->priv;

	switch(inPropID)
	{
		case PROP_SPACING:
			g_value_set_int(outValue, priv->spacing);
			break;

		case PROP_ACTIVE_VIEW:
			g_value_set_object(outValue, priv->activeView);
			break;

		case PROP_HSCROLLBAR_POLICY:
			g_value_set_enum(outValue, priv->hScrollbarPolicy);
			break;

		case PROP_HSCROLLBAR_VISIBLE:
			g_value_set_boolean(outValue, priv->hScrollbarVisible);
			break;

		case PROP_VSCROLLBAR_POLICY:
			g_value_set_enum(outValue, priv->vScrollbarPolicy);
			break;

		case PROP_VSCROLLBAR_VISIBLE:
			g_value_set_boolean(outValue, priv->vScrollbarVisible);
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
	GtkWidgetClass			*widgetClass=GTK_WIDGET_CLASS(klass);
	GObjectClass			*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	gobjectClass->set_property=_xfdashboard_viewpad_set_property;
	gobjectClass->get_property=_xfdashboard_viewpad_get_property;
	gobjectClass->dispose=_xfdashboard_viewpad_dispose;

	widgetClass->show=_xfdashboard_viewpad_show;

	actorClass->allocate=_xfdashboard_viewpad_allocate;
	actorClass->get_preferred_width=_xfdashboard_viewpad_get_preferred_width;
	actorClass->get_preferred_height=_xfdashboard_viewpad_get_preferred_height;
	actorClass->snapshot_children=_xfdashboard_viewpad_snapshot_children;

	/* Define properties */
	/**
	 * XfdashboardViewpad:active-view:
	 *
	 * The current active view mode of type #XfdashnoardView.
	 */
	XfdashboardViewpadProperties[PROP_ACTIVE_VIEW]=
		g_param_spec_object("active-view",
								"Active view",
								"The current active view in viewpad",
								XFDASHBOARD_TYPE_VIEW,
								G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardViewpad:spacing:
	 *
	 * The space in pixels between the active view and the scrollbars.
	 */
	XfdashboardViewpadProperties[PROP_SPACING]=
		g_param_spec_int("spacing",
							"Spacing",
							"The spacing between views and scrollbars",
							0, G_MAXINT,
							0,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardViewpad:horizontal-scrollbar-visible:
	 *
	 * Whether the horizontal scrollbar is visible.
	 */
	XfdashboardViewpadProperties[PROP_HSCROLLBAR_VISIBLE]=
		g_param_spec_boolean("horizontal-scrollbar-visible",
								"Horizontal scrollbar visibility",
								"Whether the horizontal scrollbar is visible",
								FALSE,
								G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardViewpad:horizontal-scrollbar-policy:
	 *
	 * The scrollbar policy for the horizontal scrollbar.
	 */
	XfdashboardViewpadProperties[PROP_HSCROLLBAR_POLICY]=
		g_param_spec_enum("horizontal-scrollbar-policy",
							"Horizontal scrollbar policy",
							"The policy for horizontal scrollbar controlling when it is visible",
							GTK_TYPE_POLICY_TYPE,
							GTK_POLICY_AUTOMATIC,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardViewpad:vertical-scrollbar-visible:
	 *
	 * Whether the vertical scrollbar is visible.
	 */
	XfdashboardViewpadProperties[PROP_VSCROLLBAR_VISIBLE]=
		g_param_spec_boolean("vertical-scrollbar-visible",
								"Vertical scrollbar visibility",
								"Whether the vertical scrollbar is visible",
								FALSE,
								G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardViewpad:vertical-scrollbar-policy:
	 *
	 * The scrollbar policy for the vertical scrollbar.
	 */
	XfdashboardViewpadProperties[PROP_VSCROLLBAR_POLICY]=
		g_param_spec_enum("vertical-scrollbar-policy",
							"Vertical scrollbar policy",
							"The policy for vertical scrollbar controlling when it is visible",
							GTK_TYPE_POLICY_TYPE,
							GTK_POLICY_AUTOMATIC,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardViewpadProperties);

	/* Define stylable properties */
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardViewpadProperties[PROP_SPACING]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardViewpadProperties[PROP_HSCROLLBAR_POLICY]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardViewpadProperties[PROP_VSCROLLBAR_POLICY]);

	/* Define signals */
	/**
	 * XfdashboardViewpad::view-added:
	 * @self: A #XfdashboardViewpad
	 * @inView: The #XfdashnoardView added
	 *
	 * The ::view-added signal is emitted when a new view was added to viewpad
	 * at @self. The view added is provided at @inView.
	 */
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

	/**
	 * XfdashboardViewpad::view-removed:
	 * @self: A #XfdashboardViewpad
	 * @inView: The #XfdashnoardView removed
	 *
	 * The ::view-removed signal is emitted when a view was removed from viewpad
	 * at @self. The view removed is provided at @inView.
	 */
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

	/**
	 * XfdashboardViewpad::view-activating:
	 * @self: A #XfdashboardViewpad
	 * @inView: The #XfdashnoardView going to be activated
	 *
	 * The ::view-activating signal is emitted when the view at @inView is going
	 * to be activated at viewpad at @self but is not yet the active view. This
	 * signal can be used to perform additional set up tasks before it is the
	 * active view.
	 */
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

	/**
	 * XfdashboardViewpad::view-activated:
	 * @self: A #XfdashboardViewpad
	 * @inView: The #XfdashnoardView activated
	 *
	 * The ::view-activated signal is emitted when the view at @inView was
	 * activated at viewpad at @self and is now the active view.
	 */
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

	/**
	 * XfdashboardViewpad::view-deactivating:
	 * @self: A #XfdashboardViewpad
	 * @inView: The #XfdashnoardView going to be deactivated
	 *
	 * The ::view-deactivating signal is emitted when the view at @inView is
	 * going to be deactivated at viewpad at @self but is still the active view.
	 * This signal can be used to perform additional clean up tasks before it is
	 * not the active view anymore.
	 */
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

	/**
	 * XfdashboardViewpad::view-deactivated:
	 * @self: A #XfdashboardViewpad
	 * @inView: The #XfdashnoardView deactivated
	 *
	 * The ::view-deactivated signal is emitted when the view at @inView was
	 * deactivated at viewpad at @self and is now not the active view anymore.
	 */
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
	priv->activeView=NULL;
	priv->spacing=0;
	priv->hScrollbarVisible=FALSE;
	priv->hScrollbarPolicy=GTK_POLICY_AUTOMATIC;
	priv->vScrollbarVisible=FALSE;
	priv->vScrollbarPolicy=GTK_POLICY_AUTOMATIC;
	priv->scrollbarUpdateID=0;
	priv->doRegisterFocusableViews=FALSE;

	/* Get view manager but take an extra reference because it is saved as
	 * instance variable.
	 */
	priv->viewManager=xfdashboard_core_get_view_manager();
	g_object_ref(priv->viewManager);

	/* Set up this actor */
	gtk_widget_set_sensitive(GTK_WIDGET(self), TRUE);

	controller=gtk_event_controller_scroll_new(GTK_EVENT_CONTROLLER_SCROLL_BOTH_AXES);
	g_signal_connect_swapped(controller, "scroll", G_CALLBACK(_xfdashboard_viewpad_on_scroll_event), self);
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

/**
 * xfdashboard_viewpad_new:
 *
 * Creates a new viewpad actor.
 *
 * Returns: (transfer full): A newly #XfdashboardViewpad
 */
GtkWidget* xfdashboard_viewpad_new(void)
{
	return(GTK_WIDGET(g_object_new(XFDASHBOARD_TYPE_VIEWPAD, NULL)));
}

/**
 * xfdashboard_viewpad_get_spacing:
 * @self: A #XfdashboardViewpad
 *
 * Determines the space between the children layouted by @self.
 *
 * Returns: The space between view and scrollbars
 */
gint xfdashboard_viewpad_get_spacing(XfdashboardViewpad *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_VIEWPAD(self), 0);

	return(self->priv->spacing);
}

/**
 * xfdashboard_applications_view_set_spacing:
 * @self: A #XfdashboardViewpad
 * @inSpacing: The spacing to apply between view and scrollbars
 *
 * Sets how much spacing as provided at @inSpacing to put between the active
 * view and the scrollbars at @self.
 */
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
		xfdashboard_actor_queue_resize(GTK_WIDGET(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardViewpadProperties[PROP_SPACING]);
	}
}

/**
 * xfdashboard_viewpad_get_views:
 * @self: A #XfdashboardViewpad
 *
 * Returns a list of all registered views of type #XfdashboardView at @self.
 * The list is owned by caller but the objects in this list are owned by
 * Xfdashboard and should neither be modified nor freed. The caller is
 * responsible to free this list, e.g. with g_list_free(list)
 *
 * Returns: (element-type XfdashboardView*) (transfer full):
 *   A newly created #GList with entries of type #XfdashboardView
 */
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

/**
 * xfdashboard_viewpad_has_view:
 * @self: A #XfdashboardViewpad
 * @inView: The #XfdashboardView to check
 *
 * Determines if the view actor at @inView exists in viewpad at @self.
 *
 * Returns: %TRUE if view is exists or %FALSE if not
 */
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

/**
 * xfdashboard_viewpad_find_view_by_type:
 * @self: A #XfdashboardViewpad
 * @inID: The #GType of view to lookup
 *
 * Returns the view matching the type at @inType of all registered views at
 * @self.
 *
 * Returns: (transfer none): The matching #XfdashboardView if found or %NULL
 *   if not found.
 */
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

/**
 * xfdashboard_viewpad_find_view_by_id:
 * @self: A #XfdashboardViewpad
 * @inID: The ID of view to lookup
 *
 * Returns the view matching the ID at @inID of all registered views at @self.
 *
 * Returns: (transfer none): The matching #XfdashboardView if found or %NULL
 *   if not found.
 */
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

/**
 * xfdashboard_viewpad_get_active_view:
 * @self: A #XfdashboardViewpad
 *
 * Determine the currently active view of type #XfdashboardView at the viewpad
 * at @self.
 *
 * Returns: (transfer none): The currently active view of type #XfdashboardView
 *   or %NULL if no view is active
 */
XfdashboardView* xfdashboard_viewpad_get_active_view(XfdashboardViewpad *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_VIEWPAD(self), NULL);

	return(self->priv->activeView);
}

/**
 * xfdashboard_viewpad_set_active_view:
 * @self: A #XfdashboardViewpad
 * @inView: A #XfdashboardView
 *
 * Set the active view at viewpad at @self to view at @inView. The view at
 * @inView must be a child of @self.
 */
void xfdashboard_viewpad_set_active_view(XfdashboardViewpad *self, XfdashboardView *inView)
{
	XfdashboardViewpadPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_VIEWPAD(self));
	g_return_if_fail(XFDASHBOARD_IS_VIEW(inView));

	priv=self->priv;

	/* Only activate view if it changes */
	if(priv->activeView!=inView) _xfdashboard_viewpad_activate_view(self, inView);
}

/**
 * xfdashboard_viewpad_get_horizontal_scrollbar_visible:
 * @self: A #XfdashboardViewpad
 *
 * Retrieves wbether the horizontal scrollbar is currently visible.
 *
 * Returns: The current visibility of horizontal scrollbar
 */
gboolean xfdashboard_viewpad_get_horizontal_scrollbar_visible(XfdashboardViewpad *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_VIEWPAD(self), FALSE);

	return(self->priv->hScrollbarVisible);
}

/**
 * xfdashboard_viewpad_get_vertical_scrollbar_visible:
 * @self: A #XfdashboardViewpad
 *
 * Retrieves wbether the vertical scrollbar is currently visible.
 *
 * Returns: The current visibility of vertical scrollbar
 */
gboolean xfdashboard_viewpad_get_vertical_scrollbar_visible(XfdashboardViewpad *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_VIEWPAD(self), FALSE);

	return(self->priv->vScrollbarVisible);
}

/**
 * xfdashboard_viewpad_get_horizontal_scrollbar_policy:
 * @self: A #XfdashboardViewpad
 *
 * Retrieves the current policy for the horizontal scrollbar.
 *
 * Returns: The policy of horizontal scrollbar
 */
GtkPolicyType xfdashboard_viewpad_get_horizontal_scrollbar_policy(XfdashboardViewpad *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_VIEWPAD(self), GTK_POLICY_AUTOMATIC);

	return(self->priv->hScrollbarPolicy);
}

/**
 * xfdashboard_viewpad_set_horizontal_scrollbar_policy:
 * @self: A #XfdashboardViewpad
 * @inPolicy: The policy for scrollbar
 *
 * Sets the scrollbar policy for the horizontal scrollbar.
 *
 * The policy determines when the scrollbar should appear. If the policy at
 * @inPolicy is set to %GTK_POLICY_ALWAYS, the scrollbar is always present. If
 * it is set to %GTK_POLICY_NEVER, the scrollbar is never present. If it is set
 * to %GTK_POLICY_AUTOMATIC, the scrollbar is present only if needed, i.e. if
 * the display is larger than the page size.
 */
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
		xfdashboard_actor_queue_resize(GTK_WIDGET(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardViewpadProperties[PROP_HSCROLLBAR_POLICY]);
	}
}

/**
 * xfdashboard_viewpad_get_vertical_scrollbar_policy:
 * @self: A #XfdashboardViewpad
 *
 * Retrieves the current policy for the vertical scrollbar.
 *
 * Returns: The policy of vertical scrollbar
 */
GtkPolicyType xfdashboard_viewpad_get_vertical_scrollbar_policy(XfdashboardViewpad *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_VIEWPAD(self), GTK_POLICY_AUTOMATIC);

	return(self->priv->vScrollbarPolicy);
}

/**
 * xfdashboard_viewpad_set_vertical_scrollbar_policy:
 * @self: A #XfdashboardViewpad
 * @inPolicy: The policy for scrollbar
 *
 * Sets the scrollbar policy for the vertical scrollbar.
 *
 * The policy determines when the scrollbar should appear. If the policy at
 * @inPolicy is set to %GTK_POLICY_ALWAYS, the scrollbar is always present. If
 * it is set to %GTK_POLICY_NEVER, the scrollbar is never present. If it is set
 * to %GTK_POLICY_AUTOMATIC, the scrollbar is present only if needed, i.e. if
 * the display is larger than the page size.
 */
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
		xfdashboard_actor_queue_resize(GTK_WIDGET(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardViewpadProperties[PROP_VSCROLLBAR_POLICY]);
	}
}
