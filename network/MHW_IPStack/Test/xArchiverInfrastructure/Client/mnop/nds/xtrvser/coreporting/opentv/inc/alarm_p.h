/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 
// Notes:
//     The middleware only needs to provide one timer. If the middleware
//     timers operate via messages, it is up to the port layer to translate
//     these to callbacks.	milli=0 cancels any outstanding timer

    CODE STANDARDS - for developer to do:
    1. Add "purpose" above
    2. Fill in function headers

  ===========================================================================
  VSS file:    $Workfile: alarm_p.h $    $Revision: 6 $
  VSS last change:    $Author: Dkharito $    $Date: 3/27/03 12:56p $    $Modtime: 2/10/03 4:33p $
  
\*****************************************************************************/
#ifndef _ALARM_P_H_
#define _ALARM_P_H_

/*****************************************************************************\
  Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  Definitions
\*****************************************************************************/
typedef void (*CORE_ALARM_CALLBACK)(void);

typedef struct _alarm_port_t {
    XSTATUS (*CORE_SET_ALARM_CALL)(XULONG milli, CORE_ALARM_CALLBACK cb);
} ALARM_PORT_T;


/*****************************************************************************\
  Variables
\*****************************************************************************/
extern ALARM_PORT_T AlarmPort;


/*****************************************************************************\
  Functions prototypes
\*****************************************************************************/

#endif  /* _ALARM_P_H_ */
