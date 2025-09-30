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

    Description:
    This module provides all the functions necessary for searching the 
    database.


    Change History
    
    Date        Author      Description
    03/03/06    A. Bolt     Initial File

*************************************************************************/

#ifndef SSM_SERVER_SEARCH_H
#define SSM_SERVER_SEARCH_H

#include <stdint.h>

/** @defgroup SSM_Search SSM Search Management
  * @ingroup SSM_PrivateDefinitions
  * This module contains definitions and interfaces private to the SSM search component
  */

/** @addtogroup SSM_Search
  * The following component interface belongs to group SSM_GROUP and is private to the SSM code
  *  @{
  */

/* ######################################## LOCAL FUNCTIONS ########################## */

/** @brief Search database for iven search criteria
 * @param[in] searchHandle Search handle
 * @param[in] searchCriteria Search Criteria
 * @param[in] connectionHandle IPC Connection Handle
 *
 * Search the database for component records that match the given search criteria
 */
SYSTEM_STATUS SSM_SERVER_SearchDatabase(SSM_Search_Hdl searchHandle, 
                                        const SSM_SEARCH_CRITERIA_STRUCT * searchCriteria,
                                        IPC_ConnectionHandle connectionHandle);

/** @} 
  * End of SSM group belonging
  */

#endif /* SSM_SERVER_SEARCH_H */
