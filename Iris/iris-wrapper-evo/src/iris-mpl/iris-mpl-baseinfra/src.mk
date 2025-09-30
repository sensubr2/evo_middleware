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

LOCAL_MSG:= ************ IRIS-MPL-BASEINFRA implementation files *************

COMPONENT_C_FILES :=

$(call WARNING, LOCAL_MSG)

ifneq ($(strip $(IRIS_MPL_LITE)), used)
ifeq ($(MPL_LIBRARY_IMPL_iris-mpl-infra-logger),platform)
COMPONENT_C_FILES += iris-mpl-infra-logger.c
endif

ifeq ($(MPL_LIBRARY_IMPL_iris-mpl-infra-time),platform)
COMPONENT_C_FILES += iris-mpl-infra-time.c
endif

ifeq ($(strip $(IRIS_CLIENT_PLUGIN_ARCH)), used)
ifeq ($(MPL_LIBRARY_IMPL_iris-mpl-os),platform)
COMPONENT_C_FILES += iris-mpl-infra-os.c
endif
endif
endif

ifeq ($(MPL_LIBRARY_IMPL_iris-mpl-infra-probe),platform)
COMPONENT_C_FILES += iris-mpl-infra-probe.c
endif

ifeq ($(MPL_LIBRARY_IMPL_iris-mpl-storage),platform)
COMPONENT_C_FILES += iris-mpl-infra-storage.c
endif

ifeq ($(MPL_LIBRARY_IMPL_iris-mpl-sysinfo),platform)
COMPONENT_C_FILES += iris-mpl-infra-sysinfo.c
endif

ifeq ($(MPL_LIBRARY_IMPL_iris-mpl-ext-fs),platform)
COMPONENT_C_FILES += iris-mpl-ext-fs-impl.c

ifeq ($(strip $(IRIS_EXTERNAL_FS_SUPPORT)), used)
COMPONENT_C_FILES += iris-mpl-infra-ext-fs.c
endif

ifeq ($(strip $(IRIS_FLASH_FS_SUPPORT)), used)
COMPONENT_C_FILES += iris-mpl-infra-posix-fs.c
endif

endif

###################
# End of Makefile #
###################
