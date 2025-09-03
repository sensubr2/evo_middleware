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
 *  File Name           :  shim_irkeys.c
 *  Author               :
 *  Originated          :  16/10/2008
 *
 *  Description         :  Implementation of REMOTE (IR) Device support
 *
 ******************************************************************************
 *  Modification History  (Ref. CVS for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:                             $$Date:                                    $
 *  $Revision:   1.1  $$Author:   Sridhar Gaddam  $$Date:   Oct 16 2008 19:09:29  $
 *******************************************************************************/
/*
CQ=>ULive00621527--SHIM 2.0:: Feature diversity changes to be implemented in main stream
CQ=>ULive00666698  - Enabling Pass Through Key Handling feature in SHIM 2.0 - v1.23
CQ => ULive00666684 - Multiple Remotes not working - v1.23
CQ=>ULive00667303 - SHIM 2.0:: Feature diversity changes related to User IO to be implemented in main stream
CQ=>ULive00676042 - CLONE of 672152: [S13] RCU selection in EPG is not applied untill reboot 1.27
CQ=>ULive00688374 - CLONE of 678561: [EVO DBS PVR]HDI_CHANNEL_CHANGE_DBG macro is not enabled when Shim2.0 is enabled for Bootup logs - v1.35
CQ=>ULive00751793=>Attenuating the audio decoder output run time at the audio mixer level in order to mix the PCM tone to be generated-v1.49
CQ=>ULive00751793=>Attenuating the audio decoder output run time at the audio mixer level in order to mix the PCM tone to be generated-v1.50
CQ=>ULive00751793=>Attenuating the audio decoder output run time at the audio mixer level in order to mix the PCM tone to be generated-v1.52
CQ=>ULive00770929 - [B&R][LAB] Standby LED is turned off after any RCU key press - v1.57
CQ=>ULive00781076 - Continuous keypress should generate repeated IR event according to Project specific Key Repeat Interval - v1.58
CQ=>ULive00854901-Configuration needed from SHIM for the command LED blinking interval-v1.71
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72
CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81
CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87
CQ=>ULive01105670:SHIM support for handling the key events from companion devices v2.37
CQ=>ULive01274982 - Close funtions needs to be implemenated for CDI devices opened by SHIM - v2.82
CQ=>ULive01289109 - Avoid IR and FP device open from SHIM for SARFT CI_252
CQ=> ULive01467869 Post a new key event with key state as repeat to Core - Initial changes done v3.29_CI_261
CQ=>ULive01471346 - Led activate/deactivate on signal lock/unlock. CI_265
CQ=>ULive01467869=>Post a new key event with key state as repeat to Core v3.36_CI_268
CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373
CQ=>ULive01952651 - Front panel LED behavior is incorrect CI_457
CQ=>ULive01952565 - Support For Swipe Key Functionality CI_473
CQ=>ULive02061761 - Display Welcome Image using drivers CI_475 (warning)
CQ=>ULive01952565 - Support For Swipe Key Functionality CI_539
*/

#include "shim_usrio_priv.h"
#include "shim_output.h"
#include "shim_audiomixer.h"
#include "hdishim_transcoder.h"
#include "hdishim_common.h"


#ifdef SHIM_APP_PERFORMANCE_SYS_LOGS
#include <syslog.h>

#define SHIM_APP_PERFORMANCE_MIL_SYS_LOGS(fmt, rest...)    syslog(LOG_INFO, "MIL [%d],%s: " fmt, __LINE__, __FUNCTION__, ## rest)
#else
#define SHIM_APP_PERFORMANCE_MIL_SYS_LOGS(fmt, rest...)
#endif


#define  SHIM_CONFIG_SWIPEKEY_INVALID                        ""

#ifndef SHIM_CONFIG_SWIPEKEY_SPEED_LOW
#define SHIM_CONFIG_SWIPEKEY_SPEED_LOW                  SHIM_CONFIG_SWIPEKEY_INVALID
#endif /* !SHIM_CONFIG_SWIPEKEY_SPEED_LOW */

#ifndef SHIM_CONFIG_SWIPEKEY_SPEED_MEDIUM
#define SHIM_CONFIG_SWIPEKEY_SPEED_MEDIUM               SHIM_CONFIG_SWIPEKEY_INVALID
#endif /* !SHIM_CONFIG_SWIPEKEY_SPEED_MEDIUM */

#ifndef SHIM_CONFIG_SWIPEKEY_SPEED_HIGH
#define SHIM_CONFIG_SWIPEKEY_SPEED_HIGH                 SHIM_CONFIG_SWIPEKEY_INVALID
#endif /* !SHIM_CONFIG_SWIPEKEY_SPEED_HIGH */

#ifndef SHIM_CONFIG_SWIPEKEY_DIRECTION_LEFT
#define  SHIM_CONFIG_SWIPEKEY_DIRECTION_LEFT            SHIM_CONFIG_SWIPEKEY_INVALID
#endif /* !SHIM_CONFIG_SWIPEKEY_DIRECTION_LEFT */

#ifndef SHIM_CONFIG_SWIPEKEY_DIRECTION_RIGHT
#define SHIM_CONFIG_SWIPEKEY_DIRECTION_RIGHT            SHIM_CONFIG_SWIPEKEY_INVALID
#endif /* !SHIM_CONFIG_SWIPEKEY_DIRECTION_RIGHT */

#ifndef SHIM_CONFIG_SWIPEKEY_DIRECTION_UP
#define SHIM_CONFIG_SWIPEKEY_DIRECTION_UP               SHIM_CONFIG_SWIPEKEY_INVALID
#endif /* !SHIM_CONFIG_SWIPEKEY_DIRECTION_UP */

#ifndef SHIM_CONFIG_SWIPEKEY_DIRECTION_DOWN
#define SHIM_CONFIG_SWIPEKEY_DIRECTION_DOWN             SHIM_CONFIG_SWIPEKEY_INVALID
#endif /* !SHIM_CONFIG_SWIPEKEY_DIRECTION_DOWN */

#ifndef SHIM_CONFIG_DIAGNAL_RIGHT_UP
#define SHIM_CONFIG_DIAGNAL_RIGHT_UP                    SHIM_CONFIG_SWIPEKEY_INVALID
#endif /* !SHIM_CONFIG_DIAGNAL_RIGHT_UP */

#ifndef SHIM_CONFIG_DIAGNAL_RIGHT_DOWN
#define SHIM_CONFIG_DIAGNAL_RIGHT_DOWN                  SHIM_CONFIG_SWIPEKEY_INVALID
#endif /* !SHIM_CONFIG_DIAGNAL_RIGHT_DOWN */

#ifndef SHIM_CONFIG_DIAGNAL_LEFT_UP
#define SHIM_CONFIG_DIAGNAL_LEFT_UP                     SHIM_CONFIG_SWIPEKEY_INVALID
#endif /* !SHIM_CONFIG_DIAGNAL_LEFT_UP */

#ifndef SHIM_CONFIG_DIAGNAL_LEFT_DOWN
#define SHIM_CONFIG_DIAGNAL_LEFT_DOWN                   SHIM_CONFIG_SWIPEKEY_INVALID
#endif /* !SHIM_CONFIG_DIAGNAL_LEFT_DOWN */

#ifndef SHIM_CONFIG_SWIPEKEY_IGNORE_KEYS
#define SHIM_CONFIG_SWIPEKEY_IGNORE_KEYS                SHIM_CONFIG_SWIPEKEY_INVALID
#endif /* !SHIM_CONFIG_DIAGNAL_LEFT_DOWN */


/******************************************************************************
 *  Variable declaration
 ********************************************************************************/
/* For debugging purpose, if we are interested in printing the key pressed, we can do so by
using the configuration file userio.cfg by setting HDI_CHANNEL_CHANGE_DBG=1. If this flag is set,
then key_Debug_State will be set to TRUE during UIOInit*/

BOOLEAN key_Debug_State=FALSE;
#ifdef USR_IO_RF_REMOTE_SUPPORTED
extern SHIM_USERIO_RF_DEVICE gRFRemote;
#endif
#ifdef USR_IO_IR_SUPPORTED
SHIM_USERIO_IR_DEVICE gRemote;
#define    KEY_IR_BUF_SIZE       128  /* Buffer to hold upto 32 keys (size of each key is 4 bytes) */
#endif

extern int    numKeysPressed;
extern bool  keyDown;
extern ULONG       hdiKey;
extern ULONG       *pPayload;
extern char        hdiKey_string[USR_O_STR_LEN];
extern SHIM_AUDIO_MIXER gAudioMixer[SHIM_MAX_NUM_OF_AUDIO_MIXER];

#ifdef SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK
extern OS_EVENT *irkey_sem;
extern bool g_fe_locked;
#endif/*SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK*/


/******************************************************************************
 *  Function Prototypes
 *******************************************************************************/
void shim_get_probable_dir_speed (HDI_SWIPE_KEY_HCI *buffer, uint32_t buff_count, HDI_SWIPE_KEY_HCI *probable_key);
void shim_scale_speed_levels(SPEED_LEVEL *speed);

void SHIMHandle_ProcessSwipeKey(uint32_t MouseKey,int *poll_timer, bool skip);
HDI_STATUS CloseIRDevice(UBYTE remote);
void processIRKey(struct pollfd *key_fd,int *poll_timer);
extern unsigned int GenerateTone(int duration);
extern HDI_STATUS SHIMGetIRPollTime(int *poll_timer);
extern HDI_STATUS SHIMconfigureAudioMixerPorts(int mixer_fd,AudioMixerMixConfiguration *mixconfig);
#ifdef FEATURE_ANDROID_PROFILE
extern HDI_STATUS Android_WriteToEventDevice(ULONG event, ULONG state);
extern HDI_STATUS Android_OpenEventDevice(void);
#endif
extern void SHIM_BlinkCommandLED();

#ifdef SHIM_BLUETOOTH_DEVICE_SUPPORT
extern void SHIM_USERIO_RemoveBTDevice(int fd);
#endif

#define SWIPE_KEY_BUFFER_SIZE 30
HDI_SWIPE_KEY_HCI gSwipeKey[SWIPE_KEY_BUFFER_SIZE] ={-1};
static uint32_t buffer_level = 0;
static bool new_frame = TRUE;
static bool second_frame = FALSE;

#ifdef SWIPE_KEY_FEATURE_ENHANCEMENTS
static bool first_frame_pending = FALSE;
static uint32_t last_swipe_sent = 0xFFFF;
ULONG last_swipe_sent_time = 0xFFFFFFFF;
ULONG last_select_key_sent_time = 0xFFFFFFFF;
static bool ignore_key = FALSE;
#define KEY_SELECT_DOWN (0x1E001)
#endif

ULONG gSwipeEventStartTime = 0;

#ifndef SHIM_CONFIG_MAX_HOLD_TIME
#define SHIM_CONFIG_MAX_HOLD_TIME (100) /*Value in ticks*/
#endif /*!SHIM_CONFIG_MAX_HOLD_TIME */

/******************************************************************************
 * Function:      HDISetKeyRepeatPeriod()
 * Inputs:         Key Hold time and Key Repeat period.
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:  - It allows the Core to control automatic key repeat characteristics.
 *                    - Set the initial hold time in hold_time (in units of 10ms)
 *                    - Set the key repeat period in repeat_field (in units of 10ms)
 ******************************************************************************/
HDI_STATUS HDISetKeyRepeatPeriod(UBYTE hold_time, UBYTE repeat_period)
{
#ifndef USR_IO_IR_SUPPORTED && USR_IO_RF_REMOTE_SUPPORTED
    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else

    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_INTERFACE_ENTRY,"key hold_time = %d, repeat_period = %d",hold_time,repeat_period);
    /* Do parameter checking here. */
    if((hold_time < 1) || (hold_time > SHIM_CONFIG_MAX_HOLD_TIME) ||(repeat_period < 1) || (repeat_period > 100))
    {
        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"Invalid parameter. (hold_time = %d, repeat_period = %d)",hold_time,repeat_period);
        return PARAMETER_ERROR;
    }

#ifdef USR_IO_IR_SUPPORTED
    /* Hold_time and repeat_period are in units of 10ms */
    gRemote.keyHoldTime = (10 * hold_time);
    gRemote.keyRepeatTime = (10 * repeat_period);
#endif
#ifdef USR_IO_RF_REMOTE_SUPPORTED
/* Hold_time and repeat_period are in units of 10ms */
    gRFRemote.keyHoldTime = (10 * hold_time);
    gRFRemote.keyRepeatTime = (10 * repeat_period);
#endif

    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_INTERFACE_EXIT," ");
    return OK;
#endif

}


/******************************************************************************
 * Function:      HDIActivateAutoCommandIndicator()
 * Inputs:         command_state (Whether automatic command led should be enabled or disabled)
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:  Automatically turn the COMMAND_LED on when a key press event is posted.
 ******************************************************************************/
HDI_STATUS HDIActivateAutoCommandIndicator(BOOLEAN command_state)
{
#ifndef USRIO_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined USRIO_ACTIVE
    return NOT_OK;
#else

    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_INTERFACE_ENTRY,"command_state = %d",command_state);

    /* Do parameter checking here */
    if ((command_state != TRUE) && (command_state != FALSE))
    {
        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"Invalid parameter (command_state = %d)",command_state);
        return PARAMETER_ERROR;
    }

    gRemote.ShowCommandLED = command_state;

    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_INTERFACE_EXIT," ");
    return OK;
#endif
}


/******************************************************************************
 * Function:      HDISetActiveIRUnit()
 * Inputs:         IRUnit which has to be activated
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:  Activate the selected IR.
 ******************************************************************************/
HDI_STATUS HDISetActiveIRUnit(UBYTE ir_unit)
{

#ifndef USR_IO_IR_SUPPORTED
    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else

    HDI_STATUS status = OK;
    int activeIR;

    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_INTERFACE_ENTRY,"ir unit  :%d ",ir_unit);

    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Currently active IR = %d",gRemote.activeIR);

    if ((ir_unit < 1) ||(ir_unit > NUM_IR_REMOTES_SUPPORTED))
    {
        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"Invalid IR device number passed. ir_unit = %d",ir_unit);
        return NOT_OK;
    }

    /* NOTE: Core is sending index starting from 1 */
    /* Change if different IR unit selected */
    if ((gRemote.activeIR != (ir_unit - 1)) )
    {
        activeIR = gRemote.activeIR;
        gRemote.activeIR = 0xFF;
        /* Wake up the poll. To stop polling on the old IR FD */
        write(gRemote.writeFifoFD,"1",1);

        if((activeIR !=0xFF) && gRemote.device[activeIR].fd != -1)
        {
            USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Closing the device with activeIR value  :%d ",gRemote.activeIR);
            status = CloseIRDevice (activeIR);
        }

        gRemote.activeIR = ir_unit - 1;

        /* Open new IR device */
        if (gRemote.device[gRemote.activeIR].fd == -1)
        {
            USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Opening new ir device : %d ",gRemote.activeIR);
            status |= OpenIRDevice(gRemote.activeIR);
        }

        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Selected IR : %d ",gRemote.activeIR);
        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Waking up the poll in setactive_ir  ");

        /* Wake up the poll. To start polling on the new active IR FD */
        write(gRemote.writeFifoFD,"1",1);
    }

    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_INTERFACE_EXIT,"Status:%d ",status);
    return status;
#endif
}


/******************************************************************************
 * Function:      HDIGetActiveIRUnit()
 * Inputs:         IRUnit which is currently active.
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:  Return the active IR unit.
 ******************************************************************************/
HDI_STATUS HDIGetActiveIRUnit(UBYTE * ir_unit_p)
{

#ifndef USR_IO_IR_SUPPORTED
    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else

    HDI_STATUS status = OK;

    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_INTERFACE_ENTRY," ");


    if (gRemote.activeIR == 0xFF)
    {
        status = NOT_OK;
    }
    else
    {
        /* Core is maintaining IR Unit index starting from 1 */
        *ir_unit_p = gRemote.activeIR + 1;
    }
    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_INTERFACE_EXIT,"ir unit  :%d , status : %d ",*ir_unit_p,status);
    return status;

#endif
}


/******************************************************************************
 * Function:      HDIGenerateTone()
 * Inputs:         duration in ms
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:  generate a single tone for the specified duration.
 ******************************************************************************/
HDI_STATUS HDIGenerateTone(UBYTE duration)
{
#ifndef PCM_PLAYER
    return FEATURE_NOT_SUPPORTED;
#else

    HDI_STATUS rval = OK;
    HDI_STATUS rv=OK;

    SHIM_AUDIO_MIXER *pAudioMixer;
    pAudioMixer=&gAudioMixer[PRIMARY_AUDIO_MIXER_ID];

    AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_INTERFACE_ENTRY,"");

    /* Duration should be 10ms to 1000 ms*/
    if((duration < 1) || (duration >100))
    {
        AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_ERROR,"Wrong duration value passed : %d ",duration);
        return PARAMETER_ERROR;
    }

    /* When audio mixer is connected to both AudioDecoder and PCM player,and when tone generation is called from higher layers,
        we have to set the attenuation values on the ports based on the formula attentuation=100 * 20 log(gain) run time  */

    /* Sum of gain applied on all the ports of the audioMixer should be 1. Based on the requirement we can
       increase the gain on one port and reduce it on the other port. Here in our configuration we want to give
       priority to voice/audio over the PCM player, hence on the port connected to audio decoder we are
       applying a gain of 0.7 and on the port applied to the PCM player we are applying a gain of 0.3
       Calculated attenuation values when gain is 0.5 , 0.5 on port1, port2 = {-602, -602}
       Calculated attenuation values when gain is 0.7 , 0.3 on port1, port2 = {-309, -1045}
       Calculated attenuation values when gain is 0.6 , 0.4 on port1, port2 = {-443, -795}
       */

    pAudioMixer->pPortConfig[PORT_AUDIO_DECODER].attenuation=-309; /*runtime audio decoder attenuation to acquire a gain of 0.7 */
    pAudioMixer->pPortConfig[PORT_PCM_PLAYER].attenuation=-1045;  /*runtime pcm player attenuation to acquire a gain of 0.3*/

    pAudioMixer->MixConfig.portConfigurations=pAudioMixer->pPortConfig;

    /* Configure all the ports with required attenuation */
    rv = SHIMconfigureAudioMixerPorts(pAudioMixer->fd,&pAudioMixer->MixConfig);
    if(rv != OK)
    {
        AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_ERROR," SHIMconfigureAudioMixerPorts returned error thus could not mix both the volumes appropriately ");
    }


    rval = GenerateTone(duration);
    if(rval!=OK)
    {
        AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_ERROR,"GenerateTone failed with retval=%d",rval);
    }

    if(rv==OK)
    {
        /* When audio mixer is connected to both AudioDecoder and PCM player,and when tone generation is called from higher layers,
        we have to set the attenuation values on the ports based on the formula attentuation=100 * 20 log(gain) run time  */

        /* Sum of gain applied on all the ports of the audioMixer should be 1. Based on the requirement we can
       increase the gain on one port and reduce it on the other port. Here in our configuration we want to give
       priority to voice/audio over the PCM player, hence on the port connected to audio decoder we are
       applying a gain of 0.7 and on the port applied to the PCM player we are applying a gain of 0.3
       Calculated attenuation values when gain is 0.5 , 0.5 on port1, port2 = {-602, -602}
       Calculated attenuation values when gain is 0.7 , 0.3 on port1, port2 = {-309, -1045}
       Calculated attenuation values when gain is 0.6 , 0.4 on port1, port2 = {-443, -795}
       */

        pAudioMixer->pPortConfig[PORT_AUDIO_DECODER].attenuation=0; /*reverting the audio decoder volume back to 100% after generating the tone*/
        pAudioMixer->pPortConfig[PORT_PCM_PLAYER].attenuation=pAudioMixer ->MaxAudioMixerAttenuation; /*reverting back the pcm player attenuation to maximum, after tone generation*/

        pAudioMixer->MixConfig.portConfigurations=pAudioMixer->pPortConfig;

        /* Configure all the ports with required  attentuation */
        rv = SHIMconfigureAudioMixerPorts(pAudioMixer->fd,&pAudioMixer->MixConfig);
        if(rv != OK)
        {
            AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_ERROR," SHIMconfigureAudioMixerPorts returned error, thus not retaining the original attenuation on audio decoder ");
        }
    }

    AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_INTERFACE_EXIT,"rval=%d ",rval);
    return rval;

#endif
}

/******************************************************************************
 * Function:      HDIActivateAutoTone()
 * Inputs:         tone_state which is a boolean value
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:  Automatically generate a tone each time a key is pressed
 *                    on the remote controller or the front panel keypad.
 ******************************************************************************/
HDI_STATUS HDIActivateAutoTone(BOOLEAN tone_state)
{

#ifndef USRIO_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined USRIO_ACTIVE
    return NOT_OK;
#else

    /* Enable auto tone generation */
    gRemote.generateTone = tone_state;
    return OK;
#endif
}

/******************************************************************************
 * Function:      HDIGenerateIRMouseCommand()
 * Inputs:         device id, manufacturer code, command
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:
 ******************************************************************************/
HDI_STATUS HDIGenerateIRMouseCommand(IR_DEVICE_TYPE device_code,
                                    USHORT manufacturer_code,
                                    IR_COMMAND command)
{
#ifndef USRIO_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined USRIO_ACTIVE
    return NOT_OK;
#else

    /* Do parameter checking here */
    switch(device_code)
    {
        case IR_DEVICE_VCR:
        case IR_DEVICE_TV:
        case IR_DEVICE_STEREO:
        case IR_DEVICE_DVD:
            break;
        default:
            return PARAMETER_ERROR;
    }

    switch(command)
    {
        case IR_COMMAND_ZERO:
        case IR_COMMAND_ONE:
        case IR_COMMAND_TWO:
        case IR_COMMAND_THREE:
        case IR_COMMAND_FOUR:
        case IR_COMMAND_FIVE:
        case IR_COMMAND_SIX:
        case IR_COMMAND_SEVEN:
        case IR_COMMAND_EIGHT:
        case IR_COMMAND_NINE:
        case IR_COMMAND_POWER_ON:
        case IR_COMMAND_POWER_OFF:
        case IR_COMMAND_RECORD:
        case IR_COMMAND_STOP:
        case IR_COMMAND_ENTER:
        case IR_COMMAND_CHANNEL_UP:
        case IR_COMMAND_CHANNEL_DOWN:
        case IR_COMMAND_PLAY:
        case IR_COMMAND_FAST_FORWARD:
        case IR_COMMAND_REWIND:
        case IR_COMMAND_PAUSE:
        case IR_COMMAND_SKIP_FORWARD:
        case IR_COMMAND_SKIP_REWIND:
        case IR_COMMAND_FACE_HAPPY:
        case IR_COMMAND_FACE_SAD:
            break;
        default:
            return PARAMETER_ERROR;
    }

    /* Insert CDI stuff here */
    return OK;
#endif
}

/******************************************************************************
 * Function:      HDIGenerateIRTransmitterCommand()
 * Inputs:         remote command
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:  send a command to the driver of an internal IR transmitter.
 ******************************************************************************/
#ifndef ADAPT_SHIM_2_HDI_4_0
HDI_STATUS HDIGenerateIRTransmitterCommand (REMOTE_COMMAND command)
{
#ifndef USRIO_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined USRIO_ACTIVE
    return NOT_OK;
#else

    /* Do parameter checking here */
    switch(command)
    {
        case STOP:
        case ON:
        case OFF:
        case RECORD:
            break;
        default:
            return PARAMETER_ERROR;
    }
    /* Insert CDI stuff here */
    return OK;

#endif
    return (FEATURE_NOT_SUPPORTED);
}

/******************************************************************************
 * Function:      HDISetIRAddress()
 * Inputs:         address
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:  SetHDI Address.
 ******************************************************************************/
HDI_STATUS HDISetIRAddress(HDI_IR_ADDRESS address)
{

#ifndef USRIO_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined USRIO_ACTIVE
    return NOT_OK;
#else

    if((address < HDI_IR_PRIMARY) || (address > HDI_IR_QUATERNARY))
    {
        return(PARAMETER_ERROR);
    }

    if ((address == HDI_IR_TERTIARY) || (address == HDI_IR_QUATERNARY))
    {
        return(HARDWARE_RESTRICTION);
    }

    /* insert CDI stuff here */
    return OK;
#endif
}
#endif

#ifdef USR_IO_IR_SUPPORTED

/******************************************************************************
 * Function:      OpenIRDevice()
 * Inputs:         IR which has to be opened
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:  Open the IR device and configure the necessary mode.
 ******************************************************************************/
HDI_STATUS OpenIRDevice(UBYTE remote)
{
    char devicename[NDS_MAX_DEV_LENGTH];
    HDI_STATUS retval=OK;
    int rval;

    memset(devicename,'\0',NDS_MAX_DEV_LENGTH);
    sprintf(devicename, "%s%u", USER_IN_REMOTE, remote);

    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_INTERNAL_ENTRY,"remote = %d",remote);

    /* Open the IR remote device */
    gRemote.device[remote].fd = USERIO_IR_FP_KEY_OPEN(devicename, O_RDONLY);
    if (gRemote.device[remote].fd == -1)
    {
        retval = NOT_OK;
        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"Opening %s failed, errno = %d ",devicename,errno);
    }
    else
    {
        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Opened IR remote  :%s  FD : %d ",devicename,gRemote.device[remote].fd);
        /* Get the capabilities supported by the IR device */
        rval = USERIO_IR_FP_KEYS_IOCTL(gRemote.device[remote].fd, USER_INPUT_GET_CAPS, &gRemote.device[remote].supportedModes);
        if(rval == -1)
        {
            USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"USER_INPUT_GET_CAPS Failed. errno = %d ", errno);
        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"USER_INPUT_GET_CAPS Supported Modes = 0x%x ", gRemote.device[remote].supportedModes);
            /* Check if the IR device supports COOKED Mode of events */
            if(gRemote.device[remote].supportedModes & USER_INPUT_MODE_COOKED)
            {
                /* IRDevice supports COOKED event packets. We are interested in COOKED mode only */
                gRemote.device[remote].mode= USER_INPUT_MODE_COOKED;
                rval = USERIO_IR_FP_KEYS_IOCTL(gRemote.device[remote].fd, USER_INPUT_CONFIGURE, &gRemote.device[remote].mode);
                if(rval == -1)
                {
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"USER_INPUT_CONFIGURE Failed. errno = %d ", errno);
                }
                else
                {
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Successfully configured the mode to COOKED mode");
                }
            }
        }
    }

    if (IsDebugEnabled())
    {
        key_Debug_State = TRUE;
    }
    else
    {
        key_Debug_State = FALSE;
    }

#ifdef FEATURE_ANDROID_PROFILE
     /* Using "/dev/input/eventNum" to send remote key events to android */
    if(retval == OK)
    {
        rval =  Android_OpenEventDevice();
        if(OK != rval)
        {
            retval = NOT_OK;
            USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"Android event device open failed");
        }
    }
#endif


    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_INTERNAL_EXIT,"Status = %d",retval);
    return retval;
}

/******************************************************************************
 * Function:      CloseIRDevice()
 * Inputs:         IR which has to be closed.
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:  Close the IR device.
 ******************************************************************************/
HDI_STATUS CloseIRDevice(UBYTE remote)
{
    HDI_STATUS retval = OK;
    int rval;

    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_INTERNAL_ENTRY,"remote = %d",remote);

    /* Close the IR device */
    rval = USERIO_IR_FP_KEY_CLOSE(gRemote.device[remote].fd);
    if(rval == -1)
    {
        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"IR Device Close Failed. errno = %d ", errno);
        retval = NOT_OK;
    }
    else
    {
        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"IR Device Close success!");
        gRemote.device[remote].fd = -1;
    }

    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_INTERNAL_EXIT,"Status = %d",retval);
    return retval;
}

/******************************************************************************
 * Function:      processIRKey()
 * Inputs:         poll structure and poll time.
 * Ouputs:        poll_timer
 * Returns:       None
 * Description:  Inform the core about the IR Key pressed.
 ******************************************************************************/
#ifdef PASS_THROUGH_KEY_HANDLING
void processIRKey(struct pollfd *key_fd,int *poll_timer)
{
    uint16_t         cdiKey;
    uint32_t         rawCdiKey;
    int                 rval;
    OS_STATUS   os_status;
    uint8_t           buf[KEY_IR_BUF_SIZE];
    void               *pBuf = buf;
    int numKeys  = 0;
    HDI_PL_KEY_HCI payload;

#ifdef SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK
        UBYTE err=OS_NO_ERR;
#endif
#ifdef ENABLE_SWIPE_HANDLING_FOR_NON_PASSTHRU_KEY_HANDLING
		keyDown = false;
#endif
    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_INTERNAL_ENTRY,"");


    payload.input_source = HCI_IR_REMOTE;

    rval = read(key_fd->fd, pBuf,KEY_IR_BUF_SIZE); /* defaults to BLOCKING read() */
    if(rval == -1)
    {
        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT, SHIM_LOG_ERROR, "*E*, User Input - Key read() failed, errno = %d\n", errno);
    }
#ifdef SHIM_BLUETOOTH_DEVICE_SUPPORT
    else if(rval == 0)
    {
       	USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"User Input - Key read() failed, rval == 0");
    	SHIM_USERIO_RemoveBTDevice(key_fd->fd);
    }
#endif
    else
    {
        /* Read operation will return the number of bytes read. Each keyevent is stored in 4 bytes */
        if(rval >= KEY_SIZE)
        {
            for(numKeys = 0 , numKeysPressed = 0; numKeys < (rval/KEY_SIZE) ; numKeys ++)
            {
                /* Get the key */
                rawCdiKey = *(uint32_t *)((uint32_t*)pBuf+numKeys);

                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"rawCdiKey is %#x",rawCdiKey);


                /* Check if the key is swipekey or not */
                if((rawCdiKey>=0x1E500 ) && (rawCdiKey<=0x1E5FF))
                {
#ifdef SHIM_CONFIG_ENABLE_BLINK_COMMAND_LED_FOR_SWIPE
                    if(gRemote.ShowCommandLED )
                    {
                        SHIM_BlinkCommandLED();
                    } 
#endif                
                    SHIMHandle_ProcessSwipeKey(rawCdiKey,poll_timer,FALSE);
                    continue;
                }
                else if ((rawCdiKey>=0xE500 ) && (rawCdiKey<=0xE5FF))
                {
                    continue;
                }

                *poll_timer = POLL_UNTIL_KEY_PRESSED;
                new_frame = TRUE;
                buffer_level = 0;
                #ifdef SWIPE_KEY_FEATURE_ENHANCEMENTS
                second_frame = false;
                first_frame_pending = false;
                ignore_key = FALSE;
                #endif
                /* Check if the keyevent is a key down or a keyup event */
                if (rawCdiKey & KEY_DOWN_MASK)
                {
                    /* We are interested only in the key down events. We inform the core about a
                       key press when keydown event occurs */
                    keyDown = true;
                    payload.button_state = HCI_KEY_DOWN;
                }
                else
                {
                    keyDown = false;
                    payload.button_state = HCI_KEY_UP;
                }

                /* CDI key is stored in the first 16 bits of the keymap buffer */
                cdiKey = rawCdiKey & CDI_KEY_MASK;

                /* Get the HDI mapping for the CDI key */
                if (getHDI_IR_KeyValue(cdiKey, &hdiKey, hdiKey_string) != OK)
                {
                    keyDown = false;
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"UserKeyTask: not able to find mapping of IR key 0x%x \n",cdiKey);
                    continue;
                }

                /* For debugging purpose, if we are interested in printing the key pressed, we can do so by
                using the configuration file userio.cfg by setting HDI_CHANNEL_CHANGE_DBG=1 */
                if (key_Debug_State)
                {
                    printf("SHIM:IR CDI Key Received : 0x%x, HDI Key = 0x%lx Time (in ticks) : ^%lu!\n",cdiKey,hdiKey,OSTimeGet());
                }

                /* Valid key press */
                if((hdiKey > 0))
                {
                    /* If tone generation is required, we have to generate tone for every key press */
                    if (gRemote.generateTone && (keyDown == true))
                    {
                        GenerateTone(0X01);
                    }

                    /* This function will enable displaying of COMMAND LED for every key press. */

#ifdef USR_IO_FP_LED_SUPPORTED
#ifdef SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK
                    if(gRemote.ShowCommandLED)
                    {
                        OSSemPend(irkey_sem,OS_NO_TIMEOUT,&err);
                        if(err!=OS_NO_ERR)
                        {
                            USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Failed to acqurie semaphore");

                        }
                        if((g_fe_locked==TRUE)&&(keyDown==TRUE))
                        {
                            HDIActivateFrontPanelLED(COMMAND_LED, FALSE);
                            OSTimeDly(gRemote.commandLEDBlinkingInterval);
                            HDIActivateFrontPanelLED(COMMAND_LED, TRUE);

                        }
                        else if((g_fe_locked==FALSE)&&(keyDown==TRUE))
                        {
                            HDIActivateFrontPanelLED(COMMAND_LED, TRUE);
                            OSTimeDly(gRemote.commandLEDBlinkingInterval);
                            HDIActivateFrontPanelLED(COMMAND_LED, FALSE);
                        }
                        OSSemPost(irkey_sem);
                    }
#else
                    if (gRemote.ShowCommandLED && (keyDown == true))
                    {
                        SHIM_BlinkCommandLED();
                    }
#endif/*SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK*/
#endif

                    /* Post HDI key to Core */
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH, "IR Key pressed %x\n", hdiKey);
                    payload.button_pressed = hdiKey;
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH, "UserKeyTask: Posting hdiKey = %#lx\n", hdiKey);
                    /* Inform the core about the key pressed */
#if 0
                    TestVoulmeControl(hdiKey);
#endif
#if 0
                    AudioclipTest(hdiKey);
#endif
                    os_status = OSQPostToCore(HDI_EV_KEY_HCI, &payload,(USHORT)sizeof(HDI_PL_KEY_HCI));
                    if(os_status != OK)
                    {
                        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR, "UserKeyTask: OSQPostToCore returned %u\n", os_status);
                    }
                }
            }
        }
    }

    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_INTERNAL_EXIT,"");
}
#elif SHIM_CONFIG_KEY_REPEAT_ENHANCED
void processIRKey(struct pollfd *key_fd,int *poll_timer)
{
    uint16_t         cdiKey;
    uint32_t         rawCdiKey;
    int                 rval;
    OS_STATUS   os_status;
    uint8_t           buf[KEY_IR_BUF_SIZE];
    void               *pBuf = buf;
    int numKeys  = 0;
    HDI_PL_KEY_HCI payload;
#ifdef SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK
    UBYTE err=OS_NO_ERR;
#endif

    keyDown = false;

    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT, SHIM_LOG_INTERNAL_ENTRY,"");

    payload.input_source = HCI_IR_REMOTE;

    rval = read(key_fd->fd, pBuf,KEY_IR_BUF_SIZE); /* defaults to BLOCKING read() */
    if(rval == -1)
    {
       USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT, SHIM_LOG_ERROR, "*E*, User Input - Key read() failed, errno = %d\n", errno);
    }
#ifdef SHIM_BLUETOOTH_DEVICE_SUPPORT
    else if(rval == 0)
    {
       	USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"User Input - Key read() failed, rval == 0");
    	SHIM_USERIO_RemoveBTDevice(key_fd->fd);
    }
#endif
    else
    {
       /* Read operation will return the number of bytes read. Each keyevent is stored in 4 bytes */
        if(rval >= KEY_SIZE)
        {
            for(numKeys = 0 , numKeysPressed = 0; numKeys < (rval/KEY_SIZE) ; numKeys ++)
            {
               /* Get the key */
                rawCdiKey = *(uint32_t *)((uint32_t*)pBuf+numKeys);

                /* Check if the key is swipekey or not */
                if((rawCdiKey>=0x1E500 ) && (rawCdiKey<=0x1E5FF))
                {
#ifdef SHIM_CONFIG_ENABLE_BLINK_COMMAND_LED_FOR_SWIPE
                    if(gRemote.ShowCommandLED )
                    {
                        SHIM_BlinkCommandLED();
                    } 
#endif    
                    SHIMHandle_ProcessSwipeKey(rawCdiKey,poll_timer,FALSE); 
                    continue;
                }
                else  if((rawCdiKey>=0xE500 ) && (rawCdiKey<=0xE5FF))
                {
                    continue;
                }

                new_frame = TRUE;
                buffer_level = 0;
                #ifdef SWIPE_KEY_FEATURE_ENHANCEMENTS
                second_frame = false;
                first_frame_pending = false;
                ignore_key = FALSE;
                #endif
#ifdef FEATURE_ANDROID_PROFILE
                /* CDI key is stored in the first 16 bits of the keymap buffer */
                cdiKey = rawCdiKey & CDI_KEY_MASK;

                /* For debugging purpose, if we are interested in printing the key pressed, we can do so by
                   using the configuration file userio.cfg by setting HDI_CHANNEL_CHANGE_DBG=1 */
                if (key_Debug_State)
                {
                    printf("[IR] CDI Key Received : 0x%x, Time (in ticks) : %lu \n",cdiKey,OSTimeGet());
                }

                /* Get the HDI mapping for the CDI key */
                if (getHDI_IR_KeyValue(cdiKey, &hdiKey, hdiKey_string) != OK)
                {
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"[IR] Not able to find mapping for IR key. (cdiKey = 0x%x)",cdiKey);
                    keyDown = false;
                    *poll_timer = POLL_UNTIL_KEY_PRESSED;
                    continue;
                }
#endif

               /* Check if the keyevent is a key down or a keyup event */
                if (rawCdiKey & KEY_DOWN_MASK)
                {
                    /* We are interested only in the key down events. We inform the core about a
                    key press when keydown event occurs */
                    keyDown = true;
                    *poll_timer = gRemote.keyHoldTime+gRemote.keyRepeatTime;
#ifdef FEATURE_ANDROID_PROFILE
                    if(OK != Android_WriteToEventDevice(hdiKey, HCI_KEY_DOWN))
                    {
                        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"Key sending to android failed");
                    }
#endif
                    payload.button_state = HCI_KEY_DOWN;
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"HCI_KEY_DOWN");

                }
                else
                {
                    keyDown = false;
                    *poll_timer = POLL_UNTIL_KEY_PRESSED;
#ifdef FEATURE_ANDROID_PROFILE
                    if(OK != Android_WriteToEventDevice(hdiKey, HCI_KEY_UP))
                    {
                       USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"Key sending to android failed");
                    }
#endif
                   payload.button_state = HCI_KEY_UP;
                   USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"HCI_KEY_UP");
                }
#ifndef FEATURE_ANDROID_PROFILE
                /* CDI key is stored in the first 16 bits of the keymap buffer */
                cdiKey = rawCdiKey & CDI_KEY_MASK;

                SHIM_APP_PERFORMANCE_MIL_SYS_LOGS("On Read Received[IR] Key:0x%x,State:%s Time(in ticks):%lu",
                       cdiKey, (payload.button_state == HCI_KEY_UP)?"UP":"DOWN", OSTimeGet());

                /* Get the HDI mapping for the CDI key */
                if (getHDI_IR_KeyValue(cdiKey, &hdiKey, hdiKey_string) != OK)
                {
                   keyDown = false;
                   USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"UserKeyTask: not able to find mapping of IR key 0x%x \n",cdiKey);
                   continue;
                }

                /* For debugging purpose, if we are interested in printing the key pressed, we can do so by
                using the configuration file userio.cfg by setting HDI_CHANNEL_CHANGE_DBG=1 */
                if (key_Debug_State)
                {
                   printf("SHIM:IR CDI Key Received : 0x%x, HDI Key = 0x%lx Time (in ticks) : ^%lu!\n",cdiKey,hdiKey,OSTimeGet());
                }
#endif

                /* Valid key press */
                if((hdiKey > 0))
                {
                    /* If tone generation is required, we have to generate tone for every key press */
                    if (gRemote.generateTone && (keyDown == true))
                    {
                        GenerateTone(0X01);
                    }

                    /* This function will enable displaying of COMMAND LED for every key press. */
#ifdef USR_IO_FP_LED_SUPPORTED
#ifdef SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK
                    if(gRemote.ShowCommandLED)
                    {
                        OSSemPend(irkey_sem,OS_NO_TIMEOUT,&err);
                        if(err!=OS_NO_ERR)
                        {
                            USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Failed to acqurie semaphore");

                        }
                        if((g_fe_locked==TRUE)&&(keyDown==TRUE))
                        {
                            HDIActivateFrontPanelLED(COMMAND_LED, FALSE);
                            OSTimeDly(gRemote.commandLEDBlinkingInterval);
                            HDIActivateFrontPanelLED(COMMAND_LED, TRUE);

                        }
                        else if((g_fe_locked==FALSE)&&(keyDown==TRUE))
                        {
                            HDIActivateFrontPanelLED(COMMAND_LED, TRUE);
                            OSTimeDly(gRemote.commandLEDBlinkingInterval);
                            HDIActivateFrontPanelLED(COMMAND_LED, FALSE);
                        }
                        OSSemPost(irkey_sem);
                    }
#else
                    if (gRemote.ShowCommandLED && (keyDown == true))
                    {
                        /* Virtual keys are generated for Bluetooth pairing and connection assistance along with key event. 
                         * No need to blink LED for these keys. */
                        if(HDISHIM_USERIO_IsVirtalKey(hdiKey) != TRUE)
                        {
                            SHIM_BlinkCommandLED();
                        }
                    }
#endif/*SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK*/
#endif
                    pPayload = &hdiKey;
                    /* Post HDI key to Core */
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH, "IR Key pressed %x\n", hdiKey);
                    payload.button_pressed = hdiKey;
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH, "UserKeyTask: Posting hdiKey = %#lx\n", hdiKey);
                    /* Inform the core about the key pressed */
#if 0
                    TestVoulmeControl(hdiKey);
#endif
#if 0
                    AudioclipTest(hdiKey);
#endif
                    #ifdef SWIPE_KEY_FEATURE_ENHANCEMENTS
                    if(rawCdiKey == KEY_SELECT_DOWN)
                    {	
                       last_select_key_sent_time = OSTimeGetInMilliSecs();
                    }
                    #endif
                    os_status = OSQPostToCore(HDI_EV_KEY_HCI, &payload,(USHORT)sizeof(HDI_PL_KEY_HCI));
                    if(os_status != OK)
                    {
                       USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR, "UserKeyTask: OSQPostToCore returned %u\n", os_status);
                    }
                }
            }
        }
    }

    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT, SHIM_LOG_INTERNAL_EXIT,"");
}

#else
void processIRKey(struct pollfd *key_fd,int *poll_timer)
{
    uint16_t         cdiKey;
    uint32_t         rawCdiKey;
    int                 rval;
    OS_STATUS   os_status;
    uint8_t           buf[KEY_IR_BUF_SIZE]; /* buf can hold upto 32 keys (Size of each key is 4 bytes) */
    void               *pBuf = buf;
    int numKeys  = 0;
#ifdef SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK
       UBYTE err=OS_NO_ERR;
#endif
#if defined (SHIM_CONFIG_KEY_INTERVAL_FOR_DISCARD)
    static ULONG prevKey=0;
    static ULONG currKey;
    static ULONG currTime=0,prevTime=0;
#endif

    keyDown = false;

    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_INTERNAL_ENTRY,"");


    rval = read(key_fd->fd, pBuf,KEY_IR_BUF_SIZE); /* defaults to BLOCKING read() */
    if(rval == -1)
    {
        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"User Input - Key read() failed, errno = %d ", errno);
    }
#ifdef SHIM_BLUETOOTH_DEVICE_SUPPORT
    else if(rval == 0)
    {
    	USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"User Input - Key read() failed, rval == 0");
    	SHIM_USERIO_RemoveBTDevice(key_fd->fd);
    }
#endif
    else
    {
        /* Read operation will return the number of bytes read. Each keyevent is stored in 4 bytes */
        if (rval >= KEY_SIZE)
        {
            for(numKeys = 0 , numKeysPressed = 0; numKeys < (rval/KEY_SIZE) ; numKeys ++)
            {
                /* Get the key */
                rawCdiKey = *(uint32_t *)((uint32_t*)pBuf+numKeys);


                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"rawCdiKey is %#x",rawCdiKey);


                /* Check if the key is swipekey or not */
                if((rawCdiKey>=0x1E500 ) && (rawCdiKey<=0x1E5FF))
                {
#ifdef SHIM_CONFIG_ENABLE_BLINK_COMMAND_LED_FOR_SWIPE
                    if(gRemote.ShowCommandLED )
                    {
                        SHIM_BlinkCommandLED();
                    } 
#endif                 
                    SHIMHandle_ProcessSwipeKey(rawCdiKey,poll_timer,FALSE);
                    continue;
                }
                else if((rawCdiKey>=0xE500 ) && (rawCdiKey<=0xE5FF))
                {
                    continue;
                }

                new_frame = TRUE;
                buffer_level = 0;
                #ifdef SWIPE_KEY_FEATURE_ENHANCEMENTS
                first_frame_pending = false;
                second_frame = false;
                ignore_key = FALSE;
                #endif
				
                /* Check if the keyevent is a key down or a keyup event */
                if (rawCdiKey & KEY_DOWN_MASK)
                {
                    /* We are interested only in the key down events. We inform the core about a
                       key press when keydown event occurs */
                    keyDown = true;
                    *poll_timer = gRemote.keyHoldTime+gRemote.keyRepeatTime;
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"[IR] KeyDown poll_timer[%d], Key Hold Time = %d , Key Repeat Time = %d",*poll_timer, gRemote.keyHoldTime,gRemote.keyRepeatTime);
                }
                else
                {
                    keyDown = false;
                    *poll_timer = POLL_UNTIL_KEY_PRESSED;
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"[IR] KeyUp poll_timer[-1]");
                    continue;
                }

                /* CDI key is stored in the first 16 bits of the keymap buffer */
                cdiKey = rawCdiKey & CDI_KEY_MASK;

                /* For debugging purpose, if we are interested in printing the key pressed, we can do so by
                   using the configuration file userio.cfg by setting HDI_CHANNEL_CHANGE_DBG=1 */
                if (key_Debug_State)
                {
                    printf("[IR] CDI Key Received : 0x%x, Time (in ticks) : %lu \n",cdiKey,OSTimeGet());
                }

                /* Get the HDI mapping for the CDI key */
                if (getHDI_IR_KeyValue(cdiKey, &hdiKey, hdiKey_string) != OK)
                {
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"[IR] Not able to find mapping for IR key. (cdiKey = 0x%x)",cdiKey);
                                        keyDown = false;
                                        *poll_timer = POLL_UNTIL_KEY_PRESSED;
                                         continue;
                }

                /* If tone generation is required, we have to generate tone for every key press */
                if (gRemote.generateTone)
                {
                    GenerateTone(0X01);
                }


                /* This function will enable displaying of COMMAND LED for every key press. */
#ifdef USR_IO_FP_LED_SUPPORTED
#ifdef SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK
                if(gRemote.ShowCommandLED)
                {
                    OSSemPend(irkey_sem,OS_NO_TIMEOUT,&err);
                    if(err!=OS_NO_ERR)
                    {
                        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Failed to acqurie semaphore");

                    }
                    if((g_fe_locked==TRUE)&&(keyDown==TRUE))
                    {
                        HDIActivateFrontPanelLED(COMMAND_LED, FALSE);
                        OSTimeDly(gRemote.commandLEDBlinkingInterval);
                        HDIActivateFrontPanelLED(COMMAND_LED, TRUE);

                    }
                    else if((g_fe_locked==FALSE)&&(keyDown==TRUE))
                    {
                        HDIActivateFrontPanelLED(COMMAND_LED, TRUE);
                        OSTimeDly(gRemote.commandLEDBlinkingInterval);
                        HDIActivateFrontPanelLED(COMMAND_LED, FALSE);
                    }
                    OSSemPost(irkey_sem);
                }
#else
                if (gRemote.ShowCommandLED)
                {
                    SHIM_BlinkCommandLED();
                }
#endif/*SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK*/
#endif

                pPayload = &hdiKey;
#if defined (SHIM_CONFIG_KEY_INTERVAL_FOR_DISCARD)
                /* Between two successive keystrokes we are expecting a time gap
                of 500ms. If we receive the same key more than once in 500ms, we
                simply discard that key */
                currKey = hdiKey;
                currTime = OSTimeGet();
                if (( (currKey == prevKey) && ((currTime - prevTime) < (SHIM_CONFIG_KEY_INTERVAL_FOR_DISCARD/10)) && (prevTime >0)) )
                {
                    /* Same key received once again, discard it */
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"[IR] Discarding the HDI Key 0x%x as it is pressed before 500 ms",currKey);
                    continue;
                }
                else
                {
                    prevTime = currTime;
                }
                prevKey = currKey;
#endif
                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"[IR] Posting KEY_PRESS Event. CDI Key: 0x%x, HdiKey: 0x%x (%s) to CORE",cdiKey,hdiKey,hdiKey_string);
                /* Inform the core about the key pressed */
                os_status = OSQPostToCore(hdiKey, pPayload,(USHORT)sizeof(HDI_EV_KEY_PRESS));
                if(os_status != OK)
                {
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"OSQPostToCore returned %d ", os_status);
                }
            }
        }
    }


    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_INTERNAL_EXIT,"");
}
#endif /* PASS_THROUGH_KEY_HANDLING */


void shim_scale_speed_levels(SPEED_LEVEL *speed)
{
    int32_t Digit = 0, loop =0;
    char *aSpeed[]={SHIM_CONFIG_SWIPEKEY_SPEED_LOW,
                       SHIM_CONFIG_SWIPEKEY_SPEED_MEDIUM,
                       SHIM_CONFIG_SWIPEKEY_SPEED_HIGH};
    Digit =(int)((*speed<10)?(*speed+'0'):((*speed-10)+'A'));

    for(loop =0; loop<=HCI_SPEED_HIGH; loop++)
    {
        if( NULL != strchr (aSpeed[loop],Digit))
        {
            *speed = loop;
            USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Swipe speed level %#x", *speed);
            return;
        }
    }

    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"Unmapped Swipe speed level %#x", *speed);
}

void shim_get_probable_dir_speed (HDI_SWIPE_KEY_HCI *buffer, uint32_t buff_count, HDI_SWIPE_KEY_HCI *probable_key)
{
    int32_t i;
    uint32_t dir_count[HCI_DIAGNAL_LEFT_DOWN+1] = {0};
    uint32_t speed_count[HCI_DIAGNAL_LEFT_DOWN+1] = {0};
    uint32_t max_dir = 0;
    #ifdef SWIPE_KEY_FEATURE_ENHANCEMENTS
    bool unique_keys = FALSE;
    bool last_swipe_availale = FALSE;
    #endif

    probable_key->speed_level = -1U;
    probable_key->direction_side = -1U;

    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_INTERNAL_ENTRY,"buff count : %d ",buff_count);

/*********** The below logic loops through the number of keys in the buffer in a frame and counts the number of directions
             and updated in a separate array. Also takes the total count of the speed as per directions.*********/
             /***** dir_count[Cisco left, Right, Up, Down] *******/

    for (i=0;i<buff_count;i++)
    {
        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH, "Keys ===========> %x  : %x",buffer[i].direction_side,buffer[i].speed_level);
        dir_count[buffer[i].direction_side]++;
        speed_count[buffer[i].direction_side] += buffer[i].speed_level;
    }

#ifdef SWIPE_KEY_FEATURE_ENHANCEMENTS
/********** To find whether all keys are unique**********/
/**** This needs to be looped only to Cisco values ***/
/**** The unique_keys variable below mentions if all unique values are in a frame or not *****/

    for (i=0;i<HCI_DIAGNAL_LEFT_DOWN;i++)
    {
        if(dir_count[i] > 1)
        {
            unique_keys = FALSE;
            break;
        }

        unique_keys = TRUE;
    }

    /* if there are unique values in the any frame then the below logic will be executed */
    if(unique_keys)
    {
        /* The below logic checks if time difference between two swipes is 900 msecs then the
           previous swipe is given preference if it is there in the frame, else the first event in the frame is chosen */
        if((last_swipe_sent_time != 0xFFFFFFFF) && ((OSTimeGetInMilliSecs() - last_swipe_sent_time)  <= 900))
        {
            for (i=0;i<buff_count;i++)
            {

                if (last_swipe_sent == buffer[i].direction_side)
                {
                    probable_key->direction_side = buffer[i].direction_side;
                    probable_key->speed_level = speed_count[buffer[i].direction_side];

                    last_swipe_availale = TRUE;
                    last_swipe_sent_time = 0xFFFFFFFF;
                    break;
                }

            }
        }

        /* first event in the frame will be chosen */
        if(last_swipe_availale == FALSE)
        {

            if (dir_count[buffer[0].direction_side])
            {
                if(buff_count > 1)
                {
                    probable_key->direction_side = buffer[0].direction_side;
                    probable_key->speed_level = speed_count[buffer[0].direction_side];

                }
                else
                {
                    if((last_swipe_sent != 0xFFFF) && (last_swipe_sent_time != 0xFFFFFFFF) && ((OSTimeGetInMilliSecs() - last_swipe_sent_time)  <= 900))
                    {
                        probable_key->direction_side = last_swipe_sent;
                        probable_key->speed_level = speed_count[buffer[0].direction_side];
                    }
                    else
                    {
                        probable_key->direction_side = buffer[0].direction_side;
                        probable_key->speed_level = speed_count[buffer[0].direction_side];
                    }
                }
            }

            last_swipe_sent_time = 0xFFFFFFFF;
        }

    }
    else
#endif
    {

        /* Find the most recurred direction */
        /* HCI_DIAGNAL_LEFT_DOWN - denotes the total no of Cisco directions possible which is around 8 including the diagnol values*/
        /*max_dir is initially 0, dir_count[index] itself indicates the direction*/
        /*dir_count[0]++*/
        for (i=0;i<=HCI_DIAGNAL_LEFT_DOWN;i++)
        {

            if (max_dir < dir_count[i])
            {
                max_dir = dir_count[i]; /*max_dir is storing the number of direction occurences*/
                probable_key->direction_side = i;
                probable_key->speed_level = speed_count[i]/max_dir;

            }
        }

    }
#ifdef SWIPE_KEY_FEATURE_ENHANCEMENTS
    last_swipe_sent = probable_key->direction_side;
#endif
    /* Scale the speed to fit in to range low, Med, High */
    shim_scale_speed_levels(&probable_key->speed_level);

    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_INTERNAL_EXIT," Probable Direction : %x  Probable Speed : %x",probable_key->direction_side,probable_key->speed_level);

    return;


}


void SHIMHandle_ProcessSwipeKey(uint32_t MouseKey,int *poll_timer, bool skip)
{
#ifdef SHIM_CONFIG_ENABLE_SWIPE_KEY_HANDLING
    char *aDirection[]={SHIM_CONFIG_SWIPEKEY_DIRECTION_LEFT,
                              SHIM_CONFIG_SWIPEKEY_DIRECTION_RIGHT,
                              SHIM_CONFIG_SWIPEKEY_DIRECTION_UP,
                              SHIM_CONFIG_SWIPEKEY_DIRECTION_DOWN,
                              SHIM_CONFIG_DIAGNAL_RIGHT_UP,
                              SHIM_CONFIG_DIAGNAL_RIGHT_DOWN,
                              SHIM_CONFIG_DIAGNAL_LEFT_UP,
                              SHIM_CONFIG_DIAGNAL_LEFT_DOWN
    #ifdef SWIPE_KEY_FEATURE_ENHANCEMENTS
                              ,SHIM_CONFIG_SWIPEKEY_IGNORE_KEYS
    #endif
                              };
    uint32_t Direction=-1;
    int32_t Digit = 0,loop = 0, Speed;
    HDI_SWIPE_KEY_HCI probable_key = {-1};
    static HDI_SWIPE_KEY_HCI first_frame;
    OS_STATUS   os_status = OS_NO_ERR;
    ULONG curr_time = OSTimeGetInMilliSecs();

    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_INTERNAL_ENTRY,"Skip : %d , poll_timer: %d\n",skip, *poll_timer);

#ifdef SWIPE_KEY_FEATURE_ENHANCEMENTS
    if ((skip == true) && (first_frame_pending == true))
    {
        /*** The below logic checks if time difference between select and the swipe key is 900 msecs and the number of,
        swipe keys received are only 1 then the swipe key will be ignored.***/
        if((last_select_key_sent_time != 0xFFFFFFFF) && ((OSTimeGetInMilliSecs() - last_select_key_sent_time)  <= 1500))
        {
            last_select_key_sent_time = 0xFFFFFFFF;
            if((buffer_level == 1) && (!ignore_key))
            {
                buffer_level = 0;
                gSwipeEventStartTime = curr_time;

                *poll_timer = gRemote.swipe_poll_period;

                first_frame_pending = false;
                return;
            }
        }

        shim_get_probable_dir_speed(gSwipeKey,buffer_level,&probable_key);

        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"POSTING To CORE SwipeKey Direction %#x Speed %#x",
                                    gSwipeKey[buffer_level].direction_side,gSwipeKey[buffer_level].speed_level);


        last_swipe_sent_time = curr_time;

        os_status =  OSQPostToCore(HDI_EV_SWIPE_KEY_HCI,&probable_key , (USHORT)sizeof(HDI_SWIPE_KEY_HCI));

        if(os_status != OK)
        {
            USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"OSQPostToCore returned %d ", os_status);
        }

        ignore_key = FALSE;
        buffer_level = 0;
        gSwipeEventStartTime = curr_time;

        *poll_timer = gRemote.swipe_poll_period;

        first_frame_pending = false;
        return;
    }
    else if(first_frame_pending == true)
    {
        *poll_timer = 230 + gSwipeEventStartTime - curr_time;


        if(*poll_timer < 0)
        {
            /*** The below logic checks if time difference between select and the swipe key is 900 msecs and the number of,
                swipe keys received are only 1 then the swipe key will be ignored.***/
            if((last_select_key_sent_time != 0xFFFFFFFF) && ((OSTimeGetInMilliSecs() - last_select_key_sent_time)  <= 1500))
            {
                last_select_key_sent_time = 0xFFFFFFFF;
                if((buffer_level == 1) && (!ignore_key))
                {
                    buffer_level = 0;
                    gSwipeEventStartTime = curr_time;

                    *poll_timer = gRemote.swipe_poll_period;

                    first_frame_pending = false;
                    return;
                }
            }

            shim_get_probable_dir_speed(gSwipeKey,buffer_level,&probable_key);

            USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"POSTING To CORE SwipeKey Direction %#x Speed %#x",
                                        gSwipeKey[buffer_level].direction_side,gSwipeKey[buffer_level].speed_level);

            last_swipe_sent_time = curr_time;

            os_status =  OSQPostToCore(HDI_EV_SWIPE_KEY_HCI,&probable_key , (USHORT)sizeof(HDI_SWIPE_KEY_HCI));

            if(os_status != OK)
            {
                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"OSQPostToCore returned %d ", os_status);
            }

            ignore_key = FALSE;
            buffer_level = 0;
            gSwipeEventStartTime = curr_time;

            *poll_timer = gRemote.swipe_poll_period;

            first_frame_pending = false;
            return;
        }

    }
#endif
    /* On timeout - if no keys are available, reset the poll timer and frame variables  for a fresh start */
    if (skip== true && (buffer_level == 0))
    {
        new_frame = true;
        second_frame = false;
#ifdef SWIPE_KEY_FEATURE_ENHANCEMENTS
        ignore_key = FALSE;
        first_frame_pending = FALSE;
#endif
        *poll_timer = POLL_UNTIL_KEY_PRESSED;
        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_INTERNAL_EXIT,"poll_timer : %d", *poll_timer);
        return;
    }
    /* if after a timeout, data is available on buffer - then post the data if its not second frame.
    The second frame data shall be posted only if there is a increase in speed, given that the direction remains same */
    else if (skip == true && buffer_level != 0)
    {
        /* Find the probable direction and average out the speed in that direction */
        shim_get_probable_dir_speed(gSwipeKey,buffer_level,&probable_key);

        if (second_frame == false)
        {

            /* Post the frame to core after averaging the speed */
            USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"POSTING To CORE SwipeKey Direction %#x Speed %#x",
                                        probable_key.direction_side,probable_key.speed_level);
#ifdef SWIPE_KEY_FEATURE_ENHANCEMENTS
            last_swipe_sent_time = curr_time;
#endif

            os_status =  OSQPostToCore(HDI_EV_SWIPE_KEY_HCI,&probable_key , (USHORT)sizeof(HDI_SWIPE_KEY_HCI));

            if(os_status != OK)
            {
                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"OSQPostToCore returned %d ", os_status);
            }
        }
        else
        {
#ifndef SWIPE_KEY_FEATURE_ENHANCEMENTS
            /* The second frame shall be sent only if the direction remains same and the speed changes */
            if ((probable_key.direction_side == first_frame.direction_side) && ((first_frame.speed_level + 5) < probable_key.speed_level))
#endif
            {
                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"POSTING To CORE, not discarding the second frame SwipeKey Direction %#x Speed %#x",
                                        probable_key.direction_side,probable_key.speed_level);
#ifdef SWIPE_KEY_FEATURE_ENHANCEMENTS
                last_swipe_sent_time = curr_time;
#endif

                os_status =  OSQPostToCore(HDI_EV_SWIPE_KEY_HCI,&probable_key , (USHORT)sizeof(HDI_SWIPE_KEY_HCI));

                if(os_status != OK)
                {
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"OSQPostToCore returned %d ", os_status);
                }
            }
            second_frame = false;
        }
        buffer_level = 0;
        *poll_timer = gRemote.swipe_poll_period;
        gSwipeEventStartTime = curr_time;
        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_INTERNAL_EXIT,"poll_timer : %d", *poll_timer);

        return;
    }

    /* Extract the 0th Byte Value for direction */
    Direction = (MouseKey & 0x000F);

    /* Extract the 1st Byte Value for speed limit */
    Speed =  ((MouseKey & 0x00F0) >> 4);


    Digit =(int)((Direction<10)?(Direction+'0'):((Direction-10)+'A'));
#ifdef SWIPE_KEY_FEATURE_ENHANCEMENTS
    for(loop =0; loop<=(HCI_DIAGNAL_LEFT_DOWN+1); loop++)
#else
    for(loop =0; loop<=HCI_DIAGNAL_LEFT_DOWN; loop++)
#endif
    {
        if( NULL != strchr (aDirection[loop],Digit))
        {
            gSwipeKey[buffer_level].direction_side = loop;
            USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Swipe Direction %#x", gSwipeKey[buffer_level].direction_side);
            break;
        }
    }

#ifdef SWIPE_KEY_FEATURE_ENHANCEMENTS
    if(loop == (HCI_DIAGNAL_LEFT_DOWN+1))
    {
        if(new_frame || first_frame_pending)
        {
            ignore_key = TRUE;
        }
        return;
    }
#endif

    /* Speed is still in levels of 1-15, range conversion of speed is done before posting it to core */
    gSwipeKey[buffer_level].speed_level = Speed;


    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Direction[%u]  Speed[%u]",
                gSwipeKey[buffer_level].direction_side,gSwipeKey[buffer_level].speed_level);

    buffer_level++;

    /* New frame's first event shall be posted to core */
    if (new_frame)
    {

#ifdef SWIPE_KEY_FEATURE_ENHANCEMENTS
        first_frame_pending = true;
        *poll_timer = 230;
        gSwipeEventStartTime = curr_time;
        first_frame.direction_side = gSwipeKey[buffer_level].direction_side;
        first_frame.speed_level = gSwipeKey[buffer_level].speed_level;
        second_frame = true;
        new_frame = false;
#else
        buffer_level--;

        shim_scale_speed_levels (&gSwipeKey[buffer_level].speed_level);

        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"POSTING To CORE SwipeKey Direction %#x Speed %#x",
                                    gSwipeKey[buffer_level].direction_side,gSwipeKey[buffer_level].speed_level);

        os_status =  OSQPostToCore(HDI_EV_SWIPE_KEY_HCI,&gSwipeKey[buffer_level] , (USHORT)sizeof(HDI_SWIPE_KEY_HCI));

        if(os_status != OK)
        {
            USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"OSQPostToCore returned %d ", os_status);
        }
        new_frame = false;
        gSwipeEventStartTime = curr_time;

        *poll_timer = gRemote.swipe_poll_period;
        first_frame.direction_side = gSwipeKey[buffer_level].direction_side;
        first_frame.speed_level = gSwipeKey[buffer_level].speed_level;
        second_frame = true;
    
#endif
    }
    else
    {
        #ifdef SWIPE_KEY_FEATURE_ENHANCEMENTS
        if(first_frame_pending == false)
        #endif
        {
            *poll_timer = gRemote.swipe_poll_period + gSwipeEventStartTime - curr_time;

            /* After new frame, the second frame shall be posted after 200ms <poll period> only if the speed increases in the same direction.
            The third frame and then onwards shall be posted to core every 200ms after averaging out the speed and identifying the probable direction */
            if (*poll_timer < 0)
            {
                shim_get_probable_dir_speed(gSwipeKey,buffer_level,&probable_key);
                if (second_frame == false)
                {


                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"POSTING To CORE SwipeKey Direction %#x Speed %#x",
                                            probable_key.direction_side,probable_key.speed_level);
                    #ifdef SWIPE_KEY_FEATURE_ENHANCEMENTS
                    last_swipe_sent_time = curr_time;
                    #endif
                    os_status =  OSQPostToCore(HDI_EV_SWIPE_KEY_HCI,&probable_key , (USHORT)sizeof(HDI_SWIPE_KEY_HCI));

                    if(os_status != OK)
                    {
                        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"OSQPostToCore returned %d ", os_status);
                    }
                }
                else
                {
                    #ifndef SWIPE_KEY_FEATURE_ENHANCEMENTS
                    if ((probable_key.direction_side == first_frame.direction_side) && ((first_frame.speed_level) < probable_key.speed_level))
                    #endif
                    {
                        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"POSTING To CORE, not discarding the second frame SwipeKey Direction %#x Speed %#x",
                                                probable_key.direction_side,probable_key.speed_level);
                        #ifdef SWIPE_KEY_FEATURE_ENHANCEMENTS
                        last_swipe_sent_time = curr_time;
                        #endif
                        os_status =  OSQPostToCore(HDI_EV_SWIPE_KEY_HCI,&probable_key , (USHORT)sizeof(HDI_SWIPE_KEY_HCI));

                        if(os_status != OK)
                        {
                            USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"OSQPostToCore returned %d ", os_status);
                        }
                    }
                    second_frame = false;
                }

                buffer_level = 0;

                gSwipeEventStartTime = curr_time;

                *poll_timer = gRemote.swipe_poll_period;
            }
            new_frame = false;
        }

    }


    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_INTERNAL_EXIT,"poll_timer : %d", *poll_timer);
    return;
#endif SHIM_CONFIG_ENABLE_SWIPE_KEY_HANDLING
}

#endif /* USR_IO_IR_SUPPORTED */


