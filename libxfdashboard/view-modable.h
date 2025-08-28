/*
 * view-modable: An interface which can be inherited by views to support
 *               selectable view modes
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

#ifndef __LIBXFDASHBOARD_VIEW_MODABLE__
#define __LIBXFDASHBOARD_VIEW_MODABLE__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <glib-object.h>

#include <libxfdashboard/focusable.h>
#include <libxfdashboard/image-info.h>

G_BEGIN_DECLS

/* Object declaration (XfdashboardViewMode) */
#define XFDASHBOARD_TYPE_VIEW_MODE						(xfdashboard_view_mode_get_type())

typedef struct _XfdashboardViewMode						XfdashboardViewMode;


/* Public API (XfdashboardViewMode) */
GType xfdashboard_view_mode_get_type(void) G_GNUC_CONST;

XfdashboardViewMode* xfdashboard_view_mode_ref(XfdashboardViewMode *self);
void xfdashboard_view_mode_unref(XfdashboardViewMode *self);

gint xfdashboard_view_mode_compare(const XfdashboardViewMode *inLeft, const XfdashboardViewMode *inRight);
gboolean xfdashboard_view_mode_equal(const XfdashboardViewMode *inLeft, const XfdashboardViewMode *inRight);

const gchar* xfdashboard_view_mode_get_id(const XfdashboardViewMode *self);
const gchar* xfdashboard_view_mode_get_name(const XfdashboardViewMode *self);
XfdashboardImageInfo* xfdashboard_view_mode_get_icon(const XfdashboardViewMode *self);


/* Object declaration (XfdashboardParamSpecViewMode) */
#define XFDASHBOARD_TYPE_PARAM_SPEC_VIEW_MODE			(xfdashboard_param_spec_view_mode_get_type())
#define XFDASHBOARD_PARAM_SPEC_VIEW_MODE(pspec)			(G_TYPE_CHECK_INSTANCE_CAST((pspec), XFDASHBOARD_TYPE_PARAM_SPEC_VIEW_MODE, XfdashboardParamSpecViewMode))
#define XFDASHBOARD_IS_PARAM_SPEC_VIEW_MODE(pspec)		(G_TYPE_CHECK_INSTANCE_TYPE((pspec), XFDASHBOARD_TYPE_PARAM_SPEC_VIEW_MODE))

typedef struct _XfdashboardParamSpecViewMode			XfdashboardParamSpecViewMode;


/* Public API (XfdashboardParamSpecViewMode) */
GType xfdashboard_param_spec_view_mode_get_type(void);

GParamSpec* xfdashboard_param_spec_view_mode(const gchar *inName,
												const gchar *inNick,
												const gchar *inBlurb,
												XfdashboardViewMode *inDefaultValue,
												GParamFlags inFlags);


/* IMPLEMENTATION: Public API (GValue) */
/**
 * XFDASHBOARD_VALUE_HOLDS_VIEW_MODE:
 * @x: a #GValue
 *
 * Evaluates to %TRUE if @x holds a #XfdashboardViewMode<!-- -->.
 */
#define XFDASHBOARD_VALUE_HOLDS_VIEW_MODE(x)			(G_VALUE_HOLDS((x), XFDASHBOARD_TYPE_VIEW_MODE))

void xfdashboard_value_set_view_mode(GValue *ioValue, const XfdashboardViewMode *inViewMode);
XfdashboardViewMode* xfdashboard_value_get_view_mode(const GValue *inValue);


/* Interface declaration (XfdashboardViewModable) */
#define XFDASHBOARD_TYPE_VIEW_MODABLE					(xfdashboard_view_modable_get_type())
#define XFDASHBOARD_VIEW_MODABLE(obj)					(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_VIEW_MODABLE, XfdashboardViewModable))
#define XFDASHBOARD_IS_VIEW_MODABLE(obj)				(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_VIEW_MODABLE))
#define XFDASHBOARD_VIEW_MODABLE_GET_IFACE(obj)			(G_TYPE_INSTANCE_GET_INTERFACE((obj), XFDASHBOARD_TYPE_VIEW_MODABLE, XfdashboardViewModableInterface))

typedef struct _XfdashboardViewModable					XfdashboardViewModable;
typedef struct _XfdashboardViewModableInterface			XfdashboardViewModableInterface;

/**
 * XfdashboardViewModableInterface:
 *
 * The #XfdashboardViewModableInterface structure contains only private data
 */
struct _XfdashboardViewModableInterface
{
	/*< private >*/
	/* Parent interface */
	GTypeInterface				parent_interface;

	/*< public >*/
	/* Virtual functions */

	/* Signals */
	void (*view_mode_added)(XfdashboardViewModable *self, XfdashboardViewMode *inViewMode);
	void (*view_mode_removed)(XfdashboardViewModable *self, XfdashboardViewMode *inViewMode);

	void (*view_mode_activated)(XfdashboardViewModable *self, XfdashboardViewMode *inViewMode);
	void (*view_mode_deactivated)(XfdashboardViewModable *self, XfdashboardViewMode *inViewMode);

	void (*view_mode_changed)(XfdashboardViewModable *self, XfdashboardViewMode *inOldViewMode);

	/* Binding actions */
	gboolean (*view_mode_activate)(XfdashboardViewModable *self,
									XfdashboardFocusable *inSource,
									const gchar *inAction,
									const gchar *inDetail);
};


/* Public declaration */
/**
 * XfdashboardViewModeVfuncs:
 * @activate: Virtual function called when view mode is activated to set up view
 *   for this view mode
 * @layout_changed: Virtual function called when the view mode should update its
 *   layouting components
 * @deactivate: Virtual function called when view mode is deactivated to clean
 *   up view from this view mode
 * @find_child: Virtual function called to find child in direction of
 *   provided widget in view for view mode
 * @destroy: Virtual function called when view mode is destroyed
 *
 * The #XfdashboardViewModableInterface structure contains callback functions.
 */
struct _XfdashboardViewModeVfuncs
{
	void (*activate)(XfdashboardViewModable *self, XfdashboardViewMode *inViewMode);
	void (*layout_changed)(XfdashboardViewModable *self, XfdashboardViewMode *inViewMode);
	void (*deactivate)(XfdashboardViewModable *self, XfdashboardViewMode *inViewMode);

	void (*prepare_child)(XfdashboardViewModable *self,
							XfdashboardViewMode *inViewMode,
							GtkWidget *inChild,
							gpointer inHint);
	GtkWidget* (*find_child)(XfdashboardViewModable *self,
								XfdashboardViewMode *inViewMode,
								GtkWidget *inChild,
								XfdashboardSelectionTarget inDirection);
};

typedef struct _XfdashboardViewModeVfuncs	XfdashboardViewModeVfuncs;


/* Public API (XfdashboardViewModable) */
GType xfdashboard_view_modable_get_type(void) G_GNUC_CONST;

GList* xfdashboard_view_modable_get_view_modes(XfdashboardViewModable *self);
XfdashboardViewMode* xfdashboard_view_modable_get_view_mode_by_id(XfdashboardViewModable *self,
																	const gchar *inID);
XfdashboardViewMode* xfdashboard_view_modable_add_view_mode(XfdashboardViewModable *self,
															const gchar *inID,
															const gchar *inName,
															XfdashboardImageInfo *inIcon,
															XfdashboardViewModeVfuncs *inVfuncs,
															gpointer inUserData,
															GDestroyNotify inUserDataDestroyCallback);
void xfdashboard_view_modable_remove_view_mode(XfdashboardViewModable *self,
												XfdashboardViewMode *inViewMode);

XfdashboardViewMode* xfdashboard_view_modable_get_active_view_mode(XfdashboardViewModable *self);
void xfdashboard_view_modable_set_active_view_mode(XfdashboardViewModable *self, XfdashboardViewMode *inViewMode);

void xfdashboard_view_modable_init_vfuncs(XfdashboardViewModeVfuncs *ioVfuncs);
void xfdashboard_view_modable_layout_changed(XfdashboardViewModable *self);
void xfdashboard_view_modable_prepare_child(XfdashboardViewModable *self,
											GtkWidget *inChild,
											gpointer inHint);
GtkWidget* xfdashboard_view_modable_find_child(XfdashboardViewModable *self,
												GtkWidget *inChild,
												XfdashboardSelectionTarget inDirection);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_VIEW_MODABLE__ */
