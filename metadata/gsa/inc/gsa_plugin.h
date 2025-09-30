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
*  Project Name        : GSA
*  Task/Module Name    : Plug-in
*  File Name           : gsa_plugin.h
*  Author              : Chethan KR, Avinash A
*  Originated          :
*
*  Description         :
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifndef _GSA_PLUGIN_H
#define _GSA_PLUGIN_H

#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif /* ENABLE_LP64_SUPPORT */
/*! \file gsa_plugin.h
 *  \brief GSA API's called by plugins and GSA interfaces for plugins.
 *
 *  The GSA interface file.
 *
 */

/** @defgroup GSA_Operations GSA Operations*/
/*! @{ */

/*! @defgroup GSA_PLUGIN_SOURCE_FLAG Plugin Source Flags*/
/*! @{ */

#define GSA_PLUGIN_SOURCE_FLAGS_UNDEF                     (0x00U)
#define GSA_PLUGIN_SOURCE_FLAGS_LOCAL                     (0x01U)
#define GSA_PLUGIN_SOURCE_FLAGS_HOME_NETWORK              (0x02U)
#define GSA_PLUGIN_SOURCE_FLAGS_REMOTE_SERVER             (0x04U)
#define GSA_PLUGIN_SOURCE_FLAGS_SERVER_AGGREGATION        (0x08U)

/*! @} */
/*! @} */

/** @defgroup GSA_GENERAL_DEFINITIONS GSA General Definitions*/
/*! @{ */

#define GSA_PLUGIN_HANDLE_ILLEGAL              (0)    /*!< @brief Illegal Plug-in handle. */

/** @brief Enumerations listing the various GSA Plug-in search states. */
typedef enum GSA_PLUGIN_SEARCH_STATUS_
{
    GSA_PLUGIN_SEARCH_STATUS_UNDEF,                /*!< @brief Undefined Search Status. */
    GSA_PLUGIN_SEARCH_STATUS_INITIATED,            /*!< @brief Search Initiated.*/
    GSA_PLUGIN_SEARCH_STATUS_PARTIAL,              /*!< @brief Search in progress but partial
                                                        results are available.*/
    GSA_PLUGIN_SEARCH_STATUS_COMPLETED,            /*!< @brief Search completed.*/
    GSA_PLUGIN_SEARCH_STATUS_INTERRUPTED,          /*!< @brief Search Interrupted.*/
    GSA_PLUGIN_SEARCH_STATUS_FAILED,               /*!< @brief Search Failed.*/
    GSA_PLUGIN_SEARCH_STATUS_CLOSED,               /*!< @brief Session has been closed. */
    GSA_PLUGIN_SEARCH_STATUS_UNKNOWN,              /*!< @brief Search status for plugins to return when the results list is of unknowable size.*/
    GSA_PLUGIN_SEARCH_STATUS_LAST_VALUE            /*!< @brief Last value of Search Status. */
}GSA_PLUGIN_SEARCH_STATUS;

/** @brief Enumerations listing the various GSA Plug-in retrieval states. */
typedef enum GSA_PLUGIN_RETRIEVAL_STATUS_
{
    GSA_PLUGIN_RETRIEVAL_STATUS_UNDEF,                /*!< @brief Undefined Retrieval Status. */
    GSA_PLUGIN_RETRIEVAL_STATUS_COMPLETED,            /*!< @brief Retrieval completed.*/
    GSA_PLUGIN_RETRIEVAL_STATUS_FAILED,               /*!< @brief Retrieval Failed.*/
    GSA_PLUGIN_RETRIEVAL_STATUS_LAST_VALUE            /*!< @brief Last value of Retrieval Status. */
}GSA_PLUGIN_RETRIEVAL_STATUS;

/** @brief Enumerations listing the various types of memmory which GSA can allocate for plugins in GSA pool. */
typedef enum GSA_MEM_TYPE_
{
    GSA_MEM_TYPE_UNDEF,                     /*!< @brief Undefined Result type*/
    GSA_MEM_GSA_RESULT_STRING_TYPE,         /*!< @brief the memmory has to be allocated with a type of GSA_RESULT_STRING type*/
    GSA_MEM_GSA_SEARCH_RESULT_TYPE,         /*!< @brief the memmory has to be allocated with a type of GSA_SEARCH_RESULT type*/
    GSA_MEM_GSA_AUTO_COMPLETE_RESULT_TYPE,  /*!< @brief the memmory has to be allocated with a type of GSA_AUTO_COMPLETE_RESULT type*/
    GSA_MEM_GSA_PARAM_QUERY_RESULT_TYPE,    /*!< @brief the memmory has to be allocated with a type of PARAM_QUERY_RESULT type*/
    GSA_MEM_GSA_SERIALIZED_LOCATOR,         /*!< @brief the memmory has to be allocated with a type of uint8_t type*/
    GSA_MEM_GSA_DVB_EVENT_REF_TYPE,         /*!< @brief the memmory has to be allocated with a type of GSA_DVB_EVENT_REF type*/
    GSA_MEM_GSA_RESULT_PLAIN_STRING_TYPE,   /*!< @brief the memmory has to be allocated with a type of uint8_t type*/
    GSA_MEM_GSA_DLNA_OBJECT_LOCATOR,        /*!< @brief the memmory has to be allocated with a type of GSA_LOCATOR_TYPE_DLNA_OBJECT type*/    
    GSA_MEM_TYPE_LAST_VALUE
}GSA_MEM_TYPE;



/** @brief  Enumeration listing the Plug-in return status. */
typedef enum GSA_PLUGIN_STATUS_
{
    GSA_PLUGIN_STATUS_UNDEF,            /*!< @brief Undefined Plug-in status. */
    GSA_PLUGIN_STATUS_OK,               /*!< @brief Execution completed successfully. */
    GSA_PLUGIN_STATUS_NOT_OK,           /*!< @brief Execution faile. */
    GSA_PLUGIN_STATUS_INVALID_PARAM,    /*!< @brief Invalid/Bad API parameters. */
    GSA_PLUGIN_STATUS_OUT_OF_MEMORY,    /*!< @brief Plug-in out of memory. */
    GSA_PLUGIN_STATUS_OUT_OF_RESOURCE,  /*!< @brief Plug-in out of resources. */
    GSA_PLUGIN_STATUS_NOT_READY,        /*!< @brief Plug-in in Busy state. */
    GSA_PLUGIN_STATUS_INTERNAL_ERROR,   /*!< @brief Plug-in Internal error. */
    GSA_PLUGIN_STATUS_LAST_VALUE        /*!< @brief Last Value of Plug-in Status. */
}GSA_PLUGIN_STATUS;


/** @brief Enumeration used by plugin register whether it supports source ordering sort or not. */
typedef enum GSA_PLUGIN_SOURCE_ORDERING_CAPABILITY_
{
    GSA_PLUGIN_SOURCE_ORDERING_CAPABILITY_UNDEF,      /*!< @brief Undefined source ordering capability. */
    GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED,             /*!< @brief Results Ordering based on Search Source Supported. */
    GSA_PLUGIN_SOURCE_ORDERING_NOT_SUPPORTED,         /*!< @brief Results Ordering based on Search Source Not supported. */
    GSA_PLUGIN_SOURCE_ORDERING_CAPABILITY_LAST_VALUE  /*!< @brief Last value of source ordering capability. */
}GSA_PLUGIN_SOURCE_ORDERING_CAPABILITY;


/** @brief Enumeration  */
typedef enum GSA_VALIDATION_TYPE_
{
    GSA_VALIDATION_TYPE_UNDEF,          /*!< @brief Undefined Validation Type. */
    GSA_VALIDATION_TYPE_SEARCH,         /*!< @brief Validation Type Search. */
    GSA_VALIDATION_TYPE_AUTOCOMPLETE,   /*!< @brief Validation Type Autocomplete. */
    GSA_VALIDATION_LAST_VALUE           /*!< @brief Last Value of Validation Type. */
}GSA_VALIDATION_TYPE;

/** @brief Enumeration operation type */
typedef enum GSA_OPERATION_TYPE_
{
    GSA_OPERATION_TYPE_UNDEF,             /*!< @brief Undefined Operation Type. */
    GSA_OPERATION_TYPE_SEARCH,            /*!< @brief Search operation Type which is like Content Search. */
    GSA_OPERATION_TYPE_AUTOCOMPLETE,      /*!< @brief Autocomplete operation Type which is like Keyword Search. */
    GSA_OPERATION_TYPE_QUERY_PARAMETER,   /*!< @brief Query operation Type which is like Advance Search. */
    GSA_OPERATION_TYPE_LAST_VALUE         /*!< @brief Undefined Operation Type. */
}GSA_OPERATION_TYPE;

/** @brief  Type used for GSA Plug-in Search handle. */
typedef uint32_t GSA_PLUGIN_SEARCH_HANDLE;

/** @brief  Type used for GSA Plug-in querydle. */
typedef uint32_t GSA_PLUGIN_PARAM_QUERY_HANDLE;

/** @brief  Tyoe used for GSA Plug-in Autocomplete handle. */
typedef uint32_t GSA_PLUGIN_AUTOCOMPLETE_HANDLE;

/** @brief  Type used for GSA Plug-in handle */
typedef uint32_t GSA_PLUGIN_HANDLE;

/** @brief  Type used for GSA Plug-in user context. */
#ifdef ENABLE_LP64_SUPPORT
typedef uintptr_t GSA_PLUGIN_USER_CTX;
#else
typedef uint32_t GSA_PLUGIN_USER_CTX;
#endif 

/** @brief  Type used for GSA Plugin source flags */
typedef uint32_t  GSA_PLUGIN_SOURCE_FLAGS;
/*! @} */

/** @defgroup GSA_Search Search */
/*! @{ */

/** @defgroup GSA_Search_Plugin_Interface Search Plugin Interface */
/*! @{ */

/** @brief GSA_PLUGIN_PARAM_VALUE_MAP structure. A list of this structure is used to give number of
    paramater associated with each and every query params.*/

typedef struct GSA_PLUGIN_SEARCH_RESPONSE_
{
    GSA_PLUGIN_SEARCH_STATUS search_status;
    GSA_ERROR_SOURCE search_error_source;
    GSA_ERROR_ID search_error_id;
    SYSTEMSTRING_Handle search_error_description;
}GSA_PLUGIN_SEARCH_RESPONSE;

typedef struct GSA_PLUGIN_PARAM_VALUE_MAP_
{
    GSA_PARAM_TYPE  param;                   /*!< @parameter. */
    uint32_t        nb_values;               /*!< @number of values associated*/
}GSA_PLUGIN_PARAM_VALUE_MAP;

/** @brief GSA_PLUGIN_RETRIEVAL_REQUEST_PARAM structure. A list of this structure is used to give
    retrieval request parameter.*/
typedef struct GSA_PLUGIN_RETRIEVAL_REQUEST_PARAM_
{
    uint32_t retrieval_index;               /*!< @retrieval_index. */
    uint32_t num_elems;                     /*!< @number of elements requested. */
}GSA_PLUGIN_RETRIEVAL_REQUEST_PARAM;

/** @brief GSA_PLUGIN_RETRIEVAL_RESULT_PARAM structure. A list of this structure is used to give
    retrievalresult parameter.*/
typedef struct GSA_PLUGIN_RETRIEVAL_RESULT_PARAM_
{
    GSA_PLUGIN_RETRIEVAL_STATUS retrieval_status;   /*!< @retrieval status. */
    uint32_t                    num_elems;          /*!< @number of elements. */
    GSA_RESULT_SYSTEM_DLIST     output_result_list; /*!< @output dlist. */
}GSA_PLUGIN_RETRIEVAL_RESULT_PARAM;

/*! @} */

/*! @} */

/** @defgroup GSA_Operations GSA Operations*/
/*! @{ */

/** @defgroup GSA_Pluginmgr_Api Pluginmgr APIs*/
/*! @{ */

/*****************************************************************************
 *
 *  Function Name : GSA_PLUGIN_VALIDATE_CRITERIA
 *
 *****************************************************************************/
/**
 * \brief           This function is used to validate the search criteria with the plugin. Plugin will check
 *                  and tell what all sources that it can search using this criteria_bag, which will be used by
 *                  GSA to select plugins.
 *
 * \param[in]       criteria_bag         Criteria_bag Handle to criteria parameter_bag.
 * \param[in/out]       pSources         Input-sources for which the validation has to be done.
 * \param[in]      validation_type         Validation_type Search type for which validation has to be done.
 *                                       Output-supported source bits.
 *
 * @retval          #GSA_PLUGIN_STATUS_OK              On success.
 * \retval          Other#GSA_PLUGIN_STATUS              On failure.
 *
 *****************************************************************************/

typedef GSA_PLUGIN_STATUS (*GSA_PLUGIN_VALIDATE_CRITERIA) (GSA_PARAMETER_BAG criteria_bag,
                                                           GSA_SEARCH_SOURCE *pSources,
                                                           GSA_VALIDATION_TYPE validation_type);


/*****************************************************************************
 *
 *  Function Name : GSA_PLUGIN_VALIDATE_CRITERIA_EX_INTERFACE_FN
 *
 *****************************************************************************/
/**
 * \brief           This function is used to validate the search criteria with the plugin using
 *                  registered plugin handle. Plugin will check and tell what all sources that
 *                  it can search using this criteria_bag, which will be used by GSA to select plugins.
 *
 * \param[in]       reg_plugin_hdl         Handle of registered plugin.
 * \param[in]       criteria_bag         Handle to criteria parameter_bag.
 * \param[in/out]      pSources         Input-sources for which the validation has to be done.
 *                                      Output-supported source bits.
 * \param[in]       validation_type         Search type for which validation has to be done.
 *
 * \retval          #GSA_PLUGIN_STATUS_OK              On success.
 * \retval          Other#GSA_PLUGIN_STATUS              On failure.
 *
 *****************************************************************************/

typedef GSA_PLUGIN_STATUS (*GSA_PLUGIN_VALIDATE_CRITERIA_EX_INTERFACE_FN) (GSA_PLUGIN_HANDLE reg_plugin_hdl,
                                                                           GSA_PARAMETER_BAG criteria_bag,
                                                                           GSA_SEARCH_SOURCE *pSources,
                                                                           GSA_VALIDATION_TYPE validation_type);

/*! @} */
/*! @} */

/** @defgroup GSA_Search Search */
/*! @{ */

/** @defgroup GSA_Search_Plugin_Interface Search Plugin Interface */
/*! @{ */

/*****************************************************************************
 *
 *  Function Name : GSA_PLUGIN_CB_SEARCH_STATUS_NOTIFY_FN
 *
 *****************************************************************************/
/**
 * \brief           Type of GSA Search Status notify call-back function.
 *                  This callback is used to notify GSA the initiated search status and the current search count.
 *
 * \param[in]       search_handle         Handle to Plug-in search session.
 * \param[out]       search_status         Current status of the plug-in search session-complete as defined in 
 *                                        GSA_PLUGIN_SEARCH_STATUS.
 * \param[in/out]      num_results         Number of results available with the plug-in thus far.
 * \param[in]       user_ctxt         The user context given by GSA in the Search-start API.
 *
 * \retval          #GSA_PLUGIN_STATUS_OK              On success.
 * \retval          Other#GSA_PLUGIN_STATUS              On failure.
 *
 *****************************************************************************/

typedef GSA_PLUGIN_STATUS (*GSA_PLUGIN_CB_SEARCH_STATUS_NOTIFY_FN) (GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                                    GSA_PLUGIN_SEARCH_RESPONSE *search_response,
                                                                    uint32_t num_results,
                                                                    GSA_PLUGIN_USER_CTX user_ctxt);


/*****************************************************************************
 *
 *  Function Name : GSA_PLUGIN_CB_STOP_SEARCH_NOTITY_FN
 *
 *****************************************************************************/
/**
 * \brief           Type of GSA Search Stop status notify call back function.
 *                  This call back is used to notity the status of Plug-in search stop operation initiated by GSA.
 *
 * \param[in]       search_handle         Handle to Plug-in search session.
 * \param[out]       search_status         Status of Plug-in search as defined in #GSA_PLUGIN_SEARCH_STATUS.
 * \param[in]       user_ctxt         The user context given by GSA in the Search-start API.
 *
 * \retval          #GSA_PLUGIN_STATUS_OK              On success.
 * \retval          Other#GSA_PLUGIN_STATUS              On failure.
 *
 *****************************************************************************/

typedef GSA_PLUGIN_STATUS (*GSA_PLUGIN_CB_STOP_SEARCH_NOTITY_FN) (GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                                  GSA_PLUGIN_SEARCH_STATUS search_status,
                                                                  GSA_PLUGIN_USER_CTX user_ctx);


/*****************************************************************************
 *
 *  Function Name : GSA_PLUGIN_START_SEARCH_INTERFACE_FN
 *
 *****************************************************************************/
/**
 * \brief           Type of Start Search Plug-in interface function.
 *                  This function is used to initiate search in a registered GSA Plug-in based on set criteria by GSA.
 *
 * \param[in]       criteria_bag         Handle to the Parameter Bag that has the stores the search criteria to the session.
 * \param[in]       search_source         Search sources that needs to be searched.
 * \param[out]       pSearch_handle         Pointer to the search handle which is set by the Plug-in.
 * \param[in]       status_notify_cb         Pointer to the function which called by the Plug-in to notify the status of 
 *                                           search and number of available results asynchronously.
 * \param[in]       user_ctxt         User Context which is returned as-is in the call-back function.
 *
 * \retval          #GSA_PLUGIN_STATUS_OK              On success.
 * \retval          Other#GSA_PLUGIN_STATUS              On failure.
 *
 *****************************************************************************/

typedef GSA_PLUGIN_STATUS (*GSA_PLUGIN_START_SEARCH_INTERFACE_FN) (GSA_PARAMETER_BAG criteria_bag,
                                                                   GSA_SEARCH_SOURCE search_source,
                                                                   GSA_PLUGIN_SEARCH_HANDLE *pSearch_handle,
                                                                   GSA_PLUGIN_CB_SEARCH_STATUS_NOTIFY_FN status_notify_cb,
                                                                   GSA_PLUGIN_USER_CTX user_ctxt);


/*****************************************************************************
 *
 *  Function Name : GSA_PLUGIN_START_SEARCH_EX_INTERFACE_FN
 *
 *****************************************************************************/
/**
 * \brief           Type of Start Search Plug-in interface function.
 *                  This function is used to initiate search in a registered GSA Plug-in based on set criteria by GSA
 *                  using registered plugin handle.
 *
 * \param[in]       reg_plugin_hdl         Handle of registered plugin.
 * \param[in]       criteria_bag         Handle to the Parameter Bag that has the stores the search criteria to the session.
 * \param[in]       search_source         Search sources that needs to be searched.
 * \param[out]       pSearch_handle         Pointer to the search handle which is set by the Plug-in.
 * \param[in]       status_notify_cb         Pointer to the function which called by the Plug-in to notify the status of 
 *                                           search and number of available results asynchronously.
 * \param[in]       user_ctxt         User Context which is returned as-is in the call-back function.
 *
 * \retval          #GSA_PLUGIN_STATUS_OK              On success.
 * \retval          Other#GSA_PLUGIN_STATUS              On failure.
 *
 *****************************************************************************/

typedef GSA_PLUGIN_STATUS (*GSA_PLUGIN_START_SEARCH_EX_INTERFACE_FN) (GSA_PLUGIN_HANDLE reg_plugin_hdl,
                                                                      GSA_PARAMETER_BAG criteria_bag,
                                                                      GSA_SEARCH_SOURCE search_source,
                                                                      GSA_PLUGIN_SEARCH_HANDLE *pSearch_handle,
                                                                      GSA_PLUGIN_CB_SEARCH_STATUS_NOTIFY_FN status_notify_cb,
                                                                      GSA_PLUGIN_USER_CTX user_ctxt);



/*****************************************************************************
 *
 *  Function Name : GSA_PLUGIN_STOP_SEARCH_INTERFACE_FN
 *
 *****************************************************************************/
/**
 * \brief           Type of Stop Search Plug-in interface function.
 *                  This function is used to interrupt a pereviously initiated Plug-in search session by GSA using the
 *                  corresponding handle. The plug-in is expected to terminate the search operation while maintaining the
 *                  search results obtained thus (to support result retrieval) far on successful execution of this API.
 *
 * \param[in]       search_handle         Handle of the search session.
 * \param[in]       stop_notify_cb         Pointer to the function which is called by Plug-in to notify the status/success
 *                                         of stop operation ayschronously.
 * \param[in]       user_ctxt         User Context which is returned as-is in the call-back function.
 *
 * \retval          #GSA_PLUGIN_STATUS_OK              On success.
 * \retval          Other#GSA_PLUGIN_STATUS              On failure.
 *
 *****************************************************************************/


typedef GSA_PLUGIN_STATUS (*GSA_PLUGIN_STOP_SEARCH_INTERFACE_FN) (GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                                  GSA_PLUGIN_CB_STOP_SEARCH_NOTITY_FN stop_notify_cb,
                                                                  GSA_PLUGIN_USER_CTX user_ctx);


/*****************************************************************************
 *
 *  Function Name : GSA_PLUGIN_CLOSE_SEARCH_INTERFACE_FN
 *
 *****************************************************************************/
/**
 * \brief           Type of Plug-in Close search interface function.
 *                  This function is used to close an existing Plug-in search session by GSA using the corresponding 
 *                  search handle.
 *
 * \param[in]       search_handle         Handle to the Plug-in search session.
 *
 * \retval          #GSA_PLUGIN_STATUS_OK              On success.
 * \retval          Other#GSA_PLUGIN_STATUS              On failure.
 *
 *****************************************************************************/

typedef GSA_PLUGIN_STATUS (*GSA_PLUGIN_CLOSE_SEARCH_INTERFACE_FN) (GSA_PLUGIN_SEARCH_HANDLE search_handle);


/*****************************************************************************
 *
 *  Function Name : GSA_PLUGIN_RETRIEVE_SEARCH_RESULTS_INTEFACE_FN
 *
 *****************************************************************************/
/*!
 * \brief           Type of Plug-in Retrieve search results interace function.
 *                  This function is used to retrieve search results of a session from a Plug-in using the corresponding
 *                  handle by GSA. Depending upon the number of results requested,the Plug-in is expected to create a 
 *                  DLIST of the size and store results in this List. The handle to the list is to be stored in the out 
 *                  pointer parameter.
 *
 * \param[in]       search_handle         Handle to the search session.
 * \param[in]       retrieval_index         Result Index (location) from where the search results are requested.
 * \param[in/out]       pNum_elems        Pointer to the number of elements required from the Plug-in. The value 
 *                                        will be modified by Plug-in if fewer results are found than requested.
 * \param[out]       output_result_list         pointer to the the SYSTEM DLIST Handle. The Plug-in is expected to 
 *                                              store its result list handle here.
 *
 * \retval          #GSA_PLUGIN_STATUS_OK              On success.
 * \retval          Other#GSA_PLUGIN_STATUS              On failure.
 *
 *****************************************************************************/

typedef GSA_PLUGIN_STATUS (*GSA_PLUGIN_RETRIEVE_SEARCH_RESULTS_INTEFACE_FN) (GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                                             uint32_t retrieval_index,
                                                                             uint32_t* pNum_elems,
                                                                             GSA_RESULT_SYSTEM_DLIST *output_result_list );


/*****************************************************************************
 *
 *  Function Name : GSA_PLUGIN_CB_RETRIEVAL_NOTITY_FN
 *
 *****************************************************************************/
/**
 * \brief           Type of GSA retrieval notify call back function.
 *                  This call back is used to notity search results of Plug-in retrieval initiated by GSA.
 *
 * \param[in]       search_handle         Handle to Plug-in search session.
 * \param[out]       retrieval_result_param.retrieval_status         Status of Plug-in retrieval as defined in #GSA_PLUGIN_RETRIEVAL_STATUS.
 * \param[out]       retrieval_result_param.num_elems         Number of elements retrieved.
 * \param[out]       retrieval_result_param.output_result_list         Retrieved result elements list.
 * \param[in]       user_ctx        The user context given by GSA in the Plug-in retrieval API.
 *
 * \retval          #GSA_PLUGIN_STATUS_OK              On success.
 * \retval          Other#GSA_PLUGIN_STATUS              On failure.
 *
 *****************************************************************************/

typedef GSA_PLUGIN_STATUS (*GSA_PLUGIN_CB_RETRIEVAL_NOTITY_FN) (GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                                GSA_PLUGIN_RETRIEVAL_RESULT_PARAM retrieval_result_param,
                                                                GSA_PLUGIN_USER_CTX user_ctx);


/*****************************************************************************
 *
 *  Function Name : GSA_PLUGIN_RETRIEVE_SEARCH_RESULTS_ASYNC_INTERFACE_FN
 *
 *****************************************************************************/
/**
 * \brief           Type of Plug-in Retrieve search results interace function (Async).
 *                  This function is used to retrieve search results of a session from a Plug-in using the
 *                  corresponding handle by GSA asynchronously. Depending upon the number of results requested,
 *                  the Plug-in is expected to create a DLIST of the size and store results in this List.
 *                  The handle to the list is to be stored in the out pointer parameter.
 *
 * \param[in]       search_handle         Handle to the search session.
 * \param[in]       retrieval_request_param.retrieval_index         Result Index (location) from where the search results are requested.
 * \param[out]       retrieval_request_param.num_elems         Number of elements required from the Plug-in.
 * \param[in]       retrieval_notify_cb        Pointer to the function which is called by Plug-in to
 *                                             notify status/success of retrieval operation asynchronously.
 * \param[in]       user_ctx         GSA User Context which is returned as-is in the call-back function.
 *
 * \retval          #GSA_PLUGIN_STATUS_OK              On success.
 * \retval          Other#GSA_PLUGIN_STATUS              On failure.
 *
 *****************************************************************************/

typedef GSA_PLUGIN_STATUS (*GSA_PLUGIN_RETRIEVE_SEARCH_RESULTS_ASYNC_INTERFACE_FN)( GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                                                    GSA_PLUGIN_RETRIEVAL_REQUEST_PARAM retrieval_request_param,
                                                                                    GSA_PLUGIN_CB_RETRIEVAL_NOTITY_FN retrieval_notify_cb,
                                                                                    GSA_PLUGIN_USER_CTX user_ctx );


/*****************************************************************************
 *
 *  Function Name : GSA_PLUGIN_EXPAND_SEARCH_RESULTS_INTEFACE_FN
 *
 *****************************************************************************/
/**
 * \brief           Type of Plug-in Expand search results interace function.
 *                  This function is used to retrieve search results of a session from a Plug-in using the corresponding
 *                  handle by GSA. The required memory is to be provided where the results are stored and returned to GSA after 
 *                  the execution of the API.
 *
 * \param[in]       search_handle         Handle to the search session.
 * \param[in]       CollapseID         Collapse ID of the group.
 * \param[in]       source        The source from where the results has to be expanded
 * \param[in/out]       output_result_list         Pointer to the DList which has to hold the expanded results.
 *
 * \retval          #GSA_PLUGIN_STATUS_OK              On success.
 * \retval          Other#GSA_PLUGIN_STATUS              On failure.
 *
 *****************************************************************************/

typedef GSA_PLUGIN_STATUS (*GSA_PLUGIN_EXPAND_SEARCH_RESULTS_INTEFACE_FN) (GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                                           GSA_GROUP_ID CollapseID,
                                                                           GSA_SEARCH_SOURCE source,
                                                                           GSA_RESULT_SYSTEM_DLIST *output_result_list );
/*! @} */

/*! @} */


/** @defgroup GSA_Autocomplete Autocomplete*/
/*! @{ */


/** @defgroup GSA_Autcomplete_Plugin_Interface Autocomplete Plugin Interface*/
/*! @{ */


/*****************************************************************************
 *
 *  Function Name : GSA_PLUGIN_CB_AUTOCOMPLETE_NOTIFY_RESULTS_FN
 *
 *****************************************************************************/
/**
 * \brief           Type of GSA Autocomplete Notify results call-back function.
 *                  This function is used to notify the Autocomplete operation results of the plug-in. The results 
 *                  are stored in the memory provided in the Autocomplete start operation with the number of results 
 *                  modified to reflect the count.
 *
 * \param[in]       autocomplete_handle         Handle to Plug-in autocomplete session.
 * \param[out]       autocomplete_status         Status of autocomplete operation as defined in #GSA_PLUGIN_SEARCH_STATUS.
 * \param[out]       result_list        Handle to SYSTEM DLIST where the results are stored.
 * \param[out]       num_ac_result_elements         Number of valid autocomplete results in the array.
 * \param[out]       next_char_set        Next set of characters to the autocompelte string provided to which valid 
 *                                       results exist.
 * \param[out]       max_available_results        Number of valid characters in the next_char_set string.
 * \param[in]       user_ctx        The user context given by GSA in the Autocomplete-start API.
 *
 * \retval          #GSA_PLUGIN_STATUS_OK              On success.
 * \retval          Other#GSA_PLUGIN_STATUS              On failure.
 *
 *****************************************************************************/

typedef GSA_PLUGIN_STATUS (*GSA_PLUGIN_CB_AUTOCOMPLETE_NOTIFY_RESULTS_FN) (GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle,
                                                                           GSA_PLUGIN_SEARCH_STATUS autocomplete_status,
                                                                           GSA_RESULT_SYSTEM_DLIST result_list,
                                                                           uint32_t num_ac_result_elements,
                                                                           GSA_SYSTEM_STRING next_char_set,
                                                                           uint32_t max_available_results,
                                                                           GSA_PLUGIN_USER_CTX user_ctx);


/*****************************************************************************
 *
 *  Function Name : GSA_PLUGIN_CB_AUTOCOMPLETE_STOP_NOTIFY_FN
 *
 *****************************************************************************/
/**
 * \brief           Type GSA Autocomplete Stop Notify call-back function.
 *                  This function is used to notify the Plug-in autocomplete stop operation to GSA.
 *
 * \param[in]       autocomplete_handle         Handle to Plug-in autocomplete session.
 * \param[out]       autocomplete_status         Status of autocomplete operation as defined in #GSA_PLUGIN_SEARCH_STATUS.
 * \param[in]       user_ctx        The user context given by GSA in the Autocomplete-stop API.
 *
 * \retval          #GSA_PLUGIN_STATUS_OK              On success.
 * \retval          Other#GSA_PLUGIN_STATUS              On failure.
 *
 *****************************************************************************/

typedef GSA_PLUGIN_STATUS (*GSA_PLUGIN_CB_AUTOCOMPLETE_STOP_NOTIFY_FN) (GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle,
                                                                        GSA_PLUGIN_SEARCH_STATUS autocomplete_status,
                                                                        GSA_PLUGIN_USER_CTX user_ctx);


/*****************************************************************************
 *
 *  Function Name : GSA_PLUGIN_CREATE_AUTOCOMPLETE_SESSION_INTERFACE_FN
 *
 *****************************************************************************/
/**
 * \brief           Type of Plug-in Create autocomplete session interface function.
 *                  This function is used to create an autocomplet session with a set of criteria in a Plug-in by
 *                  GSA using registered plugin handle.
 *
 * \param[out]       pAutocomplete_handle         Pointer to an autocomplete handle set by the Plugin on successful
 *                                               execution of the API
 * \param[in]       pAutocomplete_criteria         Parameter Bag handle where the criteria for the session are stored.
 *
 * \retval          #GSA_PLUGIN_STATUS_OK              On success.
 * \retval          Other#GSA_PLUGIN_STATUS              On failure.
 *
 *****************************************************************************/

typedef GSA_PLUGIN_STATUS (*GSA_PLUGIN_CREATE_AUTOCOMPLETE_SESSION_INTERFACE_FN) (GSA_PLUGIN_AUTOCOMPLETE_HANDLE *pAutocomplete_handle,
                                                                                  GSA_PARAMETER_BAG pAutocomplete_criteria );


/*****************************************************************************
 *
 *  Function Name : GSA_PLUGIN_CREATE_AUTOCOMPLETE_SESSION_EX_INTERFACE_FN
 *
 *****************************************************************************/
/**
 * \brief           Type of Plug-in Create autocomplete session interface function.
 *                  This function is used to create an autocomplet session with a set of criteria in a Plug-in by GSA.
 *
 * \param[in]       reg_plugin_hdl         Handle of registered plugin.
 * \param[out]       pAutocomplete_handle         Pointer to an autocomplete handle set by the Plugin on successful
 *                                               execution of the API
 * \param[in]       pAutocomplete_criteria        Parameter Bag handle where the criteria for the session are stored.
 *
 * \retval          #GSA_PLUGIN_STATUS_OK              On success.
 * \retval          Other#GSA_PLUGIN_STATUS              On failure.
 *
 *****************************************************************************/

typedef GSA_PLUGIN_STATUS (*GSA_PLUGIN_CREATE_AUTOCOMPLETE_SESSION_EX_INTERFACE_FN) (GSA_PLUGIN_HANDLE reg_plugin_hdl,
                                                                                     GSA_PLUGIN_AUTOCOMPLETE_HANDLE *pAutocomplete_handle,
                                                                                     GSA_PARAMETER_BAG pAutocomplete_criteria );


/*****************************************************************************
 *
 *  Function Name : GSA_PLUGIN_START_AUTOCOMPLETE_INTERFACE_FN
 *
 *****************************************************************************/
/**
 * \brief           Type of the Plug-in Start autocomplete interface function.
 *                  This function is used to initiate the autocomplete operation on a given string with additional
 *                  criteria set previously while creating the session by GSA. Memory to store results is to given
 *                  along with number of results expected which is returned in the call-back with modified result
 *                  count if fewer results than requested are found.
 *
 * \param[in]       autocomplete_handle         Handle to the autocomplete session.
 * \param[in]       pAutocomplete_str         Pointer to the string which needs to be "autocompleted".
 * \param[in]       num_results_req        Number of results requested from the session.
 * \param[in]       autocomplete_notify_result_cb         Pointer to function which is called by the Plug-in to notify 
 *                                                        the success/failure of the autocomplete operation and availablility
 *                                                        of results.
 * \param[in]       user_ctxt        GSA User Context which is returned as it is in the call-back function.
 *
 * \retval          #GSA_PLUGIN_STATUS_OK              On success.
 * \retval          Other#GSA_PLUGIN_STATUS              On failure.
 *
 *****************************************************************************/

typedef GSA_PLUGIN_STATUS (*GSA_PLUGIN_START_AUTOCOMPLETE_INTERFACE_FN)( GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle,
                                                                         GSA_STRING_DATA *pAutocomplete_str,
                                                                         uint32_t num_results_req,
                                                                         GSA_PLUGIN_CB_AUTOCOMPLETE_NOTIFY_RESULTS_FN autocomplete_notify_result_cb,
                                                                         GSA_PLUGIN_USER_CTX user_ctxt);


/*****************************************************************************
 *
 *  Function Name : GSA_PLUGIN_STOP_AUTOCOMPLETE_INTERFACE_FN
 *
 *****************************************************************************/
/**
 * \brief           Type of Plug-in stop autocomplete interface funtion.
 *                  This function is used by GSA to interrupt an on-going autocomplete operation. The success or 
 *                  failure of the interrupt request is notified asynchronously in the corresponding call-back.
 *
 * \param[in]       autocomplete_handle         Handle of the autocomplete session that needs to be interrupted.
 * \param[in]       ac_stop_notify_cb         Pointer to the function which is called by the Plug-in to notify
 *                                            the sucess/failure of the interrupt request and the status of the 
 *                                            autocomplete session.
 * \param[in]       user_ctx        GSA User Context which is returned as it is in the call-back function.
 *
 * \retval          #GSA_PLUGIN_STATUS_OK              On success.
 * \retval          Other#GSA_PLUGIN_STATUS              On failure.
 *
 *****************************************************************************/

typedef GSA_PLUGIN_STATUS (*GSA_PLUGIN_STOP_AUTOCOMPLETE_INTERFACE_FN)( GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle,
                                                                        GSA_PLUGIN_CB_AUTOCOMPLETE_STOP_NOTIFY_FN ac_stop_notify_cb,
                                                                        GSA_PLUGIN_USER_CTX user_ctx);


/*****************************************************************************
 *
 *  Function Name : GSA_PLUGIN_DESTROY_AUTOCOMPLETE_SESSION_INTERFACE_FN
 *
 *****************************************************************************/
/**
 * \brief           Type of Plug-in destroy autocomplete session interface function.
 *                  This function is used by GSA to destroy a previously created Plug-in autocomplete session using 
 *                  the corresponding handle. GSA would not be able to operate on this session after the successful 
 *                  execution of this API.
 *
 * \param[in]       autocomplete_handle         Handle of the autocomplete session that needs to be destroyed.
 *
 * \retval          #GSA_PLUGIN_STATUS_OK              On success.
 * \retval          Other#GSA_PLUGIN_STATUS              On failure.
 *
 *****************************************************************************/

typedef GSA_PLUGIN_STATUS (*GSA_PLUGIN_DESTROY_AUTOCOMPLETE_SESSION_INTERFACE_FN)( GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle);
/*! @} */
/*! @} */

/** @defgroup GSA_Query Query*/
/*! @{ */

/** @defgroup GSA_Query_Plugin_Interface Query Plugin Interface*/
/*! @{ */


/*****************************************************************************
 *
 *  Function Name : GSA_PLUGIN_START_PARAM_QUERY_NOTITY_FN
 *
 *****************************************************************************/
/**
 * \brief           Type of Plug-in start parameter query  interface function.
 *                  This function has to be called by plug-in to inform the status of parameter query to GSA.
 *
 * \param[in]       query_handle         The plug-in handle of query.
 * \param[out]       query_status         Status of the parameter query operation.
 * \param[in]       pParam_value_map        List of paramters for parameter query.
 * \param[in]       nb_params         Number of parameters.
 * \param[in]       user_ctx         The user context.
 *
 * \retval          #GSA_PLUGIN_STATUS_OK              On success.
 * \retval          Other#GSA_PLUGIN_STATUS              On failure.
 *
 *****************************************************************************/

typedef GSA_PLUGIN_STATUS (*GSA_PLUGIN_START_PARAM_QUERY_NOTITY_FN)( GSA_PLUGIN_PARAM_QUERY_HANDLE query_handle,
                                                                     GSA_PLUGIN_SEARCH_STATUS query_status,
                                                                     GSA_PLUGIN_PARAM_VALUE_MAP *pParam_value_map,
                                                                     uint32_t nb_params,
                                                                     GSA_PLUGIN_USER_CTX user_ctx);


/*****************************************************************************
 *
 *  Function Name : GSA_PLUGIN_START_PARAM_QUERY_INTERFACE_FN
 *
 *****************************************************************************/
/*!
 * \brief           Type of Start Parameter Query Plug-in interface function.
 *                  This function is used to initiate search in a registered GSA Plug-in based on set criteria by GSA.
 *
 * \param[out]       pPlugin_query_handle         Pointer to the splugin query handle which is set by the Plug-in.
 * \param[in]       query_bag         param_bag handle which contains query
 * \param[in]       pParam_list        The list of parameters to query
 * \param[in]       nb_params         Number of parameters in the parameter array.
 * \param[in]       max_results        Next set of characters to the autocompelte string provided to which valid 
 *                                       results exist.
 * \param[in]       start_query_notify_cb        the calback has to be called by plugin to give the query status.
 * \param[in]       user_ctx        GSA User Context which is returned as its is in the call-back function.
 *
 * \retval          #GSA_PLUGIN_STATUS_OK              On success.
 * \retval          Other#GSA_PLUGIN_STATUS              On failure.
 *
 *****************************************************************************/

typedef GSA_PLUGIN_STATUS (*GSA_PLUGIN_START_PARAM_QUERY_INTERFACE_FN)( GSA_PLUGIN_PARAM_QUERY_HANDLE *pPlugin_query_handle,
                                                                        GSA_PARAMETER_BAG query_bag,
                                                                        GSA_PARAM_TYPE *pParam_list,
                                                                        uint32_t nb_params,
                                                                        uint32_t max_results,
                                                                        GSA_PLUGIN_START_PARAM_QUERY_NOTITY_FN start_query_notify_cb,
                                                                        GSA_PLUGIN_USER_CTX user_ctx);


/*****************************************************************************
 *
 *  Function Name : GSA_PLUGIN_RETRIEVE_PARAM_VALUE_INTEFACE_FN
 *
 *****************************************************************************/
/**
 * \brief           The plugin interface function to get the values associated with one paramter.
 *
 * \param[in]       plugin_query_handle         plugin_query_handle  Plug-in query handle
 * \param[in]       param_type         The parameter type for which retrieval is done.
 * \param[in/out]       pNum_values        The number values of to retreave from the plugin. This will be filled by 
 *                                     availbale number by plugin.
 * \param[out]       p_Output_param_values_list         Pointer to the DList to create and fill by plugin.
 * \param[out]       pSort_order        The sort order of values which has to be filled by plugin..
 
 *
 * \retval          #GSA_PLUGIN_STATUS_OK              On success.
 * \retval          Other#GSA_PLUGIN_STATUS              On failure.
 *
 *****************************************************************************/

typedef GSA_PLUGIN_STATUS (*GSA_PLUGIN_RETRIEVE_PARAM_VALUE_INTEFACE_FN)( GSA_PLUGIN_PARAM_QUERY_HANDLE plugin_query_handle,
                                                                          GSA_PARAM_TYPE param_type,
                                                                          uint32_t* pNum_values,
                                                                          GSA_RESULT_SYSTEM_DLIST *p_Output_param_values_list,
                                                                          GSA_SORT_ORDER *pSort_order);


/*****************************************************************************
 *
 *  Function Name : GSA_PLUGIN_CLOSE_PARAM_QUERY_INTERFACE_FN
 *
 *****************************************************************************/
/**
 * \brief           The plugin interface function to close the query session.
 *
 * \param[in]       query_handle         Plug-in query handle
 *
 * \retval          #GSA_PLUGIN_STATUS_OK              On success.
 * \retval          Other#GSA_PLUGIN_STATUS              On failure.
 *
 *****************************************************************************/

typedef GSA_PLUGIN_STATUS (*GSA_PLUGIN_CLOSE_PARAM_QUERY_INTERFACE_FN)( GSA_PLUGIN_PARAM_QUERY_HANDLE query_handle);

/*! @} */
/*! @} */

/** @defgroup GSA_Operations GSA Operations*/
/*! @{ */

/*! @defgroup GSA_Plugin_Capabilities Plugin Capabilities*/
/*! @{ */


/** @brief Structure used to register the plugin capability with GSA. */
typedef struct GSA_PLUGIN_CAPABILITY_
{
    GSA_SEARCH_SOURCE_MASK sources_supported;                             /*!< @brief Sources handled by this plugin. */
    GSA_PLUGIN_SOURCE_ORDERING_CAPABILITY source_ordering_capability;     /*!< @brief plugin's ability to do source ordering. */
    GSA_PLUGIN_SOURCE_FLAGS source_flags;                                 /*!< @brief Plugin flags to indicate the source of metadata */  
    uint32_t reserved2;                                                   /*!< @brief Reserved for future use. */
}GSA_PLUGIN_CAPABILITY;


/** @brief Structure used to register the plugin with GSA. */
typedef struct GSA_PLUGIN_CLASS_
{
    GSA_PLUGIN_CAPABILITY                                  plugin_capability;               /*!< @brief Plug-in Search and Result Field capability. */
    GSA_PLUGIN_VALIDATE_CRITERIA                           xCriteria_validationInterface;   /*!< @brief Pointer to Criteria Validation function. */
    GSA_PLUGIN_START_SEARCH_INTERFACE_FN                   xSearchStartInterface;           /*!< @brief Pointer to the Search-Start function. */
    GSA_PLUGIN_STOP_SEARCH_INTERFACE_FN                    xStopSearchInterface;            /*!< @brief Pointer to the Search-Stop function. */
    GSA_PLUGIN_CLOSE_SEARCH_INTERFACE_FN                   xCloseSearchInterface;           /*!< @brief Pointer to the Search-Close function. */
    GSA_PLUGIN_RETRIEVE_SEARCH_RESULTS_INTEFACE_FN         xRetrieveResultsInterface;       /*!< @brief Pointer to the Retrieve-Search-Results function. */
    GSA_PLUGIN_RETRIEVE_SEARCH_RESULTS_ASYNC_INTERFACE_FN  xRetrieveResultsAsyncInterface;  /*!< @brief Pointer to the Async Retrieve-Search-Results function. The retrieval behavior of a particular plugin
                                                                                                 has to be set in the config file. If nothing is set then the retrieval behaviour is considered to be sync by default */
    GSA_PLUGIN_EXPAND_SEARCH_RESULTS_INTEFACE_FN           xExpandResultsInterface;         /*!< @brief Pointer to the Expand-Search-Results function. */
    GSA_PLUGIN_CREATE_AUTOCOMPLETE_SESSION_INTERFACE_FN    xCreateAutoCompleteSession;      /*!< @brief Pointer to the Create-Autocomplete-Session function. */
    GSA_PLUGIN_START_AUTOCOMPLETE_INTERFACE_FN             xAutoCompleteStartInterface;     /*!< @brief Pointer to the Start-Autocomplete function. */
    GSA_PLUGIN_STOP_AUTOCOMPLETE_INTERFACE_FN              xAutoCompleteStopInterface;      /*!< @brief Pointer to the Stop-Autocomplete function. */
    GSA_PLUGIN_DESTROY_AUTOCOMPLETE_SESSION_INTERFACE_FN   xDestroyAutoCompleteSession;     /*!< @brief Pointer to the Destroy-Autocomplete-Session function. */
    GSA_PLUGIN_START_PARAM_QUERY_INTERFACE_FN              xStartParameterQuery;            /*!< @brief Pointer to the start parameter query function. */
    GSA_PLUGIN_RETRIEVE_PARAM_VALUE_INTEFACE_FN            xRetreiveParamValue;             /*!< @brief Pointer to the retreive param value function. */
    GSA_PLUGIN_CLOSE_PARAM_QUERY_INTERFACE_FN              xCloseParamQuery;                /*!< @brief Pointer to the closeParamQuery function. */
    GSA_PLUGIN_VALIDATE_CRITERIA_EX_INTERFACE_FN           xCriteriaValidationExInterface;  /*!< @brief Pointer to the Criteria Validation Ex function. */
    GSA_PLUGIN_START_SEARCH_EX_INTERFACE_FN                xSearchStartExInterface;         /*!< @brief Pointer to the Search-Start Ex function. */
    GSA_PLUGIN_CREATE_AUTOCOMPLETE_SESSION_EX_INTERFACE_FN xCreateAutoCompleteExSession;    /*!< @brief Pointer to the Create-Autocomplete-Session Ex function. */

}GSA_PLUGIN_CLASS;
/*! @} */


/*! @} */

/** @defgroup GSA_Operations GSA Operations*/
/*! @{ */

/** @defgroup GSA_Pluginmgr_Api Pluginmgr APIs*/
/*! @{ */


/*****************************************************************************
 *
 *  Function Name : GSA_PLUGINMGR_API_Register
 *
 *****************************************************************************/
/**
 * \brief           API called by a GSA Plugin to register itself with the GSA.
 *
 * \param[in]       plugin_reg_class         Pointer to the structure containing plug-in's capabilities and the interfaces.
 * \param[out]      plugin_handle         Pointer to the handle given by GSA to the plugin.
 *
 * \retval          #GSA_API_STATUS_OK              On successful execution.
 * \retval          #GSA_API_STATUS_OUT_OF_MEMORY              If the memory allocation is failed.
 * \retval          #GSA_API_STATUS_FAILED              For any other error.
 *
 *****************************************************************************/

GSA_API_STATUS GSA_PLUGINMGR_API_Register( GSA_PLUGIN_CLASS *pPlugin_reg_class,
                                           GSA_PLUGIN_HANDLE *pPlugin_handle);

/*****************************************************************************
 *
 *  Function Name : GSA_PLUGINMGR_API_Deregister
 *
 *****************************************************************************/
/**
 * \brief           API called by Plug-in to deregister itself from GSA.
 *
 * \param[in]       plugin_handle         plugin_handle Handle assigned to the plug-in by GSA
 *
 * \retval          #GSA_API_STATUS_OK              On successful execution.
 * \retval          #GSA_API_STATUS_INVALID_PARAM              For invalid arguments (plugin handle) to function.
 * \retval          #GSA_API_STATUS_FAILED              For any other error.
 *
 *****************************************************************************/

GSA_API_STATUS GSA_PLUGINMGR_API_Deregister(GSA_PLUGIN_HANDLE plugin_handle);

/*****************************************************************************
 *
 *  Function Name : GSA_PLUGINMGR_API_GetVersionNum
 *
 *****************************************************************************/
/**
 * \brief           This API is used to get the version of the current GSA.
 *
 * \param[out]       pMajor_ver_num         Pointer to major version number.
 * \param[out]       pMinor_ver_num         Pointer to the minor version number
 *
 * \retval          #GSA_PLUGIN_STATUS_OK              On successful execution.
 * \retval          #GSA_PLUGIN_STATUS_INVALID_PARAM              For invalid arguments to function.
 *
 *****************************************************************************/

GSA_PLUGIN_STATUS GSA_PLUGINMGR_API_GetVersionNum( uint32_t *pMajor_ver_num,
                                                   uint32_t *pMinor_ver_num);


/*****************************************************************************
 *
 *  Function Name : GSA_PLUGINMGR_API_GetMemory
 *
 *****************************************************************************/
/**
 * \brief           API called by Plug-in to allocate memory for from GSA pool.
 *
 * \param[in]       mem_type         type of memory required by the plug-in by GSA
 * \param[in]       Num         Num indicates how much memory is required
 *
 * \retval          void              pointer to required data on successful execution
 * \retval                            NULL for any error.
 *
 *****************************************************************************/

void* GSA_PLUGINMGR_API_GetMemory( GSA_MEM_TYPE mem_type,
                                   uint32_t Num);


/*****************************************************************************
 *
 *  Function Name : GSA_PLUGINMGR_API_GetParameterBagHandle
 *
 *****************************************************************************/
/**
 * \brief           Provides parameter bag handle associated with the given plugin session handle.
                    This API gives out the parameter bag handle associated with the given plugin session handle.
 *
 * \param[in]       operation_type         Type of operation associated with the handle.
 * \param[in]       plugin_handle         Plugin handle which plugin gets from GSA during GSA_Pluginmgr_API_Register.
                                          This handle is only used to check whether the plugin is registered or not.
 * \param[in]       plugin_session_handle         Plugin session handle that plugin returns during the StartSearch/Autocomplete/ParamQuery
 * \param[out]      param_bag         Pointer to the handle of the param bag.
 *
 * \retval          #GSA_API_STATUS_OK              on successful execution.
 * \retval          #GSA_API_STATUS_INVALID_PARAM              for invalid arguments (plugin_handle /plugin_session_handle / operation_type) to function.
 * \retval          #GSA_API_STATUS_FAILED              for any other error, for example if one or more plugins have not completed the search operation yet.
 *
 *****************************************************************************/

GSA_API_STATUS GSA_PLUGINMGR_API_GetParameterBagHandle( GSA_PLUGIN_HANDLE plugin_handle,
                                                        GSA_PLUGIN_HANDLE plugin_session_handle,
                                                        GSA_OPERATION_TYPE operation_type,
                                                        GSA_PARAMETER_BAG *param_bag);

/*! @} */

/*! @} */

#endif
