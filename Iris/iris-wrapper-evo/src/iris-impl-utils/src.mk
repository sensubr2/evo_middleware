#############################################################################
#  Copyright (c) 2022  : Synamedia Ltd
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in Synamedia Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  src.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define C source files for compiling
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
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled,
#                       including relative path
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#
##############################################################################

LOCAL_MSG:= ************ IRIS-IMPL-UTIL files *************

COMPONENT_C_FILES :=

$(call WARNING, LOCAL_MSG)

COMPONENT_C_FILES += iris-impl-util-log.c
COMPONENT_C_FILES += iris-impl-util-mem.c
COMPONENT_C_FILES += iris-impl-util-thread.c
COMPONENT_C_FILES += iris-impl-util-circular-buffer.c
COMPONENT_C_FILES += iris-impl-util-pts-utils.c
COMPONENT_C_FILES += iris-impl-util-watchdog.c
COMPONENT_C_FILES += iris-impl-util-time-utils.c

###################
# End of Makefile #
###################
