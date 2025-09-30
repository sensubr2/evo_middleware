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

    Description:    This file contains the functional necessary to support
                    the SSM Search Criteria Interface


    Change History

    Date        Author      Description
    01/03/06    A. Bolt     Initial File
    04/04/06    N. Garbett  Added Mem protection
    03/05/06    Y. Pasquali Added the memory pool usage

*************************************************************************/

#include <stdlib.h>
#include <stdint.h> /* need stdint.h for definition of uint8_t, uint16_t, uint32_t... */
#include <string.h>
#include <pthread.h>
#include "ssm_api.h"
#include "ssm_CommonPrivateHeader.h"
#include "ssm_api_componentrecord.h"
#include "ssm_api_searchcriteria.h"
#include "ssm_api_search.h"
#include "diag_log.h"
#include <ssm_client.h>
#include <ssm_mem.h>
#include "memman_api.h"
#include "ssm_debug.h"

#ifdef SSM_MEMWATCH
#include "memwatch.h"
#include "memwatch_memman_fake.h"
#endif


/*madhu*/
//#include "ipc_diag.h"


/* ########################## GLOBAL DECLARATION ######################################### */



/* ########################## LOCAL FUNCTIONS ################################################### */
SSM_PRIVATE SYSTEM_STATUS DeleteSearchCriteriaElement(SSM_SEARCH_CRITERIA_STRUCT * searchCriteriaPtr);

/** @brief Delete search criteria element
  * @param[in] searchCriteriaPtr Pointer of search criteria element
  * @return SSM_STATUS_OK or SSM_STATUS_ERROR
  */
SSM_PRIVATE SYSTEM_STATUS DeleteSearchCriteriaElement(SSM_SEARCH_CRITERIA_STRUCT * searchCriteriaPtr)
{
    SYSTEM_STATUS status = SSM_STATUS_OK;

    SSM_CLIENT_DBG_FN_ENTRY(("DeleteSearchCriteriaElement"));

    if (searchCriteriaPtr == NULL)
    {
        SSM_CLIENT_DBG_ERROR(("Bad news, INVALID argument"));
        status = SSM_STATUS_BAD_PARAMETER_WARNING;
    }
    else
    {
        /* free search criteria data block */
        if (searchCriteriaPtr->SSM_NamePtr != NULL)
        {
            if(MEMMAN_API_STATUS_OK != MEMMAN_API_FreeStaticP(gpSSM_CLIENT_MemoryPoolHandle, searchCriteriaPtr->SSM_NamePtr))
            {
                SSM_CLIENT_DBG_ERROR(("Error in MEMMAN_API_FreeStaticP"));
                status = SSM_STATUS_FATAL_MALLOC_FAILURE;
            }
        }

        /* delete this entry */
        memset(searchCriteriaPtr, 0, sizeof(SSM_SEARCH_CRITERIA_STRUCT));
        if(MEMMAN_API_STATUS_OK != MEMMAN_API_FreeStaticP(gpSSM_CLIENT_MemoryPoolHandle, searchCriteriaPtr))
        {
            SSM_CLIENT_DBG_ERROR(("Error in MEMMAN_API_FreeStaticP"));
            status = SSM_STATUS_FATAL_MALLOC_FAILURE;
        }
    }

    SSM_CLIENT_DBG_FN_EXIT(status);

    return status;
}

/* ########################## PRIVATE FUNCTIONS ############################################### */

/** @brief Get search criteria handle in list
  * @param[in] handle Handle to look up in list
  * @return SSM_SEARCHCRITERIA_ELEMENT Pointer to search criteria element
  */
SSM_SEARCH_CRITERIA_STRUCT * SSM_CLIENT_GetSearchCriteriaByHandle(SSM_API_SearchCriteria_Hdl handle)
{
    SSM_SEARCH_CRITERIA_STRUCT * pSearchCriteriaStruct;

    SSM_CLIENT_DBG_FN_ENTRY(("SSM_CLIENT_GetSearchCriteriaByHandle"));

    SSM_CLIENT_DBG_PARAMS(("handle=0x%X", handle));

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_LockHandle(handle,(void**)&pSearchCriteriaStruct))
    {
        SSM_CLIENT_DBG_ERROR(("SSM_CLIENT_GetSearchCriteriaByHandle: Failed to lock handle using SYSTEMUTIL_HDL_LockHandle()!"));
    }
    else
    {
        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_UnlockHandle(handle))
        {
             SSM_CLIENT_DBG_ERROR(("SSM_CLIENT_GetSearchCriteriaByHandle: Failed to unlock handle using SYSTEMUTIL_HDL_UnlockHandle()!"));
        }
    }

    SSM_CLIENT_DBG_FN_EXIT((pSearchCriteriaStruct));

    return pSearchCriteriaStruct;
}

/* ########################## SEARCH CRITERIA API ############################################### */

/** @cond PUBLIC_API */

/** @brief Create a new search criteria object.
    @param[out] searchCriteriaHdl  Handle to the new search criteria object {HANDLE}
    @return SSM_STATUS_OK
    @return SSM_STATUS_FATAL
    @return SSM_STATUS_MALLOC_ERROR
    @pre Component record data must already be created and set.
    @post Creates a new search criteria object for use in specifying a search.

    Reasons for failure:

    1. Failure to create new handle for search criteria.
    2. Failure to allocate sufficient memory for search structure.

    Possible solutions to failures:

    1. Ensure SSM is in a active state.
    2. Ensure corrent SSM.cfg is in use.

    This is a BLOCKING method.

    @sa SSM_API_Search_Create
*/
SYSTEM_STATUS SSM_API_SearchCriteria_Create(SSM_API_SearchCriteria_Hdl* searchCriteriaHdl)
{
    SYSTEM_STATUS status = SSM_STATUS_OK;
    SSM_SEARCH_CRITERIA_STRUCT * pSearchCriteria;
    SYSTEMUTIL_HDL_Handle_t systemutil_handle  = 0U;

    SSM_CLIENT_DBG_FN_ENTRY(("SSM_API_SearchCriteria_Create"));

    SSM_CLIENT_DBG_PARAMS(("searchCriteriaHdl=0x%p", searchCriteriaHdl));

    SSM_CLIENT_LockMutex();

    /* malloc a block of memory for the search criteria data block and init to unused */
    pSearchCriteria = (SSM_SEARCH_CRITERIA_STRUCT*)SSM_malloc(sizeof(SSM_SEARCH_CRITERIA_STRUCT));
    if (pSearchCriteria != NULL)
    {
        pSearchCriteria->SSM_NamePtr = NULL;
        pSearchCriteria->SSM_NameLength = 0U;
        pSearchCriteria->SSM_SearchOnName = false;

        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Create(g_SSM_client_id,pSearchCriteria, &systemutil_handle))
        {
           SSM_CLIENT_DBG_ERROR(("SSM_API_Search_Create: Failed to create new Handle using SYSTEMUTIL_HDL_Create()!"));
           status = SSM_STATUS_FATAL;
        }
        else
        {
            /* put handle in search criteria block */
            pSearchCriteria->SSM_SearchCriteriaHandle = systemutil_handle;


            /* return search criteria handle */
            *searchCriteriaHdl = pSearchCriteria->SSM_SearchCriteriaHandle;
        }

    }
    else
    {
        *searchCriteriaHdl = (SSM_API_SearchCriteria_Hdl) 0U;
        status = SSM_STATUS_MALLOC_ERROR;
    }

    SSM_CLIENT_UnlockMutex();

    SSM_CLIENT_DBG_RETURN(("searchCriteriaHdl = 0x%X",
                           (*searchCriteriaHdl == (SSM_API_SearchCriteria_Hdl) NULL) ? 0U : *searchCriteriaHdl));
    SSM_CLIENT_DBG_FN_EXIT(status);

    return status;
}
/** @endcond */

/** @cond PUBLIC_API */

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

    1. Failure to obtain search criteria from handle provided.
    2. Failure to allocate memory from pool for new name.

    Possible solutions to failures:

    1. Ensure a valid search handle is provided.
    2. Ensure corrent SSM.cfg is in use.

    This is a BLOCKING method.
*/
SYSTEM_STATUS SSM_API_SearchCriteria_SetComponentName(SSM_API_SearchCriteria_Hdl searchCriteriaHdl,
                                                      const uint8_t* name)
{
    SYSTEM_STATUS status = SSM_STATUS_OK;
    SSM_SEARCH_CRITERIA_STRUCT * pSearchCriteria;
    size_t nameLength;
    bool bufferReady = false;

    SSM_CLIENT_DBG_FN_ENTRY(("SSM_API_SearchCriteria_SetComponentName"));

    SSM_CLIENT_DBG_PARAMS(("searchCriteriaHdl=0x%X, name=0x%p", searchCriteriaHdl, name));

    SSM_CLIENT_LockMutex();

    /* check arguments */
    if (name != NULL)
    {
        SSM_CLIENT_DBG_INFO(("name = %s, size = %d", (char *)name, strlen((char *)name)));
        if ((pSearchCriteria = SSM_CLIENT_GetSearchCriteriaByHandle(searchCriteriaHdl)) != NULL)
        {
            SSM_CLIENT_DBG_INFO(("pSearchCriteria->SSM_NamePtr = %p", pSearchCriteria->SSM_NamePtr));

            /* calc name length, string + null terminator */
            nameLength = strlen((char *)name) + 1U;

            /* check name length is in valid range */
            if (nameLength <= SSM_API_ComponentRecord_MAX_NAME_LENGTH)
            {
                /* if this search criteria is already in use, re-use using realloc */
                if (pSearchCriteria->SSM_NamePtr != NULL)
                {
                    /* free and then re-malloc */
                    if(MEMMAN_API_STATUS_OK != MEMMAN_API_FreeStaticP(gpSSM_CLIENT_MemoryPoolHandle, pSearchCriteria->SSM_NamePtr))
                    {
                        SSM_CLIENT_DBG_ERROR(("Error in MEMMAN_API_FreeStaticP"));
                    }
                }

                if ((pSearchCriteria->SSM_NamePtr = (uint8_t*)MEMMAN_API_CallocStaticP(gpSSM_CLIENT_MemoryPoolHandle, 1U, (uint32_t)nameLength)) != NULL)
                {
                    bufferReady = true;
                }
                else
                {
                    status = SSM_STATUS_MALLOC_ERROR;
                }

                /* if buffer is ready */
                if (bufferReady == true)
                {
                    memcpy(pSearchCriteria->SSM_NamePtr, name, nameLength);
                    pSearchCriteria->SSM_NameLength = (uint16_t)nameLength;
                    pSearchCriteria->SSM_SearchOnName = true;
                    status = SSM_STATUS_OK;
                    SSM_CLIENT_DBG_INFO(("added component name %s ok",
                             pSearchCriteria->SSM_NamePtr));
                }
            }
            else
            {
                status = SSM_STATUS_BAD_PARAMETER_WARNING;
            }
        }
        else
        {
            status = SSM_STATUS_INAVLID_HANDLE_ERROR;
            SSM_CLIENT_DBG_INFO(("failed to find search criteria handle %lu in list",
                     searchCriteriaHdl));
        }
    }
    else
    {
        status = SSM_STATUS_BAD_PARAMETER_WARNING;
    }

    SSM_CLIENT_UnlockMutex();

    SSM_CLIENT_DBG_FN_EXIT(status);

    return status;
}
/** @endcond */


/** @cond PUBLIC_API */
/** @brief Delete a search criteria object.
    @param[in] searchCriteriaHdl  Handle to the search criteria object.
    @return SSM_STATUS_OK
    @return SSM_STATUS_BAD_PARAMETER_WARNING
    @pre A Search criteria structure has been created.
    @post Resources associated with search object released.

    Delete a search criteria object and free resources associated with it.

    Reasons for failure:

    1. Failure to obtain search criteria from handle provided.
    2. Failure to remove structure.

    Possible solutions to failures:

    1. Ensure a valid search handle is provided.

    This is a BLOCKING method.
*/
SYSTEM_STATUS SSM_API_SearchCriteria_Delete(SSM_API_SearchCriteria_Hdl searchCriteriaHdl)
{
    SYSTEM_STATUS status = SSM_STATUS_OK;
    SSM_SEARCH_CRITERIA_STRUCT * pSearchCriteria;

    SSM_CLIENT_DBG_FN_ENTRY(("SSM_API_SearchCriteria_Delete"));

    SSM_CLIENT_DBG_PARAMS(("searchCriteriaHdl=0x%X", searchCriteriaHdl));

    SSM_CLIENT_LockMutex();

    /* find search criteria handle */
    if ((pSearchCriteria = SSM_CLIENT_GetSearchCriteriaByHandle(searchCriteriaHdl)) == NULL)
    {
         SSM_CLIENT_DBG_ERROR(("Failed to destroy handle in SYSTEMUTIL_HDL_Destroy"));
         status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Destroy(searchCriteriaHdl))
    {
        SSM_CLIENT_DBG_ERROR(("Failed to destroy handle in SYSTEMUTIL_HDL_Destroy"));
        status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    else if(DeleteSearchCriteriaElement(pSearchCriteria) == SSM_STATUS_OK)
    {
        SSM_CLIENT_DBG_INFO(("deleted search criteria handle %lu", searchCriteriaHdl));
    }
    else
    {
        status = SSM_STATUS_BAD_PARAMETER_WARNING;
    }

    SSM_CLIENT_UnlockMutex();

    SSM_CLIENT_DBG_FN_EXIT(status);

    return status;
}
/** @endcond */


