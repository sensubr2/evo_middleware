/*
 * Copyright (c) Cisco Systems, Inc. 2013
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Cisco and may not be used except in accordance with the terms of
 * the licence that you have entered into with Cisco.  Use of
 * this material without an express licence from Cisco shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */
#ifndef VWSS_REQ_TYPES_H
#define VWSS_REQ_TYPES_H

#include <stdint.h>
#include <stdbool.h>
#include "system_common.h"
#include "systemtime.h"

#ifndef EVO_STACK
#include "vwss_prop_conv.h"
#endif

#include "vwss_common.h"
#include "systemlocator.h"
#include "vws_platform.h"
#include "vwss_mscp_types.h"
#include "vwss_api.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @addtogroup VWSS_API
 * @{
 */


typedef enum _VWSS_REQ_CLASS
{
    VWSS_REQ_CLASS_UNDEF,                 /**< Undefined request class */

    VWSS_REQ_CLASS_VWS,                   /**< Local VWS request */

    VWSS_REQ_CLASS_CMDC,                  /**< CMDC request */
    VWSS_REQ_CLASS_PPS,                   /**< PPS request */
    VWSS_REQ_CLASS_UPM,                   /**< UPM request */
    VWSS_REQ_CLASS_SPM,
    VWSS_REQ_CLASS_LASTVALUE
} VWSS_REQ_CLASS;

/** VWS Server Request Type */
typedef enum _VWSS_REQ_TYPE
{
    VWSS_REQ_TYPE_UNDEF,                 /**< Undefined request type */

    VWSS_REQ_TYPE_CMDC_SERVICE,          /**< GET /cmdc/services */
    VWSS_REQ_TYPE_CMDC_SERVICE_SCHEDULE, /**< GET /cmdc/services/schedule/windowstart~end */
    VWSS_REQ_TYPE_PPS_BOOKING,           /**< GET /pps/households/{householdId}/bookings */
    VWSS_REQ_TYPE_PPS_RECORDING,         /**< GET /pps/households/{householdId}/recordings */
    VWSS_REQ_TYPE_PPS_DELETE_ITEM,       /**< DELETE /pps/households/{householdId}/catalog/id */
    VWSS_REQ_TYPE_PPS_POST_EVENT_BOOKING, /**< POST /pps/households/{householdId}/bookings */
    VWSS_REQ_TYPE_PPS_POST_TIME_BOOKING, /**< POST /pps/households/{householdId}/bookings */

    VWSS_REQ_TYPE_LASTVALUE              /**< Last value in the enum */
} VWSS_REQ_TYPE;

/**
 * @brief Types of filters for VWSS request.
 */
typedef enum vwss_request_filter_type
{
    VWSS_REQUEST_FILTER_TYPE_UNDEF         =  0, /**< Undefined value. */

    VWSS_REQUEST_FILTER_TIME_PERIOD        =  1, /**< Consider programme instances within this time period. */
    VWSS_REQUEST_FILTER_SERVICE_TYPE       =  2, /**< Filter by service type. */
    VWSS_REQUEST_FILTER_SERVICE_NAME       =  3, /**< Filter by service name. */
    VWSS_REQUEST_FILTER_SERVICE_DESCRIPTION=  4, /**< Filter by service description. */
    VWSS_REQUEST_FILTER_SERVICE_GENRE      =  5, /**< Filter by service genre. */
    VWSS_REQUEST_FILTER_SERVICE_LIST       =  6, /**< Filter by service list. */
    VWSS_REQUEST_FILTER_SERVICE_ADULT_FLAG =  7, /**< Filter by service adult flag. */
    VWSS_REQUEST_FILTER_SERVICE_LOCALE     =  8, /**< Filter by service locale. */
    VWSS_REQUEST_FILTER_SERVICE_LANGUAGE   =  9, /**< Filter by service language. */
    VWSS_REQUEST_FILTER_SERVICE_REGION     = 10, /**< Filter by service region. */
    VWSS_REQUEST_FILTER_PCAT_TYPE               = 11,
    VWSS_REQUEST_FILTER_PCAT_STATE              = 12,
    VWSS_REQUEST_FILTER_PCAT_NOTIFICATION_HANDLE= 13,
    VWSS_REQUEST_FILTER_PCAT_CONTENT_ID         = 14,
    VWSS_REQUEST_FILTER_PCAT_START_TIME         = 15,
    VWSS_REQUEST_FILTER_PCAT_CONTENT_PLAY_URL   = 16 ,
    VWSS_REQUEST_FILTER_PCAT_GENRE              = 17,
    VWSS_REQUEST_FILTER_PCAT_SUBGENRE           = 18,
    VWSS_REQUEST_FILTER_PCAT_SERIES             = 19,
    VWSS_REQUEST_FILTER_PCAT_SHOW               = 20,
    VWSS_REQUEST_FILTER_PCAT_PLAYED             = 21,
    VWSS_REQUEST_FILTER_PCAT_ADULT              = 22,
    VWSS_REQUEST_FILTER_PCAT_PARENTAL_RATING    = 23,
    VWSS_REQUEST_FILTER_PCAT_PVR                = 24,
    VWSS_REQUEST_FILTER_PCAT_USER               = 25,
    VWSS_REQUEST_FILTER_PCAT_HAS_CONFLICTS      = 26,
    VWSS_REQUEST_FILTER_PCAT_MODIFIED_SINCE     = 27,
    VWSS_REQUEST_FILTER_PCAT_CHANNEL            = 28,
    VWSS_REQUEST_FILTER_PCAT_RECURRENCE         = 29,
    VWSS_REQUEST_FILTER_PCAT_EXPIRE             = 30,
    VWSS_REQUEST_FILTER_PCAT_LAST_PLAYED        = 31,

    VWSS_REQUEST_FILTER_TYPE_LAST_VALUE         = 32/**< Last value. */
} VWSS_REQUEST_FILTER_TYPE;


/**
 * @brief Time period.
 *
 * When looking for programme instances, an instance is considered part of this period
 * if the instance end time is later than the period start^M
 * and the instance start time is earlier than the period end.^M
 */
typedef struct vwss_time_period
{
    double period_start;    /**< Earliest time in the period, ms since EPOCH. */
    double period_end;      /**< Latest time in the period, ms since EPOCH. */
} VWSS_TIME_PERIOD;

/**
 * @brief Service types.
 */
typedef enum vwss_service_type
{
    VWSS_SERVICE_UNDEF         =  0,  /**< Undefined value */
    VWSS_SERVICE_DTV           =  1,  /**< Digital television service */
    VWSS_SERVICE_DRADIO        =  2,  /**< Digital radio sound service */
    VWSS_SERVICE_HD_DTV        = 16,  /**< High definition digital television service */

    VWSS_SERVICE_LAST_VALUE    = 29   /**< Last value */
} VWSS_SERVICE_TYPE;

/**
 * @brief Range of first letters.
 */
typedef struct vwss_service_id_list
{
    uint32_t count;     /**< number of service in list */
} VWSS_SERVICE_ID_LIST;

/**
 * @brief string match type
 */
typedef enum vwss_string_match_type
{
    VWSS_STRING_MATCH_NOT_STRING   = 0,    /**< parameter is not a string */
    VWSS_STRING_MATCH_EXACT        = 1,    /**< match string exactly */
    VWSS_STRING_MATCH_PREFIX       = 2,    /**< match prefix */
    VWSS_STRING_MATCH_ANY          = 3,    /**< match anywhere in the string */

    VWSS_STRING_MATCH_LAST_VALUE   = 4
} VWSS_STRING_MATCH_TYPE;

typedef enum _VWSS_REQUEST_FILTER_VALUE_TYPE
{
    VWSS_REQUEST_FILTER_VALUE_TYPE_UNDEF = 0,

    VWSS_REQUEST_FILTER_VALUE_TYPE_UINT32,
    VWSS_REQUEST_FILTER_VALUE_TYPE_BOOL,
    VWSS_REQUEST_FILTER_VALUE_TYPE_STRING,

    VWSS_REQUEST_FILTER_VALUE_TYPE_LASTVALUE
} VWSS_REQUEST_FILTER_VALUE_TYPE;

typedef struct _VWSS_REQUEST_FILTER_VALUE VWSS_REQUEST_FILTER_VALUE;
struct _VWSS_REQUEST_FILTER_VALUE
{
    union
{
    uint32_t                   intVal;
        bool                       boolVal;
    char                      *strVal;
    };
    VWSS_REQUEST_FILTER_VALUE *next;
};

/**
 * @brief Request Filter
 */
typedef struct vwss_request_filter
{
    VWSS_REQUEST_FILTER_TYPE tag; /**< Tags the filter union. */
    VWSS_STRING_MATCH_TYPE matchType; /**< string match type */
    union
    {
        VWSS_TIME_PERIOD time_period;                  /**< Time period for relevant programme instance. */
        VWSS_SERVICE_TYPE service_type;                /**< Service type to match. */
        VWSS_SERVICE_ID_LIST service_list;             /**< Service ID list to match */
        bool valBool;                                  /**< any bool value for match */
    } filter;
	bool exclude; /**< If true, exclude objects that match the filter. */
} VWSS_REQUEST_FILTER;

typedef struct _VWSS_PPS_CAT_FILTER
{
    VWSS_REQUEST_FILTER_TYPE       type;
    VWSS_REQUEST_FILTER_VALUE_TYPE valueType;
    uint32_t                       numValues;
    VWSS_REQUEST_FILTER_VALUE     *first;
    VWSS_REQUEST_FILTER_VALUE     *last;
} VWSS_PPS_CAT_FILTER;

#define VWSS_MAX_NUM_FILTER            (4u)
#define VWSS_MAX_NUM_PPS_FILTER        (10u)

typedef struct VWSS_Get_Multi_Catalog_Request_Param
{
    bool collapse;                   /**< Whether to collapse certain values in result set */
    bool total;                      /**< Whether to include the total number of elements */
    VWSS_SORT_ORDER sort;            /**< sort criterion */
    uint32_t limit;                  /**< The maxium number of result in the response result set. */
    uint32_t offset;                 /**< The offset in the resp[onse result set to start from */

    uint32_t numFilters;
    VWSS_PPS_CAT_FILTER filters[VWSS_MAX_NUM_PPS_FILTER];
} VWSS_Get_Multi_Catalog_Request_Param_t;

typedef struct VWSS_Get_Catalog_Request
{
    bool metadata;                   /**< If true, content and channel fields will be populated */
    bool conflicts;                  /**< If true, conflictingItems field will be populated */
    uint32_t id;
    VWSS_Get_Multi_Catalog_Request_Param_t param;
} VWSS_Get_Catalog_Request_t;

#define VWSS_MAX_LOCATOR_URI_LENGTH    (SYSTEMLOCATOR_MAX_SIZE_DVB_URI_RESOURCE) /* 256u */

#define VWSS_MAX_RETURNED_SERVICES     (20u)

#define VWSS_MAX_SERVICE_LIST_SIZE     (20u)

#define VWSS_MAX_RETURNED_PROGRAMS     (20u)

#define VWSS_MAX_PROGRAMME_LIST_SIZE   (20u)

#define VWSS_MAX_PPS_ROOT_LENGTH   (80u)

typedef struct vwss_locator_uri
{
    char uri[VWSS_MAX_LOCATOR_URI_LENGTH];
} VWSS_LOCATOR_URI;

typedef struct VWSS_Booking_Request
{
    SYSTEMLOCATOR_Handle serviceLocator;
    SYSTEMLOCATOR_Handle programLocator;
    bool                 checkConflict;
    char                 title[100];
    SYSTEMTIME_TIMEDATE  startTime;
    uint32_t             duration;
    bool                 keep;
    bool                 lock;
    uint32_t             recurrenceType;
    uint32_t             flag;
    uint32_t             startGuardTime;
    uint32_t             endGuardTime;
    uint32_t             priority;
    uint32_t             autoDeleteDays;
    uint32_t             recordingsToKeep;
} VWSS_Booking_Request_t;

#define VWSS_BOOKING_PARAM_FLAG_LOCK               (0x00000001)
#define VWSS_BOOKING_PARAM_FLAG_KEEP               (0x00000002)
#define VWSS_BOOKING_PARAM_FLAG_START_GUARD_TIME   (0x00000008)
#define VWSS_BOOKING_PARAM_FLAG_END_GUARD_TIME     (0x00000010)
#define VWSS_BOOKING_PARAM_FLAG_PRIORITY           (0x00000020)
#define VWSS_BOOKING_PARAM_FLAG_AUTO_DELETE_DAYS   (0x00000040)
#define VWSS_BOOKING_PARAM_FLAG_RECORDINGS_TO_KEEP (0x00000080)

typedef struct VWSS_SIM_Request
{
    VWSS_LOCATOR_URI locator;        /**< locator global uri */
    VWSS_LOCATOR_URI *serviceIds;    /**< array to service Id */
    uint32_t numServiceId;           /**< number of service Ids */
    VWSS_SORT_ORDER sort;            /**< sort criterion */
    VWSS_REQUEST_FILTER filters[VWSS_MAX_NUM_FILTER]; /**< array of filters */
    uint32_t filterCount;
} VWSS_SIM_Request_t;

typedef struct VWSS_Catalog_Request
{
    uint32_t id;                     /**< id used in catalog item */
    uint32_t             flag;
    bool                 keep;
    bool                 lock;
    uint32_t             startGuardTime;
    uint32_t             endGuardTime;
    uint32_t             priority;
    uint32_t             autoDeleteDays;
    uint32_t             recordingsToKeep;
    union {
        bool keep_lock;              /**< If true, trying to keep/lock */
    };
} VWSS_Catalog_Request_t;



typedef struct VWSS_SPM_Request
{
    char strProp[VWS_MAX_URI_LEN];
    uint32_t strProp_len;
    bool   sizeCheckOnly;
    VWSS_REQ_TYPE reqType;
    
} VWSS_SPM_Request_t;

/*the max size of the VWSS_Request struct should be less than 500 bytes*/
#define MAX_VWSS_Request_Data_Field_Size        32

/** VWS Service Request structure. */
typedef struct VWSS_Request
{
    char vws_ip[40];                 /**< VWS IP address */
    uint32_t vws_port;               /**< VWS Port */
    char pset[10];
    VWSS_REQ_CLASS reqClass;         /**< Request class */
    VWSS_REQ_TYPE reqType;           /**< Request Type */
    uint32_t count;                  /**< requested number of entries */
    uint32_t offset;                 /**< offset to begin */
    VWSS_API_restfulResponseCallback respCb;  /**< response callback function */
    void *userData;                  /**< user data */
    char *ppsRoot;                   /**< PPS ROOT */
    VWS_HTTP_Content_Type_e accept_type; /* accept type , JSON/XML/PLAIN/None*/
    VWS_HTTP_Content_Type_e content_type; /* content type , JSON/XML/PLAIN/NONE*/    
    union {
        VWSS_SIM_Request_t sim;
        VWSS_Get_Catalog_Request_t pcat;
        VWSS_Catalog_Request_t item;
        VWSS_Booking_Request_t booking;
        VWSS_SPM_Request_t spm;
        uint32_t data[MAX_VWSS_Request_Data_Field_Size];
    };
} VWSS_Request_t;

typedef struct VWSS_API_RestfulResponseCallbackInfo
{
    VWSS_API_restfulResponseCallback respCb;  /**< response callback function */
    void *userData;                           /**< user data */
    char url[80];                             /**< URL */
    char ppsRoot[VWSS_MAX_PPS_ROOT_LENGTH];   /**< PPS ROOT */
} VWSS_API_RestfulResponseCallbackInfo_t;

typedef enum _VWSS_PSS_CAT_Type
{
    VWSS_PPS_CAT_TYPE_UNDEF = 0,

    VWSS_PPS_CAT_TYPE_LINEAR_RECORDING,
    VWSS_PPS_CAT_TYPE_REMINDER,
    VWSS_PPS_CAT_TYPE_VOD_ASSET,
    VWSS_PPS_CAT_TYPE_RECOMMENDATION,
    VWSS_PPS_CAT_TYPE_PDL,
    VWSS_PPS_CAT_TYPE_RECURRENCE,
    VWSS_PPS_CAT_TYPE_COLLAPSED_INSTANCE,

    VWSS_PPS_CAT_TYPE_LASTVALUE
} VWSS_PPS_CAT_Type;

typedef enum _VWSS_PPS_CAT_State
{
    VWSS_PPS_CAT_STATE_UNDEF = 0,

    VWSS_PPS_CAT_STATE_BOOKED,
    VWSS_PPS_CAT_STATE_RECORDING,
    VWSS_PPS_CAT_STATE_RECORDED,
    VWSS_PPS_CAT_STATE_DOWNLOADING,
    VWSS_PPS_CAT_STATE_DOWNLOADED,
    VWSS_PPS_CAT_STATE_FAILED,
    VWSS_PPS_CAT_STATE_DELETED,
    VWSS_PPS_CAT_STATE_EXPIRED,
    VWSS_PPS_CAT_STATE_ACTIVE,

    VWSS_PPS_CAT_STATE_LASTVALUE
} VWSS_PPS_CAT_State;

typedef enum _VWSS_Booking_Recurrence_Type
{
    VWSS_BOOKING_RECURRENCE_TYPE_UNDEF = 0,
    VWSS_BOOKING_RECURRENCE_TYPE_NONE,
    VWSS_BOOKING_RECURRENCE_TYPE_DAILY,
    VWSS_BOOKING_RECURRENCE_TYPE_WEEKLY,
    VWSS_BOOKING_RECURRENCE_TYPE_WEEKDAY,
    VWSS_BOOKING_RECURRENCE_TYPE_WEEKEND,
    VWSS_BOOKING_RECURRENCE_TYPE_SERIES,
    VWSS_BOOKING_RECURRENCE_TYPE_SHOW,
} VWSS_Booking_Recurrence_Type;

#ifdef __cplusplus
extern "C" {
#endif


/** @brief Alloc and Initialize a new callback info structure
 *
 *  @retVal new callback Info
 */
VWSS_API_RestfulResponseCallbackInfo_t *VWSS_New_Restful_Callback_Info(void);

/** @brief parse a 1-byte hexdecimal value to uint8_t 
 *
 *  @param src[in]  -    begin of source string
 *  
 *  @retVal parsed byte
 */
uint8_t VWSS_Parse_Hexdecimal_Byte(const char *src);

/** @brief parse string parameter embedded in URI path, including parsing of !! escape sequence
 *
 *  @param src[in,out] - begin of source string
 */
char *VWSS_Parse_URI_Path_String_Parameter(const char **p_src);

/** @brief match provided string parameter embedded in URI path
 *
 *  This function will match param_name, or param_name + '/'
 *
 *  @param src[in]        - begin of source string
 *  @param param_name[in] - parameter to match
 *
 *  @retVal #>0   - length of string matched 
 *  @retVal #0    - not a match 
 */
uint32_t VWSS_Match_URI_Path_String_Parameter(const char *src, const char *param_name);

/** @brief parse URI string from src to dst, including parsing of percent escape sequence
 *
 *  @param src[in,out]  -    begin of source string
 *  @param srcSize[in,out] - source string size
 *  @param dst[out]        - begin of destination string
 *  @param dstSize[in]     - destination buffer size
 *  @param delimiter[in]   - delimiter, ',' for CMDC list, '\0' otherwise
 *  @retVal                - length of irl decoded string
 */
size_t VWSS_Parse_URI_String_Parameter(const char **src, uint32_t *srcSize, char *dst, uint32_t dstSize, char delimiter);

/** @brief Parse Restful Query String
 *
 *  @param[in] query - query string
 *  @param[in] query_len - query string len
 *  @param[in,out] offset - offset into query string for next param to be parsed
 *  @param[out] name - param name
 *  @param[out] name_len - param name length
 *  @param[out] value - value string
 *  @param[out] value_len - value string length
 */
void VWSS_Parse_Restful_Query_String(const char *query, size_t query_len, size_t *offset,
                                     const char **name, size_t *name_len,
                                     const char **value, size_t *value_len);



#ifdef __cplusplus
}
#endif

#endif /* VWSS_REQ_TYPES_H */
