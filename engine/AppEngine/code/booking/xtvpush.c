 /******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Push Event Booking module                           *
*  File Name           :  Xtvpush.c                                           *
*  Author              :  PramodK                                             *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Push Booking                 *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.2  $$Author:   PramodK  $$Date:   July 27 2007 11:43:20  $  *
*                                                                             *
******************************************************************************/

#include <time.h>
#include "stdio.h"
#include "string.h"

#include "type.h"
#include "device.h"
#ifdef FEATURE_XPUSH

/* XTV specific headers */
#include "xtv1_037.h"
#include "xsignup.h"
#include "xpush_types.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apidld.h"
#include "apisienq.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "apidbm.h"
#include "apimodem.h"
#include "api_srs.h"
#include "apidev.h"
#include "api_ffs.h"
#include "locator.h"
#include "apicontext.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

#include "service_common.h"

/*LPS*/
#include "lpsapi_common.h"
#include "lpsapi_book.h"
#include "lpsapi_util.h"
#include "lpsapi_xpush.h"
#include "lpsapi_signup.h"

/* AppEngine specific headers */
#include "appeng_mutex.h"
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtveim.h"
#include "parental.h"
#include "videoguard.h"
#include "xtvpush.h"
#include "streamstate.h"

/*For Logger*/
#include "applog.h"

/* generalizing the debug macro for this file specific debug macro*/

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_XTVPUSH_DBG(params)
#else
    #define EPGE_DBG(params)

#endif

/*******************************************************************************************
                                EXTERN DATATYPES
 *******************************************************************************************/

/*******************************************************************************************
                                STATIC DATATYPES
 *****************************************************************************************/
/* @brief : XPUSH purchase block EMM */
static XPUSH_BLOCK_EMM_INFO f_xpush_block_emm_info = {0};
/* @brief : Is XPUSH purchase blocked */
static BOOLEAN f_xpush_block_cmd = FALSE;

/*******************************************************************************************
                                STATIC FUNCTIONS DECLARATION
 *****************************************************************************************/
static STATUS ProcessEMMXpushDeleteRequest(_in_ UBYTE *payload);

/* @brief : Delete XPUSH content only if its currently playing */
static XSTATUS ProcessXpushPlaybackContentDelete(EMM_PUSH_PAYLOAD push_message);

/*******************************************************************************************
                                EXTERNAL ENGINE FUNCTIONS
 *****************************************************************************************/
BOOLEAN
    ENGAPIXtvPushIsPurchaseBlocked(void)
{
    NDS_TIME curr_time = {0};
    BOOLEAN is_blocked = FALSE;

    EPGE_ENTRY_DBG(("XTVPUSH_IsPushPurchaseBlocked"));
    if (f_xpush_block_cmd == TRUE)
    {
        /* Get the current Local time */
        APIGetLocalNdsCurrentTime(&curr_time);

        /* If end time is beyond to current time,clear the flag here. local_time > end time*/
        if (APPBASE_TimeDiff(curr_time,f_xpush_block_emm_info.block_end_time) > 0)
        {
            /* reset statics here.! */
            f_xpush_block_cmd = FALSE;
            memset (&f_xpush_block_emm_info,0, sizeof(f_xpush_block_emm_info));
        }
        /*Check if command has to be executed now. i.e, current local_time >= starttime */
        else if (APPBASE_TimeDiff(curr_time,f_xpush_block_emm_info.block_start_time) >= 0)
        {
            is_blocked = TRUE;
        }
        else
        {
            f_xpush_block_cmd = FALSE;
        }
    }

    EPGE_DBG(("XTVPUSH_IsPushPurchaseBlocked:isBlocked = %x",is_blocked ));
    EPGE_EXIT_DBG(("XTVPUSH_IsPushPurchaseBlocked"));
    return (is_blocked);
}

UBYTE
    ENGAPIXtvPushGetBlockedMessageID(void)
{
    return f_xpush_block_emm_info.message_id;
}

/*******************************************************************************************
                                INERNAL ENGINE FUNCTIONS
 ******************************************************************************************/

STATUS
    XTVPUSH_BlockPurchaseHandler(_in_ UBYTE *payload)
{
    XSTATUS     xstatus = XSTATUS_ERROR;
    XPUSH_BLOCK_EMM_INFO block_emm_info= {0};
    NDS_TIME curr_time = {0};
        ULONG  curr_index = 0,mutc = 0;
    UBYTE hours= 0,minutes= 0,seconds = 0;


    EPGE_ENTRY_DBG(("XTVPUSH_BlockPurchaseHandler"));
    /*
     *Consider we get the EMM to block the purchase content
     *  from strt time to end time
     *
     *    Following is the payload input
     *  0x80    Action type [SENT FROM THE HEAD END ]
     *  XX counter          [counter used by verifier]
     *
     *  Example: the MJD for August 15, 2008, is 54,693, which is 0xD5A5.
     *  To specify August 15, 2008, at 01:30:45 UTC, the EMM would contain D5A5 013045.
     *
     *    XX XX   start time        MJD
     *  XX XX XX  start time    UTC
     *
     *     XX XX  end time      MJD
     *  XX XX XX  end time      UTC
     *
     *          XX  message id  msgid
     *
     * Output to XPUSH_BLOCK_EMM_INFO struct:
     *  UBYTE       action_type;  [1 byte ]
     *  UBYTE       message_id; [ 1 bytes ]
     *  NDS_TIME    block_start_time; [6 bytes ]
     *  NDS_TIME    block_end_time; [ 6 bytes ]
     */

    if (payload != NULL)
    {

        /* Copy the EMM_BLOCK_PURCHASE action type */
        PAYLOAD_COPY(&(block_emm_info.action_type), (payload + curr_index), curr_index, (sizeof(UBYTE)));

        /* Skip the counter */
        curr_index +=sizeof(UBYTE);

        /* Copy the Block Start Time */
        PAYLOAD_COPY(&(block_emm_info.block_start_time.mjd), (payload + curr_index), curr_index, (sizeof(USHORT)));
        APPBASE_ChangeEndianShort(&(block_emm_info.block_start_time.mjd));

        PAYLOAD_COPY(&(hours), (payload + curr_index), curr_index, (sizeof(UBYTE)));
        PAYLOAD_COPY(&(minutes), (payload + curr_index), curr_index, (sizeof(UBYTE)));
        PAYLOAD_COPY(&(seconds), (payload + curr_index), curr_index, (sizeof(UBYTE)));

        /* THe  conversion from BCD to decimal is needed as the values got from EMM are considered as hex.
         * For Ex: say the current time is 13:49:00  the values of hours,mints,and seconds are taken as 0x13 (19), 0x49(73)
         * and 0x0(0) respectively. which needs following conversion  to get the 13,49,0 values respectively.*/
        hours = (UBYTE)APPBASE_ConvertBCDtoDecimal((ULONG)hours);
        minutes =(UBYTE)APPBASE_ConvertBCDtoDecimal((ULONG)minutes);
        seconds = (UBYTE)APPBASE_ConvertBCDtoDecimal((ULONG)seconds);

        /*Convert the Hour mins & secs time to mutc foramt*/
        mutc = (ULONG) ((hours*60L*60L)+(minutes*60L)+seconds);
        APIAddSecondsToNdsTime (&(block_emm_info.block_start_time),mutc);


        /* Copy the Block End Time */
        PAYLOAD_COPY(&(block_emm_info.block_end_time.mjd), (payload + curr_index), curr_index, (sizeof(USHORT)));
        APPBASE_ChangeEndianShort(&(block_emm_info.block_end_time.mjd));

        PAYLOAD_COPY(&(hours), (payload + curr_index), curr_index, (sizeof(UBYTE)));
        PAYLOAD_COPY(&(minutes), (payload + curr_index), curr_index, (sizeof(UBYTE)));
        PAYLOAD_COPY(&(seconds), (payload + curr_index), curr_index, (sizeof(UBYTE)));

        /* THe  conversion from BCD to decimal is needed as the values got from EMM are considered as hex.
         * For Ex: say the current time is 13:49:00  the values of hours,mints,and seconds are taken as 0x13 (19), 0x49(73)
         * and 0x0(0) respectively. which needs following conversion  to get the 13,49,0 values respectively.*/
        hours = (UBYTE)APPBASE_ConvertBCDtoDecimal((ULONG)hours);
        minutes =(UBYTE)APPBASE_ConvertBCDtoDecimal((ULONG)minutes);
        seconds = (UBYTE)APPBASE_ConvertBCDtoDecimal((ULONG)seconds);

        /*Convert the Hour mins & secs time to mutc foramt*/
        mutc = (ULONG) ((hours*60L*60L)+(minutes*60L)+seconds);
        APIAddSecondsToNdsTime (&(block_emm_info.block_end_time),mutc);

        /* Convert UTC time to Local time */
        APIConvertUtcTimeToLocalTime(&(block_emm_info.block_start_time));
        APIConvertUtcTimeToLocalTime(&(block_emm_info.block_end_time));

        /* Get the current Local time */
        APIGetLocalNdsCurrentTime(&curr_time);

        /* Reset the EMM if we have end_time  < current local time*/
        /* The EPG shall remove the blocking period when the end time is in the past, regardless of the start time.*/
        if (APPBASE_TimeDiff(block_emm_info.block_end_time,curr_time) < 0)
        {

            /* Reset the statics here as the endtime of the parsing EMM is in past. */
            f_xpush_block_cmd = FALSE;
            memset (&f_xpush_block_emm_info,0, sizeof(f_xpush_block_emm_info));
            xstatus = XSTATUS_OK;
            EPGE_DBG(("XTVPUSH_BlockPurchaseHandler: Not a valid end time : end time is in past !!!"));

        }
        /* check for start_time < end_time && current local_time < end_time */
        /* The EPG shall process the blocking period whenever the end time is in the future and the start time is earlier than the end time. */
        else if (APPBASE_TimeDiff(block_emm_info.block_start_time,block_emm_info.block_end_time) < 0)
        {
            /* Parse message id */
            PAYLOAD_COPY(&(block_emm_info.message_id), (payload + curr_index), curr_index, (sizeof(UBYTE)));
            f_xpush_block_cmd = TRUE;

            /* Copy the data into a static if the EMM is correct with respect to time */
                     memcpy(&f_xpush_block_emm_info,&block_emm_info,sizeof(block_emm_info));

            xstatus = XSTATUS_OK;
            EPGE_DBG(("XTVPUSH_BlockPurchaseHandler:Valid EMM : Processing ... !!!"));
            EPGE_DBG(("XTVPUSH_BlockPurchaseHandler : action_type = %x\n message_id = %x\nblock_start_time.mjd =%x\tblock_start_time.mutc =%x\nblock_end_time.mjd =%x\tblock_end_time.mutc =%x\n",
                        f_xpush_block_emm_info.action_type,
                        f_xpush_block_emm_info.message_id,
                        f_xpush_block_emm_info.block_start_time.mjd,
                        f_xpush_block_emm_info.block_start_time.mutc,
                        f_xpush_block_emm_info.block_end_time.mjd,
                        f_xpush_block_emm_info.block_end_time.mutc));
        }
        else
        {
            f_xpush_block_cmd = FALSE;
            EPGE_ERROR_DBG(("XTVPUSH_BlockPurchaseHandler:Not a valid start and end time limit in EMM"));

        }
    }
    else
    {
        f_xpush_block_cmd = FALSE;
        EPGE_ERROR_DBG(("XTVPUSH_BlockPurchaseHandler:Not a valid payload"));
    }

    EPGE_EXIT_DBG(("XTVPUSH_BlockPurchaseHandler"));
    return xstatus;
}

#if (!defined (FEATURE_UNIFIED_PLANNER_SUPPORT) && !defined (FEATURE_TARGETTED_PUSH))
STATUS XTVPUSH_handler(_in_ XULONG event, _in_ void *payload)
{
    return LPS_API_XPUSH_CridHandler(payload);
}
#endif

STATUS XTVPUSH_ProcessEMMPushRequest(_in_ UBYTE *payload)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("XTVPUSH_ProcessEMMPushRequest"));

#ifndef ENABLE_UNIFIED_PLANNER_SUPPORT
    /* If PPM is disabled, process all EMM's (Book, Delete, Delete all) from AppEngine. */
    status = LPS_API_XPUSH_ProcessEMMPushRequest(payload);
    EPGE_DBG(("XTVPUSH_ProcessEMMPushRequest : LPS_API_XPUSH_ProcessEMMPushRequest status = [%d]",
              status));
#else
    /* If PPM is enabled, process EMM's (Book, Delete all) from PPM.        */
    /* There will be event post from CRID to PPM for processing the EMM.    */
    status = STATUS_NOT_HANDLED;
#endif

    /* XPUSH EMM to delete event that is currently playing back can't be realised in LPS*/
    /* as decoder has to be stopped. Handle this only case in AppEngine until UNIFIED   */
    /* PLAYER is available. Once UNIFIED PLAYER is avalibe this usecase can also be     */
    /* realized via PPM and below code can be removed completely.                       */
    if (status == STATUS_NOT_HANDLED)
    {
        /* The below call can probably be optimised by holding processed EMM structure, but */
        /* not considered as it will be throw away code and requires a flow change.         */
        status = ProcessEMMXpushDeleteRequest(payload);
    }

    EPGE_EXIT_DBG(("XTVPUSH_ProcessEMMPushRequest"));

    return status;
}

/* @brief : Process XPUSH content delete EMM */
static STATUS ProcessEMMXpushDeleteRequest(_in_ UBYTE *payload)
{
    STATUS              status                  = ERROR;
    XSTATUS             xstatus                 = XSTATUS_ERROR;

    XTV_SIGNUP_PROP     signup_prop             = {0};
    EMM_PUSH_PAYLOAD    push_message            = {0};

    /* Digiboxes shall discard the EMMs. */
    if (TRUE == ENGAPIVideoguardIsXtvSupported())
    {
        if (LPS_API_IsXpushEnabled() == TRUE)
        {
            if (LPS_API_ParseXpushEMM(payload, &push_message)== OK)
            {
                signup_prop.group_id            = push_message.group_id;
                signup_prop.collection_type     = XTV_COLLECTION_TYPE_XPUSH;

                /* check for the group type of EMM. valid only if the group type is PUSH */
                if (push_message.group_type == EMM_GROUP_TYPE_PUSH)
                {
                    /** Check for Array whether EMM is present or not            */
                    /* If present then just discard the EMM else proceed further */
                    if (!LPS_API_IsXpushEMMProcessed(push_message.emm_id))
                    {
                        switch(push_message.code)
                        {
                         case EMM_PUSH_CODE_CONTENT_DELETE:
                            EPGE_DBG(("ProcessEMMXpushDeleteRequest[EMM_PUSH_CODE_CONTENT_DELETE]"));
                            xstatus = ProcessXpushPlaybackContentDelete(push_message);
                            if (xstatus == XSTATUS_OK)
                            {
                                status = OK;
                            }
                            break;

                         default:
                            /* Process all other EMM's via PPM */
                            status = OK;
                            break;
                        }
                    }
                    else
                    {
                        EPGE_DBG(("ProcessEMMXpushDeleteRequest:EMM is already Processed. It is a repeat EMM. Ignoring this one."));
                    }
                }
                else
                {
                    EPGE_DBG(("ProcessEMMXpushDeleteRequest:It is not a PUSH EMM. Wrong Group Type."));
                }
            }
            else
            {
                /* EMM is already processed via PPM */
                status = OK;
                EPGE_DBG(("EMM is laready processed"));
            }
        }
    }
    else
    {
        EPGE_DBG(("ProcessEMMXpushDeleteRequest:XTV bit is not set in card... Not Parsing EMM\n"));
    }

    EPGE_EXIT_DBG((" ProcessEMMXpushDeleteRequest"));
    return status;
}

/*******************************************************************************************
                                STATIC FUNCTIONS
 *****************************************************************************************/
static XSTATUS ProcessXpushPlaybackContentDelete(EMM_PUSH_PAYLOAD push_message)
{
    LOCATOR             xtv_locator             = {0};
    XSTATUS             xstatus                 = XSTATUS_ERROR;
    BOOLEAN             is_playback             = FALSE;
    BOOLEAN             allow_delete            = FALSE;
    do {
        if (push_message.group_id == GROUP_PROGRAMME_ID_ILLEGAL)
        {
            EPGE_DBG(("ProcessXpushPlaybackContentDelete : Group ID in the EMM is illegal"));
            xstatus = XSTATUS_ERROR;
            break;
        }
#ifdef FEATURE_XPUSH
        /* Get XTV locator for ucrid */
        BOOKING_MODULE_LOCK;
        xstatus = LPS_API_XCtlgGetXTVLocatorByUCrid(push_message.ucrid, &xtv_locator);
        BOOKING_MODULE_UNLOCK;
#endif
        if (xstatus != XSTATUS_OK)
        {
            EPGE_DBG(("ProcessXpushPlaybackContentDelete : LPS_API_XCtlgGetXTVLocatorByUCrid xstatus = %d\n ",
                      xstatus));
            break;
        }

        /* Get XPUSH delete criteria */
        BOOKING_MODULE_LOCK;
        xstatus =
            LPS_API_IsXPushEventDeleteCriteriaMet(push_message, &xtv_locator, &allow_delete);
        BOOKING_MODULE_UNLOCK;

        if ((xstatus != XSTATUS_OK) || (allow_delete == FALSE))
        {
            EPGE_DBG(("ProcessXpushPlaybackContentDelete : LPS_API_IsXPushEventDeleteCriteriaMet xstatus = %d, allow_delete\n ",
                      xstatus, allow_delete));
            break;
        }

        /* Get playback status */
        xstatus = ENGAPIXtvEimGetPlaybackStatus(&xtv_locator, &is_playback);
        EPGE_DBG(("ProcessXpushPlaybackContentDelete : PlaybackStatus xstatus = %d, is_playback[%d]\n ",
                  xstatus, is_playback));

        /* If playback is in progress only then delete */
        if (is_playback == TRUE && xstatus == XSTATUS_OK)
        {
            EPGE_DBG((" ProcessXpushPlaybackContentDelete : playback in progress"));
            xstatus = ENGAPIStreamStateStopDecoder();
            EPGE_DBG(("ProcessXpushPlaybackContentDelete : ENGAPIStreamStateStopDecoderxstatus = %d\n ",
                      xstatus));

            BOOKING_MODULE_LOCK;
            xstatus = LPS_API_XpushContentDelete(push_message, &xtv_locator);
            BOOKING_MODULE_UNLOCK;

            EPGE_DBG(("ProcessXpushPlaybackContentDelete : LPS_API_XpushContentDelete xstatus = %d\n ",
                      xstatus));
        }
    } while (FALSE);

    return xstatus;
}

#endif /* FEATURE_XPUSH */

