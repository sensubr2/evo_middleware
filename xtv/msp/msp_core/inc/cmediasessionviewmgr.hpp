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
*  File Name			:	cmediasessionviewmgr.hpp
*  Author				:	R.Vijay
*  Originated			:	14/05/2007
*
*  Description			:	Definition of class CMediaSessionViewMgr.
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

#ifndef CMEDIASESSIONVIEWMGR_HPP
#define CMEDIASESSIONVIEWMGR_HPP

class CMediaSessionViewMgr : public CLoggedObject {

	private:

	CList		m_viewList;
	CMutex		m_viewListMutex;

	CMediaSessionViewMgr ();

	public:

	static CMediaSessionViewMgr* GetInstance ();

	MSP_STATUS CreateView (MSP_VIEW_CREATE_PARAMS vcParams,
						   MSP_VIEW_HANDLE *pViewHandle,
						   BOOL *pReorderingAllowed);

	MSP_STATUS DestroyView (MSP_VIEW_HANDLE viewHandle);

	MSP_STATUS GetSessionsList (MSP_VIEW_HANDLE viewHandle,
								CList *pTotalSessList,
								List sessList);

    void GetQueueList (MEDIA_SESSION_TYPE sessionType,
                        CList *pTotalSessionList,
                        CList **queues);
};

#endif

