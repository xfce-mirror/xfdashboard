/*
 * utils: Common functions, helpers and definitions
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

#ifndef __LIBXFDASHBOARD_UTILS__
#define __LIBXFDASHBOARD_UTILS__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <glib.h>
#include <glib-object.h>
#include <gtk/gtk.h>

#include <libxfdashboard/popup-menu.h>
#include <libxfdashboard/window-tracker-workspace.h>
#include <libxfdashboard/scene.h>
#include <libxfdashboard/stage.h>

G_BEGIN_DECLS

/* Public API */
gboolean xfdashboard_is_valid_id(const gchar *inString);

void xfdashboard_notify(const gchar *inIconString,
						const gchar *inMessage, ...)
						G_GNUC_PRINTF(2, 3);

gboolean xfdashboard_parse_rgba_color(const gchar *inString, GdkRGBA *outColor);

gchar* xfdashboard_get_enum_value_name(GType inEnumClass, gint inValue);
gint xfdashboard_get_enum_value_from_nickname(GType inEnumClass, const gchar *inNickname);

gchar** xfdashboard_split_string(const gchar *inString, const gchar *inDelimiters);
gboolean xfdashboard_strv_equal(const gchar **inLeft, const gchar **inRight);

GAppLaunchContext* xfdashboard_create_app_context(XfdashboardWindowTrackerWorkspace *inWorkspace);

gboolean xfdashboard_transform_coords_from_widget_to_stage(GtkWidget *inSourceWidget,
															gint inWidgetX, gint inWidgetY,
															gint *outStageX, gint *outStageY);

gboolean xfdashboard_transform_coords_from_stage_to_widget(GtkWidget *inDestWidget,
															gint inStageX, gint inStageY,
															gint *outWidgetX, gint *outWidgetY);

XfdashboardScene* xfdashboard_get_scene_of_widget(GtkWidget *inWidget);

guint xfdashboard_populate_popup_window_menu_items_for_app_info(XfdashboardPopupMenu *inMenu,
																GAppInfo *inAppInfo);
guint xfdashboard_populate_popup_window_menu_items_for_desktop_action(XfdashboardPopupMenu *inMenu,
																		GAppInfo *inAppInfo);

gint xfdashboard_strcmp0_utf8_nocase(const gchar *inLeft, const gchar *inRight);

guint xfdashboard_variant_hash(GVariant *inValue);

XfdashboardStage* xfdashboard_stage_of_widget(GtkWidget *inWidget);

#if !GLIB_CHECK_VERSION(2, 80, 0)
/**
 * GTYPE_TO_POINTER:
 * @gtype: A #GType to stuff into the pointer
 *
 * Stuffs the #GType specified at @gtype into a pointer type.
 */
#define GTYPE_TO_POINTER(gtype) ((gpointer)(guintptr)(gtype))

/**
 * GPOINTER_TO_TYPE:
 * @pointer: A pointer to extract a #GType from
 *
 * Extracts a #GType from a pointer. The #GType must have been stored in the
 * pointer with GTYPE_TO_POINTER().
 */
#define GPOINTER_TO_TYPE(pointer) ((GType)(guintptr)(pointer))
#endif

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_UTILS__ */
