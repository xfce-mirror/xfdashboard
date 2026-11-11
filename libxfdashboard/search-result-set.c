/*
 * search-result-set: Contains and manages a set of unique identifiers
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

/**
 * SECTION:search-result-set
 * @short_description: Contains and manages a set of unique identifiers of a
 *   completed search query
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardSearchResultSet is a container that manages a set of unique
 * identifiers returned from a completed search query. Each item in the set is
 * represented as a #GVariant, allowing flexible identifier types (strings,
 * integers or composite types).
 *
 * Items are added with xfdashboard_search_result_add_item() to the set and can
 * be set up by a #XfdashboardSearchProvider like this:
 *
 * |[<!-- language="C" -->
 *   XfdashboardSearchResultSet *results;
 *   GVariant                   *item;
 *
 *   results=xfdashboard_search_result_set_new();
 *
 *   // Set up item and add to set
 *   item=g_variant_new(...);
 *   if(!xfdashboard_search_result_set_add_item(results, item)) g_variant_unref(item);
 *
 *   // Set up next item and add also to set
 *   item=g_variant_new(...);
 *   if(!xfdashboard_search_result_set_add_item(results, item)) g_variant_unref(item);
 *
 *   // Set a custom sort function
 *   xfdashboard_search_result_set_set_sort_func(results, my_sort_func, NULL, NULL);
 *
 *   // ... do more stuff ...
 * ]|
 *
 * It also provides set operations as xfdashboard_search_result_set_intersect()
 * and xfdashboard_search_result_set_complement() to combine or compare multiple
 * result sets while a full list of all items can be retrieved via
 * xfdashboard_search_result_set_get_all(). These set operations will return a
 * list, optional sorted using a configured sort function if one was set with
 * xfdashboard_search_result_set_set_sort_func() or
 * xfdashboard_search_result_set_set_sort_func_full().
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/search-result-set.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/utils.h>


/* Define this class in GObject system */
struct _XfdashboardSearchResultSetPrivate
{
	/* Instance related */
	GHashTable								*set;

	XfdashboardSearchResultSetCompareFunc	sortCallback;
	gpointer								sortUserData;
	GDestroyNotify							sortUserDataDestroyFunc;
};

G_DEFINE_TYPE_WITH_PRIVATE(XfdashboardSearchResultSet,
							xfdashboard_search_result_set,
							G_TYPE_OBJECT)


/* IMPLEMENTATION: Private variables and methods */

/* Search result set item related data */
typedef struct _XfdashboardSearchResultSetItemData		XfdashboardSearchResultSetItemData;
struct _XfdashboardSearchResultSetItemData
{
	gint									refCount;
};

/* Create data for an item */
static XfdashboardSearchResultSetItemData* _xfdashboard_search_result_set_item_data_new(void)
{
	XfdashboardSearchResultSetItemData	*data;

	/* Create statistics data */
	data=g_new0(XfdashboardSearchResultSetItemData, 1);
	if(!data) return(NULL);

	/* Set up statistics data */
	data->refCount=1;

	return(data);
}

/* Destroy data for an item */
static void _xfdashboard_search_result_set_item_data_free(XfdashboardSearchResultSetItemData *inData)
{
	g_return_if_fail(inData);

	/* Release common allocated resources */
	g_free(inData);
}

/* Increase reference counter of data for an item */
static XfdashboardSearchResultSetItemData* _xfdashboard_search_result_set_item_data_ref(XfdashboardSearchResultSetItemData *inData)
{
	g_return_val_if_fail(inData, NULL);

	/* Increase reference counter */
	inData->refCount++;

	return(inData);
}

/* Decrease reference counter of data for an item and destroy it if reference
 * counter drops to zero.
 */
static void _xfdashboard_search_result_set_item_data_unref(XfdashboardSearchResultSetItemData *inData)
{
	g_return_if_fail(inData);

	/* Decrease reference counter */
	inData->refCount--;

	/* If reference counter dropped to zero, destroy this data */
	if(inData->refCount==0) _xfdashboard_search_result_set_item_data_free(inData);
}

/* Get data for an item referred by its identifier */
static XfdashboardSearchResultSetItemData* _xfdashboard_search_result_set_item_data_get(XfdashboardSearchResultSet *self, GVariant *inItem)
{
	XfdashboardSearchResultSetPrivate		*priv;
	XfdashboardSearchResultSetItemData		*itemData;

	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_RESULT_SET(self), NULL);
	g_return_val_if_fail(inItem, NULL);

	priv=self->priv;

	/* Lookup item in result but set result to NULL if not found */
	if(!g_hash_table_lookup_extended(priv->set, inItem, NULL, (gpointer*)&itemData))
	{
		itemData=NULL;
	}

	/* Return item data found for item in result set if any */
	return(itemData);
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_search_result_set_dispose(GObject *inObject)
{
	XfdashboardSearchResultSet			*self=XFDASHBOARD_SEARCH_RESULT_SET(inObject);
	XfdashboardSearchResultSetPrivate	*priv=self->priv;

	/* Release allocated resouces */
	if(priv->sortUserData)
	{
		/* Release old sort user data with destroy function if set previously
		 * and reset destroy function.
		 */
		if(priv->sortUserDataDestroyFunc)
		{
			priv->sortUserDataDestroyFunc(priv->sortUserData);
			priv->sortUserDataDestroyFunc=NULL;
		}

		/* Reset sort user data */
		priv->sortUserData=NULL;
	}

	priv->sortCallback=NULL;

	if(priv->set)
	{
		g_hash_table_unref(priv->set);
		priv->set=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_search_result_set_parent_class)->dispose(inObject);
}

/* Class initialization
 * Override functions in parent classes and define properties
 * and signals
 */
static void xfdashboard_search_result_set_class_init(XfdashboardSearchResultSetClass *klass)
{
	GObjectClass		*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	gobjectClass->dispose=_xfdashboard_search_result_set_dispose;
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_search_result_set_init(XfdashboardSearchResultSet *self)
{
	XfdashboardSearchResultSetPrivate	*priv;

	priv=self->priv=xfdashboard_search_result_set_get_instance_private(self);

	/* Set default values */
	priv->set=g_hash_table_new_full(xfdashboard_variant_hash,
									g_variant_equal,
									(GDestroyNotify)g_variant_unref,
									(GDestroyNotify)_xfdashboard_search_result_set_item_data_unref);
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_search_result_set_new:
 *
 * Creates a new empty result set to collect search result items.
 *
 * Returns: (transfer full): The new #XfdashboardSearchResultSet
 */
XfdashboardSearchResultSet* xfdashboard_search_result_set_new(void)
{
	return((XfdashboardSearchResultSet*)g_object_new(XFDASHBOARD_TYPE_SEARCH_RESULT_SET, NULL));
}

/**
 * xfdashboard_search_result_set_get_size:
 * @self: A #XfdashboardSearchResultSet
 *
 * Returns the number of items stored in the result set at @self.
 *
 * Returns: The number of items in result set
 */
guint xfdashboard_search_result_set_get_size(XfdashboardSearchResultSet *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_RESULT_SET(self), 0);

	return(g_hash_table_size(self->priv->set));
}

/**
 * xfdashboard_search_result_set_add_item:
 * @self: A #XfdashboardSearchResultSet
 * @inItem: A #GVariant to add
 *
 * Adds the item of type #GVariant at @inItem to the tesult set @self.
 *
 * If the item at @inItem could be added to the result set, it will take the
 * owenership of the floating #GVariant at @inItem and returns %TRUE.
 *
 * If the item at @inItem is a duplicate or if an error occurs, the item will
 * not be added to the result set and the caller is responsible to free the
 * item. In this case %FALSE will returned.
 *
 * A typical usage is:
 * 
 *
 * |[<!-- language="C" -->
 *   XfdashboardSearchResultSet *set;
 *   GVariant                   *item;
 *
 *   item=g_variant_new(...);
 *   if(!xfdashboard_search_result_set_add_item(set, item)) g_variant_unref(item);
 * ]|
 *
 * Returns: %TRUE if item was added to result set and %FALSE if item is a
 *   duplicate (more likely) or in case of errors
 */
gboolean xfdashboard_search_result_set_add_item(XfdashboardSearchResultSet *self, GVariant *inItem)
{
	XfdashboardSearchResultSetPrivate		*priv;
	XfdashboardSearchResultSetItemData		*itemData;

	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_RESULT_SET(self), FALSE);
	g_return_val_if_fail(inItem, FALSE);

	priv=self->priv;

	/* Check if item is already in hash table and is a duplicate. If so, stop
	 * further processing and return FALSE.
	 */
	if(g_hash_table_lookup_extended(priv->set, inItem, NULL, (gpointer*)&itemData)) return(FALSE);

	/* Create data for item, add item as key and data for item as value to hash
	 * table of result set and return TRUE to indicate success.
	 */
	itemData=_xfdashboard_search_result_set_item_data_new();
	g_hash_table_insert(priv->set, g_variant_ref_sink(inItem), itemData);

	return(TRUE);
}

/**
 * xfdashboard_search_result_set_has_item:
 * @self: A #XfdashboardSearchResultSet
 * @inItem: The #GVariant to check
 *
 * Returns %TRUE if the item at @inItem exists in the result set at @self and
 * %FALSE if not.
 *
 * Returns: %TRUE if item exists already or %FALSE if not
 */
gboolean xfdashboard_search_result_set_has_item(XfdashboardSearchResultSet *self, GVariant *inItem)
{
	XfdashboardSearchResultSetPrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_RESULT_SET(self), FALSE);
	g_return_val_if_fail(inItem, FALSE);

	priv=self->priv;

	/* Return result of lookup in hash table as result of existence of item in
	 * this result set.
	 */
	return(g_hash_table_lookup_extended(priv->set, inItem, NULL, NULL));
}

/**
 * xfdashboard_search_result_set_get_all:
 * @self: A #XfdashboardSearchResultSet
 *
 * Retrieves the list of all items in the result set at @self.
 *
 * If a sort function is set at @self, then the items in list will be sorted
 * before it is returned.
 *
 * Returns: (element-type GVariant) (transfer full): The list of items of type
 *   #GVariant. The caller is responsible to free the returned list with
 *   g_list_free_full(list, g_variant_unref).
 */
GList* xfdashboard_search_result_set_get_all(XfdashboardSearchResultSet *self)
{
	XfdashboardSearchResultSetPrivate		*priv;
	GHashTableIter							iter;
	GList									*list;
	GVariant								*key;

	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_RESULT_SET(self), NULL);

	priv=self->priv;

	/* Iterate through hash table of this result set, take a reference of
	 * key of this result set's hash table item and add list to result list.
	 */
	list=NULL;
	g_hash_table_iter_init(&iter, priv->set);
	while(g_hash_table_iter_next(&iter, (gpointer*)&key, NULL))
	{
		list=g_list_prepend(list, g_variant_ref(key));
	}

	/* If a sorting function was set then sort result list */
	if(list && priv->sortCallback)
	{
		list=g_list_sort_with_data(list, (GCompareDataFunc)priv->sortCallback, priv->sortUserData);
	}

	/* Return result */
	return(list);
}

/**
 * xfdashboard_search_result_set_intersect:
 * @self: A #XfdashboardSearchResultSet
 * @inOtherSet: A #XfdashboardSearchResultSet
 *
 * Retrieves the list of all items existing in both result sets at @self and
 * @inOtherSet.
 *
 * If a sort function is set at @self, the items in the returned list will be
 * sorted using its sorting function.
 *
 * Returns: (element-type GVariant) (transfer full): The list of items of type
 *   #GVariant. The caller is responsible to free the returned list with
 *   g_list_free_full(list, g_variant_unref).
 */
GList* xfdashboard_search_result_set_intersect(XfdashboardSearchResultSet *self, XfdashboardSearchResultSet *inOtherSet)
{
	XfdashboardSearchResultSetPrivate		*priv;
	GHashTableIter							iter;
	GList									*list;
	GVariant								*key;

	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_RESULT_SET(self), NULL);
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_RESULT_SET(inOtherSet), NULL);

	priv=self->priv;

	/* Iterate through hash table of this result set and lookup its keys
	 * at other result set's hash table. If it exists take a reference of
	 * key of this result set's hash table item and add list to result list.
	 */
	list=NULL;
	g_hash_table_iter_init(&iter, priv->set);
	while(g_hash_table_iter_next(&iter, (gpointer*)&key, NULL))
	{
		/* Lookup key in other result set's hash table */
		if(g_hash_table_lookup_extended(inOtherSet->priv->set, key, NULL, NULL))
		{
			list=g_list_prepend(list, g_variant_ref(key));
		}
	}

	/* If a sorting function was set then sort result list */
	if(list && priv->sortCallback)
	{
		list=g_list_sort_with_data(list, (GCompareDataFunc)priv->sortCallback, priv->sortUserData);
	}

	/* Return result */
	return(list);
}

/**
 * xfdashboard_search_result_set_complement:
 * @self: A #XfdashboardSearchResultSet
 * @inOtherSet: A #XfdashboardSearchResultSet
 *
 * Retrieves the list of all items of result set at @inOtherSet that do not
 * exist in the result set at @self.
 *
 * If a sort function is set at @inOtherSet, the items in the returned list will
 * be sorted using the sorting function of @inOtherSet.
 *
 * Returns: (element-type GVariant) (transfer full): The list of items of type
 *   #GVariant. The caller is responsible to free the returned list with
 *   g_list_free_full(list, g_variant_unref).
 */
GList* xfdashboard_search_result_set_complement(XfdashboardSearchResultSet *self, XfdashboardSearchResultSet *inOtherSet)
{
	XfdashboardSearchResultSetPrivate		*priv;
	GHashTableIter							iter;
	GList									*list;
	GVariant								*key;

	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_RESULT_SET(self), NULL);
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_RESULT_SET(inOtherSet), NULL);

	priv=self->priv;

	/* Iterate through hash table of other result set at inOtherSet and lookup
	 * its keys at this result set's hash table at self. If it does not exists
	 * take a reference of key of the other result set's hash table item and add
	 * it to result list.
	 */
	list=NULL;
	g_hash_table_iter_init(&iter, inOtherSet->priv->set);
	while(g_hash_table_iter_next(&iter, (gpointer*)&key, NULL))
	{
		/* Lookup key in other result set's hash table and in case it does not
		 * exist then add a reference of the key to result.
		 */
		if(!g_hash_table_lookup_extended(priv->set, key, NULL, NULL))
		{
			list=g_list_prepend(list, g_variant_ref(key));
		}
	}

	/* If a sorting function at the other result set is set, sort result list */
	if(list && inOtherSet->priv->sortCallback)
	{
		list=g_list_sort_with_data(list,
									(GCompareDataFunc)inOtherSet->priv->sortCallback,
									inOtherSet->priv->sortUserData);
	}

	/* Return result */
	return(list);
}

/**
 * xfdashboard_search_result_set_set_sort_func:
 * @self: A #XfdashboardSearchResultSet
 * @inSortFunc: (nullable): A sort function callback or %NULL to unset
 * @inUserData: (nullable): User data to pass to sort function
 *
 * Sets the sort function @inSortFunc to be used when sorting items returned by
 * xfdashboard_search_result_set_get_all(), xfdashboard_search_result_set_intersect()
 * or xfdashboard_search_result_set_complement().
 *
 * The sort function is called with @inUserData as additional context for each
 * item pair comparison.
 *
 * Pass %NULL for @inSortFunc to unset any previously set sort function.
 */
void xfdashboard_search_result_set_set_sort_func(XfdashboardSearchResultSet *self,
													XfdashboardSearchResultSetCompareFunc inSortFunc,
													gpointer inUserData)
{
	xfdashboard_search_result_set_set_sort_func_full(self, inSortFunc, inUserData, NULL);
}

/**
 * xfdashboard_search_result_set_set_sort_func_full:
 * @self: A #XfdashboardSearchResultSet
 * @inSortFunc: (nullable): A sort function callback or %NULL to unset
 * @inUserData: (nullable): User data to pass to sort function
 * @inUserDataDestroyFunc: (nullable): The function used to free user data
 *
 * Sets the sort function @inSortFunc to be used when sorting items returned by
 * xfdashboard_search_result_set_get_all(), xfdashboard_search_result_set_intersect()
 * or xfdashboard_search_result_set_complement().
 *
 * The sort function is called with @inUserData as additional context for each
 * item pair comparison.
 *
 * Pass %NULL for @inSortFunc to unset any previously set sort function. When
 * the user data at @inUserData is unset, it will be freed using the provided
 * function at @inUserDataDestroyFunc.
 */
void xfdashboard_search_result_set_set_sort_func_full(XfdashboardSearchResultSet *self,
														XfdashboardSearchResultSetCompareFunc inSortFunc,
														gpointer inUserData,
														GDestroyNotify inUserDataDestroyFunc)
{
	XfdashboardSearchResultSetPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_RESULT_SET(self));

	priv=self->priv;

	/* Release old sort callback data */
	if(priv->sortUserData)
	{
		/* Release old sort user data with destroy function if set previously
		 * and reset destroy function.
		 */
		if(priv->sortUserDataDestroyFunc)
		{
			priv->sortUserDataDestroyFunc(priv->sortUserData);
			priv->sortUserDataDestroyFunc=NULL;
		}

		/* Reset sort user data */
		priv->sortUserData=NULL;
	}
	priv->sortCallback=NULL;

	/* Set sort callback */
	if(inSortFunc)
	{
		priv->sortCallback=inSortFunc;
		priv->sortUserData=inUserData;
		priv->sortUserDataDestroyFunc=inUserDataDestroyFunc;
	}
}
