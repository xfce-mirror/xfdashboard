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

// TODO: #ifdef HAVE_XCOMPOSITE
// TODO: #include <X11/extensions/Xcomposite.h>
// TODO: #endif
// TODO: #ifdef HAVE_XDAMAGE
// TODO: #include <X11/extensions/Xdamage.h>
// TODO: #endif
// TODO: #include <gdk/x11/gdkx.h>
// TODO: #include <cairo/cairo-xlib.h>
// TODO: #ifdef HAVE_GLX
// TODO: #if defined(HAVE_GL_GLX_H)
// TODO: #include <GL/glx.h>
// TODO: #elif defined(HAVE_OPENGL_GLX_H)
// TODO: #include <OpenGL/glx.h>
// TODO: #endif
// TODO: #endif


// TODO: #include <libxfdashboard/x11/window-tracker-x11.h>
#include <libxfdashboard/core.h>
#include <libxfdashboard/window-content.h>
#include <libxfdashboard/debug.h>


/* Definitions */
// TODO: typedef enum /*< skip,prefix=XFDASHBOARD_WINDOW_CONTENT_X11_WORKAROUND_MODE >*/
// TODO: {
	// TODO: XFDASHBOARD_WINDOW_CONTENT_X11_WORKAROUND_MODE_NONE=0,
	// TODO: XFDASHBOARD_WINDOW_CONTENT_X11_WORKAROUND_MODE_UNMINIMIZING,
	// TODO: XFDASHBOARD_WINDOW_CONTENT_X11_WORKAROUND_MODE_REMINIMIZING,
	// TODO: XFDASHBOARD_WINDOW_CONTENT_X11_WORKAROUND_MODE_DONE
// TODO: } XfdashboardWindowContentX11WorkaroundMode;


/* Forward declaration */
static void _xfdashboard_window_content_x11_release_signals(void);
// TODO: static void _xfdashboard_window_content_x11_suspend(XfdashboardWindowContentX11 *self);
// TODO: static void _xfdashboard_window_content_x11_resume(XfdashboardWindowContentX11 *self);


/* Define this class in GObject system */
static void _xfdashboard_window_content_xfdashboard_content_iface_init(XfdashboardContentInterface *iface);

struct _XfdashboardWindowContentX11Private
{
	/* Properties related */
	XfdashboardWindowTrackerWindowX11			*window;
	// TODO: gboolean									isMapped;
	// TODO: gboolean									includeWindowFrame;

	// TODO: /* Instance related */
	// TODO: GList										*attachedWidgets;

	// TODO: Window										xWindowID;

	// TODO: XfdashboardWindowTracker					*windowTracker;
	// TODO: XfdashboardWindowContentX11WorkaroundMode	workaroundMode;
	// TODO: guint										workaroundStateSignalID;

	// TODO: gboolean									suspendAfterResumeOnIdle;

	guint										windowClosedSignalID;

	GdkTexture									*surfaceFallback;

	// TODO: Pixmap										pixmap;
	// TODO: gboolean									redirectedWindow;
	// TODO: cairo_surface_t								*surfaceX11;
	// TODO: gboolean									isDirtyX11;

// TODO: #ifdef HAVE_XDAMAGE
	// TODO: Damage										damage;
// TODO: #endif

// TODO: #ifdef HAVE_GLX
	// TODO: guint										surfaceGLTextureID;
	// TODO: GLXPixmap									pixmapGLX;
	// TODO: gboolean									isDirtyGLX;
	// TODO: gboolean									invertedY;
// TODO: #endif

	// TODO: XfdashboardSettings							*settings;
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
	PROP_INCLUDE_WINDOW_FRAME,

	PROP_LAST
};

static GParamSpec* XfdashboardWindowContentX11Properties[PROP_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */
// TODO: #define COMPOSITE_VERSION_MIN_MAJOR		0
// TODO: #define COMPOSITE_VERSION_MIN_MINOR		2

// TODO: static gboolean									_xfdashboard_window_content_x11_have_composite_extension=FALSE;
// TODO: static gboolean									_xfdashboard_window_content_x11_have_damage_extension=FALSE;
// TODO: static int										_xfdashboard_window_content_x11_damage_event_base=0;
// TODO: #ifdef HAVE_GLX
// TODO: static PFNGLXBINDTEXIMAGEEXTPROC				glXBindTexImageEXT=NULL;
// TODO: static PFNGLXRELEASETEXIMAGEEXTPROC				glXReleaseTexImageEXT=NULL;
// TODO: #endif

// TODO: static GList*									_xfdashboard_window_content_x11_resume_idle_queue=NULL;
// TODO: static guint									_xfdashboard_window_content_x11_resume_idle_id=0;
// TODO: static guint									_xfdashboard_window_content_x11_resume_shutdown_signal_id=0;

// TODO: struct _XfdashboardWindowContentX11AttachedWidget
// TODO: {
	// TODO: gint			refCount;
	// TODO: GtkWidget		*widget;
	// TODO: GdkGLContext	*glContext;
// TODO: };
// TODO: typedef struct _XfdashboardWindowContentX11AttachedWidget		XfdashboardWindowContentX11AttachedWidget;

/* The global cache for window contents */
static GList*	_xfdashboard_window_content_x11_cache=NULL;

/* The core 'suspend' signal handler ID to suspend updates of window contents */
static guint _xfdashboard_window_content_x11_core_suspend_signal_id=0;

/* The core 'resume' signal handler ID to resume updates of window contents */
static guint _xfdashboard_window_content_x11_core_resume_signal_id=0;

/* The core 'shutdown' signal handler ID to clean up cache, etc. */
static guint _xfdashboard_window_content_x11_core_shutdown_signal_id=0;

/* The propery changed signal handler ID of window creation priority */
static guint _xfdashboard_window_content_x11_settings_priority_notify_id=0;

/* The current window creation priority */
static gint										_xfdashboard_window_content_x11_window_creation_priority=-1;

/* A map to convert a string to the appropiate window creation priority */
struct _XfdashboardWindowContentX11PriorityMap
{
	const gchar		*name;
	gint			priority;
};
typedef struct _XfdashboardWindowContentX11PriorityMap		XfdashboardWindowContentX11PriorityMap;

static XfdashboardWindowContentX11PriorityMap	_xfdashboard_window_content_x11_window_creation_priority_map[]=
												{
													{ "immediate", -1 }, /* First entry is default value */
													{ "high", G_PRIORITY_HIGH_IDLE },
													{ "normal", G_PRIORITY_DEFAULT_IDLE },
													{ "low", G_PRIORITY_LOW },
													{ NULL, 0 },
												};

/*----------------------------------------------------------------------------*/
// TODO: typedef gboolean (*WnckFilterFunc)(const XEvent *inXEevent,
                                    // TODO: gpointer  inUserData);
           
// TODO: typedef struct
// TODO: {
  // TODO: gboolean        hasWindowSet;
  // TODO: GdkX11Surface   *window;
  // TODO: GdkX11Surface   *originWindow;
  // TODO: WnckFilterFunc  filter;
  // TODO: gpointer        userData;
// TODO: } WnckFilterCallback;

// TODO: static gboolean _wnck_gdk_window_filter_signal_handler(WnckHandle *self,
                                                        // TODO: const XEvent *inXEvent,
                                                        // TODO: gpointer inUserData)
// TODO: {
  // TODO: GList               *iter;
  // TODO: WnckFilterCallback  *callback;
  // TODO: gboolean            result;

  // TODO: g_return_val_if_fail(WNCK_IS_HANDLE(self), GDK_EVENT_PROPAGATE);

  // TODO: /* Iterate through list of callbacks and call each one until end of list is
   // TODO: * reached or stop at first one returning GDK_EVENT_STOP.
   // TODO: */
  // TODO: for(iter=self->filter_callbacks; iter; iter=g_list_next(iter))
  // TODO: {
    // TODO: /* Get callback entry */
    // TODO: callback=(WnckFilterCallback*)(iter->data);
    // TODO: if(!callback) continue;

    // TODO: /* Skip callback entry if it does not match window */
    // TODO: if(callback->hasWindowSet &&
        // TODO: callback->window &&
        // TODO: gdk_x11_surface_get_xid(callback->window)!=inXEvent->xany.window)
    // TODO: {
      // TODO: continue;
    // TODO: }
    
    // TODO: /* Call filter function */
    // TODO: result=callback->filter(inXEvent, callback->userData);
    // TODO: if(result==GDK_EVENT_STOP) return(GDK_EVENT_STOP);
  // TODO: }

  // TODO: /* If we get here, all callbacks have been called and no one stopped event */
  // TODO: return(GDK_EVENT_PROPAGATE);
// TODO: }

// TODO: /* Add a X11 (window) event filter handler */
// TODO: static void _wnck_gdk_window_add_filter(WnckHandle *self,
                                        // TODO: GdkX11Surface  *inWindow,
                                        // TODO: WnckFilterFunc inFilterFunction,
                                        // TODO: gpointer inUserData)
// TODO: {
  // TODO: GdkDisplay          *display;
  // TODO: WnckFilterCallback  *callback;

  // TODO: g_return_if_fail(WNCK_IS_HANDLE(self));
  // TODO: g_return_if_fail(!inWindow || GDK_IS_X11_SURFACE(inWindow));
  // TODO: g_return_if_fail(inFilterFunction);

  // TODO: /* Get display */
  // TODO: display=gdk_display_get_default();
  // TODO: if(!GDK_IS_X11_DISPLAY(display))
  // TODO: {
    // TODO: g_warning("libwnck is designed to work in X11 only, no valid display found");
    // TODO: return;
  // TODO: }

  // TODO: /* Register filter callback function */
  // TODO: callback=g_new0(WnckFilterCallback, 1);
  // TODO: callback->hasWindowSet=(inWindow ? TRUE : FALSE);
  // TODO: callback->window=inWindow;
  // TODO: callback->originWindow=inWindow;
  // TODO: callback->filter=inFilterFunction;
  // TODO: callback->userData=inUserData;
  // TODO: self->filter_callbacks=g_list_append(self->filter_callbacks, callback);

  // TODO: /* Take a weak reference on window if a window was provided */
  // TODO: if(callback->hasWindowSet && callback->window)
  // TODO: {
    // TODO: g_object_add_weak_pointer(G_OBJECT(callback->window), (gpointer*)(&callback->window));
  // TODO: }

  // TODO: /* Connect to "xevent" signal if not connected */
  // TODO: if(!self->filter_signal_id)
  // TODO: {
    // TODO: self->filter_signal_id=g_signal_connect_swapped(display,
                                                    // TODO: "xevent",
                                                    // TODO: G_CALLBACK(_wnck_gdk_window_filter_signal_handler),
                                                    // TODO: self);
  // TODO: }
// TODO: }

// TODO: /* Remove a X11 (window) event filter handler */
// TODO: static void _wnck_gdk_window_remove_filter(WnckHandle *self,
                                            // TODO: GdkX11Surface* inWindow,
                                            // TODO: WnckFilterFunc inFilterFunction,
                                            // TODO: gpointer inUserData)
// TODO: {
  // TODO: GdkDisplay          *display;
  // TODO: GList               *iter;
  // TODO: WnckFilterCallback  *callback;

  // TODO: g_return_if_fail(WNCK_IS_HANDLE(self));
  // TODO: g_return_if_fail(!inWindow || GDK_IS_X11_SURFACE(inWindow));
  // TODO: g_return_if_fail(inFilterFunction);

  // TODO: callback=NULL;

  // TODO: /* Get display */
  // TODO: display=gdk_display_get_default();
  // TODO: if(!GDK_IS_X11_DISPLAY(display))
  // TODO: {
    // TODO: g_warning("libwnck is designed to work in X11 only, no valid display found");
    // TODO: return;
  // TODO: }

  // TODO: /* Lookup callback for filter callback function to remove and free found
   // TODO: * callback entry and remove it from list.
   // TODO: */
  // TODO: for(iter=self->filter_callbacks; iter; iter=g_list_next(iter))
  // TODO: {
    // TODO: /* Get callback entry */
    // TODO: callback=(WnckFilterCallback*)(iter->data);
    // TODO: if(!callback) continue;

    // TODO: /* Check if currently iterated callback entry matches the one to lookup.
     // TODO: * If it matches, free callback entry and stop iteration.
     // TODO: */
    // TODO: if(callback->originWindow==inWindow &&
        // TODO: callback->filter==inFilterFunction &&
        // TODO: callback->userData==inUserData)
    // TODO: {
      // TODO: /* Release weak reference taken on window if a window was provided and
       // TODO: * still available.
       // TODO: */
      // TODO: if(callback->hasWindowSet && callback->window)
      // TODO: {
        // TODO: g_object_remove_weak_pointer(G_OBJECT(callback->window), (gpointer*)(&callback->window));
      // TODO: }

      // TODO: /* Free callback entry */
      // TODO: g_free(callback);

      // TODO: /* Remove freed callback entry from list */
      // TODO: self->filter_callbacks=g_list_delete_link(self->filter_callbacks, iter);

      // TODO: /* Stop iteration */
      // TODO: break;
    // TODO: }
  // TODO: }

  // TODO: /* Disconnect from "xevent" signal if no callback is registered anymore */
  // TODO: if(self->filter_callbacks==NULL && self->filter_signal_id)
  // TODO: {
    // TODO: g_signal_handler_disconnect(display, self->filter_signal_id);
    // TODO: self->filter_signal_id=0;
  // TODO: }
// TODO: }


// TODO: /* Find widget data entry for requested widget */
// TODO: static XfdashboardWindowContentX11AttachedWidget* _xfdashboard_window_content_x11_find_attached_widget(XfdashboardWindowContentX11 *self,
																								// TODO: GtkWidget *inWidget)
// TODO: {
	// TODO: XfdashboardWindowContentX11Private			*priv;
	// TODO: GList										*iter;
	// TODO: XfdashboardWindowContentX11AttachedWidget	*entry;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(self), NULL);
	// TODO: g_return_val_if_fail(GTK_IS_WIDGET(inWidget), NULL);

	// TODO: priv=self->priv;

	// TODO: /* Iterate through list of widget data matching requested widget and return
	 // TODO: * the entry matching the requested widget.
	 // TODO: */
	// TODO: for(iter=priv->attachedWidgets; iter; iter=g_list_next(iter))
	// TODO: {
		// TODO: /* Get currently iterated widget data */
		// TODO: entry=(XfdashboardWindowContentX11AttachedWidget*)iter->data;
		// TODO: if(!entry) continue;

		// TODO: /* Check if currently iterated widget data matches the widget to lookup
		 // TODO: * and if it matches, return it.
		 // TODO: */
		// TODO: if(entry->widget==inWidget) return(entry);
	// TODO: }

	// TODO: /* If we get here, no entry for widget found and we return NULL */
	// TODO: return(NULL);
// TODO: }

// TODO: /* Create a new widget data entry for widget or increase the reference counter
 // TODO: * of its entry.
 // TODO: */
// TODO: static XfdashboardWindowContentX11AttachedWidget* _xfdashboard_window_content_x11_attached_widget_ref(XfdashboardWindowContentX11 *self,
																								// TODO: GtkWidget *inWidget)
// TODO: {
	// TODO: XfdashboardWindowContentX11Private			*priv;
	// TODO: XfdashboardWindowContentX11AttachedWidget	*entry;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(self), NULL);
	// TODO: g_return_val_if_fail(GTK_IS_WIDGET(inWidget), NULL);

	// TODO: priv=self->priv;

	// TODO: /* Lookup widget data matching requested widget and if found, increase its
	 // TODO: * reference counter and return found entry.
	 // TODO: */
	// TODO: entry=_xfdashboard_window_content_x11_find_attached_widget(self, inWidget);
	// TODO: if(entry)
	// TODO: {
		// TODO: /* Found entry for widget, so increase reference counter and return */
		// TODO: entry->refCount++;
		// TODO: return(entry);
	// TODO: }

	// TODO: /* No entry for widget found, so create new entry */
	// TODO: entry=g_new0(XfdashboardWindowContentX11AttachedWidget, 1);
	// TODO: entry->refCount=1;
	// TODO: entry->widget=inWidget;
	// TODO: entry->glContext=NULL;

	// TODO: /* Add new entry to list */
	// TODO: priv->attachedWidgets=g_list_prepend(priv->attachedWidgets, entry);

	// TODO: /* Return newly created entry */
	// TODO: return(entry);
// TODO: }

// TODO: /* Decrease reference counter of widget data entry and destroy entry if
 // TODO: * reference counter drops to zero.
 // TODO: */
// TODO: static void _xfdashboard_window_content_x11_attached_widget_unref(XfdashboardWindowContentX11 *self,
																// TODO: GtkWidget *inWidget)
// TODO: {
	// TODO: XfdashboardWindowContentX11Private			*priv;
	// TODO: GList										*iter;
	// TODO: XfdashboardWindowContentX11AttachedWidget	*entry;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(self));
	// TODO: g_return_if_fail(GTK_IS_WIDGET(inWidget));

	// TODO: priv=self->priv;

	// TODO: /* Iterate through list of widget data matching requested widget and return
	 // TODO: * the entry matching the requested widget.
	 // TODO: */
	// TODO: for(iter=priv->attachedWidgets; iter; iter=g_list_next(iter))
	// TODO: {
		// TODO: /* Get currently iterated widget data */
		// TODO: entry=(XfdashboardWindowContentX11AttachedWidget*)iter->data;
		// TODO: if(!entry) continue;

		// TODO: /* Check if currently iterated widget data matches the widget to lookup */
		// TODO: if(entry->widget==inWidget)
		// TODO: {
			// TODO: /* Found entry for widget, so decrease reference counter. Return
			 // TODO: * from here immediately if counter is still above zero.
			 // TODO: */
			// TODO: entry->refCount--;
			// TODO: if(entry->refCount>0) return;

			// TODO: /* Reference counter drops to zero, so destroy entry */
			// TODO: if(entry->glContext) g_object_unref(entry->glContext);
			// TODO: g_free(entry);

			// TODO: /* Remove from list */
			// TODO: priv->attachedWidgets=g_list_delete_link(priv->attachedWidgets, iter);

			// TODO: /* Done, so return from here */
			// TODO: return;
		// TODO: }
	// TODO: }
// TODO: }

// TODO: /* Check extension and set up basics */
// TODO: static gpointer _xfdashboard_window_content_x11_check_extension(gpointer inObject)
// TODO: {
	// TODO: GdkDisplay		*gdkDisplay;
	// TODO: Display			*display;
// TODO: #ifdef HAVE_XDAMAGE
	// TODO: int				damageError=0;
// TODO: #endif
// TODO: #ifdef HAVE_XCOMPOSITE
	// TODO: int				compositeEventBase=0;
	// TODO: int				compositeError=0;
	// TODO: int				compositeMajor, compositeMinor;
// TODO: #endif
// TODO: #ifdef HAVE_GLX
	// TODO: const gchar		*glxExtensions;
// TODO: #endif

	// TODO: /* Get display */
	// TODO: gdkDisplay=gdk_display_get_default();
	// TODO: display=GDK_DISPLAY_XDISPLAY(gdkDisplay);
	// TODO: if(G_UNLIKELY(display==None))
	// TODO: {
		// TODO: g_critical("No default X11 display found to check X extensions");
	// TODO: }

	// TODO: /* Check for composite extenstion */
	// TODO: _xfdashboard_window_content_x11_have_composite_extension=FALSE;
// TODO: #ifdef HAVE_XCOMPOSITE
	// TODO: if(G_LIKELY(display!=None) &&
		// TODO: XCompositeQueryExtension(display, &compositeEventBase, &compositeError))
	// TODO: {
		// TODO: compositeMajor=compositeMinor=0;
		// TODO: if(XCompositeQueryVersion(display, &compositeMajor, &compositeMinor))
		// TODO: {
			// TODO: if(compositeMajor>=COMPOSITE_VERSION_MIN_MAJOR && compositeMinor>=COMPOSITE_VERSION_MIN_MINOR)
			// TODO: {
				// TODO: _xfdashboard_window_content_x11_have_composite_extension=TRUE;
				// TODO: XFDASHBOARD_DEBUG(inObject, MISC, "X composite extension version %d.%d found", compositeMajor, compositeMinor);
			// TODO: }
				// TODO: else
				// TODO: {
					// TODO: g_warning("Need at least version %d.%d of composite extension but found %d.%d - using only fallback images",
								// TODO: COMPOSITE_VERSION_MIN_MAJOR, COMPOSITE_VERSION_MIN_MINOR, compositeMajor, compositeMinor);
				// TODO: }
		// TODO: }
			// TODO: else g_warning("Query for X composite extension failed - using only fallback imagess");
	// TODO: }
		// TODO: else g_warning("X does not support composite extension - using only fallback images");
// TODO: #else
	// TODO: g_warning("No support for X composite extension was compiled-in - using only fallback images");
// TODO: #endif

	// TODO: /* Get base of damage event in X */
	// TODO: _xfdashboard_window_content_x11_have_damage_extension=FALSE;
	// TODO: _xfdashboard_window_content_x11_damage_event_base=0;

// TODO: #ifdef HAVE_XDAMAGE
	// TODO: if(G_LIKELY(display!=None) &&
		// TODO: XDamageQueryExtension(display, &_xfdashboard_window_content_x11_damage_event_base, &damageError))
	// TODO: {
		// TODO: _xfdashboard_window_content_x11_have_damage_extension=TRUE;
		// TODO: XFDASHBOARD_DEBUG(inObject, MISC, "X damage extension found");
	// TODO: }
		// TODO: else
		// TODO: {
			// TODO: g_warning("Query for X damage extension resulted in error code %d - using only still images of windows",
						// TODO: damageError);
		// TODO: }
// TODO: #else
	// TODO: g_warning("No support for X damage extension was compiled-in - using only still images of window");
// TODO: #endif

	// TODO: /* Get GLX functions needed to draw content with OpenGL */
// TODO: #ifdef HAVE_GLX
	// TODO: glxExtensions=glXQueryExtensionsString(display, 0);
	// TODO: if(strstr(glxExtensions, "GLX_EXT_texture_from_pixmap"))
	// TODO: {
		// TODO: glXBindTexImageEXT=(PFNGLXBINDTEXIMAGEEXTPROC)glXGetProcAddress((const GLubyte *)"glXBindTexImageEXT");
		// TODO: glXReleaseTexImageEXT=(PFNGLXRELEASETEXIMAGEEXTPROC)glXGetProcAddress((const GLubyte *)"glXReleaseTexImageEXT");

		// TODO: if(!glXBindTexImageEXT ||
			// TODO: !glXReleaseTexImageEXT)
		// TODO: {
			// TODO: /* Show warning */
			// TODO: if(!glXBindTexImageEXT)
			// TODO: {
				// TODO: g_warning("Cannot provide drawing with method 'OpenGL' because of missing function 'glXBindTexImageEXT'");
			// TODO: }

			// TODO: if(!glXReleaseTexImageEXT)
			// TODO: {
				// TODO: g_warning("Cannot provide drawing with method 'OpenGL' because of missing function 'glXReleaseTexImageEXT'");
			// TODO: }

			// TODO: /* Reset function pointers */
			// TODO: glXBindTexImageEXT=NULL;
			// TODO: glXReleaseTexImageEXT=NULL;
		// TODO: }
			// TODO: else
			// TODO: {
				// TODO: XFDASHBOARD_DEBUG(inObject, MISC, "Can support drawing with method 'OpenGL'");
			// TODO: }
	// TODO: }
		// TODO: else
		// TODO: {
			// TODO: g_warning("Cannot provide drawing with 'OpenGL' method because of missing 'GLX_EXT_texture_from_pixmap' extension");
		// TODO: }
// TODO: #else
	// TODO: g_warning("No support for GLX was compiled-in - using fallback method 'cairo'");
// TODO: #endif

	// TODO: return(GINT_TO_POINTER(TRUE));
// TODO: }

// TODO: /* Resume to handle live window updates */
// TODO: static gboolean _xfdashboard_window_content_x11_resume_on_idle(gpointer inUserData)
// TODO: {
	// TODO: XfdashboardWindowContentX11				*self;
	// TODO: XfdashboardWindowContentX11Private		*priv;
	// TODO: GList									*queueEntry;
	// TODO: gboolean								doContinueSource;

	// TODO: /* Get window content object from first entry in queue and remove it from queue */
	// TODO: queueEntry=g_list_first(_xfdashboard_window_content_x11_resume_idle_queue);
	// TODO: if(!queueEntry)
	// TODO: {
		// TODO: g_warning("Resume handler called for empty queue.");

		// TODO: /* Queue must be empty but ensure it will */
		// TODO: if(_xfdashboard_window_content_x11_resume_idle_queue)
		// TODO: {
			// TODO: XFDASHBOARD_DEBUG(NULL, WINDOWS, "Ensuring that window content resume queue is empty");
			// TODO: g_list_free(_xfdashboard_window_content_x11_resume_idle_queue);
			// TODO: _xfdashboard_window_content_x11_resume_idle_queue=NULL;
		// TODO: }

		// TODO: /* Queue must be empty so remove idle source */
		// TODO: _xfdashboard_window_content_x11_resume_idle_id=0;
		// TODO: return(G_SOURCE_REMOVE);
	// TODO: }

	// TODO: self=XFDASHBOARD_WINDOW_CONTENT_X11(queueEntry->data);
	// TODO: priv=self->priv;
	// TODO: XFDASHBOARD_DEBUG(self, WINDOWS,
						// TODO: "Entering idle source with ID %u for window resume of '%s'",
						// TODO: _xfdashboard_window_content_x11_resume_idle_id,
						// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));

	// TODO: XFDASHBOARD_DEBUG(self, WINDOWS,
						// TODO: "Removing queued entry %p for window resume of '%s'",
						// TODO: queueEntry,
						// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
	// TODO: _xfdashboard_window_content_x11_resume_idle_queue=g_list_delete_link(_xfdashboard_window_content_x11_resume_idle_queue, queueEntry);
	// TODO: if(_xfdashboard_window_content_x11_resume_idle_queue)
	// TODO: {
		// TODO: doContinueSource=G_SOURCE_CONTINUE;
	// TODO: }
		// TODO: else
		// TODO: {
			// TODO: XFDASHBOARD_DEBUG(self, WINDOWS,
								// TODO: "Resume idle source with ID %u will be remove because queue is empty",
								// TODO: _xfdashboard_window_content_x11_resume_idle_id);

			// TODO: doContinueSource=G_SOURCE_REMOVE;
			// TODO: _xfdashboard_window_content_x11_resume_idle_id=0;
		// TODO: }

	// TODO: /* Create resources for window and handle live updates */
	// TODO: _xfdashboard_window_content_x11_resume(self);

	// TODO: /* Check if window content should be suspended again after resume was done,
	 // TODO: * e.g. initial window content creation in suspended daemon mode.
	 // TODO: */
	// TODO: if(priv->suspendAfterResumeOnIdle)
	// TODO: {
		// TODO: _xfdashboard_window_content_x11_suspend(self);
		// TODO: priv->suspendAfterResumeOnIdle=FALSE;
	// TODO: }

	// TODO: XFDASHBOARD_DEBUG(self, WINDOWS,
						// TODO: "Resuming window content updates for window '%s'",
						// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
	// TODO: return(doContinueSource);
// TODO: }

// TODO: /* Remove all entries from resume queue and release all allocated resources */
// TODO: static void _xfdashboard_window_content_x11_destroy_resume_queue(void)
// TODO: {
	// TODO: XfdashboardCore							*core;
	// TODO: gint									queueSize;

	// TODO: /* Disconnect application "shutdown" signal handler */
	// TODO: if(_xfdashboard_window_content_x11_resume_shutdown_signal_id)
	// TODO: {
		// TODO: XFDASHBOARD_DEBUG(NULL, WINDOWS,
							// TODO: "Disconnecting shutdown signal handler %u because of resume queue destruction",
							// TODO: _xfdashboard_window_content_x11_resume_shutdown_signal_id);

		// TODO: core=xfdashboard_core_get_default();
		// TODO: g_signal_handler_disconnect(core, _xfdashboard_window_content_x11_resume_shutdown_signal_id);
		// TODO: _xfdashboard_window_content_x11_resume_shutdown_signal_id=0;
	// TODO: }

	// TODO: /* Remove idle source if available */
	// TODO: if(_xfdashboard_window_content_x11_resume_idle_id)
	// TODO: {
		// TODO: XFDASHBOARD_DEBUG(NULL, WINDOWS,
							// TODO: "Removing resume window content idle source with ID %u",
							// TODO: _xfdashboard_window_content_x11_resume_idle_id);

		// TODO: g_source_remove(_xfdashboard_window_content_x11_resume_idle_id);
		// TODO: _xfdashboard_window_content_x11_resume_idle_id=0;
	// TODO: }

	// TODO: /* Destroy resume-on-idle queue if available*/
	// TODO: if(_xfdashboard_window_content_x11_resume_idle_queue)
	// TODO: {
		// TODO: queueSize=g_list_length(_xfdashboard_window_content_x11_resume_idle_queue);
		// TODO: if(queueSize>0) g_warning("Destroying window content resume queue containing %d windows.", queueSize);
// TODO: #ifdef DEBUG
		// TODO: if(queueSize>0)
		// TODO: {
			// TODO: GList								*iter;
			// TODO: XfdashboardWindowContentX11			*content;
			// TODO: XfdashboardWindowTrackerWindow		*window;

			// TODO: for(iter=_xfdashboard_window_content_x11_resume_idle_queue; iter; iter=g_list_next(iter))
			// TODO: {
				// TODO: content=XFDASHBOARD_WINDOW_CONTENT_X11(iter->data);
				// TODO: window=xfdashboard_window_content_x11_get_window(content);
				// TODO: g_print("Window content in resume queue: Item %s@%p for window '%s'\n",
							// TODO: G_OBJECT_TYPE_NAME(content), content,
							// TODO: xfdashboard_window_tracker_window_get_name(window));
			// TODO: }
		// TODO: }
// TODO: #endif

		// TODO: XFDASHBOARD_DEBUG(NULL, WINDOWS, "Destroying window content resume queue");
		// TODO: g_list_free(_xfdashboard_window_content_x11_resume_idle_queue);
		// TODO: _xfdashboard_window_content_x11_resume_idle_queue=NULL;
	// TODO: }
// TODO: }

// TODO: /* Remove window content from resume on idle queue */
// TODO: static void _xfdashboard_window_content_x11_resume_on_idle_remove(XfdashboardWindowContentX11 *self)
// TODO: {
	// TODO: g_return_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(self));

	// TODO: /* Remove window content from queue */
	// TODO: if(_xfdashboard_window_content_x11_resume_idle_queue)
	// TODO: {
		// TODO: GList								*queueEntry;

		// TODO: /* Lookup window content in queue and remove it from queue. If queue is empty
		 // TODO: * after removal, remove idle source also.
		 // TODO: */
		// TODO: queueEntry=g_list_find(_xfdashboard_window_content_x11_resume_idle_queue, self);
		// TODO: if(queueEntry)
		// TODO: {
			// TODO: /* Remove window content from queue */
			// TODO: _xfdashboard_window_content_x11_resume_idle_queue=g_list_delete_link(_xfdashboard_window_content_x11_resume_idle_queue, queueEntry);
			// TODO: XFDASHBOARD_DEBUG(self, WINDOWS,
								// TODO: "Removed queue entry %p for window '%s' because of releasing resources",
								// TODO: queueEntry,
								// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(self->priv->window)));
		// TODO: }
	// TODO: }

	// TODO: /* If queue is empty remove idle source as well */
	// TODO: if(!_xfdashboard_window_content_x11_resume_idle_queue &&
		// TODO: _xfdashboard_window_content_x11_resume_idle_id)
	// TODO: {
		// TODO: XFDASHBOARD_DEBUG(self, WINDOWS,
							// TODO: "Removing idle source with ID %u because queue is empty",
							// TODO: _xfdashboard_window_content_x11_resume_idle_id);

		// TODO: g_source_remove(_xfdashboard_window_content_x11_resume_idle_id);
		// TODO: _xfdashboard_window_content_x11_resume_idle_id=0;
	// TODO: }
// TODO: }

// TODO: /* Add window content to resume on idle queue */
// TODO: static void _xfdashboard_window_content_x11_resume_on_idle_add(XfdashboardWindowContentX11 *self)
// TODO: {
	// TODO: g_return_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(self));

	// TODO: XFDASHBOARD_DEBUG(self, WINDOWS,
						// TODO: "Using resume on idle for window '%s'",
						// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(self->priv->window)));

	// TODO: /* Only add callback to resume window content if no one was added */
	// TODO: if(!g_list_find(_xfdashboard_window_content_x11_resume_idle_queue, self))
	// TODO: {
		// TODO: /* Queue window content for resume */
		// TODO: _xfdashboard_window_content_x11_resume_idle_queue=g_list_append(_xfdashboard_window_content_x11_resume_idle_queue, self);
		// TODO: XFDASHBOARD_DEBUG(self, WINDOWS,
							// TODO: "Queued window resume of '%s'",
							// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(self->priv->window)));
	// TODO: }

	// TODO: /* Create idle source for resuming queued window contents but with
	 // TODO: * high priority to get window content created as soon as possible.
	 // TODO: */
	// TODO: if(_xfdashboard_window_content_x11_resume_idle_queue &&
		// TODO: !_xfdashboard_window_content_x11_resume_idle_id)
	// TODO: {
		// TODO: _xfdashboard_window_content_x11_resume_idle_id=g_idle_add_full(_xfdashboard_window_content_x11_window_creation_priority,
																		// TODO: _xfdashboard_window_content_x11_resume_on_idle,
																		// TODO: NULL,
																		// TODO: NULL);
		// TODO: XFDASHBOARD_DEBUG(self, WINDOWS,
							// TODO: "Created idle source with ID %u with priority of %d because of new resume queue created for window resume of '%s'",
							// TODO: _xfdashboard_window_content_x11_resume_idle_id,
							// TODO: _xfdashboard_window_content_x11_window_creation_priority,
							// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(self->priv->window)));
	// TODO: }

	// TODO: /* Connect to "shutdown" signal of application to clean up resume queue */
	// TODO: if(!_xfdashboard_window_content_x11_resume_shutdown_signal_id)
	// TODO: {
		// TODO: XfdashboardCore					*core;

		// TODO: core=xfdashboard_core_get_default();
		// TODO: _xfdashboard_window_content_x11_resume_shutdown_signal_id=g_signal_connect(core,
																					// TODO: "shutdown",
																					// TODO: G_CALLBACK(_xfdashboard_window_content_x11_destroy_resume_queue),
																					// TODO: NULL);
		// TODO: XFDASHBOARD_DEBUG(self, WINDOWS,
							// TODO: "Connected to shutdown signal with handler ID %u for resume queue destruction",
							// TODO: _xfdashboard_window_content_x11_resume_shutdown_signal_id);
	// TODO: }
// TODO: }

/* Value for window creation priority in settings has changed */
static void _xfdashboard_window_content_x11_on_window_creation_priority_value_changed(XfdashboardSettings *inSettings,
																						const gchar *inProperty,
																						const GValue *inValue,
																						gpointer inUserData)
{
	const gchar									*priorityValue;
	XfdashboardWindowContentX11PriorityMap		*found;

	g_return_if_fail(g_strcmp0(inProperty, "window-content-creation-priority")==0);
	g_return_if_fail(inValue && G_VALUE_HOLDS_STRING(inValue));

	/* Determine priority from new value */
	priorityValue=g_value_get_string(inValue);
	found=_xfdashboard_window_content_x11_window_creation_priority_map;
	while(found->name && g_strcmp0(priorityValue, found->name)!=0) found++;

	/* Set default value if no match was found in priority map was found */
	if(!found || !found->name)
	{
		/* Default value is the first one in mapping */
		found=_xfdashboard_window_content_x11_window_creation_priority_map;

		g_warning("Unknown value '%s' for property '%s' - defaulting to '%s' with priority of %d",
					priorityValue,
					inProperty,
					found->name,
					found->priority);
	}

	/* Set priority */
	if(found)
	{
		_xfdashboard_window_content_x11_window_creation_priority=found->priority;
		XFDASHBOARD_DEBUG(NULL, WINDOWS,
							"Setting window creation priority to '%s' with priority of %d",
							found->name,
							found->priority);
	}
}

/* Core was suspended */
static void _xfdashboard_window_content_x11_on_core_suspended(XfdashboardCore *inCore, gpointer inUserData)
{
	XfdashboardWindowContentX11				*content;
	GList									*iter;

	g_return_if_fail(XFDASHBOARD_IS_CORE(inCore));

	/* Core was suspended, so iterate through global cache and suspend each
	 * window content.
	 */
	XFDASHBOARD_DEBUG(inCore, WINDOWS_DEEP_DEBUG,
						"Suspending and releasing resources for all %u windows in global cache",
						g_list_length(_xfdashboard_window_content_x11_cache));

	for(iter=_xfdashboard_window_content_x11_cache; iter; iter=g_list_next(iter))
	{
		/* Get window content to suspend */
		content=XFDASHBOARD_WINDOW_CONTENT_X11(iter->data);

		/* Suspend window content */
		// TODO: _xfdashboard_window_content_x11_suspend(content);
	}
}

/* Core was resumed */
static void _xfdashboard_window_content_x11_on_core_resumed(XfdashboardCore *inCore, gpointer inUserData)
{
	XfdashboardWindowContentX11				*content;
	GList									*iter;

	g_return_if_fail(XFDASHBOARD_IS_CORE(inCore));

	/* Core was resumed, so iterate through global cache and try to resume each
	 * window content.
	 */
	XFDASHBOARD_DEBUG(inCore, WINDOWS_DEEP_DEBUG,
						"Resuming and creating resources for all %u windows in global cache",
						g_list_length(_xfdashboard_window_content_x11_cache));

	for(iter=_xfdashboard_window_content_x11_cache; iter; iter=g_list_next(iter))
	{
		/* Get window content to resume */
		content=XFDASHBOARD_WINDOW_CONTENT_X11(iter->data);

		/* Resume window content */
		// TODO: _xfdashboard_window_content_x11_resume(content);
	}
}

/* Core shuts down, so disconnect signal handlers */
static void _xfdashboard_window_content_x11_on_core_shutdown(XfdashboardCore *inCore, gpointer inUserData)
{
	g_return_if_fail(XFDASHBOARD_IS_CORE(inCore));

	/* Suspend all windows in global cache */
	_xfdashboard_window_content_x11_on_core_suspended(inCore, NULL);

	/* Disconnect all signal handlers */
	_xfdashboard_window_content_x11_release_signals();
}


// TODO: /* Filter X events for X raw events like damages, etc. */
// TODO: static GdkFilterReturn _xfdashboard_window_content_x11_on_gdkx_event(GdkXEvent *inXEvent, GdkEvent *inEvent, gpointer inUserData)
// TODO: {
	// TODO: XfdashboardWindowContentX11				*self;
	// TODO: XfdashboardWindowContentX11Private		*priv;
	// TODO: XEvent									*xevent;
	// TODO: GdkDisplay								*display G_GNUC_UNUSED;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(inUserData), GDK_FILTER_CONTINUE);
	// TODO: g_return_val_if_fail(inXEvent, GDK_FILTER_CONTINUE);

	// TODO: self=XFDASHBOARD_WINDOW_CONTENT_X11(inUserData);
	// TODO: priv=self->priv;
	// TODO: xevent=(XEvent*)inXEvent;

	// TODO: /* Check for mapped, unmapped related X events as pixmap, damage, texture etc.
	 // TODO: * needs to get resumed (acquired) or suspended (released)
	 // TODO: */
	// TODO: if(xevent->xany.window==priv->xWindowID)
	// TODO: {
		// TODO: switch(xevent->type)
		// TODO: {
			// TODO: case MapNotify:
				// TODO: if(!priv->isMapped)
				// TODO: {
					// TODO: XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
										// TODO: "Window '%s' got MapNotify event from X and window content is not mapped, so resume and create resources",
										// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
					// TODO: _xfdashboard_window_content_x11_resume(self);
				// TODO: }
				// TODO: break;

			// TODO: case ConfigureNotify:
				// TODO: XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
									// TODO: "Window '%s' got ConfigureNotify event from X so re-create resources",
									// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
				// TODO: _xfdashboard_window_content_x11_suspend(self);
				// TODO: _xfdashboard_window_content_x11_resume(self);
				// TODO: break;

			// TODO: case UnmapNotify:
				// TODO: XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
									// TODO: "Window '%s' got UnmapNotify event from X so suspend and release resources",
									// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
				// TODO: _xfdashboard_window_content_x11_suspend(self);
				// TODO: break;

			// TODO: case DestroyNotify:
				// TODO: XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
									// TODO: "Window '%s' got DestroyNotify event from X so suspend and release resources",
									// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
				// TODO: _xfdashboard_window_content_x11_suspend(self);
				// TODO: break;

			// TODO: default:
				// TODO: /* We do not handle this type of X event, drop through ... */
				// TODO: break;
		// TODO: }
	// TODO: }

	// TODO: /* Check for damage event */
// TODO: #ifdef HAVE_XDAMAGE
	// TODO: if(_xfdashboard_window_content_x11_have_damage_extension &&
		// TODO: _xfdashboard_window_content_x11_damage_event_base &&
		// TODO: xevent->type==(_xfdashboard_window_content_x11_damage_event_base + XDamageNotify) &&
		// TODO: ((XDamageNotifyEvent*)xevent)->damage==priv->damage &&
		// TODO: G_LIKELY(priv->workaroundMode==XFDASHBOARD_WINDOW_CONTENT_X11_WORKAROUND_MODE_NONE))
	// TODO: {
		// TODO: /* Content was invalidate, so mark surface and texture dirty to get it
		 // TODO: * updated and reset damage regions.
		 // TODO: */
		// TODO: priv->isDirtyX11=TRUE;
		// TODO: priv->isDirtyGLX=TRUE;

		// TODO: display=gdk_display_get_default();
		// TODO: XDamageSubtract(GDK_DISPLAY_XDISPLAY(display), priv->damage, None, None);

		// TODO: /* Invalidate live window content to emit signal */
		// TODO: xfdashboard_content_invalidate(XFDASHBOARD_CONTENT(self));
	// TODO: }
// TODO: #endif

	// TODO: /* Always return FILTER_CONTINUE value to let other components handle this
	 // TODO: * event also.
	 // TODO: */
	// TODO: return(GDK_FILTER_CONTINUE);
// TODO: }

// TODO: /* Destroy resources used to display window content but keep fallback texture */
// TODO: static void _xfdashboard_window_content_x11_suspend(XfdashboardWindowContentX11 *self)
// TODO: {
	// TODO: XfdashboardWindowContentX11Private		*priv;
	// TODO: GdkDisplay								*display;
	// TODO: gint									trapError;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(self));

	// TODO: priv=self->priv;

	// TODO: /* This live update will be suspended so remove it from queue */
	// TODO: _xfdashboard_window_content_x11_resume_on_idle_remove(self);

	// TODO: /* Get display as it used more than once ;) */
	// TODO: display=gdk_display_get_default();
	// TODO: if(G_UNLIKELY(!display))
	// TODO: {
		// TODO: g_critical("No default X11 display found for suspend");
		// TODO: return;
	// TODO: }

	// TODO: /* Save current cairo X11 surface (if available) as fallback texture */
	// TODO: if(priv->surfaceX11)
	// TODO: {
		// TODO: cairo_t								*cairoContext;
		// TODO: cairo_surface_t						*newFallbackSurface;
		// TODO: gint								w, h;

		// TODO: /* Get size of cairo X11 surface to create new fallback texture in
		 // TODO: * correct size.
		 // TODO: */ 
		// TODO: w=cairo_xlib_surface_get_width(priv->surfaceX11);
		// TODO: h=cairo_xlib_surface_get_height(priv->surfaceX11);

		// TODO: /* Create new fallback texture from cairo X11 surface */
		// TODO: newFallbackSurface=cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
		// TODO: cairoContext=cairo_create(newFallbackSurface);
		// TODO: cairo_set_source_surface(cairoContext, priv->surfaceX11, 0, 0);
		// TODO: cairo_paint(cairoContext);
/* DEBUG: SHOW COPIED X11 SURFACE AS FALLBACK IN RED */
// TODO: cairo_set_source_rgb(cairoContext, 1, 0, 0);
// TODO: cairo_rectangle(cairoContext, 0, 0, w, h);
// TODO: cairo_set_operator(cairoContext, CAIRO_OPERATOR_OVER);
// TODO: cairo_paint_with_alpha(cairoContext, 0.5);
/* DEBUG - END */
		// TODO: cairo_destroy(cairoContext);

		// TODO: /* Replace old fallback texture with new on copied from cairo X11
		 // TODO: * surface.
		 // TODO: */
		// TODO: if(priv->surfaceFallback) cairo_surface_destroy(priv->surfaceFallback);
		// TODO: priv->surfaceFallback=newFallbackSurface;

		// TODO: XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
								// TODO: "Created fallback texture of size [%dx%d] last X11 surface for suspended window '%s'",
								// TODO: w, h, 
								// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
	// TODO: }

	// TODO: /* Release resources */
	// TODO: gdk_x11_display_error_trap_push(display);
	// TODO: {
// TODO: #ifdef HAVE_XDAMAGE
		// TODO: if(priv->damage!=None)
		// TODO: {
			// TODO: XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
								// TODO: "Destroying damage %lu for window '%s'",
								// TODO: priv->damage,
								// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));

			// TODO: XDamageDestroy(GDK_DISPLAY_XDISPLAY(display), priv->damage);
			// TODO: XSync(GDK_DISPLAY_XDISPLAY(display), False);
			// TODO: priv->damage=None;
		// TODO: }
// TODO: #endif

// TODO: #ifdef HAVE_GLX
		// TODO: if(priv->pixmapGLX!=None)
		// TODO: {
			// TODO: XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
								// TODO: "Destroying GLX pixmap %lu for window '%s'",
								// TODO: priv->pixmapGLX,
								// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));

			// TODO: glXDestroyPixmap(GDK_DISPLAY_XDISPLAY(display), priv->pixmapGLX);
			// TODO: XSync(GDK_DISPLAY_XDISPLAY(display), False);
			// TODO: priv->pixmapGLX=None;
		// TODO: }

		// TODO: if(priv->surfaceGLTextureID!=None)
		// TODO: {
			// TODO: XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
								// TODO: "Releasing OpenGL texture ID %u for window '%s'",
								// TODO: priv->surfaceGLTextureID,
								// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));

			// TODO: glDeleteTextures(1, &priv->surfaceGLTextureID);
			// TODO: priv->surfaceGLTextureID=None;
		// TODO: }
// TODO: #endif

		// TODO: if(priv->surfaceX11)
		// TODO: {
			// TODO: XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
								// TODO: "Destroying X11 surface for window '%s'",
								// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));

			// TODO: cairo_surface_destroy(priv->surfaceX11);
			// TODO: priv->surfaceX11=NULL;
		// TODO: }

		// TODO: if(priv->pixmap!=None)
		// TODO: {
			// TODO: XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
								// TODO: "Destroying named pixmap %lu for window '%s'",
								// TODO: priv->pixmap,
								// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));

			// TODO: XFreePixmap(GDK_DISPLAY_XDISPLAY(display), priv->pixmap);
			// TODO: XSync(GDK_DISPLAY_XDISPLAY(display), False);
			// TODO: priv->pixmap=None;
		// TODO: }
	// TODO: }

	// TODO: /* Window is not mapped anymore */
	// TODO: priv->isMapped=FALSE;

	// TODO: /* Notify about property change */
	// TODO: g_object_notify_by_pspec(G_OBJECT(self), XfdashboardWindowContentX11Properties[PROP_MAPPED]);

	// TODO: /* Invalidate content to get it redrawn with fallback texture */
	// TODO: xfdashboard_content_invalidate(XFDASHBOARD_CONTENT(self));

	// TODO: /* Check if everything went well */
	// TODO: trapError=gdk_x11_display_error_trap_pop(display);
	// TODO: if(trapError!=0)
	// TODO: {
		// TODO: XFDASHBOARD_DEBUG(self, WINDOWS,
							// TODO: "X error %d occured while suspending '%s",
							// TODO: trapError,
							// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
		// TODO: return;
	// TODO: }

	// TODO: XFDASHBOARD_DEBUG(self, WINDOWS,
						// TODO: "Successfully destroyed unneeded resources for suspended window '%s'",
						// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
// TODO: }

// TODO: /* Create resources to display window content */
// TODO: static void _xfdashboard_window_content_x11_resume(XfdashboardWindowContentX11 *self)
// TODO: {
	// TODO: XfdashboardWindowContentX11Private		*priv;
	// TODO: GdkDisplay								*display;
	// TODO: gint									trapError;
	// TODO: Pixmap									pixmap;
	// TODO: cairo_surface_t							*surfaceXlib;
	// TODO: cairo_status_t							surfaceXlibStatus;
	// TODO: XWindowAttributes						windowAttrs;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(self));
	// TODO: g_return_if_fail(self->priv->window);

	// TODO: priv=self->priv;
	// TODO: pixmap=None;
	// TODO: surfaceXlib=NULL;

	// TODO: g_assert(priv->window!=NULL);
	// TODO: g_assert(priv->xWindowID!=None);

	// TODO: /* Check if to use new experimental code to resume window content
	 // TODO: * in an idle source.
	 // TODO: */
	// TODO: if(_xfdashboard_window_content_x11_window_creation_priority>0)
	// TODO: {
		// TODO: _xfdashboard_window_content_x11_resume_on_idle_add(self);
		// TODO: return;
	// TODO: }

	// TODO: /* We need at least the X composite extension to display images of windows
	 // TODO: * if still images or live updated ones
	 // TODO: */
	// TODO: if(!_xfdashboard_window_content_x11_have_composite_extension) return;

	// TODO: /* Get display as it used more than once ;) */
	// TODO: display=gdk_display_get_default();
	// TODO: if(G_UNLIKELY(display==None))
	// TODO: {
		// TODO: g_critical("No default X11 display found for resume");
		// TODO: return;
	// TODO: }

	// TODO: /* Set up resources */
	// TODO: gdk_x11_display_error_trap_push(display);
	// TODO: while(1)
	// TODO: {
// TODO: #ifdef HAVE_XCOMPOSITE
		// TODO: /* Get window attributes early as they are needed to set up everything.
		 // TODO: * We should fail early if we could get them.
		 // TODO: */
		// TODO: if(!XGetWindowAttributes(GDK_DISPLAY_XDISPLAY(display), priv->xWindowID, &windowAttrs))
		// TODO: {
			// TODO: g_warning("Could not get attributes of window '%s'", xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
			// TODO: _xfdashboard_window_content_x11_suspend(self);
			// TODO: break;
		// TODO: }

		// TODO: /* Window must be visible on screen */
		// TODO: if(windowAttrs.map_state!=IsViewable)
		// TODO: {
			// TODO: XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
								// TODO: "Cannot resume non-visible window '%s'",
								// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
			// TODO: _xfdashboard_window_content_x11_suspend(self);
			// TODO: break;
		// TODO: }

		// TODO: /* Get pixmap to render surfaces and textures */
		// TODO: pixmap=XCompositeNameWindowPixmap(GDK_DISPLAY_XDISPLAY(display), priv->xWindowID);
		// TODO: XSync(GDK_DISPLAY_XDISPLAY(display), False);
		// TODO: if(pixmap==None)
		// TODO: {
			// TODO: g_warning("Could not get pixmap for window '%s", xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
			// TODO: _xfdashboard_window_content_x11_suspend(self);
			// TODO: break;
		// TODO: }
		// TODO: XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
							// TODO: "Created named pixmap %lu for window '%s'",
							// TODO: pixmap,
							// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));

		// TODO: /* Create cairo X11 surface for live updates */
		// TODO: surfaceXlib=cairo_xlib_surface_create(GDK_DISPLAY_XDISPLAY(display), pixmap, windowAttrs.visual, windowAttrs.width, windowAttrs.height);
		// TODO: XSync(GDK_DISPLAY_XDISPLAY(display), False);

		// TODO: surfaceXlibStatus=cairo_surface_status(surfaceXlib);
		// TODO: if(surfaceXlibStatus!=CAIRO_STATUS_SUCCESS)
		// TODO: {
			// TODO: /* Creating cairo X11 surface failed, so display error message just
			 // TODO: * as debug message this time.
			 // TODO: */
			// TODO: XFDASHBOARD_DEBUG(self, WINDOWS,
								// TODO: "Could not create X11 surface for window '%s': %s",
								// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)),
								// TODO: cairo_status_to_string(surfaceXlibStatus));

			// TODO: /* Release allocated unneeded resources  */
			// TODO: if(pixmap)
			// TODO: {
				// TODO: XFreePixmap(GDK_DISPLAY_XDISPLAY(display), pixmap);
				// TODO: pixmap=None;
			// TODO: }

			// TODO: if(surfaceXlib)
			// TODO: {
				// TODO: cairo_surface_destroy(surfaceXlib);
				// TODO: surfaceXlib=NULL;
			// TODO: }

			// TODO: _xfdashboard_window_content_x11_suspend(self);

			// TODO: break;
		// TODO: }
		// TODO: XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
							// TODO: "Created X11 surface of size %dx%d for window '%s'",
							// TODO: cairo_xlib_surface_get_width(surfaceXlib),
							// TODO: cairo_xlib_surface_get_height(surfaceXlib),
							// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));

// TODO: #ifdef HAVE_XDAMAGE
		// TODO: /* Set up damage to get notified about changed in pixmap */
		// TODO: priv->damage=XDamageCreate(GDK_DISPLAY_XDISPLAY(display), pixmap, XDamageReportBoundingBox);
		// TODO: XSync(GDK_DISPLAY_XDISPLAY(display), False);
		// TODO: if(priv->damage==None)
		// TODO: {
			// TODO: g_warning("Could not create damage for window '%s' - using still image of window",
						// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
		// TODO: }
			// TODO: else
			// TODO: {
				// TODO: XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
									// TODO: "Created damage %lu for window '%s'",
									// TODO: priv->damage,
									// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
			// TODO: }
// TODO: #endif

		// TODO: /* Release old cairo X11 surface and set new one */
		// TODO: if(priv->pixmap) XFreePixmap(GDK_DISPLAY_XDISPLAY(display), priv->pixmap);
		// TODO: priv->pixmap=pixmap;

		// TODO: if(priv->surfaceX11) cairo_surface_destroy(priv->surfaceX11);
		// TODO: priv->surfaceX11=surfaceXlib;
// TODO: #endif

		// TODO: /* We were able to set up window content, so this window is definitely
		 // TODO: * mapped and we set the flag now.
		 // TODO: */
		// TODO: priv->isMapped=TRUE;

		// TODO: /* Notify about property change */
		// TODO: g_object_notify_by_pspec(G_OBJECT(self), XfdashboardWindowContentX11Properties[PROP_MAPPED]);

		// TODO: /* As the window is now mapped, it is also dirty and needs to be updated */
		// TODO: priv->isDirtyX11=TRUE;

		// TODO: /* Invalidate content to get it redrawn as soon as possible */
		// TODO: xfdashboard_content_invalidate(XFDASHBOARD_CONTENT(self));

		// TODO: /* End reached so break to get out of while loop */
		// TODO: break;
	// TODO: }

	// TODO: /* Check if everything went well */
	// TODO: trapError=gdk_x11_display_error_trap_pop(display);
	// TODO: if(trapError!=0)
	// TODO: {
		// TODO: XFDASHBOARD_DEBUG(self, WINDOWS,
							// TODO: "X error %d occured while resuming window '%s",
							// TODO: trapError,
							// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
		// TODO: return;
	// TODO: }

	// TODO: XFDASHBOARD_DEBUG(self, WINDOWS,
						// TODO: "Created resources for resumed window '%s'",
						// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
// TODO: }

// TODO: /* Create OpenGL resources */
// TODO: #ifdef HAVE_GLX
// TODO: static gboolean _xfdashboard_window_content_x11_create_gl_resources(XfdashboardWindowContentX11 *self,
																	// TODO: cairo_t *inCairoContext,
																	// TODO: XfdashboardWindowContentX11AttachedWidget *inEntry)
// TODO: {
	// TODO: XfdashboardWindowContentX11Private		*priv;
	// TODO: GdkGLContext							*oldGLContext;
	// TODO: GdkDisplay								*display;
	// TODO: GdkWindow								*window;
	// TODO: GdkScreen								*screen;
	// TODO: gint									screenNumber;
	// TODO: GdkVisual								*visual;
	// TODO: gboolean								withAlpha;
	// TODO: GLXFBConfig								*fbConfigs;
	// TODO: int										fbConfigsCount;
	// TODO: gint									fbConfigUsedIndex;
	// TODO: XVisualInfo								*visualInfo;
	// TODO: VisualID								visualID;
	// TODO: int										value;
	// TODO: int										pixmapAttribs[]=
											// TODO: {
												// TODO: GLX_TEXTURE_TARGET_EXT, GLX_TEXTURE_2D_EXT,
												// TODO: GLX_TEXTURE_FORMAT_EXT, 0,
												// TODO: None
											// TODO: };
	// TODO: gboolean								success;
	// TODO: GError									*error;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(self), FALSE);
	// TODO: g_return_val_if_fail(inCairoContext, FALSE);
	// TODO: g_return_val_if_fail(inEntry, FALSE);

	// TODO: priv=self->priv;
	// TODO: success=FALSE;
	// TODO: error=NULL;

	// TODO: /* Only mapped windows can be rendered with GLX and OpenGL */
	// TODO: if(!priv->isMapped) return(FALSE);

	// TODO: /* If GLX funtions are missing we cannot support draw with OpenGL,
	 // TODO: * so do not set up at all.
	 // TODO: */
	// TODO: if(!glXBindTexImageEXT || !glXReleaseTexImageEXT) return(FALSE);

	// TODO: /* Set up OpenGL context if not done yet */
	// TODO: if(!inEntry->glContext)
	// TODO: {
		// TODO: inEntry->glContext=gdk_window_create_gl_context(gtk_widget_get_window(inEntry->widget), &error);
		// TODO: if(!inEntry->glContext)
		// TODO: {
			// TODO: g_warning("Could not create GL context for widget: %s",
						// TODO: error ? error->message : "Unknown error");
			// TODO: g_clear_error(&error);
		// TODO: }

		// TODO: if(inEntry->glContext &&
			// TODO: !gdk_gl_context_realize(inEntry->glContext, &error))
		// TODO: {
			// TODO: /* Show error message */
			// TODO: g_warning("Could not realize GL context for widget: %s",
						// TODO: error ? error->message : "Unknown error");
			// TODO: g_clear_error(&error);

			// TODO: /* Release allocated context resources */
			// TODO: g_object_unref(inEntry->glContext);
			// TODO: inEntry->glContext=NULL;
		// TODO: }
	// TODO: }

	// TODO: /* If no OpenGL context is available we cannot support draw with OpenGL,
	 // TODO: * so do not set up at all.
	 // TODO: */
	// TODO: if(!inEntry->glContext) return(FALSE);

	// TODO: /* No need to create OpenGL resources when already available */
	// TODO: if(G_UNLIKELY(priv->pixmapGLX)) return(TRUE);

	// TODO: /* Get display information of provided GL context to query information.
	 // TODO: * We need a visual.
	 // TODO: */
	// TODO: display=gdk_gl_context_get_display(inEntry->glContext);
	// TODO: window=gdk_gl_context_get_window(inEntry->glContext);
	// TODO: screen=gdk_window_get_screen(window);
	// TODO: screenNumber=XScreenNumberOfScreen(GDK_SCREEN_XSCREEN(screen));
	// TODO: visual=gdk_window_get_visual(window);

	// TODO: if(!visual) return(FALSE);

	// TODO: /* Check for alpha channel */
	// TODO: if(cairo_surface_get_content(cairo_get_target(inCairoContext))==CAIRO_CONTENT_COLOR_ALPHA)
	// TODO: {
		// TODO: withAlpha=TRUE;
	// TODO: }
		// TODO: else
		// TODO: {
			// TODO: withAlpha=FALSE;
		// TODO: }

	// TODO: /* Find framebuffer to use */
	// TODO: fbConfigs=glXGetFBConfigs(GDK_DISPLAY_XDISPLAY(display), screenNumber, &fbConfigsCount);
	// TODO: for(fbConfigUsedIndex=0; fbConfigUsedIndex<fbConfigsCount; fbConfigUsedIndex++)
	// TODO: {
		// TODO: /* Get visual ID of currently iterated framebuffer and continue with
		 // TODO: * next one if visual ID does not match needed one.
		 // TODO: */
		// TODO: visualInfo=glXGetVisualFromFBConfig(GDK_DISPLAY_XDISPLAY(display), fbConfigs[fbConfigUsedIndex]);
		// TODO: if(!visualInfo) continue;

		// TODO: visualID=visualInfo->visualid;
		// TODO: XFree(visualInfo);

		// TODO: if(visualID!=XVisualIDFromVisual(GDK_VISUAL_XVISUAL(visual))) continue;

		// TODO: /* Framebuffer must be a pixmap */
		// TODO: glXGetFBConfigAttrib(GDK_DISPLAY_XDISPLAY(display), fbConfigs[fbConfigUsedIndex], GLX_DRAWABLE_TYPE, &value);
		// TODO: if(!(value & GLX_PIXMAP_BIT)) continue;

		// TODO: /* Framebuffer must be bindable to a 2D texture */
		// TODO: glXGetFBConfigAttrib(GDK_DISPLAY_XDISPLAY(display), fbConfigs[fbConfigUsedIndex], GLX_BIND_TO_TEXTURE_TARGETS_EXT, &value);
		// TODO: if(!(value & GLX_TEXTURE_2D_BIT_EXT)) continue;

		// TODO: /* Framebuffer must be bindable to a RGB or RGBA texture depending
		 // TODO: * on alpha color channel.
		 // TODO: */
		// TODO: if(!withAlpha)
		// TODO: {
			// TODO: glXGetFBConfigAttrib(GDK_DISPLAY_XDISPLAY(display), fbConfigs[fbConfigUsedIndex], GLX_BIND_TO_TEXTURE_RGB_EXT, &value);
			// TODO: if(!value) continue;

			// TODO: pixmapAttribs[3]=GLX_TEXTURE_FORMAT_RGB_EXT;
		// TODO: }
			// TODO: else
			// TODO: {
				// TODO: glXGetFBConfigAttrib(GDK_DISPLAY_XDISPLAY(display), fbConfigs[fbConfigUsedIndex], GLX_BIND_TO_TEXTURE_RGBA_EXT, &value);
				// TODO: if(!value) continue;

			// TODO: pixmapAttribs[3]=GLX_TEXTURE_FORMAT_RGBA_EXT;
		// TODO: }

		// TODO: /* Determine if framebuffer has inverted Y axis */
		// TODO: glXGetFBConfigAttrib(GDK_DISPLAY_XDISPLAY(display), fbConfigs[fbConfigUsedIndex], GLX_Y_INVERTED_EXT, &value);
		// TODO: if(value==TRUE) priv->invertedY=TRUE;
			// TODO: else priv->invertedY=FALSE;

		// TODO: /* We found the framebufer so stop iteration here */
		// TODO: break;
	// TODO: }

	// TODO: if(fbConfigUsedIndex<fbConfigsCount)
	// TODO: {
		// TODO: /* Remember old GL context */
		// TODO: oldGLContext=gdk_gl_context_get_current();

		// TODO: /* Set GL context of this window content */
		// TODO: gdk_gl_context_make_current(inEntry->glContext);

		// TODO: /* Create and set up OpenGL texture to transfer window content to */
		// TODO: glGenTextures(1, &priv->surfaceGLTextureID);
		// TODO: glBindTexture(GL_TEXTURE_2D, priv->surfaceGLTextureID);

		// TODO: glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		// TODO: glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		// TODO: glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		// TODO: glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

		// TODO: /* Create GLX pixmap from window pixmap */
		// TODO: priv->pixmapGLX=glXCreatePixmap(GDK_DISPLAY_XDISPLAY(display),
										// TODO: fbConfigs[fbConfigUsedIndex],
										// TODO: priv->pixmap,
										// TODO: pixmapAttribs);

		// TODO: /* Mark texture as dirty so it gets initialized with next update
		 // TODO: * in draw function.
		 // TODO: */
		// TODO: priv->isDirtyGLX=TRUE;

		// TODO: /* Unbind texture */
		// TODO: glBindTexture(GL_TEXTURE_2D, 0);

		// TODO: /* Restore previous GL context */
		// TODO: if(oldGLContext) gdk_gl_context_make_current(oldGLContext);
			// TODO: else gdk_gl_context_clear_current();

		// TODO: /* Finish creation and set up successfully */
		// TODO: success=TRUE;

		// TODO: XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
							// TODO: "OpenGL resources to draw window content of '%s' created using framebuffer configuration #%d out of %d",
							// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)),
							// TODO: fbConfigUsedIndex,
							// TODO: fbConfigsCount);
	// TODO: }
		// TODO: else
		// TODO: {
			// TODO: g_critical("Could not create OpenGL resources for window '%s' because no usable framebuffer was found",
						// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
		// TODO: }

	// TODO: /* Free allocated resources */
	// TODO: if(fbConfigs) XFree(fbConfigs);


	// TODO: /* Return success of creating OpenGL resources */
	// TODO: return(success);
// TODO: }
// TODO: #endif

// TODO: /* Check if we should workaround unmapped window for requested window and set up workaround */
// TODO: static void _xfdashboard_window_content_x11_on_workaround_state_changed(XfdashboardWindowContentX11 *self,
																		// TODO: XfdashboardWindowTrackerWindowState inOldStates,
																		// TODO: gpointer inUserData)
// TODO: {
	// TODO: XfdashboardWindowContentX11Private		*priv;
	// TODO: XfdashboardWindowTrackerWindowState		windowState;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(self));
	// TODO: g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW_X11(inUserData));

	// TODO: priv=self->priv;

	// TODO: /* Handle state change of window */
	// TODO: windowState=xfdashboard_window_tracker_window_get_state(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window));

	// TODO: switch(priv->workaroundMode)
	// TODO: {
		// TODO: case XFDASHBOARD_WINDOW_CONTENT_X11_WORKAROUND_MODE_UNMINIMIZING:
			// TODO: /* Check if window is unminized now, then the X event handler should
			 // TODO: * get a MapNotify event which will cause the surfaces be created.
			 // TODO: * So we just need to minimize window again.
			 // TODO: */
			// TODO: if(G_LIKELY(!(windowState & XFDASHBOARD_WINDOW_TRACKER_WINDOW_STATE_MINIMIZED)))
			// TODO: {
				// TODO: xfdashboard_window_tracker_window_hide(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window));
				// TODO: priv->workaroundMode=XFDASHBOARD_WINDOW_CONTENT_X11_WORKAROUND_MODE_REMINIMIZING;

				// TODO: XFDASHBOARD_DEBUG(self, WINDOWS,
									// TODO: "Unmapped window '%s' has workaround enabled and was unminimized",
									// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
			// TODO: }
			// TODO: break;

		// TODO: case XFDASHBOARD_WINDOW_CONTENT_X11_WORKAROUND_MODE_REMINIMIZING:
			// TODO: /* Check if window is now minized again, so stop workaround and
			 // TODO: * disconnect signal handler.
			 // TODO: */
			// TODO: if(G_LIKELY(windowState & XFDASHBOARD_WINDOW_TRACKER_WINDOW_STATE_MINIMIZED))
			// TODO: {
				// TODO: priv->workaroundMode=XFDASHBOARD_WINDOW_CONTENT_X11_WORKAROUND_MODE_DONE;
				// TODO: if(priv->workaroundStateSignalID)
				// TODO: {
					// TODO: g_signal_handler_disconnect(priv->window, priv->workaroundStateSignalID);
					// TODO: priv->workaroundStateSignalID=0;
				// TODO: }

				// TODO: XFDASHBOARD_DEBUG(self, WINDOWS,
									// TODO: "Unmapped window '%s' has workaround enabled and was minimized again. Workaround now disabled.",
									// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
			// TODO: }
			// TODO: break;

		// TODO: default:
			// TODO: /* We should never get here but if we do it is more or less
			 // TODO: * a critical error. Ensure that window is minimized (again)
			 // TODO: * and stop xfdashboard.
			 // TODO: */
			// TODO: xfdashboard_window_tracker_window_hide(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window));
			// TODO: g_critical("Unmapped window '%s' has workaround enabled but reached an unexpected state %d",
						// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)),
						// TODO: priv->workaroundMode);
			// TODO: g_assert_not_reached();
			// TODO: break;
	// TODO: }
// TODO: }

// TODO: /* Set up workaround if needed and wanted */
// TODO: static void _xfdashboard_window_content_x11_setup_workaround(XfdashboardWindowContentX11 *self)
// TODO: {
	// TODO: XfdashboardWindowContentX11Private		*priv;
	// TODO: gboolean								doWorkaround;
	// TODO: XfdashboardWindowTrackerWindowState		windowState;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(self));

	// TODO: priv=self->priv;

	// TODO: /* We must have a valid window */
	// TODO: g_assert(priv->window!=NULL && XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(priv->window));

	// TODO: /* Check if should workaround unmapped windows at all */
	// TODO: doWorkaround=xfdashboard_settings_get_enable_workaround_unmapped_window(priv->settings);
	// TODO: if(!doWorkaround) return;

	// TODO: /* Check if workaround is already set up */
	// TODO: if(priv->workaroundMode!=XFDASHBOARD_WINDOW_CONTENT_X11_WORKAROUND_MODE_NONE) return;

	// TODO: /* Only workaround unmapped windows */
	// TODO: windowState=xfdashboard_window_tracker_window_get_state(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window));
	// TODO: if(!(windowState & XFDASHBOARD_WINDOW_TRACKER_WINDOW_STATE_MINIMIZED)) return;

	// TODO: /* Set flag that workaround is (going to be) set up */
	// TODO: priv->workaroundMode=XFDASHBOARD_WINDOW_CONTENT_X11_WORKAROUND_MODE_UNMINIMIZING;

	// TODO: /* The workaround is as follows:
	 // TODO: *
	 // TODO: * 1.) Set up signal handlers to get notified about changes of window
	 // TODO: * 2.) Unminimize window
	 // TODO: * 3.) If window is visible it will be activated by design, so reactivate
	 // TODO: *     last active window
	 // TODO: * 4.) Minimize window again
	 // TODO: * 5.) Stop watching for changes of window by disconnecting signal handlers
	 // TODO: */
	// TODO: priv->workaroundStateSignalID=g_signal_connect_swapped(priv->window,
															// TODO: "state-changed",
															// TODO: G_CALLBACK(_xfdashboard_window_content_x11_on_workaround_state_changed),
															// TODO: self);
	// TODO: xfdashboard_window_tracker_window_show(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window));
// TODO: }

/* Window's was closed */
static void _xfdashboard_window_content_x11_on_window_closed(XfdashboardWindowContentX11 *self,
																gpointer inUserData)
{
	XfdashboardWindowContentX11Private	*priv;
	XfdashboardWindowTrackerWindow		*window G_GNUC_UNUSED;

	g_return_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(self));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(inUserData));

	priv=self->priv;
	window=XFDASHBOARD_WINDOW_TRACKER_WINDOW(inUserData);

	/* X11 window was closed so suspend this window content to keep current
	 * cairo surface and OpenGL texture (if available) of this window and
	 * prevent further live updates.
	 */
	// TODO: _xfdashboard_window_content_x11_suspend(self);

	/* Disconnect all signal handler from window as it was closed */
	if(priv->windowClosedSignalID)
	{
		g_signal_handler_disconnect(priv->window, priv->windowClosedSignalID);
		priv->windowClosedSignalID=0;
	}

	g_signal_handlers_disconnect_by_data(priv->window, self);

	/* libwnck resources should never be freed. Just set to NULL */
	priv->window=NULL;
}


// TODO: /* Find X window for window frame of given X window content */
// TODO: static Window _xfdashboard_window_content_x11_get_window_frame_xid(Display *inDisplay,
																	// TODO: XfdashboardWindowTrackerWindowX11 *inWindow)
// TODO: {
	// TODO: Window				xWindowID;
	// TODO: Window				iterXWindowID;
	// TODO: Window				rootXWindowID;
	// TODO: Window				foundXWindowID;
	// TODO: GdkDisplay			*gdkDisplay;
	// TODO: GdkWindow			*gdkWindow;
	// TODO: GdkWMDecoration		gdkWindowDecoration;

	// TODO: g_return_val_if_fail(inDisplay, 0);
	// TODO: g_return_val_if_fail(inWindow, 0);

	// TODO: /* Get X window */
	// TODO: xWindowID=xfdashboard_window_tracker_window_x11_get_xid(inWindow);
	// TODO: g_return_val_if_fail(xWindowID!=0, 0);

	// TODO: /* Check if window is client side decorated and if it has no decorations
	 // TODO: * so skip finding window frame and behave like we did not found it.
	 // TODO: */
	// TODO: XSync(inDisplay, False);

	// TODO: gdkDisplay=gdk_x11_lookup_xdisplay(inDisplay);
	// TODO: if(!gdkDisplay) gdkDisplay=gdk_display_get_default();

	// TODO: gdkWindow=gdk_x11_window_foreign_new_for_display(gdkDisplay, xWindowID);
	// TODO: if(gdkWindow)
	// TODO: {
		// TODO: if(!gdk_window_get_decorations(gdkWindow, &gdkWindowDecoration) ||
			// TODO: gdkWindowDecoration==0)
		// TODO: {
			// TODO: XFDASHBOARD_DEBUG(inWindow, WINDOWS,
								// TODO: "Window '%s' has either CSD not enabled or no decorations applied so skip finding window frame",
								// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(inWindow)));

			// TODO: /* Release allocated resources */
			// TODO: g_object_unref(gdkWindow);

			// TODO: /* Skip finding window frame and return "not-found" result */
			// TODO: return(0);
		// TODO: }
		// TODO: g_object_unref(gdkWindow);
	// TODO: }
		// TODO: else
		// TODO: {
			// TODO: XFDASHBOARD_DEBUG(inWindow, WINDOWS,
								// TODO: "Could not get window decoration from window '%s'",
								// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(inWindow)));
		// TODO: }

	// TODO: /* Iterate through X window tree list upwards until root window reached.
	 // TODO: * The last X window before root window is the one we are looking for.
	 // TODO: */
	// TODO: rootXWindowID=0;
	// TODO: foundXWindowID=0;
	// TODO: for(iterXWindowID=xWindowID; iterXWindowID && iterXWindowID!=rootXWindowID; )
	// TODO: {
		// TODO: Window	*children;
		// TODO: guint	numberChildren;

		// TODO: children=NULL;
		// TODO: numberChildren=0;
		// TODO: foundXWindowID=iterXWindowID;
		// TODO: if(!XQueryTree(inDisplay, iterXWindowID, &rootXWindowID, &iterXWindowID, &children, &numberChildren))
		// TODO: {
			// TODO: iterXWindowID=0;
		// TODO: }
		// TODO: if(children) XFree(children);
	// TODO: }

	// TODO: /* Return found X window ID */
	// TODO: return(foundXWindowID);
// TODO: }

/* Set window to handle and to display */
static void _xfdashboard_window_content_x11_set_window(XfdashboardWindowContentX11 *self, XfdashboardWindowTrackerWindowX11 *inWindow)
{
	XfdashboardWindowContentX11Private		*priv;
	// TODO: GdkDisplay								*display;
	// TODO: Status									windowAttrsStatus;
	// TODO: XWindowAttributes						windowAttrs;
	GdkPixbuf								*windowIcon;
	// TODO: XfdashboardCore							*core;

	g_return_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(self));
	g_return_if_fail(inWindow!=NULL && XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW_X11(inWindow));
	g_return_if_fail(self->priv->window==NULL);
	g_return_if_fail(self->priv->windowClosedSignalID==0);

	priv=self->priv;

	/* Freeze notifications and collect them */
	g_object_freeze_notify(G_OBJECT(self));

	// TODO: /* Get display as it used more than once ;) */
	// TODO: display=gdk_display_get_default();
	// TODO: if(G_UNLIKELY(!display || GDK_DISPLAY_XDISPLAY(display)==None))
	// TODO: {
		// TODO: g_critical("No default X11 display found to set window for clutter content");
	// TODO: }

	/* Set new value */
	priv->window=inWindow;

	/* Connect signal handler to get notified if window was closed
	 * to suspend this window content.
	 */
	priv->windowClosedSignalID=g_signal_connect_swapped(priv->window,
														"closed",
														G_CALLBACK(_xfdashboard_window_content_x11_on_window_closed),
														self);

	/* Create fallback texture first in case we cannot create alive updated
	 * X11 surface for window in the next steps
	 */
	windowIcon=xfdashboard_window_tracker_window_get_icon(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window));
	priv->surfaceFallback=gdk_texture_new_for_pixbuf(windowIcon);

	XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
						"Created fallback texture for window icon of window '%s'",
						xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));

	// TODO: /* Get X window and its attributes */
	// TODO: if(priv->includeWindowFrame)
	// TODO: {
		// TODO: priv->xWindowID=_xfdashboard_window_content_x11_get_window_frame_xid(GDK_DISPLAY_XDISPLAY(display), priv->window);
	// TODO: }

	// TODO: if(!priv->xWindowID)
	// TODO: {
		// TODO: priv->xWindowID=xfdashboard_window_tracker_window_x11_get_xid(priv->window);
	// TODO: }

	// TODO: /* Get window attributes for size and pixmap */
	// TODO: windowAttrsStatus=XGetWindowAttributes(GDK_DISPLAY_XDISPLAY(display), priv->xWindowID, &windowAttrs);
	// TODO: if(!windowAttrsStatus)
	// TODO: {
		// TODO: g_warning("Could not get attributes of window '%s'", xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
		// TODO: XSync(GDK_DISPLAY_XDISPLAY(display), False);
	// TODO: }

	// TODO: /* We need at least the X composite extension to display images of windows
	 // TODO: * if still images or live updated ones by redirecting window
	 // TODO: */
// TODO: #ifdef HAVE_XCOMPOSITE
	// TODO: if(_xfdashboard_window_content_x11_have_composite_extension)
	// TODO: {
		// TODO: /* Redirect window */
		// TODO: XCompositeRedirectWindow(GDK_DISPLAY_XDISPLAY(display), priv->xWindowID, CompositeRedirectAutomatic);
		// TODO: priv->redirectedWindow=TRUE;
		// TODO: XSync(GDK_DISPLAY_XDISPLAY(display), False);
		// TODO: XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
							// TODO: "Redirected window '%s'",
							// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
	// TODO: }
// TODO: #endif

	// TODO: /* We are interested in receiving mapping events of windows and register
	 // TODO: * a X events filter callback function to GDK
	 // TODO: */
	// TODO: XSelectInput(GDK_DISPLAY_XDISPLAY(display), priv->xWindowID, windowAttrs.your_event_mask | StructureNotifyMask);
	// TODO: gdk_window_add_filter(NULL, _xfdashboard_window_content_x11_on_gdkx_event, self);

	// TODO: XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
							// TODO: "Added X event filter callback for window '%s'",
							// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));

	// TODO: /* Create resources for new window and handle live updates if visible */
	// TODO: _xfdashboard_window_content_x11_resume(self);

	// TODO: /* But suspend window immediately again if core is suspended */
	// TODO: core=xfdashboard_core_get_default();
	// TODO: if(xfdashboard_core_is_suspended(core))
	// TODO: {
		// TODO: if(_xfdashboard_window_content_x11_window_creation_priority>0)
		// TODO: {
			// TODO: priv->suspendAfterResumeOnIdle=TRUE;
		// TODO: }
			// TODO: else
			// TODO: {
				// TODO: _xfdashboard_window_content_x11_suspend(self);
			// TODO: }
	// TODO: }

	/* Notify about property change */
	g_object_notify_by_pspec(G_OBJECT(self), XfdashboardWindowContentX11Properties[PROP_WINDOW]);

	/* Thaw notifications and send them now */
	g_object_thaw_notify(G_OBJECT(self));

	// TODO: /* Set up workaround mechanism for unmapped windows if wanted and needed */
	// TODO: _xfdashboard_window_content_x11_setup_workaround(self);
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

/* Connect signals to various subsystems needed to handle window contents */
static void _xfdashboard_window_content_x11_acquire_signals(void)
{
	XfdashboardCore							*core;
	XfdashboardSettings						*settings;

	/* Get core object */
	core=xfdashboard_core_get_default();

	/* Get settings object */
	settings=xfdashboard_core_get_settings();

	/* Register global signal handler for core suspend if not done already */
	if(!_xfdashboard_window_content_x11_core_suspend_signal_id)
	{
		_xfdashboard_window_content_x11_core_suspend_signal_id=
			g_signal_connect(core,
								"suspend",
								G_CALLBACK(_xfdashboard_window_content_x11_on_core_suspended),
								NULL);
		XFDASHBOARD_DEBUG(core, WINDOWS,
							"Connected to core suspend signal with handler ID %u",
							_xfdashboard_window_content_x11_core_suspend_signal_id);
	}

	/* Register global signal handler for core resume if not done already */
	if(!_xfdashboard_window_content_x11_core_resume_signal_id)
	{
		_xfdashboard_window_content_x11_core_resume_signal_id=
			g_signal_connect(core,
								"resume",
								G_CALLBACK(_xfdashboard_window_content_x11_on_core_resumed),
								NULL);
		XFDASHBOARD_DEBUG(core, WINDOWS,
							"Connected to core resume signal with handler ID %u",
							_xfdashboard_window_content_x11_core_resume_signal_id);
	}

	/* Register global signal handler for core resume if not done already */
	if(!_xfdashboard_window_content_x11_core_shutdown_signal_id)
	{
		_xfdashboard_window_content_x11_core_shutdown_signal_id=
			g_signal_connect(core,
								"shutdown",
								G_CALLBACK(_xfdashboard_window_content_x11_on_core_shutdown),
								NULL);
		XFDASHBOARD_DEBUG(core, WINDOWS,
							"Connected to core resume signal with handler ID %u",
							_xfdashboard_window_content_x11_core_shutdown_signal_id);
	}

	/* Register global signal handler for settings value change notification
	 * if not done already.
	 */
	if(!_xfdashboard_window_content_x11_settings_priority_notify_id)
	{
		/* Connect to property changed signal in settings */
		_xfdashboard_window_content_x11_settings_priority_notify_id=
			g_signal_connect(settings,
								"notify::window-content-creation-priority",

								G_CALLBACK(_xfdashboard_window_content_x11_on_window_creation_priority_value_changed),
								NULL);
		XFDASHBOARD_DEBUG(settings, WINDOWS,
							"Connected to property changed signal with handler ID %u for window creation value changed notifications",
							_xfdashboard_window_content_x11_settings_priority_notify_id);
	}
}

/* Release connected signals to various subsystems needed to handle window
 * contents.
 */
static void _xfdashboard_window_content_x11_release_signals(void)
{
	XfdashboardCore							*core;
	XfdashboardSettings						*settings;

	/* Get core object */
	core=xfdashboard_core_get_default();

	/* Get settings object */
	settings=xfdashboard_core_get_settings();

	/* Release global signal handler for core suspend if connected */
	if(_xfdashboard_window_content_x11_core_suspend_signal_id)
	{
		g_signal_handler_disconnect(core, _xfdashboard_window_content_x11_core_suspend_signal_id);
		_xfdashboard_window_content_x11_core_suspend_signal_id=0;

		XFDASHBOARD_DEBUG(core, WINDOWS,
							"Released signal handler ID %u for core suspend",
							_xfdashboard_window_content_x11_settings_priority_notify_id);
	}

	/* Release global signal handler for core resume if connected */
	if(!_xfdashboard_window_content_x11_core_resume_signal_id)
	{
		g_signal_handler_disconnect(core, _xfdashboard_window_content_x11_core_resume_signal_id);
		_xfdashboard_window_content_x11_core_resume_signal_id=0;

		XFDASHBOARD_DEBUG(core, WINDOWS,
							"Released signal handler ID %u for core resume",
							_xfdashboard_window_content_x11_core_resume_signal_id);
	}

	/* Release global signal handler for core shutdown if connected */
	if(_xfdashboard_window_content_x11_core_shutdown_signal_id)
	{
		g_signal_handler_disconnect(core, _xfdashboard_window_content_x11_core_shutdown_signal_id);
		_xfdashboard_window_content_x11_core_shutdown_signal_id=0;

		XFDASHBOARD_DEBUG(core, WINDOWS,
							"Released signal handler ID %u for core shutdown",
							_xfdashboard_window_content_x11_core_shutdown_signal_id);
	}

	/* Release global signal handler for settings value change notification
	 * if connected.
	 */
	if(_xfdashboard_window_content_x11_settings_priority_notify_id)
	{
		g_signal_handler_disconnect(settings, _xfdashboard_window_content_x11_settings_priority_notify_id);
		_xfdashboard_window_content_x11_settings_priority_notify_id=0;

		XFDASHBOARD_DEBUG(settings, WINDOWS,
							"Released signal handler ID %u for window creation value changed notifications",
							_xfdashboard_window_content_x11_settings_priority_notify_id);
	}
}


/* IMPLEMENTATION: XfdashboardContent */

/* Get preferred size of content */
static gboolean _xfdashboard_window_content_content_iface_get_preferred_size(XfdashboardContent *inContent,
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

	// TODO: /* If window is mapped then get size from cairo X11 surface ... */
	// TODO: if(priv->isMapped)
	// TODO: {
		// TODO: w=cairo_xlib_surface_get_width(priv->surfaceX11);
		// TODO: h=cairo_xlib_surface_get_height(priv->surfaceX11);
	// TODO: }
		// TODO: /* ... otherwise get size of fallback texture */
		// TODO: else
		// TODO: {
			w=gdk_texture_get_width(priv->surfaceFallback);
			h=gdk_texture_get_height(priv->surfaceFallback);
		// TODO: }

	/* Set result values */
	if(outWidth) *outWidth=w;
	if(outHeight) *outHeight=h;

	return(TRUE);
}

/* Draw content */
static void _xfdashboard_window_content_content_iface_draw(XfdashboardContent *inContent,
															GtkWidget *inWidget,
															GtkSnapshot *inSnapshot)
{
	XfdashboardWindowContentX11				*self;
	XfdashboardWindowContentX11Private		*priv;
	gint									w, h;
	// TODO: XfdashboardWindowContentX11AttachedWidget		*entry;

	g_return_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(inContent));
	g_return_if_fail(GTK_IS_WIDGET(inWidget));
	g_return_if_fail(GTK_IS_SNAPSHOT(inSnapshot));

	self=XFDASHBOARD_WINDOW_CONTENT_X11(inContent);
	priv=self->priv;

	/* Get width and height of widget for size to draw texture */
	w=gtk_widget_get_width(inWidget);
	h=gtk_widget_get_height(inWidget);

	/* Draw fallback texture if window is not mapped */
	// TODO: if(!priv->isMapped)
	// TODO: {
		XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
							"Window '%s' not mapped, drawing fallback texture to %s",
							xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)),
							G_OBJECT_TYPE_NAME(inWidget));
g_print("$$ Drawing fallback texture to %s for window '%s'\n",
		G_OBJECT_TYPE_NAME(inWidget),
		xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));

		/* Snapshot texture */
		gtk_snapshot_append_texture(inSnapshot,
									priv->surfaceFallback,
									&GRAPHENE_RECT_INIT(0, 0, w, h));

		// TODO: return;
	// TODO: }

	// TODO: /* Find OpenGL context for this widget */
	// TODO: entry=_xfdashboard_window_content_x11_find_attached_widget(self, inWidget);

	// TODO: XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
						// TODO: "Using '%s' method to draw window content of '%s' to %s",
						// TODO: (entry && entry->glContext) ? "OpenGL" : "cairo",
						// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)),
						// TODO: G_OBJECT_TYPE_NAME(inWidget));

// TODO: #ifdef HAVE_GLX
	// TODO: /* Create OpenGL resources if a GL context was provided, to ask to draw
	 // TODO: * window content via OpenGL, for the first time.
	 // TODO: */
	// TODO: if(entry &&
		// TODO: !priv->surfaceGLTextureID)
	// TODO: {
		// TODO: XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
							// TODO: "Need to set up OpenGL resources as OpenGL context was provided to draw window content of '%s'",
							// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));

		// TODO: if(!_xfdashboard_window_content_x11_create_gl_resources(self, inContext, entry))
		// TODO: {
			// TODO: XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
								// TODO: "Setting up OpenGL resources to draw window content of '%s' failed - fallback to 'cairo' method",
								// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
		// TODO: }
	// TODO: }

	// TODO: /* Draw content into provide cairo context */
	// TODO: if(!entry ||
		// TODO: !entry->glContext ||
		// TODO: !priv->surfaceGLTextureID)
	// TODO: {
		// TODO: XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
							// TODO: "Draw window content of '%s' to %s using cairo",
							// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)),
							// TODO: G_OBJECT_TYPE_NAME(inWidget));

		// TODO: /* Mark surface dirty if dirty flag is set to get surface updated */
		// TODO: if(priv->isDirtyX11)
		// TODO: {
			// TODO: cairo_surface_mark_dirty(priv->surfaceX11);
			// TODO: priv->isDirtyX11=FALSE;
		// TODO: }

		// TODO: /* Draw window content from our cairo X11 surface to provided cairo
		 // TODO: * context directly.
		 // TODO: */
		// TODO: cairo_set_source_surface(inContext, priv->surfaceX11, 0.0, 0.0);
		// TODO: cairo_paint(inContext);
	// TODO: }
		// TODO: else
		// TODO: {
			// TODO: GdkGLContext					*oldGLContext;

			// TODO: XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
								// TODO: "Draw window content of '%s' to %s using OpenGL",
								// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)),
								// TODO: G_OBJECT_TYPE_NAME(inWidget));

			// TODO: /* Remember old GL context */
			// TODO: oldGLContext=gdk_gl_context_get_current();

			// TODO: /* Set GL context of this window content */
			// TODO: gdk_gl_context_make_current(entry->glContext);

			// TODO: /* Bind to texture and GLX pixmap to render pixmap to texture,
			 // TODO: * which will be used by GTK+ when gdk_cairo_draw_from_gl()
			 // TODO: * is called.
			 // TODO: */
			// TODO: glBindTexture(GL_TEXTURE_2D, priv->surfaceGLTextureID);
			// TODO: if(priv->isDirtyGLX)
			// TODO: {
				// TODO: glXBindTexImageEXT(GDK_DISPLAY_XDISPLAY(gdk_gl_context_get_display(entry->glContext)), priv->pixmapGLX, GLX_FRONT_LEFT_EXT, NULL);
			// TODO: }

			// TODO: /* Textures from pixmap are inverted at y-axis and the coordinate
			 // TODO: * space between GTK/GDK and GL texture differ. In GTK a coordinate
			 // TODO: * of (0,0) is top-left but in GL it is the bottom-left. Because of
			 // TODO: * this gdk_cairo_draw_from_gl() flips the texture when it draws the
			 // TODO: * texture but it will be displayed upside-down as the texture.
			 // TODO: * Therefore we set a neutral negative scale of -1.0 on the y-axis
			 // TODO: * in cairo context. But we also have to move the origin to the
			 // TODO: * bottom-left (by translate) in cairo context before applying the
			 // TODO: * scaling. This should not be applied if the framebuffer config
			 // TODO: * used is also already inverted in y-axis.
			 // TODO: */
			// TODO: if(!priv->invertedY)
			// TODO: {
				// TODO: cairo_translate(inContext, 0, cairo_xlib_surface_get_height(priv->surfaceX11));
				// TODO: cairo_scale(inContext, 1.0, -1.0);
			// TODO: }

			// TODO: /* Now render pixmap to texture and draw it */
			// TODO: gdk_cairo_draw_from_gl(inContext,
									// TODO: gdk_gl_context_get_window(entry->glContext),
									// TODO: priv->surfaceGLTextureID, GL_TEXTURE, 
									// TODO: 1,
									// TODO: 0,
									// TODO: 0,
									// TODO: cairo_xlib_surface_get_width(priv->surfaceX11),
									// TODO: cairo_xlib_surface_get_height(priv->surfaceX11));

			// TODO: /* Unbind and release texture and pixmap to get them updated */
			// TODO: if(priv->isDirtyGLX)
			// TODO: {
				// TODO: glXReleaseTexImageEXT(GDK_DISPLAY_XDISPLAY(gdk_gl_context_get_display(entry->glContext)), priv->pixmapGLX, GLX_FRONT_LEFT_EXT);
				// TODO: priv->isDirtyGLX=FALSE;
			// TODO: }
			// TODO: glBindTexture(GL_TEXTURE_2D, 0);

			// TODO: /* Restore previous GL context */
			// TODO: if(oldGLContext) gdk_gl_context_make_current(oldGLContext);
				// TODO: else gdk_gl_context_clear_current();
		// TODO: }
// TODO: #else
	// TODO: XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
						// TODO: "Draw window content of '%s' to %s using cairo",
						// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)),
						// TODO: G_OBJECT_TYPE_NAME(inWidget));

	// TODO: /* Draw window content from our cairo X11 surface to provided cairo
	 // TODO: * context diretly.
	 // TODO: */
	// TODO: cairo_set_source_surface(inContext, priv->surfaceX11, 0.0, 0.0);
	// TODO: cairo_paint(inContext);
// TODO: #endif
}

// TODO: /* A widget was attached */
// TODO: static void _xfdashboard_window_content_content_iface__attached(XfdashboardContent *inContent, GtkWidget *inWidget)
// TODO: {
	// TODO: XfdashboardWindowContentX11					*self;
	// TODO: XfdashboardWindowContentX11AttachedWidget	*entry;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(inContent));
	// TODO: g_return_if_fail(GTK_IS_WIDGET(inWidget));

	// TODO: self=XFDASHBOARD_WINDOW_CONTENT_X11(inContent);

	// TODO: /* Create entry or increase reference counter for widget attached */
	// TODO: entry=_xfdashboard_window_content_x11_attached_widget_ref(self, inWidget);
	// TODO: if(!entry)
	// TODO: {
		// TODO: g_warning("Could not create data for attached widget of type %s at window content of type %s",
					// TODO: G_OBJECT_TYPE_NAME(inWidget),
					// TODO: G_OBJECT_TYPE_NAME(self));
	// TODO: }
// TODO: }

// TODO: /* A widget was detached */
// TODO: static void _xfdashboard_window_content_content_iface__detached(XfdashboardContent *inContent, GtkWidget *inWidget)
// TODO: {
	// TODO: XfdashboardWindowContentX11				*self;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(inContent));
	// TODO: g_return_if_fail(GTK_IS_WIDGET(inWidget));

	// TODO: self=XFDASHBOARD_WINDOW_CONTENT_X11(inContent);

	// TODO: /* Decrease reference counter for widget detached */
	// TODO: _xfdashboard_window_content_x11_attached_widget_unref(self, inWidget);
// TODO: }

/* Interface initialization
 * Set up default functions
 */
static void _xfdashboard_window_content_xfdashboard_content_iface_init(XfdashboardContentInterface *iface)
{
	iface->get_preferred_size=_xfdashboard_window_content_content_iface_get_preferred_size;
	iface->draw=_xfdashboard_window_content_content_iface_draw;
	// TODO: iface->attached=_xfdashboard_window_content_content_iface__attached;
	// TODO: iface->detached=_xfdashboard_window_content_content_iface__detached;
}


/* IMPLEMENTATION: GObject */

// TODO: /* Dispose this object */
static void _xfdashboard_window_content_x11_dispose(GObject *inObject)
{
	XfdashboardWindowContentX11				*self=XFDASHBOARD_WINDOW_CONTENT_X11(inObject);
	XfdashboardWindowContentX11Private		*priv=self->priv;
	// TODO: GdkDisplay								*display;
	// TODO: gint									trapError;

	// TODO: /* Get display as it used more than once ;) */
	// TODO: display=gdk_display_get_default();

	// TODO: /* Dispose allocated resources */
	// TODO: gdk_x11_display_error_trap_push(display);
	// TODO: {
// TODO: #ifdef HAVE_XDAMAGE
		// TODO: if(priv->damage!=None)
		// TODO: {
			// TODO: XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
								// TODO: "Destroying damage %lu for window '%s'",
								// TODO: priv->damage,
								// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));

			// TODO: XDamageDestroy(GDK_DISPLAY_XDISPLAY(display), priv->damage);
			// TODO: XSync(GDK_DISPLAY_XDISPLAY(display), False);
			// TODO: priv->damage=None;
		// TODO: }
// TODO: #endif

// TODO: #ifdef HAVE_GLX
		// TODO: if(priv->pixmapGLX!=None)
		// TODO: {
			// TODO: XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
								// TODO: "Destroying GLX pixmap %lu for window '%s'",
								// TODO: priv->pixmapGLX,
								// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));

			// TODO: glXDestroyPixmap(GDK_DISPLAY_XDISPLAY(display), priv->pixmapGLX);
			// TODO: XSync(GDK_DISPLAY_XDISPLAY(display), False);
			// TODO: priv->pixmapGLX=None;
		// TODO: }

		// TODO: if(priv->surfaceGLTextureID!=None)
		// TODO: {
			// TODO: XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
								// TODO: "Releasing OpenGL texture ID %u for window '%s'",
								// TODO: priv->surfaceGLTextureID,
								// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));

			// TODO: glDeleteTextures(1, &priv->surfaceGLTextureID);
			// TODO: priv->surfaceGLTextureID=None;
		// TODO: }
// TODO: #endif

		// TODO: if(priv->surfaceX11)
		// TODO: {
			// TODO: XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
								// TODO: "Destroying X11 surface for window '%s'",
								// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));

			// TODO: cairo_surface_destroy(priv->surfaceX11);
			// TODO: priv->surfaceX11=NULL;
		// TODO: }

		// TODO: if(priv->pixmap!=None)
		// TODO: {
			// TODO: XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
								// TODO: "Destroying named pixmap %lu for window '%s'",
								// TODO: priv->pixmap,
								// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));

			// TODO: XFreePixmap(GDK_DISPLAY_XDISPLAY(display), priv->pixmap);
			// TODO: XSync(GDK_DISPLAY_XDISPLAY(display), False);
			// TODO: priv->pixmap=None;
		// TODO: }

		if(priv->surfaceFallback)
		{
			XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
								"Destroying fallback texture for window '%s'",
								xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));
			g_object_unref(priv->surfaceFallback);
			priv->surfaceFallback=NULL;
		}

		// TODO: if(priv->xWindowID)
		// TODO: {
// TODO: #ifdef HAVE_XCOMPOSITE
			// TODO: if(priv->redirectedWindow)
			// TODO: {
				// TODO: XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
										// TODO: "Unredirecting window '%s'",
										// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));

				// TODO: XCompositeUnredirectWindow(GDK_DISPLAY_XDISPLAY(display), priv->xWindowID, CompositeRedirectAutomatic);
				// TODO: priv->redirectedWindow=FALSE;

				// TODO: XSync(GDK_DISPLAY_XDISPLAY(display), False);
			// TODO: }
// TODO: #endif

			// TODO: XFDASHBOARD_DEBUG(self, WINDOWS_DEEP_DEBUG,
									// TODO: "Removing X event filter callback for window '%s'",
									// TODO: xfdashboard_window_tracker_window_get_name(XFDASHBOARD_WINDOW_TRACKER_WINDOW(priv->window)));

			// TODO: gdk_window_remove_filter(NULL, _xfdashboard_window_content_x11_on_gdkx_event, self);
		// TODO: }
	// TODO: }

	if(priv->window)
	{
		/* Disconnect signal handler to get notified when window is closed */
		if(priv->windowClosedSignalID)
		{
			g_signal_handler_disconnect(priv->window, priv->windowClosedSignalID);
			priv->windowClosedSignalID=0;
		}

		/* Disconnect signals */
		g_signal_handlers_disconnect_by_data(priv->window, self);

		/* libwnck resources should never be freed. Just set to NULL */
		priv->window=NULL;
	}

	// TODO: if(priv->attachedWidgets)
	// TODO: {
		// TODO: g_list_free_full(priv->attachedWidgets, (GDestroyNotify)_xfdashboard_window_content_x11_attached_widget_unref);
		// TODO: priv->attachedWidgets=NULL;
	// TODO: }

	// TODO: /* Check if everything went well */
	// TODO: trapError=gdk_x11_display_error_trap_pop(display);
	// TODO: if(trapError!=0)
	// TODO: {
		// TODO: XFDASHBOARD_DEBUG(self, WINDOWS,
							// TODO: "X error %d occured while disposing window content at %p",
							// TODO: trapError,
							// TODO: self);
		// TODO: return;
	// TODO: }

	/* Remove this window content from global cache */
	_xfdashboard_window_content_x11_cache=g_list_remove(_xfdashboard_window_content_x11_cache, self);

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

		// TODO: case PROP_INCLUDE_WINDOW_FRAME:
			// TODO: xfdashboard_window_content_x11_set_include_window_frame(self, g_value_get_boolean(inValue));
			// TODO: break;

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

		// TODO: case PROP_MAPPED:
			// TODO: g_value_set_boolean(outValue, priv->isMapped);
			// TODO: break;

		// TODO: case PROP_INCLUDE_WINDOW_FRAME:
			// TODO: g_value_set_boolean(outValue, priv->includeWindowFrame);
			// TODO: break;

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
								"Whether this window is mapped and can be shown",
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

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardWindowContentX11Properties);
}

/* Object initialization
 * Create private structure and set up default values
 */
void xfdashboard_window_content_x11_init(XfdashboardWindowContentX11 *self)
{
	XfdashboardWindowContentX11Private		*priv;
	// TODO: static GOnce							checkExtensions=G_ONCE_INIT;

	priv=self->priv=xfdashboard_window_content_x11_get_instance_private(self);

	/* Set default values */
	// TODO: priv->attachedWidgets=NULL;
	priv->window=NULL;
	// TODO: priv->xWindowID=None;
	priv->surfaceFallback=NULL;
	// TODO: priv->pixmap=None;
	// TODO: priv->surfaceX11=NULL;
	// TODO: priv->isDirtyX11=FALSE;
// TODO: #ifdef HAVE_XDAMAGE
	// TODO: priv->damage=None;
// TODO: #endif
// TODO: #ifdef HAVE_GLX
	// TODO: priv->surfaceGLTextureID=None;
	// TODO: priv->pixmapGLX=None;
	// TODO: priv->isDirtyGLX=FALSE;
	// TODO: priv->invertedY=FALSE;
// TODO: #endif
	// TODO: priv->redirectedWindow=FALSE;
	// TODO: priv->isMapped=FALSE;
	// TODO: priv->includeWindowFrame=FALSE;
	// TODO: priv->windowTracker=xfdashboard_core_get_window_tracker();
	// TODO: priv->workaroundMode=XFDASHBOARD_WINDOW_CONTENT_X11_WORKAROUND_MODE_NONE;
	// TODO: priv->workaroundStateSignalID=0;
	// TODO: priv->suspendAfterResumeOnIdle=FALSE;
	priv->windowClosedSignalID=0;
	// TODO: priv->settings=g_object_ref(xfdashboard_core_get_settings());

	// TODO: /* Check X extensions (will only be done once) */
	// TODO: g_once(&checkExtensions, _xfdashboard_window_content_x11_check_extension, self);

	/* Add this window to global cache */
	_xfdashboard_window_content_x11_cache=g_list_prepend(_xfdashboard_window_content_x11_cache, self);

	/* Connect signals */
	_xfdashboard_window_content_x11_acquire_signals();
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_window_content_x11_new_for_window:
 * @inWindow: The #XfdashboardWindowTrackerWindowX11 to show at this content
 *
 * Creates a new #XfdashboardContent object for the requested window at
 * @inWindow. This content will update and invalidate itself whenever the window
 * content of this window has changed. If needed extension are not available
 * still images or at least the window's window icon will be used as fallback.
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

// TODO: /**
 // TODO: * xfdashboard_window_content_x11_is_mapped:
 // TODO: * @self: A #XfdashboardWindowContentX11
 // TODO: *
 // TODO: * Checks if the content of @self is mapped and therefore is ready to draw or
 // TODO: * render the window content.
 // TODO: *
 // TODO: * Returns: %TRUE if the window content is mapped or %FALSE if not.
 // TODO: */
// TODO: gboolean xfdashboard_window_content_x11_is_mapped(XfdashboardWindowContentX11 *self)
// TODO: {
	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(self), FALSE);

	// TODO: return(self->priv->isMapped);
// TODO: }

// TODO: /**
 // TODO: * xfdashboard_window_content_x11_get_include_window_frame:
 // TODO: * @self: A #XfdashboardWindowContentX11
 // TODO: *
 // TODO: * Checks if the window frame of window at @self should be included or not.
 // TODO: *
 // TODO: * Returns: %TRUE if the window frame should be included or %FALSE if not.
 // TODO: */
// TODO: gboolean xfdashboard_window_content_x11_get_include_window_frame(XfdashboardWindowContentX11 *self)
// TODO: {
	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(self), TRUE);

	// TODO: return(self->priv->includeWindowFrame);
// TODO: }

// TODO: /**
 // TODO: * xfdashboard_window_content_x11_set_include_window_frame:
 // TODO: * @self: A #XfdashboardWindowContentX11
 // TODO: * @inIncludeFrame: %TRUE to include window frame or %FALSE
 // TODO: *
 // TODO: * Sets wether the window frame of window at @self should be included or not.
 // TODO: * To include the window frame, %TRUE must be passed at @inIncludeFrame. To
 // TODO: * display the window content without its window frame, pass %FALSE at
 // TODO: * @inIncludeFrame.
 // TODO: */
// TODO: void xfdashboard_window_content_x11_set_include_window_frame(XfdashboardWindowContentX11 *self, gboolean inIncludeFrame)
// TODO: {
	// TODO: XfdashboardWindowContentX11Private				*priv;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_WINDOW_CONTENT_X11(self));

	// TODO: priv=self->priv;

	// TODO: /* Set value if changed */
	// TODO: if(priv->includeWindowFrame!=inIncludeFrame)
	// TODO: {
		// TODO: /* Set value */
		// TODO: priv->includeWindowFrame=inIncludeFrame;

		// TODO: /* (Re-)Setup window content */
		// TODO: if(priv->window)
		// TODO: {
			// TODO: XfdashboardWindowTrackerWindowX11		*window;

			// TODO: /* Re-setup window by releasing all resources first */
			// TODO: _xfdashboard_window_content_x11_suspend(self);

			// TODO: /* libwnck resources should never be freed. Just set to NULL to
			 // TODO: * unset window but remember window to set it againfor re-setup.
			 // TODO: */
			// TODO: window=priv->window;
			// TODO: priv->window=NULL;

			// TODO: /* Now set same window again which causes this object to set up all
			 // TODO: * needed resources again.
			 // TODO: */
			// TODO: _xfdashboard_window_content_x11_set_window(self, window);
		// TODO: }

		// TODO: /* Invalidate ourselve to get us redrawn */
		// TODO: xfdashboard_content_invalidate(XFDASHBOARD_CONTENT(self));

		// TODO: /* Notify about property change */
		// TODO: g_object_notify_by_pspec(G_OBJECT(self), XfdashboardWindowContentX11Properties[PROP_INCLUDE_WINDOW_FRAME]);
	// TODO: }
// TODO: }
