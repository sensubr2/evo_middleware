/*                                                                      */
/* INLINES.H - contains inline functions                                */
/*                                                                      */
/* EBS - RTIP                                                           */
/*                                                                      */
/* Copyright Peter Van Oudenaren , 1993                                 */
/* All rights reserved.                                                 */
/* This code may not be redistributed in source or linkable object form */
/* without the consent of its author.                                   */
/*                                                                      */

#ifndef __INLINES__
#define __INLINES__ 1
#if (INLINE_SUPPORT)

typedef union
{
  word  wd;
  byte  by[2];
} UN_WORD;

/* ********************************************************************
 * Converts word in network order (big-endian) 
 * to host order (either-endian).
 * ********************************************************************/
static INLINE word net2hs(word w)
{
  return (((UN_WORD *)(&w))->by[0] << 8) | ((UN_WORD *)(&w))->by[1];
}

/* ********************************************************************
 * Converts word in host order (either-endian) 
 * to network order (big-endian).
 * ********************************************************************/
static INLINE word hs2net(word w)
{
  return (((UN_WORD *)(&w))->by[0] << 8) | ((UN_WORD *)(&w))->by[1];
}


/* ********************************************************************   */
/* Memory set,compare routines                                            */
/* ********************************************************************   */

/* ********************************************************************   */
/* memset function that takes far pointers regardless of model            */
#ifndef tc_memset
INLINE void tc_memset(PFBYTE p, byte b, int n)                      /*__fn__*/
{int i;  for(i=0; i < n; i++) *p++=b;}
#endif

/* ********************************************************************   */
/* compare function that takes far pointers regardless of model           */
#ifndef tc_comparen
INLINE BOOLEAN tc_comparen(PFCBYTE a, PFCBYTE b, int n)            /*__fn__*/
{int i;  for (i=0; i < n; i++) if (*a++!=*b++) return(FALSE); return(TRUE);}
#endif

/* ********************************************************************   */
/* compare function that takes far pointers regardless of model           */
#ifndef tc_movebytes
INLINE void tc_movebytes(PFBYTE to, PFBYTE fr, dword n)            /*__fn__*/
{dword i;  for (i=0; i < n; i++) *to++=*fr++;}
#endif

#endif      /* INLINE_SUPPORT */

#endif      /* __INLINES__  */
