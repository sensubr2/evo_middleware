################################################################
#
# Copyright (c) Cisco Systems Inc. 2014
#
# P R O P R I E T A R Y  &  C O N F I D E N T I A L
#
# The copyright of this code and related documentation together with any other
# associated intellectual property rights are vested in Cisco Systems and may
# not be used except in accordance with the terms of the license that you have
# entered into with Cisco Systems Inc.. Use of this material without an express
# license from Cisco Systems Inc. shall be an infringement of copyright and any
# other intellectual property rights that may be incorporated with this material.
#
################################################################
#
# Project Name            : Blink
# Task/Module Name    : 
# File Name                 : src.mk
# Author                     : Vinay
# Description                : Script to define source files 
#
################################################################
include $(SOURCE_LOCATION)/browser/code/src.mk
include $(SOURCE_LOCATION)/browser/code/error_page/src.mk
include $(SOURCE_LOCATION)/browser/code/launcher/event/src.mk
include $(SOURCE_LOCATION)/browser/code/launcher/src.mk
include $(SOURCE_LOCATION)/browser/code/graphics/src.mk
include $(SOURCE_LOCATION)/browser/code/media/src.mk
include $(SOURCE_LOCATION)/browser/code/jspa/src.mk
include $(SOURCE_LOCATION)/browser/code/utils/src.mk
include $(SOURCE_LOCATION)/browser/code/memory/src.mk
ifeq ($(strip $(FEATURE_CMAF_2_0)), used)
include $(SOURCE_LOCATION)/browser/code/dbus_interface/src.mk
endif
COMPONENT_C_FILES+=browser/bz_version.c


###################
# End of Makefile #
###################
