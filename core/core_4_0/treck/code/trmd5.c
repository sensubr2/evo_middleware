

/*
 ***********************************************************************
 ** md5.c -- the source code for MD5 routines                         **
 ** RSA Data Security, Inc. MD5 Message-Digest Algorithm              **
 ** Created: 2/17/90 RLR                                              **
 ** Revised: 1/91 SRD,AJ,BSK,JT Reference C ver., 7/10 constant corr. **
 ***********************************************************************
 */

/*
 ***********************************************************************
 ** Copyright (C) 1990, RSA Data Security, Inc. All rights reserved.  **
 **                                                                   **
 ** License to copy and use this software is granted provided that    **
 ** it is identified as the "RSA Data Security, Inc. MD5 Message-     **
 ** Digest Algorithm" in all material mentioning or referencing this  **
 ** software or this function.                                        **
 **                                                                   **
 ** License is also granted to make and use derivative works          **
 ** provided that such works are identified as "derived from the RSA  **
 ** Data Security, Inc. MD5 Message-Digest Algorithm" in all          **
 ** material mentioning or referencing the derived work.              **
 **                                                                   **
 ** RSA Data Security, Inc. makes no representations concerning       **
 ** either the merchantability of this software or the suitability    **
 ** of this software for any particular purpose.  It is provided "as  **
 ** is" without express or implied warranty of any kind.              **
 **                                                                   **
 ** These notices must be retained in any copies of any part of this  **
 ** documentation and/or software.                                    **
 ***********************************************************************
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:52  $
 * Author:
 * Version:  $Revision:   1.4  $
 * Description:
 */


/*
 ***********************************************************************
 **  Message-digest routines:                                         **
 **  To form the message digest for a message M                       **
 **    (1) Initialize a context buffer mdContextPtr using tfMd5Init   **
 **    (2) Call tfMd5Update on mdContextPtr and M                     **
 **    (3) Call tfMd5Final on mdContextPtr                            **
 **  The message digest is now in mdContext->digest[0...15]           **
 ***********************************************************************
 */

#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"

/*
 * Modified by Treck Inc. to comply with coding standards
 */

/* Define unreferenced macro for PC-LINT compile error suppression */
#ifdef TM_LINT
LINT_UNREF_MACRO(UL)
#endif/* TM_LINT */

/* forward declaration */
static void tfMd5Transform (tt32BitPtr bufPtr, 
                            tt32BitPtr inPtr);

static const unsigned char tlPadding[64] = {
  0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

/* F, G, H and I are basic MD5 functions */
/*
 * CQ 7414
 * MD5.C code causes the TP3 compiler to lock up, but the TP3_DCU
 * compiler is OK.
 * So for the TP3 only, we expand the inner MD5 macros to function calls,
 * at the expense of code size and speed.
 */
#if ( defined(_ICC) && !defined(DCU_TOOLSET) )
/* TP3 only */
tt32Bit tm_md5_f(tt32Bit x, tt32Bit y, tt32Bit z)
{
  return (((x) & (y)) | ((~x) & (z)));
}
tt32Bit tm_md5_g(tt32Bit x, tt32Bit y, tt32Bit z)
{
  return (((x) & (z)) | ((y) & (~z)));
}
tt32Bit tm_md5_h(tt32Bit x, tt32Bit y, tt32Bit z)
{
  return ((x) ^ (y) ^ (z));
}
tt32Bit tm_md5_i(tt32Bit x, tt32Bit y, tt32Bit z)
{
  return ((y) ^ ((x) | (~z)));
}
#else
/* TP3_DCU and all none ST20 compilers */
#define tm_md5_f(x, y, z) (((x) & (y)) | ((~x) & (z)))
#define tm_md5_g(x, y, z) (((x) & (z)) | ((y) & (~z)))
#define tm_md5_h(x, y, z) ((x) ^ (y) ^ (z))
#define tm_md5_i(x, y, z) ((y) ^ ((x) | (~z)))
#endif

/* tm_md5_rotate_left rotates x left n bits */
#define tm_md5_rotate_left(x, n) (((x) << (n)) | ((x) >> (32-(n))))

/* tm_md5_ff, tm_md5_gg, tm_md5_hh, and tm_md5_ii transformations for rounds 1, 2, 3, and 4 */
/* Rotation is separate from addition to prevent recomputation */
#define tm_md5_ff(a, b, c, d, x, s, ac) \
  {(a) += tm_md5_f ((b), (c), (d)) + (x) + (tt32Bit)(ac); \
   (a) = tm_md5_rotate_left ((a), (s)); \
   (a) += (b); \
  }
#define tm_md5_gg(a, b, c, d, x, s, ac) \
  {(a) += tm_md5_g ((b), (c), (d)) + (x) + (tt32Bit)(ac); \
   (a) = tm_md5_rotate_left ((a), (s)); \
   (a) += (b); \
  }
#define tm_md5_hh(a, b, c, d, x, s, ac) \
  {(a) += tm_md5_h ((b), (c), (d)) + (x) + (tt32Bit)(ac); \
   (a) = tm_md5_rotate_left ((a), (s)); \
   (a) += (b); \
  }
#define tm_md5_ii(a, b, c, d, x, s, ac) \
  {(a) += tm_md5_i ((b), (c), (d)) + (x) + (tt32Bit)(ac); \
   (a) = tm_md5_rotate_left ((a), (s)); \
   (a) += (b); \
  }

#ifdef TM_TMS320_C3_C5
#define tm_md5_get_char_next(buffer, offset) \
((*(buffer) >> ((TM_DSP_ROUND_PTR - \
               ((offset) % TM_DSP_BYTES_PER_WORD)) << 3)) & 0xff); \
{ \
    if ( (++(offset) % TM_DSP_BYTES_PER_WORD) == 0) \
    { \
        offset=0; \
        (buffer)++; \
    } \
}
#else /* !TM_TMS320_C3_C5 */
#define tm_md5_get_char_next(buffer, offset)  *(buffer)++;
#endif /* TM_TMS320_C3_C5 */

#ifdef __STDC__
#define UL(x)   x##U
#else
#define UL(x)   x
#endif

/* The routine tfMd5Init initializes the message-digest context
   mdContextPtr. All fields are set to zero.
 */
void tfMd5Init (void* contextPtr)
{
  ttMd5CtxPtr mdContextPtr;
  mdContextPtr = (ttMd5CtxPtr)contextPtr;

  mdContextPtr->i[0] = mdContextPtr->i[1] = TM_UL(0);

  /* Load magic initialization constants.
   */
  mdContextPtr->buf[0] = TM_UL(0x67452301);
  mdContextPtr->buf[1] = TM_UL(0xefcdab89);
  mdContextPtr->buf[2] = TM_UL(0x98badcfe);
  mdContextPtr->buf[3] = TM_UL(0x10325476);
}

/* The routine tfMd5Update updates the message-digest context to
   account for the presence of each of the characters inBufPtr[0..inLen-1]
   in the message whose digest is being computed.
 */
void tfMd5Update (void* contextPtr, tt8BitPtr inBufPtr, int inLen, unsigned int offset)
{
  tt32Bit in[16];
  int mdi;
  unsigned int i, ii;
  ttMd5CtxPtr mdContextPtr;

  mdContextPtr = (ttMd5CtxPtr)contextPtr;

  /* compute number of bytes mod 64 */
  mdi = (int)((mdContextPtr->i[0] >> 3) & 0x3F);

  /* update number of bits */
  if ((mdContextPtr->i[0] + ((tt32Bit)inLen << 3)) < mdContextPtr->i[0])
    mdContextPtr->i[1]++;
  mdContextPtr->i[0] += ((tt32Bit)inLen << 3);
  mdContextPtr->i[1] += ((tt32Bit)inLen >> 29);

  while (inLen--) {
    /* add new character to buffer, increment mdi */
      if(offset==9) {
          mdContextPtr->in[mdi++] = *inBufPtr++;
      }
      else
      {
          mdContextPtr->in[mdi++] = tm_md5_get_char_next(inBufPtr,offset);
      }

    /* transform if necessary */
    if (mdi == 0x40) {
      for (i = 0, ii = 0; i < 16; i++, ii += 4)
        in[i] = (((tt32Bit)mdContextPtr->in[ii+3]) << 24) |
                (((tt32Bit)mdContextPtr->in[ii+2]) << 16) |
                (((tt32Bit)mdContextPtr->in[ii+1]) << 8) |
                ((tt32Bit)mdContextPtr->in[ii]);
      tfMd5Transform (mdContextPtr->buf, in);
      mdi = 0;
    }
  }
}

/* The routine MD5Final terminates the message-digest computation and
   ends with the desired message digest in digestPtr[0...15].
 */
void tfMd5Final (tt8BitPtr digestPtr, void * contextPtr)
{
  tt32Bit in[16];
  int mdi;
  unsigned int i, ii;
  unsigned int padLen;

  ttMd5CtxPtr mdContextPtr;
  mdContextPtr = (ttMd5CtxPtr)contextPtr;

  /* save number of bits */
  in[14] = mdContextPtr->i[0];
  in[15] = mdContextPtr->i[1];

  /* compute number of bytes mod 64 */
  mdi = (int)((mdContextPtr->i[0] >> 3) & 0x3F);

  /* pad out to 56 mod 64 */
  padLen = (unsigned)((mdi < 56) ? (56 - mdi) : (120 - mdi));
  tfMd5Update ((void*)mdContextPtr, (tt8BitPtr)tlPadding, (tt16Bit)padLen, 9);

  /* append length in bits and transform */
  for (i = 0, ii = 0; i < 14; i++, ii += 4)
    in[i] = (((tt32Bit)mdContextPtr->in[ii+3]) << 24) |
            (((tt32Bit)mdContextPtr->in[ii+2]) << 16) |
            (((tt32Bit)mdContextPtr->in[ii+1]) << 8) |
            ((tt32Bit)mdContextPtr->in[ii]);
  tfMd5Transform (mdContextPtr->buf, in);

  /* store buffer in digest */
  for (i = 0, ii = 0; i < 4; i++, ii += 4) {
    digestPtr[ii] = (unsigned char)(mdContextPtr->buf[i] & 0xFF);
    digestPtr[ii+1] =
      (unsigned char)((mdContextPtr->buf[i] >> 8) & 0xFF);
    digestPtr[ii+2] =
      (unsigned char)((mdContextPtr->buf[i] >> 16) & 0xFF);
    digestPtr[ii+3] =
      (unsigned char)((mdContextPtr->buf[i] >> 24) & 0xFF);
  }
}

/* 
 * Basic MD5 step. tfMd5Transforms bufPtr based on inPtr.
 */
static void tfMd5Transform (tt32BitPtr bufPtr, 
                            tt32BitPtr inPtr)
{
  tt32Bit a = bufPtr[0], b = bufPtr[1], c = bufPtr[2], d = bufPtr[3];

  /* Round 1 */
#define TM_MD5_S11 7
#define TM_MD5_S12 12
#define TM_MD5_S13 17
#define TM_MD5_S14 22
  tm_md5_ff ( a, b, c, d, inPtr[ 0], TM_MD5_S11, TM_UL(3614090360)); /* 1 */
  tm_md5_ff ( d, a, b, c, inPtr[ 1], TM_MD5_S12, TM_UL(3905402710)); /* 2 */
  tm_md5_ff ( c, d, a, b, inPtr[ 2], TM_MD5_S13,  TM_UL(606105819)); /* 3 */
  tm_md5_ff ( b, c, d, a, inPtr[ 3], TM_MD5_S14, TM_UL(3250441966)); /* 4 */
  tm_md5_ff ( a, b, c, d, inPtr[ 4], TM_MD5_S11, TM_UL(4118548399)); /* 5 */
  tm_md5_ff ( d, a, b, c, inPtr[ 5], TM_MD5_S12, TM_UL(1200080426)); /* 6 */
  tm_md5_ff ( c, d, a, b, inPtr[ 6], TM_MD5_S13, TM_UL(2821735955)); /* 7 */
  tm_md5_ff ( b, c, d, a, inPtr[ 7], TM_MD5_S14, TM_UL(4249261313)); /* 8 */
  tm_md5_ff ( a, b, c, d, inPtr[ 8], TM_MD5_S11, TM_UL(1770035416)); /* 9 */
  tm_md5_ff ( d, a, b, c, inPtr[ 9], TM_MD5_S12, TM_UL(2336552879)); /* 10 */
  tm_md5_ff ( c, d, a, b, inPtr[10], TM_MD5_S13, TM_UL(4294925233)); /* 11 */
  tm_md5_ff ( b, c, d, a, inPtr[11], TM_MD5_S14, TM_UL(2304563134)); /* 12 */
  tm_md5_ff ( a, b, c, d, inPtr[12], TM_MD5_S11, TM_UL(1804603682)); /* 13 */
  tm_md5_ff ( d, a, b, c, inPtr[13], TM_MD5_S12, TM_UL(4254626195)); /* 14 */
  tm_md5_ff ( c, d, a, b, inPtr[14], TM_MD5_S13, TM_UL(2792965006)); /* 15 */
  tm_md5_ff ( b, c, d, a, inPtr[15], TM_MD5_S14, TM_UL(1236535329)); /* 16 */

  /* Round 2 */
#define TM_MD5_S21 5
#define TM_MD5_S22 9
#define TM_MD5_S23 14
#define TM_MD5_S24 20
  tm_md5_gg ( a, b, c, d, inPtr[ 1], TM_MD5_S21, TM_UL(4129170786)); /* 17 */
  tm_md5_gg ( d, a, b, c, inPtr[ 6], TM_MD5_S22, TM_UL(3225465664)); /* 18 */
  tm_md5_gg ( c, d, a, b, inPtr[11], TM_MD5_S23,  TM_UL(643717713)); /* 19 */
  tm_md5_gg ( b, c, d, a, inPtr[ 0], TM_MD5_S24, TM_UL(3921069994)); /* 20 */
  tm_md5_gg ( a, b, c, d, inPtr[ 5], TM_MD5_S21, TM_UL(3593408605)); /* 21 */
  tm_md5_gg ( d, a, b, c, inPtr[10], TM_MD5_S22,   TM_UL(38016083)); /* 22 */
  tm_md5_gg ( c, d, a, b, inPtr[15], TM_MD5_S23, TM_UL(3634488961)); /* 23 */
  tm_md5_gg ( b, c, d, a, inPtr[ 4], TM_MD5_S24, TM_UL(3889429448)); /* 24 */
  tm_md5_gg ( a, b, c, d, inPtr[ 9], TM_MD5_S21,  TM_UL(568446438)); /* 25 */
  tm_md5_gg ( d, a, b, c, inPtr[14], TM_MD5_S22, TM_UL(3275163606)); /* 26 */
  tm_md5_gg ( c, d, a, b, inPtr[ 3], TM_MD5_S23, TM_UL(4107603335)); /* 27 */
  tm_md5_gg ( b, c, d, a, inPtr[ 8], TM_MD5_S24, TM_UL(1163531501)); /* 28 */
  tm_md5_gg ( a, b, c, d, inPtr[13], TM_MD5_S21, TM_UL(2850285829)); /* 29 */
  tm_md5_gg ( d, a, b, c, inPtr[ 2], TM_MD5_S22, TM_UL(4243563512)); /* 30 */
  tm_md5_gg ( c, d, a, b, inPtr[ 7], TM_MD5_S23, TM_UL(1735328473)); /* 31 */
  tm_md5_gg ( b, c, d, a, inPtr[12], TM_MD5_S24, TM_UL(2368359562)); /* 32 */

  /* Round 3 */
#define TM_MD5_S31 4
#define TM_MD5_S32 11
#define TM_MD5_S33 16
#define TM_MD5_S34 23
  tm_md5_hh ( a, b, c, d, inPtr[ 5], TM_MD5_S31, TM_UL(4294588738)); /* 33 */
  tm_md5_hh ( d, a, b, c, inPtr[ 8], TM_MD5_S32, TM_UL(2272392833)); /* 34 */
  tm_md5_hh ( c, d, a, b, inPtr[11], TM_MD5_S33, TM_UL(1839030562)); /* 35 */
  tm_md5_hh ( b, c, d, a, inPtr[14], TM_MD5_S34, TM_UL(4259657740)); /* 36 */
  tm_md5_hh ( a, b, c, d, inPtr[ 1], TM_MD5_S31, TM_UL(2763975236)); /* 37 */
  tm_md5_hh ( d, a, b, c, inPtr[ 4], TM_MD5_S32, TM_UL(1272893353)); /* 38 */
  tm_md5_hh ( c, d, a, b, inPtr[ 7], TM_MD5_S33, TM_UL(4139469664)); /* 39 */
  tm_md5_hh ( b, c, d, a, inPtr[10], TM_MD5_S34, TM_UL(3200236656)); /* 40 */
  tm_md5_hh ( a, b, c, d, inPtr[13], TM_MD5_S31,  TM_UL(681279174)); /* 41 */
  tm_md5_hh ( d, a, b, c, inPtr[ 0], TM_MD5_S32, TM_UL(3936430074)); /* 42 */
  tm_md5_hh ( c, d, a, b, inPtr[ 3], TM_MD5_S33, TM_UL(3572445317)); /* 43 */
  tm_md5_hh ( b, c, d, a, inPtr[ 6], TM_MD5_S34,   TM_UL(76029189)); /* 44 */
  tm_md5_hh ( a, b, c, d, inPtr[ 9], TM_MD5_S31, TM_UL(3654602809)); /* 45 */
  tm_md5_hh ( d, a, b, c, inPtr[12], TM_MD5_S32, TM_UL(3873151461)); /* 46 */
  tm_md5_hh ( c, d, a, b, inPtr[15], TM_MD5_S33,  TM_UL(530742520)); /* 47 */
  tm_md5_hh ( b, c, d, a, inPtr[ 2], TM_MD5_S34, TM_UL(3299628645)); /* 48 */

  /* Round 4 */
#define TM_MD5_S41 6
#define TM_MD5_S42 10
#define TM_MD5_S43 15
#define TM_MD5_S44 21
  tm_md5_ii ( a, b, c, d, inPtr[ 0], TM_MD5_S41, TM_UL(4096336452)); /* 49 */
  tm_md5_ii ( d, a, b, c, inPtr[ 7], TM_MD5_S42, TM_UL(1126891415)); /* 50 */
  tm_md5_ii ( c, d, a, b, inPtr[14], TM_MD5_S43, TM_UL(2878612391)); /* 51 */
  tm_md5_ii ( b, c, d, a, inPtr[ 5], TM_MD5_S44, TM_UL(4237533241)); /* 52 */
  tm_md5_ii ( a, b, c, d, inPtr[12], TM_MD5_S41, TM_UL(1700485571)); /* 53 */
  tm_md5_ii ( d, a, b, c, inPtr[ 3], TM_MD5_S42, TM_UL(2399980690)); /* 54 */
  tm_md5_ii ( c, d, a, b, inPtr[10], TM_MD5_S43, TM_UL(4293915773)); /* 55 */
  tm_md5_ii ( b, c, d, a, inPtr[ 1], TM_MD5_S44, TM_UL(2240044497)); /* 56 */
  tm_md5_ii ( a, b, c, d, inPtr[ 8], TM_MD5_S41, TM_UL(1873313359)); /* 57 */
  tm_md5_ii ( d, a, b, c, inPtr[15], TM_MD5_S42, TM_UL(4264355552)); /* 58 */
  tm_md5_ii ( c, d, a, b, inPtr[ 6], TM_MD5_S43, TM_UL(2734768916)); /* 59 */
  tm_md5_ii ( b, c, d, a, inPtr[13], TM_MD5_S44, TM_UL(1309151649)); /* 60 */
  tm_md5_ii ( a, b, c, d, inPtr[ 4], TM_MD5_S41, TM_UL(4149444226)); /* 61 */
  tm_md5_ii ( d, a, b, c, inPtr[11], TM_MD5_S42, TM_UL(3174756917)); /* 62 */
  tm_md5_ii ( c, d, a, b, inPtr[ 2], TM_MD5_S43,  TM_UL(718787259)); /* 63 */
  tm_md5_ii ( b, c, d, a, inPtr[ 9], TM_MD5_S44, TM_UL(3951481745)); /* 64 */

  bufPtr[0] += a;
  bufPtr[1] += b;
  bufPtr[2] += c;
  bufPtr[3] += d;
}


/*
 ***********************************************************************
 ** End of md5.c                                                      **
 ******************************** (cut) ********************************
 */
