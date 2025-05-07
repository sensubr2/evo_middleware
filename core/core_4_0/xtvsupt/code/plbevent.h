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
*  File Name           :  plbevent.c
*  Author              :  Anxo Cerqueiro
*  Originated          :  07/10/03 13:35:55
*
*  Description         :  Internal XTV events to playback task.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   pramodm  $$Date:   Jun 08 2005 18:30:02  $
*
******************************************************************************/

#ifndef PLBEVENT_HEADER
#define PLBEVENT_HEADER

#define PLB_EV_OFFSET						0x90000000UL

#define PLB_EV_NONE							(PLB_EV_OFFSET + 0x01)

#define PLB_EV_SYNC_RETURN					(PLB_EV_OFFSET + 0x02)
typedef struct
{
    STATUS status;
    XULONG position;
} PLB_PL_SYNC_RETURN;

#define PLB_EV_CONFIG_PLAYBACK				(PLB_EV_OFFSET + 0x03)
typedef struct
{
    XCONNECTION xconnection;
} PLB_PL_CONFIG_PLAYBACK;


#define PLB_EV_START_PLAYBACK				(PLB_EV_OFFSET + 0x04)
typedef struct
{
	XCONNECTION xconnection;
} PLB_PL_START_PLAYBACK;


#define PLB_EV_STOP_PLAYBACK				(PLB_EV_OFFSET + 0x05)
typedef struct
{
	XCONNECTION xconnection;
} PLB_PL_STOP_PLAYBACK;


#define PLB_EV_END_PLAYBACK					(PLB_EV_OFFSET + 0x06)
typedef struct
{
	XCONNECTION xconnection;
} PLB_PL_END_PLAYBACK;


#define PLB_EV_SET_PLAY_POSITION			(PLB_EV_OFFSET + 0x07)
typedef struct
{
	XCONNECTION xconnection;
    XPOSITION_OFFSET from_where;
	XLONG position_milli;
	XULONG request_tag;
} PLB_PL_SET_PLAY_POSITION;


#define PLB_EV_GET_PLAY_POSITION			(PLB_EV_OFFSET + 0x08)
typedef struct
{
	XCONNECTION xconnection;
	XULONG request_tag;
    XULONG position;
} PLB_PL_GET_PLAY_POSITION;


#define PLB_EV_SET_PLAY_SPEED				(PLB_EV_OFFSET + 0x09)
typedef struct
{
	XCONNECTION xconnection;
	XULONG request_tag;
} PLB_PL_SET_PLAY_SPEED;


#define PLB_EV_BEGINNING_OF_FILE			(PLB_EV_OFFSET + 0x0A)
typedef struct
{
	XCONNECTION xconnection;
} PLB_PL_BEGINNING_OF_FILE;


#define PLB_EV_END_OF_FILE					(PLB_EV_OFFSET + 0x0B)
typedef struct
{
	XCONNECTION xconnection;
} PLB_PL_END_OF_FILE;


#define PLB_EV_CA_SERVICE_STATUS			(PLB_EV_OFFSET + 0x0C)
typedef struct
{
	XCONNECTION xconnection;
	PLAYBACK_CA_SERVICE_STATUS service_ca_status;
} PLB_PL_CA_SERVICE_STATUS;


#define PLB_EV_VIDEO_STATUS					(PLB_EV_OFFSET + 0x0D)
typedef struct
{
	XCONNECTION xconnection;
	PLAYBACK_ES_STATUS video_status;
} PLB_PL_VIDEO_STATUS;


#define PLB_EV_AUDIO_STATUS					(PLB_EV_OFFSET + 0x0E)
typedef struct
{
	XCONNECTION xconnection;
	PLAYBACK_ES_STATUS audio_status;
} PLB_PL_AUDIO_STATUS;


#define PLB_EV_SIMULATE_PLAY_SPEED			(PLB_EV_OFFSET + 0x0F)
typedef struct
{
	TAG ca_service_handle;
} PLB_PL_SIMULATE_PLAY_SPEED;


#define PLB_EV_NW_READ_TIMEOUT				(PLB_EV_OFFSET + 0x10)
typedef struct
{
	XCONNECTION xconnection;
} PLB_PL_NW_READ_TIMEOUT;


#define PLB_EV_GET_PLAY_POSITION_EX     (PLB_EV_OFFSET + 0x11)
typedef struct
{
    XCONNECTION xconnection;
    XPOSITION_OFFSET from_where;
    XULONG request_tag;
    XLONG position;
} PLB_PL_GET_PLAY_POSITION_EX;

#endif /* PLBEVENT_HEADER */



