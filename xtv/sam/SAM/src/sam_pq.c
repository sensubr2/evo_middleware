/*****************************************************************************\
Copyright (C) 2011  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Purpose: Implementation of Priority Queue.
===========================================================================

\*****************************************************************************\
\Include files
\*****************************************************************************/

#include<stdio.h>
#include<string.h>

#include "sam_task.h"
#include "sam.h"
#include "sam_pq.h"


/*****************************************************************************\
\Definitions
\*****************************************************************************/

typedef struct _PQUEUE_ELEM
{
	SAM_TASK_MESSAGE msg;
	struct _PQUEUE_ELEM *next;
}PQUEUE_ELEM;


/*****************************************************************************\
\Constants
\*****************************************************************************/
static PQUEUE_ELEM *head[MAX_PRIORITIES] = {NULL};
static PQUEUE_ELEM *tail[MAX_PRIORITIES] = {NULL};
static PQUEUE_ELEM pq[MAX_ELEMENTS];
static PQUEUE_ELEM *free;
XLONG PQ_CURRENT_SIZE = 0;
/*****************************************************************************\
 \C API - Function bodies
\*****************************************************************************/

PQUEUE_ELEM* SamGetElem(void);
XLONG SamPrepareFreeChain(void);

XLONG SamFreeElem( PQUEUE_ELEM * elem);


/*****************************************************************************\
\Functions bodies
\*****************************************************************************/

PQUEUE_ELEM* SamGetElem(void)
{
	PQUEUE_ELEM *ret;
	if(free == NULL)
	{
		return NULL;
	}
	ret = free;
	free = free->next;
	return ret;
}
/*=========================================================================*/

XLONG SamFreeElem( PQUEUE_ELEM * elem)
{
	
	elem->next = free;
	free = elem;
	return 0;
}
/*=========================================================================*/

XLONG SamPqAddElem(SAM_TASK_MESSAGE *data, XLONG priority)
{
	PQUEUE_ELEM *elem;
	
	if(priority < 0 || priority >= MAX_PRIORITIES)
	{
		return 1;
 	}
	elem = SamGetElem();
	if(elem == NULL)
	{
		return 1;
	}
	memcpy(&(elem->msg),data, sizeof(SAM_TASK_MESSAGE));	
	if(head[priority] == NULL)
		{
			head[priority] = elem;
			tail[priority] = elem;
			elem->next = NULL;
		}
	tail[priority]->next = elem;
	tail[priority] = elem;
	elem->next = NULL;
	PQ_CURRENT_SIZE++;
	return 0;
}

/*=========================================================================*/

XLONG SamPqGetTopElem(SAM_TASK_MESSAGE *data)
{
	XLONG i;
	PQUEUE_ELEM *swap;
	for(i=0; i< MAX_PRIORITIES;i++)
	{
		if(head[i] != NULL)
			{
				memcpy(	data ,&(head[i]->msg), sizeof(SAM_TASK_MESSAGE));
				swap = head[i];
				if(tail[i] == head[i])
					{
						tail[i] = NULL;
					}
				head[i] = head[i]->next;
		 		SamFreeElem(swap);			
				PQ_CURRENT_SIZE--;
				return 0;
			}
	}
	data = NULL;
	return 1;
}
/*=========================================================================*/

XLONG SamPqPeek(void)
{
	return PQ_CURRENT_SIZE;
}
/*=========================================================================*/

XLONG SamPrepareFreeChain(void)
{
	XLONG counter;
	free = &(pq[0]);
	for (counter = 0; counter < ( MAX_ELEMENTS-1); counter ++ )
	{
		pq[counter].next = &(pq[counter+1]);
	}
	pq[counter+1].next = NULL;
	return 0;
}
/*=========================================================================*/

XLONG SamPreparePQ(void)
{
	SamPrepareFreeChain();
	return 0;
}

/*=========================================================================*/


