/*
 * binding: A key binding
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
 * SECTION:binding
 * @short_description: A key binding
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardBinding is a key binding grouped in a #XfdashboardBindingsPool.
 *
 * A key binding describes which action to trigger when a specified key
 * combination is pressed or release at a widget - optionally this action can be
 * triggered at a different target widget.
 *
 * # Binding {#XfdashboardBinding.Binding}
 *
 * Key bindings are `<key>` elements under the top-level elements of the
 * bindings pool and takes two required attributes and three optional attributes.
 *
 * The first required attribute is `code` which describes the key combination.
 * Each key and modifier must be listed here and seperated by either +, - or
 * spaces. Modifiers must be enclosed by `%lt;` and '&gt;`. Valid modifiers are:
 * `&lt;Ctrl&gt;`, `&lt;Control&gt;`, `&lt;Shift&gt;`, `&lt;Alt&gt;`,
 * `&lt;Super&gt;`, `&lt;Hyper&gt;` and `&lt;Meta&gt;`.
 *
 * The second required attribute is `source` which describes which widget must
 * have be focus when the key combination configured in `code` is pressed or
 * release (depending on `when`) to get the action triggered. It take the
 * object's class name. Using #XfdashboardFocusable as source matches every
 * currently focused widget and can be used as a global key bindings which works
 * at any time.
 *
 * The third attribute `when` is optional and describes when the action should
 * be triggered - either when the key combination configured in `code` is
 * pressed or released. Valid value are `pressed` when the action should be
 * triggered when the key combination is pressed or `released` when it should be
 * triggered on release of the pressed key combination. If this attribute is
 * missing the default is `pressed`.
 *
 * The fourth attribute `target` is optional and describes at which other widget
 * the action should be triggered at. The target widget must be a focusable
 * widget that means it must be derived from class #XfdashboardFocusable. The
 * value of this attribute is the object's class name of the target. If this
 * attribute is missing the default is to trigger the action on currently
 * focused widget which is usually the same as in source.
 *
 * The fifth attribute `allow-unfocusable-targets` is optional and describes if
 * an action should also be triggered, even if an unfocusable actor was defined
 * at `target`. This attribute expect a boolean value - either `true` or
 * `false`. But also their numeric counterparts 0 and 1 are valid. Usually you
 * should never set this attribute and is mostly used for views at the moment as
 * the view in target may not be active and visible at the time the action
 * should be triggered. If this attribute is missing the default is `false`.
 *
 * The content of the `key` element is the action to trigger and must be set.
 *
 * The format for the XML file can be described with the following simple but
 * not fully accurate DTD:
 *
 * |[<!-- language="xml" -->
 *   <!ELEMENT bindings    (key*)>
 *
 *   <!ELEMENT key         (#CDATA)>
 *   <!ATTLIST key         code                         CDATA    #REQUIRED
 *                         source                       CDATA    #REQUIRED
 *                         when                         CDATA    #IMPLIED
 *                         target                       CDATA    #IMPLIED
 *                         allow-unfocusable-targets    CDATA    #IMPLIED>
 * ]|
 */

#include <glib/gi18n-lib.h>
#include <gdk/gdk.h>

#include <libxfdashboard/binding.h>
#include <libxfdashboard/enums.h>
#include <libxfdashboard/debug.h>


/* Define this class in GObject system */
struct _XfdashboardBindingPrivate
{
	/* Instance related */
	GdkEventType			eventType;
	gchar					*className;
	guint					key;
	GdkModifierType			modifiers;
	gchar					*target;
	gchar					*action;
	XfdashboardBindingFlags	flags;
};

G_DEFINE_TYPE_WITH_PRIVATE(XfdashboardBinding,
							xfdashboard_binding,
							G_TYPE_OBJECT)

/* Properties */
enum
{
	PROP_0,

	PROP_EVENT_TYPE,
	PROP_CLASS_NAME,
	PROP_KEY,
	PROP_MODIFIERS,
	PROP_TARGET,
	PROP_ACTION,
	PROP_FLAGS,

	PROP_LAST
};

static GParamSpec* XfdashboardBindingProperties[PROP_LAST]={ 0, };


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_binding_dispose(GObject *inObject)
{
	/* Release allocated variables */
	XfdashboardBinding			*self=XFDASHBOARD_BINDING(inObject);
	XfdashboardBindingPrivate	*priv=self->priv;

	if(priv->className)
	{
		g_free(priv->className);
		priv->className=NULL;
	}

	if(priv->target)
	{
		g_free(priv->target);
		priv->target=NULL;
	}

	if(priv->action)
	{
		g_free(priv->action);
		priv->action=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_binding_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_binding_set_property(GObject *inObject,
												guint inPropID,
												const GValue *inValue,
												GParamSpec *inSpec)
{
	XfdashboardBinding			*self=XFDASHBOARD_BINDING(inObject);

	switch(inPropID)
	{
		case PROP_EVENT_TYPE:
			xfdashboard_binding_set_event_type(self, g_value_get_enum(inValue));
			break;

		case PROP_CLASS_NAME:
			xfdashboard_binding_set_class_name(self, g_value_get_string(inValue));
			break;

		case PROP_KEY:
			xfdashboard_binding_set_key(self, g_value_get_uint(inValue));
			break;

		case PROP_MODIFIERS:
			xfdashboard_binding_set_modifiers(self, g_value_get_flags(inValue));
			break;

		case PROP_TARGET:
			xfdashboard_binding_set_target(self, g_value_get_string(inValue));
			break;

		case PROP_ACTION:
			xfdashboard_binding_set_action(self, g_value_get_string(inValue));
			break;

		case PROP_FLAGS:
			xfdashboard_binding_set_flags(self, g_value_get_flags(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_binding_get_property(GObject *inObject,
												guint inPropID,
												GValue *outValue,
												GParamSpec *inSpec)
{
	XfdashboardBinding			*self=XFDASHBOARD_BINDING(inObject);
	XfdashboardBindingPrivate	*priv=self->priv;

	switch(inPropID)
	{
		case PROP_EVENT_TYPE:
			g_value_set_enum(outValue, priv->eventType);
			break;

		case PROP_CLASS_NAME:
			g_value_set_string(outValue, priv->className);
			break;

		case PROP_KEY:
			g_value_set_uint(outValue, priv->key);
			break;

		case PROP_MODIFIERS:
			g_value_set_flags(outValue, priv->modifiers);
			break;

		case PROP_TARGET:
			g_value_set_string(outValue, priv->target);
			break;

		case PROP_ACTION:
			g_value_set_string(outValue, priv->action);
			break;

		case PROP_FLAGS:
			g_value_set_flags(outValue, priv->flags);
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
static void xfdashboard_binding_class_init(XfdashboardBindingClass *klass)
{
	GObjectClass					*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	gobjectClass->dispose=_xfdashboard_binding_dispose;
	gobjectClass->set_property=_xfdashboard_binding_set_property;
	gobjectClass->get_property=_xfdashboard_binding_get_property;

	/* Define properties */
	/**
	 * XfdashboardBinding:event-type:
	 *
	 * The event type of type #GdkEventType this binding is bound to.
	 */
	XfdashboardBindingProperties[PROP_EVENT_TYPE]=
		g_param_spec_enum("event-type",
							"Event type",
							"The event type this binding is bound to",
							GDK_TYPE_EVENT_TYPE,
							GDK_KEY_PRESS,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardBinding:class-name:
	 *
	 * The class name of object this binding is bound to.
	 */
	XfdashboardBindingProperties[PROP_CLASS_NAME]=
		g_param_spec_string("class-name",
								"Class name",
								"Class name of object this binding is bound to",
								NULL,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardBinding:key:
	 *
	 * The key code of a keyboard event this binding is bound to.
	 */
	XfdashboardBindingProperties[PROP_KEY]=
		g_param_spec_uint("key",
							"Key",
							"Key code of a keyboard event this binding is bound to",
							0, G_MAXUINT,
							0,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardBinding:modifiers:
	 *
	 * The modifiers this binding is bound to.
	 */
	XfdashboardBindingProperties[PROP_MODIFIERS]=
		g_param_spec_flags("modifiers",
							"Modifiers",
							"Modifiers this binding is bound to",
							GDK_TYPE_MODIFIER_TYPE,
							0,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardBinding:target:
	 *
	 * The class name of target of this binding.
	 */
	XfdashboardBindingProperties[PROP_TARGET]=
		g_param_spec_string("target",
								"Target",
								"Class name of target of this binding",
								NULL,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardBinding:action:
	 *
	 * The ation assigned to this binding.
	 */
	XfdashboardBindingProperties[PROP_ACTION]=
		g_param_spec_string("action",
								"Action",
								"Action assigned to this binding",
								NULL,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardBinding:flags:
	 *
	 * The flags assigned to this binding.
	 */
	XfdashboardBindingProperties[PROP_FLAGS]=
		g_param_spec_flags("flags",
								"Flags",
								"Flags assigned to this binding",
								XFDASHBOARD_TYPE_BINDING_FLAGS,
								0,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardBindingProperties);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_binding_init(XfdashboardBinding *self)
{
	XfdashboardBindingPrivate	*priv;

	priv=self->priv=xfdashboard_binding_get_instance_private(self);

	/* Set up default values */
	priv->eventType=GDK_KEY_PRESS;
	priv->className=NULL;
	priv->key=0;
	priv->modifiers=0;
	priv->target=NULL;
	priv->action=NULL;
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_binding_new:
 *
 * Creates a new empty and uninitialized binding.
 *
 * Returns: (transfer full): A newly uninitialized #XfdashboardBinding
 */
XfdashboardBinding* xfdashboard_binding_new(void)
{
	return(XFDASHBOARD_BINDING(g_object_new(XFDASHBOARD_TYPE_BINDING, NULL)));
}

/**
 * xfdashboard_binding_new_for_event:
 * @inEvent: The #GdkEvent with a key event to create binding for
 *
 * Creates a new binding initialized to match the event at @inEvent. This
 * function is mostly used to lookup a binding matching this event in bindings
 * pool. See also xfdashboard_bindings_pool_find_for_event().
 *
 * As #XfdashboardBinding supports only key bindings, it can only create
 * an object if the event type at @inEvent is either #GDK_KEY_PRESS or
 * #GDK_KEY_RELEASE.
 *
 * Returns: (transfer full): A newly initialized #XfdashboardBinding or %NULL
 *   if no binding could be created for the event
 */
XfdashboardBinding* xfdashboard_binding_new_for_event(GdkEvent *inEvent)
{
	XfdashboardBinding		*binding;
	GdkEventType			eventType;
	guint					keyval;
	guint					keycode;
	GdkModifierType			modifiers;
	gboolean				isModifier;

	g_return_val_if_fail(GDK_IS_EVENT(inEvent), NULL);

	/* Create binding instance */
	binding=XFDASHBOARD_BINDING(g_object_new(XFDASHBOARD_TYPE_BINDING, NULL));
	if(!binding)
	{
		g_warning("Failed to create binding instance for key event");
		return(NULL);
	}

	/* Check event type as we can only handle key presses an key releases */
	eventType=gdk_event_get_event_type(inEvent);
	if(eventType!=GDK_KEY_PRESS &&
		eventType!=GDK_KEY_RELEASE)
	{
		XFDASHBOARD_DEBUG(binding, MISC,
							"Cannot create binding instance for unsupported or invalid event type %d of key event",
							eventType);

		/* Release allocated resources */
		g_object_unref(binding);

		return(NULL);
	}

	/* Set up instance */
	if(!gdk_key_event_get_match(inEvent, &keyval, &modifiers))
	{
		XFDASHBOARD_DEBUG(binding, MISC,
							"Cannot extract key value and modifiers from key event");

		/* Release allocated resources */
		g_object_unref(binding);

		return(NULL);
	}

	keycode=gdk_key_event_get_keycode(inEvent);
	isModifier=gdk_key_event_is_modifier(inEvent);

	switch(eventType)
	{
		case GDK_KEY_PRESS:
			xfdashboard_binding_set_event_type(binding, eventType);
			xfdashboard_binding_set_key(binding, keyval);
			xfdashboard_binding_set_modifiers(binding, modifiers);
			break;

		case GDK_KEY_RELEASE:
			/* We assume that a key event with a key value and a modifier state
			 * but no unicode value is the release of a single key which is a
			 * modifier. In this case do not set the modifier state in this
			 * binding which is created for this event. This means: Only set
			 * modifier state in this binding if key valule, modifier state
			 * and a unicode value is set.
			 */
			xfdashboard_binding_set_event_type(binding, eventType);
			xfdashboard_binding_set_key(binding,keyval);
			if(modifiers && keycode && !isModifier)
			{
				xfdashboard_binding_set_modifiers(binding, modifiers);
			}
			break;

		default:
			g_assert_not_reached();
	}

	/* Return create binding instance */
	return(binding);
}

/**
 * xfdashboard_binding_copy:
 * @inBinding: A #XfdashboardBinding
 *
 * Creates a new binding from @inBinding.
 *
 * Returns: (transfer full): A newly #XfdashboardBinding
 */
XfdashboardBinding* xfdashboard_binding_copy(const XfdashboardBinding *inBinding)
{
	XfdashboardBinding		*binding;

	/* Create new empty and uninitialized binding */
	binding=xfdashboard_binding_new();
	if(!binding)
	{
		g_critical("Failed to create empty binding for copy operation");
		return(NULL);
	}

	/* Copy values */
	binding->priv->eventType=inBinding->priv->eventType;
	if(inBinding->priv->className) binding->priv->className=g_strdup(inBinding->priv->className);
	binding->priv->key=inBinding->priv->key;
	binding->priv->modifiers=inBinding->priv->modifiers;
	if(inBinding->priv->target) binding->priv->target=g_strdup(inBinding->priv->target);
	if(inBinding->priv->action) binding->priv->action=g_strdup(inBinding->priv->action);
	binding->priv->flags=inBinding->priv->flags;

	/* Return new copied binding */
	return(binding);
}

/**
 * xfdashboard_binding_hash:
 * @inValue: A #XfdashboardBinding to hash
 *
 * Creates a hash code for @inValue; for use with #GHashTable.
 *
 * Returns: The hash code for @inValue
 */
guint xfdashboard_binding_hash(gconstpointer inValue)
{
	XfdashboardBindingPrivate		*priv;
	guint							hash;

	g_return_val_if_fail(XFDASHBOARD_IS_BINDING(inValue), 0);

	priv=XFDASHBOARD_BINDING(inValue)->priv;
	hash=0;

	/* Create hash value */
	if(priv->className) hash=g_str_hash(priv->className);

	switch(priv->eventType)
	{
		case GDK_KEY_PRESS:
		case GDK_KEY_RELEASE:
			hash^=priv->key;
			hash^=priv->modifiers;
			break;

		default:
			g_assert_not_reached();
			break;
	}

	return(hash);
}

/**
 * xfdashboard_binding_equal:
 * @inLeft: A #XfdashboardBinding
 * @inRight: Another #XfdashboardBinding
 *
 * Compares two objects of type #XfdashboardBinding for equality, returning
 * %TRUE if they are equal. For use with #GHashTable.
 *
 * Returns: %TRUE if both #XfdashboardBinding are the same or %FALSE if not
 */
gboolean xfdashboard_binding_equal(gconstpointer inLeft, gconstpointer inRight)
{
	XfdashboardBindingPrivate		*leftPriv;
	XfdashboardBindingPrivate		*rightPriv;

	g_return_val_if_fail(XFDASHBOARD_IS_BINDING(inLeft), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_BINDING(inRight), FALSE);

	leftPriv=XFDASHBOARD_BINDING(inLeft)->priv;
	rightPriv=XFDASHBOARD_BINDING(inRight)->priv;

	/* Check if event type of bindings are equal */
	if(leftPriv->eventType!=rightPriv->eventType) return(FALSE);

	/* Check if class of bindings are equal */
	if(g_strcmp0(leftPriv->className, rightPriv->className)) return(FALSE);

	/* Check if other values of bindings are equal - depending on their type */
	switch(leftPriv->eventType)
	{
		case GDK_KEY_PRESS:
		case GDK_KEY_RELEASE:
			if(leftPriv->key!=rightPriv->key ||
				leftPriv->modifiers!=rightPriv->modifiers)
			{
				return(FALSE);
			}
			break;

		default:
			/* We should never get here but if we do return FALSE
			 * to indicate that both binding are not equal.
			 */
			g_assert_not_reached();
			return(FALSE);
	}

	/* If we get here all check succeeded so return TRUE */
	return(TRUE);
}

/**
 * xfdashboard_binding_get_event_type:
 * @self: A #XfdashboardBinding
 *
 * Retrieves the event type of the binding at @self.
 *
 * Returns: The event type of type #GdkEventType of binding
 */
GdkEventType xfdashboard_binding_get_event_type(const XfdashboardBinding *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_BINDING(self), GDK_KEY_PRESS);

	return(self->priv->eventType);
}

/**
 * xfdashboard_binding_set_event_type:
 * @self: A #XfdashboardBinding
 * @inType: The event type of type #GdkEventType
 *
 * Sets event type to @inType at the binding at @self.
 */
void xfdashboard_binding_set_event_type(XfdashboardBinding *self, GdkEventType inType)
{
	XfdashboardBindingPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_BINDING(self));

	priv=self->priv;

	/* Only key or pointer events can be handled by binding */
	if(inType!=GDK_KEY_PRESS &&
		inType!=GDK_KEY_RELEASE)
	{
		GEnumClass				*eventEnumClass;
		GEnumValue				*eventEnumValue;

		eventEnumClass=g_type_class_ref(GDK_TYPE_EVENT);

		eventEnumValue=g_enum_get_value(eventEnumClass, inType);
		if(eventEnumValue)
		{
			g_warning("Cannot set unsupported event type %s at binding",
						eventEnumValue->value_name);
		}
			else
			{
				g_warning("Cannot set invalid event type at binding");
			}

		g_type_class_unref(eventEnumClass);

		return;
	}

	/* Set value if changed */
	if(priv->eventType!=inType)
	{
		/* Set value */
		priv->eventType=inType;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardBindingProperties[PROP_EVENT_TYPE]);
	}
}

/**
 * xfdashboard_binding_get_class_name:
 * @self: A #XfdashboardBinding
 *
 * Retrieves the class name of the source widget of the binding at @self.
 *
 * Returns: The class name of source at binding
 */
const gchar* xfdashboard_binding_get_class_name(const XfdashboardBinding *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_BINDING(self), NULL);

	return(self->priv->className);
}

/**
 * xfdashboard_binding_set_class_name:
 * @self: A #XfdashboardBinding
 * @inClassName: The class name of source
 *
 * Sets the class name of source widget to @inClassName at the binding at @self.
 */
void xfdashboard_binding_set_class_name(XfdashboardBinding *self, const gchar *inClassName)
{
	XfdashboardBindingPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_BINDING(self));
	g_return_if_fail(inClassName && *inClassName);

	priv=self->priv;

	/* Set value if changed */
	if(g_strcmp0(priv->className, inClassName)!=0)
	{
		/* Set value */
		if(priv->className)
		{
			g_free(priv->className);
			priv->className=NULL;
		}

		if(inClassName) priv->className=g_strdup(inClassName);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardBindingProperties[PROP_CLASS_NAME]);
	}
}

/**
 * xfdashboard_binding_get_key:
 * @self: A #XfdashboardBinding
 *
 * Retrieves the key code of the binding at @self.
 *
 * Returns: The key code of binding
 */
guint xfdashboard_binding_get_key(const XfdashboardBinding *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_BINDING(self), 0);

	return(self->priv->key);
}

/**
 * xfdashboard_binding_set_key:
 * @self: A #XfdashboardBinding
 * @inKey: The key code
 *
 * Sets the key code to @inKey at the binding at @self.
 */
void xfdashboard_binding_set_key(XfdashboardBinding *self, guint inKey)
{
	XfdashboardBindingPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_BINDING(self));
	g_return_if_fail(inKey>0);

	priv=self->priv;

	/* Set value if changed */
	if(priv->key!=inKey)
	{
		/* Set value */
		priv->key=inKey;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardBindingProperties[PROP_KEY]);
	}
}

/**
 * xfdashboard_binding_get_modifiers:
 * @self: A #XfdashboardBinding
 *
 * Retrieves the modifiers of the binding at @self.
 *
 * Returns: The modifiers of type #GdkModifierType at binding
 */
GdkModifierType xfdashboard_binding_get_modifiers(const XfdashboardBinding *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_BINDING(self), 0);

	return(self->priv->modifiers);
}

/**
 * xfdashboard_binding_set_modifiers:
 * @self: A #XfdashboardBinding
 * @inModifiers: The modifiers of type #GdkModifierType
 *
 * Sets the modifiers to @inModifiers at the binding at @self.
 */
void xfdashboard_binding_set_modifiers(XfdashboardBinding *self, GdkModifierType inModifiers)
{
	XfdashboardBindingPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_BINDING(self));

	priv=self->priv;

	/* Reduce modifiers to supported ones */
	inModifiers=inModifiers & XFDASHBOARD_BINDING_MODIFIERS_MASK;

	/* Set value if changed */
	if(priv->modifiers!=inModifiers)
	{
		/* Set value */
		priv->modifiers=inModifiers;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardBindingProperties[PROP_MODIFIERS]);
	}
}

/**
 * xfdashboard_binding_get_target:
 * @self: A #XfdashboardBinding
 *
 * Retrieves the class name of target at the binding at @self.
 *
 * Returns: The class name of target at binding
 */
const gchar* xfdashboard_binding_get_target(const XfdashboardBinding *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_BINDING(self), NULL);

	return(self->priv->target);
}

/**
 * xfdashboard_binding_set_action:
 * @self: A #XfdashboardBinding
 * @inTarget: The target
 *
 * Sets the target @inTarget at the binding at @self.
 */
void xfdashboard_binding_set_target(XfdashboardBinding *self, const gchar *inTarget)
{
	XfdashboardBindingPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_BINDING(self));
	g_return_if_fail(inTarget && *inTarget);

	priv=self->priv;

	/* Set value if changed */
	if(g_strcmp0(priv->target, inTarget)!=0)
	{
		/* Set value */
		if(priv->target)
		{
			g_free(priv->target);
			priv->target=NULL;
		}

		if(inTarget) priv->target=g_strdup(inTarget);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardBindingProperties[PROP_TARGET]);
	}
}

/**
 * xfdashboard_binding_get_action:
 * @self: A #XfdashboardBinding
 *
 * Retrieves the action assigned at the binding at @self.
 *
 * Returns: The action assigned at binding
 */
const gchar* xfdashboard_binding_get_action(const XfdashboardBinding *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_BINDING(self), NULL);

	return(self->priv->action);
}

/**
 * xfdashboard_binding_set_action:
 * @self: A #XfdashboardBinding
 * @inAction: The action to assign
 *
 * Assigns the action at @inAction to the binding at @self.
 */
void xfdashboard_binding_set_action(XfdashboardBinding *self, const gchar *inAction)
{
	XfdashboardBindingPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_BINDING(self));
	g_return_if_fail(inAction && *inAction);

	priv=self->priv;

	/* Set value if changed */
	if(g_strcmp0(priv->action, inAction)!=0)
	{
		/* Set value */
		if(priv->action)
		{
			g_free(priv->action);
			priv->action=NULL;
		}

		if(inAction) priv->action=g_strdup(inAction);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardBindingProperties[PROP_ACTION]);
	}
}

/**
 * xfdashboard_binding_get_action:
 * @self: A #XfdashboardBinding
 *
 * Retrieves the flags set at the binding at @self.
 *
 * Returns: The flags of type #XfdashboardBindingFlags set at binding
 */
XfdashboardBindingFlags xfdashboard_binding_get_flags(const XfdashboardBinding *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_BINDING(self), 0);

	return(self->priv->flags);
}

/**
 * xfdashboard_binding_set_flags:
 * @self: A #XfdashboardBinding
 * @inFlags: The flags of type #XfdashboardBindingFlags to set
 *
 * Sets the flags of @inFlags set at the binding at @self.
 */
void xfdashboard_binding_set_flags(XfdashboardBinding *self, XfdashboardBindingFlags inFlags)
{
	XfdashboardBindingPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_BINDING(self));
	g_return_if_fail(inFlags<=XFDASHBOARD_BINDING_FLAGS_ALLOW_UNFOCUSABLE_TARGET);

	priv=self->priv;

	/* Set value if changed */
	if(priv->flags!=inFlags)
	{
		/* Set value */
		priv->flags=inFlags;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardBindingProperties[PROP_FLAGS]);
	}
}
