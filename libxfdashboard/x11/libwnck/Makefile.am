AUTOMAKE_OPTIONS = subdir-objects

noinst_LIBRARIES = \
	libxfdashboard-libwnck.a

libxfdashboard_libwnck_a_built_sources = \
	wnck-enum-types.h \
	wnck-enum-types.c \
	version.h

libxfdashboard_libwnck_a_headers = \
	libwnck.h \
	application.h \
	class-group.h \
	wnck-handle.h \
	wnck-icon-cache-private.h \
	private.h \
	screen.h \
	util.h \
	window.h \
	workspace.h \
	xutils.h

libxfdashboard_libwnck_a_SOURCES = \
	$(libxfdashboard_libwnck_a_built_sources) \
	application.c \
	class-group.c \
	wnck-handle-private.h \
	wnck-handle.c \
	wnck-icon-cache.c \
	wnck-resource-usage-private.h \
	wnck-resource-usage.c \
        screen.c \
        util.c \
        window.c \
	workspace.c \
	xutils.c

libxfdashboard_libwnck_a_CFLAGS =\
	-I$(top_srcdir) \
	-I$(srcdir)/.. \
	-DG_LOG_DOMAIN=\"Wnck\" \
	-DWNCK_I_KNOW_THIS_IS_UNSTABLE \
	-DWNCK_COMPILATION \
	-DSN_API_NOT_YET_FROZEN=1 \
	$(GTK_CFLAGS) \
	$(GLIB_CFLAGS) \
	$(XFDASHBOARD_DEBUG_CFLAGS) \
	$(PLATFORM_CPPFLAGS)

libxfdashboard_la_LIBADD = \
	$(GTK_LIBS) \
	$(GLIB_LIBS) \
	$(LIBM)

if MAINTAINER_MODE

CLEANFILES = \
	xgen-xmc \
	xgen-xmh

wnck-enum-types.h: $(libxfdashboard_libwnck_a_headers) Makefile
	$(AM_V_GEN) $(GLIB_MKENUMS) --template wnck-enum-types.h.template $(libxfdashboard_libwnck_a_headers) > $@

wnck-enum-types.c: $(libxfdashboard_libwnck_a_headers) Makefile
	$(AM_V_GEN) $(GLIB_MKENUMS) --template wnck-enum-types.c.template $(libxfdashboard_libwnck_a_headers) > $@

marshal.h: stamp-marshal.h
	@true

version.h: version.h.in Makefile
	$(AM_V_GEN) sed -e "s|@WNCK_MAJOR_VERSION@[@]|$(XFDASHBOARD_VERSION_MAJOR)|" \
		-e "s|@WNCK_MINOR_VERSION@[@]|$(XFDASHBOARD_VERSION_MINOR)|" \
		-e "s|@WNCK_MICRO_VERSION@[@]|$(XFDASHBOARD_VERSION_MICRO)|" \
		$< > $@ || rm $@

DISTCLEANFILES = \
	$(libxfdashboard_libwnck_a_built_sources)

BUILT_SOURCES = \
	$(libxfdashboard_libwnck_a_built_sources)

endif

EXTRA_DIST = \
	wnck-enum-types.h.template \
	wnck-enum-types.c.template \
	version.h.in
