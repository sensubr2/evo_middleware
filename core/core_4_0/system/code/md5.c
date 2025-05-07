/*****************************************************************************
*  Copyright (c) 1998  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : 
*  Task/Module Name    : System
*  File Name           : md5.c
*  Author              : Vimaladhithan Krishnan
*  Originated          : 
*
*  Description         :Used by Treck and CI-Casm Modules

******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   convend  $$Date:   Oct 29 2004 16:10:42  $
*
******************************************************************************/
#include "type.h"
#include "md5.h"
#include "apitype.h"
#include "ca_core.h"

/* Define unreferenced macro for PC-LINT compile error suppression */
#ifdef TM_LINT
LINT_UNREF_MACRO(UL)
#endif/* TM_LINT */

/* forward declaration */
static void Md5Transform (ULONG *bufPtr, ULONG *inPtr);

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
ULONG md5_f(ULONG x, ULONG y, ULONG z)
{
  return (((x) & (y)) | ((~x) & (z)));
}
ULONG md5_g(ULONG x, ULONG y, ULONG z)
{
  return (((x) & (z)) | ((y) & (~z)));
}
ULONG md5_h(ULONG x, ULONG y, ULONG z)
{
  return ((x) ^ (y) ^ (z));
}
ULONG md5_i(ULONG x, ULONG y, ULONG z)
{
  return ((y) ^ ((x) | (~z)));
}
#else
/* TP3_DCU and all none ST20 compilers */
#define md5_f(x, y, z) (((x) & (y)) | ((~x) & (z)))
#define md5_g(x, y, z) (((x) & (z)) | ((y) & (~z)))
#define md5_h(x, y, z) ((x) ^ (y) ^ (z))
#define md5_i(x, y, z) ((y) ^ ((x) | (~z)))
#endif

/* md5_rotate_left rotates x left n bits */
#define md5_rotate_left(x, n) (((x) << (n)) | ((x) >> (32-(n))))

/* md5_ff, md5_gg, md5_hh, and md5_ii transformations for rounds 1, 2, 3, and 4 */
/* Rotation is separate from addition to prevent recomputation */
#define md5_ff(a, b, c, d, x, s, ac) \
  {(a) += md5_f ((b), (c), (d)) + (x) + (ULONG)(ac); \
   (a) = md5_rotate_left ((a), (s)); \
   (a) += (b); \
  }
#define md5_gg(a, b, c, d, x, s, ac) \
  {(a) += md5_g ((b), (c), (d)) + (x) + (ULONG)(ac); \
   (a) = md5_rotate_left ((a), (s)); \
   (a) += (b); \
  }
#define md5_hh(a, b, c, d, x, s, ac) \
  {(a) += md5_h ((b), (c), (d)) + (x) + (ULONG)(ac); \
   (a) = md5_rotate_left ((a), (s)); \
   (a) += (b); \
  }
#define md5_ii(a, b, c, d, x, s, ac) \
  {(a) += md5_i ((b), (c), (d)) + (x) + (ULONG)(ac); \
   (a) = md5_rotate_left ((a), (s)); \
   (a) += (b); \
  }

#ifdef TM_TMS320_C3_C5
#define md5_get_char_next(buffer, offset) \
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
#define md5_get_char_next(buffer, offset)  *(buffer)++;
#endif /* TM_TMS320_C3_C5 */

#ifdef __STDC__
#define UL(x)   x##U
#else
#define UL(x)   x
#endif

/* The routine tfMd5Init initializes the message-digest context
   mdContextPtr. All fields are set to zero.
 */

void Md5Init (void* contextPtr)
{
  Md5CtxPtr mdContextPtr;
  mdContextPtr = (Md5CtxPtr)contextPtr;

  mdContextPtr->i[0] = mdContextPtr->i[1] = TM_UL(0);

  /* Load magic initialization constants.
   */
  mdContextPtr->buf[0] = TM_UL(0x67452301);
  mdContextPtr->buf[1] = TM_UL(0xefcdab89);
  mdContextPtr->buf[2] = TM_UL(0x98badcfe);
  mdContextPtr->buf[3] = TM_UL(0x10325476);
}

/*******************************************************************************
 *
 *  Function Name : CORE_Md5Init
 *  Description   : This function is a wrapper over Md5Init which will be called by CI-CASM
 *
 *  Parameters    : void * contextPtr
 *
 *  Returns       : void
 *
 ******************************************************************************/

void CORE_Md5Init (void* contextPtr)
{
	Md5Init(contextPtr);
}

void tfMd5Init (void* contextPtr)
{
	Md5Init(contextPtr);
}

/* The routine tfMd5Update updates the message-digest context to
   account for the presence of each of the characters inBufPtr[0..inLen-1]
   in the message whose digest is being computed.
 */


void Md5Update (void* contextPtr, UBYTE* inBufPtr, LONG inLen, ULONG offset)
{
  ULONG in[16];
  LONG mdi;
  ULONG i, ii;
  Md5CtxPtr mdContextPtr;

  mdContextPtr = (Md5CtxPtr)contextPtr;

  /* compute number of bytes mod 64 */
  mdi = (LONG)((mdContextPtr->i[0] >> 3) & 0x3F);

  /* update number of bits */
  if ((mdContextPtr->i[0] + ((ULONG)inLen << 3)) < mdContextPtr->i[0])
    mdContextPtr->i[1]++;
  mdContextPtr->i[0] += ((ULONG)inLen << 3);
  mdContextPtr->i[1] += ((ULONG)inLen >> 29);

  while (inLen--) {
    /* add new character to buffer, increment mdi */
      if(offset==9) {
          mdContextPtr->in[mdi++] = *inBufPtr++;
      }
      else
      {
          mdContextPtr->in[mdi++] = md5_get_char_next(inBufPtr,offset);
      }

    /* transform if necessary */
    if (mdi == 0x40) {
      for (i = 0, ii = 0; i < 16; i++, ii += 4)
        in[i] = (((ULONG)mdContextPtr->in[ii+3]) << 24) |
                (((ULONG)mdContextPtr->in[ii+2]) << 16) |
                (((ULONG)mdContextPtr->in[ii+1]) << 8) |
                ((ULONG)mdContextPtr->in[ii]);
      Md5Transform (mdContextPtr->buf, in);
      mdi = 0;
    }
  }
}

/*******************************************************************************
 *
 *  Function Name : CORE_Md5Update
 *  Description   : This function is a wrapper over Md5Update which will be called by CI-CASM
 *
 *  Parameters   : void * contextPtr
 *			   : UBYTE* inBufPtr
 *			   : LONG inLen
 *			   : ULONG offset
 *
 *  Returns        : void
 *
 ******************************************************************************/
void CORE_Md5Update (void* contextPtr, UBYTE* inBufPtr, LONG inLen, ULONG offset)
{
	Md5Update (contextPtr, inBufPtr, inLen, offset);
}

void tfMd5Update (void* contextPtr, UBYTE* inBufPtr, LONG inLen, ULONG offset)
{
	Md5Update (contextPtr, inBufPtr, inLen, offset);
}

/* The routine MD5Final terminates the message-digest computation and
   ends with the desired message digest in digestPtr[0...15].
 */


void Md5Final (UBYTE* digestPtr, void * contextPtr)
{
  ULONG in[16];
  LONG mdi;
  ULONG i, ii;
  ULONG padLen;

  Md5CtxPtr mdContextPtr;
  mdContextPtr = (Md5CtxPtr)contextPtr;

  /* save number of bits */
  in[14] = mdContextPtr->i[0];
  in[15] = mdContextPtr->i[1];

  /* compute number of bytes mod 64 */
  mdi = (LONG)((mdContextPtr->i[0] >> 3) & 0x3F);

  /* pad out to 56 mod 64 */
  padLen = (ULONG)((mdi < 56) ? (56 - mdi) : (120 - mdi));
  Md5Update ((void*)mdContextPtr, (UBYTE *)tlPadding, (USHORT)padLen, 9);

  /* append length in bits and transform */
  for (i = 0, ii = 0; i < 14; i++, ii += 4)
    in[i] = (((ULONG)mdContextPtr->in[ii+3]) << 24) |
            (((ULONG)mdContextPtr->in[ii+2]) << 16) |
            (((ULONG)mdContextPtr->in[ii+1]) << 8) |
            ((ULONG)mdContextPtr->in[ii]);
  Md5Transform (mdContextPtr->buf, in);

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


/*******************************************************************************
 *
 *  Function Name : CORE_Md5Update
 *  Description   : This function is a wrapper over Md5Update which will be called by CI-CASM
 *
 *  Parameters   : UBYTE* digestPtr
 *			   : void * contextPtr
 *
 *  Returns        : void
 *
 ******************************************************************************/

void CORE_Md5Final (UBYTE* digestPtr, void * contextPtr)
{
	Md5Final (digestPtr, contextPtr);
}


void tfMd5Final (UBYTE* digestPtr, void * contextPtr)
{
	Md5Final (digestPtr, contextPtr);
}

/* 
 * Basic MD5 step. tfMd5Transforms bufPtr based on inPtr.
 */
static void Md5Transform (ULONG* bufPtr, 
                            ULONG* inPtr)
{
  ULONG a = bufPtr[0], b = bufPtr[1], c = bufPtr[2], d = bufPtr[3];

  /* Round 1 */
#define MD5_S11 7
#define MD5_S12 12
#define MD5_S13 17
#define MD5_S14 22
  md5_ff ( a, b, c, d, inPtr[ 0], MD5_S11, TM_UL(3614090360)); /* 1 */
  md5_ff ( d, a, b, c, inPtr[ 1], MD5_S12, TM_UL(3905402710)); /* 2 */
  md5_ff ( c, d, a, b, inPtr[ 2], MD5_S13,  TM_UL(606105819)); /* 3 */
  md5_ff ( b, c, d, a, inPtr[ 3], MD5_S14, TM_UL(3250441966)); /* 4 */
  md5_ff ( a, b, c, d, inPtr[ 4], MD5_S11, TM_UL(4118548399)); /* 5 */
  md5_ff ( d, a, b, c, inPtr[ 5], MD5_S12, TM_UL(1200080426)); /* 6 */
  md5_ff ( c, d, a, b, inPtr[ 6], MD5_S13, TM_UL(2821735955)); /* 7 */
  md5_ff ( b, c, d, a, inPtr[ 7], MD5_S14, TM_UL(4249261313)); /* 8 */
  md5_ff ( a, b, c, d, inPtr[ 8], MD5_S11, TM_UL(1770035416)); /* 9 */
  md5_ff ( d, a, b, c, inPtr[ 9], MD5_S12, TM_UL(2336552879)); /* 10 */
  md5_ff ( c, d, a, b, inPtr[10], MD5_S13, TM_UL(4294925233)); /* 11 */
  md5_ff ( b, c, d, a, inPtr[11], MD5_S14, TM_UL(2304563134)); /* 12 */
  md5_ff ( a, b, c, d, inPtr[12], MD5_S11, TM_UL(1804603682)); /* 13 */
  md5_ff ( d, a, b, c, inPtr[13], MD5_S12, TM_UL(4254626195)); /* 14 */
  md5_ff ( c, d, a, b, inPtr[14], MD5_S13, TM_UL(2792965006)); /* 15 */
  md5_ff ( b, c, d, a, inPtr[15], MD5_S14, TM_UL(1236535329)); /* 16 */

  /* Round 2 */
#define MD5_S21 5
#define MD5_S22 9
#define MD5_S23 14
#define MD5_S24 20
  md5_gg ( a, b, c, d, inPtr[ 1], MD5_S21, TM_UL(4129170786)); /* 17 */
  md5_gg ( d, a, b, c, inPtr[ 6], MD5_S22, TM_UL(3225465664)); /* 18 */
  md5_gg ( c, d, a, b, inPtr[11], MD5_S23, TM_UL(643717713)); /* 19 */
  md5_gg ( b, c, d, a, inPtr[ 0], MD5_S24, TM_UL(3921069994)); /* 20 */
  md5_gg ( a, b, c, d, inPtr[ 5], MD5_S21, TM_UL(3593408605)); /* 21 */
  md5_gg ( d, a, b, c, inPtr[10], MD5_S22, TM_UL(38016083)); /* 22 */
  md5_gg ( c, d, a, b, inPtr[15], MD5_S23, TM_UL(3634488961)); /* 23 */
  md5_gg ( b, c, d, a, inPtr[ 4], MD5_S24, TM_UL(3889429448)); /* 24 */
  md5_gg ( a, b, c, d, inPtr[ 9], MD5_S21, TM_UL(568446438)); /* 25 */
  md5_gg ( d, a, b, c, inPtr[14], MD5_S22, TM_UL(3275163606)); /* 26 */
  md5_gg ( c, d, a, b, inPtr[ 3], MD5_S23, TM_UL(4107603335)); /* 27 */
  md5_gg ( b, c, d, a, inPtr[ 8], MD5_S24, TM_UL(1163531501)); /* 28 */
  md5_gg ( a, b, c, d, inPtr[13], MD5_S21, TM_UL(2850285829)); /* 29 */
  md5_gg ( d, a, b, c, inPtr[ 2], MD5_S22, TM_UL(4243563512)); /* 30 */
  md5_gg ( c, d, a, b, inPtr[ 7], MD5_S23, TM_UL(1735328473)); /* 31 */
  md5_gg ( b, c, d, a, inPtr[12], MD5_S24, TM_UL(2368359562)); /* 32 */

  /* Round 3 */
#define MD5_S31 4
#define MD5_S32 11
#define MD5_S33 16
#define MD5_S34 23
  md5_hh ( a, b, c, d, inPtr[ 5], MD5_S31, TM_UL(4294588738)); /* 33 */
  md5_hh ( d, a, b, c, inPtr[ 8], MD5_S32, TM_UL(2272392833)); /* 34 */
  md5_hh ( c, d, a, b, inPtr[11], MD5_S33, TM_UL(1839030562)); /* 35 */
  md5_hh ( b, c, d, a, inPtr[14], MD5_S34, TM_UL(4259657740)); /* 36 */
  md5_hh ( a, b, c, d, inPtr[ 1], MD5_S31, TM_UL(2763975236)); /* 37 */
  md5_hh ( d, a, b, c, inPtr[ 4], MD5_S32, TM_UL(1272893353)); /* 38 */
  md5_hh ( c, d, a, b, inPtr[ 7], MD5_S33, TM_UL(4139469664)); /* 39 */
  md5_hh ( b, c, d, a, inPtr[10], MD5_S34, TM_UL(3200236656)); /* 40 */
  md5_hh ( a, b, c, d, inPtr[13], MD5_S31,  TM_UL(681279174)); /* 41 */
  md5_hh ( d, a, b, c, inPtr[ 0], MD5_S32, TM_UL(3936430074)); /* 42 */
  md5_hh ( c, d, a, b, inPtr[ 3], MD5_S33, TM_UL(3572445317)); /* 43 */
  md5_hh ( b, c, d, a, inPtr[ 6], MD5_S34,   TM_UL(76029189)); /* 44 */
  md5_hh ( a, b, c, d, inPtr[ 9], MD5_S31, TM_UL(3654602809)); /* 45 */
  md5_hh ( d, a, b, c, inPtr[12], MD5_S32, TM_UL(3873151461)); /* 46 */
  md5_hh ( c, d, a, b, inPtr[15], MD5_S33,  TM_UL(530742520)); /* 47 */
  md5_hh ( b, c, d, a, inPtr[ 2], MD5_S34, TM_UL(3299628645)); /* 48 */

  /* Round 4 */
#define MD5_S41 6
#define MD5_S42 10
#define MD5_S43 15
#define MD5_S44 21
  md5_ii ( a, b, c, d, inPtr[ 0], MD5_S41, TM_UL(4096336452)); /* 49 */
  md5_ii ( d, a, b, c, inPtr[ 7], MD5_S42, TM_UL(1126891415)); /* 50 */
  md5_ii ( c, d, a, b, inPtr[14], MD5_S43, TM_UL(2878612391)); /* 51 */
  md5_ii ( b, c, d, a, inPtr[ 5], MD5_S44, TM_UL(4237533241)); /* 52 */
  md5_ii ( a, b, c, d, inPtr[12], MD5_S41, TM_UL(1700485571)); /* 53 */
  md5_ii ( d, a, b, c, inPtr[ 3], MD5_S42, TM_UL(2399980690)); /* 54 */
  md5_ii ( c, d, a, b, inPtr[10], MD5_S43, TM_UL(4293915773)); /* 55 */
  md5_ii ( b, c, d, a, inPtr[ 1], MD5_S44, TM_UL(2240044497)); /* 56 */
  md5_ii ( a, b, c, d, inPtr[ 8], MD5_S41, TM_UL(1873313359)); /* 57 */
  md5_ii ( d, a, b, c, inPtr[15], MD5_S42, TM_UL(4264355552)); /* 58 */
  md5_ii ( c, d, a, b, inPtr[ 6], MD5_S43, TM_UL(2734768916)); /* 59 */
  md5_ii ( b, c, d, a, inPtr[13], MD5_S44, TM_UL(1309151649)); /* 60 */
  md5_ii ( a, b, c, d, inPtr[ 4], MD5_S41, TM_UL(4149444226)); /* 61 */
  md5_ii ( d, a, b, c, inPtr[11], MD5_S42, TM_UL(3174756917)); /* 62 */
  md5_ii ( c, d, a, b, inPtr[ 2], MD5_S43,  TM_UL(718787259)); /* 63 */
  md5_ii ( b, c, d, a, inPtr[ 9], MD5_S44, TM_UL(3951481745)); /* 64 */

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
