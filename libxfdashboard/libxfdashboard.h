/*
 * libxfdashboard: Maybe a Gnome shell like dashboard for Xfce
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

#ifndef __LIBXFDASHBOARD_H__
#define __LIBXFDASHBOARD_H__

#define __LIBXFDASHBOARD_H_INSIDE__

#include <libxfdashboard/action.h>
#include <libxfdashboard/actor.h>
#include <libxfdashboard/application-button.h>
#include <libxfdashboard/application-database.h>
#include <libxfdashboard/applications-menu-model.h>
#include <libxfdashboard/applications-search-provider.h>
#include <libxfdashboard/applications-view.h>
#include <libxfdashboard/application-tracker.h>
#include <libxfdashboard/binding.h>
#include <libxfdashboard/bindings-pool.h>
#include <libxfdashboard/border-content.h>
#include <libxfdashboard/box-layout.h>
#include <libxfdashboard/button.h>
#include <libxfdashboard/canvas-content.h>
#include <libxfdashboard/click-action.h>
#include <libxfdashboard/collapse-box.h>
#include <libxfdashboard/color-content.h>
#include <libxfdashboard/content.h>
#include <libxfdashboard/core.h>
#include <libxfdashboard/css-selector.h>
#include <libxfdashboard/debug.h>
#include <libxfdashboard/desktop-app-info-action.h>
#include <libxfdashboard/desktop-app-info.h>
#include <libxfdashboard/drag-action.h>
#include <libxfdashboard/drop-action.h>
#include <libxfdashboard/dynamic-grid-layout.h>
#include <libxfdashboard/edit-box.h>
#include <libxfdashboard/enums.h>
#include <libxfdashboard/focusable.h>
#include <libxfdashboard/focus-manager.h>
#include <libxfdashboard/gradient-color.h>
#include <libxfdashboard/image-content.h>
#include <libxfdashboard/image-info.h>
#include <libxfdashboard/label.h>
#include <libxfdashboard/layout-manager.h>
#include <libxfdashboard/libxfdashboard.h>
#include <libxfdashboard/live-window.h>
#include <libxfdashboard/live-window-simple.h>
#include <libxfdashboard/live-workspace.h>
#include <libxfdashboard/marshal.h>
#include <libxfdashboard/model.h>
#include <libxfdashboard/notification-area.h>
#include <libxfdashboard/notification.h>
#include <libxfdashboard/notification-manager.h>
#include <libxfdashboard/overlay-layout.h>
#include <libxfdashboard/param-spec-rgba.h>
#include <libxfdashboard/popup-action.h>
#include <libxfdashboard/popup-menu.h>
#include <libxfdashboard/popup-menu-item-app-action.h>
#include <libxfdashboard/popup-menu-item.h>
#include <libxfdashboard/popup-menu-item-label.h>
#include <libxfdashboard/popup-menu-item-separator.h>
#include <libxfdashboard/popup-menu-item-window.h>
#include <libxfdashboard/quicklaunch.h>
#include <libxfdashboard/scaled-grid-layout.h>
#include <libxfdashboard/scene.h>
#include <libxfdashboard/scrollbar.h>
#include <libxfdashboard/search-box.h>
#include <libxfdashboard/search-container.h>
#include <libxfdashboard/search-context.h>
#include <libxfdashboard/search-manager.h>
#include <libxfdashboard/search-provider.h>
#include <libxfdashboard/search-result-actor.h>
#include <libxfdashboard/search-result-set.h>
#include <libxfdashboard/search-terms.h>
#include <libxfdashboard/search-view.h>
#include <libxfdashboard/selection-controller.h>
#include <libxfdashboard/settings.h>
#include <libxfdashboard/stage.h>
#include <libxfdashboard/stylable.h>
#include <libxfdashboard/theme-css.h>
#include <libxfdashboard/theme.h>
#include <libxfdashboard/theme-layout.h>
#include <libxfdashboard/toggle-button.h>
#include <libxfdashboard/tooltip-action.h>
#include <libxfdashboard/types.h>
#include <libxfdashboard/utils.h>
#include <libxfdashboard/version.h>
#include <libxfdashboard/view-embeddable.h>
#include <libxfdashboard/view.h>
#include <libxfdashboard/view-manager.h>
#include <libxfdashboard/view-modable.h>
#include <libxfdashboard/view-mode.h>
#include <libxfdashboard/view-mode-selector.h>
#include <libxfdashboard/viewpad.h>
#include <libxfdashboard/view-selector.h>
#include <libxfdashboard/window-content.h>
#include <libxfdashboard/windows-view.h>
#include <libxfdashboard/window-tracker-backend.h>
#include <libxfdashboard/window-tracker.h>
#include <libxfdashboard/window-tracker-monitor.h>
#include <libxfdashboard/window-tracker-window.h>
#include <libxfdashboard/window-tracker-workspace.h>
#include <libxfdashboard/workspace-selector.h>

#undef __LIBXFDASHBOARD_H_INSIDE__

#endif	/* __LIBXFDASHBOARD_H__ */
