/*****************************************************************************
*  Copyright (c) 2008  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name       :   DLNA
*  Task/Module Name   :   Digitally Living N/W Alliance (DLNA)
*  File Name          :   dlna_device.h
*  Author             :   Chandrashekar D Kadlajji
*  Originated         :   06/01/2009
*
*  Description        :   Consists of various structures & function prototypes
*
******************************************************************************
*
*  Modification History
*
*****************************************************************************/

#ifndef NAV_COMMON_H_INCLUDED
#define NAV_COMMON_H_INCLUDED

/*! @brief Following macros define parameters used during request formation */
#define NAV_FILTER_STR                  "Filter"

#define NAV_FILTER_ALL_VAL              "*"

#define NAV_OBJECT_ID_STR               "ObjectID"
#define NAV_DEFAULT_OBJECT_ID           "0"			/*CQ1477913 : RootContainerBrowse*/

#define NAV_START_INDEX_STR             "StartingIndex"
#define NAV_DEFAULT_START_INDEX         "0"			/*CQ1477913 : RootContainerBrowse*/

#define NAV_REQUESTED_COUNT_STR         "RequestedCount"
#define NAV_DEFAULT_REQUESTED_COUNT     "1"			/*CQ1477913 : RootContainerBrowse*/

#define NAV_CONTAINER_ID_STR            "ContainerID"

#define NAV_SEARCH_CRITERIA_STR         "SearchCriteria"

#define NAV_SORT_CRITERIA_STR           "SortCriteria"

#define NAV_ASCENDING_DC_TITLE_STR      "+dc:title"

#define NAV_DESCENDING_DC_TITLE_STR     "-dc:title"
#define NAV_DEFAULT_SORT_CRITERIA       ""			/*CQ1477913 : RootContainerBrowse*/


#define NAV_MEDIASHARE_ACTION_REQ_FILTER_ALL_VAL   "*"
/*For MRDVR*/
#define NAV_ACTION_REQ_FILTER_ALL_VAL   "\"*\""

#define NAV_COMMA_SEPERATOR_STR         " ,"

#define NAV_EMPTY_STR                   " "

#define NAV_DLNA_OBJ_SEPERATOR_STR      "."

#define NAV_MEDIASHARE_STR              "Yes"

#define NAV_MRDVR_STR              "NDS"

#define NAV_GATEWAY_STR              "CISCO"

#define NAV_VIDEOSCAPE_STR              "Videoscape"


typedef enum index_list_param
{
    NAV_INDEX_0,
    NAV_INDEX_1,
    NAV_INDEX_2,
    NAV_INDEX_MAX = NAV_INVALID_INDEX
}NAV_LIST_INDEX;

 /*ULive01302845*/
 typedef struct _pl_navigator_destroy
 {
     NAV_OPERATION_HANDLE session_handle;
     NAV_USER_COOKIE user_ctx;
 }PL_NAVIGATOR_DESTROY;

 typedef struct _pl_navigator_destroy_response
 {
    NAV_ULONG return_status;
 }PL_NAVIGATOR_DESTROY_RESPONSE;


/*Navigator simultaneouis browse session identifier is implemented in the way that the
least significant 12 bits denote the index in the simultaneous browse session. Next 19 bits
is used to denote the unique number. Most significant bit carries the kind of browse handling whether
brose session based or stream object based. This together will make sure that the value will
be unique acrooss different browse calls till unique number wraps around. */
#define BROWSE_SSN_IDENTIFIER_INDEX_MASK        (0xFFFFF000)
#define BROWSE_SSN_IDENTIFIER_UNIQUENUM_MASK    (0xE0000FFF)
#define BROWSE_SSN_IDENTIFIER_DEVICE_TYPE_MASK	(0x9FFFFFFF)
#define BROWSE_SSN_IDENTIFIER_BROWSE_HANDLING_TYPE_MASK	(0x7FFFFFFF)

#define BROWSE_SSN_IDENTIFIER_INDEX_SHIFT       (0)
#define BROWSE_SSN_IDENTIFIER_UNIQUENUM_SHIFT   (12)
#define BROWSE_SSN_IDENTIFIER_DEVICE_TYPE_SHIFT	(29)
#define BROWSE_SSN_IDENTIFIER_BROWSE_HANDLING_TYPE_SHIFT  (31)

#define GET_SSN_INDEX_OF_BROWSE_IDENTIFIER(X)   ((X & ~BROWSE_SSN_IDENTIFIER_INDEX_MASK) \
												>> BROWSE_SSN_IDENTIFIER_INDEX_SHIFT)



/*0 for session based and 1 for stream object based*/
#define BROWSE_HANDLING_TYPE_BROWSE_SESSION_BASED	0
#define BROWSE_HANDLING_TYPE_STREAM_OBJECT_BASED	1

#define GET_BROWSE_HANDLING_TYPE_OF_BROWSE_IDENTIFIER(X)   ((X & ~BROWSE_SSN_IDENTIFIER_BROWSE_HANDLING_TYPE_MASK) \
												>> BROWSE_SSN_IDENTIFIER_BROWSE_HANDLING_TYPE_SHIFT)

#define GET_DEVICE_TYPE_OF_BROWSE_IDENTIFIER(X)   ((X & ~BROWSE_SSN_IDENTIFIER_DEVICE_TYPE_MASK) \
												>> BROWSE_SSN_IDENTIFIER_DEVICE_TYPE_SHIFT)


 /******************************************************************************
 *
 *  Function Name : NAV_GetSortCapabilities
 *
 ******************************************************************************/
 /*!
 *     \brief This function is used to get the sort capabilities.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
 *                               Navigator are not destroyed
 ******************************************************************************/
NAV_API_STATUS NAV_GetSortCapabilities ( NAV_INT32 upnp_handle,
                                         NAV_UBYTE *cds_ctrl_url,
                                         NAV_UBYTE *sort_capabilities); /*CQ1256712*/

 /******************************************************************************
 *
 *  Function Name : NAV_GetSearchCapabilities
 *
 ******************************************************************************/
 /*!
 *     \brief This function is used to get the search capabilities.
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
 *                               Navigator are not destroyed
 ******************************************************************************/
 NAV_API_STATUS NAV_GetSearchCapabilities ( NAV_INT32 upnp_handle,
                                            NAV_UBYTE *cds_ctrl_url,
                                            NAV_UBYTE *search_capabilities);/*CQ1256712*/

/******************************************************************************
 *
 *  Function Name : NAV_SetCommonParameters
 *
 ******************************************************************************/
 /*!
 *     \brief This function is used to set the common parameters.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the creation of user agent.
 *                           2. NAV_STATUS_NOT_OK - If user agent creation failed.
 *
 ******************************************************************************/
 NAV_API_STATUS NAV_SetCommonParameters(NAV_IN  PARAMBAG_PARAMETER_BAG param_bag);

/******************************************************************************
 *
 *  Function Name : NAV_AddUserAgent
 *
 ******************************************************************************/
 /*!
 *     \brief This function is used to frame the user agent string.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the creation of user agent.
 *                           2. NAV_STATUS_NOT_OK - If user agent creation failed.
 *
 ******************************************************************************/
NAV_API_STATUS NAV_AddUserAgent(NAV_UBYTE* user_agent);



/*******************************************************************************
  *
  *  Function Name : NAV_SetParameter
  *
  *******************************************************************************/
 /*!
  *  \brief    :This function sets parameter(s) either locally or at server side.
  *
  *   *
  *  \param[in] session_handle           - Handle to the session.
  *  \param[in] param_bag                - Parameter bag containing parameters that need to be set.
  *  \param[in]SetParmeter_Callback   - callback which will be called after SetParameter
  *  \param[in] user_ctx                   - Client User Context which is returned as-is
  *                                                  in the call-back function NAV_SetParameterCallBackFn
  *
  *  \return  Returns the status of the request as NAV_API_STATUS.
  *                  Possible values are
  *             1. NAV_STATUS_OK              - If succesful
  *             2. NAV_STATUS_NOT_OK       - in case of failure
  *
  *******************************************************************************/
 NAV_API_STATUS NAV_SetParameter(
                         NAV_IN         NAV_OPERATION_HANDLE       session_handle,
                         NAV_IN         PARAMBAG_PARAMETER_BAG     param_bag,
                         NAV_IN         NAV_SetParameterCallBackFn SetParameter_Callback,
                         NAV_IN         NAV_USER_COOKIE            user_ctx)   ;



/*******************************************************************************
 *
 *  Function Name : NAV_check_locked
 *
 *******************************************************************************/
/*!
 *  \brief    This function parses rating metadata value and returns status
 *            whether it is parentally locked/not.
 *
 *  \param[in]  NAV_BYTE *tempstring - Pointer to the rating metadata value
 *
 *  \return     NAV_BOOL  - whether container is parentally locked/not.
 *
 *  CQ957836: [IN]: Parental rating Exceed PIN keep on coming even after
 *                  Lock removed from server.
 *******************************************************************************/
NAV_BOOL NAV_check_locked(NAV_BYTE *string);



/****************************************************************************
*
*  Function Name : NAV_COMMON_CheckAndSetPartialDevInfo
*
******************************************************************************/
/*!
*  \brief       if partial dev info does not exist in param bag get it from discovery session
*                and set it to parambag.
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/

NAV_API_STATUS NAV_COMMON_CheckAndSetPartialDevInfo(
                                NAV_IN  NAV_OPERATION_HANDLE browse_session_handle,
                                NAV_IN  PARAMBAG_PARAMETER_BAG param_bag);


/****************************************************************************
*
*  Function Name : NAV_COMMON_CheckAndSetPartialDevInfoEx
******************************************************************************/
/*!
*  \brief   Set partial dev info does from parambag.
*
*  \return
*
******************************************************************************/

NAV_API_STATUS NAV_COMMON_CheckAndSetPartialDevInfoEx(PARAMBAG_PARAMETER_BAG param_bag);


/****************************************************************************
*
*  Function Name : NAV_COMMON_IsPartialDevInfoExist
******************************************************************************/
/*!
*  \brief   Check if partial dev info exist in param bag or not.
*
*  \return
*
******************************************************************************/

NAV_BOOL NAV_COMMON_IsPartialDevInfoExist(NAV_IN  PARAMBAG_PARAMETER_BAG param_bag);

/****************************************************************************
*
*  Function Name : NAV_COMMON_GetPartialDevInfo
******************************************************************************/
/*!
*  \brief   Get partial dev info from discovery session using discovery seesion handle and udn.
*
*  \return
*
******************************************************************************/

NAV_API_STATUS NAV_COMMON_GetPartialDevInfo(NAV_IN  PARAMBAG_PARAMETER_BAG param_bag,
                                     NAV_OUT NAV_PARTIAL_DEVICE_INFO *partial_dev_info);


/****************************************************************************
*
*  Function Name : NAV_COMMON_SetPartialDevInfo
******************************************************************************/
/*!
*  \brief   Set partial dev info to param bag.
*
*  \return
*
******************************************************************************/

NAV_API_STATUS NAV_COMMON_SetPartialDevInfo(NAV_IN  PARAMBAG_PARAMETER_BAG param_bag,
                                    NAV_IN NAV_PARTIAL_DEVICE_INFO *partial_dev_info);


/******************************************************************************
 *
 *  Function Name : NAV_SetConfigParameters
 *
 ******************************************************************************/
 /*!
 *   \brief   This function sets the User Agent & Device filter parameters to SSM_UPNP
 *
 *
 *   \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - On success
 *                           2. NAV_STATUS_NOT_OK - On Failure
 ******************************************************************************/
NAV_API_STATUS NAV_SetConfigParameters(void) ;

/******************************************************************************
 *
 *  Function Name : NAV_AddDeviceFilter
 *
 ******************************************************************************/
 /*!
 *     \brief   This function is used to featch the Device Filter parameters from
 *              Navigator Common Parambag.
 *
 *     \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK -  On successful operation
 *                           2. NAV_STATUS_NOT_OK - On failure condition
 *
 ******************************************************************************/
NAV_API_STATUS NAV_AddDeviceFilter(NAV_DEVICE_FILTER *dev_filters);/*CQ1256712*/


void NAV_COMMON_DestroyEventHdlrPayload(void * p_payload);

NAV_API_STATUS NAV_COMMON_GetAggParamFromParamBag(PARAMBAG_PARAMETER_BAG param_bag,
                                            NAV_PARAM_TYPE  param_type,void *payload);

NAV_API_STATUS NAV_GetParmeterDummy_Callback(NAV_SESSION_TYPE session_type,NAV_OPERATION_HANDLE  session_handle,
                                             NAV_SESSION_PROPERTY *properties, NAV_USHORT req_count);

NAV_API_STATUS NAV_Set_AcceptLanguage_Property(NAV_UBYTE * p_accept_lang);

NAV_ULONG NAV_COMMON_GetRTCTics(void);

NAV_BOOL NAV_Verify_Manufacturer_Type(NAV_UBYTE *model_desc);

NAV_API_STATUS NAV_COMMON_GetSessionPropertyInfo(NAV_PARTIAL_DEVICE_INFO *p_dev_info,
                                                NAV_UBYTE* udn_str, NAV_BYTE* disc_handle_str);

NAV_API_STATUS GetDeviceInfo(NAV_PARTIAL_DEVICE_INFO * p_partial_dev_info, NAV_UBYTE *udn);

/******************************************************************************
 *
 *  Function Name : NAV_Lock
 *
 ******************************************************************************/
 /*!
 *   \brief   This is a wrapper function to OSSempend Interface.
 *
 *   \return  None
 *
 ******************************************************************************/
void NAV_Lock(OS_EVENT *pevent, NAV_USHORT timeout, NAV_UBYTE *err);

/******************************************************************************
 *
 *  Function Name : NAV_UnLock
 *
 ******************************************************************************/
 /*!
 *   \brief   This is a wrapper function to OSSempost Interface.
 *
 *   \return  OS_STATUS
 *
 ******************************************************************************/
NAV_USHORT NAV_UnLock(OS_EVENT *pevent);

/*CQ01461654*/
NAV_BOOL NAV_COMMON_IsNaviSessionIdValid(NAV_OPERATION_HANDLE session_id);

NAV_BOOL NAV_COMMON_IsNavSessionTypeValid(NAV_SESSION_TYPE session_type);

NAV_API_STATUS NAV_COMMON_SendDestroySyncPostEvent(NAV_OPERATION_HANDLE session_handle,
                                                   NAV_USER_COOKIE user_cookie,
                                                   NAV_INT_EventHandler event_handler);
/*ULive01723356*/
void NAV_COMMON_SetActionResultInPBag(PARAMBAG_PARAMETER_BAG param_bag, NAV_ACTION_RESULT_FORMAT result_format);
void NAV_COMMON_SetActionResultFormat(PARAMBAG_PARAMETER_BAG param_bag);
NAV_PARTIAL_DEVICE_INFO * NAV_COMMON_GetPDevInfoFromPBag(PARAMBAG_PARAMETER_BAG param_bag);
NAV_RESPONSE_TYPE NAV_COMMON_GetActionTypeFromDeviceInformation(NAV_PARTIAL_DEVICE_INFO *p_dev_info);
NAV_RESPONSE_TYPE NAV_COMMON_GetActionTypeFromPBag(PARAMBAG_PARAMETER_BAG param_bag);


NAV_SERVER_TYPE NAV_COMMON_GetServerTypeFromManufacturer(
                                NAV_IN NAV_UBYTE *p_manufacturer);

NAV_AUTHENTICATION_TYPE NAV_COMMON_GetAuthenticationSettingForDevice(NAV_SERVER_TYPE server_type);

#if defined(MRDVR_SRS_CLIENT)
typedef void (*ActionResponseCb)(NAV_OPERATION_HANDLE client_handle,
                                 NAV_OPERATION_HANDLE service_handle,
                                 NAV_ULONG cookie,
                                 SYSTEM_STATUS ret_status,
                                 int32_t error_code,
                                 const char* error_text,
                                 SYSTEMUTIL_XML_Document_t action_result);
#endif /* MRDVR_SRS_CLIENT */

#ifdef ENABLE_EXTD_DBG
void NAV_COMMON_PrintDeviceInfo(NAV_DEVICE  *p_device );
void NAV_COMMON_PrintString(NAV_UBYTE * p_func_name, NAV_UBYTE * p_disp_str);

/*Reference: PRINTF Logging used for Iteration-1 QC testing*/
void NAV_COMMON_PrintAddDeviceNotification(NAV_DEVICE  *p_device);
void NAV_COMMON_PrintRemoveDeviceNotification(NAV_DEVICE  *p_device);
void NAV_COMMON_PrintMediaDeviceInfo(NAV_DEVICE  *p_device);
#endif


#endif

