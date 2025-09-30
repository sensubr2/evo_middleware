#ifndef _OIPFPEER_TYPES_H_
#define _OIPFPEER_TYPES_H_


#ifdef __cplusplus
extern "C"
{
#endif

#include <slim/slim.h>
#include "oipfpeer_string.h"


/*! @} */

/*!
	\addtogroup videoBroadcast
	@{
*/

/*!
 The current play state of the video/broadcast object.
 */
typedef enum OIPFVideoBroadCastPlaystateEnum_ {
	/*!
		unrealized; 
		the user (or application) has not made a request to start presenting a channel 
		or has stopped presenting a channel and released any resources.
	*/
	OIPF_VIDEOBROADCAST_PLAYSTATE_UNREALIZED = 0,
	/*!
		connecting; 
		the receiver is connecting to the media source in order to begin playback. Objects 
		in this state may be buffering data in order to start playback.
	*/
	OIPF_VIDEOBROADCAST_PLAYSTATE_CONNECTING = 1,
	/*!
		presenting; 
		the media is currently being presented to the user.  The object is in this state 
		regardless of whether the media is playing at normal speed, paused, or playing in 
		a trick mode (e.g. at a speed other than normal speed).
	*/
	OIPF_VIDEOBROADCAST_PLAYSTATE_PRESENTING = 2,
	/*!
	stopped; 
	interim state between presenting and unrealized. playback is halted but resources have not been freed.
	*/
	OIPF_VIDEOBROADCAST_PLAYSTATE_STOPPED = 3
} OIPFVideoBroadCastPlaystateEnum;

/*!
	Type of the error preventing the broadcasted content from being rendered.
 */
typedef enum OIPFVideoBroadCastErrorStateEnum_ {
	/*!channel not supported by tuner.*/
	OIPF_VIDEOBROADCAST_ERRORSTATE_CHANNEL_UNSUPPORTED = 0,
	/*!cannot tune to given transport stream (e.g. no signal)*/
	OIPF_VIDEOBROADCAST_ERRORSTATE_CANNOT_TUNE = 1,
	/*!tuner locked by other object.*/
	OIPF_VIDEOBROADCAST_ERRORSTATE_TUNER_LOCKED = 2,
	/*!parental lock on channel.*/
	OIPF_VIDEOBROADCAST_ERRORSTATE_PARENTAL_LOCK = 3,
	/*!encrypted channel, key/module missing.*/
	OIPF_VIDEOBROADCAST_ERRORSTATE_CHANNEL_ENCRYPTED = 4,
	/*!unknown channel (e.g. can't resolve DVB or ISDB triplet).*/
	OIPF_VIDEOBROADCAST_ERRORSTATE_CHANNEL_UNKNOWN = 5,
	/*!channel switch interrupted (e.g. because another channel switch was activated before the previous one completed).*/
	OIPF_VIDEOBROADCAST_ERRORSTATE_CHANNEL_SWITCH_INTERRUPTED = 6,
	/*!channel cannot be changed, because it is currently being recorded.*/
	OIPF_VIDEOBROADCAST_ERRORSTATE_CHANNEL_RECORD_IN_PROGRESS = 7,
	/*!cannot resolve URI of referenced IP channel.*/
	OIPF_VIDEOBROADCAST_ERRORSTATE_CANNOT_RESOLVE_URI = 8,
	/*!insufficient bandwidth.*/
	OIPF_VIDEOBROADCAST_ERRORSTATE_INSUFFICIENT_BANDWIDTH = 9,
	/*!channel cannot be changed by nextChannel()/prevChannel() methods because the OITF does not maintain a favourites or channel list.*/
	OIPF_VIDEOBROADCAST_ERRORSTATE_NO_LIST = 10,
	/*!insufficient resources are available to present the given channel (e.g. a lack of available codec resources).*/
	OIPF_VIDEOBROADCAST_ERRORSTATE_INSUFFICIENT_RESOURCES = 11,
	/*!specified channel not found in transport stream.*/
	OIPF_VIDEOBROADCAST_ERRORSTATE_CHANNEL_NOT_FOUND_IN_TS = 12,
	/*!unidentified error.*/
	OIPF_VIDEOBROADCAST_ERRORSTATE_UNIDENTIFIED = 100,
	/*!no error, resulting in "undefined" on the JavaScript side */
	OIPF_VIDEOBROADCAST_ERRORSTATE_NONE = 1000
} OIPFVideoBroadCastErrorStateEnum;

/*! Origin for the seek operation as defined in 7.13.2.1 of [OIPF]
*/
typedef enum OIPFVideoBroadcastSeekOriginEnum_  {
	OIPF_VIDEOBROADCAST_POSITION_START = 0,
	OIPF_VIDEOBROADCAST_POSITION_CURRENT,
	OIPF_VIDEOBROADCAST_POSITION_END
} OIPFVideoBroadcastSeekOriginEnum;

/*! Values for the recording state property as defined in 7.13.2.2 of [OIPF] */
typedef enum OIPFVideoBroadcastRecordingStateEnum_  {
	OIPF_VIDEOBROADCAST_RECORDING_UNREALIZED = 0,
	OIPF_VIDEOBROADCAST_RECORDING_NEWLY_SCHEDULED = 1,
	OIPF_VIDEOBROADCAST_RECORDING_ABOUT_TO_START = 2,
	OIPF_VIDEOBROADCAST_RECORDING_ACQUIRING_RESOURCES = 3,
	OIPF_VIDEOBROADCAST_RECORDING_HAS_STARTED = 4,
	OIPF_VIDEOBROADCAST_RECORDING_UPDATED = 5,
	OIPF_VIDEOBROADCAST_RECORDING_COMPLETED = 6,
	OIPF_VIDEOBROADCAST_TIMESHIFT_ACQUIRING_RESOURCES = 10,
	OIPF_VIDEOBROADCAST_TIMESHIFT_MODE_HAS_STARTED = 11
} OIPFVideoBroadcastRecordingStateEnum;

/*! Values for the recording error property of the recording event as defined in 7.13.2.4.1 of [OIPF]
These are used as arguments to the Event Injection function for generating a recording event. 

\see OIPFVideoBroadcast_GenerateRecordingEvent
*/
typedef enum OIPFVideoBroadcastRecordingErrorEnum_ {
	OIPF_VIDEOBROADCAST_RECORDING_ERROR_RESOURCE_LIMITATION = 0,
	OIPF_VIDEOBROADCAST_RECORDING_ERROR_INSUFFICIENT_STORAGE = 1,
	OIPF_VIDEOBROADCAST_RECORDING_ERROR_TUNER_CONFLICT = 2,
	OIPF_VIDEOBROADCAST_RECORDING_ERROR_DRM_RESTRICTIONS = 3,
	OIPF_VIDEOBROADCAST_RECORDING_ERROR_STOPPED_UNKNOWN = 4,
	OIPF_VIDEOBROADCAST_TIMESHIFT_ERROR_RESOURCE_LIMITATION = 10,
	OIPF_VIDEOBROADCAST_TIMESHIFT_ERROR_DRM_RESTRICTIONS = 11,
	OIPF_VIDEOBROADCAST_TIMESHIFT_ERROR_STOPPED_UNKNOWN = 12,
	OIPF_VIDEOBROADCAST_RECORDING_ERROR_UNDEFINED = 100
} OIPFVideoBroadcastRecordingErrorEnum;

/*! Identifier for a requested property of a Channel
\see OIPFChannel_GetPropertyForCCIDPeer
*/
typedef enum OIPFChannelPropertyEnum_ {
	CHANNEL_PROPERTY_CHANNELTYPE = 0,
	CHANNEL_PROPERTY_DSD,
	CHANNEL_PROPERTY_NAME,
	CHANNEL_PROPERTY_ONID,
	CHANNEL_PROPERTY_SID,
	CHANNEL_PROPERTY_TSID
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	,
	CHANNEL_PROPERTY_NID
#endif
} OIPFChannelPropertyEnum;

/*! Out value data structure for retrieving the properties of a Channel
\see OIPFChannel_GetPropertyForCCIDPeer
*/
typedef union uTOIPFChannelProperty_ {
	slim_int fChannelType;
	OIPFString fDsd;
	OIPFString fName;
	slim_int fOnId;
	slim_int fSid;
	slim_int fTsid;
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	slim_int fNid;
#endif
} uTOIPFChannelProperty;

/*! Two way data exchange structure for retrieving the properties of a Channel
\see OIPFChannel_GetPropertyForCCIDPeer
*/
typedef struct TOIPFChannelProperty_ {
	OIPFChannelPropertyEnum fPropertyType;
	uTOIPFChannelProperty fPropertyValue;
} TOIPFChannelProperty;


/*! @}
\addtogroup oipfAvControl
@{
*/

/*! Playstates for the AV Control object as defined in 5.7.1f of [CEA-2014-A] */
typedef enum{
	OIPF_AVCONTROL_PLAYSTATE_STOPPED = 0,
	OIPF_AVCONTROL_PLAYSTATE_PLAYING = 1,
	OIPF_AVCONTROL_PLAYSTATE_PAUSED = 2,
	OIPF_AVCONTROL_PLAYSTATE_CONNECTING = 3,
	OIPF_AVCONTROL_PLAYSTATE_BUFFERING = 4,	
	OIPF_AVCONTROL_PLAYSTATE_FINISHED = 5,		
	OIPF_AVCONTROL_PLAYSTATE_ERROR = 6
} OIPFAVControlPlayStateEnum;

/*! Error codes for the AV Control object as defined in 5.7.1f of [CEA-2014-A] and Annex B "Changes to Section 5.7" of [OIPF] */
typedef enum {
	OIPF_AVCONTROL_ERROR_AVFORMATNOTSUPPORTED = 0, 
	OIPF_AVCONTROL_ERROR_CANNOTCONNECT_OR_CONNECTIONLOST = 1,
	OIPF_AVCONTROL_ERROR_UNIDENTIFIED = 2,
	OIPF_AVCONTROL_ERROR_INSUFFICIENT_RESOURCES = 3,
	OIPF_AVCONTROL_ERROR_CONTENT_CORRUPT_OR_INVALID = 4,
	OIPF_AVCONTROL_ERROR_CONTENT_NOT_AVAILABLE = 5,
	OIPF_AVCONTROL_ERROR_CONTENT_NOT_AVAILABLE_AT_POSITION = 6,
	OIPF_AVCONTROL_ERROR_NONE = 1000
} OIPFAVControlErrorEnum;

/*! @}
*/

typedef enum OIPFConfigurationRecordPolicyEnum_ {
	OIPF_CONFIGURATION_RECORD_POLICY_NO,			/*!<Indicates a recording management policy where no recordings are to be deleted.*/
	OIPF_CONFIGURATION_RECORD_POLICY_DEL_WATCH,				/*!<Indicates a recording management policy where only watched recordings MAY be deleted.*/
	OIPF_CONFIGURATION_RECORD_POLICY_DEL_OLDER				/*!<Indicates a recording management policy where only recordings older than the specified threshold (given by the pvrSaveDays and pvrSaveEpisodes properties) MAY be deleted.*/
} OIPFConfigurationRecordPolicyEnum;


typedef enum OIPFConfigurationParentalControlEnum_ {
	OIPF_CONFIGURATION_PARENTAL_CONTROL_PIN_CORRECT,			/*!<The PIN is correct.*/
	OIPF_CONFIGURATION_PARENTAL_CONTROL_PIN_INCORRECT,				/*!<The PIN is incorrect.*/
	OIPF_CONFIGURATION_PARENTAL_CONTROL_PIN_LOCKED				/*!<PIN entry is locked because an invalid PIN has been entered too many times.*/
} OIPFConfigurationParentalControlEnum;


/*!
\addtogroup OIPFApplicationManagerPeer
@{
*/

/*! The application manager informs the platform about progress of applications via
OIPFAppMgr_notifyApplicationPeer. 
It also notifies the platform if no application is running (e.g. so the platform can use it's build-in EPG) or none is visible.
This enum type is used to inform about the next event for a single application. 
*/
typedef enum OIPFAppMgrNotificationEnum_ {
	OIPF_APPMGR_NOTIFY_APP_CREATE,			/*!< Application is about to be created. */
	OIPF_APPMGR_NOTIFY_APP_DESTROY,			/*!< Application is about to be destroyed. */
	OIPF_APPMGR_NOTIFY_APP_SHOW,			/*!< Application is about to be shown. */
	OIPF_APPMGR_NOTIFY_APP_HIDE,			/*!< Application is about to be hidden. */
	OIPF_APPMGR_NOTIFY_APP_ACTIVATEINPUT,	/*!< Application is about to be activated. */
	OIPF_APPMGR_NOTIFY_APP_DEACTIVATEINPUT,	/*!< Application is about to be deactivated. */
	OIPF_APPMGR_NOTIFY_NO_VISIBLE_APP,		/*!< None of the applications is visible */
	OIPF_APPMGR_NOTIFY_NO_APP,				/*!< No application is currently running */
	OIPF_APPMGR_NOTIFY_NO_APPLOADED_MISSINGBROADBAND				/*!< No application was prepared for launching because of missing broadband connection */
#ifdef STB_PATCHES_228
	,
	OIPF_APPMGR_NOTIFY_NO_APPLOADED_SERVERERROR	/*!< No application is launched because the (web)server returned a error, for example 404, only available if STB_PATCHES_228 is active */
#endif
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	,
	/*!< No application was prepared for launching because of missing broadband connection, there should be no information presented to client becouse of/about this error.
	Introduced because the terminal shall not display an error message for the applications which were either launched as autostart (e.g. following a channel selection or AIT update)
	or which were launched by another application.*/
	OIPF_APPMGR_NOTIFY_NO_APPLOADED_MISSINGBROADBAND_INVISIBLE 
#ifdef STB_PATCHES_228
	,
	/*!< No application is launched because the (web)server returned a error, for example 404, only available if STB_PATCHES_228 is active, there should be no information presented to client becouse of/about this error 
	Introduced because the terminal shall not display an error message for the applications which were either launched as autostart (e.g. following a channel selection or AIT update)
	or which were launched by another application.*/
	OIPF_APPMGR_NOTIFY_NO_APPLOADED_SERVERERROR_INVISIBLE 
#endif

#endif
} OIPFAppMgrNotificationEnum;

/*!
	Information used to identify an application
 */ 
typedef struct _TOIPFApplicationInformation {
	slim_pix fApplicationPix; /*!< slim_pix of the application for which the notification is given */
	slim_char* fApplicationId; /*!< platform specific (unique) id of the application */
} TOIPFApplicationInformation;

/*!
	Contains information about the target of the notification sent to the platform. It is used to identify
	for example which application has been hidden.
 */
typedef union _uTOIPFPeerNotificationTarget {
	TOIPFApplicationInformation fApplicationInformation; /*!< Application related information */
	slim_int fDummy; /*!< place holder for future use */
} uTOIPFPeerNotificationTarget;

/*!@}*/


/*!
\addtogroup oipfParentalControl
@{
*/

/*!
Identifier for the requested property of a ParentalRating. 
Corresponds to 7.9.4.1 of [OIPF].
\see OIPFParentalRating_GetPropertyForIDPeer
 */
typedef enum OIPFParentalRatingPropertyEnum_ {
	PARENTALRATING_PROPERTY_SCHEME = 0,
	PARENTALRATING_PROPERTY_VALUE,
	PARENTALRATING_PROPERTY_NAME,
	PARENTALRATING_PROPERTY_LABELS,
	PARENTALRATING_PROPERTY_REGION
} OIPFParentalRatingPropertyEnum;

/*! Out value structure for retrieving properties of a ParentalRating. 
Corresponds to 7.9.4.1 of [OIPF].
\see OIPFParentalRating_GetPropertyForIDPeer
*/
typedef union uTOIPFParentalRatingProperty_ {
	OIPFString fName;   /*!< The case-insensitive string representation of the parental rating value for the respective rating scheme denoted by property scheme*/
	OIPFString fScheme;	/*!< Unique case-insensitive name identifying the parental rating guidance scheme to which this parental rating value refers*/
	slim_int   fValue;	/*!< The parental rating value represented as an index into the set of values defined as part 
						of the ParentalRatingScheme identified through property "scheme", cmp. 7.9.4.1 of OIPF. 
						So, in this case, the position of this parental rating in the fValues property of the matching TOIPFParentalRatingScheme (i.e. fScheme of this parental rating matching the fName of the rating scheme), starting from 0.
						*/
	slim_int   fLabels; /*!< The labels property represents a set of parental advisory flags that may provide additional information about the rating*/
	OIPFString fRegion; /*!< The region to which the parental rating value applies as case-insensitive alpha-2 region code as defined in ISO 3166-1, undefined if no specific region has been defined*/
} uTOIPFParentalRatingProperty; 

/*! Two way data exchange structure for retrieving properties of a ParentalRating.
Corresponds to 7.9.4.1 of [OIPF].
\see OIPFParentalRating_GetPropertyForIDPeer
*/
typedef struct TOIPFParentalRatingProperty_ {
	OIPFParentalRatingPropertyEnum fPropertyType;
	uTOIPFParentalRatingProperty fPropertyValue;
} TOIPFParentalRatingProperty;

/*! 
Identifier for the requested property of a ParentalRatingScheme
\see OIPFParentalRatingScheme_GetPropertyForNamePeer, especially for how to handle retrieving the threshold property.
*/
typedef enum OIPFParentalRatingSchemePropertyEnum_ {
	PARENTALRATINGSCHEME_PROPERTY_LENGTH = 0,
	PARENTALRATINGSCHEME_PROPERTY_THRESHOLD_PARENTALRATINGID
} OIPFParentalRatingSchemePropertyEnum;

/*! Out value structure for retrieving properties of a ParentalRatingScheme
\see OIPFParentalRatingScheme_GetPropertyForNamePeer
*/
typedef union uTOIPFParentalRatingSchemeProperty_ {
	slim_int fLength;			/*!< Placeholder for the length property of a ParentalRatingScheme */
	OIPFString fThresholdParentalRatingId;	/*!< Placeholder for the threshold property of a ParentalRatingScheme */
} uTOIPFParentalRatingSchemeProperty;

/*! Two way data exchange structure for retrieving the properties of a ParentalRatingScheme
\see OIPFParentalRatingScheme_GetPropertyForNamePeer
*/
typedef struct TOIPFParentalRatingSchemeProperty_ {
	OIPFParentalRatingSchemePropertyEnum fPropertyType;
	uTOIPFParentalRatingSchemeProperty fPropertyValue;
} TOIPFParentalRatingSchemeProperty;

/*! Identifier for the requested information for realizing the function calls of a ParentalRatingScheme item. 

\see OIPFParentalRatingScheme_GetValueByKeyForNamePeer
*/
typedef enum OIPFParentalRatingSchemeItemPropertyEnum_ {
	PARENTALRATINGSCHEMEITEM_ITEM_BYINDEX = 0,
	PARENTALRATINGSCHEMEITEM_ICONURI_BYINDEX,
	PARENTALRATINGSCHEMEITEM_INDEXOFRATINGVALUE
} OIPFParentalRatingSchemeItemPropertyEnum;

/*! Out value data structure for retrieving function call results of a ParentalRatingScheme item.
Corresponds to 7.9.2.2 of [OIPF]

\see  OIPFParentalRatingScheme_GetValueByKeyForNamePeer
*/
typedef union uTOIPFParentalRatingSchemeItemOutProperty_ {
	OIPFString fIconURI;			/*!< Placeholder for iconURI out value when retrieved through \ref OIPFParentalRatingScheme_GetValueByKeyForNamePeer */
	slim_int fIndexOf;			/*!< Placeholder for indexOf out value when retrieved through \ref OIPFParentalRatingScheme_GetValueByKeyForNamePeer */
	OIPFString fItem;	/*!<  Placeholder for fItem out value when retrieved through \ref OIPFParentalRatingScheme_GetValueByKeyForNamePeer */
} uTOIPFParentalRatingSchemeItemOutProperty;

/*! In value data structure for retrieving function call results of a ParentalRatingScheme item.
Corresponds to 7.9.2.2 of [OIPF]

\see  OIPFParentalRatingScheme_GetValueByKeyForNamePeer
*/
typedef union uTOIPFParentalRatingSchemeItemInProperty_ {
	slim_int fIndex;			/*!< Placeholder for the index argument used in item() or iconUri() calls to ParentalRatingScheme */
	slim_char* fRatingValue;	/*!< Placeholder for the rating value string  argument used in indexOf() calls to ParentalRatingScheme */
} uTOIPFParentalRatingSchemeItemInProperty;

/*! Two way data exchange structure for retrieving function call results of a ParentalRatingScheme item.
Corresponds to 7.9.2.2 of [OIPF]

\see  OIPFParentalRatingScheme_GetValueByKeyForNamePeer
*/
typedef struct TOIPFParentalRatingSchemeItemProperty_ {
	OIPFParentalRatingSchemeItemPropertyEnum fPropertyType;
	uTOIPFParentalRatingSchemeItemOutProperty fPropertyOutValue;
	uTOIPFParentalRatingSchemeItemInProperty fPropertyInValue;
} TOIPFParentalRatingSchemeItemProperty;


/*!@}*/

/*! Locale information as requested through OIPFConfiguration_GetLocaleInfoPeer
*/
typedef struct TOIPFLocaleInfo_ {
	OIPFString fPreferredAudioLanguage;  /*!< ISO 639 language code */
	OIPFString fPreferredSubtitleLanguage; /*!< ISO 639 language code */
	OIPFString fCountryId; /*!< ISO-3166 three character country code identifying the country in which the receiver is deployed. */
} TOIPFLocaleInfo;

/*!
\addtogroup videoBroadcast
@{
*/

/*! Identifier for the requested property of a Programme
\see OIPFProgramme_GetPropertyForIDPeer 
*/
typedef enum OIPFProgrammePropertyEnum_ {
	PROGRAMME_PROPERTY_NAME = 0, /*!< name */
	PROGRAMME_PROPERTY_DESCRIPTION, /*!< description */
	PROGRAMME_PROPERTY_STARTTIME, /*!< start time */
	PROGRAMME_PROPERTY_DURATION, /*!< duration */
	PROGRAMME_PROPERTY_CHANNELID, /*!< channel id */
	PROGRAMME_PROPERTY_PARENTALRATINGCOLLECTIONID /*!< associated parental ratings, see \ref OIPFProgramme_GetPropertyForIDPeer for details */
} OIPFProgrammePropertyEnum;

/*! Out Value data structure for retrieving the properties of a Programme
\see OIPFProgramme_GetPropertyForIDPeer 
*/
typedef union uTOIPFProgrammeProperty_ {
	OIPFString fName; /*!< name */
	OIPFString fDescription; /*!< description */
	slim_int fStartTime; /*!< seconds since the epoch, midnight 1/1/1970 */
	slim_int fDuration; /*!< duration in seconds */
	OIPFString fChannelID; /*!< channeld ID, either ccid or ipBroadcastID */
	OIPFString fParentalRatingCollectionId; /*! identifier of the collection of parental ratings for this programme*/
} uTOIPFProgrammeProperty;

/*! Two way data exchange structure for retrieving the properties of a Programme
\see OIPFProgramme_GetPropertyForIDPeer 
*/
typedef struct TOIPFProgrammeProperty_ {
	OIPFProgrammePropertyEnum fPropertyType; /*! indicates the requested property, one of OIPFProgrammePropertyEnum */
	uTOIPFProgrammeProperty fPropertyValue; /*! placeholder for the requested value, to be filled by the platform */
} TOIPFProgrammeProperty;

/*!@}*/

#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
/*!
\addtogroup oipf/searchManager
@{
*/
/*! Identifier for the requested property of a MetadataSearch
\see OIPFMetadataSearch_GetPropertyForIDPeer
\see OIPFMetadataSearch_SetPropertyForIDPeer
*/
typedef enum OIPFMetadataSearchPropertyEnum_ {
	METADATASEARCH_PROPERTY_SEARCHTARGET = 0, /*!< searchTarget */
	METADATASEARCH_PROPERTY_QUERY, /*!< query */
	METADATASEARCH_PROPERTY_RESULT /*result*/

} OIPFMetadataSearchPropertyEnum;

/*! Out Value data structure for retrieving the properties of a MetadataSearch
\see OIPFMetadataSearch_GetPropertyForIDPeer 
\see OIPFMetadataSearch_SetPropertyForIDPeer
*/
typedef union uTOIPFMetadataSearchProperty_ {
	slim_int  fSearchTarget; /*!< searchTarget */
	slim_int  fid; /*!< query */
} uTOIPFMetadataSearchProperty;

/*! Two way data exchange structure for retrieving the properties of a MetadataSearch
\see OIPFMetadataSearch_GetPropertyForIDPeer 
\see OIPFMetadataSearch_SetPropertyForIDPeer
*/
typedef struct TOIPFMetadataSearchProperty_ {
	OIPFMetadataSearchPropertyEnum fPropertyType; /*! indicates the requested property, one of OIPFMetadataSearchPropertyEnum */
	uTOIPFMetadataSearchProperty fPropertyValue; /*! placeholder for the requested value, to be filled by the platform */
} TOIPFMetadataSearchProperty;

/*! Identifier for the requested property of a Query
\see OIPFQuery_GetPropertyForIDPeer
*/
typedef enum OIPFQueryPropertyEnum_ {
	QUERY_PROPERTY_FIELD = 0, /*!< field */
	QUERY_PROPERTY_COMPARISION, /*!< comparison */
	QUERY_PROPERTY_VALUE /*value*/
		
} OIPFQueryPropertyEnum;

/*! Out Value data structure for retrieving the properties of a Query
\see OIPFQuery_GetPropertyForIDPeer 
*/
typedef union uTOIPFQueryProperty_ {
	OIPFString  ffield; /*!< field */
	slim_int  fcomparision; /*!< comparison */
	OIPFString  fvalue; /*!< value */
} uTOIPFQueryProperty;

/*! Two way data exchange structure for retrieving the properties of a Query
\see OIPFQuery_GetPropertyForIDPeer 
*/
typedef struct TOIPFQueryProperty_ {
	OIPFQueryPropertyEnum fPropertyType; /*! indicates the requested property, one of OIPFQueryPropertyEnum */
	uTOIPFQueryProperty fPropertyValue; /*! placeholder for the requested value, to be filled by the platform */
} TOIPFQueryProperty;

/*! Identifier for the requested property of a SearchResults
\see OIPFSearchResults_GetPropertyForIDPeer
*/
typedef enum OIPFSearchResultsPropertyEnum_ {
	SEARCHRESULTS_PROPERTY_LENGTH = 0, /*!< length */
	SEARCHRESULTS_PROPERTY_OFFSET, /*!< offset */
	SEARCHRESULTS_PROPERTY_TOTALSIZE /*totalSize*/
		
} OIPFSearchResultsPropertyEnum;

/*! Out Value data structure for retrieving the properties of a SearchResults
\see OIPFSearchResults_GetPropertyForIDPeer 
*/
typedef union uTOIPFSearchResultsProperty_ {
	slim_int  flength; /*!< length */
	slim_int  foffset; /*!< offset */
	slim_int  ftotalSize; /*!< totalsize */
} uTOIPFSearchResultsProperty;

/*! Two way data exchange structure for retrieving the properties of a SearchResults
\see OIPFSearchResults_GetPropertyForIDPeer 
*/
typedef struct TOIPFSearchResultsProperty_ {
	OIPFSearchResultsPropertyEnum fPropertyType; /*! indicates the requested property, one of OIPFSearchResultsPropertyEnum */
	uTOIPFSearchResultsProperty fPropertyValue; /*! placeholder for the requested value, to be filled by the platform */
} TOIPFSearchResultsProperty;

/*! Identifier for the requested property of a MetadataSearchEvent
\see OIPFMetadataSearchEvent_GetPropertyForIDPeer
*/
typedef enum OIPFMetadataSearchEventPropertyEnum_ {
	METADATASEARCHEVENT_PROPERTY_ID = 0, /*!< id */
	METADATASEARCHEVENT_PROPERTY_STATE /*!< state */	
} OIPFMetadataSearchEventPropertyEnum;

/*! Out Value data structure for retrieving the properties of a MetadataSearchEvent
\see OIPFMetadataSearchEvent_GetPropertyForIDPeer 
*/
typedef union uTOIPFMetadataSearchEventProperty_ {
	slim_int  fid; /*!< id */
	slim_int  fstate; /*!< state */
} uTOIPFMetadataSearchEventProperty;

/*! Two way data exchange structure for retrieving the properties of a MetadataSearchEvent
\see OIPFMetadataSearchEvent_GetPropertyForIDPeer 
*/
typedef struct TOIPFMetadataSearchEventProperty_ {
	OIPFMetadataSearchEventPropertyEnum fPropertyType; /*! indicates the requested property, one of OIPFMetadataSearchEventPropertyEnum */
	uTOIPFMetadataSearchEventProperty fPropertyValue; /*! placeholder for the requested value, to be filled by the platform */
} TOIPFMetadataSearchEventProperty;

/*! Identifier for the requested property of a MetadataUpdateEvent
\see OIPFMetadataUpdateEvent_GetPropertyForIDPeer
*/
typedef enum OIPFMetadataUpdateEventPropertyEnum_ {
	METADATAUPDATEEVENT_PROPERTY_ACTION = 0, /*!< action */
	METADATAUPDATEEVENT_PROPERTY_INFO, /*!< info */	
	METADATAUPDATEEVENT_PROPERTY_OBJECT, /*!< object */	
} OIPFMetadataUpdateEventPropertyEnum;

enum MetadataUpdateEventObjectType
{
	METADATAUPDATEEVENT_OBJECT_NULL, /*NULL*/
	METADATAUPDATEEVENT_OBJECT_CHANNEL,/*Channel*/
	METADATAUPDATEEVENT_OBJECT_PROGRAMME,/*Programme*/
};
typedef struct TOIPFMetadataUpdateEventObject_
{
	slim_int ftype; /*type of object, see MetadataUpdateEventObjectType*/
	OIPFString fid; /*channel or programme id*/
	
}TOIPFMetadataUpdateEventObject;
/*! Out Value data structure for retrieving the properties of a MetadataUpdateEvent
\see OIPFMetadataSearchEvent_GetPropertyForIDPeer 
*/
typedef union uTOIPFMetadataUpdateEventProperty_ {
	slim_int  finfo; /*!< info */
	slim_int  faction; /*!< action */
	TOIPFMetadataUpdateEventObject fobject; /*!< value */
} uTOIPFMetadataUpdateEventProperty;

/*! Two way data exchange structure for retrieving the properties of a MetadataUpdateEvent
\see OIPFMetadataUpdateEvent_GetPropertyForIDPeer 
*/
typedef struct TOIPFMetadataUpdateEventProperty_ {
	OIPFMetadataUpdateEventPropertyEnum fPropertyType; /*! indicates the requested property, one of OIPFMetadataUpdateEventPropertyEnum */
	uTOIPFMetadataUpdateEventProperty fPropertyValue; /*! placeholder for the requested value, to be filled by the platform */
} TOIPFMetadataUpdateEventProperty;
/*!@}*/
#endif

/* @cond FUTURE_IMPLEMENTATION*/
/*
 Application information
 */
typedef struct _HbbTVApplicationInfo {
		slim_int	fDummy;				/*!place holder*/	
} HbbTVApplicationInfo;
/* @endcond*/
/*!
\addtogroup oipfDownload
@{
*/


/*!
Download domain definition
*/
typedef enum OIPFDownloadDomainEnum_ {
	/*!
	The download is added if and only if it was initiated from the FQDN of the calling document. 
	If the application has the permission permission_downloadmanager (see section 10.1.4), only
	downloads initiated by the calling application shall be added.
	*/
	OIPF_DOWNLOAD_DOMAIN_TRUE,  
	/*!
	The download is added if and only if it was not initiated from the FQDN of the calling document.
	If the application does not have the permission permission_downloadmanager_all (see section 10.1.4), the OITF
	SHALL return an empty collection.
	*/
	OIPF_DOWNLOAD_DOMAIN_FALSE, 
	/*!
	The download is added regardless of the domain that the download was initiated from, 
	If the application has the permission permission_downloadmanager (see section 10.1.4), only
	downloads initiated by the calling application shall be added.
	If the application has the permission permission_downloadmanager_samedomain (see section 10.1.4),
	only downloads initiated by applications from the same FQDN shall be added.
	*/
	OIPF_DOWNLOAD_DOMAIN_UNDEFINED
} OIPFDownloadDomainEnum;


/*! Download State as defined in 7.4.4.1 of [OIPF]
*/
typedef enum OIPFDownloadStateEnum_ {
	OIPF_DOWNLOAD_STATE_COMPLETED = 0x1, /*!< completed */
	OIPF_DOWNLOAD_STATE_PROGRESS = 0x2, /*!< in progress */
	OIPF_DOWNLOAD_STATE_PAUSED = 0x4, /*!< paused */
	OIPF_DOWNLOAD_STATE_FAILED = 0x8, /*!< failed */
	OIPF_DOWNLOAD_STATE_QUEUED = 0x10, /*!< queued */
	OIPF_DOWNLOAD_STATE_STALLED = 0x20 /*!< stalled */
} OIPFDownloadStateEnum;

/*! Download State Change reason as in 7.4.3.2 of [OIPF]
*/
typedef enum OIPFDownloadReasonEnum_ {
	OIPF_DOWNLOAD_REASON_STORAGE_FULL = 0,
	OIPF_DOWNLOAD_REASON_CANNOT_BE_DOWNLOADED = 1,
	OIPF_DOWNLOAD_REASON_NO_LONGER_AVAILABLE = 2,
	OIPF_DOWNLOAD_REASON_BAD_CHECKSUM_OR_LENGTH = 3,
	OIPF_DOWNLOAD_REASON_OTHER = 4
} OIPFDownloadReasonEnum;


/*!
Identifier for the property requested for a Download object. 
\see OIPFDownload_GetPropertyForIDPeer
*/
typedef enum OIPFDownloadPropertyEnum_ {
	DOWNLOAD_PROPERTY_TOTALSIZE = 0,
	DOWNLOAD_PROPERTY_STATE,
	DOWNLOAD_PROPERTY_AMOUNTDOWNLOADED,
	DOWNLOAD_PROPERTY_NAME,
	DOWNLOAD_PROPERTY_STARTTIME,
	DOWNLOAD_PROPERTY_TIMEELAPSED,
	DOWNLOAD_PROPERTY_TIMEREMAINING,
	DOWNLOAD_PROPERTY_TRANSFERTYPE,
	DOWNLOAD_PROPERTY_ORIGINSITE,
	DOWNLOAD_PROPERTY_ORIGINSITENAME,
	DOWNLOAD_PROPERTY_CONTENTID,
	DOWNLOAD_PROPERTY_CONTENTURL,
	DOWNLOAD_PROPERTY_DESCRIPTION,
	DOWNLOAD_PROPERTY_ICONURL,
	DOWNLOAD_PROPERTY_PARENTALRATINGS,
	DOWNLOAD_PROPERTY_NUM_DRMCONTROLINFO
} OIPFDownloadPropertyEnum;

/*! Out value data structure for retrieving the properties of a Download object.
\see OIPFDownload_GetPropertyForIDPeer . Accessing the DRMControlInfoCollection property of download
is handled separately. 
*/
typedef union uTOIPFDownloadProperty_ {
	slim_int fTotalSize; /*!< The total size (in bytes) of the download*/
	OIPFDownloadStateEnum fState; /*!< The current state of the download*/
	slim_int fAmountDownloaded; /*!< The amount of data that has been downloaded returned in bytes*/
	OIPFString fName; /*!< The name of the download or undefined if this information is not present*/
	OIPFString fContentURL; /*!< The URL the content is being fetched from*/
	OIPFString fDescription; /*!< A description of the download or undefined if this information is not present*/
	OIPFString fParentalRatings; /*!<  collection of parental ratings for this download */
	slim_time fStartTime; /*!< start time of download*/
	slim_int fTimeElapsed; /*!<The time (in seconds) that has elapsed since the download of the item was started*/
	slim_int fTimeRemaining; /*!<The estimated time remaining (in seconds) for the download to complete*/
	OIPFString fTransferType; /*!<value of property 'TransferType' of the selected \<ContentURL\>.*/
	OIPFString fOriginSite; /*!<the URL of the site that initiated the download*/
	OIPFString fOriginSiteName; /*!<value of element \<OriginSiteName\>, or undefined if this information is not present*/
	OIPFString fContentID; /*!<A unique identification of the content item relative to originSite*/
	OIPFString fIconURL; /*!<The URL of an image that provides a visual representation of the item that is being downloaded*/
	slim_int fNumDrmControlInfo; /*!< the number of items in the drmControl property, DrmControlInfo information will be retrieved through \ref OIPFDownload_GetDrmControlInformationForIndexPeer */
} uTOIPFDownloadProperty;

/*! Two-way data exchange structure for retrieving the properties of a Download
\see OIPFDownload_GetPropertyForIDPeer
*/
typedef struct TOIPFDownloadProperty_ {
	OIPFDownloadPropertyEnum fPropertyType;
	uTOIPFDownloadProperty fPropertyValue;
} TOIPFDownloadProperty;

/*! Structure to retrieve DRMControlInformation information, according to 7.4.6 [OIPF],
see also \ref OIPFDownload_GetPropertyForIDPeer and \ref OIPFDownload_GetDrmControlInformationForIndexPeer for
information on how this information is retrieved from a download.
*/
typedef struct TOIPFDRMControlInfo_ {
	OIPFString fDrmType;
	OIPFString fDrmContentID;
	OIPFString fRightsIssuerURL;
	OIPFString fSilentRightsURL;
	OIPFString fPreviewRightsURL;
	OIPFString fDrmPrivateData;
	slim_bool  fDoNotRecord;
	slim_bool  fDoNotTimeshift;
} TOIPFDRMControlInfo;

/*! Representation of the DiscInfo according to [OIPF] 7.16.4 
*/
typedef union uTOIPFDiscInfo_ {
	slim_int fFree; /*! The space (in megabytes) available on the storage device for recordings. */
	slim_int fTotal; /*! The total capacity (in megabytes) of the storage device. */
	slim_int fReserved; /*! The space (in megabytes) reserved for scheduled or ongoing recordings and downloads. */
} uTOIPFDiscInfo;

typedef enum OIPFDiscInfoPropertyEnum_ {
	DISCINFO_PROPERTY_FREE = 0,
	DISCINFO_PROPERTY_TOTAL,
	DISCINFO_PROPERTY_RESERVED
} OIPFDiscInfoPropertyEnum;

typedef struct TOIPFDiscInfoProperty_ {
	OIPFDiscInfoPropertyEnum fPropertyType;
	uTOIPFDiscInfo fPropertyValue;
} TOIPFDiscInfoProperty;

/*!
@}
*/




/*! \addtogroup oipfTypes
@{
*/

/*! Identifier for a requested property of a DrmControlInformation object
\see OIPFDrmControlInformation_GetPropertyForCCIDPeer
*/
typedef enum OIPFDrmControlInformationPropertyEnum_ {
	DRMCONTROLINFORMATION_PROPERTY_DRMTYPE = 0,
	DRMCONTROLINFORMATION_PROPERTY_DRMCONTENTID,
	DRMCONTROLINFORMATION_PROPERTY_RIGHTSISSUERURL,
	DRMCONTROLINFORMATION_PROPERTY_SILENTRIGHTSURL,
	DRMCONTROLINFORMATION_PROPERTY_PREVIEWRIGHTSURL,
	DRMCONTROLINFORMATION_PROPERTY_DRMPRIVATEDATA,
	DRMCONTROLINFORMATION_PROPERTY_DONOTRECORD,
	DRMCONTROLINFORMATION_PROPERTY_DONOTTIMESHIFT
} OIPFDrmControlInformationPropertyEnum;

#if 0
/*! Out value data structure for retrieving the properties of a DrmControlInformation object
\see OIPFDrmControlInformation_GetPropertyForCCIDPeer
*/
typedef union uTOIPFDrmControlInformationProperty_ {
	OIPFString fDrmType;
	OIPFString fDrmContentId;
	OIPFString fRightsIssuerUrl;
	OIPFString fSilentRightsUrl;
	OIPFString fPreviewRightsUrl;
	OIPFString fDrmPrivateData;
	slim_bool fDoNotRecord;
	slim_bool fDoNotTimeShift;
} uTOIPFDrmControlInformationProperty;;

/*! Two way data exchange structure for retrieving the properties of a DrmControlInformation object
\see OIPFChannel_GetPropertyForCCIDPeer
*/
typedef struct TOIPFDrmControlInformationProperty_ {
	OIPFDrmControlInformationPropertyEnum fPropertyType;
	uTOIPFDrmControlInformationProperty fPropertyValue;
} TOIPFDrmControlInformationProperty;

#endif /* 0 */


/*!
AV Component type
*/
typedef enum OIPFComponentTypeEnum_ {
	OIPF_COMPONENT_TYPE_VIDEO,		/*!< component is a video component*/
	OIPF_COMPONENT_TYPE_AUDIO,		/*!< component is an audio component*/
	OIPF_COMPONENT_TYPE_SUBTITLE	/*!< component is a subtitle component*/
} OIPFComponentTypeEnum;

/*! Identifier for a requested property of an AV Component
\see OIPFVideoBroadcast_GetPropertyForAVComponentIDPeer
\see OIPFAVControl_GetPropertyForAVComponentIDPeer
*/
typedef enum OIPFAVComponentPropertyEnum_ {
	AVCOMPONENT_PROPERTY_TYPE = 0,
		AVCOMPONENT_PROPERTY_AUDIOCHANNELS,
		AVCOMPONENT_PROPERTY_ENCODING,
		AVCOMPONENT_PROPERTY_ENCRYPTED,
		AVCOMPONENT_PROPERTY_ASPECTRATIO,
		AVCOMPONENT_PROPERTY_AUDIODESCRIPTION,
		AVCOMPONENT_PROPERTY_HEARINGIMPAIRED,
		AVCOMPONENT_PROPERTY_LANGUAGE
} OIPFAVComponentPropertyEnum;

/*! Out value data structure for retrieving the properties of an AV Component
\see OIPFVideoBroadcast_GetPropertyForAVComponentIDPeer
\see OIPFAVControl_GetPropertyForAVComponentIDPeer
*/
typedef union uTOIPFAVComponentProperty_ {
	OIPFComponentTypeEnum fType; 
	slim_int fAudioChannels; 
	OIPFString fEncoding; 
	slim_bool fEncrypted; 
	slim_double fAspectRatio; 
	OIPFString fLanguage; 
	slim_bool fAudioDescription;
	slim_bool fHearingImpaired;	
} uTOIPFAVComponentProperty;

/*! Two way data exchange structure for retrieving the properties of an AV Component
\see OIPFVideoBroadcast_GetPropertyForAVComponentIDPeer
\see OIPFAVControl_GetPropertyForAVComponentIDPeer
*/
typedef struct TOIPFAVComponentProperty_ {
	OIPFAVComponentPropertyEnum fPropertyType;
	uTOIPFAVComponentProperty fPropertyValue;
} TOIPFAVComponentProperty;

typedef enum OIPFChannelIDEnum_ {
	CHANNEL_ID_ANALOG = 0,
	CHANNEL_ID_DVB_C = 10,
	CHANNEL_ID_DVB_S = 11,
	CHANNEL_ID_DVB_T = 12,
	CHANNEL_ID_DVB_SI_DIRECT = 13,
	CHANNEL_ID_DVB_C2 = 14,
	CHANNEL_ID_DVB_S2 = 15,
	CHANNEL_ID_DVB_T2 = 16,
	CHANNEL_ID_ISDB_C = 20,
	CHANNEL_ID_ISDB_S = 21,
	CHANNEL_ID_ISDB_T = 22,
	CHANNEL_ID_ATSC_T = 30,
	CHANNEL_ID_IPTV_SDS = 40,
	CHANNEL_ID_IPTV_URI = 41
} OIPFChannelIDEnum;

typedef enum OIPFChannelTypeEnum_ {
	CHANNEL_TYPE_TV = 0,
	CHANNEL_TYPE_RADIO = 1,
	CHANNEL_TYPE_OTHER = 2
} OIPFChannelTypeEnum;


/*!
Result codes used for \ref OIPFDRMAgent_GenerateDRMMessageResult
*/
typedef enum OIPFDRMMessageResultEnum_ {
	DRM_MESSAGERESULT_SUCCESSFUL = 0,
	DRM_MESSAGERESULT_UNKNOWN_ERROR = 1,
	DRM_MESSAGERESULT_CANNOT_PROCESS = 2,
	DRM_MESSAGERESULT_UNKNOWN_MIMETYPE = 3,
	DRM_MESSAGERESULT_USER_CONSENT_NEEDED =4
} OIPFDRMMessageResultEnum;


/*!
Content Purchase Event IDs used in \ref OIPFDRMAgent_GenerateContentPurchase
*/
typedef enum OIPFDRMCPEventIDEnum_ {
	DRM_CPEVENT_SESSION_OPENED_SUCCESSFULLY = 0,
	DRM_CPEVENT_SESSION_CLOSED = 1,
	DRM_CPEVENT_CA_SYSTEM_UNAVAILABLE = 2,
	DRM_CPEVENT_NEW_CA_SYSTEM_AVAILABLE = 3
} OIPFDRMCPeventIDEnum;


/*! Result of sending a content purchase message to the platform. 
Corresponds to the result codes as defined in the \ref OIPFDRMAgent_SendContentPurchaseMessagePeer function, 8.2.3.2 of [OIPF].
*/
typedef enum OIPFDRMCPResultEnum_ {
	DRM_CPRESULT_SUCCESS = 0,
	DRM_CPRESULT_INVALID_CA_SYSTEM = 1,
	DRM_CPRESULT_SESSION_NOT_READY = 2,
	DRM_CPRESULT_PROTOCOL_NOT_SUPPORTED = 3
} OIPFDRMCPResultEnum;

/*! Key sets.
Corresponds to the constants of KeySet class, 7.2.5.1 of [OIPF].
*/
typedef enum OIPFKeySetConstantEnum_ {
	OIPF_KEYSET_RED = 0x00000001,
	OIPF_KEYSET_GREEN = 0x00000002,
	OIPF_KEYSET_YELLOW = 0x00000004,
	OIPF_KEYSET_BLUE = 0x00000008,
	OIPF_KEYSET_NAVIGATION = 0x00000010,
	OIPF_KEYSET_VCR = 0x00000020,
	OIPF_KEYSET_SCROLL = 0x00000040,
	OIPF_KEYSET_INFO = 0x00000080,
	OIPF_KEYSET_NUMERIC = 0x00000100,
	OIPF_KEYSET_ALPHA = 0x00000200,
	OIPF_KEYSET_OTHER = 0x00000400
} OIPFKeySetConstantEnum;

/*@}*/


#ifdef __cplusplus
}
#endif /* __cplusplus */


#endif /* _OIPFPEER_TYPES_H_ */
