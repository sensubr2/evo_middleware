#############################################################################
#  Copyright (c) 2010  : NDS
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
#  Description  :  Script to generate and compile the CMDC mock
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

# CMDC is part of SYSTEM_INFRASTRUCTURE (Component is sys_cmdc_mock)

COMPONENT_PREFIX := sys
ORIG_COMPONENT_NAME := cmdc

#include ../inc/dependencies.mk
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/cmdc/mock/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/tests/CUnit-2.0-2/CUnit/Headers
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/cmdc/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/cmdc/src/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/cmdc/src/cmdc_response
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/misc_libraries/http/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/diag/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/memman/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemcommon/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemconfig/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemstring/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemutil/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemitc/inc

##############################################################################

include $(NDS_ROOT)/tools/nds/auto_mock/mock.mk




