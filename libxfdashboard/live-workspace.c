/*
 * live-workspace: An actor showing the content of a workspace which will
 *                 be updated if changed.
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

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/live-workspace.h>

#include <glib/gi18n-lib.h>
#include <math.h>

#include <libxfdashboard/click-action.h>
#include <libxfdashboard/core.h>
#include <libxfdashboard/drag-action.h>
#include <libxfdashboard/label.h>
#include <libxfdashboard/live-window-simple.h>
#include <libxfdashboard/window-tracker.h>
#include <libxfdashboard/stylable.h>
#include <libxfdashboard/debug.h>


/* Define this class in GObject system */
struct _XfdashboardLiveWorkspacePrivate
{
	/* Properties related */
	XfdashboardWindowTrackerWorkspace		*workspace;
	XfdashboardWindowTrackerMonitor			*monitor;
	// TODO: XfdashboardStageBackgroundImageType		backgroundType;
	gboolean								showWorkspaceName;
	gfloat									workspaceNameSpacing;

	/* Instance related */
	XfdashboardWindowTracker				*windowTracker;
	GtkWidget								*backgroundImageLayer;
	GtkWidget								*titleWidget;
	XfdashboardAction						*clickAction;
};

G_DEFINE_TYPE_WITH_PRIVATE(XfdashboardLiveWorkspace,
							xfdashboard_live_workspace,
							XFDASHBOARD_TYPE_ACTOR)

/* Properties */
enum
{
	PROP_0,

	PROP_WORKSPACE,
	PROP_MONITOR,
	// TODO: PROP_BACKGROUND_IMAGE_TYPE,
	PROP_SHOW_WORKSPACE_NAME,

	PROP_LAST
};

static GParamSpec* XfdashboardLiveWorkspaceProperties[PROP_LAST]={ 0, };

/* Signals */
enum
{
	SIGNAL_CLICKED,

	SIGNAL_LAST
};

static guint XfdashboardLiveWorkspaceSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */
#define DEFAULT_DRAG_HANDLE_SIZE						32

/* Check if window should be shown */
static gboolean _xfdashboard_live_workspace_is_visible_window(XfdashboardLiveWorkspace *self,
																XfdashboardWindowTrackerWindow *inWindow)
{
	XfdashboardLiveWorkspacePrivate			*priv;
	XfdashboardWindowTrackerWindowState		state;

	g_return_val_if_fail(XFDASHBOARD_IS_LIVE_WORKSPACE(self), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(inWindow), FALSE);

	priv=self->priv;

	/* Check if window should be shown at workspace depending on its state */
	state=xfdashboard_window_tracker_window_get_state(inWindow);
	if(state & XFDASHBOARD_WINDOW_TRACKER_WINDOW_STATE_SKIP_PAGER)
	{
		XFDASHBOARD_DEBUG(self, ACTOR,
							"Window '%s' is invisible due to 'skip-pager' window state",
							xfdashboard_window_tracker_window_get_name(inWindow));
		return(FALSE);
	}

	if(state & XFDASHBOARD_WINDOW_TRACKER_WINDOW_STATE_SKIP_TASKLIST)
	{
		XFDASHBOARD_DEBUG(self, ACTOR,
							"Window '%s' is invisible due to 'skip-tasklist' window state",
							xfdashboard_window_tracker_window_get_name(inWindow));
		return(FALSE);
	}

	if(!xfdashboard_window_tracker_window_is_visible(inWindow))
	{
		XFDASHBOARD_DEBUG(self, ACTOR,
							"Window '%s' is really invisible",
							xfdashboard_window_tracker_window_get_name(inWindow));
		return(FALSE);
	}

	if(!priv->workspace && !(state & XFDASHBOARD_WINDOW_TRACKER_WINDOW_STATE_PINNED))
	{
		XFDASHBOARD_DEBUG(self, ACTOR,
							"Window '%s' is invisible because no workspace was set and window is not pinned",
							xfdashboard_window_tracker_window_get_name(inWindow));
		return(FALSE);
	}

	if(priv->workspace && !xfdashboard_window_tracker_window_is_on_workspace(inWindow, priv->workspace))
	{
		XFDASHBOARD_DEBUG(self, ACTOR,
							"Window '%s' is invisible because window is not on workspace '%s'",
							xfdashboard_window_tracker_window_get_name(inWindow),
							xfdashboard_window_tracker_workspace_get_name(priv->workspace));
		return(FALSE);
	}

	if(xfdashboard_window_tracker_window_contains_stage(inWindow))
	{
		XFDASHBOARD_DEBUG(self, ACTOR,
							"Window '%s' is invisible because it is the stage window",
							xfdashboard_window_tracker_window_get_name(inWindow));
		return(FALSE);
	}

	/* If we get here, the window should be shown */
	return(TRUE);
}

/* Find live workspace widget by window */
static GtkWidget* _xfdashboard_live_workspace_find_by_window(XfdashboardLiveWorkspace *self,
																XfdashboardWindowTrackerWindow *inWindow)
{
	GtkWidget							*child;
	XfdashboardWindowTrackerWindow		*window;
	GtkWidget							*foundWidget;

	g_return_val_if_fail(XFDASHBOARD_IS_LIVE_WORKSPACE(self), NULL);
	g_return_val_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(inWindow), NULL);

	foundWidget=NULL;

	/* Iterate through list of current actors and find the one for requested window */
	for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child && !foundWidget; child=gtk_widget_get_next_sibling(child))
	{
		/* Only check live window widgets */
		if(!XFDASHBOARD_IS_LIVE_WINDOW_SIMPLE(child)) continue;

		/* Check if this is the widget showing requested window */
		window=xfdashboard_live_window_simple_get_window(XFDASHBOARD_LIVE_WINDOW_SIMPLE(child));
		if(xfdashboard_window_tracker_window_is_equal(window, inWindow)) foundWidget=child;
	}

	/* Return found widget which is NULL if not found */
	return(foundWidget);
}

/* Drag of a live workspace begins */
static void _xfdashboard_live_workspace_on_window_drag_begin(XfdashboardDragAction *inAction,
																GtkWidget *inWidget,
																gint inStageX,
																gint inStageY,
																gpointer inUserData)
{
	XfdashboardLiveWorkspace			*self;
	XfdashboardLiveWorkspacePrivate		*priv;
	XfdashboardLiveWindowSimple			*liveWindow;
	XfdashboardWindowTrackerWindow		*window;
	XfdashboardImageInfo				*imageInfo;
	GAppInfo							*appInfo;
	GdkPixbuf							*windowIcon;

	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inAction));
	g_return_if_fail(XFDASHBOARD_IS_LIVE_WINDOW_SIMPLE(inWidget));
	g_return_if_fail(XFDASHBOARD_IS_LIVE_WORKSPACE(inUserData));

	self=XFDASHBOARD_LIVE_WORKSPACE(inUserData);
	priv=self->priv;
	liveWindow=XFDASHBOARD_LIVE_WINDOW_SIMPLE(inWidget);

	/* Prevent signal "clicked" from being emitted on live workspace actor */
	xfdashboard_action_set_enabled(priv->clickAction, FALSE);

	/* Get window associated with dragged window */
	window=xfdashboard_live_window_simple_get_window(liveWindow);

	/* Set up drag handle from window being dragged. Try first to retrieve the
	 * application desktop info for that window and if it fails, fallback to
	 * window icon.
	 */
	appInfo=xfdashboard_window_tracker_window_get_appinfo(window);
	if(appInfo)
	{
		imageInfo=xfdashboard_image_info_new_from_gicon(g_app_info_get_icon(appInfo));
	}
		else
		{
			windowIcon=xfdashboard_window_tracker_window_get_icon(window);
			imageInfo=xfdashboard_image_info_new_from_pixbuf(windowIcon);
		}

	xfdashboard_drag_action_set_drag_icon(inAction, imageInfo);
	xfdashboard_drag_action_set_drag_icon_size(inAction, DEFAULT_DRAG_HANDLE_SIZE);

	/* Release allocated resources */
	if(imageInfo) xfdashboard_image_info_unref(imageInfo);
}

/* Drag of a live workspace ends */
static void _xfdashboard_live_workspace_on_window_on_drag_end(XfdashboardDragAction *inAction,
																GtkWidget *inWidget,
																gint inStageX,
																gint inStageY,
																gpointer inUserData)
{
	XfdashboardLiveWorkspace			*self;
	XfdashboardLiveWorkspacePrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inAction));

	self=XFDASHBOARD_LIVE_WORKSPACE(inUserData);
	priv=self->priv;

	/* Allow signal "clicked" from being emitted again */
	xfdashboard_action_set_enabled(priv->clickAction, TRUE);
}

/* Create widget for window but respect window stacking when adding */
static GtkWidget* _xfdashboard_live_workspace_create_and_add_window_widget(XfdashboardLiveWorkspace *self,
																			XfdashboardWindowTrackerWindow *inWindow)
{
	XfdashboardLiveWorkspacePrivate		*priv;
	GtkWidget							*widget;
	GList								*windows;
	GtkWidget							*lastWindowWidget;
	XfdashboardWindowTrackerWindow		*window;
	XfdashboardAction					*action;

	g_return_val_if_fail(XFDASHBOARD_IS_LIVE_WORKSPACE(self), NULL);
	g_return_val_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(inWindow), NULL);

	priv=self->priv;

	/* We cannot assume that each window newly opened or moved to this workspace
	 * will be on top of all other windows. We need to respect window stacking.
	 * Therefore we iterate through list of windows in reversed stacking order
	 * and find the last window we have an actor for before we the window requested.
	 */
	lastWindowWidget=NULL;
	windows=xfdashboard_window_tracker_get_windows_stacked(priv->windowTracker);
	for(windows=g_list_last(windows); windows; windows=g_list_previous(windows))
	{
		/* Get window from list */
		window=XFDASHBOARD_WINDOW_TRACKER_WINDOW(windows->data);
		if(!window) continue;

		/* We do not need to check if window would be visible on this workspace
		 * as it should not have been created if it is not visible.
		 */
		lastWindowWidget=_xfdashboard_live_workspace_find_by_window(self, window);
		if(lastWindowWidget) break;
	}

	/* Check if we have to "move" an existing window actor or if we have to create
	 * a new actor for window
	 */
	widget=_xfdashboard_live_workspace_find_by_window(self, inWindow);
	if(widget)
	{
		/* Move existing window actor to new stacking position */
		g_object_ref(widget);
		gtk_widget_unparent(widget);
		if(lastWindowWidget && lastWindowWidget!=widget)
		{
			xfdashboard_actor_insert_child_after(XFDASHBOARD_ACTOR(self), widget, lastWindowWidget);
			XFDASHBOARD_DEBUG(self, ACTOR,
								"Moved existing actor for window '%s' above actor for window '%s' at live workspace '%s'",
								xfdashboard_window_tracker_window_get_name(xfdashboard_live_window_simple_get_window(XFDASHBOARD_LIVE_WINDOW_SIMPLE(widget))),
								xfdashboard_window_tracker_window_get_name(xfdashboard_live_window_simple_get_window(XFDASHBOARD_LIVE_WINDOW_SIMPLE(lastWindowWidget))),
								xfdashboard_window_tracker_workspace_get_name(priv->workspace));
		}
			else
			{
				xfdashboard_actor_insert_child_before(XFDASHBOARD_ACTOR(self), widget, priv->titleWidget);
				XFDASHBOARD_DEBUG(self, ACTOR,
									"Moved existing actor for window '%s' to bottom at live workspace '%s'",
									xfdashboard_window_tracker_window_get_name(xfdashboard_live_window_simple_get_window(XFDASHBOARD_LIVE_WINDOW_SIMPLE(widget))),
									xfdashboard_window_tracker_workspace_get_name(priv->workspace));
			}
		g_object_unref(widget);

	}
		else
		{
			/* Create actor */
			widget=xfdashboard_live_window_simple_new_for_window(inWindow);

			/* Add drag action to actor */
			action=xfdashboard_drag_action_new_with_source(GTK_WIDGET(self));
			xfdashboard_drag_action_set_drag_threshold(XFDASHBOARD_DRAG_ACTION(action), -1, -1);
			xfdashboard_actor_add_action(XFDASHBOARD_ACTOR(widget), action);
			g_signal_connect(action, "drag-begin", G_CALLBACK(_xfdashboard_live_workspace_on_window_drag_begin), self);
			g_signal_connect(action, "drag-end", G_CALLBACK(_xfdashboard_live_workspace_on_window_on_drag_end), self);

			/* Add new actor at right stacking position */
			if(lastWindowWidget)
			{
				xfdashboard_actor_insert_child_after(XFDASHBOARD_ACTOR(self), widget, lastWindowWidget);
				XFDASHBOARD_DEBUG(self, ACTOR,
									"Created new actor for window '%s' above actor for window '%s' at live workspace '%s'",
									xfdashboard_window_tracker_window_get_name(xfdashboard_live_window_simple_get_window(XFDASHBOARD_LIVE_WINDOW_SIMPLE(widget))),
									xfdashboard_window_tracker_window_get_name(xfdashboard_live_window_simple_get_window(XFDASHBOARD_LIVE_WINDOW_SIMPLE(lastWindowWidget))),
									xfdashboard_window_tracker_workspace_get_name(priv->workspace));
			}
				else
				{
					xfdashboard_actor_insert_child_before(XFDASHBOARD_ACTOR(self), widget, priv->titleWidget);
					XFDASHBOARD_DEBUG(self, ACTOR,
										"Created new actor for window '%s' to bottom at live workspace '%s'",
										xfdashboard_window_tracker_window_get_name(xfdashboard_live_window_simple_get_window(XFDASHBOARD_LIVE_WINDOW_SIMPLE(widget))),
										xfdashboard_window_tracker_workspace_get_name(priv->workspace));
				}
		}

	return(widget);
}

/* This widget was clicked */
static void _xfdashboard_live_workspace_on_clicked(XfdashboardLiveWorkspace *self, gpointer inUserData)
{
	XfdashboardClickAction			*action;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WORKSPACE(self));
	g_return_if_fail(XFDASHBOARD_IS_CLICK_ACTION(inUserData));

	action=XFDASHBOARD_CLICK_ACTION(inUserData);

	/* Only emit any of these signals if click was perform with left button 
	 * or is a short touchscreen touch event.
	 */
	if(xfdashboard_click_action_get_button(action)==GDK_BUTTON_PRIMARY)
	{
		/* Emit "clicked" signal */
		g_signal_emit(self, XfdashboardLiveWorkspaceSignals[SIGNAL_CLICKED], 0);
	}
}

/* A window was closed */
static void _xfdashboard_live_workspace_on_window_closed(XfdashboardLiveWorkspace *self,
															XfdashboardWindowTrackerWindow *inWindow,
															gpointer inUserData)
{
	GtkWidget		*windowWidget;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WORKSPACE(self));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(inWindow));

	/* Find and destroy actor */
	windowWidget=_xfdashboard_live_workspace_find_by_window(self, inWindow);
	if(windowWidget) gtk_widget_unparent(windowWidget);
}

/* A window was opened */
static void _xfdashboard_live_workspace_on_window_opened(XfdashboardLiveWorkspace *self,
															XfdashboardWindowTrackerWindow *inWindow,
															gpointer inUserData)
{
	g_return_if_fail(XFDASHBOARD_IS_LIVE_WORKSPACE(self));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(inWindow));

	/* Check if window is visible on this workspace */
	if(!_xfdashboard_live_workspace_is_visible_window(self, inWindow)) return;

	/* Create actor for window */
	_xfdashboard_live_workspace_create_and_add_window_widget(self, inWindow);
}

/* A window's position and/or size has changed */
static void _xfdashboard_live_workspace_on_window_geometry_changed(XfdashboardLiveWorkspace *self,
																	XfdashboardWindowTrackerWindow *inWindow,
																	gpointer inUserData)
{
	g_return_if_fail(XFDASHBOARD_IS_LIVE_WORKSPACE(self));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(inWindow));

	/* Actor's allocation may change because of new geometry so relayout */
	xfdashboard_actor_queue_resize(XFDASHBOARD_ACTOR(self));
}

/* Window stacking has changed */
static void _xfdashboard_live_workspace_on_window_stacking_changed(XfdashboardLiveWorkspace *self,
																	gpointer inUserData)
{
	XfdashboardLiveWorkspacePrivate		*priv;
	GList								*windows;
	XfdashboardWindowTrackerWindow		*window;
	GtkWidget							*widget;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WORKSPACE(self));

	priv=self->priv;

	/* Get stacked order of windows */
	windows=xfdashboard_window_tracker_get_windows_stacked(priv->windowTracker);

	/* Iterate through list of stacked window from beginning to end
	 * and reinsert each window found to bottom of this widget
	 */
	for( ; windows; windows=g_list_next(windows))
	{
		/* Get window and find corresponding widget */
		window=XFDASHBOARD_WINDOW_TRACKER_WINDOW(windows->data);
		if(!window) continue;

		widget=_xfdashboard_live_workspace_find_by_window(self, window);
		if(!widget) continue;

		/* If we get here the window widget was found so move to bottom */
		g_object_ref(widget);
		gtk_widget_unparent(widget);
		xfdashboard_actor_insert_child_before(XFDASHBOARD_ACTOR(self), widget, priv->titleWidget);
		g_object_unref(widget);
	}
}

/* A window's state has changed */
static void _xfdashboard_live_workspace_on_window_state_changed(XfdashboardLiveWorkspace *self,
																XfdashboardWindowTrackerWindow *inWindow,
																gpointer inUserData)
{
	/* We need to see it from the point of view of a workspace.
	 * If a window is visible on the workspace but we have no actor
	 * for this window then create it. If a window is not visible anymore
	 * on this workspace then destroy the corresponding actor.
	 * That is why initially we set any window to invisible because if
	 * changed window is not visible on this workspace it will do nothing.
	 */

	GtkWidget			*windowWidget;
	gboolean			newVisible;
	gboolean			currentVisible;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WORKSPACE(self));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(inWindow));

	currentVisible=FALSE;

	/* Find window and get current visibility state */
	windowWidget=_xfdashboard_live_workspace_find_by_window(self, inWindow);
	if(windowWidget)
	{
		currentVisible=gtk_widget_get_visible(windowWidget);
	}

	/* Check if window's visibility has changed */
	newVisible=_xfdashboard_live_workspace_is_visible_window(self, inWindow);
	if(newVisible!=currentVisible)
	{
		if(newVisible) _xfdashboard_live_workspace_create_and_add_window_widget(self, inWindow);
			else if(windowWidget) gtk_widget_unparent(windowWidget);
	}
}

/* A window's workspace has changed */
static void _xfdashboard_live_workspace_on_window_workspace_changed(XfdashboardLiveWorkspace *self,
																	XfdashboardWindowTrackerWindow *inWindow,
																	XfdashboardWindowTrackerWorkspace *inWorkspace,
																	gpointer inUserData)
{
	XfdashboardLiveWorkspacePrivate		*priv;
	GtkWidget							*windowWidget;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WORKSPACE(self));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(inWindow));

	priv=self->priv;

	/* Check if window was removed from workspace or added */
	if(inWorkspace!=priv->workspace)
	{
		/* Find and destroy actor for window if available */
		windowWidget=_xfdashboard_live_workspace_find_by_window(self, inWindow);
		if(windowWidget) gtk_widget_unparent(windowWidget);
	}
		else
		{
			/* Add window actor */
			_xfdashboard_live_workspace_create_and_add_window_widget(self, inWindow);
		}
}

/* A monitor's position and/or size has changed */
static void _xfdashboard_live_workspace_on_monitor_geometry_changed(XfdashboardLiveWorkspace *self,
																	gpointer inUserData)
{
	g_return_if_fail(XFDASHBOARD_IS_LIVE_WORKSPACE(self));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_MONITOR(inUserData));

	/* Actor's allocation may change because of new geometry so relayout */
	xfdashboard_actor_queue_resize(XFDASHBOARD_ACTOR(self));
}

/* A workspace's name has changed */
static void _xfdashboard_live_workspace_on_workspace_name_changed(XfdashboardLiveWorkspace *self,
																	XfdashboardWindowTrackerWorkspace *inWorkspace,
																	gpointer inUserData)
{
	XfdashboardLiveWorkspacePrivate		*priv;
	gchar								*workspaceName;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WORKSPACE(self));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WORKSPACE(inWorkspace));

	priv=self->priv;

	/* Check if signal is for this workspace */
	if(inWorkspace!=priv->workspace) return;

	/* Set new name in title actor */
	workspaceName=g_markup_printf_escaped("%s", xfdashboard_window_tracker_workspace_get_name(inWorkspace));
	xfdashboard_label_set_text(XFDASHBOARD_LABEL(priv->titleWidget), workspaceName);
	g_free(workspaceName);
}

/* A window was created
 * Check if window opened is desktop background window
 */
static void _xfdashboard_live_workspace_on_desktop_window_opened(XfdashboardLiveWorkspace *self,
																	XfdashboardWindowTrackerWindow *inWindow,
																	gpointer inUserData)
{
	XfdashboardLiveWorkspacePrivate		*priv;
	XfdashboardWindowTrackerWindow		*desktopWindow;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WORKSPACE(self));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(inWindow));

	priv=self->priv;

	/* Get desktop background window and check if it is the new window opened */
	desktopWindow=xfdashboard_window_tracker_get_root_window(priv->windowTracker);
	if(desktopWindow)
	{
		xfdashboard_live_window_simple_set_window(XFDASHBOARD_LIVE_WINDOW_SIMPLE(priv->backgroundImageLayer), desktopWindow);
		gtk_widget_set_visible(priv->backgroundImageLayer, TRUE);

		g_signal_handlers_disconnect_by_func(priv->windowTracker,
												G_CALLBACK(_xfdashboard_live_workspace_on_desktop_window_opened),
												self);
		XFDASHBOARD_DEBUG(self, ACTOR,
							"Found desktop window for workspace '%s' with signal 'window-opened', so disconnecting signal handler",
							xfdashboard_window_tracker_workspace_get_name(priv->workspace));
	}
}


/* IMPLEMENTATION: XfdashboardActor */

/* Get preferred width of widget */
static void _xfdashboard_live_workspace_get_preferred_width(XfdashboardActor *inActor,
															gint inForHeight,
															gint *outMinWidth,
															gint *outNaturalWidth)
{
	XfdashboardLiveWorkspace			*self;
	XfdashboardLiveWorkspacePrivate		*priv;
	gint								minWidth, naturalWidth;
	gint								w, h;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WORKSPACE(inActor));

	self=XFDASHBOARD_LIVE_WORKSPACE(inActor);
	priv=self->priv;
	minWidth=naturalWidth=0;
	w=h=0;

	/* Determine size of workspace */
	if(priv->workspace)
	{
		if(priv->monitor)
		{
			xfdashboard_window_tracker_monitor_get_geometry(priv->monitor, NULL, NULL, &w, &h);
		}
			else
			{
				xfdashboard_window_tracker_workspace_get_size(priv->workspace, &w, &h);
			}

		if(inForHeight<0) naturalWidth=w;
			else naturalWidth=((gfloat)w/(gfloat)h)*(gfloat)inForHeight;
	}

	/* Store sizes computed */
	if(outMinWidth) *outMinWidth=minWidth;
	if(outNaturalWidth) *outNaturalWidth=naturalWidth;
}

/* Get preferred height */
static void _xfdashboard_live_workspace_get_preferred_height(XfdashboardActor *inActor,
																gint inForWidth,
																gint *outMinHeight,
																gint *outNaturalHeight)
{
	XfdashboardLiveWorkspace			*self;
	XfdashboardLiveWorkspacePrivate		*priv;
	gint								minHeight, naturalHeight;
	gint								w, h;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WORKSPACE(inActor));

	self=XFDASHBOARD_LIVE_WORKSPACE(inActor);
	priv=self->priv;
	minHeight=naturalHeight=0;
	w=h=0;

	/* Determine size of workspace */
	if(priv->workspace)
	{
		if(priv->monitor)
		{
			xfdashboard_window_tracker_monitor_get_geometry(priv->monitor, NULL, NULL, &w, &h);
		}
			else
			{
				xfdashboard_window_tracker_workspace_get_size(priv->workspace, &w, &h);
			}

		if(inForWidth<0) naturalHeight=h;
			else naturalHeight=((gfloat)h/(gfloat)w)*(gfloat)inForWidth;
	}

	/* Store sizes computed */
	if(outMinHeight) *outMinHeight=minHeight;
	if(outNaturalHeight) *outNaturalHeight=naturalHeight;
}

/* Allocate position and size of container and its children */
static void _xfdashboard_live_workspace_transform_allocation(GtkAllocation *ioBox,
																const GtkAllocation *inTotalArea,
																const GtkAllocation *inVisibleArea,
																const GtkAllocation *inAllocation)
{
	gfloat		x1, x2, y1, y2;
	gfloat		totalWidth, totalHeight;
	gfloat		visibleWidth, visibleHeight;
	gfloat		allocationWidth, allocationHeight;

	/* Get sizes */
	totalWidth=inTotalArea->width;
	totalHeight=inTotalArea->height;

	visibleWidth=inVisibleArea->width;
	visibleHeight=inVisibleArea->height;

	allocationWidth=inAllocation->width;
	allocationHeight=inAllocation->height;

	/* Transform positions */
	x1=((ioBox->x/totalWidth)*allocationWidth)*(totalWidth/visibleWidth);
	x2=ioBox->x+ioBox->width;
	x2=((x2/totalWidth)*allocationWidth)*(totalWidth/visibleWidth);

	y1=((ioBox->y/totalHeight)*allocationHeight)*(totalHeight/visibleHeight);
	y2=ioBox->y+ioBox->height;
	y2=((y2/totalHeight)*allocationHeight)*(totalHeight/visibleHeight);

	/* Set result */
	ioBox->x=x1;
	ioBox->y=y1;
	ioBox->width=x2-x1;
	ioBox->height=y2-y1;
}

static void _xfdashboard_live_workspace_allocate(XfdashboardActor *inActor,
													const GtkAllocation *inAllocation,
													gint inBaseline)
{
	XfdashboardLiveWorkspace			*self;
	XfdashboardLiveWorkspacePrivate		*priv;
	XfdashboardWindowTrackerWindow		*window;
	gint								x, y, w, h;
	GtkWidget							*child;
	GtkAllocation						childAllocation;
	GtkAllocation						visibleArea;
	GtkAllocation						workspaceArea;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WORKSPACE(inActor));
	g_return_if_fail(inAllocation);

	self=XFDASHBOARD_LIVE_WORKSPACE(inActor);
	priv=self->priv;

	/* Get size of workspace as it is needed to calculate translated position
	 * and size but fallback to size of screen if no workspace is set.
	 */
	workspaceArea.x=0;
	workspaceArea.y=0;
	if(priv->workspace)
	{
		xfdashboard_window_tracker_workspace_get_size(priv->workspace,
														&workspaceArea.width,
														&workspaceArea.height);
	}
		else
		{
			xfdashboard_window_tracker_get_screen_size(priv->windowTracker,
														&workspaceArea.width,
														&workspaceArea.height);
		}

	/* Get visible area of workspace */
	if(priv->monitor)
	{
		xfdashboard_window_tracker_monitor_get_geometry(priv->monitor,
														&visibleArea.x,
														&visibleArea.y,
														&visibleArea.width,
														&visibleArea.height);
	}
		else
		{
			visibleArea.x=0;
			visibleArea.y=0;
			visibleArea.width=workspaceArea.width;
			visibleArea.height=workspaceArea.height;
		}

	/* Resize background image layer to allocation even if it is hidden */
	childAllocation.x=-visibleArea.x;
	childAllocation.y=-visibleArea.y;
	childAllocation.width=workspaceArea.width;
	childAllocation.height=workspaceArea.height;
	_xfdashboard_live_workspace_transform_allocation(&childAllocation, &workspaceArea, &visibleArea, inAllocation);
	gtk_widget_size_allocate(priv->backgroundImageLayer, &childAllocation, inBaseline);

	/* Set allocation of title actor */
	if(priv->titleWidget)
	{
		gfloat							left, right, top, bottom;
		GtkRequisition					titleNatural;
		gint							maxWidth;

		gtk_widget_get_preferred_size(priv->titleWidget, NULL, &titleNatural);

		maxWidth=inAllocation->width-(2*priv->workspaceNameSpacing);
		if(titleNatural.width>maxWidth) titleNatural.width=maxWidth;

		left=(inAllocation->width-titleNatural.width)/2;
		right=left+titleNatural.width;
		bottom=inAllocation->height-priv->workspaceNameSpacing;
		top=bottom-titleNatural.height;
		if(left>right) left=right-1;

		right=MAX(left, right);
		bottom=MAX(top, bottom);

		childAllocation.x=inAllocation->x+left;
		childAllocation.y=inAllocation->y+top;
		childAllocation.width=right-left;
		childAllocation.height=bottom-top;
		gtk_widget_size_allocate(priv->titleWidget, &childAllocation, inBaseline);
	}

	/* If we do not handle any workspace, do not set allocation of children */
	if(!priv->workspace) return;

	/* Iterate through window actors, calculate translated allocation of
	 * position and size to available size of this actor
	 */
	for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Get window actor */
		if(!XFDASHBOARD_IS_LIVE_WINDOW_SIMPLE(child)) continue;

		/* Get associated window */
		window=xfdashboard_live_window_simple_get_window(XFDASHBOARD_LIVE_WINDOW_SIMPLE(child));
		if(!window || !XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(window)) continue;

		/* Get real size of child */
		xfdashboard_window_tracker_window_get_geometry(window, &x, &y, &w, &h);

		/* Calculate translated position and size of child */
		childAllocation.x=x-visibleArea.x;
		childAllocation.y=y-visibleArea.y;
		childAllocation.width=w;
		childAllocation.height=h;
		_xfdashboard_live_workspace_transform_allocation(&childAllocation, &workspaceArea, &visibleArea, inAllocation);

		/* Set allocation of child */
		childAllocation.x+=inAllocation->x;
		childAllocation.y+=inAllocation->y;
		gtk_widget_size_allocate(GTK_WIDGET(child), &childAllocation, inBaseline);
	}

	/* Set clip if a specific monitor should be shown or remove the clip */
	if(priv->monitor)
	{
		childAllocation.x=inAllocation->x;
		childAllocation.y=inAllocation->y;
		childAllocation.width=inAllocation->width;
		childAllocation.height=inAllocation->height;
		xfdashboard_actor_set_clip(inActor, &childAllocation);
	}
		else xfdashboard_actor_set_clip(inActor, NULL);
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_live_workspace_dispose(GObject *inObject)
{
	XfdashboardLiveWorkspace			*self=XFDASHBOARD_LIVE_WORKSPACE(inObject);
	XfdashboardLiveWorkspacePrivate		*priv=self->priv;

	/* Dispose allocated resources */
	if(priv->titleWidget)
	{
		gtk_widget_unparent(priv->titleWidget);
		priv->titleWidget=NULL;
	}

	if(priv->backgroundImageLayer)
	{
		gtk_widget_unparent(priv->backgroundImageLayer);
		priv->backgroundImageLayer=NULL;
	}

	if(priv->windowTracker)
	{
		g_signal_handlers_disconnect_by_data(priv->windowTracker, self);
		g_object_unref(priv->windowTracker);
		priv->windowTracker=NULL;
	}

	if(priv->monitor)
	{
		g_signal_handlers_disconnect_by_data(priv->monitor, self);
		priv->monitor=NULL;
	}

	if(priv->workspace)
	{
		g_signal_handlers_disconnect_by_data(priv->workspace, self);
		priv->workspace=NULL;
	}

	if(priv->clickAction)
	{
		xfdashboard_actor_remove_action(XFDASHBOARD_ACTOR(self), priv->clickAction);
		priv->clickAction=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_live_workspace_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_live_workspace_set_property(GObject *inObject,
														guint inPropID,
														const GValue *inValue,
														GParamSpec *inSpec)
{
	XfdashboardLiveWorkspace			*self=XFDASHBOARD_LIVE_WORKSPACE(inObject);
	
	switch(inPropID)
	{
		case PROP_WORKSPACE:
			xfdashboard_live_workspace_set_workspace(self, g_value_get_object(inValue));
			break;

		case PROP_MONITOR:
			xfdashboard_live_workspace_set_monitor(self, g_value_get_object(inValue));
			break;

		// TODO: case PROP_BACKGROUND_IMAGE_TYPE:
			// TODO: xfdashboard_live_workspace_set_background_image_type(self, g_value_get_enum(inValue));
			// TODO: break;

		case PROP_SHOW_WORKSPACE_NAME:
			xfdashboard_live_workspace_set_show_workspace_name(self, g_value_get_boolean(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_live_workspace_get_property(GObject *inObject,
														guint inPropID,
														GValue *outValue,
														GParamSpec *inSpec)
{
	XfdashboardLiveWorkspace	*self=XFDASHBOARD_LIVE_WORKSPACE(inObject);

	switch(inPropID)
	{
		case PROP_WORKSPACE:
			g_value_set_object(outValue, self->priv->workspace);
			break;

		case PROP_MONITOR:
			g_value_set_object(outValue, self->priv->monitor);
			break;

		// TODO: case PROP_BACKGROUND_IMAGE_TYPE:
			// TODO: g_value_set_enum(outValue, self->priv->backgroundType);
			// TODO: break;

		case PROP_SHOW_WORKSPACE_NAME:
			g_value_set_boolean(outValue, self->priv->showWorkspaceName);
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
static void xfdashboard_live_workspace_class_init(XfdashboardLiveWorkspaceClass *klass)
{
	XfdashboardActorClass		*actorClass=XFDASHBOARD_ACTOR_CLASS(klass);
	GObjectClass				*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	actorClass->get_preferred_width=_xfdashboard_live_workspace_get_preferred_width;
	actorClass->get_preferred_height=_xfdashboard_live_workspace_get_preferred_height;
	actorClass->allocate=_xfdashboard_live_workspace_allocate;

	gobjectClass->dispose=_xfdashboard_live_workspace_dispose;
	gobjectClass->set_property=_xfdashboard_live_workspace_set_property;
	gobjectClass->get_property=_xfdashboard_live_workspace_get_property;

	/* Define properties */
	/**
	 * XfdashboardWorkspaceSelector:workspace:
	 *
	 * The #XfdashboardWindowTrackerWorkspace whose windows to show.
	 */
	XfdashboardLiveWorkspaceProperties[PROP_WORKSPACE]=
		g_param_spec_object("workspace",
								"Workspace",
								"The workspace to show",
								XFDASHBOARD_TYPE_WINDOW_TRACKER_WORKSPACE,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardWorkspaceSelector:monitor:
	 *
	 * The #XfdashboardWindowTrackerMonitor whose windows to show only or %NULL
	 * to not filter by any monitor.
	 */
	XfdashboardLiveWorkspaceProperties[PROP_MONITOR]=
		g_param_spec_object("monitor",
								"Monitor",
								"The monitor whose windows to show only",
								XFDASHBOARD_TYPE_WINDOW_TRACKER_MONITOR,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardWorkspaceSelector:background-image-type:
	 *
	 * The background type to show at background.
	 */
	// TODO: XfdashboardLiveWorkspaceProperties[PROP_BACKGROUND_IMAGE_TYPE]=
		// TODO: g_param_spec_enum("background-image-type",
							// TODO: "Background image type",
							// TODO: "Background image type",
							// TODO: XFDASHBOARD_TYPE_STAGE_BACKGROUND_IMAGE_TYPE,
							// TODO: XFDASHBOARD_STAGE_BACKGROUND_IMAGE_TYPE_NONE,
							// TODO: G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardWorkspaceSelector:show-workspace-name:
	 *
	 * A flag indicating if the name of workspace should be shown.
	 */
	XfdashboardLiveWorkspaceProperties[PROP_SHOW_WORKSPACE_NAME]=
		g_param_spec_boolean("show-workspace-name",
								"Show workspace name",
								"If TRUE the name of workspace should be shown",
								FALSE,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardLiveWorkspaceProperties);

	/* Define stylable properties */
	// TODO: xfdashboard_stylable_install_property(gobjectClass, XfdashboardLiveWorkspaceProperties[PROP_BACKGROUND_IMAGE_TYPE]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardLiveWorkspaceProperties[PROP_SHOW_WORKSPACE_NAME]);

	/* Define signals */
	/**
	 * XfdashboardLiveWorkspace::clicked:
	 * @self: The #XfdashboardLiveWorkspace sending this signal
	 *
	 * Emitted when a single click or a short single touch happened on this
	 * widget.
	 */
	XfdashboardLiveWorkspaceSignals[SIGNAL_CLICKED]=
		g_signal_new("clicked",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardLiveWorkspaceClass, clicked),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_live_workspace_init(XfdashboardLiveWorkspace *self)
{
	XfdashboardLiveWorkspacePrivate		*priv;

	priv=self->priv=xfdashboard_live_workspace_get_instance_private(self);

	/* Set default values */
	priv->windowTracker=xfdashboard_core_get_window_tracker();
	priv->workspace=NULL;
	// TODO: priv->backgroundType=XFDASHBOARD_STAGE_BACKGROUND_IMAGE_TYPE_NONE;
	priv->monitor=NULL;
	priv->showWorkspaceName=FALSE;
	priv->workspaceNameSpacing=0;

	/* Set up this widget */
	gtk_widget_set_sensitive(GTK_WIDGET(self), TRUE);

	/* Connect signals */
	priv->clickAction=xfdashboard_click_action_new();
	xfdashboard_actor_add_action(XFDASHBOARD_ACTOR(self), priv->clickAction);
	g_signal_connect_swapped(priv->clickAction,
								"clicked",
								G_CALLBACK(_xfdashboard_live_workspace_on_clicked),
								self);

	/* Create background actors but order of adding background children is important */
	priv->backgroundImageLayer=xfdashboard_live_window_simple_new();
	gtk_widget_set_visible(priv->backgroundImageLayer, FALSE);
	xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), priv->backgroundImageLayer);

	/* Create title actor */
	priv->titleWidget=xfdashboard_label_new();
	gtk_widget_set_sensitive(priv->titleWidget, FALSE);
	gtk_widget_set_visible(priv->titleWidget, FALSE);
	xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), priv->titleWidget);
	xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(priv->titleWidget), "title");

	/* Connect signals to window tracker */
	g_signal_connect_swapped(priv->windowTracker,
								"window-opened",
								G_CALLBACK(_xfdashboard_live_workspace_on_window_opened),
								self);
	g_signal_connect_swapped(priv->windowTracker,
								"window-closed",
								G_CALLBACK(_xfdashboard_live_workspace_on_window_closed),
								self);
	g_signal_connect_swapped(priv->windowTracker,
								"window-geometry-changed",
								G_CALLBACK(_xfdashboard_live_workspace_on_window_geometry_changed),
								self);
	g_signal_connect_swapped(priv->windowTracker,
								"window-state-changed",
								G_CALLBACK(_xfdashboard_live_workspace_on_window_state_changed),
								self);
	g_signal_connect_swapped(priv->windowTracker,
								"window-workspace-changed",
								G_CALLBACK(_xfdashboard_live_workspace_on_window_workspace_changed),
								self);
	g_signal_connect_swapped(priv->windowTracker,
								"window-stacking-changed",
								G_CALLBACK(_xfdashboard_live_workspace_on_window_stacking_changed),
								self);
	g_signal_connect_swapped(priv->windowTracker,
								"workspace-name-changed",
								G_CALLBACK(_xfdashboard_live_workspace_on_workspace_name_changed),
								self);
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_live_workspace_new:
 *
 * Creates a new widget to display windows of a workspace with live updates as
 * soon as a workspace is set with xfdashboard_live_workspace_set_workspace().
 *
 * Returns: (transfer full): a newly #XfdashboardLiveWorkspace widget
 */
GtkWidget* xfdashboard_live_workspace_new(void)
{
	return(GTK_WIDGET(g_object_new(XFDASHBOARD_TYPE_LIVE_WORKSPACE, NULL)));
}

/**
 * xfdashboard_live_workspace_new_for_workspace:
 * @inWorkspace: A #XfdashboardWindowTrackerWorkspace
 *
 * Creates a new widget to display windows of workspace at @inWorkspace with
 * live updates.
 *
 * Returns: (transfer full): a newly #XfdashboardLiveWorkspace widget
 */
GtkWidget* xfdashboard_live_workspace_new_for_workspace(XfdashboardWindowTrackerWorkspace *inWorkspace)
{
	g_return_val_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WORKSPACE(inWorkspace), NULL);

	return(GTK_WIDGET(g_object_new(XFDASHBOARD_TYPE_LIVE_WORKSPACE,
										"workspace", inWorkspace,
										NULL)));
}

/**
 * xfdashboard_live_workspace_get_workspace:
 * @self: A #XfdashboardLiveWorkspace
 *
 * Returns the monitor of type #XfdashboardWindowTrackerWorkspace whose windows
 * will be shown at @self.
 *
 * Returns: (transfer none): The woskspace whose windows to show
 */

XfdashboardWindowTrackerWorkspace* xfdashboard_live_workspace_get_workspace(XfdashboardLiveWorkspace *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_LIVE_WORKSPACE(self), NULL);

	return(self->priv->workspace);
}

/**
 * xfdashboard_live_workspace_set_workspace:
 * @self: A #XfdashboardLiveWorkspace
 * @inWorkspace: The #XfdashboardWindowTrackerWorkspace whose windows to show 
 *
 * Set the workspace @inWorkspace whose windows will be shown at @self.
 */
void xfdashboard_live_workspace_set_workspace(XfdashboardLiveWorkspace *self, XfdashboardWindowTrackerWorkspace *inWorkspace)
{
	XfdashboardLiveWorkspacePrivate		*priv;
	XfdashboardWindowTrackerWindow		*window;
	GtkWidget							*child;
	GList								*windows;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WORKSPACE(self));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WORKSPACE(inWorkspace));

	priv=self->priv;

	/* Only set value if it changes */
	if(inWorkspace==priv->workspace) return;

	/* Release old value */
	if(priv->workspace)
	{
		g_signal_handlers_disconnect_by_data(priv->workspace, self);
		priv->workspace=NULL;
	}

	/* Set new value
	 * Window tracker objects should never be refed or unrefed, so just set new value
	 */
	priv->workspace=inWorkspace;

	/* Destroy all window actors */
	for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Skip widget if it is not a live window */
		if(!XFDASHBOARD_IS_LIVE_WINDOW_SIMPLE(child)) continue;

		/* Check if it is really a window actor by retrieving associated window */
		window=xfdashboard_live_window_simple_get_window(XFDASHBOARD_LIVE_WINDOW_SIMPLE(child));
		if(!window || !XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(window)) continue;

		/* Do not destroy background image layer */
		if(child==priv->backgroundImageLayer) continue;

		/* Destroy window actor */
		gtk_widget_unparent(child);
	}

	/* Create windows for new workspace in stacked order */
	windows=xfdashboard_window_tracker_get_windows_stacked(priv->windowTracker);
	for( ; windows; windows=g_list_next(windows))
	{
		/* Get window */
		window=XFDASHBOARD_WINDOW_TRACKER_WINDOW(windows->data);
		if(!window) continue;

		/* Create window actor only if window is visible */
		if(!_xfdashboard_live_workspace_is_visible_window(self, window)) continue;

		/* Create actor for window */
		_xfdashboard_live_workspace_create_and_add_window_widget(self, window);
	}

	/* Set name of workspace at title actor */
	_xfdashboard_live_workspace_on_workspace_name_changed(self, inWorkspace, NULL);

	/* Notify about property change */
	g_object_notify_by_pspec(G_OBJECT(self), XfdashboardLiveWorkspaceProperties[PROP_WORKSPACE]);
}

/**
 * xfdashboard_live_workspace_get_monitor:
 * @self: A #XfdashboardLiveWorkspace
 *
 * Returns the monitor of type #XfdashboardWindowTrackerMonitor whose windows
 * will be shown only at @self. If no filtering will be done, %NULL will be
 * returned.
 *
 * Returns: (transfer none): The monitor whose windows to show or %NULL
 */
XfdashboardWindowTrackerMonitor* xfdashboard_live_workspace_get_monitor(XfdashboardLiveWorkspace *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_LIVE_WORKSPACE(self), NULL);

	return(self->priv->monitor);
}

/**
 * xfdashboard_live_workspace_set_monitor:
 * @self: A #XfdashboardLiveWorkspace
 * @inMonitor: The #XfdashboardWindowTrackerMonitor whose windows to show or %NULL
 *
 * Set the monitor @inMonitor whose windows will be shown only at @self. If no
 * filtering should be applied, pass %NULL at @inMonitor.
 */
void xfdashboard_live_workspace_set_monitor(XfdashboardLiveWorkspace *self, XfdashboardWindowTrackerMonitor *inMonitor)
{
	XfdashboardLiveWorkspacePrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WORKSPACE(self));
	g_return_if_fail(!inMonitor || XFDASHBOARD_IS_WINDOW_TRACKER_MONITOR(inMonitor));

	priv=self->priv;

	/* Set value if changed */
	if(priv->monitor!=inMonitor)
	{
		/* Release old value */
		if(priv->monitor)
		{
			g_signal_handlers_disconnect_by_data(priv->monitor, self);
			priv->monitor=NULL;
		}

		/* Set new value
		 * Window tracker objects should never be refed or unrefed, so just set
		 * new value.
		 */
		if(inMonitor)
		{
			priv->monitor=inMonitor;
			g_signal_connect_swapped(priv->monitor,
										"geometry-changed",
										G_CALLBACK(_xfdashboard_live_workspace_on_monitor_geometry_changed),
										self);
		}

		/* Force a relayout of this widget to update appearance */
		xfdashboard_actor_queue_resize(XFDASHBOARD_ACTOR(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardLiveWorkspaceProperties[PROP_MONITOR]);
	}
}

/**
 * xfdashboard_live_workspace_get_background_image_type:
 * @self: A #XfdashboardLiveWorkspace
 *
 * Returns the background type set at @self.
 *
 * Returns: The background type of type #XfdashboardStageBackgroundImageType
 */
// TODO: XfdashboardStageBackgroundImageType xfdashboard_live_workspace_get_background_image_type(XfdashboardLiveWorkspace *self)
// TODO: {
	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_LIVE_WORKSPACE(self), XFDASHBOARD_STAGE_BACKGROUND_IMAGE_TYPE_NONE);

	// TODO: return(self->priv->backgroundType);
// TODO: }

/**
 * xfdashboard_live_workspace_set_background_image_type:
 * @self: A #XfdashboardLiveWorkspace
 * @inType: A #XfdashboardStageBackgroundImageType
 *
 * Sets the background type to @inType at @self.
 */
// TODO: void xfdashboard_live_workspace_set_background_image_type(XfdashboardLiveWorkspace *self, XfdashboardStageBackgroundImageType inType)
// TODO: {
	// TODO: XfdashboardLiveWorkspacePrivate		*priv;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_LIVE_WORKSPACE(self));
	// TODO: g_return_if_fail(inType<=XFDASHBOARD_STAGE_BACKGROUND_IMAGE_TYPE_DESKTOP);

	// TODO: priv=self->priv;

	// TODO: /* Set value if changed */
	// TODO: if(priv->backgroundType!=inType)
	// TODO: {
		// TODO: /* Set value */
		// TODO: priv->backgroundType=inType;

		// TODO: /* Set up background actor depending on type */
		// TODO: if(priv->backgroundImageLayer)
		// TODO: {
			// TODO: switch(priv->backgroundType)
			// TODO: {
				// TODO: case XFDASHBOARD_STAGE_BACKGROUND_IMAGE_TYPE_DESKTOP:
					// TODO: {
						// TODO: XfdashboardWindowTrackerWindow	*backgroundWindow;

						// TODO: backgroundWindow=xfdashboard_window_tracker_get_root_window(priv->windowTracker);
						// TODO: if(backgroundWindow)
						// TODO: {
							// TODO: xfdashboard_live_window_simple_set_window(XFDASHBOARD_LIVE_WINDOW_SIMPLE(priv->backgroundImageLayer), backgroundWindow);
							// TODO: gtk_widget_show(priv->backgroundImageLayer);
							// TODO: XFDASHBOARD_DEBUG(self, ACTOR,
												// TODO: "Desktop window was found and set up as background image for workspace '%s'",
												// TODO: xfdashboard_window_tracker_workspace_get_name(priv->workspace));
						// TODO: }
							// TODO: else
							// TODO: {
								// TODO: g_signal_connect_swapped(priv->windowTracker,
															// TODO: "window-opened",
															// TODO: G_CALLBACK(_xfdashboard_live_workspace_on_desktop_window_opened),
															// TODO: self);
								// TODO: XFDASHBOARD_DEBUG(self, ACTOR,
													// TODO: "Desktop window was not found. Setting up signal to get notified when desktop window might be opened for workspace '%s'",
													// TODO: xfdashboard_window_tracker_workspace_get_name(priv->workspace));
							// TODO: }
					// TODO: }
					// TODO: break;

				// TODO: default:
					// TODO: xfdashboard_live_window_simple_set_window(XFDASHBOARD_LIVE_WINDOW_SIMPLE(priv->backgroundImageLayer), NULL);
					// TODO: gtk_widget_hide(priv->backgroundImageLayer);
					// TODO: break;
			// TODO: }
		// TODO: }

		// TODO: /* Notify about property change */
		// TODO: g_object_notify_by_pspec(G_OBJECT(self), XfdashboardLiveWorkspaceProperties[PROP_BACKGROUND_IMAGE_TYPE]);
	// TODO: }
// TODO: }

/**
 * xfdashboard_live_workspace_get_show_workspace_name:
 * @self: A #XfdashboardLiveWorkspace
 *
 * Determines if the name of workspace should be shown at @self,
 *
 * Returns: %TRUE if name of workspace should be shown, otherwise %FALSE
 */
gboolean xfdashboard_live_workspace_get_show_workspace_name(XfdashboardLiveWorkspace *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_LIVE_WORKSPACE(self), TRUE);

	return(self->priv->showWorkspaceName);
}

/**
 * xfdashboard_live_workspace_set_show_workspace_name:
 * @self: A #XfdashboardLiveWorkspace
 * @inIsVisible: %TRUE if name of workspace should be shown or %FALSE to hide it
 *
 * Sets if the name of workspace should be shown at @self. If set to %TRUE it
 * will be shown and hidden if set to %FALSE.
 */
void xfdashboard_live_workspace_set_show_workspace_name(XfdashboardLiveWorkspace *self, gboolean inIsVisible)
{
	XfdashboardLiveWorkspacePrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WORKSPACE(self));

	priv=self->priv;

	/* Set value if changed */
	if(priv->showWorkspaceName!=inIsVisible)
	{
		/* Set value */
		priv->showWorkspaceName=inIsVisible;

		/* Depending on value show or hide workspace name actor */
		gtk_widget_set_visible(priv->titleWidget, priv->showWorkspaceName);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardLiveWorkspaceProperties[PROP_SHOW_WORKSPACE_NAME]);
	}
}
