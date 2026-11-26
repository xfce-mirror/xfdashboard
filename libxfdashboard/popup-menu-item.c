/*
 * popup-menu-item: An interface implemented by actors used as pop-up menu item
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
 * SECTION:popup-menu-item
 * @short_description: An interface implemented for use as pop-up menu item
 * @include: libxfdashboard/libxfdashboard.h
 *
 * The #XfdashboardPopupMenuItem is an interface each actor which is used as
 * a pop-up menu item must implement.
 *
 * It installs the signal ::activate which is emitted when
 * xfdashboard_popup_menu_item_activate() is called.
 *
 * Each pop-up menu item is enabled by default but can be enabled with
 * xfdashboard_popup_menu_item_get_enabled() and disabled with
 * xfdashboard_popup_menu_item_get_disabled().
 * associated action of the selected menu item.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/popup-menu-item.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/popup-menu.h>


/* Define this interface in GObject system */
typedef struct _XfdashboardPopupMenuItemPrivate		XfdashboardPopupMenuItemPrivate;
struct _XfdashboardPopupMenuItemPrivate
{
	gboolean		enabled;
};

G_DEFINE_INTERFACE(XfdashboardPopupMenuItem,
					xfdashboard_popup_menu_item,
					G_TYPE_OBJECT)

/* Signals */
enum
{
	/* Signals */
	SIGNAL_ACTIVATE,

	SIGNAL_LAST
};

static guint XfdashboardPopupMenuItemSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */
#define XFDASHBOARD_POPUP_MENU_ITEM_WARN_NOT_IMPLEMENTED(self, vfunc) \
	g_warning("Object of type %s does not implement required virtual function XfdashboardPopupMenuItem::%s",\
				G_OBJECT_TYPE_NAME(self), \
				vfunc);

#define XFDASHBOARD_POPUP_MENU_ITEM_PRIVATE_QUARK		(_xfdashboard_popup_menu_item_private_ref_quark())

/* Quark declarations */
static GQuark _xfdashboard_popup_menu_item_private_ref_quark(void)
{
	return(g_quark_from_static_string("xfdashboard-popup-menu-item-private-quark"));
}

/* Destroy private data of pop-up menu item object */
static void _xfdashboard_popup_menu_item_destroy_private(XfdashboardPopupMenuItemPrivate *inData)
{
	/* Do nothing if no private data was passed */
	if(!inData) return;

	/* Free data in private data */

	/* Free private data structure */
	g_slice_free(XfdashboardPopupMenuItemPrivate, inData);
}

/* Get private data of pop-up menu item object */
static XfdashboardPopupMenuItemPrivate* _xfdashboard_popup_menu_item_get_private(XfdashboardPopupMenuItem *self)
{
	XfdashboardPopupMenuItemPrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM(self), NULL);

	/* Get private data of pop-up menu item object */
	priv=g_object_get_qdata(G_OBJECT(self), XFDASHBOARD_POPUP_MENU_ITEM_PRIVATE_QUARK);

	/* Create private data if none was set at object yet */
	if(!priv)
	{
		/* Creata private data structure */
		priv=g_slice_new0(XfdashboardPopupMenuItemPrivate);

		/* Set up private data with default values */
		priv->enabled=TRUE;

		/* Store created private data structute at object */
		g_object_set_qdata_full(G_OBJECT(self),
								XFDASHBOARD_POPUP_MENU_ITEM_PRIVATE_QUARK,
								priv,
								(GDestroyNotify)_xfdashboard_popup_menu_item_destroy_private);
	}

	/* Return private data of pop-up menu item object */
	return(priv);
}

/* Default implementation of virtual function "get_enabled" */
static gboolean _xfdashboard_popup_menu_item_real_get_enabled(XfdashboardPopupMenuItem *self)
{
	XfdashboardPopupMenuItemPrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM(self), FALSE);

	priv=_xfdashboard_popup_menu_item_get_private(self);

	/* Return enabled state of pop-up menu item */
	return(priv->enabled);
}

/* Default implementation of virtual function "set_enabled" */
static void _xfdashboard_popup_menu_item_real_set_enabled(XfdashboardPopupMenuItem *self, gboolean inEnabled)
{
	XfdashboardPopupMenuItemPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM(self));

	priv=_xfdashboard_popup_menu_item_get_private(self);

	/* Set value */
	priv->enabled=inEnabled;
}


/* IMPLEMENTATION: GObject */

/* Interface initialization
 * Set up default functions
 */
void xfdashboard_popup_menu_item_default_init(XfdashboardPopupMenuItemInterface *iface)
{
	static gboolean		initialized=FALSE;
	GParamSpec			*property;

	/* The following virtual functions should be overriden if default
	 * implementation does not fit.
	 */
	iface->get_enabled=_xfdashboard_popup_menu_item_real_get_enabled;
	iface->set_enabled=_xfdashboard_popup_menu_item_real_set_enabled;

	/* Define properties, signals and actions */
	if(!initialized)
	{
		/* Define properties */
		/**
		 * XfdashboardPopupMenuItem:enabled:
		 *
		 * Whether this menu item is enabled (if %TRUE) or disabled (if %FALSE).
		 */
		property=
			g_param_spec_boolean("enabled",
									"Enabled",
									"A flag indicating if this pop-up menu item is enabled",
									TRUE,
									G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);
		g_object_interface_install_property(iface, property);

		/* Define signals */
		/**
		 * XfdashboardPopupMenuItem::activate:
		 * @self: The pop-up menu item to activate
		 *
		 * The ::activate signal is emitted for the item the user selected in
		 * the pop-up menu.
		 */
		XfdashboardPopupMenuItemSignals[SIGNAL_ACTIVATE]=
			g_signal_new("activate",
							G_TYPE_FROM_INTERFACE(iface),
							G_SIGNAL_RUN_LAST,
							G_STRUCT_OFFSET(XfdashboardPopupMenuItemInterface, activate),
							NULL,
							NULL,
							g_cclosure_marshal_VOID__VOID,
							G_TYPE_NONE,
							0);

		/* Set flag that base initialization was done for this interface */
		initialized=TRUE;
	}
}

/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_popup_menu_item_get_menu:
 * @self: A #XfdashboardPopupMenuItem
 *
 * Retrieves the pop-up menu the pop-up menu item at @self belongs to.
 *
 * Return value: (transfer none): Returns #XfdashboardPopupMenu which the pop-up
 *   pop-up menu item belongs to or %NULL if no pop-up menu was found.
 */
GtkWidget* xfdashboard_popup_menu_item_get_menu(XfdashboardPopupMenuItem *self)
{
	GtkWidget								*menu;

	g_return_val_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM(self), NULL);

	/* Find pop-up menu for pop-up menu item by iterating through parents of
	 * pop-up menu item until a pop-up menu was found.
	 */
	menu=gtk_widget_get_parent(GTK_WIDGET(self));
	while(menu && !XFDASHBOARD_IS_POPUP_MENU(menu))
	{
		menu=gtk_widget_get_parent(menu);
	}

	/* Return pop-up menu found which may be NULL if none of the parent was a
	 * pop-up menu.
	 */
	return(menu);
}

/**
 * xfdashboard_popup_menu_item_get_source:
 * @self: A #XfdashboardPopupMenuItem
 *
 * Retrieves the source of pop-up menu the pop-up menu item at @self belongs to.
 *
 * This function is the logical equivalent of:
 *
 * |[<!-- language="C" -->
 *   XfdashboardPopupMenu  *menu;
 *   GtkWidget             *source;
 *
 *   menu=XFDASHBOARD_POPUP_MENU(xfdashboard_popup_menu_item_get_menu(item));
 *   source=xfdashboard_popup_menu_get_source(menu);
 * ]|
 *
 * Return value: (transfer none): Returns #GtkWidget which the pop-up menu of
 *   pop-up menu item depends on or %NULL if no source actor is set.
 */
GtkWidget* xfdashboard_popup_menu_item_get_source(XfdashboardPopupMenuItem *self)
{
	GtkWidget								*menu;

	g_return_val_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM(self), NULL);

	/* Get pop-menu of this item */
	menu=xfdashboard_popup_menu_item_get_menu(self);
	if(!menu)
	{
		g_critical("Could not find pop-up menu for pop-up menu item %s",
					G_OBJECT_TYPE_NAME(self));
		return(NULL);
	}

	/* Get source from pop-menu of this item */
	return(xfdashboard_popup_menu_get_source(XFDASHBOARD_POPUP_MENU(menu)));
}

/**
 * xfdashboard_popup_menu_item_get_enabled:
 * @self: A #XfdashboardPopupMenuItem
 *
 * Retrieves the state of the pop-up menu item at @self, if it is enabled or
 * disabled. If %TRUE is returned, this item is enabled and can be selected,
 * focused and activated. If this item is disabled, %FALSE is returned and it is
 * not possible to interact with this item.
 *
 * Return value: %TRUE if pop-up menu item at @self is enabled or %FALSE if
 *   disabled
 */
gboolean xfdashboard_popup_menu_item_get_enabled(XfdashboardPopupMenuItem *self)
{
	XfdashboardPopupMenuItemInterface		*iface;

	g_return_val_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM(self), FALSE);

	iface=XFDASHBOARD_POPUP_MENU_ITEM_GET_IFACE(self);

	/* Call virtual function */
	if(iface->get_enabled)
	{
		return(iface->get_enabled(self));
	}

	/* If we get here the virtual function was not overridden */
	XFDASHBOARD_POPUP_MENU_ITEM_WARN_NOT_IMPLEMENTED(self, "get_enabled");
	return(FALSE);
}

/**
 * xfdashboard_popup_menu_item_set_enabled:
 * @self: A #XfdashboardPopupMenuItem
 * @inEnabled: A boolean flag if pop-up menu item should be enabled or disabled
 * 
 * Sets the state of pop-up menu item at @self to the state at @inEnabled.
 * If @inEnabled is %TRUE this item will be enabled and will be selectable,
 * focusable and activatable. If @inEnabled is %FALSE this item will be disabled
 * and it will not possible to interact with this item.
 */
void xfdashboard_popup_menu_item_set_enabled(XfdashboardPopupMenuItem *self, gboolean inEnabled)
{
	XfdashboardPopupMenuItemInterface		*iface;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM(self));

	iface=XFDASHBOARD_POPUP_MENU_ITEM_GET_IFACE(self);

	/* Call virtual function */
	if(iface->set_enabled)
	{
		iface->set_enabled(self, inEnabled);
		return;
	}

	/* If we get here the virtual function was not overridden */
	XFDASHBOARD_POPUP_MENU_ITEM_WARN_NOT_IMPLEMENTED(self, "set_enabled");
}

/**
 * xfdashboard_popup_menu_item_activate:
 * @self: A #XfdashboardPopupMenuItem
 *
 * Activates the menu item at @self by emitting the signal "activate".
 */
void xfdashboard_popup_menu_item_activate(XfdashboardPopupMenuItem *self)
{
	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM(self));

	/* Check if popup menu item is enabled and return if disabled */
	if(!xfdashboard_popup_menu_item_get_enabled(self)) return;

	/* Emit signal for activation */
	g_signal_emit(self, XfdashboardPopupMenuItemSignals[SIGNAL_ACTIVATE], 0);
}
