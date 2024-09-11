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

/**
 * SECTION:gradient-color
 * @short_description: Image info aboud icons, images and pixbufs
 * @include: libxfdashboard/libxfdashboard.h
 *
 * XfdashboardImageInfo is a boxed type that represents an icon from current
 * icon theme, an image from file or a pixbuf.
 *
 * It is mostly a result of parsing an icon string representation with
 * xfdashboard_image_info_new() or xfdashboard_image_info_parse_icon_string()
 * followed by one of the specific constructors like
 * xfdashboard_image_info_new_from_icon_name() or
 * xfdashboard_image_info_new_from_path().
 *
 * The #XfdashboardImageInfo boxed value is typically used to create contents of
 * type #XfdashboardImageContent, see xfdashboard_image_content_new().
 *
 * The icon string representation can be obtained with
 * xfdashboard_image_info_to_string(). 
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/image-info.h>

#include <glib/gi18n-lib.h>
#include <math.h>

#include <libxfdashboard/core.h>
#include <libxfdashboard/utils.h>


/* Forward declarions */
static void _xfdashboard_image_info_transform_from_string(const GValue *inSourceValue, GValue *ioDestValue);
static void _xfdashboard_image_info_transform_to_string(const GValue *inSourceValue, GValue *ioDestValue);


/* Define this boxed type in GObject system */
struct _XfdashboardImageInfo
{
	gint							refCount;
	XfdashboardImageInfoImageType	imageType;
	gchar							*key;
	gchar							*token;
	GIcon							*icon;
	gint							size;
};

G_DEFINE_BOXED_TYPE_WITH_CODE(XfdashboardImageInfo,
								xfdashboard_image_info,
								xfdashboard_image_info_ref,
								xfdashboard_image_info_unref,
								{
									/* Register GValue transformation functions not provided by Glib */
									g_value_register_transform_func(G_TYPE_STRING, g_define_type_id, _xfdashboard_image_info_transform_from_string);
									g_value_register_transform_func(g_define_type_id, G_TYPE_STRING, _xfdashboard_image_info_transform_to_string);
								} );


/* IMPLEMENTATION: Private variables and methods */

/* Transform string value to XfdashboardImageInfo value */
static void _xfdashboard_image_info_transform_from_string(const GValue *inSourceValue, GValue *ioDestValue)
{
	const gchar						*text;
	XfdashboardImageInfo			*imageInfo;

	g_return_if_fail(G_VALUE_HOLDS_STRING(inSourceValue));
	g_return_if_fail(XFDASHBOARD_VALUE_HOLDS_IMAGE_INFO(ioDestValue));

	imageInfo=NULL;

	/* If value contains a string, then parse it and create image info from it */
	text=g_value_get_string(inSourceValue);
	if(text) imageInfo=xfdashboard_image_info_new(text);

	/* Set tranformed value */
	g_value_set_boxed(ioDestValue, imageInfo);

	/* Release allocated resources */
	if(imageInfo) xfdashboard_image_info_unref(imageInfo);
}

/* Transform XfdashboardImageInfo value to string value */
static void _xfdashboard_image_info_transform_to_string(const GValue *inSourceValue, GValue *ioDestValue)
{
	XfdashboardImageInfo		*imageInfo;
	gchar						*text;

	g_return_if_fail(XFDASHBOARD_VALUE_HOLDS_IMAGE_INFO(inSourceValue));
	g_return_if_fail(G_VALUE_HOLDS_STRING(ioDestValue));

	/* Get image info from boxed type */
	imageInfo=g_value_get_boxed(inSourceValue);

	/* Get text representation for image info */
	text=xfdashboard_image_info_to_string(imageInfo);

	/* Set text representation at destination */
	g_value_set_string(ioDestValue, text);

	/* Release allocated resources */
	g_free(text);
}

/* Create a new uninitialized image info */
static XfdashboardImageInfo* _xfdashboard_image_info_new_empty(void)
{
	XfdashboardImageInfo		*self;

	/* Create a new empty image info which is invalid because it has no key,
	 * no image and no image type.
	 */ 
	self=g_new0(XfdashboardImageInfo, 1);
	self->refCount=1;
	self->imageType=XFDASHBOARD_IMAGE_INFO_TYPE_NONE;

	/* Return new empty image info */
	return(self);
}

/* Parse icon string into token and size */
static gboolean _xfdashboard_image_info_parse_token_size(const gchar *inIconString,
															gchar **outToken,
															gint *outSize,
															GError **outError)
{
	const gchar			*iter;
	gboolean			inQuote;
	gboolean			inEscape;
	gunichar			quoteChar;
	gunichar			c;
	GString				*stringToken;
	gchar				*iconToken;
	gint				iconSize;

	g_return_val_if_fail(inIconString && *inIconString, FALSE);
	g_return_val_if_fail(outError==NULL || *outError==NULL, FALSE);

	iconToken=NULL;
	iconSize=0;

	/* Split icon string representation into token and size (if available). The
	 * token may be quoted so we have to check for it too.
	 */
	iter=inIconString;
	inQuote=FALSE;
	inEscape=FALSE;
	stringToken=g_string_new(NULL);
	while(*iter)
	{
		/* Get currently iterated UTF-8 character */
		c=g_utf8_get_char_validated(iter, -1);

		/* If we escape flag not set, check character for quote characters,
		 * spaces etc., otherwise skip this character and unset escape flag.
		 */
		if(!inEscape)
		{
			/* Check if currently iterated character is an ending quote, i.e.
			 * the character matches the beginning quote character, or is it a
			 * beginning quote character or it is an escaped character (if not
			 * single quoted) or it is anything else which has to be appended
			 * to token.
			 */
			if(inQuote && c==quoteChar)
			{
				/* Character is an ending quote, so unset quote flag */
				inQuote=FALSE;
			}
				else if(!inQuote && (c=='\'' || c=='\"'))
				{
					/* Character is a beginning quote character, so set quote
					 * flags and remember the quote character to find ending
					 * quote character.
					 */
					inQuote=TRUE;
					quoteChar=c;
				}
				else if((!inQuote || quoteChar!='\'') && c=='\\')
				{
					/* The iterated character is an escape character */
					inEscape=TRUE;
				}
				else
				{
					/* Check if character is a space and quote flag is not set,
					 * then stop iterating as the seperator between icon and
					 * size was found.
					 */
					if(g_unichar_isspace(c) && !inQuote)
					{
						break;
					}

					/* Append currently iterated character to token string */
					stringToken=g_string_append_unichar(stringToken, c);
				}
		}
			else
			{
				/* Unset escape flag */
				inEscape=FALSE;

				/* Append currently iterated character to token string */
				stringToken=g_string_append_unichar(stringToken, c);
			}

		/* Move to next UTF-8 character in string */
		iter=g_utf8_next_char(iter);
	}

	/* If iterator stopped with escape flag set, the icon string is corrupt */
	if(inEscape)
	{
		/* Set error */
		g_set_error(outError,
						XFDASHBOARD_IMAGE_INFO_ERROR,
						XFDASHBOARD_IMAGE_INFO_ERROR_PARSE_ERROR,
						"Invalid icon string because of incomplete escape sequence");

		/* Release allocated resources */
		if(stringToken) g_string_free(stringToken, TRUE);

		/* Return FALSE for failure */
		return(FALSE);
	}

	/* If iterator stopped with quote flag set, the icon string is corrupt */
	if(inQuote)
	{
		/* Set error */
		g_set_error(outError,
						XFDASHBOARD_IMAGE_INFO_ERROR,
						XFDASHBOARD_IMAGE_INFO_ERROR_PARSE_ERROR,
						"Invalid icon string because of missing closing quote character");

		/* Release allocated resources */
		if(stringToken) g_string_free(stringToken, TRUE);

		/* Return FALSE for failure */
		return(FALSE);
	}

	/* If iterator did not stop at end of string, a size must follow. Convert
	 * remaining string into an integer.
	 */
	if(*iter)
	{
		gchar			*outNumberStringEnd;

		/* Try to convert string to number */
		iconSize=g_ascii_strtoll(iter, &outNumberStringEnd, 10);

		/* Check if invalid base was specified */
		if(errno==EINVAL)
		{
			/* Set error */
			g_set_error(outError,
							XFDASHBOARD_IMAGE_INFO_ERROR,
							XFDASHBOARD_IMAGE_INFO_ERROR_PARSE_ERROR,
							"Invalid icon string because of invalid base for number conversion");

			/* Release allocated resources */
			if(stringToken) g_string_free(stringToken, TRUE);

			/* Return FALSE for failure */
			return(FALSE);
		}

		/* Check if integer is out of range */
		if(errno==ERANGE)
		{
			/* Set error */
			g_set_error(outError,
							XFDASHBOARD_IMAGE_INFO_ERROR,
							XFDASHBOARD_IMAGE_INFO_ERROR_PARSE_ERROR,
							"Invalid icon string because number is out of range");

			/* Release allocated resources */
			if(stringToken) g_string_free(stringToken, TRUE);

			/* Return FALSE for failure */
			return(FALSE);
		}

		/* If converted integer resulted in zero check if end pointer has moved
		 * and does not match start pointer and points to a NULL byte (as
		 * NULL-terminated strings must be provided).
		 */
		if(iconSize==0 &&
			(outNumberStringEnd==iter || *outNumberStringEnd!=0))
		{
			/* Set error */
			g_set_error(outError,
							XFDASHBOARD_IMAGE_INFO_ERROR,
							XFDASHBOARD_IMAGE_INFO_ERROR_PARSE_ERROR,
							"Invalid icon string because conversion to number failed");

			/* Release allocated resources */
			if(stringToken) g_string_free(stringToken, TRUE);

			/* Return FALSE for failure */
			return(FALSE);
		}

		/* Check that icon size above zero */
		if(iconSize<=0)
		{
			/* Set error */
			g_set_error(outError,
							XFDASHBOARD_IMAGE_INFO_ERROR,
							XFDASHBOARD_IMAGE_INFO_ERROR_PARSE_ERROR,
							"Invalid icon string because size must be 1 or above");

			/* Release allocated resources */
			if(stringToken) g_string_free(stringToken, TRUE);

			/* Return FALSE for failure */
			return(FALSE);
		}
	}

	/* Get icon token */
	iconToken=g_string_free(stringToken, FALSE);

	/* Set up result */
	if(outToken) *outToken=g_strdup(iconToken);
	if(outSize) *outSize=iconSize;

	/* Release allocated resources but "stringToken" was already release when
	 * g_string_free() was called above.
	 */
	g_free(iconToken);

	/* Return TRUE for success */
	return(TRUE);
}


/* IMPLEMENTATION: Errors */

G_DEFINE_QUARK(xfdashboard-image-info-error-quark, xfdashboard_image_info_error);


/* IMPLEMENTATION: Public API */


/**
 * xfdashboard_image_info_new:
 * @inIconString: An icon string representation of a #XfdashboardImageInfo
 *
 * Creates an image info by parsing the string representation of an image info
 * as specified at @inIconString. This icon string can be retrieved from calling
 * xfdashboard_image_info_to_string().
 *
 * Returns: (transfer full): A newly created #XfdashboardImageInfo
 **/
XfdashboardImageInfo* xfdashboard_image_info_new(const gchar *inIconString)
{
	XfdashboardImageInfo				*self;
	gchar								*iconToken;
	gint								iconSize;
	XfdashboardImageInfoImageType		iconType;
	GIcon								*pixbuf;
	GError								*error;

	g_return_val_if_fail(inIconString && *inIconString, NULL);

	self=NULL;
	iconToken=NULL;
	iconSize=0;
	iconType=XFDASHBOARD_IMAGE_INFO_TYPE_NONE;
	pixbuf=NULL;
	error=NULL;

	/* Parse icon string representation into token, size and image type */
	if(!xfdashboard_image_info_parse_icon_string(inIconString, &iconToken, &iconSize, &iconType, &error))
	{
		g_critical("Failed to create image info for icon string '%20s': %s",
					inIconString,
					error ? error->message : "Unknown error");

		/* Release allocated resources */
		if(error) g_error_free(error);
		if(iconToken) g_free(iconToken);

		/* Return uninitialized image info */
		self=_xfdashboard_image_info_new_empty();
		return(self);
	}

	/* Depending on image type, set up image info */
	switch(iconType)
	{
		case XFDASHBOARD_IMAGE_INFO_TYPE_NONE:
			break;

		case XFDASHBOARD_IMAGE_INFO_TYPE_ICON:
			/* Create image info for icon */
			self=xfdashboard_image_info_new_from_icon_name(iconToken, iconSize);
			break;

		case XFDASHBOARD_IMAGE_INFO_TYPE_FILE:
			/* Create image info for file path */
			self=xfdashboard_image_info_new_from_path(iconToken);
			break;

		case XFDASHBOARD_IMAGE_INFO_TYPE_PIXBUF:
			/* Create pixbuf from serialized data */
			pixbuf=g_icon_new_for_string(inIconString+5, &error);
			if(!pixbuf || error)
			{
				/* Show error message */
				g_critical("Could not create image info for pixbuf: %s",
							(error && error->message) ? error->message : _("unknown error"));

				if(error) g_error_free(error);
			}
				else
				{
					/* Create image info for pixbuf */
					self=xfdashboard_image_info_new_from_pixbuf(GDK_PIXBUF(pixbuf));
				}

			/* Release allocated resources */
			if(pixbuf) g_object_unref(pixbuf);
			break;

		default:
			/* Show error */
			g_critical("Failed to create image info for unsupported image type %d", iconType);
			break;
	}

	/* If no image info was created, create an uninitialized one */
	if(!self) self=_xfdashboard_image_info_new_empty();

	/* Release allocated resources */
	if(iconToken) g_free(iconToken);

	/* Return created image info */
	return(self);
}

/**
 * xfdashboard_image_info_new_from_icon_name:
 * @inIconName: The icon name
 * @inSize: The size in pixels of icon
 *
 * Creates a new image info for a themed icon named @inIconName at size @inSize.
 *
 * Returns: (transfer full): A newly created #XfdashboardImageInfo
 */
XfdashboardImageInfo* xfdashboard_image_info_new_from_icon_name(const gchar *inIconName, gint inSize)
{
	XfdashboardImageInfo		*self;

	g_return_val_if_fail(inIconName && *inIconName, NULL);
	g_return_val_if_fail(inSize>0, NULL);

	/* Create image info */
	self=_xfdashboard_image_info_new_empty();

	/* Set up image info for icon from icon name and size */
	self->imageType=XFDASHBOARD_IMAGE_INFO_TYPE_ICON;
	self->key=g_strdup_printf("icon:%s@%d", inIconName, inSize);
	self->token=g_strdup(inIconName);
	self->icon=g_themed_icon_new(inIconName);
	self->size=inSize;

	/* Return newly created and set up image info */
	return(self);
}

/**
 * xfdashboard_image_info_new_from_path:
 * @inPath: A path to an image file
 *
 * Creates a new image info for an image at @inPath.
 *
 * Returns: (transfer full): A newly created #XfdashboardImageInfo
 */
XfdashboardImageInfo* xfdashboard_image_info_new_from_path(const gchar *inPath)
{
	XfdashboardImageInfo		*self;
	GFile						*file;
	gchar						*filePath;

	g_return_val_if_fail(inPath && *inPath, NULL);

	/* Create image info */
	self=_xfdashboard_image_info_new_empty();

	/* Get absolute file path for provided path. If provided path is a relative
	 * path, then create an absolute path by prefixing the relative path with
	 * the path of current theme. If provided path is an absolute path, copy it.
	 */
	if(!g_path_is_absolute(inPath))
	{
		XfdashboardTheme	*theme;

		/* Build absolute path from theme path and given relative path */
		theme=xfdashboard_core_get_theme(NULL);
		g_object_ref(theme);

		filePath=g_build_filename(xfdashboard_theme_get_path(theme),
									inPath,
									NULL);

		/* Release allocated resources */
		g_object_unref(theme);
	}
		else
		{
			filePath=g_strdup(inPath);
		}

	if(!filePath)
	{
		/* Show error message */
		g_critical("Could not resolve image at path '%s'", inPath);

		/* Return invalid image info as it was not set up yet */
		return(self);
	}

	/* Get file for path */
	file=g_file_new_for_path(filePath);
	if(!file)
	{
		/* Show error message */
		g_critical("Could not get file for image at path '%s' resolved to '%s'",
					inPath,
					filePath);

		/* Release allocated resources */
		if(filePath) g_free(filePath);

		/* Return invalid image info as it was not set up yet */
		return(self);
	}

	/* Set up image info for icon from file path */
	self->imageType=XFDASHBOARD_IMAGE_INFO_TYPE_FILE;
	self->key=g_strdup_printf("file:%s", filePath);
	self->token=g_strdup(inPath);
	self->icon=g_file_icon_new(file);
	self->size=0;

	/* Release allocated resources */
	if(file) g_object_unref(file);
	if(filePath) g_free(filePath);

	/* Return newly created and set up image info */
	return(self);
}

/**
 * xfdashboard_image_info_new_from_file:
 * @inFile: A #GFile to an image file
 *
 * Creates a new image info for an image at path provided in @inFile of type
 * #GFile.
 *
 * Returns: (transfer full): A newly created #XfdashboardImageInfo
 */
XfdashboardImageInfo* xfdashboard_image_info_new_from_file(GFile *inFile)
{
	XfdashboardImageInfo		*self;
	gchar						*filePath;
	XfdashboardTheme			*theme;
	GFile						*themeFile;

	g_return_val_if_fail(G_IS_FILE(inFile), NULL);

	/* Take reference on file object to keep it alive */
	g_object_ref(inFile);

	/* Create image info */
	self=_xfdashboard_image_info_new_empty();

	/* Check if file is a relative file to path of current theme and if it is,
	 * get relative path to create key. Otheriwse get path from provided file
	 * object to create key.
	 */
	theme=xfdashboard_core_get_theme(NULL);
	g_object_ref(theme);

	themeFile=g_file_new_for_path(xfdashboard_theme_get_path(theme));
	filePath=g_file_get_relative_path(themeFile, inFile);
	if(!filePath)
	{
		/* Get full path from provided file object as it is no child of
		 * theme's path.
		 */
		filePath=g_file_get_path(inFile);
	}

	g_object_unref(theme);

	if(!filePath)
	{
		/* Show error message */
		g_critical("Could not get path of file");

		/* Release taken extra reference on file object */
		g_object_unref(inFile);

		/* Return invalid image info as it was not set up yet */
		return(self);
	}

	/* Set up image info for icon from file path */
	self->imageType=XFDASHBOARD_IMAGE_INFO_TYPE_FILE;
	self->key=g_strdup_printf("file:%s", filePath);
	self->token=g_strdup(filePath);
	self->icon=g_file_icon_new(inFile);
	self->size=0;

	/* Release allocated resources */
	if(filePath) g_free(filePath);

	/* Release taken extra reference on file object */
	g_object_unref(inFile);

	/* Return newly created and set up image info */
	return(self);
}

/**
 * xfdashboard_image_info_new_from_gicon:
 * @inIcon: A #GIcon of an image
 * @inSize: The size in pixels for themed icon or -1
 *
 * Creates a new image info from a #GIcon at @inIcon.
 *
 * If @inIcon is a themed icon then an image info for themed icon is created and
 * the size @inSize will be set as icon size. In this case the size must be
 * greater than zero.
 *
 * If @inIcon is a file icon then an image info for a file is created and the
 * size is ignored.
 *
 * If @inIcon is a pixbuf then an image info for a pixbuf is created and the
 * size is ignored.
 *
 * The size at @inSize can be set to -1 if the size is unknown but no image info
 * for themed icons can be created as it needs a size greater than zero.
 *
 * Returns: (transfer full): A newly created #XfdashboardImageInfo
 */
XfdashboardImageInfo* xfdashboard_image_info_new_from_gicon(GIcon *inIcon, gint inSize)
{
	XfdashboardImageInfo		*self;

	g_return_val_if_fail(G_IS_ICON(inIcon), NULL);
	g_return_val_if_fail(inSize==-1 || inSize>0, NULL);

	/* Create image info */
	self=_xfdashboard_image_info_new_empty();

	/* If GIcon is a themed icon, check if size is valid and set up for image
	 * type 'icon'.
	 */
	if(G_IS_THEMED_ICON(inIcon))
	{
		const gchar* const		*iconNames;
		gchar					*token;

		/* Check for valid size */
		if(inSize<0)
		{
			/* Show error */
			g_critical("Could not create image info from GIcon of type %s because size %d is invalid",
						G_OBJECT_TYPE_NAME(inIcon),
						inSize);

			/* Return invalid image info as it was not set up yet */
			return(self);
		}

		/* Get icon names from themed icon to build key and token */
		iconNames=g_themed_icon_get_names(G_THEMED_ICON(inIcon));

		/* Build token */
		token=g_strjoinv(" ", (gchar**)iconNames);

		/* Set up image info for icon from icon name(s) and size */
		self->imageType=XFDASHBOARD_IMAGE_INFO_TYPE_ICON;
		self->key=g_strdup_printf("icon:%s@%d", token, inSize);
		self->token=g_strdup(iconNames[0]);
		self->size=inSize;
		self->icon=g_object_ref(inIcon);

		/* Release allocated resources */
		if(token) g_free(token);

		/* Return newly created and set up image info */
		return(self);
	}

	/* If GIcon is a file icon, set up for image type 'file' */
	if(G_IS_FILE_ICON(inIcon))
	{
		GFile					*fileIcon;
		gchar					*filePath;
		XfdashboardTheme		*theme;
		GFile					*themeFile;

		/* Get file path of file icon */
		fileIcon=g_file_icon_get_file(G_FILE_ICON(inIcon));

		/* Take reference on file object to keep it alive */
		g_object_ref(fileIcon);

		/* Check if file is a relative file to path of current theme and if it is,
		 * get relative path to create key. Otheriwse get path from provided file
		 * object to create key.
		 */
		theme=xfdashboard_core_get_theme(NULL);
		g_object_ref(theme);

		themeFile=g_file_new_for_path(xfdashboard_theme_get_path(theme));
		filePath=g_file_get_relative_path(themeFile, fileIcon);
		if(!filePath)
		{
			/* Get full path from provided file object as it is no child of
			 * theme's path.
			 */
			filePath=g_file_get_path(fileIcon);
		}

		g_object_unref(theme);

		if(!filePath)
		{
			/* Show error message */
			g_critical("Could not create image info from GIcon of type %s because could not get path of file",
						G_OBJECT_TYPE_NAME(inIcon));

			/* Release taken extra reference on file object */
			g_object_unref(fileIcon);

			/* Return invalid image info as it was not set up yet */
			return(self);
		}

		/* Set up image info for icon from file path */
		self->imageType=XFDASHBOARD_IMAGE_INFO_TYPE_FILE;
		self->key=g_strdup_printf("file:%s", filePath);
		self->token=g_strdup(filePath);
		self->icon=g_object_ref(inIcon);
		self->size=0;

		/* Release allocated resources */
		if(filePath) g_free(filePath);

		/* Release taken extra reference on file object */
		g_object_unref(fileIcon);

		/* Return newly created and set up image info */
		return(self);
	}

	/* If GIcon is a pixbuf, set up for image type 'pixbuf' */
	if(GDK_IS_PIXBUF(inIcon))
	{
		gchar					*serialized;

		/* Convert pixbuf to string for token */
		serialized=g_icon_to_string(inIcon);

		/* Set up image info for icon from pixbuf */
		self->imageType=XFDASHBOARD_IMAGE_INFO_TYPE_PIXBUF;
		self->key=g_strdup_printf("pixbuf:%u", g_icon_hash(inIcon));
		self->token=g_strdup_printf("data:%s", serialized);
		self->icon=G_ICON(g_object_ref(inIcon));
		self->size=0;

		/* Release allocated resources */
		if(serialized) g_free(serialized);
	}

	/* If we get here, return invalid image info as it was not set up as the
	 * GIcon class type is not supported.
	 */
	g_critical("Could not create image info from unsupported GIcon of type %s",
				G_OBJECT_TYPE_NAME(inIcon));
	return(self);
}

/**
 * xfdashboard_image_info_new_from_pixbuf:
 * @inPixbuf: A #GdkPixbuf of an image
 *
 * Creates a new image info for a pixbuf at @inPixbuf.
 *
 * Returns: (transfer full): A newly created #XfdashboardImageInfo
 */
XfdashboardImageInfo* xfdashboard_image_info_new_from_pixbuf(GdkPixbuf *inPixbuf)
{
	XfdashboardImageInfo		*self;
	gchar						*serialized;

	g_return_val_if_fail(GDK_IS_PIXBUF(inPixbuf), NULL);

	/* Create image info */
	self=_xfdashboard_image_info_new_empty();

	/* Convert pixbuf to string for token */
	serialized=g_icon_to_string(G_ICON(inPixbuf));

	/* Set up image info for icon from pixbuf */
	self->imageType=XFDASHBOARD_IMAGE_INFO_TYPE_PIXBUF;
	self->key=g_strdup_printf("pixbuf:%u", g_icon_hash(G_ICON(inPixbuf)));
	self->token=g_strdup_printf("data:%s", serialized);
	self->icon=G_ICON(g_object_ref(inPixbuf));
	self->size=0;

	/* Release allocated resources */
	if(serialized) g_free(serialized);

	/* Return newly created and set up image info */
	return(self);
}

/**
 * xfdashboard_image_info_ref:
 * @self: A #XfdashboardImageInfo
 *
 * Increments the reference count on @self.
 *
 * Returns: (transfer full): The #XfdashboardImageInfo referenced.
 */
XfdashboardImageInfo* xfdashboard_image_info_ref(XfdashboardImageInfo *self)
{
	g_return_val_if_fail(self, NULL);

	/* Increase reference counter */
	self->refCount++;

	/* Return the boxed type with incresed reference counter */
	return(self);
}

/**
 * xfdashboard_image_info_unref:
 * @self: A #XfdashboardImageInfo
 *
 * Decrements the reference count on @self and frees the memory allocated by
 * @self if reference counter reaches zero.
 */
void xfdashboard_image_info_unref(XfdashboardImageInfo *self)
{
	g_return_if_fail(self);

	/* Decrease reference counter */
	self->refCount--;

	/* Return here and do not free memory and allocated resource if reference
	 * counter is above zero.
	 */
	if(self->refCount>0) return;

	/* Release memory of boxed type and its allocated resources */
	if(self->key)
	{
		g_free(self->key);
		self->key=NULL;
	}

	if(self->token)
	{
		g_free(self->token);
		self->token=NULL;
	}

	if(self->icon)
	{
		g_object_unref(self->icon);
		self->icon=NULL;
	}

	g_free(self);
}

/**
 * xfdashboard_image_info_get_type:
 * @self: A #XfdashboardImageInfo
 *
 * Gets the type of image at @self.
 *
 * Returns: The key
 */
XfdashboardImageInfoImageType xfdashboard_image_info_get_image_type(const XfdashboardImageInfo *self)
{
	g_return_val_if_fail(self, XFDASHBOARD_IMAGE_INFO_TYPE_NONE);

	return(self->imageType);
}

/**
 * xfdashboard_image_info_get_key:
 * @self: A #XfdashboardImageInfo
 *
 * Gets the hashing key of @self.
 *
 * Returns: (nullable) (transfer none): The key
 */
const gchar* xfdashboard_image_info_get_key(const XfdashboardImageInfo *self)
{
	g_return_val_if_fail(self, NULL);

	return(self->key);
}

/**
 * xfdashboard_image_info_get_icon:
 * @self: A #XfdashboardImageInfo
 *
 * Gets the #GIcon of @self.
 *
 * Returns: (transfer none): The icon of type #GIcon
 */
GIcon* xfdashboard_image_info_get_icon(const XfdashboardImageInfo *self)
{
	g_return_val_if_fail(self, NULL);

	return(self->icon);
}

/**
 * xfdashboard_image_info_get_size:
 * @self: A #XfdashboardImageInfo
 *
 * Gets the size of @self if image type is an icon. For all other image type a
 * size of 0 pixels will be returned.
 *
 * Returns: The size of image info
 */
gint xfdashboard_image_info_get_size(const XfdashboardImageInfo *self)
{
	g_return_val_if_fail(self, 0);

	return(self->size);
}

/**
 * xfdashboard_image_info_compare:
 * @inLeft: A #XfdashboardImageInfo
 * @inRight: A #XfdashboardImageInfo
 *
 * Compares the #XfdashboardImageInfo at @inLeft and @inRight and returns 0
 * if both are equal. If both do not match, a negative value will be returned
 * if @inLeft is the "smaller" one and a positive value if @inRight is
 * the "smaller" one.
 *
 * Returns: 0 if both are equal, a negative value if @inLeft is "smaller" and
 *   a positive value if @inRight is smaller.
 */
gint xfdashboard_image_info_compare(XfdashboardImageInfo *inLeft, XfdashboardImageInfo *inRight)
{
	gint					result;

	/* Check if both image infos are provided */
	if(!inLeft)
	{
		return(!inRight ? 0 : -1);
	}

	if(!inRight) return(1);

	/* Check if both have the same key */
	result=g_strcmp0(inLeft->key, inRight->key);
	if(result!=0) return(result);

	/* If we get here, both colors are equal, so return 0 */
	return(0);
}

/**
 * xfdashboard_image_info_equal:
 * @inLeft: A #XfdashboardImageInfo
 * @inRight: A #XfdashboardImageInfo
 *
 * Compares the #XfdashboardImageInfo at @inLeft and @inRight and returns %TRUE
 * if both are equal. If both do not match, %FALSE will be returned.
 *
 * Returns: %TRUE if both colors are equal, otherwise %FALSE.
 */
gboolean xfdashboard_image_info_equal(XfdashboardImageInfo *inLeft, XfdashboardImageInfo *inRight)
{
	return(xfdashboard_image_info_compare(inLeft, inRight)==0 ? TRUE : FALSE);
}

/**
 * xfdashboard_image_info_to_string:
 * @self: A #XfdashboardImageInfo
 *
 * Creates a string representation of an image info at @self which can be used
 * to recreate an image info with xfdashboard_image_info_new().
 *
 * Returns: (nullable) (transfer full): A string for image info or %NULL in case
 *   of errors. The caller is responsible to free returned string with g_free().
 **/
gchar* xfdashboard_image_info_to_string(XfdashboardImageInfo *self)
{
	GString			*str;
	gchar			*iter;
	gunichar		c;
	gboolean		doQuote;

	g_return_val_if_fail(self, NULL);
	g_return_val_if_fail(self->token, NULL);

	/* Initialize empty string */
	str=g_string_new(NULL);

	/* If token contains any spaces, quote token */
	doQuote=FALSE;
	iter=self->token;
	while(iter && *iter && !doQuote)
	{
		/* Get currently iterated UTF-8 character */
		c=g_utf8_get_char_validated(iter, -1);

		/* If currently iterated UTF-8 character is a space, set flag to quote
		 * token and stop iterating.
		 */
		if(g_unichar_isspace(c))
		{
			doQuote=TRUE;
			break;
		}

		/* Move to next UTF-8 character in string */
		iter=g_utf8_next_char(iter);
	}

	if(doQuote) str=g_string_append(str, "\"");
	str=g_string_append(str, self->token);
	if(doQuote) str=g_string_append(str, "\"");

	/* If size is not zero, append it to string */
	if(self->size>0)
	{
		g_string_append_printf(str, " %d", self->size);
	}

	/* Return text representation */
	return(g_string_free(str, FALSE));
}


/* IMPLEMENTATION: Private variables and methods (XfdashboardParamSpecImageInfo) */

struct _XfdashboardParamSpecImageInfo
{
	/*< private >*/
	GParamSpec						parent_instance;

	/*< public >*/
	XfdashboardImageInfo				*defaultValue;
};

/* Initialize param spec for XfdashboardImageInfo */
static void _xfdashboard_param_spec_image_info_init(GParamSpec *inParamSpec)
{
	XfdashboardParamSpecImageInfo	*spec=XFDASHBOARD_PARAM_SPEC_IMAGE_INFO(inParamSpec);

	spec->defaultValue=NULL;
}

/* Finalize param spec for XfdashboardImageInfo */
static void _xfdashboard_param_spec_image_info_finalize(GParamSpec *inParamSpec)
{
	XfdashboardParamSpecImageInfo	*spec=XFDASHBOARD_PARAM_SPEC_IMAGE_INFO(inParamSpec);

	if(spec->defaultValue)
	{
		xfdashboard_image_info_unref(spec->defaultValue);
		spec->defaultValue=NULL;
	}
}

/* Set default value of param spec for XfdashboardImageInfo at GValue */
static void _xfdashboard_param_spec_image_info_set_default(GParamSpec *inParamSpec,
															GValue *outValue)
{
	XfdashboardParamSpecImageInfo	*spec=XFDASHBOARD_PARAM_SPEC_IMAGE_INFO(inParamSpec);

	xfdashboard_value_set_image_info(outValue, spec->defaultValue);
}

/* Compare value of two param specs for XfdashboardImageInfo */
static gint _xfdashboard_param_spec_image_info_compare(GParamSpec *inParamSpec,
														const GValue *inLeft,
														const GValue *inRight)
{
	XfdashboardImageInfo		*iconLeft=g_value_get_boxed(inLeft);
	XfdashboardImageInfo		*iconRight=g_value_get_boxed(inRight);

	return(xfdashboard_image_info_compare(iconLeft, iconRight));
}


/* IMPLEMENTATION: Public API (XfdashboardParamSpecImageInfo) */

/**
 * xfdashboard_param_spec_image_info_get_type: (skip)
 *
 * Registers #XfdashboardParamSpecImageInfo to param spec type system.
 */
GType xfdashboard_param_spec_image_info_get_type(void)
{
	static GType					type=0;

	if(G_UNLIKELY(type==0))
	{
		const GParamSpecTypeInfo	typeInfo=
			{
				sizeof(XfdashboardParamSpecImageInfo),
				16,
				_xfdashboard_param_spec_image_info_init,
				XFDASHBOARD_TYPE_IMAGE_INFO,
				_xfdashboard_param_spec_image_info_finalize,
				_xfdashboard_param_spec_image_info_set_default,
				NULL,
				_xfdashboard_param_spec_image_info_compare,
			};

		type=g_param_type_register_static(g_intern_static_string("XfdashboardParamSpecImageInfo"), &typeInfo);
	}

	return(type);
}

/**
 * xfdashboard_param_spec_image_info: (skip)
 * @inName: Name of property
 * @inNick: Short name
 * @inBlurb: Description (can be translatable)
 * @inFlags: Flags for the param spec
 *
 * Creates a #GParamSpec for properties using #XfdashboardImageInfo.
 *
 * Return value: the newly created #GParamSpec
 */
GParamSpec* xfdashboard_param_spec_image_info(const gchar *inName,
												const gchar *inNick,
												const gchar *inBlurb,
												GParamFlags inFlags)
{
	XfdashboardParamSpecImageInfo		*spec;

	spec=g_param_spec_internal(XFDASHBOARD_TYPE_PARAM_SPEC_IMAGE_INFO,
								inName,
								inNick,
								inBlurb,
								inFlags);

	return(G_PARAM_SPEC(spec));
}


/* IMPLEMENTATION: Public API (GValue) */

/**
 * xfdashboard_value_get_image_info:
 * @inValue: a #GValue initialized to #XFDASHBOARD_TYPE_IMAGE_INFO
 *
 * Gets the #XfdashboardImageInfo contained in @inValue.
 *
 * Return value: (transfer none): The #XfdashboardImageInfo inside the passed
 *   #GValue at @inValue
 */
XfdashboardImageInfo* xfdashboard_value_get_image_info(const GValue *inValue)
{
	g_return_val_if_fail(XFDASHBOARD_VALUE_HOLDS_IMAGE_INFO(inValue), NULL);

	return(g_value_get_boxed(inValue));
}

/**
 * xfdashboard_value_set_image_info:
 * @ioValue: a #GValue initialized to #XFDASHBOARD_TYPE_IMAGE_INFO
 * @inImageInfo: the #XfdashboardImageInfo to set
 *
 * Sets @ioValue to @inImageInfo.
 */
void xfdashboard_value_set_image_info(GValue *ioValue, XfdashboardImageInfo *inImageInfo)
{
	g_return_if_fail(XFDASHBOARD_VALUE_HOLDS_IMAGE_INFO(ioValue));

	g_value_set_boxed(ioValue, inImageInfo);
}

/**
 * xfdashboard_image_info_parse_icon_string:
 * @inIconString: A string representation of a #XfdashboardImageInfo
 * @outError: A return location for a #GError or %NULL
 *
 * Parses the icon string at @inIconString and returns the icon name or file
 * name as token at @outToken (if not %NULL), the size at @outSize (if not %NULL)
 * and the determined image type at @outImageType (if not %NULL).
 *
 * The icon string has the following syntax:
 *
 * |[<!-- language="text" -->
 * <ICON-NAME/FILE-NAME/data:...> [<SIZE IN PIXELS>]
 * ]|
 *
 * If a themed icon of current theme icon should be used, then ICON-NAME and
 * SIZE must be given in icon string.
 *
 * If an absolute file path is provided as FILE-NAME then this file is used and
 * no size must be given.
 *
 * If a relateive file path is provided as FILE-NAME then the path to current
 * theme is prepended to the file name to get the absolute file path and then
 * this file is used and no size must be given.
 *
 * If a string prefixed with "data:" is provided, then the remaining string
 * is interpreted as raw image data and the resulting pixbuf is used and no size
 * must be given.
 *
 * The icon string can be retrieved by calling xfdashboard_image_info_to_string().
 *
 * Returns: %TRUE if icon string could be parsed successfully, otherwise %FALSE
 **/
gboolean xfdashboard_image_info_parse_icon_string(const gchar *inIconString,
													gchar **outToken,
													gint *outSize,
													XfdashboardImageInfoImageType *outImageType,
													GError **outError)
{
	gchar								*iconToken;
	gint								iconTokenOffset;
	gint								iconSize;
	XfdashboardImageInfoImageType		imageType;
	GError								*error;

	g_return_val_if_fail(inIconString && *inIconString, FALSE);
	g_return_val_if_fail(outError==NULL || *outError==NULL, FALSE);

	iconToken=NULL;
	iconTokenOffset=0;
	iconSize=0;
	imageType=XFDASHBOARD_IMAGE_INFO_TYPE_NONE;
	error=NULL;

	/* Split string representation into token and size */
	if(!_xfdashboard_image_info_parse_token_size(inIconString, &iconToken, &iconSize, &error))
	{
		g_propagate_error(outError, error);
		return(FALSE);
	}

	/* Check if icon token begins with "data:" then it is a pixbuf */
	if(g_str_has_prefix(iconToken, "data:"))
	{
		/* Adjust offset to remove prefix "data:" in icon token at result */
		iconTokenOffset=5;

		/* Set image type */
		imageType=XFDASHBOARD_IMAGE_INFO_TYPE_PIXBUF;
	}
		/* Otherwise check if icon token is an absolute path then it's a file */
		else if(g_path_is_absolute(iconToken))
		{
			/* Set image type */
			imageType=XFDASHBOARD_IMAGE_INFO_TYPE_FILE;
		}
		/* Otherwise it may be a relative path to an existing file in the path
		 * of current theme or an icon name.
		 */
		else
		{
			XfdashboardTheme			*theme;
			gchar						*filePath;

			/* Check if icon token is a relative path to an existing file in the
			 * path of current theme. If this file exists, then it is a file.
			 * If file does not exist, we assume it is an icon.
			 */
			theme=xfdashboard_core_get_theme(NULL);
			g_object_ref(theme);

			filePath=g_build_filename(xfdashboard_theme_get_path(theme), iconToken, NULL);

			if(g_file_test(filePath, G_FILE_TEST_EXISTS)) imageType=XFDASHBOARD_IMAGE_INFO_TYPE_FILE;
				else imageType=XFDASHBOARD_IMAGE_INFO_TYPE_ICON;

			/* Release allocated resources */
			if(theme) g_object_unref(theme);
			if(filePath) g_free(filePath);
		}

	/* Set up parse result */
	if(outToken) *outToken=g_strdup(iconToken+iconTokenOffset);
	if(outSize) *outSize=iconSize;
	if(outImageType) *outImageType=imageType;

	/* Release allocated resources */
	if(iconToken) g_free(iconToken);

	/* Return TRUE for success */
	return(TRUE);
}
