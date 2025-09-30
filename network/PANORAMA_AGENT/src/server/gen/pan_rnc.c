/*
   Copyright (c) NDS Limited 2009

   P R O P R I E T A R Y  & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */


/*****************************************************************************\
  Include files
  \*****************************************************************************/
#include "pan_common.h"
#include "rnc_msg.h"
#include "rpa_man.h"
#include "pan_mt.h"
#include "pan_rnc.h"
#include "panmw_common.h"
#include "pan_conf.h"

static RNC_MSG_EVENT_LISTENER_H l_rnc_listener_h = RNC_MSG_EVENT_LISTENER_H_ILLEGAL;

/*****************************************************************************\
  Functions prototypes
 \*****************************************************************************/
static void CNR_cb_from_pan_mt (void *data)
{
	PANOS_DECLARE_FUNCTION("CNR_cb_from_pan_mt");
	PANOS_LOG_INFO("Get CNR from RNC - Start processing");
	RNC_MSG_FreeHandle(*((RNC_MSG_H*)data));
	TR069_RPA_NotifyConReq("");
}

static void RNC_cb(TMS_MSG_TARGET_ID function_id, RNC_MSG_H msg_h, RNC_MSG_EVENT_TYPE event_type, RNC_MSG_EVENT_PAYLOAD *event_payload, uint32_t prv_data)
{
	PANOS_DECLARE_FUNCTION("RNC_cb");
	SYSTEM_STATUS sysStatus;
	if (function_id == TMS_MSG_TARGET_ID_PANORAMA_AGENT && event_type == E_RNC_MSG_EVENT_TYPE_NEW_MSG)
	{
		/* context switch to pan_mt */
		sysStatus = PAN_MT_CallByVal(CNR_cb_from_pan_mt, &msg_h, sizeof(msg_h)); E( sysStatus );
	}
E_EXIT:
	return;
}

SYSTEM_STATUS PAN_RNC_Init( void )
{
	PANOS_DECLARE_FUNCTION("PAN_RNC_Init");
	SYSTEM_STATUS sysStat = PAN_STATUS_OK;
	if ( PAN_CONF_ATTR_Get( PANMW_ATTR_CODE_B_GENERIC__USE_TMS )->ds.boolean )
	{
		PANOS_LOG_INFO("PAN TMS Enabled");
		sysStat = RNC_MSG_Init();
                E_AB_SET(!IS_ERR(sysStat),sysStat,PAN_STATUS_OK);
		sysStat = RNC_MSG_RegisterEventListener (TMS_MSG_TARGET_ID_PANORAMA_AGENT, RNC_cb,	0u,	&l_rnc_listener_h);
                E_AB_SET(!IS_ERR(sysStat),sysStat,PAN_STATUS_OK);
	}
E_EXIT:
        if (!IS_OK(sysStat))
        {
            PANOS_LOG_ERROR("Could not initiate RNC CNR");
        }
	return sysStat;
}

void PAN_RNC_Term( void )
{
	PANOS_DECLARE_FUNCTION("PAN_RNC_Term");
	if (l_rnc_listener_h!=RNC_MSG_EVENT_LISTENER_H_ILLEGAL) /* in order to tolerate server not open */
	{
		(void) RNC_MSG_UnregisterEventListener (l_rnc_listener_h);
		l_rnc_listener_h=RNC_MSG_EVENT_LISTENER_H_ILLEGAL;
	}
	(void) RNC_MSG_Term();
}
