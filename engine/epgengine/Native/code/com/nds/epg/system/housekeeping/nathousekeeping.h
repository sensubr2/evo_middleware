

/******************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems                                               
*                                                                                                                                       
*            P R O P R I E T A R Y       C O N F I D E N T I A L                                                     
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.                                  
* without whose prior written permission its contents must not be published,                            
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************/


#ifdef FEATURE_HOUSEKEEPING

#ifndef _NAT_HOUSEKEEPING_H_
#define _NAT_HOUSEKEEPING_H_

#define NATHK_natStartActivity \
    Java_com_nds_core_epg_system_housekeeping_HouseKeepingActivityImpl_natStartActivity

#define NATHK_natCancelActivity \
    Java_com_nds_core_epg_system_housekeeping_HouseKeepingActivityImpl_natCancelActivity

#define NATHK_natFinishActivity \
    Java_com_nds_core_epg_system_housekeeping_HouseKeepingActivityImpl_natFinishActivity

#define NATHK_natCancelAllActivities \
    Java_com_nds_core_epg_system_housekeeping_HouseKeepingManagerImpl_natCancelAllActivities

#define NATHK_natGetCurrentState \
    Java_com_nds_core_epg_system_housekeeping_HouseKeepingActivityImpl_natGetCurrentState

#define NATHK_natSetHouseKeepingActivityCallback \
    Java_com_nds_core_epg_system_housekeeping_HouseKeepingManagerImpl_natSetHouseKeepingActivityCallback

#define NATHK_natSetHouseKeepingStatusCallback \
    Java_com_nds_core_epg_system_housekeeping_HouseKeepingManagerImpl_natSetHouseKeepingStatusCallback

#endif /* _NAT_HOUSEKEEPING_H_ */

#endif /* FEATURE_HOUSEKEEPING */

