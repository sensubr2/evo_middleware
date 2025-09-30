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

LIBRARIES_DIR_http2curl := darwin_system_platform_components/panorama_agent/src/http2curl
#LIBRARIES_DIR_http2curl := components/misc_libraries/http/src/http2curl
LIBRARIES_DIR_panorama_agent_server := darwin_system_platform_components/panorama_agent/src/server/
LIBRARIES_DIR_panorama_agent_client := darwin_system_platform_components/panorama_agent/src/client
LIBRARIES_DIR_panorama_test_common := panorama_test/common
LIBRARIES_DIR_xmlrpc := panorama_test/common/xmlrpc/xmlrpc/src
LIBRARIES_DIR_libxml2 := panorama_test/common/xmlrpc/libxml2/src
LIBRARIES_DIR_panorama_test_$(PAN_MK_MW) := panorama_test/$(PAN_MK_MW)
LIBRARIES_DIR_panorama_client := darwin_system_platform_components/panorama_agent/src/client/
LIBRARIES_DIR_memman := system_libraries/memman/src/
LIBRARIES_DIR_diag_svr := system_libraries/diag/src/server/src
LIBRARIES_DIR_systemitc := system_libraries/systemitc/src/
LIBRARIES_DIR_systemutil := system_libraries/systemutil/src/
LIBRARIES_OUTDIR_systemutil := $(LIBRARIES_DIR_systemutil)
LIBRARIES_DIR_systemconfig := system_libraries/systemconfig/src/
LIBRARIES_DIR_lnux_dbg_helper := misc_libraries/lnx_dbg_helper/src/
LIBRARIES_DIR_expat := misc_libraries/expat/src
LIBRARIES_DIR_tools_cunit := tests/CUnit-2.0-2
LIBRARIES_DIR_memman_mock:=../../test/panorama_test/fusion/mock/memman
LIBRARIES_DIR_ssm_mock:=$(LIBRARIES_DIR_panorama_test_$(PAN_MK_MW))/mock/ssm/
LIBRARIES_DIR_systemstring:=system_libraries/systemstring/inc
LIBRARIES_DIR_systemlang:=system_libraries/systemlang/inc


