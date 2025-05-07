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
*  Author              :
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
*  $Revision:   1.3  $$Author:   prakashk  $$Date:   Apr 10 2007 11:54:40  $
*
******************************************************************************/

#ifdef  SINOTYPEFONT_USED
#include "sinofont.h"
#include "type.h"
#include "davinciapi.h"
#include "davincifm.h"
/****  Defination begin ****/
UBYTE bmp1[ST_MAX_BUFSIZE];

typedef struct ST_FONTHEADER_ ST_FONTHEADER;

typedef struct St_Font_States_ St_Font_States;

typedef struct St_Glyph_States_ St_Glyph_States;

typedef struct St_Word_States_ St_Word_States;

typedef struct ST_BUFWORD_ ST_BUFWORD;
/****  Defination End  ****/

/****  Parameters  Begin  ****/
#if ST_MAX_BUFWORD_NUM
ST_BUFWORD st_bufword[ST_MAX_BUFWORD_NUM];
#endif
int St_Fill_Dot[ST_MAX_FONT_SIZE*4+2][50];
int St_Line_Dotnum[ST_MAX_FONT_SIZE*4+2];
UBYTE *st_pfillbmp;

int st_zoomlevh,st_zoomlevw;
int st_zoomaddx,st_zoomaddy;

St_Word_States st_word_states;
St_Glyph_States glyph_states;

unsigned char   *st_datadat;
unsigned char   *st_headdat;
unsigned char   *st_bjpot;
signed char     *st_datc;
/****  Parameters  end  ****/

/* Get color index in the palette. */
static int GetColAlphaIndex(OSDYUVCOLOUR *Palette,unsigned char r,unsigned char g,unsigned char b,int PerCor, int ui16TotalPalletteIndex, unsigned char a);

/****  Array Definations  Begin  ****/
/* Left fill bitmask */
static const UBYTE  LMask[8] =
{ 0xFF, 0x7F, 0x3F, 0x1F, 0x0F, 0x07, 0x03, 0x01 };

/* Right fill bitmask */
static const UBYTE  RMask[8] =
{ 0x80, 0xC0, 0xE0, 0xF0, 0xF8, 0xFC, 0xFE, 0xFF };

static const UBYTE antilevbuf_low[256]=
{0,1,1,2,1,2,2,3,1,2,2,3,2,3,3,4,0,1,1,2,1,2,2,3,1,2,2,3,2,3,3,4,0,1,1,2,1,2,2,3,1,2,2,3,2,3,3,4,0,1,1,2,1,2,2,3,1,2,2,3,2,3,3,4,0,1,1,2,1,2,2,3,1,2,2,3,2,3,3,4,0,1,1,2,1,2,2,3,1,2,2,3,2,3,3,4,0,1,1,2,1,2,2,3,1,2,2,3,2,3,3,4,0,1,1,2,1,2,2,3,1,2,2,3,2,3,3,4,0,1,1,2,1,2,2,3,1,2,2,3,2,3,3,4,0,1,1,2,1,2,2,3,1,2,2,3,2,3,3,4,0,1,1,2,1,2,2,3,1,2,2,3,2,3,3,4,0,1,1,2,1,2,2,3,1,2,2,3,2,3,3,4,0,1,1,2,1,2,2,3,1,2,2,3,2,3,3,4,0,1,1,2,1,2,2,3,1,2,2,3,2,3,3,4,0,1,1,2,1,2,2,3,1,2,2,3,2,3,3,4,0,1,1,2,1,2,2,3,1,2,2,3,2,3,3,4};
static const UBYTE antilevbuf_up[256]=
{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4};
static const UBYTE antilevbuf_1[256]=
{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2};
static const UBYTE antilevbuf_2[256]=
{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2};
static const UBYTE antilevbuf_3[256]=
{0,0,0,0,1,1,1,1,1,1,1,1,2,2,2,2,0,0,0,0,1,1,1,1,1,1,1,1,2,2,2,2,0,0,0,0,1,1,1,1,1,1,1,1,2,2,2,2,0,0,0,0,1,1,1,1,1,1,1,1,2,2,2,2,0,0,0,0,1,1,1,1,1,1,1,1,2,2,2,2,0,0,0,0,1,1,1,1,1,1,1,1,2,2,2,2,0,0,0,0,1,1,1,1,1,1,1,1,2,2,2,2,0,0,0,0,1,1,1,1,1,1,1,1,2,2,2,2,0,0,0,0,1,1,1,1,1,1,1,1,2,2,2,2,0,0,0,0,1,1,1,1,1,1,1,1,2,2,2,2,0,0,0,0,1,1,1,1,1,1,1,1,2,2,2,2,0,0,0,0,1,1,1,1,1,1,1,1,2,2,2,2,0,0,0,0,1,1,1,1,1,1,1,1,2,2,2,2,0,0,0,0,1,1,1,1,1,1,1,1,2,2,2,2,0,0,0,0,1,1,1,1,1,1,1,1,2,2,2,2,0,0,0,0,1,1,1,1,1,1,1,1,2,2,2,2};
static const UBYTE antilevbuf_4[256]=
{0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2};
/****  Array Definations end  ****/


Bool St_FillBuf()
{
    int     i,j,k;
    int     *tmptr;
    int     e1, e2;
    int     c1,c2,f1,f2;
    UBYTE*  pLine;
    int     bufferx=st_word_states.bufferx;
    int     fontlevw=st_word_states.fontlevw;
    int     top;
    int     ii,jj,tmpk;
    int     fontlevw_1=fontlevw-1;

    k=glyph_states.top-st_word_states.buffery+1;
    if (k>0)
        memset(St_Line_Dotnum+(st_word_states.buffery<<2),0,(k<<2));

    glyph_states.bottom=max(glyph_states.bottom,0);
    glyph_states.top=min(glyph_states.top,st_word_states.buffery-1);
    if (st_word_states.startattop)
    {
        pLine=st_pfillbmp+(st_word_states.buffery-1-glyph_states.bottom)*bufferx;
        bufferx=-bufferx;
    }
    else
        pLine=st_pfillbmp+glyph_states.bottom*bufferx;

    top=glyph_states.top;
    for (i=glyph_states.bottom;i<=top;i++,pLine+=bufferx)
    {
        k=St_Line_Dotnum[i];
        if (k==2)
        {
            tmptr=St_Fill_Dot[i];
            if (tmptr[1]>tmptr[0])
            {
                e1 = TRUNC_CEILING( tmptr[0] );
                e2 = TRUNC_FLOOR( tmptr[1] );
            }
            else
            {
                e1 = TRUNC_CEILING( tmptr[1] );
                e2 = TRUNC_FLOOR( tmptr[0] );
            }
            if (e2<e1)
                e2=e1;
            if ( e2 > fontlevw_1 )
                e2 = fontlevw_1;
            if ( e2 >e1 )
            {
                c1 = (e1 >> 3);
                c2 = (e2 >> 3);

                f1 = e1 & 7;
                f2 = e2 & 7;

                if ( c1 != c2 )
                {
                    pLine[c1++] |= LMask[f1];
                    if ( c2 > c1 )
                        memset( pLine + c1, 0xFF, c2 - c1 );

                    pLine[c2] |= RMask[f2];
                }
                else
                    pLine[c1] |= ( LMask[f1] & RMask[f2] );
            }
            else if (e2 ==e1)
            {
                c1 = (e1 >> 3);
                f1 = e1 & 7;
                pLine[c1] |= ( 0x80>>f1 );
            }
        }
        else if (k>1)
        {
            tmptr=St_Fill_Dot[i];
            for (ii=1;ii<k;ii++)
            {
                tmpk=tmptr[ii];
                jj=ii;
                while (jj!=0 && tmptr[jj-1]>tmpk)
                {
                    tmptr[jj]=tmptr[jj-1];
                    jj--;
                }
                tmptr[jj]=tmpk;
            }
            for (j=1;j<k;j+=2)
            {
                e1 = TRUNC_CEILING( tmptr[j-1] );
                e2 = TRUNC_FLOOR( tmptr[j] );
                if (e2<e1)
                    e2=e1;
                if ( e2 > fontlevw_1 )
                    e2 = fontlevw_1;
                if ( e2 >e1 )
                {
                    c1 = (e1 >> 3);
                    c2 = (e2 >> 3);

                    f1 = e1 & 7;
                    f2 = e2 & 7;

                    if ( c1 != c2 )
                    {
                        pLine[c1++] |= LMask[f1];
                        if ( c2 > c1 )
                            memset( pLine + c1, 0xFF, c2 - c1 );

                        pLine[c2] |= RMask[f2];
                    }
                    else
                        pLine[c1] |= ( LMask[f1] & RMask[f2] );
                }
                else if (e2 ==e1)
                {
                    c1 = (e1 >> 3);
                    f1 = e1 & 7;
                    pLine[c1] |= ( 0x80>>f1 );
                }
            }
        }
        St_Line_Dotnum[i]=0;
    }
    return 1;
}

Bool St_Line_Up(int x1,int y1,int x2,int y2,int miny,int maxy,Bool bUp)
{
    int Dx, Dy;
    int e1, e2, f1, size;
    int Ix, Rx, Ax;

    Dx = x2 - x1;
    Dy = y2 - y1;
    if ( Dy <= 0 || y2 < miny || y1 > maxy )
    {
        return 1;
    }

    if ( y1 < miny )
    {
        x1 += FMulDiv( Dx, miny - y1, Dy );
      e1  = TRUNC( miny );
      f1  = FRAC( miny );
    }
    else
    {
      e1 = TRUNC( y1 );
      f1 = FRAC( y1 );
    }

    if ( y2 > maxy )
    {
      e2  = TRUNC( maxy );
    }
    else
    {
      e2 = TRUNC( y2 );
    }

    if ( e1 == e2 ) /* Vertical line less than 1 pixel */
    {
        return 1;
    }
    else
    {
        x1 += FMulDiv( Dx, precision - f1, Dy );
        e1 += 1;
    }
    size = e2 - e1 + 1;

    if ( Dx > 0 )
    {
      Ix = (Dx<<precision_bits) / Dy;
      Rx = (Dx<<precision_bits) % Dy;
      Dx = 1;
    }
    else
    {
      Ix = -( ((-Dx)<<precision_bits) / Dy );
      Rx =    ((-Dx)<<precision_bits) % Dy;
      Dx = -1;
    }

    Ax  = -Dy;

    if (bUp)
    {
        while ( size > 0 )
        {
            if (e1>=0)
            {
                St_Fill_Dot[e1][St_Line_Dotnum[e1]]=max(x1,0);
                St_Line_Dotnum[e1]++;
            }
            e1++;

            x1 += Ix;
            Ax += Rx;
            if ( Ax >= 0 )
            {
                Ax -= Dy;
                x1 += Dx;
            }
            size--;
        }
        glyph_states.top=max(glyph_states.top,e1-1);
    }
    else
    {
        while ( size > 0 )
        {
            if (e1<=0)
            {
                St_Fill_Dot[-e1][St_Line_Dotnum[-e1]]=max(x1,0);
                St_Line_Dotnum[-e1]++;
            }
            e1++;

            x1 += Ix;
            Ax += Rx;
            if ( Ax >= 0 )
            {
                Ax -= Dy;
                x1 += Dx;
            }
            size--;
        }
        glyph_states.bottom=min(glyph_states.bottom,1-e1);
    }
    return 1;
}

Bool St_Line_To(int x,int y)
{
    if (FRAC(y)==0)
    {
        y++;
    }
    if (y>glyph_states.lastY)
    {
        St_Line_Up(glyph_states.lastX,glyph_states.lastY,x,y,
            glyph_states.minY,glyph_states.maxY,1);
    }
    else
    {
        St_Line_Up(glyph_states.lastX,-(glyph_states.lastY),x,-y,
            -(glyph_states.maxY),-(glyph_states.minY),0);
    }
    glyph_states.lastX=x;
    glyph_states.lastY=y;

    return 1;
}

Bool St_Bezier_To(int x2,int y2,int x3,int y3, int x4,int y4)
{
    int     i,n1,n2,n3;
    int     fax, fbx, fcx,  fay, fby, fcy;
    int     tmpx, tmpy;
    int     tmpn;
    int     x1,y1;

    x1=glyph_states.lastX;
    y1=glyph_states.lastY;
    tmpn=st_word_states.fontn;
    if (tmpn==2)
    {
        if (ABS(x4-x1)>640 || ABS(y4-y1)>640)
            tmpn=3;
    }
    switch (tmpn)
    {
    case 2:
#ifdef ST_CAN_MOVEBIT
        tmpx=(x1+(x2+x3)*3+x4)>>3;
        tmpy=(y1+(y2+y3)*3+y4)>>3;
#else
        tmpx=(x1+(x2+x3)*3+x4)/8;
        tmpy=(y1+(y2+y3)*3+y4)/8;
#endif
        St_Line_To(tmpx,tmpy);
        break;
    case 3:
        tmpx=((x1<<3)+6*((x2<<1)+x3)+x4)/27;
        tmpy=((y1<<3)+6*((y2<<1)+y3)+y4)/27;
        St_Line_To(tmpx,tmpy);

        tmpx=(x1+6*(x2+(x3<<1))+(x4<<3))/27;
        tmpy=(y1+6*(y2+(y3<<1))+(y4<<3))/27;
        St_Line_To(tmpx,tmpy);
        break;
    default:
        fcx = (x2 - x1) * 3;
        fbx = (x3 - x2) * 3 - fcx;
        fax = (x4 - x1) - fcx - fbx;

        fcy = (y2 - y1) * 3;
        fby = (y3 - y2) * 3 - fcy;
        fay = (y4 - y1) - fcy - fby;
        n1=tmpn;
        n2=n1*n1;
        n3=n2*n1;

        for (i=1;i<tmpn;i++)
        {
            tmpx=fax*i*i*i/n3+fbx*i*i/n2+fcx*i/n1+x1;
            tmpy=fay*i*i*i/n3+fby*i*i/n2+fcy*i/n1+y1;
            St_Line_To(tmpx,tmpy);
        }

        break;
    }
    St_Line_To(x4,y4);
    return 1;
}

void St_Draw_BJ()
{
    int             x1,x2,x3,x4,y1,y2,y3,y4;
    int             x11,x22,x33,x44,y11,y22,y33,y44;
    int             i,xh1;
    signed char*    datpt;
    int             closenum;
    int             closecommandnum,commandbyte;
    int             halfdata;
    UBYTE           thecommand=0;
    int             startx,starty;
    UBYTE*          commandbuf;

    st_word_states.bjx<<=(precision_bits+7);
    st_word_states.bjy<<=(precision_bits+7);
    st_word_states.bjxzoom<<=precision_bits;
    st_word_states.bjyzoom<<=precision_bits;

    datpt=st_datc+st_word_states.bjno;
    closenum=*datpt;
    datpt++;

    glyph_states.maxX=(st_word_states.fontlevw<<precision_bits)-precision_half-1;
    glyph_states.maxY=(st_word_states.fontlevh<<precision_bits)-precision_half-1;
    glyph_states.minX=-precision_half-1;
    glyph_states.minY=-precision_half-1;
    glyph_states.bottom=glyph_states.maxY;
    glyph_states.top=0;

    for(i=0;i<closenum;i++)
    {
        x1=*datpt;
        datpt++;
        y1=*datpt;
        datpt++;

        glyph_states.lastX=startx=St_Zoom_X(x1);
        glyph_states.lastY=starty=St_Zoom_Y(y1);
        if (FRAC(starty)==0)
        {
            starty++;
            glyph_states.lastY++;
        }

        closecommandnum=*datpt;
        datpt++;

        commandbyte=(closecommandnum+1)>>1;
        commandbuf=(UBYTE*)datpt;
        datpt+=commandbyte;

        for(xh1=0;xh1<closecommandnum;xh1++)
        {
            if((xh1&1)==1)
            {
                thecommand=((UBYTE)(*commandbuf)) & 0x0F;
                commandbuf++;
            }
            else
            {
                thecommand=(((UBYTE)*commandbuf)>>4) & 0x0F;
            }
            switch (thecommand)
            {
            case 2:
                x1=*datpt;
                datpt++;
                x22=St_Zoom_X(x1);
                glyph_states.lastX=x22;
                break;
            case 1:
                y1=*datpt;
                datpt++;
                x22=glyph_states.lastX;
                y22=St_Zoom_Y(y1);
                St_Line_To(x22,y22);
                break;
            case 8:
                halfdata = (((UBYTE)*datpt)>>4) & 0x0F;
                if(halfdata>8)
                {
                    halfdata=8-halfdata;
                }
                else if(halfdata==8)
                {
                    halfdata=-halfdata;
                }
                x2=x1+halfdata;

                halfdata = ((UBYTE)*datpt) & 0x0F;
                if(halfdata>8)
                {
                    halfdata=8-halfdata;
                }
                else if(halfdata==8)
                {
                    halfdata=-halfdata;
                }
                y2=y1+halfdata;
                datpt++;

                halfdata = (((UBYTE)*datpt)>>4) & 0x0F;
                if(halfdata>8)
                {
                    halfdata=8-halfdata;
                }
                else if(halfdata==8)
                {
                    halfdata=-halfdata;
                }
                x3=x2+halfdata;
                halfdata=((UBYTE)*datpt) & 0x0F;
                if(halfdata>8)
                {
                    halfdata=8-halfdata;
                }
                else if(halfdata==8)
                {
                    halfdata=-halfdata;
                }
                y3=y2+halfdata;
                datpt++;

                halfdata = (((UBYTE)*datpt)>>4) & 0x0F;
                if(halfdata>8)
                {
                    halfdata=8-halfdata;
                }
                else if(halfdata==8)
                {
                    halfdata=-halfdata;
                }
                x4=x3+halfdata;
                halfdata=((UBYTE)*datpt) & 0x0F;
                if(halfdata>8)
                {
                    halfdata=8-halfdata;
                }
                else if(halfdata==8)
                {
                    halfdata=-halfdata;
                }
                y4=y3+halfdata;
                datpt++;
                x22=St_Zoom_X(x2);
                x33=St_Zoom_X(x3);
                x44=St_Zoom_X(x4);
                y22=St_Zoom_Y(y2);
                y33=St_Zoom_Y(y3);
                y44=St_Zoom_Y(y4);

                St_Bezier_To(x22,y22,x33,y33,x44,y44);
                x1=x4;
                y1=y4;
                break;
            case 0:
                x22=St_Zoom_X(*datpt);
                datpt++;
                y22=St_Zoom_Y(*datpt);
                datpt++;
                x33=St_Zoom_X(*datpt);
                datpt++;
                y33=St_Zoom_Y(*datpt);
                datpt++;

                x1=*datpt;
                datpt++;
                y1=*datpt;
                datpt++;

                x44=St_Zoom_X(x1);
                y44=St_Zoom_Y(y1);

                St_Bezier_To(x22,y22,x33,y33,x44,y44);
                break;
            case 3:
                x1=*datpt;
                datpt++;
                y1=*datpt;
                datpt++;
                x22=St_Zoom_X(x1);
                y22=St_Zoom_Y(y1);
                St_Line_To(x22,y22);
                break;
            case 4:
                x4=*datpt;
                datpt++;
                x44=St_Zoom_X(x4);
                y44=glyph_states.lastY;
                x22=glyph_states.lastX;

                y2=y1+ABS((x4-x1)*2/3);
                y22=St_Zoom_Y(y2);
                x33=x44;
                y33=y22;

                St_Bezier_To(x22,y22,x33,y33,x44,y44);
                x1=x4;
                break;
            case 5:
                x4=*datpt;
                datpt++;
                x44=St_Zoom_X(x4);
                y44=glyph_states.lastY;

                x22=glyph_states.lastX;
                y2=y1-ABS((x4-x1)*2/3);
                y22=St_Zoom_Y(y2);
                x33=x44;
                y33=y22;

                St_Bezier_To(x22,y22,x33,y33,x44,y44);
                x1=x4;
                break;
            case 6:
                y4=*datpt;
                datpt++;
                x44=glyph_states.lastX;
                y44=St_Zoom_Y(y4);

                y22=glyph_states.lastY;
                y33=y44;
                x2=x1-ABS((y4-y1)*2/3);
                x22=St_Zoom_X(x2);
                x33=x22;
                St_Bezier_To(x22,y22,x33,y33,x44,y44);
                y1=y4;
                break;
            case 7:
                y4=*datpt;
                datpt++;
                x44=glyph_states.lastX;
                y44=St_Zoom_Y(y4);

                y22=glyph_states.lastY;
                y33=y44;
                x2=x1+ABS((y4-y1)*2/3);
                x22=St_Zoom_X(x2);
                x33=x22;
                St_Bezier_To(x22,y22,x33,y33,x44,y44);
                y1=y4;
                break;
            case 9:
                x22=glyph_states.lastX;
                y22=St_Zoom_Y(*datpt);
                datpt++;
                St_Line_To(x22,y22);

                x44=St_Zoom_X(*datpt);
                datpt++;
                y44=St_Zoom_Y(*datpt);
                datpt++;
                x11=glyph_states.lastX;
                y11=glyph_states.lastY;
                x22=x11;
                y22=y11+(y44-y11)*2/3;
                x33=x44+(x11-x44)*2/3;
                y33=y44;
                St_Bezier_To(x22,y22,x33,y33,x44,y44);

                x22=St_Zoom_X(*datpt);
                y22=glyph_states.lastY;
                datpt++;
                St_Line_To(x22,y22);

                x44=St_Zoom_X(*datpt);
                datpt++;
                y44=St_Zoom_Y(*datpt);
                datpt++;
                x11=glyph_states.lastX;
                y11=glyph_states.lastY;
                x22=x11-(x11-x44)*2/3;
                y22=y11;
                x33=x44;
                y33=y44+(y11-y44)*2/3;
                St_Bezier_To(x22,y22,x33,y33,x44,y44);

                y22=St_Zoom_Y(*datpt);
                datpt++;
                x22=glyph_states.lastX;
                St_Line_To(x22,y22);

                x44=St_Zoom_X(*datpt);
                datpt++;
                y44=St_Zoom_Y(*datpt);
                datpt++;
                x11=glyph_states.lastX;
                y11=glyph_states.lastY;
                x22=x11;
                y22=y11-(y11-y44)*2/3;
                x33=x44-(x44-x11)*2/3;
                y33=y44;
                St_Bezier_To(x22,y22,x33,y33,x44,y44);

                x22=St_Zoom_X(*datpt);
                y22=glyph_states.lastY;
                datpt++;
                St_Line_To(x22,y22);

                x44=startx;
                y44=starty;
                x11=glyph_states.lastX;
                y11=glyph_states.lastY;
                x22=x11+(x44-x11)*2/3;
                y22=y11;
                x33=x44;
                y33=y44-(y44-y11)*2/3;
                St_Bezier_To(x22,y22,x33,y33,x44,y44);
                break;
            case 10:
                x1 = *datpt;
                x22 = glyph_states.lastX;
                y22 = St_Zoom_Y(*(datpt+1));
                x33 = St_Zoom_X(x1);
                y33 = y22;
                x44 = x33;
                y44 = glyph_states.lastY;
                St_Line_To(x22,y22);
                glyph_states.lastX=x33;
                St_Line_To(x44,y44);
                datpt+=2;
                break;
            case 11:
                y1 = *(datpt+1);
                x22 = St_Zoom_X(*datpt);
                y22 = glyph_states.lastY;
                x33 = x22;
                y33 = St_Zoom_Y(y1);
                x44 = glyph_states.lastX;
                y44 = y33;
                glyph_states.lastX=x22;
                St_Line_To(x33,y33);
                glyph_states.lastX=x44;
                datpt+=2;
                break;
            case 12:
                halfdata = ((((unsigned char)*datpt)>>4) & 0x0F);
                if(halfdata>8)
                {
                    halfdata=8-halfdata;
                }
                else if(halfdata==8)
                {
                    halfdata=-8;
                }
                x1+=halfdata;
                halfdata = (((unsigned char)*datpt) & 0x0F);
                if(halfdata>8)
                {
                    halfdata=8-halfdata;
                }
                else if(halfdata==8)
                {
                    halfdata=-8;
                }
                y1+=halfdata;
                x22 = St_Zoom_X(x1);
                y22 = St_Zoom_Y(y1);
                St_Line_To(x22,y22);
                datpt++;
                break;
            case 13:
                x4=*(datpt+2);
                y4=*(datpt+3);
                halfdata = ((((unsigned char)*datpt)>>4) & 0x0F);
                if(halfdata>8)
                {
                    halfdata=8-halfdata;
                }
                else if(halfdata==8)
                {
                    halfdata=-8;
                }
                x2 = x1 + (x4-x1)/4*1 + halfdata;
                halfdata = (((unsigned char)*datpt) & 0x0F);
                if(halfdata>8)
                {
                    halfdata=8-halfdata;
                }
                else if(halfdata==8)
                {
                    halfdata=-8;
                }
                y2 = y1 + (y4-y1)/4*1 + halfdata;
                halfdata = ((((unsigned char)*(datpt+1))>>4) & 0x0F);
                if(halfdata>8)
                {
                    halfdata=8-halfdata;
                }
                else if(halfdata==8)
                {
                    halfdata=-8;
                }
                x3 = x1 + (x4-x1)/4*3 + halfdata;
                halfdata = (((unsigned char)*(datpt+1)) & 0x0F);
                if(halfdata>8)
                {
                    halfdata=8-halfdata;
                }
                else if(halfdata==8)
                {
                    halfdata=-8;
                }
                y3 = y1 + (y4-y1)/4*3 + halfdata;
                x1=x4;
                y1=y4;
                x22 = St_Zoom_X(x2);
                y22 = St_Zoom_Y(y2);
                x33 = St_Zoom_X(x3);
                y33 = St_Zoom_Y(y3);
                x44 = St_Zoom_X(x1);
                y44 = St_Zoom_Y(y1);
                St_Bezier_To(x22,y22,x33,y33,x44,y44);
                datpt+=4;
                break;
            case 14:
                x4=*(datpt+3);
                y4=*(datpt+4);
                halfdata = ((((unsigned char)*datpt)>>4) & 0x0F);
                if(halfdata>8)
                {
                    halfdata=8-halfdata;
                }
                else if(halfdata==8)
                {
                    halfdata=-8;
                }
                x2 = x1 + (x4-x1)/4*1 + halfdata;
                halfdata = (((unsigned char)*datpt) & 0x0F);
                if(halfdata>8)
                {
                    halfdata=8-halfdata;
                }
                else if(halfdata==8)
                {
                    halfdata=-8;
                }
                y2 = y1 + (y4-y1)/4*1 + halfdata;
                x3 = *(datpt+1);
                y3 = *(datpt+2);
                x1 = x4;
                y1 = y4;
                x22 = St_Zoom_X(x2);
                y22 = St_Zoom_Y(y2);
                x33 = St_Zoom_X(x3);
                y33 = St_Zoom_Y(y3);
                x44 = St_Zoom_X(x1);
                y44 = St_Zoom_Y(y1);
                St_Bezier_To(x22,y22,x33,y33,x44,y44);
                datpt+=5;
                break;
            case 15:
                x2 = *datpt;
                y2 = *(datpt+1);
                x4=*(datpt+3);
                y4=*(datpt+4);
                halfdata = ((((unsigned char)*(datpt+2))>>4) & 0x0F);
                if(halfdata>8)
                {
                    halfdata=8-halfdata;
                }
                else if(halfdata==8)
                {
                    halfdata=-8;
                }
                x3 = x1 + (x4-x1)/4*3 + halfdata;
                halfdata = (((unsigned char)*(datpt+2)) & 0x0F);
                if(halfdata>8)
                {
                    halfdata=8-halfdata;
                }
                else if(halfdata==8)
                {
                    halfdata=-8;
                }
                y3 = y1 + (y4-y1)/4*3 + halfdata;
                x1=x4;
                y1=y4;
                x22 = St_Zoom_X(x2);
                y22 = St_Zoom_Y(y2);
                x33 = St_Zoom_X(x3);
                y33 = St_Zoom_Y(y3);
                x44 = St_Zoom_X(x1);
                y44 = St_Zoom_Y(y1);
                St_Bezier_To(x22,y22,x33,y33,x44,y44);
                datpt+=5;
                break;
            }
        }
        if (glyph_states.lastY!=starty)
        {
            St_Line_To(startx,starty);
        }
    }
    St_FillBuf();
}

void St_Anti16lev()
{
    int     i,j;
    int     point;
    int     bufferx=st_word_states.bufferx;
    int     tmpx=bufferx<<1;
    int     addpoint=bufferx<<2;
    int     tmpx1=tmpx+bufferx;
    int     tmppoint;
    int     x=st_word_states.fontw>>1;
    int     lebit=st_word_states.fontw & 1;
    int     bmp_1,bmp_2,bmp_3,bmp_4;
    int     fonth=st_word_states.fonth;
    UBYTE*  antibuf=st_word_states.antibuf;
    tmppoint=0;

    for (j=0;j<fonth;j++,tmppoint+=addpoint)
    {
        point=tmppoint;
        for (i=0;i<x;i++,point++)
        {
            bmp_1=st_pfillbmp[point];
            bmp_2=st_pfillbmp[point+bufferx];
            bmp_3=st_pfillbmp[point+tmpx];
            bmp_4=st_pfillbmp[point+tmpx1];
            *(antibuf++)=
                antilevbuf_up[bmp_1]+
                antilevbuf_up[bmp_2]+
                antilevbuf_up[bmp_3]+
                antilevbuf_up[bmp_4];
            *(antibuf++)=
                antilevbuf_low[bmp_1]+
                antilevbuf_low[bmp_2]+
                antilevbuf_low[bmp_3]+
                antilevbuf_low[bmp_4];
        }
        if (lebit)
        {
            *(antibuf++)=
                antilevbuf_up[st_pfillbmp[point]]+
                antilevbuf_up[st_pfillbmp[point+bufferx]]+
                antilevbuf_up[st_pfillbmp[point+tmpx]]+
                antilevbuf_up[st_pfillbmp[point+tmpx1]];
        }
    }
}

void St_Anti12lev()
{
    int     i,j;
    int     point;
    int     bufferx=st_word_states.bufferx;
    int     tmpx=bufferx<<1;
    int     addpoint=bufferx+tmpx;
    int     tmppoint;
    int     x=st_word_states.fontw>>1;
    int     lebit=st_word_states.fontw & 1;
    int     bmp_1,bmp_2,bmp_3;
    int     fonth=st_word_states.fonth;
    UBYTE*  antibuf=st_word_states.antibuf;
    tmppoint=0;

    for (j=0;j<fonth;j++,tmppoint+=addpoint)
    {
        point=tmppoint;
        for (i=0;i<x;i++,point++)
        {
            bmp_1=st_pfillbmp[point];
            bmp_2=st_pfillbmp[point+bufferx];
            bmp_3=st_pfillbmp[point+tmpx];
            *(antibuf++)=
                antilevbuf_up[bmp_1]+
                antilevbuf_up[bmp_2]+
                antilevbuf_up[bmp_3];
            *(antibuf++)=
                antilevbuf_low[bmp_1]+
                antilevbuf_low[bmp_2]+
                antilevbuf_low[bmp_3];
        }
        if (lebit)
        {
            *(antibuf++)=
                antilevbuf_up[st_pfillbmp[point]]+
                antilevbuf_up[st_pfillbmp[point+bufferx]]+
                antilevbuf_up[st_pfillbmp[point+tmpx]];
        }
    }
}

void St_Anti8lev()
{
    int     i,j;
    int     point;
    int     bufferx=st_word_states.bufferx;
    int     addpoint=bufferx<<1;
    int     tmppoint;
    int     x=st_word_states.fontw>>1;
    int     lebit=st_word_states.fontw & 1;
    int     bmp_1,bmp_2;
    int     fonth=st_word_states.fonth;
    UBYTE*  antibuf=st_word_states.antibuf;
    tmppoint=0;

    for (j=0;j<fonth;j++,tmppoint+=addpoint)
    {
        point=tmppoint;
        for (i=0;i<x;i++,point++)
        {
            bmp_1=st_pfillbmp[point];
            bmp_2=st_pfillbmp[point+bufferx];
            *(antibuf++)=
                antilevbuf_up[bmp_1]+
                antilevbuf_up[bmp_2];
            *(antibuf++)=
                antilevbuf_low[bmp_1]+
                antilevbuf_low[bmp_2];
        }
        if (lebit)
        {
            *(antibuf++)=
                antilevbuf_up[st_pfillbmp[point]]+
                antilevbuf_up[st_pfillbmp[point+bufferx]];
        }
    }
}

void St_Anti4lev()
{
    int     i,j;
    int     point;
    int     bufferx=st_word_states.bufferx;
    int     addpoint=bufferx<<1;
    int     tmppoint;
    int     x=st_word_states.fontw>>2;
    int     lebit=st_word_states.fontw & 3;
    int     bmp_1,bmp_2;
    int     fonth=st_word_states.fonth;
    UBYTE*  antibuf=st_word_states.antibuf;
    tmppoint=0;

    for (j=0;j<fonth;j++,tmppoint+=addpoint)
    {
        point=tmppoint;
        for (i=0;i<x;i++,point++)
        {
            bmp_1=st_pfillbmp[point];
            bmp_2=st_pfillbmp[point+bufferx];

            *(antibuf++)=
                antilevbuf_1[bmp_1]+
                antilevbuf_1[bmp_2];
            *(antibuf++)=
                antilevbuf_2[bmp_1]+
                antilevbuf_2[bmp_2];
            *(antibuf++)=
                antilevbuf_3[bmp_1]+
                antilevbuf_3[bmp_2];
            *(antibuf++)=
                antilevbuf_4[bmp_1]+
                antilevbuf_4[bmp_2];
        }
        switch (lebit)
        {
        case 1:
            bmp_1=st_pfillbmp[point];
            bmp_2=st_pfillbmp[point+bufferx];
            *(antibuf++)=
                antilevbuf_1[bmp_1]+
                antilevbuf_1[bmp_2];
            break;
        case 2:
            bmp_1=st_pfillbmp[point];
            bmp_2=st_pfillbmp[point+bufferx];
            *(antibuf++)=
                antilevbuf_1[bmp_1]+
                antilevbuf_1[bmp_2];
            *(antibuf++)=
                antilevbuf_2[bmp_1]+
                antilevbuf_2[bmp_2];
            break;
        case 3:
            bmp_1=st_pfillbmp[point];
            bmp_2=st_pfillbmp[point+bufferx];
            *(antibuf++)=
                antilevbuf_1[bmp_1]+
                antilevbuf_1[bmp_2];
            *(antibuf++)=
                antilevbuf_2[bmp_1]+
                antilevbuf_2[bmp_2];
            *(antibuf++)=
                antilevbuf_3[bmp_1]+
                antilevbuf_3[bmp_2];
            break;
        }
    }
}

void St_Anti6lev()
{
    int     i,j;
    int     point;
    int     bufferx=st_word_states.bufferx;
    int     tmpx=bufferx<<1;
    int     addpoint=bufferx+tmpx;
    int     tmppoint;
    int     x=st_word_states.fontw>>2;
    int     lebit=st_word_states.fontw & 3;
    int     bmp_1,bmp_2,bmp_3;
    int     fonth=st_word_states.fonth;
    UBYTE*  antibuf=st_word_states.antibuf;
    tmppoint=0;

    for (j=0;j<fonth;j++,tmppoint+=addpoint)
    {
        point=tmppoint;
        for (i=0;i<x;i++,point++)
        {
            bmp_1=st_pfillbmp[point];
            bmp_2=st_pfillbmp[point+bufferx];
            bmp_3=st_pfillbmp[point+tmpx];

            *(antibuf++)=
                antilevbuf_1[bmp_1]+
                antilevbuf_1[bmp_2]+
                antilevbuf_1[bmp_3];
            *(antibuf++)=
                antilevbuf_2[bmp_1]+
                antilevbuf_2[bmp_2]+
                antilevbuf_2[bmp_3];
            *(antibuf++)=
                antilevbuf_3[bmp_1]+
                antilevbuf_3[bmp_2]+
                antilevbuf_3[bmp_3];
            *(antibuf++)=
                antilevbuf_4[bmp_1]+
                antilevbuf_4[bmp_2]+
                antilevbuf_4[bmp_3];
        }
        switch (lebit)
        {
        case 1:
            bmp_1=st_pfillbmp[point];
            bmp_2=st_pfillbmp[point+bufferx];
            bmp_3=st_pfillbmp[point+tmpx];
            *(antibuf++)=
                antilevbuf_1[bmp_1]+
                antilevbuf_1[bmp_2]+
                antilevbuf_1[bmp_3];
            break;
        case 2:
            bmp_1=st_pfillbmp[point];
            bmp_2=st_pfillbmp[point+bufferx];
            bmp_3=st_pfillbmp[point+tmpx];
            *(antibuf++)=
                antilevbuf_1[bmp_1]+
                antilevbuf_1[bmp_2]+
                antilevbuf_1[bmp_3];
            *(antibuf++)=
                antilevbuf_2[bmp_1]+
                antilevbuf_2[bmp_2]+
                antilevbuf_2[bmp_3];
            break;
        case 3:
            bmp_1=st_pfillbmp[point];
            bmp_2=st_pfillbmp[point+bufferx];
            bmp_3=st_pfillbmp[point+tmpx];
            *(antibuf++)=
                antilevbuf_1[bmp_1]+
                antilevbuf_1[bmp_2]+
                antilevbuf_1[bmp_3];
            *(antibuf++)=
                antilevbuf_2[bmp_1]+
                antilevbuf_2[bmp_2]+
                antilevbuf_2[bmp_3];
            *(antibuf++)=
                antilevbuf_3[bmp_1]+
                antilevbuf_3[bmp_2]+
                antilevbuf_3[bmp_3];
            break;
        }
    }
}

void St_Fd16lev()
{
    int fontw=st_word_states.fontw;
    UBYTE *antibuf=st_word_states.antibuf;
    int point=fontw;
    int point1,point2;
    int iendx;

    iendx=st_word_states.antibufsize-fontw;

    for (;point<iendx;point++)
    {
        if(antibuf[point]>12)
        {
            point1=point+fontw;
            point2=point-fontw;
            if(antibuf[point1]==0)
            {
                antibuf[point]=12;
                antibuf[point1]=3;
            }
            if(antibuf[point2]==0)
            {
                antibuf[point]=12;
                antibuf[point2]=3;
            }
        }
        else if(antibuf[point]>8)
        {
            point1=fontw+point;
            point2=point-fontw;
            if(antibuf[point1]==0)
            {
                antibuf[point1]=3;
            }
            if(antibuf[point2]==0)
            {
                antibuf[point2]=3;
            }
        }
        else if(antibuf[point]>3)
        {
            point1=fontw+point;
            point2=point-fontw;
            if(antibuf[point1]==0)
            {
                antibuf[point1]=2;
            }
            if(antibuf[point2]==0)
            {
                antibuf[point2]=2;
            }
        }
    }
}

void St_Fd12lev()
{
    int fontw=st_word_states.fontw;
    UBYTE *antibuf=st_word_states.antibuf;
    int point=fontw;
    int point1,point2;
    int iendx;
    iendx=st_word_states.antibufsize-fontw;
    for (;point<iendx;point++)
    {
        if(antibuf[point]==12)
        {
            point1=fontw+point;
            point2=point-fontw;
            if(antibuf[point1]==0)
            {
                antibuf[point]=8;
                antibuf[point1]=3;
            }
            if(antibuf[point2]==0)
            {
                antibuf[point]=8;
                antibuf[point2]=3;
            }
        }
        else if(antibuf[point]==8)
        {
            point1=fontw+point;
            point2=point-fontw;
            if(antibuf[point1]==0)
            {
                antibuf[point1]=2;
            }
            if(antibuf[point2]==0)
            {
                antibuf[point2]=2;
            }
        }
    }
}

void St_Fd6lev()
{
    int fontw=st_word_states.fontw;
    UBYTE *antibuf=st_word_states.antibuf;
    int point=fontw;
    int point1,point2;
    int iendx;
    iendx=st_word_states.antibufsize-fontw;
    for (;point<iendx;point++)
    {
        if(antibuf[point]==4)
        {
            point1=fontw+point;
            point2=point-fontw;
            if(antibuf[point1]==0)
            {
                antibuf[point1]=1;
            }
            if(antibuf[point2]==0)
            {
                antibuf[point2]=1;
            }
        }
        else if(antibuf[point]==6)
        {
            point1=fontw+point;
            point2=point-fontw;
            if(antibuf[point1]==0)
            {
                antibuf[point]=4;
                antibuf[point1]=2;
            }
            if(antibuf[point2]==0)
            {
                antibuf[point]=4;
                antibuf[point2]=2;
            }
        }
    }
}

void St_Fd4lev()
{
    int fontw=st_word_states.fontw;
    UBYTE *antibuf=st_word_states.antibuf;
    int point=fontw;
    int point1,point2;
    int iendx;
    iendx=st_word_states.antibufsize-fontw;
    for (;point<iendx;point++)
    {
        if(antibuf[point]==4)
        {
            point1=fontw+point;
            point2=point-fontw;
            if(antibuf[point1]==0)
            {
                antibuf[point]=3;
                antibuf[point1]=1;
            }
            if(antibuf[point2]==0)
            {
                antibuf[point]=3;
                antibuf[point2]=1;
            }
        }
    }
}

void St_Fd8lev()
{
    int fontw=st_word_states.fontw;
    UBYTE *antibuf=st_word_states.antibuf;
    int point=fontw;
    int point1,point2;
    int iendx;
    iendx=st_word_states.antibufsize-fontw;
    for (;point<iendx;point++)
    {
        if(antibuf[point]==8)
        {
            point1=fontw+point;
            point2=point-fontw;
            if(antibuf[point1]==0)
            {
                if (antibuf[point2]==8)
                    antibuf[point]=6;
                antibuf[point1]=2;
            }
            if(antibuf[point2]==0)
            {
                if (antibuf[point1]==8)
                    antibuf[point]=6;
                antibuf[point2]=2;
            }
        }
    }
}

void St_OutPut()
{
    int     i;
    int     size=st_word_states.antibufsize;
    int     tmpbackcol;
    UBYTE*  antibuf=st_word_states.antibuf;
    UBYTE*  usecolortab=st_word_states.usecolortab;
    UBYTE*  lpaibuf=st_word_states.lpaibuf;
    switch (st_word_states.outputmode)
    {
    case IndexOutput:
        tmpbackcol=usecolortab[0];
        usecolortab[0]=st_word_states.backcol;
        for (i=0;i<size;i++)
        {
            antibuf[i]=usecolortab[antibuf[i]];
        }
        usecolortab[0]=tmpbackcol;
        break;
    case TranOutput:
        for (i=0;i<size;i++)
        {
            if (antibuf[i]!=0)
                lpaibuf[i]=usecolortab[antibuf[i]];
        }
        break;
    case LevOutput:
        break;
    }
}

#if ST_MAX_BUFWORD_NUM
int St_FindBufWord(int wordid, int wordidmode, int halffhid)
{
    int i;
    for (i=0;i<ST_MAX_BUFWORD_NUM;i++)
    {
        if (st_bufword[i].count==0)
            return 0;
        if (st_bufword[i].wordid==wordid && st_bufword[i].wordidmode==wordidmode && st_bufword[i].halffhid==halffhid &&
            st_bufword[i].antilev==st_word_states.antilev &&
            st_bufword[i].fonth==st_word_states.fonth && st_bufword[i].fontw==st_word_states.fontw &&
            st_bufword[i].isgoubian==st_word_states.usegoubian)
        {
            memcpy(st_word_states.antibuf,st_bufword[i].wordbuf,st_word_states.antibufsize);
            St_OutPut();
            for (i=0;i<ST_MAX_BUFWORD_NUM;i++)
            {
                if (st_bufword[i].count==0)
                    break;
                if (st_bufword[i].count<ST_MAX_BUFWORD_NUM)
                    st_bufword[i].count++;
                if (st_bufword[i].wordid==wordid && st_bufword[i].wordidmode==wordidmode && st_bufword[i].halffhid==halffhid &&
                    st_bufword[i].antilev==st_word_states.antilev &&
                    st_bufword[i].fontw==st_word_states.fontw && st_bufword[i].fonth==st_word_states.fonth &&
                    st_bufword[i].isgoubian==st_word_states.usegoubian)
                    st_bufword[i].count=1;
            }
            return 1;
        }
    }
    return 0;
}

int St_AddBufWord(int wordid, int wordidmode, int halffhid)
{
    int i;
    for (i=0;i<ST_MAX_BUFWORD_NUM;i++)
    {
        if (st_bufword[i].count==0)
        {
            memcpy(st_bufword[i].wordbuf,st_word_states.antibuf,st_word_states.antibufsize);
            st_bufword[i].wordid=wordid;
            st_bufword[i].wordidmode=wordidmode;
            st_bufword[i].halffhid=halffhid;
            st_bufword[i].antilev=st_word_states.antilev;
            st_bufword[i].count=1;
            st_bufword[i].fontw=st_word_states.fontw;
            st_bufword[i].fonth=st_word_states.fonth;
            st_bufword[i].isgoubian=st_word_states.usegoubian;
            break;
        }
        if (st_bufword[i].count<ST_MAX_BUFWORD_NUM)
        {
            st_bufword[i].count++;
        }
        else if (st_bufword[i].count==ST_MAX_BUFWORD_NUM)
        {
            memcpy(st_bufword[i].wordbuf,st_word_states.antibuf,st_word_states.antibufsize);
            st_bufword[i].wordid=wordid;
            st_bufword[i].wordidmode=wordidmode;
            st_bufword[i].halffhid=halffhid;
            st_bufword[i].antilev=st_word_states.antilev;
            st_bufword[i].count=1;
            st_bufword[i].fontw=st_word_states.fontw;
            st_bufword[i].fonth=st_word_states.fonth;
            st_bufword[i].isgoubian=st_word_states.usegoubian;
            for (i=i+1;i<ST_MAX_BUFWORD_NUM;i++)
            {
                if (st_bufword[i].count==0)
                    break;
                if (st_bufword[i].count<ST_MAX_BUFWORD_NUM)
                {
                    st_bufword[i].count++;
                }
            }
            break;
        }
    }
    return 1;
}
#endif

void St_GouBian()
{
    int     i,j;
    int     fonth=st_word_states.fonth;
    int     fontw=st_word_states.fontw;
    int     fonth_1=fonth-1;
    int     fontw_1=fontw-1;
    UBYTE*  lpanti0=st_word_states.antibuf+fontw+1;
    UBYTE*  lpanti1;
    UBYTE*  lpanti2;
    UBYTE*  lpanti3;
    UBYTE*  lpanti4;

    for (i=1;i<fonth_1;i++,lpanti0+=2)
    {
        for (j=1;j<fontw_1;j++,lpanti0++)
        {
            if (*lpanti0!=0 && *lpanti0!=17)
            {
                lpanti1=lpanti0-1;
                lpanti2=lpanti0-fontw;
                lpanti3=lpanti0+1;
                lpanti4=lpanti0+fontw;

                if (*lpanti1==0)
                    *lpanti1=17;
                if (*(lpanti1-fontw)==0)
                    *(lpanti1-fontw)=17;
                if (*(lpanti1+fontw)==0)
                    *(lpanti1+fontw)=17;

                if (*lpanti2==0)
                    *lpanti2=17;
                if (*(lpanti2+1)==0)
                    *(lpanti2+1)=17;

                if (*lpanti3==0)
                    *lpanti3=17;
                if (*(lpanti3+fontw)==0)
                    *(lpanti3+fontw)=17;

                if (*lpanti4==0)
                    *lpanti4=17;
            }
        }
    }

    if (st_word_states.usegoubian!=2)
        return;

    lpanti0=st_word_states.antibuf+fontw+1;
    for (i=1;i<fonth_1;i++,lpanti0+=2)
    {
        for (j=1;j<fontw_1;j++,lpanti0++)
        {
            if (*lpanti0==17)
            {
                lpanti1=lpanti0-1;
                lpanti2=lpanti0-fontw;
                lpanti3=lpanti0+1;
                lpanti4=lpanti0+fontw;
                if (*lpanti1==0)
                    *lpanti1=19;
                if (*(lpanti1-fontw)==0)
                    *(lpanti1-fontw)=19;
                if (*(lpanti1+fontw)==0)
                    *(lpanti1+fontw)=19;

                if (*lpanti2==0)
                    *lpanti2=19;
                if (*(lpanti2+1)==0)
                    *(lpanti2+1)=19;

                if (*lpanti3==0)
                    *lpanti3=19;
                if (*(lpanti3+fontw)==0)
                    *(lpanti3+fontw)=19;

                if (*lpanti4==0)
                    *lpanti4=19;
            }
        }
    }

}

#define SharpNum1 -1
#define SharpNum2 -1
#define SharpNum3 24
#define SharpAllNum SharpNum1*4+SharpNum2*4+SharpNum3

int Sharp_Gauss()
{
    int fontw=st_word_states.fontw;
    int fonth=st_word_states.fonth;
    int fonth_1=fonth-1;
    int fontw_1=fontw-1;
    UBYTE *antibuf=st_word_states.antibuf;
    int i,j;
    int nLev=st_word_states.antilev;

    unsigned char *lpDst,*lpSrc1,*lpSrc2,*lpSrc3;
    unsigned char tmpbuf1[ST_MAX_FONT_SIZE];
    unsigned char tmpbuf2[ST_MAX_FONT_SIZE];
    int tmpnum=0;

    memcpy(tmpbuf1,antibuf,fontw);
    memcpy(tmpbuf2,antibuf+fontw,fontw);

    lpDst=antibuf+fontw;
    for (i=1;i<fonth_1;i++)
    {
        if (i&1)
        {
            memcpy(tmpbuf2,lpDst,fontw);
            lpSrc1=tmpbuf1;
            lpSrc2=tmpbuf2;
            lpSrc3=lpDst+fontw;
        }
        else
        {
            memcpy(tmpbuf1,lpDst,fontw);
            lpSrc1=tmpbuf2;
            lpSrc2=tmpbuf1;
            lpSrc3=lpDst+fontw;
        }
        lpDst++;

        for (j=1;j<fontw_1;j++,lpSrc1++,lpSrc2++,lpSrc3++,lpDst++)
        {
            if (*lpDst!=nLev && *lpDst!=0)
            {
                tmpnum=*(lpSrc1)*SharpNum1+
                       *(lpSrc1+1)*SharpNum2+
                       *(lpSrc1+2)*SharpNum1+
                       *(lpSrc2)*SharpNum2+
                       *(lpSrc2+1)*SharpNum3+
                       *(lpSrc2+2)*SharpNum2+
                       *(lpSrc3)*SharpNum1+
                       *(lpSrc3+1)*SharpNum2+
                       *(lpSrc3+2)*SharpNum1;
                tmpnum/=SharpAllNum;
                if (tmpnum<0)
                    tmpnum=0;
                if (tmpnum>nLev)
                    tmpnum=nLev;
                *lpDst=tmpnum;
            }
        }
        lpDst++;
    }

    return 1;
}

void St_anti_fd_gb_out(int wordid, int wordidmode, int halffhid,int isbufword)
{
    switch (st_word_states.antilev)
    {
    case 16:
        St_Anti16lev();
        if (st_word_states.usefd)
            St_Fd16lev();
        break;
    case 8:
        St_Anti8lev();
        if (st_word_states.usefd)
            St_Fd8lev();
        break;
    case 4:
        St_Anti4lev();
        if (st_word_states.usefd)
            St_Fd4lev();
        break;
    case 12:
        St_Anti12lev();
        if (st_word_states.usefd)
            St_Fd12lev();
        break;
    case 6:
        St_Anti6lev();
        if (st_word_states.usefd)
            St_Fd6lev();
        break;
    }
    if (st_word_states.bSharp)
        Sharp_Gauss();
    if (st_word_states.usegoubian)
        St_GouBian();
#if ST_MAX_BUFWORD_NUM
    if (isbufword && st_word_states.fontw<=ST_WORD_BUF_W && st_word_states.fonth<=ST_WORD_BUF_H)
    {
        St_AddBufWord(wordid, wordidmode, halffhid);
    }
#endif
    St_OutPut();
}

Bool St_SetAllValue()
{
    if (st_word_states.fontw>36 || st_word_states.fonth>36)
        st_word_states.fontn=6;
    else if (st_word_states.fontw>24 || st_word_states.fonth>24)
        st_word_states.fontn=4;
    else
        st_word_states.fontn=2;

    if (st_word_states.antilev==16)
    {
        st_word_states.fontlevw=st_word_states.fontw<<2;
        st_word_states.fontlevh=st_word_states.fonth<<2;
        st_word_states.buffery=st_word_states.fontlevh;
        st_word_states.bufferx=(st_word_states.fontlevw+7)>>3;
        st_word_states.buffersize=st_word_states.buffery*st_word_states.bufferx;
        st_word_states.hlevzoom=4*st_word_states.zoomdot;
        st_word_states.wlevzoom=4*st_word_states.zoomdot;
    }
    else if (st_word_states.antilev==8)
    {
        st_word_states.fontlevw=st_word_states.fontw<<2;
        st_word_states.fontlevh=st_word_states.fonth<<1;
        st_word_states.buffery=st_word_states.fontlevh;
        st_word_states.bufferx=(st_word_states.fontlevw+7)>>3;
        st_word_states.buffersize=st_word_states.buffery*st_word_states.bufferx;
        st_word_states.hlevzoom=2*st_word_states.zoomdot;
        st_word_states.wlevzoom=4*st_word_states.zoomdot;
    }
    else if (st_word_states.antilev==12)
    {
        st_word_states.fontlevw=st_word_states.fontw<<2;
        st_word_states.fontlevh=st_word_states.fonth*3;
        st_word_states.buffery=st_word_states.fontlevh;
        st_word_states.bufferx=(st_word_states.fontlevw+7)>>3;
        st_word_states.buffersize=st_word_states.buffery*st_word_states.bufferx;
        st_word_states.hlevzoom=3*st_word_states.zoomdot;
        st_word_states.wlevzoom=4*st_word_states.zoomdot;
    }
    else if (st_word_states.antilev==4)
    {
        st_word_states.fontlevw=st_word_states.fontw<<1;
        st_word_states.fontlevh=st_word_states.fonth<<1;
        st_word_states.buffery=st_word_states.fontlevh;
        st_word_states.bufferx=(st_word_states.fontlevw+7)>>3;
        st_word_states.buffersize=st_word_states.buffery*st_word_states.bufferx;
        st_word_states.hlevzoom=2*st_word_states.zoomdot;
        st_word_states.wlevzoom=2*st_word_states.zoomdot;
    }
    else if (st_word_states.antilev==6)
    {
        st_word_states.fontlevw=st_word_states.fontw<<1;
        st_word_states.fontlevh=st_word_states.fonth*3;
        st_word_states.buffery=st_word_states.fontlevh;
        st_word_states.bufferx=(st_word_states.fontlevw+7)>>3;
        st_word_states.buffersize=st_word_states.buffery*st_word_states.bufferx;
        st_word_states.hlevzoom=3*st_word_states.zoomdot;
        st_word_states.wlevzoom=2*st_word_states.zoomdot;
    }
    else
    {
        return 0;
    }

    st_zoomlevw=(st_word_states.fontlevw+st_word_states.wlevzoom);
    st_zoomlevh=(st_word_states.fontlevh+st_word_states.hlevzoom);
    st_zoomaddx=precision_half+(st_word_states.wlevzoom<<(precision_bits-1));
    st_zoomaddy=precision_half+(st_word_states.hlevzoom<<(precision_bits-1));
    return 1;
}

int St_GetWordID(int wordno,int *wordidmode,void *font_states)
{
    St_Font_States *lpfont_states;
    int wordid=-1;
    int tempno;
    *wordidmode=0;
    if (wordno==65535)
        return wordid;
    lpfont_states=(St_Font_States*)font_states;
    switch (lpfont_states->fontmode)
    {
    case 0: /* for GB2312 */
        if (wordno>=3 && wordno<3+96+128) /* for English letter and interpunction */
        {
            wordid=wordno-3;
            *wordidmode=1;
        }
        else if (wordno>=7073 && wordno<=7730) /* for Chinese interpunction */
        {
            wordid=wordno-7073;
            *wordidmode=2;
        }
        else if (wordno>=7827 && wordno<=7920) /* for Chinese interpunction */
        {
            wordid=wordno-7073-96;
            *wordidmode=2;
        }
        else if (wordno>=8017 && wordno<=8110) /* for Chinese interpunction */
        {
            wordid=wordno-7073-96-96;
            *wordidmode=2;
        }
        else if (wordno>=8687 && wordno<=22366) /* for Chinese characters */
        {
            tempno=(wordno-8687)%190;
            if (tempno>=96)
            {
                wordid=((wordno-8687)/190)*94+tempno-96;
                *wordidmode=3;
            }
        }
        break;
    case 1: /* for GBK */
    case 2: /* for GB18030 */
        if (wordno>=3 && wordno<3+96+128) /* for English letter and interpunction */
        {
            wordid=wordno-3;
            *wordidmode=1;
        }
        else if (wordno>=7073 && wordno<=8110) /* for Chinese characters */
        {
            wordid=wordno-7073;
            *wordidmode=2;
        }

        else if (wordno>=993 && wordno<=7072)
        {
            wordid=wordno-993;
            *wordidmode=3;
        }
        else if (wordno>=8111 && wordno<=22462)
        {
            wordid=wordno-993-1038;
            *wordidmode=3;
        }
        else if (wordno>=22557 && wordno<=23132)
        {
            wordid=wordno-993-1038;
            *wordidmode=3;
        }
        else if (wordno>=23133)
        {
            wordid=wordno-993-1038;
            *wordidmode=3;
        }
        break;
    case 3:
        if (wordno>=3 && wordno<3+96+128) /* for English letter and interpunction */
        {
            wordid=wordno-3;
            *wordidmode=1;
        }
        else if (wordno>=1000 && wordno<=2999) /* for Chinese characters */
        {
            wordid=wordno-1000;
            *wordidmode=2;
        }
        else if (wordno>=3000)
        {
            wordid=wordno-3000;
            *wordidmode=3;
        }
        break;
    case 4:
        if (wordno>=3 && wordno<3+96+128) /* for English letter and interpunction */
        {
            wordid=wordno-3;
            *wordidmode=1;
        }
        else if (wordno>=1000 && wordno<=2999) /* for Chinese characters */
        {
            wordid=wordno-1000;
            *wordidmode=2;
        }
        else if (wordno>=3000)
        {
            wordid=wordno-3000;
            *wordidmode=3;
        }
        break;
    case 6:
        if (wordno>=3 && wordno<3+96+128)
        {
            wordid=wordno-3;
            *wordidmode=1;
        }
        else if (wordno>=1000 && wordno<=2999)
        {
            wordid=wordno-1000;
            *wordidmode=2;
        }
        else if (wordno>=3000)
        {
            wordid=wordno-3000;
            *wordidmode=3;
        }
        break;
    }
    if (*wordidmode==3 && wordid>=lpfont_states->maxwordnum)
    {
        wordid=-1;
        *wordidmode=0;
    }
    return wordid;
}

int St_CodeToWordno(UBYTE*testword,int wordcodemode,void *font_states)
{
    unsigned short unicode;
    UBYTE tmpword[2];
    int wordno=65535;
    UBYTE wordcode1,wordcode2;
    St_Font_States *lpfont_states;
    lpfont_states=(St_Font_States*)font_states;
    if (wordcodemode==2 && lpfont_states->UnicodeTab) /* for Unicode,Unicode encoder is included in the fonts lib*/
    {
        wordno=(testword[0]|(testword[1]<<8))*2;
        wordno=(lpfont_states->UnicodeTab[wordno]) | (lpfont_states->UnicodeTab[wordno+1]<<8);
    }
    else if (wordcodemode==0) /* for extension ASII code*/
    {
        wordno=3+testword[0]-0x20;
    }
    else if (wordcodemode==1) /* for GBK code */
    {
        if (testword[0]>=0x20 && testword[0]<0x80)
        {
            wordno=3+testword[0]-0x20;
        }
        else if (testword[0]>=0x81 && testword[0]<=0xA0)
        {
            if (testword[1]>=0x40 && testword[1]<=0x7E)
            {
                wordno=(testword[0]-0x81)*190+testword[1]-0x40+993;
            }
            else if (testword[1]>=0x80 && testword[1]<=0xFE)
            {
                wordno=(testword[0]-0x81)*190+testword[1]-0x41+993;
            }
        }
        else if (testword[0]>=0xA1 && testword[0]<=0xA7)
        {
            if (testword[1]>=0xA1 && testword[1]<=0xFE)
            {
                wordno=(testword[0]-0xA1)*94+testword[1]-0xA1+7073;
            }
        }
        else if (testword[0]>=0xA8 && testword[0]<=0xA9)
        {
            if (testword[1]>=0x40 && testword[1]<=0x7E)
            {
                wordno=(testword[0]-0xA8)*190+testword[1]-0x40+7731;
            }
            else if (testword[1]>=0x80 && testword[1]<=0xFE)
            {
                wordno=(testword[0]-0xA8)*190+testword[1]-0x41+7731;
            }
        }
        else if (testword[0]>=0xAA && testword[0]<=0xAF)
        {
            if (testword[1]>=0x40 && testword[1]<=0x7E)
            {
                wordno=(testword[0]-0xAA)*96+testword[1]-0x40+8111;
            }
            else if (testword[1]>=0x80 && testword[1]<=0xA0)
            {
                wordno=(testword[0]-0xAA)*96+testword[1]-0x41+8111;
            }
        }
        else if (testword[0]>=0xB0 && testword[0]<=0xF7)
        {
            if (testword[1]>=0x40 && testword[1]<=0x7E)
            {
                wordno=(testword[0]-0xB0)*190+testword[1]-0x40+8687;
            }
            else if (testword[1]>=0x80 && testword[1]<=0xFE)
            {
                wordno=(testword[0]-0xB0)*190+testword[1]-0x41+8687;
            }
            if (testword[0]==0xD7 && testword[1]>0xf9 && testword[1]<0xff)
            {
                wordno=65535;
            }
        }
        else if (testword[0]>=0xF8 && testword[0]<=0xF8)
        {
            if (testword[1]>=0x40 && testword[1]<=0x7E)
            {
                wordno=(testword[0]-0xF8)*96+testword[1]-0x40+22367;
            }
            else if (testword[1]>=0x80 && testword[1]<=0xA0)
            {
                wordno=(testword[0]-0xF8)*96+testword[1]-0x41+22367;
            }
        }
        else if (testword[0]>=0xF9 && testword[0]<=0xFE)
        {
            if (testword[1]>=0x40 && testword[1]<=0x7E)
            {
                wordno=(testword[0]-0xF9)*96+testword[1]-0x40+22367+190;
            }
            else if (testword[1]>=0x80 && testword[1]<=0xA0)
            {
                wordno=(testword[0]-0xF9)*96+testword[1]-0x41+22367+190;
            }
        }
    }
    else if (wordcodemode==3 && lpfont_states->big5togbktab)
    {
        if (testword[0]>=0x20 && testword[0]<0x80)
        {
            wordno=3+testword[0]-0x20;
        }
#ifdef HK2001
        else if (testword[0]>=0x81 && testword[0]<=0xFE)
        {
            if (testword[1]>=0x40 && testword[1]<=0x7E)
            {
                wordno=((testword[0]-0x81)*157+testword[1]-0x40);
                wordcode1=lpfont_states->big5togbktab[wordno*2];
                wordcode2=lpfont_states->big5togbktab[wordno*2+1];
                if (wordcode2==0)
                    wordno=3+wordcode1-0x20;
                else if (wordcode1>=0xA1 && wordcode1<=0xA7 &&
                         wordcode2>=0xA1 && wordcode2<=0xFE )
                            wordno=(wordcode1-0xA1)*94+wordcode2-0xA1+1000;
                else if (wordcode1>=0xA8 && wordcode1<=0xA9)
                {
                    if (wordcode2>=0x40 && wordcode2<=0x7E)
                        wordno=(wordcode1-0xA8)*190+wordcode2-0x40+1000+94*7;
                    else if (wordcode2>=0x80 && wordcode2<=0xFE)
                        wordno=(wordcode1-0xA8)*190+wordcode2-0x41+1000+94*7;
                }
                else
                    wordno+=3000;
            }
            else if (testword[1]>=0xA1 && testword[1]<=0xFE)
            {
                wordno=((testword[0]-0x81)*157+testword[1]-0xA1+63);
                wordcode1=lpfont_states->big5togbktab[wordno*2];
                wordcode2=lpfont_states->big5togbktab[wordno*2+1];
                if (wordcode2==0)
                    wordno=3+wordcode1-0x20;
                else if (wordcode1>=0xA1 && wordcode1<=0xA7 &&
                         wordcode2>=0xA1 && wordcode2<=0xFE )
                            wordno=(wordcode1-0xA1)*94+wordcode2-0xA1+1000;
                else if (wordcode1>=0xA8 && wordcode1<=0xA9)
                {
                    if (wordcode2>=0x40 && wordcode2<=0x7E)
                        wordno=(wordcode1-0xA8)*190+wordcode2-0x40+1000+94*7;
                    else if (wordcode2>=0x80 && wordcode2<=0xFE)
                        wordno=(wordcode1-0xA8)*190+wordcode2-0x41+1000+94*7;
                }
                else
                    wordno+=3000;
            }
        }
#else
        else if (testword[0]>=0xA0 && testword[0]<=0xFE)
        {
            if (testword[1]>=0x40 && testword[1]<=0x7E)
            {
                wordno=((testword[0]-0xA0)*157+testword[1]-0x40);
                wordcode1=lpfont_states->big5togbktab[wordno*2];
                wordcode2=lpfont_states->big5togbktab[wordno*2+1];
                if (wordcode1>=0xA1 && wordcode1<=0xA7 &&
                    wordcode2>=0xA1 && wordcode2<=0xFE )
                    wordno=(wordcode1-0xA1)*94+wordcode2-0xA1+1000;
                else if (wordcode1>=0xA8 && wordcode1<=0xA9)
                {
                    if (wordcode2>=0x40 && wordcode2<=0x7E)
                        wordno=(wordcode1-0xA8)*190+wordcode2-0x40+1000+94*7;
                    else if (wordcode2>=0x80 && wordcode2<=0xFE)
                        wordno=(wordcode1-0xA8)*190+wordcode2-0x41+1000+94*7;
                }
                else
                    wordno+=3000;
            }
            else if (testword[1]>=0xA1 && testword[1]<=0xFE)
            {
                wordno=((testword[0]-0xA0)*157+testword[1]-0xA1+63);
                wordcode1=lpfont_states->big5togbktab[wordno*2];
                wordcode2=lpfont_states->big5togbktab[wordno*2+1];
                if (wordcode1>=0xA1 && wordcode1<=0xA7 &&
                    wordcode2>=0xA1 && wordcode2<=0xFE )
                    wordno=(wordcode1-0xA1)*94+wordcode2-0xA1+1000;
                else if (wordcode1>=0xA8 && wordcode1<=0xA9)
                {
                    if (wordcode2>=0x40 && wordcode2<=0x7E)
                        wordno=(wordcode1-0xA8)*190+wordcode2-0x40+1000+94*7;
                    else if (wordcode2>=0x80 && wordcode2<=0xFE)
                        wordno=(wordcode1-0xA8)*190+wordcode2-0x41+1000+94*7;
                }
                else
                    wordno+=3000;
            }
        }
#endif
    }
    else if (wordcodemode==4 && lpfont_states->jistogbktab)
    {
        if (testword[0]>=0x20 && testword[0]<0x80)
        {
            wordno=3+testword[0]-0x20;
        }
        else if (testword[0]>=0x81 && testword[0]<=0x9F)
        {
            if (testword[1]>=0x40 && testword[1]<=0x7E)
            {
                wordno=((testword[0]-0x81)*188+testword[1]-0x40);
                wordcode1=lpfont_states->jistogbktab[wordno*2];
                wordcode2=lpfont_states->jistogbktab[wordno*2+1];
                if (wordcode1>=0xA1 && wordcode1<=0xA7 &&
                    wordcode2>=0xA1 && wordcode2<=0xFE )
                    wordno=(wordcode1-0xA1)*94+wordcode2-0xA1+1000;
                else if (wordcode1>=0xA8 && wordcode1<=0xA9)
                {
                    if (wordcode2>=0x40 && wordcode2<=0x7E)
                        wordno=(wordcode1-0xA8)*190+wordcode2-0x40+1000+94*7;
                    else if (wordcode2>=0x80 && wordcode2<=0xFE)
                        wordno=(wordcode1-0xA8)*190+wordcode2-0x41+1000+94*7;
                }
                else
                    wordno+=3000;
            }
            else if (testword[1]>=0x80 && testword[1]<=0xFC)
            {
                wordno=((testword[0]-0x81)*188+testword[1]-0x80+63);
                wordcode1=lpfont_states->jistogbktab[wordno*2];
                wordcode2=lpfont_states->jistogbktab[wordno*2+1];
                if (wordcode1>=0xA1 && wordcode1<=0xA7 &&
                    wordcode2>=0xA1 && wordcode2<=0xFE )
                    wordno=(wordcode1-0xA1)*94+wordcode2-0xA1+1000;
                else if (wordcode1>=0xA8 && wordcode1<=0xA9)
                {
                    if (wordcode2>=0x40 && wordcode2<=0x7E)
                        wordno=(wordcode1-0xA8)*190+wordcode2-0x40+1000+94*7;
                    else if (wordcode2>=0x80 && wordcode2<=0xFE)
                        wordno=(wordcode1-0xA8)*190+wordcode2-0x41+1000+94*7;
                }
                else
                    wordno+=3000;
            }
        }
/********* Add 2004.08.21 19:02 for jp fixwidth char *******/
        else if (testword[0]>=0xA1 && testword[0]<=0xDF)
        {
            wordno=3+testword[0]-0x20;
        }
/********* End Add 2004.08.21 19:02 for jp fixwidth char *******/
        else if (testword[0]>=0xE0 && testword[0]<=0xFC)
        {
            if (testword[1]>=0x40 && testword[1]<=0x7E)
            {
                wordno=((testword[0]-0xE0+31)*188+testword[1]-0x40);
                wordcode1=lpfont_states->jistogbktab[wordno*2];
                wordcode2=lpfont_states->jistogbktab[wordno*2+1];
                if (wordcode1>=0xA1 && wordcode1<=0xA7 &&
                    wordcode2>=0xA1 && wordcode2<=0xFE )
                    wordno=(wordcode1-0xA1)*94+wordcode2-0xA1+1000;
                else if (wordcode1>=0xA8 && wordcode1<=0xA9)
                {
                    if (wordcode2>=0x40 && wordcode2<=0x7E)
                        wordno=(wordcode1-0xA8)*190+wordcode2-0x40+1000+94*7;
                    else if (wordcode2>=0x80 && wordcode2<=0xFE)
                        wordno=(wordcode1-0xA8)*190+wordcode2-0x41+1000+94*7;
                }
                else
                    wordno+=3000;
            }
            else if (testword[1]>=0x80 && testword[1]<=0xFC)
            {
                wordno=((testword[0]-0xE0+31)*188+testword[1]-0x80+63);
                wordcode1=lpfont_states->jistogbktab[wordno*2];
                wordcode2=lpfont_states->jistogbktab[wordno*2+1];
                if (wordcode1>=0xA1 && wordcode1<=0xA7 &&
                    wordcode2>=0xA1 && wordcode2<=0xFE )
                    wordno=(wordcode1-0xA1)*94+wordcode2-0xA1+1000;
                else if (wordcode1>=0xA8 && wordcode1<=0xA9)
                {
                    if (wordcode2>=0x40 && wordcode2<=0x7E)
                        wordno=(wordcode1-0xA8)*190+wordcode2-0x40+1000+94*7;
                    else if (wordcode2>=0x80 && wordcode2<=0xFE)
                        wordno=(wordcode1-0xA8)*190+wordcode2-0x41+1000+94*7;
                }
                else
                    wordno+=3000;
            }
        }
    }
    else if (wordcodemode==5 && lpfont_states->euctoshifttab)
    {
        if (testword[0]>=0x20 && testword[0]<0x80)
        {
            wordno=3+testword[0]-0x20;
        }
        else if (testword[0]>=0x80)
        {
            tmpword[0]=lpfont_states->euctoshifttab[(((testword[0]<<8) | testword[1])-0x8000)*2];
            tmpword[1]=lpfont_states->euctoshifttab[(((testword[0]<<8) | testword[1])-0x8000)*2+1];
            if (tmpword[0]>=0x81 && tmpword[0]<=0x9F)
            {
                if (tmpword[1]>=0x40 && tmpword[1]<=0x7E)
                {
                    wordno=((tmpword[0]-0x81)*188+tmpword[1]-0x40);
                    wordcode1=lpfont_states->jistogbktab[wordno*2];
                    wordcode2=lpfont_states->jistogbktab[wordno*2+1];
                    if (wordcode1>=0xA1 && wordcode1<=0xA7 &&
                        wordcode2>=0xA1 && wordcode2<=0xFE )
                        wordno=(wordcode1-0xA1)*94+wordcode2-0xA1+1000;
                    else if (wordcode1>=0xA8 && wordcode1<=0xA9)
                    {
                        if (wordcode2>=0x40 && wordcode2<=0x7E)
                            wordno=(wordcode1-0xA8)*190+wordcode2-0x40+1000+94*7;
                        else if (wordcode2>=0x80 && wordcode2<=0xFE)
                            wordno=(wordcode1-0xA8)*190+wordcode2-0x41+1000+94*7;
                    }
                    else
                        wordno+=3000;
                }
                else if (tmpword[1]>=0x80 && tmpword[1]<=0xFC)
                {
                    wordno=((tmpword[0]-0x81)*188+tmpword[1]-0x80+63);
                    wordcode1=lpfont_states->jistogbktab[wordno*2];
                    wordcode2=lpfont_states->jistogbktab[wordno*2+1];
                    if (wordcode1>=0xA1 && wordcode1<=0xA7 &&
                        wordcode2>=0xA1 && wordcode2<=0xFE )
                        wordno=(wordcode1-0xA1)*94+wordcode2-0xA1+1000;
                    else if (wordcode1>=0xA8 && wordcode1<=0xA9)
                    {
                        if (wordcode2>=0x40 && wordcode2<=0x7E)
                            wordno=(wordcode1-0xA8)*190+wordcode2-0x40+1000+94*7;
                        else if (wordcode2>=0x80 && wordcode2<=0xFE)
                            wordno=(wordcode1-0xA8)*190+wordcode2-0x41+1000+94*7;
                    }
                    else
                        wordno+=3000;
                }
            }
    /********* Add 2004.08.21 19:02 for jp fixwidth char *******/
            else if (tmpword[0]>=0xA1 && tmpword[0]<=0xDF)
            {
                wordno=3+tmpword[0]-0x20;
            }
    /********* End Add 2004.08.21 19:02 for jp fixwidth char *******/
            else if (tmpword[0]>=0xE0 && tmpword[0]<=0xFC)
            {
                if (tmpword[1]>=0x40 && tmpword[1]<=0x7E)
                {
                    wordno=((tmpword[0]-0xE0+31)*188+tmpword[1]-0x40);
                    wordcode1=lpfont_states->jistogbktab[wordno*2];
                    wordcode2=lpfont_states->jistogbktab[wordno*2+1];
                    if (wordcode1>=0xA1 && wordcode1<=0xA7 &&
                        wordcode2>=0xA1 && wordcode2<=0xFE )
                        wordno=(wordcode1-0xA1)*94+wordcode2-0xA1+1000;
                    else if (wordcode1>=0xA8 && wordcode1<=0xA9)
                    {
                        if (wordcode2>=0x40 && wordcode2<=0x7E)
                            wordno=(wordcode1-0xA8)*190+wordcode2-0x40+1000+94*7;
                        else if (wordcode2>=0x80 && wordcode2<=0xFE)
                            wordno=(wordcode1-0xA8)*190+wordcode2-0x41+1000+94*7;
                    }
                    else
                        wordno+=3000;
                }
                else if (tmpword[1]>=0x80 && tmpword[1]<=0xFC)
                {
                    wordno=((tmpword[0]-0xE0+31)*188+tmpword[1]-0x80+63);
                    wordcode1=lpfont_states->jistogbktab[wordno*2];
                    wordcode2=lpfont_states->jistogbktab[wordno*2+1];
                    if (wordcode1>=0xA1 && wordcode1<=0xA7 &&
                        wordcode2>=0xA1 && wordcode2<=0xFE )
                        wordno=(wordcode1-0xA1)*94+wordcode2-0xA1+1000;
                    else if (wordcode1>=0xA8 && wordcode1<=0xA9)
                    {
                        if (wordcode2>=0x40 && wordcode2<=0x7E)
                            wordno=(wordcode1-0xA8)*190+wordcode2-0x40+1000+94*7;
                        else if (wordcode2>=0x80 && wordcode2<=0xFE)
                            wordno=(wordcode1-0xA8)*190+wordcode2-0x41+1000+94*7;
                    }
                    else
                        wordno+=3000;
                }
            }
        }
    }
    else if (wordcodemode==6 && lpfont_states->ksctounitab && lpfont_states->UnicodeTab)
    {
        if (testword[0]>=0x20 && testword[0]<0x80)
        {
            wordno=3+testword[0]-0x20;
        }
        else if (testword[0]>=0x80)
        {
            unicode=(testword[1]|((testword[0]-0x80)<<8))*2;
            unicode=(lpfont_states->ksctounitab[unicode] | (lpfont_states->ksctounitab[unicode+1]<<8))*2;
            wordno=(lpfont_states->UnicodeTab[unicode]) | (lpfont_states->UnicodeTab[unicode+1]<<8);
        }
    }
    else /* for Unicode£¬no Unicode encoder£¬nothing to do */
    {
    }
    return wordno;
}

#define GET_INT(val,ptr) val = (*ptr) | (ptr[1]<<8) | (ptr[2]<<16) | (ptr[3]<<24); ptr += 4

Bool St_InitFontStates(UBYTE *lpfontbuf,St_Font_States *lpst_font_states)
{
    int j,i;
    unsigned char *ptr;
    ST_FONTHEADER stfhead,*pHead;
    if (!lpst_font_states)
        return 0;
    memcpy(&stfhead,lpfontbuf,sizeof(stfhead));
    if (stfhead.HeadMaker[0]!='S' || stfhead.HeadMaker[1]!='T' ||
        stfhead.HeadMaker[2]!='C' || stfhead.HeadMaker[3]!='F')
        return 0;
    /* to get rid of endian problem */
    ptr = (unsigned char *)lpfontbuf + HEADER_SKIP;
    pHead = &stfhead;
    GET_INT(pHead->FontCodeMode,ptr);
    GET_INT(pHead->OffsetHead,ptr);
    GET_INT(pHead->OffsetData,ptr);
    GET_INT(pHead->OffsetPot,ptr);
    GET_INT(pHead->OffsetInfo,ptr);
    GET_INT(pHead->OffsetFHPot,ptr);
    GET_INT(pHead->OffsetHalfFHPot,ptr);
    GET_INT(pHead->OffsetUnicodeTab,ptr);
    GET_INT(pHead->HeadLen,ptr);
    GET_INT(pHead->DataLen,ptr);
    GET_INT(pHead->PotLen,ptr);
    GET_INT(pHead->InfoLen,ptr);
    GET_INT(pHead->AddWordNum,ptr);
    GET_INT(pHead->OffsetAddData,ptr);
    GET_INT(pHead->OffsetBig5Tab,ptr);
    GET_INT(pHead->OffsetJISTab,ptr);
    GET_INT(pHead->OffsetEUCTab,ptr);
    GET_INT(pHead->OffsetKSCTab,ptr);
    for(j=0;j<96+128;j++)
    {
        GET_INT(pHead->HalfFHWidth[j],ptr);
    }

    lpst_font_states->maxbjno=stfhead.PotLen/3;
    lpst_font_states->halffhnum=((stfhead.PotLen/3)-stfhead.OffsetHalfFHPot)/(96+128);
    if (lpst_font_states->halffhnum<1)
        return 0;
    if (lpst_font_states->halffhnum)
    {
        lpst_font_states->charw=0;
        lpst_font_states->charw=(int**)GUIRealloc(lpst_font_states->charw,lpst_font_states->halffhnum*sizeof(int*));
        if (!lpst_font_states->charw)
            return 0;
        lpst_font_states->charw[0]=0;
        lpst_font_states->charw[0]=(int*)GUIRealloc(lpst_font_states->charw[0],(96+128)*sizeof(int));
        if (!lpst_font_states->charw[0])
            return 0;
        for(i=0;i<96+128;i++)
            lpst_font_states->charw[0][i]=pHead->HalfFHWidth[i];
        for (j=1;j<lpst_font_states->halffhnum;j++)
        {
            lpst_font_states->charw[j]=0;
            lpst_font_states->charw[j]=(int*)GUIRealloc(lpst_font_states->charw[j],(96+128)*sizeof(int));
            if (!lpst_font_states->charw[j])
                return 0;
            ptr = (unsigned char *)lpfontbuf+sizeof(ST_FONTHEADER)+(j-1)*(96+128)*sizeof(int);
            for(i=0;i<96+128;i++)
            {
                GET_INT(lpst_font_states->charw[j][i],ptr);
            }
        }
    }
    lpst_font_states->fontmode=stfhead.FontCodeMode;
    lpst_font_states->font_datc=(signed char*)lpfontbuf+stfhead.OffsetInfo;
    lpst_font_states->font_data=lpfontbuf+stfhead.OffsetData;
    lpst_font_states->font_head=lpfontbuf+stfhead.OffsetHead;
    lpst_font_states->font_bjpot=lpfontbuf+stfhead.OffsetPot;

    lpst_font_states->halffhpot=lpst_font_states->font_bjpot+stfhead.OffsetHalfFHPot*3;
    lpst_font_states->fhpot=lpst_font_states->font_bjpot+stfhead.OffsetFHPot*3;
    lpst_font_states->maxwordnum=stfhead.HeadLen/3-stfhead.AddWordNum;
    if (stfhead.OffsetUnicodeTab!=0)
    {
        lpst_font_states->UnicodeTab=lpfontbuf+stfhead.OffsetUnicodeTab;
    }
    else
    {
        lpst_font_states->UnicodeTab=0;
    }
    if (stfhead.OffsetBig5Tab!=0)
        lpst_font_states->big5togbktab=lpfontbuf+stfhead.OffsetBig5Tab;
    else
        lpst_font_states->big5togbktab=0;
    if (stfhead.OffsetJISTab!=0)
        lpst_font_states->jistogbktab=lpfontbuf+stfhead.OffsetJISTab;
    else
        lpst_font_states->jistogbktab=0;
    if (stfhead.OffsetEUCTab!=0)
        lpst_font_states->euctoshifttab=lpfontbuf+stfhead.OffsetEUCTab;
    else
        lpst_font_states->euctoshifttab=0;
    if (stfhead.OffsetKSCTab!=0)
        lpst_font_states->ksctounitab=lpfontbuf+stfhead.OffsetKSCTab;
    else
        lpst_font_states->ksctounitab=0;

    return 1;
}

Bool St_DestoryFontStates(void *lpst_font_states)
{
    int j;
    if (lpst_font_states)
    {
        if (((St_Font_States *)lpst_font_states)->charw)
        {
            for (j=0;j<((St_Font_States *)lpst_font_states)->halffhnum;j++)
            {
                if (((St_Font_States *)lpst_font_states)->charw[j])
                    GUIFree(((St_Font_States *)lpst_font_states)->charw[j]);
            }
            GUIFree(((St_Font_States *)lpst_font_states)->charw);
        }

        memset(lpst_font_states,0,sizeof(St_Font_States));
        GUIFree(lpst_font_states);
        lpst_font_states=0;
    }
    return 1;
}



unsigned char ColPal[256];

void *St_GetFontStates(UBYTE *lpfontbuf)
{
    St_Font_States *st_font_states=(St_Font_States*)GUIMalloc(sizeof(St_Font_States));
    st_font_states->charw=0;
    if (!St_InitFontStates(lpfontbuf,st_font_states))
    {
        St_DestoryFontStates(st_font_states);
        st_font_states=0;
    }
    return st_font_states;
}

#define ENABLE_DEBUG 0

void St_GetCharWidth(int *fontsizew,int *fontsizeh,UBYTE *testword,int wordcodemode,int halffhid,
                 void *font_states)
{
    int wordno,wordid=-1,wordidmode=0;
    UBYTE tmpword[2];

    St_Font_States *lpfont_states=0;
    int orifontw=*fontsizew;
    
    if(ENABLE_DEBUG)
    {
         char tmpBuf[512] = {'\0'};
        
        sprintf(tmpBuf,"IN St_GetCharWidth Entry @@@ *fontsizew: %d *fontsizeh: %d *testword: %s wordcodemode: %d halffhid: %d  *font_states: %p", \
               *fontsizew,*fontsizeh,testword,wordcodemode,halffhid,font_states
               );
        
        PrintErrorLine(tmpBuf);
     
    }


    if (!font_states)
        return;
    if (*fontsizew>ST_MAX_FONT_SIZE || *fontsizeh>ST_MAX_FONT_SIZE ||
        *fontsizew<ST_MIN_FONT_SIZE || *fontsizeh<ST_MIN_FONT_SIZE)
    {
        return;
    }

    if (wordcodemode!=2 && testword[0]>=0x20 && testword[0]<0x80)
    {
        tmpword[0]=tmpword[1]=testword[0];
    }
    else if (wordcodemode==0)
    {
        tmpword[0]=testword[0];
        tmpword[1]=0;
    }
/********* Add 2004.08.21 19:02 for jp fixwidth char *******/
    else if (wordcodemode==4 && testword[0]>=0xA1 && testword[0]<=0xDF)
    {
        halffhid=2;
        tmpword[0]=testword[0];
        tmpword[1]=0;
    }
    else if (wordcodemode==5 && testword[0]==0x8E && testword[1]>=0xA1 && testword[1]<=0xDF)
    {
        halffhid=2;
        tmpword[0]=testword[1];
        tmpword[1]=0;
    }
/********* End Add 2004.08.21 19:02 for jp fixwidth char *******/
    else
    {
        tmpword[0]=testword[0];
        tmpword[1]=testword[1];
    }

    lpfont_states=(St_Font_States*)font_states;
    if (halffhid>lpfont_states->halffhnum || halffhid<1)
        halffhid=1;

    wordno=St_CodeToWordno(tmpword,wordcodemode,lpfont_states);
    
    if(ENABLE_DEBUG)
    {
         char tmpBuf[512] = {'\0'};
        
        sprintf(tmpBuf,"IN St_GetCharWidth ### St_CodeToWordno  @@@ tmpword: %d wordcodemode: %d lpfont_states: %p ", \
               tmpword,wordcodemode,lpfont_states
               );
        
        PrintErrorLine(tmpBuf);

    }
    
    wordid=St_GetWordID(wordno,&wordidmode,lpfont_states);

    if(ENABLE_DEBUG)
    {
         char tmpBuf[512] = {'\0'};
        
        sprintf(tmpBuf,"IN St_GetCharWidth ### St_GetWordID @@@ wordno: %d wordidmode: %d lpfont_states: %p ", \
               wordno,wordidmode,lpfont_states
               );
        
        PrintErrorLine(tmpBuf);
     
    }

    if (wordidmode==0 || wordid<0)
    {
        return;
    }

    if (wordidmode==1)
    {
        *fontsizew=((lpfont_states->charw[halffhid-1][wordid])*orifontw+127)>>7;
        *fontsizew=(*fontsizew)+1;
        *fontsizew=min(orifontw,max(0,*fontsizew));
    }

    if(ENABLE_DEBUG)
    {
         char tmpBuf[512] = {'\0'};
        
        sprintf(tmpBuf,"IN St_GetCharWidth EXIT @@@ *fontsizew: %d *fontsizeh: %d *testword: %s wordcodemode: %d halffhid: %d  *font_states: %p", \
               *fontsizew,*fontsizeh,testword,wordcodemode,halffhid,font_states
               );
        
        PrintErrorLine(tmpBuf);
     
    }

    return;
}

STATUS St_Maindraw_TrueColor(int *fontsizew,int *fontsizeh,UBYTE *testword,int wordcodemode,int halffhid,
                 void *font_states,UBYTE *aibuf,int antilevel,int mode,int back_col, int fore_col, int goubian_col,
                 int isbufword,int usefd,int zoomdot, int ui16PalletteIndex )
{
    UBYTE   bjzoom1;
    int wordno,wordid=-1,wordidmode=0;
    int bjid;
    long headid;
    UBYTE *dataid;
    UBYTE headtmp;
    int x;
    UBYTE tmpword[2];

    UBYTE tmpantibuf[ST_MAX_BUFSIZE];
    int bjnum=0;
    St_Font_States *lpfont_states=0;
    int Widthlndex, HeightIndex;
    int nLev;

    back_col = 256;
	fore_col = 255;
    st_word_states.fontw=*fontsizew;
    st_word_states.fonth=*fontsizeh;

    st_word_states.antilev=antilevel;
    st_word_states.antibufsize=st_word_states.fontw*st_word_states.fonth;

    st_word_states.bSharp=0;
    st_word_states.usefd=1;
    st_word_states.usefd=(usefd & ST_FLAG_ANTIBLINKING);
    st_word_states.bSharp=(usefd & ST_FLAG_SHARP);

    st_word_states.zoomdot=zoomdot;
    st_word_states.buffersize=0;
    st_word_states.startattop=START_AT_TOP;
    st_word_states.outputmode=TranOutput;
   
    if(ENABLE_DEBUG)
    {
        char tmpBuf[512] = {'\0'};
         
        sprintf(tmpBuf,"IN St_Maindraw @@@ *fontsizew: %d *fontsizeh: %d *testword: %s ", \
               *fontsizew,*fontsizeh,testword
               );
        
        PrintErrorLine(tmpBuf);

        memset(tmpBuf,'\0',512);
        
        sprintf(tmpBuf,"*font_states: %p  *aibuf: %s  back_col:%d ", \
                font_states,aibuf,back_col
               );
        
        PrintErrorLine(tmpBuf);

         memset(tmpBuf,'\0',512);
        
        sprintf(tmpBuf,"fore_col: %d usefd: %d zoomdot: %d ", \
                fore_col,usefd,zoomdot
               );
        
        PrintErrorLine(tmpBuf);
    
    }

    if (st_word_states.fontw>ST_MAX_FONT_SIZE || st_word_states.fonth>ST_MAX_FONT_SIZE ||
        st_word_states.fontw<ST_MIN_FONT_SIZE || st_word_states.fonth<ST_MIN_FONT_SIZE)
    {
        goto fonterr;
    }

    if (mode<0 || mode>=ST_COLOR_NUM)
    {
        st_word_states.usecolortab=0;
        st_word_states.outputmode=LevOutput;
    }
    else
    {
        st_word_states.usecolortab=ColPal;
        if (back_col==256)
            st_word_states.outputmode=TranOutput;
        else
            st_word_states.outputmode=IndexOutput;

        if (back_col<0 || back_col>256)
            st_word_states.backcol=*st_word_states.usecolortab;
        else
            st_word_states.backcol=back_col;
    }
    if (usefd & ST_FLAG_STROKE_1)
    {
        if (usefd & ST_FLAG_STROKE_2)
        {
            st_word_states.usegoubian=2;
            st_word_states.zoomdot-=4;
        }
        else
        {
            st_word_states.usegoubian=1;
            st_word_states.zoomdot-=2;
        }
        if (st_word_states.usecolortab && goubian_col!=-1)
        {
            st_word_states.usecolortab[17]=st_word_states.usecolortab[18]=goubian_col;
            st_word_states.usecolortab[19]=goubian_col;
        }
    }
    else
    {
        st_word_states.usegoubian=0;
    }

    switch (st_word_states.outputmode)
    {
    case TranOutput:
        st_word_states.antibuf=0;
        if (st_word_states.antibufsize>ST_MAX_BUFSIZE)
            st_word_states.antibuf=(UBYTE*)GUIMalloc(st_word_states.antibufsize);
        else
            st_word_states.antibuf=tmpantibuf;
        if (!st_word_states.antibuf)
            goto fonterr;
        st_word_states.lpaibuf=aibuf;
        break;
    default:
        st_word_states.antibuf=aibuf;
        break;
    }
    memset(st_word_states.antibuf,0,st_word_states.antibufsize);


    if (!St_SetAllValue())
    {
        st_word_states.buffersize=0;
        goto fonterr;
    }

    if (wordcodemode!=2 && testword[0]>=0x20 && testword[0]<0x80)
    {
        tmpword[0]=tmpword[1]=testword[0];
    }
    else if (wordcodemode==0)
    {
        tmpword[0]=testword[0];
        tmpword[1]=0;
    }
/********* Add 2004.08.21 19:02 for jp fixwidth char *******/
    else if (wordcodemode==4 && testword[0]>=0xA1 && testword[0]<=0xDF)
    {
        halffhid=2;
        tmpword[0]=testword[0];
        tmpword[1]=0;
    }
    else if (wordcodemode==5 && testword[0]==0x8E && testword[1]>=0xA1 && testword[1]<=0xDF)
    {
        halffhid=2;
        tmpword[0]=testword[0];
        tmpword[1]=testword[1];
    }
/********* End Add 2004.08.21 19:02 for jp fixwidth char *******/
    else
    {
        tmpword[0]=testword[0];
        tmpword[1]=testword[1];
    }

    if (!font_states)
    {
        st_word_states.buffersize=0;
        goto fonterr;
    }
    lpfont_states=(St_Font_States*)font_states;
    if (halffhid>lpfont_states->halffhnum || halffhid<1)
        halffhid=1;
    st_datc=lpfont_states->font_datc;
    st_datadat=lpfont_states->font_data;
    st_headdat=lpfont_states->font_head;
    st_bjpot=lpfont_states->font_bjpot;

    wordno=St_CodeToWordno(tmpword,wordcodemode,lpfont_states);
    wordid=St_GetWordID(wordno,&wordidmode,lpfont_states);
    if (wordidmode==0 || wordid<0)
    {
        st_word_states.buffersize=0;
        goto fonterr;
    }
    if (wordidmode!=1)
    {
        halffhid=1;
    }

#if ST_MAX_BUFWORD_NUM
    if (isbufword && st_word_states.fontw<=ST_WORD_BUF_W && st_word_states.fonth<=ST_WORD_BUF_H)
    {
        if (St_FindBufWord(wordid, wordidmode, halffhid))
        {
            if (wordidmode==1)
            {
                *fontsizew=((lpfont_states->charw[halffhid-1][wordid])*st_word_states.fontw)>>7;
                *fontsizew=min(st_word_states.fontw,max(0,*fontsizew));
            }
            if (st_word_states.outputmode==TranOutput)
                if (st_word_states.antibufsize>ST_MAX_BUFSIZE)
                    GUIFree(st_word_states.antibuf);
            return NOT_OK;
        }
    }
#endif

    if (st_word_states.buffersize<=ST_MAX_BUFSIZE)
    {
        memset(bmp1,0,st_word_states.buffersize);
        st_pfillbmp=bmp1;
    }
    else
    {
        st_pfillbmp=0;
        st_pfillbmp=(UBYTE*)GUIMalloc(st_word_states.buffersize);
        memset ( st_pfillbmp, 0, st_word_states.buffersize);
        if (!st_pfillbmp)
        {
            st_word_states.buffersize=0;
            goto fonterr;
        }
    }

    switch (wordidmode)
    {
    case 1:
        bjid=((halffhid-1)*(96+128)+wordid)*3;
        st_word_states.bjno=(*(lpfont_states->halffhpot+bjid))|((*(lpfont_states->halffhpot+bjid+1))<<8)|((*(lpfont_states->halffhpot+bjid+2))<<16);
        st_word_states.bjx=0;
        st_word_states.bjy=25;
        st_word_states.bjxzoom=st_word_states.bjyzoom=128;
        St_Draw_BJ();
        *fontsizew=((lpfont_states->charw[halffhid-1][wordid])*st_word_states.fontw+127)>>7;
        *fontsizew=(*fontsizew)+1;
        *fontsizew=min(st_word_states.fontw,max(0,*fontsizew));
        break;
    case 2:
        bjid=wordid*3;
        st_word_states.bjno=(*(lpfont_states->fhpot+bjid))|((*(lpfont_states->fhpot+bjid+1))<<8)|((*(lpfont_states->fhpot+bjid+2))<<16);
        st_word_states.bjx=0;
        st_word_states.bjy=25;
        st_word_states.bjxzoom=st_word_states.bjyzoom=128;
        St_Draw_BJ();
        break;
    case 3:

        headid=wordid*3;

        dataid=st_datadat+(*(st_headdat+headid)|(*(st_headdat+headid+1)<<8)|(*(st_headdat+headid+2)<<16));

        headtmp=*dataid;
        dataid++;

        if (((headtmp<<1) & 0xFF)==0) bjnum=0;
        else if (((headtmp<<2) & 0xFF)==0) bjnum=1;
        else if (((headtmp<<3) & 0xFF)==0) bjnum=2;
        else if (((headtmp<<4) & 0xFF)==0) bjnum=3;
        else if (((headtmp<<5) & 0xFF)==0) bjnum=4;
        else if (((headtmp<<6) & 0xFF)==0) bjnum=5;
        else if (((headtmp<<7) & 0xFF)==0) bjnum=6;

        for (x=0;x<bjnum;x++)
        {
            bjid=(*dataid)|(*(dataid+1)<<8);
            dataid+=2;
            st_word_states.bjno=(*(st_bjpot+bjid))|((*(st_bjpot+bjid+1))<<8)|((*(st_bjpot+bjid+2))<<16);

            st_word_states.bjx=(signed char)(*dataid);
            dataid++;

            st_word_states.bjy=(signed char)(*dataid)+25;
            dataid++;

            bjzoom1=(headtmp<<x) & 0xFF;
            bjzoom1=(bjzoom1>>7) & 0x01;
            if(bjzoom1==1)
            {
                st_word_states.bjxzoom=*dataid;
                dataid++;
                st_word_states.bjyzoom=*dataid;
                dataid++;
            }
            else
            {
                st_word_states.bjyzoom=st_word_states.bjxzoom=128;
            }

            if (bjid/3<lpfont_states->maxbjno)
                St_Draw_BJ();

        }

        break;
    }
    St_anti_fd_gb_out(wordid,wordidmode,halffhid,isbufword);


/* Free the memory used  here */
    if (st_word_states.buffersize>ST_MAX_BUFSIZE)
        GUIFree(st_pfillbmp);
    if (st_word_states.outputmode==TranOutput)
        if (st_word_states.antibufsize>ST_MAX_BUFSIZE)
            GUIFree(st_word_states.antibuf);
    return OK;

fonterr:
    if (st_word_states.buffersize>ST_MAX_BUFSIZE)
        GUIFree(st_pfillbmp);
    switch (st_word_states.outputmode)
    {
    case TranOutput:
        if (st_word_states.antibufsize>ST_MAX_BUFSIZE)
            GUIFree(st_word_states.antibuf);
        break;
    case IndexOutput:
        memset(st_word_states.antibuf,st_word_states.backcol,st_word_states.antibufsize);
        break;
    case LevOutput:
        break;
    }
    return NOT_OK;

}

STATUS St_Maindraw(int *fontsizew,int *fontsizeh,UBYTE *testword,int wordcodemode,int halffhid,
                 void *font_states,UBYTE *aibuf,int antilevel,int mode,int back_col, int fore_col, int goubian_col,
                 int isbufword,int usefd,int zoomdot, int ui16PalletteIndex )
{
    UBYTE   bjzoom1;
    int wordno,wordid=-1,wordidmode=0;
    int bjid;
    long headid;
    UBYTE *dataid;
    UBYTE headtmp;
    int x;
    UBYTE tmpword[2];

    UBYTE tmpantibuf[ST_MAX_BUFSIZE];
    int bjnum=0;
    St_Font_States *lpfont_states=0;
    int Widthlndex, HeightIndex;
    int nLev;

    st_word_states.fontw=*fontsizew;
    st_word_states.fonth=*fontsizeh;

    st_word_states.antilev=antilevel;
    st_word_states.antibufsize=st_word_states.fontw*st_word_states.fonth;

    st_word_states.bSharp=0;
    st_word_states.usefd=1;
    st_word_states.usefd=(usefd & ST_FLAG_ANTIBLINKING);
    st_word_states.bSharp=(usefd & ST_FLAG_SHARP);

    st_word_states.zoomdot=zoomdot;
    st_word_states.buffersize=0;
    st_word_states.startattop=START_AT_TOP;
    st_word_states.outputmode=LevOutput;

    if(ENABLE_DEBUG)
    {
        char tmpBuf[512] = {'\0'};
        
        sprintf(tmpBuf,"IN St_Maindraw @@@ *fontsizew: %d *fontsizeh: %d *testword: %s ", \
               *fontsizew,*fontsizeh,testword
               );
        
        PrintErrorLine(tmpBuf);

        memset(tmpBuf,'\0',512);
        
        sprintf(tmpBuf,"*font_states: %p  *aibuf: %s  back_col:%d ", \
                font_states,aibuf,back_col
               );
        
        PrintErrorLine(tmpBuf);

         memset(tmpBuf,'\0',512);
        
        sprintf(tmpBuf,"fore_col: %d usefd: %d zoomdot: %d ", \
                fore_col,usefd,zoomdot
               );
        
        PrintErrorLine(tmpBuf);
    
    }

    if (st_word_states.fontw>ST_MAX_FONT_SIZE || st_word_states.fonth>ST_MAX_FONT_SIZE ||
        st_word_states.fontw<ST_MIN_FONT_SIZE || st_word_states.fonth<ST_MIN_FONT_SIZE)
    {
        goto fonterr;
    }

    if (mode<0 || mode>=ST_COLOR_NUM)
    {
        st_word_states.usecolortab=0;
        st_word_states.outputmode=LevOutput;
    }
    else
    {
        st_word_states.usecolortab=ColPal;
        if (back_col==256)
            st_word_states.outputmode=TranOutput;
        else
            st_word_states.outputmode=IndexOutput;

        if (back_col<0 || back_col>256)
            st_word_states.backcol=*st_word_states.usecolortab;
        else
            st_word_states.backcol=back_col;
    }
    if (usefd & ST_FLAG_STROKE_1)
    {
        if (usefd & ST_FLAG_STROKE_2)
        {
            st_word_states.usegoubian=2;
            st_word_states.zoomdot-=4;
        }
        else
        {
            st_word_states.usegoubian=1;
            st_word_states.zoomdot-=2;
        }
        if (st_word_states.usecolortab && goubian_col!=-1)
        {
            st_word_states.usecolortab[17]=st_word_states.usecolortab[18]=goubian_col;
            st_word_states.usecolortab[19]=goubian_col;
        }
    }
    else
    {
        st_word_states.usegoubian=0;
    }

    switch (st_word_states.outputmode)
    {
    case TranOutput:
        st_word_states.antibuf=0;
        if (st_word_states.antibufsize>ST_MAX_BUFSIZE)
            st_word_states.antibuf=(UBYTE*)GUIMalloc(st_word_states.antibufsize);
        else
            st_word_states.antibuf=tmpantibuf;
        if (!st_word_states.antibuf)
            goto fonterr;
        st_word_states.lpaibuf=aibuf;
        break;
    default:
        st_word_states.antibuf=aibuf;
        break;
    }
    memset(st_word_states.antibuf,0,st_word_states.antibufsize);


    if (!St_SetAllValue())
    {
        st_word_states.buffersize=0;
        goto fonterr;
    }

    if (wordcodemode!=2 && testword[0]>=0x20 && testword[0]<0x80)
    {
        tmpword[0]=tmpword[1]=testword[0];
    }
    else if (wordcodemode==0)
    {
        tmpword[0]=testword[0];
        tmpword[1]=0;
    }
/********* Add 2004.08.21 19:02 for jp fixwidth char *******/
    else if (wordcodemode==4 && testword[0]>=0xA1 && testword[0]<=0xDF)
    {
        halffhid=2;
        tmpword[0]=testword[0];
        tmpword[1]=0;
    }
    else if (wordcodemode==5 && testword[0]==0x8E && testword[1]>=0xA1 && testword[1]<=0xDF)
    {
        halffhid=2;
        tmpword[0]=testword[0];
        tmpword[1]=testword[1];
    }
/********* End Add 2004.08.21 19:02 for jp fixwidth char *******/
    else
    {
        tmpword[0]=testword[0];
        tmpword[1]=testword[1];
    }

    if (!font_states)
    {
        st_word_states.buffersize=0;
        goto fonterr;
    }
    lpfont_states=(St_Font_States*)font_states;
    if (halffhid>lpfont_states->halffhnum || halffhid<1)
        halffhid=1;
    st_datc=lpfont_states->font_datc;
    st_datadat=lpfont_states->font_data;
    st_headdat=lpfont_states->font_head;
    st_bjpot=lpfont_states->font_bjpot;

    wordno=St_CodeToWordno(tmpword,wordcodemode,lpfont_states);
    wordid=St_GetWordID(wordno,&wordidmode,lpfont_states);
    if (wordidmode==0 || wordid<0)
    {
        st_word_states.buffersize=0;
        goto fonterr;
    }
    if (wordidmode!=1)
    {
        halffhid=1;
    }

#if ST_MAX_BUFWORD_NUM
    if (isbufword && st_word_states.fontw<=ST_WORD_BUF_W && st_word_states.fonth<=ST_WORD_BUF_H)
    {
        if (St_FindBufWord(wordid, wordidmode, halffhid))
        {
            if (wordidmode==1)
            {
                *fontsizew=((lpfont_states->charw[halffhid-1][wordid])*st_word_states.fontw)>>7;
                *fontsizew=min(st_word_states.fontw,max(0,*fontsizew));
            }
            if (st_word_states.outputmode==TranOutput)
                if (st_word_states.antibufsize>ST_MAX_BUFSIZE)
                    GUIFree(st_word_states.antibuf);
            return NOT_OK;
        }
    }
#endif

    if (st_word_states.buffersize<=ST_MAX_BUFSIZE)
    {
        memset(bmp1,0,st_word_states.buffersize);
        st_pfillbmp=bmp1;
    }
    else
    {
        st_pfillbmp=0;
        st_pfillbmp=(UBYTE*)GUIMalloc(st_word_states.buffersize);
        memset ( st_pfillbmp, 0, st_word_states.buffersize);
        if (!st_pfillbmp)
        {
            st_word_states.buffersize=0;
            goto fonterr;
        }
    }

    switch (wordidmode)
    {
    case 1:
        bjid=((halffhid-1)*(96+128)+wordid)*3;
        st_word_states.bjno=(*(lpfont_states->halffhpot+bjid))|((*(lpfont_states->halffhpot+bjid+1))<<8)|((*(lpfont_states->halffhpot+bjid+2))<<16);
        st_word_states.bjx=0;
        st_word_states.bjy=25;
        st_word_states.bjxzoom=st_word_states.bjyzoom=128;
        St_Draw_BJ();
        *fontsizew=((lpfont_states->charw[halffhid-1][wordid])*st_word_states.fontw+127)>>7;
        *fontsizew=(*fontsizew)+1;
        *fontsizew=min(st_word_states.fontw,max(0,*fontsizew));
        break;
    case 2:
        bjid=wordid*3;
        st_word_states.bjno=(*(lpfont_states->fhpot+bjid))|((*(lpfont_states->fhpot+bjid+1))<<8)|((*(lpfont_states->fhpot+bjid+2))<<16);
        st_word_states.bjx=0;
        st_word_states.bjy=25;
        st_word_states.bjxzoom=st_word_states.bjyzoom=128;
        St_Draw_BJ();
        break;
    case 3:

        headid=wordid*3;

        dataid=st_datadat+(*(st_headdat+headid)|(*(st_headdat+headid+1)<<8)|(*(st_headdat+headid+2)<<16));

        headtmp=*dataid;
        dataid++;

        if (((headtmp<<1) & 0xFF)==0) bjnum=0;
        else if (((headtmp<<2) & 0xFF)==0) bjnum=1;
        else if (((headtmp<<3) & 0xFF)==0) bjnum=2;
        else if (((headtmp<<4) & 0xFF)==0) bjnum=3;
        else if (((headtmp<<5) & 0xFF)==0) bjnum=4;
        else if (((headtmp<<6) & 0xFF)==0) bjnum=5;
        else if (((headtmp<<7) & 0xFF)==0) bjnum=6;

        for (x=0;x<bjnum;x++)
        {
            bjid=(*dataid)|(*(dataid+1)<<8);
            dataid+=2;
            st_word_states.bjno=(*(st_bjpot+bjid))|((*(st_bjpot+bjid+1))<<8)|((*(st_bjpot+bjid+2))<<16);

            st_word_states.bjx=(signed char)(*dataid);
            dataid++;

            st_word_states.bjy=(signed char)(*dataid)+25;
            dataid++;

            bjzoom1=(headtmp<<x) & 0xFF;
            bjzoom1=(bjzoom1>>7) & 0x01;
            if(bjzoom1==1)
            {
                st_word_states.bjxzoom=*dataid;
                dataid++;
                st_word_states.bjyzoom=*dataid;
                dataid++;
            }
            else
            {
                st_word_states.bjyzoom=st_word_states.bjxzoom=128;
            }

            if (bjid/3<lpfont_states->maxbjno)
                St_Draw_BJ();

        }

        break;
    }
    St_anti_fd_gb_out(wordid,wordidmode,halffhid,isbufword);

    
    for (HeightIndex=0;HeightIndex<*fontsizeh;HeightIndex++)
    {
     for (Widthlndex=0;Widthlndex<st_word_states.fontw;Widthlndex++)
     {
         nLev=aibuf[*fontsizeh*HeightIndex+Widthlndex];
    
         /*Display each pixel, modify it according to system display function here */
         if ( ui16PalletteIndex == 16 )
         {
             if ( nLev < CHOOSE_LEVEL )
                 aibuf[*fontsizeh*HeightIndex+Widthlndex]= back_col;
             else
                 aibuf[*fontsizeh*HeightIndex+Widthlndex]= fore_col;
         }
         else
             aibuf[*fontsizeh*HeightIndex+Widthlndex]= ColPal[nLev];
     }
    }
    

/* Free the memory used  here */
    if (st_word_states.buffersize>ST_MAX_BUFSIZE)
        GUIFree(st_pfillbmp);
    if (st_word_states.outputmode==TranOutput)
        if (st_word_states.antibufsize>ST_MAX_BUFSIZE)
            GUIFree(st_word_states.antibuf);
    return OK;

fonterr:
    if (st_word_states.buffersize>ST_MAX_BUFSIZE)
        GUIFree(st_pfillbmp);
    switch (st_word_states.outputmode)
    {
    case TranOutput:
        if (st_word_states.antibufsize>ST_MAX_BUFSIZE)
            GUIFree(st_word_states.antibuf);
        break;
    case IndexOutput:
        memset(st_word_states.antibuf,st_word_states.backcol,st_word_states.antibufsize);
        break;
    case LevOutput:
        break;
    }
    return NOT_OK;

} /* end of main() */


int Sinotype_getGlyph(void * font_data,  FontEngineInterfaceGlyph *glyph)
{
	int fontw, fonth;
	unsigned char testword[2];
	static int firstRUN=1;
	int i;

	fontw = glyph->pixelSizeW;
	fonth = glyph->pixelSizeH;
	glyph->yAscent = fonth * 103 / 128;
	glyph->yDescent = fonth - glyph->yAscent;
	glyph->yLeading = 0;
	glyph->yTrailing = 0;
	glyph->xLeading = 0;

	testword[0] = ((glyph->character) & 0xFF);
	testword[1] = (((glyph->character) >> 8) & 0xFF);

	if (firstRUN==1)
	{
		for (i=0;i<16;i++)
		{
			ColPal[i]=16*i;
		}
		ColPal[16]=255;
		firstRUN=0;
	}
	St_Maindraw(&fontw, &fonth, testword, 2, glyph->asciiID, font_data, glyph->bitmapData, 16, -1, 
				-1, -1, -1, glyph->cacheChar, glyph->charEffect, 0, 256);

	glyph->pixelRectH = fonth;
	glyph->pixelRectW = fontw;
	glyph->xAdvance = fontw;

	return OK;

}


int GetColIndex(OSDYUVCOLOUR *Palette,unsigned char r,unsigned char g,unsigned char b,int PerCor, int ui16TotalPalletteIndex)
{
    int i ,min=256;
    unsigned char rr,rg,rb,dr,dg,db;
    unsigned char ra;
    int ret=-1;
    unsigned char maxval;
    OSDYUVCOLOUR    yuv;
    OSDRGBCOLOUR    b_rgb;

    maxval=max(r,max(g,b));
    if (maxval==g)
        min=40;
    else if (maxval==r)
        min=60;
    else
        min=80;
    for(i=0;i<ui16TotalPalletteIndex;i++)
    {
        if (i==PerCor)
            continue;

        /********got alpha of index i*********/

        yuv = Palette[ i ];

        APIYuv2Rgb(&yuv, &b_rgb);

        rr=b_rgb.r;
        rg=b_rgb.g;
        rb=b_rgb.b;
        ra=b_rgb.transp;

        if (ra!=255)
            continue;

        dr=(rr>r)?rr-r:r-rr;
        dg=(rg>g)?rg-g:g-rg;
        db=(rb>b)?rb-b:b-rb;

        if(dr+dg+db==0)
        {
            ret=i;
            return ret;
        }

        if(dr+dg+db<min)
        {
            min=dr+dg+db;
            ret=i;
        }
    }
    return ret;
}

int St_AutoMatch(unsigned char ForeColor,unsigned char BackColor,int TranColor, OSDYUVCOLOUR  *Palette, int antilev, int ui16TotalPalletteIndex, int renderMode)
{
    unsigned char fontr,fontg,fontb,backr,backg,backb,r,g,b;
    unsigned char fonta,backa,a;
    int nIndex;
    int i,j;
    unsigned char colnum=0;
    unsigned char pcol[17];
    int newcol=0;
    UBYTE *OutCor;
    OSDYUVCOLOUR    yuv;
    OSDRGBCOLOUR    f_rgb, b_rgb;
    int gray=0;

    if ((renderMode == (SINO_RENDER_MODE_TRANSPARENT | SINO_RENDER_OPTION_MULTIPLE_TRANSP))
    || (renderMode == (SINO_RENDER_MODE_TRANSPARENT | SINO_RENDER_OPTION_STROKE)))
    {
        BackColor = TranColor;
    }

    OutCor=ColPal;

    /********got colpal*********/

    yuv = Palette[ ForeColor ];

    APIYuv2Rgb(&yuv, &f_rgb);

    fontr=f_rgb.r;
    fontg=f_rgb.g;
    fontb=f_rgb.b;
    fonta=f_rgb.transp;

    if (renderMode == (SINO_RENDER_MODE_TRANSPARENT | SINO_RENDER_OPTION_MULTIPLE_TRANSP))
    {
        backa=0;
        /********got alpha of index ForeColor*********/
        backr=fontr;
        backg=fontg;
        backb=fontb;
        fonta=fonta;
    }
    else if (renderMode == (SINO_RENDER_MODE_TRANSPARENT | SINO_RENDER_OPTION_STROKE))
    {
        gray=(30*fontr+59*fontg+11*fontb)/100;
        if (gray>128)
        {
            backr=10;
            backg=10;
            backb=40;
        }
        else
        {
            backr=245;
            backg=245;
            backb=245;
        }
    }
    else
    {
        yuv = Palette[ BackColor ];
        APIYuv2Rgb(&yuv, &b_rgb);
        backr=b_rgb.r;
        backg=b_rgb.g;
        backb=b_rgb.b;
    }

    if (renderMode == (SINO_RENDER_MODE_TRANSPARENT | SINO_RENDER_OPTION_MULTIPLE_TRANSP))
    {
        for (i=antilev;i>=0;i--)
        {
            a=(fonta*i+backa*(antilev-i))/antilev;

            nIndex=GetColAlphaIndex(Palette,fontr,fontg,fontb,TranColor, ui16TotalPalletteIndex, a);

            if (nIndex==-1)
                OutCor[i]=OutCor[i+1];
            else
                OutCor[i]=nIndex;
        }
    }
    else
    {
        for (i=antilev;i>=0;i--)
        {
            r=(fontr*i+backr*(antilev-i))/antilev;
            g=(fontg*i+backg*(antilev-i))/antilev;
            b=(fontb*i+backb*(antilev-i))/antilev;

            nIndex=GetColIndex(Palette,r,g,b,TranColor, ui16TotalPalletteIndex);

            if (nIndex==-1)
                OutCor[i]=OutCor[i+1];
            else
                OutCor[i]=nIndex;
        }
    }
    pcol[0]=OutCor[0];
    colnum=1;
    for (i=1;i<=antilev;i++)
    {
        newcol=1;
        for (j=0;j<colnum;j++)
        {
            if (OutCor[i]==pcol[j])
            {
                newcol=0;
                break;
            }
        }
        if (newcol)
        {
            pcol[j]=OutCor[i];
            colnum++;
        }
    }
    if (colnum==2)
    {
        if (antilev==8)
        {
            OutCor[0]=OutCor[1]=OutCor[2]=pcol[0];
            OutCor[3]=OutCor[4]=OutCor[5]=OutCor[6]=OutCor[7]=OutCor[8]=pcol[1];
        }
        else if (antilev==6)
        {
            OutCor[0]=OutCor[1]=pcol[0];
            OutCor[2]=OutCor[3]=OutCor[4]=OutCor[5]=OutCor[6]=pcol[1];
        }
        else if (antilev==4)
        {
            OutCor[0]=OutCor[1]=pcol[0];
            OutCor[2]=OutCor[3]=OutCor[4]=pcol[1];
        }
        else if (antilev==12 || antilev==16)
        {
            OutCor[0]=OutCor[1]=OutCor[2]=OutCor[3]=pcol[0];
            for (i=4;i<=antilev;i++)
                OutCor[i]=pcol[1];
        }
    }
    if (colnum==3)
    {

        if (antilev==8)
        {
            OutCor[1]=OutCor[2]=OutCor[3]=pcol[1];
            OutCor[4]=OutCor[5]=OutCor[6]=OutCor[7]=OutCor[8]=pcol[2];
        }
        else if (antilev==6)
        {
            OutCor[1]=OutCor[2]=pcol[1];
            OutCor[3]=OutCor[4]=OutCor[5]=OutCor[6]=pcol[2];
        }
        else if (antilev==4)
        {
            OutCor[1]=OutCor[2]=pcol[1];
            OutCor[3]=OutCor[4]=pcol[2];
        }
        else if (antilev==12 || antilev==16)
        {
            OutCor[1]=OutCor[2]=OutCor[3]=OutCor[4]=OutCor[5]=OutCor[6]=pcol[1];
            for (i=7;i<=antilev;i++)
                OutCor[i]=pcol[2];
        }

    }
    if (antilev==16)
    {
        if (OutCor[3]==OutCor[0])
        {
            OutCor[3]=OutCor[4];
        }
        if (OutCor[2]==OutCor[0])
        {
            OutCor[2]=OutCor[3];
        }
        if (OutCor[1]==OutCor[0])
        {
            OutCor[1]=OutCor[2];
        }
    }
    if (renderMode == (SINO_RENDER_MODE_TRANSPARENT | SINO_RENDER_OPTION_STROKE))
    {
        OutCor[17]=OutCor[18]=OutCor[19]=OutCor[0];
    }
    if ((renderMode | SINO_RENDER_MODE_TRANSPARENT) == SINO_RENDER_MODE_TRANSPARENT)
    {
        OutCor[0]=TranColor;
    }
    else
    {
        OutCor[0]=BackColor;
    }

    return 1;
}

int GetColAlphaIndex(OSDYUVCOLOUR *Palette,unsigned char r,unsigned char g,unsigned char b,int PerCor, int ui16TotalPalletteIndex, unsigned char a)
{
    int i ,min=256;
    unsigned char rr,rg,rb;
    unsigned char ra,da;
    int ret=-1;
    OSDYUVCOLOUR    yuv;
    OSDRGBCOLOUR    b_rgb;

    if (a==0)
        return PerCor;

    for(i=0;i<ui16TotalPalletteIndex;i++)
    {
        if (i==PerCor)
            continue;

        /********got alpha of index i*********/

        yuv = Palette[ i ];

        APIYuv2Rgb(&yuv, &b_rgb);

        rr=b_rgb.r;
        rg=b_rgb.g;
        rb=b_rgb.b;
        ra=b_rgb.transp;

        if (ra==0)
            continue;

        if (rr==r && rg==g && rb==b)
        {
            da=(ra>a)?ra-a:a-ra;
            if (da==0)
            {
                ret=i;
                return ret;
            }
            if (da<min)
            {
                min=da;
                ret=i;
            }
        }
    }
    return ret;
}
#endif  /*SINOTYPEFONT_USED*/

/*end of file*/

