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
# File Name        : src.mk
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

COMPONENT_C_FILES:=

ifeq (used, $(strip $(FEATURE_REF_API_SUPPORT)))
COMPONENT_C_FILES+=ref_notifications.c
endif


