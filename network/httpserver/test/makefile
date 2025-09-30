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
#  Description  :  Script to compile Guide library component C sources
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
#############################################################################

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME:=SCD_Process

include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk

include src.mk

NDS_CODE_ORIGIN=TF

#*********************************************************
# Compiler defines for this component
#*********************************************************
COMPONENT_CC_DEFINES :=

ifeq "$(findstring NDS_INTEL_X86_WIN_STBS_,$(NDS_PLATFORM))" "NDS_INTEL_X86_WIN_STBS_"
COMPONENT_CC_DEFINES += NO_VARIADIC_MACROS  # not supported by VC6
endif

#*********************************************************
# List of libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*********************************************************
COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES
COMPONENT_SOURCE_LIBRARIES := 
COMPONENT_SOURCE_LIBRARIES += httpserver
COMPONENT_SOURCE_LIBRARIES += memman
COMPONENT_SOURCE_LIBRARIES += diag_log
COMPONENT_SOURCE_LIBRARIES += diag_svr
COMPONENT_SOURCE_LIBRARIES += zlib
COMPONENT_SOURCE_LIBRARIES += systemconfig
COMPONENT_SOURCE_LIBRARIES += systemutil
COMPONENT_SOURCE_LIBRARIES += systemtime
COMPONENT_SOURCE_LIBRARIES += systemitc
COMPONENT_SOURCE_LIBRARIES += tools_cunit
COMPONENT_SOURCE_LIBRARIES += ml_httpserver_mock
COMPONENT_SOURCE_LIBRARIES += http


ifneq (,$(filter IP_SECURE_SOCKETS,$(FUSION_PROFILE_DEFINES)))
#Dont compile ssl for now, as it is not yet used and takes some time to compile
COMPONENT_SOURCE_LIBRARIES += ssl
endif

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/httpserver/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/httpserver/test
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/http/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/httpserver/test/mongoose
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/httpserver/test/nominal
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/httpserver/test/common
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/httpserver/test/vgc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/httpserver/test/digest
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/httpserver/test/download
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/httpserver/test/parallel_download
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/httpserver/test/getsocket
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/httpserver/test/security
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/httpserver/test/alias
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/httpserver/test/ipv6
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/tests/CUnit-2.0-2/CUnit/Headers
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/security_services/vgv/$(NDS_VGV_PROJECT)/inc


COMPONENT_OUTPUT_PATH:=misc_libraries/httpserver/test

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/process.mk

###################
# End of makefile #
###################



