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
#  Description  :  builder of libsdlm library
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

COMPONENT_NAME := libXappHelper

include $(NDS_ROOT)/hosts/$(NDS_HOST)/commands.mk

#This is to get the directory path listing for the different components
-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

#This is to get the feature specific macros from customer specific folder
-include $(NDS_ROOT)/projects/$(CUSTOMER)/defines.mk

COMPONENTS_DIR:= $(NDS_ROOT)/components
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk

COMPONENT_CC_OPTIONS_ADD += -fPIC
COMPONENT_CPP_OPTIONS_ADD += -fPIC

include src.mk

ifeq ($(NDS_BUILD_TYPE), debug)
COMPONENT_CC_DEFINES+=XAPPHELPER_DEBUG_LEVEL=0x1F
endif

ifeq ($(SAFEC_LIB_SUPPORT), used)
COMPONENT_CC_DEFINES+= ENABLE_SAFEC_LIB_SUPPORT
endif
#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_FOS)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_cmaf_ib)/AppFrameworkManager/libXappHelper/include
ifeq ($(SAFEC_LIB_SUPPORT), used)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/ciscosafec/include
endif
COMPONENT_INCLUDE_PATHS+= $(QT_DIR)/include/dbus-c++-1/
include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################


