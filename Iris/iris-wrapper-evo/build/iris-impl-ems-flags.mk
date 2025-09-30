#############################################################################
#  Copyright (c) 2023  : SYNAMEDIA
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in SYNAMEDIA Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  iris_debug_defines.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define compiler debug options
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
#
##############################################################################

# Derive other paths based on IRIS-EVO-IMPL-DIR directory path
ifeq ($(strip $(IRIS_CLIENT_PLUGIN_ARCH)), used)
export IRIS_TEST_FRAMEWORK_INC_DIR := $(LIBIRIS_DIR)/iris-test-framework
else
export IRIS_TEST_FRAMEWORK_INC_DIR := $(COMPONENTS_DIR)/dai-sdk-evo/iris-test-framework
endif

ifneq (,$(wildcard $(IRIS_TEST_FRAMEWORK_INC_DIR)/inc/iris-test-framework.h))
IRIS_TEST_FRAMEWORK_INC_PRESENT:=true
endif

