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

LOCAL_MSG:= ************ IRIS-MPL-DATA implementation files *************

COMPONENT_C_FILES :=

$(call WARNING, LOCAL_MSG)

ifeq ($(MPL_LIBRARY_IMPL_iris-mpl-data-pes),platform)
COMPONENT_C_FILES += iris-mpl-data-pes-collector.c
COMPONENT_C_FILES += iris-mpl-data-pes-device.c
endif

ifeq ($(MPL_LIBRARY_IMPL_iris-mpl-data-service),platform)
COMPONENT_C_FILES += iris-mpl-data-service.c
ifeq ($(strip $(IRIS_DATA_FILTER_ON_SCD_XCONN)),used)
COMPONENT_C_FILES += iris-data-impl-serv-mgr-sharedscdxcon.c
else
COMPONENT_C_FILES += iris-mpl-data-serv-mgr-simple.c
endif
COMPONENT_C_FILES += iris-mpl-data-serv-disc.c
COMPONENT_C_FILES += iris-mpl-data-enqutils.c
endif

ifeq ($(MPL_LIBRARY_IMPL_iris-mpl-data-section),platform)
COMPONENT_C_FILES += iris-mpl-data-section.c
endif

###################
# End of Makefile #
###################
