/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

    CODE STANDARDS - for developer to do:
    1. Add purpose above
    2. Fill in function headers
    3. Change CSTATUS to XSTATUS
    4. Write comments for lines with "????"
    5. Create SEMS_Shut routine

  ===========================================================================
  VSS file:    $Workfile: SEMS.h $    $Revision: 9 $
  VSS last change:    $Author: Bbabai $    $Date: 2/01/04 4:38p $    $Modtime: 2/01/04 3:30p $
  
\*****************************************************************************/

#ifndef _SEMS_H_
#define _SEMS_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define _SEMS_MODULE  45

typedef XSTATUS CSTATUS;

typedef enum _E_SEMS_CHANGE {
    E_SEMS_APPEAR,
    E_SEMS_DISAPPEAR,
    E_SEMS_BEGIN,
    E_SEMS_END
} E_SEMS_CHANGE;

typedef struct _semsNotifyParams {
    XSI_EVENT_REF event_ref;
    XTIME time;
    XDURATION duration;
    E_SEMS_CHANGE change;
} semsNotifyParams;

typedef struct _semsEntry {
    XLOCATOR_EVENT eventRef;
    XTIME programTime;          /*event begin time*/
    XDURATION programDuration; /*event duration*/
} semsEntry;

typedef XSTATUS (semsNotifyFunc) (XMSG);


/* module error types */
#define CSTATUS_NOT_INITIALIZED     100
#define CSTATUS_ALREADY_INITIALIZED 101
#define CSTATUS_OUT_OF_MEMORY       102
#define CSTATUS_ALREADY_ALLOCATED   103
#define CSTATUS_CORE_ERROR          104
#define CSTATUS_EVENT_FAIL          XSTATUS_EVENT_FAIL
#define CSTATUS_NULL_POINTER        XSTATUS_NULL_POINTER

/* module error codes */
#define E_SEMS_NOT_INITIALIZED X_ERR_CREATE(_SEMS_MODULE,CSTATUS_NOT_INITIALIZED,"SEMS not initialized")
#define E_SEMS_ALREADY_INITIALIZED X_ERR_CREATE(_SEMS_MODULE,CSTATUS_ALREADY_INITIALIZED,"SEMS already initialized")
#define E_SEMS_OUT_OF_MEMORY X_ERR_CREATE(_SEMS_MODULE,CSTATUS_OUT_OF_MEMORY,"SEMS out of memory")
#define E_SEMS_ALREADY_ALLOCATED X_ERR_CREATE(_SEMS_MODULE,CSTATUS_ALREADY_ALLOCATED,"SEMS already allocated")
#define E_SEMS_EVENT_FAIL X_ERR_CREATE(_SEMS_MODULE,CSTATUS_EVENT_FAIL ,"event not in SEMS list")
#define E_SEMS_NULL_POINTER X_ERR_CREATE(_SEMS_MODULE,CSTATUS_NULL_POINTER,"null pointer")
#define E_SEMS_CORE_ERROR X_ERR_CREATE(_SEMS_MODULE,CSTATUS_CORE_ERROR,"SEMS core error")

/* System - COMMON */
#define SEMS_MSG_EVENT_ID       info.s [0] 

/* System - XSI */
#define SEMS_MSG_CHANNEL_KEY    info.s [1]
#define SEMS_MSG_TAG            info.l [1] 

/* System - SI */
#define SEMS_MSG_SERVICE_ID     info.s [1]
#define SEMS_MSG_TRANSPORT_ID   info.s [2]
#define SEMS_MSG_NETWORK_ID     info.s [3]


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
CSTATUS SEMS_Init(void);
/*!<
  \Description: 
  \Parameters: 
      \- void : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
CSTATUS SEMS_Term(void);
/*!<
  \Description: 
  \Parameters: 
      \- void : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
CSTATUS SEMS_SetChangeNotify ( _in_ semsNotifyFunc *pFunc);
/*!<
  \Description: set a function to be called when event time has changed
  \Parameters: 
      \- pFunc : pointer to SEMS change/update function
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
CSTATUS SEMS_AllocateList ( _in_ XULONG size );
/*!<
  \Description: allocate scheduled events update list
  \Parameters: 
      \- size : size of list
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
CSTATUS SEMS_ReallocateList( _in_ XULONG size);
/*!<
  \Description: reallocate scheduled events update list
  \Parameters: 
      \- size : size of list
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
CSTATUS SEMS_AddEvent( _in_ semsEntry *pNewEventEntry, _out_ int *index);
/*!<
  \Description: add event to SEMS
  \Parameters: 
      \- pNewEventEntry : entry of event to be entered.
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
CSTATUS SEMS_DeleteEvent( _in_ XLOCATOR_EVENT *pEventRef);
/*!<
  \Description: delete event from SEMS
  \Parameters: 
      \- pEventRef : event ref of deleted program
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
CSTATUS SEMS_DeleteAll(void);
/*!<
  \Description: Remove all events in the SEMS
  \Parameters: 
      \- void : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
CSTATUS SEMS_GetEventLocator(
            _in_   int            index,
            _out_  XLOCATOR_EVENT *pEventRef);
/*!<
  \Description: get event locator from SEMS
  \Parameters: 
      \- index      : handle of SEMS event
      \- pEventRef  : event ref of searched program
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
CSTATUS SEMS_IsEventPresent(
            _in_  XLOCATOR_EVENT *pEventRef,
            _out_ XBOOL          *pIsPresent);
/*!<
  \Description: Find out if event in SEMS
  \Parameters: 
      \- pEventRef : event ref of searched program
      \- pIsPresent: true if event is in SEMS
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
CSTATUS SEMS_GetEventHandle(
            _in_  XLOCATOR_EVENT *pEventRef,
            _out_ int            *index);
/*!<
  \Description: Get event handle from locator
  \Parameters:
      \- pEventRef : event ref of searched program
      \- index     : handle of event
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
CSTATUS SEMS_GetNumEvents(_out_ XULONG *pNumEvents );
/*!<
  \Description: Get number of entries in SEMS
  \Parameters: 
      \- pNumEvents : number of entries in SEMS
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
CSTATUS SEMS_IsMsgValid(
            _in_  XMSG  *msg,
            _out_ XBOOL *pIsValid);
/*!<
  \Description: check if message relates to a valid event
  \Parameters: 
      \- msg     : message to check
      \- pIsValid: if message is valid
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
CSTATUS SEMS_GetEventNewTime(
            _in_  XLOCATOR_EVENT *pEventRef,
            _out_ semsEntry      *pNewEntry);
/*!<
  \Description: Get the new time & duration of the event
  \Parameters: 
      \- pEventRef : Event to get the new time
      \- pNewEntry : New time & duration as received from stream
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
CSTATUS SEMS_RefreshExistEvent( _in_ semsEntry *pEventEntry);
/*!<
  \Description: 
  \Parameters: 
      \- pEventEntry : 
  \Returns: 
\*===========================================================================*/

#endif  /* #ifndef _SEMS_H_ */

