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
COMPONENT_NAME:=abr_real

-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk


NDS_USE_CPP:=YES

#*********************************************************
# Set the NDS_CODE_ORIGIN variable
#*********************************************************
NDS_CODE_ORIGIN:=UK

#*********************************************************
# Compiler defines for this component
#*********************************************************
###########################################################
# FIXME: The CC Defines below is copied to abr_real.
# These need optimizing.
#
# NOTE: Remember to change in both places until the
# optimization is done.
###########################################################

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
COMPONENT_CC_DEFINES += ABR_BYTE_RANGE_SUPPORTED

# Note: Following options enable logging of blobs of data (like manifest files)
# for extraction later. This reqires zlib for compressing the blob before
# sending out to the log stream.
#
# COMPONENT_CC_DEFINES += ABR_ENABLE_DUMP_BLOB_TO_LOG # Adds ABR_ENABLE_COMPRESS_UTIL
# COMPONENT_CC_DEFINES += ABR_ENABLE_COMPRESS_UTIL # Needs zlib

# Note: Enable the following CC DEFINE to revert to use of 32bit time related types
# In case of platforms found to be excessively slow or encountering regressions with
# the 64bit versions.
# COMPONENT_CC_DEFINES += ABR_USE_32BIT_TIME_TYPES

ifneq (,$(filter release, $(NDS_BUILD_TYPE)))
  COMPONENT_CC_DEFINES += NDEBUG
else
  COMPONENT_CC_DEFINES += ABR_ENABLE_LOGGING
endif

# Enable ABR production logging for HIP only
ifneq (,$(filter HYBRID_IP, $(FUSION_PROFILE_DEFINES)))
ifneq (,$(filter YES, $(DIAG_PROD_LOGS)))
  COMPONENT_CC_DEFINES += ABR_LOG_PRODUCTION
endif
endif

# The 'dumping blob to log' needs zlib to compress.
ifneq (,$(findstring ABR_ENABLE_DUMP_BLOB_TO_LOG, $(COMPONENT_CC_DEFINES)))
ifeq (,$(findstring ABR_ENABLE_COMPRESS_UTIL, $(COMPONENT_CC_DEFINES)))
COMPONENT_CC_DEFINES += ABR_ENABLE_COMPRESS_UTIL
endif
endif

BSKYB_DERIVATIVES = BSKYB_%
ETHANE_DERIVATIVES = EE_%
HIP_DERIVATIVES = HIP_%
UPC_DERIVATIVES = UPC_%

# BSKYB and ETHANE derivatives have external DRM handling, use stream flags
# and default HLS extension to m3u8
ifeq (,$(filter $(BSKYB_DERIVATIVES) $(ETHANE_DERIVATIVES) $(HIP_DERIVATIVES) $(UPC_DERIVATIVES), $(NDS_MW_PROJECT)))
COMPONENT_CC_DEFINES += ABR_INTERNAL_DRM_HANDLING
else
COMPONENT_CC_DEFINES += ABR_USE_STREAM_FLAGS
COMPONENT_CC_DEFINES += ABR_USE_DEFAULT_EXTENSION_M3U8
endif

ifeq (UPC_GATEWAY,$(filter $(UPC_DERIVATIVES), $(NDS_MW_PROJECT)))
COMPONENT_CC_DEFINES += MSCQ189287_CLOCK_MONOTONIC_NOT_SUPPORTED
COMPONENT_CC_DEFINES += BROKEN_VHM_DYNAMIC_MANIFESTS
endif

# Set EXCLUDE_DEFAULT_URL_BUILDER_FACTORY to *non-empty* to
# not compile UrlBuilderFactory.cpp so that client components
# can provide custom UrlBuilderFactory.
ifneq (,$(filter HYBRID_IP, $(FUSION_PROFILE_DEFINES)))
EXCLUDE_DEFAULT_URL_BUILDER_FACTORY:="TRUE"
endif

# To identify the FUSION HOST
ifeq ($(NDS_BUILD_SYSTEM),FUSION)
COMPONENT_CC_DEFINES += HOST_FUSION
endif

# Modify the thread priority of threads created by the ABR
# client to match the priority of the threads in the FUSION
# stack that will be calling them
COMPONENT_CC_DEFINES += ABR_CLIENT_THREAD_PRIORITY=5

# Force the cpu thread affinity for ABR Threads on specific platforms
CPU_AFFINITY_PROJECTS = EE_AMI_DE%
ifneq ("",$(filter $(CPU_AFFINITY_PROJECTS), $(NDS_MW_PROJECT)))
COMPONENT_CC_DEFINES += ABR_CPU_AFFINITY=2
$(info ABR_THREAD_AFFINITY: Forcing ABR threads to run on selected CPU)
else
$(info ABR_THREAD_AFFINITY: ABR thread affinity has not been specified)
endif

#*********************************************************
# We're going to build libabr.a using the bild.mk supplied
# by the ABR client, to ensure that the same build method
# is used in all environments.
#*********************************************************
ABR_PATH=components/$(LIBRARIES_CMPDIR_abr)
ABR_BUILD_DIR=$(NDS_ROOT)/$(ABR_PATH)
export ABR_DIR=$(ABR_BUILD_DIR)
ABR_OUTPUT_DIR=$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/$(NDS_BUILD_TYPE_$(COMPONENT_NAME))/$(ABR_PATH)
ABR_INPUT_DIR=..

ABR_REAL_LIBNAME=libabr_real.a

#*********************************************************
# Include paths for this component
#*********************************************************


ifneq (, $(filter BigEndian, $(NDS_PLATFORM_ENDIAN)))
export ENDIAN=BIG
else
export ENDIAN=LITTLE
endif

export AR_FLAGS=$(LOCAL_PLATFORM_AR_FLAGS)

ifeq ($(NDS_USE_PARALLEL_BUILD),YES)
PARALLELISM=-j$(NDS_PARALLEL)
else
PARALLELISM=-j1
endif


#Setting dependency for all:: ensures that the library is made by build_libabr_real by build.mk before the libabr.a is compiled.
install:: build_libabr_real

build_libabr_real:
	@echo
	@echo +++++ Going to compile ABR client library +++++
	@echo
	mkdir -p $(ABR_OUTPUT_DIR)/src/abr_real
	echo 'CFLAG_BUILD_OPTS=$(LOCAL_PLATFORM_CPP_FLAGS)' > $(ABR_OUTPUT_DIR)/fusion_build.opts;
	echo 'CFLAG_BUILD_OPTS_LIB=$$(CFLAG_BUILD_OPTS) -fno-exceptions -fno-rtti' >> $(ABR_OUTPUT_DIR)/fusion_build.opts;
	$(MAKE) $(PARALLELISM) --directory=$(ABR_BUILD_DIR)/src --makefile=build.mk CC="$(LOCAL_PLATFORM_CC)" CXX="$(LOCAL_PLATFORM_CPP)" AR="$(LOCAL_PLATFORM_AR)" LIBRARY_NAME="$(ABR_REAL_LIBNAME)" BUILD_OPTS=$(ABR_OUTPUT_DIR)/fusion_build.opts OBJ_DIR=$(ABR_OUTPUT_DIR)/src/abr_real EXCLUDE_DEFAULT_URL_BUILDER_FACTORY=$(EXCLUDE_DEFAULT_URL_BUILDER_FACTORY)

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/hosts/$(NDS_HOST)/commands.mk
-include $(PLATFORMS_TOOLS_ROOT)/$(NDS_FUSIONOS)/BLD_$(NDS_PLATFORM)/platform_cfg/$(NDS_HOST)/$(NDS_PLATFORM_ENDIAN)/$(NDS_PLATFORM_ENDIAN).mk
include $(PLATFORMS_TOOLS_ROOT)/$(NDS_FUSIONOS)/BLD_$(NDS_PLATFORM)/platform_cfg/$(NDS_HOST)/platform.mk


###################
# End of makefile #
###################

