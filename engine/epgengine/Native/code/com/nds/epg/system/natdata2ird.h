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
*  Task/Module Name    :  Native part of System Module                        *
*  File Name           :  NatSystem.h                                         *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.10  $$Author:   adityaa  $$Date:   Jun 05 2007 16:23:34  $ *
*                                                                             *
******************************************************************************/

#ifndef _NAT_DATA2IRD_H_
#define _NAT_DATA2IRD_H_

/*
typedef struct
    _JNI_DATA2IRD_INFO
    {
        jobject serv_loc;
        jbyte action_type;
    }JNI_DATA2IRD_INFO;*/

typedef struct
    _JNI_DATA2IRD_INFO
    {
        jobject servLocator;
        jbyte actionType;
    }JNI_DATA2IRD_INFO;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_DATA2IRD_INFO* JNI_DATA2IRD_INFO_REF;
#else
typedef jobject JNI_DATA2IRD_INFO_REF;
#endif

#define NATDATA2IRD_natSetData2IRDCallback           \
	Java_com_nds_core_epg_system_SystemManagerImpl_natSetData2IRDCallback

#define NATDATA2IRD_natGetForceTuneLocator           \
	Java_com_nds_core_epg_system_ITVTransitionInfoImpl_natGetForceTuneLocator

#define NATDATA2IRD_natGetData2IRDInfo                  \
	Java_com_nds_core_epg_system_SystemManagerImpl_natGetData2IRDInfo

#define NATDATA2IRD_natIsDisplayLanguageChanged         \
    Java_com_nds_core_epg_system_ITVTransitionInfoImpl_natIsDisplayLanguageChanged

#define NATDATA2IRD_natGetEPGDataListSize         \
    Java_com_nds_core_epg_system_Data2IRDInfoImpl_natGetEPGDataListSize

#define NATDATA2IRD_natGetEPGDataPayload         \
    Java_com_nds_core_epg_system_Data2IRDInfoImpl_natGetEPGDataPayload

#define NATDATA2IRD_natGetData2IRDEPGDataListSize         \
    Java_com_nds_core_epg_system_ITVTransitionInfoImpl_natGetData2IRDEPGDataListSize

#define NATDATA2IRD_natGetData2IRDEPGDataPayload         \
    Java_com_nds_core_epg_system_ITVTransitionInfoImpl_natGetData2IRDEPGDataPayload
#endif /*_NAT_DATA2IRD_H_*/

