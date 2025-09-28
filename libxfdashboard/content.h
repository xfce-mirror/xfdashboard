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
	gboolean (*get_preferred_size)(XfdashboardContent *self, GtkWidget *inWidget, gint *outWidth, gint *outHeight);
	void (*draw)(XfdashboardContent *self, GtkWidget *inWidget, gint inWidth, gint inHeight, GtkSnapshot *inSnapshot);

	/* Signals */
	void (*attached)(XfdashboardContent *self, GtkWidget *inWidget);
	void (*detached)(XfdashboardContent *self, GtkWidget *inWidget);
	void (*invalidate)(XfdashboardContent *self);
};


/* Public API */
GType xfdashboard_content_get_type(void) G_GNUC_CONST;

gboolean xfdashboard_content_get_preferred_size(XfdashboardContent *self,
												GtkWidget *inWidget,
												gint *outWidth,
												gint *outHeight);
void xfdashboard_content_draw(XfdashboardContent *self,
								GtkWidget *inWidget,
								gint inWidth,
								gint inHeight,
								GtkSnapshot *inSnapshot);

void xfdashboard_content_invalidate(XfdashboardContent *self);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_CONTENT__ */
