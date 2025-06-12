# Copyright (c) NDS Limited 2006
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
# CAUTION: This makefile should not be updated without the approval of the
# GM product team.
#

COMPONENT_NAME:=avcu_process
NDS_USE_CPP:=YES
include $(NDS_ROOT)/projects/$(NDS_BUILD_PROJECT)/build_options.mk
include src.mk

# FFMPEG_SOURCE_BASE is defined by the avcu_build.sh / makecomponent.sh

COMPONENT_OUTPUT_PATH=../processes/
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/avcu/test/
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/avcu/test/cunit/include

COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/avcu/src/server/$(FFMPEG_SOURCE_BASE) 
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/avcu/src/server/$(FFMPEG_SOURCE_BASE)/libavformat
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/avcu/src/server/$(FFMPEG_SOURCE_BASE)/libavcodec
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/avcu/src/server/$(FFMPEG_SOURCE_BASE)/libavutil
ifeq ($(FFMPEG_SOURCE_BASE), ffmpeg)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/avcu/src/server/$(FFMPEG_SOURCE_BASE)/libavcore
endif
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/avcu/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/http/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/diag/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/memman/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemcommon/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemalarm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemtime/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemitc/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/security_services/vgdrm/inc

COMPONENT_SOURCE_LIBRARIES+=avcu_test
COMPONENT_SOURCE_LIBRARIES+=avcu_server_cunit

ifeq ($(STANDALONE), NO)
	COMPONENT_SOURCE_LIBRARIES += memman
	COMPONENT_SOURCE_LIBRARIES += diag_log
	COMPONENT_SOURCE_LIBRARIES += systemutil
	COMPONENT_SOURCE_LIBRARIES += systemconfig
ifeq ($(HTTP_LIB), nds)
ifeq ($(NDS_BUILD_SYSTEM),FUSION)
	COMPONENT_SOURCE_LIBRARIES += http
	COMPONENT_SOURCE_LIBRARIES += systemalarm
	COMPONENT_SOURCE_LIBRARIES += systemtime
	COMPONENT_SOURCE_LIBRARIES += systemitc
	COMPONENT_SOURCE_LIBRARIES += systemlocator
	COMPONENT_SOURCE_LIBRARIES += systemstring
	COMPONENT_SOURCE_LIBRARIES += systemlang
	COMPONENT_SOURCE_LIBRARIES += IPC_SERVER
	COMPONENT_SOURCE_LIBRARIES += IPC_CLIENT
endif
endif
endif


COMPONENT_PROCESS_OPTIONS_ADD := -lm

	
include $(NDS_ROOT)/process.mk
