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
#  File Name    :  Makefile
#  Version      :
#  Author       :  Vinod Kumar Mishra
#  Type of file :  makefile
#  Description  :  Script to compile AppManager library component
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision:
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

COMPONENT_NAME := migration_fusion_playback
COMPONENTS_DIR:= $(NDS_ROOT)/components
SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_migration_fusion_playback)
SOURCE_OFFSET:=src/

include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_migration_fusion_playback)/libraries.mk

COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES
COMPONENT_SOURCE_LIBRARIES := fusion_metadata
COMPONENT_SOURCE_LIBRARIES += fusion_mfs
COMPONENT_SOURCE_LIBRARIES += fusion_mediastreamer
COMPONENT_SOURCE_LIBRARIES += fusion_wrapper


include $(NDS_ROOT)/library.mk

###################################################################################################
#BELOW SCRIPT CHANGES THE FUSION MS AND MDI COMPONENT FUNCTION NAMES TO ENSURE COEXISTENCE WITH IVP
###################################################################################################
.PHONY: all
all:: override_function_names

override_function_names:$(PROCESS_OR_LIBRARY_OUTPUT_PATH)/$(LIBRARY_NAME)
	$(CHANGE_FUNCTION_NAMES)
define CHANGE_FUNCTION_NAMES
	echo "******************************CHANGE FUSION FUNCTION NAMES**********************************"
	./override_function_names.sh
endef

###################
# End of makefile #
###################

