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
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk


#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************
#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME:=abr

-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk


ifneq ($(NDS_BUILD_SYSTEM),FUSION)


include src.mk

default: all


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
COMPONENT_CC_DEFINES += ABR_STANDARD_MALLOC
COMPONENT_CC_DEFINES += ABR_USE_DECODER_CLOCK
#COMPONENT_CC_DEFINES += ABR_DISABLE_DEMUX
COMPONENT_CC_DEFINES += ABR_ENABLE_DASH_MPD_SUPPORT
COMPONENT_CC_DEFINES += ABR_USE_PUGI_XML
COMPONENT_CC_DEFINES += ABR_ENABLE_HLS_M3U8_SUPPORT
#COMPONENT_CC_DEFINES += ABR_ISOBMFF_FILE_DELIVERY
COMPONENT_CC_DEFINES += ABR_HSS_SUPPORT_IPv4_ONLY
#
# Note: Following options enable logging of blobs of data (like manifest files)
# for extraction later. This reqires zlib for compressing the blob before
# sending out to the log stream.
#
# COMPONENT_CC_DEFINES += ABR_ENABLE_DUMP_BLOB_TO_LOG # Adds ABR_ENABLE_COMPRESS_UTIL
# COMPONENT_CC_DEFINES += ABR_ENABLE_COMPRESS_UTIL # Needs zlib
#

ifneq (,$(filter release, $(NDS_BUILD_TYPE)))
  COMPONENT_CC_DEFINES += NDEBUG
else
  COMPONENT_CC_DEFINES += ABR_ENABLE_LOGGING
endif

ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)
ifneq ($(findstring ABR_DRM_USING_KEYID_SUPPORT, $(PROJECT_DEFINES)), ABR_DRM_USING_KEYID_SUPPORT)
COMPONENT_CC_DEFINES += ABR_INTERNAL_DRM_HANDLING
endif
endif 

#*********************************************************
# List of libraries required by this component:
#*********************************************************
COMPONENT_SOURCE_LIBRARIES:=

COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES
COMPONENT_SOURCE_LIBRARIES+=$(ABR_REAL_LIBNAME)
COMPONENT_PREBUILT_OBJECTS+=$(ABR_REAL_LIBNAME)

# The 'dumping blob to log' needs zlib to compress.
ifneq (,$(findstring ABR_ENABLE_DUMP_BLOB_TO_LOG, $(COMPONENT_CC_DEFINES)))
ifeq (,$(findstring ABR_ENABLE_COMPRESS_UTIL, $(COMPONENT_CC_DEFINES)))
COMPONENT_CC_DEFINES += ABR_ENABLE_COMPRESS_UTIL
endif
endif

# Use of zlib by core abr files.
ifneq (,$(findstring ABR_ENABLE_COMPRESS_UTIL, $(COMPONENT_CC_DEFINES)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_zlib)
endif

#*********************************************************
# Include paths for this component
#*********************************************************

#*********************************************************
# We're going to build libabr.a using the bild.mk supplied
# by the ABR client, to ensure that the same build method
# is used in all environments.
#*********************************************************
ABR_PATH=components/$(LIBRARIES_CMPDIR_abr)
ABR_BUILD_DIR=$(NDS_ROOT)/$(ABR_PATH)
export ABR_DIR=$(ABR_BUILD_DIR)
ABR_OUTPUT_DIR=$(NDS_BUILD_ROOT)/$(ABR_PATH)
ABR_INPUT_DIR=..

ABR_REAL_LIBNAME=libabr_real.a

ifneq (, $(filter BigEndian, $(NDS_PLATFORM_ENDIAN)))
export ENDIAN=BIG
else
export ENDIAN=LITTLE
endif

export AR_FLAGS=$(LOCAL_PLATFORM_AR_FLAGS)

PARALLELISM=-j1

ZLIB_DIR_PATH=$(COMPONENTS_DIR)/common_utils/zlib
VGCDRM_DIR_PATH=$(COMPONENTS_DIR)/DRMA/include
SYSTEMCOMMON_DIR_PATH=$(COMPONENTS_DIR)/cmcf_evolution/inc

all:: build_libabr_real

build_libabr_real:
	@echo
	@echo +++++ Going to compile ABR client library +++++
	@echo
	mkdir -p $(ABR_OUTPUT_DIR)/src
	echo 'CFLAG_BUILD_OPTS=$(LOCAL_PLATFORM_CPP_FLAGS)' > $(ABR_OUTPUT_DIR)/fusion_build.opts;
	echo 'CFLAG_BUILD_OPTS_LIB=$$(CFLAG_BUILD_OPTS) -fno-exceptions -fno-rtti' >> $(ABR_OUTPUT_DIR)/fusion_build.opts;
	$(MAKE) $(PARALLELISM) --directory=$(ABR_BUILD_DIR)/src --makefile=build.mk CC="$(LOCAL_PLATFORM_CC)" CXX="$(LOCAL_PLATFORM_CPP)" AR="$(LOCAL_PLATFORM_AR)" LIBRARY_NAME="$(ABR_REAL_LIBNAME)" BUILD_OPTS=$(ABR_OUTPUT_DIR)/fusion_build.opts OBJ_DIR=$(ABR_OUTPUT_DIR)/src

else #FUSION

COMPONENT_SOURCE_LIBRARIES:= 
COMPONENT_SOURCE_LIBRARIES+= abr_real 

include abr_libraries.mk
endif 

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
-include $(NDS_ROOT)/library.mk


###################
# End of makefile #
###################

