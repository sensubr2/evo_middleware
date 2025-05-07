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
#  Description  :  Script to define C source files for compiling MHC SDLM Client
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

COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/src/sdlm_cfg.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/src/sdlm_memman.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/src/sdlm_mhc_task.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/src/sdlm_mhch.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/src/sdlm_mhch_int.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/src/sdlm_module_handler.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/src/sdlm_parseCRX.c
#include this stub file when project profile needs
ifeq (tsky, $(strip $(VERIFIER_TYPE)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/src/verifier_stub.c
endif
ifeq (skymex, $(strip $(VERIFIER_TYPE)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/src/verifier_stub.c
endif
COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/src/x509.c
ifeq (used, $(strip $(FEATURE_CMAF_2_0)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/src/sdlm_appinfo.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/src/sdlm_parsepait.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/src/sdlm_vsCVT.c

ifeq (used, $(strip $(FEATURE_SAM)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/src/sdlm_sam.c
endif

ifeq (used, $(strip $(FEATURE_SDLM_FLASH)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/src/sdlm_flash.c
endif

ifneq ($(BUILD_UNIT_TEST), yes)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/src/sdlm_dbus_init.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/dbus_adaptor/msc_dbus_server.cpp
endif
endif
###################
# End of Makefile #
###################

