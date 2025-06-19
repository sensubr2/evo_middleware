/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Application Utility information module              *
*  File Name           :  videoguardserver.c                                 *
*  Author              :  Stephen Dan                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  VideoGuard IPC server module                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  ---------------------------------------------------------------------------*
*  $Revision:   1.00  $$Author:     $$Date:                                   *
*                                                                             *
*******************************************************************************/

#include "type.h"
#include "hditype.h"
#include "device.h"
#include <nds/xstd.h>
#include "xtv1_037.h"

#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apinvram.h"
#include "apievent.h"
#include "apiinit.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apimodem.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "apiipc.h"
#include "locator.h"

#include "appbase.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine */
#include "parental.h"
#include "videoguard.h"

#include "appengrpc.h"
#include "videoguardserver.h"
#include "appengrpcserver.h"

#if(defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
    #define EPGE_ENTRY_DBG(params)
    #define EPGE_EXIT_DBG(params)
#else
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
    #define EPGE_ENTRY_DBG(params)
    #define EPGE_EXIT_DBG(params)
#endif

/* Current over air msg text buffer */
static UBYTE f_over_air_ca_msg_ipc[APP_CA_MSG_TEXT_MAX_SIZE];

static void NotifyCAStatusToClient(_in_ USHORT notification_type, _in_ LOCATOR* locator,
                                                           _in_ USHORT purchase_status);

static void NotifyCASystemToClient(_in_ ULONG ca_system_status);

static void NotifyProximityEnforcementToClient(_in_ ULONG notify_event);


/**************************Global Functions**************************/

SYSTEM_STATUS ENGAPIVideoguardGetCardStatus_Stub(uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg)
{
    uint32_t msg_len     = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status    = ERROR;
    UBYTE card_Status    = 0;

    EPGE_ENTRY_DBG(("ENGAPIVideoguardGetCardStatus_Stub"));

    api_status = ENGAPIVideoguardGetCardStatus(&card_Status);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint8();

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint8(msg, card_Status);

    EPGE_EXIT_DBG(("ENGAPIVideoguardGetCardStatus_Stub"));
    return status;
}

SYSTEM_STATUS ENGAPIVideoguardGetCAStatus_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg)
{
    uint32_t msg_len                = 0u;
    SYSTEM_STATUS status            = SERIALIZE_FAILURE;
    STATUS api_status               = ERROR;
    VIDEOGUARD_CA_STATUS ca_status  = {0};
    CONTEXT_ID context_id           = CONTEXT_ID_INVALID;

    EPGE_ENTRY_DBG(("ENGAPIVideoguardGetCAStatus_Stub"));

    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, (uint16_t *)&context_id);

    api_status = ENGAPIVideoguardGetCAStatus(context_id, &ca_status);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(VIDEOGUARD_CA_STATUS);

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg, (uint8_t*)&ca_status,
                                    sizeof(VIDEOGUARD_CA_STATUS));

    EPGE_EXIT_DBG(("ENGAPIVideoguardGetCAStatus_Stub"));
    return status;
}

SYSTEM_STATUS ENGAPIVideoguardGetCARegionBlockProperty_Stub(uint32_t msg_id,
                                                            uint8_t *pl,
                                                            uint32_t pl_sz,
                                                            IPCUtil_Message *msg)
{
    uint32_t msg_len         = 0u;
    SYSTEM_STATUS status     = SERIALIZE_FAILURE;
    STATUS api_status        = ERROR;
    UBYTE region_block_count = 0;
    UBYTE region_block_size  = 0;

    EPGE_ENTRY_DBG(("ENGAPIVideoguardGetCARegionBlockProperty_Stub"));

    api_status = ENGAPIVideoguardGetCARegionBlockProperty(&region_block_count,
                                                          &region_block_size);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint8();
    msg_len += IPCUtil_SizeofUint8();

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint8(msg, region_block_count);
    status |= IPCUtil_SerializeUint8(msg, region_block_size);

    EPGE_EXIT_DBG(("ENGAPIVideoguardGetCARegionBlockProperty_Stub"));
    return status;
}

SYSTEM_STATUS ENGAPIVideoguardReadCARegionBlockEx_Stub(uint32_t msg_id,
                                                     uint8_t *pl,
                                                     uint32_t pl_sz,
                                                     IPCUtil_Message *msg)
{
    uint32_t msg_len         = 0u;
    SYSTEM_STATUS status     = SERIALIZE_FAILURE;
    STATUS api_status        = ERROR;
    UBYTE* region_data_block = NULL;
    UBYTE region_block_index = 0;
    UBYTE region_block_size  = 0;

    EPGE_ENTRY_DBG(("ENGAPIVideoguardReadCARegionBlock_Stub"));

    pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, (uint8_t *)&region_block_index);
    pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, (uint8_t *)&region_block_size);

    if (region_block_size > 0)
    {
        region_data_block = (UBYTE*)APIMalloc(region_block_size);

        if (region_data_block != NULL)
        {
            api_status = ENGAPIVideoguardReadCARegionBlock(region_block_index,
                                                           region_data_block);

            msg_len += IPCUtil_SizeofUint32();
            msg_len += region_block_size * IPCUtil_SizeofUint8();			
            IPCUtil_AllocateMessage(msg, msg_len, 0);

            status = IPCUtil_SerializeUint32(msg, api_status);
            status |= IPCUtil_SerializeData(msg, (uint8_t *)region_data_block,
                                            region_block_size);
            APIFree(region_data_block);
        }
        else
        {
            EPGE_ERROR_DBG(("Memory Allocation failed !!!"));
            status = APPENGRPC_FillReturnStatus(msg, ERROR);
        }
    }
    else
    {
        EPGE_ERROR_DBG(("region_block_size is invalid !!!"));
        status = APPENGRPC_FillReturnStatus(msg, ERROR);
    }

    EPGE_EXIT_DBG(("ENGAPIVideoguardReadCARegionBlock_Stub"));
    return status;
}

SYSTEM_STATUS ENGAPIVideoguardGetCASystemId_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SERIALIZE_OK;

    uint32_t msg_len    = 0u;
    STATUS api_status   = ERROR;
    USHORT ca_system_id      = 0;

    api_status = ENGAPIVideoguardGetCASystemId(&ca_system_id);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(USHORT);
    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
	if(OK == api_status)
	{
    	status |= IPCUtil_SerializeUint16(msg, ca_system_id);
	}

    return status;
}

SYSTEM_STATUS ENGAPIVideoguardGetCountryAndRegion_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SERIALIZE_OK;

    uint32_t msg_len    = 0u;
    STATUS api_status   = ERROR;

	COUNTRY_CODE country_code;
	UBYTE	region_id = 0;

    api_status = ENGAPIVideoguardGetCountryAndRegion(&country_code, &region_id);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(COUNTRY_CODE);
	msg_len += sizeof(UBYTE);
    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
	if(OK == api_status)
	{
		status |= IPCUtil_SerializeData(msg, &country_code, sizeof(COUNTRY_CODE));
		status |= IPCUtil_SerializeUint8(msg, region_id);
	}

    return status;
}

SYSTEM_STATUS ENGAPIVideoguardGetSubscriberId_stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg)
{
    uint32_t msg_len     = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status    = OK;
    uint16_t  subscriberId = {0};

    EPGE_ENTRY_DBG(("ENGAPIVideoguardGetSubscriberId_stub"));

    subscriberId = ENGAPIVideoguardGetSubscriberId();
    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(uint16_t);

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status = IPCUtil_SerializeUint16(msg, subscriberId);  
    return status;
}

SYSTEM_STATUS ENGAPIVideoguardGetCAMessageTextFromCAMessageNumber_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SERIALIZE_OK;
    uint32_t msg_len    = 0u;
    STATUS api_status   = OK;

    ULONG  msg_number;
    UBYTE* message = f_over_air_ca_msg_ipc;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&msg_number);

    api_status = ENGAPIVideoguardGetCAMessageTextFromCAMessageNumber(msg_number, message);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += APP_CA_MSG_TEXT_MAX_SIZE;

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32( msg, api_status );
    if(OK == api_status)
    {
        status |= IPCUtil_SerializeData( msg, message, APP_CA_MSG_TEXT_MAX_SIZE);
    }

    return status;

}

SYSTEM_STATUS ENGAPIVideoguardGetBouquetID_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SERIALIZE_OK;

    uint32_t msg_len    = 0u;
    STATUS api_status   = ERROR;
    USHORT bouquet_id = 0;

    api_status = VIDEOGUARD_GetBouquetID(&bouquet_id);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(USHORT);
    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
	if(OK == api_status)
	{
    	status |= IPCUtil_SerializeUint16(msg, bouquet_id);
	}

    return status;
}


SYSTEM_STATUS ENGAPIVideoguardRegisterCAStatusHandler_Stub(BOOLEAN reg,
                                                        uint8_t *pl,
                                                        uint32_t pl_sz,
                                                        IPCUtil_Message *msg)
{
    if(TRUE == reg)
    {
        ENGAPIVideoguardRegisterCAStatusHandler(NotifyCAStatusToClient);
    }
    else
    {
        ENGAPIVideoguardRegisterCAStatusHandler(NULL);
    }

    return SYSTEM_STATUS_OK;
}



static void NotifyCAStatusToClient(_in_ USHORT notification_type, _in_ LOCATOR* locator,
                                                           _in_ USHORT purchase_status)
{
    uint32_t msg_len = 0u;
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint16();
    msg_len += IPCUtil_SizeofUint16();

    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    stat = IPCUtil_SerializeUint32(&msg, EPGE_EVENT_ID_CA_STATUS);
    stat |= IPCUtil_SerializeUint16(&msg, notification_type);
    stat |= IPCUtil_SerializeUint16(&msg, purchase_status);

    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_NOTIFY_EVENT;
        APPENGRPCSERVER_SendMsgToClient(IPC_MSG_TYPE_ASYNC, &msg);
    }

    IPCUtil_FreeMessage(&msg);
}


SYSTEM_STATUS ENGAPIVideoguardRegisterCASystemHandler_Stub(BOOLEAN reg,
                                                        uint8_t *pl,
                                                        uint32_t pl_sz,
                                                        IPCUtil_Message *msg)
{
    if(TRUE == reg)
    {
        ENGAPIVideoguardRegisterCASystemHandler(NotifyCASystemToClient);
    }
    else
    {
        ENGAPIVideoguardRegisterCASystemHandler(NULL);
    }

    return SYSTEM_STATUS_OK;
}

SYSTEM_STATUS ENGAPIVideoguardOverrideParentalRating_Stub(uint32_t msg_id,
                                                     uint8_t *pl,
                                                     uint32_t pl_sz,
                                                     IPCUtil_Message *msg)
{
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;

    if (TRUE != ENGAPIVideoguardOverrideParentalRating())
    {
        sys_status = SYSTEM_STATUS_NOT_OK;
        EPGE_ERROR_DBG(("ENGAPIVideoguardOverrideParentalRating failed !!!"));
    }

    return sys_status;
}

static void NotifyCASystemToClient(_in_ ULONG ca_system_status)
{
    uint32_t msg_len = 0u;
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();

    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    stat = IPCUtil_SerializeUint32(&msg, EPGE_EVENT_ID_CA_SYSTEM);
    stat |= IPCUtil_SerializeUint32(&msg, ca_system_status);

    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_NOTIFY_EVENT;
        APPENGRPCSERVER_SendMsgToClient(IPC_MSG_TYPE_ASYNC, &msg);
    }

    IPCUtil_FreeMessage(&msg);
}

SYSTEM_STATUS ENGAPIVideoguardRegisterProximityEnforcementHandler_Stub(BOOLEAN reg,
                                                        uint8_t *pl,
                                                        uint32_t pl_sz,
                                                        IPCUtil_Message *msg)
{
    if(TRUE == reg)
    {
        ENGAPIVideoguardRegistertProximityEnforcementHandler(NotifyProximityEnforcementToClient);
    }
    else
    {
        ENGAPIVideoguardRegistertProximityEnforcementHandler(NULL);
    }

    return SYSTEM_STATUS_OK;
}

static void NotifyProximityEnforcementToClient(_in_ ULONG notify_event)
{
    uint32_t msg_len = 0u;
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();

    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    stat = IPCUtil_SerializeUint32(&msg, EPGE_EVENT_ID_PROXIMITY_ENFORCEMENT);
    stat |= IPCUtil_SerializeUint32(&msg, notify_event);

    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_NOTIFY_EVENT;
        APPENGRPCSERVER_SendMsgToClient(IPC_MSG_TYPE_ASYNC, &msg);
    }

    IPCUtil_FreeMessage(&msg);
}


