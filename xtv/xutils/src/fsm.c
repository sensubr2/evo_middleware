/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Finite State Machine Module

  NOTE: In theory this module supports states where the first state is non zero,
	and inputs where the first input is not zero, but this is probably not
	correctly implemented.

  ===========================================================================
  VSS file:    $Workfile: fsm.c $    $Revision: 27 $
  VSS last change:    $Author: Rnimrod $    $Date: 8/15/04 10:44a $    $Modtime: 8/15/04 10:42a $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* project include files */
#include "xutils_common.h"
#include "xtv1_037.h"
#include "type2str.h"
#include "tdate.h"
#include "alarm.h"
#include "xmalloc.h"
#include "xtv1_037.h"
#include "type2str.h"

#include "fsm.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("FSM", XUTL)

/* State transition. Contains the new state and the action to be taken. */
typedef struct fsm_trans {
    XUSHORT new_state;           /* new state */
    void    (*action)(void*);       /* action on this transition */
} FSM_TRANS;

/* Timeout. Contains the timeout milli and the input to be generated upon timeout. */
typedef struct fsm_timer {
    XLONG   milli;
    XUSHORT input;
} FSM_TIMER;

/* FSM internal control structure. */
typedef struct _fsm
{
    FSM_INIT    init;
    XUSHORT     state_offset;        /* current state of the FSM */
    XUSHORT     input_offset;        /* input value that will be processed */
    XUSHORT     input_available;     /* > 0 if input available */
    XUSHORT     min_state, max_state, num_states;
    XUSHORT     min_input, max_input, num_inputs;
    ALARM_REL   timeout;
    XUSHORT     timeout_input;
    FSM_TRANS   *table;
    FSM_TIMER   *timeouts;
} *FSM_T;


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* version string_for WHAT.COM */
//static const char *VersionString = XTVSER_VERSION_STRING("XUTILS", "22.0.1");


/*****************************************************************************\
  \Variables
\*****************************************************************************/

static XCHAR *mem_err = (XCHAR *)"unable to allocate memory for FSM";
static XCHAR *par_err = (XCHAR *)"parameter error";


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
#define UNUSED_ARG(a) {if (&a) {};}

static void _fsm_error(_in_ XCHAR *msg);      /* reports a fatal error and exits */

XSTATUS FSM_Run(_in_ XHANDLE fsm_h);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*---------------------------------------------------------------------------*/
#if XDEBUG_CONFIG_COMPILE_LEVEL+1 > XDEBUG_LEVEL_NONE+1
static char *TraceState(_in_ FSM_T   fsm,
                        _in_ XUSHORT state)
/*!<
  \Description:
  \Parameters:
      \- fsm :
      \- state :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(TraceState)

	char			*ret = XNULL;
	static	char	buf[32];
    int				i;
	XBOOL			state_is_defined = XFALSE;

	for( i = 0; i < fsm->init.num_entries; i++ )
	{
        if( fsm->init.entries[i].state == state )
		{
            ret = fsm->init.entries[i].state_str;
			break;
		}

		/* Note that the state is defined if it's found as a new state. */
		if (fsm->init.entries[i].new_state == state) {
			state_is_defined = XTRUE;
		}
    }

	if( XNULL == ret )
	{
		if( FSM_ILLEGAL_STATE == state )
		{
			ret = "FSM_ILLEGAL_STATE";
		}
		else
		{
			if (state_is_defined == XTRUE) {
				sprintf( buf, "%d [0x%04X]", state, state );
			}
			else {
            	sprintf( buf, "<undefined> %d [0x%04X]", state, state );
			}
			ret = buf;
		}
	}

    return ret;
}


/*---------------------------------------------------------------------------*/
static char *TraceInput(_in_ FSM_T   fsm,
                        _in_ XUSHORT input)
/*!<
  \Description:
  \Parameters:
      \- fsm :
      \- input :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(TraceInput)

	char			*ret = XNULL;
	static	char	buf[32];
    int i;

    for (i = 0; i < fsm->init.num_entries; i++) {
        if (fsm->init.entries[i].input == input)
            ret = fsm->init.entries[i].input_str;
    }

	if( XNULL == ret )
	{
		sprintf( buf, "<unused> %d [0x%04X]", input, input );
		ret = buf;
	}

	return ret;
}
#endif/*DEBUG*/

/*---------------------------------------------------------------------------*/
static XSTATUS FSMTimeout(_in_ ALARM_REL *timer)
/*!<
  \Description:
  \Parameters:
      \- timer :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(FSMTimeout)

	XSTATUS status = X_OK;
    FSM_T	fsm;

    fsm = (FSM_T)(timer->userdata);
    (fsm->init.timeout_callback)(fsm->init.data, fsm->timeout_input);

    return (status);
}


/*===========================================================================*/
void FSM_SetState(_in_ XHANDLE fsm_h,
                  _in_ XUSHORT state )
{
	XDEBUG_DEFINE_FUNC(FSM_SetState)

	FSM_T fsm = (FSM_T)fsm_h;

    fsm->state_offset = state;

    fsm->timeout.milli = fsm->timeouts[state].milli;
    fsm->timeout.userdata = fsm;
    fsm->timeout.timer_proc = FSMTimeout;
    fsm->timeout_input = fsm->timeouts[state].input;

    if (fsm->timeout.milli == 0)
        ALARM_ClearREL(&(fsm->timeout));
    else
        ALARM_SetREL(&(fsm->timeout));
}


/*===========================================================================*/
void FSM_SetName(_in_ XHANDLE fsm_h,
                  _in_ XCHAR *name)
{
	XDEBUG_DEFINE_FUNC(FSM_SetName)

	FSM_T fsm = (FSM_T)fsm_h;

	strncpy ((char *)fsm -> init.name, (char *)name, 20);

	return;
}


/*===========================================================================*/
XHANDLE FSM_Init(_in_ FSM_INIT *pInit)
{
	XDEBUG_DEFINE_FUNC(FSM_Init)

	XUSHORT     i;
    XUSHORT     count;
    XUSHORT     offset;
    XUSHORT     state;
    XUSHORT     first_state;
    XUSHORT     last_state;
    FSM_T       new_fsm = 0;
    FSM_ENTRY   *pEntry;
    FSM_TRANS   *pTrans;
 
    /* Check for parameter errors */
    if (pInit->entries == 0)
        _fsm_error(par_err);

    /* Allocate the structure */
    new_fsm = (FSM_T)xcalloc(1, sizeof(struct _fsm));

    if (new_fsm == 0)
        _fsm_error(mem_err);

    /* Make a local copy of the init info */
    memcpy(&(new_fsm->init), pInit, sizeof(FSM_INIT));

    /* Scan for the range of states and inputs */
    new_fsm->min_state = (XUSHORT) -1;
    new_fsm->min_input = (XUSHORT) -1;

    for (i = 0; i < pInit->num_entries; i++) {

        if ((pInit->entries[i].state != FSM_ILLEGAL_STATE) &&
            (pInit->entries[i].state != FSM_ALL_STATES )   ) {

            if (pInit->entries[i].state < new_fsm->min_state)
                new_fsm->min_state = pInit->entries[i].state;
            if (pInit->entries[i].state > new_fsm->max_state)
                new_fsm->max_state = pInit->entries[i].state;
            if (pInit->entries[i].new_state < new_fsm->min_state)
                new_fsm->min_state = pInit->entries[i].new_state;
            if (pInit->entries[i].new_state > new_fsm->max_state)
                new_fsm->max_state = pInit->entries[i].new_state;
        }

        if (pInit->entries[i].input < new_fsm->min_input)
            new_fsm->min_input = pInit->entries[i].input;
        if (pInit->entries[i].input > new_fsm->max_input)
            new_fsm->max_input = pInit->entries[i].input;
    }

    new_fsm->num_states = new_fsm->max_state - new_fsm->min_state + 1;
    new_fsm->num_inputs = new_fsm->max_input - new_fsm->min_input + 1;
    count = new_fsm->num_states * new_fsm->num_inputs;

    /* Allocate a table, setting all elements to 0 */
    new_fsm->table = (FSM_TRANS *) xcalloc(count, sizeof(FSM_TRANS));

    for (i = 0; i < count; i++) {
        (new_fsm->table + i)->new_state = FSM_ILLEGAL_STATE;
    }

    if (new_fsm->table == 0) {
        xfree((__malloc_ptr_t)new_fsm);
        new_fsm = 0;
        _fsm_error(mem_err);
    }

    /* Fill the table */
    for (i = 0; i < pInit->num_entries; i++) {

        pEntry = pInit->entries + i;

        if (pEntry->state == FSM_ALL_STATES) {
            first_state = new_fsm->min_state;
            last_state = new_fsm->max_state;
        }
        else {
            first_state = pEntry->state;
            last_state = pEntry->state;
        }

        for (state = first_state; state <= last_state; state++) {
            offset = new_fsm->num_inputs * state + (pEntry->input - new_fsm->min_input);
            pTrans = new_fsm->table + offset;

            pTrans->new_state = pEntry->new_state - new_fsm->min_state;
            pTrans->action = pEntry->action;
        }
    }

    /* Allocate a timeouts array, setting all elements to 0 */
    new_fsm->timeouts = (struct fsm_timer *) xcalloc(new_fsm->num_states, sizeof(struct fsm_timer));

    /* Fill the timeouts array */
    for (i = 0; i < pInit->num_timeouts; i++) {
        state = pInit->timeouts[i].state - new_fsm->min_state;
        new_fsm->timeouts[state].input = pInit->timeouts[i].input;
        new_fsm->timeouts[state].milli = pInit->timeouts[i].milli;
    }

    /* By default, start with the minimum state */
    new_fsm->state_offset = new_fsm->min_state;

    return (XHANDLE)new_fsm;
}


/*===========================================================================*/
XSTATUS FSM_GetState(_in_ XHANDLE fsm_h,
                     _out_ XUSHORT *pState)
{
	XDEBUG_DEFINE_FUNC(FSM_GetState)

	XSTATUS	status = X_OK;
    FSM_T	fsm	= (FSM_T)fsm_h;

    if (fsm_h == 0)
        _fsm_error(par_err);

    *pState = fsm->state_offset;

    return (status);
}


/*===========================================================================*/
XSTATUS FSM_Input(_in_ XHANDLE fsm_h,
                  _in_ XUSHORT input)
{
	XDEBUG_DEFINE_FUNC(FSM_Input)


    FSM_T fsm = (FSM_T)fsm_h;

    if (fsm_h == 0)
        _fsm_error(par_err);

    if (input > fsm->max_input || input < fsm->min_input)
        _fsm_error(par_err);

    if (fsm->input_available == 0) {
        fsm->input_available = 1;
        fsm->input_offset = input - fsm->min_input;
    }
    else
        return X_ERROR; /* previous input hasn't been processed yet */

    FSM_Run(fsm_h);    /* run immediate for each input */

    return X_OK; /* OK */
}


/*===========================================================================*/
XSTATUS FSM_Run(_in_ XHANDLE fsm_h)
{
	XDEBUG_DEFINE_FUNC(FSM_Run)

/*	char        *logStr = LOG_MODULE "FSM_Run";*/
    FSM_TRANS   *pTrans;
    XUSHORT     offset;
    FSM_T       fsm = (FSM_T)fsm_h;
    FSM_ENTRY   cb_entry;

#ifdef PSC_DEBUG_ON
	XTIME		current_time = XTIME_NULL;
    XUCHAR		time_str [40];
	XSTATUS		time_stat;
#endif/*PSC_DEBUG_ON*/

    /* check for parameter errors. */
    if (fsm == 0)
        _fsm_error(par_err);

    /* check for input */
    if (fsm->input_available == 0)
        return X_ERROR;

    // make sure transitions exist for this input
    if ( (fsm->input_offset + fsm->min_input) > fsm->max_input)
        return X_ERROR;

    /* get pointer to transition */
    offset = fsm->state_offset * fsm->num_inputs
             + fsm->input_offset;
    pTrans = fsm->table + offset;

	XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG , "--------- [%s] ---------",fsm->init.name);
	XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG , "state:     %s",TraceState(fsm, fsm->state_offset));
	XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG , "input:     %s",TraceInput(fsm, (XUSHORT)(fsm->input_offset + fsm->min_input)));
	XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG , "new state: %s",TraceState(fsm, pTrans->new_state));


#ifdef PSC_DEBUG_ON
    time_stat = TDATE_GetCurrent (&current_time);
    if (time_stat == X_OK) {
		time_stat = TYPE2STR_Xtime (current_time, time_str);
    }
    else {
        strcpy ((char*)time_str, "time unavaialble");
    }
    XDEBUG_HIGH_REPORT_1(XDEBUG_LABU_MSG_FLAG , "---%s---\n",time_str);
#endif
    // Setup the callback if any
    if (fsm->init.callback) {
        cb_entry.state	= fsm->state_offset;
        cb_entry.input = fsm->input_offset + fsm->min_input;
        cb_entry.new_state = pTrans->new_state;
    }

    // If there is a real new state, set it
    if (pTrans->new_state != FSM_ILLEGAL_STATE) {

        FSM_SetState((XHANDLE)fsm, pTrans->new_state);

    	/* Reset input before action, in order to allow synchronous transitions */
		fsm->input_available = 0;

        /* Carry out action */
        if (pTrans->action)
            (*pTrans->action)(fsm->init.data);

        /* Call the callback if any */
        if (fsm->init.callback)
            fsm->init.callback (fsm->init.data, &cb_entry);
    }

    /* Reset input again in case it wasn't reset before */
	fsm->input_available = 0;

    return X_OK; /* OK */
}

/*===========================================================================*/
void FSM_Term(_in_ XHANDLE fsm_h)
{
	XDEBUG_DEFINE_FUNC(FSM_Term)

	FSM_T fsm = (FSM_T)fsm_h;

    /* Check for parameter errors. */
    if (fsm == 0)
        _fsm_error(par_err);

#ifdef XTVSER_FEATURE_SAFE_REMOVAL
    ALARM_ClearREL(&(fsm->timeout)); 

#endif
    xfree((__malloc_ptr_t)fsm->table);

#ifdef XTVSER_FEATURE_SAFE_REMOVAL
    xfree((__malloc_ptr_t)fsm->timeouts);
#endif
    xfree((__malloc_ptr_t)fsm);
}

/*---------------------------------------------------------------------------*/
static void _fsm_error(_in_ XCHAR *msg)
/*!<
  \Description: Print error message on STDERR
  \Parameters:
      \- msg : String to print
  \Returns: nothing
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(_fsm_error)

	XDEBUG_ERROR_1(0u, "FSM error: %s!\n", msg);

	UNUSED_ARG(*msg)
    /* then exit the program */
    XDEBUG_ASSERT_ZERO ((char*)msg);
}

