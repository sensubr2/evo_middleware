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
#  Description  :  Script to compile xosglue component C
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
#  COMPONENT_CC_DEFINES_DEBUG           Common debug flags for this component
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
COMPONENT_NAME := asm
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
include src.mk
 
export ASM_ROOT= media_services/asm

COMPONENT_CC_DEFINES :=
ifeq ($(NDS_BUILD_TYPE_$(COMPONENT_NAME)), debug)
	COMPONENT_CC_DEFINES += ASM_CONFIG_DEBUG_ON
endif
ifeq ($(NDS_BUILD_TYPE_$(COMPONENT_NAME)), release_dbg)
	COMPONENT_CC_DEFINES += ASM_CONFIG_DEBUG_ON
endif

# Warnings as errors, not for GCOV builds
ifneq ($(NDS_GCOV_$(COMPONENT_NAME)),YES)
ifdef WARN_AS_ERR
	ifeq ($(WARN_AS_ERR), YES)
		ifeq ($(NDS_PLATFORM),$(filter $(NDS_PLATFORM), NDS_INTEL_X86_NATIVE NDS_INTEL_X86_LNUX_FLIP_01 SAM_BCM_MIPS4K_LNUX_DARWIN_02 SAM_BCM_MIPS4K_LNUX_DARWIN_03 FUSION_PACE865_BCM7335_LNUX_01))
			COMPONENT_CC_INHERITABLE_OPTIONS_ADD+= -Werror
		endif
	endif
endif
endif

#COMPONENT_CC_DEFINES += ASM_PLAYLIST_FORBID_B2B_SPOTS

#ifdef SUBCOMP
#COMPONENT_SOURCE_LIBRARIES :=  $(SUBCOMP)
#else
COMPONENT_SOURCE_LIBRARIES :=
COMPONENT_SOURCE_LIBRARIES += asmlib_mgr
COMPONENT_SOURCE_LIBRARIES += signaling_detector
COMPONENT_SOURCE_LIBRARIES += asm_mpl
COMPONENT_SOURCE_LIBRARIES += asm_wrapper
#endif

include $(COMPONENTS_DIR)/$(ASM_ROOT)/src/dependencies.mk
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(ASM_ROOT)/src/wrapper/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(ASM_ROOT)/src/mpl/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(ASM_ROOT)/src/inc
#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk
###################
# End of makefile #
###################
