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
*  File Name           :  natautofavourites.h 
*  Author              :  Vijay Prakash
*  Originated          :  
*
*  Description         :  Native Auto Favourite services definitions
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   vijayp  $$Date:   Jul 23 2009 11:08:36  $ *
*
******************************************************************************/

#ifndef _NAT_AUTO_FAVOURITES_H_
#define _NAT_AUTO_FAVOURITES_H_

#define	NATAUTOFAVOURITES_natEnableAutoFavourites			\
		Java_com_nds_core_epg_user_ChannelViewingMeasurementImpl_natEnableAutoFavourites
		
#define	NATAUTOFAVOURITES_natIsAutoFavouritesEnabled			\
		Java_com_nds_core_epg_user_ChannelViewingMeasurementImpl_natIsAutoFavouritesEnabled

#define	NATAUTOFAVOURITES_natGetMaxSuppressedSvcListSize			\
		Java_com_nds_core_epg_user_ChannelViewingMeasurementImpl_natGetMaxSuppressedSvcListSize

#endif  /* _NAT_AUTO_FAVOURITES_H_ */

