/*****************************************************************************
*  Copyright (c) 1999  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  IKONIC APPLICATION
*  Task/Module Name    :  
*  File Name           :  l2v.h
*  Author              :  
*  Originated          :  07/10/97 14:52:50
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   ramarajb  $$Date:   Apr 13 2006 14:36:50  $
*
******************************************************************************/

#ifndef L2V_H_INCLUDED
#define L2V_H_INCLUDED

#define NDS_VERSION	1


#define LANG_HEBREW 1
#define LANG_ARABIC 2

#define KCP_HEBREW  1
#define KCP_ARABIC  2

#define KCP_MSW_ARABIC_SIMPF 4

#define MAX_LEN 512

#define K_ISDIACRITIC_FONT(c)  ((c) >= 0xC4  &&  (c) <= 0xDF)
#define K_ISDIACRITIC_A(c)    ((c) >= 0xF0  &&  (c) <= 0xFA)
#define IS_SIMP_LAM_ALIF(c)  ((c)==0xBC || (c)==0xBE || (c)==0xC0 || (c)==0xC2)

#define L2V_STATIC_CAST(type, x) (type) x

#define TRUE 1
#define FALSE 0

#define NUL 0

#if NDS_VERSION

#define  NDS_NEWLINE(c)	 ((c)==0x8AE0 || (c)==0x8BE1 || (c)==0x8CE1 || (c)==0x8DE1 || (c)==0x8EE1)
#define LITTLE_ENDIAN  0
		
#else

#define LITTLE_ENDIAN  1

#endif

#define LITTLE_ENDIAN  0

#if LITTLE_ENDIAN
#define HIBYTE(W)  (((W) >> 8) & 0xFF)
#define LOBYTE(W)  ((W) & 0xFF)
#define MAKEWORD(a, b)  ((WORD)(((G_BYTE)(a)) | ((WORD)((G_BYTE)(b))) << 8))
#else
#define LOBYTE(W)  (((W) >> 8) & 0xFF)
#define HIBYTE(W)  ((W) & 0xFF)
#define MAKEWORD(a, b)  ((WORD)(((G_BYTE)(b)) | ((WORD)((G_BYTE)(a))) << 8))
#endif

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



/* determine number of elements in an array (not bytes) */
#define _countof(array) (sizeof(array)/sizeof(array[0]))

BOOL IsValid(CBidiType bt);
BOOL IsStrong(CBidiType bt);
BOOL IsStrongLeft(CBidiType bt);
BOOL IsStrongRight(CBidiType bt) ;
BOOL IsNeutral(CBidiType bt) ;
BOOL IsNumberSeparator(CBidiType bt);
BOOL IsNumberTerminator(CBidiType bt);
BOOL IsNumber(CBidiType bt);
BOOL IsArabicNumber(CBidiType bt);
BOOL IsEuropeanNumber(CBidiType bt);
BOOL IsSegmentSeparator(CBidiType bt);
BOOL IsDeleted(CBidiType bt) ;
void SetNeutral(CBidiType *pbt);
void SetArabicNumber(CBidiType *pbt);
void SetStrongLeft(CBidiType *pbt);
void SetStrongRight(CBidiType *pbt);
void SetStrong(CBidiType *pbt, BOOL bRTL);
void SetDeleted(CBidiType *pbt);
void SetNumberSeparator(CBidiType *pbt);
void SetHebrew(CBidiType *pbt, int c);
void SetArabic(CBidiType *pbt, int c);
void DoDeletes(void);


BOOL IsOutputVisualBuf(void);
void PutVisualChar(WCHAR c);
void SetVisualLen(int nLen);
void TerminateVisualBuf(void);
int GetLeftInVisualBuf(void);
BOOL IsOutputFontPageBuf(void) ;
void PutFontPage(K_CODEPAGE cp);
int GetLogicalLen(void);
void IncrementVisualLen(int nInc) ;
void SetLine(int nStart, int nEnd);
void DecrementLineEnd(int nDec);
int GetLineStart(void);
int GetLineEnd(void);
BOOL IsLanguageArabic(void) ;
BOOL IsArabicFont(int i) ;
void SetIsArabicFont(int i);
void SetBidiType(int i, int c);
void SetImplicitLevel(int i, int lev) ;
G_BYTE GetImplicitLevel(int i) ;
BOOL IsLineSeparator(WCHAR c) ;
BOOL IsEmbeddedLevelRTL(int i);
void L2VLine(int nStart, int nEnd);
void BidiResolveSegmentSeparatorsInLine(void);
void BidiResolveWeakTypesInLine(void);
void BidiResolveNeutralTypesInLine(void);
void BidiResolveImplicitLevelsInLine(void);
void BidiExchangeMirroredCharsInLine(void);
void BidiReorderResolvedLevelsInLine(void);
void BidiDeleteDirectionalMarksInLine(void);
void OutputLine(void);
void ReverseVisualOrder(int nStart, int nEnd);
int GetMaxImplicitLevelInLine(void);
int GetChar(int i) ;
void SetChar(int i, int c);
int GetLogChar(int i);
int GetVisualIndex(int i) ;
void SetVisualIndex(int i, int nIndex);
BOOL IsHebrewOrArabic(int i) ;
BOOL IsArabic(int i) ;
BOOL IsReadingOrderRTL(void) ;
BOOL IsLanguageHebrew(void) ;
void DeleteChar(int i);
BOOL IsEven(int i) ;
BOOL IsOdd(int i)  ;
void SetLogBufLen(int nlen);
void SetLogBuf(char *lpsLogBuf);
CBidiType GetTheBidiType(int i);	

void LigateLine(void);

#endif /* L2V_H_INCLUDED */


