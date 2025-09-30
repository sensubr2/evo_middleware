/*
	statemachine.c
	Copyright(c) 2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/state/statemachine.h>

/*	Internal event substance
 */

static const struct TStateMachineEventEmpty_ cEmpty			=	{ STATEMACHINE_EVENT_ID_EMPTY };
static const TStateMachineEvent* const cEventEmpty			= (TStateMachineEvent*)&cEmpty;

static const struct TStateMachineEventEntry_ cEntry			=	{ STATEMACHINE_EVENT_ID_ENTRY };
static const TStateMachineEvent* const cEventEntry			= (TStateMachineEvent*)&cEntry;

static const struct TStateMachineEventExit_ cExit				=	{ STATEMACHINE_EVENT_ID_EXIT };
static const TStateMachineEvent* const cEventExit				= (TStateMachineEvent*)&cExit;

static const struct TStateMachineEventInit_ cInit				=	{ STATEMACHINE_EVENT_ID_INIT };
static const TStateMachineEvent* const cEventInit				= (TStateMachineEvent*)&cInit;

static const struct TStateMachineEventException_ cException	=	{ STATEMACHINE_EVENT_ID_EXCEPTION };
static const TStateMachineEvent* const cEventException		= (TStateMachineEvent*)&cException;

static const struct TStateMachineEventDone_ cDone				=	{ STATEMACHINE_EVENT_ID_DONE };
static const TStateMachineEvent* const cEventDone				= (TStateMachineEvent*)&cDone;


TStateMachine* 
TStateMachine_Initialize(TStateMachine* self, TState in_root, slim_int in_max_hierarchy)
{
	SLIM_ASSERT(self);

	self->fDummy = slim_nil;
	self->fCurrentState = 0;
	self->fSourceState = 0;
	self->fRoot = in_root;
	self->fCurrentEvent = 0;
	self->fTransitioning = slim_false;
	self->fException = slim_false;
	self->fStackDepth = in_max_hierarchy;
	self->fStack = slim_memory_alloc(sizeof(TState) * self->fStackDepth);
	if (self->fStack) {
		return self;
	}
	TStateMachine_Finalize(self);
	return slim_nil;
}

void
TStateMachine_Finalize(TStateMachine* self)
{
	SLIM_ASSERT(self);

	slim_memory_free(self->fStack);
}

slim_bool
TStateMachine_Run(TStateMachine* self)
{
	SLIM_ASSERT(self);
	SLIM_ASSERT(self->fCurrentState == 0);

	self->fTransitioning = slim_true;
	{
		self->fCurrentState = self->fRoot;
		self->fCurrentState = (TState)((*self->fCurrentState)(self, cEventInit));
		SLIM_ASSERT(self->fRoot == (TState)((*self->fCurrentState)(self, cEventEmpty)));

		if (self->fCurrentState) {
			TState parent = self->fRoot;
			self->fException = slim_false;
			for (;;) {
				TState child;
				(*self->fCurrentState)(self, cEventEntry);				/* enter the state */
				if (self->fException) {
					break;
				}
				child = (TState)((*self->fCurrentState)(self, cEventInit));			/* asking child */
				if (self->fException) {
					break;
				}
				if (child == parent || child == 0) {	/* no child? */
					break;
				}
				/* initial transition must go one level deep */
				SLIM_ASSERT(self->fCurrentState == (TState)((*child)(self, cEventEmpty)));
				parent = self->fCurrentState;
				self->fCurrentState = child;
			}
			self->fTransitioning = slim_false;
			if (self->fException) {
				self->fException = slim_false;
				self->fSourceState = self->fCurrentState;
				if ((*self->fCurrentState)(self, cEventException)) {
					SLIM_ASSERT(slim_false);
				}
			}
		}
		return self->fCurrentState == 0;
	}
}

slim_bool
TStateMachine_Dispatch(TStateMachine* self, const TStateMachineEvent* in_event)
{
	SLIM_ASSERT(self && in_event);
	SLIM_ASSERT(in_event->fId >= STATEMACHINE_EVENT_ID_USER);
	SLIM_ASSERT(self->fCurrentState != 0);
	SLIM_ASSERT(self->fCurrentEvent == 0);

	self->fCurrentEvent = in_event;
	self->fSourceState = self->fCurrentState;
	while (self->fSourceState) {
		SLIM_ASSERT(self->fSourceState != self->fRoot);
		self->fSourceState = (TState)((*self->fSourceState)(self, in_event));
	}
	self->fCurrentEvent = 0;
	return self->fCurrentState == 0;
}

slim_bool
TStateMachine_IsRunning(TStateMachine* self) 
{
	SLIM_ASSERT(self);
	return self->fCurrentState != 0;
}


TState
TStateMachine_TransitionX(TStateMachine* self, TState in_target)
{
	SLIM_ASSERT(self && in_target);
	SLIM_ASSERT(self->fTransitioning == slim_false);
	self->fTransitioning = slim_true;
	{
		TState *e = self->fStack;		/* top of state stack */

		*e = 0;							/* terminator */
		*(++e) = in_target;				/* assume entry to target */
		/* exit to the state which handled event (= self->fSourceState). */
		{
			TState s = self->fCurrentState;
			while (s != self->fSourceState) {
				SLIM_ASSERT(s);
				{
					TState t = (TState)((*s)(self, cEventExit));
					s = (t ? t : (TState)((*s)(self, cEventEmpty)));
				}
			}
		}
		/* (a) check source == target (transition to self) */
		if (self->fSourceState == in_target) {
			(*self->fSourceState)(self, cEventExit);
			goto inLCA;
		}
		/* (b) check source == target->super */
		if (self->fSourceState == (TState)((*in_target)(self, cEventEmpty))) {
			goto inLCA;
		}
		/* (c) check source->super == target->super (most common) */
		if ((*self->fSourceState)(self, cEventEmpty) == (*in_target)(self, cEventEmpty)) {
			(*self->fSourceState)(self, cEventExit);
			goto inLCA;
		}
		/* (d) check source->super == target */
		if ((TState)((*self->fSourceState)(self, cEventEmpty)) == in_target) {
			(*self->fSourceState)(self, cEventExit);
			--e;							/* do not enter the LCA */
			goto inLCA;
		}
		/* (e) check rest of source == target->super->super... hierarchy */
		{
			TState s = (TState)((*in_target)(self, cEventEmpty));
			while (s) {
				if (self->fSourceState == s) {
				   goto inLCA;
				}
				SLIM_ASSERT(e < self->fStack + self->fStackDepth - 1);
				*(++e) = s;
				s = (TState)((*s)(self, cEventEmpty));
			}
			(*self->fSourceState)(self, cEventExit);
		}
		/* (f) check rest of source->super == target->super->super... */
		{
			TState* lca = e;
			while (*lca) {
				if ((TState)((*self->fSourceState)(self, cEventEmpty)) == *lca) {
				   e = lca - 1;				/* do not enter the LCA */
				   goto inLCA;
				}
				--lca;
			}
		}
		/* (g) check each self->fSourceState->super->super..for each target...*/
		{
			TState s = (TState)((*self->fSourceState)(self, cEventEmpty));
			while (s) {
				TState* lca = e;
				while (*lca) {
				   if (s == *lca) {
				      e = lca - 1;			/* do not enter the LCA */
				      goto inLCA;
				   }
				   --lca;
				}
				(*s)(self, cEventExit);
				s = (TState)((*s)(self, cEventEmpty));
			}
		}
		SLIM_ASSERT(slim_false);

	inLCA: /* LCA: Least Common Ancestor */
		/* now we are in the LCA of self->fSourceState and target */
		self->fException = slim_false;
		/* retrace entry path in reverse order */
		while (*e--) {
			self->fCurrentState = e[1];
			(*self->fCurrentState)(self, cEventEntry);
			if (self->fException) {
				goto transited;
			}
		}
		self->fCurrentState = in_target;
		if (self->fCurrentState == self->fRoot) {
			/* final tran. EXIT event is artificial. */
			self->fCurrentState = 0;
		} else {
			TState parent = (TState)((*self->fCurrentState)(self, cEventEmpty));
			for (;;) {
				TState child = (TState)((*self->fCurrentState)(self, cEventInit));			/* asking child */
				if (self->fException) {
					break;
				}
				if (child == parent || child == 0) {	/* no child? */
					break;
				}
				/* initial transition must go one level deep */
				SLIM_ASSERT(self->fCurrentState == (TState)((*child)(self, cEventEmpty)));
				parent = self->fCurrentState;
				self->fCurrentState = child;
				(*self->fCurrentState)(self, cEventEntry);				/* enter the state */
				if (self->fException) {
					break;
				}
			}
		}
	transited:	/* Normally in target. In case of exception, in the excepted state,   */
		self->fTransitioning = slim_false;
		if (self->fException) {
			self->fException = slim_false;
			self->fSourceState = self->fCurrentState;
			if ((*self->fCurrentState)(self, cEventException)) {
				SLIM_ASSERT(slim_false);
			}
		}
		return (TState)0;
	}
}

TState
TStateMachine_ThrowExceptionX(TStateMachine* self)
{
	SLIM_ASSERT(self);
	self->fException = slim_true;
	return (TState)0;
}

TState 
TStateMachine_DoneX(TStateMachine* self)
{
	SLIM_ASSERT(self);
	SLIM_ASSERT(self->fTransitioning == slim_false);
	{
		TState s = self->fSourceState;
		do {
			s = (TState)((*s)(self, cEventDone));
			if (s == self->fRoot) {
				TStateMachine_TransitionX(self, self->fRoot);
				break;
			}
		} while (s);
	}
	return (TState)0;
}

const TStateMachineEvent*
TStateMachine_CurrentEventX(TStateMachine* self)
{
	SLIM_ASSERT(self);
	return self->fCurrentEvent;
}

TState
TStateMachine_CurrentStateX(TStateMachine* self)
{
	SLIM_ASSERT(self);
	return self->fCurrentState;
}

slim_bool
TStateMachine_IsInX(TStateMachine* self, TState in_state)
{
	SLIM_ASSERT(self && in_state);
	{
		TState s = self->fCurrentState;
		while (s) {
			if (s == in_state) {
				return slim_true;
			}
			s = (TState)((*s)(self, cEventEmpty));
		}
		return slim_false;
	}
}

#ifdef STATEMACHINE_FOOLISH_COMPILER
/*	CAUTION!!!!!  This is a kind of magic.
 *	Even if you cannot link caused by missing of this function, you MUST NOT turn this switch on.
 *
 *	In order to find SLV (state local variable) overflow at build time instead of runtime,
 *	make link error happens intentionally if SLV overflow is detected.
 *	If you find link error, you need to enlarge svl buffer of your shared state.
 *
 *	To use the compiler which does not optimize expression
 *		1 ? x : y()
 *	to
 *		x
 *	please define STATEMACHINE_FOOLISH_COMPILER in compile switch.
 *	In that case, SVL overflow will be detected at runtime.
 */
void* 
TStateMachine_SlvOverflow(void) 
{
	SLIM_ASSERT(slim_false);
	return slim_nil;
}
#endif
