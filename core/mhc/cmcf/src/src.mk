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
#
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
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled.
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  SOURCE_OFFSET                        Offset from the source location
#
##############################################################################
ifneq (cdi,$(DRIVERS_API))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cmcf_sem.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cmcf_unistd.c
endif
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cmcf_systemconfig_private.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cmcf_systemconfig_version.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cmcf_systemconfig.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cmcf_storage_longlong.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cmcf_systemalarm.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cmcf_memman.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cmcf_systemtime.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cmcf_systemutil_ctx.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cmcf_systemitc.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cmcf_systemutil_mutex.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cmcf_systemutil_thread.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cmcf_diag.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cmcf_dbengine_api.c

###################
# End of Makefile #
###################
