/*
 * button: A label widget which can react on click actions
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
 * SECTION:button
 * @short_description: A widget that emits a signal when clicked on
 * @include: libxfdashboard/libxfdashboard.h
 *
 * The #XfdashboardButton is a widget that displays custom text and optionally
 * it can show an icon. It emits a signal when the button is pressed.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/button.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/click-action.h>
#include <libxfdashboard/stylable.h>


/* Define this class in GObject system */
struct _XfdashboardButtonPrivate
{
	/* Instance related */
	XfdashboardAction			*clickAction;
};

G_DEFINE_TYPE_WITH_PRIVATE(XfdashboardButton,
							xfdashboard_button,
							XFDASHBOARD_TYPE_LABEL)

/* Properties */
enum
{
	PROP_0,

	PROP_STYLE,

	PROP_LAST
};

static GParamSpec* XfdashboardButtonProperties[PROP_LAST]={ 0, };

/* Signals */
enum
{
	SIGNAL_CLICKED,

	SIGNAL_LAST
};

static guint XfdashboardButtonSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Proxy click action signal */
static void _xfdashboard_button_clicked(XfdashboardButton *self,
										gpointer inUserData)
{
	XfdashboardClickAction			*action;

	g_return_if_fail(XFDASHBOARD_IS_BUTTON(self));
	g_return_if_fail(XFDASHBOARD_IS_CLICK_ACTION(inUserData));

	action=XFDASHBOARD_CLICK_ACTION(inUserData);

	/* Only emit any of these signals if click was perform with primary button 
	 * or is a short touchscreen touch event.
	 */
	if(xfdashboard_click_action_get_button(action)==GDK_BUTTON_PRIMARY &&
		xfdashboard_click_action_get_press_count(action)==1)
	{
		/* Emit 'clicked' signal */
		g_signal_emit(self, XfdashboardButtonSignals[SIGNAL_CLICKED], 0);
	}
}


/* IMPLEMENTATION: GObject */

/* Set properties */
static void _xfdashboard_button_set_property(GObject *inObject,
												guint inPropID,
												const GValue *inValue,
												GParamSpec *inSpec)
{
	XfdashboardButton			*self=XFDASHBOARD_BUTTON(inObject);

	switch(inPropID)
	{
		case PROP_STYLE:
			xfdashboard_label_set_style(XFDASHBOARD_LABEL(self), g_value_get_enum(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_button_get_property(GObject *inObject,
												guint inPropID,
												GValue *outValue,
												GParamSpec *inSpec)
{
	XfdashboardButton			*self=XFDASHBOARD_BUTTON(inObject);

	switch(inPropID)
	{
		case PROP_STYLE:
			g_value_set_enum(outValue, xfdashboard_label_get_style(XFDASHBOARD_LABEL(self)));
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
static void xfdashboard_button_class_init(XfdashboardButtonClass *klass)
{
	GObjectClass			*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	gobjectClass->set_property=_xfdashboard_button_set_property;
	gobjectClass->get_property=_xfdashboard_button_get_property;

	/* Define properties */
	/**
	 * XfdashboardButton:button-style:
	 *
	 * Determines if text or icon or both of label should be displayed. This
	 * property is just an alias for #XfdashboardLabel:label-style.
	 */
	XfdashboardButtonProperties[PROP_STYLE]=
			g_param_spec_override("button-style",
									g_object_class_find_property(gobjectClass, "label-style"));

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardButtonProperties);

	/* Define stylable properties */
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardButtonProperties[PROP_STYLE]);

	/* Define signals */
	/**
	 * XfdashboardButton::clicked:
	 * @self: The #XfdashboardButton sending this signal
	 *
	 * Emitted when a single click or a short single touch happened on button.
	 */
	XfdashboardButtonSignals[SIGNAL_CLICKED]=
		g_signal_new("clicked",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardButtonClass, clicked),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_button_init(XfdashboardButton *self)
{
	XfdashboardButtonPrivate	*priv;

	priv=self->priv=xfdashboard_button_get_instance_private(self);

	/* Set up default values */
	priv->clickAction=NULL;

	/* Set up this widget */
	gtk_widget_set_sensitive(GTK_WIDGET(self), TRUE);

	/* Connect signals */
	priv->clickAction=xfdashboard_click_action_new();
	xfdashboard_actor_add_action(XFDASHBOARD_ACTOR(self), priv->clickAction);
	g_signal_connect_swapped(priv->clickAction, "clicked", G_CALLBACK(_xfdashboard_button_clicked), self);
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_button_new:
 *
 * Creates a new empty button.
 *
 * See also xfdashboard_label_new().
 *
 * Returns: (transfer full): a newly #XfdashboardButton
 */
GtkWidget* xfdashboard_button_new(void)
{
	return(g_object_new(XFDASHBOARD_TYPE_BUTTON,
						"text", N_(""),
						"label-style", XFDASHBOARD_LABEL_STYLE_TEXT,
						NULL));
}

/**
 * xfdashboard_button_new_with_text:
 * @inText: The text of the label
 *
 * Creates a new button displaying only the given text at @inText. The text can
 * be marked up with the Pango text markup language.
 *
 * See also xfdashboard_label_new().
 *
 * Returns: (transfer full): a newly #XfdashboardButton
 */
GtkWidget* xfdashboard_button_new_with_text(const gchar *inText)
{
	return(g_object_new(XFDASHBOARD_TYPE_BUTTON,
						"text", inText,
						"label-style", XFDASHBOARD_LABEL_STYLE_TEXT,
						NULL));
}

/**
 * xfdashboard_button_new_with_icon:
 * @inImageInfo: A #XfdashboardImageInfo
 *
 * Creates a new button displaying an icon or image as specified at @inImageInfo.
 *
 * Returns: (transfer full): a newly #XfdashboardButton displaying an icon
 */
GtkWidget* xfdashboard_button_new_with_icon(XfdashboardImageInfo *inImageInfo)
{
	return(g_object_new(XFDASHBOARD_TYPE_BUTTON,
						"image-info", inImageInfo,
						"label-style", XFDASHBOARD_LABEL_STYLE_ICON,
						NULL));
}

/**
 * xfdashboard_button_new_full:
 * @inText: The text of the label
 * @inImageInfo: A #XfdashboardImageInfo
 *
 * Creates a new button displaying the given text at @inText and an icon or
 * image as specified at @inImageInfo. The text can be marked up with the Pango
 * text markup language.
 *
 * Returns: (transfer full): a newly #XfdashboardButton displaying a label and
 *   an icon
 */
GtkWidget* xfdashboard_button_new_full(const gchar *inText, XfdashboardImageInfo *inImageInfo)
{
	return(g_object_new(XFDASHBOARD_TYPE_BUTTON,
						"text", inText,
						"image-info", inImageInfo,
						"label-style", XFDASHBOARD_LABEL_STYLE_BOTH,
						NULL));
}
