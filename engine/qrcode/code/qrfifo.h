/* $Id: qrFIFO.h 49515 2013-08-02 16:53:21Z mhuynh $ */
#ifndef __QRFIFO_H__
#define __QRFIFO_H__
#include "qrenum.h"
/*
 * Uniformed access to the source data
 */
unsigned char src(int index, const char *url, int srcLen, unsigned char *buf);
/*
 * bfrGetBfr returns the internal processing buffer (that is either a
 * separate buffer or the *extra* buffer provided by the user for thread
 * safety). Used for Galois field operations and debugging.
 */
unsigned char *bfrGetBfr(int bufLen, unsigned char *buf);

unsigned char bfrGetOctet(int index, int bufLen, unsigned char *buf);
void bfrSetOctet(int index, unsigned value, int bufLen, unsigned char *buf);

void bfrSetSize(int len, int bufLen, unsigned char *buf);
int bfrGetSize(int bufLen, unsigned char *buf);

void bfrStore(int bits, unsigned value, int bufLen, unsigned char *buf);
int bfrLoad(int bits, int bufLen, unsigned char *buf);
#endif
