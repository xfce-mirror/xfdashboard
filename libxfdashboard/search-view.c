/*
 * search-view: A view showing result items matching search criteria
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
 * SECTION:search-view
 * @short_description: A view showing the results for a search with requested
 *   search terms
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardSearchView is a view used to show the results of a search. It
 * listens to the associated #XfdashboardSearchContext to add or remove search
 * containers to this view when a search provider is added to or removed from
 * the context as well as handling the focus. Updating the result set of each
 * provider visually will be handled by each #XfdashboardSearchContainer but not
 * by #XfdashboardSearchView. 
 *
 * <note><para>
 * This view is an internal view and registered by #XfdashboardCore. You should
 * not register an additional instance of this view at #XfdashboardViewManager.
 * </para></note>
 */

#include <libxfdashboard/search-view.h>

#include <glib/gi18n-lib.h>
#include <gtk/gtk.h>

#include <libxfdashboard/box-layout.h>
#include <libxfdashboard/core.h>
#include <libxfdashboard/enums.h>
#include <libxfdashboard/search-container.h>
#include <libxfdashboard/search-context.h>
#include <libxfdashboard/search-manager.h>
#include <libxfdashboard/selection-controller.h>
#include <libxfdashboard/utils.h>
#include <libxfdashboard/view-modable.h>
#include <libxfdashboard/debug.h>


/* Define this class in GObject system */
static void _xfdashboard_search_view_focusable_iface_init(XfdashboardFocusableInterface *iface);

struct _XfdashboardSearchViewPrivate
{
	/* Properties related */
	gchar								*searchContextID;

	/* Instance related */
	XfdashboardSearchContext			*searchContext;
	guint								contextActiveChangedID;
	guint								contextProviderAddedID;
	guint								contextProviderRemovedID;

	gboolean							hasFocus;
	gboolean							focusOnActivate;
};

G_DEFINE_TYPE_WITH_CODE(XfdashboardSearchView,
						xfdashboard_search_view,
						XFDASHBOARD_TYPE_VIEW,
						G_ADD_PRIVATE(XfdashboardSearchView)
						G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_FOCUSABLE, _xfdashboard_search_view_focusable_iface_init))

/* Properties */
enum
{
	PROP_0,

	PROP_SEARCH_CONTEXT_ID,
	PROP_FOCUS_ON_ACTIVATE,

	PROP_LAST
};

static GParamSpec* XfdashboardSearchViewProperties[PROP_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* The provider icon or name in search container was clicked */
static void _xfdashboard_search_view_on_container_provider_clicked(XfdashboardSearchView *self,
																	gpointer inUserData)
{
	XfdashboardSearchContainer			*container;
	XfdashboardSearchProvider			*provider;
	XfdashboardSearchTerms				*searchTerms;
	GError								*error;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_VIEW(self));
	g_return_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(inUserData));

	container=XFDASHBOARD_SEARCH_CONTAINER(inUserData);
	error=NULL;

	/* Get search provider bound at container and the last search terms handled
	 * in search container.
	 */
	provider=xfdashboard_search_container_get_provider(container);
	searchTerms=xfdashboard_search_container_get_search_terms(container);

	/* Launches an external search of search provider */
	if(!xfdashboard_search_provider_launch_search(provider, searchTerms, &error))
	{
		const gchar					*providerName;
		XfdashboardImageInfo		*providerIcon;
		XfdashboardNotification		*notification;

		/* Get provider name or least its ID for error message */
		providerName=xfdashboard_search_provider_get_name(provider);
		if(!providerName) providerName=xfdashboard_search_provider_get_id(provider);

		/* Get provider icon for error message */
		providerIcon=xfdashboard_search_provider_get_icon(provider);

		/* Create notification, set icon, subject and message */
		notification=xfdashboard_notification_new();
		xfdashboard_notification_set_subject_va(notification,
												"Search provider '%s' failed to launch search",
												providerName);
		xfdashboard_notification_set_message(notification, error->message);
		xfdashboard_notification_set_icon(notification, providerIcon);

		/* Send notification */
		xfdashboard_notification_send(notification);

		/* Release allocated resources */
		g_object_unref(notification);
	}
}

/* A search container updated its results list container */
static void _xfdashboard_search_view_on_container_results_updated(XfdashboardSearchView *self,
																	gpointer inUserData)
{
	XfdashboardSearchViewPrivate		*priv;
	GtkWidget							*selection;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_VIEW(self));

	priv=self->priv;

	/* If we have the focus but no selection, then it is time to get one ;) */
	if(priv->hasFocus &&
		!xfdashboard_focusable_get_selection(XFDASHBOARD_FOCUSABLE(self)))
	{
		selection=xfdashboard_focusable_find_selection(XFDASHBOARD_FOCUSABLE(self), NULL, XFDASHBOARD_SELECTION_TARGET_FIRST);
		if(selection) xfdashboard_focusable_set_selection(XFDASHBOARD_FOCUSABLE(self), selection);
	}
}

/* Find the first search container in view */
static XfdashboardSearchContainer* _xfdashboard_search_view_get_first_container(XfdashboardSearchView *self)
{
	XfdashboardSearchViewPrivate		*priv;
	GtkWidget							*container;

	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_VIEW(self), NULL);

	priv=self->priv;

	/* Iterate through child widgets and return the first container matching the
	 * search context (should usually be the first search container at all but
	 * you never know).
	 */
	for(container=gtk_widget_get_first_child(GTK_WIDGET(self)); container; container=gtk_widget_get_next_sibling(container))
	{
		/* If currently iterated child widget is a container and its search
		 * context matches ours, then return this one.
		 */
		if(XFDASHBOARD_IS_SEARCH_CONTAINER(container) &&
			xfdashboard_search_container_get_context(XFDASHBOARD_SEARCH_CONTAINER(container))==priv->searchContext)
		{
			/* We found it, so return it */
			return(XFDASHBOARD_SEARCH_CONTAINER(container));
		}
	}

	/* If we get here, we did not find a matching container and return NULL */
	return(NULL);
}

// TODO: /* Find the previous search container in view before the requested one */
// TODO: static XfdashboardSearchContainer* _xfdashboard_search_view_get_prev_container(XfdashboardSearchView *self,
																				// TODO: XfdashboardSearchContainer *inContainer)
// TODO: {
	// TODO: XfdashboardSearchViewPrivate		*priv;
	// TODO: GtkWidget							*container;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_VIEW(self), NULL);
	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(inContainer), NULL);

	// TODO: priv=self->priv;

	// TODO: /* Iterate through child widgets in reverse order from the requested
	 // TODO: * container and return the first container matching the search context
	 // TODO: * (should usually be the first search container at all but you never know).
	 // TODO: */
	// TODO: for(container=gtk_widget_get_prev_sibling(GTK_WIDGET(inContainer)); container; container=gtk_widget_get_prev_sibling(container))
	// TODO: {
		// TODO: /* If currently iterated child widget is a container and its search
		 // TODO: * context matches ours, then validate widget to be a direct or indirect
		 // TODO: * child of this view before returning this one.
		 // TODO: */
		// TODO: if(XFDASHBOARD_IS_SEARCH_CONTAINER(container) &&
			// TODO: xfdashboard_search_container_get_context(XFDASHBOARD_SEARCH_CONTAINER(container))==priv->searchContext &&
			// TODO: xfdashboard_actor_contains_child(XFDASHBOARD_ACTOR(self), GTK_WIDGET(container)))
		// TODO: {
			// TODO: /* We found it, so return it */
			// TODO: return(XFDASHBOARD_SEARCH_CONTAINER(container));
		// TODO: }
	// TODO: }

	// TODO: /* If we get here, we did not find a matching container and return NULL */
	// TODO: return(NULL);
// TODO: }

// TODO: /* Find the next search container in view after the requested one */
// TODO: static XfdashboardSearchContainer* _xfdashboard_search_view_get_next_container(XfdashboardSearchView *self,
																				// TODO: XfdashboardSearchContainer *inContainer)
// TODO: {
	// TODO: XfdashboardSearchViewPrivate		*priv;
	// TODO: GtkWidget							*container;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_VIEW(self), NULL);
	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(inContainer), NULL);

	// TODO: priv=self->priv;

	// TODO: /* Iterate through child widgets from the requested container and return the
	 // TODO: * first container matching the search context (should usually be the first
	 // TODO: * search container at all but you never know).
	 // TODO: */
	// TODO: for(container=gtk_widget_get_next_sibling(GTK_WIDGET(inContainer)); container; container=gtk_widget_get_next_sibling(container))
	// TODO: {
		// TODO: /* If currently iterated child widget is a container and its search
		 // TODO: * context matches ours, then validate widget to be a direct or indirect
		 // TODO: * child of this view before returning this one.
		 // TODO: */
		// TODO: if(XFDASHBOARD_IS_SEARCH_CONTAINER(container) &&
			// TODO: xfdashboard_search_container_get_context(XFDASHBOARD_SEARCH_CONTAINER(container))==priv->searchContext &&
			// TODO: xfdashboard_actor_contains_child(XFDASHBOARD_ACTOR(self), GTK_WIDGET(container)))
		// TODO: {
			// TODO: /* We found it, so return it */
			// TODO: return(XFDASHBOARD_SEARCH_CONTAINER(container));
		// TODO: }
	// TODO: }

	// TODO: /* If we get here, we did not find a matching container and return NULL */
	// TODO: return(NULL);
// TODO: }

// TODO: /* Find the last search container in view */
// TODO: static XfdashboardSearchContainer* _xfdashboard_search_view_get_last_container(XfdashboardSearchView *self)
// TODO: {
	// TODO: XfdashboardSearchViewPrivate		*priv;
	// TODO: GtkWidget							*container;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_VIEW(self), NULL);

	// TODO: priv=self->priv;

	// TODO: /* Iterate through child widgets in reverse order and return the first
	 // TODO: * container matching the search context (should usually be the first search
	 // TODO: * container at all but you never know).
	 // TODO: */
	// TODO: for(container=gtk_widget_get_last_child(GTK_WIDGET(self)); container; container=gtk_widget_get_prev_sibling(container))
	// TODO: {
		// TODO: /* If currently iterated child widget is a container and its search
		 // TODO: * context matches ours, then return this one.
		 // TODO: */
		// TODO: if(XFDASHBOARD_IS_SEARCH_CONTAINER(container) &&
			// TODO: xfdashboard_search_container_get_context(XFDASHBOARD_SEARCH_CONTAINER(container))==priv->searchContext)
		// TODO: {
			// TODO: /* We found it, so return it */
			// TODO: return(XFDASHBOARD_SEARCH_CONTAINER(container));
		// TODO: }
	// TODO: }

	// TODO: /* If we get here, we did not find a matching container and return NULL */
	// TODO: return(NULL);
// TODO: }

/* Find search container in view containing requested child widget */
static XfdashboardSearchContainer* _xfdashboard_search_view_get_container_for_child(XfdashboardSearchView *self, GtkWidget *inChild)
{
	XfdashboardSearchViewPrivate		*priv;
	GtkWidget							*container;

	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_VIEW(self), NULL);
	g_return_val_if_fail(GTK_IS_WIDGET(inChild), NULL);

	priv=self->priv;

	/* Iterate through child widgets and return the first container matching the
	 * search context (should usually be the first search container at all but
	 * you never know) and contains the requested child widget.
	 */
	for(container=gtk_widget_get_first_child(GTK_WIDGET(self)); container; container=gtk_widget_get_next_sibling(container))
	{
		/* If currently iterated child widget is a container and its search
		 * context matches ours, then return this one.
		 */
		if(XFDASHBOARD_IS_SEARCH_CONTAINER(container) &&
			xfdashboard_search_container_get_context(XFDASHBOARD_SEARCH_CONTAINER(container))==priv->searchContext &&
			xfdashboard_actor_contains_child(XFDASHBOARD_ACTOR(container), inChild))
		{
			/* We found it, so return it */
			return(XFDASHBOARD_SEARCH_CONTAINER(container));
		}
	}

	/* If we get here, we did not find a matching container and return NULL */
	return(NULL);
}

/* Create and set up search container for provider at current or a specified
 * search context.
 */
static XfdashboardSearchContainer* _xfdashboard_search_view_create_container_for_provider(XfdashboardSearchView *self,
																							XfdashboardSearchProvider *inProvider,
																							XfdashboardSearchContext *inContext)
{
	XfdashboardSearchViewPrivate		*priv;
	GtkWidget							*container;

	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_VIEW(self), NULL);
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(inProvider), NULL);
	g_return_val_if_fail(!inContext || XFDASHBOARD_IS_SEARCH_CONTEXT(inContext), NULL);

	priv=self->priv;

	/* If no context is provided, use current context */
	if(!inContext) inContext=priv->searchContext;

	/* Create search container */
	container=xfdashboard_search_container_new(priv->searchContext, inProvider);
	if(!container)
	{
		g_critical("Failed to create search container at %s for search provider %s",
					G_OBJECT_TYPE_NAME(self),
					xfdashboard_search_provider_get_name(inProvider));
		return(NULL);
	}

	/* Set up search container */
	g_signal_connect_swapped(container,
								"provider-clicked",
								G_CALLBACK(_xfdashboard_search_view_on_container_provider_clicked),
								self);
	g_signal_connect_swapped(container,
								"results-updated",
								G_CALLBACK(_xfdashboard_search_view_on_container_results_updated),
								self);

	/* Return newly created search container */
	return(XFDASHBOARD_SEARCH_CONTAINER(container));
}

/* Find search container for provider at at current or a specified context */
static XfdashboardSearchContainer* _xfdashboard_search_view_get_container_for_provider(XfdashboardSearchView *self,
																						XfdashboardSearchProvider *inProvider,
																						XfdashboardSearchContext *inContext)
{
	XfdashboardSearchViewPrivate		*priv;
	GtkWidget							*child;
	XfdashboardSearchContainer			*container;

	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_VIEW(self), NULL);
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(inProvider), NULL);
	g_return_val_if_fail(!inContext || XFDASHBOARD_IS_SEARCH_CONTEXT(inContext), NULL);

	priv=self->priv;

	/* If no context is provided, use current context */
	if(!inContext) inContext=priv->searchContext;

	/* Iterate through all children of view and return the search container
	 * matching in current context and requested search provider.
	 */
	for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Skip widget which are not search containers */
		if(!XFDASHBOARD_IS_SEARCH_CONTAINER(child)) continue;

		/* Check if search container matches context and search provider. If
		 * it does, return it.
		 */
		container=XFDASHBOARD_SEARCH_CONTAINER(child);
		if(xfdashboard_search_container_get_context(container)==priv->searchContext &&
			xfdashboard_search_container_get_provider(container)==inProvider)
		{
			return(container);
		}
	}

	/* If we get here, we did not find a matching search container, so return
	 * NULL here.
	 */
	return(NULL);
}

/* The active state at search context changed */
static void _xfdashboard_search_view_on_context_active_changed(XfdashboardSearchView *self,
																gpointer inUserData)
{
	XfdashboardSearchViewPrivate		*priv;
	XfdashboardSearchContext			*context;
	gboolean							enable;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_VIEW(self));
	g_return_if_fail(XFDASHBOARD_IS_SEARCH_CONTEXT(inUserData));

	priv=self->priv;
	context=XFDASHBOARD_SEARCH_CONTEXT(inUserData);

	/* If search state of context changed to active, enable this view, but if
	 * it changed to inactive, disable this view.
	 */
	enable=xfdashboard_search_context_get_active(context);
	xfdashboard_view_set_enabled(XFDASHBOARD_VIEW(self), enable);

	/* If search view was enabled, activate it as well */
	if(enable)
	{
		XfdashboardFocusManager			*focusManager;
		XfdashboardFocusable			*oldFocus;

		/* If we should not focus this view on activation, we have to remember
		 * which actor has the focus now before we activate the view, and to
		 * restore it after activation.
		 */
		if(!priv->focusOnActivate)
		{
			focusManager=xfdashboard_core_get_focus_manager();
			oldFocus=xfdashboard_focus_manager_get_focus(focusManager);
		}

		xfdashboard_view_activate(XFDASHBOARD_VIEW(self));

		if(!priv->focusOnActivate)
		{
			xfdashboard_focus_manager_set_focus(focusManager, oldFocus);
		}
	}
}

/* A search provider was registered */
static void _xfdashboard_search_view_on_context_provider_added(XfdashboardSearchView *self,
																XfdashboardSearchProvider *inProvider,
																gpointer inUserData)
{
	XfdashboardSearchContext			*context;
	XfdashboardSearchContainer			*container;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_VIEW(self));
	g_return_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(inProvider));
	g_return_if_fail(XFDASHBOARD_IS_SEARCH_CONTEXT(inUserData));

	context=XFDASHBOARD_SEARCH_CONTEXT(inUserData);

	/* Create search container for newly registered search provider at current
	 * context, if it was not created already.
	 */
	container=_xfdashboard_search_view_get_container_for_provider(self, inProvider, context);
	if(!container)
	{
		container=_xfdashboard_search_view_create_container_for_provider(self, inProvider, context);
		xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), GTK_WIDGET(container));

		XFDASHBOARD_DEBUG(self, MISC,
							"Created search container for search provider %s of type %s in %s",
							xfdashboard_search_provider_get_name(inProvider),
							G_OBJECT_TYPE_NAME(inProvider),
							G_OBJECT_TYPE_NAME(self));
	}
}

/* A search provider was unregistered */
static void _xfdashboard_search_view_on_context_provider_removed(XfdashboardSearchView *self,
																	XfdashboardSearchProvider *inProvider,
																	gpointer inUserData)
{
	XfdashboardSearchContext			*context;
	XfdashboardSearchContainer			*container;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_VIEW(self));
	g_return_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(inProvider));
	g_return_if_fail(XFDASHBOARD_IS_SEARCH_CONTEXT(inUserData));

	context=XFDASHBOARD_SEARCH_CONTEXT(inUserData);

	/* Destroy search container for unregistered search provider at current
	 * context, if a container was created.
	 */
	container=_xfdashboard_search_view_get_container_for_provider(self, inProvider, context);
	if(container)
	{
		xfdashboard_actor_remove_child(XFDASHBOARD_ACTOR(self), GTK_WIDGET(container));

		XFDASHBOARD_DEBUG(self, SEARCH,
							"Removed search container for search provider %s of type %s in %s",
							xfdashboard_search_provider_get_name(inProvider),
							G_OBJECT_TYPE_NAME(inProvider),
							G_OBJECT_TYPE_NAME(self));
	}
}

/* Set search context ID this search view is associated to which is used to
 * manage creation and destruction of search containers based on its signals.
 */
static void _xfdashboard_search_view_set_search_context_id(XfdashboardSearchView *self,
															const gchar *inID)
{
	XfdashboardSearchViewPrivate		*priv;
	XfdashboardSearchManager			*searchManager;
	GtkWidget							*child;
	GtkWidget							*next;
	GList								*providers;
	GList								*iter;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_VIEW(self));
	g_return_if_fail(inID);

	priv=self->priv;

	/* Return immediately if value has not changed */
	if(g_strcmp0(priv->searchContextID, inID)==0) return;

	/* Release old value */
	if(priv->searchContext)
	{
		/* Remove all search containers for current context */
		child=gtk_widget_get_last_child(GTK_WIDGET(self));
		while(child)
		{
			/* Get next widget to check before removing the currently
			 * possible search container.
			 */
			next=gtk_widget_get_prev_sibling(child);

			/* If widget is a search container and matches in context,
			 * then remove it.
			 */
			if(XFDASHBOARD_IS_SEARCH_CONTAINER(child))
			{
				xfdashboard_actor_remove_child(XFDASHBOARD_ACTOR(self), child);
			}

			/* Continue iterator with remembered next widget */
			child=next;
		}

		/* Disconnect signals */
		if(priv->contextActiveChangedID)
		{
			g_signal_handler_disconnect(priv->searchContext, priv->contextActiveChangedID);
			priv->contextActiveChangedID=0L;
		}

		if(priv->contextProviderAddedID)
		{
			g_signal_handler_disconnect(priv->searchContext, priv->contextProviderAddedID);
			priv->contextProviderAddedID=0L;
		}

		if(priv->contextProviderRemovedID)
		{
			g_signal_handler_disconnect(priv->searchContext, priv->contextProviderRemovedID);
			priv->contextProviderRemovedID=0L;
		}

		/* Release context */
		g_object_unref(priv->searchContext);
		priv->searchContext=NULL;
	}

	if(priv->searchContextID)
	{
		/* Release context ID */
		g_free(priv->searchContextID);
		priv->searchContextID=NULL;
	}

	/* Set new value */
	priv->searchContextID=g_strdup(inID);

	/* Get new search context from search manager and connect signals to get
	 * notified about provider being added or removed.
	 */
	searchManager=xfdashboard_core_get_search_manager();

	priv->searchContext=xfdashboard_search_manager_get_context_for_widget(searchManager,
																			priv->searchContextID,
																			GTK_WIDGET(self));

	priv->contextActiveChangedID=
		g_signal_connect_swapped(priv->searchContext,
									"active-changed",
									G_CALLBACK(_xfdashboard_search_view_on_context_active_changed),
									self);

	priv->contextProviderAddedID=
		g_signal_connect_swapped(priv->searchContext,
									"provider-added",
									G_CALLBACK(_xfdashboard_search_view_on_context_provider_added),
									self);

	priv->contextProviderRemovedID=
		g_signal_connect_swapped(priv->searchContext,
									"provider-removed",
									G_CALLBACK(_xfdashboard_search_view_on_context_provider_removed),
									self);

	/* Notify about property change */
	g_object_notify_by_pspec(G_OBJECT(self), XfdashboardSearchViewProperties[PROP_SEARCH_CONTEXT_ID]);

	/* Create and add search container for each provider at new context */
	providers=xfdashboard_search_context_get_providers(priv->searchContext);
	for(iter=providers; iter; iter=g_list_next(iter))
	{
		/* Skip invalid data */
		if(!iter->data || !XFDASHBOARD_IS_SEARCH_PROVIDER(iter->data)) continue;

		/* Create search container for currently iterate search provider */
		_xfdashboard_search_view_on_context_provider_added(self,
															XFDASHBOARD_SEARCH_PROVIDER(iter->data),
															priv->searchContext);
	}
	g_list_free_full(providers, g_object_unref);
}

/* Set if to change focus to this view when activated or to keep focus */
static void _xfdashboard_search_view_set_focus_on_activate(XfdashboardSearchView *self,
															gboolean inFocusOnActivate)
{
	XfdashboardSearchViewPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_VIEW(self));

	priv=self->priv;

	/* Set value if changed */
	if(priv->focusOnActivate!=inFocusOnActivate)
	{
		/* Set value */
		priv->focusOnActivate=inFocusOnActivate;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardSearchViewProperties[PROP_FOCUS_ON_ACTIVATE]);
	}
}

// TODO: Check if we should use this function to determine incremental search in XfdashboardSearchContext - adapted to XfdashboardSearchTerms
// TODO: /* Check if we can perform an incremental search at search provider for requested search terms */
// TODO: static gboolean _xfdashboard_search_view_can_do_incremental_search(gchar **inProviderLastTerms,
																	// TODO: gchar **inCurrentSearchTerms)
// TODO: {
	// TODO: gchar						**iterProvider;
	// TODO: gchar						**iterCurrent;

	// TODO: g_return_val_if_fail(inCurrentSearchTerms, FALSE);

	// TODO: /* If no last search terms for search provider was provided
	 // TODO: * then return FALSE to perform full search.
	 // TODO: */
	// TODO: if(!inProviderLastTerms) return(FALSE);

	// TODO: /* Check for incremental search. An incremental search can be done
	 // TODO: * if the last search terms for a search provider is given, the order
	 // TODO: * in last search terms of search provider and the current search terms
	 // TODO: * has not changed and each term in both search terms is a case-sensitive
	 // TODO: * prefix of the term previously used.
	 // TODO: */
	// TODO: iterProvider=inProviderLastTerms;
	// TODO: iterCurrent=inCurrentSearchTerms;
	// TODO: while(*iterProvider && *iterCurrent)
	// TODO: {
		// TODO: if(g_strcmp0(*iterProvider, *iterCurrent)>0) return(FALSE);

		// TODO: iterProvider++;
		// TODO: iterCurrent++;
	// TODO: }

	// TODO: /* If we are at end of list of terms in both search term
	 // TODO: * then both terms list are equal and return TRUE here.
	 // TODO: */
	// TODO: if(!(*iterProvider) && !(*iterCurrent)) return(TRUE);

	// TODO: /* If we get here both terms list the criteria do not match
	 // TODO: * and an incremental search cannot be done. Return FALSE
	 // TODO: * to indicate that a full search is needed.
	 // TODO: */
	// TODO: return(FALSE);
// TODO: }


/* IMPLEMENTATION: Interface XfdashboardFocusable */

/* Determine if widget can get the focus */
static gboolean _xfdashboard_search_view_focusable_can_focus(XfdashboardFocusable *inFocusable)
{
	XfdashboardSearchView			*self;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_VIEW(inFocusable), FALSE);

	self=XFDASHBOARD_SEARCH_VIEW(inFocusable);

	/* Chain up to determine if widget can be focused at all */
	if(!XFDASHBOARD_FOCUSABLE_PARENT_IFACE(XFDASHBOARD_TYPE_SEARCH_VIEW)->can_focus(inFocusable)) return(FALSE);

	/* If this view is not enabled it is not focusable */
	if(!xfdashboard_view_get_enabled(XFDASHBOARD_VIEW(self))) return(FALSE);

	/* If we get here this widget can be focused */
	return(TRUE);
}

/* This widget gets the focus */
static void _xfdashboard_search_view_focusable_set_focus(XfdashboardFocusable *inFocusable)
{
	XfdashboardSearchView				*self;
	XfdashboardSearchViewPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable));
	g_return_if_fail(XFDASHBOARD_IS_SEARCH_VIEW(inFocusable));

	self=XFDASHBOARD_SEARCH_VIEW(inFocusable);
	priv=self->priv;

	/* Chain up to set focus to this actor */
	XFDASHBOARD_FOCUSABLE_PARENT_IFACE(XFDASHBOARD_TYPE_SEARCH_VIEW)->set_focus(inFocusable);

	/* Set flag that this widget got focus */
	priv->hasFocus=TRUE;
}

/* This widget lost the focus */
static void _xfdashboard_search_view_focusable_unset_focus(XfdashboardFocusable *inFocusable)
{
	XfdashboardSearchView				*self;
	XfdashboardSearchViewPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable));
	g_return_if_fail(XFDASHBOARD_IS_SEARCH_VIEW(inFocusable));

	self=XFDASHBOARD_SEARCH_VIEW(inFocusable);
	priv=self->priv;

	/* Chain up to unset focus from this actor */
	XFDASHBOARD_FOCUSABLE_PARENT_IFACE(XFDASHBOARD_TYPE_SEARCH_VIEW)->unset_focus(inFocusable);

	/* Set flag that this widget got focus */
	priv->hasFocus=FALSE;
}

/* Determine if this widget supports selection */
static gboolean _xfdashboard_search_view_focusable_supports_selection(XfdashboardFocusable *inFocusable)
{
	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_VIEW(inFocusable), FALSE);

	/* This widget supports selection */
	return(TRUE);
}

/* Set new selection */
static gboolean _xfdashboard_search_view_focusable_set_selection(XfdashboardFocusable *inFocusable,
																	GtkWidget *inSelection)
{
	XfdashboardSearchView				*self;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_VIEW(inFocusable), FALSE);
	g_return_val_if_fail(!inSelection || GTK_IS_WIDGET(inSelection), FALSE);

	self=XFDASHBOARD_SEARCH_VIEW(inFocusable);

	/* Check that selection is a direct or indirect child (as a child of a
	 * container) of this widget
	 */
	if(inSelection &&
		!xfdashboard_actor_contains_child(XFDASHBOARD_ACTOR(self), inSelection))
	{
		g_warning("%s is not a child of %s and cannot be selected",
					G_OBJECT_TYPE_NAME(inSelection),
					G_OBJECT_TYPE_NAME(self));

		return(FALSE);
	}

	/* Chain up to set new selection */
	XFDASHBOARD_FOCUSABLE_PARENT_IFACE(XFDASHBOARD_TYPE_SEARCH_VIEW)->set_selection(inFocusable, inSelection);

	/* Ensure selection is visible if we have any selection */
	if(inSelection &&
		xfdashboard_view_need_scroll_for_child(XFDASHBOARD_VIEW(self), inSelection, NULL, NULL))
	{
		xfdashboard_view_child_ensure_visible(XFDASHBOARD_VIEW(self), inSelection);
	}

	/* New selection was set successfully */
	return(TRUE);
}

/* Find requested selection target depending of current selection */
static GtkWidget* _xfdashboard_search_view_focusable_find_selection(XfdashboardFocusable *inFocusable,
																	GtkWidget *inSelection,
																	XfdashboardSelectionTarget inDirection)
{
	XfdashboardSearchView				*self;
	GtkWidget							*selection;
	GtkWidget							*newSelection;
	XfdashboardSearchContainer			*container;
	gchar								*valueName;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), NULL);
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_VIEW(inFocusable), NULL);
	g_return_val_if_fail(!inSelection || GTK_IS_WIDGET(inSelection), NULL);
	g_return_val_if_fail(inDirection>=0 && inDirection<=XFDASHBOARD_SELECTION_TARGET_NEXT, NULL);

	self=XFDASHBOARD_SEARCH_VIEW(inFocusable);
	selection=inSelection;
	newSelection=NULL;

	/* If there is nothing selected, lookup first actor in first container and
	 * return it as new selection.
	 */
	if(!inSelection)
	{
		/* Get first container matching the search context (should usually be
		 * the first search container at all but you never know).
		 */
		container=_xfdashboard_search_view_get_first_container(self);
		if(container)
		{
			/* Ask the search container for first selectable child */
			newSelection=xfdashboard_focusable_find_selection(XFDASHBOARD_FOCUSABLE(container), inSelection, XFDASHBOARD_SELECTION_TARGET_FIRST);
		}

		valueName=xfdashboard_get_enum_value_name(XFDASHBOARD_TYPE_SELECTION_TARGET, inDirection);
		XFDASHBOARD_DEBUG(self, ACTOR,
							"No selection at %s, so select first child %s for direction %s",
							G_OBJECT_TYPE_NAME(self),
							newSelection ? G_OBJECT_TYPE_NAME(newSelection) : "<nil>",
							valueName);
		g_free(valueName);

		return(newSelection);
	}

	/* Lookup search container containing the current selection */
	container=_xfdashboard_search_view_get_container_for_child(self, inSelection);
	if(!container)
	{
		GtkWidget							*parent;

		parent=gtk_widget_get_parent(inSelection);
		g_warning("Cannot lookup selection target at %s because %s is a child of %s but not of any search container",
					G_OBJECT_TYPE_NAME(self),
					G_OBJECT_TYPE_NAME(inSelection),
					parent ? G_OBJECT_TYPE_NAME(parent) : "<nil>");

		return(NULL);
	}

	/* Find target selection */
	newSelection=xfdashboard_focusable_find_selection(XFDASHBOARD_FOCUSABLE(container), inSelection, inDirection);
	// TODO: If newSelection not found, get newSelection from previous or next
	// TODO: container depending on direction

	/* If new selection could be found override current selection with it */
	if(newSelection) selection=newSelection;

	/* Return new selection found */
	XFDASHBOARD_DEBUG(self, ACTOR,
						"Selecting %s at %s for current selection %s in direction %u",
						selection ? G_OBJECT_TYPE_NAME(selection) : "<nil>",
						G_OBJECT_TYPE_NAME(self),
						inSelection ? G_OBJECT_TYPE_NAME(inSelection) : "<nil>",
						inDirection);

	return(selection);
}

/* Activate selection */
static gboolean _xfdashboard_search_view_focusable_activate_selection(XfdashboardFocusable *inFocusable,
																		GtkWidget *inSelection)
{
	XfdashboardSearchView				*self;
	XfdashboardSearchContainer			*container;
	gboolean							result;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_VIEW(inFocusable), FALSE);
	g_return_val_if_fail(GTK_IS_WIDGET(inSelection), FALSE);

	self=XFDASHBOARD_SEARCH_VIEW(inFocusable);

	/* Lookup search container containing the current selection */
	container=_xfdashboard_search_view_get_container_for_child(self, inSelection);
	if(!container)
	{
		GtkWidget							*parent;

		parent=gtk_widget_get_parent(inSelection);
		g_warning("Cannot activate selection at %s because %s is a child of %s but not of any search container",
					G_OBJECT_TYPE_NAME(self),
					G_OBJECT_TYPE_NAME(inSelection),
					parent ? G_OBJECT_TYPE_NAME(parent) : "<nil>");

		return(FALSE);
	}

	/* Activate selection */
	result=xfdashboard_focusable_activate_selection(XFDASHBOARD_FOCUSABLE(container),
													inSelection);

	/* Return activation result */
	XFDASHBOARD_DEBUG(self, ACTOR,
						"Activating %s at %s %s",
						inSelection ? G_OBJECT_TYPE_NAME(inSelection) : "<nil>",
						G_OBJECT_TYPE_NAME(self),
						result ? "succeeded" : "failed");

	return(result);
}

/* Interface initialization
 * Set up default functions
 */
void _xfdashboard_search_view_focusable_iface_init(XfdashboardFocusableInterface *iface)
{
	iface->can_focus=_xfdashboard_search_view_focusable_can_focus;
	iface->set_focus=_xfdashboard_search_view_focusable_set_focus;
	iface->unset_focus=_xfdashboard_search_view_focusable_unset_focus;

	iface->supports_selection=_xfdashboard_search_view_focusable_supports_selection;
	iface->set_selection=_xfdashboard_search_view_focusable_set_selection;
	iface->find_selection=_xfdashboard_search_view_focusable_find_selection;
	iface->activate_selection=_xfdashboard_search_view_focusable_activate_selection;
}

/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_search_view_dispose(GObject *inObject)
{
	XfdashboardSearchView			*self=XFDASHBOARD_SEARCH_VIEW(inObject);
	XfdashboardSearchViewPrivate	*priv=self->priv;

	/* Ensure we think we lost the focus to prevents selection updates */
	priv->hasFocus=FALSE;

	/* Release allocated resources */
	if(priv->searchContext)
	{
		if(priv->contextActiveChangedID)
		{
			g_signal_handler_disconnect(priv->searchContext, priv->contextActiveChangedID);
			priv->contextActiveChangedID=0L;
		}

		if(priv->contextProviderAddedID)
		{
			g_signal_handler_disconnect(priv->searchContext, priv->contextProviderAddedID);
			priv->contextProviderAddedID=0L;
		}

		if(priv->contextProviderRemovedID)
		{
			g_signal_handler_disconnect(priv->searchContext, priv->contextProviderRemovedID);
			priv->contextProviderRemovedID=0L;
		}

		g_object_unref(priv->searchContext);
		priv->searchContext=NULL;
	}

	if(priv->searchContextID)
	{
		g_free(priv->searchContextID);
		priv->searchContextID=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_search_view_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_search_view_set_property(GObject *inObject,
													guint inPropID,
													const GValue *inValue,
													GParamSpec *inSpec)
{
	XfdashboardSearchView			*self=XFDASHBOARD_SEARCH_VIEW(inObject);

	switch(inPropID)
	{
		case PROP_SEARCH_CONTEXT_ID:
			_xfdashboard_search_view_set_search_context_id(self, g_value_get_string(inValue));
			break;

		case PROP_FOCUS_ON_ACTIVATE:
			_xfdashboard_search_view_set_focus_on_activate(self, g_value_get_boolean(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_search_view_get_property(GObject *inObject,
													guint inPropID,
													GValue *outValue,
													GParamSpec *inSpec)
{
	XfdashboardSearchView			*self=XFDASHBOARD_SEARCH_VIEW(inObject);
	XfdashboardSearchViewPrivate	*priv=self->priv;

	switch(inPropID)
	{
		case PROP_SEARCH_CONTEXT_ID:
			g_value_set_string(outValue, priv->searchContextID);
			break;

		case PROP_FOCUS_ON_ACTIVATE:
			g_value_set_boolean(outValue, priv->focusOnActivate);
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
static void xfdashboard_search_view_class_init(XfdashboardSearchViewClass *klass)
{
	GObjectClass			*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	gobjectClass->dispose=_xfdashboard_search_view_dispose;
	gobjectClass->set_property=_xfdashboard_search_view_set_property;
	gobjectClass->get_property=_xfdashboard_search_view_get_property;

	/* Define properties */
	/**
	* XfdashboardSearchView:search-context-id:
	*
	* The search context ID this search view is associated to and which is used
	* to manage the search container for each search provider.
	*/
	XfdashboardSearchViewProperties[PROP_SEARCH_CONTEXT_ID]=
		g_param_spec_string("search-context-id",
								"Search context ID",
								"The search context ID this search view is associated to",
								"",
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_CONSTRUCT);

	/**
	* XfdashboardSearchView:focus-on-activate:
	*
	* If %TRUE this search view will also get the focus if it is activated. If
	* %FALSE the current focus is unchanged.
	*/
	XfdashboardSearchViewProperties[PROP_FOCUS_ON_ACTIVATE]=
		g_param_spec_boolean("focus-on-activate",
								"Focus on activate",
								"If to focus this view when activated",
								TRUE,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_CONSTRUCT);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardSearchViewProperties);

	/* Define stylable properties */
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardSearchViewProperties[PROP_SEARCH_CONTEXT_ID]);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_search_view_init(XfdashboardSearchView *self)
{
	XfdashboardSearchViewPrivate	*priv;
	XfdashboardImageInfo			*imageInfo;
	XfdashboardLayoutManager		*layout;

	self->priv=priv=xfdashboard_search_view_get_instance_private(self);

	/* Set up default values */
	priv->searchContextID=NULL;
	priv->searchContext=NULL;
	priv->contextActiveChangedID=0L;
	priv->contextProviderAddedID=0L;
	priv->contextProviderRemovedID=0L;
	priv->hasFocus=FALSE;
	priv->focusOnActivate=TRUE;

	/* Set up view but search view is disabled by default */
	imageInfo=xfdashboard_image_info_new_from_icon_name("edit-find");

	xfdashboard_view_set_name(XFDASHBOARD_VIEW(self), _("Search"));
	xfdashboard_view_set_icon(XFDASHBOARD_VIEW(self), imageInfo);
	xfdashboard_view_set_enabled(XFDASHBOARD_VIEW(self), FALSE);
	xfdashboard_view_set_view_fit_mode(XFDASHBOARD_VIEW(self), XFDASHBOARD_VIEW_FIT_MODE_HORIZONTAL);

	xfdashboard_image_info_unref(imageInfo);

	/* Set up actor */
	layout=xfdashboard_box_layout_new();
	xfdashboard_box_layout_set_orientation(XFDASHBOARD_BOX_LAYOUT(layout), GTK_ORIENTATION_VERTICAL);
	xfdashboard_actor_set_layout_manager(XFDASHBOARD_ACTOR(self), layout);

	xfdashboard_view_set_view_fit_mode(XFDASHBOARD_VIEW(self), XFDASHBOARD_VIEW_FIT_MODE_HORIZONTAL);
}
