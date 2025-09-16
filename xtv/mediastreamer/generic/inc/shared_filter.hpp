/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: shared_filter filter header file

  ===========================================================================

\*****************************************************************************/

#ifndef SHARED_FILTER_H
#define SHARED_FILTER_H


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */


#include "item.hpp"
#include "ms_utils.hpp"

#ifdef __cplusplus
extern "C" {
#endif

#include "ms_port.h" /* for NDS_MAX_DEV_LENGTH */
#include "ms_types.h"
#ifdef __cplusplus
}
#endif


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* Defines how many jobs the afilter should monitor.
   Today the filter has less then 32 jobs, if jobs are added the define
   should have a larger value to make sure all jobs can be monitored
   in the m_jobs_status array */
#define SHARED_FILTER_MAX_JOBS 32

/* Defines how many APIs the a filter should handle.
   Today the filter has less then 32 APIs, if APIs are added the define
   should have a larger value to make sure all APIs can be monitored
   in the m_APIs_status array */
#define SHARED_FILTER_MAX_APIS 32

#define SHARED_FILTER_INVALID_INDEX -1

namespace MSCPP
{
        
    enum SHARED_FILTER_API_OPERATION {
	E_API_OPERATION_INVALID = 0,
	E_API_OPERATION_DO,
	E_API_OPERATION_UNDO,
	E_API_OPERATION_LAST
    };
    
/* used for monitoring the APIs that were done */
    struct API_STATUS{
	uint32_t   API_call_id;
	uint32_t   ref_count;
    };

    
/* SHARED_FILTER object */
    class SHARED_FILTER : public MS_FILTER
    {
    public:
	
	/**
         * @brief class constructor
         *
         */
	SHARED_FILTER(TRACE_ASSOCIATION *p_parent);
	/** 
	 * @brief class destructor
	 * 
	 */
	virtual ~SHARED_FILTER();
	
	/** 
	 * @brief Set the item which is now running jobs. Job Done/Undone will
	 * be returned to this item.
	 * 
	 * @param p_item Pointer to the item which is about to do/undo jobs.
	 * 
	 * @temporal synchronous, immediate
	 */
	void SetItemRunningJobs(_in_ ITEM *p_item);
	
	/** 
	 * @brief register error notification callback, which will be called upon error
	 * 
	 * @param p_user_data user data of the user 
	 * @param error_cb function to be called when error occur 
	 * 
	 * @temporal synchronous, immediate
	 */
	void RegisterErrorNfyCb(_in_ void           *p_user_data,
				_in_ ERROR_NFY_CB 	 error_cb);
	
	/** 
	 * @brief register event notification callback, which will be called upon event
	 * 
	 * @param p_user_data user data of the user 
	 * @param event_cb function to be called when error occur 
	 * 
	 * @temporal synchronous, immediate
	 */
	void RegisterEventNfyCb(_in_ void           *p_user_data,
				_in_ EVENT_NFY_CB 	 event_cb);
	void RegisterQueryReplyNfyCb(_in_ void          *p_user_data,
				     _in_ QUERY_REPLY_CB query_reply_cb);
	void HandleAPICall(
	    uint32_t        API_call_id,
	    SHARED_FILTER_API_OPERATION   operation,
	    void*           API_params);

    protected:		
		
	/* jobs status - since the filter is shared it should only do the job
	   on the first time it is called - afterwards it just return OK and raise the reference count.
	   Similary for undo - it should only decrease the reference count and undo the job when the counter
	   reaches zero */
	JOB_STATUS 	m_jobs_status[SHARED_FILTER_MAX_JOBS];

	/* APIs status - since the filter is shared it should only do the API
	   on the first time it is called - afterwards it just return OK and raise the reference count.
	   Similary for undo - it should only decrease the reference count and undo the API when the counter
	   reaches zero */
	API_STATUS 	m_APIs_status[SHARED_FILTER_MAX_APIS];
	
	void 		*m_p_error_user_data;
	ERROR_NFY_CB 	 m_error_nfy_cb;
	
	void 		*m_p_event_user_data;
	EVENT_NFY_CB 	 m_event_nfy_cb;
	
	void 		*m_p_query_reply_user_data;
	QUERY_REPLY_CB 	 m_query_reply_nfy_cb;

/* functions	 */
	void NotifyError(_in_ MS_STATUS ms_status);
	void NotifyEvent(_in_ ITEM_EVENT *p_event);
	MS_STATUS RaiseQueryReply(_in_ QUERY_FROM_FILTER    *p_query,
				  _out_ REPLY_TO_FILTER      *p_reply);
	
	int GetIndexByJobId(uint32_t job_id);
	uint32_t GetJobRefCount(uint32_t job_id);
	void NotifyJobDone(
	    uint32_t        job_id,
	    MS_STATUS       result);
	void NotifyJobUndone(
	    uint32_t        job_id);
	
	static void HandleJob(
	    uint32_t        job_id,
	    JOB_OPERATION   operation,
	    void           *p_user_data);

        static void HandleJobWithRefCount(
            uint32_t        job_id,
            JOB_OPERATION   operation,
            void           *p_user_data);

	int GetIndexByAPIId(uint32_t API_call_id);
	uint32_t GetAPIRefCount(uint32_t API_call_id);
	void NotifyAPIDone(
	    uint32_t        API_call_id,
	    MS_STATUS       result);

	void NotifyAPIUndone(
	    uint32_t        API_call_id);
	
/* virtual functions */
	virtual void DoHandleJob(uint32_t        job_id,
				 JOB_OPERATION   operation,
				 void           *p_user_data) = 0;

	virtual void DoHandleAPICall(uint32_t        API_call_id,
				     SHARED_FILTER_API_OPERATION   operation,
				     void*           API_params) = 0;	

	virtual void DoNotHandleAPICall(uint32_t        API_call_id,
				     SHARED_FILTER_API_OPERATION   operation,
				     void*           API_params) = 0;	

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
	virtual const char* MS_APIIDToString(uint32_t        API_call_id) = 0;
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

	/* pointer to current running job item - this pointer should be valid 
	   only while doing graph as remux should return to item with jobdone API with p_item 
	   this p_item shouldn't be use for any other purpuse- as we can't no if it valid or not. */
	ITEM               *m_p_item_running_jobs;	
    };
};
#endif /* SHARED_FILTER_H */
