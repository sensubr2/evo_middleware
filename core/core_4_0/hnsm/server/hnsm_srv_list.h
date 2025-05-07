/*
    Copyright (c) NDS Limited 2013

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef _HNSM_SRV_LIST_H_
#define _HNSM_SRV_LIST_H_

/******************************************************************************\
  \Definitions
\******************************************************************************/

/* list node */
typedef struct HNSMS_LIST_NODE_ 
{
	void * data;							/* data of node				*/
	struct HNSMS_LIST_NODE_ *pNext;			/* pointer to next node		*/
	struct HNSMS_LIST_NODE_ *pPrev;			/* pointer to prev node		*/
} HNSMS_LIST_NODE;

/* list data */
typedef struct LIST_ {
	HNSMS_LIST_NODE *pHead;					/* pointer to list head node */
	HNSMS_LIST_NODE *pTail;					/* pointer to list tail node */
} HNSMS_LIST;



/******************************************************************************\
  \Functions prototypes
\******************************************************************************/
HNSM_INT_STATUS HNSMS_LIST_New( _HNSM_OUT_ HNSMS_LIST **pList);
/*!<
  \Description: initialize a new list, and allocates memory(MEMMAN) for nodes
  \Parameters:
   \- pList : pointer to pointer to list 
   \- elemNumber : initial node elements number, for MEMMAN allocation
   \- numberIncrement : growth of node elements, for MEMMAN allocation
   \- data_size: max size of data stored in a node
   \- list_name: list name, for debug use
  \Returns: HNSM_INT_STATUS_OK on successful completion, other if error occured
\*===========================================================================*/

/*===========================================================================*/
HNSM_INT_STATUS HNSMS_LIST_Free(_HNSM_IN_ HNSMS_LIST *pList);
/*!<
  \Description: free memory of list (MEMMAN)
  \Parameters:
   \- pList : pointer to list 
  \Returns: HNSM_INT_STATUS_OK on successful completion, other if error occured
\*===========================================================================*/

/*===========================================================================*/
HNSM_INT_STATUS HNSMS_LIST_AddNodeToTail( _HNSM_IN_ HNSMS_LIST *pList,
                                                                                         _HNSM_IN_ HNSMS_LIST_NODE **pNewNode,
                                                                                         _HNSM_IN_ const void * data,
                                                                                         _HNSM_IN_ uint32_t data_size);
/*!<
  \Description: allocates a new node(MEMMAN), initializes it with the data, 
				and add the node to tail of list
  \Parameters:
   \- pList : pointer to list 
   \- pNewNode: returned allocated node
   \- data_size: data size  in node

  \Returns: HNSM_INT_STATUS_OK on successful completion, other if error occured
\*===========================================================================*/

HNSM_INT_STATUS HNSMS_LIST_FreeNode( _HNSM_IN_ HNSMS_LIST *pList, _HNSM_IN_ HNSMS_LIST_NODE *pNode);
/*!<
  \Description: free a passed node(MEMMAN),  
  \Parameters:
   \- pList : pointer to list 
   \- pNewNode: returned allocated node

  \Returns: HNSM_INT_STATUS_OK on successful completion, other if error occured
\*===========================================================================*/

/*===========================================================================*/
HNSMS_LIST_NODE * HNSMS_LIST_GetHead(_HNSM_IN_ const HNSMS_LIST* pList);
/*!<
  \Description: gets head node of list
  \Parameters:
   \- pList : pointer to list 

  \Returns: head node if list is not empty, NULL otherwise
\*===========================================================================*/

/*===========================================================================*/
HNSMS_LIST_NODE * HNSMS_LIST_GetNext(_HNSM_IN_ const HNSMS_LIST_NODE *pNode);

/*!<
  \Description: gets tail node of list
  \Parameters:
   \- pList : pointer to list 

  \Returns: tail node if list is not empty, NULL otherwise
\*===========================================================================*/
#endif

