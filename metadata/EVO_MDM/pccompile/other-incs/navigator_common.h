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

#define NAV_START_INDEX_STR             "StartingIndex"

#define NAV_REQUESTED_COUNT_STR         "RequestedCount"

#define NAV_CONTAINER_ID_STR            "ContainerID"

#define NAV_SEARCH_CRITERIA_STR         "SearchCriteria"

#define NAV_SORT_CRITERIA_STR           "SortCriteria"

#define NAV_ASCENDING_DC_TITLE_STR      "+dc:title"

#define NAV_DESCENDING_DC_TITLE_STR     "-dc:title"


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


#endif

