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
*  File Name			:	cmediasessioncontextmgr.hpp
*  Author				:	R.Vijay
*  Originated			:	14/05/2007
*
*  Description			:	Definition of class CMediaSessionContextMgr.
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

#ifndef CMEDIASESSIONCONTEXTMGR_H
#define CMEDIASESSIONCONTEXTMGR_H

#include "mspinc.h"

class CMediaSessionContextMgr : public CLoggedObject {

	private:

	CMutex		m_contextListMutex;
	CList		m_contextList;
	CMediaSessionContextMgr ();

	public:

	static CMediaSessionContextMgr * GetInstance (void);
		
	MSP_STATUS GetContextHandle (const char *strContextName, 
								 SESSION_CONTEXT_HANDLE *pSessionContextHandle);

	MSP_STATUS DestroyContext (SESSION_CONTEXT_HANDLE sessionContextHandle);

	MSP_STATUS AddToContext (SESSION_CONTEXT_HANDLE sessionContextHandle,
							 MEDIA_SESSION_HANDLE sessionHandle);

	MSP_STATUS RemoveFromContext (SESSION_CONTEXT_HANDLE sessionContextHandle,
								  MEDIA_SESSION_HANDLE sessionHandle);

	MSP_STATUS RemoveSession (MEDIA_SESSION_HANDLE sessionHandle);

	MSP_STATUS GetContextSessions (SESSION_CONTEXT_HANDLE sessionContextHandle,
								   List sessList);
};

#endif
