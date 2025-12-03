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

include $(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_iris-wrapper-evo)/projects/iris_defines.mk


# If IRIS_SDK enabled, iris-wrapper-evo should be built to link iris-sdk library
COMPONENT_SOURCE_LIBRARIES += iris-wrapper-evo
ifneq ($(strip $(IRIS_CLIENT_PLUGIN_ARCH)), used)
COMPONENT_SOURCE_LIBRARIES += dai-sdk-evo
endif

#Since RNC is removed, IRIS_DATA_TMS_PAM define is not anymore should be used
