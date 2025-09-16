
/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV PSC
*  Task/Module Name    :
*  File Name           :  xvod
*  Author              :
*  Originated          :  8/21/01 17:50
*
*  Description         : xvod main include file
*					   :
*                      :
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 67 $$Author: Dkharito $$Date: 2/04/04 4:12p $
*
******************************************************************************/

/*******************************
include for all include files
**********************************/


#ifndef XVOD_P_H
#define XVOD_P_H

/*==============================
external include files
==============================*/
#include "xtvser_common.h"
#include "xdb.h"
#include "epg_bridge.h"
#include "tdate.h"
#include "alarm.h"
#include "xtv1_037.h"
#include "xvod.h"

#ifdef XDEBUG_MILESTONES
#define SERIES_CONFIG_MILESTONES
#endif /*XDEBUG_MILESTONES*/

#ifdef SERIES_CONFIG_MILESTONES
#include "mil_xtv_series_milestones.h"
#endif /*SERIES_CONFIG_MILESTONES*/




/*=====================================================================================
defines: (I dodn't explain here all debug defines and defines for stubs and testing
DIGIBOX_REMINDER-old digibox reminder mechanism (can be deleted)?
SERIES_CONFIG_CQ123416-if we want to solve this cq
SERIES_CONFIG_BOOK_FROM_PAST_EVENT-book series from past event
SERIES_CONFIG_CHECK_NEXT_EVENT-check if a specific event is the activation event of series (CR166)
SERIES_CONFIG_MILESTONES-milestones
SERIES_CONFIG_CHECK_IF_BOOKABLE-check if the next event of series (from headend) can be booked
TIMEOUT_8_MINUTES_PLUS_LED-timeout of bdom tests
XTVSER_CONFIG_MLC_XTVCRSL_SUPPORTED-use nds carousel instead of opentv
=====================================================================================*/


/*==============================
porting layers
==============================*/

#ifdef XTVSER_CONFIG_MW_OPENTV
#include "opentvx.h"


#define OPENTV	1
#define NATIVE	1
#endif


#define xstrcpy strcpy
#define xstrcmp strcmp
#define xstrcat strcat
#define xmemcpy	memcpy
#define xstrlen strlen

#define UNINITIALIZE_GUARD_TIME_EXT 0xffffffff

/*==============================
package  defines and typedefs
==============================*/
typedef struct _XLOCATION {
	XLOCATOR	locator;
	XTIME		time;
	XDURATION	duration;
} XLOCATION;

#define MAX_DEBUG_STR 40
typedef struct _DEBUG_STR {
	XULONG val;
	XCHAR str [MAX_DEBUG_STR];
}DEBUG_STR;

/*This structure is used for creating a copy of psc db,
incase we want to search over psc, with out doing a long lock*/
typedef struct {
	XPROGHANDLE	prog_handle;	/*program handle*/
	XPROGRAM_ID		prog_id;		/*program id*/
}XPROG_REF;

#define TIME_DEFAULT {0,0}				/*default time*/
#define DURATION_DEFAULT (0)			/*default duration*/
#define XLOCATOR_DEFAULT {{0,0},0}		/*defualt locator*/

#define XVOD_NOTIFY_CLASS 256
typedef XMSG	XNOTIFY;


/*==============================
internal include files
==============================*/

#include "bdomapi.h"
#include "series.h"
#include "crid.h"
#include "criddb.h"
#include "criddom.h"
#include "sercridres.h"
#include "seq.h"
#include "evbook.h"
#include "criddoc.h"
#include "serbook.h"
#include "chstat.h"
/*------------------------------------------
missing functions:
-------------------------------------------*/
/*utitlities*/

/*===========================================================================*/
void base64_encode(const char * src, int srclength, char * pTarget,int *pCounter);
/*!<
  \Description: encode to b64 string
  \Parameters:
      \- src : source string
      \- srclength : length of source string
      \- pTarget : b64 string
      \- pCounter : length of target
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
void b64_decode (const char * src, int srclength,  char * pTarget,int *pCounter);
/*!<
  \Description: decode the b64 string to a hexa string
  \Parameters:
      \- src : b64 string
      \- srclength : length of source string
      \- pTarget : hexa string
      \- pCounter : length of
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
void memcpy_to_short (_out_ unsigned short * pTarget,_in_ unsigned char * src);
/*!<
  \Description: convert a string to short
  \Parameters:
      \- pTarget : unsigned short number
      \- src : string
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
XLONG XLOCATOR_Cmp (_in_ XLOCATOR loc1,_in_ XLOCATOR loc2);
/*!<
  \Description: compare locators
  \Parameters:
      \- loc1 : locator 1
      \- loc2 : locator 2
  \Returns: 0 if equal , or the diffrence
\*===========================================================================*/


/*===========================================================================*/
XCHAR * XVOD_GetDebugStr (_in_ XULONG val);
/*!<
  \Description: return debug strings for all kind of defines
  \Parameters:
      \- val :
  \Returns:
\*===========================================================================*/


#endif

