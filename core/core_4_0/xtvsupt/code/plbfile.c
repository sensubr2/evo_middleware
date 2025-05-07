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
*  File Name           :  plbfile.c
*  Author              :  Anxo Cerqueiro
*  Originated          :  07/10/03 13:35:55
*
*  Description         :  Functions to deal with playback
*                         issues and call the drivers.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.17  $$Author:   rameshbabup  $$Date:   Jul 19 2007 15:02:40  $
*
******************************************************************************/
/* ANSI includes */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdidemux.h"
#include "hx_vcr.h"
#include "device.h"
#include "shim_ip.h"

#ifdef CDI
#include "hdishim_common.h"
#endif

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apirtc.h"
#include "apixdbg.h"
#include "apicontext.h"

/* Intermodule includes */
#include "xtvfsapi.h"
#include "plbsvm.h"
#include "tv_core.h"
#include "xt_t048.h"
#include "database.h"
#include "xconn.h"
#include "ca_core.h"
#include "rtc.h"
#include "coretask.h"
#include "amsdefs.h"
#include "core_cfg.h"
#include "coredbg.h"
#include "subevent.h"


/* Intramodule includes */
#include "plbevent.h"
#include "plbfile.h"
#include "svm_remote_device.h"
#include "svm_client.h"

#define INVALID_PLAY_POSITION (0xFFFFFFFF)

#define MIN(a,b) (((a) < (b) && ((a) || (!b))) ? (a) : (b))

/* ULive01938730 - Need to make the CA authorisation timeout for Transcode Xconnection
   configurable */
#ifdef CORE_CONFIG_TRANSCODE_PLAYBACK_CA_AUTH_TIMEOUT

#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)
#define CA_TRANSCODE_AUTH_TIMEOUT    ((CORE_CONFIG_TRANSCODE_PLAYBACK_CA_AUTH_TIMEOUT) * (TIMER_TICKS_PER_SEC))
#else
#define CA_TRANSCODE_AUTH_TIMEOUT    (TIMER_TICKS_PER_SEC)
#endif /* defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) */

#else
#define CA_TRANSCODE_AUTH_TIMEOUT    (TIMER_TICKS_PER_SEC)
#endif /* CORE_CONFIG_TRANSCODE_PLAYBACK_CA_AUTH_TIMEOUT */

typedef enum
{
    FILE_POSITION_BOF,
    FILE_POSITION_PRE_BOF,
    FILE_POSITION_MOF,
    FILE_POSITION_PRE_EOF,
    FILE_POSITION_EOF
} FILE_POSITION;

typedef struct playback_file
{
    XCONNECTION                     xconnection;
    TAG                             file_tag;
    UBYTE                           file_name[MAX_EVENT_FILE_NAME];
    LONG                            requested_speed;
    LONG                            real_speed;
    FILE_POSITION                   position;
    PLAYBACK_ES_STATUS              video_status;
    PLAYBACK_ES_STATUS              audio_status;
    PLAYBACK_CA_SERVICE_STATUS      ca_service_status;
    HANDLE                          ca_alarm_handle;
/*NP Mod*/
/* Extra element added to say if its the first time that we have hit Anxo's algorithm*/
    BOOLEAN                         first_time;
    BOOLEAN                         drm_protected;
} PLAYBACK_FILE;


PLAYBACK_FILE playback_files[XC_MAX_NUM_PLAY_FILES];

/* Playback speed constraints */
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
static LONG playback_minspeed=1000, playback_maxspeed=64000;
static ULONG playback_step_granularity=1000;
#else
static LONG playback_minspeed, playback_maxspeed;
static ULONG playback_step_granularity;
#endif
static char video_file[]="stream.str";

void PlbSimulatePlaySpeed(void *dummy);

/*functions to stop/start subtitles on trick modes*/
extern void SuspendTeletext(void);
extern void ResumeTeletext(void);

#ifdef DVB_SUBTITLE_PAUSE_SUPPORT
extern void StartSubtitles(void);
extern void StopSubtitles(void);
#endif

static STATUS GetFileByXconnection(XCONNECTION xconnection, PLAYBACK_FILE **playback_file);
static STATUS GetFileByCaHandle(HANDLE handle, PLAYBACK_FILE **playback_file);
static STATUS BeginningOfFileReached(PLAYBACK_FILE *playback_file);
static STATUS EndOfFileReached(PLAYBACK_FILE *playback_file);
static STATUS CheckToSimualteSpeed(PLAYBACK_FILE *playback_file);
static STATUS NotifyNwReadTimeout(XCONNECTION xconnection);

static STATUS PLBFILEOpenPlay(XCONNECTION xconn, UBYTE *file_name, BOOLEAN drm_protected, TAG *file_tag);

#if defined (ENABLE_CONTENT_STREAMING) || defined (ENABLE_SYNC_AND_GO)
static BOOLEAN IsTrickPlaySupported(PLAYBACK_FILE *playback_file);
#endif

#ifdef ENABLE_MEDIA_GATEWAY
extern HDI_STATUS HDISHIM_SetFileVirtualBoundary (TAG tag, ULONG start_pos_in_ms, ULONG end_pos_in_ms);
static STATUS GetVerticalContentStreamingInfo(XCONNECTION xconnection, VERTICAL_PLAYBACK_STREAMING_INFO *vertical_streaming_info);
#endif

#ifdef ENABLE_SYNC_AND_GO
static STATUS CheckAndCreateDirectory(UBYTE *folder_name, FILE_OPEN_MODE* open_mode);
extern STATUS CONTEXT_GetContextByXconnection(XCONNECTION xconn, CONTEXT **pcontext);
#endif /* ENABLE_SYNC_AND_GO */

/****************************************************************************
 *
 *  Function Name : InitPlaybackStructures
 *  Description   : Initialised playback_file array slots as not used.
 *
 *  Parameters    : None
 *  Changes       : playback_files
 *  Returns       : None
 *
 ******************************************************************************/
void InitPlaybackStructures(void)
{
    int i;

    for (i=0; i < XC_MAX_NUM_PLAY_FILES; i++)
    {
        playback_files[i].xconnection = XCONNECTION_INVALID;
/*NP Mod*/
/* Intilalise fist time variable to yes - haven't run Anxo's algorithm yet */
        playback_files[i].first_time = TRUE;
        playback_files[i].drm_protected = FALSE;

    }
}


/****************************************************************************
 *
 *  Function Name : PlbGetPlaybackFile
 *  Description   : Gets a slot for xconnection given and stores file_name on
 *                  it.
 *
 *  Parameters    : IN:  xconnection,  *file_name
 *                  OUT: none
 *  Changes       : playback_files
 *  Returns       : OK: file structure initialised
 *                  NOT_OK: no empty slots
 *
 ******************************************************************************/
STATUS PlbGetPlaybackFile(XCONNECTION xconnection, UBYTE * file_name, BOOLEAN drm_protected)
{
    int i;
    STATUS status = NOT_OK;

    for (i=0; i < XC_MAX_NUM_PLAY_FILES; i++)
    {
        if (playback_files[i].xconnection == XCONNECTION_INVALID)
        {
            playback_files[i].xconnection = xconnection;
            memcpy(playback_files[i].file_name, file_name, MAX_EVENT_FILE_NAME);
            playback_files[i].requested_speed = PLB_REAL_TIME_SPEED;
            playback_files[i].real_speed = PLB_REAL_TIME_SPEED;
            playback_files[i].position = FILE_POSITION_BOF;
            playback_files[i].video_status = PLAYBACK_ES_STOPPED;
            playback_files[i].audio_status = PLAYBACK_ES_STOPPED;
            playback_files[i].ca_service_status = SERVICE_NOT_AUTHORISED;
            playback_files[i].ca_alarm_handle = NULL;
            /*NP Mod*/
            /* reset first_time field*/
            playback_files[i].first_time = TRUE;
            playback_files[i].drm_protected = drm_protected;
            status = OK;
            break;
        }
    }
#if defined(DEBUG_PlbGetPlaybackFile)
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlbGetPlaybackFile", "Returns %d for xconn %lu",status,xconnection));
#endif
    return(status);
}


/****************************************************************************
 *
 *  Function Name : GetFileByXconnection
 *  Description   : Returns playback_file structure for given xconnection.
 *
 *  Parameters    : IN:  xconnection
 *                  OUT: **playback_file
 *  Changes       : None
 *  Returns       : OK:
 *                  NOT_OK: no playback_file for given xconnection
 *
 ******************************************************************************/
static STATUS GetFileByXconnection(XCONNECTION xconnection, PLAYBACK_FILE **playback_file)
{
    STATUS status = NOT_OK;
    int i;

    for (i=0; i < XC_MAX_NUM_PLAY_FILES; i++)
    {
        if (playback_files[i].xconnection == xconnection)
        {
            *playback_file = playback_files + i;
            status = OK;
            break;
        }
    }
#if defined(DEBUG_GetFileByXconnection)
/* Only print if theres an error, otherwise too many debug prints */
    if(status != OK)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetFileByXconnection", "Returns %d for xconn %lu",status,xconnection));
    }
#endif
    return(status);
}


/****************************************************************************
 *
 *  Function Name : PlbGetFileTag
 *  Description   : Returns file_tag for given xconnection.
 *
 *  Parameters    : IN:  xconnection
 *                  OUT: *file_tag
 *  Changes       : None
 *  Returns       : OK:
 *                  NOT_OK: no playback_file for given xconnection
 *
 ******************************************************************************/
STATUS PlbGetFileTag(XCONNECTION xconnection, TAG *file_tag)
{
    STATUS status = NOT_OK;
    PLAYBACK_FILE *playback_file;

    if (GetFileByXconnection(xconnection, &playback_file) == OK)
    {
        *file_tag = playback_file->file_tag;
        status = OK;
    }

    return(status);
}


/****************************************************************************
 *
 *  Function Name : PlbGetFileSpeed
 *  Description   : Returns file playback speed for given xconnection.
 *
 *  Parameters    : IN:  xconnection
 *                  OUT: *speed
 *  Changes       : None
 *  Returns       : OK:
 *                  NOT_OK: no playback_file for given xconnection
 *
 ******************************************************************************/
STATUS PlbGetFileSpeed(XCONNECTION xconnection, LONG *speed)
{
    STATUS status = NOT_OK;
    PLAYBACK_FILE *playback_file;

    if (GetFileByXconnection(xconnection, &playback_file) == OK)
    {
        *speed = playback_file->requested_speed;
        status = OK;
    }

    return(status);
}


/****************************************************************************
 *
 *  Function Name : PlbSetRequestedFileSpeed
 *  Description   : Stores requested playback speed for given xconnection.
 *
 *  Parameters    : IN:  xconnection, speed
 *                  OUT: None
 *  Changes       : playback_file
 *  Returns       : OK:
 *                  NOT_OK: no playback_file for given xconnection
 *
 ******************************************************************************/
STATUS PlbSetRequestedFileSpeed(XCONNECTION xconnection, LONG speed)
{
    STATUS status = NOT_OK;
    PLAYBACK_FILE *playback_file;

    if (GetFileByXconnection(xconnection, &playback_file) == OK)
    {
        playback_file->requested_speed = speed;
        status = OK;
    }

    return(status);
}


/****************************************************************************
 *
 *  Function Name : PlbIsFileSpeedSupported
 *  Description   : Checks if requested speed is supported and returns closest
 *                  value otherwise.
 *
 *  Parameters    : IN:  speed
 *                  OUT: speed, is_supported
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void PlbIsFileSpeedSupported(XLONG *speed, XBOOL *is_supported)
{
    XLONG outSpeed;
    XLONG offset_granularity;

    if (*speed > 0)
    {
        offset_granularity = playback_step_granularity;
    }
    else
    {
        offset_granularity = - (XLONG)playback_step_granularity;
    }


    /* Granularity adjusting */
    outSpeed = ((*speed + offset_granularity / 2) / offset_granularity) * offset_granularity;

    /* Side checking */
    if (outSpeed < playback_minspeed)
    {
        outSpeed = playback_minspeed;
    }
    else if (outSpeed > playback_maxspeed)
    {
        outSpeed = playback_maxspeed;
    }

    /* output boolean saying if supported */
    if(*speed != outSpeed)
    {
        *is_supported = XFALSE;
    }
    else
    {
        *is_supported = XTRUE;
    }

    /* output speed, closest value */
    *speed = outSpeed;
}

/****************************************************************************
 *
 *  Function Name : PLBFILEOpenPlay
 *  Description   : Opens the file for playback
 *                  WARNING!!!: This function accesses
 *                  service monitor resources like CONTEXT and PLAY TO HTTP info
 *                  without any semaphore protection since
 *                  service monitor is blocked by player task
 *                  during these operations.
 *
 *  Parameters    : xconn - xconnection number
 *                  file_name   - file name given by XTV
 *                  file_tag    - file tag returned by Drivers
 *
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS PLBFILEOpenPlay(XCONNECTION xconn, UBYTE *file_name, BOOLEAN drm_protected, TAG *file_tag)
{
    STATUS  ret_status = NOT_OK;

    XCONNTYPE xconn_type = XCONNTYPE_INVALID;
    SHIM_OPEN_PARAMS open_param;
    XCONN_EXT_INFO          xconn_ext_info;

#if defined (ENABLE_CONTENT_STREAMING) || defined (ENABLE_MEDIA_GATEWAY)
    PLAYBACK_STREAMING_INFO streaming_info = {NULL, NULL};
    VERTICAL_PLAYBACK_STREAMING_INFO vertical_streaming_info = {NULL, NULL, NULL};

#endif /* ENABLE_CONTENT_STREAMING */

#ifdef ENABLE_SYNC_AND_GO
    PLAYBACK_TRANSFER_INFO transfer_info = {NULL, NULL};
#endif /* ENABLE_SYNC_AND_GO */
#ifdef FUSION_PVR_PLAYBACK_SUPPORT
    UBYTE vfile_locator[FUSION_VFILE_LOCATOR_LEN] = {'\0'};
#endif
    ret_status = XCGetXconnType(xconn, &xconn_type);

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PLBFILEOpenPlay",
                      "xconn %u, xconn_type = %u, drm_protected[%d] ", xconn, xconn_type, drm_protected));

    if (ret_status == OK)
    {
        switch(xconn_type)
        {
#ifdef ENABLE_CONTENT_STREAMING
            case XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK:
            {
                open_param.type = SHIM_PLAYER_TYPE_DRM_TO_NETWORK;
                open_param.open_params.p2ndrm_params.file_name = file_name;

                xconn_ext_info.INFO.transcode.trans_info_mask = TRANSCODE_INFO_TYPE_SOURCE_CONTENT_TYPE;

                if (OK == X48_GetXconnExtendedInfo(
                                                  xconn,
                                                  TRANSCODE_EXT_INFO,
                                                  &xconn_ext_info))
                {
                    if (xconn_ext_info.INFO.transcode.content_type == CONTENT_TYPE_RB)
                    {
                        open_param.open_params.p2ndrm_params.is_rb = TRUE;
                    }
                    else
                    {
                        open_param.open_params.p2ndrm_params.is_rb = FALSE;
                    }
                }

                if (SVM_GetContentStreamingInfo(xconn, &streaming_info) == OK)
                {
                    open_param.open_params.p2ndrm_params.client_address = (UBYTE *)streaming_info.ip_addr;
                    open_param.open_params.p2ndrm_params.content_url = (UBYTE *)streaming_info.content_uri;
					if(drm_protected == TRUE)
	                {
	                    open_param.open_params.p2ndrm_params.encryption_type = SHIM_ENCRYPTION_TYPE_DRM;
	                }
	                else
	                {
	                    open_param.open_params.p2ndrm_params.encryption_type = SHIM_ENCRYPTION_TYPE_CA;
	                }
                    ret_status = (STATUS)HDISHIM_OpenPlayXt(xconn, &open_param, file_tag);
                    ret_status = OK;
                }
            }
                break;
#endif /* ENABLE_CONTENT_STREAMING */

#ifdef ENABLE_SYNC_AND_GO
            case XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE:
            {
                open_param.type = SHIM_PLAYER_TYPE_DRM_TO_HDD;
                open_param.open_params.p2hdrm_params.file_name = file_name;

                if(drm_protected == TRUE)
                {
                   open_param.open_params.p2hdrm_params.encryption_type = SHIM_ENCRYPTION_TYPE_DRM;
                }
                else
                {
                   open_param.open_params.p2hdrm_params.encryption_type = SHIM_ENCRYPTION_TYPE_CA;
                }

                ret_status = (STATUS)HDISHIM_OpenPlayXt(xconn, &open_param, file_tag);
                ret_status = OK;
            }
                break;

            case XCONNTYPE_TRANSFER_TO_NETWORK:
            {
                open_param.type = SHIM_PLAYER_TYPE_CONTENT_TRANSFER;
                open_param.open_params.ct_params.file_name = file_name;

                if (SVM_GetContentTransferInfo(xconn, &transfer_info) == OK)
                {
                    open_param.open_params.ct_params.client_address = (UBYTE *)transfer_info.ip_addr;
                    open_param.open_params.ct_params.content_url = (UBYTE *)transfer_info.content_uri;

                    ret_status = (STATUS)HDISHIM_OpenPlayXt(xconn, &open_param, file_tag);
                }
            }
                break;
#endif /* ENABLE_SYNC_AND_GO */

            case XCONNTYPE_PLAYBACK:
            {
                open_param.type = SHIM_PLAYER_TYPE_FROM_HDD;

                open_param.open_params.pfromHdd_params.disk_path = file_name;

                if(drm_protected == TRUE)
                {
                    open_param.open_params.pfromHdd_params.encryption_type = SHIM_ENCRYPTION_TYPE_DRM;
                }
                else
                {
                    open_param.open_params.pfromHdd_params.encryption_type = SHIM_ENCRYPTION_TYPE_CA;
                }
#ifdef FUSION_PVR_PLAYBACK_SUPPORT
                xconn_ext_info.INFO.program.prog_info_type = PROGRAM_INFO_FUSION_VFILE_LOCATOR;
                xconn_ext_info.INFO.program.prog_info.fusion_vfile_locator = vfile_locator;

                if (OK == X48_GetXconnExtendedInfo(
                                  xconn,
                                  PROGRAM_EXT_INFO,
                                  &xconn_ext_info))
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PLBFILEOpenPlay",
                                      " vfile_locator[%s]", vfile_locator));

                    if(vfile_locator[0] != '\0')
                    {
                        open_param.open_params.pfromHdd_params.fusion_vfile_locator = vfile_locator;
                    }
                    else
                    {
                        open_param.open_params.pfromHdd_params.fusion_vfile_locator = NULL;
                    }
                }
#endif

                ret_status  = (STATUS)HDISHIM_OpenPlayXt(xconn, &open_param, file_tag);
            }
            break;

#ifdef ENABLE_MEDIA_GATEWAY
            case XCONNTYPE_PLAY_DRM_TO_NETWORK:
            {
                open_param.type = SHIM_PLAYER_TYPE_PLAY_TO_CD;
                open_param.open_params.p2ndrm_params.file_name = file_name;


                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PLBFILEOpenPlay", "xconn '%d', encryption_type '%d'",xconn,xconn_ext_info.INFO.program.prog_info.encryption_type ));
                 if(drm_protected == TRUE)
                 {
                     open_param.open_params.pfromHdd_params.encryption_type = SHIM_ENCRYPTION_TYPE_DRM;
                 }
                 else
                 {
                     open_param.open_params.pfromHdd_params.encryption_type = SHIM_ENCRYPTION_TYPE_CA;
                 }

                if (SVM_GetContentStreamingInfo(xconn, &streaming_info) == OK)
                {
                    open_param.open_params.p2ndrm_params.client_address = (UBYTE *)streaming_info.ip_addr;
                    open_param.open_params.p2ndrm_params.content_url = (UBYTE *)streaming_info.content_uri;

                    ret_status = (STATUS)HDISHIM_OpenPlayXt(xconn, &open_param, file_tag);
                    ret_status = OK;
                }
            }
            break;

            case XCONNTYPE_PLAY_TO_VERTICAL_DEVICE:
            {
                open_param.type = SHIM_PLAYER_TYPE_PLAY_TO_VERTICAL_DEVICE;
                open_param.open_params.p2nvdrm_params.file_name= file_name;
                if (GetVerticalContentStreamingInfo(xconn, &vertical_streaming_info) == OK)
                {
                      open_param.open_params.p2nvdrm_params.unique_device_name = (UBYTE*)vertical_streaming_info.unique_device_name;
                      open_param.open_params.p2nvdrm_params.connection_manager_id = vertical_streaming_info.connection_manager_id;
                      open_param.open_params.p2nvdrm_params.http_request_id = vertical_streaming_info.http_request_id;
                      ret_status = (STATUS)HDISHIM_OpenPlayXt(xconn, &open_param, file_tag);
                      ret_status = OK;
                }
            }
            break;

#endif /* ENABLE_MEDIA_GATEWAY */


            default:
                ret_status  = (STATUS)HDIOpenPlayXt(xconn, file_name, file_tag);
                break;
        }
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"PLBFILEOpenPlay",
                      "ret_status = %d",ret_status));

    return ret_status;
}

/****************************************************************************
 *
 *  Function Name : ActionConfigPlayback
 *  Description   : Open file for playback and stores file_tag.
 *
 *  Parameters    : IN:  PLB_PL_CONFIG_PLAYBACK *
 *                  OUT: None
 *  Changes       : playback_file
 *  Returns       : OK: if file succesfully openned
 *                  NOT_OK: no playback_file for given xconnection
 *                  error back from HDIOpenPlayXt
 *
 ******************************************************************************/
STATUS ActionConfigPlayback(void *payload)
{
    PLB_PL_CONFIG_PLAYBACK * pld_config_playback = (PLB_PL_CONFIG_PLAYBACK *) payload;
    PLAYBACK_FILE *playback_file;
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
    char file_name[MAX_EVENT_FILE_NAME + sizeof(video_file) + 4];
#else
    char file_name[MAX_EVENT_FILE_NAME + 4];
#endif /* XTVSER_ENABLE_ANDROID_PLATFORM */
    STATUS status = NOT_OK;

    if (GetFileByXconnection(pld_config_playback->xconnection, &playback_file) == OK)
    {
         strcpy(file_name, (char *)playback_file->file_name);
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
        strcat(file_name, "\\");
        strcat(file_name, video_file);
#endif /* !XTVSER_ENABLE_ANDROID_PLATFOR */

#if defined(DEBUG_ActionConfigPlayback)
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionConfigPlayback", "Entering HDIOpenPlayXt for xconn %lu",pld_config_playback->xconnection));
#endif
        status = PLBFILEOpenPlay(playback_file->xconnection, (UBYTE *)file_name, playback_file->drm_protected, &playback_file->file_tag);
    }

    /* Post an event back to the SVM. To be done. */

#if defined(DEBUG_ActionConfigPlayback)
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionConfigPlayback", "Returns %d for xconn %lu",status,pld_config_playback->xconnection));
#endif

    return(status);
}


/****************************************************************************
 *
 *  Function Name : ActionStartPlayback
 *  Description   : Start playback for given xconnection.
 *
 *  Parameters    : IN:  PLB_PL_START_PLAYBACK *
 *                  OUT: None
 *  Changes       : None
 *  Returns       : OK: if playback successfully started
 *                  NOT_OK: no playback_file for given xconnection
 *                  error back from HDIStartPlayXt
 *
 ******************************************************************************/
STATUS ActionStartPlayback(void *payload)
{
    PLB_PL_START_PLAYBACK * pld_config_playback = (PLB_PL_START_PLAYBACK *) payload;
    PLAYBACK_FILE *playback_file;
    STATUS status = NOT_OK;
/*NP Mod*/
    PLB_PL_CA_SERVICE_STATUS pld_ca_service_status;
    XCONNTYPE xconn_type = XCONNTYPE_INVALID;
#ifdef ENABLE_MEDIA_GATEWAY
    XSTATUS xstatus = X_OK;
    XCONN_EXT_INFO	playback_boundary_info;
#endif

    if (GetFileByXconnection(pld_config_playback->xconnection, &playback_file) == OK)
    {
#if defined(DEBUG_ActionStartPlayback)
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionStartPlayback", "Entering HDIStartPlayXt for xconn %lu",pld_config_playback->xconnection));
#endif
        XCGetXconnType(pld_config_playback->xconnection, &xconn_type);

        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionStartPlayback", "xconn_type: %d",
                          xconn_type));
#ifdef ENABLE_MEDIA_GATEWAY

        /*
        * Get the boundary information for playback. When boundary is specified, the playback will be allowed only within
        * the boundaries. When we cross the boundary, depending on the position either EOF or BOF notification will be
        * sent
        */
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionStartPlayback", "<BOUNDARYSUPPORT>calling xtv to get boundary info xconn_type: %d",
                        xconn_type));

        xstatus = X48_GetXconnExtendedInfo(
                        pld_config_playback->xconnection,
                        PB_FILE_VIRTUAL_BOUNDARY_INFO,
                        &playback_boundary_info);

        if(xstatus==X_OK)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionStartPlayback", "<BOUNDARYSUPPORT>Calling shim to set the boundary xcon_type: %d",
                        xconn_type));
            HDISHIM_SetFileVirtualBoundary(
                        (TAG)pld_config_playback->xconnection,
                        playback_boundary_info.INFO.boundary_info.start_position_in_ms,
                        playback_boundary_info.INFO.boundary_info.end_position_in_ms );
        }

        if (xconn_type == XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK)
        {
            xstatus = X48_GetXconnExtendedInfo(
                            pld_config_playback->xconnection,
                            EXT_INFO_GROWING_STATUS,
                            &playback_boundary_info);
            if(xstatus==X_OK)
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionStartPlayback", "Calling shim to set the growing_status xcon_type: %d",
                          xconn_type));

                /*
                * In case of live streaming, growing_status will be 1
                * In case of recorded content streaming, growing status will be 0
                * In case of recording content streaming, initially growing status will be 1 and will be
                * changed to 0 once the recording is completed (i.e., when end boundary is set)
                */
                HDISHIM_SetGrowingStatus(pld_config_playback->xconnection, playback_boundary_info.INFO.growing_status);
            }
        }
#endif

#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
        HDIEnableVideoXt(0, TRUE);

		HDIEnableVideoPlaneXt(0, TRUE);

		HDIStartVideoXt(0);

		HDIStartAudioXt(0);
#endif
        status = HDIStartPlayXt(playback_file->file_tag);

/*NP Mod*/
/* This is the hack to kick off Anxo's algorithm. Simulate the verifier sending not authorized */
#if 1
        if (status == OK)
        {
            if (xconn_type != XCONNTYPE_TRANSFER_TO_NETWORK)
            {
                pld_ca_service_status.xconnection = pld_config_playback->xconnection;
                pld_ca_service_status.service_ca_status = SERVICE_NOT_AUTHORISED;

                OSQEasyPost (&pld_ca_service_status, sizeof(pld_ca_service_status), PLB_EV_QUEUE,
                PLB_TASK, PLB_TASK, PLB_EV_CA_SERVICE_STATUS);
            }
        }
#endif
    }

#if defined(DEBUG_ActionStartPlayback)
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionStartPlayback", "Returns %d for xconn %lu",status,pld_config_playback->xconnection));
#endif
    return(status);
}


/****************************************************************************
 *
 *  Function Name : ActionStopPlayback
 *  Description   : Stop playback for given xconnection.
 *
 *  Parameters    : IN:  PLB_PL_STOP_PLAYBACK *
 *                  OUT: None
 *  Changes       : None
 *  Returns       : OK: if playback successfully stopped
 *                  NOT_OK: no playback_file for given xconnection
 *                  error back from HDIStopPlayXt
 *
 ******************************************************************************/
STATUS ActionStopPlayback(void *payload)
{
    PLB_PL_STOP_PLAYBACK * pld_config_playback = (PLB_PL_STOP_PLAYBACK *) payload;
    PLAYBACK_FILE *playback_file;
    STATUS status = NOT_OK;

    if (GetFileByXconnection(pld_config_playback->xconnection, &playback_file) == OK)
    {
#if defined(DEBUG_ActionStopPlayback)
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionStopPlayback", "Entering HDIStopPlayXt for xconn %lu",pld_config_playback->xconnection));
#endif
        status = HDIStopPlayXt(playback_file->file_tag);

#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
        HDIStopVideoXt(0, 0);

        HDIStopAudioXt(0);
#endif

        if (playback_file->ca_alarm_handle != NULL)
        {
            CORE_CancelAlarm(playback_file->ca_alarm_handle);
            playback_file->ca_alarm_handle = NULL;
        }
    }


#if defined(DEBUG_ActionStopPlayback)
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionStopPlayback", "Returns %d for xconn %lu",status,pld_config_playback->xconnection));
#endif
    return(status);
}


/****************************************************************************
 *
 *  Function Name : ActionEndPlayback
 *  Description   : Close playback file for given xconnection.
 *
 *  Parameters    : IN:  PLB_PL_END_PLAYBACK *
 *                  OUT: None
 *  Changes       : None
 *  Returns       : OK: if playback file successfully closed
 *                  NOT_OK: no playback_file for given xconnection
 *                  error back from HDICloseFileXt
 *
 ******************************************************************************/
STATUS ActionEndPlayback(void *payload)
{
    PLB_PL_END_PLAYBACK * pld_end_playback = (PLB_PL_END_PLAYBACK *) payload;
    PLAYBACK_FILE *playback_file;
    STATUS status = NOT_OK;

    if (GetFileByXconnection(pld_end_playback->xconnection, &playback_file) == OK)
    {
#if defined(DEBUG_ActionEndPlayback)
     XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionEndPlayback", "Entering HDICloseFileXt for xconn %lu",pld_end_playback->xconnection));
#endif
        status = HDICloseFileXt(playback_file->file_tag);

        playback_file->xconnection = XCONNECTION_INVALID;
    }

    /* Post an event back to the SVM. To be done. */

#if defined(DEBUG_ActionEndPlayback)
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionEndPlayback", "Returns %d for xconn %lu",status,pld_end_playback->xconnection));
#endif
    return(status);
}


/****************************************************************************
 *
 *  Function Name : ActionSetPlayPosition
 *  Description   : Change play position for given xconnection and notifies
 *                  the new position to the PSC.
 *
 *  Parameters    : IN:  PLB_PL_SET_PLAY_POSITION *
 *                  OUT: None
 *  Changes       : None
 *  Returns       : OK: if new position has been requested to drivers
 *                  NOT_OK: no playback_file for given xconnection
 *
 ******************************************************************************/
STATUS ActionSetPlayPosition(void *payload)
{
    PLB_PL_SET_PLAY_POSITION *pld_play_position = (PLB_PL_SET_PLAY_POSITION *)payload;
    PLAYBACK_FILE *playback_file;
    OFFSET_TYPE offset_type;
    ULONG position_real;
    STATUS status = NOT_OK;

    if (GetFileByXconnection(pld_play_position->xconnection, &playback_file) == OK)
    {
        /* Map XT-T048 into HDI4 values */
        switch(pld_play_position->from_where)
        {
            case XPOSITION_OFFSET_CURRENT:
                offset_type = FILE_CURRENT;
                break;
            case XPOSITION_OFFSET_END:
                offset_type = FILE_END;
                break;
            case XPOSITION_OFFSET_START:
            default:
                offset_type = FILE_START;
                break;

        }

        /* Position is being changed, so need to suspend subtitles and teletext if enabled (ULive01743222) */
        SuspendSubtitles();
        SuspendTeletext();

        /* Set play position */
#if defined(DEBUG_ActionSetPlayPosition)
     XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSetPlayPosition", "Entering HDISetPlayPositionXt for xconn %lu",pld_play_position->xconnection));
#endif
        HDISetPlayPositionXt (playback_file->file_tag, offset_type, pld_play_position->position_milli);

        ResumeSubtitles();
        ResumeTeletext();

        /* Clear BOF/EOF */
        playback_file->position = FILE_POSITION_MOF;

        /* Request play position. It is refereced to the beginning */
        /* It is requested to notify the real status to PSC, perhaps different
        than requested one */
#if defined(DEBUG_ActionSetPlayPosition)
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSetPlayPosition", "Entering HDIGetPlayPositionXt for xconn %lu",pld_play_position->xconnection));
#endif
        if(HDIGetPlayPositionXt(playback_file->file_tag, &position_real) != OK)
        {
            /* If HDI function doesn't return OK, we send zero */
            position_real = 0;
        }

#if defined(DEBUG_ActionSetPlayPosition)
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSetPlayPosition", "Notify play position xconn %lu position %lu", playback_file->xconnection, position_real));
#endif

        /* Notify position to PSC */
        X48_CONN_Notify_Position(playback_file->xconnection, (XLONG)position_real,
                                 pld_play_position->request_tag);

        status = OK;
    }
#if defined(DEBUG_ActionSetPlayPosition)
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSetPlayPosition", "Returns %d for xconn %lu",status,pld_play_position->xconnection));
#endif
    return(status);
}


/****************************************************************************
 *
 *  Function Name : ActionGetPlayPosition
 *  Description   : Get play position from drivers and notifies PSC.
 *
 *  Parameters    : IN:  PLB_PL_GET_PLAY_POSITION *
 *                  OUT: None
 *  Changes       : None
 *  Returns       : OK: if new position has been given to PSC
 *                  NOT_OK: no playback_file for given xconnection
 *
 ******************************************************************************/
STATUS ActionGetPlayPosition(void *payload)
{
    PLB_PL_GET_PLAY_POSITION *pld_play_position = (PLB_PL_GET_PLAY_POSITION *)payload;
    PLAYBACK_FILE *playback_file;
    ULONG position_milli = INVALID_PLAY_POSITION;
    STATUS status = NOT_OK;

    if (GetFileByXconnection(pld_play_position->xconnection, &playback_file) == OK)
    {
        /* Request play position. It is refereced to the beginning */
#if defined(DEBUG_ActionGetPlayPosition)
     XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionGetPlayPosition", "Entering HDIGetPlayPositionXt for xconn %lu",pld_play_position->xconnection));
#endif
        if (HDIGetPlayPositionXt(playback_file->file_tag, &position_milli) != OK)
        {
            /* If HDI function doesn't return OK, we send zero */
            position_milli = 0;
        }

        pld_play_position->position = position_milli;
        status = OK;
    }

#if defined(DEBUG_ActionGetPlayPosition)
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionGetPlayPosition", "Returns %d for xconn %lu position %lu",status,pld_play_position->xconnection, position_milli));
#endif

    return(status);
}


/****************************************************************************
 *
 *  Function Name : ActionGetPlayPositionEx
 *  Description   : Get play position from drivers from required offset type and notifies PSC.
 *
 *  Parameters    : IN:  PLB_PL_GET_PLAY_POSITION_EX *
 *                  OUT: None
 *  Changes       : None
 *  Returns       : OK: if new position has been given to PSC
 *                  NOT_OK: no playback_file for given xconnection
 *
 ******************************************************************************/

STATUS ActionGetPlayPositionEx(void *payload)
{
    STATUS status = NOT_OK;
#ifdef CDI
    PLB_PL_GET_PLAY_POSITION_EX *pld_play_position = (PLB_PL_GET_PLAY_POSITION_EX *)payload;
    PLAYBACK_FILE *playback_file;
    OFFSET_TYPE offset_type;
    LONG position_milli = 0;

    if (GetFileByXconnection(pld_play_position->xconnection, &playback_file) == OK)
    {
        /* Request play position. It is refereced to the beginning */
#if defined(DEBUG_ActionGetPlayPosition)
     XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionGetPlayPositionEx", "Entering HDISHIM_GetPlayPosition for xconn %lu",pld_play_position->xconnection));
#endif
        /* Map XT-T048 into HDI4 values */
        switch(pld_play_position->from_where)
        {
            case XPOSITION_OFFSET_CURRENT:
                offset_type = FILE_CURRENT;
                break;
            case XPOSITION_OFFSET_END:
                offset_type = FILE_END;
                break;
            case XPOSITION_OFFSET_START:
            default:
                offset_type = FILE_START;
                break;
        }

        if (HDISHIM_GetPlayPosition(playback_file->file_tag, offset_type,&position_milli)!= OK)
        {
            /* If HDI function doesn't return OK, we send zero */
            position_milli = 0;
        }

        pld_play_position->position = position_milli;
        status = OK;
    }

#if defined(DEBUG_ActionGetPlayPosition)
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionGetPlayPositionEx", "Returns %d for xconn %lu position %lu",status,pld_play_position->xconnection, position_milli));
#endif

#endif /*CDI*/
    return(status);

}


/****************************************************************************
 *
 *  Function Name : ActionSetPlaySpeed
 *  Description   : Change play speed and stores new value in playback_files.
 *
 *  Parameters    : IN:  PLB_PL_SET_PLAY_SPEED *
 *                  OUT: None
 *  Changes       : playback_files
 *  Returns       : OK: if new speed successfully configured
 *                  NOT_OK: no playback_file for given xconnection
 *                  error from HDISetPlaySpeedXt
 *
 ******************************************************************************/
STATUS ActionSetPlaySpeed(void *payload)
{
    PLB_PL_SET_PLAY_SPEED *plb_play_speed = (PLB_PL_SET_PLAY_SPEED *)payload;
    PLAYBACK_FILE *playback_file;
    LONG config_speed;
    STATUS status = NOT_OK;

    if (GetFileByXconnection(plb_play_speed->xconnection, &playback_file) == OK)
    {

        /*CQ 1118850 - Check if simulation of speed needed */
        if (OK == CheckToSimualteSpeed(playback_file))
        {
            status = OK;
        }

        /*
        Case FILE_POSITION_PRE_BOF:
            If requested speed is in reverse direction don't reset PRE BOF,
            wait for AV Stop events from drivers to create BOF
        Case FILE_POSITION_PRE_EOF:
            If requested speed is in forward direction don't reset PRE EOF,
            wait for AV Stop events from drivers to create EOF
        Deafult:
            Clear EOF/BOF if NOT in Pre EOF / Pre BOF
        */
        switch (playback_file->position)
        {
            case FILE_POSITION_PRE_BOF:
            /* In PRE_BOF, trying to change Direction */
            if (playback_file->requested_speed > PLB_PAUSED_SPEED)
            {
                playback_file->position = FILE_POSITION_MOF;
            }
            break;
            case FILE_POSITION_PRE_EOF:
            /* In PRE_EOF, trying to change Direction */
            if (playback_file->requested_speed < PLB_PAUSED_SPEED)
            {
                playback_file->position = FILE_POSITION_MOF;
            }
            break;
            default:
                playback_file->position = FILE_POSITION_MOF;
            break;
        }

#ifdef DVB_SUBTITLE_PAUSE_SUPPORT
        /* There are 3C2 = 6 combinations.
            The speeds are:
            1. Real
            2. Pause
            3. Trick (2x, 4x etc)

            The combinations are:
            1. Pause -> Real
            2. Pause -> Trick
            3. Real -> Pause
            4. Real -> Trick
            5. Trick -> Pause
            6. Trick -> Real
        */

        /* Case 3: Real -> Pause */
        if ((playback_file->real_speed == PLB_REAL_TIME_SPEED) &&
            (playback_file->requested_speed == PLB_PAUSED_SPEED))
        {
            StopSubtitles();
            SuspendTeletext();
        }
        /* Case 1: Pause -> Real */
        else if ((playback_file->real_speed == PLB_PAUSED_SPEED) &&
                 (playback_file->requested_speed == PLB_REAL_TIME_SPEED))
        {
            StartSubtitles();
            ResumeTeletext();
        }
        /* Case 2,Case 4 and 5: Going from Real/Pause to Trick and Trick to Pause*/
        else if (playback_file->requested_speed != PLB_REAL_TIME_SPEED)
        {
            SuspendSubtitles();
            SuspendTeletext();
        }
        /* Case 6: Trick -> Real */
        else
        {
            ResumeSubtitles();
            ResumeTeletext();
        }

        DVB_SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ActionSetPlaySpeed", "SPEED:: Curr speed: %d and Req speed: %d ENTRY:\n",
                        playback_file->real_speed, playback_file->requested_speed));
#else
        if (playback_file->requested_speed != PLB_REAL_TIME_SPEED)
        {
            SuspendSubtitles();
            SuspendTeletext();
        }
        else
        {
            ResumeSubtitles();
            ResumeTeletext();
        }
#endif /* DVB_SUBTITLE_PAUSE_SUPPORT */

        /* Change speed in the drivers only if it is necessary */
        /*CQ1734601 - Subtitles continue to display when the RB playback has come to end and video is freezed*/
        if (playback_file->requested_speed != playback_file->real_speed)
        {
            /* copy value to be passed into drivers,
               request_speed might change before the function returns */
            config_speed = playback_file->requested_speed;
#if defined(DEBUG_ActionSetPlaySpeed)
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSetPlaySpeed", "Entering HDISetPlaySpeedXt for xconn %lu",playback_file->xconnection));
#endif
            status = HDISetPlaySpeedXt(playback_file->file_tag, config_speed);
            if (status == OK)
            {
                playback_file->real_speed = config_speed;
                DVB_SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ActionSetPlaySpeed", "SPEED:: Current speed set to %d\n", playback_file->real_speed));
            }
            else
            {
#if defined(DEBUG_ActionSetPlaySpeed)
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSetPlaySpeed", "HDISetPlaySpeedXt error x-%lu s-%d", plb_play_speed->xconnection, config_speed));
#endif
                /* recover real value and notify PSC */
                playback_file->requested_speed = playback_file->real_speed;
                DVB_SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ActionSetPlaySpeed","SPEED:: HDI Failed Current speed set to %d\n", playback_file->real_speed));
                X48_CONN_Notify_Speed(playback_file->xconnection, playback_file->requested_speed,
                plb_play_speed->request_tag);
#if defined(DEBUG_ActionSetPlaySpeed)
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSetPlaySpeed", "Notify speed %d", playback_file->real_speed));
#endif
            }
        }
        else
        {
            status = OK;
        }
    }
#if defined(DEBUG_ActionSetPlaySpeed)
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSetPlaySpeed", "Returns %d for xconn %lu",status,plb_play_speed->xconnection));
#endif
    return(status);
}


/****************************************************************************
 *
 *  Function Name : ActionBeginningOfFile
 *  Description   : Processes BOF. If neither audio nor video are running,
 *                  sends BOF to EPG, otherwise stores the value to send the
 *                  BOF to EPG as soon as both audio and video stop.
 *
 *  Parameters    : IN:  PLB_PL_END_OF_FILE *
 *                  OUT: None
 *  Changes       : playback_files
 *  Returns       : OK: BOF processed
 *                  NOT_OK: no playback_file for given xconnection
 *
 ******************************************************************************/
STATUS ActionBeginningOfFile(void *payload)
{
    PLB_PL_END_OF_FILE * pld_bof = (PLB_PL_END_OF_FILE *) payload;
    PLAYBACK_FILE *playback_file = NULL;
    STATUS status = NOT_OK;

    if (GetFileByXconnection(pld_bof->xconnection, &playback_file) == OK)
    {
        /* Send EOF to PSO/EPG if video/audio not being decoded */
        if ((playback_file->video_status == PLAYBACK_ES_STOPPED) &&
            (playback_file->audio_status == PLAYBACK_ES_STOPPED))
        {
            /*CQ 1118850 - EOF and BOF handling has been made similar*/
            status = BeginningOfFileReached(playback_file);
        }
        /* If the file is not going backwards, we will receive a new BOF so we ignore this one */
        else if (playback_file->real_speed <= PLB_PAUSED_SPEED)
        {
            playback_file->position = FILE_POSITION_PRE_BOF;
        }
        status = OK;
    }

#if defined(DEBUG_ActionBeginningOfFile)
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionBeginningOfFile", "Returns %d for xconn %lu",status,pld_bof->xconnection));
#endif
    return(status);
}

/****************************************************************************
 *
 *  Function Name : ActionNwReadTimeout
 *  Description   :    Processes Network read timeout.
 *                         If we are unable to get data from the network with in the specified time
 *                         sends EOF to EPG, otherwise stores the value to send the
 *                         EOF to EPG as soon as both audio and video stop.
 *
 *  Parameters    : IN:  PLB_PL_NW_READ_TIMEOUT *
 *                       OUT: None
 *  Changes        : playback_files
 *  Returns         : OK      : Netwrok time out error is processed
 *                       NOT_OK: no playback_file for given xconnection
 *
 ******************************************************************************/
STATUS ActionNwReadTimeout(void *payload)
{
    PLB_PL_NW_READ_TIMEOUT * pld_nw_read_timeout = (PLB_PL_NW_READ_TIMEOUT *) payload;
    STATUS status = NOT_OK;

    status = NotifyNwReadTimeout(pld_nw_read_timeout->xconnection);

#if defined(DEBUG_ActionNwReadTimeout)
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionNwReadTimeout",
                      "Returns %d for xconn %lu",status,pld_nw_read_timeout->xconnection));
#endif
    return(status);
}



/****************************************************************************
 *
 *  Function Name : ActionEndOfFile
 *  Description   : Processes EOF. If neither audio nor video are running,
 *                  sends EOF to EPG, otherwise stores the value to send the
 *                  EOF to EPG as soon as both audio and video stop.
 *
 *  Parameters    : IN:  PLB_PL_END_OF_FILE *
 *                  OUT: None
 *  Changes       : playback_files
 *  Returns       : OK: EOF processed
 *                  NOT_OK: no playback_file for given xconnection
 *
 ******************************************************************************/
STATUS ActionEndOfFile(void *payload)
{
    PLB_PL_END_OF_FILE * pld_eof = (PLB_PL_END_OF_FILE *) payload;
    PLAYBACK_FILE       *playback_file = NULL;
    STATUS status = NOT_OK;

    if (GetFileByXconnection(pld_eof->xconnection, &playback_file) == OK)
    {
        /* Send EOF to PSO/EPG if video/audio not being decoded */
        if ((playback_file->video_status == PLAYBACK_ES_STOPPED) &&
            (playback_file->audio_status == PLAYBACK_ES_STOPPED))
        {
            /*CQ 1118850 - EOF and BOF handling has been made similar*/
            status = EndOfFileReached(playback_file);
        }
        /* If the file is not going forward, we will receive a new EOF so we ignore this one */
        else if (playback_file->real_speed >= PLB_PAUSED_SPEED)
        {
            playback_file->position = FILE_POSITION_PRE_EOF;
        }
        status = OK;
    }

#if defined(DEBUG_ActionEndOfFile)
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionEndOfFile", "Returns %d for xconn %lu",status,pld_eof->xconnection));
#endif
    return(status);
}


/****************************************************************************
 *
 *  Function Name : ActionPlayCaStatus
 *  Description   : If we are not authorised, set a timer with callback
 *                  function to change the position one second later.
 *
 *  Parameters    : IN:  PLB_PL_CA_SERVICE_STATUS *
 *  Changes       : playback_file
 *  Returns       : OK
 *
 ******************************************************************************/
STATUS ActionPlayCaStatus(void *payload)
{
    PLB_PL_CA_SERVICE_STATUS *pld_ca_service_status = (PLB_PL_CA_SERVICE_STATUS *)payload;
    PLAYBACK_FILE *playback_file;
    ULONG timeout = TIMER_TICKS_PER_SEC;
    XCONNTYPE xconn_type = XCONNTYPE_INVALID;

    if (GetFileByXconnection(pld_ca_service_status->xconnection, &playback_file) == OK)
    {
        if (pld_ca_service_status->service_ca_status == SERVICE_AUTHORISED)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionPlayCaStatus", "Playback %lu authorised", pld_ca_service_status->xconnection));
        }
        else
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionPlayCaStatus", "Playback %lu not authorised", pld_ca_service_status->xconnection));
        }

        playback_file->ca_service_status = pld_ca_service_status->service_ca_status;

        if (playback_file->ca_service_status == SERVICE_NOT_AUTHORISED)
        {
            if (playback_file->ca_alarm_handle == NULL)
            {
                XCGetXconnType(playback_file->xconnection, &xconn_type);
                /* Increasing the timeout for Transcode Xconn temporarily until
                   we get the actual value for VGV */
                if ((xconn_type == XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE) ||
                    (xconn_type == XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK) ||
                    (xconn_type == XCONNTYPE_TRANSFER_TO_NETWORK))
                {
                    timeout =  CA_TRANSCODE_AUTH_TIMEOUT;
                }
                playback_file->ca_alarm_handle = CORE_SetAlarm(timeout, PlbSimulatePlaySpeed);
            }
        }
        else if (playback_file->ca_alarm_handle != NULL)
        {
            CORE_CancelAlarm(playback_file->ca_alarm_handle);
            playback_file->ca_alarm_handle = NULL;
        }
    }

    return OK;
}


/****************************************************************************
 *
 *  Function Name : PlbSimulatePlaySpeed
 *  Description   : Callback function for the timer. Posts an event into
 *                  the Playback task (we cannot use the RTC stack).
 *
 *  Parameters    : IN:  handle to identify the timer
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void PlbSimulatePlaySpeed(void *handle)
{
    PLB_PL_SIMULATE_PLAY_SPEED pld_simulate_play_event;

    pld_simulate_play_event.ca_service_handle = handle;
    OSQEasyPost(&pld_simulate_play_event, sizeof(pld_simulate_play_event),
        PLB_EV_QUEUE, RTC_TASK, PLB_TASK, PLB_EV_SIMULATE_PLAY_SPEED);
}


/****************************************************************************
 *
 *  Function Name : GetFileByCaHandle
 *  Description   : Returns playback_file for given timer handle
 *
 *  Parameters    : IN:  HANDLE
 *                  OUT: PLAYBACK_FILE **
 *  Changes       : None
 *  Returns       : OK: handle found
 *                  NOT_OK: handle not found
 *
 ******************************************************************************/
static STATUS GetFileByCaHandle(HANDLE handle, PLAYBACK_FILE **playback_file)
{
    STATUS status = NOT_OK;
    int i;

    for (i=0; i < XC_MAX_NUM_PLAY_FILES; i++)
    {
        if (playback_files[i].ca_alarm_handle == handle)
        {
            *playback_file = playback_files + i;
            status = OK;
            break;
        }
    }
    return(status);
}


/****************************************************************************
 *
 *  Function Name : ActionSimulatePlaySpeed
 *  Description   : If not authorised and in middle of file and speed not
 *                  paused, then jump forward or backwards deppending on
 *                  the current speed. (Simulate trick modes)
 *
 *  Parameters    : IN:  PLAYBACK_FILE *
 *                  OUT:
 *  Changes       : playback_file
 *  Returns       : OK
 *
 ******************************************************************************/
STATUS ActionSimulatePlaySpeed(void *payload)
{
    PLAYBACK_FILE *playback_file = NULL;
    XLOCATOR_FILE file_locator;
    ULONG ca_hole_skip_length = 0;
    SHORT direction = 1;
    ULONG current_position = 0;
    XDURATION event_duration = 0;
    XCDATA xcdata_file_name;
    STATUS status = NOT_OK;
    BOOLEAN file_boundary_reached = FALSE;

    PLB_PL_SIMULATE_PLAY_SPEED * plb_simulate_play_speed =
        (PLB_PL_SIMULATE_PLAY_SPEED *) payload;

    if (GetFileByCaHandle(plb_simulate_play_speed->ca_service_handle, &playback_file) == OK)
    /*NP Mod*/
    /* I removed the MOF test because it was preventing Anxo's algorithm when we are at start of file */
    /* it used to check for not authorized and !paused. I split this logic because we need to start */
    /* Anxo's A if we are paused at start of file. */
    /* Set play speed to zero and normal either side of the StartPlay. This keeps metadata in sync  */
    /* unfortunately, as a result of this, file will play when you rewind it to start */
    {
        playback_file->ca_alarm_handle = NULL;  /*CQ 1118850 -Nullify the ca alarm handle as this is expired after invoking simulation*/
        if (playback_file->ca_service_status == SERVICE_NOT_AUTHORISED)
        {
            if(playback_file->requested_speed != PLB_PAUSED_SPEED)
            {
                if(playback_file->first_time != TRUE)
                {
                    if (playback_file->requested_speed < 0)
                    {
                        direction = (-1);
                    }

                    GetCAHoleSkipLength(&ca_hole_skip_length);

                    if(OK == HDIGetPlayPositionXt(playback_file->file_tag, &current_position)) /* Gives current location in milliseconds */
                    {
                        /* We skip packets in order to find an authorised part of the file again */
                        /*NP mod*/
                        /* Jump 2 minutes at the request of sky. If we don't, the service blocked */
                        /* OSD can remain for 2 mins. Confusing to customer who has paid for event */
                        /*CQ 1118850 - Handling both EOF and BOF while simulating speed*/
                        if (direction == 1)
                        {
                            xcdata_file_name.data = playback_file->file_name;
                            xcdata_file_name.length = strlen((char *)playback_file->file_name);
                            if(OK == XMW_LOCATOR_FILE_Make(&xcdata_file_name, XFILE_OPEN_MODE_LINEAR_APPEND, &file_locator))
                            {
                                status = XMW_PROGRAM_GetDuration((XLOCATOR_FILE *)&file_locator, &event_duration);
                                /* Gives event duration in milliseconds */
#if defined(DEBUG_ActionSimulatePlaySpeed)
                               XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSimulatePlaySpeed", "event_duration: %u, current_position: %u",event_duration,current_position));
#endif
                            }
                            /* CQ973433 */
                            /* If we encounter a CA Hole when decoder is stopped, the last frame pushed by the Media Streamer will not
                                 be consumed by the Decoder. So Media Streamer cannot report EOF. For this reason, core is reporting EOF if
                                 current position of playing event + CA_HOLE_SKIP_LEN  goes beyond the  total duration of the event. */
                            /* Here current_position and event_duration are in milliseconds and ca_hole_skip_length is in seconds.
                                 So inorder to convert ca_hole_skip_length into milliseconds we have to multiply with MILLISECS_PER_SEC */
                            if((OK == status) && ((current_position + (ca_hole_skip_length * MILLISECS_PER_SEC)) > (ULONG)event_duration))
                            {
#if defined(DEBUG_ActionSimulatePlaySpeed)
                                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSimulatePlaySpeed", "Entering PlbReachedEOF for xconn %lu",playback_file->xconnection));
#endif
                                (void)EndOfFileReached(playback_file);
                                file_boundary_reached = TRUE;
                            }
                        }
                        else
                        {
                            if (current_position < (ca_hole_skip_length * MILLISECS_PER_SEC))
                            {
                                status = BeginningOfFileReached(playback_file);
                                file_boundary_reached = TRUE;
                            }
                        }
                    }

                    if (file_boundary_reached != TRUE)
                    {
                        playback_file->real_speed = PLB_PAUSED_SPEED;
#if defined(DEBUG_ActionSimulatePlaySpeed)
                        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSimulatePlaySpeed", "Entering HDISetPlaySpeedXt for xconn %lu",playback_file->xconnection));
#endif
                        HDISetPlaySpeedXt(playback_file->file_tag, PLB_PAUSED_SPEED);

#if defined(DEBUG_ActionSimulatePlaySpeed)
                        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSimulatePlaySpeed", "Entering HDISetPlayPositionXt for xconn %lu",playback_file->xconnection));
#endif

                        HDISetPlayPositionXt(playback_file->file_tag, FILE_CURRENT,
                                    ca_hole_skip_length * PLB_REAL_TIME_SPEED * direction);
                        playback_file->real_speed = playback_file->requested_speed;

#if defined(DEBUG_ActionSimulatePlaySpeed)
                        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSimulatePlaySpeed", "Entering HDISetPlaySpeedXt for xconn %lu",playback_file->xconnection));
#endif
                        HDISetPlaySpeedXt(playback_file->file_tag, playback_file->requested_speed);
                        playback_file->ca_alarm_handle = CORE_SetAlarm(3*TIMER_TICKS_PER_SEC, PlbSimulatePlaySpeed);
                    }
                }
                else
                {
                    playback_file->first_time = FALSE;

                    if (XCIsCaHoleJumpRequired(playback_file->xconnection) == TRUE)
                    {
                        playback_file->ca_alarm_handle = CORE_SetAlarm(3*TIMER_TICKS_PER_SEC, PlbSimulatePlaySpeed);
                    }
                    else
                    {
                        HDISetPlaySpeedXt(playback_file->file_tag, PLB_PAUSED_SPEED);
                        X48_CONN_Notify_Running(
                                        playback_file->xconnection,
                                        XCONN_RUN_RESULT_ERROR_CA);
                    }
                }
            }
        }
    }

#if defined(DEBUG_ActionSimulatePlaySpeed)
    if (playback_file != NULL)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSimulatePlaySpeed", "Returns always OK for xconn %lu",playback_file->xconnection));
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSimulatePlaySpeed", "Does nothing"));
    }
#endif
    return(OK);
}


/****************************************************************************
 *
 *  Function Name : ActionPlayVideoStatus
 *  Description   : If video stopped and EOF/BOF already received from
 *                  drivers and audio is not running, send EOF/BOF to
 *                  the EPG.
 *
 *  Parameters    : IN: PLB_PL_VIDEO_STATUS *
 *                  OUT:
 *  Changes       : playback_files
 *  Returns       : OK: video status processed
 *                  NOT_OK: xconnection doesn't exist any more
 *
 ******************************************************************************/
STATUS ActionPlayVideoStatus(void *payload)
{
    PLB_PL_VIDEO_STATUS * pld_video_status = (PLB_PL_VIDEO_STATUS *) payload;
    PLAYBACK_FILE *playback_file;
    STATUS status = NOT_OK;

    if (GetFileByXconnection(pld_video_status->xconnection, &playback_file) == OK)
    {
        playback_file->video_status = pld_video_status->video_status;
#if defined(DEBUG_ActionPlayVideoStatus)
        if (pld_video_status->video_status == PLAYBACK_ES_STOPPED)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionPlayVideoStatus", "Play video stream stopped"));
        }
        else
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionPlayVideoStatus", "Play video stream running"));
        }
#endif

        if ((playback_file->video_status == PLAYBACK_ES_STOPPED) &&
            (playback_file->audio_status == PLAYBACK_ES_STOPPED))
        {
            if (playback_file->position == FILE_POSITION_PRE_EOF)
            {
                EndOfFileReached(playback_file);
            }
            else if (playback_file->position == FILE_POSITION_PRE_BOF)
            {
                /* Pause speed. Ensure speed is paused also in drivers */
                playback_file->requested_speed = PLB_PAUSED_SPEED;
                playback_file->real_speed = PLB_PAUSED_SPEED;
#if defined(DEBUG_ActionPlayVideoStatus)
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionPlayVideoStatus", "Entering HDISetPlaySpeedXt for xconn %lu",playback_file->xconnection));
#endif
                HDISetPlaySpeedXt(playback_file->file_tag, PLB_PAUSED_SPEED);

                playback_file->position = FILE_POSITION_BOF;
                X48_CONN_Notify_Eof(playback_file->xconnection, XEOF_POSITION_BEGIN);
#if defined(DEBUG_ActionPlayVideoStatus)
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionPlayVideoStatus", "Notify BOF"));
#endif
            }
        }
        status = OK;
    }

#if defined(DEBUG_ActionPlayVideoStatus)
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionPlayVideoStatus", "Returns %d for xconn %lu",status,pld_video_status->xconnection));
#endif
    return(status);
}


/****************************************************************************
 *
 *  Function Name : ActionPlayAudioStatus
 *  Description   : If audio stopped and EOF/BOF already received from
 *                  drivers and video is not running, send EOF/BOF to
 *                  the EPG.
 *
 *  Parameters    : IN: PLB_PL_AUDIO_STATUS *
 *                  OUT:
 *  Changes       : playback_files
 *  Returns       : OK: audio status processed
 *                  NOT_OK: xconnection doesn't exist any more
 *
 ******************************************************************************/
STATUS ActionPlayAudioStatus(void *payload)
{
    PLB_PL_AUDIO_STATUS * pld_audio_status = (PLB_PL_AUDIO_STATUS *) payload;
    PLAYBACK_FILE *playback_file;
    STATUS status = NOT_OK;

    if (GetFileByXconnection(pld_audio_status->xconnection, &playback_file) == OK)
    {
        playback_file->audio_status = pld_audio_status->audio_status;
#if defined(DEBUG_ActionPlayAudioStatus)
        if (pld_audio_status->audio_status == PLAYBACK_ES_STOPPED)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionPlayAudioStatus", "Play audio stream stopped"));
        }
        else
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionPlayAudioStatus", "Play audio stream running"));
        }
#endif

        if ((playback_file->video_status == PLAYBACK_ES_STOPPED) &&
            (playback_file->audio_status == PLAYBACK_ES_STOPPED))
        {
            if (playback_file->position == FILE_POSITION_PRE_EOF)
            {
                EndOfFileReached(playback_file);
            }
            else if (playback_file->position == FILE_POSITION_PRE_BOF)
            {
                /* Pause speed. Ensure speed is paused also in drivers */
                playback_file->requested_speed = PLB_PAUSED_SPEED;
                playback_file->real_speed = PLB_PAUSED_SPEED;
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionPlayAudioStatus", "Entering HDISetPlaySpeedXt for xconn %lu",playback_file->xconnection));
                HDISetPlaySpeedXt(playback_file->file_tag, PLB_PAUSED_SPEED);

                playback_file->position = FILE_POSITION_BOF;
                X48_CONN_Notify_Eof(playback_file->xconnection, XEOF_POSITION_BEGIN);
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionPlayAudioStatus", "Notify BOF"));
            }
        }
        status = OK;
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionPlayAudioStatus", "Returns %d for xconn %lu",status,pld_audio_status->xconnection));
    return(status);
}


/*********************************************************************
 * Function:   CORESetPlaySpeedLimitsXt
 *
 * Description:  Function used by the drivers to inform the core
 *      what its capabilities are with respect to fast forward and
 *      reverse/rewind.
 *
 * Returns:
 *     OK    :
 *     PARAMETER_ERROR    :
 *
 * Parameters:
 *     LONG  IN    minspeed. Fastest reverse speed supported ( <= 0 )
 *     LONG  IN    maxspeed. Fastess forward speed supported ( >= 1000)
 *     ULONG IN    step_granularity. Minimum step size. Not greater
 *              than the smaller of minspeed and maxspeed.
 *********************************************************************/
HDI_STATUS CORESetPlaySpeedLimitsXt (LONG minspeed, LONG maxspeed,
    ULONG step_granularity)
{
    HDI_STATUS status = OK;

    if((minspeed > PLB_PAUSED_SPEED) || (maxspeed < PLB_REAL_TIME_SPEED) ||
        (step_granularity > (ULONG)MIN(labs(minspeed),maxspeed)))
    {
        status = PARAMETER_ERROR;
    }

    else
    {
        playback_minspeed = minspeed;
        playback_maxspeed = maxspeed;
        playback_step_granularity = step_granularity;
    }

    return(status);
}

/****************************************************************************
 *
 *  Function Name : BeginningOfFileReached
 *
 *  Description   : Processes BOF
 *
 *  Parameters    : IN: playback_file - playback file reference
 *
 *  Changes       : playback_files
 *
 *  Returns       : OK      : BOF processed
 *                  NOT_OK  : BOF file wasnt reached
 *
*******************************************************************************/
static STATUS BeginningOfFileReached(PLAYBACK_FILE *playback_file)
{
    STATUS status = NOT_OK;

    /* Avoid sending BOF more than once */
    if (playback_file->position != FILE_POSITION_BOF)
    {
        /* Pause speed. Ensure speed is paused also in drivers */
        playback_file->requested_speed = PLB_PAUSED_SPEED;
        playback_file->real_speed = PLB_PAUSED_SPEED;
#if defined(DEBUG_ActionBeginningOfFile)
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionBeginningOfFile", "Entering HDISetPlaySpeedXt for xconn %lu", playback_file->xconnection));
#endif
        HDISetPlaySpeedXt(playback_file->file_tag, PLB_PAUSED_SPEED);
        playback_file->position = FILE_POSITION_BOF;

        X48_CONN_Notify_Eof(playback_file->xconnection, XEOF_POSITION_BEGIN);
#if defined(DEBUG_ActionBeginningOfFile)
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionBeginningOfFile", "Notify BOF"));
#endif
        status = OK;
    }

    return(status);
}

#if defined (ENABLE_CONTENT_STREAMING) || defined (ENABLE_SYNC_AND_GO)
/****************************************************************************
 *
 *  Function Name : IsTrickPlaySupported
 *
 *  Description   : Check whether trick mode calls can be made from mw or not
 *
 *  Parameters    : IN: playback_file - playback file reference
 *
 *  Changes       : None
 *
 *  Returns       : TRUE   : trick mode supported
 *                  FALSE  : trick mode not supported.
 *
 ******************************************************************************/
static BOOLEAN  IsTrickPlaySupported(PLAYBACK_FILE *playback_file)
{
    XCONNTYPE xconn_type = XCONNTYPE_INVALID;
    STATUS  status;
    BOOLEAN trick_play_supported = TRUE;

    status = XCGetXconnType(playback_file->xconnection, &xconn_type);

    if ((status == OK) &&
        ((xconn_type == XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK)
            || (xconn_type == XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE)
            || (xconn_type == XCONNTYPE_TRANSFER_TO_NETWORK)))
    {
        trick_play_supported = FALSE;
    }
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IsTrickPlaySupported", "xconn %d trick_play_supported %u", playback_file->xconnection, trick_play_supported));
    return trick_play_supported;
}
#endif /* defined (ENABLE_CONTENT_STREAMING) || defined (ENABLE_SYNC_AND_GO) */
/****************************************************************************
 *
 *  Function Name : EndOfFileReached
 *
 *  Description   : Processes EOF.
 *
 *
 *  Parameters    : IN: playback_file - playback file reference
 *
 *  Changes       : playback_files
 *
 *  Returns       : OK      : EOF processed
 *                  NOT_OK  : EOF wasnt reached
 *
 ******************************************************************************/
static STATUS EndOfFileReached(PLAYBACK_FILE *playback_file)
{
    STATUS status = NOT_OK;

    /*
     * This function should be called only after all the conditions of EOF is
     * processed. For example Audio/ Video Decoders finised decoding.
     */

    /* Avoid sending EOF more than once */
    if(playback_file->position != FILE_POSITION_EOF)
    {
#if defined (ENABLE_CONTENT_STREAMING) || defined (ENABLE_SYNC_AND_GO)
        if (IsTrickPlaySupported(playback_file) == TRUE)
#endif
        {
            /* Pause speed. Ensure speed is paused also in drivers */
            playback_file->requested_speed = PLB_PAUSED_SPEED;
            playback_file->real_speed = PLB_PAUSED_SPEED;
            /*CQ 1118850 - Handling EOF correctly and similar to BOF*/
#if defined(DEBUG_ActionEndOfFile)
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EndOfFileReached", "Entering HDISetPlaySpeedXt for xconn %lu", playback_file->xconnection));
#endif
            HDISetPlaySpeedXt(playback_file->file_tag, PLB_PAUSED_SPEED);
        }

        playback_file->position = FILE_POSITION_EOF;

        X48_CONN_Notify_Eof(playback_file->xconnection, XEOF_POSITION_END);
#if defined(DEBUG_ActionEndOfFile)
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EndOfFileReached", "Notify EOF"));
#endif


        status = OK;
    }

    return(status);
}

/****************************************************************************
 *
 *  Function Name : CheckToSimualteSpeed
 *
 *  Description   : When a new speed is set check if simulation is needed if so,
 *                  simulate the  speed until ca authorisation area is reached.
 *
 *
 *  Parameters    :
 *
 *  Changes       : playback_files
 *
 *  Returns       : OK      : EOF processed
 *
 *
 ******************************************************************************/
static STATUS CheckToSimualteSpeed(PLAYBACK_FILE *playback_file)
{
    STATUS status = NOT_OK;

    /*Simulate play speed only if not authorised and if speed other than pause, also alarm shouldnt be set already*/
    if((playback_file->ca_service_status == SERVICE_NOT_AUTHORISED) &&
        (playback_file->requested_speed  != PLB_PAUSED_SPEED) &&
        (playback_file->ca_alarm_handle == NULL))
    {
        playback_file->ca_alarm_handle = CORE_SetAlarm(TIMER_TICKS_PER_SEC, PlbSimulatePlaySpeed);
        status = OK;
    }

    return status;
}


/****************************************************************************
 *
 *  Function Name : NotifyNwReadTimeout
 *
  *  Description   : Processes Network read timeout.
 *                      If we are unable to get data from the network with in the specified time
 *                      sends EOF to EPG, otherwise stores the value to send the
 *                      EOF to EPG as soon as both audio and video stop.

 *  Parameters    : IN: xconnection - xconnection number
 *
 *  Changes       : playback_files
 *
 *  Returns       : OK      : Netwrok time out error is processed
 *                  NOT_OK  : no playback_file for given xconnection
 *
 ******************************************************************************/
static STATUS NotifyNwReadTimeout(XCONNECTION xconnection)
{
    PLAYBACK_FILE *playback_file;
    STATUS status = NOT_OK;

    if (GetFileByXconnection(xconnection, &playback_file) == OK)
    {
        /* Pause speed. Ensure speed is paused also in drivers */
        playback_file->requested_speed = PLB_PAUSED_SPEED;
        playback_file->real_speed = PLB_PAUSED_SPEED;
#if defined(DEBUG_ActionNwReadTimeout)
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NotifyNwReadTimeout", "Entering HDISetPlaySpeedXt for xconn %lu",xconnection));
#endif

        X48_CONN_Notify_Eof(xconnection, XEOF_POSITION_NETWORK_TIMEOUT);
#if defined(DEBUG_ActionNwReadTimeout)
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NotifyNwReadTimeout", "Notify Network Time out"));
#endif

        status = OK;
    }
    return(status);
}


/****************************************************************************
 *
 *  Function Name : PLBFileSetPosition
 *  Description   : Change play position for given xconnection and notifies
 *                  the new position to the PSC.
 *
 *  Parameters    : IN:  xconn  -Xconnection
 *                  IN:  position_milli - Position in milliseconds to be set
 *                  IN:  offset - Position offset value
 *  Changes       : None
 *  Returns       : OK: if new position has been requested to drivers
 *                  NOT_OK:Failure to set the position
 *
 ******************************************************************************/
STATUS PLBFileSetPosition(XCONNECTION xconn, ULONG position_milli,XPOSITION_OFFSET offset)
{
    STATUS ret_status = NOT_OK;
#ifdef ENABLE_SYNC_AND_GO
    PLB_PL_SET_PLAY_POSITION pld_play_position;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PLBFileSetPosition",
                      "Entering PLBFileSetPosition for xconn %lu position_milli = %lu ",
                      xconn,position_milli));

    pld_play_position.xconnection = xconn;
    pld_play_position.position_milli = position_milli;
    pld_play_position.request_tag = 0;
    pld_play_position.from_where = offset;

    ret_status = ActionSetPlayPosition((void *)&pld_play_position);
#endif /* ENABLE_SYNC_AND_GO */
    return ret_status;
}

#ifdef ENABLE_SYNC_AND_GO
/*******************************************************************************
 *
 *  Function Name : CheckAndCreateDirectory
 *  Description   : checks whether a directory with the given name exists
 *                  If yes sets the open mode as Append
 *                  Else creates the directory and sets the open mode as new
 *
 *  Parameters    : folder_name - folder name
 *                  open_mode - Open mode to convey whether its a new file to be opened or an existing
 *                              to be appended with.
 *
 *  Changes       : None
 *  Returns       : NOT_OK : Failure to get the information
 *                  OK: the requested information is in the output parameters.
 ******************************************************************************/

static STATUS CheckAndCreateDirectory(UBYTE *folder_name, FILE_OPEN_MODE* open_mode)
{
    XTVFSSTATUS xtvfs_status;
    Nboolean b_dir;
    STATUS ret_status = NOT_OK;

    xtvfs_status = XTVFS_IsDir((char *)folder_name, &b_dir);

    /* If directory exists, open file to append */
    if ((xtvfs_status == XTVFS_SUCCEED) && (b_dir == (Nboolean)TRUE))
    {
        *open_mode = FILE_LINEAR_APPEND;
        ret_status = OK;
    }
    else /* Otherwise, create directory and file */
    {
        xtvfs_status = XTVFS_MkDir((char *)folder_name);

        if (xtvfs_status == XTVFS_SUCCEED)
        {
            *open_mode = FILE_LINEAR_NEW;
            ret_status = OK;
        }
    }

    return(ret_status);
}

/*******************************************************************************
 *
 *  Function Name : COREGetDestinationFilename
 *  Description   : Returns the destination file name for the Transcode Xconnection
 *
 *  Parameters    : XCONNECTION: xconnection whose information is being requested.
 *                  params_length - Length of the filename_buffer
 *                  buffer - Buffer to store the destination file name
 *                  open_mode - Open mode to convey whether its a new file to be opened or an existing
 *                              to be appended with.
 *
 *  Changes       : None
 *  Returns       : PARAMETER_ERROR: Invalid parameter passed.
 *                  ERROR : Failure to get the information
 *                  OK: the requested information is in the output parameters.
 *  Note !!! - This function has to be called by SHIM in Servmon context only
 ******************************************************************************/
HDI_STATUS COREGetDestinationFilename (XCONNECTION xconnection, unsigned int params_length,
                                       char *buffer, FILE_OPEN_MODE *open_mode)
{
    HDI_STATUS ret_status = ERROR;
    CONTEXT *pcontext = NULL;
    UBYTE *folder_name = NULL;

    if ((NULL != buffer) && (NULL != open_mode) && (params_length > 0u ))
    {
        do
        {
            if (CONTEXT_GetContextByXconnection(xconnection, &pcontext) != OK)
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                  "COREGetDestinationFilename",
                                  "Failed to get the context for xconn [%u] !!",
                                  xconnection));
                break;
            }

            folder_name = pcontext->player_context.param.transcode.dest_folder_name;

            /* Check whether dir has to be created and
               Get the open mode received accordingly */
            if (CheckAndCreateDirectory(folder_name, open_mode) != OK)
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                  "COREGetDestinationFilename",
                                  "CheckDirAndGetFileOpenMode failed !!"));
                break;
            }

            snprintf(buffer, params_length , "%s\\%s",
                     folder_name, video_file);

            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                              "COREGetDestinationFilename",
                              "Destination file name is %s ", buffer));

            ret_status = OK;

        }while(0);
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                          "COREGetDestinationFilename",
                          "Invalid parameters passed !!"));
        ret_status = PARAMETER_ERROR;
    }

    return ret_status;
}
#endif /* ENABLE_SYNC_AND_GO */

#ifdef ENABLE_MEDIA_GATEWAY
/*******************************************************************************
 *
 *  Function Name : GetVerticalContentStreamingInfo
 *  Description   : Gives the content streaming information for playback to vertical device (IP Client)
 *
 *
 *
 *  Parameters     : xconnection, streaming_info
 *  Changes        : streaming_info
 *  Returns        : STATUS
 *
 *****************************************************************************/
static STATUS GetVerticalContentStreamingInfo(XCONNECTION xconnection, VERTICAL_PLAYBACK_STREAMING_INFO *vertical_streaming_info)
{
    SVM_CLIENT_PARAMS client_params;
    SVM_REMOTE_DEVICE *client_dev;
    CONTEXT *pcontext = NULL;
    STATUS  ret_status = NOT_OK;

    PLAY_TO_HTTP_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "GetVerticalContentStreamingInfo",
                             "xconnection = %d",xconnection));

    if (CONTEXT_GetContextByXconnection(xconnection, &pcontext) == OK)
    {
        client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_VERTICAL_DEVICE_INFO_REMOTE_DEVICE_ID;

        XCGetLock();

        if(SVM_ClientGetInfo(pcontext->player_context.param.streaming.client_id, &client_params)== OK)
        {
            if (SVM_GetRemoteDeviceInfo(client_params.params.remote_device_id,
                                       &client_dev) == OK)
            {
                vertical_streaming_info->unique_device_name = &client_dev->dev_name[0];
                PLAY_TO_HTTP_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "GetVerticalContentStreamingInfo",
                                       "unique_device_name = %s",vertical_streaming_info->unique_device_name));

                client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_VERTICAL_DEVICE_INFO_CM_ID;
                if(SVM_ClientGetInfo(pcontext->player_context.param.streaming.client_id, &client_params)== OK)
                {
                    vertical_streaming_info->connection_manager_id = client_params.params.cm_id;
                    PLAY_TO_HTTP_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "GetVerticalContentStreamingInfo",
                                       "connection_manager_id = %lu",vertical_streaming_info->connection_manager_id));

                    client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_VERTICAL_DEVICE_INFO_HTTP_REQ_IDENTIFIER;
                    if(SVM_ClientGetInfo(pcontext->player_context.param.streaming.client_id, &client_params)== OK)
                    {
                        vertical_streaming_info->http_request_id = client_params.params.http_request_identifier;
                    PLAY_TO_HTTP_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "GetVerticalContentStreamingInfo",
                                       "http_request_id = %lu",vertical_streaming_info->http_request_id ));
                        ret_status = OK;
                    }
                }
            }
        }

        XCFreeLock();
    }
    return ret_status;
}
#endif

