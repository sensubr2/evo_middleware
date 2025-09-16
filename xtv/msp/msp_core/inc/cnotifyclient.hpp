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
*  File Name			:	cnotifyclient.hpp
*  Author				:	R.Vijay
*  Originated			:	14/05/2007
*
*  Description			:	Definition of class CNotifyClient.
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

#ifndef CNOTIFYCLIENT_HPP
#define CNOTIFYCLIENT_HPP

#include "mspinc.h"

class CNotifyClient : public CLoggedObject {

	private:
	
	MSP_CLIENT_ID	m_clientId;
	CList			m_sessTypeList;
	CList			m_sessHandleList;
	MSP_NOTIFY_FUNC m_notifyFunc;

	public:
	
	CNotifyClient (MSP_CLIENT_ID clientId,
				   List sessTypeList,
				   List sessHandleList,
				   MSP_NOTIFY_FUNC notifyFunc);

	~CNotifyClient ();

	MSP_STATUS Notify (MSP_NOTIFY_PAYLOAD *pNotifyInfo);

	MSP_CLIENT_ID GetClientId (void);
};

#endif
