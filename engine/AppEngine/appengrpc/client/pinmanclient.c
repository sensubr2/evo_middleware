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
*  File Name           :  pinmanclient.c                                 *
*  Author              :  Stephen Dan                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Pinman IPC client module                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  ---------------------------------------------------------------------------*
*  $Revision:   1.00  $$Author:     $$Date:                                   *
*                                                                             *
*******************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"

#include "xtv1_037.h"

/* Verifier Specific headers */
#include "dverkcm.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisienq.h"
#include "apimodem.h"
#include "apievent.h"
#include "apigfx.h"
#include "apidld.h"
#include "apicagen.h"
#include "apidlddg.h"
#include "apicontext.h"
#include "appmgr.h"
#include "api_dvci.h"
#include "api_ffs.h"
#include "locator.h"
#include "system_common.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "parental.h"
#include "transportstream.h"
#include "istorage.h"
#include "videoguard.h"
#include "diagnostics.h"
#include "dvbsim.h"
#include "favourites.h"
#include "onsim.h"
#include "system.h"
#include "streamstate.h"
#include "remotebook.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "pinman.h"
#include "clientdef.h"

//header file for IPC support
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apiipc.h"
#include "appengrpc.h"
#include "appengrpcclient.h"

#if (defined _DEBUG  || defined WIN32)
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

STATUS ENGAPIPinManChangePin(_in_ GENERIC_PIN_TYPE pin_type, _in_ UBYTE *pin,
    _in_ USHORT pin_len)
{
    IPCUtil_Message msg 	= {0};
    SYSTEM_STATUS status	= SERIALIZE_FAILURE;
    uint32_t msg_in_len 	= 0u;
    uint32_t msg_out_len	= 0u;
    uint32_t api_status 	= ERROR;

    EPGE_ENTRY_DBG(("ENGAPIPinManChangePin Entry"));

    if( NULL != pin )
    {
        msg_in_len += sizeof(GENERIC_PIN_TYPE);
        msg_in_len += pin_len * sizeof(UBYTE);
        msg_in_len += sizeof(USHORT);

        IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);

        status = IPCUtil_SerializeData(&msg, (uint8_t *)&pin_type, sizeof(GENERIC_PIN_TYPE));
        status |= IPCUtil_SerializeUint16(&msg, pin_len );
        status |= IPCUtil_SerializeData(&msg, pin, pin_len * sizeof(UBYTE) );

        if(status != SERIALIZE_OK)
        {
            EPGE_DBG(("Serialize data failed, status %d.", status));
        }
        else
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_PIN_MAN_CHANGE_PIN;
            
            api_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        }

        IPCUtil_FreeMessage(&msg);
    }   

    EPGE_EXIT_DBG(("ENGAPIPinManChangePin Exit"));

    return api_status;
}


STATUS ENGAPIPinManIsLocked(_in_ GENERIC_PIN_TYPE pin_type, _out_ BOOLEAN *is_locked)
{
    IPCUtil_Message msg 	= {0};
    SYSTEM_STATUS status	= SERIALIZE_FAILURE;
    uint32_t msg_in_len 	= 0u;
    uint32_t msg_out_len	= 0u;
    const uint8_t *args 	= NULL;
    uint32_t api_status 	= ERROR;

    EPGE_ENTRY_DBG(("ENGAPIPinManIsLocked Entry"));

    if( NULL != is_locked )
    {
    	msg_in_len  += sizeof(GENERIC_PIN_TYPE);
    	msg_out_len += sizeof(BOOLEAN);

    	IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);

    	status = IPCUtil_SerializeData(&msg, (uint8_t *)&pin_type, sizeof(GENERIC_PIN_TYPE) );

        if(status != SERIALIZE_OK)
        {
            EPGE_DBG(("Serialize data failed, status %d.", status));
        }
        else
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_PIN_MAN_IS_LOCKED_OR_NOT;
            
            api_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
            
            if (OK == api_status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeSerializeData(args, (uint8_t *)is_locked, sizeof(BOOLEAN));
            }
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_EXIT_DBG(("ENGAPIPinManIsLocked Exit"));

    return api_status;
}

STATUS ENGAPIPinManVerify(_in_ GENERIC_PIN_TYPE pin_type, _in_ UBYTE *pin,
    _in_ USHORT pin_len, _in_ BOOLEAN can_lock)
{
    IPCUtil_Message msg 	= {0};
    SYSTEM_STATUS status	= SERIALIZE_FAILURE;
    uint32_t msg_in_len 	= 0u;
    uint32_t msg_out_len	= 0u;
    uint32_t api_status 	= ERROR;

    EPGE_ENTRY_DBG(("ENGAPIPinManVerify Entry"));

    if( NULL != pin )
    {
        msg_in_len += sizeof(GENERIC_PIN_TYPE);
        msg_in_len += pin_len * sizeof(UBYTE);
        msg_in_len += sizeof(USHORT);
        msg_in_len += sizeof(BOOLEAN);

        IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);

        status = IPCUtil_SerializeData(&msg, (uint8_t *)&pin_type, sizeof(GENERIC_PIN_TYPE) );
        status |= IPCUtil_SerializeUint16(&msg, pin_len );
        status |= IPCUtil_SerializeData(&msg, pin, pin_len * sizeof(UBYTE) );
        status |= IPCUtil_SerializeData(&msg, (uint8_t *)&can_lock, sizeof(BOOLEAN) );

        if(status != SERIALIZE_OK)
        {
            EPGE_DBG(("Serialize data failed, status %d.", status));
        }
        else
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_PIN_MAN_VERIFY;
            
            api_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_EXIT_DBG(("ENGAPIPinManVerify Exit"));
    
    return api_status;

}

