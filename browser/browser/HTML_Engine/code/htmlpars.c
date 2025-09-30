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
*  Task/Module Name    :  HTML parser
*  File Name           :  htmlpars.c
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
*  $Revision:   1.76  $$Author:   avinashp  $$Date:   17 Nov 2006 16:32:16  $
*
******************************************************************************/

#include <string.h>
#include <stdio.h>
#include <ctype.h>

#include "brow_cfg.h"

#include "type.h"
#include "apitype.h"
#include "apiofs.h"
#include "apigui.h"
#include "api_ieng.h"

#include "jsapi.h"

#include "brow_lib.h"

#include "frame.h"
#include "browser.h"
#include "contobj.h"
#include "htmltag.h"
#include "image.h"
#include "actobj.h"
#include "events.h"
#ifdef FORMS_INCLUDED
#include "form.h"
#endif
#include "css.h"
#include "table.h"
#include "htmltext.h"
#include "htmlpars.h"
#include "marquee.h"

#define MAX_TEXT 4096  /* max. number of text chars in one piece of body text */
#define MAX_SPECIAL_CHAR    7 /* max. number of chars in a special character not including the & (e.g. &iacute;) */

typedef struct _tag_special_char
{
    const char *szSpecialChar;
    const char cTranslatedChar;
} SPECIAL_CHAR;

static SPECIAL_CHAR f_SpecialChars[] =
{
    {"lt", '<'},
    {"gt", '>'},
    {"quot", '"'},
    {"amp", '&'},
    {"nbsp", ' '},

    {"iexcl", (char)0xA1},
    {"cent", (char)0xA2},
    {"pound", (char)0xA3},
    {"curren", (char)0xA4},
    {"yen", (char)0xA5},
    {"brvbar", (char)0xA6},
    {"sect", (char)0xA7},
    {"uml", (char)0xA8},
    {"copy", (char)0xA9},
    {"ordf", (char)0xAA},
    {"laquo", (char)0xAB},
    {"not", (char)0xAC},
    {"shy", (char)0xAD},
    {"reg", (char)0xAE},
    {"macr", (char)0xAF},
    {"deg", (char)0xB0},
    {"plusmn", (char)0xB1},
    {"sup2", (char)0xB2},
    {"sup3", (char)0xB3},
    {"acute", (char)0xB4},
    {"micro", (char)0xB5},
    {"para", (char)0xB6},
    {"middot", (char)0xB7},
    {"cedil", (char)0xB8},
    {"sup1", (char)0xB9},
    {"ordm", (char)0xBA},
    {"raquo", (char)0xBB},
    {"frac14", (char)0xBC},
    {"frac12", (char)0xBD},
    {"frac34", (char)0xBE},
    {"iquest", (char)0xBF},
    {"Agrave", (char)0xC0},
    {"Aacute", (char)0xC1},
    {"Acirc", (char)0xC2},
    {"circ", (char)0xC2}, /* "circ" is really unicode 0x2C6 (circumflex, found at 0x88 in Windows fonts).  Treat as synonym of "Acirc" for backwards-compatibility. */
    {"Atilde", (char)0xC3},
    {"Auml", (char)0xC4},
    {"Aring", (char)0xC5},
    {"ring", (char)0xC5}, /* Not a valid entity name.  Treat as synonym of "Aring" for backwards compatibility. */
    {"AElig", (char)0xC6},
    {"Ccedil", (char)0xC7},
    {"Egrave", (char)0xC8},
    {"Eacute", (char)0xC9},
    {"Ecirc", (char)0xCA},
    {"Euml", (char)0xCB},
    {"Igrave", (char)0xCC},
    {"Iacute", (char)0xCD},
    {"Icirc", (char)0xCE},
    {"Iuml", (char)0xCF},
    {"ETH", (char)0xD0},
    {"Ntilde", (char)0xD1},
    {"Ograve", (char)0xD2},
    {"Oacute", (char)0xD3},
    {"Ocirc", (char)0xD4},
    {"Otilde", (char)0xD5},
    {"Ouml", (char)0xD6},
    {"times", (char)0xD7},
    {"Oslash", (char)0xD8},
    {"Ugrave", (char)0xD9},
    {"Uacute", (char)0xDA},
    {"Ucirc", (char)0xDB},
    {"Uuml", (char)0xDC},
    {"Yacute", (char)0xDD},
    {"THORN", (char)0xDE},
    {"szlig", (char)0xDF},
    {"agrave", (char)0xE0},
    {"aacute", (char)0xE1},
    {"acirc", (char)0xE2},
    {"atilde", (char)0xE3},
    {"auml", (char)0xE4},
    {"aring", (char)0xE5},
    {"aelig", (char)0xE6},
    {"ccedil", (char)0xE7},
    {"egrave", (char)0xE8},
    {"eacute", (char)0xE9},
    {"ecirc", (char)0xEA},
    {"euml", (char)0xEB},
    {"igrave", (char)0xEC},
    {"iacute", (char)0xED},
    {"icirc", (char)0xEE},
    {"iuml", (char)0xEF},
    {"eth", (char)0xF0},
    {"ieth", (char)0xF0}, /* Not a valid entity name.  Treat as synonym of "eth" for backwards compatibility. */
    {"ntilde", (char)0xF1},
    {"ograve", (char)0xF2},
    {"oacute", (char)0xF3},
    {"ocirc", (char)0xF4},
    {"otilde", (char)0xF5},
    {"ouml", (char)0xF6},
    {"divide", (char)0xF7},
    {"oslash", (char)0xF8},
    {"ugrave", (char)0xF9},
    {"uacute", (char)0xFA},
    {"ucirc", (char)0xFB},
    {"uuml", (char)0xFC},
    {"yacute", (char)0xFD},
    {"thorn", (char)0xFE},
    {"yuml", (char)0xFF}
};


static STATUS DecodeHTML(FRAME *frame);

static void GetSpecialCharacter(FRAME *frame, UBYTE **buffer);

/*To Fix CQ#80301*/
static STATUS GetName(FRAME *frame, UBYTE *name, BOOLEAN bHTMLTag); 
static STATUS GetAttrVal(FRAME *frame, UBYTE *value);

static STATUS ProcessSpecialCharacter(UBYTE *ptext);
static void CleanupHTML(void);

static STATUS ExtractHTMLText(FRAME *frame, UBYTE *buffer, UBYTE **bufferPtr, HTML_TAG current_tag, UBYTE *flags);
static STATUS HandleHTMLTag(FRAME *frame, UBYTE *szTagName, UBYTE *textBuffer, HTML_TAG currentTag, UBYTE *flags);

/* HTML Decode masks */
#define HD_LAST_WAS_WHITE_SPACE_MASK		(0x01)
#define HD_IGNORED_LAST_TAG_MASK			(0x02)
#define HD_FOUND_VALID_CHAR_MASK			(0x04)
#define HD_IS_END_TAG_MASK					(0x08)

#define SET_FLAG(flags, mask)				((flags) |= (mask))
#define CLEAR_FLAG(flags, mask)				((flags) &= ~(mask))
#define IS_SET(flags, mask)					((flags) & (mask))


/* Global data */
BOOLEAN display_page_allowed=FALSE;

/* Flags whether we should pause HTML parsing */
static BOOLEAN f_bPauseHtmlDecode = FALSE;


/* Flags whether we are expecting a END_TAG ('>') character before the next
   START_TAG ('<') is encountered in the content for the current frame */
static BOOLEAN f_bExpectingEndTag = FALSE;

/* ID of current HTML tag. Used to report syntax errors in HTML source. */
#ifdef REPORT_WARNINGS
static HTML_TAG f_currentTagId = INVALID_HTML_TAG;
#endif


STATUS TriggerHTML(FRAME *frame)
{ 
    FRAME *currentFrame = NULL;
    STATUS status=OK;

#ifdef OUTPUT_PROFILE_TIMING
    DEBUG_OutputProfileTiming("TriggerHTML IN");
#endif

    /* CQ25281 WG : Only decode HTML if we have NOT been instructed to pause decoding */
    if ((frame != NULL) && !f_bPauseHtmlDecode)
    {
        /* Do not attempt to decode HTML for a frame that has no associated content object. */
        if (frame->content_obj != NULL)
        {
            currentFrame = frame;
            status = DecodeHTML(currentFrame);

		    /* CQ2218: Show hourglass within safe area if required */
            if (status==STATUS_DEFER_DEFAULT) /* temporarily stop decoding HTML to be continued later... */
            {
			    Browser_ShowHourGlass(TRUE);
            }
            else
            {
                if (status==OK) /* finished decode of HTML, start on request of images */
                {
                    FreeContentObject(currentFrame->content_obj); /* close previous */
                    currentFrame->content_obj = NULL;
                    /* do first image */
                    Image_TriggerImage(currentFrame, NULL);  /* this is the first image */
                }

                /* CQ11668 WG : Clean up any open HTML constructs */
                CleanupHTML();
            }
        }
#ifdef REPORT_WARNINGS
        else
        {
		    Browser_ReportWarning("Warning: frame with NULL content_obj passed to TriggerHTML()\n");
        }
#endif
    }

#ifdef OUTPUT_PROFILE_TIMING
    DEBUG_OutputProfileTiming("TriggerHTML OUT");
#endif

    return(((status==OK) || (status==STATUS_DEFER_DEFAULT)) ? OK : status);
}

static STATUS DecodeHTML(FRAME* frame)
{
    static UBYTE ub_DecodeHTML_name[MAX_NAME+1];
	static UBYTE ub_DecodeHTML_text[MAX_TEXT+1];

    STATUS status = ERROR;
	STATUS textStatus = ERROR;
	HTML_TAG lastHtmlTag = INVALID_HTML_TAG;
	BOOLEAN bOldInBodyStatus = FALSE;
    UBYTE *szText = NULL;
    UBYTE *ptext = NULL;
    UBYTE *pname = NULL;
	UBYTE flags = 0;
	UBYTE c;
    
#ifdef OUTPUT_PROFILE_TIMING
    DEBUG_OutputProfileTiming("DecodeHTML IN");
#endif

	if (frame == NULL)
	{
#ifdef REPORT_WARNINGS
		Browser_ReportWarning("Warning: NULL frame passed to DecodeHTML()\n");
#endif
		return status;
	}

    do
    {
		status = OK;
		/*  Get the previously  processed HTML tag */
		if (!IS_SET(flags, HD_IS_END_TAG_MASK))
		{
			lastHtmlTag = GetCurrentHtmlTag();
		}
		textStatus = ExtractHTMLText(frame, ub_DecodeHTML_text, &ptext, lastHtmlTag, &flags);

		/* If HTML text was successfully extracted */
		if (textStatus != ERROR)
		{
			/* Keep track of the last HTML tag handled */
			lastHtmlTag = GetCurrentHtmlTag();

			/* If we are not just emptying the HTML text buffer (because it was
			   about to overflow) then get the name and type of the next tag */
			if (textStatus != STATUS_DEFER_DEFAULT)
			{
				/* Status must be OK so we must have just processed a '<' character. Flag
                   that we are expecting a '>' character before the next '<' character. */
                f_bExpectingEndTag = TRUE;

                /* Break out of this loop if there are no more characters left to process */
				if (GetName(frame, ub_DecodeHTML_name, TRUE) == ERROR)
                {
                    break;
                }

				if (*ub_DecodeHTML_name=='/')
				{
					SET_FLAG(flags, HD_IS_END_TAG_MASK);
					pname=ub_DecodeHTML_name+1;
				}
				else
				{
					CLEAR_FLAG(flags, HD_IS_END_TAG_MASK);
					pname = ub_DecodeHTML_name;
				}

				/* White space immediately after a start tag or immediately
				   before an end tag will be ignored - section 9.1, HTML 4.0
				   specification. */
				if (IS_SET(flags, HD_LAST_WAS_WHITE_SPACE_MASK) &&
					(IS_SET(flags, HD_IS_END_TAG_MASK) || !(IS_SET(flags, HD_FOUND_VALID_CHAR_MASK))))
				{
					--ptext;
				}
			}

			/* Display extracted text string */
			if (ptext > ub_DecodeHTML_text)
			{
				*ptext = '\0';
                szText = ub_DecodeHTML_text;

				/* Render the current text on the page if we are not currently within a textarea
				   or marquee tag */
				if ((lastHtmlTag != HTML_TAG_MARQUEE) &&
					(lastHtmlTag != HTML_TAG_TEXTAREA))
				{
					/* st260701 - cq2066 and cq2067 - draw list prefix if required */
					if (g_bDrawListPrefix)
					{
						UBYTE *szListPrefix = GetListPrefixString();

                        /* CQ8917 WG : Ensure no anchor highlights are drawn around list item prefixes */
                        BOOLEAN savedAnchorState = g_bAnchorOn;
                        g_bAnchorOn = FALSE;

						if (szListPrefix && *szListPrefix)
						{
							BrowserDrawText(szListPrefix);
						}

                        /* Restore the saved anchor state */
                        g_bAnchorOn = savedAnchorState;
					}
					BrowserDrawText(szText);
				}
			}
            /* CQ8665 WG : Set the current HTML text string to NULL to prevent the
               last fragment of text stored in the buffer from being used when we
               handle the next HTML tag */
            else
            {
                szText = NULL;
            }

			/* Handle the next tag if we are not just emptying the HTML text buffer */
			if (textStatus != STATUS_DEFER_DEFAULT)
			{
				/* Save the InBody Status */
				bOldInBodyStatus = g_bInBody;

                status = HandleHTMLTag(frame, pname, szText, lastHtmlTag, &flags);

				if ((status == STATUS_CONTINUE) || (status == STATUS_DEFER_DEFAULT))
				{
					/* If the last tag set the InBody status, 
					temporarily postpone this until the tag has been fully processed */
					if (g_bInBody && (g_bInBody != bOldInBodyStatus))
					{
						bOldInBodyStatus = g_bInBody;
						g_bInBody = FALSE;
					}
        
					if (GetCharacter(frame, &c) == TRUE) /* this will remove the END_TAG */
					{
						/* If we have just encountered a '>' character */
                        if (c == END_TAG)
                        {
                            f_bExpectingEndTag = FALSE;
                        }
						/*if the '>' has already gone then put this one back and carry on */
						else
						{
							ReturnCharacter(frame, c);
						}
						/* Restore the InBody Status */
						if (g_bInBody != bOldInBodyStatus)
						{
							g_bInBody = bOldInBodyStatus;
						}
					}
				}
				else
				{
#ifdef OUTPUT_DEBUG_INFO
					DEBUG_OutputDebugString("DecodeHTML(%s) - tag handler for %s returned %d\n", frame->szSrc, pname, status);
#endif
					Browser_ReportError(ERROR_HTML_TAG_ERROR, (UBYTE *)"HTML parser encountered an error while decoding HTML tag");
				}
			}
			/* Otherwise continue decoding HTML */
			else
			{
				status = STATUS_CONTINUE;
			}
		}
        
    }
	while ((status == STATUS_CONTINUE) && display_page_allowed);
    
#ifdef OUTPUT_PROFILE_TIMING
    DEBUG_OutputProfileTiming("DecodeHTML OUT");
#endif

    return(status);
}

/*****************************************************************************
*
* Function Name : ExtractHTMLText
* Description   : Extracts plain text from a frame's content object up to the
*                 first start tag ('<' character) encountered
*
* Parameters    : frame      - Frame whose content object to extract text from
*                 buffer     - Pointer to text buffer used to store extracted
*                              text
*                 bufferPtr  - Pointer to a text buffer pointer
*                 currentTag - Current HTML tag just processed
*                 flags      - Pointer to group of bit flags used during HTML
*                              parsing
*               : 
* Changes       : 
* Returns       : OK                   - Text was successfully extracted up
*                                        to the next HTML tag
*                 STATUS_DEFER_DEFAULT - Text was successfully extracted but
*                                        the text buffer is full therefore
*                                        clear the buffer and continue text
*                                        extraction
*                 ERROR                - No text content left to process
*
*****************************************************************************/
static STATUS ExtractHTMLText(FRAME *frame, UBYTE *buffer, UBYTE **bufferPtr,
							  HTML_TAG currentTag, UBYTE *flags)
{
	STATUS status = ERROR;
	UBYTE c;

    if (GetCharacter(frame, &c))
    {
		status = OK;

		/* If we ignored the last HTML tag */
		if (IS_SET(*flags, HD_IGNORED_LAST_TAG_MASK))
		{
			CLEAR_FLAG(*flags, HD_IGNORED_LAST_TAG_MASK);
		}
		else
		{
			/* Reset flags used for text extraction */
			CLEAR_FLAG(*flags, HD_LAST_WAS_WHITE_SPACE_MASK);
			CLEAR_FLAG(*flags, HD_FOUND_VALID_CHAR_MASK);

			/* Reset the text buffer */
			*bufferPtr = buffer;
		}

		while (c != START_TAG)
		{
			if(c == '&') 
			{
				GetSpecialCharacter(frame, bufferPtr);
				CLEAR_FLAG(*flags, HD_LAST_WAS_WHITE_SPACE_MASK);
				SET_FLAG(*flags, HD_FOUND_VALID_CHAR_MASK);
			}
			else if(IS_WHITE_SPACE(c) && (currentTag == HTML_TAG_TEXTAREA))
			{
				/* CQ : 247316 - Treat text after textarea closing tag as normal HTML text */
				if(IS_SET(*flags, HD_IS_END_TAG_MASK))
				{
					*(*bufferPtr)++ = ' ';
					SET_FLAG(*flags, HD_LAST_WAS_WHITE_SPACE_MASK);
					EatWhiteSpace(frame);
				}
				/* Treat text inside textarea begin and closing tags as preformatted, excluding only the first and last newlines */
				else
				{
					if (IS_SET(*flags, HD_FOUND_VALID_CHAR_MASK) || ((c != '\r') && (c != '\n')))
					{
						*(*bufferPtr)++ = c;
					}
				}				
			}                
			else if((IS_WHITE_SPACE(c)) && (currentTag != HTML_TAG_PREFORMATTED))
			{
				/* CQ7910 WG : White space immediately after a start tag will be
				   ignored - section 9.1, HTML 4.0 specification.   Therefore, do
				   NOT ignore this space if we have either found a valid character
				   or we have just processed a closing HTML tag. */
				if (IS_SET(*flags,HD_FOUND_VALID_CHAR_MASK) || IS_SET(*flags, HD_IS_END_TAG_MASK))
				{
					*(*bufferPtr)++ = ' ';
				}
				SET_FLAG(*flags, HD_LAST_WAS_WHITE_SPACE_MASK);
				EatWhiteSpace(frame);
			}                
			else
			{
				*(*bufferPtr)++ = c;
				CLEAR_FLAG(*flags, HD_LAST_WAS_WHITE_SPACE_MASK);
				SET_FLAG(*flags, HD_FOUND_VALID_CHAR_MASK);
			}

			/* Check for buffer overflow */
			if ((size_t)((*bufferPtr) - buffer) >= (size_t)(MAX_TEXT))
			{
				/* Hit end of buffer, output current text and continue later */
				status = STATUS_DEFER_DEFAULT;
				break; /* out of the while loop */
			}

			if (GetCharacter(frame, &c) == FALSE)
			{
				break; /* out of the while loop */
			}
		}
	}
	
	/* Format text area text by removing trailing newlines  */
	if (!(IS_SET(*flags, HD_IS_END_TAG_MASK)) && currentTag == HTML_TAG_TEXTAREA)
	{
		do
		{
			(*bufferPtr)--;
		}while ((**bufferPtr)=='\r' || (**bufferPtr)=='\n');
		(*bufferPtr)++;
	}
	return status;
}


/*****************************************************************************
*
* Function Name : HandleHTMLTag
* Description   : Handles an HTML tag encountered during parsing
*
* Parameters    : frame      - Pointer to frame whose HTML content object is
*                              currently being parsed
*                 szTagName  - Pointer to name of tag to be handled
*                 textBuffer - Pointer to HTML text buffer
*                 currentTag - Current HTML tag just processed
*                 flags      - Pointer to group of bit flags used during HTML
*                              parsing
*               : 
* Changes       : 
* Returns       : STATUS_CONTINUE      - Continue parsing HTML content
*                 STATUS_DEFER_DEFAULT - Pause parsing until next content
*                                        object received
*                 ERROR                - Some kind of tag handler error
*
*****************************************************************************/
static STATUS HandleHTMLTag(FRAME *frame, UBYTE *szTagName, UBYTE *textBuffer,
							HTML_TAG currentTag, UBYTE *flags)
{
	STATUS status = STATUS_CONTINUE;
	const HTML_TAG_ID_HANDLER *handler = NULL;

	/* Get the tag handler */
	handler = GetHTMLTagHandler(szTagName);

	if (handler != NULL)
	{
        /* Keep track of the current HTML tag for syntax error reporting */
#ifdef REPORT_WARNINGS
        f_currentTagId = handler->html_tag;
#endif

		/* CQ7686 WG : Set the text for each marquee/textarea only once i.e. just before
		   we handle their closing tag */
		if ((handler->html_tag == HTML_TAG_MARQUEE) && IS_SET(*flags, HD_IS_END_TAG_MASK))
		{
			Marquee_CurrentSetText(textBuffer);
		}
		else if ((handler->html_tag == HTML_TAG_TEXTAREA) && IS_SET(*flags, HD_IS_END_TAG_MASK))
		{
			TextArea_CurrentSetText(textBuffer);
		}

		/* Ignore HTML tags whilst in a marquee or textarea tag unless this is a marquee/textarea end tag */
		if (((currentTag != HTML_TAG_MARQUEE) || ((handler->html_tag == HTML_TAG_MARQUEE) && IS_SET(*flags, HD_IS_END_TAG_MASK))) &&
			((currentTag != HTML_TAG_TEXTAREA) || ((handler->html_tag == HTML_TAG_TEXTAREA) && IS_SET(*flags, HD_IS_END_TAG_MASK))))
		{
			if ((*flags & HD_IS_END_TAG_MASK))
			{
				if (handler->html_tag_handler.EndTagHandler)
				{
					/* Call the end tag handler */
					status = (*handler->html_tag_handler.EndTagHandler)(frame);
				}
				else
				{
					status = OK;
				}
			}
			else
			{
				/* Call the start tag handler */
				status = (*handler->html_tag_handler.StartTagHandler)(frame);
			}

			if (status == OK)
			{
				status = STATUS_CONTINUE;
			}
		}
		else
		{
			SET_FLAG(*flags, HD_IGNORED_LAST_TAG_MASK);
		}
	}
	/* Didn't find tag - must not be supported */
	else
	{
#ifdef REPORT_WARNINGS
		Browser_ReportWarning("Unsupported HTML tag (%s)\n", szTagName);
#endif
		EatToEndTag(frame);
	}
	return status;
}

/*****************************************************************************
*
* Function Name : ProcessSpecialCharacter
* Description   : Given a character entity reference (e.g. "#90" or "eacute") attempt to
*                 translate this into a real character. If translated, put the character
*                 into ptext. If translation failed, leave ptext un-modified.
*
* Parameters    : IN/OUT : ptext : ptr to text containing character entity description
*               : 
* Changes       : ptext 
* Returns       : OK if translation successful, ERROR otherwise
*
*****************************************************************************/
static STATUS ProcessSpecialCharacter(UBYTE *ptext)
{
    int     count;
    UBYTE   c;
    UBYTE   num;
    BOOLEAN bFinished = FALSE;
    UBYTE   *psrc = ptext;
    STATUS  status = OK;
    BOOLEAN foundMapping = FALSE;

    if ((ptext != NULL) && (*ptext != '\0'))
    {
        c = *psrc;                      /* get the first character */
        if(c == '#')                    /* this must be followed by numbers and terminated by white space or ';' */
        {
            /* HTML4 sec 5.3.1. NOTE : hex encoding not supported */
            bFinished = FALSE;
            num = 0;
            do
            {
                c = *(psrc++);          /* get next character */
                if(isdigit(c))     /* build up number */
                {
                    num = (UBYTE)((num*10)+(c-'0'));
                }
                else if(c == '\0')
                {
                    *ptext=num;     /* put character numeric value into output */
                    bFinished = TRUE;
                }
                else if(IS_WHITE_SPACE(c) || (c == ';'))
                {
                    *ptext=num;     /* put character numeric value into output */
                    bFinished = TRUE;
                }
            } while (!bFinished);       
        }
        else if(isalpha(c))             /* sequence of letters */
        {
            /* HTML4 sec 5.3.2 */
            for (count=0; count<(int)NUM_ELEMENTS(f_SpecialChars); count++)
            {
                if (!strcmp((char *)ptext, f_SpecialChars[count].szSpecialChar))
                {
                    *ptext=(UBYTE)f_SpecialChars[count].cTranslatedChar;
                    foundMapping = TRUE;
                    break; /* out of the for loop */
                }
            }
            if (!foundMapping)
            {
                /* no mapping found - don't modify string */
                status = ERROR;
            }
        }
        else
        {
            /* any other character is illegal - don't modify string */
            status = ERROR;
        }
    }
    else
    {
        status = ERROR; /* Passed a NULL ptr */
    }
    return status;
}

/*****************************************************************************
*
* Function Name : ProcessHTMLString
* Description   : Given a string, scan for character references (e.g. "#90" or "eacute") 
*                 and convert them to real characters. 
*
* Parameters    : IN/OUT : string : ptr to text string (ANSI coded).
*               : 
* Changes       : string
* Returns       : OK if translation successful, ERROR otherwise
*
*****************************************************************************/
STATUS ProcessHTMLString(UBYTE *string)
{
    STATUS  status = OK;
    UBYTE   *strp = string;
    UBYTE   ent_ref[MAX_SPECIAL_CHAR+1];  /* will contain: "lt", "gt", "amp", "quot", "nbsp", "copy", ... */
    UBYTE   *tmp_ptr;
    UBYTE   *outp = string;
    USHORT  charCount;
    
    if (string != NULL)
    {
        while (*strp != '\0')
        {
            if (*strp == '&')
            {
                /* got start of character reference (possibly) */
                memset (ent_ref,0,sizeof(ent_ref));
                tmp_ptr = ent_ref;
                /* place characters upto the ';' or white space into buffer*/
                strp++;                     /* skip the '&' */
                charCount = 0;
                while (!IS_WHITE_SPACE(*strp) && (*strp != ';') && (*strp != '\0') && (charCount < MAX_SPECIAL_CHAR))
                {
                    *tmp_ptr++ = *strp++;
                    charCount++;
                }
                status = ProcessSpecialCharacter(ent_ref);
                if (status == OK)
                {
                    *outp++ = *ent_ref;
                }
                else
                {
                    /* re-build the string to what it was before we got into this code */
                    *outp = '&';
                    outp++;
                    strcpy ((char *)outp,(char *)ent_ref);
                    outp+=strlen((char *)ent_ref);
                    *outp = *strp;          /* The terminating character of the entity reference */
                    outp++;
                }
                strp++;                     /* skip the ';' or ' ' terminator to the character reference */
            }
            else
            {
                *outp++ = *strp++;  /* Copy the bytes (no translation) */
            }
        }
        *outp = '\0';   /* Null terminate the (possibly) modified string */
    }
    else
    {
        status = ERROR;
    }
    return status;
}

/* get a special character with & escape and put it into the buffer (incrementing the pointer if necessary) */
static void GetSpecialCharacter(FRAME *frame, UBYTE **buffer)
{
    UBYTE   c;
    UBYTE   ent_ref[MAX_SPECIAL_CHAR+1];  /* will contain: "lt", "gt", "amp", "quot", "nbsp", "copy", ... */
    UBYTE   *pc;
    STATUS  status;
    UBYTE   charCount=0;
    
	if (GetCharacter(frame, &c) == FALSE)
    {
    	return;
	}

    memset (ent_ref,0,sizeof(ent_ref));
    pc = ent_ref;

    /* place characters upto the ';' or white space into buffer*/
    while (!IS_WHITE_SPACE(c) && (c != ';') && (c != '\0') && (charCount < MAX_SPECIAL_CHAR))
    {
        *pc++ = c;
		if (GetCharacter(frame, &c) == TRUE)
		{
	        charCount++;
		}
    }
    status = ProcessSpecialCharacter(ent_ref);
    if (status == OK)
    {
        **buffer=*ent_ref;
        (*buffer)++;
    }
    else
    {
        /* re-build the string to what it was before we got into this code */
        **buffer = '&';
        (*buffer)++;
        strcpy ((char *)*buffer,(char *)ent_ref);
        (*buffer)+=strlen((char *)ent_ref);
        **buffer = c;
        (*buffer)++;
    }
}

/*****************************************************************************
*
* Function Name : GetName
* Description   : Attempts to read a tag/attribute name from the content for
*                 a given frame. The data pointer for this content may not
*                 currently be pointing at the start of a name. Any white
*                 space at the end of the name will be eaten. If the name is
*                 terminated by a '=' or END_TAG character then the data
*                 pointer will be left pointing at this character.
*
* Arguments     : IN:     frame    - Pointer to frame
*                 IN/OUT: name     - Pointer to buffer to store name. The
*                                    name will be stored in upper case. This
*                                    buffer must be at least MAX_ATTR_VAL + 1
*                                    bytes in size.
*                 IN:     bHTMLTag - Flag to indicate whether we are getting
*                                    a tag name rather than an attribute name.
* Modifies      :
* Returns       : OK - If the tag/attribute name was successfully read (this
*                      would never be an empty string)
*                 STATUS_CONTINUE - If there was no tag/attribute name found
*                                   to read
*                 ERROR - If the tag/attribute name could not be read e.g.
*                         invalid syntax or if no more content to read
*                         immediately after tag/attribute name.
*
*****************************************************************************/

static STATUS GetName(FRAME *frame, UBYTE *name, BOOLEAN bHTMLTag) /* NULL terminate */
{
    STATUS rc = STATUS_CONTINUE;
    
    UBYTE c;
    UBYTE lastc1 = 0;
    UBYTE lastc2 = 0;

    int i;
    
    for (i = 0; i < (MAX_NAME - 1); i++)
    {
        if(TRUE == GetCharacter(frame, &c))
        {
            if (bHTMLTag && (c=='-') && (lastc2=='-') && (lastc1=='!'))
            {
                /* HTML comment tag (<!--) */
                *(name++) = c;
                break;
            }
        
            c = (UBYTE)toupper(c);
        
            if (IS_WHITE_SPACE(c))
            {
                EatWhiteSpace(frame);
                break;
            }       
            else if((c == '=') || (c == END_TAG))
            {
                ReturnCharacter(frame, c);
                break;
            }
            /* Invalid syntax */
            else if (f_bExpectingEndTag && (c == START_TAG))
            {
#ifdef REPORT_WARNINGS
				Browser_ReportWarning("Syntax Not correct End Tag Expected but Start Tag Found");
#endif /* REPORT_WARNINGS */
                rc = ERROR;
                break;
            }
            *(name++) = c;
            lastc1 = lastc2;
            lastc2 = c;

            rc = OK;
        }
        /* No more content to read for frame */
        else
        {
            rc = ERROR;
        }
    }
    *name = '\0';

    return rc;
}

/*****************************************************************************
*
* Function Name : GetAttrVal
* Description   : Attempts to read an attribute value from the content for a
*                 given frame. The attribute value may or may not be
*                 surrounded by single or double quotes. If the value is not
*                 surrounded by quotes then white space or an END_TAG
*                 character will terminate the value.
*
* Arguments     : IN:  frame - Pointer to frame
*                 OUT: value - Pointer to buffer to store attribute value.
*                              This buffer must be at least MAX_ATTR_VAL + 1
*                              bytes in size.
* Modifies      :
* Returns       : OK - If the attribute value was successfully read (this
*                      value may be an empty string)
*                 ERROR - If the value could not be read e.g. invalid syntax
*                         or if no more content to read immediately after
*                         attribute value.
*
*****************************************************************************/

static STATUS GetAttrVal(FRAME *frame, UBYTE *value)
{
    STATUS rc = ERROR;
    UBYTE c;
    UBYTE terminator;
    int i = 0;

    if(TRUE == GetCharacter(frame, &c))
    {
        if ((c == '\'') || (c == '\"'))
        {
            terminator = c;  /* look for matching quote style */

            while( (i++ < (MAX_ATTR_VAL - 1)) && 
                   (TRUE == GetCharacter(frame, &c))
                 )
            {
                if (c == terminator)
                {
                    rc = OK;
                    break;
                }
                /* If we encounter a right square bracket then we have encountered
                   invalid HTML so fail to get the attribute value. */
                else if (c == END_TAG)
                {
                    break;
                }
                else
                {
                    *(value++) = c;
                }
            }
        }
        else
        {
            ReturnCharacter(frame, c);  /* this is the first character of the real string */

            while( (i++ < (MAX_ATTR_VAL - 1)) &&
                   (TRUE == GetCharacter(frame, &c))
                 )
            {
                if (IS_WHITE_SPACE(c))
                {
                    EatWhiteSpace(frame);
                    rc = OK;
                    break;
                }
                else if (c == END_TAG)
                {
                    ReturnCharacter(frame, c);
                    rc = OK;
                    break;
                }
                else
                {
                    *(value++) = c;
                }
            }
        }
    }
    *value = '\0';

    return rc;
}
/*****************************************************************************
*
* Function Name : GetAttribute
* Description   : Attempts to read an attribute name and value pair from the
*                 content pointed to by the data pointer for a given frame.
*                 An empty string will be given for the value if the attribute
*                 has no value.
*
* Arguments     : IN: frame        - Pointer to frame
*                 IN: attrib_name  - Pointer to buffer to store attribute name
*                 IN: attrib_value - Pointer to buffer to store attribute
*                                    value
* Modifies      :
* Returns       : TRUE if an attribute was successfully read or FALSE
*                 otherwise
*
*****************************************************************************/

BOOLEAN GetAttribute(FRAME *frame, UBYTE *attrib_name, UBYTE *attrib_value)
{
    STATUS status;
    UBYTE c;
    EatWhiteSpace(frame);

	*attrib_value = '\0';
    
    status = GetName(frame, attrib_name, FALSE);

    /* If we have extracted an attribute name */
    if (status == OK)
    {
        EatWhiteSpace(frame);
        
        if (GetCharacter(frame, &c))
        {
            if (c == '=')
            {
			    EatWhiteSpace(frame);

                /* Attempt to get the attribute value. */
			    status = GetAttrVal(frame, attrib_value);

                /* If we have failed to process the attribute value then we must
                   have encountered some invalid HTML so raise an HTML tag error. */
                if (status == ERROR)
                {
#ifdef REPORT_WARNINGS
                    Browser_ReportWarning("Failed to get value of %s attribute (%s tag)\n", attrib_name, GetHTMLTagString(f_currentTagId));
#endif /* REPORT_WARNINGS */
                    Browser_ReportError(ERROR_HTML_TAG_ERROR, (UBYTE *)"Failed to get attribute value");
                }
            }
            else /* some attributes don't have a value */
            {
                ReturnCharacter(frame, c);
            }
        }
    }
    /* If we have encountered invalid HTML */
    else if (status == ERROR)
    {
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("Failed to get attribute name for %s tag\n", GetHTMLTagString(f_currentTagId));
#endif /* REPORT_WARNINGS */
        Browser_ReportError(ERROR_HTML_TAG_ERROR, (UBYTE *)"Failed to get attribute name");
    }

    return (status == OK) ? TRUE : FALSE;
}

/* read chars until the specified tag is found or end of object is reached*/
void EatToTag(FRAME *frame, UBYTE *tag)
{
    UBYTE cc;
    UBYTE *tagptr = tag;
    BOOLEAN bFinished = FALSE;
    
    do
    {
		if (GetCharacter(frame, &cc) == FALSE)
        {
            bFinished = TRUE;
        }
        else if (toupper(cc) == toupper(*tagptr))
        {
            if (tagptr == (tag+strlen((char *)tag)-1))
            {
                /* found tag */
                bFinished = TRUE;
            }
            else
            {
                tagptr++;
            }
        }
        else
        {
            tagptr = tag;
        }
    } while (!bFinished);
}

/*****************************************************************************
*
* Function Name : EatComment
* Description   : Moves the data pointer for a frame past any closing HTML
*                 comment of the form -->
*
* Parameters    : FRAME *
* Changes       : 
* Returns       : 
*
*****************************************************************************/
void EatComment(FRAME *frame)
{
	UBYTE c;
	USHORT hyphenCount = 0;
	BOOLEAN bDone = FALSE;

	do
	{
		/* Get the next character */
		if (GetCharacter(frame, &c) == TRUE)
		{
			if (c == '-')
			{
				++hyphenCount;
			}
			else if ((c == '>' && hyphenCount >= 2))
			{
				bDone = TRUE;
			}
			else
			{
				hyphenCount = 0;
			}
		}
		else
		{
			bDone = TRUE;
		}
	}
	while (!bDone);
}

/*****************************************************************************
*
* Function Name : CleanupHTML
* Description   : Cleans up any open HTML constructs such as forms and tables.
*                 This should be called after processing an HTML content
*                 object.
*
* Parameters    : 
* Changes       : 
* Returns       : 
*
*****************************************************************************/
static void CleanupHTML(void)
{
#ifdef FORMS_INCLUDED
    FORM_TAG current_form;
    
    current_form = GetCurrentForm();

    /* Closing form tag will have been omitted if we have a current form */
    if (current_form != NULL)
    {
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("Warning: Missing </FORM> tag\n");
#endif
        EndForm();
    }
#endif /* FORMS_INCLUDED */

    /* Close any open tables */
    CleanUpTables();
}

/*****************************************************************************
*
* Function Name : SetupHtmlParser
* Description   : Prepares the HTML parser for decoding HTML
*
* Parameters    :
* Changes       : f_bPauseHtmlDecode
* Returns       :
*
*****************************************************************************/
STATUS SetupHtmlParser(void)
{
    f_bPauseHtmlDecode = FALSE;

    return OK;
}

/*****************************************************************************
*
* Function Name : SetHtmlDecodePauseStatus
* Description   : Sets the HTML decode pause status. No HTML content will be
*                 processed whilst decode is paused.
*
* Parameters    : IN: bPause - Flag for indicating whether to pause all 
*                              decoding/parsing of HTML. Set to TRUE to pause
*                              or FALSE otherwise.
* Changes       :
* Returns       :
*
*****************************************************************************/
void SetHtmlDecodePauseStatus(BOOLEAN bPause)
{
    f_bPauseHtmlDecode = bPause;
}
