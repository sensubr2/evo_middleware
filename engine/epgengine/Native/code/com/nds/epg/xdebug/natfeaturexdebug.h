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
*  Project Name        :  VMEngine                                            *
*  Task/Module Name    :  Native part of feature xdebug Module              *
*  File Name           :  Natfeaturexdebug.h                                *
*  Author              :  Daniel Rex                                     *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG feature xdebug        *
*                      :                                                      *
*                                                                             *
*******************************************************************************/
#ifndef _NAT_FEATUREXDEBUG_H_
#define _NAT_FEATUREXDEBUG_H_

/* JNI structure for debug config */
typedef struct
    _JNI_FEATURE_XDEBUG_CONFIG
    {
        jstring feature_name;
        jboolean feature_state;
    } JNI_FEATURE_XDEBUG_CONFIG;

/* JNI structure for debug config list */
typedef struct
    _JNI_DEBUG_CONFIG_LIST_IMPL
	{
		jint	listSize;
	} JNI_DEBUG_CONFIG_LIST_IMPL;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_FEATURE_XDEBUG_CONFIG* JNI_FEATURE_XDEBUG_CONFIG_OBJREF;
	typedef JNI_DEBUG_CONFIG_LIST_IMPL * JNI_DEBUG_CONFIG_LIST_IMPL_OBJREF;
#else
	typedef jobject JNI_FEATURE_XDEBUG_CONFIG_OBJREF;
	typedef jobject JNI_DEBUG_CONFIG_LIST_IMPL_OBJREF;
#endif

#define NATXDEBUG_natCreateDebugFeatureConfigList		\
        Java_com_nds_core_util_FeatureConfigList_natCreateDebugFeatureConfigList
        
#define NATXDEBUG_natGetDebugFeatureConfig	\
	Java_com_nds_core_util_FeatureConfigList_natGetDebugFeatureConfig	

#define NATXDEBUG_natSetDebugFeatureConfig	\
	Java_com_nds_core_util_FeatureConfigList_natSetDebugFeatureConfig	
	
#endif


