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
*  Task/Module Name		:	Common Utils
*  File Name			:	clock.hpp
*  Author				:	R.Vijay
*  Originated			:	14/05/2007
*
*  Description			:	Definition of class CLock.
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

#ifndef CLOCK_HPP
#define CLOCK_HPP

#include "cloggedobject.hpp"
#include "cmutex.hpp"


class CLock : public CLoggedObject  {

	public:

	CLock (CMutex &lockMutex);
	~CLock ();

	private:

	CMutex &m_lockMutex;
};


#endif
