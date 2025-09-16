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
*  File Name			:	cmediasession.cpp
*  Author				:	R.Vijay
*  Originated			:	14/05/2007
*
*  Description			:	Implementation of class CMediaSession.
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

CMediaSession::CMediaSession ()
			 : CLoggedObject ("MS")
{
	m_sessionType = E_UNDEFINED_MEDIA_SESSION;
	m_sessionConfigInfo = 0;
	m_sessionState = E_SESSION_STATE_UNDEF;
}

CMediaSession::CMediaSession (const char *modName)
			 : CLoggedObject (modName)
{
	m_sessionType = E_UNDEFINED_MEDIA_SESSION;
	m_sessionConfigInfo = 0;
	m_sessionState = E_SESSION_STATE_UNDEF;
}

CMediaSession::~CMediaSession ()
{
}

MSP_STATUS CMediaSession::Init (PVOID initParams)
{
	return MSP_STATUS_INVALID_REQUEST;
}

MSP_STATUS CMediaSession::Start ()
{
	return MSP_STATUS_INVALID_REQUEST;
}

MSP_STATUS CMediaSession::Stop ()
{
	return MSP_STATUS_INVALID_REQUEST;
}

MSP_STATUS CMediaSession::ReloadConfigParams ()
{
	return MSP_STATUS_INVALID_REQUEST;
}

MSP_STATUS CMediaSession::GetProperty (SESSION_PROPERTY propSession, PVOID value)
{
	MSP_STATUS stat = MSP_STATUS_OK;

	do {

		switch (propSession) {

		case E_SESSION_PROP_CLIENT_ID:
			*((int *)value) = m_clientId;
			break;

		case E_SESSION_PROP_CONFIG_OPTIONS:
			memcpy (value, &m_sessionConfigInfo, sizeof (m_sessionConfigInfo));
			break;

		case E_SESSION_PROP_TYPE:
			memcpy (value, &m_sessionType, sizeof (m_sessionType));
			break;

		case E_SESSION_PROP_STATE:
			memcpy (value, &m_sessionState, sizeof (m_sessionState));
			break;

		default:
			Log (E_LEVEL_SEVERE, "GetProperty: Unknown or Unsupported property %d", propSession);
			break;
		}

	} while (FALSE);

	return stat;
}

MSP_STATUS CMediaSession::SetProperty (SESSION_PROPERTY propSession, PVOID value)
{
	MSP_STATUS stat = MSP_STATUS_INVALID_REQUEST;

	do {

		switch (propSession) {

		case E_SESSION_PROP_CLIENT_ID:
			{
				m_clientId = *((int *)value);
				stat = MSP_STATUS_OK;
			}
			break;

		default:
			Log (E_LEVEL_SEVERE, "CMediaSession::SetProperty: Unknown or Unsupported property %d", propSession);
		}

	} while (FALSE);

	return stat;
}

MSP_STATUS CMediaSession::ProcessEvent (MEDIA_SESSION_EVENT *pEvent, 
										MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
	return MSP_STATUS_INVALID_REQUEST;
}
