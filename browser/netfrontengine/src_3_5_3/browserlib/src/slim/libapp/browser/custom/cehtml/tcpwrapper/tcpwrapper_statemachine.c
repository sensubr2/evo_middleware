/*
	tcpwrapper_statemachine.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/app/plginwrap.h>
#include <slim/app/plginmgr.h>

#ifdef SLIM_CONFIG_USE_TCPWRAPPER

/*
	define macro
*/
#define	SLIM_TCPWRAPSTM_MAX_HIERARCHY	5		/* the max hierarchy of TCPWrapper State Machine */
#define SLIM_TCPWRAP_INTERVAL	500				/* progress timer (500msec) */

/* define state function */
static	TState TTCPWrapStateMachine_RootState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event);
static		TState TTCPWrapStateMachine_TopState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event);
static			TState TTCPWrapStateMachine_DisConnectState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event);
static				TState TTCPWrapStateMachine_DisConnect_InitializeState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event);
static				TState TTCPWrapStateMachine_ResolveState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event);
static					TState TTCPWrapStateMachine_StartResolveState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event);
static					TState TTCPWrapStateMachine_ResolvePollingState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event);
static				TState TTCPWrapStateMachine_ConnectingState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event);
static					TState TTCPWrapStateMachine_ConnectWaitState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event);
static					TState TTCPWrapStateMachine_ConnectPollingState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event);
static			TState TTCPWrapStateMachine_ConnectState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event);
static				TState TTCPWrapStateMachine_HandshakePollingState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event);
static				TState TTCPWrapStateMachine_HandshakeWaitState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event);
static				TState TTCPWrapStateMachine_CommunicationState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event);
static					TState TTCPWrapStateMachine_RunningState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event);
static					TState TTCPWrapStateMachine_ReadWaitState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event);
static					TState TTCPWrapStateMachine_ReadPollingState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event);
static					TState TTCPWrapStateMachine_WriteWaitState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event);
static					TState TTCPWrapStateMachine_WritePollingState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event);
static			TState TTCPWrapStateMachine_FinalizeState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event);

/** 
 *	@retval 0 none parents
 *	@retval TTCPWrapStateMachine_TopState		initial state
 */
static  TState
TTCPWrapStateMachine_RootState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event)
{
	SLIM_ASSERT(self && in_event);

	switch (in_event->fEvent.fId) {
		case STATEMACHINE_EVENT_ID_INIT:
			return (TState)TTCPWrapStateMachine_TopState; /* intial state */
		case STATEMACHINE_EVENT_ID_ENTRY:
			SLIM_DP(("*****TTCPWrapStateMachine_RootState ENTRY******"));
			break;
		case STATEMACHINE_EVENT_ID_EXIT:
			SLIM_DP(("*****TTCPWrapStateMachine_RootState EXIT******"));
			break;
		default:
			break;
	}
	return 0;
}

/** 
 *	@retval 0		The state handled the event
 *	@retval TTCPWrapStateMachine_InitializeState		initial state
 */
static  TState
TTCPWrapStateMachine_TopState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event)
{
	SLIM_ASSERT(self && in_event);

	switch (in_event->fEvent.fId) {
		case STATEMACHINE_EVENT_ID_INIT:
			return (TState)TTCPWrapStateMachine_DisConnectState; /* intial state */
		case STATEMACHINE_EVENT_ID_ENTRY:
			SLIM_DP(("*****TTCPWrapStateMachine_TopState ENTRY******"));
			break;
		case STATEMACHINE_EVENT_ID_EXIT:
			SLIM_DP(("*****TTCPWrapStateMachine_TopState EXIT******"));
			break;
		case SLIM_TCPWRAP_EVENT_CHECK_AVAIL:
			in_event->fReturn = (slim_int)slim_false;
			return 0;
		case STATEMACHINE_EVENT_ID_DONE:
			break;
		default:
			SLIM_DP(("*****TTCPWrapStateMachine_TopState catch event ******"));
			return 0;
	}
	return (TState)TTCPWrapStateMachine_RootState;
}

/**
 *	@retval 0		The state handled the event
 *	@retval TTCPWrapStateMachine_TopState		State of parents
 */
static  TState
TTCPWrapStateMachine_DisConnectState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event)
{
	SLIM_ASSERT(self && in_event);

	switch (in_event->fEvent.fId) {
		case STATEMACHINE_EVENT_ID_INIT:
			return (TState)TTCPWrapStateMachine_DisConnect_InitializeState;
		case STATEMACHINE_EVENT_ID_ENTRY:
			SLIM_DP(("*****TTCPWrapStateMachine_DisConnectState ENTRY******"));
			break;
		case STATEMACHINE_EVENT_ID_EXIT:
			SLIM_DP(("*****TTCPWrapStateMachine_DisConnectState EXIT******"));
			break;
		case SLIM_TCPWRAP_EVENT_DISCONNECT:
			/* change to next state. TCP Close action will be done in TTCPWrapStateMachine_FinalizeState */
			return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_FinalizeState);
		case SLIM_TCPWRAP_EVENT_ABORT:
			/* none action */
			return 0;
		case SLIM_TCPWRAP_EVENT_CHECK_AVAIL:
			in_event->fReturn = (slim_int)slim_false;
			return 0;
		default:
			break;
	}
	return (TState)TTCPWrapStateMachine_TopState;
}

/**
 *	@retval 0		The state handled the event
 *	@retval TTCPWrapStateMachine_DisConnectState		State of parents
 */
static  TState
TTCPWrapStateMachine_DisConnect_InitializeState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event)
{
	slim_int ret;

	SLIM_ASSERT(self && in_event);

	switch (in_event->fEvent.fId) {
		case STATEMACHINE_EVENT_ID_INIT:
			break;
		case STATEMACHINE_EVENT_ID_ENTRY:
			SLIM_DP(("*****TTCPWrapStateMachine_DisConnect_InitializeState ENTRY******"));
			break;
		case STATEMACHINE_EVENT_ID_EXIT:
			SLIM_DP(("*****TTCPWrapStateMachine_DisConnect_InitializeState EXIT******"));
			break;
		case STATEMACHINE_EVENT_ID_EXCEPTION:
			SLIM_DP(("*****TTCPWrapStateMachine_DisConnect_InitializeState EXCEPTION******"));
			TPluginStream_EventNotify(self->fStream, SLIM_PLUGIN_EVENT_CONNECTION, SLIM_PLUGIN_CONNECTION_FAILED, slim_nil);
			return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_DisConnect_InitializeState);
		case SLIM_TCPWRAP_EVENT_CONNECT:
			/* Directly connect from connection event */
			ret = self->fStream->fTable.fStartConnectProc(self->fStream, in_event);
			switch (ret) {
				case SLIM_E_OK:
					/* When the host name is IP Address, go to connect. */
					return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_ConnectingState);
				case SLIM_E_INVAL:
					/* When the host name is not IP Address, go to resolve. */
					return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_ResolveState);
				case SLIM_E_NOMEM:
					return TStateMachine_ThrowException(&self->fBase);
				default:
					SLIM_ASSERT(slim_false);
					break;
			}
			return 0;
		case SLIM_TCPWRAP_EVENT_ABORT:
			/* none action */
			return 0;
		default:
			break;
	}
	return (TState)TTCPWrapStateMachine_DisConnectState;
}

/**
 *	@retval 0		The state handled the event
 *	@retval TTCPWrapStateMachine_DisConnectState		State of parents
 */
static  TState
TTCPWrapStateMachine_ResolveState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event)
{
	SLIM_ASSERT(self && in_event);

	switch (in_event->fEvent.fId) {
		case STATEMACHINE_EVENT_ID_INIT:
			return (TState)TTCPWrapStateMachine_StartResolveState;
		case STATEMACHINE_EVENT_ID_ENTRY:
			SLIM_DP(("*****TTCPWrapStateMachine_ResolveState ENTRY******"));
			break;
		case STATEMACHINE_EVENT_ID_EXIT:
			SLIM_DP(("*****TTCPWrapStateMachine_ResolveState EXIT******"));
			break;
		case SLIM_TCPWRAP_EVENT_ABORT:
			/* none action */
			return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_DisConnect_InitializeState);
		default:
			break;
	}
	return (TState)TTCPWrapStateMachine_DisConnectState;
}

static  TState
TTCPWrapStateMachine_StartResolveState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event)
{
	slim_int ret;

	SLIM_ASSERT(self && in_event);

	switch (in_event->fEvent.fId) {
		case STATEMACHINE_EVENT_ID_INIT:
			break;
		case STATEMACHINE_EVENT_ID_ENTRY:
			SLIM_DP(("*****TTCPWrapStateMachine_StartResolveState ENTRY******"));
			ret = TPluginStream_ResolverProgress_start(self->fStream, SLIM_TCPWRAP_INTERVAL);
			if	(ret != SLIM_TPM_E_OK) {
				return TStateMachine_ThrowException(&self->fBase);
			} else {
				return 0;
			}
		case STATEMACHINE_EVENT_ID_EXIT:
			SLIM_DP(("*****TTCPWrapStateMachine_StartResolveState EXIT******"));
			TPluginStream_ResolverProgress_stop(self->fStream);
			return 0;
		case SLIM_TCPWRAP_EVENT_ABORT:
			/* none action */
			return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_DisConnect_InitializeState);
		case STATEMACHINE_EVENT_ID_EXCEPTION:
			SLIM_DP(("*****TTCPWrapStateMachine_StartResolveState EXCEPTION******"));
			TPluginStream_EventNotify(self->fStream, SLIM_PLUGIN_EVENT_CONNECTION, SLIM_PLUGIN_CONNECTION_FAILED, slim_nil);
			return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_DisConnect_InitializeState);
		case SLIM_TCPWRAP_EVENT_PROGRESS:
			/* and get DNS ticket. */
			ret = self->fStream->fTable.fStartResolveProc(self->fStream, in_event);
			switch(ret){
				case SLIM_E_OK:
					/*When getting the ticket is success, then wait for resolving.*/
					return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_ResolvePollingState);
				case SLIM_E_GENERIC:
					SLIM_DP(("*****TTCPWrapStateMachine_StartResolveState Error******"));
					TPluginStream_EventNotify(self->fStream, SLIM_PLUGIN_EVENT_CONNECTION, SLIM_PLUGIN_CONNECTION_FAILED, slim_nil);
					return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_DisConnect_InitializeState);
				case SLIM_E_WOULDBLOCK:
					return 0;
			}
			break;
		default:
			break;
	}
	return (TState)TTCPWrapStateMachine_ResolveState;
}

/**
 *	@retval 0		The state handled the event
 *	@retval TTCPWrapStateMachine_ResolveState		State of parents
 */
static  TState
TTCPWrapStateMachine_ResolvePollingState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event)
{
	slim_int ret;

	SLIM_ASSERT(self && in_event);

	switch (in_event->fEvent.fId) {
		case STATEMACHINE_EVENT_ID_INIT:
			break;
		case STATEMACHINE_EVENT_ID_ENTRY:
			SLIM_DP(("*****TTCPWrapStateMachine_ResolvePollingState ENTRY******"));
			ret = TPluginStream_ResolverProgress_start(self->fStream, SLIM_TCPWRAP_INTERVAL);
			if	(ret != SLIM_TPM_E_OK) {
				return TStateMachine_ThrowException(&self->fBase);
			} else {
				return 0;
			}
		case STATEMACHINE_EVENT_ID_EXIT:
			SLIM_DP(("*****TTCPWrapStateMachine_ResolvePollingState EXIT******"));
			TPluginStream_ResolverProgress_stop(self->fStream);
			return 0;
		case STATEMACHINE_EVENT_ID_EXCEPTION:
			SLIM_DP(("*****TTCPWrapStateMachine_ResolvePollingState EXCEPTION******"));
			TPluginStream_EventNotify(self->fStream, SLIM_PLUGIN_EVENT_CONNECTION, SLIM_PLUGIN_CONNECTION_FAILED, slim_nil);
			return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_DisConnect_InitializeState);
		case SLIM_TCPWRAP_EVENT_PROGRESS:
			ret = self->fStream->fTable.fResolveProc(self->fStream, in_event);
			switch (ret) {
				case SLIM_E_OK:
					/* go to tcp connect */
					return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_ConnectingState);
				case SLIM_E_IOSLEEP:
				case SLIM_E_WOULDBLOCK:
					return 0;
				case SLIM_E_GENERIC:
					/* notify plugin the connection result  */
					SLIM_DP(("*****TTCPWrapStateMachine_ResolvePollingState Error******"));
					TPluginStream_EventNotify(self->fStream, SLIM_PLUGIN_EVENT_CONNECTION, SLIM_PLUGIN_CONNECTION_FAILED, slim_nil);
					return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_DisConnect_InitializeState);
				default:
					SLIM_ASSERT(slim_false);
					break;
			}
			break;
		case SLIM_TCPWRAP_EVENT_ABORT:
			/* none action */
			return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_DisConnect_InitializeState);
		default:
			break;
	}
	return (TState)TTCPWrapStateMachine_ResolveState;
}

/**
 *	@retval 0		The state handled the event
 *	@retval TTCPWrapStateMachine_DisConnectState		State of parents
 */
static	TState 
TTCPWrapStateMachine_ConnectingState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event)
{
	slim_int ret;
	SLIM_ASSERT(self && in_event);

	switch (in_event->fEvent.fId) {
		case STATEMACHINE_EVENT_ID_INIT:
			return (TState)TTCPWrapStateMachine_ConnectPollingState;
		case STATEMACHINE_EVENT_ID_ENTRY:
			SLIM_DP(("*****TTCPWrapStateMachine_ConnectingState ENTRY******"));
			ret = self->fStream->fTable.fOpenProc(self->fStream, in_event);
			if(ret == -1){
				return TStateMachine_ThrowException(&self->fBase);
			}
			return 0;
		case STATEMACHINE_EVENT_ID_EXCEPTION:
			SLIM_DP(("*****TTCPWrapStateMachine_ConnectingState EXCEPTION******"));
			TPluginStream_EventNotify(self->fStream, SLIM_PLUGIN_EVENT_CONNECTION, SLIM_PLUGIN_CONNECTION_FAILED, slim_nil);
			return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_DisConnect_InitializeState);
		case STATEMACHINE_EVENT_ID_EXIT:
			SLIM_DP(("*****TTCPWrapStateMachine_ConnectingState EXIT******"));
			break;
		case SLIM_TCPWRAP_EVENT_ABORT:
			/* none action */
			return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_DisConnect_InitializeState);
		case SLIM_TCPWRAP_EVENT_CHECK_AVAIL:
			in_event->fReturn = (slim_int)slim_true;
			return 0;
		default:
			break;
	}
	return (TState)TTCPWrapStateMachine_DisConnectState;
}

/**
 *	@retval 0		The state handled the event
 *	@retval TTCPWrapStateMachine_DisConnectState		State of parents
 */
static  TState
TTCPWrapStateMachine_ConnectWaitState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event)
{
	slim_int ret;

	SLIM_ASSERT(self && in_event);
	
	switch (in_event->fEvent.fId) {
		case STATEMACHINE_EVENT_ID_INIT:
			break;
		case STATEMACHINE_EVENT_ID_ENTRY:
			SLIM_DP(("*****TTCPWrapStateMachine_ConnectWaitState ENTRY******"));
			break;
		case STATEMACHINE_EVENT_ID_EXIT:
			SLIM_DP(("*****TTCPWrapStateMachine_ConnectWaitState EXIT******"));
			break;
		case SLIM_TCPWRAP_EVENT_CONNECT_NOTIFY:
			/*  connect from connection result notify event  */
			ret = self->fStream->fTable.fConnectProc(self->fStream, in_event);
			switch (ret) {
				case SLIM_E_OK:
					if (self->fStream->fIsSecure) {
						return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_ConnectState);
					} else {
						/* notify plugin the connection result  */
						return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_CommunicationState);
					}
				case SLIM_E_WOULDBLOCK:
					return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_ConnectPollingState);
				case SLIM_E_IOSLEEP:
					break;
				case SLIM_E_GENERIC:
					/* notify plugin the connection result  */
					SLIM_DP(("*****TTCPWrapStateMachine_ConnectWaitState Error******"));
					TPluginStream_EventNotify(self->fStream, SLIM_PLUGIN_EVENT_CONNECTION, SLIM_PLUGIN_CONNECTION_FAILED, slim_nil);
					return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_DisConnect_InitializeState);
				default:
					SLIM_ASSERT(slim_false);
					break;
			}
			return 0;
		case SLIM_TCPWRAP_EVENT_ABORT:
			self->fStream->fTable.fCloseProc(self->fStream, in_event);
			return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_DisConnect_InitializeState);
		default:
			break;
	}
	return (TState)TTCPWrapStateMachine_ConnectingState;
}

/**
 *	@retval 0		The state handled the event
 *	@retval TTCPWrapStateMachine_DisConnectState		State of parents
 */
static  TState
TTCPWrapStateMachine_ConnectPollingState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event)
{
	slim_int ret;

	SLIM_ASSERT(self && in_event);
	
	switch (in_event->fEvent.fId) {
		case STATEMACHINE_EVENT_ID_INIT:
			break;
		case STATEMACHINE_EVENT_ID_ENTRY:
			SLIM_DP(("*****TTCPWrapStateMachine_ConnectPollingState ENTRY******"));
			ret = TPluginStream_Progress_start(self->fStream, SLIM_TCPWRAP_INTERVAL);
			if	(ret != SLIM_TPM_E_OK) {
				return TStateMachine_ThrowException(&self->fBase);
			} else {
				return 0;
			}
		case STATEMACHINE_EVENT_ID_EXIT:
			SLIM_DP(("*****TTCPWrapStateMachine_ConnectPollingState EXIT******"));
			TPluginStream_Progress_stop(self->fStream);
			return 0;
		case STATEMACHINE_EVENT_ID_EXCEPTION:
			SLIM_DP(("*****TTCPWrapStateMachine_ConnectPollingState EXCEPTION******"));
			TPluginStream_EventNotify(self->fStream, SLIM_PLUGIN_EVENT_CONNECTION, SLIM_PLUGIN_CONNECTION_FAILED, slim_nil);
			return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_DisConnect_InitializeState);
		case SLIM_TCPWRAP_EVENT_PROGRESS:
			/* connect from progress event */
			ret = self->fStream->fTable.fConnectProc(self->fStream, in_event);
			switch (ret) {
				case SLIM_E_OK:
					if (self->fStream->fIsSecure) {
						return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_ConnectState);
					} else {
						return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_CommunicationState);
					}
				case SLIM_E_WOULDBLOCK:
					/* not transition */
					break;
				case SLIM_E_IOSLEEP:
					return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_ConnectWaitState);
				case SLIM_E_GENERIC:
					SLIM_DP(("*****TTCPWrapStateMachine_ConnectPollingState Error******"));
					TPluginStream_EventNotify(self->fStream, SLIM_PLUGIN_EVENT_CONNECTION, SLIM_PLUGIN_CONNECTION_FAILED, slim_nil);
					return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_DisConnect_InitializeState);
				default:
					SLIM_ASSERT(slim_false);
					break;
			}
			return 0;
		case SLIM_TCPWRAP_EVENT_ABORT:
			self->fStream->fTable.fCloseProc(self->fStream, in_event);
			return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_DisConnect_InitializeState);
		default:
			break;
	}
	return (TState)TTCPWrapStateMachine_ConnectingState;
}

/**
 *	@retval 0		The state handled the event
 *	@retval TTCPWrapStateMachine_TopState		State of parents
 */
static	TState 
TTCPWrapStateMachine_ConnectState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event)
{
	slim_int ret;
	SLIM_ASSERT(self && in_event);
	
	switch (in_event->fEvent.fId) {
		case STATEMACHINE_EVENT_ID_INIT:
			return (TState)TTCPWrapStateMachine_HandshakePollingState;
		case STATEMACHINE_EVENT_ID_ENTRY:
			SLIM_DP(("*****TTCPWrapStateMachine_ConnectState ENTRY******"));
			if (self->fStream->fIsSecure) {
				ret = self->fStream->fTable.fStartSecureProc(self->fStream, in_event);
				if (ret != SLIM_E_OK) {
					return TStateMachine_ThrowException(&self->fBase);
				}
			}
			return 0;
		case STATEMACHINE_EVENT_ID_EXIT:
			if (self->fStream->fIsSecure) {
				self->fStream->fTable.fEndSecureProc(self->fStream, in_event);
			}
			SLIM_DP(("*****TTCPWrapStateMachine_ConnectState EXIT******"));
			break;
		case STATEMACHINE_EVENT_ID_EXCEPTION:
			SLIM_DP(("*****TTCPWrapStateMachine_ConnectState EXCEPTION******"));
			TPluginStream_EventNotify(self->fStream, SLIM_PLUGIN_EVENT_CONNECTION, SLIM_PLUGIN_CONNECTION_FAILED, slim_nil);
			return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_DisConnectState);
		case SLIM_TCPWRAP_EVENT_DISCONNECT:
			return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_FinalizeState);
		case SLIM_TCPWRAP_EVENT_CHECK_AVAIL:
			in_event->fReturn = (slim_int)slim_true;
			return 0;
		default:
			break;
	}
	return (TState)TTCPWrapStateMachine_TopState;
}

/**
 *	@retval 0		The state handled the event
 *	@retval TTCPWrapStateMachine_ConnectState		State of parents
 */
static	TState 
TTCPWrapStateMachine_HandshakePollingState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event)
{
	slim_int ret;
	SLIM_ASSERT(self && in_event);
	
	switch (in_event->fEvent.fId) {
		case STATEMACHINE_EVENT_ID_INIT:
			break;
		case STATEMACHINE_EVENT_ID_ENTRY:
			SLIM_DP(("*****TTCPWrapStateMachine_HandshakePollingState ENTRY******"));
			ret = TPluginStream_Progress_start(self->fStream, 1);
			if (ret != SLIM_TPM_E_OK) {
				return TStateMachine_ThrowException(&self->fBase);
			}
			return 0;
			break;
		case STATEMACHINE_EVENT_ID_EXIT:
			SLIM_DP(("*****TTCPWrapStateMachine_HandshakePollingState EXIT******"));
			TPluginStream_Progress_stop(self->fStream);
			break;
		case STATEMACHINE_EVENT_ID_EXCEPTION:
			SLIM_DP(("*****TTCPWrapStateMachine_HandshakePollingState EXCEPTION******"));
			TPluginStream_EventNotify(self->fStream, SLIM_PLUGIN_EVENT_CONNECTION, SLIM_PLUGIN_CONNECTION_FAILED, slim_nil);
			return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_DisConnectState);
		case SLIM_TCPWRAP_EVENT_PROGRESS:
		case SLIM_TCPWRAP_EVENT_WRITE_NOTIFY:
		case SLIM_TCPWRAP_EVENT_READ_NOTIFY:
			/* tcp read from progress event */
			ret = self->fStream->fTable.fHandshakeProc(self->fStream, in_event);
			switch (ret) {
				case SLIM_E_OK:
					return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_CommunicationState);					
					break;
				case SLIM_E_IOSLEEP:
					return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_HandshakeWaitState);
					break;
				case SLIM_E_WOULDBLOCK:
					/* not transition */
					break;
				case SLIM_E_GENERIC:
				default:
					SLIM_DP(("*****TTCPWrapStateMachine_HandshakePollingState Error******"));
					TPluginStream_EventNotify(self->fStream, SLIM_PLUGIN_EVENT_CONNECTION, SLIM_PLUGIN_CONNECTION_FAILED, slim_nil);
					return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_DisConnectState);
			}
			return 0;
		case SLIM_TCPWRAP_EVENT_ABORT:
			self->fStream->fTable.fCloseProc(self->fStream, in_event);
			return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_DisConnectState);
		default:
			break;
	}
	return (TState)TTCPWrapStateMachine_ConnectState;
}

/**
 *	@retval 0		The state handled the event
 *	@retval TTCPWrapStateMachine_ConnectState		State of parents
 */
static	TState 
TTCPWrapStateMachine_HandshakeWaitState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event)
{
	slim_int ret;
	SLIM_ASSERT(self && in_event);
	
	switch (in_event->fEvent.fId) {
		case STATEMACHINE_EVENT_ID_INIT:
			break;
		case STATEMACHINE_EVENT_ID_ENTRY:
			SLIM_DP(("*****TTCPWrapStateMachine_HandshakePollingState ENTRY******"));
			break;
		case STATEMACHINE_EVENT_ID_EXIT:
			SLIM_DP(("*****TTCPWrapStateMachine_HandshakePollingState EXIT******"));
			break;
		case SLIM_TCPWRAP_EVENT_WRITE_NOTIFY:
		case SLIM_TCPWRAP_EVENT_READ_NOTIFY:
			/*  connect from connection result notify event  */
			ret = self->fStream->fTable.fHandshakeProc(self->fStream, in_event);
			switch (ret) {
				case SLIM_E_OK:
					/* notify plugin the connection result  */
					return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_CommunicationState);
				case SLIM_E_WOULDBLOCK:
					return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_HandshakePollingState);
				case SLIM_E_IOSLEEP:
					break;
				case SLIM_E_GENERIC:
					/* notify plugin the connection result  */
					SLIM_DP(("*****TTCPWrapStateMachine_HandshakeWaitState Error******"));
					TPluginStream_EventNotify(self->fStream, SLIM_PLUGIN_EVENT_CONNECTION, SLIM_PLUGIN_CONNECTION_FAILED, slim_nil);
					return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_DisConnectState);
				default:
					SLIM_ASSERT(slim_false);
					break;
			}
			return 0;
		case SLIM_TCPWRAP_EVENT_ABORT:
			self->fStream->fTable.fCloseProc(self->fStream, in_event);
			return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_DisConnectState);
		default:
			break;
	}
	return (TState)TTCPWrapStateMachine_ConnectState;
}

/**
 *	@retval 0		The state handled the event
 *	@retval TTCPWrapStateMachine_ConnectState		State of parents
 */
static  TState
TTCPWrapStateMachine_CommunicationState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event)
{
	SLIM_ASSERT(self && in_event);
	
	switch (in_event->fEvent.fId) {
		case STATEMACHINE_EVENT_ID_INIT:
			return (TState)TTCPWrapStateMachine_RunningState;
		case STATEMACHINE_EVENT_ID_ENTRY:
			SLIM_DP(("*****TTCPWrapStateMachine_CommunicationState ENTRY******"));
			break;
		case STATEMACHINE_EVENT_ID_EXIT:
			SLIM_DP(("*****TTCPWrapStateMachine_CommunicationState EXIT******"));
			break;
		case SLIM_TCPWRAP_EVENT_ABORT:
			return 0;
		default:
			break;
	}
	return (TState)TTCPWrapStateMachine_ConnectState;
}

/**
 *	@retval 0		The state handled the event
 *	@retval TTCPWrapStateMachine_CommunicationState		State of parents
 */
static  TState
TTCPWrapStateMachine_RunningState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event)
{
	slim_int ret;
	slim_bool has_buf;

	SLIM_ASSERT(self && in_event);
	
	switch (in_event->fEvent.fId) {
		case STATEMACHINE_EVENT_ID_INIT:
			break;
		case STATEMACHINE_EVENT_ID_ENTRY:
			SLIM_DP(("*****TTCPWrapStateMachine_RunningState ENTRY******"));
			/* It maintains it in this state even if failing. */
			/* because read event and write event can be received in this state */
			ret = TPluginStream_Progress_start(self->fStream, SLIM_TCPWRAP_INTERVAL);
			if	(ret != SLIM_TPM_E_OK) {
				SLIM_DP(("*****TTCPWrapStateMachine_RunningState EXCEPTION******"));
				return 0;
			} else {
				TPluginStream_EventNotify(self->fStream, SLIM_PLUGIN_EVENT_CONNECTION, SLIM_PLUGIN_CONNECTED, slim_nil);
				return 0;
			}
		case STATEMACHINE_EVENT_ID_EXIT:
			SLIM_DP(("*****TTCPWrapStateMachine_RunningState EXIT******"));
			TPluginStream_Progress_stop(self->fStream);
			return 0;
		case SLIM_TCPWRAP_EVENT_READ:
			/* Directly tcp read from read event */
			ret = self->fStream->fTable.fCanReadWriteProc(self->fStream, in_event, SLIM_STREAM_READ);
			if (ret == SLIM_STREAM_READ) {
				ret = self->fStream->fTable.fReadProc(self->fStream, in_event);
	
				/* not state transition if read success or read error  */
				if (ret >= 0 || ret == SLIM_E_GENERIC) {
					return 0;
				}
				switch (ret) {
					case SLIM_E_WOULDBLOCK:
						return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_ReadPollingState);
					case SLIM_E_IOSLEEP:
						return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_ReadWaitState);
					default:
						SLIM_ASSERT(slim_false);
						break;
				}
			}
			return 0;
		case SLIM_TCPWRAP_EVENT_WRITE:
			/* Directly tcp write from write event */
			ret = self->fStream->fTable.fCanReadWriteProc(self->fStream, in_event, SLIM_STREAM_WRITE);
			if (ret == SLIM_STREAM_WRITE) {
				ret = self->fStream->fTable.fWriteProc(self->fStream, in_event);
				/* not state transition if write success or write error  */
				if (ret >= 0 || ret == SLIM_E_GENERIC) {
					slim_int write_r;

					if (ret >= 0) {
						write_r = SLIM_PLUGIN_WRITE_COMPLETE;
					} else {
						write_r = SLIM_PLUGIN_WRITE_FAILED;
					}
					TPluginStream_EventNotify(self->fStream, SLIM_PLUGIN_EVENT_WRITE, write_r, slim_nil);
					return 0;
				}
				switch (ret) {
					case SLIM_E_WOULDBLOCK:
						return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_WritePollingState);
					case SLIM_E_IOSLEEP:
						return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_WriteWaitState);
					default:
						SLIM_ASSERT(slim_false);
						break;
				}
			}else{
				return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_WritePollingState);
			}
			return 0;
		case SLIM_TCPWRAP_EVENT_PROGRESS:
			/* Directly tcp write from write event */
			ret = self->fStream->fTable.fCanReadWriteProc(self->fStream, in_event, SLIM_STREAM_READWRITE);
			if (ret == SLIM_STREAM_READWRITE) {
				/* tcp read from progress event */
				has_buf = TPluginStream_DoesHaveReadBuffer(self->fStream);
				ret = self->fStream->fTable.fReadProc(self->fStream, in_event);
				if (ret > 0 && !has_buf) {
					TPluginStream_EventNotify(self->fStream, SLIM_PLUGIN_EVENT_READ, SLIM_PLUGIN_READ_ENABLE, (slim_opaque)ret);
				} else if (ret == 0) {
					TPluginStream_EventNotify(self->fStream, SLIM_PLUGIN_EVENT_READ, SLIM_PLUGIN_READ_COMPLETE, (slim_opaque)ret);
				} else if (ret == SLIM_E_GENERIC) {
					TPluginStream_EventNotify(self->fStream, SLIM_PLUGIN_EVENT_READ, SLIM_PLUGIN_READ_FAILED, slim_nil);
				}
				/* not state transition if read success or read error  */
				if (ret >= 0 || ret == SLIM_E_GENERIC) {
					return 0;
				}
				switch (ret) {
					case SLIM_E_WOULDBLOCK:
						return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_ReadPollingState);
					case SLIM_E_IOSLEEP:
						return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_ReadWaitState);
					default:
						SLIM_ASSERT(slim_false);
						break;
				}
				return 0;
			} else {
				return 0;
			}
		case SLIM_TCPWRAP_EVENT_ABORT:
			return 0;
		default:
			break;
	}
	return (TState)TTCPWrapStateMachine_CommunicationState;
}

/**
 *	@retval 0		The state handled the event
 *	@retval TTCPWrapStateMachine_CommunicationState		State of parents
 */
static  TState
TTCPWrapStateMachine_ReadWaitState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event)
{
	slim_int ret;
	slim_bool has_buf;

	SLIM_ASSERT(self && in_event);
	
	switch (in_event->fEvent.fId) {
		case STATEMACHINE_EVENT_ID_INIT:
			break;
		case STATEMACHINE_EVENT_ID_ENTRY:
			SLIM_DP(("*****TTCPWrapStateMachine_ReadWaitState ENTRY******"));
			break;
		case STATEMACHINE_EVENT_ID_EXIT:
			SLIM_DP(("*****TTCPWrapStateMachine_ReadWaitState EXIT******"));
			break;
		case SLIM_TCPWRAP_EVENT_READ_NOTIFY:
			/* tcp read from read notify event */
			ret = self->fStream->fTable.fCanReadWriteProc(self->fStream, in_event, SLIM_STREAM_READ);
			if (ret == SLIM_STREAM_READ) {
				has_buf = TPluginStream_DoesHaveReadBuffer(self->fStream);
				ret = self->fStream->fTable.fReadProc(self->fStream, in_event);
				if (ret > 0 && !has_buf) {
					TPluginStream_EventNotify(self->fStream, SLIM_PLUGIN_EVENT_READ, SLIM_PLUGIN_READ_ENABLE, (slim_opaque)ret);
				} else if (ret == 0) {
					TPluginStream_EventNotify(self->fStream, SLIM_PLUGIN_EVENT_READ, SLIM_PLUGIN_READ_COMPLETE, (slim_opaque)ret);
				} else if (ret == SLIM_E_GENERIC) {
					TPluginStream_EventNotify(self->fStream, SLIM_PLUGIN_EVENT_READ, SLIM_PLUGIN_READ_FAILED, slim_nil);
				}
				/* change to next state(TTCPWrapStateMachine_RunningState) if read success or read error  */
				if (ret >= 0 || ret == SLIM_E_GENERIC) {
					return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_RunningState);
				}
				switch (ret) {
					case SLIM_E_WOULDBLOCK:
						return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_ReadPollingState);
					case SLIM_E_IOSLEEP:
						/* not transition */
						break;
					default:
						SLIM_ASSERT(slim_false);
						break;
				}
				return 0;
			} else {
				return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_ReadPollingState);
			}
		case SLIM_TCPWRAP_EVENT_ABORT:
			return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_RunningState);
		default:
			break;
	}
	return (TState)TTCPWrapStateMachine_CommunicationState;
}

/**
 *	@retval 0		The state handled the event
 *	@retval TTCPWrapStateMachine_CommunicationState		State of parents
 */
static  TState
TTCPWrapStateMachine_ReadPollingState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event)
{
	slim_int ret;
	slim_bool has_buf;

	SLIM_ASSERT(self && in_event);
	
	switch (in_event->fEvent.fId) {
		case STATEMACHINE_EVENT_ID_INIT:
			break;
		case STATEMACHINE_EVENT_ID_ENTRY:
			SLIM_DP(("*****TTCPWrapStateMachine_ReadPollingState ENTRY******"));
			ret = TPluginStream_Progress_start(self->fStream, SLIM_TCPWRAP_INTERVAL);
			if	(ret != SLIM_TPM_E_OK) {
				return TStateMachine_ThrowException(&self->fBase);
			} else {
				return 0;
			}
		case STATEMACHINE_EVENT_ID_EXIT:
			SLIM_DP(("*****TTCPWrapStateMachine_ReadPollingState EXIT******"));
			TPluginStream_Progress_stop(self->fStream);
			return 0;
		case STATEMACHINE_EVENT_ID_EXCEPTION:
			SLIM_DP(("*****TTCPWrapStateMachine_ReadPollingState EXCEPTION******"));
			TPluginStream_EventNotify(self->fStream, SLIM_PLUGIN_EVENT_READ, SLIM_PLUGIN_READ_FAILED, slim_nil);
			return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_RunningState);
		case SLIM_TCPWRAP_EVENT_PROGRESS:
			/* tcp read from progress event */
			ret = self->fStream->fTable.fCanReadWriteProc(self->fStream, in_event, SLIM_STREAM_READ);
			if (ret == SLIM_STREAM_READ) {
				has_buf = TPluginStream_DoesHaveReadBuffer(self->fStream);
				ret = self->fStream->fTable.fReadProc(self->fStream, in_event);
				if (ret > 0 && !has_buf) {
					TPluginStream_EventNotify(self->fStream, SLIM_PLUGIN_EVENT_READ, SLIM_PLUGIN_READ_ENABLE, (slim_opaque)ret);
				} else if (ret == 0) {
					TPluginStream_EventNotify(self->fStream, SLIM_PLUGIN_EVENT_READ, SLIM_PLUGIN_READ_COMPLETE, (slim_opaque)ret);
				} else if (ret == SLIM_E_GENERIC) {
					TPluginStream_EventNotify(self->fStream, SLIM_PLUGIN_EVENT_READ, SLIM_PLUGIN_READ_FAILED, slim_nil);
				}
				if (ret >= 0 || ret == SLIM_E_GENERIC) {
					return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_RunningState);
				}
				switch (ret) {
					case SLIM_E_WOULDBLOCK:
						break;
					case SLIM_E_IOSLEEP:
						return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_ReadWaitState);
					default:
						SLIM_ASSERT(slim_false);
						break;
				}
			}
			return 0;
		case SLIM_TCPWRAP_EVENT_ABORT:
			return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_RunningState);
		default:
			break;
	}
	return (TState)TTCPWrapStateMachine_CommunicationState;
}

/**
 *	@retva 0		The state handled the event
 *	@retva TTCPWrapStateMachine_CommunicationState		State of parents
 */
static  TState
TTCPWrapStateMachine_WriteWaitState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event)
{
	slim_int ret;

	SLIM_ASSERT(self && in_event);
	
	switch (in_event->fEvent.fId) {
		case STATEMACHINE_EVENT_ID_INIT:
			break;
		case STATEMACHINE_EVENT_ID_ENTRY:
			SLIM_DP(("*****TTCPWrapStateMachine_WriteWaitState ENTRY******"));
			break;
		case STATEMACHINE_EVENT_ID_EXIT:
			SLIM_DP(("*****TTCPWrapStateMachine_WriteWaitState EXIT******"));
			break;
		case SLIM_TCPWRAP_EVENT_WRITE_NOTIFY:
			/* tcp write from write notify event */
			ret = self->fStream->fTable.fCanReadWriteProc(self->fStream, in_event, SLIM_STREAM_WRITE);
			if (ret == SLIM_STREAM_WRITE) {
				ret = self->fStream->fTable.fWriteProc(self->fStream, in_event);
				if (ret >= 0 || ret == SLIM_E_GENERIC) {
					slim_int write_r;

					if (ret >= 0) {
						write_r = SLIM_PLUGIN_WRITE_COMPLETE;
					} else {
						write_r = SLIM_PLUGIN_WRITE_FAILED;
					}
					TPluginStream_EventNotify(self->fStream, SLIM_PLUGIN_EVENT_WRITE, write_r, slim_nil);
					return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_RunningState);
				} 
				switch (ret) {
					case SLIM_E_WOULDBLOCK:
						return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_WritePollingState);
					case SLIM_E_IOSLEEP:
						break;
					default:
						SLIM_ASSERT(slim_false);
						break;
				}
				return 0;
			} else {
				return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_WritePollingState);
			}
		case SLIM_TCPWRAP_EVENT_ABORT:
			return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_RunningState);
		default:
			break;
	}
	return (TState)TTCPWrapStateMachine_CommunicationState;
}

/**
 *	@retva 0		The state handled the event
 *	@retva TTCPWrapStateMachine_CommunicationState		State of parents
 */
static  TState
TTCPWrapStateMachine_WritePollingState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event)
{
	slim_int ret;

	SLIM_ASSERT(self && in_event);
	
	switch (in_event->fEvent.fId) {
		case STATEMACHINE_EVENT_ID_INIT:
			break;
		case STATEMACHINE_EVENT_ID_ENTRY:
			SLIM_DP(("*****TTCPWrapStateMachine_WritePollingState ENTRY******"));
			ret = TPluginStream_Progress_start(self->fStream, SLIM_TCPWRAP_INTERVAL);
			if	(ret != SLIM_TPM_E_OK) {
				return TStateMachine_ThrowException(&self->fBase);
			} else {
				return 0;
			}
		case STATEMACHINE_EVENT_ID_EXIT:
			SLIM_DP(("*****TTCPWrapStateMachine_WritePollingState EXIT******"));
			TPluginStream_Progress_stop(self->fStream);
			return 0;
		case STATEMACHINE_EVENT_ID_EXCEPTION:
			SLIM_DP(("*****TTCPWrapStateMachine_WritePollingState EXCEPTION******"));
			TPluginStream_EventNotify(self->fStream, SLIM_PLUGIN_EVENT_WRITE, SLIM_PLUGIN_WRITE_FAILED, slim_nil);
			return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_RunningState);
		case SLIM_TCPWRAP_EVENT_PROGRESS:
			/* tcp write from progress event */
			ret = self->fStream->fTable.fCanReadWriteProc(self->fStream, in_event, SLIM_STREAM_WRITE);
			if (ret == SLIM_STREAM_WRITE) {
				ret = self->fStream->fTable.fWriteProc(self->fStream, in_event);
				if (ret >= 0 || ret == SLIM_E_GENERIC) {
					slim_int write_r;

					if (ret >= 0) {
						write_r = SLIM_PLUGIN_WRITE_COMPLETE;
					} else {
						write_r = SLIM_PLUGIN_WRITE_FAILED;
					}
					TPluginStream_EventNotify(self->fStream, SLIM_PLUGIN_EVENT_WRITE, write_r, slim_nil);
					return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_RunningState);
				} 
				switch (ret) {
					case SLIM_E_WOULDBLOCK:
						break;
					case SLIM_E_IOSLEEP:
						return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_WriteWaitState);
					default:
						SLIM_ASSERT(slim_false);
						break;
				}
			}
			return 0;
		case SLIM_TCPWRAP_EVENT_ABORT:
			return TStateMachine_Transition(&self->fBase, (TState)TTCPWrapStateMachine_RunningState);
		default:
			break;
	}
	return (TState)TTCPWrapStateMachine_CommunicationState;
}

/**
 *	@retval 0		The state handled the event
 *	@retva TTCPWrapStateMachine_TopState		State of parents
 */
static  TState
TTCPWrapStateMachine_FinalizeState(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event)
{
	SLIM_ASSERT(self && in_event);
	
	switch (in_event->fEvent.fId) {
		case STATEMACHINE_EVENT_ID_INIT:
			break;
		case STATEMACHINE_EVENT_ID_ENTRY:
			SLIM_DP(("*****TTCPWrapStateMachine_FinalizeState ENTRY******"));
			self->fStream->fTable.fCloseProc(self->fStream, in_event);
			return 0;
		case STATEMACHINE_EVENT_ID_EXIT:
			SLIM_DP(("*****TTCPWrapStateMachine_FinalizeState EXIT******"));
			break;
		case SLIM_TCPWRAP_EVENT_FINISH:
			TStateMachine_Done(&self->fBase);
			return 0;
		default:
			break;
	}
	return (TState)TTCPWrapStateMachine_TopState;
}

/* API */

/**
 *	Constructor
 *	@param [in]	in_stream	TPluginStream instance pointer
 *	@retval	TTCPWrapStateMachine instance pointer		success
 *  @retval slim_nil	failed
*/
TTCPWrapStateMachine*
TCPWrapStateMachine_New(TPluginStream *in_stream)
{
	
	TTCPWrapStateMachine *self;
	TStateMachine *statemachine;

	SLIM_ASSERT(in_stream);
	
	self = slim_memory_zeroalloc(sizeof(TTCPWrapStateMachine));
	if (self == slim_nil) {
		return slim_nil;
	}
	statemachine = TStateMachine_Initialize(&self->fBase, (TState)TTCPWrapStateMachine_RootState, SLIM_TCPWRAPSTM_MAX_HIERARCHY);
	if(statemachine != slim_nil)
	{
		self->fStream = in_stream;
		return self;
	} else {
		slim_memory_free(self);
		return slim_nil;
	}
}

/**
 *	Destructor
 *	@param [in] self	TTCPWrapStateMachine instance pointer.
 */
void
TTCPWrapStateMachine_Delete(TTCPWrapStateMachine *self)
{
	TStateMachine_Finalize(&self->fBase);
	slim_memory_free(self);
}

/**
 *	Start state machine.
 *	@param [in]	self	TTCPWrapStateMachine instance pointer.
 *	@retval	false	started.
 *	@retval	true	faild to start.
 */
slim_bool
TTCPWrapStateMachine_Run(TTCPWrapStateMachine *self)
{
	return TStateMachine_Run(&self->fBase);
}

/**
 *	Dispatch event
 *	@param [in]		self		TTCPWrapStateMachine instance pointer.
 *	@param [in]		in_event	TTCPWrapEvent instance pointer
 *	@retval	false	still running.
 *	@retval	true	stopped. SM has reached the final state.
 */
slim_bool
TTCPWrapStateMachine_Dispatch(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event)
{
	return TStateMachine_Dispatch(&self->fBase, &(in_event->fEvent));
}

/**
 *  Check whether state machine is running or not.
 *	@param [in]		self	TStateMachine* or its subclass instance pointer.
 *	@retval	false	not running.
 *	@retval	true	running.
 */
slim_bool
TTCPWrapStateMachine_IsRunning(TTCPWrapStateMachine *self)
{
	return TStateMachine_IsRunning(&self->fBase);
}
#endif
