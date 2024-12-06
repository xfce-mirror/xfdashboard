/*
 * theme-css: A theme used for rendering xfdashboard widgets with CSS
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
 * SECTION:theme-css
 * @short_description: A theme CSS engine and resource manager
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardThemeCSS is a CSS engine and resource manager to apply property
 * values to actors derived from #XfdashboardStylable from matching selectors
 * in CSS resources depending on their state.
 *
 * ## Note about resources parser
 *
 * Because all resources for CSS and XML are texts, the parser does convert
 * texts to their needed and native type like booleans, integers etc. The parser
 * can convert textual representation for most common property types. Boolean
 * textual representations for FALSE are "FALSE, "f", "no", "n", "0" and for
 * TRUE they are "TRUE", "t", "yes", "y", "1". Enumeration and flags can be
 * specified either by their names, their nicks or integer values. Flags can be
 * combined with "|" additionally.
 *
 * # Styling {#XfdashboardThemeCSS.Styling}
 *
 * Simply said: Styling is writing a CSS file and describing which properties of
 * which actor to set to which value at certain conditions.
 *
 * The location of the CSS file is specified in theme's index file at the key
 * `Style` and should be a relative path to theme's path. See <link
 * linkend="XfdashboardTheme.File-location-and-structure">File location
 * and structure</link> for further documentation of files and folders.
 *
 * The CSS file must follow the CSS 1.1 specification with one known exception:
 * The keyword `!important` is not supported. Elements in CSS relate to the
 * class name of the corresponding #GObject in case-sensitive manner, e.g.
 * #XfdashboardButton. IDs in CSS relate to actor names as set in property
 * `name` at #GtkWidget or set with gtk_widget_set_name(), e.g. "#quicklaunch"
 * or quicklaunch actor. Classes and pseudo-classes are used as expected.
 *
 * For a list of actor names which can used as ID in CSS file, see section <link
 * linkend="XfdashboardThemeLayout.Layout">Layout</link>.
 *
 * # @-rules {#XfdashboardThemeCSS.@-rules}
 *
 * @-rules are used to define and access constant values or to use any built-in
 * function, e.g. coloring functions but prefixing these functions calls with @
 * is optional.
 *
 * ## @constants {#XfdashboardThemeCSS.@constants}
 *
 * Constants will be defined as a `@constants` selector. The property names in
 * this selector are the constants' names accessible via `@` followed by the
 * name within the other selectors in the CSS - called @-reference. The
 * constants' values can either be numbers, colors, strings or functions whereby
 * strings must be enclosed either by single or double quotation marks. The
 * difference between these two are, that strings enclosed by double quotation
 * marks can contain special character sequences like `\n` or `\r` etc. which
 * will be unescaped to new-lines and so on. Strings enclosed in single
 * quotation marks will not be unescaped and used as-is.
 *
 * <warning>
 *   <para>
 *     Regardless if strings are enclosed in single or double quotation
 *     marks, you cannot reference any constant value or use any built-in
 *     function within the string. You have to break it into two strings
 *     with the @-reference at the point where the string is broken into
 *     two parts, e.g.
 *   </para>
 *
 * |[<!-- language="text" -->
 * "Value of constant-name is: "@constant-name"."
 * ]|
 * </warning>
 *
 * Instead of fixed values you can use any of the built-in functions to
 * calculate the property's value. These functions cannot only be used in
 * `@constants` selectors but in any selector. To call a function, do optionally
 * prefix its name `@` followed by a comma-seperated list of function parameters
 * enclosed by brackets, e.g.
 *
 * |[<!-- language="text" -->
 * @rgba(17, 34, 51, 100%) or rgba(17, 34, 51, 100%)
 * ]|
 *
 * For a list of built-in function and their function paramters, see section
 * <link linkend="XfdashboardThemeLayout.css-functions">List of built-in CSS
 * functions</link>.
 *
 * The `@constants` selector can be declared repeatedly. The latter block will
 * overwrite the values of any previously defined constant with the same
 * constant name. The `@-references` always refer the latest definition parsed
 * so far.
 *
 * The following example will define the constants named `color-fixed` and
 * `color-by-function` and both with value `#112233`.
 *
 * |[<!-- language="css" -->
 * @constants
 * {
 *   color-fixed: #112233;
 *   color-by-function: rga(17, 34, 51);
 * }
 * ]|
 *
 * The value of these constants can later be used in any following selector
 * by their @-references.
 *
 * |[<!-- language="css" -->
 * XfdashboardButton:focus
 * {
 *   background-color: @color-fixed;
 * }
 *
 * XfdashboardApplicationButton:focus
 * {
 *   background-color: @color-by-function;
 * }
 * ]|
 *
 * ## CSS function: @import {#XfdashboardThemeCSS.css-function-import}
 *
 * The `@import` function allows to import other CSS styles from other files.
 *
 * <warning>
 *   <para>
 *     This function cannot be used or referenced within any CSS block. It must precede any other rules.
 *   </para>
 * </warning>
 *
 * <table>
 *   <thead>
 *     <row>
 *       <entry>Syntax</entry>
 *     </row>
 *   </thead>
 *   <tbody>
 *     <row>
 *       <entry><code>@</code>import(filename)</entry>
 *     </row>
 *   </tbody>
 * </table>
 * Imports a CSS files into the current CSS file.
 * <table>
 *   <thead>
 *     <row>
 *       <entry>Parameter</entry>
 *       <entry>Description</entry>
 *     </row>
 *   </thead>
 *   <tbody>
 *     <row>
 *       <entry>filename</entry>
 *       <entry>
 *         An absolute or relative path to the CSS file to import. The filename
 *         should be quoted with either by single or double quotation marks.
 *         Relative paths will be looked up first relative to the path of
 *         current CSS file being parsed. If no such file exists the relative
 *         path will be used relative the theme's path.
 *       </entry>
 *     </row>
 *   </tbody>
 * </table>
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/theme-css.h>

#include <glib/gi18n-lib.h>
#include <glib.h>
#include <gio/gio.h>
#include <gio/gfiledescriptorbased.h>
#include <gtk/gtk.h>
#include <math.h>

#include <libxfdashboard/stylable.h>
#include <libxfdashboard/css-selector.h>
#include <libxfdashboard/debug.h>


/* Define this class in GObject system */
struct _XfdashboardThemeCSSPrivate
{
	/* Instance related */
	gchar		*themePath;

	GList		*selectors;
	GList		*styles;
	GList		*sharedValues;
	GSList		*names;

	GHashTable	*registeredFunctions;

	gint		offsetLine;
};

G_DEFINE_TYPE_WITH_PRIVATE(XfdashboardThemeCSS,
							xfdashboard_theme_css,
							G_TYPE_OBJECT)

/* Properties */
enum
{
	PROP_0,

	PROP_THEME_PATH,

	PROP_LAST
};

static GParamSpec* XfdashboardThemeCSSProperties[PROP_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* The type of CSS selector */
typedef enum /*< skip,prefix=XFDASHBOARD_THEME_CSS_SELECTOR_TYPE >*/
{
	XFDASHBOARD_THEME_CSS_SELECTOR_TYPE_NONE=0,
	XFDASHBOARD_THEME_CSS_SELECTOR_TYPE_SELECTOR,
	XFDASHBOARD_THEME_CSS_SELECTOR_TYPE_CONSTANT
} XfdashboardThemeCSSSelectorType;

/* The CSS selector */
typedef struct _XfdashboardThemeCSSSelector			XfdashboardThemeCSSSelector;
struct _XfdashboardThemeCSSSelector
{
	XfdashboardThemeCSSSelectorType		type;
	XfdashboardCssSelector				*selector;
	GHashTable							*style;
};

/* The matching CSS selector and its score */
typedef struct _XfdashboardThemeCSSSelectorMatch	XfdashboardThemeCSSSelectorMatch;
struct _XfdashboardThemeCSSSelectorMatch
{
	XfdashboardThemeCSSSelector			*selector;
	gint								score;
};

/* The data object used to copy CSS values */
typedef struct _XfdashboardThemeCSSTableCopyData	XfdashboardThemeCSSTableCopyData;
struct _XfdashboardThemeCSSTableCopyData
{
	GHashTable							*hashtable;
	gchar								*source;
};

/* The shared value for CSS values */
typedef struct _XfdashboardThemeCSSSharedValue		XfdashboardThemeCSSSharedValue;
struct _XfdashboardThemeCSSSharedValue
{
	gint								refCount;
	gchar								*value;
	GSList								*transformedValues;
};

/* The CSS value */
struct _XfdashboardThemeCSSValue
{
	const gchar							*source;
	XfdashboardThemeCSSSharedValue		*sharedValue;
};

#define XFDASHBOARD_THEME_CSS_FUNCTION_CALLBACK(f)	((XfdashboardThemeCSSFunctionCallback)(f))
typedef gboolean (*XfdashboardThemeCSSFunctionCallback)(XfdashboardThemeCSS *self,
														const gchar *inName,
														GList *inArguments,
														GValue *outResult,
														GError **outError);

/* Forward declarations */
static void _xfdashboard_theme_css_set_error(XfdashboardThemeCSS *self,
												GError **outError,
												XfdashboardThemeCSSError inCode,
												const gchar *inFormat,
												...) G_GNUC_PRINTF (4, 5);

static gchar* _xfdashboard_theme_css_resolve_at_identifier_internal(XfdashboardThemeCSS *self,
																	GScanner *inScanner,
																	GScanner *inScopeScanner,
																	GList *inScopeSelectors,
																	GHashTable *inScopeSharedValues,
																	const gchar *inRecursionIdentifier);

static gchar* _xfdashboard_theme_css_resolve_at_identifier_by_string(XfdashboardThemeCSS *self,
																		const gchar *inValue,
																		GScanner *inScopeScanner,
																		GList *inScopeSelectors,
																		GHashTable *inScopeSharedValues,
																		const gchar *inRecursionIdentifier);

/* Helper function to set up GError object in this parser */
static void _xfdashboard_theme_css_set_error(XfdashboardThemeCSS *self,
												GError **outError,
												XfdashboardThemeCSSError inCode,
												const gchar *inFormat,
												...)
{
	GError		*tempError;
	gchar		*message;
	va_list		args;

	/* Get error message */
	va_start(args, inFormat);
	message=g_strdup_vprintf(inFormat, args);
	va_end(args);

	/* Create error object */
	tempError=g_error_new_literal(XFDASHBOARD_THEME_CSS_ERROR, inCode, message);

	/* Set error */
	g_propagate_error(outError, tempError);

	/* Release allocated resources */
	g_free(message);
}

/* Create css shared value entry */
static XfdashboardThemeCSSSharedValue* _xfdashboard_theme_css_shared_value_new(const gchar *inValue)
{
	XfdashboardThemeCSSSharedValue		*self;

	g_return_val_if_fail(inValue && *inValue, NULL);

	/* Create a css shared value entry and initialize it with provided value
	 * as static string.
	 */ 
	self=g_new0(XfdashboardThemeCSSSharedValue, 1);
	self->refCount=1;
	self->value=g_strdup(inValue);

	/* Return new css shared value entry */
	return(self);
}

/* Reference a css shared value entry */
static XfdashboardThemeCSSSharedValue* _xfdashboard_theme_css_shared_value_ref(XfdashboardThemeCSSSharedValue *self)
{
	g_return_val_if_fail(self, NULL);

	/* Increase reference counter */
	self->refCount++;

	/* Return with increased reference counter */
	return(self);
}

/* Unreference a css shared value entry */
static void _xfdashboard_theme_css_shared_value_free_transformed_value(GValue *inData)
{
	g_return_if_fail(inData);

	/* Release allocated resources */
	g_value_unset(inData);
	g_slice_free(GValue, inData);
}

static void _xfdashboard_theme_css_shared_value_unref(XfdashboardThemeCSSSharedValue *self)
{
	g_return_if_fail(self);

	/* Decrease reference counter */
	self->refCount--;

	/* Return here and do not free memory and allocated resources if reference
	 * counter is above zero.
	 */
	if(self->refCount>0) return;

	/* Release memory of boxed type and its allocated resources */
	if(self->value)
	{
		g_free(self->value);
		self->value=NULL;
	}

	if(self->transformedValues)
	{
		g_slist_free_full(self->transformedValues, (GDestroyNotify)_xfdashboard_theme_css_shared_value_free_transformed_value);
		self->transformedValues=NULL;
	}

	g_free(self);
}

/* Find a css shared value entry in already loaded list or in optional provided
 * hash-table of currently loaded css file.
 */
static XfdashboardThemeCSSSharedValue* _xfdashboard_theme_css_shared_value_get(XfdashboardThemeCSS *self,
																				GHashTable *inScopeSharedValues,
																				const gchar *inValue)
{
	XfdashboardThemeCSSPrivate			*priv;
	GList								*iter;
	XfdashboardThemeCSSSharedValue		*sharedValue;

	g_return_val_if_fail(XFDASHBOARD_IS_THEME_CSS(self), NULL);
	g_return_val_if_fail(inValue && *inValue, NULL);

	priv=self->priv;

	/* Lookup value in theme's already loaded shared values */
	for(iter=priv->sharedValues; iter; iter=g_list_next(iter))
	{
		GHashTable						*sharedValuesTable;

		/* Get currently iterated shared value hashtable */
		sharedValuesTable=(GHashTable*)iter->data;
		if(!sharedValuesTable) continue;

		/* Lookup value in shared value hashtable */
		if(g_hash_table_lookup_extended(sharedValuesTable, inValue, NULL, (gpointer*)&sharedValue))
		{
			/* Return found shared value */
			return(sharedValue);
		}
	}

	/* Lookup value in shared values of current scope if provided */
	if(inScopeSharedValues)
	{
		/* Lookup value in provided hashtable of current scope */
		if(g_hash_table_lookup_extended(inScopeSharedValues, inValue, NULL, (gpointer*)&sharedValue))
		{
			/* Return found shared value */
			return(sharedValue);
		}
	}

	/* If we get here, we did not find a matching shared value entry in any
	 * list or hash-table. So return NULL.
	 */
	return(NULL);
}

/* Create css value instance */
static XfdashboardThemeCSSValue* _xfdashboard_theme_css_value_new(void)
{
	XfdashboardThemeCSSValue			*self;

	/* Create empty CSS self */
	self=g_slice_new0(XfdashboardThemeCSSValue);

	/* Return created CSS self */
	return(self);
}

/* Destroy css value instance */
static void _xfdashboard_theme_css_value_free(XfdashboardThemeCSSValue *self)
{
	g_return_if_fail(self);

	/* Release allocated resources */
	if(self->sharedValue) _xfdashboard_theme_css_shared_value_unref(self->sharedValue);

	/* Free CSS self */
	g_slice_free(XfdashboardThemeCSSValue, self);
}


/* Copy a property */
static void _xfdashboard_theme_css_copy_table(gpointer inKey, gpointer inValue, gpointer inUserData)
{
	XfdashboardThemeCSSValue			*value;
	XfdashboardThemeCSSTableCopyData	*copyData;

	g_return_if_fail(inKey);
	g_return_if_fail(inValue);
	g_return_if_fail(inUserData);

	/* Get copy data */
	copyData=(XfdashboardThemeCSSTableCopyData*)inUserData;

	/* Create and set up CSS value from value and copy data */
	value=_xfdashboard_theme_css_value_new();
	value->source=copyData->source;
	value->sharedValue=_xfdashboard_theme_css_shared_value_ref((XfdashboardThemeCSSSharedValue*)inValue);

	/* Add CSS value to hashtable at copy data */
	g_hash_table_insert(copyData->hashtable, inKey, value);
}

/* Free selector match */
static void _xfdashboard_themes_css_selector_match_free(XfdashboardThemeCSSSelectorMatch *inData)
{
	g_slice_free(XfdashboardThemeCSSSelectorMatch, inData);
}

/* Append strings or characters to string in-place */
static gchar* _xfdashboard_theme_css_append_string(gchar *ioString1, const gchar *inString2)
{
	gchar	*tmp;

	if(!ioString1) return(g_strdup(inString2));

	if(!inString2) return(ioString1);

	tmp=g_strconcat(ioString1, inString2, NULL);
	g_free(ioString1);
	return(tmp);
}

static gchar* _xfdashboard_theme_css_append_char(gchar *ioString, gchar inChar)
{
	gchar	*tmp;
	gint	length;

	if(!ioString)
	{
		tmp=g_malloc(2);
		length=0;
	}
		else
		{
			length=strlen(ioString);
			tmp=g_realloc(ioString, length+2);
		}

	tmp[length]=inChar;
	tmp[length+1]='\0';

	return(tmp);
}

/* Destroy selector */
static void _xfdashboard_theme_css_selector_free(XfdashboardThemeCSSSelector *inSelector)
{
	g_return_if_fail(inSelector);

	/* Free allocated resources */
	if(inSelector->selector) g_object_unref(inSelector->selector);
	if(inSelector->style) g_hash_table_unref(inSelector->style);

	/* Free selector itself */
	g_slice_free(XfdashboardThemeCSSSelector, inSelector);
}

/* Create selector */
static XfdashboardThemeCSSSelector* _xfdashboard_theme_css_selector_new(const gchar *inName)
{
	XfdashboardThemeCSSSelector		*selector;

	selector=g_slice_new0(XfdashboardThemeCSSSelector);
	selector->type=XFDASHBOARD_THEME_CSS_SELECTOR_TYPE_NONE;
  
	return(selector);
}

/* Get function argument and transform it to requested type.
 * Returned value must first be cleared with g_value_unset() and then freed with
 * g_free().
 */
static GValue* _xfdashboard_theme_css_get_argument(XfdashboardThemeCSS *self,
													GList *inArguments,
													guint inArgumentIndex,
													GType inRequestedType,
													GError **outError)
{
	GValue			argValue=G_VALUE_INIT;
	GValue			*resultValue;
	guint			numberArguments;

	g_return_val_if_fail(XFDASHBOARD_IS_THEME_CSS(self), NULL);
	g_return_val_if_fail(inArguments, NULL);
	g_return_val_if_fail(!outError || *outError==NULL, NULL);

	/* Check if argument index is in range */
	numberArguments=g_list_length(inArguments);
	if(inArgumentIndex>=numberArguments)
	{
		/* Set error message */
		_xfdashboard_theme_css_set_error(self,
											outError,
											XFDASHBOARD_THEME_CSS_ERROR_FUNCTION_ERROR,
											"Cannot get argument %d because only %d arguments are available",
											inArgumentIndex,
											numberArguments);

		/* Return NULL to indicate error */
		return(NULL);
	}

	/* Create empty result value of requested type */
	resultValue=g_new0(GValue, 1);
	if(!resultValue)
	{
		/* Set error message */
		_xfdashboard_theme_css_set_error(self,
											outError,
											XFDASHBOARD_THEME_CSS_ERROR_FUNCTION_ERROR,
											"Cannot allocate memory for argument %d",
											inArgumentIndex);

		/* Return NULL to indicate error */
		return(NULL);
	}

	resultValue=g_value_init(resultValue, inRequestedType);

	/* Get argument value which is a string */
	g_value_init(&argValue, G_TYPE_STRING);
	g_value_set_string(&argValue, (gchar*)g_list_nth_data(inArguments, inArgumentIndex));

	/* Transform argument value to result value of requested type */
	if(!g_value_transform(&argValue, resultValue))
	{
		/* Set error message */
		_xfdashboard_theme_css_set_error(self,
											outError,
											XFDASHBOARD_THEME_CSS_ERROR_FUNCTION_ERROR,
											"Cannot transform argument %d from type '%s' to type '%s'",
											inArgumentIndex,
											g_type_name(G_VALUE_TYPE(&argValue)),
											g_type_name(G_VALUE_TYPE(resultValue)));

		/* Unset result value so that NULL will be returned at the end */
		g_value_unset(resultValue);
		g_free(resultValue);
		resultValue=NULL;
	}

	/* Release allocated resources */
	g_value_unset(&argValue);

	/* Return argument value of requested type which may be NULL on error */
	return(resultValue);
}

/* Helper function to convert GdkRGBA colors to the HLS format */
static void _xfdashboard_theme_css_color_to_hls(const GdkRGBA *inColor,
												gfloat *outHue,
												gfloat *outLuminance,
												gfloat *outSaturation)
{
	gfloat		min, max, delta;
	gfloat		h, l, s;

	g_return_if_fail(inColor);

	/* Get min and max of RGB components */
	if(inColor->red>inColor->green)
	{
		if(inColor->red > inColor->blue) max=inColor->red;
			else max=inColor->blue;

		if(inColor->green < inColor->blue) min=inColor->green;
			else min=inColor->blue;
	}
		else
		{
			if(inColor->green > inColor->blue) max=inColor->green;
				else max=inColor->blue;

			if(inColor->red < inColor->blue) min=inColor->red;
				else min=inColor->blue;
		}

	/* Convert to HLS format */
	l=(max+min)/2;
	s=0;
	h=0;

	if(max!=min)
	{
		if(l<=0.5) s=(max-min) / (max+min);
			else s=(max-min) / (2.0-max-min);

		delta=max-min;

		if(inColor->red==max) h=(inColor->green-inColor->blue) / delta;
			else if(inColor->green==max) h=2.0+(inColor->blue-inColor->red) / delta;
			else if(inColor->blue==max) h=4.0+(inColor->red-inColor->green) / delta;

		h*=60;
		if(h<0) h+=360.0;
	}

	/* Store result */
	if(outHue) *outHue=h;
	if(outLuminance) *outLuminance=l;
	if(outSaturation) *outSaturation=s;
}

/* Helper function to convert colors in HLS format to GdkRGBA colors */
static void _xfdashboard_theme_css_color_from_hls(gfloat inHue,
													gfloat inLuminance,
													gfloat inSaturation,
													GdkRGBA *outColor)
{
	gfloat		tmp1, tmp2;
	gfloat		tmp3[3];
	gfloat		clr[3];
	gint		i;

	g_return_if_fail(outColor);

	/* If saturation is zero, set up a gray color and return */
	if(inSaturation==0)
	{
		/* Set up gray color */
		outColor->red=outColor->green=outColor->blue=inLuminance;

		/* Return */
		return;
	}

	/* Convert to RGB */
	inHue /= 360.0;

	if(inLuminance<=0.5) tmp2=inLuminance*(1.0+inSaturation);
		else tmp2=inLuminance+inSaturation-(inLuminance*inSaturation);

	tmp1=2.0*inLuminance-tmp2;

	tmp3[0]=inHue+1.0/3.0;
	tmp3[1]=inHue;
	tmp3[2]=inHue-1.0/3.0;

	for(i=0; i<3; i++)
	{
		if(tmp3[i]<0) tmp3[i]+=1.0;
		if(tmp3[i]>1) tmp3[i]-=1.0;

		if(6.0*tmp3[i]<1.0) clr[i]=tmp1+(tmp2-tmp1)*tmp3[i]*6.0;
			else if(2.0*tmp3[i]<1.0) clr[i]=tmp2;
			else if(3.0*tmp3[i]<2.0) clr[i]=(tmp1+(tmp2-tmp1)*((2.0/3.0)-tmp3[i])*6.0);
			else clr[i]=tmp1;
	}

	/* Store result */
	outColor->red=floorf(clr[0]+0.5);
	outColor->green=floorf(clr[1]+0.5);
	outColor->blue=floorf(clr[2]+0.5);
}

/* Helper function to shade a GdkRGBA color by a factor */
static void _xfdashboard_theme_css_color_shade(const GdkRGBA *inColor,
												gdouble inFactor,
												GdkRGBA *outColor)
{
	gfloat h, l, s;

	g_return_if_fail(inColor);
	g_return_if_fail(outColor);

	/* Convert input color to HLS */
	_xfdashboard_theme_css_color_to_hls(inColor, &h, &l, &s);

	/* Shade color */
	l*=inFactor;
	if(l<0.0) l=0.0;
		else if(l>1.0) l=1.0;

	s*=inFactor;
	if(s<0.0) s=0.0;
		else if(s>1.0) s=1.0;

	/* Convert shade color in HLS to output color */
	_xfdashboard_theme_css_color_from_hls(h, l, s, outColor);

	/* But keep alpha from input color in output color */
	outColor->alpha=inColor->alpha;
}

/* Helper function to convert a string containing either a number or a
 * percentage to color component value which must be between 0.0 and 255.0.
 */
static gboolean _xfdashboard_theme_css_parse_string_to_color_component(XfdashboardThemeCSS *self,
																		const gchar *inString,
																		guint8 *outValue,
																		GError **outError)
{
	gdouble			componentValue;
	gchar			*end;

	g_return_val_if_fail(XFDASHBOARD_IS_THEME_CSS(self), FALSE);

	/* Check if string is given */
	if(!inString || *inString==0)
	{
		/* Set error message */
		_xfdashboard_theme_css_set_error(self,
											outError,
											XFDASHBOARD_THEME_CSS_ERROR_FUNCTION_ERROR,
											"Missing string to convert to color component value.");

		/* Return with error status */
		return(FALSE);
	}

	/* Parse string to value between 0.0 and 255.0 or percentage between 0.0 an
	 * 100.0 which will be transformed to a value between 0.0 and 255.0.
	 */
	componentValue=g_ascii_strtod(inString, &end);
	if(*end)
	{
		if(*end=='%')
		{
			componentValue=(componentValue/100.0)*256.0;
			end++;
		}

		while(*end)
		{
			if(!g_ascii_isspace(*end))
			{
				gchar		*message;

				/* Set error message */
				message=g_strdup_printf("Cannot convert string '%s' to color factor value.", inString);
				_xfdashboard_theme_css_set_error(self,
													outError,
													XFDASHBOARD_THEME_CSS_ERROR_FUNCTION_ERROR,
													"%s",
													message);
				g_free(message);

				/* Return with error status */
				return(FALSE);
			}
		}
	}

	/* Check if component value is in range (between 0.0 and 255.0) */
	if(componentValue<0.0 || componentValue>=256.0)
	{
		/* Set error message */
		_xfdashboard_theme_css_set_error(self,
											outError,
											XFDASHBOARD_THEME_CSS_ERROR_FUNCTION_ERROR,
											"Color factor value %.2f is out of range",
											componentValue);

		/* Return with error status */
		return(FALSE);
	}

	/* If we get here we could compute color component value so set up result */
	if(outValue) *outValue=(guint8)componentValue;
	return(TRUE);
}

/* CSS function: try_icons(icon_name[, ...])
 * Takes a variable number of arguments. Each argument is a string containing
 * the icon name to lookup. The first one which could be found successfully
 * will be returned. If no one could be found the last string looked up will be
 * returned.
 */
static gboolean _xfdashboard_theme_css_function_try_icons(XfdashboardThemeCSS *self,
															const gchar *inName,
															GList *inArguments,
															GValue *outResult,
															GError **outError)
{
	XfdashboardThemeCSSPrivate	*priv;
	GtkIconTheme				*iconTheme;

	g_return_val_if_fail(XFDASHBOARD_IS_THEME_CSS(self), FALSE);
	g_return_val_if_fail(inName && *inName, FALSE);
	g_return_val_if_fail(inArguments, FALSE);
	g_return_val_if_fail(outResult, FALSE);
	g_return_val_if_fail(!outError || *outError==NULL, FALSE);

	priv=self->priv;
	iconTheme=gtk_icon_theme_get_for_display(gdk_display_get_default());

	/* Initialize result with empty string. It will be overriden with found
	 * icon name if successful.
	 */
	g_value_init(outResult, G_TYPE_STRING);
	g_value_set_string(outResult, "\'\'");

	/* Iterate through arguments, try to find the icon and return first one found */
	while(inArguments)
	{
		const gchar				*iconName;
		gchar					*iconFilename;

		/* Get icon name */
		iconName=(const gchar*)inArguments->data;

		/* If icon name is an absolute path to a file then check if it exists */
		if(g_path_is_absolute(iconName) &&
			g_file_test(iconName, G_FILE_TEST_EXISTS))
		{
			/* Set up result */
			g_value_set_string(outResult, iconName);
			return(TRUE);
		}

		/* Check if it is a relative path to a file and check if it exists */
		iconFilename=g_build_filename(priv->themePath, iconName, NULL);
		if(g_file_test(iconFilename, G_FILE_TEST_EXISTS))
		{
			/* Release allocated resources */
			g_free(iconFilename);

			/* Set up result */
			g_value_set_string(outResult, iconName);

			return(TRUE);
		}
		g_free(iconFilename);

		/* Icon name is neither an absolute nor relative path to a file
		 * so check if it is a stock icon.
		 */
		if(gtk_icon_theme_has_icon(iconTheme, iconName))
		{
			/* Set up result */
			g_value_set_string(outResult, iconName);

			return(TRUE);
		}

		/* The icon name could not be found try next one */
		inArguments=g_list_next(inArguments);

		/* If no argument to try is left, use the currently checked one, which
		 * is the last one in list
		 */
		if(!inArguments)
		{
			/* Set up result */
			g_value_set_string(outResult, iconName);

			return(TRUE);
		}
	}

	return(TRUE);
}

/* CSS function: lighter(color) and darken(color)
 * Takes one argument which is a color and lightens or darkens it.
 */
static gboolean _xfdashboard_theme_css_function_lighter_darker(XfdashboardThemeCSS *self,
																const gchar *inName,
																GList *inArguments,
																GValue *outResult,
																GError **outError)
{
	GError			*error;
	GValue			*value;
	GdkRGBA			*color;
	GdkRGBA			result;

	g_return_val_if_fail(XFDASHBOARD_IS_THEME_CSS(self), FALSE);
	g_return_val_if_fail(inName && *inName, FALSE);
	g_return_val_if_fail(inArguments, FALSE);
	g_return_val_if_fail(outResult, FALSE);
	g_return_val_if_fail(!outError || *outError==NULL, FALSE);

	error=NULL;

	/* Get color to lighten or to darken */
	value=_xfdashboard_theme_css_get_argument(self, inArguments, 0, GDK_TYPE_RGBA, &error);
	if(!value)
	{
		g_propagate_error(outError, error);
		return(FALSE);
	}

	color=gdk_rgba_copy(g_value_get_boxed(value));
	g_value_unset(value);
	g_free(value);

	/* Lighten or darken color */
	if(g_strcmp0(inName, "lighter")==0) _xfdashboard_theme_css_color_shade(color, 1.3, &result);
		else _xfdashboard_theme_css_color_shade(color, 0.7, &result);

	/* Set up result */
	g_value_init(outResult, GDK_TYPE_RGBA);
	g_value_set_boxed(outResult, &result);

	/* Release allocated resources */
	gdk_rgba_free(color);

	return(TRUE);
}

/* CSS function: alpha(color, factor)
 * Takes two arguments. First one is a color and the second one is the factor to
 * increase or descrease alpha value of color with.
 */
static gboolean _xfdashboard_theme_css_function_alpha(XfdashboardThemeCSS *self,
														const gchar *inName,
														GList *inArguments,
														GValue *outResult,
														GError **outError)
{
	GError			*error;
	GValue			*value;
	GdkRGBA			*color;
	gdouble			factor;
	gdouble			alpha;
	GdkRGBA			result;

	g_return_val_if_fail(XFDASHBOARD_IS_THEME_CSS(self), FALSE);
	g_return_val_if_fail(inName && *inName, FALSE);
	g_return_val_if_fail(inArguments, FALSE);
	g_return_val_if_fail(outResult, FALSE);
	g_return_val_if_fail(!outError || *outError==NULL, FALSE);

	error=NULL;

	/* Get color to adjust alpha value */
	value=_xfdashboard_theme_css_get_argument(self, inArguments, 0, GDK_TYPE_RGBA, &error);
	if(!value)
	{
		g_propagate_error(outError, error);
		return(FALSE);
	}

	color=gdk_rgba_copy(g_value_get_boxed(value));
	g_value_unset(value);
	g_free(value);

	/* Get alpha change factor */
	value=_xfdashboard_theme_css_get_argument(self, inArguments, 1, G_TYPE_DOUBLE, &error);
	if(!value)
	{
		/* Release allocated resources */
		gdk_rgba_free(color);

		/* Propagate error message and return failure result */
		g_propagate_error(outError, error);
		return(FALSE);
	}

	factor=g_value_get_double(value);
	g_value_unset(value);
	g_free(value);

	/* Change alpha value of color by factor */
	alpha=(gdouble)color->alpha * factor;
	if(alpha<0.0) alpha=0.0;
		else if(alpha>1.0) alpha=1.0;

	result.red=color->red;
	result.green=color->green;
	result.blue=color->blue;
	result.alpha=alpha;

	/* Set up result */
	g_value_init(outResult, GDK_TYPE_RGBA);
	g_value_set_boxed(outResult, &result);

	/* Release allocated resources */
	gdk_rgba_free(color);

	return(TRUE);
}

/* CSS function: shade(color, factor)
 * Takes two arguments. First one is a color and the second one is the shade
 * factor.
 */
static gboolean _xfdashboard_theme_css_function_shade(XfdashboardThemeCSS *self,
														const gchar *inName,
														GList *inArguments,
														GValue *outResult,
														GError **outError)
{
	GError			*error;
	GValue			*value;
	GdkRGBA			*color;
	gdouble			factor;
	GdkRGBA			result;

	g_return_val_if_fail(XFDASHBOARD_IS_THEME_CSS(self), FALSE);
	g_return_val_if_fail(inName && *inName, FALSE);
	g_return_val_if_fail(inArguments, FALSE);
	g_return_val_if_fail(outResult, FALSE);
	g_return_val_if_fail(!outError || *outError==NULL, FALSE);

	error=NULL;

	/* Get color to shade */
	value=_xfdashboard_theme_css_get_argument(self, inArguments, 0, GDK_TYPE_RGBA, &error);
	if(!value)
	{
		g_propagate_error(outError, error);
		return(FALSE);
	}

	color=gdk_rgba_copy(g_value_get_boxed(value));
	g_value_unset(value);
	g_free(value);

	/* Get shade factor */
	value=_xfdashboard_theme_css_get_argument(self, inArguments, 1, G_TYPE_DOUBLE, &error);
	if(!value)
	{
		/* Release allocated resources */
		gdk_rgba_free(color);

		/* Propagate error message and return failure result */
		g_propagate_error(outError, error);
		return(FALSE);
	}

	factor=g_value_get_double(value);
	g_value_unset(value);
	g_free(value);

	/* Shade color by factor */
	_xfdashboard_theme_css_color_shade(color, factor, &result);

	/* Set up result */
	g_value_init(outResult, GDK_TYPE_RGBA);
	g_value_set_boxed(outResult, &result);

	return(TRUE);
}

/* CSS function: mix(color1, color2, factor)
 * Takes three arguments. First two are colors and the third one is a factor
 * between 0.0 and 1.0 defining how much the resulting color moved from color1
 * to color2. The factor is more or less a progress fraction of the
 * transformation of color1 to color2.
 */
static gboolean _xfdashboard_theme_css_function_mix(XfdashboardThemeCSS *self,
													const gchar *inName,
													GList *inArguments,
													GValue *outResult,
													GError **outError)
{
	GError			*error;
	GValue			*value;
	GdkRGBA			*color1;
	GdkRGBA			*color2;
	gdouble			factor;
	GdkRGBA			result;

	g_return_val_if_fail(XFDASHBOARD_IS_THEME_CSS(self), FALSE);
	g_return_val_if_fail(inName && *inName, FALSE);
	g_return_val_if_fail(inArguments, FALSE);
	g_return_val_if_fail(outResult, FALSE);
	g_return_val_if_fail(!outError || *outError==NULL, FALSE);

	error=NULL;

	/* Get first color (initial) */
	value=_xfdashboard_theme_css_get_argument(self, inArguments, 0, GDK_TYPE_RGBA, &error);
	if(!value)
	{
		g_propagate_error(outError, error);
		return(FALSE);
	}

	color1=gdk_rgba_copy(g_value_get_boxed(value));
	g_value_unset(value);
	g_free(value);

	/* Get second color (final) */
	value=_xfdashboard_theme_css_get_argument(self, inArguments, 1, GDK_TYPE_RGBA, &error);
	if(!value)
	{
		/* Release allocated resources */
		gdk_rgba_free(color1);

		/* Propagate error message and return failure result */
		g_propagate_error(outError, error);
		return(FALSE);
	}

	color2=gdk_rgba_copy(g_value_get_boxed(value));
	g_value_unset(value);
	g_free(value);

	/* Get factor (progress fraction) */
	value=_xfdashboard_theme_css_get_argument(self, inArguments, 2, G_TYPE_DOUBLE, &error);
	if(!value)
	{
		/* Release allocated resources */
		gdk_rgba_free(color2);
		gdk_rgba_free(color1);

		/* Propagate error message and return failure result */
		g_propagate_error(outError, error);
		return(FALSE);
	}

	factor=g_value_get_double(value);
	g_value_unset(value);
	g_free(value);

	if(factor<0.0 || factor>1.0)
	{
		/* Release allocated resources */
		gdk_rgba_free(color2);
		gdk_rgba_free(color1);

		/* Set error message */
		_xfdashboard_theme_css_set_error(self,
											outError,
											XFDASHBOARD_THEME_CSS_ERROR_FUNCTION_ERROR,
											"Factor %.2f is out of range [0.0 ... 1.0]",
											factor);

		/* Return with error status */
		return(FALSE);
	}

	/* Compute mixed color by factor */
	result.red=color1->red+(color2->red-color1->red)*factor;
	result.green=color1->green+(color2->green-color1->green)*factor;
	result.blue=color1->blue+(color2->blue-color1->blue)*factor;
	result.alpha=color1->alpha+(color2->alpha-color1->alpha)*factor;

	/* Set up result */
	g_value_init(outResult, GDK_TYPE_RGBA);
	g_value_set_boxed(outResult, &result);

	return(TRUE);
}

/* CSS function: rgb(r, g, b) and rgba(r, g, b, a)
 * Take variable number of arguments which must all be string. Iterates through
 * string argument and returns first one resolving in a valid icon (file or stock icon).
 */
static gboolean _xfdashboard_theme_css_function_rgb_rgba(XfdashboardThemeCSS *self,
															const gchar *inName,
															GList *inArguments,
															GValue *outResult,
															GError **outError)
{
	GError			*error;
	GValue			*value;
	gboolean		isRGBA;
	gint			i;
	guint8			color[3];
	gdouble			alpha;
	GdkRGBA			result;

	g_return_val_if_fail(XFDASHBOARD_IS_THEME_CSS(self), FALSE);
	g_return_val_if_fail(inName && *inName, FALSE);
	g_return_val_if_fail(inArguments, FALSE);
	g_return_val_if_fail(outResult, FALSE);
	g_return_val_if_fail(!outError || *outError==NULL, FALSE);

	error=NULL;

	/* Check if RGB or RGBA should be computed */
	isRGBA=(g_strcmp0(inName, "rgba")==0 ? TRUE : FALSE);

	/* Get arguments and compute color component values but stop on first
	 * argument failing.
	 */
	for(i=0; i<3; i++)
	{
		/* Get argument */
		value=_xfdashboard_theme_css_get_argument(self, inArguments, i, G_TYPE_STRING, &error);
		if(!value)
		{
			g_propagate_error(outError, error);
			return(FALSE);
		}

		/* Compute color component value */
		if(!_xfdashboard_theme_css_parse_string_to_color_component(self,
																	g_value_get_string(value),
																	&color[i],
																	&error))
		{
			g_propagate_error(outError, error);

			/* Release allocated resources */
			g_value_unset(value);
			g_free(value);

			return(FALSE);
		}

		/* Release allocated resources */
		g_value_unset(value);
		g_free(value);
	}

	if(isRGBA)
	{
		/* Get alpha factor */
		value=_xfdashboard_theme_css_get_argument(self, inArguments, 3, G_TYPE_DOUBLE, &error);
		if(!value)
		{
			/* Propagate error message and return failure result */
			g_propagate_error(outError, error);
			return(FALSE);
		}

		alpha=g_value_get_double(value);
		g_value_unset(value);
		g_free(value);

		if(alpha<0.0 || alpha>1.0)
		{
			gchar		*message;

			/* Set error message */
			message=g_strdup_printf("Alpha factor %.2f is out of range", alpha);
			_xfdashboard_theme_css_set_error(self,
												outError,
												XFDASHBOARD_THEME_CSS_ERROR_FUNCTION_ERROR,
												"%s",
												message);
			g_free(message);

			/* Return with error status */
			return(FALSE);
		}
	}
		else alpha=1.0;

	/* Set up result */
	result.red=color[0]/255.0;
	result.green=color[1]/255.0;
	result.blue=color[2]/255.0;
	result.alpha=alpha;

	g_value_init(outResult, GDK_TYPE_RGBA);
	g_value_set_boxed(outResult, &result);

	return(TRUE);
}

/* Check if identifier is a registered CSS function */
static gboolean _xfdashboard_theme_css_is_function_identifier(XfdashboardThemeCSS *self,
																const gchar *inIdentifier)
{
	XfdashboardThemeCSSPrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_THEME_CSS(self), FALSE);
	g_return_val_if_fail(inIdentifier && *inIdentifier, FALSE);

	priv=self->priv;

	/* If no hash-table for mapping function names to function callback exists
	 * or no function with requested identifier was registered, return FALSE.
	 */
	if(!priv->registeredFunctions ||
		!g_hash_table_lookup_extended(priv->registeredFunctions, inIdentifier, NULL, NULL))
	{
		return(FALSE);
	}

	/* If we get here the identifier was registered as function */
	return(TRUE);
}

/* Register CSS function */
static void _xfdashboard_theme_css_register_function(XfdashboardThemeCSS *self,
														const gchar *inName,
														XfdashboardThemeCSSFunctionCallback inCallback)
{
	XfdashboardThemeCSSPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_THEME_CSS(self));
	g_return_if_fail(inName);
	g_return_if_fail(inCallback);

	priv=self->priv;

	/* Create hash-table for mapping function names to function callback
	 * if this hash-table does not exist yet.
	 */
	if(!priv->registeredFunctions)
	{
		priv->registeredFunctions=g_hash_table_new_full(g_str_hash,
														g_str_equal,
														g_free,
														NULL);
	}

	/* Check if a function with this name is already registered */
	if(g_hash_table_lookup_extended(priv->registeredFunctions, inName, NULL, NULL))
	{
		g_warning("CSS function '%s' is already registered.", inName);
		return;
	}

	/* Register function by adding name (as key) and callback (as value) to
	 * hash-table of registered functions.
	 */
	g_hash_table_insert(priv->registeredFunctions, g_strdup(inName), inCallback);
}

/* Resolve '@' identifier.
 * Prints error message and returns NULL if unresolvable.
 */
static gchar* _xfdashboard_theme_css_parse_at_identifier(XfdashboardThemeCSS *self,
															GScanner *ioScanner,
															GScanner *inScopeScanner,
															GList *inScopeSelectors,
															GHashTable *inScopeSharedValues,
															const gchar *inRecursionIdentifier,
															gboolean inUseCurrentToken)
{
	XfdashboardThemeCSSPrivate				*priv;
	GTokenType								token;
	gchar									*identifier;
	GList									*iter;
	gchar									*errorMessage;
	XfdashboardThemeCSSFunctionCallback		functionCallback;

	g_return_val_if_fail(XFDASHBOARD_IS_THEME_CSS(self), NULL);
	g_return_val_if_fail(ioScanner, NULL);
	g_return_val_if_fail(!inRecursionIdentifier || *inRecursionIdentifier, NULL);

	priv=self->priv;

	/* Get identifier */
	if(inUseCurrentToken) token=g_scanner_cur_token(ioScanner);
		else token=g_scanner_get_next_token(ioScanner);
	if(token!=G_TOKEN_IDENTIFIER)
	{
		g_scanner_unexp_token(inScopeScanner,
								G_TOKEN_IDENTIFIER,
								NULL,
								NULL,
								NULL,
								"An identifier must follow '@'",
								FALSE);
		return(NULL);
	}

	identifier=g_strdup(ioScanner->value.v_identifier);

	/* Check if identifier is a function then parse and collect function
	 * arguments and call function.
	 */
	if(g_hash_table_lookup_extended(priv->registeredFunctions, identifier, NULL, (gpointer*)&functionCallback))
	{
		gboolean				error;
		GList					*arguments;
		gchar					*arg;
		GScannerConfig			*scannerConfig;
		GScannerConfig			*oldScannerConfig;
		gchar					*result;

		error=FALSE;
		arguments=NULL;
		result=NULL;
		arg=NULL;

		/* Set up scanner config for parsing function arguments */
		oldScannerConfig=ioScanner->config;

#if GLIB_CHECK_VERSION(2, 67, 4)
		scannerConfig=(GScannerConfig*)g_memdup2(ioScanner->config, sizeof(GScannerConfig));
#else
		scannerConfig=(GScannerConfig*)g_memdup(ioScanner->config, sizeof(GScannerConfig));
#endif
		scannerConfig->cset_skip_characters=" \t\n";
		scannerConfig->char_2_token=TRUE;
		scannerConfig->scan_string_sq=TRUE;
		scannerConfig->scan_string_dq=TRUE;
		ioScanner->config=scannerConfig;

		/* Function arguments must begin with '('. Check for it and parse function arguments ... */
		XFDASHBOARD_DEBUG(self, THEME,
							"Fetching arguments to for calling function '%s'",
							identifier);

		token=g_scanner_get_next_token(ioScanner);
		if(token==G_TOKEN_LEFT_PAREN)
		{
			token=g_scanner_get_next_token(ioScanner);
			while(!error && token!=G_TOKEN_RIGHT_PAREN && token!=G_TOKEN_EOF)
			{
				switch((gint)token)
				{
					case G_TOKEN_IDENTIFIER:
					case '@':
						/* If token is '@' then peek next token and resolve the
						 * identififer ... */
						if((gint)token=='@')
						{
							token=g_scanner_get_next_token(ioScanner);
						}
							/* ... otherwise token is already an identifier and
							 * we check if is not a registered function because
							 * then we add the identifier to argument as-is and
							 * break to continue with next token.
							 */
							else if(!_xfdashboard_theme_css_is_function_identifier(self, ioScanner->value.v_identifier))
							{
								arg=_xfdashboard_theme_css_append_string(arg, ioScanner->value.v_identifier);
								break;
							}

						if(token==G_TOKEN_IDENTIFIER)
						{
							gchar		*orginalValue;
							gchar		*resolvedValue;

							/* Remember identifier to resolve */
							orginalValue=g_strdup(ioScanner->value.v_identifier);

							/* Restore old scanner config */
							ioScanner->config=oldScannerConfig;

							/* Resolve '@'-identifier */
							resolvedValue=_xfdashboard_theme_css_parse_at_identifier(self,
																						ioScanner,
																						inScopeScanner,
																						inScopeSelectors,
																						inScopeSharedValues,
																						inRecursionIdentifier,
																						TRUE);

							/* Resolve resolved value to get final value */
							if(resolvedValue)
							{
								gchar	*finalResolvedValue;

								/* Resolve resolved value */
								finalResolvedValue=_xfdashboard_theme_css_resolve_at_identifier_by_string(self,
																											resolvedValue,
																											inScopeScanner,
																											inScopeSelectors,
																											inScopeSharedValues,
																											inRecursionIdentifier);

								/* Release old value and set new one */
								g_free(resolvedValue);
								resolvedValue=finalResolvedValue;
							}

							if(resolvedValue)
							{
								arg=_xfdashboard_theme_css_append_string(arg, resolvedValue);
								g_free(resolvedValue);
							}
								else
								{
									error=TRUE;
									XFDASHBOARD_DEBUG(self, THEME,
														"Could not resolve '%s' for argument #%d of function '%s'",
														orginalValue,
														g_list_length(arguments),
														identifier);
								}

							/* Set new scanner config again to parse remaining arguments */
							ioScanner->config=scannerConfig;

							/* Forget identifier */
							g_free(orginalValue);
						}
							else
							{
								error=TRUE;
								g_scanner_unexp_token(inScopeScanner,
														G_TOKEN_IDENTIFIER,
														NULL,
														NULL,
														NULL,
														"An identifier must follow '@'",
														FALSE);
							}
						break;

					case G_TOKEN_COMMA:
						if(arg)
						{
							/* Add function argument to list of arguments */
							arguments=g_list_append(arguments, arg);
							XFDASHBOARD_DEBUG(self, THEME,
												"Added argument #%d: '%s'",
												g_list_length(arguments),
												arg);

							/* Prepare for next argument */
							arg=NULL;
						}
							else
							{
								error=TRUE;
								g_scanner_unexp_token(inScopeScanner,
														G_TOKEN_ERROR,
														NULL,
														NULL,
														NULL,
														"Missing function argument",
														FALSE);
							}
						break;

					case G_TOKEN_STRING:
						arg=_xfdashboard_theme_css_append_string(arg, ioScanner->value.v_string);
						break;

					case G_TOKEN_LEFT_PAREN:
					case G_TOKEN_LEFT_CURLY:
					case G_TOKEN_RIGHT_CURLY:
					case G_TOKEN_LEFT_BRACE:
					case G_TOKEN_RIGHT_BRACE:
						{
							gchar		*message;

							error=TRUE;

							/* Set error message */
							message=g_strdup_printf("Invalid character '%c' in function argument", (gchar)token);
							g_scanner_unexp_token(inScopeScanner,
													G_TOKEN_ERROR,
													NULL,
													NULL,
													NULL,
													message,
													FALSE);
							g_free(message);
						}
						break;

					default:
						if(token<128 && g_ascii_isprint((gchar)token))
						{
							arg=_xfdashboard_theme_css_append_char(arg, (gchar)token);
						}
							else
							{
								error=TRUE;
								g_scanner_unexp_token(inScopeScanner,
														G_TOKEN_ERROR,
														NULL,
														NULL,
														NULL,
														"Invalid character in function argument",
														FALSE);
							}
						break;
				}

				/* Continue with next token */
				token=g_scanner_get_next_token(ioScanner);
			}

			/* Add final function argument to list of arguments if available
			 * because we will not see a comma as function argument seperator
			 * which will cause the argument to be added. So check now for a
			 * remaining and final argument and add it.
			 */
			if(arg)
			{
				/* Add function argument to list of arguments */
				arguments=g_list_append(arguments, arg);
				XFDASHBOARD_DEBUG(self, THEME,
									"Added final argument #%d: '%s'",
									g_list_length(arguments),
									arg);

				/* Does not make sense but just in case - prepare for next argument ;) */
				arg=NULL;
			}

			/* A function must end at ')'. If it does not it is an error. */
			if(!error && token!=G_TOKEN_RIGHT_PAREN)
			{
				error=TRUE;
				g_scanner_unexp_token(inScopeScanner,
										G_TOKEN_RIGHT_PAREN,
										NULL,
										NULL,
										NULL,
										"Missing ')' after function",
										FALSE);
			}
		}
			/* ... otherwise it an error because the function arguments did not begin
			 * with '(' and could not be parsed.
			 */
			else
			{
				error=TRUE;
				g_scanner_unexp_token(inScopeScanner,
										G_TOKEN_LEFT_PAREN,
										NULL,
										NULL,
										NULL,
										"Missing '(' after function",
										FALSE);
			}

		/* Restore old scanner config */
		ioScanner->config=oldScannerConfig;
		g_free(scannerConfig);

		/* Do function call if no error occured so far */
		if(!error)
		{
			GValue				functionValue=G_VALUE_INIT;
			GError				*functionError;
			gboolean			functionSuccess;

			/* Initialize for function call */
			functionError=NULL;

			XFDASHBOARD_DEBUG(self, THEME,
								"Calling registered function %s with %d arguments",
								identifier,
								g_list_length(arguments));
			functionSuccess=(functionCallback)(self, identifier, arguments, &functionValue, &functionError);
			if(functionSuccess)
			{
				GValue			stringValue=G_VALUE_INIT;

				/* Transform function value into a string */
				g_value_init(&stringValue, G_TYPE_STRING);

				XFDASHBOARD_DEBUG(self, THEME,
									"Transforming result of function %s from %s to %s",
									identifier,
									G_VALUE_TYPE_NAME(&functionValue),
									G_VALUE_TYPE_NAME(&stringValue));

				if(g_value_transform(&functionValue, &stringValue))
				{
					result=g_value_dup_string(&stringValue);
				}
					else
					{
						error=TRUE;

						/* Set error message */
						errorMessage=g_strdup_printf("Could not transform result of function '%s' to a string",
														identifier);
						g_scanner_unexp_token(inScopeScanner,
												G_TOKEN_ERROR,
												NULL,
												NULL,
												NULL,
												errorMessage,
												FALSE);
						g_free(errorMessage);
					}

				/* Release allocated resources */
				g_value_unset(&stringValue);
				g_value_unset(&functionValue);

				XFDASHBOARD_DEBUG(self, THEME,
									"Calling function %s with %d arguments succeeded with result: %s",
									identifier,
									g_list_length(arguments),
									result);
			}
				else
				{
					gchar		*message;

					XFDASHBOARD_DEBUG(self, THEME,
										"Calling function %s with %d arguments failed: %s",
										identifier,
										g_list_length(arguments),
										(functionError && functionError->message) ? functionError->message : "Unknown error");

					/* Set error message */
					if(functionError && functionError->message)
					{
						message=g_strdup_printf("Function '%s' failed with error: %s",
													identifier,
													functionError->message);
					}
						else
						{
							message=g_strdup_printf("Function '%s' failed!",
														identifier);
						}

					g_scanner_unexp_token(inScopeScanner,
											G_TOKEN_ERROR,
											NULL,
											NULL,
											NULL,
											message,
											FALSE);

					/* Release allocated resources */
					if(functionError) g_error_free(functionError);
					if(message) g_free(message);
				}
		}

		/* Release allocated resources */
		if(arguments) g_list_free_full(arguments, (GDestroyNotify)g_free);
		g_free(identifier);

		/* Return value found */
		return(result);
	}

	/* Identifier is a constant so lookup constant by iterating through all
	 * constants selectors backwards and use first value found. We iterate
	 * through these selectors backwards (first in selectors of current
	 * file/scope  then all previous ones) to let last definition win.
	 */
	if(inRecursionIdentifier &&
		g_strcmp0(identifier, inRecursionIdentifier)==0)
	{
		/* Identifier was unresolvable because of indefinite recursion,
		 * so print error message and also a critical message.
		 */
		g_critical("Indefinte recursion of @-constant '%s' detected - aborting parsing", inRecursionIdentifier);

		errorMessage=g_strdup_printf("Cannot resolve identifier '@%s' because of indefinite recursion", identifier);
		g_scanner_unexp_token(inScopeScanner,
								G_TOKEN_ERROR,
								NULL,
								NULL,
								NULL,
								errorMessage,
								FALSE);
		g_free(errorMessage);

		/* Release allocated resources */
		g_free(identifier);

		/* Identifier was unresolvable so return NULL */
		return(NULL);
	}

	for(iter=g_list_last(inScopeSelectors); iter; iter=g_list_previous(iter))
	{
		XfdashboardThemeCSSSelector			*selector;
		XfdashboardThemeCSSSharedValue		*sharedValue;

		/* Get selector */
		selector=(XfdashboardThemeCSSSelector*)iter->data;

		/* Handle only constants selectors */
		if(selector->type==XFDASHBOARD_THEME_CSS_SELECTOR_TYPE_CONSTANT)
		{
			/* Lookup (shared) value of constant selector */
			if(g_hash_table_lookup_extended(selector->style, identifier, NULL, (gpointer*)&sharedValue))
			{
				/* Release allocated resources */
				g_free(identifier);

				/* Return value found */
				return(g_strdup(sharedValue->value));
			}
		}
	}

	for(iter=g_list_last(priv->selectors); iter; iter=g_list_previous(iter))
	{
		XfdashboardThemeCSSSelector			*selector;
		XfdashboardThemeCSSSharedValue		*sharedValue;

		/* Get selector */
		selector=(XfdashboardThemeCSSSelector*)iter->data;

		/* Handle only constants selectors */
		if(selector->type==XFDASHBOARD_THEME_CSS_SELECTOR_TYPE_CONSTANT)
		{
			/* Lookup (shared) value of constant selector */
			if(g_hash_table_lookup_extended(selector->style, identifier, NULL, (gpointer*)&sharedValue))
			{
				/* Release allocated resources */
				g_free(identifier);

				/* Return value found */
				return(g_strdup(sharedValue->value));
			}
		}
	}

	/* Identifier was unresolvable so print error message */
	errorMessage=g_strdup_printf("Unresolvable identifier '@%s'", identifier);
	g_scanner_unexp_token(inScopeScanner,
							G_TOKEN_ERROR,
							NULL,
							NULL,
							NULL,
							errorMessage,
							FALSE);
	g_free(errorMessage);

	/* Release allocated resources */
	g_free(identifier);

	/* Identifier was unresolvable so return NULL */
	return(NULL);
}

static gchar* _xfdashboard_theme_css_resolve_at_identifier_internal(XfdashboardThemeCSS *self,
																	GScanner *inScanner,
																	GScanner *inScopeScanner,
																	GList *inScopeSelectors,
																	GHashTable *inScopeSharedValues,
																	const gchar *inRecursionIdentifier)
{
	GTokenType		token;
	gchar			*value;
	gchar			*haveResolvedAtIdentifier;

	g_return_val_if_fail(XFDASHBOARD_IS_THEME_CSS(self), NULL);
	g_return_val_if_fail(inScanner, NULL);
	g_return_val_if_fail(inScopeScanner, NULL);
	g_return_val_if_fail(!inRecursionIdentifier || *inRecursionIdentifier, NULL);

	/* Parse value and resolve '@' identifier */
	haveResolvedAtIdentifier=NULL;
	value=NULL;

	token=g_scanner_get_next_token(inScanner);
	while(token!=G_TOKEN_EOF)
	{
		switch(token)
		{
			case G_TOKEN_IDENTIFIER:
				if(_xfdashboard_theme_css_is_function_identifier(self, inScanner->value.v_identifier))
				{
					gchar		*functionValue;

					/* Resolve value and append resolved value but stop parsing
					 * and return NULL if unresolvable.
					 */
					functionValue=_xfdashboard_theme_css_parse_at_identifier(self,
																				inScanner,
																				inScopeScanner,
																				inScopeSelectors,
																				inScopeSharedValues,
																				inRecursionIdentifier,
																				TRUE);
					if(!functionValue)
					{
						g_free(value);
						return(NULL);
					}

					value=_xfdashboard_theme_css_append_string(value, functionValue);

					/* Release allocated resources */
					g_free(functionValue);
				}
					else
					{
						value=_xfdashboard_theme_css_append_string(value, inScanner->value.v_identifier);
					}
				break;

			case G_TOKEN_STRING:
				value=_xfdashboard_theme_css_append_string(value, inScanner->value.v_string);
				break;

			case G_TOKEN_CHAR:
				/* Check for character '@' identifing an identifier which needs
				 * to get resolved ...
				 */
				if(inScanner->value.v_char=='@')
				{
					gchar		*constantValue;

					/* Resolve value and append resolved value but stop parsing
					 * and return NULL if unresolvable. Also remember the '@'
					 * identifier we have resolved to get new value resolved.
					 */
					token=g_scanner_peek_next_token(inScanner);
					if(token!=G_TOKEN_IDENTIFIER) return(NULL);

					if(!haveResolvedAtIdentifier) haveResolvedAtIdentifier=g_strdup(inScanner->next_value.v_identifier);

					constantValue=_xfdashboard_theme_css_parse_at_identifier(self,
																				inScanner,
																				inScopeScanner,
																				inScopeSelectors,
																				inScopeSharedValues,
																				inRecursionIdentifier,
																				FALSE);
					if(!constantValue)
					{
						g_free(value);
						return(NULL);
					}

					value=_xfdashboard_theme_css_append_string(value, constantValue);

					/* Release allocated resources */
					g_free(constantValue);
				}
					/* ... otherwise just add character to value */
					else value=_xfdashboard_theme_css_append_char(value, inScanner->value.v_char);
				break;

			default:
				/* This code should never be reached! */
				g_assert_not_reached();
				break;
		}

		/* Continue with next token */
		token=g_scanner_get_next_token(inScanner);
	}

	/* If any '@' identifier was found and resolved, we need to re-parse
	 * resolved value for further '@' identifiers.
	 */
	if(haveResolvedAtIdentifier)
	{
		gchar		*resolvedValue;

		/* Call ourselve recursive to resolve any '@' identifier which might be
		 * in value resolved this time using the resolver function
		 * _xfdashboard_theme_css_resolve_at_identifier_by_string().
		 */
		XFDASHBOARD_DEBUG(self, THEME,
							"Resolving css value '%s' because of constant identifier '%s'",
							value,
							haveResolvedAtIdentifier);

		resolvedValue=_xfdashboard_theme_css_resolve_at_identifier_by_string(self,
																				value,
																				inScopeScanner,
																				inScopeSelectors,
																				inScopeSharedValues,
																				haveResolvedAtIdentifier);

		XFDASHBOARD_DEBUG(self, THEME,
							"Resolved css value '%s' to '%s' recursively because of constant identifier '%s'",
							value,
							resolvedValue,
							haveResolvedAtIdentifier);

		/* Release old value and new one */
		g_free(value);
		value=resolvedValue;

		/* Release allocated resources */
		g_free(haveResolvedAtIdentifier);
	}

	/* Return resolved value */
	return(value);
}

static gchar* _xfdashboard_theme_css_resolve_at_identifier_by_string(XfdashboardThemeCSS *self,
																		const gchar *inText,
																		GScanner *inScopeScanner,
																		GList *inScopeSelectors,
																		GHashTable *inScopeSharedValues,
																		const gchar *inRecursionIdentifier)
{
	GScanner		*scanner;
	gchar			*value;
	static gint		callDepth=0;

	g_return_val_if_fail(XFDASHBOARD_IS_THEME_CSS(self), NULL);
	g_return_val_if_fail(inScopeScanner, NULL);
	g_return_val_if_fail(inText, NULL);
	g_return_val_if_fail(!inRecursionIdentifier || *inRecursionIdentifier, NULL);

	/* Increment call depth and check if it is too deep now to avoid recursive
	 * resolves of '@' identifier definitions.
	 */
	callDepth++;
	if(callDepth>128)
	{
		gchar		*error;

		error=g_strdup_printf("Possible recursion detected because call depth is too deep while resolving '%s'",
								inText);
		g_scanner_unexp_token(inScopeScanner,
								G_TOKEN_ERROR,
								NULL,
								NULL,
								NULL,
								error,
								FALSE);
		g_free(error);

		return(NULL);
	}

	/* Create scanner to resolve value of '@' identifier */
	scanner=g_scanner_new(NULL);

	/* Set up scanner config
	 * - Identifiers are allowed to contain '-' (minus sign) as non-first
	 *   characters
	 * - Disallow scanning float values as we need '.' for identifiers
	 * - Set up single comment line not to include '#' as this character is need
	 *   for identifiers
	 * - Disable parsing HEX values
	 * - Identifiers cannot be single quoted
	 * - Identifiers cannot be double quoted
	 */
	scanner->config->cset_identifier_first=G_CSET_a_2_z "#_-0123456789" G_CSET_A_2_Z G_CSET_LATINS G_CSET_LATINC;
	scanner->config->cset_identifier_nth=scanner->config->cset_identifier_first;
	scanner->config->scan_identifier_1char=1;
	scanner->config->char_2_token=FALSE;
	scanner->config->cset_skip_characters="";
	scanner->config->scan_string_sq=TRUE;
	scanner->config->scan_string_dq=TRUE;
	scanner->config->scan_float=FALSE;

	/* Set string to parse and resolve */
	g_scanner_input_text(scanner, inText, strlen(inText));

	/* Resolve '@' identifier */
	value=_xfdashboard_theme_css_resolve_at_identifier_internal(self,
																scanner,
																inScopeScanner,
																inScopeSelectors,
																inScopeSharedValues,
																inRecursionIdentifier);

	/* Destroy scanner */
	g_scanner_destroy(scanner);

	/* Decrement call depth counter again */
	callDepth--;

	/* Return resolved '@' identifier which may be NULL in case of error */
	return(value);
}

/* Parse CSS from stream */
static GTokenType _xfdashboard_theme_css_parse_css_key_value(XfdashboardThemeCSS *self,
																GScanner *inScanner,
																GList *inScopeSelectors,
																GHashTable *inScopeSharedValues,
																gboolean inDoResolveAt,
																gchar **outKey,
																gchar **outValue)
{
	GTokenType		token;
	gboolean		propertyStartsWithDash;
	GScannerConfig	*scannerConfig;
	GScannerConfig	*oldScannerConfig;

	g_return_val_if_fail(XFDASHBOARD_IS_THEME_CSS(self), G_TOKEN_ERROR);
	g_return_val_if_fail(inScanner, G_TOKEN_ERROR);
	g_return_val_if_fail(outKey && *outKey==NULL, G_TOKEN_ERROR);
	g_return_val_if_fail(outValue && *outValue==NULL, G_TOKEN_ERROR);

	/* Parse property name. Property names can start with '-' but it needs an
	 * identifier at least
	 */
	propertyStartsWithDash=FALSE;

	token=g_scanner_get_next_token(inScanner);
	if(token=='-')
	{
		token=g_scanner_get_next_token(inScanner);
		propertyStartsWithDash=TRUE;
	}

	if(token!=G_TOKEN_IDENTIFIER)
	{
		/* Show parser error message */
		g_scanner_unexp_token(inScanner,
								G_TOKEN_IDENTIFIER,
								NULL,
								NULL,
								NULL,
								"Invalid property name",
								TRUE);

		/* Return error result */
		return(G_TOKEN_IDENTIFIER);
	}

	/* Build key */
	if(propertyStartsWithDash) *outKey=g_strconcat("-", inScanner->value.v_identifier, NULL);
		else *outKey=g_strdup(inScanner->value.v_identifier);

	/* Key and value must be seperated by a colon */
	token=g_scanner_get_next_token(inScanner);
	if(token!=':')
	{
		/* Show parser error message */
		g_scanner_unexp_token(inScanner,
								':',
								NULL,
								NULL,
								NULL,
								"Property names and values must be separated by colon",
								TRUE);

		/* Return error result */
		return(':');
	}

	/* Set parser option to parse property value and parse them */
#if GLIB_CHECK_VERSION(2, 67, 4)
	scannerConfig=(GScannerConfig*)g_memdup2(inScanner->config, sizeof(GScannerConfig));
#else
	scannerConfig=(GScannerConfig*)g_memdup(inScanner->config, sizeof(GScannerConfig));
#endif
	scannerConfig->cset_identifier_first=G_CSET_a_2_z "#_-0123456789" G_CSET_A_2_Z G_CSET_LATINS G_CSET_LATINC;
	scannerConfig->cset_identifier_nth=scannerConfig->cset_identifier_first;
	scannerConfig->scan_identifier_1char=1;
	scannerConfig->char_2_token=FALSE;
	scannerConfig->cset_skip_characters="\n";
	scannerConfig->scan_string_sq=TRUE;
	scannerConfig->scan_string_dq=TRUE;

	oldScannerConfig=inScanner->config;
	inScanner->config=scannerConfig;

	while(inScanner->next_token!=G_TOKEN_CHAR ||
			inScanner->next_value.v_char!=';')
	{
		token=g_scanner_get_next_token(inScanner);
		switch(token)
		{
			case G_TOKEN_IDENTIFIER:
				*outValue=_xfdashboard_theme_css_append_string(*outValue, inScanner->value.v_identifier);
				break;

			case G_TOKEN_CHAR:
				*outValue=_xfdashboard_theme_css_append_char(*outValue, inScanner->value.v_char);
				break;

			case G_TOKEN_STRING:
				/* If we should not re-scan the value to resolve it then we need
				 * to enclose the string we get from scanner with single
				 * quotation marks. It must be single quotation marks because
				 * the value is already escaped and they are needed to get
				 * G_TOKEN_STRING tokens from subsequent scanner in further
				 * resolving attempts.
				 */
				if(!inDoResolveAt) *outValue=_xfdashboard_theme_css_append_char(*outValue, '\'');
				*outValue=_xfdashboard_theme_css_append_string(*outValue, inScanner->value.v_string);
				if(!inDoResolveAt) *outValue=_xfdashboard_theme_css_append_char(*outValue, '\'');
				break;

			default:
				/* Restore old parser options */
				inScanner->config=oldScannerConfig;
				g_free(scannerConfig);

				/* Show parser error message */
				g_scanner_unexp_token(inScanner,
										';',
										NULL,
										NULL,
										NULL,
										"Invalid property value",
										TRUE);

				/* Return error result */
				return(';');
		}

		g_scanner_peek_next_token(inScanner);
	}

	/* Property values must end at a semi-colon */
	token=g_scanner_get_next_token(inScanner);
	if(token!=G_TOKEN_CHAR ||
		inScanner->value.v_char!=';')
	{
		/* Restore old parser options */
		inScanner->config=oldScannerConfig;
		g_free(scannerConfig);

		/* Show parser error message */
		g_scanner_unexp_token(inScanner,
								';',
								NULL,
								NULL,
								NULL,
								"Property values must end with semi-colon",
								TRUE);

		/* Return error result */
		return(';');
	}

	/* Resolve '@' identifiers if requested */
	if(inDoResolveAt && *outValue)
	{
		gchar		*resolvedValue;

		/* Resolve value */
		XFDASHBOARD_DEBUG(self, THEME,
							"Resolving css value '%s'",
							*outValue);
		resolvedValue=_xfdashboard_theme_css_resolve_at_identifier_by_string(self,
																				*outValue,
																				inScanner,
																				inScopeSelectors,
																				inScopeSharedValues,
																				NULL);
		XFDASHBOARD_DEBUG(self, THEME,
							"Resolved css value '%s' to '%s'",
							*outValue,
							resolvedValue);

		/* Release old value and set new one */
		g_free(*outValue);
		*outValue=resolvedValue;
	}

	/* Strip leading and trailing whitespace from value */
	if(*outValue) g_strstrip(*outValue);

	/* Restore old parser options */
	inScanner->config=oldScannerConfig;
	g_free(scannerConfig);

	/* If no value (means NULL value) is set when '@' identifiers were resolved
	 * then an error is occurred.
	 */
	if(inDoResolveAt && !*outValue) return(G_TOKEN_ERROR);

	/* Successfully parsed */
	return(G_TOKEN_NONE);
}

static GTokenType _xfdashboard_theme_css_parse_css_styles(XfdashboardThemeCSS *self,
															GScanner *inScanner,
															GList *inScopeSelectors,
															gboolean inDoResolveAt,
															GHashTable *ioStyles,
															GHashTable *ioSharedValues)
{
	GTokenType						token;
	gchar							*key;
	gchar							*value;
	XfdashboardThemeCSSSharedValue	*sharedValue;

	g_return_val_if_fail(XFDASHBOARD_IS_THEME_CSS(self), G_TOKEN_ERROR);
	g_return_val_if_fail(inScanner, G_TOKEN_ERROR);
	g_return_val_if_fail(ioStyles, G_TOKEN_ERROR);
	g_return_val_if_fail(ioSharedValues, G_TOKEN_ERROR);

	/* Check that style begin with left curly bracket */
	token=g_scanner_get_next_token(inScanner);
	if(token!=G_TOKEN_LEFT_CURLY) return(G_TOKEN_LEFT_CURLY);

	/* Parse styles until closing right curly bracket is reached */
	token=g_scanner_peek_next_token(inScanner);
	while(token!=G_TOKEN_RIGHT_CURLY)
	{
		/* Reset key and value variables */
		key=value=NULL;

		/* Parse key and value */
		token=_xfdashboard_theme_css_parse_css_key_value(self,
															inScanner,
															inScopeSelectors,
															ioSharedValues,
															inDoResolveAt,
															&key,
															&value);
		if(token!=G_TOKEN_NONE) return(token);

		/* Determine if a shared value entry is already available in theme or
		 * was loaded in this scope. If no such shared value exists, create a
		 * new one in this scope.
		 */
		sharedValue=_xfdashboard_theme_css_shared_value_get(self, ioSharedValues, value);
		if(!sharedValue)
		{
			/* Create a new shared value entry for value */
			sharedValue=_xfdashboard_theme_css_shared_value_new(value);
			if(!sharedValue)
			{
				/* Show parser error message */
				g_scanner_error(inScanner,
								"Could not create entry for value of key '%s'",
								key);

				/* Return error result */
				return(G_TOKEN_ERROR);
			}

			/* Add new shared value entry for value to this scope */
			g_hash_table_insert(ioSharedValues, sharedValue->value, sharedValue);
		}

		/* Insert key and value into hashtable */
		g_hash_table_insert(ioStyles, key, _xfdashboard_theme_css_shared_value_ref(sharedValue));

		/* Release allocated resources */
		g_free(value);

		/* Get next token */
		token=g_scanner_peek_next_token(inScanner);
	}

	/* If we get here we expect the right curly bracket */
	token=g_scanner_get_next_token(inScanner);
	if(token!=G_TOKEN_RIGHT_CURLY) return(G_TOKEN_RIGHT_CURLY);

	/* Successfully parsed */
	return(G_TOKEN_NONE);
}

static GTokenType _xfdashboard_theme_css_command_import(XfdashboardThemeCSS *self,
														GScanner *inScanner,
														GList **ioSelectors)
{
	XfdashboardThemeCSSPrivate	*priv;
	GTokenType					token;
	GScannerConfig				*scannerConfig;
	GScannerConfig				*oldScannerConfig;
	gchar						*filename;
	GError						*error;
	gint						oldLineOffset;

	g_return_val_if_fail(XFDASHBOARD_IS_THEME_CSS(self), G_TOKEN_ERROR);
	g_return_val_if_fail(inScanner, G_TOKEN_ERROR);
	g_return_val_if_fail(ioSelectors, G_TOKEN_ERROR);

	priv=self->priv;
	filename=NULL;
	error=NULL;

	/* Set parser option to parse property value and parse them */
#if GLIB_CHECK_VERSION(2, 67, 4)
	scannerConfig=(GScannerConfig*)g_memdup2(inScanner->config, sizeof(GScannerConfig));
#else
	scannerConfig=(GScannerConfig*)g_memdup(inScanner->config, sizeof(GScannerConfig));
#endif
	scannerConfig->scan_identifier_1char=1;
	scannerConfig->char_2_token=FALSE;
	scannerConfig->scan_string_sq=TRUE;
	scannerConfig->scan_string_dq=TRUE;

	oldScannerConfig=inScanner->config;
	inScanner->config=scannerConfig;

	/* Syntax is: @import(filename)
	 * Expect '(' as next character in stream.
	 */
	token=g_scanner_get_next_token(inScanner);
	if(token!=G_TOKEN_CHAR ||
		inScanner->value.v_char!='(')
	{
		/* Restore old parser options */
		inScanner->config=oldScannerConfig;
		g_free(scannerConfig);

		/* Show parser error message */
		g_scanner_unexp_token(inScanner,
								G_TOKEN_LEFT_PAREN,
								NULL,
								NULL,
								NULL,
								"Missing '(' after @import keyword.",
								TRUE);
		return(G_TOKEN_LEFT_PAREN);
	}

	/* Expect only identifiers, characters and strings and concetenate them to
	 * a filename. But stop at closing ')' character.
	 */
	token=g_scanner_get_next_token(inScanner);
	while((token==G_TOKEN_CHAR && inScanner->value.v_char!=')') ||
			token==G_TOKEN_IDENTIFIER ||
			token==G_TOKEN_STRING)
	{
		switch(token)
		{
			case G_TOKEN_CHAR:
				filename=_xfdashboard_theme_css_append_char(filename, inScanner->value.v_char);
				break;

			case G_TOKEN_STRING:
				filename=_xfdashboard_theme_css_append_string(filename, inScanner->value.v_string);
				break;

			case G_TOKEN_IDENTIFIER:
				filename=_xfdashboard_theme_css_append_string(filename, inScanner->value.v_identifier);
				break;

			default:
				/* Restore old parser options */
				inScanner->config=oldScannerConfig;
				g_free(scannerConfig);

				/* Release allocated resources */
				if(filename) g_free(filename);

				/* Show parser error message */
				g_scanner_unexp_token(inScanner,
										G_TOKEN_ERROR,
										NULL,
										NULL,
										NULL,
										"Unexpected token in filename to import",
										TRUE);
				return(token);
		}

		token=g_scanner_get_next_token(inScanner);
	}

	if(!filename)
	{
		/* Restore old parser options */
		inScanner->config=oldScannerConfig;
		g_free(scannerConfig);

		/* Show parser error message */
		g_scanner_unexp_token(inScanner,
								G_TOKEN_ERROR,
								NULL,
								NULL,
								NULL,
								"Missing filename to import",
								TRUE);
		return(G_TOKEN_ERROR);
	}

	/* Expect closing ')' as next character in stream */
	if(token!=G_TOKEN_CHAR ||
		inScanner->value.v_char!=')')
	{
		/* Restore old parser options */
		inScanner->config=oldScannerConfig;
		g_free(scannerConfig);

		/* Release allocated resources */
		if(filename) g_free(filename);

		/* Show parser error message */
		g_scanner_unexp_token(inScanner,
								G_TOKEN_RIGHT_PAREN,
								NULL,
								NULL,
								NULL,
								"Missing closing ')' at @import keyword.",
								TRUE);
		return(G_TOKEN_RIGHT_PAREN);
	}

	/* Import and parse CSS file */
	if(!g_path_is_absolute(filename))
	{
		gchar					*tempFilename;
		gchar					*cssPath;
		gboolean				foundFile;

		foundFile=FALSE;

		/* Path to file is relative so check if a file, relative to path of CSS
		 * file currently parsed, exists.
		 */
		if(inScanner->input_fd>0 &&
			inScanner->input_name)
		{
			cssPath=g_path_get_dirname(inScanner->input_name);

			tempFilename=g_build_filename(cssPath, filename, NULL);
			if(g_file_test(tempFilename, G_FILE_TEST_EXISTS))
			{
				XFDASHBOARD_DEBUG(self, THEME,
									"Resolved relative path '%s' to import to '%s' which is relative to current css file '%s'.",
									filename,
									tempFilename,
									inScanner->input_name);

				g_free(filename);
				filename=g_strdup(tempFilename);
				foundFile=TRUE;
			}

			g_free(cssPath);
			g_free(tempFilename);
		}

		/* If current CSS being parsed is not a file or the relative path to
		 * current CSS file to import does not exist, assume it is a relative
		 * path to theme.
		 */
		if(!foundFile)
		{
			tempFilename=g_build_filename(priv->themePath, filename, NULL);

			XFDASHBOARD_DEBUG(self, THEME,
								"Resolved relative path '%s' to import to '%s' which is relative to theme path '%s'.",
								filename,
								tempFilename,
								priv->themePath);

			g_free(filename);
			filename=g_strdup(tempFilename);
			g_free(tempFilename);
		}
	}

	oldLineOffset=priv->offsetLine;
	priv->offsetLine+=g_scanner_cur_line(inScanner);
	if(!xfdashboard_theme_css_add_file(self, filename, GPOINTER_TO_INT(inScanner->user_data), &error))
	{
		gchar					*errorMessage;

		/* Build error message */
		errorMessage=g_strdup_printf("Failed to import CSS file '%s': %s",
										filename,
										error && error->message ? error->message : "Unknown error");

		/* Show parser error message */
		g_scanner_unexp_token(inScanner,
								G_TOKEN_ERROR,
								NULL,
								NULL,
								NULL,
								errorMessage,
								TRUE);

		/* Restore old parser options */
		inScanner->config=oldScannerConfig;
		g_free(scannerConfig);

		/* Release allocated resources */
		if(error) g_error_free(error);
		if(errorMessage) g_free(errorMessage);
		if(filename) g_free(filename);

		/* Correct line offset */
		priv->offsetLine-=oldLineOffset;

		/* Return error result */
		return(G_TOKEN_ERROR);
	}

	XFDASHBOARD_DEBUG(self, THEME,
						"Imported CSS file '%s'",
						filename);

	/* Correct line offset */
	priv->offsetLine-=oldLineOffset;

	/* Restore old parser options */
	inScanner->config=oldScannerConfig;
	g_free(scannerConfig);

	/* Release allocated resources */
	if(error) g_error_free(error);
	if(filename) g_free(filename);

	/* Import was successful so return success value */
	return(G_TOKEN_NONE);
}

static gboolean _xfdashboard_theme_css_parse_css_ruleset_finish(XfdashboardCssSelector *inSelector,
																GScanner *inScanner,
																GTokenType inPeekNextToken,
																gpointer inUserData)
{
	g_return_val_if_fail(XFDASHBOARD_IS_CSS_SELECTOR(inSelector), XFDASHBOARD_CSS_SELECTOR_PARSE_FINISH_BAD_STATE);
	g_return_val_if_fail(inScanner, XFDASHBOARD_CSS_SELECTOR_PARSE_FINISH_BAD_STATE);
	g_return_val_if_fail(XFDASHBOARD_IS_THEME_CSS(inUserData), XFDASHBOARD_CSS_SELECTOR_PARSE_FINISH_BAD_STATE);

	/* Scanner is in good state if current token in stream is a comma or a left
	 * curly bracket.
	 */
	if(inPeekNextToken=='{') return(XFDASHBOARD_CSS_SELECTOR_PARSE_FINISH_OK);

	if(inPeekNextToken==',')
	{
		/* Eat comma from stream to adjust cursor to next token */
		g_scanner_get_next_token(inScanner);

		return(XFDASHBOARD_CSS_SELECTOR_PARSE_FINISH_OK);
	}

	/* If we get here scanner is in bad state now */
	return(XFDASHBOARD_CSS_SELECTOR_PARSE_FINISH_BAD_STATE);
}

static GTokenType _xfdashboard_theme_css_parse_css_ruleset(XfdashboardThemeCSS *self,
															GScanner *inScanner,
															GList **ioSelectors)
{
	XfdashboardThemeCSSPrivate		*priv;
	GTokenType						token;
	XfdashboardThemeCSSSelector		*selector;
	gboolean						hasAtSelector;
	guint							numberSelectors;

	g_return_val_if_fail(XFDASHBOARD_IS_THEME_CSS(self), G_TOKEN_ERROR);
	g_return_val_if_fail(inScanner, G_TOKEN_ERROR);
	g_return_val_if_fail(ioSelectors, G_TOKEN_ERROR);

	priv=self->priv;
	numberSelectors=0;

	/* Parse comma-seperated selectors until a left curly bracket is found */
	selector=NULL;
	hasAtSelector=FALSE;

	token=g_scanner_peek_next_token(inScanner);
	while(token!=G_TOKEN_LEFT_CURLY)
	{
		/* A selector or @-identifier is parsed, so count it */
		numberSelectors++;

		/* Check if a @-identifier was parsed because it can only be one in a
		 * ruleset and @-identifers and selectors cannot be mixed.
		 */
		if(hasAtSelector)
		{
			g_scanner_get_next_token(inScanner);
			g_scanner_unexp_token(inScanner,
									G_TOKEN_LEFT_CURLY,
									NULL,
									NULL,
									NULL,
									"Mixing selectors and '@' identifiers or defining more than one '@' identifier at once is not allowed",
									TRUE);
			return(G_TOKEN_LEFT_CURLY);
		}

		switch((guint)token)
		{
			case G_TOKEN_IDENTIFIER:
			case '*':
			case '#':
			case '.':
			case ':':
			case ',':
				/* A selector must have been defined before other one can follow
				 * in comma-separated syntax.
				 */
				if(token==',' && g_list_length(*ioSelectors)==0)
				{
					g_scanner_unexp_token(inScanner,
											G_TOKEN_IDENTIFIER,
											NULL,
											NULL,
											NULL,
											"A selector must have been defined before other one can follow comma-separated",
											TRUE);
					return(token);
				}

				/* Create new selector and add to list of read-in selectors */
				selector=_xfdashboard_theme_css_selector_new(inScanner->input_name);
				*ioSelectors=g_list_prepend(*ioSelectors, selector);

				/* Parse selector */
				selector->selector=xfdashboard_css_selector_new_from_scanner_with_priority(inScanner,
																							GPOINTER_TO_INT(inScanner->user_data),
																							(XfdashboardCssSelectorParseFinishCallback)_xfdashboard_theme_css_parse_css_ruleset_finish,
																							self);
				if(!selector->selector) return(G_TOKEN_ERROR);

				xfdashboard_css_selector_adjust_to_offset(selector->selector, priv->offsetLine, 0);

				/* If we get here selector could be parse so set type */
				selector->type=XFDASHBOARD_THEME_CSS_SELECTOR_TYPE_SELECTOR;
				break;

			case '@':
				g_scanner_get_next_token(inScanner);

				/* An identifier must follow the character '@' */
				token=g_scanner_get_next_token(inScanner);
				if(token!=G_TOKEN_IDENTIFIER)
				{
					g_scanner_unexp_token(inScanner,
											G_TOKEN_IDENTIFIER,
											NULL,
											NULL,
											NULL,
											"An identifier must follow '@'",
											TRUE);
					return(token);
				}

				/* Check if a @-identifier is the first "selector" parsed,
				 * because selectors and @-identifers cannot be mixed.
				 */
				if(numberSelectors>1)
				{
					g_scanner_get_next_token(inScanner);
					g_scanner_unexp_token(inScanner,
											G_TOKEN_LEFT_CURLY,
											NULL,
											NULL,
											NULL,
											"Mixing selectors and '@' identifiers in a ruleset is not allowed",
											TRUE);
					return(G_TOKEN_LEFT_CURLY);
				}

				/* Handle '@constants'-identifier */
				if(g_strcmp0(inScanner->value.v_identifier, "constants")==0)
				{
					/* Create selector for constant @-identifier */
					selector=_xfdashboard_theme_css_selector_new(inScanner->input_name);
					selector->type=XFDASHBOARD_THEME_CSS_SELECTOR_TYPE_CONSTANT;

					/* Add it to list of read-in selectors */
					*ioSelectors=g_list_prepend(*ioSelectors, selector);

					/* Set flag that an '@'-selector was parsed */
					hasAtSelector=TRUE;
				}
					/* Handle '@import'-identifier */
					else if(g_strcmp0(inScanner->value.v_identifier, "import")==0)
					{
						token=_xfdashboard_theme_css_command_import(self,
																	inScanner,
																	ioSelectors);
						if(token!=G_TOKEN_NONE) return(token);
					}
					/* If we get here the '@'-identifier is unknown and could
					 * not be handled, skip it.
					 */
					else
					{
						gchar		*message;

						/* Build warning message */
						message=g_strdup_printf("Skipping block of unknown identifier '@%s'",
												inScanner->value.v_identifier);

						/* Set warning */
						g_scanner_unexp_token(inScanner,
												G_TOKEN_IDENTIFIER,
												"'@' identifier",
												NULL,
												NULL,
												message,
												FALSE);

						/* Release allocated resources */
						g_free(message);

						/* As this is just a warning return G_TOKEN_NONE to
						 * continue parsing CSS. Otherwise parses would stop
						 * with error.
						 */
						return(G_TOKEN_NONE);
					}

				break;

			case G_TOKEN_EOF:
				/* If any selector was parsed then a css block must follow.
				 * Reaching end of file now is an error ...
				 */
				if(g_list_length(*ioSelectors)!=0 || selector)
				{
					g_scanner_get_next_token(inScanner);
					g_scanner_unexp_token(inScanner,
											G_TOKEN_ERROR,
											NULL,
											NULL,
											NULL,
											"Unhandled selector",
											TRUE);
					return(G_TOKEN_LEFT_CURLY);
				}

				/* ... otherwise it is ok so return G_TOKEN_EOF for success
				 * result and to stop further parses.
				 */
				return(G_TOKEN_EOF);

			default:
				g_scanner_get_next_token(inScanner);
				g_scanner_unexp_token(inScanner,
										G_TOKEN_ERROR,
										NULL,
										NULL,
										NULL,
										"Unhandled selector",
										TRUE);
				return(G_TOKEN_LEFT_CURLY);
		}

		/* Continue parsing with next token */
		token=g_scanner_peek_next_token(inScanner);
	}

	/* Successfully parsed */
	return(G_TOKEN_NONE);
}

static GTokenType _xfdashboard_theme_css_parse_css_block(XfdashboardThemeCSS *self,
															GScanner *inScanner,
															GList **ioSelectors,
															GList **ioStyles,
															GHashTable *ioSharedValues)
{
	GTokenType						token;
	GList							*selectors;
	GList							*iter;
	GHashTable						*styles;
	XfdashboardThemeCSSSelector		*selector;
	gboolean						doResolveAt;

	g_return_val_if_fail(XFDASHBOARD_IS_THEME_CSS(self), G_TOKEN_ERROR);
	g_return_val_if_fail(inScanner, G_TOKEN_ERROR);
	g_return_val_if_fail(ioSelectors, G_TOKEN_ERROR);
	g_return_val_if_fail(ioStyles, G_TOKEN_ERROR);
	g_return_val_if_fail(ioSharedValues, G_TOKEN_ERROR);

	selectors=NULL;
	styles=NULL;

	/* CSS blocks begin with rulesets (list of selectors) - parse them */
	token=_xfdashboard_theme_css_parse_css_ruleset(self, inScanner, &selectors);
	if(token!=G_TOKEN_NONE)
	{
		/* Release allocated resources */
		g_list_free_full(selectors, (GDestroyNotify)_xfdashboard_theme_css_selector_free);

		/* Return token as error */
		return(token);
	}

	/* Determine if we should resolve '@' identifiers or to copy property value
	 * only because a '@' selector is parsed.
	 */
	doResolveAt=TRUE;
	for(iter=selectors; iter; iter=g_list_next(iter))
	{
		selector=(XfdashboardThemeCSSSelector*)iter->data;
		if(selector->type==XFDASHBOARD_THEME_CSS_SELECTOR_TYPE_CONSTANT)
		{
			g_assert(g_list_length(selectors)==1);
			doResolveAt=FALSE;
			break;
		}
	}

	/* Create a hash table for the properties */
	styles=g_hash_table_new_full(g_str_hash,
									g_str_equal,
									g_free,
									(GDestroyNotify)_xfdashboard_theme_css_shared_value_unref);

	token=_xfdashboard_theme_css_parse_css_styles(self,
													inScanner,
													*ioSelectors,
													doResolveAt,
													styles,
													ioSharedValues);
	if(token!=G_TOKEN_NONE)
	{
		/* Release allocated resources */
		g_list_free_full(selectors, (GDestroyNotify)_xfdashboard_theme_css_selector_free);
		g_hash_table_unref(styles);

		/* Return token as error */
		return(token);
	}

	/* Assign all the selectors to this style */
	for(iter=selectors; iter; iter=g_list_next(iter))
	{
		selector=(XfdashboardThemeCSSSelector*)iter->data;
		selector->style=g_hash_table_ref(styles);
	}

	/* Store selectors and styles. Shared values are already stored in
	 * hashtable.
	 */
	*ioSelectors=g_list_concat(*ioSelectors, selectors);
	*ioStyles=g_list_append(*ioStyles, styles);

	return(token);
}

static gboolean _xfdashboard_theme_css_parse_css(XfdashboardThemeCSS *self,
													GInputStream *inStream,
													const gchar *inName,
													gint inPriority,
													GList **outSelectors,
													GList **outStyles,
													GList **outSharedValues,
													GError **outError)
{
	XfdashboardThemeCSSPrivate		*priv;
	GScanner						*scanner;
	GTokenType						token;
	gboolean						success;
	GList							*selectors;
	GList							*styles;
	GHashTable						*sharedValues;

	g_return_val_if_fail(XFDASHBOARD_IS_THEME_CSS(self), FALSE);
	g_return_val_if_fail(G_IS_INPUT_STREAM(inStream), FALSE);
	g_return_val_if_fail(outError==NULL || *outError==NULL, FALSE);
	g_return_val_if_fail(outSelectors && *outSelectors==NULL, FALSE);
	g_return_val_if_fail(outStyles && *outStyles==NULL, FALSE);
	g_return_val_if_fail(outSharedValues && *outSharedValues==NULL, FALSE);

	priv=self->priv;
	success=TRUE;
	selectors=NULL;
	styles=NULL;
	sharedValues=NULL;

	/* Create hashtable for shared values of this css source */
	sharedValues=g_hash_table_new_full(g_str_hash,
										g_str_equal,
										NULL,
										(GDestroyNotify)_xfdashboard_theme_css_shared_value_unref);

	/* Create scanner object with default settings */
	scanner=g_scanner_new(NULL);
	scanner->input_name=inName;
	scanner->user_data=GINT_TO_POINTER(inPriority);

	/* Set up scanner config
	 * - Identifiers are allowed to contain '-' (minus sign) as non-first
	 *   characters
	 * - Disallow scanning float values as we need '.' for identifiers
	 * - Set up single comment line not to include '#' as this character is need
	 *   for identifiers
	 * - Disable parsing HEX values
	 * - Identifiers cannot be single quoted
	 * - Identifiers cannot be double quoted
	 */
	scanner->config->cset_identifier_nth=G_CSET_a_2_z "-_0123456789" G_CSET_A_2_Z G_CSET_LATINS G_CSET_LATINC;
	scanner->config->scan_float=FALSE;
	scanner->config->cpair_comment_single="\1\n";
	scanner->config->scan_hex=FALSE;
	scanner->config->scan_string_sq=FALSE;
	scanner->config->scan_string_dq=FALSE;

	/* Set input stream */
	if(G_IS_FILE_DESCRIPTOR_BASED(inStream))
	{
		g_scanner_input_file(scanner,
								g_file_descriptor_based_get_fd(G_FILE_DESCRIPTOR_BASED(inStream)));
	}
		else
		{
			/* Set error message */
			_xfdashboard_theme_css_set_error(self,
												outError,
												XFDASHBOARD_THEME_CSS_ERROR_UNSUPPORTED_STREAM,
												"The input stream of type %s is not supported",
												G_OBJECT_TYPE_NAME(inStream));

			/* Destroy scanner */
			g_scanner_destroy(scanner);

			/* Release allocated resources */
			if(sharedValues) g_hash_table_destroy(sharedValues);

			/* Return failure result */
			return(FALSE);
		}

	/* Parse input stream */
	token=g_scanner_peek_next_token(scanner);
	while(token!=G_TOKEN_EOF)
	{
		token=_xfdashboard_theme_css_parse_css_block(self, scanner, &selectors, &styles, sharedValues);
		if(token!=G_TOKEN_NONE) break;

		/* Get next token of input stream */
		token=g_scanner_peek_next_token(scanner);
	}

	/* Check that we reached end of stream when we stopped parsing */
	if(token!=G_TOKEN_EOF)
	{
		/* It is not the end of stream so print parser error message and set
		 * error message.
		 */
		g_scanner_unexp_token(scanner,
								G_TOKEN_EOF,
								NULL,
								NULL,
								NULL,
								"Parser did not reach end of stream",
								TRUE);

		_xfdashboard_theme_css_set_error(self,
											outError,
											XFDASHBOARD_THEME_CSS_ERROR_PARSER_ERROR,
											"Parser did not reach end of stream");

		success=FALSE;

		/* Free selectors, styles and shared values */
		g_list_free_full(selectors, (GDestroyNotify)_xfdashboard_theme_css_selector_free);
		selectors=NULL;

		g_list_free_full(styles, (GDestroyNotify)g_hash_table_unref);
		styles=NULL;

		g_hash_table_destroy(sharedValues);
		sharedValues=NULL;
	}

	/* Add lines parsed in scanner to line offset */
	priv->offsetLine+=g_scanner_cur_line(scanner)+1;

	/* Return selectors and styles */
	if(outSelectors) *outSelectors=selectors;
	if(outStyles) *outStyles=styles;
	if(outSharedValues) *outSharedValues=g_list_append(*outSharedValues, sharedValues);

	/* Destroy scanner */
	g_scanner_destroy(scanner);

	/* Return success result */
	return(success);
}

/* Callback for sorting selector matches by score */
static gint _xfdashboard_theme_css_sort_by_score(XfdashboardThemeCSSSelectorMatch *inLeft,
													XfdashboardThemeCSSSelectorMatch *inRight)
{
	gint							priority;
	guint							line;
	guint							position;
	gint							score;
	XfdashboardCssSelectorRule		*leftRule;
	XfdashboardCssSelectorRule		*rightRule;

	g_assert(inLeft);
	g_assert(inRight);

	score=inLeft->score-inRight->score;
	if(score!=0) return(score);

	/* Get CSS selector rule to compare them */
	g_assert(inLeft->selector && inLeft->selector->selector);
	g_assert(inRight->selector && inRight->selector->selector);

	leftRule=xfdashboard_css_selector_get_rule(inLeft->selector->selector);
	rightRule=xfdashboard_css_selector_get_rule(inRight->selector->selector);

	/* Compare CSS selector rules */
	priority=xfdashboard_css_selector_rule_get_priority(leftRule);
	priority-=xfdashboard_css_selector_rule_get_priority(rightRule);
	if(priority!=0) return(priority);

	line=xfdashboard_css_selector_rule_get_line(leftRule);
	line-=xfdashboard_css_selector_rule_get_line(rightRule);
	if(line!=0) return(line);

	position=xfdashboard_css_selector_rule_get_position(leftRule);
	position-=xfdashboard_css_selector_rule_get_position(rightRule);
	if(position!=0) return(position);

	return(0);
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_theme_css_dispose(GObject *inObject)
{
	XfdashboardThemeCSS				*self=XFDASHBOARD_THEME_CSS(inObject);
	XfdashboardThemeCSSPrivate		*priv=self->priv;

	/* Release allocated resources */
	if(priv->themePath)
	{
		g_free(priv->themePath);
		priv->themePath=NULL;
	}

	if(priv->selectors)
	{
		g_list_free_full(priv->selectors, (GDestroyNotify)_xfdashboard_theme_css_selector_free);
		priv->selectors=NULL;
	}

	if(priv->styles)
	{
		g_list_free_full(priv->styles, (GDestroyNotify)g_hash_table_unref);
		priv->styles=NULL;
	}

	if(priv->sharedValues)
	{
		g_list_free_full(priv->sharedValues, (GDestroyNotify)g_hash_table_unref);
		priv->sharedValues=NULL;
	}

	if(priv->names)
	{
		g_slist_free_full(priv->names, (GDestroyNotify)g_free);
		priv->names=NULL;
	}

	if(priv->registeredFunctions)
	{
		g_hash_table_unref(priv->registeredFunctions);
		priv->registeredFunctions=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_theme_css_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_theme_css_set_property(GObject *inObject,
												guint inPropID,
												const GValue *inValue,
												GParamSpec *inSpec)
{
	XfdashboardThemeCSS			*self=XFDASHBOARD_THEME_CSS(inObject);
	XfdashboardThemeCSSPrivate	*priv=self->priv;

	switch(inPropID)
	{
		case PROP_THEME_PATH:
			if(priv->themePath)
			{
				g_free(priv->themePath);
				priv->themePath=NULL;
			}

			priv->themePath=g_value_dup_string(inValue);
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
void xfdashboard_theme_css_class_init(XfdashboardThemeCSSClass *klass)
{
	GObjectClass		*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	gobjectClass->dispose=_xfdashboard_theme_css_dispose;
	gobjectClass->set_property=_xfdashboard_theme_css_set_property;

	/* Define properties */
	/**
	 * XfdashboardThemeCSS:theme-path:
	 *
	 * The path where this theme was found and loaded from.
	 */
	XfdashboardThemeCSSProperties[PROP_THEME_PATH]=
		g_param_spec_string("theme-path",
							"Theme path",
							"Path of theme loading from",
							NULL,
							G_PARAM_WRITABLE | G_PARAM_STATIC_STRINGS | G_PARAM_CONSTRUCT_ONLY);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardThemeCSSProperties);
}

/* Object initialization
 * Create private structure and set up default values
 */
void xfdashboard_theme_css_init(XfdashboardThemeCSS *self)
{
	XfdashboardThemeCSSPrivate		*priv;

	priv=self->priv=xfdashboard_theme_css_get_instance_private(self);

	/* Set default values */
	priv->themePath=NULL;
	priv->selectors=NULL;
	priv->styles=NULL;
	priv->sharedValues=NULL;
	priv->names=NULL;
	priv->registeredFunctions=NULL;
	priv->offsetLine=0;

	/* Register CSS functions */
#define REGISTER_CSS_FUNC(name, callback) \
	_xfdashboard_theme_css_register_function(self, \
												name, \
												XFDASHBOARD_THEME_CSS_FUNCTION_CALLBACK(callback));

	REGISTER_CSS_FUNC("rgb", _xfdashboard_theme_css_function_rgb_rgba);
	REGISTER_CSS_FUNC("rgba", _xfdashboard_theme_css_function_rgb_rgba);
	REGISTER_CSS_FUNC("mix", _xfdashboard_theme_css_function_mix);
	REGISTER_CSS_FUNC("lighter", _xfdashboard_theme_css_function_lighter_darker);
	REGISTER_CSS_FUNC("darker", _xfdashboard_theme_css_function_lighter_darker);
	REGISTER_CSS_FUNC("shade", _xfdashboard_theme_css_function_shade);
	REGISTER_CSS_FUNC("alpha", _xfdashboard_theme_css_function_alpha);
	REGISTER_CSS_FUNC("try_icons", _xfdashboard_theme_css_function_try_icons)

#undef REGISTER_CSS_FUNC
}


/* IMPLEMENTATION: Errors */

G_DEFINE_QUARK(xfdashboard-theme-css-error-quark, xfdashboard_theme_css_error);


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_theme_css_new:
 * @inThemePath: The base path of theme
 *
 * Creates a new #XfdashboardThemeCSS object with base path as provided at
 * @inThemePath. The base path is used to resolve relative paths at CSS
 * functions, e.g. \@try_icons.
 *
 * It is neccessary to call xfdashboard_theme_css_add_file() for each CSS
 * file to load before any style can be applied to actors.
 *
 * Returns: (transfer full): An initialized and empty #XfdashboardThemeCSS
 */
XfdashboardThemeCSS* xfdashboard_theme_css_new(const gchar *inThemePath)
{
	return(XFDASHBOARD_THEME_CSS(g_object_new(XFDASHBOARD_TYPE_THEME_CSS,
												"theme-path", inThemePath,
												NULL)));
}

/**
 * xfdashboard_theme_css_add_file:
 * @self: A #XfdashboardThemeCSS
 * @inPath: The path to CSS file to load
 * @inPriority: The priority of the entries at this CSS file
 * @outError: A return location for a #GError or %NULL
 *
 * Loads the CSS file at @inPath into theme CSS object at @self with given
 * priority at @inPriority.
 *
 * If loading CSS resource fails, the error message will be placed inside error
 * at @outError (if not %NULL).
 *
 * Returns: %TRUE if CSS file could be loaded or %FALSE if not and error
 *   is stored at @outError.
 */
gboolean xfdashboard_theme_css_add_file(XfdashboardThemeCSS *self,
											const gchar *inPath,
											gint inPriority,
											GError **outError)
{
	XfdashboardThemeCSSPrivate		*priv;
	GFile							*file;
	GFileInputStream				*stream;
	GError							*error;
	GList							*selectors;
	GList							*styles;
	GList							*sharedValues;

	g_return_val_if_fail(XFDASHBOARD_IS_THEME_CSS(self), FALSE);
	g_return_val_if_fail(inPath!=NULL && *inPath!=0, FALSE);
	g_return_val_if_fail(outError==NULL || *outError==NULL, FALSE);

	priv=self->priv;
	selectors=NULL;
	styles=NULL;
	sharedValues=NULL;

	/* Load and parse CSS file */
	file=g_file_new_for_path(inPath);
	if(!file)
	{
		/* Set error message */
		_xfdashboard_theme_css_set_error(self,
											outError,
											XFDASHBOARD_THEME_CSS_ERROR_UNSUPPORTED_STREAM,
											"Could not get file for path '%s'",
											inPath);

		/* Return with error status */
		return(FALSE);
	}

	error=NULL;
	stream=g_file_read(file, NULL, &error);
	if(error)
	{
		g_propagate_error(outError, error);

		/* Release allocated resources */
		g_object_unref(file);

		return(FALSE);
	}

	_xfdashboard_theme_css_parse_css(self,
										G_INPUT_STREAM(stream),
										inPath,
										inPriority,
										&selectors,
										&styles,
										&sharedValues,
										&error);
	if(error)
	{
		g_propagate_error(outError, error);

		/* Release allocated resources */
		g_object_unref(file);

		return(FALSE);
	}

	/* If we get here adding, loading and parsing CSS file was successful so add
	 * filename to list of loaded sources, add selectors and styles to list of
	 * selectors and styles in this theme and return TRUE.
	 */
	priv->names=g_slist_prepend(priv->names, strdup(inPath));

	if(selectors)
	{
		priv->selectors=g_list_concat(priv->selectors, selectors);
		XFDASHBOARD_DEBUG(self, THEME,
							"Successfully parsed '%s' and added %d selectors - total %d selectors",
							inPath,
							g_list_length(selectors),
							g_list_length(priv->selectors));
	}

	if(styles)
	{
		priv->styles=g_list_concat(priv->styles, styles);
		XFDASHBOARD_DEBUG(self, THEME,
							"Successfully parsed '%s' and added %d styles - total %d styles",
							inPath,
							g_list_length(styles),
							g_list_length(priv->styles));
	}

	if(sharedValues)
	{
		priv->sharedValues=g_list_concat(priv->sharedValues, sharedValues);
		XFDASHBOARD_DEBUG(self, THEME,
							"Successfully parsed '%s' and added %d styles - total %d styles",
							inPath,
							g_list_length(styles),
							g_list_length(priv->styles));
	}

	/* Release allocated resources */
	g_object_unref(file);

	return(TRUE);
}

/***
 * xfdashboard_theme_css_get_properties:
 * @self: A #XfdashboardThemeCSS
 * @inStylable: The actor to find matching CSS styles for
 *
 * Collects all properties and their values of all matching selectors for the
 * actor @inStylable from all loaded CSS files at @self. The actor to find the
 * styles for must implement the #XfdashboardStylable interface.
 *
 * This function will lookup all matching selectors for the actor and collect
 * the properties and value. If multiple properties with same property will be
 * found, the best match (best matching selector, priority etc.) will be kept.
 * The resulting properties will stored in a hash-table. The key of hash-table
 * will contain the property name as string and the value of hash-table is of
 * type #XfdashboardThemeCSSValue.
 *
 * The caller is responsible to free the returned hash.table with
 * g_hash_table_destroy().
 *
 * Returns: (nullable) (transfer full): A #GHashtable with all matching
 *   properties and their values or %NULL in case of errors. The returned
 *   hash-table must be destroyed with g_hash_table_destroy() after use.
 */
GHashTable* xfdashboard_theme_css_get_properties(XfdashboardThemeCSS *self,
													XfdashboardStylable *inStylable)
{
	XfdashboardThemeCSSPrivate			*priv;
	GList								*entry, *matches;
	XfdashboardThemeCSSSelectorMatch	*match;
	GHashTable							*result;
#ifdef DEBUG
	GTimer								*timer=NULL;
	const gchar							*styleID;
	const gchar							*styleClasses;
	const gchar							*stylePseudoClasses;
	const gchar							*styleTypeName;
	gchar								*styleSelector;
#endif

	g_return_val_if_fail(XFDASHBOARD_IS_THEME_CSS(self), NULL);
	g_return_val_if_fail(XFDASHBOARD_IS_STYLABLE(inStylable), NULL);

	priv=self->priv;
	matches=NULL;
	match=NULL;

#ifdef DEBUG
	styleID=xfdashboard_stylable_get_name(inStylable);
	styleClasses=xfdashboard_stylable_get_classes(inStylable);
	stylePseudoClasses=xfdashboard_stylable_get_pseudo_classes(inStylable);
	styleTypeName=G_OBJECT_TYPE_NAME(inStylable);
	styleSelector=g_strdup_printf("%s%s%s%s%s%s%s",
									(styleTypeName) ? styleTypeName : "",
									(styleClasses) ? "." : "",
									(styleClasses) ? styleClasses : "",
									(styleID) ? "#" : "",
									(styleID) ? styleID : "",
									(stylePseudoClasses) ? ":" : "",
									(stylePseudoClasses) ? stylePseudoClasses : "");
	XFDASHBOARD_DEBUG(self, STYLE,
						"Looking up matches for %s ",
						styleSelector);

	timer=g_timer_new();
#endif

	/* Find and collect matching selectors */
	for(entry=priv->selectors; entry; entry=g_list_next(entry))
	{
		gint							score;
		XfdashboardThemeCSSSelector		*selector;

		selector=(XfdashboardThemeCSSSelector*)entry->data;
		if(selector->type==XFDASHBOARD_THEME_CSS_SELECTOR_TYPE_SELECTOR)
		{
			score=xfdashboard_css_selector_score(selector->selector, inStylable);
			if(score>=0)
			{
				match=g_slice_new(XfdashboardThemeCSSSelectorMatch);
				match->selector=entry->data;
				match->score=score;
				matches=g_list_prepend(matches, match);
			}
		}
	}

	/* Sort matching selectors by their score */
	matches=g_list_sort(matches,
						(GCompareFunc)_xfdashboard_theme_css_sort_by_score);

	/* Get properties from matching selectors' styles */
	result=g_hash_table_new_full(g_str_hash,
									g_str_equal,
									NULL,
									(GDestroyNotify)_xfdashboard_theme_css_value_free);
	for(entry=matches; entry; entry=g_list_next(entry))
	{
		XfdashboardThemeCSSTableCopyData	copyData;
		XfdashboardCssSelectorRule			*rule;

		/* Get selector */
		match=(XfdashboardThemeCSSSelectorMatch*)entry->data;

		/* Get CSS selector rule */
		rule=xfdashboard_css_selector_get_rule(match->selector->selector);

		/* Copy selector properties to result set */
		copyData.source=g_strdup_printf("%s:%u",
											xfdashboard_css_selector_rule_get_source(rule),
											xfdashboard_css_selector_rule_get_line(rule));
		copyData.hashtable=result;

		g_hash_table_foreach(match->selector->style,
								(GHFunc)_xfdashboard_theme_css_copy_table,
								&copyData);

		g_free(copyData.source);
	}

	g_list_free_full(matches, (GDestroyNotify)_xfdashboard_themes_css_selector_match_free);

#ifdef DEBUG
	XFDASHBOARD_DEBUG(self, STYLE,
						"Found %u properties for %s in %f seconds" ,
						g_hash_table_size(result),
						styleSelector,
						g_timer_elapsed(timer, NULL));
	g_timer_destroy(timer);
	g_free(styleSelector);
#endif

	/* Return found properties */
	return(result);
}

/**
 * xfdashboard_theme_css_value_get_value:
 * @self: A #XfdashboardThemeCSSValue
 *
 * Returns the string value as read from CSS file or calculated from CSS value
 * at @self.
 *
 * Returns: (transfer none): The CSS value
 */
const gchar* xfdashboard_theme_css_value_get_value(XfdashboardThemeCSSValue *self)
{
	g_return_val_if_fail(self, NULL);
	g_return_val_if_fail(self->sharedValue, NULL);

	return(self->sharedValue->value);
}

/**
 * xfdashboard_theme_css_value_get_source:
 * @self: A #XfdashboardThemeCSSValue
 *
 * Returns the source where CSS string value of @self was read in or calculated
 * from CSS file.
 *
 * Returns: (transfer none): The source of CSS value
 */
const gchar* xfdashboard_theme_css_value_get_source(XfdashboardThemeCSSValue *self)
{
	g_return_val_if_fail(self, NULL);

	return(self->source);
}

/**
 * xfdashboard_theme_css_value_transform:
 * @self: A #XfdashboardThemeCSSValue
 * @inType: The #GType to convert CSS value to
 * @outError: A return location for a #GError or %NULL
 *
 * Returns the converted value of CSS value at @self to the requested type at
 * @inType. If the CSS value was already converted once to the requested type,
 * the value from cache is returned, otherwise the value will be converted and
 * the resulting value stored in cache for later use.
 *
 * If conversion fails, the error message will be placed inside error at
 * @outError (if not %NULL).
 *
 * Returns: (nullable) (transfer none): The converted value of CSS value or
 *   %NULL if value could not be converted and error is stored at @outError.
 */
GValue* xfdashboard_theme_css_value_transform(XfdashboardThemeCSSValue *self,
												GType inType,
												GError **outError)
{
	XfdashboardThemeCSSSharedValue	*sharedValue;
	GValue							sourceValue=G_VALUE_INIT;
	GValue							*destValue;
	GSList							*iter;

	g_return_val_if_fail(self, NULL);
	g_return_val_if_fail(self->sharedValue, NULL);
	g_return_val_if_fail(self->sharedValue->value, NULL);
	g_return_val_if_fail(outError==NULL || *outError==NULL, FALSE);

	sharedValue=self->sharedValue;

	/* Lookup list of already transformed values of CSS value if it has a match
	 * for requested type and return the transformed value from list if found.
	 */
	for(iter=sharedValue->transformedValues; iter; iter=g_slist_next(iter))
	{
		/* Get currently iterated already transformed value of CSS value */
		destValue=(GValue*)iter->data;
		if(!destValue) continue;

		/* Check if type of currently iterated already transformed value matches
		 * the requested type.
		 */
		if(G_VALUE_TYPE(destValue)==inType)
		{
			/* Return found pre-transformed value */
			return(destValue);
		}
	}

	/* Set up source GValue to transform from string to requested value type as
	 * we did not find any previous transformation of this value for the
	 * requested type. So try it now and store the transformed value for re-use.
	 */
	g_value_init(&sourceValue, G_TYPE_STRING);
	g_value_set_string(&sourceValue, sharedValue->value);

	destValue=g_slice_new0(GValue);
	if(!destValue)
	{
		/* Set error message */
		_xfdashboard_theme_css_set_error(NULL,
											outError,
											XFDASHBOARD_THEME_CSS_ERROR_CONVERSION_ERROR,
											"Cannot allocate memory for conversion");

		/* Return NULL to indicate failure */
		return(NULL);
	}

	g_value_init(destValue, inType);
	if(!g_value_transform(&sourceValue, destValue))
	{
		/* Set error message */
		_xfdashboard_theme_css_set_error(NULL,
											outError,
											XFDASHBOARD_THEME_CSS_ERROR_CONVERSION_ERROR,
											"Cannot convert value");

		/* Transformation failed, so release allocated resources */
		g_value_unset(&sourceValue);
		g_slice_free(GValue, destValue);

		/* Return NULL to indicate failure */
		return(NULL);
	}

	/* Transformation succeeded, so store transformed value in list of already
	 * transformed values of CSS value.
	 */
	sharedValue->transformedValues=g_slist_prepend(sharedValue->transformedValues, destValue);

	/* Release allocated resources */
	g_value_unset(&sourceValue);

	/* Return transformed value */
	return(destValue);
}
