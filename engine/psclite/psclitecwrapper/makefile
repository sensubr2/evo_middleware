LIB_TARGET_NAME = PSCLiteCWrapper

ifeq ($(BOX_TYPE), zapper)
SOURCES =	clientcwrapper.cpp psetup.c conflictcwrapper.cpp metadatastubs.cpp pscmain.cpp \
			pvrcwrapper.cpp rasp_stubs.cpp signupcwrapper.cpp utilsetupcwrapper.cpp suppresscwrapper.cpp \
			ffsimp.c sml_stubs.c md_stubs.c xi64.c xi64s.c xsegstubs.c xtvfsstubs.cpp devmancwrapper.cpp \
			pclientwrapper.c pcatalogwrapper.c prcmwrapper.c

else

SOURCES =	clientcwrapper.cpp psetup.c
endif

include ../make.rules.$(platform)
