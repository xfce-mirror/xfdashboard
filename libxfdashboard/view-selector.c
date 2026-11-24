/*
 * view-selector: A selector for registered views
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
 * SECTION:view-selector
 * @short_description: A widget to choose between views
 * @include: libxfdashboard/libxfdashboard.h
 *
 * The #XfdashboardViewSelector widget displays a #XfdashboardToggleButton for
 * each view added to an actor implementing the #XfdashboardViewEmbeddable
 * interface. It behave like a radio button group where you can choose one among
 * many others. That means when one of them is selected, all other will be
 * deselected. Only one #XfdashboardToggleButton can be active at one time.
 *
 * A #XfdashboardViewSelector is usually created in the layout definition
 * of a theme but it can also be created with xfdashboard_view_selector_new()
 * followed by setting the #XfdashboardViewSelector::view-embedder property.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/view-selector.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/box-layout.h>
#include <libxfdashboard/stylable.h>
#include <libxfdashboard/tooltip-action.h>
#include <libxfdashboard/view.h>
#include <libxfdashboard/view-embeddable.h>
#include <libxfdashboard/debug.h>


/* Define this class in GObject system */
struct _XfdashboardViewSelectorPrivate
{
	/* Properties related */
	gint						spacing;
	GtkOrientation				orientation;

	/* Instance related */
	XfdashboardLayoutManager	*layout;
	GList						*entries;
	XfdashboardViewEmbeddable	*viewEmbedder;
};

G_DEFINE_TYPE_WITH_PRIVATE(XfdashboardViewSelector,
							xfdashboard_view_selector,
							XFDASHBOARD_TYPE_ACTOR)

/* Properties */
enum
{
	PROP_0,

	PROP_VIEW_EMBEDDER,
	PROP_SPACING,
	PROP_ORIENTATION,

	PROP_LAST
};

static GParamSpec* XfdashboardViewSelectorProperties[PROP_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Data entry for registered views */
typedef struct _XfdashboardViewSelectorEntry		XfdashboardViewSelectorEntry;
struct _XfdashboardViewSelectorEntry
{
	XfdashboardView				*view;
	gulong						viewEnabledSignalID;
	gulong						viewDisabledSignalID;
	gulong						viewActivatedSignalID;
	gulong						viewDeactivatedSignalID;
	gulong						viewIconChangedSignalID;
	gulong						viewNameChangedSignalID;

	GtkWidget					*widget;
	gulong						widgetClickedSignalID;

	XfdashboardAction			*tooltipAction;
};

/* Free an entry of a view */
static void _xfdashboard_view_selector_entry_free(XfdashboardViewSelectorEntry *inEntry)
{
	g_return_if_fail(inEntry);

	/* Release allocated resources */
	if(inEntry->view)
	{
		/* Disconnect signal handlers from view*/
		if(inEntry->viewEnabledSignalID)
		{
			g_signal_handler_disconnect(inEntry->view, inEntry->viewEnabledSignalID);
			inEntry->viewEnabledSignalID=0L;
		}

		if(inEntry->viewDisabledSignalID)
		{
			g_signal_handler_disconnect(inEntry->view, inEntry->viewDisabledSignalID);
			inEntry->viewDisabledSignalID=0L;
		}

		if(inEntry->viewActivatedSignalID)
		{
			g_signal_handler_disconnect(inEntry->view, inEntry->viewActivatedSignalID);
			inEntry->viewActivatedSignalID=0L;
		}

		if(inEntry->viewDeactivatedSignalID)
		{
			g_signal_handler_disconnect(inEntry->view, inEntry->viewDeactivatedSignalID);
			inEntry->viewDeactivatedSignalID=0L;
		}

		if(inEntry->viewIconChangedSignalID)
		{
			g_signal_handler_disconnect(inEntry->view, inEntry->viewIconChangedSignalID);
			inEntry->viewIconChangedSignalID=0L;
		}

		if(inEntry->viewNameChangedSignalID)
		{
			g_signal_handler_disconnect(inEntry->view, inEntry->viewNameChangedSignalID);
			inEntry->viewNameChangedSignalID=0L;
		}

		/* Release view */
		g_object_unref(inEntry->view);
		inEntry->view=NULL;
	}

	if(inEntry->widget)
	{
		/* Remove actions from button */
		xfdashboard_actor_remove_action(XFDASHBOARD_ACTOR(inEntry->widget), inEntry->tooltipAction);
		inEntry->tooltipAction=NULL;

		/* Disconnect signal handlers from button */
		if(inEntry->widgetClickedSignalID)
		{
			g_signal_handler_disconnect(inEntry->widget, inEntry->widgetClickedSignalID);
			inEntry->widgetClickedSignalID=0L;
		}

		/* Destroy widget */
		gtk_widget_unparent(GTK_WIDGET(inEntry->widget));
		inEntry->widget=NULL;
	}

	g_free(inEntry);
}

/* Create an entry for a view */
static XfdashboardViewSelectorEntry* _xfdashboard_view_selector_entry_new(XfdashboardView *inView)
{
	XfdashboardViewSelectorEntry		*entry;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEW(inView), NULL);

	/* Create new entry */
	entry=g_new0(XfdashboardViewSelectorEntry, 1);
	if(!entry) return(NULL);

	entry->view=g_object_ref(inView);

	/* Return newly created entry */
	return(entry);
}

/* Find an entry for a view by looking up the view */
static XfdashboardViewSelectorEntry* _xfdashboard_view_selector_find_entry_by_view(XfdashboardViewSelector *self, XfdashboardView *inView)
{
	XfdashboardViewSelectorPrivate		*priv;
	GList								*iter;
	XfdashboardViewSelectorEntry		*entry;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_SELECTOR(self), NULL);
	g_return_val_if_fail(XFDASHBOARD_IS_VIEW(inView), NULL);

	priv=self->priv;

	/* Iterate through entries and return the one with the requested view */
	for(iter=priv->entries; iter; iter=g_list_next(iter))
	{
		/* Get currently iterated entry */
		entry=(XfdashboardViewSelectorEntry*)iter->data;

		/* If view in entry matches requested one, return the currently iterated
		 * entry.
		 */
		if(entry &&
			entry->view==inView)
		{
			return(entry);
		}
	}

	/* If we get here, we did not find any matching entry */
	return(NULL);
}

/* Find an entry for a view by looking up its widget */
static XfdashboardViewSelectorEntry* _xfdashboard_view_selector_find_entry_by_widget(XfdashboardViewSelector *self, GtkWidget *inWidget)
{
	XfdashboardViewSelectorPrivate		*priv;
	GList								*iter;
	XfdashboardViewSelectorEntry		*entry;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_SELECTOR(self), NULL);
	g_return_val_if_fail(GTK_IS_WIDGET(inWidget), NULL);

	priv=self->priv;

	/* Iterate through entries and return the one with the requested widget */
	for(iter=priv->entries; iter; iter=g_list_next(iter))
	{
		/* Get currently iterated entry */
		entry=(XfdashboardViewSelectorEntry*)iter->data;

		/* If widget in entry matches requested one, return the currently
		 * iterated entry.
		 */
		if(entry &&
			entry->widget==inWidget)
		{
			return(entry);
		}
	}

	/* If we get here, we did not find any matching entry */
	return(NULL);
}

/* A view button was clicked to activate it */
static void _xfdashboard_view_selector_on_view_button_clicked(XfdashboardViewSelector *self, gpointer inUserData)
{
	XfdashboardViewSelectorPrivate		*priv;
	XfdashboardToggleButton				*button;
	XfdashboardViewSelectorEntry		*entry;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_SELECTOR(self));
	g_return_if_fail(XFDASHBOARD_IS_TOGGLE_BUTTON(inUserData));

	priv=self->priv;
	button=XFDASHBOARD_TOGGLE_BUTTON(inUserData);

	/* Get entry for view by looking up button */
	entry=_xfdashboard_view_selector_find_entry_by_widget(self, GTK_WIDGET(button));
	if(!entry)
	{
		g_warning("Could not find view entry for clicked button at view selector");
		return;
	}

	/* Activate view */
	xfdashboard_view_embeddable_set_active_view(priv->viewEmbedder, entry->view);
}

/* Called when a view was enabled or will be disabled */
static void _xfdashboard_view_selector_on_view_enable_state_changed(XfdashboardViewSelector *self, gpointer inUserData)
{
	XfdashboardView						*view;
	XfdashboardViewSelectorEntry		*entry;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_SELECTOR(self));
	g_return_if_fail(XFDASHBOARD_IS_VIEW(inUserData));

	view=XFDASHBOARD_VIEW(inUserData);

	/* Get entry for view by looking up view */
	entry=_xfdashboard_view_selector_find_entry_by_view(self, view);
	if(!entry)
	{
		g_warning("Could not find view entry for view '%s' at view selector",
					xfdashboard_view_get_id(view));
		return;
	}

	/* If view is enabled then show button, otherwise hide it */
	if(xfdashboard_view_get_enabled(view)) gtk_widget_set_visible(entry->widget, TRUE);
		else gtk_widget_set_visible(entry->widget, FALSE);
}

/* Called when a view was activated */
static void _xfdashboard_view_selector_on_view_activated(XfdashboardViewSelector *self, gpointer inUserData)
{
	XfdashboardView						*view;
	XfdashboardViewSelectorEntry		*entry;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_SELECTOR(self));
	g_return_if_fail(XFDASHBOARD_IS_VIEW(inUserData));

	view=XFDASHBOARD_VIEW(inUserData);

	/* Get entry for view by looking up view */
	entry=_xfdashboard_view_selector_find_entry_by_view(self, view);
	if(!entry)
	{
		g_warning("Could not find view entry for view '%s' at view selector",
					xfdashboard_view_get_name(view));
		return;
	}

	/* View was activated, so set toggle flag at button */
	xfdashboard_toggle_button_set_toggle_state(XFDASHBOARD_TOGGLE_BUTTON(entry->widget), TRUE);
}

/* Called when a view was deactivated */
static void _xfdashboard_view_selector_on_view_deactivated(XfdashboardViewSelector *self, gpointer inUserData)
{
	XfdashboardView						*view;
	XfdashboardViewSelectorEntry		*entry;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_SELECTOR(self));
	g_return_if_fail(XFDASHBOARD_IS_VIEW(inUserData));

	view=XFDASHBOARD_VIEW(inUserData);

	/* Get entry for view by looking up view */
	entry=_xfdashboard_view_selector_find_entry_by_view(self, view);
	if(!entry)
	{
		g_warning("Could not find view entry for view '%s' at view selector",
					xfdashboard_view_get_name(view));
		return;
	}

	/* View was deactivated, so unset toggle flag at button */
	xfdashboard_toggle_button_set_toggle_state(XFDASHBOARD_TOGGLE_BUTTON(entry->widget), FALSE);
}

/* Called when an icon of a view has changed */
static void _xfdashboard_view_selector_on_view_icon_changed(XfdashboardViewSelector *self, const gchar *inOldIcon, gpointer inUserData)
{
	XfdashboardView						*view;
	XfdashboardViewSelectorEntry		*entry;
	XfdashboardImageInfo				*icon;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_SELECTOR(self));
	g_return_if_fail(XFDASHBOARD_IS_VIEW(inUserData));

	view=XFDASHBOARD_VIEW(inUserData);

	/* Get entry for view by looking up view */
	entry=_xfdashboard_view_selector_find_entry_by_view(self, view);
	if(!entry)
	{
		g_warning("Could not find view entry for view '%s' at view selector",
					xfdashboard_view_get_name(view));
		return;
	}

	/* Get new icon of view */
	icon=xfdashboard_view_get_icon(view);

	/* Set new icon at button */
	xfdashboard_label_set_icon(XFDASHBOARD_LABEL(entry->widget), icon);
	if(xfdashboard_label_get_style(XFDASHBOARD_LABEL(entry->widget))!=XFDASHBOARD_LABEL_STYLE_BOTH)
	{
		if(icon) xfdashboard_label_set_style(XFDASHBOARD_LABEL(entry->widget), XFDASHBOARD_LABEL_STYLE_ICON);
			else xfdashboard_label_set_style(XFDASHBOARD_LABEL(entry->widget), XFDASHBOARD_LABEL_STYLE_TEXT);
	}
}

/* Called when the name of a view has changed */
static void _xfdashboard_view_selector_on_view_name_changed(XfdashboardViewSelector *self, const gchar *inOldName, gpointer inUserData)
{
	XfdashboardView						*view;
	XfdashboardViewSelectorEntry		*entry;
	const gchar							*name;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_SELECTOR(self));
	g_return_if_fail(XFDASHBOARD_IS_VIEW(inUserData));

	view=XFDASHBOARD_VIEW(inUserData);

	/* Get entry for view by looking up view */
	entry=_xfdashboard_view_selector_find_entry_by_view(self, view);
	if(!entry)
	{
		g_warning("Could not find view entry for view '%s' at view selector",
					xfdashboard_view_get_name(view));
		return;
	}

	/* Get new name of view */
	name=xfdashboard_view_get_name(view);

	/* Set new name at button */
	xfdashboard_label_set_text(XFDASHBOARD_LABEL(entry->widget), name);

	/* Set new name of view as tooltip text */
	xfdashboard_tooltip_action_set_text(XFDASHBOARD_TOOLTIP_ACTION(entry->tooltipAction), name);
}

/* A new view was added to view-embedding actor */
static void _xfdashboard_view_selector_add_view(XfdashboardViewSelector *self,
													XfdashboardView *inView)
{
	XfdashboardViewSelectorPrivate		*priv;
	XfdashboardViewSelectorEntry		*entry;
	const gchar							*viewName;
	XfdashboardImageInfo				*viewIcon;
	gboolean							isActive;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_SELECTOR(self));
	g_return_if_fail(XFDASHBOARD_IS_VIEW(inView));

	priv=self->priv;

	/* Create entry for newly added view */
	entry=_xfdashboard_view_selector_entry_new(inView);
	if(!entry)
	{
		g_critical("Could not create entry for view '%s' at view selector", xfdashboard_view_get_name(inView));
		return;
	}

	/* Create button for newly added view but hide it if view is disabled,
	 * otherwise show it.
	 */
	viewName=xfdashboard_view_get_name(inView);
	viewIcon=xfdashboard_view_get_icon(inView);

	entry->widget=xfdashboard_toggle_button_new_with_text(viewName);
	xfdashboard_toggle_button_set_auto_toggle(XFDASHBOARD_TOGGLE_BUTTON(entry->widget), FALSE);
	if(viewIcon)
	{
		xfdashboard_label_set_icon(XFDASHBOARD_LABEL(entry->widget), viewIcon);
		xfdashboard_label_set_style(XFDASHBOARD_LABEL(entry->widget), XFDASHBOARD_LABEL_STYLE_ICON);
	}

	entry->widgetClickedSignalID=
		g_signal_connect_swapped(entry->widget,
									"clicked",
									G_CALLBACK(_xfdashboard_view_selector_on_view_button_clicked),
									self);

	isActive=(xfdashboard_view_embeddable_get_active_view(priv->viewEmbedder)==inView);
	xfdashboard_toggle_button_set_toggle_state(XFDASHBOARD_TOGGLE_BUTTON(entry->widget), isActive);

	if(xfdashboard_view_get_enabled(inView)) gtk_widget_set_visible(entry->widget, TRUE);
		else gtk_widget_set_visible(entry->widget, FALSE);

	/* Add tooltip to button */
	entry->tooltipAction=xfdashboard_tooltip_action_new();
	xfdashboard_tooltip_action_set_text(XFDASHBOARD_TOOLTIP_ACTION(entry->tooltipAction), viewName);
	xfdashboard_actor_add_action(XFDASHBOARD_ACTOR(entry->widget), entry->tooltipAction);

	/* Connect signals to view to get notified */
	entry->viewEnabledSignalID=
		g_signal_connect_swapped(inView,
									"enabled",
									G_CALLBACK(_xfdashboard_view_selector_on_view_enable_state_changed),
									self);

	entry->viewDisabledSignalID=
		g_signal_connect_swapped(inView,
									"disabled",
									G_CALLBACK(_xfdashboard_view_selector_on_view_enable_state_changed),
									self);

	entry->viewActivatedSignalID=
		g_signal_connect_swapped(inView,
									"activated",
									G_CALLBACK(_xfdashboard_view_selector_on_view_activated),
									self);

	entry->viewDeactivatedSignalID=
		g_signal_connect_swapped(inView,
									"deactivated",
									G_CALLBACK(_xfdashboard_view_selector_on_view_deactivated),
									self);

	entry->viewIconChangedSignalID=
		g_signal_connect_swapped(inView,
									"icon-changed",
									G_CALLBACK(_xfdashboard_view_selector_on_view_icon_changed),
									self);

	entry->viewNameChangedSignalID=
		g_signal_connect_swapped(inView,
									"name-changed",
									G_CALLBACK(_xfdashboard_view_selector_on_view_name_changed),
									self);

	/* Add entry for view to list */
	priv->entries=g_list_prepend(priv->entries, entry);

	/* Now the child actor is set up, the signals connected and the list of
	 * view entries for lookups completed, so now we can add button.
	 */
	xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), entry->widget);

	XFDASHBOARD_DEBUG(self, ACTOR,
						"Added %s button for added and %s view '%s' to view selector",
						gtk_widget_get_visible(entry->widget) ? "visible" : "hidden",
						xfdashboard_view_get_enabled(inView) ? "enabled" : "disabled",
						xfdashboard_view_get_id(inView));
}

/* A view was removed from view-embedding actor*/
static void _xfdashboard_view_selector_remove_view(XfdashboardViewSelector *self,
													XfdashboardView *inView)
{
	XfdashboardViewSelectorPrivate		*priv;
	XfdashboardViewSelectorEntry		*entry;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_SELECTOR(self));
	g_return_if_fail(XFDASHBOARD_IS_VIEW(inView));

	priv=self->priv;

	/* Get entry for view by looking up view */
	entry=_xfdashboard_view_selector_find_entry_by_view(self, inView);
	if(!entry)
	{
		g_warning("Could not find view entry for view '%s' at view selector",
					xfdashboard_view_get_name(inView));
		return;
	}

	/* Remove entry from list before freeing it */
	priv->entries=g_list_remove(priv->entries, entry);

	/* Free entry which will destroy button, clean up signal handlers etc. */
	XFDASHBOARD_DEBUG(self, ACTOR,
						"Removed button for removed view '%s' from view selector",
						xfdashboard_view_get_id(inView));
	_xfdashboard_view_selector_entry_free(entry);
}

/* Called whenever the views in view-embeding actor changes, i.e. a view was
 * added or removed.
 */
static void _xfdashboard_view_selector_on_views_changed(XfdashboardViewSelector *self,
														gpointer inUserData)
{
	XfdashboardViewSelectorPrivate		*priv;
	GList								*views;
	GList								*iter;
	XfdashboardView						*view;
	XfdashboardViewSelectorEntry		*entry;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_SELECTOR(self));

	priv=self->priv;

	/* Get (new) list of views at view-embedding actor */
	views=xfdashboard_view_embeddable_get_views(priv->viewEmbedder);

	/* First check if any new view was added to view-embedding actor and has to
	 * be added to selector.
	 */
	for(iter=views; iter; iter=g_list_next(iter))
	{
		/* Skip non-view objects */
		if(!XFDASHBOARD_IS_VIEW(iter->data)) continue;

		/* If we cannot find an entry for the currently iterated view then this
		 * view exists but is missing in this selector, i.e. this currently
		 * iterated view was added.
		 */
		view=XFDASHBOARD_VIEW(iter->data);
		if(!_xfdashboard_view_selector_find_entry_by_view(self, view))
		{
			_xfdashboard_view_selector_add_view(self, view);
		}
	}

	/* Then check if any view was removed from view-embedding actor and remove
	 * it from selector.
	 */
	for(iter=priv->entries; iter; iter=g_list_next(iter))
	{
		/* Skip invalid entries */
		entry=(XfdashboardViewSelectorEntry*)iter->data;
		if(!entry || !entry->view) continue;

		/* Lookup currently iterated view enty of this selector in list of
		 * views retrieved from view-embedding actor. If we cannot find the
		 * currently iterate view in list of views at view-embedding actor,
		 * then this view was removed.
		 */
		if(!g_list_find(views, entry->view))
		{
			_xfdashboard_view_selector_remove_view(self, entry->view);
		}
	}

	/* Release allocated resources */
	g_list_free(views);
}

/* Sets the XfdashboardViewEmbeddable whose views to show as selections */
static void _xfdashboard_view_selector_set_view_embedder(XfdashboardViewSelector *self, XfdashboardViewEmbeddable *inViewEmbedder)
{
	XfdashboardViewSelectorPrivate		*priv;
	GList								*views;
	GList								*iter;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_SELECTOR(self));
	g_return_if_fail(XFDASHBOARD_IS_VIEW_EMBEDDABLE(inViewEmbedder));

	priv=self->priv;

	/* Only set new value if it differs from current value */
	if(priv->viewEmbedder!=inViewEmbedder)
	{
		/* Release old view embedder actor if available */
		if(priv->viewEmbedder)
		{
			XFDASHBOARD_DEBUG(self, ACTOR,
								"Removing all views from view selector %s as view-embedding actor %s will be replaced",
								G_OBJECT_TYPE_NAME(self),
								G_OBJECT_TYPE_NAME(priv->viewEmbedder));

			/* Destroy all children */
			xfdashboard_actor_remove_all_children(XFDASHBOARD_ACTOR(self));

			/* Release old view-embedding actor */
			g_signal_handlers_disconnect_by_data(priv->viewEmbedder, self);
			g_object_unref(priv->viewEmbedder);
			priv->viewEmbedder=NULL;
		}

		/* Set new value */
		priv->viewEmbedder=XFDASHBOARD_VIEW_EMBEDDABLE(g_object_ref(inViewEmbedder));
		g_signal_connect_swapped(priv->viewEmbedder,
									"views-changed",
									G_CALLBACK(_xfdashboard_view_selector_on_views_changed),
									self);

		XFDASHBOARD_DEBUG(self, ACTOR,
							"Set new view-embedding actor %s for view-selector %s",
							G_OBJECT_TYPE_NAME(priv->viewEmbedder),
							G_OBJECT_TYPE_NAME(self));

		/* Create instance of each registered view type and add it to this actor
		 * and connect signals
		 */
		views=xfdashboard_view_embeddable_get_views(priv->viewEmbedder);
		for(iter=views; iter; iter=g_list_next(iter))
		{
			_xfdashboard_view_selector_add_view(self, XFDASHBOARD_VIEW(iter->data));
		}
		g_list_free(views);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardViewSelectorProperties[PROP_VIEW_EMBEDDER]);
	}
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_view_selector_dispose(GObject *inObject)
{
	XfdashboardViewSelector				*self=XFDASHBOARD_VIEW_SELECTOR(inObject);
	XfdashboardViewSelectorPrivate		*priv=self->priv;

	/* Release allocated resources */
	if(priv->entries)
	{
		/* Free list and free each list entry which will destroy button, clean
		 * up signal handlers etc.
		 */
		g_list_free_full(priv->entries, (GDestroyNotify)_xfdashboard_view_selector_entry_free);
		priv->entries=NULL;
	}

	if(priv->viewEmbedder)
	{
		g_signal_handlers_disconnect_by_data(priv->viewEmbedder, self);
		g_object_unref(priv->viewEmbedder);
		priv->viewEmbedder=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_view_selector_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_view_selector_set_property(GObject *inObject,
													guint inPropID,
													const GValue *inValue,
													GParamSpec *inSpec)
{
	XfdashboardViewSelector		*self=XFDASHBOARD_VIEW_SELECTOR(inObject);

	switch(inPropID)
	{
		case PROP_VIEW_EMBEDDER:
			_xfdashboard_view_selector_set_view_embedder(self, XFDASHBOARD_VIEW_EMBEDDABLE(g_value_get_object(inValue)));
			break;

		case PROP_SPACING:
			xfdashboard_view_selector_set_spacing(self, g_value_get_int(inValue));
			break;

		case PROP_ORIENTATION:
			xfdashboard_view_selector_set_orientation(self, g_value_get_enum(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_view_selector_get_property(GObject *inObject,
													guint inPropID,
													GValue *outValue,
													GParamSpec *inSpec)
{
	XfdashboardViewSelector		*self=XFDASHBOARD_VIEW_SELECTOR(inObject);

	switch(inPropID)
	{
		case PROP_VIEW_EMBEDDER:
			g_value_set_object(outValue, self->priv->viewEmbedder);
			break;

		case PROP_SPACING:
			g_value_set_int(outValue, self->priv->spacing);
			break;

		case PROP_ORIENTATION:
			g_value_set_enum(outValue, self->priv->orientation);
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
static void xfdashboard_view_selector_class_init(XfdashboardViewSelectorClass *klass)
{
	GObjectClass			*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	gobjectClass->set_property=_xfdashboard_view_selector_set_property;
	gobjectClass->get_property=_xfdashboard_view_selector_get_property;
	gobjectClass->dispose=_xfdashboard_view_selector_dispose;

	/* Define properties */
	/**
	 * XfdashboardViewSelector:view-embedder:
	 *
	 * The view-embedding actor implementing the #XfdashboardViewEmbeddable
	 * interface and whose views to show.
	 */
	XfdashboardViewSelectorProperties[PROP_VIEW_EMBEDDER]=
		g_param_spec_object("view-embedder",
								"View embedder",
								"The view-embedding actor this selector belongs to",
								XFDASHBOARD_TYPE_VIEW_EMBEDDABLE,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardViewSelector:spacing:
	 *
	 * The spacing in pixels between each actor representing a view.
	 */
	XfdashboardViewSelectorProperties[PROP_SPACING]=
		g_param_spec_int("spacing",
							"Spacing",
							"The spacing between views and scrollbars",
							0, G_MAXINT,
							0,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardViewSelector:orientation:
	 *
	 * The orientation of the #XfdashboardViewSelector.
	 */
	XfdashboardViewSelectorProperties[PROP_ORIENTATION]=
		g_param_spec_enum("orientation",
							"Orientation",
							"Orientation of view selector",
							GTK_TYPE_ORIENTATION,
							GTK_ORIENTATION_HORIZONTAL,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardViewSelectorProperties);

	/* Define stylable properties */
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardViewSelectorProperties[PROP_SPACING]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardViewSelectorProperties[PROP_ORIENTATION]);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_view_selector_init(XfdashboardViewSelector *self)
{
	XfdashboardViewSelectorPrivate		*priv;

	priv=self->priv=xfdashboard_view_selector_get_instance_private(self);

	/* Set up default values */
	priv->spacing=0;
	priv->orientation=GTK_ORIENTATION_HORIZONTAL;
	priv->entries=NULL;
	priv->viewEmbedder=NULL;

	/* Set up actor */
	gtk_widget_set_sensitive(GTK_WIDGET(self), TRUE);

	priv->layout=xfdashboard_box_layout_new();
	xfdashboard_box_layout_set_orientation(XFDASHBOARD_BOX_LAYOUT(priv->layout), priv->orientation);
	xfdashboard_actor_set_layout_manager(XFDASHBOARD_ACTOR(self), priv->layout);
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_view_selector_new:
 *
 * Creates a new #XfdashboardViewSelector actor
 *
 * Returns: (transfer full): The newly created #XfdashboardViewSelector
 */
GtkWidget* xfdashboard_view_selector_new(void)
{
	return(GTK_WIDGET(g_object_new(XFDASHBOARD_TYPE_VIEW_SELECTOR, NULL)));
}

/**
 * xfdashboard_view_selector_get_spacing:
 * @self: A #XfdashboardViewSelector
 *
 * Retrieves the spacing between the actors of @self representing a choice of
 * all views.
 *
 * Returns: The spacing
 */
gint xfdashboard_view_selector_get_spacing(XfdashboardViewSelector *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_SELECTOR(self), 0.0f);

	return(self->priv->spacing);
}

/**
 * xfdashboard_view_selector_set_spacing:
 * @self: A #XfdashboardViewSelector
 * @inSpacing: The spacing between the actors of @self representing a view.
 *
 * Sets the spacing between the actors representing a view selection.
 */
void xfdashboard_view_selector_set_spacing(XfdashboardViewSelector *self, gint inSpacing)
{
	XfdashboardViewSelectorPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_SELECTOR(self));
	g_return_if_fail(inSpacing>=0);

	priv=self->priv;

	/* Only set value if it changes */
	if(inSpacing!=priv->spacing)
	{
		/* Set new value */
		priv->spacing=inSpacing;
		xfdashboard_box_layout_set_spacing(XFDASHBOARD_BOX_LAYOUT(priv->layout), priv->spacing);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardViewSelectorProperties[PROP_SPACING]);
	}
}

/**
 * xfdashboard_view_selector_get_orientation:
 * @self: A #XfdashboardViewSelector
 *
 * Retrieves the orientation of the @self.
 *
 * Returns: The orientation of the actor
 */

GtkOrientation xfdashboard_view_selector_get_orientation(XfdashboardViewSelector *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_SELECTOR(self), GTK_ORIENTATION_HORIZONTAL);

	return(self->priv->orientation);
}

/**
 * xfdashboard_view_selector_set_orientation:
 * @self: A #XfdashboardViewSelector
 * @inOrientation: The orientation of #XfdashboardViewSelector
 *
 * Sets the orientation at @self.
 */
void xfdashboard_view_selector_set_orientation(XfdashboardViewSelector *self, GtkOrientation inOrientation)
{
	XfdashboardViewSelectorPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_SELECTOR(self));
	g_return_if_fail(inOrientation!=GTK_ORIENTATION_HORIZONTAL || inOrientation!=GTK_ORIENTATION_VERTICAL);

	priv=self->priv;

	/* Only set value if it changes */
	if(inOrientation!=priv->orientation)
	{
		/* Set new value */
		priv->orientation=inOrientation;
		xfdashboard_box_layout_set_orientation(XFDASHBOARD_BOX_LAYOUT(priv->layout), priv->orientation);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardViewSelectorProperties[PROP_ORIENTATION]);
	}
}
