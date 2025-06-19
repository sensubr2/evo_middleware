/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Java Platform
*  Task/Module Name    :  Utilities : Base64 routines
*  File Name           :  Base64.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   Couls  $$Date:   28 Mar 2002 16:05:26  $
*
******************************************************************************/

package com.nds.core.util;

/**
 * This class provides useful static routines for accessing base64 encoded data.
 * Based upon base64 encoding as specified in RFC2045 "Multipurpose Internet Mail Extensions (MIME)
 * Part One: Format of Internet Message Bodies.
 *
 */

public final 
class Base64
{

	/**
	 * Decode alphabet for Base64 
	 */
	private final static byte[] decodeTable	=	{	-1, -1, -1, 62, -1, -1, -1, 63, /* 28 .. 2F */
													52, 53, 54, 55, 56, 57, 58, 59, /* 30 .. 37 */
													60, 61, -1, -1, -1, -1, -1, -1, /* 38 .. 3F */
													-1,  0,  1,  2,  3,  4,  5,  6, /* 40 .. 47 */
													 7,  8,  9, 10, 11, 12, 13, 14, /* 48 .. 4F */
													15, 16, 17, 18, 19, 20, 21, 22, /* 50 .. 57 */
													23, 24, 25, -1, -1, -1, -1, -1, /* 58 .. 5F */
													-1, 26, 27, 28, 29, 30, 31, 32, /* 60 .. 67 */
													33, 34, 35, 36, 37, 38, 39, 40, /* 68 .. 6F */
													41, 42, 43, 44, 45, 46, 47, 48, /* 70 .. 77 */
													49, 50, 51, -1, -1, -1, -1, -1 }; /* 78 .. 7F */


	/**
	 * Decode an array of bytes which contain base64 data and return the original
	 * data as a byte[] array.
	 *
	 * @param	input		Source byte array.
	 * @param	length		Number of bytes in the source data to process.
	 *
	 * @return	A new byte array containing the original un-encoded data or 'null'
	 *			if the output buffer couldn't be created.
	 */
	public final static
	byte[] decode( byte[] input, int length )
	{
		int	 i = 0;							/* Input byte loop counter */
		int  ptr = 0;						/* Output byte array index pointer */
		byte op = 0;						/* buffer for output byte being formed */
		int  opb = 0;						/* Number of bits valid in the output byte buffer */
		int	 outputSize = (length * 3 ) / 4;/* The size of the output data */
		int extraDecodeBytesLength = 0;
		if ( ( ( outputSize * 4 ) / 3 ) < length )	/* Make space for remaining byte not fully encoded */
		{
			outputSize+=1;
		}

		byte[] rc = new byte[ outputSize ];	/* Output storage byte array */

		if ( rc != null )
		{
			for ( i = 0; i < length; i++ )
			{
				final byte index = input[i];			
				if ( ( index >= 40 ) && ( index < 128 ) )
				{
					final byte decodeVal = decodeTable[ index - 40 ];

					if ( decodeVal >= 0 )		/* An invalid bytes are ignored */
					{
						switch( opb )
						{
						case 0:		/* No bits valid in output buffer, keep all 6 */
							op = (byte)(decodeVal << 2);
							opb = 6;
							break;
						case 2:		/* 2 bits valid in output buffer, use all 6 new bits to form output byte */
							rc[ ptr++ ] = (byte)(op | decodeVal);
							op = 0;
							opb = 0;
							break;
						case 4:		/* 4 bits valid in output buffer, use 4 MSB's of input to generate output byte, keep last 2 bits */
							rc[ ptr++ ] = (byte)(op | (decodeVal>>2) );
							op = (byte)( (decodeVal & 0x03) << 6 );
							opb = 2;
							break;
						case 6:		/* 6 bits valid in output buffer, use 2 MSB's of input to generate output byte, keep remaining 4 bits */
							rc[ ptr++ ] = (byte)(op | (decodeVal>>4) );
							op = (byte)( (decodeVal & 0x0F) << 4 );
							opb = 4;
							break;
						default:
							break;
						}	
					}
/********base64***decode*****starts********/
					else
					{
						extraDecodeBytesLength++;
					}

/********base64***decode******ends********/
				}
			}

			/* Finish any remaining partial byte by appending 0's from LSB */

			switch( opb )
			{
			case 0:			/* No outstanding bits of data */
				break;
			case 2:			/* Need 6 Zero-bits to finish */
				rc[ ptr++ ] = (byte)( op << 6 );
				break;
			case 4:
				rc[ ptr++ ] = (byte)( op << 4 );
				break;
			case 6:
				rc[ ptr++ ] = (byte)( op << 2 );
				break;
			default:
				break;
			}

		}
/********base64***decode*****starts********/
		if(extraDecodeBytesLength!=0){
			final byte[] newRC = new byte[outputSize-extraDecodeBytesLength]; 
			System.arraycopy(rc, 0, newRC, 0, newRC.length);
			rc = newRC;
		}
/********base64***decode******ends********/
		return rc;
	}

	/**
	 * Decode an array of bytes which contain base64 data and return the original
	 * data as a byte[] array.
	 *
	 * @param	input		Source byte array pointer.
	 *
	 * @return	A new byte array containing the original un-encoded data or 'null'
	 *			if the output buffer couldn't be created.
	 */
	public final static
	byte[] decode( byte[] input )
	{
		return decode( input, input.length );
	}
/********base64***decode*****starts********/
/* 
        Base64 stuff. This section conatins code by Christian d'Heureuse that is
       licended under the GPL. Used by permission:
 
        From: Christian d'Heureuse <chdh@inventec.ch>
        To: Patrick LeBoutillier <patrick.leboutillier@gmail.com>
        Date: Aug 11, 2005 4:45 AM
        Subject: Re: Base64Coder
 
       > I was wondering if you can grant me permission to include your
        > code in my project.
 
        Yes, I grant you permission to include the Base64Coder class in your
        project.
 
        *
        * A Base64 Encoder/Decoder.
        *
        * This class is used to encode and decode data in Base64 format
        * as described in RFC 1521.
        *
        * <p>
        * Copyright 2003: Christian d'Heureuse, Inventec Informatik AG, Switzerland.<br>
        * License: This is "Open Source" software and released under the <a href="http://www.gnu.org/licenses/lgpl.html" target="_top">GNU/LGPL</a> license.
        * It is provided "as is" without warranty of any kind. Please contact the author for other licensing arrangements.<br>
        * Home page: <a href="http://www.source-code.biz" target="_top">www.source-code.biz</a><br>
        *
        * <p>
        * Version history:<br>
        * 2003-07-22 Christian d'Heureuse (chdh): Module created.<br>
        * 2005-08-11 chdh: Lincense changed from GPL to LGPL.
        *
    */
	
	// Mapping table from 6-bit nibbles to Base64 characters.
	private static char[] map1 = new char[64];
	static {
		int i = 0;
		for (char c = 'A'; c <= 'Z'; c++) {
			map1[i++] = c;
		}
		for (char c = 'a'; c <= 'z'; c++) {
			map1[i++] = c;
		}
		for (char c = '0'; c <= '9'; c++) {
			map1[i++] = c;
		}
		map1[i++] = '+';
		map1[i++] = '/';
	}

	/**
	 * Encode an array of bytes which contain base64 data and return the result as a string.
	 *
	 * @param	input		Source byte array.
	 *
	 * @return
	 *        A string containg the encoded byte array.
	 *        Null if encoding fails.
	 */
	public static String encode (byte[] in) {
	   return new String(encode(in,in.length)); }

	private static char[] encode (byte[] in, int iLen) {
		final int oDataLen = (iLen*4+2)/3;       // output length without padding
		final int oLen = ((iLen+2)/3)*4;         // output length including padding
	   char[] out = new char[oLen];
	   int ip = 0;
	   int op = 0;
	   while (ip < iLen) {
		   final int i0 = in[ip++] & 0xff;
		   final int i1 = ip < iLen ? in[ip++] & 0xff : 0;
		   final int i2 = ip < iLen ? in[ip++] & 0xff : 0;
		   final int o0 = i0 >>> 2;
		   final int o1 = ((i0 &   3) << 4) | (i1 >>> 4);
		   final int o2 = ((i1 & 0xf) << 2) | (i2 >>> 6);
		   final int o3 = i2 & 0x3F;
	      out[op++] = map1[o0];
	      out[op++] = map1[o1];
	      out[op] = op < oDataLen ? map1[o2] : '='; op++;
	      out[op] = op < oDataLen ? map1[o3] : '='; op++; 
	   }
	   return out; 
    }
/********base64***decode******ends********/
}
