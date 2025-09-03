/*****************************************************************************
 *  Copyright (c) 2006  : NDS
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Android
 *  Task/Module Name    :  Shim interface for user input/output 
 *  File Name           :  shim_android_remotectrl.h
 *  Author              :  Sujith S
 *  Date                :  10-05-2012 
 *
 *  Description         :  Contains key conversion for HDI to ANDROID keyboard
 *
 ******************************************************************************/
 /*
 CQ=>ULive01499298 - Request to add the Evolution Gaming profile Phase-2 Changes(Contig Memory Management) in MH SHIM component - CI_306 
 CQ=>ULive01723208 - [EGP] Add remote colour key support for android profile - CI_339
 */

#ifndef __SHIM_ANDROID_REMOTECTRL_H_
#define __SHIM_ANDROID_REMOTECTRL_H_

/* Some the keyboard keys are not mapped but can be mapped once ICS
   is available. files to check are : 
   KeycodeLabels.h
   */


#define ANDROID_KEYPRESS_DN            0x01
#define ANDROID_KEYPRESS_UP            0x00
#define ANDROID_DRIVER_KEYREPEAT       0x02

#define ANDROID_DRIVER_EV_KEY          0x01
#define ANDROID_DRIVER_EV_SYN          0x00



#define ANDROID_KEYEVENT_NONE          0x00

#define ANDROID_KEYEVENT_KEYUP         0x67 
#define ANDROID_KEYEVENT_KEYDOWN       0x6C
#define ANDROID_KEYEVENT_KEYLEFT       0x69
#define ANDROID_KEYEVENT_KEYRIGHT      0x6A
#define ANDROID_KEYEVENT_KEYSELECT     0x1C
#define ANDROID_KEYEVENT_KEYEXIT       0x01


#define ANDROID_KEYEVENT_KEYONE        0x02
#define ANDROID_KEYEVENT_KEYTWO        0x03
#define ANDROID_KEYEVENT_KEYTHREE      0x04 
#define ANDROID_KEYEVENT_KEYFOUR       0x05
#define ANDROID_KEYEVENT_KEYFIVE       0x06
#define ANDROID_KEYEVENT_KEYSIX        0x07
#define ANDROID_KEYEVENT_KEYSEVEN      0x08
#define ANDROID_KEYEVENT_KEYEIGHT      0x09
#define ANDROID_KEYEVENT_KEYNINE       0x0A
#define ANDROID_KEYEVENT_KEYZERO       0x0B

#define ANDROID_KEYEVENT_POWER         0x00
#define ANDROID_KEYEVENT_KEYGUIDE      0x3B      /* 0x3B maps to F1 in keyboard, value should be 0x8B for Project-A Event Device */
#define ANDROID_KEYEVENT_SPACE         0x39
#define ANDROID_KEYEVENT_KEYMENU       0x00

#define ANDROID_KEYEVENT_MUTE          0x00
#define ANDROID_KEYEVENT_VOLUP         0x00
#define ANDROID_KEYEVENT_VOLDN         0x00

#define ANDROID_KEYEVENT_CHNDN         0x6D
#define ANDROID_KEYEVENT_CHNUP         0x68


#define ANDROID_KEYEVENT_KEYRED        0x01 
#define ANDROID_KEYEVENT_KEYGREEN      0x18f 
#define ANDROID_KEYEVENT_KEYYELLOW     0x190
#define ANDROID_KEYEVENT_KEYBLUE       0x191
#define ANDROID_KEYEVENT_INFO          0x00


#define ANDROID_KEYEVENT_MEDIAPLAY     0x00 
#define ANDROID_KEYEVENT_MEDIASTOP     0x00  
#define ANDROID_KEYEVENT_MEDIAPAUSE    0x00 
#define ANDROID_KEYEVENT_MEDIAFFW      0x00
#define ANDROID_KEYEVENT_MEDIAREW      0x00
#define ANDROID_KEYEVENT_MEDIAPREV     0x00
#define ANDROID_KEYEVENT_MEDIANEXT     0x00
#define ANDROID_KEYEVENT_MEDIAREC      0x00


#define ANDROID_EVENTDEV_PATH_LEN      64
/* "/dev/input/event" is the predefined name for the kernel event devices */
#define ANDROID_EVENTDEV_PATH          "/dev/input/event" 

#define ANDROID_EVENTDEV_OPEN          open
#define ANDROID_EVENTDEV_CLOSE         close
#define ANDROID_EVENTDEV_WRITE         write
#define ANDROID_EVENTDEV_NAME          "Android_NDS_Remote_Control"
#define ANDROID_EVENTDEV_NAME_LEN      80
#define ANDROID_EVENTDEV_MAX           10 

/* Structures stores the device fd */
typedef struct __ANDROID_EVENT_DEVICE 
{ 
    int fd; 
}ANDROID_EVENT_DEVICE_t;

#endif /* end of __SHIM_ANDROID_REMOTECTRL_H_ */

