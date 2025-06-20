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
*  File Name           :  videoguardclient.c                                 *
*  Author              :  Stephen Dan                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Videoguard IPC client module                      *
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
#include "appbase.h"
#include "apiipc.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine */
#include "parental.h"
#include "videoguard.h"

#include "appengrpc.h"
#include "appengrpcclient.h"
#include "applistener.h"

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

/*********************** Declaration**********************************/
STATUS ENGAPIVideoguardReadCARegionBlockEx(UBYTE region_block_index,
                                         UBYTE* region_data_block,
                                         UBYTE region_block_size);
void ENGAPIVideoguardClient_CAStatusHandlerStub(void *payload, void *clbk_fp);

void ENGAPIVideoguardClient_CASystemHandlerStub(void *payload, void *clbk_fp);

/*********************** Definition**********************************/

STATUS ENGAPIVideoguardGetCardStatus(UBYTE* card_status)
{
    IPCUtil_Message msg  = {0};
    uint32_t msg_out_len = 0;
    const uint8_t *args  = NULL;
    STATUS status        = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIVideoguardGetCardStatus"));

    if (NULL != card_status)
    {
        msg_out_len += IPCUtil_SizeofUint8();

        IPCUtil_AllocateMessage(&msg, 0, msg_out_len);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_CARD_STATUS;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint8(args, card_status);
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_EXIT_DBG(("ENGAPIVideoguardGetCardStatus"));
    return status;
}

STATUS ENGAPIVideoguardGetCAStatus(_in_ CONTEXT_ID context_id,
                                   _in_ VIDEOGUARD_CA_STATUS* ca_status)
{
    SYSTEM_STATUS stat   = SERIALIZE_FAILURE;
    IPCUtil_Message msg  = {0};
    uint32_t msg_len     = 0u;
    uint32_t msg_out_len = 0;
    const uint8_t *args  = NULL;
    STATUS status        = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIVideoguardGetCAStatus"));

    if (NULL != ca_status)
    {
        msg_len += IPCUtil_SizeofUint16();
        msg_out_len += sizeof(VIDEOGUARD_CA_STATUS);

        IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);

        stat = IPCUtil_SerializeUint16(&msg, context_id);
        if (SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_CA_STATUS;

            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

            if (OK == status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeSerializeData(args, (uint8_t*)ca_status,
                                               sizeof(VIDEOGUARD_CA_STATUS));
            }
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_EXIT_DBG(("ENGAPIVideoguardGetCAStatus"));
    return status;
}

STATUS ENGAPIVideoguardGetCARegionBlockProperty(UBYTE* region_block_count,
                                                UBYTE* region_block_size)
{
    IPCUtil_Message msg  = {0};
    uint32_t msg_out_len = 0;
    const uint8_t *args  = NULL;
    STATUS status        = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIVideoguardGetCARegionBlockProperty"));

    if ((NULL != region_block_count) && (NULL != region_block_size))
    {
        msg_out_len += IPCUtil_SizeofUint8();
        msg_out_len += IPCUtil_SizeofUint8();

        IPCUtil_AllocateMessage(&msg, 0, msg_out_len);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_CA_REGION_BLOCK_PROPERTY;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint8(args, region_block_count);
            args = IPCUtil_DeserializeUint8(args, region_block_size);
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_EXIT_DBG(("ENGAPIVideoguardGetCARegionBlockProperty"));
    return status;
}

STATUS ENGAPIVideoguardReadCARegionBlockEx(UBYTE region_block_index,
                                         UBYTE* region_data_block,
                                         UBYTE region_block_size)
{
    SYSTEM_STATUS stat   = SERIALIZE_FAILURE;
    IPCUtil_Message msg  = {0};
    uint32_t msg_len     = 0u;
    uint32_t msg_out_len = 0;
    const uint8_t *args  = NULL;
    STATUS status        = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIVideoguardReadCARegionBlockEx"));

    if (NULL != region_data_block)
    {
        msg_len += IPCUtil_SizeofUint8();
        msg_len += IPCUtil_SizeofUint8();
        msg_out_len += region_block_size;

        IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);

        stat = IPCUtil_SerializeUint8(&msg, region_block_index);
        stat |= IPCUtil_SerializeUint8(&msg, region_block_size);
        if (SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_READ_CA_REGION_BLOCK;

            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

            if (OK == status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeSerializeData(args, (uint8_t *)region_data_block,
                                               region_block_size);
            }
        }
        IPCUtil_FreeMessage(&msg);
    }

    EPGE_EXIT_DBG(("ENGAPIVideoguardReadCARegionBlockEx"));
    return status;
}

STATUS ENGAPIVideoguardGetCASystemId(_out_ USHORT* arg_ca_system_id)
{       
    IPCUtil_Message msg     = {0};
    uint32_t msg_in_len     = 0u;
    uint32_t msg_out_len    = 0u;
    const uint8_t *args     = NULL;
    uint32_t api_status     = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIVideoguardGetCASystemId Entry"));

    if( NULL != arg_ca_system_id )
    {
        msg_out_len += sizeof(USHORT);

        IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_CA_SYSTEM_ID;

        api_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == api_status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint16(args, arg_ca_system_id);
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_EXIT_DBG(("ENGAPIVideoguardGetCASystemId Exit"));
    
	return api_status;
}


STATUS ENGAPIVideoguardGetCountryAndRegion(_out_ COUNTRY_CODE *country_code, _out_ UBYTE *regionID)
{
	IPCUtil_Message msg 	= {0};
	uint32_t msg_in_len 	= 0u;
	uint32_t msg_out_len	= 0u;
	const uint8_t *args 	= NULL;
	uint32_t api_status 	= ERROR;

	EPGE_ENTRY_DBG(("ENGAPIVideoguardGetCountryAndRegion Entry"));

	if( (NULL != country_code) && (NULL != regionID) )
	{
		msg_out_len += sizeof(COUNTRY_CODE);
		msg_out_len += sizeof(UBYTE);

		IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);

		*(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_COUNTRY_AND_REGION_ID;

		api_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

		if (OK == api_status)
		{
			args = IPCUtil_GetOutBuffer(&msg);
			args = IPCUtil_DeSerializeData(args, country_code, sizeof(COUNTRY_CODE));
			args = IPCUtil_DeserializeUint8(args, regionID);
		}

		IPCUtil_FreeMessage(&msg);
	}

    EPGE_EXIT_DBG(("ENGAPIVideoguardGetCountryAndRegion Exit"));
    
	return api_status;
}

ULONG ENGAPIVideoguardGetSubscriberId(void)
{
    IPCUtil_Message msg  = {0};
    uint32_t msg_out_len = 0;
    const uint8_t *args  = NULL;
    STATUS status        = ERROR;
   uint16_t  subscriberId=NULL;

    EPGE_ENTRY_DBG(("ENGAPIVideoguardGetSubscriberId"));

  
        msg_out_len += CA_STB_MAX_DATA_LENGTH;
        msg_out_len += IPCUtil_SizeofUint32();

        IPCUtil_AllocateMessage(&msg, 0, msg_out_len);

        *msg.msg_id = EPGE_RPC_FUNC_ID_GET_CA_SUBSCRIBER_ID;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args =  IPCUtil_DeserializeUint16(args, &subscriberId);
        }

        IPCUtil_FreeMessage(&msg);
    

    EPGE_EXIT_DBG((" ENGAPIVideoguardGetSubscriberId"));
    return subscriberId;
}


STATUS ENGAPIVideoguardGetCAMessageTextFromCAMessageNumber(_in_ ULONG message_number, _out_ UBYTE* message)
{
    IPCUtil_Message msg     = {0};
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    uint32_t msg_in_len     = 0u;
    uint32_t msg_out_len    = 0u;
    const uint8_t *args     = NULL;
    uint32_t api_status     = ERROR;

    if( NULL != message )
    {
        msg_in_len  += IPCUtil_SizeofUint32();
        msg_out_len += APP_CA_MSG_TEXT_MAX_SIZE;

        IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);
        
        status = IPCUtil_SerializeUint32(&msg, message_number);

        if (SERIALIZE_OK == status)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_CA_MSG_GET_TEXT;
            
            api_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
            
            if (OK == api_status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeSerializeData(args, message, APP_CA_MSG_TEXT_MAX_SIZE);
            }
        }

        IPCUtil_FreeMessage(&msg);
    }
    
    return api_status;

}

STATUS ENGAPIVideoguardGetBouquetID(_out_ USHORT *bouquet_id)
{
    IPCUtil_Message msg     = {0};
    uint32_t msg_in_len     = 0u;
    uint32_t msg_out_len    = 0u;
    const uint8_t *args     = NULL;
    uint32_t api_status     = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIVideoguardGetBouquetID Entry"));

    if( NULL != bouquet_id )
    {
        msg_out_len += sizeof(USHORT);

        IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_BOUQUET_ID;

        api_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == api_status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint16(args, bouquet_id);
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_EXIT_DBG(("ENGAPIVideoguardGetBouquetID Exit"));
    
	return api_status;
}

BOOLEAN ENGAPIVideoguardOverrideParentalRating(void)
{
    IPCUtil_Message msg     = {0};
    uint32_t api_status     = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIVideoguardOverrideParentalRating Entry"));

    IPCUtil_AllocateMessage(&msg, 0, 0);

    *(msg.msg_id) = EPGE_RPC_FUNC_ID_OVERRIDE_PARENTAL_PIN;

    api_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

    IPCUtil_FreeMessage(&msg);

    EPGE_EXIT_DBG(("ENGAPIVideoguardOverrideParentalRating Exit"));

    return ((api_status == OK) ? TRUE:FALSE);
}

void ENGAPIVideoguardRegisterCAStatusHandler(_in_ CAStatusHandler clbk)
{
    APPLISTENER_RegisterCallback(EPGE_EVENT_ID_CA_STATUS, clbk);
}


void VIDEOGUARDCLIENT_CAStatusHandlerStub(void *payload, void *clbk_fp)
{
    USHORT notification_type; 
    LOCATOR locator;
    USHORT purchase_status;
    const uint8_t *arg = payload;

    arg = IPCUtil_DeserializeUint16(arg, &notification_type);
    arg = IPCUtil_DeserializeUint16(arg, &purchase_status);

    ((CAStatusHandler)clbk_fp)(notification_type, &locator, purchase_status);
}

void ENGAPIVideoguardRegisterCASystemHandler(_in_ CASystemHandler clbk)
{
    APPLISTENER_RegisterCallback(EPGE_EVENT_ID_CA_SYSTEM, clbk);
}


void VIDEOGUARDCLIENT_CASystemHandlerStub(void *payload, void *clbk_fp)
{
    const uint8_t *arg = payload;
    CA_SYSTEM_NOTIFICATION ca_system_status;

    arg = IPCUtil_DeserializeUint32(arg, &ca_system_status);

    ((CASystemHandler)clbk_fp)(ca_system_status);
}

void ENGAPIVideoguardRegistertProximityEnforcementHandler(_in_ ProximityEnforcementHandler handler)
{
    APPLISTENER_RegisterCallback(EPGE_EVENT_ID_PROXIMITY_ENFORCEMENT, handler);	
}


void VIDEOGUARDCLIENT_ProximityEnforcementHandlerStub(void *payload, void *clbk_fp)
{
    const uint8_t *arg = payload;
    ULONG notification_event;

    arg = IPCUtil_DeserializeUint32(arg, &notification_event);

    ((ProximityEnforcementHandler)clbk_fp)(notification_event);
}


