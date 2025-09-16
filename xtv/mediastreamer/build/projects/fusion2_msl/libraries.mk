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

LIBRARIES_DIR_mediastreamer:= media_services/msm/src/mediastreamer/src

LIBRARIES_DIR_darwin_guide_src := darwin_platform_components/darwin_guide/src
LIBRARIES_DIR_darwin_player_src := darwin_platform_components/darwin_player/src
LIBRARIES_DIR_darwin_planner_src := darwin_platform_components/darwin_planner/src
LIBRARIES_DIR_darwin_prefs_srv := darwin_platform_components/darwin_prefs/src/server
LIBRARIES_DIR_darwin_prefs_cli := darwin_platform_components/darwin_prefs/src/client
LIBRARIES_DIR_pca_MW:=../integration/pca/src/pca_MW
LIBRARIES_DIR_pca_CA:=../integration/pca/src/pca_CA
LIBRARIES_DIR_pca_APP:=../integration/pca/src/pca_APP
LIBRARIES_DIR_OFS := darwin_platform_components/darwin_ofs/src
LIBRARIES_DIR_cpu_mon := cpu_mon/src
LIBRARIES_DIR_dunash := tests/dunash
LIBRARIES_DIR_dunash_target_lib := tests/dunash/generator/target_lib


# Need to include these libraries (cunit) to support Media Streamer testing environment.
LIBRARIES_DIR_ms_test_fusion:= media_services/msm/src/mediastreamer/tests/cunit/portings

LIBRARIES_DIR_ms_cunit	:= media_services/msm/src/mediastreamer/tests/cunit

# Darwin System platform components
LIBRARIES_DIR_spm_server := darwin_system_platform_components/darwin_spm/src/server

LIBRARIES_DIR_spm_client := darwin_system_platform_components/darwin_spm/src/client

LIBRARIES_DIR_pvr_tests:=../integration/dms/tests/pvr_tests

LIBRARIES_DIR_building_blocks:=../integration/dms/building_blocks

LIBRARIES_DIR_rtsp_api := misc_libraries/rtsp/src/rtsp

#SFM
LIBRARIES_DIR_sfm := information_services/sfm/src/

#for IT6
LIBRARIES_DIR_diag_src := system_libraries/diag/src

# IPC
LIBRARIES_DIR_IPC_CLIENT := system_libraries/ipc/src/client
LIBRARIES_DIR_IPC_SERVER := system_libraries/ipc/src/server

#PCAT stub
LIBRARIES_DIR_pcat_stub := ../integration/msh/src/mock/pcat

LIBRARIES_DIR_msm_acq	:= media_services/msm/src/shared/acq/src

LIBRARIES_DIR_ms_msm_mock := media_services/msm/mock/src

# USM
LIBRARIES_DIR_usm_sl_notify := ../integration/usm/src/notify

LIBRARIES_DIR_usm_sl_time := ../integration/usm/src/time

LIBRARIES_DIR_usm_sl_os_posix := ../integration/usm/src/os

LIBRARIES_DIR_usm_sl_storage := ../integration/usm/src/storage

LIBRARIES_DIR_cms_toolbox :=  ../integration/cms/services/cms_toolbox/src

LIBRARIES_DIR_cptc_engine :=  ../integration/dms/testcode/cptcengine/src

LIBRARIES_DIR_test_engine :=  ../integration/dms/testcode/testengine/src


LIBRARIES_DIR_tools_cunit := tests/CUnit-2.0-2
LIBRARIES_DIR_tools_expat := tests/expat-2.0.0
LIBRARIES_DIR_tools_scew := tests/scew-0.4.0


# To use the target component, you must define the $(HFL_F2_BUILD_TARGET) variable. This component is only used to build
# the reference clients. It is provided as a suggested way for users of the HFL to support multiple F2 build targets.

LIBRARIES_DIR_Target := hfl/common_harmonizer_framework/F2BuildTargets/$(HFL_F2_BUILD_TARGET)


# HFL Output Service Components

LIBRARIES_DIR_HFL_DebugToFile := HFL/COMMON_HARMONIZER_FRAMEWORK/OutputServices/DebugToFile

LIBRARIES_DIR_HFL_SummaryReportsToFile := HFL/COMMON_HARMONIZER_FRAMEWORK/OutputServices/SummaryReportsToFile

# XDRPC - Should be moved to better location (maybe ECL)
LIBRARIES_DIR_XDRPC := XDRPC

LIBRARIES_DIR_XdrpcTcpServer := XDRPC/tcpServer

# SQLIte -
LIBRARIES_DIR_SQLite := SQLite


# MSL
LIBRARIES_DIR_msl_srv := ../integration/msl/services/msl

# MSL Python
LIBRARIES_DIR_msl_python := ../integration/python/src

LIBRARIES_DIR_msl_interactive := ../integration/msl/services/interactive

LIBRARIES_DIR_mock_sim := ../integration/msl/src/mock/sim

LIBRARIES_DIR_mock_atm := ../integration/msl/src/mock/atm

LIBRARIES_DIR_mock_fdm := ../integration/msl/src/mock/fdm

LIBRARIES_DIR_mock_sdm := ../integration/msl/src/mock/sdm

LIBRARIES_DIR_mock_sim_fecm := ../integration/msl/src/mock/sim/sim_fecm

LIBRARIES_DIR_mock_http := ../integration/msl/src/mock/http

LIBRARIES_DIR_mock_scm := ../integration/msl/src/mock/scm

LIBRARIES_DIR_mock_ncm := ../integration/msl/src/mock/ncm

LIBRARIES_DIR_ms_asm_mock := media_services/asm/src

LIBRARIES_DIR_qos := ../integration/qos/src

LIBRARIES_DIR_dms_stubs:= ../integration/dms_stubs/src

# because new location of VGV and carange

LIBRARIES_DIR_nagra_ca_kernel:=security_services/nagra_ca_kernel/src
LIBRARIES_DIR_nck_common:=security_services/nagra_ca_kernel/src/common
LIBRARIES_DIR_nck:=security_services/nagra_ca_kernel/src/nck
LIBRARIES_DIR_ngc:=security_services/nagra_ca_kernel/src/ngc

LIBRARIES_DIR_upc_dal:=cas_nagra/upc_dal/src

LIBRARIES_DIR_mock_engine := ../integration/dms/testcode/mockengine

#new location of the CARANGE
LIBRARIES_DIR_carange:=media_services/msm/src/carange/src

LIBRARIES_DIR_xosglue:=media_services/msm/src/shared/xosglue/src

LIBRARIES_DIR_systemutil_handle := system_libraries/systemutil/src/handle
