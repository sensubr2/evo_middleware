/**********************************************************************
*
* Copyright (c) Cisco Systems Inc. 2018
*
* P R O P R I E T A R Y  &  C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with any other
* associated intellectual property rights are vested in Cisco Systems and may
* not be used except in accordance with the terms of the license that you have
* entered into with Cisco Systems Inc.. Use of this material without an express
* license from Cisco Systems Inc. shall be an infringement of copyright and any
* other intellectual property rights that may be incorporated with this
* material.
*
***********************************************************************
*
* Project Name             : DBS
* Task/Module Name         : RF4CE OTA
* File Name                : rf4ce_event.c
* Author                   : apradiph
* Description              : Handles the events notified internal to the
                             RF4CE APP Process
***********************************************************************/
#include "stdint.h"

/* General includes */
#include "type.h"
#include "stdint.h"

/* API includes */
#include "apitype.h"

#include "rf4ceapp_common.h"
#include "rf4ceapp_types.h"
#include "SWupgradeService.h"
#include "rf4ce_mw_service.h"
#include <pthread.h>
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "rf4ce_event.h"
#include "SWupgrade_common.h"

/* RF4CE  ITC queue */
static SYSTEMITC_API_QUEUE g_rf4ce_queue_int_thread;


/******************************************************************************************
* Function: HandleRF4CEEvent
******************************************************************************************/
/*!
*
* \brief      This API handles the events posted to RF4CEInternalThread
*
* \param[in]  event            -   events notified to RF4CEInternalThread
* \param[in]  payload          -   payload posted from source thread
* \param[in]  payload_Size     -   size of the payload
*
* \param[out] None
*
*
* \return     RF4CE_STATUS
******************************************************************************************/
RF4CE_STATUS HandleRF4CEEvent(uint32_t event, void *payload, uint32_t payload_Size)
{
    RF4CE_STATUS status = RF4CEAPP_STATUS_FAILED;
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Entry"));

    RF4CEAPP_PROC_DBG(("DBGSWUPGRD: Event[0x%X] payload_Size[%d]", event, payload_Size));

    switch(event)
    {
        case EV_RF4CE_DATA_NOTIFY:
        {
            RF4CEAPP_PROC_DBG(("DBGSWUPGRD: Event is EV_RF4CE_DATA_NOTIFY" ));
            status = (RF4CE_STATUS)RetrieveRf4ceData(payload);
        }
        break;

        case EV_RF4CE_SWUPGRADE_TIMER_EXPIRED:
        {
            RF4CEAPP_PROC_DBG(("DBGSWUPGRD:Event is EV_RF4CE_SWUPGRADE_TIMER_EXPIRED" ));
            HandleSwupgradeTimerExpiry(payload);
        }
        break;

        default:
        {
            RF4CEAPP_PROC_DBG(("HandleRF4CEEvent: Event not handled "));
        }
        break;
    }

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Exit  status=0x%X", status));
    return status;
}

/******************************************************************************************
* Function: RF4CEInternalThread
******************************************************************************************/
/*!
*
* \brief      This API will initialise the UAPI library
*             Creates the thread which supports notification of signals from mw process
*             Creates the thread which handles invokation SWUpgrade interfaces from mw process
*
* \param[in]  None
* \param[out] None
*
*
* \return     RF4CE_STATUS
******************************************************************************************/
void RF4CEInternalThread(void)
{
    RF4CE_STATUS status = RF4CEAPP_STATUS_FAILED;
    uint32_t event;
    uint8_t payload [SYSTEMITC_API_MAX_PAYLOAD_SIZE];
    uint32_t payload_size = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
    uint8_t event_queue_active = FALSE;

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Entry"));

    /* create event queue */
    status = SYSTEMITC_API_CreateEventQueue(&g_rf4ce_queue_int_thread);
    event_queue_active = TRUE;

    while(1)
    {
        status = SYSTEMITC_API_PendEvent(&g_rf4ce_queue_int_thread,  SYSTEMITC_API_PEND_FOREVER);
        if (SYSTEM_STATUS_IS_OK(status))
        {
            payload_size = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
            SYSTEMITC_API_ReadEvent(&g_rf4ce_queue_int_thread, &event, payload, &payload_size);
            HandleRF4CEEvent(event, payload, payload_size);
        }
    }
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Exit  status=0x%X", status));
}


/******************************************************************************************
* Function: Rf4ceappPostEvent
******************************************************************************************/
/*!
*
* \brief      This API posts the data vaialble event to RF4CE App's internal thread event
*
* \param[in]  payload
* \param[in]  event
* \param[in]  payload_Size

* \param[out] None
*
*
* \return     None
******************************************************************************************/
void Rf4ceappPostEvent(void *payload, uint32_t event, uint32_t payload_Size)
{
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Enter"));
    SYSTEMITC_API_PostEvent(&g_rf4ce_queue_int_thread, event, payload, payload_Size);
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Exit"));
}

