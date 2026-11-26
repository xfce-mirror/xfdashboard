/*
 * param-spec-rgba: A special purpose GParamSpec holding a GdkRGBA color with
 *                  a default value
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

#ifndef __LIBXFDASHBOARD_RGBA__
#define __LIBXFDASHBOARD_RGBA__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <gdk/gdk.h>

G_BEGIN_DECLS

/* Object declaration */
#define XFDASHBOARD_TYPE_PARAM_SPEC_RGBA			(xfdashboard_param_spec_rgba_get_type())
#define XFDASHBOARD_PARAM_SPEC_RGBA(pspec)			(G_TYPE_CHECK_INSTANCE_CAST((pspec), XFDASHBOARD_TYPE_PARAM_SPEC_RGBA, XfdashboardParamSpecRGBA))
#define XFDASHBOARD_IS_PARAM_SPEC_RGBA(pspec)		(G_TYPE_CHECK_INSTANCE_TYPE((pspec), XFDASHBOARD_TYPE_PARAM_SPEC_RGBA))

typedef struct _XfdashboardParamSpecRGBA			XfdashboardParamSpecRGBA;


/* Public API */
GType xfdashboard_param_spec_rgba_get_type(void);

GParamSpec* xfdashboard_param_spec_rgba(const gchar *inName,
										const gchar *inNick,
										const gchar *inBlurb,
										GdkRGBA *inDefault,
										GParamFlags inFlags);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_RGBA__ */
