#ifndef __QR_H__
#define __QR_H__
#include "qrenum.h"

#if CORE >= 40
#define ARGB_WHITE_COLOR             (0xFFFFFFFF)
#define ARGB_BLACK_COLOR             (0xFF000000)
#else
#define ARGB_WHITE_COLOR             (0xD8FFFFFF)
#define ARGB_BLACK_COLOR             (0xD8000000)
#endif

#define NUM_OF_BITS_PER_PIXEL       (8)
#define MAX_QR_CODE_DATA_SIZE  (3*1024) /* 3K of size for verifier*/
#define MAX_QR_CODE_SRC_SIZE    1152

hint_t QR(hint_t hint, const char *url, int srcLen, int bufLen, unsigned char *buf);

#endif

