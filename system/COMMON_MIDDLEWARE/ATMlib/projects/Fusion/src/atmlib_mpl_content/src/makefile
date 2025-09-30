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
#  Description  :  Script to compile PDE component C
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
COMPONENT_NAME := atmlib_mpl_content

#*********************************************************
# Compiler defines for this component
#*********************************************************
COMPONENT_CC_DEFINES := 
COMPONENT_CC_DEFINES_DEBUG := 

#*********************************************************
#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(ATM_ROOT)/src/atmlib/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(ATM_ROOT)/src/atmlib/atmlib_mpl_content/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/information_services/dbengine/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/darwin_system_platform_components/darwin_sbm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_resource_management/rmf/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/vrm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/msm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/information_services/pcat/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/darwin_platform_components/darwin_pcatp/inc


#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(COMPONENTS_DIR)/information_services/atm/inc/dependencies.mk
include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################


