/*
 * label: A widget representing a label and an icon (both optional)
 * 
 * Copyright 2012-2026 Stephan Haller <nomad@froevel.de>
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

#ifndef __LIBXFDASHBOARD_LABEL__
#define __LIBXFDASHBOARD_LABEL__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <gtk/gtk.h>

#include <libxfdashboard/actor.h>
#include <libxfdashboard/image-info.h>

G_BEGIN_DECLS

/* Public definitions */
/**
 * XfdashboardLabelStyle:
 * @XFDASHBOARD_LABEL_STYLE_TEXT: The widget will show only text labels.
 * @XFDASHBOARD_LABEL_STYLE_ICON: The widget will show only icons.
 * @XFDASHBOARD_LABEL_STYLE_BOTH: The widget will show both, text labels and icons.
 *
 * Determines the style of a label widget, e.g. text labels and icons.
 */
typedef enum /*< prefix=XFDASHBOARD_LABEL_STYLE >*/
{
	XFDASHBOARD_LABEL_STYLE_TEXT=0,
	XFDASHBOARD_LABEL_STYLE_ICON,
	XFDASHBOARD_LABEL_STYLE_BOTH
} XfdashboardLabelStyle;


/* Object declaration */
#define XFDASHBOARD_TYPE_LABEL					(xfdashboard_label_get_type())
#define XFDASHBOARD_LABEL(obj)					(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_LABEL, XfdashboardLabel))
#define XFDASHBOARD_IS_LABEL(obj)				(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_LABEL))
#define XFDASHBOARD_LABEL_CLASS(klass)			(G_TYPE_CHECK_CLASS_CAST((klass), XFDASHBOARD_TYPE_LABEL, XfdashboardLabelClass))
#define XFDASHBOARD_IS_LABEL_CLASS(klass)		(G_TYPE_CHECK_CLASS_TYPE((klass), XFDASHBOARD_TYPE_LABEL))
#define XFDASHBOARD_LABEL_GET_CLASS(obj)		(G_TYPE_INSTANCE_GET_CLASS((obj), XFDASHBOARD_TYPE_LABEL, XfdashboardLabelClass))

typedef struct _XfdashboardLabel				XfdashboardLabel;
typedef struct _XfdashboardLabelClass			XfdashboardLabelClass;
typedef struct _XfdashboardLabelPrivate			XfdashboardLabelPrivate;

/**
 * XfdashboardLabel:
 *
 * The #XfdashboardLabel structure contains only private data and
 * should be accessed using the provided API
 */
struct _XfdashboardLabel
{
	/*< private >*/
	/* Parent instance */
	XfdashboardActor			parent_instance;

	/* Private structure */
	XfdashboardLabelPrivate		*priv;
};

/**
 * XfdashboardLabelClass:
 *
 * The #XfdashboardLabelClass structure contains only private data
 */
struct _XfdashboardLabelClass
{
	/*< private >*/
	/* Parent class */
	XfdashboardActorClass		parent_class;

	/*< public >*/
	/* Virtual functions */
};


/* Public API */
GType xfdashboard_label_get_type(void) G_GNUC_CONST;

GtkWidget* xfdashboard_label_new(void);
GtkWidget* xfdashboard_label_new_with_text(const gchar *inText);
GtkWidget* xfdashboard_label_new_with_icon(XfdashboardImageInfo *inImageInfo);
GtkWidget* xfdashboard_label_new_full(const gchar *inText, XfdashboardImageInfo *inImageInfo);

/* General functions */
gint xfdashboard_label_get_spacing(XfdashboardLabel *self);
void xfdashboard_label_set_spacing(XfdashboardLabel *self, const gint inSpacing);

XfdashboardLabelStyle xfdashboard_label_get_style(XfdashboardLabel *self);
void xfdashboard_label_set_style(XfdashboardLabel *self, const XfdashboardLabelStyle inStyle);

/* Icon functions */
XfdashboardImageInfo* xfdashboard_label_get_icon(XfdashboardLabel *self);
void xfdashboard_label_set_icon(XfdashboardLabel *self, XfdashboardImageInfo *inImageInfo);

gint xfdashboard_label_get_icon_size(XfdashboardLabel *self);
void xfdashboard_label_set_icon_size(XfdashboardLabel *self, gint inSize);

gboolean xfdashboard_label_get_sync_icon_size(XfdashboardLabel *self);
void xfdashboard_label_set_sync_icon_size(XfdashboardLabel *self, gboolean inSync);

GtkPositionType xfdashboard_label_get_icon_position(XfdashboardLabel *self);
void xfdashboard_label_set_icon_position(XfdashboardLabel *self, const GtkPositionType inPosition);

GtkAlign xfdashboard_label_get_icon_align(XfdashboardLabel *self);
void xfdashboard_label_set_icon_align(XfdashboardLabel *self, const GtkAlign inAlign);

/* Label functions */
const gchar* xfdashboard_label_get_text(XfdashboardLabel *self);
void xfdashboard_label_set_text(XfdashboardLabel *self, const gchar *inMarkupText);
void xfdashboard_label_set_text_va(XfdashboardLabel *self, const gchar *inFormat, ...) G_GNUC_PRINTF(2, 3);

PangoFontDescription* xfdashboard_label_get_font(XfdashboardLabel *self);
void xfdashboard_label_set_font(XfdashboardLabel *self, PangoFontDescription *inFontDescription);

const GdkRGBA* xfdashboard_label_get_text_color(XfdashboardLabel *self);
void xfdashboard_label_set_text_color(XfdashboardLabel *self, const GdkRGBA *inColor);

PangoEllipsizeMode xfdashboard_label_get_ellipsize_mode(XfdashboardLabel *self);
void xfdashboard_label_set_ellipsize_mode(XfdashboardLabel *self, const PangoEllipsizeMode inMode);

gboolean xfdashboard_label_get_single_line_mode(XfdashboardLabel *self);
void xfdashboard_label_set_single_line_mode(XfdashboardLabel *self, const gboolean inSingleLine);

GtkJustification xfdashboard_label_get_text_justification(XfdashboardLabel *self);
void xfdashboard_label_set_text_justification(XfdashboardLabel *self, const GtkJustification inJustification);

GtkAlign xfdashboard_label_get_text_align(XfdashboardLabel *self);
void xfdashboard_label_set_text_align(XfdashboardLabel *self, const GtkAlign inAlign);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_LABEL__ */
