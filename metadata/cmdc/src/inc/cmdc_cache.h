#ifndef _CMDC_CACHE_H
#define _CMDC_CACHE_H

#include "cmdc_api.h"
#include "system_common.h"
#include "systemlocator.h"
#include "cmdc_request.h"

typedef struct
{
    CMDC_API_Request_Handle         requestHandle;
    CMDC_API_Response_t             *response;
    CMDC_API_RetrievalListenerCb    callback;
    CMDC_API_UserTag                user_tag;
}Cmdc_CacheResponse_t;

SYSTEM_STATUS Cmdc_CacheInit(void);
SYSTEM_STATUS Cmdc_CacheTerm(void);
SYSTEM_STATUS Cmdc_CacheAdd(CMDC_API_Response_t *response, Cmdc_ClientRequest_t *request, uint8_t *lRequestURL);
SYSTEM_STATUS Cmdc_CacheClear(void);
SYSTEM_STATUS Cmdc_CacheSearch(SYSTEMLOCATOR_Handle parentClassificationId, CMDC_API_Response_t **response, CMDC_API_Boolean_Type_t *defaultFilter);
SYSTEM_STATUS Cmdc_CacheSearchByRequestURL(uint8_t *lRequestURL, CMDC_API_Response_t **response, CMDC_API_Boolean_Type_t *defaultFilter);

void Cmdc_CacheSendResponse(CMDC_API_Request_Handle         *requestHandle,
                                                            CMDC_API_Response_t             *cacheResponse,
                                                            CMDC_API_RetrievalListenerCb    callback,
                                                            CMDC_API_UserTag                user_tag);
SYSTEM_STATUS Cmdc_CacheClassificationHierarchyDefaultFilter(CMDC_API_Response_t **response);

#endif

