/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================

  ===========================================================================
  VSS file:    $Workfile: PvP_httpPlay.c $    $Revision: 0 $
  VSS last change:    $Author: Sabitha$    $Date: 2013-10-24

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* project include files */
#include "pvp_common.h"
#include "pvp_gen.h"
#include "pvp_fsm.h"
#include "pvp_httpplay.h"
#include "pvr_type2str.h"
#include "type2str.h"
#include "alarm.h"




/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("PVP_HTTPPLAY", PVR)


#ifndef UNUSED_ARG
#define UNUSED_ARG(a) {(void)(a);}
#endif


#define PANEL_HTTPPLAY_ALARM_FREQ_IN_MILLI 1000   /* Frequency of the  alarm */

#define HTTP_PLAY_MAX_SPEED (1000000)             /* Max allowed speed in the system */
#define HTTP_PLAY_MIN_SPEED (-1000000)                /* Min allowed speed in the system */



/*=====================================================================================*/
PUBFUNC XSTATUS PANEL_HttpPlayConfigure (
                                     _in_   XCONNID    con_id,
                                     _in_  XLOCATOR    *src,
                                     _in_  XLOCATOR    *dest,
                                     _in_  XULONG session_hdl,
                                     _in_  XLONG    speed,
                                     _out_ XCONNECTION    *phttpPlay_xcon)
{
        XDEBUG_DEFINE_FUNC("PANEL_HttpPlayConfigure")
                XSTATUS            status = X_OK;
        unsigned short    con_entry;

#ifndef XTVSER_CONFIG_SUPPORT_MULTI_STREAM_REC
#ifdef XDEBUG_LEVEL_EAPI_ENABLED
        XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";   
        XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";   
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */
#endif /* !XTVSER_CONFIG_SUPPORT_MULTI_STREAM_REC */

        PANEL_Lock();

        XDEBUG_HIGH_REPORT_2(0u,"API call con_id(%d) speed(%d) )",
                        con_id, speed);


        /*
           Allocating an XCon entry in the cons array..
           Note that handling and freeing of the
           entry in the cons array is done through the state machine
           */
        status = PANEL_AllocXConEntry(&con_entry);

        if (status == X_OK)
        {
                PANEL_InitEntry(con_entry);

                cons[con_entry].con_id                    =    con_id;
                cons[con_entry].con_type                =    PANEL_XCON_TYPE_HTTPPLAY;

                cons[con_entry].specific.httpplay.current_speed     = speed;
                cons[con_entry].specific.httpplay.speed_requests_counter = 0;
                cons[con_entry].specific.httpplay.session_handle = session_hdl;

                TYPE2STR_EAPI_XLOCATOR (src, src_str);
                TYPE2STR_EAPI_XLOCATOR (dest, dest_str);

                XDEBUG_EXTBEFORE_5(0u, "XMW_CONN_Configure. con_id:%d, src:%s, dest:%s, sharing xcon:%u, recourse type:%u",
                                con_id, src_str, dest_str, XCONNECTION_INVALID, XRESOURCE_TYPE_UNSPECIFIED);

                status = XMW_CONN_Configure (
                                con_id,
                                src,
                                dest,
                                &cons[con_entry].xcon,
                                XCONNECTION_INVALID,
                                XRESOURCE_TYPE_UNSPECIFIED
                                );

                XDEBUG_EXTAFTER_2(0u, "XMW_CONN_Configure. status:%d, xcon:%u", status, cons[con_entry].xcon);

                if (status == X_OK || status == XSTATUS_ASYNCHRONOUS)
                {
                        *phttpPlay_xcon = cons[con_entry].xcon;

                        /* Debug print out for Log analyzer (relates the XCON and the TUNER) -
                           In playback this printout is done for completeness */
                        XDEBUG_HIGH_REPORT_2(0u,"con_id(%s) got xcon(%d)", TYPE2STR_XConnID(con_id), cons[con_entry].xcon);

                        PANEL_Fsm(con_entry,PANEL_EVENT_USER_CONFIGURE, 0);

                        /* If the configure succeeded immediatly, we need to
                           inform the state machine of this, simulating a configure
                           success
                           */
                        if (status == X_OK)
                        {
                                PANEL_Fsm(con_entry, PANEL_EVENT_CONNECTED_OK, 0);
                        }
                }
                else
                {
                        /* configure failed -> no xconnection has been created,
                           free the xcon entry */
                        PANEL_FreeXConEntry(con_entry);
                }

        }
        else
        {
                XDEBUG_ASSERT_ZERO("cons full");
                status = XSTATUS_ERROR;
        }

        if (status == XSTATUS_ASYNCHRONOUS)
        {
                status = X_OK;
        }

        if (status != X_OK)
        {
                *phttpPlay_xcon = 0;
        }

        XDEBUG_HIGH_REPORT_2(0u,"API ret xcon(%d) status(%d)", *phttpPlay_xcon, status);

        PANEL_Unlock();

        return status;

}




PUBFUNC XSTATUS PANEL_HttpPlayStop (_in_  XCONNECTION    xcon, _in_  XSTOP_MODE   stop_mode,_in_ XULONG     stop_reason)
{

        XDEBUG_DEFINE_FUNC("PANEL_HttpPlayStop")

                unsigned short con_entry;
        XSTATUS status;

        PANEL_Lock();

        XDEBUG_HIGH_REPORT_2(0u,"API call xcon(%d) stop_mode(%d)", xcon, stop_mode);

        status = PANEL_GetEntryByXCon(xcon,&con_entry);

        if (status == X_OK)
        {
                /* Save the stop mode so down the road when the stop is actually requested from
                   48, we'll know which stop mode to use */
                cons[con_entry].stop_mode = stop_mode;
                cons[con_entry].specific.httpplay.stop_reason = stop_reason;
                PANEL_Fsm(con_entry, PANEL_EVENT_USER_STOP, 0);
        }
        else
        {
                XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", xcon);
        }

        XDEBUG_HIGH_REPORT_1(0u,"API ret(%d)", status);

        PANEL_Unlock();

        return status;


}


#if 0

void  XHSM_EventListener(HNSMC_SESSION_HANDLE session_handle,
                                HNSMC_EVENT_PAYLOAD *payload)

{
        XDEBUG_DEFINE_FUNC("XHSM_EventListner")

                XSTATUS stat =X_OK;

        PANEL_MESSAGE msg;
        XUSHORT pCon_entry;

        XDEBUG_HIGH_REPORT_1(0u,"XHSM_EventListner called. session_handle:%u",session_handle);

        /* Let's handle this message from the panel's task .. */
        PANEL_MSG_CLASS     (&msg) = PSC_MSG_CLASS;
        PANEL_MSG_TYPE        (&msg) = PANEL_INTERNAL_MSG_HTTPPLAY_HNSP;

        switch (payload->event)
        {
                case HNSMC_EVENT_SESSION_CREATED:

                        if (payload->hnsm_status ==  HNSM_STATUS_SUCCESS)
                        {

                                PANEL_MSG_HNSM_SESSION_HDL(&msg) =session_handle;
                                PANEL_MSG_HNSM_REASON(&msg) = HNSMC_EVENT_SESSION_CREATED;
                                PANEL_SendMsgInternal(&msg);

                        }
                        break;
                case  HNSMC_EVENT_SESSION_STARTED:

                        if (payload->hnsm_status == HNSM_STATUS_SUCCESS)
                        {

                                PANEL_MSG_HNSM_SESSION_HDL(&msg) =session_handle;
                                PANEL_MSG_HNSM_REASON(&msg) = HNSMC_EVENT_SESSION_STARTED;
                                PANEL_SendMsgInternal(&msg);

                        }

                        break;
                case  HNSMC_EVENT_SESSION_STOPPED:

                        if (payload->hnsm_status == HNSM_STATUS_SUCCESS)
                        {

                                PANEL_MSG_HNSM_SESSION_HDL(&msg) =session_handle;
                                PANEL_MSG_HNSM_REASON(&msg) = HNSMC_EVENT_SESSION_STOPPED;
                                PANEL_SendMsgInternal(&msg);

                        }

                        break;
                case    HNSMC_EVENT_SESSION_DESTROYED:

                        if (payload->hnsm_status == HNSM_STATUS_SUCCESS)
                        {

                                PANEL_MSG_HNSM_SESSION_HDL(&msg) =session_handle;
                                PANEL_MSG_HNSM_REASON(&msg) = HNSMC_EVENT_SESSION_DESTROYED;
                                PANEL_SendMsgInternal(&msg);

                        }

                        break;

                default:break;
                        /*TODO*/



        }

}

 /*---------------------------------------------------------------------------*/
 PUBFUNC void PANEL_HandleInternalHNSM_Session(_in_ XMSG *pMsg)

{

        /*Send message to plugin*/
        XDEBUG_DEFINE_FUNC("PANEL_HandleInternalHNSM_Session")


                if (PANEL_MSG_HNSM_REASON(pMsg) == HNSMC_EVENT_SESSION_CREATED)
                {
                        PANEL_NotifyHNSPSessionStatus(PANEL_MSG_HNSM_SESSION_HDL(pMsg),
                                        PANEL_MSG_HTTP_PLAY_HNSM_SESSION_CREATED);

                }
                else if(PANEL_MSG_HNSM_REASON(pMsg) == HNSMC_EVENT_SESSION_STARTED)
                {
                        PANEL_NotifyHNSPSessionStatus(PANEL_MSG_HNSM_SESSION_HDL(pMsg),
                                        PANEL_MSG_HTTP_PLAY_HNSM_SESSION_STARTED);
                }

                else if(PANEL_MSG_HNSM_REASON(pMsg) == HNSMC_EVENT_SESSION_STOPPED)
                {
                        PANEL_NotifyHNSPSessionStatus(PANEL_MSG_HNSM_SESSION_HDL(pMsg),
                                        PANEL_MSG_HTTP_PLAY_HNSM_SESSION_STOPPED);
                }
                else if(PANEL_MSG_HNSM_REASON(pMsg) == HNSMC_EVENT_SESSION_DESTROYED)
                {
                        PANEL_NotifyHNSPSessionStatus(PANEL_MSG_HNSM_SESSION_HDL(pMsg),
                                     PANEL_MSG_HTTP_PLAY_HNSM_SESSION_DESTROYED);
                }       



}

#endif

PUBFUNC void PANEL_HandleInternalHttpPlayEofMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry)
{
    XDEBUG_DEFINE_FUNC("PANEL_HandleInternalHttpPlayEofMsg")
    XDEBUG_HIGH_REPORT_1(0u,"Handling eof msg for xcon(%d)",PANEL_MSG_XCON(pMsg));
    switch (PANEL_MSG_EOF_POSITION(pMsg))
    {
        case XEOF_POSITION_END:
            PANEL_NotifyConAndType(con_entry, PANEL_MSG_HTTPPLAY_EOF_REACHED);
            break;
        case XEOF_POSITION_BEGIN:
            PANEL_NotifyConAndType(con_entry, PANEL_MSG_HTTPPLAY_BOF_REACHED);
            break;
        default:
            XDEBUG_ASSERT_ZERO("Unknown EOF msg");
    }
}


PUBFUNC XSTATUS PANEL_HttpPlaySetSpeed (_in_  XCONNECTION	xcon, _in_  XLONG speed)
{
    XDEBUG_DEFINE_FUNC("PANEL_HttpPlaySetSpeed")
    unsigned short con_entry;
    XSTATUS status;

    PANEL_Lock();

    XDEBUG_HIGH_REPORT_2(0u,"API Call xcon(%d) speed(%d)", xcon, speed);

    status = PANEL_GetEntryByXCon(xcon, &con_entry);

    if (status == X_OK)
    {
        status = XMW_CONN_SetSpeed (cons[con_entry].xcon, speed, PANEL_SPEED_SET_TAG);

        if (status == X_OK || status == XSTATUS_ASYNCHRONOUS)
        {

            /* Jot down the last requested speed */
            cons[con_entry].specific.httpplay.requested_speed = speed;

            if (status == XSTATUS_ASYNCHRONOUS)
            {
                status = X_OK;
                cons[con_entry].specific.httpplay.speed_requests_counter++;
            }
            else
            {   /* The status is X_OK we reached this point -> look at the previous if's */
                /* Record current speed */
                cons[con_entry].specific.httpplay.current_speed = speed;
                /* Send the speed message as the requested was executed already */
                PANEL_NotifySpeed(con_entry, speed);
            }
        }

    }
    else
    {
        XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", xcon);
    }

    XDEBUG_HIGH_REPORT_1(0u,"API RET status(%d)", status);

    PANEL_Unlock();
    return status;
}

/*===========================================================================*/
PUBFUNC void PANEL_HandleInternalHTTPPlaySpeedMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry)
{
    XDEBUG_DEFINE_FUNC("PANEL_HandleInternalHTTPPlaySpeedMsg")

    XLONG   speed = PANEL_MSG_SPEED(pMsg);

    XDEBUG_HIGH_REPORT_2(0u,"Handling VODPlay speed msg for xcon(%d) speed(%d)",
        PANEL_MSG_XCON(pMsg), speed);

    /* Discard any abnormal speeds.. This corrects bugs in OpenTV */
    if ((speed <= HTTP_PLAY_MAX_SPEED) && (speed >= HTTP_PLAY_MIN_SPEED))
    {

        switch (PANEL_MSG_TYPE(pMsg))
        {
            /* This is an answer to a set position.. dec counter, notify user .. etc.. */
            case PANEL_INTERNAL_MSG_48_SET_SPEED:
                /* Reduce counter only in case this is an answer to a set speed request */
                if (XDEBUG_CHECK1(cons[con_entry].specific.httpplay.speed_requests_counter > 0))
                {
                    cons[con_entry].specific.httpplay.speed_requests_counter--;
                }
                PANEL_NotifySpeed(con_entry, speed);
                break;

            /* No special behavior for the first get speed request */
            case PANEL_INTERNAL_MSG_48_GET_SPEED:
                break;

            /* External (unsolicited) position reports */
            case PANEL_INTERNAL_MSG_48_UNSO_SPEED:
                PANEL_NotifySpeed(con_entry, speed);
                break;


            default:
                XDEBUG_ASSERT_ZERO("Unkown message type");
        }

        /* In any case, remember the current offset */
        cons[con_entry].specific.httpplay.current_speed = speed;
    }
    else
    {
        XDEBUG_ERROR_1(0u,"xcon(%d) Discarding abnormal speed", PANEL_MSG_XCON(pMsg));
    }
}

