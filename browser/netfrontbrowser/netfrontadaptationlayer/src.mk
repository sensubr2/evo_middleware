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
#  Author       :  Vinod Kumar Mishra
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

include $(SOURCE_LOCATION)/netfrontadaptationlayer/application/code/src.mk
include $(SOURCE_LOCATION)/netfrontadaptationlayer/navigation/code/src.mk
include $(SOURCE_LOCATION)/netfrontadaptationlayer/peer/code/src.mk
include $(SOURCE_LOCATION)/netfrontadaptationlayer/peer/code/hbbtv/src.mk
include $(SOURCE_LOCATION)/netfrontadaptationlayer/platform/code/src.mk
include $(SOURCE_LOCATION)/netfrontadaptationlayer/ui/code/src.mk
include $(SOURCE_LOCATION)/netfrontadaptationlayer/plugin/code/src.mk
include $(SOURCE_LOCATION)/netfrontadaptationlayer/resources/src.mk

ifeq ($(APP), droid)
include $(SOURCE_LOCATION)/netfrontadaptationlayer/testsuite/code/src.mk

# Compiling automated.c file from core for generating automated cunit test report
COMPONENT_C_FILES+=$(COMPONENTS_DIR)/core_4_0/cunit/code/Automated.c
endif

COMPONENT_C_FILES+=netfrontadaptationlayer/nfversion.c


###################
# End of Makefile #
###################
