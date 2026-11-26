libwnck_headers = [
  'application.h',
  'class-group.h',
  'libwnck.h',
  'private.h',
  'screen.h',
  'util.h',
  'window.h',
  'wnck-handle.h',
  'wnck-handle-private.h',
  'wnck-icon-cache-private.h',
  'wnck-resource-usage-private.h',
  'workspace.h',
  'xutils.h',
]

libwnck_version_parts = '4.0.0'.split('.')

libwnck_headers += configure_file(
  input: 'version.h.in',
  output: 'version.h',
  configuration: {
    'WNCK_MAJOR_VERSION': libwnck_version_parts[0],
    'WNCK_MINOR_VERSION': libwnck_version_parts[1],
    'WNCK_MICRO_VERSION': libwnck_version_parts[2],
  },
)

libwnck_sources = [
  'application.c',
  'class-group.c',
  'screen.c',
  'util.c',
  'window.c',
  'wnck-handle.c',
  'wnck-icon-cache.c',
  'wnck-resource-usage.c',
  'workspace.c',
  'xutils.c',
]

libwnck_sources += gnome.mkenums(
  'wnck-enum-types',
  c_template: 'wnck-enum-types.c.template',
  h_template: 'wnck-enum-types.h.template',
  sources: libwnck_headers,
)

libwnck_deps = [
  glib,
  gtk,
]

libwnck = static_library(
  'libxfdashboard-x11-libwnck',
  libwnck_sources,
  include_directories: [
    include_directories('..'),
  ],
  dependencies: libwnck_deps,
  c_args: [
    '-D__LIBWNCK_H_INSIDE__',
    '-DWNCK_COMPILATION',
    '-DWNCK_I_KNOW_THIS_IS_UNSTABLE',
  ],
  install: false,
)

libwnck_dep = declare_dependency(
  link_with: libwnck,
  include_directories: [
    include_directories('..'),
  ],
  dependencies: libwnck_deps,
)
