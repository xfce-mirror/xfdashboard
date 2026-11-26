/*
 * selection-controller: Selection management helper for focusable object
 *                       supporting selections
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
 * SECTION:selection-controller
 * @short_description: Selection management helper for focusable object
 *   supporting selections
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardSelectionController is a helper object to manage selections at
 * a focusable object of type #XfdashboardFocusable. Managing selections covers
 * setting the appropiate style classes, keeping track of the availability of
 * the current selection etc. The focusable object of type #XfdashboardFocusable
 * must support selections.
 *
 * A focusable object using this object must set the current selection with
 * xfdashboard_selection_controller_set_selection() whenever the selection was
 * changed in its virtual method XfdashboardFocusable::set_selection().
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/selection-controller.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/core.h>
#include <libxfdashboard/marshal.h>
#include <libxfdashboard/debug.h>


/* Forward declarations */
static void _xfdashboard_selection_controller_clear_selection(XfdashboardSelectionController *self, GtkWidget *inSelection);


/* Define this class in GObject system */
struct _XfdashboardSelectionControllerPrivate
{
	/* Properties related */
	XfdashboardFocusable		*controller;
	GtkWidget					*selection;

	/* Instance related */
	XfdashboardFocusManager		*focusManager;
	guint						focusChangedSignalID;
};

G_DEFINE_TYPE_WITH_PRIVATE(XfdashboardSelectionController,
							xfdashboard_selection_controller,
							G_TYPE_OBJECT)

/* Properties */
enum
{
	PROP_0,

	PROP_CONTROLLER,
	PROP_SELECTION,

	PROP_LAST
};

static GParamSpec* XfdashboardSelectionControllerProperties[PROP_LAST]={ 0, };

/* Signals */
enum
{
	SIGNAL_SELECTION_LOST,

	SIGNAL_LAST
};

static guint XfdashboardSelectionControllerSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* The current selected widget was destroyed */
static void _xfdashboard_selection_controller_handle_unavailable_selection(XfdashboardSelectionController *self)
{
	XfdashboardSelectionControllerPrivate	*priv;
	GtkWidget								*oldSelection;
	GtkWidget								*newSelection;
	gboolean								handled;

	g_return_if_fail(XFDASHBOARD_IS_SELECTION_CONTROLLER(self));

	priv=self->priv;
	handled=FALSE;

	/* Release old selection if available */
	if(priv->selection)
	{
		/* Remember current selection to set parameter at signal emission as
		 * the current selection must be cleared and set to NULL before this
		 * signal emission and property change notification.
		 */
		oldSelection=priv->selection;

		/* Emit signal that selection is lost and if no signal handler has
		 * handled this signal by returning TRUE then try to select the next
		 * selectable widget at controlling actor.
		 */
		g_signal_emit(self, XfdashboardSelectionControllerSignals[SIGNAL_SELECTION_LOST], 0, oldSelection, &handled);

		if(priv->controller &&
			!handled)
		{
			/* Find next selectable widget at controlling actor */
			newSelection=xfdashboard_focusable_find_selection(priv->controller,
																oldSelection,
																XFDASHBOARD_SELECTION_TARGET_NEXT);

			/* Set new selection */
			xfdashboard_focusable_set_selection(priv->controller, newSelection);

			XFDASHBOARD_DEBUG(self, ACTOR,
								"Old selection %s at %s is lost but was not handled, so moved selection to %s",
								G_OBJECT_TYPE_NAME(oldSelection),
								G_OBJECT_TYPE_NAME(priv->controller),
								newSelection ? G_OBJECT_TYPE_NAME(newSelection) : "none");
		}
	}
}

/* The current selected widget was destroyed */
static void _xfdashboard_selection_controller_on_selection_destroy(XfdashboardSelectionController *self,
																	gpointer inUserData)
{
	g_return_if_fail(XFDASHBOARD_IS_SELECTION_CONTROLLER(self));
	g_return_if_fail(GTK_IS_WIDGET(inUserData));

	/* Call default handler for selection being not available anymore */
g_print("SELECTION DESTROYED %s@%p\n", G_OBJECT_TYPE_NAME(inUserData), inUserData);
	_xfdashboard_selection_controller_handle_unavailable_selection(self);
}

/* The current selected widget was hidden */
static void _xfdashboard_selection_controller_on_selection_hide(XfdashboardSelectionController *self,
																gpointer inUserData)
{
	g_return_if_fail(XFDASHBOARD_IS_SELECTION_CONTROLLER(self));
	g_return_if_fail(GTK_IS_WIDGET(inUserData));

	/* Call default handler for selection being not available anymore */
g_print("SELECTION HIDDEN %s@%p\n", G_OBJECT_TYPE_NAME(inUserData), inUserData);
	_xfdashboard_selection_controller_handle_unavailable_selection(self);
}

/* Clear selection by removing styles and disconnecting signal handlers */
static void _xfdashboard_selection_controller_clear_selection(XfdashboardSelectionController *self, GtkWidget *inSelection)
{
	g_return_if_fail(XFDASHBOARD_IS_SELECTION_CONTROLLER(self));
	g_return_if_fail(GTK_IS_WIDGET(inSelection));

	/* Disconnect signals */
	g_signal_handlers_disconnect_by_func(inSelection,
											G_CALLBACK(_xfdashboard_selection_controller_on_selection_destroy),
											self);
	g_signal_handlers_disconnect_by_func(inSelection,
											G_CALLBACK(_xfdashboard_selection_controller_on_selection_hide),
											self);

	/* If selected widget was styable, remove the styles */
	if(XFDASHBOARD_IS_STYLABLE(inSelection))
	{
		xfdashboard_stylable_remove_pseudo_class(XFDASHBOARD_STYLABLE(inSelection), "selected");
	}
}

/* Set up selection by setting styles and connecting signals */
static void _xfdashboard_selection_controller_setup_selection(XfdashboardSelectionController *self, GtkWidget *inSelection)
{
	XfdashboardSelectionControllerPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_SELECTION_CONTROLLER(self));
	g_return_if_fail(GTK_IS_WIDGET(inSelection));

	priv=self->priv;

	/* Connect signals to selection */
	g_signal_connect_swapped(inSelection,
								"destroy",
								G_CALLBACK(_xfdashboard_selection_controller_on_selection_destroy),
								self);

	g_signal_connect_swapped(inSelection,
								"hide",
								G_CALLBACK(_xfdashboard_selection_controller_on_selection_hide),
								self);

	/* If widget is styable and the controller supports selection and is
	 * focused, set styles.
	 */
	if(priv->controller &&
		xfdashboard_focusable_supports_selection(priv->controller) &&
		xfdashboard_focus_manager_has_focus(priv->focusManager, priv->controller) &&
		inSelection &&
		XFDASHBOARD_IS_STYLABLE(inSelection))
	{
		xfdashboard_stylable_add_pseudo_class(XFDASHBOARD_STYLABLE(inSelection), "selected");
	}
}

/* The focus was moved to another focusable actor */
static void _xfdashboard_selection_controller_on_focus_changed(XfdashboardSelectionController *self,
																XfdashboardFocusable *inOldFocusable,
																XfdashboardFocusable *inNewFocusable,
																gpointer inUserData)
{
	XfdashboardSelectionControllerPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_SELECTION_CONTROLLER(self));
	g_return_if_fail(!inOldFocusable || XFDASHBOARD_IS_FOCUSABLE(inOldFocusable));
	g_return_if_fail(!inNewFocusable || XFDASHBOARD_IS_FOCUSABLE(inNewFocusable));

	priv=self->priv;

	/* If no controller is set, do nothing and return immediately */
	if(!priv->controller) return;

	/* If we still have a current selection, i.e. it was not unset or lost,
	 * and the old focusable object in signal parameter matches the controlling
	 * focusable actor then it lost the focus and we have to check if the
	 * current selection is stylable to remove styles.
	 */
	if(inOldFocusable==priv->controller &&
		priv->selection &&
		XFDASHBOARD_IS_STYLABLE(priv->selection))
	{
		xfdashboard_stylable_remove_pseudo_class(XFDASHBOARD_STYLABLE(priv->selection), "selected");
	}

	/* If we still have a current selection, i.e. it was not unset or lost,
	 * and the new focusable object in signal parameter matches the controlling
	 * focusable actor then it gained the focus and we have to check if the
	 * current selection is stylable to add styles.
	 */
	if(inNewFocusable==priv->controller &&
		priv->selection &&
		XFDASHBOARD_IS_STYLABLE(priv->selection))
	{
		xfdashboard_stylable_add_pseudo_class(XFDASHBOARD_STYLABLE(priv->selection), "selected");
	}
}

/* Clear controller */
static void _xfdashboard_selection_controller_clear_controller(XfdashboardSelectionController *self)
{
	XfdashboardSelectionControllerPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_SELECTION_CONTROLLER(self));

	priv=self->priv;

	/* If no controller is set, do nothing and return immediately */
	if(!priv->controller) return;

	/* Disconnect signals */
	g_signal_handler_disconnect(priv->focusManager, priv->focusChangedSignalID);
	priv->focusChangedSignalID=0L;

	/* Unset any controller */
	priv->controller=NULL;

	/* Notify about property change */
	g_object_notify_by_pspec(G_OBJECT(self), XfdashboardSelectionControllerProperties[PROP_CONTROLLER]);
}

/* Set up controller */
static void _xfdashboard_selection_controller_setup_controller(XfdashboardSelectionController *self, XfdashboardFocusable *inController)
{
	XfdashboardSelectionControllerPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_SELECTION_CONTROLLER(self));
	g_return_if_fail(XFDASHBOARD_IS_FOCUSABLE(inController));

	priv=self->priv;

	/* Ensure no controller is set already */
	if(priv->controller)
	{
		/* Display warning */
		g_critical("Cannot set controlling widget %s at %s because a controller of type %s is set already.",
					G_OBJECT_TYPE_NAME(inController),
					G_OBJECT_TYPE_NAME(self),
					G_OBJECT_TYPE_NAME(priv->controller));

		return;
	}

	/* Set controller */
	priv->controller=inController;

	/* Connect signals to controller */
	priv->focusChangedSignalID=
		g_signal_connect_swapped(priv->focusManager,
									"changed",
									G_CALLBACK(_xfdashboard_selection_controller_on_focus_changed),
									self);

	/* Notify about property change */
	g_object_notify_by_pspec(G_OBJECT(self), XfdashboardSelectionControllerProperties[PROP_CONTROLLER]);
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_selection_controller_dispose(GObject *inObject)
{
	XfdashboardSelectionController			*self=XFDASHBOARD_SELECTION_CONTROLLER(inObject);
	XfdashboardSelectionControllerPrivate	*priv=self->priv;

	/* Release allocated resouces */
	if(priv->selection)
	{
		/* First remove weak reference pointer to selection */
		g_object_remove_weak_pointer(G_OBJECT(priv->selection), (gpointer*)&priv->selection);

		/* Clear selection */
		_xfdashboard_selection_controller_clear_selection(self, priv->selection);

		/* Unset selection */
		priv->selection=NULL;
	}

	if(priv->controller)
	{
		_xfdashboard_selection_controller_clear_controller(self);
		priv->controller=NULL;
	}

	if(priv->focusManager)
	{
		g_object_unref(priv->focusManager);
		priv->focusManager=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_selection_controller_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_selection_controller_set_property(GObject *inObject,
															guint inPropID,
															const GValue *inValue,
															GParamSpec *inSpec)
{
	XfdashboardSelectionController			*self;

	self=XFDASHBOARD_SELECTION_CONTROLLER(inObject);

	switch(inPropID)
	{
		case PROP_CONTROLLER:
			_xfdashboard_selection_controller_setup_controller(self, g_value_get_object(inValue));
			break;

		case PROP_SELECTION:
			xfdashboard_selection_controller_set_selection(self, g_value_get_object(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_selection_controller_get_property(GObject *inObject,
															guint inPropID,
															GValue *outValue,
															GParamSpec *inSpec)
{
	XfdashboardSelectionController			*self;
	XfdashboardSelectionControllerPrivate	*priv;

	self=XFDASHBOARD_SELECTION_CONTROLLER(inObject);
	priv=self->priv;

	switch(inPropID)
	{
		case PROP_CONTROLLER:
			g_value_set_object(outValue, priv->controller);
			break;

		case PROP_SELECTION:
			g_value_set_object(outValue, priv->selection);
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
static void xfdashboard_selection_controller_class_init(XfdashboardSelectionControllerClass *klass)
{
	GObjectClass		*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	gobjectClass->dispose=_xfdashboard_selection_controller_dispose;
	gobjectClass->set_property=_xfdashboard_selection_controller_set_property;
	gobjectClass->get_property=_xfdashboard_selection_controller_get_property;

	/* Define properties */
	/**
	 * XfdashboardSelectionController:controller:
	 *
	 * The controlling focusable actor of type #XfdashboardFocusable which uses
	 * this selection controller.
	 */
	XfdashboardSelectionControllerProperties[PROP_CONTROLLER]=
		g_param_spec_object("controller",
							"Controller",
							"The selection controlling focusable object ",
							XFDASHBOARD_TYPE_FOCUSABLE,
							G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardSelectionController:selection:
	 *
	 * The current selected widget at the controlling focusable actor.
	 */
	XfdashboardSelectionControllerProperties[PROP_SELECTION]=
		g_param_spec_object("selection",
							"Selection",
							"The current selection at controlling focusable object ",
							GTK_TYPE_WIDGET,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardSelectionControllerProperties);

	/* Define signals */
	/**
	 * XfdashboardSelectionController::selection-lost:
	 * @self: A #XfdashboardSelectionController
	 * @inOldSelection: The old selection of type #GtkWidget
	 *
	 * This signal is emitted whenever a new widget was selected at selection
	 * controller at @self. @inOldSelection is set to the previously selected
	 * widget and may be %NULL if no one was selected.
	 */
	XfdashboardSelectionControllerSignals[SIGNAL_SELECTION_LOST]=
		g_signal_new("selection-lost",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardSelectionControllerClass, selection_lost),
						g_signal_accumulator_true_handled,
						NULL,
						_xfdashboard_marshal_BOOLEAN__OBJECT,
						G_TYPE_BOOLEAN,
						1,
						GTK_TYPE_WIDGET);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_selection_controller_init(XfdashboardSelectionController *self)
{
	XfdashboardSelectionControllerPrivate	*priv;

	priv=self->priv=xfdashboard_selection_controller_get_instance_private(self);

	/* Set default values */
	priv->controller=NULL;
	priv->selection=NULL;
	priv->focusChangedSignalID=0L;

	/* Get focus manager but take an extra reference because it is saved as
	 * instance variable.
	 */
	priv->focusManager=xfdashboard_core_get_focus_manager();
	g_object_ref(priv->focusManager);
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_selection_controller_new:
 *
 * Creates a new selection management helper object for the focusable actor
 * at @inController. This controlling focusable actor must support selection,
 * i.e. xfdashboard_focusable_supports_selection() must return %TRUE.
 *
 * Returns: (transfer full): The new #XfdashboardSelectionController
 */
XfdashboardSelectionController* xfdashboard_selection_controller_new(XfdashboardFocusable *inController)
{
	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inController), NULL);
	g_return_val_if_fail(xfdashboard_focusable_supports_selection(inController), NULL);

	return(g_object_new(XFDASHBOARD_TYPE_SELECTION_CONTROLLER,
						"controller", inController,
						NULL));
}

/**
 * xfdashboard_selection_controller_get_controller:
 * @self: A #XfdashboardSelectionController
 *
 * Returns the controlling focusable actor of selection controller at @self.
 *
 * Returns: (transfer none): The controlling actor of type #XfdashboardFocusable
 */
XfdashboardFocusable* xfdashboard_selection_controller_get_controller(XfdashboardSelectionController *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SELECTION_CONTROLLER(self), NULL);

	return(self->priv->controller);
}

/**
 * xfdashboard_selection_controller_get_selection:
 * @self: A #XfdashboardSelectionController
 *
 * Returns the current selected widget at controlling focusable actor of
 * selection controller at @self.
 *
 * Returns: (transfer none): The current selection of type #GtkWidget
 */
GtkWidget* xfdashboard_selection_controller_get_selection(XfdashboardSelectionController *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SELECTION_CONTROLLER(self), NULL);

	return(self->priv->selection);
}

/**
 * xfdashboard_selection_controller_set_selection:
 * @self: A #XfdashboardSelectionController
 * @inSelection: (nullable): A #GtkWidget set as current selection
 *
 * Sets the current selected widget to @inSelection at controlling focusable
 * actor of selection controller at @self. If @inSelection is %NULL, the
 * current selection is cleared only.
 *
 * If the old current selected widget or the new one implements the interface
 * #XfdashboardStylable, this function takes care of add and remove the
 * appropiate classes and pseudo-classes to mark them as the current selection.
 *
 * In addition this selection controller connect to various signal to get
 * notified when the current selection is not available anymore, e.g. was
 * destroyed or hidden. If the current selection is not available anymore, the
 * signal XfdashboardSelectionController::selection-lost is emitted.
 */
void xfdashboard_selection_controller_set_selection(XfdashboardSelectionController *self, GtkWidget *inSelection)
{
	XfdashboardSelectionControllerPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_SELECTION_CONTROLLER(self));
	g_return_if_fail(!inSelection || GTK_IS_WIDGET(inSelection));

	priv=self->priv;

	/* Set value if changed */
	if(priv->selection!=inSelection)
	{
		/* Release old selection */
		if(priv->selection)
		{
			/* First remove weak reference pointer to selection */
			g_object_remove_weak_pointer(G_OBJECT(priv->selection), (gpointer*)&priv->selection);

			/* Clear selection */
			_xfdashboard_selection_controller_clear_selection(self, priv->selection);

			/* Unset selection */
			priv->selection=NULL;
		}

		/* Set new selection (will clear any previous selection if available) */
		if(inSelection)
		{
			/* Set selection */
			priv->selection=inSelection;

			/* Add weak reference pointer to selection */
			g_object_add_weak_pointer(G_OBJECT(inSelection), (gpointer*)&priv->selection);

			/* Set up selection */
			_xfdashboard_selection_controller_setup_selection(self, inSelection);
		}

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardSelectionControllerProperties[PROP_SELECTION]);
	}
}
