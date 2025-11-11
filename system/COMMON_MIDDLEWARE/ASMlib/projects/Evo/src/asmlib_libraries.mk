##############################################################################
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
#  Description  :  Script to compile smp component C sources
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
#  BUILD_TYPE                           Type of build
#                                       component name
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  NDS_PROJECT                          Project name
#  NDS_ROOT                             Root of cygwin drive
#  NDS_BUILD_TYPE                       Type of build
#
##############################################################################
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk

ATM_LIB := $(COMPONENTS_DIR)/ATM/../
ASM_LIB := $(COMPONENTS_DIR)/ASM/../

LIBRARIES_MAKEDIR_asm_wrapper := ASM/wrapper/src
LIBRARIES_OUTDIR_asm_wrapper := ASM/wrapper

LIBRARIES_MAKEDIR_asmlib_mgr := ASM/asmlib_mgr/src
LIBRARIES_OUTDIR_asmlib_mgr := ASM/asmlib_mgr

LIBRARIES_MAKEDIR_signaling := ASM/signaling/src
LIBRARIES_OUTDIR_signaling := ASM/signaling

LIBRARIES_MAKEDIR_mpl := ASM/mpl/src
LIBRARIES_OUTDIR_mpl := ASM/mpl

COMPONENT_INCLUDE_PATHS += . ../inc
#fatal error: type.h: No such file or directory
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/inc
#COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/include

#fatal error: apixdbg.h: No such file or directory
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_CDI)

#compilation issue in atmlib.c, fatal error: fdm_api_mhc.h: No such file or directory
#Removed fdm dependency and used mhc directly (api_mhc.h) in atmlib_mpl_carousel.h.
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/$(LIBRARIES_INCDIR_mhc)

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)

#compilation issue in many C files, fatal error: fusionsafec.h: No such file or directory
# Ported fusionsafec.h from Fusion to Evo in below path.
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/ciscosafec/include
#atmlib/inc
COMPONENT_INCLUDE_PATHS += $(ATM_LIB)/inc/

#asmlib/inc
COMPONENT_INCLUDE_PATHS += $(ASM_LIB)/inc/

#asmlib/src/inc
COMPONENT_INCLUDE_PATHS += $(ASM_LIB)/src/inc/
COMPONENT_INCLUDE_PATHS += $(ASM_LIB)/src/wrapper/inc/
COMPONENT_INCLUDE_PATHS += $(ASM_LIB)/src/asmlib_mgr/inc/
COMPONENT_INCLUDE_PATHS += $(ASM_LIB)/src/asmlib_mgr/src/inc/
COMPONENT_INCLUDE_PATHS += $(ASM_LIB)/src/signaling/inc/
COMPONENT_INCLUDE_PATHS += $(ASM_LIB)/src/signaling/src/inc/
COMPONENT_INCLUDE_PATHS += $(ASM_LIB)/src/mpl/inc/

###########################
#Multi Process FW Support #
###########################
##MULTI PROCESS is ON for all the IVP platforms
ifeq ($(FEATURE_MULTI_PROC_SYSTEM),used)
COMPONENT_CC_DEFINES+=ENABLE_MULTI_PROCESS_FRAMEWORK
endif

## Disable SFM dependency for EVO platforms
COMPONENT_CC_DEFINES+=DISABLE_SFM_DEPENDENCY

#############################################################
####DIAG CHANGES
#############################################################
ifeq ($(strip $(ENABLE_LDAI_LOGS)),on)
ifeq ($(strip $(BUILD_TYPE)),release)
ASM_DEBUG_ENABLE:=yes
ASM_DIAG_DEBUG_LEVEL:= 3
else ifeq ($(strip $(NDS_BUILD_TYPE)),debug)
ASM_DEBUG_ENABLE:=yes
else
ASM_DEBUG_ENABLE:=no
endif
endif

ifeq ($(strip $(ASM_DEBUG_ENABLE)),yes)
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(ASM_DIAG_DEBUG_LEVEL)
COMPONENT_CC_DEFINES+=DIAG_ENABLE_ASSERT
COMPONENT_CC_DEFINES+=DEBUG_STRINGS_TO_RS232
COMPONENT_CC_DEFINES+=DEBUG
COMPONENT_CC_DEFINES+=SYSTEMUTIL_MUTEX_DEBUG
COMPONENT_CC_DEFINES+=PRINTF_SUPPORTED
COMPONENT_CC_DEFINES+=DIAG_PMON_OPT_TO_DIAG
endif

COMPONENT_CC_INHERITABLE_DEFINES += ASM_CONFIG_DEBUG_ON

ASM_MPL_SESSION_STUB := not_used
ASM_MPL_STORAGE_STUB := used
ASM_MPL_INDEX_STUB := used
ASM_MPL_MFS_STUB := used
ASM_MPL_VGV_STUB := not_used

#To verify ASM Test functionalities
ifeq ($(strip $(ENABLE_LDAI_TEST_TRIGGERS)),used)
ENABLE_ASM_TEST_TRIGGER := TRUE
COMPONENT_CC_DEFINES+=ENABLE_ASM_TEST_TRIGGER
endif

COMPONENT_CC_DEFINES += XDEBUG_LAB_COMPILE_LEVEL

DEBUG_LEVEL_asm_wrapper := $(NDS_BUILD_TYPE)
DEBUG_LEVEL_asmlib_mgr := $(NDS_BUILD_TYPE)
DEBUG_LEVEL_signaling := $(NDS_BUILD_TYPE)
DEBUG_LEVEL_campman := $(NDS_BUILD_TYPE)
DEBUG_LEVEL_mpl := $(NDS_BUILD_TYPE)

