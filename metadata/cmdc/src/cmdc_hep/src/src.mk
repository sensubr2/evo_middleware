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
#  Description  :  Script to define C source files for compiling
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
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled,
#                       including relative path
#
###############################################################################
#FUSION/EVOLUTION COMMON SOURCE

    COMPONENT_C_FILES := cmdc_hep_api.c
    COMPONENT_C_FILES += cmdc_hep_encoder_api.c
    COMPONENT_C_FILES += cmdc_hep_client_registration.c
    COMPONENT_C_FILES += cmdc_hep_communication.c
    COMPONENT_C_FILES += cmdc_hep_internal.c
    COMPONENT_C_FILES += cmdc_hep_rcm.c
    COMPONENT_C_FILES += cmdc_hep_req_perf.c
    COMPONENT_C_FILES += cmdc_hep_request_config.c
    COMPONENT_C_FILES += cmdc_hep_response.c
    COMPONENT_C_FILES += cmdc_hep_encoder.c
    COMPONENT_C_FILES += hep_response_property.c
    COMPONENT_C_FILES += hep_response_pb_storage.c
    COMPONENT_C_FILES += hep_response_pb_buffer.c
    COMPONENT_C_FILES += hep_response.c
    COMPONENT_C_FILES += cmdc_hep_response_api.c
    COMPONENT_C_FILES += cmdc_hep_filter_sort_api.c
    COMPONENT_C_FILES += cmdc_hep_optionalparaminfo.c
    COMPONENT_C_FILES += cmdc_hep_parambag.c
    COMPONENT_C_FILES += cmdc_hep_urlgeneratorconfig.c
	COMPONENT_C_FILES += cmdc_hep_response_property_storage_helpers.c

#FUSION SPEIFIC SOURCE
ifeq ($(NDS_BUILD_SYSTEM), FUSION)
	COMPONENT_C_FILES += cmdc_hep_purchase_transaction_use_case.c
#EVOLUTION SPECIFIC SOURCE
else
	COMPONENT_C_FILES += cmdc_hep_purchase_transaction_pb.c
endif


###################
# End of Makefile #
###################
