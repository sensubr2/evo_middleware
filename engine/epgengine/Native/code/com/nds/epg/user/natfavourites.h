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
*  File Name           :  NatFavourites.h 
*  Author              :  Sujaln
*  Originated          :  
*
*  Description         :  Native Favourites services definitions
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   baskara  $$Date:   Jul 02 2007 14:43:58  $
*
******************************************************************************/

#ifndef _NAT_FAVOURITES_H_
#define _NAT_FAVOURITES_H_

#define	NATFAVOURITES_natIsFavouriteChannel			\
		Java_com_nds_core_epg_user_UserManagerImpl_natIsFavouriteChannel

#define	NATFAVOURITES_natGetUserIdOfFavCh			\
		Java_com_nds_core_epg_user_UserManagerImpl_natGetUserIdOfFavCh

#define	NATFAVOURITES_natGetFavouriteServiceListSize	\
		Java_com_nds_core_epg_user_FavouriteServiceListImpl_natGetFavouriteServiceListSize

#define	NATFAVOURITES_natGetUserListSize				\
		Java_com_nds_core_epg_user_UserListImpl_natGetUserListSize

#define	NATFAVOURITES_natGetMaxListSize					\
		Java_com_nds_core_epg_user_FavouriteServiceListImpl_natGetMaxListSize

#define	NATFAVOURITES_natGetMaxListSizeAllUsers			\
		Java_com_nds_core_epg_user_FavouriteServiceListImpl_natGetMaxListSizeAllUsers

#endif  /* _NAT_FAVOURITES_H_ */
