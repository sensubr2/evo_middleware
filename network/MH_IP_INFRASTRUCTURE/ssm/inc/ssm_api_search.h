/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

*************************************************************************/

#ifndef SSM_API_SEARCH_H
#define SSM_API_SEARCH_H

#include "ssm_api_searchcriteria.h"
#include "ssm_api_componentrecord.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @cond PUBLIC_API */

/** @addtogroup SSM_API
    @{
*/

/** @defgroup SSM_API_SEARCH SSM API Search class

    This class allows the creation of searches to query the information held by the SSM.

    This example will find all components named FooBar that are starting or running on the local
    box and iterate through them:

    @code
    void ExampleResultsCb(SSM_API_Search_Hdl searchHdl);

    void StartExampleSearch(void)
    {
        SSM_API_SearchCriteria_Hdl criteriaHdl;
        SSM_API_Search_Hdl searchHdl;

        SSM_API_SearchCriteria_Create(&criteriaHdl);
        SSM_API_SearchCriteria_SetComponentName(criteriaHdl, "FooBar");

        SSM_API_Search_Create(&searchHdl, searchCriteriaHdl, ExampleResultsCb);

        SSM_API_SearchCriteria_Delete(&criteriaHdl);
    }


    void ExampleResultsCb(SSM_API_Search_Hdl searchHdl,SSM_API_Search_NResults nResults)
    {
        ... It is required to decouple this callback from the Client Library
        ... i.e. post event to handle callback later
    }

    @endcode

    Below is an example of retrieving a record from a search handle retrieved from the SSM.

    @code

    void ExampleComponentGetSearchResults(SSM_API_Search_Hdl searchHdl,SSM_API_Search_NResults nResults)
    {
        uint32_t i = 0;
        SSM_ComponentRecord_Hdl resultHdl;
        uint8_t componentAddress[SSM_API_ComponentRecord_MAX_ADDRESS_LENGTH];

        for(i = 0; i < nResults; i++)
        {
            SSM_API_Search_GetResult(searchHdl, i, &resultHdl);
            SSM_API_ComponentRecord(resultHdl, componentAddress);
            printf("Found a FooBar at address %s\n", componentAddress);
        }
        SSM_API_Search_Delete(searchHdl);
    }
    @endcode
*/

/** @addtogroup SSM_API_SEARCH
    @{
*/


/** @brief Handle to a search object. */
typedef uint32_t SSM_API_Search_Hdl;

/** @brief Number of results Returned. */
typedef uint32_t SSM_API_Search_NResults;



/** @brief Callback function called when search results are available {ASYNC}
    @param[in] searchHdl   Handle to a search object containing the search results.
    @param[out] nResults   Number of component records found for search.

    Callback function called when search results are available.
*/
typedef void (*SSM_API_Search_ResultsCb) (SSM_API_Search_Hdl searchHdl,SSM_API_Search_NResults nResults);



/** @brief Get search results based on a search specification.
    @param[out] searchHdl  Handle to use when retrieving search results {HANDLE}
    @param[in] searchCriteriaHdl  Handle to a search criteria object defining the components to search for.
    @param[in] searchResultsCb  Pointer to function that will be called when results are available.
    @retval #SSM_STATUS_OK
    @retval #SSM_STATUS_INAVLID_HANDLE_ERROR
    @retval #SSM_STATUS_FATAL_MALLOC_FAILURE
    @retval #SSM_STATUS_MALLOC_ERROR
    @retval #SSM_STATUS_BAD_MSG_SETUP_ERROR
    @retval #SSM_STATUS_MSG_SEND_ERROR
    @retval #SSM_STATUS_MSG_BUFF_DEALLOCATION_ERROR
    @pre Search criteria created.
    @post

    Get search results based on a search specification.  The search criteria object is no longer required once
    this function returns and may be deleted.

    Reasons for failure:

    -# Failure to obtain search criteria from handle provided.
    -# Failure to allocate memory for record structure.
    -# Failure to create new handle for record.
    -# Failure to create message.
    -# Failure to send message toserver.

    Possible solutions to failures:

    -# Ensure a valid search criteria handle is provided.

    This is a BLOCKING method.
*/
SYSTEM_STATUS SSM_API_Search_Create(SSM_API_Search_Hdl* searchHdl,
                                    SSM_API_SearchCriteria_Hdl searchCriteriaHdl,
                                    SSM_API_Search_ResultsCb searchResultsCb);




/** @brief Get a component record from the results list.
    @param[in] searchHdl  Handle to the results returned by SSM_API_SearchComponents.
    @param[in] elem  Element in the results to retrieve.  Should be between 0 and (nbResults - 1) where nbResults was returned by SSM_API_GetNbResults.
    @param[out] recordHdl  Handle to component record at the position in the results specified by element.
    @retval #SSM_STATUS_OK
    @retval #SSM_STATUS_INAVLID_HANDLE_ERROR
    @retval #SSM_STATUS_BAD_PARAMETER_WARNING
    @retval #SSM_STATUS_ERROR
    @retval #SSM_STATUS_FATAL
    @pre Search criteria created.
    @post

    Reasons for failure:

    -# Failure to lock/unlock handle.


    Possible solutions to failures:

    -# Ensure a valid search criteria handle is provided.

    This is a BLOCKING method.

*/
SYSTEM_STATUS SSM_API_Search_GetResult(SSM_API_Search_Hdl searchHdl,
                                       uint32_t elem,
                                       SSM_API_ComponentRecord_Hdl* recordHdl);



/** @brief Delete a search.
    @param[in] searchHdl Handle to the search object to delete.
    @retval #SSM_STATUS_OK
    @retval #SSM_STATUS_INAVLID_HANDLE_ERROR
    @retval #SSM_STATUS_FATAL_MALLOC_FAILURE
    @pre Search structure have been created.
    @post Resources associated with search structure released.


    Delete a search.  This frees all resources associated with it.

    Reasons for failure:

    -# Failure to lock/unlock handle.
    -# Failure to free resources.

    Possible solutions to failures:

    -# Ensure a valid search criteria handle is provided.

    This is a BLOCKING method.
*/
SYSTEM_STATUS SSM_API_Search_Delete(SSM_API_Search_Hdl searchHdl);




/** @}
  * End of group SSM_API_SEARCH belonging
  */


/** @}
  * End of group SSM_API belonging
  */

/** @endcond PUBLIC_API */

#ifdef __cplusplus
}
#endif

#endif

