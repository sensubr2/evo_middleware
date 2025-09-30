/* ---------------------------------------------------------------------------
             Copyright (c) 1998, OpenTV, Inc.
 -----------------------------------------------------------------------------

                 Mountain View.  July 06, 1998

 -----------------------------------------------------------------------------


 FILENAME:      control.h REVISION:1.2
 LAST MODIFIED: 07/06/98 at 16:11:57

 ----------------------------------------------------------------------------*/

/* 
   (c) 1996 THOMSON multimedia S.A. All Rights Reserved.
   This Software Code is provided "AS IS" without a warranty of any kind. 
   All express or implied representations and warranties, including any 
   implied warranty of merchantability, fitness for a particular purpose, 
   non-infringement are hereby excluded. All liabilities are disclaimed,
   including express or implied liabilities, direct or indirect, and 
   consequential damages. 

Source file name : control.h

$Revision: 1.3 $ $Date: 1997/11/27 16:25:14 $ $Author: waiteg $
*/

/*
OpenTV 1.1 Revision details
---------------------------
waiteg
1997/07/18 16:51:43
1.1
*/

#ifndef __CONTROL_H__
#define __CONTROL_H__

/* #define CONTROL_STATE_DEBUG */

#define CONTROL_STATE_NUMBER    3

#define CONTROL_INIT_DEBUG              1
#define CONTROL_MSG_DEBUG               2
#define CONTROL_NOTIFY_DEBUG    4
#define CONTROL_INTP_DEBUG              8
#define CONTROL_MEM_DEBUG               16
#define CONTROL_ACTION_DEBUG    32
#define CONTROL_PROG_DEBUG              64
#define CONTROL_SVC_DEBUG               128

#ifdef  CONTROL_STATE_DEBUG

#define severity_info 1

#include "stdio.h"

#define CONTROL_PRINT( _l, _s )         \
	STMT( if ( control_debug & (_l) ) report(severity_info, "#CONTROL[%s] " _s "\n", ctl_state[control_state]); )

#define CONTROL_PRINT_1( _l, _s, _d )   \
	STMT( if ( control_debug & (_l) ) report(severity_info, "#CONTROL[%s] " _s "=0x%x\n", ctl_state[control_state], (_d)); )

#define CONTROL_PRINT_1L( _l, _s, _d )  \
	STMT( if ( control_debug & (_l) ) report(severity_info, "#CONTROL[%s] " _s "=0x%lx\n", ctl_state[control_state], (_d)); )

#define CONTROL_CHECK_STATE( _v )       STMT( debug_assert(_v == control_state); )

#define CONTROL_SET_DEBUG( _l ) STMT( control_debug = _l; )

#else   /* ! CONTROL_STATE_DEBUG */

#define CONTROL_PRINT( _l, _s )
#define CONTROL_PRINT_1( _l, _s, _d )

#define CONTROL_CHECK_STATE( _v )

#define CONTROL_SET_DEBUG( _l )

#endif  /* CONTROL_STATE_DEBUG */




typedef void (*decoder_hard_init_3_fct)(void);


#endif /* __CONTROL_H__ */
