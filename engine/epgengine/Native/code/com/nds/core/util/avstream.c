/* ***************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  PCR/PTS
*  Task/Module Name    :
*  File Name           :
*  Author              :  Vinod Mishra
*  Originated          :  Vinod Mishra
*
******************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#endif 

#include "type.h"
#include "apitype.h"
#include "natdata.h"
#include "com_nds.h"
#include "nds_comm.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apirtc.h"
#include "apisvm.h"
#include "apisienq.h"

#include "nat.h"
#include "apicagen.h"
#include "appmgr.h"
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_AVSTREAM_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#define COMPONENT_TYPE_AUDIO 1
#define COMPONENT_TYPE_VEDIO 2

typedef struct
{
    jlong PTS;
    jlong PCR;
}JNI_AVStream;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_AVStream * JNI_AVStream_OBJREF;
#else
	typedef jobject JNI_AVStream_OBJREF;
#endif 
static jlong make_long(UBYTE *pcr_pts);

jlong make_long(UBYTE *pcr_pts)
{
    jlong ret_value = {0};
    ULONG hi = (ULONG)pcr_pts[4]&0x1;
    ULONG lo = (((ULONG)pcr_pts[3]) << 24)  |
            (((ULONG)pcr_pts[2]) << 16)         |
            (((ULONG)pcr_pts[1]) << 8)      |
            ((ULONG)pcr_pts[0]);

    NAT_SET_LONG_VAL(ret_value, hi, lo);

    return ret_value;
}

NATEXPORT jint NATCALL Java_com_nds_core_util_AVStream_natGetLastPTSPCR(NatEnv *env, jobject jthis, jint compType)
{
    TAG             xconnection;
    JNI_AVStream_OBJREF cthis        = NULLVAL;
    STATUS          status        = ERROR;

    EPGE_ENTRY_DBG((" core_util_AVStream_natGetLastPTSPCR "));
	if(jthis != (jobject)0)
	{
/*    cthis = (JNI_AVStream*)GET_OBJPTR(env,jthis);*/
	cthis =(JNI_AVStream_OBJREF)NAT_GET_OBJREF(env, jthis);
    /* get current XConnection */
    status  = APPMGRGetCurrentXConnection(&xconnection);
    /* Check for errors */
    if(status == OK)
    {
        APPMGR_GET_PTS_PCR_DATA data = {{0},{0},0};
        data.componentType = (int)compType;
        data.xconn = xconnection;

        /* Get PTS and PCR */
        status = APPMGRInvokeOperation(APPMGR_GET_PTS_PCR , (void*)&data);
        EPGE_DBG(("core_util_AVStream_natGetLastPTSPCR => APPMGRIPInvokeOperation(APPMGR_GET_PTS_PCR) returned Status = %d ", status));
        if(status == OK)
        {
            NAT_SET_LONG(env, cthis, PTS, make_long(data.pts));
            NAT_SET_LONG(env, cthis, PCR, make_long(data.pcr));
        }
        EPGE_DBG(("core_util_AVStream_natGetLastPTSPCR => PTS Value = %ld, PCR Value = %ld", NAT_GET_LONG(env, cthis, PTS), NAT_GET_LONG(env, cthis, PCR)));
    }
	}
    EPGE_EXIT_DBG((" core_util_AVStream_natGetLastPTSPCR "));
    return status;
}
