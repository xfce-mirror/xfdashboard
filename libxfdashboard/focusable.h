/*
 * focusable: An interface which can be inherited by widgets to get managed by
 *            focus manager for keyboard navigation and selection handling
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

#ifndef __LIBXFDASHBOARD_FOCUSABLE__
#define __LIBXFDASHBOARD_FOCUSABLE__

#if !defined(__LIBXFDASHBOARD_H_INSIDE__) && !defined(LIBXFDASHBOARD_COMPILATION)
#error "Only <libxfdashboard/libxfdashboard.h> can be included directly."
#endif

#include <gtk/gtk.h>

G_BEGIN_DECLS

/* Public definitions */
/**
 * XfdashboardSelectionTarget:
 * @XFDASHBOARD_SELECTION_TARGET_LEFT: Move to next selectable widget at left side.
 * @XFDASHBOARD_SELECTION_TARGET_RIGHT: Move to next selectable widget at right side.
 * @XFDASHBOARD_SELECTION_TARGET_UP: Move to next selectable widget at top side.
 * @XFDASHBOARD_SELECTION_TARGET_DOWN: Move to next selectable widget at bottom side.
 * @XFDASHBOARD_SELECTION_TARGET_FIRST: Move to first selectable widget.
 * @XFDASHBOARD_SELECTION_TARGET_LAST: Move to last selectable widget.
 * @XFDASHBOARD_SELECTION_TARGET_PAGE_LEFT: Move to next selectable widget at left side page-width.
 * @XFDASHBOARD_SELECTION_TARGET_PAGE_RIGHT: Move to next selectable widget at right side page-width.
 * @XFDASHBOARD_SELECTION_TARGET_PAGE_UP: Move to next selectable widget at top side page-width.
 * @XFDASHBOARD_SELECTION_TARGET_PAGE_DOWN: Move to next selectable widget at bottom side page-width.
 * @XFDASHBOARD_SELECTION_TARGET_NEXT: Move to next selectable widget to current one.
 *
 * Determines the movement of selection within a widget which supports selections.
 */
typedef enum /*< prefix=XFDASHBOARD_SELECTION_TARGET >*/
{
	XFDASHBOARD_SELECTION_TARGET_LEFT=0,
	XFDASHBOARD_SELECTION_TARGET_RIGHT,
	XFDASHBOARD_SELECTION_TARGET_UP,
	XFDASHBOARD_SELECTION_TARGET_DOWN,

	XFDASHBOARD_SELECTION_TARGET_FIRST,
	XFDASHBOARD_SELECTION_TARGET_LAST,

	XFDASHBOARD_SELECTION_TARGET_PAGE_LEFT,
	XFDASHBOARD_SELECTION_TARGET_PAGE_RIGHT,
	XFDASHBOARD_SELECTION_TARGET_PAGE_UP,
	XFDASHBOARD_SELECTION_TARGET_PAGE_DOWN,

	XFDASHBOARD_SELECTION_TARGET_NEXT
} XfdashboardSelectionTarget;


/* Object declaration */
#define XFDASHBOARD_TYPE_FOCUSABLE					(xfdashboard_focusable_get_type())
#define XFDASHBOARD_FOCUSABLE(obj)					(G_TYPE_CHECK_INSTANCE_CAST((obj), XFDASHBOARD_TYPE_FOCUSABLE, XfdashboardFocusable))
#define XFDASHBOARD_IS_FOCUSABLE(obj)				(G_TYPE_CHECK_INSTANCE_TYPE((obj), XFDASHBOARD_TYPE_FOCUSABLE))
#define XFDASHBOARD_FOCUSABLE_GET_IFACE(obj)		(G_TYPE_INSTANCE_GET_INTERFACE((obj), XFDASHBOARD_TYPE_FOCUSABLE, XfdashboardFocusableInterface))
#define XFDASHBOARD_FOCUSABLE_PARENT_IFACE(klass)	((XfdashboardFocusableInterface*)g_type_interface_peek_parent(g_type_interface_peek(g_type_class_peek(klass), XFDASHBOARD_TYPE_FOCUSABLE)))

typedef struct _XfdashboardFocusable			XfdashboardFocusable;
typedef struct _XfdashboardFocusableInterface	XfdashboardFocusableInterface;

/**
 * XfdashboardFocusableInterface:
 * @can_focus: Virtual function to determine if this widget can be focused
 * @set_focus: Virtual function to set focus to this widget
 * @unset_focus: Virtual function to unset focus to this widget
 * @supports_selection: Virtual function to determine if this widget supports selections
 * @get_selection: Virtual function to get current selection of this widget
 * @set_selection: Virtual function to set selection at this widget
 * @find_selection: Virtual function to find next selection in direction at this widget
 * @activate_selection: Virtual function to activate the selection at this widget
 * @selection_move_left: Class handler for the #XfdashboardFocusableInterface::selection_move_left action signal
 * @selection_move_right: Class handler for the #XfdashboardFocusableInterface::selection_move_right action signal
 * @selection_move_up: Class handler for the #XfdashboardFocusableInterface::selection_move_up action signal
 * @selection_move_down: Class handler for the #XfdashboardFocusableInterface::selection_move_down action signal
 * @selection_move_first: Class handler for the #XfdashboardFocusableInterface::selection_move_first action signal
 * @selection_move_next: Class handler for the #XfdashboardFocusableInterface::selection_move_next action signal
 * @selection_move_previous: Class handler for the #XfdashboardFocusableInterface::selection_move_previous action signal
 * @selection_move_page_left: Class handler for the #XfdashboardFocusableInterface::selection_move_page_left action signal
 * @selection_move_page_right: Class handler for the #XfdashboardFocusableInterface::selection_move_page_right action signal
 * @selection_move_page_up: Class handler for the #XfdashboardFocusableInterface::selection_move_page_up action signal
 * @selection_move_page_down: Class handler for the #XfdashboardFocusableInterface::selection_move_page_down action signal
 * @selection_activate: Class handler for the #XfdashboardFocusableInterface::selection_activate action signal
 * @focus_move_to: Class handler for the #XfdashboardFocusableInterface::focus_move_to action signal
 *
 * The #XfdashboardFocusableInterface structure contains only private data
 */
struct _XfdashboardFocusableInterface
{
	/*< private >*/
	/* Parent interface */
	GTypeInterface				parent_interface;

	/*< public >*/
	/* Virtual functions */
	gboolean (*can_focus)(XfdashboardFocusable *self);
	void (*set_focus)(XfdashboardFocusable *self);
	void (*unset_focus)(XfdashboardFocusable *self);

	gboolean (*supports_selection)(XfdashboardFocusable *self);
	GtkWidget* (*get_selection)(XfdashboardFocusable *self);
	gboolean (*set_selection)(XfdashboardFocusable *self, GtkWidget *inSelection);
	GtkWidget* (*find_selection)(XfdashboardFocusable *self, GtkWidget *inSelection, XfdashboardSelectionTarget inDirection);
	gboolean (*activate_selection)(XfdashboardFocusable *self, GtkWidget *inSelection);

	/* Binding actions */
	gboolean (*selection_move_left)(XfdashboardFocusable *self,
									XfdashboardFocusable *inSource,
									const gchar *inAction);
	gboolean (*selection_move_right)(XfdashboardFocusable *self,
										XfdashboardFocusable *inSource,
										const gchar *inAction);
	gboolean (*selection_move_up)(XfdashboardFocusable *self,
									XfdashboardFocusable *inSource,
									const gchar *inAction);
	gboolean (*selection_move_down)(XfdashboardFocusable *self,
									XfdashboardFocusable *inSource,
									const gchar *inAction);
	gboolean (*selection_move_first)(XfdashboardFocusable *self,
										XfdashboardFocusable *inSource,
										const gchar *inAction);
	gboolean (*selection_move_last)(XfdashboardFocusable *self,
									XfdashboardFocusable *inSource,
									const gchar *inAction);
	gboolean (*selection_move_next)(XfdashboardFocusable *self,
									XfdashboardFocusable *inSource,
									const gchar *inAction);
	gboolean (*selection_move_previous)(XfdashboardFocusable *self,
										XfdashboardFocusable *inSource,
										const gchar *inAction);
	gboolean (*selection_move_page_left)(XfdashboardFocusable *self,
											XfdashboardFocusable *inSource,
											const gchar *inAction);
	gboolean (*selection_move_page_right)(XfdashboardFocusable *self,
											XfdashboardFocusable *inSource,
											const gchar *inAction);
	gboolean (*selection_move_page_up)(XfdashboardFocusable *self,
										XfdashboardFocusable *inSource,
										const gchar *inAction);
	gboolean (*selection_move_page_down)(XfdashboardFocusable *self,
											XfdashboardFocusable *inSource,
											const gchar *inAction);
	gboolean (*selection_activate)(XfdashboardFocusable *self,
									XfdashboardFocusable *inSource,
									const gchar *inAction);

	gboolean (*focus_move_to)(XfdashboardFocusable *self,
								XfdashboardFocusable *inSource,
								const gchar *inAction);
};


/* Public API */
GType xfdashboard_focusable_get_type(void);

gboolean xfdashboard_focusable_can_focus(XfdashboardFocusable *self);
gboolean xfdashboard_focusable_has_focus(XfdashboardFocusable *self);

gboolean xfdashboard_focusable_supports_selection(XfdashboardFocusable *self);
GtkWidget* xfdashboard_focusable_get_selection(XfdashboardFocusable *self);
gboolean xfdashboard_focusable_set_selection(XfdashboardFocusable *self, GtkWidget *inSelection);
GtkWidget* xfdashboard_focusable_find_selection(XfdashboardFocusable *self,
												GtkWidget *inSelection,
												XfdashboardSelectionTarget inDirection);
gboolean xfdashboard_focusable_activate_selection(XfdashboardFocusable *self, GtkWidget *inSelection);

gboolean xfdashboard_focusable_move_focus_to(XfdashboardFocusable *self);

G_END_DECLS

#endif	/* __LIBXFDASHBOARD_FOCUSABLE__ */
