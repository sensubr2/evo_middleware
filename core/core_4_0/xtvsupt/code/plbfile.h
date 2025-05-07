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
*  File Name           :  plbfile.h
*  Author              :  Anxo Cerqueiro
*  Originated          :  07/10/03 13:35:55
*
*  Description         :  header file with prototypes to deal with playback
*                         issues and call the drivers.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   PARSONSN  $$Date:   Feb 05 2004 10:38:16  $
*
******************************************************************************/

#ifndef PLBFILE_HEADER
#define PLBFILE_HEADER

void InitPlaybackStructures(void);

STATUS PlbGetPlaybackFile(XCONNECTION xconnection, UBYTE * file_name, BOOLEAN drm_protected);
STATUS PlbSetRequestedFileSpeed(XCONNECTION xconnection, LONG speed);
STATUS PlbGetFileSpeed(XCONNECTION xconnection, LONG *speed);
void PlbIsFileSpeedSupported(XLONG *speed, XBOOL *is_supported);
STATUS PLBFileSetPosition(XCONNECTION xconn, ULONG position_milli,XPOSITION_OFFSET offset);
 
STATUS ActionConfigPlayback(void *payload);
STATUS ActionStartPlayback(void *payload);
STATUS ActionStopPlayback(void *payload);
STATUS ActionEndPlayback(void *payload);
STATUS ActionSetPlayPosition(void *payload);
STATUS ActionGetPlayPosition(void *payload);
STATUS ActionGetPlayPositionEx(void *payload);
STATUS ActionSetPlaySpeed(void *payload);
STATUS ActionBeginningOfFile(void *payload);
STATUS ActionEndOfFile(void *payload);
STATUS ActionPlayCaStatus(void *payload);
STATUS ActionPlayVideoStatus(void *payload);
STATUS ActionPlayAudioStatus(void *payload);
STATUS ActionSimulatePlaySpeed(void *payload);
extern STATUS NwPlbGetFileSpeed(XCONNECTION xconnection, LONG *speed_num);
STATUS ActionNwReadTimeout(void *payload);


#endif /* PLBFILE_HEADER */
