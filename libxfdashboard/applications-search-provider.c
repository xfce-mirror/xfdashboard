/*
 * applications-search-provider: Search provider querying installed applications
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

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/applications-search-provider.h>

#include <glib/gi18n-lib.h>
#include <gtk/gtk.h>

#include <libxfdashboard/application-database.h>
#include <libxfdashboard/core.h>
#include <libxfdashboard/desktop-app-info.h>
#include <libxfdashboard/drag-action.h>
#include <libxfdashboard/notification.h>
#include <libxfdashboard/popup-action.h>
#include <libxfdashboard/popup-menu-item-label.h>
#include <libxfdashboard/popup-menu-item-separator.h>
#include <libxfdashboard/search-terms.h>
#include <libxfdashboard/utils.h>
#include <libxfdashboard/debug.h>


/**
 * SECTION:applications-search-provider
 * @short_description: Search provider querying installed applications
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardApplicationsSearchProvider is a search provider using the
 * desktop application information of installed application as source to query.
 */

/* Define this class in GObject system */
struct _XfdashboardApplicationsSearchProviderPrivate
{
	/* Instance related */
	XfdashboardApplicationDatabase					*appDB;
	guint											applicationAddedID;
	guint											applicationRemovedID;

	GList											*allApps;
};

G_DEFINE_TYPE_WITH_PRIVATE(XfdashboardApplicationsSearchProvider,
							xfdashboard_applications_search_provider,
							XFDASHBOARD_TYPE_SEARCH_PROVIDER)


/* IMPLEMENTATION: Private variables and methods */

/* Data structure used for actions when setting up result item widgets */
typedef struct _XfdashboardApplicationsSearchProviderActionData		XfdashboardApplicationsSearchProviderActionData;
struct _XfdashboardApplicationsSearchProviderActionData
{
	XfdashboardApplicationsSearchProvider	*self;
	GVariant								*resultItem;
	XfdashboardActor						*widget;
	GAppInfo								*appInfo;
	XfdashboardImageInfo					*appImageInfo;
};

/* Quark declarations */
#define XFDASHBOARD_APPLICATIONS_SEARCH_PROVIDER_ACTION_DATA_QUARK		(_xfdashboard_applications_search_provider_action_data_ref_quark())

static GQuark _xfdashboard_applications_search_provider_action_data_ref_quark(void)
{
	return(g_quark_from_static_string("xfdashboard-applications-search-provider-action-data-quark"));
}

/* Destroy action data attached to a result item widget */
static void _xfdashboard_applications_search_provider_free_action_data(XfdashboardApplicationsSearchProviderActionData *inData)
{
	/* Do nothing if no data was passed */
	if(!inData) return;

	/* Free data in action data */
	if(inData->resultItem) g_variant_unref(inData->resultItem);
	if(inData->appInfo) g_object_unref(inData->appInfo);
	if(inData->appImageInfo) xfdashboard_image_info_unref(inData->appImageInfo);

	/* Free action data structure */
	g_slice_free(XfdashboardApplicationsSearchProviderActionData, inData);
}

/* An application was added to or removed from applications database */
static void _xfdashboard_applications_search_provider_on_application_changed(XfdashboardApplicationsSearchProvider *self,
																			GAppInfo *inAppInfo,
																			gpointer inUserData)
{
	XfdashboardApplicationsSearchProviderPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_APPLICATIONS_SEARCH_PROVIDER(self));

	priv=self->priv;

	/* Release current list of all installed applications */
	if(priv->allApps)
	{
		g_list_free_full(priv->allApps, g_object_unref);
		priv->allApps=NULL;
	}

	/* Get new list of all installed applications */
	priv->allApps=xfdashboard_application_database_get_all_applications(priv->appDB);
}

/* Check if given app info matches search terms and return score as fraction
 * between 0.0and 1.0 - so called "relevance". A negative score means that
 * the given app info does not match at all.
 */
static gdouble _xfdashboard_applications_search_provider_score(XfdashboardApplicationsSearchProvider *self,
																XfdashboardSearchTerms *inSearchTerms,
																GAppInfo *inAppInfo)
{
	gchar											*title;
	gchar											*description;
	GList											*keywords;
	const gchar										*command;
	const gchar										*value;
	gint											matchesFound, matchesExpected;
	gint											iterIndex;
	gdouble											pointsSearch;
	gdouble											score;

	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_SEARCH_PROVIDER(self), -1.0f);
	g_return_val_if_fail(inSearchTerms, -1.0f);
	g_return_val_if_fail(G_IS_APP_INFO(inAppInfo), -1.0f);

	score=-1.0f;
	keywords=NULL;

	/* Empty search term matches no menu item */
	matchesExpected=xfdashboard_search_terms_get_terms_count(inSearchTerms);
	if(matchesExpected==0) return(0.0f);

	/* Calculate the highest score points possible which is the display name
	 * matches all search terms, description matches all search terms and also
	 * the command matches all search terms.
	 *
	 * But matching display names weights more than aatching descriptions and
	 * also matching commands or keywords weights more than matching
	 * descriptions. So the weights are 0.4 for matching display names, 0.25 for
	 * matching commands, 0.25 for matching keywords and 0.1 for matching
	 * descriptions.
	 *
	 * While iterating through all search terms we add the weights "points" for
	 * each matching item and when we iterated through all search terms, we
	 * divide the total weight "points" by the number of search terms to get the
	 * average weight.
	 */
	value=g_app_info_get_display_name(inAppInfo);
	if(value) title=g_utf8_strdown(value, -1);
		else title=NULL;

	value=g_app_info_get_description(inAppInfo);
	if(value) description=g_utf8_strdown(value, -1);
		else description=NULL;

	command=g_app_info_get_executable(inAppInfo);

	if(XFDASHBOARD_IS_DESKTOP_APP_INFO(inAppInfo))
	{
		const GList									*appKeywords;
		const GList									*iter;

		appKeywords=xfdashboard_desktop_app_info_get_keywords(XFDASHBOARD_DESKTOP_APP_INFO(inAppInfo));
		for(iter=appKeywords; iter; iter=g_list_next(iter))
		{
			keywords=g_list_prepend(keywords, g_utf8_strdown(iter->data, -1));
		}
	}

	matchesFound=0;
	pointsSearch=0.0f;
	for(iterIndex=0; iterIndex<matchesExpected; iterIndex++)
	{
		gboolean									termMatch;
		gchar										*commandPos;
		gdouble										pointsTerm;
		gchar										*iterTerm;

		/* Reset "found" indicator and score of current search term */
		termMatch=FALSE;
		pointsTerm=0.0f;

		/* Get currently iterated search term to test in lower-case */
		iterTerm=g_utf8_strdown(xfdashboard_search_terms_get_term(inSearchTerms, iterIndex), -1);

		/* Check for current search term */
		if(title &&
			g_strstr_len(title, -1, iterTerm))
		{
			pointsTerm+=0.4;
			termMatch=TRUE;
		}

		if(keywords)
		{
			GList						*iter;

			for(iter=keywords; iter; iter=g_list_next(iter))
			{
				if(iter->data &&
					g_strstr_len(iter->data, -1, iterTerm))
				{
					pointsTerm+=0.25;
					termMatch=TRUE;
					break;
				}
			}
		}

		if(command)
		{
			commandPos=g_strstr_len(command, -1, iterTerm);
			if(commandPos &&
				(commandPos==command || *(commandPos-1)==G_DIR_SEPARATOR))
			{
				pointsTerm+=0.25;
				termMatch=TRUE;
			}
		}

		if(description &&
			g_strstr_len(description, -1, iterTerm))
		{
			pointsTerm+=0.1;
			termMatch=TRUE;
		}

		/* Increase match counter and sum up points, if we found a match */
		if(termMatch)
		{
			matchesFound++;
			pointsSearch+=pointsTerm;
		}

		/* Release allocated resources */
		if(iterTerm) g_free(iterTerm);
	}

	/* If we got a match in either title, description or command for each search
	 * term, so calculate score.
	 */
	if(matchesFound>=matchesExpected)
	{
		/* Calculate score from weight of points collected from search and
		 * the maximum points from number of expected number of matches.
		 */
		score=MIN(pointsSearch/(matchesExpected*1.0f), 1.0f);
	}

	/* Release allocated resources */
	if(keywords) g_list_free_full(keywords, g_free);
	if(description) g_free(description);
	if(title) g_free(title);

	/* Return score of this application for requested search terms */
	return(score);
}

/* Callback to sort each item in result set */
static gint _xfdashboard_applications_search_provider_sort_result_set(GVariant *inLeft,
																		GVariant *inRight,
																		gpointer inUserData)
{
	XfdashboardApplicationsSearchProvider				*self;
	XfdashboardApplicationsSearchProviderPrivate		*priv;
	const gchar											*leftID;
	const gchar											*rightID;
	GAppInfo											*leftAppInfo;
	GAppInfo											*rightAppInfo;
	const gchar											*leftName;
	const gchar											*rightName;
	gint												result;

	g_return_val_if_fail(inLeft, 0);
	g_return_val_if_fail(inRight, 0);
	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_SEARCH_PROVIDER(inUserData), 0);

	self=XFDASHBOARD_APPLICATIONS_SEARCH_PROVIDER(inUserData);
	priv=self->priv;

	/* Get desktop IDs of both items */
	g_variant_get(inLeft, "&s", &leftID);
	g_variant_get(inRight, "&s", &rightID);

	/* Get desktop application information of both items */
	leftAppInfo=xfdashboard_application_database_lookup_desktop_id(priv->appDB, leftID);
	if(leftAppInfo) leftName=g_app_info_get_display_name(G_APP_INFO(leftAppInfo));
		else leftName=NULL;

	rightAppInfo=xfdashboard_application_database_lookup_desktop_id(priv->appDB, rightID);
	if(rightAppInfo) rightName=g_app_info_get_display_name(G_APP_INFO(rightAppInfo));
		else rightName=NULL;

	/* Get result of comparing both desktop application information objects */
	result=xfdashboard_strcmp0_utf8_nocase(leftName, rightName);

	/* Release allocated resources */
	if(rightAppInfo) g_object_unref(rightAppInfo);
	if(leftAppInfo) g_object_unref(leftAppInfo);

	/* Return result */
	return(result);
}

/* Get desktop app info from result item */
static GAppInfo* _xfdashboard_applications_search_provider_appinfo_from_result_item(XfdashboardApplicationsSearchProvider* inProvider,
																					GVariant *inResultItem)
{
	const gchar		*desktopID;
	GAppInfo		*appInfo;

	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_SEARCH_PROVIDER(inProvider), NULL);
	g_return_val_if_fail(inResultItem, NULL);

	/* Get desktop application ID from result item */
	g_variant_get(inResultItem, "&s", &desktopID);
	if(!desktopID) return(NULL);

	/* Get desktop app info from ID */
	appInfo=xfdashboard_desktop_app_info_new_from_desktop_id(desktopID);

	/* Return desktop app info */
	return(appInfo);
}

/* Lauch application from desktop app info */
static gboolean _xfdashboard_applications_search_provider_launch_appinfo(XfdashboardApplicationsSearchProvider *self,
																			GAppInfo *inAppInfo)
{
	gboolean							started;
	XfdashboardApplicationTracker		*appTracker;
	XfdashboardImageInfo				*icon;
	XfdashboardNotification				*notification;

	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_SEARCH_PROVIDER(self), FALSE);
	g_return_val_if_fail(G_IS_APP_INFO(inAppInfo), FALSE);

	started=FALSE;

	/* Check if we should launch that application or to open a new window */
	appTracker=xfdashboard_core_get_application_tracker();
	if(!xfdashboard_application_tracker_is_running_by_app_info(appTracker, inAppInfo))
	{
		GAppLaunchContext			*context;
		GError						*error;

		/* Create context to start application at */
		context=xfdashboard_create_app_context(NULL);

		/* Try to launch application */
		error=NULL;
		if(!g_app_info_launch(inAppInfo, NULL, context, &error))
		{
			/* Send notification about failed application launch */
			notification=xfdashboard_notification_new();
			xfdashboard_notification_set_subject_va(notification,
													_("Launching application '%s' failed"),
													g_app_info_get_display_name(inAppInfo));
			xfdashboard_notification_set_message(notification,
													(error && error->message) ? error->message : _("Unknown error"));

			icon=xfdashboard_image_info_new_from_gicon(g_app_info_get_icon(inAppInfo));
			xfdashboard_notification_set_icon(notification, icon);
			xfdashboard_image_info_unref(icon);

			xfdashboard_notification_send(notification);
			g_object_unref(notification);

			/* Show warning */
			g_warning("Launching application '%s' failed: %s",
						g_app_info_get_display_name(inAppInfo),
						error ? error->message : "Unknown error");
			if(error) g_error_free(error);
		}
			else
			{
				/* Send notification about successful application launch */
				notification=xfdashboard_notification_new();
				xfdashboard_notification_set_subject_va(notification,
														_("Application '%s' launched"),
														g_app_info_get_display_name(inAppInfo));

				icon=xfdashboard_image_info_new_from_gicon(g_app_info_get_icon(inAppInfo));
				xfdashboard_notification_set_icon(notification, icon);
				xfdashboard_image_info_unref(icon);

				xfdashboard_notification_send(notification);
				g_object_unref(notification);

				/* Emit signal for successful application launch */
				g_signal_emit_by_name(xfdashboard_core_get_default(), "application-launched", inAppInfo);

				/* Request core to quit */
				xfdashboard_core_quit(NULL);

				/* Set flag that launching application was successfully */
				started=TRUE;
			}

		/* Release allocated resources */
		g_object_unref(context);
	}

	/* Release allocated resources */
	g_object_unref(appTracker);

	/* Return "started" state */
	return(started);
}

/* Lauch application from result item */
static gboolean _xfdashboard_applications_search_provider_launch_from_result_item(XfdashboardApplicationsSearchProvider *self,
																					GVariant *inResultItem)
{
	gboolean							started;
	GAppInfo							*appInfo;
	XfdashboardImageInfo				*icon;
	XfdashboardNotification				*notification;

	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_SEARCH_PROVIDER(self), FALSE);
	g_return_val_if_fail(inResultItem, FALSE);

	started=FALSE;
	appInfo=NULL;

	/* Get desktop app info from result item to launch */
	appInfo=_xfdashboard_applications_search_provider_appinfo_from_result_item(self, inResultItem);
	if(!appInfo)
	{
		const gchar									*desktopID;

		/* Get desktop ID from result ID for error messages */
		desktopID=NULL;
		g_variant_get(inResultItem, "&s", &desktopID);

		/* Send notification */
		notification=xfdashboard_notification_new();

		icon=xfdashboard_image_info_new_from_icon_name("dialog-error");
		xfdashboard_notification_set_icon(notification, icon);
		xfdashboard_image_info_unref(icon);

		xfdashboard_notification_set_subject_va(notification,
												_("Launching application '%s' failed"),
												desktopID ? desktopID : _("Unknown application"));
		xfdashboard_notification_set_message_va(notification,
												_("No information available for application with ID '%s'"),
												desktopID ? desktopID : _("Unknown application"));
		xfdashboard_notification_send(notification);
		g_object_unref(notification);

		/* Show warning */
		g_warning("Launching application with ID '%s' failed: %s",
					desktopID,
					"No information available for application");

		/* Return FALSE to indicate that application was not started */
		return(FALSE);
	}

	/* Launch application by desktop app info */
	started=_xfdashboard_applications_search_provider_launch_appinfo(self, appInfo);

	/* Release allocated resources */
	g_object_unref(appInfo);

	/* Return started flag */
	return(started);
}

/* User clicked a result item widget to activate selection */
static void _xfdashboard_applications_search_provider_on_setup_widget_clicked(GtkWidget *inWidget,
																				gpointer inUserData)
{
	XfdashboardApplicationsSearchProviderActionData		*actionData;

	g_return_if_fail(inUserData);

	actionData=(XfdashboardApplicationsSearchProviderActionData*)inUserData;

	/* Launch application */
	_xfdashboard_applications_search_provider_launch_appinfo(actionData->self, actionData->appInfo);
}

/* User selected an application to launch at pop-up menu */
static void _xfdashboard_applications_search_provider_on_popup_menu_item_launch(XfdashboardPopupMenuItem *inMenuItem,
																				gpointer inUserData)
{
	XfdashboardApplicationsSearchProviderActionData		*actionData;

	g_return_if_fail(inUserData);

	actionData=(XfdashboardApplicationsSearchProviderActionData*)inUserData;

	/* Launch application */
	_xfdashboard_applications_search_provider_launch_appinfo(actionData->self, actionData->appInfo);
}

/* Populate pop-up menu */
static gboolean _xfdashboard_applications_search_provider_on_popup_menu(XfdashboardPopupAction *inAction,
																		XfdashboardPopupMenu *inMenu,
																		gpointer inUserData)
{
	XfdashboardApplicationsSearchProviderActionData		*actionData;
	GtkWidget											*source;
	GtkWidget											*menuItem;
	XfdashboardApplicationTracker						*appTracker;

	g_return_val_if_fail(XFDASHBOARD_IS_POPUP_ACTION(inAction), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_POPUP_MENU(inMenu), FALSE);
	g_return_val_if_fail(inUserData, FALSE);

	actionData=(XfdashboardApplicationsSearchProviderActionData*)inUserData;

	/* Get source widget which send the pop-up action */
	source=xfdashboard_action_get_widget(XFDASHBOARD_ACTION(inAction));

	/* Set up pop-up menu */
	xfdashboard_popup_menu_set_source(inMenu, source);

	xfdashboard_popup_menu_set_title(inMenu, g_app_info_get_display_name(actionData->appInfo));
	xfdashboard_popup_menu_set_title_icon(inMenu, actionData->appImageInfo);

	/* Add each open window to pop-up of application */
	if(xfdashboard_populate_popup_window_menu_items_for_app_info(inMenu, actionData->appInfo)>0)
	{
		/* Add a separator to split windows from other actions in pop-up menu */
		menuItem=xfdashboard_popup_menu_item_separator_new();
		gtk_widget_set_hexpand(menuItem, TRUE);
		xfdashboard_popup_menu_add_item(inMenu, XFDASHBOARD_POPUP_MENU_ITEM(menuItem));
	}

	/* Add menu item to launch application if it is not running */
	appTracker=xfdashboard_core_get_application_tracker();
	if(!xfdashboard_application_tracker_is_running_by_app_info(appTracker, actionData->appInfo))
	{
		menuItem=xfdashboard_popup_menu_item_label_new();
		xfdashboard_label_set_text(XFDASHBOARD_LABEL(menuItem), _("Launch"));
		gtk_widget_set_hexpand(menuItem, TRUE);
		xfdashboard_popup_menu_add_item(inMenu, XFDASHBOARD_POPUP_MENU_ITEM(menuItem));

		g_signal_connect(menuItem,
							"activate",
							G_CALLBACK(_xfdashboard_applications_search_provider_on_popup_menu_item_launch),
							actionData);
	}

	/* Add application actions */
	xfdashboard_populate_popup_window_menu_items_for_desktop_action(inMenu, actionData->appInfo);

	/* Pop-up menu is populated, so signal the action that we allow the pop-up
	 * menu to be shown.
	 */
	return(TRUE);
}

/* Drag of a result item widget begins */
static void _xfdashboard_applications_search_provider_on_drag_begin(XfdashboardDragAction *inAction,
																	GtkWidget *inWidget,
																	gint inStageX,
																	gint inStageY,
																	gpointer inUserData)
{
	XfdashboardApplicationsSearchProviderActionData		*actionData;
	gint												iconSize;

	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inAction));
	g_return_if_fail(GTK_IS_WIDGET(inWidget));
	g_return_if_fail(inUserData);

	actionData=(XfdashboardApplicationsSearchProviderActionData*)inUserData;

	/* Prevent signal "clicked" from being emitted on dragged icon */
	// TODO: g_signal_handlers_block_by_func(inWidget, _xfdashboard_quicklaunch_on_application_button_clicked, inUserData);

	/* Set up drag handle from widget button being dragged */
	iconSize=MIN(gtk_widget_get_width(inWidget), gtk_widget_get_height(inWidget));
	iconSize=MAX(1, iconSize);

	xfdashboard_drag_action_set_drag_icon(inAction, actionData->appImageInfo);
	xfdashboard_drag_action_set_drag_icon_size(inAction, iconSize);
}

/* Drag of a quicklaunch icon ends */
static void _xfdashboard_applications_search_provider_on_drag_end(XfdashboardDragAction *inAction,
																	GtkWidget *inWidget,
																	gint inX,
																	gint inY,
																	gpointer inUserData)
{
	XfdashboardApplicationsSearchProviderActionData		*actionData;

	g_return_if_fail(XFDASHBOARD_IS_DRAG_ACTION(inAction));
	g_return_if_fail(inUserData);

	actionData=(XfdashboardApplicationsSearchProviderActionData*)inUserData;

	/* Allow signal "clicked" from being emitted again */
	// TODO: g_signal_handlers_unblock_by_func(inWidget, _xfdashboard_quicklaunch_on_application_button_clicked, inUserData);
}


/* IMPLEMENTATION: XfdashboardSearchProvider */

/* Get result set for requested search terms */
static XfdashboardSearchResultSet* _xfdashboard_applications_search_provider_get_results(XfdashboardSearchProvider *inProvider,
																							XfdashboardSearchTerms *inTerms,
																							XfdashboardSearchResultSet *inPreviousResultSet,
																							GError **outError)
{
	XfdashboardApplicationsSearchProvider				*self;
	XfdashboardApplicationsSearchProviderPrivate		*priv;
	XfdashboardSearchResultSet							*resultSet;
	GList												*iter;
	XfdashboardDesktopAppInfo							*appInfo;
	gdouble												score;

	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_SEARCH_PROVIDER(inProvider), NULL);
	g_return_val_if_fail(inTerms, NULL);
	g_return_val_if_fail(outError==NULL || *outError==NULL, NULL);

	self=XFDASHBOARD_APPLICATIONS_SEARCH_PROVIDER(inProvider);
	priv=self->priv;

	/* Create empty result set to store matching result items */
	resultSet=xfdashboard_search_result_set_new();

	/* Perform search */
	for(iter=priv->allApps; iter; iter=g_list_next(iter))
	{
		/* Get app info to check for match */
		appInfo=XFDASHBOARD_DESKTOP_APP_INFO(iter->data);

		/* If desktop app info should be hidden then continue with next one */
		if(!g_app_info_should_show(G_APP_INFO(appInfo)))
		{
			continue;
		}

		/* Check for a match against search terms */
		score=_xfdashboard_applications_search_provider_score(self, inTerms, G_APP_INFO(appInfo));
		if(score>=0.0f)
		{
			/* Create and add result item to result set */
			xfdashboard_search_result_set_add_item_with_data(resultSet,
																g_variant_new("s", g_app_info_get_id(G_APP_INFO(appInfo))),
																g_variant_new("d", score));
		}
	}

	/* Sort result set */
	xfdashboard_search_result_set_set_sort_func_full(resultSet,
														_xfdashboard_applications_search_provider_sort_result_set,
														g_object_ref(self),
														g_object_unref);

	/* Return result set */
	return(resultSet);
}

/* Get display name (title) from result item */
static gchar* _xfdashboard_applications_search_provider_get_result_name(XfdashboardSearchProvider *inProvider,
																				GVariant *inResultItem)
{
	XfdashboardApplicationsSearchProvider	*self;
	gchar									*name;
	GAppInfo								*appInfo;

	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_SEARCH_PROVIDER(inProvider), NULL);
	g_return_val_if_fail(inResultItem, NULL);

	self=XFDASHBOARD_APPLICATIONS_SEARCH_PROVIDER(inProvider);
	name=NULL;

	/* Get desktop app info from result item */
	appInfo=_xfdashboard_applications_search_provider_appinfo_from_result_item(self, inResultItem);
	if(appInfo) name=g_strdup(g_app_info_get_name(appInfo));

	/* Release allocated resources */
	if(appInfo) g_object_unref(appInfo);

	/* Return result extracted from desktop app info or empty string at least */
	return(name);
}

/* Get description from result item */
static gchar* _xfdashboard_applications_search_provider_get_result_description(XfdashboardSearchProvider *inProvider,
																						GVariant *inResultItem)
{
	XfdashboardApplicationsSearchProvider	*self;
	gchar									*description;
	GAppInfo								*appInfo;

	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_SEARCH_PROVIDER(inProvider), NULL);
	g_return_val_if_fail(inResultItem, NULL);

	self=XFDASHBOARD_APPLICATIONS_SEARCH_PROVIDER(inProvider);
	description=NULL;

	/* Get desktop app info from result item */
	appInfo=_xfdashboard_applications_search_provider_appinfo_from_result_item(self, inResultItem);
	if(appInfo) description=g_strdup(g_app_info_get_description(appInfo));

	/* Release allocated resources */
	if(appInfo) g_object_unref(appInfo);

	/* Return result extracted from desktop app info or empty string at least */
	return(description);
}

/* Get icon from result item */
static XfdashboardImageInfo* _xfdashboard_applications_search_provider_get_result_icon(XfdashboardSearchProvider *inProvider,
																						GVariant *inResultItem)
{
	XfdashboardApplicationsSearchProvider	*self;
	XfdashboardImageInfo					*icon;
	GAppInfo								*appInfo;
	GIcon									*appIcon;

	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_SEARCH_PROVIDER(inProvider), NULL);
	g_return_val_if_fail(inResultItem, NULL);

	self=XFDASHBOARD_APPLICATIONS_SEARCH_PROVIDER(inProvider);
	icon=NULL;
	appIcon=NULL;

	/* Get desktop app info from result item */
	appInfo=_xfdashboard_applications_search_provider_appinfo_from_result_item(self, inResultItem);
	if(appInfo) appIcon=g_app_info_get_icon(appInfo);
	if(appIcon) icon=xfdashboard_image_info_new_from_gicon(appIcon);

	/* Release allocated resources */
	if(appInfo) g_object_unref(appInfo);

	/* Return icon for desktop app info */
	return(icon);
}

/* Set up the widget which was created for a result item of a result set from
 * this search provider obtained from a search request.
 */
static gboolean _xfdashboard_applications_search_provider_setup_result_widget(XfdashboardSearchProvider *inProvider,
																				GVariant *inResultItem,
																				XfdashboardSearchResultActor *inWidget,
																				XfdashboardViewMode *inViewMode)
{
	XfdashboardApplicationsSearchProvider				*self;
	XfdashboardApplicationsSearchProviderActionData		*data;
	GAppInfo											*appInfo;
	XfdashboardAction									*action;

	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_SEARCH_PROVIDER(inProvider), FALSE);
	g_return_val_if_fail(inResultItem, FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_SEARCH_RESULT_ACTOR(inWidget), FALSE);
	g_return_val_if_fail(!inViewMode || XFDASHBOARD_IS_VIEW_MODE(inViewMode), FALSE);

	self=XFDASHBOARD_APPLICATIONS_SEARCH_PROVIDER(inProvider);

	/* Get desktop app info from result item */
	appInfo=_xfdashboard_applications_search_provider_appinfo_from_result_item(self, inResultItem);
	if(!appInfo)
	{
		const gchar										*desktopID;

		/* Get desktop application ID from result item for error messages */
		desktopID=NULL;
		g_variant_get(inResultItem, "&s", &desktopID);

		/* Print warning */
		g_warning("Could not find application with ID '%s' to set up result item widget for search provider ID '%s'",
					desktopID ? desktopID : "unknown application ID",
					xfdashboard_search_provider_get_id(inProvider));

		/* Return FALSE to indicate that we could not set up widget */
		return(FALSE);
	}

	/* Create data structure with common data used in actions and store newly
	 * created data structure at object.
	 */
	data=g_slice_new0(XfdashboardApplicationsSearchProviderActionData);
	data->self=self;
	data->resultItem=g_variant_ref(inResultItem);
	data->widget=XFDASHBOARD_ACTOR(inWidget);
	data->appInfo=g_object_ref(appInfo);
	data->appImageInfo=xfdashboard_image_info_new_from_gicon(g_app_info_get_icon(appInfo));

	g_object_set_qdata_full(G_OBJECT(inWidget),
							XFDASHBOARD_APPLICATIONS_SEARCH_PROVIDER_ACTION_DATA_QUARK,
							data,
							(GDestroyNotify)_xfdashboard_applications_search_provider_free_action_data);

	/* Connect signal handler for "simple" click events */
	g_signal_connect(inWidget,
						"clicked",
						G_CALLBACK(_xfdashboard_applications_search_provider_on_setup_widget_clicked),
						data);

	/* Set up and add pop-up menu action */
	action=xfdashboard_popup_action_new();
	xfdashboard_actor_add_action(XFDASHBOARD_ACTOR(inWidget), action);
	g_signal_connect(action, "popup", G_CALLBACK(_xfdashboard_applications_search_provider_on_popup_menu), data);

	/* Set up and add drag-and-drop action */
	action=xfdashboard_drag_action_new();
	xfdashboard_drag_action_set_drag_threshold(XFDASHBOARD_DRAG_ACTION(action), -1, -1);
	xfdashboard_actor_add_action(XFDASHBOARD_ACTOR(inWidget), action);
	g_signal_connect(action, "drag-begin", G_CALLBACK(_xfdashboard_applications_search_provider_on_drag_begin), data);
	g_signal_connect(action, "drag-end", G_CALLBACK(_xfdashboard_applications_search_provider_on_drag_end), data);

	/* Release allocated resources */
	if(appInfo) g_object_unref(appInfo);

	/* Setting up widget was successfully */
	return(TRUE);
}

/* Activate result item */
static gboolean _xfdashboard_applications_search_provider_activate_result(XfdashboardSearchProvider* inProvider,
																			GVariant *inResultItem,
																			GtkWidget *inWidget,
																			XfdashboardSearchTerms *inTerms)
{
	XfdashboardApplicationsSearchProvider			*self;
	gboolean										started;

	g_return_val_if_fail(XFDASHBOARD_IS_APPLICATIONS_SEARCH_PROVIDER(inProvider), FALSE);
	g_return_val_if_fail(inResultItem, FALSE);
	g_return_val_if_fail(!inWidget || GTK_IS_WIDGET(inWidget), FALSE);

	self=XFDASHBOARD_APPLICATIONS_SEARCH_PROVIDER(inProvider);

	/* Launch application with the result item */
	started=_xfdashboard_applications_search_provider_launch_from_result_item(self, inResultItem);

	/* Return status */
	return(started);
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_applications_search_provider_dispose(GObject *inObject)
{
	XfdashboardApplicationsSearchProvider			*self=XFDASHBOARD_APPLICATIONS_SEARCH_PROVIDER(inObject);
	XfdashboardApplicationsSearchProviderPrivate	*priv=self->priv;

	/* Release allocated resouces */
	if(priv->appDB)
	{
		if(priv->applicationAddedID)
		{
			g_signal_handler_disconnect(priv->appDB, priv->applicationAddedID);
			priv->applicationAddedID=0;
		}

		if(priv->applicationRemovedID)
		{
			g_signal_handler_disconnect(priv->appDB, priv->applicationRemovedID);
			priv->applicationRemovedID=0;
		}

		g_object_unref(priv->appDB);
		priv->appDB=NULL;
	}

	if(priv->allApps)
	{
		g_list_free_full(priv->allApps, g_object_unref);
		priv->allApps=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_applications_search_provider_parent_class)->dispose(inObject);
}

/* Class initialization
 * Override functions in parent classes and define properties
 * and signals
 */
static void xfdashboard_applications_search_provider_class_init(XfdashboardApplicationsSearchProviderClass *klass)
{
	XfdashboardSearchProviderClass		*providerClass=XFDASHBOARD_SEARCH_PROVIDER_CLASS(klass);
	GObjectClass						*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	gobjectClass->dispose=_xfdashboard_applications_search_provider_dispose;

	providerClass->get_results=_xfdashboard_applications_search_provider_get_results;
	providerClass->get_result_name=_xfdashboard_applications_search_provider_get_result_name;
	providerClass->get_result_description=_xfdashboard_applications_search_provider_get_result_description;
	providerClass->get_result_icon=_xfdashboard_applications_search_provider_get_result_icon;
	providerClass->setup_result_widget=_xfdashboard_applications_search_provider_setup_result_widget;
	providerClass->activate_result=_xfdashboard_applications_search_provider_activate_result;
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_applications_search_provider_init(XfdashboardApplicationsSearchProvider *self)
{
	XfdashboardApplicationsSearchProviderPrivate	*priv;
	XfdashboardImageInfo							*icon;

	self->priv=priv=xfdashboard_applications_search_provider_get_instance_private(self);

	/* Get application database but take an extra reference because it is saved
	 * as instance variable and connect signals.
	 */
	priv->appDB=xfdashboard_core_get_application_database();
	g_object_ref(priv->appDB);

	priv->applicationAddedID=g_signal_connect_swapped(priv->appDB,
														"application-added",
														G_CALLBACK(_xfdashboard_applications_search_provider_on_application_changed),
														self);
	priv->applicationRemovedID=g_signal_connect_swapped(priv->appDB,
														"application-removed",
														G_CALLBACK(_xfdashboard_applications_search_provider_on_application_changed),
														self);

	/* Get list of all installed applications */
	priv->allApps=xfdashboard_application_database_get_all_applications(priv->appDB);

	/* Set provider name and icon */
	icon=xfdashboard_image_info_new_from_icon_name("go-home");
	g_object_set(G_OBJECT(self),
					"provider-name", _("Applications"),
					"provider-icon", icon,
					NULL);
	xfdashboard_image_info_unref(icon);
}
