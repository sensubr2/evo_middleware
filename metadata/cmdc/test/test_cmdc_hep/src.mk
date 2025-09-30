#############################################################################
#  Copyright (c) 2011  : NDS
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
##############################################################################

COMPONENT_C_FILES :=
COMPONENT_C_FILES += cmdc_hep_test.c
COMPONENT_C_FILES += cmdc_hep_test_init_term.c
COMPONENT_C_FILES += cmdc_hep_test_reg_unreg.c
COMPONENT_C_FILES += cmdc_hep_test_set_server_location.c
COMPONENT_C_FILES += cmdc_hep_test_set_device_info.c
COMPONENT_C_FILES += cmdc_hep_test_purchase_request.c
COMPONENT_C_FILES += cmdc_hep_test_get_purchase_response.c
COMPONENT_C_FILES += cmdc_hep_test_report_viewed_event.c
COMPONENT_C_FILES += cmdc_hep_test_perform_request.c
COMPONENT_C_FILES += cmdc_hep_test_destroy_request.c
COMPONENT_C_FILES += cmdc_hep_test_destroy_response.c
COMPONENT_C_FILES += cmdc_hep_test_server_error_handling.c
COMPONENT_C_FILES += cmdc_hep_test_json_request_create_apis.c
COMPONENT_C_FILES += cmdc_hep_test_authorization_check.c
COMPONENT_C_FILES += cmdc_hep_test_request_filter_configuration.c
COMPONENT_C_FILES += cmdc_hep_test_request_purchaseoptions.c
COMPONENT_C_FILES += cmdc_hep_test_request_purchasetransaction.c
COMPONENT_C_FILES += cmdc_hep_test_invalidAPIParameters.c
COMPONENT_C_FILES += cmdc_hep_test_purchasehistory.c
###################
# End of Makefile #
###################

