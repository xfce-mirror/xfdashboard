/*
 * edit-box: A widget representing an editable or read-only text-box
 *           with optinal icons
 * 
 * Copyright 2012-2026 Stephan Haller <nomad@froevel.de>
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
 * SECTION:edit-box
 * @title: Edit box
 * @short_description: An optional editable text box
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardEditBox is a widget that displays custom text. It also allows
 * inline editing of the text if the widget is set editable using
 * xfdashboard_edit_box_set_editable().
 *
 * #XfdashboardEditBox can show two different icons, one at front and one at the
 * end of the edit box, which can be set with the xfdashboard_edit_box_set_*_icon()
 * function family.
 *
 * The widget can be registered to gain focus as it implements the
 * #XfdashboardFocusable interface.
 */

#include <libxfdashboard/edit-box.h>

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
static void _xfdashboard_edit_box_focusable_iface_init(XfdashboardFocusableInterface *iface);

struct _XfdashboardEditBoxPrivate
{
	/* Properties related */
	gboolean					isEditable;
	gint						spacing;

	gint						iconSize;
	XfdashboardImageInfo		*primaryImageInfo;
	XfdashboardEditBoxAction	primaryAction;
	XfdashboardImageInfo		*secondaryImageInfo;
	XfdashboardEditBoxAction	secondaryAction;

	PangoFontDescription		*fontDescription;
	GdkRGBA						*textColor;
	GdkRGBA						*textBackgroundColor;
	GdkRGBA						*selectionColor;
	GdkRGBA						*selectionBackgroundColor;

	/* Instance related */
	GtkWidget					*entry;
	GtkWidget					*oldGtkFocus;

	GtkWidget					*primaryIcon;
	GtkWidget					*secondaryIcon;

	PangoAttrList				*textColorAttrs;
	PangoAttrList				*selectionColorAttrs;
};

G_DEFINE_TYPE_WITH_CODE(XfdashboardEditBox,
						xfdashboard_edit_box,
						XFDASHBOARD_TYPE_ACTOR,
						G_ADD_PRIVATE(XfdashboardEditBox)
						G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_FOCUSABLE, _xfdashboard_edit_box_focusable_iface_init))

/* Properties */
enum
{
	PROP_0,

	PROP_EDITABLE,

	PROP_SPACING,

	PROP_TEXT,
	PROP_FONT,
	PROP_TEXT_COLOR,
	PROP_TEXT_BACKGROUND_COLOR,
	PROP_SELECTION_COLOR,
	PROP_SELECTION_BACKGROUND_COLOR,

	PROP_PLACEHOLDER,
	PROP_PLACEHOLDER_SET,

	PROP_ICON_SIZE,
	PROP_PRIMARY_ICON,
	PROP_PRIMARY_ACTION,
	PROP_SECONDARY_ICON,
	PROP_SECONDARY_ACTION,

	PROP_LAST
};

static GParamSpec* XfdashboardEditBoxProperties[PROP_LAST]={ 0, };

/* Signals */
enum
{
	SIGNAL_CHANGED,
	SIGNAL_PRIMARY_ICON_CLICKED,
	SIGNAL_SECONDARY_ICON_CLICKED,

	SIGNAL_LAST
};

static guint XfdashboardEditBoxSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */

/* Default text and selection colors */
static GdkRGBA		_xfdashboard_edit_box_default_text_foreground_color={ 0.0f, 0.0f, 0.0f, 1.0f };
static GdkRGBA		_xfdashboard_edit_box_default_text_background_color={ 0.0f, 0.0f, 0.0f, 0.0f };
static GdkRGBA		_xfdashboard_edit_box_default_selection_foreground_color={ 1.0f, 1.0f, 1.0f, 1.0f };
static GdkRGBA		_xfdashboard_edit_box_default_selection_background_color={ 0.0f, 0.0f, 0.5f, 1.0f };

/* Perform a well-known action */
static void _xfdashboard_edit_box_perform_action(XfdashboardEditBox *self,
													XfdashboardEditBoxAction inAction,
													const gchar *inSource)
{
	g_return_if_fail(XFDASHBOARD_IS_EDIT_BOX(self));
	g_return_if_fail(inSource);

	/* Perform action */
	switch(inAction)
	{
		/* Do nothing */
		case XFDASHBOARD_EDIT_BOX_ACTION_NONE:
			break;

		/* Clear text box */
		case XFDASHBOARD_EDIT_BOX_ACTION_CLEAR_TEXT:
			xfdashboard_edit_box_set_text(self, "");
			break;

		default:
			g_warning("Cannot perform unknown action %d for %s at %s",
						inAction,
						inSource,
						G_OBJECT_TYPE_NAME(self));
			break;
	}
}

/* The text box was clicked and should get the focus, so move focus */
static void _xfdashboard_edit_box_on_entry_clicked(XfdashboardEditBox *self,
													gpointer inUserData)
{
	XfdashboardClickAction			*action;
	XfdashboardFocusManager			*focusManager;

	g_return_if_fail(XFDASHBOARD_IS_EDIT_BOX(self));
	g_return_if_fail(XFDASHBOARD_IS_CLICK_ACTION(inUserData));

	action=XFDASHBOARD_CLICK_ACTION(inUserData);

	/* Only handle this signal on firsr click and if click was performed with
	 * primary button or is a short touchscreen touch event.
	 */
	if(xfdashboard_click_action_get_press_count(action)==1)
	{
		/* The text box of this actor was clicked and should get the focus, so
		 * tell focus manager to move the focus to this actor. If we succeeds,
		 * it will "re-focus" the text box again and if it fails, it moves the
		 * focus to the next focusable actor.
		 */
		focusManager=xfdashboard_core_get_focus_manager();
		if(focusManager) xfdashboard_focus_manager_set_focus(focusManager, XFDASHBOARD_FOCUSABLE(self));
	}
}

/* Primary icon was clicked */
static void _xfdashboard_edit_box_on_primary_icon_clicked(XfdashboardEditBox *self,
															gpointer inUserData)
{
	XfdashboardEditBoxPrivate		*priv;
	XfdashboardClickAction			*action;

	g_return_if_fail(XFDASHBOARD_IS_EDIT_BOX(self));
	g_return_if_fail(XFDASHBOARD_IS_CLICK_ACTION(inUserData));

	priv=self->priv;
	action=XFDASHBOARD_CLICK_ACTION(inUserData);

	/* Only emit any of these signals if click was performed with primary button 
	 * or is a short touchscreen touch event.
	 */
	if(xfdashboard_click_action_get_press_count(action)==1)
	{
		/* Perform associated action */
		_xfdashboard_edit_box_perform_action(self, priv->primaryAction, "primary icon");

		/* Emit 'primary-icon-clicked' signal */
		g_signal_emit(self, XfdashboardEditBoxSignals[SIGNAL_PRIMARY_ICON_CLICKED], 0);
	}
}

/* Secondary icon was clicked */
static void _xfdashboard_edit_box_on_secondary_icon_clicked(XfdashboardEditBox *self,
															gpointer inUserData)
{
	XfdashboardEditBoxPrivate		*priv;
	XfdashboardClickAction			*action;

	g_return_if_fail(XFDASHBOARD_IS_EDIT_BOX(self));
	g_return_if_fail(XFDASHBOARD_IS_CLICK_ACTION(inUserData));

	priv=self->priv;
	action=XFDASHBOARD_CLICK_ACTION(inUserData);

	/* Only emit any of these signals if click was perform with primary button 
	 * or is a short touchscreen touch event.
	 */
	if(xfdashboard_click_action_get_press_count(action)==1)
	{
		/* Perform associated action */
		_xfdashboard_edit_box_perform_action(self, priv->secondaryAction, "secondary icon");

		/* Emit 'secondary-icon-clicked' signal */
		g_signal_emit(self, XfdashboardEditBoxSignals[SIGNAL_SECONDARY_ICON_CLICKED], 0);
	}
}

/* Merges the provided pango attributes source list into the target list (which
 * is created if NULL is passed) but applies provided start and end index to
 * each attribute (when -1 is passed it points to start of text and end of text
 * appropriate).
 */
static PangoAttrList* _xfdashboard_edit_box_merge_pango_attr_list(PangoAttrList *inAttrList,
																	PangoAttrList *inSourceAttrList,
																	gint inStartIndex,
																	gint inEndIndex)
{
	guint			start, end;
	GSList			*sourceAttrs;
	GSList			*iter;
	PangoAttribute	*attr;

	g_return_val_if_fail(inSourceAttrList, inAttrList);
	g_return_val_if_fail(inStartIndex>=-1, inAttrList);
	g_return_val_if_fail(inEndIndex>=-1, inAttrList);

	/* If start index is -1, then set it to beginning index */
	start=(inStartIndex>=0 ? (guint)inStartIndex : PANGO_ATTR_INDEX_FROM_TEXT_BEGINNING);

	/* If end index is -1, then set it to end index */
	end=(inEndIndex>=0 ? (guint)inEndIndex : PANGO_ATTR_INDEX_TO_TEXT_END);

	/* If both indices are equal they do not apply to any text, so do nothing */
	if(start==end) return(inAttrList);

	/* Get list of attributes in source list to merge. If returned list is NULL,
	 * then the source attributes list has no entry and we have to do nothing.
	 */
	sourceAttrs=pango_attr_list_get_attributes(inSourceAttrList);
	if(!sourceAttrs) return(inAttrList);

	/* Create an empty target attribute list if no one was provided to modify */
	if(!inAttrList) inAttrList=pango_attr_list_new();

	/* Iterate through list of attributes, create a copy of each attribute,
	 * set start and end index and add to target attributes list.
	 */
	for(iter=sourceAttrs; iter; iter=g_slist_next(iter))
	{
		/* Skip empty entry (should not happen) */
		if(!iter->data) continue;

		/* Create copy of currently iterated attribute */
		attr=pango_attribute_copy(iter->data);

		/* Set start and end index in attribute copy */
		attr->start_index=start;
		attr->end_index=end;

		/* Add modified copy of attribute to target attribute list. We would
		 * usally use pango_attr_list_insert() instead of pango_attr_list_change()
		 * for better performance as the ranges defined by start and end index
		 * should never overlap.
		 */
		pango_attr_list_change(inAttrList, attr);
	}

	/* Release allocated resources */
	g_slist_free_full(sourceAttrs, (GDestroyNotify)pango_attribute_destroy);

	/* Return modified target attribute list as result */
	return(inAttrList);
}

/* Create a Pango attribute list with the provided foreground (text) and
 * background color.
 */
static PangoAttrList* _xfdashboard_edit_box_create_pango_color_attrs(const GdkRGBA *inForegroundColor,
																		const GdkRGBA *inBackgroundColor)
{
	PangoAttrList				*attrList;
	PangoAttribute				*attr;

	g_return_val_if_fail(inForegroundColor, NULL);
	g_return_val_if_fail(inBackgroundColor, NULL);

	/* Create empty color attribute list */
	attrList=pango_attr_list_new();

	/* Add foreground color to color attribute list */
	attr=pango_attr_foreground_new(inForegroundColor->red * 0xffff, inForegroundColor->green * 0xffff, inForegroundColor->blue * 0xffff);
	pango_attr_list_insert(attrList, attr);

	attr=pango_attr_foreground_alpha_new(inForegroundColor->alpha * 0xffff);
	pango_attr_list_insert(attrList, attr);

	/* Add background color to color attribute list if it is not transparent
	 * and will "overwrite".
	 */
	if(gdk_rgba_is_opaque(inBackgroundColor))
	{
		attr=pango_attr_background_new(inBackgroundColor->red * 0xffff, inBackgroundColor->green * 0xffff, inBackgroundColor->blue * 0xffff);
		pango_attr_list_insert(attrList, attr);

		attr=pango_attr_background_alpha_new(inBackgroundColor->alpha * 0xffff);
		pango_attr_list_insert(attrList, attr);
	}

	/* Return created color attribute list */
	return(attrList);
}

/* Update the pango attributes to style text in text box */
static void _xfdashboard_edit_box_update_pango_attrs(XfdashboardEditBox *self)
{
	XfdashboardEditBoxPrivate	*priv;
	gboolean					hasSelection;
	gint						selectionBegin, selectionEnd;
	PangoAttribute				*attr;
	PangoAttrList				*attrList;

	g_return_if_fail(XFDASHBOARD_IS_EDIT_BOX(self));

	priv=self->priv;
	attrList=NULL;

	/* Set font at pango attributes if explicitely set */
	if(priv->fontDescription)
	{
		/* Create an empty attribute list if no one was created */
		if(!attrList) attrList=pango_attr_list_new();

		/* Create font description attribute and add to attribute list */
		attr=pango_attr_font_desc_new(priv->fontDescription);
		pango_attr_list_insert(attrList, attr);
	}

	/* Determine if any text portion is selected and get selection range */
	hasSelection=gtk_editable_get_selection_bounds(GTK_EDITABLE(priv->entry), &selectionBegin, &selectionEnd);

	/* Set up pango attributes depending on if a text portion is selected */
	if(!hasSelection)
	{
		/* No text portion is selected, so set up an attributes list with one
		 * color, the text color.
		 */
		attrList=_xfdashboard_edit_box_merge_pango_attr_list(attrList, priv->textColorAttrs, -1, -1);
	}
		else
		{
			/* A text portion is selected, so set up an attributes list with
			 * the text color before the selection, the selection color for the
			 * selected text portion and the text color again after the selected
			 * text portion.
			 */
			attrList=_xfdashboard_edit_box_merge_pango_attr_list(attrList, priv->textColorAttrs, -1, selectionBegin);
			attrList=_xfdashboard_edit_box_merge_pango_attr_list(attrList, priv->selectionColorAttrs, selectionBegin, selectionEnd);
			attrList=_xfdashboard_edit_box_merge_pango_attr_list(attrList, priv->textColorAttrs, selectionEnd, -1);
		}

	/* Set new pango attributes at text box */
	gtk_text_set_attributes(GTK_TEXT(priv->entry), attrList);

	/* Release allocated resources */
	pango_attr_list_unref(attrList);
}

/* Text of text box has changed */
static void _xfdashboard_edit_box_on_text_changed(XfdashboardEditBox *self, gpointer inUserData)
{
	g_return_if_fail(XFDASHBOARD_IS_EDIT_BOX(self));

	/* Add class "placeholder" if text is empty and placeholder set because then
	 * the placeholder is shown in text box. Handle class "empty" always
	 * regardless if placeholder is set or not.
	 */
	if(xfdashboard_edit_box_is_empty(self))
	{
		xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(self), "empty");

		if(xfdashboard_edit_box_is_placeholder_set(self))
		{
			xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(self), "placeholder");
		}
	}
		else
		{
			xfdashboard_stylable_remove_class(XFDASHBOARD_STYLABLE(self), "placeholder");
			xfdashboard_stylable_remove_class(XFDASHBOARD_STYLABLE(self), "empty");
		}

	/* Update style of text box by building and applying pango attributes */
	_xfdashboard_edit_box_update_pango_attrs(self);

	/* Emit signal for text changed */
	g_signal_emit(self, XfdashboardEditBoxSignals[SIGNAL_CHANGED], 0);
}

/* Cursor in text box has moved */
static void _xfdashboard_edit_box_on_cursor_position_changed(XfdashboardEditBox *self,
																GParamSpec *inParamSpec,
																gpointer inUserData)
{
	g_return_if_fail(XFDASHBOARD_IS_EDIT_BOX(self));
	g_return_if_fail(G_IS_PARAM_SPEC(inParamSpec));

	/* Update style attributes at text */
	_xfdashboard_edit_box_update_pango_attrs(self);
}

/* Selection in text box has changed */
static void _xfdashboard_edit_box_on_selection_changed(XfdashboardEditBox *self,
														GParamSpec *inParamSpec,
														gpointer inUserData)
{
	g_return_if_fail(XFDASHBOARD_IS_EDIT_BOX(self));
	g_return_if_fail(G_IS_PARAM_SPEC(inParamSpec));

	/* Update style attributes at text */
	_xfdashboard_edit_box_update_pango_attrs(self);
}

/* Get size of icon if visible and an icon is set. Returns FALSE and sets
 * width and height to zero if icon is either hidden or not set. Returns TRUE
 * if icon is visible and set. The width and height is set icons origin size
 * if icon size synchronisation was turned on or icon size is set to -1.
 * Otherwise the width and height is set to icon size set but keeps the aspect
 * ratio.
 */
static gboolean _xfdashboard_edit_box_get_preferred_icon_size(XfdashboardEditBox *self,
																XfdashboardActor *inIcon,
																gint inForSize,
																gint *outWidth,
																gint *outHeight)
{
	gint							w, h;
	XfdashboardContent				*content;

	g_return_val_if_fail(XFDASHBOARD_IS_EDIT_BOX(self), FALSE);
	g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(inIcon), FALSE);
	g_return_val_if_fail(inForSize==-1 || inForSize>0, FALSE);

	/* Initialize with no size for icon and fail state */
	w=0;
	h=0;

	/* Get content of icon actor to determine its size. If it is not an image
	 * content, return with failure.
	 */
	content=xfdashboard_actor_get_content(XFDASHBOARD_ACTOR(inIcon));
	if(!content || !XFDASHBOARD_IS_IMAGE_CONTENT(content)) return(FALSE);

	/* Get the preferred size of image content. If it has a preferred size
	 * and a size was requested, scale the icon size to requested size.
	 */
	if(xfdashboard_content_get_preferred_size(content, -1, -1, &w, &h))
	{
		/* If icon size is not set to -1, then we have to scale the icon size
		 * to the requested size but keep the aspect ratio.
		 */
		if(inForSize>=0)
		{
			gfloat					aspect;

			if(w>h)
			{
				aspect=((gfloat)w)/((gfloat)h);
				w=inForSize;
				h=w/aspect;
			}
				else
				{
					aspect=((gfloat)h)/((gfloat)w);
					h=inForSize;
					w=h/aspect;
				}
		}
	}
		/* But if image content has no preferred size, assume a square
		 * (typically for icons) with the requested size. In this case a
		 * requested size of -1 is not allowed.
		 */
		else
		{
			/* We have no size and no size was requested, so we cannot determine
			 * the icon size and we return with failure.
			 */
			if(inForSize<0) return(FALSE);

			/* Set squared icon size with the requested size */
			w=h=inForSize;
		}

	/* Store icon size */
	if(outWidth) *outWidth=w;
	if(outHeight) *outHeight=h;

	/* If we get here, we could determine the (requested) size of icon */
	return(TRUE);
}

/* Determine the minimum and natural icon size to request depending on image
 * type of icon and the icon size set at this actor.
 */
static void _xfdashboard_edit_box_get_requested_icon_sizes(XfdashboardEditBox *self,
															XfdashboardImageInfo *inIconImageInfo,
															gint inWidgetMinimumSize,
															gint inWidgetNaturalSize,
															GtkRequestedSize *outRequestedSize)
{
	XfdashboardEditBoxPrivate	*priv;
	GtkRequestedSize			requestSize;

	g_return_if_fail(XFDASHBOARD_IS_EDIT_BOX(self));
	g_return_if_fail(inWidgetMinimumSize>0);
	g_return_if_fail(inWidgetNaturalSize>0);

	priv=self->priv;

	/* If icon size is set to zero, then the icon should be scaled to widget's
	 * minimum and natural size.
	 */
	if(priv->iconSize==0)
	{
		/* Set requested minimum and natural icon size to provided minimum and
		 * natural of widget.
		 */
		requestSize.minimum_size=inWidgetMinimumSize;
		requestSize.natural_size=inWidgetNaturalSize;
	}
		/* If icon size is set to a value greater than zero, then scale the icon
		 * to icon size set.
		 */
		else if(priv->iconSize>0)
		{
			/* Set requested minimum and natural icon size for both icons to
			 * icon size set.
			 */
			requestSize.minimum_size=priv->iconSize;
			requestSize.natural_size=priv->iconSize;
		}
		/* Otherwise icon size is set to -1 and the icon should be kept in its
		 * original size and not be scaled at all if icon's image info is not
		 * of type "icon" as these icons must be scaled to widget's minimum and
		 * natural size instead.
		 */
		else
		{
			/* Set requested minimum and natural icon size for primary icon to
			 * widget's height if image info for primary icon is set to "icon"
			 * or to icon size set (which is -1) as icon size is set to -1. 
			 */
			if(inIconImageInfo &&
				xfdashboard_image_info_get_image_type(inIconImageInfo)==XFDASHBOARD_IMAGE_INFO_TYPE_ICON)
			{
				requestSize.minimum_size=inWidgetMinimumSize;
				requestSize.natural_size=inWidgetNaturalSize;
			}
				else
				{
					requestSize.minimum_size=-1;
					requestSize.natural_size=-1;
				}
		}

	/* Store results */
	if(outRequestedSize)
	{
		outRequestedSize->minimum_size=requestSize.minimum_size;
		outRequestedSize->natural_size=requestSize.natural_size;
	}
}


/* IMPLEMENTATION: XfdashboardActor */

/* Allocate position and size of widget and its children */
static void _xfdashboard_edit_box_allocate(XfdashboardActor *inActor,
											const GtkAllocation *inAllocation,
											gint inBaseline)
{
	XfdashboardEditBox			*self;
	XfdashboardEditBoxPrivate	*priv;
	GtkTextDirection			direction;
	GtkRequestedSize			iconRequestedSize;
	gint						iconWidth, iconHeight;
	GtkAllocation				entryAllocation;
	GtkAllocation				iconAllocation;

	g_return_if_fail(XFDASHBOARD_IS_EDIT_BOX(inActor));
	g_return_if_fail(inAllocation);
	g_return_if_fail(inBaseline>=-1);

	self=XFDASHBOARD_EDIT_BOX(inActor);
	priv=self->priv;

	/* Get text direction of this wiget. If none is set, use default one */
	direction=gtk_widget_get_direction(GTK_WIDGET(self));
	if(direction==GTK_TEXT_DIR_NONE) direction=gtk_widget_get_default_direction();

	/* Initialize allocation of entry */
	entryAllocation.x=inAllocation->x;
	entryAllocation.y=inAllocation->y;
	entryAllocation.width=inAllocation->width;
	entryAllocation.height=inAllocation->height;

	/* Set up primary and include spacing and respect text direction if needed */
	if(priv->primaryImageInfo)
	{
		/* Get icon sizes */
		_xfdashboard_edit_box_get_requested_icon_sizes(self, priv->primaryImageInfo, inAllocation->height, inAllocation->height, &iconRequestedSize);
		_xfdashboard_edit_box_get_preferred_icon_size(self, XFDASHBOARD_ACTOR(priv->primaryIcon), iconRequestedSize.natural_size, &iconWidth, &iconHeight);

		/* Set allocation of primary icon */
		if(direction==GTK_TEXT_DIR_LTR) iconAllocation.x=inAllocation->x;
			else iconAllocation.x=(inAllocation->x+inAllocation->width)-iconWidth;
		iconAllocation.y=inAllocation->y+((inAllocation->height-iconHeight)/2);
		iconAllocation.width=iconWidth;
		iconAllocation.height=iconHeight;

		gtk_widget_size_allocate(priv->primaryIcon, &iconAllocation, inBaseline);

		/* Adjust allocation of entry */
		if(direction==GTK_TEXT_DIR_LTR) entryAllocation.x+=iconWidth+priv->spacing;
		entryAllocation.width-=(iconWidth+priv->spacing);
	}

	/* Set up secondary and include spacing and respect text direction if needed */
	if(priv->secondaryImageInfo)
	{
		/* Get icon sizes */
		_xfdashboard_edit_box_get_requested_icon_sizes(self, priv->secondaryImageInfo, inAllocation->height, inAllocation->height, &iconRequestedSize);
		_xfdashboard_edit_box_get_preferred_icon_size(self, XFDASHBOARD_ACTOR(priv->secondaryIcon), iconRequestedSize.natural_size, &iconWidth, &iconHeight);

		/* Set allocation of secondary icon */
		if(direction==GTK_TEXT_DIR_LTR) iconAllocation.x=(inAllocation->x+inAllocation->width)-iconWidth;
			else iconAllocation.x=inAllocation->x;
		iconAllocation.y=inAllocation->y+((inAllocation->height-iconHeight)/2);
		iconAllocation.width=iconWidth;
		iconAllocation.height=iconHeight;

		gtk_widget_size_allocate(priv->secondaryIcon, &iconAllocation, inBaseline);

		/* Adjust allocation of entry */
		if(direction==GTK_TEXT_DIR_RTL) entryAllocation.x+=iconWidth+priv->spacing;
		entryAllocation.width-=(iconWidth+priv->spacing);
	}

	/* Set allocation of entry */
	gtk_widget_size_allocate(priv->entry, &entryAllocation, inBaseline);
}

/* Get preferred height of widget */
static void _xfdashboard_edit_box_get_preferred_height(XfdashboardActor *inActor,
														gint inForWidth,
														gint *outMinimumHeight,
														gint *outNaturalHeight)
{
	XfdashboardEditBox			*self;
	XfdashboardEditBoxPrivate	*priv;
	gint						minimumSize, naturalSize;
	GtkRequestedSize			primaryIconSizes;
	GtkRequestedSize			secondaryIconSizes;
	gint						iconWidth, iconHeight;

	g_return_if_fail(XFDASHBOARD_IS_EDIT_BOX(inActor));
	g_return_if_fail(inForWidth>=-1);

	self=XFDASHBOARD_EDIT_BOX(inActor);
	priv=self->priv;
	minimumSize=naturalSize=0;

	/* Get minimum and natural size of entry */
	gtk_widget_measure(priv->entry,
						GTK_ORIENTATION_VERTICAL,
						inForWidth,
						&minimumSize, &naturalSize,
						NULL, NULL);

	/* Determine the icon sizes to request the preferred sizes for */
	_xfdashboard_edit_box_get_requested_icon_sizes(self, priv->primaryImageInfo, minimumSize, naturalSize, &primaryIconSizes);
	_xfdashboard_edit_box_get_requested_icon_sizes(self, priv->secondaryImageInfo, minimumSize, naturalSize, &secondaryIconSizes);

	/* Get sizes of primary icon if visible and determine maximum of sizes */
	if(priv->primaryImageInfo)
	{
		if(_xfdashboard_edit_box_get_preferred_icon_size(self, XFDASHBOARD_ACTOR(priv->primaryIcon), primaryIconSizes.minimum_size, &iconWidth, &iconHeight))
		{
			/* Get maximum of minimum size */
			minimumSize=MAX(minimumSize, iconHeight);
		}

		if(_xfdashboard_edit_box_get_preferred_icon_size(self, XFDASHBOARD_ACTOR(priv->primaryIcon), primaryIconSizes.natural_size, &iconWidth, &iconHeight))
		{
			/* Get maximum of natural size */
			naturalSize=MAX(naturalSize, iconHeight);
		}
	}

	/* Get sizes of secondary icon if visible and determine maximum of sizes */
	if(priv->secondaryImageInfo)
	{
		if(_xfdashboard_edit_box_get_preferred_icon_size(self, XFDASHBOARD_ACTOR(priv->secondaryIcon), secondaryIconSizes.minimum_size, &iconWidth, &iconHeight))
		{
			/* Get maximum of minimum size */
			minimumSize=MAX(minimumSize, iconHeight);
		}

		if(_xfdashboard_edit_box_get_preferred_icon_size(self, XFDASHBOARD_ACTOR(priv->secondaryIcon), secondaryIconSizes.natural_size, &iconWidth, &iconHeight))
		{
			/* Get maximum of natural size */
			naturalSize=MAX(naturalSize, iconHeight);
		}
	}

	/* Store sizes computed */
	if(outMinimumHeight) *outMinimumHeight=minimumSize;
	if(outNaturalHeight) *outNaturalHeight=naturalSize;
}

/* Get preferred width of widget */
static void _xfdashboard_edit_box_get_preferred_width(XfdashboardActor *inActor,
														gint inForHeight,
														gint *outMinimumWidth,
														gint *outNaturalWidth)
{
	XfdashboardEditBox			*self;
	XfdashboardEditBoxPrivate	*priv;
	gint						minimumSize, naturalSize;
	GtkRequestedSize			forHeightSizes;
	GtkRequestedSize			requestedIconSizes;
	gint						iconWidth, iconHeight;

	g_return_if_fail(XFDASHBOARD_IS_EDIT_BOX(inActor));
	g_return_if_fail(inForHeight>=-1);

	self=XFDASHBOARD_EDIT_BOX(inActor);
	priv=self->priv;
	minimumSize=naturalSize=0;

	/* Add sizes of entry to minimum and natural size */
	gtk_widget_measure(priv->entry,
						GTK_ORIENTATION_HORIZONTAL,
						inForHeight,
						&minimumSize, &naturalSize,
						NULL, NULL);

	/* Determine minimum and natural height to determine icon sizes */
	gtk_widget_measure(priv->entry,
						GTK_ORIENTATION_VERTICAL,
						minimumSize,
						&forHeightSizes.minimum_size, NULL,
						NULL, NULL);

	gtk_widget_measure(priv->entry,
						GTK_ORIENTATION_VERTICAL,
						naturalSize,
						NULL, &forHeightSizes.natural_size,
						NULL, NULL);

	/* Add minimum and natural size of primary icon if visible */
	if(priv->primaryImageInfo)
	{
		/* Determine the icon sizes to request the preferred sizes for */
		_xfdashboard_edit_box_get_requested_icon_sizes(self, priv->primaryImageInfo, forHeightSizes.minimum_size, forHeightSizes.natural_size, &requestedIconSizes);

		/* Get and add preferred minimum and natural icon size */
		if(_xfdashboard_edit_box_get_preferred_icon_size(self, XFDASHBOARD_ACTOR(priv->primaryIcon), requestedIconSizes.minimum_size, &iconWidth, &iconHeight))
		{
			/* Add minimum size and spacing */
			minimumSize+=iconWidth+priv->spacing;
		}

		if(_xfdashboard_edit_box_get_preferred_icon_size(self, XFDASHBOARD_ACTOR(priv->primaryIcon), requestedIconSizes.natural_size, &iconWidth, &iconHeight))
		{
			/* Add natural size and spacing */
			naturalSize+=iconWidth+priv->spacing;
		}
	}

	/* Add minimum and natural size of secondary icon if visible */
	if(priv->secondaryImageInfo)
	{
		/* Determine the icon sizes to request the preferred sizes for */
		_xfdashboard_edit_box_get_requested_icon_sizes(self, priv->secondaryImageInfo, forHeightSizes.minimum_size, forHeightSizes.natural_size, &requestedIconSizes);

		/* Get and add preferred minimum and natural icon size */
		if(_xfdashboard_edit_box_get_preferred_icon_size(self, XFDASHBOARD_ACTOR(priv->secondaryIcon), requestedIconSizes.minimum_size, &iconWidth, &iconHeight))
		{
			/* Add minimum size and spacing */
			minimumSize+=iconWidth+priv->spacing;
		}

		if(_xfdashboard_edit_box_get_preferred_icon_size(self, XFDASHBOARD_ACTOR(priv->secondaryIcon), requestedIconSizes.natural_size, &iconWidth, &iconHeight))
		{
			/* Add natural size and spacing */
			naturalSize+=iconWidth+priv->spacing;
		}
	}

	/* Store sizes computed */
	if(outMinimumWidth) *outMinimumWidth=minimumSize;
	if(outNaturalWidth) *outNaturalWidth=naturalSize;
}


/* IMPLEMENTATION: Interface XfdashboardFocusable */

/* Determine if widget can get the focus */
static gboolean _xfdashboard_edit_box_focusable_can_focus(XfdashboardFocusable *inFocusable)
{
	XfdashboardEditBox				*self;
	XfdashboardEditBoxPrivate		*priv;
	XfdashboardFocusableInterface	*selfIface;
	XfdashboardFocusableInterface	*parentIface;

	g_return_val_if_fail(XFDASHBOARD_IS_EDIT_BOX(inFocusable), FALSE);

	self=XFDASHBOARD_EDIT_BOX(inFocusable);
	priv=self->priv;

	/* Check if widget could be focused at all */
	selfIface=XFDASHBOARD_FOCUSABLE_GET_IFACE(inFocusable);
	parentIface=g_type_interface_peek_parent(selfIface);

	if(parentIface && parentIface->can_focus)
	{
		if(!parentIface->can_focus(inFocusable)) return(FALSE);
	}

	/* Check if text box is editable */
	if(!priv->isEditable) return(FALSE);

	/* If we get here, all checks are passed and this widget can be focused */
	return(TRUE);
}

/* Set focus at actor */
static void _xfdashboard_edit_box_focusable_set_focus(XfdashboardFocusable *inFocusable)
{
	XfdashboardEditBox				*self;
	XfdashboardEditBoxPrivate		*priv;
	GtkRoot							*root;

	g_return_if_fail(XFDASHBOARD_IS_EDIT_BOX(inFocusable));

	self=XFDASHBOARD_EDIT_BOX(inFocusable);
	priv=self->priv;

	/* Chain up to set focus to this actor */
	XFDASHBOARD_FOCUSABLE_PARENT_IFACE(inFocusable)->set_focus(inFocusable);

	/* Move input focus to GTK text box but remember which widget has the focus
	 * currently.
	 */
	priv->oldGtkFocus=NULL;

	root=gtk_widget_get_root(GTK_WIDGET(self));
	if(root)
	{
		priv->oldGtkFocus=gtk_root_get_focus(root);
		gtk_root_set_focus(root, priv->entry);
	}
}

/* Actor lost focus */
static void _xfdashboard_edit_box_focusable_unset_focus(XfdashboardFocusable *inFocusable)
{
	XfdashboardEditBox				*self;
	XfdashboardEditBoxPrivate		*priv;
	GtkRoot							*root;

	g_return_if_fail(XFDASHBOARD_IS_EDIT_BOX(inFocusable));

	self=XFDASHBOARD_EDIT_BOX(inFocusable);
	priv=self->priv;

	/* Chain up to unset focus from this actor */
	XFDASHBOARD_FOCUSABLE_PARENT_IFACE(inFocusable)->unset_focus(inFocusable);

	/* Move input focus away from GTK text box */
	root=gtk_widget_get_root(GTK_WIDGET(self));
	if(root)
	{
		gtk_root_set_focus(root, priv->oldGtkFocus);
		priv->oldGtkFocus=NULL;
	}
}

/* Interface initialization
 * Set up default functions
 */
void _xfdashboard_edit_box_focusable_iface_init(XfdashboardFocusableInterface *iface)
{
	iface->can_focus=_xfdashboard_edit_box_focusable_can_focus;
	iface->set_focus=_xfdashboard_edit_box_focusable_set_focus;
	iface->unset_focus=_xfdashboard_edit_box_focusable_unset_focus;
}


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_edit_box_dispose(GObject *inObject)
{
	XfdashboardEditBox			*self=XFDASHBOARD_EDIT_BOX(inObject);
	XfdashboardEditBoxPrivate	*priv=self->priv;

	/* Release our allocated variables */
	if(priv->primaryImageInfo)
	{
		xfdashboard_image_info_unref(priv->primaryImageInfo);
		priv->primaryImageInfo=NULL;
	}

	if(priv->secondaryImageInfo)
	{
		xfdashboard_image_info_unref(priv->secondaryImageInfo);
		priv->secondaryImageInfo=NULL;
	}

	if(priv->textColor)
	{
		g_free(priv->textColor);
		priv->textColor=NULL;
	}

	if(priv->textBackgroundColor)
	{
		g_free(priv->textBackgroundColor);
		priv->textBackgroundColor=NULL;
	}

	if(priv->selectionColor)
	{
		g_free(priv->selectionColor);
		priv->selectionColor=NULL;
	}

	if(priv->selectionBackgroundColor)
	{
		g_free(priv->selectionBackgroundColor);
		priv->selectionBackgroundColor=NULL;
	}

	if(priv->textColorAttrs)
	{
		pango_attr_list_unref(priv->textColorAttrs);
		priv->textColorAttrs=NULL;
	}

	if(priv->selectionColorAttrs)
	{
		pango_attr_list_unref(priv->selectionColorAttrs);
		priv->selectionColorAttrs=NULL;
	}

	if(priv->fontDescription)
	{
		pango_font_description_free(priv->fontDescription);
		priv->fontDescription=NULL;
	}

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_edit_box_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_edit_box_set_property(GObject *inObject,
												guint inPropID,
												const GValue *inValue,
												GParamSpec *inSpec)
{
	XfdashboardEditBox			*self=XFDASHBOARD_EDIT_BOX(inObject);

	switch(inPropID)
	{
		case PROP_EDITABLE:
			xfdashboard_edit_box_set_editable(self, g_value_get_boolean(inValue));
			break;

		case PROP_SPACING:
			xfdashboard_edit_box_set_spacing(self, g_value_get_int(inValue));
			break;

		/* Text properties */
		case PROP_TEXT:
			xfdashboard_edit_box_set_text(self, g_value_get_string(inValue));
			break;

		case PROP_FONT:
			xfdashboard_edit_box_set_font(self, g_value_get_boxed(inValue));
			break;

		case PROP_TEXT_COLOR:
			xfdashboard_edit_box_set_text_color(self,  g_value_get_boxed(inValue));
			break;

		case PROP_TEXT_BACKGROUND_COLOR:
			xfdashboard_edit_box_set_text_background_color(self,  g_value_get_boxed(inValue));
			break;

		case PROP_SELECTION_COLOR:
			xfdashboard_edit_box_set_selection_color(self,  g_value_get_boxed(inValue));
			break;

		case PROP_SELECTION_BACKGROUND_COLOR:
			xfdashboard_edit_box_set_selection_background_color(self,  g_value_get_boxed(inValue));
			break;

		/* Placeholder properties */
		case PROP_PLACEHOLDER:
			xfdashboard_edit_box_set_placeholder(self, g_value_get_string(inValue));
			break;

		/* Icon properties */
		case PROP_ICON_SIZE:
			xfdashboard_edit_box_set_icon_size(self, g_value_get_int(inValue));
			break;

		case PROP_PRIMARY_ICON:
			xfdashboard_edit_box_set_primary_icon(self, xfdashboard_value_get_image_info(inValue));
			break;

		case PROP_PRIMARY_ACTION:
			xfdashboard_edit_box_set_primary_action(self, g_value_get_enum(inValue));
			break;

		case PROP_SECONDARY_ICON:
			xfdashboard_edit_box_set_secondary_icon(self, xfdashboard_value_get_image_info(inValue));
			break;

		case PROP_SECONDARY_ACTION:
			xfdashboard_edit_box_set_secondary_action(self, g_value_get_enum(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_edit_box_get_property(GObject *inObject,
												guint inPropID,
												GValue *outValue,
												GParamSpec *inSpec)
{
	XfdashboardEditBox				*self=XFDASHBOARD_EDIT_BOX(inObject);
	XfdashboardEditBoxPrivate		*priv=self->priv;

	switch(inPropID)
	{
		case PROP_EDITABLE:
			g_value_set_boolean(outValue, priv->isEditable);
			break;

		case PROP_SPACING:
			g_value_set_int(outValue, priv->spacing);
			break;

		/* Text properties */
		case PROP_TEXT:
			g_value_set_string(outValue, xfdashboard_edit_box_get_text(self));
			break;

		case PROP_FONT:
			g_value_set_boxed(outValue, priv->fontDescription);
			break;

		case PROP_TEXT_COLOR:
			g_value_set_boxed(outValue, priv->textColor);
			break;

		case PROP_TEXT_BACKGROUND_COLOR:
			g_value_set_boxed(outValue, priv->textBackgroundColor);
			break;

		case PROP_SELECTION_COLOR:
			g_value_set_boxed(outValue, priv->selectionColor);
			break;

		case PROP_SELECTION_BACKGROUND_COLOR:
			g_value_set_boxed(outValue, priv->selectionBackgroundColor);
			break;

		/* Placeholder properties */
		case PROP_PLACEHOLDER:
			g_value_set_string(outValue, xfdashboard_edit_box_get_placeholder(self));
			break;

		case PROP_PLACEHOLDER_SET:
			g_value_set_boolean(outValue, xfdashboard_edit_box_is_placeholder_set(self));
			break;

		/* Icon properties */
		case PROP_ICON_SIZE:
			g_value_set_int(outValue, priv->iconSize);
			break;

		case PROP_PRIMARY_ICON:
			xfdashboard_value_set_image_info(outValue, priv->primaryImageInfo);
			break;

		case PROP_PRIMARY_ACTION:
			g_value_set_enum(outValue, priv->primaryAction);
			break;

		case PROP_SECONDARY_ICON:
			xfdashboard_value_set_image_info(outValue, priv->secondaryImageInfo);
			break;

		case PROP_SECONDARY_ACTION:
			g_value_set_enum(outValue, priv->secondaryAction);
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
static void xfdashboard_edit_box_class_init(XfdashboardEditBoxClass *klass)
{
	XfdashboardActorClass		*actorClass=XFDASHBOARD_ACTOR_CLASS(klass);
	GObjectClass				*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	actorClass->get_preferred_width=_xfdashboard_edit_box_get_preferred_width;
	actorClass->get_preferred_height=_xfdashboard_edit_box_get_preferred_height;
	actorClass->allocate=_xfdashboard_edit_box_allocate;

	gobjectClass->dispose=_xfdashboard_edit_box_dispose;
	gobjectClass->set_property=_xfdashboard_edit_box_set_property;
	gobjectClass->get_property=_xfdashboard_edit_box_get_property;

	/* Define properties */
	/**
	 * XfdashboardEditBox:editable:
	 *
	 * Whether the contents of text box can be edited.
	 */
	XfdashboardEditBoxProperties[PROP_EDITABLE]=
		g_param_spec_boolean("editable",
								"Editable",
								"Whether the contents can be edited",
								FALSE,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardEditBox:spacing:
	 *
	 * The space in pixels between entry and icon. It will only applied if any
	 * icon is visible.
	 */
	XfdashboardEditBoxProperties[PROP_SPACING]=
		g_param_spec_int("spacing",
							"Spacing",
							"Spacing between entry and icon",
							0, G_MAXINT,
							0,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_CONSTRUCT);

	/**
	 * XfdashboardEditBox:font:
	 *
	 * The font to use explicitely at text box.
	 */
	XfdashboardEditBoxProperties[PROP_FONT]=
		g_param_spec_boxed("font",
							"Font",
							"Font of text box",
							PANGO_TYPE_FONT_DESCRIPTION,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardEditBox:text:
	 *
	 * The text of text box.
	 */
	XfdashboardEditBoxProperties[PROP_TEXT]=
		g_param_spec_string("text",
							"Text",
							"Text of text box",
							N_(""),
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardEditBox:text-color:
	 *
	 * The foreground color of text box.
	 */
	XfdashboardEditBoxProperties[PROP_TEXT_COLOR]=
		xfdashboard_param_spec_rgba("text-color",
									"Text color",
									"Foreground color of text in text box",
									&_xfdashboard_edit_box_default_text_foreground_color,
									G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardEditBox:text-background-color:
	 *
	 * The background color of text box.
	 */
	XfdashboardEditBoxProperties[PROP_TEXT_BACKGROUND_COLOR]=
		xfdashboard_param_spec_rgba("text-background-color",
									"Text background color",
									"Background color of text in text box",
									&_xfdashboard_edit_box_default_text_background_color,
									G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardEditBox:selection-color:
	 *
	 * The foreground color of selected text portion at text box.
	 */
	XfdashboardEditBoxProperties[PROP_SELECTION_COLOR]=
		xfdashboard_param_spec_rgba("selection-color",
									"Selection color",
									"Foreground color of selected text portion at text box",
									&_xfdashboard_edit_box_default_selection_foreground_color,
									G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardEditBox:selection-background-color:
	 *
	 * The background color of selected text portion at text box.
	 */
	XfdashboardEditBoxProperties[PROP_SELECTION_BACKGROUND_COLOR]=
		xfdashboard_param_spec_rgba("selection-background-color",
									"Selection background color",
									"Background color of selected text portion at text box",
									&_xfdashboard_edit_box_default_selection_background_color,
									G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardEditBox:placeholder:
	 *
	 * The text that will be displayed in the text box when it is empty and
	 * unfocused.
	 */
	XfdashboardEditBoxProperties[PROP_PLACEHOLDER]=
		g_param_spec_string("placeholder",
							"Placeholder",
							"A placeholder or hint text shown if text box is empty",
							NULL,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardEditBox:placeholder-set:
	 *
	 * A flag indicating if a placeholder was set.
	 */
	XfdashboardEditBoxProperties[PROP_PLACEHOLDER_SET]=
		g_param_spec_boolean("placeholder-set",
								"Placeholder set",
								"Flag indicating if a placeholder was set",
								FALSE,
								G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardEditBox:icon-size:
	 *
	 * The size in pixels of primary and secondard icon.
	 * 
	 * If -1 is passed as icon size at @inIconSize, these icons will be kept at
	 * its original size. Icons of type %XFDASHBOARD_IMAGE_INFO_TYPE_ICON will
	 * be scaled to widget's height instead.
	 *
	 * If 0 is passed as icon size at @inIconSize, these icons will be scale to
	 * widget's height.
	 */
	XfdashboardEditBoxProperties[PROP_ICON_SIZE]=
		g_param_spec_int("icon-size",
							"Icon size",
							"Size of primary and secondary icon",
							-1, G_MAXINT,
							0,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardEditBox:primary-icon:
	 *
	 * The image info used to load and to display as primary icon of text box.
	 */
	XfdashboardEditBoxProperties[PROP_PRIMARY_ICON]=
		xfdashboard_param_spec_image_info("primary-icon",
											"Primary icon",
											"The image info for the primary icon shown left of text box",
											G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardEditBox:primary-action:
	 *
	 * The action to perform when primary icon of text box is clicked.
	 */
	XfdashboardEditBoxProperties[PROP_PRIMARY_ACTION]=
		g_param_spec_enum("primary-action",
							"Primary action",
							"The action to perform when primary icon is clicked",
							XFDASHBOARD_TYPE_EDIT_BOX_ACTION,
							XFDASHBOARD_EDIT_BOX_ACTION_NONE,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardEditBox:secondary-icon:
	 *
	 * The image info used to load and to display as secondary icon of text box.
	 */
	XfdashboardEditBoxProperties[PROP_SECONDARY_ICON]=
		xfdashboard_param_spec_image_info("secondary-icon",
											"Secondary icon",
											"The image info for the secondary icon shown right of text box",
											G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardEditBox:secondary-action:
	 *
	 * The action to perform when secondary icon of text box is clicked.
	 */
	XfdashboardEditBoxProperties[PROP_SECONDARY_ACTION]=
		g_param_spec_enum("secondary-action",
							"Secondary action",
							"The action to perform when secondary icon is clicked",
							XFDASHBOARD_TYPE_EDIT_BOX_ACTION,
							XFDASHBOARD_EDIT_BOX_ACTION_CLEAR_TEXT,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardEditBoxProperties);

	/* Define stylable properties */
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardEditBoxProperties[PROP_EDITABLE]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardEditBoxProperties[PROP_SPACING]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardEditBoxProperties[PROP_FONT]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardEditBoxProperties[PROP_TEXT_COLOR]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardEditBoxProperties[PROP_TEXT_BACKGROUND_COLOR]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardEditBoxProperties[PROP_SELECTION_COLOR]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardEditBoxProperties[PROP_SELECTION_BACKGROUND_COLOR]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardEditBoxProperties[PROP_PLACEHOLDER]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardEditBoxProperties[PROP_ICON_SIZE]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardEditBoxProperties[PROP_PRIMARY_ICON]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardEditBoxProperties[PROP_PRIMARY_ACTION]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardEditBoxProperties[PROP_SECONDARY_ICON]);
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardEditBoxProperties[PROP_SECONDARY_ACTION]);

	/* Define signals */
	/**
	 * XfdashboardEditBox::changed:
	 * @self: The #XfdashboardEditBox sending this signal
	 *
	 * Emitted whenever the contents of @self has changed
	 */
	XfdashboardEditBoxSignals[SIGNAL_CHANGED]=
		g_signal_new("changed",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardEditBoxClass, changed),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);

	/**
	 * XfdashboardEditBox::primary-icon-clicked:
	 * @self: The #XfdashboardEditBox sending this signal
	 *
	 * Emitted when a single click or a short single touch happened on the
	 * primary icon.
	 */
	XfdashboardEditBoxSignals[SIGNAL_PRIMARY_ICON_CLICKED]=
		g_signal_new("primary-icon-clicked",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardEditBoxClass, primary_icon_clicked),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);

	/**
	 * XfdashboardEditBox::secondary-icon-clicked:
	 * @self: The #XfdashboardEditBox sending this signal
	 *
	 * Emitted when a single click or a short single touch happened on the
	 * secondary icon.
	 */
	XfdashboardEditBoxSignals[SIGNAL_SECONDARY_ICON_CLICKED]=
		g_signal_new("secondary-icon-clicked",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardEditBoxClass, secondary_icon_clicked),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);
}

/* Object initialization
 * Create private structure and set up default values
 */
static void xfdashboard_edit_box_init(XfdashboardEditBox *self)
{
	XfdashboardEditBoxPrivate	*priv;
	XfdashboardAction			*action;

	priv=self->priv=xfdashboard_edit_box_get_instance_private(self);

	/* Set up default values */
	priv->isEditable=FALSE;
	priv->spacing=0;
	priv->iconSize=0;
	priv->primaryImageInfo=NULL;
	priv->primaryAction=XFDASHBOARD_EDIT_BOX_ACTION_NONE;
	priv->secondaryImageInfo=NULL;
	priv->secondaryAction=XFDASHBOARD_EDIT_BOX_ACTION_CLEAR_TEXT;
	priv->fontDescription=NULL;
	priv->textColor=gdk_rgba_copy(&_xfdashboard_edit_box_default_text_foreground_color);
	priv->textBackgroundColor=gdk_rgba_copy(&_xfdashboard_edit_box_default_text_background_color);
	priv->selectionColor=gdk_rgba_copy(&_xfdashboard_edit_box_default_selection_foreground_color);
	priv->selectionBackgroundColor=gdk_rgba_copy(&_xfdashboard_edit_box_default_selection_background_color);
	priv->textColorAttrs=_xfdashboard_edit_box_create_pango_color_attrs(priv->textColor, priv->textBackgroundColor);
	priv->selectionColorAttrs=_xfdashboard_edit_box_create_pango_color_attrs(priv->selectionColor, priv->selectionBackgroundColor);
	priv->oldGtkFocus=NULL;

	/* Set up this widget */
	xfdashboard_actor_set_request_mode(XFDASHBOARD_ACTOR(self), GTK_SIZE_REQUEST_HEIGHT_FOR_WIDTH);
	gtk_widget_set_sensitive(GTK_WIDGET(self), TRUE);

	action=xfdashboard_click_action_new();
	xfdashboard_click_action_set_capture(XFDASHBOARD_CLICK_ACTION(action), TRUE);
	xfdashboard_actor_add_action(XFDASHBOARD_ACTOR(self), action);
	g_signal_connect_swapped(action,
								"clicked",
								G_CALLBACK(_xfdashboard_edit_box_on_entry_clicked),
								self);

	/* Set up entry widget. Usually all widgets cannot be focused and are not
	 * focusable. But it is important that the entry (text box) at also not
	 * focuable by a click because this is catched by our action above.
	 */
	priv->entry=gtk_text_new();
	gtk_widget_set_sensitive(priv->entry, TRUE);
	gtk_editable_set_editable(GTK_EDITABLE(priv->entry), priv->isEditable);
	gtk_text_set_input_hints(GTK_TEXT(priv->entry), GTK_INPUT_HINT_NO_EMOJI);
	xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), priv->entry);
	g_signal_connect_swapped(priv->entry,
								"changed",
								G_CALLBACK(_xfdashboard_edit_box_on_text_changed),
								self);
	g_signal_connect_swapped(priv->entry,
								"notify::selection-bound",
								G_CALLBACK(_xfdashboard_edit_box_on_selection_changed),
								self);
	g_signal_connect_swapped(priv->entry,
								"notify::cursor-position",
								G_CALLBACK(_xfdashboard_edit_box_on_cursor_position_changed),
								self);

	/* Set up primary icon widget */
	priv->primaryIcon=xfdashboard_actor_new();
	gtk_widget_set_visible(GTK_WIDGET(priv->primaryIcon), FALSE);
	xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), priv->primaryIcon);

	action=xfdashboard_click_action_new();
	xfdashboard_actor_add_action(XFDASHBOARD_ACTOR(priv->primaryIcon), action);
	g_signal_connect_swapped(action,
								"clicked",
								G_CALLBACK(_xfdashboard_edit_box_on_primary_icon_clicked),
								self);

	/* Set up secondary icon widget */
	priv->secondaryIcon=xfdashboard_actor_new();
	gtk_widget_set_visible(GTK_WIDGET(priv->secondaryIcon), FALSE);
	xfdashboard_actor_add_child(XFDASHBOARD_ACTOR(self), priv->secondaryIcon);

	action=xfdashboard_click_action_new();
	xfdashboard_actor_add_action(XFDASHBOARD_ACTOR(priv->secondaryIcon), action);
	g_signal_connect_swapped(action,
								"clicked",
								G_CALLBACK(_xfdashboard_edit_box_on_secondary_icon_clicked),
								self);

	_xfdashboard_edit_box_on_text_changed(self, NULL);
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_edit_box_new:
 *
 * Creates a new empty text box.
 *
 * Returns: (transfer full): A newly #XfdashboardEditBox
 */
GtkWidget* xfdashboard_edit_box_new(void)
{
	return(g_object_new(XFDASHBOARD_TYPE_EDIT_BOX, NULL));
}

/**
 * xfdashboard_edit_box_get_editable:
 * @self: A #XfdashboardEditBox
 *
 * Retrieves whether the contents of text box at @self is editable
 *
 * Returns: %TRUE if contents is editable, otherwise %FALSE
 */
gboolean xfdashboard_edit_box_get_editable(XfdashboardEditBox *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_EDIT_BOX(self), FALSE);

	return(self->priv->isEditable);
}

/**
 * xfdashboard_edit_box_set_editable:
 * @self: A #XfdashboardEditBox
 * @isEditable: %TRUE if contents should be editable or %FALSE if not
 *
 * If @isEditable is %TRUE, the contents of text box at @self will be editable.
 * If @isEditable is %FALSE, the contents will be read-only.
 */
void xfdashboard_edit_box_set_editable(XfdashboardEditBox *self, gboolean isEditable)
{
	XfdashboardEditBoxPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_EDIT_BOX(self));

	priv=self->priv;

	/* Set value if changed */
	if(priv->isEditable!=isEditable)
	{
		/* Set value */
		priv->isEditable=isEditable;

		/* Set up text widget */
		gtk_editable_set_editable(GTK_EDITABLE(priv->entry), priv->isEditable);

		if(priv->isEditable) xfdashboard_stylable_add_class(XFDASHBOARD_STYLABLE(self), "editable");
			else xfdashboard_stylable_remove_class(XFDASHBOARD_STYLABLE(self), "editable");

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardEditBoxProperties[PROP_EDITABLE]);
	}
}

/**
 * xfdashboard_edit_box_get_spacing:
 * @self: A #XfdashboardEditBox
 *
 * Gets the spacing in pixels at @self between icons and entry.
 *
 * Returns: The spacing between icons and entry
 */
gint xfdashboard_edit_box_get_spacing(XfdashboardEditBox *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_EDIT_BOX(self), 0);

	return(self->priv->spacing);
}

/**
 * xfdashboard_edit_box_set_spacing:
 * @self: A #XfdashboardEditBox
 * @inSpacing: The spacing between label and icon in pixels
 *
 * Sets the spacing @inSpacing in pixels at @self used between icons and entry.
 */
void xfdashboard_edit_box_set_spacing(XfdashboardEditBox *self, const gint inSpacing)
{
	XfdashboardEditBoxPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_EDIT_BOX(self));
	g_return_if_fail(inSpacing>=0);

	priv=self->priv;

	/* Set value if changed */
	if(priv->spacing!=inSpacing)
	{
		/* Set value */
		priv->spacing=inSpacing;

		/* Queue a relayout */
		xfdashboard_actor_queue_resize(GTK_WIDGET(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardEditBoxProperties[PROP_SPACING]);
	}
}

/**
 * xfdashboard_edit_box_get_text:
 * @self: A #XfdashboardEditBox
 *
 * Gets the text of text box at @self.
 *
 * Returns: The text of text box
 */
const gchar* xfdashboard_edit_box_get_text(XfdashboardEditBox *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_EDIT_BOX(self), NULL);

	return(gtk_editable_get_text(GTK_EDITABLE(self->priv->entry)));
}

/**
 * xfdashboard_edit_box_set_text:
 * @self: A #XfdashboardEditBox
 * @inText: The text to set at text box
 *
 * Sets the text at text box at @self to the text at @inText.
 */
void xfdashboard_edit_box_set_text(XfdashboardEditBox *self, const gchar *inText)
{
	XfdashboardEditBoxPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_EDIT_BOX(self));
	g_return_if_fail(inText);

	priv=self->priv;

	/* Set value if changed */
	if(g_strcmp0(gtk_editable_get_text(GTK_EDITABLE(priv->entry)), inText)!=0)
	{
		/* Set value */
		gtk_editable_set_text(GTK_EDITABLE(priv->entry), inText);

		/* Update style of text box by calling callback function for change */
		_xfdashboard_edit_box_on_text_changed(self, NULL);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardEditBoxProperties[PROP_TEXT]);
	}
}

/**
 * xfdashboard_edit_box_set_text_va:
 * @self: A #XfdashboardEditBox
 * @inFormat: A standard printf() format string for text
 * @...: The parameters to insert into the format string
 *
 * Sets the text of text box at @self with the formatted text as specified in
 * @inFormat and the parameters.
 */
void xfdashboard_edit_box_set_text_va(XfdashboardEditBox *self, const gchar *inFormat, ...)
{
	gchar		*text;
	va_list		args;

	g_return_if_fail(XFDASHBOARD_IS_EDIT_BOX(self));
	g_return_if_fail(inFormat);

	/* Build formatted text to set */
	va_start(args, inFormat);
	text=g_strdup_vprintf(inFormat, args);
	va_end(args);

	/* Set formatted text */
	xfdashboard_edit_box_set_text(self, text);

	/* Release allocated resources */
	g_free(text);
}

/**
 * xfdashboard_edit_box_is_empty:
 * @self: A #XfdashboardEditBox
 *
 * Retrieves whether the contents of text box at @self is empty. If the contents
 * is empty, a placeholder will be displayed to the user if any was set with
 * xfdashboard_edit_box_set_placeholder() function family.
 *
 * Returns: %TRUE if contents is empty or %FALSE if not
 */
gboolean xfdashboard_edit_box_is_empty(XfdashboardEditBox *self)
{
	const gchar					*text;

	g_return_val_if_fail(XFDASHBOARD_IS_EDIT_BOX(self), TRUE);

	text=gtk_editable_get_text(GTK_EDITABLE(self->priv->entry));

	return((text && *text) ? FALSE : TRUE);
}

/**
 * xfdashboard_edit_box_get_font:
 * @self: A #XfdashboardEditBox
 *
 * Gets the explicitely set font of text box at @self.
 *
 * Returns: (nullable): The font of type #PangoFontDescription explicitely set
 *   at text box or %NULL if the default font is used.
 */
PangoFontDescription* xfdashboard_edit_box_get_font(XfdashboardEditBox *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_EDIT_BOX(self), NULL);

	return(self->priv->fontDescription);
}

/**
 * xfdashboard_label_set_font:
 * @self: A #XfdashboardEditBox
 * @inFontDescription: The font description
 *
 * Set the font of label at @self to the font description at @inFontDescription.
 * If @inFontDescription is %NULL, the default font will be used.
 */
void xfdashboard_edit_box_set_font(XfdashboardEditBox *self, PangoFontDescription *inFontDescription)
{
	XfdashboardEditBoxPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_EDIT_BOX(self));

	priv=self->priv;

	/* Set value if changed */
	if(priv->fontDescription!=inFontDescription ||
		(inFontDescription &&
			priv->fontDescription &&
			!pango_font_description_equal(inFontDescription, priv->fontDescription)))
	{
		/* Set value */
		if(priv->fontDescription)
		{
			pango_font_description_free(priv->fontDescription);
			priv->fontDescription=NULL;
		}

		if(inFontDescription)
		{
			priv->fontDescription=pango_font_description_copy(inFontDescription);
		}

		/* Update attributes at text widget to apply new color attribute lists
		 * and to queue a redraw of actor.
		 */
		_xfdashboard_edit_box_update_pango_attrs(self);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardEditBoxProperties[PROP_FONT]);
	}
}

/**
 * xfdashboard_edit_box_get_text_color:
 * @self: A #XfdashboardEditBox
 *
 * Gets the foreground color of text box at @self.
 *
 * Returns: The foreground color of text box
 */
const GdkRGBA* xfdashboard_edit_box_get_text_color(XfdashboardEditBox *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_EDIT_BOX(self), NULL);

	return(self->priv->textColor);
}

/**
 * xfdashboard_edit_box_set_text_color:
 * @self: A #XfdashboardEditBox
 * @inColor: The foreground color to set
 *
 * Set the foreground color of text box at @self to @inColor.
 */
void xfdashboard_edit_box_set_text_color(XfdashboardEditBox *self, const GdkRGBA *inColor)
{
	XfdashboardEditBoxPrivate		*priv;
	PangoAttrList					*newColorAttrList;

	g_return_if_fail(XFDASHBOARD_IS_EDIT_BOX(self));
	g_return_if_fail(inColor);

	priv=self->priv;

	/* Set value if changed */
	if(!priv->textColor ||
		!gdk_rgba_equal(inColor, priv->textColor))
	{
		/* Set value */
		if(priv->textColor) gdk_rgba_free(priv->textColor);
		priv->textColor=gdk_rgba_copy(inColor);

		/* Update text color attributes list  */
		newColorAttrList=_xfdashboard_edit_box_create_pango_color_attrs(priv->textColor, priv->textBackgroundColor);
		if(newColorAttrList)
		{
			/* Replace old text color attributes list with new one */
			if(priv->textColorAttrs) pango_attr_list_unref(priv->textColorAttrs);
			priv->textColorAttrs=newColorAttrList;
		}

		/* Update attributes at text widget to apply new color attribute lists
		 * and to queue a redraw of actor.
		 */
		_xfdashboard_edit_box_update_pango_attrs(self);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardEditBoxProperties[PROP_TEXT_COLOR]);
	}
}

/**
 * xfdashboard_edit_box_get_text_background_color:
 * @self: A #XfdashboardEditBox
 *
 * Gets the background color of text box at @self.
 *
 * Returns: The background color of text box
 */
const GdkRGBA* xfdashboard_edit_box_get_text_background_color(XfdashboardEditBox *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_EDIT_BOX(self), NULL);

	return(self->priv->textBackgroundColor);
}

/**
 * xfdashboard_edit_box_set_text_background_color:
 * @self: A #XfdashboardEditBox
 * @inColor: The background color to set
 *
 * Set the background color of text box at @self to @inColor.
 */
void xfdashboard_edit_box_set_text_background_color(XfdashboardEditBox *self, const GdkRGBA *inColor)
{
	XfdashboardEditBoxPrivate		*priv;
	PangoAttrList					*newColorAttrList;

	g_return_if_fail(XFDASHBOARD_IS_EDIT_BOX(self));
	g_return_if_fail(inColor);

	priv=self->priv;

	/* Set value if changed */
	if(!priv->textBackgroundColor ||
		!gdk_rgba_equal(inColor, priv->textBackgroundColor))
	{
		/* Set value */
		if(priv->textBackgroundColor) gdk_rgba_free(priv->textBackgroundColor);
		priv->textBackgroundColor=gdk_rgba_copy(inColor);

		/* Update text color attributes list  */
		newColorAttrList=_xfdashboard_edit_box_create_pango_color_attrs(priv->textColor, priv->textBackgroundColor);
		if(newColorAttrList)
		{
			/* Replace old text color attributes list with new one */
			if(priv->textColorAttrs) pango_attr_list_unref(priv->textColorAttrs);
			priv->textColorAttrs=newColorAttrList;
		}

		/* Update attributes at text widget to apply new color attribute lists
		 * and to queue a redraw of actor.
		 */
		_xfdashboard_edit_box_update_pango_attrs(self);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardEditBoxProperties[PROP_TEXT_BACKGROUND_COLOR]);
	}
}

/**
 * xfdashboard_edit_box_get_selection_color:
 * @self: A #XfdashboardEditBox
 *
 * Gets the foreground color for selected text portion of text box at @self.
 *
 * Returns: The foreground color for selected text portion of text box
 */
const GdkRGBA* xfdashboard_edit_box_get_selection_color(XfdashboardEditBox *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_EDIT_BOX(self), NULL);

	return(self->priv->selectionColor);
}

/**
 * xfdashboard_edit_box_set_selection_color:
 * @self: A #XfdashboardEditBox
 * @inColor: The foreground color for selected text portion to set
 *
 * Set the foreground color for selected text portion of text box at @self
 * to @inColor.
 */
void xfdashboard_edit_box_set_selection_color(XfdashboardEditBox *self, const GdkRGBA *inColor)
{
	XfdashboardEditBoxPrivate		*priv;
	PangoAttrList					*newColorAttrList;

	g_return_if_fail(XFDASHBOARD_IS_EDIT_BOX(self));
	g_return_if_fail(inColor);

	priv=self->priv;

	/* Set value if changed */
	if(!priv->selectionColor ||
		!gdk_rgba_equal(inColor, priv->selectionColor))
	{
		/* Set value */
		if(priv->selectionColor) gdk_rgba_free(priv->selectionColor);
		priv->selectionColor=gdk_rgba_copy(inColor);

		/* Update selection color attributes list */
		newColorAttrList=_xfdashboard_edit_box_create_pango_color_attrs(priv->selectionColor, priv->selectionBackgroundColor);
		if(newColorAttrList)
		{
			/* Replace old text color attributes list with new one */
			if(priv->selectionColorAttrs) pango_attr_list_unref(priv->selectionColorAttrs);
			priv->selectionColorAttrs=newColorAttrList;
		}

		/* Update attributes at text widget to apply new color attribute lists
		 * and to queue a redraw of actor.
		 */
		_xfdashboard_edit_box_update_pango_attrs(self);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardEditBoxProperties[PROP_SELECTION_COLOR]);
	}
}

/**
 * xfdashboard_edit_box_get_selection_background_color:
 * @self: A #XfdashboardEditBox
 *
 * Gets the background color for selected text portion of text box at @self.
 *
 * Returns: The background color for selected text portion of text box
 */
const GdkRGBA* xfdashboard_edit_box_get_selection_background_color(XfdashboardEditBox *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_EDIT_BOX(self), NULL);

	return(self->priv->selectionBackgroundColor);
}

/**
 * xfdashboard_edit_box_set_selection_background_color:
 * @self: A #XfdashboardEditBox
 * @inColor: The background color for selected text portion to set
 *
 * Set the background color for selected text portion of text box at @self
 * to @inColor.
 */
void xfdashboard_edit_box_set_selection_background_color(XfdashboardEditBox *self, const GdkRGBA *inColor)
{
	XfdashboardEditBoxPrivate		*priv;
	PangoAttrList					*newColorAttrList;

	g_return_if_fail(XFDASHBOARD_IS_EDIT_BOX(self));
	g_return_if_fail(inColor);

	priv=self->priv;

	/* Set value if changed */
	if(!priv->selectionBackgroundColor ||
		!gdk_rgba_equal(inColor, priv->selectionBackgroundColor))
	{
		/* Set value */
		if(priv->selectionBackgroundColor) gdk_rgba_free(priv->selectionBackgroundColor);
		priv->selectionBackgroundColor=gdk_rgba_copy(inColor);

		/* Update text color attributes list  */
		newColorAttrList=_xfdashboard_edit_box_create_pango_color_attrs(priv->selectionColor, priv->selectionBackgroundColor);
		if(newColorAttrList)
		{
			/* Replace old text color attributes list with new one */
			if(priv->selectionColorAttrs) pango_attr_list_unref(priv->selectionColorAttrs);
			priv->selectionColorAttrs=newColorAttrList;
		}

		/* Update attributes at text widget to apply new color attribute lists
		 * and to queue a redraw of actor.
		 */
		_xfdashboard_edit_box_update_pango_attrs(self);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardEditBoxProperties[PROP_SELECTION_BACKGROUND_COLOR]);
	}
}

/**
 * xfdashboard_edit_box_is_placeholder_set:
 * @self: A #XfdashboardEditBox
 *
 * Retrieves whether a placeholder was set at text box at @self. The placeholder
 * will be displayed to the user if the contents of text box is empty.
 *
 * Returns: %TRUE if a placeholder was set or %FALSE if not
 */
gboolean xfdashboard_edit_box_is_placeholder_set(XfdashboardEditBox *self)
{
	XfdashboardEditBoxPrivate	*priv;
	const gchar					*placeholder;

	g_return_val_if_fail(XFDASHBOARD_IS_EDIT_BOX(self), FALSE);

	priv=self->priv;

	/* Get placeholder text of entry */
	placeholder=gtk_text_get_placeholder_text(GTK_TEXT(priv->entry));

	return((placeholder && *placeholder) ? TRUE : FALSE);
}

/**
 * xfdashboard_edit_box_get_placeholder:
 * @self: A #XfdashboardEditBox
 *
 * Gets the placeholder set at text box at @self.
 *
 * Returns: The placeholder of text box or %NULL if no one was set
 */
const gchar* xfdashboard_edit_box_get_placeholder(XfdashboardEditBox *self)
{
	XfdashboardEditBoxPrivate	*priv;
	const gchar					*placeholder;

	g_return_val_if_fail(XFDASHBOARD_IS_EDIT_BOX(self), NULL);

	priv=self->priv;

	/* Get placeholder text of entry */
	placeholder=gtk_text_get_placeholder_text(GTK_TEXT(priv->entry));

	return(placeholder);
}

/**
 * xfdashboard_edit_box_set_placeholder:
 * @self: A #XfdashboardEditBox
 * @inText: The text to set as placeholder
 *
 * Sets the placeholder of text box at @self to @inText. If @inText is %NULL any
 * placeholder will be cleared and unset.
 */
void xfdashboard_edit_box_set_placeholder(XfdashboardEditBox *self, const gchar *inText)
{
	XfdashboardEditBoxPrivate	*priv;
	gboolean					oldPlaceholderSet;
	gboolean					newPlaceholderSet;
	gboolean					needUpdate;

	g_return_if_fail(XFDASHBOARD_IS_EDIT_BOX(self));

	priv=self->priv;
	newPlaceholderSet=FALSE;
	needUpdate=FALSE;

	/* Freeze notification */
	g_object_freeze_notify(G_OBJECT(self));

	/* Get current flag if placeholder is set */
	oldPlaceholderSet=xfdashboard_edit_box_is_placeholder_set(self);

	/* Set value if changed */
	if(g_strcmp0(xfdashboard_edit_box_get_placeholder(self), inText)!=0)
	{
		/* Set value */
		gtk_text_set_placeholder_text(GTK_TEXT(priv->entry), inText);

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardEditBoxProperties[PROP_PLACEHOLDER]);

		/* Set flag that we have to update style of text box */
		needUpdate=TRUE;
	}

	/* Check if a placeholder was set and if read-only property changes.
	 * Note: NULL string will unset "hint-text-set" property (set to FALSE)
	 */
	if(inText) newPlaceholderSet=TRUE;
	if(newPlaceholderSet!=oldPlaceholderSet)
	{
		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardEditBoxProperties[PROP_PLACEHOLDER_SET]);

		/* Set flag that we have to update style of text box */
		needUpdate=TRUE;
	}

	/* Update style of text box by calling callback function for text changed,
	 * if needed.
	 */
	if(needUpdate) _xfdashboard_edit_box_on_text_changed(self, NULL);

	/* Thaw notification */
	g_object_thaw_notify(G_OBJECT(self));
}

/**
 * xfdashboard_edit_box_set_placeholder_va:
 * @self: A #XfdashboardEditBox
 * @inFormat: A standard printf() format string for placeholder
 * @...: The parameters to insert into the format string
 *
 * Sets the placeholder of text box at @self with the formatted text as
 * specified in @inFormat and the parameters.
 */
void xfdashboard_edit_box_set_placeholder_va(XfdashboardEditBox *self, const gchar *inFormat, ...)
{
	gchar						*text;
	va_list						args;

	g_return_if_fail(XFDASHBOARD_IS_EDIT_BOX(self));

	/* Build formatted text to set */
	va_start(args, inFormat);
	text=g_strdup_vprintf(inFormat, args);
	va_end(args);

	/* Set formatted text */
	xfdashboard_edit_box_set_placeholder(self, text);

	/* Release allocated resources */
	g_free(text);
}

/**
 * xfdashboard_edit_box_get_icon_size:
 * @self: A #XfdashboardEditBox
 *
 * Gets size of icons in pixels of text bos at @self.
 *
 * Returns: The size of icon or -1 if size is kept in sync with widget height
 */
gint xfdashboard_edit_box_get_icon_size(XfdashboardEditBox *self)
{
	XfdashboardEditBoxPrivate	*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_EDIT_BOX(self), 0);

	priv=self->priv;

	return(priv->iconSize);
}

/**
 * xfdashboard_edit_box_set_icon_size:
 * @self: A #XfdashboardEditBox
 * @inIconSize: The size of icons in pixels or -1 to sync with widget height
 *
 * Sets size of icons of text box at @self to @inIconSize pixels.
 *
 * If -1 is passed as icon size at @inIconSize, the icon will be kept at its
 * original size. Icons of type %XFDASHBOARD_IMAGE_INFO_TYPE_ICON will be scaled
 * to widget's height instead.
 *
 * If 0 is passed as icon size at @inIconSize, the icon will be scale to
 * widget's height.
 */
void xfdashboard_edit_box_set_icon_size(XfdashboardEditBox *self, const gint inIconSize)
{
	XfdashboardEditBoxPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_EDIT_BOX(self));
	g_return_if_fail(inIconSize==-1 || inIconSize>0);

	priv=self->priv;

	/* Set value if changed */
	if(priv->iconSize!=inIconSize)
	{
		/* Set value */
		priv->iconSize=inIconSize;

		/* Queue a relayout */
		xfdashboard_actor_queue_resize(GTK_WIDGET(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardEditBoxProperties[PROP_ICON_SIZE]);
	}
}

/**
 * xfdashboard_edit_box_get_primary_icon:
 * @self: A #XfdashboardEditBox
 * 
 * Gets image info of primary icon at @self.
 *
 * Returns: (nullable): The image info of type #XfdashboardImageInfo of primary
 *   icon or %NULL if no icon should be set.
 */
XfdashboardImageInfo* xfdashboard_edit_box_get_primary_icon(XfdashboardEditBox *self)
{
	XfdashboardEditBoxPrivate	*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_EDIT_BOX(self), NULL);

	priv=self->priv;

	return(priv->primaryImageInfo);
}

/**
 * xfdashboard_edit_box_set_primary_icon:
 * @self: A #XfdashboardEditBox
 * @inImageInfo: A #XfdashboardImageInfo for primary icon
 *
 * Sets the primary icon at @self from image info at @inImageInfo and will
 * display the primary icon.
 *
 * If @inImageInfo is %NULL or its type is %XFDASHBOARD_IMAGE_INFO_TYPE_NONE,
 * the requested icon will be cleared and no icon will be displayed.
 */
void xfdashboard_edit_box_set_primary_icon(XfdashboardEditBox *self,
											XfdashboardImageInfo *inImageInfo)
{
	XfdashboardEditBoxPrivate	*priv;
	XfdashboardContent			*content;

	g_return_if_fail(XFDASHBOARD_IS_EDIT_BOX(self));

	priv=self->priv;
	content=NULL;

	/* Set value if changed */
	if(!xfdashboard_image_info_equal(priv->primaryImageInfo, inImageInfo))
	{
		/* Release old values, unset content and hide icon widget */
		if(priv->primaryImageInfo)
		{
			/* Release old value */
			xfdashboard_image_info_unref(priv->primaryImageInfo);
			priv->primaryImageInfo=NULL;

			/* Unset content */
			xfdashboard_actor_set_content(XFDASHBOARD_ACTOR(priv->primaryIcon), NULL);
		}

		/* Set new value and set up content */
		if(inImageInfo &&
			xfdashboard_image_info_get_image_type(inImageInfo)!=XFDASHBOARD_IMAGE_INFO_TYPE_NONE)
		{
			/* Set new value */
			priv->primaryImageInfo=xfdashboard_image_info_ref(inImageInfo);

			/* Set content */
			content=xfdashboard_image_content_new(inImageInfo);

			xfdashboard_actor_set_content(XFDASHBOARD_ACTOR(priv->primaryIcon), content);

			g_object_unref(content);
		}

		/* Show or hide icon widget depending on icon type */
		if(priv->primaryImageInfo) gtk_widget_set_visible(GTK_WIDGET(priv->primaryIcon), TRUE);
			else gtk_widget_set_visible(GTK_WIDGET(priv->primaryIcon), FALSE);

		/* Queue a relayout */
		xfdashboard_actor_queue_resize(GTK_WIDGET(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardEditBoxProperties[PROP_PRIMARY_ICON]);
	}
}

/**
 * xfdashboard_edit_box_get_primary_action:
 * @self: A #XfdashboardEditBox
 *
 * Gets the associated action to perform when clicking primary icon at @self.
 *
 * Returns: The associated action of type #XfdashboardEditBoxAction associated
 *   to primary icon
 */
XfdashboardEditBoxAction xfdashboard_edit_box_get_primary_action(XfdashboardEditBox *self)
{
	XfdashboardEditBoxPrivate	*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_EDIT_BOX(self), XFDASHBOARD_EDIT_BOX_ACTION_NONE);

	priv=self->priv;

	return(priv->primaryAction);
}

/**
 * xfdashboard_edit_box_set_primary_action:
 * @self: A #XfdashboardEditBox
 * @inAction: The action of type #inAction
 *
 * Sets the action to perform to @inAction when primary icon at @self is
 * clicked.
 */
void xfdashboard_edit_box_set_primary_action(XfdashboardEditBox *self, XfdashboardEditBoxAction inAction)
{
	XfdashboardEditBoxPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_EDIT_BOX(self));
	g_return_if_fail(inAction<=XFDASHBOARD_EDIT_BOX_ACTION_CLEAR_TEXT);

	priv=self->priv;

	/* Set value if changed */
	if(priv->primaryAction!=inAction)
	{
		/* Set value */
		priv->primaryAction=inAction;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardEditBoxProperties[PROP_PRIMARY_ACTION]);
	}
}

/**
 * xfdashboard_edit_box_get_secondary_icon:
 * @self: A #XfdashboardEditBox
 * 
 * Gets image info of secondary icon at @self.
 *
 * Returns: (nullable): The image info of type #XfdashboardImageInfo of
 *   secondary icon or %NULL if no icon should be set.
 */
XfdashboardImageInfo* xfdashboard_edit_box_get_secondary_icon(XfdashboardEditBox *self)
{
	XfdashboardEditBoxPrivate	*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_EDIT_BOX(self), NULL);

	priv=self->priv;

	return(priv->secondaryImageInfo);
}

/**
 * xfdashboard_edit_box_set_secondary_icon:
 * @self: A #XfdashboardEditBox
 * @inImageInfo: A #XfdashboardImageInfo for secondary icon
 *
 * Sets the secondary icon at @self from image info at @inImageInfo and will
 * display the secondary icon.
 *
 * If @inImageInfo is %NULL or its type is %XFDASHBOARD_IMAGE_INFO_TYPE_NONE,
 * the requested icon will be cleared and no icon will be displayed.
 */
void xfdashboard_edit_box_set_secondary_icon(XfdashboardEditBox *self,
											XfdashboardImageInfo *inImageInfo)
{
	XfdashboardEditBoxPrivate	*priv;
	XfdashboardContent			*content;

	g_return_if_fail(XFDASHBOARD_IS_EDIT_BOX(self));

	priv=self->priv;
	content=NULL;

	/* Set value if changed */
	if(!xfdashboard_image_info_equal(priv->secondaryImageInfo, inImageInfo))
	{
		/* Release old values, unset content and hide icon widget */
		if(priv->secondaryImageInfo)
		{
			/* Release old value */
			xfdashboard_image_info_unref(priv->secondaryImageInfo);
			priv->secondaryImageInfo=NULL;

			/* Unset content */
			xfdashboard_actor_set_content(XFDASHBOARD_ACTOR(priv->secondaryIcon), NULL);
		}

		/* Set new value and set up content */
		if(inImageInfo &&
			xfdashboard_image_info_get_image_type(inImageInfo)!=XFDASHBOARD_IMAGE_INFO_TYPE_NONE)
		{
			/* Set new value */
			priv->secondaryImageInfo=xfdashboard_image_info_ref(inImageInfo);

			/* Set content */
			content=xfdashboard_image_content_new(inImageInfo);

			xfdashboard_actor_set_content(XFDASHBOARD_ACTOR(priv->secondaryIcon), content);

			g_object_unref(content);
		}

		/* Show or hide icon widget depending on icon type */
		if(priv->secondaryImageInfo) gtk_widget_set_visible(GTK_WIDGET(priv->secondaryIcon), TRUE);
			else gtk_widget_set_visible(GTK_WIDGET(priv->secondaryIcon), FALSE);

		/* Queue a relayout */
		xfdashboard_actor_queue_resize(GTK_WIDGET(self));

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardEditBoxProperties[PROP_SECONDARY_ICON]);
	}
}


/**
 * xfdashboard_edit_box_get_secondary_action:
 * @self: A #XfdashboardEditBox
 *
 * Gets the associated action to perform when clicking secondary icon at @self.
 *
 * Returns: The associated action of type #XfdashboardEditBoxAction associated
 *   to secondary icon
 */
XfdashboardEditBoxAction xfdashboard_edit_box_get_secondary_action(XfdashboardEditBox *self)
{
	XfdashboardEditBoxPrivate	*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_EDIT_BOX(self), XFDASHBOARD_EDIT_BOX_ACTION_NONE);

	priv=self->priv;

	return(priv->secondaryAction);
}

/**
 * xfdashboard_edit_box_set_secondary_action:
 * @self: A #XfdashboardEditBox
 * @inAction: The action of type #inAction
 *
 * Sets the action to perform to @inAction when secondary icon at @self is
 * clicked.
 */
void xfdashboard_edit_box_set_secondary_action(XfdashboardEditBox *self, XfdashboardEditBoxAction inAction)
{
	XfdashboardEditBoxPrivate	*priv;

	g_return_if_fail(XFDASHBOARD_IS_EDIT_BOX(self));
	g_return_if_fail(inAction<=XFDASHBOARD_EDIT_BOX_ACTION_CLEAR_TEXT);

	priv=self->priv;

	/* Set value if changed */
	if(priv->secondaryAction!=inAction)
	{
		/* Set value */
		priv->secondaryAction=inAction;

		/* Notify about property change */
		g_object_notify_by_pspec(G_OBJECT(self), XfdashboardEditBoxProperties[PROP_SECONDARY_ACTION]);
	}
}
