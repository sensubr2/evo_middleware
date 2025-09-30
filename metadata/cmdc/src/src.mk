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
ifneq (,$(filter HEADEND_METADATA_CMDC HEADEND_METADATA_CMDC_LEGACY HEADEND_METADATA_CMDC_CMC ,$(FUSION_PROFILE_DEFINES)))
ifneq (,$(filter  HEADEND_METADATA_CMDC_CMC ,$(FUSION_PROFILE_DEFINES)))
ifneq (,$(filter  HEADEND_METADATA_CMDC HEADEND_METADATA_CMDC_LEGACY,$(FUSION_PROFILE_DEFINES)))
    COMPONENT_C_FILES := cmdc_api.c
    COMPONENT_C_FILES += cmdc_api_pb.c
    COMPONENT_C_FILES += cmdc_api_common.c
    COMPONENT_C_FILES += cmdc_clientRegistration.c
    COMPONENT_C_FILES += cmdc_communication.c
    COMPONENT_C_FILES += cmdc_internal.c
    COMPONENT_C_FILES += cmdc_request.c
    COMPONENT_C_FILES += cmdc_struct_pb_common_request.c
    COMPONENT_C_FILES += content_requests.c
    COMPONENT_C_FILES += cmdc_version.c
    COMPONENT_C_FILES += cmdc_initialize_requests.c
    COMPONENT_C_FILES += promotion_requests.c
    COMPONENT_C_FILES += content_recommendation_requests.c
    COMPONENT_C_FILES += Recommendation_requests.c
    COMPONENT_C_FILES += product_requests.c
    COMPONENT_C_FILES += cmdc_idman.c
    COMPONENT_C_FILES += cmdc_pcm.c
    COMPONENT_C_FILES += cmdc_parambag.c
    COMPONENT_C_FILES += cmdc_v2optionalparaminfo.c
    COMPONENT_C_FILES += cmdc_rcm.c
    COMPONENT_C_FILES += cmdc_urlgenerator.c
    COMPONENT_C_FILES += cmdc_urlgeneratorconfig.c
    COMPONENT_C_FILES += cmdc_urlgeneratorhelper.c
    COMPONENT_C_FILES += cmdc_req_perf.c
    COMPONENT_C_FILES += cmdc_stringtoval.c
    COMPONENT_C_FILES += cmdc_idm_superset.c
    COMPONENT_C_FILES += cmdc_v2requestconfig.c
    COMPONENT_C_FILES += cmdc_statemachine.c
    COMPONENT_C_FILES += cmdc_api_util.c
    COMPONENT_C_FILES += cmdc_encoder_api.c
    COMPONENT_C_FILES += cmdc_encoder.c
else
    COMPONENT_C_FILES := cmdc_api_pb.c
    COMPONENT_C_FILES += cmdc_api_common.c
    COMPONENT_C_FILES += cmdc_clientRegistration.c
    COMPONENT_C_FILES += cmdc_communication.c
    COMPONENT_C_FILES += cmdc_internal.c
    COMPONENT_C_FILES += cmdc_version.c
    COMPONENT_C_FILES += cmdc_struct_pb_common_request.c
    COMPONENT_C_FILES += cmdc_idman.c
    COMPONENT_C_FILES += cmdc_pcm.c
    COMPONENT_C_FILES += cmdc_parambag.c
    COMPONENT_C_FILES += cmdc_v2optionalparaminfo.c
    COMPONENT_C_FILES += cmdc_rcm.c
    COMPONENT_C_FILES += cmdc_urlgenerator.c
    COMPONENT_C_FILES += cmdc_urlgeneratorconfig.c
    COMPONENT_C_FILES += cmdc_urlgeneratorhelper.c
    COMPONENT_C_FILES += cmdc_req_perf.c
    COMPONENT_C_FILES += cmdc_stringtoval.c
    COMPONENT_C_FILES += cmdc_structure_based_mock.c
    COMPONENT_C_FILES += cmdc_idm_superset.c
    COMPONENT_C_FILES += cmdc_v2requestconfig.c
    COMPONENT_C_FILES += cmdc_statemachine.c
    COMPONENT_C_FILES += cmdc_api_util.c
    COMPONENT_C_FILES += cmdc_encoder_api.c
    COMPONENT_C_FILES += cmdc_encoder.c
endif
else
    COMPONENT_C_FILES := cmdc_api.c
    COMPONENT_C_FILES += cmdc_clientRegistration.c
    COMPONENT_C_FILES += cmdc_api_common.c
    COMPONENT_C_FILES += cmdc_communication.c
    COMPONENT_C_FILES += cmdc_internal.c
    COMPONENT_C_FILES += cmdc_request.c
    COMPONENT_C_FILES += cmdc_struct_pb_common_request.c
    COMPONENT_C_FILES += content_requests.c
    COMPONENT_C_FILES += cmdc_version.c
    COMPONENT_C_FILES += cmdc_initialize_requests.c
    COMPONENT_C_FILES += promotion_requests.c
    COMPONENT_C_FILES += content_recommendation_requests.c
    COMPONENT_C_FILES += Recommendation_requests.c
    COMPONENT_C_FILES += product_requests.c
    COMPONENT_C_FILES += cmdc_propertybag_based_mock.c
    COMPONENT_C_FILES += cmdc_cache.c
endif
else
ifneq '$(findstring BSKYB_SUPPORT_HEP_WITH_OIG,$(FUSION_PROFILE_DEFINES))' 'BSKYB_SUPPORT_HEP_WITH_OIG'
    COMPONENT_C_FILES := cmdc_not_supported.c
    COMPONENT_C_FILES += cmdc_version.c
endif
endif

ifeq '$(findstring BSKYB_SUPPORT_HEP_WITH_OIG,$(FUSION_PROFILE_DEFINES))' 'BSKYB_SUPPORT_HEP_WITH_OIG'
    COMPONENT_C_FILES := cmdc_api_pb.c
    COMPONENT_C_FILES += cmdc_api_common.c
    COMPONENT_C_FILES += cmdc_clientRegistration.c
    COMPONENT_C_FILES += cmdc_communication.c
    COMPONENT_C_FILES += cmdc_internal.c
    COMPONENT_C_FILES += cmdc_version.c
    COMPONENT_C_FILES += cmdc_struct_pb_common_request.c
    COMPONENT_C_FILES += cmdc_idman.c
    COMPONENT_C_FILES += cmdc_pcm.c
    COMPONENT_C_FILES += cmdc_parambag.c
    COMPONENT_C_FILES += cmdc_v2optionalparaminfo_est_ph3.c
    COMPONENT_C_FILES += cmdc_rcm.c
    COMPONENT_C_FILES += cmdc_urlgenerator.c
    COMPONENT_C_FILES += cmdc_urlgeneratorconfig.c
    COMPONENT_C_FILES += cmdc_urlgeneratorhelper.c
    COMPONENT_C_FILES += cmdc_req_perf.c
    COMPONENT_C_FILES += cmdc_stringtoval.c
    COMPONENT_C_FILES += cmdc_structure_based_mock.c
    COMPONENT_C_FILES += cmdc_idm_superset_est_ph3.c
    COMPONENT_C_FILES += cmdc_v2requestconfig_est_ph3.c
    COMPONENT_C_FILES += cmdc_statemachine.c
    COMPONENT_C_FILES += cmdc_api_util.c
    COMPONENT_C_FILES += cmdc_encoder_api.c
    COMPONENT_C_FILES += cmdc_encoder.c
endif

ifneq '$(findstring BSKYB_SUPPORT_HEP_WITH_OIG,$(FUSION_PROFILE_DEFINES))' 'BSKYB_SUPPORT_HEP_WITH_OIG'
ifeq (,$(filter  HEP,$(FUSION_PROFILE_DEFINES)))
    COMPONENT_C_FILES += cmdc_hep_not_supported.c
endif
endif

#EVOLUTION SOURCE
# BOTH LEGACY AND PROP BAG WILL BE ENABLED
else
    COMPONENT_C_FILES := cmdc_api.c
    COMPONENT_C_FILES += cmdc_api_pb.c
    COMPONENT_C_FILES += cmdc_api_common.c
    COMPONENT_C_FILES += cmdc_clientRegistration.c
    COMPONENT_C_FILES += cmdc_communication_evolution.c
    COMPONENT_C_FILES += cmdc_internal.c
    COMPONENT_C_FILES += cmdc_request.c
    COMPONENT_C_FILES += cmdc_struct_pb_common_request.c
    COMPONENT_C_FILES += content_requests.c
    COMPONENT_C_FILES += cmdc_initialize_requests.c
    COMPONENT_C_FILES += promotion_requests.c
    COMPONENT_C_FILES += content_recommendation_requests.c
    COMPONENT_C_FILES += Recommendation_requests.c
    COMPONENT_C_FILES += product_requests.c
    COMPONENT_C_FILES += cmdc_idman.c
    COMPONENT_C_FILES += cmdc_pcm.c
    COMPONENT_C_FILES += cmdc_parambag.c
    COMPONENT_C_FILES += cmdc_v2optionalparaminfo.c
    COMPONENT_C_FILES += cmdc_rcm.c
    COMPONENT_C_FILES += cmdc_urlgenerator.c
    COMPONENT_C_FILES += cmdc_urlgeneratorconfig.c
    COMPONENT_C_FILES += cmdc_urlgeneratorhelper.c
    COMPONENT_C_FILES += cmdc_req_perf.c
    COMPONENT_C_FILES += cmdc_stringtoval.c
    COMPONENT_C_FILES += cmdc_evolution_version.c
    COMPONENT_C_FILES += cmdc_idm_superset.c
    COMPONENT_C_FILES += cmdc_v2requestconfig.c
    COMPONENT_C_FILES += cmdc_statemachine.c
    COMPONENT_C_FILES += cmdc_api_util.c
endif

###################
# End of Makefile #
###################
