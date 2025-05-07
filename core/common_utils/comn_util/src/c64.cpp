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
*  File Name			:	c64.cpp
*  Author				:	R.Vijay
*  Originated			:	04/01/2008
*
*  Description			:	Implementation of class C64 (Wrapper over XI64).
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

#include "c64.hpp"

C64::C64 ()
{
	XI64SetLong (&m_xi64Value, 0, 0);
}

C64::C64 (const XI64 iniValue)
{
	XI64Set (&m_xi64Value, &iniValue);
}

C64::C64 (const C64 &iniValue)
{
	XI64Set (&m_xi64Value, &(iniValue.m_xi64Value));
}

C64::C64 (LONG high, ULONG low)
{
	XI64SetLong (&m_xi64Value, high, low);
}

C64::C64 (ULONG low)
{
	XI64SetLong (&m_xi64Value, 0, low);
}

LONG C64::GetHigh ()
{
	LONG high;
	ULONG low;

	XI64GetLong (&m_xi64Value, &high, &low);

	return high;
}

ULONG C64::GetLow ()
{
	LONG high;
	ULONG low;

	XI64GetLong (&m_xi64Value, &high, &low);

	return low;
}

void C64::GetLong (LONG *pHigh, ULONG *pLow)
{
	XI64GetLong (&m_xi64Value, pHigh, pLow);
}

void C64::SetLong (LONG high, ULONG low)
{
	XI64SetLong (&m_xi64Value, high, low);
}

char* C64::ToChar ()
{
	return XI64ToChar (&m_xi64Value);
}

C64::operator ULONG ()
{
	LONG high;
	ULONG low;

	XI64GetLong (&m_xi64Value, &high, &low);

	return low;
}

C64::operator XI64 ()
{
	return m_xi64Value;
}

C64& C64::operator = (const C64& rhs)
{
	XI64Set (&m_xi64Value, &(rhs.m_xi64Value));

	return (*this);
}

BOOL C64::operator >= (const C64& rhs) const
{
	return ((BOOL) XI64GE (&m_xi64Value, &(rhs.m_xi64Value)));
}

BOOL C64::operator == (const C64& rhs) const
{
	return ((BOOL) XI64Equal (&m_xi64Value, &(rhs.m_xi64Value)));
}

BOOL C64::operator <= (const C64& rhs) const
{
	return ((BOOL) XI64GE (&(rhs.m_xi64Value), &m_xi64Value));
}

BOOL C64::operator > (const C64& rhs) const
{
	BOOL retVal = FALSE;

	do {

		if (TRUE == XI64Equal (&m_xi64Value, &(rhs.m_xi64Value))) {

			retVal = FALSE;
			break;
		}

		retVal = (BOOL) XI64GE (&m_xi64Value, &(rhs.m_xi64Value));

	} while (FALSE);

	return retVal;
}

BOOL C64::operator < (const C64& rhs) const
{
	return ((BOOL) XI64GE (&(rhs.m_xi64Value), &m_xi64Value));
}

C64& C64::operator += (const C64& rhs)
{
	XI64 orig = m_xi64Value;

	XI64Add (&m_xi64Value, &orig, &(rhs.m_xi64Value));

	return (*this);
}

C64& C64::operator -= (const C64& rhs)
{
	XI64 orig = m_xi64Value;

	XI64Sub (&m_xi64Value, &orig, &(rhs.m_xi64Value));

	return (*this);
}

C64& C64::operator *= (const C64& rhs)
{
	XI64 orig = m_xi64Value;

	XI64Mul (&m_xi64Value, &orig, &(rhs.m_xi64Value));

	return (*this);
}

C64& C64::operator /= (const C64& rhs)
{
	XI64 orig = m_xi64Value;

	XI64Div (&m_xi64Value, &orig, &(rhs.m_xi64Value));

	return (*this);
}

C64& C64::operator <<= (int numBits)
{
	XI64 orig = m_xi64Value;

	XI64ShiftL (&m_xi64Value, &orig, numBits);

	return (*this);
}

C64& C64::operator >>= (int numBits)
{
	XI64 orig = m_xi64Value;

	XI64ShiftR (&m_xi64Value, &orig, numBits);

	return (*this);
}

const C64 C64::operator + (const C64& other) const
{
	C64 result(m_xi64Value);

	result += other;

	return result;
}

const C64 C64::operator - (const C64& other) const
{
	C64 result(m_xi64Value);

	result -= other;

	return result;
}

const C64 C64::operator * (const C64& other) const
{
	C64 result(m_xi64Value);

	result *= other;

	return result;
}

const C64 C64::operator / (const C64& other) const
{
	C64 result(m_xi64Value);

	result /= other;

	return result;
}

const C64 C64::operator << (int numBits) const
{
	C64 result(m_xi64Value);

	result <<= numBits;

	return result;
}

const C64 C64::operator >> (int numBits) const
{
	C64 result(m_xi64Value);

	result >>= numBits;

	return result;
}

C64::~C64()
{
	;
}