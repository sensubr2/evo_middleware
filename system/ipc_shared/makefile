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
#  Description  :  builder of RMF Server library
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

COMPONENT_NAME := ipc_shared
-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk


COMPONENTS_DIR:= $(NDS_ROOT)/components
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk
export LIBRARIES_OUTDIR_ipc_shared = ipc_shared

#*********************************************************
# Libraries (identified by a logical name) that this
# component needs to link into a final executable.
#*********************************************************

ifeq ($(FEATURE_MULTI_PROC_SYSTEM),used)
COMPONENT_CC_DEFINES+=ENABLE_MULTI_PROCESS_SUPPORT
endif


LOCAL_PLATFORM_LIB_DYN_FLAGS += -Wl,-whole-archive $(NDS_BUILD_ROOT)/components/$(LIBRARIES_SRCDIR_ucos_wrap)/libucos_wrap.a -Wl,-no-whole-archive
LOCAL_PLATFORM_LIB_DYN_FLAGS += -Wl,-whole-archive $(NDS_BUILD_ROOT)/components/$(LIBRARIES_SRCDIR_cmcf)/libcmcf.a -Wl,-no-whole-archive
LOCAL_PLATFORM_LIB_DYN_FLAGS += -Wl,-whole-archive $(NDS_BUILD_ROOT)/components/$(LIBRARIES_SRCDIR_ipc_fw)/libipc_fw.a -Wl,-no-whole-archive
LOCAL_PLATFORM_LIB_DYN_FLAGS += -Wl,-whole-archive $(NDS_BUILD_ROOT)/components/$(LIBRARIES_SRCDIR_utilities_helper)/libutilities_helper_osi_api.a -Wl,-no-whole-archive

install:
	$(MAKE) -$(CCASE_MAKEFLAGS) --directory=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_ucos_wrap)/src			$(MAKE_ARGS)
	$(MAKE) -$(CCASE_MAKEFLAGS) --directory=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_cmcf)	$(MAKE_ARGS)
	$(MAKE) -$(CCASE_MAKEFLAGS) --directory=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_ipc_fw)	$(MAKE_ARGS)
	$(MAKE) -$(CCASE_MAKEFLAGS) --directory=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_utilities_helper)/src	$(MAKE_ARGS)
	$(MAKE) -$(CCASE_MAKEFLAGS) --directory=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_ipc_shared)/src	$(MAKE_ARGS)

	$(LOCAL_PLATFORM_CC) -shared -o $(NDS_BUILD_ROOT)/components/$(LIBRARIES_SRCDIR_ipc_shared)/libipc_shared.so $(LOCAL_PLATFORM_LIB_DYN_FLAGS)

	#$(COMMANDS_CP) -Pf $(NDS_BUILD_ROOT)/components/$(LIBRARIES_SRCDIR_ipc_shared)/libipc_shared.so $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/lib

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################


