/*
 * view-modable: An interface which can be inherited by views to support
 *               selectable view modes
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
 * SECTION:view-modable
 * @short_description: View modes
 * @include: libxfdashboard/libxfdashboard.h
 *
 * TODO:
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/view-modable.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/marshal.h>
#include <libxfdashboard/stylable.h>
#include <libxfdashboard/utils.h>
#include <libxfdashboard/debug.h>


/* Define this interface in GObject system */
typedef struct _XfdashboardViewModablePrivate		XfdashboardViewModablePrivate;
struct _XfdashboardViewModablePrivate
{
	XfdashboardViewModable			*viewModable;
	GList							*viewModes;
	XfdashboardViewMode				*activeViewMode;
};

G_DEFINE_INTERFACE(XfdashboardViewModable,
					xfdashboard_view_modable,
					G_TYPE_OBJECT)

/* Signals */
enum
{
	/* Signals */
	SIGNAL_VIEW_MODE_ADDED,
	SIGNAL_VIEW_MODE_REMOVED,
	SIGNAL_VIEW_MODE_ACTIVATED,
	SIGNAL_VIEW_MODE_DEACTIVATED,
	SIGNAL_VIEW_MODE_CHANGED,

	ACTION_VIEW_ACTIVATE,

	SIGNAL_LAST
};

static guint XfdashboardViewModableSignals[SIGNAL_LAST]={ 0, };


/* Define this boxed type in GObject system */
struct _XfdashboardViewMode
{
	gint							refCount;
	gchar							*id;
	gchar							*name;
	XfdashboardImageInfo			*icon;
	XfdashboardViewModeVfuncs		vfuncs;
	gpointer						userData;
	GDestroyNotify					userDataDestroyCallback;
};

G_DEFINE_BOXED_TYPE(XfdashboardViewMode,
					xfdashboard_view_mode,
					xfdashboard_view_mode_ref,
					xfdashboard_view_mode_unref);


/* IMPLEMENTATION: Private variables and methods (XfdashboardViewModable) */

/* Quark declarations */
#define XFDASHBOARD_VIEW_MODABLE_PRIVATE_QUARK		(_xfdashboard_view_modable_private_ref_quark())

static GQuark _xfdashboard_view_modable_private_ref_quark(void)
{
	return(g_quark_from_static_string("xfdashboard-view-modable-private-quark"));
}

/* Destroy private data of view modable object */
static void _xfdashboard_view_modable_destroy_private(XfdashboardViewModablePrivate *inData)
{
	/* Do nothing if no private data was passed */
	if(!inData) return;

	/* Free data in private data */
	if(inData->viewModes)
	{
		g_list_free_full(inData->viewModes, (GDestroyNotify)xfdashboard_view_mode_unref);
		inData->viewModes=NULL;
	}

	/* Free private data structure */
	g_slice_free(XfdashboardViewModablePrivate, inData);
}

/* Get private data of view modable object */
static XfdashboardViewModablePrivate* _xfdashboard_view_modable_get_private(XfdashboardViewModable *self)
{
	XfdashboardViewModablePrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_MODABLE(self), NULL);

	/* Get private data of view modable object */
	priv=g_object_get_qdata(G_OBJECT(self), XFDASHBOARD_VIEW_MODABLE_PRIVATE_QUARK);

	/* Create private data if none was set at object yet */
	if(!priv)
	{
		/* Create and initialize private data structure */
		priv=g_slice_new0(XfdashboardViewModablePrivate);
		priv->viewModable=self;

		/* Store created private data structute at object */
		g_object_set_qdata_full(G_OBJECT(self),
								XFDASHBOARD_VIEW_MODABLE_PRIVATE_QUARK,
								priv,
								(GDestroyNotify)_xfdashboard_view_modable_destroy_private);
	}

	/* Return private data of stylable object */
	return(priv);
}

/* Default implementation of virtual action signal handler "view-activate" */
static gboolean _xfdashboard_view_modable_real_view_mode_activate(XfdashboardViewModable *self,
																	XfdashboardFocusable *inSource,
																	const gchar *inAction,
																	const gchar *inDetail)
{
	XfdashboardViewMode				*viewMode;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_MODABLE(self), GDK_EVENT_PROPAGATE);
	g_return_val_if_fail(inDetail && *inDetail, GDK_EVENT_PROPAGATE);

	/* Lookup view mode by ID taken from details */
	viewMode=xfdashboard_view_modable_get_view_mode_by_id(self, inDetail);
	if(!viewMode)
	{
		g_warning("The object %s has no view mode with ID '%s' to switch to",
					G_OBJECT_TYPE_NAME(self),
					inDetail);

		/* We have handled this action even it the view could not be switched */
		return(GDK_EVENT_STOP);
	}

	/* Switch to view mode */
	xfdashboard_view_modable_set_active_view_mode(self, viewMode);

	/* We have handled this action successfully */
	return(GDK_EVENT_STOP);
}


/* IMPLEMENTATION: GObject (XfdashboardViewMode) */

/* Interface initialization
 * Set up default functions
 */
void xfdashboard_view_modable_default_init(XfdashboardViewModableInterface *iface)
{
	static gboolean		initialized=FALSE;
	GParamSpec			*property;

	/* The following virtual functions should be overriden if default
	 * implementation does not fit.
	 */
	iface->view_mode_activate=_xfdashboard_view_modable_real_view_mode_activate;

	/* Define properties, signals and actions */
	if(!initialized)
	{
		/* Define properties */
		/**
		 * XfdashboardViewModable:active-view-mode:
		 *
		 * The current active view mode of type #XfdashnoardViewMode at the
		 * view implementing this interface #XfdashboardViewModable.
		 */
		property=
			g_param_spec_boxed("active-view-mode",
								"Active view mode",
								"The current active view mode in view",
								XFDASHBOARD_TYPE_VIEW_MODE,
								G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);
		g_object_interface_install_property(iface, property);

		/* Define signals */
		/**
		 * XfdashboardViewModable::view-mode-added:
		 * @self: A #XfdashboardViewModable
		 * @inViewMode: The #XfdashnoardViewMode added
		 *
		 * The ::view-mode-added signal is emitted when a new view mode was
		 * was added to view at @self. The view mode added is provided at
		 * @inViewMode.
		 */
		XfdashboardViewModableSignals[SIGNAL_VIEW_MODE_ADDED]=
			g_signal_new("view-mode-added",
							G_TYPE_FROM_INTERFACE(iface),
							G_SIGNAL_RUN_LAST,
							G_STRUCT_OFFSET(XfdashboardViewModableInterface, view_mode_added),
							NULL,
							NULL,
							g_cclosure_marshal_VOID__OBJECT,
							G_TYPE_NONE,
							1,
							XFDASHBOARD_TYPE_VIEW_MODE);

		/**
		 * XfdashboardViewModable::view-mode-removed:
		 * @self: A #XfdashboardViewModable
		 * @inViewMode: The #XfdashnoardViewMode removed
		 *
		 * The ::view-mode-removed signal is emitted when a view mode was
		 * removed to view at @self. The view mode removed is provided at
		 * @inViewMode.
		 */
		XfdashboardViewModableSignals[SIGNAL_VIEW_MODE_REMOVED]=
			g_signal_new("view-mode-removed",
							G_TYPE_FROM_INTERFACE(iface),
							G_SIGNAL_RUN_LAST,
							G_STRUCT_OFFSET(XfdashboardViewModableInterface, view_mode_removed),
							NULL,
							NULL,
							g_cclosure_marshal_VOID__OBJECT,
							G_TYPE_NONE,
							1,
							XFDASHBOARD_TYPE_VIEW_MODE);

		/**
		 * XfdashboardViewModable::view-mode-activated:
		 * @self: A #XfdashboardViewModable
		 * @inViewMode: The #XfdashnoardViewMode activated
		 *
		 * The ::view-mode-activated signal is emitted when the a view mode was
		 * activated and is the new active view mode at view at @self. The
		 * activated view mode is provided at @inViewMode.
		 */
		XfdashboardViewModableSignals[SIGNAL_VIEW_MODE_ACTIVATED]=
			g_signal_new("view-mode-activated",
							G_TYPE_FROM_INTERFACE(iface),
							G_SIGNAL_RUN_LAST,
							G_STRUCT_OFFSET(XfdashboardViewModableInterface, view_mode_activated),
							NULL,
							NULL,
							g_cclosure_marshal_VOID__OBJECT,
							G_TYPE_NONE,
							1,
							XFDASHBOARD_TYPE_VIEW_MODE);

		/**
		 * XfdashboardViewModable::view-mode-deactivated:
		 * @self: A #XfdashboardViewModable
		 * @inViewMode: The #XfdashnoardViewMode deactivated
		 *
		 * The ::view-mode-deactivated signal is emitted when the a view mode
		 * was deactivated and is not the new active view mode at view at @self
		 * anymore. The deactivated view mode is provided at @inViewMode.
		 */
		XfdashboardViewModableSignals[SIGNAL_VIEW_MODE_DEACTIVATED]=
			g_signal_new("view-mode-deactivated",
							G_TYPE_FROM_INTERFACE(iface),
							G_SIGNAL_RUN_LAST,
							G_STRUCT_OFFSET(XfdashboardViewModableInterface, view_mode_deactivated),
							NULL,
							NULL,
							g_cclosure_marshal_VOID__OBJECT,
							G_TYPE_NONE,
							1,
							XFDASHBOARD_TYPE_VIEW_MODE);

		/**
		 * XfdashboardViewModable::view-mode-changed:
		 * @self: A #XfdashboardViewModable
		 * @inOldViewMode: The #XfdashnoardViewMode deactivated
		 *
		 * The ::view-mode-deactivated signal is emitted when the active view
		 * mode has changed at view at @self. The previous active view mode
		 * which is deactivated now is provided at @inOldViewMode and the new
		 * one can be retrieved from property or by calling
		 * xfdashboard_view_modable_get_active_view_mode().
		 */
		XfdashboardViewModableSignals[SIGNAL_VIEW_MODE_CHANGED]=
			g_signal_new("view-mode-changed",
							G_TYPE_FROM_INTERFACE(iface),
							G_SIGNAL_RUN_LAST,
							G_STRUCT_OFFSET(XfdashboardViewModableInterface, view_mode_changed),
							NULL,
							NULL,
							g_cclosure_marshal_VOID__OBJECT,
							G_TYPE_NONE,
							1,
							XFDASHBOARD_TYPE_VIEW_MODE);

		/* Define actions */
		/**
		 * XfdashboardViewModable::view-mode-activates:
		 * @self: A #XfdashboardViewModable
		 * @inFocusable: The source #XfdashboardFocusable which send this signal
		 * @inAction: A string containing the action (that is this signal name)
		 * @inDetail: A comma-separated list of classes to add
		 *
		 * The ::view-mode-activates signal is an action and when emitted it
		 * causes the view at @self implementing the #XfdashboardViewModable
		 * interface to switch the current active view mode to view mode whose
		 * ID matches the string at @inDetail.
		 *
		 * Note: This action can be used at key bindings.
		 */
		XfdashboardViewModableSignals[ACTION_VIEW_ACTIVATE]=
			g_signal_new("view-mode-activate",
							G_TYPE_FROM_INTERFACE(iface),
							G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION | G_SIGNAL_DETAILED,
							G_STRUCT_OFFSET(XfdashboardViewModableInterface, view_mode_activate),
							g_signal_accumulator_true_handled,
							NULL,
							_xfdashboard_marshal_BOOLEAN__OBJECT_STRING_STRING,
							G_TYPE_BOOLEAN,
							3,
							XFDASHBOARD_TYPE_FOCUSABLE,
							G_TYPE_STRING,
							G_TYPE_STRING);

		/* Set flag that base initialization was done for this interface */
		initialized=TRUE;
	}
}


/* IMPLEMENTATION: Public API (XfdashboardViewMode) */

/**
 * xfdashboard_view_modable_get_view_modes:
 * @self: A #XfdashboardViewModable
 *
 * Retrieves the list of all registered view modes at @self.
 *
 * Returns: (element-type XfdashboardViewMode) (transfer none): The list of
 *   #XfdashboardViewMode. The list should not be modified nor freed, as it is
 *   owned by Xfdashboard.
 */
GList* xfdashboard_view_modable_get_view_modes(XfdashboardViewModable *self)
{
	XfdashboardViewModablePrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_MODABLE(self), NULL);

	priv=_xfdashboard_view_modable_get_private(self);

	/* Return list of view modes */
	return(priv->viewModes);
}

/**
 * xfdashboard_view_modable_get_view_mode_by_id:
 * @self: A #XfdashboardViewModable
 * @inID: The ID of view mode to lookup
 *
 * Returns the view mode matching the ID at @inID of  all registered view modes
 * at @self.
 *
 * Returns: (transfer none): The matching #XfdashboardViewMode if found or
 *   %NULL if not found.
 */
XfdashboardViewMode* xfdashboard_view_modable_get_view_mode_by_id(XfdashboardViewModable *self,
																	const gchar *inID)
{
	XfdashboardViewModablePrivate		*priv;
	GList								*iter;
	XfdashboardViewMode					*viewMode;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_MODABLE(self), NULL);
	g_return_val_if_fail(inID && *inID, NULL);

	priv=_xfdashboard_view_modable_get_private(self);

	/* Iterate through list of view modes and return the view mode matching the
	 * requested ID.
	 */
	for(iter=priv->viewModes; iter; iter=g_list_next(iter))
	{
		/* Get currently iterated view mode */
		viewMode=(XfdashboardViewMode*)iter->data;

		/* If currently iterated view mode has the same ID as the requested ID,
		 * return it.
		 */
		if(viewMode && g_strcmp0(viewMode->id, inID)==0) return(viewMode);
	}

	/* If we get here, we could not find a matching view mode, so return NULL */
	return(NULL);
}

/**
 * xfdashboard_view_modable_add_view_mode:
 * @self: A #XfdashboardViewModable
 * @inID: The ID of new view mode
 * @inName: The naem of new view mode
 * @inIcon: (nullable): A #XfdashboardImageInfo used for new view mode's icon
 * @inVfuncs: Virtual function to managed the new view mode
 * @inUserData: (nullable): An optional pointer to user data for new view mode
 * @inUserDataDestroyCallback: (nullable): An optional callback function to
 *   destroy user data when view mode is removed
 *
 * Creates a view mode with provided ID from @inID, the name from @inName,
 * optionally an icon from @inIcon and the virtual functions to manage the view
 * mode from @inVfuncs. It is also possible to set custom user-data as provided
 * at @inUserData with a custom destroy callback function at
 * @inUserDataDestroyCallback which is called when the view mode is removed.
 *
 * This newly created view mode is added to @self and the signal
 * ::view-mode-added is emitted.
 *
 * Returns: (transfer none): The #XfdashboardViewMode for new view mode added
 *   or %NULL if no new view mode could be added.
 */
XfdashboardViewMode* xfdashboard_view_modable_add_view_mode(XfdashboardViewModable *self,
															const gchar *inID,
															const gchar *inName,
															XfdashboardImageInfo *inIcon,
															XfdashboardViewModeVfuncs *inVfuncs,
															gpointer inUserData,
															GDestroyNotify inUserDataDestroyCallback)
{
	XfdashboardViewModablePrivate		*priv;
	XfdashboardViewMode					*viewMode;
	gboolean							isFirstViewMode;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_MODABLE(self), NULL);
	g_return_val_if_fail(inID && *inID, NULL);
	g_return_val_if_fail(inName && *inName, NULL);
	g_return_val_if_fail(inVfuncs, NULL);

	priv=_xfdashboard_view_modable_get_private(self);
	isFirstViewMode=FALSE;

	/* Check for valid ID */
	if(!xfdashboard_is_valid_id(inID))
	{
		g_critical("Cannot add view mode with invalid ID '%s' to object %s",
					inID,
					G_OBJECT_TYPE_NAME(self));
		return(NULL);
	}

	/* Check that no other view mode with this ID exists already */
	if(xfdashboard_view_modable_get_view_mode_by_id(self, inID))
	{
		g_warning("The object %s contains already a view mode with ID '%s'",
					G_OBJECT_TYPE_NAME(self),
					inID);
		return(NULL);
	}

	/* Create view mode */
	viewMode=g_new0(XfdashboardViewMode, 1);

	viewMode->refCount=1;
	viewMode->id=g_strdup(inID);
	viewMode->name=g_strdup(inName);
	if(inIcon) viewMode->icon=xfdashboard_image_info_ref(inIcon);
	viewMode->vfuncs=*inVfuncs;
	viewMode->userData=inUserData;
	viewMode->userDataDestroyCallback=inUserDataDestroyCallback;

	/* Add view mode to list of registered view modes amd determine if it is
	 * the first view mode added because then we need to activate it.
	 */
	if(!priv->viewModes) isFirstViewMode=TRUE;
	priv->viewModes=g_list_append(priv->viewModes, viewMode);

	/* Emit 'view-mode-added' signal to notify objects about new view mode */
	g_signal_emit(self, XfdashboardViewModableSignals[SIGNAL_VIEW_MODE_ADDED], 0, viewMode);
	XFDASHBOARD_DEBUG(self, ACTOR,
						"Added view mode with ID '%s' and name '%s' at view %s",
						xfdashboard_view_mode_get_id(viewMode),
						xfdashboard_view_mode_get_name(viewMode),
						G_OBJECT_TYPE_NAME(self));

	/* If this is the first view mode added, activate it */
	if(isFirstViewMode)
	{
		XFDASHBOARD_DEBUG(self, ACTOR,
							"Activating view mode with ID '%s' and name '%s' at view %s because it is the first one added",
							xfdashboard_view_mode_get_id(viewMode),
							xfdashboard_view_mode_get_name(viewMode),
							G_OBJECT_TYPE_NAME(self));
		xfdashboard_view_modable_set_active_view_mode(self, viewMode);
	}

	/* Return created view mode */
	return(viewMode);
}

/**
 * xfdashboard_view_modable_remove_view_mode:
 * @self: A #XfdashboardViewModable
 * @inViewMode: The #XfdashboardViewMode to remove
 *
 * Removes the the view mode at @inViewMode from @self. The signal
 * ::view-mode-removed will be emitted if the view mode could be removed.
 */
void xfdashboard_view_modable_remove_view_mode(XfdashboardViewModable *self,
												XfdashboardViewMode *inViewMode)
{
	XfdashboardViewModablePrivate		*priv;
	GList								*iter;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_MODABLE(self));
	g_return_if_fail(inViewMode);

	priv=_xfdashboard_view_modable_get_private(self);

	/* Find requested view mode entry in registered view modes */
	iter=g_list_find(priv->viewModes, inViewMode);
	if(!iter)
	{
		g_warning("The object %s has no view mode with ID '%s' and name '%s'",
					G_OBJECT_TYPE_NAME(self),
					xfdashboard_view_mode_get_id(inViewMode),
					xfdashboard_view_mode_get_name(inViewMode));
		return;
	}

	/* If the view mode going to be removed is the active one, choose another
	 * view mode and activate it before.
	 */
	if(priv->activeViewMode==inViewMode)
	{
		GList							*newViewModeIter;
		XfdashboardViewMode				*newViewMode;

		/* Check if a view mode follows the one to delete in list but if no
		 * view mode is available, try the view mode before the one to delete.
		 */
		newViewModeIter=g_list_next(iter);
		if(!newViewModeIter) newViewModeIter=g_list_previous(iter);

		newViewMode=NULL;
		if(newViewModeIter) newViewMode=(XfdashboardViewMode*)newViewModeIter->data;

		/* Activate new view mode */
		XFDASHBOARD_DEBUG(self, ACTOR,
							"Setting active view mode from ID '%s' and name '%s' to ID '%s' and name '%s' at view %s as the active one will be removed",
							xfdashboard_view_mode_get_id(inViewMode),
							xfdashboard_view_mode_get_name(inViewMode),
							xfdashboard_view_mode_get_id(newViewMode),
							xfdashboard_view_mode_get_name(newViewMode),
							G_OBJECT_TYPE_NAME(self));
		xfdashboard_view_modable_set_active_view_mode(self, newViewMode);
	}

	/* Delete the link in this list (but not the view mode) */
	priv->viewModes=g_list_delete_link(priv->viewModes, iter);

	/* Emit 'view-mode-removed' signal to notify objects about removed view mode
	 * before destroying the view mode entry.
	 */
	g_signal_emit(self, XfdashboardViewModableSignals[SIGNAL_VIEW_MODE_REMOVED], 0, inViewMode);
	XFDASHBOARD_DEBUG(self, ACTOR,
						"Removed view mode with ID '%s' and name '%s' at view %s",
						xfdashboard_view_mode_get_id(inViewMode),
						xfdashboard_view_mode_get_name(inViewMode),
						G_OBJECT_TYPE_NAME(self));

	/* Now release the view mode entry */
	xfdashboard_view_mode_unref(inViewMode);
}

/**
 * xfdashboard_view_modable_get_active_view_mode:
 * @self: A #XfdashboardViewModable
 *
 * Determine the currently active view mode at view at @self.
 *
 * Returns: (transfer none): The currently active view of type
 *   #XfdashboardViewMode or %NULL if no view mode is active
 */
XfdashboardViewMode* xfdashboard_view_modable_get_active_view_mode(XfdashboardViewModable *self)
{
	XfdashboardViewModablePrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_MODABLE(self), NULL);

	priv=_xfdashboard_view_modable_get_private(self);

	/* Return active view mode */
	return(priv->activeViewMode);
}

/**
 * xfdashboard_view_modable_set_active_view_mode:
 * @self: A #XfdashboardViewModable
 * @inViewMode: (nullable): The #XfdashboardViewMode to activate or %NULL
 *
 * Activates the view mode at @inViewMode at view at @self and emits the
 * ::view-mode-activated signal if view mode was changed. If @inViewMode is
 * %NULL, the current view mode is deactivated but no new view mode is
 * activated.
 */
void xfdashboard_view_modable_set_active_view_mode(XfdashboardViewModable *self,
													XfdashboardViewMode *inViewMode)
{
	XfdashboardViewModablePrivate		*priv;
	GList								*iter;
	XfdashboardViewMode					*oldViewMode;
	gchar								*cssClassName;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_MODABLE(self));

	priv=_xfdashboard_view_modable_get_private(self);
	oldViewMode=NULL;

	/* Check if provided view mode exists in list of registered view modes,
	 * if any view mode was provided.
	 */
	if(inViewMode)
	{
		iter=g_list_find(priv->viewModes, inViewMode);
		if(!iter)
		{
			g_warning("The object %s cannot activate view mode with ID '%s' and name '%s' as it does not exist",
						G_OBJECT_TYPE_NAME(self),
						xfdashboard_view_mode_get_id(inViewMode),
						xfdashboard_view_mode_get_name(inViewMode));
			return;
		}
	}

	/* If current and new view mode are the same, do nothing */
	if(priv->activeViewMode==inViewMode) return;

	/* Deactivate current view mode if any is active */
	if(priv->activeViewMode && priv->activeViewMode->vfuncs.deactivate)
	{
		XFDASHBOARD_DEBUG(self, ACTOR,
							"Deactivating view mode with ID '%s' and name '%s' at view %s",
							xfdashboard_view_mode_get_id(inViewMode),
							xfdashboard_view_mode_get_name(inViewMode),
							G_OBJECT_TYPE_NAME(self));

		/* Remember the current view mode as the old one deactivated and take
		 * an extra reference to keep it alive.
		 */
		oldViewMode=xfdashboard_view_mode_ref(priv->activeViewMode);

		/* Call deactivate virtual function of currenty active view mode */
		(priv->activeViewMode->vfuncs.deactivate)(self, priv->activeViewMode);

		/* Remove view mode CSS class from view */
		if(XFDASHBOARD_IS_STYLABLE(self))
		{
			cssClassName=g_strdup_printf("view-mode-%s", oldViewMode->id);
			xfdashboard_stylable_remove_class(XFDASHBOARD_STYLABLE(self), cssClassName);
			g_free(cssClassName);
		}

		/* Reset active view mode */
		xfdashboard_view_mode_unref(priv->activeViewMode);
		priv->activeViewMode=NULL;

		/* Emit 'view-mode-activated' signal to notify objects about the new
		 * active view mode.
		 */
		g_signal_emit(self, XfdashboardViewModableSignals[SIGNAL_VIEW_MODE_DEACTIVATED], 0, oldViewMode);
	}

	/* Activate the new active view mode, if any was provided */
	if(inViewMode)
	{
		XFDASHBOARD_DEBUG(self, ACTOR,
							"Activating view mode with ID '%s' and name '%s' at view %s",
							xfdashboard_view_mode_get_id(inViewMode),
							xfdashboard_view_mode_get_name(inViewMode),
							G_OBJECT_TYPE_NAME(self));

		/* Set active view mode */
		priv->activeViewMode=xfdashboard_view_mode_ref(inViewMode);

		/* Add view mode CSS class to view */
		if(XFDASHBOARD_IS_STYLABLE(self))
		{
			cssClassName=g_strdup_printf("view-mode-%s", priv->activeViewMode->id);
			xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(self), cssClassName);
			g_free(cssClassName);
		}

		/* Call activate virtual function of new active view mode */
		if(priv->activeViewMode->vfuncs.activate)
		{
			(priv->activeViewMode->vfuncs.activate)(self, inViewMode);
		}

		/* Emit 'view-mode-activated' signal to notify objects about the new
		 * active view mode.
		 */
		g_signal_emit(self, XfdashboardViewModableSignals[SIGNAL_VIEW_MODE_ACTIVATED], 0, inViewMode);
	}

	/* Emit 'view-mode-changed' signal to notify objects about the changed
	 * active view mode.
	 */
	g_signal_emit(self, XfdashboardViewModableSignals[SIGNAL_VIEW_MODE_CHANGED], 0, oldViewMode);

	/* If we got an old view mode, release the extra reference we took */
	if(oldViewMode) xfdashboard_view_mode_unref(oldViewMode);
}

/**
 * xfdashboard_view_modable_find_child:
 * @self: A #XfdashboardViewModable
 * @inChild: The #GtkWidget to begin the search
 * @inDirection: The target direction of type #XfdashboardSelectionTarget
 *
 * Determine the #GtkWidget which would be the next child widget depending on
 * the target direction at @inDirection beginning at the provided widget at
 * @inChild at view at @self using the current active view mode.
 *
 * It returns %NULL if no widget could be found for direction and provided
 * starting widget.
 *
 * Returns: (transfer none): The #GtkWidget found or %NULL if no widget was
 *   found
 */
GtkWidget* xfdashboard_view_modable_find_child(XfdashboardViewModable *self,
												GtkWidget *inChild,
												XfdashboardSelectionTarget inDirection)
{
	XfdashboardViewModablePrivate		*priv;
	GtkWidget							*child;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_MODABLE(self), NULL);
	g_return_val_if_fail(GTK_IS_WIDGET(inChild), NULL);
	g_return_val_if_fail(inDirection>=0 && inDirection<=XFDASHBOARD_SELECTION_TARGET_NEXT, NULL);

	priv=_xfdashboard_view_modable_get_private(self);
	child=NULL;

	/* Call virtual find function of current active view mode */
	if(priv->activeViewMode && priv->activeViewMode->vfuncs.find_child)
	{
		/* Call find virtual function of currenty active view mode */
		child=(priv->activeViewMode->vfuncs.find_child)(self, priv->activeViewMode, inChild, inDirection);
	}

	/* Return the found child widget */
	return(child);
}

/**
 * xfdashboard_view_modable_init_vfuncs:
 * @ioVfuncs: Virtual function table for a view mode to initialize
 *
 * Initializes the provided virtual function table for use with a view mode at
 * @ioVfuncs.
 */
void xfdashboard_view_modable_init_vfuncs(XfdashboardViewModeVfuncs *ioVfuncs)
{
	g_return_if_fail(ioVfuncs);

	/* Clear virtual functions table */
	memset(ioVfuncs, 0, sizeof(XfdashboardViewModeVfuncs));
}

/**
 * xfdashboard_view_modable_layout_changed:
 * @self: A #XfdashboardViewModable
 *
 * Tells the active view mode at view at @self to update its layout.
 */
void xfdashboard_view_modable_layout_changed(XfdashboardViewModable *self)
{
	XfdashboardViewModablePrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_MODABLE(self));

	priv=_xfdashboard_view_modable_get_private(self);

	/* Call virtual layout-changed function of current active view mode */
	if(priv->activeViewMode && priv->activeViewMode->vfuncs.layout_changed)
	{
		(priv->activeViewMode->vfuncs.layout_changed)(self, priv->activeViewMode);
	}
}

/**
 * xfdashboard_view_modable_prepare_child:
 * @self: A #XfdashboardViewModable
 * @inChild: A #GtkWidget
 * @inHint: A pointer containing a hint for prepare or %NULL
 *
 * Tells the active view mode at view at @self to prepare the child widget at
 * @inChild. The caller of this function may provide a hint @inHint whose value
 * is caller dependent or %NULL if no hint was provided.
 */
void xfdashboard_view_modable_prepare_child(XfdashboardViewModable *self,
											GtkWidget *inChild,
											gpointer inHint)
{
	XfdashboardViewModablePrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_MODABLE(self));
	g_return_if_fail(GTK_IS_WIDGET(inChild));

	priv=_xfdashboard_view_modable_get_private(self);

	/* Call virtual prepare-child function of current active view mode */
	if(priv->activeViewMode && priv->activeViewMode->vfuncs.prepare_child)
	{
		(priv->activeViewMode->vfuncs.prepare_child)(self, priv->activeViewMode, inChild, inHint);
	}
}


/* IMPLEMENTATION: Public API (XfdashboardViewMode) */

/**
 * xfdashboard_view_mode_ref:
 * @self: A #XfdashboardViewMode
 *
 * Increments the reference count on @self.
 *
 * Returns: (transfer full): The #XfdashboardViewMode referenced.
 */
XfdashboardViewMode* xfdashboard_view_mode_ref(XfdashboardViewMode *self)
{
	/* Increase reference counter */
	self->refCount++;

	/* Return the boxed type with increased reference counter */
	return(self);
}

/**
 * xfdashboard_view_mode_unref:
 * @self: A #XfdashboardViewMode
 *
 * Decrements the reference count on @self and frees the memory allocated by
 * @self if reference counter reaches zero.
 */
void xfdashboard_view_mode_unref(XfdashboardViewMode *self)
{
	g_return_if_fail(self);

	/* Decrease reference counter */
	self->refCount--;

	/* Return here and do not free memory and allocated resources if reference
	 * counter is above zero.
	 */
	if(self->refCount>0) return;

	/* Release memory of boxed type and its allocated resources */
	if(self->userData)
	{
		if(self->userDataDestroyCallback) (self->userDataDestroyCallback)(self->userData);
	}
	if(self->icon) xfdashboard_image_info_unref(self->icon);
	if(self->name) g_free(self->name);
	if(self->id) g_free(self->id);

	g_free(self);
}

/**
 * xfdashboard_view_mode_compare:
 * @inLeft: A #XfdashboardViewMode
 * @inRight: A #XfdashboardViewMode
 *
 * Compares the view modes at @inLeft and @inRight and returns 0 if both are
 * equal. If both do not match, a negative value will be returned if @inLeft is
 * the "smaller" one and a positibe value if @inRight is the "smaller" one.
 *
 * Returns: 0 if both view modes are equal, a negative value if @inLeft is
 *   "smaller" and a positive value if @inRight is smaller.
 */
gint xfdashboard_view_mode_compare(const XfdashboardViewMode *inLeft, const XfdashboardViewMode *inRight)
{
	gint								result;

	/* Check if viww modes are provided */
	if(!inLeft)
	{
		return(!inRight ? 0 : -1);
	}

	if(!inRight) return(1);

	/* Check if both view modes have same ID */
	result=g_strcmp0(inLeft->id, inRight->id);
	if(result!=0) return(result);

	/* Check if both view modes have same name */
	result=g_strcmp0(inLeft->name, inRight->name);
	if(result!=0) return(result);

	/* Check if both view modes have same image info */
	result=xfdashboard_image_info_compare(inLeft->icon, inRight->icon);
	if(result!=0) return(result);

	// TODO: Check vfuncs

	/* If we get here, both view modes are equal, so return 0 */
	return(0);
}

/**
 * xfdashboard_view_mode_equal:
 * @inLeft: A #XfdashboardViewMode
 * @inRight: A #XfdashboardViewMode
 *
 * Compares the view modes at @inLeft and @inRight and returns %TRUE if both are
 * equal. If both do not match, %FALSE will be returned.
 *
 * Returns: %TRUE if both view modes are equal, otherwise %FALSE.
 */
gboolean xfdashboard_view_mode_equal(const XfdashboardViewMode *inLeft, const XfdashboardViewMode *inRight)
{
	return(xfdashboard_view_mode_compare(inLeft, inRight)==0 ? TRUE : FALSE);
}

/**
 * xfdashboard_view_mode_get_id:
 * @self: A #XfdashboardViewMode
 *
 * Gets the ID of view mode at @self.
 *
 * Returns: (transfer none) The ID of view mode
 */
const gchar* xfdashboard_view_mode_get_id(const XfdashboardViewMode *self)
{
	g_return_val_if_fail(self, NULL);

	return(self->id);
}

/**
 * xfdashboard_view_mode_get_name:
 * @self: A #XfdashboardViewMode
 *
 * Gets the name of view mode at @self.
 *
 * Returns: (transfer none) The name of view mode
 */
const gchar* xfdashboard_view_mode_get_name(const XfdashboardViewMode *self)
{
	g_return_val_if_fail(self, NULL);

	return(self->name);
}

/**
 * xfdashboard_view_mode_get_icon:
 * @self: A #XfdashboardViewMode
 *
 * Gets image info of view mode's icon at @self.
 *
 * Returns: The image info of type #XfdashboardImageInfo of view mode's icon
 */
XfdashboardImageInfo* xfdashboard_view_mode_get_icon(const XfdashboardViewMode *self)
{
	g_return_val_if_fail(self, NULL);

	return(self->icon);
}


/* IMPLEMENTATION: Private variables and methods (XfdashboardParamSpecViewMode) */

struct _XfdashboardParamSpecViewMode
{
	/*< private >*/
	GParamSpec						parent_instance;

	/*< public >*/
	XfdashboardViewMode				*defaultValue;
};

/* Initialize param spec for XfdashboardViewMode */
static void _xfdashboard_param_spec_view_mode_init(GParamSpec *inParamSpec)
{
	XfdashboardParamSpecViewMode	*spec=XFDASHBOARD_PARAM_SPEC_VIEW_MODE(inParamSpec);

	spec->defaultValue=NULL;
}

/* Finalize param spec for XfdashboardViewMode */
static void _xfdashboard_param_spec_view_mode_finalize(GParamSpec *inParamSpec)
{
	XfdashboardParamSpecViewMode	*spec=XFDASHBOARD_PARAM_SPEC_VIEW_MODE(inParamSpec);

	xfdashboard_view_mode_unref(spec->defaultValue);
}

/* Set default value of param spec for XfdashboardViewMode at GValue */
static void _xfdashboard_param_spec_view_mode_set_default(GParamSpec *inParamSpec,
															GValue *outValue)
{
	XfdashboardParamSpecViewMode	*spec=XFDASHBOARD_PARAM_SPEC_VIEW_MODE(inParamSpec);

	xfdashboard_value_set_view_mode(outValue, spec->defaultValue);
}

/* Compare value of two param specs for XfdashboardViewMode */
static gint _xfdashboard_param_spec_view_mode_compare(GParamSpec *inParamSpec,
														const GValue *inLeft,
														const GValue *inRight)
{
	const XfdashboardViewMode		*left=g_value_get_boxed(inLeft);
	const XfdashboardViewMode		*right=g_value_get_boxed(inRight);

	return(xfdashboard_view_mode_compare(left, right));
}


/* IMPLEMENTATION: Public API (XfdashboardParamSpecViewMode) */

/**
 * xfdashboard_param_spec_view_mode_get_type: (skip)
 *
 * Registers #XfdashboardParamSpecViewMode to param spec type system.
 */
GType xfdashboard_param_spec_view_mode_get_type(void)
{
	static GType					type=0;

	if(G_UNLIKELY(type==0))
	{
		const GParamSpecTypeInfo	typeInfo=
			{
				sizeof(XfdashboardParamSpecViewMode),
				16,
				_xfdashboard_param_spec_view_mode_init,
				XFDASHBOARD_TYPE_VIEW_MODE,
				_xfdashboard_param_spec_view_mode_finalize,
				_xfdashboard_param_spec_view_mode_set_default,
				NULL,
				_xfdashboard_param_spec_view_mode_compare,
			};

		type=g_param_type_register_static(g_intern_static_string("XfdashboardParamSpecViewMode"), &typeInfo);
	}

	return(type);
}

/**
 * xfdashboard_param_spec_view_mode: (skip)
 * @inName: Name of property
 * @inNick: Short name
 * @inBlurb: Description (can be translatable)
 * @inDefaultValue: default value
 * @inFlags: Flags for the param spec
 *
 * Creates a #GParamSpec for properties using #XfdashboardViewMode.
 *
 * Return value: the newly created #GParamSpec
 */
GParamSpec* xfdashboard_param_spec_view_mode(const gchar *inName,
													const gchar *inNick,
													const gchar *inBlurb,
													XfdashboardViewMode *inDefaultValue,
													GParamFlags inFlags)
{
	XfdashboardParamSpecViewMode		*spec;

	spec=g_param_spec_internal(XFDASHBOARD_TYPE_PARAM_SPEC_VIEW_MODE,
								inName,
								inNick,
								inBlurb,
								inFlags);
	spec->defaultValue=xfdashboard_view_mode_ref(inDefaultValue);

	return(G_PARAM_SPEC(spec));
}


/* IMPLEMENTATION: Public API (GValue) */

/**
 * xfdashboard_value_set_view_mode:
 * @ioValue: a #GValue initialized to #XFDASHBOARD_TYPE_VIEW_MODE
 * @inViewMode: The view mode to set
 *
 * Sets @ioValue to @inViewMode.
 */
void xfdashboard_value_set_view_mode(GValue *ioValue, const XfdashboardViewMode *inViewMode)
{
	g_return_if_fail(XFDASHBOARD_VALUE_HOLDS_VIEW_MODE(ioValue));

	g_value_set_boxed(ioValue, inViewMode);
}

/**
 * xfdashboard_value_get_view_mode:
 * @inValue: a #GValue initialized to #XFDASHBOARD_TYPE_VIEW_MODE
 *
 * Gets the #XfdashboardViewMode contained in @inValue.
 *
 * Return value: (transfer none): The view mode inside the passed #GValue
 */
XfdashboardViewMode* xfdashboard_value_get_view_mode(const GValue *inValue)
{
	g_return_val_if_fail(XFDASHBOARD_VALUE_HOLDS_VIEW_MODE(inValue), NULL);

	return(g_value_get_boxed(inValue));
}
