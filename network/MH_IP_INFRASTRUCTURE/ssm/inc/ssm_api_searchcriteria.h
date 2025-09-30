/*
    Copyright (c) NDS Limited 2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

    Description:    This file contains the functional necessary to support
                    the SSM Search Criteria Interface


    Change History

    Date        Author      Description
    01/03/06    A. Bolt     Initial File
*/


#ifndef SSM_API_SEARCHCRITERIA_H
#define SSM_API_SEARCHCRITERIA_H


/** @addtogroup SSM_API
    @{
*/


/** @defgroup SSM_API_SEARCH_CRITERIA SSM API SearchCriteria class

    This class allows the specification of search criteria to be used in the creation of searches.
*/


/** @addtogroup SSM_API_SEARCH_CRITERIA
    @{
*/


#include "ssm_api.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Handle to a search criteria object. */
typedef uint32_t SSM_API_SearchCriteria_Hdl;
#define SSM_SEARCH_CRITERIA_HDL_INITIALISER (0xFFFFFFFFU) /*!< @brief Initialiser for #SSM_API_SearchCriteria_Hdl */


/** @brief Create a new search criteria object.
    @param[out] searchCriteriaHdl  Handle to the new search criteria object {HANDLE}
    @return SSM_STATUS_OK
    @return SSM_STATUS_FATAL
    @return SSM_STATUS_MALLOC_ERROR
    @pre Component record data must already be created and set.
    @post

    Creates a new search criteria object for use in specifying a search.  By default this search criteria will specify all components with
    no filtering by state or proximity.

    Reasons for failure:

    -# Failure to create new handle for search criteria.
    -# Failure to allocate sufficient memory for search structure.

    Possible solutions to failures:

    -# Ensure SSM is in a active state.
    -# Ensure correct SSM.cfg is in use.

    This is a BLOCKING method.

    @sa SSM_API_Search_Create
*/
SYSTEM_STATUS SSM_API_SearchCriteria_Create(SSM_API_SearchCriteria_Hdl* searchCriteriaHdl);



/** @brief Set the component name to search for.
    @param[in] searchCriteriaHdl  Handle to the search criteria object.
    @param[in] name  Null terminated string representing the component name to search for {SIZENULL SIZECONST(256)}
    @return SSM_STATUS_OK
    @return SSM_STATUS_INAVLID_HANDLE_ERROR
    @return SSM_STATUS_MALLOC_ERROR
    @return SSM_STATUS_BAD_PARAMETER_WARNING
    @pre Search criteria structure created.
    @post


    Set the component name to search for.  This will narrow down the search to return details of only components with the
    name specified.

    Reasons for failure:

    -# Failure to obtain search criteria from handle provided.
    -# Failure to allocate memory from pool for new name.

    Possible solutions to failures:

    -# Ensure a valid search handle is provided.
    -# Ensure correct SSM.cfg is in use.

    This is a BLOCKING method.
*/

SYSTEM_STATUS SSM_API_SearchCriteria_SetComponentName(SSM_API_SearchCriteria_Hdl searchCriteriaHdl,
                                                      const uint8_t* name);


/** @brief Delete a search criteria object.
    @param[in] searchCriteriaHdl  Handle to the search criteria object.
    @return SSM_STATUS_OK
    @return SSM_STATUS_BAD_PARAMETER_WARNING
    @pre A Search criteria structure has been created.
    @post Resources associated with search object released.

    Delete a search criteria object and free resources associated with it.

    Reasons for failure:

    -# Failure to obtain search criteria from handle provided.
    -# Failure to remove structure.

    Possible solutions to failures:

    -# Ensure a valid search handle is provided.

    This is a BLOCKING method.
*/
SYSTEM_STATUS SSM_API_SearchCriteria_Delete(SSM_API_SearchCriteria_Hdl searchCriteriaHdl);




/** @}
  * End of group SSM_API_SEARCH_CRITERIA belonging
  */


/** @}
  * End of group SSM_API belonging
  */

#ifdef __cplusplus
}
#endif

#endif /* SSM_API_SEARCHCRITERIA_H */


