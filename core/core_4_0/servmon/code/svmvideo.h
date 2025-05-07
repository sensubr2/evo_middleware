/*****************************************************************************
*  Copyright (c) 1995  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : CORE 1.5
*  Task/Module Name    : SERVICE MONITOR
*  File Name           : svmvideo.h
*  Author              : John Wood
*  Originated          : 19/11/96 16:49:58
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.9  $$Author:   muralis  $$Date:   Oct 01 2004 16:44:48  $
*
******************************************************************************/

#ifndef SVMVIDEO_HEADER
#define SVMVIDEO_HEADER

void InitSVMVideoModule(void);
MODULE *GetSVMVideoModule (UBYTE module_indx);
STATUS ActionStartVideoDecoding(void *payload);
STATUS ActionStopVideoDecoding(void *payload);
STATUS ActionStopAudioVideoInternal(void *payload);
void VideoRunning(BOOLEAN video_running, MODULE *video_module);
STATUS SetFreezeFrameMode(VIDEO_STOP_MODES stop_mode);
void SetVideoStopMode(VIDEO_STOP_MODES video_stop_mode, XCONNECTION xconn);
STATUS SetXconnVideoStopMode(VIDEO_STOP_MODES video_stop_mode, CORE_CONNECTION *pcc);
void InitialiseVideoStopMode(XC_DECODER_CONSUMER *pcons);
/*******************************************************************************
 *
 *  Function Name : GetPreferedVideoPid
 *  Description   : extracts  pid of the video stream if any
 *
 *  Parameters    : In: ptr to section, out ptr to es_pid & component_tag,
 *  Changes       :
 *  Returns       : prefered video pid.
 *
 ******************************************************************************/

void GetPreferedVideoPid(UBYTE *section, USHORT *es_pid,UBYTE *component_tag);

#endif /* SVMVIDEO_HEADER */













