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
#  Description  :  Script to compile infrastructure component C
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
ifneq ($(BUILD_SYSTEM), FUSION)
COMPONENTS_DIR := ../../..
include $(COMPONENTS_DIR)/$(INCLUDE_DIR)/xtvfs_libraries.mk
else
INCLUDE_DIR := file_systems/xtvfs/src
endif
include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := infrastructure
ifeq ($(BUILD_SYSTEM), FUSION)
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
endif

#*********************************************************
# Compiler defines for this component
#*********************************************************
# Adding the necessary compilation flags for the lnx platform (used for the MOR project).
# Must not add the XHDDLOWFLUSH_STUB flag,
#  since there is already an implementation for this function (in the xtvhdlinux.c file).
ifeq ($(PLATFORM), lnx)
 COMPONENT_CC_DEFINES += XHDDLOWISFREEDRIVE_STUB
 COMPONENT_CC_DEFINES += XHDDLOWTESTGETINFO_STUB
 COMPONENT_CC_DEFINES += XHDDLOWTESTEXECUTEONDISK_STUB
 COMPONENT_CC_DEFINES += XHDDLOWTESTABORT_STUB
 COMPONENT_CC_DEFINES += XHDDLOWTESTABORTASYNCH_STUB
 COMPONENT_CC_DEFINES += XHDDLOWDMA_STUB
endif
ifeq ($(PLATFORM), ms)
 COMPONENT_CC_DEFINES += XHDDLOWPOWERMANAGER_STUB
 COMPONENT_CC_DEFINES += XHDDLOWDMA_STUB
 COMPONENT_CC_DEFINES += XTVFS_PRINT10_USING_PRINTF
endif
# Adding the necessary compilation flag for the print10.c file according to the platform.
ifeq ($(PLATFORM), sky_pvr2)
 COMPONENT_CC_DEFINES += XTVFS_PRINT10_USING_O_PRINTF
endif
ifeq ($(PLATFORM), sky_pvr25_pace)
 COMPONENT_CC_DEFINES += XTVFS_PRINT10_USING_O_PRINTF
endif
ifeq ($(PLATFORM), foxtel)
 COMPONENT_CC_DEFINES += XTVFS_PRINT10_USING_TRACE
endif
ifeq ($(PLATFORM), foxtel_iq2)
 COMPONENT_CC_DEFINES += XTVFS_PRINT10_USING_TRACE
endif
ifeq ($(PLATFORM), foxtel_iq3)
 COMPONENT_CC_DEFINES += XTVFS_PRINT10_USING_TRACE
endif

# Adding the XHDDLOWPOWERMANAGER_STUB compilation flag for the appropriate projects.
#ifeq ($(NDS_PROJECT), xtvfs_dir)
# COMPONENT_CC_DEFINES += XHDDLOWPOWERMANAGER_STUB
#endif
#ifeq ($(NDS_PROJECT), xtvfs_format)
# COMPONENT_CC_DEFINES += XHDDLOWPOWERMANAGER_STUB
#endif

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS += ../inc
COMPONENT_INCLUDE_PATHS += ../../inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xtvfs/extmanager/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xtvfs/xtvfs_task/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(INCLUDE_DIR)/xtvfs_task/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(INCLUDE_DIR)/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(INCLUDE_DIR)/extmanager/inc

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk
###################
# End of makefile #
###################
