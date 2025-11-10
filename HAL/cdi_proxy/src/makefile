#
# Name of the top library
#
#CQ=>ULive00981777-compilation compatible for latest CDI includes v1.31
#CQ=>ULive01724506 - Change the include path for CDI headers - CI_005
#
#LIB_TARGET_NAME = cdi_proxy
#platform:=mipsel-uclinux-gcc
#platform:=win32
COMPONENT_NAME:= cdi_proxy
NDS_BUILD_ROOT:=./Lib

include src.mk

  
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
include $(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)/shim_config.mk

#*********************************************************
# Compiler defines for this component
#*********************************************************

COMPONENT_CC_DEFINES+=
COMPONENT_CC_DEFINES+=CDI_PROXY_BUILD_TARGET="\"$(NDS_BUILD_TYPE)\""
COMPONENT_CC_DEFINES+=CDI_PROXY_BUILD_TYPE="\"$(NDS_PLATFORM)\""
ifeq ($(UPGRADE_TO_CDI_ISSUE_10),used)
COMPONENT_CC_DEFINES+=CDI_ISSUE_10_SUPPORT
endif

ifneq ($(CDI_ISSUE_VERSION),6)
COMPONENT_CC_DEFINES+=SHIM_CONFIG_CDI_ISSUE=15
endif

ifeq ($(BOX_TYPE),zapper)
ifeq ($(SHIM_MS_STUBS), used)
COMPONENT_CC_DEFINES+=MS_STUBS_INCLUDE
endif
endif

#*********************************************************
# List of libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*********************************************************

#COMPONENT_SOURCE_LIBRARIES:=sim_toolbox_src 

#*********************************************************
# Include paths for this component
#*********************************************************

COMPONENT_INCLUDE_PATHS:= ../inc 
COMPONENT_INCLUDE_PATHS+= $(NDS_ROOT)/
ifeq ($(FEATURE_SHIM_2_0), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_HDI_CDI_SHIM_2_0)
else
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi2cdi_shim)
endif

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_CDI)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)

ifeq ($(ENABLE_LP64_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_LP64_SUPPORT
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
endif

#include ./make.rules.$(platform)

ifeq  ($(wildcard $(NDS_ROOT)/version.h),)
    COMPONENT_CC_DEFINES+=OLD_VERSION_CONFIG
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################
