/*****************************************************************************
*  Copyright (c) 2020  : SYNAMEDIA
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  LDAI
*  File Name           :  svmldai.c
*
*  Description         :  This interface provides interface to register callbacks
*                      :  for common xconn and signal status notification
*                      :
*****************************************************************************/


/* Includes */
#include "stdint.h"
#include "ucos.h"
#include "xtvtypes.h"
#include "xt_t048.h"
#include "hditype.h"
#include "device.h"
#include "apitype.h"
#include "apisienq.h"
#include "apievent.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apixdbg.h"
#include "apicontext.h"

#include "database.h"
#include "xconn.h"
#include "svmldai.h"
#include "coredbg.h"
#include "subevent.h"
#include "sienq.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "svmevent.h"
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "servctrl.h"
#include "svmnvram.h"
#include "compctrl.h"

#define SVM_LDAI_MAX_PES_STREAM_INFO      (10U)
#define DEFAULT_IRIS_TMS_PID_VALUE        0x01E0

static LDAI_SCD_TMS_NOTIFICATION_LISTENER f_scd_callback=NULL;
static uint16_t f_tms_pid = SVM_LDAI_INVALID_TMS_PID;

static XSTATUS SVM_LDAI_GetTMSPid(uint32_t xconn,uint16_t *tms_pid) ;

void APIRegisterSCDCallback(LDAI_SCD_TMS_NOTIFICATION_LISTENER scd_notification_cb)
{
    if(NULL != scd_notification_cb)
    {
        f_scd_callback = scd_notification_cb;
        LDAI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIRegisterSCDCallback",
                "SCD callback registerd from RNC"));
    }
}

void SVM_LDAI_SCDPMTChanged(uint32_t xconn)
{
    uint16_t tms_pid = SVM_LDAI_INVALID_TMS_PID;
    if(XSTATUS_OK == SVM_LDAI_GetTMSPid(xconn,&tms_pid))
    {
        if(f_tms_pid != tms_pid)
        {
            LDAI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SVM_LDAI_SCDPMTChanged",
                "TMS Pid Changed[%u to %u] ",f_tms_pid,tms_pid));

            f_tms_pid = tms_pid;
            if(f_scd_callback != NULL)
            {
                f_scd_callback(xconn,SVM_LDAI_SCD_CONNECTION_PMT_UPDATE,f_tms_pid);
            }
        }
    }
}

void SVM_LDAI_UpdateSCDConnectionState(uint32_t xconn, SVM_LDAI_SCD_NOTIFICATION notification_type)
{
    if(f_scd_callback != NULL)
    {
        LDAI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SVM_LDAI_UpdateSCDConnectionState","Xconn:%u NotificationType:%u ",xconn,notification_type));

        switch(notification_type)
        {
            case SVM_LDAI_SCD_CONNECTION_RUNNING:
            {
                /* BEGIN_IRIS_DATA_TMS_PAM */
                /* PURPOSE: To send notification to RNC regarding scd is started.*/
#ifdef IRIS_DATA_TMS_PAM
                /* Need to introduce an new api to get tms pid value from PMT once
                   IRIS_DATA_SER_DISCOVERY is ready */
                f_tms_pid = DEFAULT_IRIS_TMS_PID_VALUE;
                f_scd_callback(xconn,SVM_LDAI_SCD_CONNECTION_RUNNING,f_tms_pid);
#else
                if(XSTATUS_OK == SVM_LDAI_GetTMSPid(xconn,&f_tms_pid))
                {
                    f_scd_callback(xconn,SVM_LDAI_SCD_CONNECTION_RUNNING,f_tms_pid);
                }
#endif
                /* END_IRIS_DATA_TMS_PAM */
            }
            break;
            case SVM_LDAI_SCD_CONNECTION_STOPPED:
            {
                 f_scd_callback(xconn,SVM_LDAI_SCD_CONNECTION_STOPPED,SVM_LDAI_INVALID_TMS_PID);
            }
            break;
            case SVM_LDAI_SCD_CONNECTION_DESTROYED:
            {
                 f_scd_callback(xconn,SVM_LDAI_SCD_CONNECTION_DESTROYED,SVM_LDAI_INVALID_TMS_PID);
            }
            break;
            default:
            LDAI_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "SVM_LDAI_UpdateSCDConnectionState",
                "Unknown notification type %u xconn:%u ",notification_type,xconn));
	     break;
        }
    }
}
static XSTATUS SVM_LDAI_GetTMSPid(uint32_t xconn,uint16_t *tms_pid)
{
    XSTATUS status = XSTATUS_OK;
    MODULE_ES_INFO info[SVM_LDAI_MAX_PES_STREAM_INFO];
    UBYTE num_of_modules = SVM_LDAI_MAX_PES_STREAM_INFO;
    UBYTE i = 0;
    uint8_t pes_stream_count = 0u;

    if(NULL == tms_pid)
    {
        return XSTATUS_ERROR;
    }
    if(OK == APIGetComponentEsInfo(xconn,
                                       ES_COMPONENT_OTHERS, info,
                                       &num_of_modules))
    {
        LDAI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SVM_LDAI_GetTMSPid","num_of_modules available:%u", num_of_modules ));

        pes_stream_count = 0u;
        for (i = 0; i < num_of_modules; i++)
        {
            LDAI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SVM_LDAI_GetTMSPid","idx %u: stream_pid:%u stream_type:%u",i, info[i].es_pid,info[i].module_type.es_type ));

            /*Assumption is there will be a single TMS Pid in the SCD PMT, if multiple TMS pid present it select first always */
            if(SVM_LDAI_TMS_STREAM_TYPE == info[i].module_type.es_type)
            {
                *tms_pid = info[i].es_pid;
                 break;
            }
        }
    }
    else
    {
        LDAI_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE, "SVM_LDAI_GetTMSPid",
                "APIGetComponentEsInfo failed "));
        status = XSTATUS_ERROR;
    }
    return status;
}
