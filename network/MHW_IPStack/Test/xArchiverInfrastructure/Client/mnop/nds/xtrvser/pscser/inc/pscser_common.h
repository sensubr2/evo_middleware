/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: PSCSer common definitions for all PSC services components

  ===========================================================================
  VSS file:    $Workfile: PSCSer_common.h $    $Revision: 124 $
  VSS last change:    $Author: Dtoubian $    $Date: 3/30/04 12:33p $    $Modtime: 3/25/04 4:09p $

\*****************************************************************************/


#ifndef _PSCSER_COMMON_H_
#define _PSCSER_COMMON_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* project include files */
#include "xtvser_common.h"

#include "xgeneral.h"
#include "xt_t048.h"
#include "xmwinit.h"

#include "bridge.h"
#include "xporting.h"
#include "XTVFSAPI.h"
#include "DeviceMan.h"

#include "tdate.h"
#include "alarm.h"
#include "fsm.h"
#include "const.h"
#include "xstring.h"

#include "xtv1_037.h"

#include "PSC_MAIN.h"

/* NOTE: see below - some PSC files must be included after the PSC common definitions */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************/
/* common PSCSer XSTATUS codes */

#define _PSC_MODULE 19

#define E_PSC_TIME_NOT_AVAILABLE			X_ERR_CREATE(_PSC_MODULE,XSTATUS_TIME_NOT_AVAILABLE,"PSC time not arrived")
#define E_PSC_TUNING_INFO_NOT_AVAILABLE		X_ERR_CREATE(_PSC_MODULE,XSTATUS_TUNE_INFO_NOT_AVAILABLE,"PSC time not arrived")


/*****************************************************************************/
/* PSC version definitions */

typedef XUCHAR		XPSC_Version_ID; /* PSC version number */

/* PSC version string */
#define PSC_VERSION_STR "12.1.9 Phase HPF1"

/* PSC version numbers */
#define PSC_CP058_VERSION_NUMBER			0
#define PSC_CP065_MAN_REC_VERSION_NUMBER	1
#define PSC_RB_VERSION_NUMBER 				2
#define PSC_SL_NO_DST_VERSION_NUMBER		3
#define PSC_SL_VERSION_NUMBER				4
#define PSC_2SR_NO_DST_VERSION_NUMBER		5
#define PSC_NO_DST_VERSION_NUMBER			PSC_2SR_NO_DST_VERSION_NUMBER
#define PSC_2SR_VERSION_NUMBER				6
#define PSC_PHASE4_VERSION_NUMBER			7
#define PSC_HD_VERSION_NUMBER             	8
#define PSC_HPF1_VERSION_NUMBER				9


/* this version number - one of the above */
#define PSC_VERSION_NUMBER					PSC_HPF1_VERSION_NUMBER


/*****************************************************************************/

/* name of the PSC client in the XCLIENT module */
#define PSC_XCLIENT_NAME "PSC"

/* disk drive name */
#define PSC_DRIVE "A:\\"

/* if events have the same event locator, but time diff is bigger then this value, then they are considered not equal */
/*>>> move to xinfo.h */
#define EVENT_TIME_RANGE_IN_SEC 	((60*SEC_PER_DAY) - SEC_PER_MIN) /* 60 days - 1 min */



/*****************************************************************************/
/* messages ranges for all PSC services components */

#define PSC_MSG_CLASS       256 /* PSC services message class */

typedef enum PSC_MSG_ {
	E_PSCGLUE_NOTIFY_START=400,

    /* Asynchronous Alarm expiry */
    E_PSC_NOTIFY_INTERNAL_ALARM_ASYNC = 410,

	/* CA notifications type */
	E_PSC_NOTIFY_INTERNAL_CA = 450,

	/* for backwards compatibility with Metadata files keep the following two definitions */
	E_PSC_NOTIFY_INTERNAL_REACHED_INTERRUPTION = 487,
	E_PSC_NOTIFY_INTERNAL_REACHED_NEW_EVENT = 488,


	/* PSC messages range */
	E_PSC_NOTIFY_INTERNAL_RESERVED_PSC_RANGE_START = 500,
	E_PSC_NOTIFY_INTERNAL_RESERVED_PSC_RANGE_END = 599,

	/* PANEL messages range */
	E_PSC_NOTIFY_INTERNAL_RESERVED_PANEL_EXTERNAL_RANGE_START = 600,
	E_PSC_NOTIFY_INTERNAL_RESERVED_PANEL_EXTERNAL_RANGE_END = 649,
	E_PSC_NOTIFY_INTERNAL_RESERVED_PANEL_INTERNAL_RANGE_START = 650,
	E_PSC_NOTIFY_INTERNAL_RESERVED_PANEL_INTERNAL_RANGE_END = 699,

	E_PSCGLUE_NOTIFY_END=700

} PSC_MSG;


/*****************************************************************************/
/* PSCSer components internal messages */

typedef enum PSC_P_NOTIFY_ {

	/* start of  PSC messages range */
	E_PSC_P_NOTIFY_START=E_PSC_NOTIFY_INTERNAL_RESERVED_PSC_RANGE_START,

	/* catalog */
	E_PSC_NOTIFY_INTERNAL_CATALOG_TO_REMOVE = E_PSC_P_NOTIFY_START,
	E_PSC_NOTIFY_INTERNAL_CATALOG_ADD_MANUAL_REC_LINK,

	/* CA */
	E_PSC_NOTIFY_INTERNAL_XCA_PPV_UPDATE = E_PSC_P_NOTIFY_START + 10,
#ifdef PURCHASE_FROM_DISK
    E_PSC_NOTIFY_INTERNAL_XCA_PURCHASE_PACKET_ARRIVED,
#endif
	E_PSC_NOTIFY_INTERNAL_PPVMAN_CHECK_NEXT,
	E_PSC_NOTIFY_INTERNAL_PPVMAN_EVENT_CHANGE,
    E_PSC_NOTIFY_INTERNAL_EVENT_EXPIRED,

	/* scheduler */
	E_PSC_NOTIFY_INTERNAL_SCHEDULER = E_PSC_P_NOTIFY_START + 20,

	/* conflict */
	E_PSC_NOTIFY_INTERNAL_CONFLICT_CHECK=E_PSC_P_NOTIFY_START + 25,
    E_PSC_NOTIFY_INTERNAL_CONFLICT_CHECK_RESOLVED,

	/* xsems */
	E_PSC_NOTIFY_INTERNAL_XSEMS_CHANGE=E_PSC_P_NOTIFY_START + 30,
    E_PSC_NOTIFY_INTERNAL_XSEMS_ADD_EMA,
    E_PSC_NOTIFY_INTERNAL_XSEMS_REMOVE_EMA,

	/* disk monitor */
	E_PSC_NOTIFY_INTERNAL_DISK_MONITOR_TIMER=E_PSC_P_NOTIFY_START + 40,
	E_PSC_NOTIFY_INTERNAL_DISK_MONITOR_OUT_OF_SPACE,
	E_PSC_NOTIFY_INTERNAL_DISK_MONITOR_DISK_POWER_CHANGE,
	E_PSC_NOTIFY_INTERNAL_DISK_QUOTA_OUT_OF_SPACE,

	/* record */
	E_PSC_NOTIFY_INTERNAL_RECORD_MODULE_RANGE_START = E_PSC_P_NOTIFY_START + 50,
	E_PSC_NOTIFY_INTERNAL_RECORD_MODULE_RANGE_END = E_PSC_P_NOTIFY_START + 59,

	/* play */
	E_PSC_NOTIFY_INTERNAL_PLAY_MODULE_RANGE_START = E_PSC_P_NOTIFY_START + 60,
	E_PSC_NOTIFY_INTERNAL_PLAY_MODULE_RANGE_END = E_PSC_P_NOTIFY_START + 69,

	/* RB */
	E_PSC_NOTIFY_INTERNAL_RB_MODULE_RANGE_START = E_PSC_P_NOTIFY_START + 70,
	E_PSC_NOTIFY_INTERNAL_RB_REC_STOP,
	E_PSC_NOTIFY_INTERNAL_RB_PLAY_STOP,
	E_PSC_NOTIFY_INTERNAL_RB_PROP_START_OFFSET_CHANGED,
	E_PSC_NOTIFY_INTERNAL_RB_MODULE_RANGE_END = E_PSC_P_NOTIFY_START + 79,

	/* CA conversion */
	E_PSC_NOTIFY_INTERNAL_CACONVERT_MODULE_RANGE_START = E_PSC_P_NOTIFY_START + 80,
	E_PSC_NOTIFY_INTERNAL_CACONVERT_MODULE_RANGE_END = E_PSC_P_NOTIFY_START + 89,

	/* end of  PSC messages range */
	E_PSC_P_NOTIFY_END=E_PSC_NOTIFY_INTERNAL_RESERVED_PSC_RANGE_END
} PSC_P_NOTIFY;


/*****************************************************************************/
/* message payload fields */
/* NOTE: XTV common payload fields are in XTVSer_common.h */

/* scheduler messages */
#define SCHEDULER_MSG_PROGRAM_ID    info.l[0]
#define SCHEDULER_MSG_PROGRAM_USED	info.l[1]

/* CONFLICT messages */
#define CONFLICT_MSG_NOTIFY         info.s[3]
#define CONFLICT_MSG_TIME           info.l[0]
#define CONFLICT_MSG_DURATION       info.l[1]


/*****************************************************************************/
/* types of notifications to be passed via the PSCMAIN_Notify interface to other PSC modules */

typedef enum E_PSC_EVENT_ {
	E_PSC_EVENT_NULL = 0,

	E_PSC_EVENT_CATALOG_PROP_CHANGED,

	E_PSC_EVENT_SETUP_SGT_CHANGED,
	E_PSC_EVENT_SETUP_EGT_CHANGED,

	E_PSC_EVENT_XCON_RECORD_CREATED,
	E_PSC_EVENT_XCON_RECORD_START,
	E_PSC_EVENT_XCON_RECORD_STOPPED,
	E_PSC_EVENT_XCON_RECORD_ERROR,
	E_PSC_EVENT_XCON_RECORD_WARNING,
	E_PSC_EVENT_XCON_RECORD_DESTROYED,
	E_PSC_EVENT_XCON_PLAY_CREATED,
	E_PSC_EVENT_XCON_PLAY_START,
	E_PSC_EVENT_XCON_PLAY_STOPPED,
	E_PSC_EVENT_XCON_PLAY_ERROR,
	E_PSC_EVENT_XCON_PLAY_WARNING,
	E_PSC_EVENT_XCON_PLAY_DESTROYED,
	E_PSC_EVENT_XCON_LIVE_CREATED,
	E_PSC_EVENT_XCON_LIVE_START,
	E_PSC_EVENT_XCON_LIVE_STOPPED,
	E_PSC_EVENT_XCON_LIVE_ERROR,
	E_PSC_EVENT_XCON_LIVE_WARNING,
	E_PSC_EVENT_XCON_LIVE_DESTROYED,
	E_PSC_EVENT_XCON_EIT_CHANGED,
	E_PSC_EVENT_XCON_EIT_NEW_EVENT,
	E_PSC_EVENT_XCON_EIT_STATE_CHANGED,
	E_PSC_EVENT_XCON_SPEED_CHANGED,
	E_PSC_EVENT_XCON_OFFSET_CHANGED,
	E_PSC_EVENT_XCON_INTERRUPTION_REACHED_1,
	E_PSC_EVENT_XCON_INTERRUPTION_REACHED_2,
	E_PSC_EVENT_XCON_NEW_EVENT_REACHED_1,
	E_PSC_EVENT_XCON_NEW_EVENT_REACHED_2,
	E_PSC_EVENT_XCON_BEGIN_REACHED,
	E_PSC_EVENT_XCON_END_REACHED,

	E_PSC_EVENT_RECORD_STARTED,
	E_PSC_EVENT_RECORD_ENDED,
	E_PSC_EVENT_PLAY_STARTED,
	E_PSC_EVENT_PLAY_STOPPING,
	E_PSC_EVENT_PLAY_ENDED,
	E_PSC_EVENT_CACONVERT_ENDED,
	E_PSC_EVENT_XCA_PURCHASE_ANALYZE_ENDED,

	E_PSC_EVENT_SIGNAL_CHANGED,

	E_PSC_EVENT_RB_SAVED,

	E_PSC_EVENT_LAST

} E_PSC_EVENT;


/*****************************************************************************/
/* data for the notifications above */


#include "pvr_panel.h" /* needed for the definition of PANEL types below - but this should move to another place - Dany K. */


typedef union PSC_EVENT_DATA_ {

	/* data for E_PSC_EVENT_CATALOG_PROP_CHANGED */
	struct {
		XPROGRAM_ID prog_id;
		XCATALOG_PROP prop_num;  /* SARA_: should be XCATALOG_PROP */
	} catalog_data;

	/* no data needed for E_PSC_EVENT_SETUP_SGT_CHANGED
	and for E_PSC_EVENT_SETUP_EGT_CHANGED */

	/* data for E_PSC_EVENT_XCONN notifications */
	struct {
		XCONNECTION xcon;
		XULONG extra;
	} xcon_data;

	/* data for E_PSC_EVENT_RECORD and E_PSC_EVENT_PLAY notifications */
	struct {
		XCONNECTION xcon;
		XPROGRAM_ID prog_id;
		XBOOL is_another_on_xcon; /* whether there is another recording or playback using the same xconnection */
	} play_record_data;

	/* data for E_PSC_EVENT_SIGNAL_CHANGED notification */
	struct {
		PANEL_SIGNAL_STATUS signal_status;
		XULONG tuner_num;
	} signal_data;

	/* data for E_PSC_EVENT_XCA_PURCHASE_ notifications */
	struct {
		XPROGRAM_ID prog_id;
	} xca_purchase_data;

}  PSC_EVENT_DATA;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS PSCMAIN_Notify(_in_  E_PSC_EVENT event,
							  _in_  PSC_EVENT_DATA * pEventData);
/*!<
  \Description: Notify the module about an event - this module is responsible
				for passing the event to other modules.
  \Parameters:
      \- event : event
      \- eventData : event data
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* project include files that must be included after the PSC common definitions */
#include "xinfo.h"
#include "CTLG.h"
#include "xsetup.h"
#include "event.h"
#include "sched.h"
#include "XSEMS.h"
#include "DiskMon.h"
#include "XQUOTA.h"
#include "CAConvert.h"
#include "XCA.h"
#include "PSCCA.h"
#include "appfunc.h"
#include "PVR.h"
#include "PSCTYPE.h"
#include "confl.h"
#include "xclient.h"
#include "Expiry.h"
#include "ppvman.h"
#include "tmanager.h"
#include "xlive_p.h"
#include "record.h"
#include "play.h"
#include "live.h"
#include "rb.h"


#endif /* _PSCSER_COMMON_H_ */
