/*
   Copyright (c) NDS Limited 2011

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

#ifndef _CMDC_RESOURCES_H_
#define _CMDC_RESOURCES_H_


#include "cmdc_api.h"


/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

void initDetailedContent(CMDC_API_Detailed_Content_t *detailedContent);
void initContent(CMDC_API_Content_t *content);
void initBasicContent(CMDC_API_Basic_Content_t *basicContent);
void initCredit(CMDC_API_Credit_t *credit);
void initWebKey(CMDC_API_WebKey_t *webkey);
void initMedia(CMDC_API_Media_t *media);
void initDefaultProduct(CMDC_API_Default_Product_t *defaultProduct);
void initProduct(CMDC_API_Product_t *product);
void initProposal(CMDC_API_Proposal_t *proposal);
void initTrigger(CMDC_API_Trigger_t *trigger);
void initDetailedProduct(CMDC_API_Detailed_Product_t *detailedProduct);
void initNdsDrmFlags(CMDC_API_NdsDrmFlags_t *flags);
void initExpandedClassification(CMDC_API_Expanded_Classification_t *expandedClassification);
void initClassification(CMDC_API_Classification_t *classification);
void initFilter(CMDC_API_Classification_Filter_t *filter);
void initAbrNdsDeliveryObject(CMDC_API_AbrNdsDelivery_t *abrNdsDelivery);
void initServiceGenre(CMDC_API_ServiceGenre_t *serviceGenre);
void initService(CMDC_API_Service_t *service);
void initServiceSchedule(CMDC_API_Service_Schedule_t *serviceSchedule);
void initTimeOffsetObject(CMDC_API_Time_Offset_Info *ptrTimeOffset);
void initProposalCondition(CMDC_API_Proposal_Condition_t *proposalCondition);
void initBundleProposalCondition(CMDC_API_Bundle_Proposal_Condition_t *bundleProposalCondition);
SYSTEM_STATUS decode_Detailed_Content_Object(void *object, SYSTEMLANG_ISO639 lang, SYSTEMLOCATOR_Type locatorType, CMDC_API_Detailed_Content_t *detailedContent);
SYSTEM_STATUS decode_Content_Object(void *object, SYSTEMLANG_ISO639 lang, SYSTEMLOCATOR_Type locatorType, CMDC_API_Content_t *content);
SYSTEM_STATUS decode_Media_Object(void *object, SYSTEMLANG_ISO639 lang, CMDC_API_Media_t *media);
SYSTEM_STATUS decode_Credit_Object(void *object, SYSTEMLANG_ISO639 lang, CMDC_API_Credit_t *credit);
SYSTEM_STATUS decode_WebKey_Object(void *object, SYSTEMLANG_ISO639 lang, CMDC_API_WebKey_t *webkey);
SYSTEM_STATUS decode_Basic_Content_Object(void *object, SYSTEMLANG_ISO639 lang, SYSTEMLOCATOR_Type locatorType, CMDC_API_Basic_Content_t *basicContent);
SYSTEM_STATUS decode_Default_Product_Object(void *object, SYSTEMLANG_ISO639 lang, SYSTEMLOCATOR_Type locatorType, CMDC_API_Default_Product_t *defaultProduct);
SYSTEM_STATUS decode_Product_Object(void *object, SYSTEMLANG_ISO639 lang, SYSTEMLOCATOR_Type locatorType, CMDC_API_Product_t *product);
SYSTEM_STATUS decode_Proposal_Object(void *productObj, void *object, SYSTEMLANG_ISO639 lang, SYSTEMLOCATOR_Type locatorType, CMDC_API_Proposal_t *proposal);
SYSTEM_STATUS decode_Trigger_Object(void *object, SYSTEMLANG_ISO639 lang, CMDC_API_Trigger_t *trigger);
SYSTEM_STATUS decode_Detailed_Product_Object(void *object, SYSTEMLANG_ISO639 lang, SYSTEMLOCATOR_Type locatorType, CMDC_API_Detailed_Product_t *detailedProduct);
SYSTEM_STATUS decode_Nds_Drm_Flags_Object(void *object, SYSTEMLANG_ISO639 lang, CMDC_API_NdsDrmFlags_t *drmFlags);
SYSTEM_STATUS decode_Expanded_Classification_Object(void *object, SYSTEMLANG_ISO639 lang, SYSTEMLOCATOR_Type locatorType, CMDC_API_Expanded_Classification_t *expandedClassification);
SYSTEM_STATUS decode_Classification_Object(void *object, SYSTEMLANG_ISO639 lang, SYSTEMLOCATOR_Type locatorType, CMDC_API_Classification_t *classification);
SYSTEM_STATUS decode_Bundle_Proposal_Condition_Object(void *object, SYSTEMLANG_ISO639 lang, SYSTEMLOCATOR_Type locatorType, CMDC_API_Bundle_Proposal_Condition_t **bundleProposalCondition);

SYSTEM_STATUS decode_abrNdsDelivery_Object(void *object, SYSTEMLANG_ISO639 lang, CMDC_API_AbrNdsDelivery_t *abrNdsDelivery);
SYSTEM_STATUS decode_Service_Genre_Object(void *object, SYSTEMLANG_ISO639 lang, CMDC_API_ServiceGenre_t *serviceGenre);
SYSTEM_STATUS decode_Service_Object(void *object, SYSTEMLANG_ISO639 lang, SYSTEMLOCATOR_Type locatorType, CMDC_API_Service_t *service);
SYSTEM_STATUS decode_Service_Schdeule_Object(void *object, SYSTEMLANG_ISO639 lang,SYSTEMLOCATOR_Type locatorType, CMDC_API_Service_Schedule_t *serviceSchedule);

SYSTEM_STATUS decode_Time_Offset_Object(void *object,
                                        SYSTEMLANG_ISO639 lang,
                                        SYSTEMLOCATOR_Type locatorType,
                                        CMDC_API_Time_Offset_Info *timeOffset);

SYSTEM_STATUS decode_Time_Detail_Object(void *object,
                                        SYSTEMLANG_ISO639 lang,
                                        SYSTEMLOCATOR_Type locatorType,
                                        CMDC_API_Time_Detail_Response_t *timeResponse);



#ifdef __cplusplus
}
#endif

#endif

