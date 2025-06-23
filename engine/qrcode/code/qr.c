#ifdef USE_ASSERTS
#include <assert.h>
#endif
#if defined(DEBUG2) || defined(DEBUG)
#include <stdio.h>
#include <wchar.h>
#include <locale.h>
#endif

#include <string.h>

#include "qr.h"
#include "qrenum.h"
#include "qrfifo.h"
#include "qrblocks.h"
#include "qrencode.h"
#include "qrshuffle.h"
#include "qrgaloisfield.h"
#include "qrmatrix.h"
#include "qrlog.h"

/*
 * #######  #######  ######   #######
 *    #     #     #  #     #  #     #
 *    #     #     #  #     #  #     #
 *    #     #     #  #     #  #     #
 *    #     #     #  #     #  #     #
 *    #     #     #  #     #  #     #
 *    #     #######  ######   #######
 *
 * Here's the list of things that can be improved from the current design (from
 * most to least important changes):
 *
 * - More effective FIFO. Adding 8 bits now shifts the entire buffer 8 times
 *   by 1 bit. It really should be vice versa, 1 time by 8 bits.
 * - More effective bitstream optimizations; see qrEncode.c for more details
 * - Range checking for the main buffer; right now I assume it is big enough
 *   to hold the code as big as min(hint2ver(hint),QRMAX). No range checking
 *   is in place so too small buffer WILL cause core dump
 */
static int reverse(int srcLen, unsigned char *buf) { /*{{{*/
    int         index;
    unsigned char    temp; /* allow gcc to optimize store/load */

    for (index = 0; index < (srcLen >> 1); index++) {
        temp = buf[index];
        buf[index] = buf[srcLen-index-1];
        buf[srcLen-index-1] = temp;
    }

    return srcLen;
} /*}}}*/
static hint_t detectEcc(hint_t hint, int bytes) { /*{{{*/
    /*
     * Arguments:
     *  - hint
     *      ver         - version
     *      ecc         - user-supplied ECC
     *      useEcc      - use user input?
     *      strictEcc   - use only version supplied?
     *  - bytes   - encoded data length (padded to the whole byte)
     * Return:  maximum possible ECC for this version
     */
    static const char eccOrder[] = { eccL, eccM, eccQ, eccH };
    int     min,max;
    hint_t  value;

    /*
     * calculate start index; we have to use index instead of actual value
     * because, unlike version, ECC codes aren't sequentual
     */
    for (min = 0, max = 4; hint.useEcc && (min < max) ; min++) {
         if (eccOrder[min] == hint.ecc) {
             break;
         }
    }
    /*
     * limit search to just one ECC variation if both 'useEcc' & 'strictEcc'
     * (this could be the case anyway, if hint.ecc == eccH)
     */
    if (hint.useEcc && hint.strictEcc) {
        max = min + 1;
    }
#ifdef USE_ASSERTS
    assert(min < max);
#endif
    for (value.valid = 0; min < max; min++) {
        if (bytes <= qrTotalSize((hint.ecc = eccOrder[min],hint), 0)) {
            value = hint;
            value.valid = 1;
        }
    }
    QR_LOG_INFO(("return : %d",value));
    return value;
} /*}}}*/
static hint_t detectVer(hint_t hint, const char *url, int srcLen, int bufLen, unsigned char *buf) { /*{{{*/
    /*
     * For this function buffer must already be transformed as follows:
     * 1. Base32 encoded
     * 2. Reversed
     * 3. srcLen is adjusted to reflect Base32-expanded size
     */
    int     bytes, min = 0, max = QRMAX;
    hint_t  eccHint; /* save the orig as detectEcc modifies ECC */
    int defaultEcc;

    hint.dry = 1;
    if (hint.useVer) {
        min = hint.ver;
        if(min == 0) /* If the version set is 0 from the caller read the client configuration */
        {
            min = CLIENT_GetDefaultQRVerValue();
        }
        if (hint.strictVer) {
            max = min+1;
        }
    }
    /* Check the ECC value if not set by the caller get he deafult one set in the client config */
    if(!hint.useEcc){
        CLIENT_GetDefaultQrEccValue(&defaultEcc);
        hint.ecc = defaultEcc;
    }
    for (bytes=-1; min<max; min++) {
        if ((bytes==-1)||(min==9)||(min==26)) {
#ifdef DEBUG_DETECT
            bytes = srcLen;
#else
            bytes = qrEncode((hint.ver=min,hint), url, srcLen, bufLen, buf);
#endif
            QR_LOG_INFO(("Constructed bitstream: %d [%d]",min,bytes));
        }
        eccHint = detectEcc((eccHint = hint, eccHint.ver = min, eccHint),bytes);
        if (eccHint.valid) {
            break;
        }
    }
    QR_LOG_FN_EXIT(("return "));

    return eccHint;
} /*}}}*/
static int qrEncodeB32(int srcLen, int bufLen, unsigned char *buf) { /*{{{*/
    /*
     * b32magic is a number of 1-bit word pads / 8-bit word pads for a given
     * string length (expressed as a function of a strlen MOD 5).
     * So for string 'x' (strlen == 1) this will be two one-bit and six
     * eight-bit pads.
     */
    static const char b32magic[] = { 0x00, 0x26, 0x44, 0x13, 0x31 };
    int                 index,temp;

    /*
     * speed hack; don't load bytes as eight-bit values, just store as a whole
     * and set the bit counter; start from the tail of the source buffer to
     * make sure that I don't overrun that tail as I progress
     */
    for (index = 0; index < srcLen; index++) {
        bfrSetOctet(index, buf[srcLen-index-1], bufLen, buf);
    }
    bfrSetSize(srcLen << 3, bufLen, buf); /* set size in bits, not bytes */

    /*
     * Pad bit buffer to the even number of 5bit words; use zeros per RFC 4648
     * Also, save b32magic value in 'index'; this will be used as a EOL
     * ('=' or '8') counter after the translation is complete
     */
    bfrStore((index = b32magic[srcLen % 5]) >> 4, 0, bufLen, buf);

    /* perform 5/8 translation and redefine the srcLen */
    for (srcLen = 0; (temp = bfrLoad(5, bufLen, buf)) != -1; srcLen++) {
#ifdef RFC4648
        buf[srcLen] = (temp < 26 ? temp + 65 : temp + 24);
#else
        buf[srcLen] = (temp < 10 ? temp + 48 : temp + 55);
#endif
    }
#ifdef USE_ASSERTS
    assert(bfrGetSize(bufLen,buf) == 0);
#endif

    /* pad the result with the 'W's (or '=' for RFC compliance) */
    for (index &= 0xf; index > 0; index--) {
#ifdef RFC4648
        buf[srcLen++] = '=';
#else
        buf[srcLen++] = 'W';
#endif
    }

    /* 'buf' is filled with the Base32 encoded data; return srcLen */
    index = reverse(srcLen, buf);
    QR_LOG_FN_EXIT(("return : %d",index));
    return index;
} /*}}}*/

hint_t QR(hint_t hint, const char *url, int srcLen, int bufLen, unsigned char *buf) { /*{{{*/
    hint_t      ver;
    int         index;
    QR_LOG_FN_ENTRY(("entry"));

    if(srcLen > MAX_QR_CODE_SRC_SIZE){
        QR_LOG_INFO(("QR:srcLen is greater than max QR src size[%d>%d]",srcLen,MAX_QR_CODE_SRC_SIZE));
        return(ver.valid = 0, ver);
    }
#ifdef QR_CODE_BASE_32_ENCODE_SUPPORT
    srcLen=qrEncodeB32(srcLen,bufLen,buf); /* srcLen gets the encoded length */
#endif /* QR_CODE_BASE_32_ENCODE_SUPPORT */

#ifdef DEBUG_DETECT
    buf[srcLen] = '\0';
    QR_LOG_INFO(("Source data: [%s][%s]",url, buf));
#endif

    /* select required QR Code size (version) needed */
    if (!(ver=detectVer(hint, url, srcLen, bufLen, buf)).valid) {
        return ver; /* data doesn't fit, return an error */
    }

    /* make the actual bitstream; this will destroy the original */
    if ((ver.dry=0, index=qrEncode(ver, url, srcLen, bufLen, buf)) == -1) {
        return (ver.valid = 0, ver);
    }

    QR_LOG_INFO(("Encoded: %d bytes = %d",index));
    /*
     * pad data with 0xec/0x11 to the full capacity; standard does not say
     * explicitly which one to start with, so I assume it does not matter
     */
    for (; index<qrTotalSize(ver,0); index++) {
        bfrStore(8, (index & 1) ? 0x11 : 0xec, bufLen, buf);
    }
    QR_LOG_INFO(("bytes = %d",index));

#ifdef DEBUG_DETECT
    bfrDump(bufLen, buf);
#endif
    /*
     * Transfer bit buffer back to the main buffer; it this point it's rounded
     * to 8 bit boundary; also, it must fit to the buffer as the buffer must
     * be big enough to hold data+ECC+markup
     */
    for (srcLen = 0; srcLen < index; srcLen++) {
        buf[srcLen] = bfrLoad(8, bufLen, buf);
/*      API_QRCODE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "QR", "buf 02X", buf[srcLen]));*/
    }

#ifdef USE_ASSERTS
    assert(bfrGetSize(bufLen,buf) == 0);
#endif
    /*
     * don't reverse yet; adding ECC is simplier with sequential data
     */
    qrEncodeEcc(ver,bufLen,buf);
    qrShuffle(ver,buf); /* shuffle data */

    srcLen = qrTotalSize(ver,1);

    if(srcLen > bufLen){
        QR_LOG_INFO(("QR:srcLen is greater than buflen[%d>%d]",srcLen,bufLen));
        return(ver.valid = 0, ver);
    }
    /* transfer to bit-buffer */
    for (index = 0; index < srcLen; index++) {
        bfrSetOctet(index, buf[srcLen-index-1], bufLen, buf);
    }
    bfrSetSize(srcLen << 3, bufLen, buf);

    /* place data+ECC pixels */
    qrSequence(ver, bufLen, buf);

    /* XOR the matrix and update markup with a new XOR mask info */
    ver=qrXor(ver, buf);
    QR_LOG_FN_EXIT(("exit"));
    return (ver.valid = 1,ver);
} /*}}}*/
