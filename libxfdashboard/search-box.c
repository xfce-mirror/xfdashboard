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
 * SECTION:search-box
 * @title: Search box
 * @short_description: An editable text box to perform search requests
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardSearchBox is a widget that displays custom text and allows
 * inline editing of the text. Whenever the text changes, it will update the
 * current search state and search terms of the search manager, see
 * #XfdashboardSearchManager.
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
	gchar							*searchContextID;

	/* Instance related */
	XfdashboardSearchContext		*searchContext;
	gulong							searchTextChangedID;
	gulong							searchActiveChangedID;

	gboolean						preventHandlingTextChanges;
};

G_DEFINE_TYPE_WITH_CODE(XfdashboardSearchBox,
						xfdashboard_search_box,
						XFDASHBOARD_TYPE_EDIT_BOX,
						G_ADD_PRIVATE(XfdashboardSearchBox))


/* Properties */
enum
{
	PROP_0,

	PROP_SEARCH_CONTEXT_ID,

	PROP_LAST
};

static GParamSpec* XfdashboardSearchBoxProperties[PROP_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Called whenever the active search state at search manager changed */
static void _xfdashboard_search_box_on_search_context_active_state_changed(XfdashboardSearchBox *self,
																			gpointer inUserData)
{
	XfdashboardSearchBoxPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_BOX(self));

	priv=self->priv;

	/* If a search is in progress, add class for running search. Otherwise
	 * remove the class.
	 */
	if(xfdashboard_search_context_get_active(priv->searchContext))
	{
		xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(self), "search-active");
	}
		else
		{
			xfdashboard_stylable_remove_class(XFDASHBOARD_STYLABLE(self), "search-active");
		}

}

/* Search terms at search manager was updated */
static void _xfdashboard_search_box_on_search_context_text_changed(XfdashboardSearchBox *self,
																	const gchar *inSearchText,
																	gpointer inUserData)
{
	XfdashboardSearchBoxPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_BOX(self));
	g_return_if_fail(inSearchText);

	priv=self->priv;

	/* Set flag to prevent updating search text at search manager when handling
	 * the text "changed" signal at this edit box which will be called when
	 * setting the new search text we got in parameters at this edit box.
	 */
	priv->preventHandlingTextChanges=TRUE;

	/* Set new search text at this edit box */
	xfdashboard_edit_box_set_text(XFDASHBOARD_EDIT_BOX(self), inSearchText);

	/* Unset flag to allow updating search text at search manager again */
	priv->preventHandlingTextChanges=FALSE;
}

/* Set search context ID this quicklaunch is associated to which is used to
 * determine if a search request is running or not.
 */
static void _xfdashboard_search_box_set_search_context_id(XfdashboardSearchBox *self,
															const gchar *inID)
{
	XfdashboardSearchBoxPrivate			*priv;
	XfdashboardSearchManager			*searchManager;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_BOX(self));
	g_return_if_fail(inID);

	priv=self->priv;

	/* Set value if changed */
	if(g_strcmp0(priv->searchContextID, inID)!=0)
	{
		/* Release old value */
		if(priv->searchContext)
		{
			if(priv->searchTextChangedID)
			{
				g_signal_handler_disconnect(priv->searchContext, priv->searchTextChangedID);
				priv->searchTextChangedID=0L;
			}

			if(priv->searchActiveChangedID)
			{
				g_signal_handler_disconnect(priv->searchContext, priv->searchActiveChangedID);
				priv->searchActiveChangedID=0L;
			}

			g_object_unref(priv->searchContext);
			priv->searchContext=NULL;
		}

		if(priv->searchContextID)
		{
			g_free(priv->searchContextID);
			priv->searchContextID=NULL;
		}

		/* Set new value */
		priv->searchContextID=g_strdup(inID);

		/* Get new search context from search manager and connect signals to get
		 * notified about active state changes and search text updates.
		 */
		searchManager=xfdashboard_core_get_search_manager();

		priv->searchContext=xfdashboard_search_manager_get_context_for_widget(searchManager,
																				priv->searchContextID,
																				GTK_WIDGET(self));

		priv->searchTextChangedID=
			g_signal_connect_swapped(priv->searchContext,
										"text-changed",
										G_CALLBACK(_xfdashboard_search_box_on_search_context_text_changed),
										self);

		priv->searchActiveChangedID=
			g_signal_connect_swapped(priv->searchContext,
										"active-changed",
										G_CALLBACK(_xfdashboard_search_box_on_search_context_active_state_changed),
										self);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardSearchBoxProperties[PROP_SEARCH_CONTEXT_ID]);
	}
}


/* IMPLEMENTATION: XfdashboardEditBox */

/* Text of text box has changed */
static void _xfdashboard_search_box_text_changed(XfdashboardEditBox *inEditBox)
{
	XfdashboardSearchBox			*self;
	XfdashboardSearchBoxPrivate		*priv;
	const gchar						*searchText;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_BOX(inEditBox));

	self=XFDASHBOARD_SEARCH_BOX(inEditBox);
	priv=self->priv;

	/* If flag to prevent handling this signal is set, do nothing and return
	 * here immediately.
	 */
	if(priv->preventHandlingTextChanges) return;

	/* Block signal handler which is called when the search text at search
	 * manager was updated as this edit box is the source for this change and
	 * this signal emission.
	 */
	g_signal_handler_block(priv->searchContext, priv->searchTextChangedID);

	/* Get new search text from this edit box and update search text at search
	 * manager.
	 */
	searchText=xfdashboard_edit_box_get_text(inEditBox);
	xfdashboard_search_context_update(priv->searchContext, searchText);

	/* Unblock the signal again as updating search manager is done and the
	 * signal emission was handled.
	 */
	g_signal_handler_unblock(priv->searchContext, priv->searchTextChangedID);
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_search_box_dispose(GObject *inObject)
{
	XfdashboardSearchBox			*self=XFDASHBOARD_SEARCH_BOX(inObject);
	XfdashboardSearchBoxPrivate		*priv=self->priv;

	/* Release our allocated variables */
	if(priv->searchContext)
	{
		if(priv->searchTextChangedID)
		{
			g_signal_handler_disconnect(priv->searchContext, priv->searchTextChangedID);
			priv->searchTextChangedID=0L;
		}

		if(priv->searchActiveChangedID)
		{
			g_signal_handler_disconnect(priv->searchContext, priv->searchActiveChangedID);
			priv->searchActiveChangedID=0L;
		}

		g_object_unref(priv->searchContext);
		priv->searchContext=NULL;
	}

	if(priv->searchContextID)
	{
		g_free(priv->searchContextID);
		priv->searchContextID=NULL;
	}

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
		case PROP_SEARCH_CONTEXT_ID:
			_xfdashboard_search_box_set_search_context_id(self, g_value_get_string(inValue));
			break;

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
		case PROP_SEARCH_CONTEXT_ID:
			g_value_set_string(outValue, priv->searchContextID);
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
	/**
	* XfdashboardSearchBox:search-context-id:
	*
	* The search context ID this search box is associated to and which is used
	* to manage a search request as well as to be the search text is sync for
	* multiple search boxes associated to the same search context.
	*/
	XfdashboardSearchBoxProperties[PROP_SEARCH_CONTEXT_ID]=
		g_param_spec_string("search-context-id",
								"Search context ID",
								"The search context ID this search box is associated to",
								"",
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_CONSTRUCT);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardSearchBoxProperties);

	/* Define stylable properties */
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardSearchBoxProperties[PROP_SEARCH_CONTEXT_ID]);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_search_box_init(XfdashboardSearchBox *self)
{
	XfdashboardSearchBoxPrivate		*priv;

	priv=self->priv=xfdashboard_search_box_get_instance_private(self);

	/* Set up default values */
	priv->searchContext=NULL;
	priv->preventHandlingTextChanges=FALSE;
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
