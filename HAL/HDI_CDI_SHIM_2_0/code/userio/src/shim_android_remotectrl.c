/*****************************************************************************
 *  Copyright (c) 2012  : NDS Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Android
 *  Task/Module Name    :  HDI to CDI Conversion Layer
 *  File Name           :  shim_android_remotectrl.c
 *  Author              :  Sujith S 
 *  Originated          :  10/05/2012
 *
 *  Description         :  Implementation of Android Remote control device
 *
 ******************************************************************************/
 /*
 CQ=>ULive01499298 - Request to add the Evolution Gaming profile Phase-2 Changes(Contig Memory Management) in MH SHIM component - CI_306 
 CQ=>ULive01723208 - [EGP] Add remote colour key support for android profile - CI_339
 CQ=>ULive01727170 - [EGP] STB hangs if Home Menu Hot key is pressed while in Game portal or inside games - CI_357 
 */
 
#include <stdlib.h>

#ifdef FEATURE_ANDROID_PROFILE

#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <linux/stat.h>
#include <linux/input.h>
#include <sys/stat.h>
#include <stdio.h>
#include <unistd.h>

#include <sys/time.h>
#include <time.h>

#include "shim_debug.h"
#include "type.h"
#include "hditype.h"
#include "hdievent.h"
#include "shim_android_remotectrl.h"

#include <utils/Log.h>

/* Global variables */
static ANDROID_EVENT_DEVICE_t gEvent;


/* Function declarations */
HDI_STATUS Android_OpenEventDevice(void);
HDI_STATUS Android_CloseEventDevice(void);
static unsigned int HdiToAndroidKey(ULONG);
HDI_STATUS Android_WriteToEventDevice(ULONG event, ULONG state);


/******************************************************************************
 * Function:     Android_OpenEventDevice()
 * Inputs:        none
 * Ouputs:        none
 * Returns:       status : OK on Success
 *                                NOT_OK on Failure
 * Description:   Open the event device for Android
 ******************************************************************************/
HDI_STATUS Android_OpenEventDevice()
{
    HDI_STATUS status = NOT_OK;
    int number = 0;
    gEvent.fd = 0;
    char deviceName[ANDROID_EVENTDEV_NAME_LEN];
    char devicePath[ANDROID_EVENTDEV_PATH_LEN];

    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,LOG_FUNCTION_ENTRY,"");

    for(number  = 0; number < ANDROID_EVENTDEV_MAX; number++)
    {
        memset(&devicePath, 0, ANDROID_EVENTDEV_PATH_LEN);
        sprintf(devicePath, "%s%u", ANDROID_EVENTDEV_PATH, number);
        /* open the /dev/input/eventNum device and returns the file descriptor */
        gEvent.fd = ANDROID_EVENTDEV_OPEN(devicePath, O_RDWR);
        if(gEvent.fd < 0)
        {
            USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,
                    SHIM_LOG_ERROR,"NDS_ANDROID_EVENT : Event Device open failed \n");
        }
        else
        {
            if(ioctl(gEvent.fd, EVIOCGNAME(sizeof(deviceName) - 1), &deviceName) < 1) {

            } else {
                deviceName[sizeof(deviceName) - 1] = '\0';
            }
            /* NDS event device is given the name "Android_NDS_Remote_Control" which is immutable
             * unless driver is recompiled with the new name. */

            if(0 == strcmp(ANDROID_EVENTDEV_NAME, deviceName))
            {
                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,
                        SHIM_LOG_DEBUG_MED,"NDS_ANDROID_EVENT : Event Device %s opened successfully\n", deviceName);
                status = OK;
                break;

            }
            else
            {
                /* close any other opened devices */
                ANDROID_EVENTDEV_CLOSE(gEvent.fd);
            }

        }
    }
    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,LOG_FUNCTION_EXIT," ");
    return status;
}

/******************************************************************************
 * Function:    Android_CloseEventDevice()
 * Inputs:        none
 * Ouputs:        none
 * Returns:       status : OK on Success
 *                                NOT_OK on Failure
 * Description:   Close the event device for Android
 ******************************************************************************/
HDI_STATUS Android_CloseEventDevice()
{
    HDI_STATUS status = OK;
    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,LOG_FUNCTION_ENTRY,"");
    status = ANDROID_EVENTDEV_CLOSE(gEvent.fd);
    if(OK != status)
    {
		USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT, SHIM_LOG_ERROR,"NDS_ANDROID_EVENT : Event Device failed to close\n");
		status = NOT_OK;
    }
    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,LOG_FUNCTION_EXIT," ");
    return status;
}

/******************************************************************************
 * Function:      HdiToAndroidKey()
 * Inputs:        event - HDI key value
 * Ouputs:        keyAndroid - Android key value
 * Returns:       keyAndroid - Android key value
 * Description:   convert HDI keys to Android Keys
 ******************************************************************************/
static unsigned int HdiToAndroidKey(ULONG event)
{
    unsigned short keyAndroid = 0;
    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,LOG_FUNCTION_ENTRY,"");
    switch(event)
    {
		case HDI_EV_IR_KEY_UP       :  keyAndroid = ANDROID_KEYEVENT_KEYUP;
						   break;
		case HDI_EV_IR_KEY_DOWN     :  keyAndroid = ANDROID_KEYEVENT_KEYDOWN;
						   break;
		case HDI_EV_IR_KEY_LEFT     :  keyAndroid = ANDROID_KEYEVENT_KEYLEFT;
						   break;
		case HDI_EV_IR_KEY_RIGHT    :  keyAndroid = ANDROID_KEYEVENT_KEYRIGHT;
						   break;
		case HDI_EV_IR_KEY_SELECT   :  keyAndroid = ANDROID_KEYEVENT_KEYSELECT;
						   break;
		case HDI_EV_IR_KEY_ZERO     :  keyAndroid = ANDROID_KEYEVENT_KEYZERO;
						   break;
		case HDI_EV_IR_KEY_ONE      :  keyAndroid = ANDROID_KEYEVENT_KEYONE;
						   break;
		case HDI_EV_IR_KEY_TWO      :  keyAndroid = ANDROID_KEYEVENT_KEYTWO;
						   break;
		case HDI_EV_IR_KEY_THREE    :  keyAndroid = ANDROID_KEYEVENT_KEYTHREE;
						   break;
		case HDI_EV_IR_KEY_FOUR     :  keyAndroid = ANDROID_KEYEVENT_KEYFOUR;
						   break;
		case HDI_EV_IR_KEY_FIVE     :  keyAndroid = ANDROID_KEYEVENT_KEYFIVE;
						   break;
		case HDI_EV_IR_KEY_SIX      :  keyAndroid = ANDROID_KEYEVENT_KEYSIX;
						   break;
		case HDI_EV_IR_KEY_SEVEN    :  keyAndroid = ANDROID_KEYEVENT_KEYSEVEN;
						   break;
		case HDI_EV_IR_KEY_EIGHT    :  keyAndroid = ANDROID_KEYEVENT_KEYEIGHT;
						   break;
		case HDI_EV_IR_KEY_NINE     :  keyAndroid = ANDROID_KEYEVENT_KEYNINE;
						   break;
						   /* GUIDE is not available in gingerbread, so GUIDE  is mapped to MENU */				   
		case HDI_EV_IR_KEY_GUIDE    :  keyAndroid = ANDROID_KEYEVENT_KEYGUIDE;
						   break;
		case HDI_EV_IR_KEY_STANDBY  :  keyAndroid = ANDROID_KEYEVENT_POWER;
						   break;
		case HDI_EV_IR_KEY_MENU     :  keyAndroid = ANDROID_KEYEVENT_KEYMENU;
						   break;
		case HDI_EV_IR_KEY_CANCEL   :  keyAndroid = ANDROID_KEYEVENT_KEYEXIT ;
						   break;
		case HDI_EV_IR_KEY_INFO     :  keyAndroid = ANDROID_KEYEVENT_INFO;
						   break;
		case HDI_EV_IR_KEY_VOLUME_UP:  keyAndroid = ANDROID_KEYEVENT_VOLUP;
						   break;
		case HDI_EV_IR_KEY_VOLUME_DN:  keyAndroid = ANDROID_KEYEVENT_VOLDN;
					       break;

		case HDI_EV_IR_KEY_RED      :  keyAndroid = ANDROID_KEYEVENT_KEYRED;
					       break;
		case HDI_EV_IR_KEY_GREEN    :  keyAndroid = ANDROID_KEYEVENT_KEYGREEN;
					       break;
		case HDI_EV_IR_KEY_YELLOW   :  keyAndroid = ANDROID_KEYEVENT_KEYYELLOW;
					       break;
		case HDI_EV_IR_KEY_BLUE     :  keyAndroid = ANDROID_KEYEVENT_KEYBLUE;
					       break;
		case HDI_EV_IR_KEY_TV       :  keyAndroid = ANDROID_KEYEVENT_NONE;
					       break;

		case HDI_EV_IR_KEY_RECORD   :  keyAndroid = ANDROID_KEYEVENT_SPACE;
					       break;
						  
		default                     :  keyAndroid = ANDROID_KEYEVENT_NONE;
    }
    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,LOG_FUNCTION_EXIT," ");
    return keyAndroid;
}

/******************************************************************************
 * Function:     Android_WriteToEventDevice()
 * Inputs:        event : HDI key value
 * Ouputs:        none
 * Returns:       status : OK on Success
 *                                NOT_OK on Failure
 * Description:   Write the event to event device
 ******************************************************************************/
HDI_STATUS Android_WriteToEventDevice(ULONG event, ULONG state)
{
    HDI_STATUS status = OK;
    unsigned short keyAndroid = ANDROID_KEYEVENT_NONE;
    struct input_event key;
    int ret;

    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,LOG_FUNCTION_ENTRY,"");
    if(ANDROID_KEYEVENT_NONE != (keyAndroid = HdiToAndroidKey(event)))
    {
	key.type = ANDROID_DRIVER_EV_KEY;
	key.code = keyAndroid;
	key.value = state;       /* KEY DOWN */
	ret = ANDROID_EVENTDEV_WRITE(gEvent.fd, &key, sizeof(struct input_event));
	if(ret <= 0)
	{
	    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT, 
		    SHIM_LOG_ERROR,"NDS_ANDROID_EVENT : Write failed for event device");
	}	

    key.type = ANDROID_DRIVER_EV_SYN;
	key.code =  0x00;
	key.value = 0x00;         
	ret = ANDROID_EVENTDEV_WRITE(gEvent.fd, &key, sizeof(struct input_event));
	if(ret <= 0)
	{
	    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT, 
		    SHIM_LOG_ERROR,"NDS_ANDROID_EVENT : Write failed for event device");
	}	
    }
    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,LOG_FUNCTION_EXIT," ");
    return status;
}

#endif /* FEATURE_ANDROID_PROFILE */




