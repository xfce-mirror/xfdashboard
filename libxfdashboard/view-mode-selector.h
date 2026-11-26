/*
 * view-mode-selector: A selector for registered view modes of active view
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

#ifndef __LIBXFDASHBOARD_VIEW_MODE_SELECTOR__
#define __LIBXFDASHBOARD_VIEW_MODE_SELECTOR__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <gtk/gtk.h>

#include <libxfdashboard/actor.h>
#include <libxfdashboard/toggle-button.h>

G_BEGIN_DECLS

/* Object declaration */
#define XFDASHBOARD_TYPE_VIEW_MODE_SELECTOR				(xfdashboard_view_mode_selector_get_type())
#define XFDASHBOARD_VIEW_MODE_SELECTOR(obj)				(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_VIEW_MODE_SELECTOR, XfdashboardViewModeSelector))
#define XFDASHBOARD_IS_VIEW_MODE_SELECTOR(obj)			(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_VIEW_MODE_SELECTOR))
#define XFDASHBOARD_VIEW_MODE_SELECTOR_CLASS(klass)		(G_TYPE_CHECK_CLASS_CAST((klass), XFDASHBOARD_TYPE_VIEW_MODE_SELECTOR, XfdashboardViewModeSelectorClass))
#define XFDASHBOARD_IS_VIEW_MODE_SELECTOR_CLASS(klass)	(G_TYPE_CHECK_CLASS_TYPE((klass), XFDASHBOARD_TYPE_VIEW_MODE_SELECTOR))
#define XFDASHBOARD_VIEW_MODE_SELECTOR_GET_CLASS(obj)	(G_TYPE_INSTANCE_GET_CLASS((obj), XFDASHBOARD_TYPE_VIEW_MODE_SELECTOR, XfdashboardViewModeSelectorClass))

typedef struct _XfdashboardViewModeSelector				XfdashboardViewModeSelector;
typedef struct _XfdashboardViewModeSelectorPrivate		XfdashboardViewModeSelectorPrivate;
typedef struct _XfdashboardViewModeSelectorClass		XfdashboardViewModeSelectorClass;

/**
 * XfdashboardViewModeSelector:
 *
 * The #XfdashboardViewModeSelector structure contains only private data and
 * should be accessed using the provided API
 */
struct _XfdashboardViewModeSelector
{
	/*< private >*/
	/* Parent instance */
	XfdashboardActor			parent_instance;

	/* Private structure */
	XfdashboardViewModeSelectorPrivate	*priv;
};

/**
 * XfdashboardViewModeSelectorClass:
 * @state_changed: Class handler for the #XfdashboardViewModeSelectorClass::state_changed signal
 *
 * The #XfdashboardViewModeSelectorClass structure contains only private data
 */
struct _XfdashboardViewModeSelectorClass
{
	/*< private >*/
	/* Parent class */
	XfdashboardActorClass		parent_class;

	/*< public >*/
	/* Signals */
	void (*state_changed)(XfdashboardViewModeSelector *self, XfdashboardToggleButton *inButton);
};

/* Public API */
GType xfdashboard_view_mode_selector_get_type(void) G_GNUC_CONST;

GtkWidget* xfdashboard_view_mode_selector_new(void);

gint xfdashboard_view_mode_selector_get_spacing(XfdashboardViewModeSelector *self);
void xfdashboard_view_mode_selector_set_spacing(XfdashboardViewModeSelector *self, gint inSpacing);

GtkOrientation xfdashboard_view_mode_selector_get_orientation(XfdashboardViewModeSelector *self);
void xfdashboard_view_mode_selector_set_orientation(XfdashboardViewModeSelector *self, GtkOrientation inOrientation);

GtkPolicyType xfdashboard_view_mode_selector_get_policy(XfdashboardViewModeSelector *self);
void xfdashboard_view_mode_selector_set_policy(XfdashboardViewModeSelector *self, GtkPolicyType inPolicy);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_VIEW_MODE_SELECTOR__ */
