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
*  File Name			:	cmediasessionviewmgr.cpp
*  Author				:	R.Vijay
*  Originated			:	14/05/2007
*
*  Description			:	Implementation of class CMediaSessionViewMgr.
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

#include "cmediasession.hpp"
#include "cmediasessionview.hpp"
#include "cmediasessionviewmgr.hpp"

CMediaSessionViewMgr::CMediaSessionViewMgr ()
					: CLoggedObject ("MSVM")
{
}

CMediaSessionViewMgr* CMediaSessionViewMgr::GetInstance ()
{
	static CMediaSessionViewMgr viewMgr;

	return &viewMgr;
}

MSP_STATUS CMediaSessionViewMgr::CreateView (MSP_VIEW_CREATE_PARAMS vcParams,
											 MSP_VIEW_HANDLE *pViewHandle,
											 BOOL *pReorderingAllowed)
{
	MSP_STATUS status = MSP_STATUS_OK;
	CLock lock(m_viewListMutex);
	CMediaSessionView *pView = NULL;

	do {

#ifdef EXCLUDE_SUPP_FOR_NON_REGULAR_SESSIONS
		if (vcParams.sess_filter == E_FILTER_CLIENT_REGULAR_SESSIONS) {

			status = MSP_STATUS_NOT_SUPPORTED;
			break;
		}
#endif	/* EXCLUDE_SUPP_FOR_NON_REGULAR_SESSIONS */

		pView = new CMediaSessionView (vcParams);

		if (NULL == pView) {

			status = MSP_STATUS_ALLOC_FAILED;
			break;
		}

		*pReorderingAllowed = pView->IsReOrderingAllowed ();

		*pViewHandle = (MSP_VIEW_HANDLE) pView;

		m_viewList.Add ((PVOID) pView);

	} while (FALSE);

	return status;
}

MSP_STATUS CMediaSessionViewMgr::DestroyView (MSP_VIEW_HANDLE viewHandle)
{
	MSP_STATUS status = MSP_STATUS_OK;
	CLock lock(m_viewListMutex);
	CMediaSessionView *pView;

	do {

		if (INVALID_INDEX == m_viewList.Find ((PVOID) viewHandle)) {

			status = MSP_STATUS_INVALID_HANDLE;
			break;
		}

		pView = (CMediaSessionView *) viewHandle;

		delete pView;

		m_viewList.Remove ((PVOID) viewHandle);

	} while (FALSE);

	return status;
}

MSP_STATUS CMediaSessionViewMgr::GetSessionsList (MSP_VIEW_HANDLE viewHandle,
												  CList *pTotalSessionList,
												  List sessList)
{
	int i, nCount;
	MSP_STATUS status = MSP_STATUS_OK;
	CMediaSessionView *pView;
	SESSION_VIEW_FILTER_FUNC pFilterFunc;
	SESSION_VIEW_SORT_FUNC pSortFunc;
	MSP_FILTER_DATA filterData;
	CLock lock(m_viewListMutex);
	CMediaSession *pSession;
	MEDIA_SESSION_HANDLE sessHandle1, sessHandle2;
	SESSION_SORT_ORDER sortOrder;
	CList *queues[MAX_MEDIA_SESSION_TYPES + 1] = {0};
	int j=0;
	CList *pSessionList = NULL;
	MEDIA_SESSION_TYPE sessionType ;

	do {

		if (INVALID_INDEX == m_viewList.Find ((PVOID) viewHandle)) {

			status = MSP_STATUS_INVALID_HANDLE;
			break;
		}

		// Clear any existing elements in the list.
		List_Clear (sessList);

		pView = (CMediaSessionView *) viewHandle;
		pFilterFunc = pView->GetFilterFunc ();
		pSortFunc = pView->GetSortFunc ();
		pView->GetFilterData (&filterData);

		sortOrder = pView->GetSessionSortOrder ();

		pView->GetSessionType (&sessionType);
		GetQueueList(sessionType, pTotalSessionList, (CList **)&queues);

		// Need to optimize this algorithm
		// Will be required when we deal with too many sessions in future.
        while(queues[j]) {

            pSessionList = queues[j];
            j++; //for the next iteration

            for (pSession = (CMediaSession *) pSessionList->GetFirst (); pSession;
                 pSession = (CMediaSession *) pSessionList->GetNext ()) {

                if ((pFilterFunc) &&
                    (FALSE == (*pFilterFunc) (filterData, (MEDIA_SESSION_HANDLE) pSession)))
                    continue;

                nCount = List_GetNumberOfItems (sessList);
                sessHandle2 = (MEDIA_SESSION_HANDLE) pSession;

                if ((E_SORT_NONE == sortOrder) || (E_SORT_LIST_POSN == sortOrder)) {

                    // In case of no sort or default sort (E_SORT_LIST_POSN), we merely append
                    // to end of list.
                    i = nCount;
                }
                else {

                    for (i = 0; i < nCount; i++) {

                        sessHandle1  = (MEDIA_SESSION_HANDLE) List_GetDataAtIndex (sessList, i);

                        if ((pSortFunc) &&
                            ((*pSortFunc) (sessHandle1, sessHandle2) > 0)) {

                            break;
                        }
                    }

                }

                if (i == nCount)
                    List_Append (sessList, (PVOID) sessHandle2);
                else
                    List_Insert (sessList, (PVOID) sessHandle2);
            }
        } //end of while(queues[j])

	} while (FALSE);

	return status;
}

void CMediaSessionViewMgr::GetQueueList (MEDIA_SESSION_TYPE sessionType,
                                            CList *pTotalSessionList,
                                            CList **queues)
{
    int i = 0;

    switch(sessionType) {

        case E_UNDEFINED_MEDIA_SESSION:

            for(i=0; i<MAX_MEDIA_SESSION_TYPES; i++) {
                queues[i] = &(pTotalSessionList[i]);
            }
            break;

        case E_CDL_MEDIA_SESSION:
        case E_TRANSCODE_MEDIA_SESSION:
        case E_TRANSFER_MEDIA_SESSION:
        case E_ABR_VOD_DLD_MEDIA_SESSION:

            queues[i++] = &(pTotalSessionList[sessionType]);
            break;
    }

    queues[i] = NULL;
}

