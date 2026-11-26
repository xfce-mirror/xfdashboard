/*
 * search-container: A container for results from a search provider which has a
 *                   header and container for items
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

#ifndef __LIBXFDASHBOARD_SEARCH_CONTAINER__
#define __LIBXFDASHBOARD_SEARCH_CONTAINER__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <libxfdashboard/actor.h>
#include <libxfdashboard/search-context.h>
#include <libxfdashboard/search-provider.h>

G_BEGIN_DECLS

#define XFDASHBOARD_TYPE_SEARCH_CONTAINER				(xfdashboard_search_container_get_type())
#define XFDASHBOARD_SEARCH_CONTAINER(obj)				(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_SEARCH_CONTAINER, XfdashboardSearchContainer))
#define XFDASHBOARD_IS_SEARCH_CONTAINER(obj)			(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_SEARCH_CONTAINER))
#define XFDASHBOARD_SEARCH_CONTAINER_CLASS(klass)		(G_TYPE_CHECK_CLASS_CAST((klass), XFDASHBOARD_TYPE_SEARCH_CONTAINER, XfdashboardSearchContainerClass))
#define XFDASHBOARD_IS_SEARCH_CONTAINER_CLASS(klass)	(G_TYPE_CHECK_CLASS_TYPE((klass), XFDASHBOARD_TYPE_SEARCH_CONTAINER))
#define XFDASHBOARD_SEARCH_CONTAINER_GET_CLASS(obj)		(G_TYPE_INSTANCE_GET_CLASS((obj), XFDASHBOARD_TYPE_SEARCH_CONTAINER, XfdashboardSearchContainerClass))

typedef struct _XfdashboardSearchContainer				XfdashboardSearchContainer;
typedef struct _XfdashboardSearchContainerClass			XfdashboardSearchContainerClass;
typedef struct _XfdashboardSearchContainerPrivate		XfdashboardSearchContainerPrivate;

struct _XfdashboardSearchContainer
{
	/*< private >*/
	/* Parent instance */
	XfdashboardActor						parent_instance;

	/* Private structure */
	XfdashboardSearchContainerPrivate		*priv;
};

struct _XfdashboardSearchContainerClass
{
	/*< private >*/
	/* Parent class */
	XfdashboardActorClass					parent_class;

	/*< public >*/
	/* Signals */
	void (*provider_clicked)(XfdashboardSearchContainer *self);
	void (*results_updated)(XfdashboardSearchContainer *self);
};

/* Public API */
GType xfdashboard_search_container_get_type(void) G_GNUC_CONST;

GtkWidget* xfdashboard_search_container_new(XfdashboardSearchContext *inContext,
												XfdashboardSearchProvider *inProvider);

XfdashboardSearchContext* xfdashboard_search_container_get_context(XfdashboardSearchContainer *self);
XfdashboardSearchProvider* xfdashboard_search_container_get_provider(XfdashboardSearchContainer *self);
XfdashboardSearchTerms* xfdashboard_search_container_get_search_terms(XfdashboardSearchContainer *self);

gint xfdashboard_search_container_get_spacing(XfdashboardSearchContainer *self);
void xfdashboard_search_container_set_spacing(XfdashboardSearchContainer *self, const gint inSpacing);

const gchar* xfdashboard_search_container_get_title_format(XfdashboardSearchContainer *self);
void xfdashboard_search_container_set_title_format(XfdashboardSearchContainer *self, const gchar *inFormat);

// TODO: gint xfdashboard_search_container_get_initial_result_size(XfdashboardSearchContainer *self);
// TODO: void xfdashboard_search_container_set_initial_result_size(XfdashboardSearchContainer *self, const gint inSize);

// TODO: gint xfdashboard_search_container_get_more_result_size(XfdashboardSearchContainer *self);
// TODO: void xfdashboard_search_container_set_more_result_size(XfdashboardSearchContainer *self, const gint inSize);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_SEARCH_CONTAINER__ */
