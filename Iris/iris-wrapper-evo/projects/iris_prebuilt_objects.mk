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
#  File Name    :  targets.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define compiler options
#
####################################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version
#
####################################################################################
#
#  Symbols appearing in this script
#  --------------------------------
#  Name                 Description
#  ----                 -----------
#  COMPONENT_CC_DEFINES Exported project specific compiler defines
#
####################################################################################
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

ifeq ($(IRIS_SDK_BUILD_TYPE), )
IRIS_SDK_BUILD_TYPE:=$(NDS_BUILD_TYPE)
endif

# For now, we support client sdk plugin split library architecture when export
# IRIS_CLIENT_PLUGIN_ARCH is set to used. Once old model testing is stopped,
# we will remove 'libiris-sdk.a' linking and make split model the default.
ifeq ($(strip $(IRIS_CLIENT_PLUGIN_ARCH)), used)
COMPONENT_PREBUILT_OBJECTS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_iris-wrapper-evo)/deps/iris-sdk/libs/BLD_$(NDS_PLATFORM)/$(IRIS_SDK_BUILD_TYPE)/libiris-client-sdk.a
COMPONENT_PREBUILT_OBJECTS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_iris-wrapper-evo)/deps/iris-sdk/libs/BLD_$(NDS_PLATFORM)/$(IRIS_SDK_BUILD_TYPE)/libiris-plugins.a
else
COMPONENT_PREBUILT_OBJECTS:=$(COMPONENTS_DIR)/dai-sdk-evo/libs/BLD_$(NDS_PLATFORM)/$(IRIS_SDK_BUILD_TYPE)/libiris-sdk.a
endif

