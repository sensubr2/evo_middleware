/*****************************************************************************
 *  Copyright (c) 2008  : NDS Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  MOR
 *  Task/Module Name    :  HDI to CDI Conversion Layer
 *  File Name           :  shim_fpindicator.c
 *  Author               :
 *  Originated          :  16/10/2008
 *
 *  Description         :  Implementation of Front Panel LEDS
 *
 ******************************************************************************
 *  Modification History  (Ref. CVS for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:                             $$Date:                                    $
 *  $Revision:   1.1  $$Author:   Sridhar Gaddam  $$Date:   Oct 16 2008 19:09:29  $
 *******************************************************************************/
/*CQ=>ULive02395434: [MStar] STB is not entering into standby on single key press of reset key - compilation issue for MStar target*/
/*CQ=>ULive00621527--SHIM 2.0:: Feature diversity changes to be implemented in main stream*/
/*CQ=> ULive00663345 - Front panel LED issues v1.44  */
/*CQ=> ULive00773157 - [SAMSUNG]: Circular LED isn't spinning after changing from pause to play. [Freq: 1/20] v1.56*/
/*CQ=> ULive00770929 - [B&R][LAB] Standby LED is turned off after any RCU key press v1.57*/
/*CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81 */
/*CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87*/
/*CQ=>ULive01109398 - SHIM needs to emulate 'down arrow' on VFD Text Display - v2.27 */
/*CQ=>ULive00992679 - Compilation error without USR_IO_FP_LED_SUPPORTED v2.37 */
/*CQ=>ULive01124747- SHIM 2.0 changes for PANORAMA 2.68*/
/*CQ=>ULive01274378 Changes in parameter name due to header file modification for Panorama v2.81*/
/*
    CQ=>ULive01292067 - Changes for Passive Standby [LED color issue and calling of CDI_Shut function] - vCI_229
    CQ=>ULive01952651 - Front panel LED behavior is incorrect CI_457
 */


#include "shim_usrio_priv.h"
#ifdef SHIM_CONFIG_PANORAMA_SUPPORT
#include "shim_panorama.h"
#endif

/******************************************************************************
 *  Variable declaration
 ********************************************************************************/
#ifdef USR_IO_FP_LED_SUPPORTED
extern LED_CUSTOMIZATIONS ledCustomizations[MAX_LED_CUSTOMIZATIONS];
extern int noOfLEDCustomizations;
SHIM_USERIO_FPINDICATOR_DEVICE  gfpIndicator={-1,0};
#define MAX_INDICATORS         5
#endif

#ifdef  FP_LED_BREATH_SUPPORT
typedef enum SHIM_FP_LED_BREATH_STATE_
{
    SHIM_FP_LED_BREATH_STATE_UNDEF = 0,
    SHIM_FP_LED_BREATH_STATE_START,
    SHIM_FP_LED_BREATH_STATE_START_FAILURE, /* If Required in future, it may be need to handle */
    SHIM_FP_LED_BREATH_STATE_STARTED,
    SHIM_FP_LED_BREATH_STATE_STOP,
    SHIM_FP_LED_BREATH_STATE_STOP_FAILURE, /* If Required in future, it may be need to handle */
    SHIM_FP_LED_BREATH_STATE_STOPPED,
    SHIM_FP_LED_BREATH_STATE_LAST
}SHIM_FP_LED_BREATH_STATE;

extern OS_EVENT *FP_LED_QUEUE;
extern OS_EVENT *f_sem_FP_LED_Breath;
extern OS_EVENT *fp_breath_state_sem;

static SHIM_FP_LED_BREATH_STATE    f_fp_led_breath_state = SHIM_FP_LED_BREATH_STATE_STOPPED;
#endif /* FP_LED_BREATH_SUPPORT */

#ifdef SHIM_CONFIG_RECORD_LED_OFFSET_IN_VFD
extern HDI_STATUS SHIMDisplayFrontPanelText(bool state);
#endif /* SHIM_CONFIG_RECORD_LED_OFFSET_IN_VFD */
/*This is based on the LED_TYPE enum, should be changed when max LED is changed in the LED_TYPE enum*/
#define MAX_LED_SUPPORTED     PRIVATE_LED_11
#define ZEROTH_LED_INDEX         COMMAND_LED

FPIndicatorCaps g_stFpIndicatorCaps[MAX_LED_SUPPORTED+ 1];

#ifdef USR_IO_IR_SUPPORTED
extern SHIM_USERIO_IR_DEVICE gRemote;
#endif /*USR_IO_IR_SUPPORTED*/

extern BOOLEAN        gDisableAutoCmdAtStandby;
extern BOOLEAN gMapCommandLedToStandby;
/*For Storing the Auto command indicator previous state*/
BOOLEAN            gCurrentAutoCmdState = FALSE;
/*To store the current Active_Standby status of STB*/
BOOLEAN            gIsStandbyTrans = FALSE;

/******************************************************************************
 *  Function Prototypes
 *******************************************************************************/

#ifdef USR_IO_FP_LED_SUPPORTED
HDI_STATUS OpenLEDDevice(void);
HDI_STATUS CloseLEDDevice(void);
extern HDI_STATUS InstallationSetupLEDNotification(void);
extern HDI_STATUS SHIMSetIndicatorState(FPIndicatorControl *Indicators, FPIndicatorCaps fpIndicatorCaps,
                                                                                               LED_TYPE led, BOOLEAN  state,int *pNumIndicators);
extern HDI_STATUS getCDI_FP_LED_Value(unsigned long HDI_LED_Val,unsigned long *CDI_LED_Val);
extern HDI_STATUS getCDI_FP_SPIN_LED_Value(unsigned long HDI_LED_Val,unsigned long *CDI_LED_Val);

LED_CUSTOMIZATIONS* checkForCustomization(LED_TYPE led,BOOLEAN state);
static void customizeLED(LED_CUSTOMIZATIONS*,FPIndicatorControl*,int*,FPIndicatorCaps*);
static void Default_Standby_Customization(LED_TYPE,FPIndicatorControl*,int*,FPIndicatorCaps*,BOOLEAN);
HDI_STATUS SHIM_SetLEDRingBehaviour (HDI_LED_PATTERN led_pattern, UBYTE intensity_limit);

/******************************************************************************
 * Function:      OpenLEDDevice()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:  Open the LED device and configure the necessary mode.
 ******************************************************************************/
HDI_STATUS OpenLEDDevice(void)
{
    HDI_STATUS result = OK;
#ifndef SHIM_CONFIG_SKIP_LED_STATE_RESET
    FPIndicatorControl fpIndicatorControl;
    FPIndicatorControls fpIndicatorControls;
#endif /* SHIM_CONFIG_SKIP_LED_STATE_RESET */
    ULONG cdiLED = -1;
    int rval;
    int i = 0;
#ifdef SHIM_CONFIG_PANORAMA_SUPPORT
	int pn_led_instance = 0;
#endif /*  SHIM_CONFIG_PANORAMA_SUPPORT */

    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_INTERNAL_ENTRY," ");

    /* Open fpindicator device */
    gfpIndicator.fd = USERIO_FP_LED_OPEN(FP_INDICATOR_DEVICE, O_RDWR);
    if (gfpIndicator.fd == -1)
    {
        result = NOT_OK;
        USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"Failed to open %s, errno = %d ",FP_INDICATOR_DEVICE,errno);
    }
    else
    {
        /* Query the device for the number of FrontPanel devices */
        rval = USERIO_FP_LED_IOCTL(gfpIndicator.fd, FP_INDICATOR_GET_COUNT, &gfpIndicator.count);
        if(rval == -1)
        {
            USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"FP_INDICATOR_GET_COUNT failed errno = %d ", errno);
        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_DEBUG_HIGH,"FP_INDICATOR_GET_COUNT returned count = %d ", gfpIndicator.count);
#ifdef SHIM_CONFIG_PANORAMA_SUPPORT
            if(SHIMPanoramaTotalDiagInstance(PANORAMA_LED_DIAG,gfpIndicator.count)==OK)
            {
                USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_DEBUG_HIGH," SHIMPanoramaTotalDiagInstance was successful");
            }
            else
            {
                USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"SHIMPanoramaTotalDiagInstance failed ERROR NO is %d ", errno);
            }
#endif /*  SHIM_CONFIG_PANORAMA_SUPPORT */

/*
Below code should be removed but no one dares due to testing efforts on product, hence introducing a configuration switch.
Skipping this code will make sure LED state from Drivers are maintained.
*/
#ifndef SHIM_CONFIG_SKIP_LED_STATE_RESET
            /* Ensure all LEDs are disabled at startup */
            fpIndicatorControl.state = 0;
            fpIndicatorControl.luminosity = 0;
            fpIndicatorControls.numIndicators = 1;
            fpIndicatorControls.indicators = &fpIndicatorControl;
            for(i = 0; i < gfpIndicator.count; i++)
            {
                fpIndicatorControl.indicatorIndex = i;
                /* Control the state and luminosity of the front panel indicators */
                rval = USERIO_FP_LED_IOCTL(gfpIndicator.fd, FP_INDICATOR_CONTROL, &fpIndicatorControls);
                if(rval == -1)
                {
                    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"FP_INDICATOR_CONTROL failed errno = %d ", errno);
                    result = NOT_OK;
                }
                else
                {
                    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_DEBUG_HIGH,"Successfully disabled all the Frontpanel LEDS on startup");
                }
            }
#endif /* SHIM_CONFIG_SKIP_LED_STATE_RESET */

            /*resetting the global fp indicator struct at the start by default*/
            memset(&g_stFpIndicatorCaps[0], 0x0,sizeof(g_stFpIndicatorCaps));
            /*Storing all the fpindicator LED capabilities at the start up itself to avoid mutiple call to the caps at runtime*/
            for ( i = ZEROTH_LED_INDEX; i <= MAX_LED_SUPPORTED; ++i )
            {
                /* Get the CDI mapping for the HDI led value */
                if (getCDI_FP_LED_Value(i,&cdiLED) != OK)
                {
                    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"Not a valid LED or no mapping found. HDI led = %d ",i);
                }
                else
                {
                    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_DEBUG_HIGH,"Found Index HDI LED :%d and CDI LED = %d ",i,cdiLED);
                    g_stFpIndicatorCaps[i].indicatorIndex = cdiLED;
#ifdef SHIM_CONFIG_PANORAMA_SUPPORT
                if(SHIMPanoramaUpdateParam(PAN_PARAM_S_PANEL_LED_i_NAME, pn_led_instance, (void *)&i)==OK)
                {
                    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_DEBUG_HIGH," SHIMPanoramaTotalDiagInstance was successful");
                }
                else
                {
                    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"SHIMPanoramaTotalDiagInstance failed ERROR NO is %d ", errno);
                }
                    pn_led_instance++;
#endif /*  SHIM_CONFIG_PANORAMA_SUPPORT */
                    /* Query the capabilities of the Front panel indicator */
                    rval = USERIO_FP_LED_IOCTL(gfpIndicator.fd, FP_INDICATOR_GET_CAPS, &g_stFpIndicatorCaps[i]);
                    if (-1 == rval)
                    {
                        result = NOT_OK;
                        USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"FP_INDICATOR_GET_CAPS failed ERROR NO is %d ", errno);
                    }

                }
            }

        }
    }

    if ( OK == result )
    {
      result |= InstallationSetupLEDNotification();
    }

    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_INTERNAL_EXIT,"Status : %d ",result);
    return result;
}


/******************************************************************************
 * Function:      CloseLEDDevice()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:  Close the LED device.
 ******************************************************************************/
HDI_STATUS CloseLEDDevice(void)
{
    HDI_STATUS result = OK;
    int rval;

    /* Just to make sure that LED Device is in opened state and is not closed earlier */
    if (gfpIndicator.fd != -1)
    {

        /* Close the FP Led */
        rval = USERIO_FP_LED_CLOSE(gfpIndicator.fd);
        if(rval == -1)
        {
            USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"LED Device Close Failed - errno = %d ", errno);
            result = NOT_OK;
        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_DEBUG_HIGH,"Frontpanel LED Device Close success!");
            gfpIndicator.fd = -1;
        }
    }
    else
    {
        USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_DEBUG_HIGH,"LED device is not opened previously (or was already closed) ");
    }
    return result;
}


HDI_STATUS SHIM_SetLEDRingBehaviour (HDI_LED_PATTERN led_pattern, UBYTE intensity_limit)
{
#if defined(LED_SPINNER_SUPPORT)
    int                          rval = 0;
    FPIndicatorCaps      IndicatorCaps;
    FPIndicatorPatternCaps  PatternCaps;
    FPIndicatorFixedPatternCaps FixedPatternCaps;
    FPIndicatorPatternSet           SetPattern;
    BOOLEAN                            isFixedPattern = FALSE;
    FPIndicatorControls              patternEntries;
    FPIndicatorControl               Indicators;
    FPIndicatorPatternStart        PatternStart;
    ULONG cdiLED = -1;
    HDI_STATUS result = OK;
    uint8_t patternStepIndex=0;

    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_INTERNAL_ENTRY,"LED pattern selected  :%d, intensity_limit = %d ",led_pattern,intensity_limit);

    /* Check if the Front panel LED device is opened or not. If it is not yet opened, we have to open it now. */
    if(gfpIndicator.fd == -1)
    {
        result = OpenLEDDevice();
        if (result !=OK)
        {
            USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"Could not open the Front Panel LED Device");
            return result;
        }
    }

    /* Get the CDI mapping for the hdi pattern */
    if(getCDI_FP_SPIN_LED_Value(led_pattern,&cdiLED) != OK)
    {
        USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"Not a valid LED or no mapping found. led_pattern = %d ",led_pattern);
        return NOT_OK;
    }

    if(intensity_limit == 0)
    {
        /* STOP_PATTERN called here */
        if(USERIO_FP_LED_IOCTL(gfpIndicator.fd,FP_INDICATOR_STOP_PATTERN,&patternStepIndex) < 0)
        {
            /*Change needed: Should return the error condition here but after testing throughly*/
            USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"Failed to stop the pattern ");
        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_DEBUG_HIGH,"Pattern is stopped ");
        }
    }
    else
    {
        /* Stop the current pattern */
        if (USERIO_FP_LED_IOCTL(gfpIndicator.fd,FP_INDICATOR_STOP_PATTERN,&patternStepIndex) < 0)
        {
            /*Change needed: Should return the error condition here but after testing throughly*/
            USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"Failed to stop the pattern ");
        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_DEBUG_HIGH,"Pattern is stopped ");
        }

        /* Get the spin led pattern capabilities */
        rval = USERIO_FP_LED_IOCTL(gfpIndicator.fd, FP_INDICATOR_GET_PATTERN_CAPS , &PatternCaps);
        if(rval < 0)
        {
            USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"FP_INDICATOR_GET_PATTERN_CAPS USERIO_FP_LED_IOCTL failed errno = %d ", errno);
            return NOT_OK;
        }

        USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_DEBUG_HIGH,"Number of Fixed Patterns : %d Max Patterns : %d. Programmable Patterns =%d ",
                PatternCaps.numFixedPatterns,PatternCaps.numPatternsMax,(PatternCaps.numPatternsMax-PatternCaps.numFixedPatterns));

        /* If numFixedPatterns < numPatternsMax then the remaining patterns are programmable patterns */
        isFixedPattern = TRUE;
        if (PatternCaps.numFixedPatterns < PatternCaps.numPatternsMax)
        {
            if ((cdiLED >= PatternCaps.indicatorIndexStart) && (cdiLED <= PatternCaps.indicatorIndexEnd))
            {
                isFixedPattern = FALSE;
                IndicatorCaps.indicatorIndex = cdiLED;
                rval = USERIO_FP_LED_IOCTL(gfpIndicator.fd, FP_INDICATOR_GET_CAPS, &IndicatorCaps);
                if(rval < 0)
                {
                    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"HDISetLEDRingBehaviour: FP_INDICATOR_GET_CAPS USERIO_FP_LED_IOCTL failed errno = %d ", errno);
                    return NOT_OK;
                }

                /* If its a programmable pattern, we have to set the pattern before we start the pattern */
                Indicators.state = IndicatorCaps.numStates -1;
                Indicators.luminosity = IndicatorCaps.numLuminosities - 1;
                patternEntries.indicators = &Indicators;
                patternEntries.numIndicators = 1;
                SetPattern.numPatternEntries = 1;
                SetPattern.patternEntries    = &patternEntries;
                SetPattern.patternIndex  = cdiLED;
                rval = USERIO_FP_LED_IOCTL(gfpIndicator.fd, FP_INDICATOR_SET_PATTERN, &SetPattern);
                if(rval < 0)
                {
                    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"HDISetLEDRingBehaviour: FP_INDICATOR_GET_FIXED_PATTERN_CAPS USERIO_FP_LED_IOCTL failed errno = %d ", errno);
                    return NOT_OK;
                }
            }
        }

        if (isFixedPattern)
        {
            FixedPatternCaps.patternIndex = cdiLED;
            /* If its a fixed pattern, get the fixed pattern capabilities */
            rval = USERIO_FP_LED_IOCTL(gfpIndicator.fd, FP_INDICATOR_GET_FIXED_PATTERN_CAPS, &FixedPatternCaps);
            if(rval < 0)
            {
                USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"HDISetLEDRingBehaviour: FP_INDICATOR_GET_FIXED_PATTERN_CAPS USERIO_FP_LED_IOCTL failed errno = %d ", errno);
                return NOT_OK;
            }
        }

        PatternStart.interval = PatternCaps.intervalMin; /*Need to verify*/
        PatternStart.numIterations =LED_PATTERN_ITERATIONS; /*Need to verify*/
        PatternStart.patternIndex = cdiLED;
        PatternStart.patternStepIndex = PatternCaps.numStepsPerPatternMax-1;

        /* Start the pattern */
        rval = USERIO_FP_LED_IOCTL(gfpIndicator.fd, FP_INDICATOR_START_PATTERN, &PatternStart);
        if(rval < 0)
        {
            USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"HDISetLEDRingBehaviour: FP_INDICATOR_START_PATTERN USERIO_FP_LED_IOCTL failed errno = %d ", errno);
            return NOT_OK;
        }
    }
    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_INTERNAL_EXIT,"Returned Success");
    return OK;
#else
        USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"FEATURE NOT SUPPORTED. LED pattern selected  :%d, intensity_limit = %d ",led_pattern,intensity_limit);
        return FEATURE_NOT_SUPPORTED;
#endif

}

LED_CUSTOMIZATIONS* checkForCustomization(LED_TYPE led,BOOLEAN state)
{
    int i;
    for (i=0;i<noOfLEDCustomizations;i++)
    {
        if (ledCustomizations[i].ledType == led && ledCustomizations[i].state == state)
        {
            return &ledCustomizations[i];
        }
    }
    return NULL;
}

static void customizeLED(LED_CUSTOMIZATIONS *ledCust,
                                          FPIndicatorControl *Indicators,
                                          int *numIndicators,
                                          FPIndicatorCaps *fpIndicatorCaps)
{
    int i;

    for (i=0;i<ledCust->noOfEntries;i++)
    {
        Indicators[i].indicatorIndex = ledCust->customization[i].cdiLed;
        Indicators[i].state = ledCust->customization[i].state;
        if ( ledCust->customization[i].luminosity == SHIM_USERIO_FRONTPANEL_LED_LUMINOSITY_DEFAULT)
        Indicators[i].luminosity = fpIndicatorCaps->numLuminosities-1;
        else
        Indicators[i].luminosity = ledCust->customization[i].luminosity;
    }
    *numIndicators = ledCust->noOfEntries;
}
#endif

/******************************************************************************
 * Function:      HDIActivateFrontPanelLED()
 * Inputs:         Led - Type of led (COMMAND_LED,STANDBY_LED,MAIL_LED,ALARM_LED and so on)
 *                    State - If LED has to be set or unset
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:  Front panel indicators are used convey the status of the STB.
 *                     - HDI allows up to 16 indicators.
 *                     - 4 have predefined functions:
 ******************************************************************************/
HDI_STATUS HDIActivateFrontPanelLED(LED_TYPE led, BOOLEAN  state)
{
#ifndef USR_IO_FP_LED_SUPPORTED
    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"FEATURE NOT SUPPORTED. led = %d, state = %u ",led, state);
    return FEATURE_NOT_SUPPORTED;
#else

    FPIndicatorControls fpIndicatorControls = {0};
    FPIndicatorControl Indicators[MAX_INDICATORS];
    ULONG cdiLED = -1;
    HDI_STATUS result = OK;
    int numIndicators = 1;
    int rval = OK;
    LED_CUSTOMIZATIONS *ledCust=NULL;
    int i;

    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_INTERFACE_ENTRY,"led = %d, state = %u ",led, state);

    /* Do parameter checking here */
    if (!IS_BOOL(state))
    {
        USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"Invalid parameter");
        return PARAMETER_ERROR;
    }

#ifdef SHIM_CONFIG_RECORD_LED_OFFSET_IN_VFD
    if(RECORD_LED == led)
    {
        /*CQ=>ULive01109398 - SHIM needs to emulate 'down arrow' on VFD Text Display  */
        result = SHIMDisplayFrontPanelText(state);
        if (result != OK)
        {
            USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED, SHIM_LOG_ERROR,"SHIMDisplayFrontPanelText failed while setting the state :%d",result);
        }
        USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_INTERFACE_EXIT,"Status : %d",result);
        return result;
    }
#endif /* SHIM_CONFIG_RECORD_LED_OFFSET_IN_VFD */
       /* Check if the Front panel LED device is opened or not. If it is not yet opened, we have to open it now. */
    if (gfpIndicator.fd == -1)
    {
        result = OpenLEDDevice();
        if (result !=OK)
        {
            USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"Could not open the Front Panel LED Device");
            return result;
        }
    }

    /* Get the CDI mapping for the HDI led value */
    if (getCDI_FP_LED_Value(led,&cdiLED) != OK)
    {
        USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"Not a valid LED or no mapping found. led = %d ",led);
        return HARDWARE_RESTRICTION;
    }

    memset(&Indicators[0],0,(MAX_INDICATORS*sizeof(FPIndicatorControl)));
    /* Make sure that the CDI Value is properly configured in the userio.cfg file */
    ledCust = checkForCustomization(led,state);
    if ((ledCust != NULL)  || ((cdiLED != -1) && (cdiLED < gfpIndicator.count)))
    {

        if(rval == -1)
        {
            USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"FP_INDICATOR_GET_CAPS failed errno = %d ", errno);
        }
        else
        {
	        if(gMapCommandLedToStandby)
                {
                    if(STANDBY_LED== led)
                    {
                        gRemote.command_led_prevState = state;
                    }
                }
            USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_DEBUG_HIGH,"gfpIndicator CAPS = {\n  indicatorIndex=%u,\n  numStates=%u,\n  numLuminosities=%u\n  } ",
                    g_stFpIndicatorCaps[ led ].indicatorIndex, g_stFpIndicatorCaps[ led ].numStates, g_stFpIndicatorCaps[ led ].numLuminosities);

            if(ledCust)
            {
                USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_DEBUG_HIGH," LED CUSTOMIZATION available ");
                customizeLED(ledCust,Indicators,&numIndicators,&g_stFpIndicatorCaps[ led ]);
            }
            else
            {
                Indicators[0].indicatorIndex = cdiLED;
                Default_Standby_Customization(led, Indicators, &numIndicators, &g_stFpIndicatorCaps[ led ], state);
                numIndicators = 1;
            }

#ifdef USR_IO_IR_SUPPORTED
            /*Disable/Enable the auto command based on the configuration*/
            if ((STANDBY_LED == led) && (TRUE == state) && (TRUE == gDisableAutoCmdAtStandby))
            {
				/*This condition added to check wheather current STB status is active_mode or not.*/
				if (gIsStandbyTrans == FALSE)
				{
					gCurrentAutoCmdState = gRemote.ShowCommandLED;
					if (TRUE == gRemote.ShowCommandLED)
					{
						gRemote.ShowCommandLED = FALSE;
						USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_DEBUG_HIGH,"setting gRemote.ShowCommandLED:%d at Entering Standby",gRemote.ShowCommandLED );
					}
					/*Update this standby status only when STB is going for standby_mode*/
					gIsStandbyTrans = TRUE;
				}
            }
            else if ((STANDBY_LED == led) && (FALSE == state) \
             && (TRUE == gDisableAutoCmdAtStandby) )
            {
				if ( TRUE == gCurrentAutoCmdState )
				{
					gRemote.ShowCommandLED = TRUE;
					USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_DEBUG_HIGH,"setting gRemote.ShowCommandLED:%d at wake up from Standby",gRemote.ShowCommandLED );
				}
				/*Update this standby status only when STB is going for active_mode*/
				gIsStandbyTrans = FALSE;
            }
#endif/*USR_IO_IR_SUPPORTED*/

              /* Set the state of the various indicators */
            /*SHIMSetIndicatorState(&Indicators,fpIndicatorCaps,led,state,&numIndicators);*/
            USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_DEBUG_HIGH," LED States to be applied for LED_TYPE : %d, State : %d ", led, state);
            for (i=0;i<numIndicators;i++)
            {
                USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_DEBUG_HIGH," Indicator Index : %d, State : %d, Luminosity : %d",Indicators[i].indicatorIndex,Indicators[i].state,Indicators[i].luminosity);
            }

            fpIndicatorControls.indicators = &Indicators[0];
            fpIndicatorControls.numIndicators = numIndicators;

            /* Now set the state and luminosity of the FP Indicator */
            rval = USERIO_FP_LED_IOCTL(gfpIndicator.fd, FP_INDICATOR_CONTROL, &fpIndicatorControls);
            if(rval == -1)
            {
                USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"HDIActivateFrontPanelLED: FP_INDICATOR_CONTROL failed errno = %d ", errno);
                return NOT_OK;
            }
            else
            {
                USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_DEBUG_HIGH,"HDIActivateFrontPanelLED: Set indicator  to state , luminosity ");
#ifdef SHIM_CONFIG_PANORAMA_SUPPORT
            if(SHIMPanoramaUpdateParam(PAN_PARAM_S_PANEL_LED_i_STATE, led, (void *)&state)==OK)
            {
                USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_DEBUG_HIGH," SHIMPanoramaTotalDiagInstance was successful");
            }
            else
            {
                USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"SHIMPanoramaTotalDiagInstance failed ERROR NO is %d ", errno);
            }
#endif /*  SHIM_CONFIG_PANORAMA_SUPPORT */
            }
        }
    }

    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_INTERFACE_EXIT,"Status : %d",rval);
    return rval;
#endif
}

/******************************************************************************
 * Function:      HDIActivateFrontPanelLEDEx()
 * Inputs:         Led - Type of led (COMMAND_LED,STANDBY_LED,MAIL_LED,ALARM_LED and so on)
 *                    State - If LED has to be set or unset
 *                       Color - color of LED when state is set
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:  Front panel indicators are used convey the status of the STB.
 *                     - HDI allows up to 16 indicators.
 *                     - 4 have predefined functions:
 ******************************************************************************/
HDI_STATUS HDIActivateFrontPanelLEDEx(LED_TYPE led, BOOLEAN  state, unsigned int color)
{

#ifndef USR_IO_FP_LED_SUPPORTED
    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED, SHIM_LOG_ERROR, "FEATURE NOT SUPPORTED. led = %d, state = %u color = 0x%x ",led, state, color);
    return FEATURE_NOT_SUPPORTED;
#else
    FPIndicatorControlsEx fpIndicatorControlsEx = {0};
    FPIndicatorControlEx IndicatorsEx[MAX_INDICATORS];
    ULONG cdiLED = -1;
    HDI_STATUS result = OK;
    int numIndicators = 1;
    int rval = OK;
    LED_CUSTOMIZATIONS *ledCust = NULL;
    int i;

    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED, SHIM_LOG_INTERFACE_ENTRY, "led = %d, state = %u color = 0x%x ",led, state, color);

    /* Do parameter checking here */
    if (!IS_BOOL(state))
    {
        USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED, SHIM_LOG_ERROR, "Invalid parameter");
        return PARAMETER_ERROR;
    }

    /* Check if the Front panel LED device is opened or not. If it is not yet opened, we have to open it now. */
    if (gfpIndicator.fd == -1)
    {
        result = OpenLEDDevice();
        if (result !=OK)
        {
            USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED, SHIM_LOG_ERROR, "Could not open the Front Panel LED Device");
            return result;
        }
    }

    /* Get the CDI mapping for the HDI led value */
    if (getCDI_FP_LED_Value(led, &cdiLED) != OK)
    {
        USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED, SHIM_LOG_ERROR, "Not a valid LED or no mapping found. led = %d ", led);
        return HARDWARE_RESTRICTION;
    }

    memset(&IndicatorsEx[0], 0, (MAX_INDICATORS*sizeof(FPIndicatorControlEx)));

    /* Make sure that the CDI Value is properly configured in the userio.cfg file */
    ledCust = checkForCustomization(led, state);
    if ((ledCust != NULL)  || ((cdiLED != -1) && (cdiLED < gfpIndicator.count)))
    {

        if(rval == -1)
        {
            USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED, SHIM_LOG_ERROR, "FP_INDICATOR_GET_CAPS failed errno = %d ", errno);
        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED, SHIM_LOG_DEBUG_HIGH, "gfpIndicator CAPS = {\n  indicatorIndex=%u,\n  numStates=%u,\n  numLuminosities=%u\n  } ",
                    g_stFpIndicatorCaps[ led ].indicatorIndex, g_stFpIndicatorCaps[ led ].numStates, g_stFpIndicatorCaps[ led ].numLuminosities);

            IndicatorsEx[0].indicatorIndex = cdiLED;
            if (state == TRUE)
            {
                IndicatorsEx[0].state = g_stFpIndicatorCaps[led].numStates -1;
                IndicatorsEx[0].luminosity = g_stFpIndicatorCaps[led].numLuminosities -1;
            }
            else
            {
                IndicatorsEx[0].state = 0;
                IndicatorsEx[0].luminosity = 0;
            }
            numIndicators = 1;
            IndicatorsEx[0].colour = color;

            /* Set the state of the various indicators */
            /*SHIMSetIndicatorState(&Indicators,fpIndicatorCaps,led,state,&numIndicators);*/
            USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_DEBUG_HIGH," LED States to be applied for LED_TYPE : %d, State : %d Color : %x cdiLED : %d ", led, state, color,cdiLED);
            for (i=0; i<numIndicators; i++)
            {
                USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_DEBUG_HIGH," Indicator Index : %d, State : %d, Luminosity : %d",IndicatorsEx[i].indicatorIndex,IndicatorsEx[i].state,IndicatorsEx[i].luminosity);
            }

            fpIndicatorControlsEx.indicators = &IndicatorsEx[0];
            fpIndicatorControlsEx.numIndicators = numIndicators;

            /* Now set the state and luminosity of the FP Indicator */
            rval = USERIO_FP_LED_IOCTL(gfpIndicator.fd, FP_INDICATOR_CONTROL_EX, &fpIndicatorControlsEx);
            if(rval == -1)
            {
                USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"HDIActivateFrontPanelLED: FP_INDICATOR_CONTROL failed errno = %d ", errno);
                return NOT_OK;
            }
            else
            {
                USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_DEBUG_HIGH,"HDIActivateFrontPanelLED: Set indicator  to state , luminosity ");
            }
        }
    }

    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_INTERFACE_EXIT,"Status : %d",rval);
    return rval;
#endif
}


/******************************************************************************
 * Function:      HDISetLEDRingBehaviour()
 * Inputs:         LED Pattern, intensity.
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:  SetSpinLed Ring pattern
 ******************************************************************************/
HDI_STATUS HDISetLEDRingBehaviour(HDI_LED_PATTERN led_pattern, UBYTE intensity_limit)
{


#ifndef USR_IO_FP_LED_SUPPORTED
    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"FEATURE NOT SUPPORTED. LED pattern selected  :%d, intensity_limit = %d ",led_pattern,intensity_limit);
    return FEATURE_NOT_SUPPORTED;
#else
    HDI_STATUS Status;
    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_INTERFACE_ENTRY,"LED pattern selected  :%d, intensity_limit = %d ",led_pattern,intensity_limit);

    Status = SHIM_SetLEDRingBehaviour ( led_pattern, intensity_limit );

    if ( OK != Status )
    {
       USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"Set LED Ring Pattern Failed() %d",Status);
    }
    else
    {
       USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_DEBUG_HIGH,"Set LED Ring Pattern Success() %d",Status);
        /*
        * Ring LED ring patter is tracked here to make use when getting caps from LED,When getting the LED caps the
        * ring patter should not be running
        */
        if (  0 == intensity_limit )
        {
            USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_DEBUG_HIGH,"Intensity limit set to zero %d",Status);
        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_DEBUG_HIGH,"Intensity limit set to led_pattern:%d  Intensity_limit:%d  Status:%d",led_pattern,intensity_limit,Status);
        }
    }
    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_INTERFACE_EXIT,"Status: %d",Status);
    return Status;
#endif
}

static void Default_Standby_Customization(LED_TYPE led,
                                          FPIndicatorControl *Indicators,
                                          int *numIndicators,
                                          FPIndicatorCaps *fpIndicatorCaps,
                                          BOOLEAN state)
{

    if (state == TRUE)
    {
        Indicators[0].state = fpIndicatorCaps->numStates -1;
        Indicators[0].luminosity = fpIndicatorCaps->numLuminosities -1;
    }
    else
    {
        Indicators[0].state = 0;
        Indicators[0].luminosity = 0;
    }
}

#ifdef FP_LED_BREATH_SUPPORT

static HDI_STATUS SHIM_SetLEDBreathing( SHIM_FP_LED_BREATH_EVENT event, LED_BREATH * led_breath)
{
    SHIM_FP_LED_Payload_t payload ;
    OSMsg *msg;
    HDI_STATUS status = NOT_OK;
    UBYTE os_err;

    switch ( event )
    {
        case SHIM_FP_LED_BREATH_EVENT_START:
        {
            if( f_fp_led_breath_state == SHIM_FP_LED_BREATH_STATE_STOPPED )
            {
                msg = OSGetMsgBuffer(sizeof(payload), &os_err);
                if (os_err == OS_NO_ERR)
                {
                    payload.led_breath = led_breath;
                    memcpy(msg->msg_pl, &payload, sizeof(payload));

                    f_fp_led_breath_state = SHIM_FP_LED_BREATH_STATE_START;

                    os_err = OSQPost(FP_LED_QUEUE, msg, OSGetTaskID(), FP_LED_PRIORITY, event);
                    if(os_err != OS_NO_ERR)
                    {
                        USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"led_breath: Failed to post FP_LED_QUEUE, err: 0x%x",os_err);
                        OSFreeMsgBuffer(msg);
                        f_fp_led_breath_state = SHIM_FP_LED_BREATH_STATE_STOPPED;
                    }
                    else
                    {
                        USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_DEBUG_HIGH,"led_breath: Posted event: 0x%x, breath[%#x]",event, led_breath);
                        OSSemPend(f_sem_FP_LED_Breath, OS_NO_TIMEOUT, &os_err);/* wait for breath to start */
                        if( (os_err == OS_NO_ERR) && ( f_fp_led_breath_state == SHIM_FP_LED_BREATH_STATE_STARTED ) )
                        {
                            USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_DEBUG_HIGH,"led_breath: started");
                            status = OK;
                        }
                        else
                        {
                            USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"led_breath: state %d sem wait failed  os_err = %d",f_fp_led_breath_state,os_err);
                            f_fp_led_breath_state = SHIM_FP_LED_BREATH_STATE_STOPPED;
                        }
                    }
                }
                else
                {
                    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"led_breath: OSGetMsgBuffer failed  returned = %d",os_err);
                }
            }
            else
            {
                USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"led_breath: Not in proper state %d",f_fp_led_breath_state);
            }
        }
            break;

        case SHIM_FP_LED_BREATH_EVENT_STOP:
        {
            if( f_fp_led_breath_state == SHIM_FP_LED_BREATH_STATE_STARTED )
            {
                f_fp_led_breath_state = SHIM_FP_LED_BREATH_STATE_STOP;
                OSSemPend(f_sem_FP_LED_Breath, OS_NO_TIMEOUT, &os_err);/* wait for breath to stop */
                if( (os_err == OS_NO_ERR) && ( f_fp_led_breath_state == SHIM_FP_LED_BREATH_STATE_STOPPED ) )
                {
                    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_DEBUG_HIGH,"led_breath: stopped");
                    status = OK;
                }
                /* To maintain the static LED status after stop */
                HDIActivateFrontPanelLED(COMMAND_LED, FALSE);
            }
            else if ( f_fp_led_breath_state == SHIM_FP_LED_BREATH_STATE_STOPPED )
            {
                /* Already in stopped state */
                status = OK;
            }
        }
            break;

        default:
            USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_ERROR,"led_breath: Invalid FP LED event :%d ",msg->msg_ev);
            break;

    }
    return status;
}

/******************************************************************************
 * Function:      HDISHIM_SetLEDBreathing ()
 * Inputs:         LED Pattern, state.
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:  Set Led Breathing
 ******************************************************************************/
HDI_STATUS HDISHIM_SetLEDBreathing (HDI_LED_PATTERN led_pattern, BOOLEAN state)
{
    HDI_STATUS Status = OK;
    LED_BREATH *led_breath = NULL;
    UBYTE      os_err;

    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_INTERFACE_ENTRY,"LED pattern selected  :%d, state = %d ",led_pattern,state);

    /* Do parameter checking here */
    if (!IS_BOOL(state))
    {
        USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"Invalid parameter");
        Status = PARAMETER_ERROR;
    }
    else if( NULL == fp_breath_state_sem)
    {
        USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"Invalid sem");
        Status = NOT_OK;
    }
    else
    {
        OSSemPend(fp_breath_state_sem, OS_NO_TIMEOUT, &os_err);/* Lock */
        if(os_err != OS_NO_ERR)
        {
            USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"breath sem wait failed os_err %u",os_err);
            Status = NOT_OK;
        }
        else
        {
            /* Check if the Front panel LED device is opened or not. If it is not yet opened, we have to open it now. */
            if(gfpIndicator.fd == -1)
            {
                Status = OpenLEDDevice();
                if (Status !=OK)
                {
                    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"Could not open the Front Panel LED Device");
                }
            }

            if (Status == OK )
            {

               /* STOP_PATTERN/Stop the current pattern called here */
                if( OK != ( Status = SHIM_SetLEDBreathing( SHIM_FP_LED_BREATH_EVENT_STOP, led_breath ) ) )
                {
                    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"Failed to stop the pattern ");
                }

                if( (state == TRUE) && (Status == OK ) )
                {
                    /* Get the CDI mapping for the hdi pattern */
                    if( NULL == ( led_breath = GetLedBreathPatten(led_pattern) ) )
                    {
                        USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"Not a valid LED or no mapping found. led_pattern = %d ",led_pattern);
                        Status = NOT_OK;
                    }
                    else if( OK != ( Status = SHIM_SetLEDBreathing( SHIM_FP_LED_BREATH_EVENT_START, led_breath ) ) )
                    {
                        USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"Failed to start the pattern ");
                    }
                    else
                    {
                        USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_DEBUG_HIGH,"Pattern is started ");
                    }
                }
            }
            OSSemPost(fp_breath_state_sem);/* unlock */
        }
    }

    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_INTERNAL_EXIT,"Returned Status %#X",Status);
    return Status;
}

void SHIM_LedBreathing  ( LED_BREATH *led_breath )
{
    int32_t                     time_breath = 0;
    bool                        breathsleep_var = false;
    int32_t                     colour;
    int32_t                     luminosity;
    int32_t                     colour_luminosity[MAX_LED_CUSTOMIZATIONS];
    int32_t                     colour_luminosity_range[MAX_LED_CUSTOMIZATIONS];
    int32_t                     colour_refresh_time[MAX_LED_CUSTOMIZATIONS];
    int32_t                     colour_time[MAX_LED_CUSTOMIZATIONS];
    int32_t                     colour_up[MAX_LED_CUSTOMIZATIONS];
    int32_t                     Max_luminosity[MAX_LED_CUSTOMIZATIONS];
    int32_t                     Min_luminosity[MAX_LED_CUSTOMIZATIONS];
    bool                        update_indicator_ctrl;
    FPIndicatorControls         fpIndicatorControls;
    FPIndicatorControl          Indicators[MAX_INDICATORS];
    int32_t                     steps = 1; /* minimum delay in ms */

    if( f_fp_led_breath_state == SHIM_FP_LED_BREATH_STATE_START )
    {
        f_fp_led_breath_state = SHIM_FP_LED_BREATH_STATE_STARTED;
        OSSemPost(f_sem_FP_LED_Breath);/* signal for start breath */

        fpIndicatorControls.indicators      = &Indicators[0];
        fpIndicatorControls.numIndicators   = 0;

        for ( colour = 0; colour < led_breath->noOfEntries; colour++ )
        {
            Max_luminosity[colour] = led_breath->customization_breath[colour].max_luminosity;
            Min_luminosity[colour] = led_breath->customization_breath[colour].min_luminosity;
            /* calculate each colour luminosity range from max min luminosity */
            colour_luminosity[colour] = colour_luminosity_range[colour] = (Max_luminosity[colour] - Min_luminosity[colour]);

            /* calculate each colour luminosity refresh step time from colour rane and breath up time */
            if( colour_luminosity_range[colour] > 0 )
            {
                colour_refresh_time[colour] = led_breath->breath_up_time_in_ms / colour_luminosity_range[colour];
                /* refresh time should be in positive range */
                if( colour_refresh_time[colour] > 0 )
                {
                    /* find the minimum step time for refresh */
                    if( steps == 1 )
                    {
                        steps = colour_refresh_time[colour];
                    }
                    else if( steps > colour_refresh_time[colour] )
                    {
                        steps = colour_refresh_time[colour];
                    }
                }
                else
                {
                    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"refresh time should not be zero!!! idx:%u breath time:%u range:%u"
                        ,colour
                        ,led_breath->breath_up_time_in_ms
                        ,colour_luminosity_range[colour]);
                }
            }
            else
            {
                colour_refresh_time[colour] = 0;
            }
            colour_time[colour]                 = 0;
            colour_up[colour]                   = 0;
            Indicators[colour].indicatorIndex   = led_breath->customization_breath[colour].cdiLed;
            Indicators[colour].state            = false;
            Indicators[colour].luminosity       = 0;
            fpIndicatorControls.numIndicators++;
        }

        while( f_fp_led_breath_state == SHIM_FP_LED_BREATH_STATE_STARTED )
        {
            update_indicator_ctrl = false;

            for ( colour = 0; colour < led_breath->noOfEntries; colour++ )
            {
                if(Max_luminosity[colour] == 0)
                {
                    if( Indicators[colour].luminosity != 0 )
                    {
                        Indicators[colour].state =  false;
                        Indicators[colour].luminosity = 0;
                        update_indicator_ctrl = true;
                    }
                }
                else if(colour_luminosity_range[colour] >= 0)
                {
                    if(colour_time[colour] >= colour_refresh_time[colour] )
                    {
                        luminosity = Min_luminosity[colour] + colour_luminosity[colour];

                        if( Indicators[colour].luminosity != luminosity )
                        {
                            Indicators[colour].state =  (luminosity != 0) ? true : false;;
                            Indicators[colour].luminosity = luminosity;
                            update_indicator_ctrl = true;
                        }

                        if(colour_up[colour] == 0)
                        {
                            if(colour_luminosity[colour] == 0)
                                colour_up[colour] = 1;
                            else
                                colour_luminosity[colour]--;
                        }
                        else
                        {
                            if(colour_luminosity[colour] == colour_luminosity_range[colour])
                                colour_up[colour] = 0;
                            else
                                colour_luminosity[colour]++;
                        }
                        colour_time[colour] = colour_time[colour] - colour_refresh_time[colour];
                    }
                }
                colour_time[colour] += steps;
            }
            /* Flag used to update only if new luminosity changes updated for any colour */
            if( true == update_indicator_ctrl )
            {
                /* Now set the state and luminosity of the FP Indicator */
                if( -1 == USERIO_FP_LED_IOCTL(gfpIndicator.fd, FP_INDICATOR_CONTROL, &fpIndicatorControls))
                {
                    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"FP_INDICATOR_CONTROL failed errno = %d ", errno);
                }
            }

            time_breath += steps;
            if( f_fp_led_breath_state == SHIM_FP_LED_BREATH_STATE_STARTED )
                usleep( steps * 1000 ); //ms
            else
                break;

            if( time_breath > led_breath->breath_up_time_in_ms )
            {
                time_breath = 0;
                if(breathsleep_var)
                {
                    breathsleep_var = false;
                }
                else
                {
                    for ( colour = 0; colour < led_breath->noOfEntries; colour++ )
                    {
                        colour_up[colour] = 1;
                    }

                    if( f_fp_led_breath_state == SHIM_FP_LED_BREATH_STATE_STARTED )
                        usleep(led_breath->sleep_time_in_ms * 1000 ); //ms
                    else
                        break;
                    breathsleep_var = true;
                }
            }
        }
    }

    if( f_fp_led_breath_state == SHIM_FP_LED_BREATH_STATE_STOP)
    {
        for ( colour = 0; colour < led_breath->noOfEntries; colour++ )
        {
            Indicators[colour].state            = false;
            Indicators[colour].luminosity       = 0;
        }
        /* Now set the state and luminosity of the FP Indicator */
        if( -1 == USERIO_FP_LED_IOCTL(gfpIndicator.fd, FP_INDICATOR_CONTROL, &fpIndicatorControls))
        {
            USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"FP_INDICATOR_CONTROL failed errno = %d ", errno);
        }

        f_fp_led_breath_state = SHIM_FP_LED_BREATH_STATE_STOPPED;
        OSSemPost(f_sem_FP_LED_Breath);/* signal for stop breath */
    }

    return ;
}
#endif /* FP_LED_BREATH_SUPPORT */


