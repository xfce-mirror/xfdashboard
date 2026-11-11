/*
 * search-terms: A special purpose boxed type to handle search terms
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
 * SECTION:search-terms
 * @short_description: Handles search terms for search actions
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardSearchTerms is a boxed type that represents the terms for use in
 * a search request.
 *
 * It is mostly a result of splitting a text to tokens or keywords, so called
 * term, with xfdashboard_search_terms_new().
 *
 * The string representation of the terms can be obtained with
 * xfdashboard_search_terms_to_string(). 
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/search-terms.h>

#include <glib/gi18n-lib.h>
#include <math.h>

#include <libxfdashboard/utils.h>


/* Forward declarions */
static void _xfdashboard_search_terms_transform_from_string(const GValue *inSourceValue, GValue *ioDestValue);
static void _xfdashboard_search_terms_transform_to_string(const GValue *inSourceValue, GValue *ioDestValue);


/* Define this boxed type in GObject system */
struct _XfdashboardSearchTerms
{
	gint							refCount;
	GPtrArray						*terms;
};

G_DEFINE_BOXED_TYPE_WITH_CODE(XfdashboardSearchTerms,
								xfdashboard_search_terms,
								xfdashboard_search_terms_ref,
								xfdashboard_search_terms_unref,
								{
									/* Register GValue transformation functions not provided by Glib */
									g_value_register_transform_func(G_TYPE_STRING, g_define_type_id, _xfdashboard_search_terms_transform_from_string);
									g_value_register_transform_func(g_define_type_id, G_TYPE_STRING, _xfdashboard_search_terms_transform_to_string);
								} );


/* IMPLEMENTATION: Private variables and methods */

/* Transform string value to XfdashboardSearchTerms value */
static void _xfdashboard_search_terms_transform_from_string(const GValue *inSourceValue, GValue *ioDestValue)
{
	const gchar						*text;
	XfdashboardSearchTerms			*searchTerms;

	g_return_if_fail(G_VALUE_HOLDS_STRING(inSourceValue));
	g_return_if_fail(XFDASHBOARD_VALUE_HOLDS_SEARCH_TERMS(ioDestValue));

	searchTerms=NULL;

	/* If value contains a string, then parse it and create image info from it */
	text=g_value_get_string(inSourceValue);
	if(text) searchTerms=xfdashboard_search_terms_new(text);

	/* Set tranformed value */
	g_value_set_boxed(ioDestValue, searchTerms);

	/* Release allocated resources */
	if(searchTerms) xfdashboard_search_terms_unref(searchTerms);
}

/* Transform XfdashboardSearchTerms value to string value */
static void _xfdashboard_search_terms_transform_to_string(const GValue *inSourceValue, GValue *ioDestValue)
{
	XfdashboardSearchTerms		*searchTerms;
	gchar						*text;

	g_return_if_fail(XFDASHBOARD_VALUE_HOLDS_SEARCH_TERMS(inSourceValue));
	g_return_if_fail(G_VALUE_HOLDS_STRING(ioDestValue));

	text=NULL;

	/* Get image info from boxed type */
	searchTerms=g_value_get_boxed(inSourceValue);

	/* Get text representation for image info */
	if(searchTerms) text=xfdashboard_search_terms_to_string(searchTerms);

	/* Set text representation at destination */
	g_value_set_string(ioDestValue, text);

	/* Release allocated resources */
	if(text) g_free(text);
}

/* Parse search text and splits it into terms */
static gboolean _xfdashboard_search_terms_split(const gchar *inSearchText,
												GPtrArray *outTerms)
{
	const gchar			*iter;
	const gchar			*nextIter;
	gboolean			inQuote;
	gboolean			inEscape;
	gunichar			quoteChar;
	gunichar			c;
	GString				*stringToken;
	gchar				*term;

	g_return_val_if_fail(inSearchText, FALSE);
	g_return_val_if_fail(outTerms && outTerms->len==0, FALSE);

	/* Split search text at whitspaces into terms and append each term to array.
	 * The term may be quoted or contain escaped characters, so we have to check
	 * for them too.
	 */
	iter=inSearchText;
	inQuote=FALSE;
	quoteChar=0;
	inEscape=FALSE;
	stringToken=g_string_new(NULL);
	while(*iter)
	{
		/* Get currently iterated UTF-8 character */
		c=g_utf8_get_char_validated(iter, -1);

		/* If the escape flag not set, check character for quote characters,
		 * spaces etc., otherwise skip this character and unset escape flag.
		 */
		if(!inEscape)
		{
			/* Check if currently iterated character is an ending quote, i.e.
			 * the character matches the beginning quote character, or is it a
			 * beginning quote character or it is an escaped character (if not
			 * single quoted) or it is anything else which has to be appended
			 * to the currently built term.
			 */
			if(inQuote && c==quoteChar)
			{
				/* Character is an ending quote, so unset quote flag */
				inQuote=FALSE;
			}
				else if(!inQuote && (c=='\'' || c=='\"'))
				{
					/* Character is a beginning quote character, so set quote
					 * flags and remember the quote character to find ending
					 * quote character.
					 */
					inQuote=TRUE;
					quoteChar=c;
				}
				else if((!inQuote || quoteChar!='\'') && c=='\\')
				{
					/* The iterated character is an escape character */
					inEscape=TRUE;
				}
				else if(g_unichar_isspace(c) && !inQuote)
				{
					/* The iterated character is a whitespace and quote flag is
					 * not set, so we found the end of a term and we can add it
					 * to the array if not empty.
					 */
					term=g_string_free(stringToken, FALSE);
					if(*term) g_ptr_array_add(outTerms, term);
						else g_free(term);

					/* Initialize new string to collect parsed characters */
					stringToken=g_string_new(NULL);

					/* Skip all consecutive whitespace before parsing the next
					 * term.
					 */
					nextIter=iter;
					while(*nextIter)
					{
						/* Get next character and if is a whitespace, break
						 * the loop.
						 */
						nextIter=g_utf8_next_char(nextIter);
						c=g_utf8_get_char_validated(nextIter, -1);
						if(!g_unichar_isspace(c)) break;

						/* Still found a whitespace, so move on but remember
						 * currently iterated position in string because when
						 * we break the loop, we will move to the next character
						 * always and not remembering the position of the last
						 * whitespace will skip two characters :(
						 */
						iter=nextIter;
					}
				}
				else
				{
					/* Append currently iterated character to token string */
					stringToken=g_string_append_unichar(stringToken, c);
				}
		}
			else
			{
				/* Unset escape flag */
				inEscape=FALSE;

				/* Append currently iterated character to token string */
				stringToken=g_string_append_unichar(stringToken, c);
			}

		/* Move to next UTF-8 character in string */
		iter=g_utf8_next_char(iter);
	}

	/* Get (last) term parsed and add to array if not empty */
	term=g_string_free(stringToken, FALSE);
	if(*term) g_ptr_array_add(outTerms, term);
		else g_free(term);

	/* Return TRUE for success */
	return(TRUE);
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_search_terms_new:
 * @inSearchText: The search text
 *
 * Creates search terms by splitting the search text at @inSearchText.
 *
 * Returns: (transfer full): A newly created #XfdashboardSearchTerms
 **/
XfdashboardSearchTerms* xfdashboard_search_terms_new(const gchar *inSearchText)
{
	XfdashboardSearchTerms				*self;
	GPtrArray							*terms;

	g_return_val_if_fail(inSearchText, NULL);

	/* Split search text into terms. If it fails, return NULL */
	terms=g_ptr_array_new_with_free_func(g_free);
	if(!_xfdashboard_search_terms_split(inSearchText, terms))
	{
		g_critical("Could not get terms from: %s", inSearchText);

		/* Release allocated resources */
		g_ptr_array_unref(terms);

		/* Split failed, so return NULL */
		return(NULL);
	}

	/* Create a new empty image info which is invalid because it has no key,
	 * no image and no image type.
	 */ 
	self=g_new0(XfdashboardSearchTerms, 1);
	self->refCount=1;
	self->terms=terms;

	/* Return created image info */
	return(self);
}

/**
 * xfdashboard_search_terms_ref:
 * @self: A #XfdashboardSearchTerms
 *
 * Increments the reference count on @self.
 *
 * Returns: (transfer full): The #XfdashboardSearchTerms referenced.
 */
XfdashboardSearchTerms* xfdashboard_search_terms_ref(XfdashboardSearchTerms *self)
{
	g_return_val_if_fail(self, NULL);

	/* Increase reference counter */
	self->refCount++;

	/* Return the boxed type with increased reference counter */
	return(self);
}

/**
 * xfdashboard_search_terms_unref:
 * @self: A #XfdashboardSearchTerms
 *
 * Decrements the reference count on @self and frees the memory allocated by
 * @self if reference counter reaches zero.
 */
void xfdashboard_search_terms_unref(XfdashboardSearchTerms *self)
{
	g_return_if_fail(self);

	/* Decrease reference counter */
	self->refCount--;

	/* Return here and do not free memory and allocated resources if reference
	 * counter is above zero.
	 */
	if(self->refCount>0) return;

	/* Release memory of boxed type and its allocated resources */
	if(self->terms)
	{
		g_ptr_array_unref(self->terms);
		self->terms=NULL;
	}

	g_free(self);
}

/**
 * xfdashboard_search_terms_is_empty:
 * @self: A #XfdashboardSearchTerms
 *
 * Returns %TRUE if @self does not contain any term, otherwise %FALSE is
 * returned.
 *
 * Returns: %TRUE if @self does not contain any term, otherwise %FALSE
 */
gboolean xfdashboard_search_terms_is_empty(const XfdashboardSearchTerms *self)
{
	g_return_val_if_fail(self, TRUE);

	return(self->terms->len==0 ? TRUE : FALSE);
}

/**
 * xfdashboard_search_terms_get_terms_count:
 * @self: A #XfdashboardSearchTerms
 *
 * Returns the number of terms at @self.
 *
 * Returns: The number of terms
 */
guint xfdashboard_search_terms_get_terms_count(const XfdashboardSearchTerms *self)
{
	g_return_val_if_fail(self, 0);

	return(self->terms->len);
}

/**
 * xfdashboard_search_terms_get_term:
 * @self: A #XfdashboardSearchTerms
 * @inIndex: The index of term
 *
 * Returns the search term at index @inIndex of @self.
 *
 * Returns: The search term of %NULL if index is out of range
 */
const gchar* xfdashboard_search_terms_get_term(const XfdashboardSearchTerms *self, guint inIndex)
{
	g_return_val_if_fail(self, NULL);
	g_return_val_if_fail(inIndex<self->terms->len, NULL);

	/* Get array entry containing the term at requested index and return the
	 * term from this array entry.
	 */
	return((const gchar*)g_ptr_array_index(self->terms, inIndex));
}

/**
 * xfdashboard_search_terms_compare_term:
 * @self: A #XfdashboardSearchTerms
 * @inIndex: The index of term
 * @inTerm: The term to compare against
 * @inCaseSensitive: %TRUE to compare case-sensitive or %FALSE for
 *   case-insensitive
 *
 * Compares the term at @inTerm against the term at index @inIndex in @self.
 *
 * If @inCaseSensitive is %TRUE, then both terms are compared case-sensitive but
 * if it is %FALSE, both terms are converted to lower-case before compared.
 *
 * This function returns 0 if both are equal. If both are not equal, a negative
 * value will be returned if term in @self is the "smaller" one and a positive
 * value if @inTerm is the "smaller" one.
 *
 * Returns: 0 if both are equal, a negative value if term in @self is "smaller"
 *   and a positive value if @inTerm is smaller.
 */
gint xfdashboard_search_terms_compare_term(const XfdashboardSearchTerms *self,
											guint inIndex,
											const gchar *inTerm,
											gboolean inCaseSensitive)
{
	const gchar			*arrayTerm;
	gint				result;

	g_return_val_if_fail(self, -1);
	g_return_val_if_fail(inIndex<self->terms->len, -1);
	g_return_val_if_fail(inTerm && *inTerm, 1);

	/* Get array entry containing the term at requested index */
	arrayTerm=(const gchar*)g_ptr_array_index(self->terms, inIndex);

	/* Perform simple string comparison if we should test case-sensivitive */
	if(inCaseSensitive) result=g_strcmp0(arrayTerm, inTerm);
		/* But create lower-case strings from both, the provided term to test
		 * and the term in array, and then perform a simple string comparison.
		 */
		else result=xfdashboard_strcmp0_utf8_nocase(arrayTerm, inTerm);

	/* Return comparison result */
	return(result);
}

/**
 * xfdashboard_search_terms_equal:
 * @self: A #XfdashboardSearchTerms
 * @inIndex: The index of term
 * @inTerm: The term to compare against
 * @inCaseSensitive: %TRUE to compare case-sensitive or %FALSE for
 *   case-insensitive
 *
 * Compares the term at @inTerm against the term at index @inIndex in @self and
 * returns %TRUE if both are equal and %FALSE if they do not match.
 *
 * If @inCaseSensitive is %TRUE, then both terms are compared case-sensitive but
 * if it is %FALSE, both terms are converted to lower-case before compared.

 * Returns: %TRUE if both are equal, otherwise %FALSE.
 */
gboolean xfdashboard_search_terms_equal_term(const XfdashboardSearchTerms *self,
												guint inIndex,
												const gchar *inTerm,
												gboolean inCaseSensitive)
{
	gint				result;

	g_return_val_if_fail(self, FALSE);
	g_return_val_if_fail(inIndex<self->terms->len, FALSE);
	g_return_val_if_fail(inTerm && *inTerm, FALSE);

	/* Perform term comparison */
	result=xfdashboard_search_terms_compare_term(self, inIndex, inTerm, inCaseSensitive);

	/* Return equal result */
	return(result==0 ? TRUE : FALSE);
}

/**
 * xfdashboard_search_terms_compare:
 * @inLeft: (nullable): A #XfdashboardSearchTerms
 * @inRight: (nullable): A #XfdashboardSearchTerms
 *
 * Compares the #XfdashboardSearchTerms at @inLeft and @inRight and returns 0
 * if both are equal. Both terms at @inLeft and @inRight are considered equal
 * if both have the same number of terms and each term in @inLeft is the same
 * as in @inRight at the same index. If both do not match, a negative value will
 * be returned if @inLeft is the "smaller" one and a positive value if @inRight
 * is the "smaller" one.
 *
 * Returns: 0 if both are equal, a negative value if @inLeft is "smaller" and
 *   a positive value if @inRight is smaller.
 */
gint xfdashboard_search_terms_compare(const XfdashboardSearchTerms *inLeft, const XfdashboardSearchTerms *inRight)
{
	gint					result;
	guint					i;

	/* Check if both search terms are provided */
	if(!inLeft)
	{
		return(!inRight ? 0 : -1);
	}

	if(!inRight) return(1);

	/* Check if both have the same number of terms */
	result=inLeft->terms->len - inRight->terms->len;
	if(result!=0) return(result);

	/* Check if both have the same terms */
	for(i=0; i<inLeft->terms->len; i++)
	{
		result=g_strcmp0(inLeft->terms->pdata[i], inRight->terms->pdata[i]);
		if(result!=0) return(result);
	}

	/* If we get here, both search terms are equal, so return 0 */
	return(0);
}

/**
 * xfdashboard_search_terms_equal:
 * @inLeft: (nullable): A #XfdashboardSearchTerms
 * @inRight: (nullable): A #XfdashboardSearchTerms
 *
 * Compares the #XfdashboardSearchTerms at @inLeft and @inRight and returns
 * %TRUE if both are equal. If both do not match, %FALSE will be returned.
 *
 * Returns: %TRUE if both are equal, otherwise %FALSE.
 */
gboolean xfdashboard_search_terms_equal(const XfdashboardSearchTerms *inLeft, const XfdashboardSearchTerms *inRight)
{
	return(xfdashboard_search_terms_compare(inLeft, inRight)==0 ? TRUE : FALSE);
}

/**
 * xfdashboard_search_terms_to_string:
 * @self: A #XfdashboardSearchTerms
 *
 * Creates a string representation of the terms at @self.
 *
 * Returns: (nullable) (transfer full): A string for the search terms or %NULL
 *   in case of errors. The caller is responsible to free returned string with
 *   g_free().
 */
gchar* xfdashboard_search_terms_to_string(const XfdashboardSearchTerms *self)
{
	GString			*str;
	guint			i;

	g_return_val_if_fail(self, NULL);

	/* Initialize empty string */
	str=g_string_new(NULL);

	/* Iterate through terms and append them to string seperated by spaces */
	for(i=0; i<self->terms->len; i++)
	{
		/* Add a space to seperate the terms from each other if this one is not
		 * the first one iterated.
		 */
		if(i!=0) g_string_append_c(str, ' ');

		/* Append the currently iterated search term */
		g_string_append(str, (const gchar*)g_ptr_array_index(self->terms, i));
	}

	/* Return text representation */
	return(g_string_free(str, FALSE));
}


/* IMPLEMENTATION: Private variables and methods (XfdashboardParamSpecSearchTerms) */

struct _XfdashboardParamSpecSearchTerms
{
	/*< private >*/
	GParamSpec						parent_instance;

	/*< public >*/
	XfdashboardSearchTerms			*defaultValue;
};

/* Initialize param spec for XfdashboardSearchTerms */
static void _xfdashboard_param_spec_search_terms_init(GParamSpec *inParamSpec)
{
	XfdashboardParamSpecSearchTerms	*spec=XFDASHBOARD_PARAM_SPEC_SEARCH_TERMS(inParamSpec);

	spec->defaultValue=NULL;
}

/* Finalize param spec for XfdashboardSearchTerms */
static void _xfdashboard_param_spec_search_terms_finalize(GParamSpec *inParamSpec)
{
	XfdashboardParamSpecSearchTerms	*spec=XFDASHBOARD_PARAM_SPEC_SEARCH_TERMS(inParamSpec);

	if(spec->defaultValue)
	{
		xfdashboard_search_terms_unref(spec->defaultValue);
		spec->defaultValue=NULL;
	}
}

/* Set default value of param spec for XfdashboardSearchTerms at GValue */
static void _xfdashboard_param_spec_search_terms_set_default(GParamSpec *inParamSpec,
																GValue *outValue)
{
	XfdashboardParamSpecSearchTerms	*spec=XFDASHBOARD_PARAM_SPEC_SEARCH_TERMS(inParamSpec);

	xfdashboard_value_set_search_terms(outValue, spec->defaultValue);
}

/* Compare value of two param specs for XfdashboardSearchTerms */
static gint _xfdashboard_param_spec_search_terms_compare(GParamSpec *inParamSpec,
														const GValue *inLeft,
														const GValue *inRight)
{
	XfdashboardSearchTerms		*iconLeft=g_value_get_boxed(inLeft);
	XfdashboardSearchTerms		*iconRight=g_value_get_boxed(inRight);

	return(xfdashboard_search_terms_compare(iconLeft, iconRight));
}


/* IMPLEMENTATION: Public API (XfdashboardParamSpecSearchTerms) */

/**
 * xfdashboard_param_spec_search_terms_get_type: (skip)
 *
 * Registers #XfdashboardParamSpecSearchTerms to param spec type system.
 */
GType xfdashboard_param_spec_search_terms_get_type(void)
{
	static GType					type=0;

	if(G_UNLIKELY(type==0))
	{
		const GParamSpecTypeInfo	typeInfo=
			{
				sizeof(XfdashboardParamSpecSearchTerms),
				16,
				_xfdashboard_param_spec_search_terms_init,
				XFDASHBOARD_TYPE_SEARCH_TERMS,
				_xfdashboard_param_spec_search_terms_finalize,
				_xfdashboard_param_spec_search_terms_set_default,
				NULL,
				_xfdashboard_param_spec_search_terms_compare,
			};

		type=g_param_type_register_static(g_intern_static_string("XfdashboardParamSpecSearchTerms"), &typeInfo);
	}

	return(type);
}

/**
 * xfdashboard_param_spec_search_terms: (skip)
 * @inName: Name of property
 * @inNick: Short name
 * @inBlurb: Description (can be translatable)
 * @inFlags: Flags for the param spec
 *
 * Creates a #GParamSpec for properties using #XfdashboardSearchTerms.
 *
 * Return value: the newly created #GParamSpec
 */
GParamSpec* xfdashboard_param_spec_search_terms(const gchar *inName,
												const gchar *inNick,
												const gchar *inBlurb,
												GParamFlags inFlags)
{
	XfdashboardParamSpecSearchTerms		*spec;

	spec=g_param_spec_internal(XFDASHBOARD_TYPE_PARAM_SPEC_SEARCH_TERMS,
								inName,
								inNick,
								inBlurb,
								inFlags);

	return(G_PARAM_SPEC(spec));
}


/* IMPLEMENTATION: Public API (GValue) */

/**
 * xfdashboard_value_get_search_terms:
 * @inValue: a #GValue initialized to #XFDASHBOARD_TYPE_SEARCH_TERMS
 *
 * Gets the #XfdashboardSearchTerms contained in @inValue.
 *
 * Return value: (transfer none): The #XfdashboardSearchTerms inside the passed
 *   #GValue at @inValue
 */
XfdashboardSearchTerms* xfdashboard_value_get_search_terms(const GValue *inValue)
{
	g_return_val_if_fail(XFDASHBOARD_VALUE_HOLDS_SEARCH_TERMS(inValue), NULL);

	return(g_value_get_boxed(inValue));
}

/**
 * xfdashboard_value_set_search_terms:
 * @ioValue: a #GValue initialized to #XFDASHBOARD_TYPE_SEARCH_TERMS
 * @inImageInfo: the #XfdashboardSearchTerms to set
 *
 * Sets @ioValue to @inImageInfo.
 */
void xfdashboard_value_set_search_terms(GValue *ioValue, XfdashboardSearchTerms *inSearchTerms)
{
	g_return_if_fail(XFDASHBOARD_VALUE_HOLDS_SEARCH_TERMS(ioValue));

	g_value_set_boxed(ioValue, inSearchTerms);
}
