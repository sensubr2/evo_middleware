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

LOCAL_MSG:= ************ IRIS-MPL-LIVE implementation files *************

COMPONENT_C_FILES :=

$(call WARNING, LOCAL_MSG)

ifeq ($(MPL_LIBRARY_IMPL_iris-mpl-live),platform)
COMPONENT_C_FILES += iris-mpl-live.c
endif


ifeq ($(IRIS_LIVE_SWESP),used)
ifeq ($(MPL_LIBRARY_IMPL_iris-mpl-live-espull),platform)
COMPONENT_C_FILES += iris-mpl-live-swesp-espull.c
COMPONENT_C_FILES += iris-mpl-live-device.c
endif
else
##IRIS_LIVE_SWTSP
ifeq ($(MPL_LIBRARY_IMPL_iris-mpl-live-tspush),platform)
COMPONENT_C_FILES += iris-mpl-live-swtsp-tspush.c
COMPONENT_C_FILES += iris-mpl-live-device.c
endif
endif

###################
# End of Makefile #
###################
