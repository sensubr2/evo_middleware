/************************************************************************
*Copyright (c) 2010    : NDS
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*************************************************************************
*
*  Project Name        : performance
*  Task/Module Name    : Native part of performance analysis
*  File Name           : natPerformanceAnalysis.h
*  Author              : Ajay
*  Description         : This file contains the functions of MW to measure performance
*
**************************************************************************/

#ifndef __NAT_PA_H__
#define __NAT_PA_H__

#define NATPERFORMANCEANALYSIS_natGetBootUpTime \
            Java_com_nds_core_epg_performance_PerformanceAnalysisImpl_natGetBootUpTime

#define NATPERFORMANCEANALYSIS_natSetChannelChangeRequest \
            Java_com_nds_core_epg_performance_PerformanceAnalysisImpl_natSetChannelChangeRequest
            
#define NATPERFORMANCEANALYSIS_natGetChannelChangeTime \
            Java_com_nds_core_epg_performance_PerformanceAnalysisImpl_natGetChannelChangeTime

#endif /* __NAT_PA_H__ */

