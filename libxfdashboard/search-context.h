/*
 * search-context: Isolates search environments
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

#ifndef __LIBXFDASHBOARD_SEARCH_CONTEXT__
#define __LIBXFDASHBOARD_SEARCH_CONTEXT__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <glib-object.h>

#include <libxfdashboard/search-provider.h>
#include <libxfdashboard/search-terms.h>

G_BEGIN_DECLS

/* Object declaration */
#define XFDASHBOARD_TYPE_SEARCH_CONTEXT				(xfdashboard_search_context_get_type())
#define XFDASHBOARD_SEARCH_CONTEXT(obj)				(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_SEARCH_CONTEXT, XfdashboardSearchContext))
#define XFDASHBOARD_IS_SEARCH_CONTEXT(obj)			(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_SEARCH_CONTEXT))
#define XFDASHBOARD_SEARCH_CONTEXT_CLASS(klass)		(G_TYPE_CHECK_CLASS_CAST((klass), XFDASHBOARD_TYPE_SEARCH_CONTEXT, XfdashboardSearchContextClass))
#define XFDASHBOARD_IS_SEARCH_CONTEXT_CLASS(klass)	(G_TYPE_CHECK_CLASS_TYPE((klass), XFDASHBOARD_TYPE_SEARCH_CONTEXT))
#define XFDASHBOARD_SEARCH_CONTEXT_GET_CLASS(obj)	(G_TYPE_INSTANCE_GET_CLASS((obj), XFDASHBOARD_TYPE_SEARCH_CONTEXT, XfdashboardSearchContextClass))

typedef struct _XfdashboardSearchContext			XfdashboardSearchContext;
typedef struct _XfdashboardSearchContextClass		XfdashboardSearchContextClass;
typedef struct _XfdashboardSearchContextPrivate		XfdashboardSearchContextPrivate;

/**
 * XfdashboardSearchContext:
 *
 * The #XfdashboardSearchContext structure contains only private data and
 * should be accessed using the provided API
 */
struct _XfdashboardSearchContext
{
	/*< private >*/
	/* Parent instance */
	GObject							parent_instance;

	/* Private structure */
	XfdashboardSearchContextPrivate	*priv;
};

/**
 * XfdashboardSearchContextClass:
 * @search_begin: Class handler for the #XfdashboardSearchContextClass::search-begin signal
 * @search_end: Class handler for the #XfdashboardSearchContextClass::search-end signal
 * @active_changed: Class handler for the #XfdashboardSearchContextClass::active-changed signal
 * @text_changed: Class handler for the #XfdashboardSearchContextClass::text-changed signal
 * @terms_changed: Class handler for the #XfdashboardSearchContextClass::terms-changed signal
 * @provider_added: Class handler for the #XfdashboardSearchContextClass::provider-added signal
 * @provider_removed: Class handler for the #XfdashboardSearchContextClass::provider-removed signal
 * @provider_searching: Class handler for the #XfdashboardSearchContextClass::provider-searching signal
 * @provider_finished: Class handler for the #XfdashboardSearchContextClass::provider-finished signal
 * @provider_error: Class handler for the #XfdashboardSearchContextClass::provider-error signal
 *
 * The #XfdashboardSearchContextClass structure contains only private data
 */
struct _XfdashboardSearchContextClass
{
	/*< private >*/
	/* Parent class */
	GObjectClass					parent_class;

	/*< public >*/
	/* Signals */
	void (*active_changed)(XfdashboardSearchContext *self);
	void (*text_changed)(XfdashboardSearchContext *self, const gchar *inSearchText);
	void (*terms_changed)(XfdashboardSearchContext *self, XfdashboardSearchTerms *inSearchTerms);

	void (*provider_added)(XfdashboardSearchContext *self, XfdashboardSearchProvider *inProvider);
	void (*provider_removed)(XfdashboardSearchContext *self, XfdashboardSearchProvider *inProvider);

	void (*search_begin)(XfdashboardSearchContext *self,
							gulong inSearchID);
	void (*provider_searching)(XfdashboardSearchContext *self,
								XfdashboardSearchProvider *inProvider,
								gulong inSearchID,
								XfdashboardSearchTerms *inTerms);
	void (*provider_finished)(XfdashboardSearchContext *self,
								XfdashboardSearchProvider *inProvider,
								gulong inSearchID,
								XfdashboardSearchResultSet *inResultSet);
	void (*provider_error)(XfdashboardSearchContext *self,
							XfdashboardSearchProvider *inProvider,
							gulong inSearchID,
							GError *inError);
	void (*search_end)(XfdashboardSearchContext *self,
						gulong inSearchID);
};


/* Public API */
GType xfdashboard_search_context_get_type(void) G_GNUC_CONST;

GList* xfdashboard_search_context_get_providers(XfdashboardSearchContext *self);

gboolean xfdashboard_search_context_get_active(XfdashboardSearchContext *self);
gulong xfdashboard_search_context_get_search_id(XfdashboardSearchContext *self);
const gchar* xfdashboard_search_context_get_search_text(XfdashboardSearchContext *self);
XfdashboardSearchTerms* xfdashboard_search_context_get_search_terms(XfdashboardSearchContext *self);

void xfdashboard_search_context_update(XfdashboardSearchContext *self, const gchar *inSearchText);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_SEARCH_CONTEXT__ */
