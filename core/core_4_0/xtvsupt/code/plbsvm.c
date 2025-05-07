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
*  File Name           :  plbsvm.c
*  Author              :  Anxo Cerqueiro
*  Originated          :  07/10/03 13:35:55
*
*  Description         :  Playback interface for Service Monitor
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   dharmendrap  $$Date:   Jul 04 2007 15:04:56  $
*
******************************************************************************/

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdievent.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apisvm.h"

/* Intermodule includes */
#include "coretask.h"
#include "plbsvm.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "coredbg.h"

/* Intramodule includes */
#include "plbevent.h"
#include "plbfile.h"

extern OS_EVENT *PLB_EV_QUEUE;


/* Extern functions */
extern STATUS XCSendEventFromProducer(XCONNECTION xconnection,
                            void *payload, UBYTE payload_size, OS_EVENT *pevent,
                            UBYTE source_id, UBYTE dest_id, ULONG msg_ev,
                            USHORT delay, USHORT attempts);


/*******************************************************************************
 *
 *  Function Name : PlbOpenPlayback
 *  Description   : Stores xconnection and file_name and posts an event to open
 *                  the file using the Playback task.
 *  Parameters    : xconnection, resue_xconn, *file_name
 *  Changes       : playback_files
 *  Returns       : NONE
 *
 ******************************************************************************/
STATUS PlbOpenPlayback(XCONNECTION xconnection, UBYTE *file_name, BOOLEAN drm_protected)
{
    STATUS status = NOT_OK;
    PLB_PL_CONFIG_PLAYBACK pld_config_playback;
    PLB_PL_SYNC_RETURN return_payload;
    ULONG return_event;
    OS_STATUS os_stat;

    if(PlbGetPlaybackFile(xconnection, file_name, drm_protected) == OK)
    {
        pld_config_playback.xconnection = xconnection;

        if ((os_stat = OSQEasyPostSyncTimeout(&pld_config_playback, sizeof(pld_config_playback),
            PLB_EV_QUEUE, SVM_TASK, PLB_TASK, PLB_EV_CONFIG_PLAYBACK, &return_event,
            &return_payload, sizeof(return_payload), OS_NO_TIMEOUT)) == OK)
        {
            status = return_payload.status;
        }
        else
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlbOpenPlayback", "EasyPost Failed status = %d",os_stat));
        }
    }
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlbOpenPlayback", "Returns %d for xconn %d",status,xconnection));
    return(status);
}


/*******************************************************************************
 *
 *  Function Name : PlbStartPlayback
 *  Description   : Posts an event to start playback of the given xconnection
 *                  using the Playback task.
 *  Parameters    : xconnection
 *  Changes       : NONE
 *  Returns       : NONE
 *
 ******************************************************************************/
STATUS PlbStartPlayback(XCONNECTION xconnection)
{
    STATUS status = NOT_OK;
    PLB_PL_START_PLAYBACK pld_start_playback;
    PLB_PL_SYNC_RETURN return_payload;
    ULONG return_event;
    OS_STATUS os_stat;

    pld_start_playback.xconnection = xconnection;

    if ((os_stat=OSQEasyPostSyncTimeout(&pld_start_playback, sizeof(pld_start_playback),
                            PLB_EV_QUEUE, SVM_TASK, PLB_TASK, PLB_EV_START_PLAYBACK, &return_event,
                            &return_payload, sizeof(return_payload), OS_NO_TIMEOUT)) == OK)
    {
        status = return_payload.status;
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlbStartPlayback", "EasyPost Failed status = %d",os_stat));
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlbStartPlayback", "Returns %d for xconn %d",status,xconnection));
    /* kick off DSMCC section filtering */
    if (status == OK)
    {
        DBM_PL_NEW_TS_STATUS new_ts_status;
        /* set playback ts status */
        new_ts_status.ts_status = TRANSPORT_STREAM_ACTIVE;
        new_ts_status.xconnection = xconnection;

        XCSendEventFromProducer(xconnection,
                                &new_ts_status, sizeof(DBM_PL_NEW_TS_STATUS),
                                DBM_EV_QUEUE, DBM_TASK, SVM_TASK,
                                DBM_EV_NEW_TS_STATUS, 1, 0);

    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : PlbStopPlayback
 *  Description   : Posts an event to stop playback of the given xconnection
 *                  using the Playback task.
 *  Parameters    : xconnection
 *  Changes       : NONE
 *  Returns       : NONE
 *
 ******************************************************************************/
STATUS PlbStopPlayback(XCONNECTION xconnection)
{
    STATUS status = NOT_OK;
    PLB_PL_STOP_PLAYBACK pld_stop_playback;
    PLB_PL_SYNC_RETURN return_payload;
    ULONG return_event;
    OS_STATUS os_stat;

    pld_stop_playback.xconnection = xconnection;

    if ((os_stat = OSQEasyPostSyncTimeout(&pld_stop_playback, sizeof(pld_stop_playback),
        PLB_EV_QUEUE, SVM_TASK, PLB_TASK, PLB_EV_STOP_PLAYBACK, &return_event,
        &return_payload, sizeof(return_payload), OS_NO_TIMEOUT)) == OK)
    {
        status = return_payload.status;
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlbStopPlayback", "EasyPost Failed status = %d",os_stat));
    }
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlbStopPlayback", "Returns %d for xconn %d",status,xconnection));
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : PlbEndPlayback
 *  Description   : Posts an event to end playback of the given xconnection
 *                  using the Playback task.
 *  Parameters    : xconnection
 *  Changes       : NONE
 *  Returns       : NONE
 *
 ******************************************************************************/
STATUS PlbEndPlayback(XCONNECTION xconnection)
{
    STATUS status = NOT_OK;
    PLB_PL_END_PLAYBACK pld_end_playback;
    PLB_PL_SYNC_RETURN return_payload;
    ULONG return_event;
    OS_STATUS os_stat;

    pld_end_playback.xconnection = xconnection;

    if ((os_stat=OSQEasyPostSyncTimeout(&pld_end_playback, sizeof(pld_end_playback),
        PLB_EV_QUEUE, SVM_TASK, PLB_TASK, PLB_EV_END_PLAYBACK, &return_event,
        &return_payload, sizeof(return_payload), OS_NO_TIMEOUT)) == OK)
    {
        status = return_payload.status;
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlbEndPlayback", "EasyPost Failed status = %d",os_stat));
    }
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlbEndPlayback", "Returns %d for xconn %d",status,xconnection));
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : PlbSetPlayPosition
 *  Description   : Posts an event to set play position of the given xconnection
 *                  using the Playback task.
 *  Parameters    : xconnection
 *  Changes       : NONE
 *  Returns       : NONE
 *
 ******************************************************************************/
STATUS PlbSetPlayPosition(void *payload)
{
    STATUS                      status = NOT_OK;
    PLB_PL_SET_PLAY_POSITION    *pld_plb_play_position = (PLB_PL_SET_PLAY_POSITION *)payload;
    PLB_PL_SYNC_RETURN          return_payload;
    ULONG                       return_event;
    OS_STATUS                   os_stat;

    if ((os_stat = OSQEasyPostSyncTimeout(pld_plb_play_position, sizeof(PLB_PL_SET_PLAY_POSITION),
                        PLB_EV_QUEUE, SVM_TASK, PLB_TASK, PLB_EV_SET_PLAY_POSITION, &return_event,
                        &return_payload, sizeof(return_payload), OS_NO_TIMEOUT)) == OK)
    {
        status = return_payload.status;
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlbSetPlayPosition", "EasyPost Failed status = %d",os_stat));
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlbSetPlayPosition", "Returns %d",status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : PlbSetPlaySpeed
 *  Description   : Posts an event to set play speed of the given xconnection
 *                  using the Playback task.
 *  Parameters    : xconnection
 *  Changes       : NONE
 *  Returns       : NONE
 *
 ******************************************************************************/
STATUS PlbSetPlaySpeed(void *payload)
{
    STATUS                      status = NOT_OK;
    PLB_PL_SET_PLAY_SPEED       *pld_plb_play_speed = (PLB_PL_SET_PLAY_SPEED *)payload;
    PLB_PL_SYNC_RETURN          return_payload;
    ULONG                       return_event;
    OS_STATUS                   os_stat;

    if ((os_stat = OSQEasyPostSyncTimeout(pld_plb_play_speed, sizeof(PLB_PL_SET_PLAY_POSITION),
                        PLB_EV_QUEUE, SVM_TASK, PLB_TASK, PLB_EV_SET_PLAY_SPEED, &return_event,
                        &return_payload, sizeof(return_payload), OS_NO_TIMEOUT)) == OK)
    {
        status = return_payload.status;
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlbSetPlaySpeed", "EasyPost Failed status = %d",os_stat));
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlbSetPlaySpeed", "Returns %d",status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : PlbReachedBOF
 *  Description   : Posts an event telling the playback task that we have
 *                  reached the BOF.
 *  Parameters    : xconnection
 *  Changes       : NONE
 *  Returns       : NONE
 *
 ******************************************************************************/
STATUS PlbReachedBOF(XCONNECTION xconnection)
{
    STATUS status = NOT_OK;
    PLB_PL_BEGINNING_OF_FILE pld_bof;
    OS_STATUS os_stat;

    pld_bof.xconnection = xconnection;

    if ((os_stat=OSQEasyPost(&pld_bof, sizeof(pld_bof), PLB_EV_QUEUE,
        SVM_TASK, PLB_TASK, PLB_EV_BEGINNING_OF_FILE)) == OK)
    {
        status = OK;
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlbReachedBOF", "EasyPost Failed status = %d",os_stat));
    }
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlbReachedBOF", "Returns %d for xconn %d",status,xconnection));

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : PlbReachedEOF
 *  Description   : Posts an event telling the playback task that we have
 *                  reached the EOF.
 *  Parameters    : xconnection
 *  Changes       : NONE
 *  Returns       : NONE
 *
 ******************************************************************************/
STATUS PlbReachedEOF(XCONNECTION xconnection)
{
    STATUS status = NOT_OK;
    PLB_PL_END_OF_FILE pld_eof;
    OS_STATUS os_stat;

    pld_eof.xconnection = xconnection;

    if ((os_stat=OSQEasyPost(&pld_eof, sizeof(pld_eof), PLB_EV_QUEUE,
        SVM_TASK, PLB_TASK, PLB_EV_END_OF_FILE)) == OK)
    {
        status = OK;
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlbReachedEOF", "EasyPost Failed status = %d",os_stat));
    }
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlbReachedEOF", "Returns %d for xconn %d",status,xconnection));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : PlbNwReadTimeOut
 *  Description      : Posts an event telling the playback task that we are unable to read data
 *                         from network within the specified time.
 *  Parameters      : xconnection
 *  Changes          : NONE
 *  Returns           : NONE
 *
 ******************************************************************************/
STATUS PlbNwReadTimeOut(XCONNECTION xconnection)
{
    STATUS status = NOT_OK;
    PLB_PL_NW_READ_TIMEOUT pld_nw_read_timeout;
    OS_STATUS os_stat;

    pld_nw_read_timeout.xconnection = xconnection;

    if ((os_stat=OSQEasyPost(&pld_nw_read_timeout, sizeof(pld_nw_read_timeout), PLB_EV_QUEUE,
        SVM_TASK, PLB_TASK, PLB_EV_NW_READ_TIMEOUT)) == OK)
    {
        status = OK;
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlbNwReadTimeOut", "EasyPost Failed status = %d",os_stat));
    }
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlbNwReadTimeOut", "Returns %d for xconn %d",status,xconnection));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : PlbNewCAServiceStatus
 *  Description   : Posts an event telling the playback task that the playback
 *                  xconnection has been authorised/deauthorised.
 *  Parameters    : xconnection
 *  Changes       : NONE
 *  Returns       : NONE
 *
 ******************************************************************************/
STATUS PlbNewCAServiceStatus(XCONNECTION xconnection, PLAYBACK_CA_SERVICE_STATUS service_ca_status)
{
    STATUS status = NOT_OK;
    PLB_PL_CA_SERVICE_STATUS pld_ca_service_status;
    OS_STATUS os_stat;

    pld_ca_service_status.xconnection = xconnection;
    pld_ca_service_status.service_ca_status = service_ca_status;

    if ((os_stat=OSQEasyPost (&pld_ca_service_status, sizeof(pld_ca_service_status), PLB_EV_QUEUE,
        SVM_TASK, PLB_TASK, PLB_EV_CA_SERVICE_STATUS)) == OK)
    {
        status = OK;
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlbNewCAServiceStatus", "EasyPost Failed status = %d",os_stat));
    }
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlbNewCAServiceStatus", "Returns %d for xconn %d",status,xconnection));

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : PlbNewVideoStatus
 *  Description   : Posts an event telling the playback task that the Video
 *                  has stopped.
 *  Parameters    : xconnection
 *  Changes       : NONE
 *  Returns       : NONE
 *
 ******************************************************************************/
STATUS PlbNewVideoStatus(XCONNECTION xconnection, PLAYBACK_ES_STATUS video_status)
{
    STATUS status = NOT_OK;
    PLB_PL_VIDEO_STATUS pld_video_status;
    OS_STATUS os_stat;

    pld_video_status.xconnection = xconnection;
    pld_video_status.video_status = video_status;

    if ((os_stat=OSQEasyPost (&pld_video_status, sizeof(pld_video_status), PLB_EV_QUEUE,
        SVM_TASK, PLB_TASK, PLB_EV_VIDEO_STATUS)) == OK)
    {
        status = OK;
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlbNewVideoStatus", "EasyPost Failed status = %d",os_stat));
    }
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlbNewVideoStatus", "Returns %d for xconn %d",status,xconnection));

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : PlbNewAudioStatus
 *  Description   : Posts an event telling the playback task that the Audio
 *                  has stopped.
 *  Parameters    : xconnection
 *  Changes       : NONE
 *  Returns       : NONE
 *
 ******************************************************************************/
STATUS PlbNewAudioStatus(XCONNECTION xconnection, PLAYBACK_ES_STATUS audio_status)
{
    STATUS status = NOT_OK;
    PLB_PL_AUDIO_STATUS pld_audio_status;
    OS_STATUS os_stat;

    pld_audio_status.xconnection = xconnection;
    pld_audio_status.audio_status = audio_status;

    if ((os_stat=OSQEasyPost (&pld_audio_status, sizeof(pld_audio_status), PLB_EV_QUEUE,
        SVM_TASK, PLB_TASK, PLB_EV_AUDIO_STATUS)) == OK)
    {
        status = OK;
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlbNewAudioStatus", "EasyPost Failed status = %d",os_stat));
    }
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlbNewAudioStatus", "Returns %d for xconn %d",status,xconnection));

    return(status);
}



