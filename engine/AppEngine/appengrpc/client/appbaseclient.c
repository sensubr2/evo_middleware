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
*  Task/Module Name    :  Application Utility information module
*  File Name           :  appbaseclient.c                                      *
*  Author              :  Mei, Frank                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  DVB service infomration module
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.47  $$Author:   dipankard  $$Date:   Jul 19 2007 17:17:54 $ *
*                                                                             *
******************************************************************************/

#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <time.h>
#include "type.h"
#include "nds/xstd.h"
#include "hditype.h"
#include "device.h"
    
/* XTV includes    */
#include "xtv1_037.h"

#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
    
/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apinvram.h"
#include "apievent.h"
#include "apiipc.h"
#include "locator.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisienq.h"
#include "apigui.h"
#include "apicagen.h"
#include "apirtc.h"
#include "api_cmm.h"
#include "apicaprv.h"
#include "apixdbg.h"
//#include "content_util.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"
    
/* Interactive Headers */
#include "appmgrevent.h"
    
/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
    
/* Application includes */
#include "appevent.h"
#include "appbase.h"
#include "cfg.h"

#include "istorage.h"
#include "corestubs.h"
#include "ctype.h"
#include "dvbsim.h"
#include "purchase.h"
#include "xtvsim.h"
#include "dvbeim.h"
#include "xtveim.h"
#include "applog.h"
    
#include "appengrpc.h"
#include "appengrpcclient.h"
#include "applistener.h"

#ifdef _DEBUG
    #define EPGE_DBG(x)
#else
    #define EPGE_DBG(x)
#endif


/********************* Function definition ******************/

STATUS ENGAPIAppBaseGetDvbServiceTripletFromServiceURI(_in_ UBYTE *service_uri,
	_in_out_ SERVICE_REF *service_ref)
{
    IPCUtil_Message msg     = {0};
    SYSTEM_STATUS   stat    = SERIALIZE_FAILURE;
    uint32_t msg_len        = 0u;
    uint32_t out_len        = 0u;
    const uint8_t *args     = NULL;
    uint32_t status         = ERROR;

    if ((NULL != service_uri) && (NULL != service_ref) && (strlen((char*)service_uri) < MAX_DVB_SERVICE_TRIPLET_LENGTH))
    {
        msg_len += MAX_DVB_SERVICE_TRIPLET_LENGTH;
        out_len += sizeof(SERVICE_REF);

        IPCUtil_AllocateMessage(&msg, msg_len, out_len);

        stat = IPCUtil_SerializeString(&msg, service_uri);
        
        if(SERIALIZE_OK == stat) {
            EPGE_DBG(("ENGAPIAppBaseGetDvbServiceTripletFromServiceURI: service_uri[%s]", service_uri));

            *(msg.msg_id) = EPGE_RPC_FUNC_ID_SERVICE_URL_TO_REF;

            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

            if (OK == status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeserializeUint16(args, &service_ref->service_id);
                args = IPCUtil_DeserializeUint16(args, &service_ref->transport_stream_id);
                args = IPCUtil_DeserializeUint16(args, &service_ref->original_network_id);

                EPGE_DBG(("ENGAPIAppBaseGetDvbServiceTripletFromServiceURI: service_ref[%d %d %d]", service_ref->service_id, service_ref->transport_stream_id, service_ref->original_network_id));
            }
        }
        else 
        {
            EPGE_DBG(("ENGAPIAppBaseGetDvbServiceTripletFromServiceURI:SERIALIZE_Failed value[%d]", stat));
        }

        IPCUtil_FreeMessage(&msg);
    }
    return status;
}

