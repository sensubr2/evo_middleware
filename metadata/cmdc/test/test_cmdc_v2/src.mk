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
COMPONENT_C_FILES += test_cmdc_v2.c
COMPONENT_C_FILES += test_set_server_localization.c
COMPONENT_C_FILES += test_create_destroy_prop_collection.c
COMPONENT_C_FILES += test_create_clone_destroy_request.c
COMPONENT_C_FILES += test_register_unregister.c
COMPONENT_C_FILES += test_cmdc_struct_based_mock.c
COMPONENT_C_FILES += test_create_property_id.c
COMPONENT_C_FILES += test_set_filter_param.c
COMPONENT_C_FILES += test_error_response.c
COMPONENT_C_FILES += test_content_suggestion.c
COMPONENT_C_FILES += cmdc_content_list_tests.c
COMPONENT_C_FILES += cmdc_clasification_list_tests.c
COMPONENT_C_FILES += cmdc_test_content_offer_list.c
COMPONENT_C_FILES += cmdc_test_content_detail.c
COMPONENT_C_FILES += cmdc_test_server_status.c
COMPONENT_C_FILES += cmdc_test_catalogue_id.c
COMPONENT_C_FILES += cmdc_test_content_delivery.c
COMPONENT_C_FILES += cmdc_test_provider_group.c
COMPONENT_C_FILES += cmdc_test_v2_property_related_tests.c
COMPONENT_C_FILES += cmdc_test_v2_request_configuration.c
COMPONENT_C_FILES += cmdc_test_v2_request_filter_configuration.c
COMPONENT_C_FILES += test_offer_content_list_request.c
COMPONENT_C_FILES += test_upgrade_set_parameters.c
COMPONENT_C_FILES += cmdc_test_oob_request.c
COMPONENT_C_FILES += cmdc_test_content_group_member.c
COMPONENT_C_FILES += cmdc_test_response_apis_negative_cases.c
COMPONENT_C_FILES += test_cmdc_service_list_tests.c
COMPONENT_C_FILES += test_market_target.c
COMPONENT_C_FILES += test_content_recommendations.c
COMPONENT_C_FILES += test_oob_config.c
COMPONENT_C_FILES += cmdc_test_set_unset_monitor.c
COMPONENT_C_FILES += test_time_offset.c
COMPONENT_C_FILES += test_offer_detail.c
COMPONENT_C_FILES += test_cmdc_grid_list_response.c
COMPONENT_C_FILES += test_cmdc_cJason.c
COMPONENT_C_FILES += cmdc_test_set_device_info.c
COMPONENT_C_FILES += test_cmdc_service_pset.c
COMPONENT_C_FILES += test_cmdc_stateMachine.c
COMPONENT_C_FILES += test_cmdc_enable_disable.c
COMPONENT_C_FILES += cmdc_test_set_communication_params.c
COMPONENT_C_FILES += test_cmdc_v2_vod_branding_tests.c
COMPONENT_C_FILES += test_cmdc_content_multiword_suggestion.c
COMPONENT_C_FILES += test_cmdc_chapter_request.c
COMPONENT_C_FILES += cmdc_test_json_request_create_apis.c
COMPONENT_C_FILES += cmdc_test_encode_invalidAPIParameters.c
COMPONENT_C_FILES += cmdc_test_cmdc_server_health_status.c
COMPONENT_C_FILES += test_cmdc_labeled_suggestions.c
###################
# End of Makefile #
###################
