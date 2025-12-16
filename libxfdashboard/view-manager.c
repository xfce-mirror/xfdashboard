/*
 * view-manager: Single-instance managing views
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
 * SECTION:view-manager
 * @short_description: A manager to manage views
 * @include: libxfdashboard/libxfdashboard.h
 *
 * The view managers manages, keeps and provides a list of registered views. It
 * allows to register a #GType, which must be a subclass of #XfdashboardView,
 * with an ID by xfdashboard_view_manager_register() and to unregister this
 * one by its ID by xfdashboard_view_manager_unregister(). Actors controlling
 * and displaying views can get a list of registered views at this view manager
 * with xfdashboard_view_manager_get_registered() and create an object instance
 * of a requested view by its ID with xfdashboard_view_manager_create_view().
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/view-manager.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/marshal.h>
#include <libxfdashboard/debug.h>


/* Define this class in GObject system */
struct _XfdashboardViewManagerPrivate
{
	/* Instance related */
	GList		*registeredViews;
};

G_DEFINE_TYPE_WITH_PRIVATE(XfdashboardViewManager,
							xfdashboard_view_manager,
							G_TYPE_OBJECT)

/* Signals */
enum
{
	SIGNAL_REGISTERED,
	SIGNAL_UNREGISTERED,

	SIGNAL_LAST
};

static guint XfdashboardViewManagerSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Data entry for registered views */
typedef struct _XfdashboardViewManagerData		XfdashboardViewManagerData;
struct _XfdashboardViewManagerData
{
	gchar		*ID;
	GType		gtype;
};

/* Free an registered view entry */
static void _xfdashboard_view_manager_entry_free(XfdashboardViewManagerData *inData)
{
	g_return_if_fail(inData);

	/* Release allocated resources */
	if(inData->ID) g_free(inData->ID);
	g_free(inData);
}

/* Create an entry for a registered view */
static XfdashboardViewManagerData* _xfdashboard_view_manager_entry_new(const gchar *inID, GType inType)
{
	XfdashboardViewManagerData		*data;

	g_return_val_if_fail(inID && *inID, NULL);

	/* Create new entry */
	data=g_new0(XfdashboardViewManagerData, 1);
	if(!data) return(NULL);

	data->ID=g_strdup(inID);
	data->gtype=inType;

	/* Return newly created entry */
	return(data);
}

/* Find list entry for a registered view by ID */
static GList* _xfdashboard_view_manager_entry_find_list_entry_by_id(XfdashboardViewManager *self,
																	const gchar *inID)
{
	XfdashboardViewManagerPrivate	*priv;
	GList							*iter;
	XfdashboardViewManagerData		*data;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_MANAGER(self), NULL);
	g_return_val_if_fail(inID && *inID, NULL);

	priv=self->priv;

	/* Iterate through list and lookup list entry whose data has requested ID */
	for(iter=priv->registeredViews; iter; iter=g_list_next(iter))
	{
		/* Get data of currently iterated list entry */
		if(!iter->data) continue;
		data=(XfdashboardViewManagerData*)(iter->data);

		/* Check if ID of data matches requested one and return the list entry
		 * if it does.
		 */
		if(g_strcmp0(data->ID, inID)==0) return(iter);
	}

	/* If we get here, we did not find a matching list entry */
	return(NULL);
}

/* Find data entry for a registered view by ID in list */
static XfdashboardViewManagerData* _xfdashboard_view_manager_entry_find_data_by_id(XfdashboardViewManager *self,
																					const gchar *inID)
{
	GList							*iter;
	XfdashboardViewManagerData		*data;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_MANAGER(self), NULL);
	g_return_val_if_fail(inID && *inID, NULL);

	/* Find list entry matching requested ID */
	iter=_xfdashboard_view_manager_entry_find_list_entry_by_id(self, inID);
	if(!iter) return(NULL);

	/* We found a matching list entry, so return its data */
	data=(XfdashboardViewManagerData*)(iter->data);

	/* Return data of matching list entry */
	return(data);
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_view_manager_dispose_unregister_view(gpointer inData, gpointer inUserData)
{
	XfdashboardViewManagerData		*data;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_MANAGER(inUserData));

	data=(XfdashboardViewManagerData*)inData;
	xfdashboard_view_manager_unregister(XFDASHBOARD_VIEW_MANAGER(inUserData), data->ID);
}

static void _xfdashboard_view_manager_dispose(GObject *inObject)
{
	XfdashboardViewManager			*self=XFDASHBOARD_VIEW_MANAGER(inObject);
	XfdashboardViewManagerPrivate	*priv=self->priv;

	/* Release allocated resources */
	if(priv->registeredViews)
	{
		g_list_foreach(priv->registeredViews, _xfdashboard_view_manager_dispose_unregister_view, self);
		g_list_free(priv->registeredViews);
		priv->registeredViews=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_view_manager_parent_class)->dispose(inObject);
}

/* Class initialization
 * Override functions in parent classes and define properties
 * and signals
 */
static void xfdashboard_view_manager_class_init(XfdashboardViewManagerClass *klass)
{
	GObjectClass		*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	gobjectClass->dispose=_xfdashboard_view_manager_dispose;

	/* Define signals */
	/**
	 * XfdashboardViewManager::registered:
	 * @self: The view manager sending this signal
	 * @inID: The ID of view registered
	 * @inTypeID: The #GType ID of view registered
	 *
	 * This signal is emitted whenever a new view was registered at view manager
	 * at @self. The ID is passed at @inID and the #GType at @inTypeID.
	 */
	XfdashboardViewManagerSignals[SIGNAL_REGISTERED]=
		g_signal_new("registered",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardViewManagerClass, registered),
						NULL,
						NULL,
						_xfdashboard_marshal_VOID__STRING_ULONG,
						G_TYPE_NONE,
						2,
						G_TYPE_STRING,
						G_TYPE_GTYPE);

	/**
	 * XfdashboardViewManager::unregistered:
	 * @self: The view manager sending this signal
	 * @inID: The ID of view unregistered
	 * @inTypeID: The #GType ID of view unregistered
	 *
	 * This signal is emitted whenever a view was unregistered at view manager
	 * at @self. The ID is passed at @inID and the #GType at @inTypeID.
	 */
	XfdashboardViewManagerSignals[SIGNAL_UNREGISTERED]=
		g_signal_new("unregistered",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardViewManagerClass, unregistered),
						NULL,
						NULL,
						_xfdashboard_marshal_VOID__STRING_ULONG,
						G_TYPE_NONE,
						2,
						G_TYPE_STRING,
						G_TYPE_GTYPE);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_view_manager_init(XfdashboardViewManager *self)
{
	XfdashboardViewManagerPrivate	*priv;

	priv=self->priv=xfdashboard_view_manager_get_instance_private(self);

	/* Set default values */
	priv->registeredViews=NULL;
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_view_manager_register:
 * @self: A #XfdashboardViewManager
 * @inID: The requested ID to register
 * @inViewType: The #GType of view to register
 *
 * Registers the view type at @inViewType with the requested ID at @inID
 * at view manager at @self. The view type at @inViewType must contain
 * a #Gtype describing a class type derived from #XFDASHBOARD_TYPE_VIEW.
 *
 * Returns: %TRUE if a view type could be registered or %FALSE if not.
 */
gboolean xfdashboard_view_manager_register(XfdashboardViewManager *self, const gchar *inID, GType inViewType)
{
	XfdashboardViewManagerPrivate		*priv;
	XfdashboardViewManagerData			*data;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_MANAGER(self), FALSE);
	g_return_val_if_fail(inID && *inID, FALSE);

	priv=self->priv;

	/* Check if given type is not a XfdashboardView but a derived type from it */
	if(inViewType==XFDASHBOARD_TYPE_VIEW ||
		!g_type_is_a(inViewType, XFDASHBOARD_TYPE_VIEW))
	{
		g_warning("View '%s' of type %s is not a %s and cannot be registered",
					inID,
					g_type_name(inViewType),
					g_type_name(XFDASHBOARD_TYPE_VIEW));
		return(FALSE);
	}

	/* Check if view is registered already */
	data=_xfdashboard_view_manager_entry_find_data_by_id(self, inID);
	if(data)
	{
		g_warning("View '%s' with requested type %s is registered already with type %s",
					inID,
					g_type_name(inViewType),
					g_type_name(data->gtype));
		return(FALSE);
	}

	/* Register view */
	XFDASHBOARD_DEBUG(self, MISC,
						"Registering view '%s' of type %s",
						inID,
						g_type_name(inViewType));

	data=_xfdashboard_view_manager_entry_new(inID, inViewType);
	if(!data)
	{
		g_warning("Failed to register view '%s' of type %s",
					inID,
					g_type_name(inViewType));
		return(FALSE);
	}

	priv->registeredViews=g_list_append(priv->registeredViews, data);
	g_signal_emit(self, XfdashboardViewManagerSignals[SIGNAL_REGISTERED], 0, data->ID, data->gtype);

	/* View was registered successfully, so return TRUE here */
	return(TRUE);
}

/**
 * xfdashboard_view_manager_unregister:
 * @self: A #XfdashboardViewManager
 * @inID: The requested ID to unregister
 *
 * Unregisters the view type with the requested ID at @inID from view manager
 * at @self.
 *
 * Returns: %TRUE if a view type could be unregistered or %FALSE if not.
 */
gboolean xfdashboard_view_manager_unregister(XfdashboardViewManager *self, const gchar *inID)
{
	XfdashboardViewManagerPrivate		*priv;
	GList								*iter;
	XfdashboardViewManagerData			*data;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_MANAGER(self), FALSE);
	g_return_val_if_fail(inID && *inID, FALSE);

	priv=self->priv;

	/* Check if view is registered  */
	iter=_xfdashboard_view_manager_entry_find_list_entry_by_id(self, inID);
	if(!iter)
	{
		g_warning("View '%s' is not registered and cannot be unregistered", inID);
		return(FALSE);
	}

	/* Get data from found list entry */
	data=(XfdashboardViewManagerData*)(iter->data);

	/* Remove from list of registered views and emit signal */
	XFDASHBOARD_DEBUG(self, MISC,
						"Unregistering view '%s' of type %s",
						data->ID,
						g_type_name(data->gtype));

	priv->registeredViews=g_list_remove_link(priv->registeredViews, iter);
	g_signal_emit(self, XfdashboardViewManagerSignals[SIGNAL_UNREGISTERED], 0, data->ID, data->gtype);

	/* Free data entry and list element at iterator */
	_xfdashboard_view_manager_entry_free(data);
	g_list_free(iter);

	/* View was unregistered successfully, so return TRUE here */
	return(TRUE);
}

/**
 * xfdashboard_view_manager_get_registered:
 * @self: A #XfdashboardViewManager
 *
 * Returns a list of all registered view IDs, that means that the list returned
 * contains newly allocated strings, each one representing an ID. The caller is
 * responsible to free this list and each string in the list, e.g. with
 * g_list_free_full(list, g_free)
 *
 * Returns: (element-type gchar*) (transfer full):
 *   A newly created #GList with entries of type string containing an ID
 */
GList* xfdashboard_view_manager_get_registered(XfdashboardViewManager *self)
{
	GList						*copy;
	GList						*iter;
	XfdashboardViewManagerData	*data;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_MANAGER(self), NULL);

	/* Return a copy of all IDs stored in list of registered view types */
	copy=NULL;
	for(iter=self->priv->registeredViews; iter; iter=g_list_next(iter))
	{
		data=(XfdashboardViewManagerData*)(iter->data);

		copy=g_list_prepend(copy, g_strdup(data->ID));
	}

	/* Restore order in copied list to match origin */
	copy=g_list_reverse(copy);

	/* Return copied list of IDs of registered views */
	return(copy);
}

/**
 * xfdashboard_view_manager_has_registered_id:
 * @self: A #XfdashboardViewManager
 * @inID: The requested ID
 *
 * Checks if a view with the requested ID at @inID was registered at view
 * manager at @self.
 *
 * Returns: %TRUE if a view was registered with the requested ID or %FALSE if
 *   not.
 */
gboolean xfdashboard_view_manager_has_registered_id(XfdashboardViewManager *self, const gchar *inID)
{
	GList							*iter;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_MANAGER(self), FALSE);
	g_return_val_if_fail(inID && *inID, FALSE);

	/* Check if view with ID is registered by getting pointer to list element
	 * in list of registered views.
	 */
	iter=_xfdashboard_view_manager_entry_find_list_entry_by_id(self, inID);
	if(iter) return(TRUE);

	/* If we get here, we did not find a view for requested ID */
	return(FALSE);
}

/**
 * xfdashboard_view_manager_create_view:
 * @self: A #XfdashboardViewManager
 * @inID: The ID of registered view to create
 *
 * Creates a new object instance of the #GType the view with the ID at @inID was
 * registered at the view manager at @self.
 *
 * Returns: (transfer full): A newly created view of type #XfdashboardView
 *   or %NULL if creation of view failed
 */
XfdashboardView* xfdashboard_view_manager_create_view(XfdashboardViewManager *self, const gchar *inID)
{
	XfdashboardViewManagerData			*data;
	GObject								*view;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_MANAGER(self), NULL);
	g_return_val_if_fail(inID && *inID, NULL);

	/* Check if view is registered and get its data */
	data=_xfdashboard_view_manager_entry_find_data_by_id(self, inID);
	if(!data)
	{
		g_warning("Cannot create view '%s' because it is not registered", inID);
		return(NULL);
	}

	/* Create view */
	view=g_object_new(data->gtype, "view-id", data->ID, NULL);
	if(!XFDASHBOARD_IS_VIEW(view))
	{
		g_critical("View with ID '%s' created must be of type %s but is %s",
					inID,
					g_type_name(XFDASHBOARD_TYPE_VIEW),
					G_OBJECT_TYPE_NAME(view));

		/* Destroy created object as it is not a view */
		g_object_unref(view);

		/* Return NULL instead */
		return(NULL);
	}

	/* Return newly created view */
	return(XFDASHBOARD_VIEW(view));
}
