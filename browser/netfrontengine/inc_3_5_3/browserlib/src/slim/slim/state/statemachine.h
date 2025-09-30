/*
	statemachine.h
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef STATEMACHINE_H
#define STATEMACHINE_H

#include <slim/libcore.h>

/*******************************************************************************
 *	Class type
 */
typedef struct TStateMachine_ TStateMachine;

/*******************************************************************************
 *	Event
 */

/*!	Event ID */
enum {
	/* internal events */
	STATEMACHINE_EVENT_ID_EMPTY = 0,	/*!< Asking parent state. States return its parent. */
	STATEMACHINE_EVENT_ID_ENTRY,		/*!< Entering to the state  */
	STATEMACHINE_EVENT_ID_EXIT,			/*!< Exiting from the state. */
	STATEMACHINE_EVENT_ID_INIT,			/*!< Asking default child state. States return the default child if it has children. */
	STATEMACHINE_EVENT_ID_EXCEPTION,	/*!< exception was happend in ENTRY */
	STATEMACHINE_EVENT_ID_DONE,			/*!< Shared state has done. */
	/* external events */
	STATEMACHINE_EVENT_ID_USER			/*!< Add each state machine specific event here. */
};

/*! Event structure */
typedef union TStateMachineEvent_ TStateMachineEvent;
union TStateMachineEvent_ {
	slim_int fId;
	struct TStateMachineEventEmpty_ {
		slim_int fId;			/*!< STATEMACHINE_EVENT_ID_EMPTY */
	} fEmpty;
	struct TStateMachineEventEntry_ {
		slim_int fId;			/*!< STATEMACHINE_EVENT_ID_ENTRY */
	} fEntry;
	struct TStateMachineEventExit_ {
		slim_int fId;			/*!< STATEMACHINE_EVENT_ID_EXIT */
	} fExit;
	struct TStateMachineEventInit_ {
		slim_int fId;			/*!< STATEMACHINE_EVENT_ID_INIT */
	} fInit;
	struct TStateMachineEventException_ {
		slim_int fId;			/*!< STATEMACHINE_EVENT_ID_EXCEPTION */
	} fException;
	struct TStateMachineEventDone_ {
		slim_int fId;			/*!< STATEMACHINE_EVENT_ID_DONE */
	} fDone;
};


/*******************************************************************************
 *	State
 */

/*!	this is only used in order to define TState. */
typedef void (*TStateMachineFakeState)(
	TStateMachine*,
	const TStateMachineEvent*
);

/*!	state
 *	One state is embodied in one C function.
 *	@retval ==0		event is handled by this state.
 *	@retval !=0		event is not handled by this state.  The value indicates parent state of this state.
 */
typedef TStateMachineFakeState (*TState)(
	TStateMachine* self,
	const TStateMachineEvent* in_event
);


/*******************************************************************************
 *	StateMachine
 */

/*!	This is the state machine class.  State Machines inherit this class.
 *	All state machines that inherit from this class must include a "TStateMachine super;"
 *	as the first field of their subclass type
 */
struct TStateMachine_ {
	void* fDummy;								/*!< reserved. not use in this class. */
	TState fCurrentState;			/*!< Current state */
	TState fSourceState;			/*!< The state which handled event */
	TState fRoot;					/*!< root of this statemachine.  root is not normal state.  Called only with INIT. */
	const TStateMachineEvent* fCurrentEvent;	/*!< Current event */
	slim_bool fTransitioning;							/*!< true = now we are transitting exactly. (for ASSERT) */
	slim_bool fException;								/*!< true = exception was happend */
	slim_int fStackDepth;						/*!< number of array elements self->stack */
	TState* fStack;				/*!< state stack for going down.  depth = stackDepth */
};


/*******************************************************************************
 *	Instance methods (Public)
 */

/*! @brief Constructor
 *	@param [out]	self	Instance pointer.
 *	@param [in]		in_root	top state locator. root is not normal state.  Called only with INIT.
 *	@param [in]		in_max_hierarchy	max depth of state hierarcky.
 *	@retval self	success
 *	@retval NULL	fail (lack of memory)
 */
TStateMachine* TStateMachine_Initialize(TStateMachine* self, TState in_root, slim_int in_max_hierarchy);

/*! @brief Destructor
 *	@param [in,out] self	Instance pointer.
 */
void TStateMachine_Finalize(TStateMachine* self);

/*! @brief Start state machine.
 *	@param [in,out]	self	TStateMachine* or its subclass instance pointer.
 *	@retval	false	started.
 *	@retval	true	faild to start.
 */
slim_bool TStateMachine_Run(TStateMachine* self);

/*! @brief Dispatch event
 *
 *	@param [in,out]	self	TStateMachine* or its subclass instance pointer.
 *	@param [in]		in_event	TStateMachineEvent*
 *	@retval	false	still running.
 *	@retval	true	stopped.  SM has reached the final state.
 */
slim_bool TStateMachine_Dispatch(TStateMachine* self, const TStateMachineEvent* in_event);

/*! @brief check whether state machine is running or not.
 *	@param [in]		self	TStateMachine* or its subclass instance pointer.
 *	@retval	false	not running.
 *	@retval	true	running.
 */
slim_bool TStateMachine_IsRunning(TStateMachine* self);


/*******************************************************************************
 *	Instance methods (Protected)
 */

/*! @brief Transition into a state
 *	Cannot use in ENTRY / EXIT / INIT.
 *	@param [in,out]	self	TStateMachine* or its subclass instance pointer.
 *	@param [in] 	target	target state. TState or its subclass's state.
 *	@return	always 0		This means the state handled the event.
 */
#define TStateMachine_Transition(self, target)	TStateMachine_TransitionX((TStateMachine*)(self), (TState)(target))
TState TStateMachine_TransitionX(TStateMachine* self, TState in_target);

/*! @brief Throw EXCEPTION event to itself.
 *	Can use only in ENTY / INIT.
 *	EXCEPTION event will be dispatched immedeately after this transition.
 *	The state which throw exception MUST handle EXCEPTION event.
 *	@param [in,out]	self	TStateMachine* or its subclass instance pointer.
 *	@return	always 0		This means the state handled the event.
 */
#define TStateMachine_ThrowException(self)		TStateMachine_ThrowExceptionX((TStateMachine*)(self))
TState TStateMachine_ThrowExceptionX(TStateMachine* self);

/*!	@brief Throw DONE event to its parent (also ancestor if parent does not handle) state.
 *	@param [in,out]	self	TStateMachine* or its subclass instance pointer.
 *	@return	always 0		This means the state handled the event.
 */
#define TStateMachine_Done(self)					TStateMachine_DoneX((TStateMachine*)(self))
TState TStateMachine_DoneX(TStateMachine* self);

/*! @brief Current event
 *	@param [in] self TStateMachine* or its subclass instance pointer to get current state
 *	@return	current event. const TStateMachineEvent*
 */
#define TStateMachine_CurrentEvent(self)		TStateMachine_CurrentEventX((TStateMachine*)(self))
const TStateMachineEvent* TStateMachine_CurrentEventX(TStateMachine* self);

/*! @brief Current state
 *	@param [in] self TStateMachine* or its subclass instance pointer to get current state
 *	@return	current state. TState.
 */
#define TStateMachine_CurrentState(self)		TStateMachine_CurrentStateX((TStateMachine*)(self))
TState TStateMachine_CurrentStateX(TStateMachine* self);

/*! @brief Is current state in the specified state?
 *	@param [in] self TStateMachine* or its subclass instance pointer to get current state
 *	@param [in] state
 *	@retval	true	current state is in "state" or its sub-state.
 *	@retval	false	current state is not in "state" or its sub-state.
 */
#define TStateMachine_IsIn(self, state)			TStateMachine_IsInX((TStateMachine*)(self), (TState)(state))
slim_bool TStateMachine_IsInX(TStateMachine* self, TState in_state);


/*!	@brief reference of state local variable
 *	@param[in]	type for state local variable
 *	@param[in]	slv
 *	@return		pointer to state local variable for "type"
 */
#define TStateMachine_SLV(type, slv)		((type*)(sizeof(type) <= sizeof(slv) ? (slv) : TStateMachine_SlvOverflow()))

/*!	@brief This is a kind of magic.
 *	This function does not exist.
 *	Please see prv_TStateMachine_slv_overflow() in statemachine.c for detail.
 */
void* TStateMachine_SlvOverflow(void);

#endif /* STATEMACHINE_H */
