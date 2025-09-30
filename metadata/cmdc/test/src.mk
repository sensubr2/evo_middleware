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
##############################################################################

ifneq (,$(filter HEADEND_METADATA_CMDC HEADEND_METADATA_CMDC_LEGACY HEADEND_METADATA_CMDC_CMC ,$(FUSION_PROFILE_DEFINES)))
ifneq (,$(filter  HEADEND_METADATA_CMDC_CMC ,$(FUSION_PROFILE_DEFINES)))
ifneq (,$(filter  HEADEND_METADATA_CMDC HEADEND_METADATA_CMDC_LEGACY,$(FUSION_PROFILE_DEFINES)))
	COMPONENT_C_FILES := \
      cmdc_test.c \
      cmdc_test_init_term.c \
      cmdc_test_initialize_requests.c \
      cmdc_test_print_resources.c \
      cmdc_test_register_unregister.c \
      cmdc_test_set_server_localization.c \
      cmdc_test_cancelRequest.c \
      cmdc_test_popularSearch.c \
      cmdc_test_classificationHierarchy.c \
      cmdc_test_contentDetail.c \
      cmdc_test_contentList.c \
      cmdc_test_promotion.c \
      cmdc_contentsearch_test.c \
      cmdc_contentsuggestion_test.c \
      Cmdc_test_ContPrefRecom.c \
      Cmdc_test_ContContextRecom.c \
      Cmdc_test_ContentPrdList.c \
      cmdc_contentrating_test.c \
      cmdc_redeemcoupon_test.c \
      cmdc_getmessage_test.c \
      cmdc_productdetail_test.c \
      cmdc_purchaseproduct_test.c \
      cmdc_productcontentlist_test.c \
      Cmdc_reserve_product_test.c  \
      cmdc_contentgroupmember_test.c \
      cmdc_contentnextgroupmember_test.c \
      cmdc_test_content_bookmark.c \
      cmdc_test_set_unset_monitor.c \
      cmdc_test_classification_search.c \
	  vgc_stub.c
else
	  COMPONENT_C_FILES := \
      cmdc_test.c \
	  vgc_stub.c
endif
else
	  COMPONENT_C_FILES :=cmdc_test.c \
      cmdc_test_init_term.c \
      cmdc_test_initialize_requests.c \
      cmdc_test_print_resources.c \
      cmdc_test_register_unregister.c \
      cmdc_test_set_server_localization.c \
      cmdc_test_cancelRequest.c \
      cmdc_test_popularSearch.c \
      cmdc_test_classificationHierarchy.c \
      cmdc_test_contentDetail.c \
      cmdc_test_contentList.c \
      cmdc_test_promotion.c \
      cmdc_contentsearch_test.c \
      cmdc_contentsuggestion_test.c \
      Cmdc_test_ContPrefRecom.c \
      Cmdc_test_ContContextRecom.c \
      Cmdc_test_ContentPrdList.c \
      cmdc_contentrating_test.c \
      cmdc_redeemcoupon_test.c \
      cmdc_getmessage_test.c \
      cmdc_productdetail_test.c \
      cmdc_purchaseproduct_test.c \
      cmdc_productcontentlist_test.c \
      Cmdc_reserve_product_test.c  \
      cmdc_contentgroupmember_test.c \
      cmdc_contentnextgroupmember_test.c \
      cmdc_test_content_bookmark.c \
      cmdc_test_set_unset_monitor.c \
      cmdc_test_classification_search.c \
      vgc_stub.c
endif
else
	COMPONENT_C_FILES :=cmdc_test_not_supported.c
endif
###################
# End of Makefile #
###################
