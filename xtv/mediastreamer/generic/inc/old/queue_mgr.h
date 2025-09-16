/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
 
  P R O P R I E T A R Y        C O N F I D E N T I A L
 
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
 
  ===========================================================================
  \Purpose: Queue manager header file.           
  
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: Ymirsky $    $Date: $    $Modtime: $
 
\*****************************************************************************/

#ifndef _QMGR_H_
#define _QMGR_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "ms_types.h"
#include "ms_utils.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define QUEUE_MAX_SIZE 10

/* queue node types */
typedef enum _Q_NODE_TYPE
{
    E_QNTYPE_INVALID = 0,
    E_QNTYPE_SET_SPEED,
    E_QNTYPE_SET_POS,
    E_QNTYPE_CLOSE_ITEM,
    E_QNTYPE_LAST
} Q_NODE_TYPE;

typedef struct _Q_NODE
{
    Q_NODE_TYPE type;
    union
    {
	XLONG          speed;
	MS_POSITION    position;
    } data;
} Q_NODE;

typedef struct _QUEUE
{
    Q_NODE qnodes_arr[QUEUE_MAX_SIZE];
    int head; /* pointer to the next node to dequeue */
    int tail; /* pointer to the last node in the queue, used for enqueue */
    int count; /* count of elements currently in the queue */
} QUEUE;


/*****************************************************************************\
    \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void QMGR_Construct(_in_ QUEUE    *p_this);
/*!<
  \Description: Initializes the queue
  \Parameters:
    \- p_this: Pointer to the queue
  \Temporal Properties: Synchronous, Long
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL QMGR_IsQEmpty(_in_ QUEUE    *p_this);
/*!<
  \Description: Checks if queue is empty
  \Parameters:
    \- p_this: Pointer to the queue
  \Temporal Properties: Synchronous, Immediate
  \Returns: XTRUE if empty, XFALSE if not    
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL QMGR_IsQFull(_in_ QUEUE    *p_this);
/*!<
  \Description: Checks if queue is full
  \Parameters:
    \- p_this: Pointer to the queue
  \Temporal Properties: Synchronous, Immediate
  \Returns: XTRUE if full, XFALSE if not    
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC MS_STATUS QMGR_Enqueue(_in_ Q_NODE    *p_qnode,
			       _in_ QUEUE     *p_this);
/*!<
  \Description: Insert a node to the queue
  \Parameters:
    \- p_qnode: Pointer to a queue node to enqueue to the given queue
    \- p_this: Pointer to the queue
  \Temporal Properties: Synchronous, Immediate
  \Returns: MS_STATUS_OK if ok, other if error    
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC MS_STATUS QMGR_Dequeue(_in_ QUEUE      *p_this,
			       _out_ Q_NODE    *p_qnode);
/*!<
  \Description: Remove a node from the queue
  \Parameters:
    \- p_this: Pointer to the queue
    \- p_qnode: Pointer to the dequeued node
  \Temporal Properties: Synchronous, Immediate
  \Returns: MS_STATUS_OK if ok, other if error    
\*===========================================================================*/

/* Printing functions */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
char *QueueNodeTypeToString(_in_ Q_NODE_TYPE q_node_type);
#endif


#endif /* _QMGR_H_ */
