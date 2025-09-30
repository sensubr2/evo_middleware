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


    Change History

    Date        Author      Description
    02/03/06    N. Garbett  Initial File
    12/04/06    N. Garbett  Code Review changes
    03/05/06    Y. Pasquali Added the memory pool usage

*************************************************************************/

/**
 * @mainpage SSM - System Service Manager
 *
 * SSM Private Header File
 *
 * SSM maintains a table of components available on this box and on boxes on the
 * network.  It can be queried for components' IPC addresses and other
 * details. This function defines the private data types and Functional
 * prototypes used by the SSM component
 *
 * @author  Nigel Garbett
 * @version 1.0.0 Draft A
 * @date    2nd March 2006
 *
 */
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>

#include "ssm_CommonPrivateHeader.h"
//#include "sysinit_common.h"
#include "ssm_common.h"
#include "ipc_server.h"
#include <ssm_server.h>
#include "ssm_server_search.h"
#include "ssm_api_componentrecord.h"
#include "ssm_tlv.h"
#include "memman_api.h"
#include "diag_log.h"
#include "ssm_debug.h"

#ifdef SSM_MEMWATCH
#include "memwatch.h"
#include "memwatch_memman_fake.h"
#endif

/* @brief Global SSM_SERVER memory pool handle pointer */
extern MEMMAN_API_MemoryPoolHandle *gpSSM_SERVER_MemoryPoolHandle;

/* uncomment to use test function to display records */
/* #ifdef SSM_SERVER_TESTING */

/* STATICS */

/* Once created a record is moved from the Update Table list to the Component
   Table list by the Update command. If the record already exists on the
   Component Table list then the updated fields are copied from the Update
   Table list into the corresponding fields in the record on the Component
   Table. */

/* Pointer to linked list of Component Records in use */
static SSM_SVR_PRIVATE_RECORD_STRUCT* staticComponentTablePtr = NULL;


/******************************************************************************


                            PRIVATE FUNCTIONS


******************************************************************************/


/*****************************************************************************/

/** @brief Get the address of the component table head pointer
  * @param[out] componentTablePtrPtr The address of the head is returned through this
  * @return SSM_STATUS_OK if record is found else return SSM_STATUS_NO_DATA_WARNING
  *
  */

/*****************************************************************************/
SYSTEM_STATUS SSM_GetComponentTable(SSM_SVR_PRIVATE_RECORD_STRUCT** componentTablePtrPtr)
{
    SYSTEM_STATUS  status = SSM_STATUS_OK;
    SSM_SERVER_DBG_FN_ENTRY(("SSM_GetComponentTable"));
    DIAG_LOG_PARAMS(g_DiagServerSegId,("componentTablePtrPtr =0x%p",componentTablePtrPtr));

    if(componentTablePtrPtr != NULL)
    {
        /* Return Pointer to first record in Component Table */
        *componentTablePtrPtr = staticComponentTablePtr;
    }
    else
    {
        /* Indicate no data error */
        status = SSM_STATUS_NO_DATA_WARNING;
    }

    SSM_SERVER_DBG_FN_EXIT(status);

    return status;
}



/*****************************************************************************/


/** @brief Get the next record in the record list
  * @param[in, out] currentRecordPtr pointer to the current record
  * @return pointer to next record or NUL if there is not another record
  *
  */

/*****************************************************************************/
SSM_SVR_PRIVATE_RECORD_STRUCT*  SSM_GetNextRecord(const SSM_SVR_PRIVATE_RECORD_STRUCT* currentRecordPtr)
{
    SSM_SVR_PRIVATE_RECORD_STRUCT* nextRecordPtr = NULL;
    SSM_SERVER_DBG_FN_ENTRY(("SSM_GetNextRecord"));
    DIAG_LOG_PARAMS(g_DiagServerSegId,("currentRecordPtr=0x%p", currentRecordPtr));

    /* Check pointer to see if it is not end of table */
    if (currentRecordPtr != NULL)
    {
        nextRecordPtr = currentRecordPtr->SSM_SVR_NextRecordPtr;
    }

    SSM_SERVER_DBG_RETURN(("nextRecordPtr = 0x%X", nextRecordPtr));
    SSM_SERVER_DBG_FN_EXIT(0);

    return nextRecordPtr;
}

/******************************************************************************/
/*                                                                            */
/*                                                                            */
/*  SSM_RemoveRecord                                                          */
/*                                                                            */
/** @brief Remove the record with the specified handle from the server list
  * @param[in] recordHandle the handle of the record of find
  * @param[in] recordPtr Pointer to the record if found
  * @return SSM_STATUS_OK if record is found else return SSM_STATUS_NO_DATA_WARNING
  *
  */
/*                                                                            */
/*                                                                            */
SYSTEM_STATUS SSM_RemoveRecord(SSM_ComponentRecord_Hdl recordHandle)
{
    bool                           handleFound = false;
    SYSTEM_STATUS                  status = SSM_STATUS_NO_DATA_WARNING;
    SSM_SVR_PRIVATE_RECORD_STRUCT* pCurrentRecordPtr = staticComponentTablePtr;
    SSM_SVR_PRIVATE_RECORD_STRUCT* pLastRecordPtr = NULL;

    SSM_SERVER_DBG_FN_ENTRY(("SSM_RemoveRecord"));
    DIAG_LOG_PARAMS(g_DiagServerSegId,("recordHandle=0x%X",recordHandle));

    if(staticComponentTablePtr == NULL)
    {
        /* No list so don't look for record */
    }
    /* Check the first record in list */
    else if (staticComponentTablePtr->SSM_SVR_SystemRecordHandle == recordHandle)
    {
        /* List head matches so remove list head */
        staticComponentTablePtr = pCurrentRecordPtr->SSM_SVR_NextRecordPtr;
        handleFound = true;
        status = SSM_STATUS_OK;
    }
    else
    {
        bool exitLoop = false;
        /* Setup pointers for search*/
        pLastRecordPtr = staticComponentTablePtr;
        pCurrentRecordPtr = pCurrentRecordPtr->SSM_SVR_NextRecordPtr;

        status = SSM_STATUS_NO_DATA_WARNING;

        /*Search down the list for the record match*/
        while((pCurrentRecordPtr != NULL) && (exitLoop == false))
        {

            /* If passed bigger then record is not in the ordered list */
            if(pCurrentRecordPtr->SSM_SVR_SystemRecordHandle > recordHandle)
            {
                SSM_SERVER_DBG_INFO(("record 0x%X not found in list",recordHandle));
                exitLoop = true;
            }
            /*Found record in list? */
            else if(pCurrentRecordPtr->SSM_SVR_SystemRecordHandle == recordHandle)
            {
                /* uncouple record from list */
                pLastRecordPtr->SSM_SVR_NextRecordPtr = pCurrentRecordPtr->SSM_SVR_NextRecordPtr;
                handleFound = true;
                status = SSM_STATUS_OK;
                exitLoop = true;
            }
            else
            {
                /* Lets try the next one */
                pLastRecordPtr = pCurrentRecordPtr;
                pCurrentRecordPtr = pCurrentRecordPtr->SSM_SVR_NextRecordPtr;
            }
        }
    }

    /* If record found then free it */
    if ((handleFound == true) && (pCurrentRecordPtr != NULL))
    {
        /* Free name, IPc Addr & Private Data strings if they exist */
        if(pCurrentRecordPtr->SSM_SVR_RecordNamePtr != NULL)
        {
            if(MEMMAN_API_STATUS_OK != MEMMAN_API_FreeStaticP(gpSSM_SERVER_MemoryPoolHandle,
                                                              pCurrentRecordPtr->SSM_SVR_RecordNamePtr))
            {
                SSM_SERVER_DBG_ERROR(("Error in MEMMAN_API_FreeStaticP"));
                status = SSM_STATUS_FATAL_MALLOC_FAILURE;
            }
        }

        if(pCurrentRecordPtr->SSM_SVR_IpcAddrPtr != NULL)
        {
            if(MEMMAN_API_STATUS_OK != MEMMAN_API_FreeStaticP(gpSSM_SERVER_MemoryPoolHandle,
                                                              pCurrentRecordPtr->SSM_SVR_IpcAddrPtr))
            {
                SSM_SERVER_DBG_ERROR(("Error in MEMMAN_API_FreeStaticP"));
                status = SSM_STATUS_FATAL_MALLOC_FAILURE;
            }
        }

        if(pCurrentRecordPtr->SSM_SVR_PrivateDataPtr != NULL)
        {
            if(MEMMAN_API_STATUS_OK != MEMMAN_API_FreeStaticP(gpSSM_SERVER_MemoryPoolHandle,
                                                              pCurrentRecordPtr->SSM_SVR_PrivateDataPtr))
            {
                SSM_SERVER_DBG_ERROR(("Error in MEMMAN_API_FreeStaticP"));
                status = SSM_STATUS_FATAL_MALLOC_FAILURE;
            }
        }

        if(MEMMAN_API_STATUS_OK != MEMMAN_API_FreeStaticP(gpSSM_SERVER_MemoryPoolHandle,
                                                          pCurrentRecordPtr))
        {
                SSM_SERVER_DBG_ERROR(("Error in MEMMAN_API_FreeStaticP"));
                status = SSM_STATUS_FATAL_MALLOC_FAILURE;
        }

    }

    SSM_SERVER_DBG_FN_EXIT(status);

    return status;
}




/** @brief Insert the record in the correct position if not already present and return the pointer to the record
  * @param[in] recordHandle the handle of the record of find
  * @param[out] recordPtr Pointer to the record if found
  * @param[out] newRecord True if this is a new record, else false
  * @return SSM_STATUS_OK if record is found else return SSM_STATUS_NO_DATA_WARNING
  *
  */
/*                                                                            */
SYSTEM_STATUS SSM_InsertRecord(SSM_ComponentRecord_Hdl recordHandle,
                               SSM_SVR_PRIVATE_RECORD_STRUCT** recordPtr,
                               bool * newRecord)
{

    SYSTEM_STATUS   status = SSM_STATUS_OK;
    SSM_SVR_PRIVATE_RECORD_STRUCT** ppCurrentRecordPtr = NULL;
    SSM_SVR_PRIVATE_RECORD_STRUCT* pNewRecordPtr     = NULL;
    bool searchFinished = false;

    SSM_SERVER_DBG_FN_ENTRY(("SSM_InsertRecord"));
    DIAG_LOG_PARAMS(g_DiagServerSegId,("recordHandle=0x%X, recordPtr=0x%p, newRecord=0x%p",recordHandle, recordPtr,newRecord));

    *newRecord = true;
    ppCurrentRecordPtr = &staticComponentTablePtr;

    while ((*ppCurrentRecordPtr != NULL) && (searchFinished == false))
    {
        if ((*ppCurrentRecordPtr)->SSM_SVR_SystemRecordHandle == recordHandle)
        {
            /* Got record so just return */
            *recordPtr = *ppCurrentRecordPtr;
            *newRecord = false;
            searchFinished = true;
        }
        else if ((*ppCurrentRecordPtr)->SSM_SVR_SystemRecordHandle > recordHandle)
        {
            /* WE HAVE TO INSERT BEFORE THIS POSITION... */
            searchFinished = true;
        }
        else
        {
            /* update the pointer pointer with the address of the NEXT */
            ppCurrentRecordPtr = &((*ppCurrentRecordPtr)->SSM_SVR_NextRecordPtr);
        }
    }

    if(*newRecord == true)
    {
        /* Create new record */
        pNewRecordPtr = MEMMAN_API_CallocStaticP(gpSSM_SERVER_MemoryPoolHandle, 1U, sizeof(SSM_SVR_PRIVATE_RECORD_STRUCT));
        if(pNewRecordPtr == NULL)
        {
            SSM_SERVER_DBG_ERROR(("error in MEMMAN_API_AllocStaticP"));
            status = SSM_STATUS_MALLOC_ERROR;
        }
        else
        {
            /* Initialise record */
            pNewRecordPtr->SSM_SVR_SystemRecordHandle = recordHandle;
            pNewRecordPtr->SSM_SVR_RecordNamePtr = NULL;
            pNewRecordPtr->SSM_SVR_IpcAddrPtr = NULL;
            pNewRecordPtr->SSM_SVR_PrivateDataPtr = NULL;
            pNewRecordPtr->SSM_SVR_PrivateDataLength = 0U;

            /* Update the pointers */
            pNewRecordPtr->SSM_SVR_NextRecordPtr = *ppCurrentRecordPtr;
            *ppCurrentRecordPtr = pNewRecordPtr;

            *recordPtr = *ppCurrentRecordPtr;
        }
    }

    SSM_SERVER_DBG_FN_EXIT(status);

    return status;

}


/******************************************************************************/
/*                                                                            */
/*                                                                            */
/*  SSM_DoesComponentNameExist                                                */
/*                                                                            */
/** @brief Find the record with the specified handle
  * @param[in] recordHandle the handle of the record of find
  * @param[in] recordPtr Pointer to the record if found
  * @return SSM_STATUS_OK if record name exists. If iit does not exist
            return SSM_STATUS_NO_DATA_WARNING. If the handle does not match return
            SSM_STATUS_INAVLID_HANDLE_ERROR
  *
  */
/*                                                                            */
/******************************************************************************/
SYSTEM_STATUS SSM_StoreRecordName( SSM_ComponentRecord_Hdl recordHandle, SSM_SVR_PRIVATE_RECORD_STRUCT* componentRecordPtr, uint16_t length, uint8_t * namePtr)
{
    uint8_t *       pRecordNamePtr;
    size_t          dataLength = length;
    SYSTEM_STATUS   status;
    SSM_TLV_STRUCT  tlvStruct;

    SSM_SERVER_DBG_FN_ENTRY(("SSM_StoreRecordName"));
    DIAG_LOG_PARAMS(g_DiagServerSegId,("recordHandle=0x%X, componentRecordPtr=0x%p, length=0x%X, namePtr=0x%p",recordHandle,componentRecordPtr,length,namePtr));

    /* Check to see if we have a valid record - if not world has gone badly wrong */
    if (componentRecordPtr->SSM_SVR_SystemRecordHandle != recordHandle)
    {
        SSM_SERVER_DBG_ERROR(("Illegal component handle %lu",recordHandle));
        status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    else if (componentRecordPtr->SSM_SVR_RecordNamePtr != NULL)
    {
        SSM_SERVER_DBG_ERROR(("Illegal attempt to set component name %s again",componentRecordPtr->SSM_SVR_RecordNamePtr));
        status = SSM_STATUS_RECORD_NAME_ERROR;
    }
    /* Get memory & store name */
    else if(dataLength > SSM_API_ComponentRecord_MAX_NAME_LENGTH)
    {
        /* If name is too big free up structure as it is invalid */
        SSM_SERVER_DBG_ERROR(("Record name too large"));
        dataLength = SSM_API_ComponentRecord_MAX_NAME_LENGTH;
        status =  SSM_STATUS_RECORD_NAME_ERROR;
    }
    else
    {
        pRecordNamePtr = MEMMAN_API_CallocStaticP(gpSSM_SERVER_MemoryPoolHandle, 1U,
                                                 (uint32_t)dataLength + 2U);
        if (pRecordNamePtr == NULL)
        {
            SSM_SERVER_DBG_ERROR(("Record name MALLOC failure"));
            status = SSM_STATUS_MALLOC_ERROR ;
        }
        else
        {
            /* Got mem so copy in the new name */
            tlvStruct.length = (uint16_t)dataLength;
            tlvStruct.dataPtr = namePtr;
            status = SSM_TLV_ExtractData(&tlvStruct, (uint8_t *) pRecordNamePtr);

            pRecordNamePtr[dataLength]= 0U;  /* Make sure it is null termintaed */
            componentRecordPtr->SSM_SVR_RecordNamePtr = pRecordNamePtr;
        }
    }

    SSM_SERVER_DBG_FN_EXIT(status);

    return status;
}

/******************************************************************************/
/*                                                                            */
/*                                                                            */
/*  SSM_StoreIPCAddress                                                       */
/*                                                                            */
/** @brief Find the record with the specified handle
  * @param[in] recordHandle the handle of the record of find
  * @param[in] recordPtr Pointer to the record if found
  * @return SSM_STATUS_OK if record name exists. If iit does not exist
            return SSM_STATUS_NO_DATA_WARNING. If the handle does not match return
            SSM_STATUS_INAVLID_HANDLE_ERROR
  */
/*                                                                            */
/******************************************************************************/
SYSTEM_STATUS SSM_StoreIPCAddress( SSM_ComponentRecord_Hdl recordHandle, SSM_SVR_PRIVATE_RECORD_STRUCT* componentRecordPtr, uint16_t length, uint8_t * inAddressPtr )
{
    uint8_t *       pRecordAddrPtr;
    size_t          dataLength = length;
    SYSTEM_STATUS   status;
    SSM_TLV_STRUCT  tlvStruct;

    SSM_SERVER_DBG_FN_ENTRY(("SSM_StoreIPCAddress"));
    DIAG_LOG_PARAMS(g_DiagServerSegId,("recordHandle=0x%X, componentRecordPtr=0x%p, length=0x%X, inAddressPtr=0x%p",recordHandle,componentRecordPtr,length,inAddressPtr));

    /* Check to see if we have a valid record - if not world has gone badly wrong */
    if (componentRecordPtr->SSM_SVR_SystemRecordHandle != recordHandle)
    {
        SSM_SERVER_DBG_ERROR(("Illegal component handle %lu",recordHandle));
        status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    else if (componentRecordPtr->SSM_SVR_IpcAddrPtr != NULL)
    {
        SSM_SERVER_DBG_ERROR(("Illegal attempt to set component IPC Address %s again",componentRecordPtr->SSM_SVR_RecordNamePtr));
        status = SSM_STATUS_RECORD_IPC_ADDR_ERROR;
    }
    /* Get memory & store ipc address */
    else if(dataLength > SSM_API_ComponentRecord_MAX_ADDRESS_LENGTH)
    {
        /* If name is too big free up structure as it is invalid */
        SSM_SERVER_DBG_ERROR(("Specified length too large"));
        dataLength = SSM_API_ComponentRecord_MAX_ADDRESS_LENGTH;
        status =  SSM_STATUS_RECORD_IPC_ADDR_ERROR;
    }
    else
    {
        pRecordAddrPtr = MEMMAN_API_CallocStaticP(gpSSM_SERVER_MemoryPoolHandle, 1U, (uint32_t)dataLength + 2U);
        if (pRecordAddrPtr == NULL)
        {
            SSM_SERVER_DBG_ERROR(("Record IPC Address MALLOC failure"));
            status = SSM_STATUS_MALLOC_ERROR ;
        }
        else
        {
            /* Got mem so copy in the new name */
            tlvStruct.length = (uint16_t)dataLength;
            tlvStruct.dataPtr = inAddressPtr;
            status = SSM_TLV_ExtractData(&tlvStruct, (uint8_t *) pRecordAddrPtr);

            pRecordAddrPtr[dataLength]= 0U;  /* Make sure it is null termintaed */
            componentRecordPtr->SSM_SVR_IpcAddrPtr = pRecordAddrPtr;
            status = SSM_STATUS_OK;
        }
    }

    SSM_SERVER_DBG_FN_EXIT(status);

    return status;

}


/******************************************************************************/
/*                                                                            */
/*                                                                            */
/*  SSM_StorePrivateDataLength                                                */
/*                                                                            */
/** @brief Find the record with the specified handle
  * @param[in] recordHandle the handle of the record of find
  * @param[in] recordPtr Pointer to the record if found
  * @param[in] length Private data Length
  * @param[in] inDataPtr pointer to private data length to store
  * @return SSM_STATUS_OK if record name exists. If iit does not exist
            return SSM_STATUS_NO_DATA_WARNING. If the handle does not match return
            SSM_STATUS_INAVLID_HANDLE_ERROR
  *
  */
/*                                                                            */
/******************************************************************************/
SYSTEM_STATUS SSM_StorePrivateDataLength(SSM_ComponentRecord_Hdl recordHandle,
                                         SSM_SVR_PRIVATE_RECORD_STRUCT* componentRecordPtr,
                                         uint16_t length, const uint8_t * inDataPtr )
{
    uint16_t        privateDataLen = 0U;
    uint16_t        serialisedPrivateDataLen = 0U;
    SYSTEM_STATUS   status = SSM_STATUS_OK;
    SSM_SERVER_DBG_FN_ENTRY(("SSM_StorePrivateDataLength"));

    DIAG_LOG_PARAMS(g_DiagServerSegId,("recordHandle=0x%X, componentRecordPtr=0x%p, length=0x%X, inDataPtr=0x%p",recordHandle,componentRecordPtr,length,inDataPtr));

    /* Check to see if we have a valid record - if not world has gone badly wrong */
    if (componentRecordPtr->SSM_SVR_SystemRecordHandle != recordHandle)
    {
        SSM_SERVER_DBG_ERROR(("Illegal component handle %lu",recordHandle));
        status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    /* Make sure data size is valid */
    else if( length != sizeof(componentRecordPtr->SSM_SVR_PrivateDataLength))
    {
        SSM_SERVER_DBG_ERROR(("Illegal length %d specified for Private Data Length",length));
        status = SSM_STATUS_SERVER_TLV_SIZE_MISMATCH_ERROR;
    }
    else
    {
        /* Form the datalength value */
        memcpy(&serialisedPrivateDataLen, inDataPtr, (size_t)sizeof(uint16_t));
        privateDataLen = ntohs(serialisedPrivateDataLen);

        /* Store in Record */
        componentRecordPtr->SSM_SVR_PrivateDataLength = privateDataLen;
    }

    SSM_SERVER_DBG_FN_EXIT(status);

    return status;
}


/******************************************************************************/
/*                                                                            */
/*                                                                            */
/*  SSM_StorePrivateData                                                      */
/*                                                                            */
/** @brief Find the record with the specified handle
  * @param[in] recordHandle the handle of the record of find
  * @param[in] recordPtr Pointer to the record if found
  * @return SSM_STATUS_OK if record name exists. If iit does not exist
            return SSM_STATUS_NO_DATA_WARNING. If the handle does not match return
            SSM_STATUS_INAVLID_HANDLE_ERROR
  */
/*                                                                            */
/******************************************************************************/
SYSTEM_STATUS SSM_StorePrivateData( SSM_ComponentRecord_Hdl recordHandle, SSM_SVR_PRIVATE_RECORD_STRUCT* recordPtr, uint16_t privateDatalength, uint8_t * privateDataPtr )
{
    size_t          dataLength = privateDatalength;
    SYSTEM_STATUS   status = SSM_STATUS_OK;
    SSM_TLV_STRUCT  tlvStruct;

    SSM_SERVER_DBG_FN_ENTRY(("SSM_StorePrivateData"));

    DIAG_LOG_PARAMS(g_DiagServerSegId,("recordHandle=0x%X, privateDatalength=0x%X, privateDataPtr=0x%p",recordHandle,privateDatalength,privateDataPtr));

    /* Check to see if we have a valid record - if not world has gone badly wrong */

    /* If Handle doesn't match exit with error */
    if (recordPtr->SSM_SVR_SystemRecordHandle != recordHandle)
    {
        SSM_SERVER_DBG_ERROR(("Illegal component handle %lu",recordHandle));
        status = SSM_STATUS_INAVLID_HANDLE_ERROR;
    }
    else
    {
        /* Test data length specified - exit if exceeds buffer */
        if(dataLength > SSM_API_ComponentRecord_MAX_PRIVATE_DATA_LENGTH)
        {
            SSM_SERVER_DBG_ERROR(("Handle %lu  specified private data exceeds max buffer size",recordHandle));
            dataLength = SSM_API_ComponentRecord_MAX_PRIVATE_DATA_LENGTH;
            status = SSM_STATUS_PRIVATE_DATA_TRUCATED_WARNING;
        }

        /* If data buffer size has increased then get a new buffer - else just reuse the old one */
        if ( dataLength > recordPtr->SSM_SVR_PrivateDataLength)
        {
            /* If NULL then  we don't have any data to free */
            if(recordPtr->SSM_SVR_PrivateDataPtr != NULL)
            {
                if(MEMMAN_API_STATUS_OK != MEMMAN_API_FreeStaticP(gpSSM_SERVER_MemoryPoolHandle,
                                                                  recordPtr->SSM_SVR_PrivateDataPtr))
                {
                    SSM_SERVER_DBG_ERROR(("Error in MEMMAN_API_FreeStaticP"));
                    status = SSM_STATUS_FATAL_MALLOC_FAILURE;
                }
            }

            /* Get a new buffer for private data - make it 1 bigger just in case !! */
            recordPtr->SSM_SVR_PrivateDataPtr = (uint8_t *)MEMMAN_API_CallocStaticP(gpSSM_SERVER_MemoryPoolHandle, 1U,
                                                                                   (uint32_t)dataLength + 1U);
        }

        if(recordPtr->SSM_SVR_PrivateDataPtr== NULL)
        {
            SSM_SERVER_DBG_ERROR(("Handle malloc failue for handle 0x%X ",(int)recordHandle));
            status = SSM_STATUS_MALLOC_ERROR;
        }
        else
        {
            /* Store the private data */
            /* Got mem so copy in the new name */
            tlvStruct.length = (uint16_t)dataLength;
            tlvStruct.dataPtr = privateDataPtr;
            if (SSM_TLV_ExtractData(&tlvStruct, (uint8_t *) recordPtr->SSM_SVR_PrivateDataPtr) != SSM_STATUS_OK)
            {
                SSM_SERVER_DBG_ERROR(("Handle error in SSM_TLV_ExtractData"));
                status = SSM_STATUS_ERROR;
            }
        }
    }

    SSM_SERVER_DBG_FN_EXIT(status);

    return status;
}

/** @brief Function to delete all component records
  */
SYSTEM_STATUS SSM_SERVER_DeleteAllRecords(void)
{
    SYSTEM_STATUS status = SSM_STATUS_OK;
    SSM_SVR_PRIVATE_RECORD_STRUCT * pRecordPtr;
    SSM_SVR_PRIVATE_RECORD_STRUCT * pNextRecordPtr;

    SSM_SERVER_DBG_FN_ENTRY(("SSM_SERVER_DeleteAllRecords" ));

    /* point to top of component table */
    pRecordPtr = staticComponentTablePtr;

    /* loop through all entries and delete each */
    while (pRecordPtr != NULL)
    {
        /* get next address */
        pNextRecordPtr = pRecordPtr->SSM_SVR_NextRecordPtr;



        /* free all dynamic fields of this component */
        if (pRecordPtr->SSM_SVR_RecordNamePtr != NULL)
        {
                if(MEMMAN_API_STATUS_OK != MEMMAN_API_FreeStaticP(gpSSM_SERVER_MemoryPoolHandle,
                                                                  pRecordPtr->SSM_SVR_RecordNamePtr))
                {
                    SSM_SERVER_DBG_ERROR(("Error in MEMMAN_API_FreeStaticP"));
                    status = SSM_STATUS_FATAL_MALLOC_FAILURE;
                }
        }

        if (pRecordPtr->SSM_SVR_IpcAddrPtr != NULL)
        {
                if(MEMMAN_API_STATUS_OK != MEMMAN_API_FreeStaticP(gpSSM_SERVER_MemoryPoolHandle,
                                                                  pRecordPtr->SSM_SVR_IpcAddrPtr))
                {
                    SSM_SERVER_DBG_ERROR(("Error in MEMMAN_API_FreeStaticP"));
                    status = SSM_STATUS_FATAL_MALLOC_FAILURE;
                }
        }

        if (pRecordPtr->SSM_SVR_PrivateDataPtr != NULL)
        {
                if(MEMMAN_API_STATUS_OK != MEMMAN_API_FreeStaticP(gpSSM_SERVER_MemoryPoolHandle,
                                                                  pRecordPtr->SSM_SVR_PrivateDataPtr))
                {
                    SSM_SERVER_DBG_ERROR(("Error in MEMMAN_API_FreeStaticP"));
                    status = SSM_STATUS_FATAL_MALLOC_FAILURE;
                }
        }

        /* now free this component */
        if(MEMMAN_API_STATUS_OK != MEMMAN_API_FreeStaticP(gpSSM_SERVER_MemoryPoolHandle, pRecordPtr))
        {
            SSM_SERVER_DBG_ERROR(("Error in MEMMAN_API_FreeStaticP"));
            status = SSM_STATUS_FATAL_MALLOC_FAILURE;
        }

        /* jump to next component */
        pRecordPtr = pNextRecordPtr;
    }

    /* cleared contents, now need to clear top pointer ready for next time */
    staticComponentTablePtr = NULL;

    SSM_SERVER_DBG_INFO(("top ptr should be null now 0x%X", staticComponentTablePtr));

    SSM_SERVER_DBG_FN_EXIT(status);

    return status;
}

/* ############################ BELOW ARE TEST HARNESS FUNCTIONS ONLY ######################## */

#ifdef SSM_SERVER_TESTING
static SYSTEM_STATUS SSM_SERVER_DisplayRecords(void)
{
    SSM_SVR_PRIVATE_RECORD_STRUCT * pRecordPtr = staticComponentTablePtr;

    SSM_SERVER_DBG_FN_ENTRY(("START RECORD DATA"));
    while (pRecordPtr != NULL)
    {
        /* display */
        SSM_SERVER_DBG_INFO(("Record [%04d]: Handle = %lu", recordCount++, pRecordPtr->SSM_SVR_SystemRecordHandle));
        SSM_SERVER_DBG_INFO(("               Name   = %s", pRecordPtr->SSM_SVR_RecordNamePtr));
        SSM_SERVER_DBG_INFO(("               IpcA   = %s", pRecordPtr->SSM_SVR_IpcAddrPtr));
        SSM_SERVER_DBG_INFO(("               Priv   = 0x%x%x%x%x", pRecordPtr->SSM_SVR_PrivateDataPtr[0],
                                                         pRecordPtr->SSM_SVR_PrivateDataPtr[1],
                                                         pRecordPtr->SSM_SVR_PrivateDataPtr[2],
                                                         pRecordPtr->SSM_SVR_PrivateDataPtr[3]));

        /* move to next */
        pRecordPtr = pRecordPtr->SSM_SVR_NextRecordPtr;
    }
    SSM_SERVER_DBG_FN_EXIT(SSM_STATUS_OK);

    return SSM_STATUS_OK;
}
#endif

