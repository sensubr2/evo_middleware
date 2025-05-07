/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : SVM
*  File Name        : svmhtupdate.c
*  Author           : Vasundhara /Thiruselvan
*  Originated       :
*
*  Description      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.112  $$Author:   thiramar  $$Date:   May 25 2019 15:01:42  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdievent.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apievent.h"
#include "apixdbg.h"
#include "apisienq.h"
#include "apicontext.h"
#include "apirtc.h"

/* Intermodule includes*/
#include "coretask.h"
#include "database.h"
#include "xt_t048.h"
#include "sienq.h"
#include "xconn.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "svmevent.h"
#include "dvb.h"
#include "svmdiags.h"
#include "coredbg.h"
#include "coresock.h"
#include "rtc.h"

/* Intramodule includes*/
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "fro_prod.h"
#include "svmmain.h"
#include "hdwrctrl.h"
#include "nwf_prod.h"
#include "context.h"
#include "null_cons_desc.h"
#include "svmhybrid.h"
#include "svmhtupdate.h"


#define HTUPDATE_DELAY          (2 * 50) /* 2 secs*/
BOOLEAN g_null_descriptor_updated = FALSE;


/* Array of timers used by Service Monitor (decoder modules and frontends) */
extern SVM_TIMER svm_timers_array[MAX_TIMERS_SVM];
extern USHORT null_network_id;
extern USHORT null_ts_id;

/*******************************************************************************
 *
 *  Function Name : XCCheckHomeTsOnSignalLoss
 *  Description   : Check and configure common xconn on signal loss received from a xconn
 *                : If common xconn is not locked, null consumer shall be created on
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : desc Tag
 *
 ******************************************************************************/
void XCCheckHomeTsOnSignalLoss(XCONNECTION xconnection)
{
    UBYTE slot = 0;
    ULONG timer_id = 0;
    STATUS timer_status = NOT_OK;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCCheckHomeTsOnSignalLoss","entry"));

#if defined (CORE_XCONN_LEVEL3_DBG) && defined (PRINTF_SUPPORTED)
    XCXconnStatusDebug();
#endif

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCCheckHomeTsOnSignalLoss","xconnection = %d",xconnection));

    do
    {
        /* Currently common xconn stored in DBMAN is referred here. It is better to store common xconn in SVM as well.
         * Once SVM has commmon xconn, that needs to be referred here.
         */
        if(GetCommonXconnectionNumber() != xconnection)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "XCCheckHomeTsOnSignalLoss",
                "input xconn is not common xconn, hence front selection is not required"));
            break;
        }

        for (slot = 0; slot < MAX_TIMERS_SVM; slot++)
        {
            if (!svm_timers_array[slot].in_use)
            {
               break;
            }
        }

        if (slot < MAX_TIMERS_SVM)
        {
            /* Set timer for first signal loss event */
            timer_status = TimerSetTimerEx(&timer_id, HTUPDATE_DELAY, SVM_EV_QUEUE,
                SVM_TASK, SVM_TASK, SVM_EV_HTUPDATE_ON_SIGNAL_LOSS);

            if (timer_status == OK)
            {
                svm_timers_array[slot].timer_id = timer_id;
                svm_timers_array[slot].xconnection = xconnection;
                svm_timers_array[slot].in_use = TRUE;
            }
        }

        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "XCCheckHomeTsOnSignalLoss",
            "SVM_EV_CHECK_HOME_TRANSPONDER_XCONN_ON_SIGNAL_LOSS is (self) posted"));

    }
    while(0);
}

/*******************************************************************************
 *
 *  Function Name : ActionHtUpdateOnSignalLoss
 *  Description   : Check and configure common xconn on signal loss received from a xconn
 *                : If common xconn is not locked, null consumer shall be created on
 *                : alternate front end for SI monitoring.
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : desc Tag
 *
 ******************************************************************************/
STATUS ActionHtUpdateOnSignalLoss(void * payload)
{
    CORE_CONNECTION *pcc = NULL;
    XCONNECTION xconnection = 0;
    XCONNECTION ref_xconnection = 0;
    STATUS ret_status = NOT_OK;
    DELIVERY_DESC delivery = {0};
    UBYTE signal_level = 0;
    ULONG timer_id = 0;
    EV_PL_TIMER_TIMEOUT *timer_timeout_pld;
    UBYTE slot = 0;
    TRANSPORT_REF ts_ref = {0};

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionHtUpdateOnSignalLoss", "entry"));

    do
    {
        /*loop thorugh timer SVM timer arary to find xconnection*/
        timer_timeout_pld = payload;
        timer_id = timer_timeout_pld->TimerId;

        for (slot = 0; slot < MAX_TIMERS_SVM; slot++)
        {
            if (svm_timers_array[slot].in_use && (svm_timers_array[slot].timer_id == timer_id))
            {
                xconnection = svm_timers_array[slot].xconnection;
                svm_timers_array[slot].in_use = FALSE;
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionHtUpdateOnSignalLoss", " xconn : %d", xconnection));
                break;
            }
        }

        if (slot == MAX_TIMERS_SVM)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionHtUpdateOnSignalLoss",
                "service monitor does not keep track on this timer:error"));
            break;
        }

        if (xconnection != GetCommonXconnectionNumber())
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionHtUpdateOnSignalLoss",
                "Xconnection is not common xconnection"));
            break;
        }

        ret_status= XCGetCoreConnection(xconnection, &pcc);
        if(OK != ret_status)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionHtUpdateOnSignalLoss",
                "XCGetCoreConnection is failed or pcc is null"));
            break;
        }

        ret_status = GetSignalStrength(xconnection, &signal_level);
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionHtUpdateOnSignalLoss", "signal_level : %d ret_status :%d", signal_level, ret_status));

        if (signal_level != 0)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionHtUpdateOnSignalLoss", "signal strength is available"));
            break;
        }

        if(pcc->conn_type != XCONNTYPE_NULL_CONSUMER)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionHtUpdateOnSignalLoss",
                "common xconn is not null consumer"));
            break;
        }

        ret_status = GetAlternateNullConsumerDescriptor(&delivery, &ts_ref);
        if(OK != ret_status)
        {
            XCCheckHomeTsOnSignalLoss(xconnection);
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionHtUpdateOnSignalLoss",
                "GetAlternateNullConsumerDescriptor is failed"));
            break;
        }

        /* set selected delivery as null consumer */
        /* Delivery descriptor of null needs to be changed irrespective of type of common xconn
         * If common xconn is  null consumer, null has to be destroyed before creating new null consumer
         * If common xconn is not null cosumer, there is no null consumer, hence create new null consumer
         */
        UpdateNULLConsumerDescriptor(&delivery);
        /* Update the global null ts and null nw id's */
        null_network_id = ts_ref.original_network_id;
        null_ts_id = ts_ref.transport_stream_id;
        g_null_descriptor_updated = TRUE;

        if(IsNullConsumerPresent())
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionHtUpdateOnSignalLoss",
                "null consumer exists, hence it need to be destroyed"));

            ret_status = XCDestroyNullConsumer();
            if(OK != ret_status)
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionHtUpdateOnSignalLoss",
                    "XCDestroyNullConsumer is failed"));
                break;
            }
        }

#if defined (CORE_XCONN_LEVEL3_DBG) && defined (PRINTF_SUPPORTED)
        XCXconnStatusDebug();
#endif
        /* Check for NULL consumer creation*/
        ret_status = XCCheckNullConsumer(&ref_xconnection);
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionHtUpdateOnSignalLoss",
            "ret_status = %d", ret_status));

        if(OK != ret_status)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionHtUpdateOnSignalLoss",
                "XCCheckForNullConsumerCreation is failed"));
            break;
        }
    }
    while(0);
}

/*******************************************************************************
 *
 *  Function Name : CheckSignalstrengthforHT
 *  Description   : This function will get signal strength and Quality
 *
 *  Parameters    : input CORE_CONNECTION
 *                         output PL_SIGNAL_QUALITY_XT
 *
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS GetSignalStrength(XCONNECTION xconnection, UBYTE *signal_strength)
{
    XC_FRONTEND_PRODUCER *pprod = NULL;
    CORE_CONNECTION *pcc = NULL;
    RF_FRONT_ENDS front_end;
    STATUS status = NOT_OK;
    HDI_STATUS hdi_status = NOT_OK;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetSignalStrength", "entry"));

    if (XCGetCoreConnection(xconnection, &pcc) == OK)
    {
        pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);
#ifndef ENABLE_ISDBTb_SUPPORT
        if((pprod->current_service.delivery.tag == (UBYTE)DT_TERRESTRIAL_DELIVERY_SYSTEM) ||
           (pprod->current_service.delivery.tag == (UBYTE)DT_T2_TERRESTRIAL_DELIVERY_SYSTEM))
#else
        if(pprod->current_service.delivery.tag == (UBYTE)DT_ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM)
#endif /* !ENABLE_ISDBTb_SUPPORT */
            front_end = TERRESTRIAL;
        else if(pprod->current_service.delivery.tag == (UBYTE)DT_CABLE_DELIVERY_SYSTEM)
            front_end = CABLE;
        else
            front_end = SATELLITE;

        /* Get signal strength */
        hdi_status = HDIGetRfSignalStrengthXt(front_end, pcc->pprod->prod_device.dev_no,signal_strength);
        /* Intializing signal level with zero on failure */
        if (hdi_status == OK)
        {
            status = OK;
        }
        else
        {
            status = NOT_OK;
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetSignalStrength", "signal strength failed"));
        }
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetSignalStrength",
        "status = 0x%x signal_strength=%d", status, *signal_strength));

    }
    return status;
}

