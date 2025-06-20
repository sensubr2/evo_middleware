/******************************************************************************
*  Copyright (c) 2020  : SYNAMEDIA                                            *
*                                                                             *
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L                      *
*                                                                             *
*  The copyright of this document is vested in SYNAMEDIA Ltd. without         *
*  whose prior written permission its contents must not be published,adapted  *
*  or reproduced in any form or disclosed or issued to any third party.       *
*******************************************************************************
*                                                                             *
*  Project Name        :  Dynamic Ad insertion                                *
*  Task/Module Name    :  Native part of Ads Substitution Module              *
*  File Name           :  natadssubst.h                                       *
*  Author              :  Ravi V                                              *
*  Description         :  Native interface to deal with Ads substitution      *
*                      :                                                      *
*******************************************************************************/
#ifndef _NAT_ADSSUBST_H_
#define _NAT_ADSSUBST_H_

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

#define NATADSSUBST_natAdsSubstStatusCallback                   \
        Java_com_nds_core_adssubst_AdsSubstManagerImpl_natAdsSubstStatusCallback

#define NATADSSUBST_natGetAdRunningStatus                   \
        Java_com_nds_core_adssubst_AdsSubstManagerImpl_natGetAdRunningStatus

#define NATADSSUBST_natAdsSubstGetDiagnosticsInfo                   \
        Java_com_nds_core_adssubst_AdsSubstManagerImpl_natAdsSubstGetDiagnosticsInfo

#define NATADSSUBST_natNotifyNonSkippableAdsPopupVisibility                    \
        Java_com_nds_core_adssubst_AdsSubstManagerImpl_natNotifyNonSkippableAdsPopupVisibility

#endif    /* _NAT_ADSSUBST_H_ */
