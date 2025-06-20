#
# Copyright (c) NDS Limited 2005
#
# P R O P R I E T A R Y & C O N F I D E N T I A L
#
# The copyright of this code and related documentation together with
# any other associated intellectual property rights are vested in
# NDS Limited and may not be used except in accordance with the terms
# of the licence that you have entered into with NDS Limited.
# Use of this material without an express licence from NDS Limited
# shall be an infringement of copyright and any other intellectual
# property rights that may be incorporated with this material.
#

ifeq ($(NDS_BUILD_SYSTEM), FUSION)
LIBRARIES_DIR_lua:= darwin_system_platform_components/rnc/src/xmppserver/src/server/lua
LIBRARIES_DIR_lxp:= darwin_system_platform_components/rnc/src/xmppserver/src/server/luaexpat
LIBRARIES_DIR_socket:= darwin_system_platform_components/rnc/src/xmppserver/src/server/luasocket/socket
LIBRARIES_DIR_mime := darwin_system_platform_components/rnc/src/xmppserver/src/server/luasocket/mime
LIBRARIES_DIR_unix:= darwin_system_platform_components/rnc/src/xmppserver/src/server/luasocket/unix
LIBRARIES_DIR_lfs:= darwin_system_platform_components/rnc/src/xmppserver/src/server/luafilesystem
LIBRARIES_DIR_util:= darwin_system_platform_components/rnc/src/xmppserver/src/server/prosody/util
LIBRARIES_DIR_xmppserver:= darwin_system_platform_components/rnc/src/xmppserver/src/server
endif

ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)
LIBRARIES_DIR_lua:= $(NDS_ROOT)/components/notification_services/xmppserver/src/server/lua
LIBRARIES_DIR_lxp:= $(NDS_ROOT)/components/notification_services/xmppserver/src/server/luaexpat
LIBRARIES_DIR_socket:= $(NDS_ROOT)/components/notification_services/xmppserver/src/server/luasocket/socket
LIBRARIES_DIR_mime := $(NDS_ROOT)/components/notification_services/xmppserver/src/server/luasocket/mime
LIBRARIES_DIR_unix:= $(NDS_ROOT)/components/notification_services/xmppserver/src/server/luasocket/unix
LIBRARIES_DIR_lfs:= $(NDS_ROOT)/components/notification_services/xmppserver/src/server/luafilesystem
LIBRARIES_DIR_util:= $(NDS_ROOT)/components/notification_services/xmppserver/src/server/prosody/util
LIBRARIES_DIR_xmppserver:= $(NDS_ROOT)/components/notification_services/xmppserver/src/server

endif
