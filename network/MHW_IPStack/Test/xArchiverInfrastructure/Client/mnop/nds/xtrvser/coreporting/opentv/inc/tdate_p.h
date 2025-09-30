/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: tdate_p.h $    $Revision: 8 $
  VSS last change:    $Author: Bbabai $    $Date: 1/27/04 3:24p $    $Modtime: 1/27/04 2:30p $
  
\*****************************************************************************/
#ifndef _TDATE_P_H_
#define _TDATE_P_H_

/*****************************************************************************\
  Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  Definitions
\*****************************************************************************/
typedef XUSHORT TD_MJD;
typedef XUSHORT TD_FLAGS;

#define TD_UNKNOWN_VALIDITY	(TD_FLAGS)1

/******************************************************************** 
/ Only middlewares that don't provide millisecond accuracy of clocks  
/ should provide a clock ticks function instead using the following:
********************************************************************/ 
typedef struct _ticks_info_t {
	XSTATUS		(*CORE_GET_TICKS)(XULONG *ticks);	/* function to get ticks*/
	XULONG		ticks_per_second;					/* number of ticks every second*/
	XULONG		ticks_wrap_around;					/* max ticks before restarts at 0*/
} TD_TICKS_INFO_T;


/******************************************************************** 
// The middleware need only provide one of the get_current time 
// functions (i.e. first 3 functions below). They are listed in
// order of preference.
********************************************************************/ 
typedef struct _t_date_port_t {
	XSTATUS		(*CORE_GET_CURRENT_DATE_ANSI)(XTIME *ansi);
	XSTATUS		(*CORE_GET_CURRENT_DATE_MODIFIED_JULIAN)(TD_MJD *mjd, XLONG secs);
	XSTATUS		(*CORE_GET_CURRENT_DATE_GREGORIAN)(TDATE_GREGORIAN *date);
	XSTATUS		(*CORE_GET_LOCAL_OFFSET)(XLONG *offset);
	XSTATUS		(*CORE_GET_DAYLIGHT_CHANGE) (XTIME * daylight_change_time, XLONG * local_offset, XLONG * next_offset);
	TD_TICKS_INFO_T		*ticks_info;
	TD_FLAGS			flags;
} TDATE_PORT_T;

/*****************************************************************************\
  Variables
\*****************************************************************************/
extern TDATE_PORT_T TDatePort;

/*****************************************************************************\
  Functions prototypes
\*****************************************************************************/


#endif /* _TDATE_P_H_ */
