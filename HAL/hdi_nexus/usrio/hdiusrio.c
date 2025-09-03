/***************************************************************************
 *     Copyright (c) 1998-2011, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Revision: 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_97358_NDS_HDI4_M3.1/2 $
 * $brcm_Date: 10/15/11 12:06a $
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/usrio/hdiusrio.c $
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_97358_NDS_HDI4_M3.1/2   10/15/11 12:06a ksk
 * CSP463699: Check Userio optional feature.
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_97358_NDS_HDI4_M3.1/1   10/13/11 1:17a ksk
 * CSP463699: Check Audio optional feature.
 *
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/12   7/31/09 10:29a cnovak
 * CSP241752: Nexus handles RCMM repeat key now.
 *
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/11   7/30/09 5:33p cnovak
 * CSP241752: Add basic support for custom IR configuration. Add basic
 * support for RCMM toggle (repeat) flag.
 *
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/10   6/15/09 5:37p cnovak
 * CSP236456: Add new stubs - required to link with middleware.
 *
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/9   4/29/09 3:57p cnovak
 * CSP226228: Move towards a standard naming convention for our functions.
 *
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/8   4/28/09 10:59a cnovak
 * CSP226608: Add HDISetLEDRingBehaviour() stub function
 *
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/7   4/24/09 2:14p cnovak
 * CSP226246: Update param list of HDIGenerateIRTransmitterCommand() to
 * match latest header files.
 *
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/6   3/20/09 1:40p cnovak
 * CSP196911: Detab. NO CODE CHANGES.
 *
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/5   3/19/09 6:25p cnovak
 * CSP218306: Fix release build compile warnings.
 *
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/4   9/19/08 1:09p cnovak
 * CSP180164: Comment out LED code that needs direct access to PI.
 *
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/3   9/9/08 5:34p cnovak
 * CSP180164: Use BSPCFG for RCU configuration.
 *
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/2   8/27/08 6:36p cnovak
 * CSP180386: Change names for consistency.
 *
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/1   8/20/08 3:57p cnovak
 * CSP180164: Port to Nexus. Clear old history.
 *
 ***************************************************************************/

/* NDS include files */
#include "type.h"
#include "hditype.h"
#include "ucos.h"
#include "hdiusrio.h"
#include "hdievent.h"

#include "bstd.h"
#include "bkni.h"

#include "nexus_types.h"
#include "nexus_led.h"
#include "nexus_keypad.h"
#ifdef NEXUS_BCM_HDI_TWEAK
#include "nxclient.h"
#include "nexus_input_client.h"
#else
#error "!NEXUS_BCM_HDI_TWEAK"
#include "nexus_ir_input.h"
#endif

#include "bspcfg.h"
#include "hdiusrio_impl.h"
#include "hdiusrio_priv.h"
#include "hdiaudio_impl.h"

#include "ledmapping.h"


BDBG_MODULE(hdiusrio);

/****************************************************************************
    Defines, Constants and Enums
****************************************************************************/
#define HDI_MAX_LEDS        PRIVATE_LED_11
#define HDI_MAX_DIGIT       DIGIT_3
#define HDI_MAX_SIMUL_KEYS  10 /* Per NDS spec */

#define DEFAULT_KEY_REPEAT_MS   150
#define EVENT_QUEUE_SIZE        10



#define CHANNEL_UP_BUTTON (0x192)
#define CHANNEL_DOWN_BUTTON (0x193)
#define CLEAR_BUTTON (0X6C)


typedef enum {
    BCMUSRIO_InputType_eRcu,
    BCMUSRIO_InputType_eKeypad,
    BCMUSRIO_InputType_eLed,
    BCMUSRIO_InputType_eMax,
} BCMUSRIO_InputType;

/****************************************************************************
    Structures
****************************************************************************/


/****************************************************************************
    Component Context
****************************************************************************/
typedef struct {
    /* Nexus handles */
    NEXUS_LedHandle hLed;
#ifdef NEXUS_BCM_HDI_TWEAK
    NxClient_AllocResults allocResults;
    NEXUS_InputClientHandle hIr;
#else
    NEXUS_IrInputHandle hIr;
    NEXUS_IrInputMode hKeypad;
#endif
    NEXUS_IrInputMode irRemoteMode;

    BOOLEAN bAutoCommandIndicator;
    UBYTE   keyRepeatPeriod;
    UBYTE   keyHoldTime;

} BCMUSRIO_Context;

static BCMUSRIO_Context * pUserio = NULL;

/****************************************************************************
    Static Functions
****************************************************************************/
void BCMUSRIO_P_Callback(void *context, int param);

/****************************************************************************
****************************************************************************/
HDI_STATUS
BCMUSRIO_Init(void)
{
    const BSPCFG_UsrioConfig *pUsrioConfig;
    NEXUS_KeypadSettings keypadSettings;
#ifdef NEXUS_BCM_HDI_TWEAK
    NxClient_AllocSettings allocSettings;
    NEXUS_InputClientSettings settings;
    int rc;
#else
    NEXUS_IrInputSettings irSettings;
#endif

#if 0
    BDBG_SetModuleLevel("hdiusrio", BDBG_eMsg);
    BDBG_SetModuleLevel("nexus_ir_input", BDBG_eMsg);
#endif

    BDBG_MSG(("HDIUsrioInit"));

    if (pUserio == NULL) {
        pUserio = BKNI_Malloc(sizeof(*pUserio));
        if (pUserio == NULL) {
            return BERR_TRACE(NOT_OK);
        }
        BKNI_Memset(pUserio, 0x00, sizeof(*pUserio));
    }

    BSPCFG_GetUsrioConfig(&pUsrioConfig);
    BDBG_ASSERT(pUsrioConfig);

    /* Get the RCU config from BSPCFG */
    pUserio->irRemoteMode = pUsrioConfig->irRemoteMode;

    /* Setup default values */
    pUserio->keyRepeatPeriod = DEFAULT_KEY_REPEAT_MS;
    pUserio->keyHoldTime = DEFAULT_KEY_REPEAT_MS;

#ifdef NEXUS_BCM_HDI_TWEAK
	//extern int input_client;
	//pUserio->hIr = NEXUS_InputClient_Acquire(input_client);

	NEXUS_InputClient_GetSettings(pUserio->hIr, &settings);
	settings.filterMask = 0xFFFFFFFF; /* everything */
	settings.codeAvailable.callback = BCMUSRIO_P_Callback;
	settings.codeAvailable.context 	= pUserio;
	NEXUS_InputClient_SetSettings(pUserio->hIr, &settings);
#else
	NEXUS_IrInput_GetDefaultSettings(&irSettings);

    irSettings.mode = pUserio->irRemoteMode;
    irSettings.repeatFilterTime 	= DEFAULT_KEY_REPEAT_MS;
    irSettings.eventQueueSize 		= EVENT_QUEUE_SIZE;
    irSettings.dataReady.callback 	= BCMUSRIO_P_Callback;
    irSettings.dataReady.context 	= pUserio;
    irSettings.dataReady.param 		= BCMUSRIO_InputType_eRcu;

    if (pUsrioConfig->bUseCustomIrConfig) {
        NEXUS_Error rc;
        rc = NEXUS_IrInput_GetCustomSettingsForMode(irSettings.mode, &(irSettings.customSettings));
        if (rc == NEXUS_SUCCESS) {
            /* MODIFY THE IR CONFIGURATION SETTINGS HERE. SEE nexus_ir_input_custom.h */
            /* END - MODIFY THE IR CONFIGURATION SETTINGS HERE */
            irSettings.useCustomSettings = true;
        }
    }
    pUserio->hIr = NEXUS_IrInput_Open(0, &irSettings);
#endif //NEXUS_BCM_HDI_TWEAK

#ifndef NEXUS_BCM_HDI_TWEAK
    NEXUS_Keypad_GetDefaultSettings(&keypadSettings);
    keypadSettings.dataReady.callback = BCMUSRIO_P_Callback;
    keypadSettings.dataReady.context = pUserio;
    irSettings.dataReady.param = BCMUSRIO_InputType_eKeypad;
    pUserio->hKeypad = NEXUS_Keypad_Open(0, &keypadSettings);

    #if 1
    if (pUserio->hLed) {
        const char signon[] = "7325";
        NEXUS_Led_WriteString(pUserio->hLed, signon, sizeof(signon));
    }
    #endif
#endif //!NEXUS_BCM_HDI_TWEAK

    return OK;
}

/****************************************************************************
    Set the key repeat period and hold time
****************************************************************************/
HDI_STATUS
HDISetKeyRepeatPeriod(UBYTE hold_time, UBYTE repeat_period)
{
	BSPCFG_FEATURE_CHECK(HDISetKeyRepeatPeriod);

	printf("%d %s>>%s() - returned forcefully\n", __LINE__, __FILE__, __FUNCTION__); return 2;

    BDBG_MSG(("HDISetKeyRepeatPeriod h=%d r=%d", hold_time, repeat_period));

    if ((hold_time < 1) || (hold_time > 100)) {
        return PARAMETER_ERROR;
    }
    if ((repeat_period < 1) || (repeat_period > 100)) {
        return PARAMETER_ERROR;
    }

    pUserio->keyHoldTime = hold_time * 10;
    pUserio->keyRepeatPeriod = repeat_period * 10;

    return OK;
}

/****************************************************************************
    Allow control of the front panel LEDs
****************************************************************************/
HDI_STATUS
HDIActivateFrontPanelLED(LED_TYPE led, BOOLEAN state)
{
    NEXUS_Error rc;
    HDI_STATUS hdiStatus = OK;

	BSPCFG_FEATURE_CHECK(HDIActivateFrontPanelLED);

    BDBG_MSG(("HDIActivateFrontPanelLED: %d %d", led, state));

	printf("%d %s>>%s() - returned forcefully\n", __LINE__, __FILE__, __FUNCTION__); return 2;

    /* Compile time assert to ensure our max is in sync with HDI headers */
    BDBG_CASSERT(HDI_MAX_LEDS == PRIVATE_LED_11);

    if ((state != TRUE) && (state != FALSE)) {
        return PARAMETER_ERROR;
    }

    if (led > HDI_MAX_LEDS) {
        return PARAMETER_ERROR;
    }

    if (pUserio->hLed == NULL) {
        /* LED support never initialized */
        return HARDWARE_RESTRICTION;
    }

    switch (led) {
        case COMMAND_LED:
            led = B_COMMAND_LED;
            break;
        case STANDBY_LED:
            /* See NDS documentation - if PowerLED is emulated by Standby,
               the logic is to be reversed
            */
            led = B_STANDBY_LED;
            #if (STANDBY_IS_POWER_LED)
            state = (FALSE == state);
            #endif
            break;
        case MAIL_LED:
            led = B_MAIL_LED;
            break;
        case ALARM_LED:
            led = B_ALARM_LED;
            break;
        case RECORD_LED:
        case PLAY_LED:
        case ONLINE_LED:
        case FASTFORWARD_LED:
        case REWIND_LED:
        default:
            hdiStatus = HARDWARE_RESTRICTION;
    }

    if (hdiStatus != OK) {
        return hdiStatus;
    }

    /* Need to convert HDI_LED into LED number */
    rc = NEXUS_Led_SetLedState(pUserio->hLed, led, state);
    if (rc != NEXUS_SUCCESS) {
        rc = BERR_TRACE(rc);
        hdiStatus = NOT_OK;
    }

    return hdiStatus;
}

/****************************************************************************
    Enable/Disable automatic control of the COMMAND LED
****************************************************************************/
HDI_STATUS
HDIActivateAutoCommandIndicator(BOOLEAN command_state)
{
	BSPCFG_FEATURE_CHECK(HDIActivateAutoCommandIndicator);

	printf("%d %s>>%s() - returned forcefully\n", __LINE__, __FILE__, __FUNCTION__); return 2;

    if ((command_state != TRUE) && (command_state != FALSE)) {
        return PARAMETER_ERROR;
    }

    pUserio->bAutoCommandIndicator = command_state;

    return OK;
}

/****************************************************************************
    Control a seven-segment display
****************************************************************************/
HDI_STATUS
HDIActivateSevenSegmentDigit(DIGIT_NUMBER digit, DIGIT_DESCP descriptor)
{
	BSPCFG_FEATURE_CHECK(HDIActivateSevenSegmentDigit);

	printf("%d %s>>%s() - returned forcefully\n", __LINE__, __FILE__, __FUNCTION__); return 2;

    /* Compile time assert to ensure our max is in sync with HDI headers */
    BDBG_CASSERT(HDI_MAX_DIGIT == DIGIT_3);

    BDBG_MSG(("digit %d: A%d B%d C%d D%d E%d F%d G%d P%d",
             digit,
             descriptor.SEGMENT_A, descriptor.SEGMENT_B, descriptor.SEGMENT_C,
             descriptor.SEGMENT_D, descriptor.SEGMENT_E, descriptor.SEGMENT_F,
             descriptor.SEGMENT_G, descriptor.DECIMAL_POINT));

    if (digit > HDI_MAX_DIGIT) {
        return PARAMETER_ERROR;
    }

    if (pUserio->hLed == NULL) {
        /* LED support never initialized */
        return HARDWARE_RESTRICTION;
    }

    /* which LCD digit */
    switch (digit) {
        case DIGIT_0:
            digit = 1;
            break;
        case DIGIT_1:
            digit = 2;
            break;
        case DIGIT_2:
            digit = 3;
            break;
        case DIGIT_3:
            digit = 4;
            break;
        default:
            return HARDWARE_RESTRICTION;
    }

#if NEED_TO_PORT
    {
        /* Do we need to access the BLED defines when we're using Nexus? */
        UBYTE led;

        /* LED segments. Start with all off */
        led = 0;
        if (! descriptor.SEGMENT_A) led |= LED_TOP_OFF;
        if (! descriptor.SEGMENT_B) led |= LED_RU_OFF;
        if (! descriptor.SEGMENT_C) led |= LED_RL_OFF;
        if (! descriptor.SEGMENT_D) led |= LED_BOT_OFF;
        if (! descriptor.SEGMENT_E) led |= LED_LL_OFF;
        if (! descriptor.SEGMENT_F) led |= LED_LU_OFF;
        if (! descriptor.SEGMENT_G) led |= LED_MID_OFF;
        if (! descriptor.DECIMAL_POINT) led |= LED_ON;
    }
#endif

    /* write LED on digit */

    /* What's the NEXUS interface for this ?? */

    return OK;
}
/****************************************************************************
    Generate Beep Sound
****************************************************************************/
HDI_STATUS HDIGenerateTone(UBYTE duration)
{
	BSPCFG_FEATURE_CHECK(HDIGenerateTone);

	printf("%d %s>>%s() - returned forcefully\n", __LINE__, __FILE__, __FUNCTION__); return 2;

	return BCMAUDIO_GenerateTone(duration);
}


/****************************************************************************
    Automatically genrate a tone each time an RCU or FP key is pressed
****************************************************************************/
HDI_STATUS
HDIActivateAutoTone(BOOLEAN tone_state)
{
	BSPCFG_FEATURE_CHECK(HDIActivateAutoTone);

    return BERR_TRACE(FEATURE_NOT_IMPLEMENTED);
}

/****************************************************************************
    Send a command to an internal IR transmitter
****************************************************************************/
HDI_STATUS
HDIGenerateIRTransmitterCommand(REMOTE_COMMAND command)
{
	BSPCFG_FEATURE_CHECK(HDIGenerateIRTransmitterCommand);

    return BERR_TRACE(FEATURE_NOT_IMPLEMENTED);
}

/****************************************************************************
    Send a command to an external IR transmitter
****************************************************************************/
HDI_STATUS
HDIGenerateIRMouseCommand(IR_DEVICE_TYPE device_code, USHORT manufacturer_code, IR_COMMAND command)
{
	BSPCFG_FEATURE_CHECK(HDIGenerateIRMouseCommand);

    return BERR_TRACE(FEATURE_NOT_IMPLEMENTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
HDISetLEDRingBehaviour(HDI_LED_PATTERN led_pattern, UBYTE intensity_level)
{
	BSPCFG_FEATURE_CHECK(HDISetLEDRingBehaviour);

    return BERR_TRACE(FEATURE_NOT_IMPLEMENTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
HDISetActiveIRUnit(UBYTE ir_unit)
{
	BSPCFG_FEATURE_CHECK(HDISetActiveIRUnit);

	return BERR_TRACE(FEATURE_NOT_IMPLEMENTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
HDIGetActiveIRUnit(UBYTE *ir_unit_p)
{
	BSPCFG_FEATURE_CHECK(HDIGetActiveIRUnit);

	return BERR_TRACE(FEATURE_NOT_IMPLEMENTED);
}

HDI_STATUS
HDIDisplayFrontPanelText (DEVICE_NO device_no, FP_TEXT *fp_text_p)
{
	BSPCFG_FEATURE_CHECK(HDIDisplayFrontPanelText);

	return BERR_TRACE(FEATURE_NOT_IMPLEMENTED);
}

HDI_STATUS
HDIClearFrontPanelText (DEVICE_NO device_no)
{
	BSPCFG_FEATURE_CHECK(HDIClearFrontPanelText);

	return BERR_TRACE(FEATURE_NOT_IMPLEMENTED);
}


/****************************************************************************
    Handle events from the Keypad
****************************************************************************/
static HDI_STATUS
BCMUSRIO_P_KeypadHandler(BCMUSRIO_Context * pContext)
{
//    int i;
    NEXUS_Error rc;
    bool overflow;
    size_t numEvents;
    static NEXUS_KeypadEvent kpEvents[EVENT_QUEUE_SIZE];

////    HDI_PL_FP_KEY_GROUP PlFpKeyGroup;

    BDBG_MSG(("BCMUSRIO_P_KeypadHandler"));

    //rc = NEXUS_Keypad_GetEvents(pUserio->hKeypad, kpEvents, EVENT_QUEUE_SIZE, &numEvents, &overflow);

    if (overflow) {
        /* We've dropped events */
        BDBG_ERR(("RCU Events have been lost"));
    }

#if 0
    /* translate keypad to be NDS keys */
    KeypadToNdsKey(&PlFpKeyGroup, gCode);

    BDBG_MSG(("KeypadHandler_isr:: pPrevKeyContext->NumKeys = %d PlFpKeyGroup.num_keys = %d gCode = %08lx",
              pPrevKeyContext->NumKeys, PlFpKeyGroup.num_keys, gCode));


    /* notify the Core */
    if (PlFpKeyGroup.num_keys <= 1) {
        /* Single key */
        OSQPostToCore(PlFpKeyGroup.event_name[0], 0, 0);
    } else {
        /* multiple key presses */
        OSQPostToCore(HDI_EV_FP_KEY_GROUP, &PlFpKeyGroup, sizeof(HDI_PL_FP_KEY_GROUP));
    }
#endif

    return OK;
}

unsigned int get_nds_remote_key(unsigned int remote_key_input)
{
	unsigned int nds_key = 0;
	printf("<SH> get_nds_remote_key Entered \n");
	switch(remote_key_input)
	{
		case CHANNEL_UP_BUTTON : 	//UP
			nds_key = HDI_EV_IR_KEY_UP;
			printf("<SH> get_nds_remote_key | case HDI_EV_IR_KEY_UP \n");
		break;

		case CHANNEL_DOWN_BUTTON : 	//UP
			nds_key = HDI_EV_IR_KEY_DOWN;
			printf("<SH> get_nds_remote_key | case HDI_EV_IR_KEY_UP \n");
		break;


		case CLEAR_BUTTON: 	//DOWN
			printf("<SH> get_nds_remote_key | case CLEAR_BUTTON \n");
			nds_key = HDI_EV_IR_KEY_STOP;
		break;

		case 0xB649FF00:	//RIGHT
			nds_key = HDI_EV_IR_KEY_RIGHT;
		break;

		case 0xF40BFF00:	//LEFT
			nds_key = HDI_EV_IR_KEY_LEFT;
		break;

		case 0xF708FF00:	//SELECT
			nds_key = HDI_EV_IR_KEY_SELECT;
		break;

		default:			//UP
			nds_key = HDI_EV_IR_KEY_UP;
		break;
	}

	return nds_key;
}

#if 0
typedef enum key_state
{
    KEY_UP 		= 0,
    KEY_DOWN 	= 1,
    KEY_REPEAT 	= 2,
    KEY_MAX 	= 3
} KEY_STATE;

typedef enum input_src
{
    RF_REMOTE,
    IR_REMOTE,
    FRONT_PANEL,
    IR_KEYBOARD,
    IR_REMOTE_EYE,
    UNKNOWN_SRC
} INPUT_SRC;

typedef struct
{
    ULONG 		key_event;
    KEY_STATE 	key_state;
    INPUT_SRC 	input_source;
    ULONG 		time;
    ULONG 		reserved;
} PL_KEY_HCI;
#endif

/****************************************************************************
    Handle events from the RCU
****************************************************************************/

int key_number = 0;
static HDI_STATUS
BCMUSRIO_P_RcuHandler(BCMUSRIO_Context * pContext)
{
    NEXUS_Error 				rc;
#ifndef NEXUS_BCM_HDI_TWEAK
    int 						i;
    bool 						overflow;
    static NEXUS_IrInputEvent 	irEvents[EVENT_QUEUE_SIZE];
    size_t 						numEvents;
#else
    unsigned 					num = 0;
    unsigned int 				nds_key 		= 0;
    NEXUS_InputRouterCode 		inputRouterCode	= {0};
#endif //!NEXUS_BCM_HDI_TWEAK

	int key = 0;
    BDBG_MSG(("BCMUSRIO_P_RcuHandler"));

#ifdef NEXUS_BCM_HDI_TWEAK
	rc = NEXUS_InputClient_GetCodes(pContext->hIr, &inputRouterCode, 1, &num);
	if (rc || !num) {
		return -1;
	}

/*	if(inputRouterCode.data.irInput.code != 0x7777)
	{
		printf("%d %s>>%s() - num %d, filterMask 0x%X, deviceType %d, index %d, code 0x%X, repeat %d, code 0x%X\n",
					__LINE__, __FILE__, __FUNCTION__,
					num,
					inputRouterCode.filterMask,
					inputRouterCode.deviceType,
					inputRouterCode.data.irInput.index,
					inputRouterCode.data.irInput.code,
					inputRouterCode.data.irInput.repeat,
					inputRouterCode.data.irInput.mode);
	}

	printf("%d %s>>%s() - num %d, filterMask 0x%X, deviceType %d, index %d, code 0x%X, repeat %d, code 0x%X\n",
					__LINE__, __FILE__, __FUNCTION__,
					num,
					inputRouterCode.filterMask,
					inputRouterCode.deviceType,
					inputRouterCode.data.irInput.index,
					inputRouterCode.data.irInput.code,
					inputRouterCode.data.irInput.repeat,
					inputRouterCode.data.irInput.mode);
	*/
	switch(inputRouterCode.deviceType)
	{
		case NEXUS_InputRouterDevice_eIrInput:
		{
			nds_key = get_nds_remote_key(1);

			printf("%d %s>>%s() - num %d, filterMask 0x%X, deviceType %d, index %d, code 0x%X, repeat %d, code 0x%X\n",
					__LINE__, __FILE__, __FUNCTION__,
					num,
					inputRouterCode.filterMask,
					inputRouterCode.deviceType,
					inputRouterCode.data.irInput.index,
					inputRouterCode.data.irInput.code,
					inputRouterCode.data.irInput.repeat,
					inputRouterCode.data.irInput.mode);
			
	        if(inputRouterCode.data.irInput.repeat == 0)
	        {
	            OSQPostToCore(nds_key, 0, 0);

				printf("%d %s>>%s() - num %d, filterMask 0x%X, deviceType %d, index %d, code 0x%X, repeat %d, code 0x%X\n",
					__LINE__, __FILE__, __FUNCTION__,
					num,
					inputRouterCode.filterMask,
					inputRouterCode.deviceType,
					inputRouterCode.data.irInput.index,
					inputRouterCode.data.irInput.code,
					inputRouterCode.data.irInput.repeat,
					inputRouterCode.data.irInput.mode);
	        }
		}
		break;
		
		case NEXUS_InputRouterDevice_eEvdev:
			{
				printf("%s : %d | inputRouterCode.data.evdev.code = 0x%X \n",__func__,__LINE__,inputRouterCode.data.evdev.code);
				nds_key = get_nds_remote_key(inputRouterCode.data.evdev.code);
				if(inputRouterCode.data.evdev.code == CHANNEL_UP_BUTTON || inputRouterCode.data.evdev.code == CHANNEL_DOWN_BUTTON || 
					inputRouterCode.data.evdev.code == CLEAR_BUTTON)
		        {
		        	printf("%d %s>>%s() - num %d, filterMask 0x%X, deviceType %d,type 0x%X, code 0x%X, value 0x%X\n",
						__LINE__, __FILE__, __FUNCTION__,
						num,
						inputRouterCode.filterMask,
						inputRouterCode.deviceType,
						inputRouterCode.data.evdev.type,
						inputRouterCode.data.evdev.code,
						inputRouterCode.data.evdev.value);

						printf("<SH> %s :: %d | nds_key = 0x0%X",__func__,__LINE__,nds_key);
					
		            OSQPostToCore(nds_key, 0, 0);

					
		        }
			}

			break;

		default:
			printf(" %s %d default \n",__func__,__LINE__);
			break;
	}
	return 0;
#else
    rc = NEXUS_IrInput_GetEvents(pUserio->hIr, irEvents, EVENT_QUEUE_SIZE, &numEvents, &overflow);

    if (overflow) {
        /* We've dropped events */
        BDBG_ERR(("RCU Events have been lost"));
    }

    if (numEvents == 0) {
        /* Nothing to do */
        return OK;
    }

    for (i = 0; i < numEvents; i++) {
        ULONG ndsKey;
        switch (pContext->irRemoteMode) {
            case NEXUS_IrInputMode_eRemoteA:
                ndsKey = BCMUSRIO_P_BrutusToNds(irEvents[i].code);
                break;
            case NEXUS_IrInputMode_eCirRcmmRcu:
                /* According to the RCMM spec, repeat is signaled using a toggle bit
                   (bit 15) in the key code. Nexus handles this now so we don't need to.
                */
                ndsKey = BCMUSRIO_P_RcmmToNds(irEvents[i].code);
                break;
            default:
                /* Not supported */
                rc = BERR_TRACE(pContext->irRemoteMode);
                continue;
        }

        //BDBG_ERR(("IR: %x -> %x %s", irEvents[i].code, ndsKey, irEvents[i].repeat?"repeat":""));

        /* The legacy RCU support doesn't support key repeats */
        if (irEvents[i].repeat == false) {
            OSQPostToCore(ndsKey, 0, 0);
        }
    }
#endif //!NEXUS_BCM_HDI_TWEAK

    return OK;
}

/****************************************************************************
    Initialize the user I/O driver
****************************************************************************/
void
BCMUSRIO_P_Callback(void *context, int param)
{
    NEXUS_Error err;
    BCMUSRIO_Context * pUserio = (BCMUSRIO_Context *)context;

    if (pUserio == NULL) {
        return;
    }

    switch (param) {
        case BCMUSRIO_InputType_eRcu:
            if(pUserio->bAutoCommandIndicator) {
                HDIActivateFrontPanelLED(COMMAND_LED, TRUE);
            }
            BCMUSRIO_P_RcuHandler(pUserio);
            if(pUserio->bAutoCommandIndicator) {
                HDIActivateFrontPanelLED(COMMAND_LED, FALSE);
            }
            break;
        case BCMUSRIO_InputType_eKeypad:
            BCMUSRIO_P_KeypadHandler(pUserio);
            break;
        case BCMUSRIO_InputType_eLed:
            break;
        default:
            /* Bad InputType */
            err = BERR_TRACE(param);
    }
}

