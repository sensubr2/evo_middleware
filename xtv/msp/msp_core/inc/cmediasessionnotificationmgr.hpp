/*****************************************************************************
*  Copyright (c) 2007  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name			:	PDL
*  Task/Module Name		:	Media Session Provider (MSP)
*  File Name			:	cmediasessionnotificationmgr.hpp
*  Author				:	R.Vijay
*  Originated			:	14/05/2007
*
*  Description			:	Definition of class CMediaSessionNotificationMgr.
*
******************************************************************************
*
*  Modification History
*  ---------------------------------------------------------------------------
*  Date				Version		Author			Changes
*  ---------------------------------------------------------------------------
*  May 14, 2007		1.00		vijayr			Initial version
*
******************************************************************************/

#ifndef CMEDIASESSIONNOTIFICATIONMGR_HPP
#define CMEDIASESSIONNOTIFICATIONMGR_HPP

#include "mspinc.h"

class CMediaSessionNotificationMgr : public CLoggedObject  {

	private:

	CList		m_notifyClientList;
	CMutex		m_notifyListMutex;

	CMediaSessionNotificationMgr ();

	public:

	static CMediaSessionNotificationMgr * GetInstance ();

	MSP_STATUS AddToNotificationList (MSP_CLIENT_ID clientId,
				 					  List sessTypeList,
									  List sessHandleList,
									  MSP_NOTIFY_FUNC notifyFunc);

	MSP_STATUS NotifyClients (MEDIA_SESSION_HANDLE sessHandle,
							  MSP_NOTIFY_REASON reason,
							  ULONG data);

};



#endif
