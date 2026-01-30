/*
 * content: Delegates painting the content of a widget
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

#ifndef __LIBXFDASHBOARD_CONTENT__
#define __LIBXFDASHBOARD_CONTENT__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <gtk/gtk.h>

G_BEGIN_DECLS

/* Public definitions */

/**
 * XfdashboardContentFitting:
 * @XFDASHBOARD_CONTENT_FITTING_KEEP: Do not change and keeps the size and
 *   aspect ratio of content.
 * @XFDASHBOARD_CONTENT_FITTING_CONTAIN: Scales the content to fit the
 *   allocation but does not change aspect ratio. The conetnt will appear
 *   letterboxed if its aspect ratio is different from the allocation aspect
 *   ratio.
 * @XFDASHBOARD_CONTENT_FITTING_COVER: Scales the content to cover the entire
 *   allocation but does not change aspect ratio. The content will appear
 *   clipped if its aspect ratio is different from the allocation aspect ratio.
 * @XFDASHBOARD_CONTENT_FITTING_STRETCH: Makes the content fill the entire
 *   allocation and can change the aspect ratio. The content will appear
 *   stretched if its aspect ratio is different from the allocation aspect
 *   ratio.
 * @XFDASHBOARD_CONTENT_FITTING_REPEAT_X: Makes the content fill the entire
 *   allocation in x-axis by repeating the content in x-axis. The content size
 *   and aspect ratio will not be changed but clipped to allocattion.
 * @XFDASHBOARD_CONTENT_FITTING_REPEAT_Y: Makes the content fill the entire
 *   allocation in y-axis by repeating the content in y-axis. The content size
 *   and aspect ratio will not be changed but clipped to allocattion.
 * @XFDASHBOARD_CONTENT_FITTING_REPEAT_XY: Makes the content fill the entire
 *   allocation in both axes by repeating the content in both axes. The content
 *   size and aspect ratio will not be changed but clipped to allocattion.
 *
 * Controls how an image or icon should be made to fit inside an allocation.
 */
typedef enum /*< prefix=XFDASHBOARD_CONTENT_FITTING >*/
{
	XFDASHBOARD_CONTENT_FITTING_KEEP=0,
	XFDASHBOARD_CONTENT_FITTING_CONTAIN,
	XFDASHBOARD_CONTENT_FITTING_COVER,
	XFDASHBOARD_CONTENT_FITTING_STRETCH,
	XFDASHBOARD_CONTENT_FITTING_REPEAT_X,
	XFDASHBOARD_CONTENT_FITTING_REPEAT_Y,
	XFDASHBOARD_CONTENT_FITTING_REPEAT_XY,
} XfdashboardContentFitting;


/* Interface declaration */
#define XFDASHBOARD_TYPE_CONTENT				(xfdashboard_content_get_type())
#define XFDASHBOARD_CONTENT(obj)				(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_CONTENT, XfdashboardContent))
#define XFDASHBOARD_IS_CONTENT(obj)				(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_CONTENT))
#define XFDASHBOARD_CONTENT_GET_IFACE(obj)		(G_TYPE_INSTANCE_GET_INTERFACE((obj), XFDASHBOARD_TYPE_CONTENT, XfdashboardContentInterface))

typedef struct _XfdashboardContent				XfdashboardContent;
typedef struct _XfdashboardContentInterface		XfdashboardContentInterface;

/**
 * XfdashboardContentInterface:
 * @get_preferred_size: virtual function; should be overridden by subclasses
 *   of #XfdashboardContent that have a natural size
 * @draw: virtual function; called each time the content needs to paint
 * @attached: Class handler for the #XfdashboardContent::attached signal
 * @detached: Class handler for the #XfdashboardContent::detached signal
 * @invalidate: Class handler for the #XfdashboardContent::invalidate signal
 *
 * The #XfdashboardContentInterface structure contains only private data
 */
struct _XfdashboardContentInterface
{
	/*< private >*/
	/* Parent class */
	GTypeInterface					g_iface;

	/*< public >*/
	/* Virtual functions */
	gboolean (*get_preferred_size)(XfdashboardContent *self,
									gint inWidth,
									gint inHeight,
									gint *outPreferredWidth,
									gint *outPreferredHeight);
	void (*draw)(XfdashboardContent *self,
					gint inWidth,
					gint inHeight,
					GtkSnapshot *inSnapshot);

	/* Signals */
	void (*attached)(XfdashboardContent *self, GtkWidget *inWidget);
	void (*detached)(XfdashboardContent *self, GtkWidget *inWidget);
	void (*invalidate)(XfdashboardContent *self);
};


/* Public API */
GType xfdashboard_content_get_type(void) G_GNUC_CONST;

gboolean xfdashboard_content_get_preferred_size(XfdashboardContent *self,
												gint inWidth,
												gint inHeight,
												gint *outPreferredWidth,
												gint *outPreferredHeight);
void xfdashboard_content_draw(XfdashboardContent *self,
								gint inWidth,
								gint inHeight,
								GtkSnapshot *inSnapshot);

void xfdashboard_content_invalidate(XfdashboardContent *self);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_CONTENT__ */
