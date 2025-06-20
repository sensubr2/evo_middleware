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
COMPONENT_DIR:=../../../..
COMPONENT_NAME := rnc_client

#default build is for Fusion [ fusion OR mha OR evo OR android OR ios ] 
export RNC_MK_MW:=fusion
export LIKE_FUSION_INIT:=yes

ifeq (FUSION_TARGETED_MESSAGING_SERVICE_SUPPORTED ,$(filter FUSION_TARGETED_MESSAGING_SERVICE_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
RNC_BUILD_METHOD=full_make
endif

ifeq ($(RNC_BUILD_METHOD), full_make)
COMPONENT_SOURCE_LIBRARIES := rnc_common
endif
include src.mk

# This include must be right after the component name
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk

NDS_CODE_ORIGIN=TI

#*********************************************************
# List of make config flags
#*********************************************************


#*********************************************************
# Libraries (identified by a logical name) that this
# component needs to link into a final executable.
#*********************************************************

include ../server/gen/common_defs.mk

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk
ifeq ($(USE_EMAKE), YES)
include $(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/ns_libraries.mk
include $(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/src/client/libraries.mk
include $(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/src/server/libraries.mk
endif

###################
# End of makefile #
###################


