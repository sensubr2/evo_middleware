#ifndef _rtos_ticks_h_
#define _rtos_ticks_h_
/****************************************************************
*
* FILENAME 	
*           rtos_ticks.h
*
* PURPOSE 
*           Definitions of task timeslice period and related 
*           constants and macros
*
* AUTHOR 
*			NEC
*
* DATE 	 
* $Date: 9/01/02 12:45p $
*
* $Revision: 1 $
*
*****************************************************************
*
* Copyright 1999 NEC Electronics (UK) Ltd. 
*
* This file is the property of NEC Electronics (UK) Ltd. The 
* unauthorised use, copy and transfer of all or any part of this 
* file is forbidden.
*
****************************************************************/

/* NOTE:                                                               */
/*                                                                     */
/* Thr RTOS used is a pre-emptive multi-tasking RTOS, all of which,    */
/* under normal running conditions, will switch task every TWO ticks.  */
/*                                                                     */
/* i.e. If the tick is 5ms there will be a timeslice every 10ms and if */
/* the tick is 10ms there will be a timeslice every 20ms.              */


#define MMAC_RTOS_MSEC_PER_TICK			(10)

#define MMAC_RTOS_MSEC_TO_TICKS(msec)	((msec / MMAC_RTOS_MSEC_PER_TICK) + 1)

/****************************************************************/
/*                          END OF UNIT                         */
/****************************************************************/

#endif
