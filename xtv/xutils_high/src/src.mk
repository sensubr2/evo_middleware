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

COMPONENT_C_FILES := xutils.c 
ifeq ($(findstring XTVSER_FEATURE_USE_TMPFS, $(PROJECT_DEFINES)), )
COMPONENT_C_FILES += xutil_disk.c psc_errors.c
else
COMPONENT_C_FILES += xutil_tmpfs.c psc_errors.c
endif
COMPONENT_C_FILES += xkwords.c 

ifneq (,$(findstring ENABLE_XTV_EVENT_PROFILING,$(PROJECT_DEFINES)))
COMPONENT_C_FILES += xtv_event_profiling.c
endif

###################
# End of Makefile #
###################
