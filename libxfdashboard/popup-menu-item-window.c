/*
 * popup-menu-item-window: A pop-up menu item for a window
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
 * SECTION:popup-menu-item-window
 * @short_description: A pop-up menu item for a window
 * @include: libxfdashboard/libxfdashboard.h
 *
 * A #XfdashboardPopupMenuItemWindow is a label, optionally with an icon, set up
 * for use with a #XfdashboardWindowTrackerWindow. It will activate that window
 * when this menu item was activated.
 *
 * If the associated window is closed while the pop-up menu item is shown, then
 * the last window name and icon will be shown but the pop-up menu item will be
 * disabled.
 *
 * If no window is set, no window name and icon will be shown and the pop-up
 * menu item will be disabled.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/popup-menu-item-window.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/core.h>
#include <libxfdashboard/popup-menu-item.h>
#include <libxfdashboard/click-action.h>


/* Define this class in GObject system */
static void _xfdashboard_popup_menu_item_window_popup_menu_item_iface_init(XfdashboardPopupMenuItemInterface *iface);

struct _XfdashboardPopupMenuItemWindowPrivate
{
	/* Properties related */
	XfdashboardWindowTrackerWindow		*window;
};

G_DEFINE_TYPE_WITH_CODE(XfdashboardPopupMenuItemWindow,
						xfdashboard_popup_menu_item_window,
						XFDASHBOARD_TYPE_LABEL,
						G_ADD_PRIVATE(XfdashboardPopupMenuItemWindow)
						G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_POPUP_MENU_ITEM, _xfdashboard_popup_menu_item_window_popup_menu_item_iface_init))

/* Properties */
enum
{
	PROP_0,

	PROP_WINDOW,

	/* Overriden properties of interface: XfdashboardPopupMenuItem */
	PROP_ENABLED,

	PROP_LAST
};

static GParamSpec* XfdashboardPopupMenuItemWindowProperties[PROP_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Pop-up menu item was clicked so activate this item */
static void _xfdashboard_popup_menu_item_window_on_clicked(XfdashboardPopupMenuItemWindow *self,
															gpointer inUserData)
{
	XfdashboardClickAction			*action;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM_WINDOW(self));
	g_return_if_fail(XFDASHBOARD_IS_CLICK_ACTION(inUserData));

	action=XFDASHBOARD_CLICK_ACTION(inUserData);

	/* Only emit any of these signals if click was perform with left button 
	 * or is a short touchscreen touch event and if pop-up menu item is enabled.
	 */
	if(xfdashboard_click_action_get_press_count(action)==1)
	{
		/* Activate this pop-up menu item */
		xfdashboard_popup_menu_item_activate(XFDASHBOARD_POPUP_MENU_ITEM(self));
	}
}

/* Title of window has changed */
static void _xfdashboard_popup_menu_item_window_on_name_changed(XfdashboardPopupMenuItemWindow *self,
																gpointer inUserData)
{
	XfdashboardWindowTrackerWindow				*window;
	gchar										*windowName;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM_WINDOW(self));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(inUserData));

	window=XFDASHBOARD_WINDOW_TRACKER_WINDOW(inUserData);

	/* Set new name */
	windowName=g_markup_printf_escaped("%s", xfdashboard_window_tracker_window_get_name(window));
	xfdashboard_label_set_text(XFDASHBOARD_LABEL(self), windowName);
	g_free(windowName);
}

/* Icon of window has changed */
static void _xfdashboard_popup_menu_item_window_on_icon_changed(XfdashboardPopupMenuItemWindow *self,
																gpointer inUserData)
{
	XfdashboardWindowTrackerWindow				*window;
	GdkPixbuf									*icon;
	XfdashboardImageInfo						*imageInfo;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM_WINDOW(self));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(inUserData));

	window=XFDASHBOARD_WINDOW_TRACKER_WINDOW(inUserData);

	/* Set new icon */
	icon=xfdashboard_window_tracker_window_get_icon(window);
	imageInfo=xfdashboard_image_info_new_from_pixbuf(icon);
	xfdashboard_label_set_icon(XFDASHBOARD_LABEL(self), imageInfo);
	xfdashboard_image_info_unref(imageInfo);
}

/* The window was closed */
static void _xfdashboard_popup_menu_item_window_on_closed(XfdashboardPopupMenuItemWindow *self,
															gpointer inUserData)
{
	XfdashboardPopupMenuItemWindowPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM_WINDOW(self));
	g_return_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(inUserData));

	priv=self->priv;

	/* Just disable menu pop-menu item but keep last window name and icon */
	xfdashboard_popup_menu_item_set_enabled(XFDASHBOARD_POPUP_MENU_ITEM(self), FALSE);

	/* Disconnect signals from closed window and unset window */
	if(priv->window)
	{
		g_signal_handlers_disconnect_by_data(priv->window, self);
		priv->window=NULL;
	}
}

/* Set window this pop-up menu item refers to */
static void _xfdashboard_popup_menu_item_window_set_window(XfdashboardPopupMenuItemWindow *self,
															XfdashboardWindowTrackerWindow *inWindow)
{
	XfdashboardPopupMenuItemWindowPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM_WINDOW(self));
	g_return_if_fail(!inWindow || XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(inWindow));

	priv=self->priv;

	/* Only set value if it changes */
	if(inWindow==priv->window) return;

	/* Release old value */
	if(priv->window)
	{
		g_signal_handlers_disconnect_by_data(priv->window, self);
		priv->window=NULL;
	}

	/* Set new value
	 * Window tracker objects should never be refed or unrefed, so just set new value
	 */
	priv->window=inWindow;
	if(priv->window)
	{
		/* Set up this pop-up menu item by calling each signal handler now and
		 * also enable menu item.
		 */
		_xfdashboard_popup_menu_item_window_on_name_changed(self, priv->window);
		_xfdashboard_popup_menu_item_window_on_icon_changed(self, priv->window);
		xfdashboard_popup_menu_item_set_enabled(XFDASHBOARD_POPUP_MENU_ITEM(self), TRUE);

		/* Connect signal handlers */
		g_signal_connect_swapped(priv->window, "name-changed", G_CALLBACK(_xfdashboard_popup_menu_item_window_on_name_changed), self);
		g_signal_connect_swapped(priv->window, "icon-changed", G_CALLBACK(_xfdashboard_popup_menu_item_window_on_icon_changed), self);
		g_signal_connect_swapped(priv->window, "closed", G_CALLBACK(_xfdashboard_popup_menu_item_window_on_closed), self);
	}
		else
		{
			/* Clear text and icon and also disable menu item */
			xfdashboard_label_set_text(XFDASHBOARD_LABEL(self), _("(No title available)"));
			xfdashboard_label_set_icon(XFDASHBOARD_LABEL(self), NULL);
			xfdashboard_popup_menu_item_set_enabled(XFDASHBOARD_POPUP_MENU_ITEM(self), FALSE);
		}

	/* Notify about property change */
	g_object_notify_by_pspec(G_OBJECT(self), XfdashboardPopupMenuItemWindowProperties[PROP_WINDOW]);
}


/* IMPLEMENTATION: Interface XfdashboardPopupMenuItem */

/* Pop-up menu item was activated */
static void _xfdashboard_popup_menu_item_window_popup_menu_item_activate(XfdashboardPopupMenuItem *inMenuItem)
{
	XfdashboardPopupMenuItemWindow				*self;
	XfdashboardPopupMenuItemWindowPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM_WINDOW(inMenuItem));

	self=XFDASHBOARD_POPUP_MENU_ITEM_WINDOW(inMenuItem);
	priv=self->priv;

	/* Activate window */
	if(!priv->window)
	{
		g_warning("No window to activate set at %s",
					G_OBJECT_TYPE_NAME(self));
		return;
	}

	xfdashboard_window_tracker_window_activate(priv->window);

	/* Quit application */
	xfdashboard_core_quit(NULL);
}

/* Interface initialization
 * Set up default functions
 */
void _xfdashboard_popup_menu_item_window_popup_menu_item_iface_init(XfdashboardPopupMenuItemInterface *iface)
{
	iface->activate=_xfdashboard_popup_menu_item_window_popup_menu_item_activate;
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_popup_menu_item_window_dispose(GObject *inObject)
{
	XfdashboardPopupMenuItemWindow				*self=XFDASHBOARD_POPUP_MENU_ITEM_WINDOW(inObject);
	XfdashboardPopupMenuItemWindowPrivate		*priv=self->priv;

	/* Dispose allocated resources */
	if(priv->window)
	{
		g_signal_handlers_disconnect_by_data(priv->window, self);
		priv->window=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_popup_menu_item_window_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_popup_menu_item_window_set_property(GObject *inObject,
																guint inPropID,
																const GValue *inValue,
																GParamSpec *inSpec)
{
	XfdashboardPopupMenuItemWindow				*self;

	self=XFDASHBOARD_POPUP_MENU_ITEM_WINDOW(inObject);

	switch(inPropID)
	{
		case PROP_WINDOW:
			_xfdashboard_popup_menu_item_window_set_window(self, g_value_get_object(inValue));
			break;

		case PROP_ENABLED:
			xfdashboard_popup_menu_item_set_enabled(XFDASHBOARD_POPUP_MENU_ITEM(inObject), g_value_get_boolean(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_popup_menu_item_window_get_property(GObject *inObject,
																guint inPropID,
																GValue *outValue,
																GParamSpec *inSpec)
{
	XfdashboardPopupMenuItemWindow				*self;
	XfdashboardPopupMenuItemWindowPrivate		*priv;

	self=XFDASHBOARD_POPUP_MENU_ITEM_WINDOW(inObject);
	priv=self->priv;

	switch(inPropID)
	{
		case PROP_WINDOW:
			g_value_set_object(outValue, priv->window);
			break;

		case PROP_ENABLED:
			g_value_set_boolean(outValue, xfdashboard_popup_menu_item_get_enabled(XFDASHBOARD_POPUP_MENU_ITEM(inObject)));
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
static void xfdashboard_popup_menu_item_window_class_init(XfdashboardPopupMenuItemWindowClass *klass)
{
	GObjectClass						*gobjectClass=G_OBJECT_CLASS(klass);
	XfdashboardPopupMenuItemInterface	*popupMenuItemIface;

	/* Get interface class of XfdashboardStylable */
	popupMenuItemIface=g_type_default_interface_ref(XFDASHBOARD_TYPE_POPUP_MENU_ITEM);

	/* Override functions */
	gobjectClass->dispose=_xfdashboard_popup_menu_item_window_dispose;
	gobjectClass->set_property=_xfdashboard_popup_menu_item_window_set_property;
	gobjectClass->get_property=_xfdashboard_popup_menu_item_window_get_property;

	/* Define properties */
	/**
	* XfdashboardPopupMenuItemWindow:window:
	*
	* The window this menu item refers to.
	*/
	XfdashboardPopupMenuItemWindowProperties[PROP_WINDOW]=
		g_param_spec_object("window",
							"Window",
							"The window to display",
							XFDASHBOARD_TYPE_WINDOW_TRACKER_WINDOW,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardPopupMenuItemWindow:enabled:
	 *
	 * Whether this menu item is enabled (if %TRUE) or disabled (if %FALSE).
	 */
	XfdashboardPopupMenuItemWindowProperties[PROP_ENABLED]=
		g_param_spec_override("enabled",
								g_object_interface_find_property(popupMenuItemIface, "enabled"));

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardPopupMenuItemWindowProperties);

	/* Release allocated resources */
	g_type_default_interface_unref(popupMenuItemIface);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_popup_menu_item_window_init(XfdashboardPopupMenuItemWindow *self)
{
	XfdashboardPopupMenuItemWindowPrivate		*priv;
	XfdashboardAction							*action;

	priv=self->priv=xfdashboard_popup_menu_item_window_get_instance_private(self);

	/* Set default values */
	priv->window=NULL;

	/* Set up this widget */
	xfdashboard_label_set_text(XFDASHBOARD_LABEL(self), _("(No title available)"));
	xfdashboard_label_set_icon(XFDASHBOARD_LABEL(self), NULL);
	xfdashboard_label_set_style(XFDASHBOARD_LABEL(self), XFDASHBOARD_LABEL_STYLE_TEXT);
	xfdashboard_popup_menu_item_set_enabled(XFDASHBOARD_POPUP_MENU_ITEM(self), FALSE);

	/* Connect signals */
	action=xfdashboard_click_action_new();
	xfdashboard_actor_add_action(XFDASHBOARD_ACTOR(self), action);
	g_signal_connect_swapped(action,
								"clicked",
								G_CALLBACK(_xfdashboard_popup_menu_item_window_on_clicked),
								self);
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_popup_menu_item_window_new:
 * @inWindow: The window to show the name and icon of
 *
 * Creates a new pop-up menu item to display the name of the window at
 * @inWindow, optionally also its icon. 
 *
 * Returns: (transfer full): A newly #XfdashboardPopupMenuItemWindow
 */
GtkWidget* xfdashboard_popup_menu_item_window_new(XfdashboardWindowTrackerWindow *inWindow)
{
	g_return_val_if_fail(XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(inWindow), NULL);

	return(g_object_new(XFDASHBOARD_TYPE_POPUP_MENU_ITEM_WINDOW,
						"window", inWindow,
						NULL));
}

/**
 * xfdashboard_popup_menu_item_window_get_window:
 * @self: A #XfdashboardPopupMenuItemWindow
 *
 * Retrieves the #XfdashboardWindowTrackerWindow shown by @self.
 *
 * Returns: (transfer none): The #XfdashboardWindowTrackerWindow this pop-up
 *   menu item shows or %NULL
 */
XfdashboardWindowTrackerWindow* xfdashboard_popup_menu_item_window_get_window(XfdashboardPopupMenuItemWindow *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM_WINDOW(self), NULL);

	return(self->priv->window);
}
