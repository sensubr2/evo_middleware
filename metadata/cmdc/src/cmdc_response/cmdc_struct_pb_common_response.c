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

#include <string.h>
#include <stdio.h>

#include "cmdc_api.h"
#include "cmdc_request.h"
#include "cmdc_struct_pb_common_response.h"
#include "cmdc_response.h"
#include "cmdc_resources.h"
#include "cmdc_internal.h"
#include "parser_api.h"

extern DIAG_LOG_uiSegmentId_t       cmdcDiagSegId;
extern MEMMAN_API_MemoryPoolHandle  *cmdcMemPoolHandle;

#define MAX_ERROR_ID 9U

const uint8_t *errorIdString[MAX_ERROR_ID] =
{
    (uint8_t *)"EGeneralError",
    (uint8_t *)"EBadRequest",
    (uint8_t *)"EDataCommsError",
    (uint8_t *)"EDataUnavailable",
    (uint8_t *)"EReedemCouponGeneralError", /*Presently not present in ICD*/
    (uint8_t *)"EOfferExpired",
    (uint8_t *)"EOfferAlreadyReserved",
    (uint8_t *)"EOfferAlreadyEntitled",
    (uint8_t *)"EServerBusy"
};

#define MAX_ERROR_SOURCE 7U

const uint8_t *errorSourceString[MAX_ERROR_SOURCE] =
{
    (uint8_t *)"CMDC",
    (uint8_t *)"TWC",
    (uint8_t *)"PENG",
    (uint8_t *)"RENG",
    (uint8_t *)"TRAXIS_WEB",
    (uint8_t *)"HEP",
    (uint8_t *)"UPM"
};

void initErrorResponse(CMDC_API_Error_Response_t *errorResponse)
{
    if (errorResponse != NULL)
    {
        errorResponse->errorId             = CMDC_API_ERROR_ID_UNDEF;
        errorResponse->errorSource         = CMDC_API_ERROR_SOURCE_UNDEF;
        errorResponse->num_of_description  = 0U;
        errorResponse->description         = NULL;
    }
}

void decode_header(const void *object, uint32_t *total)
{
    void *lObject = NULL;

    CMDC_FN_ENTRY("decode_header");

    lObject = extractObject(object, (char *)"header");
    if(lObject != NULL)
    {
        *total = extractInteger(lObject, (char *)"total");
    }

    CMDC_FN_EXIT(0);
}

SYSTEM_STATUS decode_Error_object(const void *object, CMDC_API_Error_Response_t *errorResponse, SYSTEMLANG_ISO639 lang)
{
    SYSTEM_STATUS lStatus  = CMDC_API_STATUS_OK;
    void          *lObject = NULL;
    uint8_t       *lStr = NULL;
    uint8_t       count;
    uint8_t       *errorDescription;
    uint32_t      lArraySize = 0U, i = 0U;
    void          *lArrayObj = NULL, *lObj = NULL;

    CMDC_FN_ENTRY("decode_Error_object");

    initErrorResponse(errorResponse);

    lObject = extractObject(object, (char *)"error");
    if(lObject != NULL)
    {
        lArrayObj = GetArray(lObject, "descriptions");
        lArraySize = (uint32_t)GetArraySize(lArrayObj);

        if (lArraySize > 0U)
        {
            errorResponse->num_of_description = lArraySize;
            errorResponse->description = (SYSTEMSTRING_Handle *)CMDC_MALLOC((size_t)lArraySize * sizeof(SYSTEMSTRING_Handle));
            if (errorResponse->description == NULL)
            {
                errorResponse->num_of_description = 0U;
                CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
                lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
            }
            else
            {
                memset(errorResponse->description, 0x0, (lArraySize * sizeof(SYSTEMSTRING_Handle)));

                for(i = 0U; i < lArraySize; i++)
                {
                    lObj = GetArrayItem(lArrayObj, i);
                    if(lObj)
                    {
                        errorDescription = (uint8_t *)extractString(lObj, NULL);
                        if(errorDescription != NULL)
                        {
                            if(SYSTEMSTRING_CreateLong(errorDescription, (uint16_t)strlen((char *)errorDescription), SYSTEMSTRING_ENCODING_UTF8, lang, true, &errorResponse->description[i]) != SYSTEMSTRING_STATUS_OK)
                            {
                                CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                            }
                        }
                        else
                        {
                            CMDC_LOG_WARN(("errorDescription is NULL"));
                        }
                    }
                }
            }
        }

        lStr = (uint8_t *)extractString(lObject, (char *)"id");
        if (lStr)
        {
            for (count = 0U; count < MAX_ERROR_ID; count++)
            {
                if (strcmp((char *)lStr, (char *)errorIdString[count]) == 0)
                {
                    errorResponse->errorId = (CMDC_API_Error_Id_t)count;
                    break;
                }
            }
        }

        lStr = (uint8_t *)extractString(lObject, (char *)"source");
        if (lStr)
        {
            for (count = 0U; count < MAX_ERROR_SOURCE; count++)
            {
                if (strcmp((char *)lStr, (char *)errorSourceString[count]) == 0)
                {
                    errorResponse->errorSource = (CMDC_API_Error_Source_t)count;
                    break;
                }
            }
        }
    }
    else
    {
        lStatus = CMDC_API_STATUS_FAILED;
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

void Free_Error_Response(const CMDC_API_Error_Response_t *error_response)
{
    uint32_t lCount;

    if(error_response->description != NULL)
    {
        for(lCount = 0U; lCount < error_response->num_of_description; lCount++)
        {
           (void)SYSTEMSTRING_Destroy(error_response->description[lCount]);
        }

        CMDC_FREE(error_response->description);
    }

}

SYSTEM_STATUS Cmdc_CreateSysLocHdlFromDvbTripletString(const uint8_t *string, SYSTEMLOCATOR_Handle *hdl)
{

    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;
    uint16_t onid = 0U, tsid = 0U, sid = 0U;
    if(CMDC_API_STATUS_OK == Cmdc_GetDvbTripletFromString(string,&onid, &tsid, &sid) )
    {
        if(CMDC_API_STATUS_OK == Cmdc_CreateSysLocHdlFromDvbTriplet(onid,
                                                                    tsid,
                                                                    sid,
                                                                    hdl) )

        {

            lStatus = CMDC_API_STATUS_OK;
        }

    }

    return lStatus;


}



SYSTEM_STATUS Cmdc_GetDvbTripletFromString(const uint8_t *string, uint16_t *onid, uint16_t *tsid, uint16_t *sid)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_GetDvbTripletFromString");

    if((string == NULL) || (onid == NULL) || (tsid == NULL) || (sid == NULL))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if(3 != sscanf((char *)string, "dvb://%hx.%hx.%hx", onid, tsid, sid))
        {
            CMDC_LOG_WARN(("Invalid format string passed"));
        }
        else
        {
            /*success*/
            lStatus = CMDC_API_STATUS_OK;
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS Cmdc_CreateSysLocHdlFromDvbTriplet(uint16_t onid, uint16_t tsid, uint16_t sid, SYSTEMLOCATOR_Handle *hdl)
{
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_FAILED;
    uint16_t        lNetworkId = 0U;

    CMDC_FN_ENTRY("Cmdc_CreateSysLocHdlFromDvbTriplet");

    CMDC_getNetworkId(&lNetworkId);

    if (hdl == NULL)
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_DVB, SYSTEMLOCATOR_TYPE_SERVICE, hdl) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetIntegerProperty(*hdl, SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID, (uint32_t)lNetworkId) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_LOG_ERROR(("SYSTEMLOCATOR_SetIntegerProperty failed"));
    }
    else if (SYSTEMLOCATOR_SetIntegerProperty(*hdl, SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID, (uint32_t)onid) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_LOG_ERROR(("SYSTEMLOCATOR_SetIntegerProperty failed"));
    }
    else if (SYSTEMLOCATOR_SetIntegerProperty(*hdl, SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID, (uint32_t)tsid) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_LOG_ERROR(("SYSTEMLOCATOR_SetIntegerProperty failed"));
    }
    else if (SYSTEMLOCATOR_SetIntegerProperty(*hdl, SYSTEMLOCATOR_PROPID_I_SERVICE_ID, (uint32_t)sid) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_LOG_ERROR(("SYSTEMLOCATOR_SetIntegerProperty failed"));
    }
    else
    {
        lStatus  = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


SYSTEM_STATUS Cmdc_GetDvbQuadrupletFromString(const uint8_t *string, uint16_t *onid, uint16_t *tsid, uint16_t *sid, uint16_t *evtid)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_GetDvbQuadrupletFromString");

    if((string == NULL) || (onid == NULL) || (tsid == NULL) || (sid == NULL) || (evtid == NULL))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else
    {

        if(4 != sscanf((char *)string, "dvb://%hx.%hx.%hx.%hx", onid, tsid, sid, evtid))
        {
            CMDC_LOG_ERROR(("Invalid format string passed"));
        }
        else
        {
            /*success*/
            lStatus = CMDC_API_STATUS_OK;
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


SYSTEM_STATUS Cmdc_CreateSysLocHdlFromDvbQuadruplet(SYSTEMLOCATOR_Type locatorType, uint16_t onid, uint16_t tsid, uint16_t sid, uint16_t evtid, SYSTEMLOCATOR_Handle *hdl)
{
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_CreateSysLocHdlFromDvbQuadruplet");

    if(hdl == NULL)
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if(SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_DVB, locatorType, hdl) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if(SYSTEMLOCATOR_SetIntegerProperty(*hdl, SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID, (uint32_t)onid) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_LOG_ERROR(("SYSTEMLOCATOR_SetIntegerProperty failed"));
    }
    else if(SYSTEMLOCATOR_SetIntegerProperty(*hdl, SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID, (uint32_t)tsid) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_LOG_ERROR(("SYSTEMLOCATOR_SetIntegerProperty failed"));
    }
    else if(SYSTEMLOCATOR_SetIntegerProperty(*hdl, SYSTEMLOCATOR_PROPID_I_SERVICE_ID, (uint32_t)sid) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_LOG_ERROR(("SYSTEMLOCATOR_SetIntegerProperty failed"));
    }
    else if(SYSTEMLOCATOR_SetIntegerProperty(*hdl, SYSTEMLOCATOR_PROPID_I_EVENT_ID, (uint32_t)evtid) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_LOG_ERROR(("SYSTEMLOCATOR_SetIntegerProperty failed"));
    }
    else
    {
        lStatus = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

#ifdef EVOLUTION_CMCF_MUTEX_INIT_USED /*ULive01270895*/

SYSTEM_STATUS Cmdc_GetDvbQuadrupletFromStringDec(const uint8_t *string, uint16_t *onid, uint16_t *tsid, uint16_t *sid, uint16_t *evtid)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_GetDvbQuadrupletFromStringDec");

    if((string == NULL) || (onid == NULL) || (tsid == NULL) || (sid == NULL) || (evtid == NULL))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if(sscanf((char *)string, "dvb://%hu.%hu.%hu.%hu", onid, tsid, sid, evtid) != 4)
        {
            CMDC_LOG_ERROR(("Invalid format string passed"));
        }
        else
        {
            /*success*/
            lStatus = CMDC_API_STATUS_OK;
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

/* On Evolution, DVB Quad is a Decimal String */ /*ULive01296449*/
/*For contentId and instanceID it is encoded as decimal whereas for channel it is hexadecimal */

SYSTEM_STATUS Cmdc_CreateSysLocHdlFromDvbQuadrupletString(const uint8_t *string, SYSTEMLOCATOR_Handle *hdl)
{


    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;
    uint16_t onid = 0U, tsid = 0U, sid = 0U, evid = 0U;


    if(CMDC_API_STATUS_OK == Cmdc_GetDvbQuadrupletFromStringDec(string,&onid, &tsid, &sid, &evid) )
    {

        if(CMDC_API_STATUS_OK == Cmdc_CreateSysLocHdlFromDvbQuadruplet(SYSTEMLOCATOR_TYPE_PROGRAMME,
                                                                       onid,
                                                                       tsid,
                                                                       sid,
                                                                       evid,
                                                                       hdl) )

        {

            lStatus = CMDC_API_STATUS_OK;
        }

    }

    return lStatus;


}


#else

/* On Fusion, DVB Quad is a Hex String */

SYSTEM_STATUS Cmdc_CreateSysLocHdlFromDvbQuadrupletString(const uint8_t *string, SYSTEMLOCATOR_Handle *hdl)
{


    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;
    uint16_t onid = 0U, tsid = 0U, sid = 0U, evid = 0U;


    if(CMDC_API_STATUS_OK == Cmdc_GetDvbQuadrupletFromString(string,&onid, &tsid, &sid, &evid) )
    {

        if(CMDC_API_STATUS_OK == Cmdc_CreateSysLocHdlFromDvbQuadruplet(SYSTEMLOCATOR_TYPE_PROGRAMME,
                                                                       onid,
                                                                       tsid,
                                                                       sid,
                                                                       evid,
                                                                       hdl) )

        {

            lStatus = CMDC_API_STATUS_OK;
        }

    }

    return lStatus;


}


#endif

