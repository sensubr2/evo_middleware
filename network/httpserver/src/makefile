#############################################################################
#  Copyright (c) 2005-2009  : NDS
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


COMPONENT_NAME:=httpserver
ifeq ($(NDS_BUILD_SYSTEM), FUSION)
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
else
ifeq ($(USE_EMAKE), YES)
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_httpserver)/libraries.mk
endif
endif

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

COMPONENT_CC_DEFINES :=

ifeq ($(NDS_BUILD_SYSTEM), FUSION)
ifneq (,$(filter IP_SECURE_SOCKETS,$(FUSION_PROFILE_DEFINES)))
COMPONENT_CC_DEFINES += ZLIB

include $(COMPONENTS_DIR)/misc_libraries/ssl/src/ssl_defines.mk
COMPONENT_CC_DEFINES += $(COMPONENT_SSL_DEFINES)

ifeq "$(findstring NDS_INTEL_X86_WIN_STBS_0,$(NDS_PLATFORM))" "NDS_INTEL_X86_WIN_STBS_0"
COMPONENT_CC_DEFINES += SSL_HAS_NOT_LONG_LONG
COMPONENT_CC_DEFINES += SSL_USE_DIAG_LIBC
endif
endif
endif
ifneq ($(NDS_BUILD_SYSTEM),FUSION)
COMPONENT_CC_DEFINES+=HTTPSERVER_BUILD_TYPE="\"$(NDS_BUILD_TYPE)\""
COMPONENT_CC_DEFINES+=HTTPSERVER_BUILD_TARGET="\"$(NDS_PLATFORM)\""
endif
#*********************************************************
# List of libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*********************************************************

COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES
COMPONENT_SOURCE_LIBRARIES :=
COMPONENT_SOURCE_LIBRARIES += httpserver_api
COMPONENT_SOURCE_LIBRARIES += httpserver_lighttpd
COMPONENT_SOURCE_LIBRARIES += httpserver_libc

#*********************************************************
# Include paths for this component
#*********************************************************
ifeq ($(NDS_BUILD_SYSTEM), FUSION)
COMPONENT_INCLUDE_PATHS:= 
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/misc_libraries/httpserver/inc
else
COMPONENT_INCLUDE_PATHS:= 
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_httpserver)
COMPONENT_INCLUDE_PATHS+= $(NDS_ROOT)
endif


#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################
