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
 * But if XComposite extenstion is not available no window content may be shown
 * and it will fallback to use the window icon instead.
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
#ifdef HAVE_XSHM
#include <sys/ipc.h>
#include <sys/shm.h>
#include <X11/extensions/XShm.h>
#endif

#include <libxfdashboard/x11/window-tracker-x11.h>
#include <libxfdashboard/core.h>
#include <libxfdashboard/settings.h>
#include <libxfdashboard/stylable.h>
#include <libxfdashboard/window-tracker.h>
#include <libxfdashboard/debug.h>


/* Definitions */
typedef enum /*< skip,prefix=XFDASHBOARD_WINDOW_CONTENT_X11_WORKAROUND_MODE >*/
{
	XFDASHBOARD_WINDOW_CONTENT_X11_WORKAROUND_MODE_NONE=0,
	XFDASHBOARD_WINDOW_CONTENT_X11_WORKAROUND_MODE_UNMINIMIZING,
	XFDASHBOARD_WINDOW_CONTENT_X11_WORKAROUND_MODE_REMINIMIZING,
	XFDASHBOARD_WINDOW_CONTENT_X11_WORKAROUND_MODE_DONE
} XfdashboardWindowContentX11WorkaroundMode;


/* Forward declaration */
static gboolean _xfdashboard_window_content_x11_on_x_event(XfdashboardWindowTrackerWindowX11 *inWindow, const XEvent *inEvent, gpointer inUserData);


/* Define this class in GObject system */
static void _xfdashboard_window_content_x11_content_iface_init(XfdashboardContentInterface *iface);
static void _xfdashboard_window_content_x11_stylable_iface_init(XfdashboardStylableInterface *iface);

struct _XfdashboardWindowContentX11Private
{
	/* Properties related */
	XfdashboardWindowTrackerWindowX11			*window;
	gboolean									isMapped;
	gboolean									includeWindowFrame;

	/* Instance related */
	Display										*display;
	GdkDisplay									*gdkDisplay;

	Window										xWindowID;

	XImage										*image;
#ifdef HAVE_XCOMPOSITE
	gboolean									isRedirectedWindow;
	Pixmap										pixmap;
#endif
#ifdef HAVE_XDAMAGE
	Damage										damage;
#endif
#ifdef HAVE_XSHM
	XShmSegmentInfo								shmInfo;
	Visual										*shmVisual;
	int											shmDepth;
#endif

	GdkMemoryTextureBuilder						*builder;
	GdkTexture									*texture;

	GdkTexture									*fallbackTexture;

	XfdashboardSettings							*settings;
	XfdashboardWindowContentX11WorkaroundMode	workaroundMode;
	XfdashboardWindowTrackerWindowState			workaroundOriginState;
	XfdashboardWindowTrackerWorkspace			*workaroundOriginWorkspace;
	guint										workaroundStateSignalID;
	guint										workaroundClosedSignalID;
	guint										workaroundCoreShutdownSignalID;
};

G_DEFINE_TYPE_WITH_CODE(XfdashboardWindowContentX11,
						xfdashboard_window_content_x11,
						XFDASHBOARD_TYPE_WINDOW_CONTENT,
						G_ADD_PRIVATE(XfdashboardWindowContentX11)
						G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_CONTENT, _xfdashboard_window_content_x11_content_iface_init)
						G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_STYLABLE, _xfdashboard_window_content_x11_stylable_iface_init))

/* Properties */
enum
{
	PROP_0,

	PROP_WINDOW,
	PROP_MAPPED,
	PROP_INCLUDE_WINDOW_FRAME,

	/* From interface: XfdashboardStylable */
	PROP_STYLE_CLASSES,
	PROP_STYLE_PSEUDO_CLASSES,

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

/* X shared memory extension related */
static gboolean		_xfdashboard_window_content_x11_have_shm_extension=FALSE;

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

#ifdef HAVE_XDAMAGE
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
#endif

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
	XfdashboardWindowContentX11				*self;
	XfdashboardWindowContentX11Private		*priv;
#ifdef HAVE_XCOMPOSITE
	int										compositeError=0;
	int										compositeVersionMajor=0;
	int										compositeVersionMinor=0;
#endif
#ifdef HAVE_XDAMAGE
	int										damageError=0;
	int										damageVersionMajor=0;
	int										damageVersionMinor=0;
#endif
#ifdef HAVE_XSHM
	int										shmVersionMajor=0;
	int										shmVersionMinor=0;
	int										shmSupportsPixmap=0;
#endif

	g_return_val_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(inObject), FALSE);

	self=XFDASHBOARD_WINDOW_CONTENT_X11(inObject);
	priv=self->priv;

	/* Get display */
	if(G_UNLIKELY(!priv->display))
	{
		g_critical("No default X11 display found to check X extensions");
	}

	/* Check for composite extenstion */
	_xfdashboard_window_content_x11_have_composite_extension=FALSE;
#ifdef HAVE_XCOMPOSITE
	if(G_LIKELY(priv->display) &&
		XCompositeQueryExtension(priv->display, &_xfdashboard_window_content_x11_composite_event_base, &compositeError))
	{
		compositeVersionMajor=compositeVersionMinor=0;
		if(XCompositeQueryVersion(priv->display, &compositeVersionMajor, &compositeVersionMinor))
		{
			if(compositeVersionMajor>=COMPOSITE_VERSION_MIN_MAJOR && compositeVersionMinor>=COMPOSITE_VERSION_MIN_MINOR)
			{
				_xfdashboard_window_content_x11_have_composite_extension=TRUE;
				XFDASHBOARD_DEBUG(inObject, WINDOWS_DEEP_DEBUG,
									"X composite extension version %d.%d found",
									compositeVersionMajor, compositeVersionMinor);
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
	if(G_LIKELY(priv->display) &&
		XDamageQueryExtension(priv->display, &_xfdashboard_window_content_x11_damage_event_base, &damageError))
	{
		_xfdashboard_window_content_x11_have_damage_extension=TRUE;

		XDamageQueryVersion(priv->display, &damageVersionMajor, &damageVersionMinor);
		XFDASHBOARD_DEBUG(inObject, WINDOWS_DEEP_DEBUG,
							"X damage extension %d.%d found",
							damageVersionMajor, damageVersionMinor);
	}
		else
		{
			g_warning("Query for X damage extension resulted in error code %d - using only still images of windows",
						damageError);
		}
#else
	g_warning("No support for X damage extension was compiled-in - using only still images of window");
#endif

	/* Check for X shared memory extension */
	_xfdashboard_window_content_x11_have_shm_extension=FALSE;
#ifdef HAVE_XSHM
	if(G_LIKELY(priv->display) &&
		XShmQueryExtension(priv->display))
	{
		_xfdashboard_window_content_x11_have_shm_extension=TRUE;

		XShmQueryVersion(priv->display, &shmVersionMajor, &shmVersionMinor, &shmSupportsPixmap);
		XFDASHBOARD_DEBUG(inObject, WINDOWS_DEEP_DEBUG,
							"X shared memory extension %d.%d found %s support for pixmap",
							shmVersionMajor, shmVersionMinor,
							shmSupportsPixmap!=0 ? "with" : "without");
	}
		else
		{
			g_warning("Query for X shared memory extension failed - not using shared memory");
		}
#else
	g_warning("No support for X shared memory extension was compiled-in - not using shared memory");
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
	gdk_x11_display_error_trap_push(priv->gdkDisplay);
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
	xTrapError=gdk_x11_display_error_trap_pop(priv->gdkDisplay);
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
		if(!content) continue;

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
	Atom								mwmHintsType;
	gint								mwmHintsFormat;
	gulong								mwmHintsNumberItems;
	gulong								mwmHintsBytesAfter;
	guchar								*mwmHintsData;
	MwmHints							*mwmHints;
	static Atom							mwmHintsAtom=None; /* This needs only to be resolved once */

	g_return_val_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(self), None);
	g_return_val_if_fail(inWindow, None);

	priv=self->priv;

	/* Get X window */
	xWindowID=xfdashboard_window_tracker_window_x11_get_xid(inWindow);
	g_return_val_if_fail(xWindowID!=None, None);

	/* Check if window is client side decorated and if it has no decorations
	 * so skip finding window frame and behave like we did not found it.
	 */
	XSync(priv->display, False);

	if(mwmHintsAtom==None) mwmHintsAtom=XInternAtom(priv->display, "_MOTIF_WM_HINTS", FALSE);
	XGetWindowProperty(priv->display,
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
		if(!XQueryTree(priv->display, iterXWindowID, &rootXWindowID, &iterXWindowID, &children, &numberChildren))
		{
			iterXWindowID=None;
		}
		if(children) XFree(children);
	}

	/* Return found X window ID */
	return(foundXWindowID);

#undef MWM_HINTS_DECORATIONS
}

/* The workarounded window needs to be cleaned up */
static void _xfdashboard_window_content_x11_finish_workaround(XfdashboardWindowContentX11 *self)
{
	XfdashboardWindowContentX11Private		*priv;
	XfdashboardCore							*core;

	g_return_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(self));

	priv=self->priv;

	/* Disconnect this signal handler to prevent unreferencing this object more
	 * than once, just in case this signal is emitted more than once. The same
	 * applies to shutdown signal of core or the combination of both.
	 */
	if(priv->workaroundClosedSignalID)
	{
		g_signal_handler_disconnect(priv->window, priv->workaroundClosedSignalID);
		priv->workaroundClosedSignalID=0;
	}

	if(priv->workaroundCoreShutdownSignalID)
	{
		core=xfdashboard_core_get_default();
		g_signal_handler_disconnect(core, priv->workaroundCoreShutdownSignalID);
		priv->workaroundCoreShutdownSignalID=0;
	}

	/* This window was handled by the workaround and an extra reference was
	 * taken, so release this extra reference now as last statement.
	 */
	g_object_unref(self);
}

/* Core shuts down and the workarounded window must be cleaned up */
static void _xfdashboard_window_content_x11_on_workaround_core_shutdown(XfdashboardWindowContentX11 *self,
																		gpointer inUserData)
{
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(self));

	/* Finish workaround of window */
	_xfdashboard_window_content_x11_finish_workaround(self);
}


/* The window, which was handled by the workaround, has been closed */
static void _xfdashboard_window_content_x11_on_workaround_window_closed(XfdashboardWindowContentX11 *self,
																		gpointer inUserData)
{
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(self));

	/* Finish workaround of window */
	_xfdashboard_window_content_x11_finish_workaround(self);
}

/* Check if we should workaround unmapped window for requested window and set up workaround */
static void _xfdashboard_window_content_x11_on_workaround_state_changed(XfdashboardWindowContentX11 *self,
																		XfdashboardWindowTrackerWindowState inOldStates,
																		gpointer inUserData)
{
	XfdashboardWindowContentX11Private		*priv;
	XfdashboardWindowTrackerWindowState		windowState;

	g_return_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(self));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW_X11(inUserData));

	priv=self->priv;

	/* Handle state change of window */
	windowState=xfdashboard_window_tracker_window_get_state(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window));

	switch(priv->workaroundMode)
	{
		case XFDASHBOARD_WINDOW_CONTENT_X11_WORKAROUND_MODE_UNMINIMIZING:
			/* Check if window is unminized now, then the X event handler should
			 * get a MapNotify event which will cause the needed resources to be
			 * created. So we have just to minimize the window again.
			 */
			if(G_LIKELY(!(windowState & XFDASHBOARD_WINDOW_TRACKER_WINDOW_STATE_MINIMIZED)))
			{
				/* Minimize window again */
				xfdashboard_window_tracker_window_hide(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window));

				/* Move to next stage of workaround */
				priv->workaroundMode=XFDASHBOARD_WINDOW_CONTENT_X11_WORKAROUND_MODE_REMINIMIZING;

				XFDASHBOARD_DEBUG(self, WINDOWS,
									"Unmapped window '%s' has workaround enabled and was unminimized",
									xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
			}
			break;

		case XFDASHBOARD_WINDOW_CONTENT_X11_WORKAROUND_MODE_REMINIMIZING:
			/* Check if window is now minized again, then we have to remove the
			 * "pinned" state by restoring its window state and we have to
			 * ensure the window is on its origin workspace again. Aldo stop the
			 * workaround here and disconnect this signal handler.
			 */
			if(G_LIKELY(windowState & XFDASHBOARD_WINDOW_TRACKER_WINDOW_STATE_MINIMIZED))
			{
				/* Unset "pinned" state by restoring origin state of window */
				xfdashboard_window_tracker_window_set_state(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window), priv->workaroundOriginState);

				/* Ensure window is on its origin workspace */
				if(priv->workaroundOriginWorkspace)
				{
					xfdashboard_window_tracker_window_move_to_workspace(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window), priv->workaroundOriginWorkspace);
					priv->workaroundOriginWorkspace=NULL;
				}

				/* Remove this signal handler */
				if(priv->workaroundStateSignalID)
				{
					g_signal_handler_disconnect(priv->window, priv->workaroundStateSignalID);
					priv->workaroundStateSignalID=0;
				}

				/* Move to next stage of workaround, i.e. "done" as this is the
				 * last stage.
				 */
				priv->workaroundMode=XFDASHBOARD_WINDOW_CONTENT_X11_WORKAROUND_MODE_DONE;

				XFDASHBOARD_DEBUG(self, WINDOWS,
									"Unmapped window '%s' has workaround enabled and was minimized again. Workaround now disabled.",
									xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
			}
			break;

		default:
			/* We should never get here but if we do it is more or less
			 * a critical error. Ensure that window is minimized (again)
			 * and stop xfdashboard.
			 */
			xfdashboard_window_tracker_window_hide(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window));
			g_critical("Unmapped window '%s' has workaround enabled but reached an unexpected state %d",
						xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)),
						priv->workaroundMode);
			g_assert_not_reached();
			break;
	}
}

/* Set up workaround if needed and wanted */
static void _xfdashboard_window_content_x11_setup_workaround(XfdashboardWindowContentX11 *self)
{
	XfdashboardWindowContentX11Private		*priv;
	gboolean								doWorkaround;
	XfdashboardWindowTrackerWindowState		windowState;
	XfdashboardCore							*core;

	g_return_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(self));

	priv=self->priv;

	/* We must have a valid window */
	g_assert(priv->window!=NULL && XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(priv->window));

	/* Check if should workaround unmapped windows at all */
	doWorkaround=xfdashboard_settings_get_enable_workaround_unmapped_window(priv->settings);
	if(!doWorkaround) return;

	/* Check if workaround is already set up */
	if(priv->workaroundMode!=XFDASHBOARD_WINDOW_CONTENT_X11_WORKAROUND_MODE_NONE) return;

	/* Only workaround unmapped windows */
	windowState=xfdashboard_window_tracker_window_get_state(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window));
	if(!(windowState & XFDASHBOARD_WINDOW_TRACKER_WINDOW_STATE_MINIMIZED)) return;

	/* Set flag that workaround is (going to be) set up */
	priv->workaroundMode=XFDASHBOARD_WINDOW_CONTENT_X11_WORKAROUND_MODE_UNMINIMIZING;

	/* We should do the workaround but we do not want to do it multiple times.
	 * So take an extra reference on this content to prevent this content to be
	 * destroyed if all actors which used this content, stopped using it, e.g.
	 * because the window was closed (which happens during workaround sequence).
	 * To get rid of the extra reference and get this content finally be
	 * destroyed, we connect to the window "close" signal which will release
	 * the extra reference.
	 * Also connect to "shutdown" signal of core to clean up this content, if
	 * the workarounded window is still open.
	 */
	g_object_ref(self);
	priv->workaroundClosedSignalID=g_signal_connect_swapped(priv->window,
															"closed",
															G_CALLBACK(_xfdashboard_window_content_x11_on_workaround_window_closed),
															self);

	core=xfdashboard_core_get_default();
	priv->workaroundCoreShutdownSignalID=g_signal_connect_swapped(core,
																	"shutdown",
																	G_CALLBACK(_xfdashboard_window_content_x11_on_workaround_core_shutdown),
																	self);

	/* Add style to window to flag it as "workarounded" */
	xfdashboard_stylable_add_pseudo_class(XFDASHBOARD_STYLABLE(self), "workaround");

	/* The workaround is as follows:
	 *
	 * 1.) Set up signal handlers to get notified about changes of window
	 * 2.) Remember workspace of window, pin window and unminimize window
	 * 3.) If window is visible, the needed resources will be created by design
	 * 4.) Minimize window, restore window state and ensure it is on its workspace again
	 * 5.) Stop watching for changes of window by disconnecting signal handlers
	 */
	priv->workaroundStateSignalID=g_signal_connect_swapped(priv->window,
															"state-changed",
															G_CALLBACK(_xfdashboard_window_content_x11_on_workaround_state_changed),
															self);

	priv->workaroundOriginWorkspace=xfdashboard_window_tracker_window_get_workspace(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window));

	priv->workaroundOriginState=xfdashboard_window_tracker_window_get_state(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window));
	xfdashboard_window_tracker_window_modify_state(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window),
													XFDASHBOARD_WINDOW_TRACKER_WINDOW_STATE_PINNED,
													0);

	xfdashboard_window_tracker_window_show(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window));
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
		XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
							"Cannot update texture for non-mapped window '%s'",
							xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
		return;
	}

	if(!priv->builder)
	{
		XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
							"Cannot update texture without texture builder for window '%s'",
							xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
		return;
	}

#ifdef HAVE_XCOMPOSITE
	if(priv->pixmap==None)
	{
		XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
							"Cannot update texture without pixmap of window '%s'",
							xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
		return;
	}
#endif

	/* Get size of window */
	windowGeometry.x=0;
	windowGeometry.y=0;
	if(priv->includeWindowFrame)
	{
		wnck_window_get_geometry(xfdashboard_window_tracker_window_x11_get_window(priv->window),
									NULL,
									NULL,
									&windowGeometry.width,
									&windowGeometry.height);
	}
		else
		{
			xfdashboard_window_tracker_window_get_geometry(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window),
															NULL,
															NULL,
															&windowGeometry.width,
															&windowGeometry.height);
		}

	/* Assume we can partially update */
	partialUpdate=TRUE;

	/* If we have no texture or it does not match window size, do full update */
	if(!priv->texture ||
		gdk_texture_get_width(priv->texture)!=windowGeometry.width ||
		gdk_texture_get_height(priv->texture)!=windowGeometry.height)
	{
		/* Set flag to perform full update */
		partialUpdate=FALSE;
	}

	/* If we have no image or it does not match window size, do full update */
	if(!priv->image ||
		priv->image->width!=windowGeometry.width ||
		priv->image->height!=windowGeometry.height)
	{
		/* Set flag to perform full update */
		partialUpdate=FALSE;
	}

	/* If we have no data about damaged area or it is empty, do full update */
	if(!inDamagedArea ||
		inDamagedArea->width==0 ||
		inDamagedArea->height==0)
	{
		/* Set flag to perform full update */
		partialUpdate=FALSE;
	}

	/* If we are using a X shared memory segment, do full update */
#ifdef HAVE_XSHM
	if(priv->shmInfo.shmid!=-1)
	{
		/* Set flag to perform full update */
		partialUpdate=FALSE;
	}
#endif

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
		Drawable							imageDrawable;

#ifdef HAVE_XCOMPOSITE
		imageDrawable=priv->pixmap;
#else
		imageDrawable=priv->xWindowID;
#endif

		if(!partialUpdate)
		{
			/* Get full image from window */
#ifdef HAVE_XCOMPOSITE
			g_assert(priv->pixmap);
#endif
#ifdef HAVE_XSHM
			g_assert(priv->shmVisual);
			g_assert(priv->shmDepth);
#endif
			g_assert(!priv->image);

#ifdef HAVE_XSHM
			if(priv->shmInfo.shmid!=-1)
			{
				/* We need a temporary image using our X shared memory segment
				 * and the full size of the window. We have to do it every time
				 * we want to update the texture as there is no XShmGetSubImage.
				 * As it is a temporary image, we have to ensure to destroy
				 * the image when we have updated the texture.
				 */
				priv->image=XShmCreateImage(priv->display,
											priv->shmVisual,
											priv->shmDepth,
											ZPixmap,
											NULL,
											&priv->shmInfo,
											windowGeometry.width,
											windowGeometry.height);

				/* Point image data to beginning of X shared memory segment */
				priv->image->data=priv->shmInfo.shmaddr;

				/* Get the image from X shared memory */
				XShmGetImage(priv->display,
								imageDrawable,
								priv->image,
								0,
								0,
								AllPlanes);
			}
			else
			{
#endif
				priv->image=XGetImage(priv->display,
										imageDrawable,
										0,
										0,
										windowGeometry.width,
										windowGeometry.height,
										AllPlanes,
										ZPixmap);
#ifdef HAVE_XSHM
			}
#endif

			/* Set up texture builder for full update */
			gdk_memory_texture_builder_set_update_texture(priv->builder, NULL);
			gdk_memory_texture_builder_set_update_region(priv->builder, NULL);
		}
			else
			{
				cairo_region_t				*textureRegion;
				cairo_rectangle_int_t		textureRect;

				/* Update image at damaged area from window */
#ifdef HAVE_XCOMPOSITE
				g_assert(priv->pixmap);
#endif
				g_assert(priv->image);
				g_assert(inDamagedArea);
				XGetSubImage(priv->display,
								imageDrawable,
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
			}
	}
	if(_xfdashboard_window_content_x11_pop_trap_error(self))
	{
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
#ifdef HAVE_XSHM
	if(priv->image)
	{
		/* Destroy temporary image created because of using a X shared memory
		 * segment.
		 */
		XDestroyImage(priv->image);
		priv->image=NULL;
	}
#endif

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
#ifdef HAVE_XDAMAGE
	if(priv->damage!=None)
	{
		_xfdashboard_window_content_x11_push_trap_errors(self);
		{
			XDamageDestroy(priv->display, priv->damage);
			XSync(priv->display, False);

			XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
								"Destroyed damaged %lu for window '%s'",
								priv->damage,
								xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));

			priv->damage=None;
		}
		if(_xfdashboard_window_content_x11_pop_trap_error(self))
		{
			g_warning("Failed to destroy damage at window '%s'",
						xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
		}
	}
#endif

#ifdef HAVE_XCOMPOSITE
	/* Release pixmap */
	if(priv->pixmap!=None)
	{
		_xfdashboard_window_content_x11_push_trap_errors(self);
		{
			XFreePixmap(priv->display, priv->pixmap);
			XSync(priv->display, False);

			XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
								"Freed named pixmap %lu for window '%s'",
								priv->pixmap,
								xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));

			priv->pixmap=None;
		}
		if(_xfdashboard_window_content_x11_pop_trap_error(self))
		{
			g_warning("Failed to free named pixmap of window '%s'",
						xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
		}
	}

	/* Unredirect window */
	if(priv->isRedirectedWindow)
	{
		_xfdashboard_window_content_x11_push_trap_errors(self);
		{
			XCompositeUnredirectWindow(priv->display, priv->xWindowID, CompositeRedirectAutomatic);
			XSync(priv->display, False);

			XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
								"Unredirected window '%s'",
								xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));

			priv->isRedirectedWindow=FALSE;
		}
		if(_xfdashboard_window_content_x11_pop_trap_error(self))
		{
			g_warning("Failed to unredirect window '%s'",
						xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
		}
	}
#endif

#ifdef HAVE_XSHM
	/* Release shared memory extension */
	if(priv->shmInfo.shmid!=-1)
	{
		XShmDetach(priv->display, &priv->shmInfo);
		shmdt(priv->shmInfo.shmaddr);
		shmctl(priv->shmInfo.shmid, IPC_RMID, 0);

		priv->shmVisual=NULL;
		priv->shmDepth=0;

		XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
							"Detached and released X shared memory segment with ID %d at address %p for window '%s'",
							priv->shmInfo.shmid,
							priv->shmInfo.shmaddr,
							xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));

		priv->shmInfo.shmid=-1;
	}
#endif

	/* Release image */
	if(priv->image)
	{
		_xfdashboard_window_content_x11_push_trap_errors(self);
		{
			XDestroyImage(priv->image);
			XSync(priv->display, False);

			XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
								"Freed image %p for window '%s'",
								priv->image,
								xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));

			priv->image=NULL;
		}
		if(_xfdashboard_window_content_x11_pop_trap_error(self))
		{
			g_warning("Failed to free image of window '%s'",
						xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
		}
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
#ifdef HAVE_XCOMPOSITE
	g_assert(priv->pixmap==None);
#endif
#ifdef HAVE_XDAMAGE
	g_assert(priv->damage==None);
#endif
#ifdef HAVE_XSHM
	g_assert(priv->shmInfo.shmid==-1);
#endif

	/* Check if window is mapped. By default it is not mapped. */
	mapped=FALSE;

	if(XGetWindowAttributes(priv->display, priv->xWindowID, &windowAttrs))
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
		XSelectInput(priv->display, priv->xWindowID, windowAttrs.your_event_mask | StructureNotifyMask);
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
		return;
	}

	/* Set up texture builder. To set up texture builder we have to determine
	 * the texture format. To determine the texture format we need the pixel
	 * format of the image of the window (not the pixmap we get from XComposite
	 * as it might not contain all information we need). As we need this image
	 * of the X window ID it is a nice side effect, a bonus that we can set up
	 * the initial texture that can be used as still image in case the further
	 * tasks (creating pixmap and damage) fail or their extensions are missing.
	 * We also set up the X shared memory segment.
	 */
	_xfdashboard_window_content_x11_push_trap_errors(self);
	{
		priv->image=XGetImage(priv->display,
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

#ifdef HAVE_XSHM
	/* Set up X shared memory segment */
	if(_xfdashboard_window_content_x11_have_shm_extension)
	{
		priv->shmInfo.shmid=shmget(IPC_PRIVATE,
									priv->image->bytes_per_line * priv->image->height,
									IPC_CREAT | 0777);
		if(priv->shmInfo.shmid==-1)
		{
			g_warning("Could not get X shared memory segment ID for window '%s'", xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
		}

		if(priv->shmInfo.shmid!=-1)
		{
			priv->shmInfo.shmaddr=shmat(priv->shmInfo.shmid, 0, 0);
			if(priv->shmInfo.shmaddr==(void*)-1)
			{
				g_warning("Could not set up X shared memory segment for window '%s'", xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
				shmctl(priv->shmInfo.shmid, IPC_RMID, 0);
				priv->shmInfo.shmid=-1;
			}
		}

		if(priv->shmInfo.shmid!=-1)
		{
			priv->shmInfo.readOnly=False;
			if(XShmAttach(priv->display, &priv->shmInfo)==0)
			{
				g_warning("Could not attach X shared memory segment for window '%s'", xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
				shmdt(priv->shmInfo.shmaddr);
				shmctl(priv->shmInfo.shmid, IPC_RMID, 0);
				priv->shmInfo.shmid=-1;
			}
		}

		if(priv->shmInfo.shmid!=-1)
		{
			/* Remember visual and depth from window for later use when updating
			 * the texture where we need to create a temporary image.
			 */
			priv->shmVisual=windowAttrs.visual;
			priv->shmDepth=windowAttrs.depth;

			XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
								"Set up X shared memory segment with ID %d at address %p for window '%s'",
								priv->shmInfo.shmid,
								priv->shmInfo.shmaddr,
								xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
		}
	}
#endif

	/* Release image of the window now as texture builder and, if extension is
	 * available, the X shared memory segment are set up.
	 */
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
			XCompositeRedirectWindow(priv->display, priv->xWindowID, CompositeRedirectAutomatic);
			priv->isRedirectedWindow=TRUE;
			XSync(priv->display, False);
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
			priv->pixmap=XCompositeNameWindowPixmap(priv->display, priv->xWindowID);
			XSync(priv->display, False);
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
				XFreePixmap(priv->display, priv->pixmap);
				priv->pixmap=None;
				XSync(priv->display, False);
			}
		}
		XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
							"Created named pixmap %lu for window '%s'",
							priv->pixmap,
							xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
	}

#ifdef HAVE_XDAMAGE
	/* Create XDamage for window to get notified about changes of window content
	 * and to update texture accordingly.
	 */
	if(_xfdashboard_window_content_x11_have_damage_extension)
	{
		_xfdashboard_window_content_x11_push_trap_errors(self);
		{
			priv->damage=XDamageCreate(priv->display,
										priv->pixmap,
										XDamageReportBoundingBox);
			XSync(priv->display, False);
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
				XDamageDestroy(priv->display, priv->damage);
				priv->damage=None;
				XSync(priv->display, False);
			}
		}
		XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
							"Created damage %lu for window '%s'",
							priv->damage,
							xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
	}
#endif /* HAVE_XDAMAGE */
#endif /* HAVE_XCOMPOSITE */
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
				if(!priv->isMapped)
				{
					/* Acquire resources for mapped window which was unmapped
					 * before.
					 */
					XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
										"Window '%s' got MapNotify event from X and window content is not mapped, so resume and create resources",
										xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
					_xfdashboard_window_content_x11_acquire_resources(self);

					/* Add style to now mapped window */
					xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(self), "mapped");
				}
				break;

			case ConfigureNotify:
				XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
									"Window '%s' got ConfigureNotify event from X so re-create resources",
									xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
				_xfdashboard_window_content_x11_release_resources(self);
				_xfdashboard_window_content_x11_acquire_resources(self);
				break;

			case UnmapNotify:
				/* Release resources for window which was is now unmapped */
				XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
									"Window '%s' got UnmapNotify event from X so suspend and release resources",
									xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
				_xfdashboard_window_content_x11_release_resources(self);

				/* Remove style from unmapped window */
				xfdashboard_stylable_remove_class(XFDASHBOARD_STYLABLE(self), "mapped");
				break;

			case DestroyNotify:
				/* Release resources for window which was is now unmapped and
				 * destroyed.
				 */
				XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
									"Window '%s' got DestroyNotify event from X so suspend and release resources",
									xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
				_xfdashboard_window_content_x11_release_resources(self);

				/* Remove style from unmapped and destroyed window */
				xfdashboard_stylable_remove_class(XFDASHBOARD_STYLABLE(self), "mapped");
				break;

			default:
				/* We do not handle this type of X event, drop through ... */
				break;
		}
	}

#ifdef HAVE_XDAMAGE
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
		XDamageSubtract(priv->display, damageEvent->damage, None, None);
	}
#endif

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
	if(priv->includeWindowFrame)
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
	windowIcon=wnck_window_get_icon(xfdashboard_window_tracker_window_x11_get_window(priv->window));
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

	/* Set up workaround mechanism for unmapped windows if wanted and needed */
	_xfdashboard_window_content_x11_setup_workaround(self);
}


/* IMPLEMENTATION: XfdashboardContent */

/* Get preferred size of content */
static gboolean _xfdashboard_window_content_x11_content_iface_get_preferred_size(XfdashboardContent *inContent,
																					gint inWidth,
																					gint inHeight,
																					gint *outPreferredWidth,
																					gint *outPreferredHeight)
{
	XfdashboardWindowContentX11				*self;
	XfdashboardWindowContentX11Private		*priv;
	gint									w, h;

	g_return_val_if_fail(XFDASHBOARD_IS_CONTENT(inContent), FALSE);

	self=XFDASHBOARD_WINDOW_CONTENT_X11(inContent);
	priv=self->priv;

	/* If we have a texture from window, return its size as it should reflect
	 * the size of window.
	 */
	if(priv->texture)
	{
		w=gdk_texture_get_width(priv->texture);
		h=gdk_texture_get_height(priv->texture);
	}
		/* Otherwise return size of fallback texture, if available */
		else if(priv->fallbackTexture)
		{
			w=gdk_texture_get_width(priv->fallbackTexture);
			h=gdk_texture_get_height(priv->fallbackTexture);
		}
		/* Otherwise and last but not least, just return the size of window */
		else
		{
			xfdashboard_window_tracker_window_get_geometry(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window),
															NULL,
															NULL,
															&w,
															&h);
		}

	/* Set result values */
	if(outPreferredWidth) *outPreferredWidth=w;
	if(outPreferredHeight) *outPreferredHeight=h;

	return(TRUE);
}

/* Draw content */
static void _xfdashboard_window_content_x11_content_iface_draw(XfdashboardContent *inContent,
																gint inWidth,
																gint inHeight,
																GtkSnapshot *inSnapshot)
{
	XfdashboardWindowContentX11				*self;
	XfdashboardWindowContentX11Private		*priv;

	g_return_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(inContent));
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

	/* If we get here, there is nothing we can draw and we do nothing */
}

/* Interface initialization
 * Set up default functions
 */
static void _xfdashboard_window_content_x11_content_iface_init(XfdashboardContentInterface *iface)
{
	iface->get_preferred_size=_xfdashboard_window_content_x11_content_iface_get_preferred_size;
	iface->draw=_xfdashboard_window_content_x11_content_iface_draw;
}


/* IMPLEMENTATION: Interface XfdashboardStylable */

/* Interface initialization
 * Set up default functions
 */
static void _xfdashboard_window_content_x11_stylable_iface_init(XfdashboardStylableInterface *iface)
{
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_window_content_x11_dispose(GObject *inObject)
{
	XfdashboardWindowContentX11				*self=XFDASHBOARD_WINDOW_CONTENT_X11(inObject);
	XfdashboardWindowContentX11Private		*priv=self->priv;
	GList									*iter;
	XfdashboardCore							*core;

	/* Remove this content from global cache first to prevent that this content
	 * is found in cache when a new content for this window is requested but we
	 * are disposing this content.
	 */
	iter=g_list_find(_xfdashboard_window_content_x11_cache, self);
	if(iter)
	{
		_xfdashboard_window_content_x11_cache=g_list_delete_link(_xfdashboard_window_content_x11_cache, iter);
	}

	/* Dispose allocated resources */
	_xfdashboard_window_content_x11_remove_x_filter(priv->window, _xfdashboard_window_content_x11_on_x_event, self);

	if(priv->settings)
	{
		g_object_unref(priv->settings);
		priv->settings=NULL;
	}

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

#ifdef HAVE_XDAMAGE
	if(priv->damage!=None)
	{
		XDamageDestroy(priv->display, priv->damage);
		priv->damage=None;
	}
#endif

#ifdef HAVE_XCOMPOSITE
	if(priv->pixmap!=None)
	{
		XFreePixmap(priv->display, priv->pixmap);
		priv->pixmap=None;
	}

	if(priv->isRedirectedWindow)
	{
		XCompositeUnredirectWindow(priv->display, priv->xWindowID, CompositeRedirectAutomatic);
		priv->isRedirectedWindow=FALSE;
	}
#endif

#ifdef HAVE_XSHM
	if(priv->shmInfo.shmid!=-1)
	{
		XShmDetach(priv->display, &priv->shmInfo);
		shmdt(priv->shmInfo.shmaddr);
		shmctl(priv->shmInfo.shmid, IPC_RMID, 0);

		priv->shmVisual=NULL;
		priv->shmDepth=0;

		priv->shmInfo.shmid=-1;
	}
#endif

	if(priv->image)
	{
		XDestroyImage(priv->image);
		priv->image=NULL;
	}

	if(priv->xWindowID!=None)
	{
		/* X resources like IDs cannot be freed. Just set to None */
		priv->xWindowID=None;
	}

	if(priv->workaroundCoreShutdownSignalID)
	{
		core=xfdashboard_core_get_default();
		g_signal_handler_disconnect(core, priv->workaroundCoreShutdownSignalID);
		priv->workaroundCoreShutdownSignalID=0;
	}

	if(priv->window)
	{
		/* At first diconnect any signal handler from window */
		if(priv->workaroundStateSignalID)
		{
			g_signal_handler_disconnect(priv->window, priv->workaroundStateSignalID);
			priv->workaroundStateSignalID=0;
		}

		if(priv->workaroundClosedSignalID)
		{
			g_signal_handler_disconnect(priv->window, priv->workaroundClosedSignalID);
			priv->workaroundClosedSignalID=0;
		}

		/* We are disposing this window content and if any workaround mode is
		 * active, we should restore the window's state here, i.e. minizing.
		 */
		if(priv->workaroundMode!=XFDASHBOARD_WINDOW_CONTENT_X11_WORKAROUND_MODE_NONE &&
			priv->workaroundMode!=XFDASHBOARD_WINDOW_CONTENT_X11_WORKAROUND_MODE_DONE)
		{
			/* Minimize window again, restore window state and ensure it is on
			 * it origin workspace again */
			xfdashboard_window_tracker_window_set_state(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window), priv->workaroundOriginState);

			if(priv->workaroundOriginWorkspace)
			{
				xfdashboard_window_tracker_window_move_to_workspace(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window), priv->workaroundOriginWorkspace);
				priv->workaroundOriginWorkspace=NULL;
			}

			xfdashboard_window_tracker_window_hide(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window));
		}

		/* Window tracker resources should never be freed. Just set to NULL */
		priv->window=NULL;
	}

	if(priv->display)
	{
		/* Unset GdkDisplay */
		priv->gdkDisplay=NULL;

		/* Unset connection to display */
		priv->display=NULL;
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

		case PROP_INCLUDE_WINDOW_FRAME:
			xfdashboard_window_content_x11_set_include_window_frame(self, g_value_get_boolean(inValue));
			break;

		/* Overriden properties of interface: XfdashboardStylable */
		case PROP_STYLE_CLASSES:
			xfdashboard_stylable_set_classes(XFDASHBOARD_STYLABLE(self), g_value_get_string(inValue));
			break;

		case PROP_STYLE_PSEUDO_CLASSES:
			xfdashboard_stylable_set_pseudo_classes(XFDASHBOARD_STYLABLE(self), g_value_get_string(inValue));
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

		case PROP_INCLUDE_WINDOW_FRAME:
			g_value_set_boolean(outValue, priv->includeWindowFrame);
			break;

		/* Overriden properties of interface: XfdashboardStylable */
		case PROP_STYLE_CLASSES:
			g_value_set_string(outValue, xfdashboard_stylable_get_classes(XFDASHBOARD_STYLABLE(inObject)));
			break;

		case PROP_STYLE_PSEUDO_CLASSES:
			g_value_set_string(outValue, xfdashboard_stylable_get_pseudo_classes(XFDASHBOARD_STYLABLE(inObject)));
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
	XfdashboardStylableInterface	*stylableIface;

	/* Get interface class of XfdashboardStylable */
	stylableIface=g_type_default_interface_ref(XFDASHBOARD_TYPE_STYLABLE);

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

	/**
	 * XfdashboardWindowContentX11:include-window-frame:
	 *
	 * A flag indicating if the window content should include the window's frame
	 * (if set to %TRUE) or should show just the window content (if set to
	 * %FALSE).
	 */
	XfdashboardWindowContentX11Properties[PROP_INCLUDE_WINDOW_FRAME]=
		g_param_spec_boolean("include-window-frame",
								"Include window frame",
								"Whether the window frame should be included",
								FALSE,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardWindowContentX11:style-classes:
	 *
	 * A string containing the CSS classes set at this actor. If this actor has
	 * multiple classes set, each class is seperated with a dot. Only the first
	 * class is not prefixed by a dot.
	 */
	XfdashboardWindowContentX11Properties[PROP_STYLE_CLASSES]=
		g_param_spec_override("style-classes",
								g_object_interface_find_property(stylableIface, "style-classes"));

	/**
	 * XfdashboardWindowContentX11:style-pseudo-classes:
	 *
	 * A string containing the CSS pseudo classes set at this actor. If this
	 * actor has multiple pseudo classes set, each pseudo class is seperated
	 * with a colon. Only the first pseudo class is not prefixed by a colon.
	 */
	XfdashboardWindowContentX11Properties[PROP_STYLE_PSEUDO_CLASSES]=
		g_param_spec_override("style-pseudo-classes",
								g_object_interface_find_property(stylableIface, "style-pseudo-classes"));

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardWindowContentX11Properties);

	/* Define stylable properties */
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardWindowContentX11Properties[PROP_INCLUDE_WINDOW_FRAME]);

	/* Release allocated resources */
	g_type_default_interface_unref(stylableIface);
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
	priv->gdkDisplay=gdk_display_get_default();
	priv->display=gdk_x11_display_get_xdisplay(priv->gdkDisplay);
	priv->window=NULL;
	priv->isMapped=FALSE;
	priv->includeWindowFrame=FALSE;
	priv->xWindowID=None;
	priv->image=NULL;
#ifdef HAVE_XCOMPOSITE
	priv->isRedirectedWindow=FALSE;
	priv->pixmap=None;
#endif
#ifdef HAVE_XDAMAGE
	priv->damage=None;
#endif
#ifdef HAVE_XSHM
	priv->shmInfo.shmid=-1;
#endif
	priv->builder=NULL;
	priv->texture=NULL;
	priv->fallbackTexture=NULL;
	priv->settings=g_object_ref(xfdashboard_core_get_settings());
	priv->workaroundMode=XFDASHBOARD_WINDOW_CONTENT_X11_WORKAROUND_MODE_NONE;
	priv->workaroundOriginWorkspace=NULL;
	priv->workaroundStateSignalID=0;
	priv->workaroundClosedSignalID=0;
	priv->workaroundCoreShutdownSignalID=0;

	/* Check X extensions (will only be done once) */
	g_once(&checkExtensions, _xfdashboard_window_content_x11_check_extension, self);

	/* Add this window to global cache */
	_xfdashboard_window_content_x11_cache=g_list_prepend(_xfdashboard_window_content_x11_cache, self);

	/* Style content */
	xfdashboard_stylable_invalidate(XFDASHBOARD_STYLABLE(self));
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

/**
 * xfdashboard_window_content_x11_get_include_window_frame:
 * @self: A #XfdashboardWindowContentX11
 *
 * Checks if the window frame of window at @self should be included or not.
 *
 * Returns: %TRUE if the window frame should be included or %FALSE if not.
 */
gboolean xfdashboard_window_content_x11_get_include_window_frame(XfdashboardWindowContentX11 *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(self), TRUE);

	return(self->priv->includeWindowFrame);
}

/**
 * xfdashboard_window_content_x11_set_include_window_frame:
 * @self: A #XfdashboardWindowContentX11
 * @inIncludeFrame: %TRUE to include window frame or %FALSE
 *
 * Sets wether the window frame of window at @self should be included or not.
 * To include the window frame, %TRUE must be passed at @inIncludeFrame. To
 * display the window content without its window frame, pass %FALSE at
 * @inIncludeFrame.
 */
void xfdashboard_window_content_x11_set_include_window_frame(XfdashboardWindowContentX11 *self, gboolean inIncludeFrame)
{
	XfdashboardWindowContentX11Private		*priv;
	XfdashboardWindowTrackerWindowX11		*window;

	g_return_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(self));

	priv=self->priv;

	/* Set value if changed */
	if(priv->includeWindowFrame!=inIncludeFrame)
	{
		/* Set value */
		priv->includeWindowFrame=inIncludeFrame;

		/* Re-setup X window to include or exclude window frame, i.e. release
		 * resources, determine new X window ID and re-acquire resources.
		 */
		if(priv->window)
		{
			/* Release acquired resources */
			_xfdashboard_window_content_x11_release_resources(self);

			/* Get new X window depending on if to include or exclude window
			 * frame.
			 */
			priv->xWindowID=None;

			if(priv->includeWindowFrame)
			{
				priv->xWindowID=_xfdashboard_window_content_x11_get_window_frame_xid(self, priv->window);
			}

			if(!priv->xWindowID)
			{
				priv->xWindowID=xfdashboard_window_tracker_window_x11_get_xid(priv->window);
			}

			/* Re-acquire resources to update texture for window */
			_xfdashboard_window_content_x11_acquire_resources(self);
		}

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardWindowContentX11Properties[PROP_INCLUDE_WINDOW_FRAME]);
	}
}
