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
 * @short_description: Support for view modes in views
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardViewModable is an interface a view derived from #XfdashboardView
 * can implement to support different view modes in the view, e.g. list and icon
 * modes. Each view mode must have its own unique ID within its view but the
 * same view mode ID can be used on different views. Also a display name and an
 * icon should be set when creating and adding a view mode.
 *
 * The view should early, e.g. in the view's initialization virtual function,
 * add all the view modes with xfdashboard_view_modable_add_view_mode() and it
 * is adviced to set the default mode with xfdashboard_view_modable_set_active_view_mode().
 *
 * To retrieve all added view modes of a view, use xfdashboard_view_modable_get_view_modes()
 * while use xfdashboard_view_modable_get_view_mode_by_id() to get information
 * about one specific view mode. The currently active view mode can be
 * determined with xfdashboard_view_modable_get_active_view_mode().
 *
 * Also a view mode can be removed with xfdashboard_view_modable_remove_view_mode().
 *
 * The view should call xfdashboard_view_modable_layout_changed() whenever the
 * active view mode should update its layout, e.g. because of changed properties
 * affecting the layout. The view has also to connect to the signal
 * XfdashboardViewMode::layout-changed of each view mode to implement the view
 * mode specific layout function, see XfdashboardViewMode::layout-changed.
 *
 * The view should call xfdashboard_view_modable_prepare_child() before adding
 * the child widget to the view to allow the active view mode to set up and
 * prepare the child widget to use in the current active view mode. The view has
 * also to connect to the signal XfdashboardViewMode::prepare-child of each
 * view mode to implement the view mode specific child widget set up function,
 * see XfdashboardViewMode::prepare-child.
 *
 * To determine the #GtkWidget which would be the next child widget depending on
 * a target direction beginning from a specific widget at the current active
 * view mode, use xfdashboard_view_modable_find_child(). This function is mostly
 * used by focusable actors, see also xfdashboard_focusable_find_selection().
 * The view has also to connect to the signal XfdashboardViewMode::find-child of
 * each view mode to implement the view mode specific find algorithm, see
 * XfdashboardViewMode::find-child.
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


/* IMPLEMENTATION: Private variables and methods */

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
		g_list_free_full(inData->viewModes, (GDestroyNotify)g_object_unref);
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


/* IMPLEMENTATION: GTypeInterface */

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
			g_param_spec_object("active-view-mode",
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
		 * added to view at @self. The view mode added is provided at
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
		 * removed from view at @self. The view mode removed is provided at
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
		 * XfdashboardViewModable::view-mode-activate:
		 * @self: A #XfdashboardViewModable
		 * @inFocusable: The source #XfdashboardFocusable which send this signal
		 * @inAction: A string containing the action (that is this signal name)
		 * @inDetail: The ID of view mode to activate
		 *
		 * The ::view-mode-activate signal is an action and when emitted it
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


/* IMPLEMENTATION: Public API */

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
	const gchar							*viewModeID;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_MODABLE(self), NULL);
	g_return_val_if_fail(inID && *inID, NULL);

	priv=_xfdashboard_view_modable_get_private(self);

	/* Iterate through list of view modes and return the view mode matching the
	 * requested ID.
	 */
	for(iter=priv->viewModes; iter; iter=g_list_next(iter))
	{
		/* Get currently iterated view mode */
		viewMode=XFDASHBOARD_VIEW_MODE(iter->data);

		/* Get ID of currently iterated view mode */
		viewModeID=xfdashboard_view_mode_get_id(viewMode);

		/* If currently iterated view mode has the same ID as the requested ID,
		 * return it.
		 */
		if(g_strcmp0(viewModeID, inID)==0) return(viewMode);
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
 *
 * Creates a view mode with provided ID from @inID, the name from @inName and
 * optionally an icon from @inIcon.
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
															XfdashboardImageInfo *inIcon)
{
	XfdashboardViewModablePrivate		*priv;
	XfdashboardViewMode					*viewMode;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_MODABLE(self), NULL);
	g_return_val_if_fail(inID && *inID, NULL);
	g_return_val_if_fail(inName && *inName, NULL);

	priv=_xfdashboard_view_modable_get_private(self);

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
	viewMode=g_object_new(XFDASHBOARD_TYPE_VIEW_MODE,
							"view-modable", self,
							"id", inID,
							"name", inName,
							"icon", inIcon,
							NULL);

	/* Add view mode to list of registered view modes amd determine if it is
	 * the first view mode added because then we need to activate it.
	 */
	priv->viewModes=g_list_append(priv->viewModes, viewMode);

	/* Emit 'view-mode-added' signal to notify objects about new view mode */
	g_signal_emit(self, XfdashboardViewModableSignals[SIGNAL_VIEW_MODE_ADDED], 0, viewMode);
	XFDASHBOARD_DEBUG(self, ACTOR,
						"Added view mode with ID '%s' and name '%s' at view %s",
						xfdashboard_view_mode_get_id(viewMode),
						xfdashboard_view_mode_get_name(viewMode),
						G_OBJECT_TYPE_NAME(self));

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
	g_object_unref(inViewMode);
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
	if(priv->activeViewMode)
	{
		XFDASHBOARD_DEBUG(self, ACTOR,
							"Deactivating view mode with ID '%s' and name '%s' at view %s",
							xfdashboard_view_mode_get_id(inViewMode),
							xfdashboard_view_mode_get_name(inViewMode),
							G_OBJECT_TYPE_NAME(self));

		/* Remember the current view mode as the old one deactivated and take
		 * an extra reference to keep it alive.
		 */
		oldViewMode=g_object_ref(priv->activeViewMode);

		/* Signal emit "deactive" on current active view mode to call virtual
		 * function "deactivate" which should clean up view for a new view mode.
		 */
		g_signal_emit_by_name(priv->activeViewMode, "deactivate");

		/* Remove view mode CSS class from view */
		if(XFDASHBOARD_IS_STYLABLE(self))
		{
			cssClassName=g_strdup_printf("view-mode-%s", xfdashboard_view_mode_get_id(oldViewMode));
			xfdashboard_stylable_remove_class(XFDASHBOARD_STYLABLE(self), cssClassName);
			g_free(cssClassName);
		}

		/* Reset active view mode */
		g_object_unref(priv->activeViewMode);
		priv->activeViewMode=NULL;

		/* Emit 'view-mode-deactivated' signal to notify objects about the new
		 * active view mode, i.e. none.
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

		/* Add view mode CSS class to view */
		if(XFDASHBOARD_IS_STYLABLE(self))
		{
			cssClassName=g_strdup_printf("view-mode-%s", xfdashboard_view_mode_get_id(inViewMode));
			xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(self), cssClassName);
			g_free(cssClassName);
		}

		/* Signal emit "activate" on new active view mode to call virtual
		 * function "activate" which will set up view for new view mode.
		 */
		g_signal_emit_by_name(inViewMode, "activate");

		/* View mode was activate and view set up for new view mode, so set
		 * the new active view mode now.
		 */
		priv->activeViewMode=g_object_ref(inViewMode);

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
	if(oldViewMode) g_object_unref(oldViewMode);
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
	if(priv->activeViewMode)
	{
		g_signal_emit_by_name(priv->activeViewMode, "layout-changed");
	}
}

/**
 * xfdashboard_view_modable_create_child:
 * @self: A #XfdashboardViewModable
 * @inChild: A #GtkWidget
 * @inHint: A pointer containing a hint for prepare or %NULL
 *
 * Tells the active view mode at view at @self to create a widget for use in
 * view. The caller of this function may provide a hint @inHint whose value
 * is caller dependent or %NULL if no hint was provided.
 *
 * It returns %NULL if widget creation fails.
 *
 * Returns: (transfer full): The #GtkWidget found or %NULL if widget could not
 *   be created
 */
GtkWidget* xfdashboard_view_modable_create_child(XfdashboardViewModable *self,
													gpointer inHint)
{
	XfdashboardViewModablePrivate		*priv;
	GtkWidget							*child;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_MODABLE(self), NULL);

	priv=_xfdashboard_view_modable_get_private(self);
	child=NULL;

	/* Call virtual create-child function of current active view mode */
	if(priv->activeViewMode)
	{
		g_signal_emit_by_name(priv->activeViewMode, "create-child", inHint, &child);
	}

	/* Return the created widget */
	return(child);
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
	if(priv->activeViewMode)
	{
		g_signal_emit_by_name(priv->activeViewMode, "find-child", inChild, inDirection, &child);
	}

	/* Return the found child widget */
	return(child);
}
