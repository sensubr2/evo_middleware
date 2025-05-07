/*****************************************************************************
*  Copyright (c) 2013  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Home Network streaming manager
*  Task/Module Name    : Component Initialisation module
*  File Name           : hnsmtask.c
*  Author              : Kunal Kishor
*
*  Description         : TODO
******************************************************************************/

#include <string.h>

/*xtv include include */
#include "xtvtypes.h"
#include "uplayer.h"
    
    /* ANSI includes */
#include "type.h"
#include "apitype.h"
#include "apixdbg.h"

/*cmcf include */
#include "system_common.h"
#include "systemutil_common.h"

/*ssm upnp  include */
#include "ssm_common.h"


/* Component Includes */
#include "coredbg.h"

  /* Component Includes */
#include "hnsm_api.h"
#include "hnsm_internal.h"
#include "hnsm_mem.h" 
#include"hnsm_srv_list.h"
#include"hnsm_log.h"



/****************************************************************************
*
*  Function Name:  HNSMS_LIST_New   
*  Description   :
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
HNSM_INT_STATUS HNSMS_LIST_New( _HNSM_OUT_ HNSMS_LIST **pList)
{

    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    
    HNSM_DECLARE_FUNCTION(("HNSMS_LIST_New"));
        
    /*allocate *pList*/
    *pList = (HNSMS_LIST*)HNSM_Mem_Alloc(sizeof(HNSMS_LIST));
    
    if (*pList != NULL)
    {
        (*pList)->pHead = NULL;
        (*pList)->pTail = NULL;

         status = HNSM_INT_STATUS_OK;
    }
    return status;
}

/****************************************************************************
*
*  Function Name:  HNSMS_LIST_Free   
*  Description   :
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
HNSM_INT_STATUS HNSMS_LIST_Free(_HNSM_IN_ HNSMS_LIST *pList)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_OK;
    HNSM_DECLARE_FUNCTION(("HNSMS_LIST_Free"));

    if (pList == NULL)
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"null pointer for list"));
        status = HNSM_INT_STATUS_NOT_OK;
    }
    else
    {
        (void)HNSM_Mem_Free(pList);
        pList = NULL;
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO," return :status[%d]", status));
    return status;
}

/****************************************************************************
*
*  Function Name:  HNSMS_LIST_FreeNode   
*  Description   :
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
HNSM_INT_STATUS HNSMS_LIST_FreeNode( _HNSM_IN_ HNSMS_LIST *pList, _HNSM_IN_ HNSMS_LIST_NODE *pNode)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_OK;
    HNSMS_LIST_NODE *pTmp;

    HNSM_DECLARE_FUNCTION(("HNSMS_LIST_FreeNode"));

    if ((pList != NULL) && (pNode != NULL))
    {
    
        if (pList -> pHead == pList -> pTail)
        {
            pList -> pHead = NULL;
            pList -> pTail = NULL;
        }
        else if (pList -> pHead == pNode)
        {
            /* removing head of queue */
            pList -> pHead = pList -> pHead -> pNext;
            pList -> pHead -> pPrev = NULL;

        }
        else if (pList -> pTail == pNode)
        {
            /* removing tail of queue */
            pList -> pTail  = pList -> pTail -> pPrev;
            pList -> pTail -> pNext = NULL;
        }
        else
        {
            /* removing from middle of queue */
            //VRM_DIAG_ASSERT ((pNode -> pPrev != NULL) && (pNode -> pNext != NULL));

            pTmp = pNode -> pPrev;
            pTmp -> pNext = pNode -> pNext;
            pTmp = pNode -> pNext;
            pTmp -> pPrev = pNode -> pPrev;
        }
        /* free data of node */
        if (IS_HNSM_STATUS_OK (status))
        {
                     (void)HNSM_Mem_Free ( pNode -> data);
                     pNode -> data = NULL;
        }
        /* free node itself */
        if (IS_HNSM_STATUS_OK (status))
        {
                     (void)HNSM_Mem_Free ( pNode);
                     pNode =NULL;
        }
    }
    else
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "null pointer for HNSMS_LIST / HNSMS_LIST_NODE"));
        status = HNSM_INT_STATUS_NOT_OK;
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO," return :status[%d]", status));
    return status;
}


/****************************************************************************
*
*  Function Name:  HNSMS_LIST_AddNodeToTail   
*  Description   :
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
HNSM_INT_STATUS HNSMS_LIST_AddNodeToTail(_HNSM_IN_  HNSMS_LIST *pList, 
                                                    _HNSM_IN_ HNSMS_LIST_NODE **pNewNode,
                                                    _HNSM_IN_ const void * data,
                                                    _HNSM_IN_ uint32_t data_size)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_OK;
    HNSMS_LIST_NODE *pNode = NULL;
    UBYTE *pData = NULL;

    HNSM_DECLARE_FUNCTION("HNSMS_LIST_AddNodeToTail");
    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"pList:[%x], pNewNode:[%x], data[%x], data_size[%x]",
        pList, pNewNode, data, data_size));

    if ((pList == NULL) || (pNewNode == NULL) || (data == NULL))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"null pointer for LIST /LIST_NODE/DATA"));
        status = HNSM_INT_STATUS_NOT_OK;
    }
    else
    {
        /* allocate memory for node */
        pData = (UBYTE *)HNSM_Mem_Alloc(data_size);
        
        if (pData == NULL)
        {
            status = HNSM_INT_STATUS_NOT_OK;
            HNSM_LOG_ERROR ((HNSM_TRACE_INFO_ERROR,"HNSM_Mem_Alloc falied for node"));
        }
        else
        {
            memcpy(pData, data, data_size);

            /* allocate memory for data */
            pNode = HNSM_Mem_Alloc (sizeof(HNSMS_LIST_NODE));
            if (pNode == NULL)
            {
                status = HNSM_INT_STATUS_NOT_OK;
                HNSM_LOG_ERROR ((HNSM_TRACE_INFO_ERROR,"HNSM_Mem_Alloc falied "));
            }
            else
            {
                /* init the node */
                pNode -> data = pData;
                pNode->pNext = NULL;
                pNode->pPrev = NULL;

                /* add it to tail of list */
                if (pList -> pHead == NULL)
                {
                    /* list is empty - head and tail point to first node */
                    pList -> pHead = pNode;
                    pList -> pTail = pNode;
                }
                else
                {
                    pList -> pTail -> pNext = pNode;
                    pNode -> pPrev = pList -> pTail;
                    pList -> pTail = pNode;
                }
            }
        }
        *pNewNode = pNode;
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO," return status:[%d]", status));
    return status;
}

/****************************************************************************
*
*  Function Name:  HNSMS_LIST_GetHead   
*  Description   :
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
HNSMS_LIST_NODE * HNSMS_LIST_GetHead(_HNSM_IN_ const HNSMS_LIST* pList)
{
    if (pList == NULL)
    {
        return NULL;
    }
    else
    {
        return pList -> pHead;
    }
}


/****************************************************************************
*
*  Function Name:  HNSMS_LIST_GetNext   
*  Description   :
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
HNSMS_LIST_NODE * HNSMS_LIST_GetNext(_HNSM_IN_ const HNSMS_LIST_NODE *pNode)
{
    if (pNode == NULL)
    {
        return NULL;
    }
    else
    {
        return pNode -> pNext;
    }
}


