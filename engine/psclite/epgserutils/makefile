LIB_TARGET_NAME       = EPGSerUtils

ifeq ($(BOX_TYPE), zapper)
SOURCES = debuglog.c tdate.cpp ndsos.cpp version.c dbgtracecwrapper.c debugtrace.cpp xutils_staticlist.c
else
SOURCES = debuglog.c ndsos.cpp version.c dbgtracecwrapper.c debugtrace.cpp xutils_staticlist.c
endif

include ../make.rules.$(platform)
