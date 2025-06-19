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
*  Project Name        :  QR Code
*  Task/Module Name    :  QR MONITOR
*  File Name           :  QRtask.c
*  Author              :
*  Originated          :  
*
*  Description         : The QR module
*                      :
*
******************************************************************************
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "xt_t048.h"
#include "ucos.h"

#include "apitype.h"
#include "coretask.h"
#include "apiqrcode.h"

#include "qrlog.h"
#include"qrevent.h"

/* SYSTEM TIMEOUT */
#define NO_TIMEOUT 0    /* queue timeout value */


/* Event handler structure */
typedef struct sys_event_handler
{
    ULONG event;
    STATUS (*Handler)(void *payload);
}EVENT_HANDLER;

/* Define QRCode MONITOR queue */
OS_EVENT *QR_CODE_EV_QUEUE;

/* Define the QR event handler table */

static EVENT_HANDLER QRCode_handler[] =
{
        {EV_GENERATE_QR_CODE_BITMAP,        ActionCreateQRCodeBitmap},
        {QC_CODE_INT_OFFSET,                NULL} /* terminate list */
};


/*******************************************************************************
 *
 *  Function Name : QRCodeTask
 *  Description   : The QR code task event handler to handle QR code generation
 *                                  request.
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void QrCodeTask(void *data)
{
    UBYTE err;
    STATUS handler_status;
    ULONG event;
    EVENT_HANDLER *h;
    OSMsg *msg;
    void *payload;

    /* Wait for the task syncronisation semaphore */
    QR_LOG_FN_ENTRY(("QR TASK entry"));
    while (1)
    {
        msg = OSQPend(QR_CODE_EV_QUEUE, NO_TIMEOUT, &err);
        if(msg != NULL)
        {
            event = msg->msg_ev;
            payload = msg->msg_pl;

            /* set handler location and find the event handler if possible */
            h = QRCode_handler;
            handler_status = NOT_OK;
            while(h->Handler)
            {
                if (event == h->event)  /* found handler */
                {
                    handler_status = (*h->Handler)(payload);
                    break; /* from while loop */
                }
                else
                {
                    h++; /* try next handler */
                }
            }
        OSFreeMsgBuffer(msg);
        }
    }
    QR_LOG_FN_EXIT(("QR TASK exit"));
}

