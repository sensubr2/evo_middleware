/*******************************************************************************
*
* Copyright (c) Cisco Systems Inc. 2017
*
* P R O P R I E T A R Y  &  C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with any other
* associated intellectual property rights are vested in Cisco Systems and may
* not be used except in accordance with the terms of the license that you have
* entered into with Cisco Systems Inc.. Use of this material without an express
* license from Cisco Systems Inc. shall be an infringement of copyright and any
* other intellectual property rights that may be incorporated with this material.
*
********************************************************************************
*
* Project Name     : Android
* Task/Module Name : Android Messenger
* File Name        : ns_android.h
* Author           : Sasikumar D (sasdhana@cisco.com)
* Description      : To send middleware events to CATIS module
*
********************************************************************************
*
* Modification History
* --------------------
*
*
*******************************************************************************/

#ifndef NS_ANDROID_H_
#define NS_ANDROID_H_

#ifdef __cplusplus
extern "C" {
#endif

/* #define ENABLE_NS_ANDROID_DEBUG */

void NSANDROID_SendMsgToCATIS(unsigned int event, void* payload, unsigned int payloadSize);

#ifdef __cplusplus
}
#endif

#endif /* !NS_ANDROID_H_ */

