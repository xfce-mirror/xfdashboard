/*
 * actor: Abstract base actor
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
 * SECTION:actor
 * @short_description: The base widget class for all other widgets
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardActor is a basic GTK widget class, providing an API which is as
 * much as possible similar to the API of Clutter which should allow an easier
 * migration to GTK4. It also provides API functions not available in GTK4
 * (not in this way at least).
 *
 * Like a #GtkWidget in GTK also a #XfdashboardActor can act like a container
 * with children. Also the common #GtkWidget functions to manage adding and
 * removing other #GtkWidget as children to this actor work, it is advise to use
 * the functions of #XfdashboardActor like xfdashboard_actor_add_child() to add
 * a widget to this actor and xfdashboard_actor_remove_child() to removed a
 * child from this actor, as these ones ensure that the signals ::child-added
 * and ::child-removed are emitted. It is also possible to add a child widget at
 * a given position or before or after a widget.
 *
 * To iterate over all children of a #XfdashboardActor use the GTK functions,
 * i.e. gtk_widget_get_first() etc.
 *
 * All actors (or widgets) subclassed from #XfdashboardActor will have a
 * background and a border which can be enabled and disabled as well as modified
 * in their visual appearance by setting their corresponding properties.
 *
 * Also each actor can have a #XfdashboardContent. A #XfdashboardContent is a
 * delegate object that takes over the painting operations of these actors it is
 * attached to. The #XfdashboardContent painting will be performed on top of the
 * background of #XfdashboardActor and before calling the actor's virtual
 * function #XfdashboardActor.snapshot_children() to paint its children, so the
 * children are always above the content.
 *
 * The position of an actor can be set explicitly by using the functions
 * xfdashboard_actor_set_fixed_x() and xfdashboard_actor_set_fixed_y() whereby
 * the coordinates are relative to the origin of the parent of this actor. Also
 * the size of an actor can be set explicitly by using the functions
 * xfdashboard_actor_set_fixed_width() and xfdashboard_actor_set_fixed_height().
 * If at least one, the position or the size, is set explicitly the actor will
 * not be measured or allocated by a layout manager, see
 * #XfdashboardLayoutManager and xfdashboard_actor_should_layout() will return
 * %FALSE.
 *
 * When subclassing #XfdashboardActor to create a new custom actor, only the
 * virtual functions of #XfdashboardActor should be overwritten and the virtual
 * functions of #GtkWidget should be left untouched or they have to be chained
 * up.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/actor.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/color-content.h>
#include <libxfdashboard/core.h>
#include <libxfdashboard/enums.h>
#include <libxfdashboard/focusable.h>
#include <libxfdashboard/border-content.h>
#include <libxfdashboard/stylable.h>
#include <libxfdashboard/utils.h>
#include <libxfdashboard/debug.h>


/* Define this class in GObject system */
static void _xfdashboard_actor_focusable_iface_init(XfdashboardFocusableInterface *iface);
static void _xfdashboard_actor_stylable_iface_init(XfdashboardStylableInterface *iface);

struct _XfdashboardActorPrivate
{
	/* Properties related */
	GtkSizeRequestMode					requestMode;

	XfdashboardLayoutManager			*layoutManager;
	XfdashboardContent					*content;

	gint								padding[4];

	graphene_rect_t						clip;

	XfdashboardContentFitting			contentFitting;
	gfloat								contentAlignX;
	gfloat								contentAlignY;

	/* Instance related */
	XfdashboardActorBackgroundType		backgroundType;
	XfdashboardContent					*background;
	XfdashboardContent					*border;

	gboolean							isInSnapshot;
	guint								queuedRedrawID;

	gboolean							isInAllocation;
	gboolean							fixedPositionSet;
	gint								fixedX;
	gint								fixedY;
	gboolean							fixedSizeSet;
	gint								fixedWidth;
	gint								fixedHeight;
	GtkAllocation						lastAllocation;
	guint								queuedResizeID;

	GList								*actions;

	gboolean							hasClip;
};

G_DEFINE_TYPE_WITH_CODE(XfdashboardActor,
						xfdashboard_actor,
						GTK_TYPE_WIDGET,
						G_ADD_PRIVATE(XfdashboardActor)
						G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_FOCUSABLE, _xfdashboard_actor_focusable_iface_init)
						G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_STYLABLE, _xfdashboard_actor_stylable_iface_init))

/* Properties */
enum
{
	PROP_0,

	PROP_REQUEST_MODE,

	PROP_LAYOUT_MANAGER,
	PROP_CONTENT,

	PROP_FIXED_POSITION_SET,
	PROP_FIXED_X,
	PROP_FIXED_Y,

	PROP_FIXED_SIZE_SET,
	PROP_FIXED_WIDTH,
	PROP_FIXED_HEIGHT,

	PROP_X_ALIGN,
	PROP_Y_ALIGN,

	PROP_X_EXPAND,
	PROP_Y_EXPAND,

	PROP_PADDING,
	PROP_PADDING_LEFT,
	PROP_PADDING_RIGHT,
	PROP_PADDING_TOP,
	PROP_PADDING_BOTTOM,

	PROP_CLIP,

	/* Background/border content */
	PROP_BACKGROUND_TYPE,
	PROP_CORNERS,
	PROP_CORNERS_RADIUS,
	PROP_BACKGROUND_COLOR,
	PROP_BACKGROUND_CORNERS,
	PROP_BACKGROUND_CORNERS_RADIUS,
	PROP_BORDER_COLOR,
	PROP_BORDER_WIDTH,
	PROP_BORDER_BORDERS,
	PROP_BORDER_CORNERS,
	PROP_BORDER_CORNERS_RADIUS,

	/* Content related */
	PROP_CONTENT_FITTING,
	PROP_CONTENT_X_ALIGN,
	PROP_CONTENT_Y_ALIGN,

	/* Overriden properties of interface: XfdashboardStylable */
	PROP_STYLE_CLASSES,
	PROP_STYLE_PSEUDO_CLASSES,

	PROP_LAST
};

static GParamSpec* XfdashboardActorProperties[PROP_LAST]={ 0, };

/* Signals */
enum
{
	SIGNAL_CHILD_ADDED,
	SIGNAL_CHILD_REMOVED,

	SIGNAL_ENTER,
	SIGNAL_LEAVE,

	SIGNAL_LAST
};

static guint XfdashboardActorSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

static XfdashboardGradientColor	*_xfdashboard_actor_background_fill_color_default=NULL;
static XfdashboardGradientColor	*_xfdashboard_actor_background_border_color_default=NULL;

#define XFDASHBOARD_ACTOR_WARN_NOT_IMPLEMENTED(self, vfunc)           \
	g_warning("Object of type %s does not implement required virtual function XfdashboardActor::%s", \
				G_OBJECT_TYPE_NAME(self), \
				vfunc);

/* The tick callback to queue a (re)draw of this widget */
static gboolean _xfdashboard_actor_queue_redraw_tick_callback(GtkWidget *inWidget,
																GdkFrameClock *inFrameClock,
																gpointer inUserData)
{
	XfdashboardActor				*self;
	XfdashboardActorPrivate			*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(inWidget), G_SOURCE_REMOVE);

	self=XFDASHBOARD_ACTOR(inWidget);
	priv=self->priv;

	/* Queue a draw of this widget to get it redrawn */
	gtk_widget_queue_draw(inWidget);

	/* Clear source ID of this tick callback as queue job is done and we will
	 * return G_SOURCE_REMOVE to get this callback removed.
	 */
	priv->queuedRedrawID=0;

	/* Return G_SOURCE_REMOVE to get this callback removed */
	return(G_SOURCE_REMOVE);
}

/* The tick callback to queue a resize of this widget */
static gboolean _xfdashboard_actor_queue_resize_tick_callback(GtkWidget *inWidget,
																GdkFrameClock *inFrameClock,
																gpointer inUserData)
{
	XfdashboardActor				*self;
	XfdashboardActorPrivate			*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(inWidget), G_SOURCE_REMOVE);

	self=XFDASHBOARD_ACTOR(inWidget);
	priv=self->priv;

	/* Queue a resize of this widget to get it redrawn */
	gtk_widget_queue_resize(inWidget);

	/* Clear source ID of this tick callback as queue job is done and we will
	 * return G_SOURCE_REMOVE to get this callback removed.
	 */
	priv->queuedResizeID=0;

	/* Return G_SOURCE_REMOVE to get this callback removed */
	return(G_SOURCE_REMOVE);
}

/* Content was invalidated */
static void _xfdashboard_actor_on_content_invalidated(XfdashboardActor *self, gpointer inUserData)
{
	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));

	/* Queue redraw of actor */
	xfdashboard_actor_queue_redraw(GTK_WIDGET(self));
}

/* Layouting of children at actor has changed */
static void _xfdashboard_actor_on_layout_changed(XfdashboardActor *self, gpointer inUserData)
{
	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));

	/* Queue resize of actor if it is mapped */
	if(gtk_widget_get_mapped(GTK_WIDGET(self)))
	{
		xfdashboard_actor_queue_resize(GTK_WIDGET(self));
	}
}

/* The layout manager at actor has changed */
static void _xfdashboard_actor_on_layout_manager_property_changed(GObject* inObject,
																	GParamSpec* inParamSpec,
																	gpointer inUserData)
{
	XfdashboardActor			*self;
	XfdashboardActorPrivate		*priv;
	GtkLayoutManager			*layoutManager;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(inObject));
	g_return_if_fail(G_IS_PARAM_SPEC(inParamSpec));

	self=XFDASHBOARD_ACTOR(inObject);
	priv=self->priv;

	/* Check if actor has a GTK layout manager set and print critical warning */
	layoutManager=gtk_widget_get_layout_manager(GTK_WIDGET(self));

	if(layoutManager)
	{
		if(priv->layoutManager)
		{
			g_critical("GTK layout manager %s was set at actor %s so actor's layout manager %s will not be used anymore",
						G_OBJECT_TYPE_NAME(layoutManager),
						G_OBJECT_TYPE_NAME(inObject),
						G_OBJECT_TYPE_NAME(priv->layoutManager));
		}

		g_critical("GTK layout manager %s was set at actor %s so allocation of children may not behave as expected",
					G_OBJECT_TYPE_NAME(layoutManager),
					G_OBJECT_TYPE_NAME(inObject));
	}
}

/* the parent of an observed child has changed */
static void _xfdashboard_actor_on_parent_property_changed(GObject* inObject,
															GParamSpec* inParamSpec,
															gpointer inUserData)
{
	XfdashboardActor			*self;
	GtkWidget					*child;
	GtkWidget					*parent;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(inObject));
	g_return_if_fail(G_IS_PARAM_SPEC(inParamSpec));

	self=XFDASHBOARD_ACTOR(inObject);
	child=GTK_WIDGET(inUserData);

	/* Get new parent of child whose parent has changed */
	parent=gtk_widget_get_parent(child);

	/* If child has no parent anymore or a new parent but it is not this actor,
	 * then the child was removed.
	 */
	if(!parent || parent!=GTK_WIDGET(self))
	{
		/* First remove this signal handler from child as it is not our child
		 * anymore.
		 */
		g_signal_handlers_disconnect_by_func(child, _xfdashboard_actor_on_parent_property_changed, self);

		/* Emit signal that child was removed */
		g_signal_emit(self, XfdashboardActorSignals[SIGNAL_CHILD_REMOVED], 0, child);
	}
		/* Otherwise the child was added */
		else
		{
			/* Emit signal that child was added */
			g_signal_emit(self, XfdashboardActorSignals[SIGNAL_CHILD_ADDED], 0, child);
		}
}

/* Pointer entered actor */
static void _xfdashboard_actor_on_motion_enter(XfdashboardActor *self,
												gdouble inPointerX,
												gdouble inPointerY,
												gpointer inUserData)
{
	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(GTK_IS_EVENT_CONTROLLER_MOTION(inUserData));

	/* Add pseudo-class ":hover" because pointer entered actor */
	xfdashboard_stylable_add_pseudo_class(XFDASHBOARD_STYLABLE(self), "hover");

	/* Emit signal "enter" */
	g_signal_emit(self, XfdashboardActorSignals[SIGNAL_ENTER], 0);
}

/* Pointer left actor */
static void _xfdashboard_actor_on_motion_leave(XfdashboardActor *self,
												gpointer inUserData)
{
	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(GTK_IS_EVENT_CONTROLLER_MOTION(inUserData));

	/* Remove pseudo-class ":hover" because pointer left actor */
	xfdashboard_stylable_remove_pseudo_class(XFDASHBOARD_STYLABLE(self), "hover");

	/* Emit signal "leave" */
	g_signal_emit(self, XfdashboardActorSignals[SIGNAL_LEAVE], 0);
}

/* Set background content features from background type */
static void _xfdashboard_actor_set_background_type(XfdashboardActor *self, XfdashboardActorBackgroundType inType)
{
	XfdashboardActorPrivate			*priv;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));

	priv=self->priv;

	/* Set value if changed */
	if(priv->backgroundType!=inType)
	{
		/* Set value */
		priv->backgroundType=inType;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_BACKGROUND_TYPE]);

		/* Queue redraw of container */
		xfdashboard_actor_queue_redraw(GTK_WIDGET(self));
	}
}

/* Prepares an action for removal from list of actions of actor. Data is the
 * action and user data is the actor.
 */
static void _xfdashboard_actor_prepare_removal_action(gpointer inData, gpointer inUserData)
{
	XfdashboardActor				*self;
	XfdashboardAction				*action;
	XfdashboardActionClass			*actionClass;
	GtkWidget						*boundWidget;

	g_return_if_fail(XFDASHBOARD_IS_ACTION(inData));
	g_return_if_fail(XFDASHBOARD_IS_ACTOR(inUserData));

	self=XFDASHBOARD_ACTOR(inUserData);
	action=XFDASHBOARD_ACTION(inData);

	/* Show warning if action is not bound to this widget */
	boundWidget=xfdashboard_action_get_widget(action);
	if(boundWidget!=GTK_WIDGET(self))
	{
		g_warning("The action of type '%s' should be removed from widget '%s' but is attached to widget '%s'",
					G_OBJECT_TYPE_NAME(self),
					gtk_widget_get_name(GTK_WIDGET(self)) ? gtk_widget_get_name(GTK_WIDGET(self)) : G_OBJECT_TYPE_NAME(self),
					gtk_widget_get_name(boundWidget) ? gtk_widget_get_name(boundWidget) : G_OBJECT_TYPE_NAME(boundWidget));
	}

	/* Unbind action */
	actionClass=XFDASHBOARD_ACTION_GET_CLASS(action);
	if(actionClass->set_widget)
	{
		(actionClass->set_widget)(action, NULL);
	}

	/* Release taken reference on action */
	g_object_unref(action);
}

/* The default implementation to allocate position and size of children */
static void _xfdashboard_actor_real_allocate(XfdashboardActor *self,
												const GtkAllocation *inAllocation,
												gint inBaseline)
{
	GtkWidget					*child;
	XfdashboardActor		 	*childActor;
	GtkAllocation				childAllocation;
	GtkRequisition				childMinSize, childNaturalSize;
	gint						baseline;
	graphene_rect_t				childBounds;
	gint						marginLeft, marginRight;
	gint						marginTop, marginBottom;
	GtkTextDirection			direction;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(inBaseline>=-1);

	/* Iterate through children and set their allocation */
	for(child=gtk_widget_get_first_child(GTK_WIDGET(self)); child; child=gtk_widget_get_next_sibling(child))
	{
		/* Skip widgets excluded from measuring and allocation */
		if(!xfdashboard_actor_should_layout(child)) continue;

		/* Child is not an actor but a usual Gtk+ widget. So handle it beginning
		 * with getting the preferred size of widget.
		 */
		gtk_widget_get_preferred_size(child, &childMinSize, &childNaturalSize);

		/* Get margins of widget */
		direction=gtk_widget_get_direction(child);
		if(direction==GTK_TEXT_DIR_NONE) direction=gtk_widget_get_default_direction();
		if(direction==GTK_TEXT_DIR_LTR)
		{
			marginLeft=gtk_widget_get_margin_start(child);
			marginRight=gtk_widget_get_margin_end(child);
		}
			else
			{
				marginLeft=gtk_widget_get_margin_end(child);
				marginRight=gtk_widget_get_margin_start(child);
			}

		marginTop=gtk_widget_get_margin_top(child);
		marginBottom=gtk_widget_get_margin_bottom(child);

		/* Get position from computed bounds which is the content area of the
		 * widget. The content area does not include margins, so we have to
		 * adjust the position and size by the margin at each side of child.
		 * If determining the computed bounds (content area) fails or returns
		 * a position and size of zero, we assume that this child has not got
		 * any allocation yet and we set the initial position to top-left margin
		 * and size to the preferred natural size.
		 */
		if(!gtk_widget_compute_bounds(child, GTK_WIDGET(self), &childBounds) ||
			(childBounds.origin.x==0 &&
				childBounds.origin.y==0 &&
				childBounds.size.width==0 &&
				childBounds.size.height==0))
		{
			graphene_rect_init(&childBounds,
								marginLeft, marginTop,
								childNaturalSize.width, childNaturalSize.height);
		}

		/* Adjust position and size by margin at each side of child */
		childBounds.origin.x-=marginLeft;
		childBounds.size.width+=(marginLeft+marginRight);

		childBounds.origin.y-=marginTop;
		childBounds.size.height+=(marginTop+marginBottom);

		/* GTK+4 ensures a minimum allocation of 0x0. So if we get such
		 * an allocation from the child we interpret this that the child
		 * has no allocation at all and we use the preferred minimum
		 * size of child we have got by gtk_widget_get_preferred_size().
		 */
		if(childBounds.size.width<=0 && childBounds.size.height<=0)
		{
			childBounds.size.width=MIN(childNaturalSize.width, inAllocation->width-childBounds.origin.x);
			childBounds.size.width=MAX(childBounds.size.width, childMinSize.width);
			childBounds.size.width=MAX(childBounds.size.width, 0);

			childBounds.size.height=MIN(childNaturalSize.height, inAllocation->height-childBounds.origin.y);
			childBounds.size.height=MAX(childBounds.size.height, childMinSize.height);
			childBounds.size.height=MAX(childBounds.size.height, 0);
		}

		/* Respect expand flags */
		if(gtk_widget_compute_expand(child, GTK_ORIENTATION_HORIZONTAL))
		{
			childBounds.size.width=inAllocation->width-childBounds.origin.x;
		}

		if(gtk_widget_compute_expand(child, GTK_ORIENTATION_VERTICAL))
		{
			childBounds.size.height=inAllocation->height-childBounds.origin.y;
		}

		/* Apply child's (maybe new) allocation */
		baseline=gtk_widget_get_baseline(child);

		childAllocation.x=childBounds.origin.x;
		childAllocation.y=childBounds.origin.y;
		childAllocation.width=childBounds.size.width;
		childAllocation.height=childBounds.size.height;

		gtk_widget_size_allocate(child, &childAllocation, baseline);

		/* If child is an actor, remember the allocation as last one */
		if(XFDASHBOARD_IS_ACTOR(child))
		{
			childActor=XFDASHBOARD_ACTOR(child);

			childActor->priv->lastAllocation=childAllocation;
		}
	}
}

/* The default implementation to snapshot the children of this widget */
static void _xfdashboard_actor_real_snapshot_children(XfdashboardActor *self,
														GtkSnapshot *inSnapshot)
{
	GtkWidget		*widget;
	GtkWidget		*child;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(GTK_IS_SNAPSHOT(inSnapshot));

	/* Iterate through children and snapshot them */
	widget=GTK_WIDGET(self);
	for(child=gtk_widget_get_first_child(widget); child; child=gtk_widget_get_next_sibling(child))
	{
		gtk_widget_snapshot_child(widget, child, inSnapshot);
	}
}

/* The default implementation to determine minimum and natural widths */
static void _xfdashboard_actor_real_get_preferred_width(XfdashboardActor *self,
														gint inForHeight,
														gint *outMinWidth,
														gint *outNaturalWidth)
{
	GtkWidgetClass				*widgetClass;
	gint						minimum;
	gint						natural;
	gint						minimumBaseline;
	gint						naturalBaseline;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(inForHeight>=-1);

	minimum=0;
	natural=0;
	minimumBaseline=-1;
	naturalBaseline=-1;

	/* Get parent class to use its virtual functions */
	widgetClass=GTK_WIDGET_CLASS(xfdashboard_actor_parent_class);

	/* Call measure function of GtkWidget to get minimum and natural sizes */
	if(widgetClass->measure)
	{
		widgetClass->measure(GTK_WIDGET(self),
								GTK_ORIENTATION_HORIZONTAL,
								inForHeight,
								&minimum,
								&natural,
								&minimumBaseline,
								&naturalBaseline);
	}

	/* Set minimum and natural sizes */
	if(outMinWidth) *outMinWidth=minimum;
	if(outNaturalWidth) *outNaturalWidth=natural;
}

/* The default implementation to determine minimum and natural heights */
static void _xfdashboard_actor_real_get_preferred_height(XfdashboardActor *self,
															gint inForWidth,
															gint *outMinHeight,
															gint *outNaturalHeight)
{
	GtkLayoutManager			*layoutManager;
	GtkWidgetClass				*widgetClass;
	gint						minimum;
	gint						natural;
	gint						minimumBaseline;
	gint						naturalBaseline;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(inForWidth>=-1);

	minimum=0;
	natural=0;
	minimumBaseline=-1;
	naturalBaseline=-1;

	/* If widget has a layout manager, ask the layout manager for the preferred
	 * height of this widget.
	 */
	layoutManager=gtk_widget_get_layout_manager(GTK_WIDGET(self));
	if(layoutManager)
	{
		gtk_layout_manager_measure(layoutManager,
									GTK_WIDGET(self),
									GTK_ORIENTATION_VERTICAL,
									inForWidth,
									&minimum,
									&natural,
									&minimumBaseline,
									&naturalBaseline);
	}
		/* If widget has not layout manager, call the virtual "measure" function
		 * of parent class.
		 */
		else
		{
			/* Get parent class to use its virtual functions */
			widgetClass=GTK_WIDGET_CLASS(xfdashboard_actor_parent_class);

			/* Call measure function of GtkWidget to get minimum and natural sizes */
			if(widgetClass->measure)
			{
				widgetClass->measure(GTK_WIDGET(self),
										GTK_ORIENTATION_VERTICAL,
										inForWidth,
										&minimum,
										&natural,
										&minimumBaseline,
										&naturalBaseline);
			}
		}

	/* Set minimum and natural sizes */
	if(outMinHeight) *outMinHeight=minimum;
	if(outNaturalHeight) *outNaturalHeight=natural;
}

/* Add a widget to this actor before the requested sibling (if provided) */
static void _xfdashboard_actor_insert_widget_before_internal(XfdashboardActor *self,
																GtkWidget *inChild,
																GtkWidget *inBeforeSibling)
{
	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(GTK_IS_WIDGET(inChild));
	g_return_if_fail(!inBeforeSibling || GTK_IS_WIDGET(inBeforeSibling));

	/* Check if sibling is a direct child of actor, if set */
	if(inBeforeSibling && gtk_widget_get_parent(inBeforeSibling)!=GTK_WIDGET(self))
	{
		g_warning("Cannot add widget %s to %s because it should be inserted before %s which is already added to %s",
					G_OBJECT_TYPE_NAME(inChild),
					G_OBJECT_TYPE_NAME(self),
					G_OBJECT_TYPE_NAME(inBeforeSibling),
					G_OBJECT_TYPE_NAME(gtk_widget_get_parent(inBeforeSibling)));
		return;
	}

	/* Connect now to property changed signal to get notified when the parent
	 * at the child changes. Will be used to emit the signals "child-added" or
	 * "child-removed" if needed.
	 */
	g_signal_connect_swapped(inChild,
								"notify::parent",
								G_CALLBACK(_xfdashboard_actor_on_parent_property_changed),
								self);

	/* Insert the child in widget list now. If the child is new to this actor
	 * the property changed signal handler for "parent" should be called and
	 * handle the emission of "child-added" or "child-removed" if needed.
	 */
	gtk_widget_insert_before(inChild, GTK_WIDGET(self), inBeforeSibling);
}

/* Add a widget to this actor after the requested sibling (if provided) */
static void _xfdashboard_actor_insert_widget_after_internal(XfdashboardActor *self,
																GtkWidget *inChild,
																GtkWidget *inAfterSibling)
{
	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(GTK_IS_WIDGET(inChild));
	g_return_if_fail(!inAfterSibling || GTK_IS_WIDGET(inAfterSibling));

	/* Check if sibling is a direct child of actor, if set */
	if(inAfterSibling && gtk_widget_get_parent(inAfterSibling)!=GTK_WIDGET(self))
	{
		g_warning("Cannot add widget %s to %s because it should be inserted after %s which is already added to %s",
					G_OBJECT_TYPE_NAME(inChild),
					G_OBJECT_TYPE_NAME(self),
					G_OBJECT_TYPE_NAME(inAfterSibling),
					G_OBJECT_TYPE_NAME(gtk_widget_get_parent(inAfterSibling)));
		return;
	}

	/* Connect now to property changed signal to get notified when the parent
	 * at the child changes. Will be used to emit the signals "child-added" or
	 * "child-removed" if needed.
	 */
	g_signal_connect_swapped(inChild,
								"notify::parent",
								G_CALLBACK(_xfdashboard_actor_on_parent_property_changed),
								self);

	/* Insert the child in widget list now. If the child is new to this actor
	 * the property changed signal handler for "parent" should be called and
	 * handle the emission of "child-added" or "child-removed" if needed.
	 */
	gtk_widget_insert_after(inChild, GTK_WIDGET(self), inAfterSibling);
}



/* IMPLEMENTATION: Interface XfdashboardFocusable */

/* Check if actor can get focus */
static gboolean _xfdashboard_actor_focusable_can_focus(XfdashboardFocusable *inFocusable)
{
	g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(inFocusable), FALSE);

	/* This actor can only be focused if it is mapped, visible and reactive */
	if(gtk_widget_get_mapped(GTK_WIDGET(inFocusable)) &&
		gtk_widget_is_visible(GTK_WIDGET(inFocusable)) &&
		gtk_widget_get_sensitive(GTK_WIDGET(inFocusable)))
	{
		return(TRUE);
	}

	/* If we get here, it does not fulfill the requirements to get focus */
	return(FALSE);
}

/* Interface initialization
 * Set up default functions
 */
static void _xfdashboard_actor_focusable_iface_init(XfdashboardFocusableInterface *iface)
{
	iface->can_focus=_xfdashboard_actor_focusable_can_focus;
}


/* IMPLEMENTATION: Interface XfdashboardStylable */

/* Interface initialization
 * Set up default functions
 */
static void _xfdashboard_actor_stylable_iface_init(XfdashboardStylableInterface *iface)
{
}


/* IMPLEMENTATION: GtkWidget */

/* Implementation of virtual function "get_request_mode" */
static GtkSizeRequestMode _xfdashboard_actor_get_request_mode(GtkWidget *inWidget)
{
	XfdashboardActor			*self;
	XfdashboardActorPrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(inWidget), GTK_SIZE_REQUEST_HEIGHT_FOR_WIDTH);

	self=XFDASHBOARD_ACTOR(inWidget);
	priv=self->priv;

	/* Return constant size if actor has fixed position or size */
	if(priv->fixedPositionSet ||
		priv->fixedSizeSet)
	{
		return(GTK_SIZE_REQUEST_CONSTANT_SIZE);
	}

	/* Return request mode set at actor */
	return(self->priv->requestMode);
}

/* Implementation of virtual function "measure" which is called only if widget
 * does not use any layout manager.
 */
static void _xfdashboard_actor_measure(GtkWidget *inWidget,
										GtkOrientation inOrientation,
										gint inForSize,
										gint *outMinimumSize,
										gint *outNaturalSize,
										gint *outMinimumBaseline,
										gint *outNaturalBaseline)
{
	XfdashboardActor				*self;
	XfdashboardActorPrivate			*priv;
	XfdashboardActorClass			*klass;
	XfdashboardLayoutManagerClass	*layoutClass;
	GtkWidgetClass					*widgetClass;
	gint							minimum;
	gint							natural;
	gint							minimumBaseline;
	gint							naturalBaseline;
	gint							padding;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(inWidget));
	g_return_if_fail(inForSize>=-1);

	self=XFDASHBOARD_ACTOR(inWidget);
	priv=self->priv;
	klass=XFDASHBOARD_ACTOR_GET_CLASS(self);
	minimum=0;
	natural=0;
	minimumBaseline=-1;
	naturalBaseline=-1;

	/* If a specific size is provided, i.e. inForSize is not -1, then we have
	 * to remove the padding in its orientation, i.e. the opposite orientation
	 * as requested.
	 */
	if(inForSize>-1)
	{
		/* If requested orientation is vertical, then remove horizotal padding
		 * from requested size. Otherwise the orientation is horizontal and we
		 * have to remove the vertical padding.
		 */
		if(inOrientation==GTK_ORIENTATION_VERTICAL)
		{
			inForSize-=priv->padding[GTK_POS_LEFT]+priv->padding[GTK_POS_RIGHT];
		}
			else
			{
				inForSize-=priv->padding[GTK_POS_TOP]+priv->padding[GTK_POS_BOTTOM];
			}

		/* If requested size is lower than the padding to remove, the adjusted
		 * requested size will be lower than zero and we will not ask for the
		 * size correctly anymore as value of -1 (and below) will ask for an
		 * unrestricted size. So keep at minimum value of zero.
		 */
		inForSize=MAX(inForSize, 0);
	}

	/* If a layout manager derived from our layout manager base class is set,
	 * ask layout manager for minimum and natural sizes.
	 */
	if(priv->layoutManager)
	{
		/* Get layout manager class */
		layoutClass=XFDASHBOARD_LAYOUT_MANAGER_GET_CLASS(priv->layoutManager);

		/* Depending on orientation call get_preferred_width or
		 * get_preferred_height to retrieve the minimum and natural sizes of
		 * requested orientation for provided size in opposize orientation.
		 */
		if(inOrientation==GTK_ORIENTATION_VERTICAL &&
			layoutClass->get_preferred_height)
		{
			layoutClass->get_preferred_height(priv->layoutManager,
												GTK_WIDGET(self),
												inForSize,
												&minimum,
												&natural);
		}
			else if(inOrientation==GTK_ORIENTATION_HORIZONTAL &&
					layoutClass->get_preferred_width)
			{
				layoutClass->get_preferred_width(priv->layoutManager,
													GTK_WIDGET(self),
													inForSize,
													&minimum,
													&natural);
			}
			else
			{
				/* Get parent class to use its virtual functions because the
				 * layout manager class does not provide get_preferred_width and
				 * get_preferred_height virtual function.
				 */
				widgetClass=GTK_WIDGET_CLASS(xfdashboard_actor_parent_class);

				/* Call measure function of GtkWidget to get minimum and natural
				 * sizes.
				 */
				widgetClass->measure(inWidget,
										inOrientation,
										inForSize,
										&minimum,
										&natural,
										&minimumBaseline,
										&naturalBaseline);
			}
	}
		/* Otherwise ask the widget for minimum and natural sizes */
		else
		{
			/* Depending on orientation call get_preferred_width or
			 * get_preferred_height to retrieve the minimum and natural sizes of
			 * requested orientation for provided size in opposize orientation.
			 */
			if(inOrientation==GTK_ORIENTATION_VERTICAL &&
				klass->get_preferred_height)
			{
				klass->get_preferred_height(self,
											inForSize,
											&minimum,
											&natural);
			}
				else if(inOrientation==GTK_ORIENTATION_HORIZONTAL &&
						klass->get_preferred_width)
				{
					klass->get_preferred_width(self,
												inForSize,
												&minimum,
												&natural);
				}
				else
				{
					/* Get parent class to use its virtual functions because
					 * this class does not provide get_preferred_width and
					 * get_preferred_height virtual function.
					 */
					widgetClass=GTK_WIDGET_CLASS(xfdashboard_actor_parent_class);

					/* Call measure function of GtkWidget to get minimum and
					 * natural sizes.
					 */
					widgetClass->measure(inWidget,
											inOrientation,
											inForSize,
											&minimum,
											&natural,
											&minimumBaseline,
											&naturalBaseline);
				}
		}

	/* Add padding to sizes */
	if(inOrientation==GTK_ORIENTATION_VERTICAL)
	{
		padding=priv->padding[GTK_POS_TOP]+priv->padding[GTK_POS_BOTTOM];
	}
		else
		{
			padding=priv->padding[GTK_POS_LEFT]+priv->padding[GTK_POS_RIGHT];
		}

	minimum+=padding;
	natural+=padding;

	/* Set minimum and natural sizes */
	if(outMinimumSize) *outMinimumSize=minimum;
	if(outNaturalSize) *outNaturalSize=natural;
	if(outMinimumBaseline) *outMinimumBaseline=minimumBaseline;
	if(outNaturalBaseline) *outNaturalBaseline=naturalBaseline;
}

/* Allocate position and size of children which is called only if widget does
 * not use any layout manager.
 */
static void _xfdashboard_actor_size_allocate(GtkWidget *inWidget,
												gint inWidth,
												gint inHeight,
												gint inBaseline)
{
	XfdashboardActor				*self;
	XfdashboardActorPrivate			*priv;
	XfdashboardActorClass			*klass;
	XfdashboardLayoutManagerClass	*layoutClass;
	GtkAllocation					allocation;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(inWidget));
	g_return_if_fail(inWidth>=0);
	g_return_if_fail(inHeight>=0);
	g_return_if_fail(inBaseline>=-1);

	self=XFDASHBOARD_ACTOR(inWidget);
	priv=self->priv;
	klass=XFDASHBOARD_ACTOR_GET_CLASS(self);

	/* Set flag that is widget is going to be allocated now */
	priv->isInAllocation=TRUE;

	/* Allocation position and size of children within padded area */
	if(klass->allocate)
	{
		GtkWidget					*child;
		XfdashboardActor			*childActor;
		GtkRequisition				childNaturalSize;
		gint						childBaseline;
		GtkAllocation				childAllocation;

		/* Set up allocation by adjusting position and size by padding */
		allocation.x=priv->padding[GTK_POS_LEFT];
		allocation.y=priv->padding[GTK_POS_TOP];
		allocation.width=MAX(0, inWidth-priv->padding[GTK_POS_LEFT]-priv->padding[GTK_POS_RIGHT]);
		allocation.height=MAX(0, inHeight-priv->padding[GTK_POS_TOP]-priv->padding[GTK_POS_BOTTOM]);

		/* Allocation position and size of layoutable children */
		if(priv->layoutManager)
		{
			/* Get layout manager class */
			layoutClass=XFDASHBOARD_LAYOUT_MANAGER_GET_CLASS(priv->layoutManager);

			/* Allocate position and size of children by layout manager */
			layoutClass->allocate(priv->layoutManager,
									GTK_WIDGET(self),
									&allocation,
									inBaseline);
		}
			else
			{
				/* Allocate position and size of children by actor's allocation
				 * implementation.
				 */
				klass->allocate(self, &allocation, inBaseline);
			}

		/* Now handle the actors with fixed position or fixed sizes */
		for(child=gtk_widget_get_first_child(inWidget); child; child=gtk_widget_get_next_sibling(child))
		{
			/* Skip children which are not an actor */
			if(!XFDASHBOARD_IS_ACTOR(child)) continue;

			/* Skip children which should be layouted by GTK and that is the
			 * reason why we call gtk_widget_should_layout() here instead of
			 * xfdashboard_actor_should_layout().
			 */
			if(!gtk_widget_should_layout(child)) continue;

			/* Get child actor */
			childActor=XFDASHBOARD_ACTOR(child);

			/* Check if actor has fixed position or size and reuse its last
			 * allocation.
			 */
			if(childActor->priv->fixedPositionSet ||
				childActor->priv->fixedSizeSet)
			{
				/* Get last allocation. If no allocation was set yet, reset
				 * position to upper-left and initialize width and height with
				 * it preferred size.
				 */
				childAllocation=childActor->priv->lastAllocation;
				if(childAllocation.width<0 && childAllocation.height<0)
				{
					gtk_widget_get_preferred_size(child, NULL, &childNaturalSize);

					childAllocation.x=0;
					childAllocation.y=0;
					childAllocation.width=childNaturalSize.width;
					childAllocation.height=childNaturalSize.height;
				}

				/* If actor has fixed position, copy them */
				if(childActor->priv->fixedPositionSet)
				{
					childAllocation.x=childActor->priv->fixedX;
					childAllocation.y=childActor->priv->fixedY;
				}

				/* If actor has fixed size, copy them */
				if(childActor->priv->fixedSizeSet)
				{
					childAllocation.width=childActor->priv->fixedWidth;
					childAllocation.height=childActor->priv->fixedHeight;
				}

				/* Apply actor's (maybe new) allocation */
				childBaseline=gtk_widget_get_baseline(child);
				gtk_widget_size_allocate(child, &childAllocation, childBaseline);

				/* Remember (maybe new) allocation as last allocation */
				childActor->priv->lastAllocation=childAllocation;
			}
		}
	}

	/* Unset flag that is widget is being allocated as it is done now */
	priv->isInAllocation=FALSE;
}

/* Snapshot this widget, i.e. create render nodes for widget */
static void _xfdashboard_actor_snapshot(GtkWidget *inWidget,
										GtkSnapshot *inSnapshot)
{
	XfdashboardActor					*self;
	XfdashboardActorPrivate				*priv;
	XfdashboardActorClass				*klass;
	gint								w, h;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(inWidget));
	g_return_if_fail(GTK_IS_SNAPSHOT(inSnapshot));

	self=XFDASHBOARD_ACTOR(inWidget);
	priv=self->priv;

	/* Get size of widget */
	w=gtk_widget_get_width(inWidget);
	h=gtk_widget_get_height(inWidget);

	/* Set flag that is widget is going to be snapshotted now */
	priv->isInSnapshot=TRUE;

	/* If a clip is set, push snapshot */
	if(priv->hasClip)
	{
      gtk_snapshot_push_clip(inSnapshot, &priv->clip);
	}

	/* Snapshot background content first if requested */
	if((priv->backgroundType & XFDASHBOARD_ACTOR_BACKGROUND_TYPE_FILL) &&
		G_LIKELY(priv->background) &&
		w>0 && h>0)
	{
		/* Create render nodes for background content */
		xfdashboard_content_draw(priv->background, w, h, inSnapshot);
	}

	/* Draw content if set */
	if(priv->content &&
		w>0 && h>0)
	{
		GtkSnapshot					*contentSnapshot;
		GskRenderNode				*contentNode;
		gint						contentSnapshotPushes;
		gint						contentWidth, contentHeight;
		graphene_rect_t				contentAllocation;
		gfloat						contentAlignX, contentAlignY;

		/* Get alignment for content currently set at this actor into a
		 * temporary variable as it might be temporarily changed, depending on
		 * content fitting mode.
		 */
		contentAlignX=priv->contentAlignX;
		contentAlignY=priv->contentAlignY;

		/* Create a new snapshot only to render the content into. Afterwards
		 * it will be freed but its render nodes retrieved to appends them to
		 * the "real" snapshot passed to this function.
		 */
		contentSnapshot=gtk_snapshot_new();
		contentSnapshotPushes=0;

		/* Content must fit into allocation, so calculate scaling of content */
		if(xfdashboard_content_get_preferred_size(priv->content, w, h, &contentWidth, &contentHeight))
		{
			gfloat					contentRatio;
			graphene_rect_t			repeatAllocation;

			/* Set up content allocation */
			contentAllocation.origin.x=0.0f;
			contentAllocation.origin.y=0.0f;
			contentAllocation.size.width=contentWidth;
			contentAllocation.size.height=contentHeight;

			/* Apply transformation to content depending on selected fitting */
			switch(priv->contentFitting)
			{
				case XFDASHBOARD_CONTENT_FITTING_KEEP:
					/* We should keep the actual size and aspect ratio of image,
					 * so do nothing.
					 */
					break;

				case XFDASHBOARD_CONTENT_FITTING_CONTAIN:
					/* Scale down proportional until entire content fits into
					 * allocation.
					 */
					contentRatio=(contentAllocation.size.width/contentAllocation.size.height);
					contentAllocation.size.width=MIN(contentRatio*h, w);
					contentAllocation.size.height=contentAllocation.size.width/contentRatio;
					break;

				case XFDASHBOARD_CONTENT_FITTING_COVER:
					/* Scale down proportional until smallest side of content
					 * fits into allocation.
					 */
					contentRatio=(contentAllocation.size.width/contentAllocation.size.height);
					contentAllocation.size.width=MAX(contentRatio*h, w);
					contentAllocation.size.height=contentAllocation.size.width/contentRatio;
					break;

				case XFDASHBOARD_CONTENT_FITTING_STRETCH:
					/* Stretch content to fit entirely into allocation */
					contentAllocation.size.width=w;
					contentAllocation.size.height=h;
					break;

				case XFDASHBOARD_CONTENT_FITTING_REPEAT_X:
				case XFDASHBOARD_CONTENT_FITTING_REPEAT_Y:
				case XFDASHBOARD_CONTENT_FITTING_REPEAT_XY:
					/* Depending on requested repetition, set up allocation */
					repeatAllocation.origin.x=0;
					repeatAllocation.origin.y=0;

					if(priv->contentFitting==XFDASHBOARD_CONTENT_FITTING_REPEAT_X ||
						priv->contentFitting==XFDASHBOARD_CONTENT_FITTING_REPEAT_XY)
					{
						repeatAllocation.size.width=w;
						contentAlignX=0;
					}
						else
						{
							repeatAllocation.size.width=contentWidth;
						}

					if(priv->contentFitting==XFDASHBOARD_CONTENT_FITTING_REPEAT_Y ||
						priv->contentFitting==XFDASHBOARD_CONTENT_FITTING_REPEAT_XY)
					{
						repeatAllocation.size.height=h;
						contentAlignY=0;
					}
						else
						{
							repeatAllocation.size.height=contentHeight;
						}

					/* Set repeat information at snapshot for content */
					contentAllocation.origin.x=(w-contentAllocation.size.width)*contentAlignX;
					contentAllocation.origin.y=(h-contentAllocation.size.height)*contentAlignY;
					repeatAllocation.origin.x=(w-repeatAllocation.size.width)*contentAlignX;
					repeatAllocation.origin.y=(h-repeatAllocation.size.height)*contentAlignY;

					gtk_snapshot_push_repeat(contentSnapshot, &repeatAllocation, &contentAllocation);

					/* Setting repeat is a push, we need to pop, so count it */
					contentSnapshotPushes++;
					break;

				default:
					XFDASHBOARD_DEBUG(self, ACTOR,
										"Cannot fit content into actor with unknown mode %d, will stretch content instead",
										priv->contentFitting);
					contentAllocation.size.width=w;
					contentAllocation.size.height=h;
					break;
			}

			/* Calculate position content depending on it size and alignment */
			contentAllocation.origin.x=(w-contentAllocation.size.width)*contentAlignX;
			contentAllocation.origin.y=(h-contentAllocation.size.height)*contentAlignY;
		}
			/* If content has no preferred size, we should respect, apply the
			 * entire size of actor.
			 */
			else
			{
				contentAllocation.origin.x=0;
				contentAllocation.origin.y=0;
				contentAllocation.size.width=w;
				contentAllocation.size.height=h;
			}

		/* Draw content into snapshot created only for this content */
		gtk_snapshot_translate(contentSnapshot, &contentAllocation.origin);
		xfdashboard_content_draw(priv->content, contentAllocation.size.width, contentAllocation.size.height, contentSnapshot);

		/* Restore and free snapshot for this content but retrieve its render
		 * nodes to append them to the "real" snapshot passed to this function.
		 */
		while(contentSnapshotPushes>0)
		{
			gtk_snapshot_pop(contentSnapshot);
			contentSnapshotPushes--;
		}

		contentNode=gtk_snapshot_free_to_node(contentSnapshot);

		/* If we got render nodes, appends them to "real" snapshot passed to
		 * this function but check if clipping is needed.
		 */
		if(contentNode)
		{
			/* Determine if clipping is needed, then push clip, append render
			 * ndode and pop clip on "real" snapshot passed to this function.
			 */
			if(contentAllocation.origin.x<0 ||
				contentAllocation.origin.y<0 ||
				contentAllocation.size.width>w ||
				contentAllocation.size.height>h)
			{
				graphene_rect_t			clipBounds;

				/* Set clip bounds */
				clipBounds.origin.x=0;
				clipBounds.origin.y=0;
				clipBounds.size.width=w;
				clipBounds.size.height=h;

				gtk_snapshot_push_clip(inSnapshot, &clipBounds);

				/* Append render nodes */
				gtk_snapshot_append_node(inSnapshot, contentNode);

				/* Unset clip bounds */
				gtk_snapshot_pop(inSnapshot);
			}
				/* If no clipping is needed, just append the render nodes */
				else
				{
					gtk_snapshot_append_node(inSnapshot, contentNode);
				}

			/* Release render nodes */
			gsk_render_node_unref(contentNode);
		}
	}

	/* Call virtual function to snapshot the children */
	klass=XFDASHBOARD_ACTOR_GET_CLASS(self);
	if(klass->snapshot_children)
	{
		klass->snapshot_children(self, inSnapshot);
	}

	/* Snapshot border content last if requested */
	if((priv->backgroundType & XFDASHBOARD_ACTOR_BACKGROUND_TYPE_BORDER) &&
		G_LIKELY(priv->border) &&
		w>0 && h>0)
	{
		/* Create render nodes for background content */
		xfdashboard_content_draw(priv->border, w, h, inSnapshot);
	}

	/* If a clip is set, pop snapshot */
	if(priv->hasClip)
	{
		gtk_snapshot_pop(inSnapshot);
	}

	/* Unset flag that is widget is be snapshotted as it is done now */
	priv->isInSnapshot=FALSE;
}


/* IMPLEMENTATION: GObject */

/* This object was constructed */
static void _xfdashboard_actor_constructed(GObject *inObject)
{
	/* Chain up to call default constructed function first */
	G_OBJECT_CLASS(xfdashboard_actor_parent_class)->constructed(inObject);

	/* Invalidate stylable object to ensure private data is created and signals
	 * are connected.
	 */
	xfdashboard_stylable_invalidate(XFDASHBOARD_STYLABLE(inObject));
}


/* Dispose this object */
static void _xfdashboard_actor_dispose(GObject *inObject)
{
	XfdashboardActor			*self=XFDASHBOARD_ACTOR(inObject);
	XfdashboardActorPrivate		*priv=self->priv;

	/* Release allocated resources */
	if(priv->actions)
	{
		g_list_foreach(priv->actions, _xfdashboard_actor_prepare_removal_action, self);
		g_list_free(priv->actions);
		priv->actions=NULL;
	}

	if(priv->queuedRedrawID)
	{
		gtk_widget_remove_tick_callback(GTK_WIDGET(self), priv->queuedRedrawID);
		priv->queuedRedrawID=0;
	}

	if(priv->queuedResizeID)
	{
		gtk_widget_remove_tick_callback(GTK_WIDGET(self), priv->queuedResizeID);
		priv->queuedResizeID=0;
	}

	if(priv->content)
	{
		/* Disconnect signal handler */
		g_signal_handlers_disconnect_by_func(priv->content,
												G_CALLBACK(_xfdashboard_actor_on_content_invalidated),
												self);

		/* Detach from content */
		g_signal_emit_by_name(priv->content, "detached", self);

		/* Release content */
		g_object_unref(priv->content);
		priv->content=NULL;
	}

	if(priv->background)
	{
		/* Disconnect signal handler */
		g_signal_handlers_disconnect_by_func(priv->background,
												G_CALLBACK(_xfdashboard_actor_on_content_invalidated),
												self);

		/* Detach from content */
		g_signal_emit_by_name(priv->background, "detached", self);

		/* Release content */
		g_object_unref(priv->background);
		priv->background=NULL;
	}

	if(priv->border)
	{
		/* Disconnect signal handler */
		g_signal_handlers_disconnect_by_func(priv->border,
												G_CALLBACK(_xfdashboard_actor_on_content_invalidated),
												self);

		/* Detach from content */
		g_signal_emit_by_name(priv->border, "detached", self);

		/* Release content */
		g_object_unref(priv->border);
		priv->border=NULL;
	}

	/* Remove all children added to this actor */
	xfdashboard_actor_remove_all_children(self);

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_actor_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_actor_set_property(GObject *inObject,
											guint inPropID,
											const GValue *inValue,
											GParamSpec *inSpec)
{
	XfdashboardActor			*self=XFDASHBOARD_ACTOR(inObject);

	switch(inPropID)
	{
		case PROP_REQUEST_MODE:
			xfdashboard_actor_set_request_mode(self, g_value_get_enum(inValue));
			break;

		case PROP_LAYOUT_MANAGER:
			xfdashboard_actor_set_layout_manager(self, g_value_get_object(inValue));
			break;

		case PROP_CONTENT:
			xfdashboard_actor_set_content(self, g_value_get_object(inValue));
			break;

		case PROP_X_ALIGN:
			gtk_widget_set_halign(GTK_WIDGET(self), g_value_get_enum(inValue));
			break;

		case PROP_Y_ALIGN:
			gtk_widget_set_valign(GTK_WIDGET(self), g_value_get_enum(inValue));
			break;

		case PROP_X_EXPAND:
			gtk_widget_set_hexpand(GTK_WIDGET(self), g_value_get_boolean(inValue));
			break;

		case PROP_Y_EXPAND:
			gtk_widget_set_vexpand(GTK_WIDGET(self), g_value_get_boolean(inValue));
			break;

		case PROP_PADDING:
			xfdashboard_actor_set_padding(self, g_value_get_int(inValue));
			break;

		case PROP_PADDING_LEFT:
			xfdashboard_actor_set_padding_left(self, g_value_get_int(inValue));
			break;

		case PROP_PADDING_RIGHT:
			xfdashboard_actor_set_padding_right(self, g_value_get_int(inValue));
			break;

		case PROP_PADDING_TOP:
			xfdashboard_actor_set_padding_top(self, g_value_get_int(inValue));
			break;

		case PROP_PADDING_BOTTOM:
			xfdashboard_actor_set_padding_bottom(self, g_value_get_int(inValue));
			break;

		/* Background/border content */
		case PROP_BACKGROUND_TYPE:
			_xfdashboard_actor_set_background_type(self, g_value_get_flags(inValue));
			break;

		case PROP_CORNERS:
			g_object_set_property(G_OBJECT(self->priv->background), "corners", inValue);
			g_object_set_property(G_OBJECT(self->priv->border), "corners", inValue);
			g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_CORNERS]);
			break;

		case PROP_CORNERS_RADIUS:
			g_object_set_property(G_OBJECT(self->priv->background), "corners-radius", inValue);
			g_object_set_property(G_OBJECT(self->priv->border), "corners-radius", inValue);
			g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_CORNERS_RADIUS]);
			break;

		case PROP_BACKGROUND_COLOR:
			g_object_set_property(G_OBJECT(self->priv->background), "color", inValue);
			g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_BACKGROUND_COLOR]);
			break;

		case PROP_BACKGROUND_CORNERS:
			g_object_set_property(G_OBJECT(self->priv->background), "corners", inValue);
			g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_BACKGROUND_CORNERS]);
			break;

		case PROP_BACKGROUND_CORNERS_RADIUS:
			g_object_set_property(G_OBJECT(self->priv->background), "corners-radius", inValue);
			g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_BACKGROUND_CORNERS_RADIUS]);
			break;

		case PROP_BORDER_COLOR:
			g_object_set_property(G_OBJECT(self->priv->border), "color", inValue);
			g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_BORDER_COLOR]);
			break;

		case PROP_BORDER_WIDTH:
			g_object_set_property(G_OBJECT(self->priv->border), "width", inValue);
			g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_BORDER_WIDTH]);
			break;

		case PROP_BORDER_BORDERS:
			g_object_set_property(G_OBJECT(self->priv->border), "borders", inValue);
			g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_BORDER_BORDERS]);
			break;

		case PROP_BORDER_CORNERS:
			g_object_set_property(G_OBJECT(self->priv->border), "corners", inValue);
			g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_BORDER_CORNERS]);
			break;

		case PROP_BORDER_CORNERS_RADIUS:
			g_object_set_property(G_OBJECT(self->priv->border), "corners-radius", inValue);
			g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_BORDER_CORNERS_RADIUS]);
			break;

		/* Content related */
		case PROP_CONTENT_FITTING:
			xfdashboard_actor_set_content_fitting(self, g_value_get_enum(inValue));
			break;

		case PROP_CONTENT_X_ALIGN:
			xfdashboard_actor_set_content_x_align(self, g_value_get_float(inValue));
			break;

		case PROP_CONTENT_Y_ALIGN:
			xfdashboard_actor_set_content_y_align(self, g_value_get_float(inValue));
			break;

		/* Overriden properties of interface: XfdashboardStylable */
		case PROP_STYLE_CLASSES:
			xfdashboard_stylable_set_classes(XFDASHBOARD_STYLABLE(self),
												g_value_get_string(inValue));
			break;

		case PROP_STYLE_PSEUDO_CLASSES:
			xfdashboard_stylable_set_pseudo_classes(XFDASHBOARD_STYLABLE(self),
													g_value_get_string(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_actor_get_property(GObject *inObject,
											guint inPropID,
											GValue *outValue,
											GParamSpec *inSpec)
{
	XfdashboardActor			*self=XFDASHBOARD_ACTOR(inObject);
	XfdashboardActorPrivate		*priv=self->priv;

	switch(inPropID)
	{
		case PROP_REQUEST_MODE:
			g_value_set_enum(outValue, priv->requestMode);
			break;

		case PROP_LAYOUT_MANAGER:
			g_value_set_object(outValue, priv->layoutManager);
			break;

		case PROP_CONTENT:
			g_value_set_object(outValue, priv->content);
			break;

		case PROP_X_ALIGN:
			g_value_set_enum(outValue, gtk_widget_get_halign(GTK_WIDGET(self)));
			break;

		case PROP_Y_ALIGN:
			g_value_set_enum(outValue, gtk_widget_get_valign(GTK_WIDGET(self)));
			break;

		case PROP_X_EXPAND:
			g_value_set_boolean(outValue, gtk_widget_get_hexpand(GTK_WIDGET(self)));
			break;

		case PROP_Y_EXPAND:
			g_value_set_boolean(outValue, gtk_widget_get_vexpand(GTK_WIDGET(self)));
			break;

		case PROP_PADDING_LEFT:
			g_value_set_int(outValue, priv->padding[GTK_POS_LEFT]);
			break;

		case PROP_PADDING_RIGHT:
			g_value_set_int(outValue, priv->padding[GTK_POS_RIGHT]);
			break;

		case PROP_PADDING_TOP:
			g_value_set_int(outValue, priv->padding[GTK_POS_TOP]);
			break;

		case PROP_PADDING_BOTTOM:
			g_value_set_int(outValue, priv->padding[GTK_POS_BOTTOM]);
			break;

		/* Background/border content */
		case PROP_BACKGROUND_TYPE:
			g_value_set_flags(outValue, priv->backgroundType);
			break;

		case PROP_BACKGROUND_COLOR:
			g_object_get_property(G_OBJECT(priv->background), "color", outValue);
			break;

		case PROP_BACKGROUND_CORNERS:
			g_object_get_property(G_OBJECT(priv->background), "corners", outValue);
			break;

		case PROP_BACKGROUND_CORNERS_RADIUS:
			g_object_get_property(G_OBJECT(priv->background), "corners-radius", outValue);
			break;

		case PROP_BORDER_COLOR:
			g_object_get_property(G_OBJECT(priv->border), "color", outValue);
			break;

		case PROP_BORDER_WIDTH:
			g_object_get_property(G_OBJECT(priv->border), "width", outValue);
			break;

		case PROP_BORDER_BORDERS:
			g_object_get_property(G_OBJECT(priv->border), "borders", outValue);
			break;

		case PROP_BORDER_CORNERS:
			g_object_get_property(G_OBJECT(priv->border), "corners", outValue);
			break;

		case PROP_BORDER_CORNERS_RADIUS:
			g_object_get_property(G_OBJECT(priv->border), "corners-radius", outValue);
			break;

		/* Content related */
		case PROP_CONTENT_FITTING:
			g_value_set_enum(outValue, priv->contentFitting);
			break;

		case PROP_CONTENT_X_ALIGN:
			g_value_set_float(outValue, priv->contentAlignX);
			break;

		case PROP_CONTENT_Y_ALIGN:
			g_value_set_float(outValue, priv->contentAlignY);
			break;

		/* Overriden properties of interface: XfdashboardStylable */
		case PROP_STYLE_CLASSES:
			g_value_set_string(outValue, xfdashboard_stylable_get_classes(XFDASHBOARD_STYLABLE(inObject)));
			break;

		case PROP_STYLE_PSEUDO_CLASSES:
			g_value_set_string(outValue, xfdashboard_stylable_get_pseudo_classes(XFDASHBOARD_STYLABLE(inObject)));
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
void xfdashboard_actor_class_init(XfdashboardActorClass *klass)
{
	GtkWidgetClass					*widgetClass=GTK_WIDGET_CLASS(klass);
	GObjectClass					*gobjectClass=G_OBJECT_CLASS(klass);
	XfdashboardStylableInterface	*stylableIface;

	/* Set up default value for param spec */
	if(G_UNLIKELY(!_xfdashboard_actor_background_fill_color_default))
	{
		_xfdashboard_actor_background_fill_color_default=xfdashboard_gradient_color_from_string("solid black");
	}

	if(G_UNLIKELY(!_xfdashboard_actor_background_border_color_default))
	{
		_xfdashboard_actor_background_border_color_default=xfdashboard_gradient_color_from_string("solid white");
	}

	/* Get interface class of XfdashboardStylable */
	stylableIface=g_type_default_interface_ref(XFDASHBOARD_TYPE_STYLABLE);

	/* Override functions */
	klass->allocate=_xfdashboard_actor_real_allocate;
	klass->get_preferred_width=_xfdashboard_actor_real_get_preferred_width;
	klass->get_preferred_height=_xfdashboard_actor_real_get_preferred_height;
	klass->snapshot_children=_xfdashboard_actor_real_snapshot_children;

	widgetClass->get_request_mode=_xfdashboard_actor_get_request_mode;
	widgetClass->measure=_xfdashboard_actor_measure;
	widgetClass->size_allocate=_xfdashboard_actor_size_allocate;
	widgetClass->snapshot=_xfdashboard_actor_snapshot;

	gobjectClass->constructed=_xfdashboard_actor_constructed;
	gobjectClass->dispose=_xfdashboard_actor_dispose;
	gobjectClass->set_property=_xfdashboard_actor_set_property;
	gobjectClass->get_property=_xfdashboard_actor_get_property;

	/* Define properties */
	/**
	 * XfdashboardActor:request-mode:
	 *
	 * Request mode for the #XfdashboardActor. The request mode determines the
	 * type of geometry management used by the actor, either height for width
	 * (the default) or width for height.
	 */
	XfdashboardActorProperties[PROP_REQUEST_MODE]=
		g_param_spec_enum("request-mode",
							"Request Mode",
							"The actor’s request mode",
							GTK_TYPE_SIZE_REQUEST_MODE,
							GTK_SIZE_REQUEST_HEIGHT_FOR_WIDTH,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	* XfdashboardActor:layout-manager:
	*
	* The #XfdashboardLayoutManager instance to use to compute the preferred
	* size of the widget, and allocate its children.
	*/
	XfdashboardActorProperties[PROP_LAYOUT_MANAGER]=
		g_param_spec_object("layout-manager",
							"Layout manager",
							"The layout manager used to layout children of the widget",
							XFDASHBOARD_TYPE_LAYOUT_MANAGER,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

	/**
	 * XfdashboardActor:content:
	 *
	 * The #XfdashboardContent implementation that controls the content of the
	 * widget.
	 */
	XfdashboardActorProperties[PROP_CONTENT]=
		g_param_spec_object("content",
							"Content",
							"Delegate object for drawing content of widget",
							XFDASHBOARD_TYPE_CONTENT,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);


	/**
	* XfdashboardActor:fixed-position-set:
	*
	* This flag controls whether the #XfdashboardActor:fixed-x and
	* #XfdashboardActor:fixed-y properties are used
	*/
	XfdashboardActorProperties[PROP_FIXED_POSITION_SET] =
		g_param_spec_boolean("fixed-position-set",
								"Fixed position set",
								"Whether to use fixed positioning for the actor",
								FALSE,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

	/**
	 * XfdashboardActor:fixed-x:
	 *
	 * The fixed X position of the actor in pixels.
	 *
	 * Sets the X-coordinate of fixed position of this actor. Writing this
	 * property sets #XfdashboardActor:fixed-position-set property as well, as
	 * a side effect.
	 */
	XfdashboardActorProperties[PROP_FIXED_X] =
		g_param_spec_int("fixed-x",
							"Fixed X",
							"Forced X position of the actor",
							-G_MAXINT, G_MAXINT,
							0,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

	/**
	 * XfdashboardActor:fixed-y:
	 *
	 * The fixed Y position of the actor in pixels.
	 *
	 * Sets the Y-coordinate of fixed position of this actor. Writing this
	 * property sets #XfdashboardActor:fixed-position-set property as well, as
	 * a side effect.
	 */
	XfdashboardActorProperties[PROP_FIXED_Y] =
		g_param_spec_int("fixed-y",
							"Fixed Y",
							"Forced Y position of the actor",
							-G_MAXINT, G_MAXINT,
							0,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);


	/**
	* XfdashboardActor:fixed-size-set:
	*
	* This flag controls whether the #XfdashboardActor:fixed-width and
	* #XfdashboardActor:fixed-height properties are used
	*/
	XfdashboardActorProperties[PROP_FIXED_SIZE_SET] =
		g_param_spec_boolean("fixed-size-set",
								"Fixed size set",
								"Whether to use fixed size for the actor",
								FALSE,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

	/**
	 * XfdashboardActor:fixed-width:
	 *
	 * The fixed width of the actor in pixels.
	 *
	 * Sets the width of fixed size of this actor. Writing this property sets
	 * #XfdashboardActor:fixed-size-set property as well, as a side effect.
	 */
	XfdashboardActorProperties[PROP_FIXED_WIDTH] =
		g_param_spec_int("fixed-width",
							"Fixed width",
							"Forced width of the actor",
							0, G_MAXINT,
							0,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

	/**
	 * XfdashboardActor:fixed-height:
	 *
	 * The fixed height of the actor in pixels.
	 *
	 * Sets the height of fixed size of this actor. Writing this property sets
	 * #XfdashboardActor:fixed-size-set property as well, as a side effect.
	 */
	XfdashboardActorProperties[PROP_FIXED_HEIGHT] =
		g_param_spec_int("fixed-height",
							"Fixed height",
							"Forced height of the actor",
							0, G_MAXINT,
							0,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

	/**
	 * XfdashboardActor:x-align:
	 *
	 * How to distribute horizontal space if widget gets extra space, see
	 * #GtkAlign. This property is just an alias for #GtkWidget:halign.
	 */
	XfdashboardActorProperties[PROP_X_ALIGN]=
		g_param_spec_override("x-align",
								g_object_class_find_property(gobjectClass, "halign"));

	/**
	 * XfdashboardActor:y-align:
	 *
	 * How to distribute vertical space if widget gets extra space, see
	 * #GtkAlign. This property is just an alias for #GtkWidget:valign.
	 */
	XfdashboardActorProperties[PROP_Y_ALIGN]=
		g_param_spec_override("y-align",
								g_object_class_find_property(gobjectClass, "valign"));

	/**
	 * XfdashboardActor:x-expand:
	 *
	 * Whether to expand horizontally. This property is just an alias for
	 * #GtkWidget:hexpand.
	 */
	XfdashboardActorProperties[PROP_X_EXPAND]=
		g_param_spec_override("x-expand",
								g_object_class_find_property(gobjectClass, "hexpand"));

	/**
	 * XfdashboardActor:y-expand:
	 *
	 * Whether to expand vertically. This property is just an alias for
	 * #GtkWidget:vexpand.
	 */
	XfdashboardActorProperties[PROP_Y_EXPAND]=
		g_param_spec_override("y-expand",
								g_object_class_find_property(gobjectClass, "vexpand"));

	/**
	 * XfdashboardActor:padding:
	 *
	 * Shorthand padding in pixels for left, right, top and bottom.
	 */
	XfdashboardActorProperties[PROP_PADDING]=
		g_param_spec_int("padding",
							"Padding",
							"Shorthand padding in pixels for left, right, top and bottom",
							0, G_MAXINT,
							0,
							G_PARAM_WRITABLE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardActor:padding-left:
	 *
	 * The left padding in pixels.
	 */
	XfdashboardActorProperties[PROP_PADDING_LEFT]=
		g_param_spec_int("padding-left",
							"Padding left",
							"Left padding in pixels",
							0, G_MAXINT,
							0,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardActor:padding-right:
	 *
	 * The right padding in pixels.
	 */
	XfdashboardActorProperties[PROP_PADDING_RIGHT]=
		g_param_spec_int("padding-right",
							"Padding right",
							"Right padding in pixels",
							0, G_MAXINT,
							0,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardActor:padding-top:
	 *
	 * The top padding in pixels.
	 */
	XfdashboardActorProperties[PROP_PADDING_TOP]=
		g_param_spec_int("padding-top",
							"Padding top",
							"Top padding in pixels",
							0, G_MAXINT,
							0,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardActor:padding-bottom:
	 *
	 * The bottom padding in pixels.
	 */
	XfdashboardActorProperties[PROP_PADDING_BOTTOM]=
		g_param_spec_int("padding-bottom",
							"Padding bottom",
							"Bottom padding in pixels",
							0, G_MAXINT,
							0,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardActor:clip:
	 *
	 * The visible region of the actor, in relative coordinates to upper-left
	 * of actor.
	 */
	XfdashboardActorProperties[PROP_CLIP]=
		g_param_spec_boxed("clip",
							"Clip",
							"The clip region for the actor",
							GDK_TYPE_RECTANGLE,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardActor:background-type:
	 *
	 * Determines what parts of background color content to draw.
	 */
	XfdashboardActorProperties[PROP_BACKGROUND_TYPE]=
		g_param_spec_flags("background-type",
							"Background type",
							"Background type",
							XFDASHBOARD_TYPE_ACTOR_BACKGROUND_TYPE,
							XFDASHBOARD_ACTOR_BACKGROUND_TYPE_NONE,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardActor:corners:
	 *
	 * Determines which corners of background color content are rounded
	 * affecting background and border.
	 */
	XfdashboardActorProperties[PROP_CORNERS]=
		g_param_spec_flags("corners",
							"Corners",
							"Determines which corners are rounded for background and border",
							XFDASHBOARD_TYPE_CORNERS,
							XFDASHBOARD_CORNERS_ALL,
							G_PARAM_WRITABLE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardActor:corners-radius:
	 *
	 * The radius of rounded corners for background and border of background
	 * color content.
	 */
	XfdashboardActorProperties[PROP_CORNERS_RADIUS]=
		g_param_spec_float("corners-radius",
							"Corners radius",
							"Radius of rounded corners for background and border",
							0.0f, G_MAXFLOAT,
							0.0f,
							G_PARAM_WRITABLE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardActor:background-color:
	 *
	 * The color of type #XfdashboardGradientColor to fill the background of
	 * background color content with.
	 */
	XfdashboardActorProperties[PROP_BACKGROUND_COLOR]=
		xfdashboard_param_spec_gradient_color("background-color",
												"Background color",
												"Color to fill background with",
												_xfdashboard_actor_background_fill_color_default,
												G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardActor:background-corners:
	 *
	 * Determines which corners of background color content are rounded
	 * affecting background only
	 */
	XfdashboardActorProperties[PROP_BACKGROUND_CORNERS]=
		g_param_spec_flags("background-corners",
							"Background corners",
							"Determines which corners are rounded at background",
							XFDASHBOARD_TYPE_CORNERS,
							XFDASHBOARD_CORNERS_ALL,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardActor:background-corners-radius:
	 *
	 * The radius of rounded corners for background of background color content.
	 */
	XfdashboardActorProperties[PROP_BACKGROUND_CORNERS_RADIUS]=
		g_param_spec_float("background-corners-radius",
							"Background corners radius",
							"Radius of rounded corners of background",
							0.0f, G_MAXFLOAT,
							0.0f,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardActor:border-color:
	 *
	 * The color of type #XfdashboardGradientColor to draw the border of
	 * background color content with.
	 */
	XfdashboardActorProperties[PROP_BORDER_COLOR]=
		xfdashboard_param_spec_gradient_color("border-color",
												"Border color",
												"Color to draw border with",
												_xfdashboard_actor_background_border_color_default,
												G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardActor:border-width:
	 *
	 * The width of line used to draw the border of background color content.
	 */
	XfdashboardActorProperties[PROP_BORDER_WIDTH]=
		g_param_spec_float("border-width",
							"Border width",
							"Width of line used to draw border",
							0.0f, G_MAXFLOAT,
							1.0f,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardActor:border-borders:
	 *
	 * Determines which sides of border of background color content should be
	 * drawn.
	 */
	XfdashboardActorProperties[PROP_BORDER_BORDERS]=
		g_param_spec_flags("border-borders",
							"Border borders",
							"Determines which sides of border of border should be drawn",
							XFDASHBOARD_TYPE_BORDERS,
							XFDASHBOARD_BORDERS_ALL,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardActor:border-corners:
	 *
	 * Determines which corners are rounded at border of background color
	 * content.
	 */
	XfdashboardActorProperties[PROP_BORDER_CORNERS]=
		g_param_spec_flags("border-corners",
							"Border corners",
							"Determines which corners are rounded at border",
							XFDASHBOARD_TYPE_CORNERS,
							XFDASHBOARD_CORNERS_ALL,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardActor:border-corner-radius:
	 *
	 * The radius of rounded corners for border of background color content.
	 */
	XfdashboardActorProperties[PROP_BORDER_CORNERS_RADIUS]=
		g_param_spec_float("border-corners-radius",
							"Border corners radius",
							"Radius of rounded corners of border",
							0.0f, G_MAXFLOAT,
							0.0f,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardActor:content-fitting:
	 *
	 * Controls how the content should be made to fit inside the allocation.
	 */
	XfdashboardActorProperties[PROP_CONTENT_FITTING]=
		g_param_spec_enum("content-fitting",
							"Content fitting",
							"How to fit content inside the allocation of actor",
							XFDASHBOARD_TYPE_CONTENT_FITTING,
							XFDASHBOARD_CONTENT_FITTING_STRETCH,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardActor:content-x-align:
	 *
	 * The alignment of content on the X axis within the allocation of actor in
	 * normalized coordinate between 0.0 and 1.0.
	 */
	XfdashboardActorProperties[PROP_CONTENT_X_ALIGN]=
		g_param_spec_float("content-x-align",
							"Content X align",
							"The alignment of content on the X axis within the allocation of actor in normalized coordinate between 0 and 1",
							0.0f, 1.0f,
							0.5f,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardActor:content-y-align:
	 *
	 * The alignment of content on the Y axis within the allocation of actor in
	 * normalized coordinate between 0.0 and 1.0.
	 */
	XfdashboardActorProperties[PROP_CONTENT_Y_ALIGN]=
		g_param_spec_float("content-y-align",
							"Content Y align",
							"The alignment of content on the Y axis within the allocation of actor in normalized coordinate between 0 and 1",
							0.0f, 1.0f,
							0.5f,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardActor:style-classes:
	 *
	 * A string containing the CSS classes set at this actor. If this actor has
	 * multiple classes set, each class is seperated with a dot. Only the first
	 * class is not prefixed by a dot.
	 */
	XfdashboardActorProperties[PROP_STYLE_CLASSES]=
		g_param_spec_override("style-classes",
								g_object_interface_find_property(stylableIface, "style-classes"));

	/**
	 * XfdashboardActor:style-pseudo-classes:
	 *
	 * A string containing the CSS pseudo classes set at this actor. If this
	 * actor has multiple pseudo classes set, each pseudo class is seperated
	 * with a colon. Only the first pseudo class is not prefixed by a colon.
	 */
	XfdashboardActorProperties[PROP_STYLE_PSEUDO_CLASSES]=
		g_param_spec_override("style-pseudo-classes",
								g_object_interface_find_property(stylableIface, "style-pseudo-classes"));

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardActorProperties);

	/* Define stylable properties */
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardActorProperties[PROP_X_ALIGN]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardActorProperties[PROP_Y_ALIGN]);

	xfdashboard_stylable_install_property(gobjectClass, XfdashboardActorProperties[PROP_X_EXPAND]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardActorProperties[PROP_Y_EXPAND]);

	xfdashboard_stylable_install_property_by_name(gobjectClass, "margin-start");
	xfdashboard_stylable_install_property_redirected_by_name(gobjectClass, "margin-left", "margin-start");
	xfdashboard_stylable_install_property_by_name(gobjectClass, "margin-end");
	xfdashboard_stylable_install_property_redirected_by_name(gobjectClass, "margin-right", "margin-end");
	xfdashboard_stylable_install_property_by_name(gobjectClass, "margin-top");
	xfdashboard_stylable_install_property_by_name(gobjectClass, "margin-bottom");

	xfdashboard_stylable_install_property(gobjectClass, XfdashboardActorProperties[PROP_PADDING]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardActorProperties[PROP_PADDING_LEFT]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardActorProperties[PROP_PADDING_RIGHT]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardActorProperties[PROP_PADDING_TOP]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardActorProperties[PROP_PADDING_BOTTOM]);

	xfdashboard_stylable_install_property(gobjectClass, XfdashboardActorProperties[PROP_BACKGROUND_TYPE]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardActorProperties[PROP_CORNERS]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardActorProperties[PROP_CORNERS_RADIUS]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardActorProperties[PROP_BACKGROUND_COLOR]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardActorProperties[PROP_BACKGROUND_CORNERS]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardActorProperties[PROP_BACKGROUND_CORNERS_RADIUS]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardActorProperties[PROP_BORDER_COLOR]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardActorProperties[PROP_BORDER_WIDTH]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardActorProperties[PROP_BORDER_BORDERS]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardActorProperties[PROP_BORDER_CORNERS]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardActorProperties[PROP_BORDER_CORNERS_RADIUS]);

	xfdashboard_stylable_install_property(gobjectClass, XfdashboardActorProperties[PROP_CONTENT_FITTING]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardActorProperties[PROP_CONTENT_X_ALIGN]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardActorProperties[PROP_CONTENT_Y_ALIGN]);

	/* Define signals */
	/**
	 * XfdashboardActor::child-added:
	 * @self: Zhe actor which received the signal
	 * @inChild: The new child that has been added to @self
	 *
	 * The ::child-added signal is emitted each time an actor has been added to
	 * @self.
	 */
	XfdashboardActorSignals[SIGNAL_CHILD_ADDED]=
		g_signal_new("child-added",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_FIRST,
						G_STRUCT_OFFSET(XfdashboardActorClass, child_added),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__OBJECT,
						G_TYPE_NONE,
						1,
						GTK_TYPE_WIDGET);

	/**
	 * XfdashboardActor::child-removed:
	 * @self: The actor which received the signal
	 * @inChild: The child that has been removed from @self
	 *
	 * The ::child-removed signal is emitted each time an actor is removed from
	 * @self.
	 */
	XfdashboardActorSignals[SIGNAL_CHILD_REMOVED]=
		g_signal_new("child-removed",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_FIRST,
						G_STRUCT_OFFSET(XfdashboardActorClass, child_removed),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__OBJECT,
						G_TYPE_NONE,
						1,
						GTK_TYPE_WIDGET);

	/**
	 * XfdashboardActor::enter:
	 * @self: The actor entered
	 *
	 * The ::enter signal is emitted when the pointer moved enters the actor
	 * at @self.
	 */
	XfdashboardActorSignals[SIGNAL_ENTER]=
		g_signal_new("enter",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardActorClass, enter),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);

	/**
	 * XfdashboardActor::leave:
	 * @self: The actor left
	 *
	 * The ::leave signal is emitted when the pointer moved left the actor
	 * at @self.
	 */
	XfdashboardActorSignals[SIGNAL_LEAVE]=
		g_signal_new("leave",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardActorClass, leave),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);

	/* Release allocated resources */
	g_type_default_interface_unref(stylableIface);
}

/* Object initialization
 * Create private structure and set up default values
 */
void xfdashboard_actor_init(XfdashboardActor *self)
{
	XfdashboardActorPrivate		*priv;
	GtkEventController			*controller;

	priv=self->priv=xfdashboard_actor_get_instance_private(self);

	/* Set up default values */
	priv->requestMode=GTK_SIZE_REQUEST_HEIGHT_FOR_WIDTH;
	priv->content=NULL;
	priv->backgroundType=XFDASHBOARD_ACTOR_BACKGROUND_TYPE_NONE;
	priv->isInSnapshot=FALSE;
	priv->isInAllocation=FALSE;
	priv->queuedRedrawID=0;
	priv->queuedResizeID=0;
	priv->actions=NULL;
	priv->fixedPositionSet=FALSE;
	priv->fixedX=0;
	priv->fixedY=0;
	priv->fixedSizeSet=FALSE;
	priv->fixedWidth=0;
	priv->fixedHeight=0;
	priv->lastAllocation=(GtkAllocation){-1, -1, -1, -1};
	priv->hasClip=FALSE;
	priv->padding[GTK_POS_LEFT]=0;
	priv->padding[GTK_POS_RIGHT]=0;
	priv->padding[GTK_POS_TOP]=0;
	priv->padding[GTK_POS_BOTTOM]=0;
	priv->contentFitting=XFDASHBOARD_CONTENT_FITTING_STRETCH;
	priv->contentAlignX=0.5f;
	priv->contentAlignY=0.5f;

	/* Set up background color content and attach to widget */
	priv->background=xfdashboard_color_content_new();
	g_signal_connect_swapped(priv->background,
								"invalidate",
								G_CALLBACK(_xfdashboard_actor_on_content_invalidated),
								self);
	g_signal_emit_by_name(priv->background, "attached", self);

	/* Set up border content and attach to widget */
	priv->border=xfdashboard_border_content_new();
	g_signal_connect_swapped(priv->border,
								"invalidate",
								G_CALLBACK(_xfdashboard_actor_on_content_invalidated),
								self);
	g_signal_emit_by_name(priv->border, "attached", self);

	/* We add a GtkEventController without a wrapping XfdashboardAction as it
	 * is a core event of the actor that should not be modified or enabled or
	 * disabled by code.
	 */
	controller=gtk_event_controller_motion_new();
	gtk_event_controller_set_name(GTK_EVENT_CONTROLLER(controller), "enter-leaver-motion-controller");
	gtk_widget_add_controller(GTK_WIDGET(self), controller);
	g_signal_connect_swapped(controller,
								"enter",
								G_CALLBACK(_xfdashboard_actor_on_motion_enter),
								self);
	g_signal_connect_swapped(controller,
								"leave",
								G_CALLBACK(_xfdashboard_actor_on_motion_leave),
								self);

	/* Get notified if the layout manager has changed at this actor */
	g_signal_connect_after(self,
							"notify::layout-manager",
							G_CALLBACK(_xfdashboard_actor_on_layout_manager_property_changed),
							NULL);

}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_actor_new:
 *
 * Creates a new base actor widget.
 *
 * Returns: (transfer full): The new #XfdashboardActor
 */
GtkWidget* xfdashboard_actor_new(void)
{
	return(GTK_WIDGET(g_object_new(XFDASHBOARD_TYPE_ACTOR, NULL)));
}

/**
 * xfdashboard_actor_get_stage:
 * @self: A #XfdashboardActor
 *
 * Determine the stage of type #XfdashboardStage the actor at @self belongs to.
 * If the stage cannot be determined, %NULL is returned.
 *
 * Returns: (nullable) (transfer none): The #XfdashboardStage or %NULL
 */
XfdashboardStage* xfdashboard_actor_get_stage(XfdashboardActor *self)
{
	GtkWidget					*parent;

	g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(self), NULL);

	/* Iterate through all parent widget and return the first one matching
	 * the type of a stage.
	 */
	parent=gtk_widget_get_parent(GTK_WIDGET(self));
	while(parent)
	{
		/* Check if currently iterated parent widget is a stage and return it
		 * if it matches.
		 */
		if(XFDASHBOARD_IS_STAGE(parent)) return(XFDASHBOARD_STAGE(parent));

		/* The currently iterated parent widget is not a stage, so check next
		 * parent widget.
		 */
		parent=gtk_widget_get_parent(parent);
	}

	/* If we get here, we did not find any stage, so return NULL */
	return(NULL);
}

/**
 * xfdashboard_container_get_layout_manager:
 * @self: A #XfdashboardActor
 *
 * Retrieves the #XfdashboardLayoutManager used by actor at @self.
 *
 * Returns: (transfer none): A pointer to the #XfdashboardLayoutManager or %NULL
 */
XfdashboardLayoutManager* xfdashboard_actor_get_layout_manager(XfdashboardActor *self)
{
	XfdashboardActorPrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(self), NULL);

	priv=self->priv;

	return(priv->layoutManager);
}

/**
 * xfdashboard_container_set_layout_manager:
 * @self: A #XfdashboardActor
 * @inManager: (allow-none): The #XfdashboardLayoutManager used to layout children
 *
 * Sets the layout manager @inManager at container at @self which controls the
 * layouting of all children in contaier.
 */
void xfdashboard_actor_set_layout_manager(XfdashboardActor *self, XfdashboardLayoutManager *inManager)
{
	XfdashboardActorPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(!inManager || XFDASHBOARD_IS_LAYOUT_MANAGER(inManager));

	priv=self->priv;

	/* Set layout manager if changed */
	if(priv->layoutManager!=inManager)
	{
		/* Release old layout manager if any set */
		if(priv->layoutManager)
		{
			/* Disconnect signal handler */
			g_signal_handlers_disconnect_by_func(priv->layoutManager,
													G_CALLBACK(_xfdashboard_actor_on_layout_changed),
													self);

			/* Remove actor from layout manager to release */
			xfdashboard_layout_manager_set_widget(priv->layoutManager, NULL);

			/* Release layout manager */
			g_object_unref(priv->layoutManager);
			priv->layoutManager=NULL;
		}

		/* Set new layout manager if provided */
		if(inManager)
		{
			/* Acquire layout manager */
			priv->layoutManager=g_object_ref_sink(inManager);

			/* Set this actor at layout manager */
			xfdashboard_layout_manager_set_widget(priv->layoutManager, GTK_WIDGET(self));

			/* Connect signal handler */
			g_signal_connect_swapped(priv->layoutManager,
										"layout-changed",
										G_CALLBACK(_xfdashboard_actor_on_layout_changed),
										self);
		}

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_LAYOUT_MANAGER]);
	}
}

/**
 * xfdashboard_actor_get_request_mode:
 * @self: A #XfdashboardActor
 *
 * Gets whether the widget at @self prefers a height-for-width layout or a
 * width-for-height layout.
 *
 * Single-child widgets generally propagate the preference of their child, more
 * complex widgets need to request something either in context of their children
 * or in context of their allocation capabilities.
 *
 * Returns: The #GtkSizeRequestMode preferred by @self.
 */

GtkSizeRequestMode xfdashboard_actor_get_request_mode(XfdashboardActor *self)
{
	XfdashboardActorPrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(self), GTK_SIZE_REQUEST_HEIGHT_FOR_WIDTH);

	priv=self->priv;

	/* Return request mode of this actor */
	return(priv->requestMode);
}

/**
 * xfdashboard_actor_set_request_mode:
 * @self: A #XfdashboardActor
 * @inRequestMode: The #GtkSizeRequestMode with the request mode to set
 *
 * Sets the request mode to @inRequestMode at actor at @self which controls
 * if a height-for-width or a width-for-height layout is preferred.
 */
void xfdashboard_actor_set_request_mode(XfdashboardActor *self, GtkSizeRequestMode inRequestMode)
{
	XfdashboardActorPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(inRequestMode>=GTK_SIZE_REQUEST_HEIGHT_FOR_WIDTH && inRequestMode<=GTK_SIZE_REQUEST_CONSTANT_SIZE);

	priv=self->priv;

	/* Set value if changed */
	if(priv->requestMode!=inRequestMode)
	{
		/* Set new value */
		priv->requestMode=inRequestMode;

		/* Force relayout of this actor */
		xfdashboard_actor_queue_resize(GTK_WIDGET(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_REQUEST_MODE]);
	}
}

/**
 * xfdashboard_actor_add_child:
 * @self: A #XfdashboardActor
 * @inChild: The child of type #GtkWidget to add
 *
 * Adds @inChild to the children of actor at @self.
 */
void xfdashboard_actor_add_child(XfdashboardActor *self, GtkWidget *inChild)
{
	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(GTK_IS_WIDGET(inChild));

	/* Add child to end of list of children */
	_xfdashboard_actor_insert_widget_before_internal(self, inChild, NULL);
}

/**
 * xfdashboard_actor_insert_child_after:
 * @self: A #XfdashboardActor
 * @inChild: The child of type #GtkWidget to add
 * @inPreviousSibling: (nullable): The new previous sibling of @inChild
 *
 * Inserts child at @inChild into the child widget list of @self.
 *
 * It will be placed after @inPreviousSibling or at the beginning if
 * @inPreviousSibling is %NULL.
 *
 * After calling this function, `gtk_widget_get_prev_sibling(inChild)` will
 * return @inPreviousSibling.
 *
 * If @self is already set as the parent widget of @inChild, this function can
 * also be used to reorder @inChild in the child widget list of @self.
 */
void xfdashboard_actor_insert_child_after(XfdashboardActor *self,
											 GtkWidget *inChild,
											 GtkWidget *inPreviousSibling)
{
	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(GTK_IS_WIDGET(inChild));
	g_return_if_fail(inPreviousSibling==NULL || GTK_IS_WIDGET(inPreviousSibling));

	/* Insert child after sibling */
	_xfdashboard_actor_insert_widget_after_internal(self, inChild, inPreviousSibling);
}

/**
 * xfdashboard_actor_insert_child_before:
 * @self: A #XfdashboardActor
 * @inChild: The child of type #GtkWidget to add
 * @inNextSibling: (nullable): the new next sibling of @widget
 *
 * Inserts child at @inChild into the child widget list of @self.
 *
 * It will be placed before @inNextSibling or at the end if @inNextSibling is
 * %NULL.
 *
 * After calling this function, `gtk_widget_get_next_sibling(inChild)` will
 * return @inNextSibling.
 *
 * If @self is already set as the parent widget of @inChild, this function can
 * also be used to reorder @inChild in the child widget list of @self.
 */
void xfdashboard_actor_insert_child_before(XfdashboardActor *self,
											 GtkWidget *inChild,
											 GtkWidget *inNextSibling)
{
	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(GTK_IS_WIDGET(inChild));
	g_return_if_fail(inNextSibling==NULL || GTK_IS_WIDGET(inNextSibling));

	/* Insert child before sibling */
	_xfdashboard_actor_insert_widget_before_internal(self, inChild, inNextSibling);
}

/**
 * xfdashboard_actor_insert_child_at_index:
 * @self: A #XfdashboardActor
 * @inChild: The child of type #GtkWidget to add
 * @inIndex: The position to insert child at
 *
 * Inserts child at @inChild into the child widget list of @self, using the
 * given postition at @inIndex. If @inIndex is greater than the number of
 * children in @self, or is less than 0, then the child at @inChild is added
 * at the end.
 *
 * If @self is already set as the parent widget of @inChild, this function can
 * also be used to reorder @inChild in the child widget list of @self.
 */
void xfdashboard_actor_insert_child_at_index(XfdashboardActor *self,
											 GtkWidget *inChild,
											 gint inIndex)
{
	GtkWidget					*sibling;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(GTK_IS_WIDGET(inChild));

	sibling=NULL;

	/* Find the child widget to insert the provided child before */
	if(inIndex>=0)
	{
		sibling=gtk_widget_get_first_child(GTK_WIDGET(self));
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
	_xfdashboard_actor_insert_widget_before_internal(self, inChild, sibling);
}

/**
 * xfdashboard_actor_remove_child:
 * @self: A #XfdashboardActor
 * @inChild: The child of type #GtkWidget to remove
 *
 * Removes @inChild from actor at @self.
 *
 * It decreases the reference on the widget at @inChild and if it reaches zero,
 * the widget will be destroyed. If the widget should be kept, a reference must
 * be taken with g_object_ref() before calling this function to avoid its
 * destruction.
 */
void xfdashboard_actor_remove_child(XfdashboardActor *self, GtkWidget *inChild)
{
	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(GTK_IS_WIDGET(inChild));

	/* Only remove the child if this actor is its parent */
	if(gtk_widget_get_parent(inChild)!=GTK_WIDGET(self)) return;

	/* Unparent the child as this actor is still its parent */
	gtk_widget_unparent(inChild);
}

/**
 * xfdashboard_actor_remove_all_children:
 * @self: A #XfdashboardActor
 *
 * Removes all children from actor at @self.
 *
 * It decreases the reference on each widget removed and if it any reaches zero,
 * that widget will be destroyed. If any widget should be kept, a reference must
 * be taken with g_object_ref() before calling this function to avoid its
 * destruction.
 */
void xfdashboard_actor_remove_all_children(XfdashboardActor *self)
{
	GtkWidget					*child;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));

	/* Unparent all children of this actor */
	while((child=gtk_widget_get_first_child(GTK_WIDGET(self))))
	{
		gtk_widget_unparent(child);
	}
}

/**
 * xfdashboard_actor_contains_child:
 * @self: A #XfdashboardActor
 * @inDescendant: A #GtkWidget, possibly contained in @self
 *
 * Determines if @inDescendant is contained inside @self (either as an immediate
 * child, or as a deeper descendant). If @self and @inDescendant point to the
 * same actor then it will also return %TRUE.
 *
 * Return value: %TRUE if @inDescendant is contained within @self, otherwise
 *   %FALSE
 */
gboolean xfdashboard_actor_contains_child(XfdashboardActor *self, GtkWidget *inDescendant)
{
	GtkWidget 					*widget;

	g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(self), FALSE);
	g_return_val_if_fail(GTK_IS_WIDGET(inDescendant), FALSE);

	/* Check if current iterated child is this actor. If not, get parent of the
	 * currently iterated child and check again (recursive) until no parent is
	 * available (it is the root widget).
	 */
	for(widget=inDescendant; widget; widget=gtk_widget_get_parent(widget))
	{
		if(widget==GTK_WIDGET(self)) return(TRUE);
	}

	/* If we get here, we reached the root widget and no widget on this way up
	 * matched this actor. So it is not contained by this actor and we return
	 * FALSE here.
	 */
	return(FALSE);
}

/**
 * xfdashboard_actor_get_fixed_position_set:
 * @self: A #XfdashboardActor
 *
 * Checks whether the actor at @self has a fixed position set.
 *
 * Return value: %TRUE if the fixed position is set on the actor and %FALSE if
 *   no fixed position is set.
 */
gboolean xfdashboard_actor_get_fixed_position_set(XfdashboardActor *self)
{
	XfdashboardActorPrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(self), FALSE);

	priv=self->priv;

	/* Return fixed position flag of this actor */
	return(priv->fixedPositionSet);
}

/**
 * xfdashboard_actor_set_fixed_position_set:
 * @self: A #XfdashboardActor
 * @isSet: Whether to use fixed position
 *
 * Sets whether the actor at @self has a fixed position set.
 */
void xfdashboard_actor_set_fixed_position_set(XfdashboardActor *self, gboolean inSet)
{
	XfdashboardActorPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));

	priv=self->priv;

	/* Set value if changed */
	if(priv->fixedPositionSet!=inSet)
	{
		/* Set flag */
		priv->fixedPositionSet=inSet;

		/* Queue a redraw only the position has changed */
		xfdashboard_actor_queue_redraw(GTK_WIDGET(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_FIXED_POSITION_SET]);
	}
}

/**
 * xfdashboard_actor_get_fixed_x:
 * @self: A #XfdashboardActor
 *
 * Gets the X coordinate of actor at @self in pixels relative to its parent.
 *
 * @Returns: The fixed X coordinate of actor
 */
gint xfdashboard_actor_get_fixed_x(XfdashboardActor *self)
{
	XfdashboardActorPrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(self), 0);

	priv=self->priv;

	/* Return fixed X coordinate of this actor */
	return(priv->fixedX);
}

/**
 * xfdashboard_actor_set_fixed_x:
 * @self: A #XfdashboardActor
 * @inX: The position on the X axis of actor
 *
 * Sets the X coordinate to @inX of actor at @self. As a side effect it also
 * sets the #XfdashboardActor:fixed-position-set property.
 */
void xfdashboard_actor_set_fixed_x(XfdashboardActor *self, gint inX)
{
	XfdashboardActorPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));

	priv=self->priv;

	/* Set value if changed */
	if(priv->fixedX!=inX)
	{
		/* Freeze notification */
		g_object_freeze_notify(G_OBJECT(self));

		/* Set X coordinate */
		priv->fixedX=inX;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_FIXED_X]);

		/* Set fixed position flag if not set already */
		if(!priv->fixedPositionSet)
		{
			/* Set fixed position flag */
			priv->fixedPositionSet=TRUE;

			/* Notify about property change */
			g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_FIXED_POSITION_SET]);
		}

		/* Queue a redraw as only the position has changed */
		xfdashboard_actor_queue_redraw(GTK_WIDGET(self));

		/* Thaw notification */
		g_object_thaw_notify(G_OBJECT(self));
	}
}

/**
 * xfdashboard_actor_get_fixed_y:
 * @self: A #XfdashboardActor
 *
 * Gets the Y coordinate of actor at @self in pixels relative to its parent.
 * 
 * @Returns: The fixed Y coordinate of actor
 */
gint xfdashboard_actor_get_fixed_y(XfdashboardActor *self)
{
	XfdashboardActorPrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(self), 0);

	priv=self->priv;

	/* Return fixed Y coordinate of this actor */
	return(priv->fixedY);
}

/**
 * xfdashboard_actor_set_fixed_y:
 * @self: A #XfdashboardActor
 * @inY: The position on the Y axis of actor
 *
 * Sets the Y coordinate to @inY of actor at @self. As a side effect it also
 * sets the #XfdashboardActor:fixed-position-set property.
 */
void xfdashboard_actor_set_fixed_y(XfdashboardActor *self, gint inY)
{
	XfdashboardActorPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));

	priv=self->priv;

	/* Set value if changed */
	if(priv->fixedY!=inY)
	{
		/* Freeze notification */
		g_object_freeze_notify(G_OBJECT(self));

		/* Set Y coordinate */
		priv->fixedY=inY;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_FIXED_Y]);

		/* Set fixed position flag if not set already */
		if(!priv->fixedPositionSet)
		{
			/* Set fixed position flag */
			priv->fixedPositionSet=TRUE;

			/* Notify about property change */
			g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_FIXED_POSITION_SET]);
		}

		/* Queue a redraw as only the position has changed */
		xfdashboard_actor_queue_redraw(GTK_WIDGET(self));

		/* Thaw notification */
		g_object_thaw_notify(G_OBJECT(self));
	}
}

/**
 * xfdashboard_actor_get_fixed_size_set:
 * @self: A #XfdashboardActor
 *
 * Checks whether the actor at @self has a fixed size set.
 *
 * Return value: %TRUE if the fixed size is set on the actor and %FALSE if no
 *   fixed size is set.
 */
gboolean xfdashboard_actor_get_fixed_size_set(XfdashboardActor *self)
{
	XfdashboardActorPrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(self), FALSE);

	priv=self->priv;

	/* Return fixed position flag of this actor */
	return(priv->fixedSizeSet);
}

/**
 * xfdashboard_actor_set_fixed_size_set:
 * @self: A #XfdashboardActor
 * @isSet: Whether to use fixed position
 *
 * Sets whether the actor at @self has a fixed size set.
 */
void xfdashboard_actor_set_fixed_size_set(XfdashboardActor *self, gboolean inSet)
{
	XfdashboardActorPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));

	priv=self->priv;

	/* Set value if changed */
	if(priv->fixedSizeSet!=inSet)
	{
		/* Set flag */
		priv->fixedSizeSet=inSet;

		/* Queue a resize as the size has changed */
		xfdashboard_actor_queue_resize(GTK_WIDGET(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_FIXED_SIZE_SET]);
	}
}

/**
 * xfdashboard_actor_get_fixed_width:
 * @self: A #XfdashboardActor
 *
 * Gets the width of actor at @self in pixels.
 *
 * @Returns: The fixed width of actor
 */
gint xfdashboard_actor_get_fixed_width(XfdashboardActor *self)
{
	XfdashboardActorPrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(self), 0);

	priv=self->priv;

	/* Return fixed width of this actor */
	return(priv->fixedWidth);
}

/**
 * xfdashboard_actor_set_fixed_width:
 * @self: A #XfdashboardActor
 * @inWidth: The width of actor
 *
 * Sets the width to @inWidth of actor at @self. As a side effect it also
 * sets the #XfdashboardActor:fixed-size-set property.
 */
void xfdashboard_actor_set_fixed_width(XfdashboardActor *self, gint inWidth)
{
	XfdashboardActorPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));

	priv=self->priv;

	/* Set value if changed */
	if(priv->fixedWidth!=inWidth)
	{
		/* Freeze notification */
		g_object_freeze_notify(G_OBJECT(self));

		/* Set width */
		priv->fixedWidth=inWidth;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_FIXED_WIDTH]);

		/* Set fixed size flag if not set already */
		if(!priv->fixedSizeSet)
		{
			/* Set fixed size flag */
			priv->fixedSizeSet=TRUE;

			/* Notify about property change */
			g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_FIXED_SIZE_SET]);
		}

		/* Queue a resize as the size has changed */
		xfdashboard_actor_queue_resize(GTK_WIDGET(self));

		/* Thaw notification */
		g_object_thaw_notify(G_OBJECT(self));
	}
}

/**
 * xfdashboard_actor_get_fixed_height:
 * @self: A #XfdashboardActor
 *
 * Gets the height of actor at @self in pixels.
 *
 * @Returns: The fixed height of actor
 */
gint xfdashboard_actor_get_fixed_height(XfdashboardActor *self)
{
	XfdashboardActorPrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(self), 0);

	priv=self->priv;

	/* Return fixed height of this actor */
	return(priv->fixedHeight);
}

/**
 * xfdashboard_actor_set_fixed_height:
 * @self: A #XfdashboardActor
 * @inHeight: The height of actor
 *
 * Sets the height to @inHeight of actor at @self. As a side effect it also
 * sets the #XfdashboardActor:fixed-size-set property.
 */
void xfdashboard_actor_set_fixed_height(XfdashboardActor *self, gint inHeight)
{
	XfdashboardActorPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(inHeight>=0);

	priv=self->priv;

	/* Set value if changed */
	if(priv->fixedHeight!=inHeight)
	{
		/* Freeze notification */
		g_object_freeze_notify(G_OBJECT(self));

		/* Set height */
		priv->fixedHeight=inHeight;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_FIXED_HEIGHT]);

		/* Set fixed size flag if not set already */
		if(!priv->fixedSizeSet)
		{
			/* Set fixed size flag */
			priv->fixedSizeSet=TRUE;

			/* Notify about property change */
			g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_FIXED_SIZE_SET]);
		}

		/* Queue a resize as the size has changed */
		xfdashboard_actor_queue_resize(GTK_WIDGET(self));

		/* Thaw notification */
		g_object_thaw_notify(G_OBJECT(self));
	}
}

/**
 * xfdashboard_actor_set_padding:
 * @self: A #XfdashboardActor
 * @inPadding: The padding to set in pixels
 *
 * Sets the padding for all sides of actor at @self to @inPadding in pixels at
 * once.
 */
void xfdashboard_actor_set_padding(XfdashboardActor *self, gint inPadding)
{
	XfdashboardActorPrivate		*priv;
	gboolean					changed;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(inPadding>=0);

	priv=self->priv;
	changed=FALSE;

	/* Freeze notification */
	g_object_freeze_notify(G_OBJECT(self));

	/* Set value if changed */
	if(priv->padding[GTK_POS_LEFT]!=inPadding)
	{
		/* Set new value */
		priv->padding[GTK_POS_LEFT]=inPadding;

		/* Set flag that a value was changed */
		changed=TRUE;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_PADDING_LEFT]);
	}

	if(priv->padding[GTK_POS_RIGHT]!=inPadding)
	{
		/* Set new value */
		priv->padding[GTK_POS_RIGHT]=inPadding;

		/* Set flag that a value was changed */
		changed=TRUE;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_PADDING_RIGHT]);
	}

	if(priv->padding[GTK_POS_TOP]!=inPadding)
	{
		/* Set new value */
		priv->padding[GTK_POS_TOP]=inPadding;

		/* Set flag that a value was changed */
		changed=TRUE;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_PADDING_TOP]);
	}

	if(priv->padding[GTK_POS_BOTTOM]!=inPadding)
	{
		/* Set new value */
		priv->padding[GTK_POS_BOTTOM]=inPadding;

		/* Set flag that a value was changed */
		changed=TRUE;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_PADDING_BOTTOM]);
	}

	/* If any value was changed, force a relayout of this actor */
	if(changed) xfdashboard_actor_queue_resize(GTK_WIDGET(self));

	/* Thaw notification */
	g_object_thaw_notify(G_OBJECT(self));
}

/**
 * xfdashboard_actor_get_padding_left:
 * @self: A #XfdashboardActor
 *
 * Gets the padding for left side of actor at @self in pixels.
 *
 * Return value: Left padding in pixels
 */
gint xfdashboard_actor_get_padding_left(XfdashboardActor *self)
{
	XfdashboardActorPrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(self), 0);

	priv=self->priv;

	/* Return padding of requested side */
	return(priv->padding[GTK_POS_LEFT]);
}

/**
 * xfdashboard_actor_set_padding_left:
 * @self: A #XfdashboardActor
 * @inPadding: The padding to set in pixels
 *
 * Sets the padding for left side of actor at @self to @inPadding in pixels.
 */
void xfdashboard_actor_set_padding_left(XfdashboardActor *self, gint inPadding)
{
	XfdashboardActorPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(inPadding>=0);

	priv=self->priv;

	/* Set value if changed */
	if(priv->padding[GTK_POS_LEFT]!=inPadding)
	{
		/* Set new value */
		priv->padding[GTK_POS_LEFT]=inPadding;

		/* Force relayout of this actor */
		xfdashboard_actor_queue_resize(GTK_WIDGET(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_PADDING_LEFT]);
	}
}

/**
 * xfdashboard_actor_get_padding_right:
 * @self: A #XfdashboardActor
 *
 * Gets the padding for right side of actor at @self in pixels.
 *
 * Return value: Right padding in pixels
 */
gint xfdashboard_actor_get_padding_right(XfdashboardActor *self)
{
	XfdashboardActorPrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(self), 0);

	priv=self->priv;

	/* Return padding of requested side */
	return(priv->padding[GTK_POS_RIGHT]);
}

/**
 * xfdashboard_actor_set_padding_right:
 * @self: A #XfdashboardActor
 * @inPadding: The padding to set in pixels
 *
 * Sets the padding for right side of actor at @self to @inPadding in pixels.
 */
void xfdashboard_actor_set_padding_right(XfdashboardActor *self, gint inPadding)
{
	XfdashboardActorPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(inPadding>=0);

	priv=self->priv;

	/* Set value if changed */
	if(priv->padding[GTK_POS_RIGHT]!=inPadding)
	{
		/* Set new value */
		priv->padding[GTK_POS_RIGHT]=inPadding;

		/* Force relayout of this actor */
		xfdashboard_actor_queue_resize(GTK_WIDGET(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_PADDING_RIGHT]);
	}
}

/**
 * xfdashboard_actor_get_padding_top:
 * @self: A #XfdashboardActor
 *
 * Gets the padding for top side of actor at @self in pixels.
 *
 * Return value: Top padding in pixels
 */
gint xfdashboard_actor_get_padding_top(XfdashboardActor *self)
{
	XfdashboardActorPrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(self), 0);

	priv=self->priv;

	/* Return padding of requested side */
	return(priv->padding[GTK_POS_TOP]);
}

/**
 * xfdashboard_actor_set_padding_top:
 * @self: A #XfdashboardActor
 * @inPadding: The padding to set in pixels
 *
 * Sets the padding for top side of actor at @self to @inPadding in pixels.
 */
void xfdashboard_actor_set_padding_top(XfdashboardActor *self, gint inPadding)
{
	XfdashboardActorPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(inPadding>=0);

	priv=self->priv;

	/* Set value if changed */
	if(priv->padding[GTK_POS_TOP]!=inPadding)
	{
		/* Set new value */
		priv->padding[GTK_POS_TOP]=inPadding;

		/* Force relayout of this actor */
		xfdashboard_actor_queue_resize(GTK_WIDGET(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_PADDING_TOP]);
	}
}

/**
 * xfdashboard_actor_get_padding_bottom:
 * @self: A #XfdashboardActor
 *
 * Gets the padding for bottom side of actor at @self in pixels.
 *
 * Return value: Bottom padding in pixels
 */
gint xfdashboard_actor_get_padding_bottom(XfdashboardActor *self)
{
	XfdashboardActorPrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(self), 0);

	priv=self->priv;

	/* Return padding of requested side */
	return(priv->padding[GTK_POS_BOTTOM]);
}

/**
 * xfdashboard_actor_set_padding_bottom:
 * @self: A #XfdashboardActor
 * @inPadding: The padding to set in pixels
 *
 * Sets the padding for bottom side of actor at @self to @inPadding in pixels.
 */
void xfdashboard_actor_set_padding_bottom(XfdashboardActor *self, gint inPadding)
{
	XfdashboardActorPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(inPadding>=0);

	priv=self->priv;

	/* Set value if changed */
	if(priv->padding[GTK_POS_BOTTOM]!=inPadding)
	{
		/* Set new value */
		priv->padding[GTK_POS_BOTTOM]=inPadding;

		/* Force relayout of this actor */
		xfdashboard_actor_queue_resize(GTK_WIDGET(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_PADDING_BOTTOM]);
	}
}

/**
 * xfdashboard_actor_has_clip:
 * @self: A #XfdashboardActor
 *
 * Determines whether the actor at @self has a clip area set or not.
 *
 * Return value: %TRUE if the actor has a clip area set, otherwise %FALSE.
 */
gboolean xfdashboard_actor_has_clip(XfdashboardActor *self)
{
	XfdashboardActorPrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(self), FALSE);

	priv=self->priv;

	return(priv->hasClip);
}

/**
 * xfdashboard_actor_get_clip:
 * @self: A #XfdashboardActor
 * @outClip: (out) (nullable): Return location for rectangle of clip area
 *
 * Gets the clip area for actor at @self, if any is set, and stores it at
 * @outClip if not %NULL.
 * 
 * Return value: %TRUE if the actor has a clip area set, otherwise %FALSE.
 */
gboolean xfdashboard_actor_get_clip(XfdashboardActor *self,
									GdkRectangle *outClip)
{
	XfdashboardActorPrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(self), FALSE);

	priv=self->priv;

	/* Set position and size to zero if actor has no clip area set */
	if(!priv->hasClip)
	{
		if(outClip)
		{
			outClip->x=0;
			outClip->y=0;
			outClip->width=0;
			outClip->height=0;
		}

		return(FALSE);
	}

	/* Store clip area of actor */
	if(outClip)
	{
		outClip->x=priv->clip.origin.x;
		outClip->y=priv->clip.origin.y;
		outClip->width=priv->clip.size.width;
		outClip->height=priv->clip.size.height;
	}

	return(TRUE);
}

/**
 * xfdashboard_actor_set_clip:
 * @self: A #XfdashboardActor
 * @inClip: (nullable): The rectangle of new clip area or %NULL to remove clip
 *
 * Sets clip area for actor at @self to the rectangle at @inClip if @inClip is
 * not %NULL. If @inClip is %NULL, the clip is removed.
 */
void xfdashboard_actor_set_clip(XfdashboardActor *self,
								GdkRectangle *inClip)
{
	XfdashboardActorPrivate		*priv;
	gboolean					hasChanged;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));

	priv=self->priv;
	hasChanged=FALSE;

	/* Set value if changed */
	if((inClip && !priv->hasClip) ||
		(!inClip && priv->hasClip))
	{
		hasChanged=TRUE;
	}

	if(!hasChanged &&
		priv->hasClip &&
		inClip)
	{
		if(priv->clip.origin.x!=inClip->x ||
			priv->clip.origin.y!=inClip->y ||
			priv->clip.size.width!=inClip->width ||
			priv->clip.size.height!=inClip->height)
		{
			hasChanged=TRUE;
		}
	}

	if(hasChanged)
	{
		/* Set new value */
		if(inClip)
		{
			priv->hasClip=TRUE;
			priv->clip.origin.x=inClip->x;
			priv->clip.origin.y=inClip->y;
			priv->clip.size.width=inClip->width;
			priv->clip.size.height=inClip->height;
		}
			else
			{
				priv->hasClip=FALSE;
			}

		/* Force a redraw of this actor because of changed clip */
		xfdashboard_actor_queue_redraw(GTK_WIDGET(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_CLIP]);
	}
}

/**
 * xfdashboard_actor_get_content:
 * @self: A #XfdashboardActor
 *
 * Retrieves the #XfdashboardContent used by container at @self.
 *
 * Returns: (transfer none): A pointer to the #XfdashboardContent or %NULL
 */
XfdashboardContent* xfdashboard_actor_get_content(XfdashboardActor *self)
{
	XfdashboardActorPrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(self), NULL);

	priv=self->priv;

	return(priv->content);
}

/**
 * xfdashboard_actor_set_content:
 * @self: A #XfdashboardActor
 * @inContent: (allow-none):  The #XfdashboardContent used to draw in background
 *
 * Sets the content @inContent at container at @self to draw in background. The
 * content is drawn first by the container before any child widgets.
 */
void xfdashboard_actor_set_content(XfdashboardActor *self, XfdashboardContent *inContent)
{
	XfdashboardActorPrivate			*priv;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(!inContent || XFDASHBOARD_IS_CONTENT(inContent));

	priv=self->priv;

	/* Set content if changed */
	if(priv->content!=inContent)
	{
		/* Release content if any set */
		if(priv->content)
		{
			/* Disconnect signal handler */
			g_signal_handlers_disconnect_by_func(priv->content,
													G_CALLBACK(_xfdashboard_actor_on_content_invalidated),
													self);

			/* Detach from content */
			g_signal_emit_by_name(priv->content, "detached", self);

			/* Release content */
			g_object_unref(priv->content);
			priv->content=NULL;
		}

		/* Set new content if provided */
		if(inContent)
		{
			/* Acquire content */
			priv->content=g_object_ref(inContent);

			/* Connect signal handler */
			g_signal_connect_swapped(priv->content,
										"invalidate",
										G_CALLBACK(_xfdashboard_actor_on_content_invalidated),
										self);

			/* Attach to content */
			g_signal_emit_by_name(priv->content, "attached", self);
		}

		/* Force a redraw of this actor because of changed content */
		xfdashboard_actor_queue_redraw(GTK_WIDGET(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_CONTENT]);
	}
}

/**
 * xfdashboard_actor_get_content_fitting:
 * @self: A #XfdashboardActor
 *
 * Retrieves how to fit the content into the actor's allocation.
 *
 * Return value: Returns the fitting mode of type #XfdashboardContentFitting
 */
XfdashboardContentFitting xfdashboard_actor_get_content_fitting(XfdashboardActor *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(self), XFDASHBOARD_CONTENT_FITTING_STRETCH);

	return(self->priv->contentFitting);
}

/**
 * xfdashboard_actor_set_content_fitting:
 * @self: A #XfdashboardActor
 * @inFitting: The fitting mode
 *
 * Sets how to fit the content into the actor's allocation.
 */
void xfdashboard_actor_set_content_fitting(XfdashboardActor *self, XfdashboardContentFitting inFitting)
{
	XfdashboardActorPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(inFitting>=XFDASHBOARD_CONTENT_FITTING_KEEP && inFitting<=XFDASHBOARD_CONTENT_FITTING_REPEAT_XY);

	priv=self->priv;

	/* Set value if changed */
	if(priv->contentFitting!=inFitting)
	{
		/* Set value */
		priv->contentFitting=inFitting;

		/* Force a redraw of this actor because of changed content */
		if(priv->content)
		{
			xfdashboard_actor_queue_redraw(GTK_WIDGET(self));
		}

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_CONTENT_FITTING]);
	}
}

/**
 * xfdashboard_actor_get_content_x_align:
 * @self: A #XfdashboardActor
 *
 * Retrieves the horizontal alignment for content at @self as normalized
 * coordinate between 0.0 and 1.0. A value of 0.0 means the content is aligned
 * to the left side of the actor's allocation and a value of 1.0 means it is
 * aligned to the right side.
 *
 * Return value: Returns horizontal alignment for content.
 */
gfloat xfdashboard_actor_get_content_x_align(XfdashboardActor *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(self), 0.0f);

	return(self->priv->contentAlignX);
}

/**
 * xfdashboard_actor_set_content_x_align:
 * @self: A #XfdashboardActor
 * @inAlign: The horizontal alignment
 *
 * Sets the horizontal alignment of content at @self. The alignment value at
 * @inAlign is a normalized coordinate between 0.0 and 1.0 whereby a value of
 * 0.0 means the content should be aligned to the left side of the actor's
 * allocation and a value of 1.0 aligns to the right side.
 */
void xfdashboard_actor_set_content_x_align(XfdashboardActor *self, gfloat inAlign)
{
	XfdashboardActorPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(inAlign>=0.0f && inAlign<=1.0f);

	priv=self->priv;

	/* Set value if changed */
	if(priv->contentAlignX!=inAlign)
	{
		/* Set value */
		priv->contentAlignX=inAlign;

		/* Force a redraw of this actor because of changed content */
		if(priv->content)
		{
			xfdashboard_actor_queue_redraw(GTK_WIDGET(self));
		}

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_CONTENT_X_ALIGN]);
	}
}

/**
 * xfdashboard_actor_get_content_y_align:
 * @self: A #XfdashboardActor
 *
 * Retrieves the vertical alignment for content at @self as normalized
 * coordinate between 0.0 and 1.0. A value of 0.0 means the content is aligned
 * to the top side of the actor's allocation and a value of 1.0 means it is
 * aligned to the bottom side.
 *
 * Return value: Returns vertical alignment for content.
 */
gfloat xfdashboard_actor_get_content_y_align(XfdashboardActor *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(self), 0.0f);

	return(self->priv->contentAlignY);
}

/**
 * xfdashboard_actor_set_content_y_align:
 * @self: A #XfdashboardActor
 * @inAlign: The vertical alignment
 *
 * Sets the vertical alignment of content at @self. The alignment value at
 * @inAlign is a normalized coordinate between 0.0 and 1.0 whereby a value of
 * 0.0 means the content should be aligned to the top side of the actor's
 * allocation and a value of 1.0 aligns to the bottom side.
 */
void xfdashboard_actor_set_content_y_align(XfdashboardActor *self, gfloat inAlign)
{
	XfdashboardActorPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(inAlign>=0.0f && inAlign<=1.0f);

	priv=self->priv;

	/* Set value if changed */
	if(priv->contentAlignY!=inAlign)
	{
		/* Set value */
		priv->contentAlignY=inAlign;

		/* Force a redraw of this actor because of changed content */
		if(priv->content)
		{
			xfdashboard_actor_queue_redraw(GTK_WIDGET(self));
		}

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_CONTENT_Y_ALIGN]);
	}
}

/**
 * xfdashboard_actor_add_action:
 * @self: A #XfdashboardActor
 * @inAction: A #XfdashboardAction
 *
 * Adds the action at @inAction to the list of actions of @self.
 *
 * A #XfdashboardAction can only belong to one widget at a time.
 *
 * The widget at @self will hold a reference on the action at @inAction until
 * either xfdashboard_actor_remove_action() or xfdashboard_actor_clear_actions()
 * is called or the actor is destroyed.
 */
void xfdashboard_actor_add_action(XfdashboardActor *self, XfdashboardAction *inAction)
{
	XfdashboardActorPrivate			*priv;
	GtkWidget						*boundWidget;
	XfdashboardActionClass			*actionClass;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(XFDASHBOARD_IS_ACTION(inAction));

	priv=self->priv;

	/* Check that action is not attached to a widget already but return silently
	 * if it is already attached to this widget.
	 */
	boundWidget=xfdashboard_action_get_widget(inAction);
	if(boundWidget)
	{
		if(boundWidget!=GTK_WIDGET(self))
		{
			g_warning("The action of type '%s' is already attached to widget '%s' and cannot be attached to widget '%s'",
						G_OBJECT_TYPE_NAME(self),
						gtk_widget_get_name(boundWidget) ? gtk_widget_get_name(boundWidget) : G_OBJECT_TYPE_NAME(boundWidget),
						gtk_widget_get_name(GTK_WIDGET(self)) ? gtk_widget_get_name(GTK_WIDGET(self)) : G_OBJECT_TYPE_NAME(self));
		}

		return;
	}

	/* Add action to list of actions but take a reference on action */
	priv->actions=g_list_append(priv->actions, g_object_ref_sink(inAction));

	/* Bind action to this widget */
	actionClass=XFDASHBOARD_ACTION_GET_CLASS(inAction);
	if(actionClass->set_widget)
	{
		(actionClass->set_widget)(inAction, GTK_WIDGET(self));
	}

	XFDASHBOARD_DEBUG(self, ACTION,
						"Added action %s to widget %s",
						G_OBJECT_TYPE_NAME(inAction),
						G_OBJECT_TYPE_NAME(self));
}

/**
 * xfdashboard_actor_remove_action:
 * @self: A #XfdashboardActor
 * @inAction: A #XfdashboardAction
 *
 * Removes the action at @inAction from the list of actions of @self.
 *
 * The reference held by widget at @self on the action at @inAction will be
 * released.
 */
void xfdashboard_actor_remove_action(XfdashboardActor *self, XfdashboardAction *inAction)
{
	XfdashboardActorPrivate			*priv;
	GList							*iter;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(XFDASHBOARD_IS_ACTION(inAction));

	priv=self->priv;

	/* Find action in list of actions of this widget and remove it if found */
	iter=g_list_find(priv->actions, inAction);
	if(iter)
	{
		XFDASHBOARD_DEBUG(self, ACTION,
							"Removing action %s from widget %s",
							G_OBJECT_TYPE_NAME(inAction),
							G_OBJECT_TYPE_NAME(self));

		/* Prepare action for removal */
		_xfdashboard_actor_prepare_removal_action(inAction, self);

		/* Remove action from list of actions */
		priv->actions=g_list_delete_link(priv->actions, iter);
	}
}

/**
 * xfdashboard_actor_get_actions:
 * @self: A #XfdashboardActor
 *
 * Retrieves the list of all actions attached to @self.
 *
 * Returns: (element-type XfdashboardAction) (transfer none): The list of
 *   #XfdashboardAction. The list should not be modified nor freed, as it is
 *   owned by Xfdashboard.
 */
GList* xfdashboard_actor_get_actions(XfdashboardActor *self)
{
	XfdashboardActorPrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(self), NULL);

	priv=self->priv;

	return(priv->actions);
}

/**
 * xfdashboard_actor_clear_actions:
 * @self: A #XfdashboardActor
 *
 * Clears the list of actions of @self by removing all actions.
 * See also xfdashboard_actor_remove_action().
 */
void xfdashboard_actor_clear_actions(XfdashboardActor *self)
{
	XfdashboardActorPrivate			*priv;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));

	priv=self->priv;

	/* Iterate through list of actions and detach each one without modifying
	 * list of actions as it will be freed.
	 */
	if(priv->actions)
	{
		g_list_foreach(priv->actions, _xfdashboard_actor_prepare_removal_action, self);
		g_list_free(priv->actions);
		priv->actions=NULL;
	}
}

/**
 * xfdashboard_actor_should_layout:
 * @inWidget: A #GtkWidget
 *
 * Returns whether the widget at @inWidget should contribute to the measuring
 * and allocation of its parent.
 *
 * This is %FALSE for invisible children, but also for children that have their
 * own surface.
 *
 * If widget is a #XfdashboardActor, this is also %FALSE for actor with fixed
 * position or fixed sizes.
 *
 * It is safe to use xfdashboard_actor_should_layout() as general replacement
 * for gtk_widget_should_layout().
 *
 * Returns: %TRUE if child should be included in measuring and allocating or
 *   %FALSE to exlude the child
 */
gboolean xfdashboard_actor_should_layout(GtkWidget *inWidget)
{
	XfdashboardActorPrivate			*priv;

	g_return_val_if_fail(GTK_IS_WIDGET(inWidget) || XFDASHBOARD_IS_ACTOR(inWidget), FALSE);

	/* Widgets of type GtkWidget as well as widgets of type XfdashboardActor
	 * are both derived from GtkWidget and can be handled by
	 * gtk_widget_should_layout().
	 */
	if(!gtk_widget_should_layout(inWidget)) return(FALSE);

	/* If we get here, the widget or the actor should be layouted. If widget is
	 * of type XfdashboardActor, additionally check for fixed position or size.
	 */
	if(XFDASHBOARD_IS_ACTOR(inWidget))
	{
		priv=XFDASHBOARD_ACTOR(inWidget)->priv;

		if(priv->fixedPositionSet ||
			priv->fixedSizeSet)
		{
			return(FALSE);
		}
	}

	/* At last, if we get here, the widget should be layouted */
	return(TRUE);
}

/**
 * xfdashboard_actor_queue_redraw:
 * @inWidget: A #GtkWidget
 *
 * Ensures that a redraw of the widget at @inWidget is scheduled in the paint
 * phase of next frame.
 *
 * If widget is a #XfdashboardActor, the scheduling will be also enforced if
 * the actor is currently redrawn.
 *
 * It is safe to use xfdashboard_actor_queue_redraw() as general replacement
 * for gtk_widget_queue_draw().
 */
void xfdashboard_actor_queue_redraw(GtkWidget *inWidget)
{
	XfdashboardActorPrivate			*priv;

	g_return_if_fail(GTK_IS_WIDGET(inWidget) || XFDASHBOARD_IS_ACTOR(inWidget));

	priv=NULL;

	/* If widget is of type XfdashboardActor, get its private data */
	if(XFDASHBOARD_IS_ACTOR(inWidget))
	{
		priv=XFDASHBOARD_ACTOR(inWidget)->priv;
	}

	/* Check if this widget is currently being snapshotted. If so queue the
	 * redraw until the next tick of GTK, otherwise the "redraw" flag will be
	 * reset when snapshotting ends resulting in this widget not being redrawn.
	 * We queue a "redraw" not a "draw".
	 *
	 * If this widget is currently not being snapshotted, queue a draw just as
	 * usual.
	 */
	if(priv && priv->isInSnapshot)
	{
		/* Check if we are connected to the next tick of GTK already */
		if(!priv->queuedRedrawID)
		{
			/* Connect to next tick of GTK */
			priv->queuedRedrawID=gtk_widget_add_tick_callback(inWidget,
																_xfdashboard_actor_queue_redraw_tick_callback,
																NULL,
																NULL);
		}
	}
		else
		{
			/* This widget is not being snapshotted currently, so queue a draw
			 * as usual.
			 */
			gtk_widget_queue_draw(inWidget);

			/* If a tick callback was connected, remove it because it is not
			 * needed anymore.
			 */
			if(priv && priv->queuedRedrawID)
			{
				gtk_widget_remove_tick_callback(inWidget, priv->queuedRedrawID);
				priv->queuedRedrawID=0;
			}
		}
}

/**
 * xfdashboard_actor_queue_resize:
 * @self: A #XfdashboardActor
 *
 * Ensures that a resize of the widget at @self is scheduled in the paint phase
 * of next frame.
 *
 * If widget is a #XfdashboardActor, the scheduling will be also enforced if
 * the actor is currently in allocation.
 *
 * It is safe to use xfdashboard_actor_queue_resize() as general replacement
 * for gtk_widget_queue_resize().
 */
void xfdashboard_actor_queue_resize(GtkWidget *inWidget)
{
	XfdashboardActorPrivate			*priv;

	g_return_if_fail(GTK_IS_WIDGET(inWidget) || XFDASHBOARD_IS_ACTOR(inWidget));

	priv=NULL;

	/* If widget is of type XfdashboardActor, get its private data */
	if(XFDASHBOARD_IS_ACTOR(inWidget))
	{
		priv=XFDASHBOARD_ACTOR(inWidget)->priv;
	}

	/* Check if this widget is currently being in allocation. If so queue the
	 * resize until the next tick of GTK, otherwise the "resize" flag will be
	 * reset when allocation ends resulting in this widget not being resized
	 * (or size request is silently ignored).
	 *
	 * If this widget is currently not being allocated, queue a resize just as
	 * usual.
	 */
	if(priv && priv->isInAllocation)
	{
		/* Check if we are connected to next tick of GTK already for resize */
		if(!priv->queuedResizeID)
		{
			/* Connect to next tick of GTK */
			priv->queuedResizeID=gtk_widget_add_tick_callback(inWidget,
																_xfdashboard_actor_queue_resize_tick_callback,
																NULL,
																NULL);
		}
	}
		else
		{
			/* This widget is not being snapshotted currently, so queue a draw
			 * as usual.
			 */
			gtk_widget_queue_resize(inWidget);

			/* If a tick callback was connected, remove it because it is not
			 * needed anymore.
			 */
			if(priv && priv->queuedResizeID)
			{
				gtk_widget_remove_tick_callback(inWidget, priv->queuedResizeID);
				priv->queuedResizeID=0;
			}
		}
}
