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
*  Task/Module Name    : Frontpanel stub Module              *
*  File Name           :  frontpanelserver.c                                  *
*  Author              :  Ake Chen                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  DVB service infomration module                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  ---------------------------------------------------------------------------*
*  $Revision:   1.00  $$Author:     $$Date:                                   *
*                                                                             *
*******************************************************************************/
#include<stdio.h>
#include <time.h>
#include <string.h>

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
#include "apiipc.h"
#include "apicagen.h"
#include "locator.h"

    /* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

    /* AppEngine specific headers */
#include "appbase.h"
#include "frontpanel.h"
#include "vfdfrontpanel.h"
#include "sevensegmentdisplay.h"
#include "ledfrontpanel.h"
#include "transportstream.h"
#include "parental.h"
#include "dvbsim.h"
#include "streamstate.h"
#include "diagnostics.h"
#include "applog.h"

#include "appengrpc.h"
#include "appengrpcserver.h"
#include "appbaseserver.h"
#include "frontpanelserver.h"



#if(defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
#else
    #define EPGE_DBG(params)
    #ifdef EPGE_ERROR_DBG
    #undef EPGE_ERROR_DBG
    #endif
    #define EPGE_ERROR_DBG(params)
#endif


SYSTEM_STATUS ENGAPIFrontPanel_SetAlignment_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
    STATUS apiStatus   = ERROR;
    const uint8_t *arg = (const uint8_t *)pl;

    USHORT fp_type;
    UBYTE alignment;
    arg = IPCUtil_DeSerializeData(arg, (uint8_t *)&fp_type, sizeof(USHORT));
    arg = IPCUtil_DeSerializeData(arg, (uint8_t *)&alignment, sizeof(UBYTE));
    apiStatus = ENGAPIFrontPanel_SetAlignment(fp_type, alignment);

    return APPENGRPC_FillReturnStatus(msg, apiStatus);
}


SYSTEM_STATUS ENGAPIFrontPanel_SetFrontPanelIndicator_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
    STATUS apiStatus   = ERROR;
    const uint8_t *arg = (const uint8_t *)pl;

    USHORT fp_type;
    UBYTE indicator_type;
    BOOLEAN on;
    arg = IPCUtil_DeSerializeData(arg, (uint8_t *)&fp_type, sizeof(USHORT));
    arg = IPCUtil_DeSerializeData(arg, (uint8_t *)&indicator_type, sizeof(UBYTE));
    arg = IPCUtil_DeSerializeData(arg, (uint8_t *)&on, sizeof(BOOLEAN));
    apiStatus = ENGAPIFrontPanel_SetFrontPanelIndicator(fp_type, indicator_type, on);


    return APPENGRPC_FillReturnStatus(msg, apiStatus);
}


SYSTEM_STATUS ENGAPIFrontPanel_DisplayCurrentTime_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
    STATUS apiStatus   = ERROR;
    const uint8_t *arg = (const uint8_t *)pl;

    USHORT fp_type;
    TIME_FORMAT format;
    arg = IPCUtil_DeSerializeData(arg, (uint8_t *)&fp_type, sizeof(USHORT));
    arg = IPCUtil_DeSerializeData(arg, (uint8_t *)&format, sizeof(TIME_FORMAT));
    apiStatus = ENGAPIFrontPanel_DisplayCurrentTime(fp_type, format);


    return APPENGRPC_FillReturnStatus(msg, apiStatus);
}


SYSTEM_STATUS ENGAPIFrontPanel_DisplayBlank_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
    STATUS apiStatus   = ERROR;
    const uint8_t *arg = (const uint8_t *)pl;

    USHORT fp_type;
    arg = IPCUtil_DeSerializeData(arg, (uint8_t *)&fp_type, sizeof(USHORT));
    apiStatus = ENGAPIFrontPanel_DisplayBlank(fp_type);

    return APPENGRPC_FillReturnStatus(msg, apiStatus);
}


SYSTEM_STATUS ENGAPIFrontPanel_DisplayAlphaNumericString_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
    STATUS apiStatus   = ERROR;
    const uint8_t *arg = (const uint8_t *)pl;

    USHORT fp_type;
    USHORT *display_char = NULL;
    USHORT length;
    arg = IPCUtil_DeSerializeData(arg, (uint8_t *)&fp_type, sizeof(USHORT));
    arg = IPCUtil_DeSerializeData(arg, (uint8_t *)&length, sizeof(USHORT));

    if (length > 0)
    {
        display_char = APIMalloc(sizeof(USHORT) * length);
        if (display_char != NULL)
        {
            arg = IPCUtil_DeSerializeData(arg, (uint8_t *)display_char, sizeof(USHORT) * length);
            apiStatus = ENGAPIFrontPanel_DisplayAlphaNumericString(fp_type, display_char, length);

            APIFree(display_char);
        }
    }

    return APPENGRPC_FillReturnStatus(msg, apiStatus);
}


