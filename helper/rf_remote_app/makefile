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
#  File Name    :  Makefile
#  Version      :
#  Type of file :  makefile
#  Description  :  Script to compile App Proc library component
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision: 1.1 $$Author: Anto Pradiph  $$Date: 2018/03/03 18:08:00 $
#
##############################################################################
#
#  Symbols defined in this script
#  --------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_NAME                       Name of the component library
#  COMPONENT_INCLUDE_PATHS              Include path for headers used by this component
#  COMPONENT_CC_DEFINES                 Compiler defines for this component
#  COMPONENT_OUTPUT_PATH                Path where the library will be stored
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_C_FILES                    List of ".c" files to be compiled
#  NDS_BUILD_ROOT                       Build root directory
#  NDS_PLATFORM                         Platform name
#  NDS_ROOT                             Root directory
#
##############################################################################

-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

COMPONENTS_DIR:= $(NDS_ROOT)/components
SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_rf_remote_app)
#SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_RF4CEAPP)
SOURCE_OFFSET:=./

include src.mk

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := rf_remote_app
#*********************************************************
# Compiler defines for this component
#*********************************************************
COMPONENT_CC_DEFINES:=

ifeq (used, $(strip $(FEATURE_PROCESS_PRIVILEGE)))
COMPONENT_CC_DEFINES+= FEATURE_PROCESS_PRIVILEGE
endif

ifeq ($(NDS_BUILD_TYPE), debug)
ENABLE_QS_LOGS:=used
#ENABLE_OTA_LOGS:=used
#ENABLE_RF4CEPACKET_LOGS:=used
#ENABLE_UAPI_COMMUNICATION_LOGS:=used
endif

ifeq ($(FEATURE_REMOTE_QUICKSET), used)
COMPONENT_CC_DEFINES+=ENABLE_QUICKSET
endif

ifeq ($(ENABLE_QS_LOGS), used)
COMPONENT_CC_DEFINES+=ENABLE_QS_DEBUG
COMPONENT_CC_DEFINES+=ENABLE_RAPI_DATA_DEBUG

#To dump the edid information
#COMPONENT_CC_DEFINES+=ENABLE_DEBUG_DUMP_EDID_FILE
#COMPONENT_CC_DEFINES+=ENABLE_DEBUG_DUMP_EDID_BUFFER

#To enable UEI internal logs
#COMPONENT_CC_DEFINES+=ENABLE_UEI_INTERNAL_LOG
endif

ifeq ($(ENABLE_RF4CEPACKET_LOGS), used)
COMPONENT_CC_DEFINES+=ENABLE_RF4CE_PACKET_LOG
endif

ifeq ($(ENABLE_OTA_LOGS), used)
COMPONENT_CC_DEFINES+=RF4CEAPP_PROCESS_DEBUG
endif

ifeq ($(ENABLE_UAPI_COMMUNICATION_LOGS), used)
COMPONENT_CC_DEFINES+=ENABLE_UAPI_COMMUNICATION_LOGS
endif

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ipc)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ipc_fw)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_systemcommon)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mw_process)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_rf_remote_app)/swupgrade
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_rf_remote_app)/mwprocessinterface
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_rf_remote_app)/common
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_rf_remote_app)/UAPI
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_rf_remote_app)/UAPI/wrapper
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_rf4ceapp_process)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_rf4ceapp_process)/UAPI
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/msp/msp_core/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/common_utils/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/cmcf_evolution/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/Processes/config
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/DBUS_INC/$(NDS_PLATFORM)/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)/../rf4ce_adaptor/include
ifeq ($(FEATURE_SHIM_2_0), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_HDI_CDI_SHIM_2_0)
endif
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ciscosafec/include

ifeq ($(FEATURE_REMOTE_QUICKSET), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_rf_remote_app)/quickset/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_rf_remote_app)/quickset/src
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_rf_remote_app)/quickset/uei/inc
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################

