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

#ifndef __LIBXFDASHBOARD_SEARCH_TERMS__
#define __LIBXFDASHBOARD_SEARCH_TERMS__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <gdk/gdk.h>


G_BEGIN_DECLS

/* Object declaration (XfdashboardSearchTerms) */
#define XFDASHBOARD_TYPE_SEARCH_TERMS					(xfdashboard_search_terms_get_type())

typedef struct _XfdashboardSearchTerms					XfdashboardSearchTerms;


/* Public API (XfdashboardSearchTerms) */
GType xfdashboard_search_terms_get_type(void) G_GNUC_CONST;

/* Creation functions */
XfdashboardSearchTerms* xfdashboard_search_terms_new(const gchar *inSearchText);

XfdashboardSearchTerms* xfdashboard_search_terms_ref(XfdashboardSearchTerms *self);
void xfdashboard_search_terms_unref(XfdashboardSearchTerms *self);

gboolean xfdashboard_search_terms_is_empty(const XfdashboardSearchTerms *self);
guint xfdashboard_search_terms_get_terms_count(const XfdashboardSearchTerms *self);
const gchar* xfdashboard_search_terms_get_term(const XfdashboardSearchTerms *self, guint inIndex);
gint xfdashboard_search_terms_compare_term(const XfdashboardSearchTerms *self,
											guint inIndex,
											const gchar *inTerm,
											gboolean inCaseSensitive);
gboolean xfdashboard_search_terms_equal_term(const XfdashboardSearchTerms *self,
												guint inIndex,
												const gchar *inTerm,
												gboolean inCaseSensitive);

gint xfdashboard_search_terms_compare(const XfdashboardSearchTerms *inLeft, const XfdashboardSearchTerms *inRight);
gboolean xfdashboard_search_terms_equal(const XfdashboardSearchTerms *inLeft, const XfdashboardSearchTerms *inRight);

gchar* xfdashboard_search_terms_to_string(const XfdashboardSearchTerms *self);


/* Object declaration (XfdashboardParamSpecSearchTerms) */
#define XFDASHBOARD_TYPE_PARAM_SPEC_SEARCH_TERMS		(xfdashboard_param_spec_search_terms_get_type())
#define XFDASHBOARD_PARAM_SPEC_SEARCH_TERMS(pspec)		(G_TYPE_CHECK_INSTANCE_CAST((pspec), XFDASHBOARD_TYPE_PARAM_SPEC_SEARCH_TERMS, XfdashboardParamSpecSearchTerms))
#define XFDASHBOARD_IS_PARAM_SPEC_SEARCH_TERMS(pspec)	(G_TYPE_CHECK_INSTANCE_TYPE((pspec), XFDASHBOARD_TYPE_PARAM_SPEC_SEARCH_TERMS))

typedef struct _XfdashboardParamSpecSearchTerms			XfdashboardParamSpecSearchTerms;


/* Public API (XfdashboardParamSpecSearchTerms) */
GType xfdashboard_param_spec_search_terms_get_type(void);

/**
 * XFDASHBOARD_VALUE_HOLDS_SEARCH_TERMS:
 * @x: a #GValue
 *
 * Evaluates to %TRUE if @x holds a #XfdashboardSearchTerms<!-- -->.
 */
#define XFDASHBOARD_VALUE_HOLDS_SEARCH_TERMS(x)			(G_VALUE_HOLDS((x), XFDASHBOARD_TYPE_SEARCH_TERMS))

GParamSpec* xfdashboard_param_spec_search_terms(const gchar *inName,
												const gchar *inNick,
												const gchar *inBlurb,
												GParamFlags inFlags);


/* IMPLEMENTATION: Public API (GValue) */

XfdashboardSearchTerms* xfdashboard_value_get_search_terms(const GValue *inValue);
void xfdashboard_value_set_search_terms(GValue *ioValue, XfdashboardSearchTerms *inSearchTerms);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_SEARCH_TERMS__ */
