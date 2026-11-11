/*
 * application-button: A button representing an application
 *                     (either by menu item or desktop file)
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
 * SECTION:application-button
 * @short_description: A button representing an application
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardApplicationButton is a button actor representing an application.
 * It uses the application icon as icon of button and uses the application name
 * as title of button. It can also show the application description in addition
 * to its name as title as button. This behaviour can be managed with
 * xfdashboard_application_button_set_show_description().
 *
 * It is also possible to format the title of button with markup format string
 * with xfdashboard_application_button_set_format_title_only(), if only the
 * name of application should be shown, and
 * xfdashboard_application_button_set_format_title_description(), if both the
 * name and description of application.
 *
 * To launch the associated application with this actor, use
 * xfdashboard_application_button_execute(), e.g. when the actor was clicked.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/application-button.h>

#include <glib/gi18n-lib.h>
#include <gtk/gtk.h>
#include <gio/gdesktopappinfo.h>

#include <libxfdashboard/application-tracker.h>
#include <libxfdashboard/core.h>
#include <libxfdashboard/desktop-app-info.h>
#include <libxfdashboard/utils.h>


/* Define this class in GObject system */
struct _XfdashboardApplicationButtonPrivate
{
	/* Properties related */
	GAppInfo							*appInfo;

	gboolean							showDescription;
	gchar								*formatTitleOnly;
	gchar								*formatTitleDescription;

	/* Instance related */
	guint								appInfoChangedID;

	XfdashboardApplicationTracker		*appTracker;
	guint								runningStateChangedID;
};

G_DEFINE_TYPE_WITH_PRIVATE(XfdashboardApplicationButton,
							xfdashboard_application_button,
							XFDASHBOARD_TYPE_BUTTON)

/* Properties */
enum
{
	PROP_0,

	PROP_APP_INFO,

	PROP_SHOW_DESCRIPTION,

	PROP_FORMAT_TITLE_ONLY,
	PROP_FORMAT_TITLE_DESCRIPTION,

	PROP_LAST
};

static GParamSpec* XfdashboardApplicationButtonProperties[PROP_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Update text of button widget */
static void _xfdashboard_application_button_update_text(XfdashboardApplicationButton *self)
{
	XfdashboardApplicationButtonPrivate		*priv;
	const gchar								*title;
	const gchar								*description;
	gchar									*text;

	g_return_if_fail(XFDASHBOARD_IS_APPLICATION_BUTTON(self));

	priv=self->priv;
	title=NULL;
	description=NULL;
	text=NULL;

	/* Get title and description where available */
	if(priv->appInfo)
	{
		title=g_app_info_get_name(priv->appInfo);
		description=g_app_info_get_description(priv->appInfo);
	}

	/* Create text depending on show-secondary property and set up button */
	if(priv->showDescription==FALSE)
	{
		if(priv->formatTitleOnly) text=g_markup_printf_escaped(priv->formatTitleOnly, title ? title : "");
			else text=g_markup_escape_text(title ? title : "", -1);
	}
		else
		{
			if(priv->formatTitleDescription) text=g_markup_printf_escaped(priv->formatTitleDescription, title ? title : "", description ? description : "");
				else text=g_markup_printf_escaped("%s\n%s", title ? title : "", description ? description : "");
		}

	xfdashboard_label_set_text(XFDASHBOARD_LABEL(self), text);

	if(text) g_free(text);
}

/* Update icon of button widget */
static void _xfdashboard_application_button_update_icon(XfdashboardApplicationButton *self)
{
	XfdashboardApplicationButtonPrivate		*priv;
	GIcon									*gicon;
	XfdashboardImageInfo					*imageInfo;

	g_return_if_fail(XFDASHBOARD_IS_APPLICATION_BUTTON(self));

	priv=self->priv;
	gicon=NULL;
	imageInfo=NULL;

	/* Get icon for application info */
	if(priv->appInfo)
	{
		gicon=g_app_info_get_icon(G_APP_INFO(priv->appInfo));
	}

	/* Create image info for application icon if we got a gicon or set up an
	 * icon for missing image and set up button icon.
	 */
	if(gicon) imageInfo=xfdashboard_image_info_new_from_gicon(gicon);
		else imageInfo=xfdashboard_image_info_new_from_icon_name("image-missing");

	xfdashboard_label_set_icon(XFDASHBOARD_LABEL(self), imageInfo);

	/* Release allocated resources */
	if(imageInfo) xfdashboard_image_info_unref(imageInfo);
	if(gicon) g_object_unref(gicon);
}

/* Update running state of button widget */
static void _xfdashboard_application_button_update_running_state(XfdashboardApplicationButton *self)
{
	XfdashboardApplicationButtonPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_APPLICATION_BUTTON(self));

	priv=self->priv;

	/* Get current running state of application and set class "running" if it
	 * is running. At all other cases remove this class.
	 */
	if(priv->appTracker &&
		priv->appInfo &&
		xfdashboard_application_tracker_is_running_by_app_info(priv->appTracker, priv->appInfo))
	{
		xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(self), "running");
	}
		else
		{
			xfdashboard_stylable_remove_class(XFDASHBOARD_STYLABLE(self), "running");
		}
}

/* The app info has changed */
static void _xfdashboard_application_button_on_app_info_changed(XfdashboardApplicationButton *self,
																	gpointer inUserData)
{
	g_return_if_fail(XFDASHBOARD_IS_APPLICATION_BUTTON(self));

	_xfdashboard_application_button_update_text(self);
	_xfdashboard_application_button_update_icon(self);
}

/* The icon-size in button has changed */
static void _xfdashboard_application_button_on_icon_size_changed(XfdashboardApplicationButton *self,
																	GParamSpec *inSpec,
																	gpointer inUserData)
{
	g_return_if_fail(XFDASHBOARD_IS_APPLICATION_BUTTON(self));

	_xfdashboard_application_button_update_icon(self);
}

/* The running state of application has changed */
static void _xfdashboard_application_button_on_running_state_changed(XfdashboardApplicationButton *self,
																		const gchar *inDesktopID,
																		gboolean inRunning,
																		gpointer inUserData)
{
	g_return_if_fail(XFDASHBOARD_IS_APPLICATION_BUTTON(self));

	_xfdashboard_application_button_update_running_state(self);
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_application_button_dispose(GObject *inObject)
{
	XfdashboardApplicationButton			*self=XFDASHBOARD_APPLICATION_BUTTON(inObject);
	XfdashboardApplicationButtonPrivate		*priv=self->priv;

	/* Release our allocated variables */
	if(priv->appInfo)
	{
		if(priv->appInfoChangedID)
		{
			g_signal_handler_disconnect(priv->appInfo, priv->appInfoChangedID);
			priv->appInfoChangedID=0;
		}

		g_object_unref(priv->appInfo);
		priv->appInfo=NULL;
	}

	if(priv->appTracker)
	{
		if(priv->runningStateChangedID)
		{
			g_signal_handler_disconnect(priv->appTracker, priv->runningStateChangedID);
			priv->runningStateChangedID=0;
		}

		g_object_unref(priv->appTracker);
		priv->appTracker=NULL;
	}

	if(priv->formatTitleOnly)
	{
		g_free(priv->formatTitleOnly);
		priv->formatTitleOnly=NULL;
	}

	if(priv->formatTitleDescription)
	{
		g_free(priv->formatTitleDescription);
		priv->formatTitleDescription=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_application_button_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_application_button_set_property(GObject *inObject,
															guint inPropID,
															const GValue *inValue,
															GParamSpec *inSpec)
{
	XfdashboardApplicationButton			*self=XFDASHBOARD_APPLICATION_BUTTON(inObject);

	switch(inPropID)
	{
		case PROP_APP_INFO:
			xfdashboard_application_button_set_app_info(self, G_APP_INFO(g_value_get_object(inValue)));
			break;

		case PROP_SHOW_DESCRIPTION:
			xfdashboard_application_button_set_show_description(self, g_value_get_boolean(inValue));
			break;

		case PROP_FORMAT_TITLE_ONLY:
			xfdashboard_application_button_set_format_title_only(self, g_value_get_string(inValue));
			break;

		case PROP_FORMAT_TITLE_DESCRIPTION:
			xfdashboard_application_button_set_format_title_description(self, g_value_get_string(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_application_button_get_property(GObject *inObject,
															guint inPropID,
															GValue *outValue,
															GParamSpec *inSpec)
{
	XfdashboardApplicationButton			*self=XFDASHBOARD_APPLICATION_BUTTON(inObject);
	XfdashboardApplicationButtonPrivate		*priv=self->priv;

	switch(inPropID)
	{
		case PROP_APP_INFO:
			g_value_set_object(outValue, priv->appInfo);
			break;

		case PROP_SHOW_DESCRIPTION:
			g_value_set_boolean(outValue, priv->showDescription);
			break;

		case PROP_FORMAT_TITLE_ONLY:
			g_value_set_string(outValue, priv->formatTitleOnly);
			break;

		case PROP_FORMAT_TITLE_DESCRIPTION:
			g_value_set_string(outValue, priv->formatTitleDescription);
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
static void xfdashboard_application_button_class_init(XfdashboardApplicationButtonClass *klass)
{
	GObjectClass			*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	gobjectClass->dispose=_xfdashboard_application_button_dispose;
	gobjectClass->set_property=_xfdashboard_application_button_set_property;
	gobjectClass->get_property=_xfdashboard_application_button_get_property;

	/* Define properties */
	/**
	* XfdashboardApplicationButton:app-info:
	*
	* The #GAppInfo bound to this application button.
	*/
	XfdashboardApplicationButtonProperties[PROP_APP_INFO]=
		g_param_spec_object("app-info",
								"Application information",
								"The application information whose title and description to display",
								G_TYPE_APP_INFO,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	* XfdashboardApplicationButton:show-description:
	*
	* Whether to show also the description of bound application. If set to
	* %FALSE only the title of application is shown using the format as set at
	* XfdashboardApplicationButton:format-title-only. If set to %TRUE then the
	* title and the description is shown using the format as set at
	* XfdashboardApplicationButton:format-title-description.
	*/
	XfdashboardApplicationButtonProperties[PROP_SHOW_DESCRIPTION]=
		g_param_spec_boolean("show-description",
								"Show description",
								"Whether to show also description next to title",
								FALSE,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	* XfdashboardApplicationButton:format-title-only:
	*
	* The markup format string used when only to show the title of bound
	* application.
	*/
	XfdashboardApplicationButtonProperties[PROP_FORMAT_TITLE_ONLY]=
		g_param_spec_string("format-title-only",
								"Format title only",
								"Format string used when only title is display",
								NULL,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	* XfdashboardApplicationButton:format-title-description:
	*
	* The markup format string used when to show the title and the description
	* of bound application.
	*/
	XfdashboardApplicationButtonProperties[PROP_FORMAT_TITLE_DESCRIPTION]=
		g_param_spec_string("format-title-description",
								"Format title and description",
								"Format string used when title and description is display. First argument is title and second one is description.",
								NULL,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardApplicationButtonProperties);

	/* Define stylable properties */
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardApplicationButtonProperties[PROP_SHOW_DESCRIPTION]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardApplicationButtonProperties[PROP_FORMAT_TITLE_ONLY]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardApplicationButtonProperties[PROP_FORMAT_TITLE_DESCRIPTION]);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_application_button_init(XfdashboardApplicationButton *self)
{
	XfdashboardApplicationButtonPrivate		*priv;

	priv=self->priv=xfdashboard_application_button_get_instance_private(self);

	/* Set up this widget */
	gtk_widget_set_sensitive(GTK_WIDGET(self), TRUE);

	/* Set up default values */
	priv->appInfo=NULL;
	priv->showDescription=FALSE;
	priv->formatTitleOnly=NULL;
	priv->formatTitleDescription=NULL;
	priv->runningStateChangedID=0;

	/* Get application tracker but take an extra reference because it is saved
	 * as instance variable.
	 */
	priv->appTracker=xfdashboard_core_get_application_tracker();
	g_object_ref(priv->appTracker);

	/* Connect signals */
	g_signal_connect(self,
						"notify::icon-size",
						G_CALLBACK(_xfdashboard_application_button_on_icon_size_changed),
						NULL);
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_application_button_new:
 *
 * Creates a new empty application button which cannot launch any application.
 * To bind an application to this button, use xfdashboard_application_button_set_app_info().
 *
 * Returns: (transfer full): A newly #XfdashboardApplicationButton
 */
GtkWidget* xfdashboard_application_button_new(void)
{
	return(g_object_new(XFDASHBOARD_TYPE_APPLICATION_BUTTON,
							"label-style", XFDASHBOARD_LABEL_STYLE_BOTH,
							"single-line", FALSE,
							NULL));
}

/**
 * xfdashboard_application_button_new_from_app_info:
 * @inAppInfo: A #GAppInfo
 *
 * Creates a new application button and bind the application provided at
 * @inAppInfo.
 *
 * Returns: (transfer full): A newly #XfdashboardApplicationButton
 */
GtkWidget* xfdashboard_application_button_new_from_app_info(GAppInfo *inAppInfo)
{
	g_return_val_if_fail(G_IS_APP_INFO(inAppInfo), NULL);

	return(g_object_new(XFDASHBOARD_TYPE_APPLICATION_BUTTON,
							"label-style", XFDASHBOARD_LABEL_STYLE_BOTH,
							"single-line", FALSE,
							"app-info", inAppInfo,
							NULL));
}

/**
 * xfdashboard_application_button_get_app_info:
 * @self: A #XfdashboardApplicationButton
 *
 * Returns the #GAppInfo of the application which was bound to the application
 * button at @self.
 *
 * Returns: (transfer none): The #GAppInfo of application bound to this button
 */
GAppInfo* xfdashboard_application_button_get_app_info(XfdashboardApplicationButton *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATION_BUTTON(self), NULL);

	return(self->priv->appInfo);
}

/**
 * xfdashboard_application_button_set_app_info:
 * @self: A #XfdashboardApplicationButton
 * @inAppInfo: A #GAppInfo
 *
 * Bind the application provided at @inAppInfo to the application button at
 * @self.
 */
void xfdashboard_application_button_set_app_info(XfdashboardApplicationButton *self, GAppInfo *inAppInfo)
{
	XfdashboardApplicationButtonPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_APPLICATION_BUTTON(self));
	g_return_if_fail(G_IS_APP_INFO(inAppInfo));

	priv=self->priv;

	/* Set value if changed */
	if(!priv->appInfo ||
		!g_app_info_equal(G_APP_INFO(priv->appInfo), G_APP_INFO(inAppInfo)))
	{
		/* Set value */
		if(priv->appInfo)
		{
			if(priv->appInfoChangedID)
			{
				g_signal_handler_disconnect(priv->appInfo, priv->appInfoChangedID);
				priv->appInfoChangedID=0;
			}

			g_object_unref(priv->appInfo);
			priv->appInfo=NULL;
		}

		priv->appInfo=g_object_ref(inAppInfo);
		if(XFDASHBOARD_IS_DESKTOP_APP_INFO(priv->appInfo))
		{
			priv->appInfoChangedID=g_signal_connect_swapped(priv->appInfo,
															"changed",
															G_CALLBACK(_xfdashboard_application_button_on_app_info_changed),
															self);
		}

		/* Disconnect any signal handler for running state changes of old application
		 * and connect to new one.
		 */
		if(priv->appTracker &&
			priv->runningStateChangedID)
		{
			g_signal_handler_disconnect(priv->appTracker, priv->runningStateChangedID);
			priv->runningStateChangedID=0;
		}

		if(priv->appTracker &&
			priv->appInfo)
		{
			gchar							*signalName;

			/* Build signal name to connect to for running state changes */
			signalName=g_strdup_printf("state-changed::%s", g_app_info_get_id(priv->appInfo));
			priv->runningStateChangedID=g_signal_connect_swapped(priv->appTracker,
																	signalName,
																	G_CALLBACK(_xfdashboard_application_button_on_running_state_changed),
																	self);
			g_free(signalName);
		}

		/* Update widget */
		_xfdashboard_application_button_update_text(self);
		_xfdashboard_application_button_update_icon(self);
		_xfdashboard_application_button_update_running_state(self);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardApplicationButtonProperties[PROP_APP_INFO]);
	}
}

/**
 * xfdashboard_application_button_get_show_description:
 * @self: A #XfdashboardApplicationButton
 *
 * Returns flags if description of application bound to the application button
 * at @self should be displayed also. It returns %FALSE if only the name of the
 * application should be displayed and %TRUE if also the description of the
 * application should be displayed.
 *
 * Returns: %FALSE if only title should be display or %TRUE if description also
 */
gboolean xfdashboard_application_button_get_show_description(XfdashboardApplicationButton *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATION_BUTTON(self), FALSE);

	return(self->priv->showDescription);
}

/**
 * xfdashboard_application_button_set_show_description:
 * @self: A #XfdashboardApplicationButton
 * @inShowDescription: %FALSE for title only and %TRUE for title and description
 *
 * Sets flag at application button at @self if only title or description also
 * should be displayed.
 *
 * If @inShowDescription is %FALSE only the title of the application will be
 * displayed and the format string of property XfdashboardApplicationButton:format-title-only
 * will be used. See also xfdashboard_application_button_set_format_title_only().
 *
 * If @inShowDescription is %TRUE the title and the description of the application
 * will be displayed and the format string of property XfdashboardApplicationButton:format-title-description
 * will be used. See also xfdashboard_application_button_set_format_title_description().

 */
void xfdashboard_application_button_set_show_description(XfdashboardApplicationButton *self, gboolean inShowDescription)
{
	XfdashboardApplicationButtonPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_APPLICATION_BUTTON(self));

	priv=self->priv;

	/* Set value if changed */
	if(priv->showDescription!=inShowDescription)
	{
		/* Set value */
		priv->showDescription=inShowDescription;

		/* Update widget */
		_xfdashboard_application_button_update_text(self);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardApplicationButtonProperties[PROP_SHOW_DESCRIPTION]);
	}
}

/**
 * xfdashboard_application_button_get_format_title_only:
 * @self: A #XfdashboardApplicationButton
 *
 * Returns the markup format sring used at application button at @self if only
 * the title of the bound application should be displayed.
 *
 * Returns: (transfer none): The markup format string
 */
const gchar* xfdashboard_application_button_get_format_title_only(XfdashboardApplicationButton *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATION_BUTTON(self), NULL);

	return(self->priv->formatTitleOnly);
}

/**
 * xfdashboard_application_button_set_format_title_only:
 * @self: A #XfdashboardApplicationButton
 * @inFormat: A markup format string
 *
 * Sets the markup format sring used at application button at @self if only the
 * title of the bound application should be displayed.
 */
void xfdashboard_application_button_set_format_title_only(XfdashboardApplicationButton *self, const gchar *inFormat)
{
	XfdashboardApplicationButtonPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_APPLICATION_BUTTON(self));
	g_return_if_fail(inFormat);

	priv=self->priv;

	/* Set value if changed */
	if(g_strcmp0(priv->formatTitleOnly, inFormat)!=0)
	{
		/* Set value */
		if(priv->formatTitleOnly) g_free(priv->formatTitleOnly);
		priv->formatTitleOnly=g_strdup(inFormat);

		/* Update widget */
		_xfdashboard_application_button_update_text(self);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardApplicationButtonProperties[PROP_FORMAT_TITLE_ONLY]);
	}
}

/**
 * xfdashboard_application_button_get_format_title_description:
 * @self: A #XfdashboardApplicationButton
 *
 * Returns the markup format sring used at application button at @self if the
 * title and the description of the bound application should be displayed.
 *
 * Returns: (transfer none): The markup format string
 */
const gchar* xfdashboard_application_button_get_format_title_description(XfdashboardApplicationButton *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATION_BUTTON(self), NULL);

	return(self->priv->formatTitleDescription);
}

/**
 * xfdashboard_application_button_set_format_title_description:
 * @self: A #XfdashboardApplicationButton
 * @inFormat: A markup format string
 *
 * Sets the markup format sring used at application button at @self if the
 * title and the description of the bound application should be displayed.
 */
void xfdashboard_application_button_set_format_title_description(XfdashboardApplicationButton *self, const gchar *inFormat)
{
	XfdashboardApplicationButtonPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_APPLICATION_BUTTON(self));
	g_return_if_fail(inFormat);

	priv=self->priv;

	/* Set value if changed */
	if(g_strcmp0(priv->formatTitleDescription, inFormat)!=0)
	{
		/* Set value */
		if(priv->formatTitleDescription) g_free(priv->formatTitleDescription);
		priv->formatTitleDescription=g_strdup(inFormat);

		/* Update widget */
		_xfdashboard_application_button_update_text(self);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardApplicationButtonProperties[PROP_FORMAT_TITLE_DESCRIPTION]);
	}
}

/**
 * xfdashboard_application_button_get_display_name:
 * @self: A #XfdashboardApplicationButton
 *
 * Returns the display name of bound application of application button at @self.
 * This is the title used for display.
 *
 * Returns: (transfer none): The title of application or %NULL if no application
 *   is bound to application button
 */
const gchar* xfdashboard_application_button_get_display_name(XfdashboardApplicationButton *self)
{
	XfdashboardApplicationButtonPrivate		*priv;
	const gchar								*title;

	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATION_BUTTON(self), NULL);

	priv=self->priv;
	title=NULL;

	/* Get title */
	if(priv->appInfo)
	{
		title=g_app_info_get_name(priv->appInfo);
	}

	/* Return display name */
	return(title);
}

/**
 * xfdashboard_application_button_execute:
 * @self: A #XfdashboardApplicationButton
 * @inContext: A #GAppLaunchContext or %NULL
 *
 * Launches the bound application of application button at @self in the launch
 * context provided at @inContext if not %NULL.
 *
 * Returns: %TRUE if launching aplication was successful and %FALSE if launch
 *   has failed.
 */
gboolean xfdashboard_application_button_execute(XfdashboardApplicationButton *self, GAppLaunchContext *inContext)
{
	XfdashboardApplicationButtonPrivate		*priv;
	GError									*error;
	gboolean								started;
	GAppLaunchContext						*context;
	XfdashboardNotification					*notification;
	XfdashboardImageInfo					*icon;

	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATION_BUTTON(self), FALSE);
	g_return_val_if_fail(!inContext || G_IS_APP_LAUNCH_CONTEXT(inContext), FALSE);

	priv=self->priv;
	started=FALSE;

	/* Launch application */
	if(!priv->appInfo)
	{
		/* Send notification */
		notification=xfdashboard_notification_new();

		icon=xfdashboard_image_info_new_from_icon_name("dialog-error");
		xfdashboard_notification_set_icon(notification, icon);
		xfdashboard_image_info_unref(icon);

		xfdashboard_notification_set_subject_va(notification,
												_("Launching application '%s' failed"),
												xfdashboard_application_button_get_display_name(self));
		xfdashboard_notification_set_message(notification,
												_("No information available for application"));
		xfdashboard_notification_send(notification);
		g_object_unref(notification);

		/* Show warning */
		g_warning("Launching application '%s' failed: %s",
					xfdashboard_application_button_get_display_name(self),
					"No information available for application");

		/* Return FALSE to indicate that application was not started */
		return(FALSE);
	}

	if(inContext) context=G_APP_LAUNCH_CONTEXT(g_object_ref(inContext));
		else context=xfdashboard_create_app_context(NULL);

	error=NULL;
	if(!g_app_info_launch(priv->appInfo, NULL, context, &error))
	{
		/* Send notification about failed application launch */
		notification=xfdashboard_notification_new();
		xfdashboard_notification_set_subject_va(notification,
												_("Launching application '%s' failed"),
												xfdashboard_application_button_get_display_name(self));
		xfdashboard_notification_set_message(notification,
												(error && error->message) ? error->message : _("Unknown error"));
		xfdashboard_notification_set_icon(notification, xfdashboard_label_get_icon(XFDASHBOARD_LABEL(self)));
		xfdashboard_notification_send(notification);
		g_object_unref(notification);

		/* Show warning */
		g_warning("Launching application '%s' failed: %s",
					xfdashboard_application_button_get_display_name(self),
					error ? error->message : "Unknown error");
		if(error) g_error_free(error);
	}
		else
		{
			/* Send notification about successful application launch */
			notification=xfdashboard_notification_new();
			xfdashboard_notification_set_subject_va(notification,
													_("Application '%s' launched"),
													xfdashboard_application_button_get_display_name(self));
			xfdashboard_notification_set_icon(notification, xfdashboard_label_get_icon(XFDASHBOARD_LABEL(self)));
			xfdashboard_notification_send(notification);
			g_object_unref(notification);

			/* Emit signal for successful application launch */
			g_signal_emit_by_name(xfdashboard_core_get_default(), "application-launched", priv->appInfo);

			/* Set status that application has been started successfully */
			started=TRUE;
		}

	/* Clean up allocated resources */
	g_object_unref(context);

	/* Return status */
	return(started);
}
