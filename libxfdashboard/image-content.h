/*
 * image-content: An asynchronous loaded and cached image content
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

#ifndef __LIBXFDASHBOARD_IMAGE_CONTENT__
#define __LIBXFDASHBOARD_IMAGE_CONTENT__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <libxfdashboard/content.h>
#include <libxfdashboard/image-info.h>

G_BEGIN_DECLS

/* Public definitions */
/**
 * XfdashboardImageContentLoadingState:
 * @XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_NONE: The image content was not loaded
 * @XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_LOADING: The image content is loading currently
 * @XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_LOADED_SUCCESSFULLY: The image content was loaded successfully
 * @XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_LOADED_FAILED: The image content could not be loaded
 *
 * Determines the state of the #XfdashboardImageContent content.
 */
typedef enum /*< prefix=XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE >*/
{
	XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_NONE=0,
	XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_LOADING,
	XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_LOADED_SUCCESSFULLY,
	XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_LOADED_FAILED
} XfdashboardImageContentLoadingState;


/* Object declaration */
#define XFDASHBOARD_TYPE_IMAGE_CONTENT				(xfdashboard_image_content_get_type())
#define XFDASHBOARD_IMAGE_CONTENT(obj)				(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_IMAGE_CONTENT, XfdashboardImageContent))
#define XFDASHBOARD_IS_IMAGE_CONTENT(obj)			(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_IMAGE_CONTENT))
#define XFDASHBOARD_IMAGE_CONTENT_CLASS(klass)		(G_TYPE_CHECK_CLASS_CAST((klass), XFDASHBOARD_TYPE_IMAGE_CONTENT, XfdashboardImageContentClass))
#define XFDASHBOARD_IS_IMAGE_CONTENT_CLASS(klass)	(G_TYPE_CHECK_CLASS_TYPE((klass), XFDASHBOARD_TYPE_IMAGE_CONTENT))
#define XFDASHBOARD_IMAGE_CONTENT_GET_CLASS(obj)	(G_TYPE_INSTANCE_GET_CLASS((obj), XFDASHBOARD_TYPE_IMAGE_CONTENT, XfdashboardImageContentClass))

typedef struct _XfdashboardImageContent				XfdashboardImageContent;
typedef struct _XfdashboardImageContentClass		XfdashboardImageContentClass;
typedef struct _XfdashboardImageContentPrivate		XfdashboardImageContentPrivate;

/**
 * XfdashboardImageContent:
 *
 * The #XfdashboardImageContent structure contains only private data and
 * should be accessed using the provided API
 */
struct _XfdashboardImageContent
{
	/*< private >*/
	/* Parent instance */
	GObject								parent_instance;

	/* Private structure */
	XfdashboardImageContentPrivate		*priv;
};

/**
 * XfdashboardImageContentClass:
 * @loaded: Class handler for the #XfdashboardImageContentClass::loaded signal
 * @loading_failed: Class handler for the #XfdashboardImageContentClass::loading_failed signal
 *
 * The #XfdashboardImageContentClass structure contains only private data
 */
struct _XfdashboardImageContentClass
{
	/*< private >*/
	/* Parent class */
	GObjectClass						parent_class;

	/*< public >*/
	/* Virtual functions */
	void (*loaded)(XfdashboardImageContent *self);
	void (*loading_failed)(XfdashboardImageContent *self);
};

/* Public API */
GType xfdashboard_image_content_get_type(void) G_GNUC_CONST;

XfdashboardContent* xfdashboard_image_content_new(XfdashboardImageInfo *inImageInfo);

XfdashboardImageContentLoadingState xfdashboard_image_content_get_loading_state(XfdashboardImageContent *self);

void xfdashboard_image_content_force_load(XfdashboardImageContent *self);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_IMAGE_CONTENT__ */
