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
*  File Name			:	c64.hpp
*  Author				:	R.Vijay
*  Originated			:	04/01/2008
*
*  Description			:	Definition of class C64.
*
******************************************************************************
*
*  Modification History
*  ---------------------------------------------------------------------------
*  Date				Version		Author			Changes
*  ---------------------------------------------------------------------------
*  Jan 04, 2008		1.00		vijayr			Initial version
*
******************************************************************************/

#ifndef C64_HPP
#define C64_HPP

#include "basictypes.h"
#include "cobject.hpp"

class C64 : public CObject {

private:

	XI64	m_xi64Value;

public:

	C64 ();

	C64 (const XI64 iniValue);

	C64 (const C64& iniValue);

	C64 (LONG high, ULONG low);

	C64 (ULONG low);

	LONG GetHigh ();

	ULONG GetLow ();

	void GetLong (LONG *pHigh, ULONG *pLow);

	void SetLong (LONG high, ULONG low);

	char* ToChar ();

	operator ULONG ();

	operator XI64 ();

	C64& operator = (const C64& rhs);

	BOOL operator == (const C64& rhs) const;

	BOOL operator >= (const C64& rhs) const;

	BOOL operator <= (const C64& rhs) const;

	BOOL operator > (const C64& rhs) const;

	BOOL operator < (const C64& rhs) const;

	C64& operator += (const C64& rhs);

	C64& operator -= (const C64& rhs);

	C64& operator *= (const C64& rhs);

	C64& operator /= (const C64& rhs);

	C64& operator <<= (int numBits);

	C64& operator >>= (int numBits);

	const C64 operator + (const C64& other) const;

	const C64 operator - (const C64& other) const;

	const C64 operator * (const C64& other) const;

	const C64 operator / (const C64& other) const;

	const C64 operator << (int numBits) const;

	const C64 operator >> (int numBits) const;

	~C64();
};

#endif
