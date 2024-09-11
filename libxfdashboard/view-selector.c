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
 * each view added to a #XfdashboardViewpad. It behave like a radio button group
 * where you can choose one among many others. That means when one of them is
 * selected, all other will be deselected. Only one #XfdashboardToggleButton
 * can be active at one time.
 *
 * A #XfdashboardViewSelector is usually created in the layout definition
 * of a theme but it can also be created with xfdashboard_view_selector_new()
 * followed by a call to xfdashboard_view_selector_set_viewpad() or with
 * xfdashboard_view_selector_new_for_viewpad() for short.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/view-selector.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/stylable.h>
#include <libxfdashboard/tooltip-action.h>
#include <libxfdashboard/view.h>
#include <libxfdashboard/debug.h>


/* Define this class in GObject system */
struct _XfdashboardViewSelectorPrivate
{
	/* Properties related */
	gint						spacing;
	XfdashboardViewpad			*viewpad;
	GtkOrientation				orientation;

	/* Instance related */
	GtkLayoutManager			*layout;
	GList						*entries;
};

G_DEFINE_TYPE_WITH_PRIVATE(XfdashboardViewSelector,
							xfdashboard_view_selector,
							XFDASHBOARD_TYPE_ACTOR)

/* Properties */
enum
{
	PROP_0,

	PROP_VIEWPAD,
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
	g_return_if_fail(XFDASHBOARD_IS_BUTTON(inUserData));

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
	xfdashboard_viewpad_set_active_view(priv->viewpad, entry->view);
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

	XFDASHBOARD_DEBUG(entry->widget, ACTOR,
						"%s button %s@%p for %s view '%s' at view selector as 'enabled' state changed",
						xfdashboard_view_get_enabled(view) ? "Show" : "Hide",
						G_OBJECT_TYPE_NAME(entry->widget), entry->widget,
						xfdashboard_view_get_enabled(view) ? "enabled" : "disabled",
						xfdashboard_view_get_id(view));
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

	XFDASHBOARD_DEBUG(entry->widget, ACTOR,
						"Set toggle state to TRUE at button %s@%p for view '%s' at view selector as view was activated",
						G_OBJECT_TYPE_NAME(entry->widget), entry->widget,
						xfdashboard_view_get_id(view));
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

	XFDASHBOARD_DEBUG(entry->widget, ACTOR,
						"Set toggle state to FALSE at button %s@%p for view '%s' at view selector as view was deactivated",
						G_OBJECT_TYPE_NAME(entry->widget), entry->widget,
						xfdashboard_view_get_id(view));
}

/* Called when an icon of a view has changed */
static void _xfdashboard_view_selector_on_view_icon_changed(XfdashboardViewSelector *self, const gchar *inOldIcon, gpointer inUserData)
{
	XfdashboardView						*view;
	XfdashboardViewSelectorEntry		*entry;
	const gchar							*icon;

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

	XFDASHBOARD_DEBUG(entry->widget, ACTOR,
						"Change icon from '%s' to '%s' at button %s@%p for view '%s' at view selector as icon changed",
						inOldIcon,
						icon,
						G_OBJECT_TYPE_NAME(entry->widget), entry->widget,
						xfdashboard_view_get_id(view));
}

/* Called when the name of a view has changed */
static void _xfdashboard_view_selector_on_view_name_changed(XfdashboardView *inView, const gchar *inOldName, gpointer inUserData)
{
	XfdashboardTooltipAction			*action;
	const gchar							*name;

	g_return_if_fail(XFDASHBOARD_IS_VIEW(inView));
	g_return_if_fail(XFDASHBOARD_IS_TOOLTIP_ACTION(inUserData));

	action=XFDASHBOARD_TOOLTIP_ACTION(inUserData);

	/* Get new name of view */
	name=xfdashboard_view_get_name(inView);

	/* Set new name of view as tooltip text */
	xfdashboard_tooltip_action_set_text(action, name);
}

/* Called when a new view was added to viewpad */
static void _xfdashboard_view_selector_on_view_added(XfdashboardViewSelector *self,
														XfdashboardView *inView,
														gpointer inUserData)
{
	XfdashboardViewSelectorPrivate		*priv;
	XfdashboardViewSelectorEntry		*entry;
	gchar								*viewName;
	const gchar							*viewIcon;
	gboolean							isActive;
	XfdashboardAction					*action;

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
	viewName=g_markup_printf_escaped("%s", xfdashboard_view_get_name(inView));
	viewIcon=xfdashboard_view_get_icon(inView);

	entry->widget=xfdashboard_toggle_button_new_with_text(viewName);
	xfdashboard_toggle_button_set_auto_toggle(XFDASHBOARD_TOGGLE_BUTTON(entry->widget), FALSE);
	xfdashboard_label_set_sync_icon_size(XFDASHBOARD_LABEL(entry->widget), TRUE);
	xfdashboard_label_set_icon(XFDASHBOARD_LABEL(entry->widget), viewIcon);
	xfdashboard_label_set_style(XFDASHBOARD_LABEL(entry->widget), XFDASHBOARD_LABEL_STYLE_ICON);
	entry->widgetClickedSignalID=
		g_signal_connect_swapped(entry->widget,
									"clicked",
									G_CALLBACK(_xfdashboard_view_selector_on_view_button_clicked),
									self);

	isActive=(xfdashboard_viewpad_get_active_view(priv->viewpad)==inView);
	xfdashboard_toggle_button_set_toggle_state(XFDASHBOARD_TOGGLE_BUTTON(entry->widget), isActive);

	if(xfdashboard_view_get_enabled(inView)) gtk_widget_set_visible(entry->widget, TRUE);
		else gtk_widget_set_visible(entry->widget, FALSE);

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

	/* Add tooltip to button */
	action=xfdashboard_tooltip_action_new();
	xfdashboard_tooltip_action_set_text(XFDASHBOARD_TOOLTIP_ACTION(action), viewName);
	xfdashboard_actor_add_action(XFDASHBOARD_ACTOR(entry->widget), action);
	entry->viewNameChangedSignalID=
		g_signal_connect(inView,
							"name-changed",
							G_CALLBACK(_xfdashboard_view_selector_on_view_name_changed),
							action);

	/* Add button as child actor */
	xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), entry->widget);

	XFDASHBOARD_DEBUG(self, ACTOR,
						"Added %s button for %s view '%s' to view selector",
						xfdashboard_view_get_enabled(inView) ? "visible" : "hidden",
						xfdashboard_view_get_enabled(inView) ? "enabled" : "disabled",
						xfdashboard_view_get_id(inView));
g_message("%s: Added button %s@%p for view %s@%p to %s@%p",
			__FUNCTION__,
			G_OBJECT_TYPE_NAME(entry->widget), entry->widget,
			G_OBJECT_TYPE_NAME(inView), inView,
			G_OBJECT_TYPE_NAME(self), self);

	/* Add entry for view to list */
	priv->entries=g_list_prepend(priv->entries, entry);

	/* Release allocated resources */
	g_free(viewName);
}

/* Called when a view was removed to viewpad */
static void _xfdashboard_view_selector_on_view_removed(XfdashboardViewSelector *self,
														XfdashboardView *inView,
														gpointer inUserData)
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
	_xfdashboard_view_selector_entry_free(entry);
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

	if(priv->viewpad)
	{
		g_signal_handlers_disconnect_by_data(priv->viewpad, self);
		g_object_unref(priv->viewpad);
		priv->viewpad=NULL;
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
		case PROP_VIEWPAD:
			xfdashboard_view_selector_set_viewpad(self, XFDASHBOARD_VIEWPAD(g_value_get_object(inValue)));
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
		case PROP_VIEWPAD:
			g_value_set_object(outValue, self->priv->viewpad);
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
	 * XfdashboardViewSelector:viewpad:
	 *
	 * Sets the #XfdashboardViewpad whose views to show
	 */
	XfdashboardViewSelectorProperties[PROP_VIEWPAD]=
		g_param_spec_object("viewpad",
								"Viewpad",
								"The viewpad this selector belongs to",
								XFDASHBOARD_TYPE_VIEWPAD,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardViewSelector:spacing:
	 *
	 * Sets the spacing in pixels between each actor representing a view selection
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
	 * Sets the orientation of the #XfdashboardViewSelector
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
	priv->viewpad=NULL;
	priv->spacing=0;
	priv->orientation=GTK_ORIENTATION_HORIZONTAL;
	priv->entries=NULL;

	/* Set up actor */
	gtk_widget_set_sensitive(GTK_WIDGET(self), TRUE);

	priv->layout=gtk_box_layout_new(priv->orientation);
	gtk_widget_set_layout_manager(GTK_WIDGET(self), priv->layout);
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
 * xfdashboard_view_selector_new_for_viewpad:
 * @inViewpad: The #XfdashboardViewpad whose views to show in this actor
 *
 * Creates a new #XfdashboardViewSelector actor, using @inViewpad as viewpad
 * whose views to show as #XfdashboardToggleButton<!-- -->s.
 *
 * This function is more or less equivalent to calling xfdashboard_view_selector_new()
 * and xfdashboard_view_selector_set_viewpad().
 *
 * |[<!-- language="C" -->
 *   ClutterActor       *viewSelector;
 *   XfdashboardViewpad *viewpad;
 *
 *   viewpad=XFDASHBOARD_VIEWPAD(...Get viewpad somehow...);
 *
 *   viewSelector=xfdashboard_view_selector_new();
 *   xfdashboard_view_selector_set_viewpad(XFDASHBOARD_VIEW_SELECTOR(viewSelector), viewpad);
 * ]|
 *
 * Returns: (transfer full): The newly created #XfdashboardViewSelector
 */
GtkWidget* xfdashboard_view_selector_new_for_viewpad(XfdashboardViewpad *inViewpad)
{
	return(GTK_WIDGET(g_object_new(XFDASHBOARD_TYPE_VIEW_SELECTOR,
										"viewpad", inViewpad,
										NULL)));
}

/**
 * xfdashboard_view_selector_get_viewpad:
 * @self: A #XfdashboardViewSelector
 *
 * Retrieves the #XfdashboardViewpad whose views are shown at @self.
 *
 * Returns: (transfer none): The #XfdashboardViewpad whose views are shown
 */
XfdashboardViewpad* xfdashboard_view_selector_get_viewpad(XfdashboardViewSelector *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_SELECTOR(self), NULL);

	return(self->priv->viewpad);
}

/**
 * xfdashboard_view_selector_set_viewpad:
 * @self: A #XfdashboardViewSelector
 * @inViewpad: The #XfdashboardViewpad whose views to show at this actor
 *
 * Sets the #XfdashboardViewpad whose views to show as a choice of views
 * at @self.
 */
void xfdashboard_view_selector_set_viewpad(XfdashboardViewSelector *self, XfdashboardViewpad *inViewpad)
{
	XfdashboardViewSelectorPrivate		*priv;
	GList								*views, *entry;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_SELECTOR(self));
	g_return_if_fail(XFDASHBOARD_IS_VIEWPAD(inViewpad));

	priv=self->priv;

	/* Only set new value if it differs from current value */
	if(priv->viewpad!=inViewpad)
	{
		/* Release old viewpad if available */
		if(priv->viewpad)
		{
			XFDASHBOARD_DEBUG(self, ACTOR,
								"Removing all views from view selector %s@%p as viewpad %s@%p will be replaced",
								G_OBJECT_TYPE_NAME(self), self,
								G_OBJECT_TYPE_NAME(priv->viewpad), priv->viewpad);

			/* Destroy all children */
			xfdashboard_actor_remove_all_children(XFDASHBOARD_ACTOR(self));

			/* Release old viewpad */
			g_signal_handlers_disconnect_by_data(priv->viewpad, self);
			g_object_unref(priv->viewpad);
			priv->viewpad=NULL;
		}

		/* Set new value */
		priv->viewpad=XFDASHBOARD_VIEWPAD(g_object_ref(inViewpad));
		g_signal_connect_swapped(priv->viewpad, "view-added", G_CALLBACK(_xfdashboard_view_selector_on_view_added), self);
		g_signal_connect_swapped(priv->viewpad, "view-removed", G_CALLBACK(_xfdashboard_view_selector_on_view_removed), self);

		XFDASHBOARD_DEBUG(self, ACTOR,
							"Set new viewpad %s@%p for view-selector %s@%p",
							G_OBJECT_TYPE_NAME(priv->viewpad), priv->viewpad,
							G_OBJECT_TYPE_NAME(self), self);

		/* Create instance of each registered view type and add it to this actor
		 * and connect signals
		 */
		views=xfdashboard_viewpad_get_views(priv->viewpad);
		for(entry=views; entry; entry=g_list_next(entry))
		{
			_xfdashboard_view_selector_on_view_added(self, XFDASHBOARD_VIEW(entry->data), priv->viewpad);
		}
		g_list_free(views);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardViewSelectorProperties[PROP_VIEWPAD]);
	}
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
		gtk_box_layout_set_spacing(GTK_BOX_LAYOUT(priv->layout), priv->spacing);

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
		g_object_set(G_OBJECT(priv->layout),
						"orientation", priv->orientation,
						NULL);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardViewSelectorProperties[PROP_ORIENTATION]);
	}
}
