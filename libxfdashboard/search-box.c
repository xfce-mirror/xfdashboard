/*
 * search-box: An editable text-box to perform search requests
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
 * SECTION:edit-box
 * @title: Edit box
 * @short_description: An editable text box to perform search requests
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardSearchBox is a widget that displays custom text. It also allows
 * inline editing of the text if the widget is set editable using
 * xfdashboard_search_box_set_editable().
 *
 * #XfdashboardSearchBox can show two different icons, one at front and one at the
 * end of the edit box, which can be set with the xfdashboard_search_box_set_*_icon()
 * function family.
 *
 * The widget can be registered to gain focus as it implements the
 * #XfdashboardFocusable interface.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/search-box.h>

#include <glib/gi18n-lib.h>
#include <math.h>

#include <libxfdashboard/click-action.h>
#include <libxfdashboard/core.h>
#include <libxfdashboard/enums.h>
#include <libxfdashboard/focusable.h>
#include <libxfdashboard/image-content.h>
#include <libxfdashboard/param-spec-rgba.h>
#include <libxfdashboard/stylable.h>


/* Define this class in GObject system */
struct _XfdashboardSearchBoxPrivate
{
	/* Properties related */

	/* Instance related */
	gpointer dummy;
};

G_DEFINE_TYPE_WITH_CODE(XfdashboardSearchBox,
						xfdashboard_search_box,
						XFDASHBOARD_TYPE_EDIT_BOX,
						G_ADD_PRIVATE(XfdashboardSearchBox))

/* Properties */
enum
{
	PROP_0,

	PROP_LAST
};

static GParamSpec* XfdashboardSearchBoxProperties[PROP_LAST]={ 0, };

/* Signals */
enum
{
	SIGNAL_LAST
};

static guint XfdashboardSearchBoxSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */


/* IMPLEMENTATION: XfdashboardEditBox */

/* Text of text box has changed */
static void _xfdashboard_search_box_text_changed(XfdashboardEditBox *inEditBox)
{
	XfdashboardSearchBox			*self;
	XfdashboardSearchBoxPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_BOX(inEditBox));

	self=XFDASHBOARD_SEARCH_BOX(inEditBox);
	priv=self->priv;

	// TODO: /* Add class "placeholder" if text is empty and placeholder set because then
	 // TODO: * the placeholder is shown in text box. Handle class "empty" always
	 // TODO: * regardless if placeholder is set or not.
	 // TODO: */
	// TODO: if(xfdashboard_search_box_is_empty(self))
	// TODO: {
		// TODO: xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(self), "empty");

		// TODO: if(xfdashboard_search_box_is_placeholder_set(self))
		// TODO: {
			// TODO: xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(self), "placeholder");
		// TODO: }
	// TODO: }
		// TODO: else
		// TODO: {
			// TODO: xfdashboard_stylable_remove_class(XFDASHBOARD_STYLABLE(self), "placeholder");
			// TODO: xfdashboard_stylable_remove_class(XFDASHBOARD_STYLABLE(self), "empty");
		// TODO: }

	// TODO: /* Update style of text box by building and applying pango attributes */
	// TODO: _xfdashboard_search_box_update_pango_attrs(self);

	// TODO: /* Emit signal for text changed */
	// TODO: g_signal_emit(self, XfdashboardSearchBoxSignals[SIGNAL_CHANGED], 0);
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_search_box_dispose(GObject *inObject)
{
	XfdashboardSearchBox			*self=XFDASHBOARD_SEARCH_BOX(inObject);
	XfdashboardSearchBoxPrivate	*priv=self->priv;

	/* Release our allocated variables */

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_search_box_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_search_box_set_property(GObject *inObject,
												guint inPropID,
												const GValue *inValue,
												GParamSpec *inSpec)
{
	XfdashboardSearchBox			*self=XFDASHBOARD_SEARCH_BOX(inObject);

	switch(inPropID)
	{
		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_search_box_get_property(GObject *inObject,
												guint inPropID,
												GValue *outValue,
												GParamSpec *inSpec)
{
	XfdashboardSearchBox			*self=XFDASHBOARD_SEARCH_BOX(inObject);
	XfdashboardSearchBoxPrivate		*priv=self->priv;

	switch(inPropID)
	{
		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Class initialization
 * Override functions in parent classes and define properties
 * and signals
 */
static void xfdashboard_search_box_class_init(XfdashboardSearchBoxClass *klass)
{
	XfdashboardEditBoxClass		*editBoxClass=XFDASHBOARD_EDIT_BOX_CLASS(klass);
	GObjectClass				*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	editBoxClass->changed=_xfdashboard_search_box_text_changed;

	gobjectClass->dispose=_xfdashboard_search_box_dispose;
	gobjectClass->set_property=_xfdashboard_search_box_set_property;
	gobjectClass->get_property=_xfdashboard_search_box_get_property;

	/* Define properties */
	// TODO: /**
	 // TODO: * XfdashboardSearchBox:secondary-action:
	 // TODO: *
	 // TODO: * The action to perform when secondary icon of text box is clicked.
	 // TODO: */
	// TODO: XfdashboardSearchBoxProperties[PROP_SECONDARY_ACTION]=
		// TODO: g_param_spec_enum("secondary-action",
							// TODO: "Secondary action",
							// TODO: "The action to perform when secondary icon is clicked",
							// TODO: XFDASHBOARD_TYPE_SEARCH_BOX_ACTION,
							// TODO: XFDASHBOARD_SEARCH_BOX_ACTION_CLEAR_TEXT,
							// TODO: G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	// TODO: g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardSearchBoxProperties);

	/* Define stylable properties */
	// TODO: xfdashboard_stylable_install_property(gobjectClass, XfdashboardSearchBoxProperties[PROP_EDITABLE]);

	/* Define signals */
	// TODO: /**
	 // TODO: * XfdashboardSearchBox::changed:
	 // TODO: * @self: The #XfdashboardSearchBox sending this signal
	 // TODO: *
	 // TODO: * Emitted whenever the contents of @self has changed
	 // TODO: */
	// TODO: XfdashboardSearchBoxSignals[SIGNAL_CHANGED]=
		// TODO: g_signal_new("changed",
						// TODO: G_TYPE_FROM_CLASS(klass),
						// TODO: G_SIGNAL_RUN_LAST,
						// TODO: G_STRUCT_OFFSET(XfdashboardSearchBoxClass, changed),
						// TODO: NULL,
						// TODO: NULL,
						// TODO: g_cclosure_marshal_VOID__VOID,
						// TODO: G_TYPE_NONE,
						// TODO: 0);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_search_box_init(XfdashboardSearchBox *self)
{
	XfdashboardSearchBoxPrivate		*priv;

	priv=self->priv=xfdashboard_search_box_get_instance_private(self);

	/* Set up default values */
	// TODO: priv->foobar=0;
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_search_box_new:
 *
 * Creates a new empty text box.
 *
 * Returns: (transfer full): A newly #XfdashboardSearchBox
 */
GtkWidget* xfdashboard_search_box_new(void)
{
	return(g_object_new(XFDASHBOARD_TYPE_SEARCH_BOX, NULL));
}
