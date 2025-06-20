/* $Id: qrMatrix.h 49515 2013-08-02 16:53:21Z mhuynh $ */
#ifndef __QRMATRIX_H__
#define __QRMATRIX_H__
#include "qrenum.h"

void qrSequence(hint_t ver, int bfrLen, unsigned char *mtrx);
void qrBurnMarkup(hint_t ver, unsigned char *mtrx);
hint_t qrXor(hint_t ver, unsigned char *mtrx);
#endif
