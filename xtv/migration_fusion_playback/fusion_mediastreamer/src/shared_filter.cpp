/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: This filter implements SrcPush interface.
  The remux shall query it's destination for it's quantum size. This size
  shall be taken into account when sizing the remux buffer. The buffer size
  should be a whole multiple of lcm(destpush->quantum, packet_size), because
  the data is inserted in the buffer in whole transport packets and the dest
  will read the buffer in whole quantums.

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/




extern "C" {
#include "graphs.h"
}

#include "shared_filter.hpp" 

using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_REMUX_FILE_ID, "SHARED_FILTER");

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*<<<<<<<<<<<<<<<<<<<<<< Remux interface implementation >>>>>>>>>>>>>>>>>>>>>*/

/*===========================================================================*/

/*===========================================================================*/
void SHARED_FILTER::SetItemRunningJobs(_in_ ITEM *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("SetItemRunningJobs");
    
    XDEBUG_TRACE1_1("Item with xcon=%d, is now about to start doing/undoing jobs", 
		    p_item->GetXconnection());
    
    m_p_item_running_jobs = p_item;
}
/*===========================================================================*/

/*===========================================================================*/
void SHARED_FILTER::RegisterErrorNfyCb(_in_ void          *p_user_data,
				       _in_ ERROR_NFY_CB 	 error_cb)
{
    XDEBUG_DEFINE_FUNC_INFO("RegisterErrorNfyCb");
    
    XDEBUG_TRACE1_0("Register new error nfy cb");
    
    m_p_error_user_data = p_user_data;
    m_error_nfy_cb = error_cb;
}

/*===========================================================================*/
void SHARED_FILTER::RegisterEventNfyCb(_in_ void          *p_user_data,
				       _in_ EVENT_NFY_CB 	 event_cb)
{
    XDEBUG_DEFINE_FUNC_INFO("RegisterEventNfyCb");
    
    XDEBUG_TRACE1_0("Register new event nfy cb");
    
    m_p_event_user_data = p_user_data;
    m_event_nfy_cb = event_cb;
}

void SHARED_FILTER::RegisterQueryReplyNfyCb(_in_ void          *p_user_data,
					    _in_ QUERY_REPLY_CB query_reply_cb)
{
    XDEBUG_DEFINE_FUNC_INFO("RegisterQueryReplyNfyCb");

    XDEBUG_TRACE1_0("Register new QueryReply nfy cb");

    m_p_query_reply_user_data = p_user_data;
    m_query_reply_nfy_cb = query_reply_cb;
}

/*===========================================================================*/
SHARED_FILTER::SHARED_FILTER(TRACE_ASSOCIATION *p_parent):
    MS_FILTER(p_parent)
{
    XDEBUG_DEFINE_FUNC_INFO("shared_filter_constructor");
    XDEBUG_TRACE1_0("In");

    m_p_error_user_data = NULL;
    m_error_nfy_cb = NULL;
    m_event_nfy_cb = NULL;
    m_p_query_reply_user_data = NULL;
    m_p_item_running_jobs = NULL;
    m_p_event_user_data = NULL;
    m_query_reply_nfy_cb = NULL;
}

/*===========================================================================*/
SHARED_FILTER::~SHARED_FILTER()
{
    XDEBUG_DEFINE_FUNC_INFO("shared_filter_destructor");
    XDEBUG_TRACE1_0("In");
}

/*---------------------------------------------------------------------------*/

/*<<<<<<<<<<<<<<<<<<<< private functions implementation >>>>>>>>>>>>>>>>>>>>>*/

int SHARED_FILTER::GetIndexByJobId(uint32_t job_id)
{
    int ret = SHARED_FILTER_INVALID_INDEX;
    for (uint32_t i=0; i<SHARED_FILTER_MAX_JOBS; ++i)
    {
	if (m_jobs_status[i].job_id == job_id)
        {
	    ret = i;
	    break;
	}
    }
    return ret;
}

/*---------------------------------------------------------------------------*/
uint32_t SHARED_FILTER::GetJobRefCount(uint32_t job_id)
/*!<
  \Description: Returns the number of times the give job_id was done
  \Parameters:
  \- job_id : ID of the job
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetJobRefCount");

    int i = GetIndexByJobId(job_id);
    uint32_t ret = 0;
    if(i != SHARED_FILTER_INVALID_INDEX)
    {
	ret = m_jobs_status[i].ref_count;
    }
    XDEBUG_TRACE1_2("Job: %s has ref count of %d",
		    MS_JobIDToString(job_id),
		    ret);	
    
    return ret;
}


/*---------------------------------------------------------------------------*/
void SHARED_FILTER::NotifyJobDone(
    uint32_t        job_id,
    MS_STATUS       result)
{
    XDEBUG_DEFINE_FUNC_INFO("NotifyJobDone");
    int i;

    if (result == MS_STATUS_OK)
    {
	i = GetIndexByJobId(job_id);
	if(i != SHARED_FILTER_INVALID_INDEX)
	{
	    ++m_jobs_status[i].ref_count;
	    XDEBUG_TRACE1_2("Job: %s was incremented to ref count of %d",
			    MS_JobIDToString(job_id),
			    m_jobs_status[i].ref_count);
	}
	else
	{
	    /* if job was not found, register it now and set ref count to 1 */
	    i = GetIndexByJobId(MS_JOB_ID_INVALID);
	    if(i != SHARED_FILTER_INVALID_INDEX)
	    {
		m_jobs_status[i].job_id = job_id;
		m_jobs_status[i].ref_count = 1;
		XDEBUG_TRACE1_1("Job: %s was registered and ref count set to 1",
				MS_JobIDToString(job_id));
	    }
	    else
	    {
		/* couldn't find empty spot */
		MS_ASSERT_ZERO("couldn't find empty spot in the job array");
	    }
	}	
    }
    m_p_item_running_jobs->JobDone(job_id, result);
}

/*---------------------------------------------------------------------------*/
void SHARED_FILTER::NotifyJobUndone(
    uint32_t        job_id)
{
    XDEBUG_DEFINE_FUNC_INFO("NotifyJobUndone");
    int i = GetIndexByJobId(job_id);

    if(i != SHARED_FILTER_INVALID_INDEX)
    {
	--m_jobs_status[i].ref_count;
	XDEBUG_TRACE1_2("Job: %s was incremented to ref count of %d",
			MS_JobIDToString(job_id),
			m_jobs_status[i].ref_count);

	MS_ASSERT(m_jobs_status[i].ref_count >= 0);
    }
    m_p_item_running_jobs->JobUndone(job_id);
}

/*---------------------------------------------------------------------------*/
void SHARED_FILTER::HandleJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the jobs for this filter
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines the size of the buffer to be allocated (kernel space)
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleJob");

    SHARED_FILTER *p_shared_filter = (SHARED_FILTER*)p_user_data;
    bool handle_job = false;
    
    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    if (p_shared_filter->GetJobRefCount(job_id) == 0)
	    {		
		handle_job = true;
	    }
	    else
	    {
		p_shared_filter->NotifyJobDone(job_id, MS_STATUS_OK);
	    }
	    break;
	case E_JOB_OPERATION_UNDO:
	    if (p_shared_filter->GetJobRefCount(job_id) == 1)
	    {
		handle_job = true;
	    }
	    else
	    {
		p_shared_filter->NotifyJobUndone(job_id);
	    }		
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
    if (handle_job)
    {
	/* call the filter to do the job */
	p_shared_filter->DoHandleJob(job_id, operation, p_user_data);
    }
}



/*---------------------------------------------------------------------------*/
int SHARED_FILTER::GetIndexByAPIId(uint32_t API_call_id)
{
    int ret = SHARED_FILTER_INVALID_INDEX;
    for (uint32_t i=0; i<SHARED_FILTER_MAX_APIS; ++i)
    {
	if (m_APIs_status[i].API_call_id == API_call_id)
        {
	    ret = i;
	    break;
	}
    }
    return ret;
}
/*---------------------------------------------------------------------------*/
uint32_t SHARED_FILTER::GetAPIRefCount(uint32_t API_call_id)
/*!<
  \Description: Returns the number of times the give API_call_id was done
  \Parameters:
  \- job_id : ID of the job
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetAPIRefCount");

    int i = GetIndexByAPIId(API_call_id);
    uint32_t ret = 0;
    if(i != SHARED_FILTER_INVALID_INDEX)
    {
	ret = m_APIs_status[i].ref_count;
    }
    XDEBUG_TRACE1_2("API: %s has ref count of %d",
		    MS_APIIDToString(API_call_id),
		    ret);    
    return ret;
}


/*---------------------------------------------------------------------------*/
void SHARED_FILTER::NotifyAPIDone(
    uint32_t        API_call_id,
    MS_STATUS       result)
{
    XDEBUG_DEFINE_FUNC_INFO("NotifyAPIDone");
    int i;

    if (result == MS_STATUS_OK)
    {
	i = GetIndexByAPIId(API_call_id);
	if(i != SHARED_FILTER_INVALID_INDEX)
	{
	    ++m_APIs_status[i].ref_count;
	    XDEBUG_TRACE1_2("API: %s was incremented to ref count of %d",
			    MS_APIIDToString(API_call_id),
			    m_APIs_status[i].ref_count);
	}
	else
	{
	    /* if API was not found, register it now and set ref count to 1 */
	    i = GetIndexByAPIId(0); /* find empty slot */
	    if(i != SHARED_FILTER_INVALID_INDEX)
	    {
		m_APIs_status[i].API_call_id = API_call_id;
		m_APIs_status[i].ref_count = 1;
		XDEBUG_TRACE1_1("API: %s was registered and ref count set to 1",
				MS_APIIDToString(API_call_id));
	    }
	    else
	    {
		/* couldn't find empty spot */
		MS_ASSERT_ZERO("couldn't find empty spot in the API array");
	    }
	}	
    }
}

/*---------------------------------------------------------------------------*/
void SHARED_FILTER::NotifyAPIUndone(
    uint32_t        API_call_id)
{
    XDEBUG_DEFINE_FUNC_INFO("NotifyAPIUndone");
    int i = GetIndexByAPIId(API_call_id);
    
    if(i != SHARED_FILTER_INVALID_INDEX)
    {
	--m_APIs_status[i].ref_count;
	XDEBUG_TRACE1_2("API: %s was incremented to ref count of %d",
			MS_APIIDToString(API_call_id),
			m_APIs_status[i].ref_count);
	MS_ASSERT(m_APIs_status[i].ref_count >= 0);
    }
}

/*---------------------------------------------------------------------------*/

void SHARED_FILTER::HandleAPICall(
    uint32_t        API_call_id,
    SHARED_FILTER_API_OPERATION   operation,
    void*           API_params)
/*!<
  \Description: Handles the jobs for this filter
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines the size of the buffer to be allocated (kernel space)
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleAPICall");

    bool only_mark_done = true;
    uint32_t api_ref_count = GetAPIRefCount(API_call_id); 
    
    switch (operation)
    {
        case E_API_OPERATION_DO:
            if (api_ref_count == 0)
            {		
                only_mark_done = false;
                NotifyAPIDone(API_call_id, 
                        MS_STATUS_OK);
            }
            break;
        case E_API_OPERATION_UNDO:
            if (api_ref_count == 1)
            {		
                only_mark_done = false;
                NotifyAPIUndone(API_call_id);
            }
            else if (api_ref_count == 0)
            {
                MS_ASSERT_ZERO("UNDO operation was called while api_ref_count is 0. we'll only mark job done");
            }
            else
            {
                /* For MISRA compliance. */
            }
            break;
        case E_API_OPERATION_INVALID:
        case E_API_OPERATION_LAST:
            MS_ASSERT_ZERO("Invalid type of operation");
            break;
    }

	/* call the filter to do the job */
    DoHandleAPICall(API_call_id, 
		    operation, 
		    API_params,
		    only_mark_done);
    
}


/*---------------------------------------------------------------------------*/
void SHARED_FILTER::NotifyError(_in_ MS_STATUS ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("NotifyError");

    if (m_error_nfy_cb!= NULL)
    {
	XDEBUG_WARN1_0("SHARED_FILTER calling the error cb");
	m_error_nfy_cb(m_p_error_user_data, ms_status);
    }
    else
    {
	XDEBUG_TRACE1_0("There is an error in SHARED_FILTER, but nobudy is register to cb");
    }
}
/*---------------------------------------------------------------------------*/
void SHARED_FILTER::NotifyEvent(_in_ ITEM_EVENT *p_event)
{
    XDEBUG_DEFINE_FUNC_INFO("NotifyEvent");

    if (m_event_nfy_cb!= NULL)
    {
	XDEBUG_TRACE1_0("SHARED_FILTER calling the event cb");
	m_event_nfy_cb(m_p_event_user_data, p_event);
    }
    else
    {
	XDEBUG_TRACE1_0("There is an event in SHARED_FILTER, but nobudy is register to cb");
    }
}

/*---------------------------------------------------------------------------*/
MS_STATUS SHARED_FILTER::RaiseQueryReply(_in_ QUERY_FROM_FILTER    *p_query,
					 _out_ REPLY_TO_FILTER      *p_reply)
{
    XDEBUG_DEFINE_FUNC_INFO("RaiseQueryReply");
    MS_STATUS ms_status = MS_STATUS_OK;
    if (m_query_reply_nfy_cb!= NULL)
    {
        XDEBUG_TRACE2_0("SHARED_FILTER calling the query_reply cb");
        ms_status = m_query_reply_nfy_cb(m_p_query_reply_user_data, 
					 p_query, 
					 p_reply);
    }
    else
    {
        XDEBUG_TRACE1_0("There is a query_reply from SHARED_FILTER, but nobudy is register to cb");
	ms_status = MS_STATUS_ERROR;
    }
    return ms_status;
}


