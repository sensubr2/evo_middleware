/*****************************************************************************
*  Copyright (c) 1999-2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  Text Charset Handler
*  File Name           :  charset.c
*  Author              :  Steve Taylor
*  Originated          :  
*
*  Description         :  Contains functions to convert between HTML charsets
*                      :  (e.g. UTF-8 to UNICODE)
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.11  $$Author:   WilsonJ  $$Date:   May 31 2002 16:33:02  $
*
******************************************************************************/

#include <string.h> /* for strlen */

#include "brow_cfg.h"

#include "type.h"
#include "apitype.h"
#include "apigui.h" /* APIStrLen */
#include "apiofs.h"		/* #include'd for brow_lib.h */
#include "charset.h"
#include "brow_lib.h"
#include "htmltext.h"

/************************************************************************/
/* UTF-8 (multi-byte "friendly" encoded Unicode) to Unicode conversion: */
/************************************************************************/

#define ONE_OCTET_BASE			0x00	/* 0xxxxxxx */
#define ONE_OCTET_MASK			0x7F	/* x1111111 */
#define CONTINUING_OCTET_BASE	0x80	/* 10xxxxxx */
#define CONTINUING_OCTET_MASK	0x3F	/* 00111111 */
#define TWO_OCTET_BASE			0xC0	/* 110xxxxx */
#define TWO_OCTET_MASK			0x1F	/* 00011111 */
#define THREE_OCTET_BASE		0xE0	/* 1110xxxx */
#define THREE_OCTET_MASK		0x0F	/* 00001111 */

#define IS_UTF8_1ST_OF_1(x)	(( (x)&~ONE_OCTET_MASK  ) == ONE_OCTET_BASE)
#define IS_UTF8_1ST_OF_2(x)	(( (x)&~TWO_OCTET_MASK  ) == TWO_OCTET_BASE)
#define IS_UTF8_1ST_OF_3(x)	(( (x)&~THREE_OCTET_MASK) == THREE_OCTET_BASE)
#define IS_UTF8_2ND_THRU_6TH(x) \
					(( (x)&~CONTINUING_OCTET_MASK  ) == CONTINUING_OCTET_BASE)

static int utf8_to_ucs2_char(const UBYTE *utf8p, USHORT buflen, UBYTE *ucs2p);
static USHORT utf8_to_ucs2_buffer(const UBYTE *utf8p, USHORT utf8len, 
						int *parsed_cnt, int *invalid_cnt,
						USHORT *ucs2p, USHORT ucs2len);

static BYTE ucs2_to_utf8_char(const UBYTE *ucs2, UBYTE utf8[3]);
static USHORT ucs2_to_utf8_buffer(const UBYTE *ucs2, USHORT ucs2len, 
						          UBYTE *utf8, USHORT utf8len);

/****************************************************************************
		UTF-8 -> UCS-2
*****************************************************************************/

/*
 * utf8_to_ucs2_char
 *
 * Convert a utf8 multibyte character to ucs2
 *
 * inputs: pointer to utf8 character(s)
 *         length of utf8 buffer ("read" length limit)
 *         pointer to return ucs2 character
 *
 * outputs: number of bytes in the utf8 character
 *          -1 if not a valid utf8 character sequence
 *          -2 if the buffer is too short
 */
/* NB: Modified by SteveT to be machine byte-order independent (first byte = codepage, second byte = charcode) */
#ifdef BYTE_SWAP_UNICODE
#define SET_RETURN_VALUE(ushort, pbyte)    { *(pbyte+1) = ((ret & 0xFF00) >> 8); *pbyte = (ret & 0xFF); }
#else
#define SET_RETURN_VALUE(ushort, pbyte)    { *pbyte = ((ret & 0xFF00) >> 8); *(pbyte+1) = (ret & 0xFF); }
#endif
static int utf8_to_ucs2_char(const UBYTE *utf8p, USHORT buflen, UBYTE *ucs2p)
{
	UBYTE lead, cont1, cont2;
    int ret;

	/*
	 * Check for minimum buffer length
	 */
	if ((buflen < 1) || (utf8p == NULL)) 
    {
		return -2;
	}
	lead = (UBYTE) (*utf8p);

	/*
	 * Check for a one octet sequence
	 */
	if (IS_UTF8_1ST_OF_1(lead)) 
    {
		ret = lead & ONE_OCTET_MASK;
        SET_RETURN_VALUE(ret, ucs2p);
		return 1;
	}

	/*
	 * Check for a two octet sequence
	 */
	if (IS_UTF8_1ST_OF_2(*utf8p)) 
    {
		if (buflen < 2)
        {
			return -2;
        }
		cont1 = (UBYTE) *(utf8p+1);
		if (!IS_UTF8_2ND_THRU_6TH(cont1))
        {
			return -1;
        }
		ret =  (lead & TWO_OCTET_MASK) << 6;
		ret |= cont1 & CONTINUING_OCTET_MASK;
        SET_RETURN_VALUE(ret, ucs2p);
        return 2;
	}

	/*
	 * Check for a three octet sequence
	 */
	else if (IS_UTF8_1ST_OF_3(lead)) 
    {
		if (buflen < 3)
        {
			return -2;
        }
		cont1 = (UBYTE) *(utf8p+1);
		cont2 = (UBYTE) *(utf8p+2);
		if (   (!IS_UTF8_2ND_THRU_6TH(cont1))
			|| (!IS_UTF8_2ND_THRU_6TH(cont2)))
        {
			return -1;
        }
		ret =  (lead & THREE_OCTET_MASK) << 12;
		ret |= (cont1 & CONTINUING_OCTET_MASK) << 6;
		ret |= cont2 & CONTINUING_OCTET_MASK;
        SET_RETURN_VALUE(ret, ucs2p);
		return 3;
	}
	else 
    { /* not a valid utf8/ucs2 character */
		return -1;
	}
}

/*
 * utf8_to_ucs2_buffer
 *
 * Convert a utf8 multibyte character string and place in a ucs2 buffer
 *
 * inputs: pointer to utf8 character(s)
 *         length of utf8 buffer ("read" length limit)
 *         pointer to return ucs2 buffer
 *         length of ucs2 buffer ("write" length limit)
 *         pointer to return count of invalid bytes
 *
 * outputs: returns number of bytes "read" from the utf8 string
 *          sets *invalid_cnt to # of invalid utf8 characters "read"
 */
static USHORT utf8_to_ucs2_buffer(const UBYTE *utf8p, USHORT utf8len, 
						int *parsed_cnt, int *invalid_cnt,
						USHORT *ucs2p, USHORT ucs2len)
{
	USHORT read_len, write_len;
	int char_len;
    UBYTE *ubp;

	/*
	 * Init the return values
	 */
	*parsed_cnt = 0;
	*invalid_cnt = 0;

	/*
	 * Check for minimum buffer lengths
	 */
	if ((utf8len < 1) || (utf8p == NULL)
		|| (ucs2len < 1) || (ucs2p == NULL)) 
    {
		return 0;
	}

	/*
	 * Do the conversion
	 */
	for (read_len=0,write_len=0;
		    (read_len<utf8len) && (write_len<ucs2len);
			read_len +=(USHORT)char_len)
	{
		char_len = utf8_to_ucs2_char((const UBYTE *)(utf8p+read_len), (USHORT)(utf8len-read_len), 
														(UBYTE*)(ucs2p+write_len));
		if (char_len == -1) 
        { /* invalid character */
			*invalid_cnt += 1;
			char_len = 1; /* try to resynchronize */
			/* JamesW - assign O/P in NDS byte code order (code page, char) so that "invalid" characters atleast
               have a chance of being processed correctly.
               Assume that this "invalid" char is in fact a valid character in normal ANSI.... this problem 
               arrises with character references such as &aacute; are held in the HTML. This will be converted 
               to character 0xE1 before the UTF8-UCS2 conversion. The char 0xE1 looks like the prefix for a 3
               byte UTF8 character.... */            
            /*
            *(ucs2p+write_len) = *(utf8p+read_len);
            */
            ubp = (UBYTE *)(ucs2p + write_len);
            ubp[0] = 0;  
            ubp[1] = *(utf8p+read_len);
		}
		else if (char_len == -2) 
        { /* buffer too short for last char */
			/* return with what we have so far */
			break;
		}
		/*
		 * Note we converted one
		 */
		*parsed_cnt += char_len;
		write_len += 1;
	}
	return write_len;
}

STATUS ConvertUTF8ToUCS2(UBYTE *pStringIn, UBYTE *pStringOut, USHORT usStringOutLen, BOOLEAN bRightToLeftText)
{
	USHORT num_ucs2_chars;
	int parse_cnt, inval_cnt;
	UBYTE *ucs2_chars = pStringOut;
	UBYTE *utf8p = pStringIn;
	STATUS status = OK;

    /* 
	 * Do the conversion
	 */
    ucs2_chars[0] = DVB_UNICODE_PRE; /* add the DVB UNICODE prefix */
    ++ucs2_chars;

	num_ucs2_chars = utf8_to_ucs2_buffer(utf8p, (USHORT)strlen((char*)utf8p), 
								&parse_cnt, &inval_cnt, (USHORT*)ucs2_chars, usStringOutLen);
	ucs2_chars[2*num_ucs2_chars] = 0; /* null terminator */
	ucs2_chars[(2*num_ucs2_chars)+1] = 0; /* null terminator */

	/*
	 * return the result
	 */
	if (num_ucs2_chars > 0)
    {
		status = OK;
    }
	else
    {
		status = ERROR;
    }
	return (status);
}

/****************************************************************************
		UCS-2 -> UTF-8
*****************************************************************************/

/*
 * ucs2_to_utf8_char
 *
 * Convert a ucs2 2 byte character to a utf8 variable length 'character'
 *
 * inputs: pointer to ucs2 character
 *         pointer to return utf8 bytes
 *
 * outputs: number of bytes in the utf8 "string" or (-1) on error
 */
static BYTE ucs2_to_utf8_char(const UBYTE *ucs2, UBYTE utf8[3])
{
    BYTE ret = -1;
	USHORT ucs2_char;
	UBYTE  ub;
	
	if ((ucs2 != NULL) && (utf8 != NULL))
    {
		/* Initialise the utf8 'character' */
		utf8[0] = '\0';
		utf8[1] = '\0';
		utf8[2] = '\0';
		/* get the UCS2 character as a short */
		ucs2_char = ucs2[0];	/* code page */
		ucs2_char <<= 8;
		ucs2_char |= ucs2[1];	/* character */
		if (ucs2_char <= 0x7F)
		{
			/* 7 bit character, put straight into output buffer */
			utf8[0] = (UBYTE)(ucs2_char & ONE_OCTET_MASK);
            ret = 1;
		}
		else if ((ucs2_char >= 0x80) && (ucs2_char <= 0x7FF))
		{
			/* 2 octet UTF-8 sequence */
			utf8[0] = TWO_OCTET_BASE;		/* bits 7,6,5 */
			ub = (ucs2[0]&0x07);			/* get LS 3 bits of 1st byte */
			ub = ub << 2;					/* shift into bits 4,3,2 */
			utf8[0] |= (TWO_OCTET_MASK & ub);
			ub = ucs2[1] & 0xC0;			/* get MS 2 bits of 2nd byte */
			ub = ub >> 6;					/* shift into bits 1,0 */
			utf8[0] |= ub;

			utf8[1] = CONTINUING_OCTET_BASE;
			utf8[1] |= (ucs2[1] & CONTINUING_OCTET_MASK);	/* get LS 6 bits of 2nd byte */
            ret = 2;
		}
		else /* if ((ucs2_char >= 0x800) && (ucs2_char <= 0xFFFF)) Always true */
		{
			/* 3 octet UTF-8 sequence */
			utf8[0] = THREE_OCTET_BASE;		/* bits 7,6,5,4 */
			ub = (ucs2[0] & 0xF0);			/* get MS 4 bits of 1st byte */
			ub = ub >> 4;					/* shift into LS 4 bits (3,2,1,0) */
			utf8[0] |= ub;
			
			utf8[1] = CONTINUING_OCTET_BASE;
			ub = (ucs2[0] & 0x0F);			/* get LS 4 bits of 1st byte */
			ub = ub << 2;					/* shift into bits 5,4,3,2 */
			utf8[1] |= ub;
			ub = ucs2[1] & 0xC0;			/* get MS 2 bits of 2nd byte */
			ub = ub >> 6;					/* shift into bits 1,0 */
			utf8[1] |= ub;

			utf8[2] = CONTINUING_OCTET_BASE;
			ub = (ucs2[1] & CONTINUING_OCTET_MASK);  /* get LS 6 bits of 2nd byte */
			utf8[2] |= ub;
            ret = 3;
		}
	}
	else
	{
		/* NULL ptr supplied */
		ret = -1;
	}
	return ret;
}

/*
 * ucs2_to_utf8_buffer
 *
 * Convert a ucs2 buffer into a utf8 buffer
 *
 * inputs: pointer to ucs2 character(s)
 *         length of ucs2 buffer ("read" length limit)
 *         pointer to return utf8 buffer length
 *         length of utf8 buffer ("write" length limit)
 *
 * outputs: returns number of bytes "written" to the utf8 buffer
 */
static USHORT ucs2_to_utf8_buffer(const UBYTE *ucs2, USHORT ucs2len, 
								  UBYTE *utf8, USHORT utf8len)
{
	USHORT  read_len = 0;
    USHORT  write_len = 0;
	BYTE    utf8_char_len;
    UBYTE   temp_utf8[3];
    UBYTE   i;

	/*
	 * Check for minimum buffer lengths
	 */
	if ((utf8len < 3) || (utf8 == NULL)
		|| (ucs2len < 1) || (ucs2 == NULL)) 
    {
		return 0;
	}

	/*
	 * Do the conversion
	 */
	for (read_len=0,write_len=0;
		    (read_len<ucs2len) && (write_len<utf8len);
			read_len +=(USHORT)2)
	{
		utf8_char_len = ucs2_to_utf8_char((const UBYTE *)(ucs2+read_len), temp_utf8);
		if (utf8_char_len == -1)
        { 
            /* error */
            write_len = 0;
			break;
		}
        if ((write_len + utf8_char_len) < utf8len)
        {
            /* Add the utf8 'char' to the end of the utf8 string */
            for (i=0; i < utf8_char_len; i++)
            {
                utf8[write_len++] = temp_utf8[i];
            }
        }
	}
	return write_len;
}

STATUS ConvertUCS2ToUTF8(UBYTE *pStringIn, UBYTE *pStringOut, USHORT usStringOutLen, BOOLEAN bRightToLeftText)
{
	USHORT num_utf8_chars;
	UBYTE *ucs2p = pStringIn;
	UBYTE *utf8p = pStringOut;
	STATUS status = OK;
	USHORT	ucs2_len=0;
	
	if ((pStringIn != NULL) && (pStringOut != NULL))
	{
		/* 
		 * Do the conversion
		 */
		if ((ucs2p[0] != CHARSET_UNICODE) && (GetCurrentCharset() == CHARSET_UNICODE))
        {
            /* Have been supplied with a UNICODE string without the DVB prefix */
            while ((ucs2p[0] != '\0') || (ucs2p[1] != '\0'))
		    {
			    ucs2_len+=2;
			    ucs2p += 2;
		    }
            ucs2p = pStringIn;  /* reset ptr as manipulated above */
            status = OK;
        }
        else
        {
            status = APIStrLen (ucs2p, &ucs2_len);
            if (ucs2p[0] == CHARSET_UNICODE)
            {
                ucs2_len -= 3;  /* DVB prefix + 2 NULL terminators */
            }
            ucs2p++;    /* JCW 31/5/02 : skip the DVB prefix */
        }
		if (status == OK)
		{
			num_utf8_chars = ucs2_to_utf8_buffer(ucs2p, ucs2_len, 
										         utf8p, usStringOutLen);
			utf8p[num_utf8_chars] = '\0'; /* null terminator */

			/*
			 * return the result
			 */
			if (num_utf8_chars > 0)
			{
				status = OK;
			}
			else
			{
				status = ERROR;
			}
		}
	}
	else
    {
		status = ERROR;
    }
	return (status);
}
