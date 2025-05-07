/******************************************************************************/
/*                         Start of LZRW1.C                                   */
/******************************************************************************/
/*
THE LZRW1 ALGORITHM
===================
Author : Ross N. Williams.
Date   : 31-Mar-1991.

1. I typed the following code in from my paper "An Extremely Fast Data
Compression Algorithm", Data Compression Conference, Utah, 7-11 April,
1991. The  fact that this  code works indicates  that the code  in the
paper is OK.

2. This file has been copied into a test harness and works.

3. Some users running old C compilers may wish to insert blanks around
the "="  symbols of  assignments so  as to  avoid expressions  such as
"a=*b;" being interpreted as "a=a*b;"

4. This code is public domain.

5. Warning:  This code  is non-deterministic insofar  as it  may yield
different  compressed representations  of the  same file  on different
runs. (However, it will always decompress correctly to the original).

6. If you use this code in anger (e.g. in a product) drop me a note at
ross@spam.ua.oz.au and I will put you  on a mailing list which will be
invoked if anyone finds a bug in this code.

7.   The  internet   newsgroup  comp.compression   might  also   carry
information on this algorithm from time to time.
*/
/******************************************************************************/


#ifndef FF_FFCONFIG_HEADER
#include "config.h"
#else
#include FF_FFCONFIG_HEADER
#endif /* FF_FFCONFIG_HEADER */

#include FF_SYSHEAD_HEADER

#ifdef COMPRESSED_INPUT_STREAM

#define UBYTE unsigned char /* Unsigned     byte (1 byte )        */
#define UWORD unsigned int  /* Unsigned     word (2 bytes)        */
#define FLAG_BYTES    4     /* Number of bytes used by copy flag. */
#define FLAG_COMPRESS 0     /* Signals that compression occurred. */
#define FLAG_COPY     1     /* Signals that a copyover occurred.  */
#ifndef SSHORT
#define SSHORT signed short int
#endif /* SSHORT */

/* These types should always be 32 bits wide. These definitions should work
 * correctly on 32 bit systems. On 64 Bit systems or some platforms this may have to
 * be changed so as to have 32 bits wide length only.
 * (LL)P64: Windows. No change may be needed.
 * LP64   : Sun, SGI, Unix, Mac OS X - Tiger. Here these should be changed to int and
 *          unsigned int respectively
 */
#define ULONG unsigned long /* Unsigned longword (4 bytes) */
#ifndef SLONG
#define SLONG signed long /* Signed longword (4 bytes) */
#endif /* SLONG */

void lzrw1_decompress(UBYTE *p_src_first, ULONG src_len, UBYTE *p_dst_first, ULONG decLen, ULONG *p_dst_len, SSHORT *p_src_index, SLONG *p_dst_index, UWORD *lastControl, UWORD *lastControlBit )
/* Input  : Specify input block using p_src_first and src_len.          */
/* Input  : Point p_dst_first to the start of the output zone.          */
/* Input  : Point p_dst_len to a ULONG to receive the output length.    */
/* Input  : Input block and output zone must not overlap. User knows    */
/* Input  : upperbound on output block length from earlier compression. */
/* Input  : In any case, maximum expansion possible is eight times.     */
/* Output : Length of output block written to *p_dst_len.               */
/* Output : Output block in Mem[p_dst_first..p_dst_first+*p_dst_len-1]. */
/* Output : Writes only  in Mem[p_dst_first..p_dst_first+*p_dst_len-1]. */
{
	UWORD controlbits= *lastControlBit, control=*lastControl;

	register UBYTE *p_src = p_src_first+FLAG_BYTES;
	register UBYTE *p_dst = p_dst_first;
	register UBYTE *p_dst_post = p_dst+decLen;
	register UBYTE byteOne;

	register UWORD offset;
	register UBYTE *p;
	ULONG len;

	if((*p_dst_index == -1) || (decLen > (ULONG)*p_dst_index))
	{
		if( *p_dst_index > 0 )
			p_dst = p_dst_first + *p_dst_index;

		if (*p_src_first==FLAG_COPY)
		{
			p_src_first = p_src_first + FLAG_BYTES;
			len = src_len-FLAG_BYTES;

			while (len--)
				*p_dst_first++ = *p_src_first++;

			*p_dst_len = src_len-FLAG_BYTES;
			*p_dst_index = (SLONG)(*p_dst_len);
			return;
		}

		/* Reach to a point in the encoded buffer till where we have decode */
		if( *p_src_index > 0 )
			p_src = p_src_first + *p_src_index;

		while(p_dst_post > p_dst )
		{
		    byteOne = *p_src++;

			if (controlbits==0)
			{
				control=byteOne; control|=(*p_src++)<<8; controlbits=16;
				byteOne = *p_src++;
			}

			if (control&1)
			{
				offset=(byteOne&0xF0)<<4; byteOne&=0xF; /* real length is 3 larger than byteOne */
				offset+=*p_src++&0xFF; p=p_dst-offset;
				while (byteOne--) *p_dst++=*p++;
				*p_dst++=*p++;
				*p_dst++=*p++;
				byteOne =*p;
			}

			*p_dst++=byteOne;
			control>>=1; controlbits--;
		}


		*p_dst_len = (ULONG)(p_dst-p_dst_first);

		/* Till were we have reached in the encoded data */
		*p_src_index = (SSHORT)(p_src - p_src_first);
		/* Till were we have reached in the decoded data */
		*p_dst_index = (SLONG)*p_dst_len;
		/* store the last Control */
		*lastControl = control;
		*lastControlBit	= controlbits;
	}
	else
	{
		*p_dst_len = decLen;
		/* We had already decoded that into cache, so no need to decode again */
		return;
	}
}

#endif	/* COMPRESSED_INPUT_STREAM */

/******************************************************************************/
/*                          End of LZRW1.C                                    */
/******************************************************************************/

/*********************** R E V I S I O N   H I S T O R Y **********************
 *
 *     $Header: /home/archive/FontFusion/FontFusion/core/ldecode.c,v 1.7 2010/10/15 05:58:45 gaurav Exp $
 *
 *     $Log: ldecode.c,v $
 *     Revision 1.7  2010/10/15 05:58:45  gaurav
 *     Added a comment for SLONG/ULONG to keep them as 32 bits wide irrespective of 32/64 bit platform. Keeping 32 bit definition(default) on 64 bit will cause a crash with btc font.
 *     Corrected a typecast.
 *
 *     Revision 1.6  2009/07/14 14:34:23  ljoshi
 *     Fix for 32KB block sizes of compression.
 *
 *     Revision 1.5  2007/11/06 13:19:58  himanshu
 *     Adding support for variable include file name.
 *
 *     Revision 1.4  2007/05/22 18:09:45  sflynn
 *     Corrected VS 2005 compiler warnings.
 *
 *     Revision 1.3  2006/10/04 15:26:29  sflynn
 *     Modified to remove older LZMA decompression.
 *
 *     Revision 1.2  2006/09/29 16:54:38  sflynn
 *     Added code for adaptive decompression.
 *
 *     Revision 1.1  2006/08/29 15:55:36  sflynn
 *     Added new LZRW1 decompression.
 *
 *
 ******************************************************************************/
