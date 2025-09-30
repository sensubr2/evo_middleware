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
* File Name        : .h
* Author           : Aniruddh Yarazarvi (aanirudd@cisco.com)
* Description      : To send Startup  process init Complete to CATIS 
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

#define ENABLE_NS_ANDROID_DEBUG 

#ifdef ENABLE_NS_ANDROID_DEBUG
#define _NLOG_TAG "Messenger-JNI"
#define NLOG_ENTRY(...) __android_log_print(ANDROID_LOG_INFO, _NLOG_TAG, "[>] %s %d> %s()", __FILE__, __LINE__, __FUNCTION__)
#define NLOG_EXIT(...) __android_log_print(ANDROID_LOG_INFO, _NLOG_TAG, "[<] %s %d> %s()", __FILE__, __LINE__, __FUNCTION__)
#define NLOG_PARAM(...) __android_log_print(ANDROID_LOG_INFO, _NLOG_TAG, "[P] %s %d> %s(): ", __FILE__, __LINE__, __FUNCTION__);__android_log_print(ANDROID_LOG_INFO, _NLOG_TAG, __VA_ARGS__)
#define NLOG_DEBUG(...) __android_log_print(ANDROID_LOG_DEBUG, _NLOG_TAG, "[D] %s %d> %s(): ", __FILE__, __LINE__, __FUNCTION__);__android_log_print(ANDROID_LOG_DEBUG, _NLOG_TAG, __VA_ARGS__)
#define NLOG_ERROR(...) __android_log_print(ANDROID_LOG_ERROR, _NLOG_TAG, "[E] %s %d> %s(): ", __FILE__, __LINE__, __FUNCTION__);__android_log_print(ANDROID_LOG_ERROR, _NLOG_TAG, __VA_ARGS__)

#else
#define NLOG_ENTRY(...) /* NOP */
#define NLOG_EXIT(...) /* NOP */
#define NLOG_PARAM(...) /* NOP */
#define NLOG_DEBUG(...) /* NOP */
#define NLOG_ERROR(...) /* NOP */
#endif
void JNI_SendMsgToStartupUtil(JNIEnv *env, jobject obj,void* payload, unsigned int payloadSize);
#ifdef __cplusplus
}
#endif
#endif /* !NS_ANDROID_H_ */

