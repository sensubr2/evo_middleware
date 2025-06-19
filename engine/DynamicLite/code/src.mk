#############################################################################
#  Copyright (c) 2011  : NDS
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
#  Description  :  Script to define C source files for compiling dynamiclite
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

COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/src/dldatabase.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/src/dldebug.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/src/dlfile.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/src/dlparser.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/src/dlpersist.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/src/dltask.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/src/dlutil.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/src/dlversion.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/src/dynamiclite.c
ifeq ($(strip $(FEATURE_IP_SUPPORT)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/src/dlip.c
endif

ifeq ($(strip $(FEATURE_MHC_SUPPORT)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/src/dlmhc.c
endif

ifeq ($(strip $(FEATURE_NGBH_SUPPORT)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/src/dljsonconvert.c
endif
###################
# End of Makefile #
###################

