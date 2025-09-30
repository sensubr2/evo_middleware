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
#### ASMlib/projects/Fusion/src

include $(COMPONENTS_DIR)/ASM/asmlib_libraries.mk

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := ASM

COMPONENTS_DIR := $(NDS_ROOT)/components

COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES
COMPONENT_SOURCE_LIBRARIES := asm_wrapper
COMPONENT_SOURCE_LIBRARIES += asmlib_mgr
COMPONENT_SOURCE_LIBRARIES += signaling
COMPONENT_SOURCE_LIBRARIES += mpl

### Config files need to be copy to output folder, changes are added in /projects/mor/makefile. ####
#.phony:
#ifeq ($(findstring debug, $(NDS_BUILD_TYPE)), debug)
#	cp -fL $(COMPONENTS_DIR)/ASM/asm.cfg $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/config/.
#	cp -fL $(COMPONENTS_DIR)/ASM/asmlib_mgr/asmlib.cfg $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/config/.
#else
#	cp -fL $(COMPONENTS_DIR)/ASM/asm.cfg $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/config/.
#	cp -fL $(COMPONENTS_DIR)/ASM/asmlib_mgr/asmlib.cfg $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/config/.
#endif
#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk
###################
# End of makefile #
###################
