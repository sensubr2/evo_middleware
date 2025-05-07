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
#  File Name    :  Makefile
#  Version      :
#  Author       :  Vinod Kumar Mishra
#  Type of file :  makefile
#  Description  :  Script to compile AppManager library component
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision: 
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
-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

#This is to get the feature specific macros from customer specific folder
-include $(NDS_ROOT)/projects/$(CUSTOMER)/defines.mk

COMPONENTS_DIR:= $(NDS_ROOT)/components
SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_cmcf)
SOURCE_OFFSET:=src/
include $(SOURCE_OFFSET)src.mk

DIAG_DEBUG_LEVEL:=9
ENABLE_CMCF_TEST:=unused
COMPONENT_CC_DEFINES:=

#*********************************************************
# If component is build in debug mode then enable debug 
# level for CMC. 
#*********************************************************
#ifeq (debug, $(NDS_BUILD_TYPE))
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(DIAG_DEBUG_LEVEL)
#endif

ifeq ($(DRIVERS_API),cdi)
COMPONENT_CC_DEFINES+=CDI
endif

#*********************************************************
# Enables compilation of test code
#*********************************************************
ifeq ($(ENABLE_CMCF_TEST), used)
TEST_OFFSET:=test/
include $(TEST_OFFSET)src.mk
endif


#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************
		      
#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to 
# be updated
#*********************************************************
COMPONENT_NAME :=  cmcf

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/sqlite/inc

ifneq (cdi,$(DRIVERS_API))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf_hdi)
endif

#$(shell ./inc/hdi/config/hexconvert.exe $(LIBRARIES_INCDIR_cmcf_config_source)/mhsi.cfg ./inc/hdi/config/mhsi.h g_mhsi_config)

ifneq (cdi, $(DRIVERS_API))

ifeq (used, $(FEATURE_MHSI_SUPPORT))
COMPONENT_CC_DEFINES+=ENABLE_MHSI_SUPPORT
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)/hdi/config
$(shell ./inc/hdi/config/hexconvert.exe $(LIBRARIES_INCDIR_cmcf_config_source)/mhsi.cfg ./inc/hdi/config/mhsi.h g_mhsi_config)
endif

ifeq (used, $(FEATURE_MHC_SUPPORT))
COMPONENT_CC_DEFINES+=ENABLE_MHC_SUPPORT
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)/hdi/config
$(shell ./inc/hdi/config/hexconvert.exe $(LIBRARIES_INCDIR_cmcf_config_source)/mhc.cfg ./inc/hdi/config/mhc.h g_mhc_config)
endif

ifeq (used, $(FEATURE_POSIX_ON_HDI_SUPPORT))
COMPONENT_CC_DEFINES+=SUPPORT_POSIX
endif

endif

ifeq ($(CMCF_SYSINC), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf_sysinc)
endif

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0_cunit)
#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
    
include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################

