/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Handles abr content playaback

  ===========================================================================
  VSS file:    $Workfile: Pvp_abrcontentplay.c $    $Revision:0 $
  VSS last change:    $Author: veerakumars $    $Date: 18/02/15 5:48p $    

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/


/* project include files */
#include "pvp_common.h"
#include "pvp_gen.h"
#include "pvp_fsm.h"
#include "pvp_abrcontentplay.h"
#include "pvr_type2str.h"
#include "type2str.h"
#include "dbag.h"
#include "pvr_utils.h"

/* system include files */
#include "alarm.h"


XDEBUG_DEFINE_FILE("PVP_ABRCONTENTPLAY", PVR)

#define PANEL_ABRCONT_PLAY_ALARM_FREQ_IN_MILLI 1000   /* Frequency of the VOD play alarm */


DEFINE_UNUSED_FUNCTION_VARIABLE_NAME;

PRVFUNC XSTATUS SetInvalidUI64 (XI64 *varToSet);

/*===========================================================================*/
  /* Function prototypes */
/*===========================================================================*/

PRVFUNC XSTATUS PANEL_AbrcontGetPositionInternal(_in_  XUSHORT   con_entry,
                                                 _in_ XPOSITION_OFFSET origin,
                                                 _out_ XDURATION *pOffset);
PRVFUNC XSTATUS PANEL_AbrcontPositionTimerSetup(void);
PRVFUNC XSTATUS PANEL_AbrcontAlarmCallback (struct _ALARM_REL *pTimer);
PRVFUNC XSTATUS SetInvalidUI64 (XI64 *varToSet);

PRVFUNC XSTATUS PANEL_AbrcontSetSpeedInternal(_in_  XUSHORT     con_entry,
                                           _in_  XLONG          speed,
                                           _in_  XBOOL          send_message);
PRVFUNC XSTATUS PANEL_AbrcontSetPositionInternal(_in_  XUSHORT      con_entry,
                                              _in_  XPOSITION_OFFSET    offset_type,
                                              _in_  XDURATION   offset,
                                              _in_  XBOOL   send_message);
/*===========================================================================*/
/* calls panel to stop a running xcon 
    parameters
    xcon - xconnection to be stopped
    stop_reason - reason set by uplayer for  stopping the session
    */
/*===========================================================================*/
PUBFUNC XSTATUS PANEL_AbrContStop(_in_  XCONNECTION xcon, _in_  XSTOP_MODE   stop_mode,_in_ XULONG  stop_reason)
{
    XDEBUG_DEFINE_FUNC("PANEL_AbrContStop")
        
    unsigned short con_entry;
    XSTATUS        status;

    PANEL_Lock();
    XDEBUG_HIGH_REPORT_2(0u,"API call xcon(%d) stop_mode(%d)", xcon, stop_mode);

    status = PANEL_GetEntryByXCon(xcon,&con_entry);
    if (status == X_OK)
    {
        /* Save the stop mode so down the road when the stop is actually requested from  48, we'll know which stop mode to use */
        cons[con_entry].stop_mode = stop_mode;
        cons[con_entry].specific.abrcontent.stop_reason = stop_reason;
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

/*===========================================================================*/
/* calls panel to configure a vod play xconnection
    parameters
    con_id - xcon type to be created
    src - source lcoator for panel configure
    dest - destination locator for panel configure
    speed - initial speed set
    offset_type - offset_type to set given position
    offset - play position to be set
    uplayer - is the session  triggered by uplayer
    play_xcon - out param. allocated xcon value returned by panel
    */
/*===========================================================================*/
PUBFUNC XSTATUS PANEL_AbrVodConfigure (
                                     _in_  XCONNID  con_id,
                                     _in_  XLOCATOR *src,
                                     _in_  XLOCATOR *dest,
                                     _in_  XLONG    speed,
                                     _in_  XPOSITION_OFFSET offset_type,
                                     _in_  XDURATION offset,
                                     _in_  XBOOL is_uplayer,
                                     _out_ XCONNECTION  *pPlay_xcon)
{
    XDEBUG_DEFINE_FUNC("PANEL_AbrContConfigure")
        
    XSTATUS         status = X_OK;
    unsigned short  con_entry;
    XUCHAR          src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";   
    XUCHAR          dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = ""; 

    PANEL_Lock();
    status = PANEL_AllocXConEntry(&con_entry);

    if (status == X_OK)
    {
        PANEL_InitEntry(con_entry);

        cons[con_entry].con_id                              =   con_id;
        cons[con_entry].con_type                            =   PANEL_XCON_TYPE_ABRCONTENT;

        cons[con_entry].specific.abrcontent.requested_speed       = speed;
        cons[con_entry].specific.abrcontent.requested_offset      = offset;
        cons[con_entry].specific.abrcontent.requested_offset_type = offset_type;

        cons[con_entry].specific.abrcontent.position_requests_counter = 0;
        cons[con_entry].specific.abrcontent.speed_requests_counter = 0;

        cons[con_entry].specific.abrcontent.current_offset_valid = XFALSE;
        cons[con_entry].specific.abrcontent.current_speed_valid = XFALSE;

        cons[con_entry].specific.abrcontent.pending_get_position = XFALSE;

        #ifdef XTVSER_CONFIG_SUPPORT_MULTI_STREAM_REC
        /* if there is support for multiple audio/subtitles stream */
            status = PANEL_PlayConfigureConn(   
                                             con_id,
                                             src,
                                             dest,
                                             speed,
                                             offset_type,
                                             offset,
                                             &cons[con_entry].xcon);

        #else /* !XTVSER_CONFIG_SUPPORT_MULTI_STREAM_REC*/
            TYPE2STR_EAPI_XLOCATOR (src, src_str);
            TYPE2STR_EAPI_XLOCATOR (dest, dest_str);

            XDEBUG_EXTBEFORE_5(0u, "XMW_CONN_Configure. con_id:%d, src:%s, dest:%s, sharing xcon:%u, recourse type:%u",
                con_id, src_str, dest_str, XCONNECTION_INVALID, XRESOURCE_TYPE_UNSPECIFIED);

            status = XMW_CONN_Configure (
                con_id,
                src,
                dest,
                pPlay_xcon,
                XCONNECTION_INVALID,
                XRESOURCE_TYPE_UNSPECIFIED
                );

            XDEBUG_EXTAFTER_2(0u, "XMW_CONN_Configure. status:%d, xcon:%u", status, cons[con_entry].xcon);
        #endif  /* XTVSER_CONFIG_SUPPORT_MULTI_STREAM_REC */

        
        if (status == X_OK || status == XSTATUS_ASYNCHRONOUS)
                {
        
                    cons[con_entry].xcon = *pPlay_xcon;
                    
                    /* Debug print out for Log analyzer (relates the XCON and the TUNER) -
                       In playback this printout is done for completeness */
                    XDEBUG_HIGH_REPORT_2(0u,"con_id(%s) got xcon(%d)", TYPE2STR_XConnID(con_id), cons[con_entry].xcon);
        
                    PANEL_Fsm(con_entry,PANEL_EVENT_USER_CONFIGURE, 0);
        
                    /* If the configure succeeded immediatly, we need to
                       inform the state machine of this, simulating a configure success  */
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
        *pPlay_xcon = 0;
    }

    XDEBUG_LOW_REPORT_2(0u,"API ret xcon(%d) status(%d)", *pPlay_xcon, status);
    PANEL_Unlock();
    return status;

}

/*===========================================================================*/
/* calls panel to configure a live play xconnection
    parameters
    con_id - xcon type to be created
    src - source lcoator for panel configure
    dest - destination locator for panel configure
    speed - initial speed set
    offset_type - offset_type to set given position
    offset - play position to be set
    uplayer - is the session  triggered by uplayer
    play_xcon - out param. allocated xcon value returned by panel
    */
/*===========================================================================*/
PUBFUNC XSTATUS PANEL_AbrLiveConfigure (
                                     _in_  XCONNID  con_id,
                                     _in_  XLOCATOR *src,
                                     _in_  XLOCATOR *dest,
                                     _in_  XLONG    speed,
                                     _in_  XPOSITION_OFFSET offset_type,
                                     _in_  XDURATION offset,
                                     _in_  XBOOL is_uplayer,
                                     _out_ XCONNECTION  *pLive_xcon)
{

    XDEBUG_DEFINE_FUNC("PANEL_AbrLiveConfigure")

    XSTATUS         status = X_OK;
    XUSHORT         con_entry;
#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR          src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
    XUCHAR          dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */


    PANEL_Lock();
    XDEBUG_LOW_REPORT_1(0u,"API call con_id(%d)", con_id);
    status = PANEL_AllocXConEntry(&con_entry);

    if (status == X_OK)
    {
        PANEL_InitEntry(con_entry);

        cons[con_entry].con_id                  =   con_id;
        cons[con_entry].con_type                =   PANEL_XCON_TYPE_ABRCONTENT;

        cons[con_entry].specific.abrcontent.requested_speed    = speed;
        cons[con_entry].specific.abrcontent.requested_offset   = offset;
        cons[con_entry].specific.abrcontent.requested_offset_type = offset_type;

        cons[con_entry].specific.abrcontent.position_requests_counter = 0;
        cons[con_entry].specific.abrcontent.speed_requests_counter = 0;
        cons[con_entry].specific.abrcontent.current_offset = 0;
        cons[con_entry].specific.abrcontent.current_speed = 0;
        cons[con_entry].specific.abrcontent.current_offset_valid = XFALSE;
        cons[con_entry].specific.abrcontent.current_speed_valid  = XFALSE;
        cons[con_entry].specific.abrcontent.pending_get_position = XFALSE;
        cons[con_entry].specific.abrcontent.is_ip_live        = XTRUE;
        cons[con_entry].specific.abrcontent.set_speed_offset_valid = XTRUE;
        cons[con_entry].specific.abrcontent.is_uplive = is_uplayer;

        #ifdef XDEBUG_LEVEL_EAPI_ENABLED
        TYPE2STR_EAPI_XLOCATOR (src, src_str);
        TYPE2STR_EAPI_XLOCATOR (dest, dest_str);
        XDEBUG_EXTBEFORE_4(0u, "XMW_CONN_Configure. con_id:%d, src:%s, dest:%s, recourse type:%u",
            con_id, src_str, dest_str,  XRESOURCE_TYPE_TUNER);
        #endif

        status = XMW_CONN_Configure (
            con_id,
            src,
            dest,
            &cons[con_entry].xcon,
            XCONNECTION_INVALID,
            XRESOURCE_TYPE_TUNER
            );

        XDEBUG_EXTAFTER_2(0u, "XMW_CONN_Configure. status:%d, xcon:%u", status, cons[con_entry].xcon);

        if (status == X_OK || status == XSTATUS_ASYNCHRONOUS)
        {
            *pLive_xcon = cons[con_entry].xcon;

            /* Debug print out for Log analyzer (relates the XCON and the TUNER) */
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
        *pLive_xcon = 0;
    }

    XDEBUG_HIGH_REPORT_2(0u,"API ret xcon(%d) status(%d)", *pLive_xcon, status);
    PANEL_Unlock();
    return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_AbrcontAllowRelease(_in_  XCONNECTION xcon, _in_ XULONG   stop_reason )
{
    XDEBUG_DEFINE_FUNC("PANEL_AbrcontAllowRelease")

    unsigned short con_entry;
    XSTATUS        status;

    PANEL_Lock();
    XDEBUG_HIGH_REPORT_1(0u,"API call xcon(%d)", xcon);
    status = PANEL_GetEntryByXCon(xcon,&con_entry);

    if (status == X_OK)
    {
        cons[con_entry].specific.abrcontent.stop_reason = stop_reason;  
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
/* sets the given speed on the pointed xcon    */
/*===========================================================================*/
PUBFUNC XSTATUS PANEL_AbrContSetSpeed(_in_  XCONNECTION abrcont_xcon,_in_  XLONG speed)
{
    XDEBUG_DEFINE_FUNC("PANEL_AbrContSetSpeed")
        
    unsigned short con_entry;
    XSTATUS        status;
    
    XDEBUG_HIGH_REPORT_2(0u,"API Call xcon(%d) speed(%d)", abrcont_xcon, speed);
    PANEL_Lock();

    status = PANEL_GetEntryByXCon(abrcont_xcon, &con_entry);
    XDEBUG_HIGH_REPORT_1(0u,"status after getting xcon entry [%d] ", status);

    if (status == X_OK)
    {
        status = PANEL_AbrcontSetSpeedInternal(con_entry, speed, XTRUE);
    }
    else
    {
        XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", abrcont_xcon);
    }

    XDEBUG_HIGH_REPORT_1(0u,"API RET status(%d)", status);
    
    status = PANEL_Unlock();
    XDEBUG_CHECK_ABORT( status == X_OK);    
    return status;
}

/*===========================================================================*/
/* sets the given position on the pointed xcon    */
/*===========================================================================*/
PUBFUNC XSTATUS PANEL_AbrcontSetPosition(_in_  XCONNECTION  abrcont_xcon,
                                     _in_  XPOSITION_OFFSET offset_type,
                                     _in_  XDURATION offset)

{
    XDEBUG_DEFINE_FUNC("PANEL_AbrcontSetOffset")
        
    unsigned short con_entry;
    XSTATUS        status;

    XDEBUG_HIGH_REPORT_3(0u,"API Call xcon(%d) offset(%d) ofs_type(%d) ", abrcont_xcon, offset, offset_type);

    PANEL_Lock();
    status = PANEL_GetEntryByXCon(abrcont_xcon, &con_entry);

    if (status == X_OK)
    {
        status = PANEL_AbrcontSetPositionInternal(con_entry, offset_type, offset, XTRUE);
    }
    else
    {
        XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", abrcont_xcon);
    }

    status = PANEL_Unlock();
    XDEBUG_CHECK_ABORT( status == X_OK);
    XDEBUG_HIGH_REPORT_1(0u,"API RET status(%d)", status);
    return status;
}

/*===========================================================================*/
/* gets the current duration for the pointed xcon    */
/*===========================================================================*/
PUBFUNC XSTATUS PANEL_AbrcontGetDuration(_in_  XCONNECTION abrcont_xcon,
                                   _out_ XULONG          *pDuration)
{
    XDEBUG_DEFINE_FUNC("PANEL_AbrcontGetDuration")
        
    unsigned short con_entry;
    XSTATUS        status;

    PANEL_Lock();
    XDEBUG_HIGH_REPORT_1(0u,"API CALL xcon(%d)", abrcont_xcon);
    status = PANEL_GetEntryByXCon(abrcont_xcon, &con_entry);

    if (status == X_OK)
    {
        if (cons[con_entry].specific.abrcontent.current_duration_valid)
        {
            *pDuration = cons[con_entry].specific.abrcontent.current_duration;
        }
        else
        {
            XDEBUG_WARNING_1(0u,"Duration not yet valid for xcon(%d)\n", abrcont_xcon);
            status = XSTATUS_ERROR;
        }

    }
    else
    {
        XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", abrcont_xcon);
    }


    if (status != X_OK)
    {
        *pDuration = 0;
    }

    XDEBUG_HIGH_REPORT_2(0u,"API RET duration(%d) status(%d)", *pDuration, status);
    status = PANEL_Unlock();
    XDEBUG_CHECK_ABORT( status == X_OK);
    return status;
}

/*===========================================================================*/
/* gets the playing position for the pointed xcon    */
/*===========================================================================*/
/*===========================================================================*/
/* gets the current speed for the pointed xcon    */
/*===========================================================================*/
PUBFUNC XSTATUS PANEL_AbrcontGetSpeed(_in_  XCONNECTION abrcont_xcon,
                                   _out_ XLONG          *pSpeed)
{
    XDEBUG_DEFINE_FUNC("PANEL_AbrcontGetSpeed")
        
    unsigned short con_entry;
    XSTATUS        status;

    PANEL_Lock();
    XDEBUG_HIGH_REPORT_1(0u,"API CALL xcon(%d)", abrcont_xcon);
    status = PANEL_GetEntryByXCon(abrcont_xcon, &con_entry);

    if (status == X_OK)
    {
        if (cons[con_entry].specific.abrcontent.current_speed_valid)
        {
            *pSpeed = cons[con_entry].specific.abrcontent.current_speed;
        }
        else
        {
            XDEBUG_WARNING_1(0u,"Speed not yet valid for xcon(%d)\n", abrcont_xcon);
            status = XSTATUS_ERROR;
        }

    }
    else
    {
        XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", abrcont_xcon);
    }


    if (status != X_OK)
    {
        *pSpeed = 0;
    }

    XDEBUG_HIGH_REPORT_2(0u,"API RET speed(%d) status(%d)", *pSpeed, status);
    status = PANEL_Unlock();
    XDEBUG_CHECK_ABORT( status == X_OK);
    return status;
}

/*===========================================================================*/
/* gets the playing position for the pointed xcon    */
/*===========================================================================*/
PUBFUNC XSTATUS PANEL_AbrcontGetPosition(_in_  XCONNECTION  abrcont_xcon,
                                     _in_ XPOSITION_OFFSET origin,
                                     _out_ XDURATION    *pOffset)
{
    XDEBUG_DEFINE_FUNC("PANEL_AbrcontGetPosition")
        
    unsigned short con_entry;
    XSTATUS        status;

    (void)PANEL_Lock();
    XDEBUG_HIGH_REPORT_1(0u,"API CALL xcon(%d)", abrcont_xcon);
    status = PANEL_GetEntryByXCon(abrcont_xcon, &con_entry);
    (void)PANEL_Unlock();
	
    if (status == X_OK)
    {
        status = PANEL_AbrcontGetPositionInternal(con_entry, origin, pOffset);
    }
    else
    {
        XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", abrcont_xcon);
    }

    if (status != X_OK)
    {
        *pOffset = 0;
    }

    XDEBUG_HIGH_REPORT_2(0u,"API RET offset(%d) status(%d)", *pOffset, status);
    return status;
}

/*===========================================================================*/
/* presets the given abr play xcon with cached speed and position    */
/*===========================================================================*/
PUBFUNC XSTATUS PANEL_AbrcontPreRunCon(_in_ XUSHORT con_entry)
{
    XDEBUG_DEFINE_FUNC("PANEL_AbrcontPreRunCon")

    XSTATUS status;
    if((cons[con_entry].specific.abrcontent.requested_speed != cons[con_entry].specific.abrcontent.current_speed)||( XFALSE == cons[con_entry].specific.abrcontent.current_speed_valid))
    {
	status = PANEL_AbrcontSetSpeedInternal(con_entry,
					       cons[con_entry].specific.abrcontent.requested_speed,
					       XFALSE);
	XDEBUG_ASSERT(status == X_OK);
    }
    
    /* Set the position */
    if((cons[con_entry].specific.abrcontent.requested_offset != cons[con_entry].specific.abrcontent.current_offset)||( XFALSE == cons[con_entry].specific.abrcontent.current_offset_valid))
    {
	status = PANEL_AbrcontSetPositionInternal(con_entry,
						  cons[con_entry].specific.abrcontent.requested_offset_type,
						  cons[con_entry].specific.abrcontent.requested_offset,
						  XFALSE);
	XDEBUG_ASSERT(status == X_OK);
    }
    
    return X_OK;
}

/*===========================================================================*/
/* calls core for setting the given xcon speed    */
/*===========================================================================*/
PRVFUNC XSTATUS PANEL_AbrcontSetSpeedInternal(_in_  XUSHORT     con_entry,
                                           _in_  XLONG          speed,
                                           _in_  XBOOL          send_message)
{
    
    XDEBUG_DEFINE_FUNC("PANEL_AbrcontSetSpeedInternal")
        
    XSTATUS status = X_OK;
    
    XDEBUG_EXTBEFORE_3(0u,"XMW_CONN_SetSpeed. xcon:%u ,speed:%d, request_tag:%d",
    cons[con_entry].xcon, speed, PANEL_SPEED_SET_TAG);

    status = XMW_CONN_SetSpeed (cons[con_entry].xcon, speed, PANEL_SPEED_SET_TAG);
    XDEBUG_LOW_REPORT_1(0u,"XMW_CONN_SetSpeed. status:%d", status);

    if (status == X_OK || status == XSTATUS_ASYNCHRONOUS)
    {
        /* Jot down the last requested speed */
        cons[con_entry].specific.abrcontent.requested_speed = speed;

        if (status == XSTATUS_ASYNCHRONOUS)
        {
            cons[con_entry].specific.abrcontent.speed_requests_counter++;
        }
        else
        {   /* The status is X_OK we reached this point -> look at the previous if's */
            /* Record current speed */
            cons[con_entry].specific.abrcontent.current_speed = speed;
            cons[con_entry].specific.abrcontent.current_speed_valid = XTRUE;
            /* Send the speed message as the requested was executed already */
            PANEL_NotifySpeed(con_entry, speed);
        }
    }
    return (status);
}

/*===========================================================================*/
/* calls core for setting the play position for a given xcon    */
/*===========================================================================*/
PRVFUNC XSTATUS PANEL_AbrcontSetPositionInternal(_in_  XUSHORT      con_entry,
                                              _in_  XPOSITION_OFFSET    offset_type,
                                              _in_  XDURATION   offset,
                                              _in_  XBOOL   send_message)
{
    XDEBUG_DEFINE_FUNC("PANEL_AbrcontSetPositionInternal")
        
    XSTATUS status = X_OK;

    XDEBUG_EXTBEFORE_4(0u, "XMW_CONN_SetPosition. xcon:%u, offset_type:%d, offset:%d, request_tag:%u",
    cons[con_entry].xcon, offset_type, offset, PANEL_OFFSET_SET_TAG);

    status = XMW_CONN_SetPosition (cons[con_entry].xcon, offset_type, offset, PANEL_OFFSET_SET_TAG);
    XDEBUG_EXTAFTER_1(0u,"XMW_CONN_SetPosition. status:%d", status);
    
    if (status == X_OK || status == XSTATUS_ASYNCHRONOUS)
    {
        /* Jot down the last requested offset */
        cons[con_entry].specific.abrcontent.requested_offset      = offset;
        cons[con_entry].specific.abrcontent.requested_offset_type  = offset_type;

        if (status == XSTATUS_ASYNCHRONOUS)
        {
            status = X_OK;
            cons[con_entry].specific.abrcontent.position_requests_counter++;
        }
        else
        {   /* The status is X_OK we reached this point -> look at the previous if's */
            /* Record current position */
            cons[con_entry].specific.abrcontent.current_offset = offset;
            cons[con_entry].specific.abrcontent.current_offset_valid = XTRUE;

            if (send_message)
            {
                /* Send the speed message as the requested was executed already */
                PANEL_NotifyPosition(con_entry, offset);
            }
        }
    }
    return status;
}

/*===========================================================================*/
/* presets the given abr play xcon with cached speed and position    */
/*===========================================================================*/
PRVFUNC XSTATUS PANEL_AbrcontGetPositionInternal(_in_  XUSHORT   con_entry,
                                                 _in_ XPOSITION_OFFSET origin,
                                                 _out_ XDURATION *pOffset)
{
    XDEBUG_DEFINE_FUNC("PANEL_AbrcontGetPositionInternal")
        
    XSTATUS status = X_OK;

    static PANEL_GET_POSITION_TYPE get_position_type = PANEL_GET_POSITION_SYNC;
                                    /* whether or not XMW_CONN_GetPosition
                                       may return an async answer, assume a
                                       synchronous system at init time */

    if (get_position_type == PANEL_GET_POSITION_SYNC)
    {
        XDEBUG_EXTBEFORE_2(0u, "XMW_CONN_GetPosition. xcon:%u, request_tag:%d", cons[con_entry].xcon, PANEL_OFFSET_GET_TAG);
        status = XMW_CONN_GetPositionEx(cons[con_entry].xcon, PANEL_OFFSET_GET_TAG, origin, pOffset);
        XDEBUG_EXTAFTER_2(0u, "XMW_CONN_GetPosition. status:%d, offset:%d", status, *pOffset);

		(void)PANEL_Lock();
        if (status == X_OK)
        {
            cons[con_entry].specific.abrcontent.current_offset = *pOffset;
            cons[con_entry].specific.abrcontent.current_offset_valid = XTRUE;
        }
        else if (status == XSTATUS_ASYNCHRONOUS)
        {
            /* Since the system is asynchronous set the polling */
            /* flag to indicate that the panel is waiting for   */
            /* an offset notification with a get tag.           */
            cons[con_entry].specific.abrcontent.pending_get_position = XTRUE;

            get_position_type = PANEL_GET_POSITION_ASYNC;

            XDEBUG_HIGH_REPORT_0(0u,"Found that XMW_CONN_GetPosition is returned : ASYNC\n");
        }
        else
        {
            /* Return an offset, if available. This is necessary in the case of VOD system shutdown,
               where the position is needed even though the middle ware cannot provide it.
             */
            if (cons[con_entry].specific.abrcontent.current_offset_valid)
            {
                *pOffset = cons[con_entry].specific.abrcontent.current_offset;
                status = X_OK;
            }
        }
		(void)PANEL_Unlock();
        
    }

    if (get_position_type == PANEL_GET_POSITION_ASYNC)
    {
		(void)PANEL_Lock();
        /* Return an offset, if available. */
        if (cons[con_entry].specific.abrcontent.current_offset_valid)
        {
            *pOffset = cons[con_entry].specific.abrcontent.current_offset;
            status = X_OK;
        }
        else
        {
            XDEBUG_WARNING_1(0u,"offset not available for xcon(%d)\n", cons[con_entry].xcon);
            status = XSTATUS_ERROR;
        }
		PANEL_AbrcontPositionTimerSetup();
		(void)PANEL_Unlock();
    }
    return status;
}

/*===========================================================================*/
/* 
  Description: Set an XI64 type variable to the largest 64byte signed long value.
        This is used by metadata to signify an invalid packet number
  Parameters:
    varToSet : the XI64 variable to set
    Returns: X_OK   */
/*===========================================================================*/
PRVFUNC XSTATUS SetInvalidUI64 (XI64 *varToSet)

{
    XI64SetLong(varToSet, 0x7fffffff, 0xffffffff);
    return(X_OK);
}

/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_AbrcontOnActive(_in_ XUSHORT con_entry)
{
    XDEBUG_DEFINE_FUNC("PANEL_AbrcontOnActive")
    /* A valid (cached) speed & offset values are required when entering the active
       state. Please note: We assume that async middlewares will finish processing the
       set speed and set position before we become active. If this is in fact the case,
       the asserts should not occur.  If the middleware doesn't guarantee this behavior,
       Yair thinks we need to add another state to the panel to make sure that the panel
       will enter the active state only when the position & speed are valid */

    XDEBUG_ASSERT(cons[con_entry].specific.abrcontent.current_speed_valid == XTRUE);
    XDEBUG_ASSERT(cons[con_entry].specific.abrcontent.current_offset_valid == XTRUE);

    return X_OK;
}

/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS PANEL_AbrcontPositionTimerSetup(void)
{
    
    XDEBUG_DEFINE_FUNC("PANEL_AbrcontPositionTimerSetup")
    
    XSTATUS          status = X_OK;
    static XBOOL     first_time = XTRUE;
    static ALARM_REL position_alarm;        /* the alarm struct for the position alarm */

    if (first_time == XTRUE)
    {
        position_alarm.milli = PANEL_ABRCONT_PLAY_ALARM_FREQ_IN_MILLI;
        position_alarm.repeat = XTRUE;
        position_alarm.timer_proc = PANEL_AbrcontAlarmCallback;
        position_alarm.userdata = 0;

        status = ALARM_SetREL(&position_alarm);

        XDEBUG_ASSERT(status == X_OK);
        XDEBUG_HIGH_REPORT_0(0u,"Vod play timer was set up");
        first_time = XFALSE;
    }

    return status;
}

/*===========================================================================*/
/*
  Description: Alarm's callback, done from the alarm's context
  Parameters:
      \- pTimer : the alarm descriptor (see alarm.h)
  Returns: X_OK */
/*===========================================================================*/
PRVFUNC XSTATUS PANEL_AbrcontAlarmCallback (struct _ALARM_REL *pTimer)

{
    PANEL_MESSAGE msg;

    /* Let's handle this message from the panel's task .. */
    PANEL_MSG_CLASS     (&msg) = PSC_MSG_CLASS;
    PANEL_MSG_TYPE      (&msg) = PANEL_INTERNAL_MSG_ABRCONT_PLAY_ALARM;
    PANEL_MSG_REASON    (&msg) = (XULONG) pTimer->userdata;

    PANEL_SendMsgInternal   (&msg);
    return X_OK;
}

/*===========================================================================*/
/*===========================================================================*/
PUBFUNC void PANEL_HandleInternalAbrcontAlarm(_in_ XMSG * pMsg)
{
    XDEBUG_DEFINE_FUNC("PANEL_HandleInternalAbrcontAlarm")

    XDURATION    duration;
    XSTATUS      status;
    XUSHORT      con_entry;

    /* Go through all the VODPlay xconnections and request the       */
    /* position for each (unless such a request is already pending.) */
    for (con_entry=0; con_entry < PANEL_MAX_XCONNECTIONS; con_entry++)
    {
        /* Is this an Abrcont xcon? */
        if (PANEL_IsInUse(con_entry)
            && (cons[con_entry].con_type == PANEL_XCON_TYPE_ABRCONTENT))
        {
            /* filter out xcon's that have unsuitable states for getposition */
            switch (cons[con_entry].state)
            {
                case PANEL_STATE_CONNECTED:
                case PANEL_STATE_ACTIVATING:
                case PANEL_STATE_ACTIVE:
                case PANEL_STATE_SUSPENDED_CONFIGURE:
                case PANEL_STATE_SUSPENDED_RUN:
                    /* If no position message is pending for this entry... */
                    if (cons[con_entry].specific.abrcontent.pending_get_position == XFALSE)
                    {
                        /* Request the position. */
                        XDEBUG_EXTBEFORE_2(0u, "XMW_CONN_GetPosition. xcon:%u, request_tag:%d", cons[con_entry].xcon, PANEL_OFFSET_GET_TAG);
                        status = XMW_CONN_GetPosition(cons[con_entry].xcon, PANEL_OFFSET_GET_TAG, &duration);
                        XDEBUG_EXTAFTER_2(0u, "XMW_CONN_GetPosition. status:%d, offset:%d", status, duration);

                        if (status == X_OK)
                        {
                            cons[con_entry].specific.abrcontent.current_offset = duration;
                            cons[con_entry].specific.abrcontent.current_offset_valid = XTRUE;
                        }
                        else if (status == XSTATUS_ASYNCHRONOUS)
                        {
                            cons[con_entry].specific.abrcontent.pending_get_position = XTRUE;
                        }
                        else
                        {
                            XDEBUG_ERROR_2(0u,"Periodic abrcontent get position for xcon(%d) failed with status(%d)",cons[con_entry].xcon, status);
                        }
                    }
                    break;
                default:
                    break;
            }
        }
    }
}


/*===========================================================================*/
/*===========================================================================*/
PUBFUNC void PANEL_HandleInternalAbrcontEofMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry)
{

    XDEBUG_DEFINE_FUNC("PANEL_HandleInternalAbrcontEofMsg")

    XDEBUG_HIGH_REPORT_1(0u,"Handling eof msg for xcon(%d)",PANEL_MSG_XCON(pMsg));

    switch (PANEL_MSG_EOF_POSITION(pMsg))
    {
        case XEOF_POSITION_END:
            PANEL_NotifyConAndType(con_entry, PANEL_MSG_ABRCONTPLAY_EOF_REACHED);
            break;
        case XEOF_POSITION_BEGIN:
            PANEL_NotifyConAndType(con_entry, PANEL_MSG_ABRCONTPLAY_BOF_REACHED);
            break;
        case XEOF_POSITION_SERVER_BUFFER_DEPTH_EXPIRED:
            PANEL_NotifyConAndType(con_entry, PANEL_MSG_ABRCONTPLAY_SERVER_BUFFER_DEPTH_EXPIRED);
            break;
        case XEOF_POSITION_BUFFER_UNDERFLOW:
            PANEL_NotifyConAndType(con_entry, PANEL_MSG_ABRCONTPLAY_BUFFER_UNDERFLOW);
            break;
        case XEOF_POSITION_UNDERFLOW_RECOVERED:
            PANEL_NotifyConAndType(con_entry, PANEL_MSG_ABRCONTPLAY_BUFFER_UNDERFLOW_RECOVERED);
            break;
        default:
            XDEBUG_ERROR_0(0u,"Unknown EOF msg");
            break;
    }
}


PUBFUNC void PANEL_HandleInternalAbrcontPosMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry)
{
    XDEBUG_DEFINE_FUNC("PANEL_HandleInternalAbrcontPosMsg")

    XDEBUG_LOW_REPORT_2(0u,"Handling position msg for xcon(%d) pos(%d)",
        PANEL_MSG_XCON(pMsg),
        PANEL_MSG_OFFSET(pMsg));
        switch (PANEL_MSG_TYPE(pMsg))
        {
            /* This is the periodic timer's get position's answer... it's no longer pending */
            case PANEL_INTERNAL_MSG_48_GET_POS:
                cons[con_entry].specific.abrcontent.pending_get_position = XFALSE;
                break;

            /* This is an answer to a set position.. dec counter, notify user .. etc.. */
            case PANEL_INTERNAL_MSG_48_SET_POS:
                if (XDEBUG_CHECK1(cons[con_entry].specific.abrcontent.position_requests_counter > 0))
                {
                    cons[con_entry].specific.abrcontent.position_requests_counter--;
                }
                PANEL_NotifyPosition(con_entry, PANEL_MSG_OFFSET(pMsg));
                break;

            /* External (unsolicited) position reports */
            case PANEL_INTERNAL_MSG_48_UNSO_POS:
                PANEL_NotifyPosition(con_entry, PANEL_MSG_OFFSET(pMsg));
                break;

            default:
                XDEBUG_ASSERT_ZERO("Unknown play position message type");
        }
            cons[con_entry].specific.abrcontent.current_offset = PANEL_MSG_OFFSET(pMsg);
        cons[con_entry].specific.abrcontent.current_offset_valid = XTRUE;
}


PUBFUNC void PANEL_HandleInternalAbrcontDurationMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry)
{
    XDEBUG_DEFINE_FUNC("PANEL_HandleInternalAbrcontDurationMsg")

    XDEBUG_LOW_REPORT_2(0u,"Handling duration msg for xcon(%d) pos(%d)",
    PANEL_MSG_XCON(pMsg),
    PANEL_MSG_DURATION(pMsg));
    cons[con_entry].specific.abrcontent.current_duration = PANEL_MSG_DURATION(pMsg);
    cons[con_entry].specific.abrcontent.current_duration_valid = XTRUE;
}

