/*
 * focus-manager: Single-instance object managing focusable widgets for keyboard
 *                navigation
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
 * SECTION:focus-manager
 * @short_description: A manager for focusable widgets
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardFocusManager is a single instance object provided by
 * #XfdashboardCore and can be retrieved with xfdashboard_core_get_focus_manager().
 * It manages the list of registered focusable widgets implementing the
 * #XfdashboardFocusable interface and the order to move the focus between them.
 * It also performs actions as defined in the configurable bindings pool of type
 * #XfdashboardBindingPool.
 */

#include <libxfdashboard/focus-manager.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/bindings-pool.h>
#include <libxfdashboard/core.h>
#include <libxfdashboard/marshal.h>
#include <libxfdashboard/stylable.h>
#include <libxfdashboard/debug.h>


/* Define this class in GObject system */
struct _XfdashboardFocusManagerPrivate
{
	/* Instance related */
	GList					*registeredFocusables;
	XfdashboardFocusable	*currentFocus;
};

G_DEFINE_TYPE_WITH_PRIVATE(XfdashboardFocusManager,
							xfdashboard_focus_manager,
							G_TYPE_OBJECT)

/* Signals */
enum
{
	SIGNAL_REGISTERED,
	SIGNAL_UNREGISTERED,

	SIGNAL_CHANGED,

	/* Actions */
	ACTION_FOCUS_MOVE_FIRST,
	ACTION_FOCUS_MOVE_LAST,
	ACTION_FOCUS_MOVE_NEXT,
	ACTION_FOCUS_MOVE_PREVIOUS,

	SIGNAL_LAST
};

static guint XfdashboardFocusManagerSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Tells the focusable that the focus was set to it */
static void _xfdashboard_focus_manager_set_focus_at_focusable(XfdashboardFocusable *inFocusable)
{
	XfdashboardFocusableInterface		*iface;

	g_return_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable));

	iface=XFDASHBOARD_FOCUSABLE_GET_IFACE(inFocusable);

	/* Call virtual function */
	if(!iface->set_focus)
	{
		g_warning("Object of type %s does not implement required virtual function XfdashboardFocusable::%s",
					G_OBJECT_TYPE_NAME(inFocusable),
					"set_focus");
		return;
	}

	iface->set_focus(inFocusable);
}

/* Tells the focusable that the focus was taken from it */
static void _xfdashboard_focus_manager_unset_focus_at_focusable(XfdashboardFocusable *inFocusable)
{
	XfdashboardFocusableInterface		*iface;

	g_return_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable));

	iface=XFDASHBOARD_FOCUSABLE_GET_IFACE(inFocusable);

	/* Call virtual function */
	if(!iface->unset_focus)
	{
		g_warning("Object of type %s does not implement required virtual function XfdashboardFocusable::%s",
					G_OBJECT_TYPE_NAME(inFocusable),
					"unset_focus");
		return;
	}

	iface->unset_focus(inFocusable);
}

/* A registered focusable widget is going to be destroyed so unregister it */
static void _xfdashboard_focus_manager_on_focusable_destroy(XfdashboardFocusManager *self,
															gpointer inUserData)
{
	XfdashboardFocusable			*focusable;

	g_return_if_fail(XFDASHBOARD_IS_FOCUS_MANAGER(self));
	g_return_if_fail(XFDASHBOARD_IS_FOCUSABLE(inUserData));

	focusable=XFDASHBOARD_FOCUSABLE(inUserData);

	/* Unregister going-to-be-destroyed focusable widget */
	xfdashboard_focus_manager_unregister(self, focusable);
}

/* A registered focusable widget is going to be hidden or unrealized */
static void _xfdashboard_focus_manager_on_focusable_hide(XfdashboardFocusManager *self,
															gpointer inUserData)
{
	XfdashboardFocusManagerPrivate	*priv;
	XfdashboardFocusable			*focusable;
	XfdashboardFocusable			*nextFocusable;

	g_return_if_fail(XFDASHBOARD_IS_FOCUS_MANAGER(self));
	g_return_if_fail(XFDASHBOARD_IS_FOCUSABLE(inUserData));

	priv=self->priv;
	focusable=XFDASHBOARD_FOCUSABLE(inUserData);

	/* Only move focus if hidden or unrealized focusable widget is the one
	 * which has the focus currently.
	 */
	if(priv->currentFocus!=focusable) return;

	if(gtk_widget_get_mapped(GTK_WIDGET(focusable)) &&
		gtk_widget_get_realized(GTK_WIDGET(focusable)) &&
		gtk_widget_get_visible(GTK_WIDGET(focusable)))
	{
		return;
	}

	/* Move focus to next focusable widget if this actor which has the current focus
	 * is going to be unrealized or hidden.
	 */
	nextFocusable=xfdashboard_focus_manager_get_next_focusable(self, priv->currentFocus);
	if(nextFocusable && nextFocusable!=priv->currentFocus) xfdashboard_focus_manager_set_focus(self, nextFocusable);
		else
		{
			_xfdashboard_focus_manager_unset_focus_at_focusable(priv->currentFocus);
			priv->currentFocus=NULL;
		}
}

/* Build target list of registered focusable widgets for requested binding but also check
 * if this focus manager is a target.
 */
static GSList* _xfdashboard_focus_manager_get_targets_for_binding(XfdashboardFocusManager *self,
																	const XfdashboardBinding *inBinding)
{
	GSList							*targets;
	gboolean						mustBeFocusable;
	GSList							*iter;
	XfdashboardFocusable			*focusable;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUS_MANAGER(self), NULL);
	g_return_val_if_fail(XFDASHBOARD_IS_BINDING(inBinding), NULL);

	targets=NULL;
	mustBeFocusable=TRUE;

	/* Get list of possible targets */
	targets=xfdashboard_focus_manager_get_targets(self, xfdashboard_binding_get_target(inBinding));

	/* Determine if unfocusable targets should be included */
	if(xfdashboard_binding_get_flags(inBinding) & XFDASHBOARD_BINDING_FLAGS_ALLOW_UNFOCUSABLE_TARGET)
	{
		mustBeFocusable=FALSE;
	}

	/* Remove unfocusable targets from list if they should not be included */
	if(mustBeFocusable)
	{
		for(iter=targets; iter; iter=g_slist_next(iter))
		{
			/* Get focusable widget */
			if(!XFDASHBOARD_IS_FOCUSABLE(iter->data)) continue;
			focusable=XFDASHBOARD_FOCUSABLE(iter->data);

			/* Check if focusable widget can be focused as it may be disabled */
			if(!xfdashboard_focusable_can_focus(focusable))
			{
				/* Remove target from list as it cannot be focused */
				g_object_unref(focusable);
				targets=g_slist_delete_link(targets, iter);
			}
		}
	}

	/* Return list of targets found */
	XFDASHBOARD_DEBUG(self, FOCUS,
						"Target list for action '%s' and target class '%s' has %d entries",
						xfdashboard_binding_get_action(inBinding),
						xfdashboard_binding_get_target(inBinding),
						g_slist_length(targets));
	return(targets);
}

/* Determine list of target actors and the action to perform for key-press or
 * key-release event.
 */
static gboolean _xfdashboard_focus_manager_get_event_targets_and_action(XfdashboardFocusManager *self,
																		XfdashboardFocusable *inFocusable,
																		XfdashboardBinding *inBinding,
																		GSList **outTargets,
																		const gchar **outAction)
{
	XfdashboardFocusManagerPrivate	*priv;
	const XfdashboardBinding		*binding;
	const gchar						*action;
	GSList							*targetFocusables;
	gboolean						status;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUS_MANAGER(self), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_BINDING(inBinding), FALSE);
	g_return_val_if_fail(!inFocusable || XFDASHBOARD_IS_FOCUSABLE(inFocusable), FALSE);
	g_return_val_if_fail(outTargets && *outTargets==NULL, FALSE);
	g_return_val_if_fail(outAction && *outAction==NULL, FALSE);

	priv=self->priv;
	action=NULL;
	targetFocusables=NULL;
	status=FALSE;

	/* If no focusable widget was specified then use current focused actor */
	if(!inFocusable)
	{
		inFocusable=priv->currentFocus;

		/* If still no focusable widget is available we cannot handle event
		 * so let the others try it by propagating event.
		 */
		if(!inFocusable) return(FALSE);
	}

	/* Take reference on ourselve and the focusable widget to keep them alive
	 * when handling event.
	 */
	g_object_ref(self);
	g_object_ref(inFocusable);

	/* Lookup action for event and emit action if a binding was found
	 * for this event.
	 */
	binding=xfdashboard_bindings_pool_find(xfdashboard_core_get_bindings_pool(),
											GTK_WIDGET(inFocusable),
											inBinding);
	if(binding)
	{
		const gchar					*target;

		/* Get action of binding */
		action=xfdashboard_binding_get_action(binding);

		/* Build up list of targets which is either the requested focusable widget,
		 * the current focused actor or focusable widgets of a specific type
		 */
		targetFocusables=NULL;
		target=xfdashboard_binding_get_target(binding);
		if(target)
		{
			/* Target class name is specified so build up a list of targets */
			targetFocusables=_xfdashboard_focus_manager_get_targets_for_binding(self, binding);
		}
			else
			{
				/* No target class name was specified so add requested focusable
				 * actor to list of target.
				 */
				targetFocusables=g_slist_append(targetFocusables, g_object_ref(inFocusable));
			}

		/* If target list is not empty then this event can be handled and status
		 * can to set to TRUE to reflect this state. Otherwise release allocated
		 * resources to prevent returning them to callee.
		 */
		if(g_slist_length(targetFocusables)>0)
		{
			status=TRUE;
		}
			else
			{
				/* Release allocated resources */
				if(targetFocusables)
				{
					g_slist_free_full(targetFocusables, g_object_unref);
					targetFocusables=NULL;
				}

				if(action)
				{
					action=NULL;
				}
			}
	}

	/* Release reference on ourselve and the focusable widget to took to keep them alive  */
	g_object_unref(inFocusable);
	g_object_unref(self);

	/* Store result at pointers if given otherwise release allocated resources */
	if(outTargets) *outTargets=targetFocusables;
		else g_slist_free_full(targetFocusables, g_object_unref);

	if(outAction) *outAction=action;

	/* Return status result */
	return(status);
}

/* Action signal to move focus to first focusable widget was emitted */
static gboolean _xfdashboard_focus_manager_move_focus_first(XfdashboardFocusManager *self,
															XfdashboardFocusable *inSource,
															const gchar *inAction)
{
	XfdashboardFocusManagerPrivate	*priv;
	XfdashboardFocusable			*currentFocusable;
	XfdashboardFocusable			*newFocusable;
	GList							*iter;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUS_MANAGER(self), GDK_EVENT_PROPAGATE);

	priv=self->priv;

	/* Get current focus */
	currentFocusable=xfdashboard_focus_manager_get_focus(self);

	/* Iterate through registered focusable widget and find the first focusable one.
	 * We do not use xfdashboard_focus_manager_get_next_focusable(self, NULL) as
	 * it could return a focusable widget which is beyond the current one in order.
	 * We do not want to change the focus if it is not "before" the current one.
	 */
	for(iter=priv->registeredFocusables; iter; iter=g_list_next(iter))
	{
		newFocusable=(XfdashboardFocusable*)iter->data;

		/* If iterate reached the current focused actor then there it is no first
		 * focusable widget and we do not need to change the focus and can return.
		 */
		if(currentFocusable && newFocusable==currentFocusable) return(GDK_EVENT_STOP);

		/* If focusable can be focused then focus it and return */
		if(xfdashboard_focusable_can_focus(newFocusable))
		{
			xfdashboard_focus_manager_set_focus(self, newFocusable);

			return(GDK_EVENT_STOP);
		}
	}

	/* If we get here we iterated through all registered focusable widgets but
	 * could not find a matching one to set focus to.
	 */
	return(GDK_EVENT_STOP);
}

/* Action signal to move focus to last focusable widget was emitted */
static gboolean _xfdashboard_focus_manager_move_focus_last(XfdashboardFocusManager *self,
															XfdashboardFocusable *inSource,
															const gchar *inAction)
{
	XfdashboardFocusManagerPrivate	*priv;
	XfdashboardFocusable			*currentFocusable;
	XfdashboardFocusable			*newFocusable;
	GList							*iter;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUS_MANAGER(self), GDK_EVENT_PROPAGATE);

	priv=self->priv;

	/* Get current focus */
	currentFocusable=xfdashboard_focus_manager_get_focus(self);

	/* Iterate backwards through registered focusable widget and find the last focusable
	 * one. We do not use xfdashboard_focus_manager_get_previous_focusable(self, NULL)
	 * as it could return a focusable widget which is before the current one in order.
	 * We do not want to change the focus if it is not "after" the current one.
	 */
	for(iter=g_list_last(priv->registeredFocusables); iter; iter=g_list_previous(iter))
	{
		newFocusable=(XfdashboardFocusable*)iter->data;

		/* If iterate reached the current focused actor then there it is no last
		 * focusable widget and we do not need to change the focus and can return.
		 */
		if(currentFocusable && newFocusable==currentFocusable) return(GDK_EVENT_STOP);

		/* If focusable can be focused then focus it and return */
		if(xfdashboard_focusable_can_focus(newFocusable))
		{
			xfdashboard_focus_manager_set_focus(self, newFocusable);

			return(GDK_EVENT_STOP);
		}
	}

	/* If we get here we iterated through all registered focusable widgets but
	 * could not find a matching one to set focus to.
	 */
	return(GDK_EVENT_STOP);
}

/* Action signal to move focus to next focusable widget was emitted */
static gboolean _xfdashboard_focus_manager_move_focus_next(XfdashboardFocusManager *self,
															XfdashboardFocusable *inSource,
															const gchar *inAction)
{
	XfdashboardFocusable			*currentFocusable;
	XfdashboardFocusable			*newFocusable;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUS_MANAGER(self), GDK_EVENT_PROPAGATE);

	/* Get current focus */
	currentFocusable=xfdashboard_focus_manager_get_focus(self);

	/* Get next focusable widget to focus */
	newFocusable=xfdashboard_focus_manager_get_next_focusable(self, currentFocusable);
	if(newFocusable) xfdashboard_focus_manager_set_focus(self, newFocusable);

	return(GDK_EVENT_STOP);
}

/* Action signal to move focus to previous focusable widget was emitted */
static gboolean _xfdashboard_focus_manager_move_focus_previous(XfdashboardFocusManager *self,
																XfdashboardFocusable *inSource,
																const gchar *inAction)
{
	XfdashboardFocusable			*currentFocusable;
	XfdashboardFocusable			*newFocusable;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUS_MANAGER(self), GDK_EVENT_PROPAGATE);

	/* Get current focus */
	currentFocusable=xfdashboard_focus_manager_get_focus(self);

	/* Get next focusable widget to focus */
	newFocusable=xfdashboard_focus_manager_get_previous_focusable(self, currentFocusable);
	if(newFocusable) xfdashboard_focus_manager_set_focus(self, newFocusable);

	return(GDK_EVENT_STOP);
}

/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_focus_manager_dispose_unregister_focusable(gpointer inData, gpointer inUserData)
{
	XfdashboardFocusManager			*self;
	XfdashboardFocusable			*focusable;

	g_return_if_fail(XFDASHBOARD_IS_FOCUS_MANAGER(inUserData));
	g_return_if_fail(XFDASHBOARD_IS_FOCUSABLE(inData));

	self=XFDASHBOARD_FOCUS_MANAGER(inUserData);
	focusable=XFDASHBOARD_FOCUSABLE(inData);

	/* Unregister focusable widget but do not call general unregister function
	 * to avoid spamming focus changes and to avoid modifying list of focusable
	 * actor while iterating through it.
	 */
	g_signal_handlers_disconnect_by_func(focusable,
											G_CALLBACK(_xfdashboard_focus_manager_on_focusable_destroy),
											self);
	g_signal_handlers_disconnect_by_func(focusable,
											G_CALLBACK(_xfdashboard_focus_manager_on_focusable_hide),
											self);

	g_signal_emit(self, XfdashboardFocusManagerSignals[SIGNAL_UNREGISTERED], 0, focusable);
}

static void _xfdashboard_focus_manager_dispose(GObject *inObject)
{
	XfdashboardFocusManager			*self=XFDASHBOARD_FOCUS_MANAGER(inObject);
	XfdashboardFocusManagerPrivate	*priv=self->priv;

	/* Release allocated resouces */
	if(priv->registeredFocusables)
	{
		g_list_foreach(priv->registeredFocusables, _xfdashboard_focus_manager_dispose_unregister_focusable, self);
		g_list_free(priv->registeredFocusables);
		priv->registeredFocusables=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_focus_manager_parent_class)->dispose(inObject);
}


/* Class initialization
 * Override functions in parent classes and define properties
 * and signals
 */
static void xfdashboard_focus_manager_class_init(XfdashboardFocusManagerClass *klass)
{
	GObjectClass		*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	gobjectClass->dispose=_xfdashboard_focus_manager_dispose;

	klass->focus_move_first=_xfdashboard_focus_manager_move_focus_first;
	klass->focus_move_last=_xfdashboard_focus_manager_move_focus_last;
	klass->focus_move_next=_xfdashboard_focus_manager_move_focus_next;
	klass->focus_move_previous=_xfdashboard_focus_manager_move_focus_previous;

	/* Define signals */
	/**
	 * XfdashboardFocusManager::registered:
	 * @self: The #XfdashboardFocusManager sending this signal
	 * @inFocusable: The #XfdashboardFocusable registered
	 *
	 * This signal is emitted when a focusable widget was registered at @self.
	 * The registered focusable widget is provided at @inFocusable.
	 */
	XfdashboardFocusManagerSignals[SIGNAL_REGISTERED]=
		g_signal_new("registered",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardFocusManagerClass, registered),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__OBJECT,
						G_TYPE_NONE,
						1,
						XFDASHBOARD_TYPE_FOCUSABLE);

	/**
	 * XfdashboardFocusManager::unregistered:
	 * @self: The #XfdashboardFocusManager sending this signal
	 * @inFocusable: The #XfdashboardFocusable unregistered
	 *
	 * This signal is emitted when a registered focusable widget at @self was
	 * unregistered. The focusable widget which was unregistered is provided at
	 * @inFocusable.
	 */
	XfdashboardFocusManagerSignals[SIGNAL_UNREGISTERED]=
		g_signal_new("unregistered",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardFocusManagerClass, unregistered),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__OBJECT,
						G_TYPE_NONE,
						1,
						XFDASHBOARD_TYPE_FOCUSABLE);

	/**
	 * XfdashboardFocusManager::changed:
	 * @self: The #XfdashboardFocusManager sending this signal
	 * @inOldFocusable: The #XfdashboardFocusable lost the focus
	 * @inNewFocusable: The #XfdashboardFocusable gained the focus
	 *
	 * This signal is emitted whenever the focus was changed at @self. The
	 * focusable widget which hold the focus is provided at @inOldFocusable or
	 * %NULL if no widget was focused. The new focused wiget is provided at
	 * @inNewFocusable or %NULL if no widget got the focus.
	 */
	XfdashboardFocusManagerSignals[SIGNAL_CHANGED]=
		g_signal_new("changed",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardFocusManagerClass, changed),
						NULL,
						NULL,
						_xfdashboard_marshal_VOID__OBJECT_OBJECT,
						G_TYPE_NONE,
						2,
						XFDASHBOARD_TYPE_FOCUSABLE,
						XFDASHBOARD_TYPE_FOCUSABLE);

	/* Define actions */
	/**
	 * XfdashboardFocusManager::focus-move-first:
	 * @self: A #XfdashboardStylable
	 * @inFocusable: The source #XfdashboardFocusable which send this signal
	 * @inAction: A string containing the action (that is this signal name)
	 *
	 * The ::focus-move-first signal is an action and when emitted it causes the
	 * focus manager at @self to move the focus to the first focusable widget
	 * which can be focused.
	 *
	 * Note: This action can be used at key bindings.
	 */
	XfdashboardFocusManagerSignals[ACTION_FOCUS_MOVE_FIRST]=
		g_signal_new("focus-move-first",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
						G_STRUCT_OFFSET(XfdashboardFocusManagerClass, focus_move_first),
						g_signal_accumulator_true_handled,
						NULL,
						_xfdashboard_marshal_BOOLEAN__OBJECT_STRING,
						G_TYPE_BOOLEAN,
						2,
						XFDASHBOARD_TYPE_FOCUSABLE,
						G_TYPE_STRING);

	/**
	 * XfdashboardFocusManager::focus-move-last:
	 * @self: A #XfdashboardStylable
	 * @inFocusable: The source #XfdashboardFocusable which send this signal
	 * @inAction: A string containing the action (that is this signal name)
	 *
	 * The ::focus-move-last signal is an action and when emitted it causes the
	 * focus manager at @self to move the focus to the last focusable widget
	 * which can be focused.
	 *
	 * Note: This action can be used at key bindings.
	 */
	XfdashboardFocusManagerSignals[ACTION_FOCUS_MOVE_LAST]=
		g_signal_new("focus-move-last",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
						G_STRUCT_OFFSET(XfdashboardFocusManagerClass, focus_move_last),
						g_signal_accumulator_true_handled,
						NULL,
						_xfdashboard_marshal_BOOLEAN__OBJECT_STRING,
						G_TYPE_BOOLEAN,
						2,
						XFDASHBOARD_TYPE_FOCUSABLE,
						G_TYPE_STRING);

	/**
	 * XfdashboardFocusManager::focus-move-next:
	 * @self: A #XfdashboardStylable
	 * @inFocusable: The source #XfdashboardFocusable which send this signal
	 * @inAction: A string containing the action (that is this signal name)
	 *
	 * The ::focus-move-next signal is an action and when emitted it causes the
	 * focus manager at @self to move the focus to the next focusable widget
	 * after @inFocusable which can be focused.
	 *
	 * Note: This action can be used at key bindings.
	 */
	XfdashboardFocusManagerSignals[ACTION_FOCUS_MOVE_NEXT]=
		g_signal_new("focus-move-next",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
						G_STRUCT_OFFSET(XfdashboardFocusManagerClass, focus_move_next),
						g_signal_accumulator_true_handled,
						NULL,
						_xfdashboard_marshal_BOOLEAN__OBJECT_STRING,
						G_TYPE_BOOLEAN,
						2,
						XFDASHBOARD_TYPE_FOCUSABLE,
						G_TYPE_STRING);

	/**
	 * XfdashboardFocusManager::focus-move-previous:
	 * @self: A #XfdashboardStylable
	 * @inFocusable: The source #XfdashboardFocusable which send this signal
	 * @inAction: A string containing the action (that is this signal name)
	 *
	 * The ::focus-move-previous signal is an action and when emitted it causes
	 * the focus manager at @self to move the focus to the previous focusable
	 * widget before @inFocusable which can be focused.
	 *
	 * Note: This action can be used at key bindings.
	 */
	XfdashboardFocusManagerSignals[ACTION_FOCUS_MOVE_PREVIOUS]=
		g_signal_new("focus-move-previous",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
						G_STRUCT_OFFSET(XfdashboardFocusManagerClass, focus_move_previous),
						g_signal_accumulator_true_handled,
						NULL,
						_xfdashboard_marshal_BOOLEAN__OBJECT_STRING,
						G_TYPE_BOOLEAN,
						2,
						XFDASHBOARD_TYPE_FOCUSABLE,
						G_TYPE_STRING);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_focus_manager_init(XfdashboardFocusManager *self)
{
	XfdashboardFocusManagerPrivate	*priv;

	priv=self->priv=xfdashboard_focus_manager_get_instance_private(self);

	/* Set default values */
	priv->registeredFocusables=NULL;
	priv->currentFocus=NULL;
}

/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_focus_manager_register:
 * @self: A #XfdashboardFocusManager
 * @inFocusable: The focusable widget to register
 *
 * Registers the focusable widget at @inFocusable at focus manager at @self.
 * The widget at @inFocusable will be appended at the end of focusable widgets.
 */
void xfdashboard_focus_manager_register(XfdashboardFocusManager *self, XfdashboardFocusable *inFocusable)
{
	g_return_if_fail(XFDASHBOARD_IS_FOCUS_MANAGER(self));

	xfdashboard_focus_manager_register_after(self, inFocusable, NULL);
}

/**
 * xfdashboard_focus_manager_register_after:
 * @self: A #XfdashboardFocusManager
 * @inFocusable: The focusable widget to register
 * @inAfterFocusable: The focusable widget to insert the new widget after
 *
 * Registers the focusable widget at @inFocusable at focus manager at @self.
 * The wdiget at @inFocusable will be appended directly after the widget at
 * @inAfterFocusable. If widget at @inAfterFocusable is not registered to
 * the focus manager, it will be appended at the end of focusable widgets.
 */
void xfdashboard_focus_manager_register_after(XfdashboardFocusManager *self, XfdashboardFocusable *inFocusable, XfdashboardFocusable *inAfterFocusable)
{
	XfdashboardFocusManagerPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_FOCUS_MANAGER(self));
	g_return_if_fail(inFocusable);
	g_return_if_fail(!inAfterFocusable || XFDASHBOARD_IS_FOCUSABLE(inAfterFocusable));

	priv=self->priv;

	/* Check if given focusable widget is really focusable and stylable */
	if(!XFDASHBOARD_IS_FOCUSABLE(inFocusable))
	{
		g_warning("Object %s does not inherit %s and cannot be registered",
					G_OBJECT_TYPE_NAME(inFocusable),
					g_type_name(XFDASHBOARD_TYPE_FOCUSABLE));
		return;
	}

	if(!XFDASHBOARD_IS_STYLABLE(inFocusable))
	{
		g_warning("Object %s does not inherit %s and cannot be registered",
					G_OBJECT_TYPE_NAME(inFocusable),
					g_type_name(XFDASHBOARD_TYPE_STYLABLE));
		return;
	}

	/* Register focusable widget if not already registered */
	if(!g_list_find(priv->registeredFocusables, inFocusable))
	{
		gint						insertPosition;

		XFDASHBOARD_DEBUG(self, FOCUS,
							"Registering focusable %s",
							G_OBJECT_TYPE_NAME(inFocusable));

		/* If requested, find position of focusable widget to insert new
		 * focusable widget after. Increase found position by one and add new
		 * focusable widget to list of registered focusable widgets at this
		 * position. Otherwise add new focusable widget to end of list.
		 */
		insertPosition=-1;
		if(inAfterFocusable)
		{
			insertPosition=g_list_index(priv->registeredFocusables, inAfterFocusable);
			if(insertPosition!=-1) insertPosition++;
				else
				{
					g_warning("Could not find registered focusable object %s to register object %s - appending to end of list.",
								G_OBJECT_TYPE_NAME(inAfterFocusable),
								G_OBJECT_TYPE_NAME(inFocusable));
				}
		}
		priv->registeredFocusables=g_list_insert(priv->registeredFocusables, inFocusable, insertPosition);

		/* Connect to signals to get notified if actor is going to be destroy,
		 * unrealized or hidden to remove it from list of focusable widgets.
		 */
		g_signal_connect_swapped(inFocusable,
									"destroy",
									G_CALLBACK(_xfdashboard_focus_manager_on_focusable_destroy),
									self);
		g_signal_connect_swapped(inFocusable,
									"unrealize",
									G_CALLBACK(_xfdashboard_focus_manager_on_focusable_hide),
									self);
		g_signal_connect_swapped(inFocusable,
									"hide",
									G_CALLBACK(_xfdashboard_focus_manager_on_focusable_hide),
									self);

		/* Emit signal */
		g_signal_emit(self, XfdashboardFocusManagerSignals[SIGNAL_REGISTERED], 0, inFocusable);
	}
}

/**
 * xfdashboard_focus_manager_unregister:
 * @self: A #XfdashboardFocusManager
 * @inFocusable: The focusable widget to unregister
 *
 * Removes the focusable widget at @inFocusable from the list of focusable
 * widgets of focus manager at @self.
 */
void xfdashboard_focus_manager_unregister(XfdashboardFocusManager *self, XfdashboardFocusable *inFocusable)
{
	XfdashboardFocusManagerPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_FOCUS_MANAGER(self));
	g_return_if_fail(inFocusable);

	priv=self->priv;

	/* Unregister type if registered.
	 * We do not need to check if the given actor is focusable or stylable
	 * because it could not be registered if it is not.
	 */
	if(g_list_find(priv->registeredFocusables, inFocusable)!=NULL)
	{
		XFDASHBOARD_DEBUG(self, FOCUS,
							"Unregistering focusable %s",
							G_OBJECT_TYPE_NAME(inFocusable));

		/* If we unregister the focusable widget which has the focus currently
		 * move focus to next focusable widget first but check that we will not
		 * reselect the focusable widget which should be unregistered. That can
		 * happen because this actor is not yet removed from list of registered
		 * focusable widget and is the only selectable one. But it needs to be
		 * still in the list otherwise we could not find the next actor to
		 * focus appropiately.
		 */
		if(inFocusable==priv->currentFocus)
		{
			XfdashboardFocusable	*focusable;

			focusable=xfdashboard_focus_manager_get_next_focusable(self, priv->currentFocus);
			if(focusable && focusable!=priv->currentFocus) xfdashboard_focus_manager_set_focus(self, focusable);
				else
				{
					_xfdashboard_focus_manager_unset_focus_at_focusable(priv->currentFocus);
					priv->currentFocus=NULL;
				}
		}

		/* Remove focusable widget from list of registered focusable widgets */
		priv->registeredFocusables=g_list_remove(priv->registeredFocusables, inFocusable);

		/* Disconnect from signals because we are not interested in this actor anymore */
		g_signal_handlers_disconnect_by_func(inFocusable,
												G_CALLBACK(_xfdashboard_focus_manager_on_focusable_destroy),
												self);
		g_signal_handlers_disconnect_by_func(inFocusable,
												G_CALLBACK(_xfdashboard_focus_manager_on_focusable_hide),
												self);

		/* Emit signal */
		g_signal_emit(self, XfdashboardFocusManagerSignals[SIGNAL_UNREGISTERED], 0, inFocusable);
	}
}

/**
 * xfdashboard_focus_manager_get_registered:
 * @self: A #XfdashboardFocusManager
 *
 * Returns the list of all registered focusable widgets of focus manager at
 * @self.
 *
 * The returned list must be freed with g_list_free(), but the elements in the
 * list are owned by focus manager at @self and must not be freed.
 *
 * Returns: (transfer container) (element-type XfdashboardFocusable):
 *   The list of registered focusable widgets of focus manager at @self
 */
GList* xfdashboard_focus_manager_get_registered(XfdashboardFocusManager *self)
{
	XfdashboardFocusManagerPrivate	*priv;
	GList							*copy;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUS_MANAGER(self), NULL);

	priv=self->priv;

	/* Return a copy of list of registered view types */
	copy=g_list_copy(priv->registeredFocusables);
	return(copy);
}

/**
 * xfdashboard_focus_manager_is_registered:
 * @self: A #XfdashboardFocusManager
 * @inFocusable: The focusable widget to check
 *
 * Determines if the focusable widget at @inFocusable is registered at focus
 * manager at @self.
 *
 * Returns: %TRUE if widget is registered at focus manager or %FALSE if it is
 *   not registered
 */
gboolean xfdashboard_focus_manager_is_registered(XfdashboardFocusManager *self, XfdashboardFocusable *inFocusable)
{
	XfdashboardFocusManagerPrivate	*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUS_MANAGER(self), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), FALSE);

	priv=self->priv;

	/* If given focusable widget is in list of registered ones return TRUE */
	if(g_list_find(priv->registeredFocusables, inFocusable)!=NULL) return(TRUE);

	/* If here get here the given focusable widget is not registered */
	return(FALSE);
}

/**
 * xfdashboard_focus_manager_get_targets:
 * @self: A #XfdashboardFocusManager
 * @inTarget: The class name the targets must match
 *
 * Builds the list of possible targets matching the object class name at
 * @inTarget from all registered focusable widgets at focus manager at @self.
 * The order of list begins at the currently focused widget. If the requested
 * target object name is a class name derived from #XfdashboardCore it will be
 * the first element in returned list.
 *
 * The returned list must be freed with g_slist_free_full(list, g_object_unref).
 *
 * Returns: (transfer full) (element-type XfdashboardFocusable):
 *   The list of possible targets
 */
GSList* xfdashboard_focus_manager_get_targets(XfdashboardFocusManager *self, const gchar *inTarget)
{
	XfdashboardFocusManagerPrivate	*priv;
	GList							*focusablesIter;
	GList							*focusablesStartPoint;
	XfdashboardFocusable			*focusable;
	GType							targetType;
	GSList							*targets;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUS_MANAGER(self), NULL);
	g_return_val_if_fail(inTarget && *inTarget, NULL);

	priv=self->priv;
	targetType=G_TYPE_NONE;
	targets=NULL;

	/* Provide backward-compatibility by checking target for old application
	 * type by name (XfdashboardApplication).
	 */
	if(g_strcmp0("XfdashboardApplication", inTarget)==0)
	{
		static gboolean				warnedDeprecation=FALSE;

		if(!warnedDeprecation)
		{
			g_warning("Bindings uses deprecated target 'XfdashboardApplication'. Please update to use target 'XfdashboardCore'.");
			warnedDeprecation=TRUE;
		}

		targetType=XFDASHBOARD_TYPE_CORE;
	}

	/* Get type of target */
	if(targetType==G_TYPE_NONE)
	{
		targetType=g_type_from_name(inTarget);
		if(targetType==G_TYPE_NONE)
		{
			g_warning("Cannot build target list for unknown type %s", inTarget);
			return(NULL);
		}
	}

	/* Check if class name of requested target points to ourselve */
	if(g_type_is_a(G_OBJECT_TYPE(self), targetType))
	{
		targets=g_slist_append(targets, g_object_ref(self));
	}

	/* Check if class name of requested target points to core
	 * and provide backward-compatibility by checking for old
	 * application object by name.
	 */
	if(g_type_is_a(XFDASHBOARD_TYPE_CORE, targetType))
	{
		targets=g_slist_append(targets, g_object_ref(xfdashboard_core_get_default()));
	}

	/* Iterate through list of registered actors and add each one
	 * matching the target class name to the list of targets.
	 * Begin with finding starting point of iteration.
	 */
	focusablesStartPoint=g_list_find(priv->registeredFocusables, priv->currentFocus);
	if(!focusablesStartPoint) focusablesStartPoint=priv->registeredFocusables;

	/* Iterate through list of registered actors beginning at found starting
	 * point of iteration (might be begin of list of registered actors)
	 * and add each actor matching target class name to target list.
	 */
	for(focusablesIter=focusablesStartPoint; focusablesIter; focusablesIter=g_list_next(focusablesIter))
	{
		focusable=(XfdashboardFocusable*)focusablesIter->data;

		/* If focusable can be focused and matches target class name
		 * then add it to target list.
		 */
		if(g_type_is_a(G_OBJECT_TYPE(focusable), targetType))
		{
			targets=g_slist_append(targets, g_object_ref(focusable));
		}
	}

	/* We have to continue search at the beginning of list of registered actors
	 * up to the found starting point of iteration. Add each actor matching
	 * target class name to target list.
	 */
	for(focusablesIter=priv->registeredFocusables; focusablesIter!=focusablesStartPoint; focusablesIter=g_list_next(focusablesIter))
	{
		focusable=(XfdashboardFocusable*)focusablesIter->data;

		/* If focusable can be focused and matches target class name
		 * then add it to target list.
		 */
		if(g_type_is_a(G_OBJECT_TYPE(focusable), targetType))
		{
			targets=g_slist_append(targets, g_object_ref(focusable));
		}
	}

	/* Return list of targets found */
	XFDASHBOARD_DEBUG(self, FOCUS,
						"Target list for target class '%s' has %d entries",
						g_type_name(targetType),
						g_slist_length(targets));

	return(targets);
}

/**
 * xfdashboard_focus_manager_has_focus:
 * @self: A #XfdashboardFocusManager
 * @inFocusable: The focusable widget to check
 *
 * Determines if the focusable widget at @inFocusable of focus manager at @self
 * has currently the focus.
 *
 * Returns: %TRUE if widget has the focus or %FALSE if it has not the focus
 */
gboolean xfdashboard_focus_manager_has_focus(XfdashboardFocusManager *self, XfdashboardFocusable *inFocusable)
{
	XfdashboardFocusManagerPrivate	*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUS_MANAGER(self), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), FALSE);

	priv=self->priv;

	/* Return TRUE if given actor has the focus otherwise return FALSE */
	return(priv->currentFocus==inFocusable ? TRUE : FALSE);
}

/**
 * xfdashboard_focus_manager_get_focus:
 * @self: A #XfdashboardFocusManager
 *
 * Get the focusable widget which has the focus from focus manager at @self.
 *
 * Returns: (transfer none): The focusable widget which has the focus
 */
XfdashboardFocusable* xfdashboard_focus_manager_get_focus(XfdashboardFocusManager *self)
{
	XfdashboardFocusManagerPrivate	*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUS_MANAGER(self), NULL);

	priv=self->priv;

	/* Return found focused focusable widget */
	return(priv->currentFocus);
}

/**
 * xfdashboard_focus_manager_set_focus:
 * @self: A #XfdashboardFocusManager
 * @inFocusable: The focusable widget to give the focus
 *
 * Set the focus to the focusable widget at @inFocusable which has to be
 * registered at focus manager at @self.
 */
void xfdashboard_focus_manager_set_focus(XfdashboardFocusManager *self, XfdashboardFocusable *inFocusable)
{
	XfdashboardFocusManagerPrivate	*priv;
	XfdashboardFocusable			*oldFocusable;

	g_return_if_fail(XFDASHBOARD_IS_FOCUS_MANAGER(self));
	g_return_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable));

	priv=self->priv;
	oldFocusable=NULL;

	/* Check if focusable widget is really registered */
	if(g_list_find(priv->registeredFocusables, inFocusable)==NULL)
	{
		g_warning("Trying to focus an unregistered focusable widget of type %s", G_OBJECT_TYPE_NAME(inFocusable));
		return;
	}

	/* Check if new focusable widget can be focussed. If it cannot be focussed
	 * move focus to next focusable widget. If no focusable widget can be found
	 * do not change focus at all.
	 */
	if(!xfdashboard_focusable_can_focus(inFocusable))
	{
		XfdashboardFocusable		*newFocusable;

		newFocusable=xfdashboard_focus_manager_get_next_focusable(self, inFocusable);
		if(!newFocusable)
		{
			XFDASHBOARD_DEBUG(self, FOCUS,
								"Requested focusable widget '%s' cannot be focused but no other focusable widget was found",
								G_OBJECT_TYPE_NAME(inFocusable));
			return;
		}

		XFDASHBOARD_DEBUG(self, FOCUS,
							"Requested focusable widget '%s' cannot be focused - moving focus to '%s'",
							G_OBJECT_TYPE_NAME(inFocusable),
							newFocusable ? G_OBJECT_TYPE_NAME(newFocusable) : "<nothing>");
		inFocusable=newFocusable;
	}

	/* Do nothing if current focused actor and new one are the same */
	oldFocusable=priv->currentFocus;
	if(oldFocusable==inFocusable)
	{
		XFDASHBOARD_DEBUG(self, FOCUS, "Current focused widget and new one are the same, so do nothing.");
		return;
	}

	/* Unset focus at current focused actor */
	if(priv->currentFocus)
	{
		_xfdashboard_focus_manager_unset_focus_at_focusable(priv->currentFocus);
		priv->currentFocus=NULL;
	}

	/* Set focus to new focusable widget */
	priv->currentFocus=inFocusable;
	_xfdashboard_focus_manager_set_focus_at_focusable(priv->currentFocus);
	XFDASHBOARD_DEBUG(self, FOCUS,
						"Moved focus from '%s' to '%s'",
						oldFocusable ? G_OBJECT_TYPE_NAME(oldFocusable) : "<nothing>",
						G_OBJECT_TYPE_NAME(priv->currentFocus));

	/* Emit signal for changed focus */
	g_signal_emit(self, XfdashboardFocusManagerSignals[SIGNAL_CHANGED], 0, oldFocusable, priv->currentFocus);
}

/**
 * xfdashboard_focus_manager_get_next_focusable:
 * @self: A #XfdashboardFocusManager
 * @inBeginFocusable: The focusable widget to begin lookup at or %NULL
 *
 * Get the next focusable widget after @inBeginFocusable which can be focused
 * from focus manager at @self. If @inBeginFocusable is %NULL it will lookup the
 * first focusable widget in the list of registered focusable widgets which can
 * be focused
 *
 * Returns: (transfer none): The next focusable widget which can be focused
 */
XfdashboardFocusable* xfdashboard_focus_manager_get_next_focusable(XfdashboardFocusManager *self,
																	XfdashboardFocusable *inBeginFocusable)
{
	XfdashboardFocusManagerPrivate	*priv;
	GList							*startIteration;
	GList							*iter;
	XfdashboardFocusable			*focusable;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUS_MANAGER(self), NULL);
	g_return_val_if_fail(!inBeginFocusable || XFDASHBOARD_IS_FOCUSABLE(inBeginFocusable), NULL);

	priv=self->priv;
	startIteration=NULL;

	/* Find starting point of iteration.
	 * If starting focusable widget for search for next focusable widget is NULL
	 * or if it is not registered start search at begin of list of focusable widgets.
	 */
	if(inBeginFocusable) startIteration=g_list_find(priv->registeredFocusables, inBeginFocusable);
	if(startIteration) startIteration=g_list_next(startIteration);
		else startIteration=priv->registeredFocusables;

	/* Iterate through list of registered focusable widgets beginning at
	 * given focusable widget (might be begin of this list) and return
	 * the first focusable widget which can be focused.
	 */
	for(iter=startIteration; iter; iter=g_list_next(iter))
	{
		focusable=(XfdashboardFocusable*)iter->data;

		/* If focusable can be focused then return it */
		if(xfdashboard_focusable_can_focus(focusable)) return(focusable);
	}

	/* If we get here we have to continue search at the beginning of list
	 * of registered focusable widgets. Iterate through list of registered
	 * focusable widgets from the beginning of that list up to the given
	 * focusable widget and return the first focusable widget which is focusable.
	 */
	for(iter=priv->registeredFocusables; iter!=startIteration; iter=g_list_next(iter))
	{
		focusable=(XfdashboardFocusable*)iter->data;

		/* If focusable can be focused then return it */
		if(xfdashboard_focusable_can_focus(focusable)) return(focusable);
	}

	/* If we get here we could not find next focusable widget */
	return(NULL);
}

/**
 * xfdashboard_focus_manager_get_previous_focusable:
 * @self: A #XfdashboardFocusManager
 * @inBeginFocusable: The focusable widget to begin lookup at or %NULL
 *
 * Get the previous focusable widget before @inBeginFocusable which can be
 * focused from focus manager at @self. If @inBeginFocusable is %NULL it will
 * lookup the last focusable widget in the list of registered focusable widgets
 * which can be focused
 *
 * Returns: (transfer none): The previous focusable widget which can be focused
 */
XfdashboardFocusable* xfdashboard_focus_manager_get_previous_focusable(XfdashboardFocusManager *self,
																		XfdashboardFocusable *inBeginFocusable)
{
	XfdashboardFocusManagerPrivate	*priv;
	GList							*startIteration;
	GList							*iter;
	XfdashboardFocusable			*focusable;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUS_MANAGER(self), NULL);
	g_return_val_if_fail(!inBeginFocusable || XFDASHBOARD_IS_FOCUSABLE(inBeginFocusable), NULL);

	priv=self->priv;
	startIteration=NULL;

	/* Find starting point of iteration.
	 * If starting focusable widget for search for next focusable widget is NULL
	 * or if it is not registered start search at begin of list of focusable widgets.
	 */
	if(inBeginFocusable) startIteration=g_list_find(priv->registeredFocusables, inBeginFocusable);
	if(startIteration) startIteration=g_list_previous(startIteration);
		else startIteration=priv->registeredFocusables;

	/* Iterate reverse through list of registered focusable widgets beginning
	 * at given focusable widget (might be begin of this list) and return
	 * the first focusable widget which can be focused.
	 */
	for(iter=startIteration; iter; iter=g_list_previous(iter))
	{
		focusable=(XfdashboardFocusable*)iter->data;

		/* If focusable can be focused then return it */
		if(xfdashboard_focusable_can_focus(focusable)) return(focusable);
	}

	/* If we get here we have to continue search at the end of list
	 * of registered focusable widgets. Iterate reverse through list of
	 * registered focusable widgets from the beginning of that list up
	 * to the given focusable widget and return the first focusable widget
	 * which is focusable.
	 */
	for(iter=g_list_last(priv->registeredFocusables); iter!=startIteration; iter=g_list_previous(iter))
	{
		focusable=(XfdashboardFocusable*)iter->data;

		/* If focusable can be focused then return it */
		if(xfdashboard_focusable_can_focus(focusable)) return(focusable);
	}

	/* If we get here we could not find next focusable widget */
	return(NULL);
}

/**
 * xfdashboard_focus_manager_handle_key_event:
 * @self: A #XfdashboardFocusManager
 * @inFocusable: The focusable widget which should handle the event or %NULL
 * @inController: The #GtkEventControllerKey handling the current key event
 *
 * Determines the action to perform for the key event at @inController with
 * registered source widget @inFocusable at focus manager at @self. If source
 * widget at @inFocusable is %NULL, the widget which has the focus currently
 * will be taken as source widget. The action and the target widget will be
 * looked up from the bindings at #XfdashboardBindingsPool.
 *
 * If a binding could be found, the target widget from binding will be looked
 * up, the action of binding performed at it and its result returned, which is
 * either #GDK_EVENT_PROPAGATE (if it could handle the bound action) or
 * #GDK_EVENT_STOP (if it could not handle the bound action).
 *
 * If no binding was found, the key event at @inController is send to the
 * default event handler of the source widget at @inFocusable and its result is
 * returned, which is either #GDK_EVENT_PROPAGATE (if it handled the key event)
 * or #GDK_EVENT_STOP (if it did not handle the key event).
 *
 * Returns: #GDK_EVENT_STOP if event was handled or #GDK_EVENT_PROPAGATE if the
 *   event was not handled
 */
gboolean xfdashboard_focus_manager_handle_key_event(XfdashboardFocusManager *self,
													XfdashboardFocusable *inFocusable,
													GtkEventControllerKey *inController)
{
	XfdashboardFocusManagerPrivate	*priv;
	GdkEvent						*event;
	XfdashboardBinding				*lookupBinding;
	GSList							*targetFocusables;
	const gchar						*actionFullName;
	gboolean						handled;

	g_return_val_if_fail(XFDASHBOARD_IS_FOCUS_MANAGER(self), GDK_EVENT_PROPAGATE);
	g_return_val_if_fail(!inFocusable || XFDASHBOARD_IS_FOCUSABLE(inFocusable), GDK_EVENT_PROPAGATE);
	g_return_val_if_fail(GTK_IS_EVENT_CONTROLLER_KEY(inController), GDK_EVENT_PROPAGATE);

	priv=self->priv;

	/* If no focusable widget was specified then use current focused actor */
	if(!inFocusable)
	{
		inFocusable=priv->currentFocus;

		/* If still no focusable widget is available we cannot handle event
		 * so let the others try it by propagating event.
		 */
		if(!inFocusable) return(GDK_EVENT_PROPAGATE);
	}

	/* Get a binding instance for event of controller used to lookup registered
	 * bindings.
	 */
	event=gtk_event_controller_get_current_event(GTK_EVENT_CONTROLLER(inController));
	if(!event)
	{
		g_critical("Cannot build binding for key controller event at %s as no event is handled",
					G_OBJECT_TYPE_NAME(self));

		return(GDK_EVENT_PROPAGATE);
	}

	lookupBinding=xfdashboard_binding_new_for_event(event);
	if(!lookupBinding) return(GDK_EVENT_PROPAGATE);

	/* Get targets and action for this event and synthesize event for specified
	 * focusable widget
	 */
	targetFocusables=NULL;
	actionFullName=NULL;
	if(_xfdashboard_focus_manager_get_event_targets_and_action(self, inFocusable, lookupBinding, &targetFocusables, &actionFullName))
	{
		gboolean				eventStatus;
		GSList					*iter;
		GSignalQuery			signalData={ 0, };
		gchar					**splitAction;
		const gchar				*action;
		const gchar				*detail;

		eventStatus=GDK_EVENT_PROPAGATE;
		action=NULL;
		detail=NULL;

		/* Split action into action name and detail */
		splitAction=g_strsplit(actionFullName, "::", 2);
		if(!splitAction || !splitAction[0])
		{
			g_warning("Failed to split action '%s' into name and detail", actionFullName);

			/* Release list of targets to pervent emitting action of binding as
			 * splitting action into name and (maybe) detail failed.
			 */
			g_slist_free_full(targetFocusables, g_object_unref);
			targetFocusables=NULL;
		}
			else
			{
				action=splitAction[0];
				detail=splitAction[1];
			}

		/* Emit action of binding to each actor in target list just build up */
		XFDASHBOARD_DEBUG(self, FOCUS,
							"Target list for action '%s' has %d actors",
							action,
							g_slist_length(targetFocusables));

		for(iter=targetFocusables; iter && eventStatus==GDK_EVENT_PROPAGATE; iter=g_slist_next(iter))
		{
			GObject				*targetObject;
			guint				signalID;

			/* Get target to emit action signal at */
			targetObject=G_OBJECT(iter->data);

			/* Check if target provides action requested as signal */
			signalID=g_signal_lookup(action, G_OBJECT_TYPE(targetObject));
			if(!signalID)
			{
				g_warning("Object type %s does not provide action '%s'",
							G_OBJECT_TYPE_NAME(targetObject),
							action);
				continue;
			}

			/* Query signal for detailed data */
			g_signal_query(signalID, &signalData);

			/* Check if signal is an action signal */
			if(!(signalData.signal_flags & G_SIGNAL_ACTION))
			{
				g_warning("Action '%s' at object type %s is not an action signal.",
							action,
							G_OBJECT_TYPE_NAME(targetObject));
				continue;
			}

			/* If detail was provided in action then check if signal supports
			 * details.
			 */
			if(detail &&
				!(signalData.signal_flags & G_SIGNAL_DETAILED))
			{
				g_warning("Action '%s' at object type %s does not support detail '%s' in action name.",
							action,
							detail,
							G_OBJECT_TYPE_NAME(targetObject));
				continue;
			}

#ifdef DEBUG
			/* In debug mode also check if signal has right signature
			 * to be able to handle this action properly.
			 */
			if(signalID)
			{
				GType				returnValueType=G_TYPE_BOOLEAN;
				GType				parameterTypesSimple[]={ XFDASHBOARD_TYPE_FOCUSABLE, G_TYPE_STRING };
				GType				parameterTypesDetail[]={ XFDASHBOARD_TYPE_FOCUSABLE, G_TYPE_STRING, G_TYPE_STRING };
				guint				parameterCount;
				guint				i;

				/* Check if signal wants the right type of return value */
				if(signalData.return_type!=returnValueType)
				{
					g_critical("Action '%s' at object type %s wants return value of type %s but expected is %s.",
								action,
								G_OBJECT_TYPE_NAME(targetObject),
								g_type_name(signalData.return_type),
								g_type_name(returnValueType));
				}

				/* Check if signals wants right number and types of parameters */
				if(detail) parameterCount=sizeof(parameterTypesDetail)/sizeof(GType);
					else parameterCount=sizeof(parameterTypesSimple)/sizeof(GType);
				if(signalData.n_params!=parameterCount)
				{
					g_critical("Action '%s' at object type %s wants %u parameters but expected are %u.",
								action,
								G_OBJECT_TYPE_NAME(targetObject),
								signalData.n_params,
								parameterCount);
				}

				for(i=0; i<(parameterCount<signalData.n_params ? parameterCount : signalData.n_params); i++)
				{
					if((detail && signalData.param_types[i]!=parameterTypesDetail[i]) ||
						(!detail && signalData.param_types[i]!=parameterTypesSimple[i]))
					{
						g_critical("Action '%s' at object type %s wants type %s at parameter %u but type %s is expected.",
									action,
									G_OBJECT_TYPE_NAME(targetObject),
									g_type_name(signalData.param_types[i]),
									i+1,
									(detail ? g_type_name(parameterTypesDetail[i]) : g_type_name(parameterTypesSimple[i])));
					}
				}
			}
#endif

			/* Emit action signal at target */
			if(detail)
			{
				XFDASHBOARD_DEBUG(self, ACTOR,
									"Emitting action signal '%s' with detail '%s' at focusable widget %s",
									action,
									detail,
									G_OBJECT_TYPE_NAME(targetObject));

				g_signal_emit_by_name(targetObject, action, inFocusable, action, detail, &eventStatus);

				XFDASHBOARD_DEBUG(self, ACTOR,
									"Action signal '%s' with detail '%s' was %s by focusable widget %s",
									action,
									detail,
									eventStatus==GDK_EVENT_STOP ? "handled" : "not handled",
									G_OBJECT_TYPE_NAME(targetObject));
			}
				else
				{
					XFDASHBOARD_DEBUG(self, ACTOR,
										"Emitting action signal '%s' at focusable widget %s",
										action,
										G_OBJECT_TYPE_NAME(targetObject));

					g_signal_emit_by_name(targetObject, action, inFocusable, action, &eventStatus);

					XFDASHBOARD_DEBUG(self, ACTOR,
										"Action signal '%s' was %s by focusable widget %s",
										action,
										eventStatus==GDK_EVENT_STOP ? "handled" : "not handled",
										G_OBJECT_TYPE_NAME(targetObject));
				}
		}

		/* Release allocated resources */
		g_object_unref(lookupBinding);
		lookupBinding=NULL;

		g_strfreev(splitAction);
		g_slist_free_full(targetFocusables, g_object_unref);

		if(eventStatus==GDK_EVENT_STOP) return(GDK_EVENT_STOP);
	}

	/* Release allocated resources */
	if(lookupBinding) g_object_unref(lookupBinding);

	/* Event was not handled so forward key event to focusable widget and return
	 * its result.
	 */
	handled=(gtk_event_controller_key_forward(inController, GTK_WIDGET(inFocusable)));
	return(handled);
}
