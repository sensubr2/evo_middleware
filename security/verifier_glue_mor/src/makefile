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
#  Description  :  Script to compile information_services HTTP library component C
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

COMPONENTS_DIR:=$(NDS_ROOT)/components

include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************
#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************

COMPONENT_NAME:=verifier_glue

#*********************************************************
# Compiler defines for this component
#*********************************************************

COMPONENT_CC_DEFINES+=NEW_CDI_FORMAT

BUILD_VERSION=03

ifeq ($(NDS_BUILD_TYPE), release)
VERIFIER_GLUE_RCS_ID:=\"@@VerifierGlue@$(BUILD_VERSION)@$(PLATFORM_BOX)@PRODUCT@\"__DATE__\"@\"
else
VERIFIER_GLUE_RCS_ID:=\"@@VerifierGlue@$(BUILD_VERSION)@$(PLATFORM_BOX)@$(NDS_BUILD_TYPE)@\"__DATE__\"@\"
COMPONENT_CC_DEFINES+=CDI_FLOW_CONTROL
endif

COMPONENT_CC_DEFINES+=VERIFIER_GLUE_RCS_ID="$(VERIFIER_GLUE_RCS_ID)"

# from drivers version 6 CDI_ISSUE > 2 to use SCReaderTransferEx
ifneq ($(findstring CDI_ISSUE, $(PROJECT_DEFINES)), CDI_ISSUE)
ifeq ($(CUSTOMER), ViasatZapper)
COMPONENT_CC_DEFINES+=CDI_ISSUE=2
else
ifeq ($(CUSTOMER), ViasatPVR)
COMPONENT_CC_DEFINES+=CDI_ISSUE=2
else
ifeq ($(CUSTOMER), Dogan)
COMPONENT_CC_DEFINES+=CDI_ISSUE=3
else
COMPONENT_CC_DEFINES+=CDI_ISSUE=3
endif
endif
endif
endif

ifeq ($(CUSTOMER), TeleColumbusPVR)
COMPONENT_CC_DEFINES+=CDI_GLUE_SBSS_ENABLED
endif
ifeq ($(CUSTOMER), TeleColumbusZapper)
COMPONENT_CC_DEFINES+=CDI_GLUE_SBSS_ENABLED
endif

ifeq ($(CUSTOMER), KBWZapper)
COMPONENT_CC_DEFINES+=CDI_GLUE_SBSS_ENABLED
endif

ifeq ($(CUSTOMER), KBWPVR)
COMPONENT_CC_DEFINES+=CDI_GLUE_SBSS_ENABLED
endif


#*********************************************************
# List of libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*********************************************************

#COMPONENT_SOURCE_LIBRARIES:=sim_toolbox_src

#*********************************************************
# Include paths for this component
#*********************************************************

COMPONENT_INCLUDE_PATHS:= ../inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_verifier)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/verifier/include







#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################
