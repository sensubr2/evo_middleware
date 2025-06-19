#include "type.h"
#include "apitype.h"
#include "apiplay.h"

#define EVENT_NAME_LEN_MAX  (62)
#define VOD_EVENT_NAME_LEN_MAX  (255)

typedef enum
{
    SEARCH_FORWARD,
    SEARCH_BACKWARD
}
DIRECTION_SEARCH;


typedef enum
{
    A_Z = 0,
    BOUQUET_ORDER
}
SORT_TYPE;


typedef struct
{
    USHORT event_id;
    USHORT service_id;
    USHORT transport_stream_id;
    USHORT original_network_id;
}
EVENT_REF;

typedef struct
{
    PLAYER_TYPE player_type;
    ULONG player_handle;
    ULONG session_handle;
    ULONG start_pos;
    ULONG stop_pos;
    ULONG position; /*used to set speed */
    SHORT speed_num;
    USHORT speed_den;
}
VOD_PLAYER_DATA;


typedef struct
{
    UBYTE *fecm;
    USHORT fecm_len;
    UBYTE *assetID;
    USHORT assetID_len;
}
SESSION_DATA;/*data pertaining to VOD session*/


typedef struct
{
    UBYTE  *fecm;
    USHORT  fecm_len;
    UBYTE  *assetID;
    USHORT  assetID_len;
    UBYTE  *service_name;
    USHORT  service_name_length;
    UBYTE  *offering_id;
    USHORT  offering_id_len;
    ULONG   flags;
}VOD2_SESSION_DATA;

typedef struct
{
    UBYTE   *fecm;
    USHORT   fecm_len;
    UBYTE   *assetID;
    USHORT   assetID_len;
    UBYTE   *service_name;
    USHORT   service_name_len;
    UBYTE   *offering_id;
    USHORT   offering_id_len;
    ULONG    flags;
    ULONG    group_id;

}
VOD2SESSION_DATA;


typedef struct
{
    UBYTE                 *sort_string;
    UBYTE                 sort_string_length;
    UBYTE                 filter_genre;
    CONTENT_DELIVERY_FILTER  content_filter;
    USHORT              group_id;
    PROGRAM_GROUP_TYPE group_type;
    USHORT            bouquet_id;
    DIRECTION_SEARCH direction;
    BOOLEAN include_current;
    BOOLEAN filter_by_sub_genre;
}
PROGRAM_GROUP_REQUEST;

typedef struct
{
    UBYTE group_name[EVENT_NAME_LEN_MAX];
    UBYTE group_name_length;
    UBYTE group_id;
}
PROGRAM_GROUP_RESPONSE;


typedef struct
{
    PROGRAM_GROUP_REQUEST    program_group_request;
    PROGRAM_GROUP_RESPONSE *program_group_response;
    UBYTE max_entries;
}
PROGRAM_GROUP_LIST_DATA;/*Data available in the OIG */


typedef struct
{
    UBYTE                         event_title[EVENT_NAME_LEN_MAX];
    USHORT                      group_id;
    PROGRAM_GROUP_TYPE               group_type;
    USHORT                      episode_number;
    DIRECTION_SEARCH   direction;
    BOOLEAN                    include_current;
    USHORT                     event_id;
    USHORT                     service_id;
    USHORT                     transport_stream_id;
    USHORT                     original_network_id;
    NDS_TIME                  start_date_time;
    CONTENT_DELIVERY_FILTER   content_filter;
}
PROGRAM_GROUP_EVENT_LIST_REQUEST;

typedef struct
{
    UBYTE event_title[EVENT_NAME_LEN_MAX];
    UBYTE title_len;
    UBYTE event_genre;
    UBYTE event_content;
    UBYTE event_rating;
    USHORT episode_number;
    ULONG duration;
    USHORT event_id;
    USHORT service_id;
    USHORT transport_stream_id;
    USHORT original_network_id;
    NDS_TIME start_date_time;
}
PROGRAM_GROUP_EVENT_LIST_RESPONSE;


typedef struct
{
    PROGRAM_GROUP_EVENT_LIST_REQUEST  request;
    PROGRAM_GROUP_EVENT_LIST_RESPONSE *response;
    UBYTE max_entries;
}
PROGRAM_EVENT_LIST_DATA;


typedef struct
{
    UBYTE  event_name[VOD_EVENT_NAME_LEN_MAX]; /* Event name */
    UBYTE  event_genre;         /* Genre and Sub-genre */
    UBYTE  event_content;       /* Content rating */
    UBYTE  event_rating;        /* Parental rating */
    ULONG  event_duration;      /* Event duration */
    USHORT event_id;            /* Event ID */
    USHORT service_id;          /* Service ID */
    USHORT transport_stream_id; /* Transport stream ID */
    USHORT original_network_id; /* Original network ID */
    NDS_TIME  start_date_time;  /* Event starting date/time */
}
APPENG_VOD_PROGRAM;


typedef struct
{
    USHORT    event_id;               /* IN: Event ID */
    USHORT    service_id;             /* IN: Service ID */
    USHORT    transport_stream_id;    /* IN: Transport stream ID */
    USHORT    original_network_id;    /* IN: Original network ID */
    NDS_TIME  start_date_time;        /* IN: Event starting date/time */
    UBYTE    *max_events;             /* IN/OUT: max-event-required/max-event-actualy-returned */
    BOOLEAN   direction;              /* IN: direction of the catalogue, TRUE=down, FALSE=upward */
    SORT_TYPE sort_type; /* IN: sort-type, SORT_A_Z/SORT_BOUQUET_ORDER */
    BOOLEAN   ippv_flag;              /* IN: ippv filter is required or not */
    UBYTE     filter_genre;           /* IN: filter genre */
    BOOLEAN   filter_by_sub_genre;    /* IN: sub-genre filter is required or not */
    USHORT    bouquet_id;             /* IN: bouquet-id */
    UBYTE    *title_match_string;     /* IN: title-match-string */
    UBYTE     title_match_len;        /* IN: title-match-string length */
    APPENG_VOD_PROGRAM  *vod_program;  /* OUT: vod-program array to get output vod event list */
}
CATALOGUE_DATA;


/*Function Prototypes*/

/*****************************************************************************
*
* Function Name :   ENGAPIVodCreatePlayer
* Description   :   Creates the VOD player
*
* Parameters    :   _in_out_ VOD_PLAYER_DATA *data
* Changes       :
* Returns       :   status
*
*****************************************************************************/
extern STATUS ENGAPIVodCreatePlayer(VOD_PLAYER_DATA *data);

/*****************************************************************************
*
* Function Name :   ENGAPIVodDestroyPlayer
* Description   :   Destroys the VOD player
*
* Parameters    :   _in_ VOD_PLAYER_DATA *data
* Changes       :
* Returns       :   status
*
*****************************************************************************/
extern STATUS ENGAPIVodDestroyPlayer(VOD_PLAYER_DATA *data);

/*****************************************************************************
*
* Function Name :   ENGAPIVodCreatePlayerSession
* Description   :   Creates VOD session
*
* Parameters    :   _in_ VOD_PLAYER_DATA *data,_in_out_ SESSION_DATA *ses_data
* Changes       :
* Returns       :   status
*
*****************************************************************************/
extern STATUS ENGAPIVodCreatePlayerSession(VOD_PLAYER_DATA *data,SESSION_DATA *ses_data);
extern STATUS ENGAPIVod2CreatePlayerSession(VOD_PLAYER_DATA *data,VOD2SESSION_DATA *ses_data);
extern STATUS ENGAPIVodDestroyPlayerSession(VOD_PLAYER_DATA *data);

/*****************************************************************************
*
* Function Name :   ENGAPIVodStartPlay
* Description   :   Starts playing from the VOD server
*
* Parameters    :   _in_ VOD_PLAYER_DATA *data,_in_ EVENT_REF *args_event_ref
*                   _in_ UBYTE *contentLocation,_in_ ULONG start_position,
*                   _in_ ULONG stop_position
* Changes       :
* Returns       :   status
*
*****************************************************************************/
extern STATUS ENGAPIVodStartPlay(VOD_PLAYER_DATA *data,UBYTE *contentLocation,USHORT contentLocation_len,
                                 EVENT_REF *e_ref, ULONG start_position, ULONG stop_position);

/*****************************************************************************
*
* Function Name :   ENGAPIVodStopPlay
* Description   :   Stops playback
*
* Parameters    :   _in_ VOD_PLAYER_DATA *data
* Changes       :
* Returns       :   status
*
*****************************************************************************/
extern STATUS ENGAPIVodStopPlay(VOD_PLAYER_DATA *data);

/*****************************************************************************
*
* Function Name :   ENGAPIVodSetPosition
* Description   :   Sets the position in the stream to play from
*
* Parameters    :   _in_ VOD_PLAYER_DATA *data,_in_ UBYTE whence
*                   _in_ ULONG offset
* Changes       :
* Returns       :   status
*
*****************************************************************************/
extern STATUS ENGAPIVodSetPosition(VOD_PLAYER_DATA *data,UBYTE  whence,ULONG offset);

/*****************************************************************************
*
* Function Name :   ENGAPIVodSetSpeed
* Description   :   Sets the speed at which the stream should be played
*
* Parameters    :   _in_ VOD_PLAYER_DATA *data,_in_ ULONG pos
* Changes       :
* Returns       :   status
*
*****************************************************************************/
extern STATUS ENGAPIVodSetSpeed(VOD_PLAYER_DATA *data,ULONG pos);

/*****************************************************************************
*
* Function Name :   ENGAPIVodGetPosition
* Description   :   Gets the current stream position
*
* Parameters    :   _in_ VOD_PLAYER_DATA *data,_in_ ULONG *pos_in_ms
* Changes       :
* Returns       :   status
*
*****************************************************************************/
extern STATUS ENGAPIVodGetPosition(VOD_PLAYER_DATA *data,ULONG *pos_in_ms);

/*****************************************************************************
*
* Function Name :   ENGAPIVodGetSpeed
* Description   :   Gets the stream speed
*
* Parameters    :   _in_out_ VOD_PLAYER_DATA *data
* Changes       :
* Returns       :   status
*
*****************************************************************************/
extern STATUS ENGAPIVodGetSpeed(VOD_PLAYER_DATA  *data);

/*****************************************************************************
*
* Function Name :   ENGAPIVodGetPlayerStreamStatus
* Description   :   Gets the status of stream
*
* Parameters    :   _in_ VOD_PLAYER_DATA *data,
*                   _out_ PLAYER_STREAM_STATUS *stream_status
* Changes       :
* Returns       :   status
*
*****************************************************************************/
extern STATUS ENGAPIVodGetPlayerStreamStatus(VOD_PLAYER_DATA *data,PLAYER_STREAM_STATUS *stream_status);

/*****************************************************************************
*
* Function Name :   ENGAPIVodGetPlayerError
* Description   :   Gets the current player error code
*
* Parameters    :   _in_ VOD_PLAYER_DATA *data,_out_ USHORT *player_error
* Changes       :
* Returns       :   status
*
*****************************************************************************/
extern STATUS ENGAPIVodGetPlayerError(VOD_PLAYER_DATA *data, USHORT *player_error);

/*****************************************************************************
*
* Function Name :   ENGAPIVodGetCatalogue
* Description   :   Gets the catalogue
*
* Parameters    :   _in_out_ CATALOGUE_DATA  *args
* Changes       :
* Returns       :   status
*
*****************************************************************************/
extern STATUS ENGAPIVodGetCatalogue(CATALOGUE_DATA  *args);

/*****************************************************************************
*
* Function Name :   ENGAPIVodGetSynopsis
* Description   :   Gets the event synopsis
*
* Parameters    :   _in_ EVENT_REF *e_ref,_out_ UBYTE *synopsis,
*                   _out_ USHORT *synopsis_len
* Changes       :
* Returns       :   status
*
*****************************************************************************/
extern STATUS ENGAPIVodGetSynopsis(EVENT_REF *e_ref,UBYTE *synopsis,USHORT *synopsis_len);

/*****************************************************************************
*
* Function Name :   ENGAPIVodGetFECM
* Description   :   Gets the FECM
*
* Parameters    :   _in_ EVENT_REF *args_event_ref,_out_ SESSION_DATA *ses_data
* Changes       :
* Returns       :   status
*
*****************************************************************************/
extern STATUS ENGAPIVodGetFECM(EVENT_REF *e_ref, SESSION_DATA *ses_data);

/*****************************************************************************
*
* Function Name :   ENGAPIVodGetAssetID
* Description   :   Gets the Asset ID
*
* Parameters    :   _in_ EVENT_REF *args_event_ref,_out_ SESSION_DATA *ses_data
* Changes       :
* Returns       :   status
*
*****************************************************************************/
extern STATUS ENGAPIVodGetAssetID(EVENT_REF *e_ref,SESSION_DATA *ses_data);

/*****************************************************************************
*
* Function Name :   ENGAPIVodGetExtendedEventInfo
* Description   :   Gets extended event information
*
* Parameters    :   _in_ EVENT_REF *e_ref,_out_ APPENG_VOD_PROGRAM *vprog
* Changes       :
* Returns       :   status
*
*****************************************************************************/
extern STATUS ENGAPIVodGetExtendedEventInfo(EVENT_REF *e_ref, APPENG_VOD_PROGRAM *vprog);

/*****************************************************************************
*
* Function Name :   ENGAPIVodGetProgramEventList
* Description   :   Gets the program event list
*
* Parameters    :   _in_out_ PROGRAM_EVENT_LIST_DATA *event_data
* Changes       :
* Returns       :   status
*
*****************************************************************************/
extern STATUS ENGAPIVodGetProgramEventList(PROGRAM_EVENT_LIST_DATA *event_data);

/*******************************************************************************
 *
 *  Function Name : ENGAPIVodGetProgramGroupList
 *  Description   : Gets the groups available in the OIG.
 *  Parameters    : _in_out_ PROGRAM_GROUP_LIST_DATA *group_data
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
extern STATUS ENGAPIVodGetProgramGroupList(PROGRAM_GROUP_LIST_DATA *group_data);

/*****************************************************************************
*
* Function Name :   ENGAPIVodGetSessionParameters
* Description   :   Gets the session parameters
*
* Parameters    :   _in_ VOD_PLAYER_DATA *data,_in_ PLAYER_PARAMETER_TYPE param_type,
*                   _out_ void *session_info
* Changes       :
* Returns       :   status
*
*****************************************************************************/
extern STATUS ENGAPIVodGetSessionParameters(VOD_PLAYER_DATA *data, PLAYER_PARAMETER_TYPE param_type, APPMGR_PLAYER_PARAMETER *session_info);

extern STATUS ENGAPIVodRegSupplementarySec(UBYTE *section);

extern STATUS ENGAPIGetVODGroupID(int groupid_acq_source, BOOLEAN force_acq, ULONG* groupId);

extern STATUS ENGAPIVodSetSNMPInfo(_in_ DIAGNOSTIC_TYPE diag_info_type,_in_ DIAGNOSTIC_PARAMETER* ipdiagnostics_info);

extern STATUS ENGAPIVodGetErrorGroupCode(_in_ USHORT error_code,_out_ USHORT* group_code);

extern STATUS ENGAPICreatePlayerSessionEx(_in_ ULONG player_handle, _out_ ULONG *session_handle);

extern STATUS ENGAPISetPlayerSessionParameter(ULONG player_handle,
                                                 ULONG session_handle,
                                                 PLAYER_PARAMETER_TYPE parameter_type,
                                                 PLAYER_PARAMETER *parameter);
extern STATUS ENGAPIStartPlayerSession(ULONG player_handle, ULONG session_handle);

extern STATUS ENGAPIAppVodSetNWFPlbDeliveryParameters(SERVICE_REF *service_ref,
                                        IP_DELIVERY_DESC_EX *delivery_desc_ex);

extern STATUS ENGAPIAppVodClearNWFPlbDeliveryParameters(SERVICE_REF *service_ref);

/*****************************************************************************
*
* Function Name	:   ENGAPIGetVODGroupIDInfo
* Description		:   Function is used to get the vod service group id along with associated linkage service referance.
* Parameters		:   IN - int groupid_acq_source :: DHCP/VOD_BARKER
*                      	:   IN - BOOLEAN force_acq :: TRUE/FALSE
*                      	:   OUT -  GROUP_ID_REF :: group ID & service referance
* Changes        	:
* Returns          	:   status
*****************************************************************************/
extern STATUS ENGAPIGetVODGroupIDInfo( _in_ GROUP_ID_ACQ_SOURCE source, _in_ BOOLEAN forced_acquire ,
                                       _out_ GROUP_ID_REF *group_id_ref);

/*****************************************************************************
*
* Function Name : ENGAPIVodSetLastSGDNITVersion
* Description   : Function is used to set the NIT version where last SGD
*                 happened. This is being used during housekeeping which shall
*                 trigger SGD only if there is NIT version change.
* Parameters    : void
* Returns       : status
*****************************************************************************/
extern STATUS ENGAPIVodSetLastSGDNITVersion(void);

/*****************************************************************************
*
* Function Name : ENGAPIVodGetLastSGDNITVersion
* Description   : Function is used to set the NIT version where last SGD
*                 happened. This is being used during housekeeping which shall
*                 trigger SGD only if there is NIT version change.
* Parameters    : _out_ NIT version where last SGD happen
* Returns       : void
*****************************************************************************/
extern void ENGAPIVodGetLastSGDNITVersion(_out_ UBYTE *version_number);

/*****************************************************************************
*
* Function Name : ENGAPIVodResetLastSGDNITVersion
* Description   : Function is used to reset the NIT version where last SGD
*                 happen. This will be called if SGD fails.
* Parameters    :
* Returns       : void
*****************************************************************************/
extern void ENGAPIVodResetLastSGDNITVersion(void);

