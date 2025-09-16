#include "stdafx.h"
#include "xtvStubs.h"


fstream LogFile;
char toFile[200];
char* funcName;

char* XI64ToChar(XI64 *xi64) 
{
	static char ret[50];
	sprintf(ret, "%u", *xi64);
	return ret;
}

void	XI64Div(XI64* presult, XI64* porigin, XI64* poffset) { /* *presult = *porigin / *poffset */
	(*presult) = (*porigin);
	(*presult).ll /= (*poffset).ll;    	
}

void	XI64Set(XI64* ptarget, XI64* porigin) {
	(*ptarget).ll = (*porigin).ll;
}

void	XI64SetLong(XI64* ptarget, XLONG high, XULONG low) {
	(*ptarget).ll = 0;
	(*ptarget).ll += high;
	(*ptarget).ll <<= 32;
	(*ptarget).ll += low;
}

void	XI64Add(XI64* presult, XI64* porigin, XI64* poffset) {
	(*presult) = (*porigin);
	(*presult).ll += (*poffset).ll;
}

void	XI64Sub(XI64* presult, XI64* porigin, XI64* poffset) { /* *presult = *porigin - *poffset */
	(*presult) = (*porigin);
	(*presult).ll -= (*poffset).ll;
}
void	XI64ShiftL(XI64* presult, XI64* porigin, int numBits) {
    (*presult) = (*porigin);
	(*presult).ll <<= numBits;
}

int XI64Equal0(XI64* ptarget) {
	return ((*ptarget).ll == 0);
}

void	XI64GetLong(const XI64* ptarget, XLONG* phigh, XULONG* plow) {
	XI64 copy;
	copy.ll = ptarget->ll;
    *plow = (XULONG)((copy).ll & 0xFFFFFFFFUL);
	(copy).ll >>= 32;
	*phigh = (XULONG)((*ptarget).ll & 0xFFFFFFFFUL);
}

int	XI64GE(XI64* ptarget, XI64* porigin) {
	return (*ptarget).ll >= (*porigin).ll;
}




