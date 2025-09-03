/*
 * zlib.c
 *
 * Routines to implement zlib based encoding (deflate).
 */

/*
 *  Copyright (C) 2000 Tridia Corporation.  All Rights Reserved.
 *  Copyright (C) 1999 AT&T Laboratories Cambridge.  All Rights Reserved.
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
 *
 * For the latest source code, please check:
 *
 * http://www.developRFB.org/
 *
 * or send email to feedback@developvnc.org.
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

#include "rfb_zlib.h"

typedef struct {
    unsigned int nBytes;
} rfbZlibHeader;


#define UPDATE_BUF_SIZE 30000
#define RFB_ENCODE_ZLIB_MIN_COMP_SIZE (17)


extern RFB_ServerInfo   g_rfb_server_data;

/*
 * zlibBeforeBuf contains pixel data in the client's format.
 * zlibAfterBuf contains the zlib (deflated) encoding version.
 * If the zlib compressed/encoded version is
 * larger than the raw data or if it exceeds zlibAfterBufSize then
 * raw encoding is used instead.
 */

/*
 * Out of lazyiness, we use thread local storage for zlib as we did for
 * tight.  N.B. ZRLE does it the traditional way with per-client storage
 * (and so at least ZRLE will work threaded on older systems.)
 */
#if LIBRFBSERVER_HAVE_LIBPTHREAD && LIBRFBSERVER_HAVE_TLS && !defined(TLS) && defined(__linux__)
#define TLS __thread
#endif
#ifndef TLS
#define TLS
#endif

static TLS int zlibBeforeBufSize = 0;
static TLS char *zlibBeforeBuf = NULL;

static TLS int zlibAfterBufSize = 0;
static TLS char *zlibAfterBuf = NULL;
static TLS int zlibAfterBufLen = 0;

static TLS char *zlibcompletewriteBuf= NULL;

void rfbZlibCleanup(void)
{
  if (zlibBeforeBufSize) {
    free(zlibBeforeBuf);
    zlibBeforeBufSize=0;
  }
  if (zlibAfterBufSize) {
    zlibAfterBufSize=0;
    free(zlibAfterBuf);
  }
}


/*
 * rfbSendOneRectEncodingZlib - send a given rectangle using one Zlib
 *                              rectangle encoding.
 */

    static struct z_stream_s compStream;
    static char compStreamInited;
    static unsigned int zlibCompressLevel =1;
char rfbSendOneRectEncodingZlib(int32_t client_fd,RFB_PixelResponse *pixel_response)
{
//    rfbFramebufferUpdateRectHeader rect;
    rfbZlibHeader hdr;
    int deflateResult;
    int previousOut;
    int i;

    RFB_FBUpdateResponse fbresponse;
    RFB_PixelResponse temp_pixel_response;

    int x = pixel_response[0].start_x;
    int y = pixel_response[0].start_y;
    int w = pixel_response[0].width;
    int h = pixel_response[0].height;
    
    char *fbptr;

    int maxRawSize;
    int maxCompSize;

    unsigned int buf_len = 0;

    fbptr = (g_rfb_server_data.screen.screen_buffer + (g_rfb_server_data.screen.pitch * y)
           + (x * (g_rfb_server_data.screen.pixel_fmt.bits_per_pixel / 8)));

    maxRawSize = (pixel_response[0].width * pixel_response[0].height
                  * (g_rfb_server_data.screen.pixel_fmt.bits_per_pixel / 8));

    if (zlibBeforeBufSize < maxRawSize) {
    zlibBeforeBufSize = maxRawSize;
    if (zlibBeforeBuf == NULL)
        zlibBeforeBuf = (char *)malloc(zlibBeforeBufSize);
    else
        zlibBeforeBuf = (char *)realloc(zlibBeforeBuf, zlibBeforeBufSize);
    }

    /* zlib compression is not useful for very small data sets.
     * So, we just send these raw without any compression.
     */
    if (( w * h * (g_rfb_server_data.screen.pixel_fmt.bits_per_pixel / 8)) <
          RFB_ENCODE_ZLIB_MIN_COMP_SIZE ) {

        int result;

        /* The translation function (used also by the in raw encoding)
         * requires 4/2/1 byte alignment in the output buffer (which is
         * updateBuf for the raw encoding) based on the bitsPerPixel of
         * the viewer/client.  This prevents SIGBUS errors on some
         * architectures like SPARC, PARISC...
         */
#if 0
        if (( g_rfb_server_data.screen.pixel_fmt.bits_per_pixel > 8 ) &&
            ( buf_len % ( g_rfb_server_data.screen.pixel_fmt.bits_per_pixel / 8 )) != 0 ) {
            if (!rfbSendUpdateBuf(cl))
                return FALSE;
        }
#endif
        send_pixel_data_to_client(client_fd,pixel_response,
                                      1);
        return result;

    }

    /*
     * zlib requires output buffer to be slightly larger than the input
     * buffer, in the worst case.
     */
    maxCompSize = maxRawSize + (( maxRawSize + 99 ) / 100 ) + 12 +sizeof (rfbZlibHeader) + sizeof (RFB_PixelResponse) + sizeof(RFB_FBUpdateResponse) ;

    if (zlibAfterBufSize < maxCompSize) {
    zlibAfterBufSize = maxCompSize;
    if (zlibcompletewriteBuf == NULL)
        zlibcompletewriteBuf = (char *)malloc(zlibAfterBufSize);
    else
        zlibcompletewriteBuf = (char *)realloc(zlibcompletewriteBuf, zlibAfterBufSize);
    }

    zlibAfterBufSize-= sizeof (rfbZlibHeader) + sizeof (RFB_PixelResponse) + sizeof(RFB_FBUpdateResponse);
    zlibAfterBuf = zlibcompletewriteBuf + sizeof (rfbZlibHeader) + sizeof (RFB_PixelResponse) + sizeof(RFB_FBUpdateResponse);

    /* 
     * Convert pixel data to client format.
     */
    get_line_data(&g_rfb_server_data.screen.pixel_fmt,
                fbptr, zlibBeforeBuf,
               g_rfb_server_data.screen.pitch, w, h);

    compStream.next_in = ( Bytef * )zlibBeforeBuf;
    compStream.avail_in = w * h * (g_rfb_server_data.screen.pixel_fmt.bits_per_pixel / 8);
    compStream.next_out = ( Bytef * )zlibAfterBuf;
    compStream.avail_out = maxCompSize;
    compStream.data_type = Z_BINARY;

    /* Initialize the deflation state. */
    if ( compStreamInited == FALSE ) {

        compStream.total_in = 0;
        compStream.total_out = 0;
        compStream.zalloc = Z_NULL;
        compStream.zfree = Z_NULL;
        compStream.opaque = Z_NULL;

        deflateInit2( &compStream,
                        zlibCompressLevel,
                        Z_DEFLATED,
                        MAX_WBITS,
                        MAX_MEM_LEVEL,
                        Z_DEFAULT_STRATEGY );
        /* deflateInit( &(cl->compStream), Z_BEST_COMPRESSION ); */
        /* deflateInit( &(cl->compStream), Z_BEST_SPEED ); */
        compStreamInited = TRUE;


    }

    previousOut = compStream.total_out;

    /* Perform the compression here. */
    deflateResult = deflate( &compStream, Z_SYNC_FLUSH );

    /* Find the total size of the resulting compressed data. */
    zlibAfterBufLen = compStream.total_out - previousOut;


    if ( deflateResult != Z_OK ) {
 /*       printf("zlib deflation error: %s\n", compStream.msg); */
        return FALSE;
    }

RFB_DBG_LOW_MSG(" Compressed : %d\n",zlibAfterBufLen );
    /* Note that it is not possible to switch zlib parameters based on
     * the results of the compression pass.  The reason is
     * that we rely on the compressor and decompressor states being
     * in sync.  Compressing and then discarding the results would
     * cause lose of synchronization.
     */
#if 0
    /* Update statics */
    rfbStatRecordEncodingSent(cl, rfbEncodingZlib, sz_rfbFramebufferUpdateRectHeader + sz_rfbZlibHeader + zlibAfterBufLen,
        + w * (cl->format.bitsPerPixel / 8) * h);

    if (cl->ublen + sz_rfbFramebufferUpdateRectHeader + sz_rfbZlibHeader
    > UPDATE_BUF_SIZE)
    {
    if (!rfbSendUpdateBuf(cl))
        return FALSE;
    }
#endif

    fbresponse.message_type =   RFB_FRAME_BUFFER_RESPONSE;
    fbresponse.nb_rectangles = host_nwbyteorder_conv16( 1);

    memcpy(zlibcompletewriteBuf,&fbresponse,sizeof(RFB_FBUpdateResponse)) ;
    buf_len+= sizeof(RFB_FBUpdateResponse);
    
    temp_pixel_response.start_x= rfb_host_nwbyteorder_conv16(x);
    temp_pixel_response.start_y= rfb_host_nwbyteorder_conv16(y);
    temp_pixel_response.width= rfb_host_nwbyteorder_conv16(w);
    temp_pixel_response.height= rfb_host_nwbyteorder_conv16(h);
    temp_pixel_response.encoding_type= rfb_host_nwbyteorder_conv32(pixel_response[0].encoding_type);

    
    memcpy(&zlibcompletewriteBuf[buf_len], (char *)&temp_pixel_response, sizeof (RFB_PixelResponse));
    buf_len += sizeof (RFB_PixelResponse);


    hdr.nBytes = rfb_host_nwbyteorder_conv32(zlibAfterBufLen);

    memcpy(&zlibcompletewriteBuf[buf_len], (char *)&hdr, sizeof (rfbZlibHeader));
    buf_len += sizeof (rfbZlibHeader);
#if 0
    for (i = 0; i < zlibAfterBufLen;) {

    int bytesToCopy = UPDATE_BUF_SIZE - buf_len;

    if (i + bytesToCopy > zlibAfterBufLen) {
        bytesToCopy = zlibAfterBufLen - i;
    }

    memcpy(&buffer_vnc[buf_len], &zlibAfterBuf[i], bytesToCopy);

    buf_len += bytesToCopy;
    i += bytesToCopy;
    

    
#if 1   
    if (buf_len== UPDATE_BUF_SIZE) {
            if (rfb_write_to_client(client_fd,buffer_vnc,buf_len) < 0)
            {
                RFB_ERROR_MSG("Unable to wite the pixel data to client fd, %d, errno: %d\n",client_fd,errno);
                return -1;
            }
            buf_len = 0;
    }
    
#endif

    
    
    }
#endif    

    if (rfb_write_to_client(client_fd,zlibcompletewriteBuf,zlibAfterBufLen +  buf_len) < 0)
    {
        RFB_ERROR_MSG("Unable to wite the pixel data to client fd, %d, errno: %d\n",client_fd,errno);
        return -1;
    }

   RFB_INT_EXIT_MSG(" Sent the data, len : %d\n",zlibAfterBufLen + buf_len);
    return zlibAfterBufLen + buf_len;

}

#if 0

/*
 * rfbSendRectEncodingZlib - send a given rectangle using one or more
 *                           Zlib encoding rectangles.
 */

rfbBool
rfbSendRectEncodingZlib(rfbClientPtr cl,
                        int x,
                        int y,
                        int w,
                        int h)
{
    int  maxLines;
    int  linesRemaining;
    rfbRectangle partialRect;

    partialRect.x = x;
    partialRect.y = y;
    partialRect.w = w;
    partialRect.h = h;

    /* Determine maximum pixel/scan lines allowed per rectangle. */
    maxLines = ( ZLIB_MAX_SIZE(w) / w );

    /* Initialize number of scan lines left to do. */
    linesRemaining = h;

    /* Loop until all work is done. */
    while ( linesRemaining > 0 ) {

        int linesToComp;

        if ( maxLines < linesRemaining )
            linesToComp = maxLines;
        else
            linesToComp = linesRemaining;

        partialRect.h = linesToComp;

        /* Encode (compress) and send the next rectangle. */
        if ( ! rfbSendOneRectEncodingZlib( cl,
                                           partialRect.x,
                                           partialRect.y,
                                           partialRect.w,
                                           partialRect.h )) {

            return FALSE;
        }

        /* Technically, flushing the buffer here is not extrememly
         * efficient.  However, this improves the overall throughput
         * of the system over very slow networks.  By flushing
         * the buffer with every maximum size zlib rectangle, we
         * improve the pipelining usage of the server CPU, network,
         * and viewer CPU components.  Insuring that these components
         * are working in parallel actually improves the performance
         * seen by the user.
         * Since, zlib is most useful for slow networks, this flush
         * is appropriate for the desired behavior of the zlib encoding.
         */
        if (( cl->ublen > 0 ) &&
            ( linesToComp == maxLines )) {
            if (!rfbSendUpdateBuf(cl)) {

                return FALSE;
            }
        }

        /* Update remaining and incremental rectangle location. */
        linesRemaining -= linesToComp;
        partialRect.y += linesToComp;

    }

    return TRUE;

}

#endif

