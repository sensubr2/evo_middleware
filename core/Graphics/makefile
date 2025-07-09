#############################################################################
#  Copyright (c) 2013  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  Makefile
#  Version      :
#  Type of file :  makefile
#  Description  :  Script to compile graphics library component
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision:  $$Author: janakiramr $$Date: 2012/04/08 10:04:17 $
#
##############################################################################
#
#  Symbols defined in this script
#  --------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_NAME                       Name of the component library
#  COMPONENT_INCLUDE_PATHS              Include path for headers used by this component
#  COMPONENT_CC_DEFINES                 Compiler defines for this component
#  COMPONENT_OUTPUT_PATH                Path where the library will be stored
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_C_FILES                    List of ".c" files to be compiled
#  NDS_BUILD_ROOT                       Build root directory
#  NDS_PLATFORM                         Platform name
#  NDS_ROOT                             Root directory
#
##############################################################################

#This is to get the directory path listing for the different components
-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

#This is to get the feature specific macros from customer specific folder
-include $(NDS_ROOT)/projects/$(CUSTOMER)/defines.mk

COMPONENTS_DIR:= $(NDS_ROOT)/components
SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_graphics)
SOURCE_OFFSET:=

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := graphics
PHONY =

ifeq ($(strip $(CI_BUILD)), on)
-include ./cimakefile
endif

ifeq ($(strip $(DRIVERS_API)), cdi)

ifeq ($(strip $(FEATURE_SHIM_2_0)), used)
PHONY += install_config
endif
endif


-include graphics_defines.mk
-include graphics_include_paths.mk

#The below code has been added to create Shared Library
ifeq ($(strip $(LINK_TYPE)), static)
sharedLib:  jpegStaticdLib zlibStaticLib pngStaticLib all
else
sharedLib:  jpegSharedLib zlibSharedLib pngSharedLib all
endif

PHONY += sharedLib

.PHONY: $(PHONY)

#The below code is to compile JPEG .SO's
ifeq ($(strip $(PLATFORM_JPEG_SHARED_LIB)), used)
jpegStaticdLib:
	-@echo "Compiling STATIC JPEG"
	-@if [ ! -d $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/$(PLATFORM_NDS_LIB) ];\
		then $(COMMANDS_MKDIR_EX)$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/$(PLATFORM_NDS_LIB); fi
	-@if [ ! -e $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/libjpeg-turbo/config.status ];\
		then cd $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/libjpeg-turbo/\
		&& /router/bin/autoreconf-2.68 -fiv \
		&& ./configure --enable-static --host=$(strip $(ARCH)-$(strip $(NDS_HOST))) CC=$(strip $(LOCAL_PLATFORM_CC))\
		&& $(COMMANDS_CP) -vrf jconfig.h .; fi
	-@if [ -e $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/libjpeg-turbo/bin/config.status ];\
		then echo 'JPEG is already configured. Please refer to README document in the libShared folder'; fi
	cd $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/libjpeg-turbo/ && $(NDS_MAKE)
	-@if [ ! -d $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/libs ];\
		then $(COMMANDS_MKDIR_EX)$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/libs; fi\
		&& $(COMMANDS_CP) -vPf $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/libjpeg-turbo/.libs/*.a*   $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/libs
jpegSharedLib:
	-@echo "Compiling JPEG"
	-@if [ ! -d $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/$(PLATFORM_NDS_LIB) ];\
                then $(COMMANDS_MKDIR_EX)$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/$(PLATFORM_NDS_LIB); fi
	-@if [ ! -e $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/libjpeg-turbo/config.status ];\
		then cd $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/libjpeg-turbo/\
		&& /router/bin/autoreconf-2.68 -fiv \
		&& ./configure --enable-shared --host=$(strip $(ARCH)-$(strip $(NDS_HOST))) CC=$(strip $(LOCAL_PLATFORM_CC)) LDFLAGS="$(strip $(LOCAL_PLATFORM_JPEG_LD_FLAGS))" \
		&& $(COMMANDS_CP) -vrf jconfig.h .; fi
	-@if [ -e $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/libjpeg-turbo/bin/config.status ];\
		then echo 'JPEG is already configured. Please refer to README document in the libShared folder'; fi
	cd $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/libjpeg-turbo/ && $(NDS_MAKE)
	-@if [ ! -d $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/libs ];\
			then $(COMMANDS_MKDIR_EX)$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/libs; fi\
		&& $(COMMANDS_CP) -vPf $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/libjpeg-turbo/.libs/*.so*   $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/libs
	-@if [ ! -d $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/lib ];\
		then $(COMMANDS_MKDIR_EX)$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/lib; fi\
		&& $(COMMANDS_CP) -vPf $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/libjpeg-turbo/.libs/*.so*   $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/lib

else
jpegSharedLib:
	echo "Do Nothing"

jpegStaticdLib:
	echo "Do Nothing"
endif

#The below code is to compile ZLIB .SO's
ifeq ($(strip $(PLATFORM_ZLIB_SHARED_LIB)), used)
zlibStaticLib:
	
	echo "Compiling Static ZLIB"
	-@if [ ! -d $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/$(PLATFORM_NDS_LIB) ];\
                then $(COMMANDS_MKDIR_EX)$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/$(PLATFORM_NDS_LIB); fi
	-@if [ ! -d $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/libs ];\
				then $(COMMANDS_MKDIR_EX)$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/libs; fi
	-@if [ ! -d $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/lib ];\
				then $(COMMANDS_MKDIR_EX)$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/lib; fi
ifeq ($(USE_EMAKE), YES)
	cd $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/zlib && make COMPILER=$(strip $(LOCAL_PLATFORM_CC)) LDSHAREDFLAG='$(strip $(LOCAL_PLATFORM_LD)) $(strip $(LOCAL_PLATFORM_SYSROOT_FLAGS))' CFLAGS_ARGS='$(strip $(LOCAL_PLATFORM_SYSROOT_FLAGS))' CPPFLAG=$(strip $(LOCAL_PLATFORM_CPP)) && $(COMMANDS_CP) -vPf *.a* $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/$(PLATFORM_NDS_LIB) && $(COMMANDS_CP) -vPf $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/zlib/*.a* $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/libs && $(COMMANDS_CP) -vPf $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/libs/libz.a $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/libs/zlib.a && $(COMMANDS_CP) -vPf $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/zlib/*.a* $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/lib && $(COMMANDS_CP) -vPf $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/lib/libz.a $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/lib/zlib.a
else
	cd $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/zlib && $(NDS_MAKE) COMPILER=$(strip $(LOCAL_PLATFORM_CC)) LDSHAREDFLAG='$(strip $(LOCAL_PLATFORM_LD)) $(strip $(LOCAL_PLATFORM_SYSROOT_FLAGS))' CFLAGS_ARGS='$(strip $(LOCAL_PLATFORM_SYSROOT_FLAGS))' CPPFLAG=$(strip $(LOCAL_PLATFORM_CPP)) && $(COMMANDS_CP) -vPf *.a* $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/$(PLATFORM_NDS_LIB) && $(COMMANDS_CP) -vPf $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/zlib/*.a* $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/libs && $(COMMANDS_CP) -vPf $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/libs/libz.a $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/libs/zlib.a && $(COMMANDS_CP) -vPf $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/zlib/*.a* $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/lib && $(COMMANDS_CP) -vPf $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/lib/libz.a $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/lib/zlib.a
endif

zlibSharedLib:
	echo "Compiling shared ZLIB"
	-@if [ ! -d $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/$(PLATFORM_NDS_LIB) ];\
                then $(COMMANDS_MKDIR_EX)$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/$(PLATFORM_NDS_LIB); fi
	-@if [ ! -d $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/libs ];\
				then $(COMMANDS_MKDIR_EX)$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/libs; fi
	-@if [ ! -d $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/lib ];\
				then $(COMMANDS_MKDIR_EX)$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/lib; fi
ifeq ($(USE_EMAKE), YES)
	cd $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/zlib && make COMPILER=$(strip $(LOCAL_PLATFORM_CC)) LDSHAREDFLAG='$(strip $(LOCAL_PLATFORM_LD)) $(strip $(LOCAL_PLATFORM_SYSROOT_FLAGS))' CFLAGS_ARGS='$(strip $(LOCAL_PLATFORM_SYSROOT_FLAGS))' CPPFLAG=$(strip $(LOCAL_PLATFORM_CPP)) && $(COMMANDS_CP) -vPf *.so* $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/$(PLATFORM_NDS_LIB) && $(COMMANDS_CP) -vPf $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/zlib/*.so* $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/libs && $(COMMANDS_CP) -vPf $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/libs/libz.so $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/libs/zlib.so && $(COMMANDS_CP) -vPf $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/zlib/*.so* $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/lib && $(COMMANDS_CP) -vPf $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/lib/libz.so $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/lib/zlib.so
else
	cd $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/zlib && $(NDS_MAKE) COMPILER=$(strip $(LOCAL_PLATFORM_CC)) LDSHAREDFLAG='$(strip $(LOCAL_PLATFORM_LD)) $(strip $(LOCAL_PLATFORM_SYSROOT_FLAGS))' CFLAGS_ARGS='$(strip $(LOCAL_PLATFORM_SYSROOT_FLAGS))' CPPFLAG=$(strip $(LOCAL_PLATFORM_CPP)) && $(COMMANDS_CP) -vPf *.so* $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/$(PLATFORM_NDS_LIB) && $(COMMANDS_CP) -vPf $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/zlib/*.so* $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/libs && $(COMMANDS_CP) -vPf $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/libs/libz.so $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/libs/zlib.so && $(COMMANDS_CP) -vPf $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/zlib/*.so* $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/lib && $(COMMANDS_CP) -vPf $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/lib/libz.so $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/lib/zlib.so
endif
	
else
zlibSharedLib:
	echo "Do Nothing"

zlibStaticLib:
	echo "Do Nothing"	
endif

#The below code is to compile PNG .SO's
ifeq ($(strip $(PLATFORM_PNG_SHARED_LIB)), used)
pngStaticLib:

ifeq ($(USE_PRECOMPILED_LIBPNG), YES)
	-@echo "Do Nothing"
else

	-@echo "Compiling STATIC PNG"
	-@if [ ! -d $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/$(PLATFORM_NDS_LIB) ];\
		then $(COMMANDS_MKDIR_EX)$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/$(PLATFORM_NDS_LIB); fi
	cd $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/png && ./configure --enable-static --disable-shared --host=$(strip $(ARCH)-$(strip $(NDS_HOST))) CC=$(strip $(LOCAL_PLATFORM_CC)) CFLAGS=-L$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/zlib/ CPPFLAGS=-I$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/zlib --includedir=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/zlib  && $(NDS_MAKE)
	-@if [ ! -d $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/libs ];\
               then $(COMMANDS_MKDIR_EX)$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/libs; fi\
         && $(COMMANDS_CP) -vPf $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/png/.libs/*.a*   $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/libs
	-@if [ ! -d $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/lib ];\
               then $(COMMANDS_MKDIR_EX)$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/lib; fi\
         && $(COMMANDS_CP) -vPf $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/png/.libs/*.a*   $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/lib
		 
endif
	
pngSharedLib:
ifeq ($(USE_PRECOMPILED_LIBPNG), YES)
	-@echo "Do Nothing"	
else

	-@echo "Compiling SHARED PNG"
	-@if [ ! -d $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/$(PLATFORM_NDS_LIB) ];\
                then $(COMMANDS_MKDIR_EX)$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/$(PLATFORM_NDS_LIB); fi
	cd $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/png && ./configure --enable-shared --host=$(strip $(ARCH)-$(strip $(NDS_HOST))) CC=$(strip $(LOCAL_PLATFORM_CC)) CFLAGS=-L$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/zlib/ CPPFLAGS=-I$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/zlib --includedir=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/zlib  && $(NDS_MAKE)
	-@if [ ! -d $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/libs ];\
               then $(COMMANDS_MKDIR_EX)$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/libs; fi\
         && $(COMMANDS_CP) -vPf $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/png/.libs/*.so*   $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/libs
	-@if [ ! -d $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/lib ];\
               then $(COMMANDS_MKDIR_EX)$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/lib; fi\
         && $(COMMANDS_CP) -vPf $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/libShared/png/.libs/*.so*   $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/lib

endif
	-@echo "Do Nothing"
	
else
pngSharedLib:
	echo "Do Nothing"

pngStaticLib:
	echo "Do Nothing"	
endif

# In Android environment we don't require Graphics functionality, while doing cleanup activity this shall be rectified
ifeq (used, $(strip $(FEATURE_ANDROID_SUPPORT)))
COMPONENT_CC_DEFINES+=ANDROIDTV_SUPPORT_TEMP_FIX
endif

ifeq ($(ENABLE_LP64_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_LP64_SUPPORT
endif


ifeq ($(strip $(DAVINCI_DEBUG_ENABLED)), yes)
#***************************************************************************
#    Use GRAPHICS_DEBUG_USE_PRINTF to use print instea of XDebug           #
#***************************************************************************
COMPONENT_CC_DEFINES+=GRAPHICS_DEBUG
ifneq ($(strip $(DEBUG_LOG_APP_PERFORMANCE)), on)
COMPONENT_CC_DEFINES+=GFX_CLIENT_DEBUG
endif

ifeq ($(strip $(DRIVERS_API)), cdi)
ifeq ($(strip $(FEATURE_SHIM_2_0)), used)

ifeq ($(strip $(DAVINCI_DEBUG_RUNTIME_SUPPORT)), no)
else
COMPONENT_CC_DEFINES+=DAVINCI_DEBUG_RUNTIME_SUPPORT
install_config: all
	echo "copying gfx.cfg to config dir"
	mkdir -p $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/config
	cp -f $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/davinci/code/gfx.cfg $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/config/gfx.cfg
endif

endif
endif
COMPONENT_CC_DEFINES+=DAVINCI_DEBUG_ENABLED
endif

# Enable the below 2 lines to enable MONOTYPE MEMORY PROFILING
#COMPONENT_CC_DEFINES+=GRAPHICS_DEBUG_USE_PRINTF
#COMPONENT_CC_DEFINES+=ENABLE_LOCAL_MONOTYPE_FONT_ENGINE_MEMORY_PROFILING

# For Iframe caching on CDI platform
ifdef PLATFORM_GRAPHICS_IFRAME_CACHE_SIZE
COMPONENT_CC_DEFINES+=GRAPHICS_IFRAME_CACHE_USED
COMPONENT_CC_DEFINES+=GRAPHICS_IFRAME_CACHE_SIZE=$(PLATFORM_GRAPHICS_IFRAME_CACHE_SIZE)
endif

# For Gnu malloc on CDI platform
ifdef PLATFORM_GRAPHICS_GLIB_MALLOC_USED
COMPONENT_CC_DEFINES+=GRAPHICS_GLIB_MALLOC_USED
endif

ifneq ($(filter $(EVOLUTION_PROCESS_TYPE),QT_PROCESS CMAF_PROCESS),)
COMPONENT_CPP_OPTIONS_ADD += -fPIC
COMPONENT_CC_OPTIONS_ADD += -fPIC
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include src.mk
include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################


