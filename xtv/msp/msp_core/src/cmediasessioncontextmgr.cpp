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
*  File Name			:	cmediasessioncontextmgr.cpp
*  Author				:	R.Vijay
*  Originated			:	14/05/2007
*
*  Description			:	Implementation of class CMediaSessionContextMgr.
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
#include "cmediasessioncontextmgr.hpp"

CMediaSessionContextMgr::CMediaSessionContextMgr () 
					   : CLoggedObject ("MSCM"),
					     m_contextListMutex ()
{
}

CMediaSessionContextMgr* CMediaSessionContextMgr::GetInstance ()
{
	static CMediaSessionContextMgr sessContextMgr;

	return &sessContextMgr;
}

MSP_STATUS CMediaSessionContextMgr::GetContextHandle (const char *strContextName,
													  SESSION_CONTEXT_HANDLE *pSessionContextHandle)
{
	BOOL bFound = FALSE;
	MSP_STATUS stat = MSP_STATUS_OK;
	CMediaSessionContext *pContext;
	char contextName [MAX_CONTEXT_NAME_LEN];
	CLock lock(m_contextListMutex);

	do {

		for (pContext = (CMediaSessionContext *)m_contextList.GetFirst (); pContext;
			 pContext = (CMediaSessionContext *)m_contextList.GetNext ()) {

			pContext->GetName (contextName);

			if (0 == strcmp (contextName, strContextName)) {

				bFound = TRUE;
				break;
			}
		}

		if (bFound) {

			*pSessionContextHandle = (ULONG) pContext;
			break;
		}

		pContext = new CMediaSessionContext(strContextName);

		if (NULL == pContext) {

			stat = MSP_STATUS_ALLOC_FAILED;
			break;
		}

		m_contextList.Add ((void *) pContext);
		*pSessionContextHandle = (ULONG) pContext;

	} while (FALSE);

	return stat;
}

MSP_STATUS CMediaSessionContextMgr::DestroyContext (SESSION_CONTEXT_HANDLE sessionContextHandle)
{
	MSP_STATUS stat = MSP_STATUS_OK;
	CMediaSessionContext *pContext;
	CLock lock(m_contextListMutex);

	do {

		if (INVALID_INDEX == m_contextList.Find ((void *) sessionContextHandle)) {

			stat = MSP_STATUS_INVALID_HANDLE;
			break;
		}

		pContext = (CMediaSessionContext *) sessionContextHandle;

		delete pContext;

		m_contextList.Remove ((void *) sessionContextHandle);

	} while (FALSE);

	return stat;
}

MSP_STATUS CMediaSessionContextMgr::AddToContext (SESSION_CONTEXT_HANDLE sessionContextHandle,
												  MEDIA_SESSION_HANDLE sessionHandle)
{
	MSP_STATUS stat = MSP_STATUS_OK;
	CMediaSessionContext *pContext;
	CLock lock(m_contextListMutex);

	do {

		if (INVALID_INDEX == m_contextList.Find ((void *) sessionContextHandle)) {

			stat = MSP_STATUS_INVALID_HANDLE;
			break;
		}

		pContext = (CMediaSessionContext *) sessionContextHandle;

		pContext->Add (sessionHandle);

	} while (FALSE);

	return stat;
}

MSP_STATUS CMediaSessionContextMgr::RemoveFromContext (SESSION_CONTEXT_HANDLE sessionContextHandle,
													   MEDIA_SESSION_HANDLE sessionHandle)
{
	MSP_STATUS	stat = MSP_STATUS_OK;
	CMediaSessionContext *pContext;
	CLock lock(m_contextListMutex);

	do {

		if (INVALID_INDEX == m_contextList.Find ((void *) sessionContextHandle)) {

			stat = MSP_STATUS_INVALID_HANDLE;
			break;
		}

		pContext = (CMediaSessionContext *) sessionContextHandle;

		pContext->Remove (sessionHandle);

	} while (FALSE);

	return stat;
}

MSP_STATUS CMediaSessionContextMgr::GetContextSessions (SESSION_CONTEXT_HANDLE sessionContextHandle,
														List sessList)
{
	MSP_STATUS stat = MSP_STATUS_OK;
	CMediaSessionContext *pContext;
	CLock lock(m_contextListMutex);

	do {

		if (INVALID_INDEX == m_contextList.Find ((void *) sessionContextHandle)) {

			stat = MSP_STATUS_INVALID_HANDLE;
			break;
		}

		pContext = (CMediaSessionContext *) sessionContextHandle;

		pContext->GetSessionList (sessList);

	} while (FALSE);

	return stat;
}
