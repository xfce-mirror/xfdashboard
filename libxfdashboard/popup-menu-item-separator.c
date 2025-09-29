/*
 * popup-menu-item-separator: A separator pop-up menu item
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
 * SECTION:popup-menu-item-separator
 * @short_description: A pop-up menu item separating menu items to group them
 *   visually by seperation
 * @include: libxfdashboard/libxfdashboard.h
 *
 * The #XfdashboardPopupMenuItemSeparator is a pop-up menu item which can be
 * used in a #XfdashboardPopupMenu to group pop-up menu items within a menu. Due
 * to its nature this pop-up menu item is always disabled and cannot be enabled.
 *
 * The #XfdashboardPopupMenuItemSeparator is just a basic #XfdashboardActor and
 * due to its nature it displays nothing by default, so it is advised to set an
 * outline or a background. The only difference to the basic #XfdashboardActor
 * is, that this pop-up menu item will calculate its preferred size from the
 * corner radius or line width of an outline or background if any of them is
 * set.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/popup-menu-item-separator.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/popup-menu-item.h>
#include <libxfdashboard/stylable.h>
#include <libxfdashboard/types.h>


/* Define this class in GObject system */
static void _xfdashboard_popup_menu_item_separator_popup_menu_item_iface_init(XfdashboardPopupMenuItemInterface *iface);

G_DEFINE_TYPE_WITH_CODE(XfdashboardPopupMenuItemSeparator,
						xfdashboard_popup_menu_item_separator,
						XFDASHBOARD_TYPE_ACTOR,
						G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_POPUP_MENU_ITEM, _xfdashboard_popup_menu_item_separator_popup_menu_item_iface_init))

/* Properties */
enum
{
	PROP_0,

	/* Overriden properties of interface: XfdashboardPopupMenuItem */
	PROP_ENABLED,

	PROP_LAST
};

static GParamSpec* XfdashboardPopupMenuItemSeparatorProperties[PROP_LAST]={ 0, };


/* IMPLEMENTATION: Interface XfdashboardPopupMenuItem */

/* Get enable state of this pop-up menu item */
static gboolean _xfdashboard_popup_menu_item_separator_popup_menu_item_get_enabled(XfdashboardPopupMenuItem *inMenuItem)
{
	g_return_val_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM_SEPARATOR(inMenuItem), FALSE);

	/* Pop-up menu item separators are always disabled, so return FALSE */
	return(FALSE);
}

/* Set enable state of this pop-up menu item */
static void _xfdashboard_popup_menu_item_separator_popup_menu_item_set_enabled(XfdashboardPopupMenuItem *inMenuItem, gboolean inEnabled)
{
	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM_SEPARATOR(inMenuItem));

	/* Pop-up menu item separators are always disabled, so warn if someone tries
	 * to enabled it, otherwise ignore silently and do nothing.
	 */
	if(inEnabled)
	{
		g_warning("Object of type %s is always disabled and cannot be enabled.",
					G_OBJECT_TYPE_NAME(inMenuItem));
	}
}

/* Interface initialization
 * Set up default functions
 */
void _xfdashboard_popup_menu_item_separator_popup_menu_item_iface_init(XfdashboardPopupMenuItemInterface *iface)
{
	iface->get_enabled=_xfdashboard_popup_menu_item_separator_popup_menu_item_get_enabled;
	iface->set_enabled=_xfdashboard_popup_menu_item_separator_popup_menu_item_set_enabled;
}


/* IMPLEMENTATION: XfdashboardActor */

/* Get preferred width */
static void _xfdashboard_popup_menu_item_separator_get_preferred_width(XfdashboardActor *inActor,
																		gint inForHeight,
																		gint *outMinWidth,
																		gint *outNaturalWidth)
{
	gint								size;
	XfdashboardActorBackgroundType		backgroundType;
	XfdashboardCorners					backgroundCorners;
	gfloat								backgroundCornerRadius;
	gfloat								outlineWidth;
	XfdashboardCorners					outlineCorners;
	gfloat								outlineCornerRadius;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM_SEPARATOR(inActor));

	/* Initialize minimum and natural width with 1 pixel */
	size=1;

	/* The minimum and natural width is calculated from background and outline
	 * content, if any is used. From background content, if used, we will only
	 * take the corner radius into account and from outline content, if used, we
	 * use larger one from corner radius and line width.
	 */
	g_object_get(inActor,
					"background-type", &backgroundType,
					"background-corners", &backgroundCorners,
					"background-corners-radius", &backgroundCornerRadius,
					"outline-width", &outlineWidth,
					"outline-corners", &outlineCorners,
					"outline-corners-radius", &outlineCornerRadius,
					NULL);

	if(backgroundType & XFDASHBOARD_ACTOR_BACKGROUND_TYPE_FILL)
	{
		gfloat							backgroundSize;

		/* Get background size */
		backgroundSize=0.0f;
		if(backgroundCorners & XFDASHBOARD_CORNERS_LEFT) backgroundSize+=backgroundCornerRadius;
		if(backgroundCorners & XFDASHBOARD_CORNERS_RIGHT) backgroundSize+=backgroundCornerRadius;

		size=MAX(size, backgroundSize);
	}

	if(backgroundType & XFDASHBOARD_ACTOR_BACKGROUND_TYPE_OUTLINE)
	{
		gfloat							outlineSize;
		gfloat							outlineSizeIncrement;

		/* Determine the larger size of outline */
		outlineSizeIncrement=MAX(outlineWidth, outlineCornerRadius);

		/* Get outline size */
		outlineSize=0.0f;
		if(outlineCorners & XFDASHBOARD_CORNERS_LEFT) outlineSize+=outlineSizeIncrement;
		if(outlineCorners & XFDASHBOARD_CORNERS_RIGHT) outlineSize+=outlineSizeIncrement;

		size=MAX(size, outlineSize);
	}

	/* Store sizes computed */
	if(outMinWidth) *outMinWidth=size;
	if(outNaturalWidth) *outNaturalWidth=size;
}

/* Get preferred height */
static void _xfdashboard_popup_menu_item_separator_get_preferred_height(XfdashboardActor *inActor,
																		gint inForWidth,
																		gint *outMinHeight,
																		gint *outNaturalHeight)
{
	gint								size;
	XfdashboardActorBackgroundType		backgroundType;
	XfdashboardCorners					backgroundCorners;
	gfloat								backgroundCornerRadius;
	gfloat								outlineWidth;
	XfdashboardCorners					outlineCorners;
	gfloat								outlineCornerRadius;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM_SEPARATOR(inActor));

	/* Initialize minimum and natural height with 1 pixel */
	size=1;

	/* The minimum and natural height is calculated from background and outline
	 * content, if any is used. From background content, if used, we will only
	 * take the corner radius into account and from outline content, if used, we
	 * use larger one from corner radius and line width.
	 */
	g_object_get(inActor,
					"background-type", &backgroundType,
					"background-corners", &backgroundCorners,
					"background-corners-radius", &backgroundCornerRadius,
					"outline-width", &outlineWidth,
					"outline-corners", &outlineCorners,
					"outline-corners-radius", &outlineCornerRadius,
					NULL);

	if(backgroundType & XFDASHBOARD_ACTOR_BACKGROUND_TYPE_FILL)
	{
		gfloat							backgroundSize;

		/* Get background size */
		backgroundSize=0.0f;
		if(backgroundCorners & XFDASHBOARD_CORNERS_TOP) backgroundSize+=backgroundCornerRadius;
		if(backgroundCorners & XFDASHBOARD_CORNERS_BOTTOM) backgroundSize+=backgroundCornerRadius;

		size=MAX(size, backgroundSize);
	}

	if(backgroundType & XFDASHBOARD_ACTOR_BACKGROUND_TYPE_OUTLINE)
	{
		gfloat							outlineSize;
		gfloat							outlineSizeIncrement;

		/* Determine the larger size of outline */
		outlineSizeIncrement=MAX(outlineWidth, outlineCornerRadius);

		/* Get outline size */
		outlineSize=0.0f;
		if(outlineCorners & XFDASHBOARD_CORNERS_TOP) outlineSize+=outlineSizeIncrement;
		if(outlineCorners & XFDASHBOARD_CORNERS_BOTTOM) outlineSize+=outlineSizeIncrement;

		size=MAX(size, outlineSizeIncrement);
	}

	/* Store sizes computed */
	if(outMinHeight) *outMinHeight=size;
	if(outNaturalHeight) *outNaturalHeight=size;
}


/* IMPLEMENTATION: GObject */

/* Set properties */
static void _xfdashboard_popup_menu_item_separator_set_property(GObject *inObject,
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
static void _xfdashboard_popup_menu_item_separator_get_property(GObject *inObject,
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
static void xfdashboard_popup_menu_item_separator_class_init(XfdashboardPopupMenuItemSeparatorClass *klass)
{
	XfdashboardActorClass				*actorClass=XFDASHBOARD_ACTOR_CLASS(klass);
	GObjectClass						*gobjectClass=G_OBJECT_CLASS(klass);
	XfdashboardPopupMenuItemInterface	*popupMenuItemIface;

	/* Get interface class of XfdashboardStylable */
	popupMenuItemIface=g_type_default_interface_ref(XFDASHBOARD_TYPE_POPUP_MENU_ITEM);

	/* Override functions */
	actorClass->get_preferred_width=_xfdashboard_popup_menu_item_separator_get_preferred_width;
	actorClass->get_preferred_height=_xfdashboard_popup_menu_item_separator_get_preferred_height;

	gobjectClass->set_property=_xfdashboard_popup_menu_item_separator_set_property;
	gobjectClass->get_property=_xfdashboard_popup_menu_item_separator_get_property;


	/* Define properties */
	/**
	 * XfdashboardPopupMenuItemLabel:enabled:
	 *
	 * Whether this menu item is enabled (if %TRUE) or disabled (if %FALSE).
	 */
	XfdashboardPopupMenuItemSeparatorProperties[PROP_ENABLED]=
		g_param_spec_override("enabled",
								g_object_interface_find_property(popupMenuItemIface, "enabled"));

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardPopupMenuItemSeparatorProperties);

	/* Release allocated resources */
	g_type_default_interface_unref(popupMenuItemIface);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_popup_menu_item_separator_init(XfdashboardPopupMenuItemSeparator *self)
{
	self->priv=xfdashboard_popup_menu_item_separator_get_instance_private(self);

	/* Set up this widget */
	gtk_widget_set_sensitive(GTK_WIDGET(self), FALSE);
	xfdashboard_actor_set_request_mode(XFDASHBOARD_ACTOR(self), GTK_SIZE_REQUEST_WIDTH_FOR_HEIGHT);
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_popup_menu_item_separator_new:
 *
 * Creates a new #XfdashboardPopupMenuItemSeparator pop-up menu item
 *
 * Return value: The newly created #XfdashboardPopupMenuItemSeparator
 */
GtkWidget* xfdashboard_popup_menu_item_separator_new(void)
{
	return(g_object_new(XFDASHBOARD_TYPE_POPUP_MENU_ITEM_SEPARATOR,
						NULL));
}
