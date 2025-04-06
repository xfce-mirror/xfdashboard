/*
 * stage: Global stage of application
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

#include <libxfdashboard/stage.h>

#include <glib/gi18n-lib.h>
#include <gtk/gtk.h>
#include <gdk/gdk.h>
#include <math.h>

#include <libxfdashboard/core.h>
#include <libxfdashboard/settings.h>
#include <libxfdashboard/stage-interface.h>
#include <libxfdashboard/window-tracker.h>
#include <libxfdashboard/debug.h>

// TODO: #include <libxfdashboard/viewpad.h>
// TODO: #include <libxfdashboard/view-selector.h>
// TODO: #include <libxfdashboard/text-box.h>
// TODO: #include <libxfdashboard/quicklaunch.h>
// TODO: #include <libxfdashboard/applications-view.h>
// TODO: #include <libxfdashboard/windows-view.h>
// TODO: #include <libxfdashboard/search-view.h>
// TODO: #include <libxfdashboard/toggle-button.h>
// TODO: #include <libxfdashboard/workspace-selector.h>
// TODO: #include <libxfdashboard/collapse-box.h>
// TODO: #include <libxfdashboard/tooltip-action.h>
// TODO: #include <libxfdashboard/stylable.h>
// TODO: #include <libxfdashboard/utils.h>
// TODO: #include <libxfdashboard/enums.h>
// TODO: #include <libxfdashboard/window-content.h>


/* Define this class in GObject system */
struct _XfdashboardStagePrivate
{
	/* Properties related */
	// TODO: XfdashboardStageBackgroundImageType		backgroundType;

	// TODO: ClutterColor							*backgroundColor;

	/* Widgets */
	// TODO: ClutterActor							*backgroundImageLayer;
	// TODO: ClutterActor							*backgroundColorLayer;

	gpointer								primaryInterface;
	// TODO: gpointer								quicklaunch;
	// TODO: gpointer								searchbox;
	// TODO: gpointer								workspaces;
	// TODO: gpointer								viewpad;
	// TODO: gpointer								viewSelector;
	// TODO: gpointer								notification;
	// TODO: gpointer								tooltip;

	/* Instance related */
	XfdashboardWindowTracker				*windowTracker;
	// TODO: XfdashboardWindowTrackerWindow			*stageWindow;

	// TODO: gboolean								searchActive;
	// TODO: gint									lastSearchTextLength;
	// TODO: XfdashboardView							*viewBeforeSearch;
	// TODO: gchar									*switchToView;
	gpointer								focusActorOnShow;

	// TODO: guint									notificationTimeoutID;

	XfdashboardFocusManager					*focusManager;

	XfdashboardSettings						*settings;
};

G_DEFINE_TYPE_WITH_PRIVATE(XfdashboardStage,
							xfdashboard_stage,
							GTK_TYPE_WINDOW)

/* Properties */
enum
{
	PROP_0,

	PROP_BACKGROUND_IMAGE_TYPE,
	PROP_BACKGROUND_COLOR,

	PROP_SWITCH_TO_VIEW,

	PROP_LAST
};

static GParamSpec* XfdashboardStageProperties[PROP_LAST]={ 0, };

/* Signals */
enum
{
	SIGNAL_WIDGET_CREATED,

	SIGNAL_SEARCH_STARTED,
	SIGNAL_SEARCH_CHANGED,
	SIGNAL_SEARCH_ENDED,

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

	g_message("%s [%s]: widget=%s@%p => keyval=%u, keycode=%u, mods=%d",
				__FUNCTION__,
				eventType==GDK_KEY_PRESS ? "pressed" : "released",
				G_OBJECT_TYPE_NAME(self), self,
				inKeyval,
				inKeycode,
				inModifierState);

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
		handled=xfdashboard_focus_manager_handle_key_event(priv->focusManager, NULL, controller);
		g_message("%s: widget=%s@%p => keyval=%u, keycode=%u, mods=%d -> %s",
					__FUNCTION__,
					G_OBJECT_TYPE_NAME(self), self,
					inKeyval,
					inKeycode,
					inModifierState,
					handled==GDK_EVENT_STOP ? "stop" : "propagate");
		if(handled==GDK_EVENT_STOP) return(GDK_EVENT_STOP);
	}

	/* If we get here, ask search manager to handle this event if available */
	// TODO: if(priv->searchManager)
	// TODO: {
		// TODO: handled=xfdashboard_search_manager_handle_key_event(priv->searchManager, controller);
		// TODO: g_message("%s: widget=%s@%p => keyval=%u, keycode=%u, mods=%d -> %s",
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

				if(!XFDASHBOARD_IS_STAGE_INTERFACE(interface->widget))
				{
					g_critical("Interface '%s' from theme '%s' must be a widget of type %s",
								XFDASHBOARD_THEME_LAYOUT_PRIMARY,
								xfdashboard_theme_get_theme_name(inTheme),
								g_type_name(XFDASHBOARD_TYPE_STAGE_INTERFACE));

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
						interface->widget=xfdashboard_stage_interface_new();
					}

					if(!XFDASHBOARD_IS_STAGE_INTERFACE(interface->widget))
					{
						g_critical("Interface '%s' from theme '%s' must be a widget of type %s",
									XFDASHBOARD_THEME_LAYOUT_SECONDARY,
									xfdashboard_theme_get_theme_name(inTheme),
									g_type_name(XFDASHBOARD_TYPE_STAGE_INTERFACE));

						/* Release allocated resources */
						_xfdashboard_stage_theme_interface_data_free(interface);
						g_list_free_full(interfaces, (GDestroyNotify)_xfdashboard_stage_theme_interface_data_free);

						return;
					}
				}

			/* Set monitor at interface */
			xfdashboard_stage_interface_set_monitor(XFDASHBOARD_STAGE_INTERFACE(interface->widget), monitor);

			/* Add interface to list of interfaces */
			interfaces=g_list_prepend(interfaces, interface);
		}
	}
		/* Otherwise create only a primary stage interface and set no monitor
		 * because no one is available if multiple monitors are not supported.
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

			if(!XFDASHBOARD_IS_STAGE_INTERFACE(interface->widget))
			{
				g_critical("Interface '%s' from theme '%s' must be a widget of type %s",
							XFDASHBOARD_THEME_LAYOUT_PRIMARY,
							xfdashboard_theme_get_theme_name(inTheme),
							g_type_name(XFDASHBOARD_TYPE_STAGE_INTERFACE));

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

		/* Destroy child if it is a stage interface */
		if(XFDASHBOARD_IS_STAGE_INTERFACE(child))
		{
			// TODO: g_object_unref(child);
			gtk_widget_unparent(child);
		}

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
		gtk_widget_insert_before(interface->widget, GTK_WIDGET(self), NULL);
		// TODO: Should be replaced with: xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), interface->widget);

		/* Only check children, set up pointer variables to quicklaunch,
		 * searchbox etc. and connect signals for primary monitor.
		 */
		monitor=xfdashboard_stage_interface_get_monitor(XFDASHBOARD_STAGE_INTERFACE(interface->widget));
		if(!monitor || xfdashboard_window_tracker_monitor_is_primary(monitor))
		{
			/* Remember primary interface */
			if(!priv->primaryInterface)
			{
				priv->primaryInterface=interface->widget;
				g_object_add_weak_pointer(G_OBJECT(priv->primaryInterface), &priv->primaryInterface);
			}
				else g_critical("Invalid multiple stage interfaces for primary monitor");

			// TODO: /* Get children from built stage and connect signals */
			// TODO: priv->viewSelector=NULL;
			// TODO: child=xfdashboard_find_actor_by_name(CLUTTER_ACTOR(self), "view-selector");
			// TODO: if(child && XFDASHBOARD_IS_VIEW_SELECTOR(child))
			// TODO: {
				// TODO: priv->viewSelector=child;
				// TODO: g_object_add_weak_pointer(G_OBJECT(priv->viewSelector), &priv->viewSelector);

				// TODO: /* Register this focusable actor if it is focusable */
				// TODO: if(!interface->focusables && XFDASHBOARD_IS_FOCUSABLE(priv->viewSelector))
				// TODO: {
					// TODO: xfdashboard_focus_manager_register(priv->focusManager,
														// TODO: XFDASHBOARD_FOCUSABLE(priv->viewSelector));
				// TODO: }
			// TODO: }

			// TODO: priv->searchbox=NULL;
			// TODO: child=xfdashboard_find_actor_by_name(CLUTTER_ACTOR(self), "searchbox");
			// TODO: if(child && XFDASHBOARD_IS_TEXT_BOX(child))
			// TODO: {
				// TODO: priv->searchbox=child;
				// TODO: g_object_add_weak_pointer(G_OBJECT(priv->searchbox), &priv->searchbox);

				// TODO: /* If no hint-text was defined, set default one */
				// TODO: if(!xfdashboard_text_box_is_hint_text_set(XFDASHBOARD_TEXT_BOX(priv->searchbox)))
				// TODO: {
					// TODO: xfdashboard_text_box_set_hint_text(XFDASHBOARD_TEXT_BOX(priv->searchbox),
														// TODO: _("Just type to search..."));
				// TODO: }

				// TODO: /* Connect signals */
				// TODO: g_signal_connect_swapped(priv->searchbox,
											// TODO: "text-changed",
											// TODO: G_CALLBACK(_xfdashboard_stage_on_searchbox_text_changed),
											// TODO: self);
				// TODO: g_signal_connect_swapped(priv->searchbox,
											// TODO: "secondary-icon-clicked",
											// TODO: G_CALLBACK(_xfdashboard_stage_on_searchbox_secondary_icon_clicked),
											// TODO: self);

				// TODO: /* Register this focusable actor if it is focusable */
				// TODO: if(!interface->focusables && XFDASHBOARD_IS_FOCUSABLE(priv->searchbox))
				// TODO: {
					// TODO: xfdashboard_focus_manager_register(priv->focusManager,
														// TODO: XFDASHBOARD_FOCUSABLE(priv->searchbox));
				// TODO: }
			// TODO: }

			// TODO: priv->viewpad=NULL;
			// TODO: child=xfdashboard_find_actor_by_name(CLUTTER_ACTOR(self), "viewpad");
			// TODO: if(child && XFDASHBOARD_IS_VIEWPAD(child))
			// TODO: {
				// TODO: priv->viewpad=child;
				// TODO: g_object_add_weak_pointer(G_OBJECT(priv->viewpad), &priv->viewpad);

				// TODO: /* Connect signals */
				// TODO: g_signal_connect_swapped(priv->viewpad, "view-activated", G_CALLBACK(_xfdashboard_stage_on_view_activated), self);

				// TODO: /* Register this focusable actor if it is focusable */
				// TODO: if(!interface->focusables && XFDASHBOARD_IS_FOCUSABLE(priv->viewpad))
				// TODO: {
					// TODO: xfdashboard_focus_manager_register(priv->focusManager,
														// TODO: XFDASHBOARD_FOCUSABLE(priv->viewpad));

					// TODO: /* Check if viewpad can be focused to enforce all focusable views
					 // TODO: * will be registered too. We need to do it now to get all focusable
					 // TODO: * views registered before first use of any function of focus manager.
					 // TODO: */
					// TODO: xfdashboard_focusable_can_focus(XFDASHBOARD_FOCUSABLE(priv->viewpad));
				// TODO: }
			// TODO: }

			// TODO: priv->quicklaunch=NULL;
			// TODO: child=xfdashboard_find_actor_by_name(CLUTTER_ACTOR(self), "quicklaunch");
			// TODO: if(child && XFDASHBOARD_IS_QUICKLAUNCH(child))
			// TODO: {
				// TODO: XfdashboardToggleButton		*appsButton;

				// TODO: priv->quicklaunch=child;
				// TODO: g_object_add_weak_pointer(G_OBJECT(priv->quicklaunch), &priv->quicklaunch);

				// TODO: /* Connect signals */
				// TODO: appsButton=xfdashboard_quicklaunch_get_apps_button(XFDASHBOARD_QUICKLAUNCH(priv->quicklaunch));
				// TODO: if(appsButton)
				// TODO: {
					// TODO: g_signal_connect_swapped(appsButton,
												// TODO: "toggled",
												// TODO: G_CALLBACK(_xfdashboard_stage_on_quicklaunch_apps_button_toggled),
												// TODO: self);
				// TODO: }

				// TODO: /* Register this focusable actor if it is focusable */
				// TODO: if(!interface->focusables && XFDASHBOARD_IS_FOCUSABLE(priv->quicklaunch))
				// TODO: {
					// TODO: xfdashboard_focus_manager_register(priv->focusManager,
														// TODO: XFDASHBOARD_FOCUSABLE(priv->quicklaunch));
				// TODO: }
			// TODO: }

			// TODO: priv->workspaces=NULL;
			// TODO: child=xfdashboard_find_actor_by_name(CLUTTER_ACTOR(self), "workspace-selector");
			// TODO: if(child && XFDASHBOARD_IS_WORKSPACE_SELECTOR(child))
			// TODO: {
				// TODO: priv->workspaces=child;
				// TODO: g_object_add_weak_pointer(G_OBJECT(priv->workspaces), &priv->workspaces);

				// TODO: /* Register this focusable actor if it is focusable */
				// TODO: if(!interface->focusables && XFDASHBOARD_IS_FOCUSABLE(priv->workspaces))
				// TODO: {
					// TODO: xfdashboard_focus_manager_register(priv->focusManager,
														// TODO: XFDASHBOARD_FOCUSABLE(priv->workspaces));
				// TODO: }
			// TODO: }

			// TODO: priv->notification=NULL;
			// TODO: child=xfdashboard_find_actor_by_name(CLUTTER_ACTOR(self), "notification");
			// TODO: if(child && XFDASHBOARD_IS_TEXT_BOX(child))
			// TODO: {
				// TODO: priv->notification=child;
				// TODO: g_object_add_weak_pointer(G_OBJECT(priv->notification), &priv->notification);

				// TODO: /* Register this focusable actor if it is focusable */
				// TODO: if(!interface->focusables && XFDASHBOARD_IS_FOCUSABLE(priv->notification))
				// TODO: {
					// TODO: xfdashboard_focus_manager_register(priv->focusManager,
														// TODO: XFDASHBOARD_FOCUSABLE(priv->notification));
				// TODO: }

				// TODO: /* Hide notification by default */
				// TODO: clutter_actor_hide(priv->notification);
				// TODO: clutter_actor_set_reactive(priv->notification, FALSE);
			// TODO: }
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
	XfdashboardStageInterface			*oldStageInterface;
	XfdashboardWindowTrackerMonitor		*oldPrimaryStageInterfaceMonitor;
	GtkWidget							*child;

	g_return_if_fail(XFDASHBOARD_IS_STAGE(self));
	g_return_if_fail(!inOldMonitor || XFDASHBOARD_IS_WINDOW_TRACKER_MONITOR(inOldMonitor));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_MONITOR(inNewMonitor));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER(inUserData));

	priv=self->priv;

	/* If we do not have a primary stage interface yet do nothing */
	if(!priv->primaryInterface) return;

	/* If primary stage interface has already new monitor set do nothing */
	oldPrimaryStageInterfaceMonitor=xfdashboard_stage_interface_get_monitor(XFDASHBOARD_STAGE_INTERFACE(priv->primaryInterface));
	if(oldPrimaryStageInterfaceMonitor==inNewMonitor) return;

	/* Find stage interface currently using the new primary monitor */
	oldStageInterface=NULL;

	for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); !oldStageInterface && child; child=gtk_widget_get_next_sibling(child))
	{
		XfdashboardStageInterface		*interface;

		/* Check for stage interface */
		if(!XFDASHBOARD_IS_STAGE_INTERFACE(child)) continue;

		/* Get stage interface */
		interface=XFDASHBOARD_STAGE_INTERFACE(child);

		/* Check if stage interface is using new primary monitor then remember it */
		if(xfdashboard_stage_interface_get_monitor(interface)==inNewMonitor)
		{
			oldStageInterface=interface;
		}
	}

	/* Set old primary monitor at stage interface which is using new primary monitor */
	if(oldStageInterface)
	{
		/* Set old monitor at found stage interface */
		xfdashboard_stage_interface_set_monitor(oldStageInterface, oldPrimaryStageInterfaceMonitor);
	}

	/* Set new primary monitor at primary stage interface */
	xfdashboard_stage_interface_set_monitor(XFDASHBOARD_STAGE_INTERFACE(priv->primaryInterface), inNewMonitor);
	XFDASHBOARD_DEBUG(self, ACTOR,
						"Primary monitor changed from %d to %d",
						xfdashboard_window_tracker_monitor_get_number(oldPrimaryStageInterfaceMonitor),
						xfdashboard_window_tracker_monitor_get_number(inNewMonitor));
}

/* A monitor was added */
static void _xfdashboard_stage_on_monitor_added(XfdashboardStage *self,
												XfdashboardWindowTrackerMonitor *inMonitor,
												gpointer inUserData)
{
	GtkWidget							*interface;
	XfdashboardTheme					*theme;
	XfdashboardThemeLayout				*themeLayout;

	g_return_if_fail(XFDASHBOARD_IS_STAGE(self));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_MONITOR(inMonitor));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER(inUserData));

	/* Get theme and theme layout */
	theme=xfdashboard_core_get_theme();
	themeLayout=xfdashboard_theme_get_layout(theme);

	/* Create interface for non-primary monitors. If no interface is defined in theme
	 * then create an empty interface.
	 */
	interface=xfdashboard_theme_layout_build_interface(themeLayout, XFDASHBOARD_THEME_LAYOUT_SECONDARY);
	if(!interface)
	{
		interface=xfdashboard_stage_interface_new();
	}

	if(!XFDASHBOARD_IS_STAGE_INTERFACE(interface))
	{
		g_critical("Interface '%s' from theme '%s' must be an actor of type %s",
					XFDASHBOARD_THEME_LAYOUT_SECONDARY,
					xfdashboard_theme_get_theme_name(theme),
					g_type_name(XFDASHBOARD_TYPE_STAGE_INTERFACE));
		return;
	}

	/* Set monitor at interface */
	xfdashboard_stage_interface_set_monitor(XFDASHBOARD_STAGE_INTERFACE(interface), inMonitor);

	/* Add interface to stage */
	gtk_widget_insert_before(interface, GTK_WIDGET(self), NULL);
	// TODO: Should be replaced with: xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), interface);
	XFDASHBOARD_DEBUG(self, ACTOR,
						"Added stage interface for new monitor %d",
						xfdashboard_window_tracker_monitor_get_number(inMonitor));

	/* If monitor added is the primary monitor then swap now the stage interfaces */
	if(xfdashboard_window_tracker_monitor_is_primary(inMonitor))
	{
		_xfdashboard_stage_on_primary_monitor_changed(self, NULL, inMonitor, inUserData);
	}
}


/* IMPLEMENTATION: GtkWidget */

/* The widget will be mapped */
static void _xfdashboard_stage_map(GtkWidget *inWidget)
{
	g_return_if_fail(XFDASHBOARD_IS_STAGE(inWidget));

	/* Chain up to call default map function first */
	GTK_WIDGET_CLASS(xfdashboard_stage_parent_class)->map(inWidget);

	/* Set focus */
	_xfdashboard_stage_set_focus(XFDASHBOARD_STAGE(inWidget));
}

/* Allocate position and size of children */
static void _xfdashboard_stage_size_allocate(GtkWidget *inWidget,
												gint inWidth,
												gint inHeight,
												gint inBaseline)
{
	XfdashboardStage					*self;
	GtkWidget							*iter;
	XfdashboardStageInterface			*child;
	XfdashboardWindowTrackerMonitor		*monitor;
	GtkAllocation						childAllocation;

	g_return_if_fail(XFDASHBOARD_IS_STAGE(inWidget));
	g_return_if_fail(inWidth>=0);
	g_return_if_fail(inHeight>=0);
	g_return_if_fail(inBaseline>=-1);

	self=XFDASHBOARD_STAGE(inWidget);

	/* Chain up to call default allocation function first */
	GTK_WIDGET_CLASS(xfdashboard_stage_parent_class)->size_allocate(inWidget, inWidth, inHeight, inBaseline);

	/* Allocate position and size of each stage interface depending on position
	 * and size of its assigned monitor.
	 */
	for(iter=gtk_widget_get_first_child(GTK_WIDGET(self)); iter; iter=gtk_widget_get_next_sibling(iter))
	{
		/* Get currently iterated stage interface */
		if(!XFDASHBOARD_IS_STAGE_INTERFACE(iter)) continue;
		child=XFDASHBOARD_STAGE_INTERFACE(iter);

		/* Get monitor of currently iterated stage interface */
		monitor=xfdashboard_stage_interface_get_monitor(child);
		if(!monitor) continue;

		/* Allocate position and size from monitor at stage interface */
		xfdashboard_window_tracker_monitor_get_geometry(monitor,
														&childAllocation.x,
														&childAllocation.y,
														&childAllocation.width,
														&childAllocation.height);

		/* TODO: Remove this block as it is for development to create a smaller monitor */
		childAllocation.width=inWidth;
		childAllocation.height=inHeight;
		/* TODO: Remove this block as it is for development to create a smaller monitor - END*/

		gtk_widget_size_allocate(GTK_WIDGET(child), &childAllocation, inBaseline);
	}
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_stage_dispose(GObject *inObject)
{
	XfdashboardStage			*self=XFDASHBOARD_STAGE(inObject);
	XfdashboardStagePrivate		*priv=self->priv;
	GtkWidget					*child;

	/* Release allocated resources */
	// TODO: if(priv->stageWindow)
	// TODO: {
		// TODO: g_signal_handlers_disconnect_by_func(priv->stageWindow, G_CALLBACK(_xfdashboard_stage_on_window_closed), self);
		// TODO: xfdashboard_window_tracker_window_hide_stage(priv->stageWindow);
		// TODO: priv->stageWindow=NULL;
	// TODO: }

	if(priv->focusManager)
	{
		g_object_unref(priv->focusManager);
		priv->focusManager=NULL;
	}

	// TODO: if(priv->notificationTimeoutID)
	// TODO: {
		// TODO: g_source_remove(priv->notificationTimeoutID);
		// TODO: priv->notificationTimeoutID=0;
	// TODO: }

	if(priv->windowTracker)
	{
		g_signal_handlers_disconnect_by_data(priv->windowTracker, self);
		g_object_unref(priv->windowTracker);
		priv->windowTracker=NULL;
	}

	// TODO: if(priv->backgroundColor)
	// TODO: {
		// TODO: clutter_color_free(priv->backgroundColor);
		// TODO: priv->backgroundColor=NULL;
	// TODO: }

	// TODO: if(priv->notification)
	// TODO: {
		// TODO: clutter_actor_destroy(CLUTTER_ACTOR(priv->notification));
		// TODO: priv->notification=NULL;
	// TODO: }

	// TODO: if(priv->tooltip)
	// TODO: {
		// TODO: clutter_actor_destroy(CLUTTER_ACTOR(priv->tooltip));
		// TODO: priv->tooltip=NULL;
	// TODO: }

	// TODO: if(priv->quicklaunch)
	// TODO: {
		// TODO: clutter_actor_destroy(priv->quicklaunch);
		// TODO: priv->quicklaunch=NULL;
	// TODO: }

	// TODO: if(priv->searchbox)
	// TODO: {
		// TODO: clutter_actor_destroy(priv->searchbox);
		// TODO: priv->searchbox=NULL;
	// TODO: }

	// TODO: if(priv->workspaces)
	// TODO: {
		// TODO: clutter_actor_destroy(priv->workspaces);
		// TODO: priv->workspaces=NULL;
	// TODO: }

	// TODO: if(priv->viewSelector)
	// TODO: {
		// TODO: clutter_actor_destroy(priv->viewSelector);
		// TODO: priv->viewSelector=NULL;
	// TODO: }

	// TODO: if(priv->viewpad)
	// TODO: {
		// TODO: clutter_actor_destroy(priv->viewpad);
		// TODO: priv->viewpad=NULL;
	// TODO: }

	if(priv->primaryInterface)
	{
		gtk_widget_unparent(priv->primaryInterface);
		priv->primaryInterface=NULL;
	}

	// TODO: if(priv->viewBeforeSearch)
	// TODO: {
		// TODO: g_object_unref(priv->viewBeforeSearch);
		// TODO: priv->viewBeforeSearch=NULL;
	// TODO: }

	// TODO: if(priv->backgroundImageLayer)
	// TODO: {
		// TODO: clutter_actor_destroy(priv->backgroundImageLayer);
		// TODO: priv->backgroundImageLayer=NULL;
	// TODO: }

	// TODO: if(priv->backgroundColorLayer)
	// TODO: {
		// TODO: clutter_actor_destroy(priv->backgroundColorLayer);
		// TODO: priv->backgroundColorLayer=NULL;
	// TODO: }

	// TODO: if(priv->switchToView)
	// TODO: {
		// TODO: g_free(priv->switchToView);
		// TODO: priv->switchToView=NULL;
	// TODO: }

	if(priv->settings)
	{
		g_object_unref(priv->settings);
		priv->settings=NULL;
	}

	// TODO: Can be removed if XfdashboardStage is not a window but an XfdashboardActor
	/* Remove all children added to this actor */
	while((child=gtk_widget_get_first_child(GTK_WIDGET(self))))
	{
		gtk_widget_unparent(child);
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_stage_parent_class)->dispose(inObject);
}

/* Set/get properties */
static void _xfdashboard_stage_set_property(GObject *inObject,
											guint inPropID,
											const GValue *inValue,
											GParamSpec *inSpec)
{
	XfdashboardStage			*self=XFDASHBOARD_STAGE(inObject);

	switch(inPropID)
	{
		case PROP_BACKGROUND_IMAGE_TYPE:
			// TODO: xfdashboard_stage_set_background_image_type(self, g_value_get_enum(inValue));
			break;

		case PROP_BACKGROUND_COLOR:
			// TODO: xfdashboard_stage_set_background_color(self, clutter_value_get_color(inValue));
			break;

		case PROP_SWITCH_TO_VIEW:
			// TODO: xfdashboard_stage_set_switch_to_view(self, g_value_get_string(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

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
			// TODO: g_value_set_enum(outValue, priv->backgroundType);
			break;

		case PROP_BACKGROUND_COLOR:
			// TODO: clutter_value_set_color(outValue, priv->backgroundColor);
			break;

		case PROP_SWITCH_TO_VIEW:
			// TODO: g_value_set_string(outValue, priv->switchToView);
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
	GtkWidgetClass					*widgetClass=GTK_WIDGET_CLASS(klass);
	GObjectClass					*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	// TODO: actorClass->show=_xfdashboard_stage_show;
	widgetClass->map=_xfdashboard_stage_map;
	widgetClass->size_allocate=_xfdashboard_stage_size_allocate;

	gobjectClass->dispose=_xfdashboard_stage_dispose;
	gobjectClass->set_property=_xfdashboard_stage_set_property;
	gobjectClass->get_property=_xfdashboard_stage_get_property;

	/* Define properties */
	// TODO: XfdashboardStageProperties[PROP_BACKGROUND_IMAGE_TYPE]=
		// TODO: g_param_spec_enum("background-image-type",
							// TODO: "Background image type",
							// TODO: "Background image type",
							// TODO: XFDASHBOARD_TYPE_STAGE_BACKGROUND_IMAGE_TYPE,
							// TODO: XFDASHBOARD_STAGE_BACKGROUND_IMAGE_TYPE_NONE,
							// TODO: G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	// TODO: XfdashboardStageProperties[PROP_BACKGROUND_COLOR]=
		// TODO: clutter_param_spec_color("background-color",
									// TODO: "Background color",
									// TODO: "Color of stage's background",
									// TODO: NULL,
									// TODO: G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	// TODO: XfdashboardStageProperties[PROP_SWITCH_TO_VIEW]=
		// TODO: g_param_spec_string("switch-to-view",
							// TODO: "Switch to view",
							// TODO: "Switch to this named view as soon as stage gets visible",
							// TODO: NULL,
							// TODO: G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	// TODO: g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardStageProperties);

	/* Define signals */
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

	// TODO: XfdashboardStageSignals[SIGNAL_SEARCH_STARTED]=
		// TODO: g_signal_new("search-started",
						// TODO: G_TYPE_FROM_CLASS(klass),
						// TODO: G_SIGNAL_RUN_LAST,
						// TODO: G_STRUCT_OFFSET(XfdashboardStageClass, search_started),
						// TODO: NULL,
						// TODO: NULL,
						// TODO: g_cclosure_marshal_VOID__VOID,
						// TODO: G_TYPE_NONE,
						// TODO: 0);

	// TODO: XfdashboardStageSignals[SIGNAL_SEARCH_CHANGED]=
		// TODO: g_signal_new("search-changed",
						// TODO: G_TYPE_FROM_CLASS(klass),
						// TODO: G_SIGNAL_RUN_LAST,
						// TODO: G_STRUCT_OFFSET(XfdashboardStageClass, search_changed),
						// TODO: NULL,
						// TODO: NULL,
						// TODO: g_cclosure_marshal_VOID__STRING,
						// TODO: G_TYPE_NONE,
						// TODO: 1,
						// TODO: G_TYPE_STRING);

	// TODO: XfdashboardStageSignals[SIGNAL_SEARCH_ENDED]=
		// TODO: g_signal_new("search-ended",
						// TODO: G_TYPE_FROM_CLASS(klass),
						// TODO: G_SIGNAL_RUN_LAST,
						// TODO: G_STRUCT_OFFSET(XfdashboardStageClass, search_ended),
						// TODO: NULL,
						// TODO: NULL,
						// TODO: g_cclosure_marshal_VOID__VOID,
						// TODO: G_TYPE_NONE,
						// TODO: 0);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_stage_init(XfdashboardStage *self)
{
	XfdashboardStagePrivate				*priv;
	XfdashboardCore						*core;
	GList								*iter;
	XfdashboardWindowTrackerMonitor		*monitor;
	// TODO: ClutterConstraint			*widthConstraint;
	// TODO: ClutterConstraint			*heightConstraint;
	// TODO: ClutterColor				transparent;
	GtkEventController					*controller;

	priv=self->priv=xfdashboard_stage_get_instance_private(self);

	/* Set default values */
	// TODO: priv->stageWindow=NULL;
	priv->primaryInterface=NULL;
	// TODO: priv->quicklaunch=NULL;
	// TODO: priv->searchbox=NULL;
	// TODO: priv->workspaces=NULL;
	// TODO: priv->viewpad=NULL;
	// TODO: priv->viewSelector=NULL;
	// TODO: priv->notification=NULL;
	// TODO: priv->tooltip=NULL;
	// TODO: priv->lastSearchTextLength=0;
	// TODO: priv->viewBeforeSearch=NULL;
	// TODO: priv->searchActive=FALSE;
	// TODO: priv->notificationTimeoutID=0;
	// TODO: priv->backgroundType=XFDASHBOARD_STAGE_BACKGROUND_IMAGE_TYPE_NONE;
	// TODO: priv->backgroundColor=NULL;
	// TODO: priv->backgroundColorLayer=NULL;
	// TODO: priv->backgroundImageLayer=NULL;
	// TODO: priv->switchToView=NULL;
	priv->focusActorOnShow=NULL;

	/* Get focus manager but take an extra reference because it is saved as
	 * instance variable.
	 */
	priv->focusManager=xfdashboard_core_get_focus_manager();
	g_object_ref(priv->focusManager);

	/* Get window tracker but take an extra reference because it is saved as
	 * instance variable.
	 */
	priv->windowTracker=xfdashboard_core_get_window_tracker();
	g_object_ref(priv->windowTracker);

	/* Get settings but take an extra reference because it is saved as instance
	 * variable.
	 */
	priv->settings=xfdashboard_core_get_settings();
	g_object_ref(priv->settings);

	/* Create background actors but order of adding background children is important */
	// TODO: widthConstraint=clutter_bind_constraint_new(CLUTTER_ACTOR(self), CLUTTER_BIND_WIDTH, 0.0f);
	// TODO: heightConstraint=clutter_bind_constraint_new(CLUTTER_ACTOR(self), CLUTTER_BIND_HEIGHT, 0.0f);
	// TODO: priv->backgroundImageLayer=clutter_actor_new();
	// TODO: clutter_actor_hide(priv->backgroundImageLayer);
	// TODO: clutter_actor_add_constraint(priv->backgroundImageLayer, widthConstraint);
	// TODO: clutter_actor_add_constraint(priv->backgroundImageLayer, heightConstraint);
	// TODO: clutter_actor_add_child(CLUTTER_ACTOR(self), priv->backgroundImageLayer);

	// TODO: widthConstraint=clutter_bind_constraint_new(CLUTTER_ACTOR(self), CLUTTER_BIND_WIDTH, 0.0f);
	// TODO: heightConstraint=clutter_bind_constraint_new(CLUTTER_ACTOR(self), CLUTTER_BIND_HEIGHT, 0.0f);
	// TODO: priv->backgroundColorLayer=clutter_actor_new();
	// TODO: clutter_actor_hide(priv->backgroundColorLayer);
	// TODO: clutter_actor_add_constraint(priv->backgroundColorLayer, widthConstraint);
	// TODO: clutter_actor_add_constraint(priv->backgroundColorLayer, heightConstraint);
	// TODO: clutter_actor_add_child(CLUTTER_ACTOR(self), priv->backgroundColorLayer);

	/* Set up stage and style it */
	// TODO: clutter_color_init(&transparent, 0, 0, 0, 0);
	// TODO: clutter_actor_set_background_color(CLUTTER_ACTOR(self), &transparent);

	// TODO: clutter_stage_set_use_alpha(CLUTTER_STAGE(self), TRUE);
	// TODO: clutter_stage_set_user_resizable(CLUTTER_STAGE(self), FALSE);
	// TODO: clutter_stage_set_fullscreen(CLUTTER_STAGE(self), TRUE);

	/* Connect signals to window tracker */
	g_signal_connect_swapped(priv->windowTracker,
								"monitor-added",
								G_CALLBACK(_xfdashboard_stage_on_monitor_added),
								self);
	// TODO: g_signal_connect_swapped(priv->windowTracker,
								// TODO: "monitor-removed",
								// TODO: G_CALLBACK(_xfdashboard_stage_on_monitor_removed),
								// TODO: self);
	// TODO: g_signal_connect_swapped(priv->windowTracker,
								// TODO: "primary-monitor-changed",
								// TODO: G_CALLBACK(_xfdashboard_stage_on_primary_monitor_changed),
								// TODO: self);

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

	// TODO: This is maybe only temporary */
	gtk_window_set_default_size(GTK_WINDOW(self), 1000, 900);
	gtk_window_set_hide_on_close(GTK_WINDOW(self), TRUE);
	gtk_window_maximize(GTK_WINDOW(self));

	/* Capture key events */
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
}


/* IMPLEMENTATION: Public API */

/* Create new instance */
GtkWidget* xfdashboard_stage_new(void)
{
	return(GTK_WIDGET(g_object_new(XFDASHBOARD_TYPE_STAGE, NULL)));
}

/* Get/set background type */
// TODO: XfdashboardStageBackgroundImageType xfdashboard_stage_get_background_image_type(XfdashboardStage *self)
// TODO: {
	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_STAGE(self), XFDASHBOARD_STAGE_BACKGROUND_IMAGE_TYPE_NONE);

	// TODO: return(self->priv->backgroundType);
// TODO: }

// TODO: void xfdashboard_stage_set_background_image_type(XfdashboardStage *self, XfdashboardStageBackgroundImageType inType)
// TODO: {
	// TODO: XfdashboardStagePrivate		*priv;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_STAGE(self));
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
							// TODO: ClutterContent				*backgroundContent;

							// TODO: backgroundContent=xfdashboard_window_tracker_window_get_content(backgroundWindow);
							// TODO: clutter_actor_show(priv->backgroundImageLayer);
							// TODO: clutter_actor_set_content(priv->backgroundImageLayer, backgroundContent);
							// TODO: g_object_unref(backgroundContent);

							// TODO: XFDASHBOARD_DEBUG(self, ACTOR, "Desktop window was found and set up as background image for stage");
						// TODO: }
							// TODO: else
							// TODO: {
								// TODO: g_signal_connect_swapped(priv->windowTracker,
															// TODO: "window-opened",
															// TODO: G_CALLBACK(_xfdashboard_stage_on_desktop_window_opened),
															// TODO: self);
								// TODO: XFDASHBOARD_DEBUG(self, ACTOR, "Desktop window was not found. Setting up signal to get notified when desktop window might be opened.");
							// TODO: }
					// TODO: }
					// TODO: break;

				// TODO: default:
					// TODO: clutter_actor_hide(priv->backgroundImageLayer);
					// TODO: clutter_actor_set_content(priv->backgroundImageLayer, NULL);
					// TODO: break;
			// TODO: }
		// TODO: }

		// TODO: /* Notify about property change */
		// TODO: g_object_notify_by_pspec(G_OBJECT(self), XfdashboardStageProperties[PROP_BACKGROUND_IMAGE_TYPE]);
	// TODO: }
// TODO: }

/* Get/set background color */
// TODO: ClutterColor* xfdashboard_stage_get_background_color(XfdashboardStage *self)
// TODO: {
	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_STAGE(self), NULL);

	// TODO: return(self->priv->backgroundColor);
// TODO: }

// TODO: void xfdashboard_stage_set_background_color(XfdashboardStage *self, const ClutterColor *inColor)
// TODO: {
	// TODO: XfdashboardStagePrivate		*priv;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_STAGE(self));

	// TODO: priv=self->priv;

	// TODO: /* Set value if changed */
	// TODO: if((priv->backgroundColor && !inColor) ||
		// TODO: (!priv->backgroundColor && inColor) ||
		// TODO: (inColor && clutter_color_equal(inColor, priv->backgroundColor)==FALSE))
	// TODO: {
		// TODO: /* Set value */
		// TODO: if(priv->backgroundColor)
		// TODO: {
			// TODO: clutter_color_free(priv->backgroundColor);
			// TODO: priv->backgroundColor=NULL;
		// TODO: }

		// TODO: if(inColor) priv->backgroundColor=clutter_color_copy(inColor);

		// TODO: /* If a color is provided set background color and show background actor
		 // TODO: * otherwise hide background actor
		 // TODO: */
		// TODO: if(priv->backgroundColorLayer)
		// TODO: {
			// TODO: if(priv->backgroundColor)
			// TODO: {
				// TODO: clutter_actor_set_background_color(priv->backgroundColorLayer,
													// TODO: priv->backgroundColor);
				// TODO: clutter_actor_show(priv->backgroundColorLayer);
			// TODO: }
				// TODO: else clutter_actor_hide(priv->backgroundColorLayer);
		// TODO: }

		// TODO: /* Notify about property change */
		// TODO: g_object_notify_by_pspec(G_OBJECT(self), XfdashboardStageProperties[PROP_BACKGROUND_COLOR]);
	// TODO: }
// TODO: }

/* Set name of view to switch to at next resume */
// TODO: const gchar* xfdashboard_stage_get_switch_to_view(XfdashboardStage *self)
// TODO: {
	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_STAGE(self), NULL);

	// TODO: return(self->priv->switchToView);
// TODO: }

// TODO: void xfdashboard_stage_set_switch_to_view(XfdashboardStage *self, const gchar *inViewInternalName)
// TODO: {
	// TODO: XfdashboardStagePrivate		*priv;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_STAGE(self));

	// TODO: priv=self->priv;

	// TODO: /* Set value if changed */
	// TODO: if(g_strcmp0(priv->switchToView, inViewInternalName)!=0)
	// TODO: {
		// TODO: if(priv->switchToView)
		// TODO: {
			// TODO: g_free(priv->switchToView);
			// TODO: priv->switchToView=NULL;
		// TODO: }

		// TODO: if(inViewInternalName) priv->switchToView=g_strdup(inViewInternalName);

		// TODO: /* Notify about property change */
		// TODO: g_object_notify_by_pspec(G_OBJECT(self), XfdashboardStageProperties[PROP_SWITCH_TO_VIEW]);
	// TODO: }
// TODO: }

/* Show a notification on stage */
// TODO: void xfdashboard_stage_show_notification(XfdashboardStage *self, const gchar *inIconName, const gchar *inText)
// TODO: {
	// TODO: XfdashboardStagePrivate		*priv;
	// TODO: gint						interval;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_STAGE(self));

	// TODO: priv=self->priv;

	// TODO: /* Stop current running timeout source because it would hide this
	 // TODO: * new notification to soon.
	 // TODO: */
	// TODO: if(priv->notificationTimeoutID)
	// TODO: {
		// TODO: g_source_remove(priv->notificationTimeoutID);
		// TODO: priv->notificationTimeoutID=0;
	// TODO: }

	// TODO: /* Only show notification if a notification box is known where the notification
	 // TODO: * could be shown at.
	 // TODO: */
	// TODO: if(!priv->notification)
	// TODO: {
		// TODO: XFDASHBOARD_DEBUG(self, ACTOR, "Cannot show notification because no notification box is available");
		// TODO: return;
	// TODO: }

	// TODO: /* Show notification on stage */
	// TODO: xfdashboard_text_box_set_text(XFDASHBOARD_TEXT_BOX(priv->notification), inText);
	// TODO: xfdashboard_text_box_set_primary_icon(XFDASHBOARD_TEXT_BOX(priv->notification), inIconName);
	// TODO: clutter_actor_show(CLUTTER_ACTOR(priv->notification));

	// TODO: /* Set up timeout source. The timeout interval differs and depends on the length
	 // TODO: * of the notification text to show but never drops below the minimum timeout configured.
	 // TODO: * The interval is calculated by one second for 30 characters.
	 // TODO: */
	// TODO: interval=xfdashboard_settings_get_notification_timeout(priv->settings);
	// TODO: interval=MAX((gint)((strlen(inText)/30.0f)*1000.0f), interval);

	// TODO: priv->notificationTimeoutID=clutter_threads_add_timeout_full(G_PRIORITY_DEFAULT,
																	// TODO: interval,
																	// TODO: _xfdashboard_stage_on_notification_timeout,
																	// TODO: self,
																	// TODO: _xfdashboard_stage_on_notification_timeout_destroyed);
// TODO: }
