AUTOMAKE_OPTIONS = subdir-objects
AUTOMAKE_OPTIONS = subdir-objects

SUBDIRS =

AM_CPPFLAGS = \
	-I$(top_srcdir) \
	-DLIBXFDASHBOARD_COMPILATION=1 \
	-DG_LOG_DOMAIN=\"xfdashboard\" \
	-DPACKAGE_DATADIR=\"$(datadir)\" \
	-DPACKAGE_LOCALE_DIR=\"$(localedir)\" \
	-DPACKAGE_LIBDIR=\"$(libdir)\" \
	$(XFDASHBOARD_DEBUG_CFLAGS) \
	$(PLATFORM_CPPFLAGS)

pkgconfigdir = $(libdir)/pkgconfig
pkgconfig_DATA = libxfdashboard.pc

lib_LTLIBRARIES = \
	libxfdashboard.la

xfdashboard_marshal_prefix = xfdashboard

libxfdashboard_la_built_sources = \
	enums.h \
	enums.c \
	marshal.h \
	marshal.c \
	version.h

libxfdashboard_la_headers = \
	action.h \
	actor.h \
	application-button.h \
	application-database.h \
	application-tracker.h \
	applications-menu-model.h \
	applications-search-provider.h \
	applications-view.h \
	binding.h \
	bindings-pool.h \
	border-content.h \
	box-layout.h \
	button.h \
	canvas-content.h \
	click-action.h \
	collapse-box.h \
	color-content.h \
	content.h \
	core.h \
	css-selector.h \
	debug.h \
	desktop-app-info.h \
	desktop-app-info-action.h \
	drag-action.h \
	drop-action.h \
	dynamic-grid-layout.h \
	edit-box.h \
	focusable.h \
	focus-manager.h \
	gradient-color.h \
	image-content.h \
	image-info.h \
	label.h \
	layout-manager.h \
	live-window.h \
	live-window-simple.h \
	live-workspace.h \
	model.h \
	notification.h \
	notification-area.h \
	notification-manager.h \
	overlay-layout.h \
	param-spec-rgba.h \
	popup-action.h \
	popup-menu.h \
	popup-menu-item.h \
	popup-menu-item-app-action.h \
	popup-menu-item-label.h \
	popup-menu-item-separator.h \
	popup-menu-item-window.h \
	quicklaunch.h \
	scaled-grid-layout.h \
	scene.h \
	scrollbar.h \
	search-box.h \
	search-container.h \
	search-context.h \
	search-manager.h \
	search-provider.h \
	search-result-actor.h \
	search-result-set.h \
	search-terms.h \
	search-view.h \
	selection-controller.h \
	settings.h \
	stage.h \
	stylable.h \
	theme.h \
	theme-css.h \
	theme-layout.h \
	toggle-button.h \
	tooltip-action.h \
	types.h \
	utils.h \
	view.h \
	viewpad.h \
	view-embeddable.h \
	view-manager.h \
	view-modable.h \
	view-mode.h \
	view-mode-selector.h \
	view-selector.h \
	window-content.h \
	window-tracker.h \
	window-tracker-backend.h \
	window-tracker-monitor.h \
	window-tracker-window.h \
	window-tracker-workspace.h \
	windows-view.h \
	workspace-selector.h

libxfdashboard_la_SOURCES = \
	$(libxfdashboard_la_built_sources) \
	$(xfdashboard_headers) \
	action.c \
	actor.c \
	application-button.c \
	application-database.c \
	application-tracker.c \
	applications-menu-model.c \
	applications-search-provider.c \
	applications-view.c \
	binding.c \
	bindings-pool.c \
	border-content.c \
	box-layout.c \
	button.c \
	canvas-content.c \
	click-action.c \
	collapse-box.c \
	color-content.c \
	content.c \
	core.c \
	css-selector.c \
	debug.c \
	desktop-app-info.c \
	desktop-app-info-action.c \
	drag-action.c \
	drop-action.c \
	dynamic-grid-layout.c \
	edit-box.c \
	focusable.c \
	focus-manager.c \
	gradient-color.c \
	image-content.c \
	image-info.c \
	label.c \
	layout-manager.c \
	live-window.c \
	live-window-simple.c \
	live-workspace.c \
	model.c \
	notification.c \
	notification-area.c \
	notification-manager.c \
	overlay-layout.c \
	param-spec-rgba.c \
	popup-action.c \
	popup-menu.c \
	popup-menu-item.c \
	popup-menu-item-app-action.c \
	popup-menu-item-label.c \
	popup-menu-item-separator.c \
	popup-menu-item-window.c \
	quicklaunch.c \
	scaled-grid-layout.c \
	scene.c \
	scrollbar.c \
	search-box.c \
	search-container.c \
	search-context.c \
	search-manager.c \
	search-provider.c \
	search-result-actor.c \
	search-result-set.c \
	search-terms.c \
	search-view.c \
	selection-controller.c \
	settings.c \
	stage.c \
	stylable.c \
	theme.c \
	theme-css.c \
	theme-layout.c \
	toggle-button.c \
	tooltip-action.c \
	utils.c \
	view.c \
	viewpad.c \
	view-embeddable.c \
	view-manager.c \
	view-modable.c \
	view-mode.c \
	view-mode-selector.c \
	view-selector.c \
	window-content.c \
	window-tracker.c \
	window-tracker-backend.c \
	window-tracker-monitor.c \
	window-tracker-window.c \
	window-tracker-workspace.c \
	windows-view.c \
	workspace-selector.c

libxfdashboard_la_CFLAGS = \
	$(GTK_CFLAGS) \
	$(GLIB_CFLAGS) \
	$(GIO_CFLAGS) \
	$(GIO_UNIX_CFLAGS) \
	$(GARCON_CFLAGS) \
	$(LIBXFCE4UTIL_CFLAGS) \
	$(LIBXFCE4UI_CFLAGS) \
	$(PLATFORM_CFLAGS)

libxfdashboard_la_LIBADD = \
	$(GTK_LIBS) \
	$(GLIB_LIBS) \
	$(GIO_LIBS) \
	$(GIO_UNIX_LIBS) \
	$(GARCON_LIBS) \
	$(LIBXFCE4UTIL_LIBS) \
	$(LIBXFCE4UI_LIBS) \
	$(LIBM)

libxfdashboard_la_LDFLAGS = \
	-export-dynamic \
	-version-info $(LIBXFDASHBOARD_VERINFO) \
	-export-symbols-regex "^[^_].*" \
	-no-undefined

if XFDASHBOARD_BUILD_WITH_BACKEND_X11
SUBDIRS += \
	x11/libwnck

x11_headers = \
	x11/window-content-x11.h \
	x11/window-tracker-x11.h \
	x11/window-tracker-backend-x11.h \
	x11/window-tracker-monitor-x11.h \
	x11/window-tracker-window-x11.h \
	x11/window-tracker-workspace-x11.h

x11_sources = \
	x11/window-content-x11.c \
	x11/window-tracker-x11.c \
	x11/window-tracker-backend-x11.c \
	x11/window-tracker-monitor-x11.c \
	x11/window-tracker-window-x11.c \
	x11/window-tracker-workspace-x11.c

libxfdashboard_la_headers += $(x11_headers)
libxfdashboard_la_SOURCES += $(x11_sources)

libxfdashboard_la_CFLAGS += \
	-I$(srcdir)/x11

libxfdashboard_la_LIBADD += \
	x11/libwnck/libxfdashboard-libwnck.a
endif

if XFDASHBOARD_BUILD_WITH_XCOMPOSITE
libxfdashboard_la_CFLAGS += \
	$(XCOMPOSITE_CFLAGS)

libxfdashboard_la_LIBADD += \
	$(XCOMPOSITE_LIBS)
endif

if XFDASHBOARD_BUILD_WITH_XDAMAGE
libxfdashboard_la_CFLAGS += \
	$(XDAMAGE_CFLAGS)

libxfdashboard_la_LIBADD += \
	$(XDAMAGE_LIBS)
endif

if XFDASHBOARD_BUILD_WITH_XINERAMA
libxfdashboard_la_CFLAGS += \
	$(XINERAMA_CFLAGS)

libxfdashboard_la_LIBADD += \
	$(XINERAMA_LIBS)
endif

libxfdashboard_la_includedir = \
	$(includedir)/xfdashboard/libxfdashboard

libxfdashboard_la_include_HEADERS = \
	$(libxfdashboard_la_headers) \
	libxfdashboard.h

if MAINTAINER_MODE

CLEANFILES = \
	xgen-xmc \
	xgen-xmh

enums.h: $(libxfdashboard_la_headers) Makefile
	$(AM_V_GEN) $(GLIB_MKENUMS) --template enums.h.template $(libxfdashboard_la_headers) > $@

enums.c: $(libxfdashboard_la_headers) Makefile
	$(AM_V_GEN) $(GLIB_MKENUMS) --template enums.c.template $(libxfdashboard_la_headers) > $@

marshal.h: stamp-marshal.h
	@true

stamp-marshal.h: marshal.list Makefile
	$(AM_V_GEN) \
	( \
		cd $(srcdir) \
		&& ( $(GLIB_GENMARSHAL) \
			--prefix=_xfdashboard_marshal \
			--header marshal.list ) > xgen-xmh \
		&& ( cmp -s xgen-xmh marshal.h || cp xgen-xmh marshal.h ) \
		&& rm -f xgen-xmh \
		&& echo timestamp > $(@F) \
	)

marshal.c: marshal.list Makefile
	$(AM_V_GEN) \
	( \
		cd $(srcdir) \
		&& echo "#include \"marshal.h\"" > xgen-xmc \
		&& ( $(GLIB_GENMARSHAL) \
			--prefix=_xfdashboard_marshal \
			--body marshal.list ) >> xgen-xmc \
		&& cp xgen-xmc marshal.c \
		&& rm -f xgen-xmc \
	)

version.h: version.h.in Makefile
	$(AM_V_GEN) sed -e "s|@LIBXFDASHBOARD_MAJOR_VERSION[@]|$(XFDASHBOARD_VERSION_MAJOR)|" \
		-e "s|@LIBXFDASHBOARD_MINOR_VERSION[@]|$(XFDASHBOARD_VERSION_MINOR)|" \
		-e "s|@LIBXFDASHBOARD_MICRO_VERSION[@]|$(XFDASHBOARD_VERSION_MICRO)|" \
		$< > $@ || rm $@

DISTCLEANFILES = \
	$(libxfdashboard_la_built_sources)

BUILT_SOURCES = \
	$(libxfdashboard_la_built_sources)

endif

EXTRA_DIST = \
	enums.h.template \
	enums.c.template \
	marshal.list \
	version.h.in
