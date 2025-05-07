#ifndef AMS_TIVO_API_H
#define AMS_TIVO_API_H

typedef enum _AMS_API_STATUS
{
	AMS_API_STATUS_OK		= 0, /* Complete successfully */
	AMS_API_STATUS_FAILURE	= 1, /* General failure */
	AMS_API_WRONG_PARAM		= 2, /* Parameter error */
	AMS_API_QUEUE_FULL		= 3, /* The event queue is full and the event will not be logged */
	AMS_API_NOT_INITIALIZED	= 4, /* The AMS Engine has not been initialized */
	AMS_API_STATUS_LAST
} AMS_API_STATUS;

typedef enum _AMS_API_EVENT_SOURCE
{
	AMS_API_EVENT_SOURCE_UNDEF = 0,		/* undefined value */
	AMS_API_EVENT_SOURCE_MIDDLEWARE,	/* Middleware */
	AMS_API_EVENT_SOURCE_APPLICATION,	/* EPG or interactive application */
	AMS_API_EVENT_SOURCE_VERIFIER,		/* Verifier */
	AMS_API_EVENT_SOURCE_LAST			/* The last value */
} AMS_API_EVENT_SOURCE;

typedef enum _AMS_API_EVENT_TYPE
{
	/* N.B. If you change this enum pls update _AmsApiEventName !!! */
    NO_AMS_API_EVENT = 0,
	/* Live Events */
	AMS_API_EVENT_TYPE_POWER_UP, /* STB power up */
	AMS_API_EVENT_TYPE_PROGRAM_ON, /* Tune to the channel */
	AMS_API_EVENT_TYPE_PROGRAM_OFF, /* Tune away from the channel */
	AMS_API_EVENT_TYPE_LIVE_OFF, /* Live connection destroyed */
	AMS_API_EVENT_TYPE_STANDBY_IN, /* Enter standby mode */
	AMS_API_EVENT_TYPE_STANDBY_OUT, /* Exit standby mode */
	/* Audio, Video, and Data Stream Events */
	AMS_API_EVENT_TYPE_STREAM_ON, /* Open new stream */
	AMS_API_EVENT_TYPE_STREAM_OFF, /* Close stream */
	/* Playback Events */
	AMS_API_EVENT_TYPE_PLAY_ON, /* Start playback */
	AMS_API_EVENT_TYPE_OFFSET, /* Change play location */
	AMS_API_EVENT_TYPE_SPEED, /* Change speed  */
	AMS_API_EVENT_TYPE_PLAY_EOF, /* End of playback file */
	AMS_API_EVENT_TYPE_PLAY_OFF, /* Play connection destroyed */
	/* DVR Events */
	AMS_API_EVENT_TYPE_RECORDING, /* Recording action */
	AMS_API_EVENT_TYPE_DELETION, /* Event deleted from the disk */
	/* STB Events */
	AMS_API_EVENT_TYPE_SIGNAL_LOSS, /* Signal loss */
	AMS_API_EVENT_TYPE_SIGNAL_LOCK, /* Signal lock */
	/* Application Events */
	AMS_API_EVENT_TYPE_APP_START, /* Application launch */
	AMS_API_EVENT_TYPE_APP_END, /* Application exit */
	AMS_API_EVENT_TYPE_APP_DATA, /* Application send data */
	AMS_API_EVENT_TYPE_LAST

} AMS_API_EVENT_TYPE;

typedef enum _AMS_API_StreamType
{
	AMS_API_StreamType_AUDIO = 0x41,
	AMS_API_StreamType_DADA = 0x44,
	AMS_API_StreamType_VIDEO = 0x56
} AMS_API_StreamType;
/* =============================================================================*/
AMS_API_STATUS AMS_API_Init(unsigned char task_priority);
/* Input Parameter:
		task_priority -- Defines the priority of the AMS Engine task.
						This parameter is determined per system according to
						the environment it is running in.
	Return Values:
		AMS_API_STATUS_OK or AMS_API_STATUS_FAILURE
*/
/* =============================================================================*/
AMS_API_STATUS AMS_API_Event(
							AMS_API_EVENT_SOURCE	event_source,
							AMS_API_EVENT_TYPE		event_type,
							unsigned char			event_length,
							unsigned char			*event_payload );
/* Input Parameters:
		event_source	—- describes the type of reporting component.
		event_type		—- describes the type of event. 
		event_length	—- the event payload length (in bytes). 
		event_payload	-— pointer to the payload data.
						The payload data should contain one of the descriptors
						specified STBD-ICD-1398 in Section 4.2.
	Return Values:
		AMS_API_STATUS_OK or AMS_API_STATUS_FAILURE or AMS_API_WRONG_PARAM or AMS_API_QUEUE_FULL or AMS_API_NOT_INITIALIZED
*/

#endif /* AMS_TIVO_API_H */
