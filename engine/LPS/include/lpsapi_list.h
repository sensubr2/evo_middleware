/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lpsapi_list.h
 *  \brief LPS XTV EVENT LISTING.
 *
 *  Interfaces to get the planner event listing
 *
 *  \author
 *
 */

#ifndef _LPSAPI_LIST_H_
#define _LPSAPI_LIST_H_

/*******************************************************************************
 *                               Includes                                       *
 *******************************************************************************/

/*******************************************************************************
 *                               Defines                                       *
 *******************************************************************************/
#define MAX_ENG_XTV_FILTER_CALLBACKS (10)
#define MAX_SPEND_LIMIT_STR     (30)

/* Use the below constant is to get the History info from NVRAM of
   for all viewed PPV events.*/
#define VIEW_TYPE_VIEWED     0x01
/*Use the below constant is to get the History info from NVRAM of
  for all not viewed PPV events.*/
#define VIEW_TYPE_NOT_VIEWED 0x02
/*Use the below constant is to get the History info from NVRAM of
  for all PPV events[viewed and not viewed ].*/
 #define VIEW_TYPE_ALL       0x03

 /*Use the below constant to get the History info from NVRAM
   for all not expired PPV events.*/
#define EXPIRATION_STATUS_NOT_EXPIRED  0x01

/*Use the below constant to get the History info from NVRAM
  for all expired PPV events.*/
#define EXPIRATION_STATUS_EXPIRED      0x02

/*Use the below constant to get the History info from NVRAM 
  for all PPV events[expired and not expired ].*/
#define EXPIRATION_STATUS_ALL          0x03

/*Below Constants need to store the purchase History in NVRAM*/
#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
#define FIRST_NVRAM_PPV_SLOT    (EPGE_NV_NUM_ALLOWED_BOOKINGS - EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS)
#else
#define FIRST_NVRAM_PPV_SLOT            (0) /* first nvram slot number*/
#endif

/*Below Constants need to store the subscription based purchase History in NVRAM*/
/* first nvram slot number for subscripion history */
#define FIRST_NVRAM_SUBSCRIPTION_SLOT    (FIRST_NVRAM_PPV_SLOT + EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS)

/*******************************************************************************
 *                            Typedefs                                         *
 ***************************************************************************** */

/*******************************************************************************
 *                            Typedef enumerations                             *
 ***************************************************************************** */
typedef enum
    _XTV_EVENT_XSORT_TYPE
    {
        XTV_EVENT_XSORT_TYPE_NONE           = 0,
        XTV_EVENT_XSORT_TYPE_START_TIME     = 1,
        XTV_EVENT_XSORT_TYPE_NAME           = 2,
        XTV_EVENT_XSORT_TYPE_PURCHASE_DATE  = 3,
        XTV_EVENT_XSORT_TYPE_TIME_REVERSE   = 4,
        XTV_EVENT_XSORT_TYPE_START_TIME_DOWNLOADED_BY_END_TIME = 5,
        XTV_EVENT_XSORT_TYPE_DOWNLOADED_FIRST = 6,
        XTV_EVENT_XSORT_TYPE_EXPIRATION_TIME = 7,
        XTV_EVENT_XSORT_TYPE_PURCHASE_DATE_REVERSE = 8,
        XTV_EVENT_XSORT_TYPE_DOWNLOADED_BY_END_TIME_DESCENDGING = 9,
        XTV_EVENT_XSORT_TYPE_COPY_INDEX     = 101,
        XTV_EVENT_XSORT_TYPE_DURATION_ASCENDING  = 102,
        XTV_EVENT_XSORT_TYPE_DURATION_DESCENDING = 103,
        XTV_EVENT_XSORT_TYPE_CHANNEL_NAME_0_Z = 104
    } XTV_EVENT_XSORT_TYPE ;

typedef enum
    _XTV_EVENT_QUERY_TYPE
    {
        XTV_EVENT_QUERY_TYPE_NONE                  = 0x00000000,
        XTV_EVENT_QUERY_TYPE_NON_SERIES_EVENT_MASK = 0x00000001,
    } XTV_EVENT_QUERY_TYPE;

typedef enum
{
    XTV_EVENT_FILTER_NONE_MASK                           = 0x00000000,
    XTV_EVENT_FILTER_XSORT_MASK                          = 0x00000001,
    XTV_EVENT_FILTER_XFILTER_MASK                        = 0x00000002,
    XTV_EVENT_FILTER_DURATION_WINDOW_MASK                = 0x00000004, /* Mask to filter the events between a startime and duration*/
    XTV_EVENT_FILTER_NUM_EVENT_MASK                      = 0x00000008,
    XTV_EVENT_FILTER_XFILTER_EVENT_MASK                  = 0x00000020,
    XTV_EVENT_FILTER_XEVENT_CATAGORY_MASK                = 0x00000040,
    XTV_EVENT_FILTER_EPG_INFO_MASK                       = 0x00000080,
    XTV_EVENT_FILTER_RECORD_STATUS_MASK                  = 0x00000100,
    XTV_EVENT_FILTER_XTV_LOCATOR_MASK                    = 0x00000200,
    XTV_EVENT_FILTER_DATA_MASK                           = 0x00000400,
    XTV_EVENT_FILTER_UCRID_MASK                          = 0x00000800,
    XTV_EVENT_FILTER_CATEGORY_NEGATE_MASK                = 0x00001000,
    XTV_EVENT_FILTER_XTV_EPG_PRIVATE_DATA                = 0x00002000,
    XTV_EVENT_FILTER_SERVICE_FILTER_MASK                 = 0x00004000,
    XTV_EVENT_FILTER_XTV_FOLDER_MASK                     = 0x00008000,
    XTV_EVENT_FILTER_COLLECTION_TYPE_MASK                = 0x00010000,
    XTV_EVENT_FILTER_COLLECTION_NEGATE_MASK              = 0x00020000,
    XTV_EVENT_FILTER_EVENT_VIEWED_MASK                   = 0x00040000,
    XTV_EVENT_FILTER_SERIES_EVENT_MASK                   = 0x00080000,
    XTV_EVENT_FILTER_EXCLUDE_SERIES_DELIMITER_EVENT_MASK = 0x00100000,
} XTV_EVENT_FILTER_MASK;

typedef enum
    _XTV_APP_EVENT_FILTER_CALLBACK_STATUS
    {
        XTV_APP_EVENT_FILTER_CALLBACK_STATUS_ERROR  = -1,
        XTV_APP_EVENT_FILTER_CALLBACK_STATUS_OK     = 0,
        XTV_APP_EVENT_FILTER_CALLBACK_STATUS_STOP   = 1
    } XTV_APP_EVENT_FILTER_CALLBACK_STATUS;

/* The order in which events(previous/next) are retrieved */
typedef enum
    _XTV_EVENT_LIST_ORDER
    {
        XTV_EVENT_LIST_ORDER_NEXT              = 0,
        XTV_EVENT_LIST_ORDER_PREVIOUS                = 1
    } XTV_EVENT_LIST_ORDER;

typedef XTV_APP_EVENT_FILTER_CALLBACK_STATUS
    (*XTVEIM_AppXTVEventFilterCallBack)(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XPROGRAM_ID xtv_event_id, void * data);

/*******************************************************************************
 *                            Typedef Structures                               *
 ***************************************************************************** */
typedef struct _XTV_EVENT_FILTER
{
    XUSHORT                             xtv_evt_filter_genre_type;
    XULONG                              xtv_evt_filter_xfilter_type;
    XULONG                              xtv_evt_filter_xsort_type;
    XULONG                              xtv_evt_filter_conflict_type;
    /*This below fn only for internal handling*/
    XTVEIM_AppXTVEventFilterCallBack    xtv_evt_app_filter_clbk[MAX_ENG_XTV_FILTER_CALLBACKS];
    XULONG                              xtv_evt_filter_mask;
    XULONG                              xtv_evt_filter_signup_id;
    XULONG                              xtv_evt_filter_max_events;
    LOCATOR                             xtv_evt_filter_locator;
    LOCATOR                             xtv_evt_filter_xtv_locator;
    XUSHORT                             xtv_evt_filter_genre_mask;
    XULONG                              epg_info_mask[EPGE_MAX_EPG_BIT_INFO_LENGTH +1];
    XUSHORT                             xtv_evt_filter_record_status_mask;
    XULONG                              xtv_evt_filter_include_curr_loc;
    XULONG                              xtv_evt_filter_list_order;
    XULONG                              xtv_evt_filter_data;
    XULONG                              xtv_evt_filter_UCRID;
    XULONG                              xtv_evt_filter_check_UCRID_Expiry;
    XULONG                              xtv_evt_filter_collection_type_mask;
    XULONG                              viewed_flag;
    BOOLEAN                             is_category_negated;
    BOOLEAN                             is_epginfo_mask_negated;
    UBYTE                               xtv_evt_filter_epg_prop_data_id;
    UBYTE                               *xtv_evt_filter_epg_prop_data;
    XULONG                              folder_id;
    DVB_SERVICE_FILTER      dvb_service_filter;
    XULONG                             xtv_evt_filter_start_time; /* Time in timeStamp format ( Time since Jan1 1970 ) , should be used with XTV_EVENT_FILTER_DURATION_WINDOW_MASK*/
    XULONG                             xtv_evt_filter_duration_window; /* in seconds , should be used with XTV_EVENT_FILTER_DURATION_WINDOW_MASK*/	
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE	
    XLOCATOR_EVENT              SignUpXEventLoc;	/* This member is used in conjunction with PRIME/CSER filtering , service details of whose 
                                                                                      Prime/CSER events needs to be listed will be stored */
#endif																					  	
    XULONG                             xtv_evt_filter_event_query_type_mask;
    XUCHAR                             *xtv_evt_filter_collection_name;
    /* Add Filter values if required */
} XTV_EVENT_FILTER;

typedef struct _HISTORY_INFO_FILTER
{
    ULONG filter_content_type_mask;
    ULONG filter_view_type;
    ULONG filter_sort_type;
    ULONG max_record_count;
    ULONG filter_entitlement_type;
    ULONG expiration_status;
    /* Add Filter values if required */
} HISTORY_INFO_FILTER;

/*Below Structure Needed to get the PPV History Info from NVRAM*/
typedef struct _HISTORY_INFO
{
    UBYTE event_name[EPGE_NV_MAX_EVENT_NAME_SIZE + 1];
    UBYTE utf8_event_name[EPGE_NV_MAX_EVENT_NAME_SIZE + 1];
    UBYTE  parsed_event_name[EPGE_NV_MAX_EVENT_NAME_SIZE + 1];
    UBYTE price_array[EPGE_MAX_PRICE_STRING_LENGTH];
    UBYTE ex_purchase_data[EPGE_NV_EXTENDED_PURCHASE_BUFFER_SIZE];
    ULONG expiration_date;
    ULONG programme_id ;
    ULONG purchase_date;
    USHORT catalog_id; /*only for VOD/IPEvents*/
    USHORT slot_number;
    UBYTE viewed;
    UBYTE content_type;
    UBYTE reported_flag;
#if (defined FEATURE_ENABLE_SUBSCRIPTION_HISTORY || defined FEATURE_ENABLE_GROUP_HISTORY)
    UBYTE unified_content_identifier[EPGE_NV_MAX_LOCATOR_URI_LENGTH + 1];
#endif
}HISTORY_INFO;

typedef struct
    _PPV_HISTORY_INFO_LIST
    {
        HISTORY_INFO     *history_info_list         ;
        XUSHORT           ppv_history_info_list_size;
    } PPV_HISTORY_INFO_LIST;

/*******************************************************************************
 *                          Public Function Prototypes                         *
 ***************************************************************************** */

/*! \brief Get xtv event list based on xtv event filter. Buffer and size of buffer should come from user
 *            API will return xtv event list and will update the how much items updated in buffer
 *
 *  \param[in] : *xtv_evt_filter
 * \param[in_out] : *xtv_evt_list - xtv_evt_list->xtv_event_id_list - memory should come from user
 *						      - xtv_evt_list->xtv_event_id_list_size - size of memory allocated
 *						      		interms of XPROGRAM_ID from user, also API overrides this
 *								value byhow much valid program ids updated in xtv_event_id_list
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure/Illegal parameters.
 */
XSTATUS LPS_API_GetEventList(_in_ XTV_EVENT_FILTER *xtv_evt_filter,
                             _in_out_ XTV_EVENT_LIST *xtv_evt_list);

/*! \brief Get the event information from XCATALOG for given event locator
 *
 *  \param[in] : *xtv_event_loc
 * \param[out] : *event_scheduled
 * \param[out] : *duration_to_start
 * \param[out] : *event_duration
 *
 *  \retval STATUS - OK On success, ERROR On failure/Illegal parameters.
 */
STATUS LPS_API_GetCurrentXTVEventInfo(_in_ LOCATOR *xtv_event_loc,
    _out_ BOOLEAN *event_scheduled, _out_ ULONG *duration_to_start,
    _out_ ULONG *event_duration);

/*! \brief Get the next event information from XCATALOG for next scheduled event locator
 *
 *  \param[in] : *xtv_filter
 * \param[out] : *event_scheduled
 * \param[out] : *duration_to_start
 *
 *  \retval STATUS - OK On success, ERROR On failure/Illegal parameters.
 */
STATUS LPS_API_GetNextXTVEventInfo(_in_ XTV_EVENT_FILTER *xtv_filter,
  _out_ BOOLEAN *event_scheduled, _out_ ULONG *duration_to_start);

/*! \brief Get Total booked xtv event count from Booked program catalog
 *
 * \param[out] : *total_booked_event
 *
 *  \retval STATUS - OK On success, ERROR On failure/Illegal parameters.
 */
XSTATUS LPS_API_TotalBookedXTVEventInfo(_out_ XULONG *total_booked_event);

/*! \brief Get the History from NVRAM, buffer and size of buffer should come from user
 *            API will return history list and will update the how much items updated in buffer
 *
 *  \param[in] : *history_info_list_filter
 * \param[in_out] : *ppv_history_info_list - ppv_history_info_list->history_info_list - memory should come from user
 *						      - ppv_history_info_list->ppv_history_info_list_size - size of memory allocated
 *						      		interms of \b HISTORY_INFO from user, also API overrides this
 *								value byhow much valid items updated in history_info_list
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure/Illegal parameters.
 */
XSTATUS LPS_API_createHistoryInfoList(_in_  HISTORY_INFO_FILTER   *history_info_list_filter,
	_in_out_ PPV_HISTORY_INFO_LIST *ppv_history_info_list);

/*! \brief Checks the validity of the XTV programID
 *
 * \param[in] : xtv_program_id
 *
 *  \retval STATUS - OK On success, ERROR On failure/Illegal parameters.
 */
XSTATUS LPS_API_IsValidXTVProgramID(_in_ ULONG xtv_program_id);

/*! \brief write the ex ppv data in booked program history info of NVRAM.
 *
 * \param[in] : slot_number
 * \param[in] : ex_ppv_data_len - in terms of byte
 * \param[in] : *ex_ppv_data
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure/Illegal parameters.
 */
STATUS LPS_API_SetExPurchaseData (_in_ USHORT slot_number,
	_in_ USHORT ex_ppv_data_len, _in_ UBYTE *ex_ppv_data);

#ifdef FEATURE_BOOKMARKS
 /*! \brief creates bookmark list from XCATALOG for given xtv event locaotr,
  *             buffer and size of buffer should come from user
  * 		   API will return bookmark list and will update the how much items updated in buffer
  *
  *  \param[in] : *xtv_event_loc
  *  \param[in_out] : *bookmark_list, memory should come from user
  *  \param[in_out] : *bookmark_list_size,  size of memory allocated interms of ULONG
  * 					from user, also API overrides this value byhow much valid items
  *					updated in bookmark_list
  *
  *  \retval XSTATUS - XSTATUS_OK On success, XINFO_ERR_SKIP_POINT if bookmark retrieval fails,
  * 				     XSTATUS_ERROR On failur/Illegal parameters.
  */
 XSTATUS LPS_API_CreateBookmarkList(_in_ LOCATOR *xtv_event_loc, _in_out_ ULONG *bookmark_list,
    _in_out_ USHORT *bookmark_list_size);

#endif /* FEATURE_BOOKMARKS */

/*! \brief Get the filtered XTV event list size
 *
 *	\param[in] : *xtv_evt_filter
 *	\param[out] : *event_list_size
 *
 *	\retval XSTATUS - XSTATUS_OK On success, XTATUS_ERROR On Illegal parameters.
 */
XSTATUS LPS_API_GetActualEventListSize(_in_ XTV_EVENT_FILTER *xtv_evt_filter,
	_out_ XULONG *event_list_size);
#endif

