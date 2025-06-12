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
#  Description  :  Script to compile information_services STORAGE_HELPER library component C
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

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME:=utilities_helper_osi_api

ifeq (exists, $(shell [ -f $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk ] && echo exists))
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
else
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk
endif

include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# Compiler defines for this component
#*********************************************************
COMPONENT_CC_DEFINES :=

ifneq (, $(NDS_USER_UID))
	COMPONENT_CC_DEFINES += _STORAGE_NDS_USER_UID=$(NDS_USER_UID)
endif

ifneq (, $(NDS_MW_GID))
	COMPONENT_CC_DEFINES += _STORAGE_NDS_MW_GID=$(NDS_MW_GID)
endif

ifeq ($(NDS_PLATFORM), PHI_STM_ST20_OS20_GNS_01)
	COMPONENT_CC_DEFINES += __inline__=inline
endif

ifeq ($(NDS_PLATFORM), SAM_STM_ST20_OS20_GNS_01)
	COMPONENT_CC_DEFINES += __inline__=inline
endif

#MSCQ1255909: Utilities Helper build is failing for FLIP platform
ifeq (FLIP,$(findstring FLIP, $(NDS_PLATFORM)))
    COMPONENT_CC_DEFINES += UH_PLATFORM_FLIP
endif

ifeq ($(NDS_BUILD_TYPE_$(COMPONENT_NAME)), debug)
    COMPONENT_CC_DEFINES += _STORAGE_UTILITIES_DEBUG      # to activate traces
endif


#*********************************************************
# List of libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*********************************************************

#*********************************************************
# Include paths for this component
#*********************************************************

COMPONENT_INCLUDE_PATHS:= \
	./inc	\
	../inc	
	

ifeq ($(NDS_PLATFORM), NDS_INTEL_X86_NATIVE)
        COMPONENT_INCLUDE_PATHS+=$(VOB_ROOT)/FUSIONOS/CDI_INC/include
endif

ifeq ($(NDS_PLATFORM), PHI_STM_ST20_OS20_GNS_01)
    COMPONENT_INCLUDE_PATHS+=$(VOB_ROOT)/FUSIONOS_INPUT_DEL/DEL_PHI_STM_ST20_OS20_GNS_01/adapt_layer/s9cdi/CDIDrivers/comp/CDII_Common
endif

ifeq ($(NDS_PLATFORM), SAM_STM_ST20_OS20_GNS_01)
    COMPONENT_INCLUDE_PATHS+=$(VOB_ROOT)/FUSIONOS_INPUT_DEL/DEL_SAM_STM_ST20_OS20_GNS_01/adapt_layer/s9cdi/CDIDrivers/comp/CDII_Common
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################



