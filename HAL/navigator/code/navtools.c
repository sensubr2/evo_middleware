/*****************************************************************************
 *  Copyright (c) 2009  : NDS Limited
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        : Navigator
 *  Task/Module Name    : Navigator Tools module
 *  File Name           :    navtools.c
 *  Author              :   Raghavendra Vemappa
 *  Originated          :
 *
 *  Description         : This File contains the implementation of the navigator
 *                        tools
 *
 *                      :
 ******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e760 -e726 -e607*/
/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <stdlib.h>

/*General  Include */
#include "ucos.h"
/*#include "upnp.h"*/
/*#include "type.h"
#include "xtvtypes.h"
*/
#include "systemutil_xml.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "navt_port.h"
#include "navtools.h"
/*API Include*/
#include "apitype.h"
#include "apixdbg.h"
#include "api_cmm.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726 +e607*/

#ifndef MW_SERVICES_LOG_BUFFER_LENGTH
#define MW_SERVICES_LOG_BUFFER_LENGTH   (256)
#endif

#define NAV_STRCPY(X,Y)     strcpy((char *)(X), (const char *)(Y))

#define NAV_STRNCPY(X, Y, LEN)  strncpy((char *)(X), (const char *)(Y), (size_t)(LEN))

/*#define NAV_STRCMP(X,Y)     strcmp((const char *)(X), (const char *)(Y))*/

#define NAV_STRLEN(X)       strlen((const char *)(X))

/*#define NAV_STRDUP(X)       strdup((const char *)(X))*/

OS_EVENT *global_list_sem;

typedef struct _navt_clients_mapper
{
    NAVT_BOOL   in_use;
    NAVT_ULONG  handle;
    NAVT_ULONG  number_returned;
    NAVT_ULONG  container_count;
    NAVT_ULONG  item_count;
    SYSTEMUTIL_XML_NodeList_t item_list;
    SYSTEMUTIL_XML_NodeList_t container_list;
    SYSTEMUTIL_XML_Document_t result_obj_domtree;
    SYSTEMUTIL_XML_Document_t  system_xml;
    SYSTEMUTIL_CTX_Context xml_ctx;
}NAVT_CLIENTS_MAPPER;

NAVT_CLIENTS_MAPPER g_clients[NAVT_MAX_CLIENTS];

typedef struct resp_count_handler
{
    NAVT_RESP_COUNT_TYPE resp_count_type;
    NAVT_STATUS (* resp_handler)(NAVT_ULONG  resp_handle, NAVT_ULONG  *count);
}RESP_COUNT_HANDLER;

typedef struct _data_type_handler
{
    NAVT_REQ_PROPERTY_DATA_TYPE data_type;
    NAVT_STATUS (* data_type_handler)(NAVT_BYTE *string, NAVT_REQUESTED_DATA_TYPES  *out);
}DATA_TYPE_HANDLER;


NAVT_STATUS get_total_count
(NAVT_IN         NAVT_ULONG  resp_handle,
 NAVT_OUT        NAVT_ULONG  *count);

NAVT_STATUS get_num_returned
(NAVT_IN         NAVT_ULONG  resp_handle,
 NAVT_OUT        NAVT_ULONG  *count);

NAVT_STATUS get_item_count
(NAVT_IN         NAVT_ULONG  resp_handle,
 NAVT_OUT        NAVT_ULONG  *count);

NAVT_STATUS get_container_count
(NAVT_IN         NAVT_ULONG  resp_handle,
 NAVT_OUT        NAVT_ULONG  *count);

NAVT_STATUS convert_to_char
(NAVT_IN         NAVT_BYTE *string,
 NAVT_OUT        NAVT_REQUESTED_DATA_TYPES  *out);

NAVT_STATUS convert_to_ulong
(NAVT_IN         NAVT_BYTE *string,
 NAVT_OUT        NAVT_REQUESTED_DATA_TYPES  *out);

NAVT_STATUS convert_to_bool
(NAVT_IN         NAVT_BYTE *string,
 NAVT_OUT        NAVT_REQUESTED_DATA_TYPES  *out);

NAVT_STATUS convert_to_sysstring
(NAVT_IN         NAVT_BYTE *string,
 NAVT_OUT        NAVT_REQUESTED_DATA_TYPES  *out);

NAVT_STATUS convert_to_svcsyslocator
(NAVT_IN         NAVT_BYTE *string,
 NAVT_OUT        NAVT_REQUESTED_DATA_TYPES  *out);

NAVT_STATUS convert_to_pgmsyslocator
(NAVT_IN         NAVT_BYTE *string,
 NAVT_OUT        NAVT_REQUESTED_DATA_TYPES  *out);

NAVT_STATUS convert_to_genurisyslocator
(NAVT_IN         NAVT_BYTE *string,
 NAVT_OUT        NAVT_REQUESTED_DATA_TYPES  *out);

NAVT_STATUS convert_to_sysdatetime
(NAVT_IN         NAVT_BYTE *string,
 NAVT_OUT        NAVT_REQUESTED_DATA_TYPES  *out);

NAVT_STATUS convert_duration_to_ulong
(NAVT_IN         NAVT_BYTE *string,
 NAVT_OUT        NAVT_REQUESTED_DATA_TYPES  *out);

NAVT_STATUS convertString_to_uint64
(NAVT_IN  NAVT_BYTE *string,
 NAVT_OUT NAVT_REQUESTED_DATA_TYPES *out);

/*CQ1477913 : RootContainerBrowse*/
NAVT_STATUS convert_to_string(
                    NAVT_IN         NAVT_BYTE *string,
                    NAVT_OUT        NAVT_REQUESTED_DATA_TYPES  *out);
/*To avoid PC Lint warnings*/
extern int vsnprintf(char *str, size_t size, const char *format, va_list ap);

NAVT_STATUS NAVT_ParseUtcTime(NAVT_BYTE *value,SYSTEMTIME_TIMEDATE *timedate);

static void NAVTOOLS_SemLock(void);

static void NAVTOOLS_SemUnLock(void);

static NAVT_ULONG GetIndex_global_array(NAVT_ULONG app_resp_handle);

static NAVT_BOOL Check_for_independentProperty(const NAVT_UBYTE *string);

static SYSTEMUTIL_XML_Document_t Get_Xml_doc( NAVT_ULONG resp_handle);

static SYSTEMUTIL_CTX_Context get_context( NAVT_ULONG resp_handle);

#ifdef NAVT_FUTURE_USE
static char *NAVT_GetFirstElementItem(SYSTEMUTIL_XML_Element_t element, const char *item );
#endif

static char* NAVT_GetFirstDocumentItem(SYSTEMUTIL_XML_Document_t doc, const char *item );

static NAVT_STATUS Create_SystemString(NAVT_BYTE *tempstring, SYSTEMSTRING_Handle *string_handle);

static void divide_indep_dep_prop(NAVT_BYTE *string, NAVT_BYTE *indep_prop, NAVT_BYTE *depend_prop);

static SYSTEMUTIL_XML_Document_t get_result_pointer(SYSTEMUTIL_XML_Document_t xml_doc,
        SYSTEMUTIL_CTX_Context xml_context, NAVT_ULONG  resp_handle);

NAVT_BYTE **divide_string_ntse ( NAVT_BYTE *a_str, const NAVT_BYTE a_delim );

void NAVT_Debug(const char* Filename, const char * fun_name, NAVT_LONG nLine, NAVT_ULONG flags,const char *msg, ...);

NAVT_STATUS parseandget_independent_prop(SYSTEMUTIL_XML_Node_t node,
                                         NAVT_BYTE *string,
                                         NAVT_UINT32 num_of_data,
                                         NAVT_REQ_PROPERTY_DATA_TYPE  resp_data_type,
                                         NAVT_REQUESTED_DATA_TYPES *data);

NAVT_ULONG get_parsed_number_returned(NAVT_ULONG  resp_handle);

SYSTEMUTIL_XML_Document_t get_parsed_result_pointer(NAVT_ULONG  resp_handle);

SYSTEMUTIL_XML_NodeList_t get_parsed_container_list(NAVT_ULONG  resp_handle);

SYSTEMUTIL_XML_NodeList_t get_parsed_item_list(NAVT_ULONG  resp_handle);

NAVT_ULONG get_parsed_container_returned(NAVT_ULONG  resp_handle);

NAVT_ULONG get_parsed_item_returned(NAVT_ULONG  resp_handle);

NAVT_BOOL list_available(NAVT_ULONG  resp_handle);

SYSTEMUTIL_XML_NodeList_t get_container_list(SYSTEMUTIL_XML_Document_t result_obj_domtree,
        NAVT_ULONG  resp_handle);

SYSTEMUTIL_XML_NodeList_t get_item_list(SYSTEMUTIL_XML_Document_t result_obj_domtree,
        NAVT_ULONG  resp_handle);
NAVT_ULONG get_container_list_length(SYSTEMUTIL_XML_NodeList_t container_list,  NAVT_ULONG  resp_handle);

NAVT_ULONG get_item_list_length(SYSTEMUTIL_XML_NodeList_t item_list,  NAVT_ULONG    resp_handle);

void assign_global_container_list( SYSTEMUTIL_XML_NodeList_t container_list, NAVT_ULONG  resp_handle);

void assign_global_item_list( SYSTEMUTIL_XML_NodeList_t item_list, NAVT_ULONG resp_handle);

void assign_global_num_count( NAVT_ULONG  num_returned, NAVT_ULONG    resp_handle);

void assign_global_container_count( NAVT_ULONG  container_count, NAVT_ULONG    resp_handle);

void assign_global_item_count( NAVT_ULONG  item_count, NAVT_ULONG    resp_handle);

void assign_global_result_pointer( SYSTEMUTIL_XML_Document_t result_domtree, NAVT_ULONG resp_handle);

extern void NAV_Lock(OS_EVENT *pevent, NAVT_USHORT timeout, NAVT_UBYTE *err);

extern NAVT_USHORT NAV_UnLock(OS_EVENT *pevent);

static RESP_COUNT_HANDLER resp_count_handler[] =
{
    {RESP_COUNT_TOTAL, get_total_count},
    {RESP_COUNT_NUM_RETURNED, get_num_returned},
    {RESP_COUNT_ITEM, get_item_count},
    {RESP_COUNT_CONTAINER, get_container_count},
    {RESP_COUNT_NONE, NULL}
};

static DATA_TYPE_HANDLER data_type_handler[] =
{
    {DATATYE_CHAR, convert_to_char},
    {DATATYPE_ULONG, convert_to_ulong},
    {DATATYPE_BOOL, convert_to_bool},
    {DATATYPE_SYSTEM_STRING, convert_to_sysstring},
    {DATATYPE_SYSTEM_LOCATOR_SERVICE, convert_to_svcsyslocator},
    {DATATYPE_SYSTEM_LOCATOR_PROGRAMME, convert_to_pgmsyslocator},
    {DATATYPE_SYSTEM_LOCATOR_GENERIC_URI, convert_to_genurisyslocator},
    {DATATYPE_SYSTEM_TIMEDATE, convert_to_sysdatetime},
    {DATATYPE_DURATION_TO_ULONG, convert_duration_to_ulong},
    {DATATYPE_STRING, convert_to_string},/*CQ1477913 : RootContainerBrowse*/
    {DATATYPE_NONE, NULL}
};

static PROPERTY_STRING property_strings[] =
{
    {PARAM_TYPE_UNDEFINED,              ""},
    {PARAM_TYPE_OBJECT_ID,              "@id"},
    {PARAM_TYPE_PARENT_ID,              "@parentID"},
    {PARAM_TYPE_TITLE,                  "dc:title"},
    {PARAM_TYPE_DATE,                   "dc:date"},
    {PARAM_TYPE_CHANNEL_ID,             "upnp:channelID"},
    {PARAM_TYPE_RATING,                 "upnp:rating"},
    {PARAM_TYPE_RECORD_START_DATETIME,  "upnp:recordedStartDateTime"},
    {PARAM_TYPE_DURATION,               "res@duration"},
    {PARAM_TYPE_RECORD_DURATION,        "upnp:recordedDuration"},
    {PARAM_TYPE_THUMBNAIL_URL,          "upnp:icon"},
    {PARAM_TYPE_PDL_ASSET_ID,           "vx:X_assetID"},
    {PARAM_TYPE_PDL_CATALOG_ID,         " "},
    {PARAM_TYPE_PDL_GROUP_ID,           "vx:X_groupID"},
    {PARAM_TYPE_PDL_CONTENT_TYPE,       "vx:X_PDLContentType"},
    {PARAM_TYPE_RES,                    "res"},
    {PARAM_TYPE_GENRE,                  "vx:X_genre"},
    {PARAM_TYPE_SUB_GENRE,               "vx:X_genre@extended"},
    {PARAM_TYPE_HD_FLAG,                 "vx:X_flags@hd"},
    {PARAM_TYPE_SD_FLAG,                 "vx:X_flags@sd"},
    {PARAM_TYPE_3D_FLAG,                 "vx:X_flags@3d"},
    {PARAM_TYPE_LINKED_FLAG,             "vx:X_flags@isLinked"},
    {PARAM_TYPE_IPPV_FLAG,               "vx:X_flags@ippv"},
    {PARAM_TYPE_OPPV_FLAG,               "vx:X_flags@oppv"},
    {PARAM_TYPE_REC_STATUS,              "vx:X_recStatus"},
    {PARAM_TYPE_CONTENT_STATUS,          "vx:X_recStatus@contentStatus"},
    {PARAM_TYPE_IS_FAILED,               "vx:X_recStatus@failed"},
    {PARAM_TYPE_RESTRICTED,              "@restricted"},
    {PARAM_TYPE_CLASS,                   "upnp:class"},
    {PARAM_TYPE_CHILD_COUNT,             "@childCount"},
    {PARAM_TYPE_SEARCHABLE,              "@searchable"},
    {PARAM_TYPE_DESCRIPTION,             "dc:description"},
    {PARAM_TYPE_LONG_DESCRIPTION,        "upnp:longdescription"},
    {PARAM_TYPE_PROGRAM_ID,              "upnp:programID"},
    {PARAM_TYPE_CHANNEL_NR,              "upnp:channelNr"},
    {PARAM_TYPE_CHANNEL_NAME,            "upnp:channelName"},
    {PARAM_TYPE_SCHD_START_TIME,         "upnp:scheduledStartTime"},
    {PARAM_TYPE_SCHD_END_TIME,           "upnp:scheduledEndTime"},
    {PARAM_TYPE_SCHD_DURATION,           "upnp:scheduledDuration"},
    {PARAM_TYPE_SRS_REC_SCHD_ID,         "upnp:srsRecordScheduleID"},
    {PARAM_TYPE_SRS_REC_TASK_ID,         "upnp:srsRecordTaskID"},
    {PARAM_TYPE_LAST_PLAYBACK_POS,       "vx:X_lastPlaybackPosition"},
    {PARAM_TYPE_SERVICE_TYPE,            "vx:X_serviceType"},
    {PARAM_TYPE_PARENT_SERV_LOCATOR,     "vx:X_parentServiceLocator"},
    {PARAM_TYPE_SERIES_ID,               "upnp:seriesID"},
    {PARAM_TYPE_BASE_TYPE,               "vx:X_baseType"},
    {PARAM_TYPE_BOOKING_TIME,            "vx:X_bookingTime"},
    {PARAM_TYPE_BOOKING_TYPE,            "vx:X_bookingType"},
    {PARAM_TYPE_BOOKING_DISK_QUOTA_NAME, "vx:X_bookingDiskQuotaName"},
    {PARAM_TYPE_BOOKING_ACTIVE,          "vx:X_bookingActive"},
    {PARAM_TYPE_BOOKING_KEEP,            "vx:X_bookingKeep"},
    {PARAM_TYPE_BOOKING_LOCK,            "vx:X_bookingLock"},
    {PARAM_TYPE_EXTENSION_START_DURATION,"vx:X_extensionStartDur"},
    {PARAM_TYPE_REC_EXCEPTION,           "vx:X_recStatus@exception"},
    {PARAM_TYPE_REC_STATE,               "vx:X_recStatus@recState"},
    {PARAM_TYPE_REMINDER_STATUS,          "vx:X_reminderStatus"},
    {PARAM_TYPE_BOOKING_SOURCE,           "vx:X_bookingSource"},
    {PARAM_TYPE_CANONICAL_NAME,           "vx:X_canonicalName"},
    {PARAM_TYPE_IS_SERIES_LINKED,         "vx:X_isSeriesLinked"},
    {PARAM_TYPE_IS_VIEWED,                "vx:X_isViewed"},
    {PARAM_TYPE_PDL_DOWNLOAD_STATUS,      "vx:X_pdlDownloadStatus"},
    {PARAM_TYPE_PDL_PLAYBACK_AVAILABLE,   "vx:X_pdlPlaybackAvailable"},
    {PARAM_TYPE_PUSH_LOCATOR,             "vx:X_pushLocator"},
    {PARAM_TYPE_REC_SHAREABLE,            "vx:X_systemShareable"},
    {PARAM_TYPE_CONTENT_FLAGS,            "vx:X_ContentFlags"},
    {PARAM_TYPE_FINAL_EXPIRY_DATE,        "vx:X_FinalExpiryDate"},
    {PARAM_TYPE_FECM_ID,                  "vx:X_FECMID"},
    {PARAM_TYPE_PURCHASE_PACKET,          "vx:X_PurchasePacket"},
    {PARAM_TYPE_PURCHASE_PACKET_VALID,    "vx:X_PurchasePacket@Valid"},
    {PARAM_TYPE_BOOKING_TIME_OFFSET,      "vx:X_bookingTimeOffset"},
    {PARAM_TYPE_IS_PLAYING,               "vx:X_isPlaying"},
    {PARAM_TYPE_RES_SIZE,                 "res@size"},
    {PARAM_TYPE_AUDIO_TYPE,               "vx:X_audioType"},
    {PARAM_TYPE_DISK_ESTIMATED_SIZE,      "vx:X_DiskEstimatedSize"},
    {PARAM_TYPE_PAY_PERVIEW,              "upnp:payPerView"},
    {PARAM_TYPE_CONTENT_URI,              "vx:X_ContentSourceURL"},
    {PARAM_TYPE_IS_FULLY_VIEWED,          "vx:X_isFullyViewed"},
    {PARAM_TYPE_SIGNUP_CRID_INFO,       "vx:X_UCRID"},
    {PARAM_TYPE_OPPV_OPCODE,              "vx:X_OPPVCode"},
    {PARAM_TYPE_OPCODEDOWNLOAD_EXCEPTION_CODE,           ""},
    {PARAM_TYPE_IPVOD_EXPIRY_TIME, "vx:X_IPVODExpiryTime"},
    {PARAM_TYPE_MED,              "vx:X_MED"},
    {PARAM_TYPE_SERIES_TITLE,     "upnp:seriesTitle"},
    {PARAM_TYPE_EPG_INFO_BITS,    "vx:X_EpgInfoBits"},
    {PARAM_TYPE_SIGNUP_ID,        "vx:X_SignupID"},
    {PARAM_TYPE_IS_COLLAPSED,     "vx:X_isCollapsed"},
    {PARAM_TYPE_BOOKING_SAVE,     "vx:X_SignupBookingSave"},
    {PARAM_TYPE_DOWNLOAD_ENDTIME, "vx:X_pdlDownloadCompletionTime"},
    {PARAM_TYPE_RES_BITRATE, "res@bitrate"},
    {PARAM_TYPE_RES_PROTOCOL_INFO,"res@protocolInfo"},
    {PARAM_TYPE_ALBUM_ART_URI,    "upnp:albumArtURI"},
    {PARAM_TYPE_ACTOR, 	  "upnp:actor"},
    {PARAM_TYPE_DIRECTOR,   "upnp:director"},
    {PARAM_TYPE_EXPIRATION_TIME,  "vx:X_expirationTime"}, /*ULive01505195*/
    {PARAM_TYPE_DOWNLOADED_SIZE,  "vx:X_pdlDownloadedSize"},/*ULive01505195*/
    {PARAM_TYPE_GROUP_TYPE,       "vx:X_groupType"}, /*ULive01505195*/
    {PARAM_TYPE_HEP_PURCHASED, "vx:X_flags@hep_purchased"},
    {PARAM_TYPE_REPORTED_VIEWED, "vx:X_reportedViewed"},
    {PARAM_TYPE_OFFER_ID, "vx:X_offerId"},
    {PARAM_TYPE_XTV_PHY_ASSET_ID,         "vx:X_XtvPhyAssetId"}

};

static NAVT_UINT32 global_num_generator = 0;

static NAVT_ULONG GetIndex_global_array(NAVT_ULONG app_resp_handle)
{
   NAVT_ULONG icount = NAVT_INVALID_NUM;

   for(icount = 0; icount < NAVT_MAX_CLIENTS; icount++)
   {
       if(NAVT_TRUE == g_clients[icount].in_use &&
          app_resp_handle == g_clients[icount].handle)
          break;
   }

   return icount;
}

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
static NAVT_BOOL Check_for_independentProperty(const NAVT_UBYTE *string)
{
    if( NULL != (strchr((const char *)string,'@' )))
    {
        return NAVT_FALSE;
    }
    else
    {
        //printf("returning true");
        return NAVT_TRUE;
    }
}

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
static SYSTEMUTIL_XML_Document_t Get_Xml_doc( NAVT_ULONG resp_handle)
{
    /* Unmask Response handle, and then check(TODO masking and unmasking)*/
    if(resp_handle < NAVT_MAX_CLIENTS)
        return g_clients[resp_handle].system_xml;
    else
        return NULL;
}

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
static SYSTEMUTIL_CTX_Context get_context( NAVT_ULONG resp_handle)
{
    /* Unmask Response handle, and then check(TODO masking and unmasking)*/
    if(resp_handle < NAVT_MAX_CLIENTS)
        return g_clients[resp_handle].xml_ctx;
    else
        return NULL;
}

#ifdef NAVT_FUTURE_USE
/******************************************************************************
 *
 *  Function Name : NAV_DlnaUtil_GetFirstElementItem
 *
 ******************************************************************************/
/*!
 *     \brief -
 *
 *
 *      \return  -
 *
 ******************************************************************************/
static char *NAVT_GetFirstElementItem( NAVT_IN SYSTEMUTIL_XML_Element_t element,
        NAVT_IN const char *item )
{
    SYSTEMUTIL_XML_NodeList_t nodeList = NULL;
    SYSTEMUTIL_XML_Node_t textNode = NULL;
    SYSTEMUTIL_XML_Node_t tmpNode = NULL;

    char *ret = NULL;

    // NAVT_LOG_DECLARE_FUNCTION ("NAV_DlnaUtil_GetFirstElementItem");
    NAVT_LOG_ENTRY();

    nodeList = SYSTEMUTIL_XML_Element_getElementsByTagName( element, ( const NAVT_UBYTE * )item );

    if( nodeList == NULL )
    {
        /* NAVT_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
           "Error finding %s in XML Node",item));*/
        return NULL;
    }

    if( ( tmpNode = SYSTEMUTIL_XML_NodeList_item( nodeList, 0 ) ) == NULL )
    {
        /* NAVT_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
           "Error finding the  XML Node"));*/
        SYSTEMUTIL_XML_NodeList_free( nodeList );
        return NULL;
    }

    textNode = SYSTEMUTIL_XML_Node_getFirstChild( tmpNode );

    /* strdup will be removed, instead memory allocation & copy will happen */
    ret = strdup( (const char *)SYSTEMUTIL_XML_Node_getNodeValue( textNode ) );

    if( !ret )
    {
        /*NAVT_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
          "Error allocating memory for %s in XML Node",item));*/
        SYSTEMUTIL_XML_NodeList_free( nodeList );
        return NULL;
    }

    SYSTEMUTIL_XML_NodeList_free( nodeList );

    NAVT_LOG_EXIT();

    return ret;
}
#endif

/******************************************************************************
 *
 *  Function Name : NAV_DlnaUtil_GetFirstDocumentItem
 *
 ******************************************************************************/
/*!
 *     \brief This function parses the XML document and searches for intended string.
 *
 *
 *      \return  Returns the pointer of the string found in the XML document.
 *
 ******************************************************************************/
static char* NAVT_GetFirstDocumentItem( NAVT_IN SYSTEMUTIL_XML_Document_t doc,
        NAVT_IN const char *item )
{
    SYSTEMUTIL_XML_NodeList_t nodeList = NULL;
    SYSTEMUTIL_XML_Node_t textNode = NULL;
    SYSTEMUTIL_XML_Node_t tmpNode = NULL;

    char *ret = NULL;

    // NAVT_LOG_DECLARE_FUNCTION ("NAVT_GetFirstDocumentItem");
    NAVT_LOG_ENTRY();

    nodeList = SYSTEMUTIL_XML_Document_getElementsByTagName( doc, ( const NAVT_UBYTE * )item );

    if( nodeList )
    {
        if(NULL != ( tmpNode = SYSTEMUTIL_XML_NodeList_item( nodeList, 0 ) ) )
        {
            textNode = SYSTEMUTIL_XML_Node_getFirstChild( tmpNode );

            if( SYSTEMUTIL_XML_Node_getNodeValue( textNode ) )
            {
                /* strdup will be removed, instead memory allocation & copy will happen */
                ret = strdup((const char *) SYSTEMUTIL_XML_Node_getNodeValue( textNode ) );
            }
        }
        //Srini @@ move the freeing node list here itself
    }

    if( nodeList )
    {
        SYSTEMUTIL_XML_NodeList_free( nodeList );
    }

    NAVT_LOG_EXIT();

    return ret;
}

/******************************************************************************
 *
 *  Function Name : NAVTOOLS_Convert_To_Required_Datatype
 *
 ******************************************************************************/
/*!
 *  \brief : This static fucntion is used to call the corresponding conversion
 *          fucntion for the string.
 *
 *
 *  \param[in]string - String to be converted.
 *  \param[in]resp_data_type - Type of data required after conversion.
 *  \param[out]data - Output buffer for the converted format.
 *
 *  \return #NAV_STATUS_OK on successful execution.
 *  \return #NAV_STATUS_NOK value if an error occured in converting.
 *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters(property not present)
 *
 ******************************************************************************/
static NAVT_STATUS NAVTOOLS_Convert_To_Required_Datatype(
                                        NAVT_IN  NAVT_BYTE *string,
                                        NAVT_IN  NAVT_REQ_PROPERTY_DATA_TYPE  resp_data_type,
                                        NAVT_OUT NAVT_REQUESTED_DATA_TYPES *data)
{/*CQ1477913 : RootContainerBrowse*/
    DATA_TYPE_HANDLER *dt_handler = NULL;
    NAVT_STATUS result = NAVT_STATUS_INVALID_PARAMS;
    dt_handler = data_type_handler;

    while(NULL != dt_handler->data_type_handler)
    {
        if(resp_data_type == dt_handler->data_type)
        {
            result = (*dt_handler->data_type_handler)(string, data);
            break;
        }
        else
        {
            dt_handler++;
        }
    }

    return result;
}
/*******************************************************************************
 *
 *  Function Name : get_independent_prop_count
 *
 *******************************************************************************/
/*!
 *  \brief    This function parses the resource metadata
 *
 *  \param[in]   SYSTEMUTIL_XML_Document_t - Pointer to Item list
 *                    const char * - Pointer to Item string
 *                    int - length of Item string
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/
static NAVT_STATUS get_independent_prop_count(SYSTEMUTIL_XML_Node_t node, NAVT_UBYTE *main_prop,
        NAVT_ULONG  *count )
{
    SYSTEMUTIL_XML_NodeList_t main_property = NULL;
    NAVT_STATUS status = NAVT_STATUS_NOT_OK;

    (*count) = 0;

    main_property = SYSTEMUTIL_XML_Element_getElementsByTagName( (SYSTEMUTIL_XML_Element_t)node, (const NAVT_UBYTE *)main_prop ); /* malloc - do free() */
    if(NULL != main_property)
    {
        status = NAVT_STATUS_OK;
        /* Access the length of main property list */
        (*count) = SYSTEMUTIL_XML_NodeList_length( main_property ); /* count - no free() */

        /*MEGHA*/
        SYSTEMUTIL_XML_NodeList_free( main_property );
    }


    return status;
}

/*******************************************************************************
 *
 *  Function Name : get_dependent_prop
 *
 *******************************************************************************/
/*!
 *  \brief    This function parses the resource metadata
 *
 *  \param[in]   SYSTEMUTIL_XML_Document_t - Pointer to Item list
 *                    const char * - Pointer to Item string
 *                    int - length of Item string
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/
static NAVT_UBYTE *get_dependent_prop(SYSTEMUTIL_XML_Node_t node, NAVT_BYTE *main_prop,
        NAVT_BYTE *item, NAVT_UINT32 len )
{
    NAVT_BOOL  valid_type_found = NAVT_FALSE;
    NAVT_UINT32 nm_len, nmt;
    NAVT_UINT32 list_length = 0, loop_index = 0;
    NAVT_BOOL loop_cond = NAVT_FALSE;

    NAVT_BYTE * attribute_node_name = NULL, * attribute_node_value = NULL;
    NAVT_UBYTE * resp_str = NULL;

    SYSTEMUTIL_XML_Node_t attribute_node = NULL;
    SYSTEMUTIL_XML_Node_t resource_node = NULL;
    SYSTEMUTIL_XML_NodeList_t main_property = NULL;
    SYSTEMUTIL_XML_NamedNodeMap_t attribute = NULL;

    // NAVT_LOG_DECLARE_FUNCTION ("get_dependent_prop");
    NAVT_LOG_ENTRY();

    do
    {
        NAVT_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"main property is %s\n",main_prop));
        main_property = SYSTEMUTIL_XML_Element_getElementsByTagName( (SYSTEMUTIL_XML_Element_t)node, (const NAVT_UBYTE *)main_prop ); /* malloc - do free() */
        if(NULL == main_property)
        {
            NAVT_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "main property list is empty"));
            break; /* Break DO-WHILE loop */
        }

        /* Access the length of main property list */
        list_length = SYSTEMUTIL_XML_NodeList_length( main_property ); /* count - no free() */

        NAVT_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "main property list length: %d", list_length));

        for(loop_index = 0; loop_index < list_length; loop_index++)
        {
            resource_node = SYSTEMUTIL_XML_NodeList_item( main_property, loop_index ); /* reference - no free() */
            if(NULL == resource_node)
                continue;

            NAVT_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Found main property Node pointer"));

            attribute = SYSTEMUTIL_XML_Node_getAttributes(resource_node); /* malloc - do free() */
            if(NULL != attribute)
            {
                nm_len = SYSTEMUTIL_XML_NamedNodeMap_getLength(attribute); /* count - no free() */

                for(nmt = 0; nmt < nm_len; nmt++)
                {
                    attribute_node = SYSTEMUTIL_XML_NamedNodeMap_item(attribute, nmt); /* reference - no free() */
                    if(NULL != attribute_node)
                    {
                        attribute_node_name = (NAVT_BYTE *)SYSTEMUTIL_XML_Node_getNodeName(attribute_node); /* reference - no free() */

                        if(strncmp((const char *)attribute_node_name, (const char *)item, len) == 0)
                        { /* Identified item */
                            valid_type_found = NAVT_TRUE;

                            /* Copy to local host pointer */
                            attribute_node_value = (NAVT_BYTE *)SYSTEMUTIL_XML_Node_getNodeValue(attribute_node); /* reference - no free() */

                            /* strdup will be removed, instead memory will be allocated */
                            resp_str = (NAVT_UBYTE *) strdup((const char *) attribute_node_value);

                            NAVT_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                                        "Determined Attribute from main property list: %s",
                                        resp_str));

                        }
                    }

                    /* We support only 1 valid type */
                    if (NAVT_TRUE == valid_type_found)
                    {
                        break; /* Break Internal FOR loop */
                    }
                }

                /* Free the attribute param */
                SYSTEMUTIL_XML_NamedNodeMap_free( attribute );
            }

            if(NAVT_TRUE == valid_type_found)
            {
                break; /* Break External FOR loop */
            }
        }

        /* Free the memory allocated by iXML parser for Resource List */
        SYSTEMUTIL_XML_NodeList_free( main_property );

    }while(loop_cond);

    NAVT_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Return status string: %s", resp_str));

    NAVT_LOG_EXIT();

    return resp_str;
}


/*******************************************************************************
 *
 *  Function Name : get_dependent_prop
 *
 *******************************************************************************/
/*!
 *  \brief    This function parses the resource metadata
 *
 *  \param[in]   SYSTEMUTIL_XML_Document_t - Pointer to Item list
 *                    const char * - Pointer to Item string
 *                    int - length of Item string
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/
static NAVT_UBYTE *get_attr_value(SYSTEMUTIL_XML_Node_t node, NAVT_BYTE *string )
{
    NAVT_UBYTE *ret_string = NULL;
    SYSTEMUTIL_XML_Node_t att_node;
    SYSTEMUTIL_XML_NamedNodeMap_t att;
    NAVT_UINT32 nm_len;
    NAVT_UINT32 nmt;
    const char *name; /* Do not initialize here */

    // NAVT_LOG_DECLARE_FUNCTION ("get_attr_value");

    NAVT_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"string passed to get_attr_value is %s\n",string));

    att = SYSTEMUTIL_XML_Node_getAttributes(node);

    nm_len = SYSTEMUTIL_XML_NamedNodeMap_getLength(att); /* count */

    NAVT_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"lenght of name node in get_attr_value is %d\n",nm_len));

    for(nmt=0;nmt<nm_len;nmt++)
    {
        att_node = SYSTEMUTIL_XML_NamedNodeMap_item(att, nmt); /* reference */
        if(att_node)
        {
            name = (char*)SYSTEMUTIL_XML_Node_getNodeName(att_node); /* reference */

            NAVT_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "name of doc got in get_attr_value is %s\n",name));

            if(strncmp((const char *) name, (const char *)(string + 1), ((NAV_STRLEN(string) + 1) )) == 0)
            {
                ret_string = (NAVT_UBYTE *)SYSTEMUTIL_XML_Node_getNodeValue(att_node); /* reference */

                NAVT_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                            "retstring in get_attr_value is %s",ret_string));

                break;
            }
        }
    }

    /* Free the attrib param */
    SYSTEMUTIL_XML_NamedNodeMap_free( att );

    return ret_string;
}


/*******************************************************************************
 *
 *  Function Name : parseandget_dependent_prop
 *
 *******************************************************************************/
/*!
 *  \brief    This function parses the resource metadata
 *
 *  \param[in]   SYSTEMUTIL_XML_Document_t - Pointer to Item list
 *                    const char * - Pointer to Item string
 *                    int - length of Item string
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/
static void divide_indep_dep_prop(NAVT_BYTE *string, NAVT_BYTE *indep_prop, NAVT_BYTE *depend_prop)
{
    NAVT_UINT32 length = 0;
    NAVT_INT32 len_to_copy = 0;
    NAVT_BYTE *loc = NULL;

    // NAVT_LOG_DECLARE_FUNCTION ("divide_indep_dep_prop");
    NAVT_LOG_ENTRY();

    loc = (NAVT_BYTE *)strchr((const char *)string, '@');
    if (loc == NULL)
    {
        NAVT_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Could not find delimiter"));
    }
    else
    {
        length = 1;
        len_to_copy = loc - string;

        /* endianness checking */
        if(len_to_copy < 0)
        {
            len_to_copy = -len_to_copy;
        }
        NAV_STRNCPY(indep_prop, string, len_to_copy);
        indep_prop[len_to_copy] = '\0';
        NAV_STRNCPY(depend_prop, loc + length, NAV_STRLEN(loc + length) + 1);
    }

    NAVT_LOG_EXIT();
}

/*******************************************************************************
 *
 *  Function Name : parseandget_dependent_prop
 *
 *******************************************************************************/
/*!
 *  \brief    This function parses the resource metadata
 *
 *  \param[in]   SYSTEMUTIL_XML_Document_t - Pointer to Item list
 *                    const char * - Pointer to Item string
 *                    int - length of Item string
 *
 *  \return   none as this is an event handler function.
 *
 *******************************************************************************/
static NAVT_STATUS parseandget_dependent_prop(SYSTEMUTIL_XML_Node_t node,
        NAVT_BYTE *string,
        NAVT_REQ_PROPERTY_DATA_TYPE  resp_data_type,
        NAVT_REQUESTED_DATA_TYPES *data)
{
    NAVT_BYTE indep_prop[64];
    NAVT_BYTE depend_prop[64];
    NAVT_UBYTE *value = NULL;
    NAVT_STATUS result = NAVT_STATUS_INVALID_PARAMS;

    // NAVT_LOG_DECLARE_FUNCTION ("parseandget_dependent_prop");
    NAVT_LOG_ENTRY();

    if( string[0] == '@')
    {
        value = get_attr_value(node, string);
    }
    else
    {
        divide_indep_dep_prop( string, indep_prop, depend_prop);

        NAVT_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"independent property is %s",indep_prop));

        NAVT_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"dependent property is %s",depend_prop));

        value = get_dependent_prop(node, indep_prop, depend_prop, sizeof(depend_prop));
    }

    NAVT_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"value is %s",value));

    if(NULL != value)
    {/*CQ1477913 : RootContainerBrowse*/
        result = NAVTOOLS_Convert_To_Required_Datatype((NAVT_BYTE*)value, resp_data_type, data);
    }

    NAVT_LOG_EXIT();

    return result;
}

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
    NAVT_STATUS convert_to_char
(NAVT_IN         NAVT_BYTE *string,
 NAVT_OUT        NAVT_REQUESTED_DATA_TYPES  *out)

{
    NAVT_STATUS result = NAVT_STATUS_OK;

    out->char_value = (NAVT_UBYTE)string[0];

    return result;
}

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
    NAVT_STATUS convert_to_ulong
(NAVT_IN         NAVT_BYTE *string,
 NAVT_OUT        NAVT_REQUESTED_DATA_TYPES  *out)

{
    NAVT_STATUS result = NAVT_STATUS_OK;

    out->ulong_value = (NAVT_ULONG)atol((const char *)string);

    return result;
}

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
    NAVT_STATUS convert_to_bool
(NAVT_IN         NAVT_BYTE *string,
 NAVT_OUT        NAVT_REQUESTED_DATA_TYPES  *out)

{
    NAVT_STATUS result = NAVT_STATUS_OK;

    if(atoi((const char *)string))
    {
        out->bool_value = NAVT_TRUE;
    }
    else
    {
        out->bool_value = NAVT_FALSE;
    }

    return result;
}

/******************************************************************************
 *
 *  Function Name : convert_to_string
 *
 ******************************************************************************/
/*!
 *  \brief This function copies the input string to the output buffer provided
 *          after making string length checks.
 *
 *  \param[in] string: Inout string to be copied.
 *  \param[out]   out: Output buffer where to copy the string.
 *  \return #NAV_STATUS_OK on successful execution.
 *  \return #NAV_STATUS_NOT_OK value if length of biffer provided is not sufficient.
 *
 ******************************************************************************/
NAVT_STATUS convert_to_string(
                    NAVT_IN         NAVT_BYTE *string,
                    NAVT_OUT        NAVT_REQUESTED_DATA_TYPES  *out)
{/*CQ1477913 : RootContainerBrowse*/
    NAVT_STATUS result = NAVT_STATUS_NOT_OK;

    if(NAV_STRLEN(string) < out->str_value.strlen)
    {
        NAV_STRCPY((out->str_value.strbuf), string);
        result = NAVT_STATUS_OK;
    }

    return result;
}

/******************************************************************************
 *
 *  Function Name : convert_duration_to_ulong
 *
 ******************************************************************************/
/*!
 *  \brief Converts the duration string to ulong.
 *
 *        This function used to convert duration string to ulong
 *
 *
 *  \return #NAVT_STATUS_OK on successful execution.
 *  \return Other #NAVT_STATUS_NOK value if an error occured in retrieving.
 *  \return #NAVT_STATUS_INVALID_PARAMS, invalid parameters(property not present)
 *
 ******************************************************************************/
    NAVT_STATUS convert_duration_to_ulong
(NAVT_IN         NAVT_BYTE *string,
 NAVT_OUT        NAVT_REQUESTED_DATA_TYPES  *out)

{
    NAVT_BYTE  tempbuf[10];
    NAVT_BYTE *duration_string = NULL;
    NAVT_USHORT seconds=60 * 60;
    NAVT_USHORT icount=0;
    NAVT_ULONG  duration_long = 0;
    NAVT_ULONG tempnum = 0;
    NAVT_BYTE  ch = 0;
    NAVT_STATUS result = NAVT_STATUS_OK;

    // NAVT_LOG_DECLARE_FUNCTION ("convert_duration_to_ulong");
    NAVT_LOG_ENTRY();

    /* Point to Time */
    duration_string = (NAVT_BYTE *)strchr((const char *)string, 'D');
    if(NULL != duration_string)
    {
        duration_string = duration_string + 1;
    }
    else
    {
        duration_string = string;
    }

    while(*duration_string)
    {
        if((ch = *duration_string++)!= ':' && ch != '.')
        {
            tempbuf[icount] = ch;
            icount++;
        }
        else
        {
            tempbuf[icount] = '\0';

            icount = 0;
            tempnum = (NAVT_ULONG)atol((const char *) tempbuf);
            if(tempnum > 0)
            {
                duration_long = duration_long + tempnum * seconds;
            }
            seconds = seconds / 60;
        }
    }

    tempbuf[icount] = '\0';
    duration_long = duration_long * 1000;
    tempnum = (NAVT_ULONG)atol((const char *) tempbuf);
    duration_long = tempnum + duration_long;

    out->ulong_value = duration_long;

    NAVT_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Value retyurned from nav for duration to ulong isd:[%u]",duration_long));

    NAVT_LOG_EXIT();

    return result;
}

/******************************************************************************
 *
 *  Function Name : convertString_to_uint64
 *
 ******************************************************************************/
/*!
 *  \brief Converts the string to 64 bit integer.
 *
 *        This is a internal function to convert string to 64 bit integer..
 *
 *
 *  \return #NAV_STATUS_OK on successful execution.
 *
 ******************************************************************************/
NAVT_STATUS convertString_to_uint64(NAVT_IN  NAVT_BYTE *string,
                                    NAVT_OUT NAVT_REQUESTED_DATA_TYPES  *out)
{
    NAVT_UINT64 temp_uint64 = 0;
    NAVT_UBYTE *temp_string;

    temp_string = (unsigned char *)string;
    out->uint64_value = 0;

    while(*temp_string)
    {
        temp_uint64 = (temp_uint64 * 10) + ((*temp_string) - '0');
        temp_string++;
    }

    out->uint64_value = temp_uint64;

    return NAVT_STATUS_OK;
}


/*******************************************************************************
 *
 *  Function Name : NAV_create_SystemString
 *
 *******************************************************************************/
/*!
 *  \brief    This function creates system string            .
 *
 *  \param[in]  NAV_BYTE *tempstring - Pointer to the rating metadata value
 *
 *  \return     NAV_BOOL  - whether container is parentally locked/not.
 *
 *******************************************************************************/
static NAVT_STATUS Create_SystemString(NAVT_BYTE *tempstring, SYSTEMSTRING_Handle *string_handle)
{
    NAVT_STATUS status = NAVT_STATUS_NOT_OK;
    SYSTEMLANG_ISO639 lang;
    SYSTEM_STATUS sys_status;
    SYSTEMSTRING_Handle temp_string_handle;

    //printf("tempstring in Create_SystemString is %s\n",tempstring);

    lang = (SYSTEMLANG_ISO639)SYSTEMLANG_TO_NUMBER('e','n','g');
    sys_status = SYSTEMSTRING_CreateLong((const NAVT_UBYTE *)tempstring,(NAVT_USHORT)NAV_STRLEN(tempstring),SYSTEMSTRING_ENCODING_UTF8,lang, (bool)false, &temp_string_handle);
    if(SYSTEMSTRING_STATUS_OK == sys_status)
    {
        status = NAVT_STATUS_OK;
    }

    //printf("string handle returned is %d\n",temp_string_handle);

    (*string_handle) = temp_string_handle;

    return status;
}

/*******************************************************************************
 *
 *  Function Name : Destroy_SystemString
 *
 *******************************************************************************/
/*!
 *  \brief    This function Destroys system string            .
 *
 *  \param[in]  NAV_BYTE *tempstring - Pointer to the rating metadata value
 *
 *  \return     NAV_BOOL  - whether container is parentally locked/not.
 *
 *******************************************************************************/
static NAVT_STATUS Destroy_SystemString(SYSTEMSTRING_Handle string_handle)
{
    NAVT_STATUS status = NAVT_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status;

    sys_status = SYSTEMSTRING_Destroy(string_handle);
    if(SYSTEMSTRING_STATUS_OK == sys_status)
    {
        status = NAVT_STATUS_OK;
    }

    return status;
}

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
NAVT_BYTE **divide_string_ntse ( NAVT_BYTE *a_str,
        const NAVT_BYTE a_delim )
{
    NAVT_BYTE** result    = 0;
    size_t count = 0;
    size_t idx  = 0;
    NAVT_BYTE * tmp  = a_str;
    NAVT_BYTE* last_comma = NULL;      /* Count how many elements will be extracted. */
    NAVT_BYTE *token = NULL;

    // NAVT_LOG_DECLARE_FUNCTION ("divide_string_ntse");
    NAVT_LOG_ENTRY();

    /* NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
       "value=%s timedate=%u",value, timedate));*/

    while (*tmp)
    {
        if (a_delim == *tmp)
        {
            count++;
            last_comma = tmp;
        }
        tmp++;
    }
    /* Add space for trailing token. */
#if 1
    /*To avoid PC Lint warnings*/
    if((NULL != last_comma) && (last_comma < (a_str + NAV_STRLEN(a_str) - 1)))
    {
        count++ ;
    }
#else /*org*/
    count += last_comma < (a_str + NAV_STRLEN(a_str) - 1);
#endif
    /* Add space for terminating null string so caller knows where the list of returned strings ends. */

    count++;

    result = NAVT_PORT_malloc(sizeof(NAVT_BYTE*) * count);

    if (result)
    {
        token = (NAVT_BYTE *)strtok((char *)a_str, (const char *)",");
        while (token)
        {
            /*assert(idx < count);*/
            *(result + idx++) = (NAVT_BYTE *)strdup((const char *)token);
            token = (NAVT_BYTE *)strtok((char *)0, (const char *)",");
        }
        /*assert(idx == count - 1);*/
        *(result + idx) = 0;
    }

    NAVT_LOG_EXIT();

    return result;
}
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
NAVT_STATUS convert_to_svcsyslocator( NAVT_BYTE *value,
        NAVT_REQUESTED_DATA_TYPES *data)
{
    NAVT_STATUS status = NAVT_STATUS_INVALID_PARAMS;
    SYSTEMLOCATOR_Handle sys_locator_handle;
    NAVT_BYTE **tokens;
    NAVT_ULONG id[3] = {0, 0, 0};
    NAVT_UINT32 icount = 0;

    // NAVT_LOG_DECLARE_FUNCTION ("convert_to_svcsyslocator");
    NAVT_LOG_ENTRY();

    tokens = divide_string_ntse(value, ',');

    if (tokens)
    {
        for (icount = 0; *(tokens + icount); icount++)
        {
            NAVT_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"string=[%s]\n", *(tokens + icount)));
            id[icount] = (NAVT_ULONG)atol((const char *)*(tokens + icount));
            free(*(tokens + icount));
        }
        NAVT_PORT_free(tokens);
    }

    if(SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_DVB, SYSTEMLOCATOR_TYPE_SERVICE, &sys_locator_handle) != SYSTEMLOCATOR_STATUS_OK)
    {
        NAVT_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                    "SYSTEMLOCATOR_CreateEmpty failed"));
        status = NAVT_STATUS_NOT_OK;
    }
    else if (SYSTEMLOCATOR_SetIntegerProperty(sys_locator_handle, SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID, id[0]) != SYSTEMLOCATOR_STATUS_OK)
    {
        NAVT_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                    "SYSTEMLOCATOR_SetStringProperty failed"));
        status = NAVT_STATUS_NOT_OK;
    }
    else if (SYSTEMLOCATOR_SetIntegerProperty(sys_locator_handle, SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID, id[1]) != SYSTEMLOCATOR_STATUS_OK)
    {
        NAVT_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                    "SYSTEMLOCATOR_SetStringProperty failed"));
        status = NAVT_STATUS_NOT_OK;
    }
    else if (SYSTEMLOCATOR_SetIntegerProperty(sys_locator_handle, SYSTEMLOCATOR_PROPID_I_SERVICE_ID, id[2]) != SYSTEMLOCATOR_STATUS_OK)
    {
        NAVT_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                    "SYSTEMLOCATOR_SetStringProperty failed"));
        status = NAVT_STATUS_NOT_OK;
    }
    else
    {
        data->sys_locator = sys_locator_handle;
        status = NAVT_STATUS_OK;
    }

    NAVT_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Values returned from navigator is:[%x]", data->sys_locator));

    NAVT_LOG_EXIT();

    return status;
}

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
NAVT_STATUS convert_to_pgmsyslocator( NAVT_BYTE *value,
        NAVT_REQUESTED_DATA_TYPES *data)
{
    NAVT_STATUS status = NAVT_STATUS_OK;
    SYSTEMLOCATOR_Handle sys_locator_handle;
    NAVT_BYTE **tokens;
    NAVT_ULONG id[4] = {0, 0, 0, 0};
    NAVT_UINT32 icount = 0;

    // NAVT_LOG_DECLARE_FUNCTION ("convert_to_pgmsyslocator");
    NAVT_LOG_ENTRY();

    tokens = divide_string_ntse(value, ',');

    if (tokens)
    {
        for (icount = 0; *(tokens + icount); icount++)
        {
            NAVT_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"string=[%s]\n", *(tokens + icount)));
            id[icount] = (NAVT_ULONG)atol((const char *)*(tokens + icount));
            free(*(tokens + icount));
        }
        NAVT_PORT_free(tokens);
    }

    if(SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_DVB, SYSTEMLOCATOR_TYPE_PROGRAMME, &sys_locator_handle) != SYSTEMLOCATOR_STATUS_OK)
    {
        NAVT_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                    "SYSTEMLOCATOR_CreateEmpty failed"));
        status = NAVT_STATUS_NOT_OK;
    }
    else if (SYSTEMLOCATOR_SetIntegerProperty(sys_locator_handle, SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID, id[0]) != SYSTEMLOCATOR_STATUS_OK)
    {
        NAVT_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                    "SYSTEMLOCATOR_SetStringProperty failed"));
        status = NAVT_STATUS_NOT_OK;
    }
    else if (SYSTEMLOCATOR_SetIntegerProperty(sys_locator_handle, SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID, id[1]) != SYSTEMLOCATOR_STATUS_OK)
    {
        NAVT_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                    "SYSTEMLOCATOR_SetStringProperty failed"));
        status = NAVT_STATUS_NOT_OK;
    }
    else if (SYSTEMLOCATOR_SetIntegerProperty(sys_locator_handle, SYSTEMLOCATOR_PROPID_I_SERVICE_ID, id[2]) != SYSTEMLOCATOR_STATUS_OK)
    {
        NAVT_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                    "SYSTEMLOCATOR_SetStringProperty failed"));
        status = NAVT_STATUS_NOT_OK;
    }
    else if (SYSTEMLOCATOR_SetIntegerProperty(sys_locator_handle, SYSTEMLOCATOR_PROPID_I_EVENT_ID, id[3]) != SYSTEMLOCATOR_STATUS_OK)
    {
        NAVT_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                    "SYSTEMLOCATOR_SetStringProperty failed"));
        status = NAVT_STATUS_NOT_OK;
    }
    else
    {
        data->sys_locator = sys_locator_handle;
        status = NAVT_STATUS_OK;
    }

    NAVT_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Values returned from navigator is:[%x]", data->sys_locator));

    NAVT_LOG_EXIT();

    return status;
}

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
NAVT_STATUS convert_to_genurisyslocator( NAVT_BYTE *value,
        NAVT_REQUESTED_DATA_TYPES *data)
{
    NAVT_STATUS status = NAVT_STATUS_OK;
    SYSTEMLOCATOR_Handle sys_locator_handle;

    // NAVT_LOG_DECLARE_FUNCTION ("convert_to_genurisyslocator");
    NAVT_LOG_ENTRY();

    if(SYSTEMLOCATOR_Create((NAVT_UBYTE *)value, &sys_locator_handle) != SYSTEMLOCATOR_STATUS_OK)
    {
        NAVT_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                    "SYSTEMLOCATOR_CreateEmpty failed"));
        status = NAVT_STATUS_NOT_OK;
    }
    else
    {
        data->sys_locator = sys_locator_handle;
        status = NAVT_STATUS_OK;
    }

    NAVT_LOG_EXIT();

    return status;
}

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
NAVT_STATUS convert_to_sysdatetime( NAVT_BYTE *value,
        NAVT_REQUESTED_DATA_TYPES *data)
{
    NAVT_STATUS status = NAVT_STATUS_OK;

    // NAVT_LOG_DECLARE_FUNCTION ("convert_to_sysdatetime");
    NAVT_LOG_ENTRY();

    if (NAVT_ParseUtcTime(value, &(data->sys_datetime))!= NAVT_STATUS_OK)
    {
        status = NAVT_STATUS_NOT_OK;
    }

    NAVT_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Values returned from navigator is:[%lu]", data->sys_datetime));

    NAVT_LOG_EXIT();

    return status;
}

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
NAVT_STATUS NAVT_ParseUtcTime(NAVT_BYTE *value,
        SYSTEMTIME_TIMEDATE *timedate)
{
    SYSTEMTIME_CLOCK_CALENDAR t;
    SYSTEM_STATUS status;
    NAVT_STATUS ret_status = NAVT_STATUS_OK;
    NAVT_BOOL reset_time = NAVT_FALSE;
    NAVT_UINT32 year = 1980u;
    NAVT_UINT32 month = 1u;
    NAVT_UINT32 day = 1u;
    NAVT_UINT32 hour = 0u;
    NAVT_UINT32 minute = 0u;
    NAVT_UINT32 second = 0u;
    NAVT_UINT32 hours = 0;
    NAVT_INT32 mins = 0;
    NAVT_INT32 offset_secs;
    NAVT_UBYTE z;
    NAVT_INT32 rv;

    // NAVT_LOG_DECLARE_FUNCTION ("NAVT_ParseUtcTime");
    NAVT_LOG_ENTRY();

    if (value != NULL)
    {
        rv = sscanf((const char *)value, "%4u-%2u-%2uT%2u:%2u:%2u%c",&year, &month, &day,
                &hour, &minute, &second,&z);

        if (rv <= 0)
        {
            ret_status = NAVT_STATUS_NOT_OK;
        }

        /* If sscanf fails, assume the outputs are untouched, and
         * write the default time. This also deals with missing
         * trailing fields. */
        t.year   = (NAVT_USHORT)year;
        t.month  = (NAVT_UBYTE)month;
        t.day    = (NAVT_UBYTE)day;
        t.hour   = (NAVT_UBYTE)hour;
        t.minute = (NAVT_UBYTE)minute;
        t.second = (NAVT_UBYTE)second;

        status = SYSTEMTIME_ConvertClockCalendarToTimeDate(&t, timedate);

        if (status != SYSTEMTIME_STATUS_OK)
        {
            ret_status = NAVT_STATUS_NOT_OK;
            reset_time = NAVT_TRUE;
        }
        else
        {
            if ((rv == 7) &&
                    ((z == '+') || (z == '-')))
            {
                /* Read time zone offset */
                rv = sscanf((const char *)(&value[20]), "%2u:%2u",
                        &hours, &mins);

                if (rv < 0)
                {
                    ret_status = NAVT_STATUS_NOT_OK;
                }
                else
                {
                    offset_secs = (NAVT_INT32)(((hours * 60) + mins) * 60);

                    if (z == '+')
                    {
                        /* 14:30:00Z is 18:30:00+04:00 */
                        status = SYSTEMTIME_AddSeconds(timedate, -offset_secs);
                    }
                    else /* (z == '-') */
                    {
                        /* 14:30:00Z is 10:30:00-04:00 */
                        status = SYSTEMTIME_AddSeconds(timedate, offset_secs);
                    }

                    if (status != SYSTEMTIME_STATUS_OK)
                    {
                        ret_status = NAVT_STATUS_NOT_OK;
                    }
                }
            }
            else if ((rv == 7) && ((z == 'Z') || (z == 'z')))
            {
                /* The time is already UTC */
            }
            else if (rv == 6)
            {
                /* Converts local time to UTC time. */
                status = SYSTEMTIME_LocalToUtc(timedate);

                if ((status != SYSTEMTIME_STATUS_OK) &&
                        (status != SYSTEMTIME_STATUS_LOCAL_TIME_AMBIGUOUS) &&
                        (status != SYSTEMTIME_STATUS_LOCAL_TIME_IMPOSSIBLE))
                {
                    ret_status = NAVT_STATUS_NOT_OK;
                }
            }
            else
            {
                ret_status = NAVT_STATUS_NOT_OK;
            }
        }
    }
    else
    {
        reset_time = NAVT_TRUE;
        ret_status = NAVT_STATUS_NOT_OK;
    }

    if (reset_time)
    {
        /* Output a default time */
        t.year   = 1980u;
        t.month  = 1u;
        t.day    = 1u;
        t.hour   = 0u;
        t.minute = 0u;
        t.second = 0u;

        status = SYSTEMTIME_ConvertClockCalendarToTimeDate(&t, timedate);
        if (status != SYSTEMTIME_STATUS_OK)
        {
            /* NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
               "Error setting default time",value, status)));*/
        }
    }

    NAVT_LOG_EXIT();

    return ret_status;
}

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
    NAVT_STATUS convert_to_sysstring
(NAVT_IN         NAVT_BYTE *string,
 NAVT_OUT        NAVT_REQUESTED_DATA_TYPES  *out)

{
    NAVT_STATUS result = NAVT_STATUS_NOT_OK;

    // NAVT_LOG_DECLARE_FUNCTION ("convert_to_sysstring");
    NAVT_LOG_ENTRY();

    result = Create_SystemString(string, &(out->sys_string));

    //printf("string handle in convert_to_sysstring is %u, string[%s]\n",out->sys_string, string);

    NAVT_LOG_EXIT();

    return result;
}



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
NAVT_STATUS parseandget_independent_prop(SYSTEMUTIL_XML_Node_t node,
                                         NAVT_BYTE *string,
                                         NAVT_UINT32 num_of_data,
                                         NAVT_REQ_PROPERTY_DATA_TYPE  resp_data_type,
                                         NAVT_REQUESTED_DATA_TYPES *data)
{
    NAVT_STATUS result = NAVT_STATUS_INVALID_PARAMS;
    SYSTEMUTIL_XML_NodeList_t nodeList = NULL;
    SYSTEMUTIL_XML_Node_t textNode = NULL;
    SYSTEMUTIL_XML_Node_t tmpNode = NULL;
    NAVT_BYTE *ret = NULL;
    NAVT_UINT32 icount = 0;
    NAVT_UINT32 property_count = 0;

    // NAVT_LOG_DECLARE_FUNCTION ("parseandget_independent_prop");
    NAVT_LOG_ENTRY();

    NAVT_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"string to be parsed is %s [%d]\n",string, resp_data_type));

    nodeList = SYSTEMUTIL_XML_Element_getElementsByTagName((SYSTEMUTIL_XML_Element_t ) node, (const NAVT_UBYTE * )string );

    if( nodeList == NULL )
    {
        NAVT_LOG_WARNING((NAV_TRACE_INFO_WARNING,"nodeList is NULL\n"));

        return result;
    }

    property_count = SYSTEMUTIL_XML_NodeList_length( nodeList );

    if(property_count < num_of_data)
    {
        /* PUT LOG */
        num_of_data = property_count;
    }

    for(icount = 0; icount < num_of_data; icount++)
    {
        if( ( tmpNode = SYSTEMUTIL_XML_NodeList_item( nodeList, icount ) ) == NULL )
        {
            NAVT_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                        "Error finding the  XML Node"));
            break;
        }

        textNode = SYSTEMUTIL_XML_Node_getFirstChild( tmpNode );

        NAVT_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Return String:%s", ret));

        ret = (NAVT_BYTE *)SYSTEMUTIL_XML_Node_getNodeValue( textNode );

        if(NULL == ret)
        {
            NAVT_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL, "Error NULL == ret"));
            break;
        }
		/*CQ1477913 : RootContainerBrowse*/
        result = NAVTOOLS_Convert_To_Required_Datatype(ret, resp_data_type, (data + icount));

    }

    SYSTEMUTIL_XML_NodeList_free( nodeList );

    NAVT_LOG_EXIT();

    return result;
}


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

    NAVT_STATUS get_total_count
(NAVT_IN         NAVT_ULONG  resp_handle,
 NAVT_OUT        NAVT_ULONG  *count)
{
    SYSTEMUTIL_XML_Document_t xml_doc;
    NAVT_BYTE *p_tmp_buf = NULL;
    NAVT_STATUS status = NAVT_STATUS_NOT_OK;

    xml_doc = Get_Xml_doc(resp_handle);

    p_tmp_buf = (NAVT_BYTE *) NAVT_GetFirstDocumentItem( (SYSTEMUTIL_XML_Document_t)xml_doc,
            "TotalMatches" );
    if(NULL != p_tmp_buf)
    {/* Object Found */
        (*count) = (NAVT_ULONG)atoi((const char *) p_tmp_buf);
        free(p_tmp_buf);

        status = NAVT_STATUS_OK;
    }/* Object NOT found */

    return status;
}

/******************************************************************************
 *
 *  Function Name : get_parsed_number_returned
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
NAVT_ULONG get_parsed_number_returned(NAVT_ULONG  resp_handle)
{
    /* Unmask Response handle, and then check(TODO masking and unmasking)*/
    if(resp_handle < NAVT_MAX_CLIENTS)
        return g_clients[resp_handle].number_returned;
    else
        return NAVT_INVALID_NUM;
}

/******************************************************************************
 *
 *  Function Name : get_parsed_result_pointer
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
SYSTEMUTIL_XML_Document_t get_parsed_result_pointer(NAVT_ULONG  resp_handle)
{
    /* Unmask Response handle, and then check(TODO masking and unmasking)*/
    if(resp_handle < NAVT_MAX_CLIENTS)
        return g_clients[resp_handle].result_obj_domtree;
    else
        return NULL;
}


/******************************************************************************
 *
 *  Function Name : get_parsed_container_list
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
SYSTEMUTIL_XML_NodeList_t get_parsed_container_list(NAVT_ULONG  resp_handle)
{
    /* Unmask Response handle, and then check(TODO masking and unmasking)*/
    if(resp_handle < NAVT_MAX_CLIENTS)
        return g_clients[resp_handle].container_list;
    else
        return NULL;
}

/******************************************************************************
 *
 *  Function Name : get_parsed_item_list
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
SYSTEMUTIL_XML_NodeList_t get_parsed_item_list(NAVT_ULONG  resp_handle)
{
    /* Unmask Response handle, and then check(TODO masking and unmasking)*/
    if(resp_handle < NAVT_MAX_CLIENTS)
        return g_clients[resp_handle].item_list;
    else
        return NULL;
}

/******************************************************************************
 *
 *  Function Name : get_parsed_container_returned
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
NAVT_ULONG get_parsed_container_returned(NAVT_ULONG  resp_handle)
{
    /* Unmask Response handle, and then check(TODO masking and unmasking)*/
    if(resp_handle < NAVT_MAX_CLIENTS)
        return g_clients[resp_handle].container_count;
    else
        return NAVT_INVALID_NUM;
}

/******************************************************************************
 *
 *  Function Name : get_parsed_item_returned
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
NAVT_ULONG get_parsed_item_returned(NAVT_ULONG  resp_handle)
{
    /* Unmask Response handle, and then check(TODO masking and unmasking)*/
    if(resp_handle < NAVT_MAX_CLIENTS)
        return g_clients[resp_handle].item_count;
    else
        return NAVT_INVALID_NUM;
}

/******************************************************************************
 *
 *  Function Name : list_available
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
NAVT_BOOL list_available(NAVT_ULONG  resp_handle)
{
    if(NAVT_INVALID_NUM != get_parsed_number_returned(resp_handle))
    {
        return NAVT_TRUE;
    }
    else
    {
        return NAVT_FALSE;
    }
}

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

    NAVT_STATUS get_num_returned
(NAVT_IN         NAVT_ULONG  resp_handle,
 NAVT_OUT        NAVT_ULONG  *count)
{
    SYSTEMUTIL_XML_Document_t xml_doc;
    NAVT_BYTE *p_tmp_buf = NULL;
    NAVT_STATUS status = NAVT_STATUS_NOT_OK;

    if(!list_available(resp_handle))
    {
        xml_doc = Get_Xml_doc(resp_handle);

        if(NULL != xml_doc)
        {
            p_tmp_buf = (NAVT_BYTE *) NAVT_GetFirstDocumentItem( (SYSTEMUTIL_XML_Document_t)xml_doc,
                    "NumberReturned" );
            if(NULL != p_tmp_buf)
            {/* Object Found */
                (*count) = (NAVT_ULONG)atoi((const char *) p_tmp_buf);
                free(p_tmp_buf);

                status = NAVT_STATUS_OK;
            }/* Object NOT found */
        }
    }
    else
    {
        (*count)  = get_parsed_number_returned(resp_handle);
        status = NAVT_STATUS_OK;
    }

    return status;
}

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
static SYSTEMUTIL_XML_Document_t get_result_pointer(SYSTEMUTIL_XML_Document_t xml_doc,
        SYSTEMUTIL_CTX_Context xml_context, NAVT_ULONG  resp_handle)
{
    NAVT_BYTE *p_tmp_buf = NULL;
    SYSTEMUTIL_XML_Document_t result_obj_domtree = NULL;

    // NAVT_LOG_DECLARE_FUNCTION ("get_result_pointer");
    NAVT_LOG_ENTRY();

    if(!list_available(resp_handle))
    {
        /* DIDL-Lite result parsing */
        p_tmp_buf = (NAVT_BYTE *)NAVT_GetFirstDocumentItem((SYSTEMUTIL_XML_Document_t)xml_doc,
                "Result");
        if(NULL != p_tmp_buf)
        {
            NAVT_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "result pointer is not NULL\n"));

            (void)SYSTEMUTIL_XML_ParseBuffer((const NAVT_UBYTE *)p_tmp_buf,
                                            &result_obj_domtree, xml_context);

            assign_global_result_pointer(result_obj_domtree,  resp_handle);

            free(p_tmp_buf);
        }
    }
    else
    {
        result_obj_domtree = get_parsed_result_pointer(resp_handle);
    }

    NAVT_LOG_EXIT();

    return result_obj_domtree;
}

/******************************************************************************
 *
 *  Function Name : assign_global_container_list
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
void assign_global_container_list( SYSTEMUTIL_XML_NodeList_t container_list, NAVT_ULONG  resp_handle)
{
    // NAVT_LOG_DECLARE_FUNCTION ("assign_global_container_list");
    NAVT_LOG_ENTRY();

    g_clients[resp_handle].container_list = container_list;

    NAVT_LOG_EXIT();

    return ;
}

/******************************************************************************
 *
 *  Function Name : assign_global_result_pointer
 *
 ******************************************************************************/
/*!
 *  \brief Gets the value of session specific parameter.
 *
 *     This API is used to set a properties.
 *     The property can be set either locally or at the server side.
 *     Present implementation will support setting only network properties.
 *     we can use this api to set network properties like last viewed position.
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
void assign_global_result_pointer( SYSTEMUTIL_XML_Document_t result_domtree, NAVT_ULONG resp_handle)
{
    // NAVT_LOG_DECLARE_FUNCTION ("assign_global_result_pointer");
    NAVT_LOG_ENTRY();

    g_clients[resp_handle].result_obj_domtree = result_domtree;

    NAVT_LOG_EXIT();

    return ;
}


/******************************************************************************
 *
 *  Function Name : assign_global_item_list
 *
 ******************************************************************************/
/*!
 *  \brief Gets the value of session specific parameter.
 *
 *     This API is used to set a properties.
 *     The property can be set either locally or at the server side.
 *     Present implementation will support setting only network properties.
 *     we can use this api to set network properties like last viewed position.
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
void assign_global_item_list( SYSTEMUTIL_XML_NodeList_t item_list, NAVT_ULONG   resp_handle)
{
    // NAVT_LOG_DECLARE_FUNCTION ("assign_global_item_list");
    NAVT_LOG_ENTRY();

    g_clients[resp_handle].item_list = item_list;

    NAVT_LOG_EXIT();

    return ;
}

/******************************************************************************
 *
 *  Function Name : assign_global_num_count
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
void assign_global_num_count( NAVT_ULONG  num_returned, NAVT_ULONG    resp_handle)
{
    // NAVT_LOG_DECLARE_FUNCTION ("assign_global_num_count");
    NAVT_LOG_ENTRY();

    g_clients[resp_handle].number_returned = num_returned;

    NAVT_LOG_EXIT();

    return ;
}

/******************************************************************************
 *
 *  Function Name : assign_global_container_count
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
void assign_global_container_count( NAVT_ULONG  container_count, NAVT_ULONG    resp_handle)
{
    // NAVT_LOG_DECLARE_FUNCTION ("assign_global_container_count");
    NAVT_LOG_ENTRY();

    g_clients[resp_handle].container_count = container_count;

    NAVT_LOG_EXIT();

    return ;
}

/******************************************************************************
 *
 *  Function Name : assign_global_item_count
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
void assign_global_item_count( NAVT_ULONG  item_count, NAVT_ULONG    resp_handle)
{
    // NAVT_LOG_DECLARE_FUNCTION ("assign_global_item_count");
    NAVT_LOG_ENTRY();

    g_clients[resp_handle].item_count = item_count;

    NAVT_LOG_EXIT();

    return ;
}


/******************************************************************************
 *
 *  Function Name : get_container_list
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
SYSTEMUTIL_XML_NodeList_t get_container_list(SYSTEMUTIL_XML_Document_t result_obj_domtree,
        NAVT_ULONG  resp_handle)
{
    SYSTEMUTIL_XML_NodeList_t container_list = NULL;

    // NAVT_LOG_DECLARE_FUNCTION ("get_container_list");
    NAVT_LOG_ENTRY();

    if(!list_available(resp_handle))
    {
        container_list = SYSTEMUTIL_XML_Document_getElementsByTagName( result_obj_domtree, (const NAVT_UBYTE * )"container" );

        assign_global_container_list(container_list, resp_handle);
    }
    else
    {
        container_list = get_parsed_container_list(resp_handle);
    }

    NAVT_LOG_EXIT();

    return container_list;
}

/******************************************************************************
 *
 *  Function Name : get_container_list_length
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
NAVT_ULONG get_container_list_length(SYSTEMUTIL_XML_NodeList_t container_list,
        NAVT_ULONG  resp_handle)
{
    NAVT_ULONG  container_count  = 0;

    if(!list_available(resp_handle))
    {
        container_count = SYSTEMUTIL_XML_NodeList_length( container_list );
        assign_global_container_count(container_count, resp_handle);

        return container_count;
    }
    else
    {
        return get_parsed_container_returned(resp_handle);
    }
}

/******************************************************************************
 *
 *  Function Name : get_item_list_length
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
NAVT_ULONG get_item_list_length(SYSTEMUTIL_XML_NodeList_t item_list,
        NAVT_ULONG  resp_handle)
{
    NAVT_ULONG  item_count  = 0;

    if(!list_available(resp_handle))
    {
        item_count = SYSTEMUTIL_XML_NodeList_length( item_list );
        assign_global_item_count(item_count, resp_handle);

        return item_count;
    }
    else
    {
        return get_parsed_item_returned(resp_handle);
    }
}

/******************************************************************************
 *
 *  Function Name : get_item_list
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
SYSTEMUTIL_XML_NodeList_t get_item_list(SYSTEMUTIL_XML_Document_t result_obj_domtree,
        NAVT_ULONG  resp_handle)
{
    SYSTEMUTIL_XML_NodeList_t item_list = NULL;

    // NAVT_LOG_DECLARE_FUNCTION ("get_item_list");
    NAVT_LOG_ENTRY();

    if(!list_available(resp_handle))
    {
        item_list = SYSTEMUTIL_XML_Document_getElementsByTagName( result_obj_domtree, (const NAVT_UBYTE * )"item" );
        assign_global_item_list(item_list,  resp_handle);
    }
    else
    {
        item_list = get_parsed_item_list(resp_handle);
    }

    NAVT_LOG_EXIT();

    return item_list;
}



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

    NAVT_STATUS get_container_count
(NAVT_IN         NAVT_ULONG  resp_handle,
 NAVT_OUT        NAVT_ULONG  *count)
{
    SYSTEMUTIL_XML_Document_t xml_doc;
    SYSTEMUTIL_CTX_Context xml_context;
    NAVT_STATUS status = NAVT_STATUS_OK;
    SYSTEMUTIL_XML_Document_t result_obj_domtree = NULL;
    SYSTEMUTIL_XML_NodeList_t container_list = NULL;

    xml_doc = Get_Xml_doc(resp_handle);

    xml_context = get_context(resp_handle);

    result_obj_domtree = get_result_pointer(xml_doc,xml_context,resp_handle);

    container_list = get_container_list( result_obj_domtree, resp_handle);
    if( NULL != container_list )
    {/* Object Found */
        (*count) =  get_container_list_length( container_list, resp_handle  );
    }/* Object NOT found */
    else
    {
        (*count) = 0;
    }

    return status;
}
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

    NAVT_STATUS get_item_count
(NAVT_IN         NAVT_ULONG  resp_handle,
 NAVT_OUT        NAVT_ULONG  *count)
{
    SYSTEMUTIL_XML_Document_t xml_doc;
    SYSTEMUTIL_CTX_Context xml_context;
    NAVT_STATUS status = NAVT_STATUS_OK;
    SYSTEMUTIL_XML_Document_t result_obj_domtree = NULL;
    SYSTEMUTIL_XML_NodeList_t item_list = NULL;

    xml_doc = Get_Xml_doc(resp_handle);

    xml_context = get_context(resp_handle);

    result_obj_domtree = get_result_pointer(xml_doc,xml_context,resp_handle);

    item_list = get_item_list( result_obj_domtree, resp_handle );
    if( NULL != item_list )
    {/* Object Found */
        (*count) = get_item_list_length(item_list, resp_handle);
    }/* Object NOT found */
    else
    {
        (*count) = 0;
    }

    return status;
}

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
NAVT_STATUS NAVTOOLS_API_Init()
{
    NAVT_STATUS status = NAVT_STATUS_NOT_OK;

    // NAVT_LOG_DECLARE_FUNCTION ("NAVTOOLS_API_Init");
    NAVT_LOG_ENTRY();

    /*Create the sync semaphore*/
    global_list_sem = OSSemCreate(1);

    if(NULL !=  global_list_sem)
    {
        status = NAVT_STATUS_OK;
    }

    NAVT_LOG_EXIT();

    return status;
}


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
NAVT_STATUS NAVTOOLS_API_UnInit()
{
    NAVT_STATUS status = NAVT_STATUS_OK;

    // NAVT_LOG_DECLARE_FUNCTION ("NAVTOOLS_API_UnInit");
    NAVT_LOG_ENTRY();

    /*delete the NAVT semaphore */

    NAVT_LOG_EXIT();

    return status;
}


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
(NAVT_IN         NAVT_ULONG  app_resp_handle,
 NAVT_IN         NAVT_ULONG  arg_index,
 NAVT_IN         NAVT_UINT32 num_of_data,
 NAVT_IN         NAVT_REQ_PROPERTY_TYPE property,
 NAVT_IN         NAVT_REQ_PROPERTY_DATA_TYPE  resp_data_type,
 NAVT_OUT        NAVT_REQUESTED_DATA_TYPES *data)
{
    SYSTEMUTIL_XML_Document_t xml_doc;
    SYSTEMUTIL_CTX_Context xml_context;
    NAVT_ULONG  num_returned = 0;
    SYSTEMUTIL_XML_Document_t result_obj_domtree = NULL;
    SYSTEMUTIL_XML_NodeList_t item_list = NULL;
    SYSTEMUTIL_XML_NodeList_t container_list = NULL;
    NAVT_UINT32 container_count = 0;
    NAVT_BOOL loop_cond = NAVT_FALSE;
    SYSTEMUTIL_XML_Node_t container_node = NULL;
    SYSTEMUTIL_XML_Node_t item_node = NULL;
    SYSTEMUTIL_XML_Node_t temp_node = NULL;
    NAVT_STATUS status = NAVT_STATUS_NOT_OK;
    NAVT_ULONG  resp_handle = 0;

    // NAVT_LOG_DECLARE_FUNCTION ("NAVTOOLS_API_GetParameter_AtIndex");
    NAVT_LOG_ENTRY();

    do
    {
        resp_handle = GetIndex_global_array(app_resp_handle);

        get_num_returned(resp_handle, &num_returned);

        if(num_returned >= arg_index && NULL != data)
        {
            xml_doc = Get_Xml_doc(resp_handle);

            xml_context = get_context(resp_handle);

            if( NULL == xml_doc || NULL == xml_context )
            {
                NAVT_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"invalid response handle\n"));
                break;
            }

            result_obj_domtree = get_result_pointer(xml_doc,xml_context,resp_handle);

            container_list = get_container_list(result_obj_domtree, resp_handle);

            if( NULL != container_list )
            {/* Object Found */
                container_count =  get_container_list_length(container_list, resp_handle);

                NAVT_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"container count is %d\n",container_count));
            }/* Object NOT found */

            if(container_count > arg_index)
            {
                container_node = SYSTEMUTIL_XML_NodeList_item( container_list, arg_index );

                temp_node = container_node;
            }
            else
            {
                item_list = get_item_list(result_obj_domtree, resp_handle);
                if( NULL != item_list )
                {/* Object Found */
                    /*item_count =  get_item_list_length(item_list, resp_handle);*/

                    item_node = SYSTEMUTIL_XML_NodeList_item( item_list, (arg_index - container_count) );

                    temp_node = item_node;
                }
            }

            /* check for limit of property_strings before accessing below */
            if(Check_for_independentProperty(property_strings[property].prop_string_value))
            {
                NAVT_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"parsing for independent property"));

                status = parseandget_independent_prop(temp_node, (NAVT_BYTE *)property_strings[property].prop_string_value, num_of_data, resp_data_type, data );
            }
            else
            {
                NAVT_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"parsing for dependent property\n"));
                status = parseandget_dependent_prop(temp_node, (NAVT_BYTE *)property_strings[property].prop_string_value, resp_data_type, data);
            }
        }
    }while(loop_cond);

    assign_global_num_count(num_returned, resp_handle);

    NAVT_LOG_EXIT();

    return status;
}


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
(NAVT_IN         NAVT_ULONG  app_resp_handle,
 NAVT_IN         NAVT_RESP_COUNT_TYPE  req_type_count,
 NAVT_OUT        NAVT_ULONG  *count)
{
    RESP_COUNT_HANDLER *count_handler = NULL;
    NAVT_STATUS result = NAVT_STATUS_INVALID_PARAMS;
    NAVT_ULONG  resp_handle;

    if( NULL == count)
    {
        /* PUT LOG */
        return result;
    }

    resp_handle = GetIndex_global_array(app_resp_handle);

    count_handler = resp_count_handler;
    while(NULL != count_handler->resp_handler)
    {
        if(req_type_count == count_handler->resp_count_type)
        {
            result = (*count_handler->resp_handler)(resp_handle, count);

            break;
        }
        else
        {
            count_handler++;
        }
    }

    return result;
}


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
(NAVT_IN         NAVT_ULONG  resp_handle)
{
    NAVT_ULONG icount;
    NAVT_STATUS status = NAVT_STATUS_NOT_OK;
    NAVT_BOOL loop_cond = NAVT_FALSE;

    do
    {
        /* Wait for the global_list_sem synchronisation semaphore */
        NAVTOOLS_SemLock();

        for(icount = 0; icount < NAVT_MAX_CLIENTS; icount++)
        {
            if(NAVT_TRUE == g_clients[icount].in_use &&
                    resp_handle == g_clients[icount].handle)
            {
                g_clients[icount].in_use = NAVT_FALSE;
                g_clients[icount].handle = NAVT_INVALID_NUM;  /* make this to generate unique handle */
                g_clients[icount].number_returned = NAVT_INVALID_NUM;
                g_clients[icount].container_count = NAVT_INVALID_NUM;
                g_clients[icount].item_count = NAVT_INVALID_NUM;

                /* Free the XML Memory */
                SYSTEMUTIL_XML_NodeList_free( g_clients[icount].item_list );
                SYSTEMUTIL_XML_NodeList_free( g_clients[icount].container_list );
                SYSTEMUTIL_XML_Document_free(g_clients[icount].result_obj_domtree );
                SYSTEMUTIL_XML_Document_free(g_clients[icount].system_xml);

                g_clients[icount].item_list = NULL;
                g_clients[icount].container_list = NULL;
                g_clients[icount].result_obj_domtree = NULL;
                g_clients[icount].system_xml = NULL;
                g_clients[icount].xml_ctx = NULL;

                status = NAVT_STATUS_OK;
                break;
            }
        }
        /* Now return the semaphore back to the system */
        NAVTOOLS_SemUnLock();
    }while(loop_cond);

    return status;
}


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
 *
 *  \return #NAV_STATUS_OK on successful execution.
 *  \return Other #NAV_STATUS_NOK value if an error occured.
 *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters(sys_xml/resp_handle NULL)
 *
 ******************************************************************************/

    NAVT_STATUS NAVTOOLS_API_GetFreeSlot
(NAVT_IN_OUT     NAVT_ULONG  *resp_handle,
 NAVT_IN         SYSTEMUTIL_XML_Document_t  sys_xml,
 NAVT_IN         SYSTEMUTIL_CTX_Context xml_context)
{
    NAVT_ULONG icount;
    NAVT_STATUS status = NAVT_STATUS_NOT_OK;
    NAVT_BOOL loop_cond = NAVT_FALSE;

    do
    {
        if(NULL == resp_handle || NULL == sys_xml || NULL == xml_context)
        {
            status = NAVT_STATUS_INVALID_PARAMS;
            break;
        }

        /* Wait for the global_list_sem synchronisation semaphore */
        NAVTOOLS_SemLock();

        for(icount = 0; icount < NAVT_MAX_CLIENTS; icount++)
        {
            if(NAVT_TRUE != g_clients[icount].in_use)
            {
                global_num_generator++;
                g_clients[icount].in_use = NAVT_TRUE;
                g_clients[icount].handle = global_num_generator;  /* make this to generate unique handle */
                g_clients[icount].number_returned = NAVT_INVALID_NUM;
                g_clients[icount].container_count = NAVT_INVALID_NUM;
                g_clients[icount].item_count = NAVT_INVALID_NUM;
                g_clients[icount].container_list = NULL;
                g_clients[icount].item_list = NULL;
                g_clients[icount].system_xml = sys_xml;
                g_clients[icount].xml_ctx = xml_context;

                (*resp_handle) = global_num_generator;

                status = NAVT_STATUS_OK;

                break;
            }
        }

        /* Now return the semaphore back to the system */
        NAVTOOLS_SemUnLock();
    }while(loop_cond);

    return status;
}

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
 *
 *  \return #NAV_STATUS_OK on successful execution.
 *  \return Other #NAV_STATUS_NOK value if an error occured.
 *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters(sys_xml/resp_handle NULL)
 *
 ******************************************************************************/
NAVT_STATUS NAVTOOLS_API_GetProperty_count (NAVT_IN         NAVT_ULONG  app_resp_handle,
        NAVT_IN         NAVT_ULONG  arg_index,
        NAVT_IN         NAVT_REQ_PROPERTY_TYPE property,
        NAVT_OUT        NAVT_ULONG  *count)
{
    SYSTEMUTIL_XML_Document_t xml_doc;
    SYSTEMUTIL_CTX_Context xml_context;
    NAVT_ULONG  num_returned = 0;
    SYSTEMUTIL_XML_Document_t result_obj_domtree = NULL;
    SYSTEMUTIL_XML_NodeList_t item_list = NULL;
    SYSTEMUTIL_XML_NodeList_t container_list = NULL;
    NAVT_UINT32 container_count = 0;
    NAVT_BOOL loop_cond = NAVT_FALSE;
    SYSTEMUTIL_XML_Node_t container_node = NULL;
    SYSTEMUTIL_XML_Node_t item_node = NULL;
    SYSTEMUTIL_XML_Node_t temp_node = NULL;
    NAVT_STATUS status = NAVT_STATUS_NOT_OK;
    NAVT_ULONG  resp_handle = 0;

    // NAVT_LOG_DECLARE_FUNCTION ("NAVTOOLS_API_GetProperty_count");
    NAVT_LOG_ENTRY();
    do
    {
        if( NULL == count)
        {
            NAVT_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "memory allocation for response is NULL\n"));

            break;
        }

        resp_handle = GetIndex_global_array(app_resp_handle);

        if(NAVT_STATUS_OK != get_num_returned(resp_handle, &num_returned))
        {
            NAVT_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "invalid response handle/xml"));
            break;
        }

        NAVT_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "number of results returned is %d\n",num_returned));

        if(num_returned >= arg_index)
        {
            xml_doc = Get_Xml_doc(resp_handle);

            xml_context = get_context(resp_handle);

            NAVT_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "context is %x and xml doc is %x\n",xml_context, xml_doc));

            if(NULL == xml_doc || NULL == xml_context)
            {
                NAVT_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                            "context/doc is NULL"));
                break;
            }
            result_obj_domtree = get_result_pointer(xml_doc,xml_context,resp_handle);

            container_list = get_container_list( result_obj_domtree, resp_handle);
            if( NULL != container_list )
            {/* Object Found */
                container_count =  get_container_list_length( container_list, resp_handle);

            }/* Object NOT found */

            if(container_count > arg_index)
            {
                container_node = SYSTEMUTIL_XML_NodeList_item( container_list, arg_index );

                temp_node = container_node;
            }
            else
            {
                item_list = get_item_list( result_obj_domtree, resp_handle);
                if( NULL != item_list )
                {/* Object Found */
                    /*item_count =  get_item_list_length( item_list, resp_handle);*/

                    item_node = SYSTEMUTIL_XML_NodeList_item( item_list, (arg_index - container_count) );

                    temp_node = item_node;
                }
            }
            /* check for limit of property_strings before accessing below */
            if(Check_for_independentProperty(property_strings[property].prop_string_value))
            {
                status = get_independent_prop_count(temp_node, property_strings[property].prop_string_value, count);
            }
            else
            {
                status = parseandget_dependent_prop(temp_node,
                        (NAVT_BYTE *)property_strings[property].prop_string_value,
                        DATATYPE_SYSTEM_STRING,
                        (NAVT_REQUESTED_DATA_TYPES *)count);
                if( NAVT_STATUS_OK == status )
                {
                    Destroy_SystemString((SYSTEMSTRING_Handle)(*count));
                    (*count) = 1;   /* dependent properties will not be more than 1 */
                }
            }
        }
    }while(loop_cond);

    assign_global_num_count(num_returned, resp_handle);

    NAVT_LOG_EXIT();

    return status;
}

/*******************************************************************************
 *
 *  Function Name : NAVT_Debug
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  @param[in]   Filename    file name of the log.
 *  @param[in]   nLine       line number in the file
 *  @param[in]   fun_name    function name
 *  @param[in]   msg         actual debug message.
 *
 *  \return         none
 *
 ******************************************************************************/
void NAVT_Debug(const char* Filename, const char * fun_name, NAVT_LONG nLine, NAVT_ULONG flags,const char *msg, ...)
{
    /* The function MWServicesDebug takes a variable number of arguments but since we are
       doing a nested function call we build the arguments here */

    va_list argptr;
    char message[MW_SERVICES_LOG_BUFFER_LENGTH];

    va_start(argptr, msg);

    /* here we truncate the message if it is greater than MW_SERVICES_LOG_BUFFER_LENGTH */
    vsnprintf(message, MW_SERVICES_LOG_BUFFER_LENGTH, msg, argptr);

    va_end(argptr);

    MWServicesDebug(MW_SERVICES_NAV, Filename, nLine, fun_name, message);
    flags = flags; /*To avoid PC Lint warnings*/
}

/*******************************************************************************
 *
 *  Function Name : NAVT_PORT_malloc
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return
 *
 ******************************************************************************/
void* NAVT_PORT_malloc(NAVT_ULONG num_of_bytes)
{
    return(APIPseudoMalloc(num_of_bytes));
}


/*******************************************************************************
 *
 *  Function Name : NAVT_PORT_free
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return
 *
 ******************************************************************************/
void NAVT_PORT_free(void *mem_addr)
{
    APIPseudoFree(mem_addr);
}

/*******************************************************************************
 *
 *  Function Name : NAVTOOLS_SemLock
 *
 *******************************************************************************/
/*!
 *  \brief    :
 *
 *  \param[in]: None
 *
 *  \return   :
 *******************************************************************************/
static void NAVTOOLS_SemLock(void)
{
    NAVT_UBYTE error_flag;
    NAV_Lock(global_list_sem, OS_NO_TIMEOUT, &error_flag);
}

/*******************************************************************************
 *
 *  Function Name : NAV_BROWSEMGR_SemUnLock
 *
 *******************************************************************************/
/*!
 *  \brief    :
 *
 *  \param[in]: None
 *
 *  \return   :
 *******************************************************************************/
static void NAVTOOLS_SemUnLock(void)
{
    (void)NAV_UnLock(global_list_sem);
}



