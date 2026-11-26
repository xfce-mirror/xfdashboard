/*
 * collapse-box: A collapsable actor for one child widget with capability to
 *               collapse and expand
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
 * SECTION:collapse-box
 * @short_description: A collapsable actor
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardCollapseBox is a collapsable actor for one child with capability
 * to collapse and expand. By default the #XfdashboardCollapseBox is collapsed
 * and expands to the full size of its child if the pointer enters the actor
 * or a child within this actor got the focus. The expand state can be get with
 * xfdashboard_collapse_box_get_collapsed() and set with
 * xfdashboard_collapse_box_set_collapsed().
 *
 * The direction in which the collapse box should expand can be retrieved with
 * xfdashboard_collapse_box_get_collapsed() and set with
 * xfdashboard_collapse_box_set_collapsed(). The collapsed size can be retrieved
 * with xfdashboard_collapse_box_get_collapsed_size() ans set with
 * xfdashboard_collapse_box_set_collapsed_size() and determines the width of the
 * collapse box in collapsed state if the expand direction is horizontal or the
 * height of the collapse box in collapsed state if the expand direction is
 * vertical.
 *
 * Although is it possible to add more than one child widgets, it is designed
 * for only one child widget. Adding more than one will result in unpredictable
 * results. Also setting a layout manager might not work as expected.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/collapse-box.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/core.h>
#include <libxfdashboard/focusable.h>


/* Define this class in GObject system */
struct _XfdashboardCollapseBoxPrivate
{
	/* Properties related */
	gboolean					isCollapsed;
	gint						collapsedSize;
	GtkPositionType				expandDirection;
	gfloat						expandProgress;

	/* Instance related */
	GtkWidget					*child;
	guint						requestModeSignalID;

	XfdashboardFocusManager		*focusManager;
	guint						focusChangedSignalID;

	guint						expandedBy;
};

G_DEFINE_TYPE_WITH_CODE(XfdashboardCollapseBox,
						xfdashboard_collapse_box,
						XFDASHBOARD_TYPE_ACTOR,
						G_ADD_PRIVATE(XfdashboardCollapseBox))

/* Properties */
enum
{
	PROP_0,

	PROP_COLLAPSED,
	PROP_COLLAPSED_SIZE,
	PROP_EXPAND_DIRECTION,
	PROP_EXPAND_PROGRESS,

	PROP_LAST
};

static GParamSpec* XfdashboardCollapseBoxProperties[PROP_LAST]={ 0, };

/* Signals */
enum
{
	SIGNAL_COLLAPSED_CHANGED,

	SIGNAL_LAST
};

static guint XfdashboardCollapseBoxSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Flags of reason for expanded state */
typedef enum /*< skip,prefix=XFDASHBOARD_COLLAPSE_BOX_EXPANDED_BY >*/
{
	XFDASHBOARD_COLLAPSE_BOX_EXPANDED_BY_NONE=0,
	XFDASHBOARD_COLLAPSE_BOX_EXPANDED_BY_POINTER=1 << 0,
	XFDASHBOARD_COLLAPSE_BOX_EXPANDED_BY_FOCUS=1 << 1,
} XfdashboardCollapseBoxExpandedBy;

/* Set a reason flag why collapse box must be expanded */
static void _xfdashboard_collapse_box_set_expand_reason(XfdashboardCollapseBox *self,
														XfdashboardCollapseBoxExpandedBy inReasonFlag)
{
	XfdashboardCollapseBoxPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_COLLAPSE_BOX(self));
	g_return_if_fail(inReasonFlag);

	priv=self->priv;

	/* Set reason flag */
	priv->expandedBy|=inReasonFlag;

	/* Because a reason flag was set, there is at least now a reason to expand
	 * the collapse box.
	 */
	xfdashboard_collapse_box_set_collapsed(self, FALSE);
}

/* Unset a reason flag and no one is left the collapse box must be collapsed */
static void _xfdashboard_collapse_box_unset_expand_reason(XfdashboardCollapseBox *self,
															XfdashboardCollapseBoxExpandedBy inReasonFlag)
{
	XfdashboardCollapseBoxPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_COLLAPSE_BOX(self));
	g_return_if_fail(inReasonFlag);

	priv=self->priv;

	/* Unset reason flag */
	priv->expandedBy=priv->expandedBy & ~inReasonFlag;

	/* If no reason flag is set anymore, the collapse box must be expanded */
	if(!priv->expandedBy)
	{
		xfdashboard_collapse_box_set_collapsed(self, TRUE);
	}
}

/* Request mode of child has changed so we need to apply this new
 * request mode to ourselve for get-preferred-{width,height} functions
 * and allocation function.
 */
static void _xfdashboard_collapse_box_on_child_request_mode_changed(XfdashboardCollapseBox *self,
																	GParamSpec *inSpec,
																	gpointer inUserData)
{
	XfdashboardCollapseBoxPrivate	*priv;
	GtkSizeRequestMode				requestMode;

	g_return_if_fail(XFDASHBOARD_IS_COLLAPSE_BOX(self));
	g_return_if_fail(GTK_IS_WIDGET(inUserData));

	priv=self->priv;

	/* Check if property changed happened at child we remembered */
	g_return_if_fail(GTK_WIDGET(inUserData)==priv->child);

	/* Apply widget's request mode to us */
	requestMode=gtk_widget_get_request_mode(priv->child);
	xfdashboard_actor_set_request_mode(XFDASHBOARD_ACTOR(self), requestMode);
}

/* Focus has been changed. Check if old and new focusable widgets are a (deep)
 * child of this collapse box.
 * If both are children of this collapse box then do nothing because nothing
 * changes and collapse box should be expanded already.
 * If none are children of this collapse box also do nothing and collapse box
 * should be collapsed already.
 * If only one is a child of this collapse box then collapse box if the only
 * child is the widget which lost the focus, otherwise expand collapse box.
 */
static void _xfdashboard_collapse_box_on_focus_changed(XfdashboardCollapseBox *self,
														XfdashboardFocusable *inOldFocusable,
														XfdashboardFocusable *inNewFocusable,
														gpointer inUserData)
{
	gboolean						oldWidgetIsChild;
	gboolean						newWidgetIsChild;

	g_return_if_fail(XFDASHBOARD_IS_COLLAPSE_BOX(self));
	g_return_if_fail(XFDASHBOARD_IS_FOCUSABLE(inOldFocusable) || !inOldFocusable);
	g_return_if_fail(XFDASHBOARD_IS_FOCUSABLE(inNewFocusable) || !inNewFocusable);

	oldWidgetIsChild=FALSE;
	newWidgetIsChild=FALSE;

	/* Determine if old and new focusables are children of this collapse box */
	if(inOldFocusable)
	{
		oldWidgetIsChild=xfdashboard_actor_contains_child(XFDASHBOARD_ACTOR(self),
															GTK_WIDGET(inOldFocusable));
	}

	if(inNewFocusable)
	{
		newWidgetIsChild=xfdashboard_actor_contains_child(XFDASHBOARD_ACTOR(self),
															GTK_WIDGET(inNewFocusable));
	}

	/* Do nothing if both widgets are children of this collapse box */
	if(oldWidgetIsChild==newWidgetIsChild) return;

	/* Collapse box if old widget is the only child of this collapse box ... */
	if(oldWidgetIsChild)
	{
		/* Remove focus as expand reason */
		_xfdashboard_collapse_box_unset_expand_reason(self, XFDASHBOARD_COLLAPSE_BOX_EXPANDED_BY_FOCUS);
	}
		/* ... otherwise expand box if new widget is the only child. */
		else
		{
			/* Add focus as expand reason */
			_xfdashboard_collapse_box_set_expand_reason(self, XFDASHBOARD_COLLAPSE_BOX_EXPANDED_BY_FOCUS);
		}
}


/* IMPLEMENTATION: XfdashboardActor */

/* Pointer device entered this actor */
static void _xfdashboard_collapse_box_enter(XfdashboardActor *inActor)
{
	XfdashboardCollapseBox			*self;

	g_return_if_fail(XFDASHBOARD_IS_COLLAPSE_BOX(inActor));

	self=XFDASHBOARD_COLLAPSE_BOX(inActor);

	/* Add pointer as expand reason */
	_xfdashboard_collapse_box_set_expand_reason(self, XFDASHBOARD_COLLAPSE_BOX_EXPANDED_BY_POINTER);
}

/* Pointer device left this actor */
static void _xfdashboard_collapse_box_leave(XfdashboardActor *inActor)
{
	XfdashboardCollapseBox			*self;

	g_return_if_fail(XFDASHBOARD_IS_COLLAPSE_BOX(inActor));

	self=XFDASHBOARD_COLLAPSE_BOX(inActor);

	/* Remove pointer as expand reason */
	_xfdashboard_collapse_box_unset_expand_reason(self, XFDASHBOARD_COLLAPSE_BOX_EXPANDED_BY_POINTER);
}

/* A widget was added to actor */
static void _xfdashboard_collapse_box_child_added(XfdashboardActor *inActor,
													GtkWidget *inChild)
{
	XfdashboardCollapseBox			*self;
	XfdashboardCollapseBoxPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(inActor));
	g_return_if_fail(GTK_IS_WIDGET(inChild));

	self=XFDASHBOARD_COLLAPSE_BOX(inActor);
	priv=self->priv;

	/* If it is the first widget added then remember it */
	if(!priv->child)
	{
		/* Remember child */
		priv->child=inChild;
		_xfdashboard_collapse_box_on_child_request_mode_changed(self, NULL, priv->child);

		/* Get notified about changed of request-mode of child */
		g_assert(priv->requestModeSignalID==0);
		priv->requestModeSignalID=g_signal_connect_swapped(priv->child,
															"notify::request-mode",
															G_CALLBACK(_xfdashboard_collapse_box_on_child_request_mode_changed),
															self);
	}
		else g_warning("More than one widget was added to %s - results are unexpected", G_OBJECT_TYPE_NAME(self));
}

/* A widget was removed from actor */
static void _xfdashboard_collapse_box_child_removed(XfdashboardActor *inActor,
													GtkWidget *inChild)
{
	XfdashboardCollapseBox			*self;
	XfdashboardCollapseBoxPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(inActor));
	g_return_if_fail(GTK_IS_WIDGET(inChild));

	self=XFDASHBOARD_COLLAPSE_BOX(inActor);
	priv=self->priv;

	/* If the widget to remove is the one we remembered then forget it and all
	 * information about it.
	 */
	if(priv->child==inChild)
	{
		/* Disconnect signal */
		if(priv->requestModeSignalID)
		{
			g_signal_handler_disconnect(priv->child, priv->requestModeSignalID);
			priv->requestModeSignalID=0;
		}

		/* Forget child */
		priv->child=NULL;
	}
	g_assert(priv->requestModeSignalID==0);
}

/* Get preferred width of widget */
static void _xfdashboard_collapse_box_get_preferred_width(XfdashboardActor *inActor,
															gint inHeight,
															gint *outMinimumWidth,
															gint *outNaturalWidth)
{
	XfdashboardCollapseBox			*self;
	XfdashboardCollapseBoxPrivate	*priv;
	gint							minimumSize, naturalSize;

	g_return_if_fail(XFDASHBOARD_IS_COLLAPSE_BOX(inActor));

	self=XFDASHBOARD_COLLAPSE_BOX(inActor);
	priv=self->priv;
	minimumSize=naturalSize=0;

	/* Get sizes of child widget */
	if(priv->child)
	{
		gtk_widget_measure(priv->child, GTK_ORIENTATION_HORIZONTAL, inHeight, &minimumSize, &naturalSize, NULL, NULL);
	}

	/* If widget position is left or right, adjust sizes depending on collapse
	 * progress.
	 */
	if(priv->expandDirection==GTK_POS_LEFT ||
		priv->expandDirection==GTK_POS_RIGHT)
	{
		if(minimumSize>priv->collapsedSize)
		{
			minimumSize=priv->collapsedSize+((minimumSize-priv->collapsedSize)*priv->expandProgress);
		}

		if(naturalSize>priv->collapsedSize)
		{
			naturalSize=priv->collapsedSize+((naturalSize-priv->collapsedSize)*priv->expandProgress);
		}
	}

	/* Store sizes computed */
	if(outMinimumWidth) *outMinimumWidth=minimumSize;
	if(outNaturalWidth) *outNaturalWidth=naturalSize;
}

/* Get preferred height of widget */
static void _xfdashboard_collapse_box_get_preferred_height(XfdashboardActor *inActor,
															gint inWidth,
															gint *outMinimumHeight,
															gint *outNaturalHeight)
{
	XfdashboardCollapseBox			*self;
	XfdashboardCollapseBoxPrivate	*priv;
	gint							minimumSize, naturalSize;

	g_return_if_fail(XFDASHBOARD_IS_COLLAPSE_BOX(inActor));

	self=XFDASHBOARD_COLLAPSE_BOX(inActor);
	priv=self->priv;
	minimumSize=naturalSize=0;

	/* Get sizes of child widget */
	if(priv->child)
	{
		gtk_widget_measure(priv->child, GTK_ORIENTATION_VERTICAL, inWidth, &minimumSize, &naturalSize, NULL, NULL);
	}

	/* If widget position is top or bottom, adjust sizes depending on collapse
	 * progress.
	 */
	if(priv->expandDirection==GTK_POS_TOP ||
		priv->expandDirection==GTK_POS_BOTTOM)
	{
		if(minimumSize>priv->collapsedSize)
		{
			minimumSize=priv->collapsedSize+((minimumSize-priv->collapsedSize)*priv->expandProgress);
		}

		if(naturalSize>priv->collapsedSize)
		{
			naturalSize=priv->collapsedSize+((naturalSize-priv->collapsedSize)*priv->expandProgress);
		}
	}

	/* Store sizes computed */
	if(outMinimumHeight) *outMinimumHeight=minimumSize;
	if(outNaturalHeight) *outNaturalHeight=naturalSize;
}

/* Allocate position and size of widget and its children */
static void _xfdashboard_collapse_box_allocate(XfdashboardActor *inActor,
												const GtkAllocation *inAllocation,
												gint inBaseline)
{
	XfdashboardCollapseBox			*self;
	XfdashboardCollapseBoxPrivate	*priv;
	GtkSizeRequestMode				requestMode;
	GtkAllocation					childAllocation={ 0, };
	GdkRectangle					clip;

	g_return_if_fail(XFDASHBOARD_IS_COLLAPSE_BOX(inActor));
	g_return_if_fail(inAllocation);

	self=XFDASHBOARD_COLLAPSE_BOX(inActor);
	priv=self->priv;

	/* Get allocation for child */
	if(priv->child &&
		gtk_widget_get_visible(priv->child))
	{
		/* Set up width and height of child's allocation */
		requestMode=gtk_widget_get_request_mode(GTK_WIDGET(self));
		if(requestMode==GTK_SIZE_REQUEST_WIDTH_FOR_HEIGHT)
		{
			childAllocation.height=inAllocation->height;
			gtk_widget_measure(priv->child, GTK_ORIENTATION_HORIZONTAL, childAllocation.height, NULL, &childAllocation.width, NULL, NULL);
		}
			else if(requestMode==GTK_SIZE_REQUEST_HEIGHT_FOR_WIDTH)
			{
				childAllocation.width=inAllocation->width;
				gtk_widget_measure(priv->child, GTK_ORIENTATION_VERTICAL, childAllocation.width, NULL, &childAllocation.height, NULL, NULL);
			}
			else
			{
				childAllocation.height=inAllocation->height;
				childAllocation.width=inAllocation->width;
			}

		/* Set up origin of child's allocation and its clip if collapsed */
		childAllocation.x=inAllocation->x;
		childAllocation.y=inAllocation->y;

		clip.x=inAllocation->x;
		clip.y=inAllocation->y;

		if(priv->isCollapsed)
		{
			switch(priv->expandDirection)
			{
				case GTK_POS_LEFT:
					/* Do nothing as origin is already set but set clip */
					clip.width=priv->collapsedSize;
					break;

				case GTK_POS_TOP:
					/* Do nothing as origin is already set but set clip */
					clip.height=priv->collapsedSize;
					break;

				case GTK_POS_RIGHT:
					childAllocation.x-=(childAllocation.width-priv->collapsedSize);
					clip.width=priv->collapsedSize;
					break;

				case GTK_POS_BOTTOM:
					childAllocation.y-=(childAllocation.height-priv->collapsedSize);
					clip.height=priv->collapsedSize;
					break;
			}

			/* Set clip */
			xfdashboard_actor_set_clip(inActor, &clip);
		}
			else
			{
				/* It is expanded, so remove clip */
				xfdashboard_actor_set_clip(inActor, NULL);
			}

		/* Set allocation at child */
		gtk_widget_size_allocate(priv->child, &childAllocation, inBaseline);
	}
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_collapse_box_dispose(GObject *inObject)
{
	XfdashboardCollapseBox			*self=XFDASHBOARD_COLLAPSE_BOX(inObject);
	XfdashboardCollapseBoxPrivate	*priv=self->priv;

	/* Release allocated resources */
	if(priv->child)
	{
		if(priv->requestModeSignalID)
		{
			/* Disconnect signal */
			g_signal_handler_disconnect(priv->child, priv->requestModeSignalID);
			priv->requestModeSignalID=0;
		}

		/* Unremember child */
		priv->child=NULL;
	}

	if(priv->focusManager)
	{
		if(priv->focusChangedSignalID)
		{
			/* Disconnect signal */
			g_signal_handler_disconnect(priv->focusManager, priv->focusChangedSignalID);
			priv->focusChangedSignalID=0;
		}

		/* Unremember focus manager */
		g_object_remove_weak_pointer(G_OBJECT(priv->focusManager), (gpointer)&priv->focusManager);
		priv->focusManager=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_collapse_box_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_collapse_box_set_property(GObject *inObject,
													guint inPropID,
													const GValue *inValue,
													GParamSpec *inSpec)
{
	XfdashboardCollapseBox			*self=XFDASHBOARD_COLLAPSE_BOX(inObject);
	
	switch(inPropID)
	{
		case PROP_COLLAPSED:
			xfdashboard_collapse_box_set_collapsed(self, g_value_get_boolean(inValue));
			break;

		case PROP_COLLAPSED_SIZE:
			xfdashboard_collapse_box_set_collapsed_size(self, g_value_get_int(inValue));
			break;

		case PROP_EXPAND_DIRECTION:
			xfdashboard_collapse_box_set_expand_direction(self, g_value_get_enum(inValue));
			break;

		case PROP_EXPAND_PROGRESS:
			xfdashboard_collapse_box_set_expand_progress(self, g_value_get_float(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_collapse_box_get_property(GObject *inObject,
													guint inPropID,
													GValue *outValue,
													GParamSpec *inSpec)
{
	XfdashboardCollapseBox			*self=XFDASHBOARD_COLLAPSE_BOX(inObject);
	XfdashboardCollapseBoxPrivate	*priv=self->priv;

	switch(inPropID)
	{
		case PROP_COLLAPSED:
			g_value_set_boolean(outValue, priv->isCollapsed);
			break;

		case PROP_COLLAPSED_SIZE:
			g_value_set_int(outValue, priv->collapsedSize);
			break;

		case PROP_EXPAND_DIRECTION:
			g_value_set_enum(outValue, priv->expandDirection);
			break;

		case PROP_EXPAND_PROGRESS:
			g_value_set_float(outValue, priv->expandProgress);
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
static void xfdashboard_collapse_box_class_init(XfdashboardCollapseBoxClass *klass)
{
	XfdashboardActorClass		*actorClass=XFDASHBOARD_ACTOR_CLASS(klass);
	GObjectClass				*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	actorClass->get_preferred_width=_xfdashboard_collapse_box_get_preferred_width;
	actorClass->get_preferred_height=_xfdashboard_collapse_box_get_preferred_height;
	actorClass->allocate=_xfdashboard_collapse_box_allocate;
	actorClass->child_added=_xfdashboard_collapse_box_child_added;
	actorClass->child_removed=_xfdashboard_collapse_box_child_removed;
	actorClass->enter=_xfdashboard_collapse_box_enter;
	actorClass->leave=_xfdashboard_collapse_box_leave;

	gobjectClass->set_property=_xfdashboard_collapse_box_set_property;
	gobjectClass->get_property=_xfdashboard_collapse_box_get_property;
	gobjectClass->dispose=_xfdashboard_collapse_box_dispose;

	/* Define properties */
	/**
	 * XfdashboardCollapseBox:collapsed:
	 *
	 * Determine the collapse state of this widget. If %TRUE it is collapsed,
	 * otherwise it is expanded to preferred size of widget.
	 */
	XfdashboardCollapseBoxProperties[PROP_COLLAPSED]=
		g_param_spec_boolean("collapsed",
								"Collapsed",
								"If TRUE this widget is collapsed otherwise it is expanded to preferred size",
								FALSE,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardCollapseBox:collapsed-size:
	 *
	 * The size in expand direction of this widget in pixels when collapsed.
	 */
	XfdashboardCollapseBoxProperties[PROP_COLLAPSED_SIZE]=
		g_param_spec_int("collapsed-size",
							"Collapsed size",
							"The size of this widget when collapsed",
							0.0f, G_MAXINT,
							0.0f,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardCollapseBox:collapsed-size:
	 *
	 * The size in expand direction of this widget in pixels when collapsed.
	 */
	XfdashboardCollapseBoxProperties[PROP_EXPAND_DIRECTION]=
		g_param_spec_enum("expand-direction",
							"Expand direction",
							"Direction to expand to, i.e. the position of area being visible in collapsed state",
							GTK_TYPE_POSITION_TYPE,
							GTK_POS_LEFT,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardCollapseBox:expand-progress:
	 *
	 * The progress fraction used to animate collapse or expand. The fraction
	 * must be between 0.0 and 1.0 and defines the progress between collapsed
	 * size (fraction of 0.0) and preferred size (fraction of 1.0).
	 */
	XfdashboardCollapseBoxProperties[PROP_EXPAND_PROGRESS]=
		g_param_spec_float("expand-progress",
							"Expand progress",
							"The progress fraction used to animate collapse or expand. The fraction must be between 0.0 and 1.0 and "
								"defines the progress between collapsed size (fraction of 0.0) and preferred size (fraction of 1.0).",
							0.0f, 1.0f,
							0.0f,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardCollapseBoxProperties);

	/* Define stylable properties */
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardCollapseBoxProperties[PROP_COLLAPSED_SIZE]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardCollapseBoxProperties[PROP_EXPAND_DIRECTION]);

	/* Define signals */
	/**
	 * XfdashboardCollapseBox::collapsed-changed:
	 * @self: The #XfdashboardCollapseBox sending this signal
	 * @isCollapsed: %TRUE if widget is collapsed or %FALSE if it is expanded
	 *
	 * Emitted when the collapse state of @self changed. @isCollapse will be
	 * %TRUE if the #XfdashboardCollapseBox is collapsed or %FALSE if it is
	 * expanded.
	 */
	XfdashboardCollapseBoxSignals[SIGNAL_COLLAPSED_CHANGED]=
		g_signal_new("collapsed-changed",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardCollapseBoxClass, collapse_changed),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__BOOLEAN,
						G_TYPE_NONE,
						1,
						G_TYPE_BOOLEAN);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_collapse_box_init(XfdashboardCollapseBox *self)
{
	XfdashboardCollapseBoxPrivate		*priv;

	priv=self->priv=xfdashboard_collapse_box_get_instance_private(self);

	/* Set up default values */
	priv->isCollapsed=TRUE;
	priv->collapsedSize=0;
	priv->expandDirection=GTK_POS_LEFT;
	priv->expandProgress=0.0f;
	priv->child=NULL;
	priv->requestModeSignalID=0;
	priv->focusChangedSignalID=0;
	priv->expandedBy=XFDASHBOARD_COLLAPSE_BOX_EXPANDED_BY_NONE;

	/* Set up widget */
	gtk_widget_set_sensitive(GTK_WIDGET(self), TRUE);

	/* Get focus manager and connect signals */
	priv->focusManager=xfdashboard_core_get_focus_manager();
	if(priv->focusManager)
	{
		/* Add weak reference */
		g_object_add_weak_pointer(G_OBJECT(priv->focusManager), (gpointer)&priv->focusManager);

		/* Connect signals */
		priv->focusChangedSignalID=g_signal_connect_swapped(priv->focusManager,
															"changed",
															G_CALLBACK(_xfdashboard_collapse_box_on_focus_changed),
															self);
	}
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_collapse_box_new:
 *
 * Creates a new collapse box, initially fully expanded.
 *
 * Returns: (transfer full): A newly #XfdashboardActor widget
 */
GtkWidget* xfdashboard_collapse_box_new(void)
{
	return(GTK_WIDGET(g_object_new(XFDASHBOARD_TYPE_COLLAPSE_BOX, NULL)));
}

/**
 * xfdashboard_collapse_box_get_collapsed:
 * @self: A #XfdashboardCollapseBox
 *
 * Determines if @self is collapsed or expanded. It will return %TRUE if it is
 * currently collapsed and %FALSE if it is expanded to full size.
 *
 * Returns: %TRUE if collapsed or %FALSE if expanded
 */
gboolean xfdashboard_collapse_box_get_collapsed(XfdashboardCollapseBox *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_COLLAPSE_BOX(self), FALSE);

	return(self->priv->isCollapsed);
}

/**
 * xfdashboard_collapse_box_set_collapsed:
 * @self: A #XfdashboardCollapseBox
 * @inCollapsed: %TRUE if collapsed or %FALSE if expanded
 *
 * Sets the collapse state of @self. If @inCollapsed is set to %TRUE, it will be
 * collapsed. But if @inCollapsed is set to %FALSE, it will be fully expanded.
 */
void xfdashboard_collapse_box_set_collapsed(XfdashboardCollapseBox *self, gboolean inCollapsed)
{
	XfdashboardCollapseBoxPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_COLLAPSE_BOX(self));

	priv=self->priv;

	/* Only set value if it changes */
	if(inCollapsed!=priv->isCollapsed)
	{
		/* Set new value */
		priv->isCollapsed=inCollapsed;
		priv->expandProgress=(inCollapsed ? 0.0f : 1.0f);
		xfdashboard_actor_queue_resize(GTK_WIDGET(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardCollapseBoxProperties[PROP_COLLAPSED]);

		/* Emit signal */
		g_signal_emit(self, XfdashboardCollapseBoxSignals[SIGNAL_COLLAPSED_CHANGED], 0, priv->isCollapsed);
	}
}

/**
 * xfdashboard_collapse_box_get_expand_direction:
 * @self: A #XfdashboardCollapseBox
 *
 * Retrieves the direction to which @self will expand.
 *
 * Returns: The direction to expand to
 */
GtkPositionType xfdashboard_collapse_box_get_expand_direction(XfdashboardCollapseBox *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_COLLAPSE_BOX(self), GTK_POS_LEFT);

	return(self->priv->expandDirection);
}

/**
 * xfdashboard_collapse_box_set_expand_direction:
 * @self: A #XfdashboardCollapseBox
 * @inDirection: The direction to expand to
 *
 * Sets the direction of @self to expand to @inDirection.
 */
void xfdashboard_collapse_box_set_expand_direction(XfdashboardCollapseBox *self, GtkPositionType inDirection)
{
	XfdashboardCollapseBoxPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_COLLAPSE_BOX(self));
	g_return_if_fail(inDirection<=GTK_POS_BOTTOM);

	priv=self->priv;

	/* Only set value if it changes */
	if(inDirection!=priv->expandDirection)
	{
		/* Set new value */
		priv->expandDirection=inDirection;
		if(priv->isCollapsed) xfdashboard_actor_queue_resize(GTK_WIDGET(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardCollapseBoxProperties[PROP_EXPAND_DIRECTION]);
	}
}

/**
 * xfdashboard_collapse_box_get_collapsed_size:
 * @self: A #XfdashboardCollapseBox
 *
 * Retrieves the size @self when fully collapsed. 
 *
 * Returns: The size in collapsed state
 */
gint xfdashboard_collapse_box_get_collapsed_size(XfdashboardCollapseBox *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_COLLAPSE_BOX(self), FALSE);

	return(self->priv->collapsedSize);
}

/**
 * xfdashboard_collapse_box_set_collapsed_size:
 * @self: A #XfdashboardCollapseBox
 * @inCollapsedSize: The size of widget in collapsed state
 *
 * Sets the size of @self when collapsed. It should be of appropiate size if
 * enter or leave events are used or the pointer will be never inside @self to
 * get notified.
 */
void xfdashboard_collapse_box_set_collapsed_size(XfdashboardCollapseBox *self, gint inCollapsedSize)
{
	XfdashboardCollapseBoxPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_COLLAPSE_BOX(self));
	g_return_if_fail(inCollapsedSize>=0);

	priv=self->priv;

	/* Only set value if it changes */
	if(inCollapsedSize!=priv->collapsedSize)
	{
		/* Set new value */
		priv->collapsedSize=inCollapsedSize;
		if(priv->isCollapsed) xfdashboard_actor_queue_resize(GTK_WIDGET(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardCollapseBoxProperties[PROP_COLLAPSED_SIZE]);
	}
}


/**
 * xfdashboard_collapse_box_get_expand_progress:
 * @self: A #XfdashboardCollapseBox
 *
 * Retrieves the collapsing or expanding progress of @self. The returned value
 * will be between 0.0 for fully collapsed and 1.0 for fully expanded.
 *
 * Returns: The collapsing or expanding progress
 */
gfloat xfdashboard_collapse_box_get_expand_progress(XfdashboardCollapseBox *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_COLLAPSE_BOX(self), FALSE);

	return(self->priv->expandProgress);
}

/**
 * xfdashboard_collapse_box_set_expand_progress:
 * @self: A #XfdashboardCollapseBox
 * @inProgress: The progress between 0.0 and 1.0 of collapsing or expanding state
 *
 * Sets the collapsing or expanding progress of @self. @inProgress must be set
 * between 0.0 for fully collapsed and 1.0 for fully expanded.
 */
void xfdashboard_collapse_box_set_expand_progress(XfdashboardCollapseBox *self, gfloat inProgress)
{
	XfdashboardCollapseBoxPrivate   *priv;

	g_return_if_fail(XFDASHBOARD_IS_COLLAPSE_BOX(self));
	g_return_if_fail(inProgress>=0.0f && inProgress<=1.0f);

	priv=self->priv;

	/* Only set value if it changes */
	if(inProgress!=priv->expandProgress)
	{
		/* Set new value */
		priv->expandProgress=inProgress;
		xfdashboard_actor_queue_resize(GTK_WIDGET(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardCollapseBoxProperties[PROP_EXPAND_PROGRESS]);
	}
}
