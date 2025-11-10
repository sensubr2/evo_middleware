#
# Copyright (c) NDS Limited 2005
#
# P R O P R I E T A R Y & C O N F I D E N T I A L
#
# The copyright of this code and related documentation together with
# any other associated intellectual property rights are vested in
# NDS Limited and may not be used except in accordance with the terms
# of the licence that you have entered into with NDS Limited.
# Use of this material without an express licence from NDS Limited
# shall be an infringement of copyright and any other intellectual
# property rights that may be incorporated with this material.
#

export NDS_BUILD_SYSTEM:=EVOLUTION
export RNC_BUILD_METHOD:=full_make
export RNC_MK_MW:=evo

LIBRARIES_OUTDIR_NS  := $(LIBRARIES_OUTDIR_notification_services)/NS
LIBRARIES_MAKEDIR_NS := $(LIBRARIES_MAKEDIR_notification_services)/NS/src
LIBRARIES_INCDIR_NS := $(LIBRARIES_MAKEDIR_notification_services)/NS/include

LIBRARIES_OUTDIR_NSClient  := $(LIBRARIES_OUTDIR_notification_services)/NSClient
LIBRARIES_MAKEDIR_NSClient := $(LIBRARIES_MAKEDIR_notification_services)/NSClient
LIBRARIES_INCDIR_NSClient := $(LIBRARIES_MAKEDIR_notification_services)/NSClient/inc

#LIBRARIES_OUTDIR_NS  := $(LIBRARIES_OUTDIR_notification_services)/TMS
#LIBRARIES_MAKEDIR_NS := $(LIBRARIES_MAKEDIR_notification_services)/TMS/src
#LIBRARIES_INCDIR_NS := $(LIBRARIES_MAKEDIR_notification_services)/TMS/inc

LIBRARIES_MAKEDIR_rnc_server := $(LIBRARIES_OUTDIR_notification_services)/RNC/src/server
LIBRARIES_OUTDIR_rnc_server  := $(LIBRARIES_OUTDIR_notification_services)/RNC/src/server
LIBRARIES_INCDIR_rnc_server  := $(LIBRARIES_OUTDIR_notification_services)/RNC/src/server/gen

LIBRARIES_MAKEDIR_unittest := $(LIBRARIES_OUTDIR_notification_services)/test
LIBRARIES_OUTDIR_unittest := $(LIBRARIES_OUTDIR_notification_services)/test
LIBRARIES_INCDIR_unittest := $(LIBRARIES_OUTDIR_notification_services)/test/include

LIBRARIES_MAKEDIR_rnc_mqtt := $(LIBRARIES_MAKEDIR_notification_services)/mqtt
LIBRARIES_OUTDIR_rnc_mqtt := $(LIBRARIES_OUTDIR_notification_services)/mqtt
LIBRARIES_INCDIR_rnc_mqtt := $(LIBRARIES_MAKEDIR_notification_services)/mqtt

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)


COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ipc)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ipc_fw)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_process_config)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ipcutil)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_NS)
