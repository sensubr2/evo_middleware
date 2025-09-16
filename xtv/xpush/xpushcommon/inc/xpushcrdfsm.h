/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/


#ifndef _XPUSHCRDFSM_H_
#define _XPUSHCRDFSM_H_
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


typedef enum _E_XPUSHCRDFSM_STATE {
	E_XPUSHCRDFSM_STATE_NONE=0,
	E_XPUSHCRDFSM_STATE_TO_ADD,
	E_XPUSHCRDFSM_STATE_IN_CRIDRES,
    E_XPUSHCRDFSM_STATE_TO_UPDATE,	
	E_XPUSHCRDFSM_STATE_TO_DEL,
	E_XPUSHCRDFSM_STATE_OUT_CRIDRES,
	E_XPUSHCRDFSM_STATE_LAST
} E_XPUSHCRDFSM_STATE_;
typedef XUCHAR E_XPUSHCRDFSM_STATE;

typedef enum _E_XPUSHCRDFSM_EVENT {
	E_XPUSHCRDFSM_EVENT_ADD=1,
	E_XPUSHCRDFSM_EVENT_DEL,
    E_XPUSHCRDFSM_EVENT_UPDATE,	
	E_XPUSHCRDFSM_EVENT_CRIDRES,
	E_XPUSHCRDFSM_EVENT_LAST
} E_XPUSHCRDFSM_EVENT;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHCRDFSM_HandleEvent (_in_ XSIGNUP_LIST_HANDLE	signup_list_handle,
							_in_ XSIGNUP_HANDLE			signup_handle,
							_in_ E_XPUSHCRDFSM_EVENT		event,
							_in_ XSTRING str,
							_out_ XSTATUS *pCridresStat);

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHCRDFSM_GetStateName  (_in_ E_XPUSHCRDFSM_STATE state,_out_ XSTRING name);
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHCRDFSM_GetEventName  (_in_ E_XPUSHCRDFSM_EVENT event,_out_ XSTRING name);

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHCRDFSM_ResetDelayTimer (XBOOL is_on);
/*!<
  \Description: delay timer incase cridres queue is full
  \Parameters: 
      \- is_on : should set timer on or off
  \Returns: 
\*---------------------------------------------------------------------------*/


#endif /* _XPUSHCRDFSM_H_ */
