/*
 * view-mode: A view mode selectable in views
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
 * SECTION:view-mode
 * @short_description: A view mode used in views implementing the view modable
 *   interface
 * @include: libxfdashboard/libxfdashboard.h
 *
 * The #XfdashboardViewMode is an object holding the information aboud a view
 * mode like its ID, name and the icon. View modes are used to switch between
 * different apperances of a view implementing the #XfdashboardViewModable
 * interface.
 *
 * A view mode has to be created by the view implementing the interface
 * #XfdashboardViewModable by calling xfdashboard_view_modable_add_view_mode().
 *
 * The view created a view mode can be retrieved from its property
 * #XfdashboardViewMode:view-modable.
 *
 * These views should connect to the following signals of #XfdashboardViewMode
 * at each created view mode: #XfdashboardViewMode::activate,
 * #XfdashboardViewMode::deactivate, #XfdashboardViewMode::layout-changed,
 * #XfdashboardViewMode::create-child and #XfdashboardViewMode::find-child.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/view-mode.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/enums.h>
#include <libxfdashboard/marshal.h>
#include <libxfdashboard/stylable.h>
#include <libxfdashboard/utils.h>
#include <libxfdashboard/view-modable.h>
#include <libxfdashboard/debug.h>


/* Define this interface in GObject system */
static void _xfdashboard_view_mode_stylable_iface_init(XfdashboardStylableInterface *iface);

typedef struct _XfdashboardViewModePrivate		XfdashboardViewModePrivate;
struct _XfdashboardViewModePrivate
{
	/* Instance related */
	XfdashboardViewModable			*viewModable;
	gchar							*id;
	gchar							*name;
	XfdashboardImageInfo			*icon;
};

G_DEFINE_TYPE_WITH_CODE(XfdashboardViewMode,
						xfdashboard_view_mode,
						G_TYPE_OBJECT,
						G_ADD_PRIVATE(XfdashboardViewMode)
						G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_STYLABLE, _xfdashboard_view_mode_stylable_iface_init))

/* Properties */
enum
{
	PROP_0,

	PROP_VIEW_MODABLE,

	PROP_ID,
	PROP_NAME,
	PROP_ICON,

	/* Overriden properties of interface: XfdashboardStylable */
	PROP_STYLE_CLASSES,
	PROP_STYLE_PSEUDO_CLASSES,

	PROP_LAST
};

static GParamSpec* XfdashboardViewModeProperties[PROP_LAST]={ 0, };

/* Signals */
enum
{
	SIGNAL_NAME_CHANGED,
	SIGNAL_ICON_CHANGED,

	ACTION_ACTIVATE,
	ACTION_DEACTIVATE,
	ACTION_LAYOUT_CHANGED,
	ACTION_CREATE_CHILD,
	ACTION_FIND_CHILD,

	SIGNAL_LAST
};

static guint XfdashboardViewModeSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Set view modable creating and using this view mode */
static void _xfdashboard_view_mode_set_view_modable(XfdashboardViewMode *self, XfdashboardViewModable *inViewModable)
{
	XfdashboardViewModePrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_MODE(self));
	g_return_if_fail(XFDASHBOARD_IS_VIEW_MODABLE(inViewModable));

	priv=self->priv;

	/* Set value if changed */
	if(priv->viewModable!=inViewModable)
	{
		/* Set new value */
		priv->viewModable=inViewModable;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardViewModeProperties[PROP_VIEW_MODABLE]);
	}
}

/* Set ID of view mode */
static void _xfdashboard_view_mode_set_id(XfdashboardViewMode *self, const gchar *inID)
{
	XfdashboardViewModePrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_MODE(self));
	g_return_if_fail(inID && *inID);
	g_return_if_fail(xfdashboard_is_valid_id(inID));

	priv=self->priv;

	/* Set value if changed */
	if(g_strcmp0(priv->id, inID)!=0)
	{
		/* Release old value */
		if(priv->id)
		{
			/* Remove old value from stylable classes */
			xfdashboard_stylable_remove_class(XFDASHBOARD_STYLABLE(self), priv->id);

			/* Release old value */
			g_free(priv->id);
			priv->id=NULL;
		}

		/* Set new value */
		priv->id=g_strdup(inID);
		xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(self), priv->id);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardViewModeProperties[PROP_ID]);
	}
}

/* Set name of view mode */
static void _xfdashboard_view_mode_set_name(XfdashboardViewMode *self, const gchar *inName)
{
	XfdashboardViewModePrivate		*priv;
	gchar							*oldName;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_MODE(self));
	g_return_if_fail(inName && *inName);

	priv=self->priv;

	/* Set value if changed */
	if(g_strcmp0(priv->name, inName)!=0)
	{
		/* Remember old value for signal emission */
		oldName=priv->name;

		/* Set new value */
		priv->name=g_strdup(inName);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardViewModeProperties[PROP_NAME]);
		g_signal_emit(self, XfdashboardViewModeSignals[SIGNAL_NAME_CHANGED], 0, oldName);

		/* Release old value */
		if(oldName) g_free(oldName);
	}
}

/* Set icon of view mode */
static void _xfdashboard_view_mode_set_icon(XfdashboardViewMode *self, XfdashboardImageInfo *inIcon)
{
	XfdashboardViewModePrivate		*priv;
	XfdashboardImageInfo			*oldIcon;

	g_return_if_fail(XFDASHBOARD_IS_VIEW_MODE(self));

	priv=self->priv;

	/* Set value if changed */
	if(!xfdashboard_image_info_equal(priv->icon, inIcon))
	{
		/* Remember old value for signal emission */
		oldIcon=priv->icon;

		/* Set new value */
		priv->icon=NULL;
		if(inIcon) priv->icon=xfdashboard_image_info_ref(inIcon);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardViewModeProperties[PROP_ICON]);
		g_signal_emit(self, XfdashboardViewModeSignals[SIGNAL_ICON_CHANGED], 0, oldIcon);

		/* Release old value */
		if(oldIcon) xfdashboard_image_info_unref(oldIcon);
	}
}


/* IMPLEMENTATION: Interface XfdashboardStylable */

static XfdashboardStylable* _xfdashboard_view_mode_stylable_get_parent(XfdashboardStylable *inStylable)
{
	XfdashboardViewMode				*self;
	XfdashboardViewModePrivate		*priv;
	XfdashboardStylable				*parent;

	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_MODE(inStylable), NULL);

	self=XFDASHBOARD_VIEW_MODE(inStylable);
	priv=self->priv;
	parent=NULL;

	/* Return view modable as parent if it is a stylable object */
	if(priv->viewModable && XFDASHBOARD_IS_STYLABLE(priv->viewModable))
	{
		parent=XFDASHBOARD_STYLABLE(priv->viewModable);
	}

	return(parent);
}

/* Interface initialization
 * Set up default functions
 */
static void _xfdashboard_view_mode_stylable_iface_init(XfdashboardStylableInterface *iface)
{
	iface->get_parent=_xfdashboard_view_mode_stylable_get_parent;
}


/* IMPLEMENTATION: GObject */

/* This object was constructed */
static void _xfdashboard_view_mode_constructed(GObject *inObject)
{
	/* Chain up to call default constructed function first */
	G_OBJECT_CLASS(xfdashboard_view_mode_parent_class)->constructed(inObject);

	/* Style view mode */
	xfdashboard_stylable_invalidate(XFDASHBOARD_STYLABLE(inObject));
}

/* Dispose this object */
static void _xfdashboard_view_mode_dispose(GObject *inObject)
{
	XfdashboardViewMode				*self=XFDASHBOARD_VIEW_MODE(inObject);
	XfdashboardViewModePrivate		*priv=self->priv;

	/* Release allocated resources */
	if(priv->id)
	{
		g_free(priv->id);
		priv->id=NULL;
	}

	if(priv->name)
	{
		g_free(priv->name);
		priv->name=NULL;
	}

	if(priv->icon)
	{
		xfdashboard_image_info_unref(priv->icon);
		priv->icon=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_view_mode_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_view_mode_set_property(GObject *inObject,
												guint inPropID,
												const GValue *inValue,
												GParamSpec *inSpec)
{
	XfdashboardViewMode				*self;

	self=XFDASHBOARD_VIEW_MODE(inObject);

	switch(inPropID)
	{
		case PROP_VIEW_MODABLE:
			_xfdashboard_view_mode_set_view_modable(self, g_value_get_object(inValue));
			break;

		case PROP_ID:
			_xfdashboard_view_mode_set_id(self, g_value_get_string(inValue));
			break;

		case PROP_NAME:
			_xfdashboard_view_mode_set_name(self, g_value_get_string(inValue));
			break;

		case PROP_ICON:
			_xfdashboard_view_mode_set_icon(self, xfdashboard_value_get_image_info(inValue));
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
static void _xfdashboard_view_mode_get_property(GObject *inObject,
												guint inPropID,
												GValue *outValue,
												GParamSpec *inSpec)
{
	XfdashboardViewMode				*self;
	XfdashboardViewModePrivate		*priv;

	self=XFDASHBOARD_VIEW_MODE(inObject);
	priv=self->priv;

	switch(inPropID)
	{
		case PROP_VIEW_MODABLE:
			g_value_set_object(outValue, priv->viewModable);
			break;

		case PROP_ID:
			g_value_set_string(outValue, priv->id);
			break;

		case PROP_NAME:
			g_value_set_string(outValue, priv->name);
			break;

		case PROP_ICON:
			xfdashboard_value_set_image_info(outValue, priv->icon);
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
static void xfdashboard_view_mode_class_init(XfdashboardViewModeClass *klass)
{
	GObjectClass					*gobjectClass=G_OBJECT_CLASS(klass);
	XfdashboardStylableInterface	*stylableIface;

	/* Get interface class of XfdashboardStylable */
	stylableIface=g_type_default_interface_ref(XFDASHBOARD_TYPE_STYLABLE);

	/* Override functions */
	gobjectClass->constructed=_xfdashboard_view_mode_constructed;
	gobjectClass->dispose=_xfdashboard_view_mode_dispose;
	gobjectClass->set_property=_xfdashboard_view_mode_set_property;
	gobjectClass->get_property=_xfdashboard_view_mode_get_property;

	/* Define properties */
	/**
	* XfdashboardViewMode:view-modable:
	*
	* The view implementing the view modable interface which created this view
	* mode and to which is refers to.
	*/
	XfdashboardViewModeProperties[PROP_VIEW_MODABLE]=
		g_param_spec_object("view-modable",
							"View modable",
							"The view modable using this view mode",
							XFDASHBOARD_TYPE_VIEW_MODABLE,
							G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS);

	/**
	* XfdashboardViewMode:id:
	*
	* The unique ID of view mode.
	*/
	XfdashboardViewModeProperties[PROP_ID]=
		g_param_spec_string("id",
							"ID",
							"The unique ID",
							NULL,
							G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS);

	/**
	* XfdashboardViewMode:name:
	*
	* The name of view mode, e.g. used to display.
	*/
	XfdashboardViewModeProperties[PROP_NAME]=
		g_param_spec_string("name",
							"Name",
							"The name of view mode",
							NULL,
							G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS);

	/**
	* XfdashboardViewMode:icon:
	*
	* The icon of view mode.
	*/
	XfdashboardViewModeProperties[PROP_ICON]=
		xfdashboard_param_spec_image_info("icon",
											"Icon",
											"The icon of view mode",
											G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardViewMode:style-classes:
	 *
	 * A string containing the CSS classes set at this actor. If this actor has
	 * multiple classes set, each class is seperated with a dot. Only the first
	 * class is not prefixed by a dot.
	 */
	XfdashboardViewModeProperties[PROP_STYLE_CLASSES]=
		g_param_spec_override("style-classes",
								g_object_interface_find_property(stylableIface, "style-classes"));

	/**
	 * XfdashboardViewMode:style-pseudo-classes:
	 *
	 * A string containing the CSS pseudo classes set at this actor. If this
	 * actor has multiple pseudo classes set, each pseudo class is seperated
	 * with a colon. Only the first pseudo class is not prefixed by a colon.
	 */
	XfdashboardViewModeProperties[PROP_STYLE_PSEUDO_CLASSES]=
		g_param_spec_override("style-pseudo-classes",
								g_object_interface_find_property(stylableIface, "style-pseudo-classes"));

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardViewModeProperties);

	/* Define stylable properties */
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardViewModeProperties[PROP_NAME]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardViewModeProperties[PROP_ICON]);

	/* Define signals */
	/**
	* XfdashboardViewMode::name-changed:
	* @self: The #XfdashboardViewMode
	* @inOldName: The old name of view mode
	*
	* The ::name-changed signal is emitted when the name of view mode was
	* changed. The old name of view mode is provided at @inOldName and the new
	* name can be retrieved by calling xfdashboard_view_mode_get_name().
	*/
	XfdashboardViewModeSignals[SIGNAL_NAME_CHANGED]=
		g_signal_new("name-changed",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						0,
						NULL,
						NULL,
						g_cclosure_marshal_VOID__STRING,
						G_TYPE_NONE,
						1,
						G_TYPE_STRING);

	/**
	* XfdashboardViewMode::icon-changed:
	* @self: The #XfdashboardViewMode
	* @inOldIcon: The old icon of view
	*
	* The ::icon-changed signal is emitted when the icon of view mode was
	* changed. The old icon of view is provided at @inOldIcon and the new icon
	* can be retrieved by calling xfdashboard_view_mode_get_icon().
	*/
	XfdashboardViewModeSignals[SIGNAL_ICON_CHANGED]=
		g_signal_new("icon-changed",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						0,
						NULL,
						NULL,
						g_cclosure_marshal_VOID__OBJECT,
						G_TYPE_NONE,
						1,
						XFDASHBOARD_TYPE_IMAGE_INFO);

	/* Define actions */
	/**
	 * XfdashboardViewMode::activate:
	 * @self: A #XfdashboardViewMode
	 *
	 * The ::activate signal is an action and when emitted the connected signal
	 * handlers should set up their view for the view mode at @self.
	 */
	XfdashboardViewModeSignals[ACTION_ACTIVATE]=
		g_signal_new("activate",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
						0,
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);

	/**
	 * XfdashboardViewMode::deactivate:
	 * @self: A #XfdashboardViewMode
	 *
	 * The ::deactivate signal is an action and when emitted the connected
	 * signal handlers should clean up their view from used of the view mode at
	 * @self and reset their view for use of another view mode.
	 */
	XfdashboardViewModeSignals[ACTION_DEACTIVATE]=
		g_signal_new("deactivate",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
						0,
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);

	/**
	 * XfdashboardViewMode::layout-changed:
	 * @self: A #XfdashboardViewMode
	 *
	 * The ::layout-changed signal is an action and when emitted the connected
	 * signal handlers should relayout the children of their view for the view
	 * mode at @self.
	 */
	XfdashboardViewModeSignals[ACTION_LAYOUT_CHANGED]=
		g_signal_new("layout-changed",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
						0,
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);

	/**
	 * XfdashboardViewMode::create-child:
	 * @self: A #XfdashboardViewMode
	 * @inHint: A pointer containing a hint for prepare or %NULL
	 *
	 * The ::create-child signal is an action and when emitted the connected
	 * signal handlers should create and set up a #GtkWidget for use with the
	 * view mode at @self. The hint at @inHint can be of any type (converted to
	 * a #GPOINTER) and is view specific but will provided additional
	 * information what the widget is used for.
	 *
	 * This action is usually called by a view when it needs to create a new
	 * widget which is going zo be added to the view.
	 *
	 * Returns: The #GtkWidget
	 */
	XfdashboardViewModeSignals[ACTION_CREATE_CHILD]=
		g_signal_new("create-child",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
						0,
						NULL,
						NULL,
						_xfdashboard_marshal_OBJECT__POINTER,
						GTK_TYPE_WIDGET,
						1,
						G_TYPE_POINTER);

	/**
	 * XfdashboardViewMode::find-child:
	 * @self: A #XfdashboardViewMode
	 * @inChild: The #GtkWidget to begin the search
	 * @inDirection: The target direction of type #XfdashboardSelectionTarget
	 *
	 * The ::find-child signal is an action and when emitted the connected
	 * signal handlers should look up the next child widget depending on the
	 * target direction at @inDirection beginning at the provided widget at
	 * @inChild for view mode at @self.
	 *
	 * It does not make sense to connect multiple signal handlers to this
	 * action, so the value of the first signal handler is returned, see
	 * g_signal_accumulator_first_wins().
	 *
	 * Returns: The found child of type #GtkWidget
	 */
	XfdashboardViewModeSignals[ACTION_FIND_CHILD]=
		g_signal_new("find-child",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
						0,
						g_signal_accumulator_first_wins,
						NULL,
						_xfdashboard_marshal_OBJECT__OBJECT_ENUM,
						GTK_TYPE_WIDGET,
						2,
						GTK_TYPE_WIDGET,
						XFDASHBOARD_TYPE_SELECTION_TARGET);

	/* Release allocated resources */
	g_type_default_interface_unref(stylableIface);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_view_mode_init(XfdashboardViewMode *self)
{
	XfdashboardViewModePrivate		*priv;

	self->priv=priv=xfdashboard_view_mode_get_instance_private(self);

	/* Set up default values */
	priv->viewModable=NULL;
	priv->id=NULL;
	priv->name=NULL;
	priv->icon=NULL;
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_view_mode_get_id:
 * @self: A #XfdashboardViewMode
 *
 * Gets the ID of view mode at @self.
 *
 * Returns: (transfer none): The ID of view mode
 */
const gchar* xfdashboard_view_mode_get_id(const XfdashboardViewMode *self)
{
	g_return_val_if_fail(self, NULL);

	return(self->priv->id);
}

/**
 * xfdashboard_view_mode_get_name:
 * @self: A #XfdashboardViewMode
 *
 * Gets the name of view mode at @self.
 *
 * Returns: (transfer none): The name of view mode
 */
const gchar* xfdashboard_view_mode_get_name(const XfdashboardViewMode *self)
{
	g_return_val_if_fail(self, NULL);

	return(self->priv->name);
}

/**
 * xfdashboard_view_mode_get_icon:
 * @self: A #XfdashboardViewMode
 *
 * Gets image info of view mode's icon at @self.
 *
 * Returns: The image info of type #XfdashboardImageInfo of view mode's icon
 */
XfdashboardImageInfo* xfdashboard_view_mode_get_icon(const XfdashboardViewMode *self)
{
	g_return_val_if_fail(self, NULL);

	return(self->priv->icon);
}
