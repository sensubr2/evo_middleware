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
#FUSION SOURCE
ifeq ($(NDS_BUILD_SYSTEM), FUSION)
ifneq (,$(filter  HEADEND_METADATA_CMDC_CMC ,$(FUSION_PROFILE_DEFINES)))
ifneq (,$(filter  HEADEND_METADATA_CMDC HEADEND_METADATA_CMDC_LEGACY,$(FUSION_PROFILE_DEFINES)))
	COMPONENT_C_FILES := parser_api.c
	COMPONENT_C_FILES += parser_wrapper.c
	COMPONENT_C_FILES += cJSON_wrapper.c
	COMPONENT_C_FILES += cmdc_response.c
	COMPONENT_C_FILES += cmdc_struct_pb_common_response.c
	COMPONENT_C_FILES += cmdc_resources.c
	COMPONENT_C_FILES += Recommendation_response.c
	COMPONENT_C_FILES += classification_response.c
	COMPONENT_C_FILES += popularSearch_response.c
	COMPONENT_C_FILES += contentDetail_response.c
	COMPONENT_C_FILES += cmdc_free_responses.c
	COMPONENT_C_FILES += contentsearch_response.c
	COMPONENT_C_FILES += contentsuggestion_response.c
	COMPONENT_C_FILES += Product_List_response.c
	COMPONENT_C_FILES += getmessage_response.c
	COMPONENT_C_FILES += product_responses.c
	COMPONENT_C_FILES += Reserve_Product_response.c
	COMPONENT_C_FILES += service_list_response.c
	COMPONENT_C_FILES += schedule_response.c
	COMPONENT_C_FILES += time_offset_response.c
	COMPONENT_C_FILES += cmdc_response_pb.c
	COMPONENT_C_FILES += cmdc_response_pb_buffer.c
	COMPONENT_C_FILES += cmdc_response_pb_storage.c
	COMPONENT_C_FILES += cmdc_response_pb_helpers.c
	COMPONENT_C_FILES += cmdc_response_property.c
else
	COMPONENT_C_FILES := parser_api.c
	COMPONENT_C_FILES += parser_wrapper.c
	COMPONENT_C_FILES += cJSON_wrapper.c
	COMPONENT_C_FILES += cmdc_response_pb.c
	COMPONENT_C_FILES += cmdc_struct_pb_common_response.c
	COMPONENT_C_FILES += cmdc_response_pb_buffer.c
	COMPONENT_C_FILES += cmdc_response_pb_storage.c
	COMPONENT_C_FILES += cmdc_response_pb_helpers.c
	COMPONENT_C_FILES += cmdc_response_property.c
endif
else
	COMPONENT_C_FILES := parser_api.c
	COMPONENT_C_FILES += parser_wrapper.c
	COMPONENT_C_FILES += cJSON_wrapper.c
	COMPONENT_C_FILES += cmdc_response.c
	COMPONENT_C_FILES += cmdc_struct_pb_common_response.c
	COMPONENT_C_FILES += cmdc_resources.c
	COMPONENT_C_FILES += Recommendation_response.c
	COMPONENT_C_FILES += classification_response.c
	COMPONENT_C_FILES += popularSearch_response.c
	COMPONENT_C_FILES += contentDetail_response.c
	COMPONENT_C_FILES += cmdc_free_responses.c
	COMPONENT_C_FILES += contentsearch_response.c
	COMPONENT_C_FILES += contentsuggestion_response.c
	COMPONENT_C_FILES += Product_List_response.c
	COMPONENT_C_FILES += getmessage_response.c
	COMPONENT_C_FILES += product_responses.c
	COMPONENT_C_FILES += Reserve_Product_response.c
	COMPONENT_C_FILES += service_list_response.c
	COMPONENT_C_FILES += schedule_response.c
	COMPONENT_C_FILES += time_offset_response.c
endif

ifeq '$(findstring BSKYB_SUPPORT_HEP_WITH_OIG,$(FUSION_PROFILE_DEFINES))' 'BSKYB_SUPPORT_HEP_WITH_OIG'
   COMPONENT_C_FILES := parser_api.c
	COMPONENT_C_FILES += parser_wrapper.c
	COMPONENT_C_FILES += cJSON_wrapper.c
	COMPONENT_C_FILES += cmdc_response_pb.c
	COMPONENT_C_FILES += cmdc_struct_pb_common_response.c
	COMPONENT_C_FILES += cmdc_response_pb_buffer.c
	COMPONENT_C_FILES += cmdc_response_pb_storage.c
	COMPONENT_C_FILES += cmdc_response_pb_helpers.c
	COMPONENT_C_FILES += cmdc_response_property.c
endif


#EVOLUTION SOURCE
else

	COMPONENT_C_FILES := parser_api.c
	COMPONENT_C_FILES += parser_wrapper.c
	COMPONENT_C_FILES += cJSON_wrapper.c
	COMPONENT_C_FILES += cmdc_response.c
	COMPONENT_C_FILES += cmdc_struct_pb_common_response.c
	COMPONENT_C_FILES += cmdc_resources.c
	COMPONENT_C_FILES += Recommendation_response.c
	COMPONENT_C_FILES += classification_response.c
	COMPONENT_C_FILES += popularSearch_response.c
	COMPONENT_C_FILES += contentDetail_response.c
	COMPONENT_C_FILES += cmdc_free_responses.c
	COMPONENT_C_FILES += contentsearch_response.c
	COMPONENT_C_FILES += contentsuggestion_response.c
	COMPONENT_C_FILES += Product_List_response.c
	COMPONENT_C_FILES += getmessage_response.c
	COMPONENT_C_FILES += product_responses.c
	COMPONENT_C_FILES += Reserve_Product_response.c
	COMPONENT_C_FILES += service_list_response.c
	COMPONENT_C_FILES += schedule_response.c
	COMPONENT_C_FILES += time_offset_response.c
	COMPONENT_C_FILES += cmdc_response_pb.c
	COMPONENT_C_FILES += cmdc_response_pb_buffer.c
	COMPONENT_C_FILES += cmdc_response_pb_storage.c
	COMPONENT_C_FILES += cmdc_response_pb_helpers.c
	COMPONENT_C_FILES += cmdc_response_property.c

endif

###################
# End of Makefile #
###################

