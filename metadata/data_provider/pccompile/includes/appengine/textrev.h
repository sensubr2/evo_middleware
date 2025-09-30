/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Text reversal Module								  *
*  File Name           :  TextRev.h			                                  *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG Text reversal			  *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.0  $$Author:   ramarajb  $$Date:   Apr 13 2006 14:36:52  $ *
*                                                                             *
******************************************************************************/
#ifndef _TEXT_REV_H_
#define _TEXT_REV_H_

typedef UBYTE CBidiType;
typedef UBYTE K_CODEPAGE;
typedef UBYTE TCHAR;
typedef UBYTE K_LANG;

#define MAX_STR_LEN (256)

#define LANG_HEBREW 1
#define LANG_ARABIC 2
#define KCP_HEBREW  1

#ifndef _ASSERT
#define _ASSERT(x) 
#endif
#define L2V_STATIC_CAST(type, x) (type) x


#define BTUninitialized  0		/* NULL */
#define BTDeleted  1			/* Deleted */
/* It is important that unitialized is 0 and deleted is 1 since */
/* I check that a node "exists" if is > BTDeleted */
#define BTIsStrongMask  64		/* if bit is set then char is strong */
#define BTStrongLeft  64		/* for left first bit is clear */
#define BTStrongRight  65		/* for right first bit is set */
#define BTStrongMask	 65		/* To extract BTStrongLeft/BTStrongRight */
#define BTIsNumberMask  32		/* if bit is set then is number */
#define BTEuropeanNumber  32	/* if bit 0 is clear, European */
#define BTArabicNumber  33		/* if bit 0 is set, Arabic */
#define BTNumberMask	 33		/* To extract ArabicNum/EuropeanNum */
#define BTNumberSeparator  16	/* NumberSeparator is European & Common Number Separator */
#define BTNumberTerminator  17	/* European Number Terminator */
#define BTNeutral	 18
#define BTBlockSeparator  19
#define BTSegmentSeparator  20




/* An empty range is specified by nStart = nEnd + 1 */
#define AssertValidRange(nStart, nEnd) _ASSERT((nStart >= 0) && (nStart <= (nEnd + 1)) && (nEnd < f_nLogBufLen));

	/* Input: */
	/* lpsLogBuf: buffer of text (not necessarily null-terminated).   */
	/*			  Lines are separated by /n or /r */
	/*			  No context is carried from line to line. */
	/* nlogBufLen:  if >= 0, number of chars of text (not including null-terminator) */
	/*				if == -1, assume lpInBuf is a Null terminated string and */
	/*					use its length */
	/* bRTL: Reading order is right to left? */
	/* nVisBufMaxLen: maximum length of buffer.  Size of Buffer must be */
	/*		nVisBufMaxLen + 1 since this does not include null-terminator */
	/* 		if 0, routine will return length of of buffer required and will not */
	/*		not write to the output buffers */
	/* Output: */
	/* lpszVisBuf: null-terminated visual copy of text.  This means in the font codes instead of  */
	/*		   code page codes.  Also, in visual order and with correct ligatures. */
	/*		   See comments at top of l2vbidi.cpp, l2vshape.cpp, l2vligat.cpp for */
	/*		   more in depth descriptions of what each of these means. */
	/* pnVisBufLen: length of output string not including null terminator. */
	/* It also swaps mirrored character (section 4.7) in inBuf. */
void TEXTREV_ReverseText(UBYTE * lpsLogBuf, int nLogBufLen,
	BOOLEAN bRTL, UBYTE *lpszVisBuf, int nVisBufMaxLen, int *pnVisBufLen);


extern int TEXTFMT_ReverseHebrewText (UBYTE *in_string, UBYTE *out_string, USHORT out_str_length, BOOLEAN right_to_left);
extern int TEXTFMT_ProcessArabicText (UBYTE *in_string, UBYTE *out_string, USHORT out_str_length, BOOLEAN right_to_left);
extern int TEXTFMT_ReverseArabicText (UBYTE *in_string, UBYTE *out_string, USHORT out_str_length, BOOLEAN right_to_left);
	

#endif /* _TEXT_REV_H_ */

