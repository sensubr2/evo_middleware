/*
   Copyright (c) NDS Limited 2011

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */
#include <string.h>
#include <diag_log.h>
#include <memman.h>
#include <memman_api.h>
#include <systemstring.h>
#include <systemlocator.h>


#include "cmdc_api_pb.h"
#include "cmdc_internal.h"
#include "cmdc_response_pb_buffer.h"


CMDC_Response_Buffer_Manager_Head_t *resp_buff_head_node = NULL;
extern DIAG_LOG_uiSegmentId_t cmdcDiagSegId;


static SYSTEM_STATUS CMDC_Resp_Buf_Mgr_Find_Next_Node(CMDC_Response_Buffer_Manager_Head_t **result_node);

/*Currently CMDC_Response_Buffer_Manager_Init is not used anywhere*/
#if 0
/*!
 * @brief
 *  Initialize CMDC BUFFER RESPONSE Manager
 *  This will be called when the response module will be initailized to initialize the internal Data Structure
 *
 * @retval  CMDC_API_STATUS_OK   CMDC_Response_Buffer_Manager_Init() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_Response_Buffer_Manager_Init() failed
 */


SYSTEM_STATUS CMDC_Response_Buffer_Manager_Init( void )
{
   resp_buff_head_node = NULL;

   return CMDC_API_STATUS_OK;
}
#endif

/*Currently CMDC_Response_Buffer_Manager_Term is not used anywhere*/
#if 0
/*!
 * @brief
 *  Terminate  CMDC BUFFER Manager
 *  This will be called when the response module will be terminated to Destroy  the internal Data Structure
 *
 * @retval  CMDC_API_STATUS_OK   CMDC_Response_Buffer_Manager_Term() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_Response_Buffer_Manager_Term() failed
 */

SYSTEM_STATUS CMDC_Response_Buffer_Manager_Term( void )
{
    CMDC_Response_Buffer_Manager_Head_t *curr_node, *next_node;

    curr_node = resp_buff_head_node;

    while(curr_node != NULL)
    {
        next_node = curr_node->buffer_next;

        /* Free up all the Nodes associated to the resp_buff_head_node */
        (void)CMDC_Response_Buffer_Manager_Destroy_Response_Buffers(curr_node);

        curr_node = next_node;
    }

   return CMDC_API_STATUS_OK;
}
#endif

/*!
 * @brief
 *   Create Response buffers . Each CMDC response will yield to one of this call.
 *
 * @param[in]
 *   iNumRespBufferSize - Total number of buff size.
 *  pRespBufferSize - Will give information for each type what is the size of buffer to allocate.
 * @param[out]
 * pRespBufMgrHead - response buffer head
 *
 * @retval CMDC_API_STATUS_OK                   if response buffer creation is success
 * @retval CMDC_API_STATUS_MEMORY_UNAVAILABLE   if memory is unavailble in CMDC memory pool
 */
SYSTEM_STATUS CMDC_Response_Buffer_Manager_Create_Response_Buffers(uint16_t uiNumRespBufferSize,
                                                                   CMDC_Response_Buffer_Manager_Response_Size_t *pRespBufferSize,
                                                                   CMDC_Response_Buffer_Manager_Head_t **pRespBufMgrHead)
{

    uint16_t indx = 0U;
    CMDC_Response_Buffer_Manager_Head_t *node;
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;

    CMDC_FN_ENTRY("CMDC_Response_Buffer_Manager_Create_Response_Buffers");

    pRespBufferSize = pRespBufferSize; /* MISRA */
    node = NULL;

    do
    {
        lStatus = CMDC_Resp_Buf_Mgr_Find_Next_Node(&node);

        /* Find the last available node in the list */
        if(CMDC_API_STATUS_OK != lStatus)
        {
            CMDC_LOG_INFO(("Resp Buf Mgr failed to get node"));
            break;
        }

        node->NumTypes = uiNumRespBufferSize;

        /*Create list of buffers with the size of 'uiNumRespBufferSize' */
        node->pAllTypesBuffers
        = (CMDC_Response_Buffer_Manager_Buffer_list_t *)
        CMDC_MALLOC(uiNumRespBufferSize * sizeof(CMDC_Response_Buffer_Manager_Buffer_list_t));

        if(NULL == node->pAllTypesBuffers)
        {
            /* Free the node - if memory is not available */
            lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
            (void)CMDC_Response_Buffer_Manager_Destroy_Response_Buffers(node);
            node = NULL;
            CMDC_LOG_ERROR(("CMDC_MALLOC failed for pAllTypesBuffers"));
            break;
        }


        /* Init AlltypeBuffer - which links all the storage type buffers */
        memset(node->pAllTypesBuffers, 0, (uiNumRespBufferSize * sizeof(CMDC_Response_Buffer_Manager_Buffer_list_t)));

        for (indx = 0U; indx < uiNumRespBufferSize; indx++ )
        {
            /* Init the storage type & buffer pointer */
            node->pAllTypesBuffers[indx].storageType = pRespBufferSize[indx].eType;

            node->pAllTypesBuffers[indx].pCurrentBuffer = (CMDC_Response_Buffer_Manager_Value_t * )CMDC_MALLOC(sizeof(CMDC_Response_Buffer_Manager_Value_t));

            if(NULL == node->pAllTypesBuffers[indx].pCurrentBuffer )
            {
                /* Free the node - if memory is not available */
                lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
                (void)CMDC_Response_Buffer_Manager_Destroy_Response_Buffers(node);
                node = NULL;
                CMDC_LOG_ERROR(("CMDC_MALLOC failed for pCurrentBuffer"));
                break;
            }

            /* Link the current Buffer onto BufferList */
            node->pAllTypesBuffers[indx].pBufferList = node->pAllTypesBuffers[indx].pCurrentBuffer;

            /* Init the pCurrentBuffer; Allocate memory for pBuff of given size. Fill the Size. */
            memset(node->pAllTypesBuffers[indx].pCurrentBuffer, 0, sizeof(CMDC_Response_Buffer_Manager_Value_t));
            node->pAllTypesBuffers[indx].pCurrentBuffer->TotalSize = pRespBufferSize[indx].Size;

            node->pAllTypesBuffers[indx].pCurrentBuffer->pBuff = (uint8_t *) CMDC_MALLOC(pRespBufferSize[indx].Size);

            if(NULL == node->pAllTypesBuffers[indx].pCurrentBuffer->pBuff)
            {
                /* Free the node - if memory is not available */
                lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;

                (void)CMDC_Response_Buffer_Manager_Destroy_Response_Buffers(node);
                node = NULL;
                CMDC_LOG_ERROR(("CMDC_MALLOC failed for pBuff"));
                break;
            }

            /* Init buffer */
            (void)memset(node->pAllTypesBuffers[indx].pCurrentBuffer->pBuff, 0, (size_t)pRespBufferSize[indx].Size);
        }


    }while(0);

    if(CMDC_API_STATUS_OK == lStatus)
    {
        *pRespBufMgrHead = node;
    }


    CMDC_FN_EXIT(lStatus);
    return lStatus;

}



/*!
 * @brief
 *  Create the next node
 *
 * @param[in]
 *  result_node - memory allocated node
 *
  * @retval CMDC_API_STATUS_OK                   if response buffer creation is success
 * @retval CMDC_API_STATUS_MEMORY_UNAVAILABLE   if memory is unavailble in CMDC memory pool
 */

static SYSTEM_STATUS CMDC_Resp_Buf_Mgr_Find_Next_Node(CMDC_Response_Buffer_Manager_Head_t **result_node)
{

    CMDC_Response_Buffer_Manager_Head_t *prev_node = NULL;
    CMDC_Response_Buffer_Manager_Head_t *curr_node = NULL;
    SYSTEM_STATUS status = CMDC_API_STATUS_MEMORY_UNAVAILABLE;

    CMDC_FN_ENTRY("CMDC_Resp_Buf_Mgr_Find_Next_Node");

/* Initialize the o/p param */
    *result_node = NULL;

/* Begin with the root node */
    curr_node = resp_buff_head_node;
    prev_node = NULL;

    /* Find the last node in the link */
    while(curr_node != NULL)
    {
        prev_node = curr_node;
        curr_node = curr_node->buffer_next;
    }


/* curr_node has to be NULL now */

    /* Create the node */
    curr_node = (CMDC_Response_Buffer_Manager_Head_t *) CMDC_MALLOC( sizeof(CMDC_Response_Buffer_Manager_Head_t) );

    if(NULL != curr_node)
    {
        memset(curr_node, 0, sizeof(CMDC_Response_Buffer_Manager_Head_t));

        /* if prev_node is NULL, then resp_buff_head_node is empty, adding to the start */
        if(NULL == prev_node)
        {
            resp_buff_head_node = curr_node;
        }
        else    /* resp_buff_head_node is not empty, there are some nodes, adding this to the last */
        {
            prev_node->buffer_next = curr_node;
        }

        *result_node = curr_node;
        status = CMDC_API_STATUS_OK;

    }
    else
    {
        CMDC_LOG_ERROR(("CMDC_MALLOC failed for Resp Buf Mgr"));
    }

    return status;

}

#define CMDC_ALIGN4(X) (((X) + 0x3U) & ((uint32_t)(~(uint32_t)0x3U)))


/*!
  * @brief
 *  CMDC_Response_Buffer_Manager_Set_Property_In_Buffer . Is responsibe to store the value provided in the buffer and return the back the address..
 * @param[in]
 *   pBuffersHandle -The head handle of the response buffers.

 *       eType - The type of the buffer to be provided.
*  pValueData   - The value of the dat to be stored in the buffer manager. This can be any data type value in the pointer
*   iSize  - The size of the value to be copied in the buffer.
  *  This will be called when the response module will be terminated to Destroy  the internal Data Structure
  * @retval   Pointer to the buffer address contaning the value will be returned if CMDC_Response_Buffer_Manager_Set_Property_In_Buffer() is successful
 * @retval  NULL   CMDC_Response_Buffer_Manager_Set_Property_In_Buffer() failed
  */


void * CMDC_Response_Buffer_Manager_Set_Property_In_Buffer(CMDC_Response_Buffer_Manager_Head_t *pHeadNode,
                                                           CMDC_Response_Storage_Type_t Type,
                                                           void * pValueData,
                                                           uint16_t uiSize)
{
    uint16_t indx = 0U;
    void* pBufRef = NULL;
    CMDC_Response_Buffer_Manager_Value_t *pCurrBuff = NULL;
/* ULive01503603 */
    CMDC_Response_Buffer_Manager_Value_t *pTempBuff = NULL;

    CMDC_FN_ENTRY("CMDC_Response_Buffer_Manager_Set_Property_In_Buffer");

    pHeadNode = pHeadNode; /* MISRA */
    pValueData = pValueData; /* MISRA */
    pBufRef = NULL;

    for(indx = 0U; indx < pHeadNode->NumTypes; indx++ )
    {
        /* Match the required storage type */
        if(Type == pHeadNode->pAllTypesBuffers[indx].storageType)
        {
            pCurrBuff = pHeadNode->pAllTypesBuffers[indx].pCurrentBuffer;

            /*align the data to 4 byte boundary*/
            uiSize = CMDC_ALIGN4(uiSize);

            if((NULL == pCurrBuff) || (uiSize > pCurrBuff->TotalSize))
            {
                CMDC_LOG_INFO(("Buffer is NULL OR Size is LARGER than to be fit"));
                break;
            }

  /* ULive01503603 */
            /* If Existing buffer is not sufficient to accomodate the incoming */
            if( (pCurrBuff->pBuffRelativeIndex + uiSize) > pCurrBuff->TotalSize )
            {
                /* Create another buffer structure */
                if(NULL == (pTempBuff = (CMDC_Response_Buffer_Manager_Value_t * ) CMDC_MALLOC(sizeof (CMDC_Response_Buffer_Manager_Value_t))))
                {
                    CMDC_LOG_ERROR(("CMDC_MALLOC failed for Resp Buf Mgr"));
                    break;
                }

                /* Init Buffer and Size */
                memset(pTempBuff, 0, sizeof(CMDC_Response_Buffer_Manager_Value_t));
                pTempBuff->TotalSize = pCurrBuff->TotalSize;

                /* Create buffer with the existing buffer size given in Create() */
                if(NULL == (pTempBuff->pBuff = (uint8_t *) CMDC_MALLOC(pTempBuff->TotalSize)))
                {
                    CMDC_FREE(pTempBuff);
                    CMDC_LOG_ERROR(("CMDC_MALLOC failed for internal buffer"));
                    break;
                }

                /* Init buffer */
                (void)memset(pTempBuff->pBuff, 0, (size_t)pTempBuff->TotalSize);

                /* Link to the list */
                pCurrBuff->pNext = pTempBuff;

                /* Make it as a Pointer Holder to be updated now - for the given value */
                pHeadNode->pAllTypesBuffers[indx].pCurrentBuffer = pTempBuff;
                pCurrBuff = pTempBuff;
            }

            /*Write into the relative index of Buffer*/
            pBufRef = pCurrBuff->pBuff + (pCurrBuff->pBuffRelativeIndex);
            memcpy(pBufRef,pValueData, (size_t)uiSize);

            /* Increment the relative Index and Total Elements for this buffer */
            pCurrBuff->pBuffRelativeIndex += uiSize;
            pCurrBuff->TotalElem++;

            break;
        }
    }

    return pBufRef;
}


/*!
 * @brief
*   Destroy  Response buffers . Each CMDC response will yield to one of this call.
* @param[in]
*   pResponseBufferHead -The head handle of the response buffers.

*
 *  This will be called when the response module will be terminated to Destroy  the internal Data Structure
 * @retval  CMDC_API_STATUS_OK   CMDC_Response_Buffer_Manager_Destroy_Response_Buffers() is successful
* @retval  CMDC_API_STATUS_FAILED   CMDC_Response_Buffer_Manager_Destroy_Response_Buffers() failed
 */


SYSTEM_STATUS CMDC_Response_Buffer_Manager_Destroy_Response_Buffers(CMDC_Response_Buffer_Manager_Head_t *pRespBufHead)
{

    uint16_t indx, elemntIndex;
    CMDC_Response_Buffer_Manager_Value_t *resp_buf_curr, *resp_buf_next;
    CMDC_Response_Buffer_Manager_Head_t *prevHeadNode, *currHeadNode, *nextHeadNode;

    CMDC_FN_ENTRY("CMDC_Response_Buffer_Manager_Destroy_Response_Buffers");
    /* ULive01503603 */
    /* pAllTypesBuffers usually cannot be NULL, but a check none the less */
    if(NULL != pRespBufHead->pAllTypesBuffers)
    {
        for(indx= 0U; indx < pRespBufHead->NumTypes; indx++ )
        {
            if((NULL != pRespBufHead->pAllTypesBuffers[indx].pBufferList)
               && (NULL != pRespBufHead->pAllTypesBuffers[indx].pCurrentBuffer))
            {
                resp_buf_curr = pRespBufHead->pAllTypesBuffers[indx].pBufferList;

                while(resp_buf_curr)
                {
                    resp_buf_next = resp_buf_curr->pNext;

                    if(NULL != resp_buf_curr->pBuff)
                    {
                        /* Free the respective system util handles for this response */
                        switch(pRespBufHead->pAllTypesBuffers[indx].storageType)
                        {
                            case CMDC_STORAGE_TYPE_SYSTEM_STRING:
                            {
                                CMDC_LOG_INFO(("The total systemstring handle freed is -> %u", resp_buf_curr->TotalElem));
                                for(elemntIndex = 0U; elemntIndex < resp_buf_curr->TotalElem; elemntIndex++ )
                                {
                                    (void)SYSTEMSTRING_Destroy(((SYSTEMSTRING_Handle *)(resp_buf_curr->pBuff))[elemntIndex]);
                                }
                                break;
                            }

                            case CMDC_STORAGE_TYPE_SYSTEM_LOCATOR:
                            {
                                SYSTEMLOCATOR_Handle prevHandle = SYSTEMLOCATOR_NULL_HANDLE;
                                SYSTEMLOCATOR_Handle prstHandle = SYSTEMLOCATOR_NULL_HANDLE;

                                CMDC_LOG_INFO(("The total systemlocator handle freed is -> %u", resp_buf_curr->TotalElem));
                                for(elemntIndex = 0U; elemntIndex < resp_buf_curr->TotalElem; elemntIndex++ )
                                {
                                    /*Avoiding double deletion of Systemlocator, this happens only when
                                    content id and instance id are stored in a single system locator, but
                                    stored twice in buffer manager
                                    this is TEMORARY WORKAROUND to avoid error logs, needs  a fix at storing*/
                                    prstHandle = ((SYSTEMLOCATOR_Handle *)(resp_buf_curr->pBuff))[elemntIndex];
                                    if(prevHandle != prstHandle)
                                    {
                                        (void)SYSTEMLOCATOR_Delete(prstHandle);
                                        prevHandle = prstHandle;
                                    }
                                }
                                break;
                            }

                            default:
                                break;

                        }

                        /* Free the buffer first and then the link for the structure */
                        CMDC_FREE(resp_buf_curr->pBuff);
                    }

                    /*Free the current node*/
                    CMDC_FREE(resp_buf_curr);

                    /* Move to the next mode */
                    resp_buf_curr = resp_buf_next;
                }
            }
        }

     /* Free the link for this storage type */
        CMDC_FREE(pRespBufHead->pAllTypesBuffers);
    }
    else
    {
        CMDC_LOG_WARN(("pRespBufHead->pAllTypesBuffers is NULL. THIS WAS NOT EXPECTED"));
    }

  /* Begin with the root node */
  currHeadNode = resp_buff_head_node;
  prevHeadNode = NULL;
  nextHeadNode = NULL;

  while (currHeadNode)
  {
     /* Matches the current node */
     if(currHeadNode == pRespBufHead)
     {
       nextHeadNode = pRespBufHead->buffer_next;

       CMDC_FREE(pRespBufHead);

       /* De-link the nodes */
       if(prevHeadNode)
       {
           prevHeadNode->buffer_next = nextHeadNode;
       }
       else
       {
          resp_buff_head_node = nextHeadNode;
       }

       break;
     }
     else
     {
        /* Mark Prev & Current Nodes */
        prevHeadNode = currHeadNode;
        currHeadNode = currHeadNode->buffer_next;
     }
  }

  return CMDC_API_STATUS_OK;

}


