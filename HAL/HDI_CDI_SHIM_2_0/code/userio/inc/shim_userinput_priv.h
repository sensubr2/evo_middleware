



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
 *  File Name           :  shim_userinput.c
 *  Author               :
 *  Originated          :  14/08/2013
 *
 *  Description         :  Implementation of Userinput devices
 *
 ******************************************************************************
 *  Modification History  (Ref. CVS for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:                             $$Date:                                    $
 *  $Revision:   1.1  $$Author:   nagaraj  $$Date:   Aug 14 2013 19:09:29  $
 *******************************************************************************/
 
 /*
     CQ=>ULive01739760-Changes in SHIM to support the Input Helper CI_370
 */

#ifndef HDIUSRINPUT_PRIV_H
#define HDIUSRINPUT_PRIV_H




#define DBG_ERR_ON
#define DBG_ASSERT_ON
#undef DBG_IOCTL_ON
//#include "hdidebug.h"

#include <stdio.h>    
#include <string.h>   

#include <errno.h>   
#include <fcntl.h>    
#include <unistd.h>  
#include <stropts.h> 
#include <stdint.h>   
#include <stdbool.h> 
#include <poll.h>

/* CDI Headers */
#include <common.h>
#include <userinput.h>
#include <fpindicator.h>
#include <fpsegmenteddisplay.h>

#include "type.h"
#include "hditype.h"
#include "hdiusrio.h"
#include "device.h"

#ifdef WIN32
#define CDI_IOCTL_DEFINITIONS    "nds/ioctl_magic.h" /* needed for <userinput.h> */
#endif /* ifdef STBS_ENVIRONMENT */

#include "hdievent.h"  /* equivallent HDI Header */
#include "ucos.h"
#include "hdicore.h" /* driver_sync_sem */

#ifdef SHIM_CONFIG_USR_IO_SWITCH_SUPPORT
#include "switch.h"
#include "hdiscart.h"
#endif
#include "swconfig.h"
#include "drvinit.h"
#include "shim_debug.h"
#include "hdiusrio.h"
#include "hdishim_common.h"

#define 	USER_INPUT_DEVICE_TYPE__MAX_STR_LEN (16)
#define		MAX_USER_INPUT_DEVICES_SUPPORTED  (5) /*maximum number of user input devices supported hardcoded as of now*/

typedef enum 
{
	FRONTPANEL=0,
	REMOTE,
	KEYBOARD,
	MOUSE,
	TOUCHPAD		
}SHIMInputDeviceType;


typedef struct shimInputDeviceCaps_cdi
{
    uint32_t  features;
    uint32_t  events;
    uint16_t  properties;
} SHIMInputDeviceCaps;
typedef struct shimInputDeviceInfo_cdi
{
    DeviceName  device;
    uint16_t    vendorId;
    uint16_t    productId;
} SHIMInputDeviceInfo;

typedef struct shimInputEvent_cdi
{
    struct timeval  time;
    uint16_t        type;
    uint16_t        code;
    int32_t         value;
} SHIMInputEvent;
typedef struct _userinputdev_
{
	int 		keyHoldTime; /*equivalent to key Delay*/
	int 		keyRepeatTime; /*equivalent to key Period time*/   
	bool 		featureKeyRepeat; /*key repeat is supported by the device*/
	int 		fd;               /*fd of the device*/
	SHIMInputDeviceType dev_type;	/*device type example frontpanel or remote*/
	SHIMInputDeviceInfo devInfo;    /*device info with dev_name vendorID productID*/
	SHIMInputDeviceCaps caps;       /*to get the capabilities of the device*/
	SHIMInputEvent 		input_event;    /*input event of the device which tells the key code , key value */
}USER_INPUT_DEV;


typedef struct _shim_userinput_device
{
	uint32_t numDevices;          /*number of devices active*/
	XUserInputInterfaceV0   fps;  /*function pointers to helper*/
	USER_INPUT_DEV *userInputDev; /*userInput device info*/
}SHIM_USERINPUT_DEVICE;	





#endif
