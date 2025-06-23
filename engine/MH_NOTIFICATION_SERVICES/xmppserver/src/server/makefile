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
COMPONENT_NAME := xmppserver

# This include must be right after the component name
ifeq ($(NDS_BUILD_SYSTEM), FUSION)
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
include common_defs.mk
endif

ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk
include common_defs.mk
endif

NDS_CODE_ORIGIN=TI


#*********************************************************
# Libraries (identified by a logical name) that this
# component needs to link into a final executable.
#*********************************************************

ifeq ($(NDS_BUILD_SYSTEM), FUSION)
export LIBRARIES_DIR_lua:= darwin_system_platform_components/rnc/src/xmppserver/src/server/lua
export LIBRARIES_DIR_lxp:= darwin_system_platform_components/rnc/src/xmppserver/src/server/luaexpat
export LIBRARIES_DIR_socket:= darwin_system_platform_components/rnc/src/xmppserver/src/server/luasocket/socket
export LIBRARIES_DIR_mime := darwin_system_platform_components/rnc/src/xmppserver/src/server/luasocket/mime
export LIBRARIES_DIR_unix:= darwin_system_platform_components/rnc/src/xmppserver/src/server/luasocket/unix
export LIBRARIES_DIR_lfs:= darwin_system_platform_components/rnc/src/xmppserver/src/server/luafilesystem
export LIBRARIES_DIR_util:= darwin_system_platform_components/rnc/src/xmppserver/src/server/prosody/util
export LIBRARIES_DIR_xmppserver:= darwin_system_platform_components/rnc/src/xmppserver/src/server
endif

ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)
export LIBRARIES_DIR_lualib:= notification_services/xmppserver/src/server/lualib
export LIBRARIES_OUTDIR_lualib:= notification_services/xmppserver/src/server/lualib
export LIBRARIES_DIR_lxp:= notification_services/xmppserver/src/server/luaexpat
export LIBRARIES_DIR_socket:= notification_services/xmppserver/src/server/luasocket/socket
export LIBRARIES_DIR_mime := notification_services/xmppserver/src/server/luasocket/mime
export LIBRARIES_DIR_unix:= notification_services/xmppserver/src/server/luasocket/unix
export LIBRARIES_DIR_lfs:= notification_services/xmppserver/src/server/luafilesystem
export LIBRARIES_DIR_icu:= notification_services/xmppserver/src/server/prosody/icu
export LIBRARIES_DIR_util:= notification_services/xmppserver/src/server/prosody/util
export LIBRARIES_DIR_xmppserver:= notification_services/xmppserver/src/server
endif

install:
ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)
	#--SSL is mandatory for prosody process to boot up it is used to link prosody util lib.
	-@echo "+++++++++Compiling SSL++++++++++++++"
	#@$(COMMANDS_CP) -vf $(VOB_ROOT)/MHC_SSL/openssl/crypto/obj_mac.num $(VOB_ROOT)/MHC_SSL/openssl/crypto/objects
	#@chmod 777 $(VOB_ROOT)/MHC_SSL/openssl/crypto/objects/obj_mac.num
	$(NDS_MAKE) build_libs CC=$(strip $(LOCAL_PLATFORM_CC)) -C $(VOB_ROOT)/MHC_SSL/openssl
endif

	$(MAKE) -$(CCASE_MAKEFLAGS) --directory=$(COMPONENT_XMPPSERVER_PATH)/lua/lualib			$(MAKE_ARGS)
	$(MAKE) -$(CCASE_MAKEFLAGS) --directory=$(COMPONENT_XMPPSERVER_PATH)/luaexpat 			$(MAKE_ARGS)
	$(MAKE) -$(CCASE_MAKEFLAGS) --directory=$(COMPONENT_XMPPSERVER_PATH)/luasocket/mime 	$(MAKE_ARGS)
	$(MAKE) -$(CCASE_MAKEFLAGS) --directory=$(COMPONENT_XMPPSERVER_PATH)/luasocket/socket 	$(MAKE_ARGS)
	$(MAKE) -$(CCASE_MAKEFLAGS) --directory=$(COMPONENT_XMPPSERVER_PATH)/luasocket/unix 	$(MAKE_ARGS)
	$(MAKE) -$(CCASE_MAKEFLAGS) --directory=$(COMPONENT_XMPPSERVER_PATH)/luafilesystem 		$(MAKE_ARGS)
	$(MAKE) -$(CCASE_MAKEFLAGS) --directory=$(COMPONENT_XMPPSERVER_PATH)/prosody 			$(MAKE_ARGS)
ifeq ($(NDS_BUILD_SYSTEM), FUSION)
	$(COMMANDS_MKDIR) $(NDS_OUT_FS)/xmppserver
	$(COMMANDS_CP) $(COMPONENT_XMPPSERVER_PATH)/luaexpat/src/lxp/lom.lua $(NDS_OUT_FS)/xmppserver/
	$(COMMANDS_MV) $(NDS_OUT_FS)/lib/liblxp.so 		$(NDS_OUT_FS)/lib/lxp.so
	$(COMMANDS_MV) $(NDS_OUT_FS)/lib/libsocket.so 	$(NDS_OUT_FS)/lib/socket.so
	$(COMMANDS_MV) $(NDS_OUT_FS)/lib/libmime.so 	$(NDS_OUT_FS)/lib/mime.so
	$(COMMANDS_MV) $(NDS_OUT_FS)/lib/libunix.so 	$(NDS_OUT_FS)/lib/unix.so
	$(COMMANDS_MV) $(NDS_OUT_FS)/lib/liblfs.so 	$(NDS_OUT_FS)/lib/lfs.so
endif

ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)
	$(COMMANDS_MV) $(NDS_BUILD_ROOT)/components/notification_services/xmppserver/src/server/lualib/liblualib.so		$(NDS_BUILD_ROOT)/components/notification_services/xmppserver/libs/liblualib.so
	$(COMMANDS_MV) $(NDS_BUILD_ROOT)/components/notification_services/xmppserver/src/server/luaexpat/liblxp.so		$(NDS_BUILD_ROOT)/components/notification_services/xmppserver/libs/lxp.so
	$(COMMANDS_MV) $(NDS_BUILD_ROOT)/components/notification_services/xmppserver/src/server/luasocket/socket/libsocket.so 	$(NDS_BUILD_ROOT)/components/notification_services/xmppserver/libs/socket.so
	$(COMMANDS_MV) $(NDS_BUILD_ROOT)/components/notification_services/xmppserver/src/server/luasocket/mime/libmime.so 	$(NDS_BUILD_ROOT)/components/notification_services/xmppserver/libs/mime.so
	$(COMMANDS_MV) $(NDS_BUILD_ROOT)/components/notification_services/xmppserver/src/server/luasocket/unix/libunix.so 	$(NDS_BUILD_ROOT)/components/notification_services/xmppserver/libs/unix.so
	$(COMMANDS_MV) $(NDS_BUILD_ROOT)/components/notification_services/xmppserver/src/server/luafilesystem/liblfs.so		$(NDS_BUILD_ROOT)/components/notification_services/xmppserver/libs/lfs.so
	$(COMMANDS_CP) -Pf $(NDS_BUILD_ROOT)/components/notification_services/xmppserver/src/server/prosody/icu/icu-$(NDS_PLATFORM)/lib/*	$(NDS_BUILD_ROOT)/components/notification_services/xmppserver/libs/
	$(COMMANDS_CP) -Pf $(VOB_ROOT)/MHC_SSL/openssl/*.so* 	$(NDS_BUILD_ROOT)/components/notification_services/xmppserver/libs/
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)
include $(NDS_ROOT)/library.mk
endif

###################
# End of makefile #
###################



