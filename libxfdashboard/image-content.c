/*
 * image-content: An asynchronous loaded and cached image content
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
 * SECTION:image-content
 * @short_description: A content to display icons and images
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardImageContent is a #XfdashboardContent to delegate painting
 * the content of an icon or an image.
 *
 * Multiple widgets can use the same #XfdashboardImageContent instance,
 * in order to share resources.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/image-content.h>

#include <glib/gi18n-lib.h>
#include <gtk/gtk.h>
#include <math.h>

#include <libxfdashboard/core.h>
#include <libxfdashboard/enums.h>
#include <libxfdashboard/stylable.h>
#include <libxfdashboard/debug.h>


/* Define this class in GObject system */
static void _xfdashboard_image_content_content_iface_init(XfdashboardContentInterface *iface);
static void _xfdashboard_image_content_stylable_iface_init(XfdashboardStylableInterface *iface);

struct _XfdashboardImageContentPrivate
{
	/* Properties related */
	XfdashboardImageContentLoadingState		loadState;

	/* Instance related */
	XfdashboardImageInfo					*imageInfo;
	GdkTexture								*texture;
};

G_DEFINE_TYPE_WITH_CODE(XfdashboardImageContent,
						xfdashboard_image_content,
						G_TYPE_OBJECT,
						G_ADD_PRIVATE(XfdashboardImageContent)
						G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_CONTENT, _xfdashboard_image_content_content_iface_init)
						G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_STYLABLE, _xfdashboard_image_content_stylable_iface_init))

/* Properties */
enum
{
	PROP_0,

	PROP_IMAGE_INFO,
	PROP_LOADING_STATE,

	/* Overriden properties of interface: XfdashboardStylable */
	PROP_STYLE_CLASSES,
	PROP_STYLE_PSEUDO_CLASSES,

	PROP_LAST
};

static GParamSpec* XfdashboardImageContentProperties[PROP_LAST]={ 0, };

/* Signals */
enum
{
	SIGNAL_LOADED,
	SIGNAL_LOADING_FAILED,

	SIGNAL_LAST
};

static guint XfdashboardImageContentSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

#define XFDASHBOARD_IMAGE_CONTENT_EMPTY_IMAGE_KEY					"empty:none"
#define XFDASHBOARD_IMAGE_CONTENT_DEFAULT_FALLBACK_ICON_NAME		"image-missing"

/* The global cache for image contents and the core 'shutdown' signal handler ID
 * to clean up cache.
 */
static GHashTable*	_xfdashboard_image_content_cache=NULL;
static guint		_xfdashboard_image_content_cache_shutdownSignalID=0;

/* Convenient function to retrieve key from image info and setting static
 * "emtpy" key for image infos without a key, i.e. empty images.
 */
static const gchar* _xfdashboard_image_content_get_key_from_info(XfdashboardImageInfo *inImageInfo)
{
	const gchar							*key;

	g_return_val_if_fail(inImageInfo, NULL);

	/* Get key from image info but use a static "emtpy" key for image infos
	 * without a key, i.e. empty images.
	 */
	key=xfdashboard_image_info_get_key(inImageInfo);
	if(!key) key=XFDASHBOARD_IMAGE_CONTENT_EMPTY_IMAGE_KEY;

	/* Return key */
	return(key);
}

/* Destroy cache hashtable */
static void _xfdashboard_image_content_destroy_cache(XfdashboardCore *inCore, gpointer inUserData)
{
	gint						cacheSize;

	/* Only an existing cache can be destroyed */
	if(!_xfdashboard_image_content_cache) return;

	/* Disconnect application "shutdown" signal handler */
	g_signal_handler_disconnect(inCore, _xfdashboard_image_content_cache_shutdownSignalID);
	_xfdashboard_image_content_cache_shutdownSignalID=0;

	/* Destroy cache hashtable */
	cacheSize=g_hash_table_size(_xfdashboard_image_content_cache);
	if(cacheSize>0) g_warning("Destroying image cache still containing %d images.", cacheSize);
#ifdef DEBUG
	if(cacheSize>0)
	{
		GHashTableIter						iter;
		gpointer							hashKey, hashValue;
		const gchar							*key;
		XfdashboardImageContent				*content;

		g_hash_table_iter_init(&iter, _xfdashboard_image_content_cache);
		while(g_hash_table_iter_next (&iter, &hashKey, &hashValue))
		{
			key=(const gchar*)hashKey;
			content=XFDASHBOARD_IMAGE_CONTENT(hashValue);
			g_print("Image content in cache while destroying: Item %s@%p for key '%s'\n",
						G_OBJECT_TYPE_NAME(content), content,
						key);
		}
	}
#endif

	XFDASHBOARD_DEBUG(NULL, IMAGES, "Destroying image cache hashtable");
	g_hash_table_destroy(_xfdashboard_image_content_cache);
	_xfdashboard_image_content_cache=NULL;
}

/* Create cache hashtable if not already set up */
static void _xfdashboard_image_content_create_cache(void)
{
	XfdashboardCore				*core;

	/* Check if cache was already set up and return */
	if(_xfdashboard_image_content_cache) return;

	/* Create create hashtable */
	_xfdashboard_image_content_cache=g_hash_table_new(g_str_hash, g_str_equal);
	XFDASHBOARD_DEBUG(NULL, IMAGES, "Created image cache hashtable");

	/* Connect to "shutdown" signal of core to clean up hashtable */
	core=xfdashboard_core_get_default();
	_xfdashboard_image_content_cache_shutdownSignalID=
		g_signal_connect_after(core,
								"shutdown",
								G_CALLBACK(_xfdashboard_image_content_destroy_cache),
								NULL);
}

/* Get image from cache if available and take extra reference */
static XfdashboardImageContent* _xfdashboard_image_content_get_cached_image(const gchar *inKey)
{
	XfdashboardImageContent		*image;

	/* If no key is given the image is not stored */
	if(!inKey || *inKey==0) return(NULL);

	/* If we have no hash table, no image is cached */
	if(!_xfdashboard_image_content_cache) return(NULL);

	/* Lookup key in cache and return image if found */
	if(!g_hash_table_contains(_xfdashboard_image_content_cache, inKey)) return(NULL);

	/* Get loaded image and reference it */
	image=XFDASHBOARD_IMAGE_CONTENT(g_hash_table_lookup(_xfdashboard_image_content_cache, inKey));
	g_object_ref(image);
	XFDASHBOARD_DEBUG(image, IMAGES,
						"Using cached image with key '%s' for '%s' - ref-count is now %d" ,
						_xfdashboard_image_content_get_key_from_info(image->priv->imageInfo),
						inKey,
						G_OBJECT(image)->ref_count);

	return(image);
}

/* Add image to cache */
static void _xfdashboard_image_content_add_to_cache(XfdashboardImageContent *self)
{
	XfdashboardImageContentPrivate		*priv;
	const gchar							*key;

	g_return_if_fail(XFDASHBOARD_IS_IMAGE_CONTENT(self));

	priv=self->priv;

	/* An image info must exist */
	if(!priv->imageInfo)
	{
		g_critical("Image content has no image info, cannot add to cache");
		return;
	}

	/* Create cache hashtable, if not available */
	if(!_xfdashboard_image_content_cache) _xfdashboard_image_content_create_cache();

	/* Get key from image info */
	key=_xfdashboard_image_content_get_key_from_info(priv->imageInfo);

	/* Store image in cache */
	if(g_hash_table_contains(_xfdashboard_image_content_cache, key))
	{
		XfdashboardContent				*content;

		g_critical("An image with key '%s' is already cache and will be replaced.", key);

		/* Unreference current cached image */
		content=XFDASHBOARD_CONTENT(g_hash_table_lookup(_xfdashboard_image_content_cache, key));
		if(content)
		{
			g_object_unref(content);
			XFDASHBOARD_DEBUG(self, IMAGES,
								"Replacing image with key '%s' which had ref-count %u",
								key,
								G_OBJECT(content)->ref_count);
		}
	}

	/* Store new image in cache */
	g_hash_table_insert(_xfdashboard_image_content_cache, (gpointer)key, self);
	XFDASHBOARD_DEBUG(self, IMAGES,
						"Added image with key '%s' with ref-count %d",
						key,
						G_OBJECT(self)->ref_count);
}

/* Remove image from cache */
static void _xfdashboard_image_content_remove_from_cache(XfdashboardImageContent *self)
{
	XfdashboardImageContentPrivate		*priv;
	const gchar							*key;

	g_return_if_fail(XFDASHBOARD_IS_IMAGE_CONTENT(self));

	priv=self->priv;

	/* Cannot remove image, if cache was not set up yet */
	if(!_xfdashboard_image_content_cache) return;

	/* Get key from image info */
	key=_xfdashboard_image_content_get_key_from_info(priv->imageInfo);

	/* Remove from cache */
	XFDASHBOARD_DEBUG(self, IMAGES,
						"Removing image with key '%s' with ref-count %d",
						key,
						G_OBJECT(self)->ref_count);
	g_hash_table_remove(_xfdashboard_image_content_cache, key);
}

/* Set texture at image content (but do not take a reference on the texture,
 * just set it) and release any old texture set at image content currently.
 */
static void _xfdashboard_image_content_set_texture(XfdashboardImageContent *self,
													GdkTexture *inTexture)
{
	XfdashboardImageContentPrivate			*priv;

	g_return_if_fail(XFDASHBOARD_IS_IMAGE_CONTENT(self));
	g_return_if_fail(GDK_IS_TEXTURE(inTexture));

	priv=self->priv;

	/* Release any texture set currently at this image content */
	if(priv->texture)
	{
		g_object_unref(priv->texture);
		priv->texture=NULL;
	}

	/* Set new texture if provided but do not take any reference on it */
	if(inTexture)
	{
		priv->texture=inTexture;
	}
}

/* Set loading state and emit signal on load success or load failure (but not
 * for 'loading')
 */
static void _xfdashboard_image_content_set_load_state(XfdashboardImageContent *self,
														XfdashboardImageContentLoadingState inState)
{
	XfdashboardImageContentPrivate			*priv;

	g_return_if_fail(XFDASHBOARD_IS_IMAGE_CONTENT(self));

	priv=self->priv;

	/* Set value if changed */
	if(priv->loadState!=inState)
	{
		/* Set loading state and notify about property change */
		priv->loadState=inState;

		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardImageContentProperties[PROP_LOADING_STATE]);

		/* Emit "loaded" signal if loading was successful ... */
		if(priv->loadState==XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_LOADED_SUCCESSFULLY)
		{
			g_signal_emit(self, XfdashboardImageContentSignals[SIGNAL_LOADED], 0);

			XFDASHBOARD_DEBUG(self, IMAGES,
								"Successfully loaded image with key '%s' asynchronously",
								_xfdashboard_image_content_get_key_from_info(priv->imageInfo));
		}
			/* ... or emit "loading-failed" signal if loading has failed. */
			else if(priv->loadState==XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_LOADED_FAILED)
			{
				g_signal_emit(self, XfdashboardImageContentSignals[SIGNAL_LOADING_FAILED], 0);

				XFDASHBOARD_DEBUG(self, IMAGES,
									"Failed to load image with key '%s' asynchronously",
									_xfdashboard_image_content_get_key_from_info(priv->imageInfo));
			}
	}
}

/* Callback when loading icon asynchronously has finished */
static void _xfdashboard_image_content_load_texture_async_callback(GObject *inSource,
																	GAsyncResult *inResult,
																	gpointer inUserData)
{
	XfdashboardImageContent				*self;
	XfdashboardImageContentPrivate		*priv;
	GdkPixbuf							*pixbuf;
	GdkTexture							*texture;
	GError								*error;
	XfdashboardImageContentLoadingState	loadingState;

	self=XFDASHBOARD_IMAGE_CONTENT(inUserData);
	priv=self->priv;
	error=NULL;

	/* Assume loading was successful. If not, this value will be changed before
	 * property changed notification is sent.
	 */
	loadingState=XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_LOADED_SUCCESSFULLY;

	/* Get pixbuf loaded */
	pixbuf=gdk_pixbuf_new_from_stream_finish(inResult, &error);
	if(!pixbuf || error)
	{
		g_warning("Failed to load pixbuf for image with key '%s': %s",
					_xfdashboard_image_content_get_key_from_info(priv->imageInfo),
					error ? error->message : "Unknown error");
		if(error)
		{
			g_error_free(error);
			error=NULL;
		}

		/* Set failed state and empty image */
		// TODO: _xfdashboard_image_content_set_empty_image(self);
		loadingState=XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_LOADED_FAILED;
	}
		else
		{
			/* Get texture from pixbuf loaded */
			texture=gdk_texture_new_for_pixbuf(pixbuf);
			if(texture)
			{
				/* Set new texture */
				_xfdashboard_image_content_set_texture(self, texture);
			}
				else
				{
					g_critical("Could not create texture from pixbuf for image with key '%s': %s",
								_xfdashboard_image_content_get_key_from_info(priv->imageInfo),
								(error && error->message) ? error->message : "unknown error");

					/* Set failed state and ensure empty image */
					// TODO: _xfdashboard_image_content_set_empty_image(self);
					loadingState=XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_LOADED_FAILED;
				}
		}

	/* Release allocated resources */
	if(pixbuf) g_object_unref(pixbuf);

	/* Set loading state */
	_xfdashboard_image_content_set_load_state(self, loadingState);

	/* Now release the extra reference we took to keep this instance alive
	 * while loading asynchronously.
	 */
	g_object_unref(self);

	/* Any texture (loaded or empty) is available now, so invalidate content to
	 * notify all signal handler that it this image changed to should be drawn.
	 */
	xfdashboard_content_invalidate(XFDASHBOARD_CONTENT(self));
}

/* Load image texture from pixbuf */
static gboolean _xfdashboard_image_content_load_texture_from_pixbuf(XfdashboardImageContent *self,
																		GdkPixbuf *inPixbuf)
{
	GdkTexture								*texture;

	g_return_val_if_fail(XFDASHBOARD_IS_IMAGE_CONTENT(self), FALSE);
	g_return_val_if_fail(GDK_IS_PIXBUF(inPixbuf), FALSE);

	/* Pixbufs are already loaded usually, so create the texture directly */
	texture=gdk_texture_new_for_pixbuf(inPixbuf);
	_xfdashboard_image_content_set_texture(self, texture);

	/* As the texture could be set up directly, we can set loading state to
	 * 'loaded' directly which will emit the 'loaded' signal.
	 */
	_xfdashboard_image_content_set_load_state(self, XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_LOADED_SUCCESSFULLY);

	/* Set up done successfully, so return TRUE */
	return(TRUE);
}

/* Load image texture from themed icon */
static gboolean _xfdashboard_image_content_load_texture_from_themed_icon(XfdashboardImageContent *self,
																		GThemedIcon *inIcon)
{
	XfdashboardImageContentPrivate			*priv;
	GtkIconTheme							*iconTheme;
	GtkIconPaintable						*iconPaintable;
	GFile									*iconFile;
	gchar									*filename;
	GInputStream							*stream;
	GError									*error;

	g_return_val_if_fail(XFDASHBOARD_IS_IMAGE_CONTENT(self), FALSE);
	g_return_val_if_fail(G_IS_THEMED_ICON(inIcon), FALSE);

	priv=self->priv;
	error=NULL;

	/* Get current icon theme */
	iconTheme=gtk_icon_theme_get_for_display(gdk_display_get_default());

	/* Check if icon theme has the themed icon to load */
	if(!gtk_icon_theme_has_gicon(iconTheme, G_ICON(inIcon)))
	{
		g_critical("Icon theme has no themed icon for image with key '%s'",
					_xfdashboard_image_content_get_key_from_info(priv->imageInfo));

		return(FALSE);
	}

	/* Get icon file to load for themed icon by lookup in icon theme */
	iconTheme=gtk_icon_theme_get_for_display(gdk_display_get_default());
	iconPaintable=gtk_icon_theme_lookup_by_gicon(iconTheme,
													G_ICON(inIcon),
													xfdashboard_image_info_get_size(priv->imageInfo),
													gtk_widget_get_default_direction(),
													1,
													0);
	if(!iconPaintable)
	{
		g_critical("Could not lookup theme icon for image with key '%s'",
					_xfdashboard_image_content_get_key_from_info(priv->imageInfo));

		return(FALSE);
	}

	iconFile=gtk_icon_paintable_get_file(iconPaintable);
	if(!iconFile)
	{
		g_critical("Could not get file for theme icon with image key '%s'",
					_xfdashboard_image_content_get_key_from_info(priv->imageInfo));

		/* Release allocated resources */
		if(iconPaintable) g_object_unref(iconPaintable);

		return(FALSE);
	}

	/* Get stream of image to load from */
	stream=G_INPUT_STREAM(g_file_read(iconFile, NULL, &error));
	if(!stream || error)
	{
		g_critical("Could not open stream for themed icon with image key '%s': %s",
					_xfdashboard_image_content_get_key_from_info(priv->imageInfo),
					(error && error->message) ? error->message : "unknown error");

		/* Release allocated resources */
		if(iconPaintable) g_object_unref(iconPaintable);
		if(iconFile) g_object_unref(iconFile);
		if(stream) g_object_unref(stream);
		if(error) g_error_free(error);

		return(FALSE);
	}

	filename=g_file_get_path(iconFile);

	/* Begin loading pixbuf asynchronously but remember to take extra reference
	 * on our image content instance to keep it alive during until loaded and
	 * callback is called.
	 */
	gdk_pixbuf_new_from_stream_async(stream,
										NULL,
										_xfdashboard_image_content_load_texture_async_callback,
										g_object_ref(self));
	XFDASHBOARD_DEBUG(self, IMAGES,
						"Loading image with key '%s' of type 'icon' with size %d from %s",
						_xfdashboard_image_content_get_key_from_info(priv->imageInfo),
						xfdashboard_image_info_get_size(priv->imageInfo),
						filename);

	/* Release allocated resources */
	if(filename) g_free(filename);
	if(iconPaintable) g_object_unref(iconPaintable);
	if(iconFile) g_object_unref(iconFile);
	if(stream) g_object_unref(stream);

	/* Set up done successfully, so return TRUE */
	return(TRUE);
}

/* Load image texture from loadable icon */
static gboolean _xfdashboard_image_content_load_texture_from_loadable_icon(XfdashboardImageContent *self,
																		GLoadableIcon *inIcon)
{
	XfdashboardImageContentPrivate			*priv;
	GInputStream							*stream;
	GError									*error;

	g_return_val_if_fail(XFDASHBOARD_IS_IMAGE_CONTENT(self), FALSE);
	g_return_val_if_fail(G_IS_LOADABLE_ICON(inIcon), FALSE);

	priv=self->priv;
	error=NULL;

	/* Get stream of image to load from */
	stream=g_loadable_icon_load(inIcon,
								-1,
								NULL,
								NULL,
								&error);
	if(!stream || error)
	{
		g_critical("Could not open stream for image with key '%s': %s",
					_xfdashboard_image_content_get_key_from_info(priv->imageInfo),
					(error && error->message) ? error->message : "unknown error");

		/* Release allocated resources */
		if(stream) g_object_unref(stream);
		if(error) g_error_free(error);

		return(FALSE);
	}

	/* Begin loading pixbuf asynchronously but remember to take extra reference
	 * on our image content instance to keep it alive during until loaded and
	 * callback is called.
	 */
	gdk_pixbuf_new_from_stream_async(stream,
										NULL,
										_xfdashboard_image_content_load_texture_async_callback,
										g_object_ref(self));
	XFDASHBOARD_DEBUG(self, IMAGES,
						"Loading image with key '%s' of type 'file'",
						_xfdashboard_image_content_get_key_from_info(priv->imageInfo));

	/* Release allocated resources */
	if(stream) g_object_unref(stream);

	/* Set up done successfully, so return TRUE */
	return(TRUE);
}

/* Load image texture */
static void _xfdashboard_image_content_load_texture(XfdashboardImageContent *self)
{
	XfdashboardImageContentPrivate			*priv;
	GIcon									*icon;
	gboolean 								setupSuccess;

	g_return_if_fail(XFDASHBOARD_IS_IMAGE_CONTENT(self));

	priv=self->priv;

	/* If image is in state of getting loaded or finished loading, do nothing */
	if(priv->loadState!=XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_NONE) return;

	/* Mark image being loaded and notify about property change */
	_xfdashboard_image_content_set_load_state(self, XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_LOADING);

	XFDASHBOARD_DEBUG(self, IMAGES,
						"Begin loading image with key '%s'",
						_xfdashboard_image_content_get_key_from_info(priv->imageInfo));

	/* Set empty image - just for the case loading failed at any point or
	 * nothing needs to be loaded.
	 */
	// TODO: _xfdashboard_image_content_set_empty_image(self);

	/* Load texture (order in if-else statements is important, e.g. a pixbuf
	 * is also a loadable icon so we have to check for pixbufs first etc.)
	 */
	icon=xfdashboard_image_info_get_icon(priv->imageInfo);
	setupSuccess=FALSE;

	if(!icon)
	{
		/* Image info has no icon, so setting up this image content will be
		 * successful (with an empty image) and we can also emit the 'loaded'
		 * signal.
		 */
		setupSuccess=TRUE;

		_xfdashboard_image_content_set_load_state(self, XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_LOADED_SUCCESSFULLY);
	}
		else if(GDK_IS_PIXBUF(icon))
		{
			setupSuccess=_xfdashboard_image_content_load_texture_from_pixbuf(self, GDK_PIXBUF(icon));
		}
		else if(G_IS_LOADABLE_ICON(icon))
		{
			setupSuccess=_xfdashboard_image_content_load_texture_from_loadable_icon(self, G_LOADABLE_ICON(icon));
		}
		else if(G_IS_THEMED_ICON(icon))
		{
			setupSuccess=_xfdashboard_image_content_load_texture_from_themed_icon(self, G_THEMED_ICON(icon));
		}
		else
		{
			/* Show warning for unsupported icon/image types */
			g_warning("Could not load image with key '%s': Unsupported image type %s",
						_xfdashboard_image_content_get_key_from_info(priv->imageInfo),
						G_OBJECT_TYPE_NAME(icon));

			/* Ensure flag is set to failed setup state */
			setupSuccess=FALSE;
		}

	/* If setting up loading texture for image content failed, set loading
	 * state to failed and keep the empty image we set up.
	 */
	if(!setupSuccess)
	{
		_xfdashboard_image_content_set_load_state(self, XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_LOADED_FAILED);
	}
}

/* Set image info (can only be done once) */
static void  _xfdashboard_image_content_set_image_info(XfdashboardImageContent *self,
														XfdashboardImageInfo *inImageInfo)
{
	XfdashboardImageContentPrivate			*priv;

	g_return_if_fail(XFDASHBOARD_IS_IMAGE_CONTENT(self));
	g_return_if_fail(inImageInfo);

	priv=self->priv;

	/* This value can only be set once */
	if(priv->imageInfo)
	{
		g_critical("Cannot set image info with key '%s' because image content was already set up for key '%s'",
					xfdashboard_image_info_get_key(inImageInfo),
					xfdashboard_image_info_get_key(priv->imageInfo));
		return;
	}

	/* Set image info */
	priv->imageInfo=xfdashboard_image_info_ref(inImageInfo);

	/* Add this image content to cache */
	_xfdashboard_image_content_add_to_cache(self);
}


/* IMPLEMENTATION: XfdashboardContent */

/* Get preferred size of content */
static gboolean _xfdashboard_image_content_content_iface_get_preferred_size(XfdashboardContent *inContent,
																			gint *outWidth,
																			gint *outHeight)
{
	XfdashboardImageContent					*self;
	XfdashboardImageContentPrivate			*priv;
	gint									w, h;
	gdouble									aspect;

	g_return_val_if_fail(XFDASHBOARD_IS_CONTENT(inContent), FALSE);

	self=XFDASHBOARD_IMAGE_CONTENT(inContent);
	priv=self->priv;

	/* We return at least an image size of 1x1 pixels if we have no texture */
	w=h=1;

	/* Get size of texture if loaded and available */
	if(priv->texture)
	{
		w=gdk_texture_get_width(priv->texture);
		h=gdk_texture_get_height(priv->texture);

		/* If image content is an icon, scale texture to requested icon size */
		if(xfdashboard_image_info_get_image_type(priv->imageInfo)==XFDASHBOARD_IMAGE_INFO_TYPE_ICON)
		{
			aspect=((gfloat)w)/((gfloat)h);
			w=xfdashboard_image_info_get_size(priv->imageInfo);
			h=w/aspect;
		}
	}

	/* Set result values */
	if(outWidth) *outWidth=w;
	if(outHeight) *outHeight=h;

	return(TRUE);
}

/* Draw content */
static void _xfdashboard_image_content_content_iface_draw(XfdashboardContent *inContent,
															GtkWidget *inWidget,
															GtkSnapshot *inSnapshot)
{
	XfdashboardImageContent					*self;
	XfdashboardImageContentPrivate			*priv;
	gint									w, h;

	g_return_if_fail(XFDASHBOARD_IS_IMAGE_CONTENT(inContent));
	g_return_if_fail(GTK_IS_WIDGET(inWidget));

	self=XFDASHBOARD_IMAGE_CONTENT(inContent);
	priv=self->priv;

	/* Draw texture to widget, if texture is available, but fit the texture into
	 * the allocation of widget, i.e. upscale or downscale the texture.
	 */
	if(priv->texture)
	{
		/* Get width and height of widget for size to draw texture */
		w=gtk_widget_get_width(inWidget);
		h=gtk_widget_get_height(inWidget);

		/* Snapshot texture */
		gtk_snapshot_append_texture(inSnapshot,
									priv->texture,
									&GRAPHENE_RECT_INIT(0, 0, w, h));
	}
		/* Load texture if not available */
		else
		{
			XFDASHBOARD_DEBUG(self, IMAGES,
								"Need to load image with key '%s' for snapshot",
								_xfdashboard_image_content_get_key_from_info(priv->imageInfo));

			_xfdashboard_image_content_load_texture(self);
		}
}

/* Interface initialization
 * Set up default functions
 */
static void _xfdashboard_image_content_content_iface_init(XfdashboardContentInterface *iface)
{
	iface->get_preferred_size=_xfdashboard_image_content_content_iface_get_preferred_size;
	iface->draw=_xfdashboard_image_content_content_iface_draw;
}


/* IMPLEMENTATION: Interface XfdashboardStylable */

/* Interface initialization
 * Set up default functions
 */
void _xfdashboard_image_content_stylable_iface_init(XfdashboardStylableInterface *iface)
{
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_image_content_dispose(GObject *inObject)
{
	XfdashboardImageContent				*self=XFDASHBOARD_IMAGE_CONTENT(inObject);
	XfdashboardImageContentPrivate		*priv=self->priv;

	/* First remove this image content from cache as it will be destroyed */
	_xfdashboard_image_content_remove_from_cache(self);

	/* Release allocated resources */
	if(priv->texture)
	{
		g_object_unref(priv->texture);
		priv->texture=NULL;
	}

	if(priv->imageInfo)
	{
		xfdashboard_image_info_unref(priv->imageInfo);
		priv->imageInfo=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_image_content_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_image_content_set_property(GObject *inObject,
													guint inPropID,
													const GValue *inValue,
													GParamSpec *inSpec)
{
	XfdashboardImageContent			*self=XFDASHBOARD_IMAGE_CONTENT(inObject);

	switch(inPropID)
	{
		case PROP_IMAGE_INFO:
			_xfdashboard_image_content_set_image_info(self, xfdashboard_value_get_image_info(inValue));
			break;

		/* Overriden properties of interface: XfdashboardStylable */
		case PROP_STYLE_CLASSES:
			g_warning("%s@%p does not support CSS classes in set_property", G_OBJECT_TYPE_NAME(self), self);
			break;

		case PROP_STYLE_PSEUDO_CLASSES:
			g_warning("%s@%p does not support CSS pseudo-classes in set_property", G_OBJECT_TYPE_NAME(self), self);
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_image_content_get_property(GObject *inObject,
													guint inPropID,
													GValue *outValue,
													GParamSpec *inSpec)
{
	XfdashboardImageContent			*self=XFDASHBOARD_IMAGE_CONTENT(inObject);
	XfdashboardImageContentPrivate	*priv=self->priv;

	switch(inPropID)
	{
		case PROP_LOADING_STATE:
			g_value_set_enum(outValue, priv->loadState);
			break;

		/* Overriden properties of interface: XfdashboardStylable */
		case PROP_STYLE_CLASSES:
			g_warning("%s@%p does not support CSS classes in get_property", G_OBJECT_TYPE_NAME(self), self);
			break;

		case PROP_STYLE_PSEUDO_CLASSES:
			g_warning("%s@%p does not support CSS pseudo-classes in get_property", G_OBJECT_TYPE_NAME(self), self);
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
void xfdashboard_image_content_class_init(XfdashboardImageContentClass *klass)
{
	GObjectClass					*gobjectClass=G_OBJECT_CLASS(klass);
	XfdashboardStylableInterface	*stylableIface;

	/* Override functions */
	gobjectClass->dispose=_xfdashboard_image_content_dispose;
	gobjectClass->set_property=_xfdashboard_image_content_set_property;
	gobjectClass->get_property=_xfdashboard_image_content_get_property;

	/* Get interface class of XfdashboardStylable */
	stylableIface=g_type_default_interface_ref(XFDASHBOARD_TYPE_STYLABLE);

	/* Define properties */
	/**
	 * XfdashboardImageContent:image-info:
	 *
	 * The image info used to set up image content.
	 */
	XfdashboardImageContentProperties[PROP_IMAGE_INFO]=
		xfdashboard_param_spec_image_info("image-info",
											"Image info",
											"The image info used for this image content",
											G_PARAM_WRITABLE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardImageContent:loading-state:
	 *
	 * The loading state of this image content.
	 */
	XfdashboardImageContentProperties[PROP_LOADING_STATE]=
		g_param_spec_enum("loading-state",
							"Loading state",
							"The loading state of this image",
							XFDASHBOARD_TYPE_IMAGE_CONTENT_LOADING_STATE,
							XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_NONE,
							G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardImageContent:style-classes:
	 *
	 * A string containing the CSS classes set at this actor. If this actor has
	 * multiple classes set, each class is seperated with a dot. Only the first
	 * class is not prefixed by a dot.
	 */
	XfdashboardImageContentProperties[PROP_STYLE_CLASSES]=
		g_param_spec_override("style-classes",
								g_object_interface_find_property(stylableIface, "style-classes"));

	/**
	 * XfdashboardImageContent:style-pseudo-classes:
	 *
	 * A string containing the CSS pseudo classes set at this actor. If this
	 * actor has multiple pseudo classes set, each pseudo class is seperated
	 * with a colon. Only the first pseudo class is not prefixed by a colon.
	 */
	XfdashboardImageContentProperties[PROP_STYLE_PSEUDO_CLASSES]=
		g_param_spec_override("style-pseudo-classes",
								g_object_interface_find_property(stylableIface, "style-pseudo-classes"));

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardImageContentProperties);

	/* Define signals */
	/**
	 * XfdashboardImageContent::loaded:
	 * @self: The #XfdashboardImageContent sending this signal
	 *
	 * Emitted when the contents of @self could be loaded successfully.
	 */
	XfdashboardImageContentSignals[SIGNAL_LOADED]=
		g_signal_new("loaded",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardImageContentClass, loaded),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);

	/**
	 * XfdashboardImageContent::loading-failed:
	 * @self: The #XfdashboardImageContent sending this signal
	 *
	 * Emitted when loading the contents of @self failed and the missing icon
	 * is used instead.
	 */
	XfdashboardImageContentSignals[SIGNAL_LOADING_FAILED]=
		g_signal_new("loading-failed",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardImageContentClass, loading_failed),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);

	/* Define stylable properties */
	// TODO: xfdashboard_stylable_install_property(gobjectClass, XfdashboardImageContentProperties[PROP_MISSING_ICON_NAME]);

	/* Release allocated resources */
	g_type_default_interface_unref(stylableIface);
}

/* Object initialization
 * Create private structure and set up default values
 */
void xfdashboard_image_content_init(XfdashboardImageContent *self)
{
	XfdashboardImageContentPrivate		*priv;

	priv=self->priv=xfdashboard_image_content_get_instance_private(self);

	/* Set up default values */
	priv->loadState=XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_NONE;
	priv->imageInfo=NULL;
	priv->texture=NULL;

	/* Style content */
	xfdashboard_stylable_invalidate(XFDASHBOARD_STYLABLE(self));
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_image_content_new:
 * @inImageInfo: A #XfdashboardImageInfo
 *
 * Creates a new instance of image content or uses a cached one for provided
 * image info at @inImageInfo.
 *
 * If the image does not exists or cannot be loaded a themed fallback icon will
 * be used as defined at property #XfdashboardImageContent:missing-icon-name.
 * If even the themed fallback icon cannot be found or loaded, an empty image is
 * used.
 *
 * Returns: (transfer full): A newly created #XfdashboardContent
 */
XfdashboardContent* xfdashboard_image_content_new(XfdashboardImageInfo *inImageInfo)
{
	XfdashboardImageContent		*content;
	const gchar					*key;

	g_return_val_if_fail(inImageInfo, NULL);

	/* Get key of image info to lookup if an image content for this image info
	 * was already created. If image info has no key, it has image type "none"
	 * (i.e. empty) and use a static "emtpy" key for these image infos.
	 */
	key=_xfdashboard_image_content_get_key_from_info(inImageInfo);

	/* Check if we have a cache image for the key, otherwise create an image
	 * content instance for the key.
	 */
	content=_xfdashboard_image_content_get_cached_image(key);
	if(!content)
	{
		/* Create image content */
		content=XFDASHBOARD_IMAGE_CONTENT(g_object_new(XFDASHBOARD_TYPE_IMAGE_CONTENT, 
														"image-info", inImageInfo,
														NULL));
	}

	/* Return image content */
	return(XFDASHBOARD_CONTENT(content));
}

/**
 * xfdashboard_image_content_get_loading_state:
 * @self: A #XfdashboardImageContent
 *
 * Retrieve the loading state of the image content at @self.
 *
 * Returns: The loading state of type #XfdashboardImageContentLoadingState
 */
XfdashboardImageContentLoadingState xfdashboard_image_content_get_loading_state(XfdashboardImageContent *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_IMAGE_CONTENT(self), XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_NONE);

	return(self->priv->loadState);
}

/**
 * xfdashboard_image_content_force_load:
 * @self: A #XfdashboardImageContent
 *
 * Forces loading the image content at @self if not done yet, i.e. loading state
 * is %XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_NONE.
 */
void xfdashboard_image_content_force_load(XfdashboardImageContent *self)
{
	XfdashboardImageContentPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_IMAGE_CONTENT(self));

	priv=self->priv;

	/* If loading state is none then image was not loaded yet and is also
	 * not being loaded currently. So enforce loading now.
	 */
	if(priv->loadState==XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_NONE)
	{
		XFDASHBOARD_DEBUG(self, IMAGES,
							"Got request to enforce loading image with key '%s'",
							_xfdashboard_image_content_get_key_from_info(priv->imageInfo));
		_xfdashboard_image_content_load_texture(self);
	}
}
