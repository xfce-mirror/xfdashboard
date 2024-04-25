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
 * @include: xfdashboard/utils.h
 *
 * Utility functions to ease some common tasks.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/utils.h>


/* IMPLEMENTATION: Public API */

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
