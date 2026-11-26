/*
 * view: Abstract class for views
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
 * SECTION:view
 * @short_description: An abstract base class for all views
 * @include: libxfdashboard/libxfdashboard.h
 *
 * The #XfdashboardView is an abstract class which all views must be a subclass
 * from. It provides a common framework to manage the state, activation,
 * properties and signals.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/view.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/enums.h>
#include <libxfdashboard/marshal.h>
#include <libxfdashboard/stylable.h>
#include <libxfdashboard/view-embeddable.h>
#include <libxfdashboard/debug.h>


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
	SIGNAL_ACTIVATING,
	SIGNAL_ACTIVATED,
	SIGNAL_DEACTIVATING,
	SIGNAL_DEACTIVATED,

	SIGNAL_ENABLING,
	SIGNAL_ENABLED,
	SIGNAL_DISABLING,
	SIGNAL_DISABLED,

	SIGNAL_NAME_CHANGED,
	SIGNAL_ICON_CHANGED,

	ACTION_VIEW_ACTIVATE,

	SIGNAL_LAST
};

static guint XfdashboardViewSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Find the widget embedding this view, i.e. the widget implementing the
 * view embeddable interface and contains this view object.
 */
static XfdashboardViewEmbeddable* _xfdashboard_view_find_view_embedder(XfdashboardView *self)
{
	GtkWidget					*widget;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEW(self), NULL);

	/* Iterate through parent widgets and for each one found, implementing the
	 * view embeddable interface, check if it contains this view.
	 */
	widget=gtk_widget_get_parent(GTK_WIDGET(self));
	while(widget)
	{
		/* Check if this parent actor implements the view embeddable interface
		 *  and contains this view.
		 */
		if(XFDASHBOARD_IS_VIEW_EMBEDDABLE(widget) &&
			xfdashboard_view_embeddable_has_view(XFDASHBOARD_VIEW_EMBEDDABLE(widget), self))
		{
			/* We found the widget responsible to handle this view, return it */
			return(XFDASHBOARD_VIEW_EMBEDDABLE(widget));
		}

		/* Continue with next parent actor */
		widget=gtk_widget_get_parent(widget);
	}

	/* If we get here, no appropiate widget not be found, so return NULL */
	return(NULL);
}

/* Action signal to activate (switch to) this view was emitted */
static gboolean _xfdashboard_view_activate_view(XfdashboardView *self,
												XfdashboardFocusable *inSource,
												const gchar *inAction)
{
	gboolean		activated;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEW(self), GDK_EVENT_PROPAGATE);

	/* Activate view */
	activated=xfdashboard_view_activate(self);

	/* Action handled */
	return(activated ? GDK_EVENT_STOP : GDK_EVENT_PROPAGATE);
}

/* This view was enabled */
static void _xfdashboard_view_enabled(XfdashboardView *self)
{
	g_return_if_fail(XFDASHBOARD_IS_VIEW(self));

	/* If we get here, no signal handler handled this signal (e.g. the viewpad)
	 * and we have to fallback to a default behaviour, i.e. showing this widget.
	 */
	gtk_widget_set_visible(GTK_WIDGET(self), TRUE);
}

/* This view was disabled */
static void _xfdashboard_view_disabled(XfdashboardView *self)
{
	g_return_if_fail(XFDASHBOARD_IS_VIEW(self));

	/* If we get here, no signal handler handled this signal (e.g. the viewpad)
	 * and we have to fallback to a default behaviour, i.e. hiding this widget.
	 */
	gtk_widget_set_visible(GTK_WIDGET(self), FALSE);
}

/* This view was activated */
static void _xfdashboard_view_activated(XfdashboardView *self)
{
	g_return_if_fail(XFDASHBOARD_IS_VIEW(self));

	/* If we get here, no signal handler handled this signal (e.g. the viewpad)
	 * and we have to fallback to a default behaviour, i.e. showing this widget.
	 */
	gtk_widget_set_visible(GTK_WIDGET(self), TRUE);
}

/* This view was deactivated */
static void _xfdashboard_view_deactivated(XfdashboardView *self)
{
	g_return_if_fail(XFDASHBOARD_IS_VIEW(self));

	/* If we get here, no signal handler handled this signal (e.g. the viewpad)
	 * and we have to fallback to a default behaviour, i.e. hiding this widget.
	 */
	gtk_widget_set_visible(GTK_WIDGET(self), FALSE);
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
	klass->view_activate=_xfdashboard_view_activate_view;

	gobjectClass->set_property=_xfdashboard_view_set_property;
	gobjectClass->get_property=_xfdashboard_view_get_property;
	gobjectClass->dispose=_xfdashboard_view_dispose;

	/* Define properties */
	/**
	* XfdashboardView:view-id:
	*
	* The unique internal ID of view used for registration and references.
	*/
	XfdashboardViewProperties[PROP_VIEW_ID]=
		g_param_spec_string("view-id",
							"View ID",
							"The internal ID used to register this type of view",
							NULL,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_CONSTRUCT_ONLY);

	/**
	* XfdashboardView:view-name:
	*
	* The display name of view.
	*/
	XfdashboardViewProperties[PROP_VIEW_NAME]=
		g_param_spec_string("view-name",
							"View name",
							"Name of view used to display",
							NULL,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	* XfdashboardView:view-icon:
	*
	* The image info used to load and to display the icon of view.
	*/
	XfdashboardViewProperties[PROP_VIEW_ICON]=
		xfdashboard_param_spec_image_info("view-icon",
											"View icon",
											"The image info for the icon of view used to display",
											G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	* XfdashboardView:view-fit-mode:
	*
	* Whether the view should be fit into view embedder and in which directions
	* it should fit.
	*/
	XfdashboardViewProperties[PROP_VIEW_FIT_MODE]=
		g_param_spec_enum("view-fit-mode",
							"View fit mode",
							"Whether the view should be fit into view embedder and in which directions it should fit",
							XFDASHBOARD_TYPE_VIEW_FIT_MODE,
							XFDASHBOARD_VIEW_FIT_MODE_NONE,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	* XfdashboardView:enabled:
	*
	* A flag indicating if view is enabled and activable.
	*/
	XfdashboardViewProperties[PROP_ENABLED]=
		g_param_spec_boolean("enabled",
								"Enabled",
								"This flag indicates if view is enabled and activable",
								TRUE,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardViewProperties);

	/* Define stylable properties */
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardViewProperties[PROP_VIEW_NAME]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardViewProperties[PROP_VIEW_ICON]);

	/* Define signals */
	/**
	 * XfdashboardView::activating:
	 * @self: The #XfdashboardView
	 *
	 * The ::activated signal is emitted when the view is going to be activated.
	 */
	XfdashboardViewSignals[SIGNAL_ACTIVATING]=
		g_signal_new("activating",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardViewClass, activating),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);

	/**
	 * XfdashboardView::activated:
	 * @self: The #XfdashboardView
	 *
	 * The ::activated signal is emitted when the view was activated.
	 */
	XfdashboardViewSignals[SIGNAL_ACTIVATED]=
		g_signal_new("activated",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardViewClass, activated),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);

	/**
	 * XfdashboardView::deactivating:
	 * @self: The #XfdashboardView
	 *
	 * The ::deactivating signal is emitted when the view is going to be
	 * deactivated.
	 */
	XfdashboardViewSignals[SIGNAL_DEACTIVATING]=
		g_signal_new("deactivating",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardViewClass, deactivating),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);

	/**
	 * XfdashboardView::deactivated:
	 * @self: The #XfdashboardView
	 *
	 * The ::deactivated signal is emitted when the view was deactivated.
	 */
	XfdashboardViewSignals[SIGNAL_DEACTIVATED]=
		g_signal_new("deactivated",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardViewClass, deactivated),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);

	/**
	 * XfdashboardView::enabling:
	 * @self: The #XfdashboardView
	 *
	 * The ::enabling signal is emitted when the view is going to be enabled.
	 */
	XfdashboardViewSignals[SIGNAL_ENABLING]=
		g_signal_new("enabling",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardViewClass, enabling),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);

	/**
	 * XfdashboardView::enabled:
	 * @self: The #XfdashboardView
	 *
	 * The ::enabled signal is emitted when the view was enabled.
	 */
	XfdashboardViewSignals[SIGNAL_ENABLED]=
		g_signal_new("enabled",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardViewClass, enabled),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);

	/**
	 * XfdashboardView::disabling:
	 * @self: The #XfdashboardView
	 *
	 * The ::disabling signal is emitted when the view is going to be disabled.
	 */
	XfdashboardViewSignals[SIGNAL_DISABLING]=
		g_signal_new("disabling",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardViewClass, disabling),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);

	/**
	 * XfdashboardView::disabled:
	 * @self: The #XfdashboardView
	 *
	 * The ::disabled signal is emitted when the view was disabled.
	 */
	XfdashboardViewSignals[SIGNAL_DISABLED]=
		g_signal_new("disabled",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardViewClass, disabled),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);

	/**
	 * XfdashboardView::name-changed:
	 * @self: The #XfdashboardView
	 * @inOldName: The old name of view
	 *
	 * The ::name-changed signal is emitted when the name of view was changed.
	 * The old name of view is provided at @inOldName and the new name can be
	 * retrieved by calling xfdashboard_view_get_name().
	 */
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

	/**
	 * XfdashboardView::icon-changed:
	 * @self: The #XfdashboardView
	 * @inOldIcon: The old icon of view
	 *
	 * The ::icon-changed signal is emitted when the icon of view was changed.
	 * The old icon of view is provided at @inOldIcon and the new icon can be
	 * retrieved by calling xfdashboard_view_get_icon().
	 */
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

	/* Define actions */
	/**
	 * XfdashboardView::view-activate:
	 * @self: A #XfdashboardView
	 * @inFocusable: The source #XfdashboardFocusable which send this signal
	 * @inAction: A string containing the action (that is this signal name)
	 *
	 * The ::XfdashboardView signal is an action and when emitted it causes the
	 * view embedder of this view to deactivate its current active view and to
	 * activate this view.
	 *
	 * Note: This action can be used at key bindings.
	 */
	XfdashboardViewSignals[ACTION_VIEW_ACTIVATE]=
		g_signal_new("view-activate",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
						G_STRUCT_OFFSET(XfdashboardViewClass, view_activate),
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
 * xfdashboard_view_set_icon:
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
		priv->viewIcon=NULL;
		if(inIcon) priv->viewIcon=xfdashboard_image_info_ref(inIcon);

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
		/* Get signal ID to emit depending on enabled state to reach before
		 * the state is changed, then emit the signal,
		 */
		signalID=(inIsEnabled==TRUE ? SIGNAL_ENABLING : SIGNAL_DISABLING);
		g_signal_emit(self, XfdashboardViewSignals[signalID], 0);

		/* Set new enabled state */
		priv->isEnabled=inIsEnabled;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardViewProperties[PROP_ENABLED]);

		/* Get signal ID to emit depending on enabled state to reach after
		 * the new enabled state was set.
		 */
		signalID=(inIsEnabled==TRUE ? SIGNAL_ENABLED : SIGNAL_DISABLED);
		g_signal_emit(self, XfdashboardViewSignals[signalID], 0);
	}
}

/**
 * xfdashboard_view_scroll_to:
 * @self: A #XfdashboardView
 * @inX: The x-coordinate to scroll viewport to
 * @inY: The y-coordinate to scroll viewport to
 *
 * Asks the view embedding action of this view at @self to move the upper-left
 * of the view to the position as specified in @inX,@inY.
 */
void xfdashboard_view_scroll_to(XfdashboardView *self, gint inX, gint inY)
{
	XfdashboardViewEmbeddable	*viewEmbedder;

	g_return_if_fail(XFDASHBOARD_IS_VIEW(self));
	g_return_if_fail(inX>=0);
	g_return_if_fail(inY>=0);

	/* Find widget embedding this view */
	viewEmbedder=_xfdashboard_view_find_view_embedder(self);
	if(!viewEmbedder)
	{
		XFDASHBOARD_DEBUG(self, ACTOR,
							"Cannot find the embedder of view %s to scroll to position (%d,%d)",
							G_OBJECT_TYPE_NAME(self),
							inX, inY);
		return;
	}

	/* Ask view embedder to scroll to requested position */
	xfdashboard_view_embeddable_scroll_to(viewEmbedder, self, inX, inY);
}

/**
 * xfdashboard_view_need_scroll_for_child:
 * @self: A #XfdashboardView
 * @inChild: The #GtkWidget to ensure to be visible in view
 * @outX: (out) (nullable): Return location for the X coordinate to scroll to
 * @outY: (out) (nullable): Return location for the Y coordinate to scroll to
 *
 * Determines if scrolling is needed to get the widget at @inChild of view at
 * @self visible. If scrolling is needed, %TRUE will be returned and the
 * position to scroll to is stored at @outX and @outY. The widget at @inChild
 * must be a decendant widget of @self or it will return %FALSE.
 *
 * Returns: %TRUE if scrolling will be needed to get widget visible, otherwise
 *   %FALSE
 */
gboolean xfdashboard_view_need_scroll_for_child(XfdashboardView *self, GtkWidget *inChild, gint *outX, gint *outY)
{
	XfdashboardViewEmbeddable	*viewEmbedder;
	gboolean					needScrolling;
	gint						x, y;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEW(self), FALSE);
	g_return_val_if_fail(GTK_IS_WIDGET(inChild), FALSE);

	/* Find widget embedding this view */
	viewEmbedder=_xfdashboard_view_find_view_embedder(self);
	if(!viewEmbedder)
	{
		XFDASHBOARD_DEBUG(self, ACTOR,
							"Cannot find the embedder of view %s to determine if scrolling is needed for child of type %s",
							G_OBJECT_TYPE_NAME(self),
							G_OBJECT_TYPE_NAME(inChild));
		return(FALSE);
	}

	/* Ask view embedder if scrolling is needed to get child is visible */
	needScrolling=xfdashboard_view_embeddable_need_scroll_for_child(viewEmbedder, self, inChild, &x, &y);

	/* Store position to scroll to if scrolling is needed */
	if(needScrolling)
	{
		if(outX) *outX=x;
		if(outY) *outY=y;
	}

	/* Return result of asking view embedder */
	return(needScrolling);
}

/**
 * xfdashboard_view_child_ensure_visible:
 * @self: A #XfdashboardView
 * @inChild: The #GtkWidget to ensure to be visible in view
 *
 * Ensures that the widget at @inChild visible of view at @self is visible by
 * scrolling the view if needed. The widget at @inChild must be a decendant
 * widget of @self.
 */
void xfdashboard_view_child_ensure_visible(XfdashboardView *self, GtkWidget *inChild)
{
	XfdashboardViewEmbeddable	*viewEmbedder;

	g_return_if_fail(XFDASHBOARD_IS_VIEW(self));
	g_return_if_fail(GTK_IS_WIDGET(inChild));

	/* Find widget embedding this view */
	viewEmbedder=_xfdashboard_view_find_view_embedder(self);
	if(!viewEmbedder)
	{
		XFDASHBOARD_DEBUG(self, ACTOR,
							"Cannot find the embedder of view %s to ensure the child of type %s is visible",
							G_OBJECT_TYPE_NAME(self),
							G_OBJECT_TYPE_NAME(inChild));
		return;
	}

	/* Tell view embedder to ensure child is visible */
	xfdashboard_view_embeddable_child_ensure_visible(viewEmbedder, self, inChild);
}

/**
 * xfdashboard_view_has_focus:
 * @self: A #XfdashboardView
 *
 * Returns %TRUE if the view at @self has the active focus, otherwise %FALSE.
 * A view can only have the active focus if the view is enabled, the active view
 * and has the focus at focus manager.
 *
 * Returns: %TRUE if view has the focus, otherwise %FALSE 
 */
gboolean xfdashboard_view_has_focus(XfdashboardView *self)
{
	XfdashboardViewPrivate		*priv;
	XfdashboardViewEmbeddable	*viewEmbedder;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEW(self), FALSE);

	priv=self->priv;

	/* The view can only have the focus if this view is enabled, active and
	 * has the current focus.
	 */
	if(!priv->isEnabled)
	{
		return(FALSE);
	}

	viewEmbedder=_xfdashboard_view_find_view_embedder(self);
	if(!viewEmbedder)
	{
		return(FALSE);
	}

	if(xfdashboard_view_embeddable_get_active_view(viewEmbedder)!=self)
	{
		return(FALSE);
	}

	if(!XFDASHBOARD_IS_FOCUSABLE(self) ||
		!xfdashboard_focusable_has_focus(XFDASHBOARD_FOCUSABLE(self)))
	{
		return(FALSE);
	}

	/* All tests passed so this view has the focus */
	return(TRUE);
}

/**
 * xfdashboard_view_activate:
 * @self: A #XfdashboardView
 *
 * Tries to activate the view  at @self to become the active view. A view can
 * only be activated if the view is enabled.
 *
 * Returns: %TRUE if view was activated, otherwise %FALSE 
 */
gboolean xfdashboard_view_activate(XfdashboardView *self)
{
	XfdashboardViewPrivate		*priv;
	XfdashboardViewEmbeddable	*viewEmbedder;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEW(self), FALSE);

	priv=self->priv;

	/* Only enabled views can be activated */
	if(!priv->isEnabled) return(FALSE);

	/* Find widget embedding this view */
	viewEmbedder=_xfdashboard_view_find_view_embedder(self);
	if(!viewEmbedder)
	{
		XFDASHBOARD_DEBUG(self, ACTOR,
							"Cannot find the embedder of view %s to activate view",
							G_OBJECT_TYPE_NAME(self));
		return(FALSE);
	}

	/* Activate view at view embedder if this view is not the active one */
	if(xfdashboard_view_embeddable_get_active_view(viewEmbedder)!=self)
	{
		xfdashboard_view_embeddable_set_active_view(viewEmbedder, self);
	}

	/* Set focus to view if it has not the focus */
	if(XFDASHBOARD_IS_FOCUSABLE(self) &&
		!xfdashboard_focusable_has_focus(XFDASHBOARD_FOCUSABLE(self)))
	{
		xfdashboard_focusable_move_focus_to(XFDASHBOARD_FOCUSABLE(self));
	}

	/* View was activated */
	return(TRUE);
}
