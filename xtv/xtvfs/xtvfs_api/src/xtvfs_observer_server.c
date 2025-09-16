/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: XTVFS_Observer interface implementation
  ===========================================================================
  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifndef __KERNEL__
#include <assert.h>
#include <string.h>
#else
#include <linux/string.h>
#endif /*__KERNEL__*/

/* project include files */
#include "xtvtypes.h"
#include "xtvfs.h"
#include "xtvdisk.h"

#include "xtvfs_xdebug.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("xtvfs_observer_server.c",XFS)

#ifndef XTVFS_MAX_OBSERVERS_COUNT
#define XTVFS_MAX_OBSERVERS_COUNT 3
#endif

typedef struct    /* XTVFS_Observer information */
{										
	XTVFS_ObserverNotify	ObserverNotifyCallback;			/* Observer Notify Callback */
	int						ObserverMask;					/* Observer Mask */
	char					ObserverPpartLetter;			/* ObserverPpartLetter */
}XTVFS_Observer;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static XTVFS_Observer s_Observer[XTVFS_MAX_OBSERVERS_COUNT] ;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
void init_observer_data()
{
	memset(s_Observer,0,sizeof(s_Observer));
}
/*===========================================================================*/
XTVFSSTATUS XTVFS_ObserverRegister(char* PpartPath, int eventMask, XTVFS_ObserverNotify callback, int* observerHandle)
/*!<
  \Description: Register Observer of XTVFS to receive XTVFS events notifications. If you want to change the existing 
				Observer events mask, unregister it and register it with new events mask.
  \Parameters: 
	  \- PpartPath :		in,	ppart name: "A:", "B:",... .  
      \- eventMask :		in, ORed elements of XTVFS_EVENT enumeration for events, the observer wants to be notified of.
      \- callback :			in, Observer function to be called by XTVFS on any of registered events 	
      \- observerHandle :	out. The observer handle, to be used in XTVFS_ObserverUnRegister function.
  \Returns: XTVFS_SUCCEED if succeeded,XTVFS_E_ARGUMENT - for argument error,XTVFS_E_NO_MEM - if no free handles avalable
\*===========================================================================*/
{
	int i;
	XTVFSSTATUS status = XTVFS_E_ARGUMENT;
	XDEBUG_DEFINE_FUNC(XTVFS_ObserverRegister);
	XDEBUG_APIENTER_4(0u,"PpartPath=%s,eventMask=0x%x,callback=%p,observerHandle=%p",PpartPath,eventMask,callback,observerHandle) ;
	
	XERR_GO(NULL != callback) ;
	XERR_GO(NULL != PpartPath) ;
	XERR_GO(pc_byte2upper(*PpartPath) >= 'A' && pc_byte2upper(*PpartPath) <= 'Z' ) ;
	for(i = 0; i < XTVFS_MAX_OBSERVERS_COUNT; i++){
		/* Find free slot */
		if(!s_Observer[i].ObserverNotifyCallback){ 
			/* Free slot was found */
			s_Observer[i].ObserverNotifyCallback	= callback;	
			s_Observer[i].ObserverMask				= eventMask;			
			s_Observer[i].ObserverPpartLetter		= pc_byte2upper(*PpartPath);
			*observerHandle							= i;
			XDEBUG_LOW_REPORT_4(0u, "Observer %d registered, callback = 0x%p, PpartPath = %c, eventMask = 0x%x ",
				i, callback, *PpartPath, eventMask);
			break;
		}
	}
	XERR_CHECK_RAISE(i < XTVFS_MAX_OBSERVERS_COUNT, status, XTVFS_E_NO_MEM); 
	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_2(0u,"status=0x%x,*observerHandle=%d",status,*observerHandle);
	return status;
}



/*===========================================================================*/
XTVFSSTATUS XTVFS_ObserverUnRegister(int observerHandle)
/*!<
  \Description: Unregister Observer of XTVFS. It stops receiving XTVFS events notifications.
  \Parameters: 
      \- observerHandle : in, The handle of the observer, to be unregistered 
  \Returns: XTVFS_E_HANDLE - wrong handle
\*===========================================================================*/
{
	XTVFSSTATUS status = XTVFS_ERROR; 
	XDEBUG_DEFINE_FUNC(XTVFS_ObserverUnRegister); 
	XDEBUG_APIENTER_1(0u,"observerHandle=%d",observerHandle); 
	if ( observerHandle < 0 || observerHandle >= XTVFS_MAX_OBSERVERS_COUNT ) {
		assert((observerHandle >= 0) && (observerHandle < XTVFS_MAX_OBSERVERS_COUNT));
		XERR_RAISE(status,XTVFS_E_HANDLE); 
	}
	s_Observer[observerHandle].ObserverNotifyCallback	= 0;	
	s_Observer[observerHandle].ObserverMask = 0;
	s_Observer[observerHandle].ObserverPpartLetter = 0;
	status = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_1(0u,"status=0x%x",status);
	return status ; 
}

/*===========================================================================*/
void XTVFS_ObserverUnRegisterAll(void)
/*!<
  \Description: Unregister all Observers of XTVFS. They stops receiving XTVFS events notifications.
\*===========================================================================*/
{
	init_observer_data();
}

/*---------------------------------------------------------------------------*/
void XtvfsEventNotify(char* PpartPath, XTVFS_EVENT event)
/*!<
  \Description: Notify all registered observers about the event
  \Parameters: 
      \- PpartPath : in, the ppart name of the event
      \- event     : in, the event flag
  \Returns: None
\*---------------------------------------------------------------------------*/
{
	int i;
	char  ppart_letter[]="A:";
	char d = pc_byte2upper(*PpartPath);
	for(i = 0; i < XTVFS_MAX_OBSERVERS_COUNT; i++){
		if(!s_Observer[i].ObserverNotifyCallback) { /* free slot found */
			continue;
		}
		if(!(s_Observer[i].ObserverMask & event)) {
			continue;
		}
		if((s_Observer[i].ObserverPpartLetter == '*') || ( s_Observer[i].ObserverPpartLetter == d )){
			XDBG_Printf("\n XtvfsEventNotify: Notifying %d observer event %d, ppart %c", 
				i, event, d);
			/* To return always partition name in upper case */
			ppart_letter[0] = d;
			s_Observer[i].ObserverNotifyCallback(ppart_letter, event);
		}
	}
}

