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
COMPONENT_NAME := xmppserver_test

# This include must be right after the component name
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk

NDS_CODE_ORIGIN=TI

COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/system_libraries/systemutil/inc/
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/system_control_and_diagnostics/sysinit/inc/
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/darwin_system_platform_components/rnc/src/xmppserver/test/libstrophe/
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/darwin_system_platform_components/rnc/src/xmppserver/test/../src/server/luaexpat/expat-src/
COMPONENT_CC_DEFINES :=
COMPONENT_CC_DEFINES += HAVE_MMAP=1 STDC_HEADERS=1 HAVE_BCOPY=1 HAVE_GETPAGESIZE=1 HAVE_MEMMOVE=1 HAVE_FCNTL_H=1 HAVE_UNISTD_H=1 BYTEORDER=1234

COMPONENT_SOURCE_LIBRARIES := xmppserver_lib
COMPONENT_SOURCE_LIBRARIES+=memman
COMPONENT_SOURCE_LIBRARIES+=diag_log
COMPONENT_SOURCE_LIBRARIES+=systemitc
COMPONENT_SOURCE_LIBRARIES+=systemutil
COMPONENT_SOURCE_LIBRARIES+=systemconfig
COMPONENT_SOURCE_LIBRARIES+=systemstring
COMPONENT_SOURCE_LIBRARIES+=systemtime
COMPONENT_SOURCE_LIBRARIES+=systemalarm
COMPONENT_SOURCE_LIBRARIES+=systemlang
#COMPONENT_SOURCE_LIBRARIES+=SSM_COMMON
#COMPONENT_SOURCE_LIBRARIES+=SSM_CLIENT
#COMPONENT_SOURCE_LIBRARIES+=SSM_SERVER
COMPONENT_SOURCE_LIBRARIES+=IPC_CLIENT
COMPONENT_SOURCE_LIBRARIES+=IPC_SERVER
COMPONENT_SOURCE_LIBRARIES+=SYSINIT_SERVER

COMPONENT_OUTPUT_PATH := xmpp_server_test
COMPONENT_PROCESS_OPTIONS_ADD += -lresolv -lpthread 
#*********************************************************
# List of make config flags
#*********************************************************


#*********************************************************
# Libraries (identified by a logical name) that this
# component needs to link into a final executable.
#*********************************************************

include src.mk

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/process.mk

###################
# End of makefile #
###################


