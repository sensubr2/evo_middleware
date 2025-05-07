#include "ams.h"
#include "ams_tivo_api.h"
#include "config.h"
#include "configEP.h"
/*
#include "eventProcessor.h"
#include "outBuffer.h"
#include "amsEvents.h"
#include "scheduler.h"
#include "liveCompactor.h"
#include "iAppCompactor.h"
#include "signalCompactor.h"
#include "ssfMngr.h"
#include "headersCompactor.h"
#include "ssfMngrEP.h"
#include "playCompactor.h"
#include "dvrCompactor.h"
*/
#include "amsQueue.h"
#include "configParams.h"
#include "amsDebug.h"
#include "utils.h"
#include <Windows.h>

AMS_DEBUG_DEFINE_FILE_INFO("ams.cpp");
AMS_DEBUG_DECLARE;
/***********************************************************
*AMS for PVR
***********************************************************/
static EventIdMap eventMap_[] = {
	{PROGRAM_OPEN,EP_LIVE},
	{PROGRAM_OFF,EP_LIVE},
	{STREAM_OPEN,EP_LIVE},
	{STREAM_CLOSE,EP_LIVE},
	{SURFING,EP_LIVE},
	{LIVE_TIMERTICK,EP_LIVE},
	{STANDBY_IN,EP_LIVE},
	{STANDBY_OUT,EP_LIVE},
	{LIVE_OFF,EP_LIVE},
	{PLAY_OPEN,EP_PLAY},
	{PLAY_START,EP_PLAY},
	{PLAY_EOF,EP_PLAY},
	{OFFSET,EP_PLAY},
	{SPEED,EP_PLAY},
	{PLAY_OFF,EP_PLAY},
	{PLAY_TIMERTICK,EP_PLAY},
	{RECORD, EP_DVR},
	{RB_RECORDING_START, EP_DVR},
	{RECORDING_STOP,EP_DVR},
	{RECORDING_START,EP_DVR},
	{CUT_AND_SAVE,EP_DVR},
	{DELETE_PROG,EP_DVR},
	{APP_START,EP_APP},
	{APP_END,EP_APP},
	{APP_DATA,EP_APP},
	{SIGNAL_LOSS,EP_SIGNAL},
	{SIGNAL_LOCK,EP_SIGNAL},
	{SIGNAL_TIMERTICK,EP_SIGNAL},
	{APG_BOOTSCAN, EP_SIGNAL},
	{APG_BOOTEND, EP_SIGNAL},
	{CALLBACK_TIMER,EP_SSFMNGR},
	{FS_UPDATE,EP_SSFMNGR},
	{INIT_SYSTEM,EP_SSFMNGR},
	{RESTART_TIMER,EP_SSFMNGR},
	{IMMEDIATE_CALLBACK, EP_SSFMNGR},
	{INIT_CONFIGURATION,EP_CONFIG},
	{NP_PARAM,EP_CONFIG},
	{LAST_EVENT,EP_LAST}
};

static EventProcessor *EpList_[EP_LAST];
/***********************************************************
*
***********************************************************/
void PrintAmsEvent(const char *payload)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PrintAmsEvent");

	AmsEvent ev = (AmsEvent)payload[0];
	switch( ev )
	{
	case INIT_SYSTEM: /* 1 byte */
	case INIT_CONFIGURATION:
	case PROGRAM_OFF:
	case LIVE_OFF:
	case PLAY_OFF:
		AMS_DEBUG_TRACE(("AMS event %s, len = 0\n",
						getAmsEventName(ev)));
		break;
	case PROGRAM_OPEN: /* 5 bytes */
	case SIGNAL_LOCK:
		AMS_DEBUG_TRACE(("AMS event %s, len = 4, %02X-%02X-%02X-%02X\n",
						getAmsEventName(ev),
						payload[ 1 ],
						payload[ 2 ],
						payload[ 3 ],
						payload[ 4 ]));
		break;
	case STREAM_OPEN: /* 4 bytes */
		AMS_DEBUG_TRACE(("AMS event %s, len = 3, %02X-%02X-%02X\n",
						getAmsEventName(ev),
						payload[ 1 ],
						payload[ 2 ],
						payload[ 3 ]));
		break;
	case STREAM_CLOSE: /* 2 bytes */
	case STANDBY_IN:
	case STANDBY_OUT:
		AMS_DEBUG_TRACE(("AMS event %s, len = 1, %02X\n",
						getAmsEventName(ev),
						payload[ 1 ]));
		break;
	case APP_START: /* 9 bytes */
	case APP_END:
	case DELETE_PROG:
		AMS_DEBUG_TRACE(("AMS event %s, len = 8, %02X-%02X-%02X-%02X-%02X-%02X-%02X-%02X\n",
						getAmsEventName(ev),
						payload[ 1 ],
						payload[ 2 ],
						payload[ 3 ],
						payload[ 4 ],
						payload[ 5 ],
						payload[ 6 ],
						payload[ 7 ],
						payload[ 8 ]));
		break;
	case APP_DATA: /* 25 bytes */
		AMS_DEBUG_TRACE(("AMS event %s, len = 24, %02X-%02X-%02X-%02X-%02X-%02X-%02X-%02X-%02X-%02X-%02X-%02X-%02X-%02X-%02X-%02X-%02X-%02X-%02X-%02X-%02X-%02X-%02X-%02X\n",
						getAmsEventName(ev),
						payload[ 1 ],
						payload[ 2 ],
						payload[ 3 ],
						payload[ 4 ],
						payload[ 5 ],
						payload[ 6 ],
						payload[ 7 ],
						payload[ 8 ],
						payload[ 9 ],
						payload[ 10 ],
						payload[ 11 ],
						payload[ 12 ],
						payload[ 13 ],
						payload[ 14 ],
						payload[ 15 ],
						payload[ 16 ],
						payload[ 17 ],
						payload[ 18 ],
						payload[ 19 ],
						payload[ 20 ],
						payload[ 21 ],
						payload[ 22 ],
						payload[ 23 ],
						payload[ 24 ]));
		break;
	case PLAY_START: /* 14 bytes */
	case OFFSET:
	case SPEED:
	case RECORD:
		AMS_DEBUG_TRACE(("AMS event %s, len = 13, %02X-%02X-%02X-%02X-%02X-%02X-%02X-%02X-%02X-%02X-%02X-%02X-%02X\n",
						getAmsEventName(ev),
						payload[ 1 ],
						payload[ 2 ],
						payload[ 3 ],
						payload[ 4 ],
						payload[ 5 ],
						payload[ 6 ],
						payload[ 7 ],
						payload[ 8 ],
						payload[ 9 ],
						payload[ 10 ],
						payload[ 11 ],
						payload[ 12 ],
						payload[ 13 ]));
		break;
	case PLAY_EOF: /* 10 bytes */
	case SIGNAL_LOSS:
		AMS_DEBUG_TRACE(("AMS event %s, len = 9, %02X-%02X-%02X-%02X-%02X-%02X-%02X-%02X-%02X\n",
						getAmsEventName(ev),
						payload[ 1 ],
						payload[ 2 ],
						payload[ 3 ],
						payload[ 4 ],
						payload[ 5 ],
						payload[ 6 ],
						payload[ 7 ],
						payload[ 8 ],
						payload[ 9 ]));
		break;
	default:
		AMS_DEBUG_TRACE(("AMS event %s, Ma ze?\n",
						getAmsEventName(ev)));
		break;
	}
}

/***********************************************************
*
***********************************************************/
void ProcessEvent(const char *payload)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("ProcessEvent");

	AmsEvent ev = (AmsEvent)payload[0];
//	AMS_DEBUG_TRACE(("event %s\n", getAmsEventName(ev)));
	for(int i=0; i< LAST_EVENT ; i++)
	{
		if(eventMap_[i].eventId_ == LAST_EVENT)
		{
			if( ( ev > NO_AMS_EVENT ) && ( ev < LAST_EVENT ) )
			{
				AMS_DEBUG_WARN(("Event %s not in the EventMap!!!\n", getAmsEventName(ev)));
			}
			return;
		}
		if(ev == eventMap_[i].eventId_)
		{
//			EpList_[eventMap_[i].ep_]->ProcessEvent(payload);
			PrintAmsEvent(payload);
			Sleep(100);
			return ;
		}
	}
}

/***********************************************************
*
***********************************************************/
void AMSMain(void *)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AMSMain");

	AMS_DEBUG_TRACE(("started.\n"));
/*
	EventProcessor live;
	EventProcessor play;
	EventProcessor signal;
	EventProcessor iApp;
	EventProcessor dvr;
	ConfigEP       configEp;
	SsfMngrEP      ssfEp;

	EpList_[EP_LIVE]    = &live;
	EpList_[EP_PLAY]    = &play;
	EpList_[EP_DVR]     = &dvr;
	EpList_[EP_APP]     = &iApp;
	EpList_[EP_SIGNAL]  = &signal;
	EpList_[EP_CONFIG]  = &configEp;
	EpList_[EP_SSFMNGR] = &ssfEp; 

	LiveCompactor      liveComp   (&live);
	iAppCompactor      iAppComp   (&iApp);
	PlayCompactor      playComp   (&play);
	DVRCompactor       dvrComp    (&dvr);
	SignalCompactor    signalComp (&signal);
*/
/*	DiskMngCompactor   diskMngComp(&ssfEp); */
/*
	HeaderCompactor    headerComp (&ssfEp);
*/
	unsigned char payload[MAX_AMS_DESC_SIZE];

	AMS_DEBUG_TRACE(("start\n"));
	while(1) {
		AmsQueue::GetInstance()->PendPayload( payload );
		ProcessEvent( (const char*)payload );
	}
}

#ifdef AMS_DEBUG
char* getAmsApiEventName( AMS_API_EVENT_TYPE ev )
{
	AMS_DEBUG_DEFINE_FUNC_INFO("getAmsApiEventName");
	
	static char name[64];
	unsigned char i;

	i = ( ev < AMS_API_EVENT_TYPE_LAST ) ? ((unsigned char)ev) : ((unsigned char)AMS_API_EVENT_TYPE_LAST);
	AMS_Sprintf( name, "%s [0x%02X]", _AmsApiEventName[i], ev );

	return name;
}

char* getAmsApiStatusName( AMS_API_STATUS stat )
{
	AMS_DEBUG_DEFINE_FUNC_INFO("getAmsApiStatusName");
	
	static char name[64];
	unsigned char i;

	i = ( stat < AMS_API_STATUS_LAST ) ? ((unsigned char)stat) : ((unsigned char)AMS_API_STATUS_LAST);
	AMS_Sprintf( name, "%s [0x%02X]", _AmsApiStatusName[i], stat );

	return name;
}
#else
char* getAmsApiEventName(AMS_API_EVENT_TYPE)
{
	#define name "?????"
	return name;
}

char* getAmsApiStatusName(AMS_API_STATUS)
{
	#define name "?????"
	return name;
}
#endif /* AMS_DEBUG */

#define NUM_BUF_4_TRANSLATE	4
AMS_API_STATUS TranslateTivo2AMS(AMS_API_EVENT_TYPE		event_type,
								 unsigned char			payload_length,
								 unsigned char			*event_payload)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("TranslateTivo2AMS");
	AMS_API_STATUS stat = AMS_API_STATUS_OK;
	unsigned char buf0[MAX_AMS_DESC_SIZE];
	OutBufferBe b0(buf0);
	unsigned char buf1[MAX_AMS_DESC_SIZE];
	OutBufferBe b1(buf1);
	unsigned char buf2[MAX_AMS_DESC_SIZE];
	OutBufferBe b2(buf2);
	unsigned char buf3[MAX_AMS_DESC_SIZE];
	OutBufferBe b3(buf3);

	unsigned char*	buf[ NUM_BUF_4_TRANSLATE ] = {buf0,buf1,buf2,buf3};
	OutBufferBe*	b[ NUM_BUF_4_TRANSLATE ] = {&b0,&b1,&b2,&b3};

//	AMS_DEBUG_TRACE(("Translate TiVo event_type = %s, payload_length = %d",
//						getAmsApiEventName( event_type ),
//						payload_length));
	switch( event_type )
	{
	/* Live Events */
	case AMS_API_EVENT_TYPE_POWER_UP: /* STB power up */
		stat = ( 0 == payload_length ) ? AMS_API_STATUS_OK : AMS_API_WRONG_PARAM;
		if( AMS_API_STATUS_OK == stat )
		{
			b0 << (char)INIT_CONFIGURATION;
			b1 << (char)INIT_SYSTEM;
		}
		break;
	case AMS_API_EVENT_TYPE_PROGRAM_ON: /* Tune to the channel */
		stat = ( 16 == payload_length ) ? AMS_API_STATUS_OK : AMS_API_WRONG_PARAM;
		if( AMS_API_STATUS_OK == stat )
		{
			b0	<< (char)PROGRAM_OPEN
				<< SetLong( (const char*)event_payload );
			/* audio */
			b1	<< (char)STREAM_OPEN
				<< (char)AMS_API_StreamType_AUDIO
				<< (unsigned short)SetLong( (const char*)event_payload + 8 );
			/* video */
			b2	<< (char)STREAM_OPEN
				<< (char)AMS_API_StreamType_VIDEO
				<< (unsigned short)SetLong( (const char*)event_payload + 4 );
			/* data */
			b3	<< (char)STREAM_OPEN
				<< (char)AMS_API_StreamType_DADA
				<< (unsigned short)SetLong( (const char*)event_payload + 12 );
		}
		break;
	case AMS_API_EVENT_TYPE_PROGRAM_OFF: /* Tune away from the channel */
		stat = ( 0 == payload_length ) ? AMS_API_STATUS_OK : AMS_API_WRONG_PARAM;
		if( AMS_API_STATUS_OK == stat )
		{
			b0	<< (char)PROGRAM_OFF;
		}
		break;
	case AMS_API_EVENT_TYPE_LIVE_OFF: /* Live connection destroyed */
		stat = ( 0 == payload_length ) ? AMS_API_STATUS_OK : AMS_API_WRONG_PARAM;
		if( AMS_API_STATUS_OK == stat )
		{
			b0	<< (char)LIVE_OFF;
		}
		break;
	case AMS_API_EVENT_TYPE_STANDBY_IN: /* Enter standby mode */
		stat = ( 0 == payload_length ) ? AMS_API_STATUS_OK : AMS_API_WRONG_PARAM;
		if( AMS_API_STATUS_OK == stat )
		{
			b0	<< (char)STANDBY_IN
				<< (char)1;
		}
		break;
	case AMS_API_EVENT_TYPE_STANDBY_OUT: /* Exit standby mode */
		stat = ( 0 == payload_length ) ? AMS_API_STATUS_OK : AMS_API_WRONG_PARAM;
		if( AMS_API_STATUS_OK == stat )
		{
			b0	<< (char)STANDBY_OUT
				<< (char)0;
		}
		break;
	/* Audio, Video, and Data Stream Events */
	case AMS_API_EVENT_TYPE_STREAM_ON: /* Open new stream */
		stat = ( 5 == payload_length ) ? AMS_API_STATUS_OK : AMS_API_WRONG_PARAM;
		if( AMS_API_STATUS_OK == stat )
		{
			switch( event_payload[ 0 ] )
			{
			case AMS_API_StreamType_AUDIO:
			case AMS_API_StreamType_DADA:
			case AMS_API_StreamType_VIDEO:
				break;
			default:
				stat = AMS_API_WRONG_PARAM;
				break;
			}
		}
		if( AMS_API_STATUS_OK == stat )
		{
			b0	<< (char)STREAM_OPEN
				<< (char)event_payload[ 0 ]
				<< (unsigned short)SetLong( (const char*)event_payload + 1 );
		}
		break;
	case AMS_API_EVENT_TYPE_STREAM_OFF: /* Close stream */
		stat = ( 1 == payload_length ) ? AMS_API_STATUS_OK : AMS_API_WRONG_PARAM;
		if( AMS_API_STATUS_OK == stat )
		{
			switch( event_payload[ 0 ] )
			{
			case AMS_API_StreamType_AUDIO:
			case AMS_API_StreamType_DADA:
			case AMS_API_StreamType_VIDEO:
				break;
			default:
				stat = AMS_API_WRONG_PARAM;
				break;
			}
		}
		if( AMS_API_STATUS_OK == stat )
		{
			b0	<< (char)STREAM_CLOSE
				<< (char)event_payload[ 0 ];
		}
		break;
	/* Playback Events */
	case AMS_API_EVENT_TYPE_PLAY_ON: /* Start playback */
		stat = ( 13 == payload_length ) ? AMS_API_STATUS_OK : AMS_API_WRONG_PARAM;
		if( AMS_API_STATUS_OK == stat )
		{
			b0	<< (char)PLAY_START
				<< SetLong( (const char*)event_payload )
				<< SetLong( (const char*)event_payload + 8 )
				<< SetLong( (const char*)event_payload + 4 )
				<< event_payload[ 12 ];
			/* speed */
			b1	<< (char)SPEED
				<< SetLong( (const char*)event_payload )
				<< SetLong( (const char*)event_payload + 8 )
				<< SetLong( (const char*)event_payload + 4 )
				<< event_payload[ 12 ];
		}
		break;
	case AMS_API_EVENT_TYPE_OFFSET: /* Change play location */
		stat = ( 13 == payload_length ) ? AMS_API_STATUS_OK : AMS_API_WRONG_PARAM;
		if( AMS_API_STATUS_OK == stat )
		{
			b0	<< (char)OFFSET
				<< SetLong( (const char*)event_payload )
				<< SetLong( (const char*)event_payload + 8 )
				<< SetLong( (const char*)event_payload + 4 )
				<< event_payload[ 12 ];
			/* speed */
			b1	<< (char)SPEED
				<< SetLong( (const char*)event_payload )
				<< SetLong( (const char*)event_payload + 8 )
				<< SetLong( (const char*)event_payload + 4 )
				<< event_payload[ 12 ];
		}
		break;
	case AMS_API_EVENT_TYPE_SPEED: /* Change speed  */
		stat = ( 13 == payload_length ) ? AMS_API_STATUS_OK : AMS_API_WRONG_PARAM;
		if( AMS_API_STATUS_OK == stat )
		{
			b0	<< (char)SPEED
				<< SetLong( (const char*)event_payload )
				<< SetLong( (const char*)event_payload + 8 )
				<< SetLong( (const char*)event_payload + 4 )
				<< event_payload[ 12 ];
		}
		break;
	case AMS_API_EVENT_TYPE_PLAY_EOF: /* End of playback file */
		stat = ( 9 == payload_length ) ? AMS_API_STATUS_OK : AMS_API_WRONG_PARAM;
		if( AMS_API_STATUS_OK == stat )
		{
			b0	<< (char)PLAY_EOF
				<< SetLong( (const char*)event_payload )
				<< SetLong( (const char*)event_payload + 4 )
				<< event_payload[ 8 ];
		}
		break;
	case AMS_API_EVENT_TYPE_PLAY_OFF: /* Play connection destroyed */
		stat = ( 0 == payload_length ) ? AMS_API_STATUS_OK : AMS_API_WRONG_PARAM;
		if( AMS_API_STATUS_OK == stat )
		{
			b0	<< (char)PLAY_OFF;
		}
		break;
	/* DVR Events */
	case AMS_API_EVENT_TYPE_RECORDING: /* Recording action */
		stat = ( ( 14 == payload_length ) || ( 13 == payload_length ) ) ? AMS_API_STATUS_OK : AMS_API_WRONG_PARAM;
		if( AMS_API_STATUS_OK == stat )
		{
			b0	<< (char)RECORD
				<< SetLong( (const char*)event_payload )
				<< SetLong( (const char*)event_payload + 4 )
				<< SetLong( (const char*)event_payload + 8 )
				<< event_payload[ 12 ];
		}
		break;
	case AMS_API_EVENT_TYPE_DELETION: /* Event deleted from the disk */
		stat = ( 8 == payload_length ) ? AMS_API_STATUS_OK : AMS_API_WRONG_PARAM;
		if( AMS_API_STATUS_OK == stat )
		{
			b0	<< (char)DELETE_PROG
				<< SetLong( (const char*)event_payload )
				<< SetLong( (const char*)event_payload + 4 );
		}
		break;
	/* STB Events */
	case AMS_API_EVENT_TYPE_SIGNAL_LOSS: /* Signal loss */
		stat = ( 12 == payload_length ) ? AMS_API_STATUS_OK : AMS_API_WRONG_PARAM;
		if( AMS_API_STATUS_OK == stat )
		{
			b0	<< (char)SIGNAL_LOSS
				<< SetLong( (const char*)event_payload )
				<< SetLong( (const char*)event_payload + 8 )
				<< (unsigned char)SetLong( (const char*)event_payload + 4 );
		}
		break;
	case AMS_API_EVENT_TYPE_SIGNAL_LOCK: /* Signal lock */
		stat = ( 12 == payload_length ) ? AMS_API_STATUS_OK : AMS_API_WRONG_PARAM;
		if( AMS_API_STATUS_OK == stat )
		{
			b0	<< (char)SIGNAL_LOCK
				<< SetLong( (const char*)event_payload );
		}
		break;
	/* Application Events */
	case AMS_API_EVENT_TYPE_APP_START: /* Application launch */
		stat = ( 8 == payload_length ) ? AMS_API_STATUS_OK : AMS_API_WRONG_PARAM;
		if( AMS_API_STATUS_OK == stat )
		{
			b0	<< (char)APP_START
				<< SetLong( (const char*)event_payload )
				<< SetLong( (const char*)event_payload + 4 );
		}
		break;
	case AMS_API_EVENT_TYPE_APP_END: /* Application exit */
		stat = ( 8 == payload_length ) ? AMS_API_STATUS_OK : AMS_API_WRONG_PARAM;
		if( AMS_API_STATUS_OK == stat )
		{
			b0	<< (char)APP_END
				<< SetLong( (const char*)event_payload )
				<< SetLong( (const char*)event_payload + 4 );
		}
		break;
	case AMS_API_EVENT_TYPE_APP_DATA: /* Application send data */
		stat = ( 24 == payload_length ) ? AMS_API_STATUS_OK : AMS_API_WRONG_PARAM;
		if( AMS_API_STATUS_OK == stat )
		{
			b0	<< (char)APP_DATA
				<< SetLong( (const char*)event_payload )
				<< SetLong( (const char*)event_payload + 4 );
			b0.SetIdx( 16 );
			b0	<< (char*)( event_payload + 8 );
		}
		break;
	default:
		AMS_DEBUG_ERROR(("Undefined AMS event type %s", getAmsApiEventName( event_type )));
		stat = AMS_API_WRONG_PARAM;
		break;
	}

	if( AMS_API_STATUS_OK == stat )
	{
		for( int i = 0; i < NUM_BUF_4_TRANSLATE; i++ )
		{
			if( b[ i ]->GetBufLength() > 0 )
			{
				stat = ( 0 == AmsQueue::GetInstance()->PostPayload( buf[ i ] , b[ i ]->GetBufLength() ) )
						? AMS_API_STATUS_OK : AMS_API_QUEUE_FULL;
			}
			if( AMS_API_STATUS_OK != stat )
			{
				break;
			}
		}
	}

	if( AMS_API_STATUS_OK != stat )
	{
		AMS_DEBUG_ERROR(("Failed! event_type = %s, payload_length = %d, stat = %s",
						getAmsApiEventName( event_type ),
						payload_length,
						getAmsApiStatusName( stat )));
	}

	return stat;
}

/***********************************************************
*
***********************************************************/
bool is_ams_initialized = false;
/***********************************************************
*
***********************************************************/
AMS_API_STATUS AMS_API_Init(unsigned char task_priority)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AMS_API_Init");
	AMS_DEBUG_INIT;

	AMS_DEBUG_TRACE(("priority = %d\n", task_priority ));

	if( AMS_API_STATUS_OK == AmsQueue::GetInstance()->CreateTask( AMSMain, task_priority ) )
	{   
		AMS_DEBUG_TRACE(("Success.\n"));
		is_ams_initialized = true;
		return AMS_API_STATUS_OK;
	}

	AMS_DEBUG_ERROR(("Failed.\n"));

	return AMS_API_STATUS_FAILURE;
}

AMS_API_STATUS AMS_API_Event(AMS_API_EVENT_SOURCE	event_source,
							 AMS_API_EVENT_TYPE		event_type,
							 unsigned char			payload_length,
							 unsigned char			*event_payload)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AMS_API_Event");

	if( !is_ams_initialized )
	{
		AMS_DEBUG_ERROR(("AMS_API_NOT_INITIALIZED!"));
		return AMS_API_NOT_INITIALIZED;
	}

	switch( event_source )
	{
	case AMS_API_EVENT_SOURCE_MIDDLEWARE:
		break;
	case AMS_API_EVENT_SOURCE_APPLICATION:
		break;
	case AMS_API_EVENT_SOURCE_VERIFIER:
		break;
	default:
		AMS_DEBUG_ERROR(("Not supported event source (%d)!", event_source));
		return AMS_API_WRONG_PARAM;
	}

	return TranslateTivo2AMS( event_type, payload_length, event_payload );
}