/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

    Description:
    This module provides all the functions necessary for handling
    the type, length, value (TLV) data format in the SSM.


    Change History

    Date        Author      Description
    12/03/06    A. Bolt     Initial File
    29/03/06    N.Garbett   Added SSM_TLV_ExtractData function

*************************************************************************/

#include <stdlib.h>
#include <stdint.h> /* definition of uint8_t, uint16_t, uint32_t... */
#include <string.h>
#include <arpa/inet.h> /* for htons, htonl, ntohs, ntohl */
#include "ssm_api.h"
#include "ssm_CommonPrivateHeader.h"
#include "ssm_api_componentrecord.h"
#include "ssm_api_searchcriteria.h"
#include "ssm_api_search.h"
#include "ssm_tlv.h"
#include "diag_log.h"
#include "ssm_debug.h"

#ifdef SSM_MEMWATCH
#include "memwatch.h"
#include "memwatch_memman_fake.h"
#endif

/* ######################################## STATIC FUNCTIONS ######################### */

/* ######################################## LOCAL FUNCTIONS ########################## */

/** @brief Adds TLV structure in a block of data
    @param[in] tlv TLV
    @param[in] data Block of data to place TLV in
    @return uint8_t New pointer location in data block

    Adds a TLV into the data block and returns the new pointer
*/
uint8_t * SSM_TLV_Encode(const SSM_TLV_STRUCT * tlv, uint8_t * data)
{
    uint8_t * pLocalData = NULL;
    uint16_t tlvType;
    uint16_t tlvLength;

    SSM_COMMON_DBG_FN_ENTRY(("SSM_TLV_Encode"));

    if ((data != NULL) && (tlv != NULL))
    {
        pLocalData = data;

        tlvType = htons((uint16_t) tlv->type);
        tlvLength = htons(tlv->length);

        memcpy(pLocalData, &tlvType, sizeof(uint16_t));
        pLocalData += sizeof(uint16_t);

        memcpy(pLocalData, &tlvLength, sizeof(uint16_t));
        pLocalData += sizeof(uint16_t);

        memcpy(pLocalData, tlv->dataPtr, (size_t)tlv->length);
        pLocalData += tlv->length;
    }
    else
    {
        SSM_COMMON_DBG_ERROR(("NULL argument"));
    }

    SSM_COMMON_DBG_FN_EXIT(0);

    return pLocalData;
}

/** @brief Extracts a TLV from a block of data
    @param[in] data Block of data to place TLV in
    @param[in,out] tlv TLV
    @return uint8_t New pointer location in data block
*/
uint8_t * SSM_TLV_Decode(uint8_t * data, SSM_TLV_STRUCT * tlv)
{
    uint8_t * localData = NULL;
    SSM_TLV_MESSAGE_TYPE type;
    uint16_t length;
    uint16_t serType;
    uint16_t serLength;

    SSM_COMMON_DBG_FN_ENTRY(("SSM_TLV_Decode"));

    if ((data != NULL) && (tlv != NULL))
    {
        localData = data;

        memcpy(&serType, localData, sizeof(uint16_t));
        localData += sizeof(uint16_t);

        memcpy(&serLength, localData, sizeof(uint16_t));
        localData += sizeof(uint16_t);

        type = (SSM_TLV_MESSAGE_TYPE) ntohs(serType);
        length = ntohs(serLength);

        if (type < SSM_TLV_MAX_MESSAGE_TYPES)
        {
            tlv->type = (SSM_TLV_MESSAGE_TYPE)type;
            tlv->length = length;
            tlv->dataPtr = localData;
            localData += length;
        }
        else
        {
            SSM_COMMON_DBG_ERROR(("Bad tlv type = %d", type));
            localData = NULL;
        }
    }
    else
    {
        SSM_COMMON_DBG_ERROR(("bad input pointers PData = %X pTLV = %X", data, tlv));
    }

    SSM_COMMON_DBG_FN_EXIT(0);

    return localData;
}


/** @brief Decodes the message received given a decoded TLV structure
    @param[in] TLVPtr points at a TLV returned from a TLV_Decode function
    @param[out] outBufferPtr pointer to output buffer where message will be decoded
    @return SSM_STATUS_OK or SSM_STATUS_TLV_DECODE_ERROR
*/
SYSTEM_STATUS SSM_TLV_ExtractData(const SSM_TLV_STRUCT * tlv, uint8_t * outBufferPtr)
{
    SYSTEM_STATUS status= SSM_STATUS_OK;

    SSM_COMMON_DBG_FN_ENTRY(("SSM_TLV_ExtractData"));

    if (outBufferPtr == NULL)
    {
        SSM_COMMON_DBG_ERROR(("outBufferPtr = NULL!"));
        status = SSM_STATUS_TLV_DECODE_ERROR;
    }
    else if (tlv == NULL)
    {
        SSM_COMMON_DBG_ERROR(("tlv = NULL!"));
        status = SSM_STATUS_TLV_DECODE_ERROR;
    }
    else if (tlv->dataPtr == NULL)
    {
        SSM_COMMON_DBG_ERROR(("tlv->dataPtr = NULL!"));
        status = SSM_STATUS_TLV_DECODE_ERROR;
    }
    else
    {
        memcpy( outBufferPtr,(const char *)tlv->dataPtr, (size_t)tlv->length);
    }

    SSM_COMMON_DBG_FN_EXIT(status);

    return status;
}


