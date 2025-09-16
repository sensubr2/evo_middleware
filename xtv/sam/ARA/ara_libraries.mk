######################
# ARA SUB MODULES   #                              
######################
LIBRARIES_MAKEDIR_ara_client := $(XTV_PATH)/xtvser/ara/client/src
LIBRARIES_OUTDIR_ara_client := $(XTV_PATH)/xtvser/ara/client

LIBRARIES_MAKEDIR_ara_common := $(XTV_PATH)/xtvser/ara/common/src
LIBRARIES_OUTDIR_ara_common := $(XTV_PATH)/xtvser/ara/common

LIBRARIES_MAKEDIR_ara_server := $(XTV_PATH)/xtvser/ara/server/src
LIBRARIES_OUTDIR_ara_server := $(XTV_PATH)/xtvser/ara/server

COMPONENT_INCLUDE_PATHS += ../inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/ara/common/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/ara/server/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/ara/client/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/include



