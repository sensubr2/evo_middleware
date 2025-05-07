# Copyright (c) Synamedia Limited 2021
#
# P R O P R I E T A R Y & C O N F I D E N T I A L
#
# The copyright of this code and related documentation together with
# any other associated intellectual property rights are vested in
# Synamedia Limited and may not be used except in accordance with the terms
# of the licence that you have entered into with Synamedia Limited
# Use of this material without an express license from Synamedia Limited
# shall be an infringement of copyright and any other intellectual
# property rights that may be incorporated with this material.
###############################################################################
#  File Name    :  src.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define C source files for compiling prov_mgr module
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
#  Symbols appearing in this script
#  --------------------------------
#  Name                 Description
#  ----                 -----------
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled.
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  SOURCE_OFFSET                        Offset from the source location
#
##############################################################################
-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

LOCAL_MSG:= "************ provision module source  Files *************"
    $(call WARNING, LOCAL_MSG)

COMPONENT_C_FILES+=provision_init.c
COMPONENT_C_FILES+=provision_api.c
COMPONENT_C_FILES+=provision_http.c
COMPONENT_C_FILES+=provision_platform.c
COMPONENT_C_FILES+=provision_task.c
###################
# End of Makefile #
###################
