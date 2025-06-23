/************************************************************************************
 *  Copyright (c)  : Synamedia
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  epgengine
 *  Task/Module Name    :  JNI DCSS intefaces for EPG
 *  File Name           :  natdcssprgm.h
 *  Author              :  Raghu S
 *  Originated          :
 *
 *************************************************************************************/

#ifndef _NAT_DCSSPRGM_H_
#define _NAT_DCSSPRGM_H_

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

#define NATDCSS_natDCSSStartReprogramming \
    Java_com_nds_core_dcss_DCSSReprogramManagerImpl_natDCSSStartReprogramming

#define NATDCSS_natDCSSStopReprogramming \
    Java_com_nds_core_dcss_DCSSReprogramManagerImpl_natDCSSStopReprogramming

#define NATDCSS_natDCSSStartTSScan \
    Java_com_nds_core_dcss_DCSSReprogramManagerImpl_natDCSSStartTSScan

#define NATDCSS_natDCSSStopTSScan \
    Java_com_nds_core_dcss_DCSSReprogramManagerImpl_natDCSSStopTSScan

#define NATDCSS_natDCSSGetReprogrammingStatus \
    Java_com_nds_core_dcss_DCSSReprogramManagerImpl_natDCSSGetReprogrammingStatus

#define NATDCSS_natDCSSSetReprogrammingStatusCallback \
    Java_com_nds_core_dcss_DCSSReprogramManagerImpl_natDCSSSetReprogrammingStatusCallback

#define NATDCSS_natDCSSSetTSScanStatusCallback \
    Java_com_nds_core_dcss_DCSSReprogramManagerImpl_natDCSSSetTSScanStatusCallback

#endif /* _NAT_DCSSPRGM_H_ */

