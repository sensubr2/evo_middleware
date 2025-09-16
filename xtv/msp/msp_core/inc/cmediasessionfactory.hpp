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
*  File Name			:	cmediasessionfactory.hpp
*  Author				:	R.Vijay
*  Originated			:	14/05/2007
*
*  Description			:	Definition of class CMediaSessionFactory.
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

#ifndef CMEDIASESSIONFACTORY_HPP
#define CMEDIASESSIONFACTORY_HPP

#include "mspinc.h"
#include "cmediasession.hpp"
#include "cdownloadsession.hpp"

#ifdef ENABLE_SYNC_AND_GO
#include "ctranscodesession.hpp"
#include "ctransfersession.hpp"
#endif

#ifdef FEATURE_VOD_DLD_SUPPORT
#include "cabrvoddldsession.hpp"
#endif

class CMediaSessionFactory : public CObject {

	public:
	static MSP_STATUS CreateSession (MEDIA_SESSION_TYPE sessType, MEDIA_SESSION_HANDLE *pHandle);

};

#endif
