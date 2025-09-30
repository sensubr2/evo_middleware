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
#  Description  :  builder of RMF Server library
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

#*********************************************************
# IMPORTANT: Must be the first definition in the file
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := panorama_fusion

# This include must be right after the component name.
# note: changed to support non-fusion build systems
include ../pan_build_options.mk

NDS_CODE_ORIGIN=TI

include ../gen/common_defs.mk

#*********************************************************
# List of make config flags
#*********************************************************

#*********************************************************
# Libraries (identified by a logical name) that this 
# component needs to link into a final executable.
#*********************************************************

COMPONENT_INCLUDE_PATHS += ./ ../gen/export/ ../../../inc/ ../gen/ ../../common/ ../proj/upc/
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/information_services/dbengine/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemlocator/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/information_services/pcat/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/information_services/sim/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/darwin_system_platform_components/darwin_spm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/darwin_platform_components/darwin_prefs/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/darwin_platform_components/darwin_ofs/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/darwin_system_platform_components/darwin_uam/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/darwin_system_platform_components/rnc/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_resource_management/pdm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_resource_management/rmf/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_resource_management/ssm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_control_and_diagnostics/sysinit/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/security_services/nagra_ca_kernel/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/darwin_platform_components/darwin_pcatp/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/http/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/cmdc/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_resource_management/ssm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/comms_services/ncm/inc

include src.mk

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################


