/*
 * live-window-simple: An actor showing the content of a window which will
 *                     be updated if changed and visible on active workspace.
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
 * SECTION:live-window-simple
 * @short_description: A widget to display live window previews
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardLiveWindowSimple is actor to display live window previews using
 * #XfdashboardWindowContent.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/live-window-simple.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/enums.h>
#include <libxfdashboard/image-content.h>
#include <libxfdashboard/stylable.h>
#include <libxfdashboard/utils.h>
#include <libxfdashboard/window-content.h>
#include <libxfdashboard/window-tracker-window.h>
#include <libxfdashboard/debug.h>


/* Define this class in GObject system */
struct _XfdashboardLiveWindowSimplePrivate
{
	/* Properties related */
	XfdashboardWindowTrackerWindow			*window;
	XfdashboardLiveWindowSimpleDisplayType	displayType;
	gboolean								destroyOnClose;

	/* Instance related */
	gboolean								isVisible;
};

G_DEFINE_TYPE_WITH_PRIVATE(XfdashboardLiveWindowSimple,
							xfdashboard_live_window_simple,
							XFDASHBOARD_TYPE_ACTOR)

/* Properties */
enum
{
	PROP_0,

	PROP_WINDOW,
	PROP_DISPLAY_TYPE,
	PROP_DESTROY_ON_CLOSE,

	PROP_LAST
};

static GParamSpec* XfdashboardLiveWindowSimpleProperties[PROP_LAST]={ 0, };

/* Signals */
enum
{
	SIGNAL_GEOMETRY_CHANGED,
	SIGNAL_VISIBILITY_CHANGED,
	SIGNAL_WORKSPACE_CHANGED,

	SIGNAL_LAST
};

static guint XfdashboardLiveWindowSimpleSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Check if window should be shown */
static gboolean _xfdashboard_live_window_simple_is_visible_window(XfdashboardLiveWindowSimple *self, XfdashboardWindowTrackerWindow *inWindow)
{
	XfdashboardWindowTrackerWindowState		state;

	g_return_val_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(inWindow), FALSE);

	/* Determine if windows should be shown depending on its state */
	state=xfdashboard_window_tracker_window_get_state(inWindow);
	if((state & XFDASHBOARD_WINDOW_TRACKER_WINDOW_STATE_SKIP_PAGER) ||
		(state & XFDASHBOARD_WINDOW_TRACKER_WINDOW_STATE_SKIP_TASKLIST))
	{
		return(FALSE);
	}

	/* If we get here the window should be shown */
	return(TRUE);
}

/* Position and/or size of window has changed */
static void _xfdashboard_live_window_simple_on_geometry_changed(XfdashboardLiveWindowSimple *self,
																gpointer inUserData)
{
	XfdashboardLiveWindowSimplePrivate	*priv;
	XfdashboardWindowTrackerWindow		*window;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WINDOW_SIMPLE(self));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(inUserData));

	priv=self->priv;
	window=XFDASHBOARD_WINDOW_TRACKER_WINDOW(inUserData);

	/* Check if signal is for this window */
	if(window!=priv->window) return;

	/* Actor's allocation may change because of new geometry so relayout */
	xfdashboard_actor_queue_resize(XFDASHBOARD_ACTOR(self));

	/* Emit "geometry-changed" signal */
	g_signal_emit(self, XfdashboardLiveWindowSimpleSignals[SIGNAL_GEOMETRY_CHANGED], 0);
}

/* Window's state has changed */
static void _xfdashboard_live_window_simple_on_state_changed(XfdashboardLiveWindowSimple *self,
																XfdashboardWindowTrackerWindowState inOldState,
																gpointer inUserData)
{
	XfdashboardLiveWindowSimplePrivate				*priv;
	XfdashboardWindowTrackerWindow					*window;
	gboolean										isVisible;
	XfdashboardWindowTrackerWindowState				state;
	gint											i;
	static struct { gint mask; gchar *class; }		stateClassMap[]=
													{
														{ XFDASHBOARD_WINDOW_TRACKER_WINDOW_STATE_PINNED, "window-state-pinned" },
														{ XFDASHBOARD_WINDOW_TRACKER_WINDOW_STATE_MINIMIZED, "window-state-minimized" },
														{ XFDASHBOARD_WINDOW_TRACKER_WINDOW_STATE_MAXIMIZED, "window-state-maximized" },
														{ XFDASHBOARD_WINDOW_TRACKER_WINDOW_STATE_URGENT, "window-state-urgent" },
														{ 0, NULL },
													};

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WINDOW_SIMPLE(self));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(inUserData));

	priv=self->priv;
	window=XFDASHBOARD_WINDOW_TRACKER_WINDOW(inUserData);

	/* Check if signal is for this window */
	if(window!=priv->window) return;

	/* Check if window's visibility has changed */
	isVisible=_xfdashboard_live_window_simple_is_visible_window(self, window);
	if(priv->isVisible!=isVisible)
	{
		priv->isVisible=isVisible;
		g_signal_emit(self, XfdashboardLiveWindowSimpleSignals[SIGNAL_VISIBILITY_CHANGED], 0);
	}

	/* Add or remove classes depending on window states */
	state=xfdashboard_window_tracker_window_get_state(window);
	for(i=0; stateClassMap[i].mask && stateClassMap[i].class; i++)
	{
		if(state & stateClassMap[i].mask)
		{
			xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(self), stateClassMap[i].class);
		}
			else
			{
				xfdashboard_stylable_remove_class(XFDASHBOARD_STYLABLE(self), stateClassMap[i].class);
			}
	}
}

/* Window's workspace has changed */
static void _xfdashboard_live_window_simple_on_workspace_changed(XfdashboardLiveWindowSimple *self,
																	XfdashboardWindowTrackerWorkspace *inWorkspace,
																	gpointer inUserData)
{
	XfdashboardLiveWindowSimplePrivate	*priv;
	XfdashboardWindowTrackerWindow		*window;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WINDOW_SIMPLE(self));
	g_return_if_fail(!inWorkspace || XFDASHBOARD_IS_WINDOW_TRACKER_WORKSPACE(inWorkspace));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(inUserData));

	priv=self->priv;
	window=XFDASHBOARD_WINDOW_TRACKER_WINDOW(inUserData);

	/* Check if signal is for this window */
	if(window!=priv->window) return;

	/* Emit "workspace-changed" signal */
	g_signal_emit(self, XfdashboardLiveWindowSimpleSignals[SIGNAL_WORKSPACE_CHANGED], 0);
}

/* Window's was closed */
static void _xfdashboard_live_window_simple_on_closed(XfdashboardLiveWindowSimple *self,
														gpointer inUserData)
{
	XfdashboardLiveWindowSimplePrivate	*priv;
	XfdashboardWindowTrackerWindow		*window;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WINDOW_SIMPLE(self));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(inUserData));

	priv=self->priv;
	window=XFDASHBOARD_WINDOW_TRACKER_WINDOW(inUserData);

	/* Check if signal is for this window */
	if(window!=priv->window) return;

	/* Check if actor should be destroy when window was closed */
	if(priv->destroyOnClose)
	{
		XFDASHBOARD_DEBUG(self, WINDOWS,
							"Window '%s' was closed and auto-destruction of actor was requested",
							xfdashboard_window_tracker_window_get_name(priv->window));

		gtk_widget_unparent(GTK_WIDGET(self));
	}
}

/* Set up widget's content depending on display. If no window is set the current
 * content of this widget is destroyed and a new one is not set up. The widget will
 * be displayed empty.
 */
static void _xfdashboard_live_window_simple_setup_content(XfdashboardLiveWindowSimple *self)
{
	XfdashboardLiveWindowSimplePrivate	*priv;
	XfdashboardContent					*content;
	XfdashboardImageInfo				*imageInfo;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WINDOW_SIMPLE(self));

	priv=self->priv;
	content=NULL;

	/* Destroy old content */
	xfdashboard_actor_set_content(XFDASHBOARD_ACTOR(self), NULL);

	/* If no window is set we cannot set up the content widget. So just destroy
	 * the old one and return here.
	 */
	if(!priv->window) return;

	/* Setup content widget depending on display type */
	switch(priv->displayType)
	{
		case XFDASHBOARD_LIVE_WINDOW_SIMPLE_DISPLAY_TYPE_LIVE_PREVIEW:
			content=xfdashboard_window_tracker_window_get_content(priv->window);
			xfdashboard_actor_set_content(XFDASHBOARD_ACTOR(self), content);
			g_object_unref(content);
			break;

		case XFDASHBOARD_LIVE_WINDOW_SIMPLE_DISPLAY_TYPE_ICON:
			imageInfo=xfdashboard_image_info_new_from_pixbuf(xfdashboard_window_tracker_window_get_icon(priv->window));
			content=xfdashboard_image_content_new(imageInfo);
			xfdashboard_actor_set_content(XFDASHBOARD_ACTOR(self), content);
			g_object_unref(content);
			xfdashboard_image_info_unref(imageInfo);
			break;

		default:
			g_assert_not_reached();
			break;
	}
}

/* Get size of window */
static gboolean _xfdashboard_live_window_simple_get_window_size(XfdashboardLiveWindowSimple *self,
																gint *outWidth,
																gint *outHeight)
{
	XfdashboardLiveWindowSimplePrivate	*priv;
	gint								w, h;
	gint								windowWidth, windowHeight;
	XfdashboardContent					*content;

	g_return_val_if_fail(XFDASHBOARD_IS_LIVE_WINDOW_SIMPLE(self), FALSE);

	priv=self->priv;
	w=0;
	h=0;

	/* If no window was set yet, we cannot determine the size of a window */
	if(!priv->window) return(FALSE);

	/* Try to get geometry of window and if it fails, try to get the size of
	 * window from window content.
	 */
	if(xfdashboard_window_tracker_window_get_geometry(priv->window, NULL, NULL, &windowWidth, &windowHeight))
	{
		/* We could get geometry of window, so use its width and height */
		w=windowWidth;
		h=windowHeight;
	}
		else
		{
			/* We could not get geometry of window, so try to retrieve it from
			 * the window content if avilable.
			 */
			content=xfdashboard_actor_get_content(XFDASHBOARD_ACTOR(self));
			if(!content ||
				!XFDASHBOARD_IS_WINDOW_CONTENT(content) ||
				!xfdashboard_content_get_preferred_size(content, GTK_WIDGET(self), &windowWidth, &windowHeight))
			{
				/* Either no content was set or it was not a window content or
				 * the preferred size of the window content could not be
				 * retrieved.
				 */
				return(FALSE);
			}

			/* A content is set and it is a window content, so use its width and
			 * height.
			 */
			w=windowWidth;
			h=windowHeight;
		}

	/* Store width and height */
	if(outWidth) *outWidth=w;
	if(outHeight) *outHeight=h;

	/* If we get here, we could get the size of window and have stored it */
	return(TRUE);
}


/* IMPLEMENTATION: XfdashboardContainer */

/* Get preferred width of widget */
static void _xfdashboard_live_window_simple_get_preferred_width(XfdashboardActor *inActor,
																gint inForHeight,
																gint *outMinimumWidth,
																gint *outNaturalWidth)
{
	XfdashboardLiveWindowSimple				*self;
	gint									minimumSize, naturalSize;
	gint									windowWidth, windowHeight;
	gfloat									scale;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WINDOW_SIMPLE(inActor));
	g_return_if_fail(inForHeight>=-1);

	self=XFDASHBOARD_LIVE_WINDOW_SIMPLE(inActor);

	/* All window widget must be at least one pixel in size and is static */
	minimumSize=1;

	/* Determine natural size of window if available and visible. It should be
	 * the largest actor usually, so use its size as natural size of this widget
	 * but keep the minimum size of 1 pixel untouched (as it is static).
	 */
	naturalSize=1;
	if(gtk_widget_get_visible(GTK_WIDGET(self)) &&
		_xfdashboard_live_window_simple_get_window_size(self, &windowWidth, &windowHeight))
	{
		/* Initialize scale factor to normal size */
		scale=1.0f;

		/* If the width for a height is requested, scale the window size */
		if(inForHeight>0)
		{
			/* Get scale factor from window width and requested width */
			scale=(gfloat)inForHeight/(gfloat)windowHeight;
		}

		/* Set natural size */
		naturalSize=MAX(naturalSize, (gint)(windowWidth*scale));
	}

	/* Store sizes computed */
	if(outMinimumWidth) *outMinimumWidth=minimumSize;
	if(outNaturalWidth) *outNaturalWidth=naturalSize;
}

/* Get preferred height of widget */
static void _xfdashboard_live_window_simple_get_preferred_height(XfdashboardActor *inActor,
																	gint inForWidth,
																	gint *outMinimumHeight,
																	gint *outNaturalHeight)
{
	XfdashboardLiveWindowSimple				*self;
	gint									minimumSize, naturalSize;
	gint									windowWidth, windowHeight;
	gfloat									scale;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WINDOW_SIMPLE(inActor));
	g_return_if_fail(inForWidth>=-1);

	self=XFDASHBOARD_LIVE_WINDOW_SIMPLE(inActor);

	/* All window widget must be at least one pixel in size and is static */
	minimumSize=1;

	/* Determine natural size of window if available and visible. It should be
	 * the largest actor usually, so use its size as natural size of this widget
	 * but keep the minimum size of 1 pixel untouched (as it is static).
	 */
	naturalSize=1;
	if(gtk_widget_get_visible(GTK_WIDGET(self)) &&
		_xfdashboard_live_window_simple_get_window_size(self, &windowWidth, &windowHeight))
	{
		/* Initialize scale factor to normal size */
		scale=1.0f;

		/* If the height for a width is requested, scale the window size */
		if(inForWidth>0)
		{
			/* Get scale factor from window width and requested width */
			scale=(gfloat)inForWidth/(gfloat)windowWidth;
		}

		/* Set natural size */
		naturalSize=MAX(naturalSize, (gint)(windowHeight*scale));
	}

	/* Store sizes computed */
	if(outMinimumHeight) *outMinimumHeight=minimumSize;
	if(outNaturalHeight) *outNaturalHeight=naturalSize;
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_live_window_simple_dispose(GObject *inObject)
{
	XfdashboardLiveWindowSimple			*self=XFDASHBOARD_LIVE_WINDOW_SIMPLE(inObject);
	XfdashboardLiveWindowSimplePrivate	*priv=self->priv;

	/* Dispose allocated resources */
	if(priv->window)
	{
		g_signal_handlers_disconnect_by_data(priv->window, self);
		priv->window=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_live_window_simple_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_live_window_simple_set_property(GObject *inObject,
															guint inPropID,
															const GValue *inValue,
															GParamSpec *inSpec)
{
	XfdashboardLiveWindowSimple			*self;

	self=XFDASHBOARD_LIVE_WINDOW_SIMPLE(inObject);

	switch(inPropID)
	{
		case PROP_WINDOW:
			xfdashboard_live_window_simple_set_window(self, g_value_get_object(inValue));
			break;

		case PROP_DISPLAY_TYPE:
			xfdashboard_live_window_simple_set_display_type(self, g_value_get_enum(inValue));
			break;

		case PROP_DESTROY_ON_CLOSE:
			xfdashboard_live_window_simple_set_destroy_on_close(self, g_value_get_boolean(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_live_window_simple_get_property(GObject *inObject,
															guint inPropID,
															GValue *outValue,
															GParamSpec *inSpec)
{
	XfdashboardLiveWindowSimple			*self;
	XfdashboardLiveWindowSimplePrivate	*priv;

	self=XFDASHBOARD_LIVE_WINDOW_SIMPLE(inObject);
	priv=self->priv;

	switch(inPropID)
	{
		case PROP_WINDOW:
			g_value_set_object(outValue, priv->window);
			break;

		case PROP_DISPLAY_TYPE:
			g_value_set_enum(outValue, priv->displayType);
			break;

		case PROP_DESTROY_ON_CLOSE:
			g_value_set_boolean(outValue, priv->destroyOnClose);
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
static void xfdashboard_live_window_simple_class_init(XfdashboardLiveWindowSimpleClass *klass)
{
	XfdashboardActorClass		*actorClass=XFDASHBOARD_ACTOR_CLASS(klass);
	GObjectClass				*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	gobjectClass->dispose=_xfdashboard_live_window_simple_dispose;
	gobjectClass->set_property=_xfdashboard_live_window_simple_set_property;
	gobjectClass->get_property=_xfdashboard_live_window_simple_get_property;

	actorClass->get_preferred_width=_xfdashboard_live_window_simple_get_preferred_width;
	actorClass->get_preferred_height=_xfdashboard_live_window_simple_get_preferred_height;

	/* Define properties */
	/**
	 * XfdashboardLiveWindowSimple:window:
	 *
	 * The window this widget refers to.
	 */
	XfdashboardLiveWindowSimpleProperties[PROP_WINDOW]=
		g_param_spec_object("window",
								"Window",
								"The window to show",
								XFDASHBOARD_TYPE_WINDOW_TRACKER_WINDOW,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardLiveWindowSimple:display-type:
	 *
	 * The mode how to display the window.
	 */
	XfdashboardLiveWindowSimpleProperties[PROP_DISPLAY_TYPE]=
		g_param_spec_enum("display-type",
							"Display type",
							"How to display the window",
							XFDASHBOARD_TYPE_LIVE_WINDOW_SIMPLE_DISPLAY_TYPE,
							XFDASHBOARD_LIVE_WINDOW_SIMPLE_DISPLAY_TYPE_LIVE_PREVIEW,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardLiveWindowSimple:destroy-on-close:
	 *
	 * If set to %TRUE this widget should be destroyed automatically when window
	 * was closed.
	 */
	XfdashboardLiveWindowSimpleProperties[PROP_DESTROY_ON_CLOSE]=
		g_param_spec_boolean("destroy-on-close",
								"Destroy on close",
								"If this widget should be destroyed when window was closed",
								TRUE,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardLiveWindowSimpleProperties);

	/* Define stylable properties */
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardLiveWindowSimpleProperties[PROP_DISPLAY_TYPE]);

	/* Define signals */
	/**
	 * XfdashboardLiveWindowSimple::geometry-changed:
	 * @self: A #XfdashboardLiveWindowSimple
	 *
	 * This signal is emitted when the window this widget refers to has changed
	 * its position and/or size.
	 */
	XfdashboardLiveWindowSimpleSignals[SIGNAL_GEOMETRY_CHANGED]=
		g_signal_new("geometry-changed",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardLiveWindowSimpleClass, geometry_changed),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);

	/**
	 * XfdashboardLiveWindowSimple::visibility-changed:
	 * @self: A #XfdashboardLiveWindowSimple
	 * @inVisible: %TRUE if window became visible or %FALSE if hidden
	 *
	 * This signal is emitted when the window this widget refers to has changed
	 * its visible. If @inVisible is set to %TRUE it signals that window is now
	 * visible and it is to %FALSE if the window is now hidden.
	 */
	XfdashboardLiveWindowSimpleSignals[SIGNAL_VISIBILITY_CHANGED]=
		g_signal_new("visibility-changed",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardLiveWindowSimpleClass, visibility_changed),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__BOOLEAN,
						G_TYPE_NONE,
						1,
						G_TYPE_BOOLEAN);

	/**
	 * XfdashboardLiveWindowSimple::workspace-changed:
	 * @self: A #XfdashboardLiveWindowSimple
	 *
	 * This signal is emitted when the window this widget refers to has changed
	 * the workspace.
	 */
	XfdashboardLiveWindowSimpleSignals[SIGNAL_WORKSPACE_CHANGED]=
		g_signal_new("workspace-changed",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardLiveWindowSimpleClass, workspace_changed),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_live_window_simple_init(XfdashboardLiveWindowSimple *self)
{
	XfdashboardLiveWindowSimplePrivate	*priv;

	priv=self->priv=xfdashboard_live_window_simple_get_instance_private(self);

	/* This actor reacts on events */
	gtk_widget_set_sensitive(GTK_WIDGET(self), TRUE);

	/* Set default values */
	priv->window=NULL;
	priv->displayType=XFDASHBOARD_LIVE_WINDOW_SIMPLE_DISPLAY_TYPE_LIVE_PREVIEW;
	priv->destroyOnClose=TRUE;
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_live_window_simple_new:
 *
 * Creates a new widget to display windows with live updates. But this functions
 * creates this widget with no window set. Use function xfdashboard_live_window_simple_set_window()
 * to set window to show.
 *
 * Returns: (transfer full): A newly #XfdashboardLiveWindowSimple widget
 */
GtkWidget* xfdashboard_live_window_simple_new(void)
{
	return(GTK_WIDGET(g_object_new(XFDASHBOARD_TYPE_LIVE_WINDOW_SIMPLE, NULL)));
}

/**
 * xfdashboard_live_window_simple_new_for_window:
 * @inWindow: The window to show
 *
 * Creates a new widget and sets window @inWindow to display with live updates.
 *
 * Returns: (transfer full): A newly #XfdashboardLiveWindowSimple widget
 */
GtkWidget* xfdashboard_live_window_simple_new_for_window(XfdashboardWindowTrackerWindow *inWindow)
{
	g_return_val_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(inWindow), NULL);

	return(GTK_WIDGET(g_object_new(XFDASHBOARD_TYPE_LIVE_WINDOW_SIMPLE,
										"window", inWindow,
										NULL)));
}

/**
 * xfdashboard_live_window_simple_get_window:
 * @self: A #XfdashboardLiveWindowSimple
 *
 * Retrieves the #XfdashboardWindowTrackerWindow shown by @self.
 *
 * Returns: (transfer none): The #XfdashboardWindowTrackerWindow this widget
 *   shows or %NULL
 */
XfdashboardWindowTrackerWindow* xfdashboard_live_window_simple_get_window(XfdashboardLiveWindowSimple *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_LIVE_WINDOW_SIMPLE(self), NULL);

	return(self->priv->window);
}

/**
 * xfdashboard_live_window_simple_set_window:
 * @self: A #XfdashboardLiveWindowSimple
 * @inWindow: The #XfdashboardWindowTrackerWindow to show
 *
 * Sets the window @inWindow at widget at @self which controls which window to
 * show. If @inWindow is %NULL no window will be set and nothing will be shown.
 */
void xfdashboard_live_window_simple_set_window(XfdashboardLiveWindowSimple *self, XfdashboardWindowTrackerWindow *inWindow)
{
	XfdashboardLiveWindowSimplePrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WINDOW_SIMPLE(self));
	g_return_if_fail(!inWindow || XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(inWindow));

	priv=self->priv;

	/* Only set value if it changes */
	if(inWindow==priv->window) return;

	/* Release old value */
	if(priv->window)
	{
		g_signal_handlers_disconnect_by_data(priv->window, self);
		priv->window=NULL;
	}

	/* Set new value
	 * Window tracker objects should never be refed or unrefed, so just set new value
	 */
	priv->window=inWindow;
	if(priv->window)
	{
		/* Get visibility state of window */
		priv->isVisible=_xfdashboard_live_window_simple_is_visible_window(self, priv->window);

		/* Setup window widget content */
		_xfdashboard_live_window_simple_setup_content(self);

		/* Set up this widget and child widget by calling each signal handler now */
		_xfdashboard_live_window_simple_on_geometry_changed(self, priv->window);
		_xfdashboard_live_window_simple_on_state_changed(self, 0, priv->window);
		_xfdashboard_live_window_simple_on_workspace_changed(self, NULL, priv->window);

		/* Connect signal handlers */
		g_signal_connect_swapped(priv->window, "geometry-changed", G_CALLBACK(_xfdashboard_live_window_simple_on_geometry_changed), self);
		g_signal_connect_swapped(priv->window, "state-changed", G_CALLBACK(_xfdashboard_live_window_simple_on_state_changed), self);
		g_signal_connect_swapped(priv->window, "workspace-changed", G_CALLBACK(_xfdashboard_live_window_simple_on_workspace_changed), self);
		g_signal_connect_swapped(priv->window, "closed", G_CALLBACK(_xfdashboard_live_window_simple_on_closed), self);
	}
		else
		{
			/* Reset window content */
			xfdashboard_actor_set_content(XFDASHBOARD_ACTOR(self), NULL);

			/* Set window to invisible as NULL window is no window */
			priv->isVisible=FALSE;
		}

	/* Notify about property change */
	g_object_notify_by_pspec(G_OBJECT(self), XfdashboardLiveWindowSimpleProperties[PROP_WINDOW]);
}

/**
 * xfdashboard_live_window_simple_get_display_type:
 * @self: A #XfdashboardLiveWindowSimple
 *
 * Retrieves the mode of type #XfdashboardLiveWindowSimpleDisplayType how the
 * window of widget at @self is drawn.
 *
 * Returns: The display mode of type #XfdashboardLiveWindowSimpleDisplayType
 */
XfdashboardLiveWindowSimpleDisplayType xfdashboard_live_window_simple_get_display_type(XfdashboardLiveWindowSimple *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_LIVE_WINDOW_SIMPLE(self), XFDASHBOARD_LIVE_WINDOW_SIMPLE_DISPLAY_TYPE_LIVE_PREVIEW);

	return(self->priv->displayType);
}

/**
 * xfdashboard_live_window_simple_set_display_type:
 * @self: A #XfdashboardLiveWindowSimple
 * @inType: The display mode of type #XfdashboardLiveWindowSimpleDisplayType
 *
 * Sets the mode to @inType of type #XfdashboardLiveWindowSimpleDisplayType
 * which controls how the window of widget at @self is drawn.
 */
void xfdashboard_live_window_simple_set_display_type(XfdashboardLiveWindowSimple *self, XfdashboardLiveWindowSimpleDisplayType inType)
{
	XfdashboardLiveWindowSimplePrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WINDOW_SIMPLE(self));
	g_return_if_fail(inType>=XFDASHBOARD_LIVE_WINDOW_SIMPLE_DISPLAY_TYPE_LIVE_PREVIEW && inType<=XFDASHBOARD_LIVE_WINDOW_SIMPLE_DISPLAY_TYPE_ICON);

	priv=self->priv;

	/* Only set value if it changes */
	if(priv->displayType!=inType)
	{
		/* Set value */
		priv->displayType=inType;

		/* Setup window actor content */
		_xfdashboard_live_window_simple_setup_content(self);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardLiveWindowSimpleProperties[PROP_DISPLAY_TYPE]);
	}
}

/**
 * xfdashboard_live_window_simple_get_destroy_on_close:
 * @self: A #XfdashboardLiveWindowSimple
 *
 * Retrieves if the widget at @self should be destroyed automatically if the
 * window it refers to was closed.
 *
 * Returns: %TRUE if widget should be automatically destroyed or %FALSE if not
 */
gboolean xfdashboard_live_window_simple_get_destroy_on_close(XfdashboardLiveWindowSimple *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_LIVE_WINDOW_SIMPLE(self), FALSE);

	return(self->priv->destroyOnClose);
}

/**
 * xfdashboard_live_window_simple_set_destroy_on_close:
 * @self: A #XfdashboardLiveWindowSimple
 * @inDestroyOnClose: %TRUE if to destroy widget automatically or %FALSE
 *
 * Sets the flag to @inDestroyOnClose to destroy the widget at @self
 * automatically if the window was closed. If set to %TRUE it will be destroyed
 * when its referred window was closed. If set to %FALSE the callee should
 * connect to the XfdashboardLiveWindowSimple::close signal to get notified
 * when the widget should be destroyed and reconfigured.
 */
void xfdashboard_live_window_simple_set_destroy_on_close(XfdashboardLiveWindowSimple *self, gboolean inDestroyOnClose)
{
	XfdashboardLiveWindowSimplePrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_LIVE_WINDOW_SIMPLE(self));

	priv=self->priv;

	/* Only set value if it changes */
	if(priv->destroyOnClose!=inDestroyOnClose)
	{
		/* Set value */
		priv->destroyOnClose=inDestroyOnClose;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardLiveWindowSimpleProperties[PROP_DESTROY_ON_CLOSE]);
	}
}
