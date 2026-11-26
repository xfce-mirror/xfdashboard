/*
 * view-mode: A view mode selectable in views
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

#ifndef __LIBXFDASHBOARD_VIEW_MODE__
#define __LIBXFDASHBOARD_VIEW_MODE__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <glib-object.h>

#include <libxfdashboard/focusable.h>
#include <libxfdashboard/image-info.h>

G_BEGIN_DECLS

/* Object declaration */
#define XFDASHBOARD_TYPE_VIEW_MODE				(xfdashboard_view_mode_get_type())
#define XFDASHBOARD_VIEW_MODE(obj)				(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_VIEW_MODE, XfdashboardViewMode))
#define XFDASHBOARD_IS_VIEW_MODE(obj)			(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_VIEW_MODE))
#define XFDASHBOARD_VIEW_MODE_CLASS(klass)		(G_TYPE_CHECK_CLASS_CAST((klass), XFDASHBOARD_TYPE_VIEW_MODE, XfdashboardViewModeClass))
#define XFDASHBOARD_IS_VIEW_MODE_CLASS(klass)	(G_TYPE_CHECK_CLASS_TYPE((klass), XFDASHBOARD_TYPE_VIEW_MODE))
#define XFDASHBOARD_VIEW_MODE_GET_CLASS(obj)	(G_TYPE_INSTANCE_GET_CLASS((obj), XFDASHBOARD_TYPE_VIEW_MODE, XfdashboardViewModeClass))

typedef struct _XfdashboardViewMode				XfdashboardViewMode;
typedef struct _XfdashboardViewModePrivate		XfdashboardViewModePrivate;
typedef struct _XfdashboardViewModeClass		XfdashboardViewModeClass;

/**
 * XfdashboardViewMode:
 *
 * The #XfdashboardViewMode structure contains only private data and should be
 * accessed using the provided API
 */
struct _XfdashboardViewMode
{
	/*< private >*/
	/* Parent instance */
	GObject							parent_instance;

	/* Private structure */
	XfdashboardViewModePrivate		*priv;
};

/**
 * XfdashboardViewModeClass:
 *
 * The #XfdashboardViewModeClass structure contains only private data
 */
struct _XfdashboardViewModeClass
{
	/*< private >*/
	/* Parent class */
	GObjectClass					parent_class;
};


/* Public API */
GType xfdashboard_view_mode_get_type(void) G_GNUC_CONST;

const gchar* xfdashboard_view_mode_get_id(const XfdashboardViewMode *self);
const gchar* xfdashboard_view_mode_get_name(const XfdashboardViewMode *self);
XfdashboardImageInfo* xfdashboard_view_mode_get_icon(const XfdashboardViewMode *self);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_VIEW_MODE__ */
