/*
 * popup-menu-item-app-info-action: A pop-up menu item for an action of GAppInfo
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
 * SECTION:popup-menu-item-appinfo-action
 * @short_description: A pop-up menu item for an action of a #GAppInfo
 * @include: libxfdashboard/libxfdashboard.h
 *
 * A #XfdashboardPopupMenuItemAppInfoAction is a label, optionally with an icon,
 * set up to execute an application action as defined in an desktop application
 * info. It can be set up with a #XfdashboardDesktopAppinfo, the preferred way,
 * or with a #GDesktopAppInfo. It will activate the application action when
 * this menu item was activated.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/popup-menu-item-app-info-action.h>

#include <glib/gi18n-lib.h>
#include <gio/gdesktopappinfo.h>

#include <libxfdashboard/core.h>
#include <libxfdashboard/desktop-app-info.h>
#include <libxfdashboard/popup-menu-item.h>
#include <libxfdashboard/click-action.h>
#include <libxfdashboard/debug.h>


/* Define this class in GObject system */
static void _xfdashboard_popup_menu_item_app_info_action_popup_menu_item_iface_init(XfdashboardPopupMenuItemInterface *iface);

struct _XfdashboardPopupMenuItemAppInfoActionPrivate
{
	/* Properties related */
	GAppInfo		*appInfo;
	gchar			*actionName;
};

G_DEFINE_TYPE_WITH_CODE(XfdashboardPopupMenuItemAppInfoAction,
						xfdashboard_popup_menu_item_app_info_action,
						XFDASHBOARD_TYPE_LABEL,
						G_ADD_PRIVATE(XfdashboardPopupMenuItemAppInfoAction)
						G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_POPUP_MENU_ITEM, _xfdashboard_popup_menu_item_app_info_action_popup_menu_item_iface_init))

/* Properties */
enum
{
	PROP_0,

	PROP_APP_INFO,
	PROP_ACTION_NAME,

	/* Overriden properties of interface: XfdashboardPopupMenuItem */
	PROP_ENABLED,

	PROP_LAST
};

static GParamSpec* XfdashboardPopupMenuItemAppInfoActionProperties[PROP_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Pop-up menu item was clicked so activate this item */
static void _xfdashboard_popup_menu_item_app_info_action_on_clicked(XfdashboardPopupMenuItemAppInfoAction *self,
																	gpointer inUserData)
{
	XfdashboardClickAction			*action;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM_APP_INFO_ACTION(self));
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

/* Update label text and icon */
static void _xfdashboard_popup_menu_item_app_info_action_update_label(XfdashboardPopupMenuItemAppInfoAction *self)
{
	XfdashboardPopupMenuItemAppInfoActionPrivate		*priv;
	XfdashboardLabelStyle								style;
	XfdashboardImageInfo								*imageInfo;
	const gchar											*displayName;
	gboolean											valid;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM_APP_INFO_ACTION(self));

	priv=self->priv;

	/* If either application or action name is not set, hide and disable this
	 * pop-up menu item.
	 */
	if(!priv->appInfo || !priv->actionName)
	{
		xfdashboard_popup_menu_item_set_enabled(XFDASHBOARD_POPUP_MENU_ITEM(self), FALSE);
		gtk_widget_set_visible(GTK_WIDGET(self), FALSE);
		return;
	}

	/* Depending on type of application information, get display name and icon
	 * for action. Also determine valildity.
	 */
	displayName=NULL;
	imageInfo=NULL;
	valid=FALSE;

	if(XFDASHBOARD_IS_DESKTOP_APP_INFO(priv->appInfo))
	{
		const XfdashboardDesktopAppInfoAction			*action;
		const gchar										*iconName;

		action=xfdashboard_desktop_app_info_get_action_by_action_name(XFDASHBOARD_DESKTOP_APP_INFO(priv->appInfo), priv->actionName);
		if(action)
		{
			displayName=xfdashboard_desktop_app_info_action_get_name(action);

			iconName=xfdashboard_desktop_app_info_action_get_icon_name(action);
			if(iconName) imageInfo=xfdashboard_image_info_new_from_icon_name(iconName);

			valid=TRUE;
		}
	}
		else if(G_IS_DESKTOP_APP_INFO(priv->appInfo))
		{
			displayName=g_desktop_app_info_get_action_name(G_DESKTOP_APP_INFO(priv->appInfo), priv->actionName);
			if(displayName) valid=TRUE;
		}

	if(!valid)
	{
		g_warning("Could not get data of application action '%s' for application '%s'",
					priv->actionName,
					g_app_info_get_display_name(priv->appInfo));

		XFDASHBOARD_DEBUG(self, APPLICATIONS,
							"Could not get data of application action '%s' for application '%s' from type %s",
							priv->actionName,
							g_app_info_get_display_name(priv->appInfo),
							G_OBJECT_TYPE_NAME(priv->appInfo));
	}

	/* Set label text, icon (if available) and label style */
	xfdashboard_label_set_text(XFDASHBOARD_LABEL(self), displayName);

	style=XFDASHBOARD_LABEL_STYLE_TEXT;
	if(imageInfo)
	{
		xfdashboard_label_set_icon(XFDASHBOARD_LABEL(self), imageInfo);
		style=XFDASHBOARD_LABEL_STYLE_BOTH;
	}

	xfdashboard_label_set_style(XFDASHBOARD_LABEL(self), style);

	/* Show this pop-up menu item */
	gtk_widget_set_visible(GTK_WIDGET(self), TRUE);

	/* If action is invalid, disable this pop-up menu item and enable it if
	 * action is valid.
	 */
	xfdashboard_popup_menu_item_set_enabled(XFDASHBOARD_POPUP_MENU_ITEM(self), valid);

	/* Release allocated resources */
	if(imageInfo) xfdashboard_image_info_unref(imageInfo);

	g_print("%s: app-info=%s@%p (%s), action-name=%s -> valid=%s\n",
			__FUNCTION__,
			priv->appInfo ? G_OBJECT_TYPE_NAME(priv->appInfo) : "<nil>",
			priv->appInfo,
			priv->appInfo ? g_app_info_get_display_name(priv->appInfo) : "<nil>",
			priv->actionName,
			valid ? "yes" : "no");
}

/* Set application this pop-up menu item refers to */
static void _xfdashboard_popup_menu_item_app_info_action_set_app_info(XfdashboardPopupMenuItemAppInfoAction *self,
																		GAppInfo *inAppInfo)
{
	XfdashboardPopupMenuItemAppInfoActionPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM_APP_INFO_ACTION(self));
	g_return_if_fail(G_IS_APP_INFO(inAppInfo));

	priv=self->priv;

	/* Set value if changed */
	if(!priv->appInfo ||
		g_app_info_equal(priv->appInfo, inAppInfo))
	{
		/* Release old value */
		if(priv->appInfo)
		{
			g_object_unref(priv->appInfo);
			priv->appInfo=NULL;
		}

		/* Set new value */
		if(inAppInfo)
		{
			priv->appInfo=g_object_ref(inAppInfo);

			/* Update menu item label */
			_xfdashboard_popup_menu_item_app_info_action_update_label(self);

			/* Notify about property change */
			g_object_notify_by_pspec(G_OBJECT(self), XfdashboardPopupMenuItemAppInfoActionProperties[PROP_APP_INFO]);
		}
	}
}

/* Set action name of bound application this pop-up menu item refers to */
static void _xfdashboard_popup_menu_item_app_info_action_set_action_name(XfdashboardPopupMenuItemAppInfoAction *self,
																			const gchar *inActionName)
{
	XfdashboardPopupMenuItemAppInfoActionPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM_APP_INFO_ACTION(self));
	g_return_if_fail(inActionName && *inActionName);

	priv=self->priv;

	/* Set value if changed */
	if(g_strcmp0(priv->actionName, inActionName))
	{
		/* Release old value */
		if(priv->actionName)
		{
			g_free(priv->actionName);
			priv->actionName=NULL;
		}

		/* Set new value */
		if(inActionName)
		{
			priv->actionName=g_strdup(inActionName);

			/* Update menu item label */
			_xfdashboard_popup_menu_item_app_info_action_update_label(self);

			/* Notify about property change */
			g_object_notify_by_pspec(G_OBJECT(self), XfdashboardPopupMenuItemAppInfoActionProperties[PROP_ACTION_NAME]);
		}
	}
}


/* IMPLEMENTATION: Interface XfdashboardPopupMenuItem */

/* Pop-up menu item was activated */
static void _xfdashboard_popup_menu_item_app_info_action_popup_menu_item_activate(XfdashboardPopupMenuItem *inMenuItem)
{
	XfdashboardPopupMenuItemAppInfoAction				*self;
	XfdashboardPopupMenuItemAppInfoActionPrivate		*priv;
	GIcon												*appIcon;
	const gchar											*actionName;
	gboolean											success;
	GError												*error;
	XfdashboardNotification								*notification;
	XfdashboardImageInfo								*imageInfo;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM_APP_INFO_ACTION(inMenuItem));

	self=XFDASHBOARD_POPUP_MENU_ITEM_APP_INFO_ACTION(inMenuItem);
	priv=self->priv;
	error=NULL;

	/* If either application or action name is not set, we cannot execute the
	 * application action.
	 */
	if(!priv->appInfo || !priv->actionName)
	{
		// Show failure notification
		return;
	}

	/* Get application icon */
	appIcon=g_app_info_get_icon(priv->appInfo);

	/* Depending on type of application information, execute action */
	success=FALSE;
	actionName=priv->actionName;

	if(XFDASHBOARD_IS_DESKTOP_APP_INFO(priv->appInfo))
	{
		const XfdashboardDesktopAppInfoAction			*action;

		action=xfdashboard_desktop_app_info_get_action_by_action_name(XFDASHBOARD_DESKTOP_APP_INFO(priv->appInfo), priv->actionName);
		if(action)
		{
			/* Get action name */
			actionName=xfdashboard_desktop_app_info_action_get_name(action);

			/* Launch application action */
			success=xfdashboard_desktop_app_info_launch_action(XFDASHBOARD_DESKTOP_APP_INFO(priv->appInfo), action, NULL, &error);
		}
	}
		else if(G_IS_DESKTOP_APP_INFO(priv->appInfo))
		{
			/* Get action name */
			actionName=g_desktop_app_info_get_action_name(G_DESKTOP_APP_INFO(priv->appInfo), priv->actionName);

			/* Launch application action */
			g_desktop_app_info_launch_action(G_DESKTOP_APP_INFO(priv->appInfo), priv->actionName, NULL);

			/* We cannot detect if launching the action via Gio was successful
			 * or failed, so we assume success.
			 */
			success=TRUE;
		}

	/* Show success or failure */
	if(!success)
	{
		/* Send notification about failure */
		notification=xfdashboard_notification_new();

		if(appIcon) imageInfo=xfdashboard_image_info_new_from_gicon(appIcon);
			else imageInfo=xfdashboard_image_info_new_from_icon_name("dialog-error");
		xfdashboard_notification_set_icon(notification, imageInfo);
		xfdashboard_image_info_unref(imageInfo);

		xfdashboard_notification_set_subject_va(notification,
												"Launching action '%s' of application '%s' failed",
												actionName,
												g_app_info_get_display_name(priv->appInfo));
		xfdashboard_notification_set_message(notification,
												(error && error->message) ? error->message : _("No information available for application"));

		xfdashboard_notification_send(notification);
		g_object_unref(notification);

		/* Print failure */
		g_warning("Launching application action '%s' of application '%s' failed: %s",
					actionName,
					g_app_info_get_display_name(priv->appInfo),
					(error && error->message) ? error->message : "No information available for application");
	}
		else
		{
			/* Show notification about success */
			notification=xfdashboard_notification_new();

			if(appIcon) imageInfo=xfdashboard_image_info_new_from_gicon(appIcon);
				else imageInfo=xfdashboard_image_info_new_from_icon_name("dialog-info");
			xfdashboard_notification_set_icon(notification, imageInfo);
			xfdashboard_image_info_unref(imageInfo);

			xfdashboard_notification_set_subject_va(notification,
													"Action '%s' of application '%s' launched",
													actionName,
													g_app_info_get_display_name(priv->appInfo));
			xfdashboard_notification_send(notification);
			g_object_unref(notification);

			/* Quit application */
			xfdashboard_core_quit(NULL);
		}

	/* Release allocated resources */
	if(error) g_error_free(error);
}

/* Interface initialization
 * Set up default functions
 */
void _xfdashboard_popup_menu_item_app_info_action_popup_menu_item_iface_init(XfdashboardPopupMenuItemInterface *iface)
{
	iface->activate=_xfdashboard_popup_menu_item_app_info_action_popup_menu_item_activate;
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_popup_menu_item_app_info_action_dispose(GObject *inObject)
{
	XfdashboardPopupMenuItemAppInfoAction				*self=XFDASHBOARD_POPUP_MENU_ITEM_APP_INFO_ACTION(inObject);
	XfdashboardPopupMenuItemAppInfoActionPrivate		*priv=self->priv;

	/* Dispose allocated resources */
	if(priv->actionName)
	{
		g_free(priv->actionName);
		priv->actionName=NULL;
	}

	if(priv->appInfo)
	{
		g_object_unref(priv->appInfo);
		priv->appInfo=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_popup_menu_item_app_info_action_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_popup_menu_item_app_info_action_set_property(GObject *inObject,
																		guint inPropID,
																		const GValue *inValue,
																		GParamSpec *inSpec)
{
	XfdashboardPopupMenuItemAppInfoAction				*self;

	self=XFDASHBOARD_POPUP_MENU_ITEM_APP_INFO_ACTION(inObject);

	switch(inPropID)
	{
		case PROP_APP_INFO:
			_xfdashboard_popup_menu_item_app_info_action_set_app_info(self, g_value_get_object(inValue));
			break;

		case PROP_ACTION_NAME:
			_xfdashboard_popup_menu_item_app_info_action_set_action_name(self, g_value_get_string(inValue));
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
static void _xfdashboard_popup_menu_item_app_info_action_get_property(GObject *inObject,
																		guint inPropID,
																		GValue *outValue,
																		GParamSpec *inSpec)
{
	XfdashboardPopupMenuItemAppInfoAction				*self;
	XfdashboardPopupMenuItemAppInfoActionPrivate		*priv;

	self=XFDASHBOARD_POPUP_MENU_ITEM_APP_INFO_ACTION(inObject);
	priv=self->priv;

	switch(inPropID)
	{
		case PROP_APP_INFO:
			g_value_set_object(outValue, priv->appInfo);
			break;

		case PROP_ACTION_NAME:
			g_value_set_string(outValue, priv->actionName);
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
static void xfdashboard_popup_menu_item_app_info_action_class_init(XfdashboardPopupMenuItemAppInfoActionClass *klass)
{
	GObjectClass						*gobjectClass=G_OBJECT_CLASS(klass);
	XfdashboardPopupMenuItemInterface	*popupMenuItemIface;

	/* Get interface class of XfdashboardStylable */
	popupMenuItemIface=g_type_default_interface_ref(XFDASHBOARD_TYPE_POPUP_MENU_ITEM);

	/* Override functions */
	gobjectClass->dispose=_xfdashboard_popup_menu_item_app_info_action_dispose;
	gobjectClass->set_property=_xfdashboard_popup_menu_item_app_info_action_set_property;
	gobjectClass->get_property=_xfdashboard_popup_menu_item_app_info_action_get_property;

	/* Define properties */
	/**
	 * XfdashboardPopupMenuItemAppInfoAction:app-info:
	 *
	 * The #GAppInfo bound to this pop-up menu item.
	 */
	XfdashboardPopupMenuItemAppInfoActionProperties[PROP_APP_INFO]=
		g_param_spec_object("app-info",
							"Application information",
							"The application information whose title and description to display",
							G_TYPE_APP_INFO,
							G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS);

	/**
	* XfdashboardPopupMenuItemAppInfoAction:action-name:
	*
	* The name of action of bound application.
	*/
	XfdashboardPopupMenuItemAppInfoActionProperties[PROP_ACTION_NAME]=
		g_param_spec_string("action-name",
							"Action name",
							"The name of action of bound application",
							NULL,
							G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardPopupMenuItemAppInfoAction:enabled:
	 *
	 * Whether this menu item is enabled (if %TRUE) or disabled (if %FALSE).
	 */
	XfdashboardPopupMenuItemAppInfoActionProperties[PROP_ENABLED]=
		g_param_spec_override("enabled",
								g_object_interface_find_property(popupMenuItemIface, "enabled"));

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardPopupMenuItemAppInfoActionProperties);

	/* Release allocated resources */
	g_type_default_interface_unref(popupMenuItemIface);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_popup_menu_item_app_info_action_init(XfdashboardPopupMenuItemAppInfoAction *self)
{
	XfdashboardPopupMenuItemAppInfoActionPrivate		*priv;
	XfdashboardAction									*action;

	priv=self->priv=xfdashboard_popup_menu_item_app_info_action_get_instance_private(self);

	/* Set default values */
	priv->appInfo=NULL;
	priv->actionName=NULL;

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
								G_CALLBACK(_xfdashboard_popup_menu_item_app_info_action_on_clicked),
								self);
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_popup_menu_item_app_info_action_new:
 * @inAppInfo: The #GAppInfo the action belongs to
 * @inAction: The name of action
 *
 * Creates a new pop-up menu item to display the name of the action at @inAction
 * of the desktop app info at @inAppInfo, optionally with an icon.
 *
 * Returns: (transfer full): A newly #XfdashboardPopupMenuItemAppInfoAction
 */
GtkWidget* xfdashboard_popup_menu_item_app_info_action_new(GAppInfo *inAppInfo, const gchar *inAction)
{
	g_return_val_if_fail(G_APP_INFO(inAppInfo), NULL);
	g_return_val_if_fail(inAction && *inAction, NULL);

	return(g_object_new(XFDASHBOARD_TYPE_POPUP_MENU_ITEM_APP_INFO_ACTION,
						"app-info", inAppInfo,
						"action-name", inAction,
						NULL));
}
