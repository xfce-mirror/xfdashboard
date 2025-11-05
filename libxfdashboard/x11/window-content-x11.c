/*
 * window-content: A content to share image of a window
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
 * SECTION:window-content-x11
 * @short_description: A content to display live window previews
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardWindowContentX11 is a #XfdashboardContent to delegate painting
 * the content of a window.
 *
 * If the X extension XComposite and XDamage are available it is able to update
 * the window whenever the window content has changed resulting in live previews
 * of windows. If only the X extension XComposite is available it can still
 * show the window content but as still image, i.e. a snapshot of the window.
 * But if XComposite extenstion is not available no window content can be shown
 * and it will fallback to use the window icon instead.
 *
 * #XfdashboardWindowContentX11 uses cairo to display the window content which
 * is very CPU intensive. But it is also able to use GLX and OpenGL for faster
 * and much more CPU friendly rendering of the window content if a #GdkGLContext
 * is provided when xfdashboard_content_draw() is called.
 *
 * Multiple widgets can use the same #XfdashboardWindowContentX11 instance,
 * in order to share resources.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/x11/window-content-x11.h>

#include <X11/Xlib.h>
#include <gdk/x11/gdkx.h>
#ifdef HAVE_XCOMPOSITE
#include <X11/extensions/Xcomposite.h>
#endif
#ifdef HAVE_XDAMAGE
#include <X11/extensions/Xdamage.h>
#endif

#include <libxfdashboard/x11/window-tracker-x11.h>
#include <libxfdashboard/window-content.h>
#include <libxfdashboard/debug.h>


/* Forward declaration */
static gboolean _xfdashboard_window_content_x11_on_x_event(XfdashboardWindowTrackerWindowX11 *inWindow, const XEvent *inEvent, gpointer inUserData);


/* Define this class in GObject system */
static void _xfdashboard_window_content_xfdashboard_content_iface_init(XfdashboardContentInterface *iface);

struct _XfdashboardWindowContentX11Private
{
	/* Properties related */
	XfdashboardWindowTrackerWindowX11			*window;
	gboolean									isMapped;

	/* Instance related */
	GdkDisplay									*display;

	Window										xWindowID;

	gboolean									isRedirectedWindow;
	XImage										*image;
	Pixmap										pixmap;
	Damage										damage;

	GdkMemoryTextureBuilder						*builder;
	GdkTexture									*texture;

	GdkTexture									*fallbackTexture;
};

G_DEFINE_TYPE_WITH_CODE(XfdashboardWindowContentX11,
						xfdashboard_window_content_x11,
						XFDASHBOARD_TYPE_WINDOW_CONTENT,
						G_ADD_PRIVATE(XfdashboardWindowContentX11)
						G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_CONTENT, _xfdashboard_window_content_xfdashboard_content_iface_init))

/* Properties */
enum
{
	PROP_0,

	PROP_WINDOW,
	PROP_MAPPED,

	PROP_LAST
};

static GParamSpec* XfdashboardWindowContentX11Properties[PROP_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Callback function used from registered callbacks in X event filter */
typedef gboolean (*XfdashboardWindowTrackerWindowX11FilterFunc)(XfdashboardWindowTrackerWindowX11 *inWindow,
																const XEvent *inXEevent,
																gpointer inUserData);

/* A callback entry used by event filter signal handler */
typedef struct
{
	XfdashboardWindowTrackerWindowX11				*window;
	XfdashboardWindowTrackerWindowX11FilterFunc		filterFunc;
	gpointer										userData;
} XfdashboardWindowTrackerWindowX11FilterCallback;

/* List of registered callbacks for X event filter signal handler */
static GList* 		_xfdashboard_window_content_x11_x_filter_callbacks=NULL;

/* Signal handler ID of X event filter */
static gulong 		_xfdashboard_window_content_x11_x_filter_signal_id=0;

/* X composite extension related */
#define COMPOSITE_VERSION_MIN_MAJOR		0
#define COMPOSITE_VERSION_MIN_MINOR		2
static gboolean		_xfdashboard_window_content_x11_have_composite_extension=FALSE;
static int			_xfdashboard_window_content_x11_composite_event_base=0;

/* X damage extension related */
static gboolean		_xfdashboard_window_content_x11_have_damage_extension=FALSE;
static int			_xfdashboard_window_content_x11_damage_event_base=0;

/* The global cache for window contents */
static GList*		_xfdashboard_window_content_x11_cache=NULL;

/* Callback to handle X events */
static gboolean _xfdashboard_window_content_x11_filter_x_events(GdkX11Display *inDisplay,
																gpointer *inXEvent,
																gpointer inUserData)
{
	const XEvent										*xEvent;
	GList												*iter;
	XfdashboardWindowTrackerWindowX11FilterCallback		*callback;
	gboolean											result;

	g_return_val_if_fail(GDK_IS_X11_DISPLAY(inDisplay), GDK_EVENT_PROPAGATE);
	g_return_val_if_fail(inXEvent, GDK_EVENT_PROPAGATE);

	xEvent=(const XEvent*)inXEvent;

	/* If X event is a damage event, iterate through list of callbacks and for
	 * each entry check if a window is set, user data is set and is a content,
	 * and finally check if its damage ID matches the damage of the X event.
	 */
	if(xEvent->type==(_xfdashboard_window_content_x11_damage_event_base+XDamageNotify))
	{
		XDamageNotifyEvent								*damageEvent;
		XfdashboardWindowContentX11						*content;

		/* Get damage event */
		damageEvent=(XDamageNotifyEvent*)inXEvent;

		/* Iterate through callback entries and lookup the one to call */
		for(iter=_xfdashboard_window_content_x11_x_filter_callbacks; iter; iter=g_list_next(iter))
		{
			/* Get callback entry */
			callback=(XfdashboardWindowTrackerWindowX11FilterCallback*)(iter->data);
			if(!callback) continue;

			/* Skip callback entry if no window is set */
			if(!callback->window) continue;

			/* Skip callback entry if no user data is set or the user data is
			 * not a X11 window content.
			 */
			if(!callback->userData) continue;
			if(!XFDASHBOARD_IS_WINDOW_CONTENT_X11(callback->userData)) continue;

			/* Skip callback entry if its damage does not match the event one */
			content=XFDASHBOARD_WINDOW_CONTENT_X11(callback->userData);
			if(content->priv->damage!=damageEvent->damage) continue;

			/* Call filter function */
			result=callback->filterFunc(callback->window, xEvent, callback->userData);
			if(result==GDK_EVENT_STOP) return(GDK_EVENT_STOP);
		}

		/* If we get here, all matching callbacks have been called but no one has
		 * stopped the event, so propagate it.
		 */
		return(GDK_EVENT_PROPAGATE);
	}

	/* Iterate through list of callbacks and call each one until end of list is
	 * reached or stop at first one returning GDK_EVENT_STOP.
	 */
	for(iter=_xfdashboard_window_content_x11_x_filter_callbacks; iter; iter=g_list_next(iter))
	{
		/* Get callback entry */
		callback=(XfdashboardWindowTrackerWindowX11FilterCallback*)(iter->data);
		if(!callback) continue;

		/* Skip callback entry if it does not match window */
		if(callback->window &&
			xfdashboard_window_tracker_window_x11_get_xid(callback->window)!=xEvent->xany.window)
		{
			continue;
		}

		/* Call filter function */
		result=callback->filterFunc(callback->window, xEvent, callback->userData);
		if(result==GDK_EVENT_STOP) return(GDK_EVENT_STOP);
	}

  /* If we get here, all callbacks have been called and no one stopped event */
  return(GDK_EVENT_PROPAGATE);
}

/* Remove a X11 (window) event filter handler */
static void _xfdashboard_window_content_x11_remove_x_filter(XfdashboardWindowTrackerWindowX11 *inWindow,
															XfdashboardWindowTrackerWindowX11FilterFunc inFilterFunction,
															gpointer inUserData)
{
	GdkDisplay											*display;
	XfdashboardWindowTrackerWindowX11FilterCallback		*callback;
	GList												*iter;

	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW_X11(inWindow));
	g_return_if_fail(inFilterFunction);

	/* Get display */
	display=gdk_display_get_default();
	if(!GDK_IS_X11_DISPLAY(display))
	{
		g_warning("%s is designed to work in X11 only, no valid display found",
					G_OBJECT_TYPE_NAME(XFDASHBOARD_TYPE_WINDOW_CONTENT_X11));
		return;
	}

	/* Lookup callback for filter callback function to remove and free found
	 * callback entry and remove it from list.
	 */
	for(iter=_xfdashboard_window_content_x11_x_filter_callbacks; iter; iter=g_list_next(iter))
	{
		/* Get callback entry */
		callback=(XfdashboardWindowTrackerWindowX11FilterCallback*)(iter->data);
		if(!callback) continue;

		/* Check if currently iterated callback entry matches the one to lookup.
		 * If it matches, free callback entry and stop iteration.
		 */
		if(callback->window==inWindow &&
			callback->filterFunc==inFilterFunction &&
			callback->userData==inUserData)
		{
			/* Release weak reference taken on window if a window was provided
			 * and still available.
			 */
			if(callback->window)
			{
				g_object_remove_weak_pointer(G_OBJECT(callback->window), (gpointer*)(&callback->window));
			}

			/* Free callback entry */
			g_free(callback);

			/* Remove freed callback entry from list */
			_xfdashboard_window_content_x11_x_filter_callbacks=g_list_delete_link(_xfdashboard_window_content_x11_x_filter_callbacks, iter);

			/* Stop iteration */
			break;
		}
	}

	/* Disconnect from "xevent" signal if no callback is registered anymore */
	if(!_xfdashboard_window_content_x11_x_filter_callbacks &&
		_xfdashboard_window_content_x11_x_filter_signal_id)
	{
		g_signal_handler_disconnect(display, _xfdashboard_window_content_x11_x_filter_signal_id);
		_xfdashboard_window_content_x11_x_filter_signal_id=0;
	}
}

/* Add a X11 (window) event filter handler */
static void _xfdashboard_window_content_x11_add_x_filter(XfdashboardWindowTrackerWindowX11 *inWindow,
															XfdashboardWindowTrackerWindowX11FilterFunc inFilterFunction,
															gpointer inUserData)
{
	GdkDisplay											*display;
	XfdashboardWindowTrackerWindowX11FilterCallback		*callback;

	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW_X11(inWindow));
	g_return_if_fail(inFilterFunction);

	/* Get display */
	display=gdk_display_get_default();
	if(!GDK_IS_X11_DISPLAY(display))
	{
		g_warning("%s is designed to work in X11 only, no valid display found",
					G_OBJECT_TYPE_NAME(XFDASHBOARD_TYPE_WINDOW_CONTENT_X11));
		return;
	}

	/* Register filter callback function */
	callback=g_new0(XfdashboardWindowTrackerWindowX11FilterCallback, 1);
	callback->window=inWindow;
	callback->filterFunc=inFilterFunction;
	callback->userData=inUserData;

	_xfdashboard_window_content_x11_x_filter_callbacks=g_list_append(_xfdashboard_window_content_x11_x_filter_callbacks, callback);

	/* Take a weak reference on window if a window was provided */
	if(callback->window)
	{
		g_object_add_weak_pointer(G_OBJECT(callback->window), (gpointer*)(&callback->window));
	}

	/* Connect to "xevent" signal if not connected */
	if(!_xfdashboard_window_content_x11_x_filter_signal_id)
	{
		_xfdashboard_window_content_x11_x_filter_signal_id=
			g_signal_connect(display,
								"xevent",
								G_CALLBACK(_xfdashboard_window_content_x11_filter_x_events),
								NULL);
	}
}

/* Check extension and set up basics */
static gpointer _xfdashboard_window_content_x11_check_extension(gpointer inObject)
{
	GdkDisplay		*gdkDisplay;
	Display			*display;
#ifdef HAVE_XCOMPOSITE
	int				compositeError=0;
	int				compositeVersionMajor=0;
	int				compositeVersionMinor=0;
#endif
#ifdef HAVE_XDAMAGE
	int				damageError=0;
	int				damageVersionMajor=0;
	int				damageVersionMinor=0;
#endif

	/* Get display */
	gdkDisplay=gdk_display_get_default();
	display=GDK_DISPLAY_XDISPLAY(gdkDisplay);
	if(G_UNLIKELY(display==None))
	{
		g_critical("No default X11 display found to check X extensions");
	}

	/* Check for composite extenstion */
	_xfdashboard_window_content_x11_have_composite_extension=FALSE;
#ifdef HAVE_XCOMPOSITE
	if(G_LIKELY(display!=None) &&
		XCompositeQueryExtension(display, &_xfdashboard_window_content_x11_composite_event_base, &compositeError))
	{
		compositeVersionMajor=compositeVersionMinor=0;
		if(XCompositeQueryVersion(display, &compositeVersionMajor, &compositeVersionMinor))
		{
			if(compositeVersionMajor>=COMPOSITE_VERSION_MIN_MAJOR && compositeVersionMinor>=COMPOSITE_VERSION_MIN_MINOR)
			{
				_xfdashboard_window_content_x11_have_composite_extension=TRUE;
				XFDASHBOARD_DEBUG(inObject, MISC, "X composite extension version %d.%d found", compositeVersionMajor, compositeVersionMinor);
g_print("!! X composite extension %d.%d found with event base %d\n", compositeVersionMajor, compositeVersionMinor, _xfdashboard_window_content_x11_composite_event_base);
			}
				else
				{
					g_warning("Need at least version %d.%d of composite extension but found %d.%d - using only still images of windows",
								COMPOSITE_VERSION_MIN_MAJOR, COMPOSITE_VERSION_MIN_MINOR, compositeVersionMajor, compositeVersionMinor);
				}
		}
			else g_warning("Query for X composite extension failed - using only still images of windows");
	}
		else g_warning("X does not support composite extension - using only still images of windows");
#else
	g_warning("No support for X composite extension was compiled-in - using still images of windows");
#endif

	/* Check for damage extension and get base of damage event in X */
	_xfdashboard_window_content_x11_have_damage_extension=FALSE;
	_xfdashboard_window_content_x11_damage_event_base=0;

#ifdef HAVE_XDAMAGE
	if(G_LIKELY(display!=None) &&
		XDamageQueryExtension(display, &_xfdashboard_window_content_x11_damage_event_base, &damageError))
	{
		_xfdashboard_window_content_x11_have_damage_extension=TRUE;

		XDamageQueryVersion(display, &damageVersionMajor, &damageVersionMinor);
		XFDASHBOARD_DEBUG(inObject, MISC,
							"X damage extension %d.%d found",
							damageVersionMajor, damageVersionMinor);
g_print("!! X damage extension %d.%d found with event base %d\n", damageVersionMajor, damageVersionMinor, _xfdashboard_window_content_x11_damage_event_base);
	}
		else
		{
			g_warning("Query for X damage extension resulted in error code %d - using only still images of windows",
						damageError);
		}
#else
	g_warning("No support for X damage extension was compiled-in - using only still images of window");
#endif

	return(GINT_TO_POINTER(TRUE));
}

/* Helper to begin catching X errors */
static void _xfdashboard_window_content_x11_push_trap_errors(XfdashboardWindowContentX11 *self)
{
	XfdashboardWindowContentX11Private		*priv;

	g_return_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(self));

	priv=self->priv;

	/* Catch X errors */
	gdk_x11_display_error_trap_push(priv->display);
}

/* Helper to end catching X errors, displaying error message on X errors and
 * returns TRUE if an error occured otherwise FALSE.
 */
static gboolean _xfdashboard_window_content_x11_pop_trap_error(XfdashboardWindowContentX11 *self)
{
	XfdashboardWindowContentX11Private		*priv;
	gint									xTrapError;

	g_return_val_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(self), TRUE);

	priv=self->priv;

	/* Check and get X error catched */
	xTrapError=gdk_x11_display_error_trap_pop(priv->display);
	if(xTrapError)
	{
		g_warning("Got X error %d for window '%s'",
					xTrapError,
					xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));

		/* Return TRUE on error */
		return(TRUE);
	}

	/* If we get here no X error was catched, so return FALSE */
	return(FALSE);
}

/* Find window content in global cache for requested window */
static XfdashboardWindowContentX11* _xfdashboard_window_content_x11_get_content_for_window(XfdashboardWindowTrackerWindowX11 *inWindow)
{
	XfdashboardWindowContentX11				*content;
	XfdashboardWindowTrackerWindow			*requestedWindow;
	XfdashboardWindowTrackerWindow			*contentWindow;
	GList									*iter;

	g_return_val_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW_X11(inWindow), NULL);

	requestedWindow=XFDASHBOARD_WINDOW_TRACKER_WINDOW(inWindow);

	/* Iterate through window contents in global cache and return the content
	 * matching the requested window.
	 */
	for(iter=_xfdashboard_window_content_x11_cache; iter; iter=g_list_next(iter))
	{
		/* Get window content to resume */
		content=XFDASHBOARD_WINDOW_CONTENT_X11(iter->data);

		/* Check if the currently iterated window content is the one for the
		 * requested window.
		 */
		contentWindow=xfdashboard_window_content_x11_get_window(content);
		if(xfdashboard_window_tracker_window_is_equal(contentWindow, requestedWindow))
		{
			return(content);
		}
	}

	/* If we get here, we did not find a matching content and return NULL */
	return(NULL);
}

/* Find X window for window frame of given X window content */
static Window _xfdashboard_window_content_x11_get_window_frame_xid(XfdashboardWindowContentX11 *self,
																	XfdashboardWindowTrackerWindowX11 *inWindow)
{
#define MWM_HINTS_DECORATIONS   (1L << 1)

	typedef struct {
		unsigned long flags;
		unsigned long functions;
		unsigned long decorations;
		long input_mode;
		unsigned long status;
	} MwmHints;

	XfdashboardWindowContentX11Private	*priv;
	Window								xWindowID;
	Window								iterXWindowID;
	Window								rootXWindowID;
	Window								foundXWindowID;
	Atom								mwmHintsAtom;
	Atom								mwmHintsType;
	gint								mwmHintsFormat;
	gulong								mwmHintsNumberItems;
	gulong								mwmHintsBytesAfter;
	guchar								*mwmHintsData;
	MwmHints							*mwmHints;

	g_return_val_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(self), None);
	g_return_val_if_fail(inWindow, None);

	priv=self->priv;

	/* Get X window */
	xWindowID=xfdashboard_window_tracker_window_x11_get_xid(inWindow);
	g_return_val_if_fail(xWindowID!=None, None);

	/* Check if window is client side decorated and if it has no decorations
	 * so skip finding window frame and behave like we did not found it.
	 */
	XSync(GDK_DISPLAY_XDISPLAY(priv->display), False);

	mwmHintsAtom=gdk_x11_get_xatom_by_name_for_display(priv->display, "_MOTIF_WM_HINTS");
	XGetWindowProperty(GDK_DISPLAY_XDISPLAY(priv->display),
						xWindowID,
						mwmHintsAtom, 0, sizeof(MwmHints)/sizeof(long),
						False,
						AnyPropertyType,
						&mwmHintsType,
						&mwmHintsFormat,
						&mwmHintsNumberItems,
						&mwmHintsBytesAfter,
						&mwmHintsData);
	if(mwmHintsType!=None)
	{
		/* Interpret X11 data as MWM hints */
		mwmHints=(MwmHints*)mwmHintsData;

		/* Check if decoration flag is set and if any decoration is set */
		if(!(mwmHints->flags & MWM_HINTS_DECORATIONS) || !mwmHints->decorations)
		{
			/* Release allocated resources */
			XFree(mwmHintsData);

			/* Return invalid window ID as we did not find the window ID */
			XFDASHBOARD_DEBUG(inWindow, WINDOWS,
								"Window '%s' has either CSD not enabled or no decorations applied so skip finding window frame",
								xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(inWindow)));

			return(None);
		}
	}
		else
		{
			XFDASHBOARD_DEBUG(inWindow, WINDOWS,
								"Could not get window decoration from window '%s'",
								xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(inWindow)));
		}

	if(mwmHintsData) XFree(mwmHintsData);

	/* Iterate through X window tree list upwards until root window reached.
	 * The last X window before root window is the one we are looking for.
	 */
	rootXWindowID=None;
	foundXWindowID=None;
	for(iterXWindowID=xWindowID; iterXWindowID && iterXWindowID!=rootXWindowID; )
	{
		Window	*children;
		guint	numberChildren;

		children=NULL;
		numberChildren=0;
		foundXWindowID=iterXWindowID;
		if(!XQueryTree(GDK_DISPLAY_XDISPLAY(priv->display), iterXWindowID, &rootXWindowID, &iterXWindowID, &children, &numberChildren))
		{
			iterXWindowID=None;
		}
		if(children) XFree(children);
	}

	/* Return found X window ID */
	return(foundXWindowID);

#undef MWM_HINTS_DECORATIONS
}

/* Update texture from window, if possible */
static void _xfdashboard_window_content_x11_update_texture(XfdashboardWindowContentX11 *self,
															GdkRectangle *inDamagedArea)
{
	XfdashboardWindowContentX11Private		*priv;
	GdkRectangle							windowGeometry;
	GBytes									*imageData;
	GdkTexture								*texture;
	gboolean								partialUpdate;

	g_return_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(self));

	priv=self->priv;
	imageData=NULL;

	/* If window is not mapped or no texture builder is available or the pixmap
	 * of the redirected window is missing, do nothing and return immediately.
	 */
	if(!priv->isMapped)
	{
g_print("§§ %s: Cannot update texture for non-mapped window '%s'\n", __FUNCTION__, xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
		return;
	}

	if(!priv->builder)
	{
g_print("§§ %s: Cannot update texture without texture builder for window '%s'\n", __FUNCTION__, xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
		return;
	}

	if(priv->pixmap==None)
	{
g_print("§§ %s: Cannot update texture without pixmap of window '%s'\n", __FUNCTION__, xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
		return;
	}

	/* Get size of window */
	windowGeometry.x=0;
	windowGeometry.y=0;
	xfdashboard_window_tracker_window_get_geometry(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window),
													NULL,
													NULL,
													&windowGeometry.width,
													&windowGeometry.height);

	/* Assume we can partially update */
	partialUpdate=TRUE;

	/* If we have no texture or it does not match window size, do full update */
	if(!priv->texture ||
		gdk_texture_get_width(priv->texture)!=windowGeometry.width ||
		gdk_texture_get_height(priv->texture)!=windowGeometry.height)
	{
g_print("() %s: Texture at %p with size (%dx%d) does not match window size (%dx%d)  of window '%s' - release texture\n",
		__FUNCTION__,
		priv->texture,
		priv->texture ? gdk_texture_get_width(priv->texture) : -1, priv->texture ? gdk_texture_get_height(priv->texture) : -1,
		windowGeometry.width, windowGeometry.height,
		xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));

		/* Set flag to perform full update */
		partialUpdate=FALSE;
	}

	/* If we have no image or it does not match window size, do full update */
	if(!priv->image ||
		priv->image->width!=windowGeometry.width ||
		priv->image->height!=windowGeometry.height)
	{
g_print("() %s: Image at %p with size (%dx%d) does not match window size (%dx%d)  of window '%s' - destroy image\n",
		__FUNCTION__,
		priv->image,
		priv->image ? priv->image->width : -1, priv->image ? priv->image->height : -1,
		windowGeometry.width, windowGeometry.height,
		xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));

		/* Set flag to perform full update */
		partialUpdate=FALSE;
	}

	/* If we have no data about damaged area or it is empty, do full update */
	if(!inDamagedArea ||
		inDamagedArea->width==0 ||
		inDamagedArea->height==0)
	{
g_print("() %s: Damage area not available or is empty for window '%s'\n", __FUNCTION__, xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));

		/* Set flag to perform full update */
		partialUpdate=FALSE;
	}

	/* If we cannot update partially, then release all resources we kept to be
	 * able to perform partial updates.
	 */
	if(!partialUpdate)
	{
		/* Release texture if available */
		if(priv->texture)
		{
			g_object_unref(priv->texture);
			priv->texture=NULL;
		}

		/* Release image if available */
		if(priv->image)
		{
			XDestroyImage(priv->image);
			priv->image=NULL;
		}
	}

	/* If we have to perform a full update, get a full image from X11 and set
	 * up a new teture.
	 */
	_xfdashboard_window_content_x11_push_trap_errors(self);
	{
		if(!partialUpdate)
		{
			/* Get full image from window */
			g_assert(priv->pixmap);
			g_assert(!priv->image);
			priv->image=XGetImage(GDK_DISPLAY_XDISPLAY(priv->display),
									priv->pixmap,
									0,
									0,
									windowGeometry.width,
									windowGeometry.height,
									AllPlanes,
									ZPixmap);

			/* Set up texture builder for full update */
			gdk_memory_texture_builder_set_update_texture(priv->builder, NULL);
			gdk_memory_texture_builder_set_update_region(priv->builder, NULL);

g_print("() %s: Full update of window '%s'\n", __FUNCTION__, xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
		}
			else
			{
				cairo_region_t				*textureRegion;
				cairo_rectangle_int_t		textureRect;

				/* Update image at damaged area from window */
				g_assert(priv->pixmap);
				g_assert(priv->image);
				g_assert(inDamagedArea);
				XGetSubImage(GDK_DISPLAY_XDISPLAY(priv->display),
								priv->pixmap,
								inDamagedArea->x,
								inDamagedArea->y,
								inDamagedArea->width,
								inDamagedArea->height,
								AllPlanes,
								ZPixmap,
								priv->image,
								inDamagedArea->x,
								inDamagedArea->y);

				/* Set up texture builder for partial update */
				textureRect.x=inDamagedArea->x;
				textureRect.y=inDamagedArea->y;
				textureRect.width=inDamagedArea->width;
				textureRect.height=inDamagedArea->height;
				textureRegion=cairo_region_create_rectangle(&textureRect);

				g_assert(priv->texture);
				gdk_memory_texture_builder_set_update_texture(priv->builder, priv->texture);
				gdk_memory_texture_builder_set_update_region(priv->builder, textureRegion);

				cairo_region_destroy(textureRegion);
g_print("() %s: PARTIAL update of window '%s'\n", __FUNCTION__, xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
			}
	}
	if(_xfdashboard_window_content_x11_pop_trap_error(self))
	{
g_print("§§ %s: Failed to update texture from image at %p for window '%s' because of X11 error\n", __FUNCTION__, priv->image, xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
		if(priv->image)
		{
			XDestroyImage(priv->image);
			priv->image=NULL;
		}
		return;
	}

	/* Set up image data to upload to texture */
	imageData=g_bytes_new(priv->image->data, priv->image->height * priv->image->bytes_per_line);

	/* Set up texture builder */
	gdk_memory_texture_builder_set_bytes(priv->builder, imageData);

	/* Get texture and replace current one, if any exists */
	texture=gdk_memory_texture_builder_build(priv->builder);

	if(priv->texture) g_object_unref(priv->texture);
	priv->texture=texture;

	/* Release allocated resources */
	if(imageData) g_bytes_unref(imageData);

	/* Invalidate content */
	xfdashboard_content_invalidate(XFDASHBOARD_CONTENT(self));
}

/* Get texture format from pixel format of X image */
static gboolean _xfdashboard_window_content_x11_get_texture_format_from_image(XImage *inImage,
																				GdkMemoryFormat *outFormat)
{
	GdkMemoryFormat		format;

	g_return_val_if_fail(inImage, FALSE);

	/* Determine texture format from pixel format of X image */
	if(inImage->depth==24 &&
		inImage->bits_per_pixel==24 &&
		inImage->red_mask==0xff0000 && inImage->green_mask==0xff00 && inImage->blue_mask==0xff)
	{
		format=(inImage->byte_order==LSBFirst ? GDK_MEMORY_B8G8R8 : GDK_MEMORY_R8G8B8);
	}
		else if((inImage->depth==24 || inImage->depth==32) &&
				inImage->bits_per_pixel==32 &&
				inImage->red_mask==0xff0000 && inImage->green_mask==0xff00 && inImage->blue_mask==0xff)
		{
			format=(inImage->byte_order==LSBFirst ? GDK_MEMORY_B8G8R8A8 : GDK_MEMORY_B8G8R8A8);
		}
		else
		{
			/* If we get here, we cannot determine the texture format from
			 * the pixel format of X image, so return just FALSE here.
			 */
			return(FALSE);
		}

	/* Store result */
	if(outFormat) *outFormat=format;

	/* We could determine the texture format, so return TRUE */
	return(TRUE);
}

/* Release resources acquired for continuous window texture updates */
static void _xfdashboard_window_content_x11_release_resources(XfdashboardWindowContentX11 *self)
{
	XfdashboardWindowContentX11Private		*priv;

	g_return_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(self));

	priv=self->priv;

	/* Release XDamage */
	if(priv->damage!=None)
	{
		_xfdashboard_window_content_x11_push_trap_errors(self);
		{
			XDamageDestroy(GDK_DISPLAY_XDISPLAY(priv->display), priv->damage);
			XSync(GDK_DISPLAY_XDISPLAY(priv->display), False);
		}
		if(_xfdashboard_window_content_x11_pop_trap_error(self))
		{
			g_warning("Failed to destroy damage at window '%s'",
						xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
		}
g_print("%s: Destroyed damage %lu for window '%s'\n", __FUNCTION__, priv->damage, xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
		priv->damage=None;
	}

	/* Release pixmap */
	if(priv->pixmap!=None)
	{
		_xfdashboard_window_content_x11_push_trap_errors(self);
		{
			XFreePixmap(GDK_DISPLAY_XDISPLAY(priv->display), priv->pixmap);
			XSync(GDK_DISPLAY_XDISPLAY(priv->display), False);
		}
		if(_xfdashboard_window_content_x11_pop_trap_error(self))
		{
			g_warning("Failed to free pixmap of window '%s'",
						xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
		}
g_print("%s: Freed pixmap %lu for window '%s'\n", __FUNCTION__, priv->pixmap, xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
		priv->pixmap=None;
	}

	/* Release image */
	if(priv->image)
	{
		_xfdashboard_window_content_x11_push_trap_errors(self);
		{
			XDestroyImage(priv->image);
			XSync(GDK_DISPLAY_XDISPLAY(priv->display), False);
		}
		if(_xfdashboard_window_content_x11_pop_trap_error(self))
		{
			g_warning("Failed to free image of window '%s'",
						xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
		}
g_print("%s: Freed image %p for window '%s'\n", __FUNCTION__, priv->image, xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
		priv->image=NULL;
	}

	/* Unredirect window */
	if(priv->isRedirectedWindow)
	{
		_xfdashboard_window_content_x11_push_trap_errors(self);
		{
			XCompositeUnredirectWindow(GDK_DISPLAY_XDISPLAY(priv->display), priv->xWindowID, CompositeRedirectAutomatic);
			priv->isRedirectedWindow=FALSE;
			XSync(GDK_DISPLAY_XDISPLAY(priv->display), False);
		}
		if(_xfdashboard_window_content_x11_pop_trap_error(self))
		{
			g_warning("Failed to unredirect window '%s'",
						xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
		}
g_print("%s: Unredirected window '%s'\n", __FUNCTION__, xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
	}

	/* Release texture builder */
	if(priv->builder)
	{
		g_object_unref(priv->builder);
		priv->builder=NULL;
	}

	/* Unset mapped state of window */
	if(priv->isMapped!=FALSE)
	{
		/* Set new value */
		priv->isMapped=FALSE;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardWindowContentX11Properties[PROP_MAPPED]);
	}
}

/* Set up resources for continuous window texture updates */
static void _xfdashboard_window_content_x11_acquire_resources(XfdashboardWindowContentX11 *self)
{
	XfdashboardWindowContentX11Private		*priv;
	XWindowAttributes						windowAttrs;
	gboolean								mapped;
	GBytes									*imageData;
	GdkTexture								*texture;
	GdkMemoryFormat							textureFormat;

	g_return_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(self));

	priv=self->priv;

	/* Perform fatal sanity checks as this object and X must be in a defined
	 * valid state.
	 */
	g_assert(priv->display!=NULL);
	g_assert(priv->window!=NULL);
	g_assert(priv->xWindowID!=None);
	g_assert(priv->builder==NULL);
	g_assert(priv->pixmap==None);
	g_assert(priv->damage==None);

	/* Check if window is mapped. By default it is not mapped. */
	mapped=FALSE;

	if(XGetWindowAttributes(GDK_DISPLAY_XDISPLAY(priv->display), priv->xWindowID, &windowAttrs))
	{
		/* Get map state from windows attributes and set flag if visible */
		if(windowAttrs.map_state==IsViewable)
		{
			mapped=TRUE;
			XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
								"Window '%s' is mapped and can be updated",
								xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
		}
			else
			{
				XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
									"Will not update non-mapped window '%s'",
									xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
			}
	}
		else
		{
			g_warning("Could not get attributes of window '%s'", xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
		}

	if(priv->isMapped!=mapped)
	{
		/* Set new value */
		priv->isMapped=mapped;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardWindowContentX11Properties[PROP_MAPPED]);
	}

	/* Ensure we get notified about structual changes of X window, e.g. map,
	 * unmap, resize etc.
	 */
	_xfdashboard_window_content_x11_push_trap_errors(self);
	{
		XSelectInput(GDK_DISPLAY_XDISPLAY(priv->display), priv->xWindowID, windowAttrs.your_event_mask | StructureNotifyMask);
	}
	if(_xfdashboard_window_content_x11_pop_trap_error(self))
	{
		g_warning("Failed to modify X event mask at window '%s'",
					xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
	}

	/* Only mapped windows can be set up */
	if(!priv->isMapped)
	{
		XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
							"Cannot acquire resources for unmapped window '%s'",
							xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));

g_print("&& is-mapped=%s - window '%s'\n",
		priv->isMapped ? "yes" : "no",
		xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));

		return;
	}

	/* Set up texture builder. To set up texture builder we have to determine
	 * the texture format. To determine the texture format we need the pixel
	 * format of the image of the window (not the pixmap we get from XComposite
	 * as it might not contain all information we need). As we need this image
	 * of the X window ID it is a nice side effect, a bonus that we can set up
	 * the initial texture that can be used as still image in case the further
	 * tasks (creating pixmap and damage) fail or their extensions are missing.
	 */
	_xfdashboard_window_content_x11_push_trap_errors(self);
	{
		priv->image=XGetImage(GDK_DISPLAY_XDISPLAY(priv->display),
								priv->xWindowID,
								0,
								0,
								windowAttrs.width,
								windowAttrs.height,
								AllPlanes,
								ZPixmap);
	}
	if(_xfdashboard_window_content_x11_pop_trap_error(self))
	{
		g_warning("Could not get initial texture as still image of window '%s' - using window icon", xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
		if(priv->image)
		{
			XDestroyImage(priv->image);
			priv->image=NULL;
		}
		return;
	}

	if(!_xfdashboard_window_content_x11_get_texture_format_from_image(priv->image, &textureFormat))
	{
		g_warning("Could not get texture format for initial texture of window '%s' - using window icon", xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
		if(priv->image)
		{
			XDestroyImage(priv->image);
			priv->image=NULL;
		}
		return;
	}

	priv->builder=gdk_memory_texture_builder_new();
	if(!priv->builder)
	{
		g_warning("Could not create texture builder for initial texture of window '%s' - using window icon", xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
		if(priv->image)
		{
			XDestroyImage(priv->image);
			priv->image=NULL;
		}
		return;
	}

	gdk_memory_texture_builder_set_format(priv->builder, textureFormat);
	gdk_memory_texture_builder_set_width(priv->builder, windowAttrs.width);
	gdk_memory_texture_builder_set_height(priv->builder, windowAttrs.height);
	gdk_memory_texture_builder_set_stride(priv->builder, priv->image->bytes_per_line);

	imageData=g_bytes_new(priv->image->data, priv->image->height * priv->image->bytes_per_line);
	gdk_memory_texture_builder_set_bytes(priv->builder, imageData);
	if(imageData) g_bytes_unref(imageData);

	texture=gdk_memory_texture_builder_build(priv->builder);
	if(!texture)
	{
		g_warning("Could not build inital texture of window '%s' - using window icon", xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
		if(priv->image)
		{
			XDestroyImage(priv->image);
			priv->image=NULL;
		}
		return;
	}

	if(priv->texture) g_object_unref(priv->texture);
	priv->texture=texture;

	if(priv->image)
	{
		XDestroyImage(priv->image);
		priv->image=NULL;
	}

	/* Get pixmap of window to render surfaces and textures */
#ifdef HAVE_XCOMPOSITE
	if(_xfdashboard_window_content_x11_have_composite_extension)
	{
		/* Redirect window */
		_xfdashboard_window_content_x11_push_trap_errors(self);
		{
			XCompositeRedirectWindow(GDK_DISPLAY_XDISPLAY(priv->display), priv->xWindowID, CompositeRedirectAutomatic);
			priv->isRedirectedWindow=TRUE;
			XSync(GDK_DISPLAY_XDISPLAY(priv->display), False);
		}
		if(_xfdashboard_window_content_x11_pop_trap_error(self))
		{
			g_warning("Failed to redirect window '%s'",
						xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
			return;
		}
		XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
							"Redirected window '%s'",
							xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));

		/* Get offscreen pixmap of window */
		_xfdashboard_window_content_x11_push_trap_errors(self);
		{
			priv->pixmap=XCompositeNameWindowPixmap(GDK_DISPLAY_XDISPLAY(priv->display), priv->xWindowID);
			XSync(GDK_DISPLAY_XDISPLAY(priv->display), False);
		}
		if(_xfdashboard_window_content_x11_pop_trap_error(self) ||
			priv->pixmap==None)
		{
			/* Show error message */
			g_warning("Could not get pixmap for window '%s'",
						xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));

			/* Free pixmap if availale because of X error */
			if(priv->pixmap!=None)
			{
				XFreePixmap(GDK_DISPLAY_XDISPLAY(priv->display), priv->pixmap);
				priv->pixmap=None;
				XSync(GDK_DISPLAY_XDISPLAY(priv->display), False);
			}
		}
		XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
							"Created named pixmap %lu for window '%s'",
							priv->pixmap,
							xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
	}
#endif

#ifdef HAVE_XDAMAGE
	/* Create XDamage for window to get notified about changes of window content
	 * and to update texture accordingly.
	 */
	if(_xfdashboard_window_content_x11_have_damage_extension)
	{
		_xfdashboard_window_content_x11_push_trap_errors(self);
		{
			priv->damage=XDamageCreate(GDK_DISPLAY_XDISPLAY(priv->display),
										priv->pixmap,
										XDamageReportBoundingBox);
			XSync(GDK_DISPLAY_XDISPLAY(priv->display), False);
		}
		if(_xfdashboard_window_content_x11_pop_trap_error(self) ||
			priv->damage==None)
		{
			/* Show error message */
			g_warning("Could not create damage for window '%s'",
						xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));

			/* Free damae if availale because of X error */
			if(priv->damage!=None)
			{
				XDamageDestroy(GDK_DISPLAY_XDISPLAY(priv->display), priv->damage);
				priv->damage=None;
				XSync(GDK_DISPLAY_XDISPLAY(priv->display), False);
			}
		}
		XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
							"Created damage %lu for window '%s'",
							priv->damage,
							xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
	}
#endif
}

/* A X event happened for this window content */
static gboolean _xfdashboard_window_content_x11_on_x_event(XfdashboardWindowTrackerWindowX11 *inWindow,
															const XEvent *inEvent,
															gpointer inUserData)
{
	XfdashboardWindowContentX11				*self;
	XfdashboardWindowContentX11Private		*priv;

	g_return_val_if_fail(!inWindow || XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW_X11(inWindow), GDK_EVENT_PROPAGATE);
	g_return_val_if_fail(inEvent, GDK_EVENT_PROPAGATE);
	g_return_val_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(inUserData), GDK_EVENT_PROPAGATE);

	self=XFDASHBOARD_WINDOW_CONTENT_X11(inUserData);
	priv=self->priv;

	/* Check for mapped, unmapped related X events as pixmap, damage, texture etc.
	 * needs to get acquired (resumed) or released (suspended).
	 */
	if(inEvent->xany.window==priv->xWindowID)
	{
		switch(inEvent->type)
		{
			case MapNotify:
g_print("%s: Got MapNotify for window '%s'\n", __FUNCTION__, xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
				if(!priv->isMapped)
				{
					XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
										"Window '%s' got MapNotify event from X and window content is not mapped, so resume and create resources",
										xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
					_xfdashboard_window_content_x11_acquire_resources(self);
				}
				break;

			case ConfigureNotify:
g_print("%s: Got ConfigureNotify for window '%s'\n", __FUNCTION__, xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
				XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
									"Window '%s' got ConfigureNotify event from X so re-create resources",
									xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
				_xfdashboard_window_content_x11_release_resources(self);
				_xfdashboard_window_content_x11_acquire_resources(self);
				break;

			case UnmapNotify:
				XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
									"Window '%s' got UnmapNotify event from X so suspend and release resources",
									xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
				_xfdashboard_window_content_x11_release_resources(self);
				break;

			case DestroyNotify:
				XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
									"Window '%s' got DestroyNotify event from X so suspend and release resources",
									xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
				_xfdashboard_window_content_x11_release_resources(self);
				break;

			default:
				/* We do not handle this type of X event, drop through ... */
				break;
		}
	}

	/* Check for damage event */
	if(inEvent->type==_xfdashboard_window_content_x11_damage_event_base+XDamageNotify)
	{
		XDamageNotifyEvent					*damageEvent;
		GdkRectangle						damageArea;

		/* Get damage event */
		damageEvent=(XDamageNotifyEvent*)inEvent;

		/* Set up damage area rectangle and update texture */
		damageArea.x=damageEvent->area.x;
		damageArea.y=damageEvent->area.y;
		damageArea.width=damageEvent->area.width;
		damageArea.height=damageEvent->area.height;
		_xfdashboard_window_content_x11_update_texture(self, &damageArea);

		/* Clear damage region to get notified again */
		XDamageSubtract(GDK_DISPLAY_XDISPLAY(priv->display), damageEvent->damage, None, None);
	}

	/* Always return value to propagate event to let other components handle
	 * this event also.
	 */
	return(GDK_EVENT_PROPAGATE);
}

/* Set window to handle and to display */
static void _xfdashboard_window_content_x11_set_window(XfdashboardWindowContentX11 *self, XfdashboardWindowTrackerWindowX11 *inWindow)
{
	XfdashboardWindowContentX11Private		*priv;
	GdkPixbuf								*windowIcon;

	g_return_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(self));
	g_return_if_fail(inWindow!=NULL && XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW_X11(inWindow));
	g_return_if_fail(self->priv->window==NULL);

	priv=self->priv;

	/* Freeze notifications and collect them */
	g_object_freeze_notify(G_OBJECT(self));

	/* Set new value */
	priv->window=inWindow;

	/* Get X window */
	// TODO: if(priv->includeWindowFrame)
	if(FALSE)
	{
		priv->xWindowID=_xfdashboard_window_content_x11_get_window_frame_xid(self, priv->window);
	}

	if(!priv->xWindowID)
	{
		priv->xWindowID=xfdashboard_window_tracker_window_x11_get_xid(priv->window);
	}

	/* Create fallback texture first in case we cannot create alive updated
	 * X11 surface for window in the next steps
	 */
	windowIcon=xfdashboard_window_tracker_window_get_icon(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window));
	priv->fallbackTexture=gdk_texture_new_for_pixbuf(windowIcon);

	XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
						"Created fallback texture with window icon of window '%s'",
						xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));


	/* Acquire resources to update texture for window. It may fail for various
	 * reasons, like missing extenstions, X errors etc., but will stay in a
	 * valid state.
	 */
	_xfdashboard_window_content_x11_acquire_resources(self);

	/* Add filter for this window to react on X events */
	_xfdashboard_window_content_x11_add_x_filter(priv->window, _xfdashboard_window_content_x11_on_x_event, self);
	XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
							"Added X event filter callback for window '%s'",
							xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));

	/* Notify about property change */
	g_object_notify_by_pspec(G_OBJECT(self), XfdashboardWindowContentX11Properties[PROP_WINDOW]);

	/* Thaw notifications and send them now */
	g_object_thaw_notify(G_OBJECT(self));
}


/* IMPLEMENTATION: XfdashboardContent */

/* Get preferred size of content */
static gboolean _xdashboard_window_content_x11_content_iface_get_preferred_size(XfdashboardContent *inContent,
																				GtkWidget *inWidget,
																				gint *outWidth,
																				gint *outHeight)
{
	XfdashboardWindowContentX11				*self;
	XfdashboardWindowContentX11Private		*priv;
	gint									w, h;

	g_return_val_if_fail(XFDASHBOARD_IS_CONTENT(inContent), FALSE);
	g_return_val_if_fail(!inWidget || GTK_IS_WIDGET(inWidget), FALSE);

	self=XFDASHBOARD_WINDOW_CONTENT_X11(inContent);
	priv=self->priv;

	/* If window is mapped then get size from cairo X11 surface ... */
	xfdashboard_window_tracker_window_get_geometry(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window), NULL, NULL, &w, &h);

	/* Set result values */
	if(outWidth) *outWidth=w;
	if(outHeight) *outHeight=h;

	return(TRUE);
}

/* Draw content */
static void _xdashboard_window_content_x11_content_iface_draw(XfdashboardContent *inContent,
																GtkWidget *inWidget,
																gint inWidth,
																gint inHeight,
																GtkSnapshot *inSnapshot)
{
	XfdashboardWindowContentX11				*self;
	XfdashboardWindowContentX11Private		*priv;

	g_return_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(inContent));
	g_return_if_fail(GTK_IS_WIDGET(inWidget));
	g_return_if_fail(inWidth>0);
	g_return_if_fail(inHeight>0);
	g_return_if_fail(GTK_IS_SNAPSHOT(inSnapshot));

	self=XFDASHBOARD_WINDOW_CONTENT_X11(inContent);
	priv=self->priv;

	/* Draw texture, if available */
	if(priv->texture)
	{
		/* Snapshot texture */
		gtk_snapshot_append_texture(inSnapshot,
									priv->texture,
									&GRAPHENE_RECT_INIT(0, 0, inWidth, inHeight));

		return;
	}

	/* Draw fallback texture, if available */
	if(priv->fallbackTexture)
	{
		/* Snapshot fallback texture */
		gtk_snapshot_append_texture(inSnapshot,
									priv->fallbackTexture,
									&GRAPHENE_RECT_INIT(0, 0, inWidth, inHeight));

		return;
	}

	// TODO: Draw black rectangle if neither texture nor fallback is available?
}

/* Interface initialization
 * Set up default functions
 */
static void _xfdashboard_window_content_xfdashboard_content_iface_init(XfdashboardContentInterface *iface)
{
	iface->get_preferred_size=_xdashboard_window_content_x11_content_iface_get_preferred_size;
	iface->draw=_xdashboard_window_content_x11_content_iface_draw;
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_window_content_x11_dispose(GObject *inObject)
{
	XfdashboardWindowContentX11				*self=XFDASHBOARD_WINDOW_CONTENT_X11(inObject);
	XfdashboardWindowContentX11Private		*priv=self->priv;


	/* Dispose allocated resources */
	_xfdashboard_window_content_x11_remove_x_filter(priv->window, _xfdashboard_window_content_x11_on_x_event, self);

	if(priv->texture)
	{
		XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
							"Destroying texture for window '%s'",
							xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
		g_object_unref(priv->texture);
		priv->texture=NULL;
	}

	if(priv->fallbackTexture)
	{
		XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
							"Destroying fallback texture for window '%s'",
							xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
		g_object_unref(priv->fallbackTexture);
		priv->fallbackTexture=NULL;
	}

	if(priv->builder)
	{
		g_object_unref(priv->builder);
		priv->builder=NULL;
	}

	if(priv->damage!=None)
	{
		XDamageDestroy(GDK_DISPLAY_XDISPLAY(priv->display), priv->damage);
		priv->damage=None;
	}

	if(priv->pixmap!=None)
	{
		XFreePixmap(GDK_DISPLAY_XDISPLAY(priv->display), priv->pixmap);
		priv->pixmap=None;
	}

	if(priv->image)
	{
		XDestroyImage(priv->image);
		priv->image=NULL;
	}

	if(priv->isRedirectedWindow)
	{
		XCompositeUnredirectWindow(GDK_DISPLAY_XDISPLAY(priv->display), priv->xWindowID, CompositeRedirectAutomatic);
		priv->isRedirectedWindow=FALSE;
	}

	if(priv->xWindowID!=None)
	{
		/* X resources like IDs cannot be freed. Just set to None */
		priv->xWindowID=None;
	}

	if(priv->window)
	{
		/* Window tracker resources should never be freed. Just set to NULL */
		priv->window=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_window_content_x11_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_window_content_x11_set_property(GObject *inObject,
															guint inPropID,
															const GValue *inValue,
															GParamSpec *inSpec)
{
	XfdashboardWindowContentX11		*self=XFDASHBOARD_WINDOW_CONTENT_X11(inObject);

	switch(inPropID)
	{
		case PROP_WINDOW:
			_xfdashboard_window_content_x11_set_window(self, XFDASHBOARD_WINDOW_TRACKER_WINDOW_X11(g_value_get_object(inValue)));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_window_content_x11_get_property(GObject *inObject,
															guint inPropID,
															GValue *outValue,
															GParamSpec *inSpec)
{
	XfdashboardWindowContentX11				*self=XFDASHBOARD_WINDOW_CONTENT_X11(inObject);
	XfdashboardWindowContentX11Private		*priv=self->priv;

	switch(inPropID)
	{
		case PROP_WINDOW:
			g_value_set_object(outValue, priv->window);
			break;

		case PROP_MAPPED:
			g_value_set_boolean(outValue, priv->isMapped);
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
void xfdashboard_window_content_x11_class_init(XfdashboardWindowContentX11Class *klass)
{
	GObjectClass					*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	gobjectClass->dispose=_xfdashboard_window_content_x11_dispose;
	gobjectClass->set_property=_xfdashboard_window_content_x11_set_property;
	gobjectClass->get_property=_xfdashboard_window_content_x11_get_property;

	/* Define properties */
	/**
	 * XfdashboardWindowContentX11:window:
	 *
	 * The window of type #XfdashboardWindowTrackerWindow this window content
	 * handles, draws and renders.
	 */
	XfdashboardWindowContentX11Properties[PROP_WINDOW]=
		g_param_spec_object("window",
							"Window",
							"The window to handle and draw",
							XFDASHBOARD_TYPE_WINDOW_TRACKER_WINDOW,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_CONSTRUCT_ONLY);

	/**
	 * XfdashboardWindowContentX11:mapped:
	 *
	 * A flag indicating if the window is mapped and therefore ready to get
	 * drawn and rendered.
	 */
	XfdashboardWindowContentX11Properties[PROP_MAPPED]=
		g_param_spec_boolean("mapped",
								"Mapped",
								"Whether this window is mapped and can be drawn",
								FALSE,
								G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

	// TODO: /**
	 // TODO: * XfdashboardWindowContentX11:include-window-frame:
	 // TODO: *
	 // TODO: * A flag indicating if the window content should include the window's frame
	 // TODO: * (if set to %TRUE) or should show just the window content (if set to
	 // TODO: * %FALSE).
	 // TODO: */
	// TODO: XfdashboardWindowContentX11Properties[PROP_INCLUDE_WINDOW_FRAME]=
		// TODO: g_param_spec_boolean("include-window-frame",
							// TODO: "Include window frame",
							// TODO: "Whether the window frame should be included",
							// TODO: FALSE,
							// TODO: G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardWindowContentX11Properties);
}

/* Object initialization
 * Create private structure and set up default values
 */
void xfdashboard_window_content_x11_init(XfdashboardWindowContentX11 *self)
{
	XfdashboardWindowContentX11Private		*priv;
	static GOnce							checkExtensions=G_ONCE_INIT;

	priv=self->priv=xfdashboard_window_content_x11_get_instance_private(self);

	/* Set default values */
	priv->display=gdk_display_get_default();
	priv->window=NULL;
	priv->isMapped=FALSE;
	priv->xWindowID=None;
	priv->isRedirectedWindow=FALSE;
	priv->image=NULL;
	priv->pixmap=None;
	priv->damage=None;
	priv->builder=NULL;
	priv->texture=NULL;
	priv->fallbackTexture=NULL;

	/* Check X extensions (will only be done once) */
	g_once(&checkExtensions, _xfdashboard_window_content_x11_check_extension, self);

	/* Add this window to global cache */
	_xfdashboard_window_content_x11_cache=g_list_prepend(_xfdashboard_window_content_x11_cache, self);
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_window_content_x11_new_for_window:
 * @inWindow: The #XfdashboardWindowTrackerWindowX11 to show at this content
 *
 * Creates a new #XfdashboardContent object for the requested window at
 * @inWindow. This content will update and invalidate itself whenever the window
 * content of window at @inWindow has changed. If needed extension are not
 * available still images or at least the window's window icon will be used as
 * fallback.
 *
 * Returns: (transfer full): A newly created #XfdashboardContent
 */
XfdashboardContent* xfdashboard_window_content_x11_new_for_window(XfdashboardWindowTrackerWindowX11 *inWindow)
{
	XfdashboardWindowContentX11		*content;

	g_return_val_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW_X11(inWindow), NULL);

	/* Check if we have a content for this window in the global list and re-use
	 * it if it exists. Ootherwise create a window content instance for window.
	 */
	content=_xfdashboard_window_content_x11_get_content_for_window(inWindow);
	if(!content)
	{
		/* Create window content */
		content=XFDASHBOARD_WINDOW_CONTENT_X11(g_object_new(XFDASHBOARD_TYPE_WINDOW_CONTENT_X11,
												"window", inWindow,
												NULL));
	}
		else
		{
			/* Take a reference on the already existing window content */
			g_object_ref(content);
		}

	/* Return window content */
	return(XFDASHBOARD_CONTENT(content));
}

/**
 * xfdashboard_window_content_x11_get_window:
 * @self: A #XfdashboardWindowContentX11
 *
 * Retrieve the window this window content at @self will draw.
 *
 * Returns: (transfer none): The #XfdashboardWindowTrackerWindow of @self
 */
XfdashboardWindowTrackerWindow* xfdashboard_window_content_x11_get_window(XfdashboardWindowContentX11 *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(self), NULL);

	return(XFDASHBOARD_WINDOW_TRACKER_WINDOW(self->priv->window));
}
