#############################################################################
#  Copyright (c) 2011  : NDS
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
#  Description  :  Script to compile  Global Search Aggregator library component
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision: 1.0 $$Author: Sujit P $$Date: 26/11/2011 13:02:17 $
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
-include $(NDS_PROJECTS_ROOT)/$(NDS_PROJECT)/libraries.mk

#-include $(NDS_ROOT)/projects/$(CUSTOMER)/defines.mk

ifeq ($(NDS_BUILD_SYSTEM), FUSION)
        SSM_UPNP_MIDDLEWARE:=fusion
else
        COMPONENTS_DIR:= $(NDS_ROOT)/components
	SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_SSM_UPNP)
	SSM_UPNP_MIDDLEWARE:=evolution
endif

SOURCE_OFFSET:=src
PORT_OFFSET:=port
TEST_OFFSET:=test

include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************
#**************************************************************************
# If component is build in debug mode then enable default
# debug level for MHC. This needs to exported while
# compiling MHC source files in debug mode.
# Default value for this is '0'.
# Debug levels for MHC are
#       0. No severity is required.
#       1. Anything from which the STB cannot recover.
#       2. Critical errors from which there is no recovery code.
#       3. Intended for errors from which the component can recover.
#       4. Should be used for any unexpected flow.
#       5. To report major events in normal flow.
#       6. Exit level.
#       7. Entry level.
#       8. For return status.
#       9. For checking parameters.
#
#For setting the debug level at debug mode, DIAG_DEBUG_LEVEL value has
#to set at compilation time.
#**************************************************************************
ifeq (debug, $(NDS_BUILD_TYPE))
  ifneq (1, $(DIAG_DEBUG_LEVEL))
    ifneq (2, $(DIAG_DEBUG_LEVEL))
      ifneq (3, $(DIAG_DEBUG_LEVEL))
        ifneq (4, $(DIAG_DEBUG_LEVEL))
          ifneq (5, $(DIAG_DEBUG_LEVEL))
            ifneq (6, $(DIAG_DEBUG_LEVEL))
              ifneq (7, $(DIAG_DEBUG_LEVEL))
                ifneq (8, $(DIAG_DEBUG_LEVEL))
                  ifneq (9, $(DIAG_DEBUG_LEVEL))
                    DIAG_DEBUG_LEVEL:=0
                  endif
                endif
              endif
            endif
          endif
        endif
      endif
    endif
  endif
else
  DIAG_DEBUG_LEVEL:=0
endif
#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := SSM_UPNP_TEST

#*********************************************************
# Compiler defines for this component
#*********************************************************

# This configuration defines will be used only in Evolution.
ifneq ($(NDS_BUILD_SYSTEM), FUSION)

endif

ifeq ($(NDS_BUILD_TYPE),debug)
	COMPONENT_CC_DEFINES+=SSM_UPNP_COMPONENT_ENABLE_DEBUG_TRACE
endif
#*********************************************************
# If component is build in debug mode then enable debug
# level for MHC.
# Note: DO NOT CHANGE THIS, refer to top of this file.
#*********************************************************
ifneq ($(NDS_BUILD_SYSTEM), FUSION)
ifeq (debug, $(NDS_BUILD_TYPE))
#COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(DIAG_DEBUG_LEVEL)
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=9
else
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=0
endif
endif

#*********************************************************
# Generate inc/last_ssm_upnp_version.h if missing
#*********************************************************
ifeq (,$(wildcard inc/last_ssm_upnp_version.h))
	DUMMY:=$(shell echo "\#ifndef __LAST_SSM_UPNP_VERSION_H__" > ../test/inc/last_ssm_upnp_version.h)
	DUMMY:=$(shell echo "\#define __LAST_SSM_UPNP_VERSION_H__" >> ../test/inc/last_ssm_upnp_version.h )
	DUMMY:=$(shell echo "" >> ../test/inc/last_ssm_upnp_version.h )
	DUMMY:=$(shell echo "\#define SSM_UPNP_LAST_VERSION \"0.0.0\"" >> ../test/inc/last_ssm_upnp_version.h )
	DUMMY:=$(shell echo "\#define SSM_UPNP_FILES_CHANGED 0" >> ../test/inc/last_ssm_upnp_version.h )
	DUMMY:=$(shell echo "" >> ../test/inc/last_ssm_upnp_version.h )
	DUMMY:=$(shell echo "\#endif /*__LAST_SSM_UPNP_VERSION_H__*/" >> ../test/inc/last_ssm_upnp_version.h )
endif

#*********************************************************
# Include paths for this component
#*********************************************************
ifeq ($(NDS_BUILD_SYSTEM), FUSION)
	COMPONENT_INCLUDE_PATHS:= \
	$(COMPONENTS_DIR)/system_libraries/diag/inc \
	$(COMPONENTS_DIR)/system_libraries/memman/inc \
	$(COMPONENTS_DIR)/system_libraries/systemcommon/inc \
	$(COMPONENTS_DIR)/system_libraries/systemalarm/inc \
	$(COMPONENTS_DIR)/system_libraries/systemtime/inc \
	$(COMPONENTS_DIR)/system_libraries/systemlocator/inc \
	$(COMPONENTS_DIR)/system_libraries/systemobject/inc \
	$(COMPONENTS_DIR)/system_libraries/systemobject/mock/inc \
	$(COMPONENTS_DIR)/system_libraries/systemlang/inc \
	$(COMPONENTS_DIR)/system_libraries/systemitc/inc \
	$(COMPONENTS_DIR)/system_libraries/systemstring/inc \
	$(COMPONENTS_DIR)/system_libraries/systemutil/inc \
	../inc \
	../src/inc \
	./inc \
	$(COMPONENTS_DIR)/misc_libraries/upnp/inc \
	$(COMPONENTS_DIR)/misc_libraries/upnp/mock/upnp/inc \
	$(COMPONENTS_DIR)/system_control_and_diagnostics/sysinit/inc \
	$(COMPONENTS_DIR)/tests/CUnit-2.0-2/CUnit/Headers \
	$(COMPONENTS_DIR)/system_libraries/systemconfig/inc
else
	COMPONENT_INCLUDE_PATHS:=
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi4/INC
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/api_4_0/inc
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_SSM_UPNP)
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_upnp)
        COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/src/upnp/inc
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/network_wrap/src
     	COMPONENT_CC_DEFINES+=LINT_ERRORS_ONLY=
	COMPONENT_CC_DEFINES+=LINT_RESTORE=
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/cunit/code
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/UPNP/mock/upnp/inc
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/SSM_UPNP/test/inc
	#CMCF Include
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/cmcf_evolution/inc
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################

