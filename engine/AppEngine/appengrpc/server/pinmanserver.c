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
*  File Name           :  pinmanserver.c                                 *
*  Author              :  Stephen Dan                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  pinman IPC server module                      *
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
#include "system_common.h"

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

/* Debug specific headers */
#include "applog.h"


#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apiipc.h"
#include "appengrpc.h"
#include "appengrpcserver.h"

#include "pinmanserver.h"

/* Logger Macro*/
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif



SYSTEM_STATUS ENGAPIPinManIsLocked_Stub(uint32_t msg_id,
											uint8_t *pl,
											uint32_t pl_sz,
											IPCUtil_Message *msg)
{
	SYSTEM_STATUS status = SERIALIZE_OK;

	uint32_t msg_len	= 0u;
	STATUS api_status	= ERROR;
	GENERIC_PIN_TYPE pin_type;
	BOOLEAN is_locked;

	pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)&pin_type, sizeof(GENERIC_PIN_TYPE));

	api_status = ENGAPIPinManIsLocked(pin_type, &is_locked);

	msg_len += IPCUtil_SizeofUint32();
	msg_len += sizeof(BOOLEAN);
	IPCUtil_AllocateMessage(msg, msg_len, 0);

	status = IPCUtil_SerializeUint32(msg, api_status);
    if(OK == api_status)
    {
        status |= IPCUtil_SerializeData(msg, (uint8_t *)&is_locked, sizeof(BOOLEAN));
    }
    
	return status;
}


SYSTEM_STATUS ENGAPIPinManChangePin_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg)
{
    STATUS api_status   = ERROR;

    GENERIC_PIN_TYPE pin_type;
    UBYTE *pin = NULL;
    USHORT pin_len;

    pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)&pin_type, sizeof(GENERIC_PIN_TYPE));
    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, &pin_len);
	pin = APIMalloc(pin_len);
    pl = (uint8_t *)IPCUtil_DeSerializeData(pl, pin, pin_len * sizeof(UBYTE));

    api_status = ENGAPIPinManChangePin(pin_type, pin, pin_len);
    
    if(pin != NULL) APIFree(pin);

    return APPENGRPC_FillReturnStatus(msg, api_status);
}

SYSTEM_STATUS ENGAPIPinManVerify_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg)
{
    STATUS api_status   = ERROR;

    GENERIC_PIN_TYPE pin_type;
    UBYTE *pin = NULL;
    USHORT pin_len;
    BOOLEAN can_lock;

    

    pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)&pin_type, sizeof(GENERIC_PIN_TYPE));
    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, &pin_len);
    pin = APIMalloc(pin_len);
    pl = (uint8_t *)IPCUtil_DeSerializeData(pl, pin, pin_len * sizeof(UBYTE));
    pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)&can_lock, sizeof(BOOLEAN));

    api_status = ENGAPIPinManVerify(pin_type, pin, pin_len, can_lock);

    if(pin != NULL) APIFree(pin);

    return APPENGRPC_FillReturnStatus(msg, api_status);
}

