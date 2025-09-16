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
*  File Name			:	ctime.hpp
*  Author				:	R.Vijay
*  Originated			:	01/04/2008
*
*  Description			:	Definition of class CTime.
*
******************************************************************************
*
*  Modification History
*  ---------------------------------------------------------------------------
*  Date				Version		Author			Changes
*  ---------------------------------------------------------------------------
*  Apr 01, 2008		1.00		vijayr			Initial version
*
******************************************************************************/

#ifndef CTIME_HPP
#define CTIME_HPP

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>

#include "basictypes.h"
#include "cobject.hpp"

extern "C" {
#define MW_CORE
#ifdef MW_CORE
#include "apirtc.h"
#else
#include "xt_t048.h"
#include "x37_utils.h"
#endif

#include "xporting.h"
#include "xdebug_external.h"
}

#define HOURS_PER_DAY	(24)
#define MINS_PER_HOUR	(60)
#define SECS_PER_MIN	(60)
#define MILLI_PER_SEC   (1000)
#define SECS_PER_HOUR	(SECS_PER_MIN * MINS_PER_HOUR)
#define SECS_PER_DAY	(HOURS_PER_DAY * SECS_PER_HOUR)

class CTime : public CObject {

private:

	XTIME	m_xTime;

public:

	static CTime GetCurrentTime ();

	CTime ();

	CTime (const XTIME initTime);

	CTime (const CTime& initTime);

	CTime (ULONG secs, ULONG msecs);

	ULONG GetSeconds () const;

	ULONG GetMilliSeconds () const;

	char* ToChar ();

	operator XTIME () const;

	CTime& operator += (XDURATION duration);

	CTime& operator -= (XDURATION duration);

	const CTime operator + (XDURATION duration) const;

	const CTime operator - (XDURATION duration) const;

	XDURATION operator - (CTime& time) const;

	CTime& operator = (const CTime& rhs);

	BOOL operator == (const CTime& rhs) const;

	BOOL operator == (const ULONG rhs) const;

	BOOL operator >= (const CTime& rhs) const;

	BOOL operator <= (const CTime& rhs) const;

	BOOL operator > (const CTime& rhs) const;

	BOOL operator < (const CTime& rhs) const;

	~CTime ();
};

#endif

