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

/** @addtogroup session session
 * @{
 */
/**
 * 
 * @file   session.cpp
 * @author Haggai Maron
 * @date   FRI OCT 8 2011
 * 
 * @brief  
 * 
 * 
 */
/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/

/* system include files */							    

/* project include files */						    
extern "C" {
/* system includes  */
/* #include <string.h> */
/* ms includes  */    
#include "ms_xdebug.h"
}
#include "item_mgr.hpp"    
#include "session.hpp"

using namespace MSCPP;
/*****************************************************************************\
\Definitions								    
\*****************************************************************************/

#define SESSION_QUEUE_CAPACITY(queue) (sizeof(queue)/sizeof(SESSION_REQUEST))

#define ITEM_ARRAY_CAPACITY(item_array) (sizeof(item_array)/sizeof(ITEM_INFO))

#define SESSION_DEBUG_PREFIX "-MS_API_SESSION-" 

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_SESSION_FILE_ID, "SESSION");


unsigned long SESSION::m_session_identifier=0;

/*****************************************************************************\
\ function implementation								    
\*****************************************************************************/

/* public */

SESSION::SESSION(_in_ const char* input_device_name, SESSION_PROPERTY_TYPE type)
{
    XDEBUG_DEFINE_FUNC_INFO("SESSION_CTOR");
    bool string_copied;

    m_session_identifier++;
    /* must be done first thing, in order to facilitate XDEBUG */
    snprintf(m_self_association_context, MAX_SESSION_ASSOCIATION_STRING, "session=%lu", m_session_identifier);
    m_self_association_context[MAX_SESSION_ASSOCIATION_STRING-1]=0;
    
    XDEBUG_TRACE1_2("%s Constructing Session with input_device name = %s",SESSION_DEBUG_PREFIX,input_device_name);

    
    string_copied = MSUTILS::SafeStringCopy(m_input_device_name, input_device_name, NDS_MAX_DEV_LENGTH + 1);

    /* The device name length should have been enforced by upper layers (ms_fusion/ms_mor). */
    if (string_copied == false)
    {
	MS_ASSERT_ZERO("Ilegal input device name length");
	m_input_device_name[0] = 0x0;
    }

      m_session_property_type = type;
    /*init members  */
    memset(m_item_info_array,0,sizeof(m_item_info_array));
    memset(m_requests_q,0,sizeof(m_requests_q));
    memset(&m_current_request_info,0,sizeof(m_current_request_info));
    /*set state and initialize members related to the request fsm */
    m_req_handler_fsm_state = E_SESSION_REQ_HANDLER_FSM_ST_IDLE;
    m_num_in_q = 0;
    m_first_in_q = 0;
}

SESSION::~SESSION()
{
    XDEBUG_DEFINE_FUNC_INFO("SESSION_DTOR");
    XDEBUG_TRACE1_2("%s destructing Session with input_device name = %s",SESSION_DEBUG_PREFIX,m_input_device_name);
}


MS_STATUS SESSION::CreateItem(_in_ XCONNECTION                    xconnection,
			      _in_ MS_XCON_TYPE                   xcon_type,
			      _in_ MS_CONNECTION_ENCRYPTION_TYPE  encryption_type, 
			      _in_ ITEM_PARAMS                   *p_params,
			      _in_ ITEM_EVENT_CB                  item_event_callback)
{
    XDEBUG_DEFINE_FUNC_INFO("CreateItem");
    
    MS_STATUS 	ms_status        	= MS_STATUS_OK;
    uint32_t 	new_slot        	= (ITEM_ARRAY_CAPACITY(m_item_info_array)); /*init the new slot to invalid  */
    uint32_t 	other_item_index 	= 0;
    bool 	should_create_with_link = false;
    
    XDEBUG_TRACE3_2(" %s CreateItem on xcon = %d",SESSION_DEBUG_PREFIX,xconnection);
    
    /*Sanity check  - make sure that we dont have an item with this xcon already in the array */
    MS_ASSERT(GetItemInfoByXcon(xconnection)== NULL);
    /*get an empty slot in the array  */
    for(uint32_t i=0; i<(ITEM_ARRAY_CAPACITY(m_item_info_array)); i++)
    {
	if(m_item_info_array[i].p_item == NULL)
	{
	    /* sanity check*/
	    XDEBUG_TRACE1_1("going to use index = %d in the item array",i);
	    MS_ASSERT(m_item_info_array[i].item_event_callback == NULL);
	    new_slot = i;
	    break;
	}
    }
    /*check if this is the first item in this session. if htere is another item we will construct the new item with it */
    for(other_item_index=0; other_item_index<(ITEM_ARRAY_CAPACITY(m_item_info_array)); other_item_index++)
    {
	if(m_item_info_array[other_item_index].p_item != NULL)
	{
	    XDEBUG_TRACE1_0("found another item in the array");
	    should_create_with_link = true;
	    break;
	}
    }
	
    /*in case we dont have a free spot*/
    if(new_slot == (ITEM_ARRAY_CAPACITY(m_item_info_array)))
    {
		MS_ASSERT_ZERO("item info array is full");
		XERR_RAISE (ms_status, MS_STATUS_ERROR);
    }
	
    /*allocate memory for the new buffer   */
    ms_status = ITEM_MGR::NewItem(&m_item_info_array[new_slot].p_item);
    if(ms_status != MS_STATUS_OK)
    {
		MS_ASSERT_ZERO("could not allocate memory for new item");
		m_item_info_array[new_slot].p_item = NULL;
		XERR_RAISE (ms_status, MS_STATUS_ERROR);
    }
	
    /*Sanity check  */
    MS_ASSERT(m_item_info_array[new_slot].p_item != NULL);    
    /*check if this item should be created with another item*/

    XDEBUG_TRACE1_4("%s CreateItem on xcon = %d ,calling item construct %s %d",
		    SESSION_DEBUG_PREFIX,
		    xconnection,
		    (should_create_with_link) ? "with another item xcon = " : "without another item.",
		    (should_create_with_link) ? m_item_info_array[other_item_index].p_item->GetXconnection() : -1) ;
    
    new(m_item_info_array[new_slot].p_item) ITEM(
		    xconnection,
		    xcon_type,
		    encryption_type,
		    p_params,
		    SessionRaiseEventCallback,
		    this,
		    (should_create_with_link) ? m_item_info_array[other_item_index].p_item :  NULL);

    if(ms_status != MS_STATUS_OK)
    {
		MS_ASSERT_ZERO("could not construct for item");
		XERR_RAISE (ms_status, MS_STATUS_ERROR);
    }
	
    /*set the item event callback in the proper place in the array  */
    m_item_info_array[new_slot].item_event_callback = item_event_callback;
    /*set the session as user info in ITEM  */
    m_item_info_array[new_slot].p_item->SetUserData((void*)this);
    m_item_info_array[new_slot].p_item->SetSharedResourceCallbacks((void*)this,
								   SessionSharedResourceErrorCallback,
								   SessionSharedResourceEventCallback,
								   SessionSharedResourceQueryReplyCallback);
XDEBUG_EXIT_POINT: 

    XDEBUG_TRACE3_2("%s returning %s",
		    SESSION_DEBUG_PREFIX,MS_COMMON::StatusToString(ms_status));
    return (ms_status);
}

MS_STATUS SESSION::DestroyItem(_in_ XCONNECTION xcon)
{
    XDEBUG_DEFINE_FUNC_INFO("DestroyItem");
    
    MS_STATUS 	ms_status   = MS_STATUS_OK;
    ITEM_INFO* 	p_item_info = GetItemInfoByXcon(xcon);
    
    if (p_item_info == NULL)
    {
	XDEBUG_ERR1_1("could not find item with xcon = %d in this session",xcon);
	XERR_RAISE (ms_status, MS_STATUS_ERROR);
    }

    p_item_info->p_item->ITEM::~ITEM();
    if(ITEM_MGR::DeleteItem(p_item_info->p_item) != MS_STATUS_OK)
    {
	XDEBUG_ERR1_1("call to ITEM_mgr_deleteItem failed on xcon = %d in this session",xcon);
	XERR_RAISE (ms_status, MS_STATUS_ERROR);
    }
    /*mark this entry in the item_info array as invalid  */
    memset(p_item_info,0,sizeof(ITEM_INFO));

XDEBUG_EXIT_POINT: 
    XDEBUG_TRACE1_3("%s destructing item with xcon = %d ,return status=%s",SESSION_DEBUG_PREFIX,xcon,MS_COMMON::StatusToString(ms_status));
   
    return (ms_status);
}

void SESSION::DoActionList(_in_ XCONNECTION               xcon,
			   _in_ const ITEM_ACTION_LIST   *p_action_list,
			   _in_ ITEM_PARAMS              *p_params,
			   _in_ ITEM_ACTION_LIST_DONE_CB  callback)
{
    XDEBUG_DEFINE_FUNC_INFO("DoActionList");
    
    SESSION_REQ_HANDLER_FSM_EVENT event;
    XDEBUG_TRACE3_3("%s do action list request on xcon = %d action_list = %s",
		    SESSION_DEBUG_PREFIX,
		    xcon,
		    ITEM::ItemActionListToString(p_action_list)); 
    
    /* fire a new do action list request */
    event.type = E_SESSION_REQ_HANDLER_FSM_EV_TYPE_NEW_REQ;
    event.user_request.type = E_SESSION_REQ_TYPE_DO_ACTION_LIST;
    event.user_request.u.do_action_list.action_list = *p_action_list;
    if (!p_params)
    {
	memset(&event.user_request.u.do_action_list.params,
	       0,
	       sizeof (ITEM_PARAMS));
    }
    else
    {
	event.user_request.u.do_action_list.params = *p_params;
    }
    event.user_request.u.do_action_list.callback = callback;
    
    event.user_request.p_item = GetItemByXcon(xcon);
    
    MS_ASSERT(event.user_request.p_item != NULL);
    
    RequestHandlerFsm(&event);
    
    
}

void SESSION::UndoActionList(_in_ XCONNECTION                  	 xcon,
			     _in_ ITEM_ACTION_LIST	     	*p_action_list,
			     _in_ ITEM_ACTION_LIST_UNDONE_CB  	 callback)
{
    XDEBUG_DEFINE_FUNC_INFO("UndoActionList");
    
    SESSION_REQ_HANDLER_FSM_EVENT event;
    XDEBUG_TRACE3_3("%s undo action list request on xcon = %d action_list = %s",
		    SESSION_DEBUG_PREFIX,
		    xcon,
		    ITEM::ItemActionListToString(p_action_list)); 
    
    /* fire a new do action list request */
    event.type = E_SESSION_REQ_HANDLER_FSM_EV_TYPE_NEW_REQ;
    event.user_request.type = E_SESSION_REQ_TYPE_UNDO_ACTION_LIST;
    event.user_request.u.undo_action_list.action_list = *p_action_list;
    event.user_request.u.undo_action_list.callback = callback;
    event.user_request.p_item = GetItemByXcon(xcon);
    MS_ASSERT(event.user_request.p_item != NULL);
    RequestHandlerFsm(&event);
}

MS_STATUS SESSION::UpdateParams(_in_ XCONNECTION       xcon,
				_in_ ITEM_PARAMS      *p_params)
{
    XDEBUG_DEFINE_FUNC_INFO("UpdateParams");
    
    SESSION_REQ_HANDLER_FSM_EVENT event;
    MS_STATUS ms_status = MS_STATUS_OK;
	
    XDEBUG_TRACE3_2("%s update params request on xcon = %d",
		    SESSION_DEBUG_PREFIX,
		    xcon);  
	
    MS_ASSERT(p_params != NULL);
    
    /* fire a new update params request */
    event.type = E_SESSION_REQ_HANDLER_FSM_EV_TYPE_NEW_REQ;
    event.user_request.type = E_SESSION_REQ_TYPE_UPDATE_PARAMS;
    event.user_request.u.update_params.params = *p_params;
    event.user_request.p_item = GetItemByXcon(xcon);
    if(event.user_request.p_item == NULL)
    {
	MS_ASSERT_ZERO("could not find item");
	XERR_RAISE(ms_status,MS_STATUS_ERROR);
    }
    RequestHandlerFsm(&event);

    XDEBUG_EXIT_POINT: 

    XDEBUG_TRACE1_3("%s params updated for xcon = %d return status= %s",
		    SESSION_DEBUG_PREFIX,xcon,
		    MS_COMMON::StatusToString(ms_status));
    return (ms_status);
}

void SESSION::GetParams(_in_ XCONNECTION         xcon,
			_in_ ITEM_GET_PARAMS_CB  item_get_params_callback)
{
    XDEBUG_DEFINE_FUNC_INFO("GetParams");
    
    SESSION_REQ_HANDLER_FSM_EVENT event;
    XDEBUG_TRACE1_2("%s get params  on xcon = %d",
		    SESSION_DEBUG_PREFIX,
		    xcon); 
    MS_ASSERT(item_get_params_callback != NULL);

    /* fire a new update params request */
    event.type = E_SESSION_REQ_HANDLER_FSM_EV_TYPE_NEW_REQ;
    event.user_request.type = E_SESSION_REQ_TYPE_GET_PARAMS;
    event.user_request.u.get_params.callback = item_get_params_callback;
    event.user_request.p_item = GetItemByXcon(xcon);
    MS_ASSERT(event.user_request.p_item != NULL);
    RequestHandlerFsm(&event);  
}

MS_STATUS SESSION::RemoveParams(_in_ XCONNECTION         xcon,
				_in_ ITEM_PARAMS        *p_params)
{
    XDEBUG_DEFINE_FUNC_INFO("RemoveParams");
    
    MS_STATUS ms_status = MS_STATUS_OK;
    SESSION_REQ_HANDLER_FSM_EVENT event;
    XDEBUG_TRACE1_2("%s remove params  on xcon = %d",
		    SESSION_DEBUG_PREFIX,
		    xcon);        
    MS_ASSERT(p_params != NULL);
    
    /* fire a new update params request */
    event.type = E_SESSION_REQ_HANDLER_FSM_EV_TYPE_NEW_REQ;
    event.user_request.type = E_SESSION_REQ_TYPE_REMOVE_PARAMS;
    event.user_request.u.update_params.params = *p_params;
    event.user_request.p_item = GetItemByXcon(xcon);
    if(event.user_request.p_item == NULL)
    {
	MS_ASSERT_ZERO("could not find item");
	XERR_RAISE(ms_status,MS_STATUS_ERROR);
    }
    RequestHandlerFsm(&event);
    
    XDEBUG_EXIT_POINT: 

    XDEBUG_TRACE1_2("%s returning %s",
		    SESSION_DEBUG_PREFIX,
		    MS_COMMON::StatusToString(ms_status));
    return (ms_status);
}

bool SESSION::HasEqualProperty(_in_ const SESSION_PROPERTY *p_session_property) 
{
    XDEBUG_DEFINE_FUNC_INFO("HasEqualProperty");
    bool is_equal;
    XDEBUG_TRACE1_2("%s checking if the property is equal to this session's property: this session's input_device name is  %s",
		    SESSION_DEBUG_PREFIX,
		    m_input_device_name);
/*     Next time this code is changed, consider using SESSION_PROPERTY as  */
/*     a class with IsEquel method and doing all the comparisons in this class. */
    if(m_session_property_type == E_SESSION_PROPERTY_ALWAYS_NEW_SESSION)
    {
	is_equal = false;
    }
    else
    {
	is_equal = ((p_session_property->type == m_session_property_type)&&
		    (strcmp(m_input_device_name,p_session_property->u.input_device_name) == 0));
    }
    return is_equal;
}

bool SESSION::HasXcon(_in_ XCONNECTION xcon) 
{
    XDEBUG_DEFINE_FUNC_INFO("HasXcon");
    
    ITEM_INFO *p_item_info = NULL;
 	
    p_item_info = GetItemInfoByXcon(xcon);

	XDEBUG_TRACE3_3("%s looking for xcon = %d in session with input_device name = %s",
		    SESSION_DEBUG_PREFIX,
		    xcon,
		    m_input_device_name);
    
    XDEBUG_TRACE1_4("%s xcon = %d with m_input_device_name = %s %s",SESSION_DEBUG_PREFIX, xcon,
		    m_input_device_name,((p_item_info != NULL)?"was found in this session":"was not found in this session"));

    return (p_item_info != NULL);	
}

bool SESSION::IsEmpty() 
{
    XDEBUG_DEFINE_FUNC_INFO("IsEmpty");
    
    uint32_t i = 0;
    bool retval = true;

    for(i=0; i<(ITEM_ARRAY_CAPACITY(m_item_info_array)); i++)
    {
	XDEBUG_TRACE3_1("going over index %d",i);
	if(m_item_info_array[i].p_item != NULL )
	{
	    XDEBUG_TRACE1_1("index i=%d is not empty",i);
	    retval = false;
	    break;
	}
    }

	XDEBUG_TRACE1_3("%s session with input_device name = %s is empty %s",
		    SESSION_DEBUG_PREFIX,
		    m_input_device_name,(retval?"true":"false"));	
   
    return retval;
}

#ifdef MS_TEST_HOOKS_ENABLED
int SESSION::GetNumItems()
{
    XDEBUG_DEFINE_FUNC_INFO("GetNumItems"); 
    uint32_t i = 0;
    int num_items = 0;
  
    for(i=0; i<(ITEM_ARRAY_CAPACITY(m_item_info_array)); i++)
    {
	XDEBUG_TRACE3_1("going over index %d",i);
	if(m_item_info_array[i].p_item != NULL )
	{
	    XDEBUG_TRACE1_1("index i=%d is not empty",i);
	    num_items++;
	}
    }

	XDEBUG_TRACE1_3("%s session with input_device name = %s has %d number of items",
		    SESSION_DEBUG_PREFIX,
		    m_input_device_name,num_items);	
    
    return num_items;
}
#endif



/* protected */

const char* SESSION::GetSelfAssociationContext() const
{
     return m_self_association_context;
}



/*private*/

SESSION::ITEM_INFO* SESSION::GetItemInfoByXcon(XCONNECTION xcon) 
{
    XDEBUG_DEFINE_FUNC_INFO("GetItemInfoByXcon");
    
    uint32_t i = 0;
    ITEM* p_item = NULL;

    ITEM_INFO* p_item_info = NULL;
    for(i=0; i<(ITEM_ARRAY_CAPACITY(m_item_info_array)); i++)
    {
	p_item = m_item_info_array[i].p_item;
	XDEBUG_TRACE3_1("going over index %d",i);
	if((p_item != NULL) && (p_item->GetXconnection() == xcon))
	{
	    XDEBUG_TRACE1_1("found xcon at index = %d",i);
	    p_item_info = &m_item_info_array[i];
	    break;
	}
    }
    return p_item_info;
}

ITEM *SESSION::GetItemByXcon(XCONNECTION xcon) 
{
    XDEBUG_DEFINE_FUNC_INFO("GetItemByXcon");
    
    ITEM_INFO* p_item_info;
    XDEBUG_TRACE1_1("Looking for item with xcon = %d",xcon);
    p_item_info = GetItemInfoByXcon(xcon);
    MS_ASSERT(p_item_info != NULL);
    return p_item_info->p_item;
}

void SESSION::RequestHandlerFsm(_in_ SESSION_REQ_HANDLER_FSM_EVENT *p_event)
{
    XDEBUG_DEFINE_FUNC_INFO("RequestHandlerFsm");

    /* sanity check */
    MS_ASSERT(
	(m_req_handler_fsm_state > E_SESSION_REQ_HANDLER_FSM_ST_INVALID) &&
	(m_req_handler_fsm_state < E_SESSION_REQ_HANDLER_FSM_ST_LAST));
    MS_ASSERT((p_event->type > E_SESSION_REQ_HANDLER_FSM_EV_TYPE_INVALID) &&
	      (p_event->type < E_SESSION_REQ_HANDLER_FSM_EV_TYPE_LAST));

    XDEBUG_TRACE1_2("Received event %s at state %s",
                    RequestHandlerFsmEventToString(p_event->type),
		    RequestHandlerFsmStateToString(m_req_handler_fsm_state));

    /* call the event handler */
    switch (p_event->type)
    {
	case E_SESSION_REQ_HANDLER_FSM_EV_TYPE_NEW_REQ:
	    RequestHandlerFsm_HandleNewRequestEvent(
		&p_event->user_request);
	    break;
	case E_SESSION_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE:
	    RequestHandlerFsm_HandleRequestCompletedEvent();
	    break;
	case E_SESSION_REQ_HANDLER_FSM_EV_TYPE_INVALID:
 	case E_SESSION_REQ_HANDLER_FSM_EV_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid event type");
	    break;
    }
}
	
void SESSION::RequestHandlerFsm_SetState(_in_ SESSION_REQ_HANDLER_FSM_STATE  new_state)
{
    XDEBUG_DEFINE_FUNC_INFO("RequestHandlerFsm_SetState");
    
    XDEBUG_TRACE1_2("Changing state from %s to %s",
                    RequestHandlerFsmStateToString(m_req_handler_fsm_state),
                    RequestHandlerFsmStateToString(new_state));

    m_req_handler_fsm_state = new_state;
}

void SESSION::RequestHandlerFsm_HandleNewRequestEvent(_in_ SESSION_REQUEST  *p_session_user_request)
{
    XDEBUG_DEFINE_FUNC_INFO("RequestHandlerFsm_HandleNewRequestEvent");
    
    uint32_t next_slot_in_q;
    XDEBUG_TRACE1_0("IN"); 
    switch (m_req_handler_fsm_state)
    {
	case E_SESSION_REQ_HANDLER_FSM_ST_IDLE:

	    /* change state */
	    RequestHandlerFsm_SetState(E_SESSION_REQ_HANDLER_FSM_ST_HANDLING_REQ);


	    /* execute request */
	    ExecuteRequest(p_session_user_request);
	    break;

	case E_SESSION_REQ_HANDLER_FSM_ST_HANDLING_REQ:
	case E_SESSION_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED:
	    if (m_num_in_q == SESSION_QUEUE_CAPACITY(m_requests_q))
	    {
		MS_ASSERT_ZERO("Item queue is full - dropping request");
	    }
	    else
	    {
		/* add request to queue */
		XDEBUG_TRACE1_2("adding request to Q first in Q is:%d num in Q is:%d",m_first_in_q,m_num_in_q); 
		next_slot_in_q =
		    (m_first_in_q + m_num_in_q) % SESSION_QUEUE_CAPACITY(m_requests_q);
		m_requests_q[next_slot_in_q] = *p_session_user_request;
		++m_num_in_q;
	    }

	    /* Move to next queued state in case we haven't already */
	    RequestHandlerFsm_SetState(E_SESSION_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED);
	    break;

	case E_SESSION_REQ_HANDLER_FSM_ST_INVALID:
	case E_SESSION_REQ_HANDLER_FSM_ST_LAST:
	    MS_ASSERT_ZERO("Invalid state");
	    break;
    }
}


void SESSION::RequestHandlerFsm_HandleRequestCompletedEvent()
{
    XDEBUG_DEFINE_FUNC_INFO("RequestHandlerFsm_HandleRequestCompletedEvent");
    
    SESSION_REQUEST *p_next_request;
    XDEBUG_TRACE1_0("IN"); 
    switch (m_req_handler_fsm_state)
    {
	case E_SESSION_REQ_HANDLER_FSM_ST_IDLE:
	    /* unexpected  */
	    MS_ASSERT_ZERO("This event is not exepcted at idle state");

	    /*
	       raise fatal error to notify about the problem.
	       We may have a missing request
	    */
	    /*@todo should we raise this?  */
	    // ITEM_FatalError(p_this, MS_STATUS_ERROR);
	    break;

	case E_SESSION_REQ_HANDLER_FSM_ST_HANDLING_REQ:
	    /* move to idle */
	    MS_ASSERT(m_num_in_q == 0);
	    RequestHandlerFsm_SetState(E_SESSION_REQ_HANDLER_FSM_ST_IDLE);
	    break;

	case E_SESSION_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED:
	    /* pop the next request from queue */
	    MS_ASSERT(m_num_in_q > 0);

	    /* pop the next request */
	    p_next_request = &m_requests_q[m_first_in_q];
	    --m_num_in_q;
	    ++m_first_in_q;
	    if (m_first_in_q == SESSION_QUEUE_CAPACITY(m_requests_q))
	    {
		m_first_in_q = 0;
	    }

	    /* if this was the last request in queue - change state */
	    if (m_num_in_q == 0)
	    {
		RequestHandlerFsm_SetState(E_SESSION_REQ_HANDLER_FSM_ST_HANDLING_REQ);
	    }

	    /* execute the request - Switch from EM to EM to break the stack - avoid stack overflow when the Q has many msgs*/	    
	    XDEBUG_TRACE1_0("calline EM to ExecuteRequest from EM - avoid stack overflow when the Q has many msgs");
	    EVENTMGR::CallNfyFunc_FromEM(ExecuteRequest_EM_ctx,
					 this,
					 p_next_request,
					 sizeof(SESSION_REQUEST));
	    break;

	case E_SESSION_REQ_HANDLER_FSM_ST_INVALID:
	case E_SESSION_REQ_HANDLER_FSM_ST_LAST:
	    MS_ASSERT_ZERO("Invalid state");
	    break;
    }
}

void SESSION::ExecuteRequest_EM_ctx(EVENTMGR_NFY_DATA nfy_data)
{
    SESSION 		*p_session = (SESSION*)(nfy_data.data.nfy_requested_data.p_user_data);
    SESSION_REQUEST  	*p_request = (SESSION_REQUEST*)(nfy_data.data.nfy_requested_data.p_arg);
    p_session->ExecuteRequest(p_request);
}

void SESSION::ExecuteRequest(_in_ SESSION_REQUEST  *p_session_user_request)
{
    XDEBUG_DEFINE_FUNC_INFO("ExecuteRequest");
    
    /*get the item  */
    SESSION_REQ_HANDLER_FSM_EVENT event;
    ITEM* p_item = p_session_user_request->p_item;
    
    /*sanity check*/
    MS_ASSERT((m_current_request_info.p_item ==NULL)
	      && (m_current_request_info.type == E_SESSION_CURRENT_REQ_INFO_TYPE_INVALID));
    /*update current request info*/
    m_current_request_info.p_item = p_session_user_request->p_item;
        
    XDEBUG_TRACE3_2("%s going to execute request on xcon %d",SESSION_DEBUG_PREFIX,p_item->GetXconnection()); 
    /* execute the request by calling items APIm */
    switch (p_session_user_request->type)
    {
	case E_SESSION_REQ_TYPE_UPDATE_PARAMS:	    
	    /*call item to do this*/
	    p_item->UpdateParams(&p_session_user_request->u.update_params.params);
	    /* remove current request info as we finished dealing with it  */
	    memset(&m_current_request_info,0,sizeof(m_current_request_info));
	    /*send complete event to fsm*/
	    event.type = E_SESSION_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
	    RequestHandlerFsm(&event);
	    break;
	case E_SESSION_REQ_TYPE_REMOVE_PARAMS:
	    /*call item to do this*/
	    p_item->RemoveParams(&p_session_user_request->u.update_params.params);
	    /* remove current request info as we finished dealing with it  */
	    memset(&m_current_request_info,0,sizeof(m_current_request_info));
	    /*send complete event to fsm*/
	    event.type = E_SESSION_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
	    RequestHandlerFsm(&event);
	    break;
	case E_SESSION_REQ_TYPE_GET_PARAMS:
	    /*upadate current request info*/
	    m_current_request_info.type = E_SESSION_CURRENT_REQ_INFO_TYPE_GET_PARAMS;
	    m_current_request_info.callback.get_params_done_cb = p_session_user_request->u.get_params.callback;
	    /*call item to do this and pass callback*/
	    p_item->GetParams(SessionGetParamsDoneCallback);
	    break;
	case E_SESSION_REQ_TYPE_DO_ACTION_LIST:
	    /*upadate current request info*/
	    m_current_request_info.type = E_SESSION_CURRENT_REQ_INFO_TYPE_DO_ACTION_LIST;
	    m_current_request_info.callback.action_list_done_cb = p_session_user_request->u.do_action_list.callback;
	    /*call item to do this and pass callback*/
	    p_item->DoActionList(&p_session_user_request->u.do_action_list.action_list,
				 &p_session_user_request->u.do_action_list.params,
				 SessionActionListDoneCallback);
	    break;

	case E_SESSION_REQ_TYPE_UNDO_ACTION_LIST:
	    /*upadate current request info*/
	    m_current_request_info.type = E_SESSION_CURRENT_REQ_INFO_TYPE_UNDO_ACTION_LIST;
	    m_current_request_info.callback.action_list_undone_cb = p_session_user_request->u.undo_action_list.callback;
	    /*call item to do this and pass callback*/
	    p_item->UndoActionList(&p_session_user_request->u.undo_action_list.action_list,
				   SessionActionListUndoneCallback);
	    break;

	case E_SESSION_REQ_TYPE_INVALID:
	case E_SESSION_REQ_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid user request");
	    break;
    }    
}


const char* SESSION::RequestHandlerFsmEventToString(_in_ SESSION_REQ_HANDLER_FSM_EVENT_TYPE event)
{
    switch (event)
    {
	case E_SESSION_REQ_HANDLER_FSM_EV_TYPE_INVALID:
	    return "E_SESSION_REQ_HANDLER_FSM_EV_TYPE_INVALID";
	case E_SESSION_REQ_HANDLER_FSM_EV_TYPE_NEW_REQ:
	    return "E_SESSION_REQ_HANDLER_FSM_EV_TYPE_NEW_REQ";
	case E_SESSION_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE:
	    return "E_SESSION_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE";
	case E_SESSION_REQ_HANDLER_FSM_EV_TYPE_LAST:
	    return "E_SESSION_REQ_HANDLER_FSM_EV_TYPE_LAST";
    }
    return "Event type not found";
}

const char* SESSION::RequestHandlerFsmStateToString(_in_ SESSION_REQ_HANDLER_FSM_STATE state)
{
    switch (state)
    {
	case E_SESSION_REQ_HANDLER_FSM_ST_INVALID:
	    return "E_SESSION_REQ_HANDLER_FSM_ST_INVALID";
	case E_SESSION_REQ_HANDLER_FSM_ST_IDLE:
	    return "E_SESSION_REQ_HANDLER_FSM_ST_IDLE";
	case E_SESSION_REQ_HANDLER_FSM_ST_HANDLING_REQ:
	    return "E_SESSION_REQ_HANDLER_FSM_ST_HANDLING_REQ";
	case E_SESSION_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED:
	    return "E_SESSION_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED";
	case E_SESSION_REQ_HANDLER_FSM_ST_LAST:
	    return "E_SESSION_REQ_HANDLER_FSM_ST_LAST";
    }
    return "State not found";
}

/*****************************************************************************\
\ callback function implementation								    
\*****************************************************************************/


/*callback for do action list  */
void SESSION::SessionActionListDoneCallback(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SessionActionListDoneCallback");
    
    SESSION_REQ_HANDLER_FSM_EVENT 	event;
    ITEM_ACTION_LIST_DONE_CB 		action_list_done_callback;
    SESSION*                        p_session = (SESSION*)p_item->GetUserData(); 
	
    XDEBUG_TRACE1_3("%s request done callback on action list done from xcon=%d action list = %s",
		    SESSION_DEBUG_PREFIX,
		    p_item->GetXconnection(),
		    ITEM::ItemActionListToString(p_action_list));
	
    /*sanity check   */
    MS_ASSERT(p_session != NULL);
    MS_ASSERT(p_session->m_current_request_info.p_item->GetXconnection() == p_item->GetXconnection());
    MS_ASSERT(p_session->m_current_request_info.type == E_SESSION_CURRENT_REQ_INFO_TYPE_DO_ACTION_LIST);

	/* call the ms fusion callback */
    action_list_done_callback = p_session->m_current_request_info.callback.action_list_done_cb;
    MS_ASSERT(action_list_done_callback != NULL);
    XDEBUG_TRACE1_1("calling action list done callback to ms_fusion on xcon = %d",p_item->GetXconnection());
    action_list_done_callback(p_item,p_action_list,p_out_params,result);

	/* remove current request info as we finished dealing with it  */
    memset(&p_session->m_current_request_info,0,sizeof(p_session->m_current_request_info));

	/*fire event to FSM   */
    memset(&event,0,sizeof(event));
    event.type = E_SESSION_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
    p_session->RequestHandlerFsm(&event);
}

/*callback for undo action list  */
void SESSION::SessionActionListUndoneCallback(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SessionActionListUndoneCallback");
    
    SESSION_REQ_HANDLER_FSM_EVENT 	event;
    ITEM_ACTION_LIST_UNDONE_CB 		action_list_undone_callback;
    SESSION*                            p_session = (SESSION*)p_item->GetUserData(); 
    
    XDEBUG_TRACE1_3("%s request done callback on action list undone from xcon=%d action list = %s",
		    SESSION_DEBUG_PREFIX,
		    p_item->GetXconnection(),
		    ITEM::ItemActionListToString(p_action_list));
    /*sanity check   */
    MS_ASSERT(p_session != NULL);
    MS_ASSERT(p_session->m_current_request_info.p_item->GetXconnection() == p_item->GetXconnection());
    MS_ASSERT(p_session->m_current_request_info.type == E_SESSION_CURRENT_REQ_INFO_TYPE_UNDO_ACTION_LIST);
    /*
      fire completed event to req FSM - it looks wrong to first send the event as it can trigger doing another action list before we do the callback
      but the callback may trigger destruction of the item [currently only in MOR] so we have to do it in this order.
      it is very important to save the current request info here since we are going to fire a req completed
      event which can trigger executing another request. in case this next req will be done synchronously [e.g. when the graph was already done by another xcon in input_device sharing]
      the information about the older request will be deleted   
    */
    SESSION_CURRENT_REQ_INFO current_request_info = p_session->m_current_request_info;
    memset(&p_session->m_current_request_info,0,sizeof(p_session->m_current_request_info));
    memset(&event,0,sizeof(event));
    event.type = E_SESSION_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
    p_session->RequestHandlerFsm(&event);
    
    /* call the ms fusion callback */
    action_list_undone_callback = current_request_info.callback.action_list_undone_cb;
    MS_ASSERT(action_list_undone_callback != NULL);
    XDEBUG_TRACE1_1("calling action list undone callback to ms_fusion on xcon = %d",p_item->GetXconnection());
    action_list_undone_callback(p_item,p_action_list,result);
}

/*callback for get params  */
void SESSION::SessionGetParamsDoneCallback(
    _in_ ITEM             *p_item,
    _in_ ITEM_PARAMS      *p_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SessionGetParamsDoneCallback");
    
    SESSION_REQ_HANDLER_FSM_EVENT  	event;
    ITEM_GET_PARAMS_CB 		   	get_params_done_callback;
    SESSION*                       	p_session = (SESSION*)p_item->GetUserData(); 
    
    XDEBUG_TRACE1_2("%s request done callback on get params from xcon=%d",
		    SESSION_DEBUG_PREFIX,
		    p_item->GetXconnection());
    
    /*sanity check */
    MS_ASSERT(p_session != NULL);
    MS_ASSERT(p_session->m_current_request_info.p_item->GetXconnection() == p_item->GetXconnection());
    MS_ASSERT(p_session->m_current_request_info.type == E_SESSION_CURRENT_REQ_INFO_TYPE_GET_PARAMS);
    /* call the ms fusion callback */
    get_params_done_callback = p_session->m_current_request_info.callback.get_params_done_cb;
    MS_ASSERT(get_params_done_callback != NULL);
    XDEBUG_TRACE1_1("calling get params done callback to ms_fusion on xcon = %d",p_item->GetXconnection());
    get_params_done_callback(p_item,p_params,result);
    /* remove current request info as we finished dealing with it  */
    memset(&p_session->m_current_request_info,0,sizeof(p_session->m_current_request_info));
    /*fire event to FSM  */
    memset(&event,0,sizeof(event));
    event.type = E_SESSION_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
    p_session->RequestHandlerFsm(&event);
    
    
}

/*
callback for item events  
*/
void SESSION::SessionRaiseEventCallback(
    _in_ ITEM            *p_item,
    _in_ ITEM_EVENT      *p_event)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SessionRaiseEventCallback");
    
    SESSION* 		p_session = NULL;
    ITEM_EVENT_CB 	callback = NULL; 
    ITEM_INFO* 		p_item_info = NULL;
    
    /*Sanity check*/
    MS_ASSERT(p_item != NULL);
    p_session   = (SESSION*)p_item->GetUserData(); 

    /*Sanity check*/
    MS_ASSERT(p_session != NULL);

    /*call ms_fusion callback  */
    XDEBUG_TRACE1_2("%s raise event callback from xcon = %d",SESSION_DEBUG_PREFIX,p_item->GetXconnection());
    p_item_info = p_session->GetItemInfoByXcon(p_item->GetXconnection());
    MS_ASSERT(p_item_info != NULL);
    callback    = p_item_info->item_event_callback;
    callback(p_item,p_event);
}


/*
callabck that will be called from a shared filter.
this callback will notify all the items that use it that an error occured
*/
void SESSION::SessionSharedResourceErrorCallback(
    _in_ void            *p_user_data,
    _in_ MS_STATUS        error_status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SessionSharedResourceErrorCallback");
    
    SESSION* 	p_session = (SESSION*)p_user_data;
    ITEM* 	p_item 	  = NULL;
    
    XDEBUG_TRACE1_1("%s got error from shared filters!! about to call item fatal error on all active items in this session",SESSION_DEBUG_PREFIX);
    
    for(uint32_t i=0; i<ITEM_ARRAY_CAPACITY(p_session->m_item_info_array); i++)
    {
	p_item = (p_session->m_item_info_array[i]).p_item;
	if(p_item != NULL)
	{
	    XDEBUG_TRACE1_2("%s calling Fatal error on xcon %d",SESSION_DEBUG_PREFIX, p_item->GetXconnection());
	    p_item->FatalError(error_status);
	}
    }
}

/*
callabck that will be called from a shared filter.
this callback will notify all the items that use it that an event occured
*/
void SESSION::SessionSharedResourceEventCallback(
    _in_ void           *p_user_data,
    _in_ ITEM_EVENT     *p_event)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SessionSharedResourceEventCallback");
    
    SESSION* 	p_session = (SESSION*)p_user_data;
    ITEM* 	p_item 	  = NULL;
    
    XDEBUG_TRACE1_1("%s got event from shared filters!! about to call item Event on all active items in this session",SESSION_DEBUG_PREFIX);
    
    for(uint32_t i=0; i<ITEM_ARRAY_CAPACITY(p_session->m_item_info_array); i++)
    {
	p_item = (p_session->m_item_info_array[i]).p_item;
	if(p_item != NULL)
	{
	    XDEBUG_TRACE1_1("calling Item Event on xcon %d",p_item->GetXconnection());
	    p_item->RaiseEvent(p_event);
	}
    }
}

/*
callabck that will be called from a shared filter.
this callback will query all the items that useed in this session 
*/
MS_STATUS SESSION::SessionSharedResourceQueryReplyCallback(
    _in_ void           *p_user_data,
    _in_ QUERY_FROM_FILTER    *p_query,
    _out_ REPLY_TO_FILTER      *p_reply)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SessionSharedResourceQueryCallback");
    
    SESSION* 		p_session = (SESSION*)p_user_data;
    ITEM* 		p_item 	  = NULL;
    MS_STATUS ms_status = MS_STATUS_ERROR;
    
    XDEBUG_TRACE2_1("%s got queryReply call from shared filters. about to call item QueryReply on first active item in this session",SESSION_DEBUG_PREFIX);
    
    /* ask the first item */
    for(uint32_t i=0; i<ITEM_ARRAY_CAPACITY(p_session->m_item_info_array); i++)
    {
	p_item = (p_session->m_item_info_array[i]).p_item;
	if(p_item != NULL)
	{
	    XDEBUG_TRACE1_2("%s calling Item QueryReply on xcon %d - Assuming all other items will return identical reply!",SESSION_DEBUG_PREFIX,p_item->GetXconnection());
	    ms_status = p_item->QueryReply(p_query,p_reply);
	    break;
	}
    }
    return ms_status;
}
