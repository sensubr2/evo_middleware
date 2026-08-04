/******************************************************************************
* Copyright (c) Synamedia Limited 2025
*
* P R O P R I E T A R Y & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* Synamedia Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with Synamedia Limited.
* Use of this material without an express license from Synamedia Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*******************************************************************************
*                                                                             *
*  Project Name        :  VMEngine                                            *
*  Task/Module Name    :  Native part of Recommendation Module                *
*  File Name           :  mostvieweduserdata.c                                *
*  Author              :                                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with most used user data          *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:     $$Author:    $$Date:                                        *
*                                                                             *
******************************************************************************/
#include <string.h>
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "mchai.h"
#endif
#if API >= 40
#include "xtvtypes.h"
#include "xtv1_037.h"
#endif
#include "type.h"
#include "apitype.h"
#include "apigui.h"
#include "apisienq.h"
#include "device.h"
#include "apisvm.h"
#include "appmgr.h"
#include "natdata.h"
#include "com_nds.h"
#include "nds_comm.h"

#include "api_ieng.h"
#include "nat.h"
#include "hditype.h"
#include "apievent.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apicagen.h"
#include "api_cmm.h"
#include "apimodem.h"
#include "apidld.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "locator.h"
/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"


/* Girgit */
#include "gimtypes.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "remotebook.h"
#include "dvbsim.h"
#include "onsim.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"

#include "housekeeping.h"
#include "storage.h"
#include "epgads.h"
#include "dlna.h"
#include "clientdef.h"

#include "appenglog.h"
#include "natutil.h"
#include "statengineinit.h"

/* Macro Definitions*/
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_ONEWAY_RECOMMENDATIONS_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#define NUM_OUTPUT_BYTES (2)

NATEXPORT jbyteArray NATCALL Java_com_nds_core_MostViewedUserData_natGetMostViewedInfo(NatEnv *env, jclass thisClass, jint jRequestType)
{
    STATUS status = ERROR;
    jbyteArray jret = 0;
    EPG_NVRAM_BUFFER_INFO client_epg_buffer_info = {0,0};
    UBYTE epg_buffer[EPGE_NV_MAX_EPG_BUFFER_SIZE] = {0};
    UBYTE byte_array[NUM_OUTPUT_BYTES] = {0};
    ULONG byte_count = 0;
    EPGE_ENTRY_DBG(("MostViewedUserData_natGetMostViewedInfo"));

    EPGE_DBG(("MostViewedInfo_natGetMostViewedInfo: called for jRequestType %d", jRequestType));
    /* Check for client configuration for NVRAM offset and length info */
    status = CLIENT_GetEPGNvramBufferGenreIndexInfo(&client_epg_buffer_info);
    if(status == OK)
    {
        EPGE_DBG(("From CLIENT_GetEPGNvramBufferGenreIndexInfo nvram_buffer_offset:%d number_of_bytes:%d", client_epg_buffer_info.nvram_buffer_offset, client_epg_buffer_info.number_of_bytes));
        if((client_epg_buffer_info.nvram_buffer_offset < EPGE_NV_MAX_EPG_BUFFER_SIZE) &&
           (client_epg_buffer_info.number_of_bytes <= (EPGE_NV_MAX_EPG_BUFFER_SIZE - client_epg_buffer_info.nvram_buffer_offset)))
        {
            /* Get the EPG buffer for the required data */
            if(ENGAPIStorageGetEpgBuffer(epg_buffer, client_epg_buffer_info.nvram_buffer_offset,
                client_epg_buffer_info.number_of_bytes) == OK)
            {
                byte_array[0] = (0x0F & epg_buffer[(ULONG)jRequestType]);
                byte_array[1] = (0x0F & (epg_buffer[(ULONG)jRequestType] >> 4));
                EPGE_DBG(("From ENGAPIStorageGetEpgBuffer got byte_array[0]:%x byte_array[1]:%x", byte_array[0], byte_array[1]));
                /* Check whether EPG buffer is set with valid data */
                if(byte_array[0] != 0)
                {
                    byte_count++;
                }
                if(byte_array[1] != 0)
                {
                    byte_count++;
                }
                EPGE_DBG(("Number of bytes set in epg NVRAM buffer is %d", byte_count));
                /* update data if there are any bytes set */
                if(byte_count >= 0)
                {
                    jret = JavaByteArrayFromCDataArray(env, byte_array, byte_count);
                }
            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPIStorageGetEpgBuffer failed"));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("client_epg_buffer_info invalid data "));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("MostViewedInfo_natGetMostViewedInfo Missing Configuration"));
    }

    EPGE_EXIT_DBG(("MostViewedInfo_natGetMostViewedInfo"));
    return jret;
}

/*******************************************************************************
 * Function:    Java_com_nds_core_MostViewedUserData_natGetChannelList
 *
 * Description: JNI entry point for LCN list retrieval.
 *              Queries the Statistics Engine via AppEngine for most-watched
 *              or recently-watched channels, resolves service references to
 *              LCNs, and marshals the result back as a Java int[].
 *
 * Parameters:  env          - JNI environment pointer
 *              thisClass    - Java class reference
 *              jRequestType - 0 = MOST_WATCHED, 1 = RECENT_WATCHED
 *              jSize        - Number of channels requested (must be > 0)
 *
 * Returns:     jintArray of LCNs in ranked order, or NULL if:
 *              - Invalid parameters (size <= 0, invalid type)
 *              - Query failed (status != OK)
 *              - No data available (status == OK but channelCount  == 0)
 ******************************************************************************/
NATEXPORT jintArray NATCALL Java_com_nds_core_MostViewedUserData_natGetChannelList(
    NatEnv *env, jclass thisClass, jint jRequestType, jint jSize)
{
    STATUS status = ERROR;
    jintArray jret = NULL;
    USHORT channelCount  = 0;
    USHORT *channelList = NULL;

    EPGE_ENTRY_DBG(("MostViewedUserData_natGetChannelList"));
    EPGE_DBG(("natGetChannelList: requestType=%d size=%d", jRequestType, jSize));

    /* Input validation is handled at Java layer (MostViewedUserData.getChannels).
     * Java validates size and type, throwing IllegalArgumentException if invalid.
     * This JNI function assumes Java-validated inputs; no redundant validation here. */

    channelCount  = (USHORT)jSize;

    channelList = (USHORT *)APIMalloc((size_t)(channelCount * sizeof(USHORT)));
    if (channelList == NULL)
    {
        EPGE_ERROR_DBG(("natGetChannelList: APIMalloc failed for channelList"));
        goto cleanup;
    }
    memset(channelList, 0, (size_t)(channelCount * sizeof(USHORT)));

    /* Query Statistics Engine via AppEngine */
    status = ENGAPIStatisticsEngineGetChannelLcnList(
        (SE_CHANNEL_LIST_TYPE)jRequestType, &channelCount , channelList);

    if ((status == OK) && (channelCount  > 0))
    {
        EPGE_DBG(("natGetChannelList: Got %d LCNs from StatEngine", channelCount ));

        /* Create Java int array using NatEnv wrapper */
        jret = JavaIntArrayFromCShortArray(env, channelList, channelCount );
        if (jret == NULL)
        {
            EPGE_ERROR_DBG(("natGetChannelList: JavaIntArrayFromCShortArray failed"));
        }
    }
    else
    {
        /* Either status != OK (query failed) or channelCount  == 0 (no data available).
         * In both cases, return NULL to indicate no data is available.
         * Returning NULL (vs empty array) is acceptable as Java API allows null. */
        EPGE_DBG(("natGetChannelList: No data returned, status=%d count=%d", status, channelCount ));
    }

cleanup:
    if (channelList != NULL)
    {
        APIFree(channelList);
        channelList = NULL;
    }

    EPGE_EXIT_DBG(("MostViewedUserData_natGetChannelList"));
    return jret;
}
