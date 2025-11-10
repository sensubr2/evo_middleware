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
#  Description  :  Script to compile MHC SDLM Client component C sources
#                  and libraries into an executable.
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version.
#
##############################################################################
#
#  Symbols defined in this script
#  --------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_NAME                       Name of the component process
#  COMPONENT_INCLUDE_PATHS              Include path for header files used by
#                                       this component
#  COMPONENT_CC_DEFINES                 Compiler defines for this component
#                                       this component
#  COMPONENTS_DIR                       Component root directory
#  NDS_BUILD_TYPE_TMP_INITAL            Initial of build type
#  NDS_BUILD_TYPE_TMP                   Type of build
#  COMPONENT_LIBRARY_NAME               Library name which is overwriting the
#                                       component name
#  RCS_ID_STR
#
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  NDS_PROJECT                          Project name
#  NDS_BUILD_TYPE                       Type of build
#  PLATFORM_IDENTIFIER                  What chipset is being compiled
#  NDS_ROOT                             Root of cygwin drive
#
##############################################################################
#This is to get the directory path listing for the different components

include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

COMPONENTS_DIR:= $(NDS_ROOT)/components
SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_mhc_sdlm_client)
SOURCE_OFFSET:=./

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := mhc_sdlm_client

#*********************************************************
# Compiler defines for this component - common
#*********************************************************
COMPONENT_CC_DEFINES:=
COMPONENT_CC_DEFINES+=SDLM_BUILD_TYPE="\"$(NDS_BUILD_TYPE)\""
COMPONENT_CC_DEFINES+=SDLM_BUILD_TARGET="\"$(NDS_PLATFORM)\""
#COMPONENT_CC_DEFINES+=VERSION_STR="\"$(SDLM_VERSION)\""

ifeq (used, $(strip $(FEATURE_CMAF_2_0)))
COMPONENT_CC_DEFINES+= ENABLE_MHC_SDLM_CLIENT
ENABLE_MHC_SDLM_CLIENT:= used
COMPONENT_CC_DEFINES+= FEATURE_CMAF_2_0
endif

ifeq ($(BUILD_UNIT_TEST), yes)
include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_mhc_sdlm_client)/mhc_sdlm_client_libraries.mk
COMPONENT_SOURCE_LIBRARIES += mhc_sdlm_test
COMPONENT_CC_DEFINES += BUILD_UNIT_TEST
endif

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhc_sdlm_client)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_mhc_sdlm_client)/code/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_mhc_sdlm_client)/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_mhc_sdlm_client)/code/dbus_adaptor

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhc)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhc_evolution)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_systemstring)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)

ifneq (cdi,$(DRIVERS_API))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf_hdi)
endif

ifeq ($(CMCF_INC_STDINT), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf_std_int)
endif

ifeq ($(CMCF_INC_STDBOOL), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf_std_bool)
endif

## OTA Status should be posted to VWS-NWM
ifeq ($(ALIGN_WITH_OVP), on)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_vws)/core/nwm/inc
endif

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/memman/src
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/memman/src/hlp
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemconfig/src
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemutil/src/common
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/ciscosafec/include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/VGV/include
COMPONENT_INCLUDE_PATHS += $(QT_DIR)/include/dbus-c++-1/

#*********************************************************
# If component is build in debug mode then enable debug
# level for MHC SDLM Client. maximum levels 9
#*********************************************************

#ifeq (debug, $(NDS_BUILD_TYPE))
ifeq ($(ENABLE_LP64_SUPPORT),used)
SDLM_DEBUG_LEVEL:=0
DIAG_DEBUG_LEVEL:=0
else
SDLM_DEBUG_LEVEL:=9
DIAG_DEBUG_LEVEL:=9
endif
COMPONENT_CC_DEFINES+=SDLM_DEBUG_LEVEL=$(SDLM_DEBUG_LEVEL)
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(DIAG_DEBUG_LEVEL)
#endif

include src.mk


default : all
all:: convert_xml_to_cpp

convert_xml_to_cpp: $(SOURCE_LOCATION)/code/dbus_adaptor/dbusserverstub.h

$(SOURCE_LOCATION)/code/dbus_adaptor/dbusserverstub.h: $(SOURCE_LOCATION)/code/dbus_adaptor/msc.xml
	@echo "Generating header file from MHC SDLM Client msc.xml xml for libdbusc++ $< ..."
	$(QT_DIR)/bin/dbusxx-xml2cpp $^ --adaptor=$@

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk

###################
# End of Makefile #
###################

