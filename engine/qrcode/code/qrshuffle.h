/* $Id: qrShuffle.h 49515 2013-08-02 16:53:21Z mhuynh $ */
#ifndef __QRSHUFFLE_H__
#define __QRSHUFFLE_H__
#include "qrenum.h"

/*
 *  qrShuffle shuffles (or transposes) the data in the buffer 'buf'
 *      'ver' dictates the amount of data and amount of ECC
 *
 *  Buffer is assumed correct; no checks for NULL or range checks ever attempted
 *
 *  Note: ver.ver and ver.ecc is examined; 'ver.wet' is ignored
 */
int qrShuffle(hint_t ver, unsigned char *buf);
#endif
