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


/* Forward declaration */
static gboolean _xfdashboard_image_content_on_reap_timeout_reached(gpointer inUserData);
static void _xfdashboard_image_content_on_reap_toggle_ref_changed(gpointer inUserData,
																	GObject *inObject,
																	gboolean isLastRef);

/* Define this class in GObject system */
static void _xfdashboard_image_content_content_iface_init(XfdashboardContentInterface *iface);

struct _XfdashboardImageContentPrivate
{
	/* Properties related */
	XfdashboardImageContentLoadingState		loadState;

	/* Instance related */
	XfdashboardImageInfo					*imageInfo;

	GdkTexture								*texture;
	GSList									*sizedTextures;

	guint									coreShutdownID;
	guint									reapTimeoutID;
};

G_DEFINE_TYPE_WITH_CODE(XfdashboardImageContent,
						xfdashboard_image_content,
						G_TYPE_OBJECT,
						G_ADD_PRIVATE(XfdashboardImageContent)
						G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_CONTENT, _xfdashboard_image_content_content_iface_init))

/* Properties */
enum
{
	PROP_0,

	PROP_IMAGE_INFO,
	PROP_LOADING_STATE,

	PROP_LAST
};

static GParamSpec* XfdashboardImageContentProperties[PROP_LAST]={ 0, };

/* Signals */
enum
{
	SIGNAL_LOADING_STATE_CHANGED,

	SIGNAL_LAST
};

static guint XfdashboardImageContentSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* The default key used when no key of image info object is available */
#define XFDASHBOARD_IMAGE_CONTENT_EMPTY_IMAGE_KEY				"empty:none"

/* The default size of themed icon to load if no size was specified, e.g. when
 * calling _xfdashboard_image_content_load_texture directly for themed icons.
 */
#define XFDASHBOARD_IMAGE_CONTENT_DEFAULT_THEMED_ICON_SIZE		(32)

/* Data about textures of icons with scaled sizes */
typedef struct _XfdashboardImageContentSizedTexture		XfdashboardImageContentSizedTexture;

struct _XfdashboardImageContentSizedTexture
{
	gint			size;
	GdkTexture		*texture;
};

/* Loading data of themed icon textures used in async callback */
typedef struct _XfdashboardImageContentThemedIconAsyncCallbackData		XfdashboardImageContentThemedIconAsyncCallbackData;

struct _XfdashboardImageContentThemedIconAsyncCallbackData
{
	XfdashboardImageContent					*self;
	gboolean								isDefault;
	XfdashboardImageContentSizedTexture		*requestedSizeEntry;
	XfdashboardImageContentSizedTexture		*loadingSizeEntry;
};

/* The global cache for image contents and the core 'shutdown' signal handler ID
 * to clean up cache.
 */
static GHashTable*	_xfdashboard_image_content_cache=NULL;
static guint		_xfdashboard_image_content_core_shutdown_signalID=0;

/* The global list of file extensions indicating scalable images */
static GSList*		_xfdashboard_image_content_scalable_extensions=NULL;

/* Collect scalable file extensions supported by GdkPixbuf */
static void _xfdashboard_image_content_collect_scalable_formats(void)
{
	GSList					*formats;
	GSList					*iter;

	/* Do not collect scalable file extensions if we have already a list */
	if(_xfdashboard_image_content_scalable_extensions) return;

	/* Get all formats supported by GdkPixbuf, iterate through all formats and
	 * check if format is scalable. If it is, collect all file extenstion of
	 * this format in global list of scalable file extension for later checks
	 * when loading images.
	 */
	formats=gdk_pixbuf_get_formats();

	for(iter=formats; iter; iter=g_slist_next(iter))
	{
		GdkPixbufFormat		*format;
		gchar				*formatName;
		gchar				**extensions;
		gchar				**iterExtensions;

		/* Get currently iterated format and its name */
		format=(GdkPixbufFormat*)iter->data;

		/* If currently iterated format handles scalable images, collect all
		 * supported file extensions.
		 */
		if(gdk_pixbuf_format_is_scalable(format))
		{
			/* Get all file extensions of currently iterated format and add a
			 * copy of each extension in global list. Get format name for debug.
			 */
			formatName=gdk_pixbuf_format_get_name(format);
			extensions=gdk_pixbuf_format_get_extensions(format);

			for(iterExtensions=extensions; *iterExtensions; iterExtensions++)
			{
				/* Add a copy of currently iterated extension to global list */
				_xfdashboard_image_content_scalable_extensions=g_slist_prepend(_xfdashboard_image_content_scalable_extensions, g_strdup(*iterExtensions));

				XFDASHBOARD_DEBUG(NULL, IMAGES,
									"Found file extension '%s' for scalable format '%s'",
									*iterExtensions,
									formatName);
			}

			g_strfreev(extensions);
			g_free(formatName);
		}
	}

	g_slist_free(formats);
}

/* Check if given filename has extension of scalable images */
static gboolean _xfdashboard_image_content_is_scalable_file(const gchar *inFilename)
{
	gchar							*extensionPosition;
	gchar							*extension;
	GSList							*iter;
	gboolean						isScalable;

	g_return_val_if_fail(inFilename && *inFilename, FALSE);

	/* Collect file extensions of scalable image formats */
	_xfdashboard_image_content_collect_scalable_formats();

	/* Get position of extension in filename and move found position after dot.
	 * If no extension was found, return FALSE.
	 */
	extensionPosition=g_strrstr(inFilename, ".");
	if(!extensionPosition) return(FALSE);

	extensionPosition++;
	if(!*extensionPosition) return(FALSE);

	/* Extract extension from filename */
	extension=g_utf8_casefold(extensionPosition, -1);

	/* Iterate through global list of scalable image extensions and check if
	 * extracted extension matches any of them. As soon as a match was found
	 * and the flag was set, stop further iteration.
	 */
	isScalable=FALSE;
	for(iter=_xfdashboard_image_content_scalable_extensions; iter && !isScalable; iter=g_slist_next(iter))
	{
		/* Check if extracted file extension matches currently iterated
		 * extension from global list.
		 */
		if(g_strcmp0(extension, iter->data)==0)
		{
			/* Match found and this filename indicates a scalable image, so set
			 * flag that a scalable image was found.
			 */
			isScalable=TRUE;
		}
	}

	/* Release allocated resources */
	if(extension) g_free(extension);

	/* Return state of flag if extension matches any scalable image extension */
	return(isScalable);
}


/* Free sized texture */
static void _xfdashboard_image_content_free_sized_texture(XfdashboardImageContentSizedTexture *inData)
{
	g_return_if_fail(inData);

	/* Free allocated resources of sized texture */
	if(inData->texture) g_object_unref(inData->texture);

	/* Free sized texture entry */
	g_slice_free(XfdashboardImageContentSizedTexture, inData);
}

/* Find a sized texture in list for requested size or create one if missing */
static XfdashboardImageContentSizedTexture* _xfdashboard_image_content_get_sized_texture(XfdashboardImageContent *self,
																							gint inSize)
{
	XfdashboardImageContentPrivate		*priv;
	GSList								*iter;
	XfdashboardImageContentSizedTexture	*entry;

	g_return_val_if_fail(XFDASHBOARD_IS_IMAGE_CONTENT(self), NULL);
	g_return_val_if_fail(inSize>0, NULL);

	priv=self->priv;

	/* Check if image type is icon as only icons are supported to be loaded in
	 * different sizes.
	 */
	if(xfdashboard_image_info_get_image_type(priv->imageInfo)==XFDASHBOARD_IMAGE_INFO_TYPE_ICON)
	{
		/* Find sized texture in list */
		for(iter=priv->sizedTextures; iter; iter=g_slist_next(iter))
		{
			/* Check if currently iterated entry is of requested size. If it
			 * matches, return the entry
			 */
			entry=(XfdashboardImageContentSizedTexture*)iter->data;
			if(entry && entry->size==inSize) return(entry);
		}
	}

	/* If we get here, no entry matches the requested size or image type is not
	 * icon, so return NULL.
	 */
	return(NULL);
}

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
static void _xfdashboard_image_content_destroy_cache(void)
{
	gint						cacheSize;

	/* Only an existing cache can be destroyed */
	if(!_xfdashboard_image_content_cache) return;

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
	/* Check if cache was already set up and return */
	if(_xfdashboard_image_content_cache) return;

	/* Create create hashtable */
	_xfdashboard_image_content_cache=g_hash_table_new(g_str_hash, g_str_equal);
	XFDASHBOARD_DEBUG(NULL, IMAGES, "Created image cache hashtable");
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
static void _xfdashboard_image_content_set_loading_state(XfdashboardImageContent *self,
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

		/* Emit "loading-state-changed" signal if loading the content was
		 * successful or has failed.
		 */
		if(priv->loadState==XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_SUCCESS ||
			priv->loadState==XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_FAILED)
		{
			g_signal_emit(self, XfdashboardImageContentSignals[SIGNAL_LOADING_STATE_CHANGED], 0);

			XFDASHBOARD_DEBUG(self, IMAGES,
								"Loading image with key '%s' asynchronously %s",
								_xfdashboard_image_content_get_key_from_info(priv->imageInfo),
								priv->loadState==XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_SUCCESS ? "succeeded" : "failed");
		}
	}
}

/* Callback when loading texture asynchronously has finished */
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
	loadingState=XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_SUCCESS;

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

		/* Set failed state first and empty image based on load state last */
		loadingState=XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_FAILED;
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
								error ? error->message : "Unknown error");

					/* Set failed state first and empty image based on load state last */
					loadingState=XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_FAILED;
				}
		}

	/* Release allocated resources */
	if(pixbuf) g_object_unref(pixbuf);

	/* Set loading state */
	_xfdashboard_image_content_set_loading_state(self, loadingState);

	/* Any texture (loaded or empty) is available now, so invalidate content to
	 * notify all signal handler that it this image changed and should be drawn.
	 */
	xfdashboard_content_invalidate(XFDASHBOARD_CONTENT(self));

	/* Now release the extra reference we took to keep this instance alive
	 * while loading asynchronously.
	 */
	g_object_unref(self);
}

/* Callback when loading texture of a themed icon asynchronously has finished */
static void _xfdashboard_image_content_load_texture_async_callback_themed_icon(GObject *inSource,
																				GAsyncResult *inResult,
																				gpointer inUserData)
{
	XfdashboardImageContentPrivate						*priv;
	GdkPixbuf											*pixbuf;
	GdkTexture											*texture;
	GError												*error;
	XfdashboardImageContentLoadingState					loadingState;
	XfdashboardImageContentThemedIconAsyncCallbackData	*asyncData;

	asyncData=(XfdashboardImageContentThemedIconAsyncCallbackData*)inUserData;
	priv=asyncData->self->priv;
	error=NULL;
	texture=NULL;

	/* Assume loading was successful. If not, this value will be changed before
	 * property changed notification is sent.
	 */
	loadingState=XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_SUCCESS;

	/* Get pixbuf loaded */
	pixbuf=gdk_pixbuf_new_from_stream_finish(inResult, &error);
	if(!pixbuf || error)
	{
		g_warning("Failed to load pixbuf of themed icon of size %d for image with key '%s': %s",
					asyncData->loadingSizeEntry ? asyncData->loadingSizeEntry->size : 0,
					_xfdashboard_image_content_get_key_from_info(priv->imageInfo),
					error ? error->message : "Unknown error");
		if(error)
		{
			g_error_free(error);
			error=NULL;
		}

		/* Set failed state and empty image */
		loadingState=XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_FAILED;
	}
		else
		{
			/* Get texture from pixbuf loaded */
			texture=gdk_texture_new_for_pixbuf(pixbuf);
			if(texture)
			{
				/* Set new texture if no default texture was set yet as it is
				 * used as fallback texture but it is of  default size.
				 */
				if(!priv->texture || asyncData->isDefault)
				{
					/* Take reference on default texture to avoid getting it
					 * release at end of this function.
					 */
					g_object_ref(texture);

					/* Set new texture as default texture */
					_xfdashboard_image_content_set_texture(asyncData->self, texture);
				}

				/* Set new texture at sized texture of loaded size */
				if(asyncData->loadingSizeEntry)
				{
					/* Release extra reference we took on default texture */
					if(asyncData->loadingSizeEntry->texture)
					{
						g_object_unref(asyncData->loadingSizeEntry->texture);
					}

					/* Set new texture */
					asyncData->loadingSizeEntry->texture=g_object_ref(texture);
				}

				/* Set new texture at sized texture of requested size */
				if(asyncData->requestedSizeEntry)
				{
					/* Release extra reference we took on default texture */
					if(asyncData->requestedSizeEntry->texture)
					{
						g_object_unref(asyncData->requestedSizeEntry->texture);
					}

					/* Set new texture */
					asyncData->requestedSizeEntry->texture=g_object_ref(texture);
				}
			}
				else
				{
					g_critical("Could not create texture from pixbuf of themed icon of size %d for image with key '%s': %s",
								asyncData->loadingSizeEntry ? asyncData->loadingSizeEntry->size : 0,
								_xfdashboard_image_content_get_key_from_info(priv->imageInfo),
								error ? error->message : "Unknown error");

					/* Set failed state and ensure empty image */
					loadingState=XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_FAILED;
				}
		}

	/* Release allocated resources */
	if(texture) g_object_unref(texture);
	if(pixbuf) g_object_unref(pixbuf);

	/* Only set loading state if this texture is the default one */
	if(asyncData->isDefault)
	{
		_xfdashboard_image_content_set_loading_state(asyncData->self, loadingState);
	}
	XFDASHBOARD_DEBUG(asyncData->self, IMAGES,
						"Loading image of themed icon of size %d (requested size %d) for image with key '%s' asynchronously %s",
						asyncData->loadingSizeEntry ? asyncData->loadingSizeEntry->size : 0,
						asyncData->requestedSizeEntry ? asyncData->requestedSizeEntry->size : 0,
						_xfdashboard_image_content_get_key_from_info(priv->imageInfo),
						loadingState==XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_SUCCESS ? "succeeded" : "failed");

	/* Any texture (loaded or empty) is available now, so invalidate content to
	 * notify all signal handler that it this image changed and should be drawn.
	 */
	xfdashboard_content_invalidate(XFDASHBOARD_CONTENT(asyncData->self));

	/* Now release the user data containing information aboud this object
	 * instance and the sizes. Do not forget to release the extra reference we
	 * took to keep this instance alive while loading asynchronously.
	 */
	g_object_unref(asyncData->self);
	g_slice_free(XfdashboardImageContentThemedIconAsyncCallbackData, asyncData);
}

/* Callback when loading texture of a pixbuf asynchronously has finished */
static void _xfdashboard_image_content_load_texture_async_callback_pixbuf(GObject *inSourceObject,
																			GAsyncResult *inAsyncResult,
																			gpointer inUserData)
{
	XfdashboardImageContent					*self;

	g_return_if_fail(XFDASHBOARD_IS_IMAGE_CONTENT(inSourceObject));

	self=XFDASHBOARD_IMAGE_CONTENT(inSourceObject);

	/* As the texture could be set up directly, we can set loading state to
	 * 'loaded' directly which will emit the 'loaded' signal. And we can and
	 * should also invalidate the content now to notify all signal handlers that
	 * this image changed and should be drawn because maybe no other invalidate
	 * signals for this image may be emitted.
	 */
	_xfdashboard_image_content_set_loading_state(self, XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_SUCCESS);
	xfdashboard_content_invalidate(XFDASHBOARD_CONTENT(self));
}

/* Load image texture from pixbuf */
static void _xfdashboard_image_content_load_texture_from_pixbuf_thread(GTask *inTask,
																		gpointer inSourceObject,
																		gpointer inTaskData,
																		GCancellable *inCancellable)
{
	XfdashboardImageContent					*self;
	GdkTexture								*texture;
	GdkPixbuf								*pixbuf;

	g_return_if_fail(XFDASHBOARD_IS_IMAGE_CONTENT(inSourceObject));
	g_return_if_fail(GDK_IS_PIXBUF(inTaskData));

	self=XFDASHBOARD_IMAGE_CONTENT(inSourceObject);
	pixbuf=GDK_PIXBUF(inTaskData);

	/* Pixbufs are already loaded usually, so create the texture directly */
	texture=gdk_texture_new_for_pixbuf(pixbuf);
	_xfdashboard_image_content_set_texture(self, texture);
}

static gboolean _xfdashboard_image_content_load_texture_from_pixbuf(XfdashboardImageContent *self,
																	GdkPixbuf *inPixbuf)
{
	GTask									*task;

	g_return_val_if_fail(XFDASHBOARD_IS_IMAGE_CONTENT(self), FALSE);
	g_return_val_if_fail(GDK_IS_PIXBUF(inPixbuf), FALSE);

	/* Although pixbufs are already loaded, create the texture asynchronously,
	 * because it may be big and needs longer to create the texture and the
	 * signals for loading and invalidation may be emitted only once while this
	 * image content is drawn. Then the texture was not available and is not
	 * drawn and the signals are not emitted (again) to redraw this content when
	 * the texture is available. When loading asynchronously the signals are
	 * emitted later, after drawing this image content when the texture was not
	 * available, and then (if connected to the signals) the texture is created
	 * to draw it again.
	 */
	task=g_task_new(self, NULL, (GAsyncReadyCallback)_xfdashboard_image_content_load_texture_async_callback_pixbuf, NULL);
	g_task_set_task_data(task, g_object_ref(inPixbuf), g_object_unref);
	g_task_run_in_thread(task, (GTaskThreadFunc)_xfdashboard_image_content_load_texture_from_pixbuf_thread);
	g_object_unref(task);

	/* Set up done successfully, so return TRUE */
	return(TRUE);
}

/* Load image texture from themed icon */
static gboolean _xfdashboard_image_content_load_texture_from_themed_icon(XfdashboardImageContent *self,
																			GThemedIcon *inIcon,
																			gint inRequestedSize)
{
	XfdashboardImageContentPrivate						*priv;
	GtkIconTheme										*iconTheme;
	GtkIconPaintable									*iconPaintable;
	GFile												*iconFile;
	gchar												*filename;
	GInputStream										*stream;
	GError												*error;
	gint												loadingSize;
	XfdashboardImageContentThemedIconAsyncCallbackData	*asyncData;
	XfdashboardImageContentSizedTexture					*loadingSizeEntry;
	XfdashboardImageContentSizedTexture					*requestedSizeEntry;

	g_return_val_if_fail(XFDASHBOARD_IS_IMAGE_CONTENT(self), FALSE);
	g_return_val_if_fail(G_IS_THEMED_ICON(inIcon), FALSE);
	g_return_val_if_fail(inRequestedSize>0, FALSE);

	priv=self->priv;
	error=NULL;
	asyncData=NULL;
	loadingSizeEntry=NULL;
	requestedSizeEntry=NULL;

	/* Get current icon theme */
	iconTheme=gtk_icon_theme_get_for_display(gdk_display_get_default());

	/* Check if icon theme has the themed icon to load */
	if(!gtk_icon_theme_has_gicon(iconTheme, G_ICON(inIcon)))
	{
		g_warning("Icon theme has no themed icon for image with key '%s'",
					_xfdashboard_image_content_get_key_from_info(priv->imageInfo));

		return(FALSE);
	}

	/* Get icon file to load for themed icon by lookup in icon theme and
	 * determine its size.
	 */
	iconTheme=gtk_icon_theme_get_for_display(gdk_display_get_default());
	iconPaintable=gtk_icon_theme_lookup_by_gicon(iconTheme,
													G_ICON(inIcon),
													inRequestedSize,
													gtk_widget_get_default_direction(),
													1,
													0);
	if(!iconPaintable)
	{
		g_warning("Could not lookup theme icon for image with key '%s'",
					_xfdashboard_image_content_get_key_from_info(priv->imageInfo));

		return(FALSE);
	}

	iconFile=gtk_icon_paintable_get_file(iconPaintable);
	if(!iconFile)
	{
		g_critical("Could not get file for theme icon of image with key '%s'",
					_xfdashboard_image_content_get_key_from_info(priv->imageInfo));

		/* Release allocated resources */
		if(iconPaintable) g_object_unref(iconPaintable);

		return(FALSE);
	}

	/* Determine size of texture to load. Check if we have loaded the texture
	 * at this size already, then we do not need to load this texture again and
	 * we can just reference this loaded texture for the requested size.
	 */
	loadingSize=gdk_paintable_get_intrinsic_width(GDK_PAINTABLE(iconPaintable));
	loadingSize=MAX(loadingSize, gdk_paintable_get_intrinsic_height(GDK_PAINTABLE(iconPaintable)));

	loadingSizeEntry=_xfdashboard_image_content_get_sized_texture(self, loadingSize);
	if(loadingSizeEntry)
	{
		/* If loading size and requested size are equal, do not add a new sized
		 * texture entry and also do not invalidate content as all was
		 * done already, just return TRUE.
		 */
		if(loadingSizeEntry->size==inRequestedSize)
		{
			/* Release allocated resources */
			if(iconPaintable) g_object_unref(iconPaintable);
			if(iconFile) g_object_unref(iconFile);

			return(TRUE);
		}

		/* Create and add sized texture for requested size and reference already
		 * loaded texture at loading size.
		 */
		requestedSizeEntry=g_slice_new0(XfdashboardImageContentSizedTexture);
		requestedSizeEntry->size=inRequestedSize;
		requestedSizeEntry->texture=g_object_ref(loadingSizeEntry->texture);

		priv->sizedTextures=g_slist_prepend(priv->sizedTextures, requestedSizeEntry);

		/* Release allocated resources */
		if(iconPaintable) g_object_unref(iconPaintable);
		if(iconFile) g_object_unref(iconFile);

		XFDASHBOARD_DEBUG(self, IMAGES,
							"Referencing image with key '%s' of type 'icon' with size %d for requested size %d",
							_xfdashboard_image_content_get_key_from_info(priv->imageInfo),
							loadingSizeEntry->size,
							inRequestedSize);

		/* We could reference an available texture directly, so the texture in
		 * requested size is available now and we can invalidate content to
		 * notify all signal handler that it has changed and should be drawn.
		 */
		xfdashboard_content_invalidate(XFDASHBOARD_CONTENT(self));

		/* Set up done successfully, so return TRUE */
		return(TRUE);
	}

	/* Get stream of image to load from */
	stream=G_INPUT_STREAM(g_file_read(iconFile, NULL, &error));
	if(!stream || error)
	{
		g_critical("Could not open stream for themed icon of image with key '%s': %s",
					_xfdashboard_image_content_get_key_from_info(priv->imageInfo),
					error ? error->message : "Unknown error");

		/* Release allocated resources */
		if(iconPaintable) g_object_unref(iconPaintable);
		if(iconFile) g_object_unref(iconFile);
		if(stream) g_object_unref(stream);
		if(error) g_error_free(error);

		return(FALSE);
	}

	filename=g_file_get_path(iconFile);

	/* Create and add a sized texture entry for texture to be loaded at the size
	 * it is loaded. Until texture is loaded, take a reference on the default
	 * texture if it is available.
	 */
	loadingSizeEntry=g_slice_new0(XfdashboardImageContentSizedTexture);
	loadingSizeEntry->size=loadingSize;
	if(priv->texture) loadingSizeEntry->texture=g_object_ref(priv->texture);

	priv->sizedTextures=g_slist_prepend(priv->sizedTextures, loadingSizeEntry);

	/* Create and add a sized texture entry for texture to be loaded at the size
	 * it is requested. Until texture is loaded, take a reference on the default
	 * texture if it is available.
	 */
	if(inRequestedSize!=loadingSize)
	{
		requestedSizeEntry=g_slice_new0(XfdashboardImageContentSizedTexture);
		requestedSizeEntry->size=inRequestedSize;
		if(priv->texture) requestedSizeEntry->texture=g_object_ref(priv->texture);

		priv->sizedTextures=g_slist_prepend(priv->sizedTextures, requestedSizeEntry);
	}

	/* Begin loading pixbuf asynchronously. Set up user data with information
	 * about this image content, the requested size and the size being loaded.
	 * If the sized texture entry for loading size is the first one in list,
	 * set the default texture flag for this icon image content. But remember to
	 * take extra reference on our image content instance to keep it alive
	 * until loaded and callback is called.
	 */
	asyncData=g_slice_new0(XfdashboardImageContentThemedIconAsyncCallbackData);
	asyncData->self=g_object_ref(self);
	asyncData->requestedSizeEntry=requestedSizeEntry;
	asyncData->loadingSizeEntry=loadingSizeEntry;
	asyncData->isDefault=(priv->sizedTextures->data==loadingSizeEntry ? TRUE : FALSE);

	if(_xfdashboard_image_content_is_scalable_file(filename))
	{
		gdk_pixbuf_new_from_stream_at_scale_async(stream,
													loadingSizeEntry->size,
													loadingSizeEntry->size,
													TRUE,
													NULL,
													_xfdashboard_image_content_load_texture_async_callback_themed_icon,
													asyncData);

		XFDASHBOARD_DEBUG(self, IMAGES,
							"Loading and scaling image with key '%s' of type 'icon' with size %d for requested size %d from file '%s'",
							_xfdashboard_image_content_get_key_from_info(priv->imageInfo),
							asyncData->loadingSizeEntry->size,
							inRequestedSize,
							filename);
	}
		else
		{
			gdk_pixbuf_new_from_stream_async(stream,
												NULL,
												_xfdashboard_image_content_load_texture_async_callback_themed_icon,
												asyncData);

			XFDASHBOARD_DEBUG(self, IMAGES,
								"Loading image with key '%s' of type 'icon' with size %d for requested size %d from file '%s'",
								_xfdashboard_image_content_get_key_from_info(priv->imageInfo),
								asyncData->loadingSizeEntry->size,
								inRequestedSize,
								filename);
		}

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
					error ? error->message : "Unknown error");

		/* Release allocated resources */
		if(stream) g_object_unref(stream);
		if(error) g_error_free(error);

		return(FALSE);
	}

	/* Begin loading pixbuf asynchronously but remember to take extra reference
	 * on our image content instance to keep it alive until loaded and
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
	_xfdashboard_image_content_set_loading_state(self, XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_LOADING);

	XFDASHBOARD_DEBUG(self, IMAGES,
						"Begin loading image with key '%s'",
						_xfdashboard_image_content_get_key_from_info(priv->imageInfo));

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

		_xfdashboard_image_content_set_loading_state(self, XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_SUCCESS);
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
			setupSuccess=_xfdashboard_image_content_load_texture_from_themed_icon(self,
																					G_THEMED_ICON(icon),
																					XFDASHBOARD_IMAGE_CONTENT_DEFAULT_THEMED_ICON_SIZE);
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
		/* Set failed state and empty image */
		_xfdashboard_image_content_set_loading_state(self, XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_FAILED);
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

/* Callback called (preferred as last signal handler) when core shuts down to
 * destroy cache, clean up global allocated resources, etc.
 */
static void _xfdashboard_image_content_on_core_shutdown_final(XfdashboardCore *inCore, gpointer inUserData)
{
	/* Disconnect application "shutdown" signal handler */
	g_signal_handler_disconnect(inCore, _xfdashboard_image_content_core_shutdown_signalID);
	_xfdashboard_image_content_core_shutdown_signalID=0;

	/* Destroy cache */
	_xfdashboard_image_content_destroy_cache();

	/* Clean up global list with scalable file extensions */
	if(_xfdashboard_image_content_scalable_extensions)
	{
		g_slist_free_full(_xfdashboard_image_content_scalable_extensions, (GDestroyNotify)g_free);
		_xfdashboard_image_content_scalable_extensions=NULL;
	}
}

/* Callback called on this image content when core shuts down to prepare this
 * object instance for disposal.
 */
static void _xfdashboard_image_content_on_core_shutdown(XfdashboardImageContent *self, gpointer inUserData)
{
	g_return_if_fail(XFDASHBOARD_IS_IMAGE_CONTENT(self));

	/* Remove toggle ref which causes disposal of object immediately usually */
	g_object_remove_toggle_ref(G_OBJECT(self),
								_xfdashboard_image_content_on_reap_toggle_ref_changed,
								self);
}

/* Callback called when last reference (except the reference took by toggle ref)
 * was removed.
 */
static void _xfdashboard_image_content_on_reap_toggle_ref_changed(gpointer inUserData,
																	GObject *inObject,
																	gboolean isLastRef)
{
	XfdashboardImageContent				*self;
	XfdashboardImageContentPrivate		*priv;
	XfdashboardCore						*core;

	g_return_if_fail(XFDASHBOARD_IS_IMAGE_CONTENT(inObject));

	self=XFDASHBOARD_IMAGE_CONTENT(inObject);
	priv=self->priv;

	/* If this is the last reference to this image content, then set up timeout
	 * source to destroy this object instance finally if not re-used and core
	 * is not shutting down.
	 */
	if(isLastRef)
	{
		/* Get core instance */
		core=xfdashboard_core_get_default();

		/* If core is shutting down, do not add reap timeout but remove toggle
		 * ref which causes this object instance to be disposed immediately.
		 */
		if(xfdashboard_core_is_quitting(core))
		{
			/* Remove toggle ref which causes disposal of object immediately */
			g_object_remove_toggle_ref(G_OBJECT(self),
										_xfdashboard_image_content_on_reap_toggle_ref_changed,
										self);
		}
			/* But if core is still running, add a reap timeout which will
			 * remove the toggle ref if not removed before it reaches timeout.
			 */
			else if(!priv->reapTimeoutID)
			{
				priv->reapTimeoutID=g_timeout_add_seconds_full(G_PRIORITY_HIGH_IDLE,
																	5 /* XFDASHBOARD_IMAGE_CONTENT_DESTROY_TIMEOUT */,
																	_xfdashboard_image_content_on_reap_timeout_reached,
																	self,
																	NULL);
			}
	}
		/* If this is not the last reference, then this image content was
		 * re-used before the reap timeout was reached, remove timeout source.
		 */
		else
		{
			/* Remove reap timeout to keep toggle ref and this image content
			 * alive.
			 */
			if(priv->reapTimeoutID)
			{
				g_source_remove(priv->reapTimeoutID);
				priv->reapTimeoutID=0;
			}
		}
}

/* Callback called when timeout of reap timeout source was reached */
static gboolean _xfdashboard_image_content_on_reap_timeout_reached(gpointer inUserData)
{
	XfdashboardImageContent				*self;

	g_return_val_if_fail(XFDASHBOARD_IS_IMAGE_CONTENT(inUserData), G_SOURCE_REMOVE);

	self=XFDASHBOARD_IMAGE_CONTENT(inUserData);

	/* Remove toggle ref to detect destruction of this object instance which
	 * will cause this object instance to be disposed finally.
	 */
	g_object_remove_toggle_ref(G_OBJECT(self), _xfdashboard_image_content_on_reap_toggle_ref_changed, self);

	/* Remove this source as all was done */
	return(G_SOURCE_REMOVE);
}


/* IMPLEMENTATION: XfdashboardContent */

/* Get preferred size of content */
static gboolean _xfdashboard_image_content_content_iface_get_preferred_size(XfdashboardContent *inContent,
																			gint inWidth,
																			gint inHeight,
																			gint *outPreferredWidth,
																			gint *outPreferredHeight)
{
	XfdashboardImageContent					*self;
	XfdashboardImageContentPrivate			*priv;
	gint									iconSize;
	XfdashboardImageContentSizedTexture		*entry;
	gint									w, h;

	g_return_val_if_fail(XFDASHBOARD_IS_CONTENT(inContent), FALSE);

	self=XFDASHBOARD_IMAGE_CONTENT(inContent);
	priv=self->priv;

	/* We return at least an image size of 1x1 pixels if we have no texture */
	w=h=1;

	/* If image type is icon, then we have to check if a sized texture for
	 * icon size (determined from requested width and height) exists and get
	 * the size of its texture. If no sized texture exists, we guess the icon
	 * size from requested width and height.
	 */
	if(xfdashboard_image_info_get_image_type(priv->imageInfo)==XFDASHBOARD_IMAGE_INFO_TYPE_ICON &&
		inWidth>0 &&
		inHeight>0)
	{
		/* Get sized texture for icon size and get the size of its texture,
		 * if an icon size was requested and a sized texture was found.
		 */
		iconSize=MAX(inWidth, inHeight);

		entry=_xfdashboard_image_content_get_sized_texture(self, iconSize);
		if(entry &&
			entry->texture)
		{
			/* We got the sized texture, so get its size */
			w=gdk_texture_get_width(entry->texture);
			h=gdk_texture_get_height(entry->texture);
		}
			else
			{
				/* No sized texture for requested icon size was created yet,
				 * so assume a square icon of requested icon size.
				 */
				w=iconSize;
				h=iconSize;
			}
	}
		/* For all other image types and if no requested size was provided,
		 * just check if a texture is available and get its size.
		 */
		else if(priv->texture)
		{
			w=gdk_texture_get_width(priv->texture);
			h=gdk_texture_get_height(priv->texture);
		}

	/* Set result values */
	if(outPreferredWidth) *outPreferredWidth=w;
	if(outPreferredHeight) *outPreferredHeight=h;

	return(TRUE);
}

/* Draw content */
static void _xfdashboard_image_content_content_iface_draw(XfdashboardContent *inContent,
															gint inWidth,
															gint inHeight,
															GtkSnapshot *inSnapshot)
{
	XfdashboardImageContent					*self;
	XfdashboardImageContentPrivate			*priv;
	gint									iconSize;
	GdkTexture								*texture;
	XfdashboardImageContentSizedTexture		*entry;

	g_return_if_fail(XFDASHBOARD_IS_IMAGE_CONTENT(inContent));
	g_return_if_fail(inWidth>0);
	g_return_if_fail(inHeight>0);
	g_return_if_fail(GTK_IS_SNAPSHOT(inSnapshot));

	self=XFDASHBOARD_IMAGE_CONTENT(inContent);
	priv=self->priv;
	texture=NULL;

	/* If image type is icon, then we have to handle it special as it depends on
	 * the allocated size of widget where it has to fit in. We have to get the
	 * sized texture entry for the icon size to draw. If no such entry exists,
	 * we have to load this icon at needed size but we will draw the fallback
	 * texture until it is loaded if available.
	 */
	if(xfdashboard_image_info_get_image_type(priv->imageInfo)==XFDASHBOARD_IMAGE_INFO_TYPE_ICON)
	{
		/* Get sized texture for width or height and use its texture if found */
		iconSize=MAX(inWidth, inHeight);

		entry=_xfdashboard_image_content_get_sized_texture(self, iconSize);
		if(!entry)
		{
			/* Load icon at needed size */
			XFDASHBOARD_DEBUG(self, IMAGES,
								"Need to load icon with key '%s' with size %d for snapshot with size %dx%d",
								_xfdashboard_image_content_get_key_from_info(priv->imageInfo),
								iconSize,
								inWidth, inHeight);

			_xfdashboard_image_content_load_texture_from_themed_icon(self,
																		G_THEMED_ICON(xfdashboard_image_info_get_icon(priv->imageInfo)),
																		iconSize);

			/* Use fallback texture until icon is loaded. It may be NULL if none
			 * is available which prevents any texture rendered to snapshot.
			 */
			texture=priv->texture;
		}
			else
			{
				/* Use texture of sized texture entry. It may be NULL if none
				 * is available which prevents any texture rendered to snapshot.
				 */
				texture=entry->texture;

				/* If texture is not available, load it */
				if(!texture)
				{
					_xfdashboard_image_content_load_texture(self);
				}
			}
	}
		/* For all other image types check if a texture is available and use it
		 * to render it to snaphost. If no texture is available, just load it.
		 */
		else
		{
			texture=priv->texture;

			/* If texture is not available, load it */
			if(!texture)
			{
				XFDASHBOARD_DEBUG(self, IMAGES,
									"Need to load image with key '%s' for snapshot with size %dx%d",
									_xfdashboard_image_content_get_key_from_info(priv->imageInfo),
									inWidth, inHeight);

				_xfdashboard_image_content_load_texture(self);
			}
		}

	/* If any texture was selected, render selecteed texture for widget to
	 * snaphot but fit the texture into the allocation of widget, i.e. upscale
	 * or downscale the texture.
	 */
	if(texture)
	{
		/* Snapshot texture */
		gtk_snapshot_append_texture(inSnapshot,
									texture,
									&GRAPHENE_RECT_INIT(0, 0, inWidth, inHeight));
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


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_image_content_dispose(GObject *inObject)
{
	XfdashboardImageContent				*self=XFDASHBOARD_IMAGE_CONTENT(inObject);
	XfdashboardImageContentPrivate		*priv=self->priv;

	/* First remove this image content from cache as it will be destroyed */
	_xfdashboard_image_content_remove_from_cache(self);

	/* Release allocated resources */
	if(priv->reapTimeoutID)
	{
		g_source_remove(priv->reapTimeoutID);
		priv->reapTimeoutID=0;
	}

	if(priv->coreShutdownID)
	{
		g_signal_handler_disconnect(xfdashboard_core_get_default(), priv->coreShutdownID);
		priv->coreShutdownID=0;
	}

	if(priv->sizedTextures)
	{
		g_slist_free_full(priv->sizedTextures, (GDestroyNotify)_xfdashboard_image_content_free_sized_texture);
		priv->sizedTextures=NULL;
	}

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

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardImageContentProperties);

	/* Define signals */
	/**
	 * XfdashboardImageContent::loading-state-changed:
	 * @self: The #XfdashboardImageContent sending this signal
	 *
	 * Emitted when loading state of the contents of @self changed to either
	 * %XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_SUCCESS or
	 * %XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_FAILED.
	 */
	XfdashboardImageContentSignals[SIGNAL_LOADING_STATE_CHANGED]=
		g_signal_new("loading-state-changed",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardImageContentClass, loading_state_changed),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);

	/* Release allocated resources */
	g_type_default_interface_unref(stylableIface);
}

/* Object initialization
 * Create private structure and set up default values
 */
void xfdashboard_image_content_init(XfdashboardImageContent *self)
{
	XfdashboardImageContentPrivate		*priv;
	XfdashboardCore						*core;

	priv=self->priv=xfdashboard_image_content_get_instance_private(self);

	/* Get core instance */
	core=xfdashboard_core_get_default();

	/* Set up default values */
	priv->loadState=XFDASHBOARD_IMAGE_CONTENT_LOADING_STATE_NONE;
	priv->imageInfo=NULL;
	priv->texture=NULL;
	priv->sizedTextures=NULL;
	priv->reapTimeoutID=0;

	/* Set up toggle ref to detect destruction of this object instance */
	g_object_add_toggle_ref(G_OBJECT(self),
							_xfdashboard_image_content_on_reap_toggle_ref_changed,
							self);

	/* Connect this image content to "shutdown" signal of core to prepare for
	 * clean up.
	 */
	priv->coreShutdownID=
		g_signal_connect_swapped(core,
									"shutdown",
									G_CALLBACK(_xfdashboard_image_content_on_core_shutdown),
									self);

	/* Connect to "shutdown" signal of core to clean up as last handler and
	 * without dependency on this image content object, if not done yet.
	 */
	if(_xfdashboard_image_content_core_shutdown_signalID!=0)
	{
		_xfdashboard_image_content_core_shutdown_signalID=
			g_signal_connect_after(core,
									"shutdown",
									G_CALLBACK(_xfdashboard_image_content_on_core_shutdown_final),
									NULL);
	}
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
