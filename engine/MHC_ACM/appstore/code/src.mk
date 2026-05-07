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
#  Description  :  Script to define C source files for compiling smp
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
#  SOURCE_LOCATION      Source root directory
#
##############################################################################

ifeq ($(strip $(FEATURE_MULTI_PROC_SYSTEM)), used)

ifeq (MW_PROCESS, $(strip $(EVOLUTION_PROCESS_TYPE)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appcatalog.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appinfo.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)manifest.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)downloadmanager.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)dsmccdatasource.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)localdatasource.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)serviceaccesslayer.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)httpdatasource.c

ifeq (used, $(strip $(FEATURE_NGBH_SUPPORT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)parsexait.c
else
COMPONENT_C_FILES+=$(SOURCE_OFFSET)parsepait.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)acmpaitdata.c
endif

endif

ifneq ($(filter $(EVOLUTION_PROCESS_TYPE),BROWSER_PROCESS QT_PROCESS NETFLIX_PROCESS),)
ifeq (used, $(strip $(FEATURE_NGBH_SUPPORT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)parsexait.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)client_stub.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appinfo.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)manifest.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)dsmccdatasource_client.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)localdatasource_client.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)httpdatasource_client.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appcatalog_client.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appstore_client.c

else
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appinfo.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)manifest.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appinfo_client_stub.c

endif

endif


else
##If multiprocessing Not enabled.
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appcatalog.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appinfo.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)downloadmanager.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)dsmccdatasource.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)localdatasource.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)parsepait.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)serviceaccesslayer.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)httpdatasource.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)manifest.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)acmpaitdata.c
endif


###################
# End of Makefile #
###################
