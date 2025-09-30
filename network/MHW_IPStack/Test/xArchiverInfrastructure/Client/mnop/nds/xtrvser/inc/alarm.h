/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: Provide portable alarm functions for use by various STB components

  ===========================================================================
  VSS file:    $Workfile: alarm.h $    $Revision: 11 $
  VSS last change:    $Author: Dtoubian $    $Date: 3/30/04 12:33p $    $Modtime: 3/28/04 12:04p $
  
\*****************************************************************************/

#ifndef _ALARM_H_
#define _ALARM_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

struct _ALARM_ABS;
struct _ALARM_REL;

#ifndef min
#	define min(a,b)	((a)>(b)?(b):(a))
#endif

#ifndef max
#	define max(a,b)		((a)<(b)?(b):(a))
#endif

typedef XSTATUS (*ALARM_REL_PROC)(struct _ALARM_REL *pTimer);
typedef XSTATUS (*ALARM_ABS_PROC)(struct _ALARM_ABS *pTimer);

typedef struct _ALARM_ABS
{
   XTIME	   time;
   ALARM_ABS_PROC  timer_proc;
   void           *userdata;
} ALARM_ABS;

typedef struct _ALARM_REL
{
   XLONG            milli;
   XBOOL            repeat;
   ALARM_REL_PROC   timer_proc;
   void            *userdata;
} ALARM_REL;

/* for the ALARM XMSG structure */
#define ALARM_MSG_TAG info.l[0]

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
XSTATUS ALARM_Init(void);
/*!<
  \Description: 
  \Parameters: 
      \- void : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS ALARM_Term(void);
/*!<
  \Description: 
  \Parameters: 
      \- void : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS ALARM_SetABS(ALARM_ABS *pTimer);
/*!<
  \Description: 
  \Parameters: 
      \- pTimer : MUST point to a static location !!!
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS ALARM_ClearABS(ALARM_ABS *pTimer);
/*!<
  \Description: 
  \Parameters: 
      \- pTimer : MUST point to a static location !!!
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS ALARM_SetREL(ALARM_REL *pTimer);
/*!<
  \Description: 
  \Parameters: 
      \- pTimer : MUST point to a static location !!!
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS ALARM_ClearREL(ALARM_REL *pTimer);
/*!<
  \Description: 
  \Parameters: 
      \- pTimer : MUST point to a static location !!!
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS ALARM_ReceiveMessage(XMSG *msg);
/*!<
  \Description: 
  \Parameters: 
      \- msg : Message sent to Alarm Module.
  \Returns: 
\*===========================================================================*/

#endif /* _ALARM_H_ */
