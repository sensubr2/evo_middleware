#include "stdafx.h"

long long* asLL(const XI64* xi);
XI64* asXI64(const long long* ll);

namespace std {

	ostream& operator<<(ostream& s, const XI64& xi) {
		return s << *asLL(&xi);
	}


	istream& operator>>(istream& s, XI64& xi) {
		long long* ll = asLL(&xi);
		s >> *ll;
		return s;
	}

}

long long* asLL(const XI64* xi) {
	return (long long*) xi;
}

XI64* asXI64(const long long* ll) {
	return (XI64*)ll;
}

void	XI64Set(XI64* ptarget, XI64* porigin) {
	long long* ltarget = asLL(ptarget);
	long long* lorigin = asLL(porigin);
	*ltarget = *lorigin;
}

XBOOL64	XI64Equal(XI64* ptarget, XI64* porigin) {
	long long* ltarget = asLL(ptarget);
	long long* lorigin = asLL(porigin);
	return *ltarget == *lorigin ? XTRUE : XFALSE;
}

XBOOL64	XI64GE(XI64* ptarget, XI64* porigin) {
	long long* ltarget = asLL(ptarget);
	long long* lorigin = asLL(porigin);
	return *ltarget >= *lorigin ? XTRUE : XFALSE;
}

XBOOL64	XI64Equal0(XI64* ptarget) {
	long long* ltarget = asLL(ptarget);
	return *ltarget == 0 ? XTRUE : XFALSE;
}

XBOOL64	XI64Negative(XI64* ptarget) {
	long long* ltarget = asLL(ptarget);
	return *ltarget < 0 ? XTRUE : XFALSE;
} 

void	XI64SetLong(XI64* ptarget, XLONG high, XULONG low) {
	ptarget->DontUseIt[0] = low;
	ptarget->DontUseIt[1] = high;
}

void	XI64GetLong(XI64* ptarget, XLONG* phigh, XULONG* plow) {
	*plow = ptarget->DontUseIt[0];
	*phigh = ptarget->DontUseIt[1];
}
void	XI64Add(XI64* presult, XI64* porigin, XI64* poffset) {
	long long* lresult = asLL(presult);
	long long* lorigin = asLL(porigin);
	long long* loffset = asLL(poffset);
	*lresult = *lorigin + *loffset;
}

void	XI64Sub(XI64* presult, XI64* porigin, XI64* poffset) {
	long long* lresult = asLL(presult);
	long long* lorigin = asLL(porigin);
	long long* loffset = asLL(poffset);
	*lresult = *lorigin - *loffset;
}

void	XI64Div(XI64* presult, XI64* porigin, XI64* poffset) {
	long long* lresult = asLL(presult);
	long long* lorigin = asLL(porigin);
	long long* loffset = asLL(poffset);
	*lresult = *lorigin / *loffset;
}

void	XI64Mul(XI64* presult, XI64* porigin, XI64* poffset) {
	long long* lresult = asLL(presult);
	long long* lorigin = asLL(porigin);
	long long* loffset = asLL(poffset);
	*lresult = *lorigin * *loffset;
}

void	XI64ShiftL(XI64* presult, XI64* porigin, int numBits) {
	long long* lresult = asLL(presult);
	long long* lorigin = asLL(porigin);
	*lresult = *lorigin << numBits;
}
void	XI64ShiftR(XI64* presult, XI64* porigin, int numBits) {
	long long* lresult = asLL(presult);
	long long* lorigin = asLL(porigin);
	*lresult = *lorigin >> numBits;
}


char*	XI64ToChar(XI64* ptarget) {
	static char buff[22];
	long long* ltarget = asLL(ptarget);
	sprintf(buff, "%lld", *ltarget);
	return buff;
}


