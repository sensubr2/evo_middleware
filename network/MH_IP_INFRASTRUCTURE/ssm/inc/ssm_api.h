/*
    Copyright (c) NDS Limited 2005

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material..
*/


#ifndef SSM_API_H
#define SSM_API_H

#include "system_common.h"
#include "evolution_common.h"
#include "ssm_common.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @cond PUBLIC_API */

/**
@if STANDALONE_ICD
@mainpage SSM_API ICD Main Page
@par Darwin System Resource Management Components
- @ref SSM_API
@endif
*/


/** @defgroup SSM_API SSM API interface

    @brief
    The SSM allows components to look up addresses of other components on the local box and on the network so
    that they can communicate with each other. This is facilitated by a table containing one record per component.
    This document describes the API interface to SSM, allowing records in the SSM component table to
    be queried and updated.

    This interface shall be used to update and query the system service manager's table of component records.

    Three classes are defined by this interface:

    The SearchCriteria class enables the specification of criteria on which to search the component record table.
    The Search class enables the specification of a search and iteration over the search results.  The
    ComponentRecord class enables the access and modification of component records.

    A component record stores the following information about a component:

    * Name;
    * addresses for IPC;
    * private data.
    @{

*/


/** @brief Initialise the SSM client.
   @retval #SSM_STATUS_OK
   @retval #SSM_STATUS_FATAL_INIT_FAILURE
   @retval #SSM_STATUS_MALLOC_ERROR
   @retval #SSM_STATUS_IPC_CREATE_FAILURE
   @retval #SSM_STATUS_MSG_SEND_ERROR
   @pre
   @post SSM memory pool initialised along with IPC client.

   Initialise diag, memman, IPC and systemutil interfaces and also create SSM_client memory pool.

    Reasons for failure:

    -# Failure to initialise DIAG API.
    -# Failure to initialise MEMMAN API.
    -# Failure to allocate SYSTEMUTIL resources.
    -# Failure to initialise IPC client.

    Possible solutions to failures:

    -# Ensure current *.cfg files are present for each component.

   This is a NON-BLOCKING method.

*/
SYSTEM_STATUS SSM_API_Init(void);



/**@brief Terminate the SSM client.
   @retval #SSM_STATUS_OK
   @retval #SSM_STATUS_FATAL_TERM_FAILURE
   @pre  SSM client has been initialised.
   @post SSM memory pool terminated along with IPC client.

   Initialise diag, memman, IPC and systemutil interfaces and also create SSM_client memory pool.

   Reasons for failure:

    -# Failed to cleanup SYSTEMUTIL resources.
    -# Failed to close IPC client.

    Possible solutions to failures:

    -# Ensure SSM Client has been initialised.

    This is a BLOCKING method.

*/
SYSTEM_STATUS SSM_API_Term(void);


/** @}
  */

/** @endcond PUBLIC_API */

#ifdef __cplusplus
}
#endif

#endif /* SSM_API_H */


