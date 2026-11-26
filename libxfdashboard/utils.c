/*
 * utils: Common functions, helpers and definitions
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
 * SECTION:utils
 * @title: Utilities
 * @short_description: Common functions, helpers, macros and definitions
 * @include: libxfdashboard/libxfdashboard.h
 *
 * Utility functions to ease some common tasks.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/utils.h>

#include <gio/gdesktopappinfo.h>

#include <libxfdashboard/core.h>
#include <libxfdashboard/desktop-app-info.h>
#include <libxfdashboard/popup-menu-item-app-action.h>
#include <libxfdashboard/popup-menu-item-separator.h>
#include <libxfdashboard/popup-menu-item-window.h>


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_is_valid_id:
 * @inString: The string containing the ID to check
 *
 * Checks if ID specified at @inString matches the requirements to be a
 * valid ID.
 *
 * To be a valid ID it has to begin either with one or multiple '_' (underscores)
 * following by a character of ASCII character set or it has to begin with a
 * character of ASCII character set directly. Each following character can either
 * be a digit, a character of ASCII character set or any of the following symbols:
 * '_' (underscore) or '-' (minus).
 *
 * Returns: %TRUE if @inString contains a valid ID, otherwise %FALSE
 */
gboolean xfdashboard_is_valid_id(const gchar *inString)
{
	const gchar					*iter;

	g_return_val_if_fail(inString && *inString, FALSE);

	/* Check that all characters in string matches the allowed symbols,
	 * digits and characters. Find first one _NOT_ matching this requirement.
	 */
	iter=inString;
	while(*iter)
	{
		if(!g_ascii_isalnum(*iter) &&
			*iter!='_' &&
			*iter!='-')
		{
			return(FALSE);
		}

		/* Check next character in string */
		iter++;
	}

	/* Check if string begins either with '_' (underscore) or with a
	 * character of ASCII character set.
	 */
	if(*inString!='_' &&
		!g_ascii_isalpha(*inString))
	{
		return(FALSE);
	}

	/* If string begins with '_' (underscore) check that the first character
	 * which is not an underscore is a character of ASCII character set.
	 */
	iter=inString;
	while(*iter=='_') iter++;
	if(!g_ascii_isalpha(*iter)) return(FALSE);

	/* If we get here the ID matches the requirements so return TRUE. */
	return(TRUE);
}

/**
 * xfdashboard_notify:
 * @inIconString: The string representation of #XfdashboardImageInfo to set
 *   as icon in notification or %NULL
 * @inMessage: A standard printf() format string for message of notification
 * @...: The parameters to insert into the message format string
 *
 * Simple utility function to show a notification with the formatted message
 * as specified in @inMessage and its parameters.
 *
 * The icon is optional, so @inIconString can be %NULL and no icon will be set.
 * If an icon should be shown, the icon at @inIconString must be provided as a
 * string representation of #XfdashboardImageInfo. This icon string can be
 * retrieved from calling xfdashboard_image_info_to_string(). See also
 * xfdashboard_image_info_new().
 */
void xfdashboard_notify(const gchar *inIconString,
						const gchar *inMessage, ...)
{
	XfdashboardNotification		*notification;
	gchar						*message;
	va_list						args;

	g_return_if_fail(!inIconString || *inIconString);
	g_return_if_fail(!inMessage || *inMessage);

	/* Create notification */
	notification=xfdashboard_notification_new();

	/* Build text for message and set it at notification */
	va_start(args, inMessage);
	message=g_strdup_vprintf(inMessage, args);
	va_end(args);

	xfdashboard_notification_set_message(notification, message);

	/* Set icon if icon string representation was provided by decoding it and
	 * converting it to an image info.
	 */
	if(inIconString)
	{
		XfdashboardImageInfo	*icon;

		icon=xfdashboard_image_info_new(inIconString);
		xfdashboard_notification_set_icon(notification, icon);
		xfdashboard_image_info_unref(icon);
	}

	/* Send notification */
	xfdashboard_notification_send(notification);

	/* Release allocated resources */
	if(message) g_free(message);
	g_object_unref(notification);
}

/* Parse hexadecimal number (up to requested number of characters) */
static gboolean _xfdashboard_parse_rgba_color_hex(const gchar *inToken,
													gint inLength,
													guint16 *outColor)
{
	const gchar             *end;

	g_return_val_if_fail(inToken && *inToken, FALSE);
	g_return_val_if_fail(inLength>=1 && inLength<=2, FALSE);
	g_return_val_if_fail(outColor, FALSE);

	*outColor=0;
	for(end=inToken+inLength; inToken!=end; inToken++)
	{
		if(g_ascii_isxdigit(*inToken))
		{
			*outColor=(*outColor << 4) | g_ascii_xdigit_value(*inToken);
		}
			else return(FALSE);
	}

	return(TRUE);
}

/**
 * xfdashboard_parse_rgba_color:
 * @inString: A string containing the color to parse
 * @outColor: (out): The location to store parsed #GdkRGBA color at
 *
 * Parses color from string at @inString into a #GdkRGBA and stores it at
 * @outColor. It handles colors beginning with a hash on its own and falls back
 * to gdk_rgba_parse() for color names or rgb(...) or rgba(...) tokens.
 *
 * Returns: %TRUE if parsing the color string was successful and %FALSE if
 *   parsing failed.
 */
gboolean xfdashboard_parse_rgba_color(const gchar *inString, GdkRGBA *outColor)
{
	g_return_val_if_fail(inString && *inString, FALSE);
	g_return_val_if_fail(outColor, FALSE);

	/* If color token begins with a hash (#) call pango's color parse function
	 * but with alpha, i.e. pango_color_parse_with_alpha(), because function
	 * gdk_rgba_parse() of GDK cannot parse alpha part of color.
	 */
	if(*inString=='#')
	{
		guint16		r, g, b, a;
		gboolean	hasAlpha;
		size_t		tokenLength;
		gdouble		componentMaxSize;

		/* Move pointer behind hash sign and get size of token */
		inString++;
		tokenLength=strlen(inString);

		/* If length is 3 (#rgb) or 6 (#rrggbb) then parse red, green and
		 * blue hexadecimal color components and unset has-alpha flag. But if
		 * length is 4 (#rgba) or 8 (#rrggbbaa) then parse red, green, blue and
		 * alpha hexadecimal color component and set has-alpha flag. If none
		 * matches, return FALSE as the token cannot be parsed.
		 */
		switch(tokenLength)
		{
			/* Parse #rgb or #rrggbb */
			case 3:
			case 6:
				tokenLength/=3;
				hasAlpha=FALSE;
				componentMaxSize=15;
				break;

			/* Parse #rgba or #rrggbbaa */
			case 4:
			case 8:
				tokenLength/=4;
				hasAlpha=TRUE;
				componentMaxSize=255;
				break;

			/* Cannot parse color token */
			default:
				return(FALSE);
		}

		if(!_xfdashboard_parse_rgba_color_hex(inString, tokenLength, &r) ||
			!_xfdashboard_parse_rgba_color_hex(inString+tokenLength, tokenLength, &g) ||
			!_xfdashboard_parse_rgba_color_hex(inString+(tokenLength*2), tokenLength, &b) ||
			(hasAlpha && !_xfdashboard_parse_rgba_color_hex(inString+(tokenLength*3), tokenLength, &a)))
		{
			return(FALSE);
		}

		/* Set up color parsed */
		outColor->red=r/componentMaxSize;
		outColor->green=g/componentMaxSize;
		outColor->blue=b/componentMaxSize;

		if(hasAlpha) outColor->alpha=a/componentMaxSize;
			else outColor->alpha=1.0;

		/* Return TRUE as we parsed color components successfully */
		return(TRUE);
	}

	/* If we get here the token does not begin with a hash and we call
	 * gdk_rgba_parse() function to parse color name or rgb(...) or rgba(...).
	 */
	return(gdk_rgba_parse(outColor, inString));
}

/**
 * xfdashboard_get_enum_value_name:
 * @inEnumClass: The #GType of enum class
 * @inValue: The numeric value of enumeration at @inEnumClass
 *
 * Returns textual representation for numeric value @inValue of
 * enumeration class @inEnumClass.
 *
 * Returns: (nullable) (transfer full): A string containig the textual
 *   representation or %NULL if @inValue is not a value of enumeration at
 *   @inEnumClass. Use g_free() to free returned string.
 */
gchar* xfdashboard_get_enum_value_name(GType inEnumClass, gint inValue)
{
	GEnumClass				*enumClass;
	GEnumValue				*enumValue;
	gchar					*valueName;

	enumClass=NULL;
	valueName=NULL;

	/* Reference enum class to keep it alive for transformation */
	enumClass=g_type_class_ref(inEnumClass);

	/* Get enum value */
	if(enumClass)
	{
		enumValue=g_enum_get_value(enumClass, inValue);

		/* Get a copy of value's name if it could be found as we will
		 * unreference the enum class with may clean up all enumerations and
		 * the value's name is lost.
		 */
		if(enumValue) valueName=g_strdup(enumValue->value_name);

		/* Release allocated resources */
		g_type_class_unref(enumClass);
	}

	/* Return name */
	return(valueName);
}

/**
 * xfdashboard_get_enum_value_from_nickname:
 * @inEnumClass: The #GType of enum class
 * @inNickname: The nickname for value of enumeration at @inEnumClass
 *
 * Returns integer value for nickname @inNickname of
 * enumeration class @inEnumClass.
 *
 * NOTE: %G_MININT will be returned even if nickname was not found but it can
 *       match the value of enumeration. So do not use this function if
 *       %G_INTMIN could be a valid value for enumeration
 *
 * Returns: An integer value for nickname of enumeration or %G_MININT if
 *   nickname was not found.
 */
gint xfdashboard_get_enum_value_from_nickname(GType inEnumClass, const gchar *inNickname)
{
	GEnumClass				*enumClass;
	GEnumValue				*enumValue;
	gint					 value;

	enumClass=NULL;
	value=G_MININT;

	/* Reference enum class to keep it alive for transformation */
	enumClass=g_type_class_ref(inEnumClass);

	/* Get enum value */
	if(enumClass)
	{
		enumValue=g_enum_get_value_by_nick(enumClass, inNickname);

		/* Get value of enumeration if it could be found */
		if(enumValue) value=enumValue->value;

		/* Release allocated resources */
		if(enumClass) g_type_class_unref(enumClass);
	}

	/* Return integer value */
	return(value);
}

/**
 * xfdashboard_split_string:
 * @inString: The string to split
 * @inDelimiters: A string containg the delimiters
 *
 * Split the string @inString into a NULL-terminated list of tokens using
 * the delimiters at @inDelimiters and removes white-spaces at the beginning
 * and end of each token. Empty tokens will not be added to list.
 *
 * Return value: A newly-allocated %NULL-terminated array of strings or %NULL
 *   in case of an error. Use g_strfreev() to free it.
 */
gchar** xfdashboard_split_string(const gchar *inString, const gchar *inDelimiters)
{
	GSList			*tokens, *delimiters, *l;
	const gchar		*s, *tokenBegin;
	gunichar		c;
	guint			numberTokens;
	gchar			**result;

	g_return_val_if_fail(inString, NULL);
	g_return_val_if_fail(inDelimiters && *inDelimiters, NULL);

	tokens=NULL;
	delimiters=NULL;
	numberTokens=0;

	/* Build list of delimiters */
	s=inDelimiters;
	while(*s)
	{
		/* Get and check UTF-8 delimiter */
		c=g_utf8_get_char_validated(s, -1);
		s=g_utf8_next_char(s);
		if(c==0 || c==(gunichar)-1 || c==(gunichar)-2) continue;

		/* Add UTF-8 delimiter */
		delimiters=g_slist_prepend(delimiters, GINT_TO_POINTER(c));
	}

	/* Find beginning of each token */
	s=inString;
	tokenBegin=NULL;
	while(*s)
	{
		gboolean	isDelimiter;

		/* Get and check UTF-8 character */
		c=g_utf8_get_char_validated(s, -1);
		if(c==0 || c==(gunichar)-1 || c==(gunichar)-2)
		{
			s=g_utf8_next_char(s);
			continue;
		}

		/* Check if character is a delimiter */
		isDelimiter=FALSE;
		for(l=delimiters; !isDelimiter && l; l=g_slist_next(l))
		{
			if(c==(gunichar)GPOINTER_TO_INT(l->data)) isDelimiter=TRUE;
		}

		/* If character is a delimiter retrieve token, trim white-spaces
		 * and add to result list
		 */
		if(isDelimiter && tokenBegin)
		{
			tokens=g_slist_prepend(tokens, g_strndup(tokenBegin, s-tokenBegin));
			numberTokens++;
			tokenBegin=NULL;
		}

		/* If character is not delimiter remember current position in string
		 * as begin of next token if we have not remember one already
		 */
		if(!isDelimiter && !tokenBegin) tokenBegin=s;

		/* Move to next character in string */
		s=g_utf8_next_char(s);
	}

	/* Now we are out of loop to split string into token. But if we have
	 * still remembered a position of a beginning token it was NULL-terminated
	 * and not delimiter-terminated. Add it also to result list.
	 */
	if(tokenBegin)
	{
		tokens=g_slist_prepend(tokens, g_strdup(tokenBegin));
		numberTokens++;
	}

	/* Build result list as a NULL-terminated list of strings */
	result=g_new(gchar*, numberTokens+1);
	result[numberTokens]=NULL;
	for(l=tokens; l; l=g_slist_next(l))
	{
		numberTokens--;
		result[numberTokens]=l->data;
	}

	/* Release allocated resources */
	g_slist_free(delimiters);
	g_slist_free(tokens);

	/* Return result list */
	return(result);
}

/**
 * xfdashboard_strv_equal:
 * @inLeft: a %NULL-terminated array of strings
 * @inRight: another %NULL-terminated array of strings
 *
 * Checks if @inLeft and @inRight contain exactly the same elements in exactly 
 * the same order. Two empty arrays are considered equal. If @inLeft and/or
 * @inRight are %NULL they are considered empty which is the difference to
 * @g_strv_equal().
 *
 * Returns: %TRUE if @inLeft and @inRight are equal, otherwise %FALSE
 */
gboolean xfdashboard_strv_equal(const gchar **inLeft, const gchar **inRight)
{
	static const gchar		*empty[]={ NULL };

	/* If any array pointer is NULL, consider them empty */
	if(!inLeft) inLeft=empty;
	if(!inRight) inRight=empty;

	/* Now compare them */
	return(g_strv_equal(inLeft, inRight));
}

/**
 * xfdashboard_create_app_context:
 * @inWorkspace: (nullable): The workspace where to place application windows on
 *   or %NULL
 *
 * Returns a #GAppLaunchContext suitable for launching applications on the
 * given display and workspace by GIO.
 *
 * If @inWorkspace is specified it sets workspace on which applications will
 * be launched when using this context when running under a window manager
 * that supports multiple workspaces.
 *
 * When the workspace is not specified it is up to the window manager to pick
 * one, typically it will be the current workspace.
 *
 * Returns: (transfer full): The newly created #GAppLaunchContext or %NULL in
 *   case of an error. Use g_object_unref() to free return value.
 */
GAppLaunchContext* xfdashboard_create_app_context(XfdashboardWindowTrackerWorkspace *inWorkspace)
{
	GdkAppLaunchContext				*context;
	XfdashboardWindowTracker		*tracker;

	g_return_val_if_fail(inWorkspace==NULL || XFDASHBOARD_IS_WINDOW_TRACKER_WORKSPACE(inWorkspace), NULL);

	/* Get active workspace if not specified */
	if(!inWorkspace)
	{
		tracker=xfdashboard_core_get_window_tracker();
		inWorkspace=xfdashboard_window_tracker_get_active_workspace(tracker);
	}

	/* Create and set up application context to use either the workspace specified
	* or otherwise current active workspace. We will even set the current active
	* explicitly to launch the application on current workspace even if user changes
	* workspace in the time between launching application and showing first window.
	*/
	context=gdk_display_get_app_launch_context(gdk_display_get_default());
	gdk_app_launch_context_set_desktop(context, xfdashboard_window_tracker_workspace_get_number(inWorkspace));

	/* Return application context */
	return(G_APP_LAUNCH_CONTEXT(context));
}

/**
 * xfdashboard_transform_coords_from_widget_to_stage:
 * @inSourceWidget: A #GtkWidget
 * @inWidgetX: X position relative to widget @inSourceWidget
 * @inWidgetY: Y position relative to widget @inSourceWidget
 * @outStageX: (out) (optional): Location to store X position relative to stage
 * @outStageY: (out) (optional): Location to store Y position relative to stage
 *
 * Translate coordinates @inWidgetX and @inWidgetY relative to allocation of
 * widget at @inSourceWidget to coordinates relative to stage and stores them
 * at @outStageX and @outStageY.
 *
 * In order to perform this operation, both - widget and stage - must be
 * realized.
 *
 * Returns: %FALSE if either widget or stage was not realized. In this case,
 *   nothing is stored in @outStageX and @outStageY. Otherwise %TRUE.
 **/
gboolean xfdashboard_transform_coords_from_widget_to_stage(GtkWidget *inSourceWidget,
															gint inWidgetX, gint inWidgetY,
															gint *outStageX, gint *outStageY)
{
	XfdashboardStage		*stage;
	graphene_point_t		transformedPoint;
	gboolean				success;

	g_return_val_if_fail(GTK_IS_WIDGET(inSourceWidget), FALSE);

	/* Get stage */
	stage=xfdashboard_core_get_stage();
	if(!stage) return(FALSE);

	/* Translate coordinates */
	success=gtk_widget_compute_point(inSourceWidget,
										GTK_WIDGET(stage),
										&GRAPHENE_POINT_INIT(inWidgetX, inWidgetY),
										&transformedPoint);

	/* Store result if successful */
	if(success)
	{
		if(outStageX) *outStageX=transformedPoint.x;
		if(outStageY) *outStageY=transformedPoint.y;
	}

#if DEBUG
	if(!success)
	{
		g_warning("Could not translate widget coords [%d,%d] of widget %s@%p to stage",
					inWidgetX, inWidgetY,
					G_OBJECT_TYPE_NAME(inSourceWidget), inSourceWidget);
	}
#endif

	/* Return success state */
	return(success);
}

/**
 * xfdashboard_transform_coords_from_stage_to_widget:
 * @inDestWidget: A #GtkWidget
 * @inStageX: X position relative to stage
 * @inStageY: Y position relative to stage
 * @outWidgetX: (out) (optional): Location to store X position relative to widget
 * @outWidgetY: (out) (optional): Location to store Y position relative to widget
 *
 * Translate coordinates @inStageX and @inStageY relative to stage to
 * coordinates relative to allocation of widget at @inDestWidget and stores
 * them at @outWidgetX and @outWidgetY.
 *
 * In order to perform this operation, both - widget and stage - must be
 * realized.
 *
 * Returns: %FALSE if either widget or stage was not realized. In this case,
 *   nothing is stored in @outWidgetX and @outWidgetY. Otherwise %TRUE.
 **/
gboolean xfdashboard_transform_coords_from_stage_to_widget(GtkWidget *inDestWidget,
															gint inStageX, gint inStageY,
															gint *outWidgetX, gint *outWidgetY)
{
	XfdashboardStage		*stage;
	graphene_point_t		transformedPoint;
	gboolean				success;

	g_return_val_if_fail(GTK_IS_WIDGET(inDestWidget), FALSE);

	/* Get stage */
	stage=xfdashboard_core_get_stage();
	if(!stage) return(FALSE);

	/* Translate coordinates */
	success=gtk_widget_compute_point(GTK_WIDGET(stage),
										inDestWidget,
										&GRAPHENE_POINT_INIT(inStageX, inStageY),
										&transformedPoint);

	/* Store result if successful */
	if(success)
	{
		if(outWidgetX) *outWidgetX=transformedPoint.x;
		if(outWidgetY) *outWidgetY=transformedPoint.y;
	}

#if DEBUG
	if(!success)
	{
		g_warning("Could not translate stage coords [%d,%d] to widget %s@%p",
					inStageX, inStageY,
					G_OBJECT_TYPE_NAME(inDestWidget), inDestWidget);
	}
#endif

	/* Return success state */
	return(success);
}

/**
 * xfdashboard_get_scene_of_widget:
 * @inWidget: The #GtkWidget for which to find the scene
 *
 * Gets the #XfdashboardScene of the monitor where @inWidget belongs to.
 *
 * Returns: (transfer none): The #XfdashboardScene found or %NULL if none found.
 */
XfdashboardScene* xfdashboard_get_scene_of_widget(GtkWidget *inWidget)
{
	GtkWidget							*parent;

	g_return_val_if_fail(GTK_IS_WIDGET(inWidget), NULL);

	/* Iterate through parent until the stage interface widget is found */
	parent=gtk_widget_get_parent(inWidget);
	while(parent)
	{
		/* Check if currently iterated parent widget is the stage interface */
		if(XFDASHBOARD_IS_SCENE(parent))
		{
			return(XFDASHBOARD_SCENE(parent));
		}

		/* Get parent of currently iterated parent widget */
		parent=gtk_widget_get_parent(parent);
	}

	/* If we get here, return NULL as no parent widget of type stage interface
	 * as no stage interface was found.
	 */
	return(NULL);
}

/**
 * xfdashboard_populate_popup_window_menu_items_for_app_info:
 * @inMenu: The #XfdashboardPopupMenu to populate menu items at
 * @inAppInfo: The #GAppInfo for which to populate menu items
 *
 * Adds menu items for each open window of application specified at @inAppinfo
 * to pop-up menu at @inMenu. The menu items added are fully set up and perform
 * the required action on activation.
 *
 * Returns: The number of menu items added
 */
guint xfdashboard_populate_popup_window_menu_items_for_app_info(XfdashboardPopupMenu *inMenu,
																GAppInfo *inAppInfo)
{
	XfdashboardApplicationTracker			*appTracker;
	guint									numberItems;
	const GList								*windows;
	const GList								*iter;
	GList									*sortedList;
	XfdashboardWindowTracker				*windowTracker;
	XfdashboardWindowTrackerWindow			*window;
	XfdashboardWindowTrackerWorkspace		*activeWorkspace;
	XfdashboardWindowTrackerWorkspace		*windowWorkspace;
	gboolean								separatorAdded;
	GtkWidget								*menuItem;

	g_return_val_if_fail(XFDASHBOARD_IS_POPUP_MENU(inMenu), 0);
	g_return_val_if_fail(G_IS_APP_INFO(inAppInfo), 0);

	numberItems=0;

	/* Get application tracker to retrieve the list of windows for requested
	 * application.
	 */
	appTracker=xfdashboard_core_get_application_tracker();
	if(!appTracker)
	{
		g_critical("Could not get application tracker to get list of windows for '%s'",
					g_app_info_get_display_name(inAppInfo));
		return(0);
	}

	windows=xfdashboard_application_tracker_get_window_list_by_app_info(appTracker, inAppInfo);
	if(!windows) return(0);

	/* Create sorted list of windows. The window is added to begin of list if it
	 * is on active workspace and to end of list if it is on any other workspace.
	 */
	windowTracker=xfdashboard_core_get_window_tracker();
	activeWorkspace=xfdashboard_window_tracker_get_active_workspace(windowTracker);

	sortedList=NULL;
	for(iter=windows; iter; iter=g_list_next(iter))
	{
		/* Get window currently iterated */
		if(!iter->data || !XFDASHBOARD_IS_WINDOW_TRACKER_WINDOW(iter->data)) continue;
		window=XFDASHBOARD_WINDOW_TRACKER_WINDOW(iter->data);

		/* Get workspace of window */
		windowWorkspace=xfdashboard_window_tracker_window_get_workspace(window);

		/* If window is on active workspace add to begin of sorted list,
		 * otherwise add to end of sorted list.
		 */
		if(windowWorkspace==activeWorkspace) sortedList=g_list_prepend(sortedList, window);
			else sortedList=g_list_append(sortedList, window);
	}

	/* Now add menu items for each window in sorted list */
	separatorAdded=FALSE;
	for(iter=sortedList; iter; iter=g_list_next(iter))
	{
		/* Get window currently iterated */
		window=XFDASHBOARD_WINDOW_TRACKER_WINDOW(iter->data);

		/* Get workspace of window */
		windowWorkspace=xfdashboard_window_tracker_window_get_workspace(window);

		/* Add separator if currently iterated window is not on active
		 * workspace then all following windows are not on active workspace
		 * anymore and a separator is added to split them from the ones
		 * on active workspace. But add this separator only once.
		 */
		if(windowWorkspace!=activeWorkspace &&
			!separatorAdded)
		{
			menuItem=xfdashboard_popup_menu_item_separator_new();
			gtk_widget_set_hexpand(menuItem, TRUE);
			xfdashboard_popup_menu_add_item(inMenu, XFDASHBOARD_POPUP_MENU_ITEM(menuItem));

			separatorAdded=TRUE;
		}

		/* Create menu item for window */
		menuItem=xfdashboard_popup_menu_item_window_new(window);
		gtk_widget_set_hexpand(menuItem, TRUE);

		/* Add menu item to pop-up menu */
		xfdashboard_popup_menu_add_item(inMenu, XFDASHBOARD_POPUP_MENU_ITEM(menuItem));

		/* Count number of menu items created */
		numberItems++;
	}

	/* Release allocated resources */
	if(sortedList) g_list_free(sortedList);

	/* Return number of menu items added to pop-up menu */
	return(numberItems);
}

/**
 * xfdashboard_populate_popup_window_menu_items_for_desktop_action:
 * @inMenu: The #XfdashboardPopupMenu to populate menu items at
 * @inAppInfo: The #GAppInfo for which to populate menu items
 *
 * Adds menu items for each action defined for application at @inAppinfo to
 * pop-up menu at @inMenu. The menu items added are fully set up and perform
 * the required action on activation.
 *
 * Returns: The number of menu items added
 */
guint xfdashboard_populate_popup_window_menu_items_for_desktop_action(XfdashboardPopupMenu *inMenu,
																		GAppInfo *inAppInfo)
{
	guint									numberItems;

	g_return_val_if_fail(XFDASHBOARD_IS_POPUP_MENU(inMenu), 0);
	g_return_val_if_fail(G_IS_APP_INFO(inAppInfo), 0);

	numberItems=0;

	/* Check if application actions can be retrieved and pppulate pop-up menu */
	if(XFDASHBOARD_IS_DESKTOP_APP_INFO(inAppInfo))
	{
		const GList							*actions;
		const GList							*iter;
		XfdashboardDesktopAppInfoAction		*action;
		GtkWidget							*menuItem;

		/* Get actions and create a menu item for each one */
		actions=xfdashboard_desktop_app_info_get_actions(XFDASHBOARD_DESKTOP_APP_INFO(inAppInfo));
		for(iter=actions; iter; iter=g_list_next(iter))
		{
			/* Get currently iterated application action */
			action=XFDASHBOARD_DESKTOP_APP_INFO_ACTION(iter->data);
			if(!action) continue;

			/* Create pop-up menu item for currently iterated action */
			menuItem=xfdashboard_popup_menu_item_app_action_new(inAppInfo, xfdashboard_desktop_app_info_action_get_name(action));
			gtk_widget_set_hexpand(menuItem, TRUE);
			xfdashboard_popup_menu_add_item(inMenu, XFDASHBOARD_POPUP_MENU_ITEM(menuItem));

			/* Count number of menu items created */
			numberItems++;
		}
	}
		else if(G_IS_DESKTOP_APP_INFO(inAppInfo))
		{
			const gchar* const				*actions;
			const gchar* const				*iter;
			const gchar						*action;
			GtkWidget						*menuItem;

			/* Get actions and create a menu item for each one */
			actions=g_desktop_app_info_list_actions(G_DESKTOP_APP_INFO(inAppInfo));
			for(iter=actions; *iter; iter++)
			{
				/* Get currently iterated application action */
				action=*iter;

				/* Create pop-up menu item for currently iterated action */
				menuItem=xfdashboard_popup_menu_item_app_action_new(inAppInfo, action);
				gtk_widget_set_hexpand(menuItem, TRUE);
				xfdashboard_popup_menu_add_item(inMenu, XFDASHBOARD_POPUP_MENU_ITEM(menuItem));

				/* Count number of menu items created */
				numberItems++;
			}
		}
		else
		{
			g_warning("Unsupported GAppInfo of type %s to populate pop-up menu",
						G_OBJECT_TYPE_NAME(inAppInfo));
		}

	/* Return number of menu items added to pop-up menu */
	return(numberItems);
}

/**
 * xfdashboard_strcmp0_utf8_nocase:
 * @inLeft: (nullable): an UTF-8 encoded string
 * @inRight: (nullable): an UTF-8 encoded string
 *
 * Compares the UTF-8 encoded strings at @inLeft and @inRight like `g_strcmp0()`
 * but in a case-insensitive way.
 *
 * Returns: 0 if both are equal, a negative value if term in @inLeft is "smaller"
 *   and a positive value if @inRight is smaller.
 */
gint xfdashboard_strcmp0_utf8_nocase(const gchar *inLeft, const gchar *inRight)
{
	gchar		*lowerLeft;
	gchar		*lowerRight;
	gint		result;

	/* First compare NULL-strings */
	if(!inLeft) return(-(inLeft!=inRight));
	if(!inRight) return(inLeft!=inRight);

	/* Get lower-case strings to test */
	lowerLeft=g_utf8_strdown(inLeft, -1);
	lowerRight=g_utf8_strdown(inRight, -1);

	/* Compare both lower-case strings */
	result=g_strcmp0(lowerLeft, lowerRight);

	/* Release allocated resources */
	if(lowerLeft) g_free(lowerLeft);
	if(lowerRight) g_free(lowerRight);

	/* Return comparison result */
	return(result);
}

/**
 * xfdashboard_variant_hash:
 * @inValue: A #GVariant to hash
 *
 * Computes a hash value for @inValue that is consistent with g_variant_equal().
 * Basic types are hashed with g_variant_hash(). Container types are hashed
 * recursively: the type string of the container is hashed first, then each
 * child is hashed in order and the results are combined.
 *
 * Dictionaries (arrays of dictionary entries) need no special handling, since
 * each entry is a container with two children, a key and a value.
 *
 * The hash depends on the order of the children. Two dictionaries with the same
 * entries in a different order therefore produce different hash values,
 * matching the behavior of g_variant_equal().
 *
 * This function is suitable for use as a #GHashFunc, for example in
 * g_hash_table_new(). It is not intended to produce stable values across
 * process runs or GLib versions.
 *
 * Returns: The hash value of @inValue
 */
guint xfdashboard_variant_hash(GVariant *inValue)
{
	guint		hash;
	gsize		numberChildren, i;
	GVariant	*child;

	g_return_val_if_fail(inValue, 0);

	/* If variant is not a container, it is a base type and we can use the
	 * default hashing function for variants and return its hash.
	 */
	if(!g_variant_is_container(inValue))
	{
		hash=g_variant_hash(inValue);
		return(hash);
	}

	/* First hash the type of variant. This way even empty arrays of different
	 * types are not equal.
	 */
	hash=g_str_hash(g_variant_get_type_string(inValue));

	/* Iterate through all children of container variant and hash each child by
	 * calling ourselve recursively.
	 */
	numberChildren=g_variant_n_children(inValue);
	for(i=0; i<numberChildren; i++)
	{
		/* Get currently iterated child in container variant */
		child=g_variant_get_child_value(inValue, i);

		/* Get hash of currently iterated child by calling ourselve */
		hash=(hash*31)+xfdashboard_variant_hash(child);

		/* Release reference taken above at g_variant_get_child_value() */
		g_variant_unref(child);
	}

	/* Return calculated hash from container variant */
	return(hash);
}

/**
 * xfdashboard_stage_of_widget:
 * @inWidget: A #GtkWidget
 *
 * Determine the stage of type #XfdashboardStage the widget at @inWidget belongs
 * to. If the stage cannot be determined, %NULL is returned.
 *
 * Returns: (nullable) (transfer none): The #XfdashboardStage or %NULL
 */
XfdashboardStage* xfdashboard_stage_of_widget(GtkWidget *inWidget)
{
	GtkWidget					*parent;

	g_return_val_if_fail(GTK_IS_WIDGET(inWidget), NULL);

	/* Iterate through all parent widget and return the first one matching
	 * the type of a stage.
	 */
	parent=gtk_widget_get_parent(inWidget);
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
