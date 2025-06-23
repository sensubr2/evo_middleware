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
*  Task/Module Name    :  Native part of other network service Module         *
*  File Name           :  natOtherNetwork.h                                   *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with various EPG module           *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.1  $$Author:   ramarajb  $$Date:   29 Nov 2006 11:55:50  $ *
*                                                                             *
******************************************************************************/

#ifndef _NAT_OTHER_NETWORK_H_
#define _NAT_OTHER_NETWORK_H_

#define NATOTHERNETWORK_natGetOtherNetworkServiceList			\
        Java_com_nds_core_epg_user_OtherNetworkServicesListImpl_natGetOtherNetworkServiceList

#define NATOTHERNETWORK_natDestroyOtherNetworkServiceListCache  \
        Java_com_nds_core_epg_user_OtherNetworkServicesListImpl_natDestoryOtherNetworkServiceListCache

#define NATOTHERNETWORK_natCreateOtherNetworkServiceListCache   \
        Java_com_nds_core_epg_user_OtherNetworkServicesListImpl_natCreateOtherNetworkServiceListCache

#define NATOTHERNETWORK_natRemoveOtherNetworkService \
	Java_com_nds_core_epg_user_OtherNetworkServicesListImpl_natRemoveOtherNetworkService
	
#define NATOTHERNETWORK_natRemoveAll   \
        Java_com_nds_core_epg_user_OtherNetworkServicesListImpl_natRemoveAll

#define	NATOTHERNETWORK_natGetOtherNetworkServiceAtIndex		\
		Java_com_nds_core_epg_user_OtherNetworkServicesListImpl_natGetOtherNetworkServiceAtIndex

#define	NATOTHERNETWORK_natSetOtherNetworkServiceAtIndex		\
		Java_com_nds_core_epg_user_OtherNetworkServicesListImpl_natSetOtherNetworkServiceAtIndex

#define	NATOTHERNETWORK_natIsOtherNetworkServiceAdded			\
		Java_com_nds_core_epg_user_UserManagerImpl_natIsOtherNetworkServiceAdded

#define NATOTHERNETWORK_natFindService							\
		Java_com_nds_core_epg_user_OtherNetworkServicesListImpl_natFindService

#define NATOTHERNETWORK_natMoveServiceAt							\
		Java_com_nds_core_epg_user_OtherNetworkServicesListImpl_natMoveServiceAt

#define NATOTHERNETWORK_natSwapServicesAt						\
		Java_com_nds_core_epg_user_OtherNetworkServicesListImpl_natSwapServicesAt
#endif  /* _NAT_OTHER_NETWORK_H_ */
