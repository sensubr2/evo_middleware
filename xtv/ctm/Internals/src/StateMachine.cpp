#define WIN32_LEAN_AND_MEAN		// Exclude rarely-used stuff from Windows headers
#define _CRT_SECURE_NO_DEPRECATE
#define _SCL_SECURE_NO_DEPRECATE


#define WIN32_LEAN_AND_MEAN		// Exclude rarely-used stuff from Windows headers

#include "statemachine.h"

using namespace NDS_NS;

#define DIM(array_) (sizeof(array_)/sizeof(*(array_)))

SMEvent const pkgStdEvt[] = {
	{ SM_EMPTY_SIG },
	{ SM_INIT_SIG },
	{ SM_ENTRY_SIG },
	{ SM_EXIT_SIG }
};

#define TRIGGER(state_, sig_) (SMState)((this->*(state_))(&pkgStdEvt[sig_]))

StateMachine::StateMachine(SMPseudoState initial)
: state_(&StateMachine::top), source_((SMState)initial) {
}

StateMachine::~StateMachine() {
}

SMSTATE StateMachine::top(SMEvent const *e) {
	return 0;
}

void StateMachine::init(SMEvent const *e) {
	SMState s = state_;
	(this->*(SMPseudoState)source_)(e);
	TRIGGER(state_, SM_EMPTY_SIG);
	s = state_;
	TRIGGER(s, SM_ENTRY_SIG);
	while (TRIGGER(s, SM_INIT_SIG) == 0) {
		TRIGGER(state_, SM_EMPTY_SIG);
		s = state_;
		TRIGGER(s, SM_ENTRY_SIG);
	}
}

int StateMachine::isIn(SMState state) {
	SMState s;
	for (s = state_; s != 0; s = TRIGGER(s, SM_EMPTY_SIG)) {
		if (s == state) return !0;
	}
	return 0;
}

void StateMachine::fromState2Source() {
	SMState s;
	for (s = state_; s != source_;) {
		SMState t = TRIGGER(s, SM_EXIT_SIG);
		if (t != 0) {         // exit action unhandled, t points to superstate
			s = t;
		}
		else {                       // exit action handled, elicit superstate
			s = TRIGGER(s, SM_EMPTY_SIG);
		}
	}
}

void StateMachine::tranStat(Tran *tran_var, SMState target) {
	fromState2Source();
	if (tran_var->actions_ == 0) {             // is the tran object initialized?
		tranSetup(tran_var, target);                // setup the transition object
	}
	else {          // transition object initialized, execute transition chain
		SMState *c = &tran_var->chain_[0];
		unsigned short a;
		for (a = tran_var->actions_ >> 1; a != 0; a >>= 2, ++c) {
			(this->*(*c))(&pkgStdEvt[a & 3]);
		}
		state_ = *c;
	}
}

void StateMachine::dispatch(SMEvent const *e) {
	source_ = state_;
	do {
		source_ = (SMState)((this->*source_)(e));
	} while (source_ != 0);
}

void StateMachine::tranSetup(Tran *tran_var, SMState target) {
	SMState entry[DIM(tran_var->chain_)], p, q, s, *c, *e, *lca;
	unsigned short a = 0;

#define RECORD(state_, sig_) \
	if (TRIGGER(state_, sig_) == 0) {\
	a = (unsigned short)((a >> 2) | ((sig_) << 14)); \
	*c++ = (state_); \
	} else ((void)0)

	c = &tran_var->chain_[0];
	*(e = &entry[0]) = 0;
	*(++e) = target;                                 // assume entry to target

	// (a) check source_ == target (transition to self)
	if (source_ == target) {
		RECORD(source_, SM_EXIT_SIG);                           // exit source
		goto inLCA;
	}
	// (b) check source_ == target->super
	p = TRIGGER(target, SM_EMPTY_SIG);
	if (source_ == p) {
		goto inLCA;
	}
	// (c) check source_->super == target->super (most common)
	q = TRIGGER(source_, SM_EMPTY_SIG);
	if (q == p) {
		RECORD(source_, SM_EXIT_SIG);                           // exit source
		goto inLCA;
	}
	// (d) check source_->super == target
	if (q == target) {
		RECORD(source_, SM_EXIT_SIG);                           // exit source
		--e;                                           // do not enter the LCA
		goto inLCA;
	}
	// (e) check rest of source_ == target->super->super... hierarchy
	*(++e) = p;
	for (s = TRIGGER(p, SM_EMPTY_SIG); s != 0;
		s = TRIGGER(s, SM_EMPTY_SIG)) {
			if (source_ == s) {
				goto inLCA;
			}
			*(++e) = s;
	}
	RECORD(source_, SM_EXIT_SIG);                               // exit source
	// (f) check rest of source_->super == target->super->super...
	for (lca = e; *lca != 0; --lca) {
		if (q == *lca) {
			e = lca - 1;                               // do not enter the LCA
			goto inLCA;
		}
	}
	// (g) check each source_->super->super..for each target...
	for (s = q; s != 0; s = TRIGGER(s, SM_EMPTY_SIG)) {
		for (lca = e; *lca != 0; --lca) {
			if (s == *lca) {
				e = lca - 1;                           // do not enter the LCA
				goto inLCA;
			}
		}
		RECORD(s, SM_EXIT_SIG);                                       // exit s
	}

inLCA:                         // now we are in the LCA of source_ and target
	/*while ((s = *e--) != 0) {       // retrace the entry path in reverse order
		RECORD(s, SM_ENTRY_SIG);                                     // enter s
	}*/
	//CQ 1283346: Image getting killed due to segmentation fault - NewCo 7356 as *e goes null
	while ((s = *e) != 0)
	{       
		 RECORD(s, SM_ENTRY_SIG);  			// enter s
	        e--;			// retrace the entry path in reverse order
	}

	state_ = target;                                  // update current state
	while (TRIGGER(target, SM_INIT_SIG) == 0) {
		// initial transition must go *one* level deep
		TRIGGER(state_, SM_EMPTY_SIG);
		a = (unsigned short)((a >> 2) | (SM_INIT_SIG << 14));
		*c++ = target;
		target = state_;
		RECORD(target, SM_ENTRY_SIG);                           // enter target
	}
#undef RECORD
	*c = target;
	tran_var->actions_ = 0;//(a >> (15 - (c - &tran->chain_[0])*2)) | 0x1;
}

void StateMachine::tran(SMState target) {
	SMState entry[7], p, q, s, *e, *lca;
	fromState2Source();

	*(e = &entry[0]) = 0;
	*(++e) = target;                                 // assume entry to target

	// (a) check source_ == target (transition to self)
	if (source_ == target) {
		TRIGGER(source_, SM_EXIT_SIG);                          // exit source
		goto inLCA;
	}
	// (b) check source_ == target->super
	p = TRIGGER(target, SM_EMPTY_SIG);
	if (source_ == p) {
		goto inLCA;
	}
	// (c) check source_->super == target->super (most common)
	q = TRIGGER(source_, SM_EMPTY_SIG);
	if (q == p) {
		TRIGGER(source_, SM_EXIT_SIG);                          // exit source
		goto inLCA;
	}
	// (d) check source_->super == target
	if (q == target) {
		TRIGGER(source_, SM_EXIT_SIG);                          // exit source
		--e;                                           // do not enter the LCA
		goto inLCA;
	}
	// (e) check rest of source_ == target->super->super... hierarchy
	*(++e) = p;
	for (s = TRIGGER(p, SM_EMPTY_SIG); s != 0;
		s = TRIGGER(s, SM_EMPTY_SIG)) {
			if (source_ == s) {
				goto inLCA;
			}
			*(++e) = s;
	}
	TRIGGER(source_, SM_EXIT_SIG);                              // exit source
	// (f) check rest of source_->super == target->super->super...
	for (lca = e; *lca != 0; --lca) {
		if (q == *lca) {
			e = lca - 1;                               // do not enter the LCA
			goto inLCA;
		}
	}
	// (g) check each source_->super->super..for each target...
	for (s = q; s != 0; s = TRIGGER(s, SM_EMPTY_SIG)) {
		for (lca = e; *lca != 0; --lca) {
			if (s == *lca) {
				e = lca - 1;                          // do not enter the LCA
				goto inLCA;
			}
		}
		TRIGGER(s, SM_EXIT_SIG);                                      // exit s
	}

inLCA:                         // now we are in the LCA of source_ and target
	while ((s = *e--) != 0) {      // retrace the entry path in reverse order
		TRIGGER(s, SM_ENTRY_SIG);                                    // enter s
	}
	state_ = target;                                  // update current state
	while (TRIGGER(target, SM_INIT_SIG) == 0) {
		// initial transition must go *one* level deep
		TRIGGER(state_, SM_EMPTY_SIG);
		target = state_;
		TRIGGER(target, SM_ENTRY_SIG);                          // enter target
	}
}


