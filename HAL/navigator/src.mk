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
#  File Name    :  src.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define C source files for compiling smp
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version
#
##############################################################################
#
#  Symbols appearing in this script
#  --------------------------------
#  Name                 Description
#  ----                 -----------
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled.
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  SOURCE_OFFSET                        Offset from the source location
#
##############################################################################

COMPONENT_C_FILES:=nav_version.c
COMPONENT_C_FILES+=code/api_navigator.c
COMPONENT_C_FILES+=code/navigator_init.c
COMPONENT_C_FILES+=code/navigator_task.c
COMPONENT_C_FILES+=code/navigator_discovery_mgr.c
COMPONENT_C_FILES+=code/navigator_dlnadevice.c
COMPONENT_C_FILES+=code/navigator_utils.c
COMPONENT_C_FILES+=code/navigator_common.c
COMPONENT_C_FILES+=code/navigator_upnp.c
COMPONENT_C_FILES+=code/navigator_upnp_cds.c
COMPONENT_C_FILES+=code/simclist.c
COMPONENT_C_FILES+=port/evolution/navigator_port.c
COMPONENT_C_FILES+=code/navigator_browse_mgr.c
COMPONENT_C_FILES+=code/navigator_action_request.c
COMPONENT_C_FILES+=code/navigator_browsemgr_dlna_container.c
COMPONENT_C_FILES+=code/navigator_browsemgr_dlna_item.c
COMPONENT_C_FILES+=code/navigator_search_mgr.c
COMPONENT_C_FILES+=code/navtools.c

COMPONENT_C_FILES+=code/navigator_ca.c
COMPONENT_C_FILES+=code/navigator_dummy_ca.c
COMPONENT_C_FILES+=code/upnp_ca.c
COMPONENT_C_FILES+=code/navigator_upnp_wrapper.c
COMPONENT_C_FILES+=code/navigator_xml.c


ifeq ($(FEATURE_MR_DVR_CLIENT_PH2), used)
COMPONENT_C_FILES+=code/navigator_stream_object.c
endif

ifeq ($(FEATURE_GLOBAL_SEARCH),used)
	ifneq (used, $(strip $(FEATURE_EMD_SUPPORT)))
		COMPONENT_C_FILES+=gsa_nav_plugin/nav_plugin_util.c
		COMPONENT_C_FILES+=gsa_nav_plugin/nav_plugin_instance_mgr.c
		COMPONENT_C_FILES+=gsa_nav_plugin/nav_plugin.c
		COMPONENT_C_FILES+=gsa_nav_plugin/nav_plugin_int.c
	endif
endif

ifeq ($(NAVIGATOR_TEST),used)
COMPONENT_C_FILES+=test/navigator_test.c
endif

ifeq ($(FEATURE_MRDVR_SRS_CLIENT),used)
COMPONENT_C_FILES+=code/navigator_srs_client.c
COMPONENT_C_FILES+=code/navigator_cds_client.c
endif

###################
# End of Makefile #
###################
