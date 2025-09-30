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
*  Task/Module Name    :
*  File Name           : gsa_api.h
*  Author              : Felix J/Chethan R
*  Originated          :
*
*  Description         : Interface of the GSA Engine
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef _INCLUDE_GSA_API_H_DEFINED_
#define _INCLUDE_GSA_API_H_DEFINED_

#include "stdint.h"
#include "gsa.h"

/*! \file gsa_api.h
 *  \brief API for Global Search Engine (GSA).
 *
 *  The GSA interface file.
 *
 */
/*#define _GSA_ENABLE_TIME_TRACES_ */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/** @defgroup GSA_GENERAL_DEFINITIONS GSA General Definitions*/
/*! @{ */

#define GSA_ENGINE_INTERFACE_ID     (0x01)  /*!< @brief The Interface ID with Engine */
#define GSA_INVALID_HANDLE          (0U)    /*!< @brief Valud of Invalid Handle value for all the handles defined by GSA. */
#define GSA_MAX_SKIP_COUNT_VALUE    (32)    /*!< Maximum skip count value is restricted to 32 as of now */
#define GSA_MIN_SKIP_COUNT_VALUE    (-32)   /*!< Maximum skip count value is restricted to 32 as of now */

/*****************************************************************************\
  \Type Defines
\*****************************************************************************/

/** @brief Handle to any operation- Search or Autocomplete- performed on GSA */
#ifdef ENABLE_LP64_SUPPORT
typedef void* GSA_OPERATION_HANDLE;
#else
typedef uint32_t GSA_OPERATION_HANDLE;
#endif
/*! @} */


/*****************************************************************************\
  \Enumerations
\*****************************************************************************/

/** @defgroup GSA_Search Search */
/*! @{ */

/** @defgroup GSA_Search_Operation Search Operation*/
/** @{ */

/** @brief Enumeration listing the various Search states */
typedef enum GSA_SEARCH_STATUS_
{
    GSA_SEARCH_STATUS_UNDEF,                     /*!< @brief Undefined Search status */
    GSA_SEARCH_STATUS_INITIATED,                 /*!< @brief Search Initiated */
    GSA_SEARCH_STATUS_IN_PROGRESS,               /*!< @brief Search In Progress. */
    GSA_SEARCH_STATUS_COMPLETE,                  /*!< @brief Search Completed. */
    GSA_SEARCH_STATUS_INTERRUPTED,               /*!< @brief Search Interuppted. */
    GSA_SEARCH_STATUS_TIMEOUT_STOPPED,           /*!< @brief Search Timed out and the sesion is stopped*/
    GSA_SEARCH_STATUS_TIMEOUT_STOP_FAILED,       /*!< @brief Search Timed out but failed to stop the session*/
    GSA_SEARCH_STATUS_FAILED,                    /*!< @brief Search Failed. */
    GSA_SEARCH_STATUS_UNKNOWN,                   /*!< @brief Search Status unknown , Client can retreive more results compared to value got from GSA_API_SearchGetResultCount()*/
    GSA_SEARCH_STATUS_TIMEOUT_RESULTS_AVAILABLE, /*!< @brief  Search Timed out but some results are available from some other plugins.*/
    GSA_SEARCH_STATUS_LAST_VALUE                 /*!< @brief Last Value of Search Status. */
}GSA_SEARCH_STATUS;


/** @brief Enumeratiosn listing the Search Result Retrieval Directions */
typedef enum GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_
{
    GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_UNDEF,      /*!< @brief Undefined Result retrieval direction. */
    GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,       /*!< @brief Next Set of results to be
                                                         retrieved from the last-retrieved result. */
    GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_PREV,       /*!< @brief Previous Set of results to be
                                                         retrieved from the last-retrieved result. */
    GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_LAST_VALUE  /*!< @brief Result retrieval direction last value. */
}GSA_SEARCH_RESULT_RETRIEVE_DIRECTION;


/** @brief Enumeration listing the Status of Search Results Retrieval. */
typedef enum GSA_SEARCH_RESULT_RETRIEVAL_STATUS_
{
    GSA_SEARCH_RESULT_RETRIEVAL_STATUS_UNDEF,         /*!< @brief Undefined Retrieval Status. */
    GSA_SEARCH_RESULT_RETRIEVAL_FAILED,               /*!< @brief Result Retrieval Failed. */
    GSA_SEARCH_RESULT_RETRIEVAL_INSUFFICIENT_RESULTS, /*!< @brief Aggregation for asked number of results can't be done because of insufficient results in one
                                                           or more plugins. Could try with smaller number or could call retrieve later. This status would be
                                                           returned only when search is still running. */
    GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,              /*!< @brief Result Retrieval Success. */
    GSA_SEARCH_RESULT_RETRIEVAL_INCOMPLETE,           /*!< @brief Some plugins failed to retrieve the results so incomplete*/
    GSA_SEARCH_RESULT_RETRIEVAL_STATUS_LAST_VALUE     /*!< @brief Last value of Retrieval status. */
}GSA_SEARCH_RESULT_RETRIEVAL_STATUS;


/** @brief Enumeration listing the Status of Search Results Expansion. */
typedef enum GSA_SEARCH_RESULT_EXPAND_STATUS_
{
    GSA_SEARCH_RESULT_EXPAND_STATUS_UNDEF,         /*!< @brief Undefined Expantion Status. */
    GSA_SEARCH_RESULT_EXPAND_FAILED,               /*!< @brief Result expanstion Failed. */
    GSA_SEARCH_RESULT_EXPAND_SUCCESS,              /*!< @brief Result expanstion Success. */
    GSA_SEARCH_RESULT_EXPAND_STATUS_LAST_VALUE     /*!< @brief Last value of expanstion status. */
}GSA_SEARCH_RESULT_EXPAND_STATUS;

/** @brief Enumeration listing the Status of Search Results List Reset Index. */
typedef enum GSA_RESET_INDEX_STATUS_
{
    GSA_RESET_INDEX_STATUS_UNDEF,               /*!< @brief Undefined Reset Index status. */
    GSA_RESET_INDEX_FAILED,                     /*!< @brief Reset Index Operation status failed. */
    GSA_RESET_INDEX_SUCCESSFUL,                 /*!< @brief Reset Index Operation status successful. */
    GSA_RESET_INDEX_SUCCESSFUL_TO_LAST,         /*!< @brief Reset Index Operation status successful.to last */
    GSA_RESET_INDEX_STATUS_LAST_VALUE           /*!< @brief Last Value of reset index status. */
}GSA_RESET_INDEX_STATUS;


/** @brief Enumeration listing the status Search stop operation. */
typedef enum GSA_SEARCH_STOP_STATUS_
{
    GSA_SEARCH_STOP_STATUS_UNDEF,        /*!< @brief Undefined Search Stop status. */
    GSA_SEARCH_STOP_FAILED,              /*!< @brief Search Stop Failed. */
    GSA_SEARCH_STOP_SUCCESS,             /*!< @brief Search Stop Success. */
    GSA_SEARCH_STOP_STATUS_LAST_VALUE    /*!< @brief Last value of Search Stop status. */
}GSA_SEARCH_STOP_STATUS;


/** @brief Enumeration listing the status of Search Close operation */
typedef enum GSA_SEARCH_CLOSE_STATUS_
{
    GSA_SEARCH_CLOSE_STATUS_UNDEF,        /*!< @brief Undefined Search Close Status. */
    GSA_SEARCH_CLOSE_FAILED,              /*!< @brief Search Close Operation Failed */
    GSA_SEARCH_CLOSE_SUCCESS,             /*!< @brief Search Close Operation Success */
    GSA_SEARCH_CLOSE_STATUS_LAST_VALUE    /*!< @brief Last value of Search Close Status. */
}GSA_SEARCH_CLOSE_STATUS;
/*! @} */
/*! @} */


/** @defgroup GSA_Autocomplete Autocomplete*/
/*! @{ */

/** @defgroup GSA_Autocomplete_Operation Autocomplete Operation*/
/*! @{ */

/** @brief Enumeration listing the status of Auto-complete Create Session operation. */
typedef enum GSA_AUTOCOMPLETE_CREATE_STATUS_
{
    GSA_AUTOCOMPLETE_CREATE_STATUS_UNDEF,         /*!< @brief Undefined Autocomplete Create Status. */
    GSA_AUTOCOMPLETE_CREATE_FAILED,               /*!< @brief Auto-complete Create Session Failed. */
    GSA_AUTOCOMPLETE_CREATE_SUCCCESS,             /*!< @brief Auto-compelte Create Session Success. */
    GSA_AUTOCOMPLETE_CREATE_STATUS_LAST_VALUE     /*!< @brief Last Value of Autocomplete Create Status. */
}GSA_AUTOCOMPLETE_CREATE_STATUS;


/** @brief Enumeration listing the status of Auto-complete Start operation. */
typedef enum GSA_AUTOCOMPLETE_START_STATUS_
{
    GSA_AUTOCOMPLETE_START_STATUS_UNDEF,          /*!< @brief Undefined Autocomplete Start Status. */
    GSA_AUTOCOMPLETE_START_FAILED,                /*!< @brief Auto-complete Start Failed. */
    GSA_AUTOCOMPLETE_START_SUCCCESS,              /*!< @brief Auto-compelte Start Success. */
    GSA_AUTOCOMPLETE_TIME_OUT,					  /*!<@brief Auto-complete Time out*/
    GSA_AUTOCOMPLETE_START_STATUS_LAST_VALUE      /*!< @brief Last Value of Autocompelte Start status. */
}GSA_AUTOCOMPLETE_START_STATUS;


/** @brief Enumeration listing the status of Auto-complete stop operation. */
typedef enum GSA_AUTOCOMPLETE_STOP_STATUS_
{
    GSA_AUTOCOMPLETE_STOP_STATUS_UNDEF,         /*!< @brief Undefined Autocomplete Stop Status. */
    GSA_AUTOCOMPLETE_STOP_FAILED,               /*!< @brief Auto-complete Stop Failed */
    GSA_AUTOCOMPLETE_STOP_SUCCESS,              /*!< @brief Auto-compelte Stop Success */
    GSA_AUTOCOMPLETE_STOP_STATUS_LAST_VALUE     /*!< @brief Last value of Autocompelte Stop status. */
}GSA_AUTOCOMPLETE_STOP_STATUS;


/** @brief Enumeration listing the status of Auto-complete Destroy-Session operation. */
typedef enum GSA_AUTOCOMPLETE_DESTROY_STATUS_
{
    GSA_AUTOCOMPLETE_DESTROY_STATUS_UNDEF,         /*!< @brief Undefined Autocomplete Destroy Status. */
	GSA_AUTOCOMPLETE_DESTROY_FAILED,               /*!< @brief Autocomplete Destroy Failed. */
	GSA_AUTOCOMPLETE_DESTROY_SUCCESS,              /*!< @brief Autocomplete Destroy Successful. */
	GSA_AUTOCOMPLETE_DESTROY_LAST_VALUE            /*!< @brief Last value of Autocomplete Destroy status. */
}GSA_AUTOCOMPLETE_DESTROY_STATUS;
/*! @} */

/*! @} */


/** @defgroup GSA_Query Query*/
/*! @{ */

/** @defgroup GSA_Query_Operation Query Operation */
/*! @{ */

/** @brief Enumeration listing the status of StartQueryParameter operation. */
typedef enum GSA_START_PARAM_QUERY_STATUS_
{
    GSA_START_PARAM_QUERY_STATUS_UNDEF,                /*!< @brief Undefined StartQueryParam Status. */
    GSA_START_PARAM_QUERY_STATUS_INITIATED,            /*!< @brief Parameter query intialted in plugins */
	GSA_START_PARAM_QUERY_STATUS_SUCCESS,              /*!< @brief StartQueryParam Successful. */
	GSA_START_PARAM_QUERY_STATUS_FAILED,               /*!< @brief StartQueryParam Failed. */
	GSA_START_PARAM_QUERY_STATUS_LAST_VALUE            /*!< @brief Last value of StartQueryParam status. */
}GSA_START_PARAM_QUERY_STATUS;

/** @brief Enumeration listing the status of RetreiveParameterValue operation. */
typedef enum GSA_RETRIEVE_PARAM_VALUE_STATUS_
{
    GSA_RETRIEVE_PARAM_VALUE_STATUS_UNDEF,         /*!< @brief Undefined GSA_API_RetrieveParameterValue Status. */
	GSA_RETRIEVE_PARAM_VALUE_STATUS_FAILED,        /*!< @brief GSA_API_RetrieveParameterValue Failed. */
	GSA_RETRIEVE_PARAM_VALUE_STATUS_SUCCESS,       /*!< @brief GSA_API_RetrieveParameterValue Successful. */
	GSA_RETRIEVE_PARAM_VALUE_STATUS_LAST_VALUE     /*!< @brief Last value of GSA_API_RetrieveParameterValue status. */
}GSA_RETRIEVE_PARAM_STATUS;

/** @brief Enumeration listing the status of GSA_API_ParameterQueryClose operation. */
typedef enum GSA_PARAM_QUERY_CLOSE_STATUS_STATUS_
{
    GSA_PARAM_QUERY_CLOSE_STATUS_UNDEF,                /*!< @brief Undefined GSA_API_ParameterQueryClose Status. */
	GSA_PARAM_QUERY_CLOSE_STATUS_FAILED,               /*!< @brief GSA_API_ParameterQueryClose Failed. */
	GSA_PARAM_QUERY_CLOSE_STATUS_SUCCESS,              /*!< @brief GSA_API_ParameterQueryClose Successful. */
	GSA_PARAM_QUERY_CLOSE_STATUS_LAST_VALUE            /*!< @brief Last value of GSA_API_ParameterQueryClose status. */
}GSA_PARAM_QUERY_CLOSE_STATUS;
/*! @} */

/*! @} */


/** @defgroup GSA_Search Search */
/*! @{ */

/** @defgroup GSA_Search_Configuration Search Configuration*/
/*! @{ */

/** @brief GSA_RETRIEVAL_CONFIG structure. */
typedef struct GSA_RETRIEVAL_CONFIG_
{
    uint32_t                             num_elements;       /*!< @brief Number of elements requested for retrieval */
    GSA_SEARCH_RESULT_RETRIEVE_DIRECTION retrieve_direction; /*!< @brief Retrieval direction */
    int32_t                              skip_count;         /*!< @brief skip count. +ve - skip, -ve - inclusive */
} GSA_RETRIEVAL_CONFIG;
/*! @} */

/** @brief GSA_SEARCH_RESPONSE structure. */
typedef struct GSA_SEARCH_RESPONSE_
{
    GSA_SEARCH_STATUS search_status;    /* < @brief search status */
    GSA_ERROR_SOURCE search_error_source;    /* < @brief search error source */
    GSA_ERROR_ID search_error_id;    /* < @brief search error id */
    SYSTEMSTRING_Handle search_error_description;    /* < @brief search error descriptions */
} GSA_SEARCH_RESPONSE;
/*! @} */


/** @defgroup GSA_Search_Client_CB Search Client CallBack */
/*! @{ */

/*****************************************************************************
 *
 *  Function Name : GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN
 *
 *****************************************************************************/
/**
 * \brief           Type of Client Search Status Notify Call-back function (ASYNC).
 *                  This callback function is called by GSA to notify search status
 *                  (completed/failed/In Progress etc.) once the search is initiated by
 *                  the client. It could be called multiple times for a search session
 *                  if partial notifications are requested.
 *
 * \param[in]       op_handle         The search handle corresponding to the search session.
 * \param[out]       search_status         The status of search - Completed, Failure, In Progress etc.
 * \param[in]       param_bag        The handle to the parameter bag returned to the client for
 *                                   providing more information. The client could use the Get-Parameter-Bag API
 *                                   to access this information.
 * \param[in]       user_ctx         The user context given by the client in the Search-Start API.
 *
 * \retval         #GSA_STATUS_OK               On success.
 * \retval         #GSA_STATUS_NOT_OK               On failure.
 *
 *****************************************************************************/

typedef GSA_API_STATUS (*GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)( GSA_OPERATION_HANDLE op_handle,
                                                                GSA_SEARCH_RESPONSE search_response,
                                                                GSA_PARAMETER_BAG param_bag,
                                                                GSA_USER_COOKIE user_ctx);


/*****************************************************************************
 *
 *  Function Name : GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN
 *
 *****************************************************************************/
/**
 * \brief           Type of Client Search-Retrieve-Results Call-back function (ASYNC).
 *                  This function is used to return search the results requested by the client
 *                  using the Search-Retrieve-Results API.
 *
 * \param[in]       search_handle         The Handle to the search session created.
 * \param[out]       result_list        Handle to the result elements SYETMUTIL_DLIST.
 * \param[out]       status        Status of retrieval - Success or Failed.
 * \param[out]       start_index        GSA Result Index of the first result element in the array.
 * \param[out]       nb_elem        Number of Result elements returned.
 * \param[in]       param_bag        The handle to the parameter bag returned to the client for
 *                                   providing more information. The client could use the Get-Parameter-Bag API
 *                                   to access this information.
 * \param[in]       user_ctx         The user context given by the client in the Retrieve-results API.
 *
 * \retval          #GSA_API_STATUS_OK              On suucess.
 * \retval          #GSA_API_STATUS_NOT_OK              On failure
 *
 *****************************************************************************/

typedef GSA_API_STATUS (*GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)( GSA_OPERATION_HANDLE search_handle,
                                                                   GSA_RESULT_SYSTEM_DLIST result_list,
                                                                   GSA_SEARCH_RESULT_RETRIEVAL_STATUS status,
                                                                   uint32_t start_index,
                                                                   uint32_t nb_elem,
                                                                   GSA_PARAMETER_BAG param_bag,
                                                                   GSA_USER_COOKIE user_ctx);


/*****************************************************************************
 *
 *  Function Name : GSA_SEARCH_EXPAND_RESULTS_CALLBACK_FN
 *
 *****************************************************************************/
/**
 * \brief           Type of Client Search-Expand-Results Call-back function (ASYNC).
 *                  This function is used to return search the results requested by the client
 *                  using the Search-Retrieve-Results API.
 *
 * \param[in]       search_handle         The Handle to the search session created.
 * \param[out]       expanded_list        Handle to the result elements SYETMUTIL_DLIST.
 * \param[out]       status        Status of expansion - Success or Failed.
 * \param[out]       nb_elem        Number of Result elements expanded.
 * \param[in]       user_ctx         The user context given by the client in the expand-results API.
 *
 * \retval          #GSA_API_STATUS_OK              On success
 * \retval          #GSA_API_STATUS_NOT_OK              On failure
 *
 *****************************************************************************/

typedef GSA_API_STATUS (*GSA_SEARCH_EXPAND_RESULTS_CALLBACK_FN)( GSA_OPERATION_HANDLE search_handle,
                                                                 GSA_RESULT_SYSTEM_DLIST expanded_list,
                                                                 GSA_SEARCH_RESULT_EXPAND_STATUS status,
                                                                 uint32_t nb_elem,
                                                                 GSA_USER_COOKIE user_ctx);


/*****************************************************************************
 *
 *  Function Name : GSA_SEARCH_RESET_RESULT_INDEX_CALLBACK_FN
 *
 *****************************************************************************/
/**
 * \brief           Type of Client Search-Reset-Result-Index call-back function.
 *                  This is a callback used to notify the client that the reset index operation
 *                  on a given search session is completed with corresponding status.
 *
 * \param[in]       search_handle         The Handle to the search session created.
 * \param[out]       status        Status of the reset operation - Success or Failed.
 * \param[in]       user_ctx         The user context given by the client in the Reset-Result-Index API.
 *
 * \retval          #GSA_API_STATUS_OK              On successful execution
 * \retval          #GSA_API_STATUS_NOT_OK              On failure
 *
 *****************************************************************************/

typedef GSA_API_STATUS (*GSA_SEARCH_RESET_RESULT_INDEX_CALLBACK_FN)( GSA_OPERATION_HANDLE search_handle,
                                                                     GSA_RESET_INDEX_STATUS status,
                                                                     GSA_USER_COOKIE user_ctx);


/*****************************************************************************
 *
 *  Function Name : GSA_SEARCH_STOP_CALLBACK_FN
 *
 *****************************************************************************/
/**
 * \brief           Type of the Client Search-Stop Callback function.
 *                  This is a call back used to notify the completion of Search-Stop call
 *                  with the corresponding status.
 *
 * \param[in]       search_handle         The Handle to the search session created.
 * \param[out]       status        The status of the stop operation - Success or Failure.
 * \param[in]       user_ctx         The user context given by the client in the Search-Stop API.
 *
 * \retval          #GSA_API_STATUS_OK             On success
 * \retval          #GSA_API_STATUS_NOT_OK             On failure
 *
 *****************************************************************************/

typedef GSA_API_STATUS (*GSA_SEARCH_STOP_CALLBACK_FN)( GSA_OPERATION_HANDLE search_handle,
                                                       GSA_SEARCH_STOP_STATUS status,
                                                       GSA_USER_COOKIE user_ctx);


/*****************************************************************************
 *
 *  Function Name : GSA_SEARCH_CLOSE_CALLBACK_FN
 *
 *****************************************************************************/
/**
 * \brief           Type of the Client Search-Close Callback function.
 *                  This is a call back is used to notify the client the completion of
 *                  search close request with corresponding status.
 *
 * \param[in]       search_handle         The Handle to the search session created.
 * \param[out]       status         The status of the Close operation - Success or Failure.
 * \param[in]       user_ctx         The user context given by the client in the Search-Close API.
 *
 * \retval          #GSA_API_STATUS_OK              On success
 * \retval          #GSA_API_STATUS_NOT_OK              On failure
 *
 *****************************************************************************/

typedef GSA_API_STATUS (*GSA_SEARCH_CLOSE_CALLBACK_FN)( GSA_OPERATION_HANDLE search_handle,
                                                        GSA_SEARCH_CLOSE_STATUS status,
                                                        GSA_USER_COOKIE user_ctx);
/*! @} */
/*! @} */


/** @defgroup GSA_Autocomplete Autocomplete*/
/*! @{ */

/** @defgroup GSA_Autocomplete_Client_CB Autocomplete Client CallBack */
/*! @{ */

/*****************************************************************************
 *
 *  Function Name : GSA_AUTOCOMPLETE_CREATE_SESSION_CALLBACK_FN
 *
 *****************************************************************************/
/**
 * \brief           Type of the Client Autocompelte-Create-Session Call-back function.
 *                  This call-back notifies the completion of Autocomplete Session creation
 *                  with corresponding status.
 *
 * \param[in]       autocomplete_handle         The Handle to the Autocomplete session created.
 * \param[out]       user_ctx         The user context given by the client in the Create-Session API.
 * \param[in]       status         The Status of Autocomplete Create Session - Success or Failure..
 *
 * \retval          #GSA_API_STATUS_OK              On success
 * \retval          #GSA_API_STATUS_NOT_OK              On failure
 *
 *****************************************************************************/

typedef GSA_API_STATUS (*GSA_AUTOCOMPLETE_CREATE_SESSION_CALLBACK_FN)( GSA_OPERATION_HANDLE autocomplete_handle,
                                                                       GSA_AUTOCOMPLETE_CREATE_STATUS status,
                                                                       GSA_USER_COOKIE user_ctx);



/*****************************************************************************
 *
 *  Function Name : GSA_AUTOCOMPLETE_START_CALLBACK_FN
 *
 *****************************************************************************/
/**
 * \brief           Type of the Client Autocompelte-Start Call-back function.
 *                  This call-back function notifies the completion of Autocompelte operation
 *                  on the given string with status and result elements.
 *
 * \param[in]       autocomplete_handle         The handle to the autocomplete session previously created.
 * \param[out]       result_list         Handle to the result systemutil_dlist.
 * \param[out]       num_result_elems         Number of elements valid in the array.
 * \param[out]       next_char_set         String of next possible characters. This will be returned only if set
 *                                        configured.
 * \param[out]       max_available_results         Total number of results available.
 * \param[out]       status         The status of Autocomplete - Success or Failure..
 * \param[in]       user_ctx         The user context given by the client in the Autocomplete-Start API.
 *
 * \retval          #GSA_API_STATUS_OK              On success
 * \retval          #GSA_API_STATUS_NOT_OK              On failure
 *
 *****************************************************************************/

typedef GSA_API_STATUS (*GSA_AUTOCOMPLETE_START_CALLBACK_FN)( GSA_OPERATION_HANDLE autocomplete_handle,
                                                              GSA_RESULT_SYSTEM_DLIST result_list,
                                                              uint32_t num_result_elems,
                                                              GSA_SYSTEM_STRING next_char_set,
                                                              uint32_t max_available_results,
                                                              GSA_AUTOCOMPLETE_START_STATUS status,
                                                              GSA_USER_COOKIE user_ctx);


/*****************************************************************************
 *
 *  Function Name : GSA_AUTOCOMPLETE_STOP_CALLBACK_FN
 *
 *****************************************************************************/
/**
 * \brief           Type of Client Autocomplete-Stop Callback Function.
 *                  This callback notifies the completion of autocomplete-stop operation with
 *                  the corresponding status.
 *
 * \param[in]       autocomplete_handle         The handle to the autocomplete session previously created.
 * \param[out]       status         The status of the stop operation - Success or Failure.
 * \param[in]       user_ctx         The user context given by the client in the Autocomplete-Stop API.
 *
 * \retval          #GSA_API_STATUS_OK              On success
 * \retval          #GSA_API_STATUS_NOT_OK              On failure
 *
 *****************************************************************************/

typedef GSA_API_STATUS (*GSA_AUTOCOMPLETE_STOP_CALLBACK_FN)( GSA_OPERATION_HANDLE autocomplete_handle,
                                                             GSA_AUTOCOMPLETE_STOP_STATUS status,
                                                             GSA_USER_COOKIE user_ctx );



/*****************************************************************************
 *
 *  Function Name : GSA_AUTOCOMPLETE_DESTROY_SESSION_CALLBACK_FN
 *
 *****************************************************************************/
/**
 * \brief           Type of the Client Autocompelte-Destroy-Session call-back function.
 *                  This function notifies the client of the completion of Autocomplete-
 *                  Destroy-Session operation with the corresponding status.
 *
 * \param[in]       autocomplete_handle         The handle to the autocomplete session previously created.
 * \param[out]       status         The status of the close operation.
 * \param[in]       user_ctx         The user context given by the client in the Search-Close API.
 *
 * \retval          #GSA_API_STATUS_OK              On success
 * \retval          #GSA_API_STATUS_NOT_OK              On failure
 *
 *****************************************************************************/

typedef GSA_API_STATUS (*GSA_AUTOCOMPLETE_DESTROY_SESSION_CALLBACK_FN)( GSA_OPERATION_HANDLE autocomplete_handle,
                                                                        GSA_AUTOCOMPLETE_DESTROY_STATUS status,
                                                                        GSA_USER_COOKIE user_ctx);
/*! @} */
/*! @} */

/** @defgroup GSA_Query Query*/
/*! @{ */

/** @defgroup GSA_Query_Client_CB Query Client CallBack */
/*! @{ */

/*****************************************************************************
 *
 *  Function Name : GSA_START_PARAM_QUERY_NOTIFY_STATUS_CALLBACK_FN
 *
 *****************************************************************************/
/**
 * \brief           Type of the Client query parameter notify callback.
 *                  This function notifies the client of the completion of parameter query search.
 *
 * \param[in]       query_handle         The handle of query sssion.
 * \param[out]       status         The status of the query operation.
 * \param[in]       user_ctx         The user context given by the client in the query API.
 *
 * \retval          #GSA_API_STATUS_OK              On success
 * \retval          #GSA_API_STATUS_NOT_OK              On failure
 *
 *****************************************************************************/

typedef GSA_API_STATUS (*GSA_START_PARAM_QUERY_NOTIFY_STATUS_CALLBACK_FN)( GSA_OPERATION_HANDLE query_handle,
                                                                           GSA_START_PARAM_QUERY_STATUS status,
                                                                           GSA_USER_COOKIE user_ctx);


/*****************************************************************************
 *
 *  Function Name : GSA_PARAM_QUERY_RETRIEVE_VALUES_CALLBACK_FN
 *
 *****************************************************************************/
/**
 * \brief           Type of Client RetrieveParameterValues (ASYNC).
 *                  This function is used to return the value of parameter requested by the client
 *                  using the GSA_API_RetreiveParameterValues API.
 *
 * \param[in]       query_handle         The handle of query sssion.
 * \param[out]       value_list         The Dlist which contains the parameter values.
 * \param[out]       status         The status of the query operation.
 * \param[out]       nb_elem         The number of values.
 * \param[in]       user_ctx         The user context given by the client in the query API.
 *
 * \retval          #GSA_API_STATUS_OK              On success
 * \retval          #GSA_API_STATUS_NOT_OK              On failure
 *
 *****************************************************************************/

typedef GSA_API_STATUS (*GSA_PARAM_QUERY_RETRIEVE_VALUES_CALLBACK_FN)( GSA_OPERATION_HANDLE query_handle,
                                                                       GSA_RESULT_SYSTEM_DLIST value_list,
                                                                       GSA_RETRIEVE_PARAM_STATUS status,
                                                                       uint32_t nb_elem,
                                                                       GSA_USER_COOKIE user_ctx);

/*****************************************************************************
 *
 *  Function Name : GSA_PARAM_QUERY_CLOSE_QUERY_CALLBACK_FN
 *
 *****************************************************************************/
/**
 * \brief           This function is used to return the closed search status to the client.
 *
 * \param[in]       query_handle         Pointer to the query handle which is set by GSA.
 * \param[out]       status         Status returned on closing the query.
 * \param[in]       user_ctx         Client User Context returned in the call-back function.
 *
 * \retval          #GSA_API_STATUS_OK             On success
 * \retval          #GSA_API_STATUS_NOT_OK             On failure
 *
 *****************************************************************************/

typedef GSA_API_STATUS (*GSA_PARAM_QUERY_CLOSE_QUERY_CALLBACK_FN)( GSA_OPERATION_HANDLE query_handle,
                                                                   GSA_PARAM_QUERY_CLOSE_STATUS status,
                                                                   GSA_USER_COOKIE user_ctx);
/*! @} */
/*! @} */


/** @defgroup GSA_Management_Apis GSA Management API's*/
/*! @{ */

/*****************************************************************************
 *
 *  Function Name : GSA_API_Init
 *
 *****************************************************************************/
/**
 * \brief           Initiates the GSA.
 *                  This function initilizes the Global Search Aggregator including the task
 *                  and data strucutures. Only after the successful execution of this function,
 *                  GSA operations will be successful.
 *
 *
 * \retval          #GSA_API_STATUS_OK              On success
 * \retval          #GSA_API_STATUS_OUT_OF_MEMORY              If the memory allocation is failed
 * \retval          #GSA_API_STATUS_OUT_OF_RESOURCE              If any of the resource is not available
 * \retval          #GSA_API_STATUS_FAILED              On failure
 *
 *****************************************************************************/

GSA_API_STATUS GSA_API_Init (void);


/*****************************************************************************
 *
 *  Function Name : GSA_API_Term
 *
 *****************************************************************************/
/**
 * \brief           Terminate the GSA.
 *
 *
 * \retval          #GSA_API_STATUS_OK              On success
 * \retval          #GSA_API_STATUS_FAILED              On failure
 *
 *****************************************************************************/

GSA_API_STATUS GSA_API_Term (void);

/*! @} */


/** @defgroup GSA_Autocomplete Autocomplete*/
/*! @{ */

/** @defgroup GSA_Autocomplete_Client_Apis Autocomplete Client API */
/*! @{ */

/*****************************************************************************
 *
 *  Function Name : GSA_API_AutocompleteCreateSession
 *
 *****************************************************************************/
/**
 * \brief           Creates an Autocomplete session and returns a handle to it.
 *                  This API creates a new Auto complete session using the parameters set in
 *                  the parameter bag. A handle to the created session is returned to the client.
 *
 * \param[in]       param_bag         Parameter Bag which contains the autocomplete parameters.
 * \param[in]       pAutocomplete_handle         Pointer to the autocomplete handle which is set by GSA.
 * \param[out]       create_session_cb         Pointer to the Call-back function which is called
 *                                             asynchronously to notify the status of Create-Session request.
 * \param[in]       user_ctx         Client User Context which is returned as is in the call-back function.
 *
 * \retval          #GSA_API_STATUS_OK              On success
 * \retval          #GSA_API_STATUS_OUT_OF_MEMORY              If the memory allocation is failed
 * \retval          #GSA_API_STATUS_OUT_OF_RESOURCE              If any of the resource is not available
 * \retval          #GSA_API_STATUS_INVALID_PARAM              If the input parameters (Param Bag) are invalid
 * \retval          #GSA_API_STATUS_FAILED              On failure
 *
 *****************************************************************************/

GSA_API_STATUS GSA_API_AutocompleteCreateSession( GSA_PARAMETER_BAG param_bag,
                                                  GSA_OPERATION_HANDLE *pAutocomplete_handle,
                                                  GSA_AUTOCOMPLETE_CREATE_SESSION_CALLBACK_FN create_session_cb,
                                                  GSA_USER_COOKIE user_ctx);


/*****************************************************************************
 *
 *  Function Name : GSA_API_AutocompleteStart
 *
 *****************************************************************************/
/**
 * \brief           Initiates the process of autocomplete on the string provided.
 *                  This API is used to initiate autocompletion on the string provided. The
 *                  results are returned asynchronously in the SYSTEM DLIST.
 *
 * \param[in]       pAutocomplete_str         The string that is used to "autocomplete" on required string fields and
 *                                            return matches.
 * \param[in]       autocomplete_handle         The handle to the session previously created.
 * \param[in]       num_result_elems          Number of autocomplete results requested by the client.
 * \param[out]       autocomplete_start_cb         Pointer to the call-back function which is called to
 *                                                 notify the completion autocomplete operation with results.
 * \param[in]       user_ctx         Client User Context which is returned as-is in the call-back function.
 *
 * \retval          #GSA_API_STATUS_OK              On success
 * \retval          #GSA_API_STATUS_OUT_OF_MEMORY              If the memory allocation is failed
 * \retval          #GSA_API_STATUS_OUT_OF_RESOURCE              If any of the resource is not available
 * \retval          #GSA_API_STATUS_INVALID_PARAM              If the input parameters (Autocomplete handle) are invalid.
 * \retval          #GSA_API_STATUS_FAILED              On failure.
 *
 *****************************************************************************/

GSA_API_STATUS GSA_API_AutocompleteStart( GSA_STRING_DATA *pAutocomplete_str,
                                          GSA_OPERATION_HANDLE autocomplete_handle,
                                          uint32_t num_result_elems,
                                          GSA_AUTOCOMPLETE_START_CALLBACK_FN autocomplete_start_cb,
                                          GSA_USER_COOKIE user_ctx);


/*****************************************************************************
 *
 *  Function Name : GSA_API_AutocompleteStop
 *
 *****************************************************************************/
/**
 * \brief           Interrupts the autocomplete operation intiated previously.
 *                  This API is used to interrupt an ongoing Auto-complete operation. This is
 *                  an asynchronous call and its status is notified in the callback.
 *
 * \param[in]       autocomplete_handle         The handle to the autocomplete session that needs to be stopped.
 * \param[out]       autocomplete_stop_cb         Pointer to the call-back which is called to notify the
 *                                                the status of execution of autocomplete stop operation.
 * \param[in]       user_ctx         Client User Context which is returned as-is in the call-back function.
 *
 * \retval          #GSA_API_STATUS_OK              On success
 * \retval          #GSA_API_STATUS_INVALID_PARAM              If the input parameters (Autocomplete handle) are invalid
 * \retval          #GSA_API_STATUS_FAILED              On failure.
 *
 *****************************************************************************/

GSA_API_STATUS GSA_API_AutocompleteStop( GSA_OPERATION_HANDLE autocomplete_handle,
                                         GSA_AUTOCOMPLETE_STOP_CALLBACK_FN autocomplete_stop_cb,
                                         GSA_USER_COOKIE user_ctx);


/*****************************************************************************
 *
 *  Function Name : GSA_API_AutocompleteDestroySession
 *
 *****************************************************************************/
/**
 * \brief           Destroys an Autocomplete Session created previously.
 *                  This API is used to destroy an autocompete session asynchronously.
 *
 * \param[in]       autocomplete_handle         The handle to the session that needs to be destroyed.
 * \param[out]       destroy_session_cb         Pointer to the call-back function which is called to notify the
 *                                              status of execution of autocomplete destroy stop operation.
 * \param[in]       user_ctx         Client User Context which is returned as-is in the call-back function.
 *
 * \retval          #GSA_API_STATUS_OK              On success
 * \retval          #GSA_API_STATUS_INVALID_PARAM              If the input parameters (Autocomplete handle) are invalid.
 * \retval          #GSA_API_STATUS_FAILED              On failure.
 *
 *****************************************************************************/

GSA_API_STATUS GSA_API_AutocompleteDestroySession( GSA_OPERATION_HANDLE autocomplete_handle,
                                                   GSA_AUTOCOMPLETE_DESTROY_SESSION_CALLBACK_FN destroy_session_cb,
                                                   GSA_USER_COOKIE user_ctx);

/*! @} */
/*! @} */


/*---------------------------------------------------------------------------
                            Search APIs
----------------------------------------------------------------------------*/

/** @defgroup GSA_Search Search */
/*! @{ */

/** @defgroup GSA_Search_Client_Apis Search Client API's */
/*! @{ */

/*****************************************************************************
 *
 *  Function Name : GSA_API_SearchStart
 *
 *****************************************************************************/
/**
 * \brief           Initiates a Search operation based on the parameters set in the parameter bag.
 *                  The search is performed ayschronously while a search handle is returned
 *                  in the API. The call-back provided is called once or mutilple times based
 *                  on whether or not partial notifications are required.
 *
 * \param[in]       param_bag         Parameter bag containing search criteria.
 * \param[in]       pSearch_handle         Pointer to the Search handle which is set by GSA.
 * \param[out]       search_notify_cb         Pointer to the callback function that is called to notify
 *                                            search status.
 * \param[in]       user_ctxt         Client User Context which is returned as-is in the call-back function.
 *
 * \retval          #GSA_API_STATUS_OK              On success
 * \retval          #GSA_API_STATUS_INVALID_PARAM              If the input parameters (Param Bag) are invalid
 * \retval          #GSA_API_STATUS_OUT_OF_MEMORY              If the memory allocation is failed
 * \retval          #GSA_API_STATUS_OUT_OF_RESOURCE              If any of the resource (session) is not available
 * \retval          #GSA_API_STATUS_FAILED              On failure.
 *
 *****************************************************************************/

 GSA_API_STATUS GSA_API_SearchStart( GSA_PARAMETER_BAG param_bag,
                                     GSA_OPERATION_HANDLE * pSearch_handle,
                                     GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN search_notify_cb,
                                     GSA_USER_COOKIE user_ctx);


/*****************************************************************************
 *
 *  Function Name : GSA_API_SearchStop
 *
 *****************************************************************************/
/**
 * \brief           Interrupts an ongoing search operation.
 *                  The interruption is done ayschronously and its status is notified aychronously.
 *                  Only the results available until this API are called would be accessible by
 *                  the client.
 *
 * \param[in]       search_handle         The handle to the search session that needs to be stopped.
 * \param[out]       search_stop_cb         Pointer to the call-back function which will be called after
 *                                                execution of search-stop operation to notify the status.
 * \param[in]       user_ctx         Client User Context which is returned as-is in the call-back function.
 *
 * \retval          #GSA_API_STATUS_OK              On success
 * \retval          #GSA_API_STATUS_INVALID_PARAM              If the input parameters (Search handle) are invalid.
 * \retval          #GSA_API_STATUS_FAILED              On failure
 *
 *****************************************************************************/

GSA_API_STATUS GSA_API_SearchStop( GSA_OPERATION_HANDLE search_handle,
                                   GSA_SEARCH_STOP_CALLBACK_FN search_stop_cb,
                                   GSA_USER_COOKIE user_ctx);


/*****************************************************************************
 *
 *  Function Name : GSA_API_SearchClose
 *
 *****************************************************************************/
/**
 * \brief           Destroys the search session created previoulsy.
 *                  This API is used to destroy the required search session asychronously.
 *                  All result cache associated with session are destroyed and thus no
 *                  result retrieval is possible after this call.
 *
 * \param[in]       search_handle         Handle to the search session to be closed.
 * \param[out]       search_close_cb         Pointer to the call-back function which will be called
 *                                                 after execution of search-close operation.
 * \param[in]       user_ctx         Client User Context which is returned as-is in the call-back function.
 *
 * \retval          #GSA_API_STATUS_OK              On success
 * \retval          #GSA_API_STATUS_INVALID_PARAM                        If the input parameters (Search handle) are invalid.
 * \retval          #GSA_API_STATUS_FAILED              On failure.
 *
 *****************************************************************************/

GSA_API_STATUS GSA_API_SearchClose( GSA_OPERATION_HANDLE search_handle,
                                    GSA_SEARCH_CLOSE_CALLBACK_FN search_close_cb,
                                    GSA_USER_COOKIE user_ctx);


/*****************************************************************************
 *
 *  Function Name : GSA_API_SearchGetResultCount
 *
 *****************************************************************************/
/**
 * \brief           Retrieves the number of results available in a particular search session.
 *                  This result count is retrieved and returned synchronously. The count 
 *                  count retrieved may change in different calls of this API if the search
 *                  status is IN_PROGRESS.
 *
 * \param[out]       pResult_count         The number of results available.
 * \param[in]       search_handle         Handle to the search session whose result size is to be returned.
 *
 * \retval          #GSA_API_STATUS_OK              On success
 * \retval          #GSA_API_STATUS_INVALID_PARAM              If the input parameters (Search handle) are invalid.
 * \retval          #GSA_API_STATUS_FAILED              On failure
 *
 *****************************************************************************/

GSA_API_STATUS GSA_API_SearchGetResultCount( GSA_OPERATION_HANDLE search_handle,
                                             uint32_t *pResult_count);


/*****************************************************************************
 *
 *  Function Name : GSA_API_SearchRetrieveResults
 *
 *****************************************************************************/
/**
 * \brief           Retrieves the required results of search session.
 *                  The client can retrieve the required number of result elements through this API.
 *                  The results will be returned in the SYSTEM DLIST asynchronously.
 *                  They are retrieved from the index of the last returned result and specified direction.
 *                  In case it is first call, the results will be returned from the begining.
 *
 * \param[in]       direction         Enum specifying the direction of retrieval - Forward or Backward.
 * \param[in]       nbElem         Number of result elements required from the session.
 * \param[in]       search_handle         Handle to the search session.
 * \param[out]       result_retrieval_cb         Pointer to the callback function which will be called
 *                                               with the required search results and status.
 * \param[in]       user_ctx         Client User Context which is returned as-is in the call-back function.
 *
 * \retval          #GSA_API_STATUS_OK              On success
 * \retval          #GSA_API_STATUS_INVALID_PARAM              If the input parameters (Search handle) are invalid.
 * \retval          #GSA_API_STATUS_OUT_OF_MEMORY              If the memory allocation is failed
 * \retval          #GSA_API_STATUS_FAILED              On failure
 *
 *****************************************************************************/

GSA_API_STATUS GSA_API_SearchRetrieveResults( GSA_OPERATION_HANDLE search_handle,
                                              uint32_t nbElem,
                                              GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction,
                                              GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN result_retrieval_cb,
                                              GSA_USER_COOKIE user_ctx );


/*****************************************************************************
 *
 *  Function Name : GSA_API_SearchRetrieveResultsWithSkip
 *
 *****************************************************************************/
/**
 * \brief           Retrieves the required results of search session.
 *                  The client can retrieve the required number of result elements through this API.
 *                  The results will be returned in the SYSTEM DLIST asynchronously.
 *                  skip_count is used to specify number of elements to skipped in +ve or -ve direction.
 *                  skip_count will be applied on the index of the last returned result.
 *                  They are retrieved from the index of the last returned result with skip count and
 *                  specified retrieve direction.
 *                  In case it is first call, the results will be returned from the begining with skip count.
 *
 * \param[in]       retrival_config        retrival_config->nbElem Number of result elements required from the session.
 *                                         retrival_config->retrieve_direction Enum specifying the direction of retrieval - Forward or Backward.
 *                                         retrival_config->skip_count. Number of result elements to be skipped.
 *                                         Range of skip count will be a configurable parameter which will be configured as per project 
 *                                         requirements.
 *                                         If the skip count specified here is zero, then this API will behave exactly like
 *                                         GSA_API_SearchRetrieveResults API.
 * \param[in]       search_handle          Handle to the search session.
 * \param[out]       result_retrieval_cb         Pointer to the callback function which will be called
 *                                               with the required search results and status.
 * \param[in]       user_ctx         Client User Context which is returned as-is in the call-back function.
 *
 * \retval          #GSA_API_STATUS_OK              On success
 * \retval          #GSA_API_STATUS_INVALID_PARAM              If the input parameters (Search handle) are invalid.
 * \retval          #GSA_API_STATUS_OUT_OF_MEMORY              If the memory allocation is failed.
 * \retval          #GSA_API_STATUS_FAILED              On failure.
 *
 *****************************************************************************/

GSA_API_STATUS GSA_API_SearchRetrieveResultsWithSkip ( GSA_OPERATION_HANDLE search_handle,
                                                       const GSA_RETRIEVAL_CONFIG *retrival_config,
                                                       GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN result_retrieval_cb,
                                                       GSA_USER_COOKIE user_ctx );


/*****************************************************************************
 *
 *  Function Name : GSA_API_SearchExpandResults
 *
 *****************************************************************************/
/**
 * \brief           Expands the results which is grouped together.
 *                  The client can use this API to expand the result which is belongs to same group
 *                  ID and from same source.
 *
 * \param[in]       CollapseID         The group ID of the result.
 * \param[in]       search_handle         search_handle Handle to the search session.
 * \param[in]       source         The source from where the results has to be taken .
 * \param[out]       result_expanded_cb         Pointer to the callback function which will be called with 
 *                                             the required expanded results and status.
 * \param[in]       user_ctx         Client User Context which is returned as-is in the call-back function.
 *
 * \retval          #GSA_API_STATUS_OK              On success
 * \retval          #GSA_API_STATUS_INVALID_PARAM              For invalid arguments to function
 * \retval          #GSA_API_STATUS_OUT_OF_MEMORY              If the memory allocation is failed
 * \retval          #GSA_API_STATUS_OUT_OF_RESOURCE              If any of the resource is not available
 * \retval          #GSA_API_STATUS_FAILED              On failure
 *
 *****************************************************************************/

GSA_API_STATUS GSA_API_SearchExpandResults( GSA_OPERATION_HANDLE search_handle,
                                            GSA_GROUP_ID CollapseID,
                                            GSA_SEARCH_SOURCE source,
                                            GSA_SEARCH_EXPAND_RESULTS_CALLBACK_FN result_expanded_cb,
                                            GSA_USER_COOKIE user_ctx );


/*****************************************************************************
 *
 *  Function Name : GSA_API_SearchResetResultIndex
 *
 *****************************************************************************/
/**
 * \brief           Resets the current result index to point at the first result.
 *                  This API resets the result index so that subsequent retrieval would return
 *                  results from the first result.
 *
 * \param[in]       search_handle         search_handle Handle to the session for which the index has to be reset.
 * \param[out]       reset_index_cb         Pointer to the Callback which is called after completion of the reset 
 *                                          operation to notify the status.
 * \param[in]       user_ctx         Client User Context which is returned as-is in the call-back function.
 *
 * \retval          #GSA_API_STATUS_OK              On success
 * \retval          #GSA_API_STATUS_INVALID_PARAM              For invalid arguments (search handle) to function.
 * \retval          #GSA_API_STATUS_FAILED              On failutre
 *
 *****************************************************************************/

GSA_API_STATUS GSA_API_SearchResetResultIndex( GSA_OPERATION_HANDLE search_handle,
                                               GSA_SEARCH_RESET_RESULT_INDEX_CALLBACK_FN reset_index_cb,
                                               GSA_USER_COOKIE user_ctx);

/*****************************************************************************
 *
 *  Function Name : GSA_API_SearchResetResultIndexSync
 *
 *****************************************************************************/
/**
 * \brief           Resets the current result index to point at the first result.
 *                  This API resets the result index so that subsequent retrieval would return
 *                  results from the first result. The operation is performed sychronously.
 *
 * \param[in]       search_handle         Handle to the session for which the index has to be reset.
 *
 * \retval          #GSA_API_STATUS_OK              On success
 * \retval          #GSA_API_STATUS_INVALID_PARAM              For invalid arguments (search handle) to function.
 * \retval          #GSA_API_STATUS_FAILED              On failure
 *
 *****************************************************************************/

GSA_API_STATUS GSA_API_SearchResetResultIndexSync( GSA_OPERATION_HANDLE search_handle);


/*****************************************************************************
 *
 *  Function Name : GSA_API_SearchJumpToEnd
 *
 *****************************************************************************/
/**
 * \brief           Sets the result index to point at the last result.
 *                  This API sets the result index to the last result so that subsequent retrieval
 *                  would return results starting from the last result.
 *
 * \param[in]       search_handle         Handle to the session for which the index has to be reset.
 * \param[out]       reset_index_cb         Pointer to the Callback which is called after completion
 *                                          of the reset operation to notify the status
 * \param[in]       user_ctx         Client User Context which is returned as-is in the call-back function.
 *
 * \retval          #GSA_API_STATUS_OK              On success
 * \retval          #GSA_API_STATUS_INVALID_PARAM              for invalid arguments (search handle) to function.
 * \retval          #GSA_API_STATUS_FAILED              On failure (Ex - if one or more plugins have not completed the search operation yet.
 *
 *****************************************************************************/

GSA_API_STATUS GSA_API_SearchJumpToEnd( GSA_OPERATION_HANDLE search_handle,
                                        GSA_SEARCH_RESET_RESULT_INDEX_CALLBACK_FN reset_index_cb,
                                        GSA_USER_COOKIE user_ctx);


/*****************************************************************************
 *
 *  Function Name : GSA_API_RetrieveSourceErrorInfo
 *
 *****************************************************************************/
/**
 * \brief           Retrieves the Source Error information in a particular search session while retrieving the search results.
 *                  Source  error is retrieved and returned synchronously.
 *
 * \param[in]       search_handle         Handle to the search session on which source error information is to be notified.
 * \param[out]       source_mask         This is a bit masked value of all the sources which have failed while retrieving
 *                                       the results. The source_mask value only reflects the last error encountered by the
 *                                       GSA. So it's the responsibility of the client to ensure that this API is not called 
 *                                       while a retrieval is in progress within its session.
 *
 * \retval          #GSA_API_STATUS_OK              On success.
 * \retval          #GSA_API_STATUS_INVALID_PARAM   If the input parameters (Search handle) is invalid.
 * \retval          #GSA_API_STATUS_FAILED          On failure.
 *
 *****************************************************************************/

GSA_API_STATUS GSA_API_RetrieveSourceErrorInfo( GSA_OPERATION_HANDLE search_handle,
                                                GSA_SEARCH_SOURCE_MASK *source_mask);

/*! @} */

/*! @} */

/*---------------------------------------------------------------------------
                             Query APIs
----------------------------------------------------------------------------*/

/** @defgroup GSA_Query Query */
/* @{ */

/** @defgroup GSA_Query_Client_Apis Query Client API's */
/* @{ */

/*****************************************************************************
 *
 *  Function Name : GSA_API_ParameterQueryStart
 *
 *****************************************************************************/
/**
 * \brief           Initiates a query for the parameter.
 *                  The query is performed ayschronously.
 *
 * \param[in]       query_bag         Parambag which contains the query.
 * \param[out]       pQuery_handle         Pointer to the Query handle which is set by GSA.
 * \param[in]       pParam_list         Param type to set filter and search configuration.
 * \param[in]       nb_params         number of parameters requested by application.
 * \param[in]       max_results         The maximum number of parameter values required.
 * \param[out]       query_notify_cb         Pointer to the callback function that is called to notify query status.
 * \param[in]       user_ctx         User Context which is returned as-is in the call-back function.
 *
 * \retval          #GSA_API_STATUS_OK              On success
 * \retval          #GSA_API_STATUS_INVALID_PARAM              For invalid arguments to function
 * \retval          #GSA_API_STATUS_OUT_OF_MEMORY              If the memory allocation is failed
 * \retval          #GSA_API_STATUS_OUT_OF_RESOURCE              If any of the resource is not available
 * \retval          #GSA_API_STATUS_FAILED              On failure
 *
 *****************************************************************************/

 GSA_API_STATUS GSA_API_ParameterQueryStart( GSA_PARAMETER_BAG  query_bag,
                                             GSA_OPERATION_HANDLE  *pQuery_handle,
                                             GSA_PARAM_TYPE *pParam_list,
                                             uint32_t nb_params,
                                             uint32_t max_results,
                                             GSA_START_PARAM_QUERY_NOTIFY_STATUS_CALLBACK_FN query_notify_cb,
                                             GSA_USER_COOKIE user_ctx);


/*****************************************************************************
 *
 *  Function Name : GSA_API_ParameterQueryGetResultCount
 *
 *****************************************************************************/
/**
 * \brief           Retreive the values of a parameter.
 *
 * \param[in]       query_handle         the query handle.
 * \param[in]       param         The number of values for this parm has to be retreived.
 * \param[out]       p_Num_values         Pointer to fill the number of values
 *
 * \retval          #GSA_API_STATUS_OK              On success.
 * \retval          #GSA_API_STATUS_INVALID_PARAM              For invalid arguments to function.
 * \retval          #GSA_API_STATUS_OUT_OF_MEMORY              If the memory allocation is failed
 * \retval          #GSA_API_STATUS_OUT_OF_RESOURCE              If any of the resource is not available
 * \retval          #GSA_API_STATUS_FAILED               On failure
 *
 *****************************************************************************/

GSA_API_STATUS GSA_API_ParameterQueryGetResultCount( GSA_OPERATION_HANDLE query_handle,
                                                     GSA_PARAM_TYPE param,
                                                     uint32_t *p_Num_values);


/*****************************************************************************
 *
 *  Function Name : GSA_API_ParameterQueryRetrieveValues
 *
 *****************************************************************************/
/**
 * \brief           Retreive the values of a parameter.
 *
 * \param[in]       query_handle         Handle to the query session for which value needs to be retrieved.
 * \param[in]       param_type         Param type to set filter and search configuration.
 * \param[in]       nb_values_rqd         Number of parameter values to retreive.
 * \param[out]       query_notify_cb         Pointer to the Callback which has the values
 * \param[in]       user_ctx         Client User Context which is returned as-is in the call-back function.
 *
 * \retval          #GSA_API_STATUS_OK              On success
 * \retval          #GSA_API_STATUS_INVALID_PARAM              For invalid arguments to function
 * \retval          #GSA_API_STATUS_OUT_OF_MEMORY              If the memory allocation is failed
 * \retval          #GSA_API_STATUS_OUT_OF_RESOURCE              If any of the resource is not available
 * \retval          #GSA_API_STATUS_FAILED              On failure
 *
 *****************************************************************************/

GSA_API_STATUS GSA_API_ParameterQueryRetrieveValues( GSA_OPERATION_HANDLE query_handle,
                                                     GSA_PARAM_TYPE param_type,
                                                     uint32_t nb_values_rqd,
                                                     GSA_PARAM_QUERY_RETRIEVE_VALUES_CALLBACK_FN query_notify_cb,
                                                     GSA_USER_COOKIE user_ctx);

/*****************************************************************************
 *
 *  Function Name : GSA_API_ParameterQueryClose
 *
 *****************************************************************************/
/**
 * \brief           Free up all the resources which is used for the query operation.
 *
 * \param[in]       query_handle         Handle to the query session which needs to be closed.
 * \param[out]       close_query_notify_cb         Pointer to the Callback which is called after completion
 * \param[in]       user_ctx         Client User Context which is returned as-is in the call-back function.
 *
 * \retval          #GSA_API_STATUS_OK              On success
 * \retval          #GSA_API_STATUS_INVALID_PARAM              For invalid arguments to function.
 * \retval          #GSA_API_STATUS_OUT_OF_MEMORY              If the memory allocation is failed
 * \retval          #GSA_API_STATUS_OUT_OF_RESOURCE              If any of the resource is not available
 * \retval          #GSA_API_STATUS_FAILED              On failure
 *
 *****************************************************************************/

GSA_API_STATUS GSA_API_ParameterQueryClose( GSA_OPERATION_HANDLE query_handle,
                                            GSA_PARAM_QUERY_CLOSE_QUERY_CALLBACK_FN  close_query_notify_cb,
                                            GSA_USER_COOKIE user_ctx);

/*! @} */

/*! @} */
#endif /* _INCLUDE_GSA_API_H_DEFINED_ */

