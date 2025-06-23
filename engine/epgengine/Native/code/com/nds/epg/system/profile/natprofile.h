/******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  EPGEngine                                            *
*  Task/Module Name    :  Native part of Profile Module                        *
*  File Name           :  Natprofile.h                                         *
*  Author              :  Shruthi H.M                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
******************************************************************************/
#ifndef _NAT_PROFILE_H_
#define _NAT_PROFILE_H_


/* <start> Graphics component profiling */
#define NATPROFILE_natEnableGraphicsProfiling    \
        Java_com_nds_core_epg_system_profile_GraphicsProfileImpl_natEnableGraphicsProfiling

#define NATPROFILE_natDisableGraphicsProfiling    \
        Java_com_nds_core_epg_system_profile_GraphicsProfileImpl_natDisableGraphicsProfiling

#define NATPROFILE_natClearGraphicsProfilingData    \
        Java_com_nds_core_epg_system_profile_GraphicsProfileImpl_natClearGraphicsProfilingData

#define NATPROFILE_natPrintGraphicsProfilingData    \
        Java_com_nds_core_epg_system_profile_GraphicsProfileImpl_natPrintGraphicsProfilingData
/* <end> Graphics component profiling*/

#define NATPROFILE_natGetSupportedProfiles    \
        Java_com_nds_core_epg_system_profile_ProfileManagerImpl_natGetSupportedProfiles

/* <start> VM component profiling */
#define NATPROFILE_natEnableVMObjectProfiling    \
        Java_com_nds_core_epg_system_profile_VMObjectProfileImpl_natEnableVMObjectProfiling

#define NATPROFILE_natDisableVMObjectProfiling    \
        Java_com_nds_core_epg_system_profile_VMObjectProfileImpl_natDisableVMObjectProfiling

#define NATPROFILE_natClearVMObjectProfilingData    \
        Java_com_nds_core_epg_system_profile_VMObjectProfileImpl_natClearVMObjectProfilingData

#define NATPROFILE_natPrintVMObjectProfilingData    \
        Java_com_nds_core_epg_system_profile_VMObjectProfileImpl_natPrintVMObjectProfilingData
#define NATPROFILE_natPrintAllVMObjectProfilingData    \
        Java_com_nds_core_epg_system_profile_VMObjectProfileImpl_natPrintAllVMObjectProfilingData

#define NATPROFILE_natGetMCHAITotalSize    \
        Java_com_nds_core_epg_system_profile_VMObjectProfileImpl_natGetMCHAITotalSize

/* <end> VM component profiling */

#endif /*ifndef _NAT_PROFILE_H_*/
