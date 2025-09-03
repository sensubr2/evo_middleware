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
 *  File Name           :  shim_fpkeys.c
 *  Author               :
 *  Originated          :  16/10/2008
 *
 *  Description         :  Implementation of Front Panel Keys (Input Device)
 *
 ******************************************************************************
 *  Modification History  (Ref. CVS for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:                             $$Date:                                    $
 *  $Revision:   1.1  $$Author:   Sridhar Gaddam  $$Date:   Oct 16 2008 19:09:29  $
 *******************************************************************************/
/*
CQ=>ULive00603151 Front Panel Multiple Key Handling.
CQ=>ULive00666698  - Enabling Pass Through Key Handling feature in SHIM 2.0 - v1.23
CQ=>ULive00790375-Control the maximum number of multiple FP key press handling - v1.62
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72
CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81
CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87
CQ=>ULive00990377 - Shim enhancement to support Front Panel  Multi Key - v2.17
CQ=>ULive01002483 - Enabling Passthrough support for FP breaks in SHIM (compilation error)-v2.19
CQ=>ULive01105670:SHIM support for handling the key events from companion devices v2.37
CQ=>ULive00992679 - Compilation error without USR_IO_FP_LED_SUPPORTED v2.37
CQ=>ULive01274982 - Close funtions needs to be implemenated for CDI devices opened by SHIM - v2.82
CQ=>ULive01283782 - SHIM 2.0 changes to support Power Management Feature - v2.94
CQ=>ULive01467869 Post a new key event with key state as repeat to Core. - Initial changes done v3.29_CI_261
CQ=>ULive01467869=>Post a new key event with key state as repeat to Core v3.36_CI_268
CQ=>ULive01267629 - Implement the PIP feature in SHIM CI_284 (warnings removed)
CQ=>ULive01467869=>Post a new key event with key state as repeat to Core v3.55_CI_288
CQ=>ULive01489549 -collapsed key handling support in SHIM [Posting Repeat Key Event] v3.57_CI_290
CQ=>ULive01928900 - Front panel IR indicator glows while front panel key pressed continuously - CI_420
CQ=>ULive01952651 - Front panel LED behavior is incorrect CI_457
*/

#include "shim_usrio_priv.h"



/******************************************************************************
 *  Variable declaration
 *******************************************************************************/
#ifdef USR_IO_FP_KEYS_SUPPORTED
SHIM_USERIO_FP_DEVICE gFrontPanel;
#define KEY_FP_BUF_SIZE       (128)
#endif



/* group key to be notified to core*/
extern HDI_PL_FP_KEY_GROUP groupKey;

/*stores all the multi key combinations for a project*/
extern int **multikey;

/*max numbers of keys in any of the mutlikey combination supported*/
extern int  maxKeysInMultiKey;

/*Max number of multikey combinations in the project*/
extern int  maxMultiKeyCombinations;
extern int    numKeysPressed;
extern int numFPKeysPressed;

/*Poll time for the second key in a multikey group, default is 50ms */
extern int multikeypolltime;
extern bool  keyDown;
extern ULONG       hdiKey;
extern ULONG       *pPayload;
extern char        hdiKey_string[USR_O_STR_LEN];
extern bool keyEventPosted ;

/* For debugging purpose, if we are interested in printing the key pressed, we can do so by
using the configuration file userio.cfg by setting HDI_CHANNEL_CHANGE_DBG=1. If this flag is set,
then key_Debug_State will be set to TRUE  during UIOInit*/
extern BOOLEAN key_Debug_State;
extern bool shimHandlesMultiKey;

#ifdef USR_IO_FP_KEYS_SUPPORTED

extern SHIM_USERIO_IR_DEVICE gRemote;
extern BOOLEAN gMapCommandLedToStandby;
extern BOOLEAN gIsStandbyTrans;

/******************************************************************************
 *  Function Prototypes
 *******************************************************************************/
void processFPKey(struct pollfd *pollfds,int *poll_timer);
HDI_STATUS OpenFPDevice(void);
extern HDI_STATUS getHDI_FP_KeyValue(unsigned short cdiKey,unsigned long *pHdiKey, char *hdiString);
HDI_STATUS SHIMCloseFPInputDevice(void);
void SHIM_BlinkCommandLED(void);
static void SHIM_Delay(uint32_t delay);
HDI_STATUS SHIM_MultiBlinkLED(LED_TYPE ledtype, UBYTE no_times);


/******************************************************************************
 * Function:      OpenFPDevice()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:  Open the FP device and configure the necessary mode.
 ******************************************************************************/
HDI_STATUS OpenFPDevice(void)
{
    int rval;
    HDI_STATUS result=OK;

    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_INTERNAL_ENTRY," ");

    /* Open User Input Front Panel */
    gFrontPanel.fd = USERIO_IR_FP_KEY_OPEN(USER_IN_FP, O_RDONLY);
    if (gFrontPanel.fd == -1)
    {
        if (errno == ENOENT)
        {
            /* if device is not available, still proceed */
            result = OK;
        }
        else
        {
            result = NOT_OK;
        }
        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"Open USER_IN_FP failed, errno = %d ", errno);
    }
    else
    {
        /* Get the capabilities supported by the FP device */
        gFrontPanel.IsActive = TRUE;
        rval = USERIO_IR_FP_KEYS_IOCTL(gFrontPanel.fd, USER_INPUT_GET_CAPS, &gFrontPanel.supportedModes);
        if(rval == -1)
        {
            USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"UserInput Get Caps Failed for FrontPanel, errno = %d ", errno);
        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"UserInput Supported Modes = 0x%x ", gFrontPanel.supportedModes);

            /* Check if the FP driver supports cooked events */
            if(gFrontPanel.supportedModes & USER_INPUT_MODE_COOKED)
            {
                /* IRDevice supports COOKED events. We are interested in COOKED mode only */
                gFrontPanel.mode = USER_INPUT_MODE_COOKED;
                /* Configure the device with the specified mode */
                rval = USERIO_IR_FP_KEYS_IOCTL(gFrontPanel.fd, USER_INPUT_CONFIGURE, &gFrontPanel.mode);
                if(rval == -1)
                {
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"UserInput Config Failed, errno = %d ", errno);
                }
                else
                {
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"UserInput Mode %d ", gFrontPanel.mode);
                }
            }
        }
    }

    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_INTERNAL_EXIT,"Status = %d",result);
    return result;
}

/******************************************************************************
 * Function:      SHIMCloseFPInputDevice
 * Inputs:        None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will close the FP Input device.
 ******************************************************************************/

HDI_STATUS SHIMCloseFPInputDevice(void)
{

    HDI_STATUS usRetVal=OK;

    usRetVal = USERIO_IR_FP_KEY_CLOSE(gFrontPanel.fd);
    if(usRetVal != 0)
    {
        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"Failed to Close FP Input Device ");
        usRetVal = NOT_OK;

    }
    else
    {
        gFrontPanel.fd = -1;
        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"CLOSED FP Input Device Successfully");
    }

    return usRetVal;
}

static void SHIM_Delay(uint32_t delay)
{
#ifdef SHIM_CONFIG_LED_CONTEXT_SWITCH_OFF
    uint32_t elapsed_time  = OSTimeGet() + delay;

    while(elapsed_time >= OSTimeGet()) ;
#else
    OSTimeDly(delay);
#endif /* SHIM_LED_CONTEXT_SWITCH_OFF */

}

void SHIM_BlinkCommandLED(void)
{
    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_DEBUG_HIGH,"SHIM_BlinkCommandLED Interval = %u ShowCommandLED [%u] ", gRemote.commandLEDBlinkingInterval, gRemote.ShowCommandLED);

    if (gRemote.ShowCommandLED)
    {
        if( gMapCommandLedToStandby)
        {
            if(gRemote.command_led_prevState ==FALSE)
            {
               HDIActivateFrontPanelLED(COMMAND_LED, TRUE);
               SHIM_Delay(gRemote.commandLEDBlinkingInterval);
               HDIActivateFrontPanelLED(COMMAND_LED, FALSE);
            }
            else
            {
                HDIActivateFrontPanelLED(COMMAND_LED, FALSE);
                SHIM_Delay(6);
                HDIActivateFrontPanelLED(COMMAND_LED, TRUE);
            }
        }
        else
        {
            HDIActivateFrontPanelLED(COMMAND_LED, TRUE);
            SHIM_Delay(gRemote.commandLEDBlinkingInterval);
            HDIActivateFrontPanelLED(COMMAND_LED, FALSE);
        }
    }
}

/******************************************************************************
 * Function:      SHIM_MultiBlinkLED
 * Inputs:         ledtype   - Type of led (COMMAND_LED,STANDBY_LED,MAIL_LED,ALARM_LED and so on)
 *                    no_times - Number of times to blink LED
 * Ouputs:        None
 * Returns:       Api call status (OK or NOT_OK)
 * Description:  Blink LED mutiple times based on the time interval mentioned in userIO.cfg file.
 ******************************************************************************/
HDI_STATUS SHIM_MultiBlinkLED(LED_TYPE ledtype, UBYTE no_times)
{
    uint8_t i;
    uint8_t status=OK;

    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_DEBUG_HIGH,"MultiBlink ledtype = %d, no_times = %u Interval = %u standby [%u]  ShowCommandLED [%u]",ledtype, no_times, gRemote.commandLEDBlinkingInterval,gIsStandbyTrans, gRemote.ShowCommandLED );

    if ( gRemote.ShowCommandLED)
    {
        switch(ledtype)
        {
            case COMMAND_LED:
            case PRIVATE_LED_1:
            for(i=0;i<no_times;i++)
            {
               HDIActivateFrontPanelLED(ledtype, TRUE);
               SHIM_Delay(gRemote.commandLEDBlinkingInterval);
               HDIActivateFrontPanelLED(ledtype, FALSE);
               /* Skip the delay for last iteration */
               if (i<(no_times-1))
               SHIM_Delay(gRemote.commandLEDBlinkingInterval);
            }
            break;

            default:
               status = NOT_OK;
               USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR," Error ledtype = %d, no_times = %u Interval = %u ",ledtype, no_times, gRemote.commandLEDBlinkingInterval);
            break;
        }

        /* In order to avoid/Fix TMS event notifications override the Standby LED indication. (Due to it's asynchronous execution nature).
         * TODO - As of now handled for standby key only as further may required to handle for other use case/states also.
         */
        if( gIsStandbyTrans==TRUE)
            HDIActivateFrontPanelLED(STANDBY_LED, TRUE);

   }
   else
   {
        USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_ERROR,"MultiBlink ledtype = %d ShowCommandLED = %u, gMapCommandLedToStandby = %u ",ledtype, gRemote.ShowCommandLED, gMapCommandLedToStandby);
        status = NOT_OK;
   }

   return status;
}

/******************************************************************************
 * Function:      processFPKey()
 * Inputs:         poll structure and poll time.
 * Ouputs:        poll_timer
 * Returns:       None
 * Description:  Inform the core about the FP Key pressed.
 ******************************************************************************/
#ifdef PASS_THROUGH_KEY_HANDLING
void processFPKey(struct pollfd *key_fd,int *poll_timer)
{
    int                  rval;
    OS_STATUS    os_status;
    uint8_t            buf[KEY_FP_BUF_SIZE];
    void                *pBuf = buf;
    uint16_t          cdiKey,currentMultiKey = 0;
    uint32_t          rawCdiKey;
    int                 numKeys = 0;
    HDI_PL_KEY_HCI payload;
    bool    prevKeydown = true,waitForMultiKey = FALSE;
    int     multiKeyPressed = 0;
    int     i,j;
    keyDown = false;

    payload.input_source = HCI_FRONT_PANEL;

    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_INTERNAL_ENTRY," ");

/* If Key Down event, do not post immediately.
    Parse all the events received from the driver, and for all the keydown events send them as a group key.
    If there is only a single key down event, post it using the new HDI_EV_KEY_HCI event
    If key up is received, then post the key immediately.  */

    rval = read(key_fd->fd, pBuf, KEY_FP_BUF_SIZE); /* defaults to BLOCKING read() */
    if(rval == -1)
    {
        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR, "*E*, User Input - Key read() failed, errno = %d\n", errno);
    }
    else
    {
        /* Check if we read atleast one key. The size of each key is 4 bytes */
        if(rval >= KEY_SIZE)
        {
            USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"numKeys read [%d]\n", (rval/KEY_SIZE));
             /*if shim handles Multi Key " numKeysPressed "  cant be made zero as it has the total number of keys pressed for a multi-key*/
            if(!shimHandlesMultiKey || keyEventPosted == TRUE)
            {
                    numKeysPressed=0;
            }

            for (numKeys = 0,multiKeyPressed =0;
            (numKeys < (rval/KEY_SIZE)) && (numKeys < MAX_NUMBER_OF_MULTIPLE_KEY_PRESS);
            numKeys++)
            {
                /* Get the key */
                rawCdiKey = *(uint32_t *)((uint32_t*)pBuf+numKeys);

                /* CDI key is stored in the first 16 bits of the keymap buffer */
                cdiKey = rawCdiKey & CDI_KEY_MASK;
                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"processFPKey: raw cdiKey = %#x\n", rawCdiKey);

                if(getHDI_FP_KeyValue(cdiKey, &hdiKey, hdiKey_string) != OK)
                {
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR, "processFPKey: not able to find mapping of FP key\n");
                    continue;
                }

                /* Set the HDI key in the group Key Payload */
                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"FP Key  :%x\n", hdiKey);

                /* Check if the key is key down event or key up event */
                if(rawCdiKey & KEY_DOWN_MASK)
                {
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"numKeysPressed[%d]\n", numKeysPressed);
                    keyEventPosted = FALSE;
                    groupKey.event_name[numKeysPressed] = hdiKey;
                    numKeysPressed++;
                    /* Set the payload. This is to be used incase of single key press*/
                    payload.button_state = HCI_KEY_DOWN;
                    payload.button_pressed = hdiKey;
                    /* Incase of FP, it is possible to get two key down events at the same time.
                    Ex: For resetting the device to factory defaults. */
                    if (prevKeydown == TRUE || shimHandlesMultiKey)
                    {
                        multiKeyPressed++;
                    }

                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Key-down : multiKeyPressed[%d]\n", multiKeyPressed);

                    prevKeydown = true;
                    keyDown = true;
                    if ( shimHandlesMultiKey)
                    {
                        for(i = 0 ; i <  maxMultiKeyCombinations ; i++)
                        {
                            for(j = 0; j < maxKeysInMultiKey; j++)
                            {
                                if(multikey[i][j] == cdiKey )
                                {
                                     currentMultiKey = cdiKey;
                                                 USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH," a key in multi key combination pressed [%d]\n", cdiKey);
                                     break;
                                }
                            }
                            if( currentMultiKey != 0)
                            {
                                break;
                            }
                        }
                        if( currentMultiKey != 0)
                        {
                            /*a key among the multi key group pressed , so wait for multikey poll time */

                            if(numKeysPressed  <  maxKeysInMultiKey)
                            {
                                /*maximum numder of keys in a multi key combination not reached  , so poll for multikeypolltime*/
                                waitForMultiKey= TRUE;
                                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH," Maximum number of multi key combination not reached [%d]\n", numKeysPressed);
                                *poll_timer = multikeypolltime;
                            }
                            else
                            {
                                /*maximum numder of keys in a multi key combination pressed , so can send event to core*/
                                waitForMultiKey= FALSE;
                                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH," Maximum number of multi key combination reached [%d]\n", numKeysPressed);
                            }

                        }

                     }
                }
                else
                {
                    payload.button_state = HCI_KEY_UP;
                    payload.button_pressed = hdiKey;
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Key-up : multiKeyPressed[%d]\n", multiKeyPressed);

                    /* For debugging purpose, if we are interested in printing the key pressed, we can do so by
                    using the configuration file userio.cfg by setting HDI_CHANNEL_CHANGE_DBG=1 */
                    if (key_Debug_State)
                    {
                        printf("SHIM:FrontPanel CDI Key Received : 0x%x, HDI Key = 0x%lx Time (in ticks) : ^%lu!\n",cdiKey,hdiKey,OSTimeGet());
                    }
                    os_status = OSQPostToCore(HDI_EV_KEY_HCI, &payload,(USHORT)sizeof(HDI_PL_KEY_HCI));

                    if (os_status != OK)
                    {
                        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR, "processFPKey: OSQPostToCore returned %u\n", os_status);
                    }
                }
            }

            if (keyDown == true)
            {   //Valid key down
                if((multiKeyPressed > SINGLE_KEY_PRESSED && !shimHandlesMultiKey) ||  (shimHandlesMultiKey && ( numKeysPressed> SINGLE_KEY_PRESSED) &&  waitForMultiKey == FALSE))
                {
                    groupKey.num_keys = multiKeyPressed;
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"processFPKey: Number of Keys pressed : %d multiKeyPressed[%d]\n", groupKey.num_keys, multiKeyPressed);
                    pPayload = (ULONG *)&groupKey;
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"UserKeyTask:Sending Group Key info to Core \n");

                    //Sending HDI_EV_FP_KEY_GROUP when multiple keys are pressed.
                    os_status = OSQPostToCore(HDI_EV_FP_KEY_GROUP, pPayload,(USHORT)sizeof(HDI_EV_FP_KEY_GROUP));
                    if(os_status != OK)
                    {
                        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR, "processFPKey: HDI_EV_FP_KEY_GROUP: OSQPostToCore returned %u\n", os_status);
                    }
                    keyEventPosted = TRUE;
                }
                else if(waitForMultiKey == FALSE)
                {
                    os_status = OSQPostToCore(HDI_EV_KEY_HCI, &payload,(USHORT)sizeof(HDI_PL_KEY_HCI));
                    if (os_status != OK)
                    {
                        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR, "processFPKey: HDI_EV_KEY_HCI: OSQPostToCore returned %u\n", os_status);
                    }
                    keyEventPosted = TRUE;
                }
            }
        }
    }
}
#elif SHIM_CONFIG_KEY_REPEAT_ENHANCED
void processFPKey(struct pollfd *key_fd,int *poll_timer)
    {
    int                  rval;
    OS_STATUS    os_status;
    uint8_t            buf[KEY_FP_BUF_SIZE];
    void                *pBuf = buf;
    uint16_t          cdiKey = 0,currentMultiKey = 0;
    uint32_t          rawCdiKey;
    bool               prevKeydown = TRUE,waitForMultiKey = FALSE;
    int                 multiKeyPressed = 0;
    int                 numKeys = 0;
    int                 keypressed = 0;
    int                  i,j;
    HDI_PL_KEY_HCI payload;

    memset(&groupKey,0,sizeof(groupKey));
    payload.input_source = HCI_FRONT_PANEL;

    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_INTERNAL_ENTRY," ");

    rval = read(key_fd->fd, pBuf, KEY_FP_BUF_SIZE);
    if(rval == -1)
    {
        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"read operation returned failure, errno = %d ", errno);
    }
    else
    {
        /* Check if we read atleast one key. The size of each key is 4 bytes */
        if(rval >= KEY_SIZE)
        {
            USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"numKeys read [%d]\n", (rval/KEY_SIZE));
            /*if shim handles Multi Key " numKeysPressed "  cant be made zero as it has the total number of keys pressed for a multi-key*/
            if(!shimHandlesMultiKey || keyEventPosted == TRUE)
            {
                numKeysPressed=0;
            }
            for(numKeys = 0 ,multiKeyPressed =0;
                        (numKeys < (rval/KEY_SIZE)) && (numKeys < MAX_NUMBER_OF_MULTIPLE_KEY_PRESS);
                        numKeys ++)
            {
                /* Get the key */
                rawCdiKey = *(uint32_t *)((uint32_t*)pBuf+numKeys);

                /* CDI key is stored in the first 16 bits of the keymap buffer */
                cdiKey = rawCdiKey & CDI_KEY_MASK;
                if(getHDI_FP_KeyValue(cdiKey, &hdiKey, hdiKey_string) != OK)
                {
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR, "processFPKey: not able to find mapping of FP key\n");
                    continue;
                }
                /* Check if the key is key down event or key up event */
                if(rawCdiKey & KEY_DOWN_MASK)
                {
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"numKeysPressed[%d]\n", numKeysPressed);
                    keyEventPosted = FALSE;
                    groupKey.event_name[numKeysPressed ] = cdiKey;
                    numKeysPressed++;
                     payload.button_state = HCI_KEY_DOWN;
                    payload.button_pressed = hdiKey;
                    /* Incase of FP, it is possible to get two key down events at the same time.
                                   Ex: For resetting the device to factory defaults. */
                    if (prevKeydown == TRUE || shimHandlesMultiKey)
                    {
                        multiKeyPressed++;
                    }
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Key-down : multiKeyPressed[%d]\n", multiKeyPressed);

                    prevKeydown = TRUE;
                    keyDown = TRUE;
                    if(!shimHandlesMultiKey)
                    {
                        /*poll time of 1000MS to send a repeat even if there is no up event */
                      *poll_timer = POLL_UNTIL_1000MS;
                    }
                    else
                    {
                        for(i = 0 ; i <  maxMultiKeyCombinations ; i++)
                        {
                            for(j = 0; j < maxKeysInMultiKey; j++)
                            {
                                if(multikey[i][j] == cdiKey )
                                {
                                    currentMultiKey = cdiKey;
                                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH," a key in multi key combination pressed [%d]\n", cdiKey);
                                    break;
                                }
                            }
                            if( currentMultiKey != 0)
                            {
                                break;
                            }
                        }
                        if( currentMultiKey != 0)
                        {
                            /*a key among the multi key group pressed , so wait for multikey poll time */

                            if(numKeysPressed  <  maxKeysInMultiKey)
                            {
                                /*maximum numder of keys in a multi key combination not reached  , so poll for multikeypolltime*/
                                waitForMultiKey= TRUE;
                                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH," Maximum number of multi key combination [%d ] not reached [%d]\n", maxKeysInMultiKey,numKeysPressed);
                                *poll_timer = multikeypolltime;
                            }
                            else
                            {
                                /*maximum numder of keys in a multi key combination pressed , so can send event to core*/
                                waitForMultiKey= FALSE;
                                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH," Maximum number of multi key combination reached [%d]\n", numKeysPressed);
                                *poll_timer = POLL_UNTIL_1000MS;
                            }

                        }
                        else if(currentMultiKey == 0)
                        {
                            /*Not a MultiKey so poll for 1000ms */
                            *poll_timer = POLL_UNTIL_1000MS;
                        }
                    }
                }
                else
                {
        			uint16_t     cdiDownKey = 0;
        			ULONG       hdiDownKey;
        			char        hdi_Keystr[USR_O_STR_LEN]="";
					keyDown = FALSE;

        			/* in case if we are not receiving multikey (multi down keys for multiple FPkeys as a group),
        			but receiving (down & up) which is for single key, SHIM needs to send down and up key events to CORE
                    printf("***** key %d  %d\n",keyEventPosted,numKeysPressed);

        			*/

        			if(keyEventPosted == FALSE && numKeysPressed > 0)
        			{
       			  /* check the case (down & down & up) which is for group key */
       	                if((multiKeyPressed > SINGLE_KEY_PRESSED && !shimHandlesMultiKey)
       				 	||  (shimHandlesMultiKey && ( numKeysPressed> SINGLE_KEY_PRESSED) &&  waitForMultiKey == FALSE))
       		             {
       			            /* Process all the key down events */
       			            for (j = 0; j < numKeysPressed ;j++)
       			            {
       			                cdiDownKey = (uint32_t)groupKey.event_name[j];
       			                if(getHDI_FP_KeyValue(cdiDownKey, &hdiDownKey, hdi_Keystr) != OK)
       			                {
       			                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"Not able to find mapping of FP cdiKey = 0x%x ",cdiDownKey);
                                }
			                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"numKeysPressed[%d] [%d]\n", numKeysPressed, j);

    			                /* Replace the CDI keys with the HDI keys */
    			                groupKey.event_name[j] = hdiDownKey;
    			                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"[FrontPanel] Key Pressed: CDI Key: 0x%x, HDI Key: 0x%x (%s) ",cdiDownKey,hdiDownKey,hdi_Keystr);
    			            }
		                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"multiKeyPressed[%d]\n", multiKeyPressed);
		                    if(shimHandlesMultiKey)
		                    {
		                        groupKey.num_keys = numKeysPressed;
		                    }
		                    else
		                    {
		                        groupKey.num_keys = multiKeyPressed;
		                    }
		                    /*payload.button_pressed= (ULONG *)&groupKey;
		                    payload.button_state = HCI_KEY_DOWN;*/
				            pPayload =(ULONG *)&groupKey;
		                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"HCI_KEY_DOWN");
		                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Sending Group Key event to CORE. Num keys pressed = %d",groupKey.num_keys);
#ifdef SHIM_CONFIG_BLINK_COMMAND_LED_ON_FP_KEY_PRESS
                            SHIM_BlinkCommandLED();
#endif /* SHIM_CONFIG_BLINK_COMMAND_LED_ON_FP_KEY_PRESS */
		                    os_status = OSQPostToCore(HDI_EV_FP_KEY_GROUP, pPayload,(USHORT)sizeof(HDI_EV_FP_KEY_GROUP));
		                    if(os_status != OK)
		                    {
		                        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"OSQPostToCore returned %d", os_status);
		                    }
		                    keyEventPosted = TRUE; /*once we post key to core we need to set the value so that repeat key wont be sent for multi key */
      				        numKeysPressed = 0;
      				        multiKeyPressed = 0;
		                }
			  	        else 	/* check the case (down & up) which is for single key */
	  		  	        {
	  		  	  	        int    num_KeysPressed = numKeysPressed;
		                 	for(i = 0 ; i <  numKeysPressed; i++)
		                    {
			                	if(waitForMultiKey == FALSE)
			                	{
							        cdiDownKey = groupKey.event_name[i];

							        if(getHDI_FP_KeyValue(cdiDownKey, &hdiDownKey, hdi_Keystr) != OK)
					                {
					                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR, "processFPKey: not able to find mapping of FP key\n");
					                    continue;
					                }

				                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"[FrontPanel] Posting Single KEY_PRESS Event. CDI Key: 0x%x, HDI Key: 0x%x (%s) to CORE",cdiKey,hdiDownKey,hdi_Keystr);

			                    	payload.button_state = HCI_KEY_DOWN;
				                    payload.button_pressed = hdiDownKey;
				                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"HCI_KEY_DOWN");
				                    /* For debugging purpose, if we are interested in printing the key pressed, we can do so by
				                    using the configuration file userio.cfg by setting HDI_CHANNEL_CHANGE_DBG=1 */
				                    if (key_Debug_State)
				                    {
				                        printf("SHIM:FrontPanel CDI Key Received : 0x%x, HDI Key = 0x%lx Time (in ticks) : ^%lu!\n",cdiKey,hdiDownKey,OSTimeGet());
				                    }

		                    			USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR, "FP CDI Key Received : 0x%x, HDI Key = 0x%lx Time (in ticks) : ^%lu!\n",cdiKey,hdiDownKey,OSTimeGet());
				                    /* Post HDI key to Core */
#ifdef SHIM_CONFIG_BLINK_COMMAND_LED_ON_FP_KEY_PRESS
                                    SHIM_BlinkCommandLED();
#endif /* SHIM_CONFIG_BLINK_COMMAND_LED_ON_FP_KEY_PRESS */
				                    os_status = OSQPostToCore(HDI_EV_KEY_HCI, &payload,(USHORT)sizeof(HDI_PL_KEY_HCI));
				                    if (os_status != OK)
				                    {
				                        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"OSQPostToCore returned %u ", os_status);
				                    }
                                }
                                else
                                {
				                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"[FrontPanel] Not Posting Single KEY_PRESS Event. CDI Key: 0x%x, HDI Key: 0x%x (%s) to CORE",cdiKey,hdiDownKey,hdi_Keystr);
				                }
		                        num_KeysPressed--;
					            multiKeyPressed--;
                        	}

			             	keyEventPosted = TRUE; /*once we post key to core we need to set the value so that repeat key wont be sent for multi key */
					        numKeysPressed = num_KeysPressed;
				        }
			        }

                    payload.button_state = HCI_KEY_UP;
                    payload.button_pressed = hdiKey;
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"HCI_KEY_UP");
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Key-up : [NS] hdi key [0x%lx] and multiKeyPressed[%d]\n", hdiKey, multiKeyPressed);

                    /* For debugging purpose, if we are interested in printing the key pressed, we can do so by
                    using the configuration file userio.cfg by setting HDI_CHANNEL_CHANGE_DBG=1 */
                    if (key_Debug_State)
                    {
                        printf("SHIM:FrontPanel CDI Key Received : 0x%x, HDI Key = 0x%lx Time (in ticks) : ^%lu!\n",cdiKey,hdiKey,OSTimeGet());
                    }

                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR, "FP CDI Key Received : 0x%x, HDI Key = 0x%lx Time (in ticks) : ^%lu!\n",cdiKey,hdiKey,OSTimeGet());
                    os_status = OSQPostToCore(HDI_EV_KEY_HCI, &payload,(USHORT)sizeof(HDI_PL_KEY_HCI));

                    if (os_status != OK)
                    {
                        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR, "processFPKey: OSQPostToCore returned %u\n", os_status);
                    }
                      *poll_timer= POLL_UNTIL_KEY_PRESSED;
                }

            }

            USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"numKeysPressed[%d] multiKeyPressed[%d]\n", numKeysPressed, multiKeyPressed);

            /* Process all the key down events */
            if(!shimHandlesMultiKey)
            {
                keypressed = 0;
            }
            else
            {
                keypressed = (numKeysPressed - multiKeyPressed);    /*this is to find the count of the key read of the multi key */

            }
            /* Process all the key down events */
            for (numKeys = keypressed ; numKeys < numKeysPressed ;numKeys++)
            {
                cdiKey = (uint32_t)groupKey.event_name[numKeys];
                if(getHDI_FP_KeyValue(cdiKey, &hdiKey, hdiKey_string) != OK)
                {
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"Not able to find mapping of FP cdiKey = 0x%x ",cdiKey);
                }
                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"numKeysPressed[%d] numKeys[%d]\n", numKeysPressed, numKeys);

                /* Replace the CDI keys with the HDI keys */
                groupKey.event_name[numKeys] = hdiKey;
                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"[FrontPanel] Key Pressed: CDI Key: 0x%x, HDI Key: 0x%x (%s) ",cdiKey,hdiKey,hdiKey_string);
            }

            if ((hdiKey > 0) && (numKeysPressed > 0)) /* valid key press */
            {
                /* If we received multiple keydown events then we have to inform the core about the Group keys
                   otherwise normal key press */
                if((multiKeyPressed > SINGLE_KEY_PRESSED && !shimHandlesMultiKey) ||  (shimHandlesMultiKey && ( numKeysPressed> SINGLE_KEY_PRESSED) &&  waitForMultiKey == FALSE))
                {
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"multiKeyPressed[%d]\n", multiKeyPressed);
                    if(shimHandlesMultiKey)
                    {
                        groupKey.num_keys = numKeysPressed;
                    }
                    else
                    {
                        groupKey.num_keys = multiKeyPressed;
                    }
                    /*payload.button_pressed= (ULONG *)&groupKey;
					payload.button_state = HCI_KEY_DOWN;*/
                    pPayload =(ULONG *)&groupKey;
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"HCI_KEY_DOWN");
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"[NS] hdi keys pressed = 0x%lx", hdiKey);
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Sending Group Key event to CORE. Num keys pressed = %d",groupKey.num_keys);

#ifdef SHIM_CONFIG_BLINK_COMMAND_LED_ON_FP_KEY_PRESS
                    SHIM_BlinkCommandLED();
#endif /* SHIM_CONFIG_BLINK_COMMAND_LED_ON_FP_KEY_PRESS */
                    os_status = OSQPostToCore(HDI_EV_FP_KEY_GROUP, pPayload,(USHORT)sizeof(HDI_EV_FP_KEY_GROUP));
                    if(os_status != OK)
                    {
                        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"OSQPostToCore returned %d", os_status);
                    }
                    keyEventPosted = TRUE; /*once we post key to core we need to set the value so that repeat key wont be sent for multi key */
                }
                else if(waitForMultiKey == FALSE)
                {
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"[FrontPanel] Posting Single KEY_PRESS Event. CDI Key: 0x%x, HDI Key: 0x%x (%s) to CORE",cdiKey,hdiKey,hdiKey_string);

                    pPayload = &hdiKey;
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"HCI_KEY_DOWN");
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"[NS] hdi keys pressed = 0x%lx", hdiKey);
                    /* For debugging purpose, if we are interested in printing the key pressed, we can do so by
                    using the configuration file userio.cfg by setting HDI_CHANNEL_CHANGE_DBG=1 */
                    if (key_Debug_State)
                    {
                        printf("SHIM:FrontPanel CDI Key Received : 0x%x, HDI Key = 0x%lx Time (in ticks) : ^%lu!\n",cdiKey,hdiKey,OSTimeGet());
                    }

                    /* Post HDI key to Core */
#ifdef SHIM_CONFIG_BLINK_COMMAND_LED_ON_FP_KEY_PRESS
                    SHIM_BlinkCommandLED();
#endif /* SHIM_CONFIG_BLINK_COMMAND_LED_ON_FP_KEY_PRESS */
                    os_status = OSQPostToCore(HDI_EV_KEY_HCI, &payload,(USHORT)sizeof(HDI_PL_KEY_HCI));
                    if (os_status != OK)
                    {
                        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"OSQPostToCore returned %u ", os_status);
                    }
                    keyEventPosted = TRUE; /*once we post key to core we need to set the value so that repeat key wont be sent for multi key */
                }
                else
                {
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"[FrontPanel] Not Posting Single KEY_PRESS Event. CDI Key: 0x%x, HDI Key: 0x%x (%s) to CORE",cdiKey,hdiKey,hdiKey_string);
                }
            }
        }
    }

    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_INTERNAL_EXIT," ");
}



#else
void processFPKey(struct pollfd *pollfds,int *poll_timer)
{
    int                  rval;
    OS_STATUS    os_status;
    uint8_t            buf[KEY_FP_BUF_SIZE];
    void                *pBuf = buf;
    uint16_t          cdiKey = 0,currentMultiKey = 0;
    uint32_t          rawCdiKey;
    bool               prevKeydown = TRUE,waitForMultiKey = FALSE;
    int                 multiKeyPressed = 0;
    int                 numKeys = 0;
    int                 keypressed = 0;
    int                  i,j;

    memset(&groupKey,0,sizeof(groupKey));
	keyDown = FALSE;

    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_INTERNAL_ENTRY," ");

    rval = read(pollfds->fd, pBuf, KEY_FP_BUF_SIZE);
    if(rval == -1)
    {
        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"read operation returned failure, errno = %d ", errno);
    }
    else
    {
        /* Check if we read atleast one key. The size of each key is 4 bytes */
        if(rval >= KEY_SIZE)
        {
            USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"numKeys read [%d]\n", (rval/KEY_SIZE));
            /*if shim handles Multi Key " numKeysPressed "  cant be made zero as it has the total number of keys pressed for a multi-key*/
            if(!shimHandlesMultiKey || keyEventPosted == TRUE)
            {
                numKeysPressed=0;
            }
            for(numKeys = 0 ,multiKeyPressed =0;
                        (numKeys < (rval/KEY_SIZE)) && (numKeys < MAX_NUMBER_OF_MULTIPLE_KEY_PRESS);
                        numKeys ++)
            {
                /* Get the key */
                rawCdiKey = *(uint32_t *)((uint32_t*)pBuf+numKeys);

                /* CDI key is stored in the first 16 bits of the keymap buffer */
                cdiKey = rawCdiKey & CDI_KEY_MASK;

                /* Check if the key is key down event or key up event */
                if(rawCdiKey & KEY_DOWN_MASK)
                {
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"numKeysPressed[%d]\n", numKeysPressed);
                    keyEventPosted = FALSE;
                    groupKey.event_name[numKeysPressed ] = cdiKey;
                    numKeysPressed++;
                    /* Incase of FP, it is possible to get two key down events at the same time.
                                   Ex: For resetting the device to factory defaults. */
                    if (prevKeydown == TRUE || shimHandlesMultiKey)
                    {
                        multiKeyPressed++;
                    }
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Key-down : multiKeyPressed[%d]\n", multiKeyPressed);

                    prevKeydown = TRUE;
                    keyDown = TRUE;
                    if(!shimHandlesMultiKey)
                    {
                        /*poll time of 1000MS to send a repeat even if there is no up event */
                      *poll_timer = POLL_UNTIL_1000MS;
                    }
                    else
                    {
                        for(i = 0 ; i <  maxMultiKeyCombinations ; i++)
                        {
                            for(j = 0; j < maxKeysInMultiKey; j++)
                            {
                                if(multikey[i][j] == cdiKey )
                                {
                                    currentMultiKey = cdiKey;
                                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH," a key in multi key combination pressed [%d]\n", cdiKey);
                                    break;
                                }
                            }
                            if( currentMultiKey != 0)
                            {
                                break;
                            }
                        }
                        if( currentMultiKey != 0)
                        {
                            /*a key among the multi key group pressed , so wait for multikey poll time */

                            if(numKeysPressed  <  maxKeysInMultiKey)
                            {
                                /*maximum numder of keys in a multi key combination not reached  , so poll for multikeypolltime*/
                                waitForMultiKey= TRUE;
                                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH," Maximum number of multi key combination [%d ] not reached [%d]\n", maxKeysInMultiKey,numKeysPressed);
                                *poll_timer = multikeypolltime;
                            }
                            else
                            {
                                /*maximum numder of keys in a multi key combination pressed , so can send event to core*/
                                waitForMultiKey= FALSE;
                                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH," Maximum number of multi key combination reached [%d]\n", numKeysPressed);
                                                 *poll_timer = POLL_UNTIL_1000MS;
                            }

                        }
                        else if(currentMultiKey == 0)
                        {
                            /*Not a MultiKey so poll for 1000ms */
                            *poll_timer = POLL_UNTIL_1000MS;
                        }

                    }

                }
                else
                {
                    keyDown = FALSE;
                    prevKeydown =FALSE;
                    *poll_timer = POLL_UNTIL_KEY_PRESSED;
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Key-up : multiKeyPressed[%d]\n", multiKeyPressed);
                }
            }

            USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"numKeysPressed[%d] multiKeyPressed[%d]\n", numKeysPressed, multiKeyPressed);

            /* Process all the key down events */
            if(!shimHandlesMultiKey)
            {
                keypressed = 0;
            }
            else
            {
                keypressed = (numKeysPressed - multiKeyPressed);    /*this is to find the count of the key read of the multi key */
            }
            /* Process all the key down events */
            for (numKeys = keypressed ; numKeys < numKeysPressed ;numKeys++)
            {
                cdiKey = (uint32_t)groupKey.event_name[numKeys];
                if(getHDI_FP_KeyValue(cdiKey, &hdiKey, hdiKey_string) != OK)
                {
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"Not able to find mapping of FP cdiKey = 0x%x ",cdiKey);
                }
                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"numKeysPressed[%d] numKeys[%d]\n", numKeysPressed, numKeys);

                /* Replace the CDI keys with the HDI keys */
                groupKey.event_name[numKeys] = hdiKey;
                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"[FrontPanel] Key Pressed: CDI Key: 0x%x, HDI Key: 0x%x (%s) ",cdiKey,hdiKey,hdiKey_string);
            }

            if ((hdiKey > 0) && (numKeysPressed > 0)) /* valid key press */
            {
                /* If we received multiple keydown events then we have to inform the core about the Group keys
                   otherwise normal key press */
                if((multiKeyPressed > SINGLE_KEY_PRESSED && !shimHandlesMultiKey) ||  (shimHandlesMultiKey && ( numKeysPressed> SINGLE_KEY_PRESSED) &&  waitForMultiKey == FALSE))
                {
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"multiKeyPressed[%d]\n", multiKeyPressed);
                    if(shimHandlesMultiKey)
                    {
                        groupKey.num_keys = numKeysPressed;
                    }
                    else
                    {
                        groupKey.num_keys = multiKeyPressed;
                    }
                    pPayload = (ULONG *)&groupKey;

#ifdef SHIM_CONFIG_BLINK_COMMAND_LED_ON_FP_KEY_PRESS
                    SHIM_BlinkCommandLED();
#endif /* SHIM_CONFIG_BLINK_COMMAND_LED_ON_FP_KEY_PRESS */

                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Sending Group Key event to CORE. Num keys pressed = %d",groupKey.num_keys);
                    os_status = OSQPostToCore(HDI_EV_FP_KEY_GROUP, pPayload,(USHORT)sizeof(HDI_EV_FP_KEY_GROUP));
                    if(os_status != OK)
                    {
                        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"OSQPostToCore returned %d", os_status);
                    }
                    keyEventPosted = TRUE; /*once we post key to core we need to set the value so that repeat key wont be sent for multi key */
                }
                else if(waitForMultiKey == FALSE)
                {
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"[FrontPanel] Posting Single KEY_PRESS Event. CDI Key: 0x%x, HDI Key: 0x%x (%s) to CORE",cdiKey,hdiKey,hdiKey_string);
                    pPayload = &hdiKey;

                    /* For debugging purpose, if we are interested in printing the key pressed, we can do so by
                    using the configuration file userio.cfg by setting HDI_CHANNEL_CHANGE_DBG=1 */
                    if (key_Debug_State)
                    {
                        printf("SHIM:FrontPanel CDI Key Received : 0x%x, HDI Key = 0x%lx Time (in ticks) : ^%lu!\n",cdiKey,hdiKey,OSTimeGet());
                    }

#ifdef SHIM_CONFIG_BLINK_COMMAND_LED_ON_FP_KEY_PRESS
                    SHIM_BlinkCommandLED();
#endif /* SHIM_CONFIG_BLINK_COMMAND_LED_ON_FP_KEY_PRESS */

                    /* Post HDI key to Core */
                    os_status = OSQPostToCore(hdiKey, pPayload,(USHORT)sizeof(HDI_EV_KEY_PRESS));
                    if (os_status != OK)
                    {
                        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"OSQPostToCore returned %u ", os_status);
                    }
                    keyEventPosted = TRUE; /*once we post key to core we need to set the value so that repeat key wont be sent for multi key */
                }
                else
                {
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"[FrontPanel] Not Posting Single KEY_PRESS Event. CDI Key: 0x%x, HDI Key: 0x%x (%s) to CORE",cdiKey,hdiKey,hdiKey_string);
                }
            }
        }
    }
}
#endif /*PASS_THROUGH_KEY_HANDLING*/
#endif    /*USR_IO_FP_KEYS_SUPPORTED*/
