#############################################################################
#  Copyright (c) 2010  : NDS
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
#  Description  :  Script to compile information_services UPNP library component C 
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


COMPONENT_NAME:=upnp
ifeq ($(NDS_BUILD_SYSTEM), FUSION)
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
else

ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
endif

ifeq ($(USE_EMAKE), YES)
include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_upnp)/libraries.mk
endif
endif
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

COMPONENT_CC_DEFINES:=
COMPONENT_CC_DEFINES += malloc=osport_malloc
COMPONENT_CC_DEFINES += calloc=osport_calloc
COMPONENT_CC_DEFINES += realloc=osport_realloc
COMPONENT_CC_DEFINES += free=osport_free
COMPONENT_CC_DEFINES += strdup=osport_strdup

COMPONENT_CC_DEFINES += strncasecmp=no_posix_strncasecmp
COMPONENT_CC_DEFINES += strrchr=no_posix_strrchr
COMPONENT_CC_DEFINES += strcasestr=no_posix_strcasestr

ifeq ($(filter-out NDS_INTEL_X86_WIN_STBS_01 NDS_INTEL_X86_WIN_STBS_02, $(NDS_PLATFORM)),)
    COMPONENT_CC_DEFINES += STBS
endif

#COMPONENT_CC_INHERITABLE_DEFINES := UPNP_ENABLE_IPV6 # to enable the IPv6 API
#COMPONENT_CC_INHERITABLE_DEFINES += define TIMERTHREAD_CODE_ORIGIN # original TimerThread.c code activated

#*********************************************************
# List of libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*********************************************************

COMPONENT_SOURCE_LIBRARIES += upnp_common
COMPONENT_SOURCE_LIBRARIES += upnp_lib

#*********************************************************
# Include paths for this component
#*********************************************************

ifeq ($(NDS_BUILD_SYSTEM), FUSION)
COMPONENT_INCLUDE_PATHS:= \
	$(COMPONENTS_DIR)/misc_libraries/upnp/src/upnp/inc \
	$(COMPONENTS_DIR)/misc_libraries/upnp/src/common/inc \
	$(COMPONENTS_DIR)/misc_libraries/upnp/inc
else
COMPONENT_INCLUDE_PATHS:= \
	$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_upnp)/src/upnp/inc \
	$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_upnp)/src/common/inc \
	$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_upnp) \
	$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0) \
	$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0) \
	$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_FOS) \

	COMPONENT_CC_DEFINES+=LINT_ERRORS_ONLY=
	COMPONENT_CC_DEFINES+=LINT_RESTORE=
endif


OLD_PROJECT_DEFINES:=$(PROJECT_DEFINES)
override PROJECT_DEFINES:=$(filter-out DEBUG,$(PROJECT_DEFINES))

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk
override PROJECT_DEFINES:=$(OLD_PROJECT_DEFINES)

###################
# End of Makefile #
###################

