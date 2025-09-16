/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Finite State Machine Module

	CODING STANDARD NOTES:

    For developer to do:
    1. Change pointer members to start with "p"
    2. Add descriptions, purpose, and return value to function headers

  ===========================================================================
  VSS file:    $Workfile: fsm.h $    $Revision: 7 $
  VSS last change:    $Author: Snovogro $    $Date: 17/12/03 16:02 $    $Modtime: 17/12/03 14:20 $

\*****************************************************************************/

#ifndef FSM_H
#define FSM_H

/*****************************************************************************\
  Definitions
\*****************************************************************************/

#define FSM_ILLEGAL_STATE	(XUSHORT)0xFFFF
#define FSM_ALL_STATES		(XUSHORT)0xFFFE

/* Use this macro for make array of FSM_ENTRY. */
#define E(w,x,y,z) {w,x,y,z,#w,#x}

/*
	This structure is used to define transitions. fsm_init uses it to build the
	the transition table.
*/
typedef void (*FSM_ACTION) (void*);
typedef struct _fsm_entry {
	XUSHORT state;				/* state to which this transition belongs or FSM_ALL_STATES */
	XUSHORT input;				/* input on which the transition works */
	XUSHORT new_state;			/* new state */
    FSM_ACTION action;   /* action on this transition */
	char	*state_str;			/* to support trace */
	char	*input_str;			/* to support trace */
} FSM_ENTRY;


/*
	This structure is used to define timeouts. FSM uses it to detect when the state machine
	gets "stuck" in a state for longer than it should.
*/

typedef struct _fsm_timeout {
	XUSHORT state;				/* state at which we wish to start a timeout timer */
	XLONG	milli;				/* the number of milli for the timeout */
	XUSHORT input;				/* the input to generate if the timeout expires */
} FSM_TIMEOUT;

typedef void (*FSM_TRANS_CB)
(
	void		*data,
	FSM_ENTRY	*entry
);

typedef void (*FSM_TIMEOUT_CB)
(
    void    *data,
    XUSHORT input
);

typedef struct _fsm_init {
	FSM_ENTRY		*entries;
	XUSHORT			num_entries;
	void			*data;			/* any user data */
	FSM_TRANS_CB	callback;
	XCHAR			name[20];		/* used by tracing */
	FSM_TIMEOUT		*timeouts;
    FSM_TIMEOUT_CB  timeout_callback;
	XUSHORT			num_timeouts;
} FSM_INIT;

/*****************************************************************************\
  Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
XHANDLE FSM_Init(_in_ FSM_INIT *pInit);
/*!<
  \Description: Builds the matrix
  \Parameters:
      \- pInit :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
void FSM_Term(_in_ XHANDLE fsm);
/*!<
  \Description: Destroys the fsm structure
  \Parameters:
      \- fsm :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
XSTATUS FSM_Input(_in_ XHANDLE fsm, _in_ XUSHORT input);
/*!<
  \Description: Inject an INPUT into the FSM
  \Parameters:
      \- fsm :
      \- input :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
XSTATUS FSM_GetState(_in_ XHANDLE fsm, _out_ XUSHORT *pState);
/*!<
  \Description: Retrieve the current state of the FSM
  \Parameters:
      \- fsm :
      \- pState :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
void FSM_SetState(_in_ XHANDLE fsm,
                  _in_ XUSHORT state);
/*!<
  \Description:
  \Parameters:
      \- fsm :
      \- state :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
void FSM_SetName(_in_ XHANDLE fsm_h,
                  _in_ XCHAR *name);
/*!<
  \Description:  Sets the name used for tracing in the FSM
  \Parameters:
      \- fsm :
      \- state :
  \Returns:
\*===========================================================================*/
#endif      /* _FSM_H_ */

