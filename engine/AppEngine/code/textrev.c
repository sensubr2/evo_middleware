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
*  Task/Module Name    :  Text reversal Module                                *
*  File Name           :  TextRev.c                                           *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG Text reversal            *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.4  $$Author:   surendras  $$Date:   Sep 05 2006 17:22:56  $ *
*                                                                             *
******************************************************************************/


/* This file implements the algorithm for turning a string
** in logical order to a string in visual order.  Logical order means the order
** in which a string was typed in (LtoR).  Visual order corresponds to the left to right
** order in which the chars will be displayed.  Hence, the visual order of a string
** in a right-to-left language like Hebrew is the opposite of the logical order while
** a string in left-to-right language like English has visual order identical to 
** its logical order.  The complication comes when you have a string with both a
** r-to-l language and a l-to-r language.
*/
#include <string.h>

#include "type.h"
#include "apitype.h"
#include "apigui.h"
#include "textrev.h"
#include "language.h"
#include "api_cmm.h"
#include "applog.h"

#define TEXTREV_ALLOCATEMEMORY      APIMalloc
#define TEXTREV_DEALLOCATEMEMORY    APIFree

#define UNICODE_BUFFER_SIZE (1024)
#define MAX_LEN             (512)
#define GET_BIDI_TYPE(i)    f_ptrpBidiType[i]
/* determine number of elements in an array (not bytes) */
#define _COUNT_OF(array)    (sizeof(array)/sizeof(array[0]))

static void _CBiDiLayout (UBYTE *logical_buffer, USHORT log_buf_len, BOOLEAN right_to_left, UBYTE *visual_buffer, USHORT vis_buf_len);
static void _CShapeBuffer (UBYTE *logical_buffer, USHORT log_buf_len, UBYTE *shaped_buffer, USHORT sha_buf_len);
static int f_in_buffer[UNICODE_BUFFER_SIZE/2];
static int f_out_buffer[UNICODE_BUFFER_SIZE/2];

static void ReverseText (UBYTE *string, UBYTE char_set);

static CBidiType f_pBidiType[MAX_LEN]; /* Parallel array to f_pLogBuf.  f_pBidiType[i] is BidiType of f_pLogBuf[i] */
static UBYTE f_pImplicitLevel[MAX_LEN]; /* Parallel array to f_pLogBuf.  f_pImplicitLevel[i] is Implicit Level of f_pLogBuf[i] */
static TCHAR f_pLogBuf[MAX_LEN];        /* This contains chars entirely in Logical encoding and order */
                        /* The only changes this will have against the beginning is that */
                        /* chars can get deleted */
static TCHAR f_pLVBuf[MAX_LEN];         /* This is an intermediate working buffer.  It will get changed as */
                        /* as the algorithm progresses but it will order maintain an order */
                        /* such that f_pLVBuf[i] corresponds to f_pLogBuf[i] */
                        /* It is needed for Arabic Shaping and Ligature in which characters */
                        /* will be replaced with their font char equivalents but the algorithm */
                        /* also requires the use of the CodePage chars. */
static long f_pVisualOrder[MAX_LEN];    /* Expresses visual order */
                            /* f_pLVBuf[f_pVisualOrder[i]] is ith char in visual buffer */
static BOOLEAN f_bRTL;      /* Is reading order right to left */
static int f_nLogBufLen;        /* Length of logical buffer */

static int f_nVisBufMaxLen;  /* Maximum length of visual buf (without NULL terminator) */
static UBYTE * f_pVisBuf; /* output visual buf */
static int *  f_pnVisBufLen;    /* length of visual buf (set at end) */
static UBYTE * f_pVisBufIn;     /* where to put next visual char */
static UBYTE * f_pCP=NULL;/* output FontPage buffer */
static UBYTE * f_pCPIn=NULL;     /* where to put next FontPage */
static BOOLEAN f_bWriteOutputToBufs;        /* should output be written to buffers */
static BOOLEAN f_bWriteOutputToFontPageBuf;/* should output be written to Font Page Buffer */
static int f_nLineStart, f_nLineEnd;    /* Defines line which we are translating right now */

/*
 This pointers are assigned using the following manipulations 

 If the length of the string is less than 512 then the pointer buffer 
 will be assigned with the static buffer else dynamically memory 
 will be allocated and assigned to this pointer.

 Following buffer pointers will use the below strategy
 * f_pBidiType
 * f_pImplicitLevel
 * f_pLogBuf
 * f_pLVBuf 
 * f_pVisualOrder 
*/

static int f_nMaxLen    = MAX_LEN;        /* Maximum Length of the buffer */
static CBidiType *f_ptrpBidiType = NULL;
static UBYTE *f_ptrpImplicitLevel = NULL;
static TCHAR *f_ptrpLogBuf = NULL;
static TCHAR *f_ptrpLVBuf = NULL;
static long *f_ptrpVisualOrder = NULL;


/* Function Protos */
/* If the character is mirrored, returns mirrored char else returns same char */
static int GetMirroredChar(int c);

    /* Logical To Visualize Line starting at nStart and ending and including nEnd */
static void L2VLine(int nStart, int nEnd);
static void BidiResolveSegmentSeparatorsInLine(void);
static void BidiResolveWeakTypesInLine(void);
static void BidiResolveNeutralTypesInLine(void);
static void BidiResolveImplicitLevelsInLine(void);
static void BidiExchangeMirroredCharsInLine(void);
static void BidiReorderResolvedLevelsInLine(void);
static void BidiDeleteDirectionalMarksInLine(void);
static void SetBidiType(int i, int c);
static void OutputLine(void);   /* Writes Bidi Line to VisualBuf */
                    /* Called after all processing on line is over */

    /* Used for Bidi */
    /* Reverse Visual Order of chars [nStart, nEnd] */
    /* i.e. f_pVisualIndex[nStart], f_pVisualIndex[nStart + 1],...,f_pVisualIndex[nEnd] ->  */
    /*      f_pVisualIndex[nEnd],...,f_pVisualIndex[nStart + 1],f_pVisualIndex[nStart] */
static void ReverseVisualOrder(int nStart, int nEnd);
static int GetMaxImplicitLevelInLine(void);
static int GetLeftInVisualBuf(void);
static void DoDeletes(void);

#define IS_VALID(bt)            ((bt) > BTDeleted)
#define IS_STRONG(bt)           (((bt) & BTIsStrongMask) != 0)  
#define IS_STRONG_LEFT(bt)      (((bt) & BTStrongMask) == BTStrongLeft)
#define IS_STRONG_RIGHT(bt)     (((bt) & BTStrongMask) == BTStrongRight)
#define IS_NEUTRAL(bt)          ((bt) == BTNeutral)
#define IS_NUMBER_SEPARATOR(bt) ((bt) == BTNumberSeparator)
#define IS_NUMBER_TERMINATOR(bt) ((bt) == BTNumberTerminator)
#define IS_NUMBER(bt)           (((bt) & BTIsNumberMask) != 0)
#define IS_ARABIC_NUMBER(bt)    (((bt) & BTNumberMask) == BTArabicNumber)
#define IS_EUROPEAN_NUMBER(bt)  (((bt) & BTNumberMask) == BTEuropeanNumber)
#define IS_SEGMENT_SEPARATOR(bt) ((bt) == BTSegmentSeparator)
#define IS_DELETED(bt)          ((bt) == BTDeleted)
#define SET_NEUTRAL(pbt)        (*(pbt) = BTNeutral)
#define SET_ARABIC_NUMBER(pbt)  (*(pbt) = BTArabicNumber)
#define SET_STRONG_LEFT(pbt)    (*(pbt) = BTStrongLeft)
#define SET_STRONG_RIGHT(pbt)   (*(pbt) = BTStrongRight)
#define SET_STRONG(pbt, bRTL)   (*(pbt) = ((bRTL) ? BTStrongRight : BTStrongLeft))
#define SET_DELETED(pbt)        (*(pbt) = BTDeleted)
#define SET_NUMBER_SEPARATOR(pbt) (*(pbt) = BTNumberSeparator)
#define IS_EVEN(i)              (((i) % 2) == 0)
#define IS_ODD(i)               (((i) % 2) == 1)
#define IS_LINE_SEPARATOR(c)    (((c) == '\n') || ((c) == '\r') || ((c) == DVB_NEW_LINE_SB))





/* 0x20 - 0xBF inclusive */
#define FirstLanguageIndependentBidiTypeChar  0x0009
#define LastLanguageIndependentBidiTypeChar  0x00BF
/* Contains BidiTypes common to both Hebrew CodePages. */
static UBYTE LanguageIndependentBidiTypes[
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
    BTNeutral, BTNeutral, BTNeutral, BTNeutral, /* 0xBT - 0xBF */
};

/* 0xC0 - 0xFF inclusive */
/* Hebrew BidiTypes of non-common chars */
static const UBYTE HebrewBidiTypes[255 - LastLanguageIndependentBidiTypeChar] = 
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

#define FirstBidiMirroredChar  0x0028
#define LastBidiMirroredChar  0x00BB
/* Describes Mirrored chars -- those chars which get reverse when direction of */
/* text is right to left. */
/* If the char in the table is 0, the char is not Mirrored. */
/* else the char in the table is the reverse of the char. */
static UBYTE BidiMirroredChars[LastBidiMirroredChar - FirstBidiMirroredChar + 1] = 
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
    (UBYTE)0x87,/* 0x86 DVB enphasis ON  */
    (UBYTE)0x86,/* 0x87 DVB enphasis OFF  */
    0,  /* 0x88 */
    0,  /* 0x89 */
    0,  /* 0x8A */
    (UBYTE)0x9B,/* 0x8B Single Left-pointing Angle quotation mark ) */
    0,  /* 0x8C */
    0,  /* 0x8D */
    0,  /* 0x8E */
    0,  /* 0x8F */
    0,  /* 0x90 */
    (UBYTE)0x92,/* 0x91 Left Single Quotation Mark  */
    (UBYTE)0x91,/* 0x92 Right Single Quotation Mark  */
    (UBYTE)0x94,/* 0x93 Left Double Quotation Mark  */
    (UBYTE)0x93,/* 0x94 Right Double Quotation Mark  */
    0,  /* 0x95 */
    0,  /* 0x96 */
    0,  /* 0x97 */
    0,  /* 0x98 */
    0,  /* 0x99 */
    0,  /* 0x9A */
    (UBYTE)0x8B,/* 0x9B Single Right-pointing Angle quotation mark  */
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
    (UBYTE)0xBB,/* 0xAB Left-pointing Double Angle quotation mark  */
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
    (UBYTE)0xAB,/* 0xBB Right-pointing Double Angle quotation mark  */
};

/*******************************************************************************************
                                STATIC FUNCTIONS
 *****************************************************************************************/
static void 
    PutVisualChar(int c);

static void DeInitTextReversal ( void );    

static int InitTextReversal (int BufferLength);

static void TEXTREV_InitGlobals(void);


/****************Functions Internal To AppEngine ******************************/

/* Function to de-initialize the allocated buffer pointer */
static void DeInitTextReversal ( void )
{
    if(f_nMaxLen > MAX_LEN)
    {
        if(f_ptrpBidiType != NULL)
        {
            TEXTREV_DEALLOCATEMEMORY(f_ptrpBidiType);
        }

        if(f_ptrpImplicitLevel != NULL)
        {
            TEXTREV_DEALLOCATEMEMORY(f_ptrpImplicitLevel);
        }

        if(f_ptrpLogBuf != NULL)
        {
            TEXTREV_DEALLOCATEMEMORY(f_ptrpLogBuf);
        }

        if(f_ptrpLVBuf != NULL)
        {
            TEXTREV_DEALLOCATEMEMORY(f_ptrpLVBuf);
        }

        if(f_ptrpVisualOrder != NULL)
        {
            TEXTREV_DEALLOCATEMEMORY(f_ptrpVisualOrder);
        }
    }

/* Reset the variable after if because 
 * these variables will also be initialised in array based mechanism
 */
    f_ptrpBidiType = NULL;
    f_ptrpImplicitLevel = NULL;
    f_ptrpLogBuf = NULL;
    f_ptrpLVBuf = NULL;
    f_ptrpVisualOrder = NULL;
    f_nMaxLen    = MAX_LEN;        /* Maximum Length of the buffer */


}


/* Function to initialize the buffer pointer according the buffer length */
static int InitTextReversal (int BufferLength)
{
    int errorCode = NOT_OK;
    
    /* If the buffer length is less than the max length then assign the static buffer */
    if(BufferLength <= MAX_LEN)
    {
        f_nMaxLen = MAX_LEN;        /* Maximum Length of the buffer */
        f_ptrpBidiType = f_pBidiType;
        f_ptrpImplicitLevel = f_pImplicitLevel;
        f_ptrpLogBuf = f_pLogBuf;
        f_ptrpLVBuf = f_pLVBuf;
        f_ptrpVisualOrder = f_pVisualOrder;
        errorCode = OK;
    }
    /* If the buffer length is more than or equal to the max length then assign dynamic buffer */
    else if(BufferLength > MAX_LEN)
    {
        f_nMaxLen = BufferLength;        /* Maximum Length of the buffer */

        if(f_ptrpBidiType == NULL)
        {
            f_ptrpBidiType = (CBidiType*)TEXTREV_ALLOCATEMEMORY(BufferLength * sizeof(CBidiType));

            if(f_ptrpBidiType != NULL)
            {
                errorCode = OK;
            }
        }

        if((errorCode == OK) && (f_ptrpImplicitLevel == NULL))
        {
            f_ptrpImplicitLevel = (UBYTE*)TEXTREV_ALLOCATEMEMORY(BufferLength * sizeof(UBYTE));

            if(f_ptrpImplicitLevel == NULL)
            {
                errorCode = NOT_OK;
            }
        }

        if((errorCode == OK) && (f_ptrpLogBuf == NULL))
        {
            f_ptrpLogBuf = (TCHAR*)TEXTREV_ALLOCATEMEMORY(BufferLength * sizeof(TCHAR));

            if(f_ptrpLogBuf == NULL)
            {
                errorCode = NOT_OK;
            }   
        }
        
        if((errorCode == OK) && (f_ptrpLVBuf == NULL))
        {
            f_ptrpLVBuf = (TCHAR*)TEXTREV_ALLOCATEMEMORY(BufferLength * sizeof(TCHAR));

            if(f_ptrpLVBuf == NULL)
            {
                errorCode = NOT_OK;
            }
        }

        if((errorCode == OK) && (f_ptrpVisualOrder == NULL))
        {
            f_ptrpVisualOrder = (long*)TEXTREV_ALLOCATEMEMORY(BufferLength * sizeof(long));

            if(f_ptrpVisualOrder == NULL)
            {
                errorCode = NOT_OK;
            }  
        }

        if(errorCode == NOT_OK)
        {
            DeInitTextReversal();
        }        
    }

    if (errorCode == OK )
    {
        TEXTREV_InitGlobals ();
    }

    return errorCode;
}

/* Function to initialize unitialized global variables */
static void TEXTREV_InitGlobals(void)
{
    EPGE_ENTRY_DBG((" TEXTREV_InitGlobals "));

    if (f_ptrpBidiType)
    {
        memset( f_ptrpBidiType, 0, f_nMaxLen * sizeof(CBidiType));   
    }

    if(f_ptrpImplicitLevel)
    {
        memset( f_ptrpImplicitLevel, 0, f_nMaxLen * sizeof(UBYTE));  
    }

    if(f_ptrpLogBuf)
    {
        memset( f_ptrpLogBuf, 0, f_nMaxLen * sizeof(TCHAR)); 
    }

    if(f_ptrpLVBuf)
    {
        memset( f_ptrpLVBuf, 0, f_nMaxLen * sizeof(TCHAR));  
    }

    if(f_ptrpVisualOrder)
    {
        memset( f_ptrpVisualOrder, 0, f_nMaxLen * sizeof(long)); 
    }

    EPGE_EXIT_DBG((" TEXTREV_InitGlobals "));
}

void 
    TEXTREV_ReverseText(UBYTE * lpsLogBuf, int nLogBufLen, 
                        BOOLEAN bRTL, 
                        UBYTE * lpszVisBuf, int nVisBufMaxLen, int *pnVisBufLen)
    {
        BOOLEAN bHebrew;
        int i;
        int rc = NOT_OK;

        bHebrew = FALSE;
        for (i = 0; lpsLogBuf[i]; i++)
        {
            if (lpsLogBuf[i] >= 0xD0)
            {
                bHebrew = TRUE;
                break;
            }
        }
        if (!bHebrew)
            bRTL = FALSE;  

        f_bRTL = bRTL;
        f_nLogBufLen = nLogBufLen;
        f_nVisBufMaxLen = nVisBufMaxLen;
        f_pVisBuf = lpszVisBuf;
        f_pVisBufIn = lpszVisBuf;
        f_pnVisBufLen = pnVisBufLen;
        f_bWriteOutputToBufs  = (BOOLEAN)(nVisBufMaxLen > 0);
        f_bWriteOutputToFontPageBuf = FALSE;

        rc = InitTextReversal (nVisBufMaxLen);
        
        if (rc == OK)
        {
            for (i = 0; i < nLogBufLen; i++)
            {
                f_ptrpBidiType[i] = BTUninitialized;
            }

            if (f_nLogBufLen == -1)
            {
                APIStrLen(lpsLogBuf, (USHORT *)&f_nLogBufLen);  /* Both of them for safety */
                nLogBufLen = --f_nLogBufLen; 
            }

            *f_pnVisBufLen = 0; /* in case length is accumulated */

            if (f_nLogBufLen > 0)
            {
                BOOLEAN bVisualBufFull = FALSE;
                int nStartLine = 0; /* specifies first char which has not yet been put  */
                                    /* into visual buf */

                memcpy(f_ptrpLogBuf, lpsLogBuf, sizeof(TCHAR) * f_nLogBufLen);
                memcpy(f_ptrpLVBuf, lpsLogBuf, sizeof(TCHAR) * f_nLogBufLen);


                for (i = 0; i < nLogBufLen; i++)
                {
                    const int c = f_ptrpLVBuf[i];
                    if (IS_LINE_SEPARATOR(c))
                    {
                        if (nStartLine < i)
                        {
                            /* The line is not empty */
                            L2VLine(nStartLine, i-1);
                            if (f_bWriteOutputToBufs && (GetLeftInVisualBuf() <= 0))
                            {
                                bVisualBufFull = TRUE;
                                break;
                            }
                        }
                        /* Line Separators maintain their place in visual order. */
                        if (f_bWriteOutputToBufs)
                        {
                            PutVisualChar(c);
                            if (GetLeftInVisualBuf() <= 0)
                            {
                                bVisualBufFull = TRUE;
                                break;
                            }
                        }
                        nStartLine = i + 1;
                    }
                    else
                    {
                        SetBidiType(i, c);
                    }
                } /* end for loop */
                if (!bVisualBufFull && (nStartLine < nLogBufLen))
                {
                    /* Take care of last line */
                    L2VLine(nStartLine, nLogBufLen - 1);
                }
                if (f_bWriteOutputToBufs)
                {   /* terminate the VisualBuf */
                    *f_pVisBufIn = 0;
                    *f_pnVisBufLen = (f_pVisBufIn - f_pVisBuf);
                }
            }   /* end if right to left language and logical is not empty */
            else
            {
                const int nLogLen = f_nLogBufLen;
                *f_pnVisBufLen = nLogLen;
                if (f_bWriteOutputToBufs)
                {
                    /* Need to write output buffers */
                    if (lpsLogBuf != lpszVisBuf)
                    {
                        memmove(lpszVisBuf, lpsLogBuf, f_nLogBufLen);
                    }

                    /* Add Null-terminator just in case */
                    /* input buf did not originally have one */
                    lpszVisBuf[nLogLen] = 0;

                    if (f_bWriteOutputToFontPageBuf)
                    {
                        int j;
                        K_CODEPAGE cpLang = KCP_HEBREW;
                        for (j = 0; j < nLogLen; j++)
                        {
                            f_pCP[j] = cpLang;
                        }
                    }
                }
            }   /* end non right-to-left language */
        }

        DeInitTextReversal();
    }

/******************************************************************************
Function    :   TEXTFMT_ReverseHebrewText
                                                                   
Description :   Constructs the hebrew string in right to left order
                                                                   
Parameters  :                                                       
    UBYTE*          IN  String to be reversed
    UBYTE*          OUT Buffer to return string after reversal
    USHORT          IN  Reversed string length
    BOOLEAN         IN  Right to left flag

Returns     :                                                          
    ILLEGAL_PARAMETER   If the data given is invalid.
    OK                  On success.
******************************************************************************/
int 
    TEXTFMT_ReverseHebrewText (UBYTE *in_string, UBYTE *out_string, USHORT out_str_length, BOOLEAN right_to_left)
    {
        STATUS status = OK;
        USHORT length = 0;
        
        if ((in_string == NULL) || (out_string == NULL))
        {
            status = ILLEGAL_PARAMETER;
        }
        else
        {
            if ((APIStrLen(in_string, &length) ==OK) && (length < out_str_length))
            {
                memset(out_string, 0, out_str_length);

                if (*in_string == DVB_HEBREW_PRE)
                {
                    memcpy(out_string, in_string, length);
                }
                else
                {
                    *out_string = DVB_HEBREW_PRE;
                    memcpy((out_string+1), in_string, length);
                }
                
                /* no need to modify if already in visual order */
                if (right_to_left)
                {
                    ReverseText(out_string, CHARSET_HEBREW);
                }
            }
        }
        
        return status;
    }


/******************************************************************************
Function    :   TEXTFMT_ProcessArabicText
                                                                   
Description :   Constructs arabic string by processing input string
                                                                   
Parameters  :                                                       
    UBYTE*          IN  String to be reversed
    UBYTE*          OUT Buffer to return arabic string after processing
    USHORT          IN  Arabic string length
    BOOLEAN         IN  Right to left flag

Returns     :                                                          
    ILLEGAL_PARAMETER   If the data given is invalid.
    OK                  On success.
******************************************************************************/
int 
    TEXTFMT_ProcessArabicText (UBYTE *in_string, UBYTE *out_string, USHORT out_str_length, BOOLEAN right_to_left)
    {
        STATUS status = OK;
        USHORT length = 0;
        
        if ((in_string == NULL) || (out_string == NULL))
        {
            status = ILLEGAL_PARAMETER;
        }
        else
        {
            if (APIStrLen(in_string, &length) == OK)
            {
                if (*in_string == DVB_ARABIC_PRE)
                {
                    in_string++;
                    length--;
                }

                memset(out_string, 0, out_str_length);

                _CShapeBuffer((UBYTE *)in_string,                   /* input buffer (ISO 8859-6 encoding) */
                                    (USHORT)(length-1),             /* length of input string */
                                    &out_string[1],                 /* output buffer (Unicode encoding) */
                                    (USHORT)(out_str_length-1));    /* size of output buffer */

                out_string[0] = DVB_UNICODE_PRE;
            }
        }

        return status;
    }

/******************************************************************************
Function    :   TEXTFMT_ReverseArabicText
                                                                   
Description :   Constructs the arabic string in right to left order
                                                                   
Parameters  :                                                       
    UBYTE*          IN  String to be reversed
    UBYTE*          OUT Buffer to return string after reversal
    USHORT          IN  Reversed string length
    BOOLEAN         IN  Right to left flag

Returns     :                                                          
    ILLEGAL_PARAMETER   If the data given is invalid.
    OK                  On success.
******************************************************************************/
int 
    TEXTFMT_ReverseArabicText (UBYTE *in_string, UBYTE *out_string, USHORT out_str_length, BOOLEAN right_to_left)
    {
        STATUS status = OK;
        USHORT length = 0;
        
        if ((in_string == NULL) || (out_string == NULL))
        {
            status = ILLEGAL_PARAMETER;
        }
        else
        {
            /* Now reverse the text */
            if (APIStrLen(in_string, &length) == OK)
            {
                /* Don't process if already in visual order (which I don't actually think can happen with Arabic text */
                if (right_to_left)
                {
                    length -= 3;  /* Remove the length of the NULL and DVB Character Code */

                    memset(out_string, 0, out_str_length);

                    _CBiDiLayout (in_string+1, length, TRUE, out_string+1, (USHORT)(out_str_length - 1));

                    out_string[0] = DVB_UNICODE_PRE;
                }
                else
                {
                    memcpy(out_string, in_string, length);
                }
            }
        }

        return status;
    }

/****************************Static Functions *************************************/
    
/* Append character to Visual Output Stream */
    /* Don't use this for NULL terminate */
    /* Instead use TerminateVisualBuf(); */
static void 
    PutVisualChar(int c)
    {
        _ASSERT(f_bWriteOutputToBufs && ((c & 0x00FF) == c) && 
                ((f_pVisBufIn - f_pVisBuf) < f_nVisBufMaxLen));
        *(f_pVisBufIn++) = (UBYTE) c;
    }

    /* How many bytes are there left unoccupied in VisualBuf */
static int 
    GetLeftInVisualBuf()
    {
        _ASSERT(f_bWriteOutputToBufs);
        return f_nVisBufMaxLen - (f_pVisBufIn - f_pVisBuf);
    }

    /* Append FontPage to FontPage Output Stream */
static void 
    PutFontPage(K_CODEPAGE cp)
    {
        _ASSERT(f_bWriteOutputToFontPageBuf && ((f_pCPIn - f_pCP) < f_nVisBufMaxLen));
        *(f_pCPIn++) = cp;
    }

static void 
    SetLine(int nStart, int nEnd)
    {
        AssertValidRange(nStart, nEnd);
        f_nLineStart = nStart;
        f_nLineEnd = nEnd;
    }

static void 
    DecrementLineEnd(int nDec)
    {
        f_nLineEnd -= nDec;
        AssertValidRange(f_nLineStart, f_nLineEnd);
    }

static void 
    SetImplicitLevel(int i, int lev) 
    {
        _ASSERT((f_ptrpImplicitLevel) && (i < f_nLogBufLen) && (lev < 256));
         f_ptrpImplicitLevel[i] = (UBYTE) lev;
    }


/* Set Char in LV Buffer */
static void 
    SetChar(int i, int c)
    {
        _ASSERT((i >= 0) && (i < f_nLogBufLen) && ((c & 0x00FF) == c));
        f_ptrpLVBuf[i] = (TCHAR) c;
    }

    /* Set index of ith char in visual order */
static void 
    SetVisualIndex(int i, int nIndex)
    {
        _ASSERT((i >= 0) && (i < f_nLogBufLen) && (nIndex >= 0) && (nIndex < f_nLogBufLen));
        f_ptrpVisualOrder[i] = nIndex;
    }

/* returns opposite char of input char if char is mirrored */
/* else returns the same char */
static int 
    GetMirroredChar(int c) 
    {
        _ASSERT((0x00FF & c) == c);
        if ((c >= FirstBidiMirroredChar) && (c <= LastBidiMirroredChar))
        {
            UBYTE mc;

            mc = BidiMirroredChars[(unsigned char)c - FirstBidiMirroredChar];
            return (mc == 0) ? c : mc;
        }
        else
        {
            return c;
        }
    }

/* Sets BidiType that of Hebrew character with CodePage code c */
static void 
    SetHebrew(CBidiType *pbt, int c)
    {   
        if (c > LastLanguageIndependentBidiTypeChar)
        {
            /* In Hebrew table */
            _ASSERT((c - LastLanguageIndependentBidiTypeChar - 1) < _COUNT_OF(HebrewBidiTypes));
            *pbt = HebrewBidiTypes[c - LastLanguageIndependentBidiTypeChar - 1];
        }
        else if (c >= FirstLanguageIndependentBidiTypeChar)
        {
            /* In independent table */
            _ASSERT((c - FirstLanguageIndependentBidiTypeChar) < _COUNT_OF(LanguageIndependentBidiTypes));
            *pbt = LanguageIndependentBidiTypes[c - FirstLanguageIndependentBidiTypeChar];
        }
        else
        {
            /* all chars underneath 0x20 are neutral */
            *pbt = BTNeutral;
        }
    }


/* Sets Bidi Type of the ith char to the class of character c */
static void 
    SetBidiType(int i, int c)
    {
        _ASSERT(i < f_nLogBufLen);

        SetHebrew(&f_ptrpBidiType[i], c);
    }

/* This function will convert SegmentSeparators */
/* into strong base directions. (L1) */
static void 
    BidiResolveSegmentSeparatorsInLine()
    {
        BOOLEAN bIsBaseDirectionRTL;
        int nEnd;
        int nStart;
        int i;

        bIsBaseDirectionRTL = f_bRTL;
        nEnd = f_nLineEnd;
        nStart = f_nLineStart;
        for (i = nStart; i <= nEnd; i++)
        {
            CBidiType *prBT;
            
            prBT = &GET_BIDI_TYPE(i);
            if (IS_SEGMENT_SEPARATOR(*prBT))
            {
                SET_STRONG(prBT, bIsBaseDirectionRTL);
            }
        }
    }



/* Resolves BTNumberSeparator, BTNumberTerminator, BTEuropeanNumber */
/* Output string should have no separators or terminators. */
/* Instead, these will be converted to Neutral, European Numbers  */
/* as appropriate. */
static void 
    BidiResolveWeakTypesInLine()
    {
        int nEnd;
        int nStart;
        int i;

        nEnd = f_nLineEnd;
        nStart = f_nLineStart;
        
        /* Apply P1-P3 */
        /* Resolve Number Separators & Terminators */
        for (i = nStart; i <= nEnd; i++)
        {
            CBidiType *prBT;
            
            prBT = &GET_BIDI_TYPE(i);

            if (IS_NUMBER_TERMINATOR(*prBT))
            {
                /* NumberTerminator in Hebrew */
                /* Win95 is treated as separator */
                SET_NUMBER_SEPARATOR(prBT);
            }

            if (IS_NUMBER_SEPARATOR(*prBT))
            {
                if ((i > nStart) && (i < nEnd) &&
                    IS_NUMBER(GET_BIDI_TYPE(i-1)) &&
                    IS_NUMBER(GET_BIDI_TYPE(i+1)))
                {
                    /* P1 */
                    *prBT = GET_BIDI_TYPE(i-1);
                }
                else
                {
                    /* P3 */
                    SET_NEUTRAL(prBT);
                }
            }
        } /* end for loop */
    }


/* pre-condition: should only be neutrals, strongs, and numbers in text */
/* post-conditon: only strong and numbers */
static void 
    BidiResolveNeutralTypesInLine()
    {
        BOOLEAN bIsLastDirectionRTL = f_bRTL;

        int nEnd;
        int nNextNonNeutral = -1;       /* index of next element which is not neutral */
        BOOLEAN bIsNextDirectionRTL = FALSE;/* direction of Next NonNeutral vis-a-vis */
                                        /* resolving neutrals (N3) */
        int i;

        nEnd = f_nLineEnd;
        for (i = f_nLineStart; i <= nEnd; i++)
        {
            CBidiType *prBT ;

            prBT = &GET_BIDI_TYPE(i);
            if (IS_NEUTRAL(*prBT))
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
#ifdef BIDI_RESOLVE_NEUTRAL_TYPES_UNICODE_BASED
                            /*ULive01716595- As per the Unicode BiDi Algorithm, Any remaining neutrals take the embedding direction.*/
                            bIsNextDirectionRTL = f_bRTL;//bIsLastDirectionRTL;/*f_bRTL();    XUnicode */
#else
                            bIsNextDirectionRTL = bIsLastDirectionRTL;/*f_bRTL();    XUnicode */
#endif /*BIDI_RESOLVE_NEUTRAL_TYPES_UNICODE_BASED*/
                            break;
                        }
                        else
                        {
                            CBidiType btNext;
                            
                            btNext = GET_BIDI_TYPE(j);
                            if (IS_STRONG(btNext))
                            {
                                bIsNextDirectionRTL = (BOOLEAN)IS_STRONG_RIGHT(btNext);
                                break;
                            }
                            else if (IS_EUROPEAN_NUMBER(btNext))
                            {
                                /* N3(a,b) */
                                bIsNextDirectionRTL = bIsLastDirectionRTL;
                                break;
                            }
                            else
                            {
                                _ASSERT(IS_NEUTRAL(btNext));
                            }
                        }
                    } /* end while */
                    nNextNonNeutral = j;
                } /* end finding next direction */

                if (bIsLastDirectionRTL == bIsNextDirectionRTL)
                {
                    /* N1 */
                    SET_STRONG(prBT, bIsLastDirectionRTL);
                }
                else
                {
                    /* N2 */
                    SET_STRONG(prBT, f_bRTL);
                }
            }
            else
            {
                /* Not neutral */
                if (IS_STRONG(*prBT))
                {
                    bIsLastDirectionRTL = (BOOLEAN)IS_STRONG_RIGHT(*prBT);
                }
                else
                {
                    /* Last direction will not change in this case - N3(a,b) */
                    _ASSERT(IS_EUROPEAN_NUMBER(*prBT));
                }
            } /* end not neutral */
        } /* end for */
    }

/* pre-condition: Should only be Strongs & Numbers in line */
/* post-condition: Implicit Level array is initialized */
static void 
    BidiResolveImplicitLevelsInLine()
    {
        
        /* XUnicode: Since e will be dynamic based on Embedding Level,  */
        /* will need to change. */
        int e;
        int nEnd;
        int nDeltaL,    /* if char is Left,   level = embedded level + nDeltaL */
            nDeltaR,    /* if char is Right,  level = embedded level + nDeltaR */
            nDeltaN;    /* if char is Number, level = embedded level + nDeltaN */
        int i;
            
        e = f_bRTL ? 1 : 0;

        /* See table 3-7 on page 3-21 */

        if (IS_EVEN(e))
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

        nEnd = f_nLineEnd;
        for (i = f_nLineStart; i <= nEnd; i++)
        {
            CBidiType bt;
            
            bt = GET_BIDI_TYPE(i);

            if (IS_STRONG_RIGHT(bt))
            {
                SetImplicitLevel(i, e + nDeltaR);
            }
            else if (IS_STRONG_LEFT(bt))
            {
                SetImplicitLevel(i, e + nDeltaL);
            }
            else if (IS_NUMBER(bt))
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
static void 
    DoDeletes()
    {
        int src, dst;

        for (src = f_nLineStart, dst = f_nLineStart; src <= f_nLineEnd; src++, dst++)
        {
            if (IS_DELETED(GET_BIDI_TYPE(src)))
            {
                dst--;
            }
            else if (src != dst)
            {
                f_ptrpLogBuf[dst] = f_ptrpLogBuf[src];
                f_ptrpLVBuf[dst] = f_ptrpLVBuf[src];
                f_ptrpBidiType[dst] = f_ptrpBidiType[src];
            }
        }
        DecrementLineEnd(src - dst);
    }

/* Gets rid of Directional Markers */
/* Should be done before shaping/ligatures because these */
/* depend on previous chars */
static void 
    BidiDeleteDirectionalMarksInLine()
    {
        /* Get rid of directional markers */
        int c, i;

        for (i = f_nLineStart; i <= f_nLineEnd; i++)
        {
            c = f_ptrpLVBuf[i];
            if ((c == 253) || (c == 254))
            {
                SET_DELETED(&GET_BIDI_TYPE(i));
            }
        }
        DoDeletes();
    }

/* Sets Mirrored chars to correct direction  */
/* in LVBuf. */
/* pre-condition: BidiTypes determined */
static void 
    BidiExchangeMirroredCharsInLine()
    {
        int i;
            
        for (i = f_nLineStart; i <= f_nLineEnd; i++)
        {
            /* Numbers are all left to right so... */
            if (IS_STRONG_RIGHT(GET_BIDI_TYPE(i)))
            {
                SetChar(i, GetMirroredChar(f_ptrpLVBuf[i]));
            }
        }
    }

/* Initializes Visual Order Buffer */
/* pre-condition: Implicit Level buffer has been */
/*                initialized and directional marks */
/*                have been deleted. */
static void 
    BidiReorderResolvedLevelsInLine()
    {
        int j, nMaxLevel;

        /* Initialize Visual order to logical order */
        for (j = f_nLineStart; j <= f_nLineEnd; j++)
        {
            SetVisualIndex(j, j);
        }

        /* While maxLevel > 0, reverse runs of chars with maxLevel and decrement */
        /* their Implicit level. */
        for (nMaxLevel = GetMaxImplicitLevelInLine(); nMaxLevel > 0; nMaxLevel--)
        {
            int i, nRunLength = 0;  /* length of run of characters whose implicit level is */
                                /* nMaxLev */

            for (i = f_nLineStart; i <= f_nLineEnd; i++)
            {
                /* Can use i instead of f_pVisualOrder[i] since */
                /* a swapped char will always maintain same level as */
                /* that which it is swapped with. */
                if (f_ptrpImplicitLevel[i] == nMaxLevel)
                {
                    SetImplicitLevel(i, nMaxLevel - 1);
                    nRunLength++;
                }
                else if (nRunLength)
                {
                    /* Exitting run */
                    _ASSERT(f_ptrpImplicitLevel[i] < nMaxLevel);
                    ReverseVisualOrder(i - nRunLength, i - 1);
                    nRunLength = 0;
                }
            } /* end pass over string */
            if (nRunLength)
                ReverseVisualOrder(f_nLineEnd - nRunLength + 1, f_nLineEnd);
        }/* iteration over nMaxLevels */
    }

/* returns Maximum Implicit Level in Line */
/* If empty line returns 0 */
static int 
    GetMaxImplicitLevelInLine() 
    {
        int nMax = 0;
        int i;
        
        for (i = f_nLineStart; i <= f_nLineEnd; i++)
        {
            _ASSERT(f_ptrpImplicitLevel[i] >= 0);
            if (f_ptrpImplicitLevel[i] > nMax)
            {
                nMax = f_ptrpImplicitLevel[i];
            }
        }
        _ASSERT(nMax < 4);  /* XUNICODE: In Windows since there is are no explicit levels */
                            /* Maximum should be 3 */
        return nMax;
    }

/* Reverses Visual order of chars f_pVisualOrder[nStart],...,f_pVisualOrder[nEnd] */
static void 
    ReverseVisualOrder(int nStart, int nEnd)
    {
        int nNumPairs, i;

        AssertValidRange(nStart, nEnd);

        nNumPairs = (nEnd - nStart + 1) / 2;

        for (i = 0; i < nNumPairs; i++)
        {
            /* swap nStart + i, nEnd - i */
            int nTemp;

            nTemp  =(int) (f_ptrpVisualOrder[nStart + i]);
            SetVisualIndex(nStart + i, f_ptrpVisualOrder[nEnd - i]);
            SetVisualIndex(nEnd - i, nTemp);
        }
    }



static void 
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
static void 
    OutputLine()
    {
        K_CODEPAGE cp;
        int i;

        cp = KCP_HEBREW;

        if (f_bWriteOutputToBufs)
        {
            const int nLineLen = f_nLineEnd - f_nLineStart + 1;
            if (nLineLen > GetLeftInVisualBuf())
            {
                f_nLineEnd = f_nLineStart + GetLeftInVisualBuf() - 1;
            }
            for (i = f_nLineStart; i <= f_nLineEnd; i++)
            {
                if (f_bWriteOutputToFontPageBuf)
                {
                    PutFontPage(cp);
                }
                PutVisualChar(f_ptrpLVBuf[f_ptrpVisualOrder[i]]);
            }
        }
        else
        {
            *f_pnVisBufLen += (f_nLineEnd - f_nLineStart + 1);
        }
    }

/*******************************************************************************
 *
 *  Function Name : _CBiDiLayout
 *  Description   : A wrapper around CBiDiLayout function to make sure that buffers
 *                  of correct alignment are used.
 *    
 ******************************************************************************/
static void 
    _CBiDiLayout (UBYTE *logical_buffer, USHORT log_buf_len, BOOLEAN right_to_left, 
        UBYTE *visual_buffer, USHORT vis_buf_len)
    {
        int out_str_len = 0;
    
        memset (f_in_buffer,0, sizeof (f_in_buffer));
        memset (f_out_buffer,0, sizeof (f_out_buffer));

        memcpy (f_in_buffer, logical_buffer, (size_t)log_buf_len);  /* Word aligned input buffer */

        CBiDiLayout ((USHORT*)f_in_buffer,               /* Unicode input string */
                        log_buf_len/2,          /* Number of unicode input characters */
                        (BOOLEAN)right_to_left, /* TRUE if right-to-left reading order */
                        (USHORT*)f_out_buffer,           /* Output buffer (Unicode encoding) */
                        vis_buf_len/2,          /* Number of unicode output characters */
                        &out_str_len);          /* Legth of output string - NOT USED */
    
        memcpy (visual_buffer, f_out_buffer,(size_t)vis_buf_len); /* Word aligned output buffer */
    }

/*******************************************************************************
 *
 *  Function Name : _CShapeBuffer
 *  Description   : A wrapper around CShapeBuffer function to make sure that buffers
 *                  of correct alignment are used.
 *    
 ******************************************************************************/
static void 
    _CShapeBuffer (UBYTE *logical_buffer, USHORT log_buf_len, UBYTE *shaped_buffer, USHORT sha_buf_len)
    {
        int out_buf_len = 0;

        memset (f_out_buffer, 0, sizeof (f_out_buffer));
    
        CShapeBuffer ((char *)logical_buffer,   /* Unicode input string */
                        log_buf_len,            /* Input buffer lenght */
                        (USHORT*)f_out_buffer,           /* Shaped otput buffer */
                        sha_buf_len,            /* Shaped output buffer lenght */
                        &out_buf_len);          /* Legth of output string - NOT USED */

        memcpy (shaped_buffer, f_out_buffer, (size_t)sha_buf_len);
    }

/****************************************************************************/
/* Function Name:  ReverseText                                              */
/*                                                                          */
/* Description:    Applies special formating rules for reversed text.  First*/
/*                 pass through the string, look for the new line characters*/
/*                 reversing english and numbers on the way.  Once a new    */
/*                 reverse the complete string (between the new line chars. */
/****************************************************************************/
static void 
    ReverseText(UBYTE *pString, UBYTE Charset)
    {
        USHORT LogicalLength = 0;
        int DisplayLength = 0;

        if (Charset == CHARSET_HEBREW)
        {
            UBYTE  TempBuf[MAX_LEN];

            UBYTE *ptrTempBuffer = NULL;
            int MaxAllocatedLength = 0;

            APIStrLen(pString, &LogicalLength);

            /* dont actuly do it if there is nothing to revers */
            if (LogicalLength > 2)
            {
                if(LogicalLength > MAX_LEN)
                {
                    MaxAllocatedLength = LogicalLength;

                    ptrTempBuffer = (UBYTE *)TEXTREV_ALLOCATEMEMORY(MaxAllocatedLength);

                    if (ptrTempBuffer == NULL)
                    {
                        MaxAllocatedLength = 0;
                    }
                }
                else
                {
                    ptrTempBuffer = TempBuf;
                    MaxAllocatedLength = MAX_LEN;
                }

                if ( ptrTempBuffer )
                {
                    /* don't pass in the DVB prefix, and the length shouldn't have the prefix or NULL included */
                    TEXTREV_ReverseText(pString+1, LogicalLength-2, TRUE, ptrTempBuffer, MaxAllocatedLength, &DisplayLength);
                    if (DisplayLength <= LogicalLength)
                    {
                        memcpy(pString+1, ptrTempBuffer, DisplayLength);
                    }

                    if(MaxAllocatedLength > MAX_LEN)
                    {
                        TEXTREV_DEALLOCATEMEMORY(ptrTempBuffer);
                    }
               }
            }
            pString[0] = CHARSET_HEBREW;

        } /* if CHARSET_HEBREW */
    }
