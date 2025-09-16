	/*****************************************************************************/
	/*
	Copyright (c) NDS Limited 2005

	P R O P R I E T A R Y & C O N F I D E N T I A L

	The copyright of this code and related documentation together with
	any other associated intellectual property rights are vested in
	NDS Limited and may not be used except in accordance with the terms
	of the licence that you have entered into with NDS Limited.
	Use of this material without an express licence from NDS Limited
	shall be an infringement of copyright and any other intellectual
	property rights that may be incorporated with this material.

  ===========================================================================
  \Implementation details: Middleware intilizations callbacks - called by middleware on various events
\ Add support with power failure recording recovery  - 3 April 2008 
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "xdebug_ng.h"

/* project include files */
#include "xmwinit.h"
#include "xtv1_037.h"
#include "xt_t048.h"
#include "xporting.h"
#include "xdebug.h"
#include "xinit.h"
#include "xinit_version.h"
#include "xinit_common.h"
#include "xtvser_common.h"
#include "fsm.h"
#include "xtvfsapi.h"
#ifdef  XTVSER_CONFIG_MW_OPENTV
#include "otvwapi.h"
#endif /* XTVSER_CONFIG_MW_OPENTV */

#include "xutils.h"
#include "xdb.h"
#include "alarm.h"
#include "deviceman.h"
#ifdef  XTVSER_CONFIG_MW_OPENTV
#include "ocp.h"
#include "bridge.h"
#endif /* XTVSER_CONFIG_MW_OPENTV */
#include "rcm.h"
#include "xclient.h"
#include "xsetup.h"
#ifdef XTVSER_CONFIG_MW_OPENTV
#include "mlc2api.h"
#include "bdomapi.h"
#endif /* XTVSER_CONFIG_MW_OPENTV */
#include "bgtask.h"
#ifdef XTVSER_CONFIG_XDAT_ON
#include "xdat.h"
#endif /* XTVSER_CONFIG_XDAT_ON */
#include "pscser_common.h"
#include "xca.h"
#include "caconvert.h"
#include "ppvman.h"
#include "meta_def.h"
#include "xinit_int.h"
#include "x37_common.h"
#include "x37_init.h"
//#include "seq.h"
#include "rembook.h"
#include "xutil_disk.h"
#include "xinfo.h"
#include "ctlg.h"
#include "pscca.h"
#include "pbag.h"
#include "meta_srv.h"
#include "xdevman_xtv.h"
#ifdef XTVSER_CONFIG_IXTV_ON
#include "d_ixtv.h"
#include "ixtv.h"
#endif
#ifdef PTH_ON
#include "pth_general.h"
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* component definition for XDEBUG */
XDEBUG_DEFINE_VAR(XINIT)

/* version string for WHAT.COM */
#define XTV_PROJECT_COMPONENT_STR	"xinit (" XTVSER_CONFIG_PROJECT_NAME ")"
#define XINIT_PROJECT_COMPONENT_STR	"xinit (" XTVSER_CONFIG_PROJECT_NAME ")"

#define XTV_37_COMPONENT_STR            "xinc x37"
#define XTV_48_COMPONENT_STR            "xinc x48"
#define XINC_PROJECT_COMPONENT_STR            "xinc"

/* file name for debug prints */
#define _FILE_NAME_ "XINIT"

/* Initialization steps */
#define XTV_STEP_INIT_STARTED				(XTV_STEP_XMW_STEP_RANGE_START+0x00)
#define XTV_STEP_DISK_CONTENT_PRINTED		(XTV_STEP_XMW_STEP_RANGE_START+0x01)
#define XTV_STEP_PANEL_INITIALIZED			(XTV_STEP_XMW_STEP_RANGE_START+0x02)
#define XTV_STEP_DISKMON_INITIALIZED		(XTV_STEP_XMW_STEP_RANGE_START+0x03) /* obsolete */
#define XTV_STEP_CATALOG_INITIALIZED		(XTV_STEP_XMW_STEP_RANGE_START+0x04)
#define XTV_STEP_XQUOTA_INITIALIZED		    (XTV_STEP_XMW_STEP_RANGE_START+0x05)
#define XTV_STEP_VERSION_UPGRADED			(XTV_STEP_XMW_STEP_RANGE_START+0x06)
#define XTV_STEP_SCHEDULER_INITIALIZED		(XTV_STEP_XMW_STEP_RANGE_START+0x07)
#define XTV_STEP_PVR_INITIALIZED			(XTV_STEP_XMW_STEP_RANGE_START+0x08)
#define XTV_STEP_PSCCA_INITIALIZED			(XTV_STEP_XMW_STEP_RANGE_START+0x09)
#define XTV_STEP_XSEMS_INITIALIZED			(XTV_STEP_XMW_STEP_RANGE_START+0x0A)
#define XTV_STEP_CACONVERT_INITIALIZED		(XTV_STEP_XMW_STEP_RANGE_START+0x0B)
#define XTV_STEP_PSC_RCM_INITIALIZED		(XTV_STEP_XMW_STEP_RANGE_START+0x0C)
#define XTV_STEP_XCA_PURCHASE_INITIALIZED	(XTV_STEP_XMW_STEP_RANGE_START+0x0D)
#define XTV_STEP_RUN_STARTED				(XTV_STEP_XMW_STEP_RANGE_START+0x20)
#define XTV_STEP_INIT_SETUP_CALLED			(XTV_STEP_XMW_STEP_RANGE_START+0x21)
#define XTV_STEP_PSC_XCLIENT_READY			(XTV_STEP_XMW_STEP_RANGE_START+0x22)
#define XTV_STEP_CATALOG_RUNNING			(XTV_STEP_XMW_STEP_RANGE_START+0x23)
#define XTV_STEP_CACONVERT_RUNNING			(XTV_STEP_XMW_STEP_RANGE_START+0x24)
#define XTV_STEP_RB_INITIALIZED			    (XTV_STEP_XMW_STEP_RANGE_START+0x25)
#define XTV_STEP_CATALOG_CLEANED_UP		    (XTV_STEP_XMW_STEP_RANGE_START+0x26)
#define XTV_STEP_DISK_CLEANED_UP			(XTV_STEP_XMW_STEP_RANGE_START+0x27)
#define XTV_STEP_DISK_SCHEDULER_RUNNING	    (XTV_STEP_XMW_STEP_RANGE_START+0x28)
#define XTV_STEP_DISK_XSEMS_RUNNING		    (XTV_STEP_XMW_STEP_RANGE_START+0x29)
#define XTV_STEP_DISK_PSCCA_RUNNING		    (XTV_STEP_XMW_STEP_RANGE_START+0x2A)
#define XTV_STEP_DISK_EXPIRY_RUNNING		(XTV_STEP_XMW_STEP_RANGE_START+0x2B)
#define XTV_STEP_DISK_PSC_RCM_RUNNING		(XTV_STEP_XMW_STEP_RANGE_START+0x2C)
#define XTV_STEP_PFR_CLEANED_UP             (XTV_STEP_XMW_STEP_RANGE_START+0x2D)
#define XTV_STEP_PVR_INIT_CLEANUP           (XTV_STEP_XMW_STEP_RANGE_START+0x2E)
#define XTV_STEP_TIME_ARRIVED				(XTV_STEP_XMW_STEP_RANGE_START+0x40)
#define XTV_STEP_TIME_IS_AVAILABLE			(XTV_STEP_XMW_STEP_RANGE_START+0x41)
#define XTV_STEP_TA_CATALOG				    (XTV_STEP_XMW_STEP_RANGE_START+0x42)
#define XTV_STEP_TA_PSCCA					(XTV_STEP_XMW_STEP_RANGE_START+0x43)
#define XTV_STEP_TA_UPDATE_SORT			    (XTV_STEP_XMW_STEP_RANGE_START+0x44)
#define XTV_STEP_TA_UPDATE					(XTV_STEP_XMW_STEP_RANGE_START+0x45)
#define XTV_STEP_TA_CACONVERT_REFRESHED  	(XTV_STEP_XMW_STEP_RANGE_START+0x46)
#define XTV_STEP_TA_XSEMS_UPDATED			(XTV_STEP_XMW_STEP_RANGE_START+0x47)
#define XTV_STEP_TA_DISKMON_RUNNING		    (XTV_STEP_XMW_STEP_RANGE_START+0x48) /* obsolete */
#define XTV_STEP_TA_EXPIRY					(XTV_STEP_XMW_STEP_RANGE_START+0x49)
#define XTV_STEP_TA_TDATE					(XTV_STEP_XMW_STEP_RANGE_START+0x4A)
#define XTV_STEP_TA_PSC_RCM				    (XTV_STEP_XMW_STEP_RANGE_START+0x4B)
#define XTV_STEP_TA_DISK_POWER				(XTV_STEP_XMW_STEP_RANGE_START+0x4C)
#define XTV_STEP_TA_SCHEDULER				(XTV_STEP_XMW_STEP_RANGE_START+0x4D)
#define XTV_STEP_TUNE_INFO_ARRIVED			(XTV_STEP_XMW_STEP_RANGE_START+0x60)
#define XTV_STEP_TUNE_INFO_AVAILABLE		(XTV_STEP_XMW_STEP_RANGE_START+0x61)
#define XTV_STEP_TIA_SCHEDULER_UPDATED		(XTV_STEP_XMW_STEP_RANGE_START+0x62)
#define XTV_STEP_TIA_XSEMS_UPDATED			(XTV_STEP_XMW_STEP_RANGE_START+0x63)
#define XTV_STEP_TIA_DISK_POWER			    (XTV_STEP_XMW_STEP_RANGE_START+0x64)
#define XTV_STEP_RECORDING_AVAILABLE		(XTV_STEP_XMW_STEP_RANGE_START+0x80)
#define XTV_STEP_RECORDING_AVAILABLE_IS_SET (XTV_STEP_XMW_STEP_RANGE_START+0x81)
#define XTV_STEP_RA_SCHEDULER_UPDATED		(XTV_STEP_XMW_STEP_RANGE_START+0x82)
#define XTV_STEP_TERMINATE_STARTED			(XTV_STEP_XMW_STEP_RANGE_START+0xA0)
#define XTV_STEP_PLAYBACK_DISABLED			(XTV_STEP_XMW_STEP_RANGE_START+0xA1)
#define XTV_STEP_RECORD_DISABLED			(XTV_STEP_XMW_STEP_RANGE_START+0xA2)
#define XTV_STEP_BOOKING_DISABLED			(XTV_STEP_XMW_STEP_RANGE_START+0xA3)
#define XTV_STEP_SCHEDULER_DISABLED		    (XTV_STEP_XMW_STEP_RANGE_START+0xA4)
#define XTV_STEP_CACONVERT_TERMINATED		(XTV_STEP_XMW_STEP_RANGE_START+0xA5)
#define XTV_STEP_XCA_PURCHASE_TERMINATED	(XTV_STEP_XMW_STEP_RANGE_START+0xA6)
#define XTV_STEP_PVR_TERMINATED			    (XTV_STEP_XMW_STEP_RANGE_START+0xA7)
#define XTV_STEP_XSEMS_TERMINATED			(XTV_STEP_XMW_STEP_RANGE_START+0xA8)
#define XTV_STEP_SCHEDULER_TERMINATED		(XTV_STEP_XMW_STEP_RANGE_START+0xA9)
#define XTV_STEP_CATALOG_TERMINATED		    (XTV_STEP_XMW_STEP_RANGE_START+0xAA)
#define XTV_STEP_PSCCA_TERMINATED			(XTV_STEP_XMW_STEP_RANGE_START+0xAB)
#define XTV_STEP_EXPIRY_TERMINATED			(XTV_STEP_XMW_STEP_RANGE_START+0xAC)
#define XTV_STEP_PSC_RCM_TERMINATED		    (XTV_STEP_XMW_STEP_RANGE_START+0xAD)
#define XTV_STEP_PANEL_TERMINATED			(XTV_STEP_XMW_STEP_RANGE_START+0xAE)
// intermediate range of steps, to be compatible with old XTV_STEP_XMW_STEP_RANGE_START which was 0xC0
#define XTV_STEP_INTERMEDIATE_RANGE_START   0xC0

#define XTV_STEP_ALARM_INITIALIZED		XTV_STEP_INTERMEDIATE_RANGE_START // should be 0xC0
#define XTV_STEP_DEVICEMAN_INITIALIZED	(XTV_STEP_INTERMEDIATE_RANGE_START+0x1)
#define XTV_STEP_DEBUG_STARTED			(XTV_STEP_INTERMEDIATE_RANGE_START+0x2)
#define XTV_STEP_MALLOC_INITIALIZED		(XTV_STEP_INTERMEDIATE_RANGE_START+0x3)
#define XTV_STEP_XDB_INITIALIZED		(XTV_STEP_INTERMEDIATE_RANGE_START+0x4)
#define XTV_STEP_XCLIENT_INITIALIZED	(XTV_STEP_INTERMEDIATE_RANGE_START+0x5)
#define XTV_STEP_XSETUP_INITIALIZED		(XTV_STEP_INTERMEDIATE_RANGE_START+0x6)
#define XTV_STEP_OCP_INITIALIZED		(XTV_STEP_INTERMEDIATE_RANGE_START+0x7)
#define XTV_STEP_XUTIL_INITIALIZED		(XTV_STEP_INTERMEDIATE_RANGE_START+0x8)
#define XTV_STEP_RCM_INITIALIZED		(XTV_STEP_INTERMEDIATE_RANGE_START+0x9)
#define XTV_STEP_XTV_InitIALIZED	    (XTV_STEP_INTERMEDIATE_RANGE_START+0xA)
#define XTV_STEP_BRIDGE_INITIALIZED		(XTV_STEP_INTERMEDIATE_RANGE_START+0xB)
#define XTV_STEP_XTV_RunNING		    (XTV_STEP_INTERMEDIATE_RANGE_START+0xC)
#define XTV_STEP_RCM_RUNNING			(XTV_STEP_INTERMEDIATE_RANGE_START+0xD)
#define XTV_STEP_XPUSH_INITIALIZED		(XTV_STEP_INTERMEDIATE_RANGE_START+0x10)
#define XTV_STEP_SEQ_INITIALIZED		(XTV_STEP_INTERMEDIATE_RANGE_START+0x11)
#define XTV_STEP_REMBOOK_INITIALIZED	(XTV_STEP_INTERMEDIATE_RANGE_START+0x12)
#define XTV_STEP_BGTASK_INITIALIZED		(XTV_STEP_INTERMEDIATE_RANGE_START+0x13) // end of orig.
#define XTV_STEP_PDM_INITIALIZED		(XTV_STEP_INTERMEDIATE_RANGE_START+0x14) // check value in SR5
#define XTV_STEP_LOW_RECOVERY	  		(XTV_STEP_INTERMEDIATE_RANGE_START+0x15) // check value in SR5
#define XTV_STEP_HIGH_RECOVERY	  		(XTV_STEP_INTERMEDIATE_RANGE_START+0x16) // check value in SR5
#define XTV_STEP_REBOOT_REQUEST	  		(XTV_STEP_INTERMEDIATE_RANGE_START+0x17) // check value in SR5
#define XTV_STEP_XUTIL_HIGH_INITIALIZED		(XTV_STEP_INTERMEDIATE_RANGE_START+0x18)
#define XTV_STEP_XQUOTA_RUNNING			(XTV_STEP_INTERMEDIATE_RANGE_START+0x19)
#define XTV_STEP_LAST XTV_STEP_XQUOTA_RUNNING
/* the last step should be in the range */
#if (XTV_STEP_LAST > XTV_STEP_XMW_STEP_RANGE_END)
#error
#endif

/* Possible XINIT FSM inputs */
typedef enum XINIT_INPUT_ {
    E_XINIT_INPUT_NONE = 0,

	/* The 48 call for low level initialization was called. */
	E_XINIT_INPUT_48_LOW_INIT,
	/* The 48 call for high level initialization was called. */
	E_XINIT_INPUT_48_HIGH_INIT,
	/* The 48 call that time arrived was called. */
	E_XINIT_INPUT_48_TIME_ARRIVED,
	/* The 48 call that SI info arrived was called. */
	E_XINIT_INPUT_48_SI_INFO_ARRIVED,
	/* The 48 call that record is permitted was called. */
	E_XINIT_INPUT_48_RECORD_PERMITTED,
	/* The 48 call to terminate was called. */
	E_XINIT_INPUT_48_TERM,
	/* The 37 call to terminate was called. */
	E_XINIT_INPUT_37_TERM,
	/* The High level initialization had ended. */
	E_XINIT_INPUT_HIGH_INIT_ENDED,
	/* The PVR initialization had ended. */
	E_XINIT_INPUT_PVR_INIT_ENDED,
	/* Low level persistent data recovery is needed. */
	E_XINIT_INPUT_LOW_RECOVERY_NEEDED,
	/* High level persistent data recovery is needed. */
	E_XINIT_INPUT_HIGH_RECOVERY_NEEDED,
	/* Recovery ended successfully. */
	E_XINIT_INPUT_LOW_RECOVERY_SUCCEEDED,
	/* Recovery ended successfully. */
	E_XINIT_INPUT_HIGH_RECOVERY_SUCCEEDED,
	/* Recovery ended with error. */
	E_XINIT_INPUT_RECOVERY_FAILED,

	/* Persistent data fatal error. */
	E_XINIT_INPUT_PERSISTENT_FATAL_ERROR,

	E_XINIT_INPUT_LAST
} XINIT_INPUT;

/* Possible XINIT FSM states (internal) */
typedef enum XINIT_INT_ST_
{
	/* Idle state */
	E_XINIT_INT_ST_NONE = 0,

	/* Low level components initialization state */
	E_XINIT_INT_ST_LOW_INIT,
	/* High level components initialization state */
	E_XINIT_INT_ST_HIGH_INIT,
	/* PVR components initialization state */
	E_XINIT_INT_ST_PVR_INIT,
	/* PVR components initializated */
	E_XINIT_INT_ST_PVR_INITIALIZED,
	/* time arrived state */
	E_XINIT_INT_ST_TIME_ARRIVED,
	/* SI info arrived state */
	E_XINIT_INT_ST_SI_INFO_ARRIVED,
	/* PVR mode steady state */
	E_XINIT_INT_ST_PVR_MODE,
	/* Non-PVR mode steady state */
	E_XINIT_INT_ST_NON_PVR_MODE,
	/* Recovery failed */
	E_XINIT_INT_ST_RECOVERY_FAILED,
	/* Low level data recovery state */
	E_XINIT_INT_ST_LOW_LEVEL_RECOVERY,
	/* High level data recovery state */
	E_XINIT_INT_ST_HIGH_LEVEL_RECOVERY,
	/* Reboot is needed to get to PVR state again */
	E_XINIT_INT_ST_REBOOT_REQUEST,

	E_XINIT_INT_ST_LAST
} XINIT_INT_ST;

/* stack size of xinit task */
#define XINIT_TASK_STACK_SIZE (10240) /* 10 KB */
/* queue size of xinit task */
#define XINIT_TASK_QUEUE_SIZE (20)

/* internal task notifications */
typedef enum XINIT_TASK_MSG_
{
	E_XINIT_TASK_MSG_UNDEF = 0, /* Dummy value */
	E_XINIT_TASK_MSG_START_LOW_RECOVERY,      /* msg to start low recovery process */
	E_XINIT_TASK_MSG_START_HIGH_RECOVERY,    /* msg to start high recovery process */
	E_XINIT_TASK_MSG_LAST
} XINIT_TASK_MSG;

/* Reasons for formatting the flash */
typedef enum FLASH_FORMAT_REASON_
{
	FLASH_FORMAT_REASON_NONE,
	FLASH_FORMAT_REASON_FORCE,
	FLASH_FORMAT_REASON_FOREIGN,
	FLASH_FORMAT_REASON_ERROR
} FLASH_FORMAT_REASON;

/* Initialization timer value - from makefile*/
#ifdef XTVSER_CONFIG_XINIT_INIT_TIMEOUT
#define XINIT_MAX_INIT_TIME XTVSER_CONFIG_XINIT_INIT_TIMEOUT
#else /* if not in makefile then timeout is unlimited */
#error Missing XTVSER_CONFIG_XINIT_INIT_TIMEOUT definition 
#endif

#ifdef XINIT_DEVICE_INIT_TIMEOUT
#define XINIT_MAX_DEVICE_WAIT_TIME XINIT_DEVICE_INIT_TIMEOUT
#else /* if not in makefile then timeout is hard-coded */
#define XINIT_MAX_DEVICE_WAIT_TIME 120000
#endif


/*setting default bitrate to 6.5 (13 is before the SD devision in 2). */
#ifdef XTVSER_CONFIG_PROJECT_FOXTEL
#define XMWINIT_DEFAULT_BITRATE 13
#else
#define XMWINIT_DEFAULT_BITRATE 11
#endif

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS XinitInit (void);
PRVFUNC XSTATUS XinitTerm (void);
PRVFUNC XSTATUS XinitFsmLock (void);
PRVFUNC XSTATUS XinitFsmUnlock (void);
PRVFUNC XSTATUS XinitDataLock (void);
PRVFUNC XSTATUS XinitDataUnlock (void);

PRVFUNC void XinitTaskMain (void *pReserved);
PRVFUNC XSTATUS XinitPostTaskMsg (XINIT_TASK_MSG msg_type);
PRVFUNC XSTATUS XinitDoLowRecovery (void);
PRVFUNC XSTATUS XinitDoHighRecovery (void);
PRVFUNC XSTATUS XinitDoFSRecovery (void);
#ifdef XTVSER_CONFIG_MW_OPENTV
PRVFUNC XSTATUS XinitDoOtvWrapperRecovery (void);
#endif /* XTVSER_CONFIG_MW_OPENTV */

PRVFUNC XSTATUS XinitNotifyStateChanged (XINIT_STATE new_state);
PRVFUNC XSTATUS XinitNotifyEvent (XINIT_EVENT new_event);

PRVFUNC void XinitLowInitEntryAction(_in_out_ void *pReserved);
PRVFUNC void XinitHighInitEntryAction(_in_out_ void *pReserved);
PRVFUNC void XinitPvrInitEntryAction(_in_out_ void *pReserved);
PRVFUNC void XinitInitEntryAction(_in_out_ void *pReserved);
PRVFUNC void XinitTimeArrivedEntryAction(_in_out_ void *pReserved);
PRVFUNC void XinitSiInfoArrivedEntryAction(_in_out_ void *pReserved);
PRVFUNC void XinitPvrModeEntryAction(_in_out_ void *pReserved);
PRVFUNC void XinitPvrTerminateAction(_in_out_ void *pReserved);
PRVFUNC void XinitNonPvrTerminateAction(_in_out_ void *pReserved);
PRVFUNC void XinitRebootRequestTerminateAction(_in_out_ void *pReserved);
PRVFUNC void XinitLowRecoveryEntryAction(_in_out_ void *pReserved);
PRVFUNC void XinitLowRecoveryEntryAction(_in_out_ void *pReserved);
PRVFUNC void XinitHighRecoveryEntryAction(_in_out_ void *pReserved);
PRVFUNC void XinitRebootRequestEntryAction(_in_out_ void *pReserved);
PRVFUNC void XinitNonPvrModeEntryAction(_in_out_ void *pReserved);

PRVFUNC void XinitBasicInitActions(void);
PRVFUNC void XinitPvrInitActions(XBOOL *pIsDbTimeout);

PRVFUNC XSTATUS XinitDummyCallback(XINIT_STATE new_init_state, XULONG user_data);

PRVFUNC void XInitXDevmanCallback	(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, 
									 XDEVMAN_STATE_TYPE eStateType,
									 XUSHORT oldState,
									 XUSHORT newState,
									 XULONG nData);

PRVFUNC XBOOL XInitWaitForNeededDevices (_out_	XDEVMAN_LOGICAL_DEVICE_HANDLE* pInternalDeviceHandle, 
										 _out_	XDEVMAN_LOGICAL_DEVICE_HANDLE* pFlashDeviceHandle);

extern  void XPSC_DBG_On (_in_ int on);
extern  XSTATUS XPUSHSEQ_TimeArrived (void);
extern  int XmallocInit(void); 
extern  XSTATUS XPUSHSEQ_Init (void);
extern  XSTATUS SEQ_Init (void); // exists in seq.h, but doesn't compile because of "NOTIFY"
extern  XSTATUS XQUOTA_Init(void);
extern  XSTATUS PVR_Init(void);
extern  XSTATUS XSEMS_Init (void);
extern  XSTATUS PSC_RCM_Init(void);
extern  XSTATUS XCA_PURCHASE_Init(void);
extern  XSTATUS XUTIL_Init(void); 
extern  XSTATUS XUTIL_HIGH_Init(void);
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
extern  XSTATUS Play_SetIsPlaybackDisabled( _in_ XBOOL new_value);
#endif
extern  XSTATUS Record_SetIsRecordDisabled( _in_ XBOOL new_value);
extern  XSTATUS SCHEDULER_Init (void);
extern  XSTATUS SCHEDULER_SetIsSchedulerDisabled(XBOOL new_value);
extern  XSTATUS XCA_PURCHASE_Term(void);
extern  XSTATUS PVR_Term(void);
extern  XSTATUS Pbag_Term(void);
extern  XSTATUS XSEMS_Term (void);
extern  XSTATUS SCHEDULER_Term (void);
extern  XSTATUS EXPIRY_Term (void);
extern  XSTATUS PSC_RCM_Term (void);
extern  XSTATUS XSETUP_InitSetup(void);
extern  XSTATUS PVR_GetCatalogHandle (_in_ XCATHANDLE *pCat_handle);
extern  XSTATUS RB_Init(void);
extern  XSTATUS XPUSHSEQ_Term (void);
extern  XSTATUS CRIDRES_Term (void);
extern  XSTATUS XVOD_Term (void);
extern  XSTATUS XUTIL_UnLock (void);
extern  XSTATUS PVR_UpdateAllCurrentlyRecordingsReason ( _in_ XRECORD_REASON rec_reason);
extern  XSTATUS SCHEDULER_Run (void);
extern  XSTATUS XSEMS_Run (void);
extern  XSTATUS EXPIRY_Run (void);
extern  XSTATUS PSC_RCM_Run (void);
extern  XSTATUS SCHEDULER_TimeArrived (void);
extern  XSTATUS SCHEDULER_UpdateSort (void);
extern  XSTATUS SCHEDULER_Update (void);
extern  XSTATUS XSEMS_Update (void);
extern  XSTATUS EXPIRY_TimeArrived (void);
extern  XSTATUS PSC_RCM_TimeArrived (void);
extern  XSTATUS XUTIL_Lock(void);
extern  XSTATUS PVR_StartRecovery(  _in_ XCATHANDLE         cat_handle);
extern  XSTATUS PVR_InitRecovery(_in_ XCATHANDLE cat_handle);
#if ((defined (XTVSER_CONFIG_PROJECT_FOXTEL)) || (defined (XTVSER_CONFIG_PROJECT_SKYIT)) || (defined (XTVSER_FEATURE_PDL)))
extern  XSTATUS EMH_Init(void);
#endif
extern  XSTATUS XQUOTA_Run(void);
extern  XSTATUS XDEVMAN_Init(void);


/*****************************************************************************\
  \Variables
\*****************************************************************************/
XDEBUG_DEFINE_FILE("xinit.c", XINIT)

/* version string for WHAT.COM */
const char *XTVP_VersionString = XTVSER_VERSION_STRING(XTV_PROJECT_COMPONENT_STR, XINIT_VERSION);
const char *XINIT_VersionString = XTVSER_VERSION_STRING(XINIT_PROJECT_COMPONENT_STR, XINIT_VERSION);
const char *X37_VersionString = XTVSER_VERSION_STRING(XTV_37_COMPONENT_STR, X37_COMMON_VERSION);
const char *X48_VersionString = XTVSER_VERSION_STRING(XTV_48_COMPONENT_STR, X48_VERSION);
const char *XINC_VersionString = XTVSER_VERSION_STRING(XINC_PROJECT_COMPONENT_STR, XINC_VERSION);

/* client handle to device manager (for disk notifications). */
static XDEVMAN_USER_HANDLE DevManClient = XDEVMAN_ILLEGAL_HANDLE;

/* Store 48 statuses */
/* Last run stage received from 48 */
static XINIT_RUN_STAGE Xinit48LastRunStage = E_XINIT_RUN_STAGE_UNDEF;
/* Whether time is available */
static XBOOL XinitTimeAvailable = XFALSE;
/* Whether SI information is available */
static XBOOL XinitSiInfoAvailable = XFALSE;
/* Whether record is permitted */
static XBOOL XinitRecordPermitted = XFALSE;

/* callback function data - TODO: make this an array / add remove callback function */
static XINIT_STATE_NOTIFY_FUNC  XinitCallbackFunction = XNULL;
static XULONG  XinitCallbackUserData = 0;

/* callback function data - for event notifications */
static XINIT_EVENT_NOTIFY_FUNC  XinitEventCallbackFunction = XNULL;
static XULONG  XinitEventCallbackUserData = 0;

/* external callback function data */
static XINIT_RECOVERY_STATUS_NOTIFY_FUNC  XinitRecoveryCallbackFunction = XNULL;
static XULONG  XinitRecoveryCallbackUserData = 0;

/* elapsed time within XTV initialization, currently calculated only for disk related activities */
static XDURATION XinitElapsedInitDuration = 0;

/* Handle of internal recovery task */
static XULONG XinitTaskHandle = 0;
/* semaphore for protecting XINIT FSM access */
static void *XinitFsmSem = XNULL;
/* semaphore for protecting XINIT data access this semaphore must NOT lock the FSM semaphore!!!*/
static void *XinitDataSem = XNULL;

/* handle of finite state machine */
static XHANDLE		XinitFsm = 0;

/*to check if init was called and run*/
static XBOOL XINIT_XTV_Init_flag = XFALSE;
static XBOOL XINIT_XTV_Run_flag = XFALSE;
static XCLIENT_ID XTV_client_ID;
/* to check if XTV/MDI was terminated */
static XBOOL Is_XTV_Terminated = XFALSE;
static XBOOL Is_MD_Term_Done   = XFALSE;

#ifdef XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
static XBOOL XinitForceFormat = XFALSE; /* currently relevant for Flash device only */
#endif

static FSM_ENTRY XinitEntries[] =
{
	E(  E_XINIT_INT_ST_NONE,						/* state */
		E_XINIT_INPUT_48_LOW_INIT,							/* input */
		E_XINIT_INT_ST_LOW_INIT,			/* new state */
		(FSM_ACTION)XinitLowInitEntryAction ),/* action */

	E(  E_XINIT_INT_ST_NONE,						/* state */
		E_XINIT_INPUT_48_HIGH_INIT,							/* input */
		E_XINIT_INT_ST_HIGH_INIT,			/* new state */
		(FSM_ACTION)XinitHighInitEntryAction ),/* action */

	E(  E_XINIT_INT_ST_LOW_INIT,			/* state */
		E_XINIT_INPUT_48_HIGH_INIT,							/* input */
		E_XINIT_INT_ST_HIGH_INIT,			/* new state */
		(FSM_ACTION)XinitHighInitEntryAction ),/* action */

	E(  E_XINIT_INT_ST_HIGH_INIT,				/* state */
		E_XINIT_INPUT_HIGH_INIT_ENDED,							/* input */
		E_XINIT_INT_ST_PVR_INIT,				/* new state */
		(FSM_ACTION)XinitPvrInitEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_PVR_INIT,           	/* state */
		E_XINIT_INPUT_PVR_INIT_ENDED,						/* input */
		E_XINIT_INT_ST_PVR_INITIALIZED,				/* new state */
		(FSM_ACTION)XinitInitEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_PVR_INITIALIZED,			 	/* state */
		E_XINIT_INPUT_48_TIME_ARRIVED,               		/* input */
		E_XINIT_INT_ST_TIME_ARRIVED,			/* new state */
		(FSM_ACTION)XinitTimeArrivedEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_TIME_ARRIVED,    	/* state */
		E_XINIT_INPUT_48_SI_INFO_ARRIVED,					 	/* input */
		E_XINIT_INT_ST_SI_INFO_ARRIVED,			/* new state */
		(FSM_ACTION)XinitSiInfoArrivedEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_SI_INFO_ARRIVED,    	/* state */
		E_XINIT_INPUT_48_RECORD_PERMITTED,					 	/* input */
		E_XINIT_INT_ST_PVR_MODE,			/* new state */
		(FSM_ACTION)XinitPvrModeEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_TIME_ARRIVED,								/* state */
		E_XINIT_INPUT_48_TERM,						/* input */
		E_XINIT_INT_ST_NONE,			/* new state */
		(FSM_ACTION)XinitPvrTerminateAction ),/* action */

	E(  E_XINIT_INT_ST_PVR_MODE,								/* state */
		E_XINIT_INPUT_48_TERM,						/* input */
		E_XINIT_INT_ST_NONE,			/* new state */
		(FSM_ACTION)XinitPvrTerminateAction ),/* action */

	E(  E_XINIT_INT_ST_NON_PVR_MODE,								/* state */
		E_XINIT_INPUT_48_TERM,						/* input */
		E_XINIT_INT_ST_NONE,			/* new state */
		(FSM_ACTION)XinitNonPvrTerminateAction ),/* action */

	E(  E_XINIT_INT_ST_RECOVERY_FAILED,								/* state */
		E_XINIT_INPUT_48_TERM,						/* input */
		E_XINIT_INT_ST_NONE,			/* new state */
		(FSM_ACTION)XinitNonPvrTerminateAction ),/* action */

	E(  E_XINIT_INT_ST_REBOOT_REQUEST,								/* state */
		E_XINIT_INPUT_48_TERM,						/* input */
		E_XINIT_INT_ST_NONE,			/* new state */
		(FSM_ACTION)XinitRebootRequestTerminateAction ),/* action */

	E(  E_XINIT_INT_ST_TIME_ARRIVED,								/* state */
		E_XINIT_INPUT_37_TERM,						/* input */
		E_XINIT_INT_ST_NONE,			/* new state */
		(FSM_ACTION)XinitPvrTerminateAction ),/* action */

	E(  E_XINIT_INT_ST_PVR_MODE,								/* state */
		E_XINIT_INPUT_37_TERM,						/* input */
		E_XINIT_INT_ST_NONE,			/* new state */
		(FSM_ACTION)XinitPvrTerminateAction ),/* action */

	E(  E_XINIT_INT_ST_NON_PVR_MODE,								/* state */
		E_XINIT_INPUT_37_TERM,						/* input */
		E_XINIT_INT_ST_NONE,			/* new state */
		(FSM_ACTION)XinitNonPvrTerminateAction ),/* action */

	E(  E_XINIT_INT_ST_RECOVERY_FAILED,								/* state */
		E_XINIT_INPUT_37_TERM,						/* input */
		E_XINIT_INT_ST_NONE,			/* new state */
		(FSM_ACTION)XinitNonPvrTerminateAction ),/* action */

	E(  E_XINIT_INT_ST_REBOOT_REQUEST,								/* state */
		E_XINIT_INPUT_37_TERM,						/* input */
		E_XINIT_INT_ST_NONE,			/* new state */
		(FSM_ACTION)XinitRebootRequestTerminateAction ),/* action */

	E(  E_XINIT_INT_ST_HIGH_INIT,				/* state */
		E_XINIT_INPUT_LOW_RECOVERY_NEEDED,							/* input */
		E_XINIT_INT_ST_LOW_LEVEL_RECOVERY,				/* new state */
		(FSM_ACTION)XinitLowRecoveryEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_PVR_INIT,		   	/* state */
		E_XINIT_INPUT_HIGH_RECOVERY_NEEDED,							/* input */
		E_XINIT_INT_ST_HIGH_LEVEL_RECOVERY,			/* new state */
		(FSM_ACTION)XinitHighRecoveryEntryAction ),/* action */

	E(  E_XINIT_INT_ST_LOW_LEVEL_RECOVERY,	/* state */
		E_XINIT_INPUT_LOW_RECOVERY_SUCCEEDED,					/* input */
		E_XINIT_INT_ST_HIGH_LEVEL_RECOVERY,				/* new state */
		(FSM_ACTION)XinitHighRecoveryEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_HIGH_LEVEL_RECOVERY,	/* state */
		E_XINIT_INPUT_HIGH_RECOVERY_SUCCEEDED,					/* input */
		E_XINIT_INT_ST_REBOOT_REQUEST,				/* new state */
		(FSM_ACTION)XinitRebootRequestEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_LOW_LEVEL_RECOVERY,	/* state */
		E_XINIT_INPUT_RECOVERY_FAILED,					/* input */
		E_XINIT_INT_ST_RECOVERY_FAILED,				/* new state */
		(FSM_ACTION)XinitNonPvrModeEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_HIGH_LEVEL_RECOVERY,	/* state */
		E_XINIT_INPUT_RECOVERY_FAILED,					/* input */
		E_XINIT_INT_ST_RECOVERY_FAILED,				/* new state */
		(FSM_ACTION)XinitNonPvrModeEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_HIGH_INIT,				/* state */
		E_XINIT_INPUT_PERSISTENT_FATAL_ERROR,							/* input */
		E_XINIT_INT_ST_NON_PVR_MODE,				/* new state */
		(FSM_ACTION)XinitNonPvrModeEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_LOW_LEVEL_RECOVERY,	/* state */
		E_XINIT_INPUT_PERSISTENT_FATAL_ERROR,					/* input */
		E_XINIT_INT_ST_NON_PVR_MODE,				/* new state */
		(FSM_ACTION)XinitNonPvrModeEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_PVR_INIT,	/* state */
		E_XINIT_INPUT_PERSISTENT_FATAL_ERROR,					/* input */
		E_XINIT_INT_ST_NON_PVR_MODE,				/* new state */
		(FSM_ACTION)XinitNonPvrModeEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_PVR_INITIALIZED,	/* state */
		E_XINIT_INPUT_PERSISTENT_FATAL_ERROR,					/* input */
		E_XINIT_INT_ST_NON_PVR_MODE,				/* new state */
		(FSM_ACTION)XinitNonPvrModeEntryAction ),	/* action */
		
	E(  E_XINIT_INT_ST_TIME_ARRIVED,	/* state */
		E_XINIT_INPUT_PERSISTENT_FATAL_ERROR,					/* input */
		E_XINIT_INT_ST_NON_PVR_MODE,				/* new state */
		(FSM_ACTION)XinitNonPvrModeEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_PVR_MODE,	/* state */
		E_XINIT_INPUT_PERSISTENT_FATAL_ERROR,					/* input */
		E_XINIT_INT_ST_NON_PVR_MODE,				/* new state */
		(FSM_ACTION)XinitNonPvrModeEntryAction ),	/* action */

};



/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
void XTV_INIT_ForceInternalDevicesFormat(void)
{
	XDEBUG_DEFINE_FUNC(XTV_INIT_ForceInternalDevicesFormat)

#ifdef XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
	/* Currently relevant for Flash device only */
	XSTATUS data_lock_stat = XSTATUS_ERROR;

	XDEBUG_EAPIENTER_0(0u, "[-]");

	/* lock xinit data */
	if (XinitDataSem != XNULL) {
		data_lock_stat = XinitDataLock();
		XERR_OK_GO (data_lock_stat);
	}

	XinitForceFormat = XTRUE;

	/* unlock xinit data */
	if ((XinitDataSem != XNULL) && (data_lock_stat == XSTATUS_OK)) {
		XinitDataUnlock();
	}

	XDEBUG_EXIT_POINT;
	XDEBUG_EAPIEXIT_0(0u, "void");
#endif

}

/*===========================================================================*/
XSTATUS XINIT_MWXTVServicesEnterRunStage(_in_	XINIT_RUN_STAGE	run_stage,		/* \XRPC IN */
										_in_	void			*reserved		/* \XRPC IN */ )
{
	XDEBUG_DEFINE_FUNC(XINIT_MWXTVServicesEnterRunStage)
	
	XSTATUS stat = XSTATUS_OK;
	XSTATUS lock_stat = XSTATUS_ERROR;

#if defined(XTVSER_CONFIG_PLATFORM_STBS) && defined(STBS_DEBUGGER_USER_BREAKPOINT)
	/* KTAL - on stbs we cannot place breakpoints before start
	running. the int 3 is a user breakpoint.
	after you stop with this pre defined user breakpoint, it is
	possible to place breakpoints in the code.
	use Ctrl-b to see all your pre-defined breakpoints and to look for symbols */
	__asm int 3;
#endif

	XDEBUG_EAPIENTER_1(0u, "run_stage: %d", run_stage);

	/* initializae xinit module if not yet initialized */
	stat = XinitInit();
	XERR_OK_GO (stat);

	/* lock xinit module */
	lock_stat = XinitFsmLock();
	XERR_OK_GO (lock_stat);

	switch ( run_stage) {
		case E_XINIT_RUN_STAGE_DRIVERS_READY:
			if (Xinit48LastRunStage != E_XINIT_RUN_STAGE_UNDEF)
			{
				XDEBUG_ASSERT_ZERO("Early run stage reached after late run stage \n");
				XERR_RAISE(stat, XSTATUS_PARAM_ERROR);
			}
			stat = FSM_Input (XinitFsm, E_XINIT_INPUT_48_LOW_INIT);
			XERR_OK_GO (stat);
			break;
		case  E_XINIT_RUN_STAGE_MW_READY:
#ifdef CDI
			if (Xinit48LastRunStage != E_XINIT_RUN_STAGE_DRIVERS_READY)
			{
				XDEBUG_ASSERT_ZERO("Late run stage reached before early run stage \n");
				XERR_RAISE(stat, XSTATUS_PARAM_ERROR);
			}
#endif /* CDI */
			FSM_Input (XinitFsm, E_XINIT_INPUT_48_HIGH_INIT);
			break;
		case E_XINIT_RUN_STAGE_TIME_AVAILABLE:
			XinitTimeAvailable = XTRUE;
			stat = FSM_Input (XinitFsm, E_XINIT_INPUT_48_TIME_ARRIVED);
 			XERR_OK_GO (stat);
			break;
		case E_XINIT_RUN_STAGE_SI_INFO_AVAILABLE:
			XinitSiInfoAvailable = XTRUE;
			stat = FSM_Input (XinitFsm, E_XINIT_INPUT_48_SI_INFO_ARRIVED);
			XERR_OK_GO (stat);
			break;
		case E_XINIT_RUN_STAGE_RECORD_PERMITTED:
			XinitRecordPermitted = XTRUE;
			stat = FSM_Input (XinitFsm, E_XINIT_INPUT_48_RECORD_PERMITTED);
			XERR_OK_GO (stat);
			break;
		default:
			stat = XSTATUS_PARAM_ERROR;
			XDEBUG_ASSERT_ZERO("Called with stage not supported yet.\n");
			break;
	}
	if (stat == XSTATUS_OK)
	{
		Xinit48LastRunStage = run_stage;
	}

	XDEBUG_EXIT_POINT;

	/* unlock xinit module */
	if (lock_stat == XSTATUS_OK) {
		XinitFsmUnlock();
	}

	XDEBUG_EAPIEXIT_1(0u, "stat: %d", stat );
	return stat;
}

/*===========================================================================*/
XSTATUS XINIT_GetTimeout(_out_	XDURATION *pTimeout	/* \XRPC OUT */ )
{
	XDEBUG_DEFINE_FUNC(XINIT_GetTimeout)

	XSTATUS stat = XSTATUS_OK;
	XSTATUS data_lock_stat = XSTATUS_ERROR;
	XUSHORT internal_state = E_XINIT_INT_ST_NONE; /* internal FSM state */

	XDEBUG_APIENTER_0(0u, "[-]");

	stat = FSM_GetState(XinitFsm, &internal_state);
	XERR_OK_GO (stat);

	/* lock xinit data */
	data_lock_stat = XinitDataLock();
	XERR_OK_GO (data_lock_stat);

	if (internal_state == E_XINIT_INT_ST_HIGH_LEVEL_RECOVERY) {
		*pTimeout = XINIT_UNLIMITED_TIMEOUT;
	} else if (XINIT_MAX_INIT_TIME >= XinitElapsedInitDuration) {
			*pTimeout = XINIT_MAX_INIT_TIME - XinitElapsedInitDuration;
	} else {
		*pTimeout = 0;
	}

	XDEBUG_EXIT_POINT;

	/* unlock xinit data */
	if (data_lock_stat == XSTATUS_OK) {
		XinitDataUnlock();
	}

	XDEBUG_APIEXIT_2(0u, "stat: %d, *pTimeout(_out_): %d", stat, *pTimeout);
	return stat;
}

/*===========================================================================*/
XSTATUS XINIT_SetTimeElapsed(	XDURATION elapsed_duration	/* \XRPC OUT */ )
{
	XDEBUG_DEFINE_FUNC(XINIT_SetTimeElapsed)

	XSTATUS stat = XSTATUS_OK;
	XSTATUS lock_stat = XSTATUS_ERROR;

	XDEBUG_APIENTER_1(0u, "elapsed_duration: %d", elapsed_duration);

	/* lock xinit module */
	lock_stat = XinitDataLock();
	XERR_OK_GO (lock_stat);

	XinitElapsedInitDuration += elapsed_duration;

	XDEBUG_EXIT_POINT;
	/* unlock xinit module */
	if (lock_stat == XSTATUS_OK) {
		XinitDataUnlock();
	}

	XDEBUG_LOW_REPORT_1(0u, ": finished. XinitElapsedInitDuration = %d",
								XinitElapsedInitDuration );

	XDEBUG_APIEXIT_1(0u, "stat: %d", stat);
	return stat;
}

/*===========================================================================*/
XSTATUS XINIT_RegisterStateNotifyFunc(_in_ XINIT_STATE_NOTIFY_FUNC notify_func, _in_ XULONG user_data )
{
	XDEBUG_DEFINE_FUNC(XINIT_RegisterStateNotifyFunc)

	XSTATUS lock_stat = XSTATUS_ERROR;

	XDEBUG_EAPIENTER_2(0u, "notify_func(callback-addr): 0x%x, user_data: 0x%x", notify_func, user_data);

	/* lock xinit module */
	lock_stat = XinitDataLock();
	XERR_OK_GO (lock_stat);

#ifdef DEBUG
	XinitCallbackFunction = notify_func;
	XinitCallbackUserData = user_data;
#endif

	XDEBUG_EXIT_POINT;
	/* unlock xinit module */
	if (lock_stat == XSTATUS_OK) {
		XinitDataUnlock();
	}

	XDEBUG_EAPIEXIT_0(0u, "stat: XSTATUS_OK" );
	return XSTATUS_OK;
}

/*===========================================================================*/
XSTATUS XINIT_RegisterEventNotifyFunc(_in_ XINIT_EVENT_NOTIFY_FUNC notify_func, _in_ XULONG user_data ) 
{
	XDEBUG_DEFINE_FUNC(XINIT_RegisterEventNotifyFunc)

	XSTATUS lock_stat = XSTATUS_ERROR;

	XDEBUG_EAPIENTER_2(0u, "notify_func(callback-addr): 0x%x, user_data: 0x%x", notify_func, user_data);

	/* lock xinit module */
	lock_stat = XinitDataLock();
	XERR_OK_GO (lock_stat);

	XinitEventCallbackFunction = notify_func;
	XinitEventCallbackUserData = user_data;

	XDEBUG_EXIT_POINT;
	/* unlock xinit module */
	if (lock_stat == XSTATUS_OK) {
		XinitDataUnlock();
	}

	XDEBUG_EAPIEXIT_0(0u, "stat: XSTATUS_OK" );
	return XSTATUS_OK;
}

/*===========================================================================*/
XSTATUS XINIT_RegisterRecoveryNotifyFunc(_in_ XINIT_RECOVERY_STATUS_NOTIFY_FUNC notify_func, _in_ XULONG user_data )
{
	XDEBUG_DEFINE_FUNC(XINIT_RegisterRecoveryNotifyFunc)

	XSTATUS lock_stat = XSTATUS_ERROR;
	
	XDEBUG_EAPIENTER_2(0u, "notify_func(callback-addr): 0x%x, user_data: 0x%x", notify_func, user_data);
	/* lock xinit module */
	lock_stat = XinitDataLock();
	XERR_OK_GO (lock_stat);

	XinitRecoveryCallbackFunction = notify_func;
	XinitRecoveryCallbackUserData = user_data;

	XDEBUG_EXIT_POINT;
	/* unlock xinit module */
	if (lock_stat == XSTATUS_OK) {
		XinitDataUnlock();
	}

	XDEBUG_EAPIEXIT_0(0u, "stat: XSTATUS_OK" );
	return XSTATUS_OK;
}

/*===========================================================================*/
XSTATUS XINIT_GetState(_out_ XINIT_STATE *pState /* XRPC OUT */   )
{
	XDEBUG_DEFINE_FUNC(XINIT_GetState)

	XSTATUS stat = XSTATUS_OK;
	XSTATUS lock_stat = XSTATUS_ERROR;
	XUSHORT internal_state = E_XINIT_INT_ST_NONE; /* internal FSM state */

	XDEBUG_EAPIENTER_0(0u, "[-]");

	/* lock xinit module */
	lock_stat = XinitFsmLock();
	XERR_OK_GO (lock_stat);

	stat = FSM_GetState(XinitFsm, &internal_state);
	XERR_OK_GO (stat);

	switch (internal_state) {
		case E_XINIT_INT_ST_NONE:
			*pState = E_XINIT_STATE_NONE;
			break;
		case E_XINIT_INT_ST_LOW_INIT:
		case E_XINIT_INT_ST_HIGH_INIT:
		case E_XINIT_INT_ST_PVR_INIT:
			*pState = E_XINIT_STATE_INITIALIZING;
			break;
		case E_XINIT_INT_ST_PVR_INITIALIZED:
		case E_XINIT_INT_ST_TIME_ARRIVED:
		case E_XINIT_INT_ST_SI_INFO_ARRIVED:
			*pState = E_XINIT_STATE_INITIALIZED;
			break;
		case E_XINIT_INT_ST_PVR_MODE:
			*pState = E_XINIT_STATE_PVR_MODE;
			break;
		case E_XINIT_INT_ST_NON_PVR_MODE:
			*pState = E_XINIT_STATE_NON_PVR_MODE;
			break;
		case E_XINIT_INT_ST_RECOVERY_FAILED:
			*pState = E_XINIT_STATE_RECOVERY_FAILED;
			break;
 		case E_XINIT_INT_ST_LOW_LEVEL_RECOVERY:
 		case E_XINIT_INT_ST_HIGH_LEVEL_RECOVERY:
			*pState = E_XINIT_STATE_DATA_RECOVERY;
			break;
 		case E_XINIT_INT_ST_REBOOT_REQUEST:
			*pState = E_XINIT_STATE_REBOOT_REQUEST;
			break;
		default:
			XDEBUG_ASSERT_ZERO ("Unknown state");
			*pState = E_XINIT_STATE_NONE;
			break;
	}

	XDEBUG_EXIT_POINT;
	/* unlock xinit module */
	if (lock_stat == XSTATUS_OK) {
		XinitFsmUnlock();
	}

	XDEBUG_EAPIEXIT_2(0u, "stat: %d, *pState(_out_): %d", stat, *pState );
	return stat;
}

/*----------------------------------------------------------------------------*/
/** @brief Initializes XINIT module.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PRVFUNC XSTATUS XinitInit (void)
/*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XinitInit)
	XSTATUS		stat = XSTATUS_OK;
  	FSM_INIT	fsm_init; /* FSM initialization structure */
	XULONG 		task_handle = 0; /* temporary storage for task handle until it is ready */
	static XBOOL is_initialized = XFALSE; /* Whether XINIT module was initialized */

	/* If already initialized - go to exit point */
	XERR_CHECK_RAISE_S((is_initialized == XFALSE), stat, XINIT_ERR_ALREADY_INITIALIZED);
	is_initialized = XTRUE;

	XinitBasicInitActions();

	/* create the finite state machine */
  	memset( &fsm_init, 0, sizeof(FSM_INIT) );

  	fsm_init.num_entries  = XELEMENTS(XinitEntries);
  	fsm_init.entries      = XinitEntries;
  	fsm_init.data		  = XNULL;

	/* name for TRACE. max 19 chars! see init.name declaration */
	sprintf ((char *)fsm_init.name, "XINIT");

  	XinitFsm = FSM_Init( &fsm_init );

	if (XinitFsm == 0) {
		XERR_RAISE(stat, XSTATUS_ERROR);
	}
    stat = X_NDS_OS_CreateSemaphore ( &XinitFsmSem, 1 );
	XERR_OK_GO (stat);
    stat = X_NDS_OS_CreateSemaphore ( &XinitDataSem, 1 );
	XERR_OK_GO (stat);

	/* create recovery task */
    stat = X_NDS_OS_CreateProcess ("XINIT_TASK",
                                 XinitTaskMain,
                                 X_NDS_OS_PRIORITY_81 /*NDS_OS_PRIORITY_15*/,
                                 XINIT_TASK_STACK_SIZE,
                                 XINIT_TASK_QUEUE_SIZE, /* No Of items in Q */
                                 sizeof (XMSG), /* Size of Item */
                                 &task_handle);
	if (stat != X_NDS_OS_STATUS_OK) {
		XERR_RAISE (stat, XSTATUS_ERROR);
	}

	XinitTaskHandle = task_handle;
	stat = XINIT_RegisterStateNotifyFunc (XinitDummyCallback, 1234);
	XERR_OK_GO (stat);

	XDEBUG_EXIT_POINT;
	/* ignore already initialized status */
	if (stat == XINIT_ERR_ALREADY_INITIALIZED) {
		stat = XSTATUS_OK;
	}
	XDEBUG_LOW_REPORT_1(0u, ": finished. stat = 0x%x",stat );
	return stat;

}

/*----------------------------------------------------------------------------*/
/** @brief Terminates XINIT module.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PRVFUNC XSTATUS XinitTerm (void)
/*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XinitTerm)
	XSTATUS		stat = XSTATUS_OK;

	/* clear xinit FSM */
	if (XinitFsm != 0) {
		FSM_Term (XinitFsm);
		XinitFsm = 0;
	}

	XDEBUG_LOW_REPORT_1(0u, ": finished. stat = 0x%x", stat );
	return stat;
}

/*----------------------------------------------------------------------------*/
/** @brief Lock XINIT FSM data.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PRVFUNC XSTATUS XinitFsmLock (void)
/*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XinitFsmLock)
	XSTATUS		stat = XSTATUS_OK;


    stat = X_NDS_OS_RequestSemaphore(XinitFsmSem);

	return stat;
}

/*----------------------------------------------------------------------------*/
/** @brief Unlock XINIT FSM data.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PRVFUNC XSTATUS XinitFsmUnlock (void)
/*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XinitFsmUnlock)
	XSTATUS		stat = XSTATUS_OK;

    stat = X_NDS_OS_ReleaseSemaphore(XinitFsmSem);

	return stat;
}

/*----------------------------------------------------------------------------*/
/** @brief Lock XINIT global data.
 !!! MUST NOT lock the FSM lock within that lock !!!!
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PRVFUNC XSTATUS XinitDataLock (void)
/*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XinitDataLock)
	XSTATUS		stat = XSTATUS_OK;

    stat = X_NDS_OS_RequestSemaphore(XinitDataSem);

	return stat;
}

/*----------------------------------------------------------------------------*/
/** @brief Unlock XINIT global data.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PRVFUNC XSTATUS XinitDataUnlock (void)
/*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XinitDataUnlock)
	XSTATUS		stat = XSTATUS_OK;

    stat = X_NDS_OS_ReleaseSemaphore(XinitDataSem);

	return stat;
}

/*----------------------------------------------------------------------------*/
/** @brief XINIT recovery task main function.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PRVFUNC void XinitTaskMain (void *pReserved)
/*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XinitTaskMain)
	XSTATUS		stat = XSTATUS_OK;
	int 		task_stat = X_NDS_OS_STATUS_OK;
	XMSG		msg;

	UNUSED_ARG(stat)

	/* Wait till the task is ready */
    while (XinitTaskHandle == 0)
    {
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/2);
	}
    /* This is the task's main message loop */
    while ( XTRUE )
	{
        /* Get a message from the queue */
        task_stat = X_NDS_OS_Get_MessageEx(XinitTaskHandle, (void *)&msg, sizeof(XMSG));
		XERR_OK_AB (task_stat);
   		XDEBUG_LOW_REPORT_1(0u, "message received type = %d", msg.type );

		/* perform work according to message */
		switch (msg.type) {
			case E_XINIT_TASK_MSG_START_LOW_RECOVERY:
				stat = XinitDoLowRecovery();
				break;
			case E_XINIT_TASK_MSG_START_HIGH_RECOVERY:
				stat = XinitDoHighRecovery();
				break;
			default:
				XDEBUG_ASSERT_ZERO ("Unknown msg type");
				break;
		}

	}
	XDEBUG_EXIT_POINT;
	
	return;
}

/*----------------------------------------------------------------------------*/
/** @brief Send message to xinit internal task.
	@param[in] msg_type Type of message to send.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PRVFUNC XSTATUS XinitPostTaskMsg (XINIT_TASK_MSG msg_type)
/*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XinitPostTaskMsg)
	XSTATUS stat = XSTATUS_OK;
	int task_stat =  X_NDS_OS_STATUS_FAIL;
	XMSG msg;

	msg.type = msg_type;
	task_stat = X_NDS_OS_Send_MessageEx (XinitTaskHandle, (void *)&msg, sizeof(XMSG));
	if (task_stat != X_NDS_OS_STATUS_OK) {
		XERR_RAISE (stat, XSTATUS_ERROR);
	}
	XDEBUG_EXIT_POINT;
	return stat;
}
/*----------------------------------------------------------------------------*/
/** @brief Performs low level recovery.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PRVFUNC XSTATUS XinitDoLowRecovery (void)
/*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XinitDoLowRecovery)
	XSTATUS stat = XSTATUS_OK;
	XSTATUS lock_stat = XSTATUS_ERROR;

	XUTIL_SetInitStep(XTV_STEP_LOW_RECOVERY);
	/* perform FS recovery */
	stat = XinitDoFSRecovery();
	XERR_OK_GO (stat);
#ifdef XTVSER_CONFIG_MW_OPENTV
	/* perform OTV wrapper recovery */
	stat = XinitDoOtvWrapperRecovery();
	XERR_OK_GO (stat);
#endif /* XTVSER_CONFIG_MW_OPENTV */

	XDEBUG_EXIT_POINT;
	 /* lock xinit module */
	lock_stat = XinitFsmLock();
	XERR_OK_GO (lock_stat);
	
	/* send notification according to returned status */
	if (stat == XSTATUS_OK) {
		stat = FSM_Input (XinitFsm, E_XINIT_INPUT_LOW_RECOVERY_SUCCEEDED);
	} else {
		XUTIL_SetFatalErrorInfo (stat, (XUCHAR *) "Low recovery failed" );
		FSM_Input (XinitFsm, E_XINIT_INPUT_RECOVERY_FAILED);
		if (XinitRecoveryCallbackFunction != XNULL) {
			XDEBUG_EXTBEFORE_1(0u,"recovery-status: E_XINIT_NOTIFY_RECOVERY_FAILED, user-data: %d", XinitRecoveryCallbackUserData);
			stat = XinitRecoveryCallbackFunction (E_XINIT_NOTIFY_RECOVERY_FAILED, XinitRecoveryCallbackUserData);
			XDEBUG_EXTAFTER_1(0u, "stat: %d", stat);
		}

	}
	/* unlock xinit module */
	if (lock_stat == XSTATUS_OK) {
		XinitFsmUnlock();
	}
	XDEBUG_LOW_REPORT_1(0u, ": finished. stat = 0x%x", stat );
	return stat;
}

/*----------------------------------------------------------------------------*/
/** @brief Performs high level recovery.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PRVFUNC XSTATUS XinitDoHighRecovery (void)
/*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XinitDoHighRecovery)
	XSTATUS stat = XSTATUS_OK;
	XSTATUS lock_stat = XSTATUS_ERROR;

	XUTIL_SetInitStep(XTV_STEP_HIGH_RECOVERY);
	/* Call DB to do recovery */
	stat = XDB_CheckDbs();
	
	/* lock xinit module */
	lock_stat = XinitFsmLock();
	XERR_OK_GO (lock_stat);
	
	if (stat == XSTATUS_OK) {
		stat = FSM_Input (XinitFsm, E_XINIT_INPUT_HIGH_RECOVERY_SUCCEEDED);
		if (XinitRecoveryCallbackFunction != XNULL) {
			XDEBUG_EXTBEFORE_1(0u,"recovery-status: E_XINIT_NOTIFY_RECOVERY_PASSED, user-data: %d", XinitRecoveryCallbackUserData);
			stat = XinitRecoveryCallbackFunction (E_XINIT_NOTIFY_RECOVERY_PASSED, XinitRecoveryCallbackUserData);
			XDEBUG_EXTAFTER_1(0u, "stat: %d", stat);
		}
		XERR_OK_GO (stat);
	} else {
		XUTIL_SetFatalErrorInfo (stat, (XUCHAR *) "High recovery failed");
		stat = FSM_Input (XinitFsm, E_XINIT_INPUT_RECOVERY_FAILED);
		if (XinitRecoveryCallbackFunction != XNULL) {
			XDEBUG_EXTBEFORE_1(0u,"recovery-status: E_XINIT_NOTIFY_RECOVERY_FAILED, user-data: %d", XinitRecoveryCallbackUserData);
			stat = XinitRecoveryCallbackFunction (E_XINIT_NOTIFY_RECOVERY_FAILED, XinitRecoveryCallbackUserData);
			XDEBUG_EXTAFTER_1(0u, "stat: %d", stat);
		}
		XERR_OK_GO (stat);
	}

	XDEBUG_EXIT_POINT;
	 
	/* unlock xinit module */
	if (lock_stat == XSTATUS_OK) {
		XinitFsmUnlock();
	}

	XDEBUG_LOW_REPORT_1(0u, ": finished. stat = 0x%x", stat );
	return stat;
}

/*----------------------------------------------------------------------------*/
/** @brief Performs file system recovery.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PRVFUNC XSTATUS XinitDoFSRecovery (void)
/*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XinitDoFSRecovery)
	XSTATUS stat = XSTATUS_OK;
	XTVFS_STATE fs_state = XTVFS_STATE_UNDEF;
	XFS_CHECK_RESULT fs_check_result = XFS_CHECK_OK;

	/* check FS state */
	stat = XTVFS_GetState("A:", &fs_state);
	XERR_OK_GO (stat);

	switch (fs_state) {
		case XTVFS_STATE_INIT_TIMED_OUT:
			stat = XTVFS_CheckFileSystem("A:", XFS_CHECK_MODE_FIX, &fs_check_result);
			XERR_OK_GO (stat);
			/* if fix worked then restart the XTVFS */
			if (fs_check_result == XFS_CHECK_OK) {
				stat = XTVFS_Init();
				XERR_OK_GO (stat);
			} else {
				XERR_RAISE (stat, XSTATUS_ERROR);
			}
			break;
		case XTVFS_STATE_WORKING:
			/* nothing to do */
			break;
		default:
			XERR_RAISE (stat, XSTATUS_ERROR);
	}

	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_1(0u, ": finished. stat = 0x%x", stat );
	return stat;
}

#ifdef XTVSER_CONFIG_MW_OPENTV
/*----------------------------------------------------------------------------*/
/** @brief Performs OTV wrapper recovery.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PRVFUNC XSTATUS XinitDoOtvWrapperRecovery (void)
/*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XinitDoOtvWrapperRecovery)
	XSTATUS stat = XSTATUS_OK;
	OTVW_STATE otvw_state = OTVW_STATE_UNDEF;
	XFS_CHECK_RESULT fs_check_result = XFS_CHECK_OK;
	int otv_res = 0;

	UNUSED_ARG(stat)
	UNUSED_ARG(fs_check_result)

	otv_res = OTVW_GetState (0, &otvw_state);
	if (otv_res != 0) {
		XERR_RAISE (stat, XSTATUS_ERROR);
	}

	/* check  OTV wrapper  state */
	switch (otvw_state) {
		case OTVW_STATE_INIT_NOT_INITIALISED:
		case OTVW_STATE_INIT_TIMED_OUT:
			stat = OTVW_TryRecover(0);
			XERR_OK_GO (stat);
			break;
		case OTVW_STATE_WORKING:
			/* nothing to do */
			break;
		default:
			XERR_RAISE (stat, XSTATUS_ERROR);
	}


	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_1(0u, ": finished. stat = 0x%x", stat );
	return stat;
}
#endif /* XTVSER_CONFIG_MW_OPENTV */

/*----------------------------------------------------------------------------*/
/** @brief Notifies external clients that state had changed.
	@param[in] new_state New init state.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PRVFUNC XSTATUS XinitNotifyStateChanged (XINIT_STATE new_state)
/*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XinitNotifyStateChanged)
	XSTATUS stat = XSTATUS_OK;
	XSTATUS lock_stat = XSTATUS_ERROR;

	/* lock xinit data */
	lock_stat = XinitDataLock();
	XERR_OK_GO (lock_stat);

	if (XinitCallbackFunction != XNULL) {
		XDEBUG_EXTBEFORE_2(0u,"new-state: %d, user-data: %d", new_state, XinitCallbackUserData);
		stat = XinitCallbackFunction (new_state, XinitCallbackUserData);
		XDEBUG_EXTAFTER_1(0u, "stat: %d", stat);
	}

	XDEBUG_EXIT_POINT;

	/* unlock xinit data */
	if (lock_stat == XSTATUS_OK) {
		XinitDataUnlock();
	}

	XDEBUG_LOW_REPORT_2(0u, ": finished. new_state = %d, stat = 0x%x", new_state, stat );
	return stat;
}

/*----------------------------------------------------------------------------*/
/** @brief Notifies external clients that state had changed.
	@param[in] new_state New init state.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PRVFUNC XSTATUS XinitNotifyEvent (XINIT_EVENT new_event)
/*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XinitNotifyEvent)
	XSTATUS stat = XSTATUS_OK;
	XSTATUS lock_stat = XSTATUS_ERROR;

	/* lock xinit data */
	lock_stat = XinitDataLock();
	XERR_OK_GO (lock_stat);

	if (XinitEventCallbackFunction != XNULL) {
		XDEBUG_EXTBEFORE_2(0u,"new-event: %d, user-data: %d", new_event, XinitEventCallbackUserData);
		stat = XinitEventCallbackFunction (new_event, XinitEventCallbackUserData);
		XDEBUG_EXTAFTER_1(0u, "stat: %d", stat);
	}

	XDEBUG_EXIT_POINT;

	/* unlock xinit data */
	if (lock_stat == XSTATUS_OK) {
		XinitDataUnlock();
	}

	XDEBUG_LOW_REPORT_2(0u, ": finished. new_event = %d, stat = 0x%x", new_event, stat );
	return stat;
}

/*----------------------------------------------------------------------------*/
/** @brief Performs actions done on entry to low init state.
    @param[in,out] pReserved  Reserved for future use.
*/
PRVFUNC void XinitLowInitEntryAction(_in_out_ void *pReserved)
/*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XinitLowInitEntryAction)

	XSTATUS stat = XSTATUS_OK;
        UNUSED_ARG(stat)
	stat = XinitNotifyStateChanged (E_XINIT_STATE_INITIALIZING);
	stat = XSTATUS_OK; /* ignore return status */

#ifdef XTVSER_CONFIG_MW_NDS_CORE
	stat = XTVMA_Init();
	XERR_OK_GO (stat);
#endif /* XTVSER_CONFIG_MW_NDS_CORE */

#ifdef XTVSER_CONFIG_MS_ON
	stat = MS_Init();
	XERR_OK_GO (stat);
#endif /* XTVSER_CONFIG_MS_ON */

#if defined XTVSER_CONFIG_MW_NDS_CORE || defined XTVSER_CONFIG_MS_ON
	XDEBUG_EXIT_POINT;
#endif
	XDEBUG_LOW_REPORT_1(0u, ": finished. stat = 0x%x",stat );
	return;
}

/*----------------------------------------------------------------------------*/
/** @brief Performs actions done on entry to high init state.
    @param[in,out] pReserved  Reserved for future use.
*/
PRVFUNC void XinitHighInitEntryAction(_in_out_ void *pReserved)
/*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XinitHighInitEntryAction)

	XSTATUS stat = XSTATUS_OK;
	XSTATUS data_lock_stat = XSTATUS_ERROR;
	XDURATION fs_startup_time = 0; /* time of XTVFS initialization */
	XTVFS_STATE fs_state = XTVFS_STATE_UNDEF;
#ifdef XTVSER_CONFIG_MW_OPENTV
	OTVW_STATE otvw_state = OTVW_STATE_UNDEF;
	int otv_res = 0;
#endif /*XTVSER_CONFIG_MW_OPENTV  */

	XBOOL bDevicesReady = XFALSE;
	XDEVMAN_LOGICAL_DEVICE_HANDLE internalDeviceHandle = XDEVMAN_ILLEGAL_HANDLE; 
	XDEVMAN_LOGICAL_DEVICE_HANDLE flashDeviceHandle = XDEVMAN_ILLEGAL_HANDLE;
	XDEVMAN_LOGICAL_DEVICE_HANDLE xdbDeviceHandle = XDEVMAN_ILLEGAL_HANDLE;

	stat = XinitNotifyStateChanged (E_XINIT_STATE_INITIALIZING);
	stat = XSTATUS_OK; /* ignore return status */

	/* lock xinit data */
	data_lock_stat = XinitDataLock();
	XERR_OK_GO (data_lock_stat);

	fs_startup_time = XTVFS_GetXtvfsInitDuration("A:");
	XinitElapsedInitDuration += fs_startup_time;

#ifdef XTVSER_CONFIG_MW_OPENTV
	fs_startup_time = OTVW_GetOtvwInitDuration(0);
	XinitElapsedInitDuration += fs_startup_time;
#endif /* XTVSER_CONFIG_MW_OPENTV */

	/* unlock xinit data */
	if (data_lock_stat == XSTATUS_OK) {
		XinitDataUnlock();
	}

	bDevicesReady = XInitWaitForNeededDevices(&internalDeviceHandle, &flashDeviceHandle);

	if (!bDevicesReady) {
		/* Internal/Flash devices are not ready. Init digibox mode. */
		XDEBUG_WARNING_0(0u, "Fatal error occured: devices are not ready. start digibox mode.");
		FSM_Input (XinitFsm, E_XINIT_INPUT_PERSISTENT_FATAL_ERROR);
		XERR_GO(0);
	}	

	XUTIL_SetInCriticalState(XTRUE);

#ifdef XTVSER_CONFIG_XRIPC_ON
	stat = XRIPCS3W_Init();
	XDEBUG_ASSERT(stat == XSTATUS_OK);

	stat = XRIPC_Init();
	XDEBUG_ASSERT(stat == XSTATUS_OK);

	stat = XRIPC_MODULES_Init();
	XDEBUG_ASSERT(stat == XSTATUS_OK);
#endif

	stat = XDB_Init();				/* NEW DB */
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XDB_Init failed");
	}
	if (stat == X_OK) {
		/* In SHREK2 - XDB uses Flash for primary db. In other project - XDB uses internal disk */
		if (flashDeviceHandle != XDEVMAN_ILLEGAL_HANDLE) {
			xdbDeviceHandle = flashDeviceHandle;
			XDEBUG_LOW_REPORT_1(0u, "XDB uses Flash as primary device. device-handle=0x%x", flashDeviceHandle);
		}
		else {
			xdbDeviceHandle = internalDeviceHandle;
			XDEBUG_LOW_REPORT_1(0u, "XDB uses internal-disk as primary device. device-handle=0x%x", internalDeviceHandle);
		}
		stat = XDB_UseDevice(xdbDeviceHandle, XDB_DEVICE_PRIMARY);
		XDEBUG_ASSERT(stat == XSTATUS_OK);
		if(stat != X_OK)
		{
			XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XDB_UseDevice(xdbDeviceHandle, XDB_DEVICE_PRIMARY) failed");
		}
		stat = XDB_UseDevice(internalDeviceHandle, XDB_DEVICE_BACKUP);
		XDEBUG_ASSERT(stat == XSTATUS_OK);
		if(stat != X_OK)
		{
			XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XDB_UseDevice(InternalDeviceHandle, XDB_DEVICE_BACKUP) failed");
		}
		stat = XDB_UseDevice(internalDeviceHandle, XDB_DEVICE_ROLLBACK);
		XDEBUG_ASSERT(stat == XSTATUS_OK);
		if(stat != X_OK)
		{
			XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XDB_UseDevice(InternalDeviceHandle, XDB_DEVICE_ROLLBACK) failed");
		}
		stat = XDB_UseDevice(internalDeviceHandle, XDB_DEVICE_TEMP);
		XDEBUG_ASSERT(stat == XSTATUS_OK);
		if(stat != X_OK)
		{
			XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XDB_UseDevice(InternalDeviceHandle, XDB_DEVICE_TEMP) failed");
		}
	}
	XUTIL_SetInitStep(XTV_STEP_XDB_INITIALIZED);

	XUTIL_SetInCriticalState(XFALSE);

	XDEBUG_LOW_REPORT_0(0u, "finished Initialization");

	/* make decisions based on XTVFS state */
	stat = XTVFS_GetState("A:", &fs_state);
	if (stat != XSTATUS_OK) {
		fs_state = XTVFS_STATE_UNDEF;
	}
	switch (fs_state) {
		case XTVFS_STATE_WORKING:
#ifdef XTVSER_CONFIG_MW_OPENTV
			otv_res = OTVW_GetState (0, &otvw_state);
			if (otv_res != 0) {
				otvw_state = OTVW_STATE_UNDEF;
			}
			switch ( otvw_state ) {
				case OTVW_STATE_WORKING:
 					FSM_Input (XinitFsm, E_XINIT_INPUT_HIGH_INIT_ENDED);
					break;
				case OTVW_STATE_INIT_TIMED_OUT:
   					FSM_Input (XinitFsm, E_XINIT_INPUT_LOW_RECOVERY_NEEDED);
					break;
				case OTVW_STATE_INIT_FAILED:
					/* CQ56995 - Falal error with XSTATUS ERROR (no module name) to remove*/
					/* XUTIL_SetFatalErrorInfo (XSTATUS_ERROR, (XUCHAR *) "XTVFS failed to init" ); */
					XDEBUG_WARNING_0( 0u, "Fatal error occured: XTVFS failed to init");
					FSM_Input (XinitFsm, E_XINIT_INPUT_PERSISTENT_FATAL_ERROR);
					break;
				default:
					XDEBUG_ASSERT_ZERO ("Unexpected OTV wrapper state");
					FSM_Input (XinitFsm, E_XINIT_INPUT_PERSISTENT_FATAL_ERROR);
					break;
			}
#else  /* XTVSER_CONFIG_MW_OPENTV */
 			FSM_Input (XinitFsm, E_XINIT_INPUT_HIGH_INIT_ENDED);
#endif  /* XTVSER_CONFIG_MW_OPENTV */
			break;
		case XTVFS_STATE_INIT_TIMED_OUT:
			FSM_Input (XinitFsm, E_XINIT_INPUT_LOW_RECOVERY_NEEDED);
			break;
		case XTVFS_STATE_INIT_FAILED:
			FSM_Input (XinitFsm, E_XINIT_INPUT_PERSISTENT_FATAL_ERROR);
			break;
		default:
			XDEBUG_ASSERT_ZERO ("Unexpected FS state");
			FSM_Input (XinitFsm, E_XINIT_INPUT_PERSISTENT_FATAL_ERROR);
			break;
	}

	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_1(0u, ": finished. stat = 0x%x",stat );
	return;
}

/*----------------------------------------------------------------------------*/
/** @brief Performs actions done on entry to PVR init state.
    @param[in,out] pReserved  Reserved for future use.
*/
PRVFUNC void XinitPvrInitEntryAction(_in_out_ void *pReserved)
/*----------------------------------------------------------------------------*/
{
	/* SARA: I tried to keep existing init functionality but I think this code can be improved once there is more time. */
	XDEBUG_DEFINE_FUNC(XinitPvrInitEntryAction)

	XSTATUS stat = XSTATUS_OK;
	XBOOL is_db_timeout = XFALSE; /* whether init failed because of DB timeout */

	XinitPvrInitActions (&is_db_timeout);
   	if (is_db_timeout == XTRUE) {
		FSM_Input (XinitFsm, E_XINIT_INPUT_HIGH_RECOVERY_NEEDED);
	} else {
		stat = XUTIL_GetFatalError();
		if (stat == X_OK) {
			FSM_Input (XinitFsm, E_XINIT_INPUT_PVR_INIT_ENDED);
		} else {
			FSM_Input (XinitFsm, E_XINIT_INPUT_PERSISTENT_FATAL_ERROR);
		}
	}

	XDEBUG_LOW_REPORT_1(0u, ": finished. stat = 0x%x",stat );
	return;
}

/*----------------------------------------------------------------------------*/
/** @brief Performs actions done on entry to PVR init state.
    @param[in,out] pReserved  Reserved for future use.
*/
PRVFUNC void XinitInitEntryAction(_in_out_ void *pReserved)
/*----------------------------------------------------------------------------*/
{
	/* SARA: I tried to keep existing init functionality but I think this code can be improved once there is more time. */
	XDEBUG_DEFINE_FUNC(XinitInitEntryAction)

	XSTATUS stat = XSTATUS_OK;
	UNUSED_ARG(stat)

	stat = XinitNotifyStateChanged (E_XINIT_STATE_INITIALIZED);

	if (XinitTimeAvailable == XTRUE) {
		FSM_Input (XinitFsm, E_XINIT_INPUT_48_TIME_ARRIVED);
	}

	XDEBUG_LOW_REPORT_1(0u, ": finished. stat = 0x%x",stat );
	return;
}

/*----------------------------------------------------------------------------*/
/** @brief Performs actions done on entry to time arrived state.
    @param[in,out] pReserved  Reserved for future use.
*/
PRVFUNC void XinitTimeArrivedEntryAction(_in_out_ void *pReserved)
/*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XinitTimeArrivedEntryAction)

	XSTATUS stat = XSTATUS_OK;

	UNUSED_ARG(stat)

	XDEBUG_LOW_REPORT_0(0u, "Start Initialization");

#ifdef XTVSER_CONFIG_PSC_ON
	XINIT_XTV_TimeArrived ();
#endif
#ifdef XTVSER_CONFIG_XPUSH_ON
    XPUSHSEQ_TimeArrived();
#endif /* XTVSER_CONFIG_XPUSH_ON */

	XDEBUG_LOW_REPORT_0(0u, "finished Initialization");

	/* Also notify external client that time is now available */
	stat = XinitNotifyEvent(E_XINIT_EVENT_TIME_AVAILABLE);

	if (XinitSiInfoAvailable == XTRUE) {
		FSM_Input (XinitFsm, E_XINIT_INPUT_48_SI_INFO_ARRIVED);
	}

	return;
}

/*----------------------------------------------------------------------------*/
/** @brief Performs actions done on entry to SI information arrived state.
    @param[in,out] pReserved  Reserved for future use.
*/
PRVFUNC void XinitSiInfoArrivedEntryAction(_in_out_ void *pReserved)
/*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XinitSiInfoArrivedEntryAction)

	XSTATUS stat = XSTATUS_OK;

	UNUSED_ARG(stat)

	XDEBUG_LOW_REPORT_0(0u, "Start Initialization");

#ifdef XTVSER_CONFIG_PSC_ON
	XINIT_TuneInfoArrived();
#endif

#ifdef XTVSER_CONFIG_PDM_ON
	PDM_SVLReady();
#endif /*XTVSER_CONFIG_PDM_ON*/

#ifdef XTVSER_CONFIG_BGTASK_ON
	BGTASK_Run();
#endif /* XTVSER_CONFIG_BGTASK_ON */

	RCM_MW_Tuned();

	XDEBUG_LOW_REPORT_0(0u, "finished Initialization");

	if (XinitRecordPermitted == XTRUE) {
		FSM_Input (XinitFsm, E_XINIT_INPUT_48_RECORD_PERMITTED);
	}
	return;
}
/*----------------------------------------------------------------------------*/
/** @brief Performs actions done on entry to PVR init state.
    @param[in,out] pReserved  Reserved for future use.
*/
PRVFUNC void XinitPvrModeEntryAction(_in_out_ void *pReserved)
/*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XinitPvrModeEntryAction)

	XSTATUS stat = XSTATUS_OK;
	XDEVMAN_LOGICAL_DEVICE_HANDLE existingDisks[XDEVMAN_MAX_DEVICES];
	XUSHORT existingDiskCount;
	int i;

	UNUSED_ARG(stat);

	XDEBUG_LOW_REPORT_0(0u, "Start Initialization");

	stat = XINIT_RecordingAvailable();
	XDEBUG_ASSERT(stat == XSTATUS_OK);

	stat = XinitNotifyStateChanged (E_XINIT_STATE_PVR_MODE);
	stat = XSTATUS_OK; /* ignore return stat */

	/* Reset the initialization timer, to prevent timeout in ongoing background initializations (like DBs initializations in BGTask, etc.) */
	XinitElapsedInitDuration = 0;
	XDEBUG_LOW_REPORT_0(0u, "reset initizalization timer");

	/* release the disks at the end of init process */
	if (DevManClient != XDEVMAN_ILLEGAL_HANDLE) {
		stat = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL,&(existingDisks[0]),&existingDiskCount);

		if (stat == X_OK) {
			for(i = 0; i < existingDiskCount; i++) {
				stat = XDEVMAN_SetDeviceNeed(DevManClient,existingDisks[i],XDEVMAN_DEVICE_NEED_NONE);
			}
		}
	}

	XDEBUG_LOW_REPORT_0(0u, "finished Initialization");

	return;
}

/*----------------------------------------------------------------------------*/
/** @brief Performs actions done on entry to terminate state when system was
			functioning in PVR mode.
    @param[in,out] pReserved  Reserved for future use.
*/
PRVFUNC void XinitPvrTerminateAction(_in_out_ void *pReserved)
/*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XinitPvrTerminateAction)

	XSTATUS stat = XSTATUS_OK;

	UNUSED_ARG(stat)

	stat = XUTIL_XTV_Term();

	stat = XinitNotifyStateChanged (E_XINIT_STATE_TERMINATED);
	stat = XSTATUS_OK; /* ignore return stat */
	return;
}

/*----------------------------------------------------------------------------*/
/** @brief Performs actions done on entry to terminate state when system was
			functioning in non-PVR mode.
    @param[in,out] pReserved  Reserved for future use.
*/
PRVFUNC void XinitNonPvrTerminateAction(_in_out_ void *pReserved)
/*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XinitNonPvrTerminateAction)

	XSTATUS stat = XSTATUS_OK;

	UNUSED_ARG(stat)

	stat = XUTIL_XTV_Term();

	stat = XinitNotifyStateChanged (E_XINIT_STATE_TERMINATED);
	stat = XSTATUS_OK; /* ignore return status */
	return;
}

/*----------------------------------------------------------------------------*/
/** @brief Performs actions done on entry to terminate state when system was
			functioning in reboot requested mode.
    @param[in,out] pReserved  Reserved for future use.
*/
PRVFUNC void XinitRebootRequestTerminateAction(_in_out_ void *pReserved)
/*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XinitRebootRequestTerminateAction)

	XSTATUS stat = XSTATUS_OK;

	UNUSED_ARG(stat)

	stat = XUTIL_XTV_Term();

	stat = XinitNotifyStateChanged (E_XINIT_STATE_TERMINATED);
	stat = XSTATUS_OK; /* ignore return status */
	return;
}

/*----------------------------------------------------------------------------*/
/** @brief Performs actions done on entry to low level recovery state.
    @param[in,out] pReserved  Reserved for future use.
*/
PRVFUNC void XinitLowRecoveryEntryAction(_in_out_ void *pReserved)
/*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XinitLowRecoveryEntryAction)

	XSTATUS stat = XSTATUS_OK;
	XBOOL is_db_timeout = XFALSE; /* whether init failed because of DB timeout */

	UNUSED_ARG(stat)

	/* CQ56995 - Falal error with XSTATUS ERROR (no module name) to remove*/
	/* XUTIL_SetFatalErrorInfo (XSTATUS_ERROR, (XUCHAR *) "starting low recovery" ); */
	XDEBUG_WARNING_0( 0u, "Fatal error occured: Starting low recovery");
	XinitPvrInitActions (&is_db_timeout);
	stat = XinitNotifyStateChanged (E_XINIT_STATE_DATA_RECOVERY);
	stat = XSTATUS_OK; /* ignore return status */

	stat = XinitPostTaskMsg(E_XINIT_TASK_MSG_START_LOW_RECOVERY);

	return;
}

/*----------------------------------------------------------------------------*/
/** @brief Performs actions done on entry to high level recovery state.
    @param[in,out] pReserved  Reserved for future use.
*/
PRVFUNC void XinitHighRecoveryEntryAction(_in_out_ void *pReserved)
/*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XinitHighRecoveryEntryAction)

	XSTATUS stat = XSTATUS_OK;

	UNUSED_ARG(stat)

	stat = XinitNotifyStateChanged (E_XINIT_STATE_DATA_RECOVERY);
	stat = XSTATUS_OK; /* ignore return status */

	stat = XinitPostTaskMsg(E_XINIT_TASK_MSG_START_HIGH_RECOVERY);

	return;
}

/*----------------------------------------------------------------------------*/
/** @brief Performs actions done on entry to reboot requested state.
    @param[in,out] pReserved  Reserved for future use.
*/
PRVFUNC void XinitRebootRequestEntryAction(_in_out_ void *pReserved)
/*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XinitRebootRequestEntryAction)

	XSTATUS stat = XSTATUS_OK;
	XDEVMAN_LOGICAL_DEVICE_HANDLE existingDisks[XDEVMAN_MAX_DEVICES];
	XUSHORT existingDiskCount;
	int i;

	UNUSED_ARG(stat)

	XUTIL_SetInitStep(XTV_STEP_REBOOT_REQUEST);
	/* CQ56995 - Falal error with XSTATUS ERROR (no module name) to remove*/
	/* XUTIL_SetFatalErrorInfo (XSTATUS_ERROR, (XUCHAR *)"Requesting reboot"); */
	XDEBUG_WARNING_0( 0u, "Fatal error occured: Requesting reboot");
	stat = XinitNotifyStateChanged (E_XINIT_STATE_REBOOT_REQUEST);

	/* release the disks at the end of recovery process */
	if (DevManClient != XDEVMAN_ILLEGAL_HANDLE) {
		stat = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL,&(existingDisks[0]),&existingDiskCount);

		if (stat == X_OK) {
			for(i = 0; i < existingDiskCount; i++) {
				stat = XDEVMAN_SetDeviceNeed(DevManClient,existingDisks[i],XDEVMAN_DEVICE_NEED_NONE);
			}
		}
	}

	stat = XSTATUS_OK; /* ignore return status */
	return;
}

/*----------------------------------------------------------------------------*/
/** @brief Performs actions done on entry to non-pvr state.
    @param[in,out] pReserved  Reserved for future use.
*/
PRVFUNC void XinitNonPvrModeEntryAction(_in_out_ void *pReserved)
/*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XinitNonPvrModeEntryAction)

	XSTATUS stat = XSTATUS_OK;
	XBOOL is_db_timeout = XFALSE; /* whether init failed because of DB timeout */
	XDEVMAN_LOGICAL_DEVICE_HANDLE existingDisks[XDEVMAN_MAX_DEVICES];
	XUSHORT existingDiskCount;
	int i;

	UNUSED_ARG(stat)

	/* CQ56995 - Falal error with XSTATUS ERROR (no module name) to remove*/
	/* XUTIL_SetFatalErrorInfo (XSTATUS_ERROR, (XUCHAR *) "entered non-PVR mode" ); */
	XDEBUG_WARNING_0( 0u, "Fatal error occured: Entered non-PVR mode");
	XinitPvrInitActions (&is_db_timeout);
	stat = XinitNotifyStateChanged (E_XINIT_STATE_NON_PVR_MODE);

	/* release the disks at the end of recovery process */
	if (DevManClient != XDEVMAN_ILLEGAL_HANDLE) {
		stat = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL,&(existingDisks[0]),&existingDiskCount);

		if (stat == X_OK) {
			for(i = 0; i < existingDiskCount; i++) {
				stat = XDEVMAN_SetDeviceNeed(DevManClient,existingDisks[i],XDEVMAN_DEVICE_NEED_NONE);
			}
		}
	}

	stat = XSTATUS_OK; /* ignore return status */

	return;
}

/*----------------------------------------------------------------------------*/
/** @brief Performs initialization of basic components.
*/
PRVFUNC void XinitBasicInitActions(void)
/*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XinitBasicInitActions)

	XSTATUS stat = XSTATUS_OK;
	XDEVMAN_POWER_SAVE_MODE ePowerSaveMode;
#ifdef XTVSER_FORMAT_ON
	XBOOL	format_disk = XTRUE;
#else
	XBOOL	format_disk = XFALSE;
#endif  /* XTVSER_FORMAT_ON */

	XDEVMAN_LOGICAL_DEVICE_HANDLE existingDisks[XDEVMAN_MAX_DEVICES];
	XUSHORT existingDiskCount;
	int i;

	XUTIL_SetInCriticalState(XTRUE);

	XDEBUG_LOW_REPORT_0(0u, "Start Initialization");

	XUTIL_SetInitStep(XTV_STEP_NONE);

	stat = X_NDS_OS_Init();
	XDEBUG_ASSERT(stat == X_NDS_OS_STATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"X_NDS_OS_Init failed");
	}

#ifndef XTVSER_CONFIG_PROJECT_SKYIT
	XPSC_DBG_On (1);
#endif /* XTVSER_CONFIG_PROJECT_SKYIT */

	if (format_disk == XTRUE)
	{
		XTVFS_Format("A:");
	}

	stat = ALARM_Init();
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"ALARM_Init failed");
	}
	XUTIL_SetInitStep(XTV_STEP_ALARM_INITIALIZED);

	stat = XmallocInit();
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XmallocInit failed");
	}
	XUTIL_SetInitStep(XTV_STEP_MALLOC_INITIALIZED);

	stat = XDEVMAN_Init();

	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XDEVMAN_Init failed");
	}
	XUTIL_SetInitStep(XTV_STEP_DEVICEMAN_INITIALIZED);

	/* Set the power-save mode for each device and also hold the devices during init process */
	if (stat == X_OK) {
		stat = XDEVMAN_AddDevicesNativeUser ((XCHAR *)"XINIT", E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL,
											 XInitXDevmanCallback, 0, &DevManClient);
		if (stat == X_OK) {

			if ((XBOOL)XTVSER_DEFAULT_DISK_POWER_SAVE_MODE == XTRUE) {
				ePowerSaveMode = E_XDEVMAN_POWER_SAVE_MODE_ON;
			}
			else {
				ePowerSaveMode = E_XDEVMAN_POWER_SAVE_MODE_OFF;
			}

			stat = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL,&(existingDisks[0]),&existingDiskCount);

			if (stat == X_OK) {
				for(i = 0; i < existingDiskCount; i++) {
					stat = XDEVMAN_SetPowerSaveMode(existingDisks[i], ePowerSaveMode);
					stat = XDEVMAN_SetDeviceNeed(DevManClient,existingDisks[i],XDEVMAN_DEVICE_NEED_SHARE);
				}
			}
		}
	}

	/* Has to be after DEVICEMAN_Init() because it depend on it to be ready */
	XDEBUG_Start();
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XDEBUG_Start failed");
	}
	else    
    {
		XDEBUG_REGISTER(XINIT, XTRUE, EXTRA_DEBUG | XDEBUG_BIT_ID(XDEBUG_LEVEL_API), XINIT_VersionString, XDEBUG_UNIT_TEST_NONE);
	}
	XUTIL_SetInitStep(XTV_STEP_DEBUG_STARTED);
	
	XUTIL_SetInCriticalState(XFALSE);
	return;
}
/*----------------------------------------------------------------------------*/
/** @brief Performs initialization actions of PVR run level.
		This is done is a separate function because they need to be run also
		in case of low recovery/ fatal error.
    @param[out] pIsDbTimeout  WHether initialization of DB components was stopped by timeout.
*/
PRVFUNC void XinitPvrInitActions(XBOOL *pIsDbTimeout)
/*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XinitPvrInitActions)

	XSTATUS stat = XSTATUS_OK;
#ifdef XTVSER_FEATURE_PDL
	int pdlsm_status = 0;
#endif /* XTVSER_FEATURE_PDL */
	static XBOOL is_initialized = XFALSE; /* Whether PVR init was done */

	XDEBUG_LOW_REPORT_0(0u, "Start Initialization");

	*pIsDbTimeout = XFALSE;

	/* If already initialized - go to exit point */
	XERR_CHECK_RAISE_S((is_initialized == XFALSE), stat, XINIT_ERR_ALREADY_INITIALIZED);
	is_initialized = XTRUE;

	XUTIL_SetInCriticalState(XTRUE);
	stat = XCLIENT_Init();
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XCLIENT_Init failed");
		if (stat == XDB_ERR_INIT_TIMEOUT) {
			*pIsDbTimeout = XTRUE;
		}
	}
	XUTIL_SetInitStep(XTV_STEP_XCLIENT_INITIALIZED);

	stat = XSETUP_Init();
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XSETUP_Init failed");
		if (stat == XDB_ERR_INIT_TIMEOUT) {
			*pIsDbTimeout = XTRUE;
		}
	}
	XUTIL_SetInitStep(XTV_STEP_XSETUP_INITIALIZED);


#if defined (XTVSER_CONFIG_PROJECT_FOXTEL)
	stat = XWL_Init();							/*TSL,trec,and play initlizations*/
#elif defined (XTVSER_CONFIG_PROJECT_SKYIT)
	stat = OCP_PvP_Init();
#else
	stat = OCP_Init();							/*TSL,trec,and play initlizations*/
#endif /* XTVSER_CONFIG_PROJECT_FOXTEL */
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"OCP_Init failed");
	}
	XUTIL_SetInitStep(XTV_STEP_OCP_INITIALIZED);

	stat = XUTIL_Init();
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XUTIL_Init failed");
	}
	XUTIL_SetInitStep(XTV_STEP_XUTIL_INITIALIZED);

	stat = XUTIL_HIGH_Init();
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XUTIL_HIGH_Init failed");
	}
	XUTIL_SetInitStep(XTV_STEP_XUTIL_HIGH_INITIALIZED);
#ifdef XTVSER_CONFIG_PSC_ON
	stat = RCM_Init ();
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"RCM_Init failed");
	}
	XUTIL_SetInitStep(XTV_STEP_RCM_INITIALIZED);

	stat = XINIT_XTV_Init();
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XINIT_XTV_Init failed");
		if (stat == XDB_ERR_INIT_TIMEOUT) {
			*pIsDbTimeout = XTRUE;
		}
	}
	XUTIL_SetInitStep(XTV_STEP_XTV_InitIALIZED);

	stat = BRIDGE_Init();
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"BRIDGE_Init failed");
	}
	XUTIL_SetInitStep(XTV_STEP_BRIDGE_INITIALIZED);

	stat = XINIT_XTV_Run();
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XINIT_XTV_Run failed");
		if (stat == XDB_ERR_INIT_TIMEOUT) {
			*pIsDbTimeout = XTRUE;
		}
	}
	XUTIL_SetInitStep(XTV_STEP_XTV_RunNING);

#ifdef XTVSER_CONFIG_AMS_PVR_SUPPORT
	if (stat == X_OK) {
		AMS_Init(0);
	}
#endif

#ifdef XTVSER_CONFIG_PROJECT_FOXTEL
	/* changing the default bitrate */
	stat =  XSETUP_SetDefaultAverageBitrate (XMWINIT_DEFAULT_BITRATE * BYTE_PER_MEGA);
#endif /* XTVSER_CONFIG_PROJECT_FOXTEL */

	stat = RCM_Run ();
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"RCM_Run failed");
	}
	XUTIL_SetInitStep(XTV_STEP_RCM_RUNNING);

#ifdef XTVSER_FEATURE_PDL
	stat = IMPEXP_Init ();
	XDEBUG_ASSERT(stat == XSTATUS_OK);

    stat = MS_Init ();
	XDEBUG_ASSERT(stat == XSTATUS_OK);
#ifdef PDLSM_BUILD
	pdlsm_status = PDLSM_Run(50, 12000);
	XDEBUG_ASSERT(pdlsm_status == 0);
#endif/* PDLSM_BUILD */

#ifdef MSP_BUILD
	stat = MSP_Init ();
	XDEBUG_ASSERT(stat == 0);
/* When compiling for bot MSP and PDLSM CTM_Run shouldn't be called
since it is already been called by PDLSM_Run.
Therefore it should be called only when teh compilation is for MSP only */
	#ifndef PDLSM_BUILD
		stat = CTM_Run (45);
		XDEBUG_ASSERT(stat == XSTATUS_OK);
	#endif
 #endif /* MSP_BUILD */

#endif /* XTVSER_FEATURE_PDL */

#endif /* XTVSER_CONFIG_PSC_ON */
#if ((defined (XTVSER_CONFIG_PROJECT_FOXTEL)) || (defined (XTVSER_CONFIG_PROJECT_SKYIT)) || (defined (XTVSER_FEATURE_PDL)))
    EMH_Init();			/*EMA and SEMS init - shuld move into the ocp init*/
#endif /* ((defined (XTVSER_CONFIG_PROJECT_FOXTEL)... */

#ifdef XTVSER_CONFIG_MW_OPENTV
	MLC2_Init();
#ifdef XTVSER_FEATURE_PDL
    poorclnt_init();
#endif /* XTVSER_FEATURE_PDL */
	bDOM_init (3);/*num docs :2 sl, 2 bns*/
#endif /* XTVSER_CONFIG_MW_OPENTV */
#ifdef XTVSER_CONFIG_XPUSH_ON
    stat=XPUSHSEQ_Init();
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XPUSHSEQ_Init failed");
		if (stat == XDB_ERR_INIT_TIMEOUT) {
			*pIsDbTimeout = XTRUE;
		}
	}
	XUTIL_SetInitStep(XTV_STEP_XPUSH_INITIALIZED);
#endif /* XTVSER_CONFIG_XPUSH_ON */
#ifdef XTVSER_CONFIG_SERIES_ON
	stat = SEQ_Init();
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"SEQ_Init failed");
		if (stat == XDB_ERR_INIT_TIMEOUT) {
			*pIsDbTimeout = XTRUE;
		}
	}
	XUTIL_SetInitStep(XTV_STEP_SEQ_INITIALIZED);
#endif /* XTVSER_CONFIG_SERIES_ON */
#ifdef XTVSER_CONFIG_REMBOOK_ON
	stat = REMBOOK_Init();
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"REMBOOK_Init failed");
		if (stat == XDB_ERR_INIT_TIMEOUT) {
			*pIsDbTimeout = XTRUE;
		}
	}
	XUTIL_SetInitStep(XTV_STEP_REMBOOK_INITIALIZED);
#endif /* XTVSER_CONFIG_REMBOOK_ON */
#ifdef XTVSER_CONFIG_BGTASK_ON
	stat=BGTASK_Init();
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"BGTASK_Init failed");
	}
	XUTIL_SetInitStep(XTV_STEP_BGTASK_INITIALIZED);
#endif /*XTVSER_CONFIG_BGTASK_ON*/
#ifdef XTVSER_CONFIG_PDM_ON
	sqlite3_init();
	stat=PDM_Init();
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"PDM_Init failed");
	}
	XUTIL_SetInitStep(XTV_STEP_PDM_INITIALIZED);
#endif /*XTVSER_CONFIG_PDM_ON*/

#ifdef XTVSER_CONFIG_HARMONIZER_ON
   /* Harmonizer Initialization */
	CommunicationInit();
#endif

/* Initialization for RPC based tools - DO NOT DELETE!!! */
#ifdef XTVSER_CONFIG_RPC_ON
	/* RPC Initialization */
   XRemoteMsg_Init(0);
   XRPC_Init();
   XRPC_MODULES_Init();
#endif

   /* Initialization for DBtest Tool - DO NOT DELETE!!! */
#ifdef XTVSER_CONFIG_DBT_ON
	stat = XRemoteMsg_Init(0);
	stat = DBT_mainInit();
#endif


	/*Customize all modules in XTV version changed */
	stat = XSETUP_SetXTVVersionID( XTV_VERSION_NUMBER );
	if (stat != XSTATUS_OK)
	{
		XDEBUG_ERROR_1(0u, "XSETUP_SetXTVVersionID return - %d\n", stat);
	}

#if ((!defined (XTVSER_CONFIG_PROJECT_FOXTEL)) && (!defined (XTVSER_CONFIG_PROJECT_SKYIT)))
	/* KTAL: remove this for SKIT phase 1 - never go into power-save mode */
	/* after init of all components enable the device manager power control of devices */
	stat = DEVICEMAN_SetPowerControl(E_DEVICEMAN_DEVICE_ALL, XTRUE);
	if (stat != XSTATUS_OK)
	{
		XDEBUG_ERROR_1(0u, "DEVICEMAN_SetPowerControl return - %d\n", stat);
	}
#endif /* XTVSER_CONFIG_PROJECT_FOXTEL */
	XUTIL_SetInCriticalState(XFALSE);

#ifdef XTVSER_CONFIG_XDAT_ON
    XDAT_ENGINE_Run(E_XDAT_TEST_XDAT_REGULAR_TESTS);
	XDAT_LOG_PrintResults();
#endif /* XTVSER_CONFIG_XDAT_ON */


	XDEBUG_EXIT_POINT;
	/* ignore already initialized status */
	if (stat == XINIT_ERR_ALREADY_INITIALIZED) {
		stat = XSTATUS_OK;
	}
	XDEBUG_LOW_REPORT_0(0u, "Finished Initialization");

	return;
}

/*----------------------------------------------------------------------------*/
/** @brief Dummy callback function which sets leds in recovery states.
    @param[in,out] pReserved  Reserved for future use.
*/
PRVFUNC XSTATUS XinitDummyCallback(XINIT_STATE new_init_state, XULONG user_data)
/*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XinitNonPvrModeEntryAction)

	XSTATUS stat = XSTATUS_OK;
    XLED_REQUEST led_request;

	switch (new_init_state) {
		case E_XINIT_STATE_NON_PVR_MODE:
			led_request.led_id = XLED_ID_SPIN;
			led_request.mode = E_XLED_OP_MODE_ANIMATE;
			led_request.request_data.speed = XLED_SPEED_PAUSE;
			stat = XMW_LED_Request(led_request);
			break;
		case E_XINIT_STATE_DATA_RECOVERY:
 			led_request.led_id = XLED_ID_SPIN;
			led_request.mode = E_XLED_OP_MODE_ANIMATE;
			led_request.request_data.speed = XLED_SPEED_DEFAULT;
			stat = XMW_LED_Request(led_request);
			break;
		case E_XINIT_STATE_REBOOT_REQUEST:
 			led_request.led_id = XLED_ID_SPIN;
			led_request.mode = E_XLED_OP_MODE_OFF;
			stat = XMW_LED_Request(led_request);
 			led_request.led_id = XLED_ID_PLAY;
			led_request.mode = E_XLED_OP_MODE_ON;
			stat = XMW_LED_Request(led_request);
 			led_request.led_id = XLED_ID_RECORD;
			led_request.mode = E_XLED_OP_MODE_ON;
			stat = XMW_LED_Request(led_request);
			break;
		default:
			break;
	}
	return stat;
}

PUBFUNC XSTATUS XINIT_XTV_Init (void)
{
    XDEBUG_DEFINE_FUNC(XINIT_XTV_Init)

    XSTATUS	stat;

	XDEBUG_APIENTER_0(0u, "[-]");

	stat = X_OK;

	XUTIL_SetInCriticalState(XTRUE);

	XUTIL_SetInitStep(XTV_STEP_INIT_STARTED);
 
    if (stat == X_OK) {
        XUTIL_DISK_PrintDiskContent(); // to xutils
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_DISK_CONTENT_PRINTED);
	}
    /* initialize all modules */
	/* live viewing related modules are initialized first in order to be able to do live tuning event when disk is not available */
    if (stat == X_OK) {
        stat = PANEL_Init();
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_PANEL_INITIALIZED);
	}
    if (stat == X_OK) {
        stat = CATALOG_Init ();
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_CATALOG_INITIALIZED);
	}

	if (stat == X_OK) {
		stat = XQUOTA_Init();
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_XQUOTA_INITIALIZED);
	}
    if (stat == X_OK) {
        stat = XINIT_VersionUpgrade();
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_VERSION_UPGRADED);
	}
    if (stat == X_OK) {
        stat = SCHEDULER_Init ();
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_SCHEDULER_INITIALIZED);
	}
	/* !!! calling PVR_Init also in case of error, since Live should be initialized !!! */
    if (stat == X_OK) {
        stat = PVR_Init ();
	} else {
		XDEBUG_LOW_REPORT_1(0u, "error while initializing. calling PVR_Init in any case. stat = %d",stat);
		PVR_Init ();
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_PVR_INITIALIZED);
	}

	if (stat == X_OK) {
        stat = PSCCA_Init();
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_PSCCA_INITIALIZED);
	}
	/*init sems*/
    if (stat == X_OK) {
        stat = XSEMS_Init ();
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_XSEMS_INITIALIZED);
	}
	if (stat == X_OK) {
		stat = CACONVERT_Init();
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_CACONVERT_INITIALIZED);
	}
	/* !!! calling PSC_RCM_Init also in case of error, since Live needs RCM !!! */
	if (stat == X_OK) {
		stat = PSC_RCM_Init();
    } else {
		XDEBUG_LOW_REPORT_1(0u, "error while initializing. calling PSC_RCM_Init in any case. stat = %d",stat);
		PSC_RCM_Init();
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_PSC_RCM_INITIALIZED);
	}
		
	if (stat == X_OK) {
		stat = XCA_PURCHASE_Init();
	}
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_XCA_PURCHASE_INITIALIZED);
	}

    /*init error is a fatal error*/
    if (stat != X_OK) {
        PSC_SetFatalErrorInfo (stat, (XSTRING) "XINIT_XTV_Init");
    }
	XDEBUG_APIEXIT_1(0u, "========= PSCMAIN INIT FINISHED: stat: %d", stat);

    XINIT_XTV_Init_flag = XTRUE;

	XUTIL_SetInCriticalState(XFALSE);

    return stat;
}

/*===========================================================================*/
/* !!!this function should be called from not PSC context!!!*/
PUBFUNC XSTATUS XINIT_Term (void)
{

    XDEBUG_DEFINE_FUNC(XINIT_Term)

    XSTATUS stat = X_OK;

	XUTIL_SetInCriticalState(XTRUE);

    stat = PSC_GetFatalError ();

	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_TERMINATE_STARTED);
	}

    /* Forbid new playback */
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
    if (stat == X_OK)
        stat = Play_SetIsPlaybackDisabled(XTRUE);
#endif
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_PLAYBACK_DISABLED);
	}

    /* Forbid new record */
    if (stat == X_OK)
        stat = Record_SetIsRecordDisabled(XTRUE);
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_RECORD_DISABLED);
	}

    /* Forbid new booking */
    if (stat == X_OK)
        stat = CATALOG_SetIsBookingDisabled(XTRUE);
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_BOOKING_DISABLED);
	}

    /* Block the scheduler */
    if (stat == X_OK)
        stat = SCHEDULER_SetIsSchedulerDisabled(XTRUE);
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_SCHEDULER_DISABLED);
	}

    /*close all parts*/
    if (stat == X_OK) {
		/* !!!this function should be called from not PSC context!!!*/
		CACONVERT_Term();
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_CACONVERT_TERMINATED);
	}
	if (stat == X_OK) {
        stat = XCA_PURCHASE_Term();
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_XCA_PURCHASE_TERMINATED);
	}
	if (stat == X_OK) {
        stat = PVR_Term ();
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_PVR_TERMINATED);
	}
	if (stat == X_OK) {
		stat = Pbag_Term ();
	}
	if (stat == X_OK) {
        stat = XSEMS_Term ();
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_XSEMS_TERMINATED);
	}

	if (stat == X_OK) {
        stat = SCHEDULER_Term ();
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_SCHEDULER_TERMINATED);
	}
    if (stat == X_OK) {
        stat = CATALOG_Term ();
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_CATALOG_TERMINATED);
	}
    if (stat == X_OK) {
        stat = PSCCA_Term ();
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_PSCCA_TERMINATED);
	}
    if (stat == X_OK) {
        stat = EXPIRY_Term ();
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_EXPIRY_TERMINATED);
	}
    if (stat == X_OK) {
        stat = PSC_RCM_Term ();
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_PSC_RCM_TERMINATED);
	}
    if (stat == X_OK) {
        stat = PANEL_Shut();
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_PANEL_TERMINATED);
	}

	if(stat == X_OK)
	{
		stat = X_NDS_OS_Term();
	}

	XDEBUG_LOW_REPORT_0(0u, "PSC Termination done");

	/* set fatal error- to the last err or to "termination error" */
	if (stat != X_OK) {
		PSC_SetFatalErrorInfo (stat, (XSTRING) "in XINIT_Term since PSC was terminated");
	} else {
		PSC_SetFatalErrorInfo (X_ERROR, (XSTRING) "in XINIT_Term since PSC was terminated");
	}

	XUTIL_SetInCriticalState(XFALSE);


	// TBD - where to call XinitTerm
	if (0) {
		XinitTerm();
	}

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XINIT_XTV_Run (void)
{

    XDEBUG_DEFINE_FUNC(XINIT_XTV_Run)

    XSTATUS stat = X_OK;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock status*/
    XCATHANDLE psc_cat_handle;
   
	XDEBUG_APIENTER_0(0u, "[-]");

	XUTIL_SetInCriticalState(XTRUE);

    stat = PSC_GetFatalError ();
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_RUN_STARTED);
	}
    /* Initialize all setups */
    if (stat == X_OK) {
        stat = XSETUP_InitSetup(); // call to XSETUP new function
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_INIT_SETUP_CALLED);
	}
    /* Open and initialize PSC client */
    if (stat == X_OK)
	{
		stat = XCLIENT_Add((XUCHAR *)PSC_XCLIENT_NAME, &XTV_client_ID); // rename to XTV_client
    }
    if (stat == X_OK)
	{
        stat = XCLIENT_SetPropNumber(XTV_client_ID, E_XCLIENT_PROP_MIN_PRIORITY, PSC_CLIENT_MIN_PRIORITY);
	}
    if (stat == X_OK)
	{
		/* allow higher priority for internal purposes */
        stat = XCLIENT_SetPropNumber(XTV_client_ID, E_XCLIENT_PROP_MAX_PRIORITY, PSC_CLIENT_MAX_PRIORITY);
    }
    if (stat == X_OK)
	{
        stat = XCLIENT_SetPropNumber(XTV_client_ID, E_XCLIENT_PROP_BOOKING_PRIORITY, PSC_CLIENT_DEFAULT_PRIORITY);
    }
	if (stat == X_OK)
	{
		stat = XCLIENT_Open(XTV_client_ID, E_XCLIENT_NOTIFY_TYPE_FUNCTION, XTV_ClientNotify);
	}

	if (stat==X_OK)
	{
		stat = XCLIENT_SetPropNumber(XTV_client_ID, E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS,
			F_XCLIENT_MSG_GROUP_XCLIENT_EVENTS|F_XCLIENT_MSG_GROUP_XSETUP_EVENTS|F_XCLIENT_MSG_GROUP_XDEVICEMAN_EVENTS
			|F_XCLIENT_MSG_GROUP_CATALOG_ADD|F_XCLIENT_MSG_GROUP_CATALOG_DELETE|F_XCLIENT_MSG_GROUP_CATALOG_UPDATE
			|F_XCLIENT_MSG_GROUP_PVR_REVIEW_BUFFER|F_XCLIENT_MSG_GROUP_PVR_RECORD|F_XCLIENT_MSG_GROUP_PVR_PLAY);
	}

	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_PSC_XCLIENT_READY);
	}

    /* start running */
    if (stat == X_OK) {
        stat = CATALOG_Run ();
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_CATALOG_RUNNING);
	}

    /* call here - outside lock */
    if (stat == X_OK) {
        stat = PVR_GetCatalogHandle(&psc_cat_handle);
    }

    if (stat == X_OK)
		stat = CACONVERT_Run();

    if (stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_CACONVERT_RUNNING);
	}

    if (stat == X_OK)
        stat = RB_Init ();

	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_RB_INITIALIZED);
	}

	if (stat == X_OK)
	{
		stat = Pbag_Init();
	}
	else
	{
		XDEBUG_LOW_REPORT_1(0u, "error while initializing. calling Pbag_Init in any case. stat = %d",stat);
		Pbag_Init();
	}

    /* handle cleanup of unfinished deletions, live pause, etc.
		from previous run of PSC */
    if (stat == X_OK) {
        stat = CATALOG_DeleteCleanup();
		if (stat != X_OK) {
			XDEBUG_ERROR_1(0u, "CATALOG DELETE CLEANUP FAILED:0x%x\n", stat);
			stat = X_OK;
		}
    }
    if (stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_CATALOG_CLEANED_UP);
	}
	/* Find all that were stopped because of power failure and set them as recovery candidates. */
	if(stat == X_OK)
	{
		stat = PVR_InitRecovery(psc_cat_handle);
	}
	if (stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_PFR_CLEANED_UP);
	}
    if (stat == X_OK)
        cat_lock_stat = XCATALOG_Lock (psc_cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;
    if (stat==X_OK)
        stat=XUTIL_DISK_CleanUpProcess();
    if (stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_DISK_CLEANED_UP);
	}
    if (stat == X_OK)
        stat = SCHEDULER_Run ();
    if (stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_DISK_SCHEDULER_RUNNING);
	}
    if (stat == X_OK)
        stat = XSEMS_Run ();
    if (stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_DISK_XSEMS_RUNNING);
	}
    if (stat == X_OK)
        stat = PSCCA_Run ();
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_DISK_PSCCA_RUNNING);
	}
    /* need to be called after delete cleanup that sets correctly play status */
    if (stat == X_OK)
        stat = EXPIRY_Run ();
    if (stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_DISK_EXPIRY_RUNNING);
	}
    if (stat == X_OK)
        stat = PSC_RCM_Run ();
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_DISK_PSC_RCM_RUNNING);
	}

	/* Cleanup past/current recordings */
	if(stat == X_OK) {
		PVR_StartRecovery(psc_cat_handle);
		XUTIL_SetInitStep(XTV_STEP_PVR_INIT_CLEANUP);
	}

    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (psc_cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    if (stat != X_OK) {
        PSC_SetFatalErrorInfo (stat, (XSTRING)"XINIT_XTV_Run");
    }

    XDEBUG_HIGH_REPORT_1(0u, "=======TICKS PER SEC:%d========\n", X_NDS_OS_Time_Tick_Per_Sec ());

    XINIT_XTV_Run_flag = XTRUE;

	XUTIL_SetInCriticalState(XFALSE);

#ifdef XTVSER_CONFIG_IXTV_ON
	if (stat != X_OK) {
		XDEBUG_LOW_REPORT_1(0u, "error while initializing. calling IXTV_Init in any case. stat = %d",stat);
	}
	
	IXTV_Init(); 
	XDEBUG_LOW_REPORT_0(0u, "IXTV_Init called");
#endif

#ifdef PTH_ON
	PTH_Init();	
#endif

	XDEBUG_APIEXIT_1(0u, "============PSCMAIN RUN FINISHED. stat: %d", stat);
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XINIT_XTV_TimeArrived (void)
{

    XDEBUG_DEFINE_FUNC(XINIT_XTV_TimeArrived)

    XSTATUS stat = X_OK;
    XBOOL is_init = XFALSE; /*is time intilized*/
    XBOOL is_tune = XFALSE; /*is tune info available*/
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock status*/
    XCATHANDLE psc_cat_handle;

	XDEBUG_APIENTER_0(0u, "[-]");

	XUTIL_SetInCriticalState(XTRUE);

    stat = PSC_GetFatalError ();
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_TIME_ARRIVED);
	}
    /*check init and run were called*/
    if ((stat == X_OK) && (XINIT_XTV_Init_flag == XFALSE)) {
        stat = XINIT_XTV_Init ();
    }
    if ((stat == X_OK) && ( XINIT_XTV_Run_flag == XFALSE)) {
        stat = XINIT_XTV_Run ();
    }
    /*don't re enter this function*/
    if (stat == X_OK) {
        stat = XUTIL_IsTimeAvailable (&is_init);
        if (is_init == XTRUE)
            return stat;
    }
    /*set time available flag*/
    if (stat == X_OK)
        stat = XUTIL_SetTimeAvailable ();
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_TIME_IS_AVAILABLE);
	}

    /*after time is ready*/
#ifndef  XTVSER_FEATURE_POWER_FAILURE_RECOVERY
	if (stat == X_OK) {
		stat = CATALOG_TimeArrived();
	}
#endif /* XTVSER_FEATURE_POWER_FAILURE_RECOVERY */

	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_TA_CATALOG);
	}
    if (stat == X_OK) {
        stat = PVR_GetCatalogHandle(&psc_cat_handle);
    }
	if (stat == X_OK)
        cat_lock_stat = XCATALOG_Lock (psc_cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;
    if (stat == X_OK)
        stat = PSCCA_TimeArrived ();
    if (stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_TA_PSCCA);
	}

    if (stat == X_OK)
        stat = SCHEDULER_TimeArrived ();
    if (stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_TA_SCHEDULER);
	}


    if (stat == X_OK)
        stat = SCHEDULER_UpdateSort ();
    if (stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_TA_UPDATE_SORT);
	}

    if (stat == X_OK)
        stat = SCHEDULER_Update ();
	if (stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_TA_UPDATE);
	}

	if (stat == X_OK)
		stat = CACONVERT_Refresh();
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_TA_CACONVERT_REFRESHED);
	}

    /*can't update sems without svl - at the moment*/
    if (stat == X_OK) {
        stat = XUTIL_IsTuningInfoAvailable (&is_tune);
        if ((stat == X_OK) && (is_tune == XTRUE))
            stat = XSEMS_Update ();
    }
    if (stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_TA_XSEMS_UPDATED);
	}

	if (stat == X_OK)
        stat = XQUOTA_Run();

	if (stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_XQUOTA_RUNNING);
	}
	
	if (stat == X_OK)
        stat = EXPIRY_TimeArrived();

    if (stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_TA_EXPIRY);
	}

#if defined (XTVSER_CONFIG_ACTIVATE_TDATE_TIME_ARRIVED)
    if (stat == X_OK)
		stat = TDATE_TimeArrived();

	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_TA_TDATE);
	}
#endif 

	if (stat == X_OK)
		stat = PSC_RCM_TimeArrived();

	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_TA_PSC_RCM);
	}
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (psc_cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;
    if (stat != X_OK) {
        PSC_SetFatalErrorInfo (stat, (XSTRING)"XINIT_XTV_TimeArrived");
    }
    if (is_tune) {
        if (stat == X_OK)
		{
			XUTIL_SetInitStep(XTV_STEP_TA_DISK_POWER);
		}

    }

#ifdef XTVSER_CONFIG_IXTV_ON
	if (stat == X_OK)
		IXTV_TimeAvailable();

	XDEBUG_LOW_REPORT_0(0u, "IXTV_TimeAvailable called");
#endif

	XUTIL_SetInCriticalState(XFALSE);

	XDEBUG_APIEXIT_1(0u, "===========PSCMAIN TIME ARRIVED FINISHED. stat: %d", stat);
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XINIT_TuneInfoArrived (void)
{

    XDEBUG_DEFINE_FUNC(XINIT_TuneInfoArrived)

    XSTATUS stat = X_OK;
    XBOOL is_init = XFALSE;
    XBOOL is_time; /*is time arrived*/
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock status*/
    XCATHANDLE psc_cat_handle;

	XDEBUG_APIENTER_0(0u, "[-]");

	XUTIL_SetInCriticalState(XTRUE);

    stat = PSC_GetFatalError ();
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_TUNE_INFO_ARRIVED);
	}
    /*check init and run were called*/
    if ((stat == X_OK) && (XINIT_XTV_Init_flag == XFALSE)) {
        stat = XINIT_XTV_Init ();
    }
    if ((stat == X_OK) && ( XINIT_XTV_Run_flag == XFALSE)) {
        stat = XINIT_XTV_Run ();
    }
    /*don't re enter this function*/
    if (stat == X_OK) {
        stat = XUTIL_IsTuningInfoAvailable (&is_init);
        if (is_init == XTRUE)
            return stat;
    }
    /*set tune info avaialble flag*/
    if (stat == X_OK)
        stat = XUTIL_SetTuningInfoAvailable ();
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_TUNE_INFO_AVAILABLE);
	}

    if (stat == X_OK) {
        stat = PVR_GetCatalogHandle(&psc_cat_handle);
    }
    if (stat == X_OK)
        cat_lock_stat = XCATALOG_Lock (psc_cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    /*if time already exist we need to re-schedule-incase of current program.
    if not, it will be done when time will arrive*/
    if (stat == X_OK) {
        stat = XUTIL_IsTimeAvailable (&is_time);
        if ((stat == X_OK) && (is_time == XTRUE))
            stat = SCHEDULER_Update ();
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_TIA_SCHEDULER_UPDATED);
	}
    if ((stat == X_OK) && (is_time == XTRUE))
        stat = XSEMS_Update ();
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_TIA_XSEMS_UPDATED);
	}

    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (psc_cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    if (stat != X_OK) {
        PSC_SetFatalErrorInfo (stat, (XSTRING)"XINIT_TuneInfoArrived");
    }
    if (is_time) {
        if (stat == X_OK)
		{
			XUTIL_SetInitStep(XTV_STEP_TIA_DISK_POWER);
		}
    }

	XUTIL_SetInCriticalState(XFALSE);

	XDEBUG_APIEXIT_1(0u, "===============PSCMAIN TUNE INFO FINISHED. stat: %d", stat);
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XINIT_RecordingAvailable (void)
{

    XDEBUG_DEFINE_FUNC(XINIT_RecordingAvailable)

    XCATHANDLE psc_cat_handle;
    XSTATUS stat = X_OK;
    XBOOL is_init = XFALSE;
    XSTATUS cat_lock_stat = X_ERROR;

	XDEBUG_APIENTER_0(0u, "[-]");

	XUTIL_SetInCriticalState(XTRUE);

	stat = PSC_GetFatalError();
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_RECORDING_AVAILABLE);
	}
	
    /*don't re enter this function*/
    if (stat == X_OK) {
        stat = XUTIL_IsRecordingAvailable (&is_init);
        if (is_init == XTRUE)
            return stat;
    }
    /*mika & sara added-must do lock (TASK_DB_LOCK)23/09/03*/
    if (stat == X_OK) {
        stat = PVR_GetCatalogHandle(&psc_cat_handle);
    }
    if (stat == X_OK)
        cat_lock_stat = XCATALOG_Lock (psc_cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;
    /*set tune info avaialble flag*/
    if (stat == X_OK)
        stat = XUTIL_SetRecordingAvailable ();
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_RECORDING_AVAILABLE_IS_SET);
	}

    if (stat == X_OK) {
        stat = SCHEDULER_Update();
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_RA_SCHEDULER_UPDATED);
	}

    /*mika & sara added-must do lock (TASK_DB_LOCK)23/09/03*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (psc_cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

	XUTIL_SetInCriticalState(XFALSE);

	XDEBUG_APIEXIT_1(0u, "stat: %d", stat);
    return stat;
}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS XINIT_VersionUpgrade(void)
/*!<
  \Description: Do needed upgrades for PSC.
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(XINIT_VersionUpgrade)

    XSTATUS stat = X_OK;
    XUCHAR	versionID;		/*PSC version num*/

    if (stat == X_OK) {
        stat = XSETUP_GetXTVVersionID(&versionID);
    }
    /* For rollback / upgrade scenario - make sure there are no remains from previous SL runs. */
    if ((stat == X_OK) && (versionID < XTV_SL_VERSION_NUMBER)) {
        /* Ignoring status since file may not exist. */
        XDB_Delete((char *)XCLIENT_DB_FILE_NAME);
        /* SARA: Need to add a new constant in series.h */
        XDB_Delete((char *)"crid.dbf");
    }

    if ((stat == X_OK) && (versionID < XTV_2SR_VERSION_NUMBER)) {
        XDB_Delete((char *)PPVMAN_DB_FILE_NAME);
    }
    return stat;
}


PUBFUNC XBOOL XINIT_IsPSCRunning()
{
    return XINIT_XTV_Run_flag;
}

/*===========================================================================*/
PUBFUNC XSTATUS XINIT_XTV_Term(void) {
	
    XDEBUG_DEFINE_FUNC(XINIT_XTV_Term)

    XSTATUS    stat = X_OK;
	XSTATUS				sem_stat = X_ERROR;
	META_STATUS			meta_stat;
	XDEVMAN_LOGICAL_DEVICE_HANDLE existingDisks[XDEVMAN_MAX_DEVICES];
	XUSHORT existingDiskCount = 0;
	int i;

	XDEBUG_APIENTER_0(0u, "[-]");

	sem_stat = XUTIL_Lock();
	if ((stat == X_OK) && (sem_stat != X_OK))
	{
		stat = sem_stat;
		XDEBUG_LOW_REPORT_1(0u, "failed to lock XUTIL. stat = %d", stat);
	}
	
	if(Is_XTV_Terminated == XTRUE) {	/* not the first time calling XUTIL_XTV_Term */
		XDEBUG_LOW_REPORT_0(0u, "retrying XTV termination");
		stat = X_ERROR;
	} else {
		
		XDEBUG_LOW_REPORT_0(0u, "XTV termination starts");
		
		Is_XTV_Terminated = XTRUE;
		
		/* wake devices up */
		if (stat == X_OK) {
			stat = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL,&(existingDisks[0]),&existingDiskCount);
		
			if (stat == X_OK) {
				for(i = 0; i < existingDiskCount; i++) {
					stat = XDEVMAN_SetDeviceNeed(DevManClient,existingDisks[i],XDEVMAN_DEVICE_NEED_SHARE);
					if(stat == X_OK)
					{
						stat = XDEVMAN_WaitForDeviceIsReadyForUser(DevManClient,existingDisks[i], 60000);
					}
				}
			}
		}

		if (stat == X_OK) {
			stat = PSC_GetFatalError();
		}

#ifdef XTVSER_CONFIG_REMBOOK_ON
	    if (stat == X_OK)
		{
			stat  = REMBOOK_Term();
			XDEBUG_LOW_REPORT_1(0u, "REMBOOK_Term done with stat = %d",stat);
		}
#endif

#ifdef XTVSER_CONFIG_XPUSH_ON
		if (stat == X_OK)
		{
			stat = XPUSHSEQ_Term();
			XDEBUG_LOW_REPORT_1(0u, "XPUSHSEQ_Term done with stat = %d",stat);
		}
#endif

#ifdef XTVSER_CONFIG_CRIDRES_ON
		if (stat == X_OK)
		{
			stat = CRIDRES_Term();
			XDEBUG_LOW_REPORT_1(0u, "CRIDRES_Term done with stat = %d",stat);
		}
#endif

#ifdef XTVSER_CONFIG_XPUSH_ON
		if (stat == X_OK)
		{
			stat = XVOD_Term();
			XDEBUG_LOW_REPORT_1(0u, "XVOD_Term done with stat = %d",stat);
		}
#endif

#ifdef XTVSER_CONFIG_PDM_ON
        if (stat == X_OK)
		{
			stat = PDM_Term();
			XDEBUG_LOW_REPORT_1(0u, "PDM_Term done with stat = %d",stat);
		}
#endif /*XTVSER_CONFIG_PDM_ON*/
		/* Synchronous stop of all the active Xconnections */
		/* The call of this function is allowed in the context of EPG */
		if (stat == X_OK)
		{
			stat = XINIT_Term();
			XDEBUG_LOW_REPORT_1(0u, "XINIT_Term done with stat = %d",stat);
		}
		
		if (stat == X_OK)
		{
			stat = OCP_Term();
			XDEBUG_LOW_REPORT_1(0u, "OCP_Term done with stat = %d",stat);
		}
		
		if (stat == X_OK)
		{
			stat = RCM_Term();
			XDEBUG_LOW_REPORT_1(0u, "RCM_Term done with stat = %d",stat);
		}
		
#ifdef XTVSER_CONFIG_MW_OPENTV
		if (stat == X_OK)
		{
			stat  = BRIDGE_Term();
			XDEBUG_LOW_REPORT_1(0u, "BRIDGE_Term done with stat = %d",stat);
		}
#endif

		if (stat == X_OK)
		{
			stat = XSETUP_Term();
			XDEBUG_LOW_REPORT_1(0u, "XSETUP_Term done with stat = %d",stat);
		}

		if (stat == X_OK)
		{
			stat = XCLIENT_Term();
			XDEBUG_LOW_REPORT_1(0u, "XCLIENT_Term done with stat = %d",stat);
		}

		if (stat == X_OK)
		{
			stat  = XDB_Term();
			XDEBUG_LOW_REPORT_1(0u, "XDB_Term done with stat = %d",stat);
		}

		if (stat == X_OK)
		{
			stat = XDEVMAN_RemoveDevicesUser(DevManClient, E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL);
			XDEBUG_LOW_REPORT_1(0u, "XDEVMAN_RemoveDevicesUser done with stat = %d",stat);
			stat = XDEVMAN_Term();
			XDEBUG_LOW_REPORT_1(0u, "XDEVMAN_Term done with stat = %d",stat);
		}
		
		/* stop MD */
		if (stat == X_OK) {
			meta_stat = MetaSrvTerm (XINIT_MDCallback,XNULL);
			if (meta_stat == META_ASYNCHRONOUS) {
				XINIT_WaitForMDTerm();
			} else {
				stat = X_ERROR;
			}
			XDEBUG_LOW_REPORT_1(0u, "MetaSrvTerm done with stat = %d",stat);
		}
		
		if (stat == X_OK) {
			stat = XTVFS_ShutDown ();
			XDEBUG_LOW_REPORT_1(0u, "XTVFS_ShutDown done with stat = %d",stat);
		}
	}
	
	if (sem_stat == X_OK) {
		XUTIL_UnLock();
	}
	
	XDEBUG_APIEXIT_1(0u, "stat: %d", stat);
	
	XDEBUG_ASSERT (stat == X_OK);
	
    return stat;
}

PUBFUNC XSTATUS XINIT_XTV_PartTerm(void) {
	
    XDEBUG_DEFINE_FUNC(XINIT_XTV_PartTerm)

    XSTATUS    stat = X_OK;
	XSTATUS				sem_stat = X_ERROR;
	META_STATUS			meta_stat;
	XDEVMAN_LOGICAL_DEVICE_HANDLE existingDisks[XDEVMAN_MAX_DEVICES];
	XUSHORT existingDiskCount = 0;
	int i;

	XDEBUG_APIENTER_0(0u, "[-]");

	sem_stat = XUTIL_Lock();
	if ((stat == X_OK) && (sem_stat != X_OK))
	{
		stat = sem_stat;
		XDEBUG_LOW_REPORT_1(0u, "failed to lock XUTIL. stat = %d", stat);
	}
	
	if(Is_XTV_Terminated == XTRUE) {	/* not the first time calling XUTIL_XTV_Term */
		XDEBUG_LOW_REPORT_0(0u, "retrying XTV termination");
		stat = X_ERROR;
	} else {
		
		XDEBUG_LOW_REPORT_0(0u, "XTV termination starts");
		
		Is_XTV_Terminated = XTRUE;
		
		/* wake devices up */
		if (stat == X_OK) {
			stat = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL,&(existingDisks[0]),&existingDiskCount);
		
			if (stat == X_OK) {
				for(i = 0; i < existingDiskCount; i++) {
					stat = XDEVMAN_SetDeviceNeed(DevManClient,existingDisks[i],XDEVMAN_DEVICE_NEED_SHARE);
					if(stat == X_OK)
					{
						stat = XDEVMAN_WaitForDeviceIsReadyForUser(DevManClient,existingDisks[i], 60000);
					}
				}
			}
		}
		
		if (stat == X_OK) {
			stat = PSC_GetFatalError();
		}

#ifdef XTVSER_CONFIG_REMBOOK_ON
	    if (stat == X_OK)
		{
			stat  = REMBOOK_Term();
			XDEBUG_LOW_REPORT_1(0u, "REMBOOK_Term done with stat = %d",stat);
		}
#endif

#ifdef XTVSER_CONFIG_XPUSH_ON
		if (stat == X_OK)
		{
			stat = XPUSHSEQ_Term();
			XDEBUG_LOW_REPORT_1(0u, "XPUSHSEQ_Term done with stat = %d",stat);
		}
#endif

#ifdef XTVSER_CONFIG_CRIDRES_ON
		if (stat == X_OK)
		{
			stat = CRIDRES_Term();
			XDEBUG_LOW_REPORT_1(0u, "CRIDRES_Term done with stat = %d",stat);
		}
#endif

#ifdef XTVSER_CONFIG_XPUSH_ON
		if (stat == X_OK)
		{
			stat = XVOD_Term();
			XDEBUG_LOW_REPORT_1(0u, "XVOD_Term done with stat = %d",stat);
		}
#endif

#ifdef XTVSER_CONFIG_PDM_ON
        if (stat == X_OK)
		{
			stat = PDM_Term();
			XDEBUG_LOW_REPORT_1(0u, "PDM_Term done with stat = %d",stat);
		}
#endif /*XTVSER_CONFIG_PDM_ON*/
		/* Synchronous stop of all the active Xconnections */
		/* The call of this function is allowed in the context of EPG */
		if (stat == X_OK)
		{
			stat = XINIT_Term();
			XDEBUG_LOW_REPORT_1(0u, "XINIT_Term done with stat = %d",stat);
		}
		
		if (stat == X_OK)
		{
			stat = OCP_Term();
			XDEBUG_LOW_REPORT_1(0u, "OCP_Term done with stat = %d",stat);
		}
		
		if (stat == X_OK)
		{
			stat = RCM_Term();
			XDEBUG_LOW_REPORT_1(0u, "RCM_Term done with stat = %d",stat);
		}
		
#ifdef XTVSER_CONFIG_MW_OPENTV
		if (stat == X_OK)
		{
			stat  = BRIDGE_Term();
			XDEBUG_LOW_REPORT_1(0u, "BRIDGE_Term done with stat = %d",stat);
		}
#endif

		if (stat == X_OK)
		{
			stat = XSETUP_Term();
			XDEBUG_LOW_REPORT_1(0u, "XSETUP_Term done with stat = %d",stat);
		}

		if (stat == X_OK)
		{
			stat = XCLIENT_Term();
			XDEBUG_LOW_REPORT_1(0u, "XCLIENT_Term done with stat = %d",stat);
		}

		if (stat == X_OK)
		{
			stat  = XDB_Term();
			XDEBUG_LOW_REPORT_1(0u, "XDB_Term done with stat = %d",stat);
		}
		
		/* stop MD */
		if (stat == X_OK) {
			meta_stat = MetaSrvTerm (XINIT_MDCallback,XNULL);
			if (meta_stat == META_ASYNCHRONOUS) {
				XINIT_WaitForMDTerm();
			} else {
				stat = X_ERROR;
			}
			XDEBUG_LOW_REPORT_1(0u, "MetaSrvTerm done with stat = %d",stat);
		}
		
	}
	
	if (sem_stat == X_OK) {
		XUTIL_UnLock();
	}
	
	XDEBUG_APIEXIT_1(0u, "stat: %d", stat);
	
	XDEBUG_ASSERT (stat == X_OK);
	
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XINIT_IsXTVTerminated(XBOOL *pIsTerm)
/*This function should be used within XUTIL_Lock*/
{
	XDEBUG_DEFINE_FUNC(XINIT_IsXTVTerminated)

	XSTATUS stat = X_OK;
	
	XDEBUG_APIENTER_0(0u, "[-]");

	*pIsTerm = Is_XTV_Terminated;

	XDEBUG_APIEXIT_2(0u, "stat: %d, *pIsTerm(_out_): %d", stat, *pIsTerm);
	return stat;
}

/*----------------------------------------------------------------------------*/
PUBFUNC void XINIT_WaitForMDTerm(void)
/*!<
\Description: Wait for termination 
\Parameters: 			
\Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XINIT_WaitForMDTerm)
	
	XULONG		ticks_per_sec;
	int			times = 0;
	
	ticks_per_sec = X_NDS_OS_Time_Tick_Per_Sec();
	
	while (Is_MD_Term_Done == XFALSE)
	{
		times++;
		XDEBUG_HIGH_REPORT_1(0u, "waiting for termination to end: time %d.\n", times);
        X_NDS_OS_Time_Delay((unsigned long)(0.1 * ticks_per_sec));
	}
	XDEBUG_HIGH_REPORT_0(0u, "waiting for termination ended.\n");
}

/*---------------------------------------------------------------------------*/
PUBFUNC void XINIT_MDCallback (void *pNotifyData _in_)
/*!<
\Description: Meta Data Termination callback - changes the flag to release waiting
for MD termination
\Parameters:
\- pNotifyData -
\Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XINIT_MDCallback)
	
	Is_MD_Term_Done = XTRUE;
	XDEBUG_HIGH_REPORT_0(0u, "MD termination succedded.\n");
}

/*===========================================================================*/
PUBFUNC XSTATUS XINIT_GetClient(XCLIENT_ID *client_id)
{

    XDEBUG_DEFINE_FUNC(XINIT_GetClient)
	XDEBUG_APIENTER_0(0u, "[-]");

    *client_id = XTV_client_ID; // rename to XTV_client_ID

	XDEBUG_APIEXIT_1(0u, "stat: X_OK, *client_id(_out_): 0x%x", *client_id);
    return X_OK;
}

PUBFUNC XSTATUS XINIT_XTV_Shutdown(void)
{
	XDEBUG_DEFINE_FUNC(XINIT_XTV_Shutdown)
	
	XSTATUS stat = X_OK;
	
	XDEBUG_APIENTER_0(0u, "[-]");
		
	/* TODO: can't call directly to PVR... */
	stat = PVR_UpdateAllCurrentlyRecordingsReason(E_XREC_ERR_REASON_MW_SHUTDOWN);
	
	stat = XINIT_XTV_Term();

	/* inform OCP that XTV shutdown is complete */
	XMW_XTVServicesMWShutdownComplete(XNULL);
	
	XDEBUG_APIEXIT_1(0u, "stat: %d", stat);
	return stat;

}

PRVFUNC void XInitXDevmanCallback	(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, 
									 XDEVMAN_STATE_TYPE eStateType,
									 XUSHORT oldState,
									 XUSHORT newState,
									 XULONG nData)
{
}

PRVFUNC XBOOL XInitWaitForNeededDevices (_out_	XDEVMAN_LOGICAL_DEVICE_HANDLE* pInternalDeviceHandle, 
										 _out_	XDEVMAN_LOGICAL_DEVICE_HANDLE* pFlashDeviceHandle)
{
    XDEBUG_DEFINE_FUNC(XInitWaitForNeededDevices)

	XSTATUS stat = X_OK;
	XBOOL isReady = XFALSE;
	XBOOL isInternalDeviceReady = XFALSE;
	XDEVMAN_LOGICAL_DEVICE_HANDLE existingInternalDisks[XDEVMAN_MAX_DEVICES];
	XUSHORT existingInternalDisksCount;
	XDURATION deviceWaitDuration = 0;
	XDURATION waitingUnit = X_NDS_OS_Time_Tick_Per_Sec ()/2;
	XULONG ticks_start = 0;
	XSTATUS data_lock_stat = XSTATUS_ERROR;
#ifdef XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
	XBOOL isFlashDeviceReady = XFALSE;
	XBOOL isFlashDeviceError = XFALSE;
	FLASH_FORMAT_REASON isFlashDeviceNeedFormat = FLASH_FORMAT_REASON_NONE;
	XDEVMAN_LOGICAL_DEVICE_HANDLE existingFlashDisks[XDEVMAN_MAX_DEVICES];
	XUSHORT existingFlashDisksCount;
	XDEVMAN_LOGICAL_DEVICE_INFO devInfo;
	XDEVMAN_PROCESS_INFO processInfo;
#endif

	if ((pInternalDeviceHandle == XNULL) || (pFlashDeviceHandle == XNULL)) {
		return XFALSE;
	}

	*pInternalDeviceHandle = XDEVMAN_ILLEGAL_HANDLE;
	*pFlashDeviceHandle = XDEVMAN_ILLEGAL_HANDLE;

	/* SHREK2 - Wait for internal-device and for flash device before continuing initialization */
	deviceWaitDuration = 0;

	/* lock xinit data */
	data_lock_stat = XinitDataLock();
	XERR_OK_GO (data_lock_stat);

	/*First, wait for internal device activation */
	stat = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL,&(existingInternalDisks[0]),&existingInternalDisksCount);
	XDEBUG_ASSERT(stat == XSTATUS_OK);

	/* If internal is not yet connected, wait */
	while ((existingInternalDisksCount == 0) && (deviceWaitDuration < XINIT_MAX_DEVICE_WAIT_TIME)) {
		X_NDS_OS_Time_Delay (waitingUnit);	
		deviceWaitDuration += waitingUnit;
		stat = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL,&(existingInternalDisks[0]),&existingInternalDisksCount);
		XDEBUG_ASSERT(stat == XSTATUS_OK);	
	}

	if (existingInternalDisksCount > 0) {
		/* assume we have only 1 internal device */
		*pInternalDeviceHandle = existingInternalDisks[0];

		/* setDeviceNeed for internal device and wait for it to be active */
		if (DevManClient != XDEVMAN_ILLEGAL_HANDLE) {
			stat = XDEVMAN_SetDeviceNeed(DevManClient,*pInternalDeviceHandle,XDEVMAN_DEVICE_NEED_SHARE);

			ticks_start=X_NDS_OS_Get_Time_In_Ticks ();
			stat = XDEVMAN_WaitForDeviceIsReadyForUser(DevManClient, *pInternalDeviceHandle, XINIT_MAX_DEVICE_WAIT_TIME - deviceWaitDuration);
			deviceWaitDuration += ((X_NDS_OS_Get_Time_In_Ticks ())-ticks_start);
			if (stat == X_OK) {
				isInternalDeviceReady = XTRUE;
			}
			else {
				XDEBUG_LOW_REPORT_0(0u, "Internal device is not ready.");
			}
		}
	}
	else {
		XDEBUG_LOW_REPORT_0(0u, "Internal device is not connected.");
	}

#ifdef XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
	if (isInternalDeviceReady) {
		/* Now wait for flash device activation */
		stat = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_FLASH_INTERNAL,&(existingFlashDisks[0]),&existingFlashDisksCount);
		XDEBUG_ASSERT(stat == XSTATUS_OK);

		/* If Flash is not yet connected, wait */
		while ((existingFlashDisksCount == 0) && (deviceWaitDuration < XINIT_MAX_DEVICE_WAIT_TIME)) {
			X_NDS_OS_Time_Delay (waitingUnit);	
			deviceWaitDuration += waitingUnit;
			stat = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_FLASH_INTERNAL,&(existingFlashDisks[0]),&existingFlashDisksCount);
			XDEBUG_ASSERT(stat == XSTATUS_OK);	
		}

		if (existingFlashDisksCount > 0) {
			/* assume we have only 1 flash device */
			*pFlashDeviceHandle = existingFlashDisks[0];

			while ( (!isFlashDeviceReady) &&
					(!isFlashDeviceError) && 
					(isFlashDeviceNeedFormat == FLASH_FORMAT_REASON_NONE) &&
					(deviceWaitDuration < XINIT_MAX_DEVICE_WAIT_TIME)) 
			{
				stat = XDEVMAN_GetDeviceInfo(*pFlashDeviceHandle, &devInfo);
				XDEBUG_ASSERT(stat == XSTATUS_OK);

				if (devInfo.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE) {
					/* Device is ready. If ForceFormat - set need-format to TRUE */
					if (!XinitForceFormat) {
						isFlashDeviceReady = XTRUE;
					}
					else {
						isFlashDeviceNeedFormat = FLASH_FORMAT_REASON_FORCE;
						XDEBUG_LOW_REPORT_0(0u, "Flash device is ready. Format is forced.");
					}
				}
				else if (devInfo.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT) {
					/* Device is in foreign format. set need-format to TRUE */
					isFlashDeviceNeedFormat = FLASH_FORMAT_REASON_FOREIGN;
				}
				else if (devInfo.nLastErrorStatus != X_OK) {
					/* Device is in error state. If ForceFormat - set need-format to TRUE */
					if (!XinitForceFormat) {
						isFlashDeviceError = XTRUE;
						XDEBUG_LOW_REPORT_0(0u, "Flash device is in error state.");
					}
					else {
						isFlashDeviceNeedFormat = FLASH_FORMAT_REASON_ERROR;
						XDEBUG_LOW_REPORT_0(0u, "Flash device is in error state. Format is forced.");
					}
				}

				if ((!isFlashDeviceReady) &&
					(!isFlashDeviceError) && 
					(isFlashDeviceNeedFormat == FLASH_FORMAT_REASON_NONE)) 
				{
					X_NDS_OS_Time_Delay (waitingUnit);	
					deviceWaitDuration += waitingUnit;
				}
			}

			if (isFlashDeviceNeedFormat != FLASH_FORMAT_REASON_NONE) {
				XDEBUG_LOW_REPORT_1(0u, "Going to format flash device (%d)", isFlashDeviceNeedFormat);
				/* Format the flash, and wait for "active" notification */
				stat = XDEVMAN_SetDefaultProcessInfo(E_XDEVMAN_PROCESS_TYPE_FORMAT, &processInfo);
				XDEBUG_ASSERT(stat == XSTATUS_OK);

				processInfo.type = E_XDEVMAN_PROCESS_TYPE_FORMAT;
				processInfo.data.formatData.nCapabilitiesFlags = XDEVMAN_LD_CAPABILITY_DATABASE;
				processInfo.data.formatData.bRebootRequired = XFALSE;
				processInfo.data.formatData.ePartitionType = E_XPARTITION_TYPE_DATA_ONLY;
				processInfo.data.formatData.bForbidUpdateModificationTime = XTRUE;

				stat = XDEVMAN_RunProcess(*pFlashDeviceHandle, &processInfo);
				XDEBUG_ASSERT(stat == XSTATUS_OK);
			
				/* Now wait for the flash to be formatted */
				if (DevManClient != XDEVMAN_ILLEGAL_HANDLE) {
					stat = XDEVMAN_SetDeviceNeed(DevManClient,*pFlashDeviceHandle,XDEVMAN_DEVICE_NEED_SHARE);

					ticks_start=X_NDS_OS_Get_Time_In_Ticks ();
					stat = XDEVMAN_WaitForDeviceIsReadyForUser(DevManClient, *pFlashDeviceHandle, XINIT_MAX_DEVICE_WAIT_TIME - deviceWaitDuration);
					deviceWaitDuration += ((X_NDS_OS_Get_Time_In_Ticks ())-ticks_start);
					if (stat == X_OK) {
						isFlashDeviceReady = XTRUE;
					}
					else {
						XDEBUG_LOW_REPORT_0(0u, "Flash device is not ready.");
					}
				}
			}
		}
		else {
			XDEBUG_LOW_REPORT_0(0u, "Flash device is not connected.");
		}
	}
#endif

#ifdef XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
	isReady = ((isInternalDeviceReady) && (isFlashDeviceReady));
#else
	isReady = isInternalDeviceReady;
#endif

	XDEBUG_EXIT_POINT;	

	/* unlock xinit data */
	if (data_lock_stat == XSTATUS_OK) {
		XinitDataUnlock();
	}

#ifdef XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
	XDEBUG_LOW_REPORT_3(0u, "isInternalDeviceReady = %d, isFlashDeviceReady = %d, waiting ticks = 0x%x",isInternalDeviceReady, isFlashDeviceReady, deviceWaitDuration);
#else
	XDEBUG_LOW_REPORT_2(0u, "isInternalDeviceReady = %d, waiting ticks = 0x%x",isInternalDeviceReady, deviceWaitDuration);
#endif

	return isReady;
}
