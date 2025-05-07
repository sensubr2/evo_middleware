/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV
*  Task/Module Name    :  trgtask
*  File Name           :  trgevent.h
*  Author              :  Richard Mckee
*  Originated          :  27/11/03
*
*  Description         :  Internal XTV events to Event Trigger task.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   CERQUEIA  $$Date:   17 Dec 2003 15:50:06  $
*
******************************************************************************/ 

#ifndef TRGEVENT_HEADER
#define TRGEVENT_HEADER

#define TRG_EV_OFFSET                       0xB0000000UL

#define TRG_EV_NONE                         (TRG_EV_OFFSET + 0x01)

#define TRG_EV_SYNC_RETURN                  (TRG_EV_OFFSET + 0x02)

typedef struct
{
    STATUS status;
} TRG_PL_SYNC_RETURN;

#define TRG_EV_START_MONITORING             (TRG_EV_OFFSET + 0x03)

typedef struct rec_pl_start_monitoring
{
  XCONNECTION xconnection;
} TRG_PL_START_MONITORING;


#define TRG_EV_EIT_ACQUIRED                 (TRG_EV_OFFSET + 0x04)

typedef struct rec_pl_eit_acquired
{
    TAG eit_handle;
    /* CQ:791200 */
    BOOLEAN internal_event;
}TRG_PL_EIT_ACQUIRED;

#define TRG_EV_STOP_MONITORING              (TRG_EV_OFFSET + 0x05)

typedef struct trg_pl_stop_monitoring
{
  XCONNECTION xconnection;
} TRG_PL_STOP_MONITORING;

#define TRG_EV_PURCHASE_DATA_BUNDLE (TRG_EV_OFFSET + 0x06)

 typedef struct trg_pl_purchase_data_bundle
{
 	DVB_EVENT_REF event_ref;
	TAG connection;
	void* purchase_data_bundle_tag;
}TRG_PL_PURCHASE_DATA_BUNDLE;

#endif /* TRGEVENT_HEADER */


