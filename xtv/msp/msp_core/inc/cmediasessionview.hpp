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
*  File Name			:	cmediasessionview.hpp
*  Author				:	R.Vijay
*  Originated			:	14/05/2007
*
*  Description			:	Definition of class CMediaSessionView.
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

#ifndef CMEDIASESSIONVIEW_HPP
#define CMEDIASESSIONVIEW_HPP

#include "mspinc.h"

class CMediaSessionView : public CLoggedObject {

	MSP_CLIENT_ID			m_clientId;
	SESSION_FILTER			m_sessFilter;
	SESSION_SORT_ORDER		m_sessSort;
	MEDIA_SESSION_TYPE		m_sessionType;
	ULONG					m_filterData;

	public:

	CMediaSessionView (MSP_VIEW_CREATE_PARAMS viewParams);
	~CMediaSessionView ();

	SESSION_FILTER GetSessionFilter ();
	SESSION_SORT_ORDER GetSessionSortOrder ();

	SESSION_VIEW_FILTER_FUNC GetFilterFunc ();
	SESSION_VIEW_SORT_FUNC GetSortFunc ();

	BOOL IsReOrderingAllowed ();

	void GetFilterData (MSP_FILTER_DATA *pFilterData);
	void SetFilterData (ULONG data);
	void SetSessionType(MEDIA_SESSION_TYPE sessionType);
	void GetSessionType(MEDIA_SESSION_TYPE *sessionType);

	static BOOL FilterClient (MSP_FILTER_DATA filterData, MEDIA_SESSION_HANDLE sessHandle);
	static BOOL FilterClientActive (MSP_FILTER_DATA filterData, MEDIA_SESSION_HANDLE sessHandle);
	static BOOL FilterClientSuspended (MSP_FILTER_DATA filterData, MEDIA_SESSION_HANDLE sessHandle);
	static BOOL FilterActive (MSP_FILTER_DATA filterData, MEDIA_SESSION_HANDLE sessHandle);
	static BOOL FilterQueued (MSP_FILTER_DATA filterData, MEDIA_SESSION_HANDLE sessHandle);
	static BOOL FilterRecoverableSuspended (MSP_FILTER_DATA filterData, MEDIA_SESSION_HANDLE sessHandle);
	static BOOL FilterDeferred (MSP_FILTER_DATA filterData, MEDIA_SESSION_HANDLE sessHandle);
	static BOOL FilterClientRegular (MSP_FILTER_DATA filterData, MEDIA_SESSION_HANDLE sessHandle);
	static BOOL FilterScheduled (MSP_FILTER_DATA filterData, MEDIA_SESSION_HANDLE sessHandle);

	static int SortByListPosition (MEDIA_SESSION_HANDLE sessHandle1, MEDIA_SESSION_HANDLE sessHandle2);
	static int SortByRevListPosition (MEDIA_SESSION_HANDLE sessHandle1, MEDIA_SESSION_HANDLE sessHandle2);
	static int SortBySize (MEDIA_SESSION_HANDLE sessHandle1, MEDIA_SESSION_HANDLE sessHandle2);
	static int SortActiveOnTop (MEDIA_SESSION_HANDLE sessHandle1, MEDIA_SESSION_HANDLE sessHandle2);
	static int SortByAQPS (MEDIA_SESSION_HANDLE sessHandle1, MEDIA_SESSION_HANDLE sessHandle2);
	static int SortByEndTime (MEDIA_SESSION_HANDLE sessHandle1, MEDIA_SESSION_HANDLE sessHandle2);
	static int SortByToBeStarted (MEDIA_SESSION_HANDLE sessHandle1, MEDIA_SESSION_HANDLE sessHandle2);
};

#endif
