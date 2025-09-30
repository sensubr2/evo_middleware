#############################################################################
#  Copyright (c) 2005  : Cisco
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in Cisco Video Technology Ltd. without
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
#COMPONENTS_DIR := ../../..
COMPONENTS_DIR:= $(NDS_ROOT)/components

include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_data_provider)/db/db_libraries.mk
include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************
ifeq (debug, $(NDS_BUILD_TYPE))
  ifneq (1, $(DBB_DEBUG_LEVEL))
    ifneq (2, $(DBB_DEBUG_LEVEL))
      ifneq (3, $(DBB_DEBUG_LEVEL))
        ifneq (4, $(DBB_DEBUG_LEVEL))
          ifneq (5, $(DBB_DEBUG_LEVEL))
            ifneq (6, $(DBB_DEBUG_LEVEL))
              ifneq (7, $(DBB_DEBUG_LEVEL))
                ifneq (8, $(DBB_DEBUG_LEVEL))
                  ifneq (9, $(DBB_DEBUG_LEVEL))
                    DBB_DEBUG_LEVEL:=0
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
	DBB_DEBUG_LEVEL:=0
endif

#*********************************************************
# Compiler defines for this component
#*********************************************************

COMPONENT_CC_DEFINES+=DBB_DEBUG_LEVEL=$(DBB_DEBUG_LEVEL)
ifneq ($(DBB_DEBUG_LEVEL), 0)
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(DBB_DEBUG_LEVEL)
endif

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME:=bookmark

#*********************************************************
# Compiler defines for this component
#*********************************************************

#*********************************************************
# Include paths for this component
#*********************************************************
#COMPONENT_INCLUDE_PATHS := 
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)/

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk
###################
# End of makefile #
###################


	
