/*
 * search-provider: Abstract class for search providers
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

#ifndef __LIBXFDASHBOARD_SEARCH_PROVIDER__
#define __LIBXFDASHBOARD_SEARCH_PROVIDER__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <gtk/gtk.h>

#include <libxfdashboard/image-info.h>
#include <libxfdashboard/search-result-set.h>
#include <libxfdashboard/search-terms.h>
#include <libxfdashboard/view-mode.h>

G_BEGIN_DECLS

/* Object declaration */
#define XFDASHBOARD_TYPE_SEARCH_PROVIDER				(xfdashboard_search_provider_get_type())
#define XFDASHBOARD_SEARCH_PROVIDER(obj)				(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_SEARCH_PROVIDER, XfdashboardSearchProvider))
#define XFDASHBOARD_IS_SEARCH_PROVIDER(obj)				(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_SEARCH_PROVIDER))
#define XFDASHBOARD_SEARCH_PROVIDER_CLASS(klass)		(G_TYPE_CHECK_CLASS_CAST((klass), XFDASHBOARD_TYPE_SEARCH_PROVIDER, XfdashboardSearchProviderClass))
#define XFDASHBOARD_IS_SEARCH_PROVIDER_CLASS(klass)		(G_TYPE_CHECK_CLASS_TYPE((klass), XFDASHBOARD_TYPE_SEARCH_PROVIDER))
#define XFDASHBOARD_SEARCH_PROVIDER_GET_CLASS(obj)		(G_TYPE_INSTANCE_GET_CLASS((obj), XFDASHBOARD_TYPE_SEARCH_PROVIDER, XfdashboardSearchProviderClass))

typedef struct _XfdashboardSearchProvider				XfdashboardSearchProvider;
typedef struct _XfdashboardSearchProviderClass			XfdashboardSearchProviderClass;
typedef struct _XfdashboardSearchProviderPrivate		XfdashboardSearchProviderPrivate;

/**
 * XfdashboardSearchProvider:
 *
 * The #XfdashboardSearchProvider structure contains only private data and
 * should be accessed using the provided API
 */
struct _XfdashboardSearchProvider
{
	/*< private >*/
	/* Parent instance */
	GObject								parent_instance;

	/* Private structure */
	XfdashboardSearchProviderPrivate	*priv;
};

/**
 * XfdashboardSearchProviderClass:
 *
 * The #XfdashboardSearchProviderClass structure contains only private data
 */
struct _XfdashboardSearchProviderClass
{
	/*< private >*/
	/* Parent class */
	GObjectClass						parent_class;

	/*< public >*/
	/* Virtual functions */
	XfdashboardSearchResultSet* (*get_results)(XfdashboardSearchProvider *self,
												XfdashboardSearchTerms *inTerms,
												XfdashboardSearchResultSet *inPreviousResultSet,
												GError **outError);

	const gchar* (*get_result_name)(XfdashboardSearchProvider *self,
									GVariant *inResultItem);
	const gchar* (*get_result_description)(XfdashboardSearchProvider *self,
											GVariant *inResultItem);
	XfdashboardImageInfo* (*get_result_icon)(XfdashboardSearchProvider *self,
												GVariant *inResultItem);


	gboolean (*supports_view_mode)(XfdashboardSearchProvider *self,
									XfdashboardViewMode *inViewMode);
	GtkWidget* (*create_result_widget)(XfdashboardSearchProvider *self,
										GVariant *inResultItem,
										XfdashboardViewMode *inViewMode);
	gboolean (*setup_result_widget)(XfdashboardSearchProvider *self,
									GVariant *inResultItem,
									GtkWidget *inWidget,
									XfdashboardViewMode *inViewMode);

	gboolean (*launch_search)(XfdashboardSearchProvider *self,
								XfdashboardSearchTerms *inTerms);

	gboolean (*activate_result)(XfdashboardSearchProvider* self,
								GVariant *inResultItem,
								GtkWidget *inWidget,
								XfdashboardSearchTerms *inTerms);

	/* Signals */
	void (*name_changed)(XfdashboardSearchProvider *self, const gchar *inOldName);
	void (*icon_changed)(XfdashboardSearchProvider *self, XfdashboardImageInfo *inOldIcon);
};


/* Public API */
GType xfdashboard_search_provider_get_type(void) G_GNUC_CONST;

const gchar* xfdashboard_search_provider_get_id(XfdashboardSearchProvider *self);
gboolean xfdashboard_search_provider_has_id(XfdashboardSearchProvider *self, const gchar *inID);

const gchar* xfdashboard_search_provider_get_name(XfdashboardSearchProvider *self);
void xfdashboard_search_provider_set_name(XfdashboardSearchProvider *self, const gchar *inName);

XfdashboardImageInfo* xfdashboard_search_provider_get_icon(XfdashboardSearchProvider *self);
void xfdashboard_search_provider_set_icon(XfdashboardSearchProvider *self, XfdashboardImageInfo *inIcon);

XfdashboardSearchResultSet* xfdashboard_search_provider_get_results(XfdashboardSearchProvider *self,
																	XfdashboardSearchTerms *inTerms,
																	XfdashboardSearchResultSet *inPreviousResultSet,
																	GError **outError);

const gchar* xfdashboard_search_provider_get_result_name(XfdashboardSearchProvider *self,
															GVariant *inResultItem);
const gchar* xfdashboard_search_provider_get_result_description(XfdashboardSearchProvider *self,
																GVariant *inResultItem);
XfdashboardImageInfo* xfdashboard_search_provider_get_result_icon(XfdashboardSearchProvider *self,
																	GVariant *inResultItem);

gboolean xfdashboard_search_provider_supports_view_mode(XfdashboardSearchProvider *self,
														XfdashboardViewMode *inViewMode);

GtkWidget* xfdashboard_search_provider_create_result_widget(XfdashboardSearchProvider *self,
															GVariant *inResultItem,
															XfdashboardViewMode *inViewMode);
gboolean xfdashboard_search_provider_setup_result_widget(XfdashboardSearchProvider *self,
															GVariant *inResultItem,
															GtkWidget *inWidget,
															XfdashboardViewMode *inViewMode);

gboolean xfdashboard_search_provider_launch_search(XfdashboardSearchProvider *self,
													XfdashboardSearchTerms *inTerms);

gboolean xfdashboard_search_provider_activate_result(XfdashboardSearchProvider* self,
														GVariant *inResultItem,
														GtkWidget *inWidget,
														XfdashboardSearchTerms *inTerms);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_SEARCH_PROVIDER__ */
