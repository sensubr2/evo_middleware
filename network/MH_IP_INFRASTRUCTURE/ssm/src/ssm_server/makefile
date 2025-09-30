
COMPONENTS_DIR:=../../../..

include src.mk

COMPONENT_NAME:=ssm_server

COMPONENT_SOURCE_LIBRARIES := ssm_common


COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ssm/src/ssm_server
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ssm/src/common_headers
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ssm/inc

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ncm/inc

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi4/INC
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/api_4_0/inc


#COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ipc/inc
#madhu
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/ipc_fw/ipc/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/ipc_fw/ipcutil/inc
#madhu end
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/cmcf_evolution/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/FOS_INC
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)

ifeq ($(USE_MEMWATCH), YES)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_resource_management/ssm/test/memwatch
endif

#COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_control_and_diagnostics/sysinit/inc

#COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemcommon/inc
#COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/diag/inc
#COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/memman/inc
#COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemitc/inc
#COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemconfig/inc
#COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemutil/inc
#COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemstring/inc
#COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemlang/inc

COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/

#include $(COMPONENTS_DIR)/ssm/src/ssm_libraries.mk

include $(NDS_ROOT)/library.mk


