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

###############################################################
###############################################################
#### DARWIN MIDDLEWARE SERVICES
###############################################################
###############################################################

###############################################################
# Darwin Platform Components
###############################################################
# DARWIN_ATG
override LIBRARIES_DIR_darwin_atg := darwin_platform_components/darwin_atg/src
override LIBRARIES_DIR_darwin_atg_mock := darwin_platform_components/darwin_atg/mock
# DARWIN_FAS
override LIBRARIES_DIR_darwin_fas := darwin_platform_components/darwin_fas/src
# DARWIN_GUIDE
override LIBRARIES_DIR_darwin_guide_src := darwin_platform_components/darwin_guide/src
override LIBRARIES_DIR_darwin_guide_mock := darwin_platform_components/darwin_guide/mock
# DARWIN_NFHTMLPROXY
override LIBRARIES_DIR_htmlproxy:=darwin_platform_components/darwin_nfhtmlproxy/src
override LIBRARIES_DIR_html_netfront:=darwin_platform_components/darwin_nfhtmlproxy/src/netfront
# DARWIN_NXHTMLPROXY
override LIBRARIES_DIR_nx_htmlproxy:=darwin_platform_components/darwin_nx_htmlproxy/src
# DARWIN_BSFLASHPROXY
override LIBRARIES_DIR_flash_proxy:=darwin_platform_components/darwin_bsflashproxy/src/flash_proxy
override LIBRARIES_DIR_bs_dvbhost:=darwin_platform_components/darwin_bsflashproxy/src/dvbhost
override LIBRARIES_DIR_bs_scripting:=darwin_platform_components/darwin_bsflashproxy/src/flash_proxy/scripting
override LIBRARIES_DIR_bs_bindings:=darwin_platform_components/darwin_bsflashproxy/src/bindings
override LIBRARIES_DIR_bs_libm:=darwin_platform_components/darwin_bsflashproxy/src/bs_libm
override LIBRARIES_DIR_flash_proxy_biglib:=darwin_platform_components/darwin_bsflashproxy/src/flash_proxy_biglib
# DARWIN_TXTPROXY
override LIBRARIES_DIR_darwin_txtproxy:=darwin_platform_components/darwin_txtproxy/src
# DARWIN_OFS
override LIBRARIES_DIR_OFS := darwin_platform_components/darwin_ofs/src
override LIBRARIES_DIR_darwin_ofs_mock := darwin_platform_components/darwin_ofs/mock
# DARWIN_PLANNER
override LIBRARIES_DIR_darwin_planner_src := darwin_platform_components/darwin_planner/src
override LIBRARIES_DIR_darwin_planner_mock := darwin_platform_components/darwin_planner/mock
# DARWIN_PLAYER
override LIBRARIES_DIR_darwin_player_src := darwin_platform_components/darwin_player/src
override LIBRARIES_DIR_darwin_player_mock := darwin_platform_components/darwin_player/mock
# DARWIN_PREFS
override LIBRARIES_DIR_darwin_prefs_srv := darwin_platform_components/darwin_prefs/src/server
override LIBRARIES_DIR_darwin_prefs_cli := darwin_platform_components/darwin_prefs/src/client
override LIBRARIES_DIR_darwin_prefs_mock := darwin_platform_components/darwin_prefs/mock
# DARWIN_SEARCH
override LIBRARIES_DIR_darwin_search := darwin_platform_components/darwin_search/src
# DARWIN_VOD
override LIBRARIES_DIR_vodclient := darwin_platform_components/darwin_vod/src

###############################################################
# Darwin System platform components
###############################################################
# DARWIN_DLM
override LIBRARIES_DIR_darwin_dlm_client := darwin_system_platform_components/darwin_dlm/src/dlm_client
override LIBRARIES_DIR_darwin_dlm_server := darwin_system_platform_components/darwin_dlm/src/dlm_server
##override LIBRARIES_DIR_darwin_dlm := darwin_system_platform_components/darwin_dlm/src
override LIBRARIES_DIR_darwin_dlm_mock := darwin_system_platform_components/darwin_dlm/mock
# DARWIN_REMBOOK
override LIBRARIES_DIR_darwin_rembook := darwin_system_platform_components/darwin_rembook/src
# DARWIN_SBM
override LIBRARIES_DIR_darwin_sbm_client := darwin_system_platform_components/darwin_sbm/src/client
override LIBRARIES_DIR_darwin_sbm_server := darwin_system_platform_components/darwin_sbm/src/server
override LIBRARIES_DIR_darwin_sbm_mock := darwin_system_platform_components/darwin_sbm/mock
# DARWIN_SCM
override LIBRARIES_DIR_darwin_scm_server:=darwin_system_platform_components/darwin_scm/src/server
override LIBRARIES_DIR_darwin_scm_client:=darwin_system_platform_components/darwin_scm/src/client
override LIBRARIES_DIR_darwin_scm_mscp:=darwin_system_platform_components/darwin_scm/src/mscp
# DARWIN_SDPC
override LIBRARIES_DIR_darwin_sdpc:=darwin_system_platform_components/darwin_sdpc/src
override LIBRARIES_DIR_sdpclib_client:=darwin_system_platform_components/darwin_sdpc/src/sdpclib/src/client
override LIBRARIES_DIR_sdpclib_common=darwin_system_platform_components/darwin_sdpc/src/sdpclib/src/common
# DARWIN_SPM
override LIBRARIES_DIR_spm_server := darwin_system_platform_components/darwin_spm/src/server
override LIBRARIES_DIR_spm_client := darwin_system_platform_components/darwin_spm/src/client
override LIBRARIES_DIR_darwin_spm_mock := darwin_system_platform_components/darwin_spm/mock
# DARWIN_SRM
override LIBRARIES_DIR_darwin_srm := darwin_system_platform_components/darwin_srm/src
# DARWIN_UAM
override LIBRARIES_DIR_darwin_uam := darwin_system_platform_components/darwin_uam/src
override LIBRARIES_DIR_darwin_uam_client :=darwin_system_platform_components/darwin_uam/src/client/src
override LIBRARIES_DIR_darwin_uam_server :=darwin_system_platform_components/darwin_uam/src/server/src
override LIBRARIES_DIR_sp_uam_mock := darwin_system_platform_components/darwin_uam/mock
override LIBRARIES_DIR_egen := xtv_hl/egen
# RNC
override LIBRARIES_DIR_rnc_server := darwin_system_platform_components/rnc/src/server
override LIBRARIES_DIR_rnc_client := darwin_system_platform_components/rnc/src/client
# PANORAMA
#override LIBRARIES_DIR_panorama_lib := darwin_system_platform_components/panorama_agent/panorama_lib/src
#override LIBRARIES_DIR_panorama_mwf := darwin_system_platform_components/panorama_agent/panorama_mwf/src
#override LIBRARIES_DIR_panorama_agent := darwin_system_platform_components/panorama_agent/src
override LIBRARIES_DIR_panorama_agent_server := darwin_system_platform_components/panorama_agent/src/server
override LIBRARIES_DIR_panorama_agent_client := darwin_system_platform_components/panorama_agent/src/client

###############################################################
# Java Adaptors
###############################################################
override LIBRARIES_DIR_darwin_prefs_native := darwin_platform_adaptors/src/darwin_prefs_java
override LIBRARIES_DIR_darwin_player_native := darwin_platform_adaptors/src/darwin_player_java
override LIBRARIES_DIR_darwin_planner_native := darwin_platform_adaptors/src/darwin_planner_java
override LIBRARIES_DIR_darwin_guide_native := darwin_platform_adaptors/src/darwin_guide_java
override LIBRARIES_DIR_darwin_systemconfig_native := darwin_platform_adaptors/src/darwin_systemconfig_java
override LIBRARIES_DIR_darwin_systemlang_native := darwin_platform_adaptors/src/darwin_systemlang_java
override LIBRARIES_DIR_darwin_systemlocator_native := darwin_platform_adaptors/src/darwin_systemlocator_java
override LIBRARIES_DIR_darwin_systemstring_native := darwin_platform_adaptors/src/darwin_systemstring_java
override LIBRARIES_DIR_darwin_systemtime_native := darwin_platform_adaptors/src/darwin_systemtime_java
override LIBRARIES_DIR_darwin_diag_native := darwin_platform_adaptors/src/darwin_diag_java
override LIBRARIES_DIR_darwin_systemcommon_native := darwin_platform_adaptors/src/darwin_systemcommon_java
override LIBRARIES_DIR_darwin_vgc_native := darwin_platform_adaptors/src/darwin_vgc_java
override LIBRARIES_DIR_darwin_ofs_native := darwin_platform_adaptors/src/darwin_ofs_java
override LIBRARIES_DIR_darwin_spm_native := darwin_platform_adaptors/src/darwin_spm_java
override LIBRARIES_DIR_darwin_atg_native := darwin_platform_adaptors/src/darwin_atg_java
override LIBRARIES_DIR_darwin_dlm_native := darwin_platform_adaptors/src/darwin_dlm_java

###############################################################
###############################################################
#### COMMON MIDDLEWARE SERVICES
###############################################################
###############################################################

###############################################################
# Comms Services
###############################################################
# DHCP
##override LIBRARIES_DIR_dhcp_ipc_server := comms_services/dhcp/src/server
override LIBRARIES_DIR_dhcp := comms_services/dhcp/src
# MODEM

override LIBRARIES_DIR_comms_modem_client := comms_services/modem/src/client
override LIBRARIES_DIR_comms_modem_server := comms_services/modem/src/server
override LIBRARIES_DIR_comms_modem_mock_client := comms_services/modem/mock/client
# NCM
override LIBRARIES_DIR_ncm_server := comms_services/ncm/src/server
override LIBRARIES_DIR_ncm_client := comms_services/ncm/src/client
# PPPD
override LIBRARIES_DIR_pppd_client := comms_services/pppd/src/client
override LIBRARIES_DIR_pppd_server := comms_services/pppd/src/server
override LIBRARIES_DIR_mock_pppd_client := comms_services/pppd/mock/client
override LIBRARIES_DIR_mock_pppd_server := comms_services/pppd/mock
override LIBRARIES_DIR_mock_pppd := comms_services/pppd/mock
override LIBRARIES_DIR_comms_modem_mock_server := comms_services/modem/mock/server
# WLM
override LIBRARIES_DIR_wlm_client := comms_services/wlm/src/client
override LIBRARIES_DIR_wlm_common := comms_services/wlm/src/common
override LIBRARIES_DIR_wlm_server := comms_services/wlm/src/server
#SPC
override LIBRARIES_DIR_spc_client := comms_services/spc/src/client
override LIBRARIES_DIR_spc_common := comms_services/spc/src/common
override LIBRARIES_DIR_spc_server := comms_services/spc/src/server
override LIBRARIES_DIR_spc_library := comms_services/spc/src/spc_library
###############################################################
# Information Services
###############################################################
#ATM
override LIBRARIES_DIR_atm := information_services/atm/src
# DBENGINE
override LIBRARIES_DIR_dbengine := information_services/dbengine/src/Interface
override LIBRARIES_DIR_dbengine_mock := information_services/dbengine/mock/src
# FDM
override LIBRARIES_DIR_fdm_fs := information_services/fdm/src/fdm_fs/src
override LIBRARIES_DIR_fdm_svr := information_services/fdm/src/fdm_svr/src
override LIBRARIES_DIR_is_fdm_mock := information_services/fdm/mock
# PCAT
override LIBRARIES_DIR_pcat_client := information_services/pcat/src/client
override LIBRARIES_DIR_pcat_server := information_services/pcat/src/server
override LIBRARIES_DIR_pcat_common := information_services/pcat/src/common
override LIBRARIES_DIR_pcat_mock := information_services/pcat/mock
#PSCHED
override LIBRARIES_DIR_psched := information_services/psched/src
#SDM
override LIBRARIES_DIR_is_sdm := information_services/sdm/src
override LIBRARIES_DIR_is_sdm_mock := information_services/sdm/mock
#SFM
override LIBRARIES_DIR_sfm := information_services/sfm/src
override LIBRARIES_DIR_sfm_mock := information_services/sfm/mock/src
# SIM CO
override LIBRARIES_DIR_sim_co_client_src := information_services/sim_co/src/client
override LIBRARIES_DIR_sim_co_server_src := information_services/sim_co/src/server
override LIBRARIES_DIR_isb_sim_co_mock := information_services/sim_co/mock
# SIM SQL
override LIBRARIES_DIR_sim_ipc_comms := information_services/sim/src/utils/ipc_comms
override LIBRARIES_DIR_sim_client_fecm := information_services/sim/src/client/fecm
override LIBRARIES_DIR_sim_client_si := information_services/sim/src/client/si
override LIBRARIES_DIR_sim_rrp_src := information_services/sim/src/utils/rrp
override LIBRARIES_DIR_sim_toolbox_src := information_services/sim/src/utils/toolbox
override LIBRARIES_DIR_isb_sim_mock := information_services/sim/mock

###############################################################
# Media Services
###############################################################
#ASM
override LIBRARIES_DIR_asm := media_services/asm/src
# BEM
override LIBRARIES_DIR_ms_bem_server_src := media_services/bem/src/server
override LIBRARIES_DIR_ms_bem_client_src := media_services/bem/src/client
override LIBRARIES_DIR_ms_bem_mock:=media_services/bem/mock
# CAMM
override LIBRARIES_DIR_camm := media_services/camm/src
override LIBRARIES_DIR_camm_util:=media_services/camm/src/core/mci/common/src
override LIBRARIES_DIR_camm_ipc_server:=media_services/camm/src/core/mci/ipc/server/src
override LIBRARIES_DIR_camm_ipc_client:=media_services/camm/src/core/mci/ipc/client/src
override LIBRARIES_DIR_camm_rpc_client:=media_services/camm/src/rpc/client/src
override LIBRARIES_DIR_camm_rpc_server:=media_services/camm/src/rpc/server/src
override LIBRARIES_DIR_ms_camm_mock:=media_services/camm/mock
# CAPPROC
override LIBRARIES_DIR_ms_capproc_client_src:=media_services/capproc/src/client
override LIBRARIES_DIR_ms_capproc_server_src:=media_services/capproc/src/server
override LIBRARIES_DIR_ms_capproc_mock:=media_services/capproc/mock
# CTM
override LIBRARIES_DIR_ctm_client := media_services/ctm/src/client
override LIBRARIES_DIR_ctm_server := media_services/ctm/src/server
# FEM
override LIBRARIES_DIR_ms_fem_src := media_services/fem/src
override LIBRARIES_DIR_ms_fem_mock:=media_services/fem/mock
# MCM
override LIBRARIES_DIR_ms_mcm_src := media_services/mcm/src
override LIBRARIES_DIR_ms_mcm_mock:=media_services/mcm/mock
# MDM
override LIBRARIES_DIR_ms_mdm_src := media_services/mdm/src
override LIBRARIES_DIR_ms_mdm_mock:=media_services/mdm/mock
# MPM
override LIBRARIES_DIR_ms_mpm_src := media_services/mpm/src
override LIBRARIES_DIR_ms_mpm_client_src := media_services/mpm/src/client
override LIBRARIES_DIR_ms_mpm_mock:=media_services/mpm/mock
# MSM
override LIBRARIES_DIR_msm := media_services/msm/src
override LIBRARIES_DIR_carange := media_services/msm/src/carange/src
##override LIBRARIES_DIR_xi64 := media_services/msm/src/shared/xi64/src
##override LIBRARIES_DIR_xosglue := media_services/msm/src/shared/xosglue/src
##override LIBRARIES_DIR_xdebug := media_services/msm/src/mediastreamer/utilities/xdebug
override LIBRARIES_DIR_ms_msm_mock:=media_services/msm/mock/src
override LIBRARIES_DIR_msm_mock_mfs_only:=media_services/msm/mock/mfs_only
# PDM
override LIBRARIES_DIR_sr_pdm_mock := system_resource_management/pdm/mock
# VRM
override LIBRARIES_DIR_vrm_server := media_services/vrm/src/server
override LIBRARIES_DIR_vrm_client := media_services/vrm/src/client
override LIBRARIES_DIR_vrm_client_rpc := media_services/vrm/src/client/rpc
override LIBRARIES_DIR_vrm_common := media_services/vrm/src/common
override LIBRARIES_DIR_vrm_mock:=media_services/vrm/mock

###############################################################
# Misc Libraries
###############################################################
# HTTP
override LIBRARIES_DIR_http := misc_libraries/http/src
# HTTPSERVER
override LIBRARIES_DIR_httpserver := misc_libraries/httpserver/src
# SSL
override LIBRARIES_DIR_ssl := misc_libraries/ssl/src
# UPNP
override LIBRARIES_DIR_upnp := misc_libraries/upnp/src
override LIBRARIES_DIR_upnp_mock := misc_libraries/upnp/mock/upnp/src
# Serial (spc)
#override LIBRARIES_DIR_spc_library := misc_libraries/serial/src/spc_library
# OIGC
override LIBRARIES_DIR_oigc := misc_libraries/oigc/src
# ZLIB
override LIBRARIES_DIR_zlib := misc_libraries/zlib/src
# Freetype2
override LIBRARIES_DIR_freetype2 := misc_libraries/freetype2/src
# MHC
override LIBRARIES_DIR_mhc := misc_libraries/mhc
# BINXML
override LIBRARIES_DIR_binxml := misc_libraries/binxml/src
# EXPAT
override LIBRARIES_DIR_expat := misc_libraries/expat/src
# CMDC
override LIBRARIES_DIR_cmdc := misc_libraries/cmdc/src
# AVCU
override LIBRARIES_DIR_avcu := misc_libraries/avcu/src
# ABR
override LIBRARIES_DIR_abr := misc_libraries/abr/src
# XBMC HELPER
override LIBRARIES_DIR_xbmc_helper := misc_libraries/xbmc_helper/src
# libJPEG
override LIBRARIES_DIR_libJPEG := misc_libraries/libJPEG/src
###############################################################
# Platform Management
###############################################################
# AEM
override LIBRARIES_DIR_aem := platform_management/aem/src
override LIBRARIES_DIR_pm_aem_mock := platform_management/aem/mock
# WIN
override LIBRARIES_DIR_win := presentation_services/win/src
override LIBRARIES_DIR_win_sys := presentation_services/win/src/sys

###############################################################
# Presentation Services
###############################################################
# CAPPRES
override LIBRARIES_DIR_cappres := presentation_services/cappres/src
# GFX
override LIBRARIES_DIR_gfx := presentation_services/gfx/src
# libPNG
override LIBRARIES_DIR_libPNG := misc_libraries/libPNG/src
# SCN
override LIBRARIES_DIR_scn := presentation_services/scn/src

###############################################################
# System Control & Diagnostics
###############################################################
#SYSINIT
override LIBRARIES_DIR_SYSINIT_CLIENT := system_control_and_diagnostics/sysinit/src/client
override LIBRARIES_DIR_SYSINIT_SERVER := system_control_and_diagnostics/sysinit/src/server
override LIBRARIES_DIR_SYSINIT_MW_COMMON := system_control_and_diagnostics/sysinit/src/mw_common
override LIBRARIES_DIR_MW_STARTER := system_control_and_diagnostics/sysinit/src/mw_starter

###############################################################
# System Libraries
###############################################################
# DIAG
##override LIBRARIES_DIR_diag_cli := system_libraries/diag/src/cli/src
##override LIBRARIES_DIR_diagctl_cmn := system_libraries/diag/src/common
##override LIBRARIES_DIR_diag_config := system_libraries/diag/src/config/src
#override LIBRARIES_DIR_diagctl_hlp_fundamentals := system_libraries/diag/src/helpers/src/fundamentals
#override LIBRARIES_DIR_diagctl_hlp_debug := system_libraries/diag/src/helpers/src/debug
#override LIBRARIES_DIR_diagctl_hlp_libc := system_libraries/diag/src/helpers/src/libc
override LIBRARIES_DIR_diag_log := system_libraries/diag/src/log/src
override LIBRARIES_DIR_diag_svr := system_libraries/diag/src/server/src
# IPC
override LIBRARIES_DIR_IPC_CLIENT := system_libraries/ipc/src/client
override LIBRARIES_DIR_IPC_SERVER := system_libraries/ipc/src/server
# MEMMAN
override LIBRARIES_DIR_memman := system_libraries/memman/src
# SYSTEMCOMMON
override LIBRARIES_DIR_systemcommon := system_libraries/systemcommon/src
# SYSTEMCONFIG
override LIBRARIES_DIR_systemconfig := system_libraries/systemconfig/src
override LIBRARIES_DIR_sys_systemconfig_mock := system_libraries/systemconfig/mock
# SYSTEMLANG
override LIBRARIES_DIR_systemlang := system_libraries/systemlang/src
# SYSTEMLOCATOR
override LIBRARIES_DIR_systemlocator := system_libraries/systemlocator/src
override LIBRARIES_DIR_systemlocator_mock := system_libraries/systemlocator/mock/src
# SYSTEMTIME
override LIBRARIES_DIR_systemtime := system_libraries/systemtime/src
# SYSTEMSTRING
override LIBRARIES_DIR_systemstring := system_libraries/systemstring/src
# SYSTEMOBJECT
override LIBRARIES_DIR_systemobject := system_libraries/systemobject/src
# SYSTEMALARM
override LIBRARIES_DIR_systemalarm := system_libraries/systemalarm/src
# SYSTEMITC
override LIBRARIES_DIR_systemitc := system_libraries/systemitc/src
# SYSTEMUTIL
override LIBRARIES_DIR_systemutil := system_libraries/systemutil/src

###############################################################
# System Resource Management
###############################################################
# PDM
override LIBRARIES_DIR_pdm_cli := system_resource_management/pdm/src/client
override LIBRARIES_DIR_pdm_srv := system_resource_management/pdm/src/server
override LIBRARIES_DIR_pdm_mw := system_resource_management/pdm/src/server/mw
override LIBRARIES_DIR_pdm_fs := system_resource_management/pdm/src/server/fs

# RMF
override LIBRARIES_DIR_rmf_server := system_resource_management/rmf/src/framework/server
override LIBRARIES_DIR_rmf_client := system_resource_management/rmf/src/framework/client
override LIBRARIES_DIR_rmfplugin := system_resource_management/rmf/src/plugins
override LIBRARIES_DIR_srm_rmf_mock := system_resource_management/rmf/mock

# SSM
override LIBRARIES_DIR_SSM_SERVER := system_resource_management/ssm/src/ssm_server
override LIBRARIES_DIR_SSM_CLIENT := system_resource_management/ssm/src/ssm_client
override LIBRARIES_DIR_SSM_CLIENT_UPNP := system_resource_management/ssm/src/ssm_client/ssm_client_upnp
override LIBRARIES_DIR_SSM_COMMON := system_resource_management/ssm/src/ssm_common
override LIBRARIES_DIR_SSM_UPNP_CMC := system_resource_management/ssm/src/ssm_server/ssm_upnp

###############################################################
# Security Services
###############################################################
# NAGRA_CA_KERNEL
override LIBRARIES_DIR_nck := security_services/nagra_ca_kernel/src/nck
override LIBRARIES_DIR_ngc := security_services/nagra_ca_kernel/src/ngc
override LIBRARIES_DIR_s_nagra_ca_kernel_mock := security_services/nagra_ca_kernel/mock
# CONAX_CA_KERNEL
override LIBRARIES_DIR_conax_ca_kernel := security_services/conax_ca_kernel/src/kernel
override LIBRARIES_DIR_conax_ca_client := security_services/conax_ca_kernel/src/client/
override LIBRARIES_DIR_conax_ca_kernel_mock := security_services/conax_ca_kernel/src/kernel/mock

###############################################################
# Test Tools
###############################################################
override LIBRARIES_DIR_tools_cunit := tests/CUnit-2.0-2
override LIBRARIES_DIR_tools_scew := tests/scew-0.4.0
override LIBRARIES_DIR_filldisk := ../tools/nds/filldisk

###############################################################
# Helper libraries are always prebuilt and delivered within the
# FusionOs platform.
# If necessary, they can be rebuilt => Paths need to be defined
###############################################################
# NETWORK_HELPER
override LIBRARIES_DIR_network_helper_api:=../projects/fusion2/helper_libraries/network_helper/src
# STORAGE_HELPER
override LIBRARIES_DIR_storage_helper_api:=../projects/fusion2/helper_libraries/storage_helper/src/storage_helper/src
# LNUX_DBG_HELPER
override LIBRARIES_DIR_lnux_dbg_helper:=../projects/fusion2/helper_libraries/lnux_dbg_helper/src
# USB_HELPER
override LIBRARIES_DIR_usb_helper:=../projects/fusion2/helper_libraries/usb_helper/src
override LIBRARIES_DIR_usb:=../projects/fusion2/helper_libraries/usb_helper/src/libusb
# HOTPLUG_HELPER
override LIBRARIES_DIR_hotplug_helper:=../projects/fusion2/helper_libraries/hotplug_helper/src
# NGI_HELPER
override LIBRARIES_DIR_ngi_helper:=../projects/fusion2/helper_libraries/ngi_helper/src
override LIBRARIES_DIR_ngi_helper_mock:=../projects/fusion2/helper_libraries/ngi_helper/mock
# POWER_HELPER
override LIBRARIES_DIR_power_helper:=../projects/fusion2/helper_libraries/power_helper/src
# SERIAL_HELPER
override LIBRARIES_DIR_serial_helper:=../projects/fusion2/helper_libraries/serial_helper/src
# WIFI_HELPER
override LIBRARIES_DIR_wifi_helper:=../projects/fusion2/helper_libraries/wifi_helper/src
#PERF_MEASUREMENT
override LIBRARIES_DIR_NDS_profiling:=../tools/cots/nds/perf_measure/src
#IPTUNNEL_HELPER
override LIBRARIES_DIR_iptunnel_helper_api:=../projects/fusion2/helper_libraries/iptunnel_helper/src
#UTILITIES_HELPER
override LIBRARIES_DIR_utilities_helper_osi_api:=../projects/fusion2/helper_libraries/utilities_helper/src
###############################################################
###############################################################
###############################################################
###############################################################
###############################################################
# Section to be removed when all sublibraries are correctly managed in component makefiles
override LIBRARIES_DIR_darwin_srm_main := darwin_system_platform_components/darwin_srm/src/main/src
override LIBRARIES_DIR_darwin_srm_job := darwin_system_platform_components/darwin_srm/src/job/src
override LIBRARIES_DIR_darwin_srm_utils := darwin_system_platform_components/darwin_srm/src/utils
override LIBRARIES_DIR_darwin_srm_history := darwin_system_platform_components/darwin_srm/src/history/src
override LIBRARIES_DIR_darwin_srm_purchase := darwin_system_platform_components/darwin_srm/src/purchase/src
override LIBRARIES_DIR_darwin_srm_ei := darwin_system_platform_components/darwin_srm/src/ei/src
override LIBRARIES_DIR_darwin_srm_expiry := darwin_system_platform_components/darwin_srm/src/expiry/src

override LIBRARIES_DIR_darwin_uam_dcm_stubs := darwin_system_platform_components/darwin_uam/src/stubs
override LIBRARIES_DIR_darwin_uam_main := darwin_system_platform_components/darwin_uam/src/main/src
override LIBRARIES_DIR_darwin_uam_utils := darwin_system_platform_components/darwin_uam/src/utils/src
override LIBRARIES_DIR_darwin_uam_dcm :=darwin_system_platform_components/darwin_uam/src/dcm/src
override LIBRARIES_DIR_darwin_uam_event_processor :=darwin_system_platform_components/darwin_uam/src/event_processor/src
override LIBRARIES_DIR_darwin_uam_interface_mgr :=darwin_system_platform_components/darwin_uam/src/interface_mgr/src
override LIBRARIES_DIR_darwin_uam_config :=darwin_system_platform_components/darwin_uam/src/config/src

override LIBRARIES_DIR_vrm_server_engine := media_services/vrm/src/server/engine
override LIBRARIES_DIR_vrm_server_manager := media_services/vrm/src/server/manager
override LIBRARIES_DIR_vrm_server_panel := media_services/vrm/src/server/panel
override LIBRARIES_DIR_vrm_server_rpc := media_services/vrm/src/server/rpc
override LIBRARIES_DIR_vrm_common_misc := media_services/vrm/src/common/misc
override LIBRARIES_DIR_vrm_common_rpc := media_services/vrm/src/common/rpc
override LIBRARIES_DIR_vrm_common_interface := media_services/vrm/src/common/interface
override LIBRARIES_DIR_vrm_common_pbag := media_services/vrm/src/common/pbag
override LIBRARIES_DIR_vrm_common_dbag := media_services/vrm/src/common/dbag

##########################################################
### HTMLPROXY
override LIBRARIES_DIR_html_browser_test:=darwin_platform_components/darwin_nfhtmlproxy/test
override LIBRARIES_DIR_html_appmgt:=darwin_platform_components/darwin_nfhtmlproxy/src/appmgt
override LIBRARIES_DIR_html_browser:=darwin_platform_components/darwin_nfhtmlproxy/src/browser
override LIBRARIES_DIR_html_config:=darwin_platform_components/darwin_nfhtmlproxy/src/config
override LIBRARIES_DIR_html_libplate:=darwin_platform_components/darwin_nfhtmlproxy/src/libplate
override LIBRARIES_DIR_html_peer:=darwin_platform_components/darwin_nfhtmlproxy/src/peer
override LIBRARIES_DIR_html_jsuserapi:=darwin_platform_components/darwin_nfhtmlproxy/src/jsuserapi
override LIBRARIES_DIR_html_bsflash:=darwin_platform_components/darwin_nfhtmlproxy/src/bsflash
override LIBRARIES_DIR_html_netfrontbsflash:=darwin_platform_components/darwin_nfhtmlproxy/src/netfront-bsflash



	# Plug-In XSI SQL
override LIBRARIES_DIR_sim_pi_xsi_sql := information_services/sim/src/plug-in/xsi/sql
	# Plug-In DVB SQL
override LIBRARIES_DIR_sim_pi_dvb_sql := information_services/sim/src/plug-in/dvb/sql
override LIBRARIES_DIR_sim_odecoder_dvb := information_services/sim/src/plug-in/dvb/decoder
override LIBRARIES_DIR_sim_pi_service_file := information_services/sim/src/plug-in/services/file
	#Session Controller
override LIBRARIES_DIR_sim_sql_session_controller := information_services/sim/src/server/sql/session-ctrl
	#Database Client
override LIBRARIES_DIR_sim_sql_database_client := information_services/sim/src/server/sql/db-client
override LIBRARIES_DIR_sim_dbc_tests := information_services/sim/src/server/sql/db-client/test
override LIBRARIES_DIR_sim_sql_database_client_addon_gpvr_chnum := information_services/sim/src/server/sql/db-client/gpvr_chnum
override LIBRARIES_DIR_sim_sql_database_client_addon_gpvr_persistence := information_services/sim/src/server/sql/db-client/gpvr_persistence
	#Lifecycle Controller
override LIBRARIES_DIR_sim_sql_lifecycle_controller := information_services/sim/src/server/sql/lifecycle-ctrl
	#Query Handler
override LIBRARIES_DIR_sim_sql_query_handler := information_services/sim/src/server/sql/query-hndl
	#SIM MPEG Protocol Library
override LIBRARIES_DIR_sim_mpeg_protocol := information_services/sim/src/protocols/mpeg
	#SIM DVB Protocol Library
override LIBRARIES_DIR_sim_dvb_protocol := information_services/sim/src/protocols/dvb
override LIBRARIES_DIR_sim_protocols_dvb_test := information_services/sim/src/protocols/dvb/test
	#SIM Opentv Protocol Library
override LIBRARIES_DIR_sim_opentv_protocol := information_services/sim/src/protocols/opentv
	#SIM NDS Protocol Library
override LIBRARIES_DIR_sim_nds_protocol := information_services/sim/src/protocols/nds
	#SIM XSI Protocol Library
override LIBRARIES_DIR_sim_xsi_protocol := information_services/sim/src/protocols/xsi
override LIBRARIES_DIR_sim_protocols_xsi_test := information_services/sim/src/protocols/xsi/test
	# === SIM SDT Aquisition Service ===
override LIBRARIES_DIR_sim_pi_service_sdt_acquisition := information_services/sim/src/plug-in/services/sdt_acquisition
	# === SIM Sections to file service ===
override LIBRARIES_DIR_sim_pi_service_sectionstofile := information_services/sim/src/plug-in/services/sections_to_file
	# === SIM File Service  ===
override LIBRARIES_DIR_sim_pi_service_file := information_services/sim/src/plug-in/services/file
	# === SIM Psi cache Service ===
override LIBRARIES_DIR_sim_pi_service_tablecache := information_services/sim/src/plug-in/services/table_cache
	# === SIM Table cache Service ===
override LIBRARIES_DIR_sim_pi_service_psi_cache := information_services/sim/src/plug-in/services/psi_cache
override LIBRARIES_DIR_sim_utils_category := information_services/sim/src/utils/category
	# SIM Candidates Service
override LIBRARIES_DIR_sim_pi_service_candidates := information_services/sim/src/plug-in/services/candidates
	# SIM SYSTEMOBJECT
override LIBRARIES_DIR_sim_utils_systemobject := information_services/sim/src/utils/sysobj

#Service Information Management

#SIM
override LIBRARIES_DIR_sim := information_services/sim/src
#SIM Client
override LIBRARIES_DIR_sim_client := information_services/sim/src/client
#SIM Client SI
#SIM Server
override LIBRARIES_DIR_sim_server_src := information_services/sim/src/server
#SIM session manager
override LIBRARIES_DIR_sim_session_manager := information_services/sim/src/server/session-man
#SIM db
override LIBRARIES_DIR_sim_db := information_services/sim/src/server/sim_db
#SIM index
override LIBRARIES_DIR_sim_index := information_services/sim/src/server/sim_index
#SIM ocache
override LIBRARIES_DIR_sim_ocache := information_services/sim/src/server/sim_ocache
#SIM oquery
override LIBRARIES_DIR_sim_oquery := information_services/sim/src/server/sim_oquery
#SIM xsi engine
override LIBRARIES_DIR_sim_engine_xsi := information_services/sim/src/plug-in/xsi/engine
#SIM xsi decoder
override LIBRARIES_DIR_sim_odecoder_xsi := information_services/sim/src/plug-in/xsi/decoder
override LIBRARIES_DIR_sim_pi_service_mctsd := information_services/sim/src/plug-in/services/mc_ts_data
#SIM pim
override LIBRARIES_DIR_sim_pim := information_services/sim/src/server/sim_pim
#SIM strings
override LIBRARIES_DIR_sim_strings := information_services/sim/src/server/sim_strings
#SIM trigger
override LIBRARIES_DIR_sim_trigger := information_services/sim/src/server/sim_trigger
#SIM ulator
override LIBRARIES_DIR_sim_ulator_src := information_services/sim/src/server/ulator
#SIM Media Status Object
override LIBRARIES_DIR_sim_media_status_object := information_services/sim/src/server/media_status_object
#SIM utils rrp
#SIM utils thread creation
override LIBRARIES_DIR_sim_thread_create_library := information_services/sim/src/utils/thread_creation
#SIM utils Media Status Object Library
override LIBRARIES_DIR_sim_media_status_object_library_src := information_services/sim/src/utils/sim_media_status_object
#SIM utils toolbox
#SIM xsi plugin
override LIBRARIES_DIR_sim_plugin_xsi_src := information_services/sim/src/plug-in/xsi
#SIM helpers
override LIBRARIES_DIR_sim_helpers := information_services/sim/src/server/sim_helpers
#SIM UTILS
override LIBRARIES_DIR_sim_utils_profile_library := information_services/sim/src/utils/profile
override LIBRARIES_DIR_sim_mso := information_services/sim/src/utils/mso
override LIBRARIES_DIR_sim_pi_service_mcmonitor := information_services/sim/src/plug-in/services/mcmonitor
override LIBRARIES_DIR_sim_pi_service_sectionstofile := information_services/sim/src/plug-in/services/sections_to_file
#SIM MHSI
#override LIBRARIES_DIR_mhsi := information_services/sim/src/server/mhsi
override LIBRARIES_DIR_mhsi := common_middleware/mhsi

