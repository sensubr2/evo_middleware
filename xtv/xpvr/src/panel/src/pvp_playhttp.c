/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Handles recorded content  http streaming related tasks


  ===========================================================================
  VSS file:    $Workfile: Pvp_playhttp.c $    $Revision: 16 $
  VSS last change:    $Author: Ruchid $    $Date: 01/02/2017 5:48p $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* project include files */
#include "pvp_common.h"
#include "pvp_gen.h"
#include "pvp_fsm.h"
#include "pvp_playhttp.h"
#include "pvr_type2str.h"
#include "type2str.h"
#include "dbag.h"
#include "pvr_utils.h"

/* system include files */
#include "alarm.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("PVP_PLAYHTTP", PVR)

/*****************************************************************************\
  \Variables
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS SetInvalidUI64 (XI64 *varToSet);
PRVFUNC XSTATUS PANEL_PlayHttpGetPositionInternal(_in_ XUSHORT con_entry,
                                                    _out_ XDURATION *pOffset);

PRVFUNC XSTATUS PANEL_PlayHttpSetPosition(_in_  XUSHORT     con_entry,
                                                _in_  XPOSITION_OFFSET    offset_type,
                                                _in_  XDURATION   offset,
                                                _in_  XBOOL   send_message);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

PUBFUNC XSTATUS PANEL_PlayHttpConfigure (
                                     _in_ XCONNID con_id,
                                     _in_ XLOCATOR *src,
                                     _in_ XLOCATOR *dest,
                                     _out_ XCONNECTION *pPlayHttp_xcon,
                                     _in_ XBOOL is_partial_streaming,
                                     _in_ XDURATION start_offset_in_ms,
                                     _in_ XDURATION end_offset_in_ms,
                                     _in_ XBOOL is_growing)
{
    XDEBUG_DEFINE_FUNC("PANEL_PlayHttpConfigure")
    XSTATUS status = X_OK;
    unsigned short con_entry;
    PANEL_Lock();
    /*
     Allocating an XCon entry in the cons array..
     Note that handling and freeing of the
     entry in the cons array is done through the state machine
    */
    status = PANEL_AllocXConEntry(&con_entry);
    if (status == X_OK)
    {
        PANEL_InitEntry(con_entry);
        cons[con_entry].con_id = con_id;
        cons[con_entry].con_type = PANEL_XCON_TYPE_PLAYHTTP;
        cons[con_entry].stop_mode = XSTOP_MODE_DEFAULT;
        cons[con_entry].specific.playhttp.is_partial_streaming = is_partial_streaming;
        cons[con_entry].specific.playhttp.start_offset_in_ms = start_offset_in_ms;
        cons[con_entry].specific.playhttp.end_offset_in_ms = end_offset_in_ms;
        cons[con_entry].specific.playhttp.is_growing = is_growing;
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
            *pPlayHttp_xcon = cons[con_entry].xcon;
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
    if ((status != X_OK) && (status!=XSTATUS_ASYNCHRONOUS) )
    {
        *pPlayHttp_xcon = 0;
    }
    XDEBUG_HIGH_REPORT_2(0u,"API ret xcon(%d) status(%d)", *pPlayHttp_xcon, status);
    PANEL_Unlock();
    return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_StopPlayHttp (_in_  XCONNECTION   xcon, _in_  XSTOP_MODE   stop_mode,_in_ XULONG  stop_reason)
{
    XDEBUG_DEFINE_FUNC("PANEL_StopPlayHttp")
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
        cons[con_entry].specific.playhttp.stop_reason = stop_reason;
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

PRVFUNC XSTATUS SetInvalidUI64 (XI64 *varToSet)
/*!<
  \Description: Set an XI64 type variable to the largest 64byte signed long value.
    This is used by metadata to signify an invalid packet number
  \Parameters:
  \- varToSet : the XI64 variable to set
  \Returns: X_OK
\*---------------------------------------------------------------------------*/
{
    XI64SetLong(varToSet, 0x7fffffff, 0xffffffff);
    return(X_OK);
}

PUBFUNC XSTATUS PANEL_PlayHttpSetSpeed(_in_  XCONNECTION play_xcon,
                                                _in_  XLONG speed)
{
    XDEBUG_DEFINE_FUNC("PANEL_PlayHttpSetSpeed")
    unsigned short con_entry;
    XSTATUS status;
    PANEL_Lock();
    XDEBUG_HIGH_REPORT_2(0u,"API Call xcon(%d) speed(%d)", play_xcon, speed);
    status = PANEL_GetEntryByXCon(play_xcon, &con_entry);

    if (status == X_OK)
    {
        status = XMW_CONN_SetSpeed (cons[con_entry].xcon, speed, PANEL_SPEED_SET_TAG);
        if (status == X_OK || status == XSTATUS_ASYNCHRONOUS)
        {
            /** if speed direction changed, clear last metadata packet received */
            if ((speed < 0 && cons[con_entry].specific.playhttp.requested_speed >= 0) ||
                (speed > 0 && cons[con_entry].specific.playhttp.requested_speed <= 0))
            {
                SetInvalidUI64(&cons[con_entry].specific.playhttp.new_ev_meta_packet);
                SetInvalidUI64(&cons[con_entry].specific.playhttp.new_ev_meta_offset);

            }
            /*TO DO the above*/
            /* Jot down the last requested speed */
            cons[con_entry].specific.playhttp.requested_speed = speed;
            if (status == XSTATUS_ASYNCHRONOUS)
            {
                status = X_OK;
                cons[con_entry].specific.playhttp.speed_requests_counter++;
            }
            else
            {   /* The status is X_OK we reached this point -> look at the previous if's */
                cons[con_entry].specific.playhttp.current_speed = speed;
                cons[con_entry].specific.playhttp.current_speed_valid = XTRUE;
            }
        }
    }
    else
    {
        XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", play_xcon);
    }
    XDEBUG_HIGH_REPORT_1(0u,"API RET status(%d)", status);
    PANEL_Unlock();
    return status;
}

PRVFUNC XSTATUS PANEL_PlayHttpSetPosition(_in_  XUSHORT     con_entry,
                                                _in_  XPOSITION_OFFSET    offset_type,
                                                _in_  XDURATION   offset,
                                                _in_  XBOOL   send_message)
/*!<
  \Description: Sets the position for a connection. Will handle the request counter and messages
                to the clients
  \Parameters:
  \- con_entry : The connection for the setting
  \- offset_type : The offset type (beginning, current or end)
  \- offset      : The offset (Dough!)
  \- send_message : Whether or not to send the clients a message of speed changed, in case
                    XMW_CONN_SetPosition returned OK. (ASYNC messages are always sent)
  \Returns: X_OK for success, All others indicate error
            Note: XSTATUS_ASYNCHRONOUS never returned
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PANEL_PlayHttpSetPosition")
    XSTATUS status;

    XDEBUG_EXTBEFORE_4(0u, "XMW_CONN_SetPosition. xcon:%u, offset_type:%d, offset:%d, request_tag:%u",
        cons[con_entry].xcon, offset_type, offset, PANEL_OFFSET_SET_TAG);

    status = XMW_CONN_SetPosition (cons[con_entry].xcon, offset_type, offset, PANEL_OFFSET_SET_TAG);

    XDEBUG_EXTAFTER_1(0u,"XMW_CONN_SetPosition. status:%d", status);

    if (status == X_OK || status == XSTATUS_ASYNCHRONOUS)
    {
        /* Now that I am changing position, it is valid to get a metadata notification for a later packet even if I
         * am rewinding.
         */
        SetInvalidUI64(&cons[con_entry].specific.playhttp.new_ev_meta_packet);
        SetInvalidUI64(&cons[con_entry].specific.playhttp.new_ev_meta_offset);

        /* Jot down the last requested offset */
        cons[con_entry].specific.playhttp.requested_offset          = offset;
        cons[con_entry].specific.playhttp.requested_offset_type     = offset_type;

        if (status == XSTATUS_ASYNCHRONOUS)
        {
            status = X_OK;
            cons[con_entry].specific.playhttp.position_requests_counter++;
        }
        else
        {   /* The status is X_OK we reached this point -> look at the previous if's */
            /* Record current position */
            cons[con_entry].specific.playhttp.current_offset = offset;
            cons[con_entry].specific.playhttp.current_offset_valid = XTRUE;
        }
    }
    return status;
}

PUBFUNC XSTATUS PANEL_PlayHttpAllowRelease(_in_  XCONNECTION    xcon, _in_ XULONG   stop_reason )
{
    XDEBUG_DEFINE_FUNC("PANEL_PlayHttpAllowRelease")
    unsigned short con_entry;
    XSTATUS status;
    PANEL_Lock();
    XDEBUG_HIGH_REPORT_1(0u,"API call xcon(%d)", xcon);
    status = PANEL_GetEntryByXCon(xcon,&con_entry);
    if (status == X_OK)
    {
        cons[con_entry].specific.playhttp.stop_reason = stop_reason;
        PANEL_Fsm(con_entry, PANEL_EVENT_USER_ALLOW_RELEASE, 0);
    }
    else
    {
        XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", xcon);
    }
    XDEBUG_HIGH_REPORT_1(0u,"API ret(%d)", status);
    PANEL_Unlock();
    return status;
}
/*===========================================================================*/
PUBFUNC void PANEL_HandleInternalPlayHttpEofMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry)
{
    XDEBUG_DEFINE_FUNC("PANEL_HandleInternalPlayHttpEofMsg")
    XDEBUG_HIGH_REPORT_1(0u,"Handling eof msg for xcon(%d)",PANEL_MSG_XCON(pMsg));
    switch (PANEL_MSG_EOF_POSITION(pMsg))
    {
        case XEOF_POSITION_END:
            PANEL_NotifyConAndType(con_entry, PANEL_MSG_PLAYHTTP_EOF_REACHED);
            break;
        case XEOF_POSITION_BEGIN:
            PANEL_NotifyConAndType(con_entry, PANEL_MSG_PLAYHTTP_BOF_REACHED);
            break;
        default:
            XDEBUG_ASSERT_ZERO("Unknown EOF msg");
    }
}

PRVFUNC XSTATUS PANEL_PlayHttpGetPositionInternal(_in_ XUSHORT con_entry,
                                                    _out_ XDURATION *pOffset)
/*!<
  \Description:
  \Parameters:
      \- con_entry : The xcon to test
      \- pOffset :   returned offset
  \Returns:
	X_OK - all is well (in async systems, if there is no stored position, X_ERROR is returned)
	Otherwise - an error happend
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PANEL_PlayHttpGetPositionInternal")
    XSTATUS status = X_OK;
    XDEBUG_EXTBEFORE_2(0u, "XMW_CONN_GetPosition. xcon:%u, request_tag:%d", cons[con_entry].xcon, PANEL_OFFSET_GET_TAG);

    status = XMW_CONN_GetPosition(cons[con_entry].xcon, PANEL_OFFSET_GET_TAG, pOffset);

    XDEBUG_EXTAFTER_2(0u, "XMW_CONN_GetPosition. status:%d, offset:%d", status, *pOffset);

    if (status == X_OK)
    {
        cons[con_entry].specific.playhttp.current_offset = *pOffset;
        cons[con_entry].specific.playhttp.current_offset_valid = XTRUE;
    }

    return status;
}

PUBFUNC XSTATUS PANEL_PlayHttpGetOffset(_in_ XCONNECTION play_xcon,
                                    _out_ XDURATION *pOffset)
{
    XDEBUG_DEFINE_FUNC("PANEL_PlayHttpGetOffset")
    unsigned short con_entry;
    XSTATUS status;

    PANEL_Lock();

    XDEBUG_HIGH_REPORT_1(0u,"API CALL xcon(%d)", play_xcon);

    status = PANEL_GetEntryByXCon(play_xcon, &con_entry);

    if (status == X_OK)
    {
        status = PANEL_PlayHttpGetPositionInternal(con_entry, pOffset);
    }
    else
    {
        XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", play_xcon);
    }

    if (status != X_OK)
    {
        *pOffset = 0;
    }

    XDEBUG_HIGH_REPORT_2(0u,"API RET offset(%d) status(%d)", *pOffset, status);

    PANEL_Unlock();

    return status;
}

PUBFUNC XSTATUS PANEL_PlayHttpGetSpeed(_in_ XCONNECTION play_xcon,
                                _out_ XLONG *pSpeed)
{
    XDEBUG_DEFINE_FUNC("PANEL_PlayHttpGetSpeed")
    unsigned short con_entry;
    XSTATUS status;

    PANEL_Lock();

    XDEBUG_HIGH_REPORT_1(0u,"API CALL xcon(%d)", play_xcon);

    status = PANEL_GetEntryByXCon(play_xcon, &con_entry);

    if (status == X_OK)
    {
        if (cons[con_entry].specific.playhttp.current_speed_valid)
        {
            *pSpeed = cons[con_entry].specific.playhttp.current_speed;
        }
        else
        {
            XDEBUG_WARNING_1(0u,"Speed not yet valid for xcon(%d)\n", play_xcon);
            status = XSTATUS_ERROR;
        }

    }
    else
    {
        XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", play_xcon);
    }


    if (status != X_OK)
    {
        *pSpeed = 0;
    }

    XDEBUG_HIGH_REPORT_2(0u,"API RET speed(%d) status(%d)", *pSpeed, status);

    PANEL_Unlock();

    return status;
}

PUBFUNC XSTATUS PANEL_PlayHttpSetOffset(_in_  XCONNECTION play_xcon,
                                        _in_  XPOSITION_OFFSET offset_type,
                                        _in_  XDURATION offset)
{
    XDEBUG_DEFINE_FUNC("PANEL_PlayHttpSetOffset")
    unsigned short con_entry;
    XSTATUS status;

    PANEL_Lock();

    XDEBUG_HIGH_REPORT_3(0u,"API Call xcon(%d) offset(%d) ofs_type(%d)", play_xcon, offset, offset_type);

    status = PANEL_GetEntryByXCon(play_xcon, &con_entry);

    if (status == X_OK)
    {
        status = PANEL_PlayHttpSetPosition(con_entry, offset_type, offset, XFALSE);
    }
    else
    {
        XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", play_xcon);
    }

    PANEL_Unlock();

    XDEBUG_HIGH_REPORT_1(0u,"API RET status(%d)", status);

    return status;
}


