/*****************************************************************************
*  Copyright (c) 1997-2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  HTML text handler
*  File Name           :  htmltext.c
*  Author              :  Steve Taylor
*  Originated          :  Peter Rogers
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.88.1.0  $$Author:   sujayb  $$Date:   Feb 09 2007 10:33:56  $
*
******************************************************************************/

#include <string.h> /* for strcmp */

#include "brow_cfg.h"

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"
#include "apigui.h"
#include "apigui32.h"
#include "apiofs.h"		/* #include'd for brow_lib.h */
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"

#include "jsapi.h"

#include "brow_lib.h"

#include "frame.h"
#include "browser.h"
#include "link.h"
#include "htmltag.h"
#include "css.h"
#include "actobj.h"
#ifdef FORMS_INCLUDED
#include "form.h"
#endif
#include "table.h"
#include "htmltext.h"
#include "fontman.h"
#include "charset.h"

static UBYTE f_CurrentCharset = CHARSET_ANSI;

static UBYTE preProcessedText[(MAX_CHARS_LINE * 2)+2];
static UBYTE postProcessedText[(MAX_CHARS_LINE * 2)+2];

/*****************************************************************************
*
* Function Name :   BrowserDrawText
* Description   :   Split string into objects, with width calculated here
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
void BrowserDrawText(UBYTE *text_string)
{
    static UBYTE line_buf[(MAX_CHARS_LINE * 2)+2]; /* to allow for unicode string */
    STATUS status;
    FONT_FORMAT_TRUECOLOUR *pff;
    OSDOBJFORMAT_TRUECOLOUR *pof;
#ifdef REPORT_WARNINGS
	USHORT text_length = 0;
#endif
    USHORT width;
	USHORT spare_width;
    BOOLEAN chars_left;
    OSDOBJSTRINGFONT_TRUECOLOUR_C str_obj = { OSDOBJ_TYPE_STRING_FONT_TRUECOLOUR };
    TAG tag;
    UBYTE *pAllocPreProcessedText=NULL;
    UBYTE *pAllocPostProcessedText=NULL;
	BROWSER_MODIFY_TEXT_BUFFER_FN PostModifyTextBufferFn = NULL;
	BROWSER_MODIFY_TEXT_BUFFER_FN PreModifyTextBufferFn = NULL;
	BOOLEAN bUnicodeText=FALSE;
    UBYTE wordwrap_flags;

    UBYTE *ptext = text_string;
	UBYTE *pline_buf = line_buf;

    if(!*ptext || !g_bInBody)
    {
#ifdef REPORT_WARNINGS
		/* CQ8287 WG : Ensure we only display up to the maximum number of characters
		   per line for the text fragment in this warning. The complete text fragment
		   could be up to 4K which would blow the 2K buffer used to display warnings. */
		text_length = strlen((char *)text_string);
		if (text_length > MAX_CHARS_LINE)
		{
			/* Copy up to MAX_CHARS_LINE characters */
			strncpy((char *)line_buf, (char *)text_string, MAX_CHARS_LINE);
			*(line_buf + MAX_CHARS_LINE) = '\0';
		}
		else
		{
			strcpy((char *)line_buf, (char *)text_string);
		}

        Browser_ReportWarning("Attempt to draw NULL text, or out of HTML BODY (%s)\n", (char *)line_buf);
#endif
        return; /* don't bother with NULL strings, or writing text when not in the BODY section */
    }

    pff = GetCurrentFontFormat();
    if(!pff || !pff->core_font)
    {
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("Failed to get font for text (%s)\n", (char *)ptext);
#endif
        return;
    }
    pof = GetCurrentObjectFormat();
    if(!pof)
    {
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("Failed to get format for text (%s)\n", (char *)ptext);
#endif
        return;
    }

	APPMGRGetTextModifiers(GetCurrentCharset(), &PreModifyTextBufferFn, &PostModifyTextBufferFn);

	if (PreModifyTextBufferFn)
	{
		USHORT process_len=0;

		if (APIStrLen(ptext, &process_len)==OK)
		{
			process_len = (USHORT)((process_len * 2) + 2); /* just in case it turns into Unicode... */
			pAllocPreProcessedText = BROWSER_malloc(process_len);
			if (pAllocPreProcessedText)
			{
				PreModifyTextBufferFn(ptext, pAllocPreProcessedText, process_len, GetCurrentRTLText());
				ptext = pAllocPreProcessedText;
			}
		}
    }

	if (*ptext==DVB_UNICODE_PRE)
	{
		bUnicodeText = TRUE;
	}

    do
    {
        wordwrap_flags = 0;

        memset(line_buf, 0, sizeof(line_buf));
		pline_buf = line_buf;

		/* Find out how much space we've got left on this line for rendering text */
		spare_width = GetSpareWidth();

		/* if we are rendering an anchor, don't forget that we are going to need a border in our width too */
		if (g_bAnchorOn)
		{
			spare_width -= (2*pof->border_width);
		}

        if (AtStartOfLine())
        {
            wordwrap_flags |= WORDFIT_FLAG_STARTOFLINE;
        }

        /* fits as many words as possible onto this line and update ptext for the next line */
        /* return 0 when all chars used up */
		if (bUnicodeText)
        {
            chars_left = BrowserWordFitUnicode((UBYTE **)&ptext, (UBYTE *)line_buf, (USHORT)sizeof(line_buf), spare_width, wordwrap_flags, (const FONT_FORMAT_TRUECOLOUR *)pff);
			if (PostModifyTextBufferFn)
			{
				if (((line_buf[0]==DVB_UNICODE_PRE) && (line_buf[1] || line_buf[2])) || line_buf[0])
				{
					USHORT post_process_len = sizeof(line_buf);

					pAllocPostProcessedText = BROWSER_malloc(post_process_len);
					if (pAllocPostProcessedText)
					{
						PostModifyTextBufferFn(line_buf, pAllocPostProcessedText, post_process_len, GetCurrentRTLText());
						pline_buf = pAllocPostProcessedText;
					}
				}
            }
        }
        else
        {
            chars_left = BrowserWordFit((UBYTE **)&ptext, (UBYTE *)line_buf, (USHORT)sizeof(line_buf), spare_width, wordwrap_flags, (const FONT_FORMAT_TRUECOLOUR *)pff);
			if (PostModifyTextBufferFn)
			{
				if (((line_buf[0]==DVB_UNICODE_PRE) && (line_buf[1] || line_buf[2])) || line_buf[0])
				{
					USHORT post_process_len = sizeof(line_buf);

					pAllocPostProcessedText = BROWSER_malloc(post_process_len);
					if (pAllocPostProcessedText)
					{
						PostModifyTextBufferFn(line_buf, pAllocPostProcessedText, post_process_len, GetCurrentRTLText());
						pline_buf = pAllocPostProcessedText;
					}
				}
            }
        }

        if(((pline_buf[0]==DVB_UNICODE_PRE) && (pline_buf[1] || pline_buf[2])) || pline_buf[0])
        {
            status = APIStringFontWidthTruecolour((UBYTE *)pline_buf, pff, (USHORT *)&width);
            if((status==OK) && (width!=0))
            {
                str_obj.width = width;
                str_obj.height = CalculateFontLineSpacing(pff);
				if (g_bAnchorOn)
				{
					str_obj.width += (2*pof->border_width);
				}
                str_obj.format = pof;
                str_obj.font_format = pff;
                str_obj.tm = str_obj.bm = 0;
				str_obj.lm = str_obj.rm = pof->border_width;

				if ((pff->core_font->font_type != TYPE_BM_FONT) && (pff->core_font->font_type != TYPE_DOUBLE_BYTE_BM_FONT))
				{
					/* SteveT: Scaleable engines currently start from line 0 - bitmap fonts start lower */
					str_obj.tm = DEFAULT_BORDER_WIDTH;
				}

                tag = AddObject(&str_obj, pof->border_width, IA_TEXT, TT_STRING, 0);

                if (tag)
                {
                    APISetStringFontObjText(tag, (const UBYTE *)pline_buf);
                    APISetFontFormatTrueColour(tag, pff);

                    if(g_bAnchorOn) /* need to refer back to this */
                    {
                        AddLinkElement(tag);
                    }
                }
            }
            else
            {
#ifdef REPORT_WARNINGS
                Browser_ReportWarning("Failed to find width for text (%s): APIStringFontWidthTruecolour returned %u (width=%u)\n", (char *)ptext, status, width);
#endif
            }
        }
		else if (AtStartOfLine() == TRUE)
		{
			/* OK - we've got here because we have failed to wordwrap and we aren't going to end up with a */
			/* newline either, so let's just give up! */
			chars_left = FALSE;
		}

        if(chars_left)
        {
            NewLine(0);
        }

		if (pAllocPostProcessedText)
		{
			BROWSER_free(pAllocPostProcessedText);
		}
    } while(chars_left && g_bInBody);

	if (pAllocPreProcessedText)
	{
		BROWSER_free(pAllocPreProcessedText);
	}
}

/*****************************************************************************
*
* Function Name : BrowserWordFit
* Description   : Word wrap/fit utility for NON-unicode text strings.  This
*                 wraps an input string into a given width.  If successful
*                 the pointer to the input buffer pointer will be updated to
*                 point to the character immediately after the last character
*                 written to the output buffer.  The output buffer contains
*                 only text that will fit within the specified width.
*
* Parameters    : pt_in - Pointer to input buffer pointer
*                 t_out - Pointer to output buffer
*                 len   - Output buffer size
*                 width - Available width to wrap text within
*                 flags - Flags to control behaviour
*                 ff    - Font format for text
*
* Changes       :
* Returns       : TRUE if unprocessed characters remain in input buffer
*                 FALSE if all characters in input buffer have been processed
*
*****************************************************************************/
BOOLEAN BrowserWordFit(UBYTE **pt_in, UBYTE *t_out, USHORT len, USHORT width,
                       UBYTE flags, const FONT_FORMAT_TRUECOLOUR *ff)
{
    STATUS status;
    UBYTE *t_in;
	UBYTE *pt_out = t_out;
    UBYTE dummy[3]; /* may need space for charset in byte 0 */
    BOOLEAN bRetVal = TRUE;

    USHORT total_width;
    USHORT char_width;
    USHORT bytes_read;
    USHORT end_count;  /* used to store a reference point before searching for word breaks to enable the ability to return if no breaks found */
    UBYTE charset = GetCurrentCharset();

    /* Space left in output buffer */
    USHORT outputSpaceLeft = len;
    /* BOOLEAN bAvailablePixelWidthExceeded = FALSE;*/

    bytes_read = 0;
    total_width = 0;

    /* Special case - don't try and fit in zero width! */
    if (!width)
    {
        *pt_out = '\0';
        /* Nothing fits, so the entire remaining buffer is unprocessed.
           So return TRUE, except when the input buffer was empty (when
           there's nothing left to process anyway). */
        bRetVal = (BOOLEAN)(**pt_in != '\0');
    }
    else
    {
        BOOLEAN bError = FALSE;

        t_in = *pt_in;

        dummy[1] = '\0';
        dummy[2] = '\0';

        /* Prefix the string with the correct Core character set code if necessary */
        if (charset!=CHARSET_ANSI)
        {
            *(pt_out++) = charset;
            outputSpaceLeft--;
        }

        while(!bError && outputSpaceLeft && (*t_in) && (*t_in != '\n')) /* copy characters until full width is used */
        {
            if (charset!=CHARSET_ANSI)
            {
                dummy[0] = charset;
                dummy[1] = *t_in;
            }
            else
            {
                dummy[0] = *t_in;
            }

            status = APIStringFontWidthTruecolour(dummy, ff, &char_width);
            if (status==OK)
            {
                if(total_width+char_width > width)
                {
                    /* bAvailablePixelWidthExceeded = TRUE;*/
                    break;
                }
                else
                {
                    total_width += char_width;
                }
                *(pt_out++) = *(t_in++);
                bytes_read++;
                outputSpaceLeft--;
            }
            else
            {
                /* Error/warning condition */
#ifdef REPORT_WARNINGS
                Browser_ReportWarning("Failed to find text width while wordwrapping : APIStringFontWidth returned %u (char_width=%u)\n", status, width);
#endif

                *pt_out = (UBYTE)'\0';
                bRetVal = FALSE;
                bError = TRUE;
            }
        }
        /* there are five exit routes from this loop */
        /*   bError==TRUE - APIStringFontWidth returned failed - return error */
        /*   reached end of string *tin = NULL  - return OK */
        /*   run out of width for more characters - find best word break return error */
        /*   run out of character space in output string (this should never happen, but null terminate and return an error */
        /*   hit a DVB CR.  this is the line break so return error */
        if (bError)
        {
            bRetVal = FALSE;
        }
        else if(!*t_in)
        {
            *pt_out = (UBYTE)'\0';
            bRetVal = FALSE;
        }
        else if(bytes_read == len)
        {
            *pt_out = (UBYTE)'\0';
            *pt_in += bytes_read;
            bRetVal = TRUE;
        }
        /* CQ13929 WG : Check whether the current character from the input buffer can trigger a line break */
        else if ((*t_in == '\n') || (*t_in == (UBYTE)' '))
        {
            *pt_in += bytes_read+1;  /* point back to the next character after the current character */
            *pt_out = (UBYTE)'\0';
            bRetVal = TRUE;
        }
        else if (*t_in == (UBYTE)'-')
        {
            *pt_in += bytes_read;  /* point back to the next character after the current character */
            *pt_out = (UBYTE)'\0';
            bRetVal = TRUE;
        }
        /* Do the word wrap if required */
        else if (!(flags & WORDFIT_FLAG_NOWRAP))
        {
            BOOLEAN bFinished = FALSE;

            pt_out--; /* point back to last character writen */
            end_count = bytes_read;

            do
            {
                /* work back to the previous word break */

                if(*pt_out == (UBYTE)' ')
                {
                    *pt_out = (UBYTE)'\0';  /* NULL terminate on top of space */
                    *pt_in += bytes_read;
                    bRetVal = TRUE;  /* this is an error because not all chars were used up */
                    bFinished = TRUE;
                }
                else if(*pt_out == (UBYTE)'-')
                {
                    *(pt_out+1) = (UBYTE)'\0';  /* NULL terminate after hyphen */
                    *pt_in += bytes_read;
                    bRetVal = TRUE;  /* this is an error because not all chars were used up */
                    bFinished = TRUE;
                }
                else
                {
                    if (charset!=CHARSET_ANSI)
                    {
                        dummy[0] = charset;
                        dummy[1] = *pt_out;
                    }
                    else
                    {
                        dummy[0] = *pt_out;
                    }

                    APIStringFontWidthTruecolour(dummy, ff, &char_width);

                    total_width -= char_width;
                    pt_out--;
                    t_in--;
                    if(bytes_read == 0)  /* null terminate at end point */
                    {
						/* If we are at the start of a line, then truncate as there is no other option
						   Otherwise try again with a new line later */
						if (flags & WORDFIT_FLAG_STARTOFLINE)
						{
							*(pt_out + end_count+2) = '\0';
							*pt_in += end_count;
						}
						else
						{
							*t_out='\0';
						}
                        bRetVal = TRUE;  /* no word breaks */
                        bFinished = TRUE;
                    }
                    else
                    {
                        bytes_read--;
                        outputSpaceLeft++;
                    }
                }
            } while (!bFinished);
        }
        else
        {
            /* We are not wrapping any text so just NULL terminate the output
               buffer after the last character written and update the pointer
               to the input buffer. */
            *pt_in += bytes_read;
            *pt_out = (UBYTE)'\0';
        }
    }

	/* st240401 - cq2241 */
    if ((charset!=CHARSET_ANSI) && (len>=2) && (*t_out == charset) && (*(t_out + 1) == '\0'))
	{
		*t_out = '\0';
	}

    return(bRetVal);
}

/*****************************************************************************
*
* Function Name : BrowserWordFitUnicode
* Description   : Word wrap/fit utility for Unicode text strings.  This wraps
*                 an input string into a given width.  If successful the
*                 pointer to the input buffer pointer will be updated to
*                 point to the character immediately after the last character
*                 written to the output buffer.  The output buffer contains
*                 only text that will fit within the specified width.
*
* Parameters    : pt_in - Pointer to input buffer pointer
*                 t_out - Pointer to output buffer
*                 len   - Output buffer size
*                 width - Available width to wrap text within
*                 flags - Flags to control behaviour
*                 ff    - Font format for text
*
* Changes       :
* Returns       : TRUE if unprocessed characters remain in input buffer
*                 FALSE if all characters in input buffer have been processed
*
*****************************************************************************/
BOOLEAN BrowserWordFitUnicode(UBYTE **pt_in, UBYTE *t_out, USHORT len, USHORT width,
                              UBYTE flags, const FONT_FORMAT_TRUECOLOUR *ff)
{
    STATUS status;
    UBYTE *t_in;
	UBYTE *pt_out = t_out;
    UBYTE dummy[5];
    BOOLEAN bRetVal = TRUE;

    USHORT total_width;
    USHORT char_width;
    USHORT bytes_read;
    USHORT end_count;  /* used to store a reference point before searching for word breaks to enable the ability to return if no breaks found */

    bytes_read = 0;
    total_width = 0;

    /* Special case - don't try and fit in zero width! */
    if (!width)
    {
        *pt_out = '\0';
        *(pt_out+1) = '\0';
        /* Nothing fits, so the entire remaining buffer is unprocessed.
           So return TRUE, except when the input buffer was empty (when
           there's nothing left to process anyway). */
        bRetVal = (BOOLEAN)((*pt_in)[0]!='\0' || (*pt_in)[1]!='\0');
    }
    else
    {
        BOOLEAN bError = FALSE;
        t_in = *pt_in;

        if (*t_in == (UBYTE)DVB_UNICODE_PRE)
        {
            *(pt_out++) = *(t_in++);
            ++bytes_read;
        }
        else
        {
            *(pt_out++) = (UBYTE)DVB_UNICODE_PRE;
        }

        dummy[0] = (UBYTE)DVB_UNICODE_PRE;
        dummy[3] = '\0';
        dummy[4] = '\0';

        while( !bError
            && (bytes_read<len)
            && (*t_in || *(t_in+1))
            && !(UNICODE_ANSICHAR_COMPARE(t_in, '\n'))
            ) /* copy characters until full width is used */
        {
            dummy[1] = *t_in;
            dummy[2] = *(t_in+1);

            status = APIStringFontWidthTruecolour(dummy, ff, &char_width);
            if (status==OK)
            {
                if((total_width+char_width) > width)
                {
                    break;
                }
                else
                {
                    total_width += char_width;
                }
                *(pt_out++) = *(t_in++);
                *(pt_out++) = *(t_in++);
                bytes_read+=2;
            }
            else
            {
                /* Error/warning condition */
#ifdef REPORT_WARNINGS
                Browser_ReportWarning("Failed to find text width while wordwrapping Unicode: APIStringFontWidthTruecolour returned %u (char_width=%u)\n", status, width);
#endif

                *pt_out = (UBYTE)'\0';
                *(pt_out+1) = (UBYTE)'\0';
                bRetVal = FALSE;
                bError = TRUE;
            }
        }
        /* there are five exit routes from this loop */
        /*   bError==TRUE - APIStringFontWidth returned failure - return error */
        /*   reached end of string *tin = NULL  - return OK */
        /*   run out of width for more characters - find best word break return error */
        /*   run out of character space in output string (this should never happen, but null terminate and return an error */
        /*   hit a DVB CR.  this is the line break so return error */
        if (bError)
        {
            bRetVal = FALSE;
        }
        else if((!*t_in) && (!*(t_in+1)))
        {
            *pt_out = (UBYTE)'\0';
            *(pt_out+1) = (UBYTE)'\0';
            bRetVal = FALSE;
        }
        else if(bytes_read == len)
        {
            *pt_out = (UBYTE)'\0';
            *(pt_out+1) = (UBYTE)'\0';
            *pt_in += bytes_read;
            bRetVal = TRUE;
        }
        else if(UNICODE_ANSICHAR_COMPARE(t_in, '\n'))
        {
            *pt_in += bytes_read+2;  /* point back to the next character after the CR */
            *pt_out = (UBYTE)'\0';
            *(pt_out+1) = (UBYTE)'\0';
            bRetVal = TRUE;
        }
        /* Do the word wrap if required */
        else if (!(flags & WORDFIT_FLAG_NOWRAP))
        {
            BOOLEAN bFinished = FALSE;
            end_count = bytes_read;

            do
            {
                /* work back to the previous word break */

                if(UNICODE_ANSICHAR_COMPARE(t_in, ' '))
                {
                    *pt_out = (UBYTE)'\0';  /* NULL terminate on top of space */
                    *(pt_out+1) = (UBYTE)'\0';  /* NULL terminate on top of space */
                    *pt_in += (bytes_read+2);
                    bRetVal = TRUE;  /* this is an error because not all chars were used up */
                    bFinished = TRUE;
                }
                else
                {
                    dummy[1] = *pt_out;
                    dummy[2] = *(pt_out+1);

                    APIStringFontWidthTruecolour(dummy, ff, &char_width);

                    total_width -= char_width;
                    pt_out-=2;
                    t_in-=2;
                    if(bytes_read <= 1)  /* Only DVB character to go, null terminate at end point */
                    {
						/* If we are at the start of a line, then truncate as there is no other option
						   Otherwise try again with a new line later */
						if (flags & WORDFIT_FLAG_STARTOFLINE)
						{
							*(pt_out + end_count+2) = '\0';
							*(pt_out + end_count+3) = '\0';
							*pt_in += end_count;
						}
						else
						{
							*t_out='\0';
							*(t_out+1)='\0';
						}
                        bRetVal = TRUE;  /* no word breaks */
                        bFinished = TRUE;
                    }
                    else
                    {
                        bytes_read-=2;
                    }
                }
            } while (!bFinished);
        }
        else
        {
            /* We are not wrapping any text so just NULL terminate the output
               buffer after the last character written and update the pointer
               to the input buffer. */
            *pt_in += bytes_read;
            *pt_out = (UBYTE)'\0';
            *(pt_out+1) = (UBYTE)'\0';
        }
    }

	/* st240401 - cq2241 */
    if ((*t_out == DVB_UNICODE_PRE) && (len>=3) && (*(t_out + 1) == '\0') && (*(t_out + 2) == '\0'))
	{
		*t_out = '\0';
	}

    return(bRetVal);
}

void ResetTextCharsetToDefault(void)
{
    SetTextCharset(NULL); /* default */
}

void SetTextCharset(UBYTE *szCharset)
{
	/* Don't reset RTL mode if already set (e.g. in the HTML tag) */
	BOOLEAN bAutoRTLMode = GetCurrentRTLText();

	f_CurrentCharset = CHARSET_ANSI;

    if (szCharset && *szCharset)
    {
        if (!strncmp((char *)szCharset, "ISO-8859-1", 10))
        {
            f_CurrentCharset = CHARSET_ANSI;
        }
        else if (!strncmp((char *)szCharset, "ISO-8859-9", 10))
        {
            f_CurrentCharset = CHARSET_LATIN5;
        }
        else if (!strncmp((char *)szCharset, "UTF-8", 5))
        {
            f_CurrentCharset = CHARSET_UNICODE;
        }
        else if ((!strncmp((char *)szCharset, "ISO-8859-8", 10))
				 || (!strncmp((char *)szCharset, "WINDOWS-1255", 12)))
        {
            f_CurrentCharset = CHARSET_HEBREW;
        }
        else if ((!strncmp((char *)szCharset, "ISO-8859-6", 10))
				|| (!strncmp((char *)szCharset, "WINDOWS-1256", 12)))
        {
            f_CurrentCharset = CHARSET_ARABIC;
			/* HTML 4.0 spec states that iso8859-6 automatically selects RTL text dir */
			bAutoRTLMode = TRUE;
        }
        else if (!strncmp((char *)szCharset, "ISO-8859-5", 10))
        {
            f_CurrentCharset = CHARSET_CYRILLIC;
        }
#ifdef REPORT_WARNINGS
        else
        {
            Browser_ReportWarning("Unknown character encoding, %s\n", szCharset);
        }
#endif
    }

	PushRTLText(bAutoRTLMode);
}

UBYTE GetCurrentCharset(void)
{
	return (f_CurrentCharset);
}

/*****************************************************************************
*
* Function Name :   Text_TranslateTextBuffer
* Description   :   Translate string format for display
*
* Parameters    :   IN/OUT  : buffer : text to translate
*                   IN      : bufferSize : size of the supplied buffer
*                   IN      : bRTLText : Is the text right to left format?
* Changes       :
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS Text_TranslateTextBuffer(UBYTE **buffer, USHORT bufferSize, BOOLEAN bRTLText)
{
    STATUS status = OK;
    UBYTE  *ptext = *buffer;
	BROWSER_MODIFY_TEXT_BUFFER_FN PostModifyTextBufferFn = NULL;
	BROWSER_MODIFY_TEXT_BUFFER_FN PreModifyTextBufferFn = NULL;

    if ((buffer != NULL) && (*buffer != NULL))
    {
        APPMGRGetTextModifiers(GetCurrentCharset(), &PreModifyTextBufferFn, &PostModifyTextBufferFn);
        if (PreModifyTextBufferFn)
	    {
		    USHORT process_len=0;

		    if (APIStrLen(ptext, &process_len)==OK)
		    {
			    process_len = (USHORT)((process_len * 2) + 2); /* just in case it turns into Unicode... */
			    {
				    PreModifyTextBufferFn(ptext, preProcessedText, process_len, bRTLText);
				    ptext = preProcessedText;
			    }
		    }
        }
	    if (PostModifyTextBufferFn)
	    {
		    if (((ptext[0]==DVB_UNICODE_PRE) && (ptext[1] || ptext[2])) || ptext[0])
		    {
			    USHORT post_process_len = bufferSize;
			    {
				    PostModifyTextBufferFn(ptext, postProcessedText, post_process_len, bRTLText);
				    ptext = postProcessedText;
			    }
		    }
        }
        *buffer = ptext;
    }
    return status;
}
