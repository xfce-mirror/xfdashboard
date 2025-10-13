/*
 * scene: A top-level actor for a monitor at stage
 * 
 * Copyright 2012-2021 Stephan Haller <nomad@froevel.de>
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

#ifndef __LIBXFDASHBOARD_SCENE__
#define __LIBXFDASHBOARD_SCENE__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <gtk/gtk.h>

#include <libxfdashboard/actor.h>
#include <libxfdashboard/window-tracker-monitor.h>

G_BEGIN_DECLS

/* Object declaration */
#define XFDASHBOARD_TYPE_SCENE				(xfdashboard_scene_get_type())
#define XFDASHBOARD_SCENE(obj)				(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_SCENE, XfdashboardScene))
#define XFDASHBOARD_IS_SCENE(obj)			(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_SCENE))
#define XFDASHBOARD_SCENE_CLASS(klass)		(G_TYPE_CHECK_CLASS_CAST((klass), XFDASHBOARD_TYPE_SCENE, XfdashboardSceneClass))
#define XFDASHBOARD_IS_SCENE_CLASS(klass)	(G_TYPE_CHECK_CLASS_TYPE((klass), XFDASHBOARD_TYPE_SCENE))
#define XFDASHBOARD_SCENE_GET_CLASS(obj)	(G_TYPE_INSTANCE_GET_CLASS((obj), XFDASHBOARD_TYPE_SCENE, XfdashboardSceneClass))

typedef struct _XfdashboardScene			XfdashboardScene;
typedef struct _XfdashboardSceneClass		XfdashboardSceneClass;
typedef struct _XfdashboardScenePrivate		XfdashboardScenePrivate;

/**
 * XfdashboardScene:
 *
 * The #XfdashboardScene structure contains only private data and should be
 * accessed using the provided API
 */
struct _XfdashboardScene
{
	/*< private >*/
	/* Parent instance */
	XfdashboardActor			parent_instance;

	/* Private structure */
	XfdashboardScenePrivate		*priv;
};

/**
 * XfdashboardSceneClass:
 *
 * The #XfdashboardSceneClass structure contains only private data
 */
struct _XfdashboardSceneClass
{
	/*< private >*/
	/* Parent class */
	XfdashboardActorClass		parent_class;
};


/* Public API */
GType xfdashboard_scene_get_type(void) G_GNUC_CONST;

GtkWidget* xfdashboard_scene_new(void);

XfdashboardWindowTrackerMonitor* xfdashboard_scene_get_monitor(XfdashboardScene *self);
void xfdashboard_scene_set_monitor(XfdashboardScene *self, XfdashboardWindowTrackerMonitor *inMonitor);

// TODO: XfdashboardStageBackgroundImageType xfdashboard_scene_get_background_image_type(XfdashboardScene *self);
// TODO: void xfdashboard_scene_set_background_image_type(XfdashboardScene *self, XfdashboardStageBackgroundImageType inType);

// TODO: ClutterColor* xfdashboard_scene_get_background_color(XfdashboardScene *self);
// TODO: void xfdashboard_scene_set_background_color(XfdashboardScene *self, const ClutterColor *inColor);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_SCENE__ */
