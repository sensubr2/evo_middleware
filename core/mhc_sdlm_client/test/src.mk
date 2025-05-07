#############################################################################
#  Copyright (c) 2013  : Cisco Systems, Inc.
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in Cisco Systems, Inc. without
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

COMPONENT_C_FILES :=
COMPONENT_C_FILES += ut/mhc_sdlm_test_init.c

COMPONENT_C_FILES += mock/mhc_sdlm_mock_main.c
COMPONENT_C_FILES += mock/mhc_sdlm_mock.c
COMPONENT_C_FILES += mock/mhc_mock.c
COMPONENT_C_FILES += mock/mhc_sdlm_mock_cmcf.c
COMPONENT_C_FILES += mock/mhc_sdlm_mock_core.c
COMPONENT_C_FILES += mock/mhc_sdlm_mock_cisco_safec.c

COMPONENT_C_FILES += ut/mhc_sdlm_test_suites.c


###################
# End of Makefile #
###################
