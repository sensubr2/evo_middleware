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

LOCAL_MSG:= ************ IRIS-MPL-INTERNAL-API-STUB implementation files *************

COMPONENT_C_FILES :=

$(call WARNING, LOCAL_MSG)

ifneq ($(MPL_LIBRARY_IMPL_iris-mpl-infra-time),platform)
COMPONENT_C_FILES += iris-mpl-time-stub.c
endif

ifneq ($(MPL_LIBRARY_IMPL_iris-mpl-live),platform)
COMPONENT_C_FILES += iris-mpl-live-stub.c
endif

ifneq ($(MPL_LIBRARY_IMPL_iris-mpl-infra-probe),platform)
COMPONENT_C_FILES += iris-mpl-probe-stub.c
endif

ifneq ($(MPL_LIBRARY_IMPL_iris-mpl-infra-storage),platform)
COMPONENT_C_FILES += iris-mpl-storage-stub.c
endif

ifneq ($(MPL_LIBRARY_IMPL_iris-mpl-infra-sysinfo),platform)
COMPONENT_C_FILES += iris-mpl-sysinfo-stub.c
endif


# In DMT4 platform we face build issue when there is no .o files in this module.
# Since for the platform builds this stub module is not compiled. we don't have any .o files inside this module.
# So added a dummy file to avoid the build issue.
COMPONENT_C_FILES += internal-stub.c

###################
# End of Makefile #
###################
