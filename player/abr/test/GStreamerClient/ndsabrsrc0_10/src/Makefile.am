# Note: plugindir is set in configure

plugin_LTLIBRARIES = libabrsrc.la

# sources used to compile this plug-in
libabrsrc_la_SOURCES = gstndsabrsrc.c gstndsabrsrc.h

# compiler and linker flags used to compile this plugin, set in configure.ac
libabrsrc_la_CFLAGS = $(GST_CFLAGS)
libabrsrc_la_LIBADD = $(GST_LIBS) -labr -lstdc++
libabrsrc_la_LDFLAGS = $(GST_PLUGIN_LDFLAGS)
libabrsrc_la_LIBTOOLFLAGS = --tag=disable-static

# headers we need but don't want installed
noinst_HEADERS = gstndsabrsrc.h
