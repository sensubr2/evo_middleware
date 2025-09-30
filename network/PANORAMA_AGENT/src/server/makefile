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
COMPONENT_NAME := panorama_agent_server

# This include must be right after the component name.
# note: changed to support non-fusion build systems
include ./pan_build_options.mk

NDS_CODE_ORIGIN=TI

ifneq ($(PAN_MK_MW),win)
ifneq ($(PAN_MK_MW),ios)
	export USE_WERROR=yes
endif
endif

# the PROJ pan_cfg.mk file defines build configuration flags and also the variables:
# PAN_MK_MW - 'fusion' or 'mha'
include gen/common_defs.mk
#include dm/makefile
include proj/$(PAN_MK_PROJ)/pan_cfg.mk
include $(PAN_MK_MW)/pan_mw_cfg.mk



export LIBRARIES_MAKEDIR_panorama_$(PAN_MK_PROJ):=$(PAN_PATH)/proj/$(PAN_MK_PROJ)
export LIBRARIES_OUTDIR_panorama_$(PAN_MK_PROJ):=$(PAN_PATH)/proj/$(PAN_MK_PROJ)
export LIBRARIES_DIR_panorama_$(PAN_MK_PROJ):=$(PAN_PATH)/proj/$(PAN_MK_PROJ)
export LIBRARIES_MAKEDIR_panorama_$(PAN_MK_MW):=$(PAN_PATH)/$(PAN_MK_MW)
export LIBRARIES_OUTDIR_panorama_$(PAN_MK_MW):=$(PAN_PATH)/$(PAN_MK_MW)
export LIBRARIES_DIR_panorama_$(PAN_MK_MW):=$(PAN_PATH)/$(PAN_MK_MW)
export LIBRARIES_MAKEDIR_panorama_dm:=$(PAN_PATH)/dm
export LIBRARIES_OUTDIR_panorama_dm:=$(PAN_PATH)/dm
export LIBRARIES_DIR_panorama_dm:=$(PAN_PATH)/dm


ifeq ($(USE_EMAKE), YES)
include $(NDS_ROOT)/components/PANORAMA_AGENT/src/server/libraries.mk
endif

ifneq (release, $(NDS_BUILD_TYPE))
COMPONENT_CC_INHERITABLE_DEFINES += PAN_CC_MEM_DBG
endif

COMPONENT_CC_INHERITABLE_DEFINES += PAN_CC_MW_$(PAN_MK_MW)

#PAN_PROJ_CC may be defined in proj/<proj>/pan_cfg.mk
COMPONENT_CC_INHERITABLE_DEFINES += $(PAN_PROJ_CC)
#$(PAN_MK_OS_OPTIONS) may be defined in <mw>/pan_mw_cfg.mk
COMPONENT_CC_INHERITABLE_DEFINES += $(PAN_MK_OS_OPTIONS)

COMPONENT_CC_DEFINES += $(COMPONENT_CC_INHERITABLE_DEFINES)

#*********************************************************
# List of make config flags
#*********************************************************

#*********************************************************
# Libraries (identified by a logical name) that this
# component needs to link into a final executable.
#*********************************************************

COMPONENT_INCLUDE_PATHS += ../../inc/ ../common/

ifeq (FUSION_PANORAMA_SUPPORTED ,$(filter FUSION_PANORAMA_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
ifneq ($(NDS_BUILD_SYSTEM), EVOLUTION)
COMPONENT_C_FILES := panorama_version.c
endif
COMPONENT_SOURCE_LIBRARIES := panorama_$(PAN_MK_PROJ) panorama_gen panorama_$(PAN_MK_MW)
else
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/darwin_system_platform_components/panorama_agent/inc
COMPONENT_C_FILES := panorama_server_stub.c
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################


