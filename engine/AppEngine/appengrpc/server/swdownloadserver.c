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
*  Task/Module Name    :  SI Service Module                                   *
*  File Name           :  swdownloadserver.c                                       *
*  Author              :                                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.28  $$Author:   sdan  $$Date:   Aug 27 2013 15:49:02  $   *
*                                                                             *
******************************************************************************/
/* System common headers */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
    
/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apisienq.h"
#include "apidlddg.h"
#include "apirtc.h"
#include "apigui.h"
#include "apimodem.h"
#include "apicontext.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "apidld.h"
#include "apiipc.h"
#include "locator.h"
    
/* AppEngine specific headers */
#include "appbase.h"
#include "swdownload.h"
#include "applog.h"
    
#include "appengrpc.h"
#include "appengrpcserver.h"
#include "appbaseserver.h"
#include "swdownloadserver.h"

#if(defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

SYSTEM_STATUS ENGAPISWDownloadSetSoftwareDownloadState_Stub(uint32_t msg_id,
                                                      uint8_t *pl,
                                                      uint32_t pl_sz,
                                                      IPCUtil_Message *msg)
{
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    STATUS api_status       = ERROR;
    ENG_SW_DWLD_STATE download_state = 0;

    EPGE_ENTRY_DBG(("ENGAPISWDownloadSetSoftwareDownloadState_Stub"));

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&download_state);

    api_status = ENGAPISWDownloadSetSoftwareDownloadState(download_state);

    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_EXIT_DBG(("ENGAPISWDownloadSetSoftwareDownloadState_Stub"));

    return status;
}

