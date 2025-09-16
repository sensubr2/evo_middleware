/* 
   Copyright (c) NDS Limited 2006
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
 * @file   graph_engine.h
 * @author Gal Moshitch
 * @date   Thu Oct 12 09:49:59 2006
 * 
 * @brief  GraphEngine API.
 * 
 * 
 */

#ifndef _GRAPHENGINE_H_
#define _GRAPHENGINE_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */


/* project include files */
#include "ms_types.h"
#include "graphs_definitions.h" /* for MAX_JOBS_IN_GRAPH, MAX_PREDECESSORS, MAX_SUCCESSORS */
#include "ms_port.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/**
 * @brief Events that can be sent to the job engine
 */
enum GRAPH_EVENT_TYPE
{
    E_GRAPH_EVENT_TYPE_INVALID,
    E_GRAPH_EVENT_TYPE_DO_GRAPH,
    E_GRAPH_EVENT_TYPE_UNDO_GRAPH,
    E_GRAPH_EVENT_TYPE_JOB_DONE,
    E_GRAPH_EVENT_TYPE_JOB_UNDONE,
    E_GRAPH_EVENT_TYPE_LAST
};


/**
 * @brief Prameters of the JOB_DONE event
 */
struct GRAPHENGINE_JOB_DONE_EVENT
{
    uint32_t     job_id;
    MS_STATUS    result;
};


/**
 * @brief parameters of the JOB_UNDONE event
 */
struct GRAPHENGINE_JOB_UNDONE_EVENT
{
    uint32_t    job_id;
};


/**
 * @brief event of the graphengine
 */
struct GRAPH_EVENT
{
    enum GRAPH_EVENT_TYPE type;
    union
    {
	struct GRAPHENGINE_JOB_DONE_EVENT     job_done_event;
	struct GRAPHENGINE_JOB_UNDONE_EVENT   job_undone_event;
    } u;
};

/**
 * @brief types of jobs
 */
enum JOB_TYPE 
{
    E_JOB_TYPE_INVALID,	     /*!< @brief invalid value */
    E_JOB_TYPE_DO,	     /*!< @brief requires only do */
    E_JOB_TYPE_UNDO,	     /*!< @brief requires only undo */
    E_JOB_TYPE_DO_AND_UNDO,  /*!< @brief requires both do and undo */
    E_JOB_TYPE_LAST	     /*!< @brief last value for bounds checking */
};

/**
 * @brief States of a job 
 */
enum JOB_STATE 
{
    E_JOB_STATE_INVALID,     /*!< @brief Invalid value */
    E_JOB_STATE_NOT_STARTED, /*!< @brief Initial state  */
    E_JOB_STATE_DOING,	     /*!< @brief Started doing the job but JOB_DONE did 
			                 yet arrive */
    E_JOB_STATE_DONE,	     /*!< @brief JOB_DONE arrived */
    E_JOB_STATE_DOING_UNDO_REQUESTED, /*!< @brief started to undo while still 
					          doing. This can only ahppen 
						  if the job is abortable and 
						  the UndoGraph was requested 
						  while still doing this job */
    E_JOB_STATE_UNDOING, /*!< @brief started to undo the job but 
				     JOB_UNDONE did not yet arrive */
    E_JOB_STATE_UNDONE,	 /*!< @brief JOB_UNDONE arrived */
    E_JOB_STATE_ERROR,	 /*!< @brief An error occured while doing the job */
    E_JOB_STATE_LAST	 /*!< @brief Last value for bounds checking */
};

/**
 * @brief States of a graph
 */
enum GRAPH_STATE
{
    E_GRAPH_STATE_INVALID,      /*!< @brief Invalid value */
    E_GRAPH_STATE_NOT_STARTED,  /*!< @brief Initial state of the graph */
    E_GRAPH_STATE_DOING_JOBS,   /*!< @brief DoGraph called. The engine is 
				                  in the process of doing jobs */
    E_GRAPH_STATE_DONE,         /*!< @brief All jobs are done */
    E_GRAPH_STATE_UNDOING_JOBS, /*!< @brief UndoGraph called. The engine is
				            in the process of undoing jobs */
    E_GRAPH_STATE_STOP_B4_UNDOING, /*!< @brief UndoGraph called while the 
				               engine was in the process of
					       doing jobs. The engine is 
					       waiting for unabortable jobs
					       to complete before starting
					       to undo jobs */
    E_GRAPH_STATE_STOP_DUE_2_ERROR, /*!< @brief An error occured while 
				                doing jobs. The engine is 
						waiting for unabortable 
						jobs to complete before 
						entering error state */
    E_GRAPH_STATE_ERROR,  /*!< @brief An error has occured while doing jobs
			              and the engine entered an error state.
				      the calien can request to undo the graph */
    E_GRAPH_STATE_UNDONE,  /*!< @brief UndoGraph was called and all jobs 
				       that needed undo are undone */
    E_GRAPH_STATE_LAST     /*!< @brief Last value for bounds checking */
};

/**
 * @brief possible info about a graph while is sent to the client.
 */
enum GRAPH_INFO
{
    E_GRAPH_INFO_INVALID, /*!< @brief Invalid value */
    E_GRAPH_INFO_DONE,	  /*!< @brief Graph is now done */
    E_GRAPH_INFO_UNDONE,  /*!< @brief Graph is now undone */
    E_GRAPH_INFO_ERROR,	  /*!< @brief Graph has encountered an error */
    E_GRAPH_INFO_LAST	  /*!< @brief Last value for bounds checking */
};

/**
 * @brief types of operations that the job handler can be asked to perform
 */
enum JOB_OPERATION
{
    E_JOB_OPERATION_INVALID,	/*!< @brief Invalid value */
    E_JOB_OPERATION_DO,		/*!< @brief Request to do the job */
    E_JOB_OPERATION_UNDO,	/*!< @brief Request to undo the job */
    E_JOB_OPERATION_LAST	/*!< @brief Last value for bounds checking */
};

/**
 * @brief definition of the callback that sends information about the graph
 */
typedef void (*GraphStatusCB)(
    uint32_t      graph_id,
    enum GRAPH_INFO    info,
    void         *p_user_data);

/**
 * @brief definition of the function that is called when a job need to 
 * be done or undone.
 */
typedef void (*HandleJobFunc)(
    uint32_t        job_id, 
    enum JOB_OPERATION   operation,
    void           *p_user_data);

/**
 * @brief Description of a job in a graph
 */
typedef struct _JOB_DESCRIPTION
{ 
    uint32_t   id;     /*!< @brief id of the job */
    char*      name;   /*!< @brief name of the job for debug purposes */
    enum JOB_TYPE   type;   /*!< @brief Type of the job (do, undo or both) */
    XBOOL      is_abortable;      /*!< @brief If non-zero, then it is possible 
				              to ask to undo the job while still
					      doing it. */
    uint32_t   num_predecessors;  /*!<@brief number of predecessor jobs */   
    uint32_t   pred_id_list[MAX_PREDECESSORS];  /*!< @brief List of job ids of 
                                                  the predecessor jobs*/
    uint32_t   num_successors;    /*!< @brief number of successor jobs */
    uint32_t   succ_id_list[MAX_SUCCESSORS];   /*!< @brief list of job ids of 
                                                 the sucessor jobs */
}JOB_DESCRIPTION;

/**
 * @brief Description of a graph 
 */
typedef struct _GRAPH_DESCRIPTION
{ 
    uint32_t         id;       /*!< @brief ID of the graph */
    char*            name;     /*!< @brief Name of the graph for debug purposes*/
    uint32_t         num_jobs; /*!< @brief number of jobs in the graph */
    JOB_DESCRIPTION  *jobs_descriptions; /*!< @brief Array of description of the jobs in the graph*/
}GRAPH_DESCRIPTION; 

/**
 * @brief All parameters of a graph
 */
struct GRAPH
{
    const GRAPH_DESCRIPTION *p_description;     /*!< @brief description of the graph */
    enum GRAPH_STATE 	     state;           /*!< @brief state of the graph */
    void            	    *p_user_data;     /*!< @brief pointer to user data */
    GraphStatusCB   	     graph_info_cb;	  /*!< @brief callback function which
			    		              send info about the graph*/
    HandleJobFunc            handle_job_func; /*!< @brief function that is called
			    		              when a job need to be done
			    		              or undone */
    enum JOB_STATE       	     jobs_states[MAX_JOBS_IN_GRAPH]; /*!< @brief states of the jobs
						     the order of jobs correlates 
						     to the order in the graph 
						     description */
    XBOOL           	     undo_graph_pending;    /*!< @brief True if the undo 
			    			            graph was requested*/
    XBOOL           	     error_occured;	/*!< @brief True if an error occured */
    MS_STATUS                last_error;    /*!< @brief The error status if error occured */
    XBOOL           	     is_running;    /*!< @brief True if the engine is 
					            running. This flag is used
					            to allow job handlers to 
					            return to the graph engine 
						    on the same context */
};

#ifdef __cplusplus

namespace MSCPP
{
class GRAPH_ENGINE
{
public:
/*****************************************************************************\
    \Functions prototypes
\*****************************************************************************/

/** 
 * @brief Initializes the graph struct.
 *        Temporal Properties: Synchronous, Immediate
 *
 * @param p_graph Pointer to the graph to init
 * @param p_graph_description Description of the graph
 * @param p_user_data pointer to user data which is paased back to the client
 *                    when the registered functions are called.
 * @param graph_status_callback Callback when the engine calls when there is
 *                              new info about the graph.
 * @param handle_job_func Function which is called by the engine when a job
 *                        needs to be done or undone.
 */
static void InitGraph(
    GRAPH                   *p_graph, 
    const GRAPH_DESCRIPTION *p_graph_description,    
    void                    *p_user_data,
    GraphStatusCB     	     graph_status_callback,
    HandleJobFunc            handle_job_func);


/** 
 * @brief Asks the graph engine to do the given graph. The engine will eventually
 *        call the graph info callback to notify the client about the result.
 *        Temporal Properties: Asynchronous, Long.
 *
 * @param p_graph Pointer to the graph to do.
 *
 * @pre the graph has been initialized with the #GRAPHENGINE_InitGraph funciton.
 */
static void DoGraph(GRAPH *p_graph);



/** 
 * @brief Asks the graph engine to undo the given graph. If the graph engine
 *        is in the process of doing the graph, it will first wait for 
 *        unabortable jobs to complete, and will then start to undo the graph.
 *        When the graph has been undo, the engine will notify the client 
 *        via the graph info callback.
 *        Temporal Properties: Asynchronous, Long.
 * 
 * @param p_graph Pointer to the graph to undo.
 *
 * @pre   #GRAPHENGINE_DoGraph was called on this graph.
 */
static void UndoGraph(GRAPH *p_graph);


/** 
 * @brief Notifies the graph engine that a request to do a job has completed.
 *        Temporal Properties: Synchronous, Immediate.
 * 
 * @param p_graph Pointer to the graph in which the job is performed.
 * @param job_id  Id of the job.
 * @param result  Result of the do operation.
 * 
 * @pre the #HandleJobFunc was called to do this job.
 */
static void JobDone(
    GRAPH      *p_graph,
    uint32_t    job_id,
    MS_STATUS   result);



/** 
 * @brief Notifies the graph engine that a request to undo a job has completed.
 *        Temporal Properties: Synchronous, Immediate.
 * 
 * @param p_graph Pointer to the graph in which the job is performed.
 * @param job_id  Id of the job.
 * 
 * @pre the #HandleJobFunc was called to undo this job.
 */
static void JobUndone(
    GRAPH     *p_graph, 
    uint32_t   job_id);

private:

    static void GraphFsm(
	_in_ GRAPH               *p_graph,
	_in_ const GRAPH_EVENT   *p_event);

    static void GraphFsmSetState(
	_in_ GRAPH       *p_graph,
	_in_ GRAPH_STATE  new_state);

    static void HandleEventAtNotStartedState(
	_in_ GRAPH                  *p_graph,
	_in_ const GRAPH_EVENT            *p_event);

    static void HandleEventAtDoingJobsState(
	_in_ GRAPH                  *p_graph,
	_in_ const GRAPH_EVENT            *p_event);
    static void HandleEventAtJobsDoneState(
	_in_ GRAPH                  *p_graph,
	_in_ const GRAPH_EVENT    *p_event);

    static void HandleEventAtUndoingJobsState(
	_in_ GRAPH                  *p_graph,
	_in_ const GRAPH_EVENT    *p_event);

    static void HandleEventAtStoppingB4UndoState(
	_in_ GRAPH                  *p_graph,
	_in_ const GRAPH_EVENT            *p_event);

    static void HandleEventAtStoppingDueToError(
	_in_ GRAPH                  *p_graph,
	_in_ const GRAPH_EVENT            *p_event);

    static void HandleEventAtErrorState(
	_in_ GRAPH                  *p_graph,
	_in_ const GRAPH_EVENT            *p_event);

    static void HandleEventAtUndoneState(
	_in_ GRAPH                  *p_graph,
	_in_ const GRAPH_EVENT            *p_event);

    static void StartToDoGraph(
	_in_ GRAPH        *p_graph);

    static void DoJobs(
	_in_ GRAPH       *p_graph);

    static XBOOL ShouldDoNextJob(
	_in_ GRAPH *p_graph,
	_out_ int32_t  *job_index);

    static void UpdateJobDone(
	_in_ GRAPH     *p_graph,
	_in_ uint32_t   job_id,
	_in_ MS_STATUS  result);

    static void StartToUndoGraph(
	_in_ GRAPH       *p_graph);

    static void UndoJobs(
	_in_ GRAPH       *p_graph);
    static void UpdateJobUndone(
	_in_ GRAPH     *p_graph,
	_in_ uint32_t   job_id);

    static XBOOL ChangeJobState(
	_in_ GRAPH     *p_graph,
	_in_ uint32_t   job_index,
	_in_ JOB_STATE  next_state);

    static int32_t GetIndexOfNextJobToDo(
	_in_ GRAPH       *p_graph);

    static int32_t GetIndexOfNextJobToUndo(
	_in_ GRAPH       *p_graph);

     static XBOOL IsPredessorJobSatisfied(
	_in_ const GRAPH *p_graph,
	_in_ int32_t      job_index);
     static XBOOL IsSuccessorJobSatisfied(
	_in_ const GRAPH *p_graph,
	_in_ int32_t      job_index);

     static XBOOL AreAllJobsDone(
	_in_ const GRAPH *p_graph);

     static XBOOL AreAllJobsUndone(
	_in_ const GRAPH *p_graph);

     static XBOOL IsDoingUnabortableJobs(
	_in_ const GRAPH *p_graph);

     static int32_t GetJobIndexByJobID(
	_in_ const GRAPH *p_graph,
	_in_ uint32_t     job_id);
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)

/* ToString functions */
    static const char *GraphengineEventToString(GRAPH_EVENT_TYPE event);
    static const char *GraphStateToString(GRAPH_STATE state);
    static const char *JobStateToString(JOB_STATE state);

#endif

};
};

#endif
#endif /* _GRAPHENGINE_H_ */


