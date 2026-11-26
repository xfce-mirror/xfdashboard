/*
 * search-result-actor: A fallback actor used to show a search result item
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
 * SECTION:search-result-actor
 * @short_description: A fallback actor representing a search result item
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardSearchResultActor is technically just a #XfdashboardButton with
 * formatting properties and provides a common actor to search providers to set
 * up for interaction if the widget was not created by a view mode of the search
 * provider itself. See also xfdashboard_search_provider_setup_result_widget().
 *
 * It uses the icon of the result item as icon at the button and the title of
 * the result item as its title. It can also show the result item description in
 * addition to its title. This behaviour can be managed with
 * xfdashboard_search_result_actor_set_show_description().
 *
 * It is also possible to format the title with a markup format string with
 * xfdashboard_search_result_actor_set_format_title_only(), if only the title of
 * the result item should be shown, and
 * xfdashboard_search_result_actor_set_format_title_description(), if both the
 * title and description of result item should be displayed.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/search-result-actor.h>

#include <glib/gi18n-lib.h>
#include <gtk/gtk.h>

#include <libxfdashboard/core.h>


/* Define this class in GObject system */
struct _XfdashboardSearchResultActorPrivate
{
	/* Properties related */
	gchar								*formatTitleOnly;
	gchar								*formatTitleDescription;

	/* Instance related */
	gboolean							showDescription;

	gchar								*title;
	gchar								*description;
	XfdashboardImageInfo				*icon;
};

G_DEFINE_TYPE_WITH_PRIVATE(XfdashboardSearchResultActor,
							xfdashboard_search_result_actor,
							XFDASHBOARD_TYPE_BUTTON)

/* Properties */
enum
{
	PROP_0,

	PROP_SHOW_DESCRIPTION,

	PROP_FORMAT_TITLE_ONLY,
	PROP_FORMAT_TITLE_DESCRIPTION,

	PROP_LAST
};

static GParamSpec* XfdashboardSearchResultActorProperties[PROP_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Update text of button widget */
static void _xfdashboard_search_result_actor_update_text(XfdashboardSearchResultActor *self)
{
	XfdashboardSearchResultActorPrivate		*priv;
	gchar									*text;
	const gchar								*title;
	const gchar								*description;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_RESULT_ACTOR(self));

	priv=self->priv;
	text=NULL;

	/* Get title and description or their default value if missing */
	title=(priv->title ? priv->title : "");
	description=(priv->description ? priv->description : "");

	/* Create text depending on show-secondary property and set up button */
	if(priv->showDescription==FALSE)
	{
		if(priv->formatTitleOnly) text=g_markup_printf_escaped(priv->formatTitleOnly, title);
			else text=g_markup_escape_text(title, -1);
	}
		else
		{
			if(priv->formatTitleDescription) text=g_markup_printf_escaped(priv->formatTitleDescription, title, description);
				else text=g_markup_printf_escaped("%s\n%s", title, description);
		}

	xfdashboard_label_set_text(XFDASHBOARD_LABEL(self), text);

	/* Release allocated resources */
	if(text) g_free(text);
}

/* Update icon of button widget */
static void _xfdashboard_search_result_actor_update_icon(XfdashboardSearchResultActor *self)
{
	XfdashboardSearchResultActorPrivate		*priv;
	XfdashboardImageInfo					*imageInfo;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_RESULT_ACTOR(self));

	priv=self->priv;

	/* Set up button icon */
	if(priv->icon) imageInfo=xfdashboard_image_info_ref(priv->icon);
		else imageInfo=xfdashboard_image_info_new_from_icon_name("image-missing");

	xfdashboard_label_set_icon(XFDASHBOARD_LABEL(self), imageInfo);

	/* Release allocated resources */
	if(imageInfo) xfdashboard_image_info_unref(imageInfo);
}


/* The icon-size in button has changed */
static void _xfdashboard_search_result_actor_on_icon_size_changed(XfdashboardSearchResultActor *self,
																	GParamSpec *inSpec,
																	gpointer inUserData)
{
	g_return_if_fail(XFDASHBOARD_IS_SEARCH_RESULT_ACTOR(self));

	_xfdashboard_search_result_actor_update_icon(self);
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_search_result_actor_dispose(GObject *inObject)
{
	XfdashboardSearchResultActor			*self=XFDASHBOARD_SEARCH_RESULT_ACTOR(inObject);
	XfdashboardSearchResultActorPrivate		*priv=self->priv;

	/* Release our allocated variables */
	if(priv->title)
	{
		g_free(priv->title);
		priv->title=NULL;
	}

	if(priv->description)
	{
		g_free(priv->description);
		priv->description=NULL;
	}

	if(priv->icon)
	{
		xfdashboard_image_info_unref(priv->icon);
		priv->icon=NULL;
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
	G_OBJECT_CLASS(xfdashboard_search_result_actor_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_search_result_actor_set_property(GObject *inObject,
															guint inPropID,
															const GValue *inValue,
															GParamSpec *inSpec)
{
	XfdashboardSearchResultActor			*self=XFDASHBOARD_SEARCH_RESULT_ACTOR(inObject);

	switch(inPropID)
	{
		case PROP_SHOW_DESCRIPTION:
			xfdashboard_search_result_actor_set_show_description(self, g_value_get_boolean(inValue));
			break;

		case PROP_FORMAT_TITLE_ONLY:
			xfdashboard_search_result_actor_set_format_title_only(self, g_value_get_string(inValue));
			break;

		case PROP_FORMAT_TITLE_DESCRIPTION:
			xfdashboard_search_result_actor_set_format_title_description(self, g_value_get_string(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_search_result_actor_get_property(GObject *inObject,
															guint inPropID,
															GValue *outValue,
															GParamSpec *inSpec)
{
	XfdashboardSearchResultActor			*self=XFDASHBOARD_SEARCH_RESULT_ACTOR(inObject);
	XfdashboardSearchResultActorPrivate		*priv=self->priv;

	switch(inPropID)
	{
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
static void xfdashboard_search_result_actor_class_init(XfdashboardSearchResultActorClass *klass)
{
	GObjectClass			*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	gobjectClass->dispose=_xfdashboard_search_result_actor_dispose;
	gobjectClass->set_property=_xfdashboard_search_result_actor_set_property;
	gobjectClass->get_property=_xfdashboard_search_result_actor_get_property;

	/* Define properties */
	/**
	 * XfdashboardSearchResultActor:show-description:
	 *
	 * Whether to show also the description of result item. If set to %FALSE only
	 * the title of result item is shown using the format as set at
	 * XfdashboardSearchResultActor:format-title-only. If set to %TRUE then the
	 * title and the description is shown using the format as set at
	 * XfdashboardSearchResultActor:format-title-description.
	 */
	XfdashboardSearchResultActorProperties[PROP_SHOW_DESCRIPTION]=
		g_param_spec_boolean("show-description",
								"Show description",
								"Whether to show also description next to title",
								FALSE,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardSearchResultActor:format-title-only:
	 *
	 * The markup format string used when only to show the title of result item.
	 *
	 * The format string MUST contain exactly and only one "%s" which represents
	 * the title of result item.
	 */
	XfdashboardSearchResultActorProperties[PROP_FORMAT_TITLE_ONLY]=
		g_param_spec_string("format-title-only",
								"Format title only",
								"Format string used when only title is display",
								NULL,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardSearchResultActor:format-title-description:
	 *
	 * The markup format string used when to show the title and the description
	 * of result item.
	 *
	 * The format string MUST contain exactly and only two "%s" whereby the
	 * first one represents the title and the second one the description of
	 * result item.
	 */
	XfdashboardSearchResultActorProperties[PROP_FORMAT_TITLE_DESCRIPTION]=
		g_param_spec_string("format-title-description",
								"Format title and description",
								"Format string used when title and description is display. First argument is title and second one is description.",
								NULL,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardSearchResultActorProperties);

	/* Define stylable properties */
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardSearchResultActorProperties[PROP_SHOW_DESCRIPTION]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardSearchResultActorProperties[PROP_FORMAT_TITLE_ONLY]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardSearchResultActorProperties[PROP_FORMAT_TITLE_DESCRIPTION]);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_search_result_actor_init(XfdashboardSearchResultActor *self)
{
	XfdashboardSearchResultActorPrivate		*priv;

	priv=self->priv=xfdashboard_search_result_actor_get_instance_private(self);

	/* Set up this widget */
	gtk_widget_set_sensitive(GTK_WIDGET(self), TRUE);

	/* Set up default values */
	priv->title=NULL;
	priv->description=NULL;
	priv->icon=NULL;
	priv->showDescription=FALSE;
	priv->formatTitleOnly=NULL;
	priv->formatTitleDescription=NULL;

	/* Connect signals */
	g_signal_connect(self,
						"notify::icon-size",
						G_CALLBACK(_xfdashboard_search_result_actor_on_icon_size_changed),
						NULL);
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_search_result_actor_new:
 * @inTitle: The title
 * @inDescription: (nullable): The optional description
 * @inIcon: (nullable): The optional #XfdashboardImageInfo used as icon
 *
 * Creates a new result item actor for a result item with the title at @inTitle,
 * optional with a description, if @inDescprition is not %NULL, and optional
 * with an icon, if @inIcon is not %NULL. The title, description and icon are
 * initialized once on constructing this widget and cannot be changed.
 *
 * Returns: (transfer full): A newly #XfdashboardSearchResultActor
 */
GtkWidget* xfdashboard_search_result_actor_new(const gchar *inTitle,
												const gchar *inDescription,
												XfdashboardImageInfo *inIcon)
{
	XfdashboardSearchResultActor	*widget;

	g_return_val_if_fail(inTitle && *inTitle, NULL);

	/* Create result actor */
	widget=g_object_new(XFDASHBOARD_TYPE_SEARCH_RESULT_ACTOR,
						"label-style", XFDASHBOARD_LABEL_STYLE_BOTH,
						"single-line", FALSE,
						NULL);

	/* Store title, description (if availblae) and icon (if availble) into the
	 * private data of the widget object directly and take a reference.
	 */
	widget->priv->title=g_strdup(inTitle);
	if(inDescription) widget->priv->description=g_strdup(inDescription);
	if(inIcon) widget->priv->icon=xfdashboard_image_info_ref(inIcon);

	/* Update actor with title, description and icon */
	_xfdashboard_search_result_actor_update_text(widget);
	_xfdashboard_search_result_actor_update_icon(widget);

	/* Return widget */
	return(GTK_WIDGET(widget));
}

/**
 * xfdashboard_search_result_actor_get_show_description:
 * @self: A #XfdashboardSearchResultActor
 *
 * Returns whether the description of result item should also be displayed at
 * the result item actor at @self.
 *
 * Returns: %FALSE if only title should be displayed or %TRUE if description
 *   should also be displayed
 */
gboolean xfdashboard_search_result_actor_get_show_description(XfdashboardSearchResultActor *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_RESULT_ACTOR(self), FALSE);

	return(self->priv->showDescription);
}

/**
 * xfdashboard_search_result_actor_set_show_description:
 * @self: A #XfdashboardSearchResultActor
 * @inShowDescription: %FALSE for title only and %TRUE for title and description
 *
 * Sets whether the result item actor at @self should display the title of the
 * result item only or both, title and description.
 *
 * If @inShowDescription is %FALSE only the title of the appresult item will be
 * shown and the format string at XfdashboardApplicationButton:format-title-only
 * will be used to format the text. See also
 * xfdashboard_search_result_actor_set_format_title_only().
 *
 * If @inShowDescription is %TRUE the title and the description of the result
 * item will be shown and uses the format string at
 * XfdashboardApplicationButton:format-title-description to format both, title
 * and descrption. See also
 * xfdashboard_search_result_actor_set_format_title_description().

 */
void xfdashboard_search_result_actor_set_show_description(XfdashboardSearchResultActor *self,
															gboolean inShowDescription)
{
	XfdashboardSearchResultActorPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_RESULT_ACTOR(self));

	priv=self->priv;

	/* Set value if changed */
	if(priv->showDescription!=inShowDescription)
	{
		/* Set value */
		priv->showDescription=inShowDescription;

		/* Update widget */
		_xfdashboard_search_result_actor_update_text(self);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardSearchResultActorProperties[PROP_SHOW_DESCRIPTION]);
	}
}

/**
 * xfdashboard_search_result_actor_get_format_title_only:
 * @self: A #XfdashboardSearchResultActor
 *
 * Returns the markup format sring used at result item actor at @self if only
 * the title of the result item should be displayed.
 *
 * Returns: (transfer none): The markup format string
 */
const gchar* xfdashboard_search_result_actor_get_format_title_only(XfdashboardSearchResultActor *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_RESULT_ACTOR(self), NULL);

	return(self->priv->formatTitleOnly);
}

/**
 * xfdashboard_search_result_actor_set_format_title_only:
 * @self: A #XfdashboardSearchResultActor
 * @inFormat: (nullable): A markup format string
 *
 * Sets the markup format sring used at result item actor at @self if only the
 * title of the result item should be displayed to @inFormat. If @inFormat is
 * %NULL, an unstyled default format will be used.
 *
 * The format string MUST contain exactly and only one "%s" which represent the
 * title of result item.
 */
void xfdashboard_search_result_actor_set_format_title_only(XfdashboardSearchResultActor *self, const gchar *inFormat)
{
	XfdashboardSearchResultActorPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_RESULT_ACTOR(self));
	g_return_if_fail(!inFormat || *inFormat);

	priv=self->priv;

	/* Set value if changed */
	if(g_strcmp0(priv->formatTitleOnly, inFormat)!=0)
	{
		/* Set value */
		if(priv->formatTitleOnly) g_free(priv->formatTitleOnly);
		priv->formatTitleOnly=g_strdup(inFormat);

		/* Update widget */
		_xfdashboard_search_result_actor_update_text(self);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardSearchResultActorProperties[PROP_FORMAT_TITLE_ONLY]);
	}
}

/**
 * xfdashboard_search_result_actor_get_format_title_description:
 * @self: A #XfdashboardSearchResultActor
 *
 * Returns the markup format sring used at result item actor at @self if the
 * title and the description of the result item should be displayed.
 *
 * Returns: (transfer none): The markup format string
 */
const gchar* xfdashboard_search_result_actor_get_format_title_description(XfdashboardSearchResultActor *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_RESULT_ACTOR(self), NULL);

	return(self->priv->formatTitleDescription);
}

/**
 * xfdashboard_search_result_actor_set_format_title_description:
 * @self: A #XfdashboardSearchResultActor
 * @inFormat: (nullable): A markup format string
 *
 * Sets the markup format sring used at result item actor at @self if title and
 * description of the result item should be displayed to @inFormat. If @inFormat
 * is %NULL, an unstyled default format will be used.
 *
 * The format string MUST contain exactly and only two "%s" whereby the first
 * one represents the title and the second one the description of result item.
 */
void xfdashboard_search_result_actor_set_format_title_description(XfdashboardSearchResultActor *self, const gchar *inFormat)
{
	XfdashboardSearchResultActorPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_RESULT_ACTOR(self));
	g_return_if_fail(!inFormat || *inFormat);

	priv=self->priv;

	/* Set value if changed */
	if(g_strcmp0(priv->formatTitleDescription, inFormat)!=0)
	{
		/* Set value */
		if(priv->formatTitleDescription) g_free(priv->formatTitleDescription);
		priv->formatTitleDescription=g_strdup(inFormat);

		/* Update widget */
		_xfdashboard_search_result_actor_update_text(self);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardSearchResultActorProperties[PROP_FORMAT_TITLE_DESCRIPTION]);
	}
}
