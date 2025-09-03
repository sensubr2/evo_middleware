#############################################################################
#  Copyright (c) 2006  : NDS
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
#  Description  :  Script to compile the HFL library including all HFL
#                  components - apart from the platform specific wrappers.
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


COMPONENT_NAME:= CDL

include src.mk

# 
ifeq "$(NDS_PLATFORM)" "stm_stm_st20_os20_mb390_01"
COMPONENT_CC_DEFINES:= _COMP_ST5100
endif
ifeq "$(NDS_PLATFORM)" "p_int_x86_win_stbs"
COMPONENT_CC_DEFINES:= _COMP_STBS
endif
ifeq "$(NDS_PLATFORM)" "SAM_BCM_MIPS4K_LNUX_DARWIN_01"
COMPONENT_CC_DEFINES:= _COMP_7401
endif



# None.
LOCAL_COMPONENT_INCLUDE_PATHS:=

COMPONENT_INCLUDE_PATHS:= ./inc


# Build the library.
include $(NDS_ROOT)/library.mk


###################
# End of makefile #
###################


