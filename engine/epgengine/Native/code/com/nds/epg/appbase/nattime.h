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
*  Task/Module Name    :  Native part of TIME Module                          *
*  File Name           :  NatTime.h                                           *
*  Author              :  Surendra Singh                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with various EPG module           *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.1  $$Author:   surendras  $$Date:   Sep 13 2006 14:08:14  $ *
*                                                                             *
******************************************************************************/

#ifndef _NAT_TIME_H_
#define _NAT_TIME_H_

#define NATTIME_natGetUTCCurrentTime                    \
        Java_com_nds_core_epg_appbase_EPGTimeImpl_natGetUTCCurrentTime

#define NATTIME_natGetLocalCurrentTime                  \
        Java_com_nds_core_epg_appbase_EPGTimeImpl_natGetLocalCurrentTime

#define NATTIME_natConvertUTCTimeToLocalTime            \
        Java_com_nds_core_epg_appbase_EPGTimeImpl_natConvertUTCTimeToLocalTime

#define NATTIME_natConvertLocalTimeToUTCTime            \
        Java_com_nds_core_epg_appbase_EPGTimeImpl_natConvertLocalTimeToUTCTime

#define NATTIME_natIsLocalTimeValid            \
        Java_com_nds_core_epg_appbase_EPGTimeImpl_natIsLocalTimeValid
        
#define NATTIME_natGetSecond                             \
        Java_com_nds_core_epg_appbase_EPGTimeImpl_natGetSecond

#define NATTIME_natGetMinute                            \
        Java_com_nds_core_epg_appbase_EPGTimeImpl_natGetMinute

#define NATTIME_natGetHour                              \
        Java_com_nds_core_epg_appbase_EPGTimeImpl_natGetHour

#define NATTIME_natGetMonth                             \
        Java_com_nds_core_epg_appbase_EPGTimeImpl_natGetMonth

#define NATTIME_natGetYear                              \
        Java_com_nds_core_epg_appbase_EPGTimeImpl_natGetYear

#define NATTIME_natGetDayOfWeek                         \
        Java_com_nds_core_epg_appbase_EPGTimeImpl_natGetDayOfWeek

#define NATTIME_natGetDayOfMonth                        \
        Java_com_nds_core_epg_appbase_EPGTimeImpl_natGetDayOfMonth

#define NATTIME_natGetDayOfYear                         \
        Java_com_nds_core_epg_appbase_EPGTimeImpl_natGetDayOfYear

#define NATTIME_natGetOSTicks                           \
        Java_com_nds_core_epg_appbase_EPGTimeImpl_natGetOSTicks


#endif /*  _NAT_TIME_H_ */


