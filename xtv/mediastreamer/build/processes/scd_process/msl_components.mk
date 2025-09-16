# Copyright (c) NDS Limited 2006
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
# The project level process makefile should include only components that are
# part of the middleware (below the DMS interface line) and all components above
# this should be part of the application level makefile.
#

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/ipc/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/diag/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/memman/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_control_and_diagnostics/sysinit/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemcommon/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemtime/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemlocator/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemstring/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemlang/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemobject/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemitc/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemutil/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemconfig/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/systemalarm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/comms_services/ncm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/comms_services/dhcp/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_resource_management/ssm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/comms_services/pppd/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/comms_services/modem/inc

COMPONENT_SOURCE_LIBRARIES+=SYSINIT_SERVER
COMPONENT_SOURCE_LIBRARIES+=SYSINIT_CLIENT
ifeq (FUSION_HOME_NETWORK_SUPPORTED,$(findstring FUSION_HOME_NETWORK_SUPPORTED,$(FUSION_PROFILE_DEFINES)))
COMPONENT_SOURCE_LIBRARIES+=SSM_CLIENT_UPNP
else
COMPONENT_SOURCE_LIBRARIES+=SSM_CLIENT
endif
COMPONENT_SOURCE_LIBRARIES+=SSM_COMMON
#COMPONENT_SOURCE_LIBRARIES+=SSM_SERVER
COMPONENT_SOURCE_LIBRARIES+=IPC_CLIENT
COMPONENT_SOURCE_LIBRARIES+=IPC_SERVER
COMPONENT_SOURCE_LIBRARIES+=systemconfig
COMPONENT_SOURCE_LIBRARIES+=systemtime
COMPONENT_SOURCE_LIBRARIES+=systemutil
COMPONENT_SOURCE_LIBRARIES+=systemitc
COMPONENT_SOURCE_LIBRARIES+=systemstring
COMPONENT_SOURCE_LIBRARIES+=systemobject
COMPONENT_SOURCE_LIBRARIES+=systemlocator
COMPONENT_SOURCE_LIBRARIES+=systemlang
COMPONENT_SOURCE_LIBRARIES+=systemalarm
COMPONENT_SOURCE_LIBRARIES+=diag_log
COMPONENT_SOURCE_LIBRARIES+=diag_svr
COMPONENT_SOURCE_LIBRARIES+=zlib
COMPONENT_SOURCE_LIBRARIES+=memman
COMPONENT_SOURCE_LIBRARIES+=pdm_cli
COMPONENT_SOURCE_LIBRARIES+=ncm_server
COMPONENT_SOURCE_LIBRARIES+=dhcp
COMPONENT_SOURCE_LIBRARIES+=ngi_helper_mock

# For platforms that don't provide a power helper
# compile and link with the SHIM
ifneq ($(NDS_PLATFORM),$(filter $(NDS_PLATFORM),UPCH_SAMVGW_INTELGRV_LNUX_01 SKIT_SAM990V_BCM7401_LNUX_01  SKIT_BSB890I_BCM7335_LNUX_01 FUSION_SAMVGW_INTELGRV_LNUX_01 SKIT_PACE865NS_BCM7335_LNUX_01))
    COMPONENT_SOURCE_LIBRARIES+=power_helper
endif

# This profile requires PPPD and MODEM components, but these do not build for STBS02 and are difficult to
# fix because they are delivered from 3rd party suppliers.  Because of this some STBS trickery is required
# to switch in the mock when we are building this profile for the STBS.

#MSL ifeq "$(findstring DMS_FORCE_PPPD_MOCK_FOR_STBS,$(PROJECT_DEFINES))" "DMS_FORCE_PPPD_MOCK_FOR_STBS"
#MSL     COMPONENT_SOURCE_LIBRARIES+=mock_pppd
#MSL else
#MSL     ifeq (CALLBACK_PSTN,$(findstring CALLBACK_PSTN,$(FUSION_PROFILE_DEFINES)))
#MSL         COMPONENT_SOURCE_LIBRARIES+=pppd_client
#MSL         COMPONENT_SOURCE_LIBRARIES+=pppd_server
#MSL     else
#MSL         COMPONENT_SOURCE_LIBRARIES+=mock_pppd
#MSL     endif
#MSL endif
#MSL 
#MSL 
#MSL ifeq "$(findstring DMS_FORCE_MODEM_MOCK_FOR_STBS,$(PROJECT_DEFINES))" "DMS_FORCE_MODEM_MOCK_FOR_STBS"
#MSL     COMPONENT_SOURCE_LIBRARIES+=comms_modem_mock_client
#MSL     COMPONENT_SOURCE_LIBRARIES+=comms_modem_mock_server
#MSL else
#MSL     ifeq (CALLBACK_PSTN,$(findstring CALLBACK_PSTN,$(FUSION_PROFILE_DEFINES)))
#MSL         COMPONENT_SOURCE_LIBRARIES+=comms_modem_client
#MSL         COMPONENT_SOURCE_LIBRARIES+=comms_modem_server
#MSL     else
#MSL         COMPONENT_SOURCE_LIBRARIES+=comms_modem_mock_client
#MSL         COMPONENT_SOURCE_LIBRARIES+=comms_modem_mock_server
#MSL     endif
#MSL endif
#MSL 
#MSL # WP1519 WORKAROUND
#MSL ifeq "$(findstring MSCQ845146_NGI_HELPER_MOCK_WORKAROUND,$(PROJECT_DEFINES))" "MSCQ845146_NGI_HELPER_MOCK_WORKAROUND"
#MSL     COMPONENT_SOURCE_LIBRARIES+=ngi_helper_mock
#MSL endif
