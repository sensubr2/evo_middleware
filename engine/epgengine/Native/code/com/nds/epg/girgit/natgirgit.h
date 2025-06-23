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
*  Task/Module Name    :  Native part of Du Module                            *
*  File Name           :  natdu.h                                             *
*  Author              :  Arunkumar C                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Targeting                    *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:     $$Author:    $$Date:                                      $ *
*                                                                             *
******************************************************************************/

#ifdef FEATURE_GIRGIT_1_0

#ifndef _NAT_GIRGIT_H_
#define _NAT_GIRGIT_H_

#ifdef FEATURE_DU_TARGETING
typedef struct _JNI_DU_CONTROL
{
    jobject servLoc;
    jstring duURL;
    jint emmCfgVer;
    jint duCfgVer;
    jint girgitAction;
    jint updateMode;
    jint tuningMode;
    jint startDate;
    jint endDate;
    jint linkageId;
}JNI_DU_CONTROL;
	

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_DU_CONTROL * JNI_DU_CONTROL_TYPE;
#else
	typedef jobject JNI_DU_CONTROL_TYPE;
#endif 


STATUS 
    NATGIRGIT_SerialiseDuControlFromEngineDuControl(NatEnv *env, jobject jObjDu, 
        NVRAM_DU_CFG *nv_du_cfg);

#define NATGIRGIT_natGetDuControl           \
    Java_com_nds_core_epg_girgit_GirgitManagerImpl_natGetDuControl
#define NATGIRGIT_natGetDUServiceLocator        \
    Java_com_nds_core_epg_girgit_DuControlImpl_natGetDUServiceLocator
#define NATGIRGIT_natUpdateCurrCfgVer       \
    Java_com_nds_core_epg_girgit_DuControlImpl_natUpdateCurrCfgVer

#define NATGIRGIT_natResetCurrCfgVer       \
    Java_com_nds_core_epg_girgit_DuControlImpl_natResetCurrCfgVer

#define NATGIRGIT_natSetGirgitId        \
    Java_com_nds_core_epg_girgit_DuControlImpl_natSetGirgitId
    
#define NATGIRGIT_natSetDUStatus       \
    Java_com_nds_core_epg_girgit_DuControlImpl_natSetDUStatus

#endif /* FEATURE_DU_TARGETING */

#define NATGIRGIT_natIsTunerAvailable       \
    Java_com_nds_core_epg_girgit_DuControlImpl_natIsTunerAvailable
#define NATGIRGIT_natGetNextTunerSlot       \
    Java_com_nds_core_epg_girgit_DuControlImpl_natGetNextTunerSlot

#endif /* _NAT_GIRGIT_H_ */

#endif /* FEATURE_GIRGIT_1_0 */

