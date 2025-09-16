#############################################################################
#  Copyright (c) 2005  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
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
##############################################################################

COMPONENT_C_FILES := ctlg_plugins.c ctlg_debug.c plugin_general.c

## EXTERNAL EXPANSION DISK feature ##
ifneq (,$(findstring XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK,$(PROJECT_DEFINES)))
COMPONENT_C_FILES += plugin_external_disks.c
else
COMPONENT_C_FILES += plugin_external_disks_stubs.c
endif

## DSU feature ##
ifneq (,$(findstring XTVSER_FEATURE_DYNAMICAL_SUBSCRIPTION_UPDATE,$(PROJECT_DEFINES)))
COMPONENT_C_FILES += plugin_dsu.c
else
COMPONENT_C_FILES += plugin_dsu_stubs.c
endif

## PVOD control feature ##
ifneq (,$(findstring XTVSER_FEATURE_PVOD_CONTROL,$(PROJECT_DEFINES)))
COMPONENT_C_FILES += plugin_pvod_control.c
else
COMPONENT_C_FILES += plugin_pvod_control_stubs.c
endif

## BDL feature ##
ifneq (,$(findstring XTVSER_FEATURE_BDL,$(PROJECT_DEFINES)))
COMPONENT_C_FILES += plugin_bdl.c
else
COMPONENT_C_FILES += plugin_bdl_stubs.c
endif

## COLLAPSE feature ##
ifneq (,$(findstring XTVSER_FEATURE_COLLAPSE,$(PROJECT_DEFINES)))
COMPONENT_C_FILES += plugin_collapse.c
else
COMPONENT_C_FILES += plugin_collapse_stubs.c
endif

## XDAT feature ##
ifdef XDAT
COMPONENT_C_FILES += ctlg_xdat.c 
endif

## PDL feature ##
ifneq (,$(findstring XTVSER_FEATURE_PDL,$(PROJECT_DEFINES)))
COMPONENT_C_FILES += plugin_pdl.c
else
COMPONENT_C_FILES += plugin_pdl_stubs.c
endif

## PULL VOD feature ##
ifneq (,$(findstring XTVSER_FEATURE_PULLVOD,$(PROJECT_DEFINES)))
COMPONENT_C_FILES += plugin_pullvod.c
else
COMPONENT_C_FILES += plugin_pullvod_stubs.c
endif

## IPVOD should enable for both PDL and pullVOD ##
ifneq (,$(filter $(PROJECT_DEFINES), XTVSER_FEATURE_PDL XTVSER_FEATURE_PULLVOD))
COMPONENT_C_FILES += plugin_ipvod.c
else
COMPONENT_C_FILES += plugin_ipvod_stubs.c
endif


###################
# End of Makefile #
###################
