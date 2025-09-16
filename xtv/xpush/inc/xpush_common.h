/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: define the XPUSH API FOR APPLICATIONS

  ===========================================================================
  VSS file:    $Workfile: XPUSH_COMMON.h $    $Revision: 88 $
  VSS last change:    $Author: Mfriedma $    $Date: 11/03/04 4:08p $    $Modtime: 11/03/04 4:08p $

\*****************************************************************************/


#ifndef _XPUSH_COMMON_H_
#define _XPUSH_COMMON_H_




/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "xdebug_ng.h"
#include "xtvser_common.h"
#include "xdb.h"

#include "xt_t048.h"
#include "xtv1_037.h"
#include "xtv1_037_old.h"
#include "xdebug_api.h"
#include "xporting.h"
#include "tdate.h"
#include "alarm.h"

#include "xpush_types.h"

#ifdef XPUSH_CONFIG_SKY_FAMILY
#include "epg_bridge.h"
#endif /*XPUSH_CONFIG_SKY_FAMILY*/

#ifdef TYPE_TO_STRING_ON
#include "type2str.h"
#endif /*TYPE_TO_STRING_ON*/


#ifdef XPUSH_CONFIG_MILESTONE_DEBUG
#include "mil_xtv_xpush_milestones.h"
#endif /*XPUSH_CONFIG_MILESTONE_DEBUG*/

#include "cridres.h"
#include "xsignup.h"
#include "xpush_version.h"
#include "xsignup_p.h"
#include "xpushutil.h"
#include "xpushseq.h"
#include "suppress.h"
#include "suppress_p.h"
#include "xpushdef.h"
#include "xpushbooker.h"
#include "xpushfilter.h"
#include "xpushsort.h"

#if defined (XTVSER_FEATURE_XADS)
#include "xpush_bdl_dam.h"
#endif
/*the properties of manrec need to be defined even if manrec isn't defined
 so the constant of manrec size should always be defined*/

#ifdef XPUSH_CONFIG_MANREC
#include "manrec.h"
#else
#define MANREC_REOCCUR_SIZE 4
#endif /*XPUSH_CONFIG_MANREC*/

#ifdef XPUSH_CONFIG_NO_PUSH_TASK
#include "bgtask.h"
#endif

#ifdef XPUSH_CONFIG_XPUSHOGLUE
#include "clienttrace.h" /*Added by NA@nds.com for EPG crash support 3/8/2006 12:20:30 PM*/
#endif /*XPUSH_CONFIG_XPUSHOGLUE*/




/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*==============================
porting layers
==============================*/
#ifdef XTVSER_CONFIG_MW_OPENTV
#include "opentvx.h"
#define OPENTV	1
#define NATIVE	1
#endif




/*how much time is defined as partial from start
must delete !!!! should this be changed incase of bsjyb?*/
#ifdef XPUSH_CONFIG_SKY_FAMILY
#define PSC_START_TIME_MISSED (MILI_PER_MIN)
#else
#define PSC_START_TIME_MISSED (MILI_PER_MIN)
#endif


#define xstrcpy strcpy
#define xstrcmp strcmp
#define xstrcat strcat
#define xmemcpy	memcpy
#define xstrlen strlen

#define XPUSH_MAX_TODO_PROGRAMS 100 /*should be 100*/
#define XPUSH_MAX_PUSH_PROGRAMS 50
#ifndef XPUSH_MAX_BDL_PROGRAMS
#ifdef XTVSER_DAI_BDL_DELIVERY
#define XPUSH_MAX_BDL_PROGRAMS 100
#endif
#endif
#define CRID_BUF_OLD_SIZE 9

#define XSIGNUP_OLD_PRIV_RAM_SIZE	5			/*size of private data on RAM*/

/*#define XPUSH_ASSERT(a)			DBUTIL_assert((int)(a), (XCHAR *) #a, 1);*/
#define XPUSH_ASSERT			XDEBUG_ASSERT

#define TIME_STR_SIZE  26	/*was:36 size of time debug strings -if time is good we can set for less*/


#define TRACEMSG(x)		XDEBUG_HIGH_REPORT_0(0u, x)

/* Series delete messages */
#define DELETE_MSG_PROGRAM_ID		info.l[0]
#define DELETE_MSG_STATUS			info.l[1]

#define MSG_XSIGNUP_ID		info.l[0]
#define MSG_XSIGNUP_ROW		info.s[2]

#ifdef  XPUSH_CONFIG_SUPPORT_XPUSH_PRIORITY /*was before:XPUSH_CONFIG_PVOD*/
#define XPUSH_MIN_PRIORITY E_XPRIORITY_PVOD
#define XPUSH_MAX_PRIORITY E_XPRIORITY_PVOD
#else
/* xpush priority range was 0x70000000 - 0xbfffffff. It was changed as the catalog
* restricts its client from changing events that are not within the clients priority
* range. In case any other application, other than xpush can book an event to the
* network quota, upon disk conflict xpush may need to delete it, as it handles
* disk conflict. This holds until RCM is introduced to DiretTV*/
#define XPUSH_MIN_PRIORITY 0x00000000
#define XPUSH_MAX_PRIORITY 0xffffffff
#endif

#define XSIGNUP_MAX_APP_NAME 16

/* [SY@NDS, 30/06/05] Added for SkyLA */
#define EXPIRY_DATE_SIZE 8	 /* expiry date length in hexa */
#define CRID_BUF_HE_SIZE XPUSH_CRID_BUF_SIZE

/*the following define is needed if expired crids are defined,
and needed in sky like projects since it existed on pvod
and we didn't want to take a risk with propety length change during rollforward*/
#if  defined (XPUSH_CONFIG_SKY_FAMILY) || defined (XPUSH_CONFIG_ARCHIVE_EXPIRED_CRIDS)
#define CRID_BUF_DB_SIZE (CRID_BUF_HE_SIZE + EXPIRY_DATE_SIZE)
#else
#define CRID_BUF_DB_SIZE CRID_BUF_HE_SIZE
#endif /*defined (XPUSH_CONFIG_SKY_FAMILY) || defined (XPUSH_CONFIG_ARCHIVE_EXPIRED_CRIDS)*/
/* -- End of change --*/

/*16 - adding field store media URL per signup. E_XSIGNUP_PROP_MEDIA_URL*/
#define XSIGNUP_DB_VERSION 16

/*changed from 5 to 6 to support xpush priority*/
/*changed from 6 to 7 to support series rollforward visibility change in mor*/
/*changed from 7 to 8 for new prop added E_XSIGNUP_PACK_PROP_UTC_OFFSET_LAST_BOOK*/
/*changed from 8 to 9 to support selected days manrec, for which E_XSIGNUP_INTERNAL_PROP_MANREC_RES1 is put to use as E_XSIGNUP_INTERNAL_PROP_MANREC_REOCCUR_SELECT_DAYS */
/*changed from 9 to 10 to support BDL signup properties */
/*changed from 10 to 11 to support XTAG signup properties*/
/*changed from 11 to 12 to support parental lock signup properties*/
/*changed from 12 to 13 to handle the change in the size of property E_XSIGNUP_INTERNAL_PROP_MANREC_LOCATOR from 260 to 516 and back to 260*/
/*changed from 13 to 14 to support transcode signup properties*/
/*changed form 14 to 15 to add field episode start time E_XSIGNUP_PROP_EPISODE_START_TIME*/

#define XSIGNUP_MSG_ID				info.l[0]
#define XSIGNUP_MSG_ROW				info.l[1]
#define XSIGNUP_MSG_INFO_HANDLER		info.l[0]

#define XSIGNUP_NOTIFY_CLASS XPUSHSEQ_NOTIFY_CLASS
typedef XMSG	XNOTIFY;


/*This structure is used for creating a copy of psc db,
incase we want to search over psc, with out doing a long lock*/
typedef struct {
	XPROGHANDLE		prog_handle;	/*program handle*/
	XPROGRAM_ID		prog_id;		/*program id*/
}XPROG_REF;


/*setting delays in code , just to avoid watcdog task to shut the box.
watchdog doesn't allow any task to run for 3 seconds without interruptions
Aharon said we need about 50 msec , so I set 100 msec to be sure*/
#define WATCHDOG_Sleep_Duration (X_NDS_OS_Time_Tick_Per_Sec ()/10)
#define WATCHDOG_Sleep_Delay	X_NDS_OS_Time_Delay



#define MAX_DEBUG_STR 40
typedef struct _DEBUG_STR {
	XULONG val;
	XCHAR str [MAX_DEBUG_STR];
}DEBUG_STR;


#define TIME_DEFAULT {0,0}
#define DURATION_DEFAULT (0)
#define XLOCATOR_DEFAULT {{0,0},0}


typedef XDB_CLIENT *XSIGNUP_DB_CLIENT;

/*Added for Yes phase 3 6/5/2006 10:53:56 PM*/
typedef struct _XSIGNUP_DYNAMIC_FILTER_SETTINGS
{
	E_XSIGNUP_PROP prop_num; /*the signup property*/
	XUCHAR value [CRID_BUF_DB_SIZE];   /* The value of the property - will be converted according to the property*/
	E_XSIGNUP_DYNAMIC_FILTER_COMPARE_ACTION action; /*The compare action */
}XSIGNUP_DYNAMIC_FILTER_SETTINGS;
/*End of adding*/

typedef struct XSIGNUP_OBJ {
	XSIGNUP_DB_CLIENT client;								/*signup db client*/
	XSIGNUP_LIST_HANDLE	internal_signup_handle;				/*handle for this task*/
	XSIGNUP_LIST_HANDLE	psc_signup_handle;					/*handle for psc*/
	XSIGNUP_LIST_HANDLE	cridres_signup_handle;					/*handle for crid res task*/
	XSIGNUP_LIST_HANDLE	queue_signup_handle;					/*handle for crid res task*/
	ALARM_REL timer;											/*signup manager timer for expiration,manrec etc*/
	ALARM_ABS delay_timer;										/*signup manager timer for queue delay*/
	XSIGNUP_FUNC_TABLE table;

	XCATHANDLE pvr_cat_handle;									/*psc catalog handle*/
#ifdef DELETE_PDL_GROUP_WITH_SERIES_ID
	XCATHANDLE pvr_download_handle;								/*psc catalog download handle*/
#endif
	XCATHANDLE pvr_xpush_client_handle;							/*psc for xpush client programs-for counting and deleting*/
	XCATHANDLE pvr_manrec_handle;								/*psc for manual recording handle*/
	XCATHANDLE pvr_cat_all_handle;								/*psc non filtered*/
#ifdef XPUSH_CONFIG_LIMIT_FUTURE_BOOKINGS
	XCATHANDLE pvr_cat_todo_handle;								/*psc cat handle for 'todo list' (including disappeared) */
#endif /*#ifdef XPUSH_CONFIG_LIMIT_FUTURE_BOOKINGS*/
#ifdef XPUSH_CONFIG_SUPPORT_HISTORY
	XCATHANDLE pvr_client_no_cancelled_handle;					/*psc cat handle to exclude CANCELLED events*/
#endif /*#ifdef XPUSH_CONFIG_SUPPORT_HISTORY*/
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	XCATHANDLE transcode_cat_handle;							/*psc cat hndle for transcode items*/
#endif
	XULONG pvr_client_id;										/*psc client id*/
	/*XUSHORT seq_handler_id;*/										/*seq handler id */
	XBOOL xsignup_ready;										/*cridres is ready to work with*/
	XBOOL cridres_ready;										/*cridres is ready to work with*/
	XTIME last_deamon_date;										/*last time when expiry test was checked*/
	XSIGNUP_DYNAMIC_FILTER_SETTINGS dynamic_filter_settings;    /*the current dynamic filter settings*/
	/*XULONG book_counter;*/									/*event booking counter*/
	XSTATUS fatal_error;										/*object fatal error*/
#ifdef XPUSH_CONFIG_XPUSHOGLUE
	CLNTTRC xpush_client_trace;                                 /*Added by NA@nds.com for EPG crash support 3/7/2006 11:51:51 PM*/
#endif /*XPUSH_CONFIG_XPUSHOGLUE*/

#ifdef XTVSER_FEATURE_XADS
    /*Added by NA@nds.com for Dyanamic*/
    XPUSH_DAM_IsBookingNeededNfy is_booking_cb;	
    XPUSH_DAM_EndOfBookingNfy	end_of_booking_cb;
    XPUSH_DAM_StatusNfy			status_cb;
    XPUSH_DAM_SignupRemoved     removed_signup_cb;
#endif
} XSIGNUP_OBJ;


/*----------------------------------------------------------------------------*/
#define XPUSH_RESULT_FIRST_LOCATOR 0
/*----------------------------------------------------------------------------*/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
PKGFUNC XSIGNUP_OBJ* XSIGNUP_GetThis (void);
/*!<
\Description: get this object of xpush
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS SUPPRESS_DeleteExpired  (void);
/*!<
  \Description: delete expired crids from suppression
  \Parameters:
    \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/

#endif  /* _XSIGNUP_H_ */




