/*
 * workspace-selector: Workspace selector box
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
 * SECTION:workspace-selector
 * @short_description: A widget to choose between workspaces
 * @include: libxfdashboard/libxfdashboard.h
 *
 * The #XfdashboardWorkspaceSelector widget displays a #XfdashboardLiveWorkspace
 * for each workspace determined by the #XfdashboardWindowTracker. It allows
 * the selection of a workspace by clicking a #XfdashboardWindowTracker.
 *
 * The maximal size of each #XfdashboardLiveWorkspace can be set statically with
 * xfdashboard_workspace_selector_set_maximum_size() or can be calculated
 * dynamically by a fraction with
 * xfdashboard_workspace_selector_set_maximum_fraction().
 *
 * A #XfdashboardWorkspaceSelector is usually created in the layout definition
 * of a theme but it can also be created with xfdashboard_workspace_selector_new()
 * followed by a call to xfdashboard_workspace_selector_set_orientation() or
 * with xfdashboard_workspace_selector_new_with_orientation() for short.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/workspace-selector.h>

#include <glib/gi18n-lib.h>
#include <math.h>

#include <libxfdashboard/application-button.h>
#include <libxfdashboard/core.h>
#include <libxfdashboard/drop-action.h>
#include <libxfdashboard/enums.h>
#include <libxfdashboard/live-window.h>
#include <libxfdashboard/live-workspace.h>
#include <libxfdashboard/window-tracker.h>
#include <libxfdashboard/windows-view.h>
#include <libxfdashboard/utils.h>
#include <libxfdashboard/debug.h>


/* Define this class in GObject system */
static void _xfdashboard_workspace_selector_focusable_iface_init(XfdashboardFocusableInterface *iface);

struct _XfdashboardWorkspaceSelectorPrivate
{
	/* Properties related */
	gint								spacing;
	GtkOrientation						orientation;
	gint								maxSize;
	gfloat								maxFraction;
	gboolean							usingFraction;
	gboolean							showCurrentMonitorOnly;

	/* Instance related */
	XfdashboardWindowTracker			*windowTracker;
	XfdashboardWindowTrackerWorkspace	*activeWorkspace;

	GtkEventController					*scrollChangingWorkspaceController;
};

G_DEFINE_TYPE_WITH_CODE(XfdashboardWorkspaceSelector,
						xfdashboard_workspace_selector,
						XFDASHBOARD_TYPE_ACTOR,
						G_ADD_PRIVATE(XfdashboardWorkspaceSelector)
						G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_FOCUSABLE, _xfdashboard_workspace_selector_focusable_iface_init))

/* Properties */
enum
{
	PROP_0,

	PROP_SPACING,

	PROP_ORIENTATION,

	PROP_MAX_SIZE,
	PROP_MAX_FRACTION,
	PROP_USING_FRACTION,

	PROP_SHOW_CURRENT_MONITOR_ONLY,

	PROP_LAST
};

static GParamSpec* XfdashboardWorkspaceSelectorProperties[PROP_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */
#define DEFAULT_MAX_SIZE			256
#define DEFAULT_MAX_FRACTION		0.25f
#define DEFAULT_USING_FRACTION		TRUE
#define DEFAULT_ORIENTATION			GTK_ORIENTATION_VERTICAL

/* Get maximum horizontal or vertical size either by static size or fraction */
static gint _xfdashboard_workspace_selector_get_max_size_internal(XfdashboardWorkspaceSelector *self)
{
	XfdashboardWorkspaceSelectorPrivate		*priv;
	XfdashboardStageInterface				*stageInterface;
	GtkRequisition							stageSize;
	gint									size;
	gfloat									fraction;

	g_return_val_if_fail(XFDASHBOARD_IS_WORKSPACE_SELECTOR(self), 0);

	priv=self->priv;

	/* Get size of monitor of stage interface where this widget is shown at
	 * to determine maximum size by fraction or to update maximum size or
	 * fraction and send notifications.
	 */
	stageInterface=xfdashboard_get_stage_of_widget(GTK_WIDGET(self));
	if(!stageInterface) return(0);

	gtk_widget_get_preferred_size(GTK_WIDGET(stageInterface), NULL, &stageSize);

	/* If fraction should be used to determine maximum size, get width or height
	 * of stage depending on orientation and calculate size by fraction
	 */
	if(priv->usingFraction)
	{
		/* Calculate size by fraction */
		if(priv->orientation==GTK_ORIENTATION_HORIZONTAL) size=stageSize.height*priv->maxFraction;
			else size=stageSize.width*priv->maxFraction;

		/* Update maximum size if it has changed */
		if(priv->maxSize!=size)
		{
			priv->maxSize=size;

			/* Notify about property change */
			g_object_notify_by_pspec(G_OBJECT(self), XfdashboardWorkspaceSelectorProperties[PROP_MAX_SIZE]);
		}

		return(size);
	}

	/* Calculate fraction from size */
	if(priv->orientation==GTK_ORIENTATION_HORIZONTAL) fraction=priv->maxSize/stageSize.height;
		else fraction=priv->maxSize/stageSize.width;

	/* Update maximum fraction if it has changed */
	if(priv->maxFraction!=fraction)
	{
		priv->maxFraction=fraction;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardWorkspaceSelectorProperties[PROP_MAX_FRACTION]);
	}

	/* Otherwise return static maximum size configured */
	return(priv->maxSize);
}

/* Find live workspace widget for native workspace */
static XfdashboardLiveWorkspace* _xfdashboard_workspace_selector_find_widget_for_workspace(XfdashboardWorkspaceSelector *self,
																							XfdashboardWindowTrackerWorkspace *inWorkspace)
{
	GtkWidget							*child;

	g_return_val_if_fail(XFDASHBOARD_IS_WORKSPACE_SELECTOR(self), NULL);
	g_return_val_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WORKSPACE(inWorkspace), NULL);

	/* Iterate through list of current widgets and find the one for requested workspace */
	for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Only check live workspace widgets */
		if(!XFDASHBOARD_IS_LIVE_WORKSPACE(child)) continue;

		/* Check if currently iterated child is the one for requested workspace */
		if(xfdashboard_live_workspace_get_workspace(XFDASHBOARD_LIVE_WORKSPACE(child))==inWorkspace)
		{
			/* Return widget found */
			return(XFDASHBOARD_LIVE_WORKSPACE(child));
		}
	}

	/* If we get here we did not find the workspace and we return NULL */
	return(NULL);
}

/* Get height of a child of this widget */
static void _xfdashboard_workspace_selector_get_preferred_height_for_child(XfdashboardWorkspaceSelector *self,
																			GtkWidget *inChild,
																			gint inForWidth,
																			gint *outMinHeight,
																			gint *outNaturalHeight)
{
	XfdashboardWorkspaceSelectorPrivate		*priv;
	gint									minHeight, naturalHeight;
	gint									maxSize;

	g_return_if_fail(XFDASHBOARD_IS_WORKSPACE_SELECTOR(self));
	g_return_if_fail(GTK_IS_WIDGET(inChild));

	priv=self->priv;

	/* Set up default values */
	minHeight=naturalHeight=0;

	/* Determine height for horizontal orientation ... */
	if(priv->orientation==GTK_ORIENTATION_HORIZONTAL)
	{
		/* Get preferred height of child */
		gtk_widget_measure(inChild, GTK_ORIENTATION_VERTICAL, inForWidth, &minHeight, &naturalHeight, NULL, NULL);

		/* Adjust child's height to maximum height */
		maxSize=_xfdashboard_workspace_selector_get_max_size_internal(self)-(2*priv->spacing);
		if(maxSize>=0)
		{
			/* Adjust minimum height if it exceed limit */
			if(minHeight>maxSize) minHeight=maxSize;

			/* Adjust natural height if it exceed limit */
			if(naturalHeight>maxSize) naturalHeight=maxSize;
		}
	}
		/* ... otherwise determine height for vertical orientation */
		else
		{
			/* Adjust requested width to maximum width */
			maxSize=_xfdashboard_workspace_selector_get_max_size_internal(self)-(2*priv->spacing);
			if(maxSize>=0 && inForWidth>maxSize) inForWidth=maxSize;

			/* Get height of child */
			gtk_widget_measure(inChild, GTK_ORIENTATION_VERTICAL, inForWidth, &minHeight, &naturalHeight, NULL, NULL);
		}

	/* Store sizes computed */
	if(outMinHeight) *outMinHeight=minHeight;
	if(outNaturalHeight) *outNaturalHeight=naturalHeight;
}

/* Get width of a child of this widget */
static void _xfdashboard_workspace_selector_get_preferred_width_for_child(XfdashboardWorkspaceSelector *self,
																			GtkWidget *inChild,
																			gint inForHeight,
																			gint *outMinWidth,
																			gint *outNaturalWidth)
{
	XfdashboardWorkspaceSelectorPrivate		*priv;
	gint									minWidth, naturalWidth;
	gint									maxSize;

	g_return_if_fail(XFDASHBOARD_IS_WORKSPACE_SELECTOR(self));
	g_return_if_fail(GTK_IS_WIDGET(inChild));

	priv=self->priv;

	/* Set up default values */
	minWidth=naturalWidth=0;

	/* Determine width for horizontal orientation ... */
	if(priv->orientation==GTK_ORIENTATION_HORIZONTAL)
	{
		/* Adjust requested height to maximum height */
		maxSize=_xfdashboard_workspace_selector_get_max_size_internal(self)-(2*priv->spacing);
		if(maxSize>=0 && inForHeight>maxSize) inForHeight=maxSize;

		/* Get width of child */
		gtk_widget_measure(inChild, GTK_ORIENTATION_HORIZONTAL, inForHeight, &minWidth, &naturalWidth, NULL, NULL);
	}
		/* ... otherwise determine height for vertical orientation */
		else
		{
			/* Get width of child */
			gtk_widget_measure(inChild, GTK_ORIENTATION_HORIZONTAL, inForHeight, &minWidth, &naturalWidth, NULL, NULL);

			/* Adjust child's width to maximum width */
			maxSize=_xfdashboard_workspace_selector_get_max_size_internal(self)-(2*priv->spacing);
			if(maxSize>=0)
			{
				/* Adjust minimum width if it exceed limit */
				if(minWidth>maxSize) minWidth=maxSize;

				/* Adjust natural width if it exceed limit */
				if(naturalWidth>maxSize) naturalWidth=maxSize;
			}
		}

	/* Store sizes computed */
	if(outMinWidth) *outMinWidth=minWidth;
	if(outNaturalWidth) *outNaturalWidth=naturalWidth;
}

/* Drag of an widget to this widget as drop target begins */
static gboolean _xfdashboard_workspace_selector_on_drop_begin(XfdashboardLiveWorkspace *self,
																XfdashboardDragAction *inDragAction,
																gpointer inUserData)
{
	GtkWidget						*dragSource;
	GtkWidget						*draggedWidget;
	gboolean						canHandle;

	g_return_val_if_fail(XFDASHBOARD_IS_LIVE_WORKSPACE(self), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inDragAction), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_DROP_ACTION(inUserData), FALSE);

	canHandle=FALSE;

	/* Get source where dragging started and widget being dragged */
	dragSource=xfdashboard_drag_action_get_source(inDragAction);
	draggedWidget=xfdashboard_drag_action_get_dragged_widget(inDragAction);

	/* We can handle dragged widget if it is a live window and its source
	 * is windows view.
	 */
	if(XFDASHBOARD_IS_WINDOWS_VIEW(dragSource) &&
		XFDASHBOARD_IS_LIVE_WINDOW(draggedWidget))
	{
		canHandle=TRUE;
	}

	/* We can handle dragged widget if it is a live window and its source
	 * is a live workspace
	 */
	if(XFDASHBOARD_IS_LIVE_WORKSPACE(dragSource) &&
		XFDASHBOARD_IS_LIVE_WINDOW_SIMPLE(draggedWidget))
	{
		canHandle=TRUE;
	}

	/* We can handle dragged widget if it is an application button */
	if(XFDASHBOARD_IS_APPLICATION_BUTTON(draggedWidget))
	{
		canHandle=TRUE;
	}

	/* Return TRUE if we can handle dragged widget in this drop target
	 * otherwise FALSE
	 */
	return(canHandle);
}

/* Dragged widget was dropped on this drop target */
static void _xfdashboard_workspace_selector_on_drop_drop(XfdashboardLiveWorkspace *self,
															XfdashboardDragAction *inDragAction,
															gint inX,
															gint inY,
															gpointer inUserData)
{
	GtkWidget							*draggedWidget;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WORKSPACE(self));
	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inDragAction));
	g_return_if_fail(XFDASHBOARD_IS_DROP_ACTION(inUserData));

	/* Get dragged widget */
	draggedWidget=xfdashboard_drag_action_get_dragged_widget(inDragAction);

	/* Check if dragged widget is a window so move window to workspace */
	if(XFDASHBOARD_IS_LIVE_WINDOW_SIMPLE(draggedWidget))
	{
		XfdashboardWindowTrackerWindow	*window;

		/* Get window */
		window=xfdashboard_live_window_simple_get_window(XFDASHBOARD_LIVE_WINDOW_SIMPLE(draggedWidget));
		g_return_if_fail(window);

		/* Move window to workspace */
		xfdashboard_window_tracker_window_move_to_workspace(window, xfdashboard_live_workspace_get_workspace(self));
	}

	/* Check if dragged widget is a application button so launch app at workspace */
	if(XFDASHBOARD_IS_APPLICATION_BUTTON(draggedWidget))
	{
		XfdashboardApplicationButton	*button;
		GAppLaunchContext				*context;

		/* Get application button */
		button=XFDASHBOARD_APPLICATION_BUTTON(draggedWidget);

		/* Launch application at workspace where application button was dropped */
		context=xfdashboard_create_app_context(xfdashboard_live_workspace_get_workspace(self));
		xfdashboard_application_button_execute(button, context);
		g_object_unref(context);
	}
}

/* A live workspace was clicked */
static void _xfdashboard_workspace_selector_on_workspace_clicked(XfdashboardWorkspaceSelector *self,
																	gpointer inUserData)
{
	XfdashboardLiveWorkspace	*liveWorkspace;

	g_return_if_fail(XFDASHBOARD_IS_WORKSPACE_SELECTOR(self));
	g_return_if_fail(XFDASHBOARD_IS_LIVE_WORKSPACE(inUserData));

	liveWorkspace=XFDASHBOARD_LIVE_WORKSPACE(inUserData);

	/* Active workspace */
	xfdashboard_window_tracker_workspace_activate(xfdashboard_live_workspace_get_workspace(liveWorkspace));

	/* Request core to quit */
	xfdashboard_core_quit(NULL);
}

/* A workspace was destroyed */
static void _xfdashboard_workspace_selector_on_workspace_removed(XfdashboardWorkspaceSelector *self,
																	XfdashboardWindowTrackerWorkspace *inWorkspace,
																	gpointer inUserData)
{
	XfdashboardLiveWorkspace		*liveWorkspace;

	g_return_if_fail(XFDASHBOARD_IS_WORKSPACE_SELECTOR(self));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WORKSPACE(inWorkspace));

	/* Iterate through children and find workspace to destroy */
	liveWorkspace=_xfdashboard_workspace_selector_find_widget_for_workspace(self, inWorkspace);
	if(liveWorkspace) gtk_widget_unparent(GTK_WIDGET(liveWorkspace));
}

/* A workspace was created */
static void _xfdashboard_workspace_selector_on_workspace_added(XfdashboardWorkspaceSelector *self,
																XfdashboardWindowTrackerWorkspace *inWorkspace,
																gpointer inUserData)
{
	XfdashboardWorkspaceSelectorPrivate		*priv;
	GtkWidget								*widget;
	gint									index;
	XfdashboardAction						*action;

	g_return_if_fail(XFDASHBOARD_IS_WORKSPACE_SELECTOR(self));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WORKSPACE(inWorkspace));

	priv=self->priv;

	/* Get index of workspace for insertion */
	index=xfdashboard_window_tracker_workspace_get_number(inWorkspace);

	/* Create new live workspace widget and insert at index */
	widget=xfdashboard_live_workspace_new_for_workspace(inWorkspace);
	if(priv->showCurrentMonitorOnly)
	{
		XfdashboardStageInterface			*stageInterface;
		XfdashboardWindowTrackerMonitor		*monitor;

		/* Get parent stage interface */
		stageInterface=xfdashboard_get_stage_of_widget(GTK_WIDGET(self));

		/* Get monitor of stage interface if available */
		monitor=NULL;
		if(stageInterface) monitor=xfdashboard_stage_interface_get_monitor(stageInterface);

		/* Set monitor at newly created live workspace widget */
		xfdashboard_live_workspace_set_monitor(XFDASHBOARD_LIVE_WORKSPACE(widget), monitor);
	}
	g_signal_connect_swapped(widget, "clicked", G_CALLBACK(_xfdashboard_workspace_selector_on_workspace_clicked), self);
	xfdashboard_actor_insert_child_at_index(XFDASHBOARD_ACTOR(self), widget, index);

	action=xfdashboard_drop_action_new();
	xfdashboard_actor_add_action(XFDASHBOARD_ACTOR(widget), action);
	g_signal_connect_swapped(action, "begin", G_CALLBACK(_xfdashboard_workspace_selector_on_drop_begin), widget);
	g_signal_connect_swapped(action, "drop", G_CALLBACK(_xfdashboard_workspace_selector_on_drop_drop), widget);
}

/* The active workspace has changed */
static void _xfdashboard_workspace_selector_on_active_workspace_changed(XfdashboardWorkspaceSelector *self,
																		XfdashboardWindowTrackerWorkspace *inPreviousWorkspace,
																		gpointer inUserData)
{
	XfdashboardWorkspaceSelectorPrivate		*priv;
	XfdashboardLiveWorkspace				*liveWorkspace;
	XfdashboardWindowTrackerWorkspace		*workspace;

	g_return_if_fail(XFDASHBOARD_IS_WORKSPACE_SELECTOR(self));

	priv=self->priv;

	/* Unmark previous workspace */
	if(inPreviousWorkspace)
	{
		/* Remove style from previous workspace */
		liveWorkspace=_xfdashboard_workspace_selector_find_widget_for_workspace(self, inPreviousWorkspace);
		if(liveWorkspace)
		{
			xfdashboard_stylable_remove_class(XFDASHBOARD_STYLABLE(liveWorkspace), "active-workspace");
		}

		/* Forget previous active workspace */
		priv->activeWorkspace=NULL;
	}

	/* Mark new active workspace */
	workspace=xfdashboard_window_tracker_get_active_workspace(priv->windowTracker);
	if(workspace)
	{
		/* Remember new active workspace */
		priv->activeWorkspace=workspace;

		/* Add style to new workspace */
		liveWorkspace=_xfdashboard_workspace_selector_find_widget_for_workspace(self, priv->activeWorkspace);
		if(liveWorkspace)
		{
			xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(liveWorkspace), "active-workspace");
		}
	}
}

/* A scroll event occured in workspace selector (e.g. by mouse-wheel) */
static gboolean _xfdashboard_workspace_selector_on_scroll_event(XfdashboardWorkspaceSelector *self,
																gdouble inDeltaX,
																gdouble inDeltaY,
																gpointer inUserData)
{
	XfdashboardWorkspaceSelectorPrivate		*priv;
	GtkEventControllerScroll				*controller;
	GdkScrollUnit							unit;
	gint									direction;
	gint									currentWorkspace;
	gint									maxWorkspace;
	XfdashboardWindowTrackerWorkspace		*workspace;

	g_return_val_if_fail(XFDASHBOARD_IS_WORKSPACE_SELECTOR(self), GDK_EVENT_PROPAGATE);
	g_return_val_if_fail(GTK_IS_EVENT_CONTROLLER_SCROLL(inUserData), GDK_EVENT_STOP);

	priv=self->priv;
	controller=GTK_EVENT_CONTROLLER_SCROLL(inUserData);

	/* Get source of scroll event and check for mouse wheel as we can only
	 * this kind of source. In this case propagate event to get it handled by
	 * next widget in chain.
	 */
	unit=gtk_event_controller_scroll_get_unit(controller);
	if(unit!=GDK_SCROLL_UNIT_WHEEL) return(GDK_EVENT_PROPAGATE);

	/* Depending on scroll direction find the workspace to scroll to */
	if(ABS(inDeltaX)>ABS(inDeltaY))
	{
		if(inDeltaX>0) direction=1;
			else direction=-1;
	}
		else
		{
			if(inDeltaY>0) direction=1;
				else direction=-1;
		}

	/* Get next workspace in scroll direction */
	currentWorkspace=xfdashboard_window_tracker_workspace_get_number(priv->activeWorkspace);
	maxWorkspace=xfdashboard_window_tracker_get_workspaces_count(priv->windowTracker);

	currentWorkspace+=direction;
	if(currentWorkspace<0 || currentWorkspace>=maxWorkspace) return(GDK_EVENT_STOP);

	/* Activate new workspace */
	workspace=xfdashboard_window_tracker_get_workspace_by_number(priv->windowTracker, currentWorkspace);
	xfdashboard_window_tracker_workspace_activate(workspace);

	return(GDK_EVENT_STOP);
}


/* IMPLEMENTATION: XfdashboardActor */

/* Get preferred height of widget */
static void _xfdashboard_workspace_selector_get_preferred_height(XfdashboardActor *inActor,
																	gint inWidth,
																	gint *outMinimumHeight,
																	gint *outNaturalHeight)
{
	XfdashboardWorkspaceSelector			*self;
	XfdashboardWorkspaceSelectorPrivate		*priv;
	gint									minHeight, naturalHeight;
	GtkWidget								*child;
	gint									childMinHeight, childNaturalHeight;
	gint									numberChildren;
	gint									requestChildSize;
	gint									maxSize;

	g_return_if_fail(XFDASHBOARD_IS_WORKSPACE_SELECTOR(inActor));

	self=XFDASHBOARD_WORKSPACE_SELECTOR(inActor);
	priv=self->priv;
	minHeight=naturalHeight=0;

	/* Determine width for horizontal orientation ... */
	if(priv->orientation==GTK_ORIENTATION_HORIZONTAL)
	{
		/* Determine maximum size */
		maxSize=_xfdashboard_workspace_selector_get_max_size_internal(self)-(2*priv->spacing);

		/* Count visible children */
		numberChildren=0;
		for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
		{
			/* Only count visible children */
			if(xfdashboard_actor_should_layout(GTK_WIDGET(child))) numberChildren++;
		}

		/* All workspace widgets should have the same size because they
		 * reside on the same screen and share its size. That's why
		 * we can devide the requested size (reduced by spacings) by
		 * the number of visible widgets to get the preferred size for
		 * the "requested size" of each widget.
		 */
		requestChildSize=-1;
		if(numberChildren>0 && inWidth>=0)
		{
			requestChildSize=inWidth;
			requestChildSize-=(numberChildren+1)*priv->spacing;
			requestChildSize/=numberChildren;
		}

		for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
		{
			/* Only handle visible children */
			if(!xfdashboard_actor_should_layout(GTK_WIDGET(child))) continue;

			/* Get child's size */
			_xfdashboard_workspace_selector_get_preferred_height_for_child(self,
																			child,
																			requestChildSize,
																			&childMinHeight,
																			&childNaturalHeight);

			/* Adjust size to maximal size allowed */
			childMinHeight=MIN(maxSize, childMinHeight);
			childNaturalHeight=MIN(maxSize, childNaturalHeight);

			/* Determine heights */
			minHeight=MAX(minHeight, childMinHeight);
			naturalHeight=MAX(naturalHeight, childNaturalHeight);
		}

		/* Add spacing between children and spacing as padding */
		if(numberChildren>0)
		{
			minHeight+=2*priv->spacing;
			naturalHeight+=2*priv->spacing;
		}
	}
		/* ... otherwise determine height for vertical orientation */
		else
		{
			/* Reduce requested width by spacing */
			if(inWidth>=0) inWidth-=2*priv->spacing;

			/* Calculate children heights */
			numberChildren=0;
			for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
			{
				/* Only handle visible children */
				if(!xfdashboard_actor_should_layout(GTK_WIDGET(child))) continue;

				/* Get child's size */
				_xfdashboard_workspace_selector_get_preferred_height_for_child(self,
																				child,
																				inWidth,
																				&childMinHeight,
																				&childNaturalHeight);

				/* Sum heights */
				minHeight+=childMinHeight;
				naturalHeight+=childNaturalHeight;

				/* Count visible children */
				numberChildren++;
			}

			/* Add spacing between children and spacing as padding */
			if(numberChildren>0)
			{
				minHeight+=(numberChildren+1)*priv->spacing;
				naturalHeight+=(numberChildren+1)*priv->spacing;
			}
		}

	/* Store sizes computed */
	if(outMinimumHeight) *outMinimumHeight=minHeight;
	if(outNaturalHeight) *outNaturalHeight=naturalHeight;
}

/* Get preferred width of widget */
static void _xfdashboard_workspace_selector_get_preferred_width(XfdashboardActor *inActor,
																gint inHeight,
																gint *outMinimumWidth,
																gint *outNaturalWidth)
{
	XfdashboardWorkspaceSelector			*self;
	XfdashboardWorkspaceSelectorPrivate		*priv;
	gint									minWidth, naturalWidth;
	GtkWidget								*child;
	gint									childMinWidth, childNaturalWidth;
	gint									numberChildren;
	gint									requestChildSize;
	gint									maxSize;

	g_return_if_fail(XFDASHBOARD_IS_WORKSPACE_SELECTOR(inActor));

	self=XFDASHBOARD_WORKSPACE_SELECTOR(inActor);
	priv=self->priv;
	minWidth=naturalWidth=0;

	/* Determine width for horizontal orientation ... */
	if(priv->orientation==GTK_ORIENTATION_HORIZONTAL)
	{
		/* Reduce requested height by spacing */
		if(inHeight>=0) inHeight-=2*priv->spacing;

		/* Calculate children widths */
		numberChildren=0;
		for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
		{
			/* Only handle visible children */
			if(!xfdashboard_actor_should_layout(GTK_WIDGET(child))) continue;

			/* Get child's size */
			_xfdashboard_workspace_selector_get_preferred_width_for_child(self,
																			child,
																			inHeight,
																			&childMinWidth,
																			&childNaturalWidth);

			/* Sum widths */
			minWidth+=childMinWidth;
			naturalWidth+=childNaturalWidth;

			/* Count visible children */
			numberChildren++;
		}

		/* Add spacing between children and spacing as padding */
		if(numberChildren>0)
		{
			minWidth+=(numberChildren+1)*priv->spacing;
			naturalWidth+=(numberChildren+1)*priv->spacing;
		}
	}
		/* ... otherwise determine height for vertical orientation */
		else
		{
			/* Determine maximum size */
			maxSize=_xfdashboard_workspace_selector_get_max_size_internal(self)-(2*priv->spacing);

			/* Count visible children */
			numberChildren=0;
			for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
			{
				/* Only check visible children */
				if(xfdashboard_actor_should_layout(GTK_WIDGET(child))) numberChildren++;
			}

			/* All workspace widgets should have the same size because they
			 * reside on the same screen and share its size. That's why
			 * we can devide the requested size (reduced by spacings) by
			 * the number of visible widgets to get the preferred size for
			 * the "requested size" of each widget.
			 */
			requestChildSize=-1;
			if(numberChildren>0 && inHeight>=0)
			{
				requestChildSize=inHeight;
				requestChildSize-=(numberChildren+1)*priv->spacing;
				requestChildSize/=numberChildren;
			}

			for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
			{
				/* Only handle visible children */
				if(!xfdashboard_actor_should_layout(GTK_WIDGET(child))) continue;

				/* Get child's size */
				_xfdashboard_workspace_selector_get_preferred_width_for_child(self,
																				child,
																				requestChildSize,
																				&childMinWidth,
																				&childNaturalWidth);

				/* Adjust size to maximal size allowed */
				childMinWidth=MIN(maxSize, childMinWidth);
				childNaturalWidth=MIN(maxSize, childNaturalWidth);

				/* Determine widths */
				minWidth=MAX(minWidth, childMinWidth);
				naturalWidth=MAX(naturalWidth, childNaturalWidth);
			}

			/* Add spacing between children and spacing as padding */
			if(numberChildren>0)
			{
				minWidth+=2*priv->spacing;
				naturalWidth+=2*priv->spacing;
			}
		}

	/* Store sizes computed */
	if(outMinimumWidth) *outMinimumWidth=minWidth;
	if(outNaturalWidth) *outNaturalWidth=naturalWidth;
}

/* Allocate position and size of container and its children */
static void _xfdashboard_workspace_selector_allocate(XfdashboardActor *inActor,
														const GtkAllocation *inAllocation,
														gint inBaseline)
{
	XfdashboardWorkspaceSelector			*self;
	XfdashboardWorkspaceSelectorPrivate		*priv;
	gint									childWidth, childHeight;
	GtkWidget								*child;
	GtkAllocation							childAllocation;
	gint									x, y;

	g_return_if_fail(XFDASHBOARD_IS_WORKSPACE_SELECTOR(inActor));
	g_return_if_fail(inAllocation);

	self=XFDASHBOARD_WORKSPACE_SELECTOR(inActor);
	priv=self->priv;

	/* Calculate new position and size of visible children */
	x=priv->spacing;
	y=priv->spacing;

	for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Is child visible? */
		if(!xfdashboard_actor_should_layout(GTK_WIDGET(child))) continue;

		/* Calculate new position and size of child */
		if(priv->orientation==GTK_ORIENTATION_HORIZONTAL)
		{
			childHeight=inAllocation->height-(2*priv->spacing);
			gtk_widget_measure(child, GTK_ORIENTATION_HORIZONTAL, childHeight, NULL, &childWidth, NULL, NULL);

			y=ceil(MAX(((inAllocation->height-childHeight))/2.0f, priv->spacing));
		}
			else
			{
				childWidth=inAllocation->width-(2*priv->spacing);
				gtk_widget_measure(child, GTK_ORIENTATION_VERTICAL, childWidth, NULL, &childHeight, NULL, NULL);

				x=ceil(MAX(((inAllocation->width-childWidth))/2.0f, priv->spacing));
			}

		childAllocation.x=inAllocation->x+x;
		childAllocation.y=inAllocation->y+y;
		childAllocation.width=childWidth;
		childAllocation.height=childHeight;
		gtk_widget_size_allocate(child, &childAllocation, inBaseline);

		/* Set up for next child */
		if(priv->orientation==GTK_ORIENTATION_HORIZONTAL) x+=childWidth+priv->spacing;
			else y+=childHeight+priv->spacing;
	}
}


/* IMPLEMENTATION: Interface XfdashboardFocusable */

/* Determine if this widget supports selection */
static gboolean _xfdashboard_workspace_selector_focusable_supports_selection(XfdashboardFocusable *inFocusable)
{
	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_WORKSPACE_SELECTOR(inFocusable), FALSE);

	/* This widget supports selection */
	return(TRUE);
}

/* Get current selection */
static GtkWidget* _xfdashboard_workspace_selector_focusable_get_selection(XfdashboardFocusable *inFocusable)
{
	XfdashboardWorkspaceSelector			*self;
	XfdashboardWorkspaceSelectorPrivate		*priv;
	XfdashboardLiveWorkspace				*widget;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), NULL);
	g_return_val_if_fail(XFDASHBOARD_IS_WORKSPACE_SELECTOR(inFocusable), NULL);

	self=XFDASHBOARD_WORKSPACE_SELECTOR(inFocusable);
	priv=self->priv;
	widget=NULL;

	/* Find widget for current active workspace which is also the current selection */
	if(priv->activeWorkspace)
	{
		widget=_xfdashboard_workspace_selector_find_widget_for_workspace(self, priv->activeWorkspace);
	}
	if(!widget) return(NULL);

	/* Return current selection */
	return(GTK_WIDGET(widget));
}

/* Set new selection */
static gboolean _xfdashboard_workspace_selector_focusable_set_selection(XfdashboardFocusable *inFocusable,
																		GtkWidget *inSelection)
{
	XfdashboardWorkspaceSelector			*self;
	XfdashboardLiveWorkspace				*widget;
	XfdashboardWindowTrackerWorkspace		*workspace;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_WORKSPACE_SELECTOR(inFocusable), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_LIVE_WORKSPACE(inSelection), FALSE);

	self=XFDASHBOARD_WORKSPACE_SELECTOR(inFocusable);
	widget=XFDASHBOARD_LIVE_WORKSPACE(inSelection);
	workspace=NULL;

	/* Check that selection is a child of this widget */
	if(!xfdashboard_actor_contains_child(XFDASHBOARD_ACTOR(self), inSelection))
	{
		GtkWidget							*parent;

		parent=gtk_widget_get_parent(inSelection);
		g_warning("%s is a child of %s and cannot be selected at %s",
					G_OBJECT_TYPE_NAME(inSelection),
					parent ? G_OBJECT_TYPE_NAME(parent) : "<nil>",
					G_OBJECT_TYPE_NAME(self));
	}

	/* Get workspace of new selection and set new selection*/
	workspace=xfdashboard_live_workspace_get_workspace(widget);
	if(workspace)
	{
		/* Setting new selection means also to set selected workspace active */
		xfdashboard_window_tracker_workspace_activate(workspace);

		/* New selection was set successfully */
		return(TRUE);
	}

	/* Setting new selection was unsuccessful if we get here */
	g_warning("Could not determine workspace of %s to set selection at %s",
				G_OBJECT_TYPE_NAME(widget),
				G_OBJECT_TYPE_NAME(self));

	return(FALSE);
}

/* Find requested selection target depending of current selection */
static GtkWidget* _xfdashboard_workspace_selector_focusable_find_selection(XfdashboardFocusable *inFocusable,
																			GtkWidget *inSelection,
																			XfdashboardSelectionTarget inDirection)
{
	XfdashboardWorkspaceSelector			*self;
	XfdashboardWorkspaceSelectorPrivate		*priv;
	XfdashboardLiveWorkspace				*selection;
	GtkWidget								*newSelection;
	gchar									*valueName;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), NULL);
	g_return_val_if_fail(XFDASHBOARD_IS_WORKSPACE_SELECTOR(inFocusable), NULL);
	g_return_val_if_fail(!inSelection || XFDASHBOARD_IS_LIVE_WORKSPACE(inSelection), NULL);

	self=XFDASHBOARD_WORKSPACE_SELECTOR(inFocusable);
	priv=self->priv;
	newSelection=NULL;
	selection=NULL;

	/* Find widget for current active workspace which is also the current selection */
	if(priv->activeWorkspace)
	{
		selection=_xfdashboard_workspace_selector_find_widget_for_workspace(self, priv->activeWorkspace);
	}
	if(!selection) return(NULL);

	/* If there is nothing selected return currently determined widget which is
	 * the current active workspace.
	 */
	if(!inSelection)
	{
		valueName=xfdashboard_get_enum_value_name(XFDASHBOARD_TYPE_SELECTION_TARGET, inDirection);
		XFDASHBOARD_DEBUG(self, ACTOR,
							"No selection at %s, so select first child %s for direction %s",
							G_OBJECT_TYPE_NAME(self),
							selection ? G_OBJECT_TYPE_NAME(selection) : "<nil>",
							valueName);
		g_free(valueName);

		return(GTK_WIDGET(selection));
	}

	/* Check that selection is a child of this widget otherwise return NULL */
	if(!xfdashboard_actor_contains_child(XFDASHBOARD_ACTOR(self), inSelection))
	{
		GtkWidget							*parent;

		parent=gtk_widget_get_parent(inSelection);
		g_warning("Cannot lookup selection target at %s because %s is a child of %s",
					G_OBJECT_TYPE_NAME(self),
					G_OBJECT_TYPE_NAME(inSelection),
					parent ? G_OBJECT_TYPE_NAME(parent) : "<nil>");

		return(NULL);
	}

	/* Find target selection */
	switch(inDirection)
	{
		case XFDASHBOARD_SELECTION_TARGET_LEFT:
			if(priv->orientation==GTK_ORIENTATION_HORIZONTAL)
			{
				newSelection=gtk_widget_get_prev_sibling(GTK_WIDGET(selection));
			}
			break;

		case XFDASHBOARD_SELECTION_TARGET_UP:
			if(priv->orientation==GTK_ORIENTATION_VERTICAL)
			{
				newSelection=gtk_widget_get_prev_sibling(GTK_WIDGET(selection));
			}
			break;

		case XFDASHBOARD_SELECTION_TARGET_RIGHT:
			if(priv->orientation==GTK_ORIENTATION_HORIZONTAL)
			{
				newSelection=gtk_widget_get_next_sibling(GTK_WIDGET(selection));
			}
			break;

		case XFDASHBOARD_SELECTION_TARGET_DOWN:
			if(priv->orientation==GTK_ORIENTATION_VERTICAL)
			{
				newSelection=gtk_widget_get_next_sibling(GTK_WIDGET(selection));
			}
			break;

		case XFDASHBOARD_SELECTION_TARGET_FIRST:
		case XFDASHBOARD_SELECTION_TARGET_PAGE_UP:
		case XFDASHBOARD_SELECTION_TARGET_PAGE_LEFT:
			if(inDirection==XFDASHBOARD_SELECTION_TARGET_FIRST ||
				(inDirection==XFDASHBOARD_SELECTION_TARGET_PAGE_UP && priv->orientation==GTK_ORIENTATION_VERTICAL) ||
				(inDirection==XFDASHBOARD_SELECTION_TARGET_PAGE_LEFT && priv->orientation==GTK_ORIENTATION_HORIZONTAL))
			{
				newSelection=gtk_widget_get_first_child(GTK_WIDGET(self));
			}
			break;

		case XFDASHBOARD_SELECTION_TARGET_LAST:
		case XFDASHBOARD_SELECTION_TARGET_PAGE_DOWN:
		case XFDASHBOARD_SELECTION_TARGET_PAGE_RIGHT:
			if(inDirection==XFDASHBOARD_SELECTION_TARGET_LAST ||
				(inDirection==XFDASHBOARD_SELECTION_TARGET_PAGE_DOWN && priv->orientation==GTK_ORIENTATION_VERTICAL) ||
				(inDirection==XFDASHBOARD_SELECTION_TARGET_PAGE_RIGHT && priv->orientation==GTK_ORIENTATION_HORIZONTAL))
			{
				newSelection=gtk_widget_get_last_child(GTK_WIDGET(self));
			}
			break;

		case XFDASHBOARD_SELECTION_TARGET_NEXT:
			newSelection=gtk_widget_get_next_sibling(GTK_WIDGET(selection));
			if(!newSelection) newSelection=gtk_widget_get_prev_sibling(GTK_WIDGET(selection));
			break;

		default:
			{
				valueName=xfdashboard_get_enum_value_name(XFDASHBOARD_TYPE_SELECTION_TARGET, inDirection);
				g_critical("Focusable object %s does not handle selection direction of type %s.",
							G_OBJECT_TYPE_NAME(self),
							valueName);
				g_free(valueName);
			}
			break;
	}

	/* If new selection could be found override current selection with it */
	if(newSelection && XFDASHBOARD_IS_LIVE_WORKSPACE(newSelection))
	{
		selection=XFDASHBOARD_LIVE_WORKSPACE(newSelection);
	}

	/* Return new selection found */
	XFDASHBOARD_DEBUG(self, ACTOR,
						"Selecting %s at %s for current selection %s in direction %u",
						selection ? G_OBJECT_TYPE_NAME(selection) : "<nil>",
						G_OBJECT_TYPE_NAME(self),
						inSelection ? G_OBJECT_TYPE_NAME(inSelection) : "<nil>",
						inDirection);

	return(GTK_WIDGET(selection));
}

/* Activate selection */
static gboolean _xfdashboard_workspace_selector_focusable_activate_selection(XfdashboardFocusable *inFocusable,
																				GtkWidget *inSelection)
{
	XfdashboardWorkspaceSelector			*self;
	XfdashboardLiveWorkspace				*widget;
	XfdashboardWindowTrackerWorkspace		*workspace;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_WORKSPACE_SELECTOR(inFocusable), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_LIVE_WORKSPACE(inSelection), FALSE);

	self=XFDASHBOARD_WORKSPACE_SELECTOR(inFocusable);
	widget=XFDASHBOARD_LIVE_WORKSPACE(inSelection);
	workspace=NULL;

	/* Check that selection is a child of this widget */
	if(!xfdashboard_actor_contains_child(XFDASHBOARD_ACTOR(self), inSelection))
	{
		GtkWidget							*parent;

		parent=gtk_widget_get_parent(inSelection);
		g_warning("%s is a child of %s and cannot be selected at %s",
					G_OBJECT_TYPE_NAME(inSelection),
					parent ? G_OBJECT_TYPE_NAME(parent) : "<nil>",
					G_OBJECT_TYPE_NAME(self));
	}

	/* Get workspace of new selection and set new selection*/
	workspace=xfdashboard_live_workspace_get_workspace(widget);
	if(workspace)
	{
		/* Activate workspace */
		xfdashboard_window_tracker_workspace_activate(workspace);

		/* Request core to quit */
		xfdashboard_core_quit(NULL);

		/* Activation was successful */
		return(TRUE);
	}

	/* Activation was unsuccessful if we get here */
	g_warning("Could not determine workspace of %s to set selection at %s",
				G_OBJECT_TYPE_NAME(widget),
				G_OBJECT_TYPE_NAME(self));
	return(FALSE);
}

/* Interface initialization
 * Set up default functions
 */
void _xfdashboard_workspace_selector_focusable_iface_init(XfdashboardFocusableInterface *iface)
{
	iface->supports_selection=_xfdashboard_workspace_selector_focusable_supports_selection;
	iface->get_selection=_xfdashboard_workspace_selector_focusable_get_selection;
	iface->set_selection=_xfdashboard_workspace_selector_focusable_set_selection;
	iface->find_selection=_xfdashboard_workspace_selector_focusable_find_selection;
	iface->activate_selection=_xfdashboard_workspace_selector_focusable_activate_selection;
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_workspace_selector_dispose(GObject *inObject)
{
	XfdashboardWorkspaceSelector			*self=XFDASHBOARD_WORKSPACE_SELECTOR(inObject);
	XfdashboardWorkspaceSelectorPrivate		*priv=self->priv;

	/* Release allocated resources */
	if(priv->scrollChangingWorkspaceController)
	{
		gtk_widget_remove_controller(GTK_WIDGET(self), priv->scrollChangingWorkspaceController);
		priv->scrollChangingWorkspaceController=NULL;
	}

	if(priv->activeWorkspace)
	{
		_xfdashboard_workspace_selector_on_active_workspace_changed(self, NULL, priv->activeWorkspace);
		priv->activeWorkspace=NULL;
	}

	if(priv->windowTracker)
	{
		g_signal_handlers_disconnect_by_data(priv->windowTracker, self);
		g_object_unref(priv->windowTracker);
		priv->windowTracker=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_workspace_selector_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_workspace_selector_set_property(GObject *inObject,
															guint inPropID,
															const GValue *inValue,
															GParamSpec *inSpec)
{
	XfdashboardWorkspaceSelector			*self=XFDASHBOARD_WORKSPACE_SELECTOR(inObject);

	switch(inPropID)
	{
		case PROP_SPACING:
			xfdashboard_workspace_selector_set_spacing(self, g_value_get_int(inValue));
			break;

		case PROP_ORIENTATION:
			xfdashboard_workspace_selector_set_orientation(self, g_value_get_enum(inValue));
			break;

		case PROP_MAX_SIZE:
			xfdashboard_workspace_selector_set_maximum_size(self, g_value_get_int(inValue));
			break;

		case PROP_MAX_FRACTION:
			xfdashboard_workspace_selector_set_maximum_fraction(self, g_value_get_float(inValue));
			break;

		case PROP_SHOW_CURRENT_MONITOR_ONLY:
			xfdashboard_workspace_selector_set_show_current_monitor_only(self, g_value_get_boolean(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_workspace_selector_get_property(GObject *inObject,
															guint inPropID,
															GValue *outValue,
															GParamSpec *inSpec)
{
	XfdashboardWorkspaceSelector			*self=XFDASHBOARD_WORKSPACE_SELECTOR(inObject);
	XfdashboardWorkspaceSelectorPrivate		*priv=self->priv;

	switch(inPropID)
	{
		case PROP_SPACING:
			g_value_set_int(outValue, priv->spacing);
			break;

		case PROP_ORIENTATION:
			g_value_set_enum(outValue, priv->orientation);
			break;

		case PROP_MAX_SIZE:
			g_value_set_int(outValue, priv->maxSize);
			break;

		case PROP_MAX_FRACTION:
			g_value_set_float(outValue, priv->maxFraction);
			break;

		case PROP_USING_FRACTION:
			g_value_set_boolean(outValue, priv->usingFraction);
			break;

		case PROP_SHOW_CURRENT_MONITOR_ONLY:
			g_value_set_boolean(outValue, priv->showCurrentMonitorOnly);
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
static void xfdashboard_workspace_selector_class_init(XfdashboardWorkspaceSelectorClass *klass)
{
	XfdashboardActorClass		*actorClass=XFDASHBOARD_ACTOR_CLASS(klass);
	GObjectClass				*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	actorClass->get_preferred_width=_xfdashboard_workspace_selector_get_preferred_width;
	actorClass->get_preferred_height=_xfdashboard_workspace_selector_get_preferred_height;
	actorClass->allocate=_xfdashboard_workspace_selector_allocate;

	gobjectClass->dispose=_xfdashboard_workspace_selector_dispose;
	gobjectClass->set_property=_xfdashboard_workspace_selector_set_property;
	gobjectClass->get_property=_xfdashboard_workspace_selector_get_property;

	/* Define properties */
	/**
	 * XfdashboardWorkspaceSelector:spacing:
	 *
	 * The spacing in pixels between children.
	 */
	XfdashboardWorkspaceSelectorProperties[PROP_SPACING]=
		g_param_spec_int("spacing",
							"Spacing",
							"The spacing between children",
							0, G_MAXINT,
							0,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardWorkspaceSelector:orientation:
	 *
	 * The orientation of the #XfdashboardWorkspaceSelector. It is either
	 * #GTK_ORIENTATION_HORIZONTAL for a horizontal layout of the children or
	 * #GTK_ORIENTATION_VERTICAL for a vertical layout.
	 */
	XfdashboardWorkspaceSelectorProperties[PROP_ORIENTATION]=
		g_param_spec_enum("orientation",
							"Orientation",
							"The orientation to layout children",
							GTK_TYPE_ORIENTATION,
							DEFAULT_ORIENTATION,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardWorkspaceSelector:max-size:
	 *
	 * The maximum size in pixels a child of #XfdashboardWorkspaceSelector can
	 * allocate in the opposite direction of orientation, i.e. maximum width if
	 * orientation is vertical and maximum height if orientation is horizontal.
	 */
	XfdashboardWorkspaceSelectorProperties[PROP_MAX_SIZE]=
		g_param_spec_int("max-size",
							"Maximum size",
							"The maximum size of this widget for opposite direction of orientation",
							0, G_MAXINT,
							DEFAULT_MAX_SIZE,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardWorkspaceSelector:max-fraction:
	 *
	 * The maximum size as fraction between 0.0 and 1.0 a child of
	 * #XfdashboardWorkspaceSelector can allocate in the opposite direction of
	 * orientation, i.e. maximum width if orientation is vertical and maximum
	 * height if orientation is horizontal.
	 */
	XfdashboardWorkspaceSelectorProperties[PROP_MAX_FRACTION]=
		g_param_spec_float("max-fraction",
								"Maximum fraction",
								"The maximum size of this widget for opposite direction of orientation defined by fraction between 0.0 and 1.0",
								0.0, G_MAXFLOAT,
								DEFAULT_MAX_FRACTION,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardWorkspaceSelector:using-fraction:
	 *
	 * A flag indicating if the maximum size is static in pixels or defined as
	 * fraction between 0.0 and 1.0.
	 */
	XfdashboardWorkspaceSelectorProperties[PROP_USING_FRACTION]=
		g_param_spec_boolean("using-fraction",
								"Using fraction",
								"Flag indicating if maximum size is static or defined by fraction between 0.0 and 1.0",
								DEFAULT_USING_FRACTION,
								G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardWorkspaceSelector:show-current-monitor-only:
	 *
	 * A flag indicating if only windows of the monitor where this widget is
	 * placed at should be shown.
	 */
	XfdashboardWorkspaceSelectorProperties[PROP_SHOW_CURRENT_MONITOR_ONLY]=
		g_param_spec_boolean("show-current-monitor-only",
								"Show current monitor only",
								"Show only windows of the monitor where this widget is placed",
								FALSE,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardWorkspaceSelectorProperties);

	/* Define stylable properties */
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardWorkspaceSelectorProperties[PROP_SPACING]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardWorkspaceSelectorProperties[PROP_ORIENTATION]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardWorkspaceSelectorProperties[PROP_MAX_SIZE]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardWorkspaceSelectorProperties[PROP_MAX_FRACTION]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardWorkspaceSelectorProperties[PROP_SHOW_CURRENT_MONITOR_ONLY]);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_workspace_selector_init(XfdashboardWorkspaceSelector *self)
{
	XfdashboardWorkspaceSelectorPrivate		*priv;
	GtkSizeRequestMode						requestMode;
	GList									*workspaces;
	XfdashboardWindowTrackerWorkspace		*workspace;

	priv=self->priv=xfdashboard_workspace_selector_get_instance_private(self);

	/* Set up default values */
	priv->windowTracker=xfdashboard_core_get_window_tracker();
	priv->activeWorkspace=NULL;
	priv->spacing=0;
	priv->orientation=DEFAULT_ORIENTATION;
	priv->maxSize=DEFAULT_MAX_SIZE;
	priv->maxFraction=DEFAULT_MAX_FRACTION;
	priv->usingFraction=DEFAULT_USING_FRACTION;
	priv->showCurrentMonitorOnly=FALSE;

	/* Set up this widget */
	gtk_widget_set_sensitive(GTK_WIDGET(self), TRUE);

	/* Set container's request mode */
	requestMode=(priv->orientation==GTK_ORIENTATION_HORIZONTAL ? GTK_SIZE_REQUEST_HEIGHT_FOR_WIDTH : GTK_SIZE_REQUEST_WIDTH_FOR_HEIGHT);
	xfdashboard_actor_set_request_mode(XFDASHBOARD_ACTOR(self), requestMode);

	/* Add scroll event controller to change workspace on scroll event */
	priv->scrollChangingWorkspaceController=gtk_event_controller_scroll_new(GTK_EVENT_CONTROLLER_SCROLL_BOTH_AXES);
	g_signal_connect_swapped(priv->scrollChangingWorkspaceController,
								"scroll",
								G_CALLBACK(_xfdashboard_workspace_selector_on_scroll_event),
								self);
	gtk_widget_add_controller(GTK_WIDGET(self), priv->scrollChangingWorkspaceController);

	/* Connect signals */
	g_signal_connect_swapped(priv->windowTracker,
								"workspace-added",
								G_CALLBACK(_xfdashboard_workspace_selector_on_workspace_added),
								self);

	g_signal_connect_swapped(priv->windowTracker,
								"workspace-removed",
								G_CALLBACK(_xfdashboard_workspace_selector_on_workspace_removed),
								self);

	g_signal_connect_swapped(priv->windowTracker,
								"active-workspace-changed",
								G_CALLBACK(_xfdashboard_workspace_selector_on_active_workspace_changed),
								self);

	/* If there are already workspaces known, add them to this widget */
	workspaces=xfdashboard_window_tracker_get_workspaces(priv->windowTracker);
	if(workspaces)
	{
		for(; workspaces; workspaces=g_list_next(workspaces))
		{
			workspace=(XfdashboardWindowTrackerWorkspace*)workspaces->data;

			_xfdashboard_workspace_selector_on_workspace_added(self, workspace, NULL);
		}
	}

	/* If active workspace is already available, set it in this widget */
	workspace=xfdashboard_window_tracker_get_active_workspace(priv->windowTracker);
	if(workspace)
	{
		_xfdashboard_workspace_selector_on_active_workspace_changed(self, NULL, NULL);
	}
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_workspace_selector_new:
 *
 * Creates a new widget to display workspaces with live updates with default
 * orientation (vertical).
 *
 * Returns: (transfer full): A newly #XfdashboardWorkspaceSelector widget
 */
GtkWidget* xfdashboard_workspace_selector_new(void)
{
	return(g_object_new(XFDASHBOARD_TYPE_WORKSPACE_SELECTOR, NULL));
}

/**
 * xfdashboard_workspace_selector_new:
 * @inOrientation: The orientation
 *
 * Creates a new widget to display workspaces with live updates with orientation
 * @inOrientation.
 *
 * Returns: (transfer full): A newly #XfdashboardWorkspaceSelector widget
 */
GtkWidget* xfdashboard_workspace_selector_new_with_orientation(GtkOrientation inOrientation)
{
	g_return_val_if_fail(inOrientation==GTK_ORIENTATION_HORIZONTAL || inOrientation==GTK_ORIENTATION_VERTICAL, NULL);

	return(g_object_new(XFDASHBOARD_TYPE_WORKSPACE_SELECTOR,
						"orientation", inOrientation,
						NULL));
}

/**
 * xfdashboard_workspace_selector_get_spacing:
 * @self: A #XfdashboardWorkspaceSelector
 *
 * Gets the spacing in pixels at @self between children.
 *
 * Returns: The spacing between children
 */
gint xfdashboard_workspace_selector_get_spacing(XfdashboardWorkspaceSelector *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_WORKSPACE_SELECTOR(self), 0.0f);

	return(self->priv->spacing);
}

/**
 * xfdashboard_workspace_selector_set_spacing:
 * @self: A #XfdashboardWorkspaceSelector
 * @inSpacing: The spacing between children in pixels
 *
 * Sets the spacing @inSpacing in pixels at @self used between children.
 */
void xfdashboard_workspace_selector_set_spacing(XfdashboardWorkspaceSelector *self, const gint inSpacing)
{
	XfdashboardWorkspaceSelectorPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_WORKSPACE_SELECTOR(self));
	g_return_if_fail(inSpacing>=0);

	priv=self->priv;

	/* Set value if changed */
	if(priv->spacing!=inSpacing)
	{
		/* Set value */
		priv->spacing=inSpacing;
		xfdashboard_actor_queue_resize(GTK_WIDGET(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardWorkspaceSelectorProperties[PROP_SPACING]);
	}
}

/**
 * xfdashboard_workspace_selector_get_orientation:
 * @self: A #XfdashboardWorkspaceSelector
 *
 * Retrieves the orientation of @self.
 *
 * Returns: the orientation
 */
GtkOrientation xfdashboard_workspace_selector_get_orientation(XfdashboardWorkspaceSelector *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_WORKSPACE_SELECTOR(self), DEFAULT_ORIENTATION);

	return(self->priv->orientation);
}

/**
 * xfdashboard_workspace_selector_set_orientation:
 * @self: A #XfdashboardWorkspaceSelector
 * @inOrientation: The new orientation
 *
 * Sets the orientation to @inOrientation at @self.
 */
void xfdashboard_workspace_selector_set_orientation(XfdashboardWorkspaceSelector *self, GtkOrientation inOrientation)
{
	XfdashboardWorkspaceSelectorPrivate		*priv;
	GtkSizeRequestMode						requestMode;

	g_return_if_fail(XFDASHBOARD_IS_WORKSPACE_SELECTOR(self));
	g_return_if_fail(inOrientation==GTK_ORIENTATION_HORIZONTAL ||
						inOrientation==GTK_ORIENTATION_VERTICAL);

	priv=self->priv;

	/* Set value if changed */
	if(priv->orientation!=inOrientation)
	{
		/* Set value */
		priv->orientation=inOrientation;

		/* Set container's request mode */
		requestMode=(priv->orientation==GTK_ORIENTATION_HORIZONTAL ? GTK_SIZE_REQUEST_HEIGHT_FOR_WIDTH : GTK_SIZE_REQUEST_WIDTH_FOR_HEIGHT);
		xfdashboard_actor_set_request_mode(XFDASHBOARD_ACTOR(self), requestMode);

		/* Queue a relayout */
		xfdashboard_actor_queue_resize(GTK_WIDGET(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardWorkspaceSelectorProperties[PROP_ORIENTATION]);
	}
}

/**
 * xfdashboard_workspace_selector_get_maximum_size:
 * @self: A #XfdashboardWorkspaceSelector
 *
 * Retrieves the static maximum size in pixels of any child at @self.
 *
 * Returns: the static maximum size of any child in pixels
 */
gint xfdashboard_workspace_selector_get_maximum_size(XfdashboardWorkspaceSelector *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_WORKSPACE_SELECTOR(self), 0);

	return(self->priv->maxSize);
}

/**
 * xfdashboard_workspace_selector_set_maximum_size:
 * @self: A #XfdashboardWorkspaceSelector
 * @inSize: The new static maximum size of any child in pixels
 *
 * Sets the static maximum size to @inSize at @self in pixels which any child
 * will use as maximum width or maximum height depending on orientation and if
 * maximum size by fraction is not used. 
 */
void xfdashboard_workspace_selector_set_maximum_size(XfdashboardWorkspaceSelector *self, const gint inSize)
{
	XfdashboardWorkspaceSelectorPrivate		*priv;
	gboolean								needRelayout;

	g_return_if_fail(XFDASHBOARD_IS_WORKSPACE_SELECTOR(self));
	g_return_if_fail(inSize>=0);

	priv=self->priv;
	needRelayout=FALSE;

	/* Freeze notification */
	g_object_freeze_notify(G_OBJECT(self));

	/* Set values if changed */
	if(priv->usingFraction)
	{
		/* Set value */
		priv->usingFraction=FALSE;
		needRelayout=TRUE;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardWorkspaceSelectorProperties[PROP_USING_FRACTION]);
	}

	if(priv->maxSize!=inSize)
	{
		/* Set value */
		priv->maxSize=inSize;
		needRelayout=TRUE;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardWorkspaceSelectorProperties[PROP_MAX_SIZE]);
	}

	/* Queue a relayout if needed */
	if(needRelayout) xfdashboard_actor_queue_resize(GTK_WIDGET(self));

	/* Thaw notification */
	g_object_thaw_notify(G_OBJECT(self));
}

/**
 * xfdashboard_workspace_selector_get_maximum_fraction:
 * @self: A #XfdashboardWorkspaceSelector
 *
 * Retrieves the static maximum size as fraction between 0 and 1 of any child
 * at @self.
 *
 * Returns: the static maximum size of any child as fraction
 */
gfloat xfdashboard_workspace_selector_get_maximum_fraction(XfdashboardWorkspaceSelector *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_WORKSPACE_SELECTOR(self), 0.0f);

	return(self->priv->maxFraction);
}

/**
 * xfdashboard_workspace_selector_set_maximum_fraction:
 * @self: A #XfdashboardWorkspaceSelector
 * @inFraction: The new static maximum size of any child as fraction
 *
 * Sets the static maximum size to @inFraction at @self as fraction which any
 * child will use as maximum width or maximum height depending on orientation
 * and if maximum size by fraction is used. The fraction must be between 0 and
 * 1 and refers to size of this workspace selection widget at @self.
 */
void xfdashboard_workspace_selector_set_maximum_fraction(XfdashboardWorkspaceSelector *self, const gfloat inFraction)
{
	XfdashboardWorkspaceSelectorPrivate		*priv;
	gboolean								needRelayout;

	g_return_if_fail(XFDASHBOARD_IS_WORKSPACE_SELECTOR(self));
	g_return_if_fail(inFraction>0.0f && inFraction<=1.0f);

	priv=self->priv;
	needRelayout=FALSE;

	/* Freeze notification */
	g_object_freeze_notify(G_OBJECT(self));

	/* Set values if changed */
	if(!priv->usingFraction)
	{
		/* Set value */
		priv->usingFraction=TRUE;
		needRelayout=TRUE;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardWorkspaceSelectorProperties[PROP_USING_FRACTION]);
	}

	if(priv->maxFraction!=inFraction)
	{
		/* Set value */
		priv->maxFraction=inFraction;
		needRelayout=TRUE;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardWorkspaceSelectorProperties[PROP_MAX_FRACTION]);
	}

	/* Queue a relayout if needed */
	if(needRelayout) xfdashboard_actor_queue_resize(GTK_WIDGET(self));

	/* Thaw notification */
	g_object_thaw_notify(G_OBJECT(self));
}

/**
 * xfdashboard_workspace_selector_is_using_fraction:
 * @self: A #XfdashboardWorkspaceSelector
 *
 * Determines if maximum size of children of @self is static or calculated by
 * fraction dynamically, i.e. the last maximum size was set in pixels with
 * xfdashboard_workspace_selector_set_maximum_size() or by fraction with
 * xfdashboard_workspace_selector_set_maximum_fraction().
 *
 * Returns: %TRUE if maximum size of children is calculated dynamically by
 *   fraction or %FALSE if maximum size is static in pixels
 */
gboolean xfdashboard_workspace_selector_is_using_fraction(XfdashboardWorkspaceSelector *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_WORKSPACE_SELECTOR(self), FALSE);

	return(self->priv->usingFraction);
}

/**
 * xfdashboard_workspace_selector_get_show_current_monitor_only:
 * @self: A #XfdashboardWorkspaceSelector
 *
 * Determines if only workspaces of the monitor the widget at @self is located
 * at will be shown or if the workspaces of all monitors should be shown.
 *
 * Returns: %TRUE if only the workspaces of current monitor should be shown or
 *   %FALSE if all workspaces.
 */
gboolean xfdashboard_workspace_selector_get_show_current_monitor_only(XfdashboardWorkspaceSelector *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_WORKSPACE_SELECTOR(self), FALSE);

	return(self->priv->showCurrentMonitorOnly);
}

/**
 * xfdashboard_workspace_selector_set_show_current_monitor_only:
 * @self: A #XfdashboardWorkspaceSelector
 * @inShowCurrentMonitorOnly: %TRUE if only workspaces of current monitor should
 *   be shown or %FALSE if all workspaces should be shown
 *
 * Sets if only workspaces of the monitor the widget at @self is located
 * at will be shown if @inShowCurrentMonitorOnly is %TRUE or if the workspaces
 * of all monitors should be shown if @inShowCurrentMonitorOnly is %FALSE.
 */
void xfdashboard_workspace_selector_set_show_current_monitor_only(XfdashboardWorkspaceSelector *self, gboolean inShowCurrentMonitorOnly)
{
	XfdashboardWorkspaceSelectorPrivate		*priv;
	GtkWidget								*child;
	XfdashboardStageInterface				*stageInterface;
	XfdashboardWindowTrackerMonitor			*monitor;

	g_return_if_fail(XFDASHBOARD_IS_WORKSPACE_SELECTOR(self));

	priv=self->priv;

	/* Set value if changed */
	if(priv->showCurrentMonitorOnly!=inShowCurrentMonitorOnly)
	{
		/* Set value */
		priv->showCurrentMonitorOnly=inShowCurrentMonitorOnly;

		/* Get parent stage interface */
		stageInterface=xfdashboard_get_stage_of_widget(GTK_WIDGET(self));

		/* Get monitor of stage interface if available and if only windows
		 * of current monitor should be shown.
		 */
		monitor=NULL;
		if(stageInterface && priv->showCurrentMonitorOnly) monitor=xfdashboard_stage_interface_get_monitor(stageInterface);

		/* Iterate through workspace widgets and update monitor */
		for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
		{
			/* Update monitor if widget is a live workspace */
			if(XFDASHBOARD_IS_LIVE_WORKSPACE(child))
			{
				xfdashboard_live_workspace_set_monitor(XFDASHBOARD_LIVE_WORKSPACE(child), monitor);
			}
		}

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardWorkspaceSelectorProperties[PROP_SHOW_CURRENT_MONITOR_ONLY]);
	}
}
