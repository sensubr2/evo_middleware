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
#  Type of file :  makefile
#  Description  :  Script to compile atm component C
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

include $(COMPONENTS_DIR)/ATM/atmlib_libraries.mk

#### ATMlib/projects/Fusion/src

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := ATM

COMPONENTS_DIR := $(NDS_ROOT)/components

COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES
COMPONENT_SOURCE_LIBRARIES := atmlib_wrapper
COMPONENT_SOURCE_LIBRARIES += atmlib_mgr
COMPONENT_SOURCE_LIBRARIES += carman
COMPONENT_SOURCE_LIBRARIES += campman
COMPONENT_SOURCE_LIBRARIES += dpe
COMPONENT_SOURCE_LIBRARIES += dpg
COMPONENT_SOURCE_LIBRARIES += atmlib_mpl_profile_storage
COMPONENT_SOURCE_LIBRARIES += atmlib_mpl_profile_message
COMPONENT_SOURCE_LIBRARIES += atmlib_mpl_blacklist_message
COMPONENT_SOURCE_LIBRARIES += atmlib_mpl_ca_data
COMPONENT_SOURCE_LIBRARIES += atmlib_mpl_cat
COMPONENT_SOURCE_LIBRARIES += atmlib_mpl_content
COMPONENT_SOURCE_LIBRARIES += atmlib_mpl_disk_man
COMPONENT_SOURCE_LIBRARIES += atmlib_mpl_report
COMPONENT_SOURCE_LIBRARIES += atmlib_mpl_car

## Config files need to be copy to output folder, changes are added in /projects/mor/makefile.
##.phony:
##	cp -fL $(COMPONENTS_DIR)/ATM/atm.cfg $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/config/.
##	cp -fL $(COMPONENTS_DIR)/ATM/atmlib_mgr/atmlib.cfg $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/config/.

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk
###################
# End of makefile #
###################
