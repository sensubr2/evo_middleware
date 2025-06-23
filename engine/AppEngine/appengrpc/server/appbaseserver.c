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
*  Task/Module Name    :  appbase stub Module                             *
*  File Name           :                                             *
*  Author              :  Mazahir Andaleeb                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  EPG stub                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   0.1  $$Author:   mazahira  $$Date:   31 05 2012 08:00:01  $   *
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
#include "appengrpcserver.h"
#include "appbaseserver.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif


SYSTEM_STATUS ENGAPIAppBaseGetDvbServiceTripletFromServiceURI_Stub(uint32_t msg_id,
                                                           uint8_t *pl,
                                                           uint32_t pl_sz,
                                                           IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = IPCUTIL_STATUS_ERROR;
    uint32_t msg_len = 0u;
    STATUS api_status = ERROR;
    UBYTE service_uri[MAX_DVB_SERVICE_TRIPLET_LENGTH] = {0};
    SERVICE_REF service_ref;

    pl = (uint8_t *)IPCUtil_DeSerializeString(pl, service_uri);

    EPGE_DBG(("ENGAPIAppBaseGetDvbServiceTripletFromServiceURI_Stub: service_uri[%s]", service_uri));

    api_status = ENGAPIAppBaseGetDvbServiceTripletFromServiceURI(service_uri, &service_ref);

    EPGE_DBG(("ENGAPIAppBaseGetDvbServiceTripletFromServiceURI_Stub: service_ref[%d %d %d]", service_ref.service_id, service_ref.transport_stream_id, service_ref.original_network_id));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(SERVICE_REF);

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    /* serialize the parameters into the serialized message object */
    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint16(msg, service_ref.service_id);
    status |= IPCUtil_SerializeUint16(msg, service_ref.transport_stream_id);
    status |= IPCUtil_SerializeUint16(msg, service_ref.original_network_id);

    return status;
}

