/****************************Copyright (c) 2010  : NDS********************
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*************************************************************************
*
*  Project Name      :   DROID
*  Task/Module Name  :   AV
*  File Name         :   av_TestCase.c
*  Author            :   abhisgu6
*  Originated        :   18/05/2017
*  Description       :   AV TestCases
*
**************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apisvm.h"
#include "ucos.h"


/* Intermodule includes */
#include "coredbg.h"
#include "hditype.h"
#include "hdievent.h"
#include "hdifront.h"
#include "hdidemux.h"
#include "hdivideo.h"
#include "suite_av.h"
#include "suite_frontend.h"

#define DEVICE_NO                 0
#define XCONNECTION             1
#define VIDEO_PLANE_ENABLED     1
#define SD_VIDEO_MPEG2_PID      81
#define SD_AUDEO_MPEG2_PID      82
#define HD_VIDEO_H264_PID       1351
#define HD_AUDEO_H264_PID       1352
#define DEFAULT_VIDEO_PID         0
#define DEFAULT_AUDEO_PID         0
#define DEFAULT_TYPE             0
#define PARAMETER_ERROR         5

ESDESC                 es_pids[3];
UBYTE                 no_components     = 3;
MODULATION_PARAMS     modulation_p1     = {0x185000, 0};
RATE_PARAMS         rate_p1          = {0, 0x3000000, FEC_1_2};

static void SelectStreamPID(SET_STREAM_PID stream_pid)
{
   switch (stream_pid)
    {
        case SD_MPEG2:
            es_pids[0].es_pid = SD_VIDEO_MPEG2_PID;
            es_pids[0].type = ESD_VIDEO;
            es_pids[1].es_pid = SD_AUDEO_MPEG2_PID;
            es_pids[1].type = ESD_AUDIO;
            es_pids[2].es_pid = SD_VIDEO_MPEG2_PID;
            es_pids[2].type = ESD_PCR;
            break;
        case HD_H264:
            es_pids[0].es_pid = HD_VIDEO_H264_PID;
            es_pids[0].type = ESD_VIDEO_MPEG4;
            es_pids[1].es_pid = HD_AUDEO_H264_PID;
            es_pids[1].type = ESD_AUDIO;
            es_pids[2].es_pid = HD_VIDEO_H264_PID;
            es_pids[2].type = ESD_PCR;
            break;
        default:
            es_pids[0].es_pid = DEFAULT_VIDEO_PID;
            es_pids[0].type =   DEFAULT_TYPE;
            es_pids[1].es_pid = DEFAULT_AUDEO_PID;
            es_pids[1].type =   DEFAULT_TYPE;
            es_pids[2].es_pid = DEFAULT_VIDEO_PID;
            es_pids[2].type =   DEFAULT_TYPE;
            break;    
        }
}

/*******************************************************************************
*
*  Function Name   : AV_TestCase_1
*
*  Description     : With SD stream type
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives Frontend test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS AV_TestCase_1(ULONG testcase_id)
{
    STATUS                 status           = NOT_OK;
    STATUS                 local_status     = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AV_TestCase_1",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    /* stream type - SD */                     
    SelectStreamPID(SD_MPEG2);
 
    status = HDIDemuxRouteXt(DEVICE_NO, XCONNECTION, PDT_SATFRONTEND, DEVICE_NO, CDT_DECODER, DEVICE_NO);
    if (status == OK)
    {
        status = HDISetConsumerPidsXt(DEVICE_NO, no_components, es_pids);

        if (status == OK)
        {
            status = HDIEnableDecoderXt(XCONNECTION, DEVICE_NO);
            if (status == OK)
            {
                status = HDIEnableVideoPlaneXt(DEVICE_NO, VIDEO_PLANE_ENABLED);
                if (status == OK)
                {
                    status = HDIStartVideoXt(DEVICE_NO);
                    if (status == OK)
                    {
                        status = HDIStartAudioXt(DEVICE_NO);
                        if (status == OK)
                        {
                            sleep(10);
                            status = HDIStopVideoXt(DEVICE_NO, FZ_BLACK);
                            if (status == OK)
                            {
                                status = HDIStopAudioXt(DEVICE_NO);
                                if(status == OK)
                                {
                                    /* PASS case */
                                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AV_TestCase_1","HDISetConsumerPidsXt , DEVICE_NO=[%u], no_components=[%u], es_pids[0].es_pid=[%u], es_pids[0].type=[%u], es_pids[1].es_pid=[%u], es_pids[1].type=[%u], es_pids[2].es_pid=[%u], es_pids[2].type=[%u], status=[%u]\n",
                                    DEVICE_NO, no_components, es_pids[0].es_pid, es_pids[0].type, es_pids[1].es_pid, es_pids[1].type, es_pids[2].es_pid, es_pids[2].type, status));
                                }
                                else
                                {
                                    /* FAIL case */
                                    local_status = NOT_OK;
                                    
                                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AV_TestCase_1","HDISetConsumerPidsXt , DEVICE_NO=[%u], no_components=[%u], es_pids[0].es_pid=[%u], es_pids[0].type=[%u], es_pids[1].es_pid=[%u], es_pids[1].type=[%u], es_pids[2].es_pid=[%u], es_pids[2].type=[%u], status=[%u]\n",
                                    DEVICE_NO, no_components, es_pids[0].es_pid, es_pids[0].type, es_pids[1].es_pid, es_pids[1].type, es_pids[2].es_pid, es_pids[2].type, status));
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    
    if((status == OK) && (local_status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "AV_TestCase_1",
        "TESTCASE PASSED, status=[%d], local_status=[%u]\n", status, local_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "AV_TestCase_1",
        "TESTCASE FAILED, status=[%d], local_status=[%u]\n", status, local_status));
    }
    
    return(status);
}



/*******************************************************************************
*
*  Function Name   : AV_TestCase_2
*
*  Description     : With HD stream type
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives Frontend test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS AV_TestCase_2(ULONG testcase_id)
{
    STATUS                status             = NOT_OK;
    STATUS                local_status     = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AV_TestCase_2",
    "Entry, testcase_id:[%u]\n", testcase_id));

    /* stream type - HD */                 
    SelectStreamPID(HD_H264);

    status = HDIDemuxRouteXt(DEVICE_NO, XCONNECTION, PDT_SATFRONTEND,DEVICE_NO, CDT_DECODER, DEVICE_NO);
    if (status == OK)
    {
        status = HDISetConsumerPidsXt(DEVICE_NO, no_components, es_pids);

        if (status == OK)
        {
            status = HDIEnableDecoderXt(XCONNECTION, DEVICE_NO);
            if (status == OK)
            {
                status = HDIEnableVideoPlaneXt(DEVICE_NO, VIDEO_PLANE_ENABLED);
                if (status == OK)
                {
                    status = HDIStartVideoXt(DEVICE_NO);
                    if (status == OK)
                    {
                        status = HDIStartAudioXt(DEVICE_NO);
                        if (status == OK)
                        {
                            sleep(10);
                            status = HDIStopVideoXt(DEVICE_NO, FZ_BLACK);
                            if (status == OK)
                            {
                                status = HDIStopAudioXt(DEVICE_NO);
                                if(status == OK)
                                {
                                    /* PASS case */
                                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AV_TestCase_2","HDISetConsumerPidsXt , DEVICE_NO=[%u], no_components=[%u], es_pids[0].es_pid=[%u], es_pids[0].type=[%u], es_pids[1].es_pid=[%u], es_pids[1].type=[%u], es_pids[2].es_pid=[%u], es_pids[2].type=[%u], status=[%u]\n",
                                    DEVICE_NO, no_components, es_pids[0].es_pid, es_pids[0].type, es_pids[1].es_pid, es_pids[1].type, es_pids[2].es_pid, es_pids[2].type, status));
                                }
                                else
                                {
                                    /* FAIL case */
                                    local_status = NOT_OK;
                                    
                                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AV_TestCase_2","HDISetConsumerPidsXt , DEVICE_NO=[%u], no_components=[%u], es_pids[0].es_pid=[%u], es_pids[0].type=[%u], es_pids[1].es_pid=[%u], es_pids[1].type=[%u], es_pids[2].es_pid=[%u], es_pids[2].type=[%u], status=[%u]\n",
                                    DEVICE_NO, no_components, es_pids[0].es_pid, es_pids[0].type, es_pids[1].es_pid, es_pids[1].type, es_pids[2].es_pid, es_pids[2].type, status));
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    
    if((status == OK) && (local_status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "AV_TestCase_2",
        "TESTCASE PASSED, status=[%d], local_status=[%u]\n", status, local_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "AV_TestCase_2",
        "TESTCASE FAILED, status=[%d], local_status=[%u]\n", status, local_status));
    }
    
    return(status);
}

/*******************************************************************************
*
*  Function Name   : AV_TestCase_3
*
*  Description     : With invalid stream type
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives Frontend test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS AV_TestCase_3(ULONG testcase_id)
{
    STATUS                 status           = NOT_OK;
    STATUS                 local_status     = OK;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AV_TestCase_3",
    "Entry, testcase_id:[%u]\n", testcase_id));
    
    
    /* stream type - invalid */                     
    SelectStreamPID(UNKNOWN);

    status = HDIDemuxRouteXt(DEVICE_NO, XCONNECTION, PDT_SATFRONTEND,DEVICE_NO, CDT_DECODER, DEVICE_NO);
    if (status == OK)
    {
        status = HDISetConsumerPidsXt(DEVICE_NO, no_components, es_pids);

        if(status == PARAMETER_ERROR)
        {
            /* PASS case */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AV_TestCase_3","HDISetConsumerPidsXt , DEVICE_NO=[%u], no_components=[%u], es_pids[0].es_pid=[%u], es_pids[0].type=[%u], es_pids[1].es_pid=[%u], es_pids[1].type=[%u], es_pids[2].es_pid=[%u], es_pids[2].type=[%u], status=[%u]\n",
            DEVICE_NO, no_components, es_pids[0].es_pid, es_pids[0].type, es_pids[1].es_pid, es_pids[1].type, es_pids[2].es_pid, es_pids[2].type, status));

            status = OK;
        }
        else
        {
            /* FAIL case */
            local_status = NOT_OK;

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AV_TestCase_3","HDISetConsumerPidsXt , DEVICE_NO=[%u], no_components=[%u], es_pids[0].es_pid=[%u], es_pids[0].type=[%u], es_pids[1].es_pid=[%u], es_pids[1].type=[%u], es_pids[2].es_pid=[%u], es_pids[2].type=[%u], status=[%u]\n",
            DEVICE_NO, no_components, es_pids[0].es_pid, es_pids[0].type, es_pids[1].es_pid, es_pids[1].type, es_pids[2].es_pid, es_pids[2].type, status));
        }
        
    }
    
    if((status == OK) && (local_status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "AV_TestCase_3",
        "TESTCASE PASSED, status=[%d], local_status=[%u]\n", status, local_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "AV_TestCase_3",
        "TESTCASE FAILED, status=[%d], local_status=[%u]\n", status, local_status));
    }

    return(status);
}

STATUS AV_TestCase_4(ULONG testcase_id)
{
    int device_no     = 0;
    int num_pids    = 3;
    int loopcount    = 0;
    int scale = 100;
    ESDESC     es_pid[3];
    STATUS    ErrCode = NOT_OK;
    
    es_pid[0].type        = ESD_VIDEO;
    es_pid[0].es_pid     = 81;

    es_pid[1].type        = ESD_AUDIO;
    es_pid[1].es_pid     = 82;
    
    es_pid[2].type        = ESD_PCR;
    es_pid[2].es_pid     = 81;

    ErrCode = HDIDemuxRouteXt( 0, 1, 1, 0, 1, 0);
    
    if(ErrCode)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AV_TestCase_4","HDIDemuxRouteXt Fail %d\n", ErrCode ));

        return NOT_OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AV_TestCase_4","HDIDemuxRouteXt Suces %d\n", ErrCode ));
    }
    
    ErrCode = HDISetConsumerPidsXt(device_no, num_pids, &es_pid);
    
    if(ErrCode)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AV_TestCase_4","HDISetConsumerPidsXt Fail %d \n", ErrCode ));
    
        return NOT_OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AV_TestCase_4","HDISetConsumerPidsXt Suces %d \n", ErrCode ));
    }
    
    ErrCode = HDIEnableDecoderXt( 1, 0);
    
    if ( OK != ErrCode )
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AV_TestCase_4","HDIEnableDecoderXt Fail %d \n", ErrCode ));
    
        return NOT_OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AV_TestCase_4","HDIEnableDecoderXt Suces %d \n", ErrCode ));
    }

    ErrCode = HDIEnableVideoPlaneXt( device_no, 1 );

    if(ErrCode)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AV_TestCase_4","HDIEnableVideoPlaneXt Fail %d \n", ErrCode ));
    
        return NOT_OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AV_TestCase_4","HDIEnableVideoPlaneXt Suces %d \n", ErrCode ));
    }

    ErrCode = HDISetHDInputVideoWindowXt(device_no,HDMI,0,0,640,360);

    if(ErrCode)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AV_TestCase_4","HDISetHDInputVideoWindowXt Fail %d \n", ErrCode ));
    
        return NOT_OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AV_TestCase_4","HDISetHDInputVideoWindowXt Suces %d \n", ErrCode ));
    }

    ErrCode = HDISetHDOutputVideoWindowXt(device_no,HDMI,0,0,1280,720);

    if(ErrCode)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AV_TestCase_4","HDISetHDOutputVideoWindowXt Fail %d \n", ErrCode ));

        return NOT_OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AV_TestCase_4","HDISetHDOutputVideoWindowXt Suces %d \n", ErrCode ));
    }

    ErrCode = HDIEnableHDIOVideoWindowsXt(device_no,HDMI,1,1);

    if ( OK != ErrCode )
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AV_TestCase_4","HDIEnableHDIOVideoWindowsXt Fail %d \n", ErrCode ));
    
        return NOT_OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AV_TestCase_4","HDIEnableHDIOVideoWindowsXt Suces %d \n", ErrCode ));
    }

    ErrCode = HDIStartVideoXt(device_no);
    
    if(ErrCode)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AV_TestCase_4","HDIStartVideoXt Fail %d \n", ErrCode ));
    
        return NOT_OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AV_TestCase_4","HDIStartVideoXt Suces %d \n", ErrCode ));
    }
    
    ErrCode = HDIStartAudioXt(device_no);
    
    if(ErrCode)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AV_TestCase_4","HDIStartAudioXt Fail %d \n", ErrCode ));
    
        return NOT_OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AV_TestCase_4","HDIStartAudioXt Suces %d \n", ErrCode ));
    }

    Test_Set_Resolution( );

    ErrCode = HDIStopVideoXt(device_no, FZ_BLACK);

    if(ErrCode)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AV_TestCase_4","HDIStopVideoXt Fail %d \n", ErrCode ));
    
        return NOT_OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AV_TestCase_4","HDIStopVideoXt Suces %d \n", ErrCode ));
    }

    ErrCode = HDIStopAudioXt(device_no);

    if(ErrCode)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AV_TestCase_4","HDIStopAudioXt Fail %d \n", ErrCode ));
    
        return NOT_OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AV_TestCase_4","HDIStopAudioXt Suces %d \n", ErrCode ));
    }

    return OK;
}

/*******************************************************************************
*
*  Function Name   : AV_TestCase_5
*
*  Description     : With invalid stream type
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives Frontend test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS AV_TestCase_5(ULONG testcase_id)
{
    STATUS  status          = NOT_OK;
    STATUS  local_status    = OK;
    ESDESC  es_pid[3]       = {0};
    STATUS  ErrCode         = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AV_TestCase_5", "Entry, testcase_id:[%u]\n", testcase_id));

    es_pid[0].type      = ESD_VIDEO_HEVC;
    es_pid[0].es_pid    = 2369;

    es_pid[1].type      = ESD_AUDIO_MPEG2_AAC;
    es_pid[1].es_pid    = 2370;

    es_pid[2].type      = ESD_PCR;
    es_pid[2].es_pid    = 2369;

    status = HDIStopVideoXt(DEVICE_NO, FZ_BLACK);
    status = HDIStopAudioXt(DEVICE_NO);

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AV_TestCase_5",
    "Entry, testcase_id:[%u]\n", testcase_id));

    status = HDIDemuxRouteXt(DEVICE_NO, XCONNECTION, PDT_SATFRONTEND,DEVICE_NO, CDT_DECODER, DEVICE_NO);
    if (status == OK)
    {
        status = HDISetConsumerPidsXt(DEVICE_NO, 3, es_pid);

        if (status == OK)
        {
            status = HDIEnableDecoderXt(XCONNECTION, DEVICE_NO);
            if (status == OK)
            {
                status = HDIEnableVideoPlaneXt(DEVICE_NO, VIDEO_PLANE_ENABLED);
                if (status == OK)
                {
                    status = HDIStartVideoXt(DEVICE_NO);
                    if (status == OK)
                    {
                        status = HDIStartAudioXt(DEVICE_NO);
                        if (status == OK)
                        {
                            sleep(30);
                            status = HDIStopVideoXt(DEVICE_NO, FZ_BLACK);
                            if (status == OK)
                            {
                                status = HDIStopAudioXt(DEVICE_NO);
                                if(status == OK)
                                {
                                    /* PASS case */
                                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AV_TestCase_5","HDISetConsumerPidsXt , DEVICE_NO=[%u], no_components=[%u], es_pids[0].es_pid=[%u], es_pids[0].type=[%u], es_pids[1].es_pid=[%u], es_pids[1].type=[%u], es_pids[2].es_pid=[%u], es_pids[2].type=[%u], status=[%u]\n",
                                    DEVICE_NO, no_components, es_pids[0].es_pid, es_pids[0].type, es_pids[1].es_pid, es_pids[1].type, es_pids[2].es_pid, es_pids[2].type, status));
                                }
                                else
                                {
                                    /* FAIL case */
                                    local_status = NOT_OK;

                                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AV_TestCase_5","HDISetConsumerPidsXt , DEVICE_NO=[%u], no_components=[%u], es_pids[0].es_pid=[%u], es_pids[0].type=[%u], es_pids[1].es_pid=[%u], es_pids[1].type=[%u], es_pids[2].es_pid=[%u], es_pids[2].type=[%u], status=[%u]\n",
                                    DEVICE_NO, no_components, es_pids[0].es_pid, es_pids[0].type, es_pids[1].es_pid, es_pids[1].type, es_pids[2].es_pid, es_pids[2].type, status));
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    if((status == OK) && (local_status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "AV_TestCase_5",
        "TESTCASE PASSED, status=[%d], local_status=[%u]\n", status, local_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "AV_TestCase_5",
        "TESTCASE FAILED, status=[%d], local_status=[%u]\n", status, local_status));
    }
    return(status);
}

/*******************************************************************************
*
*  Function Name   : AV_TestCase_6
*
*  Description     : With invalid stream type
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives Frontend test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS AV_TestCase_6(ULONG testcase_id)
{
    STATUS  status          = NOT_OK;
    STATUS  local_status    = OK;
    ESDESC  es_pid[3]       = {0};
    STATUS  ErrCode         = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AV_TestCase_6", "Entry, testcase_id:[%u]\n", testcase_id));

    es_pid[0].type      = ESD_VIDEO_MPEG4;
    es_pid[0].es_pid    = 1351;

    es_pid[1].type      = ESD_AUDIO_AC3;
    es_pid[1].es_pid    = 1353;

    es_pid[2].type      = ESD_PCR;
    es_pid[2].es_pid    = 1351;

    HDIStopVideoXt(DEVICE_NO, FZ_BLACK);
    HDIStopAudioXt(DEVICE_NO);

    status = HDISetDigitalAudioSourceXt(DEVICE_NO, HDMI_OUTPUT, DECODED_PCM);
    status |= HDISetDigitalAudioSourceXt(DEVICE_NO, IEC958_OUTPUT, DECODED_PCM);

    if(status == OK)
    {
        status = HDIDemuxRouteXt(DEVICE_NO, XCONNECTION, PDT_SATFRONTEND,DEVICE_NO, CDT_DECODER, DEVICE_NO);
        if(status == OK)
        {
            status = HDISetConsumerPidsXt(DEVICE_NO, 3, es_pid);

            if (status == OK)
            {
                status = HDIEnableDecoderXt(XCONNECTION, DEVICE_NO);
                if (status == OK)
                {
                    status = HDIEnableVideoPlaneXt(DEVICE_NO, VIDEO_PLANE_ENABLED);
                    if (status == OK)
                    {
                        status = HDIStartVideoXt(DEVICE_NO);
                        if (status == OK)
                        {
                            status = HDIStartAudioXt(DEVICE_NO);
                            if (status == OK)
                            {
                                sleep(45);
                                status = HDIStopVideoXt(DEVICE_NO, FZ_BLACK);
                                if (status == OK)
                                {
                                    status = HDIStopAudioXt(DEVICE_NO);
                                    if(status == OK)
                                    {
                                        /* PASS case */
                                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AV_TestCase_6","HDISetConsumerPidsXt , DEVICE_NO=[%u], no_components=[%u], es_pids[0].es_pid=[%u], es_pids[0].type=[%u], es_pids[1].es_pid=[%u], es_pids[1].type=[%u], es_pids[2].es_pid=[%u], es_pids[2].type=[%u], status=[%u]\n",
                                        DEVICE_NO, no_components, es_pids[0].es_pid, es_pids[0].type, es_pids[1].es_pid, es_pids[1].type, es_pids[2].es_pid, es_pids[2].type, status));
                                    }
                                    else
                                    {
                                        /* FAIL case */
                                        local_status = NOT_OK;

                                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AV_TestCase_6","HDISetConsumerPidsXt , DEVICE_NO=[%u], no_components=[%u], es_pids[0].es_pid=[%u], es_pids[0].type=[%u], es_pids[1].es_pid=[%u], es_pids[1].type=[%u], es_pids[2].es_pid=[%u], es_pids[2].type=[%u], status=[%u]\n",
                                        DEVICE_NO, no_components, es_pids[0].es_pid, es_pids[0].type, es_pids[1].es_pid, es_pids[1].type, es_pids[2].es_pid, es_pids[2].type, status));
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    if((status == OK) && (local_status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "AV_TestCase_6",
        "TESTCASE PASSED, status=[%d], local_status=[%u]\n", status, local_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "AV_TestCase_6",
        "TESTCASE FAILED, status=[%d], local_status=[%u]\n", status, local_status));
    }
    return(status);
}

/*******************************************************************************
*
*  Function Name   : AV_TestCase_7
*
*  Description     : With invalid stream type
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives Frontend test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS AV_TestCase_7(ULONG testcase_id)
{
    STATUS  status          = NOT_OK;
    STATUS  local_status    = OK;
    ESDESC  es_pid[3]       = {0};
    STATUS  ErrCode         = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AV_TestCase_7", "Entry, testcase_id:[%u]\n", testcase_id));

    es_pid[0].type      = ESD_VIDEO_MPEG4;
    es_pid[0].es_pid    = 1351;

    es_pid[1].type      = ESD_AUDIO_AC3;
    es_pid[1].es_pid    = 1353;

    es_pid[2].type      = ESD_PCR;
    es_pid[2].es_pid    = 1351;

    HDIStopVideoXt(DEVICE_NO, FZ_BLACK);
    HDIStopAudioXt(DEVICE_NO);

    status = HDISetDigitalAudioSourceXt(DEVICE_NO, HDMI_OUTPUT, UNDECODED_AC3);
    status |= HDISetDigitalAudioSourceXt(DEVICE_NO, IEC958_OUTPUT, UNDECODED_AC3);

    if(status == OK)
    {
        status = HDIDemuxRouteXt(DEVICE_NO, XCONNECTION, PDT_SATFRONTEND,DEVICE_NO, CDT_DECODER, DEVICE_NO);
        if(status == OK)
        {
            status = HDISetConsumerPidsXt(DEVICE_NO, 3, es_pid);

            if (status == OK)
            {
                status = HDIEnableDecoderXt(XCONNECTION, DEVICE_NO);
                if (status == OK)
                {
                    status = HDIEnableVideoPlaneXt(DEVICE_NO, VIDEO_PLANE_ENABLED);
                    if (status == OK)
                    {
                        status = HDIStartVideoXt(DEVICE_NO);
                        if (status == OK)
                        {
                            status = HDIStartAudioXt(DEVICE_NO);
                            if (status == OK)
                            {
                                sleep(45);
                                status = HDIStopVideoXt(DEVICE_NO, FZ_BLACK);
                                if (status == OK)
                                {
                                    status = HDIStopAudioXt(DEVICE_NO);
                                    if(status == OK)
                                    {
                                        /* PASS case */
                                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AV_TestCase_7","HDISetConsumerPidsXt , DEVICE_NO=[%u], no_components=[%u], es_pids[0].es_pid=[%u], es_pids[0].type=[%u], es_pids[1].es_pid=[%u], es_pids[1].type=[%u], es_pids[2].es_pid=[%u], es_pids[2].type=[%u], status=[%u]\n",
                                        DEVICE_NO, no_components, es_pids[0].es_pid, es_pids[0].type, es_pids[1].es_pid, es_pids[1].type, es_pids[2].es_pid, es_pids[2].type, status));
                                    }
                                    else
                                    {
                                        /* FAIL case */
                                        local_status = NOT_OK;

                                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AV_TestCase_7","HDISetConsumerPidsXt , DEVICE_NO=[%u], no_components=[%u], es_pids[0].es_pid=[%u], es_pids[0].type=[%u], es_pids[1].es_pid=[%u], es_pids[1].type=[%u], es_pids[2].es_pid=[%u], es_pids[2].type=[%u], status=[%u]\n",
                                        DEVICE_NO, no_components, es_pids[0].es_pid, es_pids[0].type, es_pids[1].es_pid, es_pids[1].type, es_pids[2].es_pid, es_pids[2].type, status));
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    if((status == OK) && (local_status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "AV_TestCase_7",
        "TESTCASE PASSED, status=[%d], local_status=[%u]\n", status, local_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "AV_TestCase_7",
        "TESTCASE FAILED, status=[%d], local_status=[%u]\n", status, local_status));
    }
    return(status);
}



