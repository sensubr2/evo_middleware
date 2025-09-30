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
*  Task/Module Name    :  Marquee (Scroller) Handler
*  File Name           :  marquee.c
*  Author              :  Steve Taylor
*
*  Description         :  This module handles the Marquee tag and the scrolling of the text
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.32.1.0  $$Author:   sujayb  $$Date:   Feb 09 2007 11:01:08  $
*
******************************************************************************/

#include <string.h>

#include "brow_cfg.h"

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"
#include "apigui.h"
#include "apigui32.h"
#include "apigfx.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"

#include "jsapi.h"
#include "apiofs.h"
#include "brow_lib.h"

#include "frame.h"
#include "browser.h"
#include "htmltag.h"

#include "css.h"
#include "actobj.h"
#include "form.h"
#include "table.h"
#include "fontman.h"
#include "charset.h"
#include "marquee.h"

extern UBYTE GetCurrentCharset(void);		/* From HTMLTEXT.c - surely this will be in APPMAN soon */

typedef struct tagMARQUEE			/* Pending marquee description */
{
	struct tagMARQUEE	*next;
	FRAME				*frame;
	USHORT				width;
	USHORT				height;
	USHORT				border;
	USHORT				scrollDelay;
	USHORT				scrollAmount;
	BOOLEAN				bRightToLeft;
	FONT_FORMAT_TRUECOLOUR fontFormat;
	BOOLEAN				bUnicode;
	USHORT				textLength;
	USHORT				bufferLength;
	UBYTE				*szText;
	TAG					tag;
} MARQUEE;

static
MARQUEE					*fMarquee		=	NULL;	/* List of marquees waiting for activation */

/**
 * Create an OSD object for the given Marquee description.
 */
static
TAG CreateMarqueeObject(FRAME *frame, MARQUEE *new_marquee)
{
    SHORT y_offset;
    USHORT height_offset = 0, width_offset=0;
    OSDOBJ_TRUECOLOUR_C mq_obj = { OSDOBJ_TYPE_GENERIC_TRUECOLOUR };
    OSDOBJFORMAT_TRUECOLOUR*normal_format;
	static OSDOBJFORMAT_TRUECOLOUR nohighlight[9];
	static OSDOBJFORMAT_TRUECOLOUR highlight[9];

    normal_format = GetCurrentObjectFormat();
    y_offset = ((SHORT)new_marquee->height - (SHORT)GetCurrentLineSpacing())/2;

    if (new_marquee->border)
	{
        height_offset += new_marquee->border;
		width_offset += new_marquee->border;
	}

    mq_obj.width = new_marquee->width + width_offset;
    mq_obj.height = new_marquee->height  + height_offset;
	if (g_bAnchorOn)
	{
		memcpy (&highlight[new_marquee->border], normal_format, sizeof (*normal_format));
		highlight[new_marquee->border].border_width = (UBYTE)new_marquee->border;
		mq_obj.format = &highlight[new_marquee->border];
	}
	else
	{
		memcpy (&nohighlight[new_marquee->border], normal_format, sizeof (*normal_format));
		nohighlight[new_marquee->border].border_width = (UBYTE)new_marquee->border;
		mq_obj.format = &nohighlight[new_marquee->border];
	}

    return( AddObject(&mq_obj, y_offset, IA_TEXT, TT_MARQUEE, new_marquee->border) );
}

/**
 * Create a marquee description and add to the pending list.
 */
STATUS Marquee_CreateMarquee(FRAME *frame, USHORT width, USHORT height, USHORT border,
							 USHORT scroll_delay, USHORT scroll_amount, BOOLEAN bRightToLeft)
{
	STATUS	rc		=		ERROR;

	MARQUEE	*m	=	(MARQUEE*)BROWSER_malloc( sizeof(MARQUEE) );
	if ( m!= NULL )
	{
		m->next			=	fMarquee;
		fMarquee		=	m;
		m->frame		=	frame;
        frame->bHasMarquee = TRUE;
		m->width		=	width;
		m->border		=	border;
		m->bRightToLeft	=	bRightToLeft;
		m->fontFormat	=	*GetCurrentFontFormat();

		m->scrollDelay	=	(USHORT)(scroll_delay);
		m->scrollAmount	=	(USHORT)scroll_amount;

		m->height		=	(USHORT)CalculateFontLineSpacing(&(m->fontFormat)) + (USHORT)(border*2);

		m->bUnicode		=	FALSE;
		m->textLength	=	0;
		m->bufferLength	=	0;
		m->szText		=	NULL;
		m->tag			=	CreateMarqueeObject( frame, m );
		rc = OK;
	}

	return rc;
}

/**
 * Decode and modify browser text string and associate with the last created marquee
 * description.
 */
STATUS Marquee_CurrentSetText(UBYTE *szText)
{
	MARQUEE *current_marquee = fMarquee;
	UBYTE *pline_buf = szText;
    STATUS status=ERROR;
    UBYTE *pAllocPreProcessedText=NULL;
    UBYTE *pAllocPostProcessedText=NULL;
	BROWSER_MODIFY_TEXT_BUFFER_FN PostModifyTextBufferFn = NULL;
	BROWSER_MODIFY_TEXT_BUFFER_FN PreModifyTextBufferFn = NULL;
	BOOLEAN bUnicodeText=FALSE;

    if (!current_marquee || !szText || !*szText)
    {
        return ERROR; /* ERROR! */
    }

	APPMGRGetTextModifiers(GetCurrentCharset(), &PreModifyTextBufferFn, &PostModifyTextBufferFn);

	if (PreModifyTextBufferFn)
	{
		USHORT process_len=0;

		if (APIStrLen(pline_buf, &process_len)==OK)
		{
			process_len = (USHORT)((process_len * 2) + 2); /* just in case it turns into Unicode... */
			pAllocPreProcessedText = BROWSER_malloc(process_len);
			if (pAllocPreProcessedText)
			{
				PreModifyTextBufferFn(pline_buf, pAllocPreProcessedText,
										process_len, GetCurrentRTLText());
				pline_buf = pAllocPreProcessedText;
			}
		}
	}

	if (*pline_buf==DVB_UNICODE_PRE)
	{
		bUnicodeText = TRUE;
	}

	if (PostModifyTextBufferFn)
	{
		if (((pline_buf[0]==DVB_UNICODE_PRE) && (pline_buf[1] || pline_buf[2])) || pline_buf[0])
		{
			USHORT post_process_len;

			if (APIStrLen(pline_buf, &post_process_len)==OK)
			{
				post_process_len+=2; /* to allow for space for DVB prefix and NULL */

				pAllocPostProcessedText = BROWSER_malloc(post_process_len);
				if (pAllocPostProcessedText)
				{
					if ( PostModifyTextBufferFn(pline_buf, pAllocPostProcessedText, post_process_len, GetCurrentRTLText()) == OK )
					{
						pline_buf = pAllocPostProcessedText;
					} else {
#ifdef REPORT_WARNINGS
                        Browser_ReportWarning("Marquee Text Failed to process. Could be too long (>510 characters)\n");
#endif
					}
				}
			}
		}
    }

	/* pline_buf is the marquee text */
    if(((pline_buf[0]==DVB_UNICODE_PRE) && (pline_buf[1] || pline_buf[2])) || pline_buf[0])
	{
		USHORT numBytes;
		BOOLEAN bConcatenate = FALSE;

		APIStrLen(pline_buf, &numBytes);

		if (current_marquee->szText)
		{
			numBytes += current_marquee->bufferLength;
			/* we already have allocated space for the NULL terminator */
			if (current_marquee->bUnicode)
			{
				numBytes -=2;
			}
			else
			{
				numBytes -=1;
			}

			current_marquee->szText = (UBYTE *)BROWSER_realloc(current_marquee->szText, numBytes);

			bConcatenate = TRUE;
		}
		else
		{
			current_marquee->szText = (UBYTE *)BROWSER_malloc(numBytes);
			bConcatenate = FALSE;
		}

		if (current_marquee->szText)
		{
			if (!bConcatenate)
			{
				memset(current_marquee->szText, 0, numBytes);
				APIStrnCpy(current_marquee->szText, pline_buf, numBytes);
			}
			else
			{
				APIStrCat(current_marquee->szText, pline_buf);
			}
            current_marquee->szText[numBytes-1] = '\0';
			if (bUnicodeText)
			{
				current_marquee->szText[numBytes-2] = '\0';
			}

			current_marquee->bUnicode = bUnicodeText;

			if (current_marquee->bUnicode)
			{
				current_marquee->textLength = (USHORT)((numBytes - 2) / 2); /* Exclude NULL - bytes/2 for chars */
			}
			else
			{
				current_marquee->textLength = (USHORT)(numBytes - 1); /* Exclude NULL */
			}
			current_marquee->bufferLength = numBytes;

			status = OK;
		}
		else
		{
			Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"Marquee_CurrentSetText: current_marquee->szText");

			fMarquee = fMarquee->next;

			BROWSER_free(current_marquee);
            current_marquee = NULL;
		}
	}

    if (pAllocPreProcessedText)
    {
        BROWSER_free(pAllocPreProcessedText);
        pAllocPreProcessedText = NULL;
    }
    if (pAllocPostProcessedText)
    {
        BROWSER_free(pAllocPostProcessedText);
        pAllocPostProcessedText = NULL;
    }

    return status;
}

/**
 * Called when the browser starts to process a page. Clear anything that was left in the
 * pending marquee description list. Called from the HTML parser for the <HTML> tag.
 */
void Marquee_StartHTML( void )
{
	while ( fMarquee != NULL )
	{
		MARQUEE	*n = fMarquee->next;

		if ( fMarquee->szText != NULL )
		{
			BROWSER_free( fMarquee->szText );
			BROWSER_free( fMarquee );
		}

		fMarquee = n;
	}
}

/**
 * Called when the browser hits the end of a page ( </HTML> tag ).
 * Walk the list of pending marquee objects and create a real running marquee for each one,
 * removing their pending data from the list as we go.
 */
void Marquee_EndHTML( void )
{
	while ( fMarquee != NULL )
	{
		STATUS	rc;
		ULONG	id;
		USHORT	x,y;
		MARQUEE	*n = fMarquee->next;

		if ( fMarquee->szText != NULL )
		{
			/* CQ20846 SK - Only ever add DVB Prefix if none exists already */
			if ( !DVB_PREFIX(fMarquee->szText[0]) )
			{
				UBYTE charSet = GetCurrentCharset();
				if ( charSet != CHARSET_ANSI )
				{
					fMarquee->szText	=	BROWSER_realloc( fMarquee->szText, fMarquee->bufferLength + 1 );
					if ( fMarquee->szText != NULL )
					{
						memmove( &(fMarquee->szText[1]), &(fMarquee->szText[0]), fMarquee->bufferLength );
						fMarquee->szText[0] = charSet;
					}
				}
			}
		}

		rc = APIGetOSDObjectPos(fMarquee->tag, &x, &y);
		if ( rc == OK )
		{
			rc = APIMarqueeCreateTrueColour(	tarea,
									x,
									y,
									fMarquee->width,
									fMarquee->height,
									fMarquee->szText,
									&(fMarquee->fontFormat),
									fMarquee->scrollAmount,
									(UBYTE)(( fMarquee->bRightToLeft == TRUE ) ? (UBYTE)(MARQUEE_MODE_LEFT | MARQUEE_MODE_SCROLL) : (UBYTE)(MARQUEE_MODE_RIGHT | MARQUEE_MODE_SCROLL)),
									fMarquee->scrollDelay,
									fMarquee->border,
									(ULONG)(fMarquee->frame),
									(ULONG*)&id );
		}
		if ( fMarquee->szText != NULL )
		{
			BROWSER_free( fMarquee->szText );
			BROWSER_free( fMarquee );
		}
		fMarquee = n;
	}
}

/**
 * Destroy all active marquee's on the given frame.
 */
void Marquee_DestroyFrame(FRAME *frame)
{
	APIMarqueeDestroyGroup( (ULONG)frame );
}
