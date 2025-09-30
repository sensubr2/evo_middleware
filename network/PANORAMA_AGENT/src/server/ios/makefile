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
COMPONENT_NAME := panorama_ios

# This include must be right after the component name.
# note: changed to support non-fusion build systems
include ../pan_build_options.mk

NDS_CODE_ORIGIN=TI

include ../gen/common_defs.mk
COMPONENT_C_FILES := ios_panos.m pan_enums.c
COMPONENT_C_FILES += ../mw_common/stdlib_panos.c 

COMPONENT_INCLUDE_PATHS += .
COMPONENT_INCLUDE_PATHS += systemitc/inc systemconfig/inc 
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/diag/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemcommon/inc

ifeq ($(NDS_PLATFORM),$(findstring $(NDS_PLATFORM), KDGPVR_SAG_ST7105_LNUX_01 KDG_SAM_BCM7405_LNUX_01))
COMPONENT_C_FILES+=xstd.c
endif

COMPONENT_SOURCE_LIBRARIES := expat

#*********************************************************
# Libraries (identified by a logical name) that this
# component needs to link into a final executable.
#*********************************************************


#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################


