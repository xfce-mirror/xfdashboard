/*
 * search-context: Isolates search environments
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

/**
 * SECTION:search-context
 * @short_description: Runs a search across all registered search providers
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardSearchContext runs a search with the search providers that are
 * registered with #XfdashboardSearchManager. It holds the current search text
 * and its search terms, and it sends the results of each provider through
 * signals.
 *
 * A context is not created directly. Obtain it from the search manager with
 * xfdashboard_search_manager_get_context() or
 * xfdashboard_search_manager_get_context_for_widget(). If the manager has no
 * context yet, it creates a new one. Otherwise it returns the existing context
 * with an additional reference. In both cases the caller owns one reference
 * and must release it with g_object_unref() when the context is no longer
 * needed. A context can be shared by several callers, each holding its own
 * reference. When the last reference is released, the context is destroyed
 * and removed from the list of the search manager.
 *
 * A search begins when the search text changes to a non-empty string, which is
 * passed to xfdashboard_search_context_update(). The context becomes active,
 * #XfdashboardSearchContext::search-begin is emitted, and the search terms are
 * passed to every provider. Each provider reports its results with
 * #XfdashboardSearchContext::provider-finished, or a failure with
 * #XfdashboardSearchContext::provider-error, always paired with a preceding
 * #XfdashboardSearchContext::provider-searching. When the search text is
 * cleared, the context becomes inactive and #XfdashboardSearchContext::search-end
 * is emitted. See xfdashboard_search_context_update() for more details.
 *
 * The search ID is a sequence number and is increased before each search
 * related signal is emitted, before #XfdashboardSearchContext::search-begin,
 * #XfdashboardSearchContext::search-end and before the first
 * #XfdashboardSearchContext::provider-searching of all search providers.
 *
 * Objects interested in the progress of a search connect to the signals of the
 * context. The signal #XfdashboardSearchContext::active-changed is emitted
 * together with search-begin and search-end, so it can be used to track both
 * states with a single handler.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/search-context.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/core.h>
#include <libxfdashboard/marshal.h>
#include <libxfdashboard/debug.h>


/* Define this class in GObject system */
struct _XfdashboardSearchContextPrivate
{
	/* Instance related */
	XfdashboardSearchManager	*searchManager;

	GList						*providers;

	/* Properties related */
	gboolean					isActive;
	gulong						searchID;
	gchar						*searchText;
	XfdashboardSearchTerms		*searchTerms;
};

G_DEFINE_TYPE_WITH_PRIVATE(XfdashboardSearchContext,
							xfdashboard_search_context,
							G_TYPE_OBJECT)

/* Properties */
enum
{
	PROP_0,

	PROP_ACTIVE,
	PROP_SEARCH_ID,
	PROP_SEARCH_TEXT,
	PROP_SEARCH_TERMS,

	PROP_LAST
};

static GParamSpec* XfdashboardSearchContextProperties[PROP_LAST]={ 0, };

/* Signals */
enum
{
	SIGNAL_SEARCH_BEGIN,
	SIGNAL_SEARCH_END,
	SIGNAL_ACTIVE_CHANGED,
	SIGNAL_TEXT_CHANGED,
	SIGNAL_TERMS_CHANGED,

	SIGNAL_PROVIDER_ADDED,
	SIGNAL_PROVIDER_REMOVED,
	SIGNAL_PROVIDER_SEARCHING,
	SIGNAL_PROVIDER_FINISHED,
	SIGNAL_PROVIDER_ERROR,

	SIGNAL_LAST
};

static guint XfdashboardSearchContextSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Search provider related data */
typedef struct _XfdashboardSearchContextProviderData		XfdashboardSearchContextProviderData;
struct _XfdashboardSearchContextProviderData
{
	XfdashboardSearchProvider		*provider;
	gulong							searchID;
	XfdashboardSearchTerms			*lastSearchTerms;
	XfdashboardSearchResultSet		*lastResultSet;
};

/* Free an registered provider data entry */
static void _xfdashboard_search_context_provider_data_free(XfdashboardSearchContextProviderData *inData)
{
	g_return_if_fail(inData);

	/* Release allocated resources */
	if(inData->provider) g_object_unref(inData->provider);
	if(inData->lastSearchTerms) xfdashboard_search_terms_unref(inData->lastSearchTerms);
	if(inData->lastResultSet) g_object_unref(inData->lastResultSet);

	/* Release data object */
	g_slice_free(XfdashboardSearchContextProviderData, inData);
}

/* Create an entry for a registered provider data */
static XfdashboardSearchContextProviderData* _xfdashboard_search_context_provider_data_new(XfdashboardSearchProvider *inProvider)
{
	XfdashboardSearchContextProviderData	*data;

	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(inProvider), NULL);

	/* Create new entry */
	data=g_slice_new0(XfdashboardSearchContextProviderData);
	if(!data) return(NULL);

	data->provider=g_object_ref(inProvider);

	/* Return newly created entry */
	return(data);
}

/* Find provider data for requested search provider */
static XfdashboardSearchContextProviderData* _xfdashboard_search_context_provider_data_lookup_provider(XfdashboardSearchContext *self,
																										XfdashboardSearchProvider *inProvider)
{
	XfdashboardSearchContextPrivate			*priv;
	GList									*iter;
	XfdashboardSearchContextProviderData	*data;

	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_CONTEXT(self), NULL);
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(inProvider), NULL);

	priv=self->priv;

	/* Interate through entries and return the one with matching provider */
	for(iter=priv->providers; iter; iter=g_list_next(iter))
	{
		/* Get currently iterated entry */
		if(!iter->data) continue;
		data=(XfdashboardSearchContextProviderData*)iter->data;

		/* If currenlty iterated entry matches requested provider, return it */
		if(data->provider==inProvider) return(data);

	}

	/* If we get here, we did not find a matching data entry, so return NULL */
	return(NULL);
}

/* Increate search ID because search related signal(s) will be emitted */
static void _xfdashboard_search_context_emitting_search_signal(XfdashboardSearchContext *self)
{
	XfdashboardSearchContextPrivate			*priv;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_CONTEXT(self));

	priv=self->priv;

	/* Increase search ID and notify about property change */
	priv->searchID++;
	g_object_notify_by_pspec(G_OBJECT(self), XfdashboardSearchContextProperties[PROP_SEARCH_ID]);
}

#ifdef ENABLE_SEARCH_ASYNC
/* Starts or queues a search request at requested search provider
 * asynchronously.
 */
static void _xfdashboard_search_context_query_provider(gpointer inProviderData,
														gpointer inUserData)
{
	XfdashboardSearchContext				*self;
	XfdashboardSearchContextProviderData	*providerData;
	GError									*error;

	g_return_if_fail(inProviderData);
	g_return_if_fail(XFDASHBOARD_IS_SEARCH_CONTEXT(inUserData));

	self=XFDASHBOARD_SEARCH_CONTEXT(inUserData);
	providerData=(XfdashboardSearchContextProviderData*)inProviderData;
	error=NULL;

	/* Print warning about missing asynchronous search implementation */
	g_warning("Async search not yet implemented - Cannot query search provider '%s' of type %s with name '%s'",
			xfdashboard_search_provider_get_id(providerData->provider),
			G_OBJECT_TYPE_NAME(providerData->provider),
			xfdashboard_search_provider_get_name(providerData->provider));

	/* Emit signal to inform about failed search */
	g_set_error(&error,
				G_IO_ERROR,
				G_IO_ERROR_NOT_SUPPORTED,
				"Async search not yet implemented");

	g_signal_emit(self,
					XfdashboardSearchContextSignals[SIGNAL_PROVIDER_ERROR], 0,
					inProviderData->provider,
					inProviderData->searchID,
					error);

	g_error_free(error);
}
#else
/* Performs a search request at requested search provider synchronously */
static void _xfdashboard_search_context_query_provider(XfdashboardSearchContext *self,
														XfdashboardSearchContextProviderData *inProviderData)
{
	XfdashboardSearchContextPrivate			*priv;
	XfdashboardSearchResultSet				*resultSet;
	GError									*error;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_CONTEXT(self));
	g_return_if_fail(inProviderData);

	priv=self->priv;
	error=NULL;

	/* Only perform search at provider if last search id of provider and current
	 * search id do not match.
	 */
	if(inProviderData->searchID>=priv->searchID) return;

	/* First determine if this search can be done incremental or if to perform
	 * a full search.
	 */
	// TODO: THIS IS INCORRECT AND WILL NOT DETERMINE INCREMENTAL SEARCH POSSIBILITY CORRECTLY!!!!
	if(xfdashboard_search_terms_compare(inProviderData->lastSearchTerms, priv->searchTerms)>0)
	{
		XFDASHBOARD_DEBUG(self, SEARCH,
							"Cannot perform incremental search for '%s' at provider '%s', enforcing full search",
							priv->searchText,
							xfdashboard_search_provider_get_id(inProviderData->provider));

		/* Enforce a full search by releasing the last result set */
		if(inProviderData->lastResultSet)
		{
			g_object_unref(inProviderData->lastResultSet);
			inProviderData->lastResultSet=NULL;
		}
	}

	/* Update provider data to current search */
	inProviderData->searchID=priv->searchID;

	if(inProviderData->lastSearchTerms)
	{
		xfdashboard_search_terms_unref(inProviderData->lastSearchTerms);
		inProviderData->lastSearchTerms=NULL;
	}
	inProviderData->lastSearchTerms=xfdashboard_search_terms_ref(priv->searchTerms);

	/* Query search provider */
	XFDASHBOARD_DEBUG(self, SEARCH,
						"Perform %s search for ID %lu at provider '%s'",
						inProviderData->lastResultSet ? "incremental" : "full",
						inProviderData->searchID,
						xfdashboard_search_provider_get_id(inProviderData->provider));

	g_signal_emit(self,
					XfdashboardSearchContextSignals[SIGNAL_PROVIDER_SEARCHING], 0,
					inProviderData->provider,
					inProviderData->searchID,
					inProviderData->lastSearchTerms);

	resultSet=xfdashboard_search_provider_get_results(inProviderData->provider, inProviderData->lastSearchTerms, inProviderData->lastResultSet, &error);
	if(!resultSet)
	{
		XFDASHBOARD_DEBUG(self, SEARCH,
							"Search ID %lu failed at provider '%s': %s",
							priv->searchID,
							xfdashboard_search_provider_get_id(inProviderData->provider),
							error->message ? error->message : "Unknown error");

		/* Just release the last result set because of the error */
		if(inProviderData->lastResultSet)
		{
			g_object_unref(inProviderData->lastResultSet);
			inProviderData->lastResultSet=NULL;
		}

		/* Emit signal to inform about failed search */
		g_signal_emit(self,
						XfdashboardSearchContextSignals[SIGNAL_PROVIDER_ERROR], 0,
						inProviderData->provider,
						inProviderData->searchID,
						error);

		/* Free error */
		g_error_free(error);
	}
		else
		{
			/* Replace last result set with new one */
			if(inProviderData->lastResultSet)
			{
				g_object_unref(inProviderData->lastResultSet);
				inProviderData->lastResultSet=NULL;
			}

			inProviderData->lastResultSet=resultSet;

			XFDASHBOARD_DEBUG(self, SEARCH,
								"Successful search for ID %lu at provider '%s' with %d result items",
								priv->searchID,
								xfdashboard_search_provider_get_id(inProviderData->provider),
								xfdashboard_search_result_set_get_size(inProviderData->lastResultSet));

			/* Emit signal to inform about successful search */
			g_signal_emit(self,
							XfdashboardSearchContextSignals[SIGNAL_PROVIDER_FINISHED], 0,
							inProviderData->provider,
							inProviderData->searchID,
							inProviderData->lastResultSet);
		}
}
#endif

/* A new search provider was registered */
static void _xfdashboard_search_context_add_provider(XfdashboardSearchContext *self,
														XfdashboardSearchProvider *inProvider,
														gpointer inUserData)
{
	XfdashboardSearchContextPrivate				*priv;
	XfdashboardSearchContextProviderData		*data;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_CONTEXT(self));
	g_return_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(inProvider));

	priv=self->priv;

	/* Create a new entry for newly registered provider */
	data=_xfdashboard_search_context_provider_data_new(inProvider);

	/* Add new entry to list of context-related provider datas and emit signal
	 * to inform about addition of new provider.
	 */
	priv->providers=g_list_prepend(priv->providers, data);

	g_signal_emit(self, XfdashboardSearchContextSignals[SIGNAL_PROVIDER_ADDED], 0, data->provider);

	XFDASHBOARD_DEBUG(self, SEARCH,
						"Added provider '%s' of type %s to context at %p",
						xfdashboard_search_provider_get_id(data->provider),
						G_OBJECT_TYPE_NAME(data->provider),
						self);
}

/* A search provider was unregistered */
static void _xfdashboard_search_context_remove_provider(XfdashboardSearchContext *self,
														XfdashboardSearchProvider *inProvider,
														gpointer inUserData)
{
	XfdashboardSearchContextPrivate				*priv;
	XfdashboardSearchContextProviderData		*data;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_CONTEXT(self));
	g_return_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(inProvider));

	priv=self->priv;

	/* Find context-related provider data for provider removed */
	data=_xfdashboard_search_context_provider_data_lookup_provider(self, inProvider);
	if(!data) return;

	/* Remove provider from list, emit signal to inform about removal of
	 * provider and then release resources allocated by context-related provider
	 * data.
	 */
	priv->providers=g_list_remove(priv->providers, data);

	g_signal_emit(self, XfdashboardSearchContextSignals[SIGNAL_PROVIDER_REMOVED], 0, data->provider);

	XFDASHBOARD_DEBUG(self, SEARCH,
						"Removed provider '%s' of type %s from context at %p",
						xfdashboard_search_provider_get_id(inProvider),
						G_OBJECT_TYPE_NAME(inProvider),
						self);

	_xfdashboard_search_context_provider_data_free(data);
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_search_context_dispose_provider(gpointer inData,
															gpointer inUserData)
{
	XfdashboardSearchContext				*self;
	XfdashboardSearchContextProviderData	*data;

	g_return_if_fail(inData);
	g_return_if_fail(XFDASHBOARD_IS_SEARCH_CONTEXT(inUserData));

	self=XFDASHBOARD_SEARCH_CONTEXT(inUserData);
	data=(XfdashboardSearchContextProviderData*)inData;

	/* Remove provider from list */
	_xfdashboard_search_context_remove_provider(self, data->provider, NULL);
}

static void _xfdashboard_search_context_dispose(GObject *inObject)
{
	XfdashboardSearchContext			*self=XFDASHBOARD_SEARCH_CONTEXT(inObject);
	XfdashboardSearchContextPrivate		*priv=self->priv;

	/* Release allocated resources */
	if(priv->searchManager)
	{
		g_signal_handlers_disconnect_by_data(priv->searchManager, self);
		priv->searchManager=NULL;
	}

	if(priv->searchTerms)
	{
		xfdashboard_search_terms_unref(priv->searchTerms);
		priv->searchTerms=NULL;
	}

	if(priv->searchText)
	{
		g_free(priv->searchText);
		priv->searchText=NULL;
	}

	if(priv->providers)
	{
		g_list_foreach(priv->providers, _xfdashboard_search_context_dispose_provider, self);
		g_assert(!priv->providers);
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_search_context_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_search_context_set_property(GObject *inObject,
														guint inPropID,
														const GValue *inValue,
														GParamSpec *inSpec)
{
	XfdashboardSearchContext		*self=XFDASHBOARD_SEARCH_CONTEXT(inObject);

	switch(inPropID)
	{
		case PROP_SEARCH_TEXT:
			xfdashboard_search_context_update(self, g_value_get_string(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_search_context_get_property(GObject *inObject,
														guint inPropID,
														GValue *outValue,
														GParamSpec *inSpec)
{
	XfdashboardSearchContext		*self=XFDASHBOARD_SEARCH_CONTEXT(inObject);

	switch(inPropID)
	{
		case PROP_ACTIVE:
			g_value_set_boolean(outValue, self->priv->isActive);
			break;

		case PROP_SEARCH_ID:
			g_value_set_ulong(outValue, self->priv->searchID);
			break;

		case PROP_SEARCH_TEXT:
			g_value_set_string(outValue, self->priv->searchText);
			break;

		case PROP_SEARCH_TERMS:
			xfdashboard_value_set_search_terms(outValue, self->priv->searchTerms);
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Class initialization
 * Override functions in parent classes and define properties
 * and signals
 */
static void xfdashboard_search_context_class_init(XfdashboardSearchContextClass *klass)
{
	GObjectClass		*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	gobjectClass->set_property=_xfdashboard_search_context_set_property;
	gobjectClass->get_property=_xfdashboard_search_context_get_property;
	gobjectClass->dispose=_xfdashboard_search_context_dispose;

	/* Define properties */
	/**
	 * XfdashboardSearchContext:active:
	 *
	 * A flag indicating if a search is active at search context.
	 */
	XfdashboardSearchContextProperties[PROP_ACTIVE]=
		g_param_spec_boolean("active",
								"Active",
								"Whether a search is active",
								FALSE,
								G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardSearchContext:search-id:
	 *
	 * A unique ID of current search request.
	 */
	XfdashboardSearchContextProperties[PROP_SEARCH_ID]=
		g_param_spec_ulong("search-id",
							"Search ID",
							"The unique ID of current search request",
							0L,
							G_MAXULONG,
							0,
							G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

	/**
	* XfdashboardSearchContext:search-text:
	*
	* The current search text for active search.
	*/
	XfdashboardSearchContextProperties[PROP_SEARCH_TEXT]=
		g_param_spec_string("search-text",
							"Search text",
							"The current search text for active search",
							"",
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	* XfdashboardSearchContext:search-terns:
	*
	* The current search terms for active search.
	*/
	XfdashboardSearchContextProperties[PROP_SEARCH_TERMS]=
		xfdashboard_param_spec_search_terms("search-terms",
											"Search terms",
											"The current search terms for active search",
											G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardSearchContextProperties);

	/* Define signals */
	/**
	 * XfdashboardSearchContext::active-changed:
	 * @self: The search context sending this signal
	 *
	 * This signal is emitted whenever the state of search context at @self
	 * changed, i.e. a search was started or ended.
	 */
	XfdashboardSearchContextSignals[SIGNAL_ACTIVE_CHANGED]=
		g_signal_new("active-changed",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardSearchContextClass, active_changed),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);

	/**
	 * XfdashboardSearchContext::text-changed:
	 * @self: The search context sending this signal
	 * @inSearchText: The new search text
	 *
	 * This signal is emitted whenever the search text of the search context at
	 * @self has changed. The new search text is passed at @inSearchText.
	 */
	XfdashboardSearchContextSignals[SIGNAL_TEXT_CHANGED]=
		g_signal_new("text-changed",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardSearchContextClass, text_changed),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__STRING,
						G_TYPE_NONE,
						1,
						G_TYPE_STRING);

	/**
	 * XfdashboardSearchContext::terms-changed:
	 * @self: The search context sending this signal
	 * @inSearchTerms: (nullable): The new search terms
	 *
	 * This signal is emitted whenever the search terms of the search context at
	 * @self have changed, which is a result of a new search text. The new
	 * search terms are passed at @inSearchTerms which may be %NULL when a
	 * search has ended.
	 */
	XfdashboardSearchContextSignals[SIGNAL_TERMS_CHANGED]=
		g_signal_new("terms-changed",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardSearchContextClass, terms_changed),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__STRING,
						G_TYPE_NONE,
						1,
						G_TYPE_STRING);

	/**
	 * XfdashboardSearchContext::provider-added:
	 * @self: The search context sending this signal
	 * @inProvider: The search provider of type #XfdashboardSearchProvider added
	 *
	 * This signal is emitted when a new search provider at @inProvider was
	 * added to the search context at @self.
	 */
	XfdashboardSearchContextSignals[SIGNAL_PROVIDER_ADDED]=
		g_signal_new("provider-added",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardSearchContextClass, provider_added),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__OBJECT,
						G_TYPE_NONE,
						1,
						XFDASHBOARD_TYPE_SEARCH_PROVIDER);

	/**
	 * XfdashboardSearchContext::provider-removed:
	 * @self: The search context sending this signal
	 * @inProvider: The search provider of type #XfdashboardSearchProvider removed
	 *
	 * This signal is emitted when the search provider at @inProvider is removed
	 * from the search context at @self.
	 */
	XfdashboardSearchContextSignals[SIGNAL_PROVIDER_REMOVED]=
		g_signal_new("provider-removed",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardSearchContextClass, provider_removed),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__OBJECT,
						G_TYPE_NONE,
						1,
						XFDASHBOARD_TYPE_SEARCH_PROVIDER);

	/**
	 * XfdashboardSearchContext::search-begin:
	 * @self: The search context sending this signal
	 * @inSearchID: The search ID of search ended
	 *
	 * This signal is emitted whenever a new search session begins, i.e. the
	 * active state of search context at @self changed to %TRUE. The search is
	 * identified by @inSearchID.
	 */
	XfdashboardSearchContextSignals[SIGNAL_SEARCH_BEGIN]=
		g_signal_new("search-begin",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardSearchContextClass, search_begin),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__ULONG,
						G_TYPE_NONE,
						1,
						G_TYPE_ULONG);

	/**
	 * XfdashboardSearchContext::provider-searching:
	 * @self: The search context sending this signal
	 * @inProvider: The search provider of type #XfdashboardSearchProvider that
	 *   performs the search
	 * @inSearchID: The search ID of search run the provider is starting
	 * @inTerms: The search terms the provider queries
	 *
	 * This signal is emitted when the search provider at @inProvider starts
	 * a search for the search terms at @inTerms in the search context at @self.
	 * The search is identified by @inSearchID.
	 */
	XfdashboardSearchContextSignals[SIGNAL_PROVIDER_SEARCHING]=
		g_signal_new("provider-searching",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardSearchContextClass, provider_searching),
						NULL,
						NULL,
						_xfdashboard_marshal_VOID__OBJECT_ULONG_BOXED,
						G_TYPE_NONE,
						3,
						XFDASHBOARD_TYPE_SEARCH_PROVIDER,
						G_TYPE_ULONG,
						XFDASHBOARD_TYPE_SEARCH_TERMS);

	/**
	 * XfdashboardSearchContext::provider-finished:
	 * @self: The search context sending this signal
	 * @inProvider: The search provider of type #XfdashboardSearchProvider that
	 *   finished the search
	 * @inSearchID: The search ID of search run that the provider has finished
	 * @inResultSet: The search results of the provider's query
	 *
	 * This signal is emitted when the search provider at @inProvider finished
	 * the search, identified by @inSearchID, successfully. The results of the
	 * search are passed at @inResultSet.
	 *
	 * If the search fails, the signal #XfdashboardSearchContext::provider-error
	 * is emitted instead.
	 */
	XfdashboardSearchContextSignals[SIGNAL_PROVIDER_FINISHED]=
		g_signal_new("provider-finished",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardSearchContextClass, provider_finished),
						NULL,
						NULL,
						_xfdashboard_marshal_VOID__OBJECT_ULONG_OBJECT,
						G_TYPE_NONE,
						3,
						XFDASHBOARD_TYPE_SEARCH_PROVIDER,
						G_TYPE_ULONG,
						XFDASHBOARD_TYPE_SEARCH_RESULT_SET);

	/**
	 * XfdashboardSearchContext::provider-error:
	 * @self: The search context sending this signal
	 * @inProvider: The search provider of type #XfdashboardSearchProvider that
	 *   failed the search
	 * @inSearchID: The search ID of search run in which the provider has failed
	 * @inError: The #GError containing the reason why the search failed and is
	 *   guaranteed not to be %NULL. The signal owns the error, so never free
	 *   the error with g_error_free() and use g_error_copy() instead to keep it
	 *   for further processing.
	 *
	 * This signal is emitted when the search provider at @inProvider failed
	 * the search, identified by @inSearchID. The reason describing why the
	 * provider failed is passed at @inError.
	 */
	XfdashboardSearchContextSignals[SIGNAL_PROVIDER_ERROR]=
		g_signal_new("provider-error",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardSearchContextClass, provider_error),
						NULL,
						NULL,
						_xfdashboard_marshal_VOID__OBJECT_ULONG_BOXED,
						G_TYPE_NONE,
						3,
						XFDASHBOARD_TYPE_SEARCH_PROVIDER,
						G_TYPE_ULONG,
						G_TYPE_ERROR);

	/**
	 * XfdashboardSearchContext::search-end:
	 * @self: The search context sending this signal
	 * @inSearchID: The search ID of search ended
	 *
	 * This signal is emitted whenever a search session has ended, i.e. the
	 * active state of search context at @self changed to %FALSE. The search is
	 * identified by @inSearchID.
	 */
	XfdashboardSearchContextSignals[SIGNAL_SEARCH_END]=
		g_signal_new("search-end",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardSearchContextClass, search_end),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__ULONG,
						G_TYPE_NONE,
						1,
						G_TYPE_ULONG);

}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_search_context_init(XfdashboardSearchContext *self)
{
	XfdashboardSearchContextPrivate		*priv;
	GList								*providers;
	GList								*iter;

	priv=self->priv=xfdashboard_search_context_get_instance_private(self);

	/* Set default values */
	priv->searchID=0L;
	priv->providers=NULL;
	priv->isActive=FALSE;
	priv->searchText=NULL;
	priv->searchTerms=NULL;

	/* Get search manager and connect signals */
	priv->searchManager=xfdashboard_core_get_search_manager();

	g_signal_connect_swapped(priv->searchManager,
								"registered",
								G_CALLBACK(_xfdashboard_search_context_add_provider),
								self);
	g_signal_connect_swapped(priv->searchManager,
								"unregistered",
								G_CALLBACK(_xfdashboard_search_context_remove_provider),
								self);

	/* Get list of registered search providers and add them to this context */
	providers=xfdashboard_search_manager_get_registered(priv->searchManager);
	for(iter=providers; iter; iter=g_list_next(iter))
	{
		/* Get currently iterated provider */
		if(!iter->data || !XFDASHBOARD_IS_SEARCH_PROVIDER(iter->data)) continue;

		/* Add currenlty iterated provider to context */
		_xfdashboard_search_context_add_provider(self, XFDASHBOARD_SEARCH_PROVIDER(iter->data), NULL);
	}
	g_list_free_full(providers, g_object_unref);
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_search_context_get_providers:
 * @self: A #XfdashboardSearchContext
 *
 * Returns a list of all registered search providers, that means that the
 * list returned contains references to the search provider objects. The caller
 * is responsible to free this list and to unreference each search provider
 * object, e.g. with g_list_free_full(list, g_object_unref)
 *
 * Returns: (element-type XfdashboardSearchProvider) (transfer full):
 *   A newly created #GList with entries of type #XfdashboardSearchProvider
 */
GList* xfdashboard_search_context_get_providers(XfdashboardSearchContext *self)
{
	XfdashboardSearchContextPrivate			*priv;
	GList									*copy;
	GList									*iter;
	XfdashboardSearchContextProviderData	*providerData;

	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_CONTEXT(self), NULL);

	priv=self->priv;

	/* Return a copy of all search providers but take an extra refernece */
	copy=NULL;
	for(iter=priv->providers; iter; iter=g_list_next(iter))
	{
		/* Get currently iterated search provider, take extra reference and add
		 * it to begin of list.
		 */
		if(!iter->data) continue;

		providerData=(XfdashboardSearchContextProviderData*)iter->data;
		if(providerData->provider)
		{
			copy=g_list_prepend(copy, g_object_ref(providerData->provider));
		}
	}

	/* Restore order in copied list to match origin */
	copy=g_list_reverse(copy);

	/* Return copied list of registered search providers */
	return(copy);
}

/**
 * xfdashboard_search_context_get_active:
 * @self: A #XfdashboardSearchContext
 *
 * Retrieves whether a search is currently active at @self.
 *
 * Returns: Returns %TRUE if a search is active, otherwise %FALSE.
 */
gboolean xfdashboard_search_context_get_active(XfdashboardSearchContext *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_CONTEXT(self), FALSE);

	return(self->priv->isActive);
}

/**
 * xfdashboard_search_context_get_search_id:
 * @self: A #XfdashboardSearchContext
 *
 * Retrieves the search ID of last search query started at @self.
 *
 * Returns: Returns search ID
 */
gulong xfdashboard_search_context_get_search_id(XfdashboardSearchContext *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_CONTEXT(self), FALSE);

	return(self->priv->searchID);
}

/**
 * xfdashboard_search_context_get_search_text:
 * @self: A #XfdashboardSearchContext
 *
 * Retrieves the search text of last search query started at @self. When no
 * search is active, an empty string will be returned.
 *
 * Returns: Returns search text
 */
const gchar* xfdashboard_search_context_get_search_text(XfdashboardSearchContext *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_CONTEXT(self), FALSE);

	return(self->priv->searchText ? self->priv->searchText : "");
}

/**
 * xfdashboard_search_context_get_search_terms:
 * @self: A #XfdashboardSearchContext
 *
 * Retrieves the search terms of last search query started at @self. When no
 * search is active, %NULL will be returned.
 *
 * Returns: (transfer none)(nullable): Returns search terms or %NULL if no
 *   search is active.
 */
XfdashboardSearchTerms* xfdashboard_search_context_get_search_terms(XfdashboardSearchContext *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_CONTEXT(self), FALSE);

	return(self->priv->searchTerms);
}

/**
 * xfdashboard_search_context_update:
 * @self: A #XfdashboardSearchContext
 * @inSearchText: (nullable): The new search text. An empty string or %NULL ends
 *   the current search.
 *
 * Sets the search text of the search context at @self and starts, updates or
 * ends the search accordingly. The search text is split into search terms,
 * which are then passed to all registered search providers.
 *
 * The function behaves as follows:
 *
 * - If @inSearchText is equal to the current search text, nothing happens.
 *
 * - If @inSearchText is %NULL or an empty string, the search ends. The current
 *   search text and search terms are discarded and the signals 'text-changed'
 *   and 'terms-changed' are emitted. The context becomes inactive if it was
 *   active and the signals 'active-changed' and 'search-end' are emitted.
 *
 * - Otherwise, the new search text is stored and the 'text-changed' signal is
 *   emitted. If the search terms derived from the new search text differ from
 *   the current ones, they are replaced and the 'terms-changed' signal is
 *   emitted. If the context was not yet active, it becomes active and the
 *   'active-changed' and 'search-begin' signals are emitted. Finally, the
 *   search is started or queued at all registered search providers.
 *
 * If the search text changes but the resulting search terms do not, the
 * search providers are not queried again.
 */
void xfdashboard_search_context_update(XfdashboardSearchContext *self, const gchar *inSearchText)
{
	XfdashboardSearchContextPrivate			*priv;
	XfdashboardSearchTerms					*terms;
	GList									*iter;
	const gchar								*checkCurrentSearchText;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_CONTEXT(self));

	priv=self->priv;

	/* If NULL is passed as search text, then use an empty string */
	if(!inSearchText) inSearchText="";

	/* Do nothing and return immediately if value has not changed */
	checkCurrentSearchText=(priv->searchText ? priv->searchText : "");
	if(g_strcmp0(checkCurrentSearchText, inSearchText)==0) return;

	/* If new search text is empty, a search ends */
	if(*inSearchText==0)
	{
		/* Release old search text and terms */
		if(priv->searchText)
		{
			/* Release search text */
			g_free(priv->searchText);
			priv->searchText=NULL;

			/* Notify about property change */
			g_object_notify_by_pspec(G_OBJECT(self), XfdashboardSearchContextProperties[PROP_SEARCH_TEXT]);
		}

		if(priv->searchTerms)
		{
			/* Release search terms */
			xfdashboard_search_terms_unref(priv->searchTerms);
			priv->searchTerms=NULL;

			/* Notify about property change */
			g_object_notify_by_pspec(G_OBJECT(self), XfdashboardSearchContextProperties[PROP_SEARCH_TERMS]);
		}

		/* Emit signals for text changed and search terms changed and in this
		 * order exactly as it will match the order when a search begins or is
		 * updated. Send empty string in "text-changed" signal emission instead
		 * of NULL pointer.
		 */
		g_signal_emit(self, XfdashboardSearchContextSignals[SIGNAL_TEXT_CHANGED], 0, "");
		g_signal_emit(self, XfdashboardSearchContextSignals[SIGNAL_TERMS_CHANGED], 0, priv->searchTerms);

		/* Unset active flag, if set */
		if(priv->isActive)
		{
			/* Unset active flag, notify about property change and emit signal
			 * to inform about change of active flag.
			 */
			priv->isActive=FALSE;
			g_object_notify_by_pspec(G_OBJECT(self), XfdashboardSearchContextProperties[PROP_ACTIVE]);
			g_signal_emit(self, XfdashboardSearchContextSignals[SIGNAL_ACTIVE_CHANGED], 0);

			/* Emit signal that the current search session ended */
			_xfdashboard_search_context_emitting_search_signal(self);
			g_signal_emit(self, XfdashboardSearchContextSignals[SIGNAL_SEARCH_END], 0, priv->searchID);
		}

		/* Search ended, all done, so return here */
		return;
	}

	/* If we get here, either a search begins or a running search is updated. So
	 * check set new search text and emit signal.
	 */
	if(priv->searchText)
	{
		g_free(priv->searchText);
		priv->searchText=NULL;
	}

	priv->searchText=g_strdup(inSearchText);
	g_object_notify_by_pspec(G_OBJECT(self), XfdashboardSearchContextProperties[PROP_SEARCH_TEXT]);
	g_signal_emit(self, XfdashboardSearchContextSignals[SIGNAL_TEXT_CHANGED], 0, priv->searchText);

	/* Now get the new search terms from updated search text and if they match,
	 * return from here as nothing search-related changed. If they do not match,
	 * update search terms and emit signal to inform about search terms change.
	 */
	terms=xfdashboard_search_terms_new(priv->searchText);
	if(xfdashboard_search_terms_equal(priv->searchTerms, terms))
	{
		/* Release allocated resources */
		xfdashboard_search_terms_unref(terms);

		return;
	}

	if(priv->searchTerms)
	{
		xfdashboard_search_terms_unref(priv->searchTerms);
		priv->searchTerms=NULL;
	}

	priv->searchTerms=terms;
	g_object_notify_by_pspec(G_OBJECT(self), XfdashboardSearchContextProperties[PROP_SEARCH_TERMS]);
	g_signal_emit(self, XfdashboardSearchContextSignals[SIGNAL_TERMS_CHANGED], 0, priv->searchTerms);

	/* If we get here, the search terms changed, so we have to start or update
	 * a search request. Begin with setting active flag, if no set.
	 */
	if(!priv->isActive)
	{
		/* Set active flag, notify about property change and emit signal to
		 * inform about change of active flag.
		 */
		priv->isActive=TRUE;
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardSearchContextProperties[PROP_ACTIVE]);
		g_signal_emit(self, XfdashboardSearchContextSignals[SIGNAL_ACTIVE_CHANGED], 0);

		/* Emit signal that a new search session begins */
		_xfdashboard_search_context_emitting_search_signal(self);
		g_signal_emit(self, XfdashboardSearchContextSignals[SIGNAL_SEARCH_BEGIN], 0, priv->searchID);
	}

	/* All following signal emissions will belong to the same search ID, so
	 * increase ID now once for all providers.
	 */
	_xfdashboard_search_context_emitting_search_signal(self);

	/* Start or queue search request at all registered search providers */
	XFDASHBOARD_DEBUG(self, SEARCH,
						"Starting search ID %lu for search text '%s' at all search providers",
						priv->searchID,
						priv->searchText);

	for(iter=priv->providers; iter; iter=g_list_next(iter))
	{
		_xfdashboard_search_context_query_provider(self, iter->data);
	}
}
