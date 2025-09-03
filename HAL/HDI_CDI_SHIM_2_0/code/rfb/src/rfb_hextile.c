/*
 * hextile.c
 *
 * Routines to implement Hextile Encoding
 */

/*
 *  OSXvnc Copyright (C) 2001 Dan McGuirk <mcguirk@incompleteness.net>.
 *  Original Xvnc code Copyright (C) 1999 AT&T Laboratories Cambridge.  
 *  All Rights Reserved.
 *
 *  This is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This software is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this software; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307,
 *  USA.
 */



#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/fcntl.h>

#include "system_common.h"
#include "systemitc_api.h"
#include "systemconfig_common.h"
#include "systemutil_thread.h"
#include "systemconfig.h"
#include "memman.h"
#include "memman_api.h"
#include "semaphore.h"

#include "rfb_if.h"
#include "rfb_interface.h"
#include "rfb_fb.h"
#include "rfb_common.h"
#include "rfb_config.h"
#include "rfb_client.h"
#include "rfb_server.h"
#include<fcntl.h>
#include<unistd.h>
#include "rfb_debug.h"

static char sendHextiles8(char buffer_vnc[],unsigned int *buf_len,int rx, int ry, int rw, int rh);
static char sendHextiles16(char buffer_vnc[],unsigned int *buf_len, int rx, int ry, int rw, int rh);
static char sendHextiles32(char buffer_vnc[],unsigned int *buf_len,int rx, int ry, int rw, int rh);

void rfb_get_line_data (RFB_IF_PixelFormat *out,
                 char *iptr, char *optr, int bytesBetweenInputLines,
                 int width, int height);
/*
 * rfbSendRectEncodingHextile - send a rectangle using hextile encoding.
 */

extern RFB_ServerInfo   g_rfb_server_data;

static char g_rfb_buffer_vnc[0x100000];
unsigned long send_pixel_data_hextile_enc_to_client(int32_t client_fd,RFB_PixelResponse *pixel_response)


{

    
    uint32_t buf_len = 0;

     int x = pixel_response[0].start_x;
   int y = pixel_response[0].start_y;
   int w = pixel_response[0].width;
   int h = pixel_response[0].height;
    RFB_FBUpdateResponse fbresponse;

    
    RFB_PixelResponse temp_pixel_response;

    RFB_INT_EXIT_MSG("\n");
    
    fbresponse.message_type =   RFB_FRAME_BUFFER_RESPONSE;
    fbresponse.nb_rectangles = rfb_host_nwbyteorder_conv16( 1);

    memcpy(g_rfb_buffer_vnc,&fbresponse,sizeof(RFB_FBUpdateResponse)) ;
    buf_len+= sizeof(RFB_FBUpdateResponse);


    
    temp_pixel_response.start_x= rfb_host_nwbyteorder_conv16(x);
    temp_pixel_response.start_y= rfb_host_nwbyteorder_conv16(y);
    temp_pixel_response.width= rfb_host_nwbyteorder_conv16(w);
    temp_pixel_response.height= rfb_host_nwbyteorder_conv16(h);
    temp_pixel_response.encoding_type= rfb_host_nwbyteorder_conv32(pixel_response[0].encoding_type);

    
    memcpy(&g_rfb_buffer_vnc[buf_len], (char *)&temp_pixel_response, sizeof (RFB_PixelResponse));
    buf_len += sizeof (RFB_PixelResponse);


    switch (g_rfb_server_data.screen.pixel_fmt.bits_per_pixel) {
    case 8:
      sendHextiles8(g_rfb_buffer_vnc, &buf_len, x, y, w, h);
      break;
    case 16:
         sendHextiles16(g_rfb_buffer_vnc,&buf_len, x, y, w, h);
         break;
    case 32:
         sendHextiles32(g_rfb_buffer_vnc,&buf_len, x, y, w, h);
         break;
    }

    if (rfb_write_to_client(client_fd,g_rfb_buffer_vnc,buf_len) < 0)
    {
        RFB_ERROR_MSG("Unable to wite the pixel data to client fd, %d, errno: %d\n",client_fd,errno);
        return -1;
    }

    RFB_INT_EXIT_MSG("Bytes sent : %u\n", buf_len);
    return buf_len;
}


void
rfb_get_line_data (RFB_IF_PixelFormat *out,
                 char *iptr, char *optr, int bytesBetweenInputLines,
                 int width, int height)
{
    int bytesPerOutputLine = width * (out->bits_per_pixel / 8);

    while (height > 0) {
        memcpy(optr, iptr, bytesPerOutputLine);
        iptr += bytesBetweenInputLines;
        optr += bytesPerOutputLine;
        height--;
    }
}


#define rfbHextileRaw            (1 << 0)
#define rfbHextileBackgroundSpecified    (1 << 1)
#define rfbHextileForegroundSpecified    (1 << 2)
#define rfbHextileAnySubrects        (1 << 3)
#define rfbHextileSubrectsColoured    (1 << 4)


#define rfbHextilePackXY(x,y) (((x) << 4) | (y))
#define rfbHextilePackWH(w,h) ((((w)-1) << 4) | ((h)-1))
#define rfbHextileExtractX(byte) ((byte) >> 4)
#define rfbHextileExtractY(byte) ((byte) & 0xf)
#define rfbHextileExtractW(byte) (((byte) >> 4) + 1)
#define rfbHextileExtractH(byte) (((byte) & 0xf) + 1)


#define PUT_PIXEL8(pix) (buffer_vnc[(*buf_len)++] = (pix))

#define PUT_PIXEL16(pix) (buffer_vnc[(*buf_len)++] = ((char*)&(pix))[0], \
                          buffer_vnc[(*buf_len)++]  = ((char*)&(pix))[1])

#define PUT_PIXEL32(pix) (buffer_vnc[(*buf_len)++]  = ((char*)&(pix))[0], \
                          buffer_vnc[(*buf_len)++]  = ((char*)&(pix))[1], \
                          buffer_vnc[(*buf_len)++]  = ((char*)&(pix))[2], \
                          buffer_vnc[(*buf_len)++]  = ((char*)&(pix))[3])



typedef unsigned int uint32_t;
typedef unsigned char uint8_t;
typedef unsigned short uint16_t;

#define DEFINE_SEND_HEXTILES(bpp)                          \ 
                                                                                \
                                                                                \
static char subrectEncode##bpp(char buffer_vnc[],unsigned int *buf_len, uint##bpp##_t *data,        \
        int w, int h, uint##bpp##_t bg, uint##bpp##_t fg, char mono);\
static void testColours##bpp(uint##bpp##_t *data, int size, char *mono,      \
                  char *solid, uint##bpp##_t *bg, uint##bpp##_t *fg);        \
                                                                                \
                                                                                \
/*                                                                              \
 * rfbSendHextiles                                                              \
 */                                                                             \
                                                                                \
static char                                                                  \
sendHextiles##bpp(char buffer_vnc[],unsigned int *buf_len,  int rx, int ry, int rw, int rh) {            \
    int x, y, w, h;                                                             \
    int startUblen;                                                             \
    char *fbptr;                                                                \
    uint##bpp##_t bg = 0, fg = 0, newBg, newFg;                                 \
    char mono, solid;                                                        \
    char validBg = FALSE;                                                    \
    char validFg = FALSE;                                                    \
    uint##bpp##_t clientPixelData[16*16*(bpp/8)];                               \
    for (y = ry; y < ry+rh; y += 16) {                                          \
        for (x = rx; x < rx+rw; x += 16) {                                      \
            w = h = 16;                                                         \
            if (rx+rw - x < 16)                                                 \
                w = rx+rw - x;                                                  \
            if (ry+rh - y < 16)                                                 \
                h = ry+rh - y;                                                  \
                                                                                \
           /* printf("sendHextiles  buf_len:%d, x : %d y : %d \n",*buf_len, x,y);            */                                                       \
            fbptr = (g_rfb_server_data.screen.screen_buffer+ (g_rfb_server_data.screen.pitch * y)   \
                     + (x * (g_rfb_server_data.screen.pixel_fmt.bits_per_pixel / 8)));                   \
                                                                                \
            rfb_get_line_data( &g_rfb_server_data.screen.pixel_fmt,      \
                               fbptr, (char *)clientPixelData,     \
                               g_rfb_server_data.screen.pitch, w, h);           \
                                                                                \
            startUblen = (*buf_len);                                             \
            buffer_vnc[startUblen] = 0;                                      \
            (*buf_len)++;                                                        \
                                                                                \
            testColours##bpp(clientPixelData, w * h,                            \
                             &mono, &solid, &newBg, &newFg);                    \
                                                                                \
            if (!validBg || (newBg != bg)) {                                    \
                validBg = TRUE;                                                 \
                bg = newBg;                                                     \
                buffer_vnc[startUblen] |= rfbHextileBackgroundSpecified;     \
                PUT_PIXEL##bpp(bg);                                             \
            }                                                                   \
                                                                                \
            if (solid) {                                                        \
                continue;                                                       \
            }                                                                   \
                                                                                \
            buffer_vnc[startUblen] |= rfbHextileAnySubrects;                 \
                                                                                \
            if (mono) {                                                         \
                if (!validFg || (newFg != fg)) {                                \
                    validFg = TRUE;                                             \
                    fg = newFg;                                                 \
                    buffer_vnc[startUblen] |= rfbHextileForegroundSpecified; \
                    PUT_PIXEL##bpp(fg);                                         \
                }                                                               \
            } else {                                                            \
                validFg = FALSE;                                                \
                buffer_vnc[startUblen] |= rfbHextileSubrectsColoured;        \
            }                                                                   \
                                                                                \
            if (!subrectEncode##bpp(buffer_vnc, buf_len, clientPixelData, w, h, bg, fg, mono)) { \
                /* encoding was too large, use raw */                           \
                validBg = FALSE;                                                \
                validFg = FALSE;                                                \
                (*buf_len) = startUblen;                                         \
                buffer_vnc[(*buf_len)++] = rfbHextileRaw;                     \
                rfb_get_line_data( &g_rfb_server_data.screen.pixel_fmt, fbptr,        \
                                   (char *)clientPixelData,                     \
                                   g_rfb_server_data.screen.pitch, w, h); \
                                                                                \
                memcpy(&buffer_vnc[(*buf_len)], (char *)clientPixelData,      \
                       w * h * (bpp/8));                                        \
                                                                                \
                (*buf_len) += w * h * (bpp/8);                                   \
            }                                                                   \
        }                                                                       \
    }                                                                           \
                                                                                \
    return TRUE;                                                                \
}                                                                               \
                                                                                \
                                                                                \
static char                                                                  \
subrectEncode##bpp(char buffer_vnc[],unsigned int *buf_len,uint##bpp##_t *data, int w, int h,          \
                   uint##bpp##_t bg, uint##bpp##_t fg, char mono)            \
{                                                                               \
    uint##bpp##_t cl2;                                                          \
    int x,y;                                                                    \
    int i,j;                                                                    \
    int hx=0,hy,vx=0,vy;                                                        \
    int hyflag;                                                                 \
    uint##bpp##_t *seg;                                                         \
    uint##bpp##_t *line;                                                        \
    int hw,hh,vw,vh;                                                            \
    int thex,they,thew,theh;                                                    \
    int numsubs = 0;                                                            \
    int newLen;                                                                 \
    int nSubrectsUblen;                                                         \
                                                                                \
    nSubrectsUblen = *buf_len;                                                 \
    (*buf_len)++;                                                                \
                                                                                \
    for (y=0; y<h; y++) {                                                       \
        line = data+(y*w);                                                      \
        for (x=0; x<w; x++) {                                                   \
            if (line[x] != bg) {                                                \
                cl2 = line[x];                                                  \
                hy = y-1;                                                       \
                hyflag = 1;                                                     \
                for (j=y; j<h; j++) {                                           \
                    seg = data+(j*w);                                           \
                    if (seg[x] != cl2) {break;}                                 \
                    i = x;                                                      \
                    while ((seg[i] == cl2) && (i < w)) i += 1;                  \
                    i -= 1;                                                     \
                    if (j == y) vx = hx = i;                                    \
                    if (i < vx) vx = i;                                         \
                    if ((hyflag > 0) && (i >= hx)) {                            \
                        hy += 1;                                                \
                    } else {                                                    \
                        hyflag = 0;                                             \
                    }                                                           \
                }                                                               \
                vy = j-1;                                                       \
                                                                                \
                /* We now have two possible subrects: (x,y,hx,hy) and           \
                 * (x,y,vx,vy).  We'll choose the bigger of the two.            \
                 */                                                             \
                hw = hx-x+1;                                                    \
                hh = hy-y+1;                                                    \
                vw = vx-x+1;                                                    \
                vh = vy-y+1;                                                    \
                                                                                \
                thex = x;                                                       \
                they = y;                                                       \
                                                                                \
                if ((hw*hh) > (vw*vh)) {                                        \
                    thew = hw;                                                  \
                    theh = hh;                                                  \
                } else {                                                        \
                    thew = vw;                                                  \
                    theh = vh;                                                  \
                }                                                               \
                                                                                \
                if (mono) {                                                     \
                    newLen = (*buf_len) - nSubrectsUblen + 2;                    \
                } else {                                                        \
                    newLen = (*buf_len) - nSubrectsUblen + bpp/8 + 2;            \
                }                                                               \
                                                                                \
                if (newLen > (w * h * (bpp/8)))                                 \
                   { /*printf ("No reduction in mem ...newlen : %d \n ",newLen);  */return FALSE; }                                              \
                                                                                \
                numsubs += 1;                                                   \
                                                                                \
                if (!mono) PUT_PIXEL##bpp(cl2);                                 \
                                                                                \
                buffer_vnc[(*buf_len)++] = rfbHextilePackXY(thex,they);       \
                buffer_vnc[(*buf_len)++] = rfbHextilePackWH(thew,theh);       \
                                                                                \
                /*                                                              \
                 * Now mark the subrect as done.                                \
                 */                                                             \
                for (j=they; j < (they+theh); j++) {                            \
                    for (i=thex; i < (thex+thew); i++) {                        \
                        data[j*w+i] = bg;                                       \
                    }                                                           \
                }                                                               \
            }                                                                   \
        }                                                                       \
    }                                                                           \
                                                                                \
    buffer_vnc[nSubrectsUblen] = numsubs;                                    \
                                                                                \
    return TRUE;                                                                \
}                                                                               \
                                                                                \
                                                                                \
/*                                                                              \
 * testColours() tests if there are one (solid), two (mono) or more             \
 * colours in a tile and gets a reasonable guess at the best background         \
 * pixel, and the foreground pixel for mono.                                    \
 */                                                                             \
                                                                                \
static void                                                                     \
testColours##bpp(uint##bpp##_t *data, int size, char *mono, char *solid,  \
                 uint##bpp##_t *bg, uint##bpp##_t *fg) {                        \
    uint##bpp##_t colour1 = 0, colour2 = 0;                                     \
    int n1 = 0, n2 = 0;                                                         \
    *mono = TRUE;                                                               \
    *solid = TRUE;                                                              \
                                                                                \
    for (; size > 0; size--, data++) {                                          \
                                                                                \
        if (n1 == 0)                                                            \
            colour1 = *data;                                                    \
                                                                                \
        if (*data == colour1) {                                                 \
            n1++;                                                               \
            continue;                                                           \
        }                                                                       \
                                                                                \
        if (n2 == 0) {                                                          \
            *solid = FALSE;                                                     \
            colour2 = *data;                                                    \
        }                                                                       \
                                                                                \
        if (*data == colour2) {                                                 \
            n2++;                                                               \
            continue;                                                           \
        }                                                                       \
                                                                                \
        *mono = FALSE;                                                          \
        break;                                                                  \
    }                                                                           \
                                                                                \
    if (n1 > n2) {                                                              \
        *bg = colour1;                                                          \
        *fg = colour2;                                                          \
    } else {                                                                    \
        *bg = colour2;                                                          \
        *fg = colour1;                                                          \
    }                                                                           \
}

DEFINE_SEND_HEXTILES(8)
DEFINE_SEND_HEXTILES(16)
DEFINE_SEND_HEXTILES(32)

