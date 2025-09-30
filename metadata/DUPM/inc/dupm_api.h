/*****************************************************************************
*  Copyright (c) 2013  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : DUPM(User Profile Manager)
*  File Name         : dupm_api.h
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       :
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

/*! @brief Handle returned by DUPMC */
typedef uint32_t DUPM_API_HANDLE;

/*! @brief Status returned by DUPMC */
typedef uint32_t DUPM_API_STATUS;

/*!
 *  @brief  Requested operation was successful.
 *  Except this value, all the other return values are warning
 *  or error.
 */

#define DUPM_API_STATUS_OK                               (0)

/*!
 *  @brief  There was an unknown error occurred while executing the
 *  request.
 */

#define DUPM_API_STATUS_NOT_OK                           (1)

#define DUPM_API_STATUS_ASYNCH                           (2)

#define DUPM_API_STATUS_AWAITING_RESPONSE                (3)

#define DUPM_API_STATUS_NETWORK_NOT_CONNECTED            (4)

#define DUPM_API_STATUS_INVALID_PARAMETER                (5)

#define DUPM_API_STATUS_FEATURE_NOT_SUPPORTED            (6)

#define DUPM_API_STATUS_INVALID_HANDLE                   (7)

#define DUPM_API_STATUS_RESOURCE_CREATION_FAILED         (8)

#define DUPM_API_STATUS_UNINTIALIZED                     (9)

#define DUPM_API_STATUS_ALREADY_INTIALIZED               (10)

#define DUPM_API_STATUS_PARTIAL                          (11)

#define DUPM_API_STATUS_SAC_FAILURE			(12)

#define DUPM_MAX_SERVER_URI_LENGTH                       (256)

#ifndef DUPM_MAX_HOUSEHOLD_ID_LEN
#define DUPM_MAX_HOUSEHOLD_ID_LEN                        (20)
#endif

#ifndef DUPM_MAX_VOD_CATALOGUE_ID_LEN
#define DUPM_MAX_VOD_CATALOGUE_ID_LEN                    (20)
#endif

#ifndef DUPM_MAX_STRING_PROP_VALUE_LEN
#define DUPM_MAX_STRING_PROP_VALUE_LEN                   (20)
#endif

/*!
 *  @brief  This enumerates the list of subscription types supported
 */
typedef enum DUPM_API_SUBSCRIPTION_TYPE
{
  DUPM_API_SUBSCRIPTION_UNDEF,
  DUPM_API_SUBSCRIPTION_TYPE_CDVR,
  DUPM_API_SUBSCRIPTION_TYPE_RESTART,
  DUPM_API_SUBSCRIPTION_TYPE_TBR,
  DUPM_API_SUBSCRIPTION_TYPE_LAST_VALUE
} DUPM_API_SUBSCRIPTION_TYPE;

/*!
 *  @brief  This enumerates the various operations
 *  supported by DUPMC
 */
typedef enum DUPM_API_OPERATION_TYPE
{
  DUPM_API_OPERATION_TYPE_UNDEF,
  DUPM_API_OPERATION_TYPE_GET,
  DUPM_API_OPERATION_TYPE_SET,
  DUPM_API_OPERATION_TYPE_LAST_VALUE
} DUPM_API_OPERATION_TYPE;

/*!
 *  @brief  This enumerates the list of property reterival status
 */
typedef enum DUPM_API_PROPERTY_STATUS
{
  DUPM_API_PROPERTY_STATUS_UNDEF,                               /* 0  */
  DUPM_API_PROPERTY_STATUS_OK,                                  /* 1  */
  DUPM_API_PROPERTY_STATUS_PARTIAL,                             /* 2  */
  DUPM_API_PROPERTY_STATUS_AWAITING_RESPONSE,                   /* 3  */
  DUPM_API_PROPERTY_STATUS_ERROR_UNAUTHORIZED,                  /* 4  */
  DUPM_API_PROPERTY_STATUS_ERROR_BAD_REQUEST,                   /* 5  */
  DUPM_API_PROPERTY_STATUS_ERROR_FORBIDDEN,                     /* 6  */
  DUPM_API_PROPERTY_STATUS_ERROR_INTERNAL_SERVER_ERROR,         /* 7  */
  DUPM_API_PROPERTY_STATUS_ERROR_SERVICE_UNAVAILABLE,           /* 8  */
  DUPM_API_PROPERTY_STATUS_ERROR_NOT_FOUND,                     /* 9  */
  DUPM_API_PROPERTY_STATUS_ERROR_COULDNT_RESOLVE_HOST,          /* 10 */
  DUPM_API_PROPERTY_STATUS_ERROR_COULDNT_CONNECT,               /* 11 */
  DUPM_API_PROPERTY_STATUS_ERROR_REQUEST_TIMED_OUT,             /* 12 */
  DUPM_API_PROPERTY_STATUS_ERROR_SSL_COULDNT_CONNECT,           /* 13 */
  DUPM_API_PROPERTY_STATUS_ERROR_SSL_CERTIFICATE_ISSUE,         /* 14 */
  DUPM_API_PROPERTY_STATUS_LAST_VALUE                           /* 15 */
} DUPM_API_PROPERTY_STATUS;

/*!
 *  @brief  This enumerates the list of property types supported
 */
typedef enum DUPM_API_PROPERTY
{
   DUPM_API_PROPERTY_UNDEF,
   DUPM_API_PROPERTY_USER_RATING,           /* Write and asynch */
   DUPM_API_PROPERTY_PROVISIONING_INFO,     /* Read  and synch */
   DUPM_API_PROPERTY_SYNCHRONIZE_FAVOURITE, /* Read/Write and async */
   DUPM_API_PROPERTY_USER_RATING_POST,      /* Write and asynch */
   DUPM_API_PROPERTY_LAST_VALUE
} DUPM_API_PROPERTY;

typedef enum DUPM_API_OPERATION_FLAG
{
    DUPM_API_OPERATION_FLAG_UNDEF,
    DUPM_API_OPERATION_FLAG_MOST_RECENT, /* Ignore cache values and always go to server and fetch latest data */
    DUPM_API_OPERATION_FLAG_LAST_VALUE
} DUPM_API_OPERATION_FLAG;

/*!
 *  @brief  This enumerates different provision info types.
 */
typedef enum DUPM_API_SERVER_TYPE
{
  DUPM_API_SERVER_TYPE_UNDEF,
  DUPM_API_SERVER_TYPE_UPM,
  DUPM_API_SERVER_TYPE_CMDC,
  DUPM_API_SERVER_TYPE_TMS,
  DUPM_API_SERVER_TYPE_PPS,
  DUPM_API_SERVER_TYPE_PRM,
  DUPM_API_SERVER_TYPE_CONNECTION_MANAGER,
  DUPM_API_SERVER_TYPE_LAST_VALUE
}DUPM_API_SERVER_TYPE;

typedef enum DUPM_API_PROVISION_INFO_TYPE
{
  DUPM_API_PROVISION_INFO_TYPE_UNDEF,
  DUPM_API_PROVISION_INFO_TYPE_SERVER,
  DUPM_API_PROVISION_INFO_TYPE_HOUSEHOLD_ID,
  DUPM_API_PROVISION_INFO_TYPE_VOD_CATALOGUE_ID,
  DUPM_API_PROVISION_INFO_TYPE_CMDC_REGION_ID,
  DUPM_API_PROVISION_INFO_TYPE_ENABLED_SERVICES,
  DUPM_API_PROVISION_INFO_TYPE_DISK_QUOTA,
  DUPM_API_PROVISION_INFO_TYPE_TUNER_QUOTA,
  DUPM_API_PROVISION_INFO_TYPE_LAST_VALUE
}DUPM_API_PROVISION_INFO_TYPE;

typedef struct DUPM_API_UPM_SERVER_INFO
{
    UBYTE *server_address;
    UBYTE  timeout; /*!< Unable to get response within a stipulated time */
    UBYTE  retries; /*!<Repeated trial on occurence of error */
}DUPM_API_UPM_SERVER_INFO;

/* List of enumerations to be set for every request made
* Based on the filter type mentioned the data is retrieved from the server
* This filter types are for the dupm properties
*/
typedef enum _DUPM_API_FILTER_TYPE_
{
    DUPM_API_FILTER_TYPE_UNDEF                  , /*!<  Undefined value */
    DUPM_API_FILTER_TYPE_LOCATOR                , /*! Returns services (and events within the window) from this Service locator. */
    DUPM_API_FILTER_TYPE_PROFILE_ID             , /*! Unique identifier for a customer's user profile */
    DUPM_API_FILTER_TYPE_PANEL_ID               , /*! Unique identifier Panel ID */
    DUPM_API_FILTER_TYPE_CONTENT_IDENTIFIER     , /*!  Null Terminated String: Format content_id~instance_id */
    DUPM_API_FILTER_TYPE_STAR_RATING_VALUE      , /*! Integer value for setting the star rating*/
    DUPM_API_FILTER_TYPE_LIKE_OR_DISLIKE_BOOLEAN, /*! Boolean value for setting the content like/dislike*/
    DUPM_API_FILTER_TYPE_CLIENT_ID              , /*! Null Terminated String for DUPM module expects as char ptr */
    DUPM_API_FILTER_TYPE_LAST_VALUE               /*!<  Last value                                                           */
}DUPM_API_FILTER_TYPE;

/*!
  *   64 Bit - Unsigned Int Type
*/
typedef struct _DUPM_API_64BIT_UINT_
{
    uint32_t lsb; /*!< LSB value  */
    uint32_t msb; /*!< MSB value */
}DUPM_API_64BIT_UINT;

/*!
  * Configuration information for Filter Type
  */
typedef struct _DUPM_API_CONFIG_INFO_
{
   uint32_t num_of_values; /* Used when a list of ids (offer / instance) has to be passed */
   union
   {
      uint8_t *p_char_value;    /*!< Array of char values */
      uint32_t *p_uint_value;    /*!< Array of Integer values */
      bool *p_bool_value;  /*!< Array of bool values */
      SYSTEMSTRING_Handle *p_str_handle;         /*!< Array of string values */
      SYSTEMLOCATOR_Handle *p_sysloc_handle;     /*!< Array of System locator values */
      SYSTEMLANG_ISO639 *p_syslang_handle;     /*!< Array of System lang values */
      DUPM_API_64BIT_UINT *p_uint64_value;     /*!< Array of Integer[64] values. For Future use if int64 comes as filter */
   }value;
} DUPM_API_CONFIG_INFO;

/*!
  *   Filter configuration params to be set for each request before sending
  */
typedef struct _DUPM_API_FILTER_CONFIG_PARAMS_
{
   DUPM_API_FILTER_TYPE filter_type;
   DUPM_API_CONFIG_INFO config_info;
} DUPM_API_FILTER_CONFIG_PARAMS;

typedef struct _DUPM_API_USER_RATING_INFO_
{
    ULONG rating_value; /* Rating value to be get/set */
    UBYTE number_of_config;
    DUPM_API_FILTER_CONFIG_PARAMS *filter_params; /* Filter params to identify the content */
} DUPM_API_USER_RATING_INFO;
typedef struct _DUPM_API_USER_RATING_POST_INFO_
{
    UBYTE number_of_config;
    DUPM_API_FILTER_CONFIG_PARAMS *filter_params; /* Filter params to identify the content */
} DUPM_API_USER_RATING_POST_INFO;

/*!
 *  @brief enabled service
 */
typedef struct DUPM_API_ENABLED_SERVICE
{
  DUPM_API_SUBSCRIPTION_TYPE subscription_type;
  bool subscription_status; /* _Out_ */
  UBYTE reserved[3];
} DUPM_API_ENABLED_SERVICE;

/*!
 *  @brief subscription status
 */
typedef struct DUPM_API_ENABLED_SERVICES_INFO
{
  UBYTE num_of_enabled_services;
  DUPM_API_ENABLED_SERVICE *enabled_services;
}DUPM_API_ENABLED_SERVICES_INFO;

/*! @brief Provisioning Server Info */
typedef struct DUPM_API_SERVER_CONFIG
{
  uint8_t server_uri[DUPM_MAX_SERVER_URI_LENGTH];
  uint8_t timeout;
  uint8_t retries;
}DUPM_API_SERVER_CONFIG;

/*! @brief Url Info */
typedef struct DUPM_API_SERVER_INFO
{
  DUPM_API_SERVER_TYPE server_type;
  union
  {
      DUPM_API_SERVER_CONFIG server_config;
  }info;
}DUPM_API_SERVER_INFO;

/*! @brief Server Info */
typedef struct DUPM_API_SERVER_PROV_INFO
{
    UBYTE no_of_prov_servers;
    DUPM_API_SERVER_INFO *server_info;
}DUPM_API_SERVER_PROV_INFO;

/*! @brief Provisioning Info */
typedef struct DUPM_API_PROVISION_INFO
{
    DUPM_API_PROVISION_INFO_TYPE provision_info_type;
    union
    {
        DUPM_API_SERVER_PROV_INFO server_info;
        DUPM_API_ENABLED_SERVICES_INFO enabled_services_info;
        UBYTE household_id[DUPM_MAX_HOUSEHOLD_ID_LEN];
        UBYTE vod_catalogue_id[DUPM_MAX_VOD_CATALOGUE_ID_LEN];
        UBYTE cmdc_region_id[DUPM_MAX_STRING_PROP_VALUE_LEN];
        ULONG disk_quota;
        ULONG tuner_quota;
    }info;
}DUPM_API_PROVISION_INFO;

typedef struct DUPM_API_PROVISION_INFO_LIST
{
    UBYTE num_of_prov_info;
    DUPM_API_PROVISION_INFO *prov_info;
}DUPM_API_PROVISION_INFO_LIST;

/*!
 *  @brief  Property structure
 */
typedef struct DUPM_API_PROPERTY_INFO
{
  DUPM_API_PROPERTY    type;            /* _in_ */
  DUPM_API_PROPERTY_STATUS prop_status; /* _out_ */
  union
  {
     DUPM_API_PROVISION_INFO_LIST   *provisioning_info_list;   /* _in_out_ */
     DUPM_API_USER_RATING_INFO      *user_rating_info;
     DUPM_API_USER_RATING_POST_INFO *user_rating_post_info;
    /* SYNCHRONIZE_FAVOURITE  : TBD */
  }property_data;
} DUPM_API_PROPERTY_INFO;

/*!
 *  @brief  Property request structure
 */
typedef struct DUPM_API_PROPERTY_REQUEST
{
    DUPM_API_OPERATION_TYPE  operation_type;   /* _in_   */
    DUPM_API_OPERATION_FLAG  operation_flag;   /* _in_  */
    DUPM_API_PROPERTY_INFO   *property_info;   /* _in_out_ */
    uint32_t                 num_of_property;  /* _in_    */
} DUPM_API_PROPERTY_REQUEST;

/*!
 *  @brief  Asynchronous Property response event
 */
typedef struct DUPM_API_RESPONSE_EVENT
{
  DUPM_API_HANDLE	   	   request_handle;
  DUPM_API_STATUS 		   status;
  DUPM_API_OPERATION_TYPE  operation_type;
  DUPM_API_PROPERTY_INFO   *property_response;
  uint32_t                 num_property;
}DUPM_API_RESPONSE_EVENT;

/*!
 *  @brief  Smart card status
 */

typedef enum _DUPM_API_CA_CARD_STAT
{
  DUPM_API_CA_CARD_STAT_UNDEF,
  DUPM_API_CA_CARD_STAT_INSERTED,
  DUPM_API_CA_CARD_STAT_REMOVED,
  DUPM_API_CA_CARD_STAT_READY,
  DUPM_API_CA_CARD_STAT_CONFIGURED,
  DUPM_API_CA_CARD_STAT_LAST_VALUE
}DUPM_API_CA_CARD_STAT;

/*!
 *  @brief  Client parameter type.
 */

typedef enum _DUPM_API_PARAM_TYPE
{
    DUPM_API_PARAM_TYPE_UNDEF,
    DUPM_API_PARAM_TYPE_SMARD_CARD_INFO,
    DUPM_API_PARAM_TYPE_LAST_VALUE
}DUPM_API_PARAM_TYPE;

typedef struct _DUPM_API_PARAM_SMART_CARD_INFO
{
   DUPM_API_CA_CARD_STAT    smart_card_status;
   UBYTE                    card_id_check_digit;
   ULONG                    smart_card_id;
} DUPM_API_PARAM_SMART_CARD_INFO;

typedef union _DUPM_API_PARAM_DETAILS
{
    DUPM_API_PARAM_SMART_CARD_INFO *pstCardInfo;
}DUPM_API_PARAM_DETAILS;

typedef struct _DUPM_API_CLIENT_PARAM
{
    DUPM_API_PARAM_TYPE     enParamType;
    DUPM_API_PARAM_DETAILS  *punParamDetails;
}DUPM_API_CLIENT_PARAM;

/*! \brief Function pointer for the property status change callback
  *  \param property_update  property update
  */
typedef void ( *DUPM_API_PropertyListenerCb) (DUPM_API_PROPERTY_INFO *property_update);

/*! \brief Function pointer for the property request response callback
  *  \param response     property response
  */
typedef void ( *DUPM_API_ResponseListenerCb) (DUPM_API_RESPONSE_EVENT *response);


/*! \brief send the property request to the server
 *  received from App Engine and PPM.
 *  DUPM will process the request in its task context
 *  \param property_request: property request
 *  \param clbk: function pointer for the response callback
 *  \retval DUPM_API_STATUS_OK if success else DUPM_API_STATUS_NOT_OK
 */

DUPM_API_STATUS DUPM_API_SendPropertyRequest (
       DUPM_API_PROPERTY_REQUEST *request, DUPM_API_ResponseListenerCb
       Clbk, DUPM_API_HANDLE *request_handle );


/*! \brief register property status change listener
 *  received from App Engine, PPM
 *  DUPM will call listeners in its task context.
 *  \param property_type: property type
 *  \param clbk: function pointer for the callback
 *  \retval DUPMC_API_STATUS_OK if success else DUPMC_API_STATUS_NOT_OK
 */
DUPM_API_STATUS DUPM_API_RegisterPropertyUpdateListener (
        uint32_t num_of_props,DUPM_API_PROPERTY *property_list,
        DUPM_API_PropertyListenerCb Clbk);

/*NOTE: Currently we will support listener only for subscription status and provisioning info.
  For remaining properties this function will return FEATURE_NOT_SUPPORTED.*/

/*! \brief sets the UPM server address. This should be called before any request made to DUPM.
 *  Unless the UPM server address is set. DUPM cannot communicate with UPM server
 *  \param upm_serv_info: server information of UPM
 *  \retval DUPMC_API_STATUS_OK if success else DUPMC_API_STATUS_NOT_OK
 */
DUPM_API_STATUS DUPM_API_SetUPMServerAddress(DUPM_API_UPM_SERVER_INFO *upm_serv_info);

/*! \brief gets the desired server provision information.
 *  \param prov_info_type: server type for which provision information is required
 *  \param priv_prov_info: server information
 *  \retval DUPMC_API_STATUS_OK if success else DUPMC_API_STATUS_NOT_OK
 */
DUPM_API_STATUS DUPM_API_GetProvisionInfo(DUPM_API_SERVER_TYPE prov_info_type,PROVISION_INFORMATION *priv_prov_info);

/*! \brief This API will call from the App Engine
 *  to set the client paramters.
 *  \param pstClientParam: Client param info.
 *  \retval DUPMC_API_STATUS_OK if success else DUPMC_API_STATUS_NOT_OK
 */

DUPM_API_STATUS DUPM_API_SetCLientParameters(DUPM_API_CLIENT_PARAM *pstClientParam);

