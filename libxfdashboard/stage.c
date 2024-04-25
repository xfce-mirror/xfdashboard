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
// TODO: #include <libxfdashboard/focus-manager.h>
// TODO: #include <libxfdashboard/enums.h>
// TODO: #include <libxfdashboard/window-tracker.h>
// TODO: #include <libxfdashboard/window-content.h>
// TODO: #include <libxfdashboard/stage-interface.h>
#include <libxfdashboard/settings.h>
#include <libxfdashboard/debug.h>


/* Define this class in GObject system */
struct _XfdashboardStagePrivate
{
	/* Properties related */
	// TODO: XfdashboardStageBackgroundImageType		backgroundType;

	// TODO: ClutterColor							*backgroundColor;

	/* Actors */
	// TODO: ClutterActor							*backgroundImageLayer;
	// TODO: ClutterActor							*backgroundColorLayer;

	// TODO: gpointer								primaryInterface;
	// TODO: gpointer								quicklaunch;
	// TODO: gpointer								searchbox;
	// TODO: gpointer								workspaces;
	// TODO: gpointer								viewpad;
	// TODO: gpointer								viewSelector;
	// TODO: gpointer								notification;
	// TODO: gpointer								tooltip;

	/* Instance related */
	// TODO: XfdashboardWindowTracker				*windowTracker;
	// TODO: XfdashboardWindowTrackerWindow			*stageWindow;

	// TODO: gboolean								searchActive;
	// TODO: gint									lastSearchTextLength;
	// TODO: XfdashboardView							*viewBeforeSearch;
	// TODO: gchar									*switchToView;
	// TODO: gpointer								focusActorOnShow;

	// TODO: guint									notificationTimeoutID;

	// TODO: XfdashboardFocusManager					*focusManager;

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
	SIGNAL_ACTOR_CREATED,

	SIGNAL_SEARCH_STARTED,
	SIGNAL_SEARCH_CHANGED,
	SIGNAL_SEARCH_ENDED,

	SIGNAL_SHOW_TOOLTIP,
	SIGNAL_HIDE_TOOLTIP,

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


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_stage_dispose(GObject *inObject)
{
	XfdashboardStage			*self=XFDASHBOARD_STAGE(inObject);
	XfdashboardStagePrivate		*priv=self->priv;

	/* Release allocated resources */
	// TODO: if(priv->stageWindow)
	// TODO: {
		// TODO: g_signal_handlers_disconnect_by_func(priv->stageWindow, G_CALLBACK(_xfdashboard_stage_on_window_closed), self);
		// TODO: xfdashboard_window_tracker_window_hide_stage(priv->stageWindow);
		// TODO: priv->stageWindow=NULL;
	// TODO: }

	// TODO: if(priv->focusManager)
	// TODO: {
		// TODO: g_object_unref(priv->focusManager);
		// TODO: priv->focusManager=NULL;
	// TODO: }

	// TODO: if(priv->notificationTimeoutID)
	// TODO: {
		// TODO: g_source_remove(priv->notificationTimeoutID);
		// TODO: priv->notificationTimeoutID=0;
	// TODO: }

	// TODO: if(priv->windowTracker)
	// TODO: {
		// TODO: g_signal_handlers_disconnect_by_data(priv->windowTracker, self);
		// TODO: g_object_unref(priv->windowTracker);
		// TODO: priv->windowTracker=NULL;
	// TODO: }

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

	// TODO: if(priv->primaryInterface)
	// TODO: {
		// TODO: clutter_actor_destroy(priv->primaryInterface);
		// TODO: priv->primaryInterface=NULL;
	// TODO: }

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
	// TODO: ClutterActorClass				*actorClass=CLUTTER_ACTOR_CLASS(klass);
	GObjectClass					*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	// TODO: klass->show_tooltip=_xfdashboard_stage_show_tooltip;
	// TODO: klass->hide_tooltip=_xfdashboard_stage_hide_tooltip;

	// TODO: actorClass->show=_xfdashboard_stage_show;
	// TODO: actorClass->event=_xfdashboard_stage_event;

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

	// TODO: XfdashboardStageSignals[SIGNAL_SHOW_TOOLTIP]=
		// TODO: g_signal_new("show-tooltip",
						// TODO: G_TYPE_FROM_CLASS(klass),
						// TODO: G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
						// TODO: G_STRUCT_OFFSET(XfdashboardStageClass, show_tooltip),
						// TODO: NULL,
						// TODO: NULL,
						// TODO: g_cclosure_marshal_VOID__OBJECT,
						// TODO: G_TYPE_NONE,
						// TODO: 1,
						// TODO: CLUTTER_TYPE_ACTION);

	// TODO: XfdashboardStageSignals[SIGNAL_HIDE_TOOLTIP]=
		// TODO: g_signal_new("hide-tooltip",
						// TODO: G_TYPE_FROM_CLASS(klass),
						// TODO: G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
						// TODO: G_STRUCT_OFFSET(XfdashboardStageClass, hide_tooltip),
						// TODO: NULL,
						// TODO: NULL,
						// TODO: g_cclosure_marshal_VOID__OBJECT,
						// TODO: G_TYPE_NONE,
						// TODO: 1,
						// TODO: CLUTTER_TYPE_ACTION);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_stage_init(XfdashboardStage *self)
{
	XfdashboardStagePrivate		*priv;
	XfdashboardCore				*core;
	// TODO: ClutterConstraint			*widthConstraint;
	// TODO: ClutterConstraint			*heightConstraint;
	// TODO: ClutterColor				transparent;

	priv=self->priv=xfdashboard_stage_get_instance_private(self);

	/* Set default values */
	// TODO: priv->focusManager=xfdashboard_core_get_focus_manager(NULL);
	// TODO: priv->windowTracker=xfdashboard_core_get_window_tracker(NULL);
	// TODO: priv->stageWindow=NULL;
	// TODO: priv->primaryInterface=NULL;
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
	// TODO: priv->focusActorOnShow=NULL;
	priv->settings=g_object_ref(xfdashboard_core_get_settings(NULL));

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
	// TODO: g_signal_connect_swapped(priv->windowTracker,
								// TODO: "monitor-added",
								// TODO: G_CALLBACK(_xfdashboard_stage_on_monitor_added),
								// TODO: self);
	// TODO: g_signal_connect_swapped(priv->windowTracker,
								// TODO: "monitor-removed",
								// TODO: G_CALLBACK(_xfdashboard_stage_on_monitor_removed),
								// TODO: self);
	// TODO: g_signal_connect_swapped(priv->windowTracker,
								// TODO: "primary-monitor-changed",
								// TODO: G_CALLBACK(_xfdashboard_stage_on_primary_monitor_changed),
								// TODO: self);

	/* Connect signal to core */
	// TODO: core=xfdashboard_core_get_default();
	// TODO: g_signal_connect_swapped(core,
								// TODO: "suspend",
								// TODO: G_CALLBACK(_xfdashboard_stage_on_application_suspend),
								// TODO: self);

	// TODO: g_signal_connect_swapped(core,
								// TODO: "resume",
								// TODO: G_CALLBACK(_xfdashboard_stage_on_application_resume),
								// TODO: self);

	// TODO: g_signal_connect_swapped(core,
								// TODO: "theme-changed",
								// TODO: G_CALLBACK(_xfdashboard_stage_on_application_theme_changed),
								// TODO: self);

	gtk_window_set_hide_on_close(GTK_WINDOW(self), TRUE);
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
