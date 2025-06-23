/* $Id: qrEncode.h 49515 2013-08-02 16:53:21Z mhuynh $ */
#ifndef __QRENCODE_H__
#define __QRENCODE_H__
#include "qrenum.h"

/*
 *  qrEncode takes the following:
 *  ver:    QR code version minus one; use 0x40 to dry-run
 *  url:    URL, encode it as text
 *  srcLen: how many bytes to encode? (reversed order)
 *  bufLen: storage buffer length
 *  buf:    storage buffer
 *
 *  Output:
 *  Number of BITS encoded or -1 if it doesn't fit.
 *  If no dry-run is requested - buffer is filled with the data.
 *
 */
int qrEncode(hint_t hint, const char *url, int srcLen, int bufLen, unsigned char *buf);
#endif
