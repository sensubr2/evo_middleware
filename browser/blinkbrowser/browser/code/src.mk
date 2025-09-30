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
# Project Name                : Blink
# Task/Module Name         :
# File Name                      : src.mk
# Author                          : Vinay
# Description                    : Script to define source files
#
################################################################
ifneq ($(strip $(FEATURE_CMAF_2_0)), used)
COMPONENT_C_FILES+=browser/code/bz_app_enginit.cpp
else
COMPONENT_C_FILES+=browser/code/bz_app_enginit_ib.cpp
endif
COMPONENT_C_FILES+=browser/code/log/bz_app_debug.cpp
COMPONENT_C_FILES+=browser/code/bz_app_browser_config.cpp
ifneq ($(strip $(FEATURE_CMAF_2_0)), used)
#ifdef BZAPP_IEX_DEBUG
COMPONENT_C_FILES+=browser/code/bz_app_selenium_helper.cpp
#endif
endif
