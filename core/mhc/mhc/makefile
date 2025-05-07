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
#  Description  :  Script to compile catalog component C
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

#*********************************************************
# Enable mhc test application.
#*********************************************************
#ENABLE_MHC_TEST:=used

#**************************************************************************
# If component is build in debug mode then enable default
# debug level for MHC. This needs to exported while
# compiling MHC source files in debug mode.
# Default value for this is '0'.
# Debug levels for MHC are
#       0. No severity is required.
#       1. Anything from which the STB cannot recover.
#       2. Critical errors from which there is no recovery code.
#       3. Intended for errors from which the component can recover.
#       4. Should be used for any unexpected flow.
#       5. To report major events in normal flow.
#       6. Exit level.
#       7. Entry level.
#       8. For return status.
#       9. For checking parameters.
#
#For setting the debug level at debug mode, DIAG_DEBUG_LEVEL value has
#to set at compilation time.
#**************************************************************************
ifeq (debug, $(NDS_BUILD_TYPE))
  ifneq (1, $(DIAG_DEBUG_LEVEL))
    ifneq (2, $(DIAG_DEBUG_LEVEL))
      ifneq (3, $(DIAG_DEBUG_LEVEL))
        ifneq (4, $(DIAG_DEBUG_LEVEL))
          ifneq (5, $(DIAG_DEBUG_LEVEL))
            ifneq (6, $(DIAG_DEBUG_LEVEL))
              ifneq (7, $(DIAG_DEBUG_LEVEL))
                ifneq (8, $(DIAG_DEBUG_LEVEL))
                  ifneq (9, $(DIAG_DEBUG_LEVEL))
                    DIAG_DEBUG_LEVEL:=0
                  endif
                endif
              endif
            endif
          endif
        endif
      endif
    endif
  endif
else
  DIAG_DEBUG_LEVEL:=0
endif

#**************************************************************************
# Check for middleware type and perform action. This should be given as
# command line parameter or provide in the parent make file of the project.
#
# Note: This value shall be available to MHC as well as to all the clients
# of MHC during compilation because will affect the include path.
#**************************************************************************
ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)

#*********************************************************
# This line is needed for copying cfg file
#*********************************************************
install: prologue all

#************************************************************************
# This is to get the directory path listing for the different components
#************************************************************************
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
COMPONENTS_DIR:=$(NDS_ROOT)/components

#************************************************************************
# include projects file
#************************************************************************
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk

#*********************************************************
# Include paths for this component.
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi2cdi_shim)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhc)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhc_port)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhc_port)/evolution/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhc)/../
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhc)/../src/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhc)/../test/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhc)/../test/cunit/code
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhc)/../test/cunit/inc

ifneq (cdi, $(DRIVERS_API))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_FOS_INC)
endif

ifneq (cdi, $(DRIVERS_API))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_platform_header)
endif

ifeq ($(CMCF_INC_STDINT), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf_std_int)
endif
ifeq ($(CMCF_INC_STDBOOL), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf_std_bool)
endif

#*********************************************************
# Component defines, this defines are used by evolution to
# build version string. This are not required by MHC.
#*********************************************************
COMPONENT_CC_DEFINES:=
COMPONENT_CC_DEFINES+=MHC_BUILD_TYPE="\"$(NDS_BUILD_TYPE)\""
COMPONENT_CC_DEFINES+=MHC_BUILD_TARGET="\"$(NDS_PLATFORM)\""
COMPONENT_CC_DEFINES+=ENABLE_MHC_SUPPORT

###########################
# ANDROID FEATURE SUPPORT #
############################
ifeq ($(FEATURE_ANDROID_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_ANDROID_SUPPORT
endif

ifeq ($(ENABLE_LP64_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_LP64_SUPPORT
endif

#TODO: To be removed
ifneq (cdi, $(DRIVERS_API))
COMPONENT_CC_DEFINES+=MHC_ADD_CLOCK_TIME_SUPPORT
endif

ifeq ($(FEATURE_MHC_CALC_BLOCKSIZE_WITHOUT_ROOT),used)
COMPONENT_CC_DEFINES+=MHC_CALC_BLOCKSIZE_WITHOUT_ROOT
endif

################
# XTV SUPPORT #
################
#ENABLE XTV FILE SYSTEM SUPPORT if XTV is supported
ifeq ($(FEATURE_PVR_SUPPORT),used)
COMPONENT_CC_DEFINES+=MHC_FS_XTV_SUPPORTED
endif

#####################
# XTV TMPFS SUPPORT #
#####################
#ENABLE XTV FILE SYSTEM SUPPORT if DAI XTV TMPFS is supported
ifeq ($(FEATURE_DAI_XTV_TMPFS),used)
COMPONENT_CC_DEFINES+=MHC_FS_XTV_SUPPORTED
endif

################
# BFS SUPPORT #
################
#ENABLE BFS FILE SYSTEM SUPPORT if BFS is supported
ifeq ($(FEATURE_BFS_SUPPORT),used)
COMPONENT_CC_DEFINES+=MHC_FS_BFS_SUPPORTED
endif

#################
# TMPFS SUPPORT #
#################
#ENABLE TMPFS FILE SYSTEM SUPPORT if TMPFS is supported
ifeq ($(FEATURE_TMPFS_SUPPORT),used)
COMPONENT_CC_DEFINES+=MHC_FS_POSIX_SUPPORTED
endif

ifeq ($(FEATURE_MULTI_PROC_SYSTEM),used)
COMPONENT_CC_DEFINES+=ENABLE_MULTI_PROCESS_SUPPORT
endif

#*********************************************************
# If component is build in debug mode then enable debug
# level for MHC.
# Note: DO NOT CHANGE THIS, refer to top of this file.
#*********************************************************
ifeq (debug, $(NDS_BUILD_TYPE))
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(DIAG_DEBUG_LEVEL)
else ifeq (debug_selected, $(NDS_BUILD_TYPE))
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=4
else
#COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=0
endif

#**************************
# Include MHC source files
#**************************
include src.mk

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated.
#*********************************************************
COMPONENT_NAME:=mhc

#************************************************************************
# Copy mhc.cfg file to the build config folder
#************************************************************************
prologue:
	@echo ++++++++++++++++++++++copying mhc.cfg file to $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/config ++++++++++++++++++++++
	mkdir -p $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/config
	cp -f $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_mhc)/port/evolution/$(COMPONENT_NAME).cfg $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/config/.


#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk

else ifeq ($(NDS_BUILD_SYSTEM),FUSION)

#************************************************************************
# This is to get the directory path listing for the different components
#************************************************************************
#include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
LIBRARIES_INCDIR_mhc:=mhc
LIBRARIES_INCDIR_mhc_port:=mhc/port

#************************************************************************
# include projects file
#************************************************************************
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
#include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk

#*********************************************************
# Include paths for this component.
#*********************************************************
COMPONENT_INCLUDE_PATHS:=

COMPONENTS_DIR:=$(NDS_ROOT)/components

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/$(LIBRARIES_INCDIR_mhc)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/$(LIBRARIES_INCDIR_mhc)/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/$(LIBRARIES_INCDIR_mhc_port)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/$(LIBRARIES_INCDIR_mhc_port)/fusion/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/$(LIBRARIES_INCDIR_mhc)/src/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/information_services/sfm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/media_services/mcm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/diag/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/memman/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemalarm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemcommon/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemconfig/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemitc/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemtime/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemutil/inc

#*********************************************************
# Component defines, this defines are used by evolution to
# build version string. This are not required by MHC.
#*********************************************************
COMPONENT_CC_DEFINES:=
COMPONENT_CC_DEFINES+=MHC_BUILD_TYPE="\"$(NDS_BUILD_TYPE)\""
COMPONENT_CC_DEFINES+=MHC_BUILD_TARGET="\"$(NDS_PLATFORM)\""
COMPONENT_CC_DEFINES+=ENABLE_MHC_SUPPORT

################
# XTV SUPPORT #
################
#ENABLE XTV FILE SYSTEM SUPPORT if XTV is supported
ifeq ($(FEATURE_PVR_SUPPORT),used)
COMPONENT_CC_DEFINES+=MHC_FS_XTV_SUPPORTED
endif

################
# BFS SUPPORT #
################
#ENABLE BFS FILE SYSTEM SUPPORT if BFS is supportedi
ifeq ($(FEATURE_BFS_SUPPORT),used)
COMPONENT_CC_DEFINES+=MHC_FS_BFS_SUPPORTED
endif

COMPONENT_CC_DEFINES+=MHC_FS_POSIX_SUPPORTED

#*********************************************************
# If component is build in debug mode then enable debug
# level for MHC.
# Note: DO NOT CHANGE THIS, refer to top of this file.
#*********************************************************
ifeq (debug, $(NDS_BUILD_TYPE))
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(DIAG_DEBUG_LEVEL)
else
#COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=0
endif
#**************************
# Include MHC source files
#**************************
include src.mk

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated.
#*********************************************************
COMPONENT_NAME:=mhc

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk

endif

###################
# End of makefile #
###################
