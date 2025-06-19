/******************************************************************************
*           Copyright (c) 2011       : NDS -                                  *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  EPGEngine                                           *
*  Task/Module Name    :  Native part of Wifi Module                          *
*  File Name           :  natrtctimer.h                                           *
*  Author              :  Hemanth Manyam                                            *
*  Description         :  Native interface to deal with wifi feature          *
*                      :                                                      *
*******************************************************************************/

#ifndef _NAT_RTC_TIMER_H_
#define _NAT_RTC_TIMER_H_

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

typedef struct _JNI_RTC_TIMER_USERDATA
{
    jboolean is_itv_exit_required;
} JNI_RTC_TIMER_USERDATA;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_RTC_TIMER_USERDATA * JNI_RTC_TIMER_USERDATA_OBJREF;	
#else
    typedef jobject JNI_RTC_TIMER_USERDATA_OBJREF;	
#endif


#define NATRTCTimer_natSetRtcTimerListener \
    Java_com_nds_core_epg_rtctimer_RTCTimerManagerImpl_natSetRtcTimerListener

#define NATRTCTimer_natStartTimer \
    Java_com_nds_core_epg_rtctimer_RTCTimerImpl_natStartTimer

#define NATRTCTimer_natStopTimer \
    Java_com_nds_core_epg_rtctimer_RTCTimerImpl_natStopTimer

#endif /* _NAT_RTC_TIMER_H_ */

