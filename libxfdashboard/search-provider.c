/*
 * search-provider: Abstract class for search providers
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
 * SECTION:search-provider
 * @short_description: An abstract class for all search providers
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardSearchProvider is an abstract base class from which all search
 * providers must be derived. It provides a common framework for implementing
 * custom search functionality, handling result discovery, activation, and
 * presentation in a search view.
 *
 * Core search operations are handled through
 * xfdashboard_search_provider_get_results() which executes a search query and
 * returns matching results, and  xfdashboard_search_provider_activate_result()
 * which handles user activation of a result item. For providers that integrate
 * with external search services, xfdashboard_search_provider_launch_search()
 * can launch the service with the current search keywords.
 *
 * Search result items metadata are retrieved through
 * xfdashboard_search_provider_get_result_name(),
 * xfdashboard_search_provider_get_result_description() and
 * xfdashboard_search_provider_get_result_icon(), allowing a search view to
 * display consistent information about each result item.
 *
 * For custom result presentation xfdashboard_search_provider_supports_view_mode()
 * queries whether the provider supports custom widgets for a specific view
 * mode, xfdashboard_search_provider_create_result_widget() creates the widget
 * if supported and xfdashboard_search_provider_setup_result_widget() configures
 * the widget for interactions. If custom widgets are not supported, the search
 * view should automatically provide a standard fallback widget using the search
 * result item metadata.
 *
 * Provider metadata is accessed through xfdashboard_search_provider_get_name()
 * and xfdashboard_search_provider_get_icon(), which return the display name
 * and icon of the provider itself.
 *
 * ## Implementing custom search providers
 *
 * To create a custom search provider, subclass #XfdashboardSearchProvider and
 * implement the following virtual functions:
 *
 * - get_results(): Executes the search using the provided keywords and returns
 *     a #XfdashboardSearchResultSet containing matching results. The
 *     implementation rules for this function are described below.
 * - get_result_name(): Extracts and returns the display name for a result item.
 * - get_result_description(): Extracts and returns the description for a result
 *     item.
 * - get_result_icon(): Extracts and returns the icon name or path for a result
 *     item.
 * - activate_result(): Handles activation of a result item when the user
 *     interacts with it, e.g. clicking the widget
 *
 * Optional virtual functions for custom result presentation:
 *
 * - supports_view_mode(): Override this if the provider supports custom result
 *     widgets for specific view modes. It should return %TRUE for at least one
 *     view mode to indicate support.
 * - create_result_widget(): Implement this only if supports_view_mode() is
 *     overridden and returns %TRUE for at least one view mode. This function
 *     should only create custom #GtkWidget instances to display individual
 *     result items but should not set up any interactions with the widget like
 *     handling clicks or drag-and-drop etc. If not implemented, the search view
 *     provides a standard fallback widget combining icon, name and description.
 * - setup_result_widget(): Override this to configure and set up result widgets
 *     for interactions such as handling clicks or drag-and-drop. This function
 *     receives the widget created by create_result_widget() or the fallback
 *     widget created by the search view. The default implementation performs
 *     no setup but returns %TRUE to indicate success.
 *
* ### Implementation rules for get_results()
 *
 * The caller of xfdashboard_search_provider_get_results() relies on the
 * following rules, which the implementation has to follow:
 *
 * - Return a #XfdashboardSearchResultSet, even if no match was found. An empty
 *   result set is not an error.
 *
 * - Return %NULL only if the search failed. In this case, set @outError with
 *   g_set_error(), but only if @outError is not %NULL. A returned result set
 *   must not come with an error.
 *
 * - The result set is returned with a new reference, which the caller releases
 *   with xfdashboard_search_result_set_unref().
 *
 * - @inTerms and @inPreviousResultSet are owned by the caller and must not be
 *   unreferenced. @inPreviousResultSet may be %NULL and is only used to narrow
 *   down the search - so called incremental search.
 *
 * Use an error domain and code specific to the provider with g_set_error(), so
 * that listeners to #XfdashboardSearchContext::provider-error can report the
 * failures accordingly.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/search-provider.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/stylable.h>
#include <libxfdashboard/debug.h>


/* Define this class in GObject system */
static void _xfdashboard_search_provider_stylable_iface_init(XfdashboardStylableInterface *iface);

struct _XfdashboardSearchProviderPrivate
{
	/* Properties related */
	gchar					*providerID;
	gchar					*providerName;
	XfdashboardImageInfo	*providerIcon;
};

G_DEFINE_ABSTRACT_TYPE_WITH_CODE(XfdashboardSearchProvider,
									xfdashboard_search_provider,
									G_TYPE_OBJECT,
									G_ADD_PRIVATE(XfdashboardSearchProvider)
									G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_STYLABLE, _xfdashboard_search_provider_stylable_iface_init))

/* Properties */
enum
{
	PROP_0,

	PROP_PROVIDER_ID,
	PROP_PROVIDER_NAME,
	PROP_PROVIDER_ICON,

	/* Overriden properties of interface: XfdashboardStylable */
	PROP_STYLE_CLASSES,
	PROP_STYLE_PSEUDO_CLASSES,

	PROP_LAST
};

static GParamSpec* XfdashboardSearchProviderProperties[PROP_LAST]={ 0, };

/* Signals */
enum
{
	SIGNAL_NAME_CHANGED,
	SIGNAL_ICON_CHANGED,

	SIGNAL_LAST
};

static guint XfdashboardSearchProviderSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

#define XFDASHBOARD_SEARCH_PROVIDER_WARN_NOT_IMPLEMENTED(self, vfunc)          \
	g_warning("Object of type %s does not implement required virtual function XfdashboardSearchProvider::%s",\
				G_OBJECT_TYPE_NAME(self), \
				vfunc);

/* Set search provider ID */
static void _xfdashboard_search_provider_set_id(XfdashboardSearchProvider *self, const gchar *inID)
{
	XfdashboardSearchProviderPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(self));
	g_return_if_fail(inID && *inID);

	priv=self->priv;

	/* Set value if changed */
	if(g_strcmp0(priv->providerID, inID)!=0)
	{
		if(priv->providerID) g_free(priv->providerID);
		priv->providerID=g_strdup(inID);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardSearchProviderProperties[PROP_PROVIDER_ID]);
	}
}

/* Default implementation of get_results() which should be overridden by
 * sub-classes.
 */
static XfdashboardSearchResultSet* _xfdashboard_search_provider_get_results_real(XfdashboardSearchProvider *self,
																					XfdashboardSearchTerms *inTerms,
																					XfdashboardSearchResultSet *inPreviousResultSet,
																					GError **outError)
{
	const gchar				*providerID;

	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(self), NULL);
	g_return_val_if_fail(inTerms, NULL);
	g_return_val_if_fail(outError==NULL || *outError==NULL, NULL);

	/* Set error */
	providerID=xfdashboard_search_provider_get_name(self);
	if(!providerID) providerID=xfdashboard_search_provider_get_id(self);

	g_set_error(outError,
				G_IO_ERROR,
				G_IO_ERROR_NOT_SUPPORTED,
				_("Search provider '%s' does not implement search function."),
				providerID);

	/* Print missing implmentation warning and return */
	XFDASHBOARD_SEARCH_PROVIDER_WARN_NOT_IMPLEMENTED(self, "get_results");
	return(NULL);
}

/* Default implementation of get_result_name() which should be overridden by
 * sub-classes.
 */
static const gchar* _xfdashboard_search_provider_get_result_name_real(XfdashboardSearchProvider *self,
																		GVariant *inResultItem)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(self), NULL);
	g_return_val_if_fail(inResultItem, NULL);

	XFDASHBOARD_SEARCH_PROVIDER_WARN_NOT_IMPLEMENTED(self, "get_result_name");
	return(NULL);
}

/* Default implementation of get_result_description() which should be overridden by
 * sub-classes.
 */
static const gchar* _xfdashboard_search_provider_get_result_description_real(XfdashboardSearchProvider *self,
																				GVariant *inResultItem)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(self), NULL);
	g_return_val_if_fail(inResultItem, NULL);

	XFDASHBOARD_SEARCH_PROVIDER_WARN_NOT_IMPLEMENTED(self, "get_result_description");
	return(NULL);
}

/* Default implementation of get_result_icon() which should be overridden by
 * sub-classes.
 */
static XfdashboardImageInfo* _xfdashboard_search_provider_get_result_icon_real(XfdashboardSearchProvider *self,
																				GVariant *inResultItem)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(self), NULL);
	g_return_val_if_fail(inResultItem, NULL);

	XFDASHBOARD_SEARCH_PROVIDER_WARN_NOT_IMPLEMENTED(self, "get_result_icon");
	return(NULL);
}

/* Default implementation of supports_view_mode() which should be overridden by
 * sub-classes.
 */
static gboolean _xfdashboard_search_provider_supports_view_mode_real(XfdashboardSearchProvider *self,
																		XfdashboardViewMode *inViewMode)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(self), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_MODE(inViewMode), FALSE);

	/* This virtual function is optional, but if not overridden it will not
	 * support any view modes directly and relies on fallback mode of the widget
	 * showing this provider's results as by default it will return FALSE.
	 * Therefore no missing implementation warning is printed.
	 */
	return(FALSE);
}

/* Default implementation of create_result_widget() which should be overridden
 * by sub-classes.
 */
static GtkWidget* _xfdashboard_search_provider_create_result_widget_real(XfdashboardSearchProvider *self,
																			GVariant *inResultItem,
																			XfdashboardViewMode *inViewMode)
{

	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(self), NULL);
	g_return_val_if_fail(inResultItem, NULL);
	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_MODE(inViewMode), NULL);

	XFDASHBOARD_SEARCH_PROVIDER_WARN_NOT_IMPLEMENTED(self, "create_result_widget");
	return(NULL);
}

/* Default implementation of setup_result_widget() which should be overridden
 * by sub-classes.
 */
static gboolean _xfdashboard_search_provider_setup_result_widget_real(XfdashboardSearchProvider *self,
																		GVariant *inResultItem,
																		GtkWidget *inWidget,
																		XfdashboardViewMode *inViewMode)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(self), FALSE);
	g_return_val_if_fail(inResultItem, FALSE);
	g_return_val_if_fail(GTK_IS_WIDGET(inWidget), FALSE);
	g_return_val_if_fail(!inViewMode || XFDASHBOARD_IS_VIEW_MODE(inViewMode), FALSE);

	/* By default we do not set up any widget and it does not need to for
	 * display only reasons, so return TRUE here. Also no missing implementation
	 * warning is printed.
	 */
	return(TRUE);
}

/* Default implementation of launch_search() which should be overridden by
 * sub-classes.
 */
static gboolean _xfdashboard_search_provider_launch_search_real(XfdashboardSearchProvider *self,
																XfdashboardSearchTerms *inTerms)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(self), FALSE);
	g_return_val_if_fail(inTerms, FALSE);

	XFDASHBOARD_SEARCH_PROVIDER_WARN_NOT_IMPLEMENTED(self, "launch_search");
	return(FALSE);
}

/* Default implementation of activate_result() which should be overridden by
 * sub-classes.
 */
static gboolean _xfdashboard_search_provider_activate_result_real(XfdashboardSearchProvider* self,
																	GVariant *inResultItem,
																	GtkWidget *inWidget,
																	XfdashboardSearchTerms *inTerms)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(self), FALSE);
	g_return_val_if_fail(inResultItem, FALSE);
	g_return_val_if_fail(!inWidget || GTK_IS_WIDGET(inWidget), FALSE);

	XFDASHBOARD_SEARCH_PROVIDER_WARN_NOT_IMPLEMENTED(self, "activate_result");
	return(FALSE);
}


/* IMPLEMENTATION: Interface XfdashboardStylable */

/* Interface initialization
 * Set up default functions
 */
static void _xfdashboard_search_provider_stylable_iface_init(XfdashboardStylableInterface *iface)
{
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_search_provider_dispose(GObject *inObject)
{
	XfdashboardSearchProvider			*self=XFDASHBOARD_SEARCH_PROVIDER(inObject);
	XfdashboardSearchProviderPrivate	*priv=self->priv;

	/* Release allocated resources */
	if(priv->providerID)
	{
		g_free(priv->providerID);
		priv->providerID=NULL;
	}

	if(priv->providerName)
	{
		g_free(priv->providerName);
		priv->providerName=NULL;
	}

	if(priv->providerIcon)
	{
		xfdashboard_image_info_unref(priv->providerIcon);
		priv->providerIcon=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_search_provider_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_search_provider_set_property(GObject *inObject,
														guint inPropID,
														const GValue *inValue,
														GParamSpec *inSpec)
{
	XfdashboardSearchProvider		*self=XFDASHBOARD_SEARCH_PROVIDER(inObject);

	switch(inPropID)
	{
		case PROP_PROVIDER_ID:
			_xfdashboard_search_provider_set_id(self, g_value_get_string(inValue));
			break;

		case PROP_PROVIDER_NAME:
			xfdashboard_search_provider_set_name(self, g_value_get_string(inValue));
			break;

		case PROP_PROVIDER_ICON:
			xfdashboard_search_provider_set_icon(self, xfdashboard_value_get_image_info(inValue));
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
static void _xfdashboard_search_provider_get_property(GObject *inObject,
														guint inPropID,
														GValue *outValue,
														GParamSpec *inSpec)
{
	XfdashboardSearchProvider		*self=XFDASHBOARD_SEARCH_PROVIDER(inObject);

	switch(inPropID)
	{
		case PROP_PROVIDER_ID:
			g_value_set_string(outValue, self->priv->providerID);
			break;

		case PROP_PROVIDER_NAME:
			g_value_set_string(outValue, self->priv->providerName);
			break;

		case PROP_PROVIDER_ICON:
			xfdashboard_value_set_image_info(outValue, self->priv->providerIcon);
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
static void xfdashboard_search_provider_class_init(XfdashboardSearchProviderClass *klass)
{
	GObjectClass					*gobjectClass=G_OBJECT_CLASS(klass);
	XfdashboardStylableInterface	*stylableIface;

	/* Get interface class of XfdashboardStylable */
	stylableIface=g_type_default_interface_ref(XFDASHBOARD_TYPE_STYLABLE);

	/* Override functions */
	gobjectClass->set_property=_xfdashboard_search_provider_set_property;
	gobjectClass->get_property=_xfdashboard_search_provider_get_property;
	gobjectClass->dispose=_xfdashboard_search_provider_dispose;

	klass->get_results=_xfdashboard_search_provider_get_results_real;
	klass->get_result_name=_xfdashboard_search_provider_get_result_name_real;
	klass->get_result_description=_xfdashboard_search_provider_get_result_description_real;
	klass->get_result_icon=_xfdashboard_search_provider_get_result_icon_real;
	klass->supports_view_mode=_xfdashboard_search_provider_supports_view_mode_real;
	klass->create_result_widget=_xfdashboard_search_provider_create_result_widget_real;
	klass->setup_result_widget=_xfdashboard_search_provider_setup_result_widget_real;
	klass->launch_search=_xfdashboard_search_provider_launch_search_real;
	klass->activate_result=_xfdashboard_search_provider_activate_result_real;

	/* Define properties */
	/**
	* XfdashboardSearchProvider:provider-id:
	*
	* The unique internal ID of search provider used for registration and
	* references.
	*/
	XfdashboardSearchProviderProperties[PROP_PROVIDER_ID]=
		g_param_spec_string("provider-id",
							"Provider ID",
							"The internal ID used to register this type of search provider",
							NULL,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_CONSTRUCT_ONLY);

	/**
	* XfdashboardSearchProvider:provider-name:
	*
	* The display name of search provider.
	*/
	XfdashboardSearchProviderProperties[PROP_PROVIDER_NAME]=
		g_param_spec_string("provider-name",
							"Provider name",
							"Name of search provider used to display",
							NULL,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	* XfdashboardSearchProvider:provider-icon:
	*
	* The image info used to load and to display the icon of search provider.
	*/
	XfdashboardSearchProviderProperties[PROP_PROVIDER_ICON]=
		xfdashboard_param_spec_image_info("provider-icon",
											"Provider icon",
											"The image info for the icon of search provider used to display",
											G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardSearchProvider:style-classes:
	 *
	 * A string containing the CSS classes set at this actor. If this actor has
	 * multiple classes set, each class is seperated with a dot. Only the first
	 * class is not prefixed by a dot.
	 */
	XfdashboardSearchProviderProperties[PROP_STYLE_CLASSES]=
		g_param_spec_override("style-classes",
								g_object_interface_find_property(stylableIface, "style-classes"));

	/**
	 * XfdashboardSearchProvider:style-pseudo-classes:
	 *
	 * A string containing the CSS pseudo classes set at this actor. If this
	 * actor has multiple pseudo classes set, each pseudo class is seperated
	 * with a colon. Only the first pseudo class is not prefixed by a colon.
	 */
	XfdashboardSearchProviderProperties[PROP_STYLE_PSEUDO_CLASSES]=
		g_param_spec_override("style-pseudo-classes",
								g_object_interface_find_property(stylableIface, "style-pseudo-classes"));

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardSearchProviderProperties);

	/* Define stylable properties */
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardSearchProviderProperties[PROP_PROVIDER_NAME]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardSearchProviderProperties[PROP_PROVIDER_ICON]);

	/* Define signals */
	/**
	 * XfdashboardSearchProvider::name-changed:
	 * @self: The #XfdashboardSearchProvider
	 * @inOldName: The old name of search provider
	 *
	 * The ::name-changed signal is emitted when the name of search provider was
	 * changed. The old name of search provider is provided at @inOldName and
	 * the new name can be retrieved with xfdashboard_search_provider_get_name().
	 */
	XfdashboardSearchProviderSignals[SIGNAL_NAME_CHANGED]=
		g_signal_new("name-changed",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardSearchProviderClass, name_changed),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__STRING,
						G_TYPE_NONE,
						1,
						G_TYPE_STRING);

	/**
	 * XfdashboardSearchProvider::icon-changed:
	 * @self: The #XfdashboardSearchProvider
	 * @inOldIcon: The old icon of search provider
	 *
	 * The ::icon-changed signal is emitted when the icon of search provider was
	 * changed. The old icon of search provider is provided at @inOldIcon and
	 * the new icon can be retrieved with xfdashboard_search_provider_get_icon().
	 */
	XfdashboardSearchProviderSignals[SIGNAL_ICON_CHANGED]=
		g_signal_new("icon-changed",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardSearchProviderClass, icon_changed),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__OBJECT,
						G_TYPE_NONE,
						1,
						XFDASHBOARD_TYPE_IMAGE_INFO);

	/* Release allocated resources */
	g_type_default_interface_unref(stylableIface);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_search_provider_init(XfdashboardSearchProvider *self)
{
	XfdashboardSearchProviderPrivate	*priv;

	priv=self->priv=xfdashboard_search_provider_get_instance_private(self);

	/* Set default values */
	priv->providerID=NULL;
	priv->providerName=NULL;
	priv->providerIcon=NULL;
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_search_provider_get_id:
 * @self: A #XfdashboardSearchProvider
 *
 * Returns the ID of search provider at @self.
 *
 * Returns: The search provider's ID
 */
const gchar* xfdashboard_search_provider_get_id(XfdashboardSearchProvider *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(self), NULL);

	return(self->priv->providerID);
}

/**
 * xfdashboard_search_provider_has_id:
 * @self: A #XfdashboardSearchProvider
 * @inID: The requested ID
 *
 * Checks if search provider at @self has the requested ID at @inID.
 *
 * Returns: %TRUE if search provider has the requested ID or %FALSE if not.
 */
gboolean xfdashboard_search_provider_has_id(XfdashboardSearchProvider *self, const gchar *inID)
{
	XfdashboardSearchProviderPrivate	*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(self), FALSE);
	g_return_val_if_fail(inID && *inID, FALSE);

	priv=self->priv;

	/* Check if requested ID matches the ID of this search provider */
	if(g_strcmp0(priv->providerID, inID)!=0) return(FALSE);

	/* If we get here the requested ID matches search provider's ID */
	return(TRUE);
}

/**
 * xfdashboard_search_provider_get_name:
 * @self: A #XfdashboardSearchProvider
 *
 * Returns the display name of search provider at @self.
 *
 * Returns: The search provider's display name
 */
const gchar* xfdashboard_search_provider_get_name(XfdashboardSearchProvider *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(self), NULL);

	return(self->priv->providerName);
}

/**
 * xfdashboard_search_provider_set_name:
 * @self: A #XfdashboardSearchProvider
 * @inName: The search provider's display name to set
 *
 * Sets the display name of search provider at @self to @inName.
 */
void xfdashboard_search_provider_set_name(XfdashboardSearchProvider *self, const gchar *inName)
{
	XfdashboardSearchProviderPrivate	*priv;
	gchar								*oldName;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(self));
	g_return_if_fail(inName && *inName);

	priv=self->priv;

	/* Set value if changed */
	if(g_strcmp0(priv->providerName, inName)!=0)
	{
		/* Remember old value for signal emission */
		oldName=priv->providerName;

		/* Set new value */
		priv->providerName=g_strdup(inName);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardSearchProviderProperties[PROP_PROVIDER_NAME]);
		g_signal_emit(self, XfdashboardSearchProviderSignals[SIGNAL_NAME_CHANGED], 0, oldName);

		/* Release old value */
		if(oldName) g_free(oldName);
	}
}

/**
 * xfdashboard_search_provider_get_icon:
 * @self: A #XfdashboardSearchProvider
 *
 * Returns the image info for icon of search provider at @self.
 *
 * Returns: (transfer none): The search provider's icon of type #XfdashboardImageInfo
 */
XfdashboardImageInfo* xfdashboard_search_provider_get_icon(XfdashboardSearchProvider *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(self), NULL);

	return(self->priv->providerIcon);
}

/**
 * xfdashboard_search_provider_set_icon:
 * @self: A #XfdashboardSearchProvider
 * @inIcon: A #XfdashboardImageInfo used for search provider's icon
 *
 * Sets the image info for icon of search provider at @self to @inIcon.
 */
void xfdashboard_search_provider_set_icon(XfdashboardSearchProvider *self, XfdashboardImageInfo *inIcon)
{
	XfdashboardSearchProviderPrivate	*priv;
	XfdashboardImageInfo				*oldIcon;

	g_return_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(self));

	priv=self->priv;

	/* Set value if changed */
	if(!xfdashboard_image_info_equal(priv->providerIcon, inIcon))
	{
		/* Remember old value for signal emission */
		oldIcon=priv->providerIcon;

		/* Set new value */
		priv->providerIcon=NULL;
		if(inIcon) priv->providerIcon=xfdashboard_image_info_ref(inIcon);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardSearchProviderProperties[PROP_PROVIDER_ICON]);
		g_signal_emit(self, XfdashboardSearchProviderSignals[SIGNAL_ICON_CHANGED], 0, oldIcon);

		/* Release old value */
		if(oldIcon) xfdashboard_image_info_unref(oldIcon);
	}
}

/**
 * xfdashboard_search_provider_get_results:
 * @self: A #XfdashboardSearchProvider
 * @inTerms: A #XfdashboardSearchTerms
 * @inPreviousResultSet: (nullable): A #XfdashboardSearchResultSet of previous
 *   search query
 * @outError: (nullable): A return location for a #GError or %NULL
 *
 * Performs a search with the search keywords provided at @inTerms with the
 * search provider at @self.
 *
 * For incremental searches, when the refines their search keywords, the result
 * set of the previous search is provided at @inPreviousResultSet, allowing the
 * search provider to optimize by filtering or intersecting results; otherwise
 * it is %NULL.
 *
 * Returns the results as a result set of type #XfdashboardSearchResultSet, even
 * if no matches has been found. The caller is responsible to free the result
 * set with xfdashboard_search_result_set_unref() if not needed anymore.
 *
 * If the provider fails to perform the search, it will return %NULL and the
 * error message will be placed inside error at @outError, if not %NULL.
 *
 * Returns: (transfer full): The search results in a result set of type
 *   #XfdashboardSearchResultSet or %NULL in case of errors and error is stored
 *   at @outError.
 */
XfdashboardSearchResultSet* xfdashboard_search_provider_get_results(XfdashboardSearchProvider *self,
																	XfdashboardSearchTerms *inTerms,
																	XfdashboardSearchResultSet *inPreviousResultSet,
																	GError **outError)
{
	XfdashboardSearchResultSet		*resultSet;
	GError							*error;

	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(self), NULL);
	g_return_val_if_fail(inTerms, NULL);
	g_return_val_if_fail(outError==NULL || *outError==NULL, NULL);

	error=NULL;

	/* Call virtual function */
	resultSet=XFDASHBOARD_SEARCH_PROVIDER_GET_CLASS(self)->get_results(self, inTerms, inPreviousResultSet, &error);

	/* Check and correct result. Good results are "result" is a result set and
	 * "error" is NULL for successful search or "result" is NULL and "error" is
	 * set if search failed. We have to guarantee good results, so correct the
	 * result to match one of them.
	 * So first check if error is set and ensure no result set will be returned.
	 */
	if(error && resultSet)
	{
		/* Result set exists but error is set, so release result set */
		g_object_unref(resultSet);
		resultSet=NULL;
	}

	/* Now check if no result set exists but an error is set. If no error is
	 * set, set a generic error message.
	 */
	if(!resultSet && !error)
	{
		const gchar					*providerID;

		providerID=xfdashboard_search_provider_get_name(self);
		if(!providerID) providerID=xfdashboard_search_provider_get_id(self);

		/* No result set exists but also no error is set, so set generic one */
		g_set_error(&error,
					G_IO_ERROR,
					G_IO_ERROR_FAILED,
					_("Search provider '%s' failed to perform search"),
					providerID);
	}

	g_assert((resultSet && !error) || (!resultSet && error));

	/* Propagate error if any exists */
	if(error) g_propagate_error(outError, error);

	/* Return result set if any exists */
	return(resultSet);
}

/**
 * xfdashboard_search_provider_get_result_name:
 * @self: A #XfdashboardSearchProvider
 * @inResultItem: A #GVariant representing a search result item
 *
 * Retrieves the name of the result item at @inResultItem from search provider
 * at @self. The result item of type #GVariant must be taken from the result set
 * returned by a search request as the result set from
 * xfdashboard_search_provider_get_results().
 *
 * Returns: The name of the result item or %NULL if the implementation does not
 *   provide this information or in case of errors.
 */
const gchar* xfdashboard_search_provider_get_result_name(XfdashboardSearchProvider *self,
															GVariant *inResultItem)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(self), NULL);
	g_return_val_if_fail(inResultItem, NULL);

	/* Call virtual function */
	return(XFDASHBOARD_SEARCH_PROVIDER_GET_CLASS(self)->get_result_name(self, inResultItem));
}

/**
 * xfdashboard_search_provider_get_result_description:
 * @self: A #XfdashboardSearchProvider
 * @inResultItem: A #GVariant representing a search result item
 *
 * Retrieves the description of the result item at @inResultItem from search
 * provider at @self. The result item of type #GVariant must be taken from the
 * result set returned by a search request as the result set from
 * xfdashboard_search_provider_get_results().
 *
 * Returns: The description of the result item or %NULL if the implementation
 *   does not provide this information or in case of errors.
 */
const gchar* xfdashboard_search_provider_get_result_description(XfdashboardSearchProvider *self,
																GVariant *inResultItem)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(self), NULL);
	g_return_val_if_fail(inResultItem, NULL);

	/* Call virtual function */
	return(XFDASHBOARD_SEARCH_PROVIDER_GET_CLASS(self)->get_result_description(self, inResultItem));
}

/**
 * xfdashboard_search_provider_get_result_icon:
 * @self: A #XfdashboardSearchProvider
 * @inResultItem: A #GVariant representing a search result item
 *
 * Retrieves the icon of the result item at @inResultItem from search provider
 * at @self. The result item of type #GVariant must be taken from the result set
 * returned by a search request as the result set from
 * xfdashboard_search_provider_get_results().
 *
 * Returns: The icon of the result item or %NULL if the implementation does not
 *   provide this information or in case of errors.
 */
XfdashboardImageInfo* xfdashboard_search_provider_get_result_icon(XfdashboardSearchProvider *self,
																	GVariant *inResultItem)
{

	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(self), NULL);
	g_return_val_if_fail(inResultItem, NULL);

	/* Call virtual function */
	return(XFDASHBOARD_SEARCH_PROVIDER_GET_CLASS(self)->get_result_icon(self, inResultItem));
}

/**
 * xfdashboard_search_provider_supports_view_mode:
 * @self: A #XfdashboardSearchProvider
 * @inViewMode: A #XfdashboardViewMode to ask for support
 *
 * Queries whether the search provider at @self supports creating custom result
 * widgets for result items in the specified view mode at @inViewMode using its
 * function create_result_widget().
 *
 * If this function returns %TRUE, the displaying actor will likely call the
 * function create_result_widget() to obtain a custom widget for displaying each
 * result item.
 *
 * If this function returns %FALSE, the displaying actor is responsible for
 * creating a fallback widget with the information from get_result_name(),
 * get_result_description() and get_result_icon().
 *
 * Returns: %TRUE if custom result widgets for the view mode are supported,
 *   otherwise %FALSE
 */
gboolean xfdashboard_search_provider_supports_view_mode(XfdashboardSearchProvider *self,
														XfdashboardViewMode *inViewMode)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(self), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_MODE(inViewMode), FALSE);

	/* Call virtual function */
	return(XFDASHBOARD_SEARCH_PROVIDER_GET_CLASS(self)->supports_view_mode(self, inViewMode));
}

/**
 * xfdashboard_search_provider_create_result_widget:
 * @self: A #XfdashboardSearchProvider
 * @inResultItem: A #GVariant representing a search result item
 * @inViewMode: A #XfdashboardViewMode to obtain the search result widget for
 *
 * Creates a custom #GtkWidget from the search provider at @self to display the
 * search result itm at @inResultItem in the specified view mode at @inViewMode.
 * This function should only create the widget but not set up interactions with
 * it, e.g. applying actions to handle clicks or drag-and-drop.
 *
 * The caller should first check that the view mode is supported by calling
 * xfdashboard_search_provider_supports_view_mode() before invoking this
 * function.
 *
 * This function will return %NULL if the view mode is not supported or if it
 * failed to create the widget. The caller is then responsible to provide
 * a fallback widget to display with the information from get_result_name(),
 * get_result_description() and get_result_icon().
 *
 * Returns: (transfer full): The #GtkWidget representing the search result item
 *   for the view mode or %NULL if view mode is not supported or widget creation
 *   failed
 */
GtkWidget* xfdashboard_search_provider_create_result_widget(XfdashboardSearchProvider *self,
															GVariant *inResultItem,
															XfdashboardViewMode *inViewMode)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(self), NULL);
	g_return_val_if_fail(inResultItem, NULL);
	g_return_val_if_fail(XFDASHBOARD_IS_VIEW_MODE(inViewMode), NULL);

	/* Call virtual function */
	return(XFDASHBOARD_SEARCH_PROVIDER_GET_CLASS(self)->create_result_widget(self, inResultItem, inViewMode));
}

/**
 * xfdashboard_search_provider_setup_result_widget:
 * @self: A #XfdashboardSearchProvider
 * @inResultItem: A #GVariant representing a search result item
 * @inWidget: The #GtkWidget of the search result item
 * @inViewMode: (nullable): The #XfdashboardViewMode the widget was created for
 *
 * Sets up the #GtkWidget at @inWidget for the search result item @inResultItem
 * from the search provider at @self for interactions like handling clicks or
 * drag-and-drop etc. The widget can be of any kind as it might be created by
 * xfdashboard_search_provider_create_result_widget() or it might be a fallback
 * widget created by the caller.
 *
 * The @inViewMode parameter provides context about the view mode the widget was
 * created for and may be used by the provider for additional handling.
 *
 * Returns: %TRUE if widget was set up successfully, otherwise %FALSE
 */
gboolean xfdashboard_search_provider_setup_result_widget(XfdashboardSearchProvider *self,
															GVariant *inResultItem,
															GtkWidget *inWidget,
															XfdashboardViewMode *inViewMode)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(self), FALSE);
	g_return_val_if_fail(inResultItem, FALSE);
	g_return_val_if_fail(GTK_IS_WIDGET(inWidget), FALSE);
	g_return_val_if_fail(!inViewMode || XFDASHBOARD_IS_VIEW_MODE(inViewMode), FALSE);

	/* Call virtual function */
	return(XFDASHBOARD_SEARCH_PROVIDER_GET_CLASS(self)->setup_result_widget(self, inResultItem, inWidget, inViewMode));
}

/**
 * xfdashboard_search_provider_launch_search:
 * @self: A #XfdashboardSearchProvider
 * @inTerms: A #XfdashboardSearchTerms
 *
 * Launches an external search in a service or application the search provider
 * at @self relies on using the search keywords from @inTerms.
 *
 * This function is typically invoked when the user requests to open or execute
 * a search in the external service, e.g. opening a web search in the default
 * browser for a web search provider.
 *
 * Returns: %TRUE if external search was successfully launched, otherwise %FALSE
 */
gboolean xfdashboard_search_provider_launch_search(XfdashboardSearchProvider *self,
													XfdashboardSearchTerms *inTerms)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(self), FALSE);
	g_return_val_if_fail(inTerms, FALSE);

	/* Call virtual function */
	return(XFDASHBOARD_SEARCH_PROVIDER_GET_CLASS(self)->launch_search(self, inTerms));
}

/**
 * xfdashboard_search_provider_activate_result:
 * @self: A #XfdashboardSearchProvider
 * @inResultItem: A #GVariant representing a search result item to activate
 * @inWidget: (nullable): The source #GtkWidget triggered the activation of the
 *   search result item or %NULL if invoked programmically
 * @inTerms: (nullable): A #XfdashboardSearchTerms containing the search query
 *   that led to this result, or %NULL if not available
 *
 * Requests the search provider at @self to handle activation of the search
 * result item at @inResultItem.
 *
 * This function is typically invoked when the user interacts with a result
 * widget, e.g. clicking on it. The provider should perform the appropriate
 * action associated with the result, such as launching an application, opening
 * a file, or navigating to a resource.
 *
 * The @inWidget parameter provides context about the source of the activation
 * and may be used by the provider for additional handling or validation.
 *
 * The @inTerms parameter contains the search keywords that led to this result
 * and may be useful for context-specific behavior.
 *
 * Returns: %TRUE if search result item was successfully activated, otherwise
 *   %FALSE
 */
gboolean xfdashboard_search_provider_activate_result(XfdashboardSearchProvider* self,
														GVariant *inResultItem,
														GtkWidget *inWidget,
														XfdashboardSearchTerms *inTerms)
{
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_PROVIDER(self), FALSE);
	g_return_val_if_fail(inResultItem, FALSE);
	g_return_val_if_fail(!inWidget || GTK_IS_WIDGET(inWidget), FALSE);

	/* Call virtual function */
	return(XFDASHBOARD_SEARCH_PROVIDER_GET_CLASS(self)->activate_result(self, inResultItem, inWidget, inTerms));
}
