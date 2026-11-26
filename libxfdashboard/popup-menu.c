/*
 * popup-menu: A pop-up menu with menu items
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
 * SECTION:popup-menu
 * @short_description: A pop-up menu showing with menu items
 * @include: libxfdashboard/libxfdashboard.h
 *
 * A #XfdashboardPopupMenu implements a menu consisting of a list of
 * #GtkWidget objects implementing the #XfdashboardPopupMenuItem interface as
 * menu items which can be navigated and activated by the user to perform the
 * associated action of the selected menu item.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/popup-menu.h>

#include <glib/gi18n-lib.h>
#include <gtk/gtk.h>
#include <gdk/gdk.h>
#include <math.h>

#include <libxfdashboard/box-layout.h>
#include <libxfdashboard/core.h>
#include <libxfdashboard/enums.h>
#include <libxfdashboard/focusable.h>
#include <libxfdashboard/focus-manager.h>
#include <libxfdashboard/label.h>
#include <libxfdashboard/selection-controller.h>
#include <libxfdashboard/utils.h>
#include <libxfdashboard/debug.h>


/* Define this class in GObject system */
static void _xfdashboard_popup_menu_focusable_iface_init(XfdashboardFocusableInterface *iface);
static void _xfdashboard_popup_menu_stylable_iface_init(XfdashboardStylableInterface *iface);

struct _XfdashboardPopupMenuPrivate
{
	/* Properties related */
	GtkWidget							*source;

	gboolean							titleVisible;
	gchar								*titleText;
	XfdashboardImageInfo				*titleIcon;

	/* Instance related */
	gboolean							isActive;

	GtkWidget							*title;
	GtkWidget							*itemsContainer;

	XfdashboardWindowTracker			*windowTracker;

	XfdashboardFocusManager				*focusManager;
	gpointer							oldFocusable;
	XfdashboardSelectionController		*selectionController;

	XfdashboardStage					*stage;
	guint								capturedEventSignalID;

	guint								sourceDestroySignalID;

	guint								suspendSignalID;
};

G_DEFINE_TYPE_WITH_CODE(XfdashboardPopupMenu,
						xfdashboard_popup_menu,
						XFDASHBOARD_TYPE_ACTOR,
						G_ADD_PRIVATE(XfdashboardPopupMenu)
						G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_FOCUSABLE, _xfdashboard_popup_menu_focusable_iface_init)
						G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_STYLABLE, _xfdashboard_popup_menu_stylable_iface_init));

/* Properties */
enum
{
	PROP_0,

	PROP_SOURCE,

	PROP_SHOW_TITLE,
	PROP_TITLE,
	PROP_TITLE_ICON,

	PROP_LAST
};

static GParamSpec* XfdashboardPopupMenuProperties[PROP_LAST]={ 0, };

/* Signals */
enum
{
	SIGNAL_ACTIVATED,
	SIGNAL_DONE,

	SIGNAL_LAST
};

static guint XfdashboardPopupMenuSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Suspension state of application changed */
static void _xfdashboard_popup_menu_on_application_suspended_changed(XfdashboardPopupMenu *self,
																		GParamSpec *inSpec,
																		gpointer inUserData)
{
	XfdashboardCore					*core;
	gboolean						isSuspended;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU(self));
	g_return_if_fail(XFDASHBOARD_IS_CORE(inUserData));

	core=XFDASHBOARD_CORE(inUserData);

	/* Get application suspend state */
	isSuspended=xfdashboard_core_is_suspended(core);

	/* If application is suspended then cancel pop-up menu */
	if(isSuspended)
	{
		XFDASHBOARD_DEBUG(self, ACTOR,
							"Cancel active pop-up menu '%s' for source %s@%p because core was suspended",
							xfdashboard_popup_menu_get_title(self),
							self->priv->source ? G_OBJECT_TYPE_NAME(self->priv->source) : "<nil>",
							self->priv->source);

		xfdashboard_popup_menu_done(self);
	}
}

/* An event occured after a popup menu was activated so check if popup menu
 * should be cancelled because a button was pressed and release outside the
 * popup menu. We do not check key events here because they were already handled
 * by intercepting "key-event" signals of stage.
 */
static gboolean _xfdashboard_popup_menu_on_captured_raw_event(XfdashboardPopupMenu *self,
																GdkEvent* inEvent,
																gpointer inUserData)
{
	gboolean						cancelPopupMenu;
	gboolean						eventResult;

	g_return_val_if_fail(XFDASHBOARD_IS_POPUP_MENU(self), GDK_EVENT_PROPAGATE);
	g_return_val_if_fail(GDK_IS_EVENT(inEvent), GDK_EVENT_PROPAGATE);
	g_return_val_if_fail(XFDASHBOARD_IS_STAGE(inUserData), GDK_EVENT_PROPAGATE);

	cancelPopupMenu=FALSE;
	eventResult=GDK_EVENT_PROPAGATE;

	/* Check if popup menu should be cancelled depending on event */
	switch(gdk_event_get_event_type(inEvent))
	{
		case GDK_KEY_PRESS:
		case GDK_KEY_RELEASE:
			/* Only handle the special key "ESC" to prevent the current default
			 * action for this key to happen, e.g. clearing the search box, as
			 * we want to use it to cancel this popup menu. All other key
			 * events, especially those handled by focus manager, should be
			 * processed as usual.
			 */
			{
				if(!cancelPopupMenu &&
					gdk_key_event_get_keyval(inEvent)==GDK_KEY_Escape)
				{
					/* If 'ESC' is pressed but not released yet, then only stop
					 * the event signal emission but do not cancel pop-up menu.
					 */
					eventResult=GDK_EVENT_STOP;
					if(gdk_event_get_event_type(inEvent)==GDK_KEY_RELEASE)
					{
						/* Cancel pop-up menu as the key was released */
						cancelPopupMenu=TRUE;
					}
				}
			}
			break;

		case GDK_TOUCH_BEGIN:
		case GDK_BUTTON_RELEASE:
			/* If button was released or a touch begins outside popup menu,
			 * cancel this popup menu.
			 */
			{
				gdouble							eventX, eventY;
				gint							translatedX, translatedY;
				gint							w, h;

				/* Translate event coordinates from stage coordinate system into
				 * coordinate system of pop-up menu and check if translated
				 * coordinates are within the pop-up menu widget, i.e.
				 * within (0,0)-[width x height].
				 */
				w=gtk_widget_get_width(GTK_WIDGET(self));
				h=gtk_widget_get_height(GTK_WIDGET(self));
				if(gdk_event_get_position(inEvent, &eventX, &eventY) &&
					xfdashboard_transform_coords_from_stage_to_widget(GTK_WIDGET(self), eventX, eventY, &translatedX, &translatedY) &&
					(translatedX<0 || translatedX>=w || translatedY<0 || translatedY>=h))
				{
					/* Cancel popup menu */
					cancelPopupMenu=TRUE;

					/* Do not let this event be handled */
					eventResult=GDK_EVENT_STOP;
				}
			}
			break;

		default:
			/* Let all other event pass through */
			break;
	}

	/* Cancel popup-menu if requested */
	if(cancelPopupMenu)
	{
		/* Cancel popup menu */
		xfdashboard_popup_menu_done(self);
	}

	/* Return event result if to further process it or to stop the handling of
	 * this event.
	 */
	return(eventResult);
}

/* Menu item was activated */
static void _xfdashboard_popup_menu_on_menu_item_activated(XfdashboardPopupMenu *self,
															gpointer inUserData)
{
	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU(self));

	/* Cancel pop-up menu as menu item was activated and its callback function
	 * was called by its meta object.
	 */
	xfdashboard_popup_menu_done(self);
}

/* Update title actors and their visibility */
static void _xfdashboard_popup_menu_update_title_actors(XfdashboardPopupMenu *self)
{
	XfdashboardPopupMenuPrivate		*priv;
	XfdashboardLabelStyle			oldStyle;
	XfdashboardLabelStyle			newStyle;
	gboolean						oldVisible;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU(self));

	priv=self->priv;

	/* Get current visibility state */
	oldVisible=gtk_widget_get_visible(priv->title);
	oldStyle=xfdashboard_label_get_style(XFDASHBOARD_LABEL(priv->title));

	/* Determine new visibility state depending on if title and/or icon of title
	 * should be shown or not.
	 */
	newStyle=XFDASHBOARD_LABEL_STYLE_TEXT;
	if(priv->titleIcon) newStyle=XFDASHBOARD_LABEL_STYLE_BOTH;

	/* Set new visibility style if changed and re-layout title actor */
	if(oldStyle!=newStyle)
	{
		xfdashboard_label_set_style(XFDASHBOARD_LABEL(priv->title), newStyle);
	}

	/* Set text and icon */
	xfdashboard_label_set_text(XFDASHBOARD_LABEL(priv->title), priv->titleText);
	xfdashboard_label_set_icon(XFDASHBOARD_LABEL(priv->title), priv->titleIcon);

	/* Show or hide actor */
	if(oldVisible!=priv->titleVisible)
	{
		gtk_widget_set_visible(priv->title, priv->titleVisible);
	}
}

/* The source actor was destroyed so cancel this pop-up menu if active and
 * destroy it if automatic destruction was turned on.
 */
static void _xfdashboard_popup_menu_on_source_destroy(XfdashboardPopupMenu *self,
														gpointer inUserData)
{
	XfdashboardPopupMenuPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU(self));
	g_return_if_fail(GTK_IS_WIDGET(inUserData));

	priv=self->priv;

	/* Unset and clean-up source */
	if(priv->source)
	{
		/* Disconnect signal handler */
		if(priv->sourceDestroySignalID)
		{
			g_signal_handler_disconnect(priv->source, priv->sourceDestroySignalID);
			priv->sourceDestroySignalID=0;
		}

		/* Release source */
		g_object_remove_weak_pointer(G_OBJECT(priv->source), (gpointer*)&priv->source);
		priv->source=NULL;
	}

	/* Cancel pop-up menu */
	xfdashboard_popup_menu_done(self);
}

/* Set source widget */
static void _xfdashboard_popup_menu_set_source(XfdashboardPopupMenu *self, GtkWidget *inSource)
{
	XfdashboardPopupMenuPrivate			*priv;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU(self));
	g_return_if_fail(!inSource || XFDASHBOARD_IS_STYLABLE(inSource));
	g_return_if_fail(!inSource || GTK_IS_WIDGET(inSource));

	priv=self->priv;

	/* Set value if changed */
	if(priv->source!=inSource)
	{
		/* Release old source if set */
		if(priv->source)
		{
			/* Disconnect signal handler */
			g_signal_handler_disconnect(priv->source, priv->sourceDestroySignalID);
			priv->sourceDestroySignalID=0;

			/* Release source */
			g_object_remove_weak_pointer(G_OBJECT(priv->source), (gpointer*)&priv->source);
			priv->source=NULL;
		}

		/* Set value */
		if(inSource)
		{
			/* Set up source */
			priv->source=inSource;
			g_object_add_weak_pointer(G_OBJECT(priv->source), (gpointer*)&priv->source);

			/* Connect signal handler */
			priv->sourceDestroySignalID=g_signal_connect_swapped(priv->source,
																	"destroy",
																	G_CALLBACK(_xfdashboard_popup_menu_on_source_destroy),
																	self);
		}

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardPopupMenuProperties[PROP_SOURCE]);
	}
}


/* IMPLEMENTATION: XfdashboardActor */

/* A widget was added to actor */
static void _xfdashboard_popup_menu_child_added(XfdashboardActor *inActor,
													GtkWidget *inChild)
{
	XfdashboardPopupMenu			*self;
	XfdashboardPopupMenuPrivate		*priv;
	GtkWidget						*parent;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU(inActor));
	g_return_if_fail(GTK_IS_WIDGET(inChild));

	self=XFDASHBOARD_POPUP_MENU(inActor);
	priv=self->priv;

	/* If added child is not added to menu items container, do nothing */
	parent=gtk_widget_get_parent(inChild);
	if(parent!=priv->itemsContainer)
	{
		XFDASHBOARD_DEBUG(self, ACTOR,
							"Skip widget %s not added to items container of pop-up menu %s",
							G_OBJECT_TYPE_NAME(inChild),
							G_OBJECT_TYPE_NAME(self));
		return;
	}

	/* If added child is not a pop-up menu item, print a warning and return */
	if(!XFDASHBOARD_IS_POPUP_MENU_ITEM(inChild))
	{
		g_warning("Cannot set up widget %s as menu item at %s as it does not implement %s",
					G_OBJECT_TYPE_NAME(inChild),
					G_OBJECT_TYPE_NAME(self),
					g_type_name(XFDASHBOARD_TYPE_POPUP_MENU_ITEM));
		return;
	}

	/* Add CSS class 'popup-menu-item' to newly added menu item if is
	 * stylable.
	 */
	if(XFDASHBOARD_IS_STYLABLE(inChild))
	{
		xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(inChild), "popup-menu-item");
	}

	/* Connect to "activate" signal of pop-up menu item to get notified that
	 * a selection was made and this pop-up menu is done.
	 */
	g_signal_connect_data(inChild,
							"activate",
							G_CALLBACK(_xfdashboard_popup_menu_on_menu_item_activated),
							self,
							NULL,
							G_CONNECT_SWAPPED | G_CONNECT_AFTER);
}

/* A widget was removed from actor */
static void _xfdashboard_popup_menu_child_removed(XfdashboardActor *inActor,
													GtkWidget *inChild)
{
	XfdashboardPopupMenu			*self;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU(inActor));
	g_return_if_fail(GTK_IS_WIDGET(inChild));

	self=XFDASHBOARD_POPUP_MENU(inActor);

	/* Remove CSS class 'popup-menu-item' from removed menu item if is
	 * stylable.
	 */
	if(XFDASHBOARD_IS_STYLABLE(inChild))
	{
		xfdashboard_stylable_remove_class(XFDASHBOARD_STYLABLE(inChild), "popup-menu-item");
	}

	/* Remove the "activate" signal handler */
	g_signal_handlers_disconnect_by_func(inChild,
											G_CALLBACK(_xfdashboard_popup_menu_on_menu_item_activated),
											self);
}


/* IMPLEMENTATION: Interface XfdashboardFocusable */

/* Determine if actor can get the focus */
static gboolean _xfdashboard_popup_menu_focusable_can_focus(XfdashboardFocusable *inFocusable)
{
	XfdashboardPopupMenu			*self;
	XfdashboardPopupMenuPrivate		*priv;
	XfdashboardFocusableInterface	*selfIface;
	XfdashboardFocusableInterface	*parentIface;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_POPUP_MENU(inFocusable), FALSE);

	self=XFDASHBOARD_POPUP_MENU(inFocusable);
	priv=self->priv;

	/* Call parent class interface function */
	selfIface=XFDASHBOARD_FOCUSABLE_GET_IFACE(inFocusable);
	parentIface=g_type_interface_peek_parent(selfIface);

	if(parentIface && parentIface->can_focus)
	{
		if(!parentIface->can_focus(inFocusable))
		{
			return(FALSE);
		}
	}

	/* Only active pop-up menus can be focused */
	if(!priv->isActive) return(FALSE);

	/* If we get here this actor can be focused */
	return(TRUE);
}

/* Actor lost focus */
static void _xfdashboard_popup_menu_focusable_unset_focus(XfdashboardFocusable *inFocusable)
{
	XfdashboardPopupMenu			*self;
	XfdashboardPopupMenuPrivate		*priv;
	XfdashboardFocusableInterface	*selfIface;
	XfdashboardFocusableInterface	*parentIface;

	g_return_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable));
	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU(inFocusable));

	self=XFDASHBOARD_POPUP_MENU(inFocusable);
	priv=self->priv;

	/* Call parent class interface function */
	selfIface=XFDASHBOARD_FOCUSABLE_GET_IFACE(inFocusable);
	parentIface=g_type_interface_peek_parent(selfIface);

	if(parentIface && parentIface->unset_focus)
	{
		parentIface->unset_focus(inFocusable);
	}

	/* If this pop-up menu is active (has flag set) then it was not cancelled
	 * and this actor lost its focus in any other way than expected. So do not
	 * refocus old remembered focusable as it may not be the one which has the
	 * focus before.
	 */
	if(priv->isActive &&
		priv->oldFocusable)
	{
		g_object_remove_weak_pointer(G_OBJECT(priv->oldFocusable), &priv->oldFocusable);
		priv->oldFocusable=NULL;
	}

	/* This actor lost focus so ensure that this popup menu is cancelled */
	xfdashboard_popup_menu_done(self);
}

/* Determine if this actor supports selection */
static gboolean _xfdashboard_popup_menu_focusable_supports_selection(XfdashboardFocusable *inFocusable)
{
	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_POPUP_MENU(inFocusable), FALSE);

	/* This actor supports selection */
	return(TRUE);
}

/* Get current selection */
static GtkWidget* _xfdashboard_popup_menu_focusable_get_selection(XfdashboardFocusable *inFocusable)
{
	XfdashboardPopupMenu			*self;
	XfdashboardPopupMenuPrivate		*priv;
	GtkWidget						*selection;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), NULL);
	g_return_val_if_fail(XFDASHBOARD_IS_POPUP_MENU(inFocusable), NULL);

	self=XFDASHBOARD_POPUP_MENU(inFocusable);
	priv=self->priv;

	/* Get current selection */
	selection=xfdashboard_selection_controller_get_selection(priv->selectionController);

	/* Return current selection */
	return(selection);
}

/* Set new selection */
static gboolean _xfdashboard_popup_menu_focusable_set_selection(XfdashboardFocusable *inFocusable,
																GtkWidget *inSelection)
{
	XfdashboardPopupMenu			*self;
	XfdashboardPopupMenuPrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_POPUP_MENU(inFocusable), FALSE);
	g_return_val_if_fail(!inSelection || XFDASHBOARD_IS_POPUP_MENU_ITEM(inSelection), FALSE);
	g_return_val_if_fail(!inSelection || GTK_IS_WIDGET(inSelection), FALSE);

	self=XFDASHBOARD_POPUP_MENU(inFocusable);
	priv=self->priv;

	/* Check that selection is a child of this actor */
	if(inSelection &&
		!xfdashboard_actor_contains_child(XFDASHBOARD_ACTOR(self), inSelection))
	{
		g_warning("%s is not a child of %s and cannot be selected",
					G_OBJECT_TYPE_NAME(inSelection),
					G_OBJECT_TYPE_NAME(self));

		return(FALSE);
	}

	/* Set new selection */
	xfdashboard_selection_controller_set_selection(priv->selectionController, inSelection);

	/* New selection was set successfully */
	return(TRUE);
}

/* Find requested selection target depending of current selection */
static GtkWidget* _xfdashboard_popup_menu_focusable_find_selection(XfdashboardFocusable *inFocusable,
																		GtkWidget *inSelection,
																		XfdashboardSelectionTarget inDirection)
{
	XfdashboardPopupMenu				*self;
	XfdashboardPopupMenuPrivate			*priv;
	GtkWidget							*selection;
	GtkWidget							*newSelection;
	gchar								*valueName;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), NULL);
	g_return_val_if_fail(XFDASHBOARD_IS_POPUP_MENU(inFocusable), NULL);
	g_return_val_if_fail(!inSelection || GTK_IS_WIDGET(inSelection), NULL);
	g_return_val_if_fail(inDirection>=0 && inDirection<=XFDASHBOARD_SELECTION_TARGET_NEXT, NULL);

	self=XFDASHBOARD_POPUP_MENU(inFocusable);
	priv=self->priv;
	selection=inSelection;
	newSelection=NULL;

	/* If there is nothing selected, select first actor and return */
	if(!inSelection)
	{
		selection=gtk_widget_get_first_child(GTK_WIDGET(priv->itemsContainer));

		valueName=xfdashboard_get_enum_value_name(XFDASHBOARD_TYPE_SELECTION_TARGET, inDirection);
		XFDASHBOARD_DEBUG(self, ACTOR,
							"No selection at %s, so select first child %s for direction %s",
							G_OBJECT_TYPE_NAME(self),
							selection ? G_OBJECT_TYPE_NAME(selection) : "<nil>",
							valueName);
		g_free(valueName);

		return(selection);
	}

	/* Check that selection is a child of this actor otherwise return NULL */
	if(!xfdashboard_actor_contains_child(XFDASHBOARD_ACTOR(self), inSelection))
	{
		GtkWidget						*parent;

		parent=gtk_widget_get_parent(inSelection);
		g_warning("Cannot lookup selection target at %s because %s is a child of %s",
					G_OBJECT_TYPE_NAME(self),
					G_OBJECT_TYPE_NAME(inSelection),
					parent ? G_OBJECT_TYPE_NAME(parent) : "<nil>");

		return(NULL);
	}

	/* Find target selection */
	switch(inDirection)
	{
		case XFDASHBOARD_SELECTION_TARGET_LEFT:
		case XFDASHBOARD_SELECTION_TARGET_RIGHT:
			/* Do nothing as there is nothing to select left or right */
			break;

		case XFDASHBOARD_SELECTION_TARGET_UP:
			newSelection=gtk_widget_get_prev_sibling(inSelection);
			break;

		case XFDASHBOARD_SELECTION_TARGET_DOWN:
			newSelection=gtk_widget_get_next_sibling(inSelection);
			break;

		case XFDASHBOARD_SELECTION_TARGET_FIRST:
		case XFDASHBOARD_SELECTION_TARGET_PAGE_UP:
			newSelection=gtk_widget_get_first_child(GTK_WIDGET(priv->itemsContainer));
			break;

		case XFDASHBOARD_SELECTION_TARGET_LAST:
		case XFDASHBOARD_SELECTION_TARGET_PAGE_DOWN:
			newSelection=gtk_widget_get_last_child(GTK_WIDGET(priv->itemsContainer));
			break;

		case XFDASHBOARD_SELECTION_TARGET_NEXT:
			newSelection=gtk_widget_get_next_sibling(inSelection);
			if(!newSelection) newSelection=gtk_widget_get_prev_sibling(inSelection);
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

	/* If new selection could be found override current selection with it */
	if(newSelection) selection=newSelection;

	/* Return new selection found */
	XFDASHBOARD_DEBUG(self, ACTOR,
						"Selecting %s at %s for current selection %s in direction %u",
						selection ? G_OBJECT_TYPE_NAME(selection) : "<nil>",
						G_OBJECT_TYPE_NAME(self),
						inSelection ? G_OBJECT_TYPE_NAME(inSelection) : "<nil>",
						inDirection);

	return(selection);
}

/* Activate selection */
static gboolean _xfdashboard_popup_menu_focusable_activate_selection(XfdashboardFocusable *inFocusable,
																		GtkWidget *inSelection)
{
	XfdashboardPopupMenu				*self;
	XfdashboardPopupMenuItem			*menuItem;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_POPUP_MENU(inFocusable), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM(inSelection), FALSE);
	g_return_val_if_fail(GTK_IS_WIDGET(inSelection), FALSE);

	self=XFDASHBOARD_POPUP_MENU(inFocusable);
	menuItem=XFDASHBOARD_POPUP_MENU_ITEM(inSelection);

	/* Check that selection is a child of this actor */
	if(!xfdashboard_actor_contains_child(XFDASHBOARD_ACTOR(self), GTK_WIDGET(inSelection)))
	{
		GtkWidget						*parent;

		parent=gtk_widget_get_parent(GTK_WIDGET(inSelection));
		g_warning("%s is a child of %s and cannot be activated at %s",
					G_OBJECT_TYPE_NAME(inSelection),
					parent ? G_OBJECT_TYPE_NAME(parent) : "<nil>",
					G_OBJECT_TYPE_NAME(self));

		return(FALSE);
	}

	/* Activate selection */
	xfdashboard_popup_menu_item_activate(menuItem);

	/* If we get here activation of menu item was successful */
	return(TRUE);
}

/* Interface initialization
 * Set up default functions
 */
void _xfdashboard_popup_menu_focusable_iface_init(XfdashboardFocusableInterface *iface)
{
	iface->can_focus=_xfdashboard_popup_menu_focusable_can_focus;
	iface->unset_focus=_xfdashboard_popup_menu_focusable_unset_focus;

	iface->supports_selection=_xfdashboard_popup_menu_focusable_supports_selection;
	iface->get_selection=_xfdashboard_popup_menu_focusable_get_selection;
	iface->set_selection=_xfdashboard_popup_menu_focusable_set_selection;
	iface->find_selection=_xfdashboard_popup_menu_focusable_find_selection;
	iface->activate_selection=_xfdashboard_popup_menu_focusable_activate_selection;
}


/* IMPLEMENTATION: Interface XfdashboardStylable */

static void _xfdashboard_popup_menu_stylable_get_stylable_properties(XfdashboardStylable *inStylable, GHashTable *ioStylableProperties)
{
	XfdashboardStylableInterface		*instanceIface;
	XfdashboardStylableInterface		*parentIface;

	/* Chain up to parent class interface method */
	instanceIface=XFDASHBOARD_STYLABLE_GET_IFACE(inStylable);
	parentIface=g_type_interface_peek_parent(instanceIface);

	parentIface->get_stylable_properties(inStylable, ioStylableProperties);
}

static const gchar* _xfdashboard_popup_menu_stylable_get_name(XfdashboardStylable *inStylable)
{
	XfdashboardStylableInterface		*instanceIface;
	XfdashboardStylableInterface		*parentIface;

	/* Chain up to parent class interface method */
	instanceIface=XFDASHBOARD_STYLABLE_GET_IFACE(inStylable);
	parentIface=g_type_interface_peek_parent(instanceIface);

	return(parentIface->get_name(inStylable));
}

static XfdashboardStylable* _xfdashboard_popup_menu_stylable_get_parent(XfdashboardStylable *inStylable)
{
	XfdashboardPopupMenu				*self;
	XfdashboardPopupMenuPrivate			*priv;
	XfdashboardStylableInterface		*instanceIface;
	XfdashboardStylableInterface		*parentIface;
	XfdashboardStylable					*source;

	self=XFDASHBOARD_POPUP_MENU(inStylable);
	priv=self->priv;

	/* Get parent class interface method */
	instanceIface=XFDASHBOARD_STYLABLE_GET_IFACE(self);
	parentIface=g_type_interface_peek_parent(instanceIface);

	/* If a source is set, return the source as parent. If no source is set,
	 * chain up to parent class interface method.
	 */
	if(priv->source) source=XFDASHBOARD_STYLABLE(priv->source);
		else source=parentIface->get_parent(inStylable);

	return(source);
}

static const gchar* _xfdashboard_popup_menu_stylable_get_classes(XfdashboardStylable *inStylable)
{
	XfdashboardStylableInterface		*instanceIface;
	XfdashboardStylableInterface		*parentIface;

	/* Chain up to parent class interface method */
	instanceIface=XFDASHBOARD_STYLABLE_GET_IFACE(inStylable);
	parentIface=g_type_interface_peek_parent(instanceIface);

	return(parentIface->get_classes(inStylable));
}

static void _xfdashboard_popup_menu_stylable_set_classes(XfdashboardStylable *inStylable, const gchar *inClasses)
{
	XfdashboardStylableInterface		*instanceIface;
	XfdashboardStylableInterface		*parentIface;

	/* Chain up to parent class interface method */
	instanceIface=XFDASHBOARD_STYLABLE_GET_IFACE(inStylable);
	parentIface=g_type_interface_peek_parent(instanceIface);

	parentIface->set_classes(inStylable, inClasses);
}

static const gchar* _xfdashboard_popup_menu_stylable_get_pseudo_classes(XfdashboardStylable *inStylable)
{
	XfdashboardStylableInterface		*instanceIface;
	XfdashboardStylableInterface		*parentIface;

	/* Chain up to parent class interface method */
	instanceIface=XFDASHBOARD_STYLABLE_GET_IFACE(inStylable);
	parentIface=g_type_interface_peek_parent(instanceIface);

	return(parentIface->get_pseudo_classes(inStylable));
}

static void _xfdashboard_popup_menu_stylable_set_pseudo_classes(XfdashboardStylable *inStylable, const gchar *inPseudoClasses)
{
	XfdashboardStylableInterface		*instanceIface;
	XfdashboardStylableInterface		*parentIface;

	/* Chain up to parent class interface method */
	instanceIface=XFDASHBOARD_STYLABLE_GET_IFACE(inStylable);
	parentIface=g_type_interface_peek_parent(instanceIface);

	parentIface->set_pseudo_classes(inStylable, inPseudoClasses);
}

static void _xfdashboard_popup_menu_stylable_invalidate(XfdashboardStylable *inStylable)
{
	XfdashboardStylableInterface		*instanceIface;
	XfdashboardStylableInterface		*parentIface;

	/* Chain up to parent class interface method */
	instanceIface=XFDASHBOARD_STYLABLE_GET_IFACE(inStylable);
	parentIface=g_type_interface_peek_parent(instanceIface);

	parentIface->invalidate(inStylable);
}

/* Interface initialization
 * Set up default functions
 */
void _xfdashboard_popup_menu_stylable_iface_init(XfdashboardStylableInterface *iface)
{
	iface->get_stylable_properties=_xfdashboard_popup_menu_stylable_get_stylable_properties;

	iface->get_name=_xfdashboard_popup_menu_stylable_get_name;

	iface->get_parent=_xfdashboard_popup_menu_stylable_get_parent;

	iface->get_classes=_xfdashboard_popup_menu_stylable_get_classes;
	iface->set_classes=_xfdashboard_popup_menu_stylable_set_classes;

	iface->get_pseudo_classes=_xfdashboard_popup_menu_stylable_get_pseudo_classes;
	iface->set_pseudo_classes=_xfdashboard_popup_menu_stylable_set_pseudo_classes;

	iface->invalidate=_xfdashboard_popup_menu_stylable_invalidate;
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_popup_menu_dispose(GObject *inObject)
{
	XfdashboardPopupMenu			*self=XFDASHBOARD_POPUP_MENU(inObject);
	XfdashboardPopupMenuPrivate		*priv=self->priv;

	/* Cancel this pop-up menu if it is still active */
	xfdashboard_popup_menu_done(self);

	/* Release our allocated variables */
	if(priv->suspendSignalID)
	{
		g_signal_handler_disconnect(xfdashboard_core_get_default(), priv->suspendSignalID);
		priv->suspendSignalID=0;
	}

	if(priv->source)
	{
		/* Disconnect signal handler */
		if(priv->sourceDestroySignalID)
		{
			g_signal_handler_disconnect(priv->source, priv->sourceDestroySignalID);
			priv->sourceDestroySignalID=0;
		}

		/* Release source */
		g_object_remove_weak_pointer(G_OBJECT(priv->source), (gpointer*)&priv->source);
		priv->source=NULL;
	}

	if(priv->selectionController)
	{
		g_object_unref(priv->selectionController);
		priv->selectionController=NULL;
	}

	if(priv->oldFocusable)
	{
		g_object_remove_weak_pointer(G_OBJECT(priv->oldFocusable), &priv->oldFocusable);
		priv->oldFocusable=NULL;
	}

	if(priv->itemsContainer)
	{
		g_signal_handlers_disconnect_by_func(priv->itemsContainer, G_CALLBACK(_xfdashboard_popup_menu_child_added), self);
		g_signal_handlers_disconnect_by_func(priv->itemsContainer, G_CALLBACK(_xfdashboard_popup_menu_child_removed), self);

		gtk_widget_unparent(priv->itemsContainer);
		priv->itemsContainer=NULL;
	}

	if(priv->focusManager)
	{
		xfdashboard_focus_manager_unregister(priv->focusManager, XFDASHBOARD_FOCUSABLE(self));
		priv->focusManager=NULL;
	}

	if(priv->windowTracker)
	{
		g_object_unref(priv->windowTracker);
		priv->windowTracker=NULL;
	}

	if(priv->stage)
	{
		if(priv->capturedEventSignalID)
		{
			g_signal_handler_disconnect(priv->stage, priv->capturedEventSignalID);
			priv->capturedEventSignalID=0;
		}

		priv->stage=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_popup_menu_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_popup_menu_set_property(GObject *inObject,
													guint inPropID,
													const GValue *inValue,
													GParamSpec *inSpec)
{
	XfdashboardPopupMenu			*self=XFDASHBOARD_POPUP_MENU(inObject);

	switch(inPropID)
	{
		case PROP_SOURCE:
			_xfdashboard_popup_menu_set_source(self, GTK_WIDGET(g_value_get_object(inValue)));
			break;

		case PROP_SHOW_TITLE:
			xfdashboard_popup_menu_set_show_title(self, g_value_get_boolean(inValue));
			break;

		case PROP_TITLE:
			xfdashboard_popup_menu_set_title(self, g_value_get_string(inValue));
			break;

		case PROP_TITLE_ICON:
			xfdashboard_popup_menu_set_title_icon(self, xfdashboard_value_get_image_info(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_popup_menu_get_property(GObject *inObject,
													guint inPropID,
													GValue *outValue,
													GParamSpec *inSpec)
{
	XfdashboardPopupMenu			*self=XFDASHBOARD_POPUP_MENU(inObject);
	XfdashboardPopupMenuPrivate		*priv=self->priv;

	switch(inPropID)
	{
		case PROP_SOURCE:
			g_value_set_object(outValue, priv->source);
			break;

		case PROP_SHOW_TITLE:
			g_value_set_boolean(outValue, priv->titleVisible);
			break;

		case PROP_TITLE:
			g_value_set_string(outValue, self->priv->titleText);
			break;

		case PROP_TITLE_ICON:
			xfdashboard_value_set_image_info(outValue, self->priv->titleIcon);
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
static void xfdashboard_popup_menu_class_init(XfdashboardPopupMenuClass *klass)
{
	GObjectClass				*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	gobjectClass->dispose=_xfdashboard_popup_menu_dispose;
	gobjectClass->set_property=_xfdashboard_popup_menu_set_property;
	gobjectClass->get_property=_xfdashboard_popup_menu_get_property;

	/* Define properties */
	/**
	 * XfdashboardPopupMenu:source:
	 *
	 * The #GtkWidget on which this pop-up menu depends on. If this actor is
	 * destroyed then this pop-up menu is cancelled when active. 
	 */
	XfdashboardPopupMenuProperties[PROP_SOURCE]=
		g_param_spec_object("source",
							"Source",
							"The object on which this pop-up menu depends on",
							GTK_TYPE_WIDGET,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardPopupMenu:show-title:
	 *
	 * A flag indicating if the title of this pop-up menu should be shown.
	 */
	XfdashboardPopupMenuProperties[PROP_SHOW_TITLE]=
		g_param_spec_boolean("show-title",
								"Show title",
								"Flag indicating if the title of this pop-up menu should be shown",
								FALSE,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardPopupMenu:title:
	 *
	 * A string containing the title of this pop-up menu.
	 */
	XfdashboardPopupMenuProperties[PROP_TITLE]=
		g_param_spec_string("title",
							"Title",
							"Title of pop-up menu",
							N_(""),
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardPopupMenu:title-icon:
	 *
	 * The image info used to load and to display as icon in title of pop-up
	 * menu.
	 */
	XfdashboardPopupMenuProperties[PROP_TITLE_ICON]=
		xfdashboard_param_spec_image_info("title-icon",
											"Title icon",
											"The icon used in title",
											G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardPopupMenuProperties);

	/* Define stylable properties */
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardPopupMenuProperties[PROP_SHOW_TITLE]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardPopupMenuProperties[PROP_TITLE]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardPopupMenuProperties[PROP_TITLE_ICON]);

	/* Define signals */
	/**
	 * XfdashboardPopupMenu::activated:
	 * @self: The pop-up menu which was activated
	 *
	 * The ::activated signal is emitted when the pop-up menu is shown and the
	 * user can perform an action by selecting an item.
	 */
	XfdashboardPopupMenuSignals[SIGNAL_ACTIVATED]=
		g_signal_new("activated",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardPopupMenuClass, activated),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);

	/**
	 * XfdashboardPopupMenu::done:
	 * @self: The pop-up menu which was ended
	 *
	 * The ::done signal is emitted when the pop-up menu is hidden. This signal
	 * is emitted regardless if the user has chosen an item and performed the
	 * associated action or not.
	 *
	 * Note: This signal does not indicate if a selection was made or not.
	 */
	XfdashboardPopupMenuSignals[SIGNAL_DONE]=
		g_signal_new("done",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardPopupMenuClass, done),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_popup_menu_init(XfdashboardPopupMenu *self)
{
	XfdashboardPopupMenuPrivate		*priv;
	XfdashboardLayoutManager		*layout;

	priv=self->priv=xfdashboard_popup_menu_get_instance_private(self);

	/* Set up default values */
	priv->isActive=FALSE;
	priv->source=NULL;
	priv->titleVisible=FALSE;
	priv->titleText=NULL;
	priv->titleIcon=NULL;
	priv->title=NULL;
	priv->itemsContainer=NULL;
	priv->windowTracker=xfdashboard_core_get_window_tracker();
	priv->focusManager=xfdashboard_core_get_focus_manager();
	priv->selectionController=xfdashboard_selection_controller_new(XFDASHBOARD_FOCUSABLE(self));
	priv->oldFocusable=NULL;
	priv->stage=NULL;
	priv->capturedEventSignalID=0;
	priv->sourceDestroySignalID=0;
	priv->suspendSignalID=0;

	/* Set up this actor */
	gtk_widget_set_sensitive(GTK_WIDGET(self), TRUE);
	xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(self), "popup-menu");

	layout=xfdashboard_box_layout_new();
	xfdashboard_box_layout_set_orientation(XFDASHBOARD_BOX_LAYOUT(layout), GTK_ORIENTATION_VERTICAL);
	xfdashboard_actor_set_layout_manager(XFDASHBOARD_ACTOR(self), layout);

	/* Set up title actor */
	priv->title=xfdashboard_label_new();
	xfdashboard_label_set_style(XFDASHBOARD_LABEL(priv->title), XFDASHBOARD_LABEL_STYLE_TEXT);
	xfdashboard_label_set_text(XFDASHBOARD_LABEL(priv->title), NULL);
	gtk_widget_set_visible(priv->title, FALSE);
	xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(priv->title), "popup-menu-title");
	xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), priv->title);

	/* Set up items container which will hold all menu items */
	layout=xfdashboard_box_layout_new();
	xfdashboard_box_layout_set_orientation(XFDASHBOARD_BOX_LAYOUT(layout), GTK_ORIENTATION_VERTICAL);

	priv->itemsContainer=xfdashboard_actor_new();
	gtk_widget_set_hexpand(priv->itemsContainer, TRUE);
	gtk_widget_set_vexpand(priv->itemsContainer, TRUE);
	xfdashboard_actor_set_layout_manager(XFDASHBOARD_ACTOR(priv->itemsContainer), layout);
	xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(priv->itemsContainer), "popup-menu-items");
	xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), priv->itemsContainer);

	g_signal_connect_swapped(priv->itemsContainer,
								"child-added",
								G_CALLBACK(_xfdashboard_popup_menu_child_added),
								self);
	g_signal_connect_swapped(priv->itemsContainer,
								"child-removed",
								G_CALLBACK(_xfdashboard_popup_menu_child_removed),
								self);

	/* Register this actor at focus manager but ensure that this actor is
	 * not focusable initially */
	xfdashboard_focus_manager_register(priv->focusManager, XFDASHBOARD_FOCUSABLE(self));

	/* Connect signal to get notified when application suspends to cancel pop-up menu */
	priv->suspendSignalID=g_signal_connect_swapped(xfdashboard_core_get_default(),
													"notify::is-suspended",
													G_CALLBACK(_xfdashboard_popup_menu_on_application_suspended_changed),
													self);
}

/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_popup_menu_new:
 * @inSource: A #GtkWidget which this pop-up menu should depend on
 *
 * Creates a new #XfdashboardPopupMenu actor which depends on actor @inSource.
 * When the actor @inSource is destroyed and the pop-up menu is active then it
 * will be cancelled automatically.
 *
 * Return value: The newly created #XfdashboardPopupMenu
 */
GtkWidget* xfdashboard_popup_menu_new(GtkWidget *inSource)
{
	g_return_val_if_fail(!inSource || GTK_IS_WIDGET(inSource), NULL);

	return(g_object_new(XFDASHBOARD_TYPE_POPUP_MENU,
						"source", inSource,
						NULL));
}

/**
 * xfdashboard_popup_menu_get_source:
 * @self: A #XfdashboardPopupMenu
 *
 * Retrieves the source actor which the pop-up menu at @self depends on.
 *
 * Return value: (transfer none): Returns #GtkWidget which the pop-up menu
 *   depends on or %NULL if no source actor is set.
 */
GtkWidget* xfdashboard_popup_menu_get_source(XfdashboardPopupMenu *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_POPUP_MENU(self), NULL);

	return(self->priv->source);
}

/**
 * xfdashboard_popup_menu_set_source:
 * @self: A #XfdashboardPopupMenu
 * @inSource: A #GtkWidget
 *
 * Set the source actor which the pop-up menu at @self depends on to the widget
 * at @inSource. The source must implement the #XfdashboardStylable interface.
 */
void xfdashboard_popup_menu_set_source(XfdashboardPopupMenu *self, GtkWidget *inSource)
{
	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU(self));
	g_return_if_fail(!inSource || XFDASHBOARD_IS_STYLABLE(inSource));
	g_return_if_fail(!inSource || GTK_IS_WIDGET(inSource));

	_xfdashboard_popup_menu_set_source(self, inSource);
}

/**
 * xfdashboard_popup_menu_get_show_title:
 * @self: A #XfdashboardPopupMenu
 *
 * Retrieves the state if the title of pop-up menu at @self should be shown.
 *
 * Return value: Returns %TRUE if title of pop-up menu should be shown and
 *   %FALSE if not.
 */
gboolean xfdashboard_popup_menu_get_show_title(XfdashboardPopupMenu *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_POPUP_MENU(self), FALSE);

	return(self->priv->titleVisible);
}

/**
 * xfdashboard_popup_menu_set_show_title:
 * @self: A #XfdashboardPopupMenu
 * @inShowTitle: Flag indicating if the title of pop-up menu should be shown.
 *
 * If @inShowTitle is %TRUE then the title of the pop-up menu at @self will be
 * shown. If @inShowTitle is %FALSE, it will be hidden.
 */
void xfdashboard_popup_menu_set_show_title(XfdashboardPopupMenu *self, gboolean inShowTitle)
{
	XfdashboardPopupMenuPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU(self));

	priv=self->priv;

	/* Set value if changed */
	if(priv->titleVisible!=inShowTitle)
	{
		/* Set value */
		priv->titleVisible=inShowTitle;

		/* Update title actors */
		_xfdashboard_popup_menu_update_title_actors(self);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardPopupMenuProperties[PROP_SHOW_TITLE]);
	}
}

/**
 * xfdashboard_popup_menu_get_title:
 * @self: A #XfdashboardPopupMenu
 *
 * Retrieves the title of pop-up menu.
 *
 * Return value: Returns string with title of pop-up menu.
 */
const gchar* xfdashboard_popup_menu_get_title(XfdashboardPopupMenu *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_POPUP_MENU(self), NULL);

	return(self->priv->titleText);
}

/**
 * xfdashboard_popup_menu_set_title:
 * @self: A #XfdashboardPopupMenu
 * @inTitle: The title to set
 *
 * Sets @inTitle as title of pop-up menu at @self. The title can contain markup
 * text.
 */
void xfdashboard_popup_menu_set_title(XfdashboardPopupMenu *self, const gchar *inTitle)
{
	XfdashboardPopupMenuPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU(self));
	g_return_if_fail(inTitle);

	priv=self->priv;

	/* Set value if changed */
	if(g_strcmp0(priv->titleText, inTitle)!=0)
	{
		/* Set value */
		if(priv->titleText)
		{
			g_free(priv->titleText);
			priv->titleText=NULL;
		}

		if(inTitle)
		{
			priv->titleText=g_strdup(inTitle);
		}

		/* Update title actors */
		_xfdashboard_popup_menu_update_title_actors(self);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardPopupMenuProperties[PROP_TITLE]);
	}
}

/**
 * xfdashboard_popup_menu_get_title_icon:
 * @self: A #XfdashboardPopupMenu
 *
 * Gets image info for icon at title of @self.
 *
 * Returns: The image info of type #XfdashboardImageInfo
 */
XfdashboardImageInfo* xfdashboard_popup_menu_get_title_icon(XfdashboardPopupMenu *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_POPUP_MENU(self), NULL);

	return(self->priv->titleIcon);
}

/**
 * xfdashboard_popup_menu_set_title_icon:
 * @self: A #XfdashboardPopupMenu
 * @inImageInfo: A #XfdashboardImageInfo for icon
 *
 * Sets the icon in title of @self to image info at @inImageInfo.
 *
 * If @inImageInfo is %NULL, the icon will be cleared and no icon will be
 * displayed.
 */
void xfdashboard_popup_menu_set_title_icon(XfdashboardPopupMenu *self, XfdashboardImageInfo *inImageInfo)
{
	XfdashboardPopupMenuPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU(self));

	priv=self->priv;

	/* Set value if changed */
	if(!xfdashboard_image_info_equal(priv->titleIcon, inImageInfo))
	{
		/* Set value */
		if(priv->titleIcon)
		{
			xfdashboard_image_info_unref(priv->titleIcon);
			priv->titleIcon=NULL;
		}

		if(inImageInfo)
		{
			priv->titleIcon=xfdashboard_image_info_ref(inImageInfo);
		}

		/* Update title actors */
		_xfdashboard_popup_menu_update_title_actors(self);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardPopupMenuProperties[PROP_TITLE_ICON]);
	}
}

/**
 * xfdashboard_popup_menu_add_item:
 * @self: A #XfdashboardPopupMenu
 * @inMenuItem: A #XfdashboardPopupMenuItem to add to pop-up menu
 *
 * Adds the menu item @inMenuItem to end of pop-up menu.
 */
void xfdashboard_popup_menu_add_item(XfdashboardPopupMenu *self, XfdashboardPopupMenuItem *inMenuItem)
{
	XfdashboardPopupMenuPrivate		*priv;
	GtkWidget						*parent;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU(self));
	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM(inMenuItem));
	g_return_if_fail(GTK_IS_WIDGET(inMenuItem));

	priv=self->priv;

	/* If menu item has a parent, we cannot add it */
	parent=gtk_widget_get_parent(GTK_WIDGET(inMenuItem));
	if(parent)
	{
		g_warning("Cannot add menu item %s to pop-up menu %s as it is a child of %s already",
					G_OBJECT_TYPE_NAME(inMenuItem),
					G_OBJECT_TYPE_NAME(self),
					G_OBJECT_TYPE_NAME(parent));
		return;
	}

	/* Add child to end of list of children */
	xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(priv->itemsContainer), GTK_WIDGET(inMenuItem));
}

/**
 * xfdashboard_popup_menu_insert_item_after:
 * @self: A #XfdashboardPopupMenu
 * @inMenuItem: A #XfdashboardPopupMenuItem to add to pop-up menu
 * @inPreviousItem: (nullable): The menu item to insert the new menu item after
 *
 * Inserts the menu item @inMenuItem into the list of menu items at @self.
 *
 * It will be placed after @inPreviousItem or at the beginning if
 * @inPreviousItem is %NULL.
 */
void xfdashboard_popup_menu_insert_item_after(XfdashboardPopupMenu *self,
												XfdashboardPopupMenuItem *inMenuItem,
												XfdashboardPopupMenuItem *inPreviousItem)
{
	XfdashboardPopupMenuPrivate		*priv;
	GtkWidget						*parent;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU(self));
	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM(inMenuItem));
	g_return_if_fail(GTK_IS_WIDGET(inMenuItem));
	g_return_if_fail(inPreviousItem==NULL || XFDASHBOARD_IS_POPUP_MENU_ITEM(inPreviousItem));
	g_return_if_fail(inPreviousItem==NULL || GTK_IS_WIDGET(inPreviousItem));

	priv=self->priv;

	/* If menu item has a parent, we cannot add it */
	parent=gtk_widget_get_parent(GTK_WIDGET(inMenuItem));
	if(parent)
	{
		g_warning("Cannot add menu item %s to pop-up menu %s as it is a child of %s already",
					G_OBJECT_TYPE_NAME(inMenuItem),
					G_OBJECT_TYPE_NAME(self),
					G_OBJECT_TYPE_NAME(parent));
		return;
	}

	/* Insert child after sibling */
	xfdashboard_actor_insert_child_after(XFDASHBOARD_ACTOR(priv->itemsContainer), GTK_WIDGET(inMenuItem), GTK_WIDGET(inPreviousItem));
}

/**
 * xfdashboard_popup_menu_insert_item_before:
 * @self: A #XfdashboardPopupMenu
 * @inMenuItem: A #XfdashboardPopupMenuItem to add to pop-up menu
 * @inNextItem: (nullable): The menu item to insert the new menu item before
 *
 * Inserts the menu item @inMenuItem into the list of menu items at @self.
 *
 * It will be placed before @inNextItem or at the end if @inNextItem is %NULL.
 */
void xfdashboard_popup_menu_insert_item_before(XfdashboardPopupMenu *self,
												 XfdashboardPopupMenuItem *inMenuItem,
												 XfdashboardPopupMenuItem *inNextItem)
{
	XfdashboardPopupMenuPrivate		*priv;
	GtkWidget						*parent;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU(self));
	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM(inMenuItem));
	g_return_if_fail(GTK_IS_WIDGET(inMenuItem));
	g_return_if_fail(inNextItem==NULL || XFDASHBOARD_IS_POPUP_MENU_ITEM(inNextItem));
	g_return_if_fail(inNextItem==NULL || GTK_IS_WIDGET(inNextItem));

	priv=self->priv;

	/* If menu item has a parent, we cannot add it */
	parent=gtk_widget_get_parent(GTK_WIDGET(inMenuItem));
	if(parent)
	{
		g_warning("Cannot add menu item %s to pop-up menu %s as it is a child of %s already",
					G_OBJECT_TYPE_NAME(inMenuItem),
					G_OBJECT_TYPE_NAME(self),
					G_OBJECT_TYPE_NAME(parent));
		return;
	}

	/* Insert child before sibling */
	xfdashboard_actor_insert_child_before(XFDASHBOARD_ACTOR(priv->itemsContainer), GTK_WIDGET(inMenuItem), GTK_WIDGET(inNextItem));
}

/**
 * xfdashboard_popup_menu_insert_item_at_index:
 * @self: A #XfdashboardPopupMenu
 * @inMenuItem: A #XfdashboardPopupMenuItem to add to pop-up menu
 * @inIndex: The position to insert menu item at
 *
 * Inserts the menu item @inMenuItem into the list of menu items at @self, using
 * the given postition at @inIndex. If @inIndex is greater than the number of
 * menu items in @self, or is less than 0, then the menu item at @inMenuItem is
 * added at the end.
 */
void xfdashboard_popup_menu_insert_item_at_index(XfdashboardPopupMenu *self,
												 XfdashboardPopupMenuItem *inMenuItem,
												 gint inIndex)
{
	XfdashboardPopupMenuPrivate		*priv;
	GtkWidget						*sibling;
	GtkWidget						*parent;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU(self));
	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM(inMenuItem));
	g_return_if_fail(GTK_IS_WIDGET(inMenuItem));

	priv=self->priv;
	sibling=NULL;

	/* If menu item has a parent, we cannot add it */
	parent=gtk_widget_get_parent(GTK_WIDGET(inMenuItem));
	if(parent)
	{
		g_warning("Cannot add menu item %s to pop-up menu %s as it is a child of %s already",
					G_OBJECT_TYPE_NAME(inMenuItem),
					G_OBJECT_TYPE_NAME(self),
					G_OBJECT_TYPE_NAME(parent));
		return;
	}


	/* Find the child widget to insert the provided child before */
	if(inIndex>=0)
	{
		sibling=gtk_widget_get_first_child(GTK_WIDGET(priv->itemsContainer));
		while(sibling && inIndex>0)
		{
			/* While index is still more than zero, get next child */
			sibling=gtk_widget_get_next_sibling(sibling);

			/* Decreate index */
			inIndex--;
		}
	}

	/* Add provided child before the child widget found. If index was to high,
	 * then it will be NULL and the provided child will be added to end of list
	 * of children.
	 */
	xfdashboard_actor_insert_child_before(XFDASHBOARD_ACTOR(priv->itemsContainer), GTK_WIDGET(inMenuItem), sibling);
}

/**
 * xfdashboard_popup_menu_remove_item:
 * @self: A #XfdashboardPopupMenu
 * @inMenuItem: A #XfdashboardPopupMenuItem to remove from pop-up menu
 *
 * Removes the menu item @inMenuItem from pop-up menu at @self.
 */
void xfdashboard_popup_menu_remove_item(XfdashboardPopupMenu *self, XfdashboardPopupMenuItem *inMenuItem)
{
	XfdashboardPopupMenuPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU(self));
	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU_ITEM(inMenuItem));
	g_return_if_fail(GTK_IS_WIDGET(inMenuItem));

	priv=self->priv;

	/* Remove menu item */
	xfdashboard_actor_remove_child(XFDASHBOARD_ACTOR(priv->itemsContainer), GTK_WIDGET(inMenuItem));
}

/**
 * xfdashboard_popup_menu_remove_all_items:
 * @self: A #XfdashboardActor
 *
 * Removes all menu items from pop-up menu at @self.
 */
void xfdashboard_popup_menu_remove_all_items(XfdashboardPopupMenu *self)
{
	XfdashboardPopupMenuPrivate		*priv;
	GtkWidget						*child;
	GtkWidget						*next;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU(self));

	priv=self->priv;

	/* Iterate through list of widgets backwards and remove each menu item
	 * found.
	 */
	child=gtk_widget_get_last_child(GTK_WIDGET(priv->itemsContainer));
	while(child)
	{
		/* Get next widget to check before removing any possible menu item */
		next=gtk_widget_get_prev_sibling(child);

		/* If widget is a menu item, remove it */
		if(XFDASHBOARD_IS_POPUP_MENU_ITEM(child))
		{
			xfdashboard_actor_remove_child(XFDASHBOARD_ACTOR(self), child);
		}

		/* Continue iterator with remembered next widget */
		child=next;
	}
}

/**
 * xfdashboard_popup_menu_activate:
 * @self: A #XfdashboardPopupMenu
 *
 * Displays the pop-up menu at @self and makes it available for selection.
 *
 * The position of pop-up menu within the stage can be set at @inX and @inY.
 * Both coordinates must be greater than or equal to zero.
 *
 * This actor will gain the focus automatically and will select the first menu
 * item.
 */
void xfdashboard_popup_menu_activate(XfdashboardPopupMenu *self,
										gint inX,
										gint inY)
{
	XfdashboardPopupMenuPrivate			*priv;
	XfdashboardWindowTrackerMonitor		*monitor;
	gint								monitorX, monitorY, monitorWidth, monitorHeight;
	gint								popupX, popupY, popupWidth, popupHeight;
	GtkRequisition						popupSize;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU(self));
	g_return_if_fail(inX>=0 && inY>=0);

	priv=self->priv;

	/* If this actor is already active, then do nothing */
	if(priv->isActive) return;

	/* Move popup menu next to pointer similar to tooltips but keep it on
	 * current monitor.
	 */
	monitor=xfdashboard_window_tracker_get_monitor_by_position(priv->windowTracker, inX, inY);
	if(!monitor)
	{
		/* Show error message */
		g_critical("Could not find monitor at pop-up position %d,%d",
					inX,
					inY);

		return;
	}

	xfdashboard_window_tracker_monitor_get_geometry(monitor, &monitorX, &monitorY, &monitorWidth, &monitorHeight);
	XFDASHBOARD_DEBUG(self, ACTOR,
						"Pop-up menu is on monitor %d with position at %d,%d and size of %dx%d",
						xfdashboard_window_tracker_monitor_get_number(monitor),
						monitorX, monitorY,
						monitorWidth, monitorHeight);

	gtk_widget_get_preferred_size(GTK_WIDGET(self), NULL, &popupSize);
	popupWidth=popupSize.width;
	popupHeight=popupSize.height;

	popupX=MAX(inX, monitorX);
	if((popupX+popupWidth)>=(monitorX+monitorWidth)) popupX=(monitorX+monitorWidth)-popupWidth;

	popupY=MAX(inY, monitorY);
	if((popupY+popupHeight)>=(monitorY+monitorHeight)) popupY=(monitorY+monitorHeight)-popupHeight;

	xfdashboard_actor_set_fixed_x(XFDASHBOARD_ACTOR(self), popupX);
	xfdashboard_actor_set_fixed_y(XFDASHBOARD_ACTOR(self), popupY);
	xfdashboard_actor_set_request_mode(XFDASHBOARD_ACTOR(self), GTK_SIZE_REQUEST_HEIGHT_FOR_WIDTH);

	/* Add pop-up menu to stage */
	priv->stage=xfdashboard_core_get_stage();
	xfdashboard_actor_insert_child_before(XFDASHBOARD_ACTOR(priv->stage), GTK_WIDGET(self), NULL);

	/* Now start capturing event in "capture" phase to stop propagating event to
	 * other actors except this one while popup menu is active.
	 */
	priv->capturedEventSignalID=
		g_signal_connect_swapped(priv->stage,
									"raw-event",
									G_CALLBACK(_xfdashboard_popup_menu_on_captured_raw_event),
									self);

	/* Show popup menu */
	gtk_widget_set_visible(GTK_WIDGET(self), TRUE);
	xfdashboard_actor_queue_resize(GTK_WIDGET(self));

	/* Set flag that this pop-up menu is now active otherwise we cannot focus
	 * this actor.
	 */
	priv->isActive=TRUE;

	/* Move focus to popup menu but remember the actor which has current focus */
	priv->oldFocusable=xfdashboard_focus_manager_get_focus(priv->focusManager);
	if(priv->oldFocusable) g_object_add_weak_pointer(G_OBJECT(priv->oldFocusable), &priv->oldFocusable);

	xfdashboard_focus_manager_set_focus(priv->focusManager, XFDASHBOARD_FOCUSABLE(self));

	/* Take an extra reference to keep this object alive */
	g_object_ref(self);

	/* Emit signal that this pop-up menu was activated */
	g_signal_emit(self, XfdashboardPopupMenuSignals[SIGNAL_ACTIVATED], 0);
}

/**
 * xfdashboard_popup_menu_done:
 * @self: A #XfdashboardPopupMenu
 *
 * Hides the pop-up menu if displayed and stops making it available for selection.
 *
 * The actor tries to refocus the actor which had the focus before this pop-up
 * menu was displayed. If that actor cannot be focused it move the focus to the
 * next focusable actor.
 */
void xfdashboard_popup_menu_done(XfdashboardPopupMenu *self)
{
	XfdashboardPopupMenuPrivate			*priv;

	g_return_if_fail(XFDASHBOARD_IS_POPUP_MENU(self));

	priv=self->priv;

	/* Do nothing if pop-up menu is not active */
	if(!priv->isActive) return;

	/* Unset flag that pop-up menu is active to prevent recursive calls on this
	 * function, e.g. if pop-up menu is cancelled because the object instance
	 * is disposed.
	 */
	priv->isActive=FALSE;

	/* Move focus to actor which had the focus previously */
	if(priv->oldFocusable)
	{
		/* Remove weak pointer from previously focused actor */
		g_object_remove_weak_pointer(G_OBJECT(priv->oldFocusable), &priv->oldFocusable);

		/* Move focus to previous focussed actor */
		xfdashboard_focus_manager_set_focus(priv->focusManager, priv->oldFocusable);

		/* Forget previous focussed actor */
		priv->oldFocusable=NULL;
	}

	/* Stop capturing events in "capture" phase as this popup menu actor will not
	 * be active anymore.
	 */
	if(priv->capturedEventSignalID)
	{
		g_signal_handler_disconnect(priv->stage, priv->capturedEventSignalID);
		priv->capturedEventSignalID=0;
	}
	priv->stage=NULL;

	/* Hide popup menu */
	gtk_widget_set_visible(GTK_WIDGET(self), FALSE);

	/* Remove popup menu from stage */
	gtk_widget_unparent(GTK_WIDGET(self));

	/* Emit signal that this pop-up menu was deactivated */
	g_signal_emit(self, XfdashboardPopupMenuSignals[SIGNAL_DONE], 0);

	/* Release the extra reference we took to keep this object alive. This may
	 * result in destruction of this actor.
	 */
	g_object_unref(self);
}
