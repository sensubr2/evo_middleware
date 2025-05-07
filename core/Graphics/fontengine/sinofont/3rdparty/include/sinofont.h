/*****************************************************************************
*  Copyright (c) 1995  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    CORE 3.1
*  Task/Module Name    :    
*  File Name           :
*  Author              :    Prakash kumar
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.1  $$Author:   prakashk  $$Date:   Feb 02 2007 17:06:20  $
*
******************************************************************************/
#ifdef  SINOTYPEFONT_USED
#ifndef SINOFONT_H
#define SINOFONT_H

#include <math.h>
#include <type.h>
#include <apitype.h>
#include <apigui.h>
//#include <coregui.h>
#include <api_cmm.h>

#ifndef Bool
#define Bool int
#endif

#ifndef ABS
#define ABS( a )     ( (a) < 0 ? -(a) : (a) )
#endif
#ifndef min
#define min( a, b )     ( (a) < (b) ? (a) : (b) )
#endif
#ifndef max
#define max( a, b )     ( (a) > (b) ? (a) : (b) )
#endif

#define precision_bits 6
#define precision 64
#define precision_jitter 2
#define precision_half 32

#define ST_CAN_MOVEBIT
#ifdef ST_CAN_MOVEBIT
#define St_Zoom_X(x) (((((((x)*st_word_states.bjxzoom))+st_word_states.bjx)*st_zoomlevw)>>14)-st_zoomaddx)
#define St_Zoom_Y(y) (((((((y)*st_word_states.bjyzoom))+st_word_states.bjy)*st_zoomlevh)>>14)-st_zoomaddy)
#define TRUNC( x )    ( (x) >> precision_bits )
#else
#define St_Zoom_X(x) (((((((x)*st_word_states.bjxzoom))+st_word_states.bjx)*st_zoomlevw)/16384)-st_zoomaddx)
#define St_Zoom_Y(y) (((((((y)*st_word_states.bjyzoom))+st_word_states.bjy)*st_zoomlevh)/16384)-st_zoomaddy)
#define TRUNC( x )    ((x)>0 ? ( (x) >> precision_bits ):( -((-(x)+precision-1) >> precision_bits) ))
#endif

#define TRUNC_CEILING( x ) (((x) + precision - 1) >> precision_bits)
#define TRUNC_FLOOR( x ) ((x) >> precision_bits)
#define FRAC( x )     ( (x) & (precision - 1) )
#define FMulDiv( a, b, c )  ( (a) * (b) / (c) )
#define FLOOR( x )    ( (x) & -precision )
#define CEILING( x )  ( ((x) + precision - 1) & -precision )

/****  Program Setup Begin ****/
#define HK2001
#define ST_MAX_BUFSIZE 2500
#define ST_MAX_FONT_SIZE 100
#define ST_MIN_FONT_SIZE 5
#define START_AT_TOP 1

#define ST_COLOR_NUM 100

#define ST_MAX_BUFWORD_NUM 100
#define ST_WORD_BUF_W 24
#define ST_WORD_BUF_H 24
#define ST_WORD_BUF_SIZE ST_WORD_BUF_W*ST_WORD_BUF_H
/****  Program Setup end  ****/

#define CHOOSE_LEVEL    5

enum St_OutputMode_
{
    LevOutput,
    IndexOutput,
    TranOutput
};
typedef enum St_OutputMode_  St_OutputMode;

#define HEADER_SKIP 136 /* size of starting char[] part of struct ST_FONTHEADER */
struct ST_FONTHEADER_
{
    char    HeadMaker[4];
    char    PruData[12];
    char    CopyRight[100];
    char    FontName[20];
    int     FontCodeMode;
    int     OffsetHead;
    int     OffsetData;
    int     OffsetPot;
    int     OffsetInfo;
    int     OffsetFHPot;
    int     OffsetHalfFHPot;
    int     OffsetUnicodeTab;
    int     HeadLen;
    int     DataLen;
    int     PotLen;
    int     InfoLen;
    int     AddWordNum;
    int     OffsetAddData;
    int     OffsetBig5Tab;
    int     OffsetJISTab;
    int     OffsetEUCTab;
    int     OffsetKSCTab;
    int     HalfFHWidth[96+128];
};

struct St_Font_States_
{
    int             fontmode;
    UBYTE*          halffhpot;
    UBYTE*          fhpot;
    int             maxwordnum;
/*  unsigned short* UnicodeTab;*/
    UBYTE*          UnicodeTab;
    int             halffhnum;
    int**           charw;
    UBYTE*          big5togbktab;
    UBYTE*          jistogbktab;
    UBYTE*          euctoshifttab;
    UBYTE*          ksctounitab;
    signed char*    font_datc;
    UBYTE*          font_bjpot;
    UBYTE*          font_head;
    UBYTE*          font_data;
    int             maxbjno;
};

struct St_Glyph_States_
{
    int             lastX;
    int             lastY;
    int             minX;
    int             minY;
    int             maxX;
    int             maxY;
    int             top;
    int             bottom;
};

struct St_Word_States_
{
    int             bjno;
    int             bjx;
    int             bjxzoom;
    int             bjy;
    int             bjyzoom;
    int             antilev;
    int             fontw;
    int             fonth;
    int             fontlevw;
    int             fontlevh;
    UBYTE*          usecolortab;
    UBYTE*          antibuf;
    UBYTE*          lpaibuf;
    int             antibufsize;
    int             fontn;
    int             bufferx;
    int             buffery;
    int             buffersize;
    Bool            usefd;
    Bool            bSharp;
    int             hlevzoom;
    int             wlevzoom;
    int             zoomdot;
    St_OutputMode   outputmode;
    int             backcol;
    Bool            usegoubian;
    Bool            startattop;
};

struct ST_BUFWORD_
{
    int wordid;
    int wordidmode;
    int halffhid;
    int antilev;
    int count;
    int fontw;
    int fonth;
    int isgoubian;
#if ST_WORD_BUF_SIZE
    UBYTE wordbuf[ST_WORD_BUF_SIZE];
#endif
};

void St_GetCharWidth(int *fontsizew,int *fontsizeh,UBYTE *testword,int wordcodemode,int halffhid,
                 void *font_states);

extern STATUS St_Maindraw_TrueColor(int *fontsizew,int *fontsizeh,UBYTE *testword,int wordcodemode,int halffhid,
                 void *font_states,UBYTE *aibuf,int antilevel,int mode,int back_col, int fore_col, int goubian_col,
                 int isbufword,int usefd,int zoomdot, int ui16PalletteIndex );

extern STATUS St_Maindraw(int *fontsizew,int *fontsizeh,UBYTE *testword,int wordcodemode,int halffhid,
                 void *font_states,UBYTE *aibuf,int antilevel,int mode,int back_col, int fore_col, int goubian_col,
                 int isbufword,int usefd,int zoomdot, int ui16PalletteIndex );

extern int St_AutoMatch(unsigned char ForeColor,unsigned char BackColor,int TranColor, OSDYUVCOLOUR  *Palette, int antilev, int ui16TotalPalletteIndex, int renderMode);

#endif  /*SINOFONT_H*/
#endif  /*SINOTYPEFONT_USED*/

