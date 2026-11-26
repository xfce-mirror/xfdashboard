/*
 * search-box: An editable text-box to perform search requests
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

#ifndef __LIBXFDASHBOARD_SEARCH_BOX__
#define __LIBXFDASHBOARD_SEARCH_BOX__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <gtk/gtk.h>

#include <libxfdashboard/edit-box.h>

G_BEGIN_DECLS

/* Object declaration */
#define XFDASHBOARD_TYPE_SEARCH_BOX				(xfdashboard_search_box_get_type())
#define XFDASHBOARD_SEARCH_BOX(obj)				(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_SEARCH_BOX, XfdashboardSearchBox))
#define XFDASHBOARD_IS_SEARCH_BOX(obj)			(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_SEARCH_BOX))
#define XFDASHBOARD_SEARCH_BOX_CLASS(klass)		(G_TYPE_CHECK_CLASS_CAST((klass), XFDASHBOARD_TYPE_SEARCH_BOX, XfdashboardSearchBoxClass))
#define XFDASHBOARD_IS_SEARCH_BOX_CLASS(klass)	(G_TYPE_CHECK_CLASS_TYPE((klass), XFDASHBOARD_TYPE_SEARCH_BOX))
#define XFDASHBOARD_SEARCH_BOX_GET_CLASS(obj)	(G_TYPE_INSTANCE_GET_CLASS((obj), XFDASHBOARD_TYPE_SEARCH_BOX, XfdashboardSearchBoxClass))

typedef struct _XfdashboardSearchBox			XfdashboardSearchBox;
typedef struct _XfdashboardSearchBoxClass		XfdashboardSearchBoxClass;
typedef struct _XfdashboardSearchBoxPrivate		XfdashboardSearchBoxPrivate;

/**
 * XfdashboardSearchBox:
 *
 * The #XfdashboardSearchBox structure contains only private data and
 * should be accessed using the provided API
 */
struct _XfdashboardSearchBox
{
	/*< private >*/
	/* Parent instance */
	XfdashboardEditBox				parent_instance;

	/* Private structure */
	XfdashboardSearchBoxPrivate		*priv;
};

/**
 * XfdashboardSearchBoxClass:
 *
 * The #XfdashboardSearchBoxClass structure contains only private data
 */
struct _XfdashboardSearchBoxClass
{
	/*< private >*/
	/* Parent class */
	XfdashboardEditBoxClass			parent_class;

	/*< public >*/
	/* Signals */
};


/* Public API */
GType xfdashboard_search_box_get_type(void) G_GNUC_CONST;

GtkWidget* xfdashboard_search_box_new(void);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_SEARCH_BOX__ */
