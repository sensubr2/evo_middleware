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
*  File Name			:	cmediasessioncontext.cpp
*  Author				:	R.Vijay
*  Originated			:	14/05/2007
*
*  Description			:	Implementation of class CMediaSessionContext.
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

#include "cmediasessioncontext.hpp"
#include "cmediasession.hpp"

CMediaSessionContext::CMediaSessionContext (const char *strContextName) 
					: CLoggedObject ("MSC")
{
	strcpy (m_contextName, strContextName);
}

CMediaSessionContext::~CMediaSessionContext ()
{
	CMediaSession *pSession;

	do {

		if (0 == m_sessionList.Count ())
			break;

		for (pSession = (CMediaSession *) m_sessionList.GetFirst (); 
			 pSession; pSession = (CMediaSession *) m_sessionList.GetNext ()) {

			delete pSession;
		}

		m_sessionList.Clear ();

	} while (FALSE);
}

MSP_STATUS CMediaSessionContext::Add (MEDIA_SESSION_HANDLE sessHandle)
{
	MSP_STATUS stat = MSP_STATUS_OK;

	do {

		if (INVALID_HANDLE_VALUE == sessHandle) {

			stat = MSP_STATUS_INVALID_HANDLE;
			break;
		}

		m_sessionList.Add ((void *) sessHandle);

	} while (FALSE);

	return stat;
}

MSP_STATUS CMediaSessionContext::Remove (MEDIA_SESSION_HANDLE sessHandle)
{
	m_sessionList.Remove ((void *) sessHandle);

	return MSP_STATUS_OK;
}

MSP_STATUS CMediaSessionContext::GetName (char *contextName)
{
	strcpy (contextName, m_contextName);

	return MSP_STATUS_OK;
}

void CMediaSessionContext::GetSessionList (List sessList)
{
	void *item;

	do {

		if (0 == m_sessionList.Count ())
			break;

		for (item = m_sessionList.GetFirst (); item;
			 item = m_sessionList.GetNext ()) {

			List_Append (sessList, item);
		}

	} while (FALSE);
}
