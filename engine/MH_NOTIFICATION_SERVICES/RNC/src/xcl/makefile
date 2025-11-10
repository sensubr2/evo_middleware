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
COMPONENT_NAME := rnc_xcl

# This include must be right after the component name
ifeq ($(NDS_BUILD_SYSTEM), FUSION)
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
include $(NDS_ROOT)/components/darwin_system_platform_components/rnc/src/server/gen/common_defs.mk
endif

ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

include $(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/src/server/gen/common_defs.mk
ifeq ($(USE_EMAKE), YES)
include $(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/ns_libraries.mk
include $(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/src/server/libraries.mk
endif
endif

ifeq (,$(filter IP_SECURE_SOCKETS,$(FUSION_PROFILE_DEFINES)))
# need to comment till we dont handle via defines for evolution.
export CONDUCTOR_NO_SSL:=1
endif

include src.mk
NDS_CODE_ORIGIN=TI

#*********************************************************
# List of make config flags
#*********************************************************
COMPONENT_CC_DEFINES := HAVE_SNPRINTF HAVE_VSNPRINTF

#pour avoir OPENSSL_SYS_LINUX -> on rajoute linux dans les flags
COMPONENT_CC_DEFINES += linux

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

ifeq (debug, $(NDS_BUILD_TYPE))
DIAG_DEBUG_LEVEL=9
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(DIAG_DEBUG_LEVEL)
COMPONENT_CC_DEFINES+=DIAG_ENABLE_ASSERT
COMPONENT_CC_DEFINES+=DEBUG_STRINGS_TO_RS232
COMPONENT_CC_DEFINES+=DEBUG
COMPONENT_CC_DEFINES+=SYSTEMUTIL_MUTEX_DEBUG
COMPONENT_CC_DEFINES+=PRINTF_SUPPORTED
else
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=0
endif

#*********************************************************
# Libraries (identified by a logical name) that this
# component needs to link into a final executable.
#*********************************************************
ifeq ($(NDS_BUILD_SYSTEM), FUSION)
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/darwin_system_platform_components/rnc/src/server/gen/
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/darwin_system_platform_components/rnc/src/xcl/libstrophe/
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/darwin_system_platform_components/rnc/src/xcl/
endif

ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/src/server/gen/
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/src/xcl/libstrophe/
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/src/xcl/

ifneq ($(strip $(FEATURE_LINK_SSL_SO)), used)
COMPONENT_INCLUDE_PATHS += $(VOB_ROOT)/MHC_SSL/openssl/include/
COMPONENT_INCLUDE_PATHS += $(VOB_ROOT)/MHC_SSL/openssl/include/openssl/
else
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_MHC_SSL)/libs/$(SSL_VERSION)/out/$(NDS_PLATFORM)/include/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_MHC_SSL)/libs/$(SSL_VERSION)/out/$(NDS_PLATFORM)/include/openssl/
endif

ifeq (used, $(strip $(FEATURE_VWS_NOTIFICATION_SERVER_SUPPORT)))
COMPONENT_CC_DEFINES+=ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
endif

endif

ifdef CONDUCTOR_NO_SSL
 COMPONENT_CC_DEFINES += XCL_NO_SSL
endif 
ifdef ENABLE_RETRY_LIMIT_FOR_SSL_CONNECT
 COMPONENT_CC_DEFINES += ENABLE_RETRY_LIMIT_FOR_SSL_CONNECT
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk


###################
# End of makefile #
###################


