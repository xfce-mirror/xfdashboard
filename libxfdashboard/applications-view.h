/*
 * applications-view: A view showing all installed applications as menu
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

#ifndef __LIBXFDASHBOARD_APPLICATIONS_VIEW__
#define __LIBXFDASHBOARD_APPLICATIONS_VIEW__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <garcon/garcon.h>

#include <libxfdashboard/view.h>

G_BEGIN_DECLS

/* Public definitions */
/**
 * XfdashboardApplicationsViewCreationHintsType:
 * @XFDASHBOARD_APPLICATIONS_VIEW_CREATION_HINTS_TYPE_APP_INFO: A widget for a#GAppInfo should be created.
 *   See #XfdashboardApplicationsViewCreationHints.appInfo.
 * @XFDASHBOARD_APPLICATIONS_VIEW_CREATION_HINTS_TYPE_MENU: A widget for a #GarconMenu should be created.
 *   See #XfdashboardApplicationsViewCreationHints.menu.
 * @XFDASHBOARD_APPLICATIONS_VIEW_CREATION_HINTS_TYPE_PARENT_MENU: A widget for a "parent-menu" entry should be created.
 * @XFDASHBOARD_APPLICATIONS_VIEW_CREATION_HINTS_TYPE_ALL_APPLICATIONS_MENU: A widget for a "all application" entry should be created.
 *
 * Determines how a view should fit into a view embedder.
 */
typedef enum /*< prefix=XFDASHBOARD_APPLICATIONS_VIEW_CREATION_HINTS_TYPE >*/
{
	XFDASHBOARD_APPLICATIONS_VIEW_CREATION_HINTS_TYPE_APP_INFO,
	XFDASHBOARD_APPLICATIONS_VIEW_CREATION_HINTS_TYPE_MENU,
	XFDASHBOARD_APPLICATIONS_VIEW_CREATION_HINTS_TYPE_PARENT_MENU,
	XFDASHBOARD_APPLICATIONS_VIEW_CREATION_HINTS_TYPE_ALL_APPLICATIONS_MENU
} XfdashboardApplicationsViewCreationHintsType;

/**
 * XfdashboardApplicationsViewCreationHints:
 * @type: The kind of widget to create, see
 *   #XfdashboardApplicationsViewCreationHintsType.
 * @appInfo: (nullable): The #GAppInfo to create a widget for and required if
 *   @type is  %XFDASHBOARD_APPLICATIONS_VIEW_CREATION_HINTS_TYPE_APP_INFO,
 *   otherwise it should be %NULL. The structure does not take ownership of it.
 * @menu: (nullable): The #GarconMenu to create a widget for and required if
 *   @type is %XFDASHBOARD_APPLICATIONS_VIEW_CREATION_HINTS_TYPE_MENU,
 *   otherwise it should be %NULL. The structure does not take ownership of it.
 *
 * Holds the information needed by the view mode widget creation function to
 * create a widget for an application, a menu or a parent menu in the
 * applications view.
 */
typedef struct _XfdashboardApplicationsViewCreationHints		XfdashboardApplicationsViewCreationHints;
struct _XfdashboardApplicationsViewCreationHints
{
	XfdashboardApplicationsViewCreationHintsType	type;
	GAppInfo										*appInfo;
	GarconMenu										*menu;
};


/* Object declaration */
#define XFDASHBOARD_TYPE_APPLICATIONS_VIEW				(xfdashboard_applications_view_get_type())
#define XFDASHBOARD_APPLICATIONS_VIEW(obj)				(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_APPLICATIONS_VIEW, XfdashboardApplicationsView))
#define XFDASHBOARD_IS_APPLICATIONS_VIEW(obj)			(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_APPLICATIONS_VIEW))
#define XFDASHBOARD_APPLICATIONS_VIEW_CLASS(klass)		(G_TYPE_CHECK_CLASS_CAST((klass), XFDASHBOARD_TYPE_APPLICATIONS_VIEW, XfdashboardApplicationsViewClass))
#define XFDASHBOARD_IS_APPLICATIONS_VIEW_CLASS(klass)	(G_TYPE_CHECK_CLASS_TYPE((klass), XFDASHBOARD_TYPE_APPLICATIONS_VIEW))
#define XFDASHBOARD_APPLICATIONS_VIEW_GET_CLASS(obj)	(G_TYPE_INSTANCE_GET_CLASS((obj), XFDASHBOARD_TYPE_APPLICATIONS_VIEW, XfdashboardApplicationsViewClass))

typedef struct _XfdashboardApplicationsView				XfdashboardApplicationsView; 
typedef struct _XfdashboardApplicationsViewClass		XfdashboardApplicationsViewClass;
typedef struct _XfdashboardApplicationsViewPrivate		XfdashboardApplicationsViewPrivate;

/**
 * XfdashboardApplicationsView:
 *
 * The #XfdashboardApplicationsView structure contains only private data and
 * should be accessed using the provided API
 */
struct _XfdashboardApplicationsView
{
	/*< private >*/
	/* Parent instance */
	XfdashboardView						parent_instance;

	/* Private structure */
	XfdashboardApplicationsViewPrivate	*priv;
};

/**
 * XfdashboardApplicationsViewClass:
 *
 * The #XfdashboardApplicationsViewClass structure contains only private data
 */
struct _XfdashboardApplicationsViewClass
{
	/*< private >*/
	/* Parent class */
	XfdashboardViewClass				parent_class;
};


/* Public API */
GType xfdashboard_applications_view_get_type(void) G_GNUC_CONST;

gint xfdashboard_applications_view_get_spacing(XfdashboardApplicationsView *self);
void xfdashboard_applications_view_set_spacing(XfdashboardApplicationsView *self, const gint inSpacing);

XfdashboardImageInfo* xfdashboard_applications_view_get_parent_menu_icon(XfdashboardApplicationsView *self);
void xfdashboard_applications_view_set_parent_menu_icon(XfdashboardApplicationsView *self, XfdashboardImageInfo *inIcon);

const gchar* xfdashboard_applications_view_get_format_title_only(XfdashboardApplicationsView *self);
void xfdashboard_applications_view_set_format_title_only(XfdashboardApplicationsView *self, const gchar *inFormat);

const gchar* xfdashboard_applications_view_get_format_title_description(XfdashboardApplicationsView *self);
void xfdashboard_applications_view_set_format_title_description(XfdashboardApplicationsView *self, const gchar *inFormat);

gboolean xfdashboard_applications_view_get_show_all_apps(XfdashboardApplicationsView *self);
void xfdashboard_applications_view_set_show_all_apps(XfdashboardApplicationsView *self, gboolean inShowAllApps);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_APPLICATIONS_VIEW__ */
