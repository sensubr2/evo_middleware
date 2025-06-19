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
*  File Name           :  xtvsimclient.c                                            *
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

/***************************** Declearations ***************************/

void XTVSIMCLIENT_NotifyReminderToEPGStub(void *payload, void *clbk_fp);

/***************************** Definitions *****************************/

/* Registers the application callback handler for reminder notification */
void ENGAPIXtvSimRegisterXtvEventReminderNotificationHandler(_in_ XTVEventReminderClBk clbkFunc)
{
    APPLISTENER_RegisterCallback(EPGE_EVENT_ID_XTV_EVENT_REMINDER, (void *)clbkFunc);
}

void XTVSIMCLIENT_NotifyReminderToEPGStub(void *payload, void *clbk_fp)
{
    LOCATOR xtv_loc = {0};
    ULONG reminder_type = 0;
    const uint8_t *arg = payload;

    xtv_loc.loc_type = LOCATOR_TYPE_XTV_EVENT;
    arg = IPCUtil_DeserializeUint32(arg, (uint32_t *)&xtv_loc.loc.xtv_prog_id);
    arg = IPCUtil_DeserializeUint32(arg, (uint32_t *)&reminder_type);

    ((XTVEventReminderClBk)clbk_fp)(&xtv_loc, reminder_type);
}

