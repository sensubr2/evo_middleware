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
*  File Name			:	cmediasessionnotificationmgr.cpp
*  Author				:	R.Vijay
*  Originated			:	14/05/2007
*
*  Description			:	Implementation of class CMediaSessionNotificationMgr.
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

#include "cnotifyclient.hpp"
#include "cmediasessionnotificationmgr.hpp"


CMediaSessionNotificationMgr::CMediaSessionNotificationMgr () 
							: CLoggedObject ("MSNM"), 
							  m_notifyListMutex ()
{
}

CMediaSessionNotificationMgr* CMediaSessionNotificationMgr::GetInstance ()
{
	static CMediaSessionNotificationMgr notifyMgr;

	return &notifyMgr;
}


MSP_STATUS CMediaSessionNotificationMgr::AddToNotificationList (MSP_CLIENT_ID clientId,
				 												List sessTypeList,
																List sessHandleList,
																MSP_NOTIFY_FUNC notifyFunc)
{
	BOOL bFound = FALSE;
	CNotifyClient *pClient;
	CLock lock(m_notifyListMutex);

	do {

		for (pClient = (CNotifyClient *) m_notifyClientList.GetFirst (); pClient;
			 pClient = (CNotifyClient *) m_notifyClientList.GetNext ()) {

			if (clientId == pClient->GetClientId ()) {

				bFound = TRUE;
				break;
			}
		}

		if (bFound) {

			m_notifyClientList.RemoveCurrent ();
			delete pClient;
		}
		
		if(NULL == notifyFunc)
			break;
		
		pClient = new CNotifyClient (clientId, sessTypeList, sessHandleList, notifyFunc);

		m_notifyClientList.Add ((void *) pClient);

	} while (FALSE);


	return MSP_STATUS_OK;
}

MSP_STATUS CMediaSessionNotificationMgr::NotifyClients (MEDIA_SESSION_HANDLE sessHandle,
														MSP_NOTIFY_REASON reason,
														ULONG data)
{
	CLock lock(m_notifyListMutex);
	MSP_NOTIFY_PAYLOAD notifyPayload;
	CNotifyClient *pClient;

	do {

		notifyPayload.identifier = sessHandle;
		notifyPayload.reason = reason;
		notifyPayload.data = data;

		Log (E_LEVEL_INFO, "Notify Info: Id:0x%x, Reason:%d, Data:%d", 
			 notifyPayload.identifier, notifyPayload.reason, notifyPayload.data); 

		for (pClient = (CNotifyClient *) m_notifyClientList.GetFirst (); pClient;
			 pClient = (CNotifyClient *) m_notifyClientList.GetNext ()) {

			pClient->Notify (&notifyPayload);
		}

	} while (FALSE);

	return MSP_STATUS_OK;
}