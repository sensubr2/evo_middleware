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
#  Description  :  Script to compile so component C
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

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := asm_wrapper
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
include src.mk
#*********************************************************
# Compiler defines for this component
#*********************************************************
COMPONENT_CC_DEFINES := 
ifeq ($(NDS_BUILD_TYPE_$(COMPONENT_NAME)), debug)
	COMPONENT_CC_DEFINES += ASM_CONFIG_DEBUG_ON
endif
ifeq ($(NDS_BUILD_TYPE_$(COMPONENT_NAME)), release_dbg)
	COMPONENT_CC_DEFINES += ASM_CONFIG_DEBUG_ON
endif

#*********************************************************
# Include paths for this component
#*********************************************************
include $(COMPONENTS_DIR)/$(ASM_ROOT)/src/dependencies.mk
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(ASM_ROOT)/src/wrapper/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(ASM_ROOT)/src/mpl/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(ASM_ROOT)/src/inc

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(COMPONENTS_DIR)/$(ASM_ROOT)/src/libraries.mk
include $(NDS_ROOT)/library.mk
###################
# End of makefile #
###################


