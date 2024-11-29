/*
 * view: Abstract class for views, optional with scrollbars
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

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/view.h>

#include <glib/gi18n-lib.h>
#include <gtk/gtk.h>

#include <libxfdashboard/enums.h>
#include <libxfdashboard/marshal.h>
#include <libxfdashboard/stylable.h>
// TODO: #include <libxfdashboard/core.h>
// TODO: #include <libxfdashboard/image-content.h>
// TODO: #include <libxfdashboard/utils.h>
// TODO: #include <libxfdashboard/focus-manager.h>
// TODO: #include <libxfdashboard/enums.h>
// TODO: #include <libxfdashboard/compat.h>


/* Define this class in GObject system */
struct _XfdashboardViewPrivate
{
	/* Properties related */
	gchar						*viewID;
	gchar						*viewName;
	XfdashboardImageInfo		*viewIcon;
	XfdashboardViewFitMode		fitMode;
	gboolean					isEnabled;
};

G_DEFINE_ABSTRACT_TYPE_WITH_PRIVATE(XfdashboardView,
									xfdashboard_view,
									XFDASHBOARD_TYPE_ACTOR)

/* Properties */
enum
{
	PROP_0,

	PROP_VIEW_ID,
	PROP_VIEW_NAME,
	PROP_VIEW_ICON,

	PROP_VIEW_FIT_MODE,

	PROP_ENABLED,

	PROP_LAST
};

static GParamSpec* XfdashboardViewProperties[PROP_LAST]={ 0, };

/* Signals */
enum
{
	SIGNAL_ACTIVATED,
	SIGNAL_DEACTIVATED,

	SIGNAL_ENABLED,
	SIGNAL_DISABLED,

	SIGNAL_NAME_CHANGED,
	SIGNAL_ICON_CHANGED,

	// TODO: SIGNAL_SCROLL_TO,
	// TODO: SIGNAL_CHILD_NEEDS_SCROLL,
	// TODO: SIGNAL_CHILD_ENSURE_VISIBLE,

	ACTION_VIEW_ACTIVATE,

	SIGNAL_LAST
};

static guint XfdashboardViewSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Action signal to activate (switch to) this view was emitted */
// TODO: static gboolean _xfdashboard_view_activate(XfdashboardView *self,
											// TODO: XfdashboardFocusable *inSource,
											// TODO: const gchar *inAction,
											// TODO: GdkEvent *inEvent)
// TODO: {
	// TODO: XfdashboardViewPrivate		*priv;
	// TODO: XfdashboardViewpad			*viewpad;
	// TODO: XfdashboardFocusManager		*focusManager;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_VIEW(self), GDK_EVENT_PROPAGATE);

	// TODO: priv=self->priv;

	// TODO: /* Only enabled views can be activated */
	// TODO: if(!priv->isEnabled) return(GDK_EVENT_STOP);

	// TODO: /* Find viewpad which contains this view */
	// TODO: viewpad=_xfdashboard_view_find_viewpad(self);
	// TODO: if(!viewpad) return(GDK_EVENT_STOP);

	// TODO: /* Activate view at viewpad if this view is not the active one */
	// TODO: if(xfdashboard_viewpad_get_active_view(viewpad)!=self)
	// TODO: {
		// TODO: xfdashboard_viewpad_set_active_view(viewpad, self);
	// TODO: }

	// TODO: /* Set focus to view if it has not the focus */
	// TODO: focusManager=xfdashboard_core_get_focus_manager(NULL);
	// TODO: if(XFDASHBOARD_IS_FOCUSABLE(self) &&
		// TODO: !xfdashboard_focus_manager_has_focus(focusManager, XFDASHBOARD_FOCUSABLE(self)))
	// TODO: {
		// TODO: xfdashboard_focus_manager_set_focus(focusManager, XFDASHBOARD_FOCUSABLE(self));
	// TODO: }
	// TODO: g_object_unref(focusManager);

	// TODO: /* Action handled */
	// TODO: return(GDK_EVENT_STOP);
// TODO: }

/* This view was enabled */
static gboolean _xfdashboard_view_enabled(XfdashboardView *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_VIEW(self), FALSE);

	/* If we get here, no signal handler handled this signal (e.g. the viewpad)
	 * and we have to fallback to a default behaviour, i.e. showing this widget.
	 */
	gtk_widget_set_visible(GTK_WIDGET(self), TRUE);

	/* We have handled this signal */
	return(TRUE);
}

/* This view was disabled */
static gboolean _xfdashboard_view_disabled(XfdashboardView *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_VIEW(self), FALSE);

	/* If we get here, no signal handler handled this signal (e.g. the viewpad)
	 * and we have to fallback to a default behaviour, i.e. hiding this widget.
	 */
	gtk_widget_set_visible(GTK_WIDGET(self), FALSE);

	/* We have handled this signal */
	return(TRUE);
}

/* This view was activated */
static gboolean _xfdashboard_view_activated(XfdashboardView *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_VIEW(self), FALSE);

	/* If we get here, no signal handler handled this signal (e.g. the viewpad)
	 * and we have to fallback to a default behaviour, i.e. showing this widget.
	 */
	gtk_widget_set_visible(GTK_WIDGET(self), TRUE);

	/* We have handled this signal */
	return(TRUE);
}

/* This view was deactivated */
static gboolean _xfdashboard_view_deactivated(XfdashboardView *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_VIEW(self), FALSE);

	/* If we get here, no signal handler handled this signal (e.g. the viewpad)
	 * and we have to fallback to a default behaviour, i.e. hiding this widget.
	 */
	gtk_widget_set_visible(GTK_WIDGET(self), FALSE);

	/* We have handled this signal */
	return(TRUE);
}

/* Set view ID */
static void _xfdashboard_view_set_id(XfdashboardView *self, const gchar *inID)
{
	XfdashboardViewPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_VIEW(self));
	g_return_if_fail(inID && *inID);

	priv=self->priv;

	/* Set value if changed */
	if(g_strcmp0(priv->viewID, inID)!=0)
	{
		if(priv->viewID) g_free(priv->viewID);
		priv->viewID=g_strdup(inID);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardViewProperties[PROP_VIEW_ID]);
	}
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_view_dispose(GObject *inObject)
{
	XfdashboardView			*self=XFDASHBOARD_VIEW(inObject);
	XfdashboardViewPrivate	*priv=self->priv;

	/* Release allocated resources */
	if(priv->viewID)
	{
		g_free(priv->viewID);
		priv->viewID=NULL;
	}

	if(priv->viewName)
	{
		g_free(priv->viewName);
		priv->viewName=NULL;
	}

	if(priv->viewIcon)
	{
		xfdashboard_image_info_unref(priv->viewIcon);
		priv->viewIcon=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_view_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_view_set_property(GObject *inObject,
											guint inPropID,
											const GValue *inValue,
											GParamSpec *inSpec)
{
	XfdashboardView		*self=XFDASHBOARD_VIEW(inObject);
	
	switch(inPropID)
	{
		case PROP_VIEW_ID:
			_xfdashboard_view_set_id(self, g_value_get_string(inValue));
			break;

		case PROP_VIEW_NAME:
			xfdashboard_view_set_name(self, g_value_get_string(inValue));
			break;
			
		case PROP_VIEW_ICON:
			xfdashboard_view_set_icon(self, xfdashboard_value_get_image_info(inValue));
			break;

		case PROP_VIEW_FIT_MODE:
			xfdashboard_view_set_view_fit_mode(self, g_value_get_enum(inValue));
			break;

		case PROP_ENABLED:
			xfdashboard_view_set_enabled(self, g_value_get_boolean(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_view_get_property(GObject *inObject,
											guint inPropID,
											GValue *outValue,
											GParamSpec *inSpec)
{
	XfdashboardView		*self=XFDASHBOARD_VIEW(inObject);

	switch(inPropID)
	{
		case PROP_VIEW_ID:
			g_value_set_string(outValue, self->priv->viewID);
			break;

		case PROP_VIEW_NAME:
			g_value_set_string(outValue, self->priv->viewName);
			break;

		case PROP_VIEW_ICON:
			xfdashboard_value_set_image_info(outValue, self->priv->viewIcon);
			break;

		case PROP_VIEW_FIT_MODE:
			g_value_set_enum(outValue, self->priv->fitMode);
			break;

		case PROP_ENABLED:
			g_value_set_boolean(outValue, self->priv->isEnabled);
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
static void xfdashboard_view_class_init(XfdashboardViewClass *klass)
{
	GObjectClass				*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	klass->activated=_xfdashboard_view_activated;
	klass->deactivated=_xfdashboard_view_deactivated;
	klass->enabled=_xfdashboard_view_enabled;
	klass->disabled=_xfdashboard_view_disabled;
	// TODO: klass->view_activate=_xfdashboard_view_activate_view;

	gobjectClass->set_property=_xfdashboard_view_set_property;
	gobjectClass->get_property=_xfdashboard_view_get_property;
	gobjectClass->dispose=_xfdashboard_view_dispose;

	/* Define properties */
	XfdashboardViewProperties[PROP_VIEW_ID]=
		g_param_spec_string("view-id",
							"View ID",
							"The internal ID used to register this type of view",
							NULL,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_CONSTRUCT_ONLY);

	XfdashboardViewProperties[PROP_VIEW_NAME]=
		g_param_spec_string("view-name",
							"View name",
							"Name of view used to display",
							NULL,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	* XfdashboardView:icon:
	*
	* The image info used to load and to display as icon of view.
	*/
	XfdashboardViewProperties[PROP_VIEW_ICON]=
		xfdashboard_param_spec_image_info("view-icon",
											"View icon",
											"The image info for the icon of view used to display",
											G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	XfdashboardViewProperties[PROP_VIEW_FIT_MODE]=
		g_param_spec_enum("view-fit-mode",
							"View fit mode",
							"Defines if view should be fit into viewpad and in which directions it should fit into it",
							XFDASHBOARD_TYPE_VIEW_FIT_MODE,
							XFDASHBOARD_VIEW_FIT_MODE_NONE,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	XfdashboardViewProperties[PROP_ENABLED]=
		g_param_spec_boolean("enabled",
								"Enabled",
								"This flag indicates if is view is enabled and activable",
								TRUE,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardViewProperties);

	/* Define stylable properties */
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardViewProperties[PROP_VIEW_NAME]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardViewProperties[PROP_VIEW_ICON]);

	/* Define signals */
	XfdashboardViewSignals[SIGNAL_ACTIVATED]=
		g_signal_new("activated",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardViewClass, activated),
						g_signal_accumulator_true_handled,
						NULL,
						_xfdashboard_marshal_BOOLEAN__VOID,
						G_TYPE_BOOLEAN,
						0);

	XfdashboardViewSignals[SIGNAL_DEACTIVATED]=
		g_signal_new("deactivated",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardViewClass, deactivated),
						g_signal_accumulator_true_handled,
						NULL,
						_xfdashboard_marshal_BOOLEAN__VOID,
						G_TYPE_BOOLEAN,
						0);

	XfdashboardViewSignals[SIGNAL_ENABLED]=
		g_signal_new("enabled",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardViewClass, enabled),
						g_signal_accumulator_true_handled,
						NULL,
						_xfdashboard_marshal_BOOLEAN__VOID,
						G_TYPE_BOOLEAN,
						0);

	XfdashboardViewSignals[SIGNAL_DISABLED]=
		g_signal_new("disabled",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardViewClass, disabled),
						g_signal_accumulator_true_handled,
						NULL,
						_xfdashboard_marshal_BOOLEAN__VOID,
						G_TYPE_BOOLEAN,
						0);

	XfdashboardViewSignals[SIGNAL_NAME_CHANGED]=
		g_signal_new("name-changed",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardViewClass, name_changed),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__STRING,
						G_TYPE_NONE,
						1,
						G_TYPE_STRING);

	XfdashboardViewSignals[SIGNAL_ICON_CHANGED]=
		g_signal_new("icon-changed",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardViewClass, icon_changed),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__OBJECT,
						G_TYPE_NONE,
						1,
						XFDASHBOARD_TYPE_IMAGE_INFO);

	// TODO: XfdashboardViewSignals[SIGNAL_SCROLL_TO]=
		// TODO: g_signal_new("scroll-to",
						// TODO: G_TYPE_FROM_CLASS(klass),
						// TODO: G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
						// TODO: G_STRUCT_OFFSET(XfdashboardViewClass, scroll_to),
						// TODO: NULL,
						// TODO: NULL,
						// TODO: _xfdashboard_marshal_VOID__FLOAT_FLOAT,
						// TODO: G_TYPE_NONE,
						// TODO: 2,
						// TODO: G_TYPE_FLOAT,
						// TODO: G_TYPE_FLOAT);

	// TODO: XfdashboardViewSignals[SIGNAL_CHILD_NEEDS_SCROLL]=
		// TODO: g_signal_new("child-needs-scroll",
						// TODO: G_TYPE_FROM_CLASS(klass),
						// TODO: G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
						// TODO: G_STRUCT_OFFSET(XfdashboardViewClass, child_needs_scroll),
						// TODO: NULL,
						// TODO: NULL,
						// TODO: _xfdashboard_marshal_BOOLEAN__OBJECT,
						// TODO: G_TYPE_BOOLEAN,
						// TODO: 1,
						// TODO: CLUTTER_TYPE_ACTOR);

	// TODO: XfdashboardViewSignals[SIGNAL_CHILD_ENSURE_VISIBLE]=
		// TODO: g_signal_new("child-ensure-visible",
						// TODO: G_TYPE_FROM_CLASS(klass),
						// TODO: G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
						// TODO: G_STRUCT_OFFSET(XfdashboardViewClass, child_ensure_visible),
						// TODO: NULL,
						// TODO: NULL,
						// TODO: g_cclosure_marshal_VOID__OBJECT,
						// TODO: G_TYPE_NONE,
						// TODO: 1,
						// TODO: CLUTTER_TYPE_ACTOR);

	/* Define actions */
	// TODO: XfdashboardViewSignals[ACTION_VIEW_ACTIVATE]=
		// TODO: g_signal_new("view-activate",
						// TODO: G_TYPE_FROM_CLASS(klass),
						// TODO: G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
						// TODO: G_STRUCT_OFFSET(XfdashboardViewClass, view_activate),
						// TODO: g_signal_accumulator_true_handled,
						// TODO: NULL,
						// TODO: _xfdashboard_marshal_BOOLEAN__OBJECT_STRING_BOXED,
						// TODO: G_TYPE_BOOLEAN,
						// TODO: 3,
						// TODO: XFDASHBOARD_TYPE_FOCUSABLE,
						// TODO: G_TYPE_STRING,
						// TODO: GDK_TYPE_EVENT);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_view_init(XfdashboardView *self)
{
	XfdashboardViewPrivate	*priv;

	priv=self->priv=xfdashboard_view_get_instance_private(self);

	/* Set up default values */
	priv->viewName=NULL;
	priv->viewIcon=NULL;
	priv->fitMode=XFDASHBOARD_VIEW_FIT_MODE_NONE;
	priv->isEnabled=TRUE;

	/* Set up this actor */
	gtk_widget_set_sensitive(GTK_WIDGET(self), TRUE);
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_view_get_id:
 * @self: A #XfdashboardView
 *
 * Returns the ID of view at @self.
 *
 * Returns: The view's ID
 */
const gchar* xfdashboard_view_get_id(XfdashboardView *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_VIEW(self), NULL);

	return(self->priv->viewID);
}

/**
 * xfdashboard_view_has_id:
 * @self: A #XfdashboardView
 * @inID: The requested ID
 *
 * Checks if view at @self has the requested ID at @inID.
 *
 * Returns: %TRUE if view has the requested ID or %FALSE if not.
 */
gboolean xfdashboard_view_has_id(XfdashboardView *self, const gchar *inID)
{
	XfdashboardViewPrivate	*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEW(self), FALSE);
	g_return_val_if_fail(inID && *inID, FALSE);

	priv=self->priv;

	/* Check if requested ID matches the ID of this view */
	if(g_strcmp0(priv->viewID, inID)!=0) return(FALSE);

	/* If we get here the requested ID matches view's ID */
	return(TRUE);
}

/**
 * xfdashboard_view_get_name:
 * @self: A #XfdashboardView
 *
 * Returns the display name of view at @self.
 *
 * Returns: The view's display name
 */
const gchar* xfdashboard_view_get_name(XfdashboardView *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_VIEW(self), NULL);

	return(self->priv->viewName);
}

/**
 * xfdashboard_view_set_name:
 * @self: A #XfdashboardView
 * @inName: The view's display name to set
 *
 * Sets the display name of view at @self to @inName.
 */
void xfdashboard_view_set_name(XfdashboardView *self, const gchar *inName)
{
	XfdashboardViewPrivate	*priv;
	gchar					*oldName;

	g_return_if_fail(XFDASHBOARD_IS_VIEW(self));
	g_return_if_fail(inName && *inName);

	priv=self->priv;

	/* Set value if changed */
	if(g_strcmp0(priv->viewName, inName)!=0)
	{
		/* Remember old value for signal emission */
		oldName=priv->viewName;

		/* Set new value */
		priv->viewName=g_strdup(inName);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardViewProperties[PROP_VIEW_NAME]);
		g_signal_emit(self, XfdashboardViewSignals[SIGNAL_NAME_CHANGED], 0, oldName);

		/* Release old value */
		if(oldName) g_free(oldName);
	}
}

/**
 * xfdashboard_view_get_icon:
 * @self: A #XfdashboardView
 *
 * Returns the image info for icon of view at @self.
 *
 * Returns: (transfer none): The view's icon of type #XfdashboardImageInfo
 */
XfdashboardImageInfo* xfdashboard_view_get_icon(XfdashboardView *self)
{
  g_return_val_if_fail(XFDASHBOARD_IS_VIEW(self), NULL);

  return(self->priv->viewIcon);
}

/**
 * xfdashboard_view_set_name:
 * @self: A #XfdashboardView
 * @inIcon: A #XfdashboardImageInfo used for view's icon
 *
 * Sets the image info for icon of view at @self to @inIcon.
 */
void xfdashboard_view_set_icon(XfdashboardView *self, XfdashboardImageInfo *inIcon)
{
	XfdashboardViewPrivate	*priv;
	XfdashboardImageInfo	*oldIcon;

	g_return_if_fail(XFDASHBOARD_IS_VIEW(self));

	priv=self->priv;

	/* Set value if changed */
	if(!xfdashboard_image_info_equal(priv->viewIcon, inIcon))
	{
		/* Remember old value for signal emission */
		oldIcon=priv->viewIcon;

		/* Set new value */
		priv->viewIcon=xfdashboard_image_info_ref(inIcon);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardViewProperties[PROP_VIEW_ICON]);
		g_signal_emit(self, XfdashboardViewSignals[SIGNAL_ICON_CHANGED], 0, oldIcon);

		/* Release old value */
		if(oldIcon) xfdashboard_image_info_unref(oldIcon);
	}
}

/**
 * xfdashboard_view_get_view_fit_mode:
 * @self: A #XfdashboardView
 *
 * Returns the fit mode for view at @self.
 *
 * Returns: The view's fit mode of type #XfdashboardViewFitMode
 */
XfdashboardViewFitMode xfdashboard_view_get_view_fit_mode(XfdashboardView *self)
{
  g_return_val_if_fail(XFDASHBOARD_IS_VIEW(self), XFDASHBOARD_VIEW_FIT_MODE_NONE);

  return(self->priv->fitMode);
}

/**
 * xfdashboard_view_set_view_fit_mode:
 * @self: A #XfdashboardView
 * @inFitMode: The view's fit mode
 *
 * Sets the fit mode to @inFitMode of view at @self.
 */
void xfdashboard_view_set_view_fit_mode(XfdashboardView *self, XfdashboardViewFitMode inFitMode)
{
	XfdashboardViewPrivate	*priv;
	XfdashboardViewClass	*klass;

	g_return_if_fail(XFDASHBOARD_IS_VIEW(self));

	priv=self->priv;
	klass=XFDASHBOARD_VIEW_GET_CLASS(self);

	/* Set value if changed */
	if(priv->fitMode!=inFitMode)
	{
		/* Set new fit mode */
		priv->fitMode=inFitMode;

		/* Call virtual function for setting fit mode */
		if(klass->set_view_fit_mode)
		{
			klass->set_view_fit_mode(self, inFitMode);
		}

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardViewProperties[PROP_VIEW_FIT_MODE]);
	}
}

/**
 * xfdashboard_action_get_enabled:
 * @self: A #XfdashboardView
 *
 * Returns %TRUE if the view at @self is enabled or %FALSE if it is disabled.
 *
 * Returns: %TRUE if view is enabled or %FALSE if disabled
 */
gboolean xfdashboard_view_get_enabled(XfdashboardView *self)
{
  g_return_val_if_fail(XFDASHBOARD_IS_VIEW(self), FALSE);

  return(self->priv->isEnabled);
}

/**
 * xfdashboard_view_set_enabled:
 * @self: A #XfdashboardView
 * @inEnabled: %TRUE to enable view, %FALSE to disable
 *
 * Enables or disables view at @self. If @inEnabled is set to %TRUE the view
 * will be enabled and if set to %FALSE the view will be disabled.
 */
void xfdashboard_view_set_enabled(XfdashboardView *self, gboolean inIsEnabled)
{
	XfdashboardViewPrivate	*priv;
	guint					signalID;

	g_return_if_fail(XFDASHBOARD_IS_VIEW(self));

	priv=self->priv;

	/* Set value if changed */
	if(priv->isEnabled!=inIsEnabled)
	{
		/* Get signal ID to emit depending on enabled state */
		signalID=(inIsEnabled==TRUE ? SIGNAL_ENABLED : SIGNAL_DISABLED);

		/* Set new enabled state */
		priv->isEnabled=inIsEnabled;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardViewProperties[PROP_ENABLED]);
		g_signal_emit(self, XfdashboardViewSignals[signalID], 0, self);
	}
}

/* Scroll view to requested coordinates */
// TODO: void xfdashboard_view_scroll_to(XfdashboardView *self, gfloat inX, gfloat inY)
// TODO: {
	// TODO: g_return_if_fail(XFDASHBOARD_IS_VIEW(self));

	// TODO: g_signal_emit(self, XfdashboardViewSignals[SIGNAL_SCROLL_TO], 0, inX, inY);
// TODO: }

/* Determine if scrolling is needed to get requested actor visible */
// TODO: gboolean xfdashboard_view_child_needs_scroll(XfdashboardView *self, ClutterActor *inActor)
// TODO: {
	// TODO: gboolean			result;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_VIEW(self), FALSE);
	// TODO: g_return_val_if_fail(CLUTTER_IS_ACTOR(inActor), FALSE);

	// TODO: result=FALSE;

	// TODO: /* Only emit signal if given actor is a child of this view */
	// TODO: if(clutter_actor_contains(CLUTTER_ACTOR(self), inActor))
	// TODO: {
		// TODO: g_signal_emit(self, XfdashboardViewSignals[SIGNAL_CHILD_NEEDS_SCROLL], 0, inActor, &result);
	// TODO: }

	// TODO: return(result);
// TODO: }

/* Ensure that a child of this view is visible by scrolling if needed */
// TODO: void xfdashboard_view_child_ensure_visible(XfdashboardView *self, ClutterActor *inActor)
// TODO: {
	// TODO: g_return_if_fail(XFDASHBOARD_IS_VIEW(self));
	// TODO: g_return_if_fail(CLUTTER_IS_ACTOR(inActor));

	// TODO: /* Only emit signal if given actor is a child of this view */
	// TODO: if(clutter_actor_contains(CLUTTER_ACTOR(self), inActor))
	// TODO: {
		// TODO: g_signal_emit(self, XfdashboardViewSignals[SIGNAL_CHILD_ENSURE_VISIBLE], 0, inActor);
	// TODO: }
// TODO: }

/* Determine if view has the focus */
gboolean xfdashboard_view_has_focus(XfdashboardView *self)
{
	// TODO: XfdashboardViewPrivate		*priv;
	// TODO: XfdashboardFocusManager		*focusManager;
	// TODO: XfdashboardViewpad			*viewpad;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_VIEW(self), FALSE);

	// TODO: priv=self->priv;

	// TODO: /* The view can only have the focus if this view is enabled, active and
	 // TODO: * has the current focus.
	 // TODO: */
	// TODO: if(!priv->isEnabled)
	// TODO: {
		// TODO: return(FALSE);
	// TODO: }

	// TODO: viewpad=_xfdashboard_view_find_viewpad(self);
	// TODO: if(!viewpad)
	// TODO: {
		// TODO: return(FALSE);
	// TODO: }

	// TODO: if(xfdashboard_viewpad_get_active_view(XFDASHBOARD_VIEWPAD(viewpad))!=self)
	// TODO: {
		// TODO: return(FALSE);
	// TODO: }

	// TODO: focusManager=xfdashboard_core_get_focus_manager(NULL);
	// TODO: if(!XFDASHBOARD_IS_FOCUSABLE(self) ||
		// TODO: !xfdashboard_focus_manager_has_focus(focusManager, XFDASHBOARD_FOCUSABLE(self)))
	// TODO: {
		// TODO: g_object_unref(focusManager);
		// TODO: return(FALSE);
	// TODO: }

	// TODO: /* Release allocated resources */
	// TODO: g_object_unref(focusManager);

	/* All tests passed so this view has the focus */
	return(TRUE);
}
