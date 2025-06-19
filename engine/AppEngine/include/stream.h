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
*  Task/Module Name    :  XTV Application engine client module                *
*  File Name           :  Stream.h                                            *
*  Author              :  Santosh K                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Stream                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.12  $$Author:   satisha  $$Date:   Jun 25 2007 20:09:58  $ *
*                                                                             *
******************************************************************************/

#ifndef STREAM_INCLUDED
#define STREAM_INCLUDED

#ifdef STB_PVR
#ifndef XTVSER_CONFIG_RB_STOP_IN_TWO_STEPS
#error "XTVSER_CONFIG_RB_STOP_IN_TWO_STEPS is mandate in defines.mk"
#endif
#ifndef XTVSER_ENBL_INTERNAL_RB_CLEANUP_NOTFICATION
#error "XTVSER_ENBL_INTERNAL_RB_CLEANUP_NOTFICATION is mandate in defines.mk"
#endif
#endif


#include "apicontext.h"
#include "streamstate.h"
#include "xtvreviewbuffer.h"

/* Valid Speed is bound by a driver restriction, which says, -120K <= speed <= 120K ,
i.e a valid speed should be within -120K to 120K
*/
#define VALID_SPEED(speed) (      \
        (speed >= (-120000L))  && \
        (speed <= (120000L)))

#define VALID_REWIND_SPEED(speed) (    \
        (speed >= (-120000L))  		&& \
        (speed < (0L)))


/* used with xconnections */
#define MAX_OPEN_XCONNECTIONS       (5)
#define MAX_PENDING_XCONNECTIONS    (5)
#define MAX_XCONNECTIONS            (MAX_OPEN_XCONNECTIONS + MAX_PENDING_XCONNECTIONS)

/*** Bit format for MACROVISION enabled/disabled status check ***/
#define MACROVISION_ANTI_TAPING_MASK        (0x00000100)        /*Bit 9*/

/*For validation of timers*/
#define INVALID_TIMER_ID 0xffffffff

/* Normal play speed */
#define  PVR_SPEED_PLAY  1000

#define  PVR_SPEED_PAUSE  0

#define NON_RECORDABLE_MASK             (0x03)	/*last 2 LSB bits*/

#define	NDS_PRIVATE_DATA_SPECIFIER_DESC		(0x00006001)
#define NDS_MUSIC_DESCRIPTOR_TAG			(0x8A)

#define MAX_ARTIST_NAME_LENGTH				(64)
#define MAX_SONG_TITLE_LENGTH				(48)
#define MAX_LABEL_NAME_LENGTH				(24)
#define MAX_ALBUM_NAME_LENGTH				(37)

#define MUSIC_DESC_BUFFER_LENGTH			(LANG_CODE_STR_LEN + NVRAM_BYTE + NVRAM_BYTE + MAX_LABEL_NAME_LENGTH + MAX_ALBUM_NAME_LENGTH)

#define	STRING_TERMINATOR					'\0'

/* Mask for Subitle Track filters */
#define SUBTITLE_LIST_TYPE_MASK_ALL         (0x01)
#define SUBTITLE_LIST_TYPE_MASK_UNIQUE      (0x02)

#define SUBTITLE_TRACK_TYPE_MASK_DVB        (0x01)
#define SUBTITLE_TRACK_TYPE_MASK_VBI        (0x02)
#define SUBTITLE_TRACK_TYPE_MASK_TTXT       (0x04)
#define SUBTITLE_TRACK_TYPE_MASK_EIA_CC_608 (0x08)
#define SUBTITLE_TRACK_TYPE_MASK_EIA_CC_708 (0x10)
#define SUBTITLE_TRACK_TYPE_MASK_SCTE27     (0x20)
#define SUBTITLE_TRACK_TYPE_MASK_ALL        (0xFF)

#define SUBTITLE_TYPE_MASK_NONE             (0x01)
#define SUBTITLE_TYPE_MASK_NORMAL           (0x02)
#define SUBTITLE_TYPE_MASK_HARD_OF_HEARING  (0x04)
#define SUBTITLE_TYPE_MASK_ALL              (0xFF)

/* Track type exposed to EPG in SubtitleTrackFilter.java */
#define SUBTITLE_TRACK_TYPE_INVALID         (0xFF)
#define SUBTITLE_TRACK_TYPE_DVB             (0x00)
#define SUBTITLE_TRACK_TYPE_VBI             (0x01)
#define SUBTITLE_TRACK_TYPE_TTXT            (0x02)
#define SUBTITLE_TRACK_TYPE_EIA_CC_608      (0x03)
#define SUBTITLE_TRACK_TYPE_EIA_CC_708      (0x04)
#define SUBTITLE_TRACK_TYPE_SCTE27          (0x05)

/* Subtilte type exposed to EPG in SubtitleTrackFilter.java */
#define SUBTITLE_SUB_TYPE_INVALID           (0xFF)
#define SUBTITLE_SUB_TYPE_NONE              (0x00)
#define SUBTITLE_SUB_TYPE_NORMAL            (0x01)
#define SUBTITLE_SUB_TYPE_HARD_OF_HEARING   (0x02)

/*** Bit format for stream_types in Auxillary Component Type ***/
#define AUX_COMP_TYPE_VIDEO_MASK               (0x00000001)    /*Bit 0*/
        /*!<Mask for video Auxillary component type */
#define AUX_COMP_TYPE_AUDIO_MASK               (0x00000002)    /*Bit 1*/
        /*!< Mask for audio Auxillary component type  */
#define AUX_COMP_TYPE_LOWSPEED_MASK            (0x00000004)    /*Bit 2*/
        /*!< Mask for low-speed Auxillary component type */
#define AUX_COMP_TYPE_SUBTITLES_MASK           (0x00000008)    /*Bit 3*/
        /*!< Mask for sub-title Auxillary component type    */
#define AUX_COMP_TYPE_TELETXT_MASK             (0x00000010)    /*Bit 4*/
        /*!< Mask for teletext Auxillary component type    */
#define AUX_COMP_TYPE_DSMCC_MASK               (0x00000020)    /*Bit 5*/
        /*!< Mask for DSMCC(Digital Storage Media-Component and Carousel) Auxillary component type    */
#define AUX_COMP_TYPE_TRIGGER_MASK             (0x00000040)    /*Bit 6*/
        /*!< Mask for trigger stream type    */

#ifdef FEATURE_USER_PRIVATE_DATA_SUPPORT
/************RADIO CHANNEL PRIVATE DATA related configutation structures *******/

/* Gives the  */
typedef struct _AUX_DATA_INFO
{
    USHORT content_label;
    UBYTE *content;
}AUX_DATA_INFO;

typedef struct _auxillary_component_information
{
    USHORT component_mask;
    USHORT max_num_auxillary_label;
    AUX_DATA_INFO *auxillary_data;
}AUXILLARY_COMPONENT_INFORMATION;

/* It is mapped with constants defined in
    StreamContentInfo class corresponds the LABEL field in Auxillay component data */
typedef enum _CONTENT_LABEL_TYPE
{
    CONTENT_TYPE_TITLE = 0X01,
    CONTENT_TYPE_ARTIST =0X02,
    CONTENT_TYPE_COMPOSER = 0X03,
    CONTENT_TYPE_ALBUM = 0X04,
    CONTENT_TYPE_DMXID = 0X05,
    CONTENT_TYPE_LABEL = 0X06,
    CONTENT_TYPE_MAX = 0X07
}CONTENT_LABEL_TYPE;

typedef struct _CONTENT_LABEL_ORDER
{
    CONTENT_LABEL_TYPE label; /* Gives the label type */
    USHORT label_len; /* Gives the number of bytes to be skipped in payload of
    content label EX: artist:ABCDE i.e. "label_len" number of bytes to skip is 7 */
}CONTENT_LABEL_ORDER;

typedef struct _AUX_AUDIO_CONTENT
{/* Used for parsing,specifies the delimiter like "," or "."
    and length based parsing delimiter value is 0x00*/
    USHORT delimiter;
    USHORT delimeter_size; /* Gives the size of the delimiter in bytes */
    USHORT number_of_content; /* Gives the number of content label available
    like artist, album, title... */
    CONTENT_LABEL_ORDER content[CONTENT_TYPE_MAX]; /* Give the order of the
    content label in stream */
}AUX_AUDIO_CONTENT;

typedef struct _STREAM_CONTENT_INFO
{
    AUX_DATA_COMP_TYPE comp_type; /* Currently AUX_CT_AUDIO is supported. */
    union
    {
          /* Currently supported component type is audio.
          The union can be extended further to support other components */
          AUX_AUDIO_CONTENT client_audio_config; /* DMX service Auxillary private data configuration */
    }component_info;
}STREAM_CONTENT_INFO;

#endif /* FEATURE_USER_PRIVATE_DATA_SUPPORT */

typedef enum _SERVICE_OVERRIDE_COMPONENT
{
    SERVICE_OVERRIDE_AUDIO_COMP_INDEX,
    SERVICE_OVERRIDE_SUBTITLE_COMP_INDEX,
    SERVICE_OVERRIDE_MAX_NUM_COMPONENT
}SERVICE_OVERRIDE_COMPONENT;

/* Global Data Structures */

/* Stream filter information */
typedef struct
    _STREAM_HANDLE_FILTER
    {
        USHORT  filter_type;
        union
        {
            LONG           stream_type_filter;
            SERVICE_REF    serv_ref;
            XPROGRAM_ID    xprogram_id;
        }additional_filter;

    }STREAM_HANDLE_FILTER, *LPSTREAM_HANDLE_FILTER;

typedef enum
    PPC_CONFIG_MODE_{
            PLAYBACK_POSSIBLE_MODE_USER_GIVEN_SET1 = 2,
            PLAYBACK_POSSIBLE_MODE_USER_GIVEN_SET2 = 3
    }PPC_CONFIG_MODE;

typedef struct
    _PPB_CONFIG
    {
        PPC_CONFIG_MODE ppb_mode;
        XLONG offset;
    }PPB_CONFIG;

typedef enum _AUDIO_COMPONENT_CONTENT_TYPE
{
    AUDIO_COMPONENT_CONTENT_TYPE_NONE,                      /* 0x00 */
    AUDIO_COMPONENT_CONTENT_TYPE_SINGLE_MONO,               /* 0x01 */
    AUDIO_COMPONENT_CONTENT_TYPE_DUAL_MONO,                 /* 0x02 */
    AUDIO_COMPONENT_CONTENT_TYPE_STEREO,                    /* 0x03 */
    AUDIO_COMPONENT_CONTENT_TYPE_MULTI_LINGUAL_CHANNEL,     /* 0x04 */
    AUDIO_COMPONENT_CONTENT_TYPE_SURROUND_SOUND,            /* 0x05 */
    AUDIO_COMPONENT_CONTENT_TYPE_VISUALLY_IMPAIRED,         /* 0x06 */
    AUDIO_COMPONENT_CONTENT_TYPE_OF_HEARING,                /* 0x07 */
    AUDIO_COMPONENT_CONTENT_TYPE_REC_MIXED_SUPPL_AUDIO      /* 0x08 */
}AUDIO_COMPONENT_CONTENT_TYPE;

typedef struct engine_audio_desc
{
    AUDIO_COMPONENT_TYPE type;
    ISO639 lang;
    COMPONENT_TAG component_tag;
    AUDIO_COMPONENT_CONTENT_TYPE content_type;
} ENGINE_AUDIO_DESC;

/* Types of stream filters available */
typedef enum
    _STREAM_FILTER_TYPE
    {
        SF_TYPE_NONE           = 0x000,
        SF_TYPE_STREAM_TYPE    = 0x001,
        SF_TYPE_SERVICE_REF    = 0x002,
        SF_TYPE_XPROGRAM_ID    = 0x003

    }STREAM_FILTER_TYPE;

/* Module that is requesting for Hiding AV components. */
typedef enum _AV_BLOCK_REQ_MODULE
{
    AV_BLOCK_REQ_MODULE_NONE             = 0x00,
    AV_BLOCK_REQ_MODULE_STREAM           = 0x01,
    AV_BLOCK_REQ_MODULE_BLOCKED          = 0x02,
    AV_BLOCK_REQ_MODULE_PARENTAL         = 0x04,
    AV_BLOCK_REQ_MODULE_VIDEOGUARD       = 0x08,
    AV_BLOCK_REQ_MODULE_TIME_BASED_BLOCK  = 0x10,
    AV_BLOCK_REQ_MODULE_BILL_ON_VIEW = 0x20,
    AV_BLOCK_REQ_MODULE_BLOCKED_BY_EPG = 0X40
} AV_BLOCK_REQ_MODULE;

typedef struct _STREAM_COMPONENT_OVERRIDE_INFO
{
    ISO639      override_lang;
    USHORT 		componenet_type;
    USHORT 		subcomponent_type;
    USHORT 		selction_type;
    USHORT 		index;
    SUBTITLE_INFO subtitle_info;
} STREAM_COMPONENT_OVERRIDE_INFO;

typedef enum _ES_COMPONENT_TYPE_
{
    ES_COMPONENT_TYPE_NONE       = 0X00,
    ES_COMPONENT_TYPE_VIDEO      = 0X01,
    ES_COMPONENT_TYPE_AUDIO      = 0X02,
    ES_COMPONENT_TYPE_OTHERS     = 0X03,
    ES_COMPONENT_TYPE_INVALID    = 0X04
} ES_COMPONENT_TYPE;

typedef struct _PMT_ES_COMPONENT_INFO_
{
    union
    {
        AUDIO_COMPONENT_TYPE audio_type;
        VIDEO_TYPE          video_type;
        UBYTE               es_type;
    } module_type;
    USHORT  es_pid;
    UBYTE   language[3];    /* this will is valid only for audio */
    UBYTE   component_tag;
} PMT_ES_COMPONENT_INFO;

typedef struct _MUSIC_EVENT_INFO
{
    UBYTE labelName[MAX_LABEL_NAME_LENGTH+1];
    UBYTE albumName[MAX_ALBUM_NAME_LENGTH+1];
    UBYTE songTitle[MAX_SONG_TITLE_LENGTH+1];
    UBYTE artistName[MAX_ARTIST_NAME_LENGTH+1];
} MUSIC_EVENT_INFO;

typedef struct
{
    UBYTE   label_name_length;
    UBYTE   album_name_length;
    UBYTE   *label_name;
    UBYTE   *album_name;
}NDS_MUSIC_DESC;


typedef struct _COMPONENT_INFO
{
    UBYTE stream_content;
    UBYTE component_type;
    UBYTE component_tag;
    ISO639 lang_code;
}COMPONENT_INFO;

typedef struct _SERVICE_OVERRIDE_LANGUAGE_INFO
{
    LOCATOR service_loc;
    STREAM_COMPONENT_OVERRIDE_INFO service_override_info[SERVICE_OVERRIDE_MAX_NUM_COMPONENT];
}SERVICE_OVERRIDE_LANGUAGE_INFO;

typedef struct _SUBTITLE_TRACK_INFO
{
    USHORT index;
    USHORT track_type;
    USHORT subtitle_type;
    ISO639 isolang;
} SUBTITLE_TRACK_INFO;

typedef struct _SUBTITLE_TRACK_FILTER
{
    USHORT  list_type_mask;
    USHORT  track_type_mask;
    USHORT  sub_type_mask;
} SUBTITLE_TRACK_FILTER;

typedef struct _ENGINE_SUBTITLE_PROPERTIES
{
    ISO639 iso_lang;
    SUBTITLE_INFO info;
} ENGINE_SUBTITLE_PROPERTIES;

typedef _in_ void (*StreamMonitorHandler)(_in_ ULONG monitor_id,_in_ ULONG program_id,_in_ ULONG ppc_state) ;
/****************************************************************************************/
/* Function: STREAM_RegisterForXDebug														*/
/*																						*/
/* Description: Init function to register STREAM component with XDebug								*/
/*			   																			*/
/* Returns: None																			*/
/*																						*/
/*Parameters: 																			*/
/*			 																			*/
/*****************************************************************************************/
void
    STREAM_RegisterForXDebug(void);

/******************************************************************************
Function    :   ENGAPIStreamGetAudioTrackCount

Description :   Gets the number of audio languages for the stream identified by
                the given XConnection

Parameters  :   _out_ USHORT* audio_tracks_count,
                _in_ XCONNECTION xconn

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    ENGAPIStreamGetAudioTrackCount(_out_ USHORT* audio_tracks_count, _in_ XCONNECTION xconn);

/******************************************************************************
Function    :   ENGAPIStreamGetActiveAudioTrack

Description :   Gets the active audio track(index) for the stream identified
                by the given xconnection.

Parameters  :   _out_ USHORT *index,
                _in_  XCONNECTION xconn

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    ENGAPIStreamGetActiveAudioTrack(_out_ USHORT *audio_track_index, _in_ XCONNECTION xconn);

/******************************************************************************
Function    :   ENGAPIStreamGetAudioTrackDesc

Description :   Gets the description of the audio track at the given index of the stream
                identified by the xconnection.

Parameters  :   _in_ USHORT index,
                _out_ ENGINE_AUDIO_DESC* audio_desc,
                _in_ XCONNECTION xconn

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS ENGAPIStreamGetAudioTrackDesc(_in_ USHORT audio_index, _out_ ENGINE_AUDIO_DESC* engine_audio_desc, _in_  XCONNECTION xconn);

/****************************************************************************
Function    :   ENGAPIStreamGetAudioTrackList

Description :   Gets the descriptions of the audio tracks of the stream identified by
                the xconnection and current selected audio track index.

Parameters  :   _out_ AUDIO_DESC_EX *audio_desc,
                _in_out_ USHORT *audio_tracks_count,
                _out_ USHORT *active_idx,
                _in_ XCONNECTION xconn

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS ENGAPIStreamGetAudioTrackList(_out_ AUDIO_DESC_EX *audio_desc,
    _in_out_ USHORT *audio_tracks_count, _out_ USHORT *active_idx, _in_ XCONNECTION xconn);

/******************************************************************************
Function    :   ENGAPIStreamSetActiveAudioTrack

Description :   Sets the audio track at the given index as active for the stream
                identified by the xconnection

Parameters  :   _in_ USHORT index,
                _in_ XCONNECTION xconn

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    ENGAPIStreamSetActiveAudioTrack(_in_ USHORT audio_track_index, _in_ XCONNECTION xconn);

/******************************************************************************
Function    :   ENGAPIStreamGetSubtitleTrackCount

Description :   Gets the number of the subtitle tracks for the given stream
                identified by the xconnection.

Parameters  :   _out_ USHORT* subtitle_count,
                _in_ XCONNECTION xconn

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    ENGAPIStreamGetSubtitleTrackCount (_out_ USHORT* subtitle_count, _in_ XCONNECTION xconn);

/******************************************************************************
Function    :   ENGAPIStreamGetSubtitleTrackIndexes

Description :   Gets the number of the subtitle tracks for the given stream
                identified by the xconnection with the filter specified.

Parameters  :   _in_ XCONNECTION xconn,
                _in_ SUBTITLE_TRACK_FILTER *track_filter,
                _in_out_ USHORT *track_count,
                _out_ USHORT* track_indexes

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    ENGAPIStreamGetSubtitleTrackIndexes(_in_ XCONNECTION xconn,
            _in_ SUBTITLE_TRACK_FILTER *track_filter,
            _in_out_ USHORT *track_count, _out_ USHORT* track_indexes);

/******************************************************************************
Function    :   ENGAPIStreamGetActiveSubtitleTrack

Description :   Gets the active subtitle track (index) for the stream identified
                by the xconnection.

Parameters  :   _out_ USHORT* index,
                _in_  XCONNECTION xconn

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    ENGAPIStreamGetActiveSubtitleTrack(_out_ USHORT* subtitle_index,
        _in_ XCONNECTION xconn);

/******************************************************************************
Function    :   ENGAPIStreamSetActiveSubtitleTrack

Description :   Sets the subtitle track with the given index as active, for the
                stream identified by the xconnection

Parameters  :   _in_ USHORT index,
                _in_ XCONNECTION xconn

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
*****************************************************************************/
XSTATUS
    ENGAPIStreamSetActiveSubtitleTrack(
        _in_ USHORT subtitle_index, _in_ XCONNECTION xconn);

/******************************************************************************
Function    :   ENGAPIStreamGetSubtitleTrackProperties

Description :   Gets the language, standard and subtitle type of the subtitle
                track identified by the index, for the given stream
                identified by the xconnection.

Parameters  :   _in_ USHORT index,
                _in_ XCONNECTION xconn,
                _out_ ENGINE_SUBTITLE_PROPERTIES *subt_prop

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred.
******************************************************************************/
XSTATUS
    ENGAPIStreamGetSubtitleTrackProperties(_in_ USHORT subtitle_index,
        _in_ XCONNECTION xconn, _out_ ENGINE_SUBTITLE_PROPERTIES *subt_prop);

/******************************************************************************
Function    :   ENGAPIStreamGetCurrentSubtitleTrackProperties

Description :   Gets the language, standard and subtitle type of the of current
                decoded stream identified by the xconnection.

Parameters  :   _in_ XCONNECTION xconn,
                _out_ ENGINE_SUBTITLE_PROPERTIES *subt_prop

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred.
******************************************************************************/
XSTATUS
    ENGAPIStreamGetCurrentSubtitleTrackProperties(_in_ XCONNECTION xconn,
        _out_ ENGINE_SUBTITLE_PROPERTIES *subt_prop);

/******************************************************************************
Function    :   ENGAPIStreamGetEventRef

Description :   Gets the channel event ref for a given xconnection

Parameters  :   _in_ XCONNECTION xconnection,
                _out_ DVB_EVENT_REF * dvb_event_ref

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    ENGAPIStreamGetEventRef(_in_ XCONNECTION xconnection,  _out_ DVB_EVENT_REF * dvb_event_ref);


/******************************************************************************
Function    :   ENGAPIStreamGetRecordingList

Description :   Retrieves the program ids of the events that are currently
                recording from their stream handles.

Parameters  :   _in_ XPROGRAM_ID *recording_array,
                _out_  XULONG *recording_count

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    ENGAPIStreamGetRecordingList(_in_ XPROGRAM_ID *recording_array, _out_  XULONG *recording_count);


/* For fixing Warning Type - [-Wmissing-prototypes] */
#ifdef ENABLE_LP64_SUPPORT
/******************************************************************************
Function    :   ENGAPIStreamGetSpeed

Description :   Retrieves the speed of the stream identified by the
                supplied xconnection

Parameters  :   _in_ XCONNECTION xconnection,
                _out_ LONG * speed

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    ENGAPIStreamGetSpeed(_in_ XCONNECTION xconnection, _out_ LONG *speed);


/******************************************************************************
Function    :   ENGAPIStreamGetSpeed

Description :   Retrieves the play position of the stream identified by the
                supplied xconnection

Parameters  :   _in_ XCONNECTION xconnection,
                _out_ LONG * position

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    ENGAPIStreamGetPlayPosition(_in_ XCONNECTION xconnection, _out_ LONG *position);

#endif /* ENABLE_LP64_SUPPORT */

/******************************************************************************
Function    :   ENGAPIStreamGetRealStartTime

Description :   Retrieves the real start time of the stream identified by the
                supplied xconnection

Parameters  :   _in_ XCONNECTION xconnection,
                _out_ LONG * start_time

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    ENGAPIStreamGetRealStartTime(_in_ XCONNECTION xconnection,  _out_ LONG * start_time);

/******************************************************************************
Function    :   ENGAPIStreamGetRealDuration

Description :   Retrieves the real duration of the stream identified by the
                supplied xconnection

Parameters  :   _in_ XCONNECTION xconnection,
                _out_ XDURATION *real_duration

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    ENGAPIStreamGetRealDuration (_in_ XCONNECTION xconnection,  _out_ XDURATION *real_duration);

/******************************************************************************
Function    :   ENGAPIStreamGetEITStartOffset

Description :   Gets the EIT start offset of the stream identified by the xconn

Parameters  :   _in_ XCONNECTION xconnection,
                _out_ XLONG* offset

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    ENGAPIStreamGetEITStartOffset(_in_ XCONNECTION xconnection,  _out_ XLONG* offset);

/******************************************************************************
Function    :   ENGAPIStreamGetEITEndOffset

Description :   Gets the EIT End offset of the stream identified by the given xconn

Parameters  :   _in_ XCONNECTION xconnection,
                _out_ XLONG* offset

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    ENGAPIStreamGetEITEndOffset(_in_ XCONNECTION xconnection,  _out_ XLONG* offset);

/******************************************************************************
Function    :   ENGAPIStreamEnableAVDecoding

Description :   Starts/Stops the Audio and Video Decoding with a valid xconnection

Parameters  :   NONE

Returns     :   OK if success, ERROR otherwise.
******************************************************************************/
STATUS ENGAPIStreamEnableAVDecoding(_in_ BOOLEAN enableAV);


/******************************************************************************
Function    :   ENGAPIStreamStartAVDecoding

Description :   Starts the Audio and Video Decoding with a valid xconnection

Parameters  :   NONE

Returns     :   OK if success, ERROR otherwise.
******************************************************************************/
STATUS
    ENGAPIStreamStartAVDecoding(void);

/******************************************************************************
Function    :   ENGAPIStreamStartAVDecoding

Description :   Starts the Audio and Video Decoding with the given xconnection

Parameters  :   _in_ XCONNECTION xconnection

Returns     :   OK if success, ERROR otherwise.
******************************************************************************/
STATUS
    ENGAPIStreamStartAVDecodingXConn(_in_ XCONNECTION xconnection);

/******************************************************************************
Function    :   ENGAPIStopAVDecoding

Description :   Stops the audio and video decoding with a given valid xconnection.
                On succesful stop of the video decoding the given video stop mode
                is set.

Parameters  :   _in_ VIDEO_STOP_MODES mode,

Returns     :   NONE.
******************************************************************************/
STATUS
    ENGAPIStreamStopAVDecoding(_in_ VIDEO_STOP_MODES mode);

/******************************************************************************
Function    :   ENGAPIStreamShutdown

Description :   Shutdown function for stream module.

Parameters  :   NONE

Returns     :   OK is successful.
******************************************************************************/
STATUS
    ENGAPIStreamShutdown(void);

/******************************************************************************
Function    :   ENGAPIStreamDisplaySubtitles

Description :   Enables or Disables the subtitle module

Parameters  :   _in_ BOOLEAN subtitle_enable.

Returns     :   STATUS OK on success, ERROR otherwise.

******************************************************************************/

STATUS
    ENGAPIStreamDisplaySubtitles(_in_ BOOLEAN subtitle_enable);
/******************************************************************************
Function    :   ENGAPIStreamEnableComponent

Description :   Enables or Disables the specified component in the stream.

Parameters  :   _in_ BOOLEAN enable
				_in_ USHORT componentType
Returns     :   STATUS OK on success, ERROR otherwise.

******************************************************************************/

STATUS
    ENGAPIStreamEnableComponent(_in_ USHORT componentType,_in_ BOOLEAN enable);

/******************************************************************************
Function    :   ENGAPIStreamUpdateComponent

Description :   Enables or Disables the specified component in the stream.

Parameters  :   _in_ BOOLEAN enable
                _in_ USHORT componentType

Returns     :   STATUS OK on success, ERROR otherwise.

******************************************************************************/
STATUS
    ENGAPIStreamUpdateComponent(_in_ USHORT componentType, _in_ BOOLEAN enable);


/******************************************************************************
Function : ENGAPIStreamGetTimeForReadyToPlayback

Description : Gets time required to get ready to play notification.

Parameters : _in_ monitor_id
             _out_ XDURATION *playback_time

Returns : STATUS OK on success, ERROR otherwise.
******************************************************************************/
XSTATUS ENGAPIStreamGetTimeForReadyToPlayback(_in_ XULONG monitor_id,
    _out_ XDURATION *playback_time);

#ifdef FEATURE_MR_DVR_SERVER
/******************************************************************************
Function : ENGAPIStreamGetStreamingClientList

Description : Gets list of ip address off the clients which are streaming from
              this server and the total number.

Parameters : _out_ UBYTE client_ip_list[][]: caller should make sure it has
                                  allocated sapce for MAX_CLIENTS_SUPPORTED.
             _in_out_ ULONG *sessions_count: Is an i/o - o/p param.
                                  Input is the size of the 'streaming_sessions'
                                  array. Output is the number of active sessions
                                  filled in the array. O/p count will not be
                                  greater than i/p count.

Returns : STATUS OK on success, ERROR otherwise.
******************************************************************************/
STATUS ENGAPIStreamGetStreamingClientList(
                   _in_ UBYTE client_ip_list[][IPV6_ADDRESS_LENGTH],
                   _in_out_ ULONG *sessions_count);
#endif

/****************Functions Internal To AppEngine *****************************/

/******************************************************************************
Function    :   STREAM_Handler

Description :   Handles the notifications recieved from PSC and notifies
                the application of the same.

Parameters  :   _in_ ULONG  event,
                _in_ void *payload

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    STREAM_Handler(_in_ ULONG  event,_in_ void *payload);

#ifdef FEATURE_MR_DVR_CLIENT
/******************************************************************************
Function    :   STREAM_ARAEventHandler

Description :   Handles the notifications recieved from ARA module that associated
                with MRDVR playback.

Parameters  :   _in_ ULONG  event,
                _in_ void *payload

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    STREAM_ARAEventHandler( _in_ ULONG  event, _in_ void *payload);
#endif

/******************************************************************************
Function    :   STREAM_AdjustPlayPosition

Description :   Adjusts the playback position based on the last cut position

Parameters  :   _in_ XCONNECTION xconnection,
                _in_ XLONG position.

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XLONG
    STREAM_AdjustPlayPosition (_in_ XCONNECTION xconnection, _in_ XLONG position);

/******************************************************************************
Function    :   STREAM_GetCurrentLiveLocator

Description :   used to retrive currently or last decoded LIVE locator

Parameters  :  LOCATOR *current_live_locator.

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    STREAM_GetCurrentLiveLocator(_out_ LOCATOR *current_live_locator);

/******************************************************************************
Function    :   STREAM_GetProgramId

Description :   Gets the program id of the event for the given stream identified
                by the xconnection

Parameters  :   _in_ XCONNECTION xconnection,
                _out_ XPROGRAM_ID  *xprogram_id

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
   STREAM_GetProgramId(_in_ XCONNECTION xconnection,  _out_ XPROGRAM_ID  *xprogram_id);

/******************************************************************************
Function    :   STREAM_GetStreamType

Description :   Retrieves the type of stream identified by the supplied xconnection

Parameters  :   _in_ XCONNECTION xconnection

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
STREAM_TYPE
    STREAM_GetStreamType (_in_ XCONNECTION xconnection);

/******************************************************************************
Function    :   STREAM_GetFilteredXconnectionList

Description :   Gets the list of Xconnections that match the given filter criteria

Parameters  :   _in_ LPSTREAM_HANDLE_FILTER filter,
                _out_ XCONNECTION ** xconns

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
USHORT
    STREAM_GetFilteredXconnectionList (_in_ LPSTREAM_HANDLE_FILTER filter, _out_ XCONNECTION ** xconns);


/******************************************************************************
Function    :   STREAM_IsDiskSpaceAvailable

Description :   Checks if the disk space is avaiable for starting the review buffer

Parameters  :   None.

Returns     :   TRUE if available , FALSE otherwise
******************************************************************************/
BOOLEAN
    STREAM_IsDiskSpaceAvailable(void);


/******************************************************************************
Function    :   STREAM_StopReviewBuffer

Description :   Stops the review buffer recording

Parameters  :   None.

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
STATUS
    STREAM_StopReviewBuffer(void);

/******************************************************************************
Function    :   STREAM_StopAllRecordings

Description :   Stops all the recordings

Parameters  :   None.

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    STREAM_StopAllRecordings(void);

/******************************************************************************
Function    :   ENGAPIStreamGetVideoParameter

Description :   MRN-23082007-CQ149927 Get the aspect ratio of the
                current running video stream.

Parameters  :   Video configuration structure

Returns     :   STATUS. function Parameter structure will be updated
                with the video parameters
******************************************************************************/
STATUS
    ENGAPIStreamGetVideoParameter(VIDEO_CONFIG *video_config);

/******************************************************************************
Function    :   ENGAPIStreamGetCurrentComponentStatus

Description :   MRN-05092007-CQ149927 Get the status of the current
                running component.

Parameters  :   component status

Returns     :   STATUS.
******************************************************************************/
STATUS
    ENGAPIStreamGetCurrentComponentStatus(CONTEXT_ID context_id, XULONG ct, XULONG *cs);

XSTATUS
    ENGAPIStreamIsPlaybackPossible(_in_ XPROGRAM_ID program_id,
                                   _in_ PPB_CONFIG* ppb_config,
                                   _out_ BOOLEAN*   ppb_possible);

XSTATUS
    ENGAPIStreamCreateMonitor(_in_ XPROGRAM_ID program_id,
                              _in_ PPB_CONFIG* ppb_config,
                              _out_ XULONG*    monitor_id,
                              _out_ BOOLEAN*       enough_content,
                              _in_ BOOLEAN is_monitor_to_purchase);

XSTATUS
    ENGAPIStreamDestroyMonitor(_in_ XULONG monitor_id);


void
    ENGAPIStreamRegisterStreamMonitorHandler(StreamMonitorHandler handler);

/******************************************************************************
Function      :   ENGAPIStreamGetChannelInfo

Description   :   Get the current decoding components' information

Parameters    :   _out_ DECODING_COMP_INFO *pdec_info

Returns       :   STATUS.
******************************************************************************/
STATUS ENGAPIStreamGetChannelInfo(DECODING_COMP_INFO *pdec_info);


/******************************************************************************
Function      :   ENGAPIGetMacroVisionStatus

Description   :   Gets the MacroVision enabled/disabled status

Parameters    :

Returns       :   STATUS.
******************************************************************************/
STATUS ENGAPIGetMacroVisionStatus(void);

/*******************************************************************************
 *
 *  Function Name	: ENGAPIStreamSelectOverrideLanguage
 *  Description		: override selected component language by type or index
 *  Parameters		: _in_ XCONNECTION, _in_ STREAM_COMPONENT_OVERRIDE_INFO, _in_ ISO639
 *  Changes			:
 *  Returns 		: OK if successful , ERROR if otherwise
 *
 ******************************************************************************/
STATUS
ENGAPIStreamSelectOverrideLanguage (_in_ XCONNECTION xconn, _in_ STREAM_COMPONENT_OVERRIDE_INFO*   override_info,
 		        					_in_ ISO639 *language);

/*******************************************************************************
 *
 *  Function Name : ENGAPITriggerStreamRefresh
 *  Description   : Flush Audio for given Stream Type
 *  Parameters    : _in_ USHORT component_type
 *  Changes  :
 *  Returns  : OK if successful , ERROR if otherwise
 *
 ********************************************************************************/
STATUS ENGAPITriggerStreamRefresh(_in_ USHORT component_type);

/*******************************************************************************
 *
 *  Function Name : ENGAPIUpdateAudioEncodingFormat
 *  Description   : Configure Audio Decoder with a different Audio Encoding Format
 *  Parameters    : _in_ ULONG encoding_format
 *  Changes  :
 *  Returns   : OK if successful , ERROR if otherwise
 *
 ********************************************************************************/
STATUS ENGAPIUpdateAudioEncodingFormat(_in_ ULONG encoding_format);

/*******************************************************************************
 *
 *  Function Name	: ENGAPIStreamSelectOverrideLanguageInAdvance
 *  Description		: override selected component language
 *  Parameters		: _in_ STREAM_COMPONENT_OVERRIDE_INFO* override_info,
 *                    _in_ ISO639 *language,
 *                    _in_ STREAM_TYPE next_stream_type
 *  Changes			:
 *  Returns 		: OK if successful , ERROR if otherwise
 *
 ******************************************************************************/
STATUS
 ENGAPIStreamSelectOverrideLanguageInAdvance(_in_ STREAM_COMPONENT_OVERRIDE_INFO*   override_info,
        _in_ ISO639 *language, _in_ STREAM_TYPE next_stream_type);

/*************************************************************************
 *  Function Name : ENGAPIStreamEnableStreams
 *  Description   : Enables and disables XPVR functionality.
 *  Returns       : XSTATUS error if fails to set XPVR functionality
 *  Param         : [IN] enabled - Type XBOOL - Set to XFALSE to disable the PVR, or to XTRUE to enable
 *				  : [IN] reason - Type XUSHORT - Reason for enable/disable recording
 *				  : [IN] reason - Type XUSHORT - enable/ disable all PVR functionality
 *					or only record and playback
 ************************************************************************/
XSTATUS
    ENGAPIStreamEnableStreams(_in_ XBOOL enabled, _in_ XUSHORT record_reason_code, _in_ XUSHORT functionality_type);

/*******************************************************************************
 *
 *  Function Name	: ENGAPIStreamGetMusicEventInfo
 *  Description		: get music event information
 *  Parameters		: _out_ MUSIC_EVENT_INFO*
 *  Changes			:
 *  Returns 		: OK if successful , ERROR otherwise
 *
 ******************************************************************************/
STATUS
ENGAPIStreamGetMusicEventInfo(_out_ MUSIC_EVENT_INFO* music_event_info);

/*******************************************************************************
 *
 *  Function Name	:  ENGAPIStreamGetTuneStatus
 *  Description		: get current tuned stream status.
 *  Parameters		: _out_ TUNE_STATE*
 *  Changes			:
 *  Returns 		: OK if successful , ERROR otherwise
 *
 ******************************************************************************/

STATUS
    ENGAPIStreamGetTuneStatus(TUNE_STATE* tune_state);

/*******************************************************************************
 *
 *  Function Name	: STREAM_HideAVComponents
 *  Description		: Start/Stop Audio & Video decoding.
 *  Parameters		: _in_ BOOLEAN hide
 * 						If TRUE AV Components are hidden.
 *						If FLASE components are shown.
 *  Changes			:
 *  Returns 		: OK if successful, ERROR otherwise.
 *
 ******************************************************************************/
STATUS STREAM_HideAVComponents(_in_ TAG tag, _in_ AV_BLOCK_REQ_MODULE req_module, _in_ BOOLEAN hide);

/*******************************************************************************
 *
 *  Function Name	: STREAM_ResetAVBlockingModulesMask
 *  Description		: Resets the AV blocking modules information maintained in
 *					  STREAM module.
 *  Parameters		: None
 *  Changes			:
 *  Returns 		: None
 *
 ******************************************************************************/
void STREAM_ResetAVBlockingModulesMask(_in_ CONTEXT_ID context_id);

/*******************************************************************************
 *
 *  Function Name	:  ENGAPIStreamGetComponentDescription
 *  Description		: Gets component description from SI table.
 *  Parameters		: _in_ component_type
 *                              - Audio/Video/Subtitile
 *                  : _in_  component_tag
 *                              - unique identification of each component.
 *                  * _in_ XCONNECTION xconn
 *                              - X-connection
 *                  : _out_ UBYTE *description
 *                              - Component information.
 *                    _in_out_ USHORT *descrip_len
 *                              - Description length
 *  Changes			:
 *  Returns 		: OK if successful , ERROR otherwise
 *
 ******************************************************************************/
STATUS ENGAPIStreamGetComponentDescription(_in_ USHORT component_type,
        _in_ USHORT component_tag, _in_  XCONNECTION xconn, _out_ UBYTE *description,
        _in_out_ USHORT *descrip_len);


/*******************************************************************************
 *
 *  Function Name	: STREAM_HandleServiceOverrideLanguageInfo
 *  Description		: If Audio/Subtitle is overridden for a service in Live,
                    overridden language will be retained until user does Channel
                    change to different service/ EPG tunes to Hidden service
                    /Play back of Recorded content. If user comes back to same
                    service from Menu/ Standby/ Scan/Vod playback,overridden
                    Audio/Subtitle language will be retained
 *  Parameters		: _in_ XCONNECTION decoder_xconn
                        _in_ SERVICE_REF *next_transition_serv_ref
 *  Changes			:
 *  Returns 		: None
 *
 ******************************************************************************/
void STREAM_HandleServiceOverrideLanguageInfo(_in_ XCONNECTION decoder_xconn,
                 _in_ SERVICE_REF *next_transition_serv_ref);

/*******************************************************************************
 *
 *  Function Name	: STREAM_SelectComponent
 *  Description		: Select a service component. Replace currently running
 *                      component with specified component for the specified service.
 *  Parameters		: _in_ LOCATOR *service_locator
 *                     _in_ UBYTE component_tag
 *                      _in_ XCONNECTION decoder_xconn
 *  Changes			:
 *  Returns 		: OK if successful, ERROR otherwise
 *
 ******************************************************************************/
STATUS STREAM_SelectComponent(_in_ LOCATOR *service_locator,
    _in_ UBYTE component_tag, _in_ XCONNECTION xConnection);

/*******************************************************************************
 *
 *  Function Name	: STREAM_SelectAudioByIndex
 *  Description		: Select audio based on PMT index. On changing the cell
 *                      the audio of selected service should be heard.
 *  Parameters		: _in_ UBYTE audio_index
 *  Changes			:
 *  Returns 		: OK if successful, ERROR otherwise
 *
 ******************************************************************************/
STATUS STREAM_SelectAudioByIndex(_in_ UBYTE audio_index);

/*******************************************************************************
 *
 *  Function Name	: ENGAPIStreamGetContentDeliveryType
 *  Description		: API use to get the Content Delivery Type for the Currently Playing Stream
 *
 *  Parameters		: _in_ CONTEXT_ID *context_id
 *                    _out_ ULONG *content_delivery_type
 *  Changes			:
 *  Returns 		: OK if successful, ERROR otherwise
 *
 ******************************************************************************/
STATUS ENGAPIStreamGetContentDeliveryType(_in_ CONTEXT_ID context_id, _out_ ULONG *content_delivery_type);

/*******************************************************************************
 *
 *  Function Name   : STREAM_UpdateContextID
 *  Description         : Update the context in stream module as soon as the
                                context ID's are created during boot-up in streamstate module
 *  Parameters          : None
 *  Changes             :
 *  Returns             : None
 *
 ******************************************************************************/
void STREAM_UpdateContextID(void);

/*******************************************************************************
 *
 *  Function Name   : ENGAPIStreamGetComponentEsInfo
 *  Description     : This function can be used to extract the information of es modules
 *                    from PMT for a particular component type.
 *  Parameters      : [in]     xconnection
 *                    [in]     comp_type
 *                    [in/out] num_of_modules
 *                    [out]    info
 *  Changes         : None
 *  Returns         : OK/ERROR
 *
 ******************************************************************************/
STATUS ENGAPIStreamGetComponentEsInfo( _in_ XCONNECTION xconnection, _in_ ES_COMPONENT_TYPE comp_type,
                                       _out_ PMT_ES_COMPONENT_INFO* info,
                                       _in_out_ UBYTE *num_of_modules );

#ifdef FEATURE_USER_PRIVATE_DATA_SUPPORT

/*******************************************************************************
 *
 *  Function Name	: ENGAPIGetMaxContentDataAndCache
 *  Description		: Retrieve  the Content size for the given component type from the client configuration.
 *  Parameters		: _in_ int stream_component_type,
 *                    _out_ int *content_info_size,
 *                    _out_ int *component_type
 *  Changes			:
 *  Returns 		: Maximum value of the User private data content label info.
 *
 ******************************************************************************/
int ENGAPIGetMaxContentDataAndCache(int stream_component_type, int *content_info_size, int * component_type);

/*******************************************************************************
 *
 *  Function Name	: ENGAPIStreamGetCachedStreamAuxInfo
 *  Description		: Get Auxillary stream content information and cache the obtained info.
 *  Parameters		: _out_ AUX_DATA_INFO * aux_data_info - pointer holding the auxillary data
 *                     _in_ USHORT component_type - component type
 *                      _out_ USHORT *max_content - pointer returning the max number of auxillary content info
 *  Changes			:
 *  Returns 		: OK if successful, ERROR otherwise
 *
 ******************************************************************************/
STATUS
ENGAPIStreamGetCachedStreamAuxInfo(_out_ AUX_DATA_INFO** aux_data_info, _in_ USHORT component_type, USHORT *max_content);

/******************************************************************************
 *
 *  Function Name	: FreeStreamContentCacheMemory
 *  Description		: Free the stream content info cache.
 *
 *  Parameters		: _in_ AUX_DATA_COMP_TYPE aux_data_comp
 *
 *  Changes			:
 *  Returns 		:
******************************************************************************/
void FreeStreamContentCacheMemory(USHORT auxillary_component_type);
#endif /* FEATURE_USER_PRIVATE_DATA_SUPPORT */

#ifdef FEATURE_AMS
STATUS STREAM_UpdateAMSComponentCurrentLanguage(XCONNECTION xconn, COMPONENT_TYPE ct_type);
#endif

#endif /* STREAM_INCLUDED */

