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
#  File Name    :  makefile
#  Version      :
#  Type of file :  makefile
#  Description  :  Script to generate and compile the PDM mock
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version
##############################################################################

# Editable things in this section -
# See $(NDS_ROOT)/tools/nds/auto_mock/readme.txt for full details

COMPONENT_PREFIX := cm
ORIG_COMPONENT_NAME := gsa

COMPONENT_INCLUDE_PATHS:=../inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemcommon/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/diag/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/memman/inc
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/tests/CUnit-2.0-2/CUnit/Headers

##############################################################################

include $(NDS_ROOT)/tools/nds/auto_mock/mock.mk


