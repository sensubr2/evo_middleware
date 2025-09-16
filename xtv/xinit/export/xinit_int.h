/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: XINIT internal API.

\*****************************************************************************/

#ifndef _XINIT_INT_H
#define _XINIT_INT_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "x37_xdevman.h"
#include "xdevman_xtv.h"
#include "x37_client.h"
#ifdef XTVSER_FEATURE_PDL
#include "impexp.h"
#endif

/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define XINIT_ERR_ALREADY_INITIALIZED (X_ERR_CREATE(_COMP_ID_XINIT,120,"Already initialized"))

/* @brief Special value for unlimited timeout */
#define XINIT_UNLIMITED_TIMEOUT 0xFFFFFFF

/* BEGIN_IRIS_EXTERNAL_FS_SUPPORT */
/* PURPOSE: Now IRIS-EVO_IMPL also one of the xinit client for ad storage in HDD*/
#ifdef IRIS_EXTERNAL_FS_SUPPORT
    #define XINIT_MAX_CLIENTS	11
#else
    #define XINIT_MAX_CLIENTS	10
#endif
/* END_IRIS_EXTERNAL_FS_SUPPORT */

/** @brief XTV-Running Stages*/
typedef enum XINIT_XTV_RUN_STAGE_
{
    E_XINIT_XTV_RUN_STAGE_UNDEF = 0, /*!< @brief Undefined value*/
	E_XINIT_XTV_RUN_STAGE_HIGH_INIT, /*!< @brief Used on HDI platforms, to start high-init from the context of the PSC task */
E_XINIT_XTV_RUN_STAGE_PVR_ENABLED, /*!< @brief PVR-mode is enabled by EPG */
    E_XINIT_XTV_RUN_STAGE_DISK_AVAILABLE , /*!< @brief Disk is available. */
    E_XINIT_XTV_RUN_STAGE_DISK_UNAVAILABLE , /*!< @brief Disk should be orderly disconnected. */
	E_XINIT_XTV_RUN_STAGE_CLIENT_ENTERED_MODE, /*!< @brief XTV's client completed async EnterMode operation */
	E_XINIT_XTV_RUN_STAGE_CLIENT_STOPPED_DEVICE, /*!< @brief XTV's client completed async StopDevice operation */
	E_XINIT_XTV_RUN_STAGE_EXTERNAL_HDD_ENABLED,
	E_XINIT_XTV_RUN_STAGE_LAST /*!< @brief Dummy last value. */
} XINIT_XTV_RUN_STAGE;

/* events from XTV/MW, during initialization */
typedef enum XTV_INIT_MSGS_ {
	XTV_INIT_FIRST,
	XTV_INIT_XMW_RECORD_PERMITTED, /* from XMW */
	XTV_INIT_XMW_TIME_AVAILABLE, /* from XMW */
	XTV_INIT_PVR_ENABLED,		/* from EPG */
	XTV_INIT_DISK_AVAILABLE, /* from XDEVMAN */
	XTV_INIT_REMOVE_DISK, /* Orderly shutdown */
	XTV_INIT_CLIENT_ENTERED_MODE, /* External XTV client completed async EnterMode operation */
	XTV_INIT_CLIENT_STOPPED_DEVICE, /* External XTV client completed async StopDevice operation */
	XTV_INIT_START_LOW_RECOVERY,
	XTV_INIT_START_HIGH_RECOVERY,
#ifdef XTVSER_FEATURE_HDD_EXTENDER
	XTV_INIT_EXTERNAL_HDD_ENABLED,
	XTV_INIT_eHDDMGR_ACTIVATION,
	XTV_INIT_EXTERNAL_GHOST_CLEAN_START,
	XTV_INIT_EXTERNAL_GHOST_CLEAN_NEXT,
	XTV_INIT_EXTERNAL_GHOST_CLEAN_COMPLETED,
#endif /*XTVSER_FEATURE_HDD_EXTENDER*/
#ifdef ENABLE_MIGRATION_OF_FUSION_TO_IVP
    XTV_INIT_CONVERT_XSI_LOCATOR_TO_DVBSI_FOR_FUSION_REC,
#endif
	XTV_INIT_LAST
}XTV_INIT_MSGS;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
/** @brief Returns timeout value for a component.
    @param[out] pTimeout The timeout value, XINIT_UNLIMITED_TIMEOUT, if no time is left for the timeout.
    @return XSTATUS_OK if everything is OK.
*/
XSTATUS XINIT_GetTimeout(_out_	XDURATION *pTimeout	/* \XRPC OUT */ ) ;
/*===========================================================================*/

/*===========================================================================*/
/** @brief Set time elapsed by a component.
    @param[in] elapsed_duration The time in msecs that elapsed during the component work.
    @return XSTATUS_OK if everything is OK.
*/
XSTATUS XINIT_SetTimeElapsed(	XDURATION elapsed_duration	/* \XRPC OUT */ ) ;
/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XINIT_IsXTVTerminated(XBOOL *pIsTerm);
/*!<
  \Description: Should be called within XUTIL_Lock
  \Parameters:
  \Returns:
\*===========================================================================*/
PUBFUNC XSTATUS XINIT_XTV_Term(void);

PUBFUNC XSTATUS XINIT_XTV_PartTerm(void);

PUBFUNC XSTATUS XINIT_GetClient(XCLIENT_ID *client_id);

PUBFUNC XSTATUS XINIT_XTV_Init (void);

PUBFUNC XSTATUS XINIT_XTV_Run (void);

PUBFUNC XSTATUS XTV_ReceiveMessage (XMSG *msg,XBOOL *b_used);

PUBFUNC XSTATUS XTV_SendMessage (XMSG *msg);

PUBFUNC void XINIT_MDCallback (void *pNotifyData _in_);

PUBFUNC void XINIT_WaitForMDTerm(void);

PUBFUNC XSTATUS XINIT_TuneInfoArrived (void);

PUBFUNC XSTATUS XINIT_XTV_TimeArrived (void);

PUBFUNC XSTATUS XINIT_RecordingAvailable (void);

PUBFUNC XSTATUS PSCMAIN_Lock (void);

PUBFUNC XSTATUS PSCMAIN_Unlock (void);

PUBFUNC XSTATUS XINIT_VersionUpgrade(void);

PUBFUNC XSTATUS XTV_ClientNotify(XCLIENT_ID clientID, XCLIENT_notifyParams *params);

PUBFUNC XBOOL XINIT_IsPSCRunning(void);

PUBFUNC XSTATUS XINIT_GetPVRLogicalDeviceHandle(XDEVMAN_LOGICAL_DEVICE_HANDLE *pXinitLogicalDeviceHandle);

#ifdef XTVSER_CONFIG_MW_NDS_CORE

PUBFUNC XSTATUS XINIT_XTV_RegisterDevmanUser(void);

PUBFUNC XSTATUS XINIT_XTV_UnRegisterDevmanUser(void);

PUBFUNC XSTATUS XINIT_XTV_SetDevicesNeed(XDEVMAN_DEVICE_NEED devNeed);

PUBFUNC XSTATUS XINIT_XTV_SetDevicesPowerSaveMode(XDEVMAN_POWER_SAVE_MODE ePowerSaveMode);

PUBFUNC XBOOL XInitWaitForNeededDevices (XDEVMAN_LOGICAL_DEVICE_HANDLE* pInternalDeviceHandle,
										 XDEVMAN_LOGICAL_DEVICE_HANDLE* pFlashDeviceHandle);
PUBFUNC XSTATUS XINIT_XTV_EnterRunStage(XINIT_XTV_RUN_STAGE		xtv_run_stage,
										void					*reserved);

PUBFUNC XSTATUS XINIT_XClientModeChanged(XBOOL bDiskAvailable);

PUBFUNC XSTATUS XINIT_XDevManNotificationHandler(XCLIENT_notifyParams *params);

PUBFUNC XSTATUS XINIT_HandleRecoveryMsg(XTV_INIT_MSGS msg_type);

#endif /* XTVSER_CONFIG_MW_NDS_CORE */

#endif /*_XINIT_INT_H*/
