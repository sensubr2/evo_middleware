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
*  File Name           :  l2vbidi.c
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
*  $Revision:   1.2  $$Author:   surendras  $$Date:   Aug 29 2006 18:21:42  $
*
******************************************************************************/

/* This file implements the algorithm for turning a string */
/* in logical order to a string in visual order.  Logical order means the order */
/* in which a string was typed in.  Visual order corresponds to the left to right */
/* order in which the chars will be displayed.  Hence, the visual order of a string */
/* in a right-to-left language like Hebrew is the opposite of the logical order while */
/* a string in left-to-right language like English has visual order identical to  */
/* its logical order.  The complication comes when you have a string with both a */
/* r-to-l language and a l-to-r language. */
/* */


#define LVBIDI  1

#include <string.h>

#include "type.h"
#include "apitype.h"
#include "textrev.h"
#include "language.h"
#include "l2v.h"


/* An empty range is specified by nStart = nEnd + 1 */
#define AssertRangeValid(nStart, nEnd) _ASSERT((nStart >= 0) && (nStart <= (nEnd + 1)) && (nEnd < m_nLogBufLen));
#define GetBidirectionalType(i)   (m_pBidiType[i])

CBidiType m_pBidiType[MAX_LEN]; /* Parallel array to m_pLogBuf.  m_pBidiType[i] is BidiType of m_pLogBuf[i] */
G_BYTE m_pImplicitLevel[MAX_LEN]; /* Parallel array to m_pLogBuf.  m_pImplicitLevel[i] is Implicit Level of m_pLogBuf[i] */
TCHAR m_pLogBuf[MAX_LEN];       /* This contains chars entirely in Logical encoding and order */
                        /* The only changes this will have against the beginning is that */
                        /* chars can get deleted */
TCHAR m_pLVBuf[MAX_LEN];            /* This is an intermediate working buffer.  It will get changed as */
                        /* as the algorithm progresses but it will order maintain an order */
                        /* such that m_pLVBuf[i] corresponds to m_pLogBuf[i] */
                        /* It is needed for Arabic Shaping and Ligature in which characters */
                        /* will be replaced with their font char equivalents but the algorithm */
                        /* also requires the use of the CodePage chars. */
long m_pVisualOrder[MAX_LEN];   /* Expresses visual order */
                            /* m_pLVBuf[m_pVisualOrder[i]] is ith char in visual buffer */
BOOL m_bRTL;        /* Is reading order right to left */
int m_nLogBufLen;       /* Length of logical buffer */
    
int m_nVisBufMaxLen;     /* Maximum length of visual buf (without NULL terminator) */
WCHAR * m_pVisBuf; /* output visual buf */
int *  m_pnVisBufLen;   /* length of visual buf (set at end) */
WCHAR * m_pVisBufIn;        /* where to put next visual char */
G_BYTE * m_pCP;/* output FontPage buffer */
G_BYTE * m_pCPIn;    /* where to put next FontPage */
WCHAR * m_wlpsLogBuf;

BOOL m_bWriteOutputToBufs;      /* should output be written to buffers */
BOOL m_bWriteOutputToFontPageBuf;/* should output be written to Font Page Buffer */


    
/* If the character is mirrored, returns mirrored char else returns same char */
int GetMirroredChar(int c);

    /* Logical To Visualize Line starting at nStart and ending and including nEnd */
void L2VLine(int nStart, int nEnd);
void BidiResolveSegmentSeparatorsInLine(void);
void BidiResolveWeakTypesInLine(void);
void BidiResolveNeutralTypesInLine(void);
void BidiResolveImplicitLevelsInLine(void);
void BidiExchangeMirroredCharsInLine(void);
void BidiReorderResolvedLevelsInLine(void);
void BidiDeleteDirectionalMarksInLine(void);

void OutputLine(void);  /* Writes Bidi Line to VisualBuf */
                    /* Called after all processing on line is over */

TCHAR Arabic_w2c(WCHAR w);

    /* Used for Bidi */
    /* Reverse Visual Order of chars [nStart, nEnd] */
    /* i.e. m_pVisualIndex[nStart], m_pVisualIndex[nStart + 1],...,m_pVisualIndex[nEnd] ->  */
    /*      m_pVisualIndex[nEnd],...,m_pVisualIndex[nStart + 1],m_pVisualIndex[nStart] */
void ReverseVisualOrder(int nStart, int nEnd);


int GetMaxImplicitLevelInLine(void);
WCHAR GetWChar(int i);
void SetWChar(int i, WCHAR w);

TCHAR SimpArb_font2code[256] = {
    0,              /* 0x00 */
    0,              /* 0x01 */
    0,              /* 0x02 */
    0,              /* 0x03 */
    0,              /* 0x04 */
    0,              /* 0x05 */
    0,              /* 0x06 */
    0,              /* 0x07 */
    0,              /* 0x08 */
    0,              /* 0x09 */
    0,              /* 0x0A */
    0,              /* 0x0B */
    0,              /* 0x0C */
    0,              /* 0x0D */
    0,              /* 0x0E */
    0,              /* 0x0F */
    0,              /* 0x10 */
    0,              /* 0x11 */
    0,              /* 0x12 */
    0,              /* 0x13 */
    0,              /* 0x14 */
    0,              /* 0x15 */
    0,              /* 0x16 */
    0,              /* 0x17 */
    0,              /* 0x18 */
    0,              /* 0x19 */
    0,              /* 0x1A */
    0,              /* 0x1B */
    0,              /* 0x1C */
    0,              /* 0x1D */
    0,              /* 0x1E */
    0,              /* 0x1F */
    0,              /* 0x20 */
    0,              /* 0x21 */
    0,              /* 0x22 */
    0,              /* 0x23 */
    0,              /* 0x24 */
    0,              /* 0x25 */
    0,              /* 0x26 */
    0,              /* 0x27 */
    0,              /* 0x28 */
    0,              /* 0x29 */
    0,              /* 0x2A */
    0,              /* 0x2B */
    0,              /* 0x2C */
    0,              /* 0x2D */
    0,              /* 0x2E */
    0,              /* 0x2F */
    0,              /* 0x30 */
    0,              /* 0x31 */
    0,              /* 0x32 */
    0,              /* 0x33 */
    0,              /* 0x34 */
    0,              /* 0x35 */
    0,              /* 0x36 */
    0,              /* 0x37 */
    0,              /* 0x38 */
    0,              /* 0x39 */
    0,              /* 0x3A */
    0,              /* 0x3B */
    0,              /* 0x3C */
    0,              /* 0x3D */
    0,              /* 0x3E */
    0,              /* 0x3F */
    0,              /* 0x40 */
    0xC7,               /* 0x41 */
    0xC7,               /* 0x42 */
    0xC3,               /* 0x43 */
    0xC3,               /* 0x44 */
    0xC2,               /* 0x45 */
    0xC2,               /* 0x46 */
    0xC5,               /* 0x47 */
    0xC5,               /* 0x48 */
    0xC8,               /* 0x49 */
    0xC8,               /* 0x4A */
    0xCA,               /* 0x4B */
    0xCA,               /* 0x4C */
    0xCB,               /* 0x4D */
    0xCB,               /* 0x4E */
    0xCC,               /* 0x4F */
    0xCC,               /* 0x50 */
    0xCC,               /* 0x51 */
    0xCD,               /* 0x52 */
    0xCD,               /* 0x53 */
    0xCD,               /* 0x54 */
    0xCE,               /* 0x55 */
    0xCE,               /* 0x56 */
    0xCE,               /* 0x57 */
    0xCF,               /* 0x58 */
    0xD0,               /* 0x59 */
    0xD1,               /* 0x5A */
    0,              /* 0x5B */
    0,              /* 0x5C */
    0,              /* 0x5D */
    0,              /* 0x5E */
    0,              /* 0x5F */
    0xD2,               /* 0x60 */
    0xD3,               /* 0x61 */
    0xD3,               /* 0x62 */
    0xD4,               /* 0x63 */
    0xD4,               /* 0x64 */
    0xD5,               /* 0x65 */
    0xD5,               /* 0x66 */
    0xD6,               /* 0x67 */
    0xD6,               /* 0x68 */
    0xD8,               /* 0x69 */
    0xD9,               /* 0x6A */
    0xDA,               /* 0x6B */
    0xDA,               /* 0x6C */
    0xDA,               /* 0x6D */
    0xDA,               /* 0x6E */
    0xDB,               /* 0x6F */
    0xDB,               /* 0x70 */
    0xDB,               /* 0x71 */
    0xDB,               /* 0x72 */
    0xDD,               /* 0x73 */
    0xDD,               /* 0x74 */
    0xDD,               /* 0x75 */
    0xDE,               /* 0x76 */
    0xDE,               /* 0x77 */
    0xDE,               /* 0x78 */
    0xDF,               /* 0x79 */
    0xDF,               /* 0x7A */
    0xE1,               /* 0x7B */
    0xE1,               /* 0x7C */
    0xE3,               /* 0x7D */
    0xE3,               /* 0x7E */
    0xE4,               /* 0x7F */
    0,              /* 0x80 */
    0,              /* 0x81 */
    0,              /* 0x82 */
    0,              /* 0x83 */
    0,              /* 0x84 */
    0,              /* 0x85 */
    0,              /* 0x86 */
    0,              /* 0x87 */
    0,              /* 0x88 */
    0,              /* 0x89 */
    0,              /* 0x8A */
    0,              /* 0x8B */
    0,              /* 0x8C */
    0,              /* 0x8D */
    0,              /* 0x8E */
    0,              /* 0x8F */
    0,              /* 0x90 */
    0,              /* 0x91 */
    0,              /* 0x92 */
    0,              /* 0x93 */
    0,              /* 0x94 */
    0,              /* 0x95 */
    0,              /* 0x96 */
    0,              /* 0x97 */
    0,              /* 0x98 */
    0,              /* 0x99 */
    0,              /* 0x9A */
    0,              /* 0x9B */
    0,              /* 0x9C */
    0,              /* 0x9D */
    0,              /* 0x9E */
    0,              /* 0x9F */
    0,              /* 0xA0 */
    0xE5,               /* 0xA1 */
    0xE5,               /* 0xA2 */
    0xE5,               /* 0xA3 */
    0xE5,               /* 0xA4 */
    0xE6,               /* 0xA5 */
    0xED,               /* 0xA6 */
    0xED,               /* 0xA7 */
    0xED,               /* 0xA8 */
    0xC9,               /* 0xA9 */
    0xC9,               /* 0xAA */
    0xEC,               /* 0xAB */
    0xEC,               /* 0xAC */
    0xC1,               /* 0xAD */
    0xC6,               /* 0xAE */
    0xC6,               /* 0xAF */
    0x30,               /* 0xB0 */
    0x31,               /* 0xB1 */
    0x32,               /* 0xB2 */
    0x33,               /* 0xB3 */
    0x34,               /* 0xB4 */
    0x35,               /* 0xB5 */
    0x36,               /* 0xB6 */
    0x37,               /* 0xB7 */
    0x38,               /* 0xB8 */
    0x39,               /* 0xB9 */
    0xC6,               /* 0xBA */
    0xC4,               /* 0xBB */
    0xE1,               /* 0xBC */
    0xE1,               /* 0xBD */
    0xE1,               /* 0xBE */
    0xE1,               /* 0xBF */
    0xE1,               /* 0xC0 */
    0xE1,               /* 0xC1 */
    0xE1,               /* 0xC2 */
    0xE1,               /* 0xC3 */
    0xF0,               /* 0xC4 */
    0xF0,               /* 0xC5 */
    0xF0,               /* 0xC6 */
    0xF0,               /* 0xC7 */
    0xF0,               /* 0xC8 */
    0xF0,               /* 0xC9 */
    0xF0,               /* 0xCA */
    0xF0,               /* 0xCB */
    0xF0,               /* 0xCC */
    0xF0,               /* 0xCD */
    0xF0,               /* 0xCE */
    0xF0,               /* 0xCF */
    0xF0,               /* 0xD0 */
    0xF0,               /* 0xD1 */
    0xF0,               /* 0xD2 */
    0xF0,               /* 0xD3 */
    0xF0,               /* 0xD4 */
    0xF0,               /* 0xD5 */
    0xF0,               /* 0xD6 */
    0xF0,               /* 0xD7 */
    0xF0,               /* 0xD8 */
    0xF0,               /* 0xD9 */
    0xF0,               /* 0xDA */
    0xF0,               /* 0xDB */
    0xF0,               /* 0xDC */
    0xF0,               /* 0xDD */
    0xF0,               /* 0xDE */
    0xF0,               /* 0xDF */
    0xE1,               /* 0xE0 */
    0xE4,               /* 0xE1 */
    0,              /* 0xE2 */
    0,              /* 0xE3 */
    0,              /* 0xE4 */
    0,              /* 0xE5 */
    0,              /* 0xE6 */
    0,              /* 0xE7 */
    0,              /* 0xE8 */
    0,              /* 0xE9 */
    0,              /* 0xEA */
    0,              /* 0xEB */
    0,              /* 0xEC */
    0,              /* 0xED */
    0,              /* 0xEE */
    0,              /* 0xEF */
    0,              /* 0xF0 */
    0,              /* 0xF1 */
    0,              /* 0xF2 */
    0,              /* 0xF3 */
    0,              /* 0xF4 */
    0,              /* 0xF5 */
    0,              /* 0xF6 */
    0,              /* 0xF7 */
    0,              /* 0xF8 */
    0,              /* 0xF9 */
    0,              /* 0xFA */
    0,              /* 0xFB */
    0,              /* 0xFC */
    0,              /* 0xFD */
    0,              /* 0xFE */
    0               /* 0xFF */
};


/* 0x20 - 0xBF inclusive */
#define FirstLanguageIndependentBidiTypeChar  0x0009
#define LastLanguageIndependentBidiTypeChar  0x00BF
/* Contains BidiTypes common to both Hebrew CodePages. */
static G_BYTE LanguageIndependentBidiTypes[
    LastLanguageIndependentBidiTypeChar - FirstLanguageIndependentBidiTypeChar + 1] = 
{
    BTSegmentSeparator, /* 0x09 '\t' */
    BTNeutral,          /* 0x0A */
    BTNeutral,          /* 0x0B */
    BTNeutral,          /* 0x0C */
    BTNeutral,          /* 0x0D */
    BTNeutral,          /* 0x0E */
    BTNeutral,          /* 0x0F */
    BTNeutral,          /* 0x10 */
    BTNeutral,          /* 0x11 */
    BTNeutral,          /* 0x12 */
    BTNeutral,          /* 0x13 */
    BTNeutral,          /* 0x14 */
    BTNeutral,          /* 0x15 */
    BTNeutral,          /* 0x16 */
    BTNeutral,          /* 0x17 */
    BTNeutral,          /* 0x18 */
    BTNeutral,          /* 0x19 */
    BTNeutral,          /* 0x1A */
    BTNeutral,          /* 0x1B */
    BTNeutral,          /* 0x1C */
    BTNeutral,          /* 0x1D */
    BTNeutral,          /* 0x1E */
    BTNeutral,          /* 0x1F */
    BTNeutral,          /* 0x20 space. */
    BTNeutral,          /* 0x21 '!' */
    BTNeutral,          /* 0x22 '"' */
    BTNeutral,          /* 0x23 '#' */
    BTNeutral,          /* 0x24 '$' */
    BTNeutral,          /* 0x25 '%'  */
    BTNeutral,          /* 0x26 '&' */
    BTNeutral,          /* 0x27 ''' */
    BTNeutral,          /* 0x28 '(' */
    BTNeutral,          /* 0x29 ')' */
    BTNeutral,          /* 0x2A '*' */
    BTNumberTerminator, /* 0x2B '+' */
    BTNumberSeparator,  /* 0x2C ',' */
    BTNumberTerminator, /* 0x2D '-' */
    BTNumberSeparator,  /* 0x2E '.' */
    BTNumberSeparator,  /* 0x2F '/' */
    BTEuropeanNumber,   /* 0x30 '0' */
    BTEuropeanNumber,   /* 0x31 '1' */
    BTEuropeanNumber,   /* 0x32 '2' */
    BTEuropeanNumber,   /* 0x33 '3' */
    BTEuropeanNumber,   /* 0x34 '4' */
    BTEuropeanNumber,   /* 0x35 '5' */
    BTEuropeanNumber,   /* 0x36 '6' */
    BTEuropeanNumber,   /* 0x37 '7' */
    BTEuropeanNumber,   /* 0x38 '8' */
    BTEuropeanNumber,   /* 0x39 '9' */
    BTNumberSeparator,  /* 0x3A ':' */
    BTNeutral,          /* 0x3B ';' */
    BTNeutral,          /* 0x3C '<' */
    BTNeutral,          /* 0x3D '=' */
    BTNeutral,          /* 0x3E '>' */
    BTNeutral,          /* 0x3F '?' */
    BTNeutral,          /* 0x40 '@' */
    BTStrongLeft,       /* 0x41 'A' */
    BTStrongLeft,       /* 0x42 'B' */
    BTStrongLeft,       /* 0x43 'C' */
    BTStrongLeft,       /* 0x44 'D' */
    BTStrongLeft,       /* 0x45 'E' */
    BTStrongLeft,       /* 0x46 'F' */
    BTStrongLeft,       /* 0x47 'G' */
    BTStrongLeft,       /* 0x48 'H' */
    BTStrongLeft,       /* 0x49 'I' */
    BTStrongLeft,       /* 0x4A 'J' */
    BTStrongLeft,       /* 0x4B 'K' */
    BTStrongLeft,       /* 0x4C 'L' */
    BTStrongLeft,       /* 0x4D 'M' */
    BTStrongLeft,       /* 0x4E 'N' */
    BTStrongLeft,       /* 0x4F 'O' */
    BTStrongLeft,       /* 0x50 'P' */
    BTStrongLeft,       /* 0x51 'Q' */
    BTStrongLeft,       /* 0x52 'R' */
    BTStrongLeft,       /* 0x53 'S' */
    BTStrongLeft,       /* 0x54 'T' */
    BTStrongLeft,       /* 0x55 'U' */
    BTStrongLeft,       /* 0x56 'V' */
    BTStrongLeft,       /* 0x57 'W' */
    BTStrongLeft,       /* 0x58 'X' */
    BTStrongLeft,       /* 0x59 'Y' */
    BTStrongLeft,       /* 0x5A 'Z' */
    BTNeutral,          /* 0x5B '[' */
    BTNeutral,          /* 0x5C '\' */
    BTNeutral,          /* 0x5D ']' */
    BTNeutral,          /* 0x5E '^' */
    BTNeutral,          /* 0x5F '_' */
    BTNeutral,          /* 0x60 '`' */
    BTStrongLeft,       /* 0x61 'a' */
    BTStrongLeft,       /* 0x62 'b' */
    BTStrongLeft,       /* 0x63 'c' */
    BTStrongLeft,       /* 0x64 'd' */
    BTStrongLeft,       /* 0x65 'e' */
    BTStrongLeft,       /* 0x66 'f' */
    BTStrongLeft,       /* 0x67 'g' */
    BTStrongLeft,       /* 0x68 'h' */
    BTStrongLeft,       /* 0x69 'i' */
    BTStrongLeft,       /* 0x6A 'j' */
    BTStrongLeft,       /* 0x6B 'k' */
    BTStrongLeft,       /* 0x6C 'l' */
    BTStrongLeft,       /* 0x6D 'm' */
    BTStrongLeft,       /* 0x6E 'n' */
    BTStrongLeft,       /* 0x6F 'o' */
    BTStrongLeft,       /* 0x70 'p' */
    BTStrongLeft,       /* 0x71 'q' */
    BTStrongLeft,       /* 0x72 'r' */
    BTStrongLeft,       /* 0x73 's' */
    BTStrongLeft,       /* 0x74 't' */
    BTStrongLeft,       /* 0x75 'u' */
    BTStrongLeft,       /* 0x76 'v' */
    BTStrongLeft,       /* 0x77 'w' */
    BTStrongLeft,       /* 0x78 'x' */
    BTStrongLeft,       /* 0x79 'y' */
    BTStrongLeft,       /* 0x7A 'z' */
    BTNeutral,          /* 0x7B '{' */
    BTNeutral,          /* 0x7C '|' */
    BTNeutral,          /* 0x7D '}' */
    BTNeutral,          /* 0x7E '~' */
    BTNeutral,          /* 0x7F DEL */
    BTNeutral, BTNeutral, BTNeutral, BTNeutral, /* 0x80 - 0x83 */
    BTNeutral, BTNeutral, BTNeutral, BTNeutral, /* 0x84 - 0x87 */
    BTNeutral, BTNeutral, BTNeutral, BTNeutral, /* 0x88 - 0x8B */
    BTNeutral, BTNeutral, BTNeutral, BTNeutral, /* 0x8C - 0x8F */
    BTNeutral, BTNeutral, BTNeutral, BTNeutral, /* 0x90 - 0x93 */
    BTNeutral, BTNeutral, BTNeutral, BTNeutral, /* 0x94 - 0x97 */
    BTNeutral, BTNeutral, BTNeutral, BTNeutral, /* 0x98 - 0x9B */
    BTNeutral, BTNeutral, BTNeutral, BTNeutral, /* 0x9C - 0x9F */
    BTNeutral, BTNeutral,                       /* 0xA0,0xA1 */
    BTNeutral,                                  /* 0xA2  cent sign  */
    BTNumberTerminator,                         /* 0xA3  Pound sign */
    BTNumberSeparator,                          /* 0xA4    */
    BTNumberSeparator,                          /* 0xA5  Yen sign  */
    BTNumberSeparator,                          /* 0xA6  Hebrew = New Shekel Sign,  */
    BTNeutral,                                  /* 0xA7 */
    BTNeutral, BTNeutral, BTNeutral, BTNeutral, /* 0xA8 - 0xAB */
    BTNeutral, BTNeutral, BTNeutral, BTNeutral, /* 0xAC - 0xAF */
    BTNeutral,                                  /* 0xB0 Degree Sign  */
    BTNeutral,                                  /* 0xB1 Plus or Minus Sign  */
    BTEuropeanNumber, BTEuropeanNumber,         /* 0xB2,0xB3 Superscript 2, 3 */
    BTNeutral, BTNeutral, BTNeutral, BTNeutral, /* 0xB4 - 0xB7 */
    BTNeutral,                                  /* 0xB8 */
    BTEuropeanNumber,                           /* 0xB9 Superscript 1 */
    BTNeutral, BTNeutral,                       /* 0xBA,0xBB */
    BTNeutral, BTNeutral, BTNeutral, BTNeutral, /* 0xBB - 0xBF */
};

/* 0xC0 - 0xFF inclusive */
/* Hebrew BidiTypes of non-common chars */
static const G_BYTE HebrewBidiTypes[255 - LastLanguageIndependentBidiTypeChar] = 
{
    BTNeutral, BTNeutral, BTNeutral, BTNeutral, /* 0xC0 - 0xC3 */
    BTNeutral, BTNeutral, BTNeutral, BTNeutral, /* 0xC4 - 0xC7 */
    BTNeutral, BTNeutral, BTNeutral, BTNeutral, /* 0xC8 - 0xCB */
    BTNeutral, BTNeutral, BTNeutral, BTNeutral, /* 0xCC - 0xCF */
    BTNeutral, BTNeutral, BTNeutral, BTNeutral, /* 0xD0 - 0xD3 */
    BTNeutral, BTNeutral, BTNeutral, BTNeutral, /* 0xD4 - 0xD7 */
    BTNeutral, BTNeutral, BTNeutral, BTNeutral, /* 0xD8 - 0xDB */
    BTNeutral, BTNeutral, BTNeutral, BTNeutral, /* 0xDC - 0xDF */
    BTStrongRight,  /* 0xE0 aleph */
    BTStrongRight,  /* 0xE1 */
    BTStrongRight,  /* 0xE2 */
    BTStrongRight,  /* 0xE3 */
    BTStrongRight,  /* 0xE4 */
    BTStrongRight,  /* 0xE5 */
    BTStrongRight,  /* 0xE6 */
    BTStrongRight,  /* 0xE7 */
    BTStrongRight,  /* 0xE8 */
    BTStrongRight,  /* 0xE9 */
    BTStrongRight,  /* 0xEA */
    BTStrongRight,  /* 0xEB */
    BTStrongRight,  /* 0xEC */
    BTStrongRight,  /* 0xED */
    BTStrongRight,  /* 0xEE */
    BTStrongRight,  /* 0xEF */
    BTStrongRight,  /* 0xF0 */
    BTStrongRight,  /* 0xF1 */
    BTStrongRight,  /* 0xF2 */
    BTStrongRight,  /* 0xF3 */
    BTStrongRight,  /* 0xF4 */
    BTStrongRight,  /* 0xF5 */
    BTStrongRight,  /* 0xF6 */
    BTStrongRight,  /* 0xF7 */
    BTStrongRight,  /* 0xF8 */
    BTStrongRight,  /* 0xF9 */
    BTStrongRight,  /* 0xFA tav */
    BTNeutral,      /* 0xFB */
    BTNeutral,      /* 0xFC */
    BTStrongLeft,   /* 0xFD Left-to-right Mark (0-width char) */
    BTStrongRight,  /* 0xFE Right-to-left Mark (0-width char) */
    BTNeutral,      /* 0xFF */
};

static const G_BYTE ArabicBidiTypes[255 - LastLanguageIndependentBidiTypeChar] = 
{
    BTNeutral,      /* 0xC0 */
    BTStrongRight,  /* 0xC1 hamzah */
    BTStrongRight,  /* 0xC2 aleph/maddah */
    BTStrongRight,  /* 0xC3 aleph/hamzah */
    BTStrongRight,  /* 0xC4 waw/hamzah */
    BTStrongRight,  /* 0xC5 aleph/hamzah under */
    BTStrongRight,  /* 0xC6 ya/hamzah */
    BTStrongRight,  /* 0xC7 aleph */
    BTStrongRight,  /* 0xC8 baa */
    BTStrongRight,  /* 0xC9 taa marbuta */
    BTStrongRight,  /* 0xCA taa */
    BTStrongRight,  /* 0xCB thaa */
    BTStrongRight,  /* 0xCC jeem */
    BTStrongRight,  /* 0xCD haa */
    BTStrongRight,  /* 0xCE khaa */
    BTStrongRight,  /* 0xCF dal */
    BTStrongRight,  /* 0xD0 thal */
    BTStrongRight,  /* 0xD1 ra */
    BTStrongRight,  /* 0xD2 zain */
    BTStrongRight,  /* 0xD3 seen */
    BTStrongRight,  /* 0xD4 sheen */
    BTStrongRight,  /* 0xD5 sad */
    BTStrongRight,  /* 0xD6 dad */
    BTNeutral,      /* 0xD7 multiplication sign */
    BTStrongRight,  /* 0xD8 tah */
    BTStrongRight,  /* 0xD9 dhah */
    BTStrongRight,  /* 0xDA ain */
    BTStrongRight,  /* 0xDB ghain */
    BTStrongRight,  /* 0xDC kashida */
    BTStrongRight,  /* 0xDD fa */
    BTStrongRight,  /* 0xDE qaf */
    BTStrongRight,  /* 0xDF caf */
    BTStrongLeft,   /* 0xE0 Latin small letter A with grave */
    BTStrongRight,  /* 0xE1 lam */
    BTStrongLeft,   /* 0xE2 Latin small letter A with circumflex */
    BTStrongRight,  /* 0xE3 meem */
    BTStrongRight,  /* 0xE4 noon */
    BTStrongRight,  /* 0xE5 ha */
    BTStrongRight,  /* 0xE6 waw */
    BTStrongLeft,   /* 0xE7 Latin small letter C with cedilla */
    BTStrongLeft,   /* 0xE8 Latin small letter E with grave */
    BTStrongLeft,   /* 0xE9 Latin small letter E with acute */
    BTStrongLeft,   /* 0xEA Latin small letter E with circumflex */
    BTStrongLeft,   /* 0xEB Latin small letter E with diaeresis */
    BTStrongRight,  /* 0xEC alef maqsurah */
    BTStrongRight,  /* 0xED ya */
    BTStrongLeft,   /* 0xEE Latin small letter I with circumflex */
    BTStrongLeft,   /* 0xEF Latin small letter I with diaeresis */
    BTStrongRight,  /* 0xF0 fathatan (niqud) */
    BTStrongRight,  /* 0xF1 dammatan */
    BTStrongRight,  /* 0xF2 kasratan */
    BTStrongRight,  /* 0xF3 fathah */
    BTStrongLeft,   /* 0xF4 Latin small letter O with circumflex */
    BTStrongRight,  /* 0xF5 dammah */
    BTStrongRight,  /* 0xF6 kasrah */
    BTNeutral,      /* 0xF7 Division sign */
    BTStrongRight,  /* 0xF8 shaddah */
    BTStrongLeft,   /* 0xF9 Latin small letter U with grave */
    BTStrongRight,  /* 0xFA sukun */
    BTStrongLeft,   /* 0xFB Latin small letter U with circumflex */
    BTStrongLeft,   /* 0xFC Latin small letter U with diaeresis */
    BTStrongLeft,   /* 0xFD Left-to-right Mark (0-width char) */
    BTStrongRight,  /* 0xFE Right-to-left Mark (0-width char) */
    BTNeutral,      /* 0xFF */
};


#define FirstBidiMirroredChar  0x0028
#define LastBidiMirroredChar  0x00BB
/* Describes Mirrored chars -- those chars which get reverse when direction of */
/* text is right to left. */
/* If the char in the table is 0, the char is not Mirrored. */
/* else the char in the table is the reverse of the char. */
static G_BYTE BidiMirroredChars[LastBidiMirroredChar - FirstBidiMirroredChar + 1] = 
{
    ')',/* 0x28 '(' */
    '(',/* 0x29 ')' */
    0,  /* 0x2A '*' */
    0,  /* 0x2B '+' */
    0,  /* 0x2C ',' */
    0,  /* 0x2D '-' */
    0,  /* 0x2E '.' */
    0,  /* 0x2F '/' */
    0,  /* 0x30 '0' */
    0,  /* 0x31 '1' */
    0,  /* 0x32 '2' */
    0,  /* 0x33 '3' */
    0,  /* 0x34 '4' */
    0,  /* 0x35 '5' */
    0,  /* 0x36 '6' */
    0,  /* 0x37 '7' */
    0,  /* 0x38 '8' */
    0,  /* 0x39 '9' */
    0,  /* 0x3A ':' */
    0,  /* 0x3B ';' */
    '>',/* 0x3C '<' */
    0,  /* 0x3D '=' */
    '<',/* 0x3E '>' */
    0,  /* 0x3F '?' */
    0,  /* 0x40 '@' */
    0,  /* 0x41 'A' */
    0,  /* 0x42 'B' */
    0,  /* 0x43 'C' */
    0,  /* 0x44 'D' */
    0,  /* 0x45 'E' */
    0,  /* 0x46 'F' */
    0,  /* 0x47 'G' */
    0,  /* 0x48 'H' */
    0,  /* 0x49 'I' */
    0,  /* 0x4A 'J' */
    0,  /* 0x4B 'K' */
    0,  /* 0x4C 'L' */
    0,  /* 0x4D 'M' */
    0,  /* 0x4E 'N' */
    0,  /* 0x4F 'O' */
    0,  /* 0x50 'P' */
    0,  /* 0x51 'Q' */
    0,  /* 0x52 'R' */
    0,  /* 0x53 'S' */
    0,  /* 0x54 'T' */
    0,  /* 0x55 'U' */
    0,  /* 0x56 'V' */
    0,  /* 0x57 'W' */
    0,  /* 0x58 'X' */
    0,  /* 0x59 'Y' */
    0,  /* 0x5A 'Z' */
    ']',/* 0x5B '[' */
    0,  /* 0x5C '\' */
    '[',/* 0x5D ']' */
    0,  /* 0x5E '^' */
    0,  /* 0x5F '_' */
    0,  /* 0x60 '`' */
    0,  /* 0x61 'a' */
    0,  /* 0x62 'b' */
    0,  /* 0x63 'c' */
    0,  /* 0x64 'd' */
    0,  /* 0x65 'e' */
    0,  /* 0x66 'f' */
    0,  /* 0x67 'g' */
    0,  /* 0x68 'h' */
    0,  /* 0x69 'i' */
    0,  /* 0x6A 'j' */
    0,  /* 0x6B 'k' */
    0,  /* 0x6C 'l' */
    0,  /* 0x6D 'm' */
    0,  /* 0x6E 'n' */
    0,  /* 0x6F 'o' */
    0,  /* 0x70 'p' */
    0,  /* 0x71 'q' */
    0,  /* 0x72 'r' */
    0,  /* 0x73 's' */
    0,  /* 0x74 't' */
    0,  /* 0x75 'u' */
    0,  /* 0x76 'v' */
    0,  /* 0x77 'w' */
    0,  /* 0x78 'x' */
    0,  /* 0x79 'y' */
    0,  /* 0x7A 'z' */
    '}',/* 0x7B '{' */
    0,  /* 0x7C '|' */
    '{',/* 0x7D '}' */
    0,  /* 0x7E '~' */
    0,  /* 0x7F DEL */
    0,  /* 0x80 */
    0,  /* 0x81 */
    0,  /* 0x82 */
    0,  /* 0x83 */
    0,  /* 0x84 */
    0,  /* 0x85 */
    0,  /* 0x86 */
    0,  /* 0x87 */
    0,  /* 0x88 */
    0,  /* 0x89 */
    0,  /* 0x8A */
    0x9B,/* 0x8B Single Left-pointing Angle quotation mark ) */
    0,  /* 0x8C */
    0,  /* 0x8D */
    0,  /* 0x8E */
    0,  /* 0x8F */
    0,  /* 0x90 */
    0x92,/* 0x91 Left Single Quotation Mark  */
    0x91,/* 0x92 Right Single Quotation Mark  */
    0x94,/* 0x93 Left Double Quotation Mark  */
    0x93,/* 0x94 Right Double Quotation Mark  */
    0,  /* 0x95 */
    0,  /* 0x96 */
    0,  /* 0x97 */
    0,  /* 0x98 */
    0,  /* 0x99 */
    0,  /* 0x9A */
    0x8B,/* 0x9B Single Right-pointing Angle quotation mark  */
    0,  /* 0x9C */
    0,  /* 0x9D */
    0,  /* 0x9E */
    0,  /* 0x9F */
    0,  /* 0xA0 */
    0,  /* 0xA1 */
    0,  /* 0xA2 */
    0,  /* 0xA3 */
    0,  /* 0xA4 */
    0,  /* 0xA5 */
    0,  /* 0xA6 */
    0,  /* 0xA7 */
    0,  /* 0xA8 */
    0,  /* 0xA9 */
    0,  /* 0xAA */
    0xBB,/* 0xAB Left-pointing Double Angle quotation mark  */
    0,  /* 0xAC */
    0,  /* 0xAD */
    0,  /* 0xAE */
    0,  /* 0xAF */
    0,  /* 0xB0 */
    0,  /* 0xB1 */
    0,  /* 0xB2 */
    0,  /* 0xB3 */
    0,  /* 0xB4 */
    0,  /* 0xB5 */
    0,  /* 0xB6 */
    0,  /* 0xB7 */
    0,  /* 0xB8 */
    0,  /* 0xB9 */
    0,  /* 0xBA */
    0xAB,/* 0xBB Right-pointing Double Angle quotation mark  */
};

/* Input: */
/* lpsLogBuf: buffer of text (not necessarily null-terminated).   */
/*            Lines are separated by /n or /r */
/*            No context is carried from line to line. */
/* nlogBufLen:  if >= 0, number of chars of text (not including null-terminator) */
/*              if == -1, assume lpInBuf is a Null terminated string and */
/*                  use its length */
/* bRTL: Reading order is right to left? */
/* nVisBufMaxLen: maximum length of buffer.  Size of Buffer must be */
/*      nVisBufMaxLen + 1 since this does not include null-terminator */
/*      if 0, routine will return length of of buffer required and will not */
/*      not write to the output buffers */
/* Output: */
/* lpszVisBuf: null-terminated visual copy of text.  This means in the font codes instead of  */
/*         code page codes.  Also, in visual order and with correct ligatures. */
/*         See comments at top of l2vbidi.cpp, l2vshape.cpp, l2vligat.cpp for */
/*         more in depth descriptions of what each of these means. */
/* pnVisBufLen: length of output string not including null terminator. */
/* It also swaps mirrored character (section 4.7) in inBuf. */
void 
    CBiDiLayout(WCHAR *wlpsLogBuf, int nLogBufLen, 
        BOOL bRTL, 
        WCHAR *wlpszVisBuf, int nVisBufMaxLen, int *pnVisBufLen)
    {
        int i;
        BOOL bBidi;
        char lpsLogBuf[MAX_LEN];

        bBidi = (BOOL)FALSE;

        for (i = 0; wlpsLogBuf[i] && i < nLogBufLen; i++)
        {  /* convert Unicode string to single byte */
            lpsLogBuf[i] = Arabic_w2c(wlpsLogBuf[i]);
        }
        lpsLogBuf[i] = 0;

        for (i = 0; lpsLogBuf[i] && i < nLogBufLen; i++)
        {   /* set reading order to L2R for pure English strings */
            if ((unsigned char) lpsLogBuf[i] >= 0x80)
            {  /* bidi character found */
                bBidi = (BOOL)TRUE;
                break;
            }
        }
        if (!bBidi)
            bRTL = (BOOL)FALSE;  

        m_bRTL = bRTL;
        SetLogBufLen(nLogBufLen);
        m_nVisBufMaxLen = nVisBufMaxLen;
        m_pVisBuf = wlpszVisBuf;
        m_pVisBufIn = wlpszVisBuf;
        m_wlpsLogBuf = wlpsLogBuf;
        m_pnVisBufLen = pnVisBufLen;
        m_bWriteOutputToBufs  = (BOOL)(nVisBufMaxLen > 0);
        m_bWriteOutputToFontPageBuf = (BOOL)FALSE;

        for (i = 0; i < MAX_LEN; i++)
            m_pBidiType[i] = BTUninitialized;

        if (m_nLogBufLen == -1)
        {
            nLogBufLen = m_nLogBufLen = strlen(lpsLogBuf);  /* Both of them for safety */
        }

        SetVisualLen(0);    /* in case length is accumulated */

        if (m_nLogBufLen > 0)
        {
            BOOL bVisualBufFull = (BOOL)FALSE;
            int nStartLine = 0; /* specifies first char which has not yet been put  */
                                /* into visual buf */
            int j;

            if (!(m_pBidiType && m_pImplicitLevel && m_pLogBuf && m_pLVBuf && m_pVisualOrder))
            {
                return;
            }

            SetLogBuf(lpsLogBuf);

            for (j = 0; j < nLogBufLen; j++)
            {
                WCHAR c = GetWChar(j);
                if (IsLineSeparator(c))
                {
                    if (nStartLine < j)
                    {
                        /* The line is not empty */
                        L2VLine(nStartLine, j-1);
                        if (IsOutputVisualBuf() && (GetLeftInVisualBuf() <= 0))
                        {
                            bVisualBufFull = (BOOL)TRUE;
                            break;
                        }
                    }
                    /* Line Separators maintain their place in visual order. */
                    if (IsOutputVisualBuf())
                    {
                        PutVisualChar((WCHAR) c);
                        if (GetLeftInVisualBuf() <= 0)
                        {
                            bVisualBufFull = (BOOL)TRUE;
                            break;
                        }
                    }
                    nStartLine = j + 1;
                }
                else
                {
                    SetBidiType(j, GetChar(j));
                }
            } /* end for loop */
            if (!bVisualBufFull && (nStartLine < nLogBufLen))
            {
                /* Take care of last line */
                L2VLine(nStartLine, nLogBufLen - 1);
            }
            if (IsOutputVisualBuf())
                TerminateVisualBuf();   /* Also, sets Visual Length */
        }   /* end if right to left language and logical is not empty */
        else
        {
            const int nLogLen = GetLogicalLen();
            SetVisualLen(nLogLen);
            if (IsOutputVisualBuf())
            {
                /* Need to write output buffers */
                if (wlpsLogBuf != wlpszVisBuf)
                {
                    memmove(wlpszVisBuf, wlpsLogBuf, GetLogicalLen());
                }

                /* Add Null-terminator just in case */
                /* input buf did not originally have one */
                wlpszVisBuf[nLogLen] = 0;

                if (IsOutputFontPageBuf())
                {
                    int j;
                    K_CODEPAGE cpLang = KCP_HEBREW;
                    for (j = 0; j < nLogLen; j++)
                    {
                        m_pCP[j] = cpLang;
                    }
                }
            }
        }   /* end non right-to-left language */
    }



/* Get Char from LV Buffer */
int 
    GetChar(int i) 
    {
        _ASSERT((i >= 0) && (i < m_nLogBufLen));
        return (unsigned char) m_pLVBuf[i];
    }

/* Get Char from LV Buffer */
WCHAR 
    GetWChar(int i) 
    {
        _ASSERT((i >= 0) && (i < m_nLogBufLen));
        return m_wlpsLogBuf[i];
    }

void 
    SetWChar(int i, WCHAR w)
    {
        m_wlpsLogBuf[i] = w;
    }

/* Set Char in LV Buffer */
void 
    SetChar(int i, int c)
    {
        _ASSERT((i >= 0) && (i < m_nLogBufLen) && ((c & 0x00FF) == c));
        m_pLVBuf[i] = (TCHAR) c;
    }

    /* Get char from Logical buffer */
int 
    GetLogChar(int i)
    {
        _ASSERT((i >= 0) && (i < m_nLogBufLen));
        return L2V_STATIC_CAST(unsigned char, m_pLogBuf[i]);
    }


    /* returns index of ith char in visual order */
int 
    GetVisualIndex(int i) 
    {   
        _ASSERT((i >= 0) && (i < m_nLogBufLen));
        return (int)(m_pVisualOrder[i]) ;
    }

    /* Set index of ith char in visual order */
void 
    SetVisualIndex(int i, int nIndex)
    {
        _ASSERT((i >= 0) && (i < m_nLogBufLen) && (nIndex >= 0) && (nIndex < m_nLogBufLen));
        m_pVisualOrder[i] = nIndex;
    }

    /* Is the ith char Hebrew or Arabic */
    /* Should only be called when language is Hebrew or Arabic */
BOOL 
    IsHebrewOrArabic(int i) 
    { 
        CBidiType bt;

        bt = GetBidirectionalType(i);
        return IsStrongRight(bt);
    }

    /* Is the ith char Arabic */
    /* Should only be called when language is Arabic */
BOOL 
    IsArabic(int i) 
    { 
        CBidiType bt;

        _ASSERT(IsLanguageArabic());
        bt = GetBidirectionalType(i);
        return ((BOOL)(IsStrongRight(bt) || IsArabicNumber(bt)));
    }

BOOL 
    IsReadingOrderRTL(void) 
    { 
        return m_bRTL;
    }

BOOL 
    IsLanguageHebrew(void) 
    { 
        return (BOOL)FALSE;
    }



void 
    DeleteChar(int i)
    {
        _ASSERT((i >= 0) && (i < m_nLogBufLen));
        SetDeleted(&GetBidirectionalType(i));
    }


BOOL 
    IsEven(int i) 
    {
        return ((BOOL)((i % 2) == 0));
    }

BOOL 
    IsOdd(int i)  
    {
        return ((BOOL)((i % 2) == 1));
    }

/* returns opposite char of input char if char is mirrored */
/* else returns the same char */
int 
    GetMirroredChar(int c) 
    {
        _ASSERT((0x00FF & c) == c);
        if ((c >= FirstBidiMirroredChar) && (c <= LastBidiMirroredChar))
        {
            return BidiMirroredChars[(unsigned char)c - FirstBidiMirroredChar];
        }
        else
        {
            return 0;
        }
    }

/* Sets BidiType that of Hebrew character with CodePage code c */
void 
    SetHebrew(CBidiType *pbt, int c)
    {   
        if (c > LastLanguageIndependentBidiTypeChar)
        {
            /* In Hebrew table */
            _ASSERT((c - LastLanguageIndependentBidiTypeChar - 1) < _countof(HebrewBidiTypes));
            *pbt = HebrewBidiTypes[c - LastLanguageIndependentBidiTypeChar - 1];
        }
        else if (c >= FirstLanguageIndependentBidiTypeChar)
        {
            /* In independent table */
            _ASSERT((c - FirstLanguageIndependentBidiTypeChar) < _countof(LanguageIndependentBidiTypes));
            *pbt = LanguageIndependentBidiTypes[c - FirstLanguageIndependentBidiTypeChar];
        }
        else
        {
            /* all chars underneath 0x20 are neutral */
            *pbt = BTNeutral;
        }
    }

/* Sets BidiType that of Hebrew character with CodePage code c */
void 
    SetArabic(CBidiType *pbt, int c)
    {   
        if (c > LastLanguageIndependentBidiTypeChar)
        {
            /* In Arabic table */
            _ASSERT((c - LastLanguageIndependentBidiTypeChar - 1) < _countof(ArabicBidiTypes));
            *pbt = ArabicBidiTypes[c - LastLanguageIndependentBidiTypeChar - 1];
        }
        else if (c >= FirstLanguageIndependentBidiTypeChar)
        {
            /* In independent table */
            _ASSERT((c - FirstLanguageIndependentBidiTypeChar) < _countof(LanguageIndependentBidiTypes));
            *pbt = LanguageIndependentBidiTypes[c - FirstLanguageIndependentBidiTypeChar];
        }
        else
        {
            /* all chars underneath 0x20 are neutral */
            *pbt = BTNeutral;
        }
    }


/* Sets Bidi Type of the ith char to the class of character c */
void 
    SetBidiType(int i, int c)
    {
        _ASSERT(i < m_nLogBufLen);

        SetArabic(&m_pBidiType[i], c);
    }

/* This function will convert SegmentSeparators */
/* into strong base directions. (L1) */
void 
    BidiResolveSegmentSeparatorsInLine(void)
    {
        BOOL bIsBaseDirectionRTL;
        int nEnd;
        int nStart;
        int i;

        bIsBaseDirectionRTL = IsReadingOrderRTL();
        nEnd = GetLineEnd();
        nStart = GetLineStart();
        for (i = nStart; i <= nEnd; i++)
        {
            CBidiType *prBT;
            
            prBT = &GetBidirectionalType(i);
            if (IsSegmentSeparator(*prBT))
            {
                SetStrong(prBT, bIsBaseDirectionRTL);
            }
        }
    }



/* Resolves BTNumberSeparator, BTNumberTerminator, BTEuropeanNumber */
/* Output string should have no separators or terminators. */
/* Instead, these will be converted to Neutral, European Numbers  */
/* as appropriate. */
void 
    BidiResolveWeakTypesInLine(void)
    {
        int nEnd;
        int nStart;
        int i;

        nEnd = GetLineEnd();
        nStart = GetLineStart();
        
        /* Apply P1-P3 */
        /* Resolve Number Separators & Terminators */
        for (i = nStart; i <= nEnd; i++)
        {
            CBidiType *prBT;
            
            prBT = &GetBidirectionalType(i);

            if (IsNumberTerminator(*prBT))
            {
                /* NumberTerminator in Hebrew */
                /* Win95 is treated as separator */
                SetNumberSeparator(prBT);
            }

            if (IsNumberSeparator(*prBT))
            {
                if ((i > nStart) && (i < nEnd) &&
                    IsNumber(GetBidirectionalType(i-1)) &&
                    IsNumber(GetBidirectionalType(i+1)))
                {
                    /* P1 */
                    *prBT = GetBidirectionalType(i-1);
                }
                else
                {
                    /* P3 */
                    SetNeutral(prBT);
                }
            }
        } /* end for loop */
    }


/* pre-condition: should only be neutrals, strongs, and numbers in text */
/* post-conditon: only strong and numbers */
void 
    BidiResolveNeutralTypesInLine(void)
    {
        BOOL bIsLastDirectionRTL = IsReadingOrderRTL();

        int nEnd;
        int nNextNonNeutral = -1;       /* index of next element which is not neutral */
        BOOL bIsNextDirectionRTL = (BOOL)FALSE;/* direction of Next NonNeutral vis-a-vis */
                                        /* resolving neutrals (N3) */
        int i;

        nEnd = GetLineEnd();
        for (i = GetLineStart(); i <= nEnd; i++)
        {
            CBidiType *prBT ;

            prBT = &GetBidirectionalType(i);
            if (IsNeutral(*prBT))
            {
                /* determine next direction */
                if (nNextNonNeutral < i)
                {
                    int j = i;
                    while (TRUE)
                    {
                        j++;
                        if (j > nEnd)
                        {
                            bIsNextDirectionRTL = bIsLastDirectionRTL;/*IsReadingOrderRTL();     XUnicode */
                            break;
                        }
                        else
                        {
                            CBidiType btNext;
                            
                            btNext = GetBidirectionalType(j);
                            if (IsStrong(btNext))
                            {
                                bIsNextDirectionRTL = IsStrongRight(btNext);
                                break;
                            }
                            else if (IsEuropeanNumber(btNext))
                            {
                                /* N3(a,b) */
                                bIsNextDirectionRTL = bIsLastDirectionRTL;
                                break;
                            }
                            else
                            {
                                _ASSERT(IsNeutral(btNext));
                            }
                        }
                    } /* end while */
                    nNextNonNeutral = j;
                } /* end finding next direction */

                if (bIsLastDirectionRTL == bIsNextDirectionRTL)
                {
                    /* N1 */
                    SetStrong(prBT, bIsLastDirectionRTL);
                }
                else
                {
                    /* N2 */
                    SetStrong(prBT, IsEmbeddedLevelRTL(i));
                }
            }
            else
            {
                /* Not neutral */
                if (IsStrong(*prBT))
                {
                    bIsLastDirectionRTL = IsStrongRight(*prBT);
                }
                else
                {
                    /* Last direction will not change in this case - N3(a,b) */
                    _ASSERT(IsEuropeanNumber(*prBT));
                }
            } /* end not neutral */
        } /* end for */
    }

/* pre-condition: Should only be Strongs & Numbers in line */
/* post-condition: Implicit Level array is initialized */
void 
    BidiResolveImplicitLevelsInLine(void)
    {
        
        /* XUnicode: Since e will be dynamic based on Embedding Level,  */
        /* will need to change. */
        int e;
        int nEnd;
        int nDeltaL,    /* if char is Left,   level = embedded level + nDeltaL */
            nDeltaR,    /* if char is Right,  level = embedded level + nDeltaR */
            nDeltaN;    /* if char is Number, level = embedded level + nDeltaN */
        int i;
            
        e = IsReadingOrderRTL() ? 1 : 0;

        /* See table 3-7 on page 3-21 */

        if (IsEven(e))
        {
            nDeltaL = 0;
            nDeltaR = 1;
            nDeltaN = 2;
        }
        else
        {
            nDeltaL = 1;
            nDeltaR = 0;
            nDeltaN = 1;
        }

        nEnd = GetLineEnd();
        for (i = GetLineStart(); i <= nEnd; i++)
        {
            CBidiType bt;
            
            bt = GetBidirectionalType(i);

            if (IsStrongRight(bt))
            {
                SetImplicitLevel(i, e + nDeltaR);
            }
            else if (IsStrongLeft(bt))
            {
                SetImplicitLevel(i, e + nDeltaL);
            }
            else if (IsNumber(bt))
            {
                SetImplicitLevel(i, e + nDeltaN);
            }
            else
            {
                _ASSERT(0);
            }
        }
    }


/* returns number deleted */
void 
    DoDeletes(void)
    {
        int src, dst;

        int nEnd;
        
        nEnd = GetLineEnd();
        for (src = GetLineStart(), dst = GetLineStart(); src <= nEnd; src++, dst++)
        {
            if (IsDeleted(GetBidirectionalType(src)))
            {
                dst--;
            }
            else if (src != dst)
            {
                m_pLogBuf[dst] = m_pLogBuf[src];
                m_pLVBuf[dst] = m_pLVBuf[src];
                m_pBidiType[dst] = m_pBidiType[src];
            }
        }
        DecrementLineEnd(src - dst);
    }

/* Gets rid of Directional Markers */
/* Should be done before shaping/ligatures because these */
/* depend on previous chars */
void 
    BidiDeleteDirectionalMarksInLine(void)
    {
        /* Get rid of directional markers */
        int nEnd;
        int c, i;

        nEnd = GetLineEnd();
        for (i = GetLineStart(); i <= nEnd; i++)
        {
            c = GetChar(i);
            if ((c == 253) || (c == 254))
                DeleteChar(i);
        }
        DoDeletes();
    }

/* Sets Mirrored chars to correct direction  */
/* in LVBuf. */
/* pre-condition: BidiTypes determined */
void 
    BidiExchangeMirroredCharsInLine(void)
    {
        int nEnd, i;
            
        nEnd = GetLineEnd();
        for (i = GetLineStart(); i <= nEnd; i++)
        {
            /* Numbers are all left to right so... */
            if (IsStrongRight(GetBidirectionalType(i)))
            {
                if (GetMirroredChar(GetChar(i)))
                    SetWChar(i, MAKEWORD(GetMirroredChar(GetChar(i)),0));
    /*          SetChar(i, GetMirroredChar(GetChar(i)));*/
            }
        }
    }

/* Initializes Visual Order Buffer */
/* pre-condition: Implicit Level buffer has been */
/*                initialized and directional marks */
/*                have been deleted. */
void 
    BidiReorderResolvedLevelsInLine(void)
    {
        int nStart, nEnd, j, nMaxLevel;
        
        nStart = GetLineStart();
        nEnd = GetLineEnd();

        /* Initialize Visual order to logical order */
        for (j = nStart; j <= nEnd; j++)
        {
            SetVisualIndex(j, j);
        }

        /* While maxLevel > 0, reverse runs of chars with maxLevel and decrement */
        /* their Implicit level. */
        for (nMaxLevel = GetMaxImplicitLevelInLine(); nMaxLevel > 0; nMaxLevel--)
        {
            int i, nRunLength = 0;  /* length of run of characters whose implicit level is */
                                /* nMaxLev */

            for (i = nStart; i <= nEnd; i++)
            {
                /* Can use i instead of GetVisualIndex(i) since */
                /* a swapped char will always maintain same level as */
                /* that which it is swapped with.  Hence, */
                /* GetImplicitLevel(i) == GetImplicitLevel(GetVisualOrder(i)) */
                if (GetImplicitLevel(i) == nMaxLevel)
                {
                    SetImplicitLevel(i, nMaxLevel - 1);
                    nRunLength++;
                }
                else if (nRunLength)
                {
                    /* Exitting run */
                    _ASSERT(GetImplicitLevel(i) < nMaxLevel);
                    ReverseVisualOrder(i - nRunLength, i - 1);
                    nRunLength = 0;
                }
            } /* end pass over string */
            if (nRunLength)
                ReverseVisualOrder(nEnd - nRunLength + 1, nEnd);
        }/* iteration over nMaxLevels */
    }

/* returns Maximum Implicit Level in Line */
/* If empty line returns 0 */
int 
    GetMaxImplicitLevelInLine(void) 
    {
        int nMax = 0;
        int nEnd, i;
        
        nEnd = GetLineEnd();
        for (i = GetLineStart(); i <= nEnd; i++)
        {
            _ASSERT(GetImplicitLevel(i) >= 0);
            if (GetImplicitLevel(i) > nMax)
                nMax = GetImplicitLevel(i);
        }
        _ASSERT(nMax < 4);  /* XUNICODE: In Windows since there is are no explicit levels */
                            /* Maximum should be 3 */
        return nMax;
    }

/* Reverses Visual order of chars GetVisualIndex(nStart),...,GetVisualIndex(nEnd) */
void 
    ReverseVisualOrder(int nStart, int nEnd)
    {
        int nNumPairs, i;

        AssertRangeValid(nStart, nEnd);

        nNumPairs = (nEnd - nStart + 1) / 2;

        for (i = 0; i < nNumPairs; i++)
        {
            /* swap nStart + i, nEnd - i */
            int nTemp;

            nTemp  = GetVisualIndex(nStart + i);
            SetVisualIndex(nStart + i, GetVisualIndex(nEnd - i));
            SetVisualIndex(nEnd - i, nTemp);
        }
    }



void 
    L2VLine(int nStart, int nEnd)
    {
        /* Convert line from Logical to Visual */
        /* Line is specified in as part of the data in */
        /* in the class since it is read and written globally in */
        /* the line */
        /* Right now this routine is only called for R2L languages */
        SetLine(nStart, nEnd);

        /* Beware LineEnd will change as characters are deleted */
        BidiResolveSegmentSeparatorsInLine();
        BidiResolveWeakTypesInLine();
        BidiResolveNeutralTypesInLine();
        BidiDeleteDirectionalMarksInLine();
        BidiExchangeMirroredCharsInLine();  /* Must be done before form, */
                                            /* because form will transform */
                                            /* code page codes into font page codes */

        /* post-condition: Bidi classification of chars */
        /*                 has gotten to point where each */
        /*                 char is either StrongRight, StrongLeft, */
        /*                 European Number, or Arabic Number. */
        /*                 Directional Markers have been deleted. */
        /*                 Mirrored chars have been mapped to their */
        /*                 opposites when appropriate. */
        /*                 Hence, ready to do Shaping & Ligatures. */


        /* Determine visual order */
        BidiResolveImplicitLevelsInLine();
        BidiReorderResolvedLevelsInLine();

        OutputLine();
    }

/* Writes to output buffer and codepage buffer when appropriate */
/* If not appropriate increments the Required Output Length */
/* Assumes that language is either Hebrew or Arabic */
void 
    OutputLine(void)
    {
        int nStart;
        int nEnd;
        K_CODEPAGE cp;
        int i;

        _ASSERT(IsLanguageHebrew() || IsLanguageArabic());

        nStart = GetLineStart();
        nEnd   = GetLineEnd();

        cp = KCP_ARABIC;

        if (IsOutputVisualBuf())
        {
            const int nLineLen = nEnd - nStart + 1;
            if (nLineLen > GetLeftInVisualBuf())
            {
                nEnd = nStart + GetLeftInVisualBuf() - 1;
            }
            for (i = nStart; i <= nEnd; i++)
            {
                if (IsOutputFontPageBuf())
                {
                    PutFontPage(cp);
                }
                PutVisualChar(GetWChar(GetVisualIndex(i)));
            }
        }
        else
        {
            IncrementVisualLen(nEnd - nStart + 1);
        }
    }   

BOOL 
    IsValid(CBidiType bt) 
    { 
        return ((BOOL)(bt > BTDeleted));
    }
    
    BOOL 
    IsStrong(CBidiType bt)
    {
        _ASSERT(IsValid(bt)); 
        return ((BOOL)((bt & BTIsStrongMask) != 0));
    }

BOOL 
    IsStrongLeft(CBidiType bt) 
    {
        _ASSERT(IsValid(bt)); 
        return ((BOOL)((bt & BTStrongMask) == BTStrongLeft));
    }

BOOL 
    IsStrongRight(CBidiType bt) 
    {
        _ASSERT(IsValid(bt)); 
        return ((BOOL)((bt & BTStrongMask) == BTStrongRight));
    }

BOOL 
    IsNeutral(CBidiType bt) 
    {
        _ASSERT(IsValid(bt)); 
        return ((BOOL)(bt == BTNeutral));
    }

BOOL 
    IsNumberSeparator(CBidiType bt)
    {
        _ASSERT(IsValid(bt)); 
        return ((BOOL)(bt == BTNumberSeparator));
    }

BOOL 
    IsNumberTerminator(CBidiType bt)
    {
        _ASSERT(IsValid(bt)); 
        return ((BOOL)(bt == BTNumberTerminator));
    }

BOOL 
    IsNumber(CBidiType bt)
    {
        _ASSERT(IsValid(bt)); 
        return ((BOOL)((bt & BTIsNumberMask) != 0));
    }

BOOL 
    IsArabicNumber(CBidiType bt)
    {
        _ASSERT(IsValid(bt)); 
        return ((BOOL)((bt & BTNumberMask) == BTArabicNumber));
    }

BOOL 
    IsEuropeanNumber(CBidiType bt)
    {
        _ASSERT(IsValid(bt)); 
        return ((BOOL)((bt & BTNumberMask) == BTEuropeanNumber));
    }

void 
    SetLogBufLen(int nLen)
    {
        m_nLogBufLen = nLen;
    }
    
BOOL 
    IsSegmentSeparator(CBidiType bt)
    {
        _ASSERT(IsValid(bt)); 
        return ((BOOL)(bt == BTSegmentSeparator));
    }

BOOL 
    IsDeleted(CBidiType bt) 
    {
        _ASSERT(bt != BTUninitialized); 
        return ((BOOL)(bt == BTDeleted));
    }

void 
    SetNeutral(CBidiType *pbt)          
    {
        *pbt = BTNeutral;
    }

void 
    SetArabicNumber(CBidiType *pbt)     
    {
        *pbt = BTArabicNumber;
    }

void 
    SetStrongLeft(CBidiType *pbt)       
    {
        *pbt = BTStrongLeft;
    }

void 
    SetStrongRight(CBidiType *pbt)      
    {
        *pbt = BTStrongRight;
    }

void 
    SetStrong(CBidiType *pbt, BOOL bRTL)    
    {
        *pbt = (bRTL ? BTStrongRight : BTStrongLeft);
    }

void 
    SetDeleted(CBidiType *pbt)          
    {
        *pbt = BTDeleted;
    }

void 
    SetNumberSeparator(CBidiType *pbt)  
    {
        *pbt = BTNumberSeparator;
    }

/* Should output buffers be written to */
BOOL 
    IsOutputVisualBuf(void)
    { 
        return m_bWriteOutputToBufs;
    }

    /* Append character to Visual Output Stream */
    /* Don't use this for NULL terminate */
    /* Instead use TerminateVisualBuf(); */
void 
    PutVisualChar(WCHAR c)
    {
        _ASSERT(IsOutputVisualBuf() && 
                ((m_pVisBufIn - m_pVisBuf) < m_nVisBufMaxLen));
        *(m_pVisBufIn++) = c;
    }

void 
    SetVisualLen(int nLen) 
    { 
        *m_pnVisBufLen = nLen;
    }

    /* Puts null terminator and set length */
void 
    TerminateVisualBuf(void)
    {
        _ASSERT(IsOutputVisualBuf() && ((m_pVisBufIn - m_pVisBuf) <= m_nVisBufMaxLen));
        *m_pVisBufIn = 0;
        SetVisualLen(m_pVisBufIn - m_pVisBuf);
    }

    /* How many bytes are there left unoccupied in VisualBuf */
int 
    GetLeftInVisualBuf(void)
    {
        _ASSERT(IsOutputVisualBuf());
        return m_nVisBufMaxLen - (m_pVisBufIn - m_pVisBuf);
    }

/* Should FontPage buffer be written to */
BOOL 
    IsOutputFontPageBuf(void) 
    { 
        return m_bWriteOutputToFontPageBuf;
    }

    /* Append FontPage to FontPage Output Stream */
void 
    PutFontPage(K_CODEPAGE cp)
    {
        _ASSERT(IsOutputFontPageBuf() && ((m_pCPIn - m_pCP) < m_nVisBufMaxLen));
        *(m_pCPIn++) = cp;
    }

int 
    GetLogicalLen(void)
    { 
        return m_nLogBufLen;
    }

void 
    IncrementVisualLen(int nInc) 
    { 
        *m_pnVisBufLen += nInc;
    }

int m_nLineStart, m_nLineEnd;   /* Defines line which we are translating right now */

void 
    SetLine(int nStart, int nEnd)
    {
        AssertRangeValid(nStart, nEnd);
        m_nLineStart = nStart;
        m_nLineEnd = nEnd;
    }

void 
    DecrementLineEnd(int nDec)
    {
        m_nLineEnd -= nDec;
        AssertRangeValid(m_nLineStart, m_nLineEnd);
    }

int 
    GetLineStart(void)
    {
        return m_nLineStart;
    }

int 
    GetLineEnd(void)
    {
        return m_nLineEnd;
    }


BOOL 
    IsLanguageArabic(void) 
    { 
        return ((BOOL)TRUE);
    }

    /* Is ith letter in an Arabic font */
BOOL 
    IsArabicFont(int i) 
    {
        _ASSERT(i < m_nLogBufLen);
        return ((BOOL)FALSE);
    }

    /* Sets ith letter to be Arabic Font */
void 
    SetIsArabicFont(int i)
    {
        return;
    }

void 
SetBidiType(int i, int c);


void 
    SetImplicitLevel(int i, int lev) 
    {
        _ASSERT((m_pImplicitLevel) && (i < m_nLogBufLen) && (lev < 256));
         m_pImplicitLevel[i] = (G_BYTE) lev;
    }

G_BYTE 
    GetImplicitLevel(int i) 
    {
        _ASSERT((m_pImplicitLevel) && (i < m_nLogBufLen));
         return m_pImplicitLevel[i];
    }

BOOL 
IsLineSeparator(WCHAR c) 
    {
    #if NDS_VERSION
        if (NDS_NEWLINE(c))
            return ((BOOL)TRUE);
    #endif

        return ((BOOL)((c == '\n') || (c == '\r')));
}

BOOL 
    IsEmbeddedLevelRTL(int i)
    {
        return m_bRTL; 
    }   /* XUnicode */


void 
    SetLogBuf(char *lpsLogBuf)
    {
        memcpy(m_pLogBuf, lpsLogBuf, sizeof(TCHAR) * m_nLogBufLen);
        memcpy(m_pLVBuf, lpsLogBuf, sizeof(TCHAR) * m_nLogBufLen);
    }

CBidiType 
    GetTheBidiType(int i)       
    {
        return m_pBidiType[i];
    }

TCHAR 
    Arabic_w2c(WCHAR w)
    {
        G_BYTE *pTemp;

        pTemp = (G_BYTE *) (&w);

        if (*pTemp == 0)
        {
            return (TCHAR) *(pTemp+1);
        }
#if NDS_VERSION
    else if (*pTemp == 0xE0 || *pTemp == 0xE1)
    {
        return (TCHAR) ' ';  /* control chars are treated as neutrals */
    }
#endif
    else
    {
        return (SimpArb_font2code[*(pTemp+1)] ? SimpArb_font2code[*(pTemp+1)] : *(pTemp+1));
    }
}

#undef LVBIDI


