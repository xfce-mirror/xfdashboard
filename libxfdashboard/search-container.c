/*
 * search-container: A container for results from a search provider which has a
 *                   header and container for items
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

/**
 * SECTION:search-container
 * @short_description: A container showing the results of a search provider
 *   for a search request
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardSearchContainer bundles the results of a single
 * #XfdashboardSearchProvider for the current search request. It is created by
 * #XfdashboardSearchView for each search provider added to the associated
 * #XfdashboardSearchContext and shows the results either as an interactive list
 * or in the view mode registered for the search provider and currently active.
 * Updating the result set visually is handled by this container.
 *
 * The container provides the spacing between its results and a title format
 * which is used to display the name of the search provider. Both can be
 * queried and changed by the user interface.
 *
 * <note><para>
 * This container is an internal widget and is not meant to be created directly
 * by applications. Use #XfdashboardSearchView to show search results.
 * </para></note>
 */

#include <libxfdashboard/search-container.h>

#include <glib/gi18n-lib.h>
#include <gdk/gdk.h>
#include <math.h>

#include <libxfdashboard/box-layout.h>
#include <libxfdashboard/button.h>
#include <libxfdashboard/enums.h>
#include <libxfdashboard/image-info.h>
#include <libxfdashboard/label.h>
#include <libxfdashboard/selection-controller.h>
#include <libxfdashboard/stylable.h>
#include <libxfdashboard/view.h>
#include <libxfdashboard/view-modable.h>
#include <libxfdashboard/utils.h>
#include <libxfdashboard/debug.h>


/* Define this class in GObject system */
static void _xfdashboard_search_container_focusable_iface_init(XfdashboardFocusableInterface *iface);
static void _xfdashboard_search_container_view_modable_iface_init(XfdashboardViewModableInterface *iface);

struct _XfdashboardSearchContainerPrivate
{
	/* Properties related */
	XfdashboardSearchContext			*context;
	XfdashboardSearchProvider			*provider;

	gint								spacing;
	gchar								*titleFormat;

	// TODO: gint						initialResultsCount;
	// TODO: gint						moreResultsCount;

	/* Instance related */
	gulong								beginSearchID;
	gulong								lastSearchID;

	GtkWidget							*headerWidget;
	GtkWidget							*errorWidget;
	GtkWidget							*itemsContainer;
	XfdashboardLayoutManager			*layout;

	GHashTable							*mapping;
	XfdashboardSearchTerms				*lastSearchTerms;
	XfdashboardSearchResultSet			*lastResultSet;

	// TODO: gboolean					maxResultsItemsCountSet;
	// TODO: gint						maxResultsItemsCount;
	// TODO: ClutterActor				*moreResultsLabelActor;
	// TODO: ClutterActor				*allResultsLabelActor;
};

G_DEFINE_TYPE_WITH_CODE(XfdashboardSearchContainer,
						xfdashboard_search_container,
						XFDASHBOARD_TYPE_ACTOR,
						G_ADD_PRIVATE(XfdashboardSearchContainer)
						G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_FOCUSABLE, _xfdashboard_search_container_focusable_iface_init)
						G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_VIEW_MODABLE, _xfdashboard_search_container_view_modable_iface_init))

/* Properties */
enum
{
	PROP_0,

	PROP_CONTEXT,
	PROP_PROVIDER,

	PROP_SPACING,
	PROP_TITLE_FORMAT,

	// TODO: PROP_INITIAL_RESULTS_SIZE,
	// TODO: PROP_MORE_RESULTS_SIZE,

	/* Overriden properties of interface: XfdashboardViewModable */
	PROP_ACTIVE_VIEW_MODE,

	PROP_LAST
};

static GParamSpec* XfdashboardSearchContainerProperties[PROP_LAST]={ 0, };

/* Signals */
enum
{
	SIGNAL_PROVIDER_CLICKED,
	SIGNAL_RESULTS_UPDATED,

	SIGNAL_LAST
};

static guint XfdashboardSearchContainerSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

#define DEFAULT_INITIAL_RESULT_SIZE		5
#define DEFAULT_MORE_RESULT_SIZE		5

/* A result item widget is going to be destroyed */
static void _xfdashboard_search_container_on_result_widget_destroy(XfdashboardSearchContainer *self,
																	gpointer inUserData)
{
	XfdashboardSearchContainerPrivate	*priv;
	GtkWidget							*widget;
	GHashTableIter						iter;
	GVariant							*key;
	GtkWidget							*value;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(self));
	g_return_if_fail(GTK_IS_WIDGET(inUserData));

	priv=self->priv;
	widget=GTK_WIDGET(inUserData);

	/* First disconnect signal handlers from widget before modifying mapping
	 * hash table and to prevent getting this signal handler called again.
	 */
	g_signal_handlers_disconnect_by_data(widget, self);

	/* Iterate through mapping and remove each key whose value matches the
	 * widget going to be destroyed and remove it from mapping hash table.
	 */
	g_hash_table_iter_init(&iter, priv->mapping);
	while(g_hash_table_iter_next(&iter, (gpointer*)&key, (gpointer*)&value))
	{
		/* If value of key iterated matches the widget going to be destroyed,
		 * remove it from mapping.
		 */
		if(value==widget) g_hash_table_iter_remove(&iter);
	}
}

/* Find nearest child to provided child beyond the Y coordinate of a border */
static GtkWidget* _xfdashboard_search_container_find_child_beyond_y(XfdashboardSearchContainer *self,
																	GtkWidget *inChild,
																	gint inDistanceY)
{
	graphene_rect_t							bounds;
	graphene_point_t						borderPoint;
	graphene_point_t						childCenter;
	GtkWidget								*iter;
	graphene_point_t						iterPoint;

	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(self), NULL);
	g_return_val_if_fail(GTK_IS_WIDGET(inChild), NULL);

	/* Check that provided child is a child of this view */
	if(!xfdashboard_actor_contains_child(XFDASHBOARD_ACTOR(self), inChild))
	{
		GtkWidget						*parent;

		parent=gtk_widget_get_parent(inChild);
		g_warning("%s is a child of %s but must be a child of %s",
					G_OBJECT_TYPE_NAME(inChild),
					parent ? G_OBJECT_TYPE_NAME(parent) : "<nil>",
					G_OBJECT_TYPE_NAME(self));

		return(NULL);
	}

	/* If distance is zero, then it will find itself */
	if(inDistanceY==0) return(inChild);

	/* Get reference point (depending on distance) of child where to begin the
	 * iteration from to find the requested child in distance and adjust by
	 * requested distance.
	 */
	if(!gtk_widget_compute_bounds(inChild, GTK_WIDGET(self), &bounds))
	{
		g_warning("Could not determine center coordinates of child %s in its parent %s",
					G_OBJECT_TYPE_NAME(inChild),
					G_OBJECT_TYPE_NAME(self));

		return(NULL);
	}

	if(inDistanceY<0) graphene_rect_get_bottom_left(&bounds, &borderPoint);
		else graphene_rect_get_top_left(&bounds, &borderPoint);

	borderPoint.y+=inDistanceY;

	/* Get center point of child to detect if we are still in same row while
	 * iterating through children.
	 */
	graphene_rect_get_center(&bounds, &childCenter);

	/* Iterate through children in backwards and find the first child whose
	 * bottom Y coordindate is lower than the border Y coordinate, if we are
	 * moving up, or iterate forward through children and find the first child
	 * whose top Y coordindate is greater than the border Y coordinate, if we
	 * are moving down. That is the row to lookup child which is in the same
	 * column, i.e. the X coordinate of center point is within top/bottom-left
	 * and top/bottom-right coordinate.
	 */
	iter=inChild;
	do
	{
		/* Get next child in direction to iterate */
		if(inDistanceY<0) iter=gtk_widget_get_prev_sibling(iter);
			else iter=gtk_widget_get_next_sibling(iter);

		/* Check if currently iterated child is in first row beyond Y coordinate
		 * of border in direction to iterate.
		 */
		if(iter && gtk_widget_compute_bounds(iter, GTK_WIDGET(self), &bounds))
		{
			/* Get top-left (moving down) or bottom-left (mocving up) point of
			 * bounds of currently iterated child depending on direction of
			 * iteration.
			 */
			if(inDistanceY<0) graphene_rect_get_bottom_left(&bounds, &iterPoint);
				else graphene_rect_get_top_left(&bounds, &iterPoint);

			/* Check if determined point is beyond Y coordinate of border in
			 * respect of direction of iteration.
			 */
			if((inDistanceY<0 && iterPoint.y<=borderPoint.y) ||
				(inDistanceY>0 && iterPoint.y>=borderPoint.y))
			{
				/* We are now in a row beyond border coordinate, so lookup now
				 * the child in the same column as the provided child or the
				 * first one beyond the X coordinate of center point in
				 * direction of iteration.
				 */
				if(bounds.origin.x<=childCenter.x &&
					(bounds.origin.x+bounds.size.width)>=childCenter.x)
				{
					return(iter);
				}

				if((inDistanceY<0 && (bounds.origin.x+bounds.size.width)<=childCenter.x) ||
					(inDistanceY>0 && bounds.origin.x>=childCenter.x))
				{
					return(iter);
				}
			}
		}
	}
	while(iter);

	/* If we get here, we did not find a matching child */
	return(NULL);
}

/* Determine the page size of view */
static gint _xfdashboard_search_container_get_page_size(XfdashboardSearchContainer *self,
														GtkWidget *inChild)
{
	GtkWidget					*child;
	graphene_rect_t				bounds;
	gint						topY;
	gint						bottomY;
	gint						pageSize;

	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(self), 0);
	g_return_val_if_fail(GTK_IS_WIDGET(inChild), 0);

	/* Beginning from provided child go up and find first child which needs
	 * scrolling. If no child is found, use the first child of view.
	 */
	child=gtk_widget_get_prev_sibling(inChild);
	while(child && !xfdashboard_view_need_scroll_for_child(XFDASHBOARD_VIEW(self), child, NULL, NULL))
	{
		child=gtk_widget_get_prev_sibling(child);
	}
	if(!child) child=gtk_widget_get_first_child(GTK_WIDGET(self));

	topY=0;
	if(gtk_widget_compute_bounds(child, GTK_WIDGET(self), &bounds))
	{
		topY=graphene_rect_get_y(&bounds);
	}

	/* Beginning from provided child go down and find first child which needs
	 * scrolling. If no child is found, use the last child of view.
	 */
	child=gtk_widget_get_next_sibling(inChild);
	while(child && !xfdashboard_view_need_scroll_for_child(XFDASHBOARD_VIEW(self), child, NULL, NULL))
	{
		child=gtk_widget_get_next_sibling(child);
	}
	if(!child) child=gtk_widget_get_last_child(GTK_WIDGET(self));

	bottomY=0;
	if(gtk_widget_compute_bounds(child, GTK_WIDGET(self), &bounds))
	{
		bottomY=graphene_rect_get_y(&bounds);
	}

	/* Get distance between top and bottom child we found, because that is the
	 * page size to return.
	 */
	pageSize=bottomY-topY;

	/* Return page size */
	return(pageSize);
}

/* Prepare view for activated "list" mode */
static void _xfdashboard_search_container_list_view_mode_activate(XfdashboardViewModable *inViewModable,
																	gpointer inUserData)
{
	XfdashboardSearchContainer			*self;
	XfdashboardSearchContainerPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(inViewModable));
	g_return_if_fail(XFDASHBOARD_IS_VIEW_MODE(inUserData));

	self=XFDASHBOARD_SEARCH_CONTAINER(inViewModable);
	priv=self->priv;

	/* Set up view for view mode "list" */
	priv->layout=xfdashboard_box_layout_new();
	xfdashboard_box_layout_set_orientation(XFDASHBOARD_BOX_LAYOUT(priv->layout), GTK_ORIENTATION_VERTICAL);
	xfdashboard_box_layout_set_spacing(XFDASHBOARD_BOX_LAYOUT(priv->layout), priv->spacing);
	xfdashboard_actor_set_layout_manager(XFDASHBOARD_ACTOR(priv->itemsContainer), priv->layout);
}

/* Clean up view for deactivated "list" mode */
static void _xfdashboard_search_container_list_view_mode_deactivate(XfdashboardViewModable *inViewModable,
																	gpointer inUserData)
{
	XfdashboardSearchContainer			*self;
	XfdashboardSearchContainerPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(inViewModable));
	g_return_if_fail(XFDASHBOARD_IS_VIEW_MODE(inUserData));

	self=XFDASHBOARD_SEARCH_CONTAINER(inViewModable);
	priv=self->priv;

	/* Reset view */
	xfdashboard_actor_set_layout_manager(XFDASHBOARD_ACTOR(priv->itemsContainer), NULL);
	priv->layout=NULL;
}

/* Update view for layout changes in "list" mode */
static void _xfdashboard_search_container_list_view_mode_layout_changed(XfdashboardViewModable *inViewModable,
																		gpointer inUserData)
{
	XfdashboardSearchContainer			*self;
	XfdashboardSearchContainerPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(inViewModable));
	g_return_if_fail(XFDASHBOARD_IS_VIEW_MODE(inUserData));

	self=XFDASHBOARD_SEARCH_CONTAINER(inViewModable);
	priv=self->priv;

	/* Layout changed of view mode "list" */
	xfdashboard_box_layout_set_spacing(XFDASHBOARD_BOX_LAYOUT(priv->layout), priv->spacing);
}

/* Child child for "list" mode */
static GtkWidget* _xfdashboard_search_container_list_view_mode_create_child(XfdashboardViewModable *inViewModable,
																				gpointer inHints,
																				gpointer inUserData)
{
	XfdashboardSearchContainer			*self;
	XfdashboardSearchContainerPrivate	*priv;
	GVariant							*resultItem;
	XfdashboardViewMode					*activeViewMode;
	GtkWidget							*widget;
	gchar								*title;
	gchar								*description;
	XfdashboardImageInfo				*icon;

	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(inViewModable), NULL);
	g_return_val_if_fail(inHints, NULL);
	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_MODE(inUserData), NULL);

	self=XFDASHBOARD_SEARCH_CONTAINER(inViewModable);
	priv=self->priv;
	resultItem=(GVariant*)inHints;

	/* Get active vide mode */
	activeViewMode=xfdashboard_view_modable_get_active_view_mode(XFDASHBOARD_VIEW_MODABLE(self));
	if(!activeViewMode)
	{
		g_critical("No active view mode to create a result item widget for search provider '%s' with ID '%s'",
					xfdashboard_search_provider_get_name(priv->provider),
					xfdashboard_search_provider_get_id(priv->provider));
		return(NULL);
	}

	/* The view mode is NOT created by any search provider, so create a result
	 * item actor.
	 */
	title=xfdashboard_search_provider_get_result_name(priv->provider, resultItem);
	description=xfdashboard_search_provider_get_result_description(priv->provider, resultItem);
	icon=xfdashboard_search_provider_get_result_icon(priv->provider, resultItem);

	widget=xfdashboard_search_result_actor_new(title, description, icon);
	if(!widget)
	{
		/* Release allocated resources */
		if(icon) xfdashboard_image_info_unref(icon);
		if(description) g_free(description);
		if(title) g_free(title);

		/* Return NULL to indicate failure */
		g_critical("Could not create widget for list view mode at %s",
					G_OBJECT_TYPE_NAME(self));
		return(NULL);
	}

	/* Because we created the widget and not by a view mode provided by search
	 * provider, let search provider set up the widget.
	 */
	if(!xfdashboard_search_provider_setup_result_widget(priv->provider,
														resultItem,
														XFDASHBOARD_SEARCH_RESULT_ACTOR(widget),
														activeViewMode))
	{
		/* Setting up widget by search provider failed, so its state is unsure
		 * and unreliable. So clean up and return NULL to indicate error.
		 */
		g_critical("Search provider '%s' with ID '%s' failed to set up widget %s at %s",
					xfdashboard_search_provider_get_name(priv->provider),
					xfdashboard_search_provider_get_id(priv->provider),
					G_OBJECT_TYPE_NAME(widget),
					G_OBJECT_TYPE_NAME(self));

		/* Release allocated resources */
		if(widget) g_object_unref(widget);
		if(icon) xfdashboard_image_info_unref(icon);
		if(description) g_free(description);
		if(title) g_free(title);

		/* Return NULL to indicate failure */
		return(NULL);
	}

	/* Set widget properties for list entries */
	gtk_widget_set_halign(widget, GTK_ALIGN_FILL);
	gtk_widget_set_valign(widget, GTK_ALIGN_FILL);
	gtk_widget_set_hexpand(widget, TRUE);
	gtk_widget_set_vexpand(widget, FALSE);

	/* Release allocated resources */
	if(icon) xfdashboard_image_info_unref(icon);
	if(description) g_free(description);
	if(title) g_free(title);

	/* Style widget */
	xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(widget), "result-item");

	/* Return created widget */
	return(widget);
}

/* Find next child in target direction in "list" mode */
static GtkWidget* _xfdashboard_search_container_list_view_mode_find_child(XfdashboardViewModable *inViewModable,
																			GtkWidget *inChild,
																			XfdashboardSelectionTarget inDirection,
																			gpointer inUserData)
{
	XfdashboardSearchContainer			*self;
	XfdashboardViewMode					*viewMode;
	GtkWidget							*currentChild;
	GtkWidget							*newChild;

	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(inViewModable), NULL);
	g_return_val_if_fail(GTK_IS_WIDGET(inChild), NULL);
	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_MODE(inUserData), NULL);

	self=XFDASHBOARD_SEARCH_CONTAINER(inViewModable);
	viewMode=XFDASHBOARD_VIEW_MODE(inUserData);
	currentChild=inChild;
	newChild=NULL;

	/* Find target selection. Note that no view mode in search container should
	 * keep the selection in its container, e.g. by wrapping from end to
	 * beginning or anything like this, if there is no new selection possible in
	 * requested direction. Instead return NULL as new selection to indicate
	 * that no selection is possible.
	 */
	switch(inDirection)
	{
		case XFDASHBOARD_SELECTION_TARGET_LEFT:
		case XFDASHBOARD_SELECTION_TARGET_RIGHT:
		case XFDASHBOARD_SELECTION_TARGET_PAGE_LEFT:
		case XFDASHBOARD_SELECTION_TARGET_PAGE_RIGHT:
			/* Do nothing here in list mode */
			break;

		case XFDASHBOARD_SELECTION_TARGET_UP:
			/* Iterate from child before provided child backwards and return the
			 * first visible widget found.
			 */
			for(newChild=gtk_widget_get_prev_sibling(inChild); newChild; newChild=gtk_widget_get_prev_sibling(newChild))
			{
				/* If this widget is visible, it is the new child and break the
				 * loop. If we get to end of loop, new child will be NULL.
				 */
				if(gtk_widget_get_visible(newChild)) break;
			}
			break;

		case XFDASHBOARD_SELECTION_TARGET_DOWN:
			/* Iterate from child after provided child forward and return the
			 * first visible  widget found.
			 */
			for(newChild=gtk_widget_get_next_sibling(inChild); newChild; newChild=gtk_widget_get_next_sibling(newChild))
			{
				/* If this widget is visible, it is the new child and break the
				 * loop. If we get to end of loop, new child will be NULL.
				 */
				if(gtk_widget_get_visible(newChild)) break;
			}
			break;

		case XFDASHBOARD_SELECTION_TARGET_PAGE_UP:
		case XFDASHBOARD_SELECTION_TARGET_PAGE_DOWN:
			{
				gint						pageSize;

				/* Get page size */
				pageSize=_xfdashboard_search_container_get_page_size(self, inChild);
				if(pageSize<0)
				{
					g_warning("Could not determine page size for %s",
								G_OBJECT_TYPE_NAME(self));
					break;
				}

				/* Find child in distance of page size from current selection */
				if(inDirection==XFDASHBOARD_SELECTION_TARGET_PAGE_UP) pageSize=-pageSize;

				newChild=_xfdashboard_search_container_find_child_beyond_y(self, inChild, pageSize);
			}
			break;

		default:
			{
				gchar					*valueName;

				valueName=xfdashboard_get_enum_value_name(XFDASHBOARD_TYPE_SELECTION_TARGET, inDirection);
				g_critical("Object %s does not handle direction of type %s in view-mode '%s'.",
							G_OBJECT_TYPE_NAME(self),
							valueName,
							xfdashboard_view_mode_get_id(viewMode));
				g_free(valueName);
			}
			break;
	}

	/* If new child was found but is the same the current one, then we did not
	 * find a new child and we set new child to NULL.
	 */
	if(newChild==currentChild) newChild=NULL;

	/* Return new child found */
	XFDASHBOARD_DEBUG(self, ACTOR,
						"Found child %s at %s for current child %s in direction %u",
						newChild ? G_OBJECT_TYPE_NAME(newChild) : "<nil>",
						G_OBJECT_TYPE_NAME(self),
						inChild ? G_OBJECT_TYPE_NAME(inChild) : "<nil>",
						inDirection);
	return(newChild);
}

/* Determine if we should handle the context signal of provided search ID and
 * provided search context. This function can only be called once as the last
 * handled search ID will be updated if it should be handled.
 */
static gboolean _xfdashboard_search_container_should_handle_search_id_for_context(XfdashboardSearchContainer *self,
																					XfdashboardSearchContext *inContext,
																					gulong inSearchID)
{
	XfdashboardSearchContainerPrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(self), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_CONTEXT(inContext), FALSE);

	priv=self->priv;

	/* Only if provided search context matches the one this container is bound
	 * to.
	 */
	if(inContext!=priv->context) return(FALSE);

	/* This search ID must be higher or equal than the search ID when the last
	 * search began.
	 */
	if(inSearchID<=priv->beginSearchID) return(FALSE);

	/* This search ID must be higher than the last search ID handled */
	if(inSearchID<=priv->lastSearchID) return(FALSE);

	/* If we get here, we should handle the search result of this search ID.
	 * Update last handled ID and return TRUE.
	 */
	priv->lastSearchID=inSearchID;
	return(TRUE);
}

/* Determine if we should handle the search result of provided search ID of
 * provided search provider. This function can only be called once as the last
 * handled search ID will be updated if it should be handled.
 */
static gboolean _xfdashboard_search_container_should_handle_search_id_for_provider(XfdashboardSearchContainer *self,
																					XfdashboardSearchProvider *inProvider,
																					gulong inSearchID)
{
	XfdashboardSearchContainerPrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(self), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(inProvider), FALSE);

	priv=self->priv;

	/* Only if provided search provider matches the one this container is
	 * bound to.
	 */
	if(inProvider!=priv->provider) return(FALSE);

	/* This search ID must be higher or equal than the search ID when the last
	 * search began.
	 */
	if(inSearchID<=priv->beginSearchID) return(FALSE);

	/* This search ID must be higher than the last search ID handled */
	if(inSearchID<=priv->lastSearchID) return(FALSE);

	/* If we get here, we should handle the search result of this search ID.
	 * Update last handled ID and return TRUE.
	 */
	priv->lastSearchID=inSearchID;
	return(TRUE);
}

/* A new search has begun at search context */
static void _xfdashboard_search_container_on_context_search_begin(XfdashboardSearchContainer *self,
																	gulong inSearchID,
																	gpointer inUserData)
{
	XfdashboardSearchContainerPrivate		*priv;
	XfdashboardSearchContext				*context;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(self));
	g_return_if_fail(XFDASHBOARD_IS_SEARCH_CONTEXT(inUserData));

	priv=self->priv;
	context=XFDASHBOARD_SEARCH_CONTEXT(inUserData);

	/* If we should not handle search ID of this new search, then do nothing */
	if(_xfdashboard_search_container_should_handle_search_id_for_context(self, context, inSearchID))
	{
		priv->beginSearchID=inSearchID;

		/* Ensure items container is empty for new search */
		xfdashboard_actor_remove_all_children(XFDASHBOARD_ACTOR(priv->itemsContainer));
	}
}

/* A search has ended at search context */
static void _xfdashboard_search_container_on_context_search_end(XfdashboardSearchContainer *self,
																	gulong inSearchID,
																	gpointer inUserData)
{
	XfdashboardSearchContainerPrivate		*priv;
	XfdashboardSearchContext				*context;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(self));
	g_return_if_fail(XFDASHBOARD_IS_SEARCH_CONTEXT(inUserData));

	priv=self->priv;
	context=XFDASHBOARD_SEARCH_CONTEXT(inUserData);

	/* If we should not handle search ID of ended search, then do nothing */
	if(_xfdashboard_search_container_should_handle_search_id_for_context(self, context, inSearchID))
	{
		/* Ensure items container is empty for a possible new search */
		xfdashboard_actor_remove_all_children(XFDASHBOARD_ACTOR(priv->itemsContainer));
	}
}

/* The provider starts a search request */
static void _xfdashboard_search_container_on_context_provider_searching(XfdashboardSearchContainer *self,
																		XfdashboardSearchProvider *inProvider,
																		gulong inSearchID,
																		XfdashboardSearchTerms *inTerms,
																		gpointer inUserData)
{
	XfdashboardSearchContainerPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(self));
	g_return_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(inProvider));
	g_return_if_fail(inTerms);
	g_return_if_fail(XFDASHBOARD_IS_SEARCH_CONTEXT(inUserData));

	priv=self->priv;

	/* If we should not handle search ID of this beginning search, then do
	 * nothing. But also do not update the last handled search ID as this signal
	 * is always paired with either a following "provider-result" or a following
	 * "provider-error" with the same search ID. Therefore do not use
	 * _xfdashboard_search_container_should_handle_search_id_for_provider()!
	 */
	if(inProvider!=priv->provider ||
		inSearchID<=priv->beginSearchID ||
		inSearchID<=priv->lastSearchID)
	{
		XFDASHBOARD_DEBUG(self, SEARCH,
							"Cannot handle search ID %lu because last search ID %lu is higher",
							inSearchID,
							priv->lastSearchID);
		return;
	}

	/* If we get here, the search ID should be handled, so remember the search
	 * terms of this search ID.
	 */
	if(priv->lastSearchTerms)
	{
		xfdashboard_search_terms_unref(priv->lastSearchTerms);
		priv->lastSearchTerms=NULL;
	}

	priv->lastSearchTerms=xfdashboard_search_terms_ref(inTerms);
}

/* The provider succeeded a search request and has results */
static void _xfdashboard_search_container_on_context_provider_success(XfdashboardSearchContainer *self,
																		XfdashboardSearchProvider *inProvider,
																		gulong inSearchID,
																		XfdashboardSearchResultSet *inResultSet,
																		gpointer inUserData)
{
	XfdashboardSearchContainerPrivate		*priv;
	GList									*resultSet;
	GList									*iter;
	GtkWidget								*widget;
	GtkWidget								*lastWidget;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(self));
	g_return_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(inProvider));
	g_return_if_fail(XFDASHBOARD_IS_SEARCH_RESULT_SET(inResultSet));
	g_return_if_fail(XFDASHBOARD_IS_SEARCH_CONTEXT(inUserData));

	priv=self->priv;

	/* If we should not handle search ID of failed search, then do nothing */
	if(!_xfdashboard_search_container_should_handle_search_id_for_provider(self, inProvider, inSearchID))
	{
		XFDASHBOARD_DEBUG(self, SEARCH,
							"Cannot handle search ID %lu because last search ID %lu is higher",
							inSearchID,
							priv->lastSearchID);
		return;
	}

	/* We should handle this search request and it was successful, so hide
	 * error panel just in case it is visible.
	 */
	gtk_widget_set_visible(GTK_WIDGET(priv->errorWidget), FALSE);

	/* Get a sorted list of all result items of previous search (if any) and the
	 * current one. Then update result list by iterating through this list of
	 * result items and lookup the widget for each one. If no widget is found,
	 * create one and add it, but if a widget exists, move it and show it.
	 */
	lastWidget=NULL;

	if(priv->lastResultSet) resultSet=xfdashboard_search_result_set_union(priv->lastResultSet, inResultSet);
		else resultSet=xfdashboard_search_result_set_all(inResultSet);

	for(iter=resultSet; iter; iter=g_list_next(iter))
	{
		/* Skip invalid items */
		if(!iter->data) continue;

		/* Lookup widget in mapping by currently iterated result item */
		widget=g_hash_table_lookup(priv->mapping, iter->data);

		/* If widget was found, show it again. Otherwise create a widget and
		 * add it to mapping.
		 */
		if(widget)
		{
			/* Ensure widget is visible (again) */
			gtk_widget_set_visible(widget, TRUE);
		}
			else
			{
				/* Create widget for result item from active view mode and
				 * connect "destroy" signal handler to remove it from mapping
				 * when disposed.
				 */
				widget=xfdashboard_view_modable_create_child(XFDASHBOARD_VIEW_MODABLE(self), iter->data);
				if(!widget) continue;

				g_signal_connect_swapped(widget,
											"destroy",
											G_CALLBACK(_xfdashboard_search_container_on_result_widget_destroy),
											self);

				/* Add widget as value to mapping with result item as key */
				g_hash_table_insert(priv->mapping,
									g_variant_ref(iter->data),
									widget);
			}

		/* Either move existing widget or insert newly created widget behind the
		 * last widget handled in items container to keep the order of widgets
		 * in container in sync with order of result items in result set.
		 */
		xfdashboard_actor_insert_child_after(XFDASHBOARD_ACTOR(priv->itemsContainer),
												widget,
												lastWidget);

		/* Remember the widget of currently iterated result item as last one,
		 * so that following widgets are "behind" or the next widget and matches
		 * the order in result set.
		 */
		lastWidget=widget;
	}
	g_list_free_full(resultSet, (GDestroyNotify)g_variant_unref);

	/* Now remove widgets of all result items not in new search result set */
	if(priv->lastResultSet)
	{
		/* Get list of result items not in current result set anymore and
		 * iterate through all result items to remove and hide them.
		 */
		resultSet=xfdashboard_search_result_set_complement(inResultSet, priv->lastResultSet);
		for(iter=resultSet; iter; iter=g_list_next(iter))
		{
			/* Skip invalid items */
			if(!iter->data) continue;

			/* Lookup widget in mapping by currently iterated result item and
			 * hide this widget if found.
			 */
			widget=g_hash_table_lookup(priv->mapping, iter->data);
			if(widget) gtk_widget_set_visible(widget, FALSE);
		}
		g_list_free_full(resultSet, (GDestroyNotify)g_variant_unref);

		/* Release old remembered last result set */
		g_object_unref(priv->lastResultSet);
		priv->lastResultSet=NULL;
	}

	priv->lastResultSet=g_object_ref(inResultSet);

	/* Emit signal that result list container for search provider was updated */
	g_signal_emit(self, XfdashboardSearchContainerSignals[SIGNAL_RESULTS_UPDATED], 0);
}

/* The provider failed a search request */
static void _xfdashboard_search_container_on_context_provider_error(XfdashboardSearchContainer *self,
																	XfdashboardSearchProvider *inProvider,
																	gulong inSearchID,
																	GError *inError,
																	gpointer inUserData)
{
	XfdashboardSearchContainerPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(self));
	g_return_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(inProvider));
	g_return_if_fail(inError);
	g_return_if_fail(XFDASHBOARD_IS_SEARCH_CONTEXT(inUserData));

	priv=self->priv;

	/* If we should not handle search ID of failed search, then do nothing */
	if(!_xfdashboard_search_container_should_handle_search_id_for_provider(self, inProvider, inSearchID))
	{
		XFDASHBOARD_DEBUG(self, SEARCH,
							"Cannot handle search ID %lu because last search ID %lu is higher",
							inSearchID,
							priv->lastSearchID);
		return;
	}

	/* Set error message and show error panel */
	xfdashboard_label_set_text(XFDASHBOARD_LABEL(priv->errorWidget),
								inError->message ? inError->message : _("The search provider failed."));
	gtk_widget_set_visible(GTK_WIDGET(priv->errorWidget), TRUE);
}

/* The label containing icon and name of provider was clicked */
static void _xfdashboard_search_container_on_provider_header_clicked(XfdashboardSearchContainer *self, gpointer inUserData)
{
	XfdashboardSearchContainerPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(self));

	priv=self->priv;

	/* Only emit signal if search provider and context were set */
	if(priv->provider && priv->context)
	{
		g_signal_emit(self, XfdashboardSearchContainerSignals[SIGNAL_PROVIDER_CLICKED], 0);
	}
}

/* The icon of provider has changed */
static void _xfdashboard_search_container_on_provider_icon_changed(XfdashboardSearchContainer *self,
																	XfdashboardImageInfo *inOldIcon,
																	gpointer inUserData)
{
	XfdashboardSearchContainerPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(self));
	g_return_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(inUserData));

	priv=self->priv;

	/* Update icon of provider in header widget */
	xfdashboard_label_set_icon(XFDASHBOARD_LABEL(priv->headerWidget), xfdashboard_search_provider_get_icon(priv->provider));
}

/* The name of provider has changed */
static void _xfdashboard_search_container_on_provider_name_changed(XfdashboardSearchContainer *self,
																	const gchar *inOldName,
																	gpointer inUserData)
{
	XfdashboardSearchContainerPrivate		*priv;
	const gchar								*providerName;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(self));
	g_return_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(inUserData));

	priv=self->priv;

	/* Get provider name */
	providerName=xfdashboard_search_provider_get_name(priv->provider);

	/* Update name of provider in header widget */
	xfdashboard_label_set_text_va(XFDASHBOARD_LABEL(priv->headerWidget),
									priv->titleFormat ? priv->titleFormat : "%s",
									providerName);
}

/* Set up signal handlers if context and provider are set */
static void _xfdashboard_search_container_update_context_and_provider(XfdashboardSearchContainer *self,
																		XfdashboardSearchContext *inContext,
																		XfdashboardSearchProvider *inProvider)
{
	XfdashboardSearchContainerPrivate		*priv;
	XfdashboardViewMode						*viewMode;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(self));
	g_return_if_fail(!inContext || XFDASHBOARD_IS_SEARCH_CONTEXT(inContext));
	g_return_if_fail(!inProvider || XFDASHBOARD_IS_SEARCH_PROVIDER(inProvider));

	priv=self->priv;

	/* Set context if provided */
	if(inContext && !priv->context)
	{
		/* Check that no context was set yet */
		g_return_if_fail(priv->context==NULL);

		/* Set context */
		priv->context=g_object_ref(inContext);
	}

	/* Set provider if provided */
	if(inProvider)
	{
		/* Check that no provider was set yet */
		g_return_if_fail(priv->provider==NULL);

		/* Set provider */
		priv->provider=g_object_ref(inProvider);
	}

	/* If one of them is not set, delay setting up the signal connectios and
	 * actor preparation etc. until next update.
	 */
	if(!priv->context || !priv->provider) return;

	/* Get last search ID of context as search ID of last search begin */
	priv->beginSearchID=xfdashboard_search_context_get_search_id(priv->context);

	/* Set up and show container header containing icon and title of provider */
	_xfdashboard_search_container_on_provider_icon_changed(self, NULL, priv->provider);
	_xfdashboard_search_container_on_provider_name_changed(self, NULL, priv->provider);
	gtk_widget_set_visible(priv->headerWidget, TRUE);

	// TODO: /* Set class name with name of search provider for styling */
	// TODO: styleClass=g_strdup_printf("search-provider-%s", G_OBJECT_TYPE_NAME(priv->provider));
	// TODO: xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(self), styleClass);
	// TODO: g_free(styleClass);

	// TODO: /* Set class name with ID of search provider for styling */
	// TODO: styleClass=g_strdup_printf("search-provider-id-%s", xfdashboard_search_provider_get_id(priv->provider));
	// TODO: xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(self), styleClass);
	// TODO: g_free(styleClass);

	/* Connect signals to search context */
	g_signal_connect_swapped(priv->context,
								"search-begin",
								G_CALLBACK(_xfdashboard_search_container_on_context_search_begin),
								self);
	g_signal_connect_swapped(priv->context,
								"search-end",
								G_CALLBACK(_xfdashboard_search_container_on_context_search_end),
								self);
	g_signal_connect_swapped(priv->context,
								"provider-searching",
								G_CALLBACK(_xfdashboard_search_container_on_context_provider_searching),
								self);
	g_signal_connect_swapped(priv->context,
								"provider-finished",
								G_CALLBACK(_xfdashboard_search_container_on_context_provider_success),
								self);
	g_signal_connect_swapped(priv->context,
								"provider-error",
								G_CALLBACK(_xfdashboard_search_container_on_context_provider_error),
								self);

	/* Connect signals to search provider */
	g_signal_connect_swapped(priv->provider,
								"icon-changed",
								G_CALLBACK(_xfdashboard_search_container_on_provider_icon_changed),
								self);

	g_signal_connect_swapped(priv->provider,
								"name-changed",
								G_CALLBACK(_xfdashboard_search_container_on_provider_name_changed),
								self);

	/* Initialize default view modes and activate the default one */
	viewMode=xfdashboard_view_modable_add_view_mode(XFDASHBOARD_VIEW_MODABLE(self),
													"list",
													_("List"),
													NULL);
	g_signal_connect_swapped(viewMode, "activate", G_CALLBACK(_xfdashboard_search_container_list_view_mode_activate), self);
	g_signal_connect_swapped(viewMode, "deactivate", G_CALLBACK(_xfdashboard_search_container_list_view_mode_deactivate), self);
	g_signal_connect_swapped(viewMode, "layout-changed", G_CALLBACK(_xfdashboard_search_container_list_view_mode_layout_changed), self);
	g_signal_connect_swapped(viewMode, "create-child", G_CALLBACK(_xfdashboard_search_container_list_view_mode_create_child), self);
	g_signal_connect_swapped(viewMode, "find-child", G_CALLBACK(_xfdashboard_search_container_list_view_mode_find_child), self);

	xfdashboard_view_modable_set_active_view_mode(XFDASHBOARD_VIEW_MODABLE(self), viewMode);

	// TODO: Initial result set?
}

/* Set context at search container */
static void _xfdashboard_search_container_set_context(XfdashboardSearchContainer *self,
														XfdashboardSearchContext *inContext)
{
	g_return_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(self));
	g_return_if_fail(XFDASHBOARD_IS_SEARCH_CONTEXT(inContext));

	/* Set context reference */
	_xfdashboard_search_container_update_context_and_provider(self, inContext, NULL);
}

/* Set provider at search container */
static void _xfdashboard_search_container_set_provider(XfdashboardSearchContainer *self,
														XfdashboardSearchProvider *inProvider)
{
	g_return_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(self));
	g_return_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(inProvider));

	/* Set provider reference */
	_xfdashboard_search_container_update_context_and_provider(self, NULL, inProvider);
}


/* IMPLEMENTATION: Interface XfdashboardFocusable */

/* Determine if widget can get the focus */
static gboolean _xfdashboard_search_container_focusable_can_focus(XfdashboardFocusable *inFocusable)
{
	/* This widget only supports selection but cannot get the focus */
	return(FALSE);
}

/* Determine if this widget supports selection */
static gboolean _xfdashboard_search_container_focusable_supports_selection(XfdashboardFocusable *inFocusable)
{
	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(inFocusable), FALSE);

	/* This widget supports selection */
	return(TRUE);
}

/* Set new selection */
static gboolean _xfdashboard_search_container_focusable_set_selection(XfdashboardFocusable *inFocusable,
																		GtkWidget *inSelection)
{
	XfdashboardSearchContainer			*self;
	XfdashboardSearchContainerPrivate	*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(inFocusable), FALSE);
	g_return_val_if_fail(!inSelection || GTK_IS_WIDGET(inSelection), FALSE);

	self=XFDASHBOARD_SEARCH_CONTAINER(inFocusable);
	priv=self->priv;

	/* Check that selection is a direct or indirect child (as a child of a
	 * container) of this widget
	 */
	if(inSelection &&
		!xfdashboard_actor_contains_child(XFDASHBOARD_ACTOR(self), inSelection))
	{
		g_warning("%s is not a child of %s and cannot be selected",
					G_OBJECT_TYPE_NAME(inSelection),
					G_OBJECT_TYPE_NAME(self));

		return(FALSE);
	}

	/* Chain up to set new selection */
	XFDASHBOARD_FOCUSABLE_PARENT_IFACE(XFDASHBOARD_TYPE_SEARCH_CONTAINER)->set_selection(inFocusable, inSelection);

	/* New selection was set successfully */
	return(TRUE);
}

/* Find requested selection target depending of current selection */
static GtkWidget* _xfdashboard_search_container_focusable_find_selection(XfdashboardFocusable *inFocusable,
																			GtkWidget *inSelection,
																			XfdashboardSelectionTarget inDirection)
{
	XfdashboardSearchContainer			*self;
	XfdashboardSearchContainerPrivate	*priv;
	GtkWidget							*selection;
	GtkWidget							*newSelection;
	gchar								*valueName;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), NULL);
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(inFocusable), NULL);
	g_return_val_if_fail(!inSelection || GTK_IS_WIDGET(inSelection), NULL);
	g_return_val_if_fail(inDirection>=0 && inDirection<=XFDASHBOARD_SELECTION_TARGET_NEXT, NULL);

	self=XFDASHBOARD_SEARCH_CONTAINER(inFocusable);
	priv=self->priv;
	selection=inSelection;
	newSelection=NULL;

	/* If there is nothing selected, lookup first actor and return it */
	if(!inSelection)
	{
		/* Get first visible widget in container */
		for(newSelection=gtk_widget_get_first_child(GTK_WIDGET(priv->itemsContainer)); newSelection; newSelection=gtk_widget_get_next_sibling(newSelection))
		{
			/* If this widget is visible, it is the new selection and break the
			 * loop. If we get to end of loop, new selection will be NULL which
			 * is totally find as it indicates that no new selection is possible
			 * at all.
			 */
			if(gtk_widget_get_visible(newSelection)) break;
		}

		valueName=xfdashboard_get_enum_value_name(XFDASHBOARD_TYPE_SELECTION_TARGET, inDirection);
		XFDASHBOARD_DEBUG(self, ACTOR,
							"No selection at %s, so select first child %s for direction %s",
							G_OBJECT_TYPE_NAME(self),
							newSelection ? G_OBJECT_TYPE_NAME(newSelection) : "<nil>",
							valueName);
		g_free(valueName);

		return(newSelection);
	}

	/* Check that selection is a child of this actor otherwise return NULL */
	if(!xfdashboard_actor_contains_child(XFDASHBOARD_ACTOR(priv->itemsContainer), inSelection))
	{
		GtkWidget							*parent;

		parent=gtk_widget_get_parent(inSelection);
		g_warning("Cannot lookup selection target at %s because %s is a child of %s",
					G_OBJECT_TYPE_NAME(self),
					G_OBJECT_TYPE_NAME(inSelection),
					parent ? G_OBJECT_TYPE_NAME(parent) : "<nil>");

		return(NULL);
	}

	/* Find target selection. Note that the search container should NOT keep
	 * the selection in its container, e.g. by wrapping from end to beginning or
	 * anything like this, if there is no new selection possible in requested
	 * direction. Instead set new selection to NULL which is totally fine.
	 */
	switch(inDirection)
	{
		case XFDASHBOARD_SELECTION_TARGET_LEFT:
		case XFDASHBOARD_SELECTION_TARGET_RIGHT:
		case XFDASHBOARD_SELECTION_TARGET_UP:
		case XFDASHBOARD_SELECTION_TARGET_DOWN:
		case XFDASHBOARD_SELECTION_TARGET_PAGE_LEFT:
		case XFDASHBOARD_SELECTION_TARGET_PAGE_RIGHT:
		case XFDASHBOARD_SELECTION_TARGET_PAGE_UP:
		case XFDASHBOARD_SELECTION_TARGET_PAGE_DOWN:
			newSelection=xfdashboard_view_modable_find_child(XFDASHBOARD_VIEW_MODABLE(self), inSelection, inDirection);
			break;

		case XFDASHBOARD_SELECTION_TARGET_FIRST:
			/* Get first visible widget in container */
			for(newSelection=gtk_widget_get_first_child(GTK_WIDGET(priv->itemsContainer)); newSelection; newSelection=gtk_widget_get_next_sibling(newSelection))
			{
				/* If this widget is visible, it is the new selection and break
				 * the loop. If we get to end of loop, new selection is NULL.
				 */
				if(gtk_widget_get_visible(newSelection)) break;
			}
			break;

		case XFDASHBOARD_SELECTION_TARGET_LAST:
			/* Get first visible widget in container */
			for(newSelection=gtk_widget_get_last_child(GTK_WIDGET(priv->itemsContainer)); newSelection; newSelection=gtk_widget_get_prev_sibling(newSelection))
			{
				/* If this widget is visible, it is the new selection and break
				 * the loop. If we get to end of loop, new selection is NULL.
				 */
				if(gtk_widget_get_visible(newSelection)) break;
			}
			break;

		case XFDASHBOARD_SELECTION_TARGET_NEXT:
			/* Get next visible widget in container */
			for(newSelection=inSelection; newSelection; newSelection=gtk_widget_get_next_sibling(newSelection))
			{
				/* If this widget is visible, it is the new selection and break
				 * the loop. If we get to end of loop, new selection is NULL.
				 */
				if(gtk_widget_get_visible(newSelection)) break;
			}
			break;

		default:
			{
				valueName=xfdashboard_get_enum_value_name(XFDASHBOARD_TYPE_SELECTION_TARGET, inDirection);
				g_critical("Focusable object %s does not handle selection direction of type %s.",
							G_OBJECT_TYPE_NAME(self),
							valueName);
				g_free(valueName);
			}
			break;
	}

	/* It is okay, if no new selection found as it indicates that the "end" of
	 * possible selections in requested direction was reached, so allow setting
	 * new selection to NULL. Also set new selection to NULL, if new selection
	 * is the same as current selection as it means the same, that no new
	 * selection in requested direction was found and the "end" of possible
	 * selections was reached.
	 */
	if(newSelection==inSelection) newSelection=NULL;

	/* Return new selection found (or not found if NULL) */
	XFDASHBOARD_DEBUG(self, ACTOR,
						"Selecting %s at %s for current selection %s in direction %u",
						newSelection ? G_OBJECT_TYPE_NAME(newSelection) : "<nil>",
						G_OBJECT_TYPE_NAME(self),
						inSelection ? G_OBJECT_TYPE_NAME(inSelection) : "<nil>",
						inDirection);
	return(newSelection);
}

/* Activate result item by actor, e.g. actor was clicked */
static gboolean _xfdashboard_search_container_focusable_activate_selection(XfdashboardFocusable *inFocusable,
																			GtkWidget *inSelection)
{
	XfdashboardSearchContainer			*self;
	XfdashboardSearchContainerPrivate	*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(inFocusable), FALSE);
	g_return_val_if_fail(GTK_IS_WIDGET(inSelection), FALSE);

	self=XFDASHBOARD_SEARCH_CONTAINER(inFocusable);
	priv=self->priv;

	/* Check that selection is a child of this actor */
	/* Check that selection is a child of this actor otherwise return NULL */
	if(!xfdashboard_actor_contains_child(XFDASHBOARD_ACTOR(priv->itemsContainer), inSelection))
	{
		GtkWidget							*parent;

		parent=gtk_widget_get_parent(inSelection);
		g_warning("%s is not a child of %s and cannot be activated",
					G_OBJECT_TYPE_NAME(inSelection),
					G_OBJECT_TYPE_NAME(self));

		return(FALSE);
	}

	/* Activate selection */
	g_signal_emit_by_name(inSelection, "clicked");

	return(TRUE);
}


/* Interface initialization
 * Set up default functions
 */
void _xfdashboard_search_container_focusable_iface_init(XfdashboardFocusableInterface *iface)
{
	iface->can_focus=_xfdashboard_search_container_focusable_can_focus;

	iface->supports_selection=_xfdashboard_search_container_focusable_supports_selection;
	iface->set_selection=_xfdashboard_search_container_focusable_set_selection;
	iface->find_selection=_xfdashboard_search_container_focusable_find_selection;
	iface->activate_selection=_xfdashboard_search_container_focusable_activate_selection;
}


/* IMPLEMENTATION: Interface XfdashboardViewModable */

/* Interface initialization
 * Set up default functions
 */
void _xfdashboard_search_container_view_modable_iface_init(XfdashboardViewModableInterface *iface)
{
	// TODO: iface->view_mode_changed=_xfdashboard_search_container_view_modable_view_mode_changed;
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_search_container_dispose(GObject *inObject)
{
	XfdashboardSearchContainer			*self=XFDASHBOARD_SEARCH_CONTAINER(inObject);
	XfdashboardSearchContainerPrivate	*priv=self->priv;

	/* Release allocated variables */
	if(priv->provider)
	{
		g_signal_handlers_disconnect_by_data(priv->provider, self);
		g_object_unref(priv->provider);
		priv->provider=NULL;
	}

	if(priv->context)
	{
		g_signal_handlers_disconnect_by_data(priv->context, self);
		g_object_unref(priv->context);
		priv->provider=NULL;
	}

	if(priv->lastSearchTerms)
	{
		xfdashboard_search_terms_unref(priv->lastSearchTerms);
		priv->lastSearchTerms=NULL;
	}

	if(priv->lastResultSet)
	{
		g_object_unref(priv->lastResultSet);
		priv->lastResultSet=NULL;
	}

	if(priv->mapping)
	{
		g_hash_table_destroy(priv->mapping);
		priv->mapping=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_search_container_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_search_container_set_property(GObject *inObject,
														guint inPropID,
														const GValue *inValue,
														GParamSpec *inSpec)
{
	XfdashboardSearchContainer			*self=XFDASHBOARD_SEARCH_CONTAINER(inObject);

	switch(inPropID)
	{
		case PROP_CONTEXT:
			_xfdashboard_search_container_set_context(self, XFDASHBOARD_SEARCH_CONTEXT(g_value_get_object(inValue)));
			break;

		case PROP_PROVIDER:
			_xfdashboard_search_container_set_provider(self, XFDASHBOARD_SEARCH_PROVIDER(g_value_get_object(inValue)));
			break;

		case PROP_SPACING:
			xfdashboard_search_container_set_spacing(self, g_value_get_int(inValue));
			break;

		case PROP_TITLE_FORMAT:
			xfdashboard_search_container_set_title_format(self, g_value_get_string(inValue));
			break;

		// TODO: case PROP_INITIAL_RESULTS_SIZE:
			// TODO: xfdashboard_search_container_set_initial_result_size(self, g_value_get_int(inValue));
			// TODO: break;

		// TODO: case PROP_MORE_RESULTS_SIZE:
			// TODO: xfdashboard_search_container_set_more_result_size(self, g_value_get_int(inValue));
			// TODO: break;

		/* Overriden properties of interface: XfdashboardViewModable */
		case PROP_ACTIVE_VIEW_MODE:
			xfdashboard_view_modable_set_active_view_mode(XFDASHBOARD_VIEW_MODABLE(self), g_value_get_object(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_search_container_get_property(GObject *inObject,
														guint inPropID,
														GValue *outValue,
														GParamSpec *inSpec)
{
	XfdashboardSearchContainer			*self=XFDASHBOARD_SEARCH_CONTAINER(inObject);
	XfdashboardSearchContainerPrivate	*priv=self->priv;

	switch(inPropID)
	{
		case PROP_SPACING:
			g_value_set_int(outValue, priv->spacing);
			break;

		case PROP_TITLE_FORMAT:
			g_value_set_string(outValue, priv->titleFormat);
			break;

		// TODO: case PROP_INITIAL_RESULTS_SIZE:
			// TODO: g_value_set_int(outValue, priv->initialResultsCount);
			// TODO: break;

		// TODO: case PROP_MORE_RESULTS_SIZE:
			// TODO: g_value_set_int(outValue, priv->moreResultsCount);
			// TODO: break;

		/* Overriden properties of interface: XfdashboardViewModable */
		case PROP_ACTIVE_VIEW_MODE:
			g_value_set_object(outValue, xfdashboard_view_modable_get_active_view_mode(XFDASHBOARD_VIEW_MODABLE(self)));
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
static void xfdashboard_search_container_class_init(XfdashboardSearchContainerClass *klass)
{
	GObjectClass						*gobjectClass=G_OBJECT_CLASS(klass);
	XfdashboardViewModableInterface		*viewModableIface;

	/* Get interface class of XfdashboardViewModable */
	viewModableIface=g_type_default_interface_ref(XFDASHBOARD_TYPE_VIEW_MODABLE);

	/* Override functions */
	gobjectClass->dispose=_xfdashboard_search_container_dispose;
	gobjectClass->set_property=_xfdashboard_search_container_set_property;
	gobjectClass->get_property=_xfdashboard_search_container_get_property;

	/* Define properties */
	/**
	 * XfdashboardSearchContainer:context:
	 *
	 * The #XfdashboardSearchContext this search result items container is
	 * bound to.
	 */
	XfdashboardSearchContainerProperties[PROP_CONTEXT]=
		g_param_spec_object("context",
							"Search context",
							"The search context this search container is bound to",
							XFDASHBOARD_TYPE_SEARCH_CONTEXT,
							G_PARAM_WRITABLE | G_PARAM_STATIC_STRINGS | G_PARAM_CONSTRUCT_ONLY);

	/**
	 * XfdashboardSearchContainer:provider:
	 *
	 * The #XfdashboardSearchProvider this search result items container is
	 * bound to.
	 */
	XfdashboardSearchContainerProperties[PROP_PROVIDER]=
		g_param_spec_object("provider",
							"Search provider",
							"The search provider this container is bound to",
							XFDASHBOARD_TYPE_SEARCH_PROVIDER,
							G_PARAM_WRITABLE | G_PARAM_STATIC_STRINGS | G_PARAM_CONSTRUCT_ONLY);

	/**
	 * XfdashboardSearchContainer:spacing:
	 *
	 * The space in pixels between each result item layouted by view mode.
	 */
	XfdashboardSearchContainerProperties[PROP_SPACING]=
		g_param_spec_int("spacing",
							"Spacing",
							"Spacing between each result item in view mode",
							0, G_MAXINT,
							0,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardSearchContainer:format-title-only:
	 *
	 * The markup format string used when only to show the title of result item.
	 *
	 * The format string MUST contain exactly and only one "%s" which represents
	 * the title of result item.
	 */
	XfdashboardSearchContainerProperties[PROP_TITLE_FORMAT]=
		g_param_spec_string("format-title",
							"Format title",
							"Format string for title containing the name of search provider",
							NULL,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	// TODO: XfdashboardSearchContainerProperties[PROP_INITIAL_RESULTS_SIZE]=
		// TODO: g_param_spec_int("initial-results-size",
							// TODO: "Initial results size",
							// TODO: "The maximum number of results shown initially. 0 means all results",
							// TODO: 0, G_MAXINT,
							// TODO: DEFAULT_INITIAL_RESULT_SIZE,
							// TODO: G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	// TODO: XfdashboardSearchContainerProperties[PROP_MORE_RESULTS_SIZE]=
		// TODO: g_param_spec_int("more-results-size",
							// TODO: "More results size",
							// TODO: "The number of results to increase current limit by",
							// TODO: 0, G_MAXINT,
							// TODO: DEFAULT_MORE_RESULT_SIZE,
							// TODO: G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardSearchContainer:active-view-mode:
	 *
	 * The current active view mode of type #XfdashnoardViewMode
	 */
	XfdashboardSearchContainerProperties[PROP_ACTIVE_VIEW_MODE]=
		g_param_spec_override("active-view-mode",
								g_object_interface_find_property(viewModableIface, "active-view-mode"));

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardSearchContainerProperties);

	/* Define stylable properties */
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardSearchContainerProperties[PROP_SPACING]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardSearchContainerProperties[PROP_TITLE_FORMAT]);
	// TODO: xfdashboard_actor_install_stylable_property(actorClass, XfdashboardSearchContainerProperties[PROP_INITIAL_RESULTS_SIZE]);
	// TODO: xfdashboard_actor_install_stylable_property(actorClass, XfdashboardSearchContainerProperties[PROP_MORE_RESULTS_SIZE]);

	/* Define signals */
	/**
	 * XfdashboardSearchContainer::provider-icon-clicked:
	 * @self: The #XfdashboardSearchContainer
	 *
	 * The ::provider-icon-clicked signal is emitted when the icon or the name
	 * of the provider in the header widget is clicked.
	 */
	XfdashboardSearchContainerSignals[SIGNAL_PROVIDER_CLICKED]=
		g_signal_new("provider-clicked",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardSearchContainerClass, provider_clicked),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);
	/**
	 * XfdashboardSearchContainer::results-updated:
	 * @self: The #XfdashboardSearchContainer
	 *
	 * The ::results-updated signal is emitted when the search container updated
	 * the results items list container with latest results of the provider.
	 */
	XfdashboardSearchContainerSignals[SIGNAL_RESULTS_UPDATED]=
		g_signal_new("results-updated",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardSearchContainerClass, results_updated),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);

	/* Release allocated resources */
	g_type_default_interface_unref(viewModableIface);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_search_container_init(XfdashboardSearchContainer *self)
{
	XfdashboardSearchContainerPrivate		*priv;
	XfdashboardLayoutManager				*layout;
	// TODO: ClutterActor								*buttonContainer;

	priv=self->priv=xfdashboard_search_container_get_instance_private(self);

	/* Set up default values */
	priv->titleFormat=NULL;
	priv->layout=NULL;
	priv->mapping=g_hash_table_new_full((GHashFunc)xfdashboard_variant_hash,
										g_variant_equal,
										(GDestroyNotify)g_variant_unref,
										NULL);
	priv->lastSearchTerms=NULL;
	priv->lastResultSet=NULL;
	// TODO: priv->initialResultsCount=DEFAULT_INITIAL_RESULT_SIZE;
	// TODO: priv->moreResultsCount=DEFAULT_MORE_RESULT_SIZE;

	/* Set up actor */
	gtk_widget_set_hexpand(GTK_WIDGET(self), TRUE);

	layout=xfdashboard_box_layout_new();
	xfdashboard_box_layout_set_orientation(XFDASHBOARD_BOX_LAYOUT(layout), GTK_ORIENTATION_VERTICAL);
	xfdashboard_actor_set_layout_manager(XFDASHBOARD_ACTOR(self), layout);

	/* Set up header showing provider icon and name */
	priv->headerWidget=xfdashboard_button_new();
	xfdashboard_label_set_style(XFDASHBOARD_LABEL(priv->headerWidget), XFDASHBOARD_LABEL_STYLE_BOTH);
	gtk_widget_set_hexpand(priv->headerWidget, TRUE);
	gtk_widget_set_visible(priv->headerWidget, FALSE);
	xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(priv->headerWidget), "provider-header");
	xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), priv->headerWidget);

	g_signal_connect_swapped(priv->headerWidget,
								"clicked",
								G_CALLBACK(_xfdashboard_search_container_on_provider_header_clicked),
								self);

	/* Set up error panel for provider error messages */
	priv->errorWidget=xfdashboard_label_new();
	xfdashboard_label_set_style(XFDASHBOARD_LABEL(priv->errorWidget), XFDASHBOARD_LABEL_STYLE_TEXT);
	gtk_widget_set_hexpand(priv->errorWidget, TRUE);
	gtk_widget_set_visible(priv->errorWidget, FALSE);
	xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(priv->errorWidget), "provider-error");
	xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), priv->errorWidget);

	/* Set up container for provider result items */
	priv->itemsContainer=xfdashboard_actor_new();
	gtk_widget_set_hexpand(priv->itemsContainer, TRUE);
	xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(priv->itemsContainer), "provider-results");
	xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), priv->itemsContainer);

	// TODO: priv->moreResultsLabelActor=xfdashboard_button_new();
	// TODO: clutter_actor_set_x_expand(priv->moreResultsLabelActor, TRUE);
	// TODO: xfdashboard_label_set_style(XFDASHBOARD_LABEL(priv->moreResultsLabelActor), XFDASHBOARD_LABEL_STYLE_TEXT);
	// TODO: xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(priv->moreResultsLabelActor), "more-results");

	// TODO: priv->allResultsLabelActor=xfdashboard_button_new();
	// TODO: clutter_actor_set_x_expand(priv->allResultsLabelActor, TRUE);
	// TODO: clutter_actor_set_x_align(priv->allResultsLabelActor, CLUTTER_ACTOR_ALIGN_END);
	// TODO: xfdashboard_label_set_style(XFDASHBOARD_LABEL(priv->allResultsLabelActor), XFDASHBOARD_LABEL_STYLE_TEXT);
	// TODO: xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(priv->allResultsLabelActor), "all-results");

	// TODO: layout=clutter_box_layout_new();
	// TODO: clutter_box_layout_set_orientation(CLUTTER_BOX_LAYOUT(layout), CLUTTER_ORIENTATION_HORIZONTAL);
	// TODO: clutter_box_layout_set_homogeneous(CLUTTER_BOX_LAYOUT(layout), TRUE);

	// TODO: buttonContainer=clutter_actor_new();
	// TODO: clutter_actor_set_layout_manager(buttonContainer, layout);
	// TODO: clutter_actor_set_x_expand(buttonContainer, TRUE);
	// TODO: clutter_actor_add_child(buttonContainer, priv->moreResultsLabelActor);
	// TODO: clutter_actor_add_child(buttonContainer, priv->allResultsLabelActor);

	/* Connect signals */
	// TODO: g_signal_connect_swapped(priv->moreResultsLabelActor,
								// TODO: "clicked",
								// TODO: G_CALLBACK(_xfdashboard_search_container_on_more_results_label_clicked),
								// TODO: self);

	// TODO: g_signal_connect_swapped(priv->allResultsLabelActor,
								// TODO: "clicked",
								// TODO: G_CALLBACK(_xfdashboard_search_container_on_all_results_label_clicked),
								// TODO: self);
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_search_container_new:
 * @inContext: The #XfdashboardSearchContext to bind to
 * @inProvider: The #XfdashboardSearchProvider to bind to
 *
 * Creates a new search container which is bound to search context at @inContext
 * and search provider at @inProvider, It connect to both and listen for signals
 * to update the title and icon in container header to search provider's name
 * and icon. It also manages the list of result item widgets in this container
 * to match the latest result set of the bound search provider in the bound
 * search context.
 *
 * Returns: (transfer full): A newly #XfdashboardSearchResultActor
 */
GtkWidget* xfdashboard_search_container_new(XfdashboardSearchContext *inContext,
												XfdashboardSearchProvider *inProvider)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_CONTEXT(inContext), NULL);
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(inProvider), NULL);

	return(g_object_new(XFDASHBOARD_TYPE_SEARCH_CONTAINER,
							"context", inContext,
							"provider", inProvider,
							NULL));
}

/**
 * xfdashboard_search_container_get_context:
 * @self: A #XfdashboardSearchContainer
 *
 * Returns the search context the search container at @self is bound to.
 *
 * Returns: (transfer none): The bound #XfdashboardSearchContext
 */
XfdashboardSearchContext* xfdashboard_search_container_get_context(XfdashboardSearchContainer *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(self), NULL);

	return(self->priv->context);
}

/**
 * xfdashboard_search_container_get_provider:
 * @self: A #XfdashboardSearchContainer
 *
 * Returns the search provider the search container at @self is bound to.
 *
 * Returns: (transfer none): The bound #XfdashboardSearchProvider
 */
XfdashboardSearchProvider* xfdashboard_search_container_get_provider(XfdashboardSearchContainer *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(self), NULL);

	return(self->priv->provider);
}

/**
 * xfdashboard_search_container_get_search_terms:
 * @self: A #xfdashboard_search_container_get_search_terms
 *
 * Retrieves the search terms of last search query started for the provider at
 * the search container at @self. When no search is active, %NULL will be
 * returned.
 *
 * Returns: (transfer none)(nullable): Returns search terms or %NULL if no
 *   search is active.
 */
XfdashboardSearchTerms* xfdashboard_search_container_get_search_terms(XfdashboardSearchContainer *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(self), NULL);

	return(self->priv->lastSearchTerms);
}

/**
 * xfdashboard_search_container_get_spacing:
 * @self: A #XfdashboardSearchContainer
 *
 * Determines the space between the result items layouted by current view mode
 * at @self.
 *
 * Returns: The space between children
 */
gint xfdashboard_search_container_get_spacing(XfdashboardSearchContainer *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(self), 0);

	return(self->priv->spacing);
}

/**
 * xfdashboard_search_container_set_spacing:
 * @self: A #XfdashboardSearchContainer
 * @inSpacing: The spacing to apply between each result item
 *
 * Sets how much spacing as provided at @inSpacing to put between the result
 * item layouted by the current view mode at @self.
 */
void xfdashboard_search_container_set_spacing(XfdashboardSearchContainer *self, const gint inSpacing)
{
	XfdashboardSearchContainerPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(self));
	g_return_if_fail(inSpacing>=0);

	priv=self->priv;

	/* Set value if changed */
	if(priv->spacing!=inSpacing)
	{
		/* Set value */
		priv->spacing=inSpacing;

		/* Update layout of view mode */
		xfdashboard_view_modable_layout_changed(XFDASHBOARD_VIEW_MODABLE(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardSearchContainerProperties[PROP_SPACING]);
	}
}

/**
 * xfdashboard_search_container_get_title_format:
 * @self: A #XfdashboardSearchContainer
 *
 * Returns the markup format sring used at search container at @self to style
 * the name of provider.
 *
 * Returns: (transfer none): The markup format string
 */
const gchar* xfdashboard_search_container_get_title_format(XfdashboardSearchContainer *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(self), NULL);

	return(self->priv->titleFormat);
}

/**
 * xfdashboard_search_container_set_title_format:
 * @self: A #XfdashboardSearchContainer
 * @inFormat: A markup format string
 *
 * Sets the markup format sring used to style the name of provider at search
 * container at @self to @inFormat.
 *
 * The format string MUST contain exactly and only one "%s" which represent the
 * name of search provider.
 */
void xfdashboard_search_container_set_title_format(XfdashboardSearchContainer *self, const gchar *inFormat)
{
	XfdashboardSearchContainerPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(self));

	priv=self->priv;

	/* Set value if changed */
	if(g_strcmp0(priv->titleFormat, inFormat)!=0)
	{
		/* Set value */
		if(priv->titleFormat)
		{
			g_free(priv->titleFormat);
			priv->titleFormat=NULL;
		}

		if(inFormat) priv->titleFormat=g_strdup(inFormat);

		/* Update title if provider was set */
		if(priv->provider)
		{
			_xfdashboard_search_container_on_provider_name_changed(self, NULL, priv->provider);
		}

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardSearchContainerProperties[PROP_TITLE_FORMAT]);
	}
}

// TODO: /* Get/set number of result items to show initially */
// TODO: gint xfdashboard_search_container_get_initial_result_size(XfdashboardSearchContainer *self)
// TODO: {
	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(self), 0);

	// TODO: return(self->priv->initialResultsCount);
// TODO: }

// TODO: void xfdashboard_search_container_set_initial_result_size(XfdashboardSearchContainer *self, const gint inSize)
// TODO: {
	// TODO: XfdashboardSearchContainerPrivate		*priv;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(self));
	// TODO: g_return_if_fail(inSize>=0);

	// TODO: priv=self->priv;

	// TODO: /* Set value if changed */
	// TODO: if(priv->initialResultsCount!=inSize)
	// TODO: {
		// TODO: /* Set value */
		// TODO: priv->initialResultsCount=inSize;

		// TODO: /* Notify about property change */
		// TODO: g_object_notify_by_pspec(G_OBJECT(self), XfdashboardSearchContainerProperties[PROP_INITIAL_RESULTS_SIZE]);
	// TODO: }
// TODO: }

// TODO: /* Get/set number to increase number of actors of result items to show */
// TODO: gint xfdashboard_search_container_get_more_result_size(XfdashboardSearchContainer *self)
// TODO: {
	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(self), 0);

	// TODO: return(self->priv->moreResultsCount);
// TODO: }

// TODO: void xfdashboard_search_container_set_more_result_size(XfdashboardSearchContainer *self, const gint inSize)
// TODO: {
	// TODO: XfdashboardSearchContainerPrivate		*priv;
	// TODO: gint										allResultsCount;
	// TODO: gint										currentResultsCount;
	// TODO: gint										moreCount;
	// TODO: gchar										*labelText;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_SEARCH_CONTAINER(self));
	// TODO: g_return_if_fail(inSize>=0);

	// TODO: priv=self->priv;

	// TODO: /* Set value if changed */
	// TODO: if(priv->moreResultsCount!=inSize)
	// TODO: {
		// TODO: /* Set value */
		// TODO: priv->moreResultsCount=inSize;

		// TODO: /* Update text of "more"-label */
		// TODO: allResultsCount=0;
		// TODO: if(priv->lastResultSet) allResultsCount=(gint)xfdashboard_search_result_set_get_size(priv->lastResultSet);

		// TODO: currentResultsCount=clutter_actor_get_n_children(priv->itemsContainer);

		// TODO: moreCount=MIN(allResultsCount-currentResultsCount, priv->moreResultsCount);

		// TODO: labelText=g_strdup_printf(_("Show %d more results..."), moreCount);
		// TODO: xfdashboard_label_set_text(XFDASHBOARD_LABEL(priv->moreResultsLabelActor), labelText);
		// TODO: if(labelText) g_free(labelText);

		// TODO: /* Notify about property change */
		// TODO: g_object_notify_by_pspec(G_OBJECT(self), XfdashboardSearchContainerProperties[PROP_MORE_RESULTS_SIZE]);
	// TODO: }
// TODO: }
