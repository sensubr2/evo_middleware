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
#  Description  :  Script to compile information_services SIM library component C
#                  sources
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
COMPONENTS_DIR:=$(NDS_ROOT)/components

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************
#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME:=abr_legacy

-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk

include src.mk

ifneq ($(NDS_BUILD_SYSTEM),FUSION)
default: all
endif


NDS_USE_CPP:=YES

#*********************************************************
# Set the NDS_CODE_ORIGIN variable
#*********************************************************
NDS_CODE_ORIGIN:=UK

#*********************************************************
# Compiler defines for this component
#*********************************************************
COMPONENT_CC_DEFINES:=
COMPONENT_CC_DEFINES += ABR_NO_BOOST
#COMPONENT_CC_DEFINES += ABR_NO_STL
COMPONENT_CC_DEFINES += ABR_STANDARD_MALLOC
COMPONENT_CC_DEFINES += ABR_USE_DECODER_CLOCK
#COMPONENT_CC_DEFINES += ABR_DISABLE_DEMUX
COMPONENT_CC_DEFINES += ABR_ENABLE_DASH_MPD_SUPPORT
COMPONENT_CC_DEFINES += ABR_USE_PUGI_XML
COMPONENT_CC_DEFINES += ABR_ENABLE_HLS_M3U8_SUPPORT
#COMPONENT_CC_DEFINES += ABR_ISOBMFF_FILE_DELIVERY
COMPONENT_CC_DEFINES += ABR_GET_RESPONSE_HEADER_SUPPORTED
COMPONENT_CC_DEFINES += ABR_HSS_SUPPORT_IPv4_ONLY

ifneq ( , $(filter release, $(NDS_BUILD_TYPE)))
  COMPONENT_CC_DEFINES += NDEBUG
else
  COMPONENT_CC_DEFINES += ABR_ENABLE_LOGGING
endif

#*********************************************************
# List of libraries required by this component:
#*********************************************************
COMPONENT_SOURCE_LIBRARIES:=

COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES
COMPONENT_SOURCE_LIBRARIES+=$(ABR_REAL_LIBNAME)
COMPONENT_PREBUILT_OBJECTS+=$(ABR_REAL_LIBNAME)


#*********************************************************
# Include paths for this component
#*********************************************************

#*********************************************************
# We're going to build libabr.a using the bild.mk supplied
# by the ABR client, to ensure that the same build method
# is used in all environments.
#*********************************************************
ABR_PATH=components/misc_libraries/abr_legacy
ABR_BUILD_DIR=$(NDS_ROOT)/$(ABR_PATH)
export ABR_DIR=$(ABR_BUILD_DIR)
ifeq ($(NDS_BUILD_SYSTEM),FUSION)
ABR_OUTPUT_DIR=$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/$(NDS_BUILD_TYPE_$(COMPONENT_NAME))/$(ABR_PATH)
else
ABR_OUTPUT_DIR=$(NDS_BUILD_ROOT)/$(ABR_PATH)
endif
ABR_INPUT_DIR=..

ABR_REAL_LIBNAME=libabr_legacy_real.a

ifneq (, $(filter BigEndian, $(NDS_PLATFORM_ENDIAN)))
export ENDIAN=BIG
else
export ENDIAN=LITTLE
endif

export AR_FLAGS=$(LOCAL_PLATFORM_AR_FLAGS)

ifeq ($(NDS_BUILD_SYSTEM),FUSION)
ifeq ($(NDS_USE_PARALLEL_BUILD),YES)
PARALLELISM=-j$(NDS_PARALLEL)
else
PARALLELISM=-j1
endif
else
PARALLELISM=-j1
endif

BUILD_SMOOTH_STREAMING="false"
ifeq ($(NDS_BUILD_SYSTEM),FUSION)
ifneq (,$(filter HOME_NETWORK_MS_SMOOTH_STREAMING,$(FUSION_PROFILE_DEFINES)))
BUILD_SMOOTH_STREAMING="true"
endif
else
ifeq ($(FEATURE_MS_SMOOTH_STREAMING),used)
BUILD_SMOOTH_STREAMING="true"
COMPONENT_CC_DEFINES+=HOME_NETWORK_MS_SMOOTH_STREAMING
endif
endif

ifeq ("false",$(BUILD_SMOOTH_STREAMING))
ifeq ($(NDS_BUILD_SYSTEM),FUSION)
install:: build_libabr_real
else
all:: build_libabr_legacy_real
endif
else
# If we need smooth streaming, build it as an exeternal library too

SSPK_OUTPUT_DIR=$(ABR_OUTPUT_DIR)
SSPK_INPUT_DIR=.
SSPK_WRAPPER_DIR=$(SSPK_OUTPUT_DIR)/SSPK_Wrapper
SSPK_SOURCE_DIR=$(SSPK_OUTPUT_DIR)/SSPK-release-V1_5

SSPK_WRAPPER_LIB=$(SSPK_WRAPPER_DIR)/src/libsspkwrapper.a

export LOCAL_PLATFORM_CPP_FLAGS

ifeq ($(NDS_BUILD_SYSTEM),FUSION)
install:: build_libabr_real build_sspk_wrapper
else
all:: build_libabr_legacy_real build_sspk_wrapper
endif

build_sspk_wrapper:
	@echo 
	@echo +++++ Going to compile SSPK and wrapper +++++
	@echo
	mkdir -p $(SSPK_WRAPPER_DIR)
	make $(PARALLELISM) -C $(ABR_BUILD_DIR)/src/SSPK_Wrapper -f build.mk CC=$(LOCAL_PLATFORM_CC) CXX=$(LOCAL_PLATFORM_CPP) AR=$(LOCAL_PLATFORM_AR) ZLIB_DIR=$(COMPONENTS_DIR)/misc_libraries/zlib BUILD_OPTS=$(ABR_OUTPUT_DIR)/fusion_build.opts VGCDRM_DIR=$(COMPONENTS_DIR)/security_services/vgdrm/inc SYSTEMCOMMON_DIR=$(COMPONENTS_DIR)/system_libraries/systemcommon/inc OBJ_DIR=$(SSPK_WRAPPER_DIR)
	
ifeq ($(NDS_BUILD_SYSTEM),FUSION)
COMPONENT_SOURCE_LIBRARIES+=$(SSPK_WRAPPER_LIB)
COMPONENT_PREBUILT_OBJECTS+=$(SSPK_WRAPPER_LIB)
endif
endif

build_libabr_legacy_real:
	@echo 
	@echo +++++ Going to compile ABR client library +++++
	@echo
	mkdir -p $(ABR_OUTPUT_DIR)/src
	echo 'CFLAG_BUILD_OPTS=$(LOCAL_PLATFORM_CPP_FLAGS)' > $(ABR_OUTPUT_DIR)/fusion_build.opts; 
	echo 'CFLAG_BUILD_OPTS_LIB=$$(CFLAG_BUILD_OPTS) -fno-exceptions -fno-rtti' >> $(ABR_OUTPUT_DIR)/fusion_build.opts; 
	$(MAKE) $(PARALLELISM) --directory=$(ABR_BUILD_DIR)/src --makefile=build.mk CC="$(LOCAL_PLATFORM_CC)" CXX="$(LOCAL_PLATFORM_CPP)" AR="$(LOCAL_PLATFORM_AR)" LIBRARY_NAME="$(ABR_REAL_LIBNAME)" BUILD_OPTS=$(ABR_OUTPUT_DIR)/fusion_build.opts OBJ_DIR=$(ABR_OUTPUT_DIR)/src

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
-include $(NDS_ROOT)/library.mk


###################
# End of makefile #
###################

