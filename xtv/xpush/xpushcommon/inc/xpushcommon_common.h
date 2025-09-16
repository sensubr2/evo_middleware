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


#ifndef _XPUSHCOMMON_COMMON_H_
#define _XPUSHCOMMON_COMMON_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xpush_common.h"
#include "xsignupdb.h"
#include "xpushevnfy.h"
#include "xpushcrdfsm.h"
#ifdef XPUSH_CONFIG_XPUSHOGLUE
#include "clienttrace.h" /*Added by NA@nds.com for EPG crash support 3/8/2006 12:20:30 PM*/
#endif /*XPUSH_CONFIG_XPUSHOGLUE*/
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*----------------------------------------------------------------------------*/

/* project include files */
#ifndef TYPE_TO_STRING_ON
/* TODO: The following definition shall be removed once these utility function move
* from PSC, where they are today, to XUTILS (as in SKY projects) */
#define TYPE2STR_Xlocator   PSCTYPE_XlocatorToString
#define TYPE2STR_Xtime      PSCTYPE_XtimeToString
#define TYPE2STR_XtimeDate  PSCTYPE_XtimeToDateString
#endif /*TYPE_TO_STRING_ON*/
/*----------------------------------------------------------------------------*/

/*Added by NA@nds.com for EPG crash support 3/8/2006 9:53:20 AM*/
#define XPUSH_NUMBER_OF_TRACED_CLIENTS 1
/*end of EPG crash support*/


#ifdef XPUSH_CONFIG_DIRECTTV_FAMILY
/* Before CR175 we wanted to leave one empty slot in the to-do list for user's booking,
 * by calling XSIGNUP_TrimTodoList API if the list is full but contains background bookings,
 * then the user is always able to book */
#define XPUSH_MAX_BACKGROUND_TODO_PROGRAMS (XPUSH_MAX_TODO_PROGRAMS)
/* we leave 1 empty space in todo list for user booking until the EPG calls
 * XSIGNUP_TrimTodoList API*/
#elif defined XPUSH_CONFIG_MOR_FAMILY
#define XPUSH_MAX_BACKGROUND_TODO_PROGRAMS (XPUSH_MAX_TODO_PROGRAMS - 1)

#define XPUSH_DEFAULT_UTC_OFFSET  0xabab   
/* default UTC offset value ( decimal equivalent 43947) used to support Roll  
   fwd without RF (time not available)The offset value can range between 
   -12 to +12 hence a non-existent value(0xabab) is used as default

   ULive00887302,ULive 880277 [IN]:  a)STB fail to list max movie content 
   after boot-up without RF tell client xpush is ready */
#endif

/*----------------------------------------------------------------------------*/
#define XPUSH_PARTIAL_CRID_LENGTH (32 + 1) /* Size of crid to print for debug */
/*----------------------------------------------------------------------------*/
/*----------------------------------------------------------------------------*/
#define SIGNUP_XLOCATOR_SIZE    (260)   /*CQ1726398: Remove the sizeof(xlocator) usage as it corrupts the DB*/
/*----------------------------------------------------------------------------*/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*===========================================================================*/
PKGFUNC XSTATUS XPUSH_PROJECT_Init (void);
/*!<
  \Description: init project
  \Parameters: 
      \- void : 
  \Returns: 
\*===========================================================================*/

/*-----------------------------
debug
--------------------------*/
XCHAR * XVOD_GetDebugStr (XULONG val);
/*----------------------------
debug functions
--------------------------*/
#ifdef	TAKE_NEXT_EVENT
XSTATUS XVOD_StoreCridDemo (XLOCATOR *locator);
XSTATUS XVOD_RetrieveCridDemo (XLOCATOR *locator,XTIME *time);
#endif



#endif /* _XPUSHCOMMON_COMMON_H_ */
