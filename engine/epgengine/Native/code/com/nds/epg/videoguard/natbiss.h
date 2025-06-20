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
*  Task/Module Name    :  Native part of BISS Module                          *
*  File Name           :  natBISS.h		                                      *
*  Author              :    Baskar A
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Native Biss services definitions
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.0  $$Author:   baskara  $$Date:   Aug 20 2007 15:27:36  $	  *
*                                                                             *
******************************************************************************/
#ifdef FEATURE_BISS
#ifndef _NAT_BISS_H_
#define _NAT_BISS_H_

#include "biss.h"


typedef struct _JNI_BISS_CONFIG_IMPL
{
    jobject jLocator;
    jbyteArray jBissWord;
    jint jBissKeyType;
} JNI_BISS_CONFIG_IMPL;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_BISS_CONFIG_IMPL* JNI_BISS_CONFIG_IMPL_REF;
#else
typedef jobject JNI_BISS_CONFIG_IMPL_REF;
#endif

typedef struct _JNI_BISS_CONFIG_FILTER
{
    jint filterMask;
}JNI_BISS_CONFIG_FILTER;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_BISS_CONFIG_FILTER* JNI_BISS_CONFIG_FILTER_REF;
#else
typedef jobject JNI_BISS_CONFIG_FILTER_REF;
#endif

typedef enum _JNI_DECODING_BISS_STATUS
{
    JNI_BISS_STATUS_AUTHORIZATION_IN_PROGRESS = 0,
    JNI_BISS_STATUS_AUTHORIZATION_FAILED,
    JNI_BISS_STATUS_AUTHORIZATION_SUCCESSFUL,
    JNI_BISS_STATUS_NONE
}JNI_DECODING_BISS_STATUS;

void
    com_nds_core_epg_biss_shutdown(void);

STATUS NATBISS_DeSerialiseBissFilter(_in_ NatEnv* env,_out_ BISS_CONFIG_FILTER *biss_filter, _in_ jobject jBissFilter);


/* Register a callback for BISS Messages */
#define NATBISS_natSetBISSStatusCallback		\
Java_com_nds_core_epg_videoguard_biss_BISSManagerImpl_natSetBISSStatusCallback

#define NATBISS_natGetBISSConfigListSize \
    Java_com_nds_core_epg_videoguard_biss_BISSConfigListImpl_natGetBISSConfigListSize

#define NATBISS_natGetBISSConfigList \
    Java_com_nds_core_epg_videoguard_biss_BISSConfigListImpl_natGetBISSConfigList

#define NATBISS_natGetBISSStatus \
    Java_com_nds_core_epg_videoguard_biss_BISSManagerImpl_natGetBISSStatus

#endif /* _NAT_BISS_H_ */

#endif /* FEATURE_BISS */


