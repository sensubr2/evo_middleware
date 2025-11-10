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
#  Description  :  Script to compile deviceman component C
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
#  COMPONENT_CC_DEFINES_DEBUG           Common debug flags for this component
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
COMPONENTS_DIR := ../..

include src.mk
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := deviceman

#*********************************************************
# Compiler defines for this component
#*********************************************************
COMPONENT_CC_DEFINES := 
COMPONENT_CC_DEFINES_DEBUG := DEVICEMAN_CONFIG_DEBUG_ON 

ifeq ($(NDS_BUILD_TYPE), debug)
  COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_DEBUG) XDEBUG_LAB_COMPILE_LEVEL
endif
ifeq ($(NDS_BUILD_TYPE), debug_selected)
  COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_DEBUG) XDEBUG_LAB_COMPILE_LEVEL
endif
ifeq ($(NDS_BUILD_TYPE), debug_fld)
  COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_DEBUG) XDEBUG_FLD_COMPILE_LEVEL
endif

ifdef MILS
  COMPONENT_CC_DEFINES += XDEBUG_MILESTONES
endif

ifeq ($(NDS_PLATFORM),mbot)
  COMPONENT_CC_OPTIONS_ADD=--quit_after_warnings
endif

ifeq ($(NDS_PROJECT), skit_pvod)
  COMPONENT_CC_DEFINES += DEVICEMAN_DISABLE_DST
endif

COMPONENT_CC_DEFINES += DELAY_POWER_OFF

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS := ../inc
COMPONENT_INCLUDE_PATHS += ../export
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/include
#COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/verifier/include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/conmgr/export
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/caglue
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_OSAL)

include $(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)/defines.mk 
ifneq (,$(findstring XTVSER_FEATURE_MDI_PACKET_ACQUISITION ,$(PROJECT_DEFINES))) 
export COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/verifier/include
else 
export COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/verifier_glue/inc
endif

ifeq ($(LABRAT),TRUE)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/inc/$(PROJ_NAME)
endif

ifneq ($(findstring XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT,${PROJECT_DEFINES}),)
SH_INC=yes
endif

ifneq ($(findstring XTVSER_ENABLE_CI_EVERYWHERE,${PROJECT_DEFINES}),)
SH_INC=yes
endif

ifeq ($(SH_INC), yes)
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_HDI_CDI_SHIM_2_0)/code/common/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_storage_helper)/build/components/cdi/include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/sam/export
COMPONENT_CC_DEFINES += XTVSER_ENABLE_PARTITION_MGMT
endif

# IBSI-ENC is a passive client to hard-disk. i.e., as long as disk is available it will keep collecting the posters.
# So if all active HDD clients say they dont need HDD, deviceman will send notification before disk spins down so that
# the passive clients will relinquish disk access.

ifeq ($(FEATURE_INFINITE_UX_SUPPORT), used)
COMPONENT_CC_DEFINES+=XTVSER_ENABLE_PRE_SPINDOWN_NOTIFICATION
endif

ifneq (,$(findstring FEATURE_DAI_XTV_TMPFS ,$(PROJECT_DEFINES))) 
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/api_4_0/inc
endif
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)


#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################

