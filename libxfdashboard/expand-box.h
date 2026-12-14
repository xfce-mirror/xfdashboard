/*
 * collapse-box: A collapsable actor for one child widget with capability to
 *               collapse and expand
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

#ifndef __LIBXFDASHBOARD_EXPAND_BOX__
#define __LIBXFDASHBOARD_EXPAND_BOX__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <gtk/gtk.h>

#include <libxfdashboard/actor.h>

G_BEGIN_DECLS

/* Object declaration */
#define XFDASHBOARD_TYPE_EXPAND_BOX				(xfdashboard_expand_box_get_type())
#define XFDASHBOARD_EXPAND_BOX(obj)				(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_EXPAND_BOX, XfdashboardExpandBox))
#define XFDASHBOARD_IS_EXPAND_BOX(obj)			(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_EXPAND_BOX))
#define XFDASHBOARD_EXPAND_BOX_CLASS(klass)		(G_TYPE_CHECK_CLASS_CAST((klass), XFDASHBOARD_TYPE_EXPAND_BOX, XfdashboardExpandBoxClass))
#define XFDASHBOARD_IS_EXPAND_BOX_CLASS(klass)	(G_TYPE_CHECK_CLASS_TYPE((klass), XFDASHBOARD_TYPE_EXPAND_BOX))
#define XFDASHBOARD_EXPAND_BOX_GET_CLASS(obj)		(G_TYPE_INSTANCE_GET_CLASS((obj), XFDASHBOARD_TYPE_EXPAND_BOX, XfdashboardExpandBoxClass))

typedef struct _XfdashboardExpandBox				XfdashboardExpandBox; 
typedef struct _XfdashboardExpandBoxClass			XfdashboardExpandBoxClass;
typedef struct _XfdashboardExpandBoxPrivate		XfdashboardExpandBoxPrivate;

/**
 * XfdashboardExpandBox:
 *
 * The #XfdashboardExpandBox structure contains only private data and
 * should be accessed using the provided API
 */
struct _XfdashboardExpandBox
{
	/*< private >*/
	/* Parent instance */
	XfdashboardActor				parent_instance;

	/* Private structure */
	XfdashboardExpandBoxPrivate	*priv;
};

/**
 * XfdashboardExpandBoxClass:
 * @collapse_changed: Class handler for the #XfdashboardExpandBoxClass::collapse-changed signal
 *
 * The #XfdashboardExpandBoxClass structure contains only private data
 */
struct _XfdashboardExpandBoxClass
{
	/*< private >*/
	/* Parent class */
	XfdashboardActorClass			parent_class;

	/*< public >*/
	/* Virtual functions */
	void (*collapse_changed)(XfdashboardExpandBox *self, gboolean isCollapsed);
};

/* Public API */
GType xfdashboard_expand_box_get_type(void);

GtkWidget* xfdashboard_expand_box_new(void);

gboolean xfdashboard_expand_box_get_collapsed(XfdashboardExpandBox *self);
void xfdashboard_expand_box_set_collapsed(XfdashboardExpandBox *self, gboolean inCollapsed);

GtkPositionType xfdashboard_expand_box_get_expand_direction(XfdashboardExpandBox *self);
void xfdashboard_expand_box_set_expand_direction(XfdashboardExpandBox *self, GtkPositionType inPosition);

gint xfdashboard_expand_box_get_collapsed_size(XfdashboardExpandBox *self);
void xfdashboard_expand_box_set_collapsed_size(XfdashboardExpandBox *self, gint inCollapsedSize);

gfloat xfdashboard_expand_box_get_expand_progress(XfdashboardExpandBox *self);
void xfdashboard_expand_box_set_expand_progress(XfdashboardExpandBox *self, gfloat inProgress);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_EXPAND_BOX__ */
