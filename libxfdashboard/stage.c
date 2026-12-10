/*
 * stage: Global stage of application
 * 
 * Copyright 2012-2026 Stephan Haller <nomad@froevel.de>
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
 * SECTION:stage
 * @short_description: Global stage of application
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardStage is the global stage of the application and is derived
 * from #GtkWidget so that it can be embedded into the user interface of a
 * program. Only one instance may exist. It is provided by the core via
 * xfdashboard_core_get_stage().
 *
 * The stage widget will contain a #XfdashboardScene for each monitor if
 * multi-monitor is supported, see
 * xfdashboard_window_tracker_supports_multiple_monitors(). Otherwise, exactly
 * one #XfdashboardScene exists for the whole display is created.
 */

#include <libxfdashboard/stage.h>

#include <glib/gi18n-lib.h>
#include <gtk/gtk.h>
#include <math.h>

#include <libxfdashboard/actor.h>
#include <libxfdashboard/core.h>
#include <libxfdashboard/enums.h>
#include <libxfdashboard/live-window.h>
#include <libxfdashboard/marshal.h>
#include <libxfdashboard/scene.h>
#include <libxfdashboard/settings.h>
#include <libxfdashboard/window-tracker.h>
#include <libxfdashboard/utils.h>
#include <libxfdashboard/debug.h>

/* Define this class in GObject system */
struct _XfdashboardStagePrivate
{
	/* Properties related */
	XfdashboardStageBackgroundImageType		backgroundType;

	/* Instance related */
	GtkWidget								*backgroundImageLayer;

	XfdashboardWindowTracker				*windowTracker;
	guint									desktopWindowOpenedSignalID;

	XfdashboardFocusManager					*focusManager;
	gpointer								focusActorOnShow;

	gpointer								primaryScene;

	XfdashboardSettings						*settings;
};

G_DEFINE_TYPE_WITH_PRIVATE(XfdashboardStage,
							xfdashboard_stage,
							XFDASHBOARD_TYPE_ACTOR)

/* Properties */
enum
{
	PROP_0,

	PROP_BACKGROUND_IMAGE_TYPE,
	PROP_BACKGROUND_COLOR,

	PROP_LAST
};

static GParamSpec* XfdashboardStageProperties[PROP_LAST]={ 0, };

/* Signals */
enum
{
	SIGNAL_WIDGET_CREATED,

	SIGNAL_RAW_EVENT,

	SIGNAL_LAST
};

static guint XfdashboardStageSignals[SIGNAL_LAST]={ 0, };


/* Forward declaration */
// TODO: static void _xfdashboard_stage_on_window_opened(XfdashboardStage *self,
													// TODO: XfdashboardWindowTrackerWindow *inWindow,
													// TODO: gpointer inUserData);


/* IMPLEMENTATION: Private variables and methods */

#define XFDASHBOARD_THEME_LAYOUT_PRIMARY				"primary"
#define XFDASHBOARD_THEME_LAYOUT_SECONDARY				"secondary"

typedef struct _XfdashboardStageThemeInterfaceData		XfdashboardStageThemeInterfaceData;
struct _XfdashboardStageThemeInterfaceData
{
	GtkWidget			*widget;
	GPtrArray			*focusables;
	GtkWidget			*focus;
};

/* Theme in application has changed */
static void _xfdashboard_stage_theme_interface_data_free(XfdashboardStageThemeInterfaceData *inData)
{
	g_return_if_fail(inData);

	/* Release each data in data structure but do not unref the interface widget
	 * as it might be used at stage. The stage is responsible to destroy the
	 * interface widget in *any* case.
	 */
	if(inData->focusables) g_ptr_array_unref(inData->focusables);
	if(inData->focus) g_object_unref(inData->focus);

	/* Release allocated memory */
	g_free(inData);
}

static XfdashboardStageThemeInterfaceData* _xfdashboard_stage_theme_interface_data_new(void)
{
	XfdashboardStageThemeInterfaceData   *data;

	/* Allocate memory for data structure */
	data=g_new0(XfdashboardStageThemeInterfaceData, 1);
	if(!data) return(NULL);

	/* Return newly create and initialized data structure */
	return(data);
}

/* Set focus in stage */
static void _xfdashboard_stage_set_focus(XfdashboardStage *self)
{
	XfdashboardStagePrivate         *priv;

	g_return_if_fail(XFDASHBOARD_IS_STAGE(self));

	priv=self->priv;

	/* Set focus if no focus is set */
	if(!xfdashboard_focus_manager_get_focus(priv->focusManager))
	{
		XfdashboardFocusable    *focusable;

		// TODO: /* First try to set focus to searchbox ... */
		// TODO: if(XFDASHBOARD_IS_FOCUSABLE(priv->searchbox) &&
				// TODO: xfdashboard_focusable_can_focus(XFDASHBOARD_FOCUSABLE(priv->searchbox)))
		// TODO: {
			// TODO: xfdashboard_focus_manager_set_focus(priv->focusManager, XFDASHBOARD_FOCUSABLE(priv->searchbox));
		// TODO: }
			// TODO: /* ... then lookup first focusable actor */
			// TODO: else
			{
				focusable=xfdashboard_focus_manager_get_next_focusable(priv->focusManager, NULL);
				if(focusable) xfdashboard_focus_manager_set_focus(priv->focusManager, focusable);
g_message("%s: Moved focus to widget %s", __FUNCTION__, focusable ? G_OBJECT_TYPE_NAME(focusable) : "<none>");
			}
	}
}

/* An event occured, so proxy it for other interested components to intercept
 * this event.
 */
static gboolean _xfdashboard_stage_on_raw_event(XfdashboardStage *self,
												GdkEvent *inEvent,
												gpointer inUserData)
{
	gboolean					handled;
	GdkEventType				eventType;

	g_return_val_if_fail(XFDASHBOARD_IS_STAGE(self), GDK_EVENT_PROPAGATE);
	g_return_val_if_fail(GDK_IS_EVENT(inEvent), GDK_EVENT_PROPAGATE);
	g_return_val_if_fail(GTK_IS_EVENT_CONTROLLER_LEGACY(inUserData), GDK_EVENT_PROPAGATE);

	/* Give other components a chance to intercept any event on stage but do
	 * not proxy key presses and releases as they are handled by the signal
	 * handler connected to the key event controller.
	 */
	handled=GDK_EVENT_PROPAGATE;

	eventType=gdk_event_get_event_type(inEvent);
	if(eventType!=GDK_KEY_PRESS && eventType!=GDK_KEY_RELEASE)
	{
		g_signal_emit(self, XfdashboardStageSignals[SIGNAL_RAW_EVENT], 0, inEvent, &handled);
	}

	return(handled);
}

/* A key was pressed or released */
static gboolean _xfdashboard_stage_on_key_event(XfdashboardStage *self,
												guint inKeyval,
												guint inKeycode,
												GdkModifierType inModifierState,
												gpointer inUserData)
{
	XfdashboardStagePrivate		*priv;
	GtkEventControllerKey		*controller;
	GdkEvent					*event;
	GdkEventType				eventType;
	gboolean					handled;

	g_return_val_if_fail(XFDASHBOARD_IS_STAGE(self), GDK_EVENT_PROPAGATE);
	g_return_val_if_fail(GTK_IS_EVENT_CONTROLLER_KEY(inUserData), GDK_EVENT_PROPAGATE);

	priv=self->priv;
	controller=GTK_EVENT_CONTROLLER_KEY(inUserData);

	/* Get current event handled by event controller and check for key press or
	 * release event as only these should happen and can be handled.
	 */
	event=gtk_event_controller_get_current_event(GTK_EVENT_CONTROLLER(controller));
	if(!event)
	{
		g_critical("Key event handler called at %s without an event",
					G_OBJECT_TYPE_NAME(self));

		/* We cannot handle this event */
		return(GDK_EVENT_PROPAGATE);
	}

	eventType=gdk_event_get_event_type(event);
	if(eventType!=GDK_KEY_PRESS &&
		eventType!=GDK_KEY_RELEASE)
	{
		g_critical("Key event handler called at %s but event is not a key press or release event",
					G_OBJECT_TYPE_NAME(self));

		/* We cannot handle this event */
		return(GDK_EVENT_PROPAGATE);
	}

	/* Give other components a chance to intercept key events on stage */
	handled=GDK_EVENT_PROPAGATE;
	g_signal_emit(self, XfdashboardStageSignals[SIGNAL_RAW_EVENT], 0, event, &handled);
	if(handled==GDK_EVENT_STOP) return(GDK_EVENT_STOP);

	/* Check for releases escape key to reset search or suspend core */
	if(eventType==GDK_KEY_RELEASE &&
		inKeyval==GDK_KEY_Escape)
	{
		g_warning("%s: NOT IMPLEMENTED YET -> xfdashboard_search_manager_is_active() ==> xfdashboard_search_manager_reset() / xfdashboard_core_suspend()",
					__FUNCTION__);

		/* We have handled this event */
		return(GDK_EVENT_STOP);
	}

	/* Ask focus manager to handle this event if available */
	if(priv->focusManager)
	{
		{
			XfdashboardFocusable *w=xfdashboard_focus_manager_get_focus(priv->focusManager);
			g_message("%s: [focus-manager#BEGIN] focused=%s@%p => keyval=%u, keycode=%u, mods=%d",
						__FUNCTION__,
						w ? G_OBJECT_TYPE_NAME(w) : "<nil>", w,
						inKeyval,
						inKeycode,
						inModifierState);
		}

		handled=xfdashboard_focus_manager_handle_key_event(priv->focusManager, NULL, controller);

		{
			XfdashboardFocusable *w=xfdashboard_focus_manager_get_focus(priv->focusManager);
			g_message("%s: [focus-manager#END] focused=%s@%p => keyval=%u, keycode=%u, mods=%d -> %s",
						__FUNCTION__,
						w ? G_OBJECT_TYPE_NAME(w) : "<nil>", w,
						inKeyval,
						inKeycode,
						inModifierState,
						handled==GDK_EVENT_STOP ? "stop" : "propagate");
		}

		if(handled==GDK_EVENT_STOP) return(GDK_EVENT_STOP);
	}

	/* If we get here, ask search manager to handle this event if available */
	// TODO: if(priv->searchManager)
	// TODO: {
		// TODO: handled=xfdashboard_search_manager_handle_key_event(priv->searchManager, controller);
		// TODO: g_message("%s: [search-manager] widget=%s@%p => keyval=%u, keycode=%u, mods=%d -> %s",
					// TODO: __FUNCTION__,
					// TODO: G_OBJECT_TYPE_NAME(self), self,
					// TODO: inKeyval,
					// TODO: inKeycode,
					// TODO: inModifierState,
					// TODO: handled==GDK_EVENT_STOP ? "stop" : "propagate");
		// TODO: if(handled==GDK_EVENT_STOP) return(GDK_EVENT_STOP);
	// TODO: }

	/* If we get here, no one has handled this event so let GTK do it */
	return(GDK_EVENT_PROPAGATE);
}

/* The application's theme was changed */
static void _xfdashboard_stage_on_application_theme_changed(XfdashboardStage *self,
															XfdashboardTheme *inTheme,
															gpointer inUserData)
{
	XfdashboardStagePrivate				*priv;
	XfdashboardThemeLayout				*themeLayout;
	GList								*interfaces;
	XfdashboardStageThemeInterfaceData	*interface;
	GList								*iter;
	GList								*monitors;
	XfdashboardWindowTrackerMonitor		*monitor;
	GtkWidget							*child;
	GObject								*focusObject;
	guint								i;
	gboolean							reselectFocusOnResume;

	g_return_if_fail(XFDASHBOARD_IS_STAGE(self));
	g_return_if_fail(XFDASHBOARD_IS_THEME(inTheme));
	g_return_if_fail(XFDASHBOARD_IS_CORE(inUserData));

	priv=self->priv;

	/* Get theme layout */
	themeLayout=xfdashboard_theme_get_layout(inTheme);

	/* Create interface for each monitor if multiple monitors are supported */
	interfaces=NULL;
	if(xfdashboard_window_tracker_supports_multiple_monitors(priv->windowTracker))
	{
		monitors=xfdashboard_window_tracker_get_monitors(priv->windowTracker);
		for(iter=monitors; iter; iter=g_list_next(iter))
		{
			/* Get monitor */
			monitor=XFDASHBOARD_WINDOW_TRACKER_MONITOR(iter->data);

			/* Get interface  */
			if(xfdashboard_window_tracker_monitor_is_primary(monitor))
			{
				/* Get interface for primary monitor */
				interface=_xfdashboard_stage_theme_interface_data_new();
				interface->widget=xfdashboard_theme_layout_build_interface(themeLayout,
																			XFDASHBOARD_THEME_LAYOUT_PRIMARY,
																			XFDASHBOARD_THEME_LAYOUT_BUILD_GET_FOCUSABLES, &interface->focusables,
																			XFDASHBOARD_THEME_LAYOUT_BUILD_GET_SELECTED_FOCUS, &interface->focus,
																			-1);
				if(!interface->widget)
				{
					g_critical("Could not build interface '%s' from theme '%s'",
								XFDASHBOARD_THEME_LAYOUT_PRIMARY,
								xfdashboard_theme_get_theme_name(inTheme));

					/* Release allocated resources */
					_xfdashboard_stage_theme_interface_data_free(interface);
					g_list_free_full(interfaces, (GDestroyNotify)_xfdashboard_stage_theme_interface_data_free);

					return;
				}

				if(!XFDASHBOARD_IS_SCENE(interface->widget))
				{
					g_critical("Interface '%s' from theme '%s' must be a widget of type %s",
								XFDASHBOARD_THEME_LAYOUT_PRIMARY,
								xfdashboard_theme_get_theme_name(inTheme),
								g_type_name(XFDASHBOARD_TYPE_SCENE));

					/* Release allocated resources */
					_xfdashboard_stage_theme_interface_data_free(interface);
					g_list_free_full(interfaces, (GDestroyNotify)_xfdashboard_stage_theme_interface_data_free);

					return;
				}
			}
				else
				{
					/* Get interface for non-primary monitors. If no interface
					 * is defined in theme then create an empty interface.
					 */
					interface=_xfdashboard_stage_theme_interface_data_new();
					interface->widget=xfdashboard_theme_layout_build_interface(themeLayout,
																				XFDASHBOARD_THEME_LAYOUT_SECONDARY,
																				XFDASHBOARD_THEME_LAYOUT_BUILD_GET_FOCUSABLES, &interface->focusables,
																				XFDASHBOARD_THEME_LAYOUT_BUILD_GET_SELECTED_FOCUS, &interface->focus,
																				-1);
					if(!interface->widget)
					{
						interface->widget=xfdashboard_scene_new();
					}

					if(!XFDASHBOARD_IS_SCENE(interface->widget))
					{
						g_critical("Interface '%s' from theme '%s' must be a widget of type %s",
									XFDASHBOARD_THEME_LAYOUT_SECONDARY,
									xfdashboard_theme_get_theme_name(inTheme),
									g_type_name(XFDASHBOARD_TYPE_SCENE));

						/* Release allocated resources */
						_xfdashboard_stage_theme_interface_data_free(interface);
						g_list_free_full(interfaces, (GDestroyNotify)_xfdashboard_stage_theme_interface_data_free);

						return;
					}
				}

			/* Set monitor at interface */
			xfdashboard_scene_set_monitor(XFDASHBOARD_SCENE(interface->widget), monitor);

			/* Add interface to list of interfaces */
			interfaces=g_list_prepend(interfaces, interface);
		}
	}
		/* Otherwise create only a primary scene and set no monitor because no
		 * one is available if multiple monitors are not supported.
		 */
		else
		{
			/* Get interface for primary monitor */
			interface=_xfdashboard_stage_theme_interface_data_new();
			interface->widget=xfdashboard_theme_layout_build_interface(themeLayout,
																		XFDASHBOARD_THEME_LAYOUT_PRIMARY,
																		XFDASHBOARD_THEME_LAYOUT_BUILD_GET_FOCUSABLES, &interface->focusables,
																		XFDASHBOARD_THEME_LAYOUT_BUILD_GET_SELECTED_FOCUS, &interface->focus,
																		-1);
			if(!interface->widget)
			{
				g_critical("Could not build interface '%s' from theme '%s'",
							XFDASHBOARD_THEME_LAYOUT_PRIMARY,
							xfdashboard_theme_get_theme_name(inTheme));

				/* Release allocated resources */
				_xfdashboard_stage_theme_interface_data_free(interface);
				g_list_free_full(interfaces, (GDestroyNotify)_xfdashboard_stage_theme_interface_data_free);

				return;
			}

			if(!XFDASHBOARD_IS_SCENE(interface->widget))
			{
				g_critical("Interface '%s' from theme '%s' must be a widget of type %s",
							XFDASHBOARD_THEME_LAYOUT_PRIMARY,
							xfdashboard_theme_get_theme_name(inTheme),
							g_type_name(XFDASHBOARD_TYPE_SCENE));

				/* Release allocated resources */
				_xfdashboard_stage_theme_interface_data_free(interface);
				g_list_free_full(interfaces, (GDestroyNotify)_xfdashboard_stage_theme_interface_data_free);

				return;
			}

			/* Add interface to list of interfaces */
			interfaces=g_list_prepend(interfaces, interface);

			XFDASHBOARD_DEBUG(self, ACTOR, "Creating primary interface only because of no support for multiple monitors");
		}

	/* Destroy all interfaces from stage.
	 * There is no need to reset pointer variables to quicklaunch, searchbox etc.
	 * because they should be set NULL to by calling _xfdashboard_stage_reset_reference_on_destroy
	 * when stage widget was destroyed.
	 */
	child=gtk_widget_get_first_child(GTK_WIDGET(self));
	while(child)
	{
		GtkWidget 						*nextChild;

		/* Get next child now as the currently iterated child may be destroyed
		 * and getting next child will not work anymore.
		 */
		nextChild=gtk_widget_get_next_sibling(child);

		/* Destroy child if it is a scene */
		if(XFDASHBOARD_IS_SCENE(child)) gtk_widget_unparent(child);

		/* Move to next child */
		child=nextChild;
	}

	/* Add all new interfaces to stage */
	for(iter=interfaces; iter; iter=g_list_next(iter))
	{
		/* Get interface to add to stage */
		interface=(XfdashboardStageThemeInterfaceData*)(iter->data);
		if(!interface) continue;

		/* Check for interface widget to add to stage */
		if(!interface->widget) continue;

		/* Add interface to stage */
		xfdashboard_actor_insert_child_after(XFDASHBOARD_ACTOR(self), interface->widget, NULL);

		/* Only check for single primary scene */
		monitor=xfdashboard_scene_get_monitor(XFDASHBOARD_SCENE(interface->widget));
		if(!monitor || xfdashboard_window_tracker_monitor_is_primary(monitor))
		{
			/* Remember primary interface */
			if(!priv->primaryScene)
			{
				priv->primaryScene=interface->widget;
				g_object_add_weak_pointer(G_OBJECT(priv->primaryScene), &priv->primaryScene);
			}
				else g_critical("Invalid multiple scenes for primary monitor");
		}

		/* Register focusable widgets at focus manager */
g_message("%s: Got %u focusables to register", __FUNCTION__, interface->focusables ? interface->focusables->len : 0);
		if(interface->focusables)
		{
			for(i=0; i<interface->focusables->len; i++)
			{
				/* Get widget to register at focus manager */
				focusObject=G_OBJECT(g_ptr_array_index(interface->focusables, i));
				if(!focusObject) continue;

				/* Check that widget is focusable */
				if(!XFDASHBOARD_IS_FOCUSABLE(focusObject))
				{
					g_warning("Object %s is not focusable and cannot be registered.",
								G_OBJECT_TYPE_NAME(focusObject));
					continue;
				}

				/* Register widget at focus manager */
				xfdashboard_focus_manager_register(priv->focusManager,
													XFDASHBOARD_FOCUSABLE(focusObject));
				XFDASHBOARD_DEBUG(self, ACTOR,
									"Registered widget %s of interface with ID '%s' at focus manager",
									G_OBJECT_TYPE_NAME(focusObject),
									gtk_widget_get_name(interface->widget));
g_message("%s: Registered widget %s of interface with ID '%s' at focus manager", __FUNCTION__, G_OBJECT_TYPE_NAME(focusObject), gtk_widget_get_name(interface->widget));
			}
		}

		/* Move focus to selected widget or remember widget focus to set it 
		 * later but only if selected widget is a focusable widget and is
		 * registered to focus manager.
		 */
		if(interface->focus &&
			XFDASHBOARD_IS_FOCUSABLE(interface->focus) &&
			xfdashboard_focus_manager_is_registered(priv->focusManager, XFDASHBOARD_FOCUSABLE(interface->focus)))
		{
			/* If widget can be focused then move focus to widget ... */
			if(xfdashboard_focusable_can_focus(XFDASHBOARD_FOCUSABLE(interface->focus)))
			{
				xfdashboard_focus_manager_set_focus(priv->focusManager, XFDASHBOARD_FOCUSABLE(interface->focus));
				XFDASHBOARD_DEBUG(self, ACTOR,
									"Moved focus to widget %s of interface with ID '%s'",
									G_OBJECT_TYPE_NAME(interface->focus),
									gtk_widget_get_name(interface->widget));
g_message("%s: Moved focus to widget %s of interface with ID '%s'", __FUNCTION__, G_OBJECT_TYPE_NAME(focusObject), gtk_widget_get_name(interface->widget));

				/* Determine if user (also) requests to reselect focus on resume
				 * because then remember the actor to focus, to move the focus
				 * each time the stage window gets shown after it was hidden.
				 */
				reselectFocusOnResume=xfdashboard_settings_get_reselect_theme_focus_on_resume(priv->settings);
				if(reselectFocusOnResume)
				{
					priv->focusActorOnShow=XFDASHBOARD_FOCUSABLE(interface->focus);
					g_object_add_weak_pointer(G_OBJECT(priv->focusActorOnShow), &priv->focusActorOnShow);

					XFDASHBOARD_DEBUG(self, ACTOR,
										"Will move focus to widget %s of interface with ID '%s' any time the stage gets visible",
										G_OBJECT_TYPE_NAME(interface->focus),
										gtk_widget_get_name(interface->widget));
g_message("%s: Will move focus to widget %s of interface with ID '%s' any time the stage gets visible", __FUNCTION__, G_OBJECT_TYPE_NAME(focusObject), gtk_widget_get_name(interface->widget));
				}
			}
				/* ... otherwise if stage is not visible, remember the widget
				 * to focus to move the focus to it as soon as stage is
				 * visible ...
				 */
				else if(!gtk_widget_is_visible(GTK_WIDGET(self)))
				{
					priv->focusActorOnShow=XFDASHBOARD_FOCUSABLE(interface->focus);
					g_object_add_weak_pointer(G_OBJECT(priv->focusActorOnShow), &priv->focusActorOnShow);

					XFDASHBOARD_DEBUG(self, ACTOR,
										"Cannot move focus to widget %s of interface with ID '%s' but will try again when stage is visible",
										G_OBJECT_TYPE_NAME(interface->focus),
										gtk_widget_get_name(interface->widget));
g_message("%s: Cannot move focus to widget %s of interface with ID '%s' but will try again when stage is visible", __FUNCTION__, G_OBJECT_TYPE_NAME(focusObject), gtk_widget_get_name(interface->widget));
				}
				/* ... otherwise just show a debug message */
				else
				{
					XFDASHBOARD_DEBUG(self, ACTOR,
										"Cannot move focus to widget %s of interface with ID '%s' because actor cannot be focused",
										G_OBJECT_TYPE_NAME(interface->focus),
										gtk_widget_get_name(interface->widget));
g_message("%s: Cannot move focus to widget %s of interface with ID '%s' because actor cannot be focused", __FUNCTION__, G_OBJECT_TYPE_NAME(focusObject), gtk_widget_get_name(interface->widget));
				}
		}
			else
			{
				XFDASHBOARD_DEBUG(self, ACTOR, "Cannot move focus to any widget because no one was selected in theme");
g_message("%s: Cannot move focus to any widget because no one was selected in theme", __FUNCTION__);
			}
	}

	/* Release allocated resources */
	g_list_free_full(interfaces, (GDestroyNotify)_xfdashboard_stage_theme_interface_data_free);

	/* Set focus */
	_xfdashboard_stage_set_focus(self);
}

/* Primary monitor changed */
static void _xfdashboard_stage_on_primary_monitor_changed(XfdashboardStage *self,
															XfdashboardWindowTrackerMonitor *inOldMonitor,
															XfdashboardWindowTrackerMonitor *inNewMonitor,
															gpointer inUserData)
{
	XfdashboardStagePrivate				*priv;
	XfdashboardScene					*oldScene;
	XfdashboardWindowTrackerMonitor		*oldMonitor;
	GtkWidget							*child;

	g_return_if_fail(XFDASHBOARD_IS_STAGE(self));
	g_return_if_fail(!inOldMonitor || XFDASHBOARD_IS_WINDOW_TRACKER_MONITOR(inOldMonitor));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_MONITOR(inNewMonitor));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER(inUserData));

	priv=self->priv;

	/* If we do not have a primary scene yet do nothing */
	if(!priv->primaryScene) return;

	/* If primary scene has already new monitor set do nothing */
	oldMonitor=xfdashboard_scene_get_monitor(XFDASHBOARD_SCENE(priv->primaryScene));
	if(oldMonitor==inNewMonitor) return;

	/* Find scene currently using the new primary monitor */
	oldScene=NULL;

	for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); !oldScene && child; child=gtk_widget_get_next_sibling(child))
	{
		XfdashboardScene				*scene;

		/* Check for scene */
		if(!XFDASHBOARD_IS_SCENE(child)) continue;

		/* Get scene */
		scene=XFDASHBOARD_SCENE(child);

		/* Check if scene is using new primary monitor then remember it */
		if(xfdashboard_scene_get_monitor(scene)==inNewMonitor)
		{
			oldScene=scene;
		}
	}

	/* Set old primary monitor at scene which is using new primary monitor */
	if(oldScene)
	{
		/* Set old monitor at found scene */
		xfdashboard_scene_set_monitor(oldScene, oldMonitor);
	}

	/* Set new primary monitor at primary scene */
	xfdashboard_scene_set_monitor(XFDASHBOARD_SCENE(priv->primaryScene), inNewMonitor);
	XFDASHBOARD_DEBUG(self, ACTOR,
						"Primary monitor changed from %d to %d",
						xfdashboard_window_tracker_monitor_get_number(oldMonitor),
						xfdashboard_window_tracker_monitor_get_number(inNewMonitor));
}

/* Check if window is a desktop window for the monitor of the scene where this
 * actor is placed on and set up background image layer to show desktop window.
 */
static gboolean _xfdashboard_stage_set_desktop_window(XfdashboardStage *self,
														XfdashboardWindowTrackerWindow *inWindow)
{
	XfdashboardStagePrivate				*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_STAGE(self), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(inWindow), FALSE);

	priv=self->priv;

	/* Check if window is a desktop window */
	if(!(xfdashboard_window_tracker_window_get_state(inWindow) & XFDASHBOARD_WINDOW_TRACKER_WINDOW_STATE_DESKTOP))
	{
		XFDASHBOARD_DEBUG(self, ACTOR,
							"Cannot set desktop window for stage as window '%s' is not a desktop window",
							xfdashboard_window_tracker_window_get_name(inWindow));
		return(FALSE);
	}

	/* If we get here, we found the desktop window so set up background image
	 * layer and show it.
	 */
	xfdashboard_live_window_simple_set_window(XFDASHBOARD_LIVE_WINDOW_SIMPLE(priv->backgroundImageLayer), inWindow);
	gtk_widget_set_visible(priv->backgroundImageLayer, TRUE);

	XFDASHBOARD_DEBUG(self, ACTOR,
						"Set desktop window '%s' at background of stage",
						xfdashboard_window_tracker_window_get_name(inWindow));

	return(TRUE);
}

/* Clean up background image layer and clean up any allocated resources of it */
static void _xfdashboard_stage_unset_desktop_window(XfdashboardStage *self)
{
	XfdashboardStagePrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_STAGE(self));

	priv=self->priv;

	/* Unset and hide background image layer */
	xfdashboard_live_window_simple_set_window(XFDASHBOARD_LIVE_WINDOW_SIMPLE(priv->backgroundImageLayer), NULL);
	gtk_widget_set_visible(priv->backgroundImageLayer, FALSE);

	/* Disconnect signal handlers */
	if(priv->desktopWindowOpenedSignalID)
	{
		g_signal_handler_disconnect(priv->windowTracker, priv->desktopWindowOpenedSignalID);
		priv->desktopWindowOpenedSignalID=0;
	}
}

/* A window was created
 * Check if window opened is desktop background window
 */
static void _xfdashboard_stage_on_desktop_window_opened(XfdashboardStage *self,
														XfdashboardWindowTrackerWindow *inWindow,
														gpointer inUserData)
{
	XfdashboardStagePrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_STAGE(self));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(inWindow));

	priv=self->priv;

	/* Check if window is the desktop window we want by trying to set the window
	 * as desktop window.
	 */
	if(_xfdashboard_stage_set_desktop_window(self, inWindow))
	{
		/* Disconnect signal handlers */
		if(priv->desktopWindowOpenedSignalID)
		{
			g_signal_handler_disconnect(priv->windowTracker, priv->desktopWindowOpenedSignalID);
			priv->desktopWindowOpenedSignalID=0;
		}

		XFDASHBOARD_DEBUG(self, ACTOR,
							"Found desktop window for stage with signal 'window-opened', disconnected signal handler");
	}
}

/* A monitor was added */
static void _xfdashboard_stage_on_monitor_added(XfdashboardStage *self,
												XfdashboardWindowTrackerMonitor *inMonitor,
												gpointer inUserData)
{
	GtkWidget					*interface;
	XfdashboardTheme			*theme;
	XfdashboardThemeLayout		*themeLayout;
	XfdashboardWindowTracker	*windowTracker;

	g_return_if_fail(XFDASHBOARD_IS_STAGE(self));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_MONITOR(inMonitor));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER(inUserData));

	windowTracker=XFDASHBOARD_WINDOW_TRACKER(inUserData);

	/* Get theme and theme layout */
	theme=xfdashboard_core_get_theme();
	themeLayout=xfdashboard_theme_get_layout(theme);

	/* Create interface for non-primary monitors. If no interface is defined in theme
	* then create an empty interface.
	*/
	interface=xfdashboard_theme_layout_build_interface(themeLayout, XFDASHBOARD_THEME_LAYOUT_SECONDARY);
	if(!interface) interface=xfdashboard_scene_new();

	if(!XFDASHBOARD_IS_SCENE(interface))
	{
		g_critical("Interface '%s' from theme '%s' must be an actor of type %s",
					XFDASHBOARD_THEME_LAYOUT_SECONDARY,
					xfdashboard_theme_get_theme_name(theme),
					g_type_name(XFDASHBOARD_TYPE_SCENE));
		return;
	}

	/* Set monitor at interface */
	xfdashboard_scene_set_monitor(XFDASHBOARD_SCENE(interface), inMonitor);

	/* Add interface to stage */
	xfdashboard_actor_insert_child_after(XFDASHBOARD_ACTOR(self), interface, NULL);
	XFDASHBOARD_DEBUG(self, ACTOR,
						"Added scene for new monitor %d",
						xfdashboard_window_tracker_monitor_get_number(inMonitor));

	/* If monitor added is the primary monitor then swap now the scene */
	if(xfdashboard_window_tracker_monitor_is_primary(inMonitor))
	{
		_xfdashboard_stage_on_primary_monitor_changed(self, NULL, inMonitor, windowTracker);
	}
}

/* A monitor was removed */
static void _xfdashboard_stage_on_monitor_removed(XfdashboardStage *self,
													XfdashboardWindowTrackerMonitor *inMonitor,
													gpointer inUserData)
{
	GtkWidget					*child;
	GtkWidget					*nextChild;
	XfdashboardWindowTracker	*windowTracker;

	g_return_if_fail(XFDASHBOARD_IS_STAGE(self));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_MONITOR(inMonitor));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER(inUserData));

	windowTracker=XFDASHBOARD_WINDOW_TRACKER(inUserData);

	/* If monitor removed is the primary monitor, swap primary interface to
	 * first scene to keep it alive. We should afterward receive a signal that
	 * primary monitor has changed, then the primary interface will be set to
	 * its right place.
	 */
	if(xfdashboard_window_tracker_monitor_is_primary(inMonitor))
	{
		XfdashboardWindowTrackerMonitor*        firstMonitor;

		/* Get first monitor */
		firstMonitor=xfdashboard_window_tracker_get_monitor_by_number(windowTracker, 0);

		/* Swap primary monitor to scene */
		_xfdashboard_stage_on_primary_monitor_changed(self, inMonitor, firstMonitor, windowTracker);
	}



	/* Iterate through scenes and look up the one for removed monitor to destroy
	 * them.
	 */
	for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=nextChild)
	{
		/* Get next widget now because if the currently iterated widget is not
		 * a or we will destroy this widget, then there will be no next widget.
		 */
		nextChild=gtk_widget_get_next_sibling(child);

		/* Check for scene */
		if(!XFDASHBOARD_IS_SCENE(child)) continue;

		/* If scene is the one for the monitor removed, destroy it */
		if(xfdashboard_scene_get_monitor(XFDASHBOARD_SCENE(child))==inMonitor)
		{
			gtk_widget_unparent(child);
			XFDASHBOARD_DEBUG(self, ACTOR,
								"Removed scene for removed monitor %d",
								xfdashboard_window_tracker_monitor_get_number(inMonitor));
		}
	}
}


/* IMPLEMENTATION: XfdashboardActor */

/* Allocate position and size of actor and its children */
static void _xfdashboard_stage_allocate(XfdashboardActor *inActor,
										const GtkAllocation *inAllocation,
										gint inBaseline)
{
	XfdashboardStage					*self;
	XfdashboardStagePrivate				*priv;
	gint								screenWidth, screenHeight;
	gfloat								scaleWidth, scaleHeight;
	GtkWidget							*child;
	XfdashboardWindowTrackerMonitor		*monitor;
	GtkAllocation						sceneAllocation;

	g_return_if_fail(XFDASHBOARD_IS_STAGE(inActor));
	g_return_if_fail(inAllocation!=NULL);
	g_return_if_fail(inBaseline>=-1);

	self=XFDASHBOARD_STAGE(inActor);
	priv=self->priv;

	/* Get desktop screen size */
	xfdashboard_window_tracker_get_screen_size(priv->windowTracker, &screenWidth, &screenHeight);

	/* The desktop screen size is the preferred size of the stage. Calculate
	 * scale factor to get scaled position and size for each scene.
	 */
	scaleWidth=(gfloat)inAllocation->width/ (gfloat)screenWidth;
	scaleHeight=(gfloat)inAllocation->height / (gfloat)screenHeight;

	/* Iterate through all scenes, get their preferred position and size, scale
	 * them to get new scaled position and size and allocate them.
	 */
	for(child=gtk_widget_get_first_child(GTK_WIDGET(inActor)); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Skip non-scene actors */
		if(!XFDASHBOARD_IS_SCENE(child)) continue;

		/* Get monitor of scene, get its position and size, scale them. But
		 * if scene has no monitor, use allocation instead as it is scaled
		 * already.
		 */
		monitor=xfdashboard_scene_get_monitor(XFDASHBOARD_SCENE(child));
		if(monitor)
		{
			/* Get position and size of monitor */
			xfdashboard_window_tracker_monitor_get_geometry(monitor,
															&sceneAllocation.x,
															&sceneAllocation.y,
															&sceneAllocation.width,
															&sceneAllocation.height);

			/* Scale position and size for scene */
			sceneAllocation.x*=scaleWidth;
			sceneAllocation.y*=scaleHeight;
			sceneAllocation.width*=scaleWidth;
			sceneAllocation.height*=scaleHeight;
		}
			else
			{
				/* Use (already scaled) allocation for scene */
				sceneAllocation.x=inAllocation->x;
				sceneAllocation.y=inAllocation->y;
				sceneAllocation.width=inAllocation->width;
				sceneAllocation.height=inAllocation->height;
			}

		/* Set new allocation of scene */
		gtk_widget_size_allocate(child, &sceneAllocation, inBaseline);
	}
}

/* Get preferred height */
static void _xfdashboard_stage_get_preferred_height(XfdashboardActor *inActor,
													gint inForWidth,
													gint *outMinHeight,
													gint *outNaturalHeight)
{
	XfdashboardStage				*self;
	XfdashboardStagePrivate			*priv;
	gint							minHeight;
	gint							width, height;

	g_return_if_fail(XFDASHBOARD_IS_STAGE(inActor));

	self=XFDASHBOARD_STAGE(inActor);
	priv=self->priv;

	/* Set up default values */
	width=height=0;
	minHeight=1;

	/* Get desktop screen size */
	xfdashboard_window_tracker_get_screen_size(priv->windowTracker, &width, &height);

	/* If a width is provided, scale desktop screen size */
	if(inForWidth>0)
	{
		height=((gfloat)inForWidth/(gfloat)width)*height;
	}

	/* Store sizes computed */
	if(outMinHeight) *outMinHeight=1;
	if(outNaturalHeight) *outNaturalHeight=MAX(minHeight, height);
}

/* Get preferred width */
static void _xfdashboard_stage_get_preferred_width(XfdashboardActor *inActor,
													gint inForHeight,
													gint *outMinWidth,
													gint *outNaturalWidth)
{
	XfdashboardStage				*self;
	XfdashboardStagePrivate			*priv;
	gint							minWidth;
	gint							width, height;

	g_return_if_fail(XFDASHBOARD_IS_STAGE(inActor));

	self=XFDASHBOARD_STAGE(inActor);
	priv=self->priv;

	/* Set up default values */
	width=height=0;
	minWidth=1;

	/* Get desktop screen size */
	xfdashboard_window_tracker_get_screen_size(priv->windowTracker, &width, &height);

	/* If a height is provided, scale desktop screen size */
	if(inForHeight>0)
	{
		width=((gfloat)inForHeight/(gfloat)height)*width;
	}

	/* Store sizes computed */
	if(outMinWidth) *outMinWidth=1;
	if(outNaturalWidth) *outNaturalWidth=MAX(minWidth, width);
}


/* IMPLEMENTATION: GtkWidget */

/* The widget got a new root */
static void _xfdashboard_stage_root(GtkWidget *inWidget)
{
	GtkRoot			*root;

	g_return_if_fail(XFDASHBOARD_IS_STAGE(inWidget));

	/* Chain up to set root for widget */
	GTK_WIDGET_CLASS(xfdashboard_stage_parent_class)->root(inWidget);

	/* Set focus of root to this actor */
	root=gtk_widget_get_root(inWidget);
	gtk_root_set_focus(root, inWidget);
}

/* The widget will be mapped */
static void _xfdashboard_stage_map(GtkWidget *inWidget)
{
	g_return_if_fail(XFDASHBOARD_IS_STAGE(inWidget));

	/* Chain up to call default map function first */
	GTK_WIDGET_CLASS(xfdashboard_stage_parent_class)->map(inWidget);

	/* Set focus */
	_xfdashboard_stage_set_focus(XFDASHBOARD_STAGE(inWidget));
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_stage_dispose(GObject *inObject)
{
	XfdashboardStage			*self=XFDASHBOARD_STAGE(inObject);
	XfdashboardStagePrivate		*priv=self->priv;

	/* Release allocated resources */
	if(priv->backgroundImageLayer)
	{
		gtk_widget_unparent(priv->backgroundImageLayer);
		priv->backgroundImageLayer=NULL;
	}

	if(priv->focusManager)
	{
		g_object_unref(priv->focusManager);
		priv->focusManager=NULL;
	}

	if(priv->windowTracker)
	{
		g_signal_handlers_disconnect_by_data(priv->windowTracker, self);
		g_object_unref(priv->windowTracker);
		priv->windowTracker=NULL;
	}

	if(priv->primaryScene)
	{
		gtk_widget_unparent(priv->primaryScene);
		priv->primaryScene=NULL;
	}

	if(priv->settings)
	{
		g_object_unref(priv->settings);
		priv->settings=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_stage_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_stage_set_property(GObject *inObject,
											guint inPropID,
											const GValue *inValue,
											GParamSpec *inSpec)
{
	XfdashboardStage			*self=XFDASHBOARD_STAGE(inObject);

	switch(inPropID)
	{
		case PROP_BACKGROUND_IMAGE_TYPE:
			xfdashboard_stage_set_background_image_type(self, g_value_get_enum(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_stage_get_property(GObject *inObject,
											guint inPropID,
											GValue *outValue,
											GParamSpec *inSpec)
{
	XfdashboardStage			*self=XFDASHBOARD_STAGE(inObject);
	XfdashboardStagePrivate		*priv=self->priv;

	switch(inPropID)
	{
		case PROP_BACKGROUND_IMAGE_TYPE:
			g_value_set_enum(outValue, priv->backgroundType);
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
static void xfdashboard_stage_class_init(XfdashboardStageClass *klass)
{
	XfdashboardActorClass			*actorClass=XFDASHBOARD_ACTOR_CLASS(klass);
	GtkWidgetClass					*widgetClass=GTK_WIDGET_CLASS(klass);
	GObjectClass					*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	actorClass->allocate=_xfdashboard_stage_allocate;
	actorClass->get_preferred_height=_xfdashboard_stage_get_preferred_height;
	actorClass->get_preferred_width=_xfdashboard_stage_get_preferred_width;
	// TODO: actorClass->show=_xfdashboard_stage_show;

	widgetClass->map=_xfdashboard_stage_map;
	widgetClass->root=_xfdashboard_stage_root;

	gobjectClass->dispose=_xfdashboard_stage_dispose;
	gobjectClass->set_property=_xfdashboard_stage_set_property;
	gobjectClass->get_property=_xfdashboard_stage_get_property;

	/* Define properties */
	XfdashboardStageProperties[PROP_BACKGROUND_IMAGE_TYPE]=
		g_param_spec_enum("background-image-type",
							"Background image type",
							"Background image type",
							XFDASHBOARD_TYPE_STAGE_BACKGROUND_IMAGE_TYPE,
							XFDASHBOARD_STAGE_BACKGROUND_IMAGE_TYPE_NONE,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/* Define signals */
	XfdashboardStageSignals[SIGNAL_RAW_EVENT]=
		g_signal_new("raw-event",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						0,
						g_signal_accumulator_true_handled,
						NULL,
						_xfdashboard_marshal_BOOLEAN__POINTER,
						G_TYPE_BOOLEAN,
						1,
						/* TODO: Correctly the parameter type GDK_TYPE_EVENT
						 *       must be set instead of G_TYPE_POINTER, but the
						 *       generic marshaler is not able to extract a
						 *       pointer as the GValue will not hold a pointer
						 *       and also not an object, a long etc. Either keep
						 *       G_TYPE_POINTER or set a special VA marshaler
						 *       with g_signal_set_va_marshaller(....) which
						 *       could enforce a pointer. See signal "event"
						 *       in gtk_event_controller_legacy_class_init().
						 */
						G_TYPE_POINTER);

	// TODO: XfdashboardStageSignals[SIGNAL_ACTOR_CREATED]=
		// TODO: g_signal_new("actor-created",
						// TODO: G_TYPE_FROM_CLASS(klass),
						// TODO: G_SIGNAL_RUN_LAST,
						// TODO: G_STRUCT_OFFSET(XfdashboardStageClass, actor_created),
						// TODO: NULL,
						// TODO: NULL,
						// TODO: g_cclosure_marshal_VOID__OBJECT,
						// TODO: G_TYPE_NONE,
						// TODO: 1,
						// TODO: CLUTTER_TYPE_ACTOR);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_stage_init(XfdashboardStage *self)
{
	XfdashboardStagePrivate				*priv;
	XfdashboardCore						*core;
	GtkEventController					*controller;
	GList								*monitors;
	GList								*iter;
	XfdashboardWindowTrackerMonitor		*monitor;

	priv=self->priv=xfdashboard_stage_get_instance_private(self);

	/* Set default values */
	priv->backgroundType=XFDASHBOARD_STAGE_BACKGROUND_IMAGE_TYPE_NONE;
	priv->primaryScene=NULL;
	priv->focusActorOnShow=NULL;

	/* Set up this actor to be one of the very few widgets which can be focused
	 * by Gtk. Also try to grab the focus although it must be impossible because
	 * this widget is initialized and no parent was set yet. Therefore the
	 * virtual function GtkWidget.root() is overidden.
	 */
	gtk_widget_set_can_focus(GTK_WIDGET(self), TRUE);
	gtk_widget_set_focusable(GTK_WIDGET(self), TRUE);
	gtk_widget_grab_focus(GTK_WIDGET(self));

	/* Create background actors but order of adding background children is important */
	priv->backgroundImageLayer=xfdashboard_live_window_simple_new();
	gtk_widget_set_visible(priv->backgroundImageLayer, FALSE);
	xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), priv->backgroundImageLayer);

	/* Connect signal to core */
	core=xfdashboard_core_get_default();
	// TODO: g_signal_connect_swapped(core,
								// TODO: "suspend",
								// TODO: G_CALLBACK(_xfdashboard_stage_on_application_suspend),
								// TODO: self);

	// TODO: g_signal_connect_swapped(core,
								// TODO: "resume",
								// TODO: G_CALLBACK(_xfdashboard_stage_on_application_resume),
								// TODO: self);

	g_signal_connect_swapped(core,
								"theme-changed",
								G_CALLBACK(_xfdashboard_stage_on_application_theme_changed),
								self);

	/* Get focus manager but take an extra reference because it is saved as
	 * instance variable.
	 */
	priv->focusManager=xfdashboard_core_get_focus_manager();
	g_object_ref(priv->focusManager);

	/* Get window tracker but take an extra reference because it is saved as
	 * instance variable and connect signals.
	 */
	priv->windowTracker=xfdashboard_core_get_window_tracker();
	g_object_ref(priv->windowTracker);

	g_signal_connect_swapped(priv->windowTracker,
								"monitor-added",
								G_CALLBACK(_xfdashboard_stage_on_monitor_added),
								self);
	g_signal_connect_swapped(priv->windowTracker,
								"monitor-removed",
								G_CALLBACK(_xfdashboard_stage_on_monitor_removed),
								self);
	g_signal_connect_swapped(priv->windowTracker,
								"primary-monitor-changed",
								G_CALLBACK(_xfdashboard_stage_on_primary_monitor_changed),
								self);

	/* Get settings but take an extra reference because it is saved as instance
	 * variable.
	 */
	priv->settings=xfdashboard_core_get_settings();
	g_object_ref(priv->settings);

	/* Capture key events */
	controller=gtk_event_controller_legacy_new();
	gtk_event_controller_set_propagation_limit(controller, GTK_LIMIT_NONE);
	gtk_event_controller_set_propagation_phase(controller, GTK_PHASE_CAPTURE);
	gtk_widget_add_controller(GTK_WIDGET(self), controller);
	g_signal_connect_swapped(controller,
								"event",
								G_CALLBACK(_xfdashboard_stage_on_raw_event),
								self);

	controller=gtk_event_controller_key_new();
	gtk_event_controller_set_propagation_phase(controller, GTK_PHASE_CAPTURE);
	gtk_widget_add_controller(GTK_WIDGET(self), controller);
	g_signal_connect_swapped(controller,
								"key-pressed",
								G_CALLBACK(_xfdashboard_stage_on_key_event),
								self);
	g_signal_connect_swapped(controller,
								"key-released",
								G_CALLBACK(_xfdashboard_stage_on_key_event),
								self);

	// TODO: /* Create scene for primary monitor */
	// TODO: monitor=xfdashboard_window_tracker_get_primary_monitor(priv->windowTracker);
	// TODO: if(monitor)
	// TODO: {
		// TODO: _xfdashboard_stage_on_monitor_added(self, monitor, priv->windowTracker);
	// TODO: }

	// TODO: /* Create scenes for each secondary monitor */
	// TODO: monitors=xfdashboard_window_tracker_get_monitors(priv->windowTracker);
	// TODO: for(iter=monitors; iter; iter=g_list_next(iter))
	// TODO: {
		// TODO: /* Skip invalid monitor objects */
		// TODO: if(!XFDASHBOARD_IS_WINDOW_TRACKER_MONITOR(iter->data)) continue;

		// TODO: /* Get monitor but skip it if it is a primary monitr */
		// TODO: monitor=XFDASHBOARD_WINDOW_TRACKER_MONITOR(iter->data);
		// TODO: if(xfdashboard_window_tracker_monitor_is_primary(monitor)) continue;

		// TODO: /* Create scene for monitor */
		// TODO: _xfdashboard_stage_on_monitor_added(self, monitor, priv->windowTracker);
	// TODO: }
}

/**
 * xfdashboard_stage_get_background_image_type:
 * @self: A #XfdashboardStage
 *
 * Returns the background type set at @self.
 *
 * Returns: The background type of type #XfdashboardStageBackgroundImageType
 */
XfdashboardStageBackgroundImageType xfdashboard_stage_get_background_image_type(XfdashboardStage *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_STAGE(self), XFDASHBOARD_STAGE_BACKGROUND_IMAGE_TYPE_NONE);

	return(self->priv->backgroundType);
}

/**
 * xfdashboard_stage_set_background_image_type:
 * @self: A #XfdashboardStage
 * @inType: A #XfdashboardStageBackgroundImageType
 *
 * Sets the background type to @inType at @self.
 */
void xfdashboard_stage_set_background_image_type(XfdashboardStage *self, XfdashboardStageBackgroundImageType inType)
{
	XfdashboardStagePrivate				*priv;

	g_return_if_fail(XFDASHBOARD_IS_STAGE(self));
	g_return_if_fail(inType<=XFDASHBOARD_STAGE_BACKGROUND_IMAGE_TYPE_DESKTOP);

	priv=self->priv;

	/* Set value if changed */
	if(priv->backgroundType!=inType)
	{
		/* Set value */
		priv->backgroundType=inType;

		/* Set up background actor depending on type */
		switch(priv->backgroundType)
		{
			case XFDASHBOARD_STAGE_BACKGROUND_IMAGE_TYPE_DESKTOP:
			{
				GList							*windows;
				GList							*iter;
				XfdashboardWindowTrackerWindow	*window;
				gboolean						foundWindow;

				/* Iterate through list of window and test for desktop window */
				foundWindow=FALSE;
				windows=xfdashboard_window_tracker_get_windows(priv->windowTracker);
				for(iter=windows; !foundWindow && iter; iter=g_list_next(iter))
				{
					/* Get currently iterated window */
					if(!XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(iter->data)) continue;
					window=XFDASHBOARD_WINDOW_TRACKER_WINDOW(iter->data);

					/* Check if window is the desktop window we want by trying
					 * to set the currently iterated window as desktop window.
					 */
					if(_xfdashboard_stage_set_desktop_window(self, window))
					{
						foundWindow=TRUE;
					}
				}

				/* If we did not find a matching desktop window, unset and hide
				 * background image layer first before connecting the signal
				 * to check each following window opened for being the desktop
				 * window we are looking for.
				 */
				if(!foundWindow)
				{
					_xfdashboard_stage_unset_desktop_window(self);

					priv->desktopWindowOpenedSignalID=g_signal_connect_swapped(priv->windowTracker,
																		"window-opened",
																		G_CALLBACK(_xfdashboard_stage_on_desktop_window_opened),
																		self);
					XFDASHBOARD_DEBUG(self, ACTOR,
										"Desktop window was not found. Setting up signal to get notified when desktop window might be opened for stage");
				}
				break;
			}
			
			default:
				_xfdashboard_stage_unset_desktop_window(self);
				break;
		}

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardStageProperties[PROP_BACKGROUND_IMAGE_TYPE]);
	}
}
