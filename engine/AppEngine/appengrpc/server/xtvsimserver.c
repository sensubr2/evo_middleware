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
*  Task/Module Name    :  XTV Application XTV PVR Event module                *
*  File Name           :  xtvsimserver.c                                            *
*  Author              :  Leon Mu                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with XTV PVR Event                *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.30.1.15  $$Author:   satisha  $$Date:   Aug 13 2007 14:26:02  $ *
*                                                                             *
******************************************************************************/

#include <time.h>
#include "string.h"
#include "type.h"
#include "device.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apitype.h"
#include "apiipc.h"
#include "appengrpc.h"
#include "appengrpcclient.h"
#include "applistener.h"

/* XTV specific headers */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisvm.h"
#include "apievent.h"
#include "apisienq.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "api_cmm.h"
#include "apiprov.h"
#include "apimodem.h"
#include "apidld.h"
#include "apixdbg.h"
#include "apicontext.h"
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
#include "cfg.h"
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "corestubs.h"
#include "transportstream.h"
#include "istorage.h"
#include "favourites.h"
#include "onsim.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "xtvcontrol.h"
#include "xtvrcm.h"
#include "xtvsignup.h"
#include "xtvseries.h"
#include "xtvmanrec.h"
#include "system.h"
#include "stream.h"
#include "xtvappinit.h"
#include "hephistoryparser.h"
#include "profile.h"
#include "streamstate.h"
#include "remotebook.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "clientdef.h"

/*For Logger*/
#include "applog.h"

#include "appengrpcserver.h"
#include "xtvsimserver.h"

/*******************************************************************************/
static void NotifyXtvEventReminderToClient(_in_ LOCATOR *event_loc, _in_ XULONG reminder_type);


SYSTEM_STATUS ENGAPIXtvSimRegisterXtvEventReminderNotificationHandler_Stub(BOOLEAN reg,
                                                            uint8_t *pl,
                                                            uint32_t pl_sz,
                                                            IPCUtil_Message *msg)
{
    if (reg == TRUE)
    {
        ENGAPIXtvSimRegisterXtvEventReminderNotificationHandler(NotifyXtvEventReminderToClient);
    }
    else
    {
        ENGAPIXtvSimRegisterXtvEventReminderNotificationHandler(NULL);
    }

    APPENGRPC_FillReturnStatus(msg, OK);
    return SYSTEM_STATUS_OK;
}

static void NotifyXtvEventReminderToClient(_in_ LOCATOR *event_loc, _in_ XULONG reminder_type)
{
    uint32_t msg_len = 0u;
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;

    if(event_loc != NULL)
    {
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint32();

        IPCUtil_AllocateMessage(&msg, msg_len, 0);

        stat = IPCUtil_SerializeUint32(&msg, EPGE_EVENT_ID_XTV_EVENT_REMINDER);
        stat |= IPCUtil_SerializeUint32(&msg, event_loc->loc.xtv_prog_id);
        stat |= IPCUtil_SerializeUint32(&msg,reminder_type);
        if(stat == SERIALIZE_OK)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_NOTIFY_EVENT;
            APPENGRPCSERVER_SendMsgToClient(IPC_MSG_TYPE_ASYNC, &msg);
        }
        else
        {
            EPGE_ERROR_DBG(("NotifyXtvEventReminderToClient: Serialize failure"));
        }

        IPCUtil_FreeMessage(&msg);
    }
}

