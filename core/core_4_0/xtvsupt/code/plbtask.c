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
*  Task/Module Name    :  XTV. Playback
*  File Name           :  plbtask.c
*  Author              :  Anxo Cerqueiro
*  Originated          :  07/10/03 13:35:55
*
*  Description         :  Specific task to deal with playback issues.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   dharmendrap  $$Date:   Jul 04 2007 15:04:56  $
*
******************************************************************************/

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coretask.h"
#include "plbsvm.h"
#include "coredbg.h"

/* Intramodule includes */
#include "plbevent.h"
#include "plbfile.h"


#define NO_TIMEOUT 0    /* queue timeout value */

/* Event handler structure */
typedef struct sys_event_handler
{
    ULONG event;
    STATUS (*Handler)(void *payload);
}EVENT_HANDLER;

/* Define the Playback Task queue */
OS_EVENT *PLB_EV_QUEUE;

/* Define the Playback event handler table */
static EVENT_HANDLER plb_handler[] =
{
    {PLB_EV_CONFIG_PLAYBACK,            ActionConfigPlayback},
    {PLB_EV_START_PLAYBACK,             ActionStartPlayback},
    {PLB_EV_STOP_PLAYBACK,              ActionStopPlayback},
    {PLB_EV_END_PLAYBACK,               ActionEndPlayback},
    {PLB_EV_SET_PLAY_POSITION,          ActionSetPlayPosition},
    {PLB_EV_GET_PLAY_POSITION,          ActionGetPlayPosition},
    {PLB_EV_SET_PLAY_SPEED,             ActionSetPlaySpeed},
    {PLB_EV_BEGINNING_OF_FILE,          ActionBeginningOfFile},
    {PLB_EV_END_OF_FILE,                ActionEndOfFile},
    {PLB_EV_CA_SERVICE_STATUS,          ActionPlayCaStatus},
    {PLB_EV_VIDEO_STATUS,               ActionPlayVideoStatus},
    {PLB_EV_AUDIO_STATUS,               ActionPlayAudioStatus},
    {PLB_EV_SIMULATE_PLAY_SPEED,        ActionSimulatePlaySpeed},
    {PLB_EV_NW_READ_TIMEOUT,            ActionNwReadTimeout},
    {PLB_EV_GET_PLAY_POSITION_EX,       ActionGetPlayPositionEx},
    {PLB_EV_NONE,                       NULL} /* terminate list */
};

static void InitialisePlayback(void);

#ifdef ENABLE_EVENT_PROFILING

static EVENT_INFO_NODE plb_events[PLB_MAX_EVENT+1];
EVENT_PROFILING plb_event_profile = {
                                        "PlayBack",
                                        PLB_MAX_EVENT,
                                        0,
                                        plb_events
                                     };
#endif /* ENABLE_EVENT_PROFILING */

/*******************************************************************************
 *
 *  Function Name : PlaybackCoreTask
 *  Description   : Playback task event handler.
 *  Parameters    :
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void PlaybackCoreTask(void *data)
{
    EVENT_HANDLER *h;
    PLB_PL_SYNC_RETURN return_payload;
    OSMsg *msg;
    UBYTE err;
    ULONG event;
    void *payload;
    STATUS handler_status;
    PLB_PL_GET_PLAY_POSITION *pld_play_position;
    PLB_PL_GET_PLAY_POSITION_EX *pl_pos;

    /* Wait for the task syncronisation semaphore */
    OSSemPend (task_sync_sem, 0,  &err);

    InitialisePlayback();

    /* Now return the semaphore back to the system */
    OSSemPost(task_sync_sem);

    /* Enter an endless loop */
    while (1)
    {
        /* wait to extract an event from the HDD queue */
        /* wait indefinately if required */
        msg = OSQPend(PLB_EV_QUEUE, NO_TIMEOUT, &err);


        /* Used for event profiling */
        EVENT_TRACE_SET_IN_TIME(plb_event_profile, msg->msg_ev);


        event = msg->msg_ev;
        payload = msg->msg_pl;

        /* set handler location and find the event handler if possible */
        h = plb_handler;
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

        /* If using a pending mailbox then get the function status and */
        /* return it to the sender */
        if (msg->mailbox)
        {
            return_payload.status = handler_status;
            if (event == PLB_EV_GET_PLAY_POSITION)
            {
                pld_play_position = (PLB_PL_GET_PLAY_POSITION *)payload;
                return_payload.position = pld_play_position->position;
            }
            else if (event == PLB_EV_GET_PLAY_POSITION_EX)
            {
                pl_pos = (PLB_PL_GET_PLAY_POSITION_EX *)payload;
                return_payload.position = pl_pos->position;
            }

            OSSyncResponse(&return_payload, sizeof(return_payload), msg->mailbox,
                            PLB_TASK, 0, PLB_EV_SYNC_RETURN, msg->mb_count);
        }
        /* Free the messagebuffer if there is a message */
        if (msg)
        {
            OSFreeMsgBuffer(msg);
        }


        /* Used for event profiling */
        EVENT_TRACE_SET_OUT_TIME(plb_event_profile);


    }
}

/*******************************************************************************
 *
 *  Function Name : InitialisePlayback
 *  Description   : Initialise Playback structures
 *  Parameters    : NONE
 *  Changes       : playback_files
 *  Returns       : NONE
 *
 ******************************************************************************/
static void InitialisePlayback(void)
{
    InitPlaybackStructures();
}

