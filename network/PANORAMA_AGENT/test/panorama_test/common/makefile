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
#  Symbols used for configuration must be defined to "yes" in order to take effect
#  -------------------------------------------------------------------------------
#  Name                                 Description
#  ----                                 -----------
#  PAN_MK_CFG_RPA_069			TR-069 RPA functionality
##############################################################################

#*********************************************************
# IMPORTANT: Must be the first definition in the file
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := panorama_test_common

# This include must be right after the component name
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk

NDS_CODE_ORIGIN=TI

#**********************************************************
# src.mk contains a list of .c source files for a component
#**********************************************************
include src.mk

#*********************************************************
# Libraries (identified by a logical name) that this 
# component needs to link into a final executable.
#*********************************************************

include $(COMPONENTS_DIR)/darwin_system_platform_components/panorama_agent/src/server/gen/common_defs.mk

COMPONENT_INCLUDE_PATHS += ./
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/darwin_system_platform_components/panorama_agent/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/darwin_system_platform_components/panorama_agent/src/server/gen
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/panorama_test/common/xmlrpc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/panorama_test/common/xmlrpc/xmlrpc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/panorama_test/common/xmlrpc/xmlrpc/inc

COMPONENT_CC_DEFINES += _BSD_SOURCE

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################


