/*
 * popup-menu-item-label: A pop-up menu item with label and optionally an icon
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
 * SECTION:popup-menu-item-label
 * @short_description: A pop-up menu item with label and optionally an icon
 * @include: libxfdashboard/libxfdashboard.h
 *
 * A #XfdashboardPopupMenuItemLabel is a label, optionally with an icon, which
 * can be used as a pop-up menu item as it implements the interface
 * #XfdashboardPopupMenuItem.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/popup-menu-item-label.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/popup-menu-item.h>
#include <libxfdashboard/click-action.h>


/* Define this class in GObject system */
static void _xfdashboard_popup_menu_item_label_popup_menu_item_iface_init(XfdashboardPopupMenuItemInterface *iface);

G_DEFINE_TYPE_WITH_CODE(XfdashboardPopupMenuItemLabel,
						xfdashboard_popup_menu_item_label,
						XFDASHBOARD_TYPE_LABEL,
						G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_POPUP_MENU_ITEM, _xfdashboard_popup_menu_item_label_popup_menu_item_iface_init))

/* Properties */
enum
{
	PROP_0,

	/* Overriden properties of interface: XfdashboardPopupMenuItem */
	PROP_ENABLED,

	PROP_LAST
};

static GParamSpec* XfdashboardPopupMenuItemLabelProperties[PROP_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Pop-up menu item button was clicked so activate this item */
static void _xfdashboard_popup_menu_item_label_on_clicked(XfdashboardPopupMenuItemLabel *self,
															gpointer inUserData)
{
	XfdashboardClickAction			*action;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM_LABEL(self));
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


/* IMPLEMENTATION: Interface XfdashboardPopupMenuItem */

/* Interface initialization
 * Set up default functions
 */
void _xfdashboard_popup_menu_item_label_popup_menu_item_iface_init(XfdashboardPopupMenuItemInterface *iface)
{
}


/* IMPLEMENTATION: GObject */

/* Set properties */
static void _xfdashboard_popup_menu_item_label_set_property(GObject *inObject,
															guint inPropID,
															const GValue *inValue,
															GParamSpec *inSpec)
{
	switch(inPropID)
	{
		case PROP_ENABLED:
			xfdashboard_popup_menu_item_set_enabled(XFDASHBOARD_POPUP_MENU_ITEM(inObject), g_value_get_boolean(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_popup_menu_item_label_get_property(GObject *inObject,
															guint inPropID,
															GValue *outValue,
															GParamSpec *inSpec)
{
	switch(inPropID)
	{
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
static void xfdashboard_popup_menu_item_label_class_init(XfdashboardPopupMenuItemLabelClass *klass)
{
	GObjectClass						*gobjectClass=G_OBJECT_CLASS(klass);
	XfdashboardPopupMenuItemInterface	*popupMenuItemIface;

	/* Get interface class of XfdashboardStylable */
	popupMenuItemIface=g_type_default_interface_ref(XFDASHBOARD_TYPE_POPUP_MENU_ITEM);

	/* Override functions */
	gobjectClass->set_property=_xfdashboard_popup_menu_item_label_set_property;
	gobjectClass->get_property=_xfdashboard_popup_menu_item_label_get_property;

	/* Define properties */
	/**
	 * XfdashboardPopupMenuItemLabel:enabled:
	 *
	 * Whether this menu item is enabled (if %TRUE) or disabled (if %FALSE).
	 */
	XfdashboardPopupMenuItemLabelProperties[PROP_ENABLED]=
		g_param_spec_override("enabled",
								g_object_interface_find_property(popupMenuItemIface, "enabled"));

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardPopupMenuItemLabelProperties);

	/* Release allocated resources */
	g_type_default_interface_unref(popupMenuItemIface);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_popup_menu_item_label_init(XfdashboardPopupMenuItemLabel *self)
{
	XfdashboardAction				*action;

	/* Connect signals */
	action=xfdashboard_click_action_new();
	xfdashboard_actor_add_action(XFDASHBOARD_ACTOR(self), action);
	g_signal_connect_swapped(action,
								"clicked",
								G_CALLBACK(_xfdashboard_popup_menu_item_label_on_clicked),
								self);
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_popup_menu_item_label_new:
 *
 * Creates a new pop-up menu item with empty label.
 *
 * Returns: (transfer full): A newly #XfdashboardPopupMenuItemLabel
 */
GtkWidget* xfdashboard_popup_menu_item_label_new(void)
{
	return(g_object_new(XFDASHBOARD_TYPE_POPUP_MENU_ITEM_LABEL,
						"text", N_(""),
						"label-style", XFDASHBOARD_LABEL_STYLE_TEXT,
						NULL));
}

/**
 * xfdashboard_popup_menu_item_label_new_with_text:
 * @inText: The text of the label
 *
 * Creates a new pop-up menu item with a label displaying only the given text at
 * @inText. The text can be marked up with the Pango text markup language.
 *
 * Returns: (transfer full): A newly #XfdashboardPopupMenuItemLabel displaying
 *   a label
 */
GtkWidget* xfdashboard_popup_menu_item_label_new_with_text(const gchar *inText)
{
	return(g_object_new(XFDASHBOARD_TYPE_POPUP_MENU_ITEM_LABEL,
						"text", inText,
						"label-style", XFDASHBOARD_LABEL_STYLE_TEXT,
						NULL));
}

/**
 * xfdashboard_popup_menu_item_label_new_with_icon:
 * @inImageInfo: A #XfdashboardImageInfo
 *
 * Creates a new pop-up menu item with a label displaying an icon or image as
 * specified at @inImageInfo.
 *
 * Returns: (transfer full): A newly #XfdashboardPopupMenuItemLabel displaying
 *   an icon
 */
GtkWidget* xfdashboard_popup_menu_item_label_new_with_icon(XfdashboardImageInfo *inImageInfo)
{
	return(g_object_new(XFDASHBOARD_TYPE_POPUP_MENU_ITEM_LABEL,
						"icon", inImageInfo,
						"label-style", XFDASHBOARD_LABEL_STYLE_ICON,
						NULL));
}

/**
 * xfdashboard_popup_menu_item_label_new_full:
 * @inText: The text of the label
 * @inImageInfo: A #XfdashboardImageInfo
 *
 * Creates a new pop-up menu item with a labek displaying the given text at
 * @inText and an icon or image as specified at @inImageInfo. The text can be
 * marked up with the Pango text markup language.
 *
 * Returns: (transfer full): A newly #XfdashboardPopupMenuItemLabel displaying
 *   a label and an icon
 */
GtkWidget* xfdashboard_popup_menu_item_label_new_full(const gchar *inText, XfdashboardImageInfo *inImageInfo)
{
	return(g_object_new(XFDASHBOARD_TYPE_POPUP_MENU_ITEM_LABEL,
						"text", inText,
						"icon", inImageInfo,
						"label-style", XFDASHBOARD_LABEL_STYLE_BOTH,
						NULL));
}
