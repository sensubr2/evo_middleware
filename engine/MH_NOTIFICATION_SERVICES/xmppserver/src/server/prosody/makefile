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
COMPONENT_NAME := prosody

# This include must be right after the component name

ifeq ($(NDS_BUILD_SYSTEM), FUSION)
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
include ../common_defs.mk  
endif

ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk
include ../common_defs.mk
endif

NDS_CODE_ORIGIN=TI


#*********************************************************
# Libraries (identified by a logical name) that this
# component needs to link into a final executable.
#*********************************************************



install:
	$(MAKE) -$(CCASE_MAKEFLAGS) --directory=$(COMPONENT_XMPPSERVER_PATH)/prosody/icu
	$(MAKE) -$(CCASE_MAKEFLAGS) --directory=$(COMPONENT_XMPPSERVER_PATH)/prosody/util
ifeq ($(NDS_BUILD_SYSTEM), FUSION)
	$(COMMANDS_MKDIR) $(NDS_OUT_FS)/xmppserver
	$(COMMANDS_MKDIR) $(NDS_OUT_FS)/xmppserver/socket
	$(COMMANDS_MV) $(NDS_OUT_FS)/lib/libutil.so 		$(NDS_OUT_FS)/lib/util.so
endif

ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)
	$(COMMANDS_MKDIR) $(NDS_BUILD_ROOT)/components/notification_services/xmppserver/libs
	$(COMMANDS_MV) $(NDS_BUILD_ROOT)/components/notification_services/xmppserver/src/server/prosody/util/libutil.so	 $(NDS_BUILD_ROOT)/components/notification_services/xmppserver/libs/util.so
	
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

#include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################



