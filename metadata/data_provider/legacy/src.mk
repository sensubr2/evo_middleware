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

COMPONENT_C_FILES:=src/dp_api.c
COMPONENT_C_FILES+=src/dp_cfg.c
COMPONENT_C_FILES+=src/dpa_json.c
COMPONENT_C_FILES+=src/dpa_json_cmdc_service.c
COMPONENT_C_FILES+=src/dpa_json_cmdc_common.c
COMPONENT_C_FILES+=src/dpa_json_util.c
COMPONENT_C_FILES+=src/dpa_json_cmdc_content.c
COMPONENT_C_FILES+=src/dpp_service_api.c
COMPONENT_C_FILES+=src/dpp_event_api.c
COMPONENT_C_FILES+=src/dpa_json_cmdc_srv_sch.c
COMPONENT_C_FILES+=src/dpa_json_pps.c
COMPONENT_C_FILES+=src/dpa_json_planner.c
COMPONENT_C_FILES+=src/dpp_pvr_api.c
COMPONENT_C_FILES+=src/dpa_json_pps_set.c
COMPONENT_C_FILES+=src/dpa_json_pps_post_resp.c
COMPONENT_C_FILES+=src/dpa_json_pps_delete_resp.c
COMPONENT_C_FILES+=../packer/json/src/dpa_json_usb_content_listing_resp.c
###################
# End of Makefile #
###################
