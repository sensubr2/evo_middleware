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
*  Project Name        :  Core4
*  Task/Module Name    :  XTV. Record
*  File Name           :  usbcamtask.c
*  Author                :  Ramesh Babu H
*  Originated          :  25/2/23
*
*  Description         :  Specific task to deal with USB CAM recording issues.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   Ramesh Babu H  $$Date:   Mar 03 2023 15:09:20  $
*
******************************************************************************/

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

#include "hditype.h"
#include "hdievent.h"
#ifdef CDI
#include "hdishim_pvr.h"
#endif

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coretask.h"
#include "coredbg.h"
#include "tv_core.h"

#include "usbcamtask.h"

#define NO_TIMEOUT 0    /* queue timeout value */

/* Event handler structure */
typedef struct sys_event_handler
{
    ULONG event;
    STATUS (*Handler)(void *payload);
}EVENT_HANDLER;

/* Define the Playback Task queue */
OS_EVENT *USB_CAM_EV_QUEUE;

/* Define the Playback event handler table */
static EVENT_HANDLER usb_cam_handler[] =
{
    {USB_CAM_EV_USB_CAM_OPEN,           ActionOpenUsbCam},
    {USB_CAM_EV_START_LIVE,                 ActionStartLiveUsbCam},
    {USB_CAM_EV_USB_CAM_STOP_LIVE,    ActionStopLiveUsbCam},
    {USB_CAM_EV_USB_CAM_CLOSE,          ActionCloseUsbCam},
    {USB_CAM_EV_NONE,                          NULL} /* terminate list */
};

static void InitialiseUsbCam(void);

#ifdef ENABLE_EVENT_PROFILING

#define USB_CAM_MAX_EVENT   (500)   /* USB CAM Events     */

static EVENT_INFO_NODE usb_cam_events[USB_CAM_MAX_EVENT+1];
EVENT_PROFILING usb_cam_event_profile = {
                                        "UsbCamTask",
                                        USB_CAM_MAX_EVENT,
                                        0,
                                        usb_cam_events
                                     };
#endif /* ENABLE_EVENT_PROFILING */

/*******************************************************************************
 *
 *  Function Name : UsbCamCoreTask
 *  Description   : USB CAM task event handler.
 *  Parameters    :
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void UsbCamCoreTask(void *data)
{
    EVENT_HANDLER *h;
    USB_CAM_SYNC_RETURN return_payload;
    OSMsg *msg;
    UBYTE err;
    ULONG event;
    void *payload;
    STATUS handler_status;

    /* Wait for the task syncronisation semaphore */
    OSSemPend (task_sync_sem, 0,  &err);

    InitialiseUsbCam();

    /* Now return the semaphore back to the system */
    OSSemPost(task_sync_sem);

   CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UsbCamCoreTask","Entry"));

    /* Enter an endless loop */
    while (1)
    {
        /* wait to extract an event from the HDD queue */
        /* wait indefinately if required */
        msg = OSQPend(USB_CAM_EV_QUEUE, NO_TIMEOUT, &err);


        /* Used for event profiling */
        EVENT_TRACE_SET_IN_TIME(usb_cam_event_profile, msg->msg_ev);


        event = msg->msg_ev;
        payload = msg->msg_pl;

        /* set handler location and find the event handler if possible */
        h = usb_cam_handler;
        handler_status = NOT_OK;
        while(h->Handler)
        {
            if (event == h->event)  /* found handler */
            {
		   CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UsbCamCoreTask","Processed Event"));
                handler_status = (*h->Handler)(payload);
                break; /* from while loop */
            }
            else
            {
                h++; /* try next handler */
            }
        }

        /* If using a pending mailbox then get the function status and */
        /* return it to the sender */
        if (msg->mailbox)
        {
            return_payload.status = handler_status;
            OSSyncResponse(&return_payload, sizeof(return_payload), msg->mailbox,
                            USB_CAM_TASK, 0, USB_CAM_EV_SYNC_RETURN, msg->mb_count);
		   CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UsbCamCoreTask","Sync Response"));
        }
        /* Free the messagebuffer if there is a message */
        if (msg)
        {
            OSFreeMsgBuffer(msg);
        }


        /* Used for event profiling */
        EVENT_TRACE_SET_OUT_TIME(usb_cam_event_profile);

    }
}

/*******************************************************************************
 *
 *  Function Name : InitialiseUsbCam
 *  Description   :InitialiseUsbCam
 *  Parameters    :
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void InitialiseUsbCam(void)
{
   CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UsbCamCoreTask","InitialiseUsbCam Entry"));
   InitUsbCamPmtStructures();
}

