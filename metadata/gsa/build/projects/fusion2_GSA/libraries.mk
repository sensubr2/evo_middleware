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
#  File Name    :  libraries.mk
#  Version      :
#  Type of file :  makefile
#  Description  :  This file is included by the files 'process.mk' and
#                  'library.mk'.
#
#                  In the makefile for a process or library, the required
#                  'input' libraries are identified by the variable
#                  'COMPONENT_SOURCE_LIBRARIES'. This file
#                  (libraries.mk) is used to build the libraries if
#                  required.
#
# RULE:
# Do not use spaces in the name of a library!
#
##############################################################################
#
#  Modification History
#  --------------------
#  KHarper 23/Sep/05 If there is a libraries.mk in the project directory
#                    it will be included, and the information for libraries in
#                    this file ($(NDS_ROOT)/libraries.mk) will not be used.
#
#                    Also, if a component makefile defines
#                    COMPONENT_SOURCE_LIBRARIES, include a local
#                    libraries.mk if it exists.
#
# $Revision: 1.50 $$Author: gardnerd $$Date: 2005/11/04 15:47:29 $
#
##############################################################################
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
# COMPONENT_SOURCE_LIBRARIES:           A space separated list of
#                                       library names.
##############################################################################

#LIBRARIES_SNAPSHOT_DIR:=

## Build local sub-components

MEMMAN_WATCH_MEM:=NO

LIBRARIES_MAKEDIR_gsa:=common_middleware/mh_gsa
LIBRARIES_OUTDIR_gsa:=common_middleware/mh_gsa
LIBRARIES_INCDIR_gsa:=common_middleware/mh_gsa/inc

#LIBRARIES_MAKEDIR_search:=darwin_platform_components/darwin_search/src
#LIBRARIES_OUTDIR_search:=darwin_platform_components/darwin_search/src

#LIBRARIES_MAKEDIR_search_test:=darwin_platform_components/darwin_search/test/src
#LIBRARIES_OUTDIR_search_test:=darwin_platform_components/darwin_search/test/src

## Build dependencies ##
LIBRARIES_MAKEDIR_tools_cunit:=tests/CUnit-2.0-2
LIBRARIES_OUTDIR_tools_cunit:=tests/CUnit-2.0-2
NDS_WATCH_MEM_tools_cunit:=NO

LIBRARIES_MAKEDIR_IPC_CLIENT:=system_libraries/ipc/src/client
LIBRARIES_OUTDIR_IPC_CLIENT:=system_libraries/ipc/lib/client
NDS_WATCH_MEM_IPC_CLIENT:=NO

LIBRARIES_MAKEDIR_IPC_SERVER:=system_libraries/ipc/src/server
LIBRARIES_OUTDIR_IPC_SERVER:=system_libraries/ipc/lib/server
NDS_WATCH_MEM_IPC_SERVER:=NO

LIBRARIES_MAKEDIR_SSM_COMMON:=system_resource_management/ssm/src/ssm_common
LIBRARIES_OUTDIR_SSM_COMMON:=system_resource_management/ssm/lib/common
NDS_WATCH_MEM_SSM_COMMON:=NO

LIBRARIES_MAKEDIR_SSM_CLIENT:=system_resource_management/ssm/src/ssm_client
LIBRARIES_OUTDIR_SSM_CLIENT:=system_resource_management/ssm/lib/client
NDS_WATCH_MEM_SSM_CLIENT:=NO

LIBRARIES_MAKEDIR_SSM_SERVER:=system_resource_management/ssm/src/ssm_server
LIBRARIES_OUTDIR_SSM_SERVER:=system_resource_management/ssm/lib/server
NDS_WATCH_MEM_SSM_SERVER:=NO

LIBRARIES_MAKEDIR_diag_svr:=system_libraries/diag/src/server/src
LIBRARIES_OUTDIR_diag_svr:=system_libraries/diag/lib/server
NDS_WATCH_MEM_diag_svr:=NO

LIBRARIES_MAKEDIR_diag_log:=system_libraries/diag/src/log/src
LIBRARIES_OUTDIR_diag_log:=system_libraries/diag/lib
NDS_WATCH_MEM_diag_log:=NO

LIBRARIES_MAKEDIR_SYSINIT_CLIENT:=system_control_and_diagnostics/sysinit/src/client
LIBRARIES_OUTDIR_SYSINIT_CLIENT:=system_control_and_diagnostics/sysinit/lib/client
NDS_WATCH_MEM_SYSINIT_CLIENT:=NO

LIBRARIES_MAKEDIR_SYSINIT_SERVER:=system_control_and_diagnostics/sysinit/src/server
LIBRARIES_OUTDIR_SYSINIT_SERVER:=system_control_and_diagnostics/sysinit/lib/server
NDS_WATCH_MEM_SYSINIT_SERVER:=NO

LIBRARIES_MAKEDIR_memman:=system_libraries/memman/src
LIBRARIES_OUTDIR_memman:=system_libraries/memman/lib
NDS_WATCH_MEM_memman:=NO

LIBRARIES_MAKEDIR_iphelper_lib:=misc_libraries/iphelper/src/
LIBRARIES_OUTDIR_iphelper_lib:=misc_libraries/iphelper/
NDS_WATCH_MEM_iphelper_lib:=NO

## CAMM ##
LIBRARIES_MAKEDIR_camm:=media_services/camm/src
LIBRARIES_OUTDIR_camm:=media_services/camm/src

LIBRARIES_MAKEDIR_camm_util:=media_services/camm/src/core/mci/common/src
LIBRARIES_OUTDIR_camm_util:=media_services/camm/src/core/mci/common/src

LIBRARIES_MAKEDIR_camm_ipc_server:=media_services/camm/src/core/mci/ipc/server/src
LIBRARIES_OUTDIR_camm_ipc_server:=media_services/camm/src/core/mci/ipc/server/src

LIBRARIES_MAKEDIR_camm_ipc_client:=media_services/camm/src/core/mci/ipc/client/src
LIBRARIES_OUTDIR_camm_ipc_client:=media_services/camm/src/core/mci/ipc/client/src

LIBRARIES_MAKEDIR_camm_rpc_client:=media_services/camm/src/rpc/client/src
LIBRARIES_OUTDIR_camm_rpc_client:=media_services/camm/src/rpc/client/src

LIBRARIES_MAKEDIR_camm_rpc_server:=media_services/camm/src/rpc/server/src
LIBRARIES_OUTDIR_camm_rpc_server:=media_services/camm/src/rpc/server/src

## ZLIB ##
LIBRARIES_MAKEDIR_zlib:=misc_libraries/zlib/src
LIBRARIES_OUTDIR_zlib:=misc_libraries/zlib/lib
NDS_WATCH_MEM_zlib:=NO

## SYSTEMITC ##
LIBRARIES_MAKEDIR_systemitc:=system_libraries/systemitc/src
LIBRARIES_OUTDIR_systemitc:=system_libraries/systemitc/lib
NDS_WATCH_MEM_systemitc:=NO

## SYSTEMLOCATOR ##
LIBRARIES_MAKEDIR_systemlocator:=system_libraries/systemlocator/src
LIBRARIES_OUTDIR_systemlocator:=system_libraries/systemlocator/lib
NDS_WATCH_MEM_systemlocator:=NO

## SYSTEMSTRING ##
LIBRARIES_MAKEDIR_systemstring:=system_libraries/systemstring/src
LIBRARIES_OUTDIR_systemstring:=system_libraries/systemstring/lib
NDS_WATCH_MEM_systemstring:=NO

## SYSTEMLANG ##
LIBRARIES_MAKEDIR_systemlang:=system_libraries/systemlang/src
LIBRARIES_OUTDIR_systemlang:=system_libraries/systemlang/lib
NDS_WATCH_MEM_systemlang:=NO


## SYSTEMCONFIG ##
LIBRARIES_MAKEDIR_systemconfig:=system_libraries/systemconfig/src
LIBRARIES_OUTDIR_systemconfig:=system_libraries/systemconfig/lib
NDS_WATCH_MEM_systemconfig:=NO

## SYSTEMOBJECT ##
#LIBRARIES_MAKEDIR_systemobject:=system_libraries/systemobject/src
#LIBRARIES_OUTDIR_systemobject:=system_libraries/systemobject/lib
#NDS_WATCH_MEM_systemobject:=NO

## SYSTEMTIME ##
#LIBRARIES_MAKEDIR_systemtime:=system_libraries/systemtime/src
#LIBRARIES_OUTDIR_systemtime:=system_libraries/systemtime/lib
#NDS_WATCH_MEM_systemtime:=NO

#SYSTEMALARM
LIBRARIES_MAKEDIR_systemalarm:=system_libraries/systemalarm/src
LIBRARIES_OUTDIR_systemalarm:=system_libraries/systemalarm/lib
NDS_WATCH_MEM_systemalarm:=NO

#SYSTEMUTIL
LIBRARIES_MAKEDIR_systemutil:=system_libraries/systemutil/src
LIBRARIES_OUTDIR_systemutil:=system_libraries/systemutil/src
NDS_WATCH_MEM_systemutil:=NO

## SFM ##
LIBRARIES_MAKEDIR_sfm:=information_services/sfm/src
LIBRARIES_OUTDIR_sfm:=information_services/sfm/lib
NDS_WATCH_MEM_sfm:=NO

# DBENGINE component
LIBRARIES_MAKEDIR_dbengine:=information_services/dbengine/src/Interface
LIBRARIES_OUTDIR_dbengine:=information_services/dbengine/src/Interface
NDS_WATCH_MEM_dbengine:=NO

# PDM component
LIBRARIES_MAKEDIR_pdm_cli:=system_resource_management/pdm/src/client
LIBRARIES_OUTDIR_pdm_cli:=system_resource_management/pdm/src/client
NDS_WATCH_MEM_pdm_cli:=NO

LIBRARIES_MAKEDIR_pdm_srv:=system_resource_management/pdm/src/server
LIBRARIES_OUTDIR_pdm_srv:=system_resource_management/pdm/src/server
NDS_WATCH_MEM_pdm_srv:=NO

#MPM
LIBRARIES_MAKEDIR_ms_mpm_src:=media_services/mpm/src
LIBRARIES_OUTDIR_ms_mpm_src:=media_services/mpm/lib
NDS_WATCH_MEM_ms_mpm_src:=NO

## MDM ##
LIBRARIES_MAKEDIR_ms_mdm_src:=media_services/mdm/src
LIBRARIES_OUTDIR_ms_mdm_src:=media_services/mdm/lib
NDS_WATCH_MEM_ms_mdm_src:=NO

# MSM mock
LIBRARIES_MAKEDIR_ms_msm_mock:=media_services/msm/mock/src
LIBRARIES_OUTDIR_ms_msm_mock:=media_services/msm/mock
NDS_WATCH_MEM_ms_msm_mock:=NO

## MCM ##
LIBRARIES_MAKEDIR_ms_mcm_src:=media_services/mcm/src
LIBRARIES_OUTDIR_ms_mcm_src:=media_services/mcm/lib
NDS_WATCH_MEM_ms_mcm_src:=NO

#SIM Server
LIBRARIES_MAKEDIR_sim_co_server_src:=information_services/sim_co/src/server
LIBRARIES_OUTDIR_sim_co_server_src:=information_services/sim_co/src/server
NDS_WATCH_MEM_sim_co_server_src:=NO

#SIM Client
LIBRARIES_MAKEDIR_sim_co_client_src:=information_services/sim_co/src/client
LIBRARIES_OUTDIR_sim_co_client_src:=information_services/sim_co/src/client
NDS_WATCH_MEM_sim_co_client_src:=NO

#MHC
LIBRARIES_MAKEDIR_mhc:=misc_libraries/mhc/src
LIBRARIES_OUTDIR_mhc:=misc_libraries/mhc/src
NDS_WATCH_MEM_mhc:=NO

#PCAT
LIBRARIES_MAKEDIR_pcat_client:=information_services/pcat/src/client
LIBRARIES_OUTDIR_pcat_client:=information_services/pcat/src/client
NDS_WATCH_MEM_pcat_client:=NO

LIBRARIES_MAKEDIR_pcat_common:=information_services/pcat/src/common
LIBRARIES_OUTDIR_pcat_common:=information_services/pcat/src/common
NDS_WATCH_MEM_pcat_common:=NO

LIBRARIES_MAKEDIR_pcat_server:=information_services/pcat/src/server
LIBRARIES_OUTDIR_pcat_server:=information_services/pcat/src/server
NDS_WATCH_MEM_pcat_server:=NO

LIBRARIES_MAKEDIR_darwin_pcatp:=darwin_platform_components/darwin_pcatp/src/common
LIBRARIES_OUTDIR_darwin_pcatp:=darwin_platform_components/darwin_pcatp/src/common

#PREFS

LIBRARIES_MAKEDIR_darwin_prefs_cli:=darwin_platform_components/darwin_prefs/src/client
LIBRARIES_OUTDIR_darwin_prefs_cli:=darwin_platform_components/darwin_prefs/src/client
NDS_WATCH_MEM_darwin_prefs_cli:=NO

LIBRARIES_MAKEDIR_darwin_prefs_srv:=darwin_platform_components/darwin_prefs/src/server
LIBRARIES_OUTDIR_darwin_prefs_srv:=darwin_platform_components/darwin_prefs/src/server
NDS_WATCH_MEM_darwin_prefs_srv:=NO

LIBRARIES_MAKEDIR_darwin_prefs_mock:=darwin_platform_components/darwin_prefs/mock
LIBRARIES_OUTDIR_darwin_prefs_mock:=darwin_platform_components/darwin_prefs/mock

## BEM ##
LIBRARIES_MAKEDIR_ms_bem_server_src:=media_services/bem/src/server
LIBRARIES_OUTDIR_ms_bem_server_src:=media_services/bem/src/server


