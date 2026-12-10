/*
 * focusable: An interface which can be inherited by widgets to get managed by
 *            focus manager for keyboard navigation and selection handling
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
 * SECTION:focusable
 * @short_description: A focus and selection managing interface
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardFocusable is an interface to manage the focus and the selection
 * of a widget by #XfdashboardFocusManager.
 *
 * Each widget implementing this interface will be able to get the focus like
 * all widgets derived from #XfdashboardActor. If the focus manager wants to
 * give a widget the focus will ask this widget by calling
 * xfdashboard_focusable_can_focus() if it is ready to handle the focus. If it
 * can handle the focus, the virtual function #XfdashboardFocusable.set_focus()
 * of this widget is called. If this widget looses the focus, the virtual
 * function #XfdashboardFocusable.unset_focus() is called instead.
 *
 * All focusable widget can also manage a selection which the user can navigate
 * through with the keyboard as defined in #XfdashboardBindingsPool. The widget
 * has to implement the virtual function
 * #XfdashboardFocusable.supports_selection() and return %TRUE if it will
 * provide selections to manage or to activate. The widget has also to implement
 * all other selection related virtual function as
 * #XfdashboardFocusable.get_selection(), #XfdashboardFocusable.set_selection(),
 * #XfdashboardFocusable.find_selection() and
 * #XfdashboardFocusable.activate_selection() accordingly.
 */

#include <libxfdashboard/focusable.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/core.h>
#include <libxfdashboard/focus-manager.h>
#include <libxfdashboard/marshal.h>
#include <libxfdashboard/selection-controller.h>
#include <libxfdashboard/stylable.h>
#include <libxfdashboard/debug.h>


/* Define this interface in GObject system */
typedef struct _XfdashboardFocusablePrivate		XfdashboardFocusablePrivate;
struct _XfdashboardFocusablePrivate
{
	XfdashboardSelectionController			*selectionController;
};

G_DEFINE_INTERFACE(XfdashboardFocusable,
					xfdashboard_focusable,
					G_TYPE_OBJECT)

/* Signals */
enum
{
	/* Signals */
	SIGNAL_FOCUS_GAINED,
	SIGNAL_FOCUS_LOST,

	SIGNAL_SELECTION_CHANGED,

	/* Actions */
	ACTION_SELECTION_MOVE_LEFT,
	ACTION_SELECTION_MOVE_RIGHT,
	ACTION_SELECTION_MOVE_UP,
	ACTION_SELECTION_MOVE_DOWN,
	ACTION_SELECTION_MOVE_FIRST,
	ACTION_SELECTION_MOVE_LAST,
	ACTION_SELECTION_MOVE_PAGE_LEFT,
	ACTION_SELECTION_MOVE_PAGE_RIGHT,
	ACTION_SELECTION_MOVE_PAGE_UP,
	ACTION_SELECTION_MOVE_PAGE_DOWN,
	ACTION_SELECTION_MOVE_NEXT,
	ACTION_SELECTION_MOVE_PREVIOUS,
	ACTION_SELECTION_ACTIVATE,

	ACTION_FOCUS_MOVE_TO,

	SIGNAL_LAST
};

static guint XfdashboardFocusableSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */
#define XFDASHBOARD_FOCUSABLE_WARN_NOT_IMPLEMENTED(self, vfunc) \
	g_warning("Object of type %s does not implement required virtual function XfdashboardFocusable::%s",\
				G_OBJECT_TYPE_NAME(self), \
				vfunc);

/* Quark declarations */
#define XFDASHBOARD_FOCUSABLE_PRIVATE_QUARK		(_xfdashboard_focusable_private_ref_quark())

static GQuark _xfdashboard_focusable_private_ref_quark(void)
{
	return(g_quark_from_static_string("xfdashboard-focusable-private-quark"));
}

/* Destroy private data of view modable object */
static void _xfdashboard_focusable_destroy_private(XfdashboardFocusablePrivate *inData)
{
	/* Do nothing if no private data was passed */
	if(!inData) return;

	/* Free data in private data */
	if(inData->selectionController)
	{
		g_object_unref(inData->selectionController);
		inData->selectionController=NULL;
	}

	/* Free private data structure */
	g_free(inData);
}

/* Get private data of view modable object */
static XfdashboardFocusablePrivate* _xfdashboard_focusable_get_private(XfdashboardFocusable *self)
{
	XfdashboardFocusablePrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(self), NULL);

	/* Get private data of view modable object */
	priv=g_object_get_qdata(G_OBJECT(self), XFDASHBOARD_FOCUSABLE_PRIVATE_QUARK);

	/* Create private data if none was set at object yet */
	if(!priv)
	{
		/* Create and initialize private data structure */
		priv=g_new0(XfdashboardFocusablePrivate, 1);
		priv->selectionController=xfdashboard_selection_controller_new(self);

		/* Store created private data structute at object */
		g_object_set_qdata_full(G_OBJECT(self),
								XFDASHBOARD_FOCUSABLE_PRIVATE_QUARK,
								priv,
								(GDestroyNotify)_xfdashboard_focusable_destroy_private);
	}

	/* Return private data of stylable object */
	return(priv);
}

/* Default implementation of virtual function "can_focus" */
static gboolean _xfdashboard_focusable_real_can_focus(XfdashboardFocusable *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(self), FALSE);

	/* By default (if not overidden) this widget cannot be focused */
	XFDASHBOARD_FOCUSABLE_WARN_NOT_IMPLEMENTED(self, "can_focus");
	return(FALSE);
}

/* Default implementation of virtual function "set_focus" */
static void _xfdashboard_focusable_real_set_focus(XfdashboardFocusable *self)
{
	GtkWidget							*selection;

	g_return_if_fail(XFDASHBOARD_IS_FOCUSABLE(self));

	/* Style newly focused actor */
	if(XFDASHBOARD_IS_STYLABLE(self))
	{
		xfdashboard_stylable_add_pseudo_class(XFDASHBOARD_STYLABLE(self), "focus");
	}

	/* If actor supports selection get current selection and style it */
	if(xfdashboard_focusable_supports_selection(self))
	{
		/* Get current selection. If no selection is available then select first item. */
		selection=xfdashboard_focusable_get_selection(self);
		if(!selection)
		{
			selection=xfdashboard_focusable_find_selection(self, NULL, XFDASHBOARD_SELECTION_TARGET_FIRST);
			if(selection) xfdashboard_focusable_set_selection(self, selection);
		}

		/* Style selection if available */
		if(selection &&
			XFDASHBOARD_IS_STYLABLE(selection))
		{
			xfdashboard_stylable_add_pseudo_class(XFDASHBOARD_STYLABLE(selection), "selected");
		}

		XFDASHBOARD_DEBUG(self, ACTOR,
							"Set selection to %s for focused actor %s",
							G_OBJECT_TYPE_NAME(self),
							selection ? G_OBJECT_TYPE_NAME(selection) : "<nil>");
	}

	/* Emit signal */
	g_signal_emit(self, XfdashboardFocusableSignals[SIGNAL_FOCUS_GAINED], 0, self);
	XFDASHBOARD_DEBUG(self, ACTOR,
						"Emitted signal 'focus-gained' for focused actor %s",
						G_OBJECT_TYPE_NAME(self));
}

/* Default implementation of virtual function "unset_focus" */
static void _xfdashboard_focusable_real_unset_focus(XfdashboardFocusable *self)
{
	GtkWidget							*selection;

	g_return_if_fail(XFDASHBOARD_IS_FOCUSABLE(self));

	/* Remove style from unfocused actor */
	if(XFDASHBOARD_IS_STYLABLE(self))
	{
		xfdashboard_stylable_remove_pseudo_class(XFDASHBOARD_STYLABLE(self), "focus");
	}

	/* If actor supports selection get current selection and unstyle it */
	if(xfdashboard_focusable_supports_selection(self))
	{
		/* Get current selection */
		selection=xfdashboard_focusable_get_selection(self);

		/* Unstyle selection if available */
		if(selection &&
			XFDASHBOARD_IS_STYLABLE(selection))
		{
			xfdashboard_stylable_remove_pseudo_class(XFDASHBOARD_STYLABLE(selection), "selected");
		}

		XFDASHBOARD_DEBUG(self, ACTOR,
							"Unstyled selection %s for focus loosing actor %s",
							G_OBJECT_TYPE_NAME(self),
							selection ? G_OBJECT_TYPE_NAME(selection) : "<nil>");
	}

	/* Emit signal */
	g_signal_emit(self, XfdashboardFocusableSignals[SIGNAL_FOCUS_LOST], 0, self);
	XFDASHBOARD_DEBUG(self, ACTOR,
						"Emitted signal 'focus-lost' for focused actor %s",
						G_OBJECT_TYPE_NAME(self));
}

/* Default implementation of virtual function "supports_selection" */
static gboolean _xfdashboard_focusable_real_supports_selection(XfdashboardFocusable *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(self), FALSE);

	/* By default (if not overidden) this widget does not support selection */
	return(FALSE);
}

/* Default implementation of virtual function "get_selection" */
static GtkWidget* _xfdashboard_focusable_real_get_selection(XfdashboardFocusable *self)
{
	XfdashboardFocusablePrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(self), NULL);

	priv=_xfdashboard_focusable_get_private(self);

	/* By default return the current selection from selection controller */
	{
		GtkWidget *c=xfdashboard_selection_controller_get_selection(priv->selectionController);
		g_print("### %s[GET-SEL]: self=%s@%p, controller=%s@%p => current-selection=%s@%p\n",
				__FUNCTION__,
				G_OBJECT_TYPE_NAME(self), self,
				G_OBJECT_TYPE_NAME(priv->selectionController), priv->selectionController,
				c ? G_OBJECT_TYPE_NAME(c) : "<nil>", c);
		return(c);
	}
	return(xfdashboard_selection_controller_get_selection(priv->selectionController));
}

/* Default implementation of virtual function "set_selection" */
static gboolean _xfdashboard_focusable_real_set_selection(XfdashboardFocusable *self, GtkWidget *inSelection)
{
	XfdashboardFocusablePrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(self), FALSE);
	g_return_val_if_fail(!inSelection || GTK_IS_WIDGET(inSelection), FALSE);

	priv=_xfdashboard_focusable_get_private(self);

	/* By default set the current selection at selection controller */
	{
		GtkWidget *c=xfdashboard_selection_controller_get_selection(priv->selectionController);
		g_print("### %s[SET-SEL]: self=%s@%p, controller=%s@%p (current=%s@%p) => new-selection=%s@%p\n",
				__FUNCTION__,
				G_OBJECT_TYPE_NAME(self), self,
				G_OBJECT_TYPE_NAME(priv->selectionController), priv->selectionController,
				c ? G_OBJECT_TYPE_NAME(c) : "<nil>", c,
				inSelection ? G_OBJECT_TYPE_NAME(inSelection) : "<nil>", inSelection);
	}
	xfdashboard_selection_controller_set_selection(priv->selectionController, inSelection);
	return(TRUE);
}

/* Default implementation of virtual function "activate_selection" */
static gboolean _xfdashboard_focusable_real_activate_selection(XfdashboardFocusable *self, GtkWidget *inSelection)
{
	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(self), FALSE);
	g_return_val_if_fail(inSelection==NULL || GTK_IS_WIDGET(inSelection), FALSE);

	/* By default (if not overidden) this widget cannot activate any selection */
	XFDASHBOARD_FOCUSABLE_WARN_NOT_IMPLEMENTED(self, "activate_selection");
	return(FALSE);
}

/* Action signal to move selection was emitted */
static gboolean _xfdashboard_focusable_selection_move_to_direction(XfdashboardFocusable *self,
																	XfdashboardFocusable *inSource,
																	const gchar *inAction,
																	XfdashboardSelectionTarget inDirection)
{
	GtkWidget				*currentSelection;
	GtkWidget				*newSelection;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(self), GDK_EVENT_PROPAGATE);
	g_return_val_if_fail(inDirection<=XFDASHBOARD_SELECTION_TARGET_NEXT, GDK_EVENT_PROPAGATE);

	/* If focusable widget does not support selections, return here with event
	 * unhandled.
	 */
	if(!xfdashboard_focusable_supports_selection(self)) return(GDK_EVENT_PROPAGATE);

	/* Find new selection */
	currentSelection=xfdashboard_focusable_get_selection(self);
	newSelection=xfdashboard_focusable_find_selection(self, currentSelection, inDirection);

	/* Set new selection */
	xfdashboard_focusable_set_selection(self, newSelection);

	/* All done so return and stop further processing of this action */
	return(GDK_EVENT_STOP);
}

static gboolean _xfdashboard_focusable_selection_move_left(XfdashboardFocusable *self,
															XfdashboardFocusable *inSource,
															const gchar *inAction)
{
	return(_xfdashboard_focusable_selection_move_to_direction(self, inSource, inAction, XFDASHBOARD_SELECTION_TARGET_LEFT));
}

static gboolean _xfdashboard_focusable_selection_move_right(XfdashboardFocusable *self,
															XfdashboardFocusable *inSource,
															const gchar *inAction)
{
	return(_xfdashboard_focusable_selection_move_to_direction(self, inSource, inAction, XFDASHBOARD_SELECTION_TARGET_RIGHT));
}

static gboolean _xfdashboard_focusable_selection_move_up(XfdashboardFocusable *self,
															XfdashboardFocusable *inSource,
															const gchar *inAction)
{
	return(_xfdashboard_focusable_selection_move_to_direction(self, inSource, inAction, XFDASHBOARD_SELECTION_TARGET_UP));
}

static gboolean _xfdashboard_focusable_selection_move_down(XfdashboardFocusable *self,
															XfdashboardFocusable *inSource,
															const gchar *inAction)
{
	return(_xfdashboard_focusable_selection_move_to_direction(self, inSource, inAction, XFDASHBOARD_SELECTION_TARGET_DOWN));
}

static gboolean _xfdashboard_focusable_selection_move_first(XfdashboardFocusable *self,
															XfdashboardFocusable *inSource,
															const gchar *inAction)
{
	return(_xfdashboard_focusable_selection_move_to_direction(self, inSource, inAction, XFDASHBOARD_SELECTION_TARGET_FIRST));
}

static gboolean _xfdashboard_focusable_selection_move_last(XfdashboardFocusable *self,
															XfdashboardFocusable *inSource,
															const gchar *inAction)
{
	return(_xfdashboard_focusable_selection_move_to_direction(self, inSource, inAction, XFDASHBOARD_SELECTION_TARGET_LAST));
}

static gboolean _xfdashboard_focusable_selection_move_next(XfdashboardFocusable *self,
															XfdashboardFocusable *inSource,
															const gchar *inAction)
{
	return(_xfdashboard_focusable_selection_move_to_direction(self, inSource, inAction, XFDASHBOARD_SELECTION_TARGET_NEXT));
}

static gboolean _xfdashboard_focusable_selection_move_previous(XfdashboardFocusable *self,
																XfdashboardFocusable *inSource,
																const gchar *inAction)
{
	GtkWidget				*currentSelection;
	GtkWidget				*iter;
	GtkWidget				*lastSelection;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(self), GDK_EVENT_PROPAGATE);

	/* If focusable widget does not support selections, return here with event
	 * unhandled.
	 */
	if(!xfdashboard_focusable_supports_selection(self)) return(GDK_EVENT_PROPAGATE);

	/* Find selection just before the current one */
	currentSelection=xfdashboard_focusable_get_selection(self);

	iter=xfdashboard_focusable_find_selection(self, currentSelection, XFDASHBOARD_SELECTION_TARGET_FIRST);
	lastSelection=iter;
	if(currentSelection)
	{
		while(iter && iter!=currentSelection)
		{
			lastSelection=iter;
			iter=xfdashboard_focusable_find_selection(self, iter, XFDASHBOARD_SELECTION_TARGET_NEXT);
		};
	}

	/* Set new selection */
	if(lastSelection) xfdashboard_focusable_set_selection(self, lastSelection);

	/* All done so return and stop further processing of this action */
	return(GDK_EVENT_STOP);
}

static gboolean _xfdashboard_focusable_selection_move_page_left(XfdashboardFocusable *self,
																XfdashboardFocusable *inSource,
																const gchar *inAction)
{
	return(_xfdashboard_focusable_selection_move_to_direction(self, inSource, inAction, XFDASHBOARD_SELECTION_TARGET_PAGE_LEFT));
}

static gboolean _xfdashboard_focusable_selection_move_page_right(XfdashboardFocusable *self,
																	XfdashboardFocusable *inSource,
																const gchar *inAction)
{
	return(_xfdashboard_focusable_selection_move_to_direction(self, inSource, inAction, XFDASHBOARD_SELECTION_TARGET_PAGE_RIGHT));
}

static gboolean _xfdashboard_focusable_selection_move_page_up(XfdashboardFocusable *self,
																XfdashboardFocusable *inSource,
																const gchar *inAction)
{
	return(_xfdashboard_focusable_selection_move_to_direction(self, inSource, inAction, XFDASHBOARD_SELECTION_TARGET_PAGE_UP));
}

static gboolean _xfdashboard_focusable_selection_move_page_down(XfdashboardFocusable *self,
																XfdashboardFocusable *inSource,
																const gchar *inAction)
{
	return(_xfdashboard_focusable_selection_move_to_direction(self, inSource, inAction, XFDASHBOARD_SELECTION_TARGET_PAGE_DOWN));
}

/* Action signal to activate current selection was emitted */
static gboolean _xfdashboard_focusable_selection_activate(XfdashboardFocusable *self,
															XfdashboardFocusable *inSource,
															const gchar *inAction)
{
	GtkWidget		*currentSelection;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(self), GDK_EVENT_PROPAGATE);

	/* Get selection to activate from focusable widget. If no selection is
	 * available, return here with event unhandled.
	 */
	currentSelection=xfdashboard_focusable_get_selection(self);
	if(!currentSelection) return(GDK_EVENT_PROPAGATE);

	/* Activate selection */
	xfdashboard_focusable_activate_selection(self, currentSelection);

	/* All done so return and stop further processing of this event */
	return(GDK_EVENT_STOP);
}

/* Action signal to move focus to this focusable widget was emitted */
static gboolean _xfdashboard_focusable_focus_move_to(XfdashboardFocusable *self,
														XfdashboardFocusable *inSource,
														const gchar *inAction)
{
	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(self), GDK_EVENT_PROPAGATE);

	/* Move focus to this focuables widget */
	xfdashboard_focusable_move_focus_to(self);

	/* All done so return and stop further processing of this event */
	return(GDK_EVENT_STOP);
}


/* IMPLEMENTATION: GObject */

/* Interface initialization
 * Set up default functions
 */
void xfdashboard_focusable_default_init(XfdashboardFocusableInterface *iface)
{
	static gboolean		initialized=FALSE;

	/* The following virtual functions should be overriden if default
	 * implementation does not fit.
	 */
	iface->can_focus=_xfdashboard_focusable_real_can_focus;
	iface->set_focus=_xfdashboard_focusable_real_set_focus;
	iface->unset_focus=_xfdashboard_focusable_real_unset_focus;

	iface->supports_selection=_xfdashboard_focusable_real_supports_selection;
	iface->get_selection=_xfdashboard_focusable_real_get_selection;
	iface->set_selection=_xfdashboard_focusable_real_set_selection;
	iface->activate_selection=_xfdashboard_focusable_real_activate_selection;

	iface->selection_move_left=_xfdashboard_focusable_selection_move_left;
	iface->selection_move_right=_xfdashboard_focusable_selection_move_right;
	iface->selection_move_up=_xfdashboard_focusable_selection_move_up;
	iface->selection_move_down=_xfdashboard_focusable_selection_move_down;
	iface->selection_move_first=_xfdashboard_focusable_selection_move_first;
	iface->selection_move_last=_xfdashboard_focusable_selection_move_last;
	iface->selection_move_next=_xfdashboard_focusable_selection_move_next;
	iface->selection_move_previous=_xfdashboard_focusable_selection_move_previous;
	iface->selection_move_page_left=_xfdashboard_focusable_selection_move_page_left;
	iface->selection_move_page_right=_xfdashboard_focusable_selection_move_page_right;
	iface->selection_move_page_up=_xfdashboard_focusable_selection_move_page_up;
	iface->selection_move_page_down=_xfdashboard_focusable_selection_move_page_down;
	iface->selection_activate=_xfdashboard_focusable_selection_activate;
	iface->focus_move_to=_xfdashboard_focusable_focus_move_to;

	/* Define signals and actions */
	if(!initialized)
	{
		/* Define signals */
		/**
		 * XfdashboardFocusable::focus-gained:
		 * @self: A #XfdashboardFocusable
		 *
		 * This signal is emitted by @self when it got the focus.
		 */
		XfdashboardFocusableSignals[SIGNAL_FOCUS_GAINED]=
			g_signal_new("focus-gained",
							XFDASHBOARD_TYPE_FOCUSABLE,
							G_SIGNAL_RUN_LAST,
							0,
							NULL,
							NULL,
							g_cclosure_marshal_VOID__OBJECT,
							G_TYPE_NONE,
							1,
							XFDASHBOARD_TYPE_FOCUSABLE);

		/**
		 * XfdashboardFocusable::focus-lost:
		 * @self: A #XfdashboardFocusable
		 *
		 * This signal is emitted by @self when it lost the focus.
		 */
		XfdashboardFocusableSignals[SIGNAL_FOCUS_LOST]=
			g_signal_new("focus-lost",
							XFDASHBOARD_TYPE_FOCUSABLE,
							G_SIGNAL_RUN_LAST,
							0,
							NULL,
							NULL,
							g_cclosure_marshal_VOID__OBJECT,
							G_TYPE_NONE,
							1,
							XFDASHBOARD_TYPE_FOCUSABLE);

		/**
		 * XfdashboardFocusable::selection-changed:
		 * @self: A #XfdashboardFocusable
		 * @inOldSelection: The #GtkWidget which was the old selection
		 * @inNewSelection: The #GtkWidget which is the new selection
		 *
		 * This signal is emitted by @self when the selection at @self has been
		 * changed.
		 */
		XfdashboardFocusableSignals[SIGNAL_SELECTION_CHANGED]=
			g_signal_new("selection-changed",
							XFDASHBOARD_TYPE_FOCUSABLE,
							G_SIGNAL_RUN_LAST,
							0,
							NULL,
							NULL,
							_xfdashboard_marshal_VOID__OBJECT_OBJECT_OBJECT,
							G_TYPE_NONE,
							2,
							GTK_TYPE_WIDGET,
							GTK_TYPE_WIDGET);

		/* Define actions */
		/**
		 * XfdashboardFocusable::selection-move-left:
		 * @self: A #XfdashboardFocusable
		 * @inFocusable: The source #XfdashboardFocusable which send this signal
		 * @inAction: A string containing the action (that is this signal name)
		 *
		 * The ::selection-move-left signal is an action and when emitted it
		 * causes @self to move the selection to left.
		 *
		 * Note: This action can be used at key bindings.
		 */
		XfdashboardFocusableSignals[ACTION_SELECTION_MOVE_LEFT]=
			g_signal_new("selection-move-left",
							XFDASHBOARD_TYPE_FOCUSABLE,
							G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
							G_STRUCT_OFFSET(XfdashboardFocusableInterface, selection_move_left),
							g_signal_accumulator_true_handled,
							NULL,
							_xfdashboard_marshal_BOOLEAN__OBJECT_STRING,
							G_TYPE_BOOLEAN,
							2,
							XFDASHBOARD_TYPE_FOCUSABLE,
							G_TYPE_STRING);

		/**
		 * XfdashboardFocusable::selection-move-right:
		 * @self: A #XfdashboardFocusable
		 * @inFocusable: The source #XfdashboardFocusable which send this signal
		 * @inAction: A string containing the action (that is this signal name)
		 *
		 * The ::selection-move-right signal is an action and when emitted it
		 * causes @self to move the selection to right.
		 *
		 * Note: This action can be used at key bindings.
		 */
		XfdashboardFocusableSignals[ACTION_SELECTION_MOVE_RIGHT]=
			g_signal_new("selection-move-right",
							XFDASHBOARD_TYPE_FOCUSABLE,
							G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
							G_STRUCT_OFFSET(XfdashboardFocusableInterface, selection_move_right),
							g_signal_accumulator_true_handled,
							NULL,
							_xfdashboard_marshal_BOOLEAN__OBJECT_STRING,
							G_TYPE_BOOLEAN,
							2,
							XFDASHBOARD_TYPE_FOCUSABLE,
							G_TYPE_STRING);

		/**
		 * XfdashboardFocusable::selection-move-up:
		 * @self: A #XfdashboardFocusable
		 * @inFocusable: The source #XfdashboardFocusable which send this signal
		 * @inAction: A string containing the action (that is this signal name)
		 *
		 * The ::selection-move-up signal is an action and when emitted it
		 * causes @self to move the selection up.
		 *
		 * Note: This action can be used at key bindings.
		 */
		XfdashboardFocusableSignals[ACTION_SELECTION_MOVE_UP]=
			g_signal_new("selection-move-up",
							XFDASHBOARD_TYPE_FOCUSABLE,
							G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
							G_STRUCT_OFFSET(XfdashboardFocusableInterface, selection_move_up),
							g_signal_accumulator_true_handled,
							NULL,
							_xfdashboard_marshal_BOOLEAN__OBJECT_STRING,
							G_TYPE_BOOLEAN,
							2,
							XFDASHBOARD_TYPE_FOCUSABLE,
							G_TYPE_STRING);

		/**
		 * XfdashboardFocusable::selection-move-down:
		 * @self: A #XfdashboardFocusable
		 * @inFocusable: The source #XfdashboardFocusable which send this signal
		 * @inAction: A string containing the action (that is this signal name)
		 *
		 * The ::selection-move-down signal is an action and when emitted it
		 * causes @self to move the selection down.
		 *
		 * Note: This action can be used at key bindings.
		 */
		XfdashboardFocusableSignals[ACTION_SELECTION_MOVE_DOWN]=
			g_signal_new("selection-move-down",
							XFDASHBOARD_TYPE_FOCUSABLE,
							G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
							G_STRUCT_OFFSET(XfdashboardFocusableInterface, selection_move_down),
							g_signal_accumulator_true_handled,
							NULL,
							_xfdashboard_marshal_BOOLEAN__OBJECT_STRING,
							G_TYPE_BOOLEAN,
							2,
							XFDASHBOARD_TYPE_FOCUSABLE,
							G_TYPE_STRING);

		/**
		 * XfdashboardFocusable::selection-move-first:
		 * @self: A #XfdashboardFocusable
		 * @inFocusable: The source #XfdashboardFocusable which send this signal
		 * @inAction: A string containing the action (that is this signal name)
		 *
		 * The ::selection-move-first signal is an action and when emitted it
		 * causes @self to move the selection to the first selectable one.
		 *
		 * Note: This action can be used at key bindings.
		 */
		XfdashboardFocusableSignals[ACTION_SELECTION_MOVE_FIRST]=
			g_signal_new("selection-move-first",
							XFDASHBOARD_TYPE_FOCUSABLE,
							G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
							G_STRUCT_OFFSET(XfdashboardFocusableInterface, selection_move_first),
							g_signal_accumulator_true_handled,
							NULL,
							_xfdashboard_marshal_BOOLEAN__OBJECT_STRING,
							G_TYPE_BOOLEAN,
							2,
							XFDASHBOARD_TYPE_FOCUSABLE,
							G_TYPE_STRING);

		/**
		 * XfdashboardFocusable::selection-move-last:
		 * @self: A #XfdashboardFocusable
		 * @inFocusable: The source #XfdashboardFocusable which send this signal
		 * @inAction: A string containing the action (that is this signal name)
		 *
		 * The ::selection-move-last signal is an action and when emitted it
		 * causes @self to move the selection to the last selectable one.
		 *
		 * Note: This action can be used at key bindings.
		 */
		XfdashboardFocusableSignals[ACTION_SELECTION_MOVE_LAST]=
			g_signal_new("selection-move-last",
							XFDASHBOARD_TYPE_FOCUSABLE,
							G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
							G_STRUCT_OFFSET(XfdashboardFocusableInterface, selection_move_last),
							g_signal_accumulator_true_handled,
							NULL,
							_xfdashboard_marshal_BOOLEAN__OBJECT_STRING,
							G_TYPE_BOOLEAN,
							2,
							XFDASHBOARD_TYPE_FOCUSABLE,
							G_TYPE_STRING);

		/**
		 * XfdashboardFocusable::selection-move-page-left:
		 * @self: A #XfdashboardFocusable
		 * @inFocusable: The source #XfdashboardFocusable which send this signal
		 * @inAction: A string containing the action (that is this signal name)
		 *
		 * The ::selection-move-page-left signal is an action and when emitted
		 * it causes @self to move the selection to left page-wise.
		 *
		 * Note: This action can be used at key bindings.
		 */
		XfdashboardFocusableSignals[ACTION_SELECTION_MOVE_PAGE_LEFT]=
			g_signal_new("selection-move-page-left",
							XFDASHBOARD_TYPE_FOCUSABLE,
							G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
							G_STRUCT_OFFSET(XfdashboardFocusableInterface, selection_move_page_left),
							g_signal_accumulator_true_handled,
							NULL,
							_xfdashboard_marshal_BOOLEAN__OBJECT_STRING,
							G_TYPE_BOOLEAN,
							2,
							XFDASHBOARD_TYPE_FOCUSABLE,
							G_TYPE_STRING);

		/**
		 * XfdashboardFocusable::selection-move-page-right:
		 * @self: A #XfdashboardFocusable
		 * @inFocusable: The source #XfdashboardFocusable which send this signal
		 * @inAction: A string containing the action (that is this signal name)
		 *
		 * The ::selection-move-page-right signal is an action and when emitted
		 * it causes @self to move the selection to right page-wise.
		 *
		 * Note: This action can be used at key bindings.
		 */
		XfdashboardFocusableSignals[ACTION_SELECTION_MOVE_PAGE_RIGHT]=
			g_signal_new("selection-move-page-right",
							XFDASHBOARD_TYPE_FOCUSABLE,
							G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
							G_STRUCT_OFFSET(XfdashboardFocusableInterface, selection_move_page_right),
							g_signal_accumulator_true_handled,
							NULL,
							_xfdashboard_marshal_BOOLEAN__OBJECT_STRING,
							G_TYPE_BOOLEAN,
							2,
							XFDASHBOARD_TYPE_FOCUSABLE,
							G_TYPE_STRING);

		/**
		 * XfdashboardFocusable::selection-move-page-up:
		 * @self: A #XfdashboardFocusable
		 * @inFocusable: The source #XfdashboardFocusable which send this signal
		 * @inAction: A string containing the action (that is this signal name)
		 *
		 * The ::selection-move-page-up signal is an action and when emitted
		 * it causes @self to move the selection up page-wise.
		 *
		 * Note: This action can be used at key bindings.
		 */
		XfdashboardFocusableSignals[ACTION_SELECTION_MOVE_PAGE_UP]=
			g_signal_new("selection-move-page-up",
							XFDASHBOARD_TYPE_FOCUSABLE,
							G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
							G_STRUCT_OFFSET(XfdashboardFocusableInterface, selection_move_page_up),
							g_signal_accumulator_true_handled,
							NULL,
							_xfdashboard_marshal_BOOLEAN__OBJECT_STRING,
							G_TYPE_BOOLEAN,
							2,
							XFDASHBOARD_TYPE_FOCUSABLE,
							G_TYPE_STRING);

		/**
		 * XfdashboardFocusable::selection-move-page-down:
		 * @self: A #XfdashboardFocusable
		 * @inFocusable: The source #XfdashboardFocusable which send this signal
		 * @inAction: A string containing the action (that is this signal name)
		 *
		 * The ::selection-move-page-down signal is an action and when emitted
		 * it causes @self to move the selection down page-wise.
		 *
		 * Note: This action can be used at key bindings.
		 */
		XfdashboardFocusableSignals[ACTION_SELECTION_MOVE_PAGE_DOWN]=
			g_signal_new("selection-move-page-down",
							XFDASHBOARD_TYPE_FOCUSABLE,
							G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
							G_STRUCT_OFFSET(XfdashboardFocusableInterface, selection_move_page_down),
							g_signal_accumulator_true_handled,
							NULL,
							_xfdashboard_marshal_BOOLEAN__OBJECT_STRING,
							G_TYPE_BOOLEAN,
							2,
							XFDASHBOARD_TYPE_FOCUSABLE,
							G_TYPE_STRING);

		/**
		 * XfdashboardFocusable::selection-move-next:
		 * @self: A #XfdashboardFocusable
		 * @inFocusable: The source #XfdashboardFocusable which send this signal
		 * @inAction: A string containing the action (that is this signal name)
		 *
		 * The ::selection-move-next signal is an action and when emitted it
		 * causes @self to move the selection to the next selectable one.
		 *
		 * Note: This action can be used at key bindings.
		 */
		XfdashboardFocusableSignals[ACTION_SELECTION_MOVE_NEXT]=
			g_signal_new("selection-move-next",
							XFDASHBOARD_TYPE_FOCUSABLE,
							G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
							G_STRUCT_OFFSET(XfdashboardFocusableInterface, selection_move_next),
							g_signal_accumulator_true_handled,
							NULL,
							_xfdashboard_marshal_BOOLEAN__OBJECT_STRING,
							G_TYPE_BOOLEAN,
							2,
							XFDASHBOARD_TYPE_FOCUSABLE,
							G_TYPE_STRING);

		/**
		 * XfdashboardFocusable::selection-move-previous:
		 * @self: A #XfdashboardFocusable
		 * @inFocusable: The source #XfdashboardFocusable which send this signal
		 * @inAction: A string containing the action (that is this signal name)
		 *
		 * The ::selection-move-previous signal is an action and when emitted it
		 * causes @self to move the selection to the previous selectable one.
		 *
		 * Note: This action can be used at key bindings.
		 */
		XfdashboardFocusableSignals[ACTION_SELECTION_MOVE_PREVIOUS]=
			g_signal_new("selection-move-previous",
							XFDASHBOARD_TYPE_FOCUSABLE,
							G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
							G_STRUCT_OFFSET(XfdashboardFocusableInterface, selection_move_previous),
							g_signal_accumulator_true_handled,
							NULL,
							_xfdashboard_marshal_BOOLEAN__OBJECT_STRING,
							G_TYPE_BOOLEAN,
							2,
							XFDASHBOARD_TYPE_FOCUSABLE,
							G_TYPE_STRING);

		/**
		 * XfdashboardFocusable::selection-activate:
		 * @self: A #XfdashboardFocusable
		 * @inFocusable: The source #XfdashboardFocusable which send this signal
		 * @inAction: A string containing the action (that is this signal name)
		 *
		 * The ::selection-activate signal is an action and when emitted it
		 * causes @self to activate the current selection.
		 *
		 * Note: This action can be used at key bindings.
		 */
		XfdashboardFocusableSignals[ACTION_SELECTION_ACTIVATE]=
			g_signal_new("selection-activate",
							XFDASHBOARD_TYPE_FOCUSABLE,
							G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
							G_STRUCT_OFFSET(XfdashboardFocusableInterface, selection_activate),
							g_signal_accumulator_true_handled,
							NULL,
							_xfdashboard_marshal_BOOLEAN__OBJECT_STRING,
							G_TYPE_BOOLEAN,
							2,
							XFDASHBOARD_TYPE_FOCUSABLE,
							G_TYPE_STRING);

		/**
		 * XfdashboardFocusable::focus-move-to:
		 * @self: A #XfdashboardFocusable
		 * @inFocusable: The source #XfdashboardFocusable which send this signal
		 * @inAction: A string containing the action (that is this signal name)
		 *
		 * The ::focus-move-to signal is an action and when emitted it causes
		 * @self to ask #XfdashboardFocusManager to move the focus to @self.
		 *
		 * Note: This action can be used at key bindings.
		 */
		XfdashboardFocusableSignals[ACTION_FOCUS_MOVE_TO]=
			g_signal_new("focus-move-to",
							XFDASHBOARD_TYPE_FOCUSABLE,
							G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
							G_STRUCT_OFFSET(XfdashboardFocusableInterface, focus_move_to),
							g_signal_accumulator_true_handled,
							NULL,
							_xfdashboard_marshal_BOOLEAN__OBJECT_STRING,
							G_TYPE_BOOLEAN,
							2,
							XFDASHBOARD_TYPE_FOCUSABLE,
							G_TYPE_STRING);

		/* Set flag that base initialization was done for this interface */
		initialized=TRUE;
	}
}

/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_focusable_can_focus:
 * @self: A #XfdashboardFocusable
 *
 * Determine if the focusable object at @self is able to handle the focus and
 * can be focused by #XfdashboardFocusManager.
 *
 * Internally it calls the virtual function of this interface and prints a
 * warning if not implemented.
 *
 * Returns: %TRUE if focusable object could get the focus and %FALSE if chould
 *   not get the focus
 */
gboolean xfdashboard_focusable_can_focus(XfdashboardFocusable *self)
{
	XfdashboardFocusableInterface		*iface;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(self), FALSE);

	iface=XFDASHBOARD_FOCUSABLE_GET_IFACE(self);

	/* Call virtual function */
	if(iface->can_focus)
	{
		return(iface->can_focus(self));
	}

	/* If we get here the virtual function was not overridden */
	XFDASHBOARD_FOCUSABLE_WARN_NOT_IMPLEMENTED(self, "can_focus");
	return(FALSE);
}

/**
 * xfdashboard_focusable_has_focus:
 * @self: A #XfdashboardFocusable
 *
 * Determine if the focusable object at @self is current the focused one.
 *
 * Returns: %TRUE if focusable object has the focus and %FALSE if not
 */
gboolean xfdashboard_focusable_has_focus(XfdashboardFocusable *self)
{
	gboolean					hasFocus;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(self), FALSE);

	hasFocus=FALSE;

	/* Ask focus manager if this widget has the current focus */
	hasFocus=xfdashboard_focus_manager_has_focus(xfdashboard_core_get_focus_manager(), self);

	/* If focus manager says this focusable has not the focus then it might be
	 * a proxy which has the focus (as seen by focus manager) but in real this
	 * focusable widget is the destination of the proxy, so check for style
	 * class "focus" being set.
	 */
	if(!hasFocus &&
		XFDASHBOARD_IS_STYLABLE(self) &&
		xfdashboard_stylable_has_pseudo_class(XFDASHBOARD_STYLABLE(self), "focus"))
	{
		hasFocus=TRUE;
	}

	return(hasFocus);
}

/**
 * xfdashboard_focusable_supports_selection:
 * @self: A #XfdashboardFocusable
 *
 * Determine if the focusable object at @self supports selection. If it supports
 * selection then a widget of the focusable widget at @self will be selected
 * and the selection can be changed or the selected widget be activated.
 *
 * Internally it calls the virtual function of this interface and prints a
 * warning if not implemented.
 *
 * Returns: %TRUE if focusable object supports selection and %FALSE if no
 *   selection is supported
 */
gboolean xfdashboard_focusable_supports_selection(XfdashboardFocusable *self)
{
	XfdashboardFocusableInterface		*iface;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(self), FALSE);

	iface=XFDASHBOARD_FOCUSABLE_GET_IFACE(self);

	/* Call virtual function */
	if(iface->supports_selection)
	{
		return(iface->supports_selection(self));
	}

	/* If we get here the virtual function was not overridden */
	XFDASHBOARD_FOCUSABLE_WARN_NOT_IMPLEMENTED(self, "supports_selection");
	return(FALSE);
}

/**
 * xfdashboard_focusable_get_selection:
 * @self: A #XfdashboardFocusable
 *
 * Determine the currently selected #GtkWidget at focusable object at @self.
 * It returns %NULL if the focusable object at @self does not support selection
 * or it no widget is selected.
 *
 * Internally it calls the virtual function of this interface and prints a
 * warning if not implemented.
 *
 * Returns: (transfer none): The currently selected #GtkWidget or %NULL if no
 *   selection is supported or no widget is selected
 */
GtkWidget* xfdashboard_focusable_get_selection(XfdashboardFocusable *self)
{
	XfdashboardFocusableInterface		*iface;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(self), NULL);

	iface=XFDASHBOARD_FOCUSABLE_GET_IFACE(self);

	/* If this focusable widget does not support selection return NULL
	 * to indicate that no selection is available.
	 */
	if(!xfdashboard_focusable_supports_selection(self)) return(NULL);

	/* Call virtual function */
	if(iface->get_selection)
	{
		return(iface->get_selection(self));
	}

	/* If we get here the virtual function was not overridden */
	XFDASHBOARD_FOCUSABLE_WARN_NOT_IMPLEMENTED(self, "get_selection");
	return(NULL);
}

/**
 * xfdashboard_focusable_set_selection:
 * @self: A #XfdashboardFocusable
 * @inSelection: The #GtkWidget to select
 *
 * Sets the selection at focusable object at @self to the widget at @inSelection.
 *
 * If selection could be changed to @inSelection successfully, it will set up
 * the style of the selected widget, unset the style at the old selection and
 * return %TRUE.
 *
 * If selection could not be changed to @inSelection, either because the
 * focusable object does not support selection or the virtual function returned
 * %FALSE, then it will return %FALSE and do nothing else.
 *
 * Internally it calls the virtual function of this interface and prints a
 * warning if not implemented.
 */
gboolean xfdashboard_focusable_set_selection(XfdashboardFocusable *self, GtkWidget *inSelection)
{
	XfdashboardFocusableInterface		*iface;
	GtkWidget							*oldSelection;
	gboolean							success;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(self), FALSE);
	g_return_val_if_fail(!inSelection || GTK_IS_WIDGET(inSelection), FALSE);

	iface=XFDASHBOARD_FOCUSABLE_GET_IFACE(self);

	/* If this focusable actor does not support selection, return FALSE to
	 * indicate failure in setting selection.
	 */
	if(!xfdashboard_focusable_supports_selection(self)) return(FALSE);

	/* First get current selection */
	oldSelection=xfdashboard_focusable_get_selection(self);

	/* Do nothing if new selection is the same as the current one */
	if(inSelection==oldSelection) return(TRUE);

	/* Call virtual function */
	if(iface->set_selection)
	{
		/* Call virtual function to set selection */
		success=iface->set_selection(self, inSelection);

		/* If new selection could be set successfully, emit signal */
		if(success)
		{
			/* Emit signal */
			g_signal_emit(self, XfdashboardFocusableSignals[SIGNAL_SELECTION_CHANGED], 0, oldSelection, inSelection);
		}

		/* Return result of calling virtual function */
g_print("--- %s[SET-SELECTION]: actor=%s@%p -> supports-selection=%s, old-selection=%s@%p => new-selection=%s@%p, result=%s\n",
			__FUNCTION__,
			G_OBJECT_TYPE_NAME(self), self,
			xfdashboard_focusable_supports_selection(self) ?  "yes" : "no",
			oldSelection ? G_OBJECT_TYPE_NAME(oldSelection) : "<nil>", oldSelection,
			inSelection ? G_OBJECT_TYPE_NAME(inSelection) : "<nil>", inSelection,
			success ? "SUCCESS" : "FAILED");
		return(success);
	}

	/* If we get here the virtual function was not overridden */
	XFDASHBOARD_FOCUSABLE_WARN_NOT_IMPLEMENTED(self, "set_selection");
g_print("--- %s[SET-SELECTION]: actor=%s@%p -> supports-selection=%s, old-selection=%s@%p => NOT-IMPLEMENTED\n",
			__FUNCTION__,
			G_OBJECT_TYPE_NAME(self), self,
			xfdashboard_focusable_supports_selection(self) ?  "yes" : "no",
			oldSelection ? G_OBJECT_TYPE_NAME(oldSelection) : "<nil>", oldSelection);
	return(FALSE);
}

/**
 * xfdashboard_focusable_find_selection:
 * @self: A #XfdashboardFocusable
 * @inSelection: The #GtkWidget to begin the search
 * @inDirection: The target direction of type #XfdashboardSelectionTarget
 *
 * Determine the #GtkWidget which would be the next selection depending on the
 * target direction at @inDirection beginning at the provided selection at
 * @inSelection at focusable object at @self.
 *
 * It returns %NULL if the focusable object at @self does not support selection
 * or no widget could be found for direction and provided selected widget.
 *
 * Internally it calls the virtual function of this interface and prints a
 * warning if not implemented.
 *
 * Returns: (transfer none): The #GtkWidget which would be the next requested
 *   selection or %NULL if no selection is supported or no widget could be found
 */
GtkWidget* xfdashboard_focusable_find_selection(XfdashboardFocusable *self,
												GtkWidget *inSelection,
												XfdashboardSelectionTarget inDirection)
{
	XfdashboardFocusableInterface		*iface;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(self), NULL);
	g_return_val_if_fail(!inSelection || GTK_IS_WIDGET(inSelection), NULL);
	g_return_val_if_fail(inDirection>=0 && inDirection<=XFDASHBOARD_SELECTION_TARGET_NEXT, NULL);

	iface=XFDASHBOARD_FOCUSABLE_GET_IFACE(self);

g_print("--- %s[FIND]: actor=%s@%p -> supports-selection=%s, direction=%u, begin-search=%s@%p\n",
			__FUNCTION__,
			G_OBJECT_TYPE_NAME(self), self,
			xfdashboard_focusable_supports_selection(self) ?  "yes" : "no",
			inDirection,
			inSelection ? G_OBJECT_TYPE_NAME(inSelection) : "<nil>", inSelection);

	/* If this focusable actor does not support selection return NULL
	 * to indicate that no selection cannot be found.
	 */
	if(!xfdashboard_focusable_supports_selection(self))
	{
g_print("--- %s[FIND]: actor=%s@%p -> supports-selection=%s, direction=%u, begin-search=%s@%p ==> NO-SELECTION-SUPPORT\n",
			__FUNCTION__,
			G_OBJECT_TYPE_NAME(self), self,
			xfdashboard_focusable_supports_selection(self) ?  "yes" : "no",
			inDirection,
			inSelection ? G_OBJECT_TYPE_NAME(inSelection) : "<nil>", inSelection);
		return(NULL);
	}

	/* Call virtual function */
	if(iface->find_selection)
	{
		// TODO: return(iface->find_selection(self, inSelection, inDirection));
		GtkWidget *result=(iface->find_selection(self, inSelection, inDirection));
g_print("--- %s[FIND]: actor=%s@%p -> supports-selection=%s, direction=%u, begin-search=%s@%p ==> %s@%p\n",
			__FUNCTION__,
			G_OBJECT_TYPE_NAME(self), self,
			xfdashboard_focusable_supports_selection(self) ?  "yes" : "no",
			inDirection,
			inSelection ? G_OBJECT_TYPE_NAME(inSelection) : "<nil>", inSelection,
			result ? G_OBJECT_TYPE_NAME(result) : "<nil>", result);
		return(result);
	}

	/* If we get here the virtual function was not overridden */
	XFDASHBOARD_FOCUSABLE_WARN_NOT_IMPLEMENTED(self, "find_selection");
g_print("--- %s[FIND]: actor=%s@%p -> supports-selection=%s, direction=%u, begin-search=%s@%p ==> NOT-IMPLEMENTED\n",
			__FUNCTION__,
			G_OBJECT_TYPE_NAME(self), self,
			xfdashboard_focusable_supports_selection(self) ?  "yes" : "no",
			inDirection,
			inSelection ? G_OBJECT_TYPE_NAME(inSelection) : "<nil>", inSelection);
	return(NULL);
}

/**
 * xfdashboard_focusable_activate_selection:
 * @self: A #XfdashboardFocusable
 * @inSelection: The #GtkWidget to activate
 *
 * Activates the #GtkWidget of focusable object at @self. It depends on the
 * implementation of the focusable object what activation means.
 *
 * Internally it calls the virtual function of this interface and prints a
 * warning if not implemented.
 *
 * Returns: %TRUE if focusable object could activate the selection and %FALSE
 *   if activation failed
 */
gboolean xfdashboard_focusable_activate_selection(XfdashboardFocusable *self, GtkWidget *inSelection)
{
	XfdashboardFocusableInterface		*iface;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(self), FALSE);
	g_return_val_if_fail(GTK_IS_WIDGET(inSelection), FALSE);

	iface=XFDASHBOARD_FOCUSABLE_GET_IFACE(self);

	/* If this focusable actor does not support selection return FALSE
	 * to indicate failure in activating selection as no one is available.
	 */
	if(!xfdashboard_focusable_supports_selection(self)) return(FALSE);

	/* Call virtual function */
	if(iface->activate_selection)
	{
		return(iface->activate_selection(self, inSelection));
	}

	/* If we get here the virtual function was not overridden */
	XFDASHBOARD_FOCUSABLE_WARN_NOT_IMPLEMENTED(self, "activate_selection");
	return(FALSE);
}

/**
 * xfdashboard_focusable_move_focus_to:
 * @self: A #XfdashboardFocusable
 *
 * Asks the #XfdashboardFocusManager to move the focus to the focusable object
 * at @self.
 *
 * Returns: %TRUE if the focus was moved to this focusable object and %FALSE
 *   if it did not get the focus
 */
gboolean xfdashboard_focusable_move_focus_to(XfdashboardFocusable *self)
{
	XfdashboardFocusManager		*focusManager;
	gboolean					success;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(self), FALSE);

	success=FALSE;

	/* Check if this focusable actor can get focus */
	if(!xfdashboard_focusable_can_focus(self)) return(FALSE);

	/* Get focus manager to change focus */
	focusManager=xfdashboard_core_get_focus_manager();

	/* Try to move focus to this focusable actor and check success */
	xfdashboard_focus_manager_set_focus(focusManager, self);
	if(xfdashboard_focus_manager_get_focus(focusManager)==self) success=TRUE;

	/* Return success result to move focus */
	return(success);
}
