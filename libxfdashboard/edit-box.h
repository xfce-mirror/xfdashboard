/*
 * edit-box: A widget representing an editable or read-only text-box
 *           with optinal icons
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

#ifndef __LIBXFDASHBOARD_EDIT_BOX__
#define __LIBXFDASHBOARD_EDIT_BOX__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <gtk/gtk.h>

#include <libxfdashboard/actor.h>
#include <libxfdashboard/image-info.h>

G_BEGIN_DECLS

/* Public definitions */
/**
 * XfdashboardEditBoxAction:
 * @XFDASHBOARD_EDIT_BOX_ACTION_NONE: Do perform any predefined action
 * @XFDASHBOARD_EDIT_BOX_ACTION_CLEAR_TEXT: Clear the text in edit box
 *
 * Determine what to show at background of a stage actor.
 */
typedef enum /*< prefix=XFDASHBOARD_EDIT_BOX_ACTION >*/
{
	XFDASHBOARD_EDIT_BOX_ACTION_NONE=0,
	XFDASHBOARD_EDIT_BOX_ACTION_CLEAR_TEXT
} XfdashboardEditBoxAction;


/* Object declaration */
#define XFDASHBOARD_TYPE_EDIT_BOX				(xfdashboard_edit_box_get_type())
#define XFDASHBOARD_EDIT_BOX(obj)				(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_EDIT_BOX, XfdashboardEditBox))
#define XFDASHBOARD_IS_EDIT_BOX(obj)			(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_EDIT_BOX))
#define XFDASHBOARD_EDIT_BOX_CLASS(klass)		(G_TYPE_CHECK_CLASS_CAST((klass), XFDASHBOARD_TYPE_EDIT_BOX, XfdashboardEditBoxClass))
#define XFDASHBOARD_IS_EDIT_BOX_CLASS(klass)	(G_TYPE_CHECK_CLASS_TYPE((klass), XFDASHBOARD_TYPE_EDIT_BOX))
#define XFDASHBOARD_EDIT_BOX_GET_CLASS(obj)		(G_TYPE_INSTANCE_GET_CLASS((obj), XFDASHBOARD_TYPE_EDIT_BOX, XfdashboardEditBoxClass))

typedef struct _XfdashboardEditBox				XfdashboardEditBox;
typedef struct _XfdashboardEditBoxClass			XfdashboardEditBoxClass;
typedef struct _XfdashboardEditBoxPrivate		XfdashboardEditBoxPrivate;

/**
 * XfdashboardEditBox:
 *
 * The #XfdashboardEditBox structure contains only private data and
 * should be accessed using the provided API
 */
struct _XfdashboardEditBox
{
	/*< private >*/
	/* Parent instance */
	XfdashboardActor				parent_instance;

	/* Private structure */
	XfdashboardEditBoxPrivate		*priv;
};

/**
 * XfdashboardEditBoxClass:
 * @changed: Class handler for the #XfdashboardEditBoxClass::changed signal
 * @primary_icon_clicked: Class handler for the #XfdashboardEditBoxClass::primary-icon-clicked signal
 * @secondary_icon_clicked: Class handler for the #XfdashboardEditBoxClass::secondary-icon-clicked signal
 *
 * The #XfdashboardEditBoxClass structure contains only private data
 */
struct _XfdashboardEditBoxClass
{
	/*< private >*/
	/* Parent class */
	XfdashboardActorClass			parent_class;

	/*< public >*/
	/* Signals */
	void (*changed)(XfdashboardEditBox *self);

	void (*primary_icon_clicked)(XfdashboardEditBox *self);
	void (*secondary_icon_clicked)(XfdashboardEditBox *self);
};


/* Public API */
GType xfdashboard_edit_box_get_type(void) G_GNUC_CONST;

GtkWidget* xfdashboard_edit_box_new(void);

/* General functions */
gboolean xfdashboard_edit_box_get_editable(XfdashboardEditBox *self);
void xfdashboard_edit_box_set_editable(XfdashboardEditBox *self, gboolean isEditable);

gint xfdashboard_edit_box_get_spacing(XfdashboardEditBox *self);
void xfdashboard_edit_box_set_spacing(XfdashboardEditBox *self, const gint inSpacing);

/* Text functions */
const gchar* xfdashboard_edit_box_get_text(XfdashboardEditBox *self);
void xfdashboard_edit_box_set_text(XfdashboardEditBox *self, const gchar *inMarkupText);
void xfdashboard_edit_box_set_text_va(XfdashboardEditBox *self, const gchar *inFormat, ...) G_GNUC_PRINTF(2, 3);
gboolean xfdashboard_edit_box_is_empty(XfdashboardEditBox *self);

PangoFontDescription* xfdashboard_edit_box_get_font(XfdashboardEditBox *self);
void xfdashboard_edit_box_set_font(XfdashboardEditBox *self, PangoFontDescription *inFontDescription);

const GdkRGBA* xfdashboard_edit_box_get_text_color(XfdashboardEditBox *self);
void xfdashboard_edit_box_set_text_color(XfdashboardEditBox *self, const GdkRGBA *inColor);

const GdkRGBA* xfdashboard_edit_box_get_text_background_color(XfdashboardEditBox *self);
void xfdashboard_edit_box_set_text_background_color(XfdashboardEditBox *self, const GdkRGBA *inColor);

const GdkRGBA* xfdashboard_edit_box_get_selection_color(XfdashboardEditBox *self);
void xfdashboard_edit_box_set_selection_color(XfdashboardEditBox *self, const GdkRGBA *inColor);

const GdkRGBA* xfdashboard_edit_box_get_selection_background_color(XfdashboardEditBox *self);
void xfdashboard_edit_box_set_selection_background_color(XfdashboardEditBox *self, const GdkRGBA *inColor);

/* Placeholder functions */
gboolean xfdashboard_edit_box_is_placeholder_set(XfdashboardEditBox *self);
const gchar* xfdashboard_edit_box_get_placeholder(XfdashboardEditBox *self);
void xfdashboard_edit_box_set_placeholder(XfdashboardEditBox *self, const gchar *inText);
void xfdashboard_edit_box_set_placeholder_va(XfdashboardEditBox *self, const gchar *inFormat, ...) G_GNUC_PRINTF(2, 3);

/* Icon functions */
gint xfdashboard_edit_box_get_icon_size(XfdashboardEditBox *self);
void xfdashboard_edit_box_set_icon_size(XfdashboardEditBox *self, const gint inIconSize);

XfdashboardImageInfo* xfdashboard_edit_box_get_primary_icon(XfdashboardEditBox *self);
void xfdashboard_edit_box_set_primary_icon(XfdashboardEditBox *self, XfdashboardImageInfo *inImageInfo);

XfdashboardEditBoxAction xfdashboard_edit_box_get_primary_action(XfdashboardEditBox *self);
void xfdashboard_edit_box_set_primary_action(XfdashboardEditBox *self, XfdashboardEditBoxAction inAction);

XfdashboardImageInfo* xfdashboard_edit_box_get_secondary_icon(XfdashboardEditBox *self);
void xfdashboard_edit_box_set_secondary_icon(XfdashboardEditBox *self, XfdashboardImageInfo *inImageInfo);

XfdashboardEditBoxAction xfdashboard_edit_box_get_secondary_action(XfdashboardEditBox *self);
void xfdashboard_edit_box_set_secondary_action(XfdashboardEditBox *self, XfdashboardEditBoxAction inAction);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_EDIT_BOX__ */
