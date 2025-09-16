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

COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************
#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to 
# be updated
#*********************************************************

COMPONENT_NAME:=test_chain

#*********************************************************
# Compiler defines for this component
#*********************************************************

COMPONENT_CC_OPTIONS_ADD    :=
COMPONENT_CC_OPTIONS_REMOVE :=

COMPONENT_CC_DEFINES += $(CC_DEF) MSM_XDEBUG

ifeq ($(ENABLE_DISK), true)
COMPONENT_CC_DEFINES += $(CC_DEF) ENABLE_DISK
ifeq ($(ENABLE_PVR), true)
COMPONENT_CC_DEFINES += $(CC_DEF) ENABLE_PVR
endif
endif


#
# some default variables that define which source files will be compiled
#
USE_DYNAMIC_CATALOG=true
USE_DYNAMIC_GRID=true
USE_CDL=true
VERIF=stub

#
# include list of source files
#
include src.mk

#
# import the defines from mediastreamer src.mk variables to fusion2 variables
#
COMPONENT_CC_DEFINES+=$(CPPDEFINES)
COMPONENT_INCLUDE_PATHS+=$(CPPINCLUDES)
COMPONENT_C_FILES+=$(addprefix src/, $(SRCS))


#*********************************************************
# List of libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*********************************************************
# main comp
COMPONENT_SOURCE_LIBRARIES+=mediastreamer
COMPONENT_SOURCE_LIBRARIES+=xi64
COMPONENT_SOURCE_LIBRARIES+=xdebug2diag
COMPONENT_SOURCE_LIBRARIES+=msm_init
COMPONENT_SOURCE_LIBRARIES+=xosglue # used by test chain and osglue 
COMPONENT_SOURCE_LIBRARIES+=xtvfs_stub # TODO: remove this library (needed by test_msm)

ifeq ($(ENABLE_PVR), true)
COMPONENT_SOURCE_LIBRARIES+=metadata_temp
COMPONENT_SOURCE_LIBRARIES+=rasphigh_temp
COMPONENT_SOURCE_LIBRARIES+=xtt448_stub
endif

ifeq ($(VERIF), real)
COMPONENT_SOURCE_LIBRARIES+=verifier
COMPONENT_SOURCE_LIBRARIES+=verif_cdi_glue
COMPONENT_SOURCE_LIBRARIES+=n3t008_stub
else
ifeq ($(VERIF), stub)
COMPONENT_SOURCE_LIBRARIES+=verif_stub
COMPONENT_SOURCE_LIBRARIES+=osglue
else
# error - uknonw flag 
$(warning VERIF=$(VERIF) is not valid)
$(warning To compile with real verifier define VERIF=real)
$(warning To compile with stub verifier define VERIF=stub)
$(error )
endif
endif


# stubs
COMPONENT_SOURCE_LIBRARIES+=smp_stub
COMPONENT_SOURCE_LIBRARIES+=f2_mdm_stub
COMPONENT_SOURCE_LIBRARIES+=diag_log
COMPONENT_SOURCE_LIBRARIES+=SSM_COMMON
COMPONENT_SOURCE_LIBRARIES+=SSM_CLIENT
COMPONENT_SOURCE_LIBRARIES+=IPC_CLIENT
COMPONENT_SOURCE_LIBRARIES+=systemconfig
COMPONENT_SOURCE_LIBRARIES+=memman

ifeq ($(USE_CDL), true)
COMPONENT_SOURCE_LIBRARIES+=CDL
endif


#*********************************************************
# Include paths for this component
#*********************************************************

COMPONENT_INCLUDE_PATHS+= \
	$(COMPONENTS_DIR)/media_services/msm/xtv_temp/inc \
	$(COMPONENTS_DIR)/media_services/msm/xtv_temp/xtvser/inc \
	$(COMPONENTS_DIR)/media_services/msm/src/mediastreamer/inc \
	$(COMPONENTS_DIR)/system_libraries/systemcommon/inc \
	$(COMPONENTS_DIR)/system_libraries/diag/inc



#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

PLATFORM_PROCESS_LIBRARIES := \
 $(NDS_ROOT)/platforms/$(NDS_PLATFORM)/lib/toto$(PLATFORM_LIB_SUFFIX) \
 $(NDS_ROOT)/platforms/$(NDS_PLATFORM)/lib/libc$(PLATFORM_LIB_SUFFIX) \
 $(NDS_ROOT)/platforms/$(NDS_PLATFORM)/lib/atol$(PLATFORM_LIB_SUFFIX)

COMPONENT_OUTPUT_PATH:=media_services/msm/tests/

include $(COMPONENTS_DIR)/media_services/msm/src/msm_libraries.mk
include $(NDS_ROOT)/process.mk

ifeq ($(findstring bcm, $(NDS_PLATFORM)), bcm)
LOCAL_PLATFORM_LD += -Xlinker -static
endif

###################
# End of makefile #
###################
