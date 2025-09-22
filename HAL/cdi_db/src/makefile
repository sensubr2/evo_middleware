#
# Name of the top library
#
#LIB_TARGET_NAME = cdidb
#platform:=mipsel-uclinux-gcc
#platform:=win32
COMPONENT_NAME:= cdi_db
NDS_BUILD_ROOT:=./Lib

include src.mk

  
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

#*********************************************************
# Compiler defines for this component
#*********************************************************

COMPONENT_CC_DEFINES+=
COMPONENT_CC_DEFINES+=CDIDB_BUILD_TARGET="\"$(NDS_BUILD_TYPE)\""
COMPONENT_CC_DEFINES+=CDIDB_BUILD_TYPE="\"$(NDS_PLATFORM)\""

ifneq ($(strip $(NDS_BUILD_TYPE)),debug)
COMPONENT_CC_DEFINES+=RELEASE_BUILD_TO_CUSTOMER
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
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/cdi/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)


#include ./make.rules.$(platform)



#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################
