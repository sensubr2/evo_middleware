/*******************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/
/*! \file dbo_task.h
 *  \brief On Demand Database Manager module.
 *
 *  Task for the on-demand manager.
 *  \author Nagarjuna Emani
 *  \see dbo_search.c, dbo_search.h, gs_common.h, gsa_common.h
 *
 */
#ifndef _DBO_TASK_H_
#define _DBO_TASK_H_


/**
 * typedefs
 */
typedef struct _DBO_PL_CREATE_SEARCH_REQ_
{
    DBO_SEARCH_REQ_SESSION  *session_info;
}DBO_PL_CREATE_SEARCH_REQ;

typedef struct _DBO_PL_STOP_SEARCH_REQ_
{
    DBO_SEARCH_REQ_SESSION  *session_info;
}DBO_PL_STOP_SEARCH_REQ;

typedef struct _DBO_PL_PERFORM_SEARCH_REQ_
{
    DBO_SEARCH_REQ_SESSION  *session_info;
    ULONG                   start_index;
    ULONG                   count;
}DBO_PL_PERFORM_SEARCH_REQ;

typedef struct _DBO_PL_DESTROY_SEARCH_REQ_
{
    DBO_SEARCH_REQ_SESSION  *session_info;
}DBO_PL_DESTROY_SEARCH_REQ;

typedef struct _DBO_PL_SEARCH_PLUGIN_ASYNC_NOTIFY_
{
    DBO_SEARCH_PLUGIN_INFO          *plugin_info;
    DBO_SEARCH_PLUGIN_ASYNC_EVENT   event;
}DBO_PL_SEARCH_PLUGIN_ASYNC_NOTIFY;


/**
 * extern variables
 */
extern SYSTEMITC_API_QUEUE f_dbo_queue_handle;


/*******************************************************************************
 *
 *  Function Name :
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
extern SYSTEM_STATUS DBO_Init(void);

#endif  /* _DBO_TASK_H_ */

