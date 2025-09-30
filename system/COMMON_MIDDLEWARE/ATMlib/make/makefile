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
#  Description  :  Script to compile atm component C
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
COMPONENT_NAME := atm
NDS_CODE_ORIGIN=TI
COMPONENT_CC_DEFINES := 
include src.mk

ifndef NDS_LINK_GCOV
 ifdef WARN_AS_ERR
  ifeq ($(WARN_AS_ERR), YES)
   ifeq ($(NDS_PLATFORM),$(filter $(NDS_PLATFORM), NDS_INTEL_X86_NATIVE NDS_INTEL_X86_LNUX_FLIP_01 SAM_BCM_MIPS4K_LNUX_DARWIN_02 SAM_BCM_MIPS4K_LNUX_DARWIN_03))
    COMPONENT_CC_INHERITABLE_OPTIONS_ADD+= -Werror
   endif
  endif
 endif
endif


export ATM_ROOT := information_services/atm

COMPONENT_SOURCE_LIBRARIES +=  atmlib

COMPONENT_CC_INHERITABLE_DEFINES := 
COMPONENT_CC_INHERITABLE_DEFINES += CAROUSEL_MHC

ifneq ($(NDS_BUILD_TYPE_atm),)
ifneq ($(NDS_BUILD_TYPE_atm), release)
	COMPONENT_CC_INHERITABLE_DEFINES += ATM_CONFIG_DEBUG_ON
endif
endif


include $(COMPONENTS_DIR)/information_services/atm/inc/dependencies.mk

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk
###################
# End of makefile #
###################
