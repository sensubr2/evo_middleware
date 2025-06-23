#############################################################################
#  Copyright (c) 2005  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  makefile
#  Version      :
#  Type of file :  makefile
#  Description  :  builder of RMF Server library
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version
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

#*********************************************************
# IMPORTANT: Must be the first definition in the file
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := icu
# This include must be right after the component name
ifeq ($(NDS_BUILD_SYSTEM), FUSION)
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
include ../../common_defs.mk

COMPONENT_PROSODY_ICU_OUTDIR := $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_BUILD_TYPE_$(COMPONENT_NAME))/$(LIBRARY_DYN_OUTDIR_$(COMPONENT_NAME))/components/$(LIBRARIES_DIR_$(COMPONENT_NAME))
endif

ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)
COMPONENTS_DIR:= $(NDS_ROOT)/components
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk
include ../../common_defs.mk

LIBRARIES_OUTDIR_icu = notification_services/xmppserver/src/server/prosody/icu
COMPONENT_PROSODY_ICU_OUTDIR := $(NDS_BUILD_ROOT)/components/$(LIBRARIES_DIR_$(COMPONENT_NAME))
endif




#*********************************************************
# Libraries (identified by a logical name) that this
# component needs to link into a final executable.
#*********************************************************

ICU_CONFIG_FLAGS:= --enable-debug=no --enable-release=yes
install:: LOCAL_PLATFORM_CC_FLAGS_NEW=`echo "$(LOCAL_PLATFORM_CC_FLAGS)" | sed -e 's/ *-DDEBUG / /g'` 
install:: LOCAL_PLATFORM_CPP_FLAGS_NEW=`echo "$(LOCAL_PLATFORM_CPP_FLAGS)" | sed -e 's/ *-DDEBUG / /g'` 

#NOTE: The TARGET='' is needed as this variable is used by DMS and by some makefile of the ICU library, so clean it that it will work correctly
install:: 
	@echo ++++++++++++++++++++++++++++++++++++++++++++++++++ Going to compile ICU libraries  test++++++++++++++++++++++++++++++++++++++++++++++++++
	$(COMMANDS_MKDIR) $(COMPONENT_PROSODY_ICU_OUTDIR)/icu-native
	$(COMMANDS_MKDIR) $(COMPONENT_PROSODY_ICU_OUTDIR)/icu-$(NDS_PLATFORM)

	echo "start set ======================="
	set
	echo "end set ======================="
	cd $(COMPONENT_PROSODY_ICU_OUTDIR)/icu-native;	TARGET='' $(COMPONENT_XMPPSERVER_THIRDPARTY)/c-package/icu/source/configure $(ICU_CONFIG_FLAGS) --enable-shared=yes --enable-static=no --enable-tracing=no  --enable-extras=no  --enable-icuio=no  --enable-layout=no  --enable-tests=no  --enable-samples=no; MAKEFLAGS='' TARGET='' $(MAKE) VERBOSE=1
	cd $(COMPONENT_PROSODY_ICU_OUTDIR)/icu-$(NDS_PLATFORM); TARGET=''	CC="$(LOCAL_PLATFORM_CC)" CFLAGS="$(LOCAL_PLATFORM_CC_FLAGS_NEW)"  CXX="$(LOCAL_PLATFORM_CPP)" CXXFLAGS="$(LOCAL_PLATFORM_CPP_FLAGS_NEW)"  $(COMPONENT_XMPPSERVER_THIRDPARTY)/c-package/icu/source/configure --enable-shared=yes --enable-static=no --enable-tracing=no  --enable-extras=no  --enable-icuio=no  --enable-layout=no  --enable-tests=no  --enable-samples=no --host=mipsel-linux --with-cross-build=$(COMPONENT_PROSODY_ICU_OUTDIR)/icu-native  $(ICU_CONFIG_FLAGS); MAKEFLAGS='' TARGET='' $(MAKE) VERBOSE=1
	#cd $(COMPONENT_PROSODY_ICU_OUTDIR)/icu-native;	TARGET='' $(COMPONENT_XMPPSERVER_THIRDPARTY)/c-package/icu/source/configure $(ICU_CONFIG_FLAGS) --enable-shared=yes --enable-static=no --enable-tracing=no  --enable-extras=no  --enable-icuio=no  --enable-layout=no  --enable-tests=no  --enable-samples=no; TARGET='' $(MAKE)  VERBOSE=1  $(MAKE_ARGS)
	#cd $(COMPONENT_PROSODY_ICU_OUTDIR)/icu-$(NDS_PLATFORM);	TARGET='' 	CC="$(LOCAL_PLATFORM_CC)" CFLAGS="$(LOCAL_PLATFORM_CC_FLAGS_NEW)"  CXX="$(LOCAL_PLATFORM_CPP)" CXXFLAGS="$(LOCAL_PLATFORM_CPP_FLAGS_NEW)"  $(COMPONENT_XMPPSERVER_THIRDPARTY)/c-package/icu/source/configure --enable-shared=yes --enable-static=no --enable-tracing=no  --enable-extras=no  --enable-icuio=no  --enable-layout=no  --enable-tests=no  --enable-samples=no --host==mipsel-linux --with-cross-build=$(COMPONENT_PROSODY_ICU_OUTDIR)/icu-native  $(ICU_CONFIG_FLAGS);	TARGET='' 	$(MAKE)  VERBOSE=1 $(MAKE_ARGS)
	
#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk



###################
# End of makefile #
###################


