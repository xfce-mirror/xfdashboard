/*
 * search-manager: Single-instance managing registration of search providers and
 *                 contexts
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

/**
 * SECTION:search-manager
 * @short_description: Manages the registration of search providers and contexts
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardSearchManager keeps track of the search providers available to
 * the application. It does not perform searches itself. Searches are started
 * and observed through a #XfdashboardSearchContext, which the manager creates
 * for the caller.
 *
 * Search providers are registered by their #GType, which must be a subclass
 * of #XfdashboardSearchProvider. Each registration is identified by a unique
 * ID. Call xfdashboard_search_manager_register() to add a provider type and
 * xfdashboard_search_manager_unregister() with the same ID to remove it.
 *
 * To find out which providers are currently registered, call
 * xfdashboard_search_manager_get_registered(). To use an instance of a
 * registered provider, call xfdashboard_search_manager_get_provider_by_id()
 * with its ID.
 *
 * To run a search, obtain a context with xfdashboard_search_manager_get_context()
 * or xfdashboard_search_manager_get_context_for_widget(). See
 * #XfdashboardSearchContext for how to set search terms and receive results.
 * #XfdashboardSearchManager does not keep a reference to the context it
 * returns. Obtain a context with xfdashboard_search_manager_get_context() or
 * xfdashboard_search_manager_get_context_for_widget(). If the manager has no
 * context yet, it creates a new one. Otherwise it returns the existing context
 * with an additional reference. In both cases the caller owns one reference
 * and must release it with g_object_unref() when the context is no longer
 * needed. A context can be shared by several callers, each holding its own
 * reference. When the last reference is released, the context is destroyed
 * and removed from the list of the search manager.
 */

#include <libxfdashboard/search-manager.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/core.h>
#include <libxfdashboard/marshal.h>
#include <libxfdashboard/utils.h>
#include <libxfdashboard/debug.h>


/* Define this class in GObject system */
struct _XfdashboardSearchManagerPrivate
{
	/* Instance related */
	GList						*registeredProviders;
	GList						*registeredContexts;

	XfdashboardFocusManager		*focusManager;
	GtkWidget					*keyEventForwardTarget;
};

G_DEFINE_TYPE_WITH_PRIVATE(XfdashboardSearchManager,
							xfdashboard_search_manager,
							G_TYPE_OBJECT)

/* Signals */
enum
{
	SIGNAL_REGISTERED,
	SIGNAL_UNREGISTERED,

	SIGNAL_CONTEXT_ADDED,
	SIGNAL_CONTEXT_REMOVED,

	SIGNAL_LAST
};

static guint XfdashboardSearchManagerSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Context data stored at context object */
typedef struct _XfdashboardSearchManagerContextData		XfdashboardSearchManagerContextData;
struct _XfdashboardSearchManagerContextData
{
	XfdashboardSearchManager		*manager;
	XfdashboardSearchContext		*context;
	gchar							*id;
};

/* Quark declarations */
#define XFDASHBOARD_SEARCH_MANAGER_CONTEXT_DATA_QUARK		(_xfdashboard_search_manager_context_data_quark())

static GQuark _xfdashboard_search_manager_context_data_quark(void)
{
	return(g_quark_from_static_string("xfdashboard-search-manager-context-data-quark"));
}

/* A context was removed */
static void _xfdashboard_search_manager_context_data_removed(gpointer inData)
{
	XfdashboardSearchManager				*self;
	XfdashboardSearchManagerPrivate			*priv;
	XfdashboardSearchContext				*context;
	XfdashboardSearchManagerContextData		*data;

	g_return_if_fail(inData);

	data=(XfdashboardSearchManagerContextData*)inData;
	self=data->manager;
	priv=self->priv;
	context=data->context;

	/* Remove context from registered list of contexts. No need to unref the
	 * context as this signal should only be send from context dispose()
	 * function, so it has no reference count anymore.
	 */
	priv->registeredContexts=g_list_remove(priv->registeredContexts, context);

	/* Release allocated resources */
	if(data->id) g_free(data->id);

	/* Release data object */
	g_slice_free(XfdashboardSearchManagerContextData, data);
}

/* The focus was changed, so check if an editable widget was focused and change
 * the target of forwarded key events if so.
 */
static void _xfdashboard_search_manager_on_focus_changed(XfdashboardSearchManager *self,
															XfdashboardFocusable *inOldFocusable,
															XfdashboardFocusable *inNewFocusable,
															gpointer inUserData)
{
	XfdashboardSearchManagerPrivate		*priv;
	GtkRoot								*root;
	GtkWidget							*newTarget;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_MANAGER(self));
	g_return_if_fail(!inOldFocusable || XFDASHBOARD_IS_FOCUSABLE(inOldFocusable));
	g_return_if_fail(!inNewFocusable || XFDASHBOARD_IS_FOCUSABLE(inNewFocusable));
	g_return_if_fail(XFDASHBOARD_IS_FOCUS_MANAGER(inUserData));

	priv=self->priv;

	/* If no new focus is set, ignore this signal */
	if(!inNewFocusable) return;

	/* The focus changed, so get the new current focus from Gtk's root object.
	 * If that new focus is an editable object, then remember it. Otherwise
	 * ignore this signal.
	 */
	root=gtk_widget_get_root(GTK_WIDGET(inNewFocusable));
	if(!root) return;

	newTarget=gtk_root_get_focus(root);
	if(!newTarget || !GTK_IS_EDITABLE(newTarget)) return;

	/* Do nothing if value not changed */
	if(priv->keyEventForwardTarget==newTarget) return;

	/* Release old value */
	if(priv->keyEventForwardTarget)
	{
		g_object_remove_weak_pointer(G_OBJECT(priv->keyEventForwardTarget), (gpointer*)&priv->keyEventForwardTarget);
		priv->keyEventForwardTarget=NULL;
	}

	/* Set new value */
	if(newTarget)
	{
		priv->keyEventForwardTarget=newTarget;
		g_object_add_weak_pointer(G_OBJECT(priv->keyEventForwardTarget), (gpointer*)&priv->keyEventForwardTarget);
	}
}

/* Core is initialized, so get focus manager and set up signal handlers */
static void _xfdashboard_search_manager_on_core_initialized(XfdashboardSearchManager *self,
																gpointer inUserData)
{
	XfdashboardSearchManagerPrivate		*priv;
	XfdashboardCore						*core;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_MANAGER(self));
	g_return_if_fail(XFDASHBOARD_IS_CORE(inUserData));

	priv=self->priv;

	/* Disconnect this signal handler */
	g_signal_handlers_disconnect_by_func(xfdashboard_core_get_default(),
											G_CALLBACK(_xfdashboard_search_manager_on_core_initialized),
											self);

	/* Get focus manager */
	priv->focusManager=xfdashboard_core_get_focus_manager();

	/* Connect to 'changed' signal of focus manager to determine if we have to
	 * change the target of forwarded key events has to be changed to. Call the
	 * signal once directly to determine it right now.
	 */
	g_signal_connect_swapped(priv->focusManager,
								"changed",
								G_CALLBACK(_xfdashboard_search_manager_on_focus_changed),
								self);
	_xfdashboard_search_manager_on_focus_changed(self, NULL, NULL, priv->focusManager);
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_search_manager_dispose_context_data(gpointer inData,
																gpointer inUserData)
{
	XfdashboardSearchContext				*context;
	XfdashboardSearchManagerContextData		*data;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_CONTEXT(inData));

	context=XFDASHBOARD_SEARCH_CONTEXT(inData);

	/* Get context data from context and release context */
	data=g_object_get_qdata(G_OBJECT(context), XFDASHBOARD_SEARCH_MANAGER_CONTEXT_DATA_QUARK);
	if(data && data->context) g_object_unref(data->context);
}

static void _xfdashboard_search_manager_dispose(GObject *inObject)
{
	XfdashboardSearchManager			*self=XFDASHBOARD_SEARCH_MANAGER(inObject);
	XfdashboardSearchManagerPrivate		*priv=self->priv;

	/* Release allocated resources */
	g_signal_handlers_disconnect_by_func(xfdashboard_core_get_default(),
											G_CALLBACK(_xfdashboard_search_manager_on_core_initialized),
											self);

	if(priv->keyEventForwardTarget)
	{
		g_object_remove_weak_pointer(G_OBJECT(priv->keyEventForwardTarget), (gpointer*)&priv->keyEventForwardTarget);
		priv->keyEventForwardTarget=NULL;
	}

	if(priv->focusManager)
	{
		g_object_unref(priv->focusManager);
		priv->focusManager=NULL;
	}

	if(priv->registeredProviders)
	{
		g_list_free_full(priv->registeredProviders, (GDestroyNotify)g_object_unref);
		priv->registeredProviders=NULL;
	}

	if(priv->registeredContexts)
	{
		/* Do not use g_list_free_full() here as the list will be modified by
		 * as soon g_object_unref() is called on a XfdashboardSearchContext and
		 * its reference counter drop to zero. The g_list_free() after
		 * g_list_foreach() is safe as if "registeredContexts" is NULL because
		 * all context datas were remove, this function does nothing.
		 */
		g_list_foreach(priv->registeredContexts,
						(GFunc)_xfdashboard_search_manager_dispose_context_data,
						NULL);
		g_list_free(priv->registeredContexts);
		priv->registeredContexts=NULL;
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
	 * @inProvider: The search provider of type #XfdashboardSearchProvider registered
	 *
	 * This signal is emitted whenever a new search provider was registered at
	 * search manager at @self. The ID of the new search provider is passed at
	 * @inID and the search provider itself at @inProvider.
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
	 * @inProvider: The search provider of type #XfdashboardSearchProvider unregistered
	 *
	 * This signal is emitted whenever a search provider was unregistered at
	 * search manager at @self. The ID of the new search provider is passed at
	 * @inID and the search provider itself at @inProvider.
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

	/**
	 * XfdashboardSearchManager::context-added:
	 * @self: The search amanger sending this signal
	 * @inContext: The search context added
	 *
	 * This signal is emitted when a new search context at @inContext was added
	 * to the search manager at @self.
	 */
	XfdashboardSearchManagerSignals[SIGNAL_CONTEXT_ADDED]=
		g_signal_new("context-added",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardSearchManagerClass, context_added),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__OBJECT,
						G_TYPE_NONE,
						1,
						XFDASHBOARD_TYPE_SEARCH_CONTEXT);

	/**
	 * XfdashboardSearchManager::context-removed:
	 * @self: The search manager sending this signal
	 * @inContext: The search context removed
	 *
	 * This signal is emitted when the search context at @inContext is removed
	 * removed from the search manager at @self.
	 */
	XfdashboardSearchManagerSignals[SIGNAL_CONTEXT_REMOVED]=
		g_signal_new("context-removed",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardSearchManagerClass, context_removed),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__OBJECT,
						G_TYPE_NONE,
						1,
						XFDASHBOARD_TYPE_SEARCH_CONTEXT);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_search_manager_init(XfdashboardSearchManager *self)
{
	XfdashboardSearchManagerPrivate		*priv;

	priv=self->priv=xfdashboard_search_manager_get_instance_private(self);

	/* Set default values */
	priv->registeredProviders=NULL;
	priv->registeredContexts=NULL;
	priv->focusManager=xfdashboard_core_get_focus_manager();
	priv->keyEventForwardTarget=NULL;

	/* Connect to core to get notified when initialization is done, then we are
	 * able to get the focus manager.
	 */
	g_signal_connect_swapped(xfdashboard_core_get_default(),
								"initialized",
								G_CALLBACK(_xfdashboard_search_manager_on_core_initialized),
								self);
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_search_manager_register:
 * @self: A #XfdashboardSearchManager
 * @inID: The requested ID of the search provider to register
 * @inProviderType: The #GType of search provider to register
 *
 * Registers the search provider type at @inProviderType with the requested ID
 * at @inID at search manager at @self. The search provider type at
 * @inProviderType must contain a #Gtype describing a class type derived from
 * #XFDASHBOARD_TYPE_SEARCH_PROVIDER.
 *
 * Returns: %TRUE if search provider type could be registered or %FALSE if not
 */
gboolean xfdashboard_search_manager_register(XfdashboardSearchManager *self,
												const gchar *inID,
												GType inProviderType)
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
		if(!iter->data || !XFDASHBOARD_IS_SEARCH_PROVIDER(iter->data)) continue;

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
	XFDASHBOARD_DEBUG(self, SEARCH,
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
 * @inID: The requested ID of the search provider to unregister
 *
 * Unregisters the search provider type with the requested ID at @inID from
 * search manager at @self.
 *
 * Returns: %TRUE if search provider type could be unregistered or %FALSE if not
 */
gboolean xfdashboard_search_manager_unregister(XfdashboardSearchManager *self,
												const gchar *inID)
{
	XfdashboardSearchManagerPrivate		*priv;
	XfdashboardSearchProvider			*foundProvider;

	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_MANAGER(self), FALSE);
	g_return_val_if_fail(inID && *inID, FALSE);

	priv=self->priv;
	foundProvider=NULL;

	/* Check if search provider is registered  */
	foundProvider=xfdashboard_search_manager_get_provider_by_id(self, inID);

	/* If we did not find the search provider, return here with error */
	if(!foundProvider)
	{
		g_warning("Search provider '%s' is not registered and cannot be unregistered", inID);
		return(FALSE);
	}

	/* Remove from list of registered search providers and emit signal */
	XFDASHBOARD_DEBUG(self, SEARCH,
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
 * @inID: The requested ID of the search provider
 *
 * Checks if a search provider with the requested ID at @inID was registered at
 * search manager at @self.
 *
 * Returns: %TRUE if a search provider was registered with the requested ID or
 *   %FALSE if not.
 */
gboolean xfdashboard_search_manager_has_registered_id(XfdashboardSearchManager *self,
														const gchar *inID)
{
	XfdashboardSearchProvider			*provider;

	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_MANAGER(self), FALSE);
	g_return_val_if_fail(inID && *inID, FALSE);

	/* Check if search provider with ID is registered by getting the search
	 * provider with requested ID from list of registered search providers.
	 */
	provider=xfdashboard_search_manager_get_provider_by_id(self, inID);
	if(provider) return(TRUE);

	/* If we get here, we did not find a search provider for requested ID */
	return(FALSE);
}

/**
 * xfdashboard_search_manager_get_provider_by_id:
 * @self: A #XfdashboardSearchManager
 * @inID: The requested ID of the search provider
 *
 * Get the search provider registered with the requested ID at @inID at search
 * manager at @self.
 *
 * Returns: (transfer none): Search provider of type #XfdashboardSearchProvider
 *   if found or %NULL if not found.
 */
XfdashboardSearchProvider* xfdashboard_search_manager_get_provider_by_id(XfdashboardSearchManager *self,
																			const gchar *inID)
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
		if(!iter->data || !XFDASHBOARD_IS_SEARCH_PROVIDER(iter->data)) continue;

		provider=XFDASHBOARD_SEARCH_PROVIDER(iter->data);
		if(!xfdashboard_search_provider_has_id(provider, inID)) continue;

		/* If we found the search provider, remember it and stop iterating */
		foundProvider=provider;
		break;
	}

	/* Return found search provider which may be NULL if not found */
	return(foundProvider);
}

/**
 * xfdashboard_search_manager_get_context:
 * @self: A #XfdashboardSearchManager
 * @inContextID: (nullable): The identifier of the search context to retrieve,
 *   or %NULL to use the default context (whose ID is an empty string).
 *
 * Retrieves a search context based on its ID at @inContextID from the search
 * manager at @self. If %NULL is used for the ID at @inContextID, the default
 * context with an empty string ("") as the ID is retrieved.
 *
 * If no context with the specified ID is currently registered, a new
 * #XfdashboardSearchContext is created with that ID, added to the list of
 * registered contexts of the search manager, and returned.
 *
 * The caller is responsible to free the returned context after use with
 * g_object_unref().
 *
 * Returns: (transfer full): A #XfdashboardSearchContext for the requested ID or
 *   %NULL if the creation of a new context fails.
 */
XfdashboardSearchContext* xfdashboard_search_manager_get_context(XfdashboardSearchManager *self,
																	const gchar *inContextID)
{
	XfdashboardSearchManagerPrivate			*priv;
	GList									*iter;
	XfdashboardSearchContext				*context;
	XfdashboardSearchManagerContextData		*data;

	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_MANAGER(self), NULL);

	priv=self->priv;

	/* If no context ID is given, use default and empty ID */
	if(!inContextID) inContextID="";

	/* Iterate through list of registered contexts and return a reference to
	 * existing context if found.
	 */
	for(iter=priv->registeredContexts; iter; iter=g_list_next(iter))
	{
		/* Get currently iterated context */
		if(!iter->data || !XFDASHBOARD_IS_SEARCH_CONTEXT(iter->data)) continue;
		context=XFDASHBOARD_SEARCH_CONTEXT(iter->data);

		/* If currently iterated context matches the one to lookup, take
		 * reference and return it.
		 */
		data=g_object_get_qdata(G_OBJECT(context), XFDASHBOARD_SEARCH_MANAGER_CONTEXT_DATA_QUARK);
		if(g_strcmp0(data->id, inContextID)==0)
		{
			g_object_ref(context);
			return(context);
		}
	}

	/* If we get here, we did not find a matching search context, so create
	 * a new context, set ID, add it to list of registered ones and return it.
	 */
	context=g_object_new(XFDASHBOARD_TYPE_SEARCH_CONTEXT, NULL);
	if(!context)
	{
		g_critical("Could not create context with ID '%s'" , inContextID);
		return(NULL);
	}

	data=g_slice_new0(XfdashboardSearchManagerContextData);
	if(!data)
	{
		g_critical("Could not create context data for context with ID '%s'" , inContextID);

		/* Release allocated resources */
		g_object_unref(context);

		return(NULL);
	}

	data->manager=self;
	data->context=context;
	data->id=g_strdup(inContextID);
	g_object_set_qdata_full(G_OBJECT(context),
							XFDASHBOARD_SEARCH_MANAGER_CONTEXT_DATA_QUARK,
							data,
							(GDestroyNotify)_xfdashboard_search_manager_context_data_removed);

	priv->registeredContexts=g_list_prepend(priv->registeredContexts, context);

	XFDASHBOARD_DEBUG(self, SEARCH,
						"Created search context %p with ID '%s'",
						context,
						inContextID);

	return(context);
}

/**
 * xfdashboard_search_manager_get_context_for_widget:
 * @self: A #XfdashboardSearchManager
 * @inContextID: (nullable): The identifier of the search context to retrieve,
 *   or %NULL to use the default context (whose ID is an empty string).
 *   The ID may contain templates that are resolved using @inWidget.
 * @inWidget: (transfer none): The source #GtkWidget to resolve a templated
 *   context ID at @inContextID.
 *
 * Retrieves a search context based on its potentially templated context ID at
 * @inContextID from the search manager at @self. If %NULL is used for the ID at
 * @inContextID, the default context with an empty string ("") as the ID is
 * retrieved.
 *
 * If no context with the specified ID is currently registered, a new
 * #XfdashboardSearchContext is created with that ID, added to the list of
 * registered contexts of the search manager, and returned.
 *
 * Unlike xfdashboard_search_manager_get_context(), this function accepts
 * template markers in @inContextID. A marker is a "%" followed by a letter.
 * Before the lookup, each marker is replaced by a value derived from
 * @inWidget. The following markers are supported:
 *
 *   %s: Replaced by the unique ID of the #XfdashboardScene that contains
 *       @inWidget.
 *
 * The caller is responsible to free the returned context after use with
 * g_object_unref().
 *
 * Returns: (transfer full): A #XfdashboardSearchContext associated with the 
 *   requested ID or %NULL if the creation of a new context fails.
 */
XfdashboardSearchContext* xfdashboard_search_manager_get_context_for_widget(XfdashboardSearchManager *self,
																			const gchar *inContextID,
																			GtkWidget *inWidget)
{
	gchar								*id;
	XfdashboardSearchContext			*context;

	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_MANAGER(self), NULL);
	g_return_val_if_fail(GTK_IS_WIDGET(inWidget), NULL);

	/* If a context ID is provided, lookup markers and replace them */
	id=NULL;
	if(inContextID)
	{
		GString							*idReplaced;
		const gchar						*iter;
		gunichar						c;

		/* Iterate through provided context ID and replace %-escaped marker
		 * known with the corresponding string.
		 */
		iter=inContextID;
		idReplaced=g_string_new(NULL);
		while(*iter)
		{
			/* Get currently iterated UTF-8 character */
			c=g_utf8_get_char_validated(iter, -1);

			/* If we got the escape character "%", then get next character to
			 * determine if and how to replace this marker. If we cannot
			 * replace the marker, add the escaped sequence as-is.
			 */
			if(c=='%')
			{
				/* Get next character */
				iter=g_utf8_next_char(iter);
				c=g_utf8_get_char_validated(iter, -1);

				/* Replace the marker but the default is to add the marker
				 * sequence as-is.
				 */
				switch(c)
				{
					/* Replace "%s" with address of parent scene of widget */
					case 's':
						g_string_append_printf(idReplaced,
												"scene%p", xfdashboard_get_scene_of_widget(inWidget));
						break;

					/* The default is to add the marker sequence as-is as it
					 * could not be replace with anything known.
					 */
					default:
						g_string_append_c(idReplaced, '%');
						g_string_append_unichar(idReplaced, c);
						break;
				}
			}

			/* Move to next UTF-8 character in string */
			iter=g_utf8_next_char(iter);
		}

		/* Get new (modified) context ID */
		id=g_string_free(idReplaced, FALSE);
	}

	/* Lookup context with (modified) ID */
	context=xfdashboard_search_manager_get_context(self, id);

	/* Release allocated resources */
	if(id) g_free(id);

	/* Return context found */
	return(context);
}

/**
 * xfdashboard_search_manager_handle_key_event:
 * @self: A #XfdashboardSearchManager
 * @inController: The #GtkEventControllerKey handling the current key event
 *
 * Sends the key event at @inController to the last active widget known to
 * handle these kind of key events at @self.
 *
 * Returns: #GDK_EVENT_STOP if event was handled or #GDK_EVENT_PROPAGATE if the
 *   event was not handled
 */
gboolean xfdashboard_search_manager_handle_key_event(XfdashboardSearchManager *self,
														GtkEventControllerKey *inController)
{
	XfdashboardSearchManagerPrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_MANAGER(self), GDK_EVENT_PROPAGATE);
	g_return_val_if_fail(GTK_IS_EVENT_CONTROLLER_KEY(inController), GDK_EVENT_PROPAGATE);

	priv=self->priv;

	/* If no widget is known to handle these key event, return propate state */
	if(!priv->keyEventForwardTarget) return(GDK_EVENT_PROPAGATE);

	/* Forward key event to known widget and return its result */
	return(gtk_event_controller_key_forward(inController, priv->keyEventForwardTarget));
}
