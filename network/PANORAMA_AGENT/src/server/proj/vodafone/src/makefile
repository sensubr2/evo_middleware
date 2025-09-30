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
COMPONENT_NAME := panorama_agent

# This include must be right after the component name.
# note: changed to support non-fusion build systems
include ../../../pan_build_options.mk

NDS_CODE_ORIGIN=TI

#*********************************************************
# List of make config flags
#*********************************************************
# the path for PAN src dir relative to 'components' dir
export PAN_SRC_PATH := panorama_agent/src
#export PAN_MK_CFG_RPA_069 := yes
export PAN_MK_CFG_RPA_SNMP := yes
export PAN_MK_CFG_MHA := yes
export PAN_MK_CC_DEFINES := PAN_CFG_FILE_NAME=\"/FLASH/head-end/pan_config.txt\" SNMP_CONF_FILE_NAME=\"/FLASH/head-end/SNMP_config.txt\" SAMPLER_ACCURACY_FACTOR=100

#*********************************************************
# Libraries (identified by a logical name) that this 
# component needs to link into a final executable.
#*********************************************************

COMPONENT_INCLUDE_PATHS += ./gen/
COMPONENT_INCLUDE_PATHS += ../inc/

COMPONENT_SOURCE_LIBRARIES := panorama_gen

include src.mk

include gen/common_defs.mk

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################


