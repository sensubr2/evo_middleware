#############################################################################
#  Copyright (c) Synamedia Limited 2023
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this code and related documentation together with
#  any other associated intellectual property rights are vested in
#  Synamedia Limited and may not be used except in accordance with the terms
#  of the licence that you have entered into with Synamedia Limited.
#  Use of this material without an express license from Synamedia Limited
#  shall be an infringement of copyright and any other intellectual
#  property rights that may be incorporated with this material.
##############################################################################
#
#  File Name    :  Makefile
#  Version      :  Initial Version
#  Author       :  Sasikumar M
#  Type of file :  makefile
#  Description  :  Script to compile Cloud Logger component
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision: 1.0 $$Author: Sasikumar M $$Date: 2023/13/07 18:08:00 $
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

#This is to get the directory path listing for the different components
-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

#This is to get the feature specific macros from customer specific folder
-include $(NDS_ROOT)/projects/$(CUSTOMER)/defines.mk


COMPONENTS_DIR:= $(NDS_ROOT)/components
SOURCE_LOCATION:= $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_cloudlogger)

SOURCE_OFFSET:=

include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME:= cloudlogger

#*********************************************************
# Export Variables for this component
#*********************************************************

#*********************************************************
# Build Rules for this component
#*********************************************************

all:: build

build:
	-@echo "+++++++++Compiling Cloud Logger Libraries++++++++++++++"

#*********************************************************
# Compiler defines for this component
#*********************************************************
COMPONENT_CC_DEFINES:=

ifeq ($(NDS_BUILD_TYPE), debug)
COMPONENT_CC_DEFINES+=CL_DBG_LEVEL=0x4F
endif

ifeq (used, $(strip $(FEATURE_CSDS_SUPPORT)))
COMPONENT_CC_DEFINES+= CSDS_SUPPORT_ENABLED
endif
#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cloudlogger)/code/Common/Utils/
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cloudlogger)/code/Common/
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cloudlogger)/code/Server/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cloudlogger)/code/Client/inc/
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_zlib)


COMPONENT_INCLUDE_PATHS+= $(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ciscosafec/include

ifeq ($(FEATURE_CSDS_SUPPORT),used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vws)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_vws)/core/csds_client/src/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_vws)/core/csds_client/inc
endif
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)/../include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vwss_evo)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vwss_evo)/../src/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_vws)/core/nwm/inc

#########################################################################


#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################

