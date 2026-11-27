/*
 * search-result-actor: A fallback actor used to show a search result item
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

#ifndef __LIBXFDASHBOARD_SEARCH_RESULT_ACTOR__
#define __LIBXFDASHBOARD_SEARCH_RESULT_ACTOR__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <libxfdashboard/button.h>

G_BEGIN_DECLS

/* Object declaration */
#define XFDASHBOARD_TYPE_SEARCH_RESULT_ACTOR				(xfdashboard_search_result_actor_get_type())
#define XFDASHBOARD_SEARCH_RESULT_ACTOR(obj)				(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_SEARCH_RESULT_ACTOR, XfdashboardSearchResultActor))
#define XFDASHBOARD_IS_SEARCH_RESULT_ACTOR(obj)				(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_SEARCH_RESULT_ACTOR))
#define XFDASHBOARD_SEARCH_RESULT_ACTOR_CLASS(klass)		(G_TYPE_CHECK_CLASS_CAST((klass), XFDASHBOARD_TYPE_SEARCH_RESULT_ACTOR, XfdashboardSearchResultActorClass))
#define XFDASHBOARD_IS_SEARCH_RESULT_ACTOR_CLASS(klass)		(G_TYPE_CHECK_CLASS_TYPE((klass), XFDASHBOARD_TYPE_SEARCH_RESULT_ACTOR))
#define XFDASHBOARD_SEARCH_RESULT_ACTOR_GET_CLASS(obj)		(G_TYPE_INSTANCE_GET_CLASS((obj), XFDASHBOARD_TYPE_SEARCH_RESULT_ACTOR, XfdashboardSearchResultActorClass))

typedef struct _XfdashboardSearchResultActor				XfdashboardSearchResultActor;
typedef struct _XfdashboardSearchResultActorClass			XfdashboardSearchResultActorClass;
typedef struct _XfdashboardSearchResultActorPrivate			XfdashboardSearchResultActorPrivate;

/**
 * XfdashboardSearchResultActor:
 *
 * The #XfdashboardSearchResultActor structure contains only private data and
 * should be accessed using the provided API
 */
struct _XfdashboardSearchResultActor
{
	/*< private >*/
	/* Parent instance */
	XfdashboardButton						parent_instance;

	/* Private structure */
	XfdashboardSearchResultActorPrivate		*priv;
};

/**
 * XfdashboardSearchResultActorClass:
 *
 * The #XfdashboardSearchResultActorClass structure contains only private data
 */
struct _XfdashboardSearchResultActorClass
{
	/*< private >*/
	/* Parent class */
	XfdashboardButtonClass					parent_class;

	/*< public >*/
	/* Virtual functions */
};


/* Public API */
GType xfdashboard_search_result_actor_get_type(void) G_GNUC_CONST;

GtkWidget* xfdashboard_search_result_actor_new(const gchar *inTitle,
												const gchar *inDescription,
												XfdashboardImageInfo *inIcon);

gboolean xfdashboard_search_result_actor_get_show_description(XfdashboardSearchResultActor *self);
void xfdashboard_search_result_actor_set_show_description(XfdashboardSearchResultActor *self,
															gboolean inShowDescription);

const gchar* xfdashboard_search_result_actor_get_format_title_only(XfdashboardSearchResultActor *self);
void xfdashboard_search_result_actor_set_format_title_only(XfdashboardSearchResultActor *self,
															const gchar *inFormat);

const gchar* xfdashboard_search_result_actor_get_format_title_description(XfdashboardSearchResultActor *self);
void xfdashboard_search_result_actor_set_format_title_description(XfdashboardSearchResultActor *self,
																	const gchar *inFormat);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_SEARCH_RESULT_ACTOR__ */
