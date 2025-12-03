#############################################################################
#  Copyright (c) 2022  : Synamedia Ltd
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in Synamedia Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  makefile
#  Version      :
#  Type of file :  makefile
#  Description  :  Script to compile iris-impl-evo test C sources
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
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_C_FILES                    List of ".c" files to be compiled
#  DAI_COMP_ROOT                        Component directory Path
#  DAI_ROOT                             Root directory
#
##############################################################################

export IRIS_IMPL_DIR := $(DAI_ROOT)
export DAI_BUILD_SYSTEM_DIR := $(DAI_ROOT)/build/pc/build_system
export LIBRARY_DIR_MKFILE_PATH := $(DAI_ROOT)/build/pc/iris-impl-libraries-path.mk

# EVO_REPO_CODE_DIR can be overrided by export on command line
EVO_REPO_CODE_DIR ?= $(DAI_ROOT)/..
export COMPONENTS_DIR := $(EVO_REPO_CODE_DIR)/build_system/components
$(warning INFO: COMPONENTS_DIR is '$(COMPONENTS_DIR)')

export NDS_ROOT := $(EVO_REPO_CODE_DIR)/build_system
export NDS_PROJECT := mor
export DRIVERS_API:=cdi
# Enable NVRAM Storage functionality in evo test code
export FEATURE_EPGE_NVRAM_TLV_FORMAT := used
# Enable CLIENT PLUGIN split architructure in evo test code
export IRIS_CLIENT_PLUGIN_ARCH := used
export IRIS_SDK:=on
export IRIS_FLASH_FS_SUPPORT:= used

# Enable IP and CURL functionality in evo test code
ifeq ($(IRIS_IP_SUPPORT),used)
export IRIS_IP_SUPPORT:=used
export ENABLE_IRIS_MPL_IP_SUPPORT:=used
export ENABLE_IRIS_MPL_XML_PARSER:=used
export MHC_HTTP_WRAPPER_USES:= HTTP_LIBCURL
export FEATURE_IP_SECURE_SOCKETS := used
export ENABLE_IRIS_MPL_HTTP_WRAPPER:=used
endif
export IRIS_DISABLE_FOR_PAM_DEFAULT_VALUE:=used
## DEPENDENT_LIBRARIES_PATH included by build/pc/iris-impl-libraries-path.mk.
## This is to get LIBRARIES_INCDIR_* paths which point to CORE header paths.
## This also includes defines.mk which causes some issues so directly hardcoding
## paths below (since this path does not change, this should be OK).
# export DEPENDENT_LIBRARIES_PATH := $(EVO_REPO_CODE_DIR)/projects/$(NDS_PROJECT)/libraries.mk

export LIBRARIES_INCDIR_ucos_wrap:=ucos_wrap/inc
export LIBRARIES_INCDIR_api_4_0:=evo_middleware/core/api_4_0/inc
export LIBRARIES_INCDIR_cdi:=cdi/include
export LIBRARIES_INCDIR_hdi_4_0:=hdi4/INC
export LIBRARIES_INCDIR_xtvser:=xtv/xtvser/inc
export LIBRARIES_INCDIR_casm:=casm/inc
export LIBRARIES_INCDIR_core_4_0:=evo_middleware/core/core_4_0/include
export LIBRARIES_INCDIR_ciscosafec:=ciscosafec/include
export LIBRARIES_INCDIR_psclite=psclite
export LIBRARIES_INCDIR_storage_util=storage_util

# Enabling below export will get PROJECT_DEFINES from real project defines.mk.
# export PROJECT_DEFINES_MK_PATH := $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk
# But there are some issues due to minor issues in existing project defines.
# So we only take IRIS specific feature flags and PROJECT_DEFINES in unit test.
export PROJECT_DEFINES_MK_PATH := $(DAI_ROOT)/projects/iris_defines.mk

# iris-impl-cc-defines.mk depends on NDS_BUILD_TYPE
ifneq (,$(strip $(DAI_BUILD_TYPE)))
  export NDS_BUILD_TYPE ?= $(DAI_BUILD_TYPE)
endif
$(warning "INFO: NDS_BUILD_TYPE is $(NDS_BUILD_TYPE)")

#*********************************************************
# List of paths needed by IRIS-2.0 makefiles
#*********************************************************
export LIBIRIS_REL_TO_IMPL_DIR:=deps/iris-sdk
export LIBIRIS_REL_DIR:=iris-wrapper-evo/$(LIBIRIS_REL_TO_IMPL_DIR)
export LIBIRIS_DIR:=$(COMPONENTS_DIR)/$(LIBIRIS_REL_DIR)

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# List of make files to be included.
#*********************************************************
include iris-impl-test-libraries-path.mk
-include $(DEPENDENT_LIBRARIES_PATH)

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME:= iris-impl-evo-test

#*********************************************************
# Compiler defines for this process
#*********************************************************

export FEATURE_MHC_SUPPORT := used

PROJECT_DEFINES += ENABLE_XTV6_SUPPORT  # Needed for xtv and tv_core.h headers
PROJECT_DEFINES += CDI                  # For pthread based systemutil_thread.h

# For 64bit platforms, enable ENABLE_LP64_SUPPORT as some typedefs depend on it
ifneq (, $(filter LINUX_PC_X86_64BIT, $(DAI_PLATFORM)))
PROJECT_DEFINES += ENABLE_LP64_SUPPORT
endif

# Import IRIS Client related defines
include $(PROJECT_DEFINES_MK_PATH)

#enable assert in tests so that test crashes if an assert fails
PROJECT_DEFINES += IRIS_LOG_ENABLE_ASSERT

# enable VERBOSE logging of IRIS-IMPL when running component tests
PROJECT_DEFINES += ENABLE_IRIS_IMPL_UTIL_VERBOSE_LOGGING

# enable VERBOSE logging from component test code
# PROJECT_DEFINES += ENABLE_TEST_VERBOSE_LOGGING

# enable CDI system call redirection to dai-mpl-cdi-mock.c
PROJECT_DEFINES += MPL_TEST_CDI_MOCK_USED

PROJECT_DEFINES += COMPONENT_TEST_ENABLED

# Include test double headers
MPL_TEST_ONLY_INCLUDE_PATHS := $(IRIS_IMPL_DIR)/test/include_doubles/

# For PC compilation, we provide our own ioctl_magic.h and other platform headers
# which are not available by default in linux.
ifeq (LINUX_PC, $(findstring LINUX_PC, $(DAI_PLATFORM)))
PROJECT_DEFINES += CDI_IOCTL_DEFINITIONS=\"$(IRIS_IMPL_DIR)/test/pc_include/ioctl_magic.h\"
MPL_TEST_ONLY_INCLUDE_PATHS += $(IRIS_IMPL_DIR)/test/pc_include
endif

export PROJECT_DEFINES
export MPL_TEST_ONLY_INCLUDE_PATHS

#*********************************************************
# Compiler defines for this component
#*********************************************************
COMPONENT_CC_DEFINES :=
# Include impl cc defines
include $(IRIS_IMPL_DIR)/build/iris-impl-cc-defines.mk


#*********************************************************
# Build options
#*********************************************************

#*********************************************************
# List of files to be compiled.
#*********************************************************
include src.mk

#*********************************************************
# List of libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*********************************************************
# component under test
COMPONENT_SOURCE_LIBRARIES := iris-wrapper-evo

# Open source
COMPONENT_SOURCE_LIBRARIES += cunit

COMPONENT_SOURCE_LIBRARIES += irisw-mwif-and-cdi-mock
COMPONENT_SOURCE_LIBRARIES += irisw-iris-sdk-mock

#*********************************************************
# Include paths for this component
#*********************************************************
# Open source headers
# CUNIT must be before CORE to avoid picking old CUNIT headers from CORE
COMPONENT_INCLUDE_PATHS+=$(IRIS_IMPL_DIR)/test/deps/cunit/v2_1_3/inc

# Dependent component headers
# EVOLUTION interfaces used to support IRIS MPL LIVE AV Viewing functional group
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)   # for api_dai_sdk.h
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap) # for ucos.h
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)  # for xconn.h database.h

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)      # for ca_core.h
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)   # for hditype.h
# XTV has a type.h which defines TRUE using enum so we want XTV to be after hdi4/INC
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)    # for xt_t048.h
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/../../xinc                    # for xtvtypes.h used by xt_t048.h
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ciscosafec)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/evo_middleware/core/core_4_0/core_iris_wrapper
COMPONENT_INCLUDE_PATHS +=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/src/server/evo # for ldai_tms.h

# IRIS-IMPL component interface headers
COMPONENT_INCLUDE_PATHS+=$(IRIS_IMPL_DIR)/inc

# IRIS-IMPL component internal headers
COMPONENT_INCLUDE_PATHS+=$(IRIS_IMPL_DIR)/src/inc
COMPONENT_INCLUDE_PATHS+=$(IRIS_IMPL_DIR)/src/iris-mpl/iris-mpl-live/inc
COMPONENT_INCLUDE_PATHS+=$(IRIS_IMPL_DIR)/src/iris-mpl/iris-mpl-data/inc

# IRIS-SDK User API and MPL interface headers
ifeq ($(strip $(IRIS_CLIENT_PLUGIN_ARCH)), used)
ifeq (,$(strip $(LIBIRIS_DIR)))
    $(error "LIBIRIS_DIR must be set")
endif
COMPONENT_INCLUDE_PATHS+=$(LIBIRIS_DIR)/inc
COMPONENT_INCLUDE_PATHS+=$(LIBIRIS_DIR)/src/iris-mpl/inc
else
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/dai-sdk-evo/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/dai-sdk-evo/src/dai-sdk-port/dai-sdk-mpl/inc
endif

# IRIS-IMPL component test headers
COMPONENT_INCLUDE_PATHS+=$(IRIS_IMPL_DIR)/test
COMPONENT_INCLUDE_PATHS+=$(IRIS_IMPL_DIR)/test/irisw-mwif-and-cdi-mock
COMPONENT_INCLUDE_PATHS+=$(IRIS_IMPL_DIR)/test/irisw-iris-sdk-mock

# Internel EVO MW dependency for IRIS-IMPL.
COMPONENT_INCLUDE_PATHS +=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS +=$(COMPONENTS_DIR)/FOS_INC

# Unit testing defines MPL_TEST_ONLY_INCLUDE_PATHS to provide path to some platform
# header files and auto-generated middleware includes so include them if defined.
ifdef MPL_TEST_ONLY_INCLUDE_PATHS
COMPONENT_INCLUDE_PATHS+=$(MPL_TEST_ONLY_INCLUDE_PATHS)
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
$(warning INFO: including process.mk)
include $(DAI_BUILD_SYSTEM_DIR)/process.mk

###################
# End of makefile #
###################
