/****************************************************************************
 *     Copyright (c) 1998-2012, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: hdici.c $
 * $brcm_Revision: 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_97358_NDS_HDI4_M3.1/10 $
 * $brcm_Date: 3/23/12 2:06a $
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/ci/hdici.c $
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_97358_NDS_HDI4_M3.1/10   3/23/12 2:06a ksk
 * CSP513984: Added BCMCI_P_CardDetect_Timer_Callback.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/97358_NDS_HDI4_M3.1_Int/sureshkn_97358_NDS_HDI4_M3.1/1   2/6/12 5:56p sureshkn
 * CSP494266: Disable CI related code if NEXUS_HAS_DVB_CI is not defined.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_97358_NDS_HDI4_M3.1/8   11/24/11 2:46p ksk
 * CSP475727: Move Ebi chipselect to bspcfg
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_97358_NDS_HDI4_M3.1/7   11/22/11 11:29p ksk
 * CSP475727: Moving value of DvbCiOpenSettings into bspcfg.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_97358_NDS_HDI4_M3.1/6   10/21/11 7:56p ksk
 * CSP466592: Supported alternative pinmux setting
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_97358_NDS_HDI4_M3.1/5   10/19/11 10:46p ksk
 * CSP461824: Moved NEXUS_Gpio_Open to NEXUS_Gpio_OpenAux
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_97358_NDS_HDI4_M3.1/4   10/15/11 2:42a ksk
 * CSP463699: comment out debug msg
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_97358_NDS_HDI4_M3.1/3   10/13/11 4:47p ksk
 * CSP463699: Check DvbCi optional feature.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_97358_NDS_HDI4_M3.1/2   10/4/11 12:42p ksk
 * CSP460584: Add debug log
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_97358_NDS_HDI4_M3.1/1   9/30/11 12:05a ksk
 * CSP460584: Enable DVB-CI.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_local/5   9/7/09 1:36a ksk
 * CSP255492: To add CORE functions to hidci.c
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_local/4   7/10/09 5:08a ksk
 * CSP240381: Reomve  callback in Card dection.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/M3_NDS_HDI4/1   7/1/09 8:45a agadre
 * CSP240381: Add a callback which is caled when a card is inserted/routed
 * or when a card is removed/unrouted.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/9   6/23/09 11:24a cnovak
 * CSP238379: Detab
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/8   6/23/09 11:16a cnovak
 * CSP238379: Move driver initialization from HDICiInit to BCMCI_Init.
 * HDICiInit is called too early to do the real initialization. Early
 * init is now used to inform the CORE about the CI configuration.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_local/1   6/21/09 11:46p ksk
 * CSP235370: To match up with nexux DVB-CI.
 * 1.To  Support EXT_IRQ
 * 2. To Select PPKT
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/6   4/29/09 3:55p cnovak
 * CSP226228: Move towards a standard naming convention for our functions.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_client/3   3/30/09 4:07a ksk
 * CSP196178: Add NEXUS_DvbCi_Reset() to HDICiInit()
 * because HDICI_P_CardDetect_Callback() is valid after calling reset
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_client/2   3/25/09 5:05a ksk
 * CSP196178: To move boardspecifis into bspcfg
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_client/1   3/22/09 10:47p ksk
 * CSP196178: To port hdici to nexus
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/2   9/19/08 1:04p cnovak
 * CSP174702: Comment out the task for now.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/1   8/15/08 11:05a cnovak
 * CSP174702: int.h replaces int1_api.h
 * 
 * cnovak_97454_NDS_HDI4/5   2/12/08 5:41p cnovak
 * CSP140995: Replace most prints with BDBG macros.
 * 
 * cnovak_97454_NDS_HDI4/4   2/1/08 11:00a cnovak
 * CSP140995: Rework some of the debug messages.
 * 
 * cnovak_97454_NDS_HDI4/3   1/31/08 5:38p cnovak
 * CSP140995: Rewrite the hdici driver. Check-point.
 * 
 * cnovak_97454_NDS_HDI4/2   9/27/07 2:45p cnovak
 * CSP115844: Stub CI functions for now.
 * 
 * cnovak_97454_NDS_HDI4/1   9/26/07 2:18p cnovak
 * CSP115844:
 * 
 ***************************************************************************/

#include "type.h"
#include "hditype.h"
#include "hdicicam.h"

#include "bstd.h"
#include "bkni.h"
#include "bint.h"

#include "hdidemux_impl.h"
#include "hdici_impl.h"

#include "nexus_platform_features.h"
#include "nexus_dvb_ci.h"
#include "nexus_gpio.h"
#include "priv/nexus_core.h"

#include "ntimer.h"
#include "bspcfg.h"
#include "pinmux.h"

BDBG_MODULE(hdici);

/****************************************************************************
    Defines and Constants
****************************************************************************/

/****************************************************************************
    Structures 
****************************************************************************/
typedef struct {
    NEXUS_DvbCiHandle   hCiDevice;
    BOOLEAN             Inserted;
    BOOLEAN             bRouted;
    DEVICE_NO           uRoutedTuner;
    UBYTE               uNumTunerDevices;
    const DEVICE_NO *   aTunerDevices;
} HDICI_SlotConfig;

typedef struct {
    UBYTE               uMaxNumSlot;
    HDICI_SlotConfig    astSlotConfig[BSPCFG_NUM_CISLOT];
    CI_OPERATING_MODE   eCiOperatingMode;
	/*Customer might need to add params for his own DVB-CI stack*/
} HDICI_Context;


static HDICI_Context gCiContext;

/****************************************************************************
    Static Function Prototypes
****************************************************************************/
static void 
BCMCI_P_GetOpensettings(NEXUS_DvbCiOpenSettings *ciOpenSettings);

static void 
BCMCI_P_CardDetect_Callback( void *context, int param );

static void 
BCMCI_P_Error_Callback( void *context, int param );
#if 0
static BERR_Code
BCMCI_P_PCMCIA_Tuples(unsigned long *cor_offset, unsigned char *cen);
#endif

/****************************************************************************
    Middleware calls HDICiInit() right after HDIInit(). This is before our
    driver init task has had a chance to run, and before Nexus is ready to 
    accept calls.
    
    We need to treat this call just like HDIInit() - basic initialization only.
    BCMCI_Init() will be called during our driver init task, allowing us to 
    complete the initialization.
****************************************************************************/
HDI_STATUS 
HDICiInit(void)
{
    int i;
    int iArraySize;
    const BSPCFG_CiConfig * ciConfig;

	BSPCFG_FEATURE_CHECK(DvbCi);
	
    BSPCFG_GetCiConfig(&ciConfig);

    iArraySize = (sizeof(ciConfig->TunerDevices) / sizeof(ciConfig->TunerDevices[0]));
    
    for (i = 0; i < iArraySize; i++) {
        /* For each CI slot ID, report the number of tuner devices which can be connected
           	to the slot and provide the associated array of tuner device numbers 
       	 */
        BDBG_WRN(("Tuners Supported on %d: %d", i, ciConfig->Tuner_num[i]));
        CORECiSlotCapabilites(i, ciConfig->Tuner_num[i], (DEVICE_NO *)ciConfig->TunerDevices[i]);
    }      
    

    return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
BCMCI_Init(void)
{
    int i;
    const BSPCFG_CiConfig * ciConfig;
    NEXUS_Error err;    
    NEXUS_DvbCiOpenSettings ciOpenSettings;
    NEXUS_DvbCiSettings ciSettings;
    NEXUS_DvbCiStatus ciStatus;

	if((bool)BSPCFG_FEATURE_SUPPORT(DvbCi) == FALSE){
		/*Nothing to do*/
		return OK;
	}
	
	/*BDBG_SetModuleLevel("hdici", BDBG_eMsg);*/
	/*BDBG_SetModuleLevel("nexus_dvb_ci", BDBG_eMsg);*/

	/* According to the NDS spec, this function is called by the app. 
	This is the only init function that I know about which the app
	calls.*/
    BDBG_MSG(("BCMCI_Init"));

    BKNI_Memset(&gCiContext, 0x00, sizeof(gCiContext));
    /*Get board specifics*/
    BSPCFG_GetCiConfig(&ciConfig);

    /*Check array is correct*/
    gCiContext.uMaxNumSlot = (sizeof(ciConfig->TunerDevices) / sizeof(ciConfig->TunerDevices[0]));

    if (gCiContext.uMaxNumSlot > BSPCFG_NUM_CISLOT)
    {
        return BERR_TRACE(NOT_OK);
    }

    gCiContext.eCiOperatingMode = CAM_DISABLED;

    /* Initialize our routing structures */
    for (i = 0; i < gCiContext.uMaxNumSlot; i++) 
    {
        HDICI_SlotConfig * pSlotConfig;
        pSlotConfig = &gCiContext.astSlotConfig[i];

        pSlotConfig->bRouted = false;
        pSlotConfig->aTunerDevices = ciConfig->TunerDevices[i];
        pSlotConfig->uNumTunerDevices = ciConfig->Tuner_num[i];

        NEXUS_DvbCi_GetDefaultOpenSettings(&ciOpenSettings);
        /*If Cislot is more than 1, how?*/
        ciOpenSettings.deviceOffset = NEXUS_DVB_CI_MEMORY_BASE;
        /* Get pins usage*/
        BCMCI_P_GetOpensettings(&ciOpenSettings);
        pSlotConfig->hCiDevice = NEXUS_DvbCi_Open(&ciOpenSettings);

        NEXUS_DvbCi_GetSettings(pSlotConfig->hCiDevice, &ciSettings);
        /* Card insetion callback*/
        ciSettings.cardDetectCallback.callback= BCMCI_P_CardDetect_Callback;
        ciSettings.cardDetectCallback.context = pSlotConfig;
        ciSettings.cardDetectCallback.param = i;
        
        ciSettings.errorCallback.callback= BCMCI_P_Error_Callback;
        ciSettings.errorCallback.context = pSlotConfig;
        ciSettings.errorCallback.param = i;
        err =NEXUS_DvbCi_SetSettings(pSlotConfig->hCiDevice, &ciSettings);
        if(err != NEXUS_SUCCESS)
        {
            err = BERR_TRACE(err);
            return NOT_OK;
        }
        /*Need to call NEXUS_DvbCi_Reset() because BCMCI_P_CardDetect_Callback() is valid 
            after calling NEXUS_DvbCi_Reset(), if CAM is inserted*/
        NEXUS_DvbCi_GetStatus(pSlotConfig->hCiDevice, &ciStatus);
        if ( ciStatus.cardPresent )
        {
            err = NEXUS_DvbCi_Reset(pSlotConfig->hCiDevice);
            if(err != NEXUS_SUCCESS)
            {
                return BERR_TRACE(NOT_OK);
            }
        }
    }
    
    return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
HDICiSetOperatingMode(CI_OPERATING_MODE cam_mode)
{
    HDI_STATUS eStatus = OK;

	BSPCFG_FEATURE_CHECK(DvbCi);

    if ((cam_mode != CAM_ENABLED) && (cam_mode != CAM_DISABLED)) {
        return PARAMETER_ERROR;
    }

    if (cam_mode == gCiContext.eCiOperatingMode) {
        /* No change */
        return OK;
    }

    gCiContext.eCiOperatingMode = cam_mode;

	/*Customer should complete implementation with his own DVB-CI stack*/
    return eStatus;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
HDICiRouteSlot(DEVICE_NO tuner_device_id, USHORT slot_id)
{
    int i;
    HDI_STATUS status;
    HDICI_SlotConfig * pSlotConfig;
    NEXUS_Error err;

	BSPCFG_FEATURE_CHECK(DvbCi);

    if (slot_id >= gCiContext.uMaxNumSlot) {
        return BERR_TRACE(PARAMETER_ERROR);
    }

    /* Make sure this slot/tuner connection is supported */
    pSlotConfig = &gCiContext.astSlotConfig[slot_id];

    for (i = 0; i < pSlotConfig->uNumTunerDevices; i++) {
        if (tuner_device_id == pSlotConfig->aTunerDevices[i]) {
            break;
        }
    }
    if (i == pSlotConfig->uNumTunerDevices) {
        /* Didn't find it in our tuner list */
        return BERR_TRACE(PARAMETER_ERROR);
    }

    /* Put the card into I/O mode */
    err = NEXUS_DvbCi_Reset(pSlotConfig->hCiDevice);
    if (err != BERR_SUCCESS) {
        BDBG_ERR(("NEXUS_DvbCi_Reset"));
        return NOT_OK;
    }

    /* Tell our demux driver to re-route data */
    status = BCMDemuxRouteCiSlot(tuner_device_id);
    if (status != OK) {
        BDBG_ERR(("Failed to route CI"));
        return NOT_OK;
    }

    pSlotConfig->bRouted = true;
    pSlotConfig->uRoutedTuner = tuner_device_id;

	/*Customer should complete implementation with his own DVB-CI stack*/
    return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
HDICiUnRouteSlot(USHORT slot_id)
{
    HDI_STATUS status;
    HDICI_SlotConfig * pSlotConfig;

	BSPCFG_FEATURE_CHECK(DvbCi);

    if (slot_id >= gCiContext.uMaxNumSlot) {
        return BERR_TRACE(PARAMETER_ERROR);
    }

    pSlotConfig = &gCiContext.astSlotConfig[slot_id];
    if (pSlotConfig->bRouted == false) {
        /* Tuner is not routed, so we can't unroute */
        return BERR_TRACE(PARAMETER_ERROR);
    }

    status = BCMDemuxUnRouteCiSlot(pSlotConfig->uRoutedTuner);
    if (status != OK) {
        BDBG_ERR(("Failed to unroute CI"));
        return BERR_TRACE(NOT_OK);
    }

    pSlotConfig->bRouted = false;
	
	/*Customer should complete implementation with his own DVB-CI stack*/
    return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
HDICiNotifyCamPmt(UBYTE *pmt, USHORT pmt_length, USHORT slot_id)
{
	BSPCFG_FEATURE_CHECK(DvbCi);
	
	/*Customer should complete implementation with his own DVB-CI stack*/
    return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
HDICiStartDescramble(USHORT  *pid, UBYTE number_of_pids, USHORT  slot_id)
{
	BSPCFG_FEATURE_CHECK(DvbCi);
	
	/*Customer should complete implementation with his own DVB-CI stack*/
    return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
HDICiStopDescramble(USHORT slot_id)
{
	BSPCFG_FEATURE_CHECK(DvbCi);
	
	/*Customer should complete implementation with his own DVB-CI stack*/
    return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
HDICiHcRelease(USHORT slot_id)
{
	BSPCFG_FEATURE_CHECK(DvbCi);
	BSPCFG_FEATURE_CHECK(HDICiHcRelease);
	
	/*Customer should complete implementation with his own DVB-CI stack*/
    return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
HDICiNotifyMmiClosed(UBYTE mmi_id, USHORT slot_id)
{
	BSPCFG_FEATURE_CHECK(DvbCi);
	
	/*Customer should complete implementation with his own DVB-CI stack*/
    return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
HDICiNotifyUserResponse(UBYTE            mmi_id, 
                        CI_MMI_TYPE      mmi_type, 
                        CI_MMI_RESPONSE  *response,
                        USHORT           slot_id)
{
	BSPCFG_FEATURE_CHECK(DvbCi);
	
	/*Customer should complete implementation with his own DVB-CI stack*/
    return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
HDICiNotifySelect(ULONG appli_id, USHORT slot_id)
{
	BSPCFG_FEATURE_CHECK(DvbCi);
	
	/*Customer should complete implementation with his own DVB-CI stack*/
    return OK;
}

/****************************************************************************
****************************************************************************/
static void 
BCMCI_P_GetOpensettings(NEXUS_DvbCiOpenSettings *ciOpenSettings)
{
    const BSPCFG_CiConfig * ciConfig;

    BSPCFG_GetCiConfig(&ciConfig);
	ciOpenSettings->ebiChipSelect = ciConfig->ebiCS;
	ciOpenSettings->littleEndian = ciConfig->bIsEBILittleEndian;
#if NEXUS_HAS_DVB_CI    
	ciOpenSettings->tsMode= ciConfig->tsMode;
#endif
    
    /*CD1*/
    if(ciConfig->pins.cd1Gpio != BSPCFG_GPIO_NOT_USED){
		BSPCFG_Pinmux_SetAlternative(ciConfig->pins.cd1Gpio, 0);
        ciOpenSettings->cd1Pin =    NEXUS_Gpio_OpenAux(ciConfig->pins.cd1Gpio, NULL);
    }
    else if(ciConfig->pins.cd1ExtIrq != BSPCFG_GPIO_NOT_USED){
        ciOpenSettings->cd1Interrupt = ciConfig->pins.cd1ExtIrq;
    }

    /*CD2*/
    if(ciConfig->pins.cd2Gpio != BSPCFG_GPIO_NOT_USED){
		BSPCFG_Pinmux_SetAlternative(ciConfig->pins.cd2Gpio, 0);
        ciOpenSettings->cd2Pin =    NEXUS_Gpio_OpenAux(ciConfig->pins.cd2Gpio, NULL);
    }
    else if(ciConfig->pins.cd2ExtIrq != BSPCFG_GPIO_NOT_USED){
        ciOpenSettings->cd2Interrupt = ciConfig->pins.cd2ExtIrq;
    }
    
    /*READ/IRQ*/
    if(ciConfig->pins.readyGpio != BSPCFG_GPIO_NOT_USED){
		BSPCFG_Pinmux_SetAlternative(ciConfig->pins.readyGpio, 0);
        ciOpenSettings->readyPin = NEXUS_Gpio_OpenAux(ciConfig->pins.readyGpio, NULL);
    }
    else if(ciConfig->pins.readyExtIrq != BSPCFG_GPIO_NOT_USED){
        ciOpenSettings->readyInterrupt = ciConfig->pins.readyExtIrq;
    }
    /*RESET*/
    if(ciConfig->pins.reset != BSPCFG_GPIO_NOT_USED){
		BSPCFG_Pinmux_SetAlternative(ciConfig->pins.reset, 0);
		ciOpenSettings->resetPin = NEXUS_Gpio_OpenAux(ciConfig->pins.reset, NULL);
    }

    /*VCC control*/
	if(ciConfig->pins.vccEnable0 != BSPCFG_GPIO_NOT_USED){
    	BSPCFG_Pinmux_SetAlternative(ciConfig->pins.vccEnable0, 0);
	    ciOpenSettings->vccEnablePin0 =     NEXUS_Gpio_OpenAux(ciConfig->pins.vccEnable0, NULL);
	}
	if(ciConfig->pins.vccEnable1 != BSPCFG_GPIO_NOT_USED){
		BSPCFG_Pinmux_SetAlternative(ciConfig->pins.vccEnable1, 0);
	    ciOpenSettings->vccEnablePin1 =     NEXUS_Gpio_OpenAux(ciConfig->pins.vccEnable1, NULL);
	}
    ciOpenSettings->vcctristateValue =  ciConfig->values.vcctristate;
    ciOpenSettings->vcc3vValue =        ciConfig->values.vcc3v;
    ciOpenSettings->vcc5vValue =        ciConfig->values.vcc5v;


    /*VPP0 control*/
	if(ciConfig->pins.vpp0Enable0 != BSPCFG_GPIO_NOT_USED){
		BSPCFG_Pinmux_SetAlternative(ciConfig->pins.vpp0Enable0, 0);
	    ciOpenSettings->vpp0EnablePin0 =    NEXUS_Gpio_OpenAux(ciConfig->pins.vpp0Enable0, NULL);
	}
	if(ciConfig->pins.vpp0Enable1 != BSPCFG_GPIO_NOT_USED){
		BSPCFG_Pinmux_SetAlternative(ciConfig->pins.vpp0Enable1, 0);
	    ciOpenSettings->vpp0EnablePin1 =    NEXUS_Gpio_OpenAux(ciConfig->pins.vpp0Enable1, NULL);
	}
    ciOpenSettings->vpp0tristateValue = ciConfig->values.vpp0tristate;
    ciOpenSettings->vpp03vValue =   	ciConfig->values.vpp03v;
    ciOpenSettings->vpp05vValue =   	ciConfig->values.vpp05v;

    /*VPP1 control*/
    if(ciConfig->pins.vpp1Enable0 != BSPCFG_GPIO_NOT_USED){
    	BSPCFG_Pinmux_SetAlternative(ciConfig->pins.vpp1Enable0, 0);
        ciOpenSettings->vpp1EnablePin0 =    NEXUS_Gpio_OpenAux(ciConfig->pins.vpp1Enable0, NULL);
    }
	if(ciConfig->pins.vpp1Enable1 != BSPCFG_GPIO_NOT_USED){
		BSPCFG_Pinmux_SetAlternative(ciConfig->pins.vpp1Enable1, 0);
        ciOpenSettings->vpp1EnablePin1 =    NEXUS_Gpio_OpenAux(ciConfig->pins.vpp1Enable1, NULL);
	}
    ciOpenSettings->vpp1tristateValue = ciConfig->values.vpp1tristate;
    ciOpenSettings->vpp13vValue =   	ciConfig->values.vpp13v;
    ciOpenSettings->vpp15vValue =   	ciConfig->values.vpp15v;

    /*EBI bus control*/
    if(ciConfig->pins.ebiEnable != BSPCFG_GPIO_NOT_USED){
    	BSPCFG_Pinmux_SetAlternative(ciConfig->pins.ebiEnable, 0);
        ciOpenSettings->ebiEnablePin = NEXUS_Gpio_OpenAux(ciConfig->pins.ebiEnable, NULL);
        ciOpenSettings->ebiEnableValue = ciConfig->values.ebiEnable;;
    }
    
    /*VS1*/
    if(ciConfig->pins.vs1 != BSPCFG_GPIO_NOT_USED){
		BSPCFG_Pinmux_SetAlternative(ciConfig->pins.vs1, 0);
        ciOpenSettings->vs1Pin =    NEXUS_Gpio_OpenAux(ciConfig->pins.vs1, NULL);
    }

    /*VS2*/
    if(ciConfig->pins.vs2 != BSPCFG_GPIO_NOT_USED){
		BSPCFG_Pinmux_SetAlternative(ciConfig->pins.vs2, 0);
        ciOpenSettings->vs2Pin = NEXUS_Gpio_OpenAux(ciConfig->pins.vs2, NULL);
    }
}

/****************************************************************************
Long period processing of BCMCI_P_CardDetect_Callback make an effect on Osd checkpointcallback.
****************************************************************************/
static void
BCMCI_P_CardDetect_Timer_Callback(void *context, int param)
{
	HDICI_SlotConfig * pSlotConfig = (HDICI_SlotConfig *)context;
	NEXUS_DvbCiStatus ciStatus;

	NEXUS_Error err;

	BDBG_MSG(("BCMCI_P_CardDetect_Callback"));
	NEXUS_DvbCi_GetStatus(pSlotConfig->hCiDevice, &ciStatus);

	if ( ciStatus.cardPresent )
	{
		/* If the CIS is valid, we can proceed with the personality change and size negotiation */
		if ( ciStatus.validCis )
		{
			uint16_t bufferSize=0;
			/* CIS is valid */
			BDBG_MSG(("CIS is valid"));
			BDBG_ERR(("Switching to DVB mode"));
			
			err = NEXUS_DvbCi_ChangePersonality(pSlotConfig->hCiDevice);
			if(err != NEXUS_SUCCESS)
			{
				BDBG_ERR(("NEXUS_DvbCi_ChangePersonality"));
				return;
			}
			
			err = NEXUS_DvbCi_NegotiateBuffers(pSlotConfig->hCiDevice, 0, &bufferSize);
			if(err != NEXUS_SUCCESS)
			{
				BDBG_ERR(("NEXUS_DvbCi_NegotiateBuffers"));
				return;
			}
			
			BDBG_MSG(("Negotiated buffer size is %u bytes\n", bufferSize));
			
			/*Customer should complete implementation with his own DVB-CI stack*/

		}
		else
		{
			/* CIS is invalid.	Reset the card to read it */
			BDBG_ERR(("Card inserted\n"));
			err = NEXUS_DvbCi_Reset(pSlotConfig->hCiDevice);
			if(err != NEXUS_SUCCESS)
			{
				BDBG_ERR(("NEXUS_DvbCi_Reset"));
				return;
			}
			
			/*Customer should complete implementation with his own DVB-CI stack*/

		}
		
		/*Customer need to figure out where CORECiInsertModule is the best place to be called in your own stack*/
		CORECiInsertModule(param);
		pSlotConfig->Inserted = true;
	}
	else
	{
		/*Customer need to figure out where CORECiExtractModule is the best place to be called in your own stack*/
		CORECiExtractModule(param);
		pSlotConfig->Inserted = false;
		BDBG_ERR(("Card removed\n"));
		
		/*Customer should complete implementation with his own DVB-CI stack*/

	}
}

/****************************************************************************
****************************************************************************/
static void 
BCMCI_P_CardDetect_Callback( void *context, int param )
{
	NTIMER_ScheduleTimer(0, BCMCI_P_CardDetect_Timer_Callback, context, param);

}

/****************************************************************************
****************************************************************************/
static void 
BCMCI_P_Error_Callback( void *context, int param )
{
    HDICI_SlotConfig * pSlotConfig = (HDICI_SlotConfig *)context;
    NEXUS_DvbCiStatus ciStatus;

    NEXUS_Error err;

    BDBG_ERR(("BCMCI_P_Error_Callback"));
    NEXUS_DvbCi_GetStatus(pSlotConfig->hCiDevice, &ciStatus);
    BDBG_ERR(("Error Code is %d", ciStatus.lastError));

    err = NEXUS_DvbCi_Reset(pSlotConfig->hCiDevice);
    if(err != NEXUS_SUCCESS)
    {
        BDBG_ERR(("NEXUS_DvbCi_Reset"));
        return;
    }
	
	/*Customer should complete implementation with his own DVB-CI stack*/
}

