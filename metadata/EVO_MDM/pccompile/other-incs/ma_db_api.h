/*
   Copyright (c) NDS Limited Now part of Cisco: 2012

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#ifndef _MA_DB_API_H_
#define _MA_DB_API_H_

#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
//#include "data_util_api.h"
#include "ma_db_common.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned int  MA_DB_UINT32;
typedef int  MA_DB_INT32;
typedef signed char MA_DB_BYTE;
typedef signed short  MA_DB_SHORT;
typedef unsigned char MA_DB_UBYTE;
typedef unsigned short MA_DB_USHORT;

typedef signed long MA_DB_LONG;
typedef unsigned long MA_DB_ULONG;

 /*! \brief  boolean types */
 typedef enum MA_DB_bool
 {
     MA_DB_FALSE,
     MA_DB_TRUE
 } MA_DB_BOOL;

 typedef MA_DB_ULONG MA_DB_RESPONSE_HANDLE;

 typedef MA_DB_ULONG MA_DB_OBJECT_HANDLE;

 #define MA_DB_MAX_STR_LEN (256)  /*!< @brief Maximum Length of string */

/* Name of the containers from root till dynamic level */
#define MA_DB_ROOT_CONT_ID               ("0")
#define MA_DB_CONTAINER_ID_HN            ("/hn/")
#define MA_DB_CONTAINER_ID_AUDIO         ("/hn/Audio/")
#define MA_DB_CONTAINER_ID_VIDEO         ("/hn/Video/")
#define MA_DB_CONTAINER_ID_AUDIO_TITLE   ("/hn/Audio/Title/")
#define MA_DB_CONTAINER_ID_AUDIO_GENRE   ("/hn/Audio/Genre/")
#define MA_DB_CONTAINER_ID_VIDEO_TITLE   ("/hn/Video/Title/")
#define MA_DB_CONTAINER_ID_VIDEO_GENRE   ("/hn/Video/Genre/")

#define MA_DB_CONTAINER_NAME_ROOT          ("/")
#define MA_DB_CONTAINER_NAME_HN            ("Hn")
#define MA_DB_CONTAINER_NAME_AUDIO         ("Audio")
#define MA_DB_CONTAINER_NAME_VIDEO         ("Video")
#define MA_DB_CONTAINER_NAME_AUDIO_TITLE   ("Audio_Title")
#define MA_DB_CONTAINER_NAME_AUDIO_GENRE   ("Audio_Genre")
#define MA_DB_CONTAINER_NAME_VIDEO_TITLE   ("Video_Title")
#define MA_DB_CONTAINER_NAME_VIDEO_GENRE   ("Video_Genre")

#define MA_DB_LOCAL_AGGREG_SERVER_UDN           ("AGGR")

typedef SYSTEM_STATUS MA_DB_STATUS;

/*Search and Browse */

typedef enum _MA_DB_SORT_ORDER {
    MA_DB_SORT_ORDER_UNDEF,
    MA_DB_SORT_ORDER_ASCENDING,
    MA_DB_SORT_ORDER_DESCENDING
} MA_DB_SORT_ORDER;

typedef enum _MA_DB_SORT_FIELD_ {
    /*ALL: Cross Category search: Search across Audio, Video etc*/
    /*Not Supported right now */

    /*AUDIO */
    MA_DB_SORT_FIELD_AUDIO_TITLE,
    MA_DB_SORT_FIELD_AUDIO_RATING,
    MA_DB_SORT_FIELD_AUDIO_DURATION,
    MA_DB_SORT_FIELD_AUDIO_GENRE,

    /*VIDEO */
    MA_DB_SORT_FIELD_VIDEO_TITLE,
    MA_DB_SORT_FIELD_VIDEO_RATING,
    MA_DB_SORT_FIELD_VIDEO_DURATION,
    MA_DB_SORT_FIELD_VIDEO_GENRE,
    MA_DB_SORT_FIELD_VIDEO_ACTOR,
    MA_DB_SORT_FIELD_VIDEO_DIRECTOR
} MA_DB_SORT_FIELD;

typedef struct _ma_db_sort_criterion {
    MA_DB_SORT_FIELD field_type;
    MA_DB_SORT_ORDER order_type;
} MA_DB_SORT_CRITERION;

#define MA_DB_MAX_SORT_CRITERIA (5)

typedef struct ma_db_sort_criteria_list {
    MA_DB_SORT_CRITERION criteria[MA_DB_MAX_SORT_CRITERIA];
    MA_DB_ULONG num_sort_criteria;
} MA_DB_SORT_CRITERIA_LIST;

/*! @brief Enumeration listing the possible operations on parameters. */
typedef enum MA_DB_PARAMETER_LOGIC_OPERATOR_
{
    MA_DB_PARAMETER_LOGIC_OPERATOR_NONE,                       /*!< @brief No Operator. */
    MA_DB_PARAMETER_LOGIC_OPERATOR_AND,                        /*!< @brief And operator. */
    MA_DB_PARAMETER_LOGIC_OPERATOR_OR,                         /*!< @brief OR operator. */
    MA_DB_PARAMETER_LOGIC_OPERATOR_LAST_VALUE                  /*!< @brief Last value of Parameter Operator type. */
}MA_DB_PARAMETER_LOGIC_OPERATOR;

/*! @brief Enumeration listing the possible operations on parameters. */
typedef enum MA_DB_PARAMETER_MATH_OPERATOR_
{
    MA_DB_PARAMETER_MATH_OPERATOR_UNDEF,                      /*!< @brief Undefined Parameter Operator. */
    MA_DB_PARAMETER_MATH_OPERATOR_NONE,                       /*!< @brief No operator. */
    MA_DB_PARAMETER_MATH_OPERATOR_EQUALS_TO,                  /*!< @brief Equals To Operator. */
    MA_DB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO,               /*!< @brief Not Equal To Operator. */
    MA_DB_PARAMETER_MATH_OPERATOR_GREATER_THAN,               /*!< @brief Greater Than operator. */
    MA_DB_PARAMETER_MATH_OPERATOR_GREATER_THAN_OR_EQUALS_TO,  /*!< @brief Greater Than OR Equals To operator. */
    MA_DB_PARAMETER_MATH_OPERATOR_LESS_THAN,                  /*!< @brief Lesser Than operator. */
    MA_DB_PARAMETER_MATH_OPERATOR_LESS_THAN_OR_EQUALS_TO,     /*!< @brief Lesser Than OR Equals To operator. */
    MA_DB_PARAMETER_MATH_OPERATOR_CONTAINS,                   /*!< @brief Contains operator. used for partial string */
    MA_DB_PARAMETER_MATH_OPERATOR_NOT_CONTAIN,                /*!< @brief Does not Contain operator. used for string */
    MA_DB_PARAMETER_MATH_OPERATOR_LAST_VALUE                  /*!< @brief Last value of Parameter Operator type. */
}MA_DB_PARAMETER_MATH_OPERATOR;

/*! Object response type specified in MA_DB_Browse API which specifies
   whether only container/item or both are required in the response */
typedef enum _MA_DB_RESP_TYPE{
    MA_DB_RESP_TYPE_CONTAINERS,
    MA_DB_RESP_TYPE_ITEMS,
    MA_DB_RESP_TYPE_BOTH
} MA_DB_RESP_TYPE;

/** @brief Values describing the status of the recording request*/
typedef enum _MA_DB_RECORD_STATUS_ {
    MA_DB_RECORD_STATUS_ILLEGAL           = 0,    /*!< @brief No available status*/
    MA_DB_RECORD_STATUS_TO_RECORD         = 1,    /*!< @brief Event booked for recording*/
    MA_DB_RECORD_STATUS_STARTING_RECORD   = 2,    /*!< @brief Event is starting record process*/
    MA_DB_RECORD_STATUS_RECORDING         = 3,    /*!< @brief Event is currently recording */
    MA_DB_RECORD_STATUS_ENDING_RECORD     = 4,    /*!< @brief Event is ending recording process*/
    MA_DB_RECORD_STATUS_ENDED             = 5,    /*!< @brief Event recording has ended */
    MA_DB_RECORD_STATUS_SUSPENDED         = 7,    /*!< @brief Event recording is temporarily suspended */
    MA_DB_RECORD_STATUS_FAILED            = 8,    /*!< @brief Event recording failed */
    MA_DB_RECORD_STATUS_LAST                      /*!< @brief Dummy last value */
} MA_DB_RECORD_STATUS;

typedef enum _MA_DB_COTENT_STATUS
{

    MA_DB_CONTENT_STATUS_ILLEGAL       = 0,    /*!< @brief No available status*/
    MA_DB_CONTENT_STATUS_NO_CONTENT    = 1,    /*!< @brief No content available*/
    MA_DB_CONTENT_STATUS_PARTIAL       = 2,    /*!< @brief Only part of the content is available */
    MA_DB_CONTENT_STATUS_ALL           = 3,    /*!< @brief All content so far is available */
    MA_DB_CONTENT_STATUS_CORRUPTED     = 5,    /*!< @brief Content is corrupted and cannot be accessed */
    MA_DB_CONTENT_STATUS_LAST                  /*!< @brief Dummy last value */
}MA_DB_CONTENT_STATUS;

typedef enum _MA_DB_BOOKING_TYPE_ {
    MA_DB_BOOK_TYPE_UNDEF       = 0,        /*!< @brief Undefined type */
    MA_DB_BOOK_TYPE_REMINDER    = 1,        /*!< @brief reminder  */
    MA_DB_BOOK_TYPE_RECORDING   = 2,        /*!< @brief recording */
    MA_DB_BOOK_TYPE_SW_DOWNLOAD = 3,        /*!< @brief software download  */
    MA_DB_BOOK_TYPE_DOWNLOAD    = 4,        /*!< @brief download  */
    MA_DB_BOOK_TYPE_LAST        = 5,        /*!< @brief */
}MA_DB_BOOKING_TYPE;


typedef enum _MA_DB_BASE_BOOKING_TYPE_ {
    MA_DB_BASE_BOOKING_TYPE_UNDEF    = 0,   /*!< @brief Undefined type */
    MA_DB_BASE_BOOKING_TYPE_TIMER    = 1,   /*!< @brief Time based booking */
    MA_DB_BASE_BOOKING_TYPE_EPG      = 2,   /*!< @brief EPG based booking */
    MA_DB_BASE_BOOKING_TYPE_DOWNLOAD = 3,   /*!< @brief On demand booking */
}MA_DB_BASE_BOOKING_TYPE;


typedef enum _MA_DBBOOKING_SOURCE_ {
    MA_DB_BOOKING_SOURCE_UNDEF             = 0,  /*!< @brief Undefined type */
    MA_DB_BOOKING_SOURCE_USER              = 1,  /*!< @brief User booking type */
    MA_DB_BOOKING_SOURCE_REMOTE            = 2,  /*!< @brief Remote bookin  type */
    MA_DB_BOOKING_SOURCE_BOOKABLE_PROMO    = 3,  /*!< @brief Promo booking type */
    MA_DB_BOOKING_SOURCE_PUSH_SIGNUP       = 4,  /*!< @brief XPUSH signup  type */
    MA_DB_BOOKING_SOURCE_SERIES_SIGNUP     = 5,  /*!< @brief Series signup type */
    MA_DB_BOOKING_SOURCE_TIME_BASED_SIGNUP = 6,  /*!< @brief TBR booking type */
    MA_DB_BOOKING_SOURCE_DYNAMIC           = 7,  /*!< @brief Dynamic booking type */
}MA_DB_BOOKING_SOURCE;

typedef enum _ma_db_property_id
{
    MA_DB_PROPERTY_UNDEF = 0,
    MA_DB_PROPERTY_OBJECT_TYPE = 1,                     /* Object type. Refer #MA_DB_OBJECT_TYPE. */
    MA_DB_PROPERTY_OBJ_ID = 2,                          /* @id*/
    MA_DB_PROPERTY_PARENT_ID = 3,                       /* @parentId*/
    MA_DB_PROPERTY_CHILD_COUNT = 4,                     /* @childcount */
    MA_DB_PROPERTY_TITLE = 5,                           /* dc:title */
    MA_DB_PROPERTY_CLASS = 6,                           /* upnp:class */
    MA_DB_PROPERTY_DESCRIPTION = 7,                     /* dc:description */
    MA_DB_PROPERTY_RATING = 8,                          /* upnp:rating */
    MA_DB_PROPERTY_RATING_TYPE = 9,                     /* upnp:rating@type*/
    MA_DB_PROPERTY_LONG_DESCRIPTION = 10,                /* upnp:longDescription */
    MA_DB_PROPERTY_ICON = 11,                            /* upnp:icon */
    MA_DB_PROPERTY_PRICE = 12,                           /* upnp:price */
    MA_DB_PROPERTY_ACTOR = 13,                           /* upnp:actor */
    MA_DB_PROPERTY_DIRECTOR = 14,                        /* upnp:director */
    MA_DB_PROPERTY_RES = 15,                             /* res */
    MA_DB_PROPERTY_RES_DURATION = 16,                    /* res@duration */
    MA_DB_PROPERTY_RES_PROTOCOL_INFO = 17,               /* res@protocolinfo*/
    MA_DB_PROPERTY_RES_SIZE = 18,                        /* res@size */
    MA_DB_PROPERTY_RES_BITRATE = 19,                     /* res@bitrate */
    MA_DB_PROPERTY_RES_RESOLUTION = 20,                  /* res@resolution */
    MA_DB_PROPERTY_ALBUM_ART_URI = 21,                   /* upnp:albumArtURI*/
    MA_DB_PROPERTY_UPNP_GENRE = 22,                      /* upnp:genre */
    MA_DB_PROPERTY_UPNP_GENRE_ID  = 23,                   /* upnp:genre@id */
    MA_DB_PROPERTY_PUBLISHER = 24,                       /* dc:publisher */
    MA_DB_PROPERTY_LANGUAGE = 25,                        /* dc:language */
    MA_DB_PROPERTY_RELATION = 26,                        /* dc:relation */
    MA_DB_PROPERTY_RIGHTS = 27,                          /* upnp:rights */
    MA_DB_PROPERTY_PRODUCER = 28,                        /* upnp:producer */
    /*Properties required for GSA Start*/
    MA_DB_PROPERTY_SORT_TITLE = 29,
    MA_DB_PROPERTY_COMPOSER = 30,
    MA_DB_PROPERTY_TRACK_NUMBER = 31,                   /* upnp:originalTrackNumber */
    MA_DB_PROPERTY_LYRICS_URI = 32,                     /* upnp:lyricsURI */
    MA_DB_PROPERTY_DATE = 33,                           /* dc:date */
    MA_DB_PROPERTY_SERIES_TITLE = 34,                   /* upnp:seriesTitle */
    MA_DB_PROPERTY_EPISODE_NUMBER = 35,                 /* upnp:episodeNumber */
    MA_DB_PROPERTY_THUMBNAIL_URI = 36,
    MA_DB_PROPERTY_GENRE_EXTENDED = 37,                 /* upnp:genre@extended */
    MA_DB_PROPERTY_YEAR_OF_RELEASE = 38,
    MA_DB_PROPERTY_USER_RATING = 39,
    /*Properties required for GSA End*/
    MA_DB_PROPERTY_OBJ_UDN = 40,
    /* MDM props start */
    MA_DB_PROPERTY_RECORD_STATUS = 41,                  /* vx:X_recStatus*/
    MA_DB_PROPERTY_CONTENT_STATUS = 42,                 /* vx:X_recStatus@contentStatus*/
    MA_DB_PROPERTY_BOOKING_TYPE = 43,                   /* vx:X_bookingType */
    MA_DB_PROPERTY_BASE_TYPE = 44,                      /* vx:X_baseType */
    MA_DB_PROPERTY_SERIES_ID = 45,                      /* upnp:seriesID */
    MA_DB_PROPERTY_BOOKING_SOURCE = 46,                 /* vx:X_bookingSource */
    MA_DB_PROPERTY_VIEWED_FLAG = 47,                    /* vx:X_isViewed */
    MA_DB_PROPERTY_FRIENDLY_NAME = 48,
    MA_DB_PROPERTY_EVENT_REF = 49,
                     /* upnp:programID */
    /* MDM props end */
    MA_DB_PROPERTY_MAX_VALUE = 0xFFFF
}MA_DB_PROPERTY_ID;

#define MA_DB_MAX_LEN_STRING_DATA (256)

typedef struct _MA_DB_STRING {
    char data[MA_DB_MAX_LEN_STRING_DATA];
    MA_DB_ULONG len;
} MA_DB_STRING;

typedef enum MA_DB_STRING_TYPE_
{
    MA_DB_STRING_TYPE_UNDEF          = 0,  /*!< @brief Undefined String type. */
    MA_DB_STRING_TYPE_PLAIN_STRING   = 1,  /*!< @brief Character Pointer used to set strings. */
    MA_DB_STRING_TYPE_SYSTEM_STRING  = 2,  /*!< @brief System String Library used to set strings. */
    MA_DB_STRING_TYPE_LAST_VALUE     = 3,  /*!< @brief Last Value of String Type. */
}MA_DB_STRING_TYPE;

/*! @brief Structure used to set variable length string. */
typedef struct MA_DB_PLAIN_STRING_
{
    char       *pString;        /*!< @brief Pointer to the pString. */
    uint32_t    string_len;     /*!< @brief Length of the pString in bytes. */
}MA_DB_PLAIN_STRING;

/*! @brief Handle to a string defined using the SYSTEM STRING library. */
typedef SYSTEMSTRING_Handle MA_DB_SYSTEM_STRING;

/*! @brief Structure used for setting string-type Search Parameters or Result fields. */
typedef struct MA_DB_STRING_DATA_
{
    MA_DB_STRING_TYPE string_type;                   /*!< @brief String Type set in the union. */

    /*! @brief String Data. */
    union
    {
        MA_DB_PLAIN_STRING  plain_string;            /*!< @brief Variable Length String. */
        MA_DB_SYSTEM_STRING system_string;           /*!< @brief String defined using SYSTEM STRING Library. */
    }string_data;
}MA_DB_STRING_DATA;

/* All the handle needs to be freed by the client to DB Manager.*/
typedef union _ma_db_requested_data_
{
    MA_DB_UBYTE  char_value;
    MA_DB_ULONG  ulong_value;
    MA_DB_BOOL bool_value;
    MA_DB_STRING_DATA string;
    SYSTEMLOCATOR_Handle sys_locator;
    SYSTEMTIME_TIMEDATE sys_datetime;
}MA_DB_REQUESTED_DATA;

/* Container ID and Item ID */
typedef MA_DB_STRING MA_DB_CONTAINER_ID;
typedef MA_DB_STRING MA_DB_ITEM_ID;

/* Request parameters need to be filled for Browse Request. */
typedef struct _MA_DB_BROWSE_REQUEST_PARAMS {
        MA_DB_CONTAINER_ID id;                 /* Container ID */
        MA_DB_ULONG starting_index;            /* Index to begin with */
        MA_DB_ULONG num_requested_items;       /* Num of items required */
        MA_DB_SORT_CRITERION sort_criteria;    /* Sort criteria */
        MA_DB_RESP_TYPE resp_type;             /* Type of the response required */
        void *cookie;                          /* Future use */
} MA_DB_BROWSE_REQUEST_PARAMS;

/* DB Response provided in DB_Browse */
typedef struct _MA_DB_Response_
{
    MA_DB_ULONG            total_count;  /* Total Number of Objects in container */
    MA_DB_ULONG            count;        /* Total Number of Objects in list */
    MA_DB_RESPONSE_HANDLE  resp_handle;  /* Response handle */
}MA_DB_RESPONSE;

typedef enum ma_db_object_type
{
    MA_DB_CDS_UNDEF,
    MA_DB_CDS_CONTAINER,
    MA_DB_CDS_AUDIO_ITEM,
    MA_DB_CDS_VIDEO_ITEM,
} MA_DB_OBJECT_TYPE;

/* DB Filter Params */
typedef struct _ma_db_filter_params
{
   MA_DB_PROPERTY_ID property;
   MA_DB_REQUESTED_DATA request_value;
}MA_DB_FILTER_PARAMS;

typedef struct ma_db_obj_list_req_info
{
    MA_DB_OBJECT_TYPE object_type;
    MA_DB_ULONG num_of_filter_params;
    MA_DB_FILTER_PARAMS *filter_params;
    MA_DB_ULONG request_count;
    MA_DB_ULONG req_indx;
    MA_DB_RESPONSE_HANDLE resp_handle;
}MA_DB_OBJ_LIST_REQUEST_INFO;


/* APIs exposed */

/* Summary: Initilize DB Helper
 * Precondition: XTV should be up so that db actions can be performed
 * Postcondition: DB Initialized, semaphore, individual tables created, internal data
   structures initialized
 * Arguments
 *  dbName: Name of the DB to create(An existing db will be opened)
 * Return values:
 *  MA_DB_STATUS_OK: success;
 *  MA_DB_STATUS_DB_OPEN_FAILED: DB Open FAILURE
 *  MA_DB_STATUS_CONFIG_FAILURE: DB Configuration options could not be set
 */
MA_DB_STATUS MA_DB_Init(void);

/* Summary: Term the DB Helper. Should be called when DB Helper needs to be disabled
   for example during shutdown
 * Precondition: DB init has already been called
 * Postcondition: DB internal structures and DB is closed, stats reset, semaphore destroyed
 * Arguments: None
 * Return Values:
    MA_DB_STATUS_OK: successful
    MA_DB_STATUS_DB_CLOSE_FAILED: Failure closing DB.
    MA_DB_STATUS_DB_NOT_INITIALIZED: DB Helper not initialized
    MA_DB_SEM_DELETE_FAILURE: Failure deleting semaphore
 */
MA_DB_STATUS MA_DB_Term(void);


/* Summary: Get one level of children below the current folder
   Precondition: DB Helper has been initialized.
   Postcondition: Container's children populated in object list
   Arguments:
        p_request->id: IN: Container id of the container to be browsed. Container id of Root is "//"
        p_request->index: IN: Index to begin with
        p_request->num_requested_items: IN: No of items/containers required to be filled in
        p_request->sort_criteria: IN: Sort criteria
        p_request->resp_type: Response type required as Containers/Items/Both.
        p_response->total_count: OUT: Total count of items in DB
        p_response->count: OUT : Filled count for this request instance
        p_response->resp_handle : OUT : Response handle
   Return Value:
    MA_DB_STATUS_OK - if success
    Others - if failed
*/
MA_DB_STATUS MA_DB_Browse(MA_DB_BROWSE_REQUEST_PARAMS* p_request, MA_DB_RESPONSE* p_response);

/* Summary: Retrieve the metadata for the given container or Item.
   Arguments:
    MA_DB_STRING object_id: IN : Container ID or Item ID
    MA_DB_ULONG resp_handle: OUT:response handle created for the requested Item or Container
*/
MA_DB_STATUS MA_DB_Retrieve_Metadata(char *object_id, MA_DB_RESPONSE_HANDLE *resp_handle);

/* Summary: Retrieve the property data for the given response handle
   Arguments:
    resp_handle: IN Object Handle
    index: IN : Index to begin with
    num_of_data : IN : Number of property data required
    property : IN : Property required
    *data : IN/OUT : Data to be filled in this buffer
    MA_DB_RESPONSE: OUT:response handle created for the requested Item or Container
*/
MA_DB_STATUS MA_DB_Get_Property(MA_DB_OBJECT_HANDLE obj_handle,
                                MA_DB_ULONG index,
                                MA_DB_ULONG num_of_data,
                                MA_DB_PROPERTY_ID property,
                                MA_DB_REQUESTED_DATA *data);


/* Summary: Retrieve the metadata for the given container or Item.
   Arguments:
    MA_DB_ULONG resp_handle: IN : Response Handle
*/
MA_DB_STATUS MA_DB_Destroy_Response(MA_DB_RESPONSE_HANDLE resp_handle);

/* Summary: Query the DB with the list of filter and Get the response handle
   Precondition: MA DB Manager has been initialized.
   Postcondition: Response handle is created and available for further queries.
   Arguments: Pointer to the structure MA_DB_OBJ_LIST_REQUEST_INFO with below parameters
        object_type : IN : Type of object required only MA_DB_CDS_AUDIO_ITEM or MA_DB_CDS_VIDEO_ITEM is supported
        num_of_filter_params: IN : No of filter parameters present in the request. "AND" operator is assumed if between multiple filters
        filter_params: IN : Pointer to the list of filter parameters of size num_of_filter_params
        request_count : IN : Request count specifying no. of objects expected , could be set to MAX value of ULONG if there is no limit
        req_indx : IN : Request index with from which the objects is to be retrevied, can be set to 0 always first time
                        If there are more results than requested or max supported then the total count corresponding
                        to the response should be queried and further results can be retreived by setting the proper index
                        Eg. If request count in first query is 100 and req_indx = 0
                            total results count = 50 and actual returned is 30
                            Then next request will have requeset_count can be 70 and req_indx will be 30
        resp_handle: OUT : handle to notify the response for the request
   Return Value:
    MA_DB_STATUS_OK - if success
    Others - if failed
*/

MA_DB_STATUS MA_DB_Get_ObjectList(MA_DB_OBJ_LIST_REQUEST_INFO *request_info);

/* Summary: Query the Object Count for the response handle
   Precondition: MA_DB_Get_ObjectList() has been called for the valid resp_handle.
   Postcondition: Actual and Total no. of Objects for the response handle
   Arguments:
        resp_handle: IN : Response Handle
        actual_count: OUT : Actual No of Objects available in the response
        total_count: OUT : Total No of objects matching the req in the database
   Return Value:
    MA_DB_STATUS_OK - if success
    Others - if failed
*/

MA_DB_STATUS MA_DB_Get_ObjectCount(/* IN */ MA_DB_RESPONSE_HANDLE resp_handle,
                                   /* OUT */ MA_DB_ULONG *actual_count,
                                   /* OUT */ MA_DB_ULONG *total_count);


/* Summary: Query the Object Handles attached to the response handle
   Precondition: MA_DB_Get_ObjectList() has been called for the valid resp_handle.
   Postcondition: Object handles are returned.
   Arguments:
        resp_handle: IN : Response Handle
        start_index: IN : Index to begin with in the response
        num_of_objects: IN : Number of object handles required
        object_handle_list: OUT : List of object handles ,memory has to be allocated by the caller
   Return Value:
    MA_DB_STATUS_OK - if success
    Others - if failed
*/

MA_DB_STATUS MA_DB_Get_ObjectHandles(/* IN */ MA_DB_RESPONSE_HANDLE resp_handle,
                                     /* IN */ MA_DB_ULONG start_index,
                                     /* IN */ MA_DB_ULONG num_of_object_handles,
                                     /* IN_OUT */MA_DB_OBJECT_HANDLE *object_handle_list);

/* Summary: Query the number of Property instances availabe for the object
   Precondition: MA_DB_Get_ObjectHandles() has been called for the object handle.
   Postcondition: Number of instances of property are returned
   Arguments:
        obj_handle: IN : Object Handle
        property_id: IN : Propert ID
        property_count: OUT : No. of instances of the property available
   Return Value:
    MA_DB_STATUS_OK - if success
    Others - if failed
*/

MA_DB_STATUS MA_DB_Get_PropertyCount (/* IN */ MA_DB_OBJECT_HANDLE obj_handle,
                                      /* IN */ MA_DB_PROPERTY_ID property_id,
                                      /* IN_OUT */ MA_DB_ULONG *property_count);


/*
 *
 *
 * Use-case:
 * Assume there are 5 instances of EventRef 101:20:301:2 (TS_ID: NWID: S_ID: EV_ID) in DB.
 * Client needs to query the booking type of all the instances here.
 *
 * Sample Code:
 *
 * MA_DB_OBJ_LIST_REQUEST_INFO request_info
 * MA_DB_STATUS status;
 * MA_DB_OBJECT_HANDLE obj_handles[5];
 * MA_DB_REQUESTED_DATA booking_type;
 * MA_DB_FILTER_PARAMS filter_params;

 * 1)First fill the filter parameters:
 *
 * filter_params.property = MA_DB_PROPERTY_EVENT_REF;
 * filter_params.request_value.string.string_type = MA_DB_STRING_TYPE_SYSTEM_STRING;
 * filter_params.request_value.string.string_data.system_string = SYS_HANDLE_EVENT_REF;
 *                                        // SYSTEMSTRING_Handle created for DVB Event Ref
 * request_info.object_type = MA_DB_CDS_VIDEO_ITEM;
 * request_info.num_of_filter_params = 1;
 * request_info.filter_params = &filter_params;
 * request_info.request_count = 1;
 * request_info.req_indx = 0;
 * 2) Make a ObjectList request:
 *    status = MA_DB_Get_ObjectList(&request_info);
 *
 * 3) Get ObjectCount from the response handle
 *    status = MA_DB_Get_ObjectCount(resp_handle, &actual_count, &total_count);
 *
 * 4) Get ObjectHandles from the response:
 *    status = MA_DB_Get_ObjectHandles(resp_handle, 0, 5, obj_handles);
 *
 * 5) Query Booking type for each object:
 *    for(indx = 0; indx < 5; indx++)
 *    {
           status = MA_DB_Get_PropertyCount(obj_handles[indx], prop_id, &prop_count);
           for(prop_indx = 0; prop_indx < prop_count; prop_indx++)
 *         status = MA_DB_Get_Property(obj_handles[indx], prop_indx, 1, MA_DB_PROPERTY_BOOKING_TYPE, &booking_type);
 *         printf("Booking Type: %d", booking_type.ulong_value);
 *    }
 *
 * 6) Once the client is done with retrieving the required metadata, client should destroy the response.
 *     status = MA_DB_Destroy_Response(resp_handle);
 *
 */
#ifdef __cplusplus
};
#endif
#endif

