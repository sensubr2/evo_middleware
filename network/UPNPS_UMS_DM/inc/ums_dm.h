/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    UPNP
*  Task/Module Name    :    ums_client
*  File Name           :    ums_dm.h
*  Author              :    Suresh Gani
*  Originated          :
                       :
*
********************************************************************************
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.34  $$Author:   Suresh Gani  $$Date:   Nov 23 2011 17:22:20  $
*
*******************************************************************************/
#ifndef UMS_DM_INC
#define UMS_DM_INC

#define ARRAY_SIZE(array) (sizeof (array) / sizeof (array[0]))

/* constants used by UMS CLIENT */
#define MAX_CDS_PROP_ATTR_NAME_LENGTH      (50)

/** Maximum length of a UMS_FMT_FormatUint32 string formatted */
#define STR_FORMATTED_UINT_STORAGE      (10 + 1)

/* String literal derived type for UMS_CLIENT */
#define UMS_CLIENT_String uint8_t*

/* Macro to define UMS_CLIENT props and attributes */
#define D(x)        ((UMS_CLIENT_String)(x))

#define UMS_DM_PLUGIN_CONFIG_FILE_PATH   "/NDS/upnp/ums_cds_container_config.xml"

#define UMS_DM_TRANSCODING_URI_PARSER_BUFFER_LENGTH     64 /* CAUTION: This is used for temporary buffers in function local variables */


/* CQ:01709606 */
#define UMS_DM_SOAP_E_ACTION_SUCCESS    (0)
#define UMS_DM_SOAP_E_INVALID_ACTION    (401)
#define UMS_DM_SOAP_E_INVALID_ARGS      (402)
#define UMS_DM_SOAP_E_ACTION_FAILED     (501)
#define UMS_DM_SOAP_E_INVALID_ARG_VALUE (600)

/* UMS Container IDs */
/* Note: Max allowed is containers is 16. Because,
    (UMS_CDS_Container_Props structure)
    uint16_t enabled :  2 Bytes -> 16 bits
                                         -> Support upto 16 containers clients

    Bit field:  XXXX XXXX   XXXX XXXX
                 0000  0000    0000  0001   : Root Container Mask bit ID
                 0000  0000    0000  0010   : PVR Container Mask bit ID
                 0000  0000    0000  0100   : EPG Container Mask bit ID
                 0000  0000    0000  1000   : TUNER Container Mask bit ID
                 0000  0000    0001  0000   : HN container Mask bit
                 -
                 -
                 1000  0000    0000  0000   : <NEW> Container Mask bit ID  */
#define UMS_DM_ROOT_BMASK    (0x0001) /* CQ 1482892 */
#define UMS_DM_PVR_BMASK     (0x0002)
#define UMS_DM_EPG_BMASK     (0x0004)
#define UMS_DM_TUNER_BMASK   (0x0008)
#define UMS_DM_HN_BMASK      (0x0010)


#define UMS_DM_ROOT_STR      ((uint8_t *) ("/"))
#define UMS_DM_PVR_STR       ((uint8_t *) ("PVR"))
#define UMS_DM_EPG_STR       ((uint8_t *) ("EPG"))
#define UMS_DM_TUNER_STR     ((uint8_t *) ("TUNER"))
#define UMS_DM_HN_STR        ((uint8_t *) ("HN"))

/** Maximum length of a printf string formatted with %u */
#define UMS_DM_STR_FORMATTED_UINT_STORAGE      (10 + 1)

/* Transcoding profile configuration related defines. */
/*
 * Following string lengths are made multiples of word.
 * Just to keep the calculations simple.
 * Please verify these lengths whenever changes are made in
 * forming these strings.
 */
#define UMS_DM_TRANSCODER_PROFILE_NAME_MAX_LENGTH       (128)
#define UMS_DM_TRANSCODER_DLNA_ORG_PN_MAX_LENGTH        (64)
#define UMS_DM_TRANSCODING_CONF_URI_PREFIX_MAX_LENGTH   (16)

/* structure which defines all sub-properties of a CDS property */
struct UMS_CDS_Container_Props
{
    uint8_t *property_name;       /**< property name used for for container. */
    uint8_t *attribute;                 /**< property attribute */
    uint16_t sortable;                  /**< indicates whether property is sortable **/
    uint16_t searchable;              /**< indicates whether property is searchable */
    uint16_t multivalued;             /**< indicates whether property is multivalued */
    uint16_t enabled;                   /**< Container/Plugin clients supporting this feature */
    uint32_t ums_property_id;     /**< ums property id */
};

typedef enum _container_id
{
    EPG_CONT_ID_INDEX = 0,  /* Should start with index ZERO only */
    PVR_CONT_ID_INDEX,
    TUNER_CONT_ID_INDEX,
    NUMBER_OF_CONTAINERS
} UMS_DM_CONTAINER_ID;


/* CDS Properties */
typedef enum _ums_client_gproperty_table_index
{
    PROP_INDEX_UNDEF,
    PROP_INDEX_TITLE,                           /* dc:title */
    PROP_INDEX_CLASS,                           /* upnp:class */
    PROP_INDEX_DESCRIPTION,                     /* dc:description */
    PROP_INDEX_CHANNEL_ID,                      /* upnp:channelID */
    PROP_INDEX_CHANNEL_ID_TYPE,                 /* upnp:channelID@type*/
    PROP_INDEX_PROGRAM_ID,                      /* upnp:programID */
    PROP_INDEX_PROGRAM_ID_TYPE,                 /* upnp:programID@type*/
    PROP_INDEX_SERIES_ID,                       /* upnp:seriesID */
    PROP_INDEX_SERIES_ID_TYPE,                  /* upnp:seriesID@type*/
    PROP_INDEX_RATING,                          /* upnp:rating */
    PROP_INDEX_RATING_TYPE,                     /* upnp:rating@type*/
    PROP_INDEX_LONG_DESCRIPTION,                /* upnp:longDescription */
    PROP_INDEX_CHANNEL_NR,                      /* upnp:channelNr */
    PROP_INDEX_CHANNEL_NAME,                    /* upnp:channelName */
    PROP_INDEX_SERVICE_PROVIDER,                /* upnp:serviceProvider */
    PROP_INDEX_ICON,                            /* upnp:icon */
    PROP_INDEX_PRICE,                           /* upnp:price */
    PROP_INDEX_PRICE_CURRENCY,                  /* upnp:price@currency */
    PROP_INDEX_PAY_PERVIEW,                     /* upnp:payPerView */
    PROP_INDEX_EPISODE_NUMBER,                  /* upnp:episodeNumber */
    PROP_INDEX_ACTOR,                           /* upnp:actor */
    PROP_INDEX_DIRECTOR,                        /* upnp:director */
    PROP_INDEX_SRS_REC_SCHD_ID,                 /* upnp:srsRecordScheduleID */
    PROP_INDEX_SRS_REC_TASK_ID,                 /* upnp:srsRecordTaskID */
    PROP_INDEX_STORAGE_TOTAL,                   /* upnp:storageTotal */
    PROP_INDEX_STORAGE_USED,                    /* upnp:storageUsed */
    PROP_INDEX_STORAGE_FREE,                    /* upnp:storageFree */
    PROP_INDEX_STORAGE_MAX_PARTITION,           /* upnp:storageMaxPartition */
    PROP_INDEX_STORAGE_MEDIUM,                  /* upnp:storageMedium */
    PROP_INDEX_RECORDABLE,                      /* upnp:recordable */
    PROP_INDEX_REC_START_DATE_TIME,             /* upnp:recordedStartDateTime */
    PROP_INDEX_REC_DURATION,                    /* upnp:recordedDuration */
    PROP_INDEX_SCHD_START_TIME,                 /* upnp:scheduledStartTime */
    PROP_INDEX_SCHD_END_TIME,                   /* upnp:scheduledEndTime */
    PROP_INDEX_SCHD_DURATION,                   /* upnp:scheduledDuration */
    PROP_INDEX_RES,                             /* res */
    PROP_INDEX_RES_ID,                          /* res@id */
    PROP_INDEX_RES_DURATION,                    /* res@duration */
    PROP_INDEX_RES_PROTOCOL_INFO,               /* res@protocolinfo*/
    PROP_INDEX_RES_SIZE,                        /* res@size */
    PROP_INDEX_RES_BITRATE,                     /* res@bitrate */
    PROP_INDEX_RES_RESOLUTION,                  /* res@resolution */
    PROP_INDEX_RES_SAMPLE_FREQ,                 /* res@sampleFrequency */
    PROP_INDEX_RES_USAGE_INFO,                  /* res@usageInfo */
    PROP_INDEX_GENRE,                           /* vx:X_genre */
    PROP_INDEX_GENRE_EXTENDED,                  /* vx:X_genre@extended */
    PROP_INDEX_SFLAGS,                          /* vx:X_serviceFlags */
    PROP_INDEX_SFLAGS_PREFERRED_CA,             /* vx:X_serviceFlags@preferredCA */
    PROP_INDEX_SFLAGS_HAS_CA,                   /* vx:X_serviceFlags@hasCA */
    PROP_INDEX_SFLAGS_PIN_PROTECTED,            /* vx:X_serviceFlags@pinProtected */
    PROP_INDEX_SFLAGS_PIN_PROTECTED_AT_NIGHT,   /* vx:X_serviceFlags@pinProtectedAtNight */
    PROP_INDEX_SFLAGS_MANUALLY_ADDED,           /* vx:X_serviceFlags@manuallyAdded */
    PROP_INDEX_SFLAGS_IN_BOUQUET,               /* vx:X_serviceFlags@inBouquet */
    PROP_INDEX_SFLAGS_HIDDEN_FROM_GUIDE,        /* vx:X_serviceFlags@hiddenFromGuide */
    PROP_INDEX_SFLAGS_IS_SUBSCRIBED,            /* vx:X_serviceFlags@isSubscribed */
    PROP_INDEX_FLAGS,                           /* vx:X_flags */
    PROP_INDEX_FLAGS_HAS_FOREIGN_SUBTITLES,     /* vx:X_flags@hasForeignSubtitles */
    PROP_INDEX_FLAGS_HAS_HOH_SUBTITLES,         /* vx:X_flags@hasHoHSubtitles */
    PROP_INDEX_FLAGS_SD,                        /* vx:X_flags@sd */
    PROP_INDEX_FLAGS_HD,                        /* vx:X_flags@hd */
    PROP_INDEX_FLAGS_UHD,                       /* vx:X_flags@uhd */
    PROP_INDEX_FLAGS_UHD_HDR10,                 /* vx:X_flags@uhdHdr10 */
    PROP_INDEX_FLAGS_UHD_HDR10_PLUS,            /* vx:X_flags@uhdHdr10Plus */
    PROP_INDEX_FLAGS_UHD_HLG,                   /* vx:X_flags@uhdHlg */
    PROP_INDEX_FLGAS_HAS_AUDIO_DESC,            /* vx:X_flags@hasAudioDesc */
    PROP_INDEX_FLAGS_WIDESCREEN,                /* vx:X_flags@widescreen */
    PROP_INDEX_FLAGS_COPY_PROTECTED,            /* vx:X_flags@copyProtected */
    PROP_INDEX_FLAGS_IS_LINKED,                 /* vx:X_flags@isLinked */
    PROP_INDEX_FLAGS_DOLBY_DIGITAL,             /* vx:X_flags@dolbyDigital */
    PROP_INDEX_FLAGS_ALLOW_ANALOG_TAPING,       /* vx:X_flags@allowAnalogTaping */
    PROP_INDEX_FLAGS_NEW_SHOW,                  /* vx:X_flags@newShow */
    PROP_INDEX_FLAGS_CURRENT_SERIES,            /* vx:X_flags@currentSeries */
    PROP_INDEX_FLAGS_IPPV,                      /* vx:X_flags@ippv */
    PROP_INDEX_FLAGS_OPPV,                      /* vx:X_flags@oppv */
    PROP_INDEX_FLAGS_SPECIAL_EVENT,             /* vx:X_flags@specialEvent */
    PROP_INDEX_FLAGS_IS_PARENT,                 /* vx:X_flags@isParent */
    PROP_INDEX_FLAGS_IS_CHILD,                  /* vx:X_flags@isChild */
    PROP_INDEX_FLAGS_IS_TRACKABLE,              /* vx:X_flags@isTrackable */
    PROP_INDEX_FLAGS_HAS_RERUNS,                /* vx:X_flags@hasReruns */
    PROP_INDEX_FLAGS_RENTABLE,                  /* vx:X_flags@rentable */
    PROP_INDEX_FLAGS_IS_ADULT,                  /* vx:X_flags@isAdult */
    PROP_INDEX_FLAGS_IS_3D,                     /* vx:X_flags@is3D */
    PROP_INDEX_FLAGS_IS_HEP_PURCHASED,          /* vx:X_flags@hep_purchased */
    PROP_INDEX_FLAGS_IS_SUBSCRIPTION,           /* vx:X_flags@subscription */
    PROP_INDEX_FLAGS_IS_CLEAR,                  /* vx:X_flags@clear */
    PROP_INDEX_FLAGS_IS_STREAMABLE,             /* vx:X_flags@Streamable*/
    PROP_INDEX_FLAGS_IS_SIDELOADABLE,           /* vx:X_flags@Sideloadable*/
    PROP_INDEX_REC_STATUS,                      /* vx:X_recStatus */
    PROP_INDEX_REC_CONTENT_STATUS,              /* vx:X_recStatus@contentStatus */
    PROP_INDEX_REC_FAILED,                      /* vx:X_recStatus@failed */
    PROP_INDEX_REC_EXCEPTION,                   /* vx:X_recStatus@exception */
    PROP_INDEX_REC_STATE,                       /* vx:X_recStatus@recState */
    PROP_INDEX_PURCHASE_PACKET,                 /* vx:X_PurchasePacket */
    PROP_INDEX_PURCHASE_PACKET_VALID,           /* vx:X_PurchasePacket@Valid */
    PROP_INDEX_REMINDER_STATUS,                 /* vx:X_reminderStatus */
    PROP_INDEX_REMINDER_STATUS_IS_VCR_TIMER,    /* vx:X_reminderStatus@isVcrTimer */
    PROP_INDEX_BOOKING_TIME,                    /* vx:X_bookingTime */
    PROP_INDEX_BOOKING_TYPE,                    /* vx:X_bookingType */
    PROP_INDEX_BOOKING_DISK_QUOTA_NAME,         /* vx:X_bookingDiskQuotaName */
    PROP_INDEX_BOOKED_AS_OPPVR,                 /* vx:X_bookedAsOPPV */
    PROP_INDEX_BOOKING_ACTIVE,                  /* vx:X_bookingActive */
    PROP_INDEX_BOOKING_KEEP,                    /* vx:X_bookingKeep */
    PROP_INDEX_BOOKING_LOCK,                    /* vx:X_bookingLock */
    PROP_INDEX_BOOKING_SOURCE,                  /* vx:X_bookingSource */
    PROP_INDEX_BOOKING_TIME_OFFSET,             /* vx:X_bookingTimeOffset */
    PROP_INDEX_PUSH_EXPIRY_START,               /* vx:X_pushExpiryStart */
    PROP_INDEX_PUSH_EXPIRY_END,                 /* vx:X_pushExpiryEnd */
    PROP_INDEX_PUSH_LOCATOR,                    /* vx:X_pushLocator */
    PROP_INDEX_PUSH_PUBLISH_TIME,               /* vx:X_pushPublishTime */
    PROP_INDEX_LAST_PLAYBACK_POS,               /* vx:X_lastPlaybackPosition */
    PROP_INDEX_FAV_CHANNEL_NUMBER,              /* vx:X_favChannelNr */
    PROP_INDEX_OWNING_CMS,                      /* vx:X_owningCMS */
    PROP_INDEX_SERVICE_TYPE,                    /* vx:X_serviceType */
    PROP_INDEX_CGMSA,                           /* vx:X_cgmsa */
    PROP_INDEX_NR_AUDIO_STREAMS,                /* vx:X_nrAudioStreams */
    PROP_INDEX_PRE_BUY_WINDOW,                  /* vx:X_preBuyWindow */
    PROP_INDEX_POST_BUY_WINDOW,                 /* vx:X_postBuyWindow */
    PROP_INDEX_TELEPHONE_CODE,                  /* vx:X_telephoneCode */
    PROP_INDEX_AUDIO_TYPE,                      /* vx:X_audioType */
    PROP_INDEX_PARENT_SERV_LOCATOR,             /* vx:X_parentServiceLocator */
    PROP_INDEX_MARKETING_MSG,                   /* vx:X_marketingMsg */
    PROP_INDEX_BASE_TYPE,                       /* vx:X_baseType */
    PROP_INDEX_GUARD_START_DURATION,            /* vx:X_guardStartDur */
    PROP_INDEX_GUARD_END_DURATION,              /* vx:X_guardEndDur */
    PROP_INDEX_EXTENSION_START_DURATION,        /* vx:X_extensionStartDur */
    PROP_INDEX_CANONICAL_NAME,                  /* vx:X_canonicalName */
    PROP_INDEX_IS_SERIES_LINKED,                /* vx:X_isSeriesLinked */
    PROP_INDEX_IS_VIEWED,                       /* vx:X_isViewed */
    PROP_INDEX_PDL_DOWNLOAD_STATUS,             /* vx:X_pdlDownloadStatus */
    PROP_INDEX_PDL_PLAYBACK_AVAILABLE,          /* vx:X_pdlPlaybackAvailable */
    PROP_INDEX_PIC_CDS_OBJECT_ID,               /* vx:X_picCDSObjectID */
    PROP_INDEX_SEASON_NUMBER,                   /* vx:X_seasonNumber */
    PROP_INDEX_SERVICE_LOGO,                    /* vx:X_serviceLogo */
    PROP_INDEX_SYSTEM_SHAREABLE,                /* vx:X_systemShareable */
    PROP_INDEX_CONTENT_FLAGS,                   /* vx:X_ContentFlags */
    PROP_INDEX_FINAL_EXPIRY_DATE,               /* vx:X_FinalExpiryDate */
    PROP_INDEX_FECM_ID,                         /* vx:X_FECMID */
    PROP_INDEX_IS_PLAYING,                      /* vx:X_isPlaying */
    PROP_INDEX_IS_COLLAPSED,                    /* vx:X_isCollapsed */
    PROP_INDEX_SIGNUP_ID,                       /* vx:X_SignupID */
    PROP_INDEX_IS_FULLY_VIEWED,                 /* vx:X_isFullyViewed */
    PROP_INDEX_EPG_INFO_BITS,                   /* vx:X_EpgInfoBits */
    PROP_INDEX_CONTENT_SRC_URL,                 /* vx:X_ContentSourceURL */
    PROP_INDEX_UCRID,                           /* vx:X_UCRID */
    PROP_INDEX_XTV_ASSET_ID,                    /* vx:X_assetID */
    PROP_INDEX_GROUP_PROG_ID,                   /* vx:X_groupID */
    PROP_INDEX_PDL_CONTENT_TYPE,                /* vx:X_PDLContentType */
    PROP_INDEX_DISK_ESTIMATED_SIZE,             /* vx:X_DiskEstimatedSize */
    PROP_INDEX_SERIES_TITLE,                    /* upnp:seriesTitle */
    PROP_INDEX_MAX_ENTITLEMENT_DATE,            /* vx:X_MED */
    PROP_INDEX_IPVOD_EXPIRY_TIME,               /* vx:X_IPVODExpiryTime */
    PROP_INDEX_OPPV_CODE,                       /* vx:X_OPPVCode */
    PROP_INDEX_SIGNUP_BOOKING_SAVE,             /* vx:X_SignupBookingSave */
    PROP_INDEX_PDL_DOWNLOAD_END_TIME,           /* vx:X_pdlDownloadCompletionTime */
    /* Media Aggregator start */
    PROP_INDEX_ALBUM_ART_URI,                   /* upnp:albumArtURI*/
    PROP_INDEX_UPNP_GENRE,                      /* upnp:genre */
    /* Media Aggregator end  */
    PROP_INDEX_PDL_DOWNLOADED_SIZE,             /* vx:X_pdlDownloadedSize */
    PROP_INDEX_PDL_LIST_POSITION,               /* vx:X_pdlListPosition */
    PROP_INDEX_PDL_RESUME_ORDER,                /* vx:X_pdlResumeOrder */
    PROP_INDEX_PDL_SESSION_STATE,               /* vx:X_pdlSessionState */
    PROP_INDEX_PDL_SUSPEND_REASON,              /* vx:X_pdlSuspendReason */
    PROP_INDEX_EXPIRATION_TIME,                 /* vx:X_expirationTime *//*CQ1479441*/
    PROP_INDEX_GROUP_TYPE,                      /* vx:X_groupType *//*CQ1479441*/
    PROP_INDEX_PDL_CATALOGUE_ID,                    /* vx:X_pdlCatalogueID *//*CQ1739035*/
    PROP_INDEX_OFFER_ID,                       /* vx:X_offerId */
    PROP_INDEX_REPORTED_VIEWED,             /* vx:X_reportedViewed */
    /* Transform Properties */
    PROP_INDEX_RES_EXT,                         /* upnp:resExt */
    PROP_INDEX_RES_EXT_ID,                      /* upnp:resExt@id */
    PROP_INDEX_TRANSCODING_PROFILES,            /* vx:X_transcodingProfiles */
    PROP_INDEX_TRANSFORM_INFO,                  /* vx:X_transformInfo */
    PROP_INDEX_TRANSFORM_INFO_TFM_PERCENTAGE,   /* vx:X_transformInfo@transformPercentage */
    PROP_INDEX_TRANSFORM_INFO_LIST_POSITION,    /* vx:X_transformInfo@listPosition */
    PROP_INDEX_TRANSFORM_INFO_CONTENT_STATUS,   /* vx:X_transformInfo@contentStatus */
    PROP_INDEX_TRANSFORM_INFO_TASK_ID,          /* vx:X_transformInfo@transformTaskID */
    PROP_INDEX_TRANSFORM_INFO_TASK_STATE,       /*vx:X_transformInfo@transformTaskState*/
    PROP_INDEX_TRANSFORM_INFO_PROGRESS_MSG,     /*vx:X_transformInfo@progressMessage*/
    PROP_INDEX_TRANSFORM_INFO_BOOKING_STATUS,   /* vx:X_transformInfo@BookingStatus */
    PROP_INDEX_PVR_MODE_STATUS,                 /* vx:X_NDS_PVRMode */
    PROP_INDEX_XTV_PHY_ASSET_ID,                /* vx:X_XtvPhyAssetId */
    PROP_INDEX_MAX_VALUE
} UMS_DM_PROPERTY_TABLE_INDEX;

/* Transcoder profile information: Read from Core */
typedef struct ums_dm_transcoder_profile
{
    ULONG    profile_id;        /* Profile id */
    UBYTE    profile_name[UMS_DM_TRANSCODER_PROFILE_NAME_MAX_LENGTH];   /* Profile name string: Formed by CORE */
    UBYTE    dlna_org_pn[UMS_DM_TRANSCODER_DLNA_ORG_PN_MAX_LENGTH];     /* DLNA ORG Profile Name: Formed by CORE */
    ULONG    profile_name_len;  /* Length of profile name length */
    ULONG    sample_frequency;  /* Transcoder Audio encoder's output sample frequency */
    ULONG    output_max_bit_rate; /* Transcoder output maximum bit rate in bits per sec */
    TRANSCODER_PROF_BIT_RATE                output_bit_rate_control; /* Transcoder output bit rate control */
    TRANSCODER_PROFILIE_DIMENSION           vid_resolution; /* Transcoder video encoder's output resolution */
    TRANSCODER_PROF_DISPLAY_ASPECT_RATIO    aspect_ratio;   /* Transcode Vide Encoder Aspect ratio  */
    TRANSCODER_PROF_VIDEO_FRAME_RATE        video_frame_rate; /*Transcode Vide Encoder  Frame Rate */
    TRANSCODER_PROF_MUXER_CONTAINER_TYPE    container_type; /* Transcoder output container type */
    TRANSCODER_PROF_VIDEO_ENCODING_FORMAT   video_format;   /* Transcoder video encoder's output format */
    TRANSCODER_PROF_AUDIO_ENCODING_FORMAT   audio_format;   /* Transcoder audio encoder's output format */

}UMS_DM_TRANSCODER_PROFILE;

/* Content streaming related configuration */
typedef struct ums_dm_content_streaming_config
{
    UBYTE   uri_prefix[UMS_DM_TRANSCODING_CONF_URI_PREFIX_MAX_LENGTH];
    ULONG   port_no;

}UMS_DM_CONTENT_STREAMING_CONFIG;

/* Content transfer related configuration */
typedef struct ums_dm_content_transfer_config
{
    UBYTE   uri_prefix[UMS_DM_TRANSCODING_CONF_URI_PREFIX_MAX_LENGTH];
    ULONG   port_no;

}UMS_DM_CONTENT_TRANSFER_CONFIG;

/* Content live streaming related configuration */
typedef struct ums_dm_content_live_streaming_config
{
    UBYTE   uri_prefix[UMS_DM_TRANSCODING_CONF_URI_PREFIX_MAX_LENGTH];
    ULONG   port_no;

}UMS_DM_CONTENT_LIVE_STREAMING_CONFIG;

/* Transcoder related configuration */
typedef struct ums_dm_transcoder_config
{
    USHORT  num_profiles;   /* Number of transcoding profiles */
    UMS_DM_TRANSCODER_PROFILE  *profiles;   /* transcoder profiles information */

    UMS_DM_CONTENT_STREAMING_CONFIG content_streaming;  /* Content streaming related information */
    UMS_DM_CONTENT_TRANSFER_CONFIG  content_transfer;   /* Content transfer related information */
	UMS_DM_CONTENT_LIVE_STREAMING_CONFIG content_live_streaming;
}UMS_DM_TRANSCODER_CONFIG;


typedef STATUS (*UMS_DM_PARSE_URI)(UBYTE *uri,
                                    UMS_DM_URI_EXTRACT *extract);

typedef STATUS (*UMS_DM_FEATURE_STATE_CHANGE_HANDLER)(ULONG feature,
                                                    BOOLEAN enabled);

/*********************** Function Prototypes ***************************************/
const struct UMS_CDS_Container_Props * UMS_DM_GetGlobalPropertyInstance(UMS_DM_PROPERTY_TABLE_INDEX  prop_table_index);
UMS_DM_PROPERTY_TABLE_INDEX UMS_DM_GetGlobalPropertyIndex(void *global_prop_priv);

uint32_t * UMS_DM_CDS_GetContainerIds(void);

#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)|| defined (ENABLE_LIVE_STREAMING)
UMS_DM_TRANSCODER_CONFIG* UMS_DM_GetTranscoderConfig(void);
BOOLEAN UMS_DM_IsFeatureEnabled(ULONG feature_id);
#endif /* defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) */

STATUS UMS_DM_Util_GetDvbStringFromUtf8String(UBYTE     *utf8_string,
                                              USHORT    utf8_str_length,
                                              UBYTE     **dvb_string,
                                              ULONG     *dvb_string_length);
#endif /* UMS_DM_INC */

