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
COMPONENT_NAME := rnc_server

ifeq ($(NDS_BUILD_SYSTEM), FUSION)
#default build is for Fusion [ fusion OR mha OR evo OR android OR ios ]
export RNC_MK_MW:=fusion
export LIKE_FUSION_INIT:=yes
endif
ifeq ($(NDS_PLATFORM),$(findstring $(NDS_PLATFORM), NDS_APPLE_ARM7_IOS_01 NDS_INTEL_X86_MAC_01 NDS_APPLE_X86_IOS_SIM_01))
export RNC_MK_MW:=ios
endif
ifeq ($(NDS_PLATFORM),$(findstring $(NDS_PLATFORM), BLD_NDS_GOOGLE_ARM5_AND_01 BLD_NDS_GOOGLE_SDK_AND_01 BLD_NDS_GOOGLE_X86_AND_01))
export RNC_MK_MW:=android
endif

ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)
export RNC_MK_MW:=evo
endif

# the rnc_cfg.mk file defines build configuration flags and also the variables RNC_MK_MW
include ../server/$(RNC_MK_MW)/rnc_cfg.mk
include gen/common_defs.mk

ifeq (FUSION_TARGETED_MESSAGING_SERVICE_SUPPORTED ,$(filter FUSION_TARGETED_MESSAGING_SERVICE_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
RNC_BUILD_METHOD=full_make
endif

ifeq (FUSION_CA_VIDEOGUARD_SUPPORTED ,$(filter FUSION_CA_VIDEOGUARD_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
export RNC_WITH_CA_VIDEOGUARD=YES
else
ifeq ($(FEATURE_LINEAR_DAI), used)
export RNC_WITH_CA_VIDEOGUARD=YES
export RNC_DISABLE_SIGNED_MESSAGES=YES
endif
ifeq ($(FEATURE_DAI_SDK), used)
export RNC_WITH_CA_VIDEOGUARD=YES
export RNC_DISABLE_SIGNED_MESSAGES=YES
endif
endif

### BEGIN_IRIS_DATA_TMS_PAM
### PURPOSE: To configure RNC with CA videoguard and disabled signed messages for IRIS.
ifeq ($(IRIS_DATA_TMS_PAM), used)
export RNC_WITH_CA_VIDEOGUARD=YES
export RNC_DISABLE_SIGNED_MESSAGES=YES
endif
### END_IRIS_DATA_TMS_PAM

ifneq (FUSION_CA_VIDEOGUARD_SUPPORTED ,$(filter FUSION_CA_VIDEOGUARD_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
ifneq (DRM_NDS,$(filter DRM_NDS, $(FUSION_PROFILE_DEFINES)))
ifneq ($(RNC_WITH_CA_VIDEOGUARD), YES)
export RNC_DISABLE_SIGNED_MESSAGES=YES
endif
endif
endif

ifeq ($(RNC_BUILD_METHOD), full_make)
COMPONENT_SOURCE_LIBRARIES += rnc_common
COMPONENT_SOURCE_LIBRARIES += rnc_xcl
COMPONENT_SOURCE_LIBRARIES += rnc_gen
COMPONENT_SOURCE_LIBRARIES += rnc_$(RNC_MK_MW)
COMPONENT_SOURCE_LIBRARIES += asn1_tms_msg
ifeq ($(REF_API),on)
COMPONENT_SOURCE_LIBRARIES += rnc_payload
endif
COMPONENT_CC_DEFINES+=RNC_FULL_MODE
endif

ifeq ($(LIKE_FUSION_INIT), YES)
COMPONENT_CC_DEFINES += LIKE_FUSION_INIT
endif

ifeq ($(NDS_PLATFORM),$(findstring $(NDS_PLATFORM), BLD_NDS_GOOGLE_ARM5_AND_01 BLD_NDS_GOOGLE_SDK_AND_01 BLD_NDS_GOOGLE_X86_AND_01))
COMPONENT_SOURCE_LIBRARIES += rnc_test_server
endif
include src.mk

ifeq ($(NDS_BUILD_SYSTEM), FUSION)
# This include must be right after the component name
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
endif

ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk
ifeq ($(USE_EMAKE), YES)
include $(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/ns_libraries.mk
include $(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/src/server/libraries.mk

endif
endif


NDS_CODE_ORIGIN=TI

#*********************************************************
# List of make config flags
#*********************************************************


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


