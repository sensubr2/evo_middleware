# -*- indent-tabs-mode: nil -*-
# vim: set sw=4 et :

config.set_libname('jsexec')
config.set_requires('js jsparser source_string job coll memory global_vars')
config.set_requires_pkgconfig('glib-2.0')
config.set_has_initfin(True)
config.set_has_global_variable(True)

