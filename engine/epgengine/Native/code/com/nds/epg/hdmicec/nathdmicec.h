/******************************************************************************
*           Copyright (c) 2026       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Native JNI interface for HDMI CEC Module            *
*  File Name           :  nathdmicec.h                                        *
*  Author              :                                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  JNI function name mappings for HdmiCec Java class   *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.0  $$Author:              $$Date:                         $ *
*                                                                             *
******************************************************************************/

#ifndef _NAT_HDMI_CEC_H_
#define _NAT_HDMI_CEC_H_

#ifdef FEATURE_HDMI_CEC_SUPPORT

/*
 * JNI function name mappings from Java class
 * com.nds.core.epg.hdmicec.HdmiCecImpl to native implementation functions.
 */

#define NATHDMICEC_nativeIsEnabled \
    Java_com_nds_core_epg_hdmicec_HdmiCecImpl_nativeIsEnabled

#define NATHDMICEC_nativeSetEnabled \
    Java_com_nds_core_epg_hdmicec_HdmiCecImpl_nativeSetEnabled

#define NATHDMICEC_nativeIsOneTouchPlayEnabled \
    Java_com_nds_core_epg_hdmicec_HdmiCecImpl_nativeIsOneTouchPlayEnabled

#define NATHDMICEC_nativeSetOneTouchPlayEnabled \
    Java_com_nds_core_epg_hdmicec_HdmiCecImpl_nativeSetOneTouchPlayEnabled

#endif /* FEATURE_HDMI_CEC_SUPPORT */

#endif /* _NAT_HDMI_CEC_H_ */
