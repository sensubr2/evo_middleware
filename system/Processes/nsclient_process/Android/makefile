################################################################################
#
# Copyright (c) Cisco Systems Inc. 2017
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
################################################################################
#
# Project Name     : Android
# Task/Module Name : Android Notification Service
# File Name        : makefile
# Author           : Sasikumar D (sasdhana@cisco.com)
# Description      : Script to compile Android Notification Service component
#
################################################################################
#
# Modification History
# --------------------
#
#
################################################################################

include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
-include $(NDS_ROOT)/projects/$(CUSTOMER)/defines.mk

#COMPONENTS_DIR:=$(NDS_ROOT)/components

COMPONENT_NAME:=Android

#*******************************************************************************
# Compiler defines
#*******************************************************************************
COMPONENT_CC_DEFINES:=

ifeq (debug, $(NDS_BUILD_TYPE))
COMPONENT_CC_DEFINES+=ENABLE_NS_ANDROID_DEBUG
endif

#*******************************************************************************
# Include paths
#*******************************************************************************
#COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/notification_services/Android/inc
COMPONENT_INCLUDE_PATHS+=./inc

include src.mk
include $(NDS_ROOT)/library.mk

