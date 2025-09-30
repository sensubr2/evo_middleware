#############################################################################
#  Copyright (c) 2009  : NDS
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
#  Description  :  Script to compile system control and diagnostic process C 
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
COMPONENT_NAME:=upnp_mock

include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk

include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************
NDS_CODE_ORGIN=TF

#*********************************************************
# Compiler defines for this component
#*********************************************************


#*********************************************************
# List of libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*********************************************************

COMPONENT_SOURCE_LIBRARIES:=

# CUnit tests
ifneq ($(NDS_CUNIT),WITHOUT_CUNIT)
COMPONENT_SOURCE_LIBRARIES+=tools_cunit
endif

#*********************************************************
# Include paths for this component
#*********************************************************

COMPONENT_INCLUDE_PATHS:=                                        \
	$(COMPONENTS_DIR)/misc_libraries/upnp/mock/upnp/inc          \
    $(COMPONENTS_DIR)/misc_libraries/upnp/inc                    \
    $(COMPONENTS_DIR)/misc_libraries/upnp/src/upnp/inc

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

#COMPONENT_OUTPUT_PATH:=misc_libraries/$(COMPONENT_NAME)

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################
