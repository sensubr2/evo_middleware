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
*  File Name			:	cmediasessioncontext.hpp
*  Author				:	R.Vijay
*  Originated			:	14/05/2007
*
*  Description			:	Definition of class CMediaSessionContext.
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

#ifndef CMEDIASESSIONCONTEXT_H
#define CMEDIASESSIONCONTEXT_H

#include "mspinc.h"

#define MAX_CONTEXT_NAME_LEN	255

class CMediaSessionContext : public CLoggedObject {

	private:
	char		m_contextName [MAX_CONTEXT_NAME_LEN];
	CList		m_sessionList;

	public:
	CMediaSessionContext (const char *strContextName);
	~CMediaSessionContext ();
	MSP_STATUS Add (MEDIA_SESSION_HANDLE sessHandle);
	MSP_STATUS Remove (MEDIA_SESSION_HANDLE sessHandle);
	MSP_STATUS GetName (char *contextName);
	void GetSessionList (List sessList);
};

#endif
