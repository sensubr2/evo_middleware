/*****************************************************************************
  Copyright (c) 2016: Cisco Limited

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco Limited.
  Use of this material without an express licence from Cisco Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*******************************************************************************  
*                                                                             *
*  Project Name        :  SHIM                                                *
*  Task/Module Name    :  HID key handling module                             *
*  File Name           :  shim_hidkeys.c                                      *
*  Author              :                                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module contains HID key handling operations    *
*                                                                             *                                                                      *
******************************************************************************/

#include<stdio.h>
#include<string.h>
#include<unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include<linux/input.h>

#include "shim_usrio_priv.h"
#include "shim_output.h"
#include "shim_audiomixer.h"
#include "hdishim_transcoder.h"
#include "hdishim_common.h"


#include "hdievent.h"
#include "ucos.h"

#define HID_KEY_USAGE_PAGE_KEYBOARD  0x07
#define HID_KEY_USAGE_PAGE_CONTROL   0x0C
#define MAX_IR_KEY_STRING            0x32
#define SHIM_IR_KEY_UNKNOWN          0x00

typedef struct bt_input_event {
     struct timeval time;
    unsigned short type;
    unsigned short code;
    unsigned short usage_code;
    unsigned short usage_page;
}SHIM_BT_IN_EVENT;

typedef struct hid_to_ir_key_mapping
{
   int hid_key;
   unsigned long ir_key;
   char ir_key_string[MAX_IR_KEY_STRING];
}hid_to_ir_keymap;

#ifdef USR_IO_IR_SUPPORTED
extern SHIM_USERIO_IR_DEVICE gRemote;
extern void SHIM_BlinkCommandLED(void);
#endif
/******************************************************************************
 *  Variable declaration
 *******************************************************************************/
hid_to_ir_keymap bt_control_keys[]= {
    {0x30,  HDI_EV_IR_KEY_STANDBY,     "HDI_EV_IR_KEY_STANDBY"},
    {0x40,  HDI_EV_IR_KEY_MENU,        "HDI_EV_IR_KEY_MENU"},
    {0x41,  HDI_EV_IR_KEY_SELECT,      "HDI_EV_IR_KEY_SELECT"},
    {0x42,  HDI_EV_IR_KEY_UP,          "HDI_EV_IR_KEY_UP"},
    {0x43,  HDI_EV_IR_KEY_DOWN,        "HDI_EV_IR_KEY_DOWN"},
    {0x44,  HDI_EV_IR_KEY_LEFT,        "HDI_EV_IR_KEY_LEFT"},
    {0x45,  HDI_EV_IR_KEY_RIGHT,       "HDI_EV_IR_KEY_RIGHT"},
    {0x83,  HDI_EV_IR_KEY_PREV_CHAN,   "HDI_EV_IR_KEY_PREV_CHAN"},
    {0x8A,  HDI_EV_IR_KEY_PRIVATE_024, "HDI_EV_IR_KEY_PRIVATE_024"},// List Key
    {0x8D,  HDI_EV_IR_KEY_GUIDE,       "HDI_EV_IR_KEY_GUIDE"},
    {0x94,  HDI_EV_IR_KEY_PRIVATE_023, "HDI_EV_IR_KEY_PRIVATE_023"},// Exit Key
    {0x9C,  HDI_EV_IR_KEY_CHAN_UP,     "HDI_EV_IR_KEY_CHAN_UP"},
    {0x9D,  HDI_EV_IR_KEY_CHAN_DN,     "HDI_EV_IR_KEY_CHAN_DN"},
    {0xB2,  HDI_EV_IR_KEY_RECORD,      "HDI_EV_IR_KEY_RECORD"},
    {0xB3,  HDI_EV_IR_KEY_FASTFORWARD, "HDI_EV_IR_KEY_FASTFORWARD"},
    {0xB4,  HDI_EV_IR_KEY_REWIND,      "HDI_EV_IR_KEY_REWIND"},
    {0xB7,  HDI_EV_IR_KEY_STOP,        "HDI_EV_IR_KEY_STOP"},
    {0xBD,  HDI_EV_IR_KEY_INFO,        "HDI_EV_IR_KEY_INFO"},
    {0xCD,  HDI_EV_IR_KEY_PAUSE,        "HDI_EV_IR_KEY_PAUSE"}, //Play/pause key
    {0xE2,  HDI_EV_IR_KEY_MUTE,        "HDI_EV_IR_KEY_MUTE"},
    {0xE9,  HDI_EV_IR_KEY_VOLUME_UP,   "HDI_EV_IR_KEY_VOLUME_UP"},
    {0xEA,  HDI_EV_IR_KEY_VOLUME_DN,   "HDI_EV_IR_KEY_VOLUME_DN"},
/*  {0x221, HDI_EV_IR_KEY_VOICE,       "HDI_EV_IR_KEY_VOICE"}, */
    {0x224, HDI_EV_FP_KEY_CANCEL,      "HDI_EV_FP_KEY_CANCEL"}
};

hid_to_ir_keymap bt_keyboard_keys[]= {
    {0x89,  HDI_EV_IR_KEY_ONE,    "HDI_EV_IR_KEY_ONE"},
    {0x90,  HDI_EV_IR_KEY_TWO,    "HDI_EV_IR_KEY_TWO"},
    {0x91,  HDI_EV_IR_KEY_THREE,  "HDI_EV_IR_KEY_THREE"},
    {0x92,  HDI_EV_IR_KEY_FOUR,   "HDI_EV_IR_KEY_FOUR"},
    {0x93,  HDI_EV_IR_KEY_FIVE,   "HDI_EV_IR_KEY_FIVE"},
    {0x94,  HDI_EV_IR_KEY_SIX,    "HDI_EV_IR_KEY_SIX"},
    {0x95,  HDI_EV_IR_KEY_SEVEN,  "HDI_EV_IR_KEY_SEVEN"},
    {0x96,  HDI_EV_IR_KEY_EIGHT,  "HDI_EV_IR_KEY_EIGHT"},
    {0x97,  HDI_EV_IR_KEY_NINE,   "HDI_EV_IR_KEY_NINE"},
    {0x98,  HDI_EV_IR_KEY_ZERO,   "HDI_EV_IR_KEY_ZERO"}
};

/******************************************************************************
 *  Function Prototypes
 *******************************************************************************/
unsigned long convert_hid_key(hid_to_ir_keymap *key_map,int size,unsigned short int key);
unsigned long convert_hid_key_to_ir_key(SHIM_BT_IN_EVENT event);
int processHIDKey(struct pollfd *key_fd);
void SHIM_SetRepeatKeyInterval(int fd);

/******************************************************************************
 * Function:      SHIM_SetRepeatKeyInterval()
 * Inputs:        fd
 * Ouputs:        None
 * Returns:       None
 * Description:   Set the repeat key interval for RF keys.
 ******************************************************************************/
void SHIM_SetRepeatKeyInterval(int fd)
{
        int rep[2];

        rep[0] = gRemote.keyHoldTime+gRemote.keyRepeatTime; // Start posting repeat key after 800 ms from last keydown
        rep[1] = gRemote.keyRepeatTime; // Every 250 ms interval, send the repeat key

        /* do something with rep[REP_DELAY] and/or rep[REP_PERIOD] */
        if(ioctl(fd, EVIOCSREP, rep)) /* write new values */
        {
            USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"SHIM:RF Repeat key set interval failed!!!");
        }

        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SHIM:RF REP_DELAY { %d ms } REP_PERIOD { %d ms }", rep[0], rep[1]);
}

/******************************************************************************
 * Function:      convert_hid_key()
 * Inputs:        key_map, size, key
 * Ouputs:        None
 * Returns:       int
 * Description:   Convert HID keys.
 ******************************************************************************/
unsigned long convert_hid_key(hid_to_ir_keymap *key_map,int size,unsigned short int key)
{
   int low = 0;
   int mid = 0;
   int high = size;
   unsigned long ir_key = SHIM_IR_KEY_UNKNOWN;

   while(low<=high)
   {
      mid = (low + high)/2;
      if(key_map[mid].hid_key == key)
      {
         ir_key = key_map[mid].ir_key;
         break;
      }
      else if(key_map[mid].hid_key > key)
      {
         high = mid - 1;
      }
      else
      {
         low = mid + 1;
      }
   }
   return ir_key;
}

/******************************************************************************
 * Function:      convert_hid_key_to_ir_key()
 * Inputs:        event
 * Ouputs:        None
 * Returns:       int
 * Description:   Converts HID key to IR key.
 ******************************************************************************/
unsigned long convert_hid_key_to_ir_key(SHIM_BT_IN_EVENT event)
{
    unsigned long ir_key = 0;
    int array_size = 0;
#ifdef SHIM_BLUETOOTH_USER_IO_CFG
    char hdiKey_string[USR_O_STR_LEN]="";
#endif
    switch(event.usage_page)
    {
        case HID_KEY_USAGE_PAGE_CONTROL :
#ifdef SHIM_BLUETOOTH_USER_IO_CFG
           if(getHDI_RF_CTRL_KeyValue(event.usage_code,&ir_key,hdiKey_string)!= OK)
           {
                ir_key = 0;
           }
#else
           array_size = sizeof(bt_control_keys)/sizeof(struct hid_to_ir_key_mapping) ;
           ir_key = convert_hid_key(&bt_control_keys[0],array_size,event.usage_code);
#endif
        break;
        case HID_KEY_USAGE_PAGE_KEYBOARD :
#ifdef SHIM_BLUETOOTH_USER_IO_CFG
            if(getHDI_RF_KYB_KeyValue(event.usage_code,&ir_key,hdiKey_string)!= OK)
            {
                 ir_key = 0;
            }
#else
           array_size = sizeof(bt_keyboard_keys)/sizeof(struct hid_to_ir_key_mapping) ;
           ir_key = convert_hid_key(&bt_keyboard_keys[0],array_size,event.usage_code);
#endif
        break;
        default :
        break;
    }
    return ir_key;
}

/******************************************************************************
 * Function:      processHIDKey()
 * Inputs:        key_fd
 * Ouputs:        None
 * Returns:       int
 * Description:   Process HID keys.
 ******************************************************************************/
int processHIDKey(struct pollfd *key_fd)
{
    int bytesRead = 0;
    SHIM_BT_IN_EVENT event;
    OS_STATUS   os_status = OK;
    HDI_PL_KEY_HCI payload;
    static unsigned long ir_key_code = SHIM_IR_KEY_UNKNOWN;

    if(key_fd->fd != -1)
    {
       bytesRead = read(key_fd->fd, &event, sizeof(struct bt_input_event));
       if((bytesRead >= sizeof(struct bt_input_event)) && (event.type == EV_MSC))
       {
            ir_key_code = convert_hid_key_to_ir_key(event);
       }
       if((bytesRead >= sizeof(struct bt_input_event)) && (event.type == EV_KEY))
       {
            switch(event.usage_code)
            {
                case 0:
                    payload.button_state = HCI_KEY_UP;
                    break;
                case 1:
                    payload.button_state = HCI_KEY_DOWN;
#ifdef USR_IO_IR_SUPPORTED
                    SHIM_BlinkCommandLED();
#endif
                    break;
                case 2:
                    payload.button_state = HCI_KEY_REPEAT;
#ifdef USR_IO_IR_SUPPORTED
                    SHIM_BlinkCommandLED();
#endif
                    break;
                default:
                    return os_status;
            }

            if (ir_key_code != SHIM_IR_KEY_UNKNOWN)
            {
                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SHIM:RF HDI Key Received {Key = 0x%lx State = %d}",ir_key_code, payload.button_state);
                payload.button_pressed = ir_key_code;
                payload.input_source = HCI_IR_REMOTE;
                payload.reserved = 0;
                os_status = OSQPostToCore(HDI_EV_KEY_HCI, &payload,(USHORT)sizeof(HDI_PL_KEY_HCI));
            }
       }
    }
    return os_status;
}
