/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Notification Service
*  Task/Module Name    :
*  File Name           :  NS_Client.c
*  Author              :
*  Originated          :
*
*  Description         :
*
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:     $$Date:   Nov 27 2013 16:26:10  $
*
******************************************************************************/

/*****************************************************************************
 Includes
 ****************************************************************************/
#include "type.h"

#include "memman_api.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "diag_log.h"

#include "systemalarm_private.h"
#include "asn1_plugin.h"

#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apievent.h"
#include "process.h"
#include "src_adpt_common.h"

#include "tms_msg_target_ids.h"
#include "ns.h"

/*****************************************************************************
 Defines
 ****************************************************************************/
#undef NS_DBG_INFO
#undef NS_DBG_ERROR
#define NS_DBG_INFO(params)    printf("[NS TEST] : "); printf params; printf("\n")//TODO :: correct me
#define NS_DBG_ERROR(params)    printf("[NS TEST] : "); printf params; printf("\n")//TODO :: correct me

#define SEND_NOTIFICATION_AFTER_MS  (10*1000)
#define CONFILCT_TEST_STRING        "Hi !!!!!This is Test PPS event string"

/*****************************************************************************
 Global statci varaibles
 ****************************************************************************/
MSGSRC_CONTEXT *ptestCtx;

/*****************************************************************************
 Local Function prototype
 ****************************************************************************/
static void RNC_timer_callback(uint32_t timer_id, ALARM_TAG user_data);
static void RNC_MSGSRC_AddMessage(uint8_t * msg, uint32_t msg_size );
static void rnc_adpt_listenerCb(void *pData, size_t msg_len);

RNC_MSG_STAT RNC_TEST_ADPTR_Init(MSGSRC_CONTEXT *context, uint32_t prv_data);

/*****************************************************************************
 Function defintion
 ****************************************************************************/

void startRNCTestTimer(void)
{
    uint32_t timer_id;

    SetTimerCallbackWithUserData( SEND_NOTIFICATION_AFTER_MS,
                                  NULL,
                                  RNC_timer_callback,
                                  &timer_id );
}

static void RNC_timer_callback(uint32_t timer_id, ALARM_TAG user_data)
{
    RNC_MSG_STAT    status = RNC_MSG_STATUS_OK;

    RNC_ASN1_ENC_PLUGIN     asn1_plugin;
    NS_DBG_INFO(("RNC_timer_callback Entered"));

    /* Encode the message and  */
    status = RNC_ASN1_PLUGIN_Encode( &asn1_plugin, TMS_MSG_TARGET_ID_PPS_EVENTS,
                                0xCCBB, CONFILCT_TEST_STRING, (strlen(CONFILCT_TEST_STRING)+1));

    if(status == RNC_MSG_STATUS_OK)
    {
        NS_DBG_INFO(("RNC_ASN1_PLUGIN_Encode encoded SUCCESSfully"));
        RNC_MSGSRC_AddMessage( asn1_plugin.buffer, asn1_plugin.encodedSize );
    }
    else
    {
        NS_DBG_INFO(("RNC_ASN1_PLUGIN_Encode encoded failed"));
    }

    RNC_ASN1_PLUGIN_Encode_Free(&asn1_plugin);

    return;
}

RNC_MSG_STAT RNC_TEST_ADPTR_Init(MSGSRC_CONTEXT *context, uint32_t prv_data)
{
    ptestCtx = context;
    return RNC_MSG_STATUS_OK;
}

static void rnc_adpt_listenerCb(void *pData, size_t msg_len)
{
    //RNC_SRC_MessageReceiveCb(data, length, RNC_MSG_DELIVERED_VIA_MPEG_MECHANISM );
    ptestCtx->deliverMsgCb( pData, msg_len, RNC_MSG_DELIVERED_VIA_MPEG_MECHANISM );
    return;
}

static void RNC_MSGSRC_AddMessage(uint8_t * msg, uint32_t msg_size )
{
    RNC_MT_CallByVal(rnc_adpt_listenerCb, (const void*)msg, msg_size);
}

