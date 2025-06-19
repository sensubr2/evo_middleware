/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  EPGEngine                                            *
*  Task/Module Name    :  Native part of Event Module                        *
*  File Name           :  nateventman.h                                         *
*  Author              :  Ajith J                                       *
*  Description         :  Interface for EPG and Java native layer.Used by EPG  *
*                      :                                                      *
*                                                                             *
******************************************************************************/

#ifndef _NAT_EVENTMAN_H_
#define _NAT_EVENTMAN_H_

/*java native enhanced key structure*/
typedef struct _JNI_ENHANCED_KEY_CONFIG{
    jint keyLatency;
    jint keyDuration;
    jint keyCode;
    jint keyType;
}JNI_ENHANCED_KEY_CONFIG;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_ENHANCED_KEY_CONFIG* JNI_ENHANCED_KEY_CONFIG_OBJREF;
#else
    typedef jobject JNI_ENHANCED_KEY_CONFIG_OBJREF;
#endif
STATUS SerialiseKeyConfig(void* env, APPMGR_ENHANCE_KEY_CONFIG *key_config , jobject jKeyConfigObj);

#endif /*_NAT_EVENTMAN_H_*/
