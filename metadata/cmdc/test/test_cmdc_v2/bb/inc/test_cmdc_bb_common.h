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

#ifndef _TEST_CMDC_BB_COMMON_H
#define _TEST_CMDC_BB_COMMON_H

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#include "cmdc_api.h"
#include "cmdc_property.h"

#include "cmdc_test.h"

#include "systemconfig_common.h"
#include "systemutil_xml.h"
#include "cmdc_test.h"

#define TEST_CMDC_OBJECT_TYPE_CONTENT_LIST                      100
#define TEST_CMDC_OBJECT_TYPE_CLASSIFICATION_LIST               101
#define TEST_CMDC_OBJECT_TYPE_SUGGESTIONS_LIST                  102
#define TEST_CMDC_OBJECT_TYPE_OFFER_LIST                        103
#define TEST_CMDC_OBJECT_TYPE_CONTENT_INSTANCE_DELIVERY_LIST    104
#define TEST_CMDC_OBJECT_TYPE_PROVIDER_GROUP_LIST               105
#define TEST_CMDC_OBJECT_TYPE_OFFER_DETAIL_LIST                 106
#define TEST_CMDC_OBJECT_TYPE_OOB_TUNNEL_LIST                   107
#define TEST_CMDC_OBJECT_TYPE_SERVICE_LIST                      108
#define TEST_CMDC_OBJECT_TYPE_MARKET_TARGET_LIST                109
#define TEST_CMDC_OBJECT_TYPE_REGION_LIST                       110
#define TEST_CMDC_OBJECT_TYPE_SERVER_STATUS                     111
#define TEST_CMDC_OBJECT_TYPE_GRID_LIST                         112
#define TEST_CMDC_OBJECT_TYPE_TIME_DETAIL_RESPONSE              113
#define TEST_CMDC_OBJECT_TYPE_CHAPTER                           114

#define TEST_CMDC_OBJECT_TYPE_CONTENT                       CMDC_API_PROPERTY_CONTENT_OBJECT
#define TEST_CMDC_OBJECT_TYPE_MEDIA                         CMDC_API_PROPERTY_MEDIA_OBJECT
#define TEST_CMDC_OBJECT_TYPE_NDS_DRM_ATTRIBUTES            CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_OBJECT
#define TEST_CMDC_OBJECT_TYPE_CREDIT                        CMDC_API_PROPERTY_CREDIT_OBJECT
#define TEST_CMDC_OBJECT_TYPE_MATERIAL                      CMDC_API_PROPERTY_MATERIAL_OBJECT
#define TEST_CMDC_OBJECT_TYPE_CLASSIFICATION                CMDC_API_PROPERTY_CLASSIFICATION_OBJECT
#define TEST_CMDC_OBJECT_TYPE_SUGGESTIONS                   CMDC_API_PROPERTY_SUGGESTION_OBJECT
#define TEST_CMDC_OBJECT_TYPE_KEYWORDS                      CMDC_API_PROPERTY_SUGGESTION_OBJECT_KEYWORD
#define TEST_CMDC_OBJECT_TYPE_OFFER                         CMDC_API_PROPERTY_OFFER_OBJECT
#define TEST_CMDC_OBJECT_TYPE_OFFER_NDS_DRM_ATTRIBUTES      CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_OBJECT
#define TEST_CMDC_OBJECT_TYPE_CONTENT_INSTANCE_DELIVERY     CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_OBJECT
#define TEST_CMDC_OBJECT_TYPE_OFFER_DETAIL                  CMDC_API_PROPERTY_OFFER_OBJECT
#define TEST_CMDC_OBJECT_TYPE_SERVICE                       CMDC_API_PROPERTY_SERVICE_OBJECT
extern DIAG_LOG_uiSegmentId_t  g_cmdc_diag_test_id;

#define TEST_CMDC_STATUS_OK         CMDC_API_STATUS_OK
#define TEST_CMDC_STATUS_FAILED     CMDC_API_STATUS_FAILED

typedef SYSTEMCONFIG_HANDLE TEST_CMDC_RESULT_HANDLE;

typedef CMDC_API_Boolean_Type_t TEST_CMDC_BOOL_TYPE;

typedef SYSTEMSTRING_Handle TEST_CMDC_STRING_TYPE;

//typedef uint32_t TEST_CMDC_OBJECT_TYPE;

typedef SYSTEMUTIL_XML_Element_t TEST_CMDC_OBJECT_HANDLE;


typedef enum
{
    TEST_CMDC_PROPERTY_TYPE_INTEGER = 0,
    TEST_CMDC_PROPERTY_TYPE_STRING,
    TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
    TEST_CMDC_PROPERTY_TYPE_SYSTIME,
    TEST_CMDC_PROPERTY_TYPE_SYSLOC,
    TEST_CMDC_PROPERTY_TYPE_INTEGER64,
    TEST_CMDC_PROPERTY_TYPE_SYSLANG,
    TEST_CMDC_PROPERTY_TYPE_BIN,
    TEST_CMDC_PROPERTY_TYPE_OBJECT,
    TEST_CMDC_PROPERTY_TYPE_UNKNOWN

} TEST_CMDC_PROPERTY_TYPE;
/*
typedef enum
{

    TEST_CMDC_OBJECT_TYPE_CONTENT = 0,
	TEST_CMDC_OBJECT_TYPE_MEDIA,
	TEST_CMDC_OBJECT_TYPE_CONTENT_LIST,
	TEST_CMDC_OBJECT_TYPE_CONTENT_UNKNOWN

}TEST_CMDC_OBJECT_TYPE;
*/
#ifdef __cplusplus
}
#endif
/* @} */

#define TEST_CMDC_MAX_KEY_LENGTH          200
#define TEST_CMDC_MAX_SYSLOC_STRING_SIZE  128U

void cmdc_v2_test_case(CU_pSuite *pSuite);


#endif/* _TEST_CMDC_BB_COMMON_H */

