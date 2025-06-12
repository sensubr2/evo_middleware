# Note: plugindir is set in configure

plugin_LTLIBRARIES = libndsabrsrc.la

# sources used to compile this plug-in
libndsabrsrc_la_SOURCES = gstndsabrsrc.cpp gstndsabrsrc.h gstndsabrclock.cpp gstndsabrclock.h gstDecryptor.cpp gstDecryptor.h

# compiler and linker flags used to compile this plugin, set in configure.ac
libndsabrsrc_la_CFLAGS = $(GST_CFLAGS)
libndsabrsrc_la_CXXFLAGS = $(GST_CFLAGS)
libndsabrsrc_la_LIBADD = $(GST_LIBS) -labr -lcryptopp -lstdc++
libndsabrsrc_la_LDFLAGS = $(GST_PLUGIN_LDFLAGS)
libndsabrsrc_la_LIBTOOLFLAGS = --tag=disable-static

# headers we need but don't want installed
noinst_HEADERS = gstndsabrsrc.h gstndsabrclock.h gstDecryptor.h
