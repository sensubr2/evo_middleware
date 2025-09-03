
/***************************************************************************
 *  Copyright (c) 2004-2008, Broadcom Corporation
 *  All Rights Reserved
 *  Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 *  $brcm_Workfile: hx_vcr_priv.c $
 *  $brcm_Revision: 97454_NDS_HDI4_Integration/agadre_NDS_HDI4_MX/17 $
 *  $brcm_Date: 6/24/08 10:38a $
 *
 *  Module Description:
 *
 *  Revision History:
 *
 *  $brcm_Log: /HDI/Hdi_4/vcr/hx_vcr_priv.c $
 * 
 * 97454_NDS_HDI4_Integration/agadre_NDS_HDI4_MX/17   6/24/08 10:38a agadre
 * CSP169490: Remove debug comment.
 * 
 * 97454_NDS_HDI4_Integration/agadre_NDS_HDI4_MX/16   6/24/08 10:34a agadre
 * CSP169490: Revert back to older version of the record driver where
 * RecordOpen could depend on DemuxRoute. This was done after it was
 * confirmed that the record driver called DemuxRoute before RecordOpen.
 * For the playback driver get the playback demux value from the demux
 * capabilities. This means that DemuxRoute need not be called before
 * PlayOpen.
 * 
 * 97454_NDS_HDI4_Integration/agadre_NDS_HDI4_MX/14   5/28/08 12:25p agadre
 * CSP168463: Set the PIDS during StartPlay and StartRecord instead of
 * OpenPlay and OpenRecord.
 * 
 * 97454_NDS_HDI4_Integration/agadre_NDS_HDI4_MX/13   5/15/08 11:56a agadre
 * CSP160542: 1) Add decoder locks to synchronize the HDI4 video/audio
 * drivers and the VCR play and record driver.
 * 2) Add function BCMVcr_SavePmtData
 * 
 * 97454_NDS_HDI4_Integration/agadre_NDS_HDI4_MX/12   4/28/08 10:59a agadre
 * CSP163742: This implements the Eof/Bof state machine to accurately
 * report an end/begin of file event.
 * 
 * 97454_NDS_HDI4_Integration/agadre_NDS_HDI4_MX/11   4/22/08 12:30p agadre
 * CSP163896: Lower debug level.
 * 
 * 97454_NDS_HDI4_Integration/agadre_NDS_HDI4_MX/10   4/22/08 12:27p agadre
 * CSP163518: Redefine print symbols so that they redirected to the the
 * buffered output. Also add function BCMVcrIsPlaybackInProgress so it
 * can be used in other modules to check if playback is active or not.
 * 
 * 97454_NDS_HDI4_Integration/agadre_NDS_HDI4_MX/9   4/22/08 9:01a agadre
 * CSP163518: Update BCMDemux function arguments.
 * 
 * 97454_NDS_HDI4_Integration/agadre_NDS_HDI4_MX/8   4/22/08 8:13a agadre
 * CSP163518: Add new arguments to BCMDemux calls.
 * 
 * 97454_NDS_HDI4_Integration/agadre_NDS_HDI4_MX/5   4/14/08 11:13a agadre
 * CSP162500: Set the ECM pids during record open.
 * 
 * 97454_NDS_HDI4_Integration/agadre_NDS_HDI4_MX/4   4/11/08 7:40a agadre
 * CSP162269: Added CORESetPlaySpeedLimitsXt to let the core know the VCR
 * speed limits we support.
 * 
 * 97454_NDS_HDI4_Integration/agadre_NDS_HDI4_MX/1   3/31/08 1:34p agadre
 * CSP160784:
 * 
 * agadre_97454_NDS_HDI4/7   3/31/08 1:05p agadre
 * CSP160784: try to fix header for checkin comment
 * 
 * 
 ***************************************************************************/


#include "type.h"
#include "xtvtypes.h"
#include "hditype.h"
#include "hdidemux.h"
#include "hx_vcr.h"
#include "xtvtypes.h"
#include "ucos.h"			/* OSPostToCore */

#include "bstd.h"
#include "bkni.h"

#include "hdievent.h"

/* HDI4 includes */
#include "balcore_base.h"
#include "debugout.h"
#include "balxvd.h"
#include "baltransport.h"
#include "hdidemux_impl.h"
#include "hdiaudio_impl.h"
#include "baltimer.h"

/* All the magnum includes are in here */
#include "hx_vcr_priv.h"
#include "balvcr.h"

/* XTV and ICAM includes */
#include "xtv_pid.h"
#include "xhddlow.h"
#include "brcmrasp.h"
#include "xtv_pid.h"

#include "bicm_portingApi.h"
/*#include "xtvlite.h"*/

#include "bicm_datatypes.h"
#include "bicm_cli_infra.h"
#include "bicm_cli_main.h"

#include "bhsm_misc.h"

#include "brcm_lock_magnum.h"



#define RASP_SUPPORTED
#define NUM_RASP_CHANNELS 2

#define cPidsPerXconn	3
#define cNumSimulRecords	2
#define cNumSimulPlaybacks	1
#define cNumSimulXconn	(cNumSimulRecords + cNumSimulPlaybacks)

typedef enum eTagType 
{
	eTagTypeRecord		=	1,
	eTagTypePlayback	=	2
} eTagType;

typedef enum eFileEventType 
{
	eEventTypeBof	=	1,
	eEventTypeEof	=	2
} eFileEventType;

typedef struct VcrFileInfo
{
	BOOLEAN			InUse;
	XCONNECTION		Xconn;
	eTagType		TagType;
	TAG		   		FileTag;
	/* Sized to max # of ECMs per Xconnection */
	USHORT			EcmPids[BICM_NUM_ECM_BUFFERS];
	USHORT			NumEcmPids;
	eFileEventType	EventDetected; /* Only Valid for playback */

} VcrFileInfo;

#define cDecodeStartMsec		500
#define cEofBofTimerMsec		200
#define cDecodeStartTimerIdx	0
#define cBofEofStartTimerIdx	1


BALTIMER_TimerHandle	hDecoderTimer;
BALTIMER_TimerHandle	hBofEofTimer;


XCONNECTION		EofBofXconn;

/*
typedef unsigned long (*IcamPlatformSetup)();
typedef unsigned long (*IcamPlatformSetVccLevel)();
*/



/****************************************************************************
	Function definitions
****************************************************************************/

static BERR_Code CreateChipHandles();
static BERR_Code CreateHSMHandle(BXPT_Handle hXpt);



static void InitXtvPlayRecordDrivers();
static void BCMVcrSendBOFEvent(XCONNECTION Xconn);
static void BCMVcrSendEOFEvent(XCONNECTION Xconn);


/****************************************************************************
	Global variables
****************************************************************************/

BURT_Handle Vcr_BURT_Handle;
BGIO_Handle Vcr_BGIO_Handle;
BHSM_Handle hXtvHsm;
BHSM_ChannelHandle hXtvHsmCh[BHSM_HwModule_eMax];
BXPT_Playback_Handle    hVcrPlaybackHandle;

static VcrFileInfo	gVcrTagData[cNumSimulXconn];

static ULONG		gCurrentVcrFileTag;

/*IcamPlatformSetup pfSimpleIcamPlatformSetup;
  IcamPlatformSetVccLevel pfSimpleIcamPlatformSetVccLevel;*/

BrcmLock_State_ht	HVideoDecoderLockState;
BrcmLock_Status_et	EVideoDecoderLockState;

BrcmLock_State_ht	HAudioDecoderLockState;
BrcmLock_Status_et	EAudioDecoderLockState;


/****************************************************************************

****************************************************************************/

BDBG_MODULE(hx_vcr_priv);


/****************************************************************************

****************************************************************************/

BGIO_Handle GetBGIO(void)
{
	return Vcr_BGIO_Handle;
}

/****************************************************************************

****************************************************************************/
BHSM_Handle      GetBHSM(void)
{
	BDBG_ERR(("GetBHSM : returning %p", hXtvHsm));
	return hXtvHsm;
}

/****************************************************************************

****************************************************************************/

BCHP_Handle GetBCHP(void)
{
	return balcore_get_chiph();
}

/****************************************************************************

****************************************************************************/


BPCRlib_Handle GetBPCRlib(void)
{
	return baltransport_get_pcrh();
}

/****************************************************************************

****************************************************************************/

BREG_Handle GetBREG(void)
{
	return balcore_get_regh();
}


/****************************************************************************

****************************************************************************/

int GetSATA()
{
	/* Assume SATA enabled in OTP */
	return TRUE;
}


/****************************************************************************

****************************************************************************/

int GetHDDSizeGB()
{
	/* Just hard code 0. Driver will use the actual drive capacity  */
	return 0;
}

/****************************************************************************

****************************************************************************/

BMEM_Handle GetBMEM()
{
	return balcore_get_memh();
}

/****************************************************************************

****************************************************************************/

BURT_Handle GetBURT()
{
	return Vcr_BURT_Handle;
}


/****************************************************************************

****************************************************************************/

BINT_Handle GetBINT()
{
	return balcore_get_inth();
}


/****************************************************************************

****************************************************************************/
BXPT_Handle GetBXPT()
{
	return baltransport_get_xpth();
}


/****************************************************************************

****************************************************************************/
BXPT_Rave_Handle GetBXPT_Rave()
{
	return baltransport_get_raveh();

}

/****************************************************************************

****************************************************************************/
BRAP_ChannelHandle  GetBRAP_Channel(uint32_t uIndex, int f_secondary)
{

	return hdiaudio_getBRAP_Channel(uIndex);
}



/****************************************************************************

****************************************************************************/
BRAP_Handle GetBRAP(void)
{
	return hdiaudio_getBRAP();
}


/****************************************************************************

****************************************************************************/

BXVD_Handle GetBXVD(uint32_t uIndex)
{

	return balxvd_get_handle();
}

/****************************************************************************

****************************************************************************/
BXVD_ChannelHandle GetBXVD_Channel( uint32_t id )
{
	return balxvd_get_channel_handle();
}


/****************************************************************************

****************************************************************************/
BXPT_PcrOffset_Handle GetBXPT_PcrOffset(uint32_t uIndex)
{
	return baltransport_get_pcr_offseth();
}

/****************************************************************************

****************************************************************************/
BXPT_PCR_Handle       GetBXPT_PCR(uint32_t uIndex)
{
	return baltransport_get_pcr(uIndex);
}
/****************************************************************************

****************************************************************************/

BXPT_Playback_Handle  GetBXPT_Playback(uint32_t uIndex)
{
	return hVcrPlaybackHandle;
}

/****************************************************************************

****************************************************************************/

BPCRlib_Channel       GetBPCRlib_Channel(uint32_t uIndex)
{
	return baltransport_get_pcrch(uIndex);
}



/****************************************************************************

****************************************************************************/

void BCMVcrDecoderIsActive()
{
	BERR_Code	RetCode;


	BDBG_MSG(("BCMVcrDecoderIsActive"));

	/* 
	Stop the decoder data timer 
	*/
	RetCode = baltimer_DisableTimer(hDecoderTimer);

	if (RetCode != BERR_SUCCESS)
		BDBG_ERR(("baltimer_DisableTimer : decoder"));

}

/****************************************************************************

****************************************************************************/

void BCMVcrEndOfDecoderDataDetected()
{
	BERR_Code	RetCode;

	BDBG_MSG(("BCMVcrEndOfDecoderDataDetected : Start %d msec timer.", cEofBofTimerMsec));

	/* 
	Stop the decoder data timer. It should not be active anyway
	*/
	RetCode = baltimer_DisableTimer(hDecoderTimer);
	if (RetCode != BERR_SUCCESS)
		BDBG_ERR(("baltimer_DisableTimer : decoder"));

	/*
	Start the display pipeline timer. This how long the data will take
	to reach from the decoder to the display.
	*/
	RetCode = baltimer_EnableTimer(hBofEofTimer);
	if (RetCode != BERR_SUCCESS)
		BDBG_ERR(("baltimer_DisableTimer : hBofEofTimer"));
}

/****************************************************************************

****************************************************************************/

static BOOLEAN FindIdxForXconn(XCONNECTION	Xconn, USHORT *pIdx)
{
	BOOLEAN	FoundIt;
	USHORT	Count;

	/* Save tag information locally */
	FoundIt = FALSE;

	for (Count = 0; (!FoundIt) && (Count < cNumSimulXconn); Count++)
	{
		if ((gVcrTagData[Count].InUse) && 
			(Xconn == gVcrTagData[Count].Xconn))
		{
			*pIdx = Count;
			FoundIt = TRUE;
		}
	}

	if (!FoundIt)
	{
		BDBG_ERR(("FindIdxForXconn : Failed to find Idx for Xconn %p.",
			Xconn)); 

	}
	return (FoundIt);
}



/****************************************************************************

****************************************************************************/

static BOOLEAN AssignTagForXconnection(eTagType TagType, XCONNECTION Xconn)
{
	BOOLEAN	FoundIt;
	USHORT	Count;


	/* Save tag information locally */
	FoundIt = FALSE;

	for (Count = 0; (!FoundIt) && (Count < cNumSimulXconn); Count++)
	{
		if ((gVcrTagData[Count].TagType == TagType) &&
			(!gVcrTagData[Count].InUse))
		{
			gVcrTagData[Count].Xconn = Xconn;
			gVcrTagData[Count].FileTag = (TAG) gCurrentVcrFileTag++;
			gVcrTagData[Count].InUse = true;
			FoundIt = TRUE;
		}
	}

	if (!FoundIt)
	{
		BDBG_ERR(("AssignTagForXconnection : Failed to assign tag to xconn %08x.",
				  Xconn)); 
	}

	return (FoundIt);
}


/****************************************************************************

	Save the ECM Pid for bookkeeping. We only want to send the only uniqie
	ECM Pids to the play record driver.
****************************************************************************/

static BOOLEAN SaveEcmPidForXconnection(XCONNECTION Xconn, USHORT EcmPid, BOOLEAN *pNewPid)
{
	BOOLEAN	FoundIt;
	USHORT	Count;
	USHORT	Idx;


	BDBG_MSG(("SaveEcmPidForXconnection : Xconn = 0x%08x EcmPid = 0x%04x",
			  Xconn, EcmPid));

	/* Save tag information locally */
	FoundIt = FALSE;
	*pNewPid = FALSE;
	Idx = 0;

	for (Count = 0; (!FoundIt) && (Count < cNumSimulXconn); Count++)
	{
		if ((gVcrTagData[Count].Xconn == Xconn) &&
			(gVcrTagData[Count].InUse))
		{
			/* Find the index of the Xconnection */
			Idx = Count;
			FoundIt = TRUE;
		}
	}

	if (!FoundIt)
	{
		BDBG_ERR(("AssignTagForXconnection : Failed to find index for xconn %08x.",
				  Xconn)); 
	}
	else
	{
		FoundIt = FALSE;
		/* Assign the ECM pid if it is not there already */
		for (Count = 0; (!FoundIt) && (Count < gVcrTagData[Idx].NumEcmPids); Count++)
		{
			if (gVcrTagData[Idx].EcmPids[Count] == EcmPid)
			{
				/* Found the ECM Pid */
				FoundIt = TRUE;
			}
		}
		if (FoundIt)
		{
			BDBG_WRN(("ECM Pid %04x already present.", EcmPid));
		}
		else
		{
			gVcrTagData[Idx].EcmPids[gVcrTagData[Idx].NumEcmPids] = EcmPid;
			BDBG_MSG(("Save ECM Pid 0x%04x in slot %d", 
					  EcmPid, gVcrTagData[Idx].NumEcmPids ));
			gVcrTagData[Idx].NumEcmPids += 1;
			*pNewPid = TRUE;
		}
		/* Reset to true so we can use the return valus as status */
		FoundIt = TRUE;
	}		

	return (FoundIt);
}


/****************************************************************************

****************************************************************************/

static BOOLEAN ClearTagForXconnection(eTagType TagType, XCONNECTION Xconn)
{
	BOOLEAN	FoundIt;
	USHORT	Count;


	/* Save tag information locally */
	FoundIt = FALSE;

	for (Count = 0; (!FoundIt) && (Count < cNumSimulXconn); Count++)
	{
		if ((gVcrTagData[Count].TagType == TagType) &&
			(gVcrTagData[Count].Xconn == Xconn) &&
			(gVcrTagData[Count].InUse))
		{
			gVcrTagData[Count].InUse = false;
			gVcrTagData[Count].NumEcmPids = 0;
			FoundIt = TRUE;
		}
	}

	if (!FoundIt)
	{
		BDBG_ERR(("ClearTagForXconnection : Failed to clear tag for xconnection %08x.",
			Xconn)); 
	}

	return (FoundIt);
}

/****************************************************************************

****************************************************************************/


static void
SetupRasp(void)
{
    BERR_Code	status = BERR_SUCCESS;


	BKNI_Printf("SetupRasp : %p %p %p %p.\n", GetBXPT(), GetBMEM(), GetBINT(), GetBXPT_Rave());

    status = BrcmRASP_Init(GetBXPT(), GetBMEM(), GetBINT(), GetBXPT_Rave(), NUM_RASP_CHANNELS);
	BKNI_Printf("status = %d\n", status);
    if (status != BERR_SUCCESS)
    {
        BKNI_Printf("Error initialising BrcmRASP (%i)\n", status);
        return;
    }
}

/****************************************************************************

****************************************************************************/

static BERR_Code CreateChipHandles()
{
	BERR_Code	status = BERR_SUCCESS;

	/* URT */
	status = BURT_Open(&Vcr_BURT_Handle, GetBCHP(), GetBREG(), 
	 	GetBINT(), NULL);
	if (status != OK)
	{
		BKNI_Printf("Error opening BURT_Open");
	}

	status = BGIO_Open(&Vcr_BGIO_Handle, GetBCHP(), GetBREG());
	if (status != OK)
	{
		BKNI_Printf("Error opening BGIO_Open");	
	}
	return(status);
}


/****************************************************************************

****************************************************************************/

static BERR_Code CreateVcrPlaybackChannel()
{
	BERR_Code	status = BERR_SUCCESS;

	BXPT_Playback_ChannelSettings vcr_bxpt_playback_channel_settings;

	BXPT_Playback_GetChannelDefaultSettings(GetBXPT(), 
		VCR_PLAYBACK_CHANNEL_NUMBER, &vcr_bxpt_playback_channel_settings);

    if (BXPT_Playback_OpenChannel(	
			GetBXPT(), 					/* [in] Handle for this transport */
    		&hVcrPlaybackHandle, 				/* [out] Handle for opened record channel */
    		VCR_PLAYBACK_CHANNEL_NUMBER, 			/* [in] Which channel to open. */
    		&vcr_bxpt_playback_channel_settings) 	/* [in] The defaults to use */
    	!= BERR_SUCCESS) 
    {
          BDBG_ERR(("BXPT_Playback_OpenChannel Failed"));
          return BERR_NOT_INITIALIZED;
    }

	return(status);
}



/****************************************************************************
****************************************************************************/

static BERR_Code CreateHSMHandle(BXPT_Handle hXpt)
{
	BCHP_Handle hChip = GetBCHP();
	BREG_Handle hReg = GetBREG();
	BINT_Handle hInt = GetBINT();
	BHSM_Settings hsmSetting;
	BHSM_ChannelSettings	hsmChnlSetting;
	BERR_Code rc = BERR_SUCCESS;
	BHSM_SetMiscBitsIO_t setMiscBitsIO;

	/* Sanity check on all handles */
	if( (!hChip)||(!hReg)||(!hXpt)||(!hInt) )
		return BERR_NOT_INITIALIZED;

	/* Open device */
	rc = BHSM_GetDefaultSettings( &hsmSetting, GetBCHP() );
	if(rc!=BERR_SUCCESS)
		return rc;
	rc = BHSM_Open(&hXtvHsm, hReg, hChip, hInt, &hsmSetting);
	if(rc!=BERR_SUCCESS)
		return rc;



	/* Open two channels: one for cancelling and the other for operations */
	rc = BHSM_GetChannelDefaultSettings(hXtvHsm, BHSM_HwModule_eCmdInterface1, &hsmChnlSetting);
	if(rc!=BERR_SUCCESS)
		return rc;

	rc = BHSM_Channel_Open(hXtvHsm, &hXtvHsmCh[BHSM_HwModule_eCmdInterface1],
			BHSM_HwModule_eCmdInterface1, &hsmChnlSetting);
	if(rc!=BERR_SUCCESS)
		return rc;

	rc = BHSM_Channel_Open(hXtvHsm, &hXtvHsmCh[BHSM_HwModule_eCmdInterface2],
			BHSM_HwModule_eCmdInterface2, &hsmChnlSetting);
	if(rc!=BERR_SUCCESS)
		return rc;

	BKNI_Memset(&setMiscBitsIO, 0, sizeof(setMiscBitsIO));

	setMiscBitsIO.setMiscBitsSubCmd = BCMD_SetMiscBitsSubCmd_eRaveBits;
	setMiscBitsIO.bEnableWriteIMem = 1;
	setMiscBitsIO.bEnableReadIMem = 1;
	setMiscBitsIO.bEnableReadDMem = 1;
	setMiscBitsIO.bEnableEncBypass = 0;
	#if (BCHP_CHIP!=7400) || (!defined(BCHP_REV_A0))
		setMiscBitsIO.bDisableClear = 1;
	#endif
	BHSM_SetMiscBits (hXtvHsm, &setMiscBitsIO);

	return rc;
}



/****************************************************************************

****************************************************************************/
static void BCMVcr_EcmPidNotify(unsigned long Xconn, unsigned short EcmPid)
{
	BOOLEAN	bNewPid;	

	BDBG_MSG(("BCMVcr_EcmPidNotify : Xconn 0x%08x ECM Pid = %u", Xconn, EcmPid));


	/* Save the ECM Pid for book-keeping */
	if (SaveEcmPidForXconnection(Xconn, EcmPid, &bNewPid))
	{
		if (bNewPid)
		{
			/* New ECM Pid. Let the play record driver know. The "0" pid value
			   will be ignored */

			if (balvcr_RecordPidSet(Xconn, 0, EcmPid, XL_PID_TYPE_VIDEO) != XL_OK)
			{
				BDBG_ERR(("***** Error setting ECM Pid %u", EcmPid));	
			}
		}
	}
	else
	{
		BDBG_ERR(("Failed to save ECM Pid 0x%04x", EcmPid));
	}

	/* Let RASP know about the ECM pid as well */
	BrcmRASP_EcmPidNotify(Xconn, EcmPid);

}



/****************************************************************************

****************************************************************************/

static int BCMVcr_ReservePidChannels
(
    BXPT_Handle hBXPT
    , unsigned int ui_base
    , unsigned int ui_limit

)
{
	unsigned int 	NewBase;
	unsigned int 	NewLimit;
	

	NewBase = 96;
	NewLimit = ui_limit;

	BDBG_MSG(("Old ui_base = %u ui_limit = %u  : New ui_base = %u ui_limit = %u", 
			  ui_base, ui_limit, NewBase, NewLimit));

	xtv_pid_ReservePidChannels(hBXPT, NewBase, NewLimit);
}


/****************************************************************************

****************************************************************************/


static void simpleharm_setup_xtv_pid( void )
{

    XTV_CA_Pid_Notifications st_pidNotifications;
	BKNI_Memset(&st_pidNotifications, 0, sizeof(XTV_CA_Pid_Notifications));
    st_pidNotifications.p_channelDeallocateCallbackfn = BICM_Pid_Channel_Free;

    st_pidNotifications.ph_bHSM = GetBHSM();

    xtv_pid_Init(GetBXPT(), &st_pidNotifications );

    BICM_PortingFunctionsSet(
        BCMVcr_ReservePidChannels,
        xtv_pid_AllocPidChannel,
        xtv_pid_FreePidChannel,
        xtv_pid_FindPidChannel,
        xtv_pid_LockXPT,
        xtv_pid_UnlockXPT,
        NULL,
        BrcmRASP_CorruptionSettingsNotify,
        BrcmRASP_EnableCorruptionNotify,
        NULL,
        BrcmRASP_AcquireIcamECMCounters,
        BCMVcr_EcmPidNotify
        );
}


/****************************************************************************

****************************************************************************/
static void InitXtvPlayRecordDrivers()
{
	BERR_Code	RetCode = BERR_SUCCESS;

	BDBG_ENTER(InitXtvPlayRecordDrivers);

	if (balvcr_Init() != XL_OK)
		RetCode = BERR_UNKNOWN;

	BDBG_LEAVE(InitXtvPlayRecordDrivers);

}




/****************************************************************************

****************************************************************************/

static BOOLEAN FindXconnFromTag(TAG	FileTag, eTagType TagType, XCONNECTION *pXconn)
{
	BOOLEAN	FoundIt;
	USHORT	Count;

	/* Save tag information locally */
	FoundIt = FALSE;

	for (Count = 0; (!FoundIt) && (Count < cNumSimulXconn); Count++)
	{
		if ((gVcrTagData[Count].InUse) && 
			(gVcrTagData[Count].TagType == TagType) &&			
			(gVcrTagData[Count].FileTag == FileTag))
		{
			*pXconn = gVcrTagData[Count].Xconn;
			FoundIt = TRUE;
		}
	}

	if (!FoundIt)
	{
		BDBG_ERR(("FindXconnFromTag : Failed to find xconn for tag %p.",
			FileTag)); 

	}
	return (FoundIt);
}




/****************************************************************************

****************************************************************************/

BOOLEAN BCMVcrFindPlaybackXconn(XCONNECTION *pXconn)
{

	BOOLEAN		FoundIt;
	USHORT		Count;
	eTagType 	TagType;

	TagType = eTagTypePlayback;

	/* Save tag information locally */
	FoundIt = FALSE;

	for (Count = 0; (!FoundIt) && (Count < cNumSimulXconn); Count++)
	{
		if ((gVcrTagData[Count].InUse) && 
			(gVcrTagData[Count].TagType == eTagTypePlayback))
		{
			*pXconn = gVcrTagData[Count].Xconn;
			FoundIt = TRUE;
		}
	}

	return (FoundIt);
}


/****************************************************************************
	This should only get fired if the no data ever gets decoded
	which can happen if the clip is very small.
****************************************************************************/

void BCMVcrTimerExpired(uint32_t Bitmap)
{
	USHORT		Idx;
	XCONNECTION	Xconn;
	BERR_Code	RetCode;

	BDBG_MSG(("BCMVcrTimerExpired Bitmap = 0x%08x", Bitmap));

	/* Stop all timers and data monitoring */
	RetCode = baltimer_DisableTimer(hDecoderTimer);
	RetCode = baltimer_DisableTimer(hBofEofTimer);
	
	balxvd_monitor_decoder_stopped_state(false);
	balxvd_monitor_decoder_active_state(false);

	/* Find which event this occured for */
	if (BCMVcrFindPlaybackXconn(&Xconn))
	{
		if (FindIdxForXconn(Xconn, &Idx))
		{
			if (gVcrTagData[Idx].EventDetected == eEventTypeBof)
			{
				BCMVcrSendBOFEvent(Xconn);
			}
			else
			if (gVcrTagData[Idx].EventDetected == eEventTypeEof)
			{
				BCMVcrSendEOFEvent(Xconn);
			}
			else
			{
				BDBG_ERR(("No event type found for Xconn %p", Xconn));
			}
		}
		else
		{
			BDBG_ERR(("Unable to find Idx for xconnection %p", Xconn));

		}
	}
	else
	{
		BDBG_ERR(("Unable to find playback xconnection"));
	}	
}

/****************************************************************************
	This should only get fired if the no data ever gets decoded
	which can happen if the clip is very small.
****************************************************************************/

void BCMVcrDecodeStartTimerExpired()
{
	USHORT	Idx;
	XCONNECTION	Xconn;

	BDBG_MSG(("BCMVcr_DecodeStart_TimerUp_isr"));

	/* Stop other timer */
	

	if (BCMVcrFindPlaybackXconn(&Xconn))
	{
		if (FindIdxForXconn(Xconn, &Idx))
		{
			if (gVcrTagData[Idx].EventDetected == eEventTypeBof)
			{
				BCMVcrSendBOFEvent(Xconn);
			}
			else
			if (gVcrTagData[Idx].EventDetected == eEventTypeEof)
			{
				BCMVcrSendEOFEvent(Xconn);
			}
			else
			{
				BDBG_ERR(("No event type found for Xconn %p", Xconn));
			}
		}
		else
		{
			BDBG_ERR(("Unable to find Idx for xconnection %p", Xconn));

		}
	}
	else
	{
		BDBG_ERR(("Unable to find playback xconnection"));
	}	
}

/****************************************************************************

****************************************************************************/

void BCMVcrInit_priv()
{
	XHddLowConfiguration	sConfiguration;
	uint32_t				Count;	
	BERR_Code				RetCode;

//	BDBG_SetModuleLevel("hx_vcr_priv", BDBG_eTrace);	
//	BDBG_SetModuleLevel("brcmrasp_ldi", BDBG_eMsg);
//	BDBG_SetModuleLevel("xhddlow", BDBG_eTrace);
//	BDBG_SetModuleLevel("BICM", BDBG_eMsg);
//	BDBG_SetModuleLevel("BICM_CLI_MAIN", BDBG_eMsg);
///	BDBG_SetModuleLevel("BHSM", BDBG_eTrace);
//	BDBG_SetModuleLevel("brcm_pvr_play_xtv", BDBG_eTrace);
//	BDBG_SetModuleLevel("hx_vcr", BDBG_eTrace);
//	BDBG_SetModuleLevel("hx_vcr_priv", BDBG_eTrace);
//	BDBG_SetModuleLevel("brcm_pvr_record_magnum", BDBG_eWrn);
//	BDBG_SetModuleLevel("brcm_av_trick_mode_config_utils_magnum", BDBG_eTrace);
//	BDBG_SetModuleLevel("balvcr", BDBG_eTrace);
//	BDBG_SetModuleLevel("baltask", BDBG_eTrace);
//	BDBG_SetModuleLevel("hdidemux", BDBG_eTrace);
//	BDBG_SetModuleLevel("baltransport", BDBG_eTrace);
//	BDBG_SetModuleLevel("brcm_rave_magnum", BDBG_eMsg);

//	BDBG_SetModuleLevel("BICM_CLI_SCEnable", BDBG_eTrace);

//	BDBG_SetModuleLevel("brcm_decode_magnum", BDBG_eMsg);

//	BDBG_SetModuleLevel("BICM_CLI_CAHDIEMM", BDBG_eTrace);
//	BDBG_SetModuleLevel("BICM_CLI_INFRA", BDBG_eMsg);

	/* Filter out from printing on the screen */
//	xtvmagnumndsprintffilter("NDS XMD DBG");
//	xtvmagnumndsprintffilter("NDS XH");


	for (Count = 0; Count < cNumSimulRecords; Count++)
	{
		gVcrTagData[Count].InUse = false;
		gVcrTagData[Count].TagType = eTagTypeRecord;
	}
	for (Count = 0; Count < cNumSimulPlaybacks; Count++)
	{
		gVcrTagData[cNumSimulRecords+Count].InUse = false;
		gVcrTagData[cNumSimulRecords+Count].TagType = eTagTypePlayback;
	}

	gCurrentVcrFileTag = 1;


	/* Create timer in case no pictures reach the decoder */
	hDecoderTimer = baltimer_CreateTimer(cDecodeStartMsec, true);

	if (hDecoderTimer == NULL) 
	{
		BDBG_ERR(("Failed to create Decoder start timer"));
		BDBG_ASSERT(0);
	}

	RetCode = baltimer_RegisterTimerCallback(hDecoderTimer,
		balxvd_decoder_Active_TimerUp_isr, NULL, 0);
	if (RetCode != BERR_SUCCESS) 
	{
		BDBG_ERR(("Failed to install Decoder timer callback."));
		BDBG_ASSERT(0);
	}

	/* Create timer for BofEof */
	hBofEofTimer = baltimer_CreateTimer(cEofBofTimerMsec, true);
	if (hBofEofTimer == NULL) 
	{
		BDBG_ERR(("Failed to create BofBof timer"));
		BDBG_ASSERT(0);
	}
	RetCode = baltimer_RegisterTimerCallback(hBofEofTimer,
		 balxvd_decoder_EofBof_TimerUp_isr, NULL, 0);
	if (RetCode != BERR_SUCCESS) 
	{
		BDBG_ERR(("Failed to install BofEof timer callback."));
		BDBG_ASSERT(0);
	}


	//DebugOutInit();

	/* Create handles needed by the XTV driver */
	BDBG_MSG(("Before CreateChipHandles"));
	CreateChipHandles();
	if ((CreateHSMHandle(GetBXPT())) != BERR_SUCCESS)
	{
		BDBG_ERR(("Error creating HSM"));

	}
	CreateVcrPlaybackChannel();
	
	BDBG_MSG(("After CreateHSMHandle"));

	
	BDBG_MSG(("Before XHddLowConfigure"));	
	sConfiguration.f_sata_enabled = 1/*GetSATA()*/; /* Assume SATA enabled in OTP */
	sConfiguration.ul_block_limit = GetHDDSizeGB() * 1024 * 1024 * 2; 
	sConfiguration.pv_mem_handle = GetBMEM();
 	XHddLowConfigure(&sConfiguration);
	BDBG_MSG(("After XHddLowConfigure"));	

	BDBG_MSG(("Before SetupRasp"));
    SetupRasp();
	BDBG_MSG(("After SetupRasp"));


	/*
		No need to call these
    	HarmLoadDefaults();
       	XL_TuneSet(TuneFunc);
        XL_DisplayCreateSet(DisplayCreateFunc);
        XL_DisplayDestroySet(DisplayDestroyFunc);
        XL_DisplayEndDetectorEventSet(DisplayEndDetectorEventFunc);
        XL_AudioCreateSet(AudioCreateFunc);
        XL_AudioDestroySet(AudioDestroyFunc);


	*/

	/* ICAM needs platform specific functions */
	/* Currently use the default - which means set these to NULL */
	/*pfSimpleIcamPlatformSetup = pfSimpleIcamPlatformSetVccLevel = NULL;*/

	BDBG_MSG(("Before simpleharm_setup_xtv_pid"));	
  	simpleharm_setup_xtv_pid();
	BDBG_MSG(("After simpleharm_setup_xtv_pid"));	

	BDBG_MSG(("Before BICM_CLI"));		
    BICM_CLI_SetPlatFuncs(NULL, NULL);
	BDBG_MSG(("After BICM_CLI"));		

	BKNI_Printf("Calling BICM_CLI_main");
	BICM_CLI_main((void *)NULL);

	BCMVcrCreateDecoderLocks();
	 

	InitXtvPlayRecordDrivers();

	/* Let core know about out the trick mode speeds we support */
	CORESetPlaySpeedLimitsXt(-30000, 30000, 500);


}


/****************************************************************************

****************************************************************************/

BERR_Code BCMVcr_OpenRecordXt(XCONNECTION xconnection,
                           UBYTE *path,
                           FILE_OPEN_MODE mode,
                           TAG *tag_p)
{
	DEVICE_NO 	DemuxNumber;
	XL_PID		PidList[cPidsPerXconn];
	USHORT		NumPids;
	USHORT		Count;
	BOOLEAN		IsAppend;
	BERR_Code	RetCode;
	ULONG		TunerNum;

	RetCode = BERR_SUCCESS;

	for (Count = 0; Count < cPidsPerXconn; Count++)
		BKNI_Memset(&PidList[Count], 0, sizeof(XL_PID));
	
	NumPids = 0;
		
	if (BCMDemuxGetDeviceNo(xconnection, &DemuxNumber) != OK)
	{
		BDBG_ERR(("Error getting device number for xoconnection %lu",
				  xconnection));
		return BERR_INVALID_PARAMETER;
	}

#if 0

	if (!BCMDemuxGetVideoPid(xconnection, &Count, &DemuxPids[0]))
	{
		BDBG_MSG(("Unable to get video Pid for xconnection = %08x", xconnection));
	}
	else
	{
		/* Save video Pid */
		PidList[NumPids].pidType = XL_PID_TYPE_VIDEO;
		PidList[NumPids].pid = DemuxPids[0].Pid;
		NumPids++;
	}

	if (!BCMDemuxGetAudioPid(xconnection, &Count, &DemuxPids[0]))
	{
		BDBG_MSG(("Unable to get audio Pid for xconnection = %08x", xconnection));
	}
	else
	{
		/* Save audio Pid */
		PidList[NumPids].pidType = XL_PID_TYPE_AUDIO;
		PidList[NumPids].pid = DemuxPids[0].Pid;
		NumPids++;
	}

	if (!BCMDemuxGetPCRPid(xconnection, &PcrPid, &PcrPidCh))
	{
		BDBG_MSG(("Unable to get PCR Pid for xconnection = %08x", xconnection));
	}
	else
	{
		/* Save PCR Pid */
		PidList[NumPids].pidType = XL_PID_TYPE_PCR;
		PidList[NumPids].pid = PcrPid;
		NumPids++;
	}
#endif

	/* Fill in file open mode */
	if(mode ==  FILE_LINEAR_APPEND )
    {
		IsAppend = TRUE;
    }
    else
    {
		IsAppend = FALSE;
    }

	if (BCMDemuxGetTunerFromDemux(DemuxNumber, &TunerNum) != OK)
	{
		BDBG_ERR(("Error getting tuner number for demux %lu",
				  DemuxNumber));
		return BERR_INVALID_PARAMETER;
	}

	if ((balvcr_RecordOpen(xconnection, TunerNum,
		path, (XULONG *) tag_p, DemuxNumber, NumPids, PidList, IsAppend)) != XL_OK)
	{
		BDBG_ERR(("Unable to open record for file %s", path));			
		return BERR_INVALID_PARAMETER;
	}
	
	/* Add Mutex protestion */

	BDBG_MSG(("Assign tag %lu to Xconnection %lu", gCurrentVcrFileTag,
			  xconnection));
	*tag_p = (TAG) gCurrentVcrFileTag;

	/* Save tag information locally */
	if (!AssignTagForXconnection(eTagTypeRecord, xconnection))
	{
		BDBG_ERR(("Failed to find a record data index to use.")); 
		return BERR_INVALID_PARAMETER;
	}

	return RetCode;
}


/****************************************************************************

****************************************************************************/
BERR_Code BCMVcr_StartRecordXt(TAG handle)
{
	BERR_Code	RetCode;
	BOOLEAN		FoundIt;
	XCONNECTION	Xconn;
	DEVICE_NO 	DemuxNumber;
	XL_PID		PidList[cPidsPerXconn];
	USHORT		NumPids;
	USHORT		Count;
	tDemuxPidStruct	DemuxPids[cMaxPids];
	USHORT		Idx;
	USHORT		PcrPid;
	ULONG		PcrPidCh;
	
	RetCode = BERR_SUCCESS;
	FoundIt = FALSE;

	NumPids = 0;
	for (Count = 0; Count < cPidsPerXconn; Count++)
		BKNI_Memset(&PidList[Count], 0, sizeof(XL_PID));

	/* Check if this is in the record handles */
	if (!FindXconnFromTag(handle, eTagTypeRecord, &Xconn))
	{
		BDBG_ERR(("Unable to find record for Tag %lu", handle));
		RetCode =  BERR_INVALID_PARAMETER;
	}
	else
	{
		if (BCMDemuxGetDeviceNo(Xconn, &DemuxNumber) != OK)
		{
			BDBG_ERR(("Error getting device number for xoconnection %lu",
				  Xconn));
			return BERR_INVALID_PARAMETER;
		}

		if (!BCMDemuxGetVideoPid(Xconn, &Count, &DemuxPids[0]))
		{
			BDBG_ERR(("Unable to get video Pid for xconnection = %08x", Xconn));
			return BERR_INVALID_PARAMETER;
		}
		else
		{
			for (Idx = 0; Idx < Count; Idx++)
			{
				/* Set the video Pid */
				if (balvcr_RecordPidSet(Xconn, DemuxPids[Idx].Pid, 0, XL_PID_TYPE_VIDEO) != XL_OK)
				{
					BDBG_ERR(("Error setting video Pid %d for xconnection = %08x", 
						DemuxPids[Idx].Pid, Xconn));
					return BERR_INVALID_PARAMETER;
				}
			}
		}
		if (!BCMDemuxGetAudioPid(Xconn, &Count, &DemuxPids[0]))
		{
			BDBG_ERR(("Unable to get audio Pid for xconnection = %08x", Xconn));
			return BERR_INVALID_PARAMETER;
		}
		else
		{
			for (Idx = 0; Idx < Count; Idx++)
			{
				/* Set the audio Pid */
				if (balvcr_RecordPidSet(Xconn, DemuxPids[Idx].Pid, 0, XL_PID_TYPE_AUDIO) != XL_OK)
				{
					BDBG_ERR(("Error setting video Pid %d for xconnection = %08x", 
						DemuxPids[Idx].Pid, Xconn));
					return BERR_INVALID_PARAMETER;
				}
			}
		}

		if (!BCMDemuxGetPCRPid(Xconn, &PcrPid, &PcrPidCh))
		{
			BDBG_ERR(("Unable to get PCR Pid for xconnection = %08x", Xconn));
			return BERR_INVALID_PARAMETER;
		}
		else
		{
			/* Set the PCR Pid */
			if (balvcr_RecordPidSet(Xconn, PcrPid, 0, XL_PID_TYPE_PCR) != XL_OK)
			{
				BDBG_ERR(("Error setting PCR Pid %d for xconnection = %08x", PcrPid, Xconn));
				return BERR_INVALID_PARAMETER;
			}
		}

		if (balvcr_RecordStart(Xconn) != XL_OK)
		{
			BDBG_ERR(("Unable to start record for tag %lu", handle));			
			RetCode = BERR_INVALID_PARAMETER;
		}
	}

	return(RetCode);
}


/****************************************************************************

****************************************************************************/
BERR_Code BCMVcr_StopRecordXt(TAG handle)
{
	BERR_Code	RetCode;
	XCONNECTION	Xconn;

	RetCode = BERR_SUCCESS;


	/* Check if this is in the record handles */
	if (!FindXconnFromTag(handle, eTagTypeRecord, &Xconn))
	{
		BDBG_ERR(("Unable to find record for Tag %lu", handle));
		RetCode =  BERR_INVALID_PARAMETER;
	}
	else
	{
		if (balvcr_RecordStop(Xconn) != XL_OK)
		{
			BDBG_ERR(("Unable to stop record for tag %lu", handle));			
			return BERR_INVALID_PARAMETER;
		}	
	}

	return(RetCode);
}


/****************************************************************************

****************************************************************************/
BERR_Code BCMVcr_SetPlaySpeedXt(TAG handle, LONG speed)
{
	BERR_Code	RetCode;
	XCONNECTION	Xconn;

	RetCode = BERR_SUCCESS;

	/* Check if this is in the playback handles */
	if (!FindXconnFromTag(handle, eTagTypePlayback, &Xconn))
	{
		BDBG_ERR(("Unable to find record for Tag %lu", handle));
		return BERR_INVALID_PARAMETER;
	}

	if (balvcr_PlaySetSpeed(Xconn, speed) != XL_OK)
	{
		BDBG_ERR(("Unable to stop record for tag %lu", handle));			
		return BERR_INVALID_PARAMETER;
	}

	return(RetCode);
}

/****************************************************************************

****************************************************************************/
BERR_Code BCMVcr_SetPlayPositionXt(TAG handle, OFFSET_TYPE offset_type, LONG offset)
{
	BERR_Code		RetCode;
	XL_SEEK_MODE	SeekMode;
	XCONNECTION		Xconn;

	RetCode = BERR_SUCCESS;


	/* Check if this is in the playback handles */
	if (!FindXconnFromTag(handle, eTagTypePlayback, &Xconn))
	{
		BDBG_ERR(("Unable to find record for Tag %lu", handle));
		return BERR_INVALID_PARAMETER;
	}

	if (offset_type == FILE_START)
		SeekMode = XL_SEEK_START;
	else
	if (offset_type == FILE_CURRENT)
		SeekMode = XL_SEEK_CURRENT;
	else
	if (offset_type == FILE_END)
		SeekMode = XL_SEEK_END;	
	else
	{
		BDBG_ERR(("Invalid offset_type %d", offset_type));			
		return BERR_INVALID_PARAMETER;		
	}

	if (balvcr_PlaySetPosition(Xconn, offset, SeekMode) != XL_OK)
	{
		BDBG_ERR(("Unable to set play position for tag %lu", handle));			
		return BERR_INVALID_PARAMETER;
	}

	return(RetCode);	
}


/****************************************************************************

****************************************************************************/
BERR_Code BCMVcr_OpenPlayXt(XCONNECTION xconnection, UBYTE *path, TAG *tag_p)
{
	DEVICE_NO 	DemuxNumber;
	XL_PID		PidList[cPidsPerXconn];
	USHORT		NumPids;
	USHORT		Count;
	BERR_Code	RetCode;

	RetCode = BERR_SUCCESS;

	for (Count = 0; Count < cPidsPerXconn; Count++)
		BKNI_Memset(&PidList[Count], 0, sizeof(XL_PID));
	
	NumPids = 0;

	if (BCMVCRGetPlaybackDemux(&DemuxNumber) != OK)
	{
		BDBG_ERR(("Error getting device number for xconnection %lu",
				  xconnection));
		return BERR_INVALID_PARAMETER;
	}
	BDBG_MSG(("Using DemuxNumber = %d", DemuxNumber));

#if 0
	if (!BCMDemuxGetVideoPid(xconnection, &Count, &DemuxPids[0]))
	{
		BDBG_ERR(("Unable to get video Pid for xconnection = %08x", xconnection));
		return BERR_INVALID_PARAMETER;
	}
	else
	{
		/* Save video Pid */
		PidList[NumPids].pidType = XL_PID_TYPE_VIDEO;
		PidList[NumPids].pid = DemuxPids[0].Pid;
		NumPids++;
	}

	if (!BCMDemuxGetAudioPid(xconnection, &Count, &DemuxPids[0]))
	{
		BDBG_ERR(("Unable to get audio Pid for xconnection = %08x", xconnection));
		return BERR_INVALID_PARAMETER;
	}
	else
	{
		/* Save video Pid */
		PidList[NumPids].pidType = XL_PID_TYPE_AUDIO;
		PidList[NumPids].pid = DemuxPids[0].Pid;
		NumPids++;
	}

	if (!BCMDemuxGetPCRPid(xconnection, &PcrPid, &PcrPidCh))
	{
		BDBG_ERR(("Unable to get PCR Pid for xconnection = %08x", xconnection));
		return BERR_INVALID_PARAMETER;
	}
	else
	{
		/* Save PCR Pid */
		PidList[NumPids].pidType = XL_PID_TYPE_PCR;
		PidList[NumPids].pid = PcrPid;
		NumPids++;
	}


	for (Count = 0; Count < NumPids; Count++)
	{
		BDBG_MSG(("PID = %d Type = %d",PidList[Count].pid, PidList[Count].pidType));
	}

	BDBG_MSG(("xconnection = %d path = %s DemuxNumber = %d", 
			  xconnection, path, DemuxNumber));
#endif

	if ((balvcr_PlayOpen(xconnection, path, (XULONG *) tag_p, 0/*decoder*/, DemuxNumber, NumPids, 
		PidList)) != XL_OK)
	{
		BDBG_ERR(("Unable to open play for file %s", path));			
		return BERR_INVALID_PARAMETER;
	}

	/* TO DO _Add Mutex protection */
	BDBG_MSG(("Assign tag %lu to Xconnection %lu", gCurrentVcrFileTag,
			  xconnection));
	*tag_p = (TAG) gCurrentVcrFileTag;

	/* Save tag information locally */
	if (!AssignTagForXconnection(eTagTypePlayback, xconnection))
	{
		BDBG_ERR(("Failed to find a playback data index to use.")); 
		return BERR_INVALID_PARAMETER;
	}

	return RetCode;	

}


/****************************************************************************

****************************************************************************/
BERR_Code BCMVcr_StartPlayXt(TAG handle)
{
	BERR_Code	RetCode;
	XCONNECTION	Xconn;
	tDemuxPidStruct	DemuxPids[cMaxPids];
	USHORT		Count;
	USHORT		Idx;
	USHORT		PcrPid;
	ULONG		PcrPidCh;

	RetCode = BERR_SUCCESS;

	/* Check if this is in the playback handles */
	if (!FindXconnFromTag(handle, eTagTypePlayback, &Xconn))
	{
		BDBG_ERR(("Unable to find record for Tag %lu", handle));
		RetCode =  BERR_INVALID_PARAMETER;
	}
	else
	{
		if (!BCMDemuxGetVideoPid(Xconn, &Count, &DemuxPids[0]))
		{
			BDBG_ERR(("Unable to get video Pid for xconnection = %08x", Xconn));
			return BERR_INVALID_PARAMETER;
		}
		else
		{
			for (Idx = 0; Idx < Count; Idx++)
			{
				/* Set the video Pid */
				if (balvcr_PlayPidSet(Xconn, DemuxPids[Idx].Pid, 0, XL_PID_TYPE_VIDEO) != XL_OK)
				{
					BDBG_ERR(("Error setting video Pid %d for xconnection = %08x", DemuxPids[Idx].Pid, 
						Xconn));
					return BERR_INVALID_PARAMETER;
				}
			}
		}
		if (!BCMDemuxGetAudioPid(Xconn, &Count, &DemuxPids[0]))
		{
			BDBG_ERR(("Unable to get audio Pid for xconnection = %08x", Xconn));
			return BERR_INVALID_PARAMETER;
		}
		else
		{
			for (Idx = 0; Idx < Count; Idx++)
			{
				/* Set the audio Pid */
				if (balvcr_PlayPidSet(Xconn, DemuxPids[Idx].Pid, 0, XL_PID_TYPE_AUDIO) != XL_OK)
				{
					BDBG_ERR(("Error setting video Pid %d for xconnection = %08x", DemuxPids[Idx].Pid, 
						Xconn));
					return BERR_INVALID_PARAMETER;
				}
			}
		}

		if (!BCMDemuxGetPCRPid(Xconn, &PcrPid, &PcrPidCh))
		{
			BDBG_ERR(("Unable to get PCR Pid for xconnection = %08x", Xconn));
			return BERR_INVALID_PARAMETER;
		}
		else
		{
			/* Set the PCR Pid */
			if (balvcr_PlayPidSet(Xconn, PcrPid, 0, XL_PID_TYPE_PCR) != XL_OK)
			{
				BDBG_ERR(("Error setting PCR Pid %d for xconnection = %08x", PcrPid, Xconn));
				return BERR_INVALID_PARAMETER;
			}
		}

		/* Stop all timers and data monitoring. None
		should be happening but stop it anyway */
		RetCode = baltimer_DisableTimer(hDecoderTimer);
		RetCode = baltimer_DisableTimer(hBofEofTimer);
	
		balxvd_monitor_decoder_stopped_state(false);
		balxvd_monitor_decoder_active_state(false);

		if (balvcr_PlayStart(Xconn) != XL_OK)
		{
			BDBG_ERR(("Playback for tag %lu failed", handle));			
			return BERR_INVALID_PARAMETER;
		}
}

	return(RetCode);
}

/****************************************************************************

****************************************************************************/
BERR_Code BCMVcr_StopPlayXt(TAG handle)
{
	BERR_Code	RetCode;
	XCONNECTION	Xconn;

	RetCode = BERR_SUCCESS;

	/* Check if this is in the record handles */
	if (!FindXconnFromTag(handle, eTagTypePlayback, &Xconn))
	{
		BDBG_ERR(("Unable to find record for Tag %lu", handle));
		return  BERR_INVALID_PARAMETER;
	}

	if (balvcr_PlayStop(Xconn) != XL_OK)
	{
		BDBG_ERR(("Playback for tag %lu failed", handle));			
		return BERR_INVALID_PARAMETER;
	}
	
	return(RetCode);

}
/****************************************************************************

****************************************************************************/
BERR_Code BCMVcr_CloseFileXt(TAG handle)
{
	BERR_Code	RetCode;
	XCONNECTION	Xconn;

	RetCode = BERR_SUCCESS;

	/* 
	See if this matches the handle for either the play or
	record and close whichever one does 
	*/

	/* Check if this is in the record or playback handles */
	if (FindXconnFromTag(handle, eTagTypeRecord, &Xconn))
	{
		BDBG_MSG(("Tag %lu matches the record tag and xconn %lu",
				  handle, Xconn));

		/* Matches the record file tag. Close it */	
		if (balvcr_RecordClose(Xconn )  != XL_OK)
		{
			BDBG_MSG(("balvcr_RecordClose failed for xconn %lu", Xconn));
		}
		else
		{
			if (!ClearTagForXconnection(eTagTypeRecord, Xconn))
			{
				BDBG_ERR(("Unable to find record for Tag %lu", handle));
				return BERR_INVALID_PARAMETER;
			}
		}
	}
	else
	if (FindXconnFromTag(handle, eTagTypePlayback, &Xconn))
	{
		BDBG_MSG(("Tag %lu matches the playback tag and xconn %lu",
				  handle, Xconn));
		/* Matches the playback file tag. Close it */	
		if (balvcr_PlayClose(Xconn )  != XL_OK)
		{
			BDBG_MSG(("balvcr_PlayClose for xconn %lu", Xconn));
		}
		else
		{
			if (!ClearTagForXconnection(eTagTypePlayback, Xconn))
			{
				BDBG_ERR(("Unable to find record for Tag %lu", handle));
				return BERR_INVALID_PARAMETER;
			}
		}
	}
	else
	{
		BDBG_ERR(("No match found for TAG %lu", handle));
		RetCode = BERR_UNKNOWN;
	}
	return(RetCode);
}

/****************************************************************************

****************************************************************************/

BERR_Code BCMVcr_GetFileDurationXt(TAG handle, ULONG *offset_p)
{
	BERR_Code	RetCode;
	ULONG		FileDurationMsec;
	XCONNECTION	Xconn;

	BDBG_ENTER(BCMVcr_GetFileDurationXt);
	RetCode = BERR_SUCCESS;

	if (!FindXconnFromTag(handle, eTagTypePlayback, &Xconn))
	{
		BDBG_ERR(("Unable to find record for Tag %lu", handle));
		return BERR_INVALID_PARAMETER;
	}

	if (balvcr_PlayGetPosition(Xconn, XL_SEEK_END, &FileDurationMsec) != XL_OK)
	{
		BDBG_ERR(("Unable to get play position for file TAG %lu", handle));
		*offset_p = 0;
		RetCode = BERR_INVALID_PARAMETER;
	}
	else
	{
		*offset_p = FileDurationMsec;
		BDBG_ERR(("Play position  for file TAG %lu = %lu", *offset_p));
	}
	BDBG_LEAVE(BCMVcr_GetFileDurationXt);
	return(RetCode);
}

/****************************************************************************

****************************************************************************/

BERR_Code BCMVcr_GetPlayPositionXt(TAG handle, ULONG *offset_p)
{
	BERR_Code	RetCode;
	XCONNECTION	Xconn;

	BDBG_ENTER(BCMVcr_GetPlayPositionXt);
	RetCode = BERR_SUCCESS;

	/* Check if this is in the playback handles */
	if (!FindXconnFromTag(handle, eTagTypePlayback, &Xconn))
	{
		BDBG_ERR(("Unable to find record for Tag %lu", handle));
		return BERR_INVALID_PARAMETER;
	}

	if (balvcr_PlayGetPosition(Xconn, XL_SEEK_CURRENT, offset_p) != XL_OK)
	{
		BDBG_ERR(("Unable to get play position for file TAG %lu", handle));
		*offset_p = 0;
		RetCode = BERR_INVALID_PARAMETER;
	}
	else
	{
		BDBG_ERR(("Play position  for file TAG %lu = %lu", *offset_p));
	}
	BDBG_LEAVE(BCMVcr_GetPlayPositionXt);
	return(RetCode);

}


/****************************************************************************

****************************************************************************/

void BCMEndOfDiskFile(XCONNECTION Xconn)
{
	USHORT	Idx;
	BERR_Code	RetCode;

	BDBG_MSG(("BCMEndOfDiskFile : Eof for Xconn 0x%08x received", Xconn));

	EofBofXconn = Xconn;

	if (FindIdxForXconn(Xconn, &Idx))
	{
		gVcrTagData[Idx].EventDetected = eEventTypeEof;

		/* 
		Start the decoder data timer 
		*/
		RetCode = baltimer_EnableTimer(hDecoderTimer);

		/* Start monitoring the decoder */
		balxvd_monitor_decoder_active_state(true);
		balxvd_monitor_decoder_stopped_state(true);
	}
	else
	{
		BDBG_ERR(("Unable to find Idx for xconnection %p", Xconn));

	}	
}



/****************************************************************************

****************************************************************************/

void BCMBeginOfDiskFile(XCONNECTION Xconn)
{
	USHORT	Idx;
	BERR_Code	RetCode;

	BDBG_MSG(("BCMBeginOfDiskFile : Bof for Xconn 0x%08x received", Xconn));

	EofBofXconn = Xconn;

	if (FindIdxForXconn(Xconn, &Idx))
	{
		gVcrTagData[Idx].EventDetected = eEventTypeBof;

		/* 
		Start the decoder data timer 
		*/
		RetCode = baltimer_EnableTimer(hDecoderTimer);

		/* Start monitoring the decoder */
		balxvd_monitor_decoder_active_state(true);
		balxvd_monitor_decoder_stopped_state(true);
	}
	else
	{
		BDBG_ERR(("Unable to find Idx for xconnection %p", Xconn));

	}	
}



/****************************************************************************

Send the beginning of file event to CORE 

****************************************************************************/

void BCMVcrSendBOFEvent(XCONNECTION Xconn)
{
	HDI_PL_FILE_ERROR_XT	FileEvent;

	BKNI_Memset(&FileEvent, 0, sizeof(FileEvent));
	FileEvent.xconnection = Xconn;
	FileEvent.error = FILE_START_OF_FILE;
	
	BDBG_ERR(("Send BOF event to CORE for Xconn 0x%08x", Xconn));

  	OSQPostToCore(HDI_EV_FILE_ERROR_XT, (void*)&FileEvent,
		sizeof (FileEvent));

}




/****************************************************************************

****************************************************************************/

void BCMVcrSendEOFEvent(XCONNECTION Xconn)
{
	HDI_PL_FILE_ERROR_XT	FileEvent;

	BKNI_Memset(&FileEvent, 0, sizeof(FileEvent));
	FileEvent.xconnection = Xconn;
	FileEvent.error = FILE_EOF;
	
	BDBG_ERR(("Send EOF event to CORE for Xconn 0x%08x", Xconn));

  	OSQPostToCore(HDI_EV_FILE_ERROR_XT, (void*)&FileEvent,
		sizeof (FileEvent));

}



/****************************************************************************

****************************************************************************/

BrcmLock_State_ht * BCMVcrGetVideoDecoderLock()
{

	return &HVideoDecoderLockState;

}


/****************************************************************************

****************************************************************************/

BrcmLock_State_ht * BCMVcrGetAudioDecoderLock()
{

	return &HAudioDecoderLockState;

}


/****************************************************************************

****************************************************************************/

void BCMVcrCreateDecoderLocks
(
)
{
	BKNI_MutexHandle	hMutex;

	hMutex = balxvd_GetVideoDecoderLockHandle();

	EVideoDecoderLockState = BrcmLock_Create_OS_Magnum((BrcmLock_State_ht *) &HVideoDecoderLockState, 
		(BKNI_MutexHandle) hMutex) ;
 	if (EVideoDecoderLockState != BrcmLock_Status_eOK)
	{
		BDBG_ERR(("Error creating video lock."));
	}

	hMutex = hdiaudio_getMutexHandle();

	EAudioDecoderLockState = BrcmLock_Create_OS_Magnum((BrcmLock_State_ht *) &HAudioDecoderLockState, 
		(BKNI_MutexHandle) hMutex) ;
 	if (EAudioDecoderLockState != BrcmLock_Status_eOK)
	{
		BDBG_ERR(("&&&&&&&&&& Error creating audio lock."));
	}
}


/****************************************************************************

****************************************************************************/

BERR_Code BCMVcr_SavePmtData
(
	XCONNECTION 	xconnection, 
	USHORT 			data_length, 
	UBYTE 			*pPmtData
)
{
	BERR_Code	RetCode;
	
	RetCode = BERR_SUCCESS;	

	if (balvcr_SavePmtData(xconnection, data_length, pPmtData) != XL_OK)
	{
		RetCode = BERR_INVALID_PARAMETER;

	}

	return RetCode;
}


#if 0

/****************************************************************************

****************************************************************************/

BOOLEAN BCMVcrIsPlaybackInProgress()
{

	BOOLEAN		FoundIt;
	USHORT		Count;
	eTagType 	TagType;

	TagType = eTagTypePlayback;

	/* Save tag information locally */
	FoundIt = FALSE;

	for (Count = 0; (!FoundIt) && (Count < cNumSimulXconn); Count++)
	{
		if ((gVcrTagData[Count].InUse) && 
			(gVcrTagData[Count].TagType == TagType))
		{
			FoundIt = TRUE;
		}
	}

	return (FoundIt);
}
#endif
