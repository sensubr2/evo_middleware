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
*  File Name			:	cmediasession.hpp
*  Author				:	R.Vijay
*  Originated			:	14/05/2007
*
*  Description			:	Definition of class CMediaSession.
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

#ifndef CMEDIASESSION_HPP
#define CMEDIASESSION_HPP

#include "mspinc.h"

class CMediaSession : public CLoggedObject {

	protected:
	MEDIA_SESSION_TYPE		m_sessionType;
	ULONG					m_sessionConfigInfo;
	MEDIA_SESSION_STATE		m_sessionState;
	XCLIENT_ID              m_clientId;
	
	public:

	CMediaSession ();
	CMediaSession (const char *modName);
	virtual ~CMediaSession ();
	
	virtual MSP_STATUS Init (PVOID initParams);

	virtual MSP_STATUS Start ();
	virtual MSP_STATUS Stop ();

	virtual MSP_STATUS ReloadConfigParams ();

	virtual MSP_STATUS GetProperty (SESSION_PROPERTY propSession, PVOID value);
	virtual MSP_STATUS SetProperty (SESSION_PROPERTY propSession, PVOID value);

	virtual MSP_STATUS ProcessEvent (MEDIA_SESSION_EVENT *pEvent, 
									 MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);
};

#endif
