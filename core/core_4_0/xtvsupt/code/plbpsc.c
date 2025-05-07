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
*  File Name           :  plbpsc.c
*  Author              :  Anxo Cerqueiro
*  Originated          :  07/10/03 13:35:55
*
*  Description         :  Playback interface for PSC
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
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apisvm.h"

/* Intermodule includes */
#include "xt_t048.h"
#include "coretask.h"
#include "plbsvm.h"
#include "coredbg.h"
#include "svmevent.h"

/* Intramodule includes */
#include "plbevent.h"
#include "plbfile.h"

extern STATUS NwPlbGetFileSpeed(XCONNECTION xconnection, LONG *speed_num);
STATUS XCGetXconnType(XCONNECTION xconnection, XCONNTYPE * xconn_type);

/**********************************************************************
 * Function: XMW_CONN_SetPosition
 *
 * Description: Set the streaming position of this connection.
 *              The response is asynchronous and the actual position
 *              that is jumped to is in the response.
 *
 * Returns:
 *   XSTATUS_OK             on successful completion
 *   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.
 *   XSTATUS_ASYNCHRONOUS   if a notification is expected to follow.
 *   XSTATUS_ERROR          otherwise
 *
 * Parameters:
 *   XCONNECTION        IN   connection to change
 *   XPOSITION_OFFSET   IN   where the position is relative to.
 *   XLONG              IN   position to set, in milliseconds.
 *********************************************************************/
XSTATUS XMW_CONN_SetPosition(XCONNECTION connection,
                             XPOSITION_OFFSET from_where,
                             XDURATION position_milli,
                             XULONG request_tag)
{
    SVM_PL_SET_PLAY_POSITION    pld_play_position = {0};
    XSTATUS                     xstatus = XSTATUS_ASYNCHRONOUS;

#ifdef ENABLE_NWFILE_PLAYBACK
    SVM_PL_NW_PB_SET_POSITION   svm_pld_play_position;
    XCONNTYPE                   xconn_type;

    if(OK == XCGetXconnType((XCONNECTION)connection, &xconn_type))
    {
        /*If its for normal playback, ask the playback task to do the same*/
        if((xconn_type == XCONNTYPE_PLAYBACK)
#ifdef ENABLE_MEDIA_GATEWAY
            || (xconn_type == XCONNTYPE_PLAY_TO_VERTICAL_DEVICE)
#endif
            )
#endif /* ENABLE_NWFILE_PLAYBACK */
        {
            pld_play_position.xconnection = connection;
            pld_play_position.from_where = from_where;
            pld_play_position.position_milli = position_milli;
            pld_play_position.request_tag = request_tag;

            if (OSQEasyPost(&pld_play_position, sizeof(pld_play_position),
                SVM_EV_QUEUE, PSC_TASK, SVM_TASK, SVM_EV_SET_PLAY_POSITION) != OK)
            {
                xstatus = XSTATUS_ERROR;

                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                  "XMW_CONN_SetPosition", "Posting to SVM failed "));
            }
        }

#ifdef ENABLE_NWFILE_PLAYBACK
        else if((xconn_type == XCONNTYPE_NETWORK_FILE_PLAYBACK)||
                (xconn_type == XCONNTYPE_LIVE_VIEWING))
        {
            svm_pld_play_position.xconnection = connection;
            svm_pld_play_position.offset = from_where;
            svm_pld_play_position.position_in_milliseconds = position_milli;
            svm_pld_play_position.request_tag = request_tag;

            /*If Its for network playback, ask SVM task to do the same*/
            if (OSQEasyPost(&svm_pld_play_position, sizeof(svm_pld_play_position),
                SVM_EV_QUEUE, PSC_TASK, SVM_TASK, SVM_EV_NW_PB_SET_POSITION) != OK)
            {
                xstatus = XSTATUS_ERROR;
            }
        }
    }
    else
    {
        xstatus = XSTATUS_ERROR;
    }
#endif /* ENABLE_NWFILE_PLAYBACK */

    return(xstatus);
}


/*********************************************************************
 * Function: XMW_CONN_GetPosition
 *
 * Description: initiates Get Position action
 *
 * Returns:
 *   XSTATUS_OK             on successful completion
 *   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.
 *   XSTATUS_ASYNCHRONOUS   if a notification is expected to follow
 *   XSTATUS_ERROR          otherwise
 *
 * Parameters:
 *   XCONNECTION        IN   connection to use
 *   XLONG*             OUT  current position relative to the BOF
 *                           in milliseconds. will be set to zero
 *                           if status == XSTATUS_ASYNCHRONOUS.
 *********************************************************************/
XSTATUS XMW_CONN_GetPosition(XCONNECTION xconnection, XULONG request_tag, XDURATION *position_milli)
{

    PLB_PL_GET_PLAY_POSITION    pld_play_position;
    XSTATUS xstatus             = XSTATUS_ASYNCHRONOUS;
    ULONG                       plb_ret_ev;
    PLB_PL_SYNC_RETURN    ret_payload;
#ifdef ENABLE_NWFILE_PLAYBACK
    SVM_PL_NW_PB_GET_POSITION   svm_pld_get_position;
    XCONNTYPE                   xconn_type;
	SVM_PL_SYNC_RETURN          sync_ret;
    ULONG                       ret_ev;

    if(OK == XCGetXconnType((XCONNECTION)xconnection, &xconn_type))
    {
        if((xconn_type == XCONNTYPE_PLAYBACK)
#ifdef ENABLE_MEDIA_GATEWAY
            || (xconn_type == XCONNTYPE_PLAY_TO_VERTICAL_DEVICE)
#endif
            )
#endif /* ENABLE_NWFILE_PLAYBACK */
        {
            *position_milli = 0; /* real value will b passed in the notification later */

            /*If its for normal playback, ask the playback task to do the same*/
            pld_play_position.xconnection = xconnection;
            pld_play_position.request_tag = request_tag;

            /* ULive00977168 - Repleced OSQEasyPost to OSQEasyPostSync to expose the time eposition in sync manner */
            if (OSQEasyPostSync(&pld_play_position, sizeof(pld_play_position),
                   PLB_EV_QUEUE, PSC_TASK, PLB_TASK, PLB_EV_GET_PLAY_POSITION, &plb_ret_ev, &ret_payload, sizeof(ret_payload)) != OK)
            {
                xstatus = XSTATUS_ERROR;
            }
            else
            {
                *position_milli = (XDURATION)ret_payload.position;
                xstatus = ret_payload.status;
            }
        }
#ifdef ENABLE_NWFILE_PLAYBACK
        else if((xconn_type == XCONNTYPE_NETWORK_FILE_PLAYBACK)||
                (xconn_type == XCONNTYPE_LIVE_VIEWING))
        {
            svm_pld_get_position.xconnection = xconnection ;
            svm_pld_get_position.position_in_milliseconds = (ULONG *)position_milli; /* CQ960162 : OTT Change */

            /*If Its for network playback, ask SVM task to do the same*/
			/*ULive01124529-CLONE of 1119464:[ptm] STB crashes on 1. Pressing OK on the freezed time shifted video 2. Sometimes during normal rewind */
            if (OSQEasyPostSyncTimeout(&svm_pld_get_position, sizeof(svm_pld_get_position),
                SVM_EV_QUEUE, PSC_TASK, SVM_TASK, SVM_EV_NW_PB_GET_POSITION,
                &ret_ev,(void *)&sync_ret,sizeof(SVM_PL_SYNC_RETURN),0) != OK)
            {
                xstatus = XSTATUS_ERROR;
            }
			else
			{
				xstatus = sync_ret.status;
			}

        }
    }
    else
    {
        xstatus = XSTATUS_ERROR;
    }
#endif /* ENABLE_NWFILE_PLAYBACK */

    return(xstatus);
}


/*********************************************************************
 * Function: XMW_CONN_GetPositionEx
 *
 * Description: get the streaming position on this connection.
 *                      This is same as XMW_CONN_GetPosition() Except offset_type
 *
 * Returns:
 *   XSTATUS_OK             on successful completion
 *   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.
 *   XSTATUS_ASYNCHRONOUS   if a notification is expected to follow.
 *   XSTATUS_ERROR          otherwise
 *
 * Parameters:
 *   XCONNECTION  IN  connection
 *   request_tag      IN  tag identifying the request, to be used when returning the response in a notification
 *   offset_type        IN  offset type from where position is required.
 *   position_milli      OUT  current position relative to the offset type requested in milliseconds.
 *********************************************************************/
XSTATUS XMW_CONN_GetPositionEx(XCONNECTION xconnection, XULONG request_tag,
                                XPOSITION_OFFSET offset_type, XDURATION *position_milli)
{
    PLB_PL_GET_PLAY_POSITION_EX    pld_play_position;
    XSTATUS xstatus             = XSTATUS_ASYNCHRONOUS;
    ULONG                       plb_ret_ev;
    PLB_PL_SYNC_RETURN    ret_payload;

#ifdef ENABLE_NWFILE_PLAYBACK
    SVM_PL_NW_PB_GET_POSITION_EX   svm_pld_get_position;
    XCONNTYPE                   xconn_type;
    SVM_PL_SYNC_RETURN          sync_ret;
    ULONG                       ret_ev;

    if(OK == XCGetXconnType((XCONNECTION)xconnection, &xconn_type))
    {
        if(xconn_type == XCONNTYPE_PLAYBACK)
#endif /* ENABLE_NWFILE_PLAYBACK */
        {
            *position_milli = 0;

            pld_play_position.xconnection = xconnection;
            pld_play_position.request_tag = request_tag;
            pld_play_position.from_where = offset_type;

            /*lint -e40*/
            if (OSQEasyPostSync(&pld_play_position, sizeof(pld_play_position),
                   PLB_EV_QUEUE, PSC_TASK, PLB_TASK, PLB_EV_GET_PLAY_POSITION_EX, &plb_ret_ev, &ret_payload, sizeof(ret_payload)) != OK)
            {
                xstatus = XSTATUS_ERROR;
            }
            else
            {
                *position_milli = (XDURATION)ret_payload.position;
                xstatus = ret_payload.status;
            }
            /*lint +e40*/
        }
#ifdef ENABLE_NWFILE_PLAYBACK
        else if((xconn_type == XCONNTYPE_NETWORK_FILE_PLAYBACK)||
                (xconn_type == XCONNTYPE_LIVE_VIEWING))
        {
            svm_pld_get_position.xconnection = xconnection ;
            svm_pld_get_position.position_in_milliseconds = (LONG *)position_milli;
            svm_pld_get_position.offset = offset_type;

            if (OSQEasyPostSyncTimeout(&svm_pld_get_position, sizeof(svm_pld_get_position),
                SVM_EV_QUEUE, PSC_TASK, SVM_TASK, SVM_EV_NW_PB_GET_POSITION_EX,
                &ret_ev,(void *)&sync_ret,sizeof(SVM_PL_SYNC_RETURN),0) != OK)
            {
                xstatus = XSTATUS_ERROR;
            }
            else
            {
                xstatus = sync_ret.status;
            }
        }
    }
    else
    {
        xstatus = XSTATUS_ERROR;
    }
#endif /* ENABLE_NWFILE_PLAYBACK */
    return(xstatus);
}

/*********************************************************************
 * Function: XMW_CONN_SetSpeed
 *
 * Description: Set the streaming speed of this connection.
 *              The response is asynchronous and the actual speed
 *              that is set is in the response.
 *
 * Returns:
 *   XSTATUS_OK             on successful completion
 *   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.
 *   XSTATUS_ASYNCHRONOUS   if a notification is expected to follow.
 *   XSTATUS_ERROR          otherwise
 *
 * Parameters:
 *   XCONNECTION        IN   connection to change
 *   XLONG              IN   speed to set
 *********************************************************************/
XSTATUS XMW_CONN_SetSpeed(XCONNECTION connection, XLONG speed, XULONG request_tag)
{
    SVM_PL_SET_PLAY_SPEED pld_play_speed;
    XSTATUS xstatus = XSTATUS_OK;
    XBOOL                   is_supported;
#ifdef ENABLE_NWFILE_PLAYBACK
    SVM_PL_NW_PB_SET_SPEED  svm_pld_set_speed;
    XCONNTYPE               xconn_type;
#endif /* ENABLE_NWFILE_PLAYBACK */

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                      "XMW_CONN_SetSpeed", "SetSpeed x-%d s-%d", connection, speed));

#ifdef ENABLE_NWFILE_PLAYBACK
    if(OK == XCGetXconnType((XCONNECTION)connection, &xconn_type))
    {
        /*If its for normal playback, ask the playback task to do the same*/
        if(xconn_type == XCONNTYPE_PLAYBACK
#ifdef ENABLE_MEDIA_GATEWAY
            || xconn_type == XCONNTYPE_PLAY_TO_VERTICAL_DEVICE
#endif
            )
#endif /* ENABLE_NWFILE_PLAYBACK */
        {
            /* Check if that speed is allowed and get closest value */
            PlbIsFileSpeedSupported(&speed, &is_supported);

            /* Update structure with requested speed to allow EPG to get the value */
            PlbSetRequestedFileSpeed(connection, speed);

            pld_play_speed.xconnection = connection;
            pld_play_speed.request_tag = request_tag;

            if (OSQEasyPost(&pld_play_speed, sizeof(pld_play_speed),
                        SVM_EV_QUEUE, PSC_TASK, SVM_TASK, SVM_EV_SET_PLAY_SPEED) != OK)
            {
                xstatus = XSTATUS_ERROR;

                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                  "XMW_CONN_SetSpeed", "ailed Posting to SVM"));
            }
        }
#ifdef ENABLE_NWFILE_PLAYBACK
        else if((xconn_type == XCONNTYPE_NETWORK_FILE_PLAYBACK)||
                (xconn_type == XCONNTYPE_LIVE_VIEWING)
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
                || xconn_type == XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE
#endif
                )
        {
            svm_pld_set_speed.xconnection = connection ;
            svm_pld_set_speed.requested_speed_num = speed;
            svm_pld_set_speed.request_tag = request_tag;
            /*If Its for network playback, ask SVM task to do the same*/
            if (OSQEasyPost(&svm_pld_set_speed, sizeof(svm_pld_set_speed),
                SVM_EV_QUEUE, PSC_TASK, SVM_TASK, SVM_EV_NW_PB_SET_SPEED) != OK)
            {
                xstatus = XSTATUS_ERROR;
            }
        }
    }
    else
    {
        xstatus = XSTATUS_ERROR;
    }
#endif /* ENABLE_NWFILE_PLAYBACK */

    return(xstatus);
}

/*********************************************************************
 * Function: XMW_CONN_GetSpeed
 *
 * Description: Get the streaming speed of this connection.
 *
 * Returns:
 *   XSTATUS_OK             on successful completion
 *   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.
 *  XSTATUS_ASYNCHRONOUS    if a notification is expected to follow.
 *   XSTATUS_ERROR          otherwise
 *
 * Parameters:
 *   XCONNECTION        IN   connection to use
 *   XLONG*             OUT  current speed
 *********************************************************************/
XSTATUS XMW_CONN_GetSpeed(XCONNECTION xconnection, XULONG request_tag, XLONG *speed)
{
	XSTATUS xstatus = XSTATUS_ERROR;

#ifdef ENABLE_NWFILE_PLAYBACK
    XCONNTYPE               xconn_type;

    if(OK == XCGetXconnType((XCONNECTION)xconnection, &xconn_type))
    {
        /*If its for normal playback, ask the playback task to do the same*/
        if(xconn_type == XCONNTYPE_PLAYBACK)
#endif /* ENABLE_NWFILE_PLAYBACK */
        {
            if (PlbGetFileSpeed(xconnection, (LONG *)speed) == OK)
            {
                xstatus = XSTATUS_OK;
            }
        }
#ifdef ENABLE_NWFILE_PLAYBACK
        else if((xconn_type == XCONNTYPE_NETWORK_FILE_PLAYBACK)||
                (xconn_type == XCONNTYPE_LIVE_VIEWING))
        {
            /*If Its for network playback, ask SVM task to do the same*/
            if (NwPlbGetFileSpeed(xconnection, (LONG *)speed) == OK)
            {
                xstatus = XSTATUS_OK;
            }
        }
    }
    else
    {
        xstatus = XSTATUS_ERROR;
    }
#endif /* ENABLE_NWFILE_PLAYBACK && CDI */

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                      "XMW_CONN_GetSpeed", "GetSpeed status = %d , speed = %d", xstatus,*speed));

    return(xstatus);

}
/*********************************************************************
 * Function: XMW_CONN_IsSpeedSupported
 *
 * Description: find out if the specified speed is supported.
 *
 * Returns:
 *   XSTATUS_OK             on successful completion
 *   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.
 *   XSTATUS_ERROR          otherwise
 *
 * Parameters:
 *   XCONNECTION    IN       not used
 *   XLONG*         IN/OUT   speed to check, closest speed if desired
 *                           speed is not supported.
 *   XBOOL*         OUT      whether the speed is supported or not
 *********************************************************************/
XSTATUS XMW_CONN_IsSpeedSupported(XCONNECTION xconnection, XLONG *speed, XBOOL *is_supported)
{
    PlbIsFileSpeedSupported(speed, is_supported);
    return(XSTATUS_OK);
}

