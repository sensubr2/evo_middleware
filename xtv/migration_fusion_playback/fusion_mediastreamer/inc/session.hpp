/*****************************************************************************\
  Copyright (C) 2011  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Session is class that holds a few related items. its role is to quesue all the
            requests they get from ms_fusion together.
   
\*****************************************************************************/

#ifndef _SESSION_HPP_
#define _SESSION_HPP_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#ifdef __cplusplus
extern "C" 
{
#endif
    /* includes of c header files */ 
#include "ms.h" 		/* for MS_STATUS */
#include "ms_port.h" /* for NDS_MAX_DEV_LENGTH */
#ifdef __cplusplus
}
#endif

/* includes of cpp header files */
#include "item.hpp"
#include "ms_common.hpp"
#include "event_mgr.hpp"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*currently we can have 1 recording and 2 live to net on the same session. 20 request per item */
#define MAX_REQUESTS_PER_SESSION 60

#define MAX_SESSION_ASSOCIATION_STRING (20)


/*
type of property of session to compare  
*/
typedef enum _SESSION_PROPERTY_TYPE
{
    E_SESSION_PROPERTY_TYPE_INVALID,
    E_SESSION_PROPERTY_TYPE_INPUT_DEVICE_NAME,
    E_SESSION_PROPERTY_ALWAYS_NEW_SESSION,
    E_SESSION_PROPERTY_TYPE_LAST
}SESSION_PROPERTY_TYPE;

/*
a struct that will hold info to be compared with info iside the session 
use in GetSessionByProperty in session mgr 
*/
typedef struct _SESSION_PROPERTY
{
    SESSION_PROPERTY_TYPE type;
    union
    {
	char *input_device_name;
    }u;
}SESSION_PROPERTY;



/***************************************************************************** \
  \Callback functions
\*****************************************************************************/


/***************************************************************************** \
  \Class
\*****************************************************************************/
#ifdef __cplusplus
namespace MSCPP 
{
       
    class SESSION : public TRACE_ASSOCIATION, private virtual NonCopyable
    {
    public:

 	/*************        DEFINTIONS         *************/
		
	/************      VIRTUAL METHODS       *************/
	
	/*************         METHODS           *************/
	/** 
	 * @brief Constructor for Session that receives input_device_name - specific for input_device sharing
	 * 
	 * @param input_device_name the input_device name that will be this session's unique property
	 * 
	 * @temporal synchronous, immediate 
	 */
	explicit SESSION(_in_ const char* input_device_name, SESSION_PROPERTY_TYPE type);

	/** 
	 * @brief session destructor
	 * @temporal synchronous, immediate 
	 */
	virtual ~SESSION();

	/** 
	 * @brief creates a new item with the given arguments [and adds it to the items array in the session] 
	 * @param xconnection the new item's xcon number
	 * @param xcon_type the new item's xcon type
	 * @param encryption_type encryption type of the connection
	 * @param p_params item params for item creation
	 * @param item_event_callback callback ro ms_fusion
	 * @return MS_STATUS_OK/MS_STATUS_ERROR upon success/failure
	 * @temporal synchronous, immediate 
	 */
	virtual MS_STATUS CreateItem(_in_ XCONNECTION                    xconnection,
				     _in_ MS_XCON_TYPE                   xcon_type,
				     _in_ MS_CONNECTION_ENCRYPTION_TYPE  encryption_type, 
				     _in_ ITEM_PARAMS                   *p_params,
				     _in_ ITEM_EVENT_CB                  item_event_callback);
	/** 
	 * @brief destroys an item [and removes it from the session]
	 * @param xcon the xcon of the item to destroy
	 * @return MS_STATUS_OK/MS_STATUS_ERROR upon success/failure
	 * @temporal synchronous, immediate 
	 */
	virtual MS_STATUS DestroyItem(_in_ XCONNECTION xcon);

	/** 
	 * @brief calls the correct item to do the given action list 
	 * @param xcon the item's xcon
	 * @param p_action_list pointer to the action list that needs to be done
	 * @param p_params item params for this action list
	 * @param callback callback to ms_fusion to noptify that action list was done
	 * @temporal asynchronous, long 
	 */
	virtual void DoActionList(_in_ XCONNECTION               xcon,
				  _in_ const ITEM_ACTION_LIST 	*p_action_list,
				  _in_ ITEM_PARAMS              *p_params,
				  _in_ ITEM_ACTION_LIST_DONE_CB  callback);
	/** 
	 * @brief undo action list on the specified xcon
	 * @param xcon the item's xcon
	 * @param p_action_list pointer to the action list to be undone
	 * @param callback callback to ms_fusion to notify actionlist was undone
	 * @temporal asynchronous, long 
	 */
	virtual void UndoActionList(_in_ XCONNECTION                  	 xcon,
				    _in_ ITEM_ACTION_LIST	     	*p_action_list,
				    _in_ ITEM_ACTION_LIST_UNDONE_CB  	 callback);
	/** 
	 * @brief updates params on the specified xcon
	 * @param xcon the item's xcon
	 * @param p_params item params that will be merged into the item's params
	 * @return MS_STATUS_OK/MS_STATUS_ERROR upon success/failure
	 * @temporal synchronous/asynchronous, immediate/long 
	 */
	virtual MS_STATUS UpdateParams(_in_ XCONNECTION       xcon,
				       _in_ ITEM_PARAMS      *p_params);
	/** 
	 * @brief get params from an existing item
	 * @pre 
	 * 
	 * @param xcon the item's xcon
	 * @param item_get_params_callback callbak to ms_fusion to notify get params was finished 
	 * 
	 * @temporal asynchronous, long 
	 * @sa 
	 */
	virtual void GetParams(_in_ XCONNECTION         xcon,
			       _in_ ITEM_GET_PARAMS_CB  item_get_params_callback);
	/** 
	 * @brief removes params from the specified xcon
	 * @param xcon the item's xcon
	 * @param p_params item params to be removed
	 * @return MS_STATUS_OK/MS_STATUS_ERROR upon success/failure
	 * @temporal asynchronous, long
	 */
	virtual MS_STATUS  RemoveParams(_in_ XCONNECTION         xcon,
					_in_ ITEM_PARAMS        *p_params);
	/** 
	 * @brief checks if this session has the same property as the given one
	 * @param p_session_property session property to check
	 * @return true iff the propertys type and content are equal
	 * @temporal synchronous, immediate 
	 */
	virtual bool HasEqualProperty(_in_ const  SESSION_PROPERTY *p_session_property);
	
	/** 
	 * @brief checks if this session holds an item with the given xcon
	 * @param xcon the xcon to check
	 * @return true iff the item is in this session
	 * @temporal synchronous, immediate 
	 */
	virtual bool HasXcon(_in_ XCONNECTION xcon);
	
	/** 
	 * @brief checks if this session does not contain any items
	 * @return true iff the session is empty
	 * @temporal synchronous, immediate 
	 */
	virtual bool IsEmpty();
	
#ifdef MS_TEST_HOOKS_ENABLED
	/* this function if for testing hijack purpose only */
	int GetNumItems();
#endif
		
	
    protected:

    virtual const char *GetSelfAssociationContext() const;

	/*************        DEFINTIONS         *************/
	/*
	  struct that holds information about the items in this session
	*/
	struct ITEM_INFO
	{
	    ITEM* p_item;
	    ITEM_EVENT_CB   item_event_callback;
	};
	

	/*session user request */
	enum SESSION_REQUEST_TYPE
	{
	    E_SESSION_REQ_TYPE_INVALID,
	    E_SESSION_REQ_TYPE_UPDATE_PARAMS,
	    E_SESSION_REQ_TYPE_GET_PARAMS,
	    E_SESSION_REQ_TYPE_DO_ACTION_LIST,
	    E_SESSION_REQ_TYPE_UNDO_ACTION_LIST,
	    E_SESSION_REQ_TYPE_REMOVE_PARAMS,
	    E_SESSION_REQ_TYPE_LAST
	};


	struct SESSION_REQUEST_UPDATE_PARAMS
	{
	    ITEM_PARAMS  params;
	};
	
	struct SESSION_REQUEST_GET_PARAMS
	{
	    ITEM_GET_PARAMS_CB        callback;
	};
	
	struct SESSION_REQUEST_DO_ACTION_LIST
	{
	    ITEM_ACTION_LIST	      action_list;
	    ITEM_PARAMS               params;
	    ITEM_ACTION_LIST_DONE_CB  callback;
	};
	
	struct SESSION_REQUEST_UNDO_ACTION_LIST
	{
	    ITEM_ACTION_LIST	        action_list;
	    ITEM_ACTION_LIST_UNDONE_CB  callback;
	};
	
	/*
	  request that is rceived from ms_fusion and will be stored in the queue
	*/
	struct SESSION_REQUEST
	{
	    SESSION_REQUEST_TYPE type; /*from item.h  */
	    ITEM* p_item;
	    union
	    {
		SESSION_REQUEST_UPDATE_PARAMS      update_params;
		SESSION_REQUEST_GET_PARAMS         get_params;
		SESSION_REQUEST_DO_ACTION_LIST     do_action_list;
		SESSION_REQUEST_UNDO_ACTION_LIST   undo_action_list;
	    } u;	    
	};
	/*
	  Request Handler FSM events
	*/
	enum SESSION_REQ_HANDLER_FSM_EVENT_TYPE
	{
	    E_SESSION_REQ_HANDLER_FSM_EV_TYPE_INVALID,
	    E_SESSION_REQ_HANDLER_FSM_EV_TYPE_NEW_REQ,
	    E_SESSION_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE,
	    E_SESSION_REQ_HANDLER_FSM_EV_TYPE_LAST
	};

	/*rq handler fsm event struct  */
	struct SESSION_REQ_HANDLER_FSM_EVENT
	{
	    SESSION_REQ_HANDLER_FSM_EVENT_TYPE  type; /* type of event */
	    SESSION_REQUEST                user_request; /* user request in case
							      of HANDLE_REQ event */
	};
	
	/* request handler fsm state */
	enum SESSION_REQ_HANDLER_FSM_STATE
	{
	    E_SESSION_REQ_HANDLER_FSM_ST_INVALID,
	    E_SESSION_REQ_HANDLER_FSM_ST_IDLE,
	    E_SESSION_REQ_HANDLER_FSM_ST_HANDLING_REQ,
	    E_SESSION_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED,
	    E_SESSION_REQ_HANDLER_FSM_ST_LAST
	};
	
	enum SESSION_CURRENT_REQ_INFO_TYPE
	{
	    E_SESSION_CURRENT_REQ_INFO_TYPE_INVALID,
	    E_SESSION_CURRENT_REQ_INFO_TYPE_GET_PARAMS,
	    E_SESSION_CURRENT_REQ_INFO_TYPE_DO_ACTION_LIST,
	    E_SESSION_CURRENT_REQ_INFO_TYPE_UNDO_ACTION_LIST,
	    E_SESSION_CURRENT_REQ_INFO_TYPE_LAST
	};
	
	struct SESSION_CURRENT_REQ_INFO
	{
	    SESSION_CURRENT_REQ_INFO_TYPE type;
	    ITEM *p_item;
	    union
	    {
		ITEM_GET_PARAMS_CB       	get_params_done_cb;
		ITEM_ACTION_LIST_UNDONE_CB 	action_list_undone_cb;
		ITEM_ACTION_LIST_DONE_CB 	action_list_done_cb;
	    }callback;
	};
	/************      VIRTUAL METHODS       *************/
		
	/*************         METHODS           *************/

	/************          MEMBERS           *************/
	ITEM_INFO  	                m_item_info_array[MAX_ITEM_NUMBER]; /*array that holds information about the item in this session  */
	
        char                            m_input_device_name[NDS_MAX_DEV_LENGTH + 1]; /*this is specific for input_device sharing session  */

	SESSION_REQ_HANDLER_FSM_STATE 	m_req_handler_fsm_state;	/*state of the request fsm  */	
	
	SESSION_REQUEST  	        m_requests_q[MAX_REQUESTS_PER_SESSION]; /* requests that are queued
										   since the the session is busy
										   handling a previous request */
	uint32_t  	 	        m_first_in_q; /*index in the requests q that points to the first request in the q  */
	
	uint32_t 	                m_num_in_q; /*number of requests that are currently in the q */
	
	SESSION_CURRENT_REQ_INFO        m_current_request_info; /*holds needed info on  request that is currently executed  */
	
	SESSION_PROPERTY_TYPE           m_session_property_type;

	char                            m_self_association_context[MAX_SESSION_ASSOCIATION_STRING];

    private:
	/*************        DEFINTIONS         *************/
	
		
	/************      VIRTUAL METHODS       *************/
	
	/*************         METHODS           *************/
	
	/* request handler fsm */
	void RequestHandlerFsm(_in_ SESSION_REQ_HANDLER_FSM_EVENT *p_event);

	/* sets a new state in the request handler FSM */
	void RequestHandlerFsm_SetState(_in_ SESSION_REQ_HANDLER_FSM_STATE  new_state);

	/* handles a new request event */
	void RequestHandlerFsm_HandleNewRequestEvent(_in_ SESSION_REQUEST  *p_session_user_request);

	/* handles a request completed event  */
	void RequestHandlerFsm_HandleRequestCompletedEvent();

	/* returns a string with the given event name */
	const char *RequestHandlerFsmEventToString(_in_ SESSION_REQ_HANDLER_FSM_EVENT_TYPE event);

	/* returns a string with the given state name */
	const char *RequestHandlerFsmStateToString(_in_ SESSION_REQ_HANDLER_FSM_STATE state);

	/* executes the given request - calls the specific item */
	void ExecuteRequest(_in_ SESSION_REQUEST  *p_session_user_request);

	static void ExecuteRequest_EM_ctx(EVENTMGR_NFY_DATA nfy_data);

	/* returns the entry in the item info array that corresponds to the given xcon */
	ITEM_INFO* GetItemInfoByXcon(XCONNECTION xcon) ;
	
	/* returns a pointer to the item which has given xcon and is found in this session */
	ITEM *GetItemByXcon(XCONNECTION xcon) ;
	
	/** 
	 * @brief callback that will be used by shared filters fot items in this session to raise errors
	 * @param p_user_data pointer to session
	 * @param error_status error status from the shared filter
	 * @temporal synchronous, immediate 
	 */
	static void SessionSharedResourceErrorCallback(
	    _in_ void            *p_user_data,
	    _in_ MS_STATUS        error_status);

	/** 
	 * @brief callback that will be used by shared filters fot items in this session to raise events
	 * @param p_user_data pointer to session
	 * @param p_event event from the shared filter
	 * @temporal synchronous, immediate 
	 */
	static void SessionSharedResourceEventCallback(
	    _in_ void           *p_user_data,
	    _in_ ITEM_EVENT     *p_event);
	    
	/** 
	 * @brief 
	 * @pre 
	 * 
	 * @param p_user_data pointer to session
	 * @param p_query the query
	 * @param p_reply the reply
	 * 
	 * @return on success MS_STATUS_OK
	 * 
	 * @temporal synchronous, immediate 
	 */
	static MS_STATUS SessionSharedResourceQueryReplyCallback(
	    _in_ void           *p_user_data,
	    _in_ QUERY_FROM_FILTER    *p_query,
	    _in_ REPLY_TO_FILTER      *p_reply);
	
	
	/** 
	 * @brief callback for undo action list that will be passed to items in this session
	 * @param p_item the item that calls this callback
	 * @param p_action_list the action list that was done 
	 * @param p_out_params out params from the action
	 * @param result status of the operation
	 * @temporal synchronous, immediate 
	 */
	static void SessionActionListDoneCallback(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ ITEM_PARAMS      *p_out_params,
	    _in_ MS_STATUS         result);
	
	
	/** 
	 * @brief callback for undo action list that will be passed to items in this session
	 * @param p_item the item that will call this callback
	 * @param p_action_list the action list undone
	 * @param result status of the operation
	 * @temporal synchronous, immediate 
	 */
	static void SessionActionListUndoneCallback(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ MS_STATUS         result);
	
	
	/** 
	 * @brief callback for get params  that will be passes to items in this session
	 * @param p_item the item that will call this callback
	 * @param p_params the params we got
	 * @param result status of the operation
	 * @temporal synchronous, immediate 
	 */
	static void SessionGetParamsDoneCallback(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_PARAMS      *p_params,
	    _in_ MS_STATUS         result);
	
	
	/** 
	 * @brief callback for item events that will be passes to items in this session
	 * @param p_item the item that will call this callback
	 * @param p_event the event to raise
	 * @temporal synchronous, immediate 
	 */
	static void SessionRaiseEventCallback(
	    _in_ ITEM            *p_item,
	    _in_ ITEM_EVENT      *p_event);
	
	
	/************          MEMBERS           *************/

	static unsigned long m_session_identifier;


    };
    
};



#endif   /* _cplusplus_ */
#endif /* _SESSION_HPP_ */

