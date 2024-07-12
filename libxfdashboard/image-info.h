/*
 * image-info: A special purpose boxed type to specify an icon or image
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

#ifndef __LIBXFDASHBOARD_IMAGE_INFO__
#define __LIBXFDASHBOARD_IMAGE_INFO__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <gdk/gdk.h>


G_BEGIN_DECLS

/* Public definitions */
/**
 * XfdashboardImageInfoImageType:
 * @XFDASHBOARD_IMAGE_INFO_TYPE_NONE: The image has no type and no content
 * @XFDASHBOARD_IMAGE_INFO_TYPE_ICON: The image content was created from a themed icon
 * @XFDASHBOARD_IMAGE_INFO_TYPE_FILE: The image content was created from a file
 * @XFDASHBOARD_IMAGE_INFO_TYPE_PIXBUF: The image content was created from a #GdkPixbuf
 *
 * Determines the type of content at #XfdashboardImageContent.
 */
typedef enum /*< prefix=XFDASHBOARD_IMAGE_INFO_TYPE >*/
{
	XFDASHBOARD_IMAGE_INFO_TYPE_NONE=0,
	XFDASHBOARD_IMAGE_INFO_TYPE_ICON,
	XFDASHBOARD_IMAGE_INFO_TYPE_FILE,
	XFDASHBOARD_IMAGE_INFO_TYPE_PIXBUF
} XfdashboardImageInfoImageType;


/* Object declaration (XfdashboardImageInfo) */
#define XFDASHBOARD_TYPE_IMAGE_INFO						(xfdashboard_image_info_get_type())

typedef struct _XfdashboardImageInfo					XfdashboardImageInfo;


/* Public API (XfdashboardImageInfo) */
GType xfdashboard_image_info_get_type(void) G_GNUC_CONST;

/* Creation functions */
XfdashboardImageInfo* xfdashboard_image_info_new(const gchar *inIconString);
XfdashboardImageInfo* xfdashboard_image_info_new_from_icon_name(const gchar *inIconName, gint inSize);
XfdashboardImageInfo* xfdashboard_image_info_new_from_path(const gchar *inPath);
XfdashboardImageInfo* xfdashboard_image_info_new_from_file(GFile *inFile);
XfdashboardImageInfo* xfdashboard_image_info_new_from_gicon(GIcon *inIcon, gint inSize);
XfdashboardImageInfo* xfdashboard_image_info_new_from_pixbuf(GdkPixbuf *inPixbuf);

XfdashboardImageInfo* xfdashboard_image_info_ref(XfdashboardImageInfo *self);
void xfdashboard_image_info_unref(XfdashboardImageInfo *self);

/* Image info functions */
XfdashboardImageInfoImageType xfdashboard_image_info_get_image_type(const XfdashboardImageInfo *self);
const gchar* xfdashboard_image_info_get_key(const XfdashboardImageInfo *self);
GIcon* xfdashboard_image_info_get_icon(const XfdashboardImageInfo *self);
gint xfdashboard_image_info_get_size(const XfdashboardImageInfo *self);

/* Utility functions */
gint xfdashboard_image_info_compare(XfdashboardImageInfo *inLeft, XfdashboardImageInfo *inRight);
gboolean xfdashboard_image_info_equal(XfdashboardImageInfo *inLeft, XfdashboardImageInfo *inRight);

const gchar* xfdashboard_image_info_to_string(XfdashboardImageInfo *self);
gboolean xfdashboard_image_info_parse_icon_string(const gchar *inIconString,
													gchar **outToken,
													gint *outSize,
													XfdashboardImageInfoImageType *outImageType,
													GError **outError);


/* Object declaration (XfdashboardParamSpecImageInfo) */
#define XFDASHBOARD_TYPE_PARAM_SPEC_IMAGE_INFO			(xfdashboard_param_spec_image_info_get_type())
#define XFDASHBOARD_PARAM_SPEC_IMAGE_INFO(pspec)		(G_TYPE_CHECK_INSTANCE_CAST((pspec), XFDASHBOARD_TYPE_PARAM_SPEC_IMAGE_INFO, XfdashboardParamSpecImageInfo))
#define XFDASHBOARD_IS_PARAM_SPEC_IMAGE_INFO(pspec)		(G_TYPE_CHECK_INSTANCE_TYPE((pspec), XFDASHBOARD_TYPE_PARAM_SPEC_IMAGE_INFO))

typedef struct _XfdashboardParamSpecImageInfo			XfdashboardParamSpecImageInfo;


/* Public API (XfdashboardParamSpecImageInfo) */
GType xfdashboard_param_spec_image_info_get_type(void);

/**
 * XFDASHBOARD_VALUE_HOLDS_IMAGE_INFO:
 * @x: a #GValue
 *
 * Evaluates to %TRUE if @x holds a #XfdashboardImageInfo<!-- -->.
 */
#define XFDASHBOARD_VALUE_HOLDS_IMAGE_INFO(x)			(G_VALUE_HOLDS((x), XFDASHBOARD_TYPE_IMAGE_INFO))

GParamSpec* xfdashboard_param_spec_image_info(const gchar *inName,
												const gchar *inNick,
												const gchar *inBlurb,
												GParamFlags inFlags);


/* IMPLEMENTATION: Public API (GValue) */

XfdashboardImageInfo* xfdashboard_value_get_image_info(const GValue *inValue);
void xfdashboard_value_set_image_info(GValue *ioValue, XfdashboardImageInfo *inImageInfo);

G_END_DECLS



/* Errors */
/**
 * XFDASHBOARD_IMAGE_INFO_ERROR:
 *
 * Error domain for image info errors.
 * Errors in this domain will be from the #XfdashboardImageInfoError enumeration.
 */
#define XFDASHBOARD_IMAGE_INFO_ERROR                               (xfdashboard_image_info_error_quark())

GQuark xfdashboard_image_info_error_quark(void);

/**
 * XfdashboardImageInfoError:
 * @XFDASHBOARD_IMAGE_INFO_ERROR_ERROR: A general image info error
 * @XFDASHBOARD_IMAGE_INFO_ERROR_PARSE_ERROR: The icon string is corrupt or
 *   malformend and cannot be parsed
 *
 * Error codes returned from image info parsers.
 */
typedef enum /*< prefix=XFDASHBOARD_IMAGE_INFO_ERROR >*/
{
	XFDASHBOARD_IMAGE_INFO_ERROR_ERROR,
	XFDASHBOARD_IMAGE_INFO_ERROR_PARSE_ERROR,
} XfdashboardImageInfoError;

#endif	/* __LIBXFDASHBOARD_IMAGE_INFO__ */
