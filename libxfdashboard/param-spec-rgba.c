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

/**
 * SECTION:param-spec-rgba
 * @short_description: A special purpose GParamSpec for color properties with
 *   a default value
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardParamSpecRGBA is a special purpose #GParamSpec for color
 * properties that take a #GdkRGBA as color. In contrasts to a #GParamSpecBoxed
 * specifying a %GDK_TYPE_RGBA, a default value can be set at this one.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/param-spec-rgba.h>

#include <glib/gi18n-lib.h>
#include <math.h>


/* IMPLEMENTATION: Private variables and methods */

struct _XfdashboardParamSpecRGBA
{
	/*< private >*/
	GParamSpec			parent_instance;

	/*< public >*/
	GdkRGBA				*defaultValue;
};

/* Initialize param spec */
static void _xfdashboard_param_spec_rgba_init(GParamSpec *inParamSpec)
{
	XfdashboardParamSpecRGBA	*spec=XFDASHBOARD_PARAM_SPEC_RGBA(inParamSpec);

	spec->defaultValue=NULL;
}

/* Finalize param spec */
static void _xfdashboard_param_spec_rgba_finalize(GParamSpec *inParamSpec)
{
	XfdashboardParamSpecRGBA	*spec=XFDASHBOARD_PARAM_SPEC_RGBA(inParamSpec);

	if(spec->defaultValue)
	{
		gdk_rgba_free(spec->defaultValue);
		spec->defaultValue=NULL;
	}
}

/* Set default value of param spec to GValue holding a GdkRGBA */
static void _xfdashboard_param_spec_rgba_set_default(GParamSpec *inParamSpec,
														GValue *outValue)
{
	XfdashboardParamSpecRGBA	*spec=XFDASHBOARD_PARAM_SPEC_RGBA(inParamSpec);

	g_value_set_boxed(outValue, spec->defaultValue);
}

/* Compare two values of type GdkRGBA for param spec */
static gint _xfdashboard_param_spec_rgba_compare(GParamSpec *inParamSpec,
													const GValue *inLeft,
													const GValue *inRight)
{
	GdkRGBA		*left=g_value_get_boxed(inLeft);
	GdkRGBA		*right=g_value_get_boxed(inRight);
	gint		meanRed;
	gint		distanceRed, distanceGreen, distanceBlue;
	gdouble		distance;

	/* First check for equality of both colors */
	if(gdk_rgba_equal(left, right)) return(0);

	/* If they are not equal, do a simple color distance calculation, found on
	 * the net.
	 */
	distanceRed=(gint)((left->red * left->alpha) - (right->red * right->alpha) * 255.0f);
	distanceGreen=(gint)((left->green * left->alpha) - (right->green * right->alpha) * 255.0f);
	distanceBlue=(gint)((left->blue * left->alpha) - (right->blue * right->alpha) * 255.0f);

	meanRed=((gint)((left->red * left->alpha) + (right->red * right->alpha) * 255.0f)) / 2;

	distance=sqrt	(
						(((512+meanRed)*distanceRed*distanceRed)>>8) +
						4*distanceGreen*distanceGreen +
						(((767-meanRed)*distanceBlue*distanceBlue)>>8)
					);

	return((gint)distance);
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_param_spec_rgba_get_type: (skip)
 *
 * Registers #XfdashboardParamSpecRGBA to param spec type system.
 */
GType xfdashboard_param_spec_rgba_get_type(void)
{
	static GType					type=0;

	if(G_UNLIKELY(type==0))
	{
		const GParamSpecTypeInfo	typeInfo=
			{
				sizeof(XfdashboardParamSpecRGBA),
				16,
				_xfdashboard_param_spec_rgba_init,
				GDK_TYPE_RGBA,
				_xfdashboard_param_spec_rgba_finalize,
				_xfdashboard_param_spec_rgba_set_default,
				NULL,
				_xfdashboard_param_spec_rgba_compare,
			};

		type=g_param_type_register_static(g_intern_static_string("XfdashboardParamSpecRGBA"), &typeInfo);
	}

	return(type);
}

/**
 * xfdashboard_param_spec_rgba: (skip)
 * @inName: Name of property
 * @inNick: Short name
 * @inBlurb: Description (can be translatable)
 * @inDefault: (nullable): A #GdkRGBA to set as default value
 * @inFlags: Flags for the param spec
 *
 * Creates a #GParamSpec for properties using #GdkRGBA with a default value.
 *
 * Return value: the newly created #GParamSpec
 */
GParamSpec* xfdashboard_param_spec_rgba(const gchar *inName,
										const gchar *inNick,
										const gchar *inBlurb,
										GdkRGBA *inDefault,
										GParamFlags inFlags)
{
	XfdashboardParamSpecRGBA		*spec;

	/* Create param spec */
	spec=g_param_spec_internal(XFDASHBOARD_TYPE_PARAM_SPEC_RGBA,
								inName,
								inNick,
								inBlurb,
								inFlags);

	/* Set default value if provided */
	if(inDefault) spec->defaultValue=gdk_rgba_copy(inDefault);

	return(G_PARAM_SPEC(spec));
}
