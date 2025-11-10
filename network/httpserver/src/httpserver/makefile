#############################################################################
#  Copyright (c) 2005-2010  : NDS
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


COMPONENT_NAME:=httpserver_api
ifeq ($(NDS_BUILD_SYSTEM), FUSION)
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
else
ifeq ($(USE_EMAKE), YES)
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_httpserver)/libraries.mk
endif
endif

include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

include src.mk
NDS_CODE_ORIGIN=TF

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************
#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to 
# be updated
#*********************************************************
#*********************************************************
# Compiler defines for this component
#*********************************************************


#*********************************************************
# List of libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*********************************************************
ifeq ($(NDS_BUILD_SYSTEM), FUSION)
COMPONENT_CC_DEFINES := HAVE_CONFIG_H
else
COMPONENT_CC_DEFINES := HAVE_CONFIG_H
COMPONENT_CC_DEFINES+=LINT_ERRORS_ONLY=""
COMPONENT_CC_DEFINES+=LINT_RESTORE=""
COMPONENT_CC_DEFINES+=HAVE_SOCKLEN_T
COMPONENT_CC_DEFINES += MEMMAN_Init=MEMMAN_API_Init
COMPONENT_CC_DEFINES += HTTPSERVER_DEBUG
COMPONENT_CC_DEFINES += DIAG_DEBUG_LEVEL=9
endif

#*********************************************************
# Include paths for this component
#*********************************************************
ifeq ($(NDS_BUILD_SYSTEM), FUSION)
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/system_libraries/systemtime/inc
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/system_libraries/systemitc/inc
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/system_libraries/system_common/inc
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/system_libraries/systemconfig/inc
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/system_libraries/systemutil/inc
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/system_libraries/memman/inc
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/system_libraries/diag/inc 
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/misc_libraries/httpserver/src/lighttpd/inc
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/misc_libraries/httpserver/src/httpserver/inc
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/misc_libraries/httpserver/inc 
else
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_httpserver)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_httpserver)/httpserver/inc
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_httpserver)/lighttpd/inc
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_cmcf)/inc/sysinc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_FOS)
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)
endif

ifneq (,$(filter IP_SECURE_SOCKETS,$(FUSION_PROFILE_DEFINES)))
# Use SSL component to support HTTPS protocol
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/misc_libraries/ssl/inc/
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################

