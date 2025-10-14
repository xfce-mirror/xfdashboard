/*
 * view-mode-selector: A selector for registered view modes of active view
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
 * SECTION:view-mode-selector
 * @short_description: A widget to choose between view modes registed at active
 *   view
 * @include: libxfdashboard/libxfdashboard.h
 *
 * The #XfdashboardViewModeSelector widget displays a #XfdashboardToggleButton
 * for each view mode added to the active view of an actor implementing the
 * #XfdashboardViewEmbeddable interface. It behave like a radio button group
 * where you can choose one among many others. That means when one of them is
 * selected, all other will be deselected. Only one #XfdashboardToggleButton can
 * be active at one time.
 *
 * A #XfdashboardViewModeSelector is usually created in the layout definition
 * of a theme but it can also be created with
 * xfdashboard_view_mode_selector_new() followed by setting the
 * #XfdashboardViewModeSelector::view-embedder property.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/view-mode-selector.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/box-layout.h>
#include <libxfdashboard/stylable.h>
#include <libxfdashboard/tooltip-action.h>
#include <libxfdashboard/view.h>
#include <libxfdashboard/view-embeddable.h>
#include <libxfdashboard/view-modable.h>
#include <libxfdashboard/debug.h>


/* Define this class in GObject system */
struct _XfdashboardViewModeSelectorPrivate
{
	/* Properties related */
	gint						spacing;
	GtkOrientation				orientation;
	GtkPolicyType				policy;

	/* Instance related */
	XfdashboardLayoutManager	*layout;
	GList						*entries;
	XfdashboardViewEmbeddable	*viewEmbedder;

	XfdashboardView				*activeView;
	gulong						activeViewChangedID;
	gulong						activeViewModeAddedSignalID;
	gulong						activeViewModeRemovedSignalID;
	gulong						activeViewModeActivatedSignalID;
	gulong						activeViewModeDeactivatedSignalID;
};

G_DEFINE_TYPE_WITH_PRIVATE(XfdashboardViewModeSelector,
							xfdashboard_view_mode_selector,
							XFDASHBOARD_TYPE_ACTOR)

/* Properties */
enum
{
	PROP_0,

	PROP_VIEW_EMBEDDER,
	PROP_SPACING,
	PROP_ORIENTATION,
	PROP_POLICY,

	PROP_LAST
};

static GParamSpec* XfdashboardViewModeSelectorProperties[PROP_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Data entry for registered view modes */
typedef struct _XfdashboardViewModeSelectorEntry		XfdashboardViewModeSelectorEntry;
struct _XfdashboardViewModeSelectorEntry
{
	XfdashboardView				*view;

	XfdashboardViewMode			*viewMode;
	gulong						viewModeNameChangedSignalID;
	gulong						viewModeIconChangedSignalID;

	GtkWidget					*widget;
	gulong						widgetClickedSignalID;

	XfdashboardAction			*tooltipAction;
};

/* Free an entry of a view mode */
static void _xfdashboard_view_mode_selector_entry_free(XfdashboardViewModeSelectorEntry *inEntry)
{
	g_return_if_fail(inEntry);

	/* Release allocated resources */
	if(inEntry->widget)
	{
		/* Remove actions from button */
		if(inEntry->tooltipAction)
		{
			xfdashboard_actor_remove_action(XFDASHBOARD_ACTOR(inEntry->widget), inEntry->tooltipAction);
			inEntry->tooltipAction=NULL;
		}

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

	if(inEntry->viewMode)
	{
		/* Disconnect signal handlers from view mode */
		if(inEntry->viewModeNameChangedSignalID)
		{
			g_signal_handler_disconnect(inEntry->viewMode, inEntry->viewModeNameChangedSignalID);
			inEntry->viewModeNameChangedSignalID=0L;
		}

		if(inEntry->viewModeIconChangedSignalID)
		{
			g_signal_handler_disconnect(inEntry->viewMode, inEntry->viewModeIconChangedSignalID);
			inEntry->viewModeIconChangedSignalID=0L;
		}

		/* Release view mode */
		g_object_unref(inEntry->viewMode);
		inEntry->viewMode=NULL;
	}

	if(inEntry->view)
	{
		/* Release view */
		g_object_unref(inEntry->view);
		inEntry->view=NULL;
	}

	g_free(inEntry);
}

/* Create an entry for a view mode */
static XfdashboardViewModeSelectorEntry* _xfdashboard_view_mode_selector_entry_new(XfdashboardView *inView, XfdashboardViewMode *inViewMode)
{
	XfdashboardViewModeSelectorEntry		*entry;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEW(inView), NULL);
	g_return_val_if_fail(inViewMode, NULL);

	/* Create new entry */
	entry=g_new0(XfdashboardViewModeSelectorEntry, 1);
	if(!entry) return(NULL);

	entry->view=g_object_ref(inView);
	entry->viewMode=g_object_ref(inViewMode);

	/* Return newly created entry */
	return(entry);
}

/* Find an entry for a view by looking up the view mode */
static XfdashboardViewModeSelectorEntry* _xfdashboard_view_mode_selector_find_entry_by_view_mode(XfdashboardViewModeSelector *self, XfdashboardViewMode *inViewMode)
{
	XfdashboardViewModeSelectorPrivate		*priv;
	GList									*iter;
	XfdashboardViewModeSelectorEntry		*entry;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_MODE_SELECTOR(self), NULL);
	g_return_val_if_fail(inViewMode, NULL);

	priv=self->priv;

	/* Iterate through entries and return the one with the requested view */
	for(iter=priv->entries; iter; iter=g_list_next(iter))
	{
		/* Get currently iterated entry */
		entry=(XfdashboardViewModeSelectorEntry*)iter->data;

		/* If view in entry matches requested one, return the currently iterated
		 * entry.
		 */
		if(entry &&
			entry->viewMode==inViewMode)
		{
			return(entry);
		}
	}

	/* If we get here, we did not find any matching entry */
	return(NULL);
}

/* Find an entry for a view mode by looking up its widget */
static XfdashboardViewModeSelectorEntry* _xfdashboard_view_mode_selector_find_entry_by_widget(XfdashboardViewModeSelector *self, GtkWidget *inWidget)
{
	XfdashboardViewModeSelectorPrivate		*priv;
	GList									*iter;
	XfdashboardViewModeSelectorEntry		*entry;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_MODE_SELECTOR(self), NULL);
	g_return_val_if_fail(GTK_IS_WIDGET(inWidget), NULL);

	priv=self->priv;

	/* Iterate through entries and return the one with the requested widget */
	for(iter=priv->entries; iter; iter=g_list_next(iter))
	{
		/* Get currently iterated entry */
		entry=(XfdashboardViewModeSelectorEntry*)iter->data;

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

/* Update visibility of actor depending on policy and available view modes */
static void _xfdashboard_view_mode_selector_update_visibility(XfdashboardViewModeSelector *self)
{
	XfdashboardViewModeSelectorPrivate		*priv;
	gboolean								visible;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_MODE_SELECTOR(self));

	priv=self->priv;
	visible=FALSE;

	/* Depending on policy, check number of available view modes and set flag
	 * to show or to hide the view mode selector.
	 */
	switch(priv->policy)
	{
		case GTK_POLICY_NEVER:
			visible=FALSE;
			break;

		case GTK_POLICY_ALWAYS:
			if(g_list_length(priv->entries)>0) visible=TRUE;
				else visible=FALSE;
			break;

		case GTK_POLICY_AUTOMATIC:
			if(g_list_length(priv->entries)>1) visible=TRUE;
				else visible=FALSE;
			break;

		default:
			/* By default hide this actor for unhandled policies */
			visible=FALSE;
			break;
	}

	/* Set visibility of view mode selector */
	gtk_widget_set_visible(GTK_WIDGET(self), visible);
}

/* Called when the name of a view mode has changed */
static void _xfdashboard_view_mode_selector_on_view_mode_name_changed(XfdashboardViewModeSelector *self, const gchar *inOldName, gpointer inUserData)
{
	XfdashboardViewModeSelectorPrivate		*priv;
	XfdashboardViewMode						*viewMode;
	XfdashboardViewModeSelectorEntry		*entry;
	const gchar								*name;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_MODE_SELECTOR(self));
	g_return_if_fail(XFDASHBOARD_IS_VIEW_MODE(inUserData));

	priv=self->priv;
	viewMode=XFDASHBOARD_VIEW_MODE(inUserData);

	/* Get entry for view mode by looking up view mode */
	entry=_xfdashboard_view_mode_selector_find_entry_by_view_mode(self, viewMode);
	if(!entry)
	{
		g_warning("Could not find view mode entry for view mode '%s' of view '%s' at view selector",
					xfdashboard_view_mode_get_id(viewMode),
					xfdashboard_view_get_id(priv->activeView));
		return;
	}

	/* Get new name of view mode */
	name=xfdashboard_view_mode_get_name(viewMode);

	/* Set new name of view mode at button */
	xfdashboard_label_set_text(XFDASHBOARD_LABEL(entry->widget), name);

	/* Set new name of view mode as tooltip text */
	xfdashboard_tooltip_action_set_text(XFDASHBOARD_TOOLTIP_ACTION(entry->tooltipAction), name);
}

/* Called when an icon of a view mode has changed */
static void _xfdashboard_view_mode_selector_on_view_mode_icon_changed(XfdashboardViewModeSelector *self, const gchar *inOldIcon, gpointer inUserData)
{
	XfdashboardViewModeSelectorPrivate		*priv;
	XfdashboardViewMode						*viewMode;
	XfdashboardViewModeSelectorEntry		*entry;
	XfdashboardImageInfo					*icon;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_MODE_SELECTOR(self));
	g_return_if_fail(XFDASHBOARD_IS_VIEW_MODE(inUserData));

	priv=self->priv;
	viewMode=XFDASHBOARD_VIEW_MODE(inUserData);

	/* Get entry for view mode by looking up view mode */
	entry=_xfdashboard_view_mode_selector_find_entry_by_view_mode(self, viewMode);
	if(!entry)
	{
		g_warning("Could not find view mode entry for view mode '%s' of view '%s' at view selector",
					xfdashboard_view_mode_get_id(viewMode),
					xfdashboard_view_get_id(priv->activeView));
		return;
	}

	/* Get new icon of view mode */
	icon=xfdashboard_view_mode_get_icon(viewMode);

	/* Set new icon of view mode at button */
	xfdashboard_label_set_icon(XFDASHBOARD_LABEL(entry->widget), icon);
	if(xfdashboard_label_get_style(XFDASHBOARD_LABEL(entry->widget))!=XFDASHBOARD_LABEL_STYLE_BOTH)
	{
		if(icon) xfdashboard_label_set_style(XFDASHBOARD_LABEL(entry->widget), XFDASHBOARD_LABEL_STYLE_ICON);
			else xfdashboard_label_set_style(XFDASHBOARD_LABEL(entry->widget), XFDASHBOARD_LABEL_STYLE_TEXT);
	}
}

/* A view button was clicked to activate it */
static void _xfdashboard_view_mode_selector_on_view_mode_button_clicked(XfdashboardViewModeSelector *self, gpointer inUserData)
{
	XfdashboardToggleButton					*button;
	XfdashboardViewModeSelectorEntry		*entry;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_MODE_SELECTOR(self));
	g_return_if_fail(XFDASHBOARD_IS_TOGGLE_BUTTON(inUserData));

	button=XFDASHBOARD_TOGGLE_BUTTON(inUserData);

	/* Get entry for view mode by looking up button */
	entry=_xfdashboard_view_mode_selector_find_entry_by_widget(self, GTK_WIDGET(button));
	if(!entry)
	{
		g_warning("Could not find view mode entry for clicked button at view mode selector");
		return;
	}

	/* Activate view mode at view */
	xfdashboard_view_modable_set_active_view_mode(XFDASHBOARD_VIEW_MODABLE(entry->view), entry->viewMode);
}

/* A new view mode was added to current active view of view embedding actor */
static void _xfdashboard_view_mode_selector_add_view_mode(XfdashboardViewModeSelector *self,
															XfdashboardViewMode *inViewMode)
{
	XfdashboardViewModeSelectorPrivate		*priv;
	XfdashboardViewModeSelectorEntry		*entry;
	const gchar								*viewModeName;
	XfdashboardImageInfo					*viewModeIcon;
	gboolean								isActive;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_MODE_SELECTOR(self));
	g_return_if_fail(inViewMode);

	priv=self->priv;

	/* Create entry for newly added view mode and connect signals */
	entry=_xfdashboard_view_mode_selector_entry_new(priv->activeView, inViewMode);
	if(!entry)
	{
		g_critical("Could not create entry for view mode '%s' of view '%s' at view selector",
					xfdashboard_view_mode_get_id(inViewMode),
					xfdashboard_view_get_id(priv->activeView));
		return;
	}

	entry->viewModeNameChangedSignalID=
		g_signal_connect_swapped(entry->viewMode,
									"name-changed",
									G_CALLBACK(_xfdashboard_view_mode_selector_on_view_mode_name_changed),
									self);

	entry->viewModeIconChangedSignalID=
		g_signal_connect_swapped(entry->viewMode,
									"icon-changed",
									G_CALLBACK(_xfdashboard_view_mode_selector_on_view_mode_icon_changed),
									self);

	/* Create button for newly added view mode and connect signals */
	viewModeName=xfdashboard_view_mode_get_name(inViewMode);
	viewModeIcon=xfdashboard_view_mode_get_icon(inViewMode);

	entry->widget=xfdashboard_toggle_button_new_with_text(viewModeName);
	xfdashboard_toggle_button_set_auto_toggle(XFDASHBOARD_TOGGLE_BUTTON(entry->widget), FALSE);
	if(viewModeIcon)
	{
		xfdashboard_label_set_icon(XFDASHBOARD_LABEL(entry->widget), viewModeIcon);
		xfdashboard_label_set_style(XFDASHBOARD_LABEL(entry->widget), XFDASHBOARD_LABEL_STYLE_ICON);
	}

	g_signal_connect_swapped(entry->widget,
								"clicked",
								G_CALLBACK(_xfdashboard_view_mode_selector_on_view_mode_button_clicked),
								self);

	/* If this view mode is the active one, set state to active at button */
	isActive=(xfdashboard_view_modable_get_active_view_mode(XFDASHBOARD_VIEW_MODABLE(entry->view))==inViewMode);
	xfdashboard_toggle_button_set_toggle_state(XFDASHBOARD_TOGGLE_BUTTON(entry->widget), isActive);

	/* Add tooltip to button */
	entry->tooltipAction=xfdashboard_tooltip_action_new();
	xfdashboard_tooltip_action_set_text(XFDASHBOARD_TOOLTIP_ACTION(entry->tooltipAction), viewModeName);
	xfdashboard_actor_add_action(XFDASHBOARD_ACTOR(entry->widget), entry->tooltipAction);

	/* Add button as child actor */
	xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), entry->widget);

	XFDASHBOARD_DEBUG(self, ACTOR,
						"Added button for added view mode '%s' of view '%s' at view embedder %s to view selector",
						viewModeName,
						xfdashboard_view_get_id(priv->activeView),
						G_OBJECT_TYPE_NAME(priv->viewEmbedder));

	/* Add entry for view to list */
	priv->entries=g_list_prepend(priv->entries, entry);

	/* Update visibility of view mode selector depending on policy and available
	 * view modes, if needed.
	 */
	_xfdashboard_view_mode_selector_update_visibility(self);
}

/* A view mode was removed from current active view of view embedding actor */
static void _xfdashboard_view_mode_selector_remove_view_mode(XfdashboardViewModeSelector *self,
																XfdashboardViewMode *inViewMode)
{
	XfdashboardViewModeSelectorPrivate		*priv;
	XfdashboardViewModeSelectorEntry		*entry;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_MODE_SELECTOR(self));
	g_return_if_fail(inViewMode);

	priv=self->priv;

	/* Get entry for view mode by looking up view mode */
	entry=_xfdashboard_view_mode_selector_find_entry_by_view_mode(self, inViewMode);
	if(!entry)
	{
		g_warning("Could not find view mode entry for view mode '%s' of view '%s' at view selector",
					xfdashboard_view_mode_get_id(inViewMode),
					xfdashboard_view_get_id(priv->activeView));
		return;
	}

	/* Remove entry from list before freeing it */
	priv->entries=g_list_remove(priv->entries, entry);

	/* Free entry which will destroy button, clean up signal handlers etc. */
	XFDASHBOARD_DEBUG(self, ACTOR,
						"Removed button for removed view mode '%s' of view '%s' at view embedder %s from view selector",
						xfdashboard_view_mode_get_id(inViewMode),
						xfdashboard_view_get_id(priv->activeView),
						G_OBJECT_TYPE_NAME(priv->viewEmbedder));
	_xfdashboard_view_mode_selector_entry_free(entry);

	/* Update visibility of view mode selector depending on policy and available
	 * view modes, if needed.
	 */
	_xfdashboard_view_mode_selector_update_visibility(self);
}

/* A view mode was added to active view so add a button for it */
static void _xfdashboard_view_mode_selector_on_view_mode_added(XfdashboardViewModeSelector *self,
																gpointer inUserData)
{
	XfdashboardViewMode						*viewMode;
	XfdashboardViewModeSelectorEntry		*entry;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_MODE_SELECTOR(self));
	g_return_if_fail(inUserData);

	viewMode=(XfdashboardViewMode*)inUserData;

	/* Add an entry for new view mode if not available (should never happen) */
	entry=_xfdashboard_view_mode_selector_find_entry_by_view_mode(self, viewMode);
	if(!entry)
	{
		_xfdashboard_view_mode_selector_add_view_mode(self, viewMode);
	}
}

/* A view mode was removed from active view so remove its button */
static void _xfdashboard_view_mode_selector_on_view_mode_removed(XfdashboardViewModeSelector *self,
																	gpointer inUserData)
{
	XfdashboardViewMode						*viewMode;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_MODE_SELECTOR(self));
	g_return_if_fail(inUserData);

	viewMode=(XfdashboardViewMode*)inUserData;

	/* Remove view mode from list */
	_xfdashboard_view_mode_selector_remove_view_mode(self, viewMode);
}

/* A view mode was activated so reflect new view mode state in its button */
static void _xfdashboard_view_mode_selector_on_view_mode_activated(XfdashboardViewModeSelector *self,
																	gpointer inUserData)
{
	XfdashboardViewModeSelectorPrivate		*priv;
	XfdashboardViewMode						*viewMode;
	XfdashboardViewModeSelectorEntry		*entry;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_MODE_SELECTOR(self));
	g_return_if_fail(inUserData);

	priv=self->priv;
	viewMode=(XfdashboardViewMode*)inUserData;

	/* Get entry for view mode by looking up view mode */
	entry=_xfdashboard_view_mode_selector_find_entry_by_view_mode(self, viewMode);
	if(!entry)
	{
		g_warning("Could not find view mode entry for view mode '%s' of view '%s' at view selector",
					xfdashboard_view_mode_get_id(viewMode),
					xfdashboard_view_get_id(priv->activeView));
		return;
	}

	/* Set toggled state of button representing this view mode */
	xfdashboard_toggle_button_set_toggle_state(XFDASHBOARD_TOGGLE_BUTTON(entry->widget), TRUE);
}

/* A view mode was deactivated so reflect new view mode state in its button */
static void _xfdashboard_view_mode_selector_on_view_mode_deactivated(XfdashboardViewModeSelector *self,
																		gpointer inUserData)
{
	XfdashboardViewModeSelectorPrivate		*priv;
	XfdashboardViewMode						*viewMode;
	XfdashboardViewModeSelectorEntry		*entry;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_MODE_SELECTOR(self));
	g_return_if_fail(inUserData);

	priv=self->priv;
	viewMode=(XfdashboardViewMode*)inUserData;

	/* Get entry for view mode by looking up view mode */
	entry=_xfdashboard_view_mode_selector_find_entry_by_view_mode(self, viewMode);
	if(!entry)
	{
		g_warning("Could not find view mode entry for view mode '%s' of view '%s' at view selector",
					xfdashboard_view_mode_get_id(viewMode),
					xfdashboard_view_get_id(priv->activeView));
		return;
	}

	/* Unset toggled state of button representing this view mode */
	xfdashboard_toggle_button_set_toggle_state(XFDASHBOARD_TOGGLE_BUTTON(entry->widget), FALSE);
}

/* The active view at view embedder actor has changed */
static void _xfdashboard_view_mode_selector_on_active_view_changed(XfdashboardViewModeSelector *self, gpointer inUserData)
{
	XfdashboardViewModeSelectorPrivate		*priv;
	GList									*viewModes;
	GList									*iter;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_MODE_SELECTOR(self));

	priv=self->priv;

	/* Release reference on current active view, disconnect signals and destroy
	 * all children.
	 */
	if(priv->entries)
	{
		/* Free list and free each list entry which will destroy button, clean
		 * up signal handlers etc.
		 */
		g_list_free_full(priv->entries, (GDestroyNotify)_xfdashboard_view_mode_selector_entry_free);
		priv->entries=NULL;
	}

	if(priv->activeView)
	{
		if(priv->activeViewModeAddedSignalID)
		{
			g_signal_handler_disconnect(priv->activeView, priv->activeViewModeAddedSignalID);
			priv->activeViewModeAddedSignalID=0;
		}

		if(priv->activeViewModeRemovedSignalID)
		{
			g_signal_handler_disconnect(priv->activeView, priv->activeViewModeRemovedSignalID);
			priv->activeViewModeRemovedSignalID=0;
		}

		if(priv->activeViewModeActivatedSignalID)
		{
			g_signal_handler_disconnect(priv->activeView, priv->activeViewModeActivatedSignalID);
			priv->activeViewModeActivatedSignalID=0;
		}

		if(priv->activeViewModeDeactivatedSignalID)
		{
			g_signal_handler_disconnect(priv->activeView, priv->activeViewModeDeactivatedSignalID);
			priv->activeViewModeDeactivatedSignalID=0;
		}

		priv->activeView=NULL;
	}

	/* Get the current active view of view embedder actor */
	priv->activeView=xfdashboard_view_embeddable_get_active_view(priv->viewEmbedder);
	if(!priv->activeView)
	{
		g_warning("Cannot determine active view of view embedder %s used in %s",
					G_OBJECT_TYPE_NAME(priv->viewEmbedder),
					G_OBJECT_TYPE_NAME(self));
		return;
	}

	/* Check if current active view supports view modes, i.e. it implements
	 * the XfdashboardViewModable interface.
	 */
	if(!XFDASHBOARD_IS_VIEW_MODABLE(priv->activeView))
	{
		XFDASHBOARD_DEBUG(self, ACTOR,
							"Current active view '%s' of view embedder %s used in %s does not support view modes",
							xfdashboard_view_get_id(priv->activeView),
							G_OBJECT_TYPE_NAME(priv->viewEmbedder),
							G_OBJECT_TYPE_NAME(self));

		/* Update visibility of view mode selector to hidden as this view does
		 * not support view modes and no view modes are available.
		 */
		_xfdashboard_view_mode_selector_update_visibility(self);

		return;
	}

	/* Get list of registered view modes at current active view and add each
	 * registered view mode as selection to view mode selector.
	 */
	viewModes=xfdashboard_view_modable_get_view_modes(XFDASHBOARD_VIEW_MODABLE(priv->activeView));
	if(!viewModes)
	{
		g_warning("Current active view %s of view embedder %s used in %s has no registered view modes",
					xfdashboard_view_get_id(priv->activeView),
					G_OBJECT_TYPE_NAME(priv->viewEmbedder),
					G_OBJECT_TYPE_NAME(self));
		return;
	}

	for(iter=viewModes; iter; iter=g_list_next(iter))
	{
		_xfdashboard_view_mode_selector_add_view_mode(self, (XfdashboardViewMode*)(iter->data));
	}

	/* Connect signals to new active view */
	priv->activeViewModeAddedSignalID=
		g_signal_connect_swapped(priv->activeView,
									"view-mode-added",
									G_CALLBACK(_xfdashboard_view_mode_selector_on_view_mode_added),
									self);

	priv->activeViewModeRemovedSignalID=
		g_signal_connect_swapped(priv->activeView,
									"view-mode-removed",
									G_CALLBACK(_xfdashboard_view_mode_selector_on_view_mode_removed),
									self);

	priv->activeViewModeActivatedSignalID=
		g_signal_connect_swapped(priv->activeView,
									"view-mode-activated",
									G_CALLBACK(_xfdashboard_view_mode_selector_on_view_mode_activated),
									self);

	priv->activeViewModeDeactivatedSignalID=
		g_signal_connect_swapped(priv->activeView,
									"view-mode-deactivated",
									G_CALLBACK(_xfdashboard_view_mode_selector_on_view_mode_deactivated),
									self);
}

/* Sets the XfdashboardViewEmbeddable whose view modes to show as selections */
static void _xfdashboard_view_mode_selector_set_view_embedder(XfdashboardViewModeSelector *self, XfdashboardViewEmbeddable *inViewEmbedder)
{
	XfdashboardViewModeSelectorPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_MODE_SELECTOR(self));
	g_return_if_fail(XFDASHBOARD_IS_VIEW_EMBEDDABLE(inViewEmbedder));

	priv=self->priv;

	/* Only set new value if it differs from current value */
	if(priv->viewEmbedder!=inViewEmbedder)
	{
		/* Release old view embedder actor if available */
		if(priv->viewEmbedder)
		{
			XFDASHBOARD_DEBUG(self, ACTOR,
								"Removing all view modes from view mode selector %s as view-embedding actor %s will be replaced",
								G_OBJECT_TYPE_NAME(self),
								G_OBJECT_TYPE_NAME(priv->viewEmbedder));

			/* Destroy all children */
			if(priv->entries)
			{
				/* Free list and free each list entry which will destroy button, clean
				 * up signal handlers etc.
				 */
				g_list_free_full(priv->entries, (GDestroyNotify)_xfdashboard_view_mode_selector_entry_free);
				priv->entries=NULL;
			}

			/* Release old view-embedding actor */
			if(priv->activeViewChangedID)
			{
				g_signal_handler_disconnect(priv->viewEmbedder, priv->activeViewChangedID);
				priv->activeViewChangedID=0;
			}
			g_object_unref(priv->viewEmbedder);
			priv->viewEmbedder=NULL;
		}

		/* Set new value */
		priv->viewEmbedder=XFDASHBOARD_VIEW_EMBEDDABLE(g_object_ref(inViewEmbedder));
		priv->activeViewChangedID=
			g_signal_connect_swapped(priv->viewEmbedder,
										"active-view-changed",
										G_CALLBACK(_xfdashboard_view_mode_selector_on_active_view_changed),
										self);

		XFDASHBOARD_DEBUG(self, ACTOR,
							"Set new view-embedding actor %s for view mode selector %s",
							G_OBJECT_TYPE_NAME(priv->viewEmbedder),
							G_OBJECT_TYPE_NAME(self));

		/* Call signal handler which is called when the active view at the
		 * view embedder actor has changed to create buttons for each view mode
		 * at the new active view.
		 */
		_xfdashboard_view_mode_selector_on_active_view_changed(self, NULL);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardViewModeSelectorProperties[PROP_VIEW_EMBEDDER]);
	}
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_view_mode_selector_dispose(GObject *inObject)
{
	XfdashboardViewModeSelector				*self=XFDASHBOARD_VIEW_MODE_SELECTOR(inObject);
	XfdashboardViewModeSelectorPrivate		*priv=self->priv;

	/* Release allocated resources */
	if(priv->entries)
	{
		/* Free list and free each list entry which will destroy button, clean
		 * up signal handlers etc.
		 */
		g_list_free_full(priv->entries, (GDestroyNotify)_xfdashboard_view_mode_selector_entry_free);
		priv->entries=NULL;
	}

	if(priv->activeView)
	{
		if(priv->activeViewModeAddedSignalID)
		{
			g_signal_handler_disconnect(priv->activeView, priv->activeViewModeAddedSignalID);
			priv->activeViewModeAddedSignalID=0;
		}

		if(priv->activeViewModeRemovedSignalID)
		{
			g_signal_handler_disconnect(priv->activeView, priv->activeViewModeRemovedSignalID);
			priv->activeViewModeRemovedSignalID=0;
		}

		if(priv->activeViewModeActivatedSignalID)
		{
			g_signal_handler_disconnect(priv->activeView, priv->activeViewModeActivatedSignalID);
			priv->activeViewModeActivatedSignalID=0;
		}

		if(priv->activeViewModeDeactivatedSignalID)
		{
			g_signal_handler_disconnect(priv->activeView, priv->activeViewModeDeactivatedSignalID);
			priv->activeViewModeDeactivatedSignalID=0;
		}

		priv->activeView=NULL;
	}

	if(priv->viewEmbedder)
	{
		if(priv->activeViewChangedID)
		{
			g_signal_handler_disconnect(priv->viewEmbedder, priv->activeViewChangedID);
			priv->activeViewChangedID=0;
		}
		g_object_unref(priv->viewEmbedder);
		priv->viewEmbedder=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_view_mode_selector_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_view_mode_selector_set_property(GObject *inObject,
													guint inPropID,
													const GValue *inValue,
													GParamSpec *inSpec)
{
	XfdashboardViewModeSelector		*self=XFDASHBOARD_VIEW_MODE_SELECTOR(inObject);

	switch(inPropID)
	{
		case PROP_VIEW_EMBEDDER:
			_xfdashboard_view_mode_selector_set_view_embedder(self, XFDASHBOARD_VIEW_EMBEDDABLE(g_value_get_object(inValue)));
			break;

		case PROP_SPACING:
			xfdashboard_view_mode_selector_set_spacing(self, g_value_get_int(inValue));
			break;

		case PROP_ORIENTATION:
			xfdashboard_view_mode_selector_set_orientation(self, g_value_get_enum(inValue));
			break;

		case PROP_POLICY:
			xfdashboard_view_mode_selector_set_policy(self, g_value_get_enum(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_view_mode_selector_get_property(GObject *inObject,
													guint inPropID,
													GValue *outValue,
													GParamSpec *inSpec)
{
	XfdashboardViewModeSelector		*self=XFDASHBOARD_VIEW_MODE_SELECTOR(inObject);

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

		case PROP_POLICY:
			g_value_set_enum(outValue, self->priv->policy);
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
static void xfdashboard_view_mode_selector_class_init(XfdashboardViewModeSelectorClass *klass)
{
	GObjectClass			*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	gobjectClass->set_property=_xfdashboard_view_mode_selector_set_property;
	gobjectClass->get_property=_xfdashboard_view_mode_selector_get_property;
	gobjectClass->dispose=_xfdashboard_view_mode_selector_dispose;

	/* Define properties */
	/**
	 * XfdashboardViewModeSelector:view-embedder:
	 *
	 * The view-embedding actor implementing the #XfdashboardViewEmbeddable
	 * interface and whose view modes to show.
	 */
	XfdashboardViewModeSelectorProperties[PROP_VIEW_EMBEDDER]=
		g_param_spec_object("view-embedder",
								"View embedder",
								"The view-embedding actor this selector belongs to",
								XFDASHBOARD_TYPE_VIEW_EMBEDDABLE,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardViewModeSelector:spacing:
	 *
	 * The spacing in pixels between each actor representing a view mode.
	 */
	XfdashboardViewModeSelectorProperties[PROP_SPACING]=
		g_param_spec_int("spacing",
							"Spacing",
							"The spacing between view modes children",
							0, G_MAXINT,
							0,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardViewModeSelector:orientation:
	 *
	 * The orientation of the #XfdashboardViewModeSelector.
	 */
	XfdashboardViewModeSelectorProperties[PROP_ORIENTATION]=
		g_param_spec_enum("orientation",
							"Orientation",
							"Orientation of view mode selector",
							GTK_TYPE_ORIENTATION,
							GTK_ORIENTATION_HORIZONTAL,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardViewModeSelector:policy:
	 *
	 * The policy when to show the #XfdashboardViewModeSelector.
	 */
	XfdashboardViewModeSelectorProperties[PROP_POLICY]=
		g_param_spec_enum("policy",
							"Policy",
							"The policy when the view mode selector is visible",
							GTK_TYPE_POLICY_TYPE,
							GTK_POLICY_AUTOMATIC,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardViewModeSelectorProperties);

	/* Define stylable properties */
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardViewModeSelectorProperties[PROP_SPACING]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardViewModeSelectorProperties[PROP_ORIENTATION]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardViewModeSelectorProperties[PROP_POLICY]);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_view_mode_selector_init(XfdashboardViewModeSelector *self)
{
	XfdashboardViewModeSelectorPrivate		*priv;

	priv=self->priv=xfdashboard_view_mode_selector_get_instance_private(self);

	/* Set up default values */
	priv->spacing=0;
	priv->orientation=GTK_ORIENTATION_HORIZONTAL;
	priv->entries=NULL;
	priv->viewEmbedder=NULL;
	priv->activeView=NULL;
	priv->activeViewModeAddedSignalID=0;
	priv->activeViewModeRemovedSignalID=0;
	priv->activeViewModeActivatedSignalID=0;
	priv->activeViewModeDeactivatedSignalID=0;
	priv->activeViewChangedID=0;
	priv->policy=GTK_POLICY_AUTOMATIC;

	/* Set up actor */
	gtk_widget_set_sensitive(GTK_WIDGET(self), TRUE);

	priv->layout=xfdashboard_box_layout_new();
	xfdashboard_box_layout_set_orientation(XFDASHBOARD_BOX_LAYOUT(priv->layout), priv->orientation);
	xfdashboard_actor_set_layout_manager(XFDASHBOARD_ACTOR(self), priv->layout);
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_view_mode_selector_new:
 *
 * Creates a new #XfdashboardViewModeSelector actor
 *
 * Returns: (transfer full): The newly created #XfdashboardViewModeSelector
 */
GtkWidget* xfdashboard_view_mode_selector_new(void)
{
	return(GTK_WIDGET(g_object_new(XFDASHBOARD_TYPE_VIEW_MODE_SELECTOR, NULL)));
}

/**
 * xfdashboard_view_mode_selector_get_spacing:
 * @self: A #XfdashboardViewModeSelector
 *
 * Retrieves the spacing between the actors of @self representing a choice of
 * all views.
 *
 * Returns: The spacing
 */
gint xfdashboard_view_mode_selector_get_spacing(XfdashboardViewModeSelector *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_MODE_SELECTOR(self), 0.0f);

	return(self->priv->spacing);
}

/**
 * xfdashboard_view_mode_selector_set_spacing:
 * @self: A #XfdashboardViewModeSelector
 * @inSpacing: The spacing between the actors of @self representing a view.
 *
 * Sets the spacing between the actors representing a view selection.
 */
void xfdashboard_view_mode_selector_set_spacing(XfdashboardViewModeSelector *self, gint inSpacing)
{
	XfdashboardViewModeSelectorPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_MODE_SELECTOR(self));
	g_return_if_fail(inSpacing>=0);

	priv=self->priv;

	/* Only set value if it changes */
	if(inSpacing!=priv->spacing)
	{
		/* Set new value */
		priv->spacing=inSpacing;
		xfdashboard_box_layout_set_spacing(XFDASHBOARD_BOX_LAYOUT(priv->layout), priv->spacing);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardViewModeSelectorProperties[PROP_SPACING]);
	}
}

/**
 * xfdashboard_view_mode_selector_get_orientation:
 * @self: A #XfdashboardViewModeSelector
 *
 * Retrieves the orientation of the @self.
 *
 * Returns: The orientation of the actor
 */

GtkOrientation xfdashboard_view_mode_selector_get_orientation(XfdashboardViewModeSelector *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_MODE_SELECTOR(self), GTK_ORIENTATION_HORIZONTAL);

	return(self->priv->orientation);
}

/**
 * xfdashboard_view_mode_selector_set_orientation:
 * @self: A #XfdashboardViewModeSelector
 * @inOrientation: The orientation of #XfdashboardViewModeSelector
 *
 * Sets the orientation at @self.
 */
void xfdashboard_view_mode_selector_set_orientation(XfdashboardViewModeSelector *self, GtkOrientation inOrientation)
{
	XfdashboardViewModeSelectorPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_MODE_SELECTOR(self));
	g_return_if_fail(inOrientation!=GTK_ORIENTATION_HORIZONTAL || inOrientation!=GTK_ORIENTATION_VERTICAL);

	priv=self->priv;

	/* Only set value if it changes */
	if(inOrientation!=priv->orientation)
	{
		/* Set new value */
		priv->orientation=inOrientation;
		xfdashboard_box_layout_set_orientation(XFDASHBOARD_BOX_LAYOUT(priv->layout), priv->orientation);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardViewModeSelectorProperties[PROP_ORIENTATION]);
	}
}

/**
 * xfdashboard_view_mode_selector_get_policy:
 * @self: A #XfdashboardViewModeSelector
 *
 * Retrieves the current policy for the view mode selector at @self.
 *
 * Returns: The policy of view mode selector
 */
GtkPolicyType xfdashboard_view_mode_selector_get_policy(XfdashboardViewModeSelector *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_MODE_SELECTOR(self), GTK_POLICY_AUTOMATIC);

	return(self->priv->policy);
}

/**
 * xfdashboard_view_mode_selector_set_policy:
 * @self: A #XfdashboardViewModeSelector
 * @inPolicy: The policy for view mode selector
 *
 * Sets the scrollbar policy for the view mode selector at @self to @inPolicy.
 *
 * The policy determines when the view mode selector should appear. If the
 * policy at @inPolicy is set to %GTK_POLICY_ALWAYS, the view mode selector is
 * always present, except if the active view does not support view modes at all.
 * If it is set to %GTK_POLICY_NEVER, the view mode selector is never present.
 * If it is set to %GTK_POLICY_AUTOMATIC, the view mode selector is present only
 * if needed, i.e. if more than one view mode is available for selection.
 */
void xfdashboard_view_mode_selector_set_policy(XfdashboardViewModeSelector *self, GtkPolicyType inPolicy)
{
	XfdashboardViewModeSelectorPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_MODE_SELECTOR(self));

	priv=self->priv;

	/* Only set new value if it differs from current value */
	if(priv->policy!=inPolicy)
	{
		/* Set new value */
		priv->policy=inPolicy;
		_xfdashboard_view_mode_selector_update_visibility(self);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardViewModeSelectorProperties[PROP_POLICY]);
	}
}
