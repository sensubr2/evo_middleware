/*****************************************************************************
*  Copyright (c) 2003  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  EPG Engine
*  Task/Module Name    :  VM native methods
*  File Name           :  NatBlocked.h 
*  Author              :  Sujaln
*  Originated          :  
*
*  Description         :  Native Blocked services definitions
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   satisha  $$Date:   Sep 04 2006 19:01:32  $
*
******************************************************************************/

#ifndef _NAT_BLOCKED_H_
#define _NAT_BLOCKED_H_

#define	NATBLOCKED_natGetMaxListSize		\
		Java_com_nds_core_epg_user_BlockedServiceListImpl_natGetMaxListSize

#define	NATBLOCKED_natGetBlockedListSize	\
		Java_com_nds_core_epg_user_BlockedServiceListImpl_natGetBlockedListSize

#define	NATBLOCKED_natIsBlocked				\
		Java_com_nds_core_epg_user_UserManagerImpl_natIsBlocked

#define	NATBLOCKED_natGetMaxBlockedServiceCategoryListSize		\
			Java_com_nds_core_epg_user_BlockedServiceCategoryListImpl_natGetMaxBlockedServiceCategoryListSize

#define	NATBLOCKED_natGetBlockedServiceCategoryListSize		\
			Java_com_nds_core_epg_user_BlockedServiceCategoryListImpl_natGetBlockedServiceCategoryListSize

#endif  /* _NAT_BLOCKED_H_ */
