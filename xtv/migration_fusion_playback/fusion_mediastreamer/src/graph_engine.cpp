/*
   Copyright (c) NDS Limited 2005
   P R O P R I E T A R Y  & C O N F I D E N T I A L
   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

/**
 *
 * @file   graph_engine.c
 * @author Gal Moshitch
 * @date   Thu Oct 12 13:01:50 2006
 *
 * @brief  Implementation of the graph engine
 *
 * All functions must be called for the event manager thread (or any other
 * thread as long as it is always from the same thread).
 *
 * The module does not have a thread.
 *
 */


/* #undef XDEBUG_CONFIG_COMPILE_LEVEL */
/* #define XDEBUG_CONFIG_COMPILE_LEVEL 7 */

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <string.h> /* for memset() */

/* project include files */
extern "C"{
#include "ms_xdebug.h"         /* for debug messages */
}
#include "graph_engine.hpp"
#include "ms_common.hpp"
extern "C"{
#include "graphs.h"
}

using namespace MSCPP;

/**
 * @brief checks if the given job requires do.
 */
#define IS_DO_REQUIRED(p_job_desc) \
    (((p_job_desc)->type == E_JOB_TYPE_DO) || \
     ((p_job_desc)->type == E_JOB_TYPE_DO_AND_UNDO))

/**
 * @brief Checks if the given job requires undo
 */
#define IS_UNDO_REQUIRED(p_job_desc) \
    (((p_job_desc)->type == E_JOB_TYPE_UNDO) || \
     ((p_job_desc)->type == E_JOB_TYPE_DO_AND_UNDO))


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_JOB_FILE_ID, "GRAPHENGINE");
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
void GRAPH_ENGINE::InitGraph(
    GRAPH                    *p_graph,
    const GRAPH_DESCRIPTION  *p_graph_description,
    void       	             *p_user_data,
    GraphStatusCB     	      graph_info_callback,
    HandleJobFunc             handle_job_func)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GRAPHENGINE_InitGraph");
    /* Error - no graph found  */
    MS_ASSERT(p_graph_description != NULL);

    XDEBUG_TRACE1_1("Initializing graph %s", p_graph_description->name);
 MS_ASSERT(p_graph_description->num_jobs <= MAX_JOBS_IN_GRAPH);

    memset(p_graph, 0, sizeof(GRAPH));
    p_graph->state = E_GRAPH_STATE_NOT_STARTED;
    p_graph->p_description = p_graph_description;
    p_graph->p_user_data = p_user_data;
    p_graph->graph_info_cb = graph_info_callback;
    p_graph->handle_job_func = handle_job_func;
}

/*===========================================================================*/
void GRAPH_ENGINE::DoGraph(
    GRAPH  *p_graph)
{
    GRAPH_EVENT event;

    event.type = E_GRAPH_EVENT_TYPE_DO_GRAPH;
    GraphFsm(p_graph, &event);
}

/*===========================================================================*/
void GRAPH_ENGINE::UndoGraph(
    GRAPH  *p_graph)
{
    GRAPH_EVENT event;

    event.type = E_GRAPH_EVENT_TYPE_UNDO_GRAPH;
    GraphFsm(p_graph, &event);
}

/*===========================================================================*/
void GRAPH_ENGINE::JobDone(
    GRAPH       *p_graph,
    uint32_t     job_id,
    MS_STATUS    result)
{
    GRAPH_EVENT event;

    event.type = E_GRAPH_EVENT_TYPE_JOB_DONE;
    event.u.job_done_event.job_id = job_id;
    event.u.job_done_event.result = result;

    GraphFsm(p_graph, &event);
}

/*===========================================================================*/
void GRAPH_ENGINE::JobUndone(
    GRAPH       *p_graph,
    uint32_t    job_id)
{
    GRAPH_EVENT event;

    event.type = E_GRAPH_EVENT_TYPE_JOB_UNDONE;
    event.u.job_done_event.job_id = job_id;

    GraphFsm(p_graph, &event);
}



/**
 * @brief FSM of a graph
 *
 * @param p_graph Pointer to the graph
 * @param p_event Pointer to the event
 */
void GRAPH_ENGINE::GraphFsm(
    _in_ GRAPH         *p_graph,
    _in_ const GRAPH_EVENT   *p_event)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("Fsm");

    XDEBUG_TRACE1_3("Graph name:%s state:%s event:%s",
		    p_graph->p_description->name,
		    GraphStateToString(p_graph->state),
		    GraphengineEventToString(p_event->type));

    MS_ASSERT((p_graph->state >= E_GRAPH_STATE_INVALID) &&
	      (p_graph->state <= E_GRAPH_STATE_LAST));

    /* handle the event according to the state */
    switch(p_graph->state)
    {
        case E_GRAPH_STATE_NOT_STARTED:
            HandleEventAtNotStartedState(p_graph, p_event);
            break;

        case E_GRAPH_STATE_DOING_JOBS:
            HandleEventAtDoingJobsState(p_graph, p_event);
            break;

        case E_GRAPH_STATE_DONE:
            HandleEventAtJobsDoneState(p_graph, p_event);
            break;

        case E_GRAPH_STATE_UNDOING_JOBS:
            HandleEventAtUndoingJobsState(p_graph, p_event);
            break;

        case E_GRAPH_STATE_STOP_B4_UNDOING:
            HandleEventAtStoppingB4UndoState(p_graph, p_event);
            break;

 	case E_GRAPH_STATE_STOP_DUE_2_ERROR:
	    HandleEventAtStoppingDueToError(p_graph, p_event);
	    break;

        case  E_GRAPH_STATE_ERROR:
            HandleEventAtErrorState(p_graph, p_event);
            break;

        case  E_GRAPH_STATE_UNDONE:
	    HandleEventAtUndoneState(p_graph, p_event);
            break;

	case E_GRAPH_STATE_INVALID:
	case E_GRAPH_STATE_LAST:
	    MS_ASSERT_ZERO("Invalid state\n");
	    /*ignore*/
	    break;

    }/* switch */
}



/**
 * @brief Set state in the Fsm
 *
 * @param p_graph Pointer to the graph
 * @param new_state The new state
 */
void GRAPH_ENGINE::GraphFsmSetState(
    _in_ GRAPH          *p_graph,
    _in_ GRAPH_STATE    new_state)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GraphFsmSetState");

    XDEBUG_TRACE1_3("Changing state in FSM of graph:%s from:%s to:%s",
		    p_graph->p_description->name,
                    GraphStateToString(p_graph->state),
                    GraphStateToString(new_state));

    p_graph->state = new_state;
}


/**
 * @brief Handle event at state E_GRAPH_STATE_NOT_STARTED
 *
 * @param p_graph Pointer to the graph
 * @param p_event Pointer to the event
 */
void GRAPH_ENGINE::HandleEventAtNotStartedState(
    _in_ GRAPH        *p_graph,
    _in_ const GRAPH_EVENT  *p_event)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleEventAtNotStartedState");

    MS_ASSERT((p_event->type >= E_GRAPH_EVENT_TYPE_INVALID) &&
	      (p_event->type <= E_GRAPH_EVENT_TYPE_LAST));

    switch(p_event->type)
    {
	case E_GRAPH_EVENT_TYPE_DO_GRAPH:
	    StartToDoGraph(p_graph);
	    break;

	case E_GRAPH_EVENT_TYPE_UNDO_GRAPH:
	    MS_ASSERT_ZERO("Nothing to undo, already in NOT_STARTED state");
	    /* ignore */
	    break;

	case E_GRAPH_EVENT_TYPE_JOB_DONE:
	    MS_ASSERT_ZERO("JOB_DONE not expectedat not started state");
	    /*ignore*/
	    break;

	case E_GRAPH_EVENT_TYPE_JOB_UNDONE:
	    MS_ASSERT_ZERO("JOB_UNDONE not expectedat not started state");
	    /*ignore*/
	    break;

	case E_GRAPH_EVENT_TYPE_INVALID:
	case E_GRAPH_EVENT_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid event\n");
	    break;
    }/* switch */

}

/**
 * @brief Handle event at state E_GRAPH_STATE_DOING_JOBS
 *
 * @param p_graph Pointer to the graph
 * @param p_event Pointer to the event
 */
void GRAPH_ENGINE::HandleEventAtDoingJobsState(
    _in_ GRAPH     		*p_graph,
    _in_ const GRAPH_EVENT    	*p_event)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleEventAtDoingJobsState");

    MS_ASSERT((p_event->type >= E_GRAPH_EVENT_TYPE_INVALID) &&
	      (p_event->type <= E_GRAPH_EVENT_TYPE_LAST));

    switch(p_event->type)
    {
	case E_GRAPH_EVENT_TYPE_JOB_DONE:
	    /* update that the job was done */
	    UpdateJobDone(
		p_graph,
		p_event->u.job_done_event.job_id,
		p_event->u.job_done_event.result);

	    /* if the engine is not running - resume it */
	    if (!p_graph->is_running)
	    {
		DoJobs(p_graph);
	    }
	    break;

	case E_GRAPH_EVENT_TYPE_UNDO_GRAPH:
	    /* raise the flag that undo was requested */
	    p_graph->undo_graph_pending = XTRUE;

	    /* if the engine is not running, resume it */
	    if (!p_graph->is_running)
	    {
		DoJobs(p_graph);
	    }
	    break;

	case E_GRAPH_EVENT_TYPE_DO_GRAPH:
	    MS_ASSERT_ZERO("Already doing jobs");
	    /* ignore */
	    break;

	case E_GRAPH_EVENT_TYPE_JOB_UNDONE:
	    MS_ASSERT_ZERO("JOB_UNDONE not expected");
	    /*ignore*/
	    break;

	case E_GRAPH_EVENT_TYPE_INVALID:
	case E_GRAPH_EVENT_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid event\n");
	    break;
    }/* switch */
}



/**
 * @brief Handle event at state E_GRAPH_STATE_DONE
 *
 * @param p_graph Pointer to the graph
 * @param p_event Pointer to the event
 */
void GRAPH_ENGINE::HandleEventAtJobsDoneState(
    _in_ GRAPH     		*p_graph,
    _in_ const GRAPH_EVENT    	*p_event)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleEventAtJobsDoneState");

    MS_ASSERT((p_event->type >= E_GRAPH_EVENT_TYPE_INVALID) &&
	      (p_event->type <= E_GRAPH_EVENT_TYPE_LAST));

    switch(p_event->type)
    {
	case E_GRAPH_EVENT_TYPE_UNDO_GRAPH:
	    StartToUndoGraph(p_graph);
	    break;

	case E_GRAPH_EVENT_TYPE_JOB_DONE:
	    MS_ASSERT_ZERO("Graph already done, JOB_DONE not expected");
	    break;

	case E_GRAPH_EVENT_TYPE_DO_GRAPH:
	    MS_ASSERT_ZERO("Graph already done, DO_GRAPH not expected");
	    break;

	case E_GRAPH_EVENT_TYPE_JOB_UNDONE:
	    MS_ASSERT_ZERO("Graph done, Did not start to undo graph "
			   "JOB_UNDONE not expected");
	    break;

	case E_GRAPH_EVENT_TYPE_INVALID:
	case E_GRAPH_EVENT_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid event\n");
	    break;
    }/* switch */
}


/**
 * @brief Handle event at state E_GRAPH_STATE_UNDONE
 *
 * @param p_graph Pointer to the graph
 * @param p_event Pointer to the event
 */
void GRAPH_ENGINE::HandleEventAtUndoneState(
    _in_ GRAPH     		*p_graph,
    _in_ const GRAPH_EVENT    	*p_event)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleEventAtUndoneState");

    MS_ASSERT((p_event->type >= E_GRAPH_EVENT_TYPE_INVALID) &&
	      (p_event->type <= E_GRAPH_EVENT_TYPE_LAST));

    switch(p_event->type)
    {
	case E_GRAPH_EVENT_TYPE_UNDO_GRAPH:
	    XDEBUG_TRACE1_1("Although graph is already undone, restart undoing graph: %s",
			    p_graph->p_description->name);
	    
	    /* change state */
	    GraphFsmSetState(p_graph, E_GRAPH_STATE_UNDOING_JOBS);

	    /* start doing jobs */
	    UndoJobs(p_graph);
	    break;

	case E_GRAPH_EVENT_TYPE_JOB_DONE:
	    MS_ASSERT_ZERO("Graph already undone, JOB_DONE not expected");
	    break;

	case E_GRAPH_EVENT_TYPE_DO_GRAPH:
	    MS_ASSERT_ZERO("Graph already undone, DO_GRAPH not expected");
	    break;

	case E_GRAPH_EVENT_TYPE_JOB_UNDONE:
	    MS_ASSERT_ZERO("Graph already undone, JOB_UNDONE not expected");
	    break;

	case E_GRAPH_EVENT_TYPE_INVALID:
	case E_GRAPH_EVENT_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid event\n");
	    break;
    }/* switch */
}

/**
 * @brief Handle event at state E_GRAPH_STATE_ERROR
 *
 * @param p_graph Pointer to the graph
 * @param p_event Pointer to the event
 */
void GRAPH_ENGINE::HandleEventAtErrorState(
    _in_ GRAPH     		*p_graph,
    _in_ const GRAPH_EVENT    	*p_event)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleEventAtErrorState");

    MS_ASSERT((p_event->type >= E_GRAPH_EVENT_TYPE_INVALID) &&
	      (p_event->type <= E_GRAPH_EVENT_TYPE_LAST));

    switch(p_event->type)
    {
	case E_GRAPH_EVENT_TYPE_UNDO_GRAPH:
	    /* get out of error state and start to undo graph */
	    StartToUndoGraph(p_graph);
	    break;

	case E_GRAPH_EVENT_TYPE_JOB_DONE:
	    MS_ASSERT_ZERO("In error state, all async jobs should "
			   "have been completed. JOB_DONE not epxected");
	    break;

	case E_GRAPH_EVENT_TYPE_DO_GRAPH:
	    MS_ASSERT_ZERO("Do Graph is not expected in error state");
	    break;

	case E_GRAPH_EVENT_TYPE_JOB_UNDONE:
	    MS_ASSERT_ZERO("Did not start to undo the graph yet, "
			   "JOB_UNDO not expected");
	    break;

	case E_GRAPH_EVENT_TYPE_INVALID:
	case E_GRAPH_EVENT_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid event\n");
	    break;
    }/* switch */
}

/**
 * @brief Handle event at state E_GRAPH_STATE_STOP_B4_UNDOING
 *
 * @param p_graph Pointer to the graph
 * @param p_event Pointer to the event
 */
void GRAPH_ENGINE::HandleEventAtStoppingB4UndoState(
    _in_ GRAPH     		*p_graph,
    _in_ const GRAPH_EVENT    	*p_event)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleEventAtStoppingB4UndoState");

    MS_ASSERT((p_event->type >= E_GRAPH_EVENT_TYPE_INVALID) &&
	      (p_event->type <= E_GRAPH_EVENT_TYPE_LAST));

    switch(p_event->type)
    {
	case E_GRAPH_EVENT_TYPE_JOB_DONE:
	    /* update that a job was done */
	    UpdateJobDone(
		p_graph,
		p_event->u.job_done_event.job_id,
		p_event->u.job_done_event.result);

	    /* sanity check */
	    MS_ASSERT(p_graph->undo_graph_pending);

	    /* check if there is at least one job that we are still doing */
	    if (!IsDoingUnabortableJobs(p_graph))
	    {
		/* continue to undo the graph */
		StartToUndoGraph(p_graph);
	    }
	    break;

	case E_GRAPH_EVENT_TYPE_UNDO_GRAPH:
	    MS_ASSERT_ZERO("Undo graph request is already pending");
	    break;

	case E_GRAPH_EVENT_TYPE_DO_GRAPH:
	    MS_ASSERT_ZERO("Cannot do graph after undo graph was requested "
			   "Not supported currently");
	    break;

	case E_GRAPH_EVENT_TYPE_JOB_UNDONE:
	    MS_ASSERT_ZERO("Did not yet start to undo the graph. "
			   "JOB_UNDO not expected");
	    break;

	case E_GRAPH_EVENT_TYPE_INVALID:
	case E_GRAPH_EVENT_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid event\n");
	    break;
    }/* switch */
}



/**
 * @brief Handle event at state E_GRAPH_STATE_STOP_DUE_2_ERROR
 *
 * @param p_graph Pointer to the graph
 * @param p_event Pointer to the event
 */
void GRAPH_ENGINE::HandleEventAtStoppingDueToError(
    _in_ GRAPH     		*p_graph,
    _in_ const GRAPH_EVENT    	*p_event)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleEventAtStoppingB4UndoState");

    MS_ASSERT((p_event->type >= E_GRAPH_EVENT_TYPE_INVALID) &&
	      (p_event->type <= E_GRAPH_EVENT_TYPE_LAST));

    switch(p_event->type)
    {
	case E_GRAPH_EVENT_TYPE_JOB_DONE:
	    /* update that a job was done */
	    UpdateJobDone(
		p_graph,
		p_event->u.job_done_event.job_id,
		p_event->u.job_done_event.result);

	    /* sanity check */
	    MS_ASSERT(p_graph->error_occured);

	    if (!IsDoingUnabortableJobs(p_graph))
	    {
		/* enter error state */
		GraphFsmSetState(p_graph, E_GRAPH_STATE_ERROR);

		/* notify client that graph reached error */
		p_graph->graph_info_cb(
		    p_graph->p_description->id,
		    E_GRAPH_INFO_ERROR,
		    p_graph->p_user_data);
	    }
	    break;

	case E_GRAPH_EVENT_TYPE_UNDO_GRAPH:
	    MS_ASSERT_ZERO("Undo graph request is already pending");
	    break;

	case E_GRAPH_EVENT_TYPE_DO_GRAPH:
	    MS_ASSERT_ZERO("Cannot do graph after undo graph was requested "
			   "Not supported currently");
	    break;

	case E_GRAPH_EVENT_TYPE_JOB_UNDONE:
	    MS_ASSERT_ZERO("Did not yet start to undo the graph. "
			   "JOB_UNDO not expected");
	    break;

	case E_GRAPH_EVENT_TYPE_INVALID:
	case E_GRAPH_EVENT_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid event\n");
	    break;
    }/* switch */
}

/**
 * @brief Handle event at state E_GRAPH_STATE_UNDOING_JOBS
 *
 * @param p_graph Pointer to the graph
 * @param p_event Pointer to the event
 */
void GRAPH_ENGINE::HandleEventAtUndoingJobsState(
    _in_ GRAPH     		*p_graph,
    _in_ const GRAPH_EVENT    	*p_event)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleEventAtUndoingJobsState");

    MS_ASSERT((p_event->type >= E_GRAPH_EVENT_TYPE_INVALID) &&
	      (p_event->type <= E_GRAPH_EVENT_TYPE_LAST));

    switch(p_event->type)
    {
	case E_GRAPH_EVENT_TYPE_JOB_UNDONE:
	    /* update that a job was done */
	    UpdateJobUndone(
		p_graph,
		p_event->u.job_undone_event.job_id);

	    /* if engine is not running - resume it */
	    if (!p_graph->is_running)
	    {
		UndoJobs(p_graph);
	    }
	    break;

	case E_GRAPH_EVENT_TYPE_JOB_DONE:
	    /* update that a job was done */
	    UpdateJobDone(
		p_graph,
		p_event->u.job_done_event.job_id,
		p_event->u.job_done_event.result);

	    /* if engine is not running - resume it */
	    if (!p_graph->is_running)
	    {
		UndoJobs(p_graph);
	    }
	    break;

	case E_GRAPH_EVENT_TYPE_UNDO_GRAPH:
	    MS_ASSERT_ZERO("Already undoing jobs, UNDO_GRAPH not expected");
	    break;

	case E_GRAPH_EVENT_TYPE_DO_GRAPH:
	    MS_ASSERT_ZERO("Undoing graph, DO_GRAPH not at this "
			   "stage is not supported");
	    break;

	case E_GRAPH_EVENT_TYPE_INVALID:
	case E_GRAPH_EVENT_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid event\n");
	    break;
    }/* switch */
}



/**
 * @brief Starts to do the graph
 *
 * @param p_graph Pointer to the graph to do.
 */
void GRAPH_ENGINE::StartToDoGraph(
    _in_ GRAPH 	         *p_graph)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("StartToDoGraph");

    unsigned int i;

    /*
       This function should only be called from
       E_GRAPH_STATE_NOT_STARTED state
    */
    MS_ASSERT(p_graph->state ==
	      E_GRAPH_STATE_NOT_STARTED);

    XDEBUG_TRACE1_1("Started doing graph: %s",
		    p_graph->p_description->name);

    /* change state */
    GraphFsmSetState(p_graph, E_GRAPH_STATE_DOING_JOBS);

    /* init jobs states */
    for (i=0 ; i<MAX_JOBS_IN_GRAPH ; ++i)
    {
	if (i<p_graph->p_description->num_jobs)
	{
	    p_graph->jobs_states[i] = E_JOB_STATE_NOT_STARTED;
	}
	else
	{
	    p_graph->jobs_states[i] = E_JOB_STATE_INVALID;
	}
    }

    /* start the engine */
    DoJobs(p_graph);
}

/**
 * @brief This is the function that is running when the engine is in
 *        E_GRAPH_STATE_DOING_JOBS state.
 *        Ths function is running a loop as long as there are jobs
 *        to do, It finds the next job to do and asks the job handler
 *        to do it. The function handles errors and a requests to undo
 *        the graph.
 *
 *        Since the graph engine does not have it's own thread, and uses the
 *        thread of the client to run, this function may need to return
 *        if there are no more jobs to do at that time. It needs to continue
 *        its work, when new events arrive (job done, error or undo request).
 *        In order to do this, the is_running flag indicates whether this
 *        function is running or not.
 *
 *        If the function is running, and event arrives, the function
 *        will handle the event on its next loop.
 *
 *        If the function is not running, the function should be called
 *        in order to continue the work.
 *
 * @param p_graph Pointer to the graph
 */
void GRAPH_ENGINE::DoJobs(
    _in_ GRAPH *p_graph)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DoJobs");

    int32_t            job_index;

    /*
       This function should only be called from
       E_GRAPH_STATE_NOT_STARTED state
    */
    MS_ASSERT(p_graph->state ==
	      E_GRAPH_STATE_DOING_JOBS);

    /* make sure we are not already running */
    MS_ASSERT(p_graph->is_running == XFALSE);

    /* raise the flag that indicates the this function is running */
    p_graph->is_running = XTRUE;

    /*
      while:
        there is a next job to do and
	error did not occur and
	undo was not requested yet
    */
    while (ShouldDoNextJob(p_graph, &job_index)) 
    {
	/*
	   if DO is not required - just mark as done (this marks
	   this job for undo in the future)
	*/
	if (!IS_DO_REQUIRED(&p_graph->p_description->jobs_descriptions[job_index]))
	{
	    ChangeJobState(p_graph, job_index, E_JOB_STATE_DONE);
	}
	else /* call the job handler */
	{
	    /* Change state of the job to DOING */
	    ChangeJobState(p_graph, job_index, E_JOB_STATE_DOING);

	    /* call the job handler */
	    p_graph->handle_job_func(
		p_graph->p_description->jobs_descriptions[job_index].id,
		E_JOB_OPERATION_DO,
		p_graph->p_user_data);
	}
    } /* end of loop */

    /* lower the flag indicating that this function is running */
    p_graph->is_running = XFALSE;

    /* if graph is done - notify client (won't enter if there is an job error) */
    if (AreAllJobsDone(p_graph))
    {
	/* change state */
	GraphFsmSetState(p_graph, E_GRAPH_STATE_DONE);

	/* notify client that graph is done */
	p_graph->graph_info_cb(
	p_graph->p_description->id,
	    E_GRAPH_INFO_DONE,
	    p_graph->p_user_data);
    }

    /* if there is an error occured */
    if (p_graph->error_occured)
    {
	/* if still doing jobs - wait for them to complete and then enter error */
	if (IsDoingUnabortableJobs(p_graph))
	{
	    XDEBUG_TRACE1_1("Stop doing graph: %s due to error",
			    p_graph->p_description->name);
	    GraphFsmSetState(p_graph, E_GRAPH_STATE_STOP_DUE_2_ERROR);
	}
	else /* otherwise we can enter error state immediately */
	{
	    GraphFsmSetState(p_graph, E_GRAPH_STATE_ERROR);

	    /* notify client that graph reached error */
	    p_graph->graph_info_cb(
		p_graph->p_description->id,
		E_GRAPH_INFO_ERROR,
		p_graph->p_user_data);
	}
    }

    /* if there was a request to undo the graph while we were running */
    if (p_graph->undo_graph_pending)
    {
	/*
	   if still doing jobs - wait for them to complete and then
	   start to undo the graph
	*/
	if (IsDoingUnabortableJobs(p_graph))
	{
	    XDEBUG_TRACE1_1("Stop doing graph: %s before undoing it",
			    p_graph->p_description->name);

	    /* change state */
	    GraphFsmSetState(p_graph, E_GRAPH_STATE_STOP_B4_UNDOING);
	}
	else /* otherwise start to undo the graph immediately */
	{
	    StartToUndoGraph(p_graph);
	}
    }
}

/**
 * @brief Check if next job in the graph should be run:
 *        1. error did not occur and.
 *        2. undo was not requested yet.
 *        3. there is a next job to do and.
 *        if not - return false. else - return true and the next job index. 
 *        MSCQ1094378_KW_MISRA.LOGIC.SIDEEFF.
 *
 * @param p_graph Pointer to the graph.
 * @param job_index  index of next job to run.
 */
XBOOL GRAPH_ENGINE::ShouldDoNextJob(
    _in_ GRAPH *p_graph,
    _out_ int32_t  *job_index)
{
    XBOOL ret = XFALSE;

    if (!p_graph->error_occured && !p_graph->undo_graph_pending){
	if ((*job_index = GetIndexOfNextJobToDo(p_graph)) >= 0)
	{
	    ret = XTRUE;
	}
    }
    return ret;
}

/**
 * @brief Updates that a job is done and raises the error flag if an error
 *        occured.
 *
 * @param p_graph Pointer to the graph.
 * @param job_id  Id of the job that was done.
 * @param result  Result of the do operation.
 */
void GRAPH_ENGINE::UpdateJobDone(
    _in_ GRAPH *p_graph,
    _in_ uint32_t   job_id,
    _in_ MS_STATUS  result)

{

    /* get in the index of the job */
    int32_t job_index = 0 ;

    XDEBUG_DEFINE_FUNC_INFO_STATIC("UpdateJobDone");
    job_index = GetJobIndexByJobID(p_graph,job_id);
    /* santiy checks */
    MS_ASSERT(job_index >= 0);

    if(job_index == -1)
    {
	return;
    }

    MS_ASSERT(
	(p_graph->state == E_GRAPH_STATE_DOING_JOBS) ||
	(p_graph->state == E_GRAPH_STATE_STOP_B4_UNDOING) ||
	(p_graph->state == E_GRAPH_STATE_STOP_DUE_2_ERROR) ||
	((p_graph->state == E_GRAPH_STATE_UNDOING_JOBS) &&
	 (p_graph->p_description->jobs_descriptions[job_index].is_abortable)));

    /* update the job state according to the result */
    if (result == MS_STATUS_OK)
    {
	/* if undo was already requested - change to undoing */
	if (p_graph->jobs_states[job_index] == E_JOB_STATE_DOING_UNDO_REQUESTED)
	{
	    ChangeJobState(p_graph, job_index, E_JOB_STATE_UNDOING);
	}
	else /* otherwise change to done */
	{
	    ChangeJobState(p_graph, job_index, E_JOB_STATE_DONE);
	}
    }
    else
    {
	/*
	  in case of an error - change to error regardless of wether undo
	  was requested or not (the job handler should not raise JobUndone
	  if it reached an error since the job was never completed
	*/
	XDEBUG_ERR1_2("job %s failed, error=%s",
		      MS_JobIDToString(job_id),
		      MS_COMMON::StatusToString(result));
	ChangeJobState(p_graph, job_index, E_JOB_STATE_ERROR);
	/* raise the error flag */
	p_graph->error_occured = XTRUE;
	p_graph->last_error = result;
    }
}


/**
 * @brief Starts to undo the graph.
 **
 * @param p_graph Pointer to the graph.
 */
void GRAPH_ENGINE::StartToUndoGraph(
    _in_ GRAPH *p_graph)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("StartToUndoGraph");

    /*
       This function should only be called from
       E_GRAPH_STATE_DONE or E_GRAPH_STATE_ERROR or
       E_GRAPH_STATE_STOP_B4_UNDOING states
    */
    MS_ASSERT((p_graph->state == E_GRAPH_STATE_DONE)||
	      (p_graph->state == E_GRAPH_STATE_ERROR) ||
	      (p_graph->state == E_GRAPH_STATE_DOING_JOBS) ||
	      (p_graph->state == E_GRAPH_STATE_STOP_B4_UNDOING));

    /*
      This function should only be called if undo was requested and there
      are no jobs in doing state that do not support abort.
    */
    MS_ASSERT(!IsDoingUnabortableJobs(p_graph));

    XDEBUG_TRACE1_1("Start undoing graph: %s",
		    p_graph->p_description->name);

    /* change state */
    GraphFsmSetState(p_graph, E_GRAPH_STATE_UNDOING_JOBS);

    /* start doing jobs */
    UndoJobs(p_graph);
}


/**
 * @brief This is the function that is running when the engine is in
 *        E_GRAPH_STATE_UNDOING_JOBS state.
 *
 *        Ths function is running a loop as long as there are jobs
 *        to undo. It finds the next job to undo asks the job handler
 *        to undo it.
 *
 *        Since the graph engine does have it's own thread, and uses the
 *        thread of the client to run, this function may need to return
 *        if there are no more jobs to undo at that time. It needs to continue
 *        its work, when another job is undone.
 *        In order to do this, the is_running flag indicates whether this
 *        function is running or not.
 *
 *        If the function is running, and event arrives, the function
 *        will handle the event on its next loop.
 *
 *        If the function is not running, the function should be called
 *        in order to continue the work.
 *
 * @param p_graph Pointer to the graph
 */
void GRAPH_ENGINE::UndoJobs(
    _in_ GRAPH *p_graph)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("UndoJobs");

    int32_t            job_index;

    /*
       This function should only be called from
       E_GRAPH_STATE_UNDOING_JOBS state
    */
    MS_ASSERT(p_graph->state == E_GRAPH_STATE_UNDOING_JOBS);

    /* raise the flag that indicates that this function is called */
    p_graph->is_running = XTRUE;

    /* while there is a next job to do and undo was not requested yet */
    while ( (job_index = GetIndexOfNextJobToUndo(p_graph)) >= 0)
    {
	/* if we do not need to undo the job - just mark it as undone */
	if (!IS_UNDO_REQUIRED(&p_graph->p_description->jobs_descriptions[job_index]))
	{
	    ChangeJobState(p_graph, job_index, E_JOB_STATE_UNDONE);
	}
	else /* call the job handler to undo the job */
	{
	    /* Change state of the job to UNDOING */
	    if (p_graph->jobs_states[job_index] == E_JOB_STATE_DONE)
	    {
		ChangeJobState(p_graph, job_index, E_JOB_STATE_UNDOING);
	    }
	    else
	    {
		ChangeJobState(p_graph, job_index, E_JOB_STATE_DOING_UNDO_REQUESTED);
	    }

	    /* call the job handler */
	    p_graph->handle_job_func(
		p_graph->p_description->jobs_descriptions[job_index].id,
		E_JOB_OPERATION_UNDO,
		p_graph->p_user_data);
	}
    }

    /* lower the flag indicating that this function is running */
    p_graph->is_running = XFALSE;

    /* if graph is done - notify client */
    if (AreAllJobsUndone(p_graph))
    {
	/* change state */
	GraphFsmSetState(p_graph, E_GRAPH_STATE_UNDONE);

	/* notify client that graph is undone */
	p_graph->graph_info_cb(
	    p_graph->p_description->id,
	    E_GRAPH_INFO_UNDONE,
	    p_graph->p_user_data);
    }

}


/**
 * @brief Updates that a job is undone
 *
 * @param p_graph Pointer to the graph.
 * @param job_id  The id of the job that is undone.
 */
void GRAPH_ENGINE::UpdateJobUndone(
    _in_ GRAPH *p_graph,
    _in_ uint32_t   job_id)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("UpdateJobUndone");

    int32_t job_index = GetJobIndexByJobID(p_graph, job_id);

    /* santiy checks */
    MS_ASSERT(job_index >= 0);
    MS_ASSERT(p_graph->state == E_GRAPH_STATE_UNDOING_JOBS);
    if(job_index == -1)
    {
	return ;
    }
    ChangeJobState(p_graph, job_index, E_JOB_STATE_UNDONE);
}

/**
 * @brief Changes the state of the job with the given job index, to the given
 *        next_state.
 *        If the next stage is not valid according to the job life cycle, the
 *        function will not change the state and will return False. If it is
 *        valid, the function will change the state and will return True.
 *
 *        See graph_engine.mdl to see the job state life cycle.
 *
 * @param p_graph Pointer to the graph in which the job changes state.
 * @param job_index Index of the job to change its state.
 * @param next_state The next state of the job
 *
 * @return XTRUE if the state was changed.
 */
XBOOL GRAPH_ENGINE::ChangeJobState(
    _in_ GRAPH    *p_graph,
    _in_ uint32_t  job_index,
    _in_ JOB_STATE next_state)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ChangeJobState");

    const JOB_DESCRIPTION *p_job_desc =
	&p_graph->p_description->jobs_descriptions[job_index];
    XBOOL is_valid = XFALSE;

    switch (p_graph->jobs_states[job_index])
    {
	case E_JOB_STATE_NOT_STARTED:
	    MS_ASSERT(
		(next_state == E_JOB_STATE_DOING) ||
		((next_state == E_JOB_STATE_DONE) && !IS_DO_REQUIRED(p_job_desc)));
	    if ((next_state == E_JOB_STATE_DOING) ||
		((next_state == E_JOB_STATE_DONE) && !IS_DO_REQUIRED(p_job_desc)))
	    {
		is_valid = XTRUE;
	    }
	    break;

	case E_JOB_STATE_DOING:
	    MS_ASSERT(
		((next_state == E_JOB_STATE_DONE) ||
		 (next_state == E_JOB_STATE_ERROR) ||
		 ((next_state == E_JOB_STATE_DOING_UNDO_REQUESTED) &&
		  (p_job_desc->is_abortable == XTRUE))));

	    if ((next_state == E_JOB_STATE_DONE) ||
		(next_state == E_JOB_STATE_ERROR) ||
		((next_state == E_JOB_STATE_DOING_UNDO_REQUESTED) &&
		 (p_job_desc->is_abortable == XTRUE)))
	    {
		is_valid = XTRUE;
	    }
	    break;

	case E_JOB_STATE_DONE:
	    MS_ASSERT(
		((next_state == E_JOB_STATE_UNDOING) ||
		 ((next_state == E_JOB_STATE_UNDONE) && !IS_UNDO_REQUIRED(p_job_desc))));
	    if ((next_state == E_JOB_STATE_UNDOING) ||
		((next_state == E_JOB_STATE_UNDONE) && !IS_UNDO_REQUIRED(p_job_desc)))
	    {
		is_valid = XTRUE;
	    }
	    break;

	case E_JOB_STATE_DOING_UNDO_REQUESTED:
	    if ((next_state == E_JOB_STATE_ERROR) ||
		(next_state == E_JOB_STATE_UNDOING) ||
		(next_state == E_JOB_STATE_UNDONE))
	    {
		is_valid = XTRUE;
	    }
	    break;

	case E_JOB_STATE_UNDOING:
	    if (next_state == E_JOB_STATE_UNDONE)
	    {
		is_valid = XTRUE;
	    }
	    break;

	case E_JOB_STATE_UNDONE:
	    MS_ASSERT_ZERO("Job should not change its state once "
			   "it reached undone state");
	    break;

	case E_JOB_STATE_ERROR:
	    MS_ASSERT_ZERO("Job should not change its state once "
			   "it reached error state");
	    break;

	case E_JOB_STATE_INVALID:
	case E_JOB_STATE_LAST:
	    MS_ASSERT_ZERO("Invalid state");
	    break;

    }

    /* change the state if we found it to be valid */
    if (is_valid)
    {
	XDEBUG_TRACE1_3("Changing job %s state from %s to %s",
			p_graph->p_description->jobs_descriptions[job_index].name,
			JobStateToString(p_graph->jobs_states[job_index]),
			JobStateToString(next_state));
	p_graph->jobs_states[job_index] = next_state;
	return XTRUE;
    }
    return XFALSE;
}


/**
 * @brief Returns the index of the next job to do or -1 if not job can be done
 *        at this time
 *
 * @param p_graph Pointer to the graph.
 *
 * @return the index of the next job to do or -1 if not job can be done
 *         at this time
 */
int32_t GRAPH_ENGINE::GetIndexOfNextJobToDo(
    _in_ GRAPH *p_graph)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetIndexOfNextJobToDo");

    unsigned int i;
    unsigned int j;
    int job_index;
    XBOOL can_do_job;

    /* go over all the jobs in the graph */
    for (i=0 ; i<p_graph->p_description->num_jobs ; ++i)
    {
	/* if the job has not started */
	if (p_graph->jobs_states[i] == E_JOB_STATE_NOT_STARTED)
	{
	    /* If all predecessors are of this job are satisfied, we can do this job */
	    can_do_job = XTRUE;
	    for (j=0 ; (j<p_graph->p_description->jobs_descriptions[i].num_predecessors) && can_do_job; ++j)
	    {
		job_index = GetJobIndexByJobID(
		    p_graph,
		    p_graph->p_description->jobs_descriptions[i].pred_id_list[j]);
		MS_ASSERT(job_index >= 0);
		if(job_index < 0 )
		{
		    continue;
		}
		/* we can do this job only if all predecessors jobs are done */
		can_do_job = IsPredessorJobSatisfied(p_graph, job_index);
	    }
	    if (can_do_job)
	    {
		return i;
	    }
	}
    }
    return -1;
}

/**
 * @brief Returns the index of the next job to undo, or -1 if no jobs can
 *        be undone at this time.
 *
 * @param p_graph Pointer to the graph.
 *
 * @return the index of the next job to undo, or -1 if no jobs can
 *         be undone at this time.
 */
int32_t GRAPH_ENGINE::GetIndexOfNextJobToUndo(
    _in_ GRAPH *p_graph)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetIndexOfNextJobToUndo");

    unsigned int i;
    unsigned int j;
    int job_index;
    XBOOL can_undo_job;

    /* go over all the jobs in the graph */
    for (i=0 ; i<p_graph->p_description->num_jobs ; ++i)
    {
	/* if the job can potentialy be undone */
	if ((p_graph->jobs_states[i] == E_JOB_STATE_DONE) ||
	    ((p_graph->jobs_states[i] == E_JOB_STATE_DOING) &&
	     p_graph->p_description->jobs_descriptions[i].is_abortable))
	{
	    /* if all successors are satisified, then we can undo this job */
	    can_undo_job = XTRUE;
	    for (j=0 ; (j<p_graph->p_description->jobs_descriptions[i].num_successors) && can_undo_job; ++j)
	    {
		job_index = GetJobIndexByJobID(
		    p_graph,
		    p_graph->p_description->jobs_descriptions[i].succ_id_list[j]);
		MS_ASSERT(job_index >= 0);

		if(job_index < 0 )
		{
		    continue;
		}

		/*
		   we can do this job only if all successors jobs are satisfied
		   - we do not need to first undo them
		*/
		can_undo_job = IsSuccessorJobSatisfied(p_graph, job_index);

	    }
	    if (can_undo_job)
	    {
		return i;
	    }
	}
    }
    return -1;
}


/**
 * @brief Returns true if the job at the given index, is satisfied as a predessor.
 *        this only happens if the job is in DONE state. When checking predessors list,
 *        we expect to find jobs only be at state NOT_STARTED, DOING or DONE.
 *
 * @param p_graph Pointer to the graph.
 * @param job_index Index of the job to check.
 *
 * @return True if the job at the given index is satisfied as a
 *         predecessor in the graph.
 */
XBOOL GRAPH_ENGINE::IsPredessorJobSatisfied(
    _in_ const GRAPH *p_graph,
    _in_ int32_t job_index)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("IsPredessorJobSatisfied");

    switch (p_graph->jobs_states[job_index])
    {
	case E_JOB_STATE_NOT_STARTED:
	case E_JOB_STATE_DOING:
	    return XFALSE;

	case E_JOB_STATE_DONE:
	    return XTRUE;

	case E_JOB_STATE_DOING_UNDO_REQUESTED:
	    MS_ASSERT_ZERO("Did not expect to find a job in "
			   "DOING_UNDO_REQUESTED state "
			   "while checking if predecessor is satisfied");
	    break;

	case E_JOB_STATE_UNDOING:
	    MS_ASSERT_ZERO("Did not expect to find a job in UNDOING state "
			   "while checking if predecessor is satisfied");
	    break;

	case E_JOB_STATE_UNDONE:
	    MS_ASSERT_ZERO("Did not expect to find a job in UNDONE state "
			   "while checking if predecessor is satisfied");
	    break;

	case E_JOB_STATE_ERROR:
	    MS_ASSERT_ZERO("Did not expect to find a job in ERROR state "
			   "while checking if predecessor is satisfied");
	    break;

	case E_JOB_STATE_INVALID:
	case E_JOB_STATE_LAST:
	    MS_ASSERT_ZERO("invalid job state");
	    break;
    }
    return XFALSE;
}

/**
 * @brief Returns true if the job at the given index, is satisfied as a succesor.
 *        this only happens if the job is in UNDONE, ERROR or NOT_STARTED states.
 *        When checking successors list, we expect to find jobs only be at states
 *        UNDONE, ERROR, NOT_STARTED, DONE, UNDOING or DOING_UNDO_REQUESTED.
 *
 * @param p_graph Pointer to the graph.
 * @param job_index Index of the job to check.
 *
 * @return True if the job at the given index is satisfied as a
 *         successor in the graph.
 */
XBOOL GRAPH_ENGINE::IsSuccessorJobSatisfied(
    _in_ const GRAPH *p_graph,
    _in_ int32_t      job_index)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("IsSuccessorJobSatisfied");

    switch (p_graph->jobs_states[job_index])
    {
	case E_JOB_STATE_DONE:
	case E_JOB_STATE_UNDOING:
	case E_JOB_STATE_DOING_UNDO_REQUESTED:
	    return XFALSE;

	case E_JOB_STATE_UNDONE:
	case E_JOB_STATE_ERROR:
	case E_JOB_STATE_NOT_STARTED:
	    return XTRUE;

	case E_JOB_STATE_DOING:
	    MS_ASSERT_ZERO("Did not expect to find a job in DOING state "
			   "while searching for a job to undo");
	    break;

	case E_JOB_STATE_INVALID:
	case E_JOB_STATE_LAST:
	    MS_ASSERT_ZERO("invalid job state");
	    break;
    }
    return XTRUE;
}


/**
 * @brief Returns the index of a job with the given job id. The index of the job
 *        is defined by its index in the graph description.
 *
 * @param p_graph Pointer to the graph.
 * @param job_id  Id of the job.
 *
 * @return the index of a job with the given job id.
 */
int32_t GRAPH_ENGINE::GetJobIndexByJobID(
    _in_ const GRAPH *p_graph,
    _in_ uint32_t     job_id)
{
    unsigned int i;

    for (i=0 ; i<p_graph->p_description->num_jobs ; ++i)
    {
	if (p_graph->p_description->jobs_descriptions[i].id == job_id)
	{
	    return i;
	}
    }

    return -1;
}

/**
 * @brief Returns true if all the jobs in the graph are DONE.
 *
 * @param p_graph Pointer to the graph.
 *
 * @return true if all the jobs in the graph are DONE.
 */
XBOOL GRAPH_ENGINE::AreAllJobsDone(
    _in_ const GRAPH *p_graph)
{
    unsigned int i;

    for (i=0 ; i<p_graph->p_description->num_jobs ; ++i)
    {
	if (p_graph->jobs_states[i] != E_JOB_STATE_DONE)
	{
	    return XFALSE;
	}
    }
    return XTRUE;
}


/**
 * @brief Returns true if all the jobd in the graph that required undo
 *        are undone
 *
 * @param p_graph Pointer to the graph.
 *
 * @return true if all the jobd in the graph that required undo are undone
 */
XBOOL GRAPH_ENGINE::AreAllJobsUndone(
    _in_ const GRAPH *p_graph)
{
    unsigned int i;

    for (i=0 ; i<p_graph->p_description->num_jobs ; ++i)
    {
	if ((p_graph->jobs_states[i] != E_JOB_STATE_UNDONE) &&
	    (p_graph->jobs_states[i] != E_JOB_STATE_ERROR) &&
	    (p_graph->jobs_states[i] != E_JOB_STATE_NOT_STARTED))
	{
	    return XFALSE;
	}
    }
    return XTRUE;
}

/**
 * @brief Returns true if the graph has jobs in DOING state that do not support
 *        abort.
 *
 * @param p_graph Pointer to the graph.
 *
 * @return true if the graph has jobs in DOING state that do not support abort.
 */
XBOOL GRAPH_ENGINE::IsDoingUnabortableJobs(
    _in_ const GRAPH *p_graph)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("IsDoingUnabortableJobs");

    unsigned int i;

    /* check if there is at least one job that we are still doing */
    for (i=0 ; i<p_graph->p_description->num_jobs ; ++i)
    {
	MS_ASSERT(
	    (p_graph->jobs_states[i] == E_JOB_STATE_DONE) ||
	    (p_graph->jobs_states[i] == E_JOB_STATE_NOT_STARTED) ||
	    (p_graph->jobs_states[i] == E_JOB_STATE_ERROR) ||
	    (p_graph->jobs_states[i] == E_JOB_STATE_DOING));

	if ((p_graph->jobs_states[i] == E_JOB_STATE_DOING) &&
	    !p_graph->p_description->jobs_descriptions[i].is_abortable)
	{
	    return XTRUE;
	}
    }

    /* we did not find any such job - return false */
    return XFALSE;
}

/*---------------------------------------------------------------------------*/
/*                 ToString functions                                        */
/*---------------------------------------------------------------------------*/


/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)

/**
 * @brief Returns a string representation of the given graph state.
 *
 * @param state state of a graph.
 *
 * @return a string representation of the given graph state.
 */
const char* GRAPH_ENGINE::GraphStateToString(
    _in_ GRAPH_STATE state)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GraphStateToString");

    switch (state)
    {
	case E_GRAPH_STATE_INVALID:
	    return "E_GRAPH_STATE_INVALID";
	case E_GRAPH_STATE_NOT_STARTED:
	    return "E_GRAPH_STATE_NOT_STARTED";
	case E_GRAPH_STATE_DOING_JOBS:
	    return "E_GRAPH_STATE_DOING_JOBS";
	case E_GRAPH_STATE_DONE:
	    return "E_GRAPH_STATE_DONE";
	case E_GRAPH_STATE_UNDOING_JOBS:
	    return "E_GRAPH_STATE_UNDOING_JOBS";
	case E_GRAPH_STATE_STOP_B4_UNDOING:
	    return "E_GRAPH_STATE_STOP_B4_UNDOING";
	case E_GRAPH_STATE_STOP_DUE_2_ERROR:
	    return "E_GRAPH_STATE_STOP_DUE_2_ERROR";
	case E_GRAPH_STATE_ERROR:
	    return "E_GRAPH_STATE_ERROR";
	case E_GRAPH_STATE_UNDONE:
	    return "E_GRAPH_STATE_UNDONE";
	case E_GRAPH_STATE_LAST:
	    return "E_GRAPH_STATE_LAST";
    }

    MS_ASSERT_ZERO("Invalid state to print");
    return "Illegal GRAPH_STATE";
}

/**
 * @brief A string representation of the given graph engine event.
 *
 * @param event a graph engine event.
 *
 * @return A string representation of the given graph engine event.
 */
const char* GRAPH_ENGINE::GraphengineEventToString(
    _in_ GRAPH_EVENT_TYPE event)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GraphengineEventToString");

    switch (event)
    {
	case E_GRAPH_EVENT_TYPE_INVALID:
	    return "E_GRAPH_EVENT_TYPE_INVALID";
	case E_GRAPH_EVENT_TYPE_DO_GRAPH:
	    return "E_GRAPH_EVENT_TYPE_DO_GRAPH";
	case E_GRAPH_EVENT_TYPE_UNDO_GRAPH:
	    return "E_GRAPH_EVENT_TYPE_UNDO_GRAPH";
	case E_GRAPH_EVENT_TYPE_JOB_DONE:
	    return "E_GRAPH_EVENT_TYPE_JOB_DONE";
	case E_GRAPH_EVENT_TYPE_JOB_UNDONE:
	    return "E_GRAPH_EVENT_TYPE_JOB_UNDONE";
	case E_GRAPH_EVENT_TYPE_LAST:
	    return "E_GRAPH_EVENT_TYPE_LAST";
    }

    MS_ASSERT_ZERO("Invalid state to print");
    return "Illegal GRAPH_EVENT_TYPE";
}

/**
 * @brief A string representation of the given job state.
 *
 * @param state State of a job.
 *
 * @return A string representation of the given job state.
 */
const char* GRAPH_ENGINE::JobStateToString(
    _in_ JOB_STATE state)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("JobStateToString");

    switch (state)
    {
	case E_JOB_STATE_INVALID:
	    return "E_JOB_STATE_INVALID";
	case E_JOB_STATE_NOT_STARTED:
	    return "E_JOB_STATE_NOT_STARTED";
	case E_JOB_STATE_DOING:
	    return "E_JOB_STATE_DOING";
	case E_JOB_STATE_DONE:
	    return "E_JOB_STATE_DONE";
	case E_JOB_STATE_DOING_UNDO_REQUESTED:
	    return "E_JOB_STATE_DOING_UNDO_REQUESTED";
	case E_JOB_STATE_UNDOING:
	    return "E_JOB_STATE_UNDOING";
	case E_JOB_STATE_UNDONE:
	    return "E_JOB_STATE_UNDONE";
	case E_JOB_STATE_ERROR:
	    return "E_JOB_STATE_ERROR";
	case E_JOB_STATE_LAST:
	    return "E_JOB_STATE_LAST";
    }

    MS_ASSERT_ZERO("Invalid state to print");
    return "Illegal JOB_STATE";
}

#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

