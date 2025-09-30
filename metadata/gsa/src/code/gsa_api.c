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
*  Project Name        : Global Search Engine
*  Task/Module Name    : API Implementation
*  File Name           :
*  Author              :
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
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <string.h>
#include "diag_log.h"


#include "system_common.h"

/* GSA includes */
#include "gsa_types.h"
#include "gsa_api.h"
#include "gsa_int.h"
#include "gsa_parammgr.h"
#include "gsa_sessmgr.h"
#include "gsa.h"
#include "gsa_util.h"

/*lint +e19 +e612* +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/
extern DIAG_LOG_uiSegmentId_t g_gsaDiagSegId;

#ifdef _GSA_ENABLE_TIME_TRACES_
extern RETRIVE_TIMING     g_retrieve_time;
#endif

GSA_BASIC_STATUS GSA_ComponentInit_Interenel(void);
GSA_BASIC_STATUS GSA_ComponentTerm(void);


/*---------------------------------------------------------------------------------
                        Initialization  and termination
----------------------------------------------------------------------------------*/

/****************************************************************************
 *
 *  Function Name : GSA_API_Init
 *
 ******************************************************************************/
/*!
 *  \brief          This API is used to Initialize GSA
 *
 *  \return         GSA_API_STATUS
 *
 ******************************************************************************/

GSA_API_STATUS GSA_API_Init(void)
{
    GSA_BASIC_STATUS status;

    status = GSA_ComponentInit_Interenel();
    return  (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, GSA_INT_Get_Severity(status),status));
}

/****************************************************************************
 *
 *  Function Name : GSA_API_Term
 *
 ******************************************************************************/
/*!
 *  \brief          This API is used to terminate GSA
 *
 *  \return         GSA_API_STATUS
 *
 ******************************************************************************/
GSA_API_STATUS GSA_API_Term(void)
{
    GSA_BASIC_STATUS status;
    status = GSA_ComponentTerm();
    return  (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, GSA_INT_Get_Severity(status),status));

}

/*---------------------------------------------------------------------------------
                        Parameter Bag manipulation APIs
----------------------------------------------------------------------------------*/

/****************************************************************************
 *
 *  Function Name : GSA_API_ParameterBagCreate
 *
 ******************************************************************************/
/*!
 *  \brief     This API is used to create a Parameter Bag for specifying various parameters for the search and Auto-complete APIs.
 *               Param type is of request type by default.
 *
 *  \param[out]      param_bag   The handle to the parameter bag created.
 *  \return         GSA_API_STATUS
 *
 ******************************************************************************/
GSA_API_STATUS GSA_PARAMMGR_API_ParameterBagCreate(__OUT__ GSA_PARAMETER_BAG *param_bag)
{
    GSA_BASIC_STATUS status;

    status = GSA_PARAMMGR_ParameterBagCreate(param_bag, GSA_PARAMBAG_TYPE_REQUEST);

    return  (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, GSA_INT_Get_Severity(status),status));
}


/******************************************************************************
*
*  Function Name : GSA_PARAMMGR_API_ParameterBagCreateEx
*
******************************************************************************/
/*!
*  \brief This API is used to create a Parambag with specified param bag type.
*
*  \param[out] parambag_handle  - Pointer to the handle of the created param_bag.
*  \param[in]  param_type       - Type of GSA parambag.
*
*  \return GSA_API_STATUS_OK on successful execution.
*  \return GSA_API_STATUS_NOT_OK if an error occured.
*  \return GSA_API_STATUS_INVALID_PARAM if an invalid params is provided.
*  \return GSA_STATUS_OUT_OF_RESOURCE if number of request parambags exceeds available limit.
*
 ******************************************************************************/

GSA_API_STATUS GSA_PARAMMGR_API_ParameterBagCreateEx(__OUT__ GSA_PARAMETER_BAG *param_bag,
                                                     __IN__  GSA_PARAMBAG_TYPE parambag_type)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;

    GSA_DBG_ENTER(("GSA_PARAMMGR_API_ParameterBagCreateEx"));

    if(param_bag != NULL)
    {
        if ( (parambag_type   >  GSA_PARAMBAG_TYPE_UNDEF) && ( parambag_type   <  GSA_PARAMBAG_TYPE_LAST_VALUE) )
        {

            status = GSA_PARAMMGR_ParameterBagCreate(param_bag, parambag_type);

            if( GSA_STATUS_OK != status)
            {
                GSA_DBG_ERROR(("Parambag creation failed. status : 0x%x",status));
            }

        }
        else
        {
            GSA_DBG_ERROR(("Invalid parambag type. Parambag type provided: %d",parambag_type));
        }
    }

    GSA_DBG_EXIT(status);

    return  (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, GSA_INT_Get_Severity(status),status));

}


/****************************************************************************
 *
 *  Function Name : GSA_API_ParameterBagSetParameter
 *
 ******************************************************************************/
/*!
 *  \brief    This API is used to set values into the created parameter bag. The values could be set in a single or multiple calls to this API.
 *
 *
 *  \param[in]      param_bag   The handle to the parameter bag into which the value has to be set.
 *  \param[in]      pParam   Array of parameters to be set into the Param Bag.
 *  \param[in]      num_of_params   Number of elements in the input array
 *  \return         GSA_API_STATUS
 *
 ******************************************************************************/

GSA_API_STATUS GSA_PARAMMGR_API_ParameterBagSetParameter( __IN__ GSA_PARAMETER_BAG param_bag,
                                                          __IN__ GSA_PARAMETER_BAG_PARAMETER *pParam,
                                                          __IN__ uint32_t num_of_params )
{
    GSA_BASIC_STATUS status;

    status = GSA_PARAMMGR_ParameterBagSetParameter( param_bag,
                                                    pParam,
                                                    num_of_params );

    return  (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, GSA_INT_Get_Severity(status),status));
}

/******************************************************************************
*
*  Function Name : GSA_PARAMMGR_API_GetCriteriaCount
*
******************************************************************************/
/*!
  \brief API is used to get the number of criteria set into a particular parameter
         bag that are applicable to given sources.


  \param[in] param_handle - Parameter bag handle.

  \param[in] sources - Sources mask

  \param[out] *num_of_criteria - Number of criteria set that are applicable to the
                                 given source mask.

  \return #GSA_STATUS_OK on successful execution.
  \return Other #GSA_BASIC_STATUS value if an error occured.
*/
GSA_API_STATUS GSA_PARAMMGR_API_GetCriteriaCount( GSA_PARAMETER_BAG param_handle,
                                                    GSA_SEARCH_SOURCE_MASK sources,
                                                    uint32_t *num_of_criteria )
{
    GSA_BASIC_STATUS status;

    status = GSA_PARAMMGR_GetCriteriaCount( param_handle,
                                            sources,
                                            num_of_criteria );

    return  (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, GSA_INT_Get_Severity(status),status));
}

/******************************************************************************
*
*  Function Name : GSA_PARAMMGR_API_GetCriteriaTypesSourcesSet
*
******************************************************************************/
/*!
*  \brief    This API returns for a given source_mask, all the parameter_types and sources
*             Associated with those types.
*
*  \param[in]     param_handle - Handle to the parameter_bag.
*  \param[in]     source_mask - Source_mask for which types and applicable sources
*                 has to be fetched.
*  \param[in]     type_sources - Array used to fetch "types and Sources applicable" to those types
*                                set in given parameter bag.
*  \param[in]     num_types - Number of elements in array passed and will return number
*                             of types that are actually set into array.
*
*  \return         GSA_API_STATUS
*
******************************************************************************/

GSA_API_STATUS GSA_PARAMMGR_API_GetCriteriaTypesSourcesSet( GSA_PARAMETER_BAG param_handle,
                                                              GSA_SEARCH_SOURCE_MASK source_mask,
                                                              GSA_PARAM_TYPE_AND_SOURCE *pType_sources,
                                                              uint32_t *pNum_types )
{
    GSA_BASIC_STATUS status;

    status = GSA_PARAMMGR_GetCriteriaTypesSourcesSet( param_handle,
                                                      source_mask,
                                                      pType_sources,
                                                      pNum_types );

    return  (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, GSA_INT_Get_Severity(status),status));
}

/****************************************************************************
 *
 *  Function Name : GSA_API_ParameterBagGetParameter
 *
 ******************************************************************************/
/*!
 *  \brief    This API is used to read the values set in the parameter bag. This API shall be used by anyone who wants to get the values set into parameter bag.
 *
 *
 *  \param[in]      param_bag  The handle to the parameter bag from which the value has to be read.
 *  \param[out]     pParam   Array of elements through which the values will be returned.
 *  \param[in]      num_of_params  Number of elements in the given array
 *  \return         GSA_API_STATUS
 *
 ******************************************************************************/


GSA_API_STATUS GSA_PARAMMGR_API_ParameterBagGetParameter( __IN__ GSA_PARAMETER_BAG param_bag,
                                                 __OUT__ GSA_PARAMETER_BAG_PARAMETER *pParam,
                                                 __IN__ uint32_t num_of_params)
{
    GSA_BASIC_STATUS status;

    status = GSA_PARAMMGR_ParameterBagGetParameter( param_bag,
                                                    pParam,
                                                    num_of_params);

    return  (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, GSA_INT_Get_Severity(status),status));
}


/****************************************************************************
*
*  Function Name : GSA_API_DestroyParamBag
*
******************************************************************************/
/*!
*  \brief    This API is used to destroy the created parameter bag. This API should not be called before invoking a search or auto-complete operation.
*
*
*  \param[in]      param_bag  Handle to the created param bag
*  \return         GSA_API_STATUS
*
******************************************************************************/
GSA_API_STATUS GSA_PARAMMGR_API_ParameterBagDestroy(__IN__ GSA_PARAMETER_BAG param_bag)
{
    GSA_BASIC_STATUS status;

    status = GSA_PARAMMGR_ParameterBagDestroy(param_bag);

    return  (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, GSA_INT_Get_Severity(status),status));
}


/****************************************************************************
*
*  Function Name : GSA_API_CreateAutoCompleteSession
*
******************************************************************************/
/*!
*  \brief   This API creates a new Auto complete search session using the parameters set in the parameter bag. A handle to the created session will be returned to the client.
*
*
*  \param[in]      param_bag        Input to the param bag.
*  \param[out]     session_handle   Output handle
*  \return         GSA_API_STATUS
*
******************************************************************************/
GSA_API_STATUS GSA_API_AutocompleteCreateSession (GSA_PARAMETER_BAG param_bag,
                                                  GSA_OPERATION_HANDLE *pAutocomplete_handle,
                                                  GSA_AUTOCOMPLETE_CREATE_SESSION_CALLBACK_FN create_session_cb,
                                                  GSA_USER_COOKIE user_ctx)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;

    status = GSA_SESSMGR_AC_CreateSession( param_bag,
                                           pAutocomplete_handle,
                                           create_session_cb,
                                           user_ctx );
    return  (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, GSA_INT_Get_Severity(status),status));
}



/****************************************************************************
 *
 *  Function Name : GSA_API_StartAutoComplete
 *
 ******************************************************************************/
/*!
 *  \brief       The application can use this API to initiate Auto complete search on the sources set previously using the parameter bag.
 *
 *
 *  \param[in]      autocomplete_str   The handle to the parameter bag where the search parameters are set.
 *  \param[out]      pRt_elems   The base pointer to the location where results are to be filled.
 *  \param[in]      num_rt_elems   Number of results which are expected by the client.
 *  \param[in]      autocomplete_callback   The call-back which will be called after execution.
 *  \param[in]      user_ctx  The user context. To be returned unchanged to the client.
 *  \param[in]      session_handle The handle to the session previously created.
 *  \return         GSA_API_STATUS
 *
 ******************************************************************************/
GSA_API_STATUS GSA_API_AutocompleteStart (GSA_STRING_DATA *autocomplete_str,
                                          GSA_OPERATION_HANDLE autocomplete_handle,
                                          uint32_t num_result_elems,
                                          GSA_AUTOCOMPLETE_START_CALLBACK_FN autocomplete_start_cb,
                                          GSA_USER_COOKIE user_ctx)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    status = GSA_SESSMGR_AutoCompleteStart( autocomplete_str,
                                            autocomplete_handle,
                                            num_result_elems,
                                            autocomplete_start_cb,
                                            user_ctx);
    return  (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, GSA_INT_Get_Severity(status),status));
}


/****************************************************************************
*
*  Function Name : GSA_API_StopAutoComplete
*
******************************************************************************/
/*!
*  \brief      This API is used to stop the ongoing Auto Complete search. This is an asynchronous call.
*
*
*  \param[in]      session_handle  The handle to the session that needs to be stopped.
*  \param[in]      autocomplete_stop_callback   The call-back which will be called after execution.
*  \param[in]      user_ctx  The user context. To be returned unchanged to the client.
*  \return         GSA_API_STATUS
*
******************************************************************************/
GSA_API_STATUS GSA_API_AutocompleteStop (GSA_OPERATION_HANDLE autocomplete_handle,
                                         GSA_AUTOCOMPLETE_STOP_CALLBACK_FN autocomplete_stop_cb,
                                         GSA_USER_COOKIE user_ctx)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    status = GSA_SESSMGR_AutoCompleteStop( autocomplete_handle,
                                           autocomplete_stop_cb,
                                           user_ctx );
    return  (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, GSA_INT_Get_Severity(status),status));
}



/****************************************************************************
*
*  Function Name : GSA_API_StopAutoComplete
*
******************************************************************************/
/*!
*  \brief      The application can use this API to destroy the resources associated with the search session provided.
*
*
*  \param[in]      session_handle  The handle to the session that needs to be stopped.
*  \param[in]      autocomplete_stop_callback   The call-back which will be called after execution.
*  \param[in]      user_ctx  The user context. To be returned unchanged to the client.
*  \return         GSA_API_STATUS
*
******************************************************************************/

GSA_API_STATUS GSA_API_AutocompleteDestroySession (GSA_OPERATION_HANDLE autocomplete_handle,
                                                   GSA_AUTOCOMPLETE_DESTROY_SESSION_CALLBACK_FN destroy_session_cb,
                                                   GSA_USER_COOKIE user_ctx)
{
    GSA_BASIC_STATUS status;
    status = GSA_SESSMGR_AutocompleteDestroySession( autocomplete_handle,
                                                     destroy_session_cb,
                                                     user_ctx );
    return  (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, GSA_INT_Get_Severity(status),status));
}




/*---------------------------------------------------------------------------
                        Search APIs
----------------------------------------------------------------------------*/


/****************************************************************************
*
*  Function Name : GSA_API_SearchStart
*
******************************************************************************/
/*!
*  \brief     The search client initiates the search among the required search sources through this API. This API performs the search asynchronously
*
*  \param[in]      param_bag  Parameter bag containing search criteria
*  \param[in]      search_callback  Search status Callback
*  \param[in]      user_ctxt  The user context. To be returned unchanged to the client.
*  \param[out]     pSearch_handle  Search handle
*  \return         GSA_API_STATUS
*
******************************************************************************/
GSA_API_STATUS GSA_API_SearchStart( __IN__ GSA_PARAMETER_BAG param_bag,
                                    __OUT__ GSA_OPERATION_HANDLE *pSearch_handle,
                                    __IN__ GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN search_callback,
                                    __IN__ GSA_USER_COOKIE user_ctxt )
{
    GSA_BASIC_STATUS status;

    status = GSA_SESSMGR_StartSearch( param_bag,
                                      search_callback,
                                      user_ctxt,
                                      pSearch_handle );

    return  (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, GSA_INT_Get_Severity(status),status));
}



/****************************************************************************
*
*  Function Name : GSA_API_SearchStop
*
******************************************************************************/
/*!
*  \brief     The search client interrupts the search among the required search sources through this API. This API performs the interruption asynchronously
*
*  \param[in]      search_stop_callback  Search status Callback
*  \param[in]      user_ctxt  The user context. To be returned unchanged to the client.
*  \param[in]      search_handle  Search handle
*  \return         GSA_API_STATUS
*
******************************************************************************/
GSA_API_STATUS GSA_API_SearchStop (__IN__ GSA_OPERATION_HANDLE search_handle,
                                   __IN__ GSA_SEARCH_STOP_CALLBACK_FN search_stop_callback,
                                   __IN__ GSA_USER_COOKIE user_ctx )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;

    status = GSA_SESSMGR_StopSearch(search_handle, search_stop_callback, user_ctx);

    return  (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, GSA_INT_Get_Severity(status),status));
}


/****************************************************************************
*
*  Function Name : GSA_API_SearchStop
*
******************************************************************************/
/*!
*  \brief     This API destroys all the parameters and result set associated with the given search session.
*
*
*  \param[in]      search_handle  Handle to the search session to be closed
*  \param[in]      search_close_callback   The call-back which will be called after execution.
*  \param[in]      user_ctx  The user context. To be returned unchanged to the client.
*  \return         GSA_API_STATUS
*
******************************************************************************/
GSA_API_STATUS GSA_API_SearchClose (__IN__ GSA_OPERATION_HANDLE search_handle,
                                    __IN__ GSA_SEARCH_CLOSE_CALLBACK_FN search_close_callback,
                                    __IN__ GSA_USER_COOKIE user_ctx)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;

    status = GSA_SESSMGR_CloseSearch(search_handle, search_close_callback, user_ctx);

    return  (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, GSA_INT_Get_Severity(status),status));
}


/****************************************************************************
*
*  Function Name : GSA_API_SearchRetrieveResults
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*  \param[in]
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_API_STATUS GSA_API_SearchRetrieveResults ( GSA_OPERATION_HANDLE search_handle,
                                               uint32_t nbElem,
                                               GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction,
                                               GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN result_retrieval_cb,
                                               GSA_USER_COOKIE user_ctx )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;

    status = GSA_SESSMGR_RetrieveResults( search_handle,
                                          result_retrieval_cb,
                                          GSA_ZERO_SKIP_VALUE,
                                          nbElem,
                                          direction,
                                          user_ctx );
    return  (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, GSA_INT_Get_Severity(status),status));
}

/******************************************************************************
*
*  Function Name : GSA_API_SearchRetrieveResultsWithSkip
*
******************************************************************************/
/*!
  \brief Retrieves the required results of search session.

         The client can retrieve the required number of result elements through this API.
         The results will be returned in the SYSTEM DLIST asynchronously.
         skip_count is used to specify number of elements to skipped in +ve or -ve direction.
         skip_count will be applied on the index of the last returned result.
         They are retrieved from the index of the last returned result with skip count and
         specified retrieve direction.
         In case it is first call, the results will be returned from the begining with skip count.


  \param[in] search_handle Handle to the search session.
  \param[in] retrival_config->nbElem Number of result elements required from the session.
             retrival_config->retrieve_direction Enum specifying the direction of retrieval - Forward or Backward.
             retrival_config->skip_count. Number of result elements to be skipped.
             Range of skip count value is restricted from -32 to +32.
  \param[in] result_retrieval_cb Pointer to the callback function which will be called
                                 with the required search results and status.
  \param[in] user_ctx Client User Context which is returned as-is in the call-back function.

  \return GSA_API_STATUS_OK               on successful execution.
  \return GSA_API_STATUS_INVALID_PARAM    if the input parameters (Search handle) are invalid.
  \return GSA_API_STATUS_OUT_OF_MEMORY    if the memory allocation is failed.
  \return GSA_API_STATUS_FAILED           for any other error.
*/

GSA_API_STATUS GSA_API_SearchRetrieveResultsWithSkip ( GSA_OPERATION_HANDLE search_handle,
                                                       const GSA_RETRIEVAL_CONFIG *retrival_config,
                                                       GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN result_retrieval_cb,
                                                       GSA_USER_COOKIE user_ctx )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;

    if(NULL != retrival_config)
    {
        status = GSA_SESSMGR_RetrieveResults( search_handle,
                                              result_retrieval_cb,
                                              retrival_config->skip_count,
                                              retrival_config->num_elements,
                                              retrival_config->retrieve_direction,
                                              user_ctx );
    }

    return  (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, GSA_INT_Get_Severity(status),status));
}


/****************************************************************************
*
*  Function Name : GSA_API_SearchExpandResults
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*  \param[in]
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_API_STATUS GSA_API_SearchExpandResults (   GSA_OPERATION_HANDLE search_handle,
                                               GSA_GROUP_ID CollapseID,
                                               GSA_SEARCH_SOURCE source,
                                               GSA_SEARCH_EXPAND_RESULTS_CALLBACK_FN result_expanded_cb,
                                               GSA_USER_COOKIE user_ctx )

{
    GSA_BASIC_STATUS status;
    status = GSA_SESSMGR_ExpandResults( search_handle,
                                          CollapseID,
                                          source,
                                          result_expanded_cb,
                                          user_ctx );
    return  (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, GSA_INT_Get_Severity(status),status));


}

/****************************************************************************
*
*  Function Name : GSA_API_SearchResetResultIndex
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*  \param[in]
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_API_STATUS GSA_API_SearchResetResultIndex (GSA_OPERATION_HANDLE search_handle,
                                               GSA_SEARCH_RESET_RESULT_INDEX_CALLBACK_FN reset_index_cb,
                                               GSA_USER_COOKIE user_ctx )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    status = GSA_SESSMGR_SearchResetResultIndex( search_handle,
                                                reset_index_cb,
                                                user_ctx );
    return  (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, GSA_INT_Get_Severity(status),status));
}

/****************************************************************************
*
*  Function Name : GSA_API_SearchResetResultIndexSync
*
******************************************************************************/
/*!
  \brief Resets the current result index to point at the first result.

         This API resets the result index so that subsequent retrieval would return
         results from the first result. The operation is performed sychronously.

  \param[in] search_handle Handle to the session for which the index has to be reset.

  \return GSA_API_STATUS_OK               on successful execution.
  \return GSA_API_STATUS_INVALID_PARAM    for invalid arguments (search handle) to function.
  \return GSA_API_STATUS_FAILED           for any other error.


******************************************************************************/
GSA_API_STATUS GSA_API_SearchResetResultIndexSync (GSA_OPERATION_HANDLE search_handle)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;

    status = GSA_SESSMGR_SearchResetResultIndexSync( search_handle);

    return  (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, GSA_INT_Get_Severity(status),status));
}

/****************************************************************************
*
*  Function Name : GSA_API_ParameterQueryStart
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*  \param[in]
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/

GSA_API_STATUS GSA_API_ParameterQueryStart(        GSA_PARAMETER_BAG  query_bag,
                                           GSA_OPERATION_HANDLE  *pQuery_handle,
                                               GSA_PARAM_TYPE *pParam_list,
                                                             uint32_t nb_params,
                                                           uint32_t max_results,
                GSA_START_PARAM_QUERY_NOTIFY_STATUS_CALLBACK_FN query_notify_cb,
                                                       GSA_USER_COOKIE user_ctx)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;

    status = GSA_SEEMGR_ParameterQueryStart(
                                                query_bag,
                                                pQuery_handle,
                                                pParam_list,
                                                nb_params,
                                                max_results,
                                                query_notify_cb,
                                                user_ctx            );

   return  (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, GSA_INT_Get_Severity(status),status));


}
/****************************************************************************
*
*  Function Name : GSA_API_ParameterQueryGetResultCount
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*  \param[in]
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/

GSA_API_STATUS GSA_API_ParameterQueryGetResultCount(GSA_OPERATION_HANDLE query_handle,
                                                                  GSA_PARAM_TYPE param,
                                                                  uint32_t *p_Num_values)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    status = GSA_SESSMGR_ParameterQueryGetResultCount(query_handle,
                                                      param,
                                                      p_Num_values);
    return  (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, GSA_INT_Get_Severity(status),status));

}

/****************************************************************************
*
*  Function Name : GSA_API_ParameterQueryRetrieveValues
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*  \param[in]
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/

GSA_API_STATUS GSA_API_ParameterQueryRetrieveValues (GSA_OPERATION_HANDLE query_handle,
                                                           GSA_PARAM_TYPE param_type,
                                                           uint32_t nb_values_rqd,
                    GSA_PARAM_QUERY_RETRIEVE_VALUES_CALLBACK_FN query_notify_cb,
                                                       GSA_USER_COOKIE user_ctx)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;

    status = GSA_SEEMGR_ParameterQueryRetrieveValues(
                                                        query_handle,
                                                        param_type,
                                                        nb_values_rqd,
                                                        query_notify_cb,
                                                        user_ctx            );
    return  (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, GSA_INT_Get_Severity(status),status));

}
/****************************************************************************
*
*  Function Name : GSA_API_ParameterQueryClose
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*  \param[in]
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_API_STATUS GSA_API_ParameterQueryClose(GSA_OPERATION_HANDLE query_handle,
                    GSA_PARAM_QUERY_CLOSE_QUERY_CALLBACK_FN  close_query_notify_cb,
                                                       GSA_USER_COOKIE user_ctx)
{
    GSA_BASIC_STATUS    status = GSA_STATUS_INVALID_PARAM;

    status = GSA_SEEMGR_ParameterQueryClose(query_handle,
                                            close_query_notify_cb,
                                            user_ctx);
    return  (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, GSA_INT_Get_Severity(status),status));
}

/****************************************************************************
*
*  Function Name : GSA_API_SearchGetResultCount
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*  \param[in]
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_API_STATUS GSA_API_SearchGetResultCount (GSA_OPERATION_HANDLE search_handle,
                                             uint32_t *pResult_count)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;

    if(NULL != pResult_count)
    {
        status = GSA_SESSMGR_SearchGetResultCount( search_handle,
                                                   pResult_count );
    }
    return  (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, GSA_INT_Get_Severity(status),status));
}


/******************************************************************************
*
*  Function Name : GSA_API_DestroyResultElement
*
******************************************************************************/

/*!
  \brief Free the memmory which is allocated for result element.

         This API is used to allocate the result element. This has to be called by application.


  \param[in] result_elem The result element to free.
  \param[in] result_type Result type, whether it is normal search or auto complete search.

  \param[out] void

*/

void GSA_API_DestroyResultElement( void *result_elem ,
                                   GSA_RESULT_TYPE result_type )
{
    /* Use the result_type to destroy param bags if created by plugin */
    /* Use the result_type if there will be any memory allocation with in
       result element */
    GSA_INT_DestroyResultElement( result_elem,
                                  result_type );
    return;
}

/****************************************************************************
*
*  Function Name : GSA_API_SearchJumpToEnd
*
******************************************************************************/
/*!
*  \brief The API is used to set the result indices to total num of result in
        each plugin to help retreave results from bottom
*
*  \param[in] Search handle
*  \param[in] Call back to the client
*  \param[in] user cnxt[If required]
*  \return GSA_STATUS_OK if all plugins are in complete state or else retuns GSA_STATUS_NOT_OK
*
******************************************************************************/
GSA_API_STATUS GSA_API_SearchJumpToEnd(GSA_OPERATION_HANDLE search_handle,
                                               GSA_SEARCH_RESET_RESULT_INDEX_CALLBACK_FN reset_index_cb,
                                               GSA_USER_COOKIE user_ctx )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    status = GSA_SESSMGR_SearchResetResultIndexToEnd( search_handle,
                                                reset_index_cb,
                                                user_ctx );
    return  (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, GSA_INT_Get_Severity(status),status));
}
/****************************************************************************
*
*  Function Name : GSA_API_RetrieveSourceErrorInfo
*
******************************************************************************/
/*!
*  \brief The API retrieves the Source Error information in a particular search session while retrieving the search results.
          Source  error is retrieved and returned synchronously.
*
*  \param[in] Search handle
*  \param[out]source_mask
*  \return GSA_STATUS_OK the function executes successfully or else retuns GSA_STATUS_NOT_OK
*
******************************************************************************/
GSA_API_STATUS GSA_API_RetrieveSourceErrorInfo (GSA_OPERATION_HANDLE search_handle,
                                                 GSA_SEARCH_SOURCE_MASK *source_mask)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;

    if(NULL != source_mask)
    {
        status = GSA_SESSMGR_RetrieveSourceErrorInfo( search_handle,
                                                source_mask);
    }

    return  (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, GSA_INT_Get_Severity(status),status));
}

