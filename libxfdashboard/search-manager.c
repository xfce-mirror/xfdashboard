/*
 * search-manager: Single-instance managing search providers and handling search
 *                 requests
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
 * SECTION:search-manager
 * @short_description: A manager to manage search providers and to handle search
 *   requests
 * @include: libxfdashboard/libxfdashboard.h
 *
 * The search managers manages, keeps and provides a list of registered search
 * providers. It allows to register a #GType, which must be a subclass of
 * #XfdashboardSearchProvider, with an ID by calling the function
 * xfdashboard_search_manager_register() and to unregister this provider type by
 * its ID with xfdashboard_search_manager_unregister().
 *
 * Objects interested in a list of registered search providers can obtain a list
 * with xfdashboard_search_manager_get_registered() and to create an object
 * instance of a requested search provider the function
 * xfdashboard_search_manager_create_provider() should be called.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/search-manager.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/marshal.h>
#include <libxfdashboard/debug.h>


/* Define this class in GObject system */
struct _XfdashboardSearchManagerPrivate
{
	/* Instance related */
	GList		*registeredProviders;
};

G_DEFINE_TYPE_WITH_PRIVATE(XfdashboardSearchManager,
							xfdashboard_search_manager,
							G_TYPE_OBJECT)

/* Signals */
enum
{
	SIGNAL_REGISTERED,
	SIGNAL_UNREGISTERED,

	SIGNAL_LAST
};

static guint XfdashboardSearchManagerSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */



/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_search_manager_dispose(GObject *inObject)
{
	XfdashboardSearchManager			*self=XFDASHBOARD_SEARCH_MANAGER(inObject);
	XfdashboardSearchManagerPrivate	*priv=self->priv;

	/* Release allocated resources */
	if(priv->registeredProviders)
	{
		g_list_free_full(priv->registeredProviders, (GDestroyNotify)g_object_unref);
		priv->registeredProviders=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_search_manager_parent_class)->dispose(inObject);
}

/* Class initialization
 * Override functions in parent classes and define properties
 * and signals
 */
static void xfdashboard_search_manager_class_init(XfdashboardSearchManagerClass *klass)
{
	GObjectClass		*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	gobjectClass->dispose=_xfdashboard_search_manager_dispose;

	/* Define signals */
	/**
	 * XfdashboardSearchManager::registered:
	 * @self: The search manager sending this signal
	 * @inID: The ID of search provider registered
	 * @inTypeID: The #GType ID of search provider registered
	 *
	 * This signal is emitted whenever a new search provider was registered at
	 * search manager at @self. The ID is passed at @inID and the #GType at
	 * @inTypeID.
	 */
	XfdashboardSearchManagerSignals[SIGNAL_REGISTERED]=
		g_signal_new("registered",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardSearchManagerClass, registered),
						NULL,
						NULL,
						_xfdashboard_marshal_VOID__STRING_OBJECT,
						G_TYPE_NONE,
						2,
						G_TYPE_STRING,
						XFDASHBOARD_TYPE_SEARCH_PROVIDER);

	/**
	 * XfdashboardSearchManager::unregistered:
	 * @self: The search manager sending this signal
	 * @inID: The ID of search provider unregistered
	 * @inTypeID: The #GType ID of search provider unregistered
	 *
	 * This signal is emitted whenever a search provider was unregistered at
	 * search manager at @self. The ID is passed at @inID and the #GType at
	 * @inTypeID.
	 */
	XfdashboardSearchManagerSignals[SIGNAL_UNREGISTERED]=
		g_signal_new("unregistered",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardSearchManagerClass, unregistered),
						NULL,
						NULL,
						_xfdashboard_marshal_VOID__STRING_OBJECT,
						G_TYPE_NONE,
						2,
						G_TYPE_STRING,
						XFDASHBOARD_TYPE_SEARCH_PROVIDER);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_search_manager_init(XfdashboardSearchManager *self)
{
	XfdashboardSearchManagerPrivate	*priv;

	priv=self->priv=xfdashboard_search_manager_get_instance_private(self);

	/* Set default values */
	priv->registeredProviders=NULL;
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_search_manager_register:
 * @self: A #XfdashboardSearchManager
 * @inID: The requested ID to register
 * @inProviderType: The #GType of search provider to register
 *
 * Registers the search provider type at @inProviderType with the requested ID
 * at @inID at search manager at @self. The search provider type at
 * @inProviderType must contain a #Gtype describing a class type derived from
 * #XFDASHBOARD_TYPE_SEARCH_PROVIDER.
 *
 * Returns: %TRUE if search provider type could be registered or %FALSE if not.
 */
gboolean xfdashboard_search_manager_register(XfdashboardSearchManager *self, const gchar *inID, GType inProviderType)
{
	XfdashboardSearchManagerPrivate		*priv;
	GList								*iter;
	XfdashboardSearchProvider			*provider;

	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_MANAGER(self), FALSE);
	g_return_val_if_fail(inID && *inID, FALSE);

	priv=self->priv;

	/* Check if given type is not a XfdashboardSearchProvider but a derived type
	 * from it.
	 */
	if(inProviderType==XFDASHBOARD_TYPE_SEARCH_PROVIDER ||
		!g_type_is_a(inProviderType, XFDASHBOARD_TYPE_SEARCH_PROVIDER))
	{
		g_warning("Search provider '%s' of type %s is not a %s and cannot be registered",
					inID,
					g_type_name(inProviderType),
					g_type_name(XFDASHBOARD_TYPE_SEARCH_PROVIDER));
		return(FALSE);
	}

	/* Check if search provider is registered already */
	for(iter=priv->registeredProviders; iter; iter=g_list_next(iter))
	{
		/* Get currently iterated search provider and if it matches the ID the
		 * new search provider should be registered with, return with error.
		 */
		if(!iter->data || XFDASHBOARD_IS_SEARCH_PROVIDER(iter->data)) continue;

		provider=XFDASHBOARD_SEARCH_PROVIDER(iter->data);
		if(xfdashboard_search_provider_has_id(provider, inID))
		{
			g_warning("Search provider '%s' with requested type %s is registered already with type %s",
						inID,
						g_type_name(inProviderType),
						G_OBJECT_TYPE_NAME(provider));
			return(FALSE);
		}
	}

	/* Register search provider */
	XFDASHBOARD_DEBUG(self, MISC,
						"Registering search provider '%s' of type %s",
						inID,
						g_type_name(inProviderType));

	provider=g_object_new(inProviderType,
							"provider-id", inID,
							NULL);
	if(!provider)
	{
		g_warning("Failed to register search provider '%s' of type %s",
					inID,
					g_type_name(inProviderType));
		return(FALSE);
	}

	priv->registeredProviders=g_list_append(priv->registeredProviders, provider);
	g_signal_emit(self, XfdashboardSearchManagerSignals[SIGNAL_REGISTERED], 0, provider);

	/* Search provider was registered successfully, so return TRUE here */
	return(TRUE);
}

/**
 * xfdashboard_search_manager_unregister:
 * @self: A #XfdashboardSearchManager
 * @inID: The requested ID to unregister
 *
 * Unregisters the search provider type with the requested ID at @inID from
 * search manager at @self.
 *
 * Returns: %TRUE if search provider type could be unregistered or %FALSE if not.
 */
gboolean xfdashboard_search_manager_unregister(XfdashboardSearchManager *self, const gchar *inID)
{
	XfdashboardSearchManagerPrivate		*priv;
	XfdashboardSearchProvider			*foundProvider;

	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_MANAGER(self), FALSE);
	g_return_val_if_fail(inID && *inID, FALSE);

	priv=self->priv;
	foundProvider=NULL;

	/* Check if search provider is registered  */
	foundProvider=xfdashboard_search_manager_get_registered_id(self, inID);

	/* If we did not find the search provider, return here with error */
	if(!foundProvider)
	{
		g_warning("Search provider '%s' is not registered and cannot be unregistered", inID);
		return(FALSE);
	}

	/* Remove from list of registered search providers and emit signal */
	XFDASHBOARD_DEBUG(self, MISC,
						"Unregistering search provider '%s' of type %s",
						inID,
						G_OBJECT_TYPE_NAME(foundProvider));

	priv->registeredProviders=g_list_remove(priv->registeredProviders, foundProvider);
	g_signal_emit(self, XfdashboardSearchManagerSignals[SIGNAL_UNREGISTERED], 0, foundProvider);

	/* Free search provider */
	g_object_unref(foundProvider);

	/* Search provider was unregistered successfully, so return TRUE here */
	return(TRUE);
}

/**
 * xfdashboard_search_manager_get_registered:
 * @self: A #XfdashboardSearchManager
 *
 * Returns a list of all registered search providers, that means that the
 * list returned contains references to the search provider objects. The caller
 * is responsible to free this list and to unreference each search provider
 * object, e.g. with g_list_free_full(list, g_object_unref)
 *
 * Returns: (element-type XfdashboardSearchProvider) (transfer full):
 *   A newly created #GList with entries of type #XfdashboardSearchProvider
 */
GList* xfdashboard_search_manager_get_registered(XfdashboardSearchManager *self)
{
	XfdashboardSearchManagerPrivate		*priv;
	GList								*copy;
	GList								*iter;
	XfdashboardSearchProvider			*provider;

	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_MANAGER(self), NULL);

	priv=self->priv;

	/* Return a copy of all search providers but take an extra refernece */
	copy=NULL;
	for(iter=priv->registeredProviders; iter; iter=g_list_next(iter))
	{
		/* Get currently iterated search provider, take extra reference and add
		 * it to begin of list.
		 */
		if(!iter->data || !XFDASHBOARD_IS_SEARCH_PROVIDER(iter->data)) continue;

		provider=XFDASHBOARD_SEARCH_PROVIDER(iter->data);
		copy=g_list_prepend(copy, g_object_ref(provider));
	}

	/* Restore order in copied list to match origin */
	copy=g_list_reverse(copy);

	/* Return copied list of registered search providers */
	return(copy);
}

/**
 * xfdashboard_search_manager_has_registered_id:
 * @self: A #XfdashboardSearchManager
 * @inID: The requested ID
 *
 * Checks if a search provider with the requested ID at @inID was registered at
 * search manager at @self.
 *
 * Returns: %TRUE if a search provider was registered with the requested ID or
 *   %FALSE if not.
 */
gboolean xfdashboard_search_manager_has_registered_id(XfdashboardSearchManager *self, const gchar *inID)
{
	XfdashboardSearchManagerPrivate		*priv;
	XfdashboardSearchProvider			*provider;

	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_MANAGER(self), FALSE);
	g_return_val_if_fail(inID && *inID, FALSE);

	priv=self->priv;

	/* Check if search provider with ID is registered by getting the search
	 * provider with requested ID from list of registered search providers.
	 */
	provider=xfdashboard_search_manager_get_registered_id(self, inID);
	if(provider) return(TRUE);

	/* If we get here, we did not find a search provider for requested ID */
	return(FALSE);
}


/**
 * xfdashboard_search_manager_get_registered_id:
 * @self: A #XfdashboardSearchManager
 * @inID: The requested ID
 *
 * Checks if a search provider with the requested ID at @inID was registered at
 * search manager at @self.
 *
 * Returns: %TRUE if a search provider was registered with the requested ID or
 *   %FALSE if not.
 */
XfdashboardSearchProvider* xfdashboard_search_manager_get_registered_id(XfdashboardSearchManager *self, const gchar *inID)
{
	XfdashboardSearchManagerPrivate		*priv;
	GList								*iter;
	XfdashboardSearchProvider			*provider;
	XfdashboardSearchProvider			*foundProvider;

	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_MANAGER(self), FALSE);
	g_return_val_if_fail(inID && *inID, FALSE);

	priv=self->priv;
	foundProvider=NULL;

	/* Check if search provider is registered  */
	for(iter=priv->registeredProviders; iter && !foundProvider; iter=g_list_next(iter))
	{
		/* Get currently iterated search provider and if its ID does not match
		 * the search provider with the ID to unregister, keep iterating.
		 */
		if(!iter->data || XFDASHBOARD_IS_SEARCH_PROVIDER(iter->data)) continue;

		provider=XFDASHBOARD_SEARCH_PROVIDER(iter->data);
		if(!xfdashboard_search_provider_has_id(provider, inID)) continue;

		/* If we found the search provider, remember it and stop iterating.
		 */
		foundProvider=provider;
		break;
	}

	/* Return found search provider which may be NULL if not found */
	return(foundProvider);
}
