/*****************************************************************************
*  Copyright (c) 2007  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :   PDL
*  Task/Module Name     :   Media Session Provider (MSP)
*  File Name            :   cmsphelper.hpp
*  Author               :   R.Vijay
*  Originated           :   14/05/2007
*
*  Description          :   Definition of class CMSPHelper.
*
******************************************************************************
*
*  Modification History
*  ---------------------------------------------------------------------------
*  Date             Version     Author          Changes
*  ---------------------------------------------------------------------------
*  May 14, 2007     1.00        vijayr          Initial version
*
******************************************************************************/

#ifndef CMSPHELPER_HPP
#define CMSPHELPER_HPP

#include "mspinc.h"

#ifdef ENABLE_EMD
#include "system_common.h"
#include "dp_api.h"
#include "dp_db_planner.h"
#include "dp_query.h"
#endif

#include "cmediasession.hpp"

extern "C" {
#ifdef ENABLE_EMD
#include "dp_db_util.h"
#include "db_client_api.h"
#endif
#ifdef MW_CORE
#include "ca_core.h"
#endif

}

class CMSPHelper : public CLoggedObject {

    XCLIENT_ID                      m_mspClientId;
    XCATHANDLE                      m_catHandle;
    RCM_CLIENT_HANDLE               m_rcmClientHandle;
    ULONG                           m_processHandle;
    DELETE_CONFIRMATION_CB_HANDLE   m_delCBHandle;
    DEVICEMAN_CLIENT_HANDLE         m_devmanClientHandle;
#if(defined ENABLE_TWO_STEP_INIT || defined ENABLE_HDD_EXTENDER_SUPPORT)
    XULONG                          m_xinitUserHandle;
#endif
#ifdef ENABLE_SYNC_AND_GO
    PLAYER_CLIENT_HANDLE            m_playerClientHandle;
#endif

    CMSPHelper ();

	public:

	static CMSPHelper* GetInstance ();

	int CreateProcess (char *processName,
			X_NDS_OS_MAIN_FUNCTION *taskFunc,
			int priority,
			unsigned long sizeStack,
			unsigned long queueSize,
			int queueItemSize);

	MSP_STATUS Init ();

	MSP_STATUS XtvInit ();

#if(defined ENABLE_TWO_STEP_INIT || defined ENABLE_HDD_EXTENDER_SUPPORT)
	MSP_STATUS XtvClose ();
	XULONG GetXinitCurrentMode(void);
	XULONG GetXinitUserHandle(void);
#endif

	XCLIENT_ID GetXClientId ();

	ULONG GetProcessHandle ();

	XCATHANDLE GetCatalogHandle ();

	RCM_CLIENT_HANDLE GetRCMClientHandle ();

	MSP_STATUS InitXClient (void);

	MSP_STATUS InitPSCCatalog (void);

	MSP_STATUS InitRCM (void);

	MSP_STATUS InitUnifiedPlayer(void);

	MSP_STATUS GetProgHandleFromProgId (XPROGRAM_ID programId,
			XPROGHANDLE *pProgHandle);

	MSP_STATUS GetCatalogProperty (MEDIA_SESSION_HANDLE sessHandle,
			XCATALOG_PROP prop,
			PVOID value);

	MSP_STATUS SetCatalogProperty (MEDIA_SESSION_HANDLE sessHandle,
			XCATALOG_PROP prop,
			PVOID value);

	MSP_STATUS GetCatalogProperty (XPROGHANDLE progHandle,
			XCATALOG_PROP prop,
			PVOID value);

	MSP_STATUS SetCatalogProperty (XPROGHANDLE progHandle,
			XCATALOG_PROP prop,
			PVOID value);

#ifdef ENABLE_EMD

	MSP_STATUS SetDPProperty(_in_ ULONG program_id,
			XCATALOG_PROP property_id,
			_in_ PVOID val);

        MSP_STATUS SetDPProperty(_in_ ULONG program_id,
                        EMD_PLANNER_PROP property_id,
                        _in_ PVOID val);

        MSP_STATUS GetDPProperty(_in_ ULONG program_id,
                        EMD_PLANNER_PROP property_id,
                        PVOID value);

	MSP_STATUS GetDPProperty(_in_ ULONG program_id,
			XCATALOG_PROP prop,
			PVOID value);
	DBC_CLIENT_HANDLE f_msp_pvr_db_client_handle;

	/* MSP_STATUS GetCatalogProperty (XPROGRAM_ID progid, XCATALOG_PROP prop, PVOID value); */
#endif

	MSP_STATUS PostMSPEvent (MEDIA_SESSION_EVENT *pEvent,
			BOOL allocatePayloadMemory = TRUE);

	MSP_STATUS GetMSPEvent (MEDIA_SESSION_EVENT *pEvent);

	MSP_STATUS  SetDiskPowerNeed(BOOL isPowerNeeded);

	static XCATALOG_CONFIRM_DELETION_STATUS CatalogConfirmDelete (XPROGRAM_ID id);

#if(defined ENABLE_TWO_STEP_INIT || defined ENABLE_HDD_EXTENDER_SUPPORT)
	static XSTATUS XINITCommandFunction (XINIT_MODE_BITMASK mode, XULONG userData);
	static XSTATUS XINITStopDevFunction (XDEVMAN_PHYSICAL_DEVICE_HANDLE hPhyDevice,
			XINIT_STOP_DEVICE_REASON reason, XULONG userData);
#endif

#ifdef MW_CORE
	static void CORENotifyTimeAvailable (const NDS_TIME *pCurrentTime);
#endif

#ifdef MW_OTV
	static XSTATUS OTVNotifyTimeAvailable (XINIT_EVENT initEvent,
			XULONG userData);
#endif
	/* Checks STB is in PVR mode or NON-PVR(digi) Mode */
	BOOL IsBoxInDigiMode (void);

	XSTATUS GetCurrentHDDState (void);

	MEDIA_SESSION_TYPE GetMediaSessionType(XPROGHANDLE prog_handle);
#ifdef ENABLE_EMD
	MEDIA_SESSION_TYPE GetMediaSessionType( XPROGRAM_ID prog_id);
#endif
	MSP_STATUS GetProgId (XPROGRAM_ID *progId,
			UBYTE *contentIdentifier);

	MSP_STATUS CreateContentIdentifier (XPROGRAM_ID progId,
			UBYTE *contentIdentifier,
			ULONG contentIdentifierLen);

	BOOL IsSessionComplete (XPROGHANDLE prog_handle,
			MEDIA_SESSION_TYPE session_type);

	/* This prototype will be used for emd */
#ifdef ENABLE_EMD
	BOOL IsSessionComplete (XPROGRAM_ID programId,
			MEDIA_SESSION_TYPE session_type);
#endif

#ifdef ENABLE_SYNC_AND_GO
	MSP_STATUS GetProgramSizeInKB (XPROGHANDLE progHandle,
			ULONG *programSize);
#endif /* ENABLE_SYNC_AND_GO */

};

#endif

