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
#include "xdebug_ng.h"
/* project include files */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "xmwinit.h"
#include "xtv1_037.h"
#include "xt_t048.h"
#include "xporting.h"
#include "xinit.h"
#include "xmwinit.h"
#include "xdebug.h"
#include "xdebug_runtime.h"
#include "xdebug_xinit.h"
#include "xinit_version.h"
#include "xinit_common.h"
#include "xtvser_common.h"
#include "fsm.h"
#ifndef  XTVSER_DISABLE_XTVFS
#include "xtvfsapi.h"
#endif
#ifdef  XTVSER_CONFIG_MW_OPENTV
#include "otvwapi.h"
#endif /* XTVSER_CONFIG_MW_OPENTV */

#ifdef XTVSER_CONFIG_MW_NDS_CORE
#include "xtvmaapi.h"
#include "ms.h"
#include "xinit_common.h"
#include "xinit_version.h"
#include "xtv1_037.h"
#include "xt_t048.h"
#include "xinc_version.h"
#include "x48_version.h"
#include "x37_common_version.h"
#include "xinit_bg_task.h"
#endif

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
#include "xinit_int.h"
#include "pscser_common.h"
#include "xca.h"
#include "caconvert.h"
#include "ppvman.h"
#include "meta_def.h"
#ifndef  XTVSER_DISABLE_XTVFS
#include "xtvfsapi.h"
#endif /*XTVSER_DISABLE_XTVFS */
#include "xutils.h"
#include "xinit_int.h"
#include "x37_common.h"
#include "x37_init.h"

#ifdef XTVSER_FEATURE_HDD_EXTENDER
/* for external storage device*/
#include "x37_ehddmgr.h"
#endif

//#include "seq.h"
#include "rembook.h"
#include "xutil_disk.h"
#include "xinfo.h"
#include "ctlg.h"
#include "pscca.h"
#include "pbag.h"
#include "meta_srv.h"
#ifdef XTVSER_FEATURE_XTAG
#include "xtag.h"
#endif
/*#ifdef XTVSER_CONFIG_MW_OPENTV*/
#include "xdevman_xtv.h"
/*#endif*/
#include "plog.h"
#include "xsetup.h"
#include "xdb.h"
#include "rcm.h"
//#include "meta_srv.h"
#ifdef PTH_ON
#include "pth_general.h"
#endif

#ifdef XTVSER_FEATURE_PMON_ON
#include "pmon_perf.h"
#endif

#ifdef XTVSER_FEATURE_SAM
#include "sam.h"
#include "sam_init.h"
#endif

#ifdef XTVSER_FEATURE_DYNAMIC
#include "dsm_api.h"
#include "xatm.h"
#include "dam.h"
#endif

#ifdef XTVSER_FEATURE_BDL
#include "bdlmgrapi.h"
#include "cnpmon.h"
#include "chunk_stat.h"
#endif /* XTVSER_FEATURE_BDL */

#ifdef XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND
#include "xdevman_xtv.h"
#include "type.h"
#include "power_mgr_interface.h"
#endif
#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
#include "xdevman_int.h"
#endif

#ifdef XTVSER_FEATURE_EMD_SUPPORT
#include "dp_xtvutil.h"
#include "system_common.h"
#include "type.h"
#include "dp_api.h"
#include "apitype.h"
#include "dp_db_planner.h"
#include "xsignup.h"
#endif

#ifdef ENABLE_MIGRATION_OF_FUSION_TO_IVP
#include "fusion_migration.h"
#endif
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* component definition for XDEBUG */
XDEBUG_DEFINE_VAR(XINIT)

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


/* version string for WHAT.COM */


#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
XULONG xdb_memory_size=0;
extern void Initialise_mainarena(void);
#endif


#ifdef XTVSER_MHDK_STBS
#define XTV_PROJECT_COMPONENT_STR	"xinit (MOR)"
#define XINIT_PROJECT_COMPONENT_STR	"xinit (MOR)"
#else
#define XTV_PROJECT_COMPONENT_STR	"xinit (" XTVSER_CONFIG_PROJECT_NAME ")"
#define XINIT_PROJECT_COMPONENT_STR	"xinit (" XTVSER_CONFIG_PROJECT_NAME ")"
#endif


#define XTV_37_COMPONENT_STR            "xinc x37"
#define XTV_48_COMPONENT_STR            "xinc x48"
#define XINC_PROJECT_COMPONENT_STR            "xinc"

/* file name for debug prints */
#define _FILE_NAME_ "XINIT"

/* Initialization steps */
#define XTV_STEP_INIT_STARTED				(XTV_STEP_XMW_STEP_RANGE_START+0x00)
#define XTV_STEP_DISK_CONTENT_PRINTED		(XTV_STEP_XMW_STEP_RANGE_START+0x01)
#define XTV_STEP_PANEL_INITIALIZED			(XTV_STEP_XMW_STEP_RANGE_START+0x02)
#define XTV_STEP_DISKMON_INITIALIZED		(XTV_STEP_XMW_STEP_RANGE_START+0x03)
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
#define XTV_STEP_TA_DISKMON_RUNNING		    (XTV_STEP_XMW_STEP_RANGE_START+0x48)
#define XTV_STEP_TA_EXPIRY					(XTV_STEP_XMW_STEP_RANGE_START+0x49)
#define XTV_STEP_TA_TDATE					(XTV_STEP_XMW_STEP_RANGE_START+0x4A)
#define XTV_STEP_TA_PSC_RCM				    (XTV_STEP_XMW_STEP_RANGE_START+0x4B)
#define XTV_STEP_TA_DISK_POWER				(XTV_STEP_XMW_STEP_RANGE_START+0x4C)
#define XTV_STEP_TA_SCHEDULER				(XTV_STEP_XMW_STEP_RANGE_START+0x4D)
#define XTV_STEP_TA_XQUOTA					(XTV_STEP_XMW_STEP_RANGE_START+0x4E)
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
#define XTV_STEP_TRANSCODE_DISABLED			(XTV_STEP_XMW_STEP_RANGE_START+0xAF)

// intermediate range of steps, to be compatible with old XTV_STEP_XMW_STEP_RANGE_START which was 0xC0
#define XTV_STEP_INTERMEDIATE_RANGE_START   0xC0

#define XTV_STEP_ALARM_INITIALIZED		XTV_STEP_INTERMEDIATE_RANGE_START // should be 0xC0
#define XTV_STEP_DEVMAN_INITIALIZED		(XTV_STEP_INTERMEDIATE_RANGE_START+0x1)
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
/* DVR-Lite new steps */
#define XTV_STEP_ENTER_LIVE_STARTED				(XTV_STEP_INTERMEDIATE_RANGE_START+0x1A)
#define XTV_STEP_BASIC_INIT_STARTED				(XTV_STEP_INTERMEDIATE_RANGE_START+0x1B)
#define XTV_STEP_PREPARE_LIVE_STARTED			(XTV_STEP_INTERMEDIATE_RANGE_START+0x1C)
#define XTV_STEP_XCLIENT_LIVE_PREPARED			(XTV_STEP_INTERMEDIATE_RANGE_START+0x1D)
#define XTV_STEP_OCP_LIVE_PREPARED				(XTV_STEP_INTERMEDIATE_RANGE_START+0x1E)
#define XTV_STEP_XUTIL_LIVE_PREPARED			(XTV_STEP_INTERMEDIATE_RANGE_START+0x20)
#define XTV_STEP_XUTIL_HIGH_LIVE_PREPARED		(XTV_STEP_INTERMEDIATE_RANGE_START+0x21)
#define XTV_STEP_RCM_LIVE_PREPARED				(XTV_STEP_INTERMEDIATE_RANGE_START+0x22)
#define XTV_STEP_PVR_LIVE_PREPARED				(XTV_STEP_INTERMEDIATE_RANGE_START+0x23)
#define XTV_STEP_XCLIENT_LIVE_INITIALIZED		(XTV_STEP_INTERMEDIATE_RANGE_START+0x25)
#define XTV_STEP_OCP_LIVE_INITIALIZED			(XTV_STEP_INTERMEDIATE_RANGE_START+0x26)
#define XTV_STEP_XUTIL_LIVE_INITIALIZED			(XTV_STEP_INTERMEDIATE_RANGE_START+0x27)
#define XTV_STEP_XUTIL_HIGH_LIVE_INITIALIZED	(XTV_STEP_INTERMEDIATE_RANGE_START+0x28)
#define XTV_STEP_RCM_LIVE_INITIALIZED			(XTV_STEP_INTERMEDIATE_RANGE_START+0x29)
#define XTV_STEP_PVR_LIVE_INITIALIZED			(XTV_STEP_INTERMEDIATE_RANGE_START+0x2A)
#define XTV_STEP_XTV_LIVE_PREPARED				(XTV_STEP_INTERMEDIATE_RANGE_START+0x2B)
#define XTV_STEP_XTV_LIVE_InitIALIZED			(XTV_STEP_INTERMEDIATE_RANGE_START+0x2C)
#define XTV_STEP_XTV_BASIC_INIT_DONE			(XTV_STEP_INTERMEDIATE_RANGE_START+0x2D)
#define XTV_STEP_TIME_ARRIVED_LIVE				(XTV_STEP_INTERMEDIATE_RANGE_START+0x2E)
#define XTV_STEP_TUNE_INFO_ARRIVED_LIVE			(XTV_STEP_INTERMEDIATE_RANGE_START+0x30)
#define XTV_STEP_XTV_PVR_PREPARED				(XTV_STEP_INTERMEDIATE_RANGE_START+0x31)
#define XTV_STEP_XCLIENT_PVR_PREPARED			(XTV_STEP_INTERMEDIATE_RANGE_START+0x32)
#define XTV_STEP_XCLIENT_PVR_INITIALIZED		(XTV_STEP_INTERMEDIATE_RANGE_START+0x33)
#define XTV_STEP_OCP_PVR_PREPARED				(XTV_STEP_INTERMEDIATE_RANGE_START+0x34)
#define XTV_STEP_OCP_PVR_INITIALIZED			(XTV_STEP_INTERMEDIATE_RANGE_START+0x35)
#define XTV_STEP_XUTIL_PVR_PREPARED				(XTV_STEP_INTERMEDIATE_RANGE_START+0x36)
#define XTV_STEP_XUTIL_PVR_INITIALIZED			(XTV_STEP_INTERMEDIATE_RANGE_START+0x37)
#define XTV_STEP_XUTIL_HIGH_PVR_PREPARED		(XTV_STEP_INTERMEDIATE_RANGE_START+0x38)
#define XTV_STEP_XUTIL_HIGH_PVR_INITIALIZED		(XTV_STEP_INTERMEDIATE_RANGE_START+0x39)
#define XTV_STEP_RCM_PVR_PREPARED				(XTV_STEP_INTERMEDIATE_RANGE_START+0x3A)
#define XTV_STEP_XPVR_PREPARED_PVR				(XTV_STEP_INTERMEDIATE_RANGE_START+0x3B)
#define XTV_STEP_ENTER_PVR_MODE_STARTED			(XTV_STEP_INTERMEDIATE_RANGE_START+0x3C)
#define XTV_STEP_XPVR_PVR_INITIALIZED			(XTV_STEP_INTERMEDIATE_RANGE_START+0x3D)
#define XTV_STEP_RCM_PVR_INITIALIZED			(XTV_STEP_INTERMEDIATE_RANGE_START+0x3E)
#define XTV_STEP_TIME_ARRIVED_PVR				(XTV_STEP_INTERMEDIATE_RANGE_START+0x40)
#define XTV_STEP_TUNE_INFO_ARRIVED_PVR			(XTV_STEP_INTERMEDIATE_RANGE_START+0x41)
#define XTV_STEP_XTV_PVR_INITIALIZED			(XTV_STEP_INTERMEDIATE_RANGE_START+0x42)
#define XTV_STEP_REGISTERED_TO_DEVMAN			(XTV_STEP_INTERMEDIATE_RANGE_START+0x43)
#define XTV_STEP_DEBUG_LIVE_PREPARED			(XTV_STEP_INTERMEDIATE_RANGE_START+0x44)
#define XTV_STEP_DEBUG_LIVE_STARTED				(XTV_STEP_INTERMEDIATE_RANGE_START+0x45)
#define XTV_STEP_REVERT_TO_LIVE_STARTED			(XTV_STEP_INTERMEDIATE_RANGE_START+0x46)

/* Added to denote XDEVMAN connection manager is initialized */
#define XTV_STEP_XDEVMAN_CON_MGR_INITIALIZED    (XTV_STEP_INTERMEDIATE_RANGE_START+0x47)

#define XTV_STEP_BGTASK_LIVE_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0x52)
#define XTV_STEP_BGTASK_PREPARED_LIVE            (XTV_STEP_INTERMEDIATE_RANGE_START+0x53)
#define XTV_STEP_BGTASK_PREPARED_PVR            (XTV_STEP_INTERMEDIATE_RANGE_START+0x54)
#define XTV_STEP_BGTASK_PVR_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0x55)
#define XTV_STEP_BGTASK_STOPPED_DEVICE            (XTV_STEP_INTERMEDIATE_RANGE_START+0x56)
#define XTV_STEP_BRIDGE_LIVE_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0x58)
#define XTV_STEP_BRIDGE_PREPARED_LIVE            (XTV_STEP_INTERMEDIATE_RANGE_START+0x59)
#define XTV_STEP_BRIDGE_PREPARED_PVR            (XTV_STEP_INTERMEDIATE_RANGE_START+0x5A)
#define XTV_STEP_BRIDGE_PVR_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0x5B)
#define XTV_STEP_BRIDGE_STOPPED_DEVICE            (XTV_STEP_INTERMEDIATE_RANGE_START+0x5C)
#define XTV_STEP_EXPIRY_INITIALIZED					(XTV_STEP_INTERMEDIATE_RANGE_START+0x5D)
#define XTV_STEP_CACONVERT_LIVE_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0x5E)
#define XTV_STEP_CACONVERT_PREPARED_LIVE            (XTV_STEP_INTERMEDIATE_RANGE_START+0x5F)
#define XTV_STEP_CACONVERT_PREPARED_PVR            (XTV_STEP_INTERMEDIATE_RANGE_START+0x61)
#define XTV_STEP_CACONVERT_PVR_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0x62)
#define XTV_STEP_CACONVERT_STOPPED_DEVICE            (XTV_STEP_INTERMEDIATE_RANGE_START+0x63)
#define XTV_STEP_CATALOG_LIVE_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0x64)
#define XTV_STEP_CATALOG_PREPARED_LIVE            (XTV_STEP_INTERMEDIATE_RANGE_START+0x65)
#define XTV_STEP_CATALOG_PREPARED_PVR            (XTV_STEP_INTERMEDIATE_RANGE_START+0x66)
#define XTV_STEP_CATALOG_PVR_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0x67)
#define XTV_STEP_CATALOG_STOPPED_DEVICE            (XTV_STEP_INTERMEDIATE_RANGE_START+0x68)
#define XTV_STEP_CTM_LIVE_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0x69)
#define XTV_STEP_CTM_PREPARED_LIVE            (XTV_STEP_INTERMEDIATE_RANGE_START+0x6A)
#define XTV_STEP_CTM_PREPARED_PVR            (XTV_STEP_INTERMEDIATE_RANGE_START+0x6B)
#define XTV_STEP_CTM_PVR_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0x6C)
#define XTV_STEP_CTM_STOPPED_DEVICE            (XTV_STEP_INTERMEDIATE_RANGE_START+0x6D)
#define XTV_STEP_DEBUG_LIVE_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0x6E)
#define XTV_STEP_EXPIRY_PVR_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0x6F)
#define XTV_STEP_DEBUG_PVR_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0x72)
#define XTV_STEP_DEBUG_PVR_PREPARED            (XTV_STEP_INTERMEDIATE_RANGE_START+0x73)
#define XTV_STEP_DEBUG_STOPPED_DEVICE            (XTV_STEP_INTERMEDIATE_RANGE_START+0x74)
#define XTV_STEP_DISKMON_LIVE_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0x75)
#define XTV_STEP_DISKMON_PREPARED_LIVE            (XTV_STEP_INTERMEDIATE_RANGE_START+0x76)
#define XTV_STEP_DISKMON_PREPARED_PVR            (XTV_STEP_INTERMEDIATE_RANGE_START+0x77)
#define XTV_STEP_DISKMON_PVR_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0x78)
#define XTV_STEP_DISKMON_STOPPED_DEVICE            (XTV_STEP_INTERMEDIATE_RANGE_START+0x79)
#define XTV_STEP_EXPIRY_LIVE_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0x7A)
#define XTV_STEP_EXPIRY_PREPARED_LIVE            (XTV_STEP_INTERMEDIATE_RANGE_START+0x7B)
#define XTV_STEP_EXPIRY_PREPARED_PVR            (XTV_STEP_INTERMEDIATE_RANGE_START+0x7C)
#define XTV_STEP_EXPIRY_STOPPED_DEVICE            (XTV_STEP_INTERMEDIATE_RANGE_START+0x7D)
#define XTV_STEP_HARMONIZER_LIVE_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0x7E)
#define XTV_STEP_HARMONIZER_PREPARED_LIVE            (XTV_STEP_INTERMEDIATE_RANGE_START+0x7F)
#define XTV_STEP_HARMONIZER_PREPARED_PVR            (XTV_STEP_INTERMEDIATE_RANGE_START+0x81)
#define XTV_STEP_HARMONIZER_PVR_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0x82)
#define XTV_STEP_HARMONIZER_STOPPED_DEVICE            (XTV_STEP_INTERMEDIATE_RANGE_START+0x83)
#define XTV_STEP_IMPEXP_LIVE_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0x84)
#define XTV_STEP_IMPEXP_PREPARED_LIVE            (XTV_STEP_INTERMEDIATE_RANGE_START+0x85)
#define XTV_STEP_IMPEXP_PREPARED_PVR            (XTV_STEP_INTERMEDIATE_RANGE_START+0x86)
#define XTV_STEP_IMPEXP_PVR_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0x87)
#define XTV_STEP_IMPEXP_STOPPED_DEVICE            (XTV_STEP_INTERMEDIATE_RANGE_START+0x88)
#define XTV_STEP_MS_LIVE_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0x89)
#define XTV_STEP_MS_PREPARED_LIVE            (XTV_STEP_INTERMEDIATE_RANGE_START+0x8A)
#define XTV_STEP_MS_PREPARED_PVR            (XTV_STEP_INTERMEDIATE_RANGE_START+0x8B)
#define XTV_STEP_MS_PVR_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0x8C)
#define XTV_STEP_MS_STOPPED_DEVICE            (XTV_STEP_INTERMEDIATE_RANGE_START+0x8D)
#define XTV_STEP_MSP_LIVE_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0x8E)
#define XTV_STEP_MSP_PREPARED_LIVE            (XTV_STEP_INTERMEDIATE_RANGE_START+0x8F)
#define XTV_STEP_MSP_PREPARED_PVR            (XTV_STEP_INTERMEDIATE_RANGE_START+0x91)
#define XTV_STEP_MSP_PVR_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0x92)
#define XTV_STEP_MSP_STOPPED_DEVICE            (XTV_STEP_INTERMEDIATE_RANGE_START+0x93)
#define XTV_STEP_PDLSM_LIVE_INITIALIZEDE            (XTV_STEP_INTERMEDIATE_RANGE_START+0x94)
#define XTV_STEP_PDLSM_PREPARED_LIVE            (XTV_STEP_INTERMEDIATE_RANGE_START+0x95)
#define XTV_STEP_PDLSM_PREPARED_PVR            (XTV_STEP_INTERMEDIATE_RANGE_START+0x96)
#define XTV_STEP_PDLSM_PVR_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0x97)
#define XTV_STEP_PDLSM_STOPPED_DEVICE            (XTV_STEP_INTERMEDIATE_RANGE_START+0x98)
#define XTV_STEP_PDM_LIVE_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0x9A)
#define XTV_STEP_PDM_PREPARED_LIVE            (XTV_STEP_INTERMEDIATE_RANGE_START+0x9B)
#define XTV_STEP_PDM_PREPARED_PVR            (XTV_STEP_INTERMEDIATE_RANGE_START+0x9C)
#define XTV_STEP_PDM_PVR_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0x9D)
#define XTV_STEP_PDM_STOPPED_DEVICE            (XTV_STEP_INTERMEDIATE_RANGE_START+0x9E)
#define XTV_STEP_PSCCA_LIVE_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0x9F)
#define XTV_STEP_PSCCA_PREPARED_LIVE            (XTV_STEP_INTERMEDIATE_RANGE_START+0xA1)
#define XTV_STEP_PSCCA_PREPARED_PVR            (XTV_STEP_INTERMEDIATE_RANGE_START+0xA2)
#define XTV_STEP_PSCCA_PVR_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0xA3)
#define XTV_STEP_PSCCA_STOPPED_DEVICE            (XTV_STEP_INTERMEDIATE_RANGE_START+0xA4)
#define XTV_STEP_PVR_STOPPED_DEVICE            (XTV_STEP_INTERMEDIATE_RANGE_START+0xA7)
#define XTV_STEP_RCM_PREPARED_PVR            (XTV_STEP_INTERMEDIATE_RANGE_START+0xAB)
#define XTV_STEP_RCM_STOPPED_DEVICE            (XTV_STEP_INTERMEDIATE_RANGE_START+0xAD)
#define XTV_STEP_REMBOOK_LIVE_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0xAF)
#define XTV_STEP_REMBOOK_PREPARED_LIVE            (XTV_STEP_INTERMEDIATE_RANGE_START+0xB1)
#define XTV_STEP_REMBOOK_PREPARED_PVR            (XTV_STEP_INTERMEDIATE_RANGE_START+0xB2)
#define XTV_STEP_REMBOOK_PVR_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0xB3)
#define XTV_STEP_REMBOOK_STOPPED_DEVICE            (XTV_STEP_INTERMEDIATE_RANGE_START+0xB4)
#define XTV_STEP_SCHEDULER_LIVE_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0xB5)
#define XTV_STEP_SCHEDULER_PREPARED_LIVE            (XTV_STEP_INTERMEDIATE_RANGE_START+0xB6)
#define XTV_STEP_SCHEDULER_PREPARED_PVR            (XTV_STEP_INTERMEDIATE_RANGE_START+0xB7)
#define XTV_STEP_SCHEDULER_PVR_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0xB8)
#define XTV_STEP_SCHEDULER_STOPPED_DEVICE            (XTV_STEP_INTERMEDIATE_RANGE_START+0xB9)
#define XTV_STEP_SEQ_LIVE_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0xBB)
#define XTV_STEP_SEQ_PREPARED_LIVE            (XTV_STEP_INTERMEDIATE_RANGE_START+0xBC)
#define XTV_STEP_SEQ_PREPARED_PVR            (XTV_STEP_INTERMEDIATE_RANGE_START+0xBD)
#define XTV_STEP_SEQ_PVR_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0xBE)
#define XTV_STEP_SEQ_STOPPED_DEVICE            (XTV_STEP_INTERMEDIATE_RANGE_START+0xBF)
#define XTV_STEP_STOP_DEVICE_ACTIVITY_STARTED            (XTV_STEP_INTERMEDIATE_RANGE_START+0xC1)
#define XTV_STEP_XCA_PURCHASE_LIVE_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0xC2)
#define XTV_STEP_XCA_PURCHASE_PREPARED_LIVE            (XTV_STEP_INTERMEDIATE_RANGE_START+0xC3)
#define XTV_STEP_XCA_PURCHASE_PREPARED_PVR            (XTV_STEP_INTERMEDIATE_RANGE_START+0xC4)
#define XTV_STEP_XCA_PURCHASE_PVR_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0xC5)
#define XTV_STEP_XCA_PURCHASE_STOPPED_DEVICE            (XTV_STEP_INTERMEDIATE_RANGE_START+0xC6)
#define XTV_STEP_XCLIENT_PREPARED_PVR            (XTV_STEP_INTERMEDIATE_RANGE_START+0xCA)
#define XTV_STEP_XCLIENT_STOPPED_DEVICE            (XTV_STEP_INTERMEDIATE_RANGE_START+0xCC)
#define XTV_STEP_XDB_LIVE_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0xCE)
#define XTV_STEP_XDB_PREPARED_LIVE            (XTV_STEP_INTERMEDIATE_RANGE_START+0xCF)
#define XTV_STEP_XDB_PREPARED_PVR            (XTV_STEP_INTERMEDIATE_RANGE_START+0xD1)
#define XTV_STEP_XDB_PVR_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0xD2)
#define XTV_STEP_XDB_STOPPED_DEVICE            (XTV_STEP_INTERMEDIATE_RANGE_START+0xD3)
#define XTV_STEP_XPUSH_LIVE_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0xD4)
#define XTV_STEP_XPUSH_PREPARED_LIVE            (XTV_STEP_INTERMEDIATE_RANGE_START+0xD5)
#define XTV_STEP_XPUSH_PREPARED_PVR            (XTV_STEP_INTERMEDIATE_RANGE_START+0xD6)
#define XTV_STEP_XPUSH_PVR_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0xD7)
#define XTV_STEP_XPUSH_STOPPED_DEVICE            (XTV_STEP_INTERMEDIATE_RANGE_START+0xD8)
#define XTV_STEP_XQUOTA_LIVE_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0xDA)
#define XTV_STEP_XQUOTA_PREPARED_LIVE            (XTV_STEP_INTERMEDIATE_RANGE_START+0xDB)
#define XTV_STEP_XQUOTA_PREPARED_PVR            (XTV_STEP_INTERMEDIATE_RANGE_START+0xDC)
#define XTV_STEP_XQUOTA_PVR_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0xDD)
#define XTV_STEP_XQUOTA_STOPPED_DEVICE            (XTV_STEP_INTERMEDIATE_RANGE_START+0xDE)
#define XTV_STEP_XSEMS_LIVE_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0xDF)
#define XTV_STEP_XSEMS_PREPARED_LIVE            (XTV_STEP_INTERMEDIATE_RANGE_START+0xE1)
#define XTV_STEP_XSEMS_PREPARED_PVR            (XTV_STEP_INTERMEDIATE_RANGE_START+0xE2)
#define XTV_STEP_XSEMS_PVR_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0xE3)
#define XTV_STEP_XSEMS_STOPPED_DEVICE            (XTV_STEP_INTERMEDIATE_RANGE_START+0xE4)
#define XTV_STEP_XSETUP_LIVE_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0xE5)
#define XTV_STEP_XSETUP_PREPARED_LIVE            (XTV_STEP_INTERMEDIATE_RANGE_START+0xE6)
#define XTV_STEP_XSETUP_PREPARED_PVR            (XTV_STEP_INTERMEDIATE_RANGE_START+0xE7)
#define XTV_STEP_XSETUP_PVR_INITIALIZED            (XTV_STEP_INTERMEDIATE_RANGE_START+0xE8)
#define XTV_STEP_XSETUP_STOPPED_DEVICE            (XTV_STEP_INTERMEDIATE_RANGE_START+0xE9)
#define XTV_STEP_XUTIL_HIGH_PREPARED_LIVE            (XTV_STEP_INTERMEDIATE_RANGE_START+0xEB)
#define XTV_STEP_XUTIL_HIGH_STOPPED_DEVICE            (XTV_STEP_INTERMEDIATE_RANGE_START+0xEC)
#define XTV_STEP_XUTIL_PREPARED_PVR            (XTV_STEP_INTERMEDIATE_RANGE_START+0xEF)
#define XTV_STEP_XUTIL_STOPPED_DEVICE            (XTV_STEP_INTERMEDIATE_RANGE_START+0xF2)
#define XTV_STEP_SAM_PREPARED_LIVE             (XTV_STEP_INTERMEDIATE_RANGE_START+0xF3)
#define XTV_STEP_SAM_LIVE_INITIALIZED             (XTV_STEP_INTERMEDIATE_RANGE_START+0xF4)
#define XTV_STEP_SAM_PREPARED_PVR             (XTV_STEP_INTERMEDIATE_RANGE_START+0xF5)
#define XTV_STEP_SAM_PVR_INITIALIZED             (XTV_STEP_INTERMEDIATE_RANGE_START+0xF6)
#define XTV_STEP_XTAG_PREPARED_LIVE				(XTV_STEP_INTERMEDIATE_RANGE_START+0xF7)
#define XTV_STEP_XTAG_LIVE_INITIALIZED			(XTV_STEP_INTERMEDIATE_RANGE_START+0xF8)
#define XTV_STEP_XTAG_PREPARED_PVR				(XTV_STEP_INTERMEDIATE_RANGE_START+0xF9)
#define XTV_STEP_XTAG_PVR_INITIALIZED			(XTV_STEP_INTERMEDIATE_RANGE_START+0xFA)
#define XTV_STEP_XTAG_INITIALIZED				(XTV_STEP_INTERMEDIATE_RANGE_START+0xFB)

#define PVR_COMP_TAG			22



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
	/* Both time and si-info already arrived. (relevant for live mode only) */
	E_XINIT_INPUT_TIME_AND_SI_INFO_ARRIVED,
	/* The Live initialization had ended. */
	E_XINIT_INPUT_LIVE_INIT_ENDED,
	/* Clients completed initialization of current mode. */
	E_XINIT_INPUT_CLIENTS_DONE,
	/* The connected disk is capable of PVR activity */
	E_XINIT_INPUT_PVR_DISK,
	/* The PVR initialization had ended. */
	E_XINIT_INPUT_PVR_INIT_ENDED,
	/* The PVR functionality should be stopped (usually due to disk-disconnection) */
	E_XINIT_INPUT_PVR_SHUTDOWN,
	/* Clients should revert to degraded mode */
	E_XINIT_INPUT_REVERT_CLIENTS,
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
	/* Live viewing initialization state */
	E_XINIT_INT_ST_LIVE_INIT,
	/* Live viewing is initialized by external XTV clients */
	E_XINIT_INT_ST_CLIENTS_LIVE_INIT,
	/* Live viewing components were initialized */
	E_XINIT_INT_ST_LIVE_INITIALIZED,
	/* Live mode steady state*/
	E_XINIT_INT_ST_LIVE_MODE,
	/* Live mode failed */
	E_XINIT_INT_ST_LIVE_FAILED,
	/* PVR components initialization state */
	E_XINIT_INT_ST_PVR_INIT,
	/* PVR mode is initialized by external XTV clients */
	E_XINIT_INT_ST_CLIENTS_PVR_INIT,
	/* PVR components initializated */
	E_XINIT_INT_ST_PVR_INITIALIZED,
	/* time arrived state - relevant for PVR components */
	E_XINIT_INT_ST_PVR_TIME_ARRIVED,
	/* SI info arrived state  - relevant for PVR components */
	E_XINIT_INT_ST_PVR_SI_INFO_ARRIVED,
	/* PVR mode steady state */
	E_XINIT_INT_ST_PVR_MODE,
	/* Non-PVR mode steady state */
	E_XINIT_INT_ST_NON_PVR_MODE,
	/* Termination of PVR mode, and then re-initialization of live-viewing mode */
	E_XINIT_INT_ST_REVERT_TO_LIVE,
	/* Termination of PVR mode in external XTV clients */
	E_XINIT_INT_ST_CLIENTS_REVERT_TO_LIVE,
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

typedef struct XINIT_COMMANDS_CLIENT_
{
	XINIT_USER_HANDLE	hUser;
	char				pClientName[XINIT_MAX_CLIENT_NAME_LENGTH];
	XINIT_COMMAND_FUNCS	commandFuncs;
	XULONG				nData;
	XBOOL				nWaitingCalls;
} XINIT_COMMANDS_CLIENT;

#if 0
/* Initialization timer value - from makefile*/
#ifdef XINIT_DEFINE_INIT_TIMEOUT
#define XINIT_MAX_INIT_TIME XINIT_DEFINE_INIT_TIMEOUT
#else /* if not in makefile then timeout is unlimited */
#define XINIT_MAX_INIT_TIME XINIT_UNLIMITED_TIMEOUT
#endif
#endif
/*setting default bitrate to 6.5 (13 is before the SD devision in 2). */
#ifdef XTVSER_CONFIG_PROJECT_FOXTEL
#define XMWINIT_DEFAULT_BITRATE 13
#else
#define XMWINIT_DEFAULT_BITRATE 11
#endif

/* Tags for XTV components - to be used in asynchronous calls */
#define XINIT_TAG_XCLIENT	1
#define XINIT_TAG_XPVR		2
#define XINIT_TAG_XDEBUG	3
#define XINIT_TAG_XUTIL		4
#define XINIT_TAG_XRCM		5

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

#ifdef XINIT_USE_RECOVERY_TASK
PRVFUNC void XinitTaskMain (void *pReserved);
#endif

PRVFUNC XSTATUS XinitPostTaskMsg (XTV_INIT_MSGS msg_type);
PRVFUNC XSTATUS XinitDoLowRecovery (void);
PRVFUNC XSTATUS XinitDoHighRecovery (void);
PRVFUNC XSTATUS XinitDoFSRecovery (void);
#ifdef XTVSER_CONFIG_MW_OPENTV
PRVFUNC XSTATUS XinitDoOtvWrapperRecovery (void);
#endif /* XTVSER_CONFIG_MW_OPENTV */

PRVFUNC XSTATUS XinitNotifyStateChanged (XINIT_STATE new_state);
PRVFUNC XSTATUS XinitNotifyPvrStatus (XINIT_PVR_STATUS pvr_status, XULONG payload);

PRVFUNC void XinitLowInitEntryAction(_in_out_ void *pReserved);
PRVFUNC void XinitHighInitEntryAction(_in_out_ void *pReserved);
PRVFUNC void XinitPvrInitEntryAction(_in_out_ void *pReserved);
PRVFUNC void XinitPvrInitializedEntryAction(_in_out_ void *pReserved);
PRVFUNC void XinitPvrModeEntryAction(_in_out_ void *pReserved);
PRVFUNC void XinitPvrTerminateAction(_in_out_ void *pReserved);

#ifdef UNUSED
PRVFUNC void XinitNonPvrModeEntryAction(_in_out_ void *pReserved);
PRVFUNC void XinitPvrInitActions(XBOOL *pIsDbTimeout);
#endif

PRVFUNC void XinitNonPvrTerminateAction(_in_out_ void *pReserved);
PRVFUNC void XinitRebootRequestTerminateAction(_in_out_ void *pReserved);
PRVFUNC void XinitLowRecoveryEntryAction(_in_out_ void *pReserved);
PRVFUNC void XinitLowRecoveryEntryAction(_in_out_ void *pReserved);
PRVFUNC void XinitHighRecoveryEntryAction(_in_out_ void *pReserved);
PRVFUNC void XinitRebootRequestEntryAction(_in_out_ void *pReserved);

PRVFUNC void XinitLiveInitEntryAction(_in_out_ void *pReserved);
PRVFUNC void XinitLiveInitializedEntryAction(_in_out_ void *pReserved);
PRVFUNC void XinitLiveModeEntryAction(_in_out_ void *pReserved);
PRVFUNC void XinitTimeArrivedLiveEntryAction(_in_out_ void *pReserved);
PRVFUNC void XinitSiInfoArrivedLiveEntryAction(_in_out_ void *pReserved);
PRVFUNC void XinitTimeArrivedPvrEntryAction(_in_out_ void *pReserved);
PRVFUNC void XinitSiInfoArrivedPvrEntryAction(_in_out_ void *pReserved);
PRVFUNC void XinitLiveTerminateAction(_in_out_ void *pReserved);
PRVFUNC void XinitDigiboxModeEntryAction(_in_out_ void *pReserved);
PRVFUNC void XinitLiveFailedEntryAction(_in_out_ void *pReserved);
PRVFUNC void XinitRevertToLiveEntryAction(_in_out_ void *pReserved);
PRVFUNC void XinitClientsLiveInitEntryAction(_in_out_ void *pReserved);
PRVFUNC void XinitClientsPvrInitEntryAction(_in_out_ void *pReserved);
PRVFUNC void XinitContinueRevertToLiveEntryAction(_in_out_ void *pReserved);

#ifdef XTVSER_CONFIG_MW_OPENTV
PRVFUNC void XinitBasicInitActions(void);
#endif

PRVFUNC void XinitPvrModeActions(XBOOL *pIsDbTimeout);
PRVFUNC void XinitLiveInitActions(void);
PRVFUNC XSTATUS XinitLiveModeActions(XBOOL bReversion);
PRVFUNC XSTATUS XinitXTVEnterLiveMode(void);
PRVFUNC XSTATUS XinitXTVBasicInit(void);
PRVFUNC XSTATUS XinitTimeArrivedLiveActions(void);
PRVFUNC XSTATUS XinitSiInfoArrivedLiveActions(void);
PRVFUNC XSTATUS XinitXTVPreparePvrMode (XBOOL *pIsDbTimeout);
PRVFUNC XSTATUS XinitXTVEnterPvrMode (XBOOL *pIsDbTimeout);
PRVFUNC XSTATUS XinitXtvStopDeviceActivity(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, XSTOP_DEVICE_REASON reason);

PRVFUNC XSTATUS XinitFindCommandsClient(XCHAR* pcClientName, XINIT_COMMANDS_CLIENT** ppClient);
PRVFUNC XSTATUS XinitCallClientsToStopDevice(XDEVMAN_PHYSICAL_DEVICE_HANDLE	hPDevice, XINIT_STOP_DEVICE_REASON reason, XBOOL *pbWait);
PRVFUNC XSTATUS XinitCallClientsToEnterMode(XINIT_MODE_BITMASK mode, XBOOL *pbWait);
PRVFUNC XSTATUS XinitHandleOrderlyDisconnection(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice);
PRVFUNC XSTATUS XinitCompleteReversion(XBOOL bStopPVR, XBOOL bStopDevice, XDEVMAN_PHYSICAL_DEVICE_HANDLE hPStoppedDevice);
PRVFUNC XSTATUS XinitCompleteOrderlyDisconnection(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice);

PRVFUNC void XInitEnterModeCallback	(XSYSTEM_MODE_BITMASK 		required_mode,
									 XSTATUS					mode_status,
									 XULONG 					compTag);

PRVFUNC void XInitStopDeviceActivityCallback	(XDEVMAN_LOGICAL_DEVICE_HANDLE 			stopped_device,
												XSTATUS									stop_status,
												XULONG 									compTag);

PRVFUNC void XInitXDevmanCallback	(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice,
									 XDEVMAN_STATE_TYPE eStateType,
									 XUSHORT oldState,
									 XUSHORT newState,
									 XULONG nData);

PRVFUNC XSTATUS XinitDummyCallback(XINIT_STATE new_init_state, XULONG user_data);
void XTV_INIT_ForceInternalDevicesFormat(void);


#ifdef XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT
PRVFUNC XSTATUS XTVFS_EXT2_Init(void);
#endif

#ifdef XTVSER_CONFIG_XPUSH_ON
PUBFUNC XSTATUS XPUSHSEQ_EnterMode (XSYSTEM_MODE_BITMASK	mode,XSYSTEM_MODE_ACTION action, XINIT_CHANGE_MODE_CALLBACK	cb_func,XULONG	compTag);
PUBFUNC XSTATUS XPUSHSEQ_StopDeviceActivity(XDEVMAN_LOGICAL_DEVICE_HANDLE	hDevice, XSTOP_DEVICE_REASON reason, XINIT_STOP_DEVICE_CALLBACK cb_func, XULONG compTag);
#endif

#ifndef XTVSER_DISABLE_XTVFS
PRVFUNC XSTATUS XinitConvertErrorFromXTVFStoXINIT (XTVFSSTATUS Status);
#endif /*XTVSER_DISABLE_XTVFS */

#ifdef XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND
PRVFUNC XSTATUS Xinit_PowMgrCallback(_in_ POWER_STATES power_mode, _in_ POWER_MGR_CLIENT_ID clientid);
#endif
PUBFUNC XSTATUS XINIT_Term (void);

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
extern  XSTATUS RENTAL_EXPIRY_TimeArrived(void);
extern  XSTATUS PSC_RCM_TimeArrived (void);

extern  XSTATUS XUTIL_Lock(void);
extern  XSTATUS PVR_StartRecovery(  _in_ XCATHANDLE         cat_handle);
extern  XSTATUS PVR_InitRecovery(_in_ XCATHANDLE cat_handle);
/*
#if ((defined (XTVSER_CONFIG_PROJECT_FOXTEL)) || (defined (XTVSER_CONFIG_PROJECT_SKYIT)) || (defined (XTVSER_FEATURE_PDL)))
extern  XSTATUS EMH_Init(void);
#endif
*/
extern  XSTATUS XQUOTA_Run(void);
extern  XSTATUS XDEVMAN_Init(void);
/* new for DVR-Lite */
extern	XSTATUS PVR_EnterMode( _in_ XSYSTEM_MODE_BITMASK mode, _in_ XSYSTEM_MODE_ACTION action, _in_ XINIT_CHANGE_MODE_CALLBACK cb, _in_ XULONG tag);
extern	XSTATUS XDEBUG_EnterMode( _in_ XSYSTEM_MODE_BITMASK mode, _in_ XSYSTEM_MODE_ACTION action, _in_ XINIT_CHANGE_MODE_CALLBACK cb, _in_ XULONG tag);
extern	XSTATUS XCLIENT_EnterMode( _in_ XSYSTEM_MODE_BITMASK mode, _in_ XSYSTEM_MODE_ACTION action, _in_ XINIT_CHANGE_MODE_CALLBACK cb, _in_ XULONG tag);
extern	XSTATUS XUTIL_HIGH_EnterMode( _in_ XSYSTEM_MODE_BITMASK mode, _in_ XSYSTEM_MODE_ACTION action, _in_ XINIT_CHANGE_MODE_CALLBACK cb, _in_ XULONG tag);
extern	XSTATUS XUTIL_EnterMode( _in_ XSYSTEM_MODE_BITMASK mode, _in_ XSYSTEM_MODE_ACTION action, _in_ XINIT_CHANGE_MODE_CALLBACK cb, _in_ XULONG tag);
extern	XSTATUS RCM_EnterMode( _in_ XSYSTEM_MODE_BITMASK mode, _in_ XSYSTEM_MODE_ACTION action, _in_ XINIT_CHANGE_MODE_CALLBACK cb, _in_ XULONG tag);
#ifndef XTVSER_DISABLE_XTVFS
extern  XTVFSSTATUS XTVFS_InitOnly(void);
extern  XTVFSSTATUS XTVFS_SetPartitionVisibility( char *pPartPath, XBOOL visible);
#endif /*XTVSER_DISABLE_XTVFS */
XSTATUS XUTIL_HIGH_StopDeviceActivity( _in_	XDEVMAN_LOGICAL_DEVICE_HANDLE	hDevice,
												_in_	XSTOP_DEVICE_REASON				reason,
												_in_	XINIT_STOP_DEVICE_CALLBACK		cb_func,
												_in_	XULONG							compTag);

extern	XSTATUS XCA_PURCHASE_EnterMode( _in_ XSYSTEM_MODE_BITMASK mode, _in_ XSYSTEM_MODE_ACTION action, _in_ XINIT_CHANGE_MODE_CALLBACK cb, _in_ XULONG tag);
extern	XSTATUS CACONVERT_EnterMode( _in_ XSYSTEM_MODE_BITMASK mode, _in_ XSYSTEM_MODE_ACTION action, _in_ XINIT_CHANGE_MODE_CALLBACK cb, _in_ XULONG tag);
extern	XSTATUS XSEMS_EnterMode( _in_ XSYSTEM_MODE_BITMASK mode, _in_ XSYSTEM_MODE_ACTION action, _in_ XINIT_CHANGE_MODE_CALLBACK cb, _in_ XULONG tag);
extern	XSTATUS PSCCA_EnterMode( _in_ XSYSTEM_MODE_BITMASK mode, _in_ XSYSTEM_MODE_ACTION action, _in_ XINIT_CHANGE_MODE_CALLBACK cb, _in_ XULONG tag);
extern	XSTATUS EXPIRY_EnterMode( _in_ XSYSTEM_MODE_BITMASK mode, _in_ XSYSTEM_MODE_ACTION action, _in_ XINIT_CHANGE_MODE_CALLBACK cb, _in_ XULONG tag);
extern	XSTATUS RENTAL_EXPIRY_EnterMode(XSYSTEM_MODE_BITMASK mode,XSYSTEM_MODE_ACTION action,XINIT_CHANGE_MODE_CALLBACK cb_func,XULONG compTag);
extern	XSTATUS SCHEDULER_EnterMode( _in_ XSYSTEM_MODE_BITMASK mode, _in_ XSYSTEM_MODE_ACTION action, _in_ XINIT_CHANGE_MODE_CALLBACK cb, _in_ XULONG tag);
extern	XSTATUS XQUOTA_EnterMode( _in_ XSYSTEM_MODE_BITMASK mode, _in_ XSYSTEM_MODE_ACTION action, _in_ XINIT_CHANGE_MODE_CALLBACK cb, _in_ XULONG tag);

extern	XSTATUS CATALOG_EnterMode( _in_ XSYSTEM_MODE_BITMASK mode, _in_ XSYSTEM_MODE_ACTION action, _in_ XINIT_CHANGE_MODE_CALLBACK cb, _in_ XULONG tag);
extern	XSTATUS XSETUP_EnterMode( _in_ XSYSTEM_MODE_BITMASK mode, _in_ XSYSTEM_MODE_ACTION action, _in_ XINIT_CHANGE_MODE_CALLBACK cb, _in_ XULONG tag);
extern	XSTATUS XDB_EnterMode( _in_ XSYSTEM_MODE_BITMASK mode, _in_ XSYSTEM_MODE_ACTION action, _in_ XINIT_CHANGE_MODE_CALLBACK cb, _in_ XULONG tag);

extern	XSTATUS XDB_StopDeviceActivity( _in_ XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, _in_ XSTOP_DEVICE_REASON reason, _in_ XINIT_STOP_DEVICE_CALLBACK cb_func, _in_ XULONG compTag);
extern	XSTATUS XDEBUG_StopDeviceActivity( _in_ XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, _in_ XSTOP_DEVICE_REASON reason, _in_ XINIT_STOP_DEVICE_CALLBACK cb_func, _in_ XULONG compTag);
extern	XSTATUS XCA_PURCHASE_StopDeviceActivity( _in_ XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, _in_ XSTOP_DEVICE_REASON reason, _in_ XINIT_STOP_DEVICE_CALLBACK cb_func, _in_ XULONG compTag);
extern	XSTATUS RCM_StopDeviceActivity( _in_ XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, _in_ XSTOP_DEVICE_REASON reason, _in_ XINIT_STOP_DEVICE_CALLBACK cb_func, _in_ XULONG compTag);
extern	XSTATUS PVR_StopDeviceActivity( _in_ XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, _in_ XSTOP_DEVICE_REASON reason, _in_ XINIT_STOP_DEVICE_CALLBACK cb_func, _in_ XULONG compTag);
extern	XSTATUS CACONVERT_StopDeviceActivity( _in_ XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, _in_ XSTOP_DEVICE_REASON reason, _in_ XINIT_STOP_DEVICE_CALLBACK cb_func, _in_ XULONG compTag);
extern	XSTATUS XSEMS_StopDeviceActivity( _in_ XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, _in_ XSTOP_DEVICE_REASON reason, _in_ XINIT_STOP_DEVICE_CALLBACK cb_func, _in_ XULONG compTag);
extern	XSTATUS PSCCA_StopDeviceActivity( _in_ XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, _in_ XSTOP_DEVICE_REASON reason, _in_ XINIT_STOP_DEVICE_CALLBACK cb_func, _in_ XULONG compTag);
extern	XSTATUS EXPIRY_StopDeviceActivity( _in_ XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, _in_ XSTOP_DEVICE_REASON reason, _in_ XINIT_STOP_DEVICE_CALLBACK cb_func, _in_ XULONG compTag);
extern	XSTATUS RENTAL_EXPIRY_StopDeviceActivity( _in_ XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, _in_ XSTOP_DEVICE_REASON reason, _in_ XINIT_STOP_DEVICE_CALLBACK cb_func, _in_ XULONG compTag);
extern	XSTATUS SCHEDULER_StopDeviceActivity( _in_ XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, _in_ XSTOP_DEVICE_REASON reason, _in_ XINIT_STOP_DEVICE_CALLBACK cb_func, _in_ XULONG compTag);
extern	XSTATUS XQUOTA_StopDeviceActivity( _in_ XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, _in_ XSTOP_DEVICE_REASON reason, _in_ XINIT_STOP_DEVICE_CALLBACK cb_func, _in_ XULONG compTag);

extern	XSTATUS CATALOG_StopDeviceActivity( _in_ XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, _in_ XSTOP_DEVICE_REASON reason, _in_ XINIT_STOP_DEVICE_CALLBACK cb_func, _in_ XULONG compTag);
extern	XSTATUS XSETUP_StopDeviceActivity( _in_ XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, _in_ XSTOP_DEVICE_REASON reason, _in_ XINIT_STOP_DEVICE_CALLBACK cb_func, _in_ XULONG compTag);
extern	XSTATUS XUTIL_StopDeviceActivity( _in_ XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, _in_ XSTOP_DEVICE_REASON reason, _in_ XINIT_STOP_DEVICE_CALLBACK cb_func, _in_ XULONG compTag);
extern	XSTATUS XCLIENT_StopDeviceActivity( _in_ XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, _in_ XSTOP_DEVICE_REASON reason, _in_ XINIT_STOP_DEVICE_CALLBACK cb_func, _in_ XULONG compTag);
#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
extern XSTATUS CORE_CONN_Notify_XTVMemory_Status(char  status ,  void * PnPDevInfo);
extern XSTATUS CORE_CONN_Notify_XTVSize(unsigned long int  size );
#endif
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
extern XSTATUS PVR_DestroyRcmJob(void);
#endif
extern  XSTATUS XQUOTA_TimeArrived(void);
extern  XSTATUS PVR_TimeArrived(void);
/*Hoping that following prototypes will not be changed. Including PCDBIF.H
 *additionally includes core files which is not required. So externing the APIs
 */
#ifdef XTVSER_FEATURE_PCDB
extern XSTATUS PCDB_Init(void);
extern XSTATUS PCDB_EnterMode(XSYSTEM_MODE_BITMASK mode,XSYSTEM_MODE_ACTION action,\
								XINIT_CHANGE_MODE_CALLBACK cb,XULONG tag);
#endif /*XTVSER_FEATURE_PCDB*/

PRVFUNC void XInitXDevmanCallback	(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice,
									 XDEVMAN_STATE_TYPE eStateType,
									 XUSHORT oldState,
									 XUSHORT newState,
									 XULONG nData);
#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
extern XULONG used;
#endif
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

/* Store 48 statuses */
/* Last run stage received from 48 */
static XINIT_RUN_STAGE Xinit48LastRunStage = E_XINIT_RUN_STAGE_UNDEF;
/* Whether time is available */
static XBOOL XinitTimeAvailable = XFALSE;
/* Whether time is available for live viewing*/
static XBOOL XinitTimeAvailableForLive = XFALSE;
#ifndef XTVSER_FEATURE_SAFE_REMOVAL
/* Whether time is available for live viewing*/
static XBOOL XinitTimeAvailableForPvr = XFALSE;
#endif
/* Whether SI information is available */
static XBOOL XinitSiInfoAvailable = XFALSE;
/* Whether SI information is available for live viewing*/
static XBOOL XinitSiInfoAvailableForLive = XFALSE;
#ifndef XTVSER_FEATURE_SAFE_REMOVAL
/* Whether SI information is available for pvr*/
static XBOOL XinitSiInfoAvailableForPvr = XFALSE;
#endif
/* Whether record is permitted */
static XBOOL XinitRecordPermitted = XFALSE;
/* Whether XTV-component's basic initialization done */
static XBOOL XinitBasicXtvInitDone = XFALSE;
/* Whether a new PVR disk is active, and wasn't handled yet by Xinit */
static XBOOL XinitNewPvrDiskIsActive = XFALSE;
/* Whether initializing of PVR-mode is allowed (currently allowed only once) */
static XBOOL XinitDisableTransitionToPVR = XFALSE;
/* Whether orderly removal of device was completed successfully from Xinit POV */
static XBOOL XinitDeviceWasOrderlyStopped = XFALSE;
/* Whether XINIT_EnableMode function was already called for FULL_PVR mode, by a client (EPG) */
static XBOOL XinitPvrEnabledByClient = XTRUE;

#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
XLONG *mem=NULL;
#endif

#ifdef XTVSER_FEATURE_HDD_EXTENDER
/* Whether a new external HDD disk is active, and wasn't handled yet by Xinit */
static XBOOL XinitNewExternalDiskIsActive = XFALSE;

/* Whether XINIT_EnableMode function was already called for External HDD available ,by a client (EPG) */
static XBOOL XinitExternalHardDiskEnabledByClient = XFALSE;
static XBOOL XinitEhddModeEnabled = XFALSE;

static XDEVMAN_PHYSICAL_DEVICE_HANDLE XinitLastTransferDevice = XDEVMAN_ILLEGAL_HANDLE;
#endif

static XDEVMAN_LOGICAL_DEVICE_HANDLE XinitLastPvrDevice = XDEVMAN_ILLEGAL_HANDLE;
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
static XDEVMAN_LOGICAL_DEVICE_HANDLE XinitLastDBPrimaryDevice = XDEVMAN_ILLEGAL_HANDLE;
#endif /*XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT*/
static XDEVMAN_PHYSICAL_DEVICE_HANDLE XinitOrderlyRemovedDevice = XDEVMAN_ILLEGAL_HANDLE;

/* callback function data - TODO: make this an array / add remove callback function */
static XINIT_STATE_NOTIFY_FUNC  XinitCallbackFunction [XINIT_MAX_CLIENTS] = {XNULL,};
static XULONG  XinitCallbackUserData [XINIT_MAX_CLIENTS] = {0,};

/* external callback function data */
static XINIT_RECOVERY_STATUS_NOTIFY_FUNC  XinitRecoveryCallbackFunction = XNULL;
static XULONG  XinitRecoveryCallbackUserData = 0;

/* external callback function data for error notifications */
static XINIT_PVR_STATUS_NOTIFY_FUNC  XinitPvrStatusCallbackFunction = XNULL;
static XULONG  XinitPvrStatusCallbackUserData = 0;
static XINIT_PVR_STATUS XinitLastPvrStatus = E_XINIT_PVR_STATUS_NONE;

/* elapsed time within XTV initialization, currently calculated only for disk related activities */
static XDURATION XinitElapsedInitDuration = 0;

#ifdef XINIT_USE_RECOVERY_TASK
/* Handle of internal recovery task */
static XULONG XinitTaskHandle = 0;
#endif

/* semaphore for protecting XINIT FSM access */
static void *XinitFsmSem = XNULL;
/* semaphore for protecting XINIT data access this semaphore must NOT lock the FSM semaphore!!!*/
static void *XinitDataSem = XNULL;

/* handle of finite state machine */
static XHANDLE		XinitFsm = 0;

/* client handle to device manager (for disk notifications). */
static XDEVMAN_USER_HANDLE DevManClient = XDEVMAN_ILLEGAL_HANDLE;

static XINIT_COMMANDS_CLIENT XinitCommandsClients[XINIT_MAX_CLIENTS];
static XINIT_USER_HANDLE NextUserHandle;
static XINIT_MODE_BITMASK CurrentMode;

#ifdef XTVSER_CONFIG_MW_OPENTV

/*to check if init was called and run*/
static XBOOL XINIT_XTV_Init_flag = XFALSE;
#endif

static XBOOL XINIT_XTV_Init_Live_flag = XFALSE;
static XBOOL XINIT_XTV_Run_flag = XFALSE;

static XCLIENT_ID XTV_client_ID;
/* to check if XTV/MDI was terminated */
static XBOOL Is_XTV_Terminated = XFALSE;
static XBOOL Is_MD_Term_Done   = XFALSE;

static XBOOL is_ms_initiated   = XFALSE;


#ifdef XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
static XBOOL XinitForceFormat = XFALSE; /* currently relevant for Flash device only */
#endif

#ifdef UNUSED
static unsigned short  g_RcmAlreadyRun = 0;
static unsigned short  g_IsTimeArrived = 0;
#endif

static XBOOL bIsPvrDevActivityStopped = XFALSE;

static XBOOL bPartitionVisibilty = XFALSE;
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
		E_XINIT_INPUT_HIGH_INIT_ENDED,			/* input */
		E_XINIT_INT_ST_LIVE_INIT,				/* new state */
		(FSM_ACTION)XinitLiveInitEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_LIVE_INIT,           			/* state */
		E_XINIT_INPUT_LIVE_INIT_ENDED,					/* input */
		E_XINIT_INT_ST_CLIENTS_LIVE_INIT,				/* new state */
		(FSM_ACTION)XinitClientsLiveInitEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_CLIENTS_LIVE_INIT,           	/* state */
		E_XINIT_INPUT_CLIENTS_DONE,						/* input */
		E_XINIT_INT_ST_LIVE_INITIALIZED,				/* new state */
		(FSM_ACTION)XinitLiveInitializedEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_LIVE_INITIALIZED,        /* state */
		E_XINIT_INPUT_PVR_DISK,					/* input */
		E_XINIT_INT_ST_PVR_INIT,				/* new state */
		(FSM_ACTION)XinitPvrInitEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_LIVE_INITIALIZED,			/* state */
		E_XINIT_INPUT_48_TIME_ARRIVED,              /* input */
		E_XINIT_INT_ST_LIVE_INITIALIZED,				/* new state */
		(FSM_ACTION)XinitTimeArrivedLiveEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_LIVE_INITIALIZED,				/* state */
		E_XINIT_INPUT_48_SI_INFO_ARRIVED,				/* input */
		E_XINIT_INT_ST_LIVE_INITIALIZED,				/* new state */
		(FSM_ACTION)XinitSiInfoArrivedLiveEntryAction ),/* action */

	E(  E_XINIT_INT_ST_LIVE_INITIALIZED,           	/* state */
		E_XINIT_INPUT_TIME_AND_SI_INFO_ARRIVED,		/* input */
		E_XINIT_INT_ST_LIVE_MODE,					/* new state */
		(FSM_ACTION)XinitLiveModeEntryAction ),		/* action */

	E(  E_XINIT_INT_ST_LIVE_MODE,           	/* state */
		E_XINIT_INPUT_PVR_DISK,					/* input */
		E_XINIT_INT_ST_PVR_INIT,				/* new state */
		(FSM_ACTION)XinitPvrInitEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_PVR_INIT,           				/* state */
		E_XINIT_INPUT_PVR_INIT_ENDED,					/* input */
		E_XINIT_INT_ST_CLIENTS_PVR_INIT,				/* new state */
		(FSM_ACTION)XinitClientsPvrInitEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_CLIENTS_PVR_INIT,           			/* state */
		E_XINIT_INPUT_CLIENTS_DONE,						/* input */
		E_XINIT_INT_ST_PVR_INITIALIZED,					/* new state */
		(FSM_ACTION)XinitPvrInitializedEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_PVR_INITIALIZED,			 	/* state */
		E_XINIT_INPUT_48_TIME_ARRIVED,              /* input */
		E_XINIT_INT_ST_PVR_TIME_ARRIVED,			/* new state */
		(FSM_ACTION)XinitTimeArrivedPvrEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_PVR_TIME_ARRIVED,    			/* state */
		E_XINIT_INPUT_48_SI_INFO_ARRIVED,				/* input */
		E_XINIT_INT_ST_PVR_SI_INFO_ARRIVED,				/* new state */
		(FSM_ACTION)XinitSiInfoArrivedPvrEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_PVR_SI_INFO_ARRIVED, /* state */
		E_XINIT_INPUT_48_RECORD_PERMITTED,	/* input */
		E_XINIT_INT_ST_PVR_MODE,			/* new state */
		(FSM_ACTION)XinitPvrModeEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_PVR_INIT,           			/* state */
		E_XINIT_INPUT_PVR_SHUTDOWN,					/* input */
		E_XINIT_INT_ST_REVERT_TO_LIVE,				/* new state */
		(FSM_ACTION)XinitRevertToLiveEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_PVR_INITIALIZED,			 	/* state */
		E_XINIT_INPUT_PVR_SHUTDOWN,					/* input */
		E_XINIT_INT_ST_REVERT_TO_LIVE,				/* new state */
		(FSM_ACTION)XinitRevertToLiveEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_PVR_TIME_ARRIVED,    		/* state */
		E_XINIT_INPUT_PVR_SHUTDOWN,					/* input */
		E_XINIT_INT_ST_REVERT_TO_LIVE,				/* new state */
		(FSM_ACTION)XinitRevertToLiveEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_PVR_SI_INFO_ARRIVED,			/* state */
		E_XINIT_INPUT_PVR_SHUTDOWN,					/* input */
		E_XINIT_INT_ST_REVERT_TO_LIVE,				/* new state */
		(FSM_ACTION)XinitRevertToLiveEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_PVR_MODE,					/* state */
		E_XINIT_INPUT_PVR_SHUTDOWN,					/* input */
		E_XINIT_INT_ST_REVERT_TO_LIVE,				/* new state */
		(FSM_ACTION)XinitRevertToLiveEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_REVERT_TO_LIVE,           		/* state */
		E_XINIT_INPUT_LIVE_INIT_ENDED,					/* input */
		E_XINIT_INT_ST_LIVE_INITIALIZED,				/* new state */
		(FSM_ACTION)XinitLiveInitializedEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_REVERT_TO_LIVE,           		/* state */
		E_XINIT_INPUT_REVERT_CLIENTS,					/* input */
		E_XINIT_INT_ST_CLIENTS_REVERT_TO_LIVE,			/* new state */
		(FSM_ACTION)XinitClientsLiveInitEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_CLIENTS_REVERT_TO_LIVE,				/* state */
		E_XINIT_INPUT_CLIENTS_DONE,							/* input */
		E_XINIT_INT_ST_REVERT_TO_LIVE,						/* new state */
		(FSM_ACTION)XinitContinueRevertToLiveEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_REVERT_TO_LIVE,					/* state */
		E_XINIT_INPUT_PERSISTENT_FATAL_ERROR,			/* input */
		E_XINIT_INT_ST_LIVE_FAILED,						/* new state */
		(FSM_ACTION)XinitLiveFailedEntryAction ),		/* action */

	E(  E_XINIT_INT_ST_PVR_TIME_ARRIVED,		/* state */
		E_XINIT_INPUT_48_TERM,					/* input */
		E_XINIT_INT_ST_NONE,					/* new state */
		(FSM_ACTION)XinitPvrTerminateAction ),/* action */

	E(  E_XINIT_INT_ST_PVR_MODE,			/* state */
		E_XINIT_INPUT_48_TERM,				/* input */
		E_XINIT_INT_ST_NONE,				/* new state */
		(FSM_ACTION)XinitPvrTerminateAction ),/* action */

	E(  E_XINIT_INT_ST_LIVE_MODE,			/* state */
		E_XINIT_INPUT_48_TERM,				/* input */
		E_XINIT_INT_ST_NONE,				/* new state */
		(FSM_ACTION)XinitLiveTerminateAction ),/* action */

	E(  E_XINIT_INT_ST_REVERT_TO_LIVE,		/* state */
		E_XINIT_INPUT_48_TERM,				/* input */
		E_XINIT_INT_ST_NONE,				/* new state */
		(FSM_ACTION)XinitPvrTerminateAction ),/* action */

	E(  E_XINIT_INT_ST_LIVE_FAILED,			/* state */
		E_XINIT_INPUT_48_TERM,				/* input */
		E_XINIT_INT_ST_NONE,				/* new state */
		(FSM_ACTION)XinitLiveTerminateAction ),/* action */

	E(  E_XINIT_INT_ST_NON_PVR_MODE,			/* state */
		E_XINIT_INPUT_48_TERM,					/* input */
		E_XINIT_INT_ST_NONE,					/* new state */
		(FSM_ACTION)XinitNonPvrTerminateAction ),/* action */

	E(  E_XINIT_INT_ST_RECOVERY_FAILED,				/* state */
		E_XINIT_INPUT_48_TERM,						/* input */
		E_XINIT_INT_ST_NONE,						/* new state */
		(FSM_ACTION)XinitNonPvrTerminateAction ),/* action */

	E(  E_XINIT_INT_ST_REBOOT_REQUEST,				/* state */
		E_XINIT_INPUT_48_TERM,						/* input */
		E_XINIT_INT_ST_NONE,						/* new state */
		(FSM_ACTION)XinitRebootRequestTerminateAction ),/* action */

	E(  E_XINIT_INT_ST_PVR_TIME_ARRIVED,		/* state */
		E_XINIT_INPUT_37_TERM,					/* input */
		E_XINIT_INT_ST_NONE,					/* new state */
		(FSM_ACTION)XinitPvrTerminateAction ),/* action */

	E(  E_XINIT_INT_ST_LIVE_MODE,				/* state */
		E_XINIT_INPUT_37_TERM,					/* input */
		E_XINIT_INT_ST_NONE,					/* new state */
		(FSM_ACTION)XinitLiveTerminateAction ),/* action */

	E(  E_XINIT_INT_ST_PVR_MODE,				/* state */
		E_XINIT_INPUT_37_TERM,					/* input */
		E_XINIT_INT_ST_NONE,					/* new state */
		(FSM_ACTION)XinitPvrTerminateAction ),/* action */

	E(  E_XINIT_INT_ST_REVERT_TO_LIVE,		/* state */
		E_XINIT_INPUT_37_TERM,				/* input */
		E_XINIT_INT_ST_NONE,				/* new state */
		(FSM_ACTION)XinitPvrTerminateAction ),/* action */

	E(  E_XINIT_INT_ST_LIVE_FAILED,			/* state */
		E_XINIT_INPUT_37_TERM,				/* input */
		E_XINIT_INT_ST_NONE,				/* new state */
		(FSM_ACTION)XinitLiveTerminateAction ),/* action */

	E(  E_XINIT_INT_ST_NON_PVR_MODE,				/* state */
		E_XINIT_INPUT_37_TERM,						/* input */
		E_XINIT_INT_ST_NONE,						/* new state */
		(FSM_ACTION)XinitNonPvrTerminateAction ),/* action */

	E(  E_XINIT_INT_ST_RECOVERY_FAILED,				/* state */
		E_XINIT_INPUT_37_TERM,						/* input */
		E_XINIT_INT_ST_NONE,						/* new state */
		(FSM_ACTION)XinitNonPvrTerminateAction ),/* action */

	E(  E_XINIT_INT_ST_REBOOT_REQUEST,				/* state */
		E_XINIT_INPUT_37_TERM,						/* input */
		E_XINIT_INT_ST_NONE,						/* new state */
		(FSM_ACTION)XinitRebootRequestTerminateAction ),/* action */

	E(  E_XINIT_INT_ST_HIGH_INIT,					/* state */
		E_XINIT_INPUT_LOW_RECOVERY_NEEDED,			/* input */
		E_XINIT_INT_ST_LOW_LEVEL_RECOVERY,			/* new state */
		(FSM_ACTION)XinitLowRecoveryEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_PVR_INIT,		   			/* state */
		E_XINIT_INPUT_HIGH_RECOVERY_NEEDED,			/* input */
		E_XINIT_INT_ST_HIGH_LEVEL_RECOVERY,			/* new state */
		(FSM_ACTION)XinitHighRecoveryEntryAction ),/* action */

	E(  E_XINIT_INT_ST_LOW_LEVEL_RECOVERY,			/* state */
		E_XINIT_INPUT_LOW_RECOVERY_SUCCEEDED,		/* input */
		E_XINIT_INT_ST_REBOOT_REQUEST,				/* new state */
		(FSM_ACTION)XinitRebootRequestEntryAction ), /* action */

	E(  E_XINIT_INT_ST_HIGH_LEVEL_RECOVERY,			/* state */
		E_XINIT_INPUT_HIGH_RECOVERY_SUCCEEDED,		/* input */
		E_XINIT_INT_ST_REBOOT_REQUEST,				/* new state */
		(FSM_ACTION)XinitRebootRequestEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_LOW_LEVEL_RECOVERY,			/* state */
		E_XINIT_INPUT_RECOVERY_FAILED,				/* input */
		E_XINIT_INT_ST_RECOVERY_FAILED,				/* new state */
		(FSM_ACTION)XinitDigiboxModeEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_HIGH_LEVEL_RECOVERY,			/* state */
		E_XINIT_INPUT_RECOVERY_FAILED,				/* input */
		E_XINIT_INT_ST_RECOVERY_FAILED,				/* new state */
		(FSM_ACTION)XinitRevertToLiveEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_HIGH_INIT,					/* state */
		E_XINIT_INPUT_PERSISTENT_FATAL_ERROR,		/* input */
		E_XINIT_INT_ST_NON_PVR_MODE,				/* new state */
		(FSM_ACTION)XinitDigiboxModeEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_LIVE_INIT,					/* state */
		E_XINIT_INPUT_PERSISTENT_FATAL_ERROR,		/* input */
		E_XINIT_INT_ST_LIVE_FAILED,					/* new state */
		(FSM_ACTION)XinitLiveFailedEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_LIVE_INITIALIZED,		/* state */
		E_XINIT_INPUT_PERSISTENT_FATAL_ERROR,	/* input */
		E_XINIT_INT_ST_LIVE_FAILED,				/* new state */
		(FSM_ACTION)XinitLiveFailedEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_LIVE_MODE,				/* state */
		E_XINIT_INPUT_PERSISTENT_FATAL_ERROR,	/* input */
		E_XINIT_INT_ST_LIVE_FAILED,				/* new state */
		(FSM_ACTION)XinitLiveFailedEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_PVR_INIT,				/* state */
		E_XINIT_INPUT_PERSISTENT_FATAL_ERROR,	/* input */
		E_XINIT_INT_ST_REVERT_TO_LIVE,				/* new state */
		(FSM_ACTION)XinitRevertToLiveEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_PVR_INITIALIZED,			/* state */
		E_XINIT_INPUT_PERSISTENT_FATAL_ERROR,	/* input */
		E_XINIT_INT_ST_REVERT_TO_LIVE,				/* new state */
		(FSM_ACTION)XinitRevertToLiveEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_PVR_TIME_ARRIVED,			/* state */
		E_XINIT_INPUT_PERSISTENT_FATAL_ERROR,		/* input */
		E_XINIT_INT_ST_REVERT_TO_LIVE,				/* new state */
		(FSM_ACTION)XinitRevertToLiveEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_PVR_SI_INFO_ARRIVED,			/* state */
		E_XINIT_INPUT_PERSISTENT_FATAL_ERROR,		/* input */
		E_XINIT_INT_ST_REVERT_TO_LIVE,				/* new state */
		(FSM_ACTION)XinitRevertToLiveEntryAction ),	/* action */

	E(  E_XINIT_INT_ST_PVR_MODE,					/* state */
		E_XINIT_INPUT_PERSISTENT_FATAL_ERROR,		/* input */
		E_XINIT_INT_ST_REVERT_TO_LIVE,				/* new state */
		(FSM_ACTION)XinitRevertToLiveEntryAction ),	/* action */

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
/** @brief Called by the MW to initiate XTV running stage.
    @param[in] run_stage The running stage the MW is triggering.
    @param[in] reserved Reserved for future use.
    @return XSTATUS_OK if XTV had finished that running stage successfully and synchronously.
    @return XSTATUS_ASYNCHRONOUS if XTV will execute that stage asynchronously. In this case, once XTV
	had finished, it will call XINIT_XTVServicesMWRunStageCompleted()

    @Called_By Middleware
*/
XSTATUS XINIT_MWXTVServicesEnterRunStage(_in_	XINIT_RUN_STAGE	run_stage,		/* \XRPC IN */
										_in_	void			*reserved		/* \XRPC IN */ )
/*===========================================================================*/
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
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
			if (Xinit48LastRunStage != E_XINIT_RUN_STAGE_DRIVERS_READY)
			{
				XDEBUG_ASSERT_ZERO("Late run stage reached before early run stage \n");
				XERR_RAISE(stat, XSTATUS_PARAM_ERROR);
			}
#endif
			FSM_Input (XinitFsm, E_XINIT_INPUT_48_HIGH_INIT);
#else
			stat = X48_XTVServicesMWInit();
			XDEBUG_ASSERT(stat == XSTATUS_OK);
#endif /* CDI */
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

	XDEBUG_APIEXIT_2(0u,": finished. run_stage = %d, stat = 0x%x", run_stage, stat );
	return stat;
}

XSTATUS XINIT_XTV_EnterRunStage(XINIT_XTV_RUN_STAGE		xtv_run_stage,
								void					*reserved)
{
	/* This function handles state transitions which are triggered by XTV */

	XDEBUG_DEFINE_FUNC(XINIT_XTV_EnterRunStage)

	XSTATUS stat = XSTATUS_OK;
	XSTATUS lock_stat = XSTATUS_ERROR;
	XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice = XDEVMAN_ILLEGAL_HANDLE;
	XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice = XDEVMAN_ILLEGAL_HANDLE;
	XDEVMAN_LOGICAL_DEVICE_INFO deviceInfo;
	XMESSAGE_INFO* msg_info = (XMESSAGE_INFO*)reserved;
	XUSHORT internal_state = E_XINIT_INT_ST_NONE; /* internal FSM state */
	int i;
	XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO pysProcessInfo;
	XINIT_USER_HANDLE hXinitUser;
	XBOOL bWait = XFALSE;
	XSTATUS data_lock_stat = XSTATUS_ERROR;
	XDEVMAN_POWER_SAVE_MODE ePowerSaveMode;

	XDEBUG_APIENTER_0(0u, "[-]");

	/* lock xinit module */
	lock_stat = XinitFsmLock();
	XERR_OK_GO (lock_stat);

	XDEBUG_LOW_REPORT_1(0u,"Entering run stage: %d ",xtv_run_stage );

	switch ( xtv_run_stage) {
		case E_XINIT_XTV_RUN_STAGE_PVR_ENABLED:

			XinitPvrEnabledByClient = XTRUE;
			XDEBUG_LOW_REPORT_0(0u,"PVR-mode is now enabled");

			/* if a PVR-disk is already connected - trigger PVR-mode initialization. Otherwise - do nothing. */
			if (XinitNewPvrDiskIsActive)
			{

#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
				if (mem == NULL)
				{

						stat= CORE_CONN_Notify_XTVSize(xdb_memory_size + XMALLOC_RCM_MEMORY_CONFG + XMALLOC_PVR_MEMORY_CONFG);

						if(stat == X_OK)
						{
							mem =(char*)APIPseudoMalloc( xdb_memory_size + XMALLOC_RCM_MEMORY_CONFG + XMALLOC_PVR_MEMORY_CONFG);
						}
				}
#endif



				XDEBUG_LOW_REPORT_0(0u,"A PVRable disk is already connected. trigger PVR.");
				stat = FSM_Input (XinitFsm, E_XINIT_INPUT_PVR_DISK);
				XERR_OK_GO (stat);
			}
			break;

		#ifdef XTVSER_FEATURE_HDD_EXTENDER
		case E_XINIT_XTV_RUN_STAGE_EXTERNAL_HDD_ENABLED:

			XinitExternalHardDiskEnabledByClient = XTRUE;
			XDEBUG_LOW_REPORT_0(0u,"eHDD-mode is now enabled");

			/* if an External-disk is already connected - Activate Content Transfer Manager. Otherwise - do nothing. */
			if (XinitNewExternalDiskIsActive && (XinitEhddModeEnabled == XFALSE)) {
				XDEBUG_LOW_REPORT_0(0u,"An External Disk is already connected. Activating eHDDMGR.");
				stat = eHDDMGR_UseDevice(XinitLastTransferDevice, (XULONG )e_Activate_eHDD);
				XinitEhddModeEnabled = XTRUE;
			}
			break;

		#endif

		case E_XINIT_XTV_RUN_STAGE_HIGH_INIT:
			/* start high-level and live-mode initializations - for HDI platforms.
			(for CDI - this is already done on E_XINIT_RUN_STAGE_MW_READY input in XINIT_MWXTVServicesEnterRunStage function). */
			FSM_Input (XinitFsm, E_XINIT_INPUT_48_HIGH_INIT);
			break;
		case E_XINIT_XTV_RUN_STAGE_DISK_AVAILABLE:
			hDevice = (XDEVMAN_LOGICAL_DEVICE_HANDLE)(msg_info->l[0]);

                       /* Set power-save-mode for this device */
			if ((XBOOL)XTVSER_DEFAULT_DISK_POWER_SAVE_MODE == XTRUE) {
				ePowerSaveMode = E_XDEVMAN_POWER_SAVE_MODE_ON;
			}
			else {
				ePowerSaveMode = E_XDEVMAN_POWER_SAVE_MODE_OFF;
			}
			stat = XDEVMAN_SetPowerSaveMode(hDevice, ePowerSaveMode);
			XERR_OK_GO (stat);

			/* A new disk is active. check its capabilities */
			stat = XDEVMAN_GetDeviceInfo(hDevice, &deviceInfo);
			XDEBUG_LOW_REPORT_2(0U,"DEV[0x%x]::CAP[0x%x]",hDevice,deviceInfo.nCapabilitiesFlags);
			if (stat == X_OK) {
				/* If the device has PVR & DB capabilities - trigger the PVR mode */
				if ((deviceInfo.nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_PVR) /*&& (deviceInfo.nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_DATABASE)*/) {
					/* check if PVR-mode is disabled */
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
                    XinitDisableTransitionToPVR = XFALSE;
#endif
					if (!XinitDisableTransitionToPVR)
					{
						XDEBUG_LOW_REPORT_0(0u,"The new disk is PVRable. trigger PVR.");
						XinitNewPvrDiskIsActive = XTRUE;
						XinitLastPvrDevice = hDevice;
						/* reset the last-error, if needed */
						if (XinitLastPvrStatus == E_XINIT_PVR_STATUS_NON_PVR_DISK)
						{
							XinitLastPvrStatus = E_XINIT_PVR_STATUS_NONE;
						}
						/*Prabhu-11-05-2011: Commented the below two statements of deviceman for the
						 * CQ869790. After analysis these statements are not needed during initialization
						 */

						/* Hold the device during init process */
						/* stat = XDEVMAN_SetDeviceNeed(DevManClient, hDevice, XDEVMAN_DEVICE_NEED_SHARE); */
						/* wait for device to be ready before starting PVR mode */
						/* stat = XDEVMAN_WaitForDeviceIsReadyForUser(DevManClient, hDevice, XINIT_MAX_DEVICE_WAIT_TIME); */

					    if (stat != X_OK)
						{
							XDEBUG_LOW_REPORT_1(0u, "Connected device is not ready, stat = %d", stat);
						}
						else
						{
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
							XinitPvrEnabledByClient = XTRUE;
#endif
    		                 if (XinitPvrEnabledByClient)
							{
#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
								if (mem == NULL)
								{
									stat= CORE_CONN_Notify_XTVSize(xdb_memory_size + XMALLOC_RCM_MEMORY_CONFG + XMALLOC_PVR_MEMORY_CONFG);
									if(stat == X_OK)
									{
										mem =(char*)APIPseudoMalloc( xdb_memory_size + XMALLOC_RCM_MEMORY_CONFG + XMALLOC_PVR_MEMORY_CONFG);

									}
								}
								XDEVMAN_PHYSICAL_DEVICE *pPDevice;
								XDEVMAN_LOGICAL_DEVICE *pLDevice;
								void* PnPDevInfo;
								XSTATUS retStat = XSTATUS_OK;
								retStat = XDEVMAN_GetLogicalDevice(hDevice,&pPDevice,&pLDevice);
								if ( (retStat == XSTATUS_OK) && (pPDevice!=XNULL))
								{
										PnPDevInfo = XDEV_DISCOVERY_RetrivePnpDeviceInfo(pPDevice->hPDevice,XTRUE);
										CORE_CONN_Notify_XTVMemory_Status(stat, PnPDevInfo);

								}

#endif
								stat = FSM_Input (XinitFsm, E_XINIT_INPUT_PVR_DISK);
								XERR_OK_GO (stat);
                		    }
						}
					}
					else
					{
						/* PVR-mode already triggered before.
						Distinguish between 2 possible situations:
						1. PVR-mode is currently initialized/active. In this case this is just a duplicate notification
						(possible, in case this device was both queried by Xinit on boot time, and also Xdevman send a notification on it),
						and should be ignored.
						2. PVR-mode is currently not active. Since we don't support re-initialization of PVR, we don't trigger PVR again, and we should notify
						the client about it. */

						stat = FSM_GetState(XinitFsm, &internal_state);
						XERR_OK_GO (stat);

						switch (internal_state) {
							case E_XINIT_INT_ST_PVR_INIT:
							case E_XINIT_INT_ST_PVR_INITIALIZED:
							case E_XINIT_INT_ST_PVR_TIME_ARRIVED:
							case E_XINIT_INT_ST_PVR_SI_INFO_ARRIVED:
							case E_XINIT_INT_ST_PVR_MODE:
								/*	The current state is already PVR initialization/steady-state.
									So just ignore this device's notification */
								XDEBUG_LOW_REPORT_0(0u,"Got active notification on PVR-capable device, but PVR is already triggered. ignore this device.");
								break;
							default:
						                XinitNotifyPvrStatus(E_XINIT_PVR_STATUS_DISABLED, hDevice);
						                XDEBUG_LOW_REPORT_0(0u,"The new disk is PVR-capable but PVR-mode is currently disabled. ignore.");
								break;
						}
					}

				}
#ifdef XTVSER_FEATURE_HDD_EXTENDER
				else if (deviceInfo.nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE){

					XinitNewExternalDiskIsActive = XTRUE;

					XinitLastTransferDevice = (XDEVMAN_PHYSICAL_DEVICE_HANDLE)(msg_info->l[0]);

					if(XinitExternalHardDiskEnabledByClient && (XinitEhddModeEnabled == XFALSE)){
							XDEBUG_LOW_REPORT_0(0u,"An eHDD mode is already enabled by client. Activating eHDDMGR.");
							stat = eHDDMGR_UseDevice(hDevice, (XULONG )e_Activate_eHDD);
							XinitEhddModeEnabled = XTRUE;
						}
				}
#endif /*XTVSER_FEATURE_HDD_EXTENDER*/
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
				else if (deviceInfo.nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_DATABASE)
				{
					XinitLastDBPrimaryDevice = hDevice;
					XDEBUG_LOW_REPORT_1(0u,"The new Logical device[%d] is DB-capable.",hDevice);
				}
#endif /*XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT*/
				else
				{
					XinitNotifyPvrStatus(E_XINIT_PVR_STATUS_NON_PVR_DISK, hDevice);
					XDEBUG_LOW_REPORT_0(0u,"The new disk is not PVR-capable. ignore.");
				}
			}
			else {
				XDEBUG_ERROR_1(0u,"XDEVMAN_GetDeviceInfo failed, stat = %d.\n",stat);
			}
			break;
		case E_XINIT_XTV_RUN_STAGE_DISK_UNAVAILABLE:
			/* A disk should be orderly disconnected. */
			hPDevice = (XDEVMAN_PHYSICAL_DEVICE_HANDLE)(msg_info->l[0]);
			XDEBUG_LOW_REPORT_1(0u,"Start orderly disconnection of device 0x%x", hPDevice);

			#ifdef XTVSER_FEATURE_HDD_EXTENDER
				if( hPDevice == XinitLastTransferDevice ){
					hDevice = (XDEVMAN_LOGICAL_DEVICE_HANDLE)(msg_info->l[0]);
					XinitLastTransferDevice = XDEVMAN_ILLEGAL_HANDLE;

					pysProcessInfo.type = E_XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE_DISCONNECT;
					pysProcessInfo.data.disconnectionData.step = E_XDEVMAN_PROCESS_STEP_PREPARE;
					stat = XDEVMAN_RunPhysicalDeviceProcess(hPDevice, &pysProcessInfo);
					XERR_OK_GO (stat);

					stat = eHDDMGR_StopDeviceActivity( hDevice,E_XSTOP_REASON_ORDERLY_DISCONNECTION, XInitStopDeviceActivityCallback, 0);

					if(stat == XSTATUS_OK) {

						/* to support reinsertion of eHDD*/
						XinitExternalHardDiskEnabledByClient = XFALSE;
						XinitNewExternalDiskIsActive = XFALSE;
						XinitEhddModeEnabled = XFALSE;
					}

				}else if(XinitLastPvrDevice == (XDEVMAN_LOGICAL_DEVICE_HANDLE)(msg_info->l[0]))
			#endif

				{

			/* Instruct XdevMan to prepare disconnection of the device */
			pysProcessInfo.type = E_XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE_DISCONNECT;
			pysProcessInfo.data.disconnectionData.step = E_XDEVMAN_PROCESS_STEP_PREPARE;
			stat = XDEVMAN_RunPhysicalDeviceProcess(hPDevice, &pysProcessInfo);
			XERR_OK_GO (stat);

			/* Call external clients to stop device activity */
			stat = XinitCallClientsToStopDevice(hPDevice, E_XSTOP_REASON_ORDERLY_DISCONNECTION, &bWait);
			XERR_OK_GO (stat);

			/* Some clients may handle this call asynchronously. In this case, we should wait until they complete,
			and then continue handling the devcie removal - in E_XINIT_XTV_RUN_STAGE_CLIENT_STOPPED_DEVICE run-stage */
			if (!bWait) {
				/* Clients done. Now handle the device internally. */
				stat = XinitHandleOrderlyDisconnection(hPDevice);
				XERR_OK_GO (stat);
			}
				}
			break;
		case E_XINIT_XTV_RUN_STAGE_CLIENT_STOPPED_DEVICE:

			hXinitUser = (XINIT_USER_HANDLE)(msg_info->l[0]);
			hPDevice = (XDEVMAN_PHYSICAL_DEVICE_HANDLE)(msg_info->l[1]);

			bWait = XFALSE;
			for(i=0; i<XINIT_MAX_CLIENTS; i++)
			{
				if(XinitCommandsClients[i].hUser == hXinitUser)
				{
					data_lock_stat = XinitDataLock();
					XERR_OK_GO (data_lock_stat);

					if (XinitCommandsClients[i].nWaitingCalls > 0) {
						XinitCommandsClients[i].nWaitingCalls--;
					}

					if (data_lock_stat == XSTATUS_OK) {
						XinitDataUnlock();
					}
				}
				else if (XinitCommandsClients[i].hUser != XINIT_ILLEGAL_HANDLE) {
					if (XinitCommandsClients[i].nWaitingCalls > 0) {
						bWait = XTRUE;
					}
				}
			}

			/* If all clients completed their async operation - continue to handle the device removal */
			if (!bWait) {
				stat = XinitHandleOrderlyDisconnection(hPDevice);
				XERR_OK_GO (stat);
			}

			break;

		case E_XINIT_XTV_RUN_STAGE_CLIENT_ENTERED_MODE:

			hXinitUser = (XINIT_USER_HANDLE)(msg_info->l[0]);

			bWait = XFALSE;
			for(i=0; i<XINIT_MAX_CLIENTS; i++)
			{
				if(XinitCommandsClients[i].hUser == hXinitUser)
				{
					data_lock_stat = XinitDataLock();
					XERR_OK_GO (data_lock_stat);

					if (XinitCommandsClients[i].nWaitingCalls > 0) {
						XinitCommandsClients[i].nWaitingCalls--;
					}

					if (data_lock_stat == XSTATUS_OK) {
						XinitDataUnlock();
					}
				}
				else if (XinitCommandsClients[i].hUser != XINIT_ILLEGAL_HANDLE) {
					if (XinitCommandsClients[i].nWaitingCalls > 0) {
						bWait = XTRUE;
					}
				}
			}

			/* If all clients completed their async operation - continue to next init state */
			if (!bWait) {
				FSM_Input (XinitFsm, E_XINIT_INPUT_CLIENTS_DONE);
			}

			break;

		default:
			stat = XSTATUS_PARAM_ERROR;
			XDEBUG_ASSERT_ZERO("Called with stage not supported.\n");
			break;
	}

	XDEBUG_EXIT_POINT;

	/* unlock xinit module */
	if (lock_stat == XSTATUS_OK) {
		XinitFsmUnlock();
	}

	/* hadnle errors during orderly disconnection */
	if (((xtv_run_stage == E_XINIT_XTV_RUN_STAGE_DISK_UNAVAILABLE) || (xtv_run_stage == E_XINIT_XTV_RUN_STAGE_CLIENT_STOPPED_DEVICE)) && (stat != X_OK)) {
		/* Orderly disconnection failed. Notify client. */
		XinitNotifyPvrStatus(E_XINIT_PVR_STATUS_REMOVE_DEVICE_FAILED, hPDevice);
		XDEBUG_LOW_REPORT_1(0u,"Notified E_XINIT_PVR_STATUS_REMOVE_DEVICE_FAILED, hPDevice = 0x%x", hPDevice);
		XinitOrderlyRemovedDevice = XDEVMAN_ILLEGAL_HANDLE;
	}

	XDEBUG_APIEXIT_2(0u,": finished. run_stage = %d, stat = 0x%x", xtv_run_stage, stat );
	return stat;
}

PRVFUNC XSTATUS XinitHandleOrderlyDisconnection(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice)
{
	XDEBUG_DEFINE_FUNC(XINIT_HandleOrderlyDisconnection)

	XSTATUS stat = XSTATUS_OK;
	XDEVMAN_PHYSICAL_DEVICE_INFO pysDeviceInfo;
	int i;
	XDEVMAN_LOGICAL_DEVICE_INFO deviceInfo;
	XUSHORT internal_state = E_XINIT_INT_ST_NONE; /* internal FSM state */
	XBOOL bStopPVR = XFALSE;
	XDEVMAN_LOGICAL_DEVICE_HANDLE phConnectedDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT nConnectedDevicesNum = 0;

	XDEBUG_APIENTER_0(0u, "[-]");

	/* Get device info */
	stat = XDEVMAN_GetPhysicalDeviceInfo(hPDevice, &pysDeviceInfo);
	XERR_OK_GO (stat);

	/* Now, check if PVR mode should be stopped due to this disconnection */
	/* check if the current mode is PVR */
	stat = FSM_GetState(XinitFsm, &internal_state);
	XERR_OK_GO (stat);

	/* Stop activity on each logical device - in all XTV components (except of XDB and XDEBUG, which will be stopped later) */
	XDEBUG_LOW_REPORT_1(0u,"Number of logical devices on the physical-device is %d. Stop all.", pysDeviceInfo.nLogicalDevicesNum);
	for (i=0; i<pysDeviceInfo.nLogicalDevicesNum; i++)
	{
		/* Stop activity on each logical device */
		switch (internal_state)
		{
			case E_XINIT_INT_ST_PVR_INIT:
			case E_XINIT_INT_ST_PVR_INITIALIZED:
			case E_XINIT_INT_ST_PVR_TIME_ARRIVED:
			case E_XINIT_INT_ST_PVR_SI_INFO_ARRIVED:
			case E_XINIT_INT_ST_PVR_MODE:
            /*StopDeviceActivity should be called only if it is in PVR/PVR_INIT modes */
			stat = XinitXtvStopDeviceActivity(pysDeviceInfo.phLDevices[i], E_XSTOP_REASON_ORDERLY_DISCONNECTION);
			if (stat != X_OK)
			{
				XDEBUG_ERROR_2(0u,"Failed to stop activity on logical device 0x%x, stat = %d.\n",pysDeviceInfo.phLDevices[i], stat);
			}

			default:
			break;
		}
		/* In addition - prevent possible previous triggers of PVR mode that were not yet handled (due to other asynchronous actions), if any. */
		if (XinitLastPvrDevice == pysDeviceInfo.phLDevices[i])
		{
			XinitNewPvrDiskIsActive = XFALSE;
			XinitLastPvrDevice = XDEVMAN_ILLEGAL_HANDLE;
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
			XinitLastDBPrimaryDevice = XDEVMAN_ILLEGAL_HANDLE;
#endif /*XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT*/
		}
	}

	switch (internal_state) {
		case E_XINIT_INT_ST_PVR_INIT:
		case E_XINIT_INT_ST_PVR_INITIALIZED:
		case E_XINIT_INT_ST_PVR_TIME_ARRIVED:
		case E_XINIT_INT_ST_PVR_SI_INFO_ARRIVED:
		case E_XINIT_INT_ST_PVR_MODE:
			/* The current state is PVR initialization/steady-state.
			 Check all the other connected devices.
			If one of them has PVR capabilties - then PVR mode should not be stopped */
			stat = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, phConnectedDevices, &nConnectedDevicesNum);
			XERR_OK_GO (stat);
			bStopPVR = XTRUE;
			for (i=0; i<nConnectedDevicesNum; i++) {
				stat = XDEVMAN_GetDeviceInfo(phConnectedDevices[i], &deviceInfo);
				if (stat == X_OK) {
					/* Ignore devices that are now disconnected */
					if (deviceInfo.isPrepareDisconnection) {
						continue;
					}
					/* If the device has PVR capability - PVR mode should continue */
					if (deviceInfo.nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_PVR) {
						XDEBUG_LOW_REPORT_1(0u,"Found connected device 0x%x with PVR capabilities. PVR mode is not stopped", phConnectedDevices[i]);
						bStopPVR = XFALSE;
						break;
					}
				}
				else {
					XDEBUG_ERROR_1(0u,"XDEVMAN_GetDeviceInfo failed, stat = %d.\n",stat);
				}
			}
			break;
	}

	if (bStopPVR) {
		/* shutdown PVR mode */
		XDEBUG_LOW_REPORT_1(0u,"Terminating PVR due to disconnection of device 0x%x", hPDevice);
		/* Backward-compatibility - set fatal-error to enable old-EPG to move to digibox mode */
#ifndef XTVSER_FEATURE_FAST_BOOT
		XUTIL_SetFatalErrorInfo(XSTATUS_ERROR, (XUCHAR *)"PVR device is disconnected");
#endif
		/* trigger reversion to live mode (this is an asynchronous operation) */
		FSM_Input (XinitFsm, E_XINIT_INPUT_PVR_SHUTDOWN);
	}
	else {
		/* no change in XTV mode is required - so just complete disconnection of the device */
		stat = XinitCompleteReversion(XFALSE, XTRUE, hPDevice);
		XERR_OK_GO (stat);

		stat = XinitCompleteOrderlyDisconnection(hPDevice);
		XERR_OK_GO (stat);
	}

	XDEBUG_EXIT_POINT

	XDEBUG_APIEXIT_1(0u,": finished. stat = 0x%x", stat );
	return stat;
}

PRVFUNC XSTATUS XinitCompleteReversion(XBOOL bStopPVR, XBOOL bStopDevice, XDEVMAN_PHYSICAL_DEVICE_HANDLE hPStoppedDevice)
{
	XDEBUG_DEFINE_FUNC(XinitCompleteReversion)

	XSTATUS stat = XSTATUS_OK;
	XDEVMAN_PHYSICAL_DEVICE_INFO pysDeviceInfo;
	int i;
	XDEVMAN_LOGICAL_DEVICE_HANDLE existingDisks[XDEVMAN_MAX_DEVICES];
	XUSHORT existingDiskCount;


	/*This function can be called either when orderly-stopping a (non-pvr) device, or when reverting to live mode (e.g. due to error), or both (on orderly termination of a PVR device).
	 The function is called after all other components already reverted to the degraded mode (stopped PVR / stopped device).
	Only then, we call XDB and XDEBUG to revert to the degraded mode, and finally - we call XDEVMAN to disconnect the device (if required). */

	XDEBUG_APIENTER_0(0u, "[-]");

	if (bStopDevice) {
		/* Get device info */
		stat = XDEVMAN_GetPhysicalDeviceInfo(hPStoppedDevice, &pysDeviceInfo);
		XERR_OK_GO (stat);

		/* Call XDB_StopDeviceActivity / XDB_EnterMode as needed */
		for (i=0; i<pysDeviceInfo.nLogicalDevicesNum; i++) {
			XDEBUG_LOW_REPORT_1(0u,"Stopping XDB activity on device 0x%x", pysDeviceInfo.phLDevices[i]);
			/* Stop XDB activity on each logical device */
			stat = XDB_StopDeviceActivity(pysDeviceInfo.phLDevices[i], E_XSTOP_REASON_ORDERLY_DISCONNECTION, XInitStopDeviceActivityCallback, 0);
			XDEBUG_ASSERT(stat == XSTATUS_OK);
			XUTIL_SetInitStep(XTV_STEP_XDB_STOPPED_DEVICE);
		}
	}

    if (bStopPVR) {


        stat = XDB_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
        XDEBUG_ASSERT(stat == XSTATUS_OK);
        XUTIL_SetInitStep(XTV_STEP_XDB_PREPARED_LIVE);

        stat = XDB_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
        XDEBUG_ASSERT(stat == XSTATUS_OK);
        XUTIL_SetInitStep(XTV_STEP_XDB_LIVE_INITIALIZED);


    }

#ifdef PSC_DEBUG_ON
	/* Finally, stop XDEBUG activity on the device and if needed move XDEBUG to live mode (d2s_only). Should be at the end. */
	if (bStopDevice) {
		for (i=0; i<pysDeviceInfo.nLogicalDevicesNum; i++) {
			XDEBUG_LOW_REPORT_1(0u,"Stopping XDEBUG activity on device 0x%x", pysDeviceInfo.phLDevices[i]);
			/* Stop XDB activity on each logical device */
			stat = XDEBUG_StopDeviceActivity(pysDeviceInfo.phLDevices[i], E_XSTOP_REASON_ORDERLY_DISCONNECTION, XInitStopDeviceActivityCallback, 0);
			if(stat != X_OK)
			{
				XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XDEBUG_StopDeviceActivity failed");
			}
			XUTIL_SetInitStep(XTV_STEP_DEBUG_STOPPED_DEVICE);
		}
	}

	if (bStopPVR) {
		stat = XDEBUG_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, XINIT_TAG_XDEBUG);
		if(stat != X_OK)
		{
			XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XDEBUG_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE) failed");
		}
		XUTIL_SetInitStep(XTV_STEP_DEBUG_LIVE_PREPARED);

		stat = XDEBUG_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, XINIT_TAG_XDEBUG);
		if(stat != X_OK)
		{
			XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XDEBUG_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN) failed");
		}
		XUTIL_SetInitStep(XTV_STEP_DEBUG_LIVE_INITIALIZED);
	}
#endif /* PSC_DEBUG_ON */

	/* release the disks at the end of reversion */
	if (DevManClient != XDEVMAN_ILLEGAL_HANDLE) {
		stat = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL,&(existingDisks[0]),&existingDiskCount);

		if (stat == X_OK) {
			for(i = 0; i < existingDiskCount; i++) {
				stat = XDEVMAN_SetDeviceNeed(DevManClient,existingDisks[i],XDEVMAN_DEVICE_NEED_NONE);
			}
		}
	}

	XDEBUG_EXIT_POINT

	XDEBUG_APIEXIT_1(0u,": finished. stat = 0x%x", stat );
	return stat;
}

PRVFUNC XSTATUS XinitCompleteOrderlyDisconnection(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice)
{
	XDEBUG_DEFINE_FUNC(XinitCompleteOrderlyDisconnection)
#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
	void* PnPDevInfo;
#endif
	XSTATUS stat = XSTATUS_OK;
	XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO pysProcessInfo;

	XDEBUG_APIENTER_0(0u, "[-]");

	/* Set the pvr-status to E_XINIT_PVR_STATUS_ORDERLY_TERMINATED,
	but do not notify clients until receiving 'disconnected' notifications from XDevMan */
	XinitLastPvrStatus = E_XINIT_PVR_STATUS_ORDERLY_TERMINATED;
	XinitDeviceWasOrderlyStopped = XTRUE;
	/* Finally (after all previous steps were completed), instruct XDevMan to disconnect the device */
	pysProcessInfo.type = E_XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE_DISCONNECT;
	pysProcessInfo.data.disconnectionData.step = E_XDEVMAN_PROCESS_STEP_EXECUTE;
	stat = XDEVMAN_RunPhysicalDeviceProcess(hPDevice, &pysProcessInfo);
	XERR_OK_GO (stat);

#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
	if (mem != NULL)
	{
		stat=APIPseudoFree(mem);
		Initialise_mainarena();
		used=0;
		mem=NULL;
	}


	PnPDevInfo = XDEV_DISCOVERY_RetrivePnpDeviceInfo(hPDevice,XFALSE);
	CORE_CONN_Notify_XTVMemory_Status(stat, PnPDevInfo);;

#endif
	XDEBUG_EXIT_POINT

	XDEBUG_APIEXIT_1(0u,": finished. stat = 0x%x", stat );
	return stat;
}

/*===========================================================================*/
XSTATUS XINIT_XClientModeChanged( _in_ XBOOL bDiskAvailable)
{
	XDEBUG_DEFINE_FUNC(XINIT_XClientModeChanged)

	XSTATUS stat = XSTATUS_OK;

	if (bDiskAvailable) {
		/* XClient now uses a DB. Register by client-ID mechanism (instead of broadcast) */
		/* Open and initialize PSC client */
		stat = XCLIENT_Add((XUCHAR *)PSC_XCLIENT_NAME, &XTV_client_ID);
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
	}
	else {
		/* XClient moved to 'diskless mode'. Braodcast mechanism is now active.
		(No need to register for broadcast again. this was done when live mode was first initialized) */
		XTV_client_ID = XCLIENT_ILLEGAL_ID;
	}

	return stat;
}

/*===========================================================================*/
XSTATUS XINIT_XDevManNotificationHandler( _in_ XCLIENT_notifyParams *params)
{
	XDEBUG_DEFINE_FUNC(XINIT_XDevManNotificationHandler)

	XSTATUS stat = XSTATUS_OK;
	XDEVMAN_ACTIVITY_TYPE devActivity;
	XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice;

	devActivity = (XDEVMAN_ACTIVITY_TYPE)(params->result.unsigned_short_val[1]);

	switch (devActivity)
	{
		case E_XDEVMAN_ACTIVITY_TYPE_PHYSICAL_DEVICE_DISCONNECTED:
		{
			hPDevice = params->identifier;

			if ((XinitDeviceWasOrderlyStopped) && (XinitOrderlyRemovedDevice == hPDevice))
			{
/* OR condition is added to enable PVR to Live mode transition happens in SAM layer for EXT2 based DVRLite projects also with safe removal feature enabled */
#if defined (XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND) || (defined (ENABLE_EXT2_FOR_DVRLITE) && defined (XTVSER_FEATURE_SAFE_REMOVAL))
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
				stat = SAM_EnterMode(E_XMODE_LIVE, E_XMODE_ACTION_RUN);
				XDEBUG_ASSERT(stat == XSTATUS_OK);
#endif
#endif
				/* disconnection of orderly-removed device. Notify completeness to client. */
				stat = XinitNotifyPvrStatus(E_XINIT_PVR_STATUS_REMOVE_DEVICE_PASSED, hPDevice);
				XDEBUG_LOW_REPORT_2(0u,"Notified E_XINIT_PVR_STATUS_REMOVE_DEVICE_PASSED, hPDevice = 0x%x, stat = %d", hPDevice, stat);
				stat = X_OK;
				XinitOrderlyRemovedDevice = XDEVMAN_ILLEGAL_HANDLE;
				XinitDeviceWasOrderlyStopped = XFALSE;
			}
			else
			{
				/* unorderly disconnection. a notification here is not needed (EPG was notified per each logical-device disconnection).
				However, we should reset orderly-disconnection that might have started for this device - before it was disconnected. */
				XinitLastPvrStatus = E_XINIT_PVR_STATUS_DISORDERLY_TERMINATED; /* to be on the safe side, in case notification on logical device was not received */

				#ifdef XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT
					stat = XinitNotifyPvrStatus( XinitLastPvrStatus, hPDevice);
					XDEBUG_LOW_REPORT_2(0u,"Notified E_XINIT_PVR_STATUS_DISORDERLY_TERMINATED, hPDevice = 0x%x, XinitLastPvrStatus = %d", XinitLastPvrDevice, XinitLastPvrStatus);
				#else
				if ((XinitOrderlyRemovedDevice != XDEVMAN_ILLEGAL_HANDLE) && (XinitOrderlyRemovedDevice == hPDevice))
				{
					XinitOrderlyRemovedDevice = XDEVMAN_ILLEGAL_HANDLE;
				}
				#endif /*XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT*/
			}
		}
		break;

	default:
		break;
	}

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
    int i;

	/* lock xinit module */
	lock_stat = XinitDataLock();
	XERR_OK_GO (lock_stat);

    for (i=0; i<XINIT_MAX_CLIENTS; i++)
    {
        if(XinitCallbackFunction[i] == XNULL)
        {
    	    XinitCallbackFunction[i] = notify_func;
    	    XinitCallbackUserData[i] = user_data;
            break;
        }
    }


	XDEBUG_EXIT_POINT;
	/* unlock xinit module */
	if (lock_stat == XSTATUS_OK) {
		XinitDataUnlock();
	}
	return XSTATUS_OK;
}

/*===========================================================================*/
XSTATUS XINIT_RegisterRecoveryNotifyFunc(_in_ XINIT_RECOVERY_STATUS_NOTIFY_FUNC notify_func, _in_ XULONG user_data )
{
	XDEBUG_DEFINE_FUNC(XINIT_RegisterRecoveryNotifyFunc)

	XSTATUS lock_stat = XSTATUS_ERROR;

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
	return XSTATUS_OK;
}

/*===========================================================================*/
XSTATUS XINIT_RegisterPvrStatusNotifyFunc(_in_ XINIT_PVR_STATUS_NOTIFY_FUNC notify_func, _in_ XULONG user_data )
{
	XDEBUG_DEFINE_FUNC(XINIT_RegisterPvrStatusNotifyFunc)

	XSTATUS lock_stat = XSTATUS_ERROR;

	/* lock xinit module */
	lock_stat = XinitDataLock();
	XERR_OK_GO (lock_stat);

	XinitPvrStatusCallbackFunction = notify_func;
	XinitPvrStatusCallbackUserData = user_data;

	XDEBUG_EXIT_POINT;
	/* unlock xinit module */
	if (lock_stat == XSTATUS_OK) {
		XinitDataUnlock();
	}
	return XSTATUS_OK;
}

/*===========================================================================*/
XSTATUS XINIT_GetState(_out_ XINIT_STATE *pState /* XRPC OUT */   )
{
	XDEBUG_DEFINE_FUNC(XINIT_GetState)

	XSTATUS stat = XSTATUS_OK;
	XUSHORT internal_state = E_XINIT_INT_ST_NONE; /* internal FSM state */

	/* lock xinit module */
/*	lock_stat = XinitFsmLock();
	XERR_OK_GO (lock_stat);*/

	XDEBUG_APIENTER_0(0u, "[-]");

	stat = FSM_GetState(XinitFsm, &internal_state);
	XERR_OK_GO (stat);

	switch (internal_state) {
		case E_XINIT_INT_ST_NONE:
			*pState = E_XINIT_STATE_NONE;
			break;
		case E_XINIT_INT_ST_LOW_INIT:
		case E_XINIT_INT_ST_HIGH_INIT:
		case E_XINIT_INT_ST_LIVE_INIT:
		case E_XINIT_INT_ST_CLIENTS_LIVE_INIT:
			*pState = E_XINIT_STATE_INITIALIZING_LIVE;
			break;
		case E_XINIT_INT_ST_LIVE_INITIALIZED:
			*pState = E_XINIT_STATE_LIVE_INITIALIZED;
			break;
		case E_XINIT_INT_ST_LIVE_MODE:
			*pState = E_XINIT_STATE_LIVE_MODE;
			break;
		case E_XINIT_INT_ST_LIVE_FAILED:
			*pState = E_XINIT_STATE_LIVE_FAILED;
			break;
		case E_XINIT_INT_ST_PVR_INIT:
		case E_XINIT_INT_ST_CLIENTS_PVR_INIT:
			*pState = E_XINIT_STATE_INITIALIZING_PVR;
			break;
		case E_XINIT_INT_ST_PVR_INITIALIZED:
		case E_XINIT_INT_ST_PVR_TIME_ARRIVED:
		case E_XINIT_INT_ST_PVR_SI_INFO_ARRIVED:
			*pState = E_XINIT_STATE_PVR_INITIALIZED;
			break;
		case E_XINIT_INT_ST_PVR_MODE:
			*pState = E_XINIT_STATE_PVR_MODE;
			break;
		case E_XINIT_INT_ST_REVERT_TO_LIVE:
		case E_XINIT_INT_ST_CLIENTS_REVERT_TO_LIVE:
			*pState = E_XINIT_STATE_DISABLING_PVR;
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
		case E_XINIT_INT_ST_NON_PVR_MODE:
			*pState = E_XINIT_STATE_NON_PVR_MODE;
			break;
		default:
			XDEBUG_ASSERT_ZERO ("Unknown state");
			*pState = E_XINIT_STATE_NONE;
			break;
	}

	XDEBUG_EXIT_POINT;
	/* unlock xinit module */
/*	if (lock_stat == XSTATUS_OK) {
		XinitFsmUnlock();
	}*/
	XDEBUG_APIEXIT_3(0u,": finished. internal_state = %d, *pState = %d, stat = 0x%x",
						internal_state, *pState, stat );
	return stat;
}

/*===========================================================================*/
XSTATUS XINIT_RemoveDevice(_in_ XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice)
{
	XDEBUG_DEFINE_FUNC(XINIT_RemoveDevice)
	XSTATUS		stat = XSTATUS_OK;
	XDEVMAN_PHYSICAL_DEVICE_INFO deviceInfo;
	XMESSAGE_INFO msg_info;

	XDEBUG_APIENTER_0(0u, "[-]");

	/* Get device info */
	stat = XDEVMAN_GetPhysicalDeviceInfo(hPDevice, &deviceInfo);

	if (stat == X_OK) {
		XDEBUG_LOW_REPORT_1(0u,"Start orderly shutdown of physical device 0x%x", hPDevice);
		/* save the device handle in a global, to enable tracking the asynchronous disconnection */
		XinitOrderlyRemovedDevice = hPDevice;
		XinitDeviceWasOrderlyStopped = XFALSE;

		/* switch context to Xinit's context before handling this */
		msg_info.l[0] = hPDevice;
		stat = XInitChangeToBgContext(XTV_INIT_REMOVE_DISK, msg_info);
		if (stat == X_OK) {
			stat = XSTATUS_ASYNCHRONOUS;
		}
	}
	else {
		XDEBUG_LOW_REPORT_1(0u,"Can't get info of physical device 0x%x. return.", hPDevice);
	}

	/* Check if current mode is PVR mode, and if PVR should be stopped due to this device's disconnection */
/*
	bStopPvr = IsPvrOn(hPDevice);

	if (bStopPvr) {
	}
*/

	XDEBUG_APIEXIT_1(0u,": finished. stat = 0x%x",stat );

	return stat;
}

/*===========================================================================*/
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
#ifdef XINIT_USE_RECOVERY_TASK
	XULONG 		task_handle = 0; /* temporary storage for task handle until it is ready */
#endif
	int			i = 0;
	static XBOOL is_initialized = XFALSE; /* Whether XINIT module was initialized */

	XDEBUG_APIENTER_0(0u, "[-]");

	if (is_initialized == XFALSE) {
		is_initialized = XTRUE;
	} else {
		XERR_RAISE (stat, XINIT_ERR_ALREADY_INITIALIZED);
	}

	/* init some globals */
	XinitOrderlyRemovedDevice = XDEVMAN_ILLEGAL_HANDLE;
	XinitLastPvrDevice = XDEVMAN_ILLEGAL_HANDLE;
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
	XinitLastDBPrimaryDevice = XDEVMAN_ILLEGAL_HANDLE;
#endif /*XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT*/

	XinitNewPvrDiskIsActive = XFALSE;
	XinitDisableTransitionToPVR = XFALSE;
	XinitDeviceWasOrderlyStopped = XFALSE;
#ifdef XTVSER_FEATURE_FAST_BOOT
	/* Only if FAST_BOOT is defined - wait for EPG to enable PVR-mode.
	Otherwise (backward-compatibility) - don't wait */
	XinitPvrEnabledByClient = XFALSE;
#endif

	NextUserHandle = 0;
	CurrentMode = 0;

	for(i=0; i<XINIT_MAX_CLIENTS; i++)
	{
		XinitCommandsClients[i].hUser = XDEVMAN_ILLEGAL_HANDLE;
		memset(XinitCommandsClients[i].pClientName,0, XDEVMAN_MAX_USER_NAME_LENGTH);
		XinitCommandsClients[i].nData = 0;
		XinitCommandsClients[i].nWaitingCalls = 0;
	}

#ifdef XTVSER_CONFIG_MW_NDS_CORE
    XDEBUG_Init();

	stat = X_NDS_OS_Init();
	if (stat != X_NDS_OS_STATUS_OK)
	{
		XDEBUG_ERROR_1(0u, "X_NDS_OS_Init failed, error = %d !!!!!\n",stat);
		XUTIL_SetFatalErrorInfo(XSTATUS_ERROR, (XSTRING)"X_NDS_OS_Init failed");
	}

	stat = ALARM_Init();
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"ALARM_Init failed");
	}
	XUTIL_SetInitStep(XTV_STEP_ALARM_INITIALIZED);
#ifdef DISABLE_XMALLOC_DYNAMIC_LINKING
	stat = XmallocInit();
#else
    stat = NDS_Xmalloc_Init();
#endif
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"NDS_Xmalloc_Init failed");
	}
	XUTIL_SetInitStep(XTV_STEP_MALLOC_INITIALIZED);
#endif
#ifdef XTVSER_CONFIG_MW_OPENTV
	XinitBasicInitActions();
#endif
	if(XinitFsm!=0){

			FSM_Term(XinitFsm);
			XinitFsm = 0;

		}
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

	/* create the background task */
	stat = XinitBgServicesInit();
	XERR_OK_GO (stat);

#ifdef XINIT_USE_RECOVERY_TASK
	/* create recovery task. If XINIT_USE_RECOVERY_TASK is not defined, the recovery messages are handled by xinit-bg-task */
    stat = X_NDS_OS_CreateProcess ("XINIT_TASK",
                                 XinitTaskMain,
                                 X_NDS_OS_PRIORITY_93 /*NDS_OS_PRIORITY_15*/,
                                 XINIT_TASK_STACK_SIZE,
                                 XINIT_TASK_QUEUE_SIZE, /* No Of items in Q */
                                 sizeof (XMSG), /* Size of Item */
                                 &task_handle);
	if (stat != X_NDS_OS_STATUS_OK) {
		XERR_RAISE (stat, XSTATUS_ERROR);
	}

	XinitTaskHandle = task_handle;
#endif

	stat = XINIT_RegisterStateNotifyFunc (XinitDummyCallback, 1234);
	XERR_OK_GO (stat);

	XDEBUG_EXIT_POINT;
	/* ignore already initialized status */
	if (stat == XINIT_ERR_ALREADY_INITIALIZED) {
		stat = XSTATUS_OK;
	}
	XDEBUG_APIEXIT_1(0u,": finished. stat = 0x%x",stat );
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

	XDEBUG_APIENTER_0(0u, "[-]");

	/* clear xinit FSM */
	if (XinitFsm != 0) {
		FSM_Term (XinitFsm);
		XinitFsm = 0;
	}

	XDEBUG_APIEXIT_1(0u,": finished. stat = 0x%x", stat );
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

#ifdef XINIT_USE_RECOVERY_TASK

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

//	UNUSED_ARG(stat)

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
		stat = XINIT_HandleRecoveryMsg(msg.type);
/*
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
*/
	}
	XDEBUG_EXIT_POINT;

	return;
}
#endif
/*----------------------------------------------------------------------------*/
/** @brief Send message to xinit internal task.
	@param[in] msg_type Type of message to send.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PRVFUNC XSTATUS XinitPostTaskMsg (XTV_INIT_MSGS msg_type)
/*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XinitPostTaskMsg)
	XSTATUS stat = XSTATUS_OK;
#ifdef XINIT_USE_RECOVERY_TASK
	int task_stat =  X_NDS_OS_STATUS_FAIL;
#endif
	XMSG msg;

	XDEBUG_APIENTER_0(0u, "[-]");
	msg.type = msg_type;

#ifdef XINIT_USE_RECOVERY_TASK
	/* Send the message to the recovery task */
	task_stat = X_NDS_OS_Send_MessageEx (XinitTaskHandle, (void *)&msg, sizeof(XMSG));
	if (task_stat != X_NDS_OS_STATUS_OK) {
		XERR_RAISE (stat, XSTATUS_ERROR);
	}
#else
	/* Send the message to the bg-task */
	stat = XInitChangeToBgContext(msg.type, msg.info);
	XERR_OK_GO(stat);
#endif

	XDEBUG_EXIT_POINT;
	XDEBUG_APIEXIT_1(0u,": finished. stat = 0x%x", stat );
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
	XSTATUS xtvfsError;

	XDEBUG_APIENTER_0(0u, "[-]");

	XUTIL_SetInitStep(XTV_STEP_LOW_RECOVERY);

	/* perform FS recovery */
	stat = XinitDoFSRecovery();
	xtvfsError = stat;

	XERR_OK_GO (stat);

#ifdef XTVSER_CONFIG_MW_OPENTV
	/* perform OTV wrapper recovery */
	stat = XinitDoOtvWrapperRecovery();

	XERR_OK_GO (stat);
#endif /* XTVSER_CONFIG_MW_OPENTV */

	/* lock xinit module */
	lock_stat = XinitFsmLock();

	XERR_OK_GO (lock_stat);

	/* send notification according to returned status */
	stat = FSM_Input (XinitFsm, E_XINIT_INPUT_LOW_RECOVERY_SUCCEEDED);

	/* unlock xinit module */
	if (lock_stat == XSTATUS_OK)
	{
		XinitFsmUnlock();
	}

	XDEBUG_EXIT_POINT;

	if(stat != XSTATUS_OK)
	{
		XUTIL_SetFatalErrorExtendedInfo  (XSTATUS_DISK_FAIL, xtvfsError, (XUCHAR *) "Low recovery failed" );
		FSM_Input (XinitFsm, E_XINIT_INPUT_RECOVERY_FAILED);

#ifdef XTVSER_CONFIG_MW_OPENTV
		if (XinitRecoveryCallbackFunction != XNULL)
		{
			stat = XinitRecoveryCallbackFunction (E_XINIT_NOTIFY_RECOVERY_FAILED, XinitRecoveryCallbackUserData);
		}
#endif
	}

	XDEBUG_APIEXIT_1(0u,": finished. stat = 0x%x", stat );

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

	XDEBUG_APIENTER_0(0u, "[-]");

	XUTIL_SetInitStep(XTV_STEP_HIGH_RECOVERY);
	/* Call DB to do recovery */
	stat = XDB_CheckDbs();

	/* lock xinit module */
	lock_stat = XinitFsmLock();
	XERR_OK_GO (lock_stat);

	if (stat == XSTATUS_OK) {
		stat = FSM_Input (XinitFsm, E_XINIT_INPUT_HIGH_RECOVERY_SUCCEEDED);
       #ifdef XTVSER_CONFIG_MW_OPENTV
		if (XinitRecoveryCallbackFunction != XNULL) {
			stat = XinitRecoveryCallbackFunction (E_XINIT_NOTIFY_RECOVERY_PASSED, XinitRecoveryCallbackUserData);
		}
	#endif
		XERR_OK_GO (stat);
	} else {
		XinitNotifyPvrStatus (E_XINIT_PVR_STATUS_INITIALIZATION_FAILED, XinitLastPvrDevice);
		XUTIL_SetFatalErrorInfo (stat, (XUCHAR *) "High recovery failed");
		stat = FSM_Input (XinitFsm, E_XINIT_INPUT_RECOVERY_FAILED);
	#ifdef XTVSER_CONFIG_MW_OPENTV
		if (XinitRecoveryCallbackFunction != XNULL) {
			stat = XinitRecoveryCallbackFunction (E_XINIT_NOTIFY_RECOVERY_FAILED, XinitRecoveryCallbackUserData);
		}
	#endif
		XERR_OK_GO (stat);
	}

	XDEBUG_EXIT_POINT;

	/* unlock xinit module */
	if (lock_stat == XSTATUS_OK) {
		XinitFsmUnlock();
	}

	XDEBUG_APIEXIT_1(0u,": finished. stat = 0x%x", stat );
	return stat;
}


/*----------------------------------------------------------------------------*/
/** @brief This function will mount XTVFS in /dev/sda and enable multiple
		   partition support in HDD
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
#ifdef XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT
PRVFUNC XSTATUS XTVFS_EXT2_Init(void)
{
    XDEBUG_DEFINE_FUNC(XTVFS_EXT2_Init)

	XSTATUS stat = XSTATUS_OK;
	int PpartInfoBagHandle = 0;

	stat = XTVFS_InitOnly();
    XERR_OK_GO (stat);
	stat = XTVFS_CreatePpartInfoBag("A:",&PpartInfoBagHandle);
    XERR_OK_GO (stat);
	stat = XTVFS_BindInfoSetManageVolumeAsPartition(PpartInfoBagHandle);
    XERR_OK_GO (stat);
	stat = XTVFS_Bind("/dev/sda2","/dev/sda2","A:",PpartInfoBagHandle);
    XERR_OK_GO (stat);
	stat = XTVFS_DestroyPpartInfoBag(PpartInfoBagHandle);
    XERR_OK_GO (stat);
	stat = XTVFS_Mount("A:");
    XERR_OK_GO (stat);

	XDEBUG_EXIT_POINT;
	XDEBUG_APIEXIT_1(0u,": finished. stat = 0x%x", stat );
	return stat;
}
#endif
/*----------------------------------------------------------------------------*/
/** @brief Performs file system recovery.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PRVFUNC XSTATUS XinitDoFSRecovery (void)
/*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XinitDoFSRecovery)

	XSTATUS           xtvStatus = XSTATUS_OK;

#ifndef XTVSER_DISABLE_XTVFS
	XTVFSSTATUS       stat = XTVFS_SUCCEED;
	XTVFS_STATE       fs_state = XTVFS_STATE_UNDEF;
	XFS_CHECK_RESULT  fs_check_result = XFS_CHECK_OK;

	XDEBUG_APIENTER_0(0u, "[-]");

	/* check FS state */
	stat = XTVFS_GetState("A:", &fs_state);
	XERR_OK_GO (stat);

	switch (fs_state)
	{
		case XTVFS_STATE_INIT_TIMED_OUT:
		{
			stat = XTVFS_CheckFileSystem("A:", XFS_CHECK_MODE_FIX, &fs_check_result);
			XERR_OK_GO (stat);

			/* if fix worked then restart the XTVFS */
			if (fs_check_result == XFS_CHECK_OK) {
#ifndef XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT
#ifdef XTVSER_ENABLE_CI_EVERYWHERE
				stat = XTVFS_InitOnly();
#else
				stat = XTVFS_Init();
#endif /*XTVSER_ENABLE_CI_EVERYWHERE*/
#else
				stat = XTVFS_EXT2_Init();
#endif
                bPartitionVisibilty = XTRUE;
#ifdef XTVSER_CONFIG_HIDE_XTVFS_PARTITIONS
/*
 * When build is not debug_selected or debug.i.e. only in
 * release mode set partition visibility to false
 */
#ifndef DEBUG
                bPartitionVisibilty = XFALSE;
#endif /*!DEBUG*/
#endif
                XTVFS_SetPartitionVisibility("A:", bPartitionVisibilty);

				XERR_OK_GO (stat);
			}
			else
			{
				XERR_RAISE (stat, XTVFS_ERROR);
			}
		}
		break;

		case XTVFS_STATE_WORKING:
			/* nothing to do */
			break;

		default:
			XERR_RAISE (stat, XTVFS_ERROR);
	}

	XDEBUG_EXIT_POINT;

	xtvStatus = XinitConvertErrorFromXTVFStoXINIT(stat);

	XDEBUG_APIEXIT_1(0u,": finished. stat = 0x%x", xtvStatus );
#endif /*XTVSER_DISABLE_XTVFS */
	return xtvStatus;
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
//	XFS_CHECK_RESULT fs_check_result = XFS_CHECK_OK;
	int otv_res = 0;

	XDEBUG_APIENTER_0(0u, "[-]");

//	UNUSED_ARG(stat)
//	UNUSED_ARG(fs_check_result)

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
	XDEBUG_APIEXIT_1(0u,": finished. stat = 0x%x", stat );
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
    int i;

	XDEBUG_APIENTER_0(0u, "[-]");

	/* lock xinit data */
	lock_stat = XinitDataLock();
	XERR_OK_GO (lock_stat);

    for (i=0; i<XINIT_MAX_CLIENTS; i++)
    {
        if (XinitCallbackFunction[i] != XNULL)
        {
    		stat = XinitCallbackFunction[i] (new_state, XinitCallbackUserData[i]);
    	}
	}

	XDEBUG_EXIT_POINT;

	/* unlock xinit data */
	if (lock_stat == XSTATUS_OK) {
		XinitDataUnlock();
	}

	XDEBUG_APIEXIT_2(0u,": finished. new_state = %d, stat = 0x%x", new_state, stat );
	return stat;
}

/*----------------------------------------------------------------------------*/
/** @brief Notifies external clients on the current pvr-status.
	@param[in] pvr_status The current pvr-status.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PRVFUNC XSTATUS XinitNotifyPvrStatus (XINIT_PVR_STATUS pvr_status, XULONG payload)
/*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XinitNotifyPvrStatus)
	XSTATUS stat = XSTATUS_OK;
	XSTATUS lock_stat = XSTATUS_ERROR;

	XDEBUG_APIENTER_0(0u, "[-]");

	/* lock xinit data */
	lock_stat = XinitDataLock();
	XERR_OK_GO (lock_stat);

	/* first, update last-error */
	XinitLastPvrStatus = pvr_status;

	/* Notify client */
	if (XinitPvrStatusCallbackFunction != XNULL) {
		stat = XinitPvrStatusCallbackFunction (pvr_status, payload, XinitPvrStatusCallbackUserData);
	}

	XDEBUG_EXIT_POINT;

	/* unlock xinit data */
	if (lock_stat == XSTATUS_OK) {
		XinitDataUnlock();
	}

	XDEBUG_APIEXIT_3(0u,": finished. pvr_status = %d, payload = 0x%x, stat = 0x%x", pvr_status, payload, stat );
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
	int          metaMessageLevel = META_MESSAGE_NONE;
//       UNUSED_ARG(stat)
	stat = XinitNotifyStateChanged (E_XINIT_STATE_INITIALIZING_LIVE);
	stat = XSTATUS_OK; /* ignore return status */

	XDEBUG_APIENTER_0(0u, "[-]");

#ifdef XTVSER_CONFIG_MW_NDS_CORE

      if (stat == XSTATUS_OK)
	{
#ifndef XTVSER_DISABLE_XTVFS
		if (stat == XSTATUS_OK)
		{
#if defined (XTVSER_FEATURE_NO_INTERNAL_DISK) || defined ( XTVSER_ENABLE_CI_EVERYWHERE )
			stat = XTVFS_InitOnly();			/* Initialize FileSystem (InitOnly does not bind and mount the disk) */
#else
#ifndef XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT
			stat = XTVFS_Init();			/* Initialize FileSystem (also binds and mounts the internal disk) */
#else
			stat = XTVFS_EXT2_Init();
#endif
            bPartitionVisibilty = XTRUE;
#ifdef XTVSER_CONFIG_HIDE_XTVFS_PARTITIONS
/*
 * When build is not debug_selected or debug.i.e. only in
 * release mode set partition visibility to false
 */
#ifndef DEBUG
            bPartitionVisibilty = XFALSE;
#endif /*!DEBUG*/
#endif
            XTVFS_SetPartitionVisibility("A:", bPartitionVisibilty);
#endif
			if (stat != XTVFS_SUCCEED)
			{
#ifdef XTVSER_FEATURE_NO_INTERNAL_DISK
				XDEBUG_ERROR_1(0u,"NDS : XINIT_MWXTVServicesEnterRunStage : XTVFS_InitOnly failed, error = %d !!!!!\n",stat);
#else
				XDEBUG_ERROR_1(0u,"NDS : XINIT_MWXTVServicesEnterRunStage : XTVFS_Init failed, error = %d !!!!!\n",stat);
				stat = XinitConvertErrorFromXTVFStoXINIT (stat);
				XUTIL_SetFatalErrorExtendedInfo(XSTATUS_DISK_FAIL, stat, (XUCHAR *) "XTVFS Init failed" );
#endif
			}
			else
			{
				stat = XSTATUS_OK;
#if !defined (XTVSER_FEATURE_NO_INTERNAL_DISK) && defined ( XTVSER_ENABLE_CI_EVERYWHERE )
				{
#ifdef XTVSER_USE_HDD_FOR_CI
					XUCHAR partName[16] = "/dev/sda1";
#else
					XUCHAR partName[16] = "/dev/sda2";
#endif /*XTVSER_USE_HDD_FOR_CI*/
					int hPBag;
					stat = XTVFS_CreatePpartInfoBag((char*)"A:",&hPBag);
					if ( stat== XSTATUS_OK )
					{
						stat = XTVFS_BindInfoSetManageVolumeAsPartition(hPBag);
						if ( stat == XSTATUS_OK )
						{
							stat = XTVFS_Bind ((char*) partName,(char*)partName,(char*)"A:",hPBag);
							stat |= XTVFS_DestroyPpartInfoBag(hPBag);
							XDEBUG_LOW_REPORT_2(0U,"XTVFS Bind to %s.Stat = %d",partName,stat);
						}
						if ( stat == XSTATUS_OK )
						{
							stat = XTVFS_Mount("A:");
							XDEBUG_LOW_REPORT_1(0U,"XTVFS Mount Stat = %d",stat);
						}
					}
				}
#endif /*XTVSER_ENABLE_CI_EVERYWHERE*/
			}
		}
#endif /*XTVSER_DISABLE_XTVFS */

        /*CQ:1480971 - Metainit is required even in degraded mode for MRDVR.

        MetaInit condition check of previous component status is removed*/

		/* Initialize Metadata */
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
		stat = MetaInit (metaMessageLevel);
		if (stat != XSTATUS_OK)
		{
			XDEBUG_ERROR_2(0u,"NDS : XINIT_MWXTVServicesEnterRunStage : MetaInit failed, metaMessageLevel = %d, metaStatus = %d !!!!!\n",
									metaMessageLevel, stat);

			/* At present, no error value exist in 37 for MetaData init failure. Hence setting a generic error */
			XUTIL_SetFatalErrorInfo(XSTATUS_ERROR, (XSTRING)"MDI Init failed");
		}

        #if defined( CDI ) || defined (XTVSER_CONFIG_MS_ON)
            if(is_ms_initiated == XFALSE)
        	{
        		stat = MS_Init ();
        		is_ms_initiated = XTRUE;
        	}
        #endif /*CDI*/
#endif

#ifdef FUSION_PVR_PLAYBACK_SUPPORT
        Fusion_Playback_Init();
#endif

#ifdef XTVSER_FEATURE_BDL
		if(stat == XSTATUS_OK)
		{
			if(CNPMON_Init() != CNPMON_STATUS_OK)
			{
				XDEBUG_ERROR_1(0u,"CNPMON_Init failed, error = %d !!!!!\n",stat);
				stat = XSTATUS_ERROR;
				XUTIL_SetFatalErrorInfo(stat, (XSTRING)"CNPMON Init failed");
			}
		}
#endif /* XTVSER_FEATURE_BDL */
	}

#endif /* XTVSER_CONFIG_MW_NDS_CORE */

	XDEBUG_APIEXIT_1(0u,": finished. stat = 0x%x",stat );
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
#ifndef CDI
       int          metaMessageLevel = META_MESSAGE_NONE;
#endif

	XDEBUG_APIENTER_0(0u, "[-]");

	stat = XinitNotifyStateChanged (E_XINIT_STATE_INITIALIZING_LIVE);
	stat = XSTATUS_OK; /* ignore return status */

	/* lock xinit data */
	data_lock_stat = XinitDataLock();
	XERR_OK_GO (data_lock_stat);

	/* Not relevant for XTVFS_InitOnly */
#ifndef XTVSER_DISABLE_XTVFS
#ifndef XTVSER_FEATURE_NO_INTERNAL_DISK
	fs_startup_time = XTVFS_GetXtvfsInitDuration("A:");
	XinitElapsedInitDuration += fs_startup_time;
#endif
#endif

#ifdef XTVSER_CONFIG_MW_OPENTV
	fs_startup_time = OTVW_GetOtvwInitDuration(0);
	XinitElapsedInitDuration += fs_startup_time;
#endif /* XTVSER_CONFIG_MW_OPENTV */

	/* unlock xinit data */
	if (data_lock_stat == XSTATUS_OK) {
		XinitDataUnlock();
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

#ifdef XTVSER_CONFIG_MW_NDS_CORE
#ifndef CDI
	/* KTAL: on CDI platform this init is in the driver's init */
	/*
	 uncomment to format disk
	 XTVFS_Format ("A:");*/

	if (stat == XSTATUS_OK)
	{
		if (stat == XSTATUS_OK)
		{
#if defined (XTVSER_FEATURE_NO_INTERNAL_DISK) || defined ( XTVSER_ENABLE_CI_EVERYWHERE )
			stat = XTVFS_InitOnly();			/* Initialize FileSystem (InitOnly does not bind and mount the disk) */
#else
#ifndef XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT
			stat = XTVFS_Init();			/* Initialize FileSystem (also binds and mounts the internal disk) */
#else
			stat = XTVFS_EXT2_Init();
#endif
            bPartitionVisibilty = XTRUE;
#ifdef XTVSER_CONFIG_HIDE_XTVFS_PARTITIONS
/*
 * When build is not debug_selected or debug.i.e. only in
 * release mode set partition visibility to false
 */
#ifndef DEBUG
            bPartitionVisibilty = XFALSE;
#endif /*!DEBUG*/
#endif
            XTVFS_SetPartitionVisibility("A:", bPartitionVisibilty);
#endif
			if (stat != XTVFS_SUCCEED)
			{
#ifdef XTVSER_FEATURE_NO_INTERNAL_DISK
				XDEBUG_ERROR_1(0u,"NDS : XINIT_MWXTVServicesEnterRunStage : XTVFS_InitOnly failed, error = %d !!!!!\n",stat);
#else
				XDEBUG_ERROR_1(0u,"NDS : XINIT_MWXTVServicesEnterRunStage : XTVFS_Init failed, error = %d !!!!!\n",stat);
				stat = XinitConvertErrorFromXTVFStoXINIT (stat);
				XUTIL_SetFatalErrorExtendedInfo(XSTATUS_DISK_FAIL, stat, (XUCHAR *) "XTVFS Init failed" );
#endif
			}
			else
			{
				stat = XSTATUS_OK;
			}
		}


        /*CQ:1480971 - Metainit is required even in degraded mode for MRDVR.

                MetaInit condition check of previous component status is removed*/
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM

		/* Initialize Metadata */
		stat = MetaInit (metaMessageLevel);
		if (stat != XSTATUS_OK)
		{
			XDEBUG_ERROR_2(0u,"NDS : XINIT_MWXTVServicesEnterRunStage : MetaInit failed, metaMessageLevel = %d, metaStatus = %d !!!!!\n",
									metaMessageLevel, stat);

			/* At present, no error value exist in 37 for MetaData init failure. Hence setting a generic error */
			XUTIL_SetFatalErrorInfo(XSTATUS_ERROR, (XSTRING)"MDI Init failed");
		}
#endif
#ifdef XTVSER_FEATURE_BDL
			if(stat == XSTATUS_OK)
			{
				if(CNPMON_Init() != CNPMON_STATUS_OK)
				{
					XDEBUG_ERROR_1(0u,"CNPMON_Init failed, error = %d !!!!!\n",stat);
					stat = XSTATUS_ERROR;
					XUTIL_SetFatalErrorInfo(stat, (XSTRING)"CNPMON Init failed");
				}
			}
#endif /* XTVSER_FEATURE_BDL */

	}
#endif /* CDI */


 stat = XDEVMAN_Init();
 XDEBUG_ASSERT(stat == XSTATUS_OK);
 if(stat != X_OK)
 {
 	XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XDEVMAN_Init failed");
 }

#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
	stat = SAM_EnterMode(E_XMODE_LIVE, E_XMODE_ACTION_RUN);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"SAM_EnterMode(E_XMODE_LIVE, E_XMODE_ACTION_RUN) failed");
	}
	XUTIL_SetInitStep(XTV_STEP_SAM_LIVE_INITIALIZED);
#endif /*XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT*/

#ifdef XTVSER_USB_FILE_COPY_ENABLED_FROM_HDD
	/* Dump all the xdebug logs to HDD */
	copy_xdebuglog2usb();
#endif

 XUTIL_SetInitStep(XTV_STEP_DEVMAN_INITIALIZED);

/*Harsha_H1: Start of changes made as part of AMS support in LIVE only mode - CQ960795*/
#ifdef XTVSER_CONFIG_AMS_SUPPORT
	if(stat == X_OK)
	{
		AMS_Init(0);
	}
#endif
/*Harsha_H1: End of changes made as part of AMS support in LIVE only mode - CQ960795*/

 /* DVR-Lite: Register for XDevMan notifications */
 if (stat == X_OK) {
	stat = XDEVMAN_AddDevicesNativeUser ((XCHAR *)"XINIT", E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL,
                                         XInitXDevmanCallback, 0, &DevManClient);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XDEVMAN_AddDevicesNativeUser failed");
	}
	XUTIL_SetInitStep(XTV_STEP_REGISTERED_TO_DEVMAN);
 }


 /* Has to be after DEVICEMAN_Init() because it depend on it to be ready */
 XDEBUG_Start();

#ifdef XDEBUG_CONFIG_RUNTIME_SUPPORT
    XDEBUG_REGISTER(XINIT, XFALSE, EXTRA_DEBUG | XDEBUG_BIT_ID(XDEBUG_LEVEL_API), XINIT_VersionString, XDEBUG_UNIT_TEST_NONE);
#else
    XDEBUG_REGISTER(XINIT, XTRUE, EXTRA_DEBUG | XDEBUG_BIT_ID(XDEBUG_LEVEL_API), XINIT_VersionString, XDEBUG_UNIT_TEST_NONE);
#endif
 XUTIL_SetInitStep(XTV_STEP_DEBUG_STARTED);

#ifdef FUSION_PVR_PLAYBACK_SUPPORT
        Fusion_Playback_Active();
#endif


#ifdef PSC_DEBUG_ON
 /* DVR-Lite: XDEBUG_EnterMode(E_PREPARE_LIVE / E_LIVE_MODE) should start d2s logging */
 stat = XDEBUG_EnterMode((XSYSTEM_MODE_BITMASK)SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, XINIT_TAG_XDEBUG);
 if(stat != X_OK)
 {
 	XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XDEBUG_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE) failed");
 }
 XUTIL_SetInitStep(XTV_STEP_DEBUG_LIVE_PREPARED);

 stat = XDEBUG_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, XINIT_TAG_XDEBUG);
 if(stat != X_OK)
 {
 	XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XDEBUG_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN) failed");
 }
 XUTIL_SetInitStep(XTV_STEP_DEBUG_LIVE_STARTED);

#endif /* PSC_DEBUG_ON */


#ifdef XTVSER_FEATURE_PCDB
    stat = PCDB_Init();
    XDEBUG_ASSERT(stat == XSTATUS_OK);
    if(stat != X_OK)
    {
 		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"PCDB_Init failed");
    }
#endif



 #endif /* XTVSER_CONFIG_MW_NDS_CORE*/

	XUTIL_SetInCriticalState(XFALSE);

	XDEBUG_LOW_REPORT_0(0u,"finished Initialization");

#ifdef CDI
#ifdef XTVSER_CONFIG_MW_NDS_CORE
	/* Start the PSC task here (because after live-mode initialization,
	we'll might need to switch context in order to handle pvr-mode) */
	X48_XTVServicesMWInit();
#endif
#endif /* CDI */

#ifdef XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND
stat = PowerManager_RegisterCallback(POWER_MGR_CLIENT_XTV, Xinit_PowMgrCallback);
#endif

#ifndef XTVSER_DISABLE_XTVFS
#ifndef XTVSER_FEATURE_NO_INTERNAL_DISK
	/* DVR_Lite - for OPENTV - the drivers already called XTVFS_Init, which includes bind+mount of internal disk,
		so moving forward depends on XTVFS's state */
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
					XDEBUG_WARNING_0(0u, "Fatal error occured: XTVFS failed to init");
					FSM_Input (XinitFsm, E_XINIT_INPUT_PERSISTENT_FATAL_ERROR);
					break;
				default:
					XDEBUG_ASSERT_ZERO ("Unexpected OTV wrapper state");
					FSM_Input (XinitFsm, E_XINIT_INPUT_PERSISTENT_FATAL_ERROR);
					break;
			}
#else /* XTVSER_CONFIG_MW_OPENTV */
			/* DVR_Lite - for CORE MW - disk is not yet mounted so no need to check XTVFS state */
			/* First create Xinit's task, and then continue initialization, because after live-mode initialization,
			we'll might need to switch context in order to handle pvr-mode */
			FSM_Input (XinitFsm, E_XINIT_INPUT_HIGH_INIT_ENDED);
#endif /* XTVSER_CONFIG_MW_OPENTV */
			break;
		case XTVFS_STATE_INIT_TIMED_OUT:
			FSM_Input (XinitFsm, E_XINIT_INPUT_LOW_RECOVERY_NEEDED);
			break;
		case XTVFS_STATE_INIT_FAILED:
			FSM_Input (XinitFsm, E_XINIT_INPUT_PERSISTENT_FATAL_ERROR);
			break;
		default:
			FSM_Input (XinitFsm, E_XINIT_INPUT_PERSISTENT_FATAL_ERROR);
			break;
	}
#else  /* XTVSER_FEATURE_NO_INTERNAL_DISK */
	/* DVR_Lite - for CORE MW - disk is not yet mounted so no need to check XTVFS state */
	FSM_Input (XinitFsm, E_XINIT_INPUT_HIGH_INIT_ENDED);
#endif  /* XTVSER_FEATURE_NO_INTERNAL_DISK */
#else
FSM_Input (XinitFsm, E_XINIT_INPUT_HIGH_INIT_ENDED);
#endif /*XTVSER_DISABLE_XTVFS */


	XDEBUG_EXIT_POINT;
	XDEBUG_APIEXIT_1(0u,": finished. stat = 0x%x",stat );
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

	XDEBUG_APIENTER_0(0u, "[-]");

	stat = XinitNotifyStateChanged (E_XINIT_STATE_INITIALIZING_PVR);
	stat = XSTATUS_OK; /* ignore return status */

	/* turn off the PVR trigger flag */
	XinitNewPvrDiskIsActive = XFALSE;

	/* Allow initialization of PVR - only once (not supporting hot-plug yet) */
	XinitDisableTransitionToPVR = XTRUE;
#ifndef XTVSER_FEATURE_FAST_BOOT
#if defined( CDI ) || defined (XTVSER_CONFIG_MS_ON)
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
if(is_ms_initiated == XFALSE)
	{
		stat = MS_Init ();
		is_ms_initiated = XTRUE;
	}
#endif
#endif /* CDI */
#endif /*	XTVSER_FEATURE_FAST_BOOT */
	XinitPvrModeActions (&is_db_timeout);
   	if (is_db_timeout == XTRUE) {
		FSM_Input (XinitFsm, E_XINIT_INPUT_HIGH_RECOVERY_NEEDED);
	} else {
		stat = XUTIL_GetFatalError();
		if (stat == X_OK) {
			CurrentMode = SYSTEM_MODE_FULL_PVR;
			FSM_Input (XinitFsm, E_XINIT_INPUT_PVR_INIT_ENDED);
		} else {
			XinitNotifyPvrStatus (E_XINIT_PVR_STATUS_INITIALIZATION_FAILED, XinitLastPvrDevice);
			FSM_Input (XinitFsm, E_XINIT_INPUT_PERSISTENT_FATAL_ERROR);
		}
	}

	XDEBUG_ASSERT(stat == XSTATUS_OK);

	XDEBUG_APIEXIT_1(0u,": finished. stat = 0x%x",stat );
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

//	UNUSED_ARG(stat);

	XDEBUG_APIENTER_0(0u,  "Start Initialization");

#ifdef  XTVSER_CONFIG_MW_OPENTV
	stat = XINIT_RecordingAvailable();
	XDEBUG_ASSERT(stat == XSTATUS_OK);
#endif /* XTVSER_CONFIG_MW_OPENTV */

#ifdef XTVSER_CONFIG_MW_NDS_CORE
#ifdef XTVSER_CONFIG_XPUSH_ON

		XPUSHSEQ_TimeArrived();

#endif /*XTVSER_CONFIG_XPUSH_ON*/
#endif

	stat = XinitNotifyStateChanged (E_XINIT_STATE_PVR_MODE);
	stat = XSTATUS_OK; /* ignore return stat */

	/* release the disks at the end of init process */
	if (DevManClient != XDEVMAN_ILLEGAL_HANDLE) {
		stat = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL,&(existingDisks[0]),&existingDiskCount);

		if (stat == X_OK) {
			for(i = 0; i < existingDiskCount; i++) {
				stat = XDEVMAN_SetDeviceNeed(DevManClient,existingDisks[i],XDEVMAN_DEVICE_NEED_NONE);
			}
		}
	}
	XDEBUG_APIEXIT_0(0u,"finished Initialization");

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

//	UNUSED_ARG(stat)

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

//	UNUSED_ARG(stat)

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

//	UNUSED_ARG(stat)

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

//	UNUSED_ARG(stat)

	/* CQ56995 - Falal error with XSTATUS ERROR (no module name) to remove*/
	/* XUTIL_SetFatalErrorInfo (XSTATUS_ERROR, (XUCHAR *) "starting low recovery" ); */
	XDEBUG_APIENTER_0(0u, "Fatal error occured: Starting low recovery");

	/* Try to init live-mode anyway */
	XinitLiveInitActions ();

	/*XinitPvrInitActions (&is_db_timeout);*/
	stat = XinitNotifyStateChanged (E_XINIT_STATE_DATA_RECOVERY);
	stat = XSTATUS_OK; /* ignore return status */

	stat = XinitPostTaskMsg(XTV_INIT_START_LOW_RECOVERY);

	XDEBUG_APIEXIT_1(0u,": finished. stat = 0x%x",stat );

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

//	UNUSED_ARG(stat)

	XDEBUG_APIENTER_0(0u, "[-]");

	stat = XinitNotifyStateChanged (E_XINIT_STATE_DATA_RECOVERY);
	stat = XSTATUS_OK; /* ignore return status */

	stat = XinitPostTaskMsg(XTV_INIT_START_HIGH_RECOVERY);

	XDEBUG_APIEXIT_1(0u,": finished. stat = 0x%x",stat );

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

//	UNUSED_ARG(stat)

	XUTIL_SetInitStep(XTV_STEP_REBOOT_REQUEST);
	/* CQ56995 - Falal error with XSTATUS ERROR (no module name) to remove*/
	/* XUTIL_SetFatalErrorInfo (XSTATUS_ERROR, (XUCHAR *)"Requesting reboot"); */
	XDEBUG_WARNING_0(0u,"Fatal error occured: Requesting reboot");
	stat = XinitNotifyStateChanged (E_XINIT_STATE_REBOOT_REQUEST);
	stat = XSTATUS_OK; /* ignore return status */

	/* release the disks at the end of recovery process */
	if (DevManClient != XDEVMAN_ILLEGAL_HANDLE) {
		stat = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL,&(existingDisks[0]),&existingDiskCount);

		if (stat == X_OK) {
			for(i = 0; i < existingDiskCount; i++) {
				stat = XDEVMAN_SetDeviceNeed(DevManClient,existingDisks[i],XDEVMAN_DEVICE_NEED_NONE);
			}
		}
	}

	return;
}

#ifdef UNUSED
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

//	UNUSED_ARG(stat)

	/* CQ56995 - Falal error with XSTATUS ERROR (no module name) to remove*/
	/* XUTIL_SetFatalErrorInfo (XSTATUS_ERROR, (XUCHAR *) "entered non-PVR mode" ); */
	XDEBUG_WARNING_0(0u,"Fatal error occured: Entered non-PVR mode");
	XinitPvrInitActions (&is_db_timeout);
	stat = XinitNotifyStateChanged (E_XINIT_STATE_LIVE_MODE);
	stat = XSTATUS_OK; /* ignore return status */

	return;
}
#endif
#ifdef XTVSER_CONFIG_MW_OPENTV

/*----------------------------------------------------------------------------*/
/** @brief Performs initialization of basic components.
*/
PRVFUNC void XinitBasicInitActions(void)
/*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XinitBasicInitActions)

	XSTATUS stat = XSTATUS_OK;
#ifdef XTVSER_FORMAT_ON
	XBOOL	format_disk = XTRUE;
#else
	XBOOL	format_disk = XFALSE;
#endif  /* XTVSER_FORMAT_ON */

	XUTIL_SetInCriticalState(XTRUE);

	XDEBUG_LOW_REPORT_0(0u,"Start Initialization");

	XUTIL_SetInitStep(XTV_STEP_NONE);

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
	XUTIL_SetInitStep(XTV_STEP_DEVMAN_INITIALIZED);

	/* Has to be after DEVICEMAN_Init() because it depend on it to be ready */
	XDEBUG_Start();
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XDEBUG_Start failed");
	}
	XUTIL_SetInitStep(XTV_STEP_DEBUG_STARTED);

	XUTIL_SetInCriticalState(XFALSE);
	return;
}

#endif
#ifdef UNUSED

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

#ifdef XTVSER_CONFIG_MW_OPENTV

	XSTATUS stat = XSTATUS_OK;
#ifdef XTVSER_FEATURE_PDL
	int pdlsm_status = 0;
#endif /* XTVSER_FEATURE_PDL */
	static XBOOL is_initialized = XFALSE; /* Whether PVR init was done */

	XDEBUG_APIENTER_0(0u, "Start Initialization");

	*pIsDbTimeout = XFALSE;
	if (is_initialized == XFALSE) {
		is_initialized = XTRUE;
	} else {
		XERR_RAISE (stat, XINIT_ERR_ALREADY_INITIALIZED);
	}

	XUTIL_SetInCriticalState(XTRUE);
	/* DVR_Lite - XDB_Init moved from high-init */
	stat = XDB_Init();				/* NEW DB */
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XDB_Init failed");
		if (stat == XDB_ERR_INIT_TIMEOUT) {
			*pIsDbTimeout = XTRUE;
		}
	}
	XUTIL_SetInitStep(XTV_STEP_XDB_INITIALIZED);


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

/* MSCQ 643210 - Enable the xutil high init*/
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

#ifdef XTVSER_CONFIG_MW_OPENTV
	stat = BRIDGE_Init();
#endif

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
	else{
	    if ( g_IsTimeArrived == 1)
		    RCM_MW_Tuned();
	    else
			g_RcmAlreadyRun = 1;
	 }

	XUTIL_SetInitStep(XTV_STEP_RCM_RUNNING);

#ifdef XTVSER_FEATURE_PDL
	stat = IMPEXP_Init ();
	XDEBUG_ASSERT(stat == XSTATUS_OK);

#ifdef XTVSER_CONFIG_MW_OPENTV
    if(is_ms_initiated == XFALSE)
	{
		stat = MS_Init ();
		is_ms_initiated = XTRUE;
	}
	XDEBUG_ASSERT(stat == XSTATUS_OK);
#endif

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
		#ifdef XTVSER_CONFIG_MW_OPENTV
			stat = CTM_Run (45);
			XDEBUG_ASSERT(stat == XSTATUS_OK);
		#endif
	#endif
 #endif /* MSP_BUILD */
#elif defined XTVSER_FEATURE_BDL
     stat = INDEX_CONVERTER_Init ();
     XDEBUG_ASSERT(stat == XSTATUS_OK);
#endif /* XTVSER_FEATURE_PDL */

#endif /* XTVSER_CONFIG_PSC_ON */
#if ((defined (XTVSER_CONFIG_PROJECT_FOXTEL)) || (defined (XTVSER_CONFIG_PROJECT_SKYIT)) || (defined (XTVSER_FEATURE_PDL)))
    /* EMH_Init(); */			/*EMA and SEMS init - shuld move into the ocp init*/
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
#ifdef XTVSER_CONFIG_MW_NDS_CORE
    stat = XPUSHSEQ_StartTask();
    XDEBUG_ASSERT(stat == XSTATUS_OK);
#endif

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
	#ifdef XTVSER_CONFIG_MW_OPENTV
	    CommunicationInit();
	#endif

	#ifdef XTVSER_CONFIG_MW_NDS_CORE
	    HARMONIZER_Init(0);
	#endif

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
		XDEBUG_ERROR_1(0u,"XSETUP_SetXTVVersionID return - %d\n", stat);
	}

#if ((!defined (XTVSER_CONFIG_PROJECT_FOXTEL)) && (!defined (XTVSER_CONFIG_PROJECT_SKYIT)))
	/* KTAL: remove this for SKIT phase 1 - never go into power-save mode */
	/* after init of all components enable the device manager power control of devices */
#ifdef XTVSER_CONFIG_MW_NDS_CORE
#ifdef XTVSER_CONFIG_POWER_SAVE_MODE_ON
       stat = DEVICEMAN_SetPowerControl(E_DEVICEMAN_DEVICE_ALL, XTRUE);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
#endif
#else /* XTVSER_CONFIG_POWER_SAVE_MODE_ON */

	stat = DEVICEMAN_SetPowerControl(E_DEVICEMAN_DEVICE_ALL, XTRUE);
	if (stat != XSTATUS_OK)
	{
		XDEBUG_ERROR_1(0u,"DEVICEMAN_SetPowerControl return - %d\n", stat);
	}
#endif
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
	XDEBUG_APIEXIT_1(0u,"Finished Initialization");

#endif

	return;
}
#endif
/*----------------------------------------------------------------------------*/
/** @brief Dummy callback function which sets leds in recovery states.
    @param[in,out] pReserved  Reserved for future use.
*/
PRVFUNC XSTATUS XinitDummyCallback(_in_	XINIT_STATE new_init_state, _in_  XULONG user_data)
/*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XinitDummyCallback)

	XSTATUS stat = XSTATUS_OK;
    XLED_REQUEST led_request;

	switch (new_init_state) {
/*  CQ1266691: since there is no requirement for LED spin animation in degraded mode,
               this case is removed.
        case E_XINIT_STATE_NON_PVR_MODE:
			led_request.led_id = XLED_ID_SPIN;
			led_request.mode = E_XLED_OP_MODE_ANIMATE;
			led_request.request_data.speed = XLED_SPEED_PAUSE;
			stat = XMW_LED_Request(led_request);
			break; */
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

#ifdef XTVSER_CONFIG_MW_OPENTV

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

#endif
	XDEBUG_APIEXIT_1(0u,": finished. stat = 0x%x",stat );

    return stat;
}

/*===========================================================================*/
/* !!!this function should be called from not PSC context!!!*/
PUBFUNC XSTATUS XINIT_Term (void)
{

    XDEBUG_DEFINE_FUNC(XINIT_Term)

    XSTATUS stat = X_OK;

	XDEBUG_APIENTER_0(0u, "[-]");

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

#ifdef XTVSER_FEATURE_TRANSCODE_SUPPORT
	/* Forbid new transcode */
	if (stat == X_OK)
		stat = Transcode_SetIsTranscodeDisabled(XTRUE);
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_TRANSCODE_DISABLED);
	}
#endif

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

	XDEBUG_APIEXIT_1(0u,": finished. stat = 0x%x",stat );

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

#ifdef XTVSER_CONFIG_MW_OPENTV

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
			      XDEBUG_ERROR_1(0u, "DELETE CLEANUP FAILED:0x%x\n", stat);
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
	/*CQ453779: PVR operations fail to work and all contents in planner are lost*/

	if(stat == X_OK)
		PVR_StartRecovery(psc_cat_handle);
	if(stat == X_OK)
	{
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

	/* Old API. No longer in use */
    return XSTATUS_ERROR;
}

/*===========================================================================*/
PUBFUNC XSTATUS XINIT_TuneInfoArrived (void)
{

    XDEBUG_DEFINE_FUNC(XINIT_TuneInfoArrived)

	/* Old API. no longer in use. */
    return XSTATUS_ERROR;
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

	XDEBUG_APIENTER_0(0u, "[-]");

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

	XDEBUG_APIEXIT_1(0u,": finished. stat = 0x%x",stat );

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
        if (stat == X_OK)
        {
            stat = XUTIL_HIGH_Term();
            XDEBUG_LOW_REPORT_1(0u, "XUTIL_HIGH_Term done with stat = %d",stat);
        }

		if (stat == X_OK)
		{
			stat = XPUSHSEQ_Term();
			XDEBUG_LOW_REPORT_1(0u, "XPUSHSEQ_Term done with stat = %d",stat);
		}

#ifdef XTVSER_CONFIG_CRIDRES_ON
		if (stat == X_OK)
		{
			stat = CRIDRES_Term();
			XDEBUG_LOW_REPORT_1(0u, "CRIDRES_Term done with stat = %d",stat);
		}
#endif

#ifdef XTVSER_CONFIG_XPUSH_ON
#ifdef XTVSER_CONFIG_MW_OPENTV

		if (stat == X_OK)
		{
			stat = XVOD_Term();
			XDEBUG_LOW_REPORT_1(0u, "XVOD_Term done with stat = %d",stat);
		}
#endif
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

#ifdef XTVSER_CONFIG_MW_OPENTV
		if (stat == X_OK)
		{
			stat = OCP_Term();
			XDEBUG_LOW_REPORT_1(0u, "OCP_Term done with stat = %d",stat);
		}
#endif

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
			XDEBUG_LOW_REPORT_1(0u,"XDB_Term done with stat = %d",stat);
		}

		if (stat == X_OK)
		{
			stat = XINIT_XTV_UnRegisterDevmanUser();
			XDEBUG_LOW_REPORT_1(0u, "XDEVMAN_RemoveDevicesUser done with stat = %d",stat);
			stat = XDEVMAN_Term();
			XDEBUG_LOW_REPORT_1(0u, "XDEVMAN_Term done with stat = %d",stat);
		}

		/* stop MD */
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
		if (stat == X_OK) {
			meta_stat = MetaSrvTerm (XINIT_MDCallback,XNULL);
			if (meta_stat == META_ASYNCHRONOUS) {
				XINIT_WaitForMDTerm();
			} else {
				stat = X_ERROR;
			}
			XDEBUG_LOW_REPORT_1(0u, "MetaSrvTerm done with stat = %d",stat);
		}
#endif

#ifndef XTVSER_DISABLE_XTVFS
		if (stat == X_OK) {
			stat = XTVFS_ShutDown ();
			XDEBUG_LOW_REPORT_1(0u, "XTVFS_ShutDown done with stat = %d",stat);
		}
#endif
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
#ifdef XTVSER_CONFIG_MW_OPENTV

		if (stat == X_OK)
		{
			stat = XVOD_Term();
			XDEBUG_LOW_REPORT_1(0u,"XVOD_Term done with stat = %d",stat);
		}
#endif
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
#ifdef XTVSER_CONFIG_MW_OPENTV
		if (stat == X_OK)
		{
			stat = OCP_Term();
			XDEBUG_LOW_REPORT_1(0u,"OCP_Term done with stat = %d",stat);
		}
#endif

		if (stat == X_OK)
		{
			stat = RCM_Term();
			XDEBUG_LOW_REPORT_1(0u,"RCM_Term done with stat = %d",stat);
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
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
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
#endif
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

	XDEBUG_APIENTER_0(0u, "[-]");

	ticks_per_sec = X_NDS_OS_Time_Tick_Per_Sec();

	while (Is_MD_Term_Done == XFALSE)
	{
		times++;
		XDEBUG_HIGH_REPORT_1(0u, "waiting for termination to end: time %d.\n", times);
        X_NDS_OS_Time_Delay((unsigned long)(0.1 * ticks_per_sec));
	}
	XDEBUG_APIEXIT_0(0u, "waiting for termination ended.\n");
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

	XDEBUG_APIENTER_0(0u, "[-]");

	Is_MD_Term_Done = XTRUE;
	XDEBUG_APIEXIT_0(0u, "MD termination succedded.\n");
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

/**************************/
/* DVR_Lite new functions */
/**************************/

PRVFUNC XSTATUS XinitXTVBasicInit()
{
    XDEBUG_DEFINE_FUNC(XinitXTVBasicInit)
    XSTATUS	stat = X_OK;
#ifdef XTVSER_FEATURE_FAST_BOOT
	XDEVMAN_LOGICAL_DEVICE_INFO deviceInfo;
	XDEVMAN_LOGICAL_DEVICE_HANDLE phConnectedDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT nConnectedDevicesNum = 0;
	XMESSAGE_INFO msg_info;
	int i;
#endif

	XDEBUG_APIENTER_0(0u, "[-]");

	XUTIL_SetInCriticalState(XTRUE);
	XUTIL_SetInitStep(XTV_STEP_BASIC_INIT_STARTED);

	/* DVR-Lite - All the following <Comp>_Init functions should include basic construction only */
#ifdef XTVSER_FEATURE_PMON_ON
	PLOG_Init();
#endif /*XTVSER_FEATURE_PMON_ON*/

	stat = XDB_Init();
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XDB_Init failed");
	}
	XUTIL_SetInitStep(XTV_STEP_XDB_INITIALIZED);

	stat = XCLIENT_Init();
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XCLIENT_Init failed");
	}
	XUTIL_SetInitStep(XTV_STEP_XCLIENT_INITIALIZED);

	stat = XSETUP_Init();
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XSETUP_Init failed");
	}
	XUTIL_SetInitStep(XTV_STEP_XSETUP_INITIALIZED);

#ifdef XTVSER_CONFIG_MW_OPENTV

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
#endif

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

    if (stat == X_OK) {
        stat = PVR_Init ();
	} else {
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"PVR_Init failed");
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_PVR_INITIALIZED);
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
        stat = SCHEDULER_Init ();
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_SCHEDULER_INITIALIZED);
	}

    if (stat == X_OK) {
        stat = PSCCA_Init();
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_PSCCA_INITIALIZED);
	}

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

	if (stat == X_OK) {
		stat = XCA_PURCHASE_Init();
	}
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_XCA_PURCHASE_INITIALIZED);
	}

#ifdef XTVSER_CONFIG_MW_OPENTV
	stat = BRIDGE_Init();
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"BRIDGE_Init failed");
	}
	XUTIL_SetInitStep(XTV_STEP_BRIDGE_INITIALIZED);
#endif

    if (stat == X_OK) {
        stat = XSETUP_InitSetup(); // call to XSETUP new function
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_INIT_SETUP_CALLED);
	}

#ifdef XTVSER_FEATURE_PDL
	stat = IMPEXP_Init ();
	XDEBUG_ASSERT(stat == XSTATUS_OK);

#ifdef PDLSM_BUILD
	pdlsm_status = PDLSM_Init (); /* new ! */
	XDEBUG_ASSERT(pdlsm_status == 0);
#endif/* PDLSM_BUILD */

#ifdef MSP_BUILD
	stat = MSP_Init ();
	XDEBUG_ASSERT(stat == 0);
/* When compiling for bot MSP and PDLSM CTM_Run shouldn't be called
since it is already been called by PDLSM_Run.
Therefore it should be called only when teh compilation is for MSP only */
	#ifndef PDLSM_BUILD
		stat = CTM_Init(); /* new ! */
		XDEBUG_ASSERT(stat == XSTATUS_OK);
	#endif
 #endif /* MSP_BUILD */
#elif defined XTVSER_FEATURE_BDL
     stat = INDEX_CONVERTER_Init ();
     XDEBUG_ASSERT(stat == XSTATUS_OK);
#endif /* XTVSER_FEATURE_PDL */

#if ((defined (XTVSER_CONFIG_PROJECT_FOXTEL)) || (defined (XTVSER_CONFIG_PROJECT_SKYIT)) || (defined (XTVSER_FEATURE_PDL)))
    /* EMH_Init();	*/		/*EMA and SEMS init - shuld move into the ocp init*/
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
	}
	XUTIL_SetInitStep(XTV_STEP_XPUSH_INITIALIZED);
#endif /* XTVSER_CONFIG_XPUSH_ON */

#ifdef XTVSER_CONFIG_SERIES_ON
	stat = SEQ_Init();
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"SEQ_Init failed");
	}
	XUTIL_SetInitStep(XTV_STEP_SEQ_INITIALIZED);
#endif /* XTVSER_CONFIG_SERIES_ON */

#ifdef XTVSER_CONFIG_REMBOOK_ON
	stat = REMBOOK_Init();
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"REMBOOK_Init failed");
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
#ifdef XTVSER_FEATURE_XTAG
	if(stat == X_OK)
	{
		stat = XTAG_Init();
	}

	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XTAG_Init failed");
	}
	else{
		XUTIL_SetInitStep(XTV_STEP_XTAG_INITIALIZED);
	}

#endif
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
	#ifdef XTVSER_CONFIG_MW_OPENTV
	    CommunicationInit();
	#endif

	#ifdef XTVSER_CONFIG_MW_NDS_CORE
	    HARMONIZER_Init(0);
	#endif

#endif

#ifdef XTVSER_FEATURE_BDL
	if(stat == X_OK)
	{
		if(CHUNKSTAT_Init() != CHUNKSTAT_STATUS_OK)
		{
			stat = XSTATUS_ERROR;
		}
	}
#endif /* XTVSER_FEATURE_BDL */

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

	/*init error is a fatal error*/
    if (stat != X_OK) {
        PSC_SetFatalErrorInfo (stat, (XSTRING) "XinitXTVBasicInit");
    }
	else {
		/* if fast-boot is not supported - this logic will be handled on TaskXTVServices's beginning */
#ifdef XTVSER_FEATURE_FAST_BOOT
		/* check if there is a disk that is already connected at boot time. If so - this disk should be handled
		right after live-mode initialization */
		stat = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, phConnectedDevices, &nConnectedDevicesNum);
		XERR_OK_GO (stat);
		for (i=0; i<nConnectedDevicesNum; i++) {
			stat = XDEVMAN_GetDeviceInfo(phConnectedDevices[i], &deviceInfo);
			if (stat == X_OK) {
				if (deviceInfo.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE)  {
					/* a PVR disk is ready */
					/* for FAST_BOOT feature - we release the MW task here, once live mode is ready - to enable live viewing ASAP.
					For this prupose - the PVR initialization will not be done on the current context, but on Xinit's task */
					msg_info.l[0] = phConnectedDevices[i];
					stat = XInitChangeToBgContext(XTV_INIT_DISK_AVAILABLE, msg_info);
					break;
				}
			}
		}
#endif
	}

#endif /* XTVSER_CONFIG_PSC_ON */

#ifdef XTVSER_FEATURE_FAST_BOOT
	XDEBUG_EXIT_POINT;
#endif

	XDEBUG_APIEXIT_1(0u,"========= XTV BASIC INIT FINISHED: stat = 0x%x\n", stat);

    XinitBasicXtvInitDone = XTRUE;

	XUTIL_SetInCriticalState(XFALSE);


	return stat;
}

PRVFUNC XSTATUS XinitXTVPrepareLiveModeReversion ()
{
    XDEBUG_DEFINE_FUNC(XinitXTVPrepareLiveModeReversion)

    XSTATUS	stat = X_OK;

	XDEBUG_APIENTER_0(0u, "[-]");

	XUTIL_SetInCriticalState(XTRUE);
 #if XDEBUG_CONFIG_COMPILE_LEVEL != XDEBUG_LEVEL_NONE
	RUNTIME_SetFixedStatus(ABORT_DISABLED_E,E_RUNTIME_CONFIG_ON);
#endif
	XUTIL_SetInitStep(XTV_STEP_PREPARE_LIVE_STARTED);

    /* Revert all components to live-viewing mode in reverse order */
#ifdef XTVSER_FEATURE_SAM
	SAM_EnterMode(E_XMODE_LIVE, E_XMODE_ACTION_PREPARE);
	XUTIL_SetInitStep(XTV_STEP_SAM_PREPARED_LIVE);
#endif

#ifdef XTVSER_CONFIG_PSC_ON

	/* The order of the live-viewing component is important, due to dependencies */
#ifdef XTVSER_CONFIG_XPUSH_ON
    stat=XPUSHSEQ_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_XPUSH_PREPARED_LIVE);
#endif /* XTVSER_CONFIG_XPUSH_ON */

#ifdef XTVSER_CONFIG_SERIES_ON
	stat = SEQ_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_SEQ_PREPARED_LIVE);
#endif /* XTVSER_CONFIG_SERIES_ON */

#ifdef XTVSER_CONFIG_REMBOOK_ON
	stat = REMBOOK_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_REMBOOK_PREPARED_LIVE);
#endif /* XTVSER_CONFIG_REMBOOK_ON */

#ifdef XTVSER_CONFIG_BGTASK_ON
	stat=BGTASK_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_BGTASK_PREPARED_LIVE);
#endif /*XTVSER_CONFIG_BGTASK_ON*/

#ifdef XTVSER_CONFIG_PDM_ON
	sqlite3_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	stat=PDM_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_PDM_PREPARED_LIVE);
#endif /*XTVSER_CONFIG_PDM_ON*/

#ifdef XTVSER_CONFIG_HARMONIZER_ON
	#ifdef XTVSER_CONFIG_MW_NDS_CORE
	    HARMONIZER_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
		XDEBUG_ASSERT(stat == XSTATUS_OK);
		XUTIL_SetInitStep(XTV_STEP_HARMONIZER_PREPARED_LIVE);
	#endif
#endif

/* Initialization for RPC based tools - DO NOT DELETE!!! */
#ifdef XTVSER_CONFIG_RPC_ON
	/* RPC Initialization */
   XRemoteMsg_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
   XRPC_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
   XRPC_MODULES_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
#endif

   /* Initialization for DBtest Tool - DO NOT DELETE!!! */
#ifdef XTVSER_CONFIG_DBT_ON
	stat = XRemoteMsg_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	stat = DBT_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
#endif
/*
#if ((defined (XTVSER_CONFIG_PROJECT_FOXTEL)) || (defined (XTVSER_CONFIG_PROJECT_SKYIT)) || (defined (XTVSER_FEATURE_PDL)))
    EMH_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
#endif */ /* ((defined (XTVSER_CONFIG_PROJECT_FOXTEL)... */

#ifdef XTVSER_FEATURE_PDL

#ifdef MSP_BUILD
	stat = MSP_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == 0);
	XUTIL_SetInitStep(XTV_STEP_MSP_PREPARED_LIVE);
/* When compiling for bot MSP and PDLSM CTM_Run shouldn't be called
since it is already been called by PDLSM_Run.
Therefore it should be called only when teh compilation is for MSP only */
	#ifndef PDLSM_BUILD
		stat = CTM_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
		XDEBUG_ASSERT(stat == XSTATUS_OK);
		XUTIL_SetInitStep(XTV_STEP_CTM_PREPARED_LIVE);
	#endif
 #endif /* MSP_BUILD */

#ifdef PDLSM_BUILD
	pdlsm_status = PDLSM_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(pdlsm_status == 0);
	XUTIL_SetInitStep(XTV_STEP_PDLSM_PREPARED_LIVE);
#endif/* PDLSM_BUILD */
/*
    stat = MS_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_MS_PREPARED_LIVE);
*/
	stat = IMPEXP_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_IMPEXP_PREPARED_LIVE);

#endif /* XTVSER_FEATURE_PDL */

#ifdef XTVSER_CONFIG_MW_OPENTV
	stat = BRIDGE_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"BRIDGE_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE) failed");
	}
	XUTIL_SetInitStep(XTV_STEP_BRIDGE_PREPARED_LIVE);
#endif

	if (stat == X_OK) {
		stat = XCA_PURCHASE_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	}
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_XCA_PURCHASE_PREPARED_LIVE);
	}

	if (stat == X_OK) {
		stat = CACONVERT_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_CACONVERT_PREPARED_LIVE);
	}

	if (stat == X_OK) {
        stat = XSEMS_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_XSEMS_PREPARED_LIVE);
	}

	if (stat == X_OK) {
        stat = PSCCA_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_PSCCA_PREPARED_LIVE);
	}

	if (stat == X_OK) {
        stat = EXPIRY_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_EXPIRY_PREPARED_LIVE);
	}

	if (stat == X_OK) {
        stat = RENTAL_EXPIRY_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
    }

	if (stat == X_OK) {
        stat = SCHEDULER_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_SCHEDULER_PREPARED_LIVE);
	}

	if (stat == X_OK) {
		stat = XQUOTA_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_XQUOTA_PREPARED_LIVE);
	}

	stat = RCM_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, XINIT_TAG_XRCM);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"RCM_EnterMode(E_PREPARE_LIVE) failed");
	}
	XUTIL_SetInitStep(XTV_STEP_RCM_LIVE_PREPARED);

	/* Init PVR for live viewing only */
    stat = PVR_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, XINIT_TAG_XPVR);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"PVR_EnterMode(E_PREPARE_LIVE) failed");
	}
	XUTIL_SetInitStep(XTV_STEP_PVR_LIVE_PREPARED);

    if (stat == X_OK) {
        stat = CATALOG_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_CATALOG_PREPARED_LIVE);
	}

	stat = XUTIL_HIGH_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_XUTIL_HIGH_PREPARED_LIVE);

	stat = XSETUP_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_XSETUP_PREPARED_LIVE);

	stat = XUTIL_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, XINIT_TAG_XUTIL);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XUTIL_EnterMode(E_PREPARE_LIVE) failed");
	}
	XUTIL_SetInitStep(XTV_STEP_XUTIL_LIVE_PREPARED);

	stat = XCLIENT_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, XINIT_TAG_XCLIENT);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XCLIENT_EnterMode(E_PREPARE_LIVE) failed");
	}
	XUTIL_SetInitStep(XTV_STEP_XCLIENT_LIVE_PREPARED);
#ifdef XTVSER_FEATURE_XTAG
	if (stat == X_OK){
		stat = XTAG_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
		XDEBUG_ASSERT(stat == XSTATUS_OK);
	}
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XTAG_EnterMode(E_PREPARE_LIVE) failed");
	}
	else{
		XUTIL_SetInitStep(XTV_STEP_XTAG_PREPARED_LIVE);
	}
#endif
	stat = XDB_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_XDB_PREPARED_LIVE);


#endif /* XTVSER_CONFIG_PSC_ON */

	/*init error is a fatal error*/
    if (stat != X_OK) {
        PSC_SetFatalErrorInfo (stat, (XSTRING) "XinitXTVPrepareLiveModeReversion");
    }

	XDEBUG_APIEXIT_1(0u,"========= PREPARE LIVE REVERSION FINISHED: stat = 0x%x\n", stat);

	XUTIL_SetInCriticalState(XFALSE);

	return stat;
}

PRVFUNC XSTATUS XinitXTVEnterLiveModeReversion ()
{
    XDEBUG_DEFINE_FUNC(XinitXTVEnterLiveModeReversion)

    XSTATUS	stat = X_OK;

	XDEBUG_APIENTER_0(0u, "[-]");

	XUTIL_SetInCriticalState(XTRUE);

	XUTIL_SetInitStep(XTV_STEP_ENTER_LIVE_STARTED);

    /* Revert all components to live-viewing mode in reverse order */

#ifndef XTVSER_FEATURE_EMD_SUPPORT
#if defined (XTVSER_FEATURE_SAM) && !defined (XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT)
	stat = SAM_EnterMode(E_XMODE_LIVE, E_XMODE_ACTION_RUN);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"SAM_EnterMode(E_XMODE_LIVE, E_XMODE_ACTION_RUN) failed");
	}
	XUTIL_SetInitStep(XTV_STEP_SAM_LIVE_INITIALIZED);
#endif
#endif

#ifdef XTVSER_FEATURE_NO_INTERNAL_DISK
#ifdef XTVSER_FEATURE_PCDB
           stat = PCDB_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, NULL, 0);
#endif  /*XTVSER_FEATURE_PCDB*/
#endif  /*XTVSER_FEATURE_NO_INTERNAL_DISK*/

#ifdef XTVSER_CONFIG_PSC_ON

	/* The order of the live-viewing component is important, due to dependencies */
#ifdef XTVSER_CONFIG_XPUSH_ON
    stat=XPUSHSEQ_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_XPUSH_LIVE_INITIALIZED);
#endif /* XTVSER_CONFIG_XPUSH_ON */

#ifdef XTVSER_CONFIG_SERIES_ON
	stat = SEQ_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_SEQ_LIVE_INITIALIZED);
#endif /* XTVSER_CONFIG_SERIES_ON */

#ifdef XTVSER_CONFIG_REMBOOK_ON
	stat = REMBOOK_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_REMBOOK_LIVE_INITIALIZED);
#endif /* XTVSER_CONFIG_REMBOOK_ON */

#ifdef XTVSER_CONFIG_BGTASK_ON
	stat=BGTASK_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_BGTASK_LIVE_INITIALIZED);
#endif /*XTVSER_CONFIG_BGTASK_ON*/

#ifdef XTVSER_CONFIG_PDM_ON
	sqlite3_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	stat=PDM_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_PDM_LIVE_INITIALIZED);
#endif /*XTVSER_CONFIG_PDM_ON*/

#ifdef XTVSER_CONFIG_HARMONIZER_ON
	#ifdef XTVSER_CONFIG_MW_NDS_CORE
	    HARMONIZER_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
		XDEBUG_ASSERT(stat == XSTATUS_OK);
		XUTIL_SetInitStep(XTV_STEP_HARMONIZER_LIVE_INITIALIZED);
	#endif
#endif

/* Initialization for RPC based tools - DO NOT DELETE!!! */
#ifdef XTVSER_CONFIG_RPC_ON
	/* RPC Initialization */
   XRemoteMsg_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
   XRPC_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
   XRPC_MODULES_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
#endif

   /* Initialization for DBtest Tool - DO NOT DELETE!!! */
#ifdef XTVSER_CONFIG_DBT_ON
	stat = XRemoteMsg_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	stat = DBT_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
#endif

/*#if ((defined (XTVSER_CONFIG_PROJECT_FOXTEL)) || (defined (XTVSER_CONFIG_PROJECT_SKYIT)) || (defined (XTVSER_FEATURE_PDL)))
    EMH_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
#endif */ /* ((defined (XTVSER_CONFIG_PROJECT_FOXTEL)... */

#ifdef XTVSER_FEATURE_PDL

#ifdef MSP_BUILD
	stat = MSP_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == 0);
	XUTIL_SetInitStep(XTV_STEP_MSP_LIVE_INITIALIZED);
/* When compiling for bot MSP and PDLSM CTM_Run shouldn't be called
since it is already been called by PDLSM_Run.
Therefore it should be called only when teh compilation is for MSP only */
	#ifndef PDLSM_BUILD
		stat = CTM_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
		XDEBUG_ASSERT(stat == XSTATUS_OK);
		XUTIL_SetInitStep(XTV_STEP_CTM_LIVE_INITIALIZED);
	#endif
 #endif /* MSP_BUILD */

#ifdef PDLSM_BUILD
	pdlsm_status = PDLSM_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(pdlsm_status == 0);
	XUTIL_SetInitStep(XTV_STEP_PDLSM_LIVE_INITIALIZEDE);
#endif/* PDLSM_BUILD */
/*
    stat = MS_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_MS_LIVE_INITIALIZED);
*/
	stat = IMPEXP_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_IMPEXP_LIVE_INITIALIZED);

#endif /* XTVSER_FEATURE_PDL */

#ifdef XTVSER_CONFIG_MW_OPENTV
	stat = BRIDGE_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"BRIDGE_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE) failed");
	}
	XUTIL_SetInitStep(XTV_STEP_BRIDGE_LIVE_INITIALIZED);
#endif

	if (stat == X_OK) {
		stat = XCA_PURCHASE_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	}
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_XCA_PURCHASE_LIVE_INITIALIZED);
	}

	if (stat == X_OK) {
		stat = CACONVERT_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_CACONVERT_LIVE_INITIALIZED);
	}

	if (stat == X_OK) {
        stat = XSEMS_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_XSEMS_LIVE_INITIALIZED);
	}

	if (stat == X_OK) {
        stat = PSCCA_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_PSCCA_LIVE_INITIALIZED);
	}

	if (stat == X_OK) {
        stat = EXPIRY_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_EXPIRY_LIVE_INITIALIZED);
	}

	if (stat == X_OK) {
        stat = RENTAL_EXPIRY_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
    }

	if (stat == X_OK) {
        stat = SCHEDULER_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_SCHEDULER_LIVE_INITIALIZED);
	}

	if (stat == X_OK) {
		stat = XQUOTA_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_XQUOTA_LIVE_INITIALIZED);
	}

	stat = RCM_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, XINIT_TAG_XRCM);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"RCM_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN) failed");
	}
	XUTIL_SetInitStep(XTV_STEP_RCM_LIVE_INITIALIZED);

	/* Init PVR for live viewing only */
    stat = PVR_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, XINIT_TAG_XPVR);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"PVR_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN) failed");
	}
	XUTIL_SetInitStep(XTV_STEP_PVR_LIVE_INITIALIZED);

/*Harsha_H1: Start of changes made as part of AMS support in LIVE only mode - CQ960795*/
#ifdef XTVSER_CONFIG_AMS_SUPPORT
	if(stat == X_OK)
	{
		AMS_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	}
#endif
/*Harsha_H1: End of changes made as part of AMS support in LIVE only mode - CQ960795*/

    if (stat == X_OK) {
        stat = CATALOG_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
    }

	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_CATALOG_LIVE_INITIALIZED);
	}

#ifdef XTVSER_FEATURE_EMD_SUPPORT
    /* Revert DP to live mode  here for safe removal */
    /* DP should revert to live only after the clients revert to live */
    DBP_SetCurrentSystemMode(PVRDB_DB_TYPE_PLANNER,DVR_SYSTEM_MODE_LIVE);

    DBP_SetCurrentSystemMode(PVRDB_DB_TYPE_SIGNUP,DVR_SYSTEM_MODE_LIVE);

#if defined (XTVSER_FEATURE_SAM) && !defined (XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT)
    stat = SAM_EnterMode(E_XMODE_LIVE, E_XMODE_ACTION_RUN);

    XDEBUG_ASSERT(stat == XSTATUS_OK);
    if(stat != X_OK)
    {
        XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"SAM_EnterMode(E_XMODE_LIVE, E_XMODE_ACTION_RUN) failed");
    }
    XUTIL_SetInitStep(XTV_STEP_SAM_LIVE_INITIALIZED);
#endif
#endif

#ifdef XTVSER_FEATURE_XTAG
	if (stat == X_OK){
		stat = XTAG_EnterMode(SYSTEM_MODE_LIVE_ONLY,E_XMODE_ACTION_RUN,XInitEnterModeCallback,0);
		XDEBUG_ASSERT(stat == XSTATUS_OK);
	}
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XTAG_EnterMode(E_RUN_LIVE) failed");
	}
	else
		XUTIL_SetInitStep(XTV_STEP_XTAG_LIVE_INITIALIZED);
#endif
	stat = XUTIL_HIGH_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_XUTIL_HIGH_LIVE_INITIALIZED);

	stat = XSETUP_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_XSETUP_LIVE_INITIALIZED);

	stat = XUTIL_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, XINIT_TAG_XUTIL);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XUTIL_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN) failed");
	}
	XUTIL_SetInitStep(XTV_STEP_XUTIL_LIVE_INITIALIZED);

	stat = XCLIENT_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, XINIT_TAG_XCLIENT);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XCLIENT_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN) failed");
	}
	XUTIL_SetInitStep(XTV_STEP_XCLIENT_LIVE_INITIALIZED);

#endif /* XTVSER_CONFIG_PSC_ON */

	/*init error is a fatal error*/
    if (stat != X_OK) {
        PSC_SetFatalErrorInfo (stat, (XSTRING) "XinitXTVEnterLiveModeReversion");
    }

	XDEBUG_APIEXIT_1(0u,"========= ENTER LIVE REVERSION FINISHED: stat = 0x%x\n", stat);

	XUTIL_SetInCriticalState(XFALSE);

	return stat;
}

PRVFUNC XSTATUS XinitXTVPrepareLiveMode ()
{
    XDEBUG_DEFINE_FUNC(XinitXTVPrepareLiveMode)

    XSTATUS	stat = X_OK;

	XDEBUG_APIENTER_0(0u, "[-]");

	XUTIL_SetInCriticalState(XTRUE);

	XUTIL_SetInitStep(XTV_STEP_PREPARE_LIVE_STARTED);

 #if XDEBUG_CONFIG_COMPILE_LEVEL != XDEBUG_LEVEL_NONE
	RUNTIME_SetFixedStatus(ABORT_DISABLED_E,E_RUNTIME_CONFIG_ON);
#endif
    /* initialize all modules */
	/* live viewing related modules are initialized first in order to be able to do live tuning event when disk is not available */

	/* The order of the live-viewing component is important, due to dependencies */
#ifdef XTVSER_FEATURE_SAM
	SAM_EnterMode(E_XMODE_LIVE, E_XMODE_ACTION_PREPARE);
	XUTIL_SetInitStep(XTV_STEP_SAM_PREPARED_LIVE);
#endif

    /*
     * CSCvb37703 - [DBS-FR 3304] 4k stuck with "hello" massage without a reason.
     * CSCvb37735 - [DBS-FR 3308] Error massege "PVR functionality not available "
     * The DeviceMan connection manager trigger was moved from XDEV_DISCOVERY_Init()
     * to ensure all the XTV sub-components are initialized.
     */
    stat = XDEVMAN_INIT_ConMgr();
    XDEBUG_ASSERT(stat == XSTATUS_OK);
    if(stat != X_OK)
    {
        XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XDEVMAN_INIT_ConMgr(E_PREPARE_LIVE) failed");
    }
    XUTIL_SetInitStep(XTV_STEP_XDEVMAN_CON_MGR_INITIALIZED);

	stat = XCLIENT_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, XINIT_TAG_XCLIENT);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XCLIENT_EnterMode(E_PREPARE_LIVE) failed");
	}
	XUTIL_SetInitStep(XTV_STEP_XCLIENT_LIVE_PREPARED);

	stat = XUTIL_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, XINIT_TAG_XUTIL);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XUTIL_EnterMode(E_PREPARE_LIVE) failed");
	}
	XUTIL_SetInitStep(XTV_STEP_XUTIL_LIVE_PREPARED);

#ifdef XTVSER_CONFIG_PSC_ON
	stat = RCM_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, XINIT_TAG_XRCM);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"RCM_EnterMode(E_PREPARE_LIVE) failed");
	}
	XUTIL_SetInitStep(XTV_STEP_RCM_LIVE_PREPARED);

	/* Init PVR for live viewing only */
    stat = PVR_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, XINIT_TAG_XPVR);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"PVR_EnterMode(E_PREPARE_LIVE) failed");
	}
	XUTIL_SetInitStep(XTV_STEP_PVR_LIVE_PREPARED);

	/* Call EnterMode(E_PREPARE_LIVE) also for XTV components that are not active on live mode - for consistency. */

	/* The order of the following components is arbitrary. */
	stat = XDB_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_XDB_PREPARED_LIVE);

	stat = XSETUP_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_XSETUP_PREPARED_LIVE);

	stat = XUTIL_HIGH_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_XUTIL_HIGH_PREPARED_LIVE);

    if (stat == X_OK) {
        stat = CATALOG_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_CATALOG_PREPARED_LIVE);
	}

	if (stat == X_OK) {
		stat = XQUOTA_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_XQUOTA_PREPARED_LIVE);
	}

	if (stat == X_OK) {
        stat = SCHEDULER_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_SCHEDULER_PREPARED_LIVE);
	}

	if (stat == X_OK) {
        stat = EXPIRY_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_EXPIRY_PREPARED_LIVE);
	}

	if (stat == X_OK) {
        stat = PSCCA_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_PSCCA_PREPARED_LIVE);
	}
	if (stat == X_OK) {
        stat = RENTAL_EXPIRY_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
    }

	if (stat == X_OK) {
        stat = XSEMS_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_XSEMS_PREPARED_LIVE);
	}

	if (stat == X_OK) {
		stat = CACONVERT_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_CACONVERT_PREPARED_LIVE);
	}

	if (stat == X_OK) {
		stat = XCA_PURCHASE_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	}
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_XCA_PURCHASE_PREPARED_LIVE);
	}

#ifdef XTVSER_CONFIG_MW_OPENTV
	stat = BRIDGE_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"BRIDGE_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE) failed");
	}
	XUTIL_SetInitStep(XTV_STEP_BRIDGE_PREPARED_LIVE);
#endif

#ifdef XTVSER_FEATURE_PDL
	stat = IMPEXP_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_IMPEXP_PREPARED_LIVE);
/*
    stat = MS_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_MS_PREPARED_LIVE);
*/
#ifdef PDLSM_BUILD
	pdlsm_status = PDLSM_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(pdlsm_status == 0);
	XUTIL_SetInitStep(XTV_STEP_PDLSM_PREPARED_LIVE);
#endif/* PDLSM_BUILD */

#ifdef MSP_BUILD
	stat = MSP_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == 0);
	XUTIL_SetInitStep(XTV_STEP_MSP_PREPARED_LIVE);
/* When compiling for bot MSP and PDLSM CTM_Run shouldn't be called
since it is already been called by PDLSM_Run.
Therefore it should be called only when teh compilation is for MSP only */
	#ifndef PDLSM_BUILD
		stat = CTM_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
		XDEBUG_ASSERT(stat == XSTATUS_OK);
		XUTIL_SetInitStep(XTV_STEP_CTM_PREPARED_LIVE);
	#endif
 #endif /* MSP_BUILD */

#endif /* XTVSER_FEATURE_PDL */

#endif /* XTVSER_CONFIG_PSC_ON */

/*#if ((defined (XTVSER_CONFIG_PROJECT_FOXTEL)) || (defined (XTVSER_CONFIG_PROJECT_SKYIT)) || (defined (XTVSER_FEATURE_PDL)))
    EMH_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
#endif*/ /* ((defined (XTVSER_CONFIG_PROJECT_FOXTEL)... */

#ifdef XTVSER_CONFIG_XPUSH_ON
    stat=XPUSHSEQ_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_XPUSH_PREPARED_LIVE);
#endif /* XTVSER_CONFIG_XPUSH_ON */

#ifdef XTVSER_CONFIG_SERIES_ON
	stat = SEQ_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_SEQ_PREPARED_LIVE);
#endif /* XTVSER_CONFIG_SERIES_ON */

#ifdef XTVSER_CONFIG_REMBOOK_ON
	stat = REMBOOK_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_REMBOOK_PREPARED_LIVE);
#endif /* XTVSER_CONFIG_REMBOOK_ON */

#ifdef XTVSER_CONFIG_BGTASK_ON
	stat=BGTASK_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_BGTASK_PREPARED_LIVE);
#endif /*XTVSER_CONFIG_BGTASK_ON*/
#ifdef XTVSER_FEATURE_XTAG
 	if (stat == X_OK) {
		stat = XTAG_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	}
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XTAG_EnterMode(E_PREPARE_LIVE) failed");
	}
	else
	{
		XUTIL_SetInitStep(XTV_STEP_XTAG_PREPARED_LIVE);
	}
#endif
#ifdef XTVSER_CONFIG_PDM_ON
	sqlite3_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	stat=PDM_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_PDM_PREPARED_LIVE);
#endif /*XTVSER_CONFIG_PDM_ON*/

#ifdef XTVSER_CONFIG_HARMONIZER_ON
	#ifdef XTVSER_CONFIG_MW_NDS_CORE
	    HARMONIZER_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
		XDEBUG_ASSERT(stat == XSTATUS_OK);
		XUTIL_SetInitStep(XTV_STEP_HARMONIZER_PREPARED_LIVE);
	#endif
#endif

/* Initialization for RPC based tools - DO NOT DELETE!!! */
#ifdef XTVSER_CONFIG_RPC_ON
	/* RPC Initialization */
   XRemoteMsg_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
   XRPC_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
   XRPC_MODULES_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
#endif

   /* Initialization for DBtest Tool - DO NOT DELETE!!! */
#ifdef XTVSER_CONFIG_DBT_ON
	stat = XRemoteMsg_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	stat = DBT_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
#endif


	/*init error is a fatal error*/
    if (stat != X_OK) {
        PSC_SetFatalErrorInfo (stat, (XSTRING) "XinitXTVPrepareLiveMode");
    }

	XDEBUG_APIEXIT_1(0u,"========= PREPARE LIVE FINISHED: stat = 0x%x\n", stat);

	XUTIL_SetInCriticalState(XFALSE);

	return stat;
}

PRVFUNC XSTATUS XinitXTVEnterLiveMode ()
{
    XDEBUG_DEFINE_FUNC(XinitXTVEnterLiveMode)

    XSTATUS	stat = X_OK;

	XDEBUG_APIENTER_0(0u, "[-]");

	XUTIL_SetInCriticalState(XTRUE);

	XUTIL_SetInitStep(XTV_STEP_ENTER_LIVE_STARTED);

    /* initialize all modules */
	/* live viewing related modules are initialized first in order to be able to do live tuning event when disk is not available */
#if defined (XTVSER_FEATURE_SAM) && !defined (XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT)
	stat = SAM_EnterMode(E_XMODE_LIVE, E_XMODE_ACTION_RUN);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"SAM_EnterMode(E_XMODE_LIVE, E_XMODE_ACTION_RUN) failed");
	}
	XUTIL_SetInitStep(XTV_STEP_SAM_LIVE_INITIALIZED);
#endif

	stat = XCLIENT_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, XINIT_TAG_XCLIENT);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XCLIENT_EnterMode(E_LIVE_MODE) failed");
	}
	XUTIL_SetInitStep(XTV_STEP_XCLIENT_LIVE_INITIALIZED);

	/* Register for braodcast notifications from XClient */
	stat = XCLIENT_RegisterBroadcast((XUCHAR *)PSC_XCLIENT_NAME, E_XCLIENT_NOTIFY_TYPE_FUNCTION, XTV_ClientNotify);
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_PSC_XCLIENT_READY);
	}

#ifdef XTVSER_FEATURE_FAST_BOOT
#if defined( CDI ) || defined (XTVSER_CONFIG_MS_ON)
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XCLIENT_RegisterBroadcast failed");
		XDEBUG_ASSERT(stat == XSTATUS_OK);
	}
    if(is_ms_initiated == XFALSE)
    {
        if(stat == X_OK)
    	{
    		stat = MS_Init ();
            is_ms_initiated = XTRUE;
    	}
    	if(stat != X_OK)
    	{
    		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"MS_Init failed");
    		XDEBUG_ASSERT(stat == XSTATUS_OK);
    	}
    }
#endif
#endif /* CDI */
#endif

	stat = XUTIL_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, XINIT_TAG_XUTIL);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XUTIL_EnterMode(E_LIVE_MODE) failed");
	}
	XUTIL_SetInitStep(XTV_STEP_XUTIL_LIVE_INITIALIZED);

#ifdef XTVSER_CONFIG_PSC_ON
	stat = RCM_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, XINIT_TAG_XRCM);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"RCM_EnterMode(E_LIVE_MODE) failed");
	}
	XUTIL_SetInitStep(XTV_STEP_RCM_LIVE_INITIALIZED);

	/* Init PVR for live viewing only */
    stat = PVR_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, XINIT_TAG_XPVR);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"PVR_EnterMode(E_LIVE_MODE) failed");
	}
	XUTIL_SetInitStep(XTV_STEP_PVR_LIVE_INITIALIZED);



	/* Call EnterMode(E_PREPARE_LIVE) also for XTV components that are not active on live mode - for consistency. */

	/* The order of the following components is arbitrary. */
	stat = XDB_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_XDB_LIVE_INITIALIZED);

	stat = XSETUP_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_XSETUP_LIVE_INITIALIZED);

	stat = XUTIL_HIGH_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_XUTIL_HIGH_LIVE_INITIALIZED);

    if (stat == X_OK) {
        stat = CATALOG_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_CATALOG_LIVE_INITIALIZED);
	}

/*Harsha_H1: Start of changes made as part of AMS support in LIVE only mode - CQ960795*/
#ifdef XTVSER_CONFIG_AMS_SUPPORT
	if(stat == X_OK)
	{
		AMS_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	}
#endif
/*Harsha_H1: End of changes made as part of AMS support in LIVE only mode - CQ960795*/

	if (stat == X_OK) {
		stat = XQUOTA_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_XQUOTA_LIVE_INITIALIZED);
	}

	if (stat == X_OK) {
        stat = SCHEDULER_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_SCHEDULER_LIVE_INITIALIZED);
	}

	if (stat == X_OK) {
        stat = EXPIRY_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_EXPIRY_LIVE_INITIALIZED);
	}

	if (stat == X_OK) {
        stat = PSCCA_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_PSCCA_LIVE_INITIALIZED);
	}

	if (stat == X_OK) {
        stat = RENTAL_EXPIRY_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
    }

	if (stat == X_OK) {
        stat = XSEMS_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_XSEMS_LIVE_INITIALIZED);
	}

	if (stat == X_OK) {
		stat = CACONVERT_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_CACONVERT_LIVE_INITIALIZED);
	}

	if (stat == X_OK) {
		stat = XCA_PURCHASE_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	}
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_XCA_PURCHASE_LIVE_INITIALIZED);
	}

#ifdef XTVSER_CONFIG_MW_OPENTV
	stat = BRIDGE_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"BRIDGE_Init failed");
	}
	XUTIL_SetInitStep(XTV_STEP_BRIDGE_LIVE_INITIALIZED);
#endif

#ifdef XTVSER_FEATURE_PDL
	stat = IMPEXP_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_IMPEXP_LIVE_INITIALIZED);
/*
    stat = MS_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_MS_LIVE_INITIALIZED);
*/
#ifdef PDLSM_BUILD
	pdlsm_status = PDLSM_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(pdlsm_status == 0);
	XUTIL_SetInitStep(XTV_STEP_PDLSM_LIVE_INITIALIZED);
#endif/* PDLSM_BUILD */

#ifdef MSP_BUILD
	stat = MSP_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == 0);
	XUTIL_SetInitStep(XTV_STEP_MSP_LIVE_INITIALIZED);
/* When compiling for bot MSP and PDLSM CTM_Run shouldn't be called
since it is already been called by PDLSM_Run.
Therefore it should be called only when teh compilation is for MSP only */
	#ifndef PDLSM_BUILD
		stat = CTM_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
		XDEBUG_ASSERT(stat == XSTATUS_OK);
		XUTIL_SetInitStep(XTV_STEP_CTM_LIVE_INITIALIZED);
	#endif
 #endif /* MSP_BUILD */

#endif /* XTVSER_FEATURE_PDL */

#endif /* XTVSER_CONFIG_PSC_ON */

/*#if ((defined (XTVSER_CONFIG_PROJECT_FOXTEL)) || (defined (XTVSER_CONFIG_PROJECT_SKYIT)) || (defined (XTVSER_FEATURE_PDL)))
    EMH_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
#endif*/ /* ((defined (XTVSER_CONFIG_PROJECT_FOXTEL)... */

#ifdef XTVSER_CONFIG_XPUSH_ON
    stat=XPUSHSEQ_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_XPUSH_LIVE_INITIALIZED);
#endif /* XTVSER_CONFIG_XPUSH_ON */

#ifdef XTVSER_CONFIG_SERIES_ON
	stat = SEQ_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_SEQ_LIVE_INITIALIZED);
#endif /* XTVSER_CONFIG_SERIES_ON */

#ifdef XTVSER_CONFIG_REMBOOK_ON
	stat = REMBOOK_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_REMBOOK_LIVE_INITIALIZED);
#endif /* XTVSER_CONFIG_REMBOOK_ON */

#ifdef XTVSER_CONFIG_BGTASK_ON
	stat=BGTASK_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_BGTASK_LIVE_INITIALIZED);
#endif /*XTVSER_CONFIG_BGTASK_ON*/
#ifdef XTVSER_FEATURE_XTAG
	if (stat == X_OK) {
        stat = XTAG_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
    }

	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XTAG_EnterMode(E_RUN_LIVE) failed");
	}
	else
	{
		XUTIL_SetInitStep(XTV_STEP_XTAG_LIVE_INITIALIZED);
	}
#endif
#ifdef XTVSER_CONFIG_PDM_ON
	sqlite3_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	stat=PDM_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_PDM_LIVE_INITIALIZED);
#endif /*XTVSER_CONFIG_PDM_ON*/

#ifdef XTVSER_CONFIG_HARMONIZER_ON
	#ifdef XTVSER_CONFIG_MW_NDS_CORE
	    HARMONIZER_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
		XDEBUG_ASSERT(stat == XSTATUS_OK);
		XUTIL_SetInitStep(XTV_STEP_HARMONIZER_LIVE_INITIALIZED);
	#endif
#endif

/* Initialization for RPC based tools - DO NOT DELETE!!! */
#ifdef XTVSER_CONFIG_RPC_ON

#ifdef XTVSER_CONFIG_PROJECT_FOXTEL
	/* changing the default bitrate */
	stat =  XSETUP_SetDefaultAverageBitrate (XMWINIT_DEFAULT_BITRATE * BYTE_PER_MEGA);
#endif /* XTVSER_CONFIG_PROJECT_FOXTEL */

	/* RPC Initialization */
   XRemoteMsg_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
   XRPC_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
   XRPC_MODULES_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
#endif

   /* Initialization for DBtest Tool - DO NOT DELETE!!! */
#ifdef XTVSER_CONFIG_DBT_ON
	stat = XRemoteMsg_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	stat = DBT_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
#endif

#ifdef XTVSER_FEATURE_NO_INTERNAL_DISK
#ifdef XTVSER_FEATURE_PCDB
        stat = PCDB_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
#endif /*XTVSER_FEATURE_PCDB*/
#endif /*XTVSER_FEATURE_NO_INTERNAL_DISK*/

	/*init error is a fatal error*/
    if (stat != X_OK) {
        PSC_SetFatalErrorInfo (stat, (XSTRING) "XinitXTVEnterLiveMode");
    }

	XDEBUG_APIEXIT_1(0u,"========= INIT LIVE FINISHED: stat = 0x%x\n", stat);

    XINIT_XTV_Init_Live_flag = XTRUE;

	XUTIL_SetInCriticalState(XFALSE);
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
     XINIT_XTV_Run_flag = XFALSE;
#endif

    return stat;
}

PRVFUNC XSTATUS XinitLiveModeActions(XBOOL bReversion)
{
	XDEBUG_DEFINE_FUNC(XinitLiveModeActions)

	XSTATUS stat = XSTATUS_OK;

	XDEBUG_APIENTER_0(0u, "[-]");

	if (!bReversion) {
		stat = XinitXTVPrepareLiveMode();
	}
	else {
		stat = XinitXTVPrepareLiveModeReversion();
	}
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XinitXTVPrepareLiveMode failed");
	}
	XUTIL_SetInitStep(XTV_STEP_XTV_LIVE_PREPARED);

	if (!bReversion) {
		stat = XinitXTVEnterLiveMode();
	}
	else {
		stat = XinitXTVEnterLiveModeReversion();
	}
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XinitXTVEnterLiveMode failed");
	}
	XUTIL_SetInitStep(XTV_STEP_XTV_LIVE_InitIALIZED);

    XDEBUG_APIEXIT_1(0u,"========= LIVE MODE ACTIONS FINISHED: stat = 0x%x\n", stat);

	return stat;
}

PRVFUNC void XinitLiveInitActions()
{
	XDEBUG_DEFINE_FUNC(XinitLiveInitActions)

	XSTATUS stat = XSTATUS_OK;
	static XBOOL is_live_initialized = XFALSE; /* Whether LIVE init was done */

	XDEBUG_APIENTER_0(0u,"Start Initialization");

	if (is_live_initialized == XFALSE) {
		is_live_initialized = XTRUE;
	} else {
		XERR_RAISE (stat, XINIT_ERR_ALREADY_INITIALIZED);
	}

	if (XinitBasicXtvInitDone == XFALSE) {
		stat = XinitXTVBasicInit();
		XDEBUG_ASSERT(stat == XSTATUS_OK);
		if(stat != X_OK)
		{
			XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XinitXTVBasicInit failed");
		}
		XUTIL_SetInitStep(XTV_STEP_XTV_BASIC_INIT_DONE);
	}

	stat = XinitLiveModeActions(XFALSE);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XinitLiveModeActions failed");
	}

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
	XDEBUG_APIEXIT_0(0u,"Finished Initialization");

	return;
}

PRVFUNC void XinitLiveInitEntryAction(_in_out_ void *pReserved)
{
	XDEBUG_DEFINE_FUNC(XinitLiveInitEntryAction)

	XSTATUS stat = XSTATUS_OK;

	XDEBUG_APIENTER_0(0u, "[-]");

	XinitLiveInitActions ();
	stat = XUTIL_GetFatalError();
	if (stat == X_OK) {
		CurrentMode = SYSTEM_MODE_LIVE_ONLY;
		FSM_Input (XinitFsm, E_XINIT_INPUT_LIVE_INIT_ENDED);
	} else {
		FSM_Input (XinitFsm, E_XINIT_INPUT_PERSISTENT_FATAL_ERROR);
	}

	XDEBUG_APIEXIT_1(0u,": finished. stat = 0x%x",stat );
	return;
}

PRVFUNC void XinitLiveInitializedEntryAction(_in_out_ void *pReserved)
{
	XDEBUG_DEFINE_FUNC(XinitLiveInitializedEntryAction)

	XSTATUS stat = XSTATUS_OK;
//	UNUSED_ARG(stat)

	XDEBUG_APIENTER_0(0u, "[-]");

	stat = XinitNotifyStateChanged (E_XINIT_STATE_LIVE_INITIALIZED);

	if (XinitTimeAvailable == XTRUE) {
		FSM_Input (XinitFsm, E_XINIT_INPUT_48_TIME_ARRIVED);
	}

	if (XinitSiInfoAvailable == XTRUE) {
		FSM_Input (XinitFsm, E_XINIT_INPUT_48_SI_INFO_ARRIVED);
	}

	if (XinitTimeAvailable && XinitSiInfoAvailable) {
		FSM_Input (XinitFsm, E_XINIT_INPUT_TIME_AND_SI_INFO_ARRIVED);
	}

	if ((XinitNewPvrDiskIsActive == XTRUE) && (XinitPvrEnabledByClient == XTRUE)) {
		FSM_Input (XinitFsm, E_XINIT_INPUT_PVR_DISK);
	}
#ifdef INTERNALMEMORYRECORDING
	X48_PostDiskDetection();
#endif

	XDEBUG_APIEXIT_1(0u,": finished. stat = 0x%x",stat );
	return;
}

PRVFUNC void XinitLiveModeEntryAction(_in_out_ void *pReserved)
{
	XDEBUG_DEFINE_FUNC(XinitLiveModeEntryAction)

	XSTATUS stat = XSTATUS_OK;
//	UNUSED_ARG(stat)

	XDEBUG_APIENTER_0(0u, "[-]");

	stat = XinitNotifyStateChanged (E_XINIT_STATE_LIVE_MODE);

	/* Check if a new PVR disk is active. If so - trigger PVR mode */
	if ((XinitNewPvrDiskIsActive == XTRUE) && (XinitPvrEnabledByClient == XTRUE)) {
		FSM_Input (XinitFsm, E_XINIT_INPUT_PVR_DISK);
	}

	XDEBUG_APIEXIT_1(0u,": finished. stat = 0x%x",stat );
	return;
}

PRVFUNC void XinitTimeArrivedLiveEntryAction(_in_out_ void *pReserved)
{
    XDEBUG_DEFINE_FUNC(XinitTimeArrivedLiveEntryAction)

    XSTATUS stat = XSTATUS_OK;

	XDEBUG_APIENTER_0(0u, "[-]");

	stat = XinitTimeArrivedLiveActions();

    XDEBUG_APIEXIT_1(0u,"===========LIVE TIME ARRIVED FINISHED:STAT:0x%x===\n", stat);
	/* if both time and si_info arrived - move to steady live mode state */
	if (XinitSiInfoAvailable) {
		FSM_Input (XinitFsm, E_XINIT_INPUT_TIME_AND_SI_INFO_ARRIVED);
	}
}

PRVFUNC XSTATUS XinitTimeArrivedLiveActions()
{
    XSTATUS stat = X_OK;

    /*don't re enter this function*/
    if (XinitTimeAvailableForLive) {
         return stat;
	}

	XUTIL_SetInCriticalState(XTRUE);

	stat = PSC_GetFatalError ();
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_TIME_ARRIVED_LIVE);
	}

    /*set time available flag*/
    if (stat == X_OK)
        stat = XUTIL_SetTimeAvailable ();
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_TIME_IS_AVAILABLE);
	}

	XinitTimeAvailableForLive = XTRUE;
	XUTIL_SetInCriticalState(XFALSE);

	return stat;
}

PRVFUNC void XinitSiInfoArrivedLiveEntryAction(_in_out_ void *pReserved)
{

	XDEBUG_DEFINE_FUNC(XinitSiInfoArrivedLiveEntryAction)

    XSTATUS stat = XSTATUS_OK;

	XDEBUG_APIENTER_0(0u, "[-]");

	stat = XinitSiInfoArrivedLiveActions();

	XDEBUG_APIEXIT_1(0u,"===============LIVE TUNE INFO FINISHED:STAT:0x%x===\n", stat);
	/* if both time and si_info arrived - move to steady live mode state */
	if (XinitTimeAvailable) {
		FSM_Input (XinitFsm, E_XINIT_INPUT_TIME_AND_SI_INFO_ARRIVED);
	}
}

PRVFUNC XSTATUS XinitSiInfoArrivedLiveActions()
{
	XDEBUG_DEFINE_FUNC(XinitSiInfoArrivedLiveActions)

    XSTATUS stat = X_OK;

    XDEBUG_APIENTER_0(0u, "[-]");

    /*don't re enter this function*/
    if (XinitSiInfoAvailableForLive) {
		return stat;
	}

	XUTIL_SetInCriticalState(XTRUE);

    stat = PSC_GetFatalError ();
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_TUNE_INFO_ARRIVED_LIVE);
	}

	XinitSiInfoAvailableForLive = XTRUE;
	XUTIL_SetInCriticalState(XFALSE);

	XDEBUG_APIEXIT_1(0u,": finished. stat = 0x%x",stat );

	return stat;
}

PRVFUNC void XinitPvrModeActions(XBOOL *pIsDbTimeout)
{
	XDEBUG_DEFINE_FUNC(XinitPvrModeActions)

	XSTATUS stat = XSTATUS_OK;
	*pIsDbTimeout = XFALSE;

	XDEBUG_APIENTER_0(0u,  "Start PVR Initialization");

#ifdef PSC_DEBUG_ON
	/* First, call XDEBUG to enter PVR mode */
	 stat = XDEBUG_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, XINIT_TAG_XDEBUG);
	 if(stat != X_OK)
	 {
 		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XDEBUG_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE) failed");
	 }
	 XUTIL_SetInitStep(XTV_STEP_DEBUG_PVR_PREPARED);

	 stat = XDEBUG_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, XINIT_TAG_XDEBUG);
	 if(stat != X_OK)
	 {
 		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XDEBUG_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN) failed");
	 }
	 XUTIL_SetInitStep(XTV_STEP_DEBUG_PVR_INITIALIZED);
#endif /* PSC_DEBUG_ON */

	/* Call XTV's prepare/init functions for PVR mode */
	stat = XinitXTVPreparePvrMode(pIsDbTimeout);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XinitXTVPreparePvrMode failed");
	}
	XUTIL_SetInitStep(XTV_STEP_XTV_PVR_PREPARED);

	/* Call XTV's start/run/enter functions for PVR mode */
	stat = XinitXTVEnterPvrMode(pIsDbTimeout);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XinitXTVEnterPvrMode failed");
	}
	XUTIL_SetInitStep(XTV_STEP_XTV_PVR_INITIALIZED);

#if ((!defined (XTVSER_CONFIG_PROJECT_FOXTEL)) && (!defined (XTVSER_CONFIG_PROJECT_SKYIT)))
	/* KTAL: remove this for SKIT phase 1 - never go into power-save mode */
	/* after init of all components enable the device manager power control of devices */
#ifdef XTVSER_CONFIG_MW_NDS_CORE
#ifdef XTVSER_CONFIG_POWER_SAVE_MODE_ON
       stat = DEVICEMAN_SetPowerControl(E_DEVICEMAN_DEVICE_ALL, XTRUE);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
#endif
#else /* XTVSER_CONFIG_POWER_SAVE_MODE_ON */

	stat = DEVICEMAN_SetPowerControl(E_DEVICEMAN_DEVICE_ALL, XTRUE);
	if (stat != XSTATUS_OK)
	{
		XDEBUG_ERROR_1(0u,"DEVICEMAN_SetPowerControl return - %d\n", stat);
	}
#endif
#endif /* XTVSER_CONFIG_PROJECT_FOXTEL */

    XDEBUG_APIEXIT_1(0u,"========= PVR MODE ACTIONS FINISHED: stat = 0x%x\n", stat);

	return;
}


PRVFUNC XSTATUS XinitXTVPreparePvrMode (XBOOL *pIsDbTimeout)
{
	XDEBUG_DEFINE_FUNC(XinitXTVPreparePvrMode)

	XSTATUS stat = XSTATUS_OK;
#ifdef PDLSM_BUILD
	int pdlsm_status = 0;
#endif /* XTVSER_FEATURE_PDL */
#ifndef XTVSER_FEATURE_SAFE_REMOVAL
	static XBOOL is_initialized = XFALSE; /* Whether PVR init was done */
#endif
 #if XDEBUG_CONFIG_COMPILE_LEVEL != XDEBUG_LEVEL_NONE
	RUNTIME_SetFixedStatus(ABORT_DISABLED_E,E_RUNTIME_CONFIG_OFF);
#endif
	XDEBUG_APIENTER_0(0u,"Start PVR Initialization");

	*pIsDbTimeout = XFALSE;
#ifndef XTVSER_FEATURE_SAFE_REMOVAL
	if (is_initialized == XFALSE) {
		is_initialized = XTRUE;
	} else {
		XERR_RAISE (stat, XINIT_ERR_ALREADY_INITIALIZED);
	}
#endif
	XUTIL_SetInCriticalState(XTRUE);

#ifdef XTVSER_FEATURE_SAM
	stat = SAM_EnterMode(E_XMODE_PVR, E_XMODE_ACTION_PREPARE);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"SAM_EnterMode(E_XMODE_PVR, E_XMODE_ACTION_PREPARE) failed");
	}
	XUTIL_SetInitStep(XTV_STEP_SAM_PREPARED_PVR);
#endif

	stat = XDB_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XDB_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE) failed");
		if (stat == XDB_ERR_INIT_TIMEOUT) {
			*pIsDbTimeout = XTRUE;
		}
	}
	else
	{

		XDEVMAN_LOGICAL_DEVICE_HANDLE	dbStorageLDHandle = XDEVMAN_ILLEGAL_HANDLE;

#if defined (XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) && defined (XTVSER_STORE_DB_IN_DATA_PARTITION)
		dbStorageLDHandle = XinitLastDBPrimaryDevice;
#else
		dbStorageLDHandle = XinitLastPvrDevice;
#endif /*XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT && XTVSER_STORE_DB_IN_DATA_PARTITION */

		stat = XDB_UseDevice(dbStorageLDHandle, XDB_DEVICE_PRIMARY);
		XDEBUG_ASSERT(stat == XSTATUS_OK);

		stat = XDB_UseDevice(dbStorageLDHandle, XDB_DEVICE_BACKUP);
		XDEBUG_ASSERT(stat == XSTATUS_OK);

#ifndef XTVSER_FEATURE_REMOVE_PREV_ENG_VER_SUPPORT /* Roll back device is not required */
		stat = XDB_UseDevice(dbStorageLDHandle, XDB_DEVICE_ROLLBACK);
		XDEBUG_ASSERT(stat == XSTATUS_OK);
#endif
		stat = XDB_UseDevice(dbStorageLDHandle, XDB_DEVICE_TEMP);
		XDEBUG_ASSERT(stat == XSTATUS_OK);

		if(stat != X_OK)
		{
			XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XDB_UseDevice failed");
		}
	}
	XUTIL_SetInitStep(XTV_STEP_XDB_PREPARED_PVR);

	stat = XCLIENT_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, XINIT_TAG_XCLIENT);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XCLIENT_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE) failed");
		if (stat == XDB_ERR_INIT_TIMEOUT) {
			*pIsDbTimeout = XTRUE;
		}
	}
	XUTIL_SetInitStep(XTV_STEP_XCLIENT_PREPARED_PVR);

	stat = XSETUP_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XSETUP_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE) failed");
		if (stat == XDB_ERR_INIT_TIMEOUT) {
			*pIsDbTimeout = XTRUE;
		}
	}
	XUTIL_SetInitStep(XTV_STEP_XSETUP_PREPARED_PVR);

	stat = XUTIL_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, XINIT_TAG_XUTIL);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XUTIL_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE) failed");
	}
	XUTIL_SetInitStep(XTV_STEP_XUTIL_PREPARED_PVR);

	stat = XUTIL_HIGH_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_XUTIL_HIGH_PVR_PREPARED);

#ifdef XTVSER_CONFIG_PSC_ON
	stat = RCM_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, XINIT_TAG_XRCM);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"RCM_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE) failed");
	}
	XUTIL_SetInitStep(XTV_STEP_RCM_PREPARED_PVR);

    if (stat == X_OK) {
       // XUTIL_DISK_PrintDiskContent(); // to xutils
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_DISK_CONTENT_PRINTED);
	}

	if (stat == X_OK) {
        stat = PVR_EnterMode (SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, XINIT_TAG_XPVR);
	}
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_XPVR_PREPARED_PVR);
	}

#ifdef ENABLE_MIGRATION_OF_FUSION_TO_IVP
    Fusion_Migration_Init();
#endif

    if (stat == X_OK) {
        stat = CATALOG_EnterMode (SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_CATALOG_PREPARED_PVR);
	}
	if (stat == X_OK) {
		stat = XQUOTA_EnterMode (SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_XQUOTA_PREPARED_PVR);
	}
    if (stat == X_OK) {
        stat = SCHEDULER_EnterMode (SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_SCHEDULER_PREPARED_PVR);
	}

    if (stat == X_OK) {
        stat = EXPIRY_EnterMode (SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_EXPIRY_PREPARED_PVR);
	}


	if (stat == X_OK) {
        stat = PSCCA_EnterMode (SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_PSCCA_PREPARED_PVR);
	}

	if (stat == X_OK) {
        stat = RENTAL_EXPIRY_EnterMode (SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
    }
	/*init sems*/
    if (stat == X_OK) {
        stat = XSEMS_EnterMode (SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_XSEMS_PREPARED_PVR);
	}
	if (stat == X_OK) {
		stat = CACONVERT_EnterMode (SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_CACONVERT_PREPARED_PVR);
	}

	if (stat == X_OK) {
		stat = XCA_PURCHASE_EnterMode (SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	}
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_XCA_PURCHASE_PREPARED_PVR);
	}

#ifdef XTVSER_CONFIG_MW_OPENTV
	stat = BRIDGE_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"BRIDGE_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE) failed");
	}
	XUTIL_SetInitStep(XTV_STEP_BRIDGE_PREPARED_PVR);
#endif

#ifdef XTVSER_FEATURE_PDL
	stat = IMPEXP_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_IMPEXP_PREPARED_PVR);
/*
    stat = MS_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_MS_PREPARED_PVR);
*/
#ifdef PDLSM_BUILD
	pdlsm_status = PDLSM_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(pdlsm_status == 0);
	XUTIL_SetInitStep(XTV_STEP_PDLSM_PREPARED_PVR);
#endif/* PDLSM_BUILD */

#ifdef MSP_BUILD
	stat = MSP_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == 0);
	XUTIL_SetInitStep(XTV_STEP_MSP_PREPARED_PVR);
/* When compiling for bot MSP and PDLSM CTM_Run shouldn't be called
since it is already been called by PDLSM_Run.
Therefore it should be called only when teh compilation is for MSP only */
	#ifndef PDLSM_BUILD
		stat = CTM_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
		XDEBUG_ASSERT(stat == XSTATUS_OK);
		XUTIL_SetInitStep(XTV_STEP_CTM_PREPARED_PVR);
	#endif
 #endif /* MSP_BUILD */

#endif /* XTVSER_FEATURE_PDL */

#endif /* XTVSER_CONFIG_PSC_ON */

/*#if ((defined (XTVSER_CONFIG_PROJECT_FOXTEL)) || (defined (XTVSER_CONFIG_PROJECT_SKYIT)) || (defined (XTVSER_FEATURE_PDL)))
    EMH_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
#endif*/ /* ((defined (XTVSER_CONFIG_PROJECT_FOXTEL)... */

#ifdef XTVSER_CONFIG_XPUSH_ON
    stat=XPUSHSEQ_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_XPUSH_PREPARED_PVR);
#endif /* XTVSER_CONFIG_XPUSH_ON */

#ifdef XTVSER_CONFIG_SERIES_ON
	stat = SEQ_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_SEQ_PREPARED_PVR);
#endif /* XTVSER_CONFIG_SERIES_ON */

#ifdef XTVSER_CONFIG_REMBOOK_ON
	stat = REMBOOK_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_REMBOOK_PREPARED_PVR);
#endif /* XTVSER_CONFIG_REMBOOK_ON */

#ifdef XTVSER_CONFIG_BGTASK_ON
	stat=BGTASK_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_BGTASK_PREPARED_PVR);
#endif /*XTVSER_CONFIG_BGTASK_ON*/
#ifdef XTVSER_FEATURE_XTAG
		if (stat == X_OK) {
		   stat = XTAG_EnterMode (SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
		}
		if(stat != X_OK)
		{
			XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XTAG_EnterMode(E_PREPARE_PVR) failed");
		}
	   else
	   {
		   XUTIL_SetInitStep(XTV_STEP_XTAG_PREPARED_PVR);
	   }
#endif
#ifdef XTVSER_CONFIG_PDM_ON
	sqlite3_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	stat=PDM_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_PDM_PREPARED_PVR);
#endif /*XTVSER_CONFIG_PDM_ON*/

#ifdef XTVSER_CONFIG_HARMONIZER_ON
	#ifdef XTVSER_CONFIG_MW_NDS_CORE
	    HARMONIZER_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
		XDEBUG_ASSERT(stat == XSTATUS_OK);
		XUTIL_SetInitStep(XTV_STEP_HARMONIZER_PREPARED_PVR);
	#endif
#endif

/* Initialization for RPC based tools - DO NOT DELETE!!! */
#ifdef XTVSER_CONFIG_RPC_ON
	/* RPC Initialization */
   XRemoteMsg_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
   XRPC_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
   XRPC_MODULES_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
#endif

   /* Initialization for DBtest Tool - DO NOT DELETE!!! */
#ifdef XTVSER_CONFIG_DBT_ON
	stat = XRemoteMsg_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
	stat = DBT_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 0);
#endif


	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XinitXTVPreparePvrMode failed");
		if (stat == XDB_ERR_INIT_TIMEOUT) {
			*pIsDbTimeout = XTRUE;
		}
	}

	XDEBUG_EXIT_POINT;
	/* ignore already initialized status */
	if (stat == XINIT_ERR_ALREADY_INITIALIZED) {
		stat = XSTATUS_OK;
	}
	XDEBUG_APIEXIT_0(0u, "Finished PVR Preparartion");

	return stat;
}

PRVFUNC XSTATUS XinitXTVEnterPvrMode (XBOOL *pIsDbTimeout)
{
	XDEBUG_DEFINE_FUNC(XinitXTVEnterPvrMode)

	XSTATUS stat = XSTATUS_OK;
	XCATHANDLE psc_cat_handle;
    XSTATUS cat_lock_stat = X_ERROR;
#ifdef ENABLE_MIGRATION_OF_FUSION_TO_IVP
    XBOOL is_planner_migration_done = XFALSE;
#endif

	XDEBUG_APIENTER_0(0u, "[-]");

	*pIsDbTimeout = XFALSE;

#ifdef XTVSER_CONFIG_PSC_ON
	XUTIL_SetInCriticalState(XTRUE);

    stat = PSC_GetFatalError ();
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_ENTER_PVR_MODE_STARTED);
	}

#ifdef XTVSER_FEATURE_SAM
	stat = SAM_EnterMode(E_XMODE_PVR, E_XMODE_ACTION_RUN);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"SAM_EnterMode(E_XMODE_PVR, E_XMODE_ACTION_RUN) failed");
	}
	XUTIL_SetInitStep(XTV_STEP_SAM_PVR_INITIALIZED);
#endif


	stat = XDB_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XDB_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN) failed");
		if (stat == XDB_ERR_INIT_TIMEOUT) {
			*pIsDbTimeout = XTRUE;
		}
	}
	XUTIL_SetInitStep(XTV_STEP_XDB_PVR_INITIALIZED);

	stat = XCLIENT_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, XINIT_TAG_XCLIENT);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XCLIENT_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN) failed");
		if (stat == XDB_ERR_INIT_TIMEOUT) {
			*pIsDbTimeout = XTRUE;
		}
	}
	XUTIL_SetInitStep(XTV_STEP_XCLIENT_PVR_INITIALIZED);

	stat = XUTIL_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, XINIT_TAG_XUTIL);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XUTIL_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN) failed");
	}
	XUTIL_SetInitStep(XTV_STEP_XUTIL_PVR_INITIALIZED);

	stat = XUTIL_HIGH_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_XUTIL_HIGH_PVR_INITIALIZED);

    if (stat == X_OK) {
        stat = CATALOG_EnterMode (SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_CATALOG_PVR_INITIALIZED);

	}

#ifdef ENABLE_MIGRATION_OF_FUSION_TO_IVP
        XUTIL_CheckIfPlannerMigrationIsDone(&is_planner_migration_done);
        if(is_planner_migration_done == XFALSE)
        {
            XUTIL_HandleFusionPlannerDBMigration();
        }
#endif

#ifdef FUSION_PVR_PLAYBACK_SUPPORT
        Fusion_Playback_PVRReady();
#endif

#ifdef XTVSER_FEATURE_EMD_SUPPORT
    /* Data provider moves to pvr mode here */
	XDEBUG_LOW_REPORT_0(0u, "Before calling DBP_SetCurrentSystemMode 2");
    DBP_SetCurrentSystemMode(PVRDB_DB_TYPE_PLANNER,DVR_SYSTEM_MODE_PVR);
	XDEBUG_LOW_REPORT_0(0u,"After calling DBP_SetCurrentSystemMode");
#endif

/*Harsha_H1: Start of changes made as part of AMS support in LIVE only mode - CQ960795*/
#ifdef XTVSER_CONFIG_AMS_SUPPORT
	if(stat == X_OK)
	{
		AMS_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	}
#endif
/*Harsha_H1: End of changes made as part of AMS support in LIVE only mode - CQ960795*/

	stat = XSETUP_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XSETUP_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN) failed");
		if (stat == XDB_ERR_INIT_TIMEOUT) {
			*pIsDbTimeout = XTRUE;
		}
	}
	XUTIL_SetInitStep(XTV_STEP_XSETUP_PVR_INITIALIZED);

	stat = XINIT_VersionUpgrade();

	if (stat == X_OK) {
		stat = CACONVERT_EnterMode (SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_CACONVERT_PVR_INITIALIZED);
	}

    if (stat == X_OK) {
	        stat = PVR_EnterMode (SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, XINIT_TAG_XPVR);
		}
		if(stat == X_OK)
		{
			XUTIL_SetInitStep(XTV_STEP_XPVR_PVR_INITIALIZED);
	}

    if (stat == X_OK) {
        stat = CATALOG_DeleteCleanup();
		if (stat != X_OK) {
			XDEBUG_ERROR_1(0u,"CATALOG DELETE CLEANUP FAILED:0x%x\n", stat);
			stat = X_OK;
		}
    }
    if (stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_CATALOG_CLEANED_UP);
	}

	/* call here - outside lock */
	if (stat == X_OK) {
	stat = PVR_GetCatalogHandle(&psc_cat_handle);
	}
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
	/* Find all that were stopped because of power failure and set them as recovery candidates. */
	if(stat == X_OK)
	{
		stat = PVR_InitRecovery(psc_cat_handle);
	}
#endif
	if (stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_PFR_CLEANED_UP);
	}
    if (stat == X_OK)
        cat_lock_stat = XCATALOG_Lock (psc_cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
    if (stat==X_OK)
        stat=XUTIL_DISK_CleanUpProcess();
#endif
    if (stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_DISK_CLEANED_UP);
	}

    if (stat == X_OK) {
        stat = SCHEDULER_EnterMode (SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_SCHEDULER_PVR_INITIALIZED);
	}

    if (stat == X_OK) {
        stat = XSEMS_EnterMode (SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_XSEMS_PVR_INITIALIZED);
	}

    if (stat == X_OK)
        stat = EXPIRY_EnterMode (SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
    if (stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_EXPIRY_PVR_INITIALIZED);
	}



	/* Cleanup past/current recordings */
	if(stat == X_OK)
		PVR_StartRecovery(psc_cat_handle);
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_PVR_INIT_CLEANUP);
	}

	if (stat == X_OK) {
		stat = XQUOTA_EnterMode (SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_XQUOTA_PVR_INITIALIZED);
	}

	stat = RCM_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, XINIT_TAG_XRCM);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"RCM_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN) failed");
	}
	XUTIL_SetInitStep(XTV_STEP_RCM_PVR_INITIALIZED);


	if (stat == X_OK) {
        stat = PSCCA_EnterMode (SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
    }

    if (stat == X_OK)
        stat = RENTAL_EXPIRY_EnterMode (SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);

	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_PSCCA_PVR_INITIALIZED);
	}

	if (stat == X_OK) {
		stat = XCA_PURCHASE_EnterMode (SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	}
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_XCA_PURCHASE_PVR_INITIALIZED);
	}

#ifdef XTVSER_CONFIG_MW_OPENTV
	stat = BRIDGE_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"BRIDGE_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN) failed");
	}
	XUTIL_SetInitStep(XTV_STEP_BRIDGE_PVR_INITIALIZED);
#endif

#ifdef XTVSER_FEATURE_PDL
	stat = IMPEXP_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_IMPEXP_PVR_INITIALIZED);
/*
    stat = MS_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_MS_PVR_INITIALIZED);
*/
#ifdef PDLSM_BUILD
	pdlsm_status = PDLSM_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(pdlsm_status == 0);
	XUTIL_SetInitStep(XTV_STEP_PDLSM_PVR_INITIALIZED);
#endif/* PDLSM_BUILD */

#ifdef MSP_BUILD
	stat = MSP_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == 0);
	XUTIL_SetInitStep(XTV_STEP_MSP_PVR_INITIALIZED);
/* When compiling for bot MSP and PDLSM CTM_Run shouldn't be called
since it is already been called by PDLSM_Run.
Therefore it should be called only when teh compilation is for MSP only */
	#ifndef PDLSM_BUILD
		stat = CTM_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
		XDEBUG_ASSERT(stat == XSTATUS_OK);
		XUTIL_SetInitStep(XTV_STEP_CTM_PVR_INITIALIZED);
	#endif
 #endif /* MSP_BUILD */

#endif /* XTVSER_FEATURE_PDL */

/*#if ((defined (XTVSER_CONFIG_PROJECT_FOXTEL)) || (defined (XTVSER_CONFIG_PROJECT_SKYIT)) || (defined (XTVSER_FEATURE_PDL)))
    EMH_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
#endif*/ /* ((defined (XTVSER_CONFIG_PROJECT_FOXTEL)... */

#ifdef XTVSER_CONFIG_XPUSH_ON
    stat=XPUSHSEQ_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_XPUSH_PVR_INITIALIZED);
#endif /* XTVSER_CONFIG_XPUSH_ON */

#ifdef XTVSER_CONFIG_SERIES_ON
	stat = SEQ_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_SEQ_PVR_INITIALIZED);
#endif /* XTVSER_CONFIG_SERIES_ON */

#ifdef XTVSER_CONFIG_REMBOOK_ON
	stat = REMBOOK_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_REMBOOK_PVR_INITIALIZED);
#endif /* XTVSER_CONFIG_REMBOOK_ON */

#ifdef XTVSER_CONFIG_BGTASK_ON
	stat=BGTASK_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_BGTASK_PVR_INITIALIZED);
#endif /*XTVSER_CONFIG_BGTASK_ON*/

#ifdef XTVSER_FEATURE_EMD_SUPPORT
    /* Data provider moves to pvr mode here */
	XDEBUG_LOW_REPORT_0(0u, "Before calling DBP_SetCurrentSystemMode 2");

    DBP_SetCurrentSystemMode(PVRDB_DB_TYPE_SIGNUP,DVR_SYSTEM_MODE_PVR);
	XDEBUG_LOW_REPORT_0(0u, "After calling DBP_SetCurrentSystemMode");

    stat = XSIGNUP_DeleteCleanup();

#endif
#ifdef XTVSER_FEATURE_XTAG
    if (stat == X_OK) {
        stat = XTAG_EnterMode (SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
    }
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XTAG_EnterMode(E_RUN_PVR) failed");
	}
	else
	{
		XUTIL_SetInitStep(XTV_STEP_XTAG_PVR_INITIALIZED);

	}
#endif

#ifdef XTVSER_CONFIG_PDM_ON
	sqlite3_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	stat=PDM_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_PDM_PVR_INITIALIZED);
#endif /*XTVSER_CONFIG_PDM_ON*/

#ifdef XTVSER_CONFIG_HARMONIZER_ON
	#ifdef XTVSER_CONFIG_MW_NDS_CORE
	    HARMONIZER_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
		XDEBUG_ASSERT(stat == XSTATUS_OK);
		XUTIL_SetInitStep(XTV_STEP_HARMONIZER_PVR_INITIALIZED);
	#endif
#endif

/* Initialization for RPC based tools - DO NOT DELETE!!! */
#ifdef XTVSER_CONFIG_RPC_ON
	/* RPC Initialization */
   XRemoteMsg_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
   XRPC_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
   XRPC_MODULES_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
#endif

   /* Initialization for DBtest Tool - DO NOT DELETE!!! */
#ifdef XTVSER_CONFIG_DBT_ON
	stat = XRemoteMsg_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
	stat = DBT_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 0);
#endif

	/*Customize all modules in XTV version changed */
	stat = XSETUP_SetXTVVersionID( XTV_VERSION_NUMBER );
	if (stat != XSTATUS_OK)
	{
		XDEBUG_ERROR_1(0u,"XSETUP_SetXTVVersionID return - %d\n", stat);
	}

    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (psc_cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

	XUTIL_SetInCriticalState(XFALSE);

	if (stat != X_OK) {
        PSC_SetFatalErrorInfo (stat, (XSTRING)"XinitXTVEnterPvrMode");
		if (stat == XDB_ERR_INIT_TIMEOUT) {
			*pIsDbTimeout = XTRUE;
		}
    }
#endif /* XTVSER_CONFIG_PSC_ON */

#ifdef XTVSER_FEATURE_PCDB
    PCDB_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, NULL, 0);
#endif

#ifdef XTVSER_FEATURE_REMOTEDIAG_PANORAMA
	XDIAG_Init();
#endif

	XUTIL_SetInitStep(XTV_STEP_XTV_PVR_INITIALIZED);

    XDEBUG_APIEXIT_1(0u,"============XinitXTVEnterPvrMode FINISHED:STAT:0x%x===\n", stat);

    XDEBUG_HIGH_REPORT_1(0u,"=======TICKS PER SEC:%d========\n", X_NDS_OS_Time_Tick_Per_Sec ());

    XINIT_XTV_Run_flag = XTRUE;

    return stat;
}

PRVFUNC void XinitPvrInitializedEntryAction(_in_out_ void *pReserved)
/*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XinitPvrInitializedEntryAction)

	XSTATUS stat = XSTATUS_OK;
//	UNUSED_ARG(stat)

	XDEBUG_APIENTER_0(0u, "[-]");

	stat = XinitNotifyStateChanged (E_XINIT_STATE_PVR_INITIALIZED);
	stat = XinitNotifyPvrStatus (E_XINIT_PVR_STATUS_ACTIVE, XinitLastPvrDevice);

#ifdef XTVSER_FEATURE_NO_INTERNAL_DISK
#ifdef XTVSER_FEATURE_PCDB

	/*For a DVRLite Platform, notify PCDB to start Populating the PVR DB only after
		PCAT-XCAT sync is complete to avoid too many update notifications to PCDB clients*/
	XDEBUG_LOW_REPORT_0(0u, "Calling PCDB callback function to notify PCAT_XCAT Sync Completion status");
	PCDB_PCAT_XCAT_SyncComplete_Notify(XTRUE);

#endif  /*XTVSER_FEATURE_PCDB*/
#endif  /*XTVSER_FEATURE_NO_INTERNAL_DISK*/

	if (XinitTimeAvailable == XTRUE) {
		FSM_Input (XinitFsm, E_XINIT_INPUT_48_TIME_ARRIVED);
	}

	XDEBUG_APIEXIT_1(0u,": finished. stat = 0x%x",stat );
	return;
}

PRVFUNC void XinitTimeArrivedPvrEntryAction(_in_out_ void *pReserved)
{
	XDEBUG_DEFINE_FUNC(XinitTimeArrivedPvrEntryAction)

	XSTATUS stat = XSTATUS_OK;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock status*/
    XCATHANDLE psc_cat_handle;
    XBOOL is_tune = XFALSE; /*is tune info available*/

//	UNUSED_ARG(stat)

    /*don't re enter this function*/
#ifndef XTVSER_FEATURE_SAFE_REMOVAL
    if (XinitTimeAvailableForPvr) {
         return;
	}
#endif
	XDEBUG_APIENTER_0(0u, "Start Initialization");

	/* Call Live's TimeArrived actions - in case it was skipped */
	XinitTimeArrivedLiveActions();

#ifdef XTVSER_CONFIG_PSC_ON
	/*XINIT_XTV_TimeArrived ();*/

	XUTIL_SetInCriticalState(XTRUE);

	stat = PSC_GetFatalError ();
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_TIME_ARRIVED_PVR);
	}

	if (stat == X_OK) {

		stat = CATALOG_TimeArrived();
	}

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
		/* call XQUOTA_TimeArrived instead of XQUOTA_Run. The logic from XQUOTA_Run should be moved
		to XQUOTA_TimeArrived since it is depends on time availability */
        stat = XQUOTA_TimeArrived();

	if (stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_TA_XQUOTA);
	}

	if (stat == X_OK)
        stat = EXPIRY_TimeArrived();

    if (stat == X_OK)
        stat = RENTAL_EXPIRY_TimeArrived();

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
		stat = PVR_TimeArrived(); /*Starts PVR_Cleanup timer*/

	if (stat == X_OK)
		stat = PSC_RCM_TimeArrived();

	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_TA_PSC_RCM);
	}

	/*CQ649100- While 2SR in progress,perform reboot. STB tunes to the first favorite service and cancels one of the recording event.*/
#ifdef XTVSER_CONFIG_MW_NDS_CORE
		RCM_MW_Tuned();
#endif

    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (psc_cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;
    if (stat != X_OK) {
        PSC_SetFatalErrorInfo (stat, (XSTRING)"XinitTimeArrivedPvrEntryAction");
    }
    if (is_tune) {
        if (stat == X_OK)
		{
			XUTIL_SetInitStep(XTV_STEP_TA_DISK_POWER);
		}

    }

	XUTIL_SetInCriticalState(XFALSE);
#endif /* XTVSER_CONFIG_PSC_ON */

#ifdef XTVSER_FEATURE_DYNAMIC
	if (stat == X_OK)
	{
		stat = DAM_Run();
	}
#endif
#ifndef XTVSER_FEATURE_SAFE_REMOVAL
	XinitTimeAvailableForPvr = XTRUE;
#endif
	XDEBUG_APIEXIT_1(0u,"===========PVR TIME ARRIVED FINISHED:STAT:0x%x===\n", stat);

	XDEBUG_LOW_REPORT_0(0u,"finished Initialization");

	if (XinitSiInfoAvailable == XTRUE) {
		FSM_Input (XinitFsm, E_XINIT_INPUT_48_SI_INFO_ARRIVED);
	}

	return;
}

PRVFUNC void XinitSiInfoArrivedPvrEntryAction(_in_out_ void *pReserved)
{
	XDEBUG_DEFINE_FUNC(XinitSiInfoArrivedPvrEntryAction)

	XSTATUS stat = XSTATUS_OK;
#ifndef XTVSER_FEATURE_SAFE_REMOVAL
    XBOOL is_init = XFALSE;
#endif
    XBOOL is_time; /*is time arrived*/
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock status*/
    XCATHANDLE psc_cat_handle;

//	UNUSED_ARG(stat)
#ifndef XTVSER_FEATURE_SAFE_REMOVAL
    /*don't re enter this function*/
    if (XinitSiInfoAvailableForPvr) {
		return;
	}
#endif

	XDEBUG_APIENTER_0(0u, "Start Initialization");

#ifdef XTVSER_CONFIG_MW_NDS_CORE
	/*In MOR we should call the recording availabe before setting tuninginfo avaiable,
	  For OpenTV it will be called form XinitPvrModeEntryAction- means after SIInfo avaiable */
	stat = XINIT_RecordingAvailable();
	XDEBUG_ASSERT(stat == XSTATUS_OK);
#endif /* XTVSER_CONFIG_MW_NDS_CORE */

	/* Call Live's SiInfoArrived actions - in case it was skipped */
	XinitSiInfoArrivedLiveActions();

#ifdef XTVSER_CONFIG_PSC_ON
	/* XINIT_TuneInfoArrived(); */

	XUTIL_SetInCriticalState(XTRUE);

   /* In Live mode we should not set the TuningInfoAvailable, because it will send the messages
	to PSC task and causes the Q full. So removed from XinitSiInfoArrivedLiveActions and added here. */
#ifndef XTVSER_FEATURE_SAFE_REMOVAL
    if (stat == X_OK) {
        stat = XUTIL_IsTuningInfoAvailable (&is_init);
        if (is_init == XTRUE)
        	{
	            return;
        	}
    }
#endif
    /*set tune info avaialble flag*/
    if (stat == X_OK)
        stat = XUTIL_SetTuningInfoAvailable ();

	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_TUNE_INFO_AVAILABLE);
	}

    stat = PSC_GetFatalError ();
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_TUNE_INFO_ARRIVED_PVR);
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
        PSC_SetFatalErrorInfo (stat, (XSTRING)"XinitSiInfoArrivedPvrEntryAction");
    }
    if (is_time)
    {
		if(stat == X_OK)
		{
			XUTIL_SetInitStep(XTV_STEP_TIA_DISK_POWER);
		}
    }

	XUTIL_SetInCriticalState(XFALSE);
#endif /* XTVSER_CONFIG_PSC_ON */

#ifdef XTVSER_CONFIG_PDM_ON
	PDM_SVLReady();
#endif /*XTVSER_CONFIG_PDM_ON*/

#ifdef XTVSER_CONFIG_BGTASK_ON
	BGTASK_TuneInfoArrived(); /* Instead of BGTASK_Run */
#endif /* XTVSER_CONFIG_BGTASK_ON */

/*CQ649100- While 2SR in progress,perform reboot. STB tunes to the first favorite service and cancels one of the recording event.*/
#ifndef XTVSER_CONFIG_MW_NDS_CORE
#ifdef XTVSER_CONFIG_PSC_ON
	RCM_MW_Tuned();
#endif /* XTVSER_CONFIG_PSC_ON */
#endif /* XTVSER_CONFIG_MW_NDS_CORE */
#ifndef XTVSER_FEATURE_SAFE_REMOVAL
	XinitSiInfoAvailableForPvr = XTRUE;
#endif
	XDEBUG_APIEXIT_1(0u,"===============PVR TUNE INFO FINISHED:STAT:0x%x===\n", stat);
	XDEBUG_LOW_REPORT_0(0u,"finished Initialization");

	/* FIT -Begin */
	/*MSCQ:685897Changes in XINIT component for FIT in MOR */
	/* You have to specify the number of fake events to be added here. Each event will be of size FAKE_EVENT_DEFAULT_FILE_SIZE
	  * (this is defined in fake_event.c file of xcatalog). You have to change FAKE_EVENT_DEFAULT_FILE_SIZE as needed. Keep the user and network
	  * quota sizes in consideration when adding fake events
	  */
#ifdef XTVSER_FEATURE_FIT_SUPPORT
	XCATALOG_AddNumFakeEvents(XQUOTA_ID_USER, 100);
	XCATALOG_AddNumFakeEvents(XQUOTA_ID_NETWORK, 30);
#endif /*XTVSER_FEATURE_FIT_SUPPORT*/
	/* FIT -End*/

	if (XinitRecordPermitted == XTRUE) {
		FSM_Input (XinitFsm, E_XINIT_INPUT_48_RECORD_PERMITTED);
	}
	return;
}

PRVFUNC void XInitXDevmanCallback	(_in_	XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice,
									 _in_	XDEVMAN_STATE_TYPE eStateType,
									 _in_	XUSHORT oldState,
									 _in_	XUSHORT newState,
									 _in_	XULONG nData)
{
    XDEBUG_DEFINE_FUNC(XInitXDevmanCallback)

	XSTATUS stat = X_OK;
	XMESSAGE_INFO msg_info;
	XBOOL is_hdd_active = XFALSE;

	switch (eStateType) {
		case XDEVMAN_STATE_TYPE_ACTIVATION:
			switch (newState) {
				case XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE:
					XDEBUG_LOW_REPORT_0(0u,"got XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE notification from XDEVMAN");
					/* A new disk is active. switch context to Xinit's context before handling this */
					msg_info.l[0] = hDevice;
					stat = XInitChangeToBgContext(XTV_INIT_DISK_AVAILABLE, msg_info);
					break;
				case XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED:
					/* a device was disconnected. check if this is orderly or disorderly disconnection */
					if (XinitDeviceWasOrderlyStopped) {
						XDEBUG_LOW_REPORT_0(0u,"Orderly disconnection: got XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED notification. Notifying clients");
						XinitNotifyPvrStatus( E_XINIT_PVR_STATUS_ORDERLY_TERMINATED, hDevice);
					}
					else {
						XDEBUG_LOW_REPORT_0(0u,"Disorderly disconnection: got XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED notification. Notifying clients");
                        /* Get device info */
                        if (XinitLastPvrDevice == hDevice)
						{
							XinitNotifyPvrStatus( E_XINIT_PVR_STATUS_DISORDERLY_TERMINATED, hDevice);
                            XinitNewPvrDiskIsActive = XFALSE;
                            XinitLastPvrDevice = XDEVMAN_ILLEGAL_HANDLE;
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
							XinitLastDBPrimaryDevice = XDEVMAN_ILLEGAL_HANDLE;
#endif /*XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT*/
                        }
					}
                    break;
				default:
					break;
			}
			break;
		case XDEVMAN_STATE_TYPE_DISK_SUSPEND:
		{
			XinitXtvStopDeviceActivity(hDevice,E_XSTOP_REASON_ORDERLY_DISCONNECTION);

			stat = XDB_StopDeviceActivity(hDevice,E_XSTOP_REASON_ORDERLY_DISCONNECTION,XInitStopDeviceActivityCallback, 0);

#ifdef XTVSER_FEATURE_EMD_SUPPORT
            /* Call stop device activity for data provider */
            DBP_StopDeviceActivity(oldState);
#else
			DEVICEMAN_CommandStatusCallback(DevManClient, oldState, E_COMMAND_STATUS_SUCCESS);
#endif
		}
		break;
#ifdef XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND
		case XDEVMAN_STATE_TYPE_RELEASE_DISK:
			DEVICEMAN_CommandStatusCallback(DevManClient, oldState, E_COMMAND_STATUS_SUCCESS);
			break;
#endif
		case XDEVMAN_STATE_TYPE_POWER:
#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
			is_hdd_active = (newState == E_XDEVMAN_POWER_STATE_ON);

#else
			switch(newState)
			{
				case E_DEVICEMAN_POWER_STATE_ON:
					is_hdd_active = XTRUE;
					break;
				case E_DEVICEMAN_POWER_STATE_UNDEF:
				case E_DEVICEMAN_POWER_STATE_OFF:
				case E_DEVICEMAN_POWER_STATE_TURNING_ON:
				case E_DEVICEMAN_POWER_STATE_TURNING_OFF:
				case E_DEVICEMAN_POWER_STATE_ABOUT_TO_TURN_OFF:
					is_hdd_active = XFALSE;
					break;
				default:
					break;
			}
#endif
#ifdef XTVSER_FEATURE_EMD_SUPPORT
			DBP_SetStorageState(is_hdd_active);
#endif
			break;
		default:
			break;
	}
}


#ifdef XTVSER_FEATURE_EMD_SUPPORT
void XINIT_DeviceAccessStoppedCallback (XUSHORT old_state)
{

    DEVICEMAN_CommandStatusCallback(DevManClient, old_state, E_COMMAND_STATUS_SUCCESS);
    return;
}

#endif
PRVFUNC void XInitEnterModeCallback	(	_in_	XSYSTEM_MODE_BITMASK 	required_mode,
										_in_	XSTATUS					mode_status,
										_in_	XULONG 					compTag)
{
	/* This callback is called by an XTV component, which implements the EnterMode function asynchronously
		The required_mode indicates the mode parameter that was paased to the EnterMode function.
		The mode-status indicates the completetion status of the mode's initialization, inside the component.
		The compTag identify the XTV component that called this callback. */

	/* currently do nothing... */
	return;
}

PRVFUNC void XInitStopDeviceActivityCallback	(
			_in_	XDEVMAN_LOGICAL_DEVICE_HANDLE 			stopped_device,
			_in_	XSTATUS									stop_status,
			_in_	XULONG 									compTag)
{

	/* This callback is called by an XTV component, which implements the StopDeviceActivity function asynchronously
	   The stopped_device indicates the hDevice parameter that was paased to the StopDeviceActivity function.
	   The stop_status indicates the completetion status of the stop operation, inside the component.
	   The compTag identify the XTV component that called this callback. */
	 XDEBUG_DEFINE_FUNC(XInitStopDeviceActivityCallback)

	 XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO pysProcessInfo;

	 XDEBUG_APIENTER_0(0u, "[-]");

	 if(compTag == 0)
	 {
	   pysProcessInfo.type = E_XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE_DISCONNECT;
	   pysProcessInfo.data.disconnectionData.step = E_XDEVMAN_PROCESS_STEP_EXECUTE;
	   XDEVMAN_RunPhysicalDeviceProcess(stopped_device, &pysProcessInfo);
	 }

	 if(compTag == PVR_COMP_TAG)
	 {
	   bIsPvrDevActivityStopped = XTRUE;
	 }

     return;
}

PRVFUNC void XinitRevertToLiveEntryAction(_in_out_ void *pReserved)
{
	XDEBUG_DEFINE_FUNC(XinitRevertToLiveEntryAction)

	XSTATUS stat = XSTATUS_OK;

	stat = XinitNotifyStateChanged (E_XINIT_STATE_DISABLING_PVR);
	CurrentMode = SYSTEM_MODE_LIVE_ONLY;
#ifdef XTVSER_FEATURE_REMOTEDIAG_PANORAMA
	XDIAG_Term();
#endif
	/* First, revert external XTV clients to live-mode. Only when all clients done (might be asynchronous),
	Revert XTV to live mode (see XinitContinueRevertToLiveEntryAction).*/
	FSM_Input (XinitFsm, E_XINIT_INPUT_REVERT_CLIENTS);
}

PRVFUNC void XinitContinueRevertToLiveEntryAction(_in_out_ void *pReserved)
{
	XDEBUG_DEFINE_FUNC(XinitContinueRevertToLiveEntryAction)

	XSTATUS stat = XSTATUS_OK;
	XBOOL bStopDevice = XFALSE;

	/* Check if the context of this reversion is device-disconnection.
	if so - it is needed to complete also the device-disconnection here */
	if (XinitOrderlyRemovedDevice != XDEVMAN_ILLEGAL_HANDLE) {
		bStopDevice = XTRUE;
	}

	/* Revert XTV to live mode (not including XDB and XDEBUG)*/
	stat = XinitLiveModeActions(XTRUE);
	if (stat == X_OK) {
		/* finally, revert XDB and XDEBUG to live mode (and also instruct them to stop-device activity if needed) */
		stat = XinitCompleteReversion(XTRUE, bStopDevice, XinitOrderlyRemovedDevice);
	}

	if (stat == X_OK) {
		/*694371[AG] If we reached here we will not be accessing any more DISK and safely set the DISK ERROR
		and the Live should have been properly initialised. XTVFS will reset the fatal error*/
		XDEBUG_LOW_REPORT_0(0u, "Application understand XSTATUS_DISK_FAIL only for disk failure hence setting this error");
		XUTIL_SetFatalErrorExtendedInfo(XSTATUS_DISK_FAIL, XSTATUS_XTVFS_ERROR, (XUCHAR *) "XTVFS failed somewhere. Reverting Live" );
		FSM_Input (XinitFsm, E_XINIT_INPUT_LIVE_INIT_ENDED);
	}
	else{
		FSM_Input (XinitFsm, E_XINIT_INPUT_PERSISTENT_FATAL_ERROR);
	}

	/* In case of orderly disconnection of device - now is the time to notify client on completness */
	if (bStopDevice) {
		if (stat == X_OK) {
			stat = XinitCompleteOrderlyDisconnection(XinitOrderlyRemovedDevice);
		}
		if (stat != X_OK) {
			/* Orderly disconnection failed. Notify client. */
			XinitNotifyPvrStatus(E_XINIT_PVR_STATUS_REMOVE_DEVICE_FAILED, XinitOrderlyRemovedDevice);
			XDEBUG_LOW_REPORT_1(0u,"Notified E_XINIT_PVR_STATUS_REMOVE_DEVICE_FAILED, hPDevice = 0x%x", XinitOrderlyRemovedDevice);
			XinitOrderlyRemovedDevice = XDEVMAN_ILLEGAL_HANDLE;
		}
	}
}


PRVFUNC void XinitLiveTerminateAction(_in_out_ void *pReserved)
{
	XDEBUG_DEFINE_FUNC(XinitLiveTerminateAction)

	XSTATUS stat = XSTATUS_OK;

//	UNUSED_ARG(stat)

	stat = XUTIL_XTV_Term();

	stat = XinitNotifyStateChanged (E_XINIT_STATE_TERMINATED);
	stat = XSTATUS_OK; /* ignore return stat */
	return;
}

PRVFUNC void XinitLiveFailedEntryAction(_in_out_ void *pReserved)
{
	XDEBUG_DEFINE_FUNC(XinitLiveFailedEntryAction)

	XDEBUG_WARNING_0(0u, "Fatal error occured during live initialization");
	XinitNotifyStateChanged (E_XINIT_STATE_LIVE_FAILED);
	return;
}

PRVFUNC void XinitDigiboxModeEntryAction(_in_out_ void *pReserved)
{
	XDEBUG_DEFINE_FUNC(XinitDigiboxModeEntryAction)

	/* Try to init live-mode anyway */
	XDEBUG_WARNING_0(0u,"Fatal error occured during initialization. Trying to initialize live-mode");
	XinitLiveInitActions ();

	/* Backward-compatibility - set fatal-error to enable old-EPG to move to digibox mode */
#ifndef XTVSER_FEATURE_FAST_BOOT
	XUTIL_SetFatalErrorInfo(XSTATUS_ERROR, (XUCHAR *)"PVR initialization failed. moving to digibox mode");
#endif

	XinitNotifyStateChanged (E_XINIT_STATE_NON_PVR_MODE);
	return;
}

PRVFUNC XSTATUS XinitXtvStopDeviceActivity(_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, _in_ XSTOP_DEVICE_REASON reason)
{
	XDEBUG_DEFINE_FUNC(XinitXtvStopDeviceActivity)

    XSTATUS	stat = X_OK;

	XDEBUG_APIENTER_0(0u, "[-]");

	XUTIL_SetInCriticalState(XTRUE);

	XUTIL_SetInitStep(XTV_STEP_STOP_DEVICE_ACTIVITY_STARTED);

    /* Stop activity on the specified device, in all components */
#ifdef XTVSER_CONFIG_PSC_ON

	/* The order of the live-viewing component is important, due to dependencies */
#ifdef XTVSER_CONFIG_XPUSH_ON
    stat=XPUSHSEQ_StopDeviceActivity(hDevice, reason, XInitStopDeviceActivityCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_XPUSH_STOPPED_DEVICE);
#endif /* XTVSER_CONFIG_XPUSH_ON */

#ifdef XTVSER_CONFIG_SERIES_ON
	stat = SEQ_StopDeviceActivity(hDevice, reason, XInitStopDeviceActivityCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_SEQ_STOPPED_DEVICE);
#endif /* XTVSER_CONFIG_SERIES_ON */

#ifdef XTVSER_CONFIG_REMBOOK_ON
	stat = REMBOOK_StopDeviceActivity(hDevice, reason, XInitStopDeviceActivityCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_REMBOOK_STOPPED_DEVICE);
#endif /* XTVSER_CONFIG_REMBOOK_ON */

#ifdef XTVSER_CONFIG_BGTASK_ON
	stat=BGTASK_StopDeviceActivity(hDevice, reason, XInitStopDeviceActivityCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_BGTASK_STOPPED_DEVICE);
#endif /*XTVSER_CONFIG_BGTASK_ON*/

#ifdef XTVSER_CONFIG_PDM_ON
	sqlite3_StopDeviceActivity(hDevice, reason, XInitStopDeviceActivityCallback, 0);
	stat=PDM_StopDeviceActivity(hDevice, reason, XInitStopDeviceActivityCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_PDM_STOPPED_DEVICE);
#endif /*XTVSER_CONFIG_PDM_ON*/

#ifdef XTVSER_CONFIG_HARMONIZER_ON
	#ifdef XTVSER_CONFIG_MW_NDS_CORE
	    HARMONIZER_StopDeviceActivity(hDevice, reason, XInitStopDeviceActivityCallback, 0);
		XDEBUG_ASSERT(stat == XSTATUS_OK);
		XUTIL_SetInitStep(XTV_STEP_HARMONIZER_STOPPED_DEVICE);
	#endif
#endif

/* Initialization for RPC based tools - DO NOT DELETE!!! */
#ifdef XTVSER_CONFIG_RPC_ON
	/* RPC Initialization */
   XRemoteMsg_StopDeviceActivity(hDevice, reason, XInitStopDeviceActivityCallback, 0);
   XRPC_StopDeviceActivity(hDevice, reason, XInitStopDeviceActivityCallback, 0);
   XRPC_MODULES_StopDeviceActivity(hDevice, reason, XInitStopDeviceActivityCallback, 0);
#endif

   /* Initialization for DBtest Tool - DO NOT DELETE!!! */
#ifdef XTVSER_CONFIG_DBT_ON
	stat = XRemoteMsg_StopDeviceActivity(hDevice, reason, XInitStopDeviceActivityCallback, 0);
	stat = DBT_StopDeviceActivity(hDevice, reason, XInitStopDeviceActivityCallback, 0);
#endif

/*#if ((defined (XTVSER_CONFIG_PROJECT_FOXTEL)) || (defined (XTVSER_CONFIG_PROJECT_SKYIT)) || (defined (XTVSER_FEATURE_PDL)))
    EMH_StopDeviceActivity(hDevice, reason, XInitStopDeviceActivityCallback, 0);
#endif*/ /* ((defined (XTVSER_CONFIG_PROJECT_FOXTEL)... */

#ifdef XTVSER_FEATURE_PDL

#ifdef MSP_BUILD
	stat = MSP_StopDeviceActivity(hDevice, reason, XInitStopDeviceActivityCallback, 0);
	XDEBUG_ASSERT(stat == 0);
	XUTIL_SetInitStep(XTV_STEP_MSP_STOPPED_DEVICE);
/* When compiling for bot MSP and PDLSM CTM_Run shouldn't be called
since it is already been called by PDLSM_Run.
Therefore it should be called only when teh compilation is for MSP only */
	#ifndef PDLSM_BUILD
		stat = CTM_StopDeviceActivity(hDevice, reason, XInitStopDeviceActivityCallback, 0);
		XDEBUG_ASSERT(stat == XSTATUS_OK);
		XUTIL_SetInitStep(XTV_STEP_CTM_STOPPED_DEVICE);
	#endif
 #endif /* MSP_BUILD */

#ifdef PDLSM_BUILD
	pdlsm_status = PDLSM_StopDeviceActivity(hDevice, reason, XInitStopDeviceActivityCallback, 0);
	XDEBUG_ASSERT(pdlsm_status == 0);
	XUTIL_SetInitStep(XTV_STEP_PDLSM_STOPPED_DEVICE);
#endif/* PDLSM_BUILD */
/*
    stat = MS_StopDeviceActivity(hDevice, reason, XInitStopDeviceActivityCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_MS_STOPPED_DEVICE);
*/
	stat = IMPEXP_StopDeviceActivity(hDevice, reason, XInitStopDeviceActivityCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_IMPEXP_STOPPED_DEVICE);

#endif /* XTVSER_FEATURE_PDL */

#ifdef XTVSER_CONFIG_MW_OPENTV
	stat = BRIDGE_StopDeviceActivity(hDevice, reason, XInitStopDeviceActivityCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"BRIDGE_StopDeviceActivity failed");
	}
	XUTIL_SetInitStep(XTV_STEP_BRIDGE_STOPPED_DEVICE);
#endif

	if (stat == X_OK) {
		stat = XCA_PURCHASE_StopDeviceActivity(hDevice, reason, XInitStopDeviceActivityCallback, 0);
	}
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_XCA_PURCHASE_STOPPED_DEVICE);
	}

	stat = RCM_StopDeviceActivity(hDevice, reason, XInitStopDeviceActivityCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"RCM_StopDeviceActivity failed");
	}
	XUTIL_SetInitStep(XTV_STEP_RCM_STOPPED_DEVICE);

	bIsPvrDevActivityStopped = XFALSE;
    stat = PVR_StopDeviceActivity(hDevice, reason, XInitStopDeviceActivityCallback, PVR_COMP_TAG);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"PVR_StopDeviceActivity failed");
	}
	else
	{
		/* Wait for PVR initialization to complte*/
		while ( !bIsPvrDevActivityStopped )
		{
			X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec());
		}
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
	   stat = PVR_ReleasePlayResources();
#endif
          stat = PVR_ReleaseRecordResources();
#endif

	}
	XUTIL_SetInitStep(XTV_STEP_PVR_STOPPED_DEVICE);

	if (stat == X_OK) {
		stat = CACONVERT_StopDeviceActivity(hDevice, reason, XInitStopDeviceActivityCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_CACONVERT_STOPPED_DEVICE);
	}

	if (stat == X_OK) {
        stat = XSEMS_StopDeviceActivity(hDevice, reason, XInitStopDeviceActivityCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_XSEMS_STOPPED_DEVICE);
	}

	if (stat == X_OK) {
        stat = RENTAL_EXPIRY_StopDeviceActivity(hDevice, reason, XInitStopDeviceActivityCallback, 0);
    }

	if (stat == X_OK) {
        stat = PSCCA_StopDeviceActivity(hDevice, reason, XInitStopDeviceActivityCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_PSCCA_STOPPED_DEVICE);
	}

	if (stat == X_OK) {
        stat = EXPIRY_StopDeviceActivity(hDevice, reason, XInitStopDeviceActivityCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_EXPIRY_STOPPED_DEVICE);
	}

	if (stat == X_OK) {
        stat = SCHEDULER_StopDeviceActivity(hDevice, reason, XInitStopDeviceActivityCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_SCHEDULER_STOPPED_DEVICE);
	}

	if (stat == X_OK) {
		stat = XQUOTA_StopDeviceActivity(hDevice, reason, XInitStopDeviceActivityCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_XQUOTA_STOPPED_DEVICE);
	}

    if (stat == X_OK) {
        stat = CATALOG_StopDeviceActivity(hDevice, reason, XInitStopDeviceActivityCallback, 0);
    }
	if(stat == X_OK)
	{
		XUTIL_SetInitStep(XTV_STEP_CATALOG_STOPPED_DEVICE);
	}

	stat = XUTIL_HIGH_StopDeviceActivity(hDevice, reason, XInitStopDeviceActivityCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_XUTIL_HIGH_STOPPED_DEVICE);

	stat = XSETUP_StopDeviceActivity(hDevice, reason, XInitStopDeviceActivityCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	XUTIL_SetInitStep(XTV_STEP_XSETUP_STOPPED_DEVICE);

	stat = XUTIL_StopDeviceActivity(hDevice, reason, XInitStopDeviceActivityCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XUTIL_StopDeviceActivity failed");
	}
	XUTIL_SetInitStep(XTV_STEP_XUTIL_STOPPED_DEVICE);

	stat = XCLIENT_StopDeviceActivity(hDevice, reason, XInitStopDeviceActivityCallback, 0);
	XDEBUG_ASSERT(stat == XSTATUS_OK);
	if(stat != X_OK)
	{
		XUTIL_SetFatalErrorInfo(stat, (XUCHAR *)"XCLIENT_StopDeviceActivity failed");
	}
	XUTIL_SetInitStep(XTV_STEP_XCLIENT_STOPPED_DEVICE);
#ifdef XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND
 	XDEV_DISCOVERY_ResetDeviceEntries();
#endif

#endif /* XTVSER_CONFIG_PSC_ON */

	/*init error is a fatal error*/
    if (stat != X_OK) {
        PSC_SetFatalErrorInfo (stat, (XSTRING) "XinitXtvStopDeviceActivity");
    }

    XDEBUG_LOW_REPORT_1(0u, "========= STOP DEVICE ACTIVITY FINISHED: stat = 0x%x\n", stat);

	XDEBUG_APIEXIT_1(0u,"========= STOP DEVICE ACTIVITY FINISHED: stat = 0x%x\n", stat);

	XUTIL_SetInCriticalState(XFALSE);

	bIsPvrDevActivityStopped = XFALSE;

	return stat;
}

XSTATUS XINIT_RegisterCommandFuncs(XCHAR* clientName, XINIT_COMMAND_FUNCS command_funcs, XULONG user_data, XINIT_USER_HANDLE* phXinitUser)
{
	XDEBUG_DEFINE_FUNC(XINIT_RegisterCommandFuncs)

	XSTATUS lock_stat = XSTATUS_ERROR;
	XSTATUS status = X_OK;
	XINIT_COMMANDS_CLIENT* pClient = XNULL;
	int i = 0;

	XDEBUG_APIENTER_0(0u, "[-]");

	if((clientName == XNULL) || (phXinitUser == XNULL))
	{
		return XSTATUS_INVALID_PARAMS;
	}

	*phXinitUser = XINIT_ILLEGAL_HANDLE;
	/* lock xinit module */
	lock_stat = XinitDataLock();
	XERR_OK_GO (lock_stat);

	/* Check if a client with the same name is already exist */
	status = XinitFindCommandsClient(clientName, &pClient);
	if(status != X_OK)
	{
		/* Client is not yet exist. Find a free entry in the clients-array */
		for(i=0; i<XINIT_MAX_CLIENTS; i++)
		{
			if(XinitCommandsClients[i].hUser == XINIT_ILLEGAL_HANDLE)
			{
				pClient = &(XinitCommandsClients[i]);
				pClient->hUser = NextUserHandle++;
				strncpy(pClient->pClientName, (char *)clientName, XINIT_MAX_CLIENT_NAME_LENGTH);
				status = X_OK;
				break;
			}
		}
	}

	/* either if the client was pre-registered or if it is a new client - update the callback functions */
	if(status == X_OK)
	{
		pClient->commandFuncs.entering_mode_func = command_funcs.entering_mode_func;
		pClient->commandFuncs.stop_device_activity_func = command_funcs.stop_device_activity_func;
		pClient->nData = user_data;
		*phXinitUser = pClient->hUser;
	}
	else {
		/* No place for new client */
		status = XSTATUS_LIST_FULL;
		XDEBUG_ERROR_1(0u,"XINIT_RegisterCommandFuncs: Client %s registration failed. Reached MAX Clients: XINIT_MAX_CLIENTS\n",clientName);
	}
	XDEBUG_ASSERT(status == X_OK);

	XDEBUG_EXIT_POINT;

	/* unlock xinit module */
	if (lock_stat == XSTATUS_OK) {
		XinitDataUnlock();
	}

	XDEBUG_APIEXIT_1(0u,"finished with status = %d", status);
	return status;
}

XSTATUS XINIT_UnregisterCommandFuncs(XINIT_USER_HANDLE hXinitUser)
{
	XDEBUG_DEFINE_FUNC(XINIT_UnregisterCommandFuncs)

	XSTATUS status = XSTATUS_NO_MATCH;
	XSTATUS lock_stat = XSTATUS_ERROR;
	int i = 0;

	XDEBUG_APIENTER_0(0u, "[-]");

	if(hXinitUser == XDEVMAN_ILLEGAL_HANDLE)
	{
		return XSTATUS_INVALID_PARAMS;
	}

	/* lock xinit module */
	lock_stat = XinitDataLock();
	XERR_OK_GO (lock_stat);

	for(i=0; i<XINIT_MAX_CLIENTS; i++)
	{
		if(XinitCommandsClients[i].hUser == hXinitUser)
		{
			XinitCommandsClients[i].hUser = XINIT_ILLEGAL_HANDLE;
			XinitCommandsClients[i].nData = 0;
			strncpy(XinitCommandsClients[i].pClientName,"",XINIT_MAX_CLIENT_NAME_LENGTH);
			status = X_OK;
			break;
		}
	}

	XDEBUG_EXIT_POINT;

	/* unlock xinit module */
	if (lock_stat == XSTATUS_OK) {
		XinitDataUnlock();
	}

	XDEBUG_APIEXIT_1(0u,"finished with status = %d", status);
	return status;
}

XSTATUS XINIT_GetCurrentMode(XINIT_MODE_BITMASK *pMode)
{
	XDEBUG_DEFINE_FUNC(XINIT_GetCurrentMode)

	*pMode = CurrentMode;

	XDEBUG_LOW_REPORT_1(0u,": finished. current_mode = 0x%x", *pMode);
	return XSTATUS_OK;
}

XSTATUS XINIT_EnableMode (_in_ XINIT_MODE_BITMASK mode, _in_ XBOOL enable)

{
	XDEBUG_DEFINE_FUNC(XINIT_EnableMode)

	XSTATUS stat = XSTATUS_OK;
	XMESSAGE_INFO msg_info;

	XDEBUG_LOW_REPORT_1(0u,"Enable mode called for = 0x%x", mode);

	switch(mode)
	{
		case XINIT_MODE_FULL_PVR:
		{
			if( enable == XFALSE )
			{
				XDEBUG_LOW_REPORT_0(0u,"Disabling Enter to PVR mode permission");
				XinitPvrEnabledByClient = XFALSE;
			}
			else
			{
			stat = XInitChangeToBgContext(XTV_INIT_PVR_ENABLED, msg_info);
			}
		}
			break;
#ifdef XTVSER_FEATURE_HDD_EXTENDER
		case XINIT_MODE_eHDD:
			stat = XInitChangeToBgContext(XTV_INIT_EXTERNAL_HDD_ENABLED, msg_info);
			break;
#endif /*XTVSER_FEATURE_HDD_EXTENDER*/
		default:
			XDEBUG_LOW_REPORT_0(0u,"Invalid mode requested");
			break;
	}

	return stat;
}

XSTATUS XINIT_EnablePvrMode(void)
{
	XDEBUG_DEFINE_FUNC(XINIT_EnablePvrMode)

	XSTATUS stat = XSTATUS_OK;
	XMESSAGE_INFO msg_info;

	stat = XInitChangeToBgContext(XTV_INIT_PVR_ENABLED, msg_info);
	return stat;
}



XSTATUS XINIT_ClientEnteredMode	(XINIT_USER_HANDLE hXinitUser, XINIT_MODE_BITMASK required_mode, XSTATUS mode_status)
{
	XDEBUG_DEFINE_FUNC(XINIT_ClientEnteredMode)

	XSTATUS stat = XSTATUS_NO_MATCH;
	int i = 0;
	XMESSAGE_INFO msg_info;

	XDEBUG_APIENTER_0(0u, "[-]");

	/* Check if this is a valid call */
	for(i=0; i<XINIT_MAX_CLIENTS; i++)
	{
		if(XinitCommandsClients[i].hUser == hXinitUser)
		{
			if (XinitCommandsClients[i].nWaitingCalls > 0) {
				/* Check for obsolete client's response. This can happen when starting orderly shutdown of PVR,
				while client still entering PVR mode. in this case we should ignore the client's entered-mode response. */
				if ((required_mode == SYSTEM_MODE_FULL_PVR) && (CurrentMode == SYSTEM_MODE_LIVE_ONLY)) {
					/* Ignore this client */
					XinitCommandsClients[i].nWaitingCalls--;
				}
                        }
		         stat = XSTATUS_OK;
		         break;
	        }
	}


	if (stat == XSTATUS_OK) {
		/* Change to Xinit-context */
		msg_info.l[0] = hXinitUser;
		stat = XInitChangeToBgContext(XTV_INIT_CLIENT_ENTERED_MODE, msg_info);
		stat = XSTATUS_OK;
	}

	XDEBUG_APIEXIT_3(0u,": finished. stat = 0x%x, required_mode = 0x%x, mode_status = 0x%x",stat, required_mode, mode_status );
	return stat;
}

XSTATUS XINIT_ClientStoppedDevice(XINIT_USER_HANDLE	hXinitUser, XDEVMAN_PHYSICAL_DEVICE_HANDLE stopped_device, XSTATUS stop_status)
{
	XDEBUG_DEFINE_FUNC(XINIT_ClientStoppedDevice)

	XSTATUS stat = XSTATUS_NO_MATCH;
	int i = 0;
	XMESSAGE_INFO msg_info;

	XDEBUG_APIENTER_0(0u, "[-]");

	/* Check if this is a valid call */
	for(i=0; i<XINIT_MAX_CLIENTS; i++)
	{
		if(XinitCommandsClients[i].hUser == hXinitUser)
		{
			stat = XSTATUS_OK;
			break;
		}
	}

	if (stat == XSTATUS_OK) {
		/* Change to Xinit-context */
		msg_info.l[0] = hXinitUser;
		msg_info.l[1] = stopped_device;
		stat = XInitChangeToBgContext(XTV_INIT_CLIENT_STOPPED_DEVICE, msg_info);
		stat = XSTATUS_OK;
	}

	XDEBUG_APIEXIT_3(0u,": finished. stat = 0x%x, stopped_device = 0x%x, stop_status = 0x%x",stat, stopped_device, stop_status );
	return stat;
}

PRVFUNC XSTATUS XinitFindCommandsClient(XCHAR* pcClientName, XINIT_COMMANDS_CLIENT** ppClient)
{
    XDEBUG_DEFINE_FUNC(XinitFindCommandsClient)

	int i = 0;

	*ppClient = XNULL;

	for(i=0; i<XINIT_MAX_CLIENTS; i++)
	{
		if(strncmp((char *)pcClientName,XinitCommandsClients[i].pClientName,
			XINIT_MAX_CLIENT_NAME_LENGTH)==0)
		{
			*ppClient = &(XinitCommandsClients[i]);
			return X_OK;
		}
	}

	return XSTATUS_NO_MATCH;
}

PRVFUNC XSTATUS XinitCallClientsToStopDevice(XDEVMAN_PHYSICAL_DEVICE_HANDLE	hPDevice, XINIT_STOP_DEVICE_REASON reason, XBOOL *pbWait)
{
	XDEBUG_DEFINE_FUNC(XinitCallClientsToStopDevice)

	XSTATUS stat = XSTATUS_OK;
	XSTATUS cliStat = XSTATUS_OK;
	XSTATUS lock_stat = XSTATUS_ERROR;
	int i = 0;

	XDEBUG_APIENTER_0(0u, "[-]");

	*pbWait = XFALSE;

	/* lock xinit module */
	lock_stat = XinitDataLock();
	XERR_OK_GO (lock_stat);

	for(i=0; i<XINIT_MAX_CLIENTS; i++)
	{
		if((XinitCommandsClients[i].hUser != XINIT_ILLEGAL_HANDLE) && (XinitCommandsClients[i].commandFuncs.stop_device_activity_func != XNULL))
		{
			cliStat = XinitCommandsClients[i].commandFuncs.stop_device_activity_func(hPDevice, reason, XinitCommandsClients[i].nData);
			if (cliStat == XSTATUS_ASYNCHRONOUS) {
				XinitCommandsClients[i].nWaitingCalls++;
				*pbWait = XTRUE;
			}
			else if (cliStat != XSTATUS_OK) {
				stat = cliStat;
			}
		}
	}

	XDEBUG_EXIT_POINT;
	/* unlock xinit module */
	if (lock_stat == XSTATUS_OK) {
		XinitDataUnlock();
	}

	XDEBUG_APIEXIT_2(0u,": finished. stat = 0x%x, *pbWait = %d",stat, *pbWait );
	return stat;
}

PRVFUNC XSTATUS XinitCallClientsToEnterMode(XINIT_MODE_BITMASK mode, XBOOL *pbWait)
{
	XDEBUG_DEFINE_FUNC(XinitCallClientsToEnterMode)

	XSTATUS stat = XSTATUS_OK;
	XSTATUS cliStat = XSTATUS_OK;
	XSTATUS lock_stat = XSTATUS_ERROR;
	int i = 0;


	XDEBUG_APIENTER_0(0u, "[-]");

	*pbWait = XFALSE;

	/* lock xinit module */
	lock_stat = XinitDataLock();
	XERR_OK_GO (lock_stat);

	for(i=0; i<XINIT_MAX_CLIENTS; i++)
	{
		if((XinitCommandsClients[i].hUser != XINIT_ILLEGAL_HANDLE) && (XinitCommandsClients[i].commandFuncs.entering_mode_func != XNULL))
		{
			cliStat = XinitCommandsClients[i].commandFuncs.entering_mode_func(mode, XinitCommandsClients[i].nData);
			if (cliStat == XSTATUS_ASYNCHRONOUS) {
				XinitCommandsClients[i].nWaitingCalls++;
				*pbWait = XTRUE;
			}
			else if (cliStat != XSTATUS_OK) {
				stat = cliStat;
			}
		}
	}

	XDEBUG_EXIT_POINT;
	/* unlock xinit module */
	if (lock_stat == XSTATUS_OK) {
		XinitDataUnlock();
	}

	XDEBUG_APIEXIT_2(0u,": finished. stat = 0x%x, *pbWait = %d",stat, *pbWait );
	return stat;
}

PRVFUNC void XinitClientsLiveInitEntryAction(_in_out_ void *pReserved)
{
	XDEBUG_DEFINE_FUNC(XinitClientsLiveInitEntryAction)

	XSTATUS stat = XSTATUS_OK;
	XBOOL bWait = XFALSE;

	XDEBUG_APIENTER_0(0u, "[-]");

	stat = XinitCallClientsToEnterMode(SYSTEM_MODE_LIVE_ONLY, &bWait);

	/* If all clients completed EnterMode action synchronously - then continue initialization.
	Otherwise, if one of the client still entering-mode asynchronously, wait for it (until all async clients will call
	XINIT_ClientEnteredMode to notify completeness */
	if (!bWait) {
		FSM_Input (XinitFsm, E_XINIT_INPUT_CLIENTS_DONE);
	}

	XDEBUG_APIEXIT_1(0u,": finished. stat = 0x%x",stat );
	return;
}

PRVFUNC void XinitClientsPvrInitEntryAction(_in_out_ void *pReserved)
{
	XDEBUG_DEFINE_FUNC(XinitClientsPvrInitEntryAction)

	XSTATUS stat = XSTATUS_OK;
	XBOOL bWait = XFALSE;

	XDEBUG_APIENTER_0(0u, "[-]");

	stat = XinitCallClientsToEnterMode(SYSTEM_MODE_FULL_PVR, &bWait);

#ifdef XTVSER_FEATURE_DYNAMIC
	 if (stat == X_OK)
	 {
		 stat = DAM_Init();
	 }
	 XDEBUG_LOW_REPORT_1(0u, "DAM_Init returns = 0x%x\n", stat);
	 XDEBUG_ASSERT(stat == XSTATUS_OK);

	 if (stat == X_OK)
	 {
		 stat = DSM_Init();
	 }
	 XDEBUG_LOW_REPORT_1(0u, "DSM_Init returns = 0x%x\n", stat);
	 XDEBUG_ASSERT(stat == XSTATUS_OK);

	 if (stat == X_OK)
	 {
		 stat = XATM_Init();
	 }
	 XDEBUG_LOW_REPORT_1(0u, "XATM_Init returns = 0x%x\n", stat);
	 XDEBUG_ASSERT(stat == XSTATUS_OK);
#endif

#ifdef XTVSER_FEATURE_BDL
		if(stat == X_OK)
		{
			XDEBUG_LOW_REPORT_0(0u, "AD@NDS Call BDLM_Init");
			stat = BDLM_Init();
			XDEBUG_LOW_REPORT_1(0u, "AD@NDS BDLM_Init returns 0x%x", stat);
		}
#endif

	/* If all clients completed EnterMode action synchronously - then continue initialization.
	Otherwise, if one of the client still entering-mode asynchronously, wait for it (until all async clients will call
	XINIT_ClientEnteredMode to notify completeness */
	if (!bWait) {
		FSM_Input (XinitFsm, E_XINIT_INPUT_CLIENTS_DONE);
	}

	XDEBUG_APIEXIT_1(0u,": finished. stat = 0x%x",stat );
	return;
}

PUBFUNC XSTATUS XINIT_HandleRecoveryMsg(XTV_INIT_MSGS msg_type)
{
	XDEBUG_DEFINE_FUNC(XINIT_HandleRecoveryMsg)

	XSTATUS stat = XSTATUS_OK;

	XDEBUG_APIEXIT_1(0u,"message received, type = %d", msg_type );

	/* perform work according to message */
	switch (msg_type) {
		case XTV_INIT_START_LOW_RECOVERY:
			stat = XinitDoLowRecovery();
			break;
		case XTV_INIT_START_HIGH_RECOVERY:
			stat = XinitDoHighRecovery();
			break;
		default:
			XDEBUG_ASSERT_ZERO ("Unknown msg type");
			break;
	}

	XDEBUG_APIEXIT_1(0u,": finished. stat = 0x%x",stat );

	return stat;
}

PUBFUNC XSTATUS XINIT_XTV_RegisterDevmanUser(void)
{
	XDEBUG_DEFINE_FUNC(XINIT_XTV_RegisterDevmanUser)

	XSTATUS stat = X_OK;
	XDEBUG_APIENTER_0(0u, "[-]");

	stat = XDEVMAN_AddDevicesNativeUser ((XCHAR *)"XINIT", E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL,
										 XInitXDevmanCallback, 0, &DevManClient);

	XDEBUG_APIEXIT_1(0u,": finished. stat = 0x%x",stat );
	return stat;
}

PUBFUNC XSTATUS XINIT_GetPVRLogicalDeviceHandle(XDEVMAN_LOGICAL_DEVICE_HANDLE *pXinitLogicalDeviceHandle)

{
	XDEBUG_DEFINE_FUNC(XINIT_GetPVRLogicalDeviceHandle)

	XSTATUS stat = X_OK;

	XDEBUG_APIENTER_0(0u, "[-]");

	XERR_CHECK_RAISE((pXinitLogicalDeviceHandle != XNULL),stat,XSTATUS_PARAM_ERROR );
	*pXinitLogicalDeviceHandle = XinitLastPvrDevice;
	XERR_CHECK_RAISE((XinitLastPvrDevice != XDEVMAN_ILLEGAL_HANDLE),stat,XSTATUS_NOT_AVAILABLE) ;

	XDEBUG_EXIT_POINT;
	XDEBUG_APIEXIT_1(0u,": finished. stat = 0x%x",stat );
	return stat;
}


PUBFUNC XSTATUS XINIT_XTV_UnRegisterDevmanUser(void)
{
	XDEBUG_DEFINE_FUNC(XINIT_XTV_RegisterDevmanUser)

	XSTATUS stat = X_OK;

	XDEBUG_APIENTER_0(0u, "[-]");
	stat = XDEVMAN_RemoveDevicesUser(DevManClient, E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL);

	XDEBUG_APIEXIT_1(0u,": finished. stat = 0x%x",stat );
	return stat;
}

PUBFUNC XSTATUS XINIT_XTV_SetDevicesNeed(XDEVMAN_DEVICE_NEED devNeed)
{
	XDEBUG_DEFINE_FUNC(XINIT_XTV_HoldDevices)

	XSTATUS stat = X_OK;
	XDEVMAN_LOGICAL_DEVICE_HANDLE existingDisks[XDEVMAN_MAX_DEVICES];
	XUSHORT existingDiskCount;
	int i;

	XDEBUG_APIENTER_0(0u, "[-]");

	/* hold the disks during init process */
	if (DevManClient != XDEVMAN_ILLEGAL_HANDLE) {
		stat = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL,&(existingDisks[0]),&existingDiskCount);

		if (stat == X_OK) {
			for(i = 0; i < existingDiskCount; i++) {
				stat = XDEVMAN_SetDeviceNeed(DevManClient,existingDisks[i],devNeed);
			}
		}
	}

	XDEBUG_APIEXIT_1(0u,": finished. stat = 0x%x",stat );
	return stat;
}

PUBFUNC XSTATUS XINIT_XTV_SetDevicesPowerSaveMode(XDEVMAN_POWER_SAVE_MODE ePowerSaveMode)
{
	XDEBUG_DEFINE_FUNC(XINIT_XTV_SetDevicesPowerSaveMode)

	XSTATUS stat = X_OK;
	XDEVMAN_LOGICAL_DEVICE_HANDLE existingDisks[XDEVMAN_MAX_DEVICES];
	XUSHORT existingDiskCount;
	int i;

	XDEBUG_APIENTER_0(0u, "[-]");
	stat = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL,&(existingDisks[0]),&existingDiskCount);

	if (stat == X_OK) {
		for(i = 0; i < existingDiskCount; i++) {
			stat = XDEVMAN_SetPowerSaveMode(existingDisks[i], ePowerSaveMode);
		}
	}

	XDEBUG_APIEXIT_1(0u,": finished. stat = 0x%x",stat );
	return stat;
}
PUBFUNC XBOOL XInitWaitForNeededDevices (XDEVMAN_LOGICAL_DEVICE_HANDLE* pInternalDeviceHandle,
										 XDEVMAN_LOGICAL_DEVICE_HANDLE* pFlashDeviceHandle)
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

#ifndef XTVSER_DISABLE_XTVFS
PRVFUNC XSTATUS XinitConvertErrorFromXTVFStoXINIT (XTVFSSTATUS status)
{
	XSTATUS xinitStatus = XSTATUS_DISK_FAIL;

	switch(status)
	{
	case XTVFS_ERROR:
		xinitStatus = XSTATUS_XTVFS_ERROR;
		break;

	case XTVFS_E_DEVICE:
		xinitStatus = XSTATUS_XTVFS_DEVICE;
		break;

	case XTVFS_E_BADDIR:
		xinitStatus = XSTATUS_XTVFS_BADDIR;
		break;

	case XTVFS_E_ARGUMENT:
		xinitStatus = XSTATUS_XTVFS_ARGUMENT;
		break;

	case XTVFS_E_HARDWARE:
		xinitStatus = XSTATUS_XTVFS_HARDWARE;
		break;

	case XTVFS_E_PARTITION:
		xinitStatus = XSTATUS_XTVFS_PARTITION;
		break;

	default:
		break;
	}

	return xinitStatus;
}
#endif /*XTVSER_DISABLE_XTVFS */

#ifdef XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND

PRVFUNC XSTATUS Xinit_PowMgrCallback(_in_ POWER_STATES power_mode, _in_ POWER_MGR_CLIENT_ID clientid)
{
	XSTATUS stat = XSTATUS_ERROR;
	if(clientid == POWER_MGR_CLIENT_XTV)
	{
		switch(power_mode)
		{
	 		case STANDBY_TO_SUSPEND:
				XinitSiInfoAvailable = XFALSE;
				XinitSiInfoAvailableForLive = XFALSE;
#ifndef XTVSER_FEATURE_SAFE_REMOVAL
				XinitSiInfoAvailableForPvr = XFALSE;
				XinitTimeAvailableForPvr = XFALSE;
#endif
				XinitTimeAvailable = XFALSE;
				XinitTimeAvailableForLive = XFALSE;
				break;
			case SUSPEND_TO_NORMAL:
				stat = XDEVMAN_DeviceConnectionTimer_Start ();
				break;
			default:
				break;
		}
		stat = XSTATUS_OK;
	}
	return stat;
}
#endif
