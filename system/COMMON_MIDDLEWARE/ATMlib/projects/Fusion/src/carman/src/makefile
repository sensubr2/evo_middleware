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
#  Description  :  Script to compile collection manager component C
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

include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := carman

#*********************************************************
# Compiler defines for this component
#*********************************************************
COMPONENT_CC_DEFINES := 
#temp: might not need to be here
COMPONENT_CC_DEFINES += CAROUSEL_MHC

COMPONENT_CC_DEFINES_DEBUG :=

ifeq ($(NDS_BUILD_TYPE), debug)
	COMPONENT_CC_DEFINES += CARMAN_CONFIG_DEBUG_ON
endif

ifeq ($(NDS_BUILD_TYPE), debug_fld)
	COMPONENT_CC_DEFINES += CARMAN_CONFIG_DEBUG_ON
endif

#*********************************************************
# If component is build in debug mode then enable debug 
# level for CMC. 
#*********************************************************

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(ATM_ROOT)/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(ATM_ROOT)/src/atmlib/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(ATM_ROOT)/src/atmlib/carman/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/information_services/fdm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/information_services/fdm/inc/fdm_mhc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(ATM_ROOT)/src/atmlib/campman/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/safeclib/inc

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(COMPONENTS_DIR)/information_services/atm/inc/dependencies.mk
include $(NDS_ROOT)/library.mk
###################
# End of makefile #
###################

