/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MH Core Service Layer
*  Task/Module Name    :  NAVIGATOR TOOLS
*  File Name           :  navtools.h
*  Author              :  Raghavendra Vemappa
*  Originated          :  4/12/2012
*
*  Description         :  Prototypes of the api for MH Core Navigator Tools module
*
*****************************************************************************/


#ifndef _INCLUDE_API_NAVIGATOR_TOOLS_H_DEFINED
#define _INCLUDE_API_NAVIGATOR_TOOLS_H_DEFINED

#define NAVT_MAX_CLIENTS 10

#define NAVT_INVALID_NUM   (0xFFFFFFFF)

typedef enum _navt_resp_count_type_
{
    RESP_COUNT_TOTAL,
    RESP_COUNT_NUM_RETURNED,
    RESP_COUNT_ITEM,
    RESP_COUNT_CONTAINER,
    RESP_COUNT_NONE
} NAVT_RESP_COUNT_TYPE;


typedef enum _navt_req_property_data_type_
{
    DATATYE_CHAR,
    DATATYPE_ULONG,
    DATATYPE_BOOL,
    DATATYPE_SYSTEM_STRING,
    DATATYPE_SYSTEM_LOCATOR_SERVICE,
    DATATYPE_SYSTEM_LOCATOR_PROGRAMME,
    DATATYPE_SYSTEM_LOCATOR_GENERIC_URI,
    DATATYPE_SYSTEM_TIMEDATE,
    DATATYPE_DURATION_TO_ULONG,
    DATATYPE_STRING,/*CQ1477913 : RootContainerBrowse*/
    DATATYPE_NONE
} NAVT_REQ_PROPERTY_DATA_TYPE;

typedef enum  _navt_status
{
    NAVT_STATUS_OK,
    NAVT_STATUS_NOT_OK,
    NAVT_STATUS_INVALID_PARAMS,
    NAVT_STATUS_NOT_INITIALIZED,
    NAVT_STATUS_NAV_ALREADY_INITIALIZED
}NAVT_STATUS;


typedef enum _navt_req_property_type_
{
    PARAM_TYPE_UNDEFINED,
    PARAM_TYPE_OBJECT_ID,             /* DIDL-Lite */ /* GSA.locator - including mrdvr://udn/id*/ /* DT: SYSTEM_STRING */
    PARAM_TYPE_PARENT_ID,             /* DIDL-Lite */  /* DT: SYSTEM_STRING */
    PARAM_TYPE_TITLE,                 /* Dublin Core */ /* GSA. result_name and GSA.sort_name*/ /* DT: SYSTEM_STRING */
    PARAM_TYPE_DATE,                  /* Dublin Core */
    PARAM_TYPE_CHANNEL_ID,            /* UPnP */     /* GSA. channel_locator*/ /* DT: SERVICE_LOCATOR */
    PARAM_TYPE_RATING,                /* UPnP */ /* GSA. parental_rating*/ /* DT: SYSTEM_STRING */
    PARAM_TYPE_RECORD_START_DATETIME, /* UPnP */ /* GSA. recorded_time*/ /* DT: DATATYPE_SYSTEM_TIMEDATE */
    PARAM_TYPE_DURATION,              /* DIDL-Lite */ /* GSA.duration*/ /* DT: DATATYPE_SYSTEM_TIMEDATE */
    PARAM_TYPE_RECORD_DURATION,       /* DIDL-Lite */ /* GSA. actual_duration*/ /* DT: DATATYPE_SYSTEM_TIMEDATE */
    PARAM_TYPE_THUMBNAIL_URL,         /* UPnP upnp:icon */ /* DT: SYSTEM_STRING */
    PARAM_TYPE_PDL_ASSET_ID,
    PARAM_TYPE_PDL_CATALOG_ID,
    PARAM_TYPE_PDL_GROUP_ID,
    PARAM_TYPE_PDL_CONTENT_TYPE,
    PARAM_TYPE_RES,                  /* DIDL-Lite */ /* DT: DATATYPE_SYSTEM_LOCATOR_GENERIC_URI */
    PARAM_TYPE_GENRE,                /* vx:X_genre */ /* GSA.genre*/ /* DT: DATATYPE_ULONG */
    PARAM_TYPE_SUB_GENRE,            /* vx:X_genre@extended */ /* GSA.sub_genre*/  /* DT: DATATYPE_ULONG */
    PARAM_TYPE_HD_FLAG,              /* vx:X_flags */  /* GSA. content, GSA. dvr_flag*/ /* DT: DATATYPE_BOOL */
    PARAM_TYPE_SD_FLAG,
    PARAM_TYPE_3D_FLAG,
    PARAM_TYPE_LINKED_FLAG,          /* vx:X_flags */ /* GSA.content, GSA. dvr_flag */  /* DT: DATATYPE_BOOL */
    PARAM_TYPE_IPPV_FLAG,            /* vx:X_flags */   /* GSA.content, GSA. dvr_flag*/ /* DT: DATATYPE_BOOL */
    PARAM_TYPE_OPPV_FLAG,            /* vx:X_flags */ /* GSA.content, GSA. dvr_flag */  /* DT: DATATYPE_BOOL */
    PARAM_TYPE_REC_STATUS,           /* vx:X_recStatus*/  /* GSA.record_state */
    PARAM_TYPE_CONTENT_STATUS,       /* vx:X_recStatus@contentStatus maps to XCONTENT_STATUS GSA.content_status; */ /* DT: DATATYPE_ULONG */
    PARAM_TYPE_IS_FAILED,            /* vx:X_recStatus@failed GSA.is_failed */  /* DT: DATATYPE_BOOL */
    PARAM_TYPE_RESTRICTED,           /* DIDL-Lite */  /* DT: DATATYPE_BOOL */
    PARAM_TYPE_CLASS,                /* DT: DATATYPE_SYSTEM_STRING */
    PARAM_TYPE_CHILD_COUNT,                   /* DT: DATATYPE_ULONG */
    PARAM_TYPE_SEARCHABLE,                    /* DT: DATATYPE_BOOL */
    PARAM_TYPE_DESCRIPTION,                   /* dc:description */  /* DT: DATATYPE_SYSTEM_STRING */
    PARAM_TYPE_LONG_DESCRIPTION,              /* upnp:longdescription */  /* DT: DATATYPE_SYSTEM_STRING */
    PARAM_TYPE_PROGRAM_ID,                    /* upnp:programID */ /* DT: DATATYPE_SYSTEM_LOCATOR_PROGRAMME */
    PARAM_TYPE_CHANNEL_NR,                    /* upnp:channelNr */ /* DT: DATATYPE_ULONG */
    PARAM_TYPE_CHANNEL_NAME,                  /* upnp:channelName */  /* DT: DATATYPE_SYSTEM_STRING */
    PARAM_TYPE_SCHD_START_TIME,               /* upnp:scheduledStartTime */ /* DT: DATATYPE_SYSTEM_TIMEDATE */
    PARAM_TYPE_SCHD_END_TIME,                 /* upnp:scheduledEndTime */ /* DT: DATATYPE_SYSTEM_TIMEDATE */
    PARAM_TYPE_SCHD_DURATION,                 /* upnp:scheduledDuration */ /* DT: DATATYPE_DURATION_TO_ULONG */
    PARAM_TYPE_SRS_REC_SCHD_ID,               /* upnp:srsRecordScheduleID */ /* DT: DATATYPE_SYSTEM_STRING */
    PARAM_TYPE_SRS_REC_TASK_ID,               /* upnp:srsRecordTaskID */ /* DT: DATATYPE_SYSTEM_STRING */
    PARAM_TYPE_LAST_PLAYBACK_POS,             /* vx:X_lastPlaybackPosition */  /* DT: DATATYPE_ULONG */
    PARAM_TYPE_SERVICE_TYPE,                  /* vx:X_serviceType */   /* DT: DATATYPE_ULONG */
    PARAM_TYPE_PARENT_SERV_LOCATOR,           /* vx:X_parentServiceLocator */   /* DT: DATATYPE_SYSTEM_LOCATOR_SERVICE */    
    PARAM_TYPE_SERIES_ID,                     /* upnp:seriesID */   /* DT: DATATYPE_ULONG */
    PARAM_TYPE_BASE_TYPE,                     /* vx:X_baseType */   /* DT: DATATYPE_ULONG */
    PARAM_TYPE_BOOKING_TIME,                  /* vx:X_bookingTimeOffset */  /* DT: DATATYPE_SYSTEM_TIMEDATE */
    PARAM_TYPE_BOOKING_TYPE,                  /* vx:X_bookingType */   /* DT: DATATYPE_ULONG */
    PARAM_TYPE_BOOKING_DISK_QUOTA_NAME,       /* vx:X_bookingDiskQuotaName */   /* DT: DATATYPE_ULONG */
    PARAM_TYPE_BOOKING_ACTIVE,                /* vx:X_bookingActive */   /* DT: DATATYPE_BOOL */
    PARAM_TYPE_BOOKING_KEEP,                  /* vx:X_bookingKeep */     /* DT: DATATYPE_BOOL */
    PARAM_TYPE_BOOKING_LOCK,                  /* vx:X_bookingLock */     /* DT: DATATYPE_BOOL */   
    PARAM_TYPE_EXTENSION_START_DURATION,      /* vx:X_extensionStartDur */
    PARAM_TYPE_REC_EXCEPTION,                 /* vx:X_recStatus@exception */   /* DT: DATATYPE_ULONG */
    PARAM_TYPE_REC_STATE,                     /* vx:X_recStatus@recState */    /* DT: DATATYPE_ULONG */
    PARAM_TYPE_REMINDER_STATUS,               /* vx:X_reminderStatus */    /* DT: DATATYPE_ULONG */
    PARAM_TYPE_BOOKING_SOURCE,                /* vx:X_bookingSource */
    PARAM_TYPE_CANONICAL_NAME,                /* vx:X_canonicalName */
    PARAM_TYPE_IS_SERIES_LINKED,              /* vx:X_isSeriesLinked */   /* DT: DATATYPE_BOOL */
    PARAM_TYPE_IS_VIEWED,                     /* vx:X_isViewed */         /* DT: DATATYPE_BOOL */
    PARAM_TYPE_PDL_DOWNLOAD_STATUS,           /* vx:X_pdlDownloadStatus */  /* DT: DATATYPE_ULONG */
    PARAM_TYPE_PDL_PLAYBACK_AVAILABLE,        /* vx:X_pdlPlaybackAvailable */
    PARAM_TYPE_PUSH_LOCATOR,                  /* vx:X_pushLocator */   /* OPEN discussion */
    PARAM_TYPE_REC_SHAREABLE,                 /* vx:X_recordingShareable */  /* DT: DATATYPE_BOOL */
    PARAM_TYPE_CONTENT_FLAGS,                 /* vx:X_ContentFlags */  /* currently no value is coming */
    PARAM_TYPE_FINAL_EXPIRY_DATE,             /* vx:X_FinalExpiryDate */  /* DT: DATATYPE_SYSTEM_TIMEDATE */
    PARAM_TYPE_FECM_ID,                       /* vx:X_FECMID */    /* DT: DATATYPE_ULONG */
    PARAM_TYPE_PURCHASE_PACKET,               /* vx:X_PurchasePacket@Valid */ /* DT: DT: DATATYPE_BOOL  */
    PARAM_TYPE_PURCHASE_PACKET_VALID,         /* vx:X_PurchasePacket@Valid */
    PARAM_TYPE_BOOKING_TIME_OFFSET,           /* vx:X_bookingTimeOffset */ /* DT: DATATYPE_ULONG */
    PARAM_TYPE_IS_PLAYING,                    /* vx:X_isPlaying */   /* DT: DATATYPE_BOOL */
    PARAM_TYPE_RES_SIZE,                      /* res@size */     /* DT: DATATYPE_ULONG */
    PARAM_TYPE_AUDIO_TYPE,                    /* */
    PARAM_TYPE_DISK_ESTIMATED_SIZE,           /* vx:X_DiskEstimatedSize */
    PARAM_TYPE_PAY_PERVIEW,                    /* upnp:payPerView */
    PARAM_TYPE_CONTENT_URI,
    PARAM_TYPE_IS_FULLY_VIEWED,
    PARAM_TYPE_SIGNUP_CRID_INFO,
    PARAM_TYPE_OPPV_OPCODE,
    PARAM_TYPE_OPCODEDOWNLOAD_EXCEPTION_CODE,
    PARAM_TYPE_IPVOD_EXPIRY_TIME,
    PARAM_TYPE_MED, 
    PARAM_TYPE_SERIES_TITLE,
    PARAM_TYPE_EPG_INFO_BITS,
    PARAM_TYPE_SIGNUP_ID,
    PARAM_TYPE_IS_COLLAPSED,
    PARAM_TYPE_BOOKING_SAVE,
    PARAM_TYPE_DOWNLOAD_ENDTIME,
    /* Media Aggregator start */
    PARAM_TYPE_RES_BITRATE,                 /* res@bitrate */
    PARAM_TYPE_RES_PROTOCOL_INFO,           /* res@protocolInfo */
    PARAM_TYPE_ALBUM_ART_URI,               /* upnp:albumArtURI */
    PARAM_TYPE_ACTOR,                       /* upnp:actor */
    PARAM_TYPE_DIRECTOR,                    /* upnp:director */
    /* Media Aggregator end */
    PARAM_TYPE_EXPIRATION_TIME,  /* vx:X_expirationTime */  /*ULive01505195*/
    PARAM_TYPE_DOWNLOADED_SIZE,  /* vx:X_pdlDownloadedSize*/ /*ULive01505195*/
    PARAM_TYPE_GROUP_TYPE,        /* vx_X_groupType */ /*ULive01505195*/
    PARAM_TYPE_HEP_PURCHASED,
    PARAM_TYPE_REPORTED_VIEWED,
    PARAM_TYPE_OFFER_ID,
    PARAM_TYPE_XTV_PHY_ASSET_ID             /* vx:X_XtvPhyAssetId */
}NAVT_REQ_PROPERTY_TYPE;

typedef union _navt_requested_data_types_
{
    NAVT_UBYTE   char_value;
    NAVT_ULONG  ulong_value;
    NAVT_BOOL bool_value;
    SYSTEMSTRING_Handle sys_string;
    SYSTEMLOCATOR_Handle sys_locator;
    SYSTEMTIME_TIMEDATE sys_datetime;
    NAVT_UINT64 uint64_value;
    NAVT_STRING str_value;/*CQ1477913 : RootContainerBrowse*/
}NAVT_REQUESTED_DATA_TYPES;

typedef struct prop_string
{
    NAVT_REQ_PROPERTY_TYPE prop_type;
    NAVT_UBYTE prop_string_value[64];
}PROPERTY_STRING;

/******************************************************************************
*
*  Function Name : NAVTOOLS_API_Init
*
******************************************************************************/
/*!
 *  \brief Gets the requested property of particualar object whose index is given.
 *
 *        This API is used to initialize the NAV Tools component.
 *
 *
 *  \return #NAV_STATUS_OK on successful execution.
 *  \return Other #NAV_STATUS_NOK value if an error occured in retrieving.
 *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters(property not present)
 *
 ******************************************************************************/
NAVT_STATUS NAVTOOLS_API_Init(void);


/******************************************************************************
*
*  Function Name : NAVTOOLS_API_UnInit
*
******************************************************************************/
/*!
 *  \brief Gets the requested property of particualar object whose index is given.
 *
 *        This API is used to un-initialize the NAV Tools component.
 *
 *
 *  \return #NAV_STATUS_OK on successful execution.
 *  \return Other #NAV_STATUS_NOK value if an error occured in retrieving.
 *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters(property not present)
 *
 ******************************************************************************/
NAVT_STATUS NAVTOOLS_API_UnInit(void);


/******************************************************************************
*
*  Function Name : NAVTOOLS_API_GetParameter_Index
*
******************************************************************************/
/*!
 *  \brief Gets the requested property of particualar object whose index is given.
 *
 *        This API is used to get a property value of particular object requested.
 *
 *
 *
 *  \param[in]resp_handle - handle which identifies inside xml
 *  \param[in]index - index of the object.
 *  \param[in]num_of_data - number of data values(res property may be more than 1).
 *  \param[in]property -  property requested
 *  \param[in]resp_data_type - data type of the property
 *  \param[out]data - value of the property requested
 *
 *  \return #NAV_STATUS_OK on successful execution.
 *  \return Other #NAV_STATUS_NOK value if an error occured in retrieving.
 *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters(property not present)
 *
 ******************************************************************************/

NAVT_STATUS NAVTOOLS_API_GetParameter_AtIndex
                        (NAVT_IN         NAVT_ULONG  resp_handle,
                         NAVT_IN         NAVT_ULONG  index,
                         NAVT_IN         NAVT_UINT32 num_of_data,
                         NAVT_IN         NAVT_REQ_PROPERTY_TYPE property,
                         NAVT_IN         NAVT_REQ_PROPERTY_DATA_TYPE  resp_data_type,
                         NAVT_OUT        NAVT_REQUESTED_DATA_TYPES *data);

/******************************************************************************
*
*  Function Name : NAVTOOLS_API_GetResponse_count
*
******************************************************************************/
/*!
 *  \brief Gets the value of session specific parameter.
 *
 *        This API is used to set a properties.
 *        The property can be set either locally or at the server side.
 *        Present implementation will support setting only network properties.
 *        we can use this api to set network properties like last viewed position.
 *
 *
 *  \param[in] resp_handle - handle which identifies inside xml
 *  \param[out]count -  Number of objcets returned for action(browse/search)
 *
 *  \return #NAV_STATUS_OK on successful execution.
 *  \return Other #NAV_STATUS_NOK value if an error occured in retrieving.
 *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters(property not present)
 *
 ******************************************************************************/

NAVT_STATUS NAVTOOLS_API_GetResponse_count
                        (NAVT_IN         NAVT_ULONG  resp_handle,
                         NAVT_IN         NAVT_RESP_COUNT_TYPE  req_type_count,
                         NAVT_OUT        NAVT_ULONG  *count);


 /******************************************************************************
 *
 *  Function Name : NAVTOOLS_API_DestroyRespHandle
 *
 ******************************************************************************/
 /*!
  *  \brief Destroys the xml associated with handle(frees memory).
  *
  *         This API has to be called by the browse/search appolcation after filling
  *         its structure
  *
  *  \param[in] resp_handle - handle which identifies inside xml
  *
  *  \return #NAV_STATUS_OK on successful execution.
  *  \return Other #NAV_STATUS_NOK value if an error occured.
  *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
  *
  ******************************************************************************/

 NAVT_STATUS NAVTOOLS_API_DestroyRespHandle
                         (NAVT_IN         NAVT_ULONG  resp_handle);


 /******************************************************************************
 *
 *  Function Name : NAVTOOLS_API_GetFreeSlot
 *
 ******************************************************************************/
 /*!
  *  \brief Gets the Free slot from NAVTOOLS to put xml doc.
  *
  *         This API has to be called by xml receiver(in MRDVR case Navigator)
  *
  *  \param[in_out] resp_handle - handle which identifies inside xml
  *  \param[in] SYSTEMUTIL_XML_Document_t - systemutil_xml document.
  *  \param[in] SYSTEMUTIL_CTX_Context - systemutil_context.
  *
  *  \return #NAV_STATUS_OK on successful execution.
  *  \return Other #NAV_STATUS_NOK value if an error occured.
  *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters(sys_xml/resp_handle NULL)
  *
  ******************************************************************************/

 NAVT_STATUS NAVTOOLS_API_GetFreeSlot
                         (NAVT_IN_OUT     NAVT_ULONG  *resp_handle,
                          NAVT_IN         SYSTEMUTIL_XML_Document_t  sys_xml,
                          NAVT_IN         SYSTEMUTIL_CTX_Context xml_context);


 /******************************************************************************
 *
 *  Function Name : NAVTOOLS_API_GetProperty_count
 *
 ******************************************************************************/
 /*!
  *  \brief Gets the count of property list
  *
  *
  *  \param[in_out] resp_handle - handle which identifies inside xml
  *  \param[in]index - index of the object.
  *  \param[in]property -  property requested
  *  \param[out]count -  Number of objcets returned for action(browse/search)
  *
  *  \return #NAV_STATUS_OK on successful execution.
  *  \return Other #NAV_STATUS_NOK value if an error occured.
  *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters(sys_xml/resp_handle NULL)
  *
  ******************************************************************************/
 NAVT_STATUS NAVTOOLS_API_GetProperty_count (NAVT_IN         NAVT_ULONG  resp_handle,
                                             NAVT_IN         NAVT_ULONG  index,
                                             NAVT_IN         NAVT_REQ_PROPERTY_TYPE property,
                                             NAVT_OUT        NAVT_ULONG  *count);

#endif /*_INCLUDE_API_NAVIGATOR_TOOLS_H_DEFINED*/

