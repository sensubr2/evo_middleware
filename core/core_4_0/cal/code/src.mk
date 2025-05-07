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

COMPONENT_C_FILES+=cal.c
COMPONENT_C_FILES+=cal_eitsc.c
COMPONENT_C_FILES+=cal_task.c
COMPONENT_C_FILES+=cmcf_interface.c
COMPONENT_C_FILES+=sch_nq.c
COMPONENT_C_FILES+=sch_request.c
COMPONENT_C_FILES+=sch_response.c
COMPONENT_C_FILES+=service_list.c
COMPONENT_C_FILES+=service_nq.c
COMPONENT_C_FILES+=session_mang.c
COMPONENT_C_FILES+=cal_cmdc_si_request.c
COMPONENT_C_FILES+=cal_cmdc_si_response.c
COMPONENT_C_FILES+=cal_cmdc_time_request.c
COMPONENT_C_FILES+=cal_cmdc_time_response.c
COMPONENT_C_FILES+=cal_cmdc_inband_request.c
COMPONENT_C_FILES+=cal_cmdc_inband_response.c
COMPONENT_C_FILES+=cal_cmdc_grid_request.c
COMPONENT_C_FILES+=cal_cmdc_grid_response.c
COMPONENT_C_FILES+=grid_window_mem.c
COMPONENT_C_FILES+=cal_util.c
COMPONENT_C_FILES+=cal_req_resp_common.c
COMPONENT_C_FILES+=content_list_request.c
COMPONENT_C_FILES+=content_list_response.c
COMPONENT_C_FILES+=cal_event_property_request.c
COMPONENT_C_FILES+=cal_event_property_response.c
COMPONENT_C_FILES+=cal_region_info_request.c
COMPONENT_C_FILES+=cal_region_info_response.c
COMPONENT_C_FILES+=crid_info.c
COMPONENT_C_FILES+=crid_info_request.c
COMPONENT_C_FILES+=crid_info_response.c
COMPONENT_C_FILES+=cal_immediate_search.c
COMPONENT_C_FILES+=cal_immediate_search_request.c
COMPONENT_C_FILES+=cal_immediate_search_response.c
COMPONENT_C_FILES+=cal_extended_event_info.c
COMPONENT_C_FILES+=cal_extended_info_request.c
COMPONENT_C_FILES+=cal_extended_info_response.c

#Config Doc Implementation not required as of now
#COMPONENT_C_FILES+=config_doc.c
#COMPONENT_C_FILES+=cal_cmdc_configdoc_request.c
#COMPONENT_C_FILES+=cal_cmdc_configdoc_response.c
###################
# End of Makefile #
###################

