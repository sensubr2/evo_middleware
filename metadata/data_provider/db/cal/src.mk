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
#  Author       :  Tim J Maltby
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
##############################################################################

COMPONENT_C_FILES:=src/cal.c
COMPONENT_C_FILES+=src/cal_eitsc.c
COMPONENT_C_FILES+=src/cal_task.c
COMPONENT_C_FILES+=src/cmcf_interface.c
COMPONENT_C_FILES+=src/sch_nq.c
COMPONENT_C_FILES+=src/sch_request.c
COMPONENT_C_FILES+=src/sch_response.c
COMPONENT_C_FILES+=src/service_list.c
COMPONENT_C_FILES+=src/service_nq.c
COMPONENT_C_FILES+=src/session_mang.c
COMPONENT_C_FILES+=src/cal_cmdc_si_request.c
COMPONENT_C_FILES+=src/cal_cmdc_si_response.c
COMPONENT_C_FILES+=src/cal_cmdc_time_request.c
COMPONENT_C_FILES+=src/cal_cmdc_time_response.c
COMPONENT_C_FILES+=src/cal_cmdc_inband_request.c
COMPONENT_C_FILES+=src/cal_cmdc_inband_response.c
COMPONENT_C_FILES+=src/cal_cmdc_grid_request.c
COMPONENT_C_FILES+=src/cal_cmdc_grid_response.c
COMPONENT_C_FILES+=src/grid_window_mem.c
COMPONENT_C_FILES+=src/cal_util.c
COMPONENT_C_FILES+=src/cal_req_resp_common.c
COMPONENT_C_FILES+=src/content_list_request.c
COMPONENT_C_FILES+=src/content_list_response.c
COMPONENT_C_FILES+=src/cal_event_property_request.c
COMPONENT_C_FILES+=src/cal_event_property_response.c
COMPONENT_C_FILES+=src/cal_region_info_request.c
COMPONENT_C_FILES+=src/cal_region_info_response.c
COMPONENT_C_FILES+=src/crid_info.c
COMPONENT_C_FILES+=src/crid_info_request.c
COMPONENT_C_FILES+=src/crid_info_response.c
COMPONENT_C_FILES+=src/cal_immediate_search.c
COMPONENT_C_FILES+=src/cal_immediate_search_request.c
COMPONENT_C_FILES+=src/cal_immediate_search_response.c
COMPONENT_C_FILES+=src/cal_extended_event_info.c
COMPONENT_C_FILES+=src/cal_extended_info_request.c
COMPONENT_C_FILES+=src/cal_extended_info_response.c
COMPONENT_C_FILES+=src/cal_oob_event_info.c

ifeq ($(strip $(CAL_CONFIG_DOC_SUPPORT)), used)
COMPONENT_C_FILES+=src/config_doc.c
COMPONENT_C_FILES+=src/cal_cmdc_configdoc_request.c
COMPONENT_C_FILES+=src/cal_cmdc_configdoc_response.c
endif

###################
# End of Makefile #
###################

