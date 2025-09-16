/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Queue manager module implementation.
 
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/
/* #define XDEBUG_CONFIG_COMPILE_LEVEL 7 */


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "ms_xdebug.h"         /* for debug messages */
#include "queue_mgr.h"
                     
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_QMGR_FILE_ID, "QMGR");
/* XDEBUG group id */
XDEBUG_DEFINE_GROUP_INFO(MS_XDEBUG_GROUP_ID, "MS");

/*****************************************************************************\
  \Constants
\*****************************************************************************/
        
           
/*****************************************************************************\
  \Variables
\*****************************************************************************/
   

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void QMGR_Construct(_in_ QUEUE    *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("QMGR_Construct");
    
    int i = 0;

    p_this->count = 0;
    p_this->head = 0;
    p_this->tail = -1;

    for(i = 0; i < QUEUE_MAX_SIZE; i++)
    {
        p_this->qnodes_arr[i].type = E_QNTYPE_INVALID;
    }

    XDEBUG_TRACE3_0("Q constructed\n");
    return;
}

/*===========================================================================*/
PUBFUNC XBOOL QMGR_IsQEmpty(_in_ QUEUE    *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("QMGR_IsQEmpty");
   
    XBOOL result;

    if(p_this->count <= 0)
    {
	XDEBUG_TRACE3_0("Q is empty\n");
	result = XTRUE;	
    }
    else
    {
	XDEBUG_TRACE3_0("Q is NOT empty\n");
	result = XFALSE;
    }
    return result;
}

/*===========================================================================*/
PUBFUNC XBOOL QMGR_IsQFull(_in_ QUEUE    *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("QMGR_IsQFull");
   
    XBOOL result;

    if(p_this->count >= QUEUE_MAX_SIZE)
    {
	XDEBUG_TRACE3_0("Q is full\n");
	result = XTRUE;	
    }
    else
    {
	XDEBUG_TRACE3_0("Q is NOT full\n");
	result = XFALSE;
    }
    return result;
}

/*===========================================================================*/
PUBFUNC MS_STATUS QMGR_Enqueue(_in_ Q_NODE    *p_qnode,
			       _in_ QUEUE     *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("QMGR_Enqueue");

    MS_STATUS ms_status = MS_STATUS_OK;

    if (p_this->count >= QUEUE_MAX_SIZE) /* Q is full */
    {
	MS_ASSERT_ZERO("QMGR_Enqueue failed: Q is full!\n");
	XERR_RAISE(ms_status,
		   MS_STATUS_ERROR);
    }
    else 
    {
        p_this->count++;
        p_this->tail = (p_this->tail + 1)%QUEUE_MAX_SIZE;
        p_this->qnodes_arr[p_this->tail].type = p_qnode->type;

	MS_ASSERT(p_qnode->type >= E_QNTYPE_INVALID &&
		      p_qnode->type <= E_QNTYPE_LAST);

	switch(p_qnode->type)
	{	    
	    case E_QNTYPE_INVALID:
	    case E_QNTYPE_LAST:
		XDEBUG_ERR1_1("Unrecognized node type %s", 
			      QueueNodeTypeToString(p_qnode->type));		
		/*ignore*/
		break;

	    case E_QNTYPE_CLOSE_ITEM:
		/* No data to enqueue - Do nothing! */
		break;

	    case E_QNTYPE_SET_SPEED:
		p_this->qnodes_arr[p_this->tail].data.speed = 
		    p_qnode->data.speed;
		break;

	    case E_QNTYPE_SET_POS:
		p_this->qnodes_arr[p_this->tail].data.position = 
		    p_qnode->data.position;
		break;		
	}

	XDEBUG_TRACE3_2("QMGR_Enqueue completed successfully:\n\tEnqueued node"
			" type = %s\n\tQ Elements count = %d\n", 
			QueueNodeTypeToString(p_qnode->type),
			p_this->count);

	if(p_this->count == 1 || p_this->count == 2)
	{
	    XDEBUG_WARN1_1("%d API calls currently queued by QMGR",
			   p_this->count);
	}
	
	if(p_this->count > 2)
	{
		XDEBUG_ERR1_2("%d API calls queued by QMGR -\n\t"
			      "Possibly Item is stucked when processing %s", 
			      p_this->count,
			      QueueNodeTypeToString(p_this->qnodes_arr[p_this->head].type));
	}
    }
   
    XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
PUBFUNC MS_STATUS QMGR_Dequeue(_in_ QUEUE      *p_this,
			       _out_ Q_NODE    *p_qnode)
{
    XDEBUG_DEFINE_FUNC_INFO("QMGR_Dequeue");
   
    MS_STATUS ms_status = MS_STATUS_OK;

    if (p_this->count <= 0)  /* Q is empty */
    {
	MS_ASSERT_ZERO("QMGR_Dequeue failed: Q is empty!\n");
	XERR_RAISE(ms_status,
		   MS_STATUS_ERROR);
    }
    else 
    {
	p_qnode->type = p_this->qnodes_arr[p_this->head].type;

	MS_ASSERT(p_qnode->type >= E_QNTYPE_INVALID &&
		      p_qnode->type <= E_QNTYPE_LAST);		

	switch(p_qnode->type)
	{
	    case E_QNTYPE_INVALID:
	    case E_QNTYPE_LAST:
		XDEBUG_ERR1_1("Unrecognized node type %s", 
			      QueueNodeTypeToString(p_qnode->type));		
		/*ignore*/
		break;

	    case E_QNTYPE_CLOSE_ITEM:
		/* No data to dequeue - Do nothing! */
		break;

	    case E_QNTYPE_SET_SPEED:
		p_qnode->data.speed = 
		    p_this->qnodes_arr[p_this->head].data.speed;
		break;

	    case E_QNTYPE_SET_POS:
		p_qnode->data.position = 
		    p_this->qnodes_arr[p_this->head].data.position;
		break;		
	}

	/* mark node as dequeued */
	p_this->qnodes_arr[p_this->head].type = E_QNTYPE_INVALID;
        p_this->count--;
	p_this->head = (p_this->head + 1)%QUEUE_MAX_SIZE;
	XDEBUG_TRACE3_2("QMGR_Dequeue completed successfully:\n\tDequeued node"
			" type = %s\n\tQ Elements count = %d\n", 
			QueueNodeTypeToString(p_qnode->type),
			p_this->count);
    }

    XDEBUG_EXIT_POINT:
    return ms_status;
}

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*---------------------------------------------------------------------------*/
char *QueueNodeTypeToString(_in_ Q_NODE_TYPE q_node_type)
/*!<
  \Description: returns a string representation of a Q_NODE_TYPE
  \Parameters:
  \- q_node_type: a Q_NODE_TYPE
  \Returns: a string matching the q_node_type
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("QueueNodeTypeToString");

    switch(q_node_type)
    {
	case E_QNTYPE_INVALID:
	    return "E_QNTYPE_INVALID";
	case E_QNTYPE_SET_SPEED:
	    return "E_QNTYPE_SET_SPEED";
	case E_QNTYPE_SET_POS:
	    return "E_QNTYPE_SET_POS";
	case E_QNTYPE_CLOSE_ITEM:
	    return "E_QNTYPE_CLOSE_ITEM";
	case E_QNTYPE_LAST:
	    return "E_QNTYPE_LAST";
    }

    MS_ASSERT_ZERO("Invalid Q_NODE_TYPE to print");
    return "Illegal Q_NODE_TYPE";
}
#endif
