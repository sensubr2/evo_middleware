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
*  Task/Module Name    :  HTML tag handler
*  File Name           :  htmltag.c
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
*  $Revision:   1.191.1.1  $$Author:   sujayb  $$Date:   Mar 07 2007 14:00:00  $
*
******************************************************************************/

#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>

#include "brow_cfg.h"

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"
#include "apiofs.h"
#include "apigui.h"
#include "apigui32.h"
#include "api_ieng.h"

#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"

#include "jsapi.h"

#include "brow_lib.h"

#include "contobj.h"
#include "frame.h"
#include "browser.h"
#include "bpalette.h"
#include "htmltag.h"
#include "link.h"
#include "image.h"
#include "bg_image.h"
#include "javascr.h"
#include "events.h"
#include "eventhdl.h"
#include "actobj.h"
#ifdef FORMS_INCLUDED
#include "form.h"
#endif
#include "htmltext.h"
#include "css.h"
#include "table.h"
#include "htmlpars.h"
#include "fontman.h"
#include "video.h"
#include "marquee.h"
#include "timer.h"
#include "page.h"
#include "hourglas.h"
#if API >= 40
#include "apihdtv.h"
#endif
#include "api_dvci.h"
#include "apiscrmn.h"

#define H1_TOP_SPACE ((USHORT)(GetCurrentLineSpacing()/2))
#define H1_BTM_SPACE ((USHORT)(GetCurrentLineSpacing()/2))
#define H2_TOP_SPACE ((USHORT)(GetCurrentLineSpacing()/2))
#define H2_BTM_SPACE ((USHORT)(GetCurrentLineSpacing()/2))
#define H3_TOP_SPACE ((USHORT)(GetCurrentLineSpacing()/4))
#define H3_BTM_SPACE ((USHORT)(GetCurrentLineSpacing()/4))
#define H4_TOP_SPACE ((USHORT)(GetCurrentLineSpacing()/4))
#define H4_BTM_SPACE ((USHORT)(GetCurrentLineSpacing()/4))
#define H5_TOP_SPACE ((USHORT)(GetCurrentLineSpacing()/4))
#define H5_BTM_SPACE ((USHORT)(GetCurrentLineSpacing()/4))
#define H6_TOP_SPACE ((USHORT)(GetCurrentLineSpacing()/4))
#define H6_BTM_SPACE ((USHORT)(GetCurrentLineSpacing()/4))

/* st250701 - cq2066 */
#define MAX_LIST_NESTING (5)			/* maximum number of indents for nested lists */
#define LIST_NESTING_INDENT_SPACE (2)	/* how many spaces to indent a nested list */
#define MAX_LIST_ORDER_CHARS (4)		/* max number of chars used for list order number including the trailing dot */
#define INVALID_LIST_ORDER_NUM	(0x7FFFFFFF)

/* Global Data */
BOOLEAN g_bAnchorOn=FALSE;
BOOLEAN g_bInBody=FALSE;
BOOLEAN g_bDrawListPrefix=FALSE;
BOOLEAN g_OSDResolution = FALSE;

/* st250701 - cq2066 */
static UBYTE f_ListNestingLevel=0;
static LONG f_ListOrderNum[MAX_LIST_NESTING]={0};

/* st250701 - cq2067 */
static UBYTE f_DefListNestingLevel=MAX_LIST_NESTING+1;

static UBYTE attrib_name[MAX_NAME+1];
static UBYTE attrib_value[MAX_ATTR_VAL+1];

/*static void StartStopVideo(FRAME *frame, UBYTE bg_colour, BOOLEAN background);*/
static void StartStopVideo(FRAME *frame, ULONG bg_colour, BOOLEAN background);
static STATUS HandleAllColumnTags( FRAME *frame, BOOLEAN group );
static STATUS HandleCellData(FRAME *frame, HTML_TAG htmlTag);
static STATUS IsHorizontalAlignment( HORIZONTAL_ALIGNMENT *align);
static STATUS HandleTagStyleOnly(FRAME *frame, HTML_TAG htmlTag, UBYTE *szTagName);
static USHORT GetImageBorderSize(UBYTE *szBorderSize);
static IMAGE_ALIGN GetImageAlignment(UBYTE *szAlign);
static void ProcessHTTPRefreshContent(FRAME *frame, UBYTE *szContent);

static STATUS HandleHeader(FRAME *frame, HTML_TAG html_tag, UBYTE *szTagName);
static STATUS HandleEndHeader(FRAME *frame, HTML_TAG html_tag);
static USHORT GetHeaderTopSpace(HTML_TAG html_tag);
static USHORT GetHeaderBtmSpace(HTML_TAG html_tag);

#if defined(HD_GRAPHICS)

static BOOLEAN GetOSDResolutionFlag( void );
static USHORT GetSDResolution( void );

#endif

#define ISTOPFRAME(target)  ((!target) || (target && *target && !strcmp((char *)target, "_top")))


#if defined(HD_GRAPHICS)
/* Added for CQ 278262 */
/* Set the OSD resolution flag. Currently this is set whenever Meta tag with OSDRESOLUTION is parsed */
static void SetOSDResolutionFlag(BOOLEAN flag)
{
	g_OSDResolution = flag;
}

/* Returns the OSD resolution flag */
static BOOLEAN GetOSDResolutionFlag( void )
{
	return g_OSDResolution;
}

/* Returns SD resolution NTSC or PAL according to the line standard */
static USHORT GetSDResolution( void )
{
	USHORT display_resln = WS_UNDEFINED;
    DEF_LINE_STD defLineStd;

    APIGetDefLineStandard(&defLineStd);
    if (defLineStd == dls_525_line)
    {
        display_resln = DR_720X480P;
    }
    else
    {
        display_resln = DR_720X576P;
    }

	return display_resln;
}

#endif

static STATUS TagHandleHTML(FRAME *frame)
{
	BOOLEAN bRTLText = GetCurrentRTLText();

    while (GetAttribute(frame, attrib_name, attrib_value))
    {
		if (!strcmp((char *)attrib_name, "DIR"))
		{
			bRTLText = (!strcmp("rtl", (char *)attrib_value) ? TRUE : FALSE);
		}
		else
		{
#ifdef REPORT_WARNINGS
			Browser_ReportWarning("HTML - Unsupported or duplicate attribute (%s)\n", attrib_name);
#endif
		}
	}

	PushRTLText(bRTLText);

	g_bInBody = FALSE;

	g_bDrawListPrefix=FALSE;
	f_ListNestingLevel=0;
	f_DefListNestingLevel=MAX_LIST_NESTING+1;

	/* Clear any pending marquees */
	Marquee_StartHTML();

    return OK;
}

static STATUS TagHandleEndHTML(FRAME *frame)
{
	PopRTLText();

	/* Create any pending marquees */
	Marquee_EndHTML();

    return OK;
}

static STATUS TagHandleHead(FRAME *frame)
{
    g_bInBody=FALSE;

#ifdef CSS_SUPPORTED
	/* Setup list for storing references to cascading style sheets */
	FreeCssRefList();
#endif

    return OK;
}

static STATUS TagHandleEndHead(FRAME *frame)
{
	STATUS status = OK;

#if defined(HD_GRAPHICS)
    /* Added for CQ 278262 */
    USHORT default_display_resln = WS_UNDEFINED;
    USHORT current_dispResln = WS_UNDEFINED;

#endif


#ifdef CSS_SUPPORTED
	/* Process any references to cascading style
	   sheets found in the document head */
	status = ProcessCssRefs(frame);
#endif

#if defined(HD_GRAPHICS)

	/* CQ 278262 - Set the OSD resolution to SD (default display resolution)      *
	 * if there is no meta tag in the HTML and the current HTML is the top frame. */
	if (ISTOPFRAME(frame->szName))
    {
#ifdef FEATURE_OVERLAY_APP
    /* Do not recreate the OSD in case of Overlay Application */
		if (Browser_IsOverlayApplication() == FALSE)
#endif /* FEATURE_OVERLAY_APP */
		{
			APIDavinci_GetInputResolution(&current_dispResln);
			default_display_resln = GetSDResolution();

			if (GetOSDResolutionFlag() == FALSE)
			{
				if (current_dispResln != default_display_resln)
				{
					APPMGRRecreateOsd(default_display_resln, &tarea, &bg_area);
					APIClearArea(tarea, 0);
					APIClearArea(bg_area, 0);
					APIShowArea(tarea, TRUE);
					Browser_Refresh_SetupOSD();
					/* Resize this frame according to the new margins */
					frame->rect.x_start = g_LeftMargin;
					frame->rect.y_start = g_TopMargin;
					frame->rect.width   = g_ActiveScreenWidth;
					frame->rect.height  = g_ActiveScreenHeight;
					InitLayout(frame);
				}
			}
			else
			{
				SetOSDResolutionFlag(FALSE);
			}
		}
	}

#endif

    return status;
}

#define ASCII_SHIFT ('A' - 'a')

/* Perform a caseless compare of the two characters. Return TRUE if
   the two characters are lexicographically equivalent */
static BOOLEAN charsEqual(UBYTE c1, UBYTE c2)
{
    BOOLEAN ret = FALSE;
    if (c1 == c2)
    {
        /* Chars are same (could be '1' == '1') */
        ret = TRUE;
    }
    else if ((c1 >= 'a') && (c1 <= 'z'))
    {
        /* Got lower case c1, c2 must be upper case if they are the same char */
        ret = (BOOLEAN)((c2-ASCII_SHIFT) == c1);
    }
    else if ((c1 >= 'A') && (c1 <= 'Z'))
    {
        /* Got upper case c1, c2 must be lower case if they are the same char */
        ret = (BOOLEAN)((c2+ASCII_SHIFT) == c1);
    }
    return ret;
}

/* Return a pointer to the value of a given attribute within the
   content specified, or NULL if not found
   IN  : content    The source string.
   IN  : attribute  The attribute to search for (e.g. "src")
   return : Pointer to the attributes value within the content string
*/
static UBYTE *FindAttributeValue(UBYTE *content, UBYTE *attribute)
{
    UBYTE   *ubpAttributeValue = NULL;
    BOOLEAN bFoundMatch;
    USHORT  content_index, attr_index;
    USHORT  attr_len;

    /* Search the string for the attribute name */
    content_index = 0;
    attr_index = 0;
    attr_len = (USHORT)strlen((char *)attribute);
    while ((content[content_index] != 0) && (attribute[attr_index] != 0))
    {
        if (charsEqual(content[content_index], attribute[0]))
        {
            /* The current char from the content string matches the first char from the
               attribute string. Now compare all the characters in the attribute string
               with characters form this point in the content string */
            bFoundMatch = TRUE;
            for (attr_index=0; attr_index < attr_len; attr_index++, content_index++)
            {
                if (!charsEqual(content[content_index], attribute[attr_index]))
                {
                    bFoundMatch = FALSE;
                    break;
                }
            }
            if (bFoundMatch)
            {
                /* Found the complete attribute string in the content string. However,
                   need to perform further checks that this is an attribute string and not
                   part of another string */
                while (IS_WHITE_SPACE(content[content_index]))
                {
                    content_index++;
                }
                if (content[content_index] != 0)
                {
                    /* Now look for the '=' */
                    if (content[content_index] == '=')
                    {
                        /* Skip the '=' */
                        content_index++;
                        if (content[content_index] != 0)
                        {
                            /* Found a valid attribute string (e.g. "SRC=").
                               Skip any white space following the '=' */
                            while (IS_WHITE_SPACE(content[content_index]))
                            {
                                content_index++;
                            }
                            /* Make sure that there is some value string following the
                               attribute string. */
                            if ((content[content_index] != 0) &&
                                (content[content_index] != ';'))
                            {
                                ubpAttributeValue = &content[content_index];
                            }
                            break;
                        }
                    }
                    else
                    {
                        /* Failed to find an '=' after something that looked like the
                           attribute string - reset the attribute search string index
                           in preparation for comparing the attribute string with the
                           next characters from the content string. */
                        attr_index = 0;
                    }
                }
            }
        }
        content_index++;
    }
    return ubpAttributeValue;
}

/* Parse an attribute=value string pair (ex. "src=hour.png; x=100; y=100; timeout=2")
   IN  : content    The source string.
   IN  : attribute  The attribute to search for (e.g. "SRC")
   OUT : value      Pointer to the output buffer
*/
static STATUS GetAttributeValue(UBYTE *content, UBYTE *attribute, UBYTE *value)
{
    STATUS status = ERROR;
    UBYTE  *ubpAttributeValue=NULL;
    if ((content != NULL) && (attribute != NULL) && (value != NULL))
    {
        ubpAttributeValue = FindAttributeValue(content, attribute);
        if (ubpAttributeValue != NULL)
        {
            /* Found the attribute string in the content string */
            /* Copy the value string to the output buffer up to the EOS or the
               attribute seperator (';') */
            while (!IS_WHITE_SPACE(*ubpAttributeValue) &&
                     (*ubpAttributeValue != 0) &&
                     (*ubpAttributeValue != (UBYTE)';'))
            {
                *value++ = *ubpAttributeValue++;
            }
            *value = 0; /* NULL terminate output string */
            status = OK;
        }
        else
        {
            /* Attribute not found in content string. not an error though */
        }
    }
    return status;
}

static STATUS TagHandleMeta(FRAME *frame)
{
    UBYTE   *szHTTPEquiv = NULL;
    UBYTE   *szContent = NULL;
    UBYTE   *szCharset = NULL;
    UBYTE   *szName = NULL;
    STATUS  ret_status = OK;

#if defined(HD_GRAPHICS)

    USHORT display_resln = WS_UNDEFINED;
    USHORT current_dispResln = WS_UNDEFINED;

#endif

    /* Get the tag attributes */
    while (GetAttribute(frame, attrib_name, attrib_value))
    {
        if ((szHTTPEquiv == NULL) && !strcmp((char *)attrib_name, "HTTP-EQUIV"))
        {
            szHTTPEquiv = BROWSER_malloc(strlen((char *)attrib_value) + 1);
            if (szHTTPEquiv)
            {
                strcpy((char *)szHTTPEquiv, (char *)attrib_value);
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE *)"TagHandleMeta: szHTTPEquiv");
            }
        }
        else if ((szContent == NULL) && !strcmp((char *)attrib_name, "CONTENT"))
        {
            szContent = BROWSER_malloc(strlen((char *)attrib_value) + 1);
            if (szContent)
            {
                strcpy((char *)szContent, (char *)attrib_value);
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE *)"TagHandleMeta: szContent");
            }
        }
        else if ((szContent == NULL) && !strcmp((char *)attrib_name, "NAME"))
        {
            szName = BROWSER_malloc(strlen((char *)attrib_value) + 1);
            if (szName)
            {
                strcpy((char *)szName, (char *)attrib_value);
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE *)"TagHandleMeta: szName");
            }
        }

#if defined(HD_GRAPHICS)

        else if(!strcmp((char *)attrib_name, "OSDRESOLUTION"))
        {
			if (ISTOPFRAME(frame->szName)) /* CQ 278262 */
			{
				SetOSDResolutionFlag(TRUE);
				StringToUpper(attrib_value);

				if(!strcmp((char *)attrib_value, "RESOLUTION_SD"))
				{
					display_resln = GetSDResolution(); /* CQ 278262 - set SD resolution according to the line standard */
				}
				else if(!strcmp((char *)attrib_value, "RESOLUTION_HD_1280X720"))
				{
					display_resln = DR_1280X720P;
				}

				if(WS_UNDEFINED != display_resln)
				{
					APIDavinci_GetInputResolution(&current_dispResln);

					if(current_dispResln != display_resln)
					{
						APPMGRRecreateOsd(display_resln, &tarea, &bg_area);
						APIClearArea(tarea, 0);
						APIClearArea(bg_area, 0);
						APIShowArea(tarea, TRUE);
						Browser_Refresh_SetupOSD();
						/* Resize this frame according to the new margins */
						frame->rect.x_start = g_LeftMargin;
						frame->rect.y_start = g_TopMargin;
						frame->rect.width   = g_ActiveScreenWidth;
						frame->rect.height  = g_ActiveScreenHeight;
						InitLayout(frame);
					}
				}
			}
#ifdef REPORT_WARNINGS
			else
			{
				Browser_ReportWarning("Ignoring meta tag OSDRESOLUTION. Valid only for page loaded onto _Top frame");/* CQ 278262 */
			}
#endif
        }

#endif  /* HD_GRAPHICS */

#ifdef REPORT_WARNINGS
        else
        {
			Browser_ReportWarning("HTML - Unsupported or duplicate attribute (%s)\n", attrib_name);
        }
#endif
    }

    /* Must have both an HTTP-EQUIV and CONTENT attribute */
    if (szHTTPEquiv && *szHTTPEquiv && szContent && *szContent)
    {
        /* Convert to upper case */
        StringToUpper(szHTTPEquiv);

        /* Character set specification */
        if (!strcmp((char *)szHTTPEquiv, "CONTENT-TYPE"))
        {
            /* Convert to upper case */
            StringToUpper(szContent);

            szCharset = (UBYTE *)strstr((char *)szContent, "CHARSET");
            if (szCharset)
            {
                szCharset = (UBYTE *)strchr((char *)szCharset, '=');

                if (szCharset)
                {
                    /* Position pointer to start of character set name */
                    do
                    {
                        ++szCharset;
                    }
                    while ((*szCharset != '\0') && IS_WHITE_SPACE(*szCharset));

                    if (*szCharset)
                    {
                        /* Right - we've found <META HTTP-EQUIV="Content-Type" CONTENT="... charset=xxx"> */
                        /* Check to see if the charset is one that we know - and whether it requires Unicode */
                        SetTextCharset(szCharset);
                    }
                }
            }
        }
        /* Auto updates */
        else if (!strcmp((char *)szHTTPEquiv, "AUTO-UPDATE"))
        {
            /* Convert to upper case */
            StringToUpper(szContent);

            if (!strcmp((char *)szContent, "ENABLED"))
            {
                /* If we are not already monitoring updates for this object */
                if (!frame->bMonitoringUpdates)
                {
                    /* Start monitoring */
                    StartMonitoringObjUpdates(frame);
                }
#ifdef REPORT_WARNINGS
                else
                {
                    Browser_ReportWarning("Already monitoring updates for object (%s)\n", frame->szSrc);
                }
#endif
            }
        }
        /* Page refresh */
        else if (!strcmp((char *)szHTTPEquiv, "REFRESH"))
        {
            ProcessHTTPRefreshContent(frame, szContent);
        }
        BROWSER_free(szHTTPEquiv);
        szHTTPEquiv = NULL;
        BROWSER_free(szContent);
        szContent = NULL;
    }
    /* Must have both a NAME and CONTENT attribute */
    else if ((szName!=NULL) && (szContent != NULL))
    {
        /* handle <META NAME="xyz" CONTENT="a=x; b=y"> */
        if ((*szName != '\0') && (*szContent != '\0'))
        {
            STATUS status;
            UBYTE *szValue;

            /* Convert to upper case */
            StringToUpper(szName);
            if (!strcmp((char *)szName, "HOURGLASS"))
            {
                USHORT x,y;
                UBYTE  timeout;
                /* malloc far more than we actually need. alternative is to
                   scan the string to calculate length of given attributes value */
                szValue = BROWSER_malloc(strlen((char *)szContent)+1);
                if (szValue != NULL)
                {
                    strcpy((char *)szValue, (char *)szContent);
                    StringToUpper(szValue);

                    if (!strcmp((char *)szValue, "DEFAULT"))
                    {
                        /* Got CONTENT="default" - revert to default hour glass bitmap */
                        APPMGRRevertToDefaultHourGlass();
                    }
                    else
                    {
                        *szValue = 0;
                        status = GetAttributeValue(szContent, (UBYTE *)"SRC", szValue);
                        if (status == OK)
                        {
                            if (strlen((char *)szValue) > 0)
                            {
			                    ret_status = LoadHourGlass(frame, szValue);
                            }
                        }
                        /* Get the current hour glass parameters and modify any
                           parameters that are specified. In this way, any parameters
                           that are not specified are not modified */
                        APPMGRGetHourGlassParameters(&x, &y, &timeout);
                        status = GetAttributeValue(szContent, (UBYTE *)"TIMEOUT", szValue);
                        if (status == OK)
                        {
			                timeout = (UBYTE)atoi((char *)szValue);
                        }
                        status = GetAttributeValue(szContent, (UBYTE *)"X", szValue);
                        if (status == OK)
                        {
			                x = (USHORT)atoi((char *)szValue);
                        }
                        status = GetAttributeValue(szContent, (UBYTE *)"Y", szValue);
                        if (status == OK)
                        {
			                y = (USHORT)atoi((char *)szValue);
                        }
                        APPMGRSetHourGlassParameters(x, y, timeout);
                    }
                    BROWSER_free (szValue);
                    szValue = NULL;
                }
                else
                {
                    Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleMeta: szValue");
                }
            }
            /* Safe area setup - only the top level frame can set this */
            else if (!strcmp((char *)szName, "SAFEAREA") && (frame->parent == NULL))
            {
                USHORT topMargin    = DEFAULT_TOP_MARGIN;
                USHORT bottomMargin = DEFAULT_BOTTOM_MARGIN;
                USHORT leftMargin   = DEFAULT_LEFT_MARGIN;
                USHORT rightMargin  = DEFAULT_LEFT_MARGIN;

                szValue = BROWSER_malloc(strlen((char *)szContent) + 1);

                if (szValue != NULL)
                {
                    strcpy((char *)szValue, (char *)szContent);
                    StringToUpper(szValue);

                    status = GetAttributeValue(szContent, (UBYTE *)"MARGIN-TOP", szValue);

                    if (status == OK)
                    {
                        topMargin = (USHORT)atoi((char *)szValue);
                    }

                    status = GetAttributeValue(szContent, (UBYTE *)"MARGIN-BOTTOM", szValue);

                    if (status == OK)
                    {
                        bottomMargin = (USHORT)atoi((char *)szValue);
                    }

                    status = GetAttributeValue(szContent, (UBYTE *)"MARGIN-LEFT", szValue);

                    if (status == OK)
                    {
                        leftMargin = (USHORT)atoi((char *)szValue);
                    }

                    status = GetAttributeValue(szContent, (UBYTE *)"MARGIN-RIGHT", szValue);

                    if (status == OK)
                    {
                        rightMargin = (USHORT)atoi((char *)szValue);
                    }
                    BROWSER_free (szValue);
                }

                /* Setup the OSD margins */
                status = SetupOsdMargins(topMargin, bottomMargin, leftMargin, rightMargin);

                if (status == OK)
                {
                    /* Resize this frame according to the new margins */
                    frame->rect.x_start = g_LeftMargin;
                    frame->rect.y_start = g_TopMargin;
                    frame->rect.width   = g_ActiveScreenWidth;
                    frame->rect.height  = g_ActiveScreenHeight;

                    /* Re-initialise the layout for this frame */
                    InitLayout(frame);
                }
            }
            else
            {
#ifdef REPORT_WARNINGS
			    Browser_ReportWarning("META - Unsupported name (%s)\n", szName);
#endif
            }
        }
        BROWSER_free(szName);
        szName = NULL;
        BROWSER_free(szContent);
        szContent = NULL;
    }
    return ret_status;
}

static STATUS TagHandleLink(FRAME *frame)
{
    STATUS status = OK;
    UBYTE *rel = NULL;
    UBYTE *src = NULL;
    UBYTE *href = NULL;
	UBYTE *type = NULL;
	UBYTE *media = NULL;
	UBYTE *useallcolors = NULL;

    while (GetAttribute(frame, attrib_name, attrib_value))
    {
		if(!strcmp((char *)attrib_name, "REL"))
		{
			StringToUpper( attrib_value );
            if (*attrib_value && rel==NULL)
            {
                rel=BROWSER_malloc(strlen((char *)attrib_value)+1);
                if (rel)
                {
                    strcpy((char *)rel, (char *)attrib_value);
                }
                else
                {
                    Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleLink: rel");
                }
            }
		}
		else if(!strcmp((char *)attrib_name, "SRC"))
		{
            if (*attrib_value && src==NULL)
            {
                src=BROWSER_malloc(strlen((char *)attrib_value)+1);
                if (src)
                {
                    strcpy((char *)src, (char *)attrib_value);
                }
                else
                {
                    Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleLink: src");
                }
            }
		}
		else if(!strcmp((char *)attrib_name, "HREF"))
		{
            if (*attrib_value && href==NULL)
            {
                href=BROWSER_malloc(strlen((char *)attrib_value)+1);
                if (href)
                {
                    strcpy((char *)href, (char *)attrib_value);
                }
                else
                {
                    Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleLink: href");
                }
            }
		}
		else if(!strcmp((char *)attrib_name, "TYPE"))
		{
			StringToUpper(attrib_value);
            if (*attrib_value && type==NULL)
            {
                type=BROWSER_malloc(strlen((char *)attrib_value)+1);
                if (type)
                {
                    strcpy((char *)type, (char *)attrib_value);
                }
                else
                {
                    Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleLink: type");
                }
            }
		}
		else if(!strcmp((char *)attrib_name, "MEDIA"))
		{
			StringToUpper(attrib_value);
            if (*attrib_value && media==NULL)
            {
                media=BROWSER_malloc(strlen((char *)attrib_value)+1);
                if (media)
                {
                    strcpy((char *)media, (char *)attrib_value);
                }
                else
                {
                    Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleLink: media");
                }
            }
		}
		else if(!strcmp((char *)attrib_name, "USEALLCOLORS"))
		{
			StringToUpper(attrib_value);
            if (*attrib_value && useallcolors==NULL)
            {
                useallcolors = BROWSER_malloc(strlen((char *)attrib_value)+1);
                if (useallcolors)
                {
                    strcpy((char *)useallcolors, (char *)attrib_value);
                }
                else
                {
                    Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleLink: useallcolors");
                }
            }
		}
#ifdef REPORT_WARNINGS
        else
        {
            Browser_ReportWarning("LINK - Unsupported or duplicate attribute (%s)\n", attrib_name);
        }
#endif
    }

    if (rel && *rel)
    {
        if (src && *src && !strcmp((char *)rel, "FONTDEF"))
        {
            status = Fontman_LoadFont(frame, src);
        }
        else if (href && *href && !strcmp((char *)rel, "NEXT"))
        {
            if (frame)
            {
                UBYTE newURL[MAX_HREF + 1];

                ResolveURL(frame, href, newURL);
                RequestPreloadObject(newURL);
            }
        }
        else if (href && *href && !strcmp((char *)rel, "PALETTE"))
        {
            if (frame)
            {
                /* Must be the top level frame to load a palette */
				if (frame->parent == NULL)
				{
					BOOLEAN allColors = FALSE;
					if((useallcolors != NULL) && (strcmp((const char *)useallcolors, "TRUE") == 0))
					{
						allColors = TRUE;
					}
					status = LoadPalette(frame, href, allColors);
				}
#ifdef REPORT_WARNINGS
				else
				{
					Browser_ReportWarning("LINK - Load palette not valid for child frames\n");
				}
#endif
            }
        }
#ifdef CSS_SUPPORTED
		/* store reference to cascading style sheet */
		else if (href && *href && !strcmp((char *)rel, "STYLESHEET") &&
			     type && *type && !strcmp((char *)type, "TEXT/CSS") &&
				 g_bInBody == FALSE)
		{
			StoreCssRef(href, media);
		}
#endif /* CSS_SUPPORTED */
    }

    if (rel)
    {
        BROWSER_free(rel);
        rel = NULL;
    }
    if (src)
    {
        BROWSER_free(src);
        src = NULL;
    }
    if (href)
    {
        BROWSER_free(href);
        href = NULL;
    }
	if (type)
	{
		BROWSER_free(type);
	}
	if (media)
	{
		BROWSER_free(media);
	}

    return(status);
}

/* Start or stop video decoding based on whether it is actually visible */
static void StartStopVideo(FRAME *frame, ULONG bg_colour, BOOLEAN background)
{
    if (!frame->parent)
    {
        if ((bg_colour!=TRANSP_COLOUR_INDEX) || background)
        {
            if (Video_IsShowingFullScreen())
            {
                Video_Hide(NULL);
            }
        }
    }
}

static STATUS TagHandleBody(FRAME *frame)
{
    ULONG bg_colour, text_colour, link_colour, alink_colour;
    UBYTE *background = NULL;
    UBYTE Translucency = 0xFF;
    STATUS status=OK;
	UBYTE *szClassName = NULL;
	UBYTE *szInlineStyle = NULL;
	BOOLEAN bRTLText = GetCurrentRTLText();
    BOOLEAN bNoVideoScale = FALSE;

    /* Flag that we are now in the HTML body */
    g_bInBody = TRUE;

    GetTextColours(&text_colour, &link_colour, &alink_colour, &bg_colour);

    /* Ignore BODY tag if in a page with a frameset defined */
    if (frame->child)
    {
        /* Just remove any attributes from the source buffer... */
        while (GetAttribute(frame, attrib_name, attrib_value))
        {
#ifdef CSS_SUPPORTED
			/* But we want to handle any class name */
			if(!strcmp((char *)attrib_name, "CLASS") && szClassName==NULL)
			{
				szClassName = BROWSER_malloc(strlen((char *)attrib_value)+1);
				if (szClassName)
				{
					strcpy((char *)szClassName, (char *)attrib_value);
				}
				else
				{
					Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleBody: szClassName");
				}
			}
			else if(!strcmp((char *)attrib_name, "STYLE") && szInlineStyle==NULL)
			{
				szInlineStyle = BROWSER_malloc(strlen((char *)attrib_value)+1);
				if (szInlineStyle)
				{
					strcpy((char *)szInlineStyle, (char *)attrib_value);
				}
				else
				{
					Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleBody: szInlineStyle");
				}
			}
#endif /* CSS_SUPPORTED */
        }
        /* ... and chomp our way through the invalid BODY section */
        EatToTag(frame, (UBYTE *)"</BODY>");
    }
    else
    {
        while (GetAttribute(frame, attrib_name, attrib_value))
        {
		    if(!strcmp((char *)attrib_name, "BGCOLOR"))
		    {
				bg_colour = ColourStringToTrueColour( attrib_value );
		    }
		    else if(!strcmp((char *)attrib_name, "TEXT"))
		    {
				text_colour = ColourStringToTrueColour( attrib_value );
		    }
		    else if(!strcmp((char *)attrib_name, "LINK"))
		    {
				link_colour = ColourStringToTrueColour( attrib_value );
		    }
		    else if(!strcmp((char *)attrib_name, "ALINK"))
		    {
				alink_colour  = ColourStringToTrueColour( attrib_value );
		    }
		    else if(!strcmp((char *)attrib_name, "VLINK"))
		    {
			    /* Ignore */
		    }
		    else if(!strcmp((char *)attrib_name, "TOPMARGIN"))
		    {
			    /* Ignore */
		    }
		    else if(!strcmp((char *)attrib_name, "LEFTMARGIN"))
		    {
			    /* Ignore */
		    }
		    else if(!strcmp((char *)attrib_name, "BACKGROUND"))
		    {
                if (*attrib_value && background==NULL)
                {
                    background=BROWSER_malloc(strlen((char *)attrib_value)+1);
                    if (background)
                    {
                        strcpy((char *)background, (char *)attrib_value);
                    }
                    else
                    {
                        Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleBody: background");
                    }
                }
		    }
		    else if(!strcmp((char *)attrib_name, "TRANSPARENCY"))
		    {
                /* Transparency tag is 0-100(transparent) and translucency is 0-255(opaque) */
                /* so we convert between the two.                                           */
			    Translucency = (UBYTE)(((100 -  (UBYTE)atoi((char *)attrib_value)) * 255) / 100);
		    }
            /* Check for onXXX event handler */
            else if((strlen((char *)attrib_name)>2) && attrib_name[0]=='O' && attrib_name[1]=='N')
            {
                AddBrowserCapturedEventToList(attrib_name, attrib_value, &frame->javascriptCapturedEvents);
            }
            else if (!strcmp((char *)attrib_name, "NOVIDEOSCALE"))
            {
                bNoVideoScale = TRUE;
            }
#ifdef CSS_SUPPORTED
            else if(!strcmp((char *)attrib_name, "CLASS") && szClassName==NULL)
			{
				szClassName = BROWSER_malloc(strlen((char *)attrib_value)+1);
				if (szClassName)
				{
					strcpy((char *)szClassName, (char *)attrib_value);
				}
				else
				{
					Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleBody: szClassName");
				}
			}
			else if(!strcmp((char *)attrib_name, "STYLE") && szInlineStyle==NULL)
			{
				szInlineStyle = BROWSER_malloc(strlen((char *)attrib_value)+1);
				if (szInlineStyle)
				{
					strcpy((char *)szInlineStyle, (char *)attrib_value);
				}
				else
				{
					Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleBody: szInlineStyle");
				}
			}
#endif /* CSS_SUPPORTED */
			else if (!strcmp((char *)attrib_name, "DIR"))
			{
				bRTLText = (!strcmp("rtl", (char *)attrib_value) ? TRUE : FALSE);
			}
#ifdef REPORT_WARNINGS
            else
            {
                Browser_ReportWarning("BODY - Unsupported or duplicate attribute (%s)\n", attrib_name);
            }
#endif
	    }

        if (frame->javascriptCapturedEvents)
        {
            if (!frame->jsobjWindow)
            {
                CreateJSWindowObject(g_JavascriptContext, frame);
            }
            CompileBrowserCapturedEvents(g_JavascriptContext, frame->jsobjWindow, frame->javascriptCapturedEvents);
        }

        if (Translucency != 0xFF)
        {

         CreateTranslucentEntry(Translucency, NearestColourRGBA((UBYTE)((bg_colour >>16)&0xff),(UBYTE)((bg_colour >>8)&0xff),(UBYTE)((bg_colour )&0xff),(UBYTE)((bg_colour >>24)&0xff)));

		 bg_colour = (bg_colour & 0x00ffffff);
         bg_colour |=  ( (ULONG) Translucency) << 24;
        }

		/* Register any colours specified and set the HTML style */
	    RegisterTextColours(text_colour, link_colour, alink_colour, bg_colour);
		PushRTLText(bRTLText);
		SetHtmlStyle(HTML_TAG_BODY, szClassName, szInlineStyle);

        /* Get the actual colours that have been set on the HTML style stack */
		GetTextColours(&text_colour, &link_colour, &alink_colour, &bg_colour);

	    /* Set the frame colours */
		SetFrameColours(frame, bg_colour, text_colour, link_colour, alink_colour); /* set these into this frame for storage */

        if (background)
        {
            /* Set an input video window to match the size and position of this
               frame if we are not scaling fullscreen video to fit within this frame */
            if (bNoVideoScale)
            {
                Video_SetInputWindowFrame(frame);
            }

            /* request that the background image be loaded and delay further parsing of the HTML */
            /* The video status is changed in the BG_Image processing. */
            status = BgImage_LoadBackgroundImage(frame, background);
            BROWSER_free(background);
            background = NULL;
        }
        else
        {
            ClearPage(frame->bg_colour, TRUE);
            /* FALSE - no background image. */
            StartStopVideo(frame, frame->bg_colour, FALSE);
            APPMGRRestoreUserMuteStatusIfRequired();
        }
    }

#ifdef CSS_SUPPORTED
	if (szClassName)
	{
		BROWSER_free(szClassName);
		szClassName = NULL;
	}
	if (szInlineStyle)
	{
		BROWSER_free(szInlineStyle);
		szInlineStyle = NULL;
	}
#endif /* CSS_SUPPORTED */

    return status;
}

static STATUS TagHandleEndBody(FRAME *frame)
{
    if (!AtStartOfLine())
    {
        NewLine(0);
    }
    g_bInBody=FALSE;

	PopRTLText();
    return OK;
}

static STATUS TagHandleTitle(FRAME *frame)
{
    EatToTag(frame, (UBYTE *)"</TITLE>");
    return OK;
}

/* This should never be called with valid HTML as TagHandleTitle will swallow the tag itself... */
static STATUS TagHandleEndTitle(FRAME *frame)
{
    return OK;
}

static STATUS TagHandleBase(FRAME *frame)
{
	while (GetAttribute(frame, attrib_name, attrib_value))
	{
		if (!strcmp((char *)attrib_name, "HREF"))
		{
			/* Not in the document body (i.e. we are in the document head)
			   and we have a frame reference */
			if (!g_bInBody && frame)
			{
				/* Free any existing base URI */
				if (frame->szBaseURI)
				{
					BROWSER_free(frame->szBaseURI);
					frame->szBaseURI = NULL;
				}

				/* Store this base URI */
				frame->szBaseURI = BROWSER_malloc(strlen((char *)attrib_value) + 1);
				if (frame->szBaseURI)
				{
					strcpy((char *)frame->szBaseURI, (char *)attrib_value);
				}
				else
				{
					Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleBase: frame->szBaseURI");
				}
			}
		}
#ifdef REPORT_WARNINGS
		else
		{
			Browser_ReportWarning("BASE - Unsupported attribute (%s)\n", attrib_name);
		}
#endif
	}
    return OK;
}

static STATUS TagHandleFrameset(FRAME *frame)
{
    FRAME_DIRECTION fd=FD_COLS;
    BOOLEAN bFrameOK=FALSE;
    UBYTE *splitlist=NULL;
    ULONG bg_colour, text_colour, link_colour, alink_colour;
    BOOLEAN bSetBGColour=FALSE;
    UBYTE *background = NULL;
    UBYTE Translucency = 0xFF;
    STATUS status=OK;
    BOOLEAN bNoVideoScale = FALSE;

    GetTextColours(&text_colour, &link_colour, &alink_colour, &bg_colour);

    while (GetAttribute(frame, attrib_name, attrib_value))
    {
        /* Note: BGCOLOR on a FRAME tag is a non-standard attribute, but kinda useful in the STB... */
		if(!strcmp((char *)attrib_name, "BGCOLOR"))
		{
			bg_colour = ColourStringToTrueColour( attrib_value );
            bSetBGColour=TRUE;
		}
        else if(!strcmp((char *)attrib_name, "COLS") && splitlist==NULL)
        {
            /* Ignore values of "*" */
			if (*attrib_value && strcmp((char *)attrib_value, "*"))
            {
                bFrameOK=TRUE;
                fd = FD_COLS;
                splitlist=BROWSER_malloc(strlen((char *)attrib_value)+1);
                if (splitlist)
                {
                    strcpy((char *)splitlist, (char *)attrib_value);
                }
                else
                {
                    Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleFrameset: cols splitlist");
                }
            }
        }
        else if(!strcmp((char *)attrib_name, "ROWS") && splitlist==NULL)
        {
			/* Ignore a value of just "*" */
            if (*attrib_value && strcmp((char *)attrib_value, "*"))
            {
                bFrameOK=TRUE;
                fd = FD_ROWS;
                splitlist=BROWSER_malloc(strlen((char *)attrib_value)+1);
                if (splitlist)
                {
                    strcpy((char *)splitlist, (char *)attrib_value);
                }
                else
                {
                    Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleFrameset: rows splitlist");
                }
            }
        }
		else if(!strcmp((char *)attrib_name, "BACKGROUND"))
		{
            if (*attrib_value && background==NULL)
            {
                background=BROWSER_malloc(strlen((char *)attrib_value)+1);
                if (background)
                {
                    strcpy((char *)background, (char *)attrib_value);
                }
                else
                {
                    Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleFrameset: background");
                }
            }
		}
		else if(!strcmp((char *)attrib_name, "TRANSPARENCY"))
		{
            /* Transparency tag is 0-100(transparent) and translucency is 0-255(opaque) */
            /* so we convert between the two.                                           */
			Translucency = (UBYTE)(((100 -  (UBYTE)atoi((char *)attrib_value)) * 255) / 100);
		}
        /* Check for onXXX event handler */
        else if((strlen((char *)attrib_name)>2) && attrib_name[0]=='O' && attrib_name[1]=='N')
        {
            AddBrowserCapturedEventToList(attrib_name, attrib_value, &frame->javascriptCapturedEvents);
        }
		else if(!strcmp((char *)attrib_name, "FRAMESPACING"))
		{
            /* Ignore */
		}
		else if(!strcmp((char *)attrib_name, "FRAMEBORDER"))
		{
            /* Ignore */
		}
		else if(!strcmp((char *)attrib_name, "BORDER"))
		{
            /* Ignore */
		}
        else if (!strcmp((char *)attrib_name, "NOVIDEOSCALE"))
        {
            bNoVideoScale = TRUE;
        }
#ifdef REPORT_WARNINGS
        else
        {
            Browser_ReportWarning("FRAMESET - Unsupported or duplicate attribute (%s)\n", attrib_name);
        }
#endif
    }

    if (splitlist && bFrameOK)
    {
        FrameSet(frame, fd, splitlist);
        BROWSER_free(splitlist);
		splitlist = NULL;

        if (frame->javascriptCapturedEvents)
        {
            if (!frame->jsobjWindow)
            {
                CreateJSWindowObject(g_JavascriptContext, frame);
            }
            CompileBrowserCapturedEvents(g_JavascriptContext, frame->jsobjWindow, frame->javascriptCapturedEvents);
        }
		/* Default the top frame colour to transp if this is the first frameset in the current frame */
		if (!bSetBGColour && !frame->parent && (frame->level<=1))
		{
			bg_colour=TRANSP_COLOUR_INDEX;
			bSetBGColour=TRUE;
		}

        if (bSetBGColour)
        {
            if (Translucency != 0xFF)
            {

             CreateTranslucentEntry(Translucency, NearestColourRGBA((UBYTE)((bg_colour >>16)&0xff),(UBYTE)((bg_colour >>8)&0xff),(UBYTE)((bg_colour )&0xff),(UBYTE)((bg_colour >>24)&0xff)));
			 bg_colour = (bg_colour & 0x00ffffff);
             bg_colour |=  (ULONG)Translucency << 24;
            }

            SetFrameColours(frame, bg_colour, text_colour, link_colour, alink_colour); /* set these into this frame for storage */

            if (background)
            {
                /* Set an input video window to match the size and position of this
                   frame if we are not scaling fullscreen video to fit within this frame */
                if (bNoVideoScale)
                {
                    Video_SetInputWindowFrame(frame);
                }

                /* request that the background image be loaded and delay further parsing of the HTML */
                status = BgImage_LoadBackgroundImage(frame, background);
                BROWSER_free(background);
				background = NULL;
            }
            else
            {
                ClearPage(frame->bg_colour, TRUE);
            }

            StartStopVideo(frame, frame->bg_colour, (background ? TRUE : FALSE));
        }
    }

    if (splitlist)
    {
        BROWSER_free(splitlist);
        splitlist = NULL;
    }
    if (background)
    {
        BROWSER_free(background);
        background = NULL;
    }

    return(status);
}

static STATUS TagHandleEndFrameset(FRAME *frame)
{
	EndFrameSet(frame);
    return OK;
}

static STATUS TagHandleFrame(FRAME *frame)
{
    UBYTE *src=NULL;
    UBYTE *name = NULL;

    UBYTE full_url[MAX_HREF + 1];

    while (GetAttribute(frame, attrib_name, attrib_value))
    {
        if(!strcmp((char *)attrib_name, "NAME") && name==NULL)
        {
            name = BROWSER_malloc(strlen((char *)attrib_value)+1);
            if (name)
            {
        	    strcpy((char *)name, (char *)attrib_value);
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleFrame: name");
            }
        }
        else if(!strcmp((char *)attrib_name, "SRC") && src==NULL)
        {
            src = BROWSER_malloc(strlen((char *)attrib_value)+1);
            if (src)
            {
        	    strcpy((char *)src, (char *)attrib_value);
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleFrame: src");
            }
        }
		else if(!strcmp((char *)attrib_name, "SCROLLING"))
		{
            /* Ignore */
		}
		else if(!strcmp((char *)attrib_name, "NORESIZE"))
		{
            /* Ignore */
		}
		else if(!strcmp((char *)attrib_name, "MARGINWIDTH"))
		{
            /* Ignore */
		}
		else if(!strcmp((char *)attrib_name, "MARGINHEIGHT"))
		{
            /* Ignore */
		}
#ifdef REPORT_WARNINGS
        else
        {
            Browser_ReportWarning("FRAME - Unsupported or duplicate attribute (%s)\n", attrib_name);
        }
#endif
    }

    if (src)
    {
        ResolveURL(frame, src, full_url);

        AddFrame(NULL, frame, (name ? name : (UBYTE *)"__NAME"), full_url);

        BROWSER_free(src);
        src = NULL;
        if (name)
        {
            BROWSER_free(name);
            name = NULL;
        }
    }
    return OK;
}

static STATUS TagHandleNoFrames(FRAME *frame)
{
    EatToTag(frame, (UBYTE *)"</NOFRAMES>");
    return OK;
}

/* This should never be called with valid HTML as TagHandleNoFrames will swallow the tag itself... */
static STATUS TagHandleEndNoFrames(FRAME *frame)
{
    return OK;
}

static STATUS TagHandleAnchor(FRAME *frame)
{
    UBYTE *href=NULL;
    UBYTE *target=NULL;
    UBYTE *id=NULL;
    BOOLEAN bSelected = FALSE;
	UBYTE *szClassName = NULL;
	UBYTE *szInlineStyle = NULL;
	BOOLEAN bRTLText = GetCurrentRTLText();

    JAVASCRIPT_CAPTURED_EVENTS *javascriptCapturedEvents = NULL;

    if (g_bInBody && !AtEndOfPage())
    {
        while (GetAttribute(frame, attrib_name, attrib_value))
        {
            if(!strcmp((char *)attrib_name, "HREF"))
            {
                if (href==NULL)
                {
                    href = BROWSER_malloc(strlen((char *)attrib_value)+1);
                    if (href)
                    {
                        strcpy((char *)href, (char *)attrib_value);
                    }
                    else
                    {
                        Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleAnchor: href");
                    }
                }
            }
            else if(!strcmp((char *)attrib_name, "TARGET"))
            {
                if (target==NULL)
                {
                    target = BROWSER_malloc(strlen((char *)attrib_value)+1);
                    if (target)
                    {
                        strcpy((char *)target, (char *)attrib_value);
                    }
                    else
                    {
                        Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleAnchor: target");
                    }
                }
            }
            else if((!strcmp((char *)attrib_name, "NAME")) || (!strcmp((char *)attrib_name, "ID")))
            {
                if (id==NULL)
                {
                    id = BROWSER_malloc(strlen((char *)attrib_value)+1);
                    if (id)
                    {
                        strcpy((char *)id, (char *)attrib_value);
                    }
                    else
                    {
                        Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleAnchor: id");
                    }
                }
            }
#ifdef CSS_SUPPORTED
			else if(!strcmp((char *)attrib_name, "CLASS") && szClassName==NULL)
			{
				szClassName = BROWSER_malloc(strlen((char *)attrib_value)+1);
				if (szClassName)
				{
					strcpy((char *)szClassName, (char *)attrib_value);
				}
				else
				{
					Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleAnchor: szClassName");
				}
			}
			else if(!strcmp((char *)attrib_name, "STYLE") && szInlineStyle==NULL)
			{
				szInlineStyle = BROWSER_malloc(strlen((char *)attrib_value)+1);
				if (szInlineStyle)
				{
					strcpy((char *)szInlineStyle, (char *)attrib_value);
				}
				else
				{
					Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleAnchor: szInlineStyle");
				}
			}
#endif /* CSS_SUPPORTED */
            else if(!strcmp((char *)attrib_name, "SELECTED"))
            {
                bSelected = TRUE;
            }
            /* Check for onXXX event handler */
            else if((strlen((char *)attrib_name)>2) && attrib_name[0]=='O' && attrib_name[1]=='N')
            {
                AddBrowserCapturedEventToList(attrib_name, attrib_value, &javascriptCapturedEvents);
            }
			else if (!strcmp((char *)attrib_name, "DIR"))
			{
				bRTLText = (!strcmp("rtl", (char *)attrib_value) ? TRUE : FALSE);
			}
#ifdef REPORT_WARNINGS
            else
            {
                Browser_ReportWarning("A - Unsupported or duplicate attribute (%s)\n", attrib_name);
            }
#endif
        }

        if(href)
        {
            AddLink(frame, href, target, id, javascriptCapturedEvents, bSelected);
            g_bAnchorOn = TRUE;
			PushRTLText(bRTLText);
            SetHtmlStyle(HTML_TAG_ANCHOR, szClassName, szInlineStyle);
        }
    }
    else
    {
        /* Otherwise, anchor not allowed as off screen - just eat up the relevant HTML */
        EatToTag(frame, (UBYTE *)"</A>");
    }

    if (href)
    {
        BROWSER_free(href);
        href = NULL;
    }
    if (id)
    {
        BROWSER_free(id);
        id = NULL;
    }
    if (target)
    {
        BROWSER_free(target);
        target = NULL;
    }
#ifdef CSS_SUPPORTED
	if (szClassName)
	{
		BROWSER_free(szClassName);
		szClassName = NULL;
	}
	if (szInlineStyle)
	{
		BROWSER_free(szInlineStyle);
		szInlineStyle = NULL;
	}
#endif /* CSS_SUPPORTED */
    return OK;
}

static STATUS TagHandleEndAnchor(FRAME *frame)
{
	ActivateCurrentLink();
    g_bAnchorOn = FALSE;
	PopRTLText();
    PrevHtmlStyle();
    return OK;
}

static STATUS TagHandleAbbreviation(FRAME *frame)
{
    HandleTagStyleOnly(frame, HTML_TAG_ABBREVIATION, (UBYTE *)"ABBR");
	return OK;
}

static STATUS TagHandleEndAbbreviation(FRAME *frame)
{
	PopRTLText();
    PrevHtmlStyle();
	return OK;
}

static STATUS TagHandleSGMLComment(FRAME *frame)
{
    EatComment(frame);
    return OK;
}

static STATUS TagHandleComment(FRAME *frame)
{
    EatToTag(frame, (UBYTE *)"</COMMENT>");
    return OK;
}

static STATUS TagHandleDoctype(FRAME *frame) /* not full implementation */
{
    EatToEndTag(frame);
    return OK;
}

static STATUS HandleHeader(FRAME *frame, HTML_TAG html_tag, UBYTE *szTagName)
{
	BOOLEAN bRTLText = GetCurrentRTLText();
    HORIZONTAL_ALIGNMENT align = GetCurrentAlignment();
	UBYTE *szClassName = NULL;
	UBYTE *szInlineStyle = NULL;

    while (GetAttribute(frame, attrib_name, attrib_value))
    {
#ifdef CSS_SUPPORTED
		if(!strcmp((char *)attrib_name, "CLASS") && szClassName==NULL)
		{
			szClassName = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szClassName)
			{
				strcpy((char *)szClassName, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"HandleHeader: szClassName");
			}
		}
        else if(!strcmp((char *)attrib_name, "STYLE") && szInlineStyle==NULL)
		{
			szInlineStyle = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szInlineStyle)
			{
				strcpy((char *)szInlineStyle, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"HandleHeader: szInlineStyle");
			}
		}
        else
#endif /* CSS_SUPPORTED */
		if (!strcmp((char *)attrib_name, "DIR"))
		{
			bRTLText = (!strcmp("rtl", (char *)attrib_value) ? TRUE : FALSE);
		}
		else if (IsHorizontalAlignment( &align ) != OK)
        {
#ifdef REPORT_WARNINGS
            Browser_ReportWarning("%s - Unsupported or duplicate attribute (%s)\n", szTagName, attrib_name);
#endif
        }
    }

	PushRTLText(bRTLText);
	PushAlignment( align );
	SetHtmlStyle(html_tag, szClassName, szInlineStyle);

#ifdef CSS_SUPPORTED
	if (szClassName)
	{
		BROWSER_free(szClassName);
		szClassName = NULL;
	}
	if (szInlineStyle)
	{
		BROWSER_free(szInlineStyle);
		szInlineStyle = NULL;
	}
#endif /* CSS_SUPPORTED */
    if (!AtStartOfLine())
    {
        NewLine(GetHeaderTopSpace(html_tag));
    }
    return(OK);
}

static STATUS HandleEndHeader(FRAME *frame, HTML_TAG html_tag)
{
	PopRTLText();
    PopAlignment();
    PrevHtmlStyle();
    NewLine(GetHeaderBtmSpace(html_tag));
    return OK;
}

static USHORT GetHeaderTopSpace(HTML_TAG html_tag)
{
	USHORT space=0;
	switch(html_tag)
	{
		case HTML_TAG_H1:
			space = H1_TOP_SPACE;
			break;
		case HTML_TAG_H2:
			space = H2_TOP_SPACE;
			break;
		case HTML_TAG_H3:
			space = H3_TOP_SPACE;
			break;
		case HTML_TAG_H4:
			space = H4_TOP_SPACE;
			break;
		case HTML_TAG_H5:
			space = H5_TOP_SPACE;
			break;
		case HTML_TAG_H6:
		default:
			space = H6_TOP_SPACE;
			break;
	}
	return(space);
}

static USHORT GetHeaderBtmSpace(HTML_TAG html_tag)
{
	USHORT space=0;
	switch(html_tag)
	{
		case HTML_TAG_H1:
			space = H1_BTM_SPACE;
			break;
		case HTML_TAG_H2:
			space = H2_BTM_SPACE;
			break;
		case HTML_TAG_H3:
			space = H3_BTM_SPACE;
			break;
		case HTML_TAG_H4:
			space = H4_BTM_SPACE;
			break;
		case HTML_TAG_H5:
			space = H5_BTM_SPACE;
			break;
		case HTML_TAG_H6:
		default:
			space = H6_BTM_SPACE;
			break;
	}
	return(space);
}

static STATUS TagHandleHeader1(FRAME *frame)
{
	return(HandleHeader(frame, HTML_TAG_H1, (UBYTE*)"H1"));
}

static STATUS TagHandleEndHeader1(FRAME *frame)
{
	return(HandleEndHeader(frame, HTML_TAG_H1));
}

static STATUS TagHandleHeader2(FRAME *frame)
{
	return(HandleHeader(frame, HTML_TAG_H2, (UBYTE*)"H2"));
}

static STATUS TagHandleEndHeader2(FRAME *frame)
{
	return(HandleEndHeader(frame, HTML_TAG_H2));
}

static STATUS TagHandleHeader3(FRAME *frame)
{
	return(HandleHeader(frame, HTML_TAG_H3, (UBYTE*)"H3"));
}

static STATUS TagHandleEndHeader3(FRAME *frame)
{
	return(HandleEndHeader(frame, HTML_TAG_H3));
}

static STATUS TagHandleHeader4(FRAME *frame)
{
	return(HandleHeader(frame, HTML_TAG_H4, (UBYTE*)"H4"));
}

static STATUS TagHandleEndHeader4(FRAME *frame)
{
	return(HandleEndHeader(frame, HTML_TAG_H4));
}

static STATUS TagHandleHeader5(FRAME *frame)
{
	return(HandleHeader(frame, HTML_TAG_H5, (UBYTE*)"H5"));
}

static STATUS TagHandleEndHeader5(FRAME *frame)
{
	return(HandleEndHeader(frame, HTML_TAG_H5));
}

static STATUS TagHandleHeader6(FRAME *frame)
{
	return(HandleHeader(frame, HTML_TAG_H6, (UBYTE*)"H6"));
}

static STATUS TagHandleEndHeader6(FRAME *frame)
{
	return(HandleEndHeader(frame, HTML_TAG_H6));
}

static STATUS TagHandleStrong(FRAME *frame)
{
	return(HandleTagStyleOnly(frame, HTML_TAG_STRONG, (UBYTE*)"STRONG"));
}

static STATUS TagHandleEndStrong(FRAME *frame)
{
	PopRTLText();
    PrevHtmlStyle();
    return OK;
}

static STATUS TagHandleSubscript(FRAME *frame)
{
    HandleTagStyleOnly(frame, HTML_TAG_SUBSCRIPT, (UBYTE *)"SUB");
	return OK;
}

static STATUS TagHandleEndSubscript(FRAME *frame)
{
	PopRTLText();
    PrevHtmlStyle();
	return OK;
}

static STATUS TagHandleSuperscript(FRAME *frame)
{
    HandleTagStyleOnly(frame, HTML_TAG_SUPERSCRIPT, (UBYTE *)"SUP");
	return OK;
}

static STATUS TagHandleEndSuperscript(FRAME *frame)
{
	PopRTLText();
    PrevHtmlStyle();
	return OK;
}

static STATUS TagHandleTeletype(FRAME *frame)
{
	return(HandleTagStyleOnly(frame, HTML_TAG_TELETYPE, (UBYTE*)"TT"));
}

static STATUS TagHandleEndTeletype(FRAME *frame)
{
	PopRTLText();
    PrevHtmlStyle();
    return OK;
}

static STATUS TagHandleVariable(FRAME *frame)
{
	HandleTagStyleOnly(frame, HTML_TAG_VARIABLE, (UBYTE *)"VAR");
	return OK;
}

static STATUS TagHandleEndVariable(FRAME *frame)
{
	PopRTLText();
    PrevHtmlStyle();
	return OK;
}

static STATUS TagHandleEmphasis(FRAME *frame)
{
	return(HandleTagStyleOnly(frame, HTML_TAG_EMPHASIS, (UBYTE*)"EM"));
}

static STATUS TagHandleEndEmphasis(FRAME *frame)
{
	PopRTLText();
    PrevHtmlStyle();
    return OK;
}

static STATUS TagHandleBold(FRAME *frame)
{
	return(HandleTagStyleOnly(frame, HTML_TAG_BOLD, (UBYTE*)"B"));
}

static STATUS TagHandleEndBold(FRAME *frame)
{
	PopRTLText();
    PrevHtmlStyle();
    return OK;
}

static STATUS TagHandleItalic(FRAME *frame)
{
	return(HandleTagStyleOnly(frame, HTML_TAG_ITALIC, (UBYTE*)"I"));
}

static STATUS TagHandleEndItalic(FRAME *frame)
{
	PopRTLText();
    PrevHtmlStyle();
    return OK;
}

static STATUS TagHandleHorizRule(FRAME *frame)
{
    USHORT size=0;
    UBYTE *widthStr=NULL;
    HORIZONTAL_ALIGNMENT align = HA_UNDEFINED;
	UBYTE *szClassName = NULL;
	UBYTE *szInlineStyle = NULL;

    while (GetAttribute(frame, attrib_name, attrib_value))
    {
        if(!strcmp((char *)attrib_name, "ALIGN"))
        {
            StringToUpper( attrib_value );

            if(!strcmp((char *)attrib_value, "LEFT"))
            {
                align = HA_LEFT;
            }
            else if(!strcmp((char *)attrib_value, "RIGHT"))
            {
                align = HA_RIGHT;
            }
            else  /* default is centre */
            {
                align = HA_CENTER;
            }
        }
        else if(!strcmp((char *)attrib_name, "WIDTH") && widthStr==NULL)
        {
            widthStr = BROWSER_malloc(strlen((char *)attrib_value)+1);
            if (widthStr)
            {
                strcpy((char *)widthStr, (char *)attrib_value);
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleHorizRule: widthStr");
            }
        }
        else if(!strcmp((char *)attrib_name, "SIZE"))
        {
            size = (USHORT)atoi((char *)attrib_value);
        }
#ifdef CSS_SUPPORTED
		else if(!strcmp((char *)attrib_name, "CLASS") && szClassName==NULL)
		{
			szClassName = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szClassName)
			{
				strcpy((char *)szClassName, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleHorizRule: szClassName");
			}
		}
		else if(!strcmp((char *)attrib_name, "STYLE") && szInlineStyle==NULL)
		{
			szInlineStyle = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szInlineStyle)
			{
				strcpy((char *)szInlineStyle, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleHorizRule: szInlineStyle");
			}
		}
#endif /* CSS_SUPPORTED */
#ifdef REPORT_WARNINGS
        else
        {
            Browser_ReportWarning("HR - Unsupported or duplicate attribute (%s)\n", attrib_name);
        }
#endif
    }

	/* Register any alignment value */
	if (align != HA_UNDEFINED)
	{
		RegisterAlignment(align);
	}
    SetHtmlStyle(HTML_TAG_HR, szClassName, szInlineStyle);

    /* Insert a new line if we are not at the start of the
       current line to prevent rendering the horizontal rule
       over text - CQ 2087 */
    if (!AtStartOfLine())
    {
        NewLine(0);
    }

    DrawHorizontalRule(widthStr, size);

    /* CQ8635 WG : We must set the default line spacing here as the process
       of drawing the horizontal rule will have set the line spacing to the
       height of the rule object. */
    SetCurrentLineSpacing(DEFAULT_LINE_SPACING);

	PrevHtmlStyle();

    if (widthStr)
    {
        BROWSER_free(widthStr);
        widthStr = NULL;
    }
#ifdef CSS_SUPPORTED
	if (szClassName)
	{
		BROWSER_free(szClassName);
		szClassName = NULL;
	}
	if (szInlineStyle)
	{
		BROWSER_free(szInlineStyle);
		szInlineStyle = NULL;
	}
#endif /* CSS_SUPPORTED */
    return OK;
}

static STATUS TagHandleImage(FRAME *frame)
{
    STATUS status = OK;
    UBYTE *src_name=NULL;
    UBYTE *lowres_src_name=NULL;
    UBYTE *alt_text=NULL;
    UBYTE *js_name=NULL;
    USHORT width = 0;
	USHORT height = 0;
    IMAGE_ALIGN align = IA_BOTTOM;
	/* Give the image a default border size which will allow the
	   border to be drawn when the image has the highlight focus */
	USHORT border = g_bAnchorOn ? DEFAULT_BORDER_WIDTH : 0;

    while (GetAttribute(frame, attrib_name, attrib_value))
    {
        if(!strcmp((char *)attrib_name, "SRC") && src_name==NULL)
        {
            src_name = BROWSER_malloc(strlen((char *)attrib_value)+1);
            if (src_name)
            {
                strcpy((char *)src_name, (char *)attrib_value);
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleImage: src_name");
            }
        }
        else if(!strcmp((char *)attrib_name, "LOWSRC") && lowres_src_name==NULL)
        {
            lowres_src_name = BROWSER_malloc(strlen((char *)attrib_value)+1);
            if (lowres_src_name)
            {
                strcpy((char *)lowres_src_name, (char *)attrib_value);
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleImage: lowres_src_name");
            }
        }
        else if(!strcmp((char *)attrib_name, "ALT") && alt_text==NULL)
        {
            alt_text = BROWSER_malloc(strlen((char *)attrib_value)+1);
            if (alt_text)
            {
                strcpy((char *)alt_text, (char *)attrib_value);
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleImage: alt_text");
            }
        }
        else if(!strcmp((char *)attrib_name, "NAME") && js_name==NULL)
        {
            js_name = BROWSER_malloc(strlen((char *)attrib_value)+1);
            if (js_name)
            {
                strcpy((char *)js_name, (char *)attrib_value);
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleImage: js_name");
            }
        }
        else if(!strcmp((char *)attrib_name, "ALIGN"))
        {
			align = GetImageAlignment(attrib_value);
        }
        else if(!strcmp((char *)attrib_name, "WIDTH"))
        {
            width = (USHORT)atoi((char *)attrib_value);
        }
        else if(!strcmp((char *)attrib_name, "HEIGHT"))
        {
            height = (USHORT)atoi((char *)attrib_value);
        }
        else if(!strcmp((char *)attrib_name, "BORDER"))
        {
			border = GetImageBorderSize(attrib_value);
        }
#ifdef REPORT_WARNINGS
        else
        {
            Browser_ReportWarning("IMAGE - Unsupported or duplicate attribute (%s)\n", attrib_name);
        }
#endif
    }

    if (src_name)
    {
#ifdef REPORT_WARNINGS
		if ((height==0) || (width==0))
		{
			Browser_ReportWarning("Image (%s) - height/width attributes missing\n", src_name);
		}
#endif

        status = Image_AddBitmap(frame, src_name, lowres_src_name, alt_text, js_name, width, height, border, align, FALSE, NULL);

        if (status == ERROR)
        {
#ifdef REPORT_WARNINGS
            Browser_ReportWarning("Unable to display image (%s)\n", src_name);
#endif
            /* Reset the status to prevent stopping HTML rendering  */
            status = OK;
        }

        BROWSER_free(src_name);
        src_name = NULL;
    }
    if (alt_text)
    {
        BROWSER_free(alt_text);
        alt_text = NULL;
    }
    if (lowres_src_name)
    {
        BROWSER_free(lowres_src_name);
        lowres_src_name = NULL;
    }
    if (js_name)
    {
        BROWSER_free(js_name);
        js_name = NULL;
    }
    return status;
}

static STATUS TagHandleParagraph(FRAME *frame)
{
	BOOLEAN bRTLText = GetCurrentRTLText();
    HORIZONTAL_ALIGNMENT align = GetCurrentAlignment();
	UBYTE *szClassName = NULL;
	UBYTE *szInlineStyle = NULL;

    while (GetAttribute(frame, attrib_name, attrib_value))
    {
#ifdef CSS_SUPPORTED
		if(!strcmp((char *)attrib_name, "CLASS") && szClassName==NULL)
		{
			szClassName = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szClassName)
			{
				strcpy((char *)szClassName, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleParagraph: szClassName");
			}
		}
		else if(!strcmp((char *)attrib_name, "STYLE") && szInlineStyle==NULL)
		{
			szInlineStyle = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szInlineStyle)
			{
				strcpy((char *)szInlineStyle, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleParagraph: szInlineStyle");
			}
		}
        else
#endif /* CSS_SUPPORTED */
		if (!strcmp((char *)attrib_name, "DIR"))
		{
			bRTLText = (!strcmp("rtl", (char *)attrib_value) ? TRUE : FALSE);
		}
		else if (IsHorizontalAlignment( &align ) != OK)
        {
#ifdef REPORT_WARNINGS
            Browser_ReportWarning("P - Unsupported or duplicate attribute (%s)\n", attrib_name);
#endif
        }
    }

	PushRTLText(bRTLText);

    PushAlignment(align);
    SetHtmlStyle(HTML_TAG_PARAGRAPH, szClassName, szInlineStyle);

#ifdef CSS_SUPPORTED
	if (szClassName)
	{
		BROWSER_free(szClassName);
		szClassName = NULL;
	}
	if (szInlineStyle)
	{
		BROWSER_free(szInlineStyle);
		szInlineStyle = NULL;
	}
#endif /* CSS_SUPPORTED */
    if (!AtStartOfLine())
    {
        NewLine((USHORT)(GetCurrentLineSpacing()/2));
    }
    return OK;
}

static STATUS TagHandleEndParagraph(FRAME *frame)
{
    if (!AtStartOfLine())
    {
        NewLine((USHORT)(GetCurrentLineSpacing()/2));
    }
    PrevHtmlStyle();
    PopAlignment();
	PopRTLText();
    return OK;
}

static STATUS TagHandleLineBreak(FRAME *frame)
{
    while (GetAttribute(frame, attrib_name, attrib_value))
    {
        /* Ignore all attributes for now... */
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("BR - Unsupported attribute (%s)\n", attrib_name);
#endif
    }
    NewLineEx(0, TRUE);
    return OK;
}

static STATUS TagHandlePreformatted(FRAME *frame)
{
	return(HandleTagStyleOnly(frame, HTML_TAG_PREFORMATTED, (UBYTE*)"PRE"));
}

static STATUS TagHandleEndPreformatted(FRAME *frame)
{
	PopRTLText();
    PrevHtmlStyle();
    return OK;
}

static STATUS TagHandleQuotation(FRAME *frame)
{
    HandleTagStyleOnly(frame, HTML_TAG_QUOTATION, (UBYTE *)"Q");
	return OK;
}

static STATUS TagHandleEndQuotation(FRAME *frame)
{
	PopRTLText();
    PrevHtmlStyle();
	return OK;
}

static STATUS TagHandleSample(FRAME *frame)
{
    HandleTagStyleOnly(frame, HTML_TAG_SAMPLE, (UBYTE *)"SAMP");
	return OK;
}

static STATUS TagHandleEndSample(FRAME *frame)
{
	PopRTLText();
    PrevHtmlStyle();
	return OK;
}

static STATUS TagHandleUnorderedList(FRAME *frame)
{
	/* st250701 - cq2066 */
	if (f_ListNestingLevel<MAX_LIST_NESTING)
	{
		f_ListNestingLevel++;
	}
	else
	{
#ifdef REPORT_WARNINGS
		Browser_ReportWarning("UL - Maximum nested list limit exceeded (%d nested levels)\n", MAX_LIST_NESTING);
#endif
	}
	f_ListOrderNum[f_ListNestingLevel-1]=INVALID_LIST_ORDER_NUM;
	g_bDrawListPrefix=TRUE;

    return (HandleTagStyleOnly(frame, HTML_TAG_UNORDEREDLIST, (UBYTE *)"UL"));
}

static STATUS TagHandleEndUnorderedList(FRAME *frame)
{
	/* st250701 - cq2066 */
	if (f_ListNestingLevel>0)
	{
		f_ListOrderNum[f_ListNestingLevel-1] = INVALID_LIST_ORDER_NUM;
		f_ListNestingLevel--;
	}
	if (f_ListNestingLevel==0)
	{
		g_bDrawListPrefix=FALSE;
	}

	PopRTLText();
    PrevHtmlStyle();
    NewLine(0);
    return OK;
}

static STATUS TagHandleOrderedList(FRAME *frame)
{
	UBYTE *szClassName = NULL;
	UBYTE *szInlineStyle = NULL;

    /* By default the ordered list will start from 1 */
    LONG start_num = 1;

    if (f_ListNestingLevel<MAX_LIST_NESTING)
	{
		f_ListNestingLevel++;

        while (GetAttribute(frame, attrib_name, attrib_value))
        {
            if (!strcmp((char *)attrib_name, "START"))
            {
                /* CQ13309 WG : Use the start number specified */
                start_num = (LONG)atoi((char *)attrib_value);
            }
#ifdef CSS_SUPPORTED
		    else if(!strcmp((char *)attrib_name, "CLASS") && szClassName==NULL)
		    {
			    szClassName = BROWSER_malloc(strlen((char *)attrib_value)+1);
			    if (szClassName)
			    {
				    strcpy((char *)szClassName, (char *)attrib_value);
			    }
			    else
			    {
				    Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleOrderedList: szClassName");
			    }
		    }
		    else if(!strcmp((char *)attrib_name, "STYLE") && szInlineStyle==NULL)
		    {
			    szInlineStyle = BROWSER_malloc(strlen((char *)attrib_value)+1);
			    if (szInlineStyle)
			    {
				    strcpy((char *)szInlineStyle, (char *)attrib_value);
			    }
			    else
			    {
				    Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleOrderedList: szInlineStyle");
			    }
		    }
#endif /* CSS_SUPPORTED */
#ifdef REPORT_WARNINGS
            else
            {
                Browser_ReportWarning("OL - Unsupported or duplicate attribute (%s)\n", attrib_name);
            }
#endif
        }
    }
	else
	{
#ifdef REPORT_WARNINGS
		Browser_ReportWarning("OL - Maximum nested list limit exceeded (%d nested levels)\n", MAX_LIST_NESTING);
#endif
	}

    f_ListOrderNum[f_ListNestingLevel-1] = start_num;
	g_bDrawListPrefix = TRUE;

    SetHtmlStyle(HTML_TAG_ORDEREDLIST, szClassName, szInlineStyle);

#ifdef CSS_SUPPORTED
	if (szClassName)
	{
		BROWSER_free(szClassName);
		szClassName = NULL;
	}
	if (szInlineStyle)
	{
		BROWSER_free(szInlineStyle);
		szInlineStyle = NULL;
	}
#endif /* CSS_SUPPORTED */

    return OK;
}

static STATUS TagHandleEndOrderedList(FRAME *frame)
{
	/* st250701 - cq2066 */
	if (f_ListNestingLevel>0)
	{
		f_ListOrderNum[f_ListNestingLevel-1] = INVALID_LIST_ORDER_NUM;
		f_ListNestingLevel--;
	}
	if (f_ListNestingLevel==0)
	{
		g_bDrawListPrefix=FALSE;
	}

    NewLine(0);
	PopRTLText();
    PrevHtmlStyle();

    return OK;
}

static STATUS TagHandleListItem(FRAME *frame)
{
    if (!AtStartOfLine())
    {
        NewLine(0);
    }

    return (HandleTagStyleOnly(frame, HTML_TAG_LISTITEM, (UBYTE *)"LI"));
}

static STATUS TagHandleEndListItem(FRAME *frame)
{
	PopRTLText();
    PrevHtmlStyle();

    return (OK);
}

/* st250701 - cq2067 */
static STATUS TagHandleDefinitionList(FRAME *frame)
{
	if (f_DefListNestingLevel>MAX_LIST_NESTING)
	{
		f_DefListNestingLevel = 0;
	}
	g_bDrawListPrefix=TRUE;

    return (HandleTagStyleOnly(frame, HTML_TAG_DEFINITIONLIST, (UBYTE *)"DL"));
}

static STATUS TagHandleEndDefinitionList(FRAME *frame)
{
	if (f_DefListNestingLevel==0)
	{
		f_DefListNestingLevel=MAX_LIST_NESTING+1;
		g_bDrawListPrefix=FALSE;
	}
	if (!AtStartOfLine())
	{
		NewLine(0);
	}
	PopRTLText();
    PrevHtmlStyle();
    return OK;
}

static STATUS TagHandleDefinitionTerm(FRAME *frame)
{
    return (HandleTagStyleOnly(frame, HTML_TAG_DEFINITIONTERM, (UBYTE *)"DT"));
}

static STATUS TagHandleEndDefinitionTerm(FRAME *frame)
{
    NewLine(0);
	PopRTLText();
    PrevHtmlStyle();
    return OK;
}

static STATUS TagHandleDefinitionDesc(FRAME *frame)
{
	if (f_DefListNestingLevel<MAX_LIST_NESTING)
	{
		f_DefListNestingLevel++;
	}
	else
	{
#ifdef REPORT_WARNINGS
		Browser_ReportWarning("DD - Maximum nested list limit exceeded (%d nested levels)\n", MAX_LIST_NESTING);
#endif
	}
    return (HandleTagStyleOnly(frame, HTML_TAG_DEFINITIONDESC, (UBYTE *)"DD"));
}

static STATUS TagHandleEndDefinitionDesc(FRAME *frame)
{
	if (f_DefListNestingLevel>0)
	{
		f_DefListNestingLevel--;
	}
    NewLine(0);
	PopRTLText();
    PrevHtmlStyle();
    return OK;
}

/* st260701 - cq2066 and cq2067 */
UBYTE *GetListPrefixString(void)
{
	static UBYTE szListPrefix[(MAX_LIST_NESTING * LIST_NESTING_INDENT_SPACE) + MAX_LIST_ORDER_CHARS + 2]; /* inc final space and NULL */

	if (f_ListNestingLevel>0)
	{
		/* pad the front of the list prefix with spaces for indenting nested lists */
		memset(szListPrefix, ' ', (size_t)(f_ListNestingLevel * LIST_NESTING_INDENT_SPACE));
		szListPrefix[(f_ListNestingLevel * LIST_NESTING_INDENT_SPACE)]='\0';

		/* is it a numbered list? */
		if(f_ListOrderNum[f_ListNestingLevel-1] != INVALID_LIST_ORDER_NUM)
		{
			sprintf((char *)(szListPrefix + (f_ListNestingLevel * LIST_NESTING_INDENT_SPACE)), "%ld. ",
					f_ListOrderNum[f_ListNestingLevel-1]++);

			if (f_ListOrderNum[f_ListNestingLevel-1]==INVALID_LIST_ORDER_NUM)
			{
				f_ListOrderNum[f_ListNestingLevel-1]=1;
#ifdef REPORT_WARNINGS
				Browser_ReportWarning("Maximum ordered list number reached - starting again at 1\n", attrib_name);
#endif
			}
		}
		else /* otherwise it is an unordered list */
		{
			szListPrefix[(f_ListNestingLevel * LIST_NESTING_INDENT_SPACE)]='*';
			szListPrefix[(f_ListNestingLevel * LIST_NESTING_INDENT_SPACE) + 1]=' ';
			szListPrefix[(f_ListNestingLevel * LIST_NESTING_INDENT_SPACE) + 2]='\0';
		}
	}
	else if ((f_DefListNestingLevel>0) && (f_DefListNestingLevel<=MAX_LIST_NESTING))
	{
		/* pad the front of the list prefix with spaces for indenting nested lists */
		memset(szListPrefix, ' ', (size_t)(f_DefListNestingLevel * LIST_NESTING_INDENT_SPACE));
		szListPrefix[(f_DefListNestingLevel * LIST_NESTING_INDENT_SPACE)] = '\0';
	}
	else
	{
		szListPrefix[0]='\0';
	}

	return(szListPrefix);
}

static STATUS TagHandleDefinition(FRAME *frame)
{
	HandleTagStyleOnly(frame, HTML_TAG_DEFINITION, (UBYTE *)"DFN");
	return OK;
}

static STATUS TagHandleEndDefinition(FRAME *frame)
{
	PopRTLText();
    PrevHtmlStyle();
	return OK;
}

/* font color and size can be in separate tags, /font can undo either */
static STATUS TagHandleFont(FRAME *frame)
{
    ULONG text_colour;
    UBYTE font_rendermode = SINO_RENDER_OPTION_NORMAL;
    UBYTE point_size;
    UBYTE size = 0;
    UBYTE *szFontFaceName=NULL;
    UBYTE Translucency = 0xFF;
    BYTE size_increment = 0;
	UBYTE *szClassName = NULL;
	UBYTE *szInlineStyle = NULL;
	BOOLEAN bRTLText = GetCurrentRTLText();

    GetCurrentTextPointSizeAndColour(&point_size, &text_colour); /* get current font style settings */

    while (GetAttribute(frame, attrib_name, attrib_value))
    {
        if(!strcmp((char *)attrib_name, "COLOR"))
        {
			text_colour = ColourStringToTrueColour( attrib_value );
        }
        else if(!strcmp((char *)attrib_name, "POINTSIZE"))
        {
			point_size = (UBYTE)atoi((char *)attrib_value);
        }
        else if(!strcmp((char *)attrib_name, "SIZE"))
        {
            if ((*attrib_value == '+') || (*attrib_value == '-'))
            {
                size_increment = (BYTE)atoi((char *)attrib_value);
            }
            else
            {
			    size = (UBYTE)atoi((char *)attrib_value);
            }
        }
        else if(!strcmp((char *)attrib_name, "FACE") && szFontFaceName==NULL)
        {
            szFontFaceName = BROWSER_malloc(strlen((char *)attrib_value) + 1);
            if (szFontFaceName)
            {
                strcpy((char *)szFontFaceName, (char *)attrib_value);
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleFont: szFontFaceName");
            }
        }
 		else if(!strcmp((char *)attrib_name, "TRANSPARENCY"))
		{
            /* Transparency tag is 0-100(transparent) and translucency is 0-255(opaque) */
            /* so we convert between the two.                                           */
			Translucency = (UBYTE)(((100 -  (UBYTE)atoi((char *)attrib_value)) * 255) / 100);
		}
        else if(!strcmp((char *)attrib_name, "RENDERMODE"))
        {
            if(!strcmp((char *)attrib_value, "VIDEO"))
            {
                font_rendermode = SINO_RENDER_OPTION_STROKE;
            }
            else if(!strcmp((char *)attrib_value, "IFRAME"))
            {
                font_rendermode = SINO_RENDER_OPTION_MULTIPLE_TRANSP;
            }
            else if(!strcmp((char *)attrib_value, "PLAIN"))
            {
                font_rendermode = SINO_RENDER_MODE_OPAQUE;
            }
			else if(!strcmp((char *)attrib_value, "TRANSLUCENT"))
			{
				font_rendermode = SINO_RENDER_OPTION_MULTIPLE_TRANSP | SINO_RENDER_MODE_OPAQUE;
			}
        }
#ifdef CSS_SUPPORTED
		else if(!strcmp((char *)attrib_name, "CLASS") && szClassName==NULL)
		{
			szClassName = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szClassName)
			{
				strcpy((char *)szClassName, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleFont: szClassName");
			}
		}
		else if(!strcmp((char *)attrib_name, "STYLE") && szInlineStyle==NULL)
		{
			szInlineStyle = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szInlineStyle)
			{
				strcpy((char *)szInlineStyle, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleFont: szInlineStyle");
			}
		}
#endif /* CSS_SUPPORTED */
	    else if (!strcmp((char *)attrib_name, "DIR"))
	    {
		    bRTLText = (!strcmp("rtl", (char *)attrib_value) ? TRUE : FALSE);
	    }
#ifdef REPORT_WARNINGS
        else
        {
            Browser_ReportWarning("FONT - Unsupported or duplicate attribute (%s)\n", attrib_name);
        }
#endif
    }

    if (Translucency != 0xFF)
    {

		 CreateTranslucentEntry(Translucency, NearestColourRGBA((UBYTE)((text_colour>>16)&0xff),(UBYTE)((text_colour>>8)&0xff),(UBYTE)((text_colour)&0xff),(UBYTE)((text_colour>>24)&0xff)));
		 text_colour = (text_colour & 0x00ffffff);
         text_colour |=  (ULONG)Translucency << 24;
    }

	RegisterFontSizeColour(szFontFaceName, point_size,
                           size, size_increment, text_colour, font_rendermode);
	PushRTLText(bRTLText);
    SetHtmlStyle(HTML_TAG_FONT, szClassName, szInlineStyle);

    if (szFontFaceName)
    {
        BROWSER_free(szFontFaceName);
        szFontFaceName = NULL;
    }
#ifdef CSS_SUPPORTED
	if (szClassName)
	{
		BROWSER_free(szClassName);
		szClassName = NULL;
	}
	if (szInlineStyle)
	{
		BROWSER_free(szInlineStyle);
		szInlineStyle = NULL;
	}
#endif /* CSS_SUPPORTED */
    return OK;
}

static STATUS TagHandleEndFont(FRAME *frame)
{
	PopRTLText();
    PrevHtmlStyle();
    return OK;
}

static STATUS TagHandleBig(FRAME *frame)
{
    ULONG text_colour;
	UBYTE *szClassName = NULL;
	UBYTE *szInlineStyle = NULL;
	BOOLEAN bRTLText = GetCurrentRTLText();

    GetCurrentTextPointSizeAndColour(NULL, &text_colour); /* get current font style settings */

    while (GetAttribute(frame, attrib_name, attrib_value))
    {
#ifdef CSS_SUPPORTED
		if(!strcmp((char *)attrib_name, "CLASS") && szClassName==NULL)
		{
			szClassName = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szClassName)
			{
				strcpy((char *)szClassName, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleBig: szClassName");
			}
		}
		else if(!strcmp((char *)attrib_name, "STYLE") && szInlineStyle==NULL)
		{
			szInlineStyle = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szInlineStyle)
			{
				strcpy((char *)szInlineStyle, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleBig: szInlineStyle");
			}
		}
		else
#endif /* CSS_SUPPORTED */
	    if (!strcmp((char *)attrib_name, "DIR"))
	    {
		    bRTLText = (!strcmp("rtl", (char *)attrib_value) ? TRUE : FALSE);
	    }
		else
		{
#ifdef REPORT_WARNINGS
			Browser_ReportWarning("BIG - Unsupported or duplicate attribute (%s)\n", attrib_name);
#endif
		}
    }

    RegisterFontSizeColour(NULL, 0, 0, 1, text_colour, SINO_RENDER_OPTION_NORMAL);
	PushRTLText(bRTLText);
    SetHtmlStyle(HTML_TAG_BIG, szClassName, szInlineStyle);

#ifdef CSS_SUPPORTED
	if (szClassName)
	{
		BROWSER_free(szClassName);
		szClassName = NULL;
	}
	if (szInlineStyle)
	{
		BROWSER_free(szInlineStyle);
		szInlineStyle = NULL;
	}
#endif /* CSS_SUPPORTED */
    return OK;
}

static STATUS TagHandleEndBig(FRAME *frame)
{
	PopRTLText();
    PrevHtmlStyle();
    return OK;
}

static STATUS TagHandleBlockquote(FRAME *frame)
{
    HandleTagStyleOnly(frame, HTML_TAG_BLOCKQUOTATION, (UBYTE *)"BLOCKQUOTE");
	return OK;
}

static STATUS TagHandleEndBlockquote(FRAME *frame)
{
	PopRTLText();
    PrevHtmlStyle();
	return OK;
}

static STATUS TagHandleSmall(FRAME *frame)
{
    ULONG text_colour;
	UBYTE *szClassName = NULL;
	UBYTE *szInlineStyle = NULL;
	BOOLEAN bRTLText = GetCurrentRTLText();

    GetCurrentTextPointSizeAndColour(NULL, &text_colour); /* get current font style settings */

    while (GetAttribute(frame, attrib_name, attrib_value))
    {
#ifdef CSS_SUPPORTED
		if(!strcmp((char *)attrib_name, "CLASS") && szClassName==NULL)
		{
			szClassName = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szClassName)
			{
				strcpy((char *)szClassName, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleSmall: szClassName");
			}
		}
		else if(!strcmp((char *)attrib_name, "STYLE") && szInlineStyle==NULL)
		{
			szInlineStyle = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szInlineStyle)
			{
				strcpy((char *)szInlineStyle, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleSmall: szInlineStyle");
			}
		}
		else
#endif /* CSS_SUPPORTED */
	    if (!strcmp((char *)attrib_name, "DIR"))
	    {
		    bRTLText = (!strcmp("rtl", (char *)attrib_value) ? TRUE : FALSE);
	    }
		else
		{
#ifdef REPORT_WARNINGS
			Browser_ReportWarning("SMALL - Unsupported or duplicate attribute (%s)\n", attrib_name);
#endif
		}
    }

	RegisterFontSizeColour(NULL, 0, 0, -1, text_colour, SINO_RENDER_OPTION_NORMAL);
	PushRTLText(bRTLText);
    SetHtmlStyle(HTML_TAG_SMALL, szClassName, szInlineStyle);

#ifdef CSS_SUPPORTED
	if (szClassName)
	{
		BROWSER_free(szClassName);
		szClassName = NULL;
	}
	if (szInlineStyle)
	{
		BROWSER_free(szInlineStyle);
		szInlineStyle = NULL;
	}
#endif /* CSS_SUPPORTED */
    return OK;
}

static STATUS TagHandleEndSmall(FRAME *frame)
{
	PopRTLText();
    PrevHtmlStyle();
    return OK;
}

static STATUS TagHandleCenter(FRAME *frame)
{
	UBYTE *szClassName = NULL;
	UBYTE *szInlineStyle = NULL;
	BOOLEAN bRTLText = GetCurrentRTLText();

	while (GetAttribute(frame, attrib_name, attrib_value))
	{
#ifdef CSS_SUPPORTED
		if(!strcmp((char *)attrib_name, "CLASS") && szClassName==NULL)
		{
			szClassName = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szClassName)
			{
				strcpy((char *)szClassName, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleCenter: szClassName");
			}
		}
		else if(!strcmp((char *)attrib_name, "STYLE") && szInlineStyle==NULL)
		{
			szInlineStyle = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szInlineStyle)
			{
				strcpy((char *)szInlineStyle, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleCenter: szInlineStyle");
			}
		}
		else
#endif /* CSS_SUPPORTED */
		if (!strcmp((char *)attrib_name, "DIR"))
		{
			bRTLText = (!strcmp("rtl", (char *)attrib_value) ? TRUE : FALSE);
		}
		else
		{
#ifdef REPORT_WARNINGS
            Browser_ReportWarning("CENTER - Unsupported or duplicate attribute (%s)\n", attrib_name);
#endif
		}
	}

    if (!AtStartOfLine())
    {
        NewLine(0);
    }

	PushRTLText(bRTLText);

    PushAlignment( HA_CENTER  );
    SetHtmlStyle(HTML_TAG_CENTER, szClassName, szInlineStyle);

#ifdef CSS_SUPPORTED
	if (szClassName)
	{
		BROWSER_free(szClassName);
		szClassName = NULL;
	}
	if (szInlineStyle)
	{
		BROWSER_free(szInlineStyle);
		szInlineStyle = NULL;
	}
#endif /* CSS_SUPPORTED */
    return OK;
}

static STATUS TagHandleEndCenter(FRAME *frame)
{
    if (!AtStartOfLine())
    {
        NewLine(0);
    }
    PrevHtmlStyle();
	PopRTLText();
    PopAlignment( );
    return OK;
}

static STATUS TagHandleCitation(FRAME *frame)
{
    HandleTagStyleOnly(frame, HTML_TAG_CITATION, (UBYTE *)"CITE");
	return OK;
}

static STATUS TagHandleEndCitation(FRAME *frame)
{
	PopRTLText();
    PrevHtmlStyle();
	return OK;
}

static STATUS TagHandleCode(FRAME *frame)
{
    HandleTagStyleOnly(frame, HTML_TAG_CODE, (UBYTE *)"CODE");
	return OK;
}

static STATUS TagHandleEndCode(FRAME *frame)
{
	PopRTLText();
    PrevHtmlStyle();
	return OK;
}

static STATUS TagHandleDiv(FRAME *frame)
{
	BOOLEAN bRTLText = GetCurrentRTLText();
    HORIZONTAL_ALIGNMENT align = HA_LEFT; /* default is left align */
	UBYTE *szClassName = NULL;
	UBYTE *szInlineStyle = NULL;

    while (GetAttribute(frame, attrib_name, attrib_value)) /* w1 */
    {
#ifdef CSS_SUPPORTED
        if(!strcmp((char *)attrib_name, "CLASS") && szClassName==NULL)
		{
			szClassName = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szClassName)
			{
				strcpy((char *)szClassName, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleDiv: szClassName");
			}
		}
		else if(!strcmp((char *)attrib_name, "STYLE") && szInlineStyle==NULL)
		{
			szInlineStyle = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szInlineStyle)
			{
				strcpy((char *)szInlineStyle, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleDiv: szInlineStyle");
			}
		}
        else
#endif /* CSS_SUPPORTED */
		if (!strcmp((char *)attrib_name, "DIR"))
		{
			bRTLText = (!strcmp("rtl", (char *)attrib_value) ? TRUE : FALSE);
            /* CQ3742 - make object right aligned too */
            if (bRTLText)
            {
                align = HA_RIGHT;
            }
		}
		else if (IsHorizontalAlignment( &align ) != OK)
        {
#ifdef REPORT_WARNINGS
            Browser_ReportWarning("DIV - Unsupported or duplicate attribute (%s)\n", attrib_name);
#endif
        }
    }/*w1*/

    if (!AtStartOfLine())
    {
        NewLine(0);
    }

	PushRTLText(bRTLText);

    PushAlignment(align);
    SetHtmlStyle(HTML_TAG_DIV, szClassName, szInlineStyle);

#ifdef CSS_SUPPORTED
	if (szClassName)
	{
		BROWSER_free(szClassName);
		szClassName = NULL;
	}
	if (szInlineStyle)
	{
		BROWSER_free(szInlineStyle);
		szInlineStyle = NULL;
	}
#endif /* CSS_SUPPORTED */
    return OK;
}

static STATUS TagHandleEndDiv(FRAME *frame)
{
    if (!AtStartOfLine())
    {
        NewLine(0);
    }
    PrevHtmlStyle();
	PopRTLText();
    PopAlignment( );
    return OK;
}

static STATUS TagHandleSpan(FRAME *frame)
{
	BOOLEAN bRTLText = GetCurrentRTLText();
    HORIZONTAL_ALIGNMENT align = HA_LEFT; /* default is left align */
	UBYTE *szClassName = NULL;
	UBYTE *szInlineStyle = NULL;

    while (GetAttribute(frame, attrib_name, attrib_value))
    {
#ifdef CSS_SUPPORTED
		if(!strcmp((char *)attrib_name, "CLASS") && szClassName==NULL)
		{
			szClassName = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szClassName)
			{
				strcpy((char *)szClassName, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleSpan: szClassName");
			}
		}
		else if(!strcmp((char *)attrib_name, "STYLE") && szInlineStyle==NULL)
		{
			szInlineStyle = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szInlineStyle)
			{
				strcpy((char *)szInlineStyle, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleSpan: szInlineStyle");
			}
		}
        else
#endif /* CSS_SUPPORTED */
		if (!strcmp((char *)attrib_name, "DIR"))
		{
			bRTLText = (!strcmp("rtl", (char *)attrib_value) ? TRUE : FALSE);
		}
		else if (IsHorizontalAlignment( &align ) != OK)
        {
#ifdef REPORT_WARNINGS
            Browser_ReportWarning("SPAN - Unsupported or duplicate attribute (%s)\n", attrib_name);
#endif
        }
    }

	PushRTLText(bRTLText);

    PushAlignment(align);
    SetHtmlStyle(HTML_TAG_SPAN, szClassName, szInlineStyle);

#ifdef CSS_SUPPORTED
	if (szClassName)
	{
		BROWSER_free(szClassName);
		szClassName = NULL;
	}
	if (szInlineStyle)
	{
		BROWSER_free(szInlineStyle);
		szInlineStyle = NULL;
	}
#endif /* CSS_SUPPORTED */
    return OK;
}

static STATUS TagHandleEndSpan(FRAME *frame)
{
    PrevHtmlStyle();
	PopRTLText();
    PopAlignment( );
    return OK;
}

static STATUS TagHandleNoScript(FRAME *frame)
{
    /* Ignore everything within <NOSCRIPT> </NOSCRIPT> tags if JavaScript enabled */
    EatToTag(frame, (UBYTE *)"</NOSCRIPT>");

    return OK;
}

static STATUS TagHandleScript(FRAME *frame)
{
    UBYTE *szLanguage = NULL;
	UBYTE *szType = NULL;
    UBYTE *szScriptSrc = NULL;
	BOOLEAN bIsJavaScript = FALSE;
    STATUS status=OK;

    /* remove any attributes */
    while (GetAttribute(frame, attrib_name, attrib_value))
    {
		if (!strcmp((char *)attrib_name, "TYPE") && szType==NULL)
		{
			szType = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szType)
			{
				StringToUpper(attrib_value);
				strcpy((char *)szType, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleScript: szType");
			}
		}
        else if(!strcmp((char *)attrib_name, "LANGUAGE") && szLanguage==NULL)
        {
            szLanguage = BROWSER_malloc(strlen((char *)attrib_value)+1);
            if (szLanguage)
            {
				StringToUpper(attrib_value);
				strcpy((char *)szLanguage, (char *)attrib_value);
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleScript: szLanguage");
            }
        }
        else if(!strcmp((char *)attrib_name, "SRC") && szScriptSrc==NULL)
        {
            szScriptSrc = BROWSER_malloc(strlen((char *)attrib_value)+1);
            if (szScriptSrc)
            {
                strcpy((char *)szScriptSrc, (char *)attrib_value);
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleScript: szScriptSrc");
            }
        }
#ifdef REPORT_WARNINGS
        else
        {
            Browser_ReportWarning("SCRIPT - Unsupported or duplicate attribute (%s)\n", attrib_name);
        }
#endif
    }

	/* MIME type specified */
	if (szType)
	{
		/* ...set to text/javascript */
		if (!strcmp((char *)szType, "TEXT/JAVASCRIPT"))
		{
			SetJavaScriptVersion(NULL);
			bIsJavaScript = TRUE;
		}
	}
	/* Language specified */
	else if (szLanguage)
	{
		/* ...set to JavaScript */
		if (!strncmp((char *)szLanguage, "JAVASCRIPT", 10))
		{
			SetJavaScriptVersion(szLanguage);
			bIsJavaScript = TRUE;
		}
	}
	/* No language specified */
	else
	{
		/* ...assume JavaScript */
		SetJavaScriptVersion(NULL);
		bIsJavaScript = TRUE;
	}

	if (bIsJavaScript)
	{
		UBYTE tmp_c;

		GetCharacter(frame, &tmp_c); /* this will read the terminating '>' */

		if (szScriptSrc)
		{
			/* request the script source object and delay further parsing of the HTML */
			if (LoadJavaScriptSourceFile(frame, szScriptSrc)==OK)
			{
				status = STATUS_DEFER_DEFAULT;
			}
		}
		else
		{
			/* read the js code into local buffer */
			status = StoreJavaScriptSource(frame);
			/* this will read up to (& including) </script> terminating tag */

			if (status!=OK)
			{
#ifdef REPORT_WARNINGS
				Browser_ReportWarning("Failed to store Javascript source (%d)\n", status);
#endif
				status = OK; /* SteveT: is this a special case where an error is ignored?? */
			}
			else if (Image_LoadingImage(frame))
			{
				/* The JavaScript may have requested some images to load, so we may have to pause the parser */
				status = STATUS_DEFER_DEFAULT;
			}
		}
	}
	/* Unrecognised language */
	else
	{
		/* Ignore the script */
		EatToTag(frame, (UBYTE *)"</SCRIPT>");
#ifdef REPORT_WARNINGS
		Browser_ReportWarning("Unrecognised scripting language\n");
#endif
	}

    if (szType)
	{
		BROWSER_free(szType);
		szType = NULL;
	}
	if (szLanguage)
    {
        BROWSER_free(szLanguage);
        szLanguage = NULL;
    }
    if (szScriptSrc)
    {
        BROWSER_free(szScriptSrc);
        szScriptSrc = NULL;
    }

    return status;
}

static STATUS TagHandleEndScript(FRAME *frame)
{
	/* shouldn't actually happen: see above */
    return OK;
}

static STATUS TagHandleForm(FRAME *frame)
{
    STATUS status=OK;
#ifdef FORMS_INCLUDED
    UBYTE *form_action=NULL;
    UBYTE *form_name=NULL;
    UBYTE *form_target=NULL;
    JAVASCRIPT_CAPTURED_EVENTS *javascriptCapturedEvents = NULL;
	UBYTE *szClassName = NULL;
	UBYTE *szInlineStyle = NULL;

    /* By default use the GET method of data transfer */
    BOOLEAN bUseGetMethod = TRUE;

    while (GetAttribute(frame, attrib_name, attrib_value))
    {
        if(!strcmp((char *)attrib_name, "ACTION") && form_action==NULL)
        {
            form_action = BROWSER_malloc(strlen((char *)attrib_value)+1);
            if (form_action != NULL)
            {
                strcpy((char *)form_action, (char *)attrib_value);
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleForm: form_action");
            }
        }
        else if(!strcmp((char *)attrib_name, "NAME") && form_name==NULL)
        {
            form_name = BROWSER_malloc(strlen((char *)attrib_value)+1);
            if (form_name)
            {
                strcpy((char *)form_name, (char *)attrib_value);
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleForm: form_name");
            }
        }
        else if(!strcmp((char *)attrib_name, "TARGET") && form_target==NULL)
        {
            form_target = BROWSER_malloc(strlen((char *)attrib_value)+1);
            if (form_target)
            {
                strcpy((char *)form_target, (char *)attrib_value);
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleForm: form_target");
            }
        }
        else if (!strcmp((char *)attrib_name, "METHOD"))
        {
            StringToUpper(attrib_value);

            /* Use the POST method of data transfer */
            if (!strcmp((char *)attrib_value, "POST"))
            {
                bUseGetMethod = FALSE;
            }
            /* Use the GET method of data transfer */
            else if (!strcmp((char *)attrib_value, "GET"))
            {
                bUseGetMethod = TRUE;
            }
        }
#ifdef CSS_SUPPORTED
		else if(!strcmp((char *)attrib_name, "CLASS") && szClassName==NULL)
		{
			szClassName = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szClassName)
			{
				strcpy((char *)szClassName, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleForm: szClassName");
			}
		}
		else if(!strcmp((char *)attrib_name, "STYLE") && szInlineStyle==NULL)
		{
			szInlineStyle = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szInlineStyle)
			{
				strcpy((char *)szInlineStyle, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleForm: szInlineStyle");
			}
		}
#endif /* CSS_SUPPORTED */
        /* Check for onXXX event handler */
        else if((strlen((char *)attrib_name)>2) && attrib_name[0]=='O' && attrib_name[1]=='N')
        {
            AddBrowserCapturedEventToList(attrib_name, attrib_value, &javascriptCapturedEvents);
        }
#ifdef REPORT_WARNINGS
        else
        {
            Browser_ReportWarning("FORM - Unsupported or duplicate attribute (%s)\n", attrib_name);
        }
#endif
    }

    SetHtmlStyle(HTML_TAG_FORM, szClassName, szInlineStyle);

    /* Insert a new line if we are not at the start of the
       current line to start the form on a new line - CQ5496 */
    if (!AtStartOfLine())
    {
        NewLine(0);
    }


    status = CreateForm( frame, form_action, form_name, form_target, bUseGetMethod,
        javascriptCapturedEvents);

    if (form_action)
    {
        BROWSER_free(form_action);
        form_action = NULL;
    }
    if (form_name)
    {
        BROWSER_free(form_name);
        form_name = NULL;
    }
    if (form_target)
    {
        BROWSER_free(form_target);
        form_target = NULL;
    }
#ifdef CSS_SUPPORTED
	if (szClassName)
	{
		BROWSER_free(szClassName);
		szClassName = NULL;
	}
	if (szInlineStyle)
	{
		BROWSER_free(szInlineStyle);
		szInlineStyle = NULL;
	}
#endif /* CSS_SUPPORTED */
#else /* FORMS_INCLUDED */
    while (GetAttribute(frame, attrib_name, attrib_value))
    {
        /* remove any attributes */
    }
#ifdef REPORT_WARNINGS
    Browser_ReportWarning("FORMS are not supported\n");
#endif
#endif

    return status;
}

static STATUS TagHandleEndForm(FRAME *frame)
{
    STATUS status=OK;
    if (!AtStartOfLine())
    {
        NewLine(0);
    }
#ifdef FORMS_INCLUDED
    status = EndForm();
    PrevHtmlStyle();
#endif
    return status;
}

static STATUS TagHandleSelect(FRAME *frame)
{
    STATUS status=OK;
#ifdef FORMS_INCLUDED
    UBYTE *sel_name=NULL;
    int sel_size=0;
    JAVASCRIPT_CAPTURED_EVENTS *javascriptCapturedEvents = NULL;
	UBYTE *szClassName = NULL;
	UBYTE *szInlineStyle = NULL;
	BOOLEAN bRTLText = GetCurrentRTLText();

    while (GetAttribute(frame, attrib_name, attrib_value))
    {
        if(!strcmp((char *)attrib_name, "SIZE"))
        {
            sscanf((char *)attrib_value, "%d", &sel_size);
        }
        else if(!strcmp((char *)attrib_name, "NAME") && sel_name==NULL)
        {
            sel_name = BROWSER_malloc(strlen((char *)attrib_value)+1);
            if (sel_name)
            {
                strcpy((char *)sel_name, (char *)attrib_value);
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleSelect: sel_name");
            }
        }
#ifdef CSS_SUPPORTED
		else if(!strcmp((char *)attrib_name, "CLASS") && szClassName==NULL)
		{
			szClassName = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szClassName)
			{
				strcpy((char *)szClassName, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleSelect: szClassName");
			}
		}
		else if(!strcmp((char *)attrib_name, "STYLE") && szInlineStyle==NULL)
		{
			szInlineStyle = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szInlineStyle)
			{
				strcpy((char *)szInlineStyle, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleSelect: szInlineStyle");
			}
		}
#endif /* CSS_SUPPORTED */
        /* Check for onXXX event handler */
        else if((strlen((char *)attrib_name)>2) && attrib_name[0]=='O' && attrib_name[1]=='N')
        {
            AddBrowserCapturedEventToList(attrib_name, attrib_value, &javascriptCapturedEvents);
        }
	    else if (!strcmp((char *)attrib_name, "DIR"))
	    {
		    bRTLText = (!strcmp("rtl", (char *)attrib_value) ? TRUE : FALSE);
	    }
#ifdef REPORT_WARNINGS
        else
        {
            Browser_ReportWarning("SELECT - Unsupported or duplicate attribute (%s)\n", attrib_name);
        }
#endif
    }

	PushRTLText(bRTLText);
    SetHtmlStyle(HTML_TAG_SELECT, szClassName, szInlineStyle);
    status = CreateList(sel_name, (USHORT)sel_size, javascriptCapturedEvents);

    if (sel_name)
    {
        BROWSER_free(sel_name);
        sel_name = NULL;
    }
#ifdef CSS_SUPPORTED
	if (szClassName)
	{
		BROWSER_free(szClassName);
		szClassName = NULL;
	}
	if (szInlineStyle)
	{
		BROWSER_free(szInlineStyle);
		szInlineStyle = NULL;
	}
#endif /* CSS_SUPPORTED */
#else /* FORMS_INCLUDED */
    while (GetAttribute(frame, attrib_name, attrib_value))
    {
        /* remove any attributes */
    }
#endif
    return status;
}

static STATUS TagHandleEndSelect(FRAME *frame)
{
    STATUS status=OK;
#ifdef FORMS_INCLUDED
    status = EndList();
	PopRTLText();
    PrevHtmlStyle();
#endif
    return status;
}

static STATUS TagHandleOption(FRAME *frame)
{
    STATUS status=OK;
#ifdef FORMS_INCLUDED
    UBYTE *option_value=NULL;
    BOOLEAN sel_selected = FALSE;
	UBYTE *szClassName = NULL;
	UBYTE *szInlineStyle = NULL;
	BOOLEAN bRTLText = GetCurrentRTLText();

    while (GetAttribute(frame, attrib_name, attrib_value))
    {
        if(!strcmp((char *)attrib_name, "VALUE") && option_value==NULL)
        {
            option_value = BROWSER_malloc(strlen((char *)attrib_value)+1);
            if (option_value)
            {
                strcpy((char *)option_value, (char *)attrib_value);
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleOption: option_value");
            }
        }
        else if(!strcmp((char *)attrib_name, "SELECTED"))
        {
            sel_selected = TRUE;
        }
#ifdef CSS_SUPPORTED
		else if(!strcmp((char *)attrib_name, "CLASS") && szClassName==NULL)
		{
			szClassName = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szClassName)
			{
				strcpy((char *)szClassName, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleOption: szClassName");
			}
		}
		else if(!strcmp((char *)attrib_name, "STYLE") && szInlineStyle==NULL)
		{
			szInlineStyle = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szInlineStyle)
			{
				strcpy((char *)szInlineStyle, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleOption: szInlineStyle");
			}
		}
#endif /* CSS_SUPPORTED */
	    else if (!strcmp((char *)attrib_name, "DIR"))
	    {
		    bRTLText = (!strcmp("rtl", (char *)attrib_value) ? TRUE : FALSE);
	    }
#ifdef REPORT_WARNINGS
        else
        {
            Browser_ReportWarning("OPTION - Unsupported or duplicate attribute (%s)\n", attrib_name);
        }
#endif
    }

	PushRTLText(bRTLText);
    SetHtmlStyle(HTML_TAG_OPTION, szClassName, szInlineStyle);
    status = AddOption(option_value, sel_selected);

    if (option_value)
    {
        BROWSER_free(option_value);
        option_value = NULL;
    }
#ifdef CSS_SUPPORTED
	if (szClassName)
	{
		BROWSER_free(szClassName);
		szClassName = NULL;
	}
	if (szInlineStyle)
	{
		BROWSER_free(szInlineStyle);
		szInlineStyle = NULL;
	}
#endif /* CSS_SUPPORTED */
#else /* FORMS_INCLUDED */
    while (GetAttribute(frame, attrib_name, attrib_value))
    {
        /* remove any attributes */
    }
#endif
    return status;
}

static STATUS TagHandleEndOption(FRAME *frame)
{
    STATUS status=OK;
#ifdef FORMS_INCLUDED
    status = EndOption();
	PopRTLText();
    PrevHtmlStyle();
#endif
    return status;
}

static STATUS TagHandleTextArea(FRAME *frame)
{
    STATUS status=OK;
#ifdef FORMS_INCLUDED
    UBYTE *ta_name = NULL;
    int ta_rows = 0;
    int ta_cols = 0;
    JAVASCRIPT_CAPTURED_EVENTS *javascriptCapturedEvents = NULL;
    UBYTE fieldFlags = 0;
	UBYTE *szClassName = NULL;
	UBYTE *szInlineStyle = NULL;
	BOOLEAN bRTLText = GetCurrentRTLText();

    while (GetAttribute(frame, attrib_name, attrib_value))
    {
        if(!strcmp((char *)attrib_name, "NAME") && ta_name==NULL)
        {
            ta_name = BROWSER_malloc(strlen((char *)attrib_value)+1);
            if (ta_name)
            {
                strcpy((char *)ta_name, (char *)attrib_value);
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleTextArea: ta_name");
            }
        }
        else if(!strcmp((char *)attrib_name, "ROWS"))
        {
            sscanf((char *)attrib_value, "%d", &ta_rows);
        }
        else if(!strcmp((char *)attrib_name, "COLS"))
        {
            sscanf((char *)attrib_value, "%d", &ta_cols);
        }
        else if(!strcmp((char *)attrib_name, "DISABLED"))
        {
            fieldFlags |= FF_FLAG_DISABLED;
        }
        /* CQ2691 : differentiate between disabled and readonly attributes */
        else if(!strcmp((char *)attrib_name, "READONLY"))
        {
            fieldFlags |= FF_FLAG_READONLY;
        }
#ifdef CSS_SUPPORTED
		else if(!strcmp((char *)attrib_name, "CLASS") && szClassName==NULL)
		{
			szClassName = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szClassName)
			{
				strcpy((char *)szClassName, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleTextArea: szClassName");
			}
		}
		else if(!strcmp((char *)attrib_name, "STYLE") && szInlineStyle==NULL)
		{
			szInlineStyle = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szInlineStyle)
			{
				strcpy((char *)szInlineStyle, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleTextArea: szInlineStyle");
			}
		}
#endif /* CSS_SUPPORTED */
        /* Check for onXXX event handler */
        else if((strlen((char *)attrib_name)>2) && attrib_name[0]=='O' && attrib_name[1]=='N')
        {
            AddBrowserCapturedEventToList(attrib_name, attrib_value, &javascriptCapturedEvents);
        }
	    else if (!strcmp((char *)attrib_name, "DIR"))
	    {
		    bRTLText = (!strcmp("rtl", (char *)attrib_value) ? TRUE : FALSE);
	    }
#ifdef REPORT_WARNINGS
        else
        {
            Browser_ReportWarning("TEXTAREA - Unsupported or duplicate attribute (%s)\n", attrib_name);
        }
#endif
    }

	PushRTLText(bRTLText);
    SetHtmlStyle(HTML_TAG_TEXTAREA, szClassName, szInlineStyle);
    status = CreateTextArea(ta_name, (USHORT)ta_rows, (USHORT)ta_cols, fieldFlags, javascriptCapturedEvents);

    if (ta_name)
    {
        BROWSER_free(ta_name);
        ta_name = NULL;
    }
#ifdef CSS_SUPPORTED
	if (szClassName)
	{
		BROWSER_free(szClassName);
		szClassName = NULL;
	}
	if (szInlineStyle)
	{
		BROWSER_free(szInlineStyle);
		szInlineStyle = NULL;
	}
#endif /* CSS_SUPPORTED */
#else /* FORMS_INCLUDED */
    while (GetAttribute(frame, attrib_name, attrib_value))
    {
        /* remove any attributes */
    }
#endif
    return status;
}

static STATUS TagHandleEndTextArea(FRAME *frame)
{
    STATUS status=OK;
#ifdef FORMS_INCLUDED
    status = EndTextArea();
	PopRTLText();
    PrevHtmlStyle();
#endif
    return status;
}

#ifdef SCALE_FORM_ELEMENTS_SUPPORTED
static STATUS TagHandleScale(FRAME *frame)
{
    STATUS status=OK;
#ifdef FORMS_INCLUDED
    UBYTE *s_name = NULL;
    BOOLEAN s_disabled = FALSE;
    BOOLEAN s_horizontal = FALSE;
    BOOLEAN s_scroll = FALSE;
    int s_size = 0;
    int s_min = 0;
    int s_max = 100;
    int s_value = 50;
    JAVASCRIPT_CAPTURED_EVENTS *javascriptCapturedEvents = NULL;
	UBYTE *szClassName = NULL;
	UBYTE *szInlineStyle = NULL;

    while (GetAttribute(frame, attrib_name, attrib_value))
    {
        if(!strcmp((char *)attrib_name, "NAME") && s_name==NULL)
        {
            s_name = BROWSER_malloc(strlen((char *)attrib_value)+1);
            if (s_name)
            {
                strcpy((char *)s_name, (char *)attrib_value);
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleScale: s_name");
            }
        }
        else if(!strcmp((char *)attrib_name, "SIZE"))
        {
            sscanf((char *)attrib_value, "%d", &s_size);
        }
        else if(!strcmp((char *)attrib_name, "MIN"))
        {
            sscanf((char *)attrib_value, "%d", &s_min);
        }
        else if(!strcmp((char *)attrib_name, "MAX"))
        {
            sscanf((char *)attrib_value, "%d", &s_max);
        }
        else if(!strcmp((char *)attrib_name, "VALUE"))
        {
            sscanf((char *)attrib_value, "%d", &s_value);
        }
        else if(!strcmp((char *)attrib_name, "HORIZONTAL"))
        {
            s_horizontal = TRUE;
        }
        else if(!strcmp((char *)attrib_name, "SCROLL"))
        {
            s_scroll = TRUE;
        }
        else if(!strcmp((char *)attrib_name, "READONLY"))
        {
            s_disabled = TRUE;
        }
#ifdef CSS_SUPPORTED
		else if(!strcmp((char *)attrib_name, "CLASS") && szClassName==NULL)
		{
			szClassName = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szClassName)
			{
				strcpy((char *)szClassName, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleScale: szClassName");
			}
		}
		else if(!strcmp((char *)attrib_name, "STYLE") && szInlineStyle==NULL)
		{
			szInlineStyle = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szInlineStyle)
			{
				strcpy((char *)szInlineStyle, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleScale: szInlineStyle");
			}
		}
#endif /* CSS_SUPPORTED */
        /* Check for onXXX event handler */
        else if((strlen((char *)attrib_name)>2) && attrib_name[0]=='O' && attrib_name[1]=='N')
        {
            AddBrowserCapturedEventToList(attrib_name, attrib_value, &javascriptCapturedEvents);
        }
#ifdef REPORT_WARNINGS
        else
        {
            Browser_ReportWarning("SCALE - Unsupported or duplicate attribute (%s)\n", attrib_name);
        }
#endif
    }

    SetHtmlStyle(HTML_TAG_SCALE, szClassName, szInlineStyle);
    status = CreateScale( s_name, (USHORT)s_size, (USHORT)s_value, (USHORT)s_min, (USHORT)s_max, s_horizontal, s_scroll, s_disabled, javascriptCapturedEvents );

    if (s_name)
    {
        BROWSER_free(s_name);
        s_name = NULL;
    }
#ifdef CSS_SUPPORTED
	if (szClassName)
	{
		BROWSER_free(szClassName);
		szClassName = NULL;
	}
	if (szInlineStyle)
	{
		BROWSER_free(szInlineStyle);
		szInlineStyle = NULL;
	}
#endif /* CSS_SUPPORTED */
    PrevHtmlStyle();

#else /* FORMS_INCLUDED */
    while (GetAttribute(frame, attrib_name, attrib_value))
    {
        /* remove any attributes */
    }
#endif
    return status;
}
#endif /* SCALE_FORM_ELEMENTS_SUPPORTED */

static STATUS TagHandleInput(FRAME *frame)
{
    STATUS status=OK;
#ifdef FORMS_INCLUDED
    USHORT i;
	UBYTE *szClassName = NULL;
	UBYTE *szInlineStyle = NULL;
	BOOLEAN bRTLText = GetCurrentRTLText();

    enum IP_TYPE_e { IP_BUTTON, IP_CHECKBOX, IP_HIDDEN, IP_IMAGE, IP_PASSWORD, IP_RADIO, IP_RESET, IP_SUBMIT, IP_TEXT, IP_NOT_SUPPORTED } ip_type;

    static const struct ip_table
    {
        enum IP_TYPE_e enum_type;
        const UBYTE *text_type;
    } ip_lut[] = {
        { IP_TEXT,     (UBYTE *)"TEXT" },
        { IP_BUTTON,   (UBYTE *)"BUTTON" },
        { IP_CHECKBOX, (UBYTE *)"CHECKBOX" },
        { IP_RADIO,    (UBYTE *)"RADIO" },
        { IP_RESET,    (UBYTE *)"RESET" },
        { IP_SUBMIT,   (UBYTE *)"SUBMIT" },
        { IP_HIDDEN,   (UBYTE *)"HIDDEN" },
        { IP_IMAGE,    (UBYTE *)"IMAGE" },
        { IP_PASSWORD, (UBYTE *)"PASSWORD" }
    };

    /* variable to extract from HTML tag */
    UBYTE *ip_name=NULL;
    UBYTE *ip_value=NULL;
    UBYTE *ip_src=NULL;

    int ip_max_len = 0xFFFF;        /* HTML4 sec 17.4 : max_len of 0 is valid. Use 0xFFFF to indicate max_len not specified. */
    int ip_size = 0;
    IMAGE_ALIGN ip_align = IA_BOTTOM;
    JAVASCRIPT_CAPTURED_EVENTS *javascriptCapturedEvents = NULL;
    USHORT pixelWidth = 0;
    UBYTE fieldFlags = 0;

    ip_type = IP_TEXT;

    while (GetAttribute(frame, attrib_name, attrib_value))
    {
        if(!strcmp((char *)attrib_name, "TYPE"))
        {
            ip_type = IP_NOT_SUPPORTED;

            StringToUpper( attrib_value );

            for(i=0; i<NUM_ELEMENTS(ip_lut) ; i++)
            {
                if(!strcmp((char *)attrib_value, (char *)ip_lut[i].text_type))
                {
                    ip_type = ip_lut[i].enum_type;
                    break;
                }
            }

#ifdef REPORT_WARNINGS
            if (ip_type == IP_NOT_SUPPORTED)
            {
			    Browser_ReportWarning("INPUT - Unsupported type (%s)\n", attrib_value);
            }
#endif
        }
        else if(!strcmp((char *)attrib_name, "NAME") && ip_name==NULL)
        {
            ip_name = BROWSER_malloc(strlen((char *)attrib_value)+1);
            if (ip_name)
            {
                strcpy((char *)ip_name, (char *)attrib_value);
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleInput: ip_name");
            }
        }
        else if(!strcmp((char *)attrib_name, "VALUE") && ip_value==NULL)
        {
            ip_value = BROWSER_malloc(strlen((char *)attrib_value)+1);
            if (ip_value)
            {
                strcpy((char *)ip_value, (char *)attrib_value);
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleInput: ip_value");
            }
        }
        else if(!strcmp((char *)attrib_name, "ALIGN"))
        {
            StringToUpper( attrib_value );

            if(!strcmp((char *)attrib_value, "TOP"))
            {
                ip_align = IA_TOP;
            }
            else if(!strcmp((char *)attrib_value, "LEFT"))
            {
                ip_align = IA_LEFT;
            }
            else if(!strcmp((char *)attrib_value, "RIGHT"))
            {
                ip_align = IA_RIGHT;
            }
            else if(!strcmp((char *)attrib_value, "MIDDLE"))
            {
                ip_align = IA_MIDDLE;
            }
            else /* Default is bottom */
            {
                ip_align = IA_BOTTOM;
            }
        }
        else if(!strcmp((char *)attrib_name, "SRC") && ip_src==NULL)
        {
            ip_src = BROWSER_malloc(strlen((char *)attrib_value)+1);
            if (ip_src)
            {
                strcpy((char *)ip_src, (char *)attrib_value);
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleInput: ip_src");
            }
        }
        else if(!strcmp((char *)attrib_name, "MAXLENGTH"))
        {
            sscanf((char *)attrib_value, "%d", &ip_max_len);
        }
        else if(!strcmp((char *)attrib_name, "SIZE"))
        {
            sscanf((char *)attrib_value, "%d", &ip_size);
        }
        else if(!strcmp((char *)attrib_name, "CHECKED"))
        {
            fieldFlags |= FF_FLAG_CHECKED;
        }
        else if(!strcmp((char *)attrib_name, "DISABLED"))
        {
            fieldFlags |= FF_FLAG_DISABLED;
        }
        /* CQ2691 : differentiate between disabled and readonly attributes */
        else if(!strcmp((char *)attrib_name, "READONLY"))
        {
            fieldFlags |= FF_FLAG_READONLY;
        }
        else if (!strcmp((char *)attrib_name, "WIDTH"))
        {
            pixelWidth = (USHORT)atoi((char *)attrib_value);
        }
#ifdef CSS_SUPPORTED
		else if(!strcmp((char *)attrib_name, "CLASS") && szClassName==NULL)
		{
			szClassName = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szClassName)
			{
				strcpy((char *)szClassName, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleInput: szClassName");
			}
		}
		else if(!strcmp((char *)attrib_name, "STYLE") && szInlineStyle==NULL)
		{
			szInlineStyle = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szInlineStyle)
			{
				strcpy((char *)szInlineStyle, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleInput: szInlineStyle");
			}
		}
#endif /* CSS_SUPPORTED */
        /* Check for onXXX event handler */
        else if((strlen((char *)attrib_name)>2) && attrib_name[0]=='O' && attrib_name[1]=='N')
        {
            AddBrowserCapturedEventToList(attrib_name, attrib_value, &javascriptCapturedEvents);
        }
	    else if (!strcmp((char *)attrib_name, "DIR"))
	    {
		    bRTLText = (!strcmp("rtl", (char *)attrib_value) ? TRUE : FALSE);
	    }
#ifdef REPORT_WARNINGS
        else
        {
            Browser_ReportWarning("INPUT - Unsupported or duplicate attribute (%s)\n", attrib_name);
        }
#endif
    }

	PushRTLText(bRTLText);
    SetHtmlStyle(HTML_TAG_INPUT, szClassName, szInlineStyle);

#ifdef REPORT_WARNINGS
	if (g_bAnchorOn)
	{
		Browser_ReportWarning("INPUT within an Anchor tag - events will not be passed to the anchor (such as click)\n");
	}
#endif



    switch(ip_type)
    {
        case IP_TEXT:
            status = CreateTextField(ip_name, ip_value, (USHORT)ip_size, (USHORT)ip_max_len, pixelWidth, fieldFlags, javascriptCapturedEvents);
            break;

        case IP_BUTTON:
            status = CreateButton(ip_name, ip_value, (USHORT)ip_size, fieldFlags, javascriptCapturedEvents);
            break;

        case IP_CHECKBOX:
            status = CreateCheckbox(ip_name, ip_value, fieldFlags, javascriptCapturedEvents);
            break;

        case IP_HIDDEN:
            status = CreateHiddenField(ip_name, ip_value);
            break;

        case IP_IMAGE:
            status = CreateImageButton(frame, ip_name, ip_src, ip_align, fieldFlags, javascriptCapturedEvents);
			if ((status!=OK) && (status!=STATUS_CONTINUE) && (status!=STATUS_DEFER_DEFAULT))
			{
				status = OK; /* ignore any problems if image decode failed */
#ifdef REPORT_WARNINGS
				Browser_ReportWarning("INPUT - Failed to create IMAGE button\n");
#endif
			}
            break;

        case IP_PASSWORD:
            status = CreatePasswordField(ip_name, ip_value, (USHORT)ip_size, (USHORT)ip_max_len, fieldFlags, javascriptCapturedEvents);
            break;

        case IP_RADIO:
            status = CreateRadioButton(ip_name, ip_value, fieldFlags, javascriptCapturedEvents);
            break;

        case IP_RESET:
            status = CreateResetButton(ip_name, ip_value, (USHORT)ip_size, fieldFlags, javascriptCapturedEvents);
            break;

        case IP_SUBMIT:
            status = CreateSubmitButton(ip_name, ip_value, (USHORT)ip_size, fieldFlags, javascriptCapturedEvents);
            break;

        case IP_NOT_SUPPORTED:
        default:
            /* must free the javascript events list */
            ClearJavascriptCapturedEventsList(javascriptCapturedEvents);
			/*st240401 - cq2068 */
            status = OK;
            /* ignore tag */
            break;
    }

	PopRTLText();
    PrevHtmlStyle();

    if (ip_name)
    {
        BROWSER_free(ip_name);
        ip_name = NULL;
    }
    if (ip_value)
    {
        BROWSER_free(ip_value);
        ip_value = NULL;
    }
    if (ip_src)
    {
        BROWSER_free(ip_src);
        ip_src = NULL;
    }
#ifdef CSS_SUPPORTED
	if (szClassName)
	{
		BROWSER_free(szClassName);
		szClassName = NULL;
	}
	if (szInlineStyle)
	{
		BROWSER_free(szInlineStyle);
		szInlineStyle = NULL;
	}
#endif /* CSS_SUPPORTED */

#else /* FORMS_INCLUDED */
    while (GetAttribute(frame, attrib_name, attrib_value))
    {
        /* remove any attributes */
    }
#endif
    return status;
}

static STATUS TagHandleKeyboard(FRAME *frame)
{
	HandleTagStyleOnly(frame, HTML_TAG_KEYBOARD, (UBYTE *)"KBD");
	return OK;
}

static STATUS TagHandleEndKeyboard(FRAME *frame)
{
	PopRTLText();
    PrevHtmlStyle();
	return OK;
}

static STATUS TagHandleLabel(FRAME *frame)
{
	HandleTagStyleOnly(frame, HTML_TAG_LABEL, (UBYTE *)"LABEL");
	return OK;
}

static STATUS TagHandleEndLabel(FRAME *frame)
{
	PopRTLText();
	PrevHtmlStyle();
	return OK;
}

static STATUS TagHandleTable(FRAME *frame)
{
    STATUS status;
    USHORT width = 0;
    USHORT height = 0;
    WIDTH_SPECIFICATION width_spec = WS_UNDEFINED;
    USHORT border = 0;
    BORDER_TYPE border_type = BT_UNDEFINED;
    RULE_TYPE rule_type = RT_UNDEFINED;
	BOOLEAN bRTLText = GetCurrentRTLText();
    HORIZONTAL_ALIGNMENT align = HA_UNDEFINED;
    UBYTE cell_spacing = 0;
    UBYTE cell_padding = 0;
    ULONG bg_colour, text_colour, link_colour, alink_colour;
    UBYTE Translucency = 0xFF;
    UBYTE *background = NULL;
	UBYTE *szClassName = NULL;
	UBYTE *szInlineStyle = NULL;

    GetTextColours(&text_colour, &link_colour, &alink_colour, &bg_colour);

    while (GetAttribute(frame, attrib_name, attrib_value))
    {
        if(!strcmp((char *)attrib_name, "WIDTH"))
        {
            width = (USHORT)atoi((char *)attrib_value);
            if ( width != 0 )
            {
                switch( attrib_value[ strlen((char *) attrib_value ) - 1 ] )
                {
                case '%': width_spec = WS_PERCENTAGE;   break;
                default:  width_spec = WS_ABSOLUTE;     break;
                }
            }
        }
        else if(!strcmp((char *)attrib_name, "HEIGHT"))
        {
            height = (USHORT)atoi((char *)attrib_value);
        }
        else if(!strcmp((char *)attrib_name, "BORDER"))
        {
            if ( attrib_value[0] == '\0')
            {
                border = DEFAULT_BORDER_WIDTH;
            }
            else
            {
                border = (USHORT)atoi((char *)attrib_value);
            }
        }
        else if(!strcmp((char *)attrib_name, "CELLSPACING"))
        {
            cell_spacing = (UBYTE)atoi((char *)attrib_value);
        }
        else if(!strcmp((char *)attrib_name, "CELLPADDING"))
        {
            cell_padding = (UBYTE)atoi((char *)attrib_value);
        }
        else if(!strcmp((char *)attrib_name, "FRAME"))
        {
            StringToUpper( attrib_value );

            if (!strcmp((char *)attrib_value, "VOID" ))
                border_type = BT_VOID;
            else if (!strcmp((char *)attrib_value, "ABOVE" ))
                border_type = BT_ABOVE;
            else if (!strcmp((char *)attrib_value, "BELOW" ))
                border_type = BT_BELOW;
            else if (!strcmp((char *)attrib_value, "HSIDES" ))
                border_type = BT_HSIDES;
            else if (!strcmp((char *)attrib_value, "VSIDES" ))
                border_type = BT_VSIDES;
            else if (!strcmp((char *)attrib_value, "LHS" ))
                border_type = BT_LHS;
            else if (!strcmp((char *)attrib_value, "RHS" ))
                border_type = BT_RHS;
            else if (!strcmp((char *)attrib_value, "BOX" ))
                border_type = BT_BOX;
            else if (!strcmp((char *)attrib_value, "BORDER" ))
                border_type = BT_BOX;
        }
        else if(!strcmp((char *)attrib_name, "RULES"))
        {
            StringToUpper( attrib_value );

            if (!strcmp((char *)attrib_value, "NONE" ))
                rule_type = RT_NONE;
            else if (!strcmp((char *)attrib_value, "GROUPS" ))
                rule_type = RT_GROUPS;
            else if (!strcmp((char *)attrib_value, "ROWS" ))
                rule_type = RT_ROWS;
            else if (!strcmp((char *)attrib_value, "COLS" ))
                rule_type = RT_COLS;
            else if (!strcmp((char *)attrib_value, "ALL" ))
                rule_type = RT_ALL;
        }
        else if(!strcmp((char *)attrib_name, "BGCOLOR"))
        {
			bg_colour = ColourStringToTrueColour( attrib_value );
        }
		else if(!strcmp((char *)attrib_name, "BACKGROUND"))
		{
            if (*attrib_value && background==NULL)
            {
                background=BROWSER_malloc(strlen((char *)attrib_value)+1);
                if (background)
                {
                    strcpy((char *)background, (char *)attrib_value);
                }
                else
                {
                    Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleTable: background");
                }
            }
		}
 		else if(!strcmp((char *)attrib_name, "TRANSPARENCY"))
		{
            /* Transparency tag is 0-100(transparent) and translucency is 0-255(opaque) */
            /* so we convert between the two.                                           */
			Translucency = (UBYTE)(((100 -  (UBYTE)atoi((char *)attrib_value)) * 255) / 100);
		}
#ifdef CSS_SUPPORTED
		else if(!strcmp((char *)attrib_name, "CLASS") && szClassName==NULL)
		{
			szClassName = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szClassName)
			{
				strcpy((char *)szClassName, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleTable: szClassName");
			}
		}
		else if(!strcmp((char *)attrib_name, "STYLE") && szInlineStyle==NULL)
		{
			szInlineStyle = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szInlineStyle)
			{
				strcpy((char *)szInlineStyle, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleTable: szInlineStyle");
			}
		}
#endif /* CSS_SUPPORTED */
		else if (!strcmp((char *)attrib_name, "DIR"))
		{
			bRTLText = (!strcmp("rtl", (char *)attrib_value) ? TRUE : FALSE);
		}
        else if (IsHorizontalAlignment( &align ) != OK)
        {
#ifdef REPORT_WARNINGS
                Browser_ReportWarning("TABLE - Unsupported or duplicate attribute (%s)\n", attrib_name);
#endif
        }
    }

    if (Translucency != 0xFF)
    {

    CreateTranslucentEntry(Translucency, NearestColourRGBA((UBYTE)((bg_colour >>16)&0xff),(UBYTE)((bg_colour >>8)&0xff),(UBYTE)((bg_colour )&0xff),(UBYTE)((bg_colour >>24)&0xff)));
		 bg_colour = (bg_colour & 0x00ffffff);
         bg_colour |=  (ULONG)Translucency << 24;
    }

    RegisterTextColours(text_colour, link_colour, alink_colour, bg_colour);

	PushRTLText(bRTLText);

    status = CreateTable( width, width_spec, height, border, border_type, rule_type, cell_spacing, cell_padding, bg_colour, align);

    SetHtmlStyle(HTML_TAG_TABLE, szClassName, szInlineStyle);

    if (background && width && (width_spec==WS_ABSOLUTE) && height)
    {
        /* request that the table background image be loaded and delay further parsing of the HTML */
        status = BgImage_LoadTableBackgroundImage(frame, background, width, height);
        if (status==STATUS_DEFER_DEFAULT)
        {
            SetTableBackgroundColour(TRANSP_COLOUR_INDEX);
            SetTextColours(text_colour, link_colour, alink_colour, TRANSP_COLOUR_INDEX);
        }
	}

	if (background)
	{
        BROWSER_free(background);
        background = NULL;
    }
#ifdef CSS_SUPPORTED
	if (szClassName)
	{
		BROWSER_free(szClassName);
		szClassName = NULL;
	}
	if (szInlineStyle)
	{
		BROWSER_free(szInlineStyle);
		szInlineStyle = NULL;
	}
#endif /* CSS_SUPPORTED */

    return status;
}

static STATUS TagHandleEndTable(FRAME *frame)
{
    PrevHtmlStyle();
	PopRTLText();

    return FinishedTable();
}

static STATUS TagHandleColumnGroup(FRAME *frame)
{
    return HandleAllColumnTags( frame, TRUE );
}

static STATUS TagHandleEndColumnGroup(FRAME *frame)
{
    return FinishColumnGroup( );
}

static STATUS TagHandleColumn(FRAME *frame)
{
    return HandleAllColumnTags( frame, FALSE );
}

static STATUS HandleAllColumnTags( FRAME *frame, BOOLEAN group )
{
    STATUS status;
    USHORT width = 0;
    WIDTH_SPECIFICATION width_spec = WS_UNDEFINED;
    HORIZONTAL_ALIGNMENT align = HA_UNDEFINED;
    USHORT span = 0;

    while (GetAttribute(frame, attrib_name, attrib_value))
    {
        if(!strcmp((char *)attrib_name, "WIDTH"))
        {
            width = (USHORT)atoi((char *)attrib_value);
            if ( width != 0 )
            {
                switch( attrib_value[ strlen((char *) attrib_value ) - 1 ] )
                {
                case '%': width_spec = WS_PERCENTAGE;   break;
                case '*': width_spec = WS_PROPORTIONAL; break;
                default:  width_spec = WS_ABSOLUTE;     break;
                }
            }
        }
        else if(!strcmp((char *)attrib_name, "SPAN"))
        {
            span = (USHORT)atoi((char *)attrib_value);
        }
        else if (IsHorizontalAlignment( &align ) != OK)
        {
#ifdef REPORT_WARNINGS
            Browser_ReportWarning("COL - Unsupported attribute (%s)\n", attrib_name);
#endif
        }
    }

    if ( group == FALSE )
    {
        status = Column( width, width_spec, span, align );
    }
    else
    {
        status = ColumnGroup( width, width_spec, span, align );
    }

    return status;
}

static STATUS TagHandleCaption(FRAME *frame)
{
    STATUS status;
    CAPTION_POSITION position = CP_TOP;
	UBYTE *szClassName = NULL;
	UBYTE *szInlineStyle = NULL;
	BOOLEAN bRTLText = GetCurrentRTLText();

    while (GetAttribute(frame, attrib_name, attrib_value))
    {
        if(!strcmp((char *)attrib_name, "ALIGN"))
        {
            StringToUpper( attrib_value );

            if (!strcmp((char *)attrib_value, "LEFT" ))
            {
                position = CP_LEFT;
            }
            else if (!strcmp((char *)attrib_value, "RIGHT" ))
            {
                position = CP_RIGHT;
            }
            else if (!strcmp((char *)attrib_value, "TOP" ))
            {
                position = CP_TOP;
            }
            else if (!strcmp((char *)attrib_value, "BOTTOM" ))
            {
                position = CP_BOTTOM;
            }
        }
#ifdef CSS_SUPPORTED
		else if(!strcmp((char *)attrib_name, "CLASS") && szClassName==NULL)
		{
			szClassName = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szClassName)
			{
				strcpy((char *)szClassName, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleCaption: szClassName");
			}
		}
		else if(!strcmp((char *)attrib_name, "STYLE") && szInlineStyle==NULL)
		{
			szInlineStyle = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szInlineStyle)
			{
				strcpy((char *)szInlineStyle, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleCaption: szInlineStyle");
			}
		}
#endif /* CSS_SUPPORTED */
	    else if (!strcmp((char *)attrib_name, "DIR"))
	    {
		    bRTLText = (!strcmp("rtl", (char *)attrib_value) ? TRUE : FALSE);
	    }
#ifdef REPORT_WARNINGS
        else
        {
            Browser_ReportWarning("CAPTION - Unsupported or duplicate attribute (%s)\n", attrib_name);
        }
#endif
    }

	PushRTLText(bRTLText);
    SetHtmlStyle(HTML_TAG_CAPTION, szClassName, szInlineStyle);
    status = TableCaption(frame, position);

#ifdef CSS_SUPPORTED
	if (szClassName)
	{
		BROWSER_free(szClassName);
		szClassName = NULL;
	}
	if (szInlineStyle)
	{
		BROWSER_free(szInlineStyle);
		szInlineStyle = NULL;
	}
#endif /* CSS_SUPPORTED */
    return status;
}

static STATUS TagHandleEndCaption(FRAME *frame)
{
	PopRTLText();
	PrevHtmlStyle();
	return OK;
}

static STATUS TagHandleHeaderGroup(FRAME *frame)
{
	HandleTagStyleOnly(frame, HTML_TAG_THEAD, (UBYTE *)"THEAD");
	return OK;
}

static STATUS TagHandleEndHeaderGroup(FRAME *frame)
{
	PopRTLText();
	PrevHtmlStyle();
	return OK;
}

static STATUS TagHandleBodyGroup(FRAME *frame)
{
	HandleTagStyleOnly(frame, HTML_TAG_TBODY, (UBYTE *)"TBODY");
	return BodyGroup( );
}

static STATUS TagHandleEndBodyGroup(FRAME *frame)
{
	PopRTLText();
	PrevHtmlStyle();
	return EndBodyGroup( );
}

static STATUS TagHandleFooterGroup(FRAME *frame)
{
	HandleTagStyleOnly(frame, HTML_TAG_TFOOT, (UBYTE *)"TFOOT");
	return OK;
}

static STATUS TagHandleEndFooterGroup(FRAME *frame)
{
	PopRTLText();
	PrevHtmlStyle();
	return OK;
}

static STATUS TagHandleTableRow(FRAME *frame)
{
    STATUS status;
	BOOLEAN bRTLText = GetCurrentRTLText();
    HORIZONTAL_ALIGNMENT align = HA_UNDEFINED;
	UBYTE *szClassName = NULL;
	UBYTE *szInlineStyle = NULL;

    while (GetAttribute(frame, attrib_name, attrib_value))
    {
#ifdef CSS_SUPPORTED
		if(!strcmp((char *)attrib_name, "CLASS") && szClassName==NULL)
		{
			szClassName = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szClassName)
			{
				strcpy((char *)szClassName, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleTableRow: szClassName");
			}
		}
		else if(!strcmp((char *)attrib_name, "STYLE") && szInlineStyle==NULL)
		{
			szInlineStyle = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szInlineStyle)
			{
				strcpy((char *)szInlineStyle, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleTableRow: szInlineStyle");
			}
		}
        else
#endif /* CSS_SUPPORTED */
		if (!strcmp((char *)attrib_name, "DIR"))
		{
			bRTLText = (!strcmp("rtl", (char *)attrib_value) ? TRUE : FALSE);
		}
		else if (IsHorizontalAlignment( &align ) != OK)
        {
#ifdef REPORT_WARNINGS
            Browser_ReportWarning("TR - Unsupported or duplicate attribute (%s)\n", attrib_name);
#endif
        }
    }

    SetHtmlStyle(HTML_TAG_TABLEROW, szClassName, szInlineStyle);
	PushRTLText(bRTLText);

    status = TableRow( align );

#ifdef CSS_SUPPORTED
	if (szClassName)
	{
		BROWSER_free(szClassName);
		szClassName = NULL;
	}
	if (szInlineStyle)
	{
		BROWSER_free(szInlineStyle);
		szInlineStyle = NULL;
	}
#endif /* CSS_SUPPORTED */
    return status;
}

static STATUS TagHandleEndTableRow(FRAME *frame)
{
    PrevHtmlStyle();
	PopRTLText();

    return OK;
}

static STATUS TagHandleTableHeader(FRAME *frame)
{
	STATUS status = HandleCellData(frame, HTML_TAG_TABLEHEADER);

    return status;
}

static STATUS TagHandleEndTableHeader(FRAME *frame)
{
	PopRTLText();

    PrevHtmlStyle();
    return OK;/* Ignore this tag as it provides us no useful information */
}

static STATUS TagHandleTableData(FRAME *frame)
{
	STATUS status = HandleCellData(frame, HTML_TAG_TABLEDATA);

    return status;
}

static STATUS TagHandleEndTableData(FRAME *frame)
{
	PopRTLText();
    PrevHtmlStyle();
    return OK;/* Ignore this tag as it provides us no useful information */
}

static STATUS HandleCellData(FRAME *frame, HTML_TAG htmlTag)
{
    STATUS status;
	BOOLEAN header;
	BOOLEAN bRTLText = GetCurrentRTLText();
    HORIZONTAL_ALIGNMENT align = HA_UNDEFINED;
    USHORT rowspan = 0;
    USHORT colspan = 0;
    LONG bg_colour, text_colour, link_colour, alink_colour;
    USHORT width = 0;
    WIDTH_SPECIFICATION width_spec = WS_UNDEFINED;
    USHORT height = 0;
    UBYTE Translucency = 0xFF;
	UBYTE *szClassName = NULL;
	UBYTE *szInlineStyle = NULL;
    WIDTH_SPECIFICATION height_spec = WS_UNDEFINED;

    GetTextColours((ULONG*)&text_colour,(ULONG*) &link_colour,(ULONG*) &alink_colour,(ULONG*) &bg_colour);

    while (GetAttribute(frame, attrib_name, attrib_value))
    {
#ifdef CSS_SUPPORTED
		if(!strcmp((char *)attrib_name, "CLASS") && szClassName==NULL)
		{
			szClassName = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szClassName)
			{
				strcpy((char *)szClassName, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"HandleCellData: szClassName");
			}
		}
		else if(!strcmp((char *)attrib_name, "STYLE") && szInlineStyle==NULL)
		{
			szInlineStyle = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szInlineStyle)
			{
				strcpy((char *)szInlineStyle, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"HandleCellData: szInlineStyle");
			}
		}
        else
#endif /* CSS_SUPPORTED */
		if( IsHorizontalAlignment( &align ) != OK )
        {
            if(!strcmp((char *)attrib_name, "ROWSPAN"))
            {
                rowspan = (USHORT)atoi((char *) attrib_value );
            }
            else if(!strcmp((char *)attrib_name, "COLSPAN"))
            {
                colspan = (USHORT)atoi((char *) attrib_value );
            }
            else if(!strcmp((char *)attrib_name, "BGCOLOR"))
            {
				bg_colour = ColourStringToTrueColour( attrib_value );
            }
            else if(!strcmp((char *)attrib_name, "WIDTH"))
            {
                width = (USHORT)atoi((char *)attrib_value);
                if ( width != 0 )
                {
                    switch( attrib_value[ strlen((char *) attrib_value ) - 1 ] )
                    {
                    case '%': width_spec = WS_PERCENTAGE;   break;
                    default:  width_spec = WS_ABSOLUTE;     break;
                    }
                }
            }
            else if(!strcmp((char *)attrib_name, "HEIGHT"))
            {
                height = (USHORT)atoi((char *) attrib_value );
                if ( height != 0 )
                {
                    switch( attrib_value[ strlen((char *) attrib_value ) - 1 ] )
                    {
                    case '%': height_spec = WS_PERCENTAGE;   break;
                    default:  height_spec = WS_ABSOLUTE;     break;
                    }
                }
            }
            else if(!strcmp((char *)attrib_name, "TRANSPARENCY"))
            {
                /* Transparency tag is 0-100(transparent) and translucency is 0-255(opaque) */
                /* so we convert between the two.                                           */
                Translucency = (UBYTE)(((100 -  (UBYTE)atoi((char *)attrib_value)) * 255) / 100);
            }
            else if(!strcmp((char *)attrib_name, "VALIGN"))
            {
                /* Ignore */
            }
			else if (!strcmp((char *)attrib_name, "DIR"))
			{
				bRTLText = (!strcmp("rtl", (char *)attrib_value) ? TRUE : FALSE);
			}
#ifdef REPORT_WARNINGS
            else
            {
                Browser_ReportWarning("TD/TH - Unsupported or duplicate attribute (%s)\n", attrib_name);
            }
#endif
        }
    }

	/* Apply the translucency to the background colour before
	   we register text colours and set the HTML style */
    if (Translucency != 0xFF)
    {

     CreateTranslucentEntry(Translucency, NearestColourRGBA((UBYTE)((bg_colour >>16)&0xff),(UBYTE)((bg_colour >>8)&0xff),(UBYTE)((bg_colour )&0xff),(UBYTE)((bg_colour >>24)&0xff)));
	 bg_colour = (bg_colour & 0x00ffffff);
     bg_colour |=  (ULONG)Translucency << 24;
    }

	/* Register any colours specified and set the HTML style */
	RegisterTextColours(text_colour, link_colour, alink_colour, bg_colour);
	SetHtmlStyle(htmlTag, szClassName, szInlineStyle);

	/* Get the actual background colour that was set on the style stack */
	GetTextColours((ULONG*)NULL,(ULONG*) NULL, (ULONG*)NULL, (ULONG*)&bg_colour);

	PushRTLText(bRTLText);

	header = (htmlTag == HTML_TAG_TABLEHEADER) ? TRUE : FALSE;
    status = CellData( align, rowspan, colspan, header, bg_colour, width, width_spec, height, height_spec );

#ifdef CSS_SUPPORTED
	if (szClassName)
	{
		BROWSER_free(szClassName);
		szClassName = NULL;
	}
	if (szInlineStyle)
	{
		BROWSER_free(szInlineStyle);
		szInlineStyle = NULL;
	}
#endif /* CSS_SUPPORTED */

    return status;
}

static STATUS IsHorizontalAlignment( HORIZONTAL_ALIGNMENT *align)
{
   STATUS status = ERROR;

   if(!strcmp((char *)attrib_name, "ALIGN"))
   {
      StringToUpper( attrib_value );
      if (!strcmp((char *)attrib_value, "LEFT" ))
      {
         *align = HA_LEFT;
      }
      else if (!strcmp((char *)attrib_value, "CENTER" ))
      {
         *align = HA_CENTER;
      }
      else if (!strcmp((char *)attrib_value, "RIGHT" ))
      {
         *align = HA_RIGHT;
      }
/*      else if (!strcmp((char *)attrib_value, "JUSTIFY" ))
         align = HA_JUSTIFY;*/
      else
      {
         *align = HA_UNDEFINED;
      }

      status = OK;
   }

   return status;
}

static STATUS TagHandleMarquee(FRAME *frame)
{
	STATUS status=OK;
	UBYTE *szClassName = NULL;
	UBYTE *szInlineStyle = NULL;

#ifdef MARQUEE_SUPPORTED
    USHORT width, height;
    USHORT border;
	USHORT scroll_delay;
	USHORT scroll_amount;
    BOOLEAN bRightToLeft = TRUE; /* Default scroll direction */

    /* setup defaults in case atributes not found */
    width = 0;
    height = GetCurrentLineSpacing();
	if (g_bAnchorOn)
	{
		/* Give the image a default border of 2 pixels which will allow its border to be drawn
		   when the image has the highlight focus */
		border=DEFAULT_BORDER_WIDTH;
	}
	else
	{
		border=0;
	}
	scroll_delay = MARQUEE_DEFAULT_SCROLL_DELAY;
	scroll_amount = MARQUEE_DEFAULT_SCROLL_AMOUNT;

    while (GetAttribute(frame, attrib_name, attrib_value))
    {
        if(!strcmp((char *)attrib_name, "WIDTH"))
        {
            width = (USHORT)atoi((char *)attrib_value);
            if ( width != 0 )
            {
                switch( attrib_value[ strlen((char *) attrib_value ) - 1 ] )
                {
					case '%':
						{
							USHORT spare_width = GetSpareWidth();
							USHORT perc_width = (USHORT)((frame->rect.width * width) / 100);
							if (perc_width <= spare_width)
							{
								width = perc_width;
							}
							else
							{
								width = spare_width;
							}
						}
						break;
					default:
						break;
                }
            }

        }
        else if(!strcmp((char *)attrib_name, "HEIGHT"))
        {
            height = (USHORT)atoi((char *)attrib_value);
        }
        else if(!strcmp((char *)attrib_name, "SCROLLDELAY"))
        {
            scroll_delay = (USHORT)atoi((char *)attrib_value);
        }
        else if(!strcmp((char *)attrib_name, "SCROLLAMOUNT"))
        {
            scroll_amount = (USHORT)atoi((char *)attrib_value);
        }
        else if(!strcmp((char *)attrib_name, "DIRECTION"))
        {
            StringToUpper( attrib_value );
            if (!strcmp((char *)attrib_value, "RIGHT"))
            {
                bRightToLeft = FALSE;
            }
            else
            {
                bRightToLeft = TRUE;
            }
        }
        else if(!strcmp((char *)attrib_name, "BORDER"))
        {
            border = (USHORT)atoi((char *)attrib_value);
			if (border > 8)
			{
				/* Core object border width has limit of 8 pixels */
				border = 8;
			}
        }
#ifdef CSS_SUPPORTED
		else if(!strcmp((char *)attrib_name, "CLASS") && szClassName==NULL)
		{
			szClassName = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szClassName)
			{
				strcpy((char *)szClassName, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleMarquee: szClassName");
			}
		}
		else if(!strcmp((char *)attrib_name, "STYLE") && szInlineStyle==NULL)
		{
			szInlineStyle = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szInlineStyle)
			{
				strcpy((char *)szInlineStyle, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleMarquee: szInlineStyle");
			}
		}
#endif /* CSS_SUPPORTED */
#ifdef REPORT_WARNINGS
        else
        {
            Browser_ReportWarning("MARQUEE - Unsupported or duplicate attribute (%s)\n", attrib_name);
        }
#endif
    }

    SetHtmlStyle(HTML_TAG_MARQUEE, szClassName, szInlineStyle);
	status=Marquee_CreateMarquee(frame, width, height, border, scroll_delay, scroll_amount, bRightToLeft);

#ifdef CSS_SUPPORTED
	if (szClassName)
	{
		BROWSER_free(szClassName);
		szClassName = NULL;
	}
	if (szInlineStyle)
	{
		BROWSER_free(szInlineStyle);
		szInlineStyle = NULL;
	}
#endif /* CSS_SUPPORTED */

#else /* MARQUEE_SUPPORTED */
    while (GetAttribute(frame, attrib_name, attrib_value))
    {
        /* Ignore all attributes and just output the text */
    }
#ifdef REPORT_WARNINGS
    Browser_ReportWarning("MARQUEE not supported\n");
#endif
#endif /* MARQUEE_SUPPORTED */

	return(status);
}

static STATUS TagHandleEndMarquee(FRAME *frame)
{
	PrevHtmlStyle();
	return(OK);
}

static STATUS TagHandleSpacer(FRAME *frame)
{
	STATUS status=OK;

#ifdef SPACER_SUPPORTED
    USHORT width, height;

    /* setup defaults in case atributes not found */
    width = 0;
    height = GetCurrentLineSpacing();

    while (GetAttribute(frame, attrib_name, attrib_value))
    {
        if(!strcmp((char *)attrib_name, "WIDTH"))
        {
            width = (USHORT)atoi((char *)attrib_value);
        }
        else if(!strcmp((char *)attrib_name, "HEIGHT"))
        {
            height = (USHORT)atoi((char *)attrib_value);
        }
        else if(!strcmp((char *)attrib_name, "TYPE"))
        {
            /* Ignore */
        }
#ifdef REPORT_WARNINGS
        else
        {
            Browser_ReportWarning("SPACER - Unsupported attribute (%s)\n", attrib_name);
        }
#endif
    }

	status = DrawSpacer(width, height);

#else /* SPACER_SUPPORTED */
    while (GetAttribute(frame, attrib_name, attrib_value))
    {
        /* remove any attributes */
    }
#ifdef REPORT_WARNINGS
    Browser_ReportWarning("SPACER not supported\n");
#endif

#endif /* SPACER_SUPPORTED */

	return(status);
}

static STATUS TagHandleObject(FRAME *frame)
{
	STATUS status = OK;
    USHORT width = 0;
	USHORT height = 0;
    UBYTE *szData = NULL;
	UBYTE *szType = NULL;
	UBYTE *szName = NULL;
	UBYTE *szClassName = NULL;
	UBYTE *szInlineStyle = NULL;
	URL_SCHEME_TYPE url_type;
#ifdef ATVEF_TRIGGERS_SUPPORTED
    UBYTE *szId = NULL;
#endif /* ATVEF_TRIGGERS_SUPPORTED */
	IMAGE_ALIGN align = IA_BOTTOM;
	/* Give images a default border size which will allow the
	   border to be drawn when the image has the highlight focus */
	USHORT border = g_bAnchorOn ? DEFAULT_BORDER_WIDTH : 0;

#ifdef INPUT_VIDEO_WINDOW_SUPPORTED
    USHORT horz_value=0, vert_value=0, width_value=0, height_value=0;
    WIDTH_SPECIFICATION horz_value_spec = WS_UNDEFINED;
    WIDTH_SPECIFICATION vert_value_spec = WS_UNDEFINED;
    WIDTH_SPECIFICATION width_value_spec = WS_UNDEFINED;
    WIDTH_SPECIFICATION height_value_spec = WS_UNDEFINED;
#endif /* INPUT_VIDEO_WINDOW_SUPPORTED */

    /* setup defaults in case atributes not found */
    width = 0;
    height = GetCurrentLineSpacing();

    while (GetAttribute(frame, attrib_name, attrib_value))
    {
        if(!strcmp((char *)attrib_name, "WIDTH"))
        {
            width = (USHORT)atoi((char *)attrib_value);
        }
        else if(!strcmp((char *)attrib_name, "HEIGHT"))
        {
            height = (USHORT)atoi((char *)attrib_value);
        }
#ifdef INPUT_VIDEO_WINDOW_SUPPORTED
        else if(!strcmp((char *)attrib_name, "INPUT_HORIZ"))
        {
            horz_value = (USHORT)atoi((char *)attrib_value);
			horz_value_spec = WS_ABSOLUTE;
            if ( horz_value != 0 )
            {
				if (attrib_value[ strlen((char *) attrib_value ) - 1 ] == '%')
                {
					horz_value_spec = WS_PERCENTAGE;
				}
            }
        }
        else if(!strcmp((char *)attrib_name, "INPUT_VERT"))
        {
            vert_value = (USHORT)atoi((char *)attrib_value);
			vert_value_spec = WS_ABSOLUTE;
            if ( vert_value != 0 )
            {
				if (attrib_value[ strlen((char *) attrib_value ) - 1 ] == '%')
                {
					vert_value_spec = WS_PERCENTAGE;
				}
            }
        }
        else if(!strcmp((char *)attrib_name, "INPUT_WIDTH"))
        {
            width_value = (USHORT)atoi((char *)attrib_value);
			width_value_spec = WS_ABSOLUTE;
            if ( width_value != 0 )
            {
				if (attrib_value[ strlen((char *) attrib_value ) - 1 ] == '%')
                {
					width_value_spec = WS_PERCENTAGE;
				}
            }
        }
        else if(!strcmp((char *)attrib_name, "INPUT_HEIGHT"))
        {
            height_value = (USHORT)atoi((char *)attrib_value);
			height_value_spec = WS_ABSOLUTE;
            if ( height_value != 0 )
            {
				if (attrib_value[ strlen((char *) attrib_value ) - 1 ] == '%')
                {
					height_value_spec = WS_PERCENTAGE;
				}
            }
        }
#endif /* INPUT_VIDEO_WINDOW_SUPPORTED */
        else if(!strcmp((char *)attrib_name, "DATA") && szData==NULL)
        {
			szData = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szData)
			{
				strcpy((char *)szData, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleObject: szData");
			}
        }
        else if(!strcmp((char *)attrib_name, "TYPE") && szType==NULL)
        {
			szType = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szType)
			{
				StringToUpper(attrib_value);
				strcpy((char *)szType, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleObject: szType");
			}
        }
#ifdef ATVEF_TRIGGERS_SUPPORTED
        else if(!strcmp((char *)attrib_name, "ID") && szId == NULL)
        {
            szId = BROWSER_malloc(strlen((char *)attrib_value) + 1);
            if (szId)
            {
                strcpy((char *)szId, (char *)attrib_value);
            }
            else
            {
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleObject: szId");
            }
        }
#endif /* ATVEF_TRIGGERS_SUPPORTED */
		else if(!strcmp((char *)attrib_name, "NAME") && szName==NULL)
		{
			szName = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szName)
			{
				strcpy((char *)szName, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleObject: szName");
			}
		}
		else if(!strcmp((char *)attrib_name, "CLASS") && szClassName==NULL)
		{
			szClassName = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szClassName)
			{
				strcpy((char *)szClassName, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleObject: szClassName");
			}
		}
		else if(!strcmp((char *)attrib_name, "STYLE") && szInlineStyle==NULL)
		{
			szInlineStyle = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szInlineStyle)
			{
				strcpy((char *)szInlineStyle, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TagHandleObject: szInlineStyle");
			}
		}
        else if(!strcmp((char *)attrib_name, "BORDER"))
        {
            border = GetImageBorderSize(attrib_value);
        }
		else if(!strcmp((char *)attrib_name, "ALIGN"))
		{
            align = GetImageAlignment(attrib_value);
		}
#ifdef REPORT_WARNINGS
        else
        {
            Browser_ReportWarning("OBJECT - Unsupported or duplicate attribute (%s)\n", attrib_name);
        }
#endif
    }

	/* Video window - will be assumed if no MIME type specified */
	if (!szType || !strcmp((char *)szType, "VIDEO/MPEG"))
	{
		/* SteveT: Only handle data="tv:" object tags at the moment */
		APIGetURLSchemeType(szData, &url_type);

		if (szData && width && height && (url_type==URL_SCHEME_TV))
		{
			status = Image_AddVideoObject(width, height, 0, IA_BOTTOM);
#ifdef INPUT_VIDEO_WINDOW_SUPPORTED
			if ((horz_value_spec != WS_UNDEFINED)
				&& (vert_value_spec != WS_UNDEFINED)
				&& (width_value_spec != WS_UNDEFINED)
				&& (height_value_spec != WS_UNDEFINED))
			{
				Video_SetInputWindow(horz_value, horz_value_spec,
									 vert_value, vert_value_spec,
									 width_value, width_value_spec,
									 height_value, height_value_spec);
			}
#endif /* INPUT_VIDEO_WINDOW_SUPPORTED */
		}
	}
	/* Image i.e. GIF or PNG */
	else if (!strcmp((char *)szType, "IMAGE/GIF") || !strcmp((char *)szType, "IMAGE/PNG"))
	{
		/* Must have data for the image */
		if (szData)
		{
			status = Image_AddBitmap(frame, szData, NULL, NULL, szName, width, height, border, align, FALSE, NULL);
		}
	}
#ifdef ATVEF_TRIGGERS_SUPPORTED
    /* ATVEF Receiver object */
    else if (!strcmp((char *)szType, "APPLICATION/TVE-TRIGGER"))
    {
        CreateJSReceiverObject(g_JavascriptContext, frame, szId);
    }
#endif /* ATVEF_TRIGGERS_SUPPORTED */

	/* An error has occured */
	if (status == ERROR)
	{
		/* Set the HTML style for any alternative text and
		   reset the status to prevent stopping HTML rendering */
		SetHtmlStyle(HTML_TAG_OBJECT, szClassName, szInlineStyle);
		status = OK;
	}
	else
	{
		/* Throw away any HTML up until the closing tag to ignore any
	       alternative text that has been placed between OBJECT tags */
		EatToTag(frame, (UBYTE *)"</OBJECT>");
	}

	if (szData)
	{
		BROWSER_free(szData);
		szData = NULL;
	}
	if (szType)
	{
		BROWSER_free(szType);
		szType = NULL;
	}
#ifdef ATVEF_TRIGGERS_SUPPORTED
    if (szId)
    {
        BROWSER_free(szId);
        szId = NULL;
    }
#endif /* ATVEF_TRIGGERS_SUPPORTED */
	if (szName)
	{
		BROWSER_free(szName);
		szName = NULL;
	}
	if (szClassName)
	{
		BROWSER_free(szClassName);
		szClassName = NULL;
	}
	if (szInlineStyle)
	{
		BROWSER_free(szInlineStyle);
		szInlineStyle = NULL;
	}

    return(status);
}

static STATUS TagHandleEndObject(FRAME *frame)
{
	PrevHtmlStyle();
	return OK;
}

static STATUS TagHandleDelete(FRAME *frame)
{
	HandleTagStyleOnly(frame, HTML_TAG_DELETE, (UBYTE *)"DEL");
	return OK;
}

static STATUS TagHandleEndDelete(FRAME *frame)
{
	PopRTLText();
    PrevHtmlStyle();
	return OK;
}

static STATUS TagHandleInsert(FRAME *frame)
{
	HandleTagStyleOnly(frame, HTML_TAG_INSERT, (UBYTE *)"INS");
	return OK;
}

static STATUS TagHandleEndInsert(FRAME *frame)
{
	PopRTLText();
    PrevHtmlStyle();
	return OK;
}

/*****************************************************************************
*
* Function Name : HandleTagStyleOnly
* Description   : Handles just the style attributes specified for an HTML
*                 tag (i.e. CLASS, STYLE) and sets the HTML style
*                 appropriately.  This allows CSS styles to be tied to tags
*                 where no tag specific processing is performed (e.g. DFN,
*                 CODE, Q...) i.e. tags that the Browser is just aware of.
*                 This must only be used for tags that can gaurantee the
*                 occurance of an end tag i.e. </SOMETAGNAME>
*
* Parameters    : FRAME *, HTML_TAG, UBYTE *
* Changes       :
* Returns       : STATUS
*
*****************************************************************************/
static STATUS HandleTagStyleOnly(FRAME *frame, HTML_TAG htmlTag, UBYTE *szTagName)
{
	UBYTE *szClassName = NULL;
	UBYTE *szInlineStyle = NULL;
	BOOLEAN bRTLText = GetCurrentRTLText();

    while (GetAttribute(frame, attrib_name, attrib_value))
    {
#ifdef CSS_SUPPORTED
		if(!strcmp((char *)attrib_name, "CLASS") && szClassName==NULL)
		{
			szClassName = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szClassName)
			{
				strcpy((char *)szClassName, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"HandleTagStyleOnly: szClassName");
			}
		}
		else if(!strcmp((char *)attrib_name, "STYLE") && szInlineStyle==NULL)
		{
			szInlineStyle = BROWSER_malloc(strlen((char *)attrib_value)+1);
			if (szInlineStyle)
			{
				strcpy((char *)szInlineStyle, (char *)attrib_value);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"HandleTagStyleOnly: szInlineStyle");
			}
		}
        else
#endif /* CSS_SUPPORTED */
		if (!strcmp((char *)attrib_name, "DIR"))
		{
			bRTLText = (!strcmp("rtl", (char *)attrib_value) ? TRUE : FALSE);
		}
        else
		{
#ifdef REPORT_WARNINGS
			/* Need a tag name to report the warning for */
			if (szTagName)
			{
				Browser_ReportWarning("%s - Unsupported or duplicate attribute (%s)\n", szTagName, attrib_name);
			}
			else
			{
				Browser_ReportWarning("unknown tag - Unsupported or duplicate attribute (%s)\n", attrib_name);
			}
#endif
        }
    }

	PushRTLText(bRTLText);
    SetHtmlStyle(htmlTag, szClassName, szInlineStyle);

#ifdef CSS_SUPPORTED
	if (szClassName)
	{
		BROWSER_free(szClassName);
		szClassName = NULL;
	}
	if (szInlineStyle)
	{
		BROWSER_free(szInlineStyle);
		szInlineStyle = NULL;
	}
#endif /* CSS_SUPPORTED */

	return OK;
}

/*****************************************************************************
*
* Function Name : ProcessHTTPRefreshContent
* Description   : Parses the content string of a HTTP-EQUIV refresh tag and
*                 sets a timeout for the refresh.  If no timeout was
*                 specified then the refresh is triggered immediately.
*
* Parameters    : FRAME *, UBYTE *
* Changes       :
* Returns       :
*
*****************************************************************************/
static void ProcessHTTPRefreshContent(FRAME *frame, UBYTE *szContent)
{
	UBYTE *szUrl = NULL;
	UBYTE *szContentCpy = NULL;
	UBYTE *p = NULL;   /* General purpose pointer */
	USHORT timeout = 0;

	szContentCpy = BROWSER_malloc(strlen((char *)szContent) + 1);

	if (szContentCpy)
	{
		strcpy((char *)szContentCpy, (char *)szContent);
		StringToUpper(szContentCpy);

		p = (UBYTE *)strchr((char *)szContentCpy, ';');

		if (p)
		{
			p = (UBYTE *)strstr((char *)p, "URL");

			if (p)
			{
				BOOLEAN bFoundEquals = FALSE;

				/* Move past URL keyword */
				p += 3;

				do
				{
					if (*p == '=')
					{
						bFoundEquals = TRUE;
					}
					else if (!IS_WHITE_SPACE(*p))
					{
						if (bFoundEquals)
						{
							szUrl = BROWSER_malloc(strlen((char *)p) + 1);

							if (szUrl)
							{
								/* Copy the URL from the original content string */
								strcpy((char *)szUrl, (char *)(szContent + (p - szContentCpy)));
							}
							/* Out of memory */
							else
							{
								Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"ProcessHTTPRefreshContent: szUrl");
							}
						}
						break;
					}
				}
				while (*(++p) != '\0');
			}
		}

		/* Convert the timeout value */
		timeout = (USHORT)atoi((char *)szContent);

		/* If there is a time interval to set */
		if (timeout)
		{
			/* Set the timeout - use the URL of the frame
			   is no URL was specified */
			SetHTTPRefreshTimeout(frame, timeout, szUrl ? szUrl : frame->szSrc);
		}
		/* Otherwise go to the refresh page now */
		else
		{
			UBYTE newUrl[MAX_HREF + 1];

			ResolveURL(frame, szUrl ? szUrl : frame->szSrc, newUrl);
			GoToNewPage(newUrl, frame, NULL, TRUE);
		}

		if (szUrl)
		{
			BROWSER_free(szUrl);
		}
		/* Free content copy */
		BROWSER_free(szContentCpy);
	}
	/* Out of memory */
	else
	{
		Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"ProcessHTTPRefreshContent: szContentCpy");
	}
}

/*****************************************************************************
*
* Function Name : GetImageBorderSize
* Description   : Determines the image border size from an image border size
*                 string ensuring that:
*
*                 1) The border does not exceed the maximum allowed size
*                 2) The border size is not less than the DEFAULT_BORDER_WIDTH
*                    if we are within an anchor tag
*
* Parameters    : UBYTE *
* Changes       :
* Returns       : USHORT
*
*****************************************************************************/
static USHORT GetImageBorderSize(UBYTE *szBorderSize)
{
	USHORT borderSize = 0;

	if (szBorderSize && *szBorderSize)
	{
		borderSize = (USHORT)atoi((char *)szBorderSize);

		if (borderSize > 8)
		{
			/* Core object border width has limit of 8 pixels */
			borderSize = 8;
		}
	}
	if (g_bAnchorOn && (borderSize < DEFAULT_BORDER_WIDTH))
	{
		/* Give the image a default border of 2 pixels which will allow
           its border to be drawn when the image has the highlight focus */
		borderSize = DEFAULT_BORDER_WIDTH;
	}
	return borderSize;
}


/*****************************************************************************
*
* Function Name : GetImageAlignment
* Description   : Determines the image alignment from an image alignment
*                 string
*
* Parameters    : UBYTE *
* Changes       :
* Returns       : IMAGE_ALIGN
*
*****************************************************************************/
static IMAGE_ALIGN GetImageAlignment(UBYTE *szAlign)
{
	/* Default alignment is bottom */
	IMAGE_ALIGN align = IA_BOTTOM;

	StringToUpper(szAlign);

	if(!strcmp((char *)attrib_value, "TOP"))
	{
		align = IA_TOP;
	}
	else if(!strcmp((char *)attrib_value, "LEFT"))
	{
		align = IA_LEFT;
	}
	else if(!strcmp((char *)attrib_value, "RIGHT"))
	{
		align = IA_RIGHT;
	}
	else if(!strcmp((char *)attrib_value, "MIDDLE"))
	{
		align = IA_MIDDLE;
	}
	return align;
}


void StringToUpper( UBYTE *string )
{
   while( *string )
   {
      *string = (UBYTE)toupper( *string );
      string++;
   }
}

/* HTML Tag to id and handler - array MUST be in alphabetical order for efficient searching */
static const HTML_TAG_ID_HANDLER html_tag_to_id_handler[] = {
    {"!--",         HTML_TAG_SGMLCOMMENT,       { TagHandleSGMLComment,     NULL } },
    {"!DOCTYPE",    HTML_TAG_DOCTYPE,           { TagHandleDoctype,         NULL  } },
    {"A",           HTML_TAG_ANCHOR,            { TagHandleAnchor,          TagHandleEndAnchor  } },
	{"ABBR",        HTML_TAG_ABBREVIATION,      { TagHandleAbbreviation,    TagHandleEndAbbreviation  } },
    {"B",           HTML_TAG_BOLD,              { TagHandleBold,            TagHandleEndBold  } },
    {"BASE",        HTML_TAG_BASE,              { TagHandleBase,            NULL  } },
    {"BIG",         HTML_TAG_BIG,               { TagHandleBig,             TagHandleEndBig  } },
	{"BLOCKQUOTE",  HTML_TAG_BLOCKQUOTATION,    { TagHandleBlockquote,      TagHandleEndBlockquote  } },
    {"BODY",        HTML_TAG_BODY,              { TagHandleBody,            TagHandleEndBody  } },
    {"BR",          HTML_TAG_BR,                { TagHandleLineBreak,       NULL  } },
    {"CAPTION",     HTML_TAG_CAPTION,           { TagHandleCaption,         TagHandleEndCaption  } },
    {"CENTER",      HTML_TAG_CENTER,            { TagHandleCenter,          TagHandleEndCenter  } },
	{"CITE",        HTML_TAG_CITATION,          { TagHandleCitation,        TagHandleEndCitation  } },
	{"CODE",        HTML_TAG_CODE,              { TagHandleCode,            TagHandleEndCode  } },
    {"COL",         HTML_TAG_COL,               { TagHandleColumn,          NULL  } },
    {"COLGROUP",    HTML_TAG_COLGROUP,          { TagHandleColumnGroup,     TagHandleEndColumnGroup  } },
    {"COMMENT",     HTML_TAG_COMMENT,           { TagHandleComment,         NULL  } },
    {"DD",          HTML_TAG_DEFINITIONDESC,    { TagHandleDefinitionDesc,  TagHandleEndDefinitionDesc  } },
	{"DEL",         HTML_TAG_DELETE,            { TagHandleDelete,          TagHandleEndDelete  } },
	{"DFN",         HTML_TAG_DEFINITION,        { TagHandleDefinition,      TagHandleEndDefinition  } },
    {"DIR",         HTML_TAG_DIR,               { TagHandleUnorderedList,   TagHandleEndUnorderedList  } },
    {"DIV",         HTML_TAG_DIV,               { TagHandleDiv,             TagHandleEndDiv  } },
    {"DL",          HTML_TAG_DEFINITIONLIST,    { TagHandleDefinitionList,  TagHandleEndDefinitionList  } },
    {"DT",          HTML_TAG_DEFINITIONTERM,    { TagHandleDefinitionTerm,  TagHandleEndDefinitionTerm  } },
    {"EM",          HTML_TAG_EMPHASIS,          { TagHandleEmphasis,        TagHandleEndEmphasis  } },
    {"FONT",        HTML_TAG_FONT,              { TagHandleFont,            TagHandleEndFont  } },
    {"FORM",        HTML_TAG_FORM,              { TagHandleForm,            TagHandleEndForm  } },
    {"FRAME",       HTML_TAG_FRAME,             { TagHandleFrame,           NULL  } },
    {"FRAMESET",    HTML_TAG_FRAMESET,          { TagHandleFrameset,        TagHandleEndFrameset  } },
    {"H1",          HTML_TAG_H1,                { TagHandleHeader1,         TagHandleEndHeader1  } },
    {"H2",          HTML_TAG_H2,                { TagHandleHeader2,         TagHandleEndHeader2  } },
    {"H3",          HTML_TAG_H3,                { TagHandleHeader3,         TagHandleEndHeader3  } },
    {"H4",          HTML_TAG_H4,                { TagHandleHeader4,         TagHandleEndHeader4  } },
    {"H5",          HTML_TAG_H5,                { TagHandleHeader5,         TagHandleEndHeader5  } },
    {"H6",          HTML_TAG_H6,                { TagHandleHeader6,         TagHandleEndHeader6  } },
    {"HEAD",        HTML_TAG_HEAD,              { TagHandleHead,            TagHandleEndHead  } },
    {"HR",          HTML_TAG_HR,                { TagHandleHorizRule,       NULL  } },
    {"HTML",        HTML_TAG_HTML,              { TagHandleHTML,            TagHandleEndHTML  } },
    {"I",           HTML_TAG_ITALIC,            { TagHandleItalic,          TagHandleEndItalic  } },
    {"IMG",         HTML_TAG_IMG,               { TagHandleImage,           NULL  } },
    {"INPUT",       HTML_TAG_INPUT,             { TagHandleInput,           NULL  } },
	{"INS",         HTML_TAG_INSERT,            { TagHandleInsert,          TagHandleEndInsert  } },
	{"KBD",         HTML_TAG_KEYBOARD,          { TagHandleKeyboard,        TagHandleEndKeyboard  } },
	{"LABEL",       HTML_TAG_LABEL,             { TagHandleLabel,           TagHandleEndLabel  } },
    {"LI",          HTML_TAG_LISTITEM,          { TagHandleListItem,        TagHandleEndListItem  } },
    {"LINK",        HTML_TAG_LINK,              { TagHandleLink,            NULL  } },
	{"MARQUEE",		HTML_TAG_MARQUEE,           { TagHandleMarquee,		    TagHandleEndMarquee  } },
    {"MENU",        HTML_TAG_MENU,              { TagHandleUnorderedList,   TagHandleEndUnorderedList  } },
    {"META",        HTML_TAG_META,              { TagHandleMeta,            NULL } },
    {"NOFRAMES",    HTML_TAG_NOFRAMES,          { TagHandleNoFrames,        TagHandleEndNoFrames  } },
    {"NOSCRIPT",    HTML_TAG_NOSCRIPT,          { TagHandleNoScript,        NULL  } },
    {"OBJECT",      HTML_TAG_OBJECT,            { TagHandleObject,          TagHandleEndObject  } },
    {"OL",          HTML_TAG_ORDEREDLIST,       { TagHandleOrderedList,     TagHandleEndOrderedList  } },
    {"OPTION",      HTML_TAG_OPTION,            { TagHandleOption,          TagHandleEndOption  } },
    {"P",           HTML_TAG_PARAGRAPH,         { TagHandleParagraph,       TagHandleEndParagraph } },
    {"PRE",         HTML_TAG_PREFORMATTED,      { TagHandlePreformatted,    TagHandleEndPreformatted  } },
	{"Q",           HTML_TAG_QUOTATION,         { TagHandleQuotation,       TagHandleEndQuotation  } },
	{"SAMP",        HTML_TAG_SAMPLE,            { TagHandleSample,          TagHandleEndSample  } },
#ifdef SCALE_FORM_ELEMENTS_SUPPORTED
    {"SCALE",       HTML_TAG_SCALE,             { TagHandleScale,           NULL  } },
#endif /* SCALE_FORM_ELEMENTS_SUPPORTED */
    {"SCRIPT",      HTML_TAG_SCRIPT,            { TagHandleScript,          TagHandleEndScript  } },
    {"SELECT",      HTML_TAG_SELECT,            { TagHandleSelect,          TagHandleEndSelect  } },
    {"SMALL",       HTML_TAG_SMALL,             { TagHandleSmall,           TagHandleEndSmall  } },
	{"SPACER",		HTML_TAG_SPACER,            { TagHandleSpacer,		    NULL  } },
    {"SPAN",        HTML_TAG_SPAN,              { TagHandleSpan,            TagHandleEndSpan  } },
    {"STRONG",      HTML_TAG_STRONG,            { TagHandleStrong,          TagHandleEndStrong  } },
	{"SUB",         HTML_TAG_SUBSCRIPT,         { TagHandleSubscript,       TagHandleEndSubscript  } },
	{"SUP",         HTML_TAG_SUPERSCRIPT,       { TagHandleSuperscript,     TagHandleEndSuperscript  } },
    {"TABLE",       HTML_TAG_TABLE,             { TagHandleTable,           TagHandleEndTable  } },
    {"TBODY",       HTML_TAG_TBODY,             { TagHandleBodyGroup,       TagHandleEndBodyGroup  } },
    {"TD",          HTML_TAG_TABLEDATA,         { TagHandleTableData,       TagHandleEndTableData  } },
    {"TEXTAREA",    HTML_TAG_TEXTAREA,          { TagHandleTextArea,        TagHandleEndTextArea  } },
	{"TFOOT",       HTML_TAG_TFOOT,             { TagHandleFooterGroup,     TagHandleEndFooterGroup  } },
    {"TH",          HTML_TAG_TABLEHEADER,       { TagHandleTableHeader,     TagHandleEndTableHeader  } },
	{"THEAD",       HTML_TAG_THEAD,             { TagHandleHeaderGroup,     TagHandleEndHeaderGroup  } },
    {"TITLE",       HTML_TAG_TITLE,             { TagHandleTitle,           TagHandleEndTitle  } },
    {"TR",          HTML_TAG_TABLEROW,          { TagHandleTableRow,        TagHandleEndTableRow  } },
    {"TT",          HTML_TAG_TELETYPE,          { TagHandleTeletype,        TagHandleEndTeletype  } },
    {"UL",          HTML_TAG_UNORDEREDLIST,     { TagHandleUnorderedList,   TagHandleEndUnorderedList  } },
	{"VAR",         HTML_TAG_VARIABLE,          { TagHandleVariable,        TagHandleEndVariable  } },
};

/* Returns the HTML_TAG_HNDL corresponding to the given HTML tag string */
const HTML_TAG_ID_HANDLER *GetHTMLTagHandler(UBYTE *szHtmlTagString)
{
    int count, bottom_count = 0, top_count = (int)NUM_ELEMENTS(html_tag_to_id_handler);
    int cmp;
    const HTML_TAG_ID_HANDLER *ret_html_tag_handler = NULL;

    /* Using a binary chop here instead of a dumb search saves around 85% of the iterations! */
    do
    {
        count = (((top_count - bottom_count) / 2) + bottom_count);

        cmp = strcmp(html_tag_to_id_handler[count].szHtmlTag, (char *)szHtmlTagString);
        if (!cmp)
        {
            ret_html_tag_handler = &html_tag_to_id_handler[count];
            break; /* out of the while loop */
        }
        else if ((cmp>0) && (top_count != count))
        {
            top_count = count;
        }
        else if ((cmp<0) && (bottom_count != count))
        {
            bottom_count = count;
        }
        else
        {
            /* exit case */
            top_count = bottom_count;
        }
    } while (top_count != bottom_count);

    return(ret_html_tag_handler);
}


#ifdef CSS_SUPPORTED
/*****************************************************************************
*
* Function Name : GetHTMLTag
* Description   : Returns the HTML_TAG enumeration corresponding to a given
*                 HTML tag string
*
* Parameters    : UBYTE *
* Changes       :
* Returns       : HTML_TAG
*
*****************************************************************************/
HTML_TAG GetHTMLTag(UBYTE *szHtmlTagString)
{
	int pos, lowerPos = 0, upperPos = (int)NUM_ELEMENTS(html_tag_to_id_handler);

	int cmp;
    HTML_TAG htmlTag = INVALID_HTML_TAG;

	/* Binary search for HTML tag*/
    do
    {
        pos = (((upperPos - lowerPos) / 2) + lowerPos);

        cmp = strcmp(html_tag_to_id_handler[pos].szHtmlTag, (char *)szHtmlTagString);

        if (!cmp)
        {
            htmlTag = html_tag_to_id_handler[pos].html_tag;
            break;
        }
        else if ((cmp>0) && (upperPos != pos))
        {
            upperPos = pos;
        }
        else if ((cmp<0) && (lowerPos != pos))
        {
            lowerPos = pos;
        }
        else
        {
            upperPos = lowerPos;
        }
    } while (upperPos != lowerPos);

    return htmlTag;
}
#endif /* CSS_SUPPORTED */


#ifdef REPORT_WARNINGS
/*****************************************************************************
*
* Function Name : GetHTMLTagString
* Description   : Gets the HTML tag string for a given HTML tag ID e.g. "BODY"
*                 for HTML_TAG_BODY; "A" for HTML_TAG_ANCHOR etc.
*
* Arguments     : IN: tagId - HTML tag ID
* Modifies      :
* Returns       : HTML tag string (in upper case) or NULL if no such tag ID
*
*****************************************************************************/
UBYTE *GetHTMLTagString(HTML_TAG tagId)
{
    UBYTE *rval = NULL;

    int numEntries = NUM_ELEMENTS(html_tag_to_id_handler);
    int i;

    /* Search all entries in our HTML tag handler list */
    for (i = 0; i < numEntries; i++)
    {
        /* Use the tag string for any match */
        if (html_tag_to_id_handler[i].html_tag == tagId)
        {
            rval = (UBYTE *)html_tag_to_id_handler[i].szHtmlTag;
            break;
        }
    }
    return rval;
}
#endif /*REPORT_WARNINGS*/

