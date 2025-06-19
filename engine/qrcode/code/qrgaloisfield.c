/* $Id: qrGaloisField.c 49889 2013-08-15 23:06:25Z mhuynh $ */
#include "qrgaloisfield.h"
#include "qrblocks.h"
#include "qrfifo.h"

/* This include file should always stay last in the list of include files */


#define GF_BITS     8
#define GF_SIZE     (1<<GF_BITS)
#define PRIMITIVE   0x11d

static void initGF(unsigned char *alphaGF) { /* {{{ */
    int a,b;

    for(b=0, a=1; b < GF_SIZE; b++) {
        alphaGF[b] = a;
        a <<= 1;
        a ^= (a & GF_SIZE ? PRIMITIVE : 0);
    }
} /* }}} */
static unsigned char powerGF(unsigned char *alphaGF, unsigned char a) { /* {{{ */
    /*
     * this been a table lookup but it was traded to save a few bytes
     * of a buffer (256 - function size); idk if it worth the trouble
     */
    int b;

    if (a == 0) {
        return a;
    }
    for (b = 0; b < GF_SIZE; b++) {
        if (alphaGF[b] == a) {
            break;
        }
    }
    return b;
} /* }}} */
static unsigned char addGF(unsigned char a, unsigned char b) { /* {{{ */
    return a ^ b;
} /* }}} */
static int mulGF(unsigned char *alphaGF, unsigned char a, unsigned char b) { /* {{{ */
    if (!(a&&b)) return 0; /* anything times zero (AF0) is zero */
    return alphaGF[(powerGF(alphaGF,a)+powerGF(alphaGF,b)) % (GF_SIZE-1)];
    /* yes, GF_SIZE-1 */
} /* }}} */
static void genGF(unsigned char *alphaGF, unsigned char power, unsigned char *poly) { /* {{{ */
    int i,a;

    for (a=0; a<power; a++) {
        poly[a] = alphaGF[0];
    }
    for (a=1; a<power; a++) { /* black magic here */
        for (i=a; i>0; i--) {
            poly[i] = addGF(poly[i-1], mulGF(alphaGF, poly[i], alphaGF[a]));
        }
        poly[0] = mulGF(alphaGF, poly[0], alphaGF[a]);
    }
} /* }}} */
static void qrReedSolomon(int power, int len, unsigned char *srcBuf, unsigned char *dstBuf, unsigned char *alphaGF) { /* {{{ */
    /*
     * power:   ECC poly power; also the number of bytes to generate
     * len:     Number of input bytes in the buffer (src)
     * src:     Source data
     * dst:     Where to put the result
     * alphaGF: processing buffer, must hold GF_SIZE + 128 bytes
     *          (actually, 256 + 68 is technically enough by the QR spec)
     */
    int    i,j;
    unsigned char    s,*poly;

    poly = alphaGF + GF_SIZE;

    initGF(alphaGF); /* init Galois field alphaGF */
    genGF(alphaGF, power, poly); /* init polynominal coefficents */

    for (i=0; i<power; i++) {
        dstBuf[i]=0; /* zero out registers */
    }
    for (i=0; i<len; i++) {  /* stage A: passing message, making regs */
        s = addGF(srcBuf[i], dstBuf[power-1]);
        for (j=power-1; j>0; j--) {
            dstBuf[j]=addGF(dstBuf[j-1],mulGF(alphaGF, s, poly[j]));
        }
        dstBuf[0]=mulGF(alphaGF, s, poly[0]);
    }
    for (i=0; i<(power/2); i++) { /* stage B: (collapsed) reverse registers */
        s=dstBuf[i];
        dstBuf[i]=dstBuf[power-i-1];
        dstBuf[power-i-1]=s;
    }
} /* }}} */
int qrEncodeEcc(hint_t ver, int bufLen, unsigned char *buf) { /*{{{*/
    unsigned char    *gfBuf, *dst;
    int         i,power,block; /* power is ECC size; block is a block size */

    gfBuf = bfrGetBfr(bufLen, buf);
    power = qrShortSize(ver,1)-qrShortSize(ver,0);

    dst = buf + qrTotalSize(ver,0);

    /* 'short' blocks */
    for (i=0,block=qrShortSize(ver,0); i<qrShortBlocks(ver); i++) {
        qrReedSolomon(power,block,buf,dst,gfBuf);
        buf += block;
        dst += power;
    }
    /* 'long' blocks */
    for (i=0,block=qrLongSize(ver,0); i<qrLongBlocks(ver); i++) {
        qrReedSolomon(power,block,buf,dst,gfBuf);
        buf += block;
        dst += power;
    }

    return qrTotalSize(ver,1);
} /*}}}*/
