/*
 * search-manager: Single-instance managing registration of search providers and
 *                 contexts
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

#ifndef __LIBXFDASHBOARD_SEARCH_MANAGER__
#define __LIBXFDASHBOARD_SEARCH_MANAGER__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <glib-object.h>

#include <libxfdashboard/search-provider.h>
#include <libxfdashboard/search-context.h>

G_BEGIN_DECLS

/* Object declaration */
#define XFDASHBOARD_TYPE_SEARCH_MANAGER				(xfdashboard_search_manager_get_type())
#define XFDASHBOARD_SEARCH_MANAGER(obj)				(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_SEARCH_MANAGER, XfdashboardSearchManager))
#define XFDASHBOARD_IS_SEARCH_MANAGER(obj)			(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_SEARCH_MANAGER))
#define XFDASHBOARD_SEARCH_MANAGER_CLASS(klass)		(G_TYPE_CHECK_CLASS_CAST((klass), XFDASHBOARD_TYPE_SEARCH_MANAGER, XfdashboardSearchManagerClass))
#define XFDASHBOARD_IS_SEARCH_MANAGER_CLASS(klass)	(G_TYPE_CHECK_CLASS_TYPE((klass), XFDASHBOARD_TYPE_SEARCH_MANAGER))
#define XFDASHBOARD_SEARCH_MANAGER_GET_CLASS(obj)	(G_TYPE_INSTANCE_GET_CLASS((obj), XFDASHBOARD_TYPE_SEARCH_MANAGER, XfdashboardSearchManagerClass))

typedef struct _XfdashboardSearchManager			XfdashboardSearchManager;
typedef struct _XfdashboardSearchManagerClass		XfdashboardSearchManagerClass;
typedef struct _XfdashboardSearchManagerPrivate		XfdashboardSearchManagerPrivate;

/**
 * XfdashboardSearchManager:
 *
 * The #XfdashboardSearchManager structure contains only private data and
 * should be accessed using the provided API
 */
struct _XfdashboardSearchManager
{
	/*< private >*/
	/* Parent instance */
	GObject							parent_instance;

	/* Private structure */
	XfdashboardSearchManagerPrivate	*priv;
};

/**
 * XfdashboardSearchManagerClass:
 * @registered: Class handler for the #XfdashboardSearchManagerClass::registered signal
 * @unregistered: Class handler for the #XfdashboardSearchManagerClass::unregistered signal
 * @context_added: Class handler for the #XfdashboardSearchManagerClass::context-added signal
 * @context_removed: Class handler for the #XfdashboardSearchManagerClass::context-removed signal
 *
 * The #XfdashboardSearchManagerClass structure contains only private data
 */
struct _XfdashboardSearchManagerClass
{
	/*< private >*/
	/* Parent class */
	GObjectClass					parent_class;

	/*< public >*/
	/* Signals */
	void (*registered)(XfdashboardSearchManager *self, XfdashboardSearchProvider *inProvider);
	void (*unregistered)(XfdashboardSearchManager *self, XfdashboardSearchProvider *inProvider);

	void (*context_added)(XfdashboardSearchManager *self, XfdashboardSearchContext *inContext);
	void (*context_removed)(XfdashboardSearchManager *self, XfdashboardSearchContext *inContext);
};


/* Public API */
GType xfdashboard_search_manager_get_type(void);

gboolean xfdashboard_search_manager_register(XfdashboardSearchManager *self,
												const gchar *inID,
												GType inProviderType);
gboolean xfdashboard_search_manager_unregister(XfdashboardSearchManager *self,
												const gchar *inID);
GList* xfdashboard_search_manager_get_registered(XfdashboardSearchManager *self);
gboolean xfdashboard_search_manager_has_registered_id(XfdashboardSearchManager *self,
														const gchar *inID);
XfdashboardSearchProvider* xfdashboard_search_manager_get_provider_by_id(XfdashboardSearchManager *self,
																			const gchar *inID);

XfdashboardSearchContext* xfdashboard_search_manager_get_context(XfdashboardSearchManager *self,
																	const gchar *inContextID);
XfdashboardSearchContext* xfdashboard_search_manager_get_context_for_widget(XfdashboardSearchManager *self,
																			const gchar *inContextID,
																			GtkWidget *inWidget);

gboolean xfdashboard_search_manager_handle_key_event(XfdashboardSearchManager *self,
														GtkEventControllerKey *inController);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_SEARCH_MANAGER__ */
