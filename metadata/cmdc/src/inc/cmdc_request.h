/*
   Copyright (c) NDS Limited 2006

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/
#ifndef _CMDC_REQUEST_H
#define _CMDC_REQUEST_H

#include <http_api.h>
#include <http_api_async.h>

#include "cmdc_api.h"
#include "cmdc_internal.h"
#include "system_common.h"

typedef struct
{
    SYSTEMLANG_ISO639                   lang;
    SYSTEMLOCATOR_Type                  locatorType;
    CMDC_API_Content_Size_t             contentSize;
    CMDC_API_Product_Retrieval_Type_t   productRetrievalType;
    CMDC_API_Recommend_Key_Type_t       recommendRespKeyType;
}Cmdc_Request_Params_t;


#define CMDC_MAX_SYSLOC_STRING_SIZE         128U

typedef enum
{
    CMDC_HTTP_REQUEST_METHOD_UNDEFINED = -1,
    CMDC_HTTP_REQUEST_METHOD_GET,
    CMDC_HTTP_REQUEST_METHOD_POST,
    CMDC_HTTP_REQUEST_METHOD_LAST_VALUE
}Cmdc_Http_Request_Method_t;


typedef struct
{
    CMDC_API_Retrieval_Type_t       requestType;
    CMDC_API_RetrievalListenerCb    clientCB;
    CMDC_API_Request_Handle         requestHandle;
    HTTP_API_ASYNC_Handle_t         *queueHandle;
    HTTP_API_Handle_t               *sessionHandle;
    Cmdc_Request_Params_t           requestParams;
    Cmdc_Http_Request_Method_t      httpRequestMethod;
    CMDC_API_UserTag                userTag;
    CMDC_API_Boolean_Type_t         defaultFilter; /* Used for CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY */
    int16_t                         expanded; /* Used for CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY */
}Cmdc_ClientRequest_t;

typedef struct
{
    CMDC_API_Request_Handle         lRequestHdl;
    CMDC_ClientRegister_Handle      registeredClientHdl;
    Cmdc_ClientRequest_t            *clientRequest;
    HTTP_API_Handle_t               *httpSessionHdl;
    CMDC_API_Retrieval_Type_t       requestType;
    uint8_t                         *lRequestURL;
    SYSTEMTIME_TIMEDATE             executionTime;
}Cmdc_ClientDelayedRequest_t;

typedef void (*Initialize_Request)(void *request);

SYSTEM_STATUS Cmdc_GetRecommendRequestParams(CMDC_API_Content_Recommendation_Request_t *request, Cmdc_Request_Params_t *requestParams);

SYSTEM_STATUS Cmdc_FormRequestURL(CMDC_API_Retrieval_Type_t requestType, const void *request, uint8_t *requestURL);
void          Cmdc_GetHttpRequestMethod(CMDC_API_Retrieval_Type_t requestType, Cmdc_Http_Request_Method_t *httpRequestMethod);

SYSTEM_STATUS Cmdc_GetUrlForContentDetailRequest(const CMDC_API_Content_Detail_Request_t *request, uint8_t *url);
SYSTEM_STATUS Cmdc_GetUrlForContentSearchRequest(const CMDC_API_Content_Search_Request_t *request, uint8_t *url);
SYSTEM_STATUS Cmdc_GetUrlForContentSuggestionRequest(const CMDC_API_Content_Suggestion_Request_t *request, uint8_t *url);
SYSTEM_STATUS Cmdc_GetUrlForContentPrefRecommendationReq(CMDC_API_Recommend_Content_By_Preference_Request_t *request, uint8_t *url);
SYSTEM_STATUS Cmdc_GetUrlForContentContextRecommendationReq(CMDC_API_Recommend_Content_By_Context_Request_t *request, uint8_t *url);
SYSTEM_STATUS Cmdc_GetUrlForContentProductListReq(const CMDC_API_Content_Product_List_Request_t *request, uint8_t *url);

SYSTEM_STATUS Cmdc_GetUrlForContentRatingRequest(const CMDC_API_Content_Rating_Request_t*request, uint8_t *url);
SYSTEM_STATUS Cmdc_GetUrlForRedeemCouponRequest(const CMDC_API_Redeem_Coupon_Request_t *request, uint8_t *url);
SYSTEM_STATUS Cmdc_GetUrlForGetMessageRequest(const CMDC_API_Get_Message_Request_t *request, uint8_t *url);
SYSTEM_STATUS Cmdc_FormUrlForContentListRequest(const CMDC_API_Content_List_Request_t *request, uint8_t *url);
SYSTEM_STATUS Cmdc_FormUrlForProductDetailRequest(const CMDC_API_Product_Detail_Request_t *request, uint8_t *url);
SYSTEM_STATUS Cmdc_FormUrlForPurchaseProductRequest(const CMDC_API_Purchase_Product_Request_t *request, uint8_t *url);
SYSTEM_STATUS Cmdc_GetUrlForReserveProductReq(const CMDC_API_Reserve_Product_Request_t *request, uint8_t *url);

SYSTEM_STATUS Cmdc_GetUrlForContentGroupReq(const CMDC_API_Content_Group_Member_Request_t *request, uint8_t *url);
SYSTEM_STATUS Cmdc_GetUrlForContentNextGroupMemberRequest(const CMDC_API_Content_Next_Group_Member_Request_t *request, uint8_t *url);
SYSTEM_STATUS Cmdc_GetUrlForContentBookMarkReq(const CMDC_API_Content_Bookmark_Request_t*request, uint8_t *url);

SYSTEM_STATUS Cmdc_AppendSysStringToUrl(SYSTEMSTRING_Handle sysStrHandle, const uint8_t *preStr, uint8_t *url);
SYSTEM_STATUS Cmdc_AppendSysLocStringToUrl(SYSTEMLOCATOR_Handle sysLocHandle, SYSTEMLOCATOR_Propid property_id, const uint8_t *preStr, uint8_t *url);
SYSTEM_STATUS Cmdc_GetChannelStrFromLocator(const SYSTEMLOCATOR_Handle *channels, uint32_t number_of_channels, uint8_t **string);


SYSTEM_STATUS Cmdc_FormClientId(SYSTEMSTRING_Handle profileId, uint8_t *clientId, uint32_t maxLength);
SYSTEM_STATUS Cmdc_GetChannelStrFromLocator(const SYSTEMLOCATOR_Handle *channels, uint32_t number_of_channels,
                                            uint8_t **string);

SYSTEM_STATUS Cmdc_FormUrlForProductContentListRequest(const CMDC_API_Product_Content_List_Request_t *request, uint8_t *url);

SYSTEM_STATUS Cmdc_ClientRequestHandleDestroy(CMDC_API_Request_Handle requestHdl);

int32_t Cmdc_RequestListCompareHttpSessionHdl(const void *node, const void * value);
SYSTEM_STATUS Cmdc_CancelClientRequest(CMDC_API_Request_Handle request_handle,
                                       CMDC_ClientRegister_Handle client_registered_handle);
void* Cmdc_DelayedRequestThreadLegacy(void* args);

#endif /* _CMDC_REQUEST_H */
