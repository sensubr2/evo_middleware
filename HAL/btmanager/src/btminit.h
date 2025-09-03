/*
  Copyright (c) 2016: Cisco Limited

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco Limited.
  Use of this material without an express licence from Cisco Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

#ifndef _BTMINIT_H_
#define _BTMINIT_H_

#define BTM_DISPATCHER_TASK_PRIORITY        232
#define BTM_DISPATCHER_TASK_STACK_SIZE      (16*1024)

/*Increased the queue size from 8 to 20 to accommodate gatt notification*/
/*#define BTM_DISPATCHER_QUEUE_SIZE           8 */
#define BTM_DISPATCHER_QUEUE_SIZE           20


#define BTM_RESPONSE_TASK_PRIORITY          230
#define BTM_RESPONSE_TASK_STACK_SIZE        (16*1024)

#define BTM_PAIRING_TASK_PRIORITY          240
#define BTM_PAIRING_TASK_STACK_SIZE        (16*1024)
#define BTM_PAIRING_QUEUE_SIZE             (2)

extern OS_EVENT *BTMRD_EV_QUEUE;

extern void BTMDispatcherTask(void *data);
extern void BTMTerminateDispatcherTask(void);

extern void BTMPairingTask(void);
extern void BTMTerminatePairingTask(void);

extern void BTMResponseTask(void *data);
extern void BTMTerminateResponseTask(void);
extern STATUS BTMRegisterEventhandler(NotificationEventhandler clbk);
#ifdef ENABLE_BTM_AUDIOCAPTURE_SUPPORTED
extern USHORT SHIMStartBluetoothAudioStreaming(const char* device);
extern USHORT SHIMStopBluetoothAudioStreaming(const char* device);
extern USHORT SHIMGetStreamingStatus(uint8_t* status, char* addr);
extern UBYTE SHIMGetPulseAudioState(void);
#endif
#endif /*_BTMINIT_H_*/
