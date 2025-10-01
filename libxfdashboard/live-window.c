/*
 * live-window: An actor showing the content of a window which will
 *              be updated if changed and visible on active workspace.
 *              It also provides controls to manipulate it.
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
 * SECTION:live-window
 * @short_description: A widget to display live window previews
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardLiveWindow is an actor to display live window previews using
 * #XfdashboardWindowContent. In contrast to #XfdashboardLiveWindowSimple it
 * also shows a control layer above the window to display additional information
 * and manipulating controls, e.g. a close button to close the window.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/live-window.h>

#include <glib/gi18n-lib.h>
#include <gtk/gtk.h>
#include <math.h>

#include <libxfdashboard/button.h>
#include <libxfdashboard/click-action.h>
#include <libxfdashboard/core.h>
#include <libxfdashboard/overlay-layout.h>
#include <libxfdashboard/utils.h>


/* Define this class in GObject system */
struct _XfdashboardLiveWindowPrivate
{
	/* Properties related */
	guint								windowNumber;

	gboolean							showSubwindows;
	gboolean							allowSubwindows;

	/* Instance related */
	XfdashboardWindowTracker			*windowTracker;

	GtkWidget							*widgetSubwindowsLayer;
	GtkWidget							*widgetControlLayer;
	GtkWidget							*widgetClose;
	GtkWidget							*widgetWindowNumber;
	GtkWidget							*widgetTitle;

	GBinding							*settingsAllowSubwindowsBinding;
};

G_DEFINE_TYPE_WITH_PRIVATE(XfdashboardLiveWindow,
							xfdashboard_live_window,
							XFDASHBOARD_TYPE_LIVE_WINDOW_SIMPLE)

/* Properties */
enum
{
	PROP_0,

	PROP_WINDOW_NUMBER,

	PROP_SHOW_SUBWINDOWS,
	PROP_ALLOW_SUBWINDOWS,

	PROP_LAST
};

static GParamSpec* XfdashboardLiveWindowProperties[PROP_LAST]={ 0, };

/* Signals */
enum
{
	SIGNAL_CLICKED,
	SIGNAL_CLOSE,

	SIGNAL_LAST
};

static guint XfdashboardLiveWindowSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Check if the requested window is a sub-window of this window */
static gboolean _xfdashboard_live_window_is_subwindow(XfdashboardLiveWindow *self,
														XfdashboardWindowTrackerWindow *inWindow)
{
	XfdashboardWindowTrackerWindow		*thisWindow;
	XfdashboardWindowTrackerWindow		*requestedWindowParent;

	g_return_val_if_fail(XFDASHBOARD_IS_LIVE_WINDOW(self), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(inWindow), FALSE);

	/* Check if window opened belongs to this window (is transient for this one) */
	thisWindow=xfdashboard_live_window_simple_get_window(XFDASHBOARD_LIVE_WINDOW_SIMPLE(self));
	if(!thisWindow) return(FALSE);

	requestedWindowParent=xfdashboard_window_tracker_window_get_parent(inWindow);
	if(!requestedWindowParent || requestedWindowParent!=thisWindow) return(FALSE);

	/* All checks succeeded so it is a sub-window and we return TRUE here */
	return(TRUE);
}

/* Check if requested sub-window should be displayed */
static gboolean _xfdashboard_live_window_should_display_subwindow(XfdashboardLiveWindow *self,
																	XfdashboardWindowTrackerWindow *inWindow)
{
	XfdashboardWindowTrackerWindowState		state;

	g_return_val_if_fail(XFDASHBOARD_IS_LIVE_WINDOW(self), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(inWindow), FALSE);

	/* Check if window opened belong to this window (is transient for this one) */
	if(!_xfdashboard_live_window_is_subwindow(self, inWindow)) return(FALSE);

	/* Check if window opened is visible */
	if(!xfdashboard_window_tracker_window_is_visible(inWindow)) return(FALSE);

	/* Check if window is either pinned. If it is not then check if it is on the
	 * same workspace as its parent window. We can do this simple check because
	 * the window opened is transient window of its parent and it looks like it
	 * will inherit the same "pin" state.
	 */
	state=xfdashboard_window_tracker_window_get_state(inWindow);
	if(!(state & XFDASHBOARD_WINDOW_TRACKER_WINDOW_STATE_PINNED))
	{
		XfdashboardWindowTrackerWindow		*thisWindow;
		XfdashboardWindowTrackerWorkspace	*workspace;

		thisWindow=xfdashboard_live_window_simple_get_window(XFDASHBOARD_LIVE_WINDOW_SIMPLE(self));
		workspace=xfdashboard_window_tracker_window_get_workspace(thisWindow);
		if(workspace && !xfdashboard_window_tracker_window_is_on_workspace(inWindow, workspace)) return(FALSE);
	}

	/* All checks passed and we should display this sub-window, so return TRUE */
	return(TRUE);

}

/* Find actor for requested sub-window */
static GtkWidget* _xfdashboard_live_window_find_subwindow_widget(XfdashboardLiveWindow *self,
																	XfdashboardWindowTrackerWindow *inWindow)
{
	XfdashboardLiveWindowPrivate		*priv;
	GtkWidget							*child;
	XfdashboardWindowTrackerWindow		*childWindow;

	g_return_val_if_fail(XFDASHBOARD_IS_LIVE_WINDOW(self), NULL);
	g_return_val_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(inWindow), NULL);

	priv=self->priv;

	/* Iterate through actors at sub-windows layer and return the actor handling
	 * the requested window.
	 */
	if(priv->widgetSubwindowsLayer)
	{
		for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
		{
			/* Skip widgets not handling live windows */
			if(!!XFDASHBOARD_IS_LIVE_WINDOW_SIMPLE(child)) continue;

			/* Check if this actor handles the requested window */
			childWindow=xfdashboard_live_window_simple_get_window(XFDASHBOARD_LIVE_WINDOW_SIMPLE(child));
			if(childWindow==inWindow) return(child);
		}
	}

	/* If we get here, we did not find any actor handling the requested window.
	 * So return NULL.
	 */
	return(NULL);
}

/* A sub-window changed workspace, so check if this sub-window should not be
 * shown anymore and find associated actor to destroy.
 */
static void _xfdashboard_live_window_on_subwindow_widget_workspace_changed(XfdashboardLiveWindow *self,
																			gpointer inUserData)
{
	XfdashboardWindowTrackerWindow		*window;
	GtkWidget							*widget;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WINDOW(self));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(inUserData));

	window=XFDASHBOARD_WINDOW_TRACKER_WINDOW(inUserData);

	/* Check if we should display this window at all. If it should still be
	 * display, return immediately.
	 */
	if(_xfdashboard_live_window_should_display_subwindow(self, window)) return;

	/* This window should not displayed anymore. Find associated actor and
	 * destroy it.
	 */
	widget=_xfdashboard_live_window_find_subwindow_widget(self, window);
	if(widget) gtk_widget_unparent(widget);
}

/* A sub-window changed its state, so check if this sub-window should not be
 * shown anymore and find associated actor to destroy it
 */
static void _xfdashboard_live_window_on_subwindow_widget_state_changed(XfdashboardLiveWindow *self,
																		XfdashboardWindowTrackerWindowState inOldState,
																		gpointer inUserData)
{
	XfdashboardWindowTrackerWindow		*window;
	GtkWidget							*widget;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WINDOW(self));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(inUserData));

	window=XFDASHBOARD_WINDOW_TRACKER_WINDOW(inUserData);

	/* Check if we should display this window at all. If it should still be
	 * display, return immediately.
	 */
	if(_xfdashboard_live_window_should_display_subwindow(self, window)) return;

	/* This window should not displayed anymore. Find associated actor and
	 * destroy it.
	 */
	widget=_xfdashboard_live_window_find_subwindow_widget(self, window);
	if(widget) gtk_widget_unparent(widget);
}

/* A sub-window actor is going to be destroyed, so clean up */
static void _xfdashboard_live_window_on_subwindow_widget_destroyed(XfdashboardLiveWindow *self,
																	gpointer inUserData)
{
	GtkWidget							*widget;
	XfdashboardWindowTrackerWindow		*window;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WINDOW(self));
	g_return_if_fail(GTK_IS_WIDGET(inUserData));

	widget=GTK_WIDGET(inUserData);

	/* Check if the actor going to be destroyed is an actor showing live windows */
	if(!XFDASHBOARD_IS_LIVE_WINDOW_SIMPLE(widget)) return;

	/* Get associated window of the live window actor going to be destroyed */
	window=xfdashboard_live_window_simple_get_window(XFDASHBOARD_LIVE_WINDOW_SIMPLE(widget));
	if(!window) return;

	/* Disconnect signals to prevent them get called even when this actor does
	 * not exist anymore.
	 */
	g_signal_handlers_disconnect_by_func(window, _xfdashboard_live_window_on_subwindow_widget_workspace_changed, self);
	g_signal_handlers_disconnect_by_func(window, _xfdashboard_live_window_on_subwindow_widget_state_changed, self);
}

/* A window was opened and might be a sub-window of this one and should be shown */
static void _xfdashboard_live_window_on_subwindow_opened(XfdashboardLiveWindow *self,
															XfdashboardWindowTrackerWindow *inWindow,
															gpointer inUserData)
{
	XfdashboardLiveWindowPrivate		*priv;
	GtkWidget							*widget;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WINDOW(self));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(inWindow));

	priv=self->priv;

	/* Check if we should display this window at all */
	if(!_xfdashboard_live_window_should_display_subwindow(self, inWindow)) return;

	/* Before adding an actor for this window, check if an actor already exists */
	if(_xfdashboard_live_window_find_subwindow_widget(self, inWindow)) return;

	/* Add child to this window */
	widget=xfdashboard_live_window_simple_new_for_window(inWindow);
	gtk_widget_set_sensitive(widget, FALSE);
	gtk_widget_set_visible(widget, TRUE);
	xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(priv->widgetSubwindowsLayer), widget);

	/* Connect signals */
	g_signal_connect_swapped(widget, "destroy", G_CALLBACK(_xfdashboard_live_window_on_subwindow_widget_destroyed), self);

	g_signal_connect_swapped(inWindow, "workspace-changed", G_CALLBACK(_xfdashboard_live_window_on_subwindow_widget_workspace_changed), self);
	g_signal_connect_swapped(inWindow, "state-changed", G_CALLBACK(_xfdashboard_live_window_on_subwindow_widget_state_changed), self);
}

/* A window has changed workspace and might be a sub-window of this one
 * which should be shown.
 */
static void _xfdashboard_live_window_on_subwindow_workspace_changed(XfdashboardLiveWindow *self,
																	XfdashboardWindowTrackerWindow *inWindow,
																	XfdashboardWindowTrackerWorkspace *inWorkspace,
																	gpointer inUserData)
{
	g_return_if_fail(XFDASHBOARD_IS_LIVE_WINDOW(self));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(inWindow));

	/* Just call signal handler hanlding new windows opened because it will
	 * perform all needed checks to determine if this window is a sub-window and
	 * should be shown. It will also create the actor needed.
	 * In case the window moved away from the workspace the signal handler
	 * connect to the window directly will perform all check to determine if
	 * this window should not be displayed anymore and destroy the associated
	 * actor in this case. So not need to check this here.
	 */
	_xfdashboard_live_window_on_subwindow_opened(self, inWindow, NULL);
}

/* The close button of widget was clicked */
static void _xfdashboard_live_window_on_close_clicked(XfdashboardLiveWindow *self,
														gpointer inUserData)
{
	g_return_if_fail(XFDASHBOARD_IS_LIVE_WINDOW(self));
	g_return_if_fail(XFDASHBOARD_IS_BUTTON(inUserData));

	/* Emit "close" signal */
	g_signal_emit(self, XfdashboardLiveWindowSignals[SIGNAL_CLOSE], 0);
}

/* This widget was clicked */
static void _xfdashboard_live_window_on_clicked(XfdashboardLiveWindow *self,
												gpointer inUserData)
{
	XfdashboardClickAction					*action;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WINDOW(self));
	g_return_if_fail(XFDASHBOARD_IS_CLICK_ACTION(inUserData));

	action=XFDASHBOARD_CLICK_ACTION(inUserData);

	/* Only emit any of these signals if click was perform with primary button 
	 * or is a short touchscreen touch event.
	 */
	if(xfdashboard_click_action_get_press_count(action)==1)
	{
		/* Emit "clicked" signal */
		g_signal_emit(self, XfdashboardLiveWindowSignals[SIGNAL_CLICKED], 0);
	}
}

/* Action items of window has changed */
static void _xfdashboard_live_window_on_actions_changed(XfdashboardLiveWindow *self,
														XfdashboardWindowTrackerWindow *inWindow,
														gpointer inUserData)
{
	XfdashboardLiveWindowPrivate			*priv;
	gboolean								currentCloseVisible;
	gboolean								newCloseVisible;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WINDOW(self));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(inWindow));

	priv=self->priv;

	/* Check if signal is for this window */
	if(inWindow!=xfdashboard_live_window_simple_get_window(XFDASHBOARD_LIVE_WINDOW_SIMPLE(self))) return;

	/* Determine current and new state of actions */
	currentCloseVisible=(gtk_widget_is_visible(priv->widgetClose) ? TRUE : FALSE);
	newCloseVisible=((xfdashboard_window_tracker_window_get_actions(inWindow) & XFDASHBOARD_WINDOW_TRACKER_WINDOW_ACTION_CLOSE) ? TRUE : FALSE);

	/* Show or hide close button actor */
	if(newCloseVisible!=currentCloseVisible)
	{
		gtk_widget_set_visible(priv->widgetClose, newCloseVisible);
	}
}

/* Icon of window has changed */
static void _xfdashboard_live_window_on_icon_changed(XfdashboardLiveWindow *self,
														XfdashboardWindowTrackerWindow *inWindow,
														gpointer inUserData)
{
	XfdashboardLiveWindowPrivate	*priv;
	GdkPixbuf						*icon;
	XfdashboardImageInfo			*imageInfo;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WINDOW(self));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(inWindow));

	priv=self->priv;

	/* Check if signal is for this window */
	if(inWindow!=xfdashboard_live_window_simple_get_window(XFDASHBOARD_LIVE_WINDOW_SIMPLE(self))) return;

	/* Set new icon in title actor */
	icon=xfdashboard_window_tracker_window_get_icon(inWindow);
	imageInfo=xfdashboard_image_info_new_from_pixbuf(icon);
	xfdashboard_label_set_icon(XFDASHBOARD_LABEL(priv->widgetTitle), imageInfo);
	xfdashboard_image_info_unref(imageInfo);
}

/* Title of window has changed */
static void _xfdashboard_live_window_on_name_changed(XfdashboardLiveWindow *self,
														XfdashboardWindowTrackerWindow *inWindow,
														gpointer inUserData)
{
	XfdashboardLiveWindowPrivate	*priv;
	gchar							*windowName;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WINDOW(self));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(inWindow));

	priv=self->priv;

	/* Check if signal is for this window */
	if(inWindow!=xfdashboard_live_window_simple_get_window(XFDASHBOARD_LIVE_WINDOW_SIMPLE(self))) return;

	/* Set new name in title actor */
	windowName=g_markup_printf_escaped("%s", xfdashboard_window_tracker_window_get_name(inWindow));
	xfdashboard_label_set_text(XFDASHBOARD_LABEL(priv->widgetTitle), windowName);
	g_free(windowName);
}

/* Window number will be modified */
static void _xfdashboard_live_window_set_window_number(XfdashboardLiveWindow *self,
														guint inWindowNumber)

{
	XfdashboardLiveWindowPrivate	*priv;
	XfdashboardWindowTrackerWindow	*window;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WINDOW(self));
	g_return_if_fail(inWindowNumber<=10);

	priv=self->priv;

	/* Set value if changed */
	if(priv->windowNumber!=inWindowNumber)
	{
		/* Set value */
		priv->windowNumber=inWindowNumber;

		/* If window number is non-zero hide close button and
		 * show window number instead ...
		 */
		if(priv->windowNumber>0)
		{
			gchar					*numberText;

			/* Update text in window number */
			numberText=g_markup_printf_escaped("%u", priv->windowNumber % 10);
			xfdashboard_label_set_text(XFDASHBOARD_LABEL(priv->widgetWindowNumber), numberText);
			g_free(numberText);

			/* Show window number and hide close button */
			gtk_widget_set_visible(priv->widgetWindowNumber, TRUE);
			gtk_widget_set_visible(priv->widgetClose, FALSE);
		}
			/* ... otherwise hide window number and show close button again
			 * if possible which depends on windows state.
			 */
			else
			{
				/* Get window this actor is responsible for */
				window=xfdashboard_live_window_simple_get_window(XFDASHBOARD_LIVE_WINDOW_SIMPLE(self));

				/* Only show close button again if window supports close action */
				if(xfdashboard_window_tracker_window_get_actions(window) & XFDASHBOARD_WINDOW_TRACKER_WINDOW_ACTION_CLOSE)
				{
					gtk_widget_set_visible(priv->widgetClose, TRUE);
				}
				gtk_widget_set_visible(priv->widgetWindowNumber, FALSE);
			}

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardLiveWindowProperties[PROP_WINDOW_NUMBER]);
	}
}

/* Set up sub-windows layer by destryoing all children and re-adding actors for
 * each associated sub-window.
 */
static void _xfdashboard_live_window_setup_subwindows_layer(XfdashboardLiveWindow *self)
{
	XfdashboardLiveWindowPrivate	*priv;
	GList							*windowList;
	XfdashboardWindowTrackerWindow	*subwindow;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WINDOW(self));

	priv=self->priv;

	/* Do not setup sub-windows layer if there is no such layer */
	if(!priv->widgetSubwindowsLayer) return;

	/* Destroy all sub-windows and do not create sub-windows actor if showing
	 * them was disabled.
	 */
	xfdashboard_actor_remove_all_children(XFDASHBOARD_ACTOR(priv->widgetSubwindowsLayer));
	if(!priv->allowSubwindows || !priv->showSubwindows) return;

	/* Create sub-window actors for the windows belonging to this one */
	windowList=xfdashboard_window_tracker_get_windows_stacked(priv->windowTracker);
	for( ; windowList; windowList=g_list_next(windowList))
	{
		/* Get window at current position of iterator */
		subwindow=XFDASHBOARD_WINDOW_TRACKER_WINDOW(windowList->data);
		if(!subwindow) continue;

		/* Call signal handler for the event when a window is opened. It will
		 * check if this window is a visible child of this window and it will
		 * create the actor if needed.
		 */
		_xfdashboard_live_window_on_subwindow_opened(self, subwindow, priv->windowTracker);
	}
}

/* Window property changed so set up controls, title and icon */
static void _xfdashboard_live_window_on_window_changed(GObject *inObject,
														GParamSpec *inSpec,
														gpointer inUserData)
{
	XfdashboardLiveWindow			*self;
	XfdashboardLiveWindowPrivate	*priv;
	XfdashboardWindowTrackerWindow	*window;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WINDOW(inObject));

	self=XFDASHBOARD_LIVE_WINDOW(inObject);
	priv=self->priv;

	/* Get new window set */
	window=xfdashboard_live_window_simple_get_window(XFDASHBOARD_LIVE_WINDOW_SIMPLE(self));

	/* Set up this actor and child actor by calling each signal handler now */
	_xfdashboard_live_window_on_actions_changed(self, window, priv->windowTracker);
	_xfdashboard_live_window_on_icon_changed(self, window, priv->windowTracker);
	_xfdashboard_live_window_on_name_changed(self, window, priv->windowTracker);

	/* Set up sub-windows layer */
	_xfdashboard_live_window_setup_subwindows_layer(self);
}


/* IMPLEMENTATION: XfdashboardContainer */

/* Get preferred width */
static void _xfdashboard_live_window_get_preferred_width(XfdashboardActor *inActor,
															gint inForHeight,
															gint *outMinimumWidth,
															gint *outNaturalWidth)
{
	XfdashboardLiveWindow			*self;
	XfdashboardLiveWindowPrivate	*priv;
	gint							minWidth, naturalWidth;
	gint							childMinWidth, childNaturalWidth;
	GtkWidget						*child;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WINDOW(inActor));
	g_return_if_fail(inForHeight>=-1);

	self=XFDASHBOARD_LIVE_WINDOW(inActor);
	priv=self->priv;
	minWidth=naturalWidth=0;

	/* Chain up to determine size of window of this actor (should usually be the largest actor) */
	XFDASHBOARD_ACTOR_CLASS(xfdashboard_live_window_parent_class)->get_preferred_width(inActor, inForHeight, &minWidth, &naturalWidth);

	/* Determine size of each sub-window */
	for(child=gtk_widget_get_first_child(GTK_WIDGET(priv->widgetSubwindowsLayer)); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Only check visible children */
		if(!xfdashboard_actor_should_layout(GTK_WIDGET(child))) continue;

		/* Get size of child */
		gtk_widget_measure(child, GTK_ORIENTATION_HORIZONTAL, inForHeight, &childMinWidth, &childNaturalWidth, NULL, NULL);

		/* Remember largest size */
		minWidth=MAX(minWidth, childMinWidth);
		naturalWidth=MAX(naturalWidth, childNaturalWidth);
	}

	/* Determine size of title actor if visible */
	if(gtk_widget_get_visible(priv->widgetTitle))
	{
		/* Get size of child */
		gtk_widget_measure(priv->widgetTitle, GTK_ORIENTATION_HORIZONTAL, inForHeight, &childMinWidth, &childNaturalWidth, NULL, NULL);

		/* Remember largest size */
		minWidth=MAX(minWidth, childMinWidth);
		naturalWidth=MAX(naturalWidth, childNaturalWidth);
	}

	/* Determine size of close button actor if visible */
	if(gtk_widget_get_visible(priv->widgetClose))
	{
		/* Get size of child */
		gtk_widget_measure(priv->widgetClose, GTK_ORIENTATION_HORIZONTAL, inForHeight, &childMinWidth, &childNaturalWidth, NULL, NULL);

		/* Remember largest size */
		minWidth=MAX(minWidth, childMinWidth);
		naturalWidth=MAX(naturalWidth, childNaturalWidth);
	}

	/* Determine size of window number button actor if visible */
	if(gtk_widget_get_visible(priv->widgetWindowNumber))
	{
		/* Get size of child */
		gtk_widget_measure(priv->widgetWindowNumber, GTK_ORIENTATION_HORIZONTAL, inForHeight, &childMinWidth, &childNaturalWidth, NULL, NULL);

		/* Remember largest size */
		minWidth=MAX(minWidth, childMinWidth);
		naturalWidth=MAX(naturalWidth, childNaturalWidth);
	}

	/* Store sizes computed */
	if(outMinimumWidth) *outMinimumWidth=minWidth;
	if(outNaturalWidth) *outNaturalWidth=naturalWidth;
}

/* Get preferred height */
static void _xfdashboard_live_window_get_preferred_height(XfdashboardActor *inActor,
															gint inForWidth,
															gint *outMinimumHeight,
															gint *outNaturalHeight)
{
	XfdashboardLiveWindow			*self;
	XfdashboardLiveWindowPrivate	*priv;
	gint							minHeight, naturalHeight;
	gint							childMinHeight, childNaturalHeight;
	GtkWidget						*child;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WINDOW(inActor));
	g_return_if_fail(inForWidth>=-1);

	self=XFDASHBOARD_LIVE_WINDOW(inActor);
	priv=self->priv;
	minHeight=naturalHeight=0.0f;

	/* Chain up to determine size of window of this actor (should usually be the largest actor) */
	XFDASHBOARD_ACTOR_CLASS(xfdashboard_live_window_parent_class)->get_preferred_height(inActor, inForWidth, &minHeight, &naturalHeight);

	/* Determine size of each sub-window */
	for(child=gtk_widget_get_first_child(GTK_WIDGET(priv->widgetSubwindowsLayer)); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Only check visible children */
		if(!xfdashboard_actor_should_layout(GTK_WIDGET(child))) continue;

		/* Get size of child */
		gtk_widget_measure(child, GTK_ORIENTATION_VERTICAL, inForWidth, &childMinHeight, &childNaturalHeight, NULL, NULL);

		/* Remember largest size */
		minHeight=MAX(minHeight, childMinHeight);
		naturalHeight=MAX(naturalHeight, childNaturalHeight);
	}

	/* Determine size of title actor if visible */
	if(gtk_widget_get_visible(priv->widgetTitle))
	{
		/* Get size of child */
		gtk_widget_measure(priv->widgetTitle, GTK_ORIENTATION_VERTICAL, inForWidth, &childMinHeight, &childNaturalHeight, NULL, NULL);

		/* Remember largest size */
		minHeight=MAX(minHeight, childMinHeight);
		naturalHeight=MAX(naturalHeight, childNaturalHeight);
	}

	/* Determine size of close button actor if visible */
	if(gtk_widget_get_visible(priv->widgetClose))
	{
		/* Get size of child */
		gtk_widget_measure(priv->widgetClose, GTK_ORIENTATION_VERTICAL, inForWidth, &childMinHeight, &childNaturalHeight, NULL, NULL);

		/* Remember largest size */
		minHeight=MAX(minHeight, childMinHeight);
		naturalHeight=MAX(naturalHeight, childNaturalHeight);
	}

	/* Determine size of window number button actor if visible */
	if(gtk_widget_get_visible(priv->widgetWindowNumber))
	{
		/* Get size of child */
		gtk_widget_measure(priv->widgetWindowNumber, GTK_ORIENTATION_VERTICAL, inForWidth, &childMinHeight, &childNaturalHeight, NULL, NULL);

		/* Remember largest size */
		minHeight=MAX(minHeight, childMinHeight);
		naturalHeight=MAX(naturalHeight, childNaturalHeight);
	}

	/* Store sizes computed */
	if(outMinimumHeight) *outMinimumHeight=minHeight;
	if(outNaturalHeight) *outNaturalHeight=naturalHeight;
}

/* Allocate position and size of container and its children */
static void _xfdashboard_live_window_allocate(XfdashboardActor *inActor,
												const GtkAllocation *inAllocation,
												gint inBaseline)
{
	XfdashboardLiveWindow				*self;
	XfdashboardLiveWindowPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WINDOW(inActor));
	g_return_if_fail(inAllocation);

	self=XFDASHBOARD_LIVE_WINDOW(inActor);
	priv=self->priv;

	/* Set allocation of sub-windows layer if available */
	if(priv->widgetSubwindowsLayer)
	{
		GtkAllocation					allocationLayer;
		GtkAllocation					allocationChild;
		GtkWidget						*child;
		XfdashboardWindowTrackerWindow	*window;
		GtkRequisition					largestNatural;
		GtkRequisition					childNatural;
		GtkRequisition					layerNatural;
		gfloat							scaleNaturalWidth, scaleNaturalHeight;

		/* Calculate and set allocation at each sub-window on sub-windows layer.
		 * They need to be scaled down and to keep their aspect ratio to fit
		 * into allocation of sub-windows layer.
		 */
		largestNatural.width=largestNatural.height=0;

		window=xfdashboard_live_window_simple_get_window(XFDASHBOARD_LIVE_WINDOW_SIMPLE(self));
		if(window)
		{
			gint						windowWidth, windowHeight;

			xfdashboard_window_tracker_window_get_geometry(window, NULL, NULL, &windowWidth, &windowHeight);
			if(windowWidth>largestNatural.width) largestNatural.width=windowWidth;
			if(windowHeight>largestNatural.height) largestNatural.height=windowHeight;
		}

		for(child=gtk_widget_get_first_child(GTK_WIDGET(priv->widgetSubwindowsLayer)); child; child=gtk_widget_get_next_sibling(child))
		{
			/* Only check visible children */
			if(!xfdashboard_actor_should_layout(GTK_WIDGET(child))) continue;

			/* Get size of child */
			gtk_widget_get_preferred_size(child, NULL, &childNatural);

			/* Remember largest size */
			largestNatural.width=MAX(largestNatural.width, childNatural.width);
			largestNatural.height=MAX(largestNatural.height, childNatural.height);
		}

		/* Set allocation on sub-windows layer which covers the largest width and
		 * largest height of all windows (including main window of this actor itself)
		 * scaled down to fit into this actor's allocation and centered position.
		 */
		scaleNaturalWidth=(gfloat)inAllocation->width / (gfloat)largestNatural.width;
		scaleNaturalHeight=(gfloat)inAllocation->height / (gfloat)largestNatural.height;

		layerNatural.width=(gfloat)largestNatural.width*scaleNaturalWidth;
		allocationLayer.x=inAllocation->x+((inAllocation->width-layerNatural.width)/2);
		allocationLayer.width=layerNatural.width;

		layerNatural.height=(gfloat)largestNatural.height*scaleNaturalHeight;
		allocationLayer.y=inAllocation->y+((inAllocation->height-layerNatural.height)/2);
		allocationLayer.height=layerNatural.height;

		gtk_widget_size_allocate(priv->widgetSubwindowsLayer, &allocationLayer, inBaseline);

		for(child=gtk_widget_get_first_child(GTK_WIDGET(priv->widgetSubwindowsLayer)); child; child=gtk_widget_get_next_sibling(child))
		{
			/* Only check visible children */
			if(!xfdashboard_actor_should_layout(GTK_WIDGET(child))) continue;

			/* Get natural size of sub-window */
			gtk_widget_get_preferred_size(child, NULL, &childNatural);

			/* Scale down to fit size of allocation of sub-windows layer */
			childNatural.width=(gfloat)childNatural.width*scaleNaturalWidth;
			childNatural.height=(gfloat)childNatural.height*scaleNaturalHeight;

			/* Center sub-window in allocation of sub-windows layer */
			allocationChild.x=inAllocation->x+((layerNatural.width-childNatural.width)/2);
			allocationChild.width=childNatural.width;

			allocationChild.y=inAllocation->y+((layerNatural.height-childNatural.height)/2);
			allocationChild.height=childNatural.height;

			/* Set allocation of sub-window */
			gtk_widget_size_allocate(child, &allocationChild, inBaseline);
		}
	}

	/* Set allocation of controls layer if available */
	if(priv->widgetControlLayer)
	{
		GtkAllocation					allocationLayer;

		/* Set allocation on control layer which matches the actor's allocation at
		 * width and height but with origin position.
		 */
		allocationLayer.x=inAllocation->x;
		allocationLayer.y=inAllocation->y;
		allocationLayer.width=inAllocation->width;
		allocationLayer.height=inAllocation->height;

		gtk_widget_size_allocate(priv->widgetControlLayer, &allocationLayer, inBaseline);

		/* Set allocation on close actor */
		gtk_widget_size_allocate(priv->widgetClose, &allocationLayer, inBaseline);

		/* Set allocation on window number actor (expand to size of close button if needed) */
		gtk_widget_size_allocate(priv->widgetWindowNumber, &allocationLayer, inBaseline);

		/* Set allocation on title actor */
		gtk_widget_size_allocate(priv->widgetTitle, &allocationLayer, inBaseline);
	}
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_live_window_dispose(GObject *inObject)
{
	XfdashboardLiveWindow			*self=XFDASHBOARD_LIVE_WINDOW(inObject);
	XfdashboardLiveWindowPrivate	*priv=self->priv;

	/* Dispose allocated resources */
	if(priv->windowTracker)
	{
		g_signal_handlers_disconnect_by_data(priv->windowTracker, self);
		g_object_unref(priv->windowTracker);
		priv->windowTracker=NULL;
	}

	if(priv->widgetTitle)
	{
		gtk_widget_unparent(priv->widgetTitle);
		priv->widgetTitle=NULL;
	}

	if(priv->widgetClose)
	{
		gtk_widget_unparent(priv->widgetClose);
		priv->widgetClose=NULL;
	}

	if(priv->widgetWindowNumber)
	{
		gtk_widget_unparent(priv->widgetWindowNumber);
		priv->widgetWindowNumber=NULL;
	}

	if(priv->widgetControlLayer)
	{
		gtk_widget_unparent(priv->widgetControlLayer);
		priv->widgetControlLayer=NULL;
	}

	if(priv->widgetSubwindowsLayer)
	{
		gtk_widget_unparent(priv->widgetSubwindowsLayer);
		priv->widgetSubwindowsLayer=NULL;
	}

	if(priv->settingsAllowSubwindowsBinding)
	{
		g_object_unref(priv->settingsAllowSubwindowsBinding);
		priv->settingsAllowSubwindowsBinding=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_live_window_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_live_window_set_property(GObject *inObject,
													guint inPropID,
													const GValue *inValue,
													GParamSpec *inSpec)
{
	XfdashboardLiveWindow			*self;

	self=XFDASHBOARD_LIVE_WINDOW(inObject);

	switch(inPropID)
	{
		case PROP_WINDOW_NUMBER:
			_xfdashboard_live_window_set_window_number(self, g_value_get_uint(inValue));
			break;

		case PROP_SHOW_SUBWINDOWS:
			xfdashboard_live_window_set_show_subwindows(self, g_value_get_boolean(inValue));
			break;

		case PROP_ALLOW_SUBWINDOWS:
			xfdashboard_live_window_set_allow_subwindows(self, g_value_get_boolean(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_live_window_get_property(GObject *inObject,
													guint inPropID,
													GValue *outValue,
													GParamSpec *inSpec)
{
	XfdashboardLiveWindow			*self;
	XfdashboardLiveWindowPrivate	*priv;

	self=XFDASHBOARD_LIVE_WINDOW(inObject);
	priv=self->priv;

	switch(inPropID)
	{
		case PROP_WINDOW_NUMBER:
			g_value_set_uint(outValue, priv->windowNumber);
			break;

		case PROP_SHOW_SUBWINDOWS:
			g_value_set_boolean(outValue, priv->showSubwindows);
			break;

		case PROP_ALLOW_SUBWINDOWS:
			g_value_set_boolean(outValue, priv->allowSubwindows);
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
static void xfdashboard_live_window_class_init(XfdashboardLiveWindowClass *klass)
{
	XfdashboardActorClass		*actorClass=XFDASHBOARD_ACTOR_CLASS(klass);
	GObjectClass				*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	gobjectClass->dispose=_xfdashboard_live_window_dispose;
	gobjectClass->set_property=_xfdashboard_live_window_set_property;
	gobjectClass->get_property=_xfdashboard_live_window_get_property;

	actorClass->allocate=_xfdashboard_live_window_allocate;
	actorClass->get_preferred_width=_xfdashboard_live_window_get_preferred_width;
	actorClass->get_preferred_height=_xfdashboard_live_window_get_preferred_height;

	/* Define properties */
	/**
	 * XfdashboardLiveWindow:window-number:
	 *
	 * A number between 0 and 10 assigned to this window widget. If set to
	 * non-zero the close button will be hidden and the window number will be
	 * shown instead. If set to zero the close button will be shown again.
	 */
	XfdashboardLiveWindowProperties[PROP_WINDOW_NUMBER]=
		g_param_spec_uint("window-number",
							"Window number",
							"The assigned window number. If set to non-zero the close button will be hidden and the window number will be shown instead. If set to zero the close button will be shown again.",
							0, 10,
							0,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardLiveWindow:show-subwindows:
	 *
	 * A flag indicating if live windows should also show sub-windows like
	 * dialogs etc. within the main window. If set to %TRUE they will be shown
	 * and not shown if set to %FALSE.
	 */
	XfdashboardLiveWindowProperties[PROP_SHOW_SUBWINDOWS]=
		g_param_spec_boolean("show-subwindows",
								"Show sub-windows",
								"Whether to show sub-windows of this main window",
								TRUE,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardLiveWindow:allow-subwindows:
	 *
	 * A flag indicating if sub-windows of live windows, e.g. dialogs etc., are
	 * allowed at all and should be shown within the main window. If set to
	 * %TRUE they are allowed and may be shown (if
	 * XfdashboardLiveWindow:show-subwindows is also set to %TRUE), but if set
	 * to %FALSE they will not be shown regardless of value set at
	 * XfdashboardLiveWindow:show-subwindows.
	 */
	XfdashboardLiveWindowProperties[PROP_ALLOW_SUBWINDOWS]=
		g_param_spec_boolean("allow-subwindows",
								"Allow sub-windows",
								"Whether to show sub-windows if requested by theme",
								TRUE,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardLiveWindowProperties);

	/* Define stylable properties */
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardLiveWindowProperties[PROP_SHOW_SUBWINDOWS]);

	/* Define signals */
	/**
	 * XfdashboardLiveWindow::clicked:
	 * @self: A #XfdashboardLiveWindow
	 *
	 * This signal is emitted whenever this widget was clicked.
	 */
	XfdashboardLiveWindowSignals[SIGNAL_CLICKED]=
		g_signal_new("clicked",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardLiveWindowClass, clicked),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);

	/**
	 * XfdashboardLiveWindow::close:
	 * @self: A #XfdashboardLiveWindow
	 *
	 * This signal is emitted when the close button of this widget was clicked.
	 */
	XfdashboardLiveWindowSignals[SIGNAL_CLOSE]=
		g_signal_new("close",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardLiveWindowClass, close),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_live_window_init(XfdashboardLiveWindow *self)
{
	XfdashboardLiveWindowPrivate	*priv;
	XfdashboardAction				*action;
	XfdashboardSettings				*settings;

	priv=self->priv=xfdashboard_live_window_get_instance_private(self);

	/* This actor reacts on events */
	gtk_widget_set_sensitive(GTK_WIDGET(self), TRUE);

	/* Set default values */
	priv->windowTracker=xfdashboard_core_get_window_tracker();
	priv->windowNumber=0;
	priv->showSubwindows=TRUE;
	priv->allowSubwindows=TRUE;

	/* Set up container for sub-windows and add it before the container for controls
	 * to keep the controls on top.
	 */
	priv->widgetSubwindowsLayer=xfdashboard_actor_new();
	gtk_widget_set_sensitive(priv->widgetSubwindowsLayer, FALSE);
	xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), priv->widgetSubwindowsLayer);
	xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(priv->widgetSubwindowsLayer), "subwindows-layer");

	/* Set up container for controls and add child actors (order is important) */
	priv->widgetControlLayer=xfdashboard_actor_new();
	gtk_widget_set_sensitive(priv->widgetControlLayer, TRUE);
	xfdashboard_actor_set_layout_manager(XFDASHBOARD_ACTOR(priv->widgetControlLayer), xfdashboard_overlay_layout_new());
	xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), priv->widgetControlLayer);
	xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(priv->widgetControlLayer), "controls-layer");

	priv->widgetTitle=xfdashboard_label_new();
	gtk_widget_set_sensitive(priv->widgetTitle, TRUE);
	xfdashboard_label_set_style(XFDASHBOARD_LABEL(priv->widgetTitle), XFDASHBOARD_LABEL_STYLE_BOTH);
	xfdashboard_label_set_sync_icon_size(XFDASHBOARD_LABEL(priv->widgetTitle), TRUE);
	gtk_widget_set_hexpand(priv->widgetTitle, TRUE);
	gtk_widget_set_vexpand(priv->widgetTitle, TRUE);
	xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(priv->widgetControlLayer), priv->widgetTitle);
	xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(priv->widgetTitle), "title");

	priv->widgetClose=xfdashboard_button_new_with_text("X");
	gtk_widget_set_sensitive(priv->widgetClose, TRUE);
	gtk_widget_set_hexpand(priv->widgetClose, TRUE);
	gtk_widget_set_vexpand(priv->widgetClose, TRUE);
	xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(priv->widgetControlLayer), priv->widgetClose);
	xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(priv->widgetClose), "close-button");

	priv->widgetWindowNumber=xfdashboard_button_new();
	gtk_widget_set_sensitive(priv->widgetWindowNumber, FALSE);
	gtk_widget_set_visible(priv->widgetWindowNumber, FALSE);
	gtk_widget_set_hexpand(priv->widgetWindowNumber, TRUE);
	gtk_widget_set_vexpand(priv->widgetWindowNumber, TRUE);
	xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(priv->widgetControlLayer), priv->widgetWindowNumber);
	xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(priv->widgetWindowNumber), "window-number");

	/* Bind to settings to react on changes */
	settings=xfdashboard_core_get_settings();
	priv->settingsAllowSubwindowsBinding=
		g_object_bind_property(settings,
								"allow-subwindows",
								self,
								"allow-subwindows",
								G_BINDING_SYNC_CREATE);

	/* Connect signals */
	action=xfdashboard_click_action_new();
	xfdashboard_actor_add_action(XFDASHBOARD_ACTOR(self), action);
	g_signal_connect_swapped(action, "clicked", G_CALLBACK(_xfdashboard_live_window_on_clicked), self);

	g_signal_connect_swapped(priv->widgetClose, "clicked", G_CALLBACK(_xfdashboard_live_window_on_close_clicked), self);

	g_signal_connect(self, "notify::window", G_CALLBACK(_xfdashboard_live_window_on_window_changed), NULL);
	g_signal_connect_swapped(priv->windowTracker, "window-actions-changed", G_CALLBACK(_xfdashboard_live_window_on_actions_changed), self);
	g_signal_connect_swapped(priv->windowTracker, "window-icon-changed", G_CALLBACK(_xfdashboard_live_window_on_icon_changed), self);
	g_signal_connect_swapped(priv->windowTracker, "window-name-changed", G_CALLBACK(_xfdashboard_live_window_on_name_changed), self);
	g_signal_connect_swapped(priv->windowTracker, "window-opened", G_CALLBACK(_xfdashboard_live_window_on_subwindow_opened), self);
	g_signal_connect_swapped(priv->windowTracker, "window-workspace-changed", G_CALLBACK(_xfdashboard_live_window_on_subwindow_workspace_changed), self);
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_live_window_new:
 *
 * Creates a new widget to display windows with live updates, optionally with
 * their child windows, the window's title and controls, e.g. to close window.
 * But this functions creates this widget with no window set. Use function
 * xfdashboard_live_window_simple_set_window() to set window to show.
 *
 * Returns: (transfer full): A newly #XfdashboardLiveWindow widget
 */
GtkWidget* xfdashboard_live_window_new(void)
{
	return(GTK_WIDGET(g_object_new(XFDASHBOARD_TYPE_LIVE_WINDOW, NULL)));
}

/**
 * xfdashboard_live_window_new:
 * @inWindow: The window to show
 *
 * Creates a new widget and sets window @inWindow to display with live updates,
 * optionally with their child windows, the window's title and controls, e.g. to
 * close window.
 *
 * Returns: (transfer full): A newly #XfdashboardLiveWindow widget
 */
GtkWidget* xfdashboard_live_window_new_for_window(XfdashboardWindowTrackerWindow *inWindow)
{
	g_return_val_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(inWindow), NULL);

	return(GTK_WIDGET(g_object_new(XFDASHBOARD_TYPE_LIVE_WINDOW,
										"window", inWindow,
										NULL)));
}

/**
 * xfdashboard_live_window_get_show_subwindows:
 * @self: A #XfdashboardLiveWindow
 *
 * Whether child windows of this window at @self should be shown.
 *
 * Returns: %TRUE if child windows should be shown, otherwise %FALSE
 */
gboolean xfdashboard_live_window_get_show_subwindows(XfdashboardLiveWindow *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_LIVE_WINDOW(self), FALSE);

	return(self->priv->showSubwindows);
}

/**
 * xfdashboard_live_window_set_show_subwindows:
 * @self: A #XfdashboardLiveWindow
 * @inShowSubwindows: %TRUE if child windows should be shown or %FALSE if not
 *
 * If @inShowSubWindow is %TRUE all child windows of the window at @self will be
 * shown but if %FALSE they will be hidden. See xfdashboard_live_window_set_allow_subwindows()
 * if any child window will be tracked to get displayed also.
 */
void xfdashboard_live_window_set_show_subwindows(XfdashboardLiveWindow *self, gboolean inShowSubwindows)
{
	XfdashboardLiveWindowPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WINDOW(self));

	priv=self->priv;

	/* Set value if changed */
	if(priv->showSubwindows!=inShowSubwindows)
	{
		/* Set value */
		priv->showSubwindows=inShowSubwindows;

		/* Set up sub-windows layer */
		_xfdashboard_live_window_setup_subwindows_layer(self);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardLiveWindowProperties[PROP_SHOW_SUBWINDOWS]);
	}
}

/**
 * xfdashboard_live_window_get_allow_subwindows:
 * @self: A #XfdashboardLiveWindow
 *
 * Whether displaying child windows are allowed at all and will be tracked to
 * get displayed for window at @self.
 *
 * Returns: %TRUE if child windows are allowed, otherwise %FALSE
 */
gboolean xfdashboard_live_window_get_allow_subwindows(XfdashboardLiveWindow *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_LIVE_WINDOW(self), FALSE);

	return(self->priv->allowSubwindows);
}

/**
 * xfdashboard_live_window_get_allow_subwindows:
 * @self: A #XfdashboardLiveWindow
 * @inAllowSubwindows: %TRUE if child windows are allowed or %FALSE if not
 *
 * Whether displaying child windows are allowed at all and will be tracked to
 * get displayed for window at @self.
 *
 * If @inAllowSubwindows is %TRUE child windows are allowed at all and will be
 * tracked to get displayed also at @self. See xfdashboard_live_window_set_show_subwindows()
 * to get them displayed if allowed.
 */
void xfdashboard_live_window_set_allow_subwindows(XfdashboardLiveWindow *self, gboolean inAllowSubwindows)
{
	XfdashboardLiveWindowPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WINDOW(self));

	priv=self->priv;

	/* Set value if changed */
	if(priv->allowSubwindows!=inAllowSubwindows)
	{
		/* Set value */
		priv->allowSubwindows=inAllowSubwindows;

		/* Set up sub-windows layer */
		_xfdashboard_live_window_setup_subwindows_layer(self);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardLiveWindowProperties[PROP_ALLOW_SUBWINDOWS]);
	}
}
