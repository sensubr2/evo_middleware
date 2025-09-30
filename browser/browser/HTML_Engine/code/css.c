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
*  Task/Module Name    :  CSS1 (Cascading Style Sheets) handler
*  File Name           :  css.c
*  Author              :  Steve Taylor
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.41.1.2  $$Author:   sujayb  $$Date:   Mar 14 2007 20:31:18  $
*
******************************************************************************/

#include <string.h> /* strcmp, strstr... */
#include <ctype.h>  /* toupper, tolower... */
#include <stdlib.h> /* atoi */

#include "brow_cfg.h"

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"
#include "apigui.h"
#include "apigui32.h"
#include "apiofs.h"		/* #include'd for brow_lib.h */
#include "api_ieng.h"

#include "jsapi.h"

#include "brow_lib.h"

#include "frame.h"
#include "browser.h"
#include "apiofs.h"
#include "contobj.h"
#include "bpalette.h"
#include "htmltag.h"
#include "htmltext.h"
#include "css.h"
#include "actobj.h"
#ifdef FORMS_INCLUDED
#include "form.h"
#endif
#include "table.h"

#include "apiofs.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"

#ifdef CSS_SUPPORTED
#include "htmlpars.h"
#include "contobj.h"
#endif /* CSS_SUPPORTED */

#define MIN_FONTSIZE (1)
#define MAX_FONTSIZE (7)

#define HTML_FONT_SIZE_1    (14)
#define HTML_FONT_SIZE_2    (16)
#define HTML_FONT_SIZE_3    (20)
#define HTML_FONT_SIZE_4    (24)
#define HTML_FONT_SIZE_5    (28)
#define HTML_FONT_SIZE_6    (32)
#define HTML_FONT_SIZE_7    (36)

#define DEFAULT_FONT_SIZE (HTML_FONT_SIZE_3)

#define TS_STACK_DEPTH (20) /* 20 levels of nested Tags should be enough */

static UBYTE ts_level = 0;
static UBYTE max_ts_level = 0;
static BOOLEAN f_bTSStackInitialised = FALSE;

typedef struct tagHtmlStyleStack
{
    HTML_TAG htmlTag;
    FONT_FORMAT_TRUECOLOUR*fontFormat;
    UBYTE pointSize;
    ULONG textColour;
    ULONG linkColour;
    ULONG alinkColour;
    ULONG bgColour;
    UBYTE fontStyle;
    UBYTE *szFontFaceName;
    UBYTE u8RenderMode;
#ifdef CSS_SUPPORTED
	UBYTE *szClassName;
	BOOLEAN bAlignmentSet;
#endif
} HTML_STYLE_STACK;

static HTML_STYLE_STACK ts_stack[TS_STACK_DEPTH];

/* Flags whether style settings have been registered for the current HTML tag */
static BOOLEAN f_bFontSizeColourRegistered = FALSE;
static BOOLEAN f_bTextColoursRegistered = FALSE;

/* Style settings that can be registered */
static UBYTE *f_reg_szFontFaceName = NULL;
static UBYTE f_reg_pointSize = 0;

static ULONG f_reg_textColour = 0;
static ULONG f_reg_linkColour = 0;
static ULONG f_reg_alinkColour = 0;
static ULONG f_reg_bgColour = 0;
static UBYTE f_reg_renderMode = 0;
static HORIZONTAL_ALIGNMENT f_reg_alignment = HA_UNDEFINED;

static USHORT f_CurrentLineSpacing = 0;

typedef struct tagFontFormat_List
{
    FONT_FORMAT_TRUECOLOUR*fontFormat;
    UBYTE *szFontFaceName;
    struct tagFontFormat_List *next;
} FONT_FORMAT_LIST;

static FONT_FORMAT_LIST *f_FontFormatList = NULL;

typedef struct tagObjectFormat_List
{
    OSDOBJFORMAT_TRUECOLOUR*objectFormat;
    struct tagObjectFormat_List *next;
} OBJECTFORMAT_LIST;

static OBJECTFORMAT_LIST *f_ObjectFormatList = NULL;

static UBYTE GetPointSizeFromFontSize(UBYTE fontsize);
static void UnregisterStyleSettings(void);


#ifdef CSS_SUPPORTED
/* Maximum number of style definitions per cascading style sheet */
#define MAX_STYLE_DEFINITIONS	65535

/* Stores CSS references */
typedef struct cssRef_List
{
	UBYTE *szHref;
	UBYTE *szMedia;
	struct cssRef_List *next;
} CSS_REF_LIST;

/* Style property types */
typedef enum {
	PT_STRING,
	PT_UBYTE,
	PT_ALIGNMENT
} PROPERTY_TYPE;

/* CSS style properties */
/* NOTE: The definition count (defCount) allows the cascading
         order of equally weighted styles to be determined */
typedef struct css_ubyte_prop
{
	ULONG value;
	BOOLEAN bImportant;
	USHORT defCount;
} CSS_UBYTE_PROP;

typedef struct css_string_prop
{
	UBYTE *szValue;
	BOOLEAN bImportant;
	USHORT defCount;
} CSS_STRING_PROP;

typedef struct css_align_prop
{
	HORIZONTAL_ALIGNMENT value;
	BOOLEAN bImportant;
	USHORT defCount;
} CSS_ALIGN_PROP;

/* CSS style */
/* NOTE: fontStyle and fontWeight must exist as seperate properties
         because they may have different weightings for a particular
         cascaded style */
typedef struct css_style
{
	CSS_UBYTE_PROP *color;
	CSS_UBYTE_PROP *bgColor;
	CSS_STRING_PROP *fontFamily;
	CSS_UBYTE_PROP *fontSize;
	CSS_UBYTE_PROP *fontStyle;
	CSS_UBYTE_PROP *fontWeight;
	CSS_ALIGN_PROP *textAlign;
} CSS_STYLE;

/* CSS cascade list; used to sort styles into cascading order */
typedef struct css_cascade_list
{
	CSS_STYLE *style;
	USHORT classCount;
	USHORT htmlTagCount;
	struct css_cascade_list *next;
} CSS_CASCADE_LIST;

/* CSS class style tree */
typedef struct css_class_style_tree
{
	UBYTE *szClassName;
	CSS_STYLE *style;
	struct css_class_style_tree *leftBranch;
	struct css_class_style_tree *rightBranch;
} CSS_CLASS_STYLE_TREE;

/* Lists of HTML tag class name pairs */
typedef struct html_tag_class_list
{
	HTML_TAG htmlTag;
	UBYTE *szClassName;
	struct html_tag_class_list *next;
} HTML_TAG_CLASS_LIST;

#ifdef CONTEXTUAL_STYLES_SUPPORTED
/* CSS contextual styles list */
typedef struct css_context_style_list
{
    CSS_STYLE *style;
	HTML_TAG_CLASS_LIST *context;
	struct css_context_style_list *next;
} CSS_CONTEXT_STYLE_LIST;
#endif /* CONTEXTUAL_STYLES_SUPPORTED */

/* CSS contexts list */
typedef struct css_selector
{
	HTML_TAG_CLASS_LIST *tagClassList;
	struct css_selector *next;
} CSS_SELECTOR;

/* Stores all CSS styles applicable to a particular
   HTML tag i.e. generic, class and contextual styles */
typedef struct css_html_style
{
	CSS_STYLE *genericStyle;
	CSS_CLASS_STYLE_TREE *classStyles;
#ifdef CONTEXTUAL_STYLES_SUPPORTED
	CSS_CONTEXT_STYLE_LIST *contextStyles;
#endif
} CSS_HTML_STYLE;

/* Preferred CSS media types */
static char *f_PreferredCssMedia[] =
{
	"TV",
	"SCREEN"
};

/* Stores a list of all references to external
   cascading style sheets found in the HTML document head */
static CSS_REF_LIST *f_CssReferenceList = NULL;

/* HREF location of currently loaded CSS */
static UBYTE *f_szCurrentCssHref = NULL;

/* CSS style index keyed against HTML_TAG enum values */
static CSS_HTML_STYLE *f_HtmlTagCssStyleIndex[LAST_HTML_TAG_ENUM];

/* Generic CSS class styles tree */
static CSS_CLASS_STYLE_TREE *f_GenCssClassStylesTree = NULL;

/* Generic CSS contextual styles list */
#ifdef CONTEXTUAL_STYLES_SUPPORTED
static CSS_CONTEXT_STYLE_LIST *f_GenCssContextStylesList = NULL;
#endif

/* Incremented for each valid CSS style definition encountered
   to determine the cascading order of style properties later */
static USHORT f_CssStyleDefCount = 0;


static UBYTE *GetPreferredCssHref(void);
static BOOLEAN EntryInCommaSepListString(UBYTE *szEntry, UBYTE *szList);
static void FreeCurrentCss(void);
static void FreeStyle(CSS_STYLE *style);
static void FreeClassStyles(CSS_CLASS_STYLE_TREE *styleTree);
static void FreeTagClassList(HTML_TAG_CLASS_LIST *htmlTagClassList);
static void FreeSelector(CSS_SELECTOR *contextList);
static void InitStyle(CSS_STYLE *style);
static CSS_STYLE *CopyStyle(CSS_STYLE *style);
static CSS_UBYTE_PROP *CopyUbyteProp(CSS_UBYTE_PROP *property);
static CSS_STRING_PROP *CopyStringProp(CSS_STRING_PROP *property);
static CSS_ALIGN_PROP *CopyAlignProp(CSS_ALIGN_PROP *property);
static HTML_TAG_CLASS_LIST *CopyTagClassList(HTML_TAG_CLASS_LIST *orig);
static CSS_CLASS_STYLE_TREE *NewClassStyleTree(UBYTE *szClass, CSS_STYLE *style);
static void InsertClassStyle(CSS_CLASS_STYLE_TREE **tree, UBYTE *szClass, CSS_STYLE *style);
static CSS_STYLE *GetClassStyle(CSS_CLASS_STYLE_TREE *tree, UBYTE *szClass);
static void CountBalanceTree(CSS_CLASS_STYLE_TREE **tree);
static void LeftShiftTreeRoot(CSS_CLASS_STYLE_TREE **tree);
static void RightShiftTreeRoot(CSS_CLASS_STYLE_TREE **tree);
static void InsertTreeNode(CSS_CLASS_STYLE_TREE **tree, CSS_CLASS_STYLE_TREE *node);
static USHORT GetTreeNodeCount(CSS_CLASS_STYLE_TREE *tree);
static void BalanceStyleTrees(void);
static BOOLEAN MatchTagClassLists(HTML_TAG_CLASS_LIST *list1, HTML_TAG_CLASS_LIST *list2);
static void DecodeCSS(CONTENT_OBJ *cssObj);
static CSS_STYLE *ParseStyleDef(UBYTE *szData, BOOLEAN bInLine);
static CSS_SELECTOR *ParseStyleSelector(UBYTE *szData);
static BOOLEAN SetPropDefCounts(CSS_STYLE *style);
static void StoreStyleRule(CSS_SELECTOR *selector, CSS_STYLE *style);
static void GetKeyword(UBYTE **szData, UBYTE *buffer);
static void GetPropertyValue(UBYTE **szData, UBYTE *buffer);
static void AddTagClass(HTML_TAG htmlTag, UBYTE *szClassName, HTML_TAG_CLASS_LIST **list);
static void AddSelectorElement(HTML_TAG_CLASS_LIST *tagClassList, CSS_SELECTOR **selector);
static BOOLEAN SetUbyteProp(CSS_UBYTE_PROP **property, ULONG propValue, BOOLEAN bImportant, USHORT defCount);
static BOOLEAN SetStringProp(CSS_STRING_PROP **property, UBYTE *szPropValue, BOOLEAN bImportant,  USHORT defCount);
static BOOLEAN SetAlignProp(CSS_ALIGN_PROP **property, HORIZONTAL_ALIGNMENT propValue, BOOLEAN bImportant,  USHORT defCount);
static BOOLEAN ProcessPropNameValue(UBYTE *szPropName, UBYTE *szPropValue, BOOLEAN bImportant, CSS_STYLE *style);
static BOOLEAN ProcessFontPropValue(UBYTE *szValue, BOOLEAN bImportant, CSS_STYLE *style);
static BOOLEAN GetFontSizeFromSizeString(UBYTE *string, UBYTE *fontSize);
static void CascadeStyle(CSS_STYLE *targetStyle, CSS_STYLE *otherStyle, BOOLEAN bUseDefCount);
static void CascadeUbyteProp(CSS_UBYTE_PROP **targetProp, CSS_UBYTE_PROP *otherProp, BOOLEAN bUseDefCount);
static void CascadeStringProp(CSS_STRING_PROP **targetProp, CSS_STRING_PROP *otherProp, BOOLEAN bUseDefCount);
static void CascadeAlignProp(CSS_ALIGN_PROP **targetProp, CSS_ALIGN_PROP *otherProp, BOOLEAN bUseDefCount);
static BOOLEAN DoCascade(void *property1, void *property2, PROPERTY_TYPE type, BOOLEAN bUseDefCount);
/*static void GetStyleSettings(CSS_STYLE *style, UBYTE *textColour, UBYTE *bgColour, UBYTE **szFontFaceName, UBYTE *pointSize, UBYTE *fontStyle, HORIZONTAL_ALIGNMENT *alignment);*/
static void GetStyleSettings(CSS_STYLE *style, ULONG *textColour, ULONG *bgColour, UBYTE **szFontFaceName, UBYTE *pointSize, UBYTE *fontStyle, HORIZONTAL_ALIGNMENT *alignment);
static CSS_STYLE *LookupCssStyle(HTML_TAG htmlTag, UBYTE *szClassName);
static BOOLEAN MatchStyleContext(HTML_TAG_CLASS_LIST *context);
static void GetClassTagCounts(HTML_TAG_CLASS_LIST *context, USHORT *numOfClasses, USHORT *numOfTags);
static void AddStyleToCascade(CSS_CASCADE_LIST **list, CSS_STYLE *style, USHORT tagCount, USHORT classCount);
static void SortByWeight(CSS_CASCADE_LIST **stylesList);
static CSS_STYLE *CascadeStylesList(CSS_CASCADE_LIST *stylesList);

#ifdef CONTEXTUAL_STYLES_SUPPORTED
static void FreeContextStyles(CSS_CONTEXT_STYLE_LIST *styleList);
static void AddContextStyle(CSS_CONTEXT_STYLE_LIST **list, HTML_TAG_CLASS_LIST *context, CSS_STYLE *style);
#endif /* CONTEXTUAL_STYLES_SUPPORTED */
#endif /* CSS_SUPPORTED */


/*****************************************************************************
*
* Function Name :   SetupHtmlStyleStack
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
STATUS SetupHtmlStyleStack(void)
{
    STATUS status=ERROR;

    if (!f_bTSStackInitialised)
    {
        ts_level = 0;

        ts_stack[0].htmlTag = INVALID_HTML_TAG;
        ts_stack[0].pointSize = DEFAULT_FONT_SIZE;
        ts_stack[0].textColour = DEFAULT_TEXT_COLOUR;
        ts_stack[0].linkColour = DEFAULT_LINK_COLOUR;
        ts_stack[0].alinkColour = DEFAULT_ALINK_COLOUR;
        ts_stack[0].bgColour = DEFAULT_BG_COLOUR;
        ts_stack[0].szFontFaceName = NULL;
        ts_stack[0].fontFormat = GetCurrentFontFormat();
        ts_stack[0].fontStyle = FONT_STYLE_NORMAL;
        ts_stack[0].u8RenderMode = SINO_RENDER_OPTION_NORMAL;
#ifdef CSS_SUPPORTED
		ts_stack[0].szClassName = NULL;
		ts_stack[0].bAlignmentSet = FALSE;
#endif
        f_bTSStackInitialised = TRUE;

        /* CQ8635 WG : Set the default line spacing */
        f_CurrentLineSpacing = DEFAULT_LINE_SPACING;
        status = OK;
    }

    return (status);
}

/*****************************************************************************
*
* Function Name :   FreeHtmlStyleStack
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
void FreeHtmlStyleStack(void)
{
    if(f_bTSStackInitialised)
    {
        ts_level = 0;

        /* CQ5982 WG : Reset all settings for the current level of the style
           stack to prevent problems matching fonts later when we get the
           current font format */
        ts_stack[0].fontFormat = NULL;
        ts_stack[0].pointSize = 0;
        ts_stack[0].textColour = 0;
        ts_stack[0].linkColour = 0;
        ts_stack[0].alinkColour = 0;
        ts_stack[0].bgColour = 0;
        ts_stack[0].u8RenderMode = 0;

        ts_stack[0].fontStyle = 0;
#ifdef CSS_SUPPORTED
        ts_stack[0].bAlignmentSet = FALSE;
#endif

        f_bTSStackInitialised = FALSE;
        RemoveAllFontFormats(); /* this will now remove the default font format */
        RemoveAllObjectFormats();

        /* CQ8635 WG : Set the default line spacing */
        f_CurrentLineSpacing = DEFAULT_LINE_SPACING;
    }
}

/*****************************************************************************
*
* Function Name :   ResetHtmlStyleStack
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
void ResetHtmlStyleStack(void)
{
    /*FRAME *current_frame = GetCurrentFrame();*/
    int count;

    for (count=max_ts_level; count>0; count--)
    {
        if (ts_stack[count].szFontFaceName)
        {
            if (ts_stack[count].szFontFaceName != ts_stack[count - 1].szFontFaceName)
            {
                BROWSER_free(ts_stack[count].szFontFaceName);
            }
            ts_stack[count].szFontFaceName = NULL;
        }
#ifdef CSS_SUPPORTED
		if (ts_stack[count].szClassName)
		{
			BROWSER_free(ts_stack[count].szClassName);
			ts_stack[count].szClassName = NULL;
		}
#endif /* CSS_SUPPORTED */
        ts_stack[count].pointSize = 0;
        ts_stack[count].fontFormat = NULL;
    }
    ts_level = 0;
    max_ts_level = 0;

    ts_stack[0].htmlTag = INVALID_HTML_TAG;
    ts_stack[0].pointSize = DEFAULT_FONT_SIZE;
    ts_stack[0].textColour = DEFAULT_TEXT_COLOUR;
    ts_stack[0].linkColour = DEFAULT_LINK_COLOUR;
    ts_stack[0].alinkColour = DEFAULT_ALINK_COLOUR;
    ts_stack[0].bgColour = DEFAULT_BG_COLOUR;
	ts_stack[0].fontStyle = FONT_STYLE_NORMAL;
#ifdef CSS_SUPPORTED
	ts_stack[0].bAlignmentSet = FALSE;
#endif
    /* The following code used to default a child frame to its parent bg colour */
    /* However, this doesn't match the behaviour of a standard web browser */
    /*
    if (current_frame && current_frame->parent)
    {
        ts_stack[0].bgColour = current_frame->parent->bg_colour;
    }
    */

    /* CQ8635 WG : Set the default line spacing */
    f_CurrentLineSpacing = DEFAULT_LINE_SPACING;
}

/*****************************************************************************
*
* Function Name :   SetTextColours
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/

void SetTextColours(ULONG text_colour, ULONG link_colour, ULONG alink_colour, ULONG bg_colour)
{
    ts_stack[ts_level].textColour = text_colour;
    ts_stack[ts_level].linkColour = link_colour;
    ts_stack[ts_level].alinkColour = alink_colour;
    ts_stack[ts_level].bgColour = bg_colour;
}


void GetTextColours(ULONG *text_colour, ULONG *link_colour, ULONG *alink_colour, ULONG *bg_colour)
{
	if (text_colour)
	{
		*text_colour = ts_stack[ts_level].textColour;
	}
	if (link_colour)
	{
		*link_colour = ts_stack[ts_level].linkColour;
	}
	if (alink_colour)
	{
		*alink_colour = ts_stack[ts_level].alinkColour;
	}
	if (bg_colour)
	{
		*bg_colour = ts_stack[ts_level].bgColour;
	}
}

/*****************************************************************************
*
* Function Name : RegisterTextColours
* Description   : Registers text colour settings for the current HTML tag
*                 being rendered.  These settings are un-registered once
*                 SetHtmlStyle has been called.
*
* Parameters    : UBYTE, UBYTE, UBYTE, UBYTE
* Changes       : f_reg_textColour
*                 f_reg_linkColour
*                 f_reg_alinkColour
*                 f_reg_bgColour
*                 f_bTextColoursRegistered
* Returns       :
*
*****************************************************************************/
void RegisterTextColours(ULONG textColour, ULONG linkColour, ULONG alinkColour,
						 ULONG bgColour)
{
	/* Text colour */
	f_reg_textColour = textColour;

	/* Link colour */
	f_reg_linkColour = linkColour;

	/* Active link colour */
	f_reg_alinkColour = alinkColour;

	/* Background colour */
	f_reg_bgColour = bgColour;

	/* Flag that text colours have been set */
	f_bTextColoursRegistered = TRUE;
}


/*****************************************************************************
*
* Function Name : RegisterFontSizeColour
* Description   : Registers the font face, size and colour for the current
*                 HTML tag being rendered.  These settings are un-registered
*                 once SetHtmlStyle has been called.
*
*                 NOTE: The text colour (textColour) must always be specified
*
* Parameters    : UBYTE *, UBYTE, UBYTE, BYTE, UBYTE
* Changes       : f_reg_szFontFaceName
*                 f_reg_pointSize
*                 f_reg_textColour
*                 f_bFontSizeColourRegistered
* Returns       :
*
*****************************************************************************/
void RegisterFontSizeColour(UBYTE *szFontFaceName, UBYTE pointSize,
							UBYTE size, BYTE sizeIncrement, ULONG textColour, UBYTE renderMode)
{
	/* Font family */
	if (szFontFaceName && *szFontFaceName)
	{
		/* Free any already registered family name */
		if (f_reg_szFontFaceName)
		{
			BROWSER_free(f_reg_szFontFaceName);
			f_reg_szFontFaceName = NULL;
		}
		f_reg_szFontFaceName = BROWSER_malloc(strlen((char *)szFontFaceName)+1);

		if (f_reg_szFontFaceName)
		{
			strcpy((char *)f_reg_szFontFaceName, (char *)szFontFaceName);
		}
		else
		{
			Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"RegisterHtmlStyle f_reg_szFontFaceName");
		}
		/* Convert to upper case */
		StringToUpper(f_reg_szFontFaceName);
	}

	/* Point size */
	if (sizeIncrement)
	{
		UBYTE sizeIdx;
		UBYTE currentSize = ts_stack[ts_level].pointSize;

		/* find nearest font size to current size */
		for(sizeIdx=1; sizeIdx <= MAX_FONTSIZE; sizeIdx++)
		{
			if (GetPointSizeFromFontSize(sizeIdx) >= currentSize)
			{
				break; /* out of the for loop */
			}
		}
		f_reg_pointSize = GetPointSizeFromFontSize((UBYTE)(sizeIdx + sizeIncrement));
	}
	else if (size)
	{
		f_reg_pointSize = GetPointSizeFromFontSize(size);
	}
	else
	{
		f_reg_pointSize = pointSize;
	}

	/* Text colour - always set */
	f_reg_textColour = textColour;

    /*Render Mode*/
    f_reg_renderMode = renderMode;
    
	/* Flag that font face, size and colour have been registered */
	f_bFontSizeColourRegistered = TRUE;
    

}


/*****************************************************************************
*
* Function Name : RegisterAlignment
* Description   : Registers the horizontal alignment for the current HTML tag
*                 being rendered.  These settings are un-registered once
*                 SetHtmlStyle has been called.
*
* Parameters    : HORIZONTAL_ALIGNMENT
* Changes       : f_reg_alignment
* Returns       :
*
*****************************************************************************/
void RegisterAlignment(HORIZONTAL_ALIGNMENT alignment)
{
	f_reg_alignment = alignment;
}


/*****************************************************************************
*
* Function Name : UnregisterStyleSettings
* Description   : Un-registers style settings that were registered for the
*                 current HTML tag
*
* Parameters    : UBYTE *, UBYTE, UBYTE, BYTE, UBYTE
* Changes       : f_reg_szFontFaceName
*                 f_reg_pointSize
*                 f_reg_alignment
*                 f_bFontSizeColourRegistered
*                 f_bTextColoursRegistered
* Returns       :
*
*****************************************************************************/
static void UnregisterStyleSettings(void)
{
	/* Free font family name */
	if (f_reg_szFontFaceName)
	{
		BROWSER_free(f_reg_szFontFaceName);
		f_reg_szFontFaceName = NULL;
	}

	/* Reset point size */
	f_reg_pointSize = 0;

	/* Reset point size */
	f_reg_renderMode = 0;

	/* Reset horizontal alignment */
	f_reg_alignment = HA_UNDEFINED;

	f_bFontSizeColourRegistered = FALSE;

	/* Don't need to worry about re-setting text colours */
	f_bTextColoursRegistered = FALSE;
}


/*****************************************************************************
*
* Function Name :   SetHtmlStyle
* Description   :   Sets the HTML style for a particular HTML tag class name
*                   pair.  Any style settings that have been registered will
*                   be used to set the style stack.
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
void SetHtmlStyle(HTML_TAG htmlTag, UBYTE *szClassName, UBYTE *szInlineStyle)
{
	UBYTE fontStyle = ts_stack[ts_level].fontStyle;
	ULONG textColour, linkColour, alinkColour, bgColour;
	UBYTE pointSize = 0;
	UBYTE *cpy_szClassName = NULL;
	HORIZONTAL_ALIGNMENT alignment = f_reg_alignment;
#ifdef CSS_SUPPORTED
	UBYTE *css_szFontFaceName = NULL;
	CSS_STYLE *style = NULL;
    BOOLEAN bTextColourStyle = FALSE;
#endif

    if(ts_level != TS_STACK_DEPTH-2)
    {
        ts_level++;
        max_ts_level = ts_level;

		/* Must set HTML tag, initial font style and
		   class name before we try to get a CSS style */
        ts_stack[ts_level].htmlTag = htmlTag;

		/* Update style depending on HTML tag */
		switch(htmlTag)
		{
            case HTML_TAG_BOLD:
            case HTML_TAG_STRONG:
	            fontStyle |= FONT_STYLE_BOLD;
		        break;

			case HTML_TAG_ITALIC:
			case HTML_TAG_EMPHASIS:
                fontStyle |= FONT_STYLE_ITALIC;
				break;

            case HTML_TAG_H1:
                pointSize = HTML_FONT_SIZE_6;
                break;

            case HTML_TAG_H2:
                pointSize = HTML_FONT_SIZE_5;
                break;

            case HTML_TAG_H3:
                pointSize = HTML_FONT_SIZE_4;
                break;

            case HTML_TAG_H4:
                pointSize = HTML_FONT_SIZE_3;
                break;

            case HTML_TAG_H5:
                pointSize = HTML_FONT_SIZE_2;
                break;

            case HTML_TAG_H6:
                pointSize = HTML_FONT_SIZE_1;
                break;
                
             /* This is to remove the compilation warning on Broadcom */   
            case HTML_TAG_HTML:
            case HTML_TAG_HEAD:
            case HTML_TAG_BODY:
            case HTML_TAG_BASE:
            case HTML_TAG_FRAMESET:
            case HTML_TAG_FRAME:
            case HTML_TAG_NOFRAMES:
            case HTML_TAG_TITLE:
            case HTML_TAG_ANCHOR:
            case HTML_TAG_SGMLCOMMENT:
            case HTML_TAG_HR:
            case HTML_TAG_IMG:
            case HTML_TAG_PARAGRAPH:
            case HTML_TAG_BR:
            case HTML_TAG_TELETYPE:
            case HTML_TAG_FONT:
            case HTML_TAG_SCRIPT:
            case HTML_TAG_NOSCRIPT:
            case HTML_TAG_FORM:
            case HTML_TAG_SELECT:
            case HTML_TAG_INPUT:
            case HTML_TAG_OPTION:
            case HTML_TAG_TEXTAREA:
#ifdef SCALE_FORM_ELEMENTS_SUPPORTED
            case HTML_TAG_SCALE:
#endif
            case HTML_TAG_CENTER:
            case HTML_TAG_TABLE:
            case HTML_TAG_COLGROUP:
            case HTML_TAG_COL:
            case HTML_TAG_CAPTION:
            case HTML_TAG_TBODY:
            case HTML_TAG_TABLEROW:
            case HTML_TAG_TABLEHEADER:
            case HTML_TAG_TABLEDATA:
            case HTML_TAG_BIG:
            case HTML_TAG_SMALL:
            case HTML_TAG_UNORDEREDLIST:
            case HTML_TAG_DIR:
            case HTML_TAG_MENU:
            case HTML_TAG_ORDEREDLIST:
            case HTML_TAG_LISTITEM:
            case HTML_TAG_DEFINITIONLIST:
            case HTML_TAG_DEFINITIONDESC:
            case HTML_TAG_DEFINITIONTERM:
            case HTML_TAG_DIV:
            case HTML_TAG_SPAN:
            case HTML_TAG_PREFORMATTED:
            case HTML_TAG_META:
            case HTML_TAG_LINK:
            case HTML_TAG_DOCTYPE:
            case HTML_TAG_MARQUEE:
            case HTML_TAG_SPACER:
            case HTML_TAG_COMMENT:
            case HTML_TAG_OBJECT:
            case HTML_TAG_DEFINITION:
            case HTML_TAG_CODE:
            case HTML_TAG_SAMPLE:
            case HTML_TAG_KEYBOARD:
            case HTML_TAG_VARIABLE:
            case HTML_TAG_CITATION:
            case HTML_TAG_ABBREVIATION:
            case HTML_TAG_BLOCKQUOTATION:
            case HTML_TAG_QUOTATION:
            case HTML_TAG_SUBSCRIPT:
            case HTML_TAG_SUPERSCRIPT:
            case HTML_TAG_THEAD:
            case HTML_TAG_TFOOT:
            case HTML_TAG_LABEL:
            case HTML_TAG_DELETE:
            case HTML_TAG_INSERT:
            case INVALID_HTML_TAG:
            case LAST_HTML_TAG_ENUM:
                break;

		}

		/* Use any registered text colours */
		linkColour  = f_bTextColoursRegistered ? f_reg_linkColour : ts_stack[ts_level - 1].linkColour;
		alinkColour = f_bTextColoursRegistered ? f_reg_alinkColour : ts_stack[ts_level - 1].alinkColour;
		bgColour    = f_bTextColoursRegistered ? f_reg_bgColour : ts_stack[ts_level - 1].bgColour;
		textColour  = f_bTextColoursRegistered || f_bFontSizeColourRegistered ? f_reg_textColour : ts_stack[ts_level-1].textColour;

        /* Handle any registered point size */
        if (f_bFontSizeColourRegistered)
        {
            pointSize = f_reg_pointSize;
        }
        else
        {
            /* Check we haven't set the pointsize with a H1, H2, H3, H4, H5 or H6 tag */
            if (!pointSize)
            {
                pointSize = ts_stack[ts_level - 1].pointSize;
            }
        }

#ifdef CSS_SUPPORTED
		/* Copy any class name */
		if (szClassName)
		{
			cpy_szClassName = BROWSER_malloc(strlen((char *)szClassName) + 1);
			if (cpy_szClassName)
			{
				strcpy((char *)cpy_szClassName, (char *)szClassName);
				StringToUpper(cpy_szClassName);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"SetHtmlStyle cpy_szClassName");
			}
		}
		ts_stack[ts_level].szClassName = cpy_szClassName;

		/* Use any CSS style */
		if (f_szCurrentCssHref)
		{
			style = LookupCssStyle(htmlTag, cpy_szClassName);
		}

		/* Use any inline style */
		if (szInlineStyle)
		{
			CSS_STYLE *inlineStyle = ParseStyleDef(szInlineStyle, TRUE);

			if (inlineStyle)
			{
				if (style)
				{
					CascadeStyle(style, inlineStyle, FALSE);
					FreeStyle(inlineStyle);
					inlineStyle = NULL;
				}
				else
				{
					style = inlineStyle;
					inlineStyle = NULL;
				}
			}
		}

		/* Convert any style we have into style stack settings */
		if (style)
		{
			GetStyleSettings(style, &textColour, &bgColour, &css_szFontFaceName,
				&pointSize,	&fontStyle, &alignment);

            /* Flag that we have a text colour style */
            if (style->color)
            {
                bTextColourStyle = TRUE;
            }

			FreeStyle(style);
			style = NULL;
		}

		/* Set alignment */
		if (alignment != HA_UNDEFINED)
		{
			PushAlignment(alignment);
			ts_stack[ts_level].bAlignmentSet = TRUE;
		}
		else
		{
			ts_stack[ts_level].bAlignmentSet = FALSE;
		}
#endif /* CSS_SUPPORTED */

		/* Set style, pointsize and text colours... */
		ts_stack[ts_level].fontStyle = fontStyle;
		ts_stack[ts_level].pointSize = pointSize;
        ts_stack[ts_level].textColour = textColour;
        ts_stack[ts_level].u8RenderMode = f_reg_renderMode;

#ifdef CSS_SUPPORTED
        /* If a text colour was specified using a style (i.e. CSS or inline)
           and we are currently within anchor tags then set the link colour
           to the text colour */
        ts_stack[ts_level].linkColour = (bTextColourStyle && g_bAnchorOn) ? textColour : linkColour;
#else /* CSS_SUPPORTED */
        ts_stack[ts_level].linkColour = linkColour;
#endif /* CSS_SUPPORTED */

        ts_stack[ts_level].alinkColour = alinkColour;
        ts_stack[ts_level].bgColour = bgColour;

        /* Set font face name */
#ifdef CSS_SUPPORTED
		if (css_szFontFaceName && *css_szFontFaceName)
		{
			ts_stack[ts_level].szFontFaceName = css_szFontFaceName;  /* Dont need to copy */
		}
		else
#endif /* CSS_SUPPORTED */
		/* Registered font face name */
		if (f_reg_szFontFaceName && *f_reg_szFontFaceName)
        {
            ts_stack[ts_level].szFontFaceName = BROWSER_malloc(strlen((char *)f_reg_szFontFaceName)+1);

            if (ts_stack[ts_level].szFontFaceName)
            {
				strcpy((char *)ts_stack[ts_level].szFontFaceName, (char *)f_reg_szFontFaceName);
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"SetHtmlStyle ts_stack[ts_level].szFontFaceName");
            }
		}
        else
        {
            ts_stack[ts_level].szFontFaceName = ts_stack[ts_level - 1].szFontFaceName;
        }

        /* Set font format */
		ts_stack[ts_level].fontFormat = NULL;

		/* Unregister any registered style settings */
		UnregisterStyleSettings();
    }
#ifdef REPORT_WARNINGS
    else
    {
        Browser_ReportWarning("Failed to set HTML Style - style stack full (MAX Styles = %d)\n", TS_STACK_DEPTH);
    }
#endif
}


/*****************************************************************************
*
* Function Name :   PrevHtmlStyle
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
void PrevHtmlStyle(void)
{
    if(ts_level)
    {
        if (ts_stack[ts_level].szFontFaceName)
        {
            if (ts_stack[ts_level].szFontFaceName != ts_stack[ts_level - 1].szFontFaceName)
            {
                BROWSER_free(ts_stack[ts_level].szFontFaceName);
            }
            ts_stack[ts_level].szFontFaceName = NULL;
        }

#ifdef CSS_SUPPORTED
		if (ts_stack[ts_level].szClassName)
		{
			BROWSER_free(ts_stack[ts_level].szClassName);
			ts_stack[ts_level].szClassName = NULL;
		}

		/* Pop any alignment off the alignment stack */
		if (ts_stack[ts_level].bAlignmentSet)
		{
			PopAlignment();
			ts_stack[ts_level].bAlignmentSet = FALSE;
		}
#endif /* CSS_SUPPORTED */

        ts_stack[ts_level].fontFormat = NULL;
        ts_stack[ts_level].pointSize = 0;
        ts_level--;
    }
}

/*****************************************************************************
*
* Function Name :   GetCurrentHtmlTag
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
HTML_TAG GetCurrentHtmlTag(void)
{
    return(ts_stack[ts_level].htmlTag);
}

/*****************************************************************************
*
* Function Name :   GetCurrentTextPointSizeAndColour
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
void GetCurrentTextPointSizeAndColour(UBYTE *pointsize, ULONG *text_colour)
{
    if (pointsize)
    {
        *pointsize = ts_stack[ts_level].pointSize;
    }
    if (text_colour)
    {
        *text_colour = ts_stack[ts_level].textColour;
    }
}

/*****************************************************************************
*
* Function Name :   GetPointSizeFromFontSize
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static UBYTE GetPointSizeFromFontSize(UBYTE fontsize)
{
    UBYTE size;

    switch(fontsize)
    {
        case 1:
            size = HTML_FONT_SIZE_1;
            break;
        case 2:
            size = HTML_FONT_SIZE_2;
            break;
        case 3:
            size = HTML_FONT_SIZE_3;
            break;
        case 4:
            size = HTML_FONT_SIZE_4;
            break;
        case 5:
            size = HTML_FONT_SIZE_5;
            break;
        case 6:
            size = HTML_FONT_SIZE_6;
            break;
        case 7:
            size = HTML_FONT_SIZE_7;
            break;
        default:
            if (fontsize<MIN_FONTSIZE)
            {
                size = HTML_FONT_SIZE_1;
            }
            else if (fontsize>MAX_FONTSIZE)
            {
                size = HTML_FONT_SIZE_7;
            }
            else
            {
                size = DEFAULT_FONT_SIZE;
            }
            break;
    }

    return size;
}

/*****************************************************************************
*
* Function Name :   RemoveAllFontFormats
* Description   :   Remove all dynamically created font_formats
*
* Parameters    :   None
* Changes       :
* Returns       :
*
*****************************************************************************/
void RemoveAllFontFormats(void)
{
    FONT_FORMAT_LIST *pffl = f_FontFormatList;
    FONT_FORMAT_LIST *tmp;

    /* remove font formats */
    while(pffl)
    {
        if (pffl->fontFormat != ts_stack[0].fontFormat)
        {
            if (pffl->fontFormat)
            {
                if (pffl->fontFormat->core_font)
                {
                    APPMGRReleaseFont((CORE_FONT *)pffl->fontFormat->core_font);
                }
                BROWSER_free(pffl->fontFormat);
                pffl->fontFormat = NULL;
            }
            if (pffl->szFontFaceName)
            {
                BROWSER_free(pffl->szFontFaceName);
                pffl->szFontFaceName = NULL;
            }
            if (pffl == f_FontFormatList)
            {
                f_FontFormatList = pffl->next;
            }
            if (f_FontFormatList && (f_FontFormatList->next == pffl))
            {
                f_FontFormatList->next = pffl->next;
            }
            tmp = pffl->next;
            BROWSER_free(pffl);
            pffl = tmp;
        }
        else
        {
            pffl = pffl->next;
        }
    }
}

/*****************************************************************************
*
* Function Name :   GetCurrentFontFormat
* Description   :   Returns the current font_format
*
* Parameters    :   None
* Changes       :
* Returns       :
*
*****************************************************************************/
FONT_FORMAT_TRUECOLOUR *GetCurrentFontFormat(void)
{
    FONT_FORMAT_TRUECOLOUR *ff=NULL;
    FONT_FORMAT_LIST *pffl = f_FontFormatList;

    if (((ts_level>0) && ts_stack[ts_level].fontFormat)
        || ((ts_level==0)
            && ts_stack[0].fontFormat
            && (g_bAnchorOn ? ts_stack[0].fontFormat->fg_colour == ts_stack[0].linkColour : ts_stack[0].fontFormat->fg_colour == ts_stack[0].textColour)
            && (ts_stack[0].fontFormat->bg_colour == ts_stack[0].bgColour)
            && (ts_stack[0].fontFormat->font_style == ts_stack[0].fontStyle)
            )
         )
    {
        ff = ts_stack[ts_level].fontFormat;
    }
    else
    {
        /* Check list to see if we already have this fontformat */
        while(pffl)
        {
            /* Check the pointers we are about to dereference */
            if (pffl->fontFormat != NULL)
            {
                if (pffl->fontFormat->core_font != NULL)
                {
                    /* Compare the font parameters */
                    if (pffl->fontFormat->point_size == ts_stack[ts_level].pointSize
                        && (g_bAnchorOn ? (pffl->fontFormat->fg_colour == ts_stack[ts_level].linkColour) : (pffl->fontFormat->fg_colour == ts_stack[ts_level].textColour))
                        && (pffl->fontFormat->bg_colour == ts_stack[ts_level].bgColour)
                        && ((!pffl->szFontFaceName && !ts_stack[ts_level].szFontFaceName)
                            || (pffl->szFontFaceName && ts_stack[ts_level].szFontFaceName && !strcmp((char *)pffl->szFontFaceName, (char *)ts_stack[ts_level].szFontFaceName)))
                        && (pffl->fontFormat->font_style == ts_stack[ts_level].fontStyle)
                        && (pffl->fontFormat->core_font->char_set == GetCurrentCharset())
                       )
                    {
                        ff = pffl->fontFormat;
                        break; /* out of the while loop */
                    }
                }
            }
            pffl = pffl->next;
        }

        if (!ff)
        {
            /* create a new font_format */
            ff = BROWSER_malloc(sizeof(FONT_FORMAT_TRUECOLOUR));
            if (ff)
            {
                memset(ff, 0, sizeof(FONT_FORMAT_TRUECOLOUR));

                /* setup defaults */
                ff->bg_colour = ff->emphasis_bg = ts_stack[ts_level].bgColour;
                if (g_bAnchorOn)
                {
                    ff->fg_colour = ff->emphasis_fg = ts_stack[ts_level].linkColour;
                }
                else
                {
                    ff->fg_colour = ff->emphasis_fg = ts_stack[ts_level].textColour;
                }
                ff->scaling_factor = SCALE_1_1;
                ff->justification = JUSTIFY_LEFT;
                ff->point_size = ts_stack[ts_level].pointSize;
                ff->font_style = ts_stack[ts_level].fontStyle;
                /*APPMGRRequestFont((UBYTE *)ts_stack[ts_level].szFontFaceName, GetCurrentCharset(), ff);*/

				/* Fix to avoid changes in Appmgr interface changes.*/
				{
					FONT_FORMAT ffor;
					ffor.point_size = ts_stack[ts_level].pointSize;

					APPMGRRequestFont((UBYTE *)ts_stack[ts_level].szFontFaceName, GetCurrentCharset(), &ffor);
					ff->core_font = ffor.core_font;
					ff->point_size = ffor.point_size;
					ff->core_font->char_set = ffor.core_font->char_set;
				}

                /* insert at the start of the list */
                pffl = BROWSER_malloc(sizeof(FONT_FORMAT_LIST));
                if (pffl)
                {
                    pffl->next = f_FontFormatList;
                    pffl->fontFormat = ff;
                    if (ts_stack[ts_level].szFontFaceName)
                    {
                        pffl->szFontFaceName = BROWSER_malloc(strlen((char *)ts_stack[ts_level].szFontFaceName) + 1);
                        if (pffl->szFontFaceName)
                        {
                            strcpy((char *)pffl->szFontFaceName, (char *)ts_stack[ts_level].szFontFaceName);
                        }
                        /* don't really care about memory allocation failure here... */
                    }
                    else
                    {
                        pffl->szFontFaceName = NULL;
                    }
                    f_FontFormatList = pffl;
                }
                else
                {
                    BROWSER_free(ff);
                    ff = NULL;

                    Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"CreateFontFormat pffl");
                }
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"CreateFontFormat ff");
            }
        }
    }

    if((NULL != ff) && (NULL != ff->core_font))
    {
        if(ff->core_font->font_type == TYPE_SINOTYPE_FONT)
        {
            ff->core_font->font_ptr.sino_type_font->render_mode = ts_stack[ts_level].u8RenderMode;
        }
    }

    ts_stack[ts_level].fontFormat = ff;

    return (ff);
}

/*****************************************************************************
*
* Function Name :   GetCurrentLineSpacing
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
USHORT GetCurrentLineSpacing(void)
{
    return(f_CurrentLineSpacing);
}

/*****************************************************************************
*
* Function Name :   SetCurrentLineSpacing
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
void SetCurrentLineSpacing(USHORT new_line_spacing)
{
    if ((new_line_spacing > f_CurrentLineSpacing) || (new_line_spacing == 0))
    {
        f_CurrentLineSpacing = new_line_spacing;
    }
}

/*****************************************************************************
*
* Function Name :   GetCurrentObjectFormat
* Description   :   Returns the current object format
*
* Parameters    :   None
* Changes       :
* Returns       :
*
*****************************************************************************/
OSDOBJFORMAT_TRUECOLOUR* GetCurrentObjectFormat(void)
{
    OSDOBJFORMAT_TRUECOLOUR *of=NULL;
    OBJECTFORMAT_LIST *pofl = f_ObjectFormatList;
    ULONG bg_colour, alink_colour;

    GetTextColours(NULL, NULL, &alink_colour, &bg_colour);

    /* Check list to see if we already have this objectformat */
    while(pofl)
    {
        if ((pofl->objectFormat->fill_colour == bg_colour)
            && (pofl->objectFormat->border_colour1 == bg_colour)
            && (pofl->objectFormat->border_colour2 == alink_colour)
            && (pofl->objectFormat->border_width == (g_bAnchorOn ? DEFAULT_BORDER_WIDTH : 0)) )

        {
            of = pofl->objectFormat;
            break; /* out of the while loop */
        }
        pofl = pofl->next;
    }

    if (!of)
    {
        /* create a new objectformat */
        of = BROWSER_malloc(sizeof(OSDOBJFORMAT_TRUECOLOUR));
        if (of)
        {
            /* setup defaults */
            of->border = BDR_BACK_GND;
            of->border_colour1 = bg_colour;
            of->border_colour2 = alink_colour;
            of->border_width = (g_bAnchorOn ? DEFAULT_BORDER_WIDTH : 0);
            of->fill_colour = bg_colour;

            /* insert at the start of the list */
            pofl = BROWSER_malloc(sizeof(OBJECTFORMAT_LIST));
            if (pofl)
            {
                pofl->next = f_ObjectFormatList;
                pofl->objectFormat = of;
                f_ObjectFormatList = pofl;
            }
            else
            {
                BROWSER_free(of);
                of = NULL;

                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"CreateObjectFormat pofl");
            }
        }
        else
        {
            Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"CreateObjectFormat of");
        }
    }

    return of;
}

/*****************************************************************************
*
* Function Name :   RemoveAllObjectFormats
* Description   :   Remove all dynamically created object formats
*
* Parameters    :   None
* Changes       :
* Returns       :
*
*****************************************************************************/
void RemoveAllObjectFormats(void)
{
    OBJECTFORMAT_LIST *pofl;

    /* remove object formats */
    while(f_ObjectFormatList)
    {
        if (f_ObjectFormatList->objectFormat)
        {
            BROWSER_free(f_ObjectFormatList->objectFormat);
        }
        pofl = f_ObjectFormatList->next;
        BROWSER_free(f_ObjectFormatList);
        f_ObjectFormatList = pofl;
    }
}


#ifdef CSS_SUPPORTED
/*****************************************************************************
*
* Function Name : StoreCssRef
* Description   : Adds a reference to a cascading style sheet to the CSS
*                 reference list
*
* Parameters    :
* Changes       : f_CssReferenceList
* Returns       :
*
*****************************************************************************/
void StoreCssRef(UBYTE *szHref, UBYTE *szMedia)
{
	UBYTE *href = NULL;
	UBYTE *media = NULL;
	CSS_REF_LIST *cssRef = NULL;
	BOOLEAN bSuccess = FALSE;

	/* Must have an HREF otherwise ignore */
	if ( ! szHref )
	{
		return;
	}

	cssRef = BROWSER_malloc(sizeof(CSS_REF_LIST));

	if (cssRef)
	{
		/* Handle CSS HREF */
		href = BROWSER_malloc(strlen((char *)szHref) + 1);

		if (href)
		{
			strcpy((char *)href, (char *)szHref);

		    /* Handle CSS media type if specified */
			if ( szMedia ) {

				media = BROWSER_malloc(strlen((char *)szMedia) + 1);

				if ( media )
				{
					strcpy((char *)media, (char *)szMedia);
				}
				else
				{
					Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"AddCssRef: media");
				}
			}

			/* Store HREF and media type */
			cssRef->szHref = href;
			cssRef->szMedia = media;

			/* Add to front of CSS list */
			cssRef->next = f_CssReferenceList;
			f_CssReferenceList = cssRef;

			bSuccess = TRUE;
		}
		else
		{
			Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"AddCssRef: href");
		}
	}
	else
	{
		Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"AddCssRef: cssRef");
	}

	/* Free memory allocated if unsuccessful */
	if ( ! bSuccess ) {

		if (media)
		{
			BROWSER_free(media);
			media = NULL;
		}
		if (href)
		{
			BROWSER_free(href);
			href = NULL;
		}
		if (cssRef)
		{
			BROWSER_free(cssRef);
			cssRef = NULL;
		}
	}
}


/*****************************************************************************
*
* Function Name : GetPreferredCssHref
* Description   : Gets a single CSS reference by searching the CSS reference
*                 list for the best style sheet.  The last CSS that was
*                 referenced (first in list) will be returned unless a CSS
*                 with a more suitable media type is found i.e. TV or SCREEN.
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static UBYTE *GetPreferredCssHref(void)
{
	UBYTE *szHref = NULL;
	UBYTE *szRetVal = NULL;
	CSS_REF_LIST *tmpRef = NULL;
	int i;

	tmpRef = f_CssReferenceList;

	while (tmpRef && !szHref)
	{
		if (tmpRef->szMedia)
		{
			/* For each preferred media type */
			for (i = 0; i < (int)NUM_ELEMENTS(f_PreferredCssMedia) && !szHref; i++)
			{
				if (EntryInCommaSepListString((UBYTE *)f_PreferredCssMedia[i], tmpRef->szMedia))
				{
					szHref = tmpRef->szHref;
					break;
				}
			}
		}
		/* No media type specified so assume this stylesheet
		   is intended for a STB */
		else
		{
			szHref = tmpRef->szHref;
		}

		tmpRef = tmpRef->next;
	}

	/* No preferred media type found so take first in list */
	if ( ! szHref && f_CssReferenceList )
	{
		szHref = f_CssReferenceList->szHref;
	}

	/* Copy any HREF value for return */
	if ( szHref )
	{
		szRetVal = BROWSER_malloc(strlen((char *)szHref) + 1);

		if ( szRetVal )
		{
			strcpy((char *)szRetVal, (char *)szHref);
		}
		else
		{
			Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"GetPreferredCssHref: szRetVal");
		}
	}

	return szRetVal;
}


/*****************************************************************************
*
* Function Name : EntryInCommaSepListString
* Description   : Determines whether a given text entry exists within a comma
*                 seperated string list
*
* Parameters    :
* Changes       :
* Returns       : TRUE if the entry is found; FALSE if not
*
*****************************************************************************/
static BOOLEAN EntryInCommaSepListString(UBYTE *szEntry, UBYTE *szList)
{
	BOOLEAN bFound = FALSE;

	if (szEntry && szList)
	{
		UBYTE *matchPtr = szList;
		USHORT entryLength = (USHORT)strlen((char *)szEntry);

		do
		{
			matchPtr = (UBYTE *)strstr((char *)matchPtr, (char *)szEntry);

			if (matchPtr)
			{
				UBYTE *tmpPtr = matchPtr;

				/* Assume match is valid until proven otherwise */
				BOOLEAN bValidStart = TRUE;
				BOOLEAN bValidEnd = TRUE;

				/* Check for start of string or comma */
				while (tmpPtr-- != szList)
				{
					if (*tmpPtr == ',')
					{
						break;
					}
					else if (!IS_WHITE_SPACE(*tmpPtr))
					{
						bValidStart = FALSE;
						break;
					}
				}

				if (bValidStart)
				{
					/* Move pointer past match */
					tmpPtr = matchPtr + entryLength;

					/* Check for end of string or comma */
					while (*tmpPtr != '\0')
					{
						if (*tmpPtr == ',')
						{
							break;
						}
						else if (!IS_WHITE_SPACE(*tmpPtr))
						{
							bValidEnd = FALSE;
							break;
						}
						tmpPtr++;
					}

					/* Must have found valid match */
					if (bValidEnd)
					{
						bFound = TRUE;
						break;
					}
				}
				/* Move past match */
				matchPtr += entryLength;
			}
		}
		while(matchPtr);
	}
	return bFound;
}


/*****************************************************************************
*
* Function Name : ProcessCssRefs
* Description   : Processes any CSS references that have been encountered in
*                 the HTML document head.  The preferred CSS is requested
*                 unless it matches the CSS currently loaded.  If no CSS
*                 references have been encountered the current CSS is cleared.
*
* Parameters    : frame - reference to HTML frame object currently being
*                         parsed
* Changes       : f_szCurrentCssHref
* Returns       : OK, STATUS_DEFER_DEFAULT
*
*****************************************************************************/
STATUS ProcessCssRefs(FRAME *frame)
{
	STATUS status = OK;

	/* Make sure we have a frame reference */
	if ( frame == NULL )
	{
		return status;
	}

	/* We have a list of CSS references */
	if ( f_CssReferenceList != NULL )
	{
		UBYTE *szCssHref = NULL;
		UBYTE fullName[MAX_HREF+1];
		CONTENT_OBJ *contentObj = NULL;

		/* Get the preferred CSS to request */
		szCssHref = GetPreferredCssHref();

		ResolveURL(frame, szCssHref, fullName);

		/* Preferred CSS does not match the currently loaded CSS */
		if (!f_szCurrentCssHref || strcmp((char *)fullName, (char *)f_szCurrentCssHref))
		{
			/* Request content object */
			contentObj = RequestContentObject(fullName, CT_CSS);

			/* Request successful */
			if ( contentObj != NULL )
			{
				/* Store frame reference for continuation of HTML parsing */
				contentObj->frame = frame;
				status = STATUS_DEFER_DEFAULT;
			}
		}

		/* Free reference list */
		FreeCssRefList();

		if ( szCssHref )
		{
			BROWSER_free(szCssHref);
			szCssHref = NULL;
		}
	}
	/* No style sheet for this page but there
	   appears to be a CSS currently loaded */
	else if ( f_szCurrentCssHref != NULL )
	{
		/* Clear current CSS */
		FreeCurrentCss();
	}

    return(status);
}


/*****************************************************************************
*
* Function Name : FreeCssRefList
* Description   : Frees all memory allocated for the CSS reference list
*
* Parameters    :
* Changes       : f_CssReferenceList
* Returns       :
*
*****************************************************************************/
void FreeCssRefList(void)
{
	CSS_REF_LIST *next = NULL;

	while ( f_CssReferenceList != NULL )
	{
        next = f_CssReferenceList;

		f_CssReferenceList = f_CssReferenceList->next;

		if ( next->szHref != NULL )
		{
			BROWSER_free(next->szHref);
		}

		if ( next->szMedia != NULL )
		{
			BROWSER_free(next->szMedia);
		}

		BROWSER_free(next);
	}
}


/*****************************************************************************
*
* Function Name : FreeCssStyleInfo
* Description   : Frees all memory allocated for storage of CSS related data
*                 i.e. CSS reference list; current style sheet HREF; generic
*                 class styles tree and HTML tag style index
*
* Parameters    :
* Changes       : f_CssReferenceList, f_szCurrentCssHref,
*                 f_GenCssClassStylesTree, f_HtmlTagCssStyleIndex
* Returns       :
*
*****************************************************************************/
void FreeCssStyleInfo(void)
{
	/* Free CSS reference list */
	FreeCssRefList();

	/* Free current CSS HREF */
	if ( f_szCurrentCssHref != NULL )
	{
		BROWSER_free(f_szCurrentCssHref);
		f_szCurrentCssHref = NULL;
	}

	/* Free current CSS */
	FreeCurrentCss();
}


/*****************************************************************************
*
* Function Name : FreeCurrentCss
* Description   : Frees the current CSS i.e. current CSS HREF; generic CSS
*                 class styles tree; generic CSS contextual styles tree and
*                 HTML tag style index
*
* Parameters    :
* Changes       : f_GenCssClassStylesTree, f_GenCssContextStylesList,
*                 f_HtmlTagCssStyleIndex
* Returns       :
*
*****************************************************************************/
static void FreeCurrentCss(void)
{
	int i = 0;

	/* Free current CSS HREF */
	if ( f_szCurrentCssHref != NULL )
	{
		/* Clear HREF */
		BROWSER_free(f_szCurrentCssHref);
		f_szCurrentCssHref = NULL;
	}

	/* Free generic class styles */
	if ( f_GenCssClassStylesTree != NULL )
	{
		FreeClassStyles(f_GenCssClassStylesTree);
		f_GenCssClassStylesTree = NULL;
	}

#ifdef CONTEXTUAL_STYLES_SUPPORTED
	/* Free generic contextual styles */
	if ( f_GenCssContextStylesList != NULL )
	{
		FreeContextStyles(f_GenCssContextStylesList);
		f_GenCssContextStylesList = NULL;
	}
#endif /* CONTEXTUAL_STYLES_SUPPORTED */

	/* Free styles pointed to by HTML tag style index */
	for ( i = 0; i < (int)NUM_ELEMENTS(f_HtmlTagCssStyleIndex); i++ )
	{
		/* CSS styles to clear */
		if ( f_HtmlTagCssStyleIndex[i] != NULL )
		{
			/* Free generic style */
			if ( f_HtmlTagCssStyleIndex[i]->genericStyle != NULL )
			{
				FreeStyle(f_HtmlTagCssStyleIndex[i]->genericStyle);
				f_HtmlTagCssStyleIndex[i]->genericStyle = NULL;
			}

			/* Free class styles tree */
			if ( f_HtmlTagCssStyleIndex[i]->classStyles != NULL )
			{
				FreeClassStyles(f_HtmlTagCssStyleIndex[i]->classStyles);
				f_HtmlTagCssStyleIndex[i]->classStyles = NULL;
			}

#ifdef CONTEXTUAL_STYLES_SUPPORTED
			/* Free contextual styles list */
			if ( f_HtmlTagCssStyleIndex[i]->contextStyles != NULL )
			{
				FreeContextStyles(f_HtmlTagCssStyleIndex[i]->contextStyles);
				f_HtmlTagCssStyleIndex[i]->contextStyles = NULL;
			}
#endif /* CONTEXTUAL_STYLES_SUPPORTED */

			BROWSER_free(f_HtmlTagCssStyleIndex[i]);
			f_HtmlTagCssStyleIndex[i] = NULL;
		}
	}
}


/*****************************************************************************
*
* Function Name : FreeStyle
* Description   : Frees memory allocated to a single CSS style
*
* Parameters    : CSS_STYLE *
* Changes       :
* Returns       :
*
*****************************************************************************/
static void FreeStyle(CSS_STYLE *style)
{
	if (style)
	{
		if (style->color)
		{
			BROWSER_free(style->color);
		}
		if (style->bgColor)
		{
			BROWSER_free(style->bgColor);
		}
		if (style->fontFamily)
		{
			/* Free string property value */
			if (style->fontFamily->szValue)
			{
				BROWSER_free(style->fontFamily->szValue);
			}
			BROWSER_free(style->fontFamily);
		}
		if (style->fontSize)
		{
			BROWSER_free(style->fontSize);
		}
		if (style->fontStyle)
		{
			BROWSER_free(style->fontStyle);
		}
		if (style->fontWeight)
		{
			BROWSER_free(style->fontWeight);
		}
		if (style->textAlign)
		{
			BROWSER_free(style->textAlign);
		}
		BROWSER_free(style);
	}
}


/*****************************************************************************
*
* Function Name : FreeClassStyles
* Description   : Frees memory allocated to a CSS class styles tree.  Nodes
*                 are freed by traversing the tree post order recursively.
*
* Parameters    : CSS_CLASS_STYLE_TREE *
* Changes       :
* Returns       :
*
*****************************************************************************/
static void FreeClassStyles(CSS_CLASS_STYLE_TREE *styleTree)
{
	if ( styleTree != NULL )
	{
		/* free children */
		FreeClassStyles(styleTree->leftBranch);
		FreeClassStyles(styleTree->rightBranch);

		/* free contents of this node */
		if ( styleTree->szClassName != NULL )
		{
			BROWSER_free(styleTree->szClassName);
		}

		if ( styleTree->style != NULL )
		{
			FreeStyle(styleTree->style);
		}

		/* Free this node */
		BROWSER_free(styleTree);
	}
}


/*****************************************************************************
*
* Function Name : FreeTagClassList
* Description   : Frees memory allocated to a HTML tag class name list (also
*                 referred to as a style context)
*
* Parameters    : HTML_TAG_CLASS_LIST *
* Changes       :
* Returns       :
*
*****************************************************************************/
static void FreeTagClassList(HTML_TAG_CLASS_LIST *htmlTagClassList)
{
	HTML_TAG_CLASS_LIST *next;

	while ( htmlTagClassList != NULL )
	{
		next = htmlTagClassList;
		htmlTagClassList = htmlTagClassList->next;

		if ( next->szClassName != NULL )
		{
			BROWSER_free(next->szClassName);
		}

		BROWSER_free(next);
	}
}


/*****************************************************************************
*
* Function Name : FreeSelector
* Description   : Frees memory allocated to a CSS selector
*
* Parameters    : CSS_SELECTOR *
* Changes       :
* Returns       :
*
*****************************************************************************/
static void FreeSelector(CSS_SELECTOR *selector)
{
	CSS_SELECTOR *next;

	while ( selector != NULL )
	{
		next = selector;
		selector = selector->next;

		/* Free HTML tag class list */
		FreeTagClassList(next->tagClassList);

		/* Free selector structure */
		BROWSER_free(next);
	}
}


/*****************************************************************************
*
* Function Name : InitCssStyleIndex
* Description   : Initialises the CSS HTML style index
*
* Parameters    :
* Changes       : f_HtmlTagCssStyleIndex
* Returns       :
*
*****************************************************************************/
void InitCssStyleIndex(void)
{
	int i = 0;

	/* initialise each element of the HTML tag style index */
	for ( i = 0; i < (int)NUM_ELEMENTS(f_HtmlTagCssStyleIndex); i++ )
	{
		f_HtmlTagCssStyleIndex[i] = NULL;
	}
}


/*****************************************************************************
*
* Function Name : InitStyle
* Description   : Initialises a CSS style structure
*
* Parameters    : CSS_STYLE *
* Changes       :
* Returns       :
*
*****************************************************************************/
static void InitStyle(CSS_STYLE *style)
{
	if ( style != NULL )
	{
		style->color = NULL;
		style->bgColor = NULL;
		style->fontFamily = NULL;
		style->fontSize = NULL;
		style->fontStyle = NULL;
		style->fontWeight = NULL;
		style->textAlign = NULL;
	}
}


/*****************************************************************************
*
* Function Name : CopyStyle
* Description   : Copies a CSS style structure
*
* Parameters    : CSS_STYLE *
* Changes       :
* Returns       : CSS_STYLE *
*
*****************************************************************************/
static CSS_STYLE *CopyStyle(CSS_STYLE *style)
{
	CSS_STYLE *copy = NULL;

	if (style)
	{
		copy = BROWSER_malloc(sizeof(CSS_STYLE));

		if (copy)
		{
			copy->color      = style->color ? CopyUbyteProp(style->color) : NULL;
			copy->bgColor    = style->bgColor ? CopyUbyteProp(style->bgColor) : NULL;
			copy->fontFamily = style->fontFamily ? CopyStringProp(style->fontFamily) : NULL;
			copy->fontSize   = style->fontSize ? CopyUbyteProp(style->fontSize) : NULL;
			copy->fontStyle  = style->fontStyle ? CopyUbyteProp(style->fontStyle) : NULL;
			copy->fontWeight = style->fontWeight ? CopyUbyteProp(style->fontWeight) : NULL;
			copy->textAlign  = style->textAlign ? CopyAlignProp(style->textAlign) : NULL;
		}
		else
		{
			Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"CopyStyle: copy");
		}
	}

	return copy;
}


/*****************************************************************************
*
* Function Name : CopyUbyteProp
* Description   : Copies a style ubyte property e.g. font-style
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static CSS_UBYTE_PROP *CopyUbyteProp(CSS_UBYTE_PROP *property)
{
	CSS_UBYTE_PROP *copy = NULL;

	if (property)
	{
		copy = BROWSER_malloc(sizeof(CSS_UBYTE_PROP));

		if (copy)
		{
			copy->value = property->value;
			copy->bImportant = property->bImportant;
			copy->defCount = property->defCount;
		}
		else
		{
			Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"CopyUbyteProp: copy");
		}
	}
	return copy;
}


/*****************************************************************************
*
* Function Name : CopyStringProp
* Description   : Copies a style string property e.g. font-family
*
* Parameters    : CSS_STRING_PROP *
* Changes       :
* Returns       : CSS_STRING_PROP *
*
*****************************************************************************/
static CSS_STRING_PROP *CopyStringProp(CSS_STRING_PROP *property)
{
	CSS_STRING_PROP *copy = NULL;

	if (property)
	{
		copy = BROWSER_malloc(sizeof(CSS_STRING_PROP));

		if (copy)
		{
			/* Might as well play safe */
			if (property->szValue)
			{
				copy->szValue = BROWSER_malloc(strlen((char *)property->szValue)+1);
				if (copy->szValue)
				{
					strcpy((char *)copy->szValue, (char *)property->szValue);
				}
				else
				{
					Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"CopyStringProp: copy->szValue");
				}
			}
			else
			{
				copy->szValue = NULL;
			}
			copy->bImportant = property->bImportant;
			copy->defCount = property->defCount;
		}
		else
		{
			Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"CopyStringProp: copy");
		}
	}
	return copy;
}


/*****************************************************************************
*
* Function Name : CopyAlignProp
* Description   : Copies a style alignment property e.g. text-align
*
* Parameters    : CSS_ALIGN_PROP *
* Changes       :
* Returns       : CSS_ALIGN_PROP *
*
*****************************************************************************/
static CSS_ALIGN_PROP *CopyAlignProp(CSS_ALIGN_PROP *property)
{
	CSS_ALIGN_PROP *copy = NULL;

	if (property)
	{
		copy = BROWSER_malloc(sizeof(CSS_ALIGN_PROP));

		if (copy)
		{
			copy->value = property->value;
			copy->bImportant = property->bImportant;
			copy->defCount = property->defCount;
		}
		else
		{
			Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"CopyAlignProp: copy");
		}
	}
	return copy;
}


/*****************************************************************************
*
* Function Name : CopyTagClassList
* Description   : Copies a CSS HTML tag class list
*
* Parameters    : HTML_TAG_CLASS_LIST *
* Changes       :
* Returns       : HTML_TAG_CLASS_LIST *
*
*****************************************************************************/
static HTML_TAG_CLASS_LIST *CopyTagClassList(HTML_TAG_CLASS_LIST *orig)
{
	HTML_TAG_CLASS_LIST *returnCopy = NULL;
	HTML_TAG_CLASS_LIST *endOfCopy = NULL;
	HTML_TAG_CLASS_LIST *newElement = NULL;

	while (orig != NULL)
	{
		newElement = BROWSER_malloc(sizeof(HTML_TAG_CLASS_LIST));

		if (newElement)
		{
			newElement->next = NULL;
			newElement->htmlTag = orig->htmlTag;

			if (orig->szClassName)
			{
				newElement->szClassName = BROWSER_malloc(strlen((char *)orig->szClassName)+1);

				if (newElement->szClassName)
				{
					strcpy((char *)newElement->szClassName, (char *)orig->szClassName);
				}
				else
				{
					Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"CopyTagClassList: newElement->szClassName");
				}
			}
			else
			{
				newElement->szClassName = NULL;
			}

			/* Ensure start of the return copy is set */
			if (!returnCopy)
			{
				returnCopy = newElement;
			}
			else if (endOfCopy)
			{
				endOfCopy->next = newElement;
			}

			endOfCopy = newElement;
		}
		else
		{
			Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"CopyTagClassList: newElement");
		}

		/* Move to next element */
		orig = orig->next;
	}

	return returnCopy;
}


/*****************************************************************************
*
* Function Name : NewClassStyleTree
* Description   : Creates a new CSS class style tree i.e. single node
*
* Parameters    : UBYTE *, CSS_STYLE *
* Changes       :
* Returns       : CSS_CLASS_STYLE_TREE *
*
*****************************************************************************/
static CSS_CLASS_STYLE_TREE *NewClassStyleTree(UBYTE *szClass, CSS_STYLE *style)
{
	CSS_CLASS_STYLE_TREE *tree = NULL;

	/* Class and style must be provided */
	if (szClass && style)
	{
		tree = BROWSER_malloc(sizeof(CSS_CLASS_STYLE_TREE));

		if (tree)
		{
			tree->leftBranch = NULL;
			tree->rightBranch = NULL;

			tree->szClassName = BROWSER_malloc(strlen((char *)szClass)+1);

			if (tree->szClassName)
			{
				strcpy((char *)tree->szClassName, (char *)szClass);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"NewClassStyleTree: tree->szClassName");
			}
			tree->style = CopyStyle(style);
		}
		else
		{
			Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"NewClassStyleTree: tree");
		}
	}
	return tree;
}


/*****************************************************************************
*
* Function Name : InsertClassStyle
* Description   : Inserts a class style into a CSS class style tree
*
* Parameters    : CSS_CLASS_STYLE_TREE **, UBYTE *, CSS_STYLE *
* Changes       :
* Returns       :
*
*****************************************************************************/
static void InsertClassStyle(CSS_CLASS_STYLE_TREE **tree, UBYTE *szClass, CSS_STYLE *style)
{
	int classCompare = 0;
	CSS_CLASS_STYLE_TREE **tmpTree = NULL;

	if (szClass && style)
	{
		if (*tree)
		{
			tmpTree = tree;

			do
			{
				classCompare =
					strcmp((char *)szClass, (char *)(*tmpTree)->szClassName);

				/* Less than */
				if (classCompare<0)
				{
					tmpTree = &(*tmpTree)->leftBranch;
				}
				/* Greater than */
				else if (classCompare>0)
				{
					tmpTree = &(*tmpTree)->rightBranch;
				}
				/* Match */
				else
				{
					/* Cascade with existing style */
					CascadeStyle((*tmpTree)->style, style, FALSE);
					return;   /* Return now */
				}
			}
			while (*tmpTree);

			*tmpTree = NewClassStyleTree(szClass, style);
		}
		else
		{
			*tree = NewClassStyleTree(szClass, style);
		}
	}
}


/*****************************************************************************
*
* Function Name : GetClassStyle
* Description   : Gets a particular class style from a class style tree. The
*                 class name must be upper case.
*
* Parameters    : CSS_CLASS_STYLE_TREE *, UBYTE *
* Changes       :
* Returns       : CSS_STYLE *
*
*****************************************************************************/
static CSS_STYLE *GetClassStyle(CSS_CLASS_STYLE_TREE *tree, UBYTE *szClass)
{
	int classCompare;
	CSS_STYLE *style = NULL;

	while (tree)
	{
		classCompare = strcmp((char *)szClass, (char *)tree->szClassName);

		if (classCompare<0)
		{
			tree = tree->leftBranch;
		}
		else if (classCompare>0)
		{
			tree = tree->rightBranch;
		}
		/* We have a match */
		else
		{
			style = tree->style;
			break;
		}
	}

	return style;
}


/*****************************************************************************
*
* Function Name : CountBalanceTree
* Description   : Count balances a class style tree for efficient lookup by
*                 class name
*
* Parameters    : CSS_CLASS_STYLE_TREE **
* Changes       :
* Returns       :
*
*****************************************************************************/
static void CountBalanceTree(CSS_CLASS_STYLE_TREE **tree)
{
	USHORT leftnum, rightnum, i;

	if (*tree != NULL)
	{
		leftnum = GetTreeNodeCount((*tree)->leftBranch);
		rightnum = GetTreeNodeCount((*tree)->rightBranch);

		if (leftnum > rightnum)
		{
			for (i=1; i<=(leftnum-rightnum)/2; i++)
			{
				RightShiftTreeRoot(tree);
			}
		}
		else
		{
			for (i=1; i<=(rightnum-leftnum)/2; i++)
			{
				LeftShiftTreeRoot(tree);
			}
		}
		CountBalanceTree(&(*tree)->leftBranch);
		CountBalanceTree(&(*tree)->rightBranch);
	}
}


/*****************************************************************************
*
* Function Name : LeftShiftTreeRoot
* Description   : Left shifts the root node of a class style tree
*
* Parameters    : CSS_CLASS_STYLE_TREE **
* Changes       :
* Returns       :
*
*****************************************************************************/
static void LeftShiftTreeRoot(CSS_CLASS_STYLE_TREE **tree)
{
	CSS_CLASS_STYLE_TREE *current = NULL, *succParent = NULL;
	CSS_CLASS_STYLE_TREE *succ = *tree;

	if (*tree != NULL)
	{
		current = (*tree)->rightBranch;

		while (current != NULL)
		{
			succParent = succ;
			succ = current;
			current = current->leftBranch;
		}

		/* NOTE: Successor will NEVER have a left branch */
		if (succ != NULL)
		{
			/* Successor parent is NOT tree root */
			if (succParent && succParent != *tree)
			{
				/* Set successor parent left branch */
				succParent->leftBranch = succ->rightBranch;

				/* Set new root right branch */
				succ->rightBranch = (*tree)->rightBranch;
			}
			succ->leftBranch = (*tree)->leftBranch;

			(*tree)->leftBranch = NULL;
			(*tree)->rightBranch = NULL;

			/* Insert old root in new root's left branch */
			InsertTreeNode(&(succ->leftBranch), *tree);

			/* Set successor as root */
			*tree = succ;
		}
	}
}


/*****************************************************************************
*
* Function Name : RightShiftTreeRoot
* Description   : Right shifts the root node of a class style tree
*
* Parameters    : CSS_CLASS_STYLE_TREE **
* Changes       :
* Returns       :
*
*****************************************************************************/
static void RightShiftTreeRoot(CSS_CLASS_STYLE_TREE **tree)
{
	CSS_CLASS_STYLE_TREE *current = NULL, *predParent = NULL;
	CSS_CLASS_STYLE_TREE *pred = *tree;

	if (*tree != NULL)
	{
		current = (*tree)->leftBranch;

		while (current != NULL)
		{
			predParent = pred;
			pred = current;
			current = current->rightBranch;
		}

		/* NOTE: Predecessor will NEVER have a right branch */
		if (pred != NULL)
		{
			/* Predecessor parent is NOT tree root */
			if (predParent && predParent != *tree)
			{
				/* Set predecessor parent right branch */
				predParent->rightBranch = pred->leftBranch;

				/* Set new root left branch */
				pred->leftBranch = (*tree)->leftBranch;
			}
			pred->rightBranch = (*tree)->rightBranch;

			(*tree)->leftBranch = NULL;
			(*tree)->rightBranch = NULL;

			/* Insert old root in new root's right branch */
			InsertTreeNode(&(pred->rightBranch), *tree);

			/* Set predecessor as root */
			*tree = pred;
		}
	}
}


/*****************************************************************************
*
* Function Name : InsertTreeNode
* Description   : Inserts a node within an existing class style tree
*
* Parameters    : CSS_CLASS_STYLE_TREE **, CSS_CLASS_STYLE_TREE *
* Changes       :
* Returns       :
*
*****************************************************************************/
static void InsertTreeNode(CSS_CLASS_STYLE_TREE **tree, CSS_CLASS_STYLE_TREE *node)
{
	int classCompare = 0;
	CSS_CLASS_STYLE_TREE **tmpTree = NULL;

	if (node)
	{
		if (*tree)
		{
			tmpTree = tree;

			do
			{
				classCompare =
					strcmp((char *)node->szClassName, (char *)(*tmpTree)->szClassName);

				/* Assume no duplicates */
				if (classCompare<0)
				{
					tmpTree = &(*tmpTree)->leftBranch;
				}
				else
				{
					tmpTree = &(*tmpTree)->rightBranch;
				}
			}
			while (*tmpTree);

			*tmpTree = node;
		}
		else
		{
			*tree = node;
		}
	}
}


/*****************************************************************************
*
* Function Name : GetTreeNodeCount
* Description   : Determines the number nodes that exist within a class style
*                 tree
*
* Parameters    : CSS_CLASS_STYLE_TREE *
* Changes       :
* Returns       : int
*
*****************************************************************************/
static USHORT GetTreeNodeCount(CSS_CLASS_STYLE_TREE *tree)
{
	USHORT count = 0;

	if (tree != NULL)
	{
		++count;

		count += GetTreeNodeCount(tree->leftBranch);
		count += GetTreeNodeCount(tree->rightBranch);
	}
	return count;
}


/*****************************************************************************
*
* Function Name : BalanceStyleTrees
* Description   : Balances all class style trees i.e. generic class styles
*                 and class styles specific to a particular HTML tag
*
* Parameters    :
* Changes       : f_GenCssClassStylesTree, f_HtmlTagCssStyleIndex
* Returns       :
*
*****************************************************************************/
static void BalanceStyleTrees(void)
{
	int i = 0;

	/* Balance generic CSS class styles tree */
	if (f_GenCssClassStylesTree)
	{
		CountBalanceTree(&f_GenCssClassStylesTree);
	}

	/* Balance any class trees specific to HTML tags */
	for ( i = 0; i < (int)NUM_ELEMENTS(f_HtmlTagCssStyleIndex); i++ )
	{
		/* CSS styles to clear */
		if (f_HtmlTagCssStyleIndex[i] && f_HtmlTagCssStyleIndex[i]->classStyles)
		{
			CountBalanceTree(&f_HtmlTagCssStyleIndex[i]->classStyles);
		}
	}
}


/*****************************************************************************
*
* Function Name : MatchTagClassLists
* Description   : Determines whether two HTML tag class lists match
*
* Parameters    : HTML_TAG_CLASS_LIST *, HTML_TAG_CLASS_LIST *
* Changes       :
* Returns       : TRUE, FALSE
*
*****************************************************************************/
static BOOLEAN MatchTagClassLists(HTML_TAG_CLASS_LIST *list1, HTML_TAG_CLASS_LIST *list2)
{
	BOOLEAN match = FALSE;

	while (list1 && list2)
	{
		if (list1->htmlTag == list2->htmlTag &&
			((list1->szClassName && list2->szClassName &&
			!strcmp((char *)list1->szClassName, (char *)list2->szClassName)) ||
		    (!list1->szClassName && !list2->szClassName)))
		{
			match = TRUE;
		}
		else
		{
			match = FALSE;
			break;
		}

		/* Move onto next element */
		list1 = list1->next;
		list2 = list2->next;
	}

	if ( list1 || list2 )
	{
		match = FALSE;
	}

	return match;
}


/*****************************************************************************
*
* Function Name : TriggerCSS
* Description   : Triggers processing a Cascading Style Sheet
*
* Parameters    : FRAME *, CONTENT_OBJ *
* Changes       : f_szCurrentCssHref, f_CssStyleDefCount
* Returns       : STATUS
*
*****************************************************************************/
STATUS TriggerCSS(FRAME *frame, CONTENT_OBJ *cssObj)
{
	/* Free any currently loaded CSS */
	if ( f_szCurrentCssHref != NULL )
	{
		FreeCurrentCss();
	}

	/* Set current CSS HREF */
	f_szCurrentCssHref = BROWSER_malloc(strlen((char *)cssObj->szSrc)+1);

	if ( f_szCurrentCssHref )
	{
		strcpy((char *)f_szCurrentCssHref, (char *)cssObj->szSrc);
	}
	else
	{
		Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TriggerCSS: f_szCurrentCssHref");
	}

	/* Reset style definition counter */
	f_CssStyleDefCount = 0;

	/* Parse CSS */
	DecodeCSS(cssObj);

	/* Free content object */
	FreeContentObject(cssObj);

	/* Balance class style trees */
	BalanceStyleTrees();

	/* Continue decoding HTML */
	TriggerHTML(frame);

	return OK;
}


/*****************************************************************************
*
* Function Name : DecodeCSS
* Description   : Parses a cascading style sheet
*
* Parameters    : CONTENT_OBJ *
* Changes       :
* Returns       :
*
*****************************************************************************/
static void DecodeCSS(CONTENT_OBJ *cssObj)
{
	UBYTE *startPtr, *endPtr, *szParseText;
	BOOLEAN bInComment = FALSE;
	UBYTE last = 0;

	CSS_SELECTOR *selector = NULL;
	CSS_STYLE *style = NULL;

	if ( cssObj && cssObj->size )
	{
		startPtr = cssObj->data_ptr;

		/* While we still have CSS data to read */
		while ((ULONG)(cssObj->data_ptr - cssObj->data) <= cssObj->size)
		{
			if ( *(cssObj->data_ptr) == '{' )
			{
				if (!bInComment && last)
				{
					if (selector) break;   /* Error */

					endPtr = cssObj->data_ptr-1;
					szParseText = BROWSER_malloc((size_t)(endPtr-startPtr+2));
					if (szParseText)
					{
						szParseText = memcpy((char *)szParseText, (char *)startPtr, (size_t)(endPtr-startPtr+1));
						szParseText[endPtr-startPtr+1] = '\0';

						selector = ParseStyleSelector(szParseText);
						BROWSER_free(szParseText);
						szParseText = NULL;
					}
					else
					{
						Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"DecodeCSS: szParseText");
					}

					startPtr = cssObj->data_ptr+1;
				}
			}
			else if ( *(cssObj->data_ptr) == '}' )
			{
				if (!bInComment && last)
				{
					if (style) break;

					endPtr = cssObj->data_ptr-1;
					szParseText = BROWSER_malloc((size_t)(endPtr-startPtr+2));
					if (szParseText)
					{
						szParseText = memcpy((char *)szParseText, (char *)startPtr, (size_t)(endPtr-startPtr+1));
						szParseText[endPtr-startPtr+1] = '\0';

						style = ParseStyleDef(szParseText, FALSE);
						BROWSER_free(szParseText);
						szParseText = NULL;
					}
					else
					{
						Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"DecodeCSS: szParseText");
					}

					/* Must have a selector and a style */
					if ( selector && style )
					{
						/* Set property definition counts so we know
						   how properties should be cascaded later */
						SetPropDefCounts(style);

						/* Store selector and style */
						StoreStyleRule(selector, style);
					}

					if (selector)
					{
						FreeSelector(selector);
						selector = NULL;
					}
					if (style)
					{
						FreeStyle(style);
						style = NULL;
					}

					startPtr = cssObj->data_ptr+1;
				}
			}
			else if ( *(cssObj->data_ptr) == '*' )
			{
				if ( !bInComment && last == '/' )
				{
					bInComment = TRUE;
				}
			}
			else if ( *(cssObj->data_ptr) == '/' )
			{
				if ( bInComment && last == '*' )
				{
					bInComment = FALSE;
				}
			}

			/* Next CSS character */
			last = *(cssObj->data_ptr++);
		}

		if (selector)
		{
			FreeSelector(selector);
			selector = NULL;
		}
		if (style)
		{
			FreeStyle(style);
			style = NULL;
		}
	}
}


/*****************************************************************************
*
* Function Name : ParseStyleDef
* Description   : Parses a NULL terminated string containing a CSS style
*                 definition e.g. "color:red; text-align:right!important;"
*
* Parameters    : UBYTE *, BOOLEAN
* Changes       :
* Returns       : CSS_STYLE *
*
*****************************************************************************/
static CSS_STYLE *ParseStyleDef(UBYTE *szData, BOOLEAN bInLine)
{
	UBYTE text[MAX_NAME+1];
	BOOLEAN bContinue = TRUE;   /* Default to continue processing */
	BOOLEAN bStyleSet = FALSE;

	CSS_STYLE *style = NULL;
	UBYTE *szPropertyName = NULL;
	UBYTE *szPropertyValue = NULL;
    BOOLEAN bImportant = FALSE;

	style = BROWSER_malloc(sizeof(CSS_STYLE));

	if ( style )
	{
		InitStyle(style);

		do
		{
			/* Property name */
			if ( isalnum(*szData) )
			{
				GetKeyword(&szData, text);

				/* Should not already have property name */
				if ( szPropertyName )
				{
					break;
				}

				szPropertyName = BROWSER_malloc(strlen((char *)text)+1);

				if ( szPropertyName )
				{
					strcpy((char *)szPropertyName, (char *)text);
				}
				else
				{
					Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"ParseStyleDef: szPropertyName");
				}
				continue;
			}
			/* Property value */
			else if ( *szData == ':' )
			{
				szData++;
				GetPropertyValue(&szData, text);

				/* Should not already have property value */
				if ( szPropertyValue )
				{
					break;
				}

				szPropertyValue = BROWSER_malloc(strlen((char *)text)+1);

				if ( szPropertyValue )
				{
					strcpy((char *)szPropertyValue, (char *)text);
				}
				else
				{
					Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"ParseStyleDef: szPropertyValue");
				}
			}
			/* Important weighting */
			else if ( *szData == '!' )
			{
				++szData;
				GetKeyword(&szData, text);

				if ( !strcmp((char *)text, "IMPORTANT") )
					bImportant = TRUE;
			}
			/* White space */
			else if ( IS_WHITE_SPACE(*szData) )
			{
				/* Eat white space */
				do { ++szData; } while ( IS_WHITE_SPACE(*szData) );
			}
			/* Comment */
			else if ( *szData == '/' && !bInLine && *(szData+1) == '*' )
			{
				szData = (UBYTE *)strstr((char *)szData, "*/");
				if ( szData == NULL )
					break;

				szData+=2;
			}
			/* Property definition to store */
			else if ( *szData == ';' || *szData == '\0' )
			{
				if ( szPropertyName && szPropertyValue )
				{
					/* Process style property */
                    bStyleSet = (BOOLEAN)(ProcessPropNameValue(szPropertyName, szPropertyValue, bImportant, style) || bStyleSet);
					bImportant = FALSE;

					BROWSER_free(szPropertyName);
					szPropertyName = NULL;

					BROWSER_free(szPropertyValue);
					szPropertyValue = NULL;
				}
				/* Error */
				else
				{
					break;
				}

				if ( *szData == '\0' )
					bContinue = FALSE;
				else
					++szData;
			}
			/* Syntax error */
			else
			{
				break;
			}
		}
		while ( bContinue );

		if ( szPropertyName )
		{
			BROWSER_free(szPropertyName);
			szPropertyName = NULL;
		}
		if ( szPropertyValue )
		{
			BROWSER_free(szPropertyValue);
			szPropertyValue = NULL;
		}
		if ( !bStyleSet )
		{
			FreeStyle(style);
			style = NULL;
		}
	}
	else
	{
		Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"ParseStyleDef: style");
	}

	return style;
}


/*****************************************************************************
*
* Function Name : ParseStyleSelector
* Description   : Parses a NULL terminated string containing a CSS style
*                 selector e.g. "OL OL LI, H3.strong, B"
*
* Parameters    : UBYTE *
* Changes       :
* Returns       : CSS_SELECTOR *
*
*****************************************************************************/
static CSS_SELECTOR *ParseStyleSelector(UBYTE *szData)
{
	UBYTE name[MAX_NAME+1];
	CSS_SELECTOR *selector = NULL;
	HTML_TAG_CLASS_LIST *tagClassList = NULL;

	UBYTE *szClassName = NULL;
	HTML_TAG htmlTag = INVALID_HTML_TAG;
	BOOLEAN bContinue = TRUE;
	BOOLEAN bError = FALSE;

	do
	{
		/* HTML tag */
		if ( isalpha(*szData) )
		{
			GetKeyword(&szData, name);

			/* Get HTML tag enum */
			htmlTag = GetHTMLTag(name);

			if ( htmlTag == INVALID_HTML_TAG )
			{
				/* Clear any current HTML tag class list */
				if (tagClassList)
				{
					FreeTagClassList(tagClassList);
					tagClassList = NULL;
				}

				/* Ignore any associated class name */
				if ( *szData == '.' )
					GetKeyword(&szData, name);
			}
		}
		/* Class name */
		else if ( *szData == '.' )
		{
			szData++;

			/* Class name must start with a letter and
			   we must not already have a class name */
			if ( !isalpha(*szData) || szClassName )
			{
				bError = TRUE;
				break;
			}
			GetKeyword(&szData, name);
			szClassName = BROWSER_malloc(strlen((char *)name)+1);

			if ( szClassName )
			{
				strcpy((char *)szClassName, (char *)name);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"ParseStyleSelector: szClassName");
			}
		}
		/* End of HTML tag and/or class name */
		else if ( IS_WHITE_SPACE(*szData) || *szData == ',' || *szData == '\0' )
		{
			/* Handle any HTML tag class name pair */
			if ( szClassName || htmlTag != INVALID_HTML_TAG )
			{
				AddTagClass(htmlTag, szClassName, &tagClassList);

				/* Reset HTML tag and class name */
				htmlTag = INVALID_HTML_TAG;
				if ( szClassName )
				{
					BROWSER_free(szClassName);
					szClassName = NULL;
				}
			}

			/* Eat any white space */
			if ( IS_WHITE_SPACE(*szData) )
			{
				do { ++szData; } while ( IS_WHITE_SPACE(*szData) );
			}
			else
			{
				/* Add any HTML tag class list to the selector object */
				if ( tagClassList )
				{
					AddSelectorElement(tagClassList, &selector);
					tagClassList = NULL;   /* So memory gets freed as part of selector */
				}

				/* Move past comma */
				else if ( *szData == ',' )
				{
					++szData;
				}
				/* Flag finish */
				else if ( *szData == '\0' )
				{
					bContinue = FALSE;
				}
			}
		}
		/* Comment */
		else if ( *szData == '/' && *(szData+1) == '*' )
		{
			szData = (UBYTE *)strstr((char *)szData, "*/");
			if ( szData == NULL )
				break;

			szData+=2;
		}
		/* Invalid syntax */
		else
		{
			bError = TRUE;
			break;
		}
	}
	while ( bContinue );

	if (bError && selector)
	{
		FreeSelector(selector);
		selector = NULL;
	}
	if (szClassName)
	{
		BROWSER_free(szClassName);
		szClassName = NULL;
	}
	if (tagClassList)
	{
		FreeTagClassList(tagClassList);
		tagClassList = NULL;
	}

	/* Return selector object */
	return selector;
}


/*****************************************************************************
*
* Function Name : SetPropDefCounts
* Description   : Sets property definition counts for a particular CSS style.
*                 These are used to determine how properties should be
*                 cascaded for equally weighted styles later.
*
* Parameters    : CSS_STYLE *
* Changes       : f_CssStyleDefCount
* Returns       : BOOLEAN
*
*****************************************************************************/
static BOOLEAN SetPropDefCounts(CSS_STYLE *style)
{
	BOOLEAN bSuccess = FALSE;

	/* Any better way of ensuring
	   f_CssStyleDefCount does not go out of range? */
	if (style && f_CssStyleDefCount < MAX_STYLE_DEFINITIONS)
	{
		++f_CssStyleDefCount;

		if (style->color)
		{
			style->color->defCount = f_CssStyleDefCount;
		}

		if (style->bgColor)
		{
			style->bgColor->defCount = f_CssStyleDefCount;
		}

		if (style->fontFamily)
		{
			style->fontFamily->defCount = f_CssStyleDefCount;
		}

		if (style->fontSize)
		{
			style->fontSize->defCount = f_CssStyleDefCount;
		}

		if (style->fontStyle)
		{
			style->fontStyle->defCount = f_CssStyleDefCount;
		}

		if (style->fontWeight)
		{
			style->fontWeight->defCount = f_CssStyleDefCount;
		}

		if (style->textAlign)
		{
			style->textAlign->defCount = f_CssStyleDefCount;
		}

		bSuccess = TRUE;
	}

	return bSuccess;
}


/*****************************************************************************
*
* Function Name : StoreStyleRule
* Description   : Stores a CSS style rule for reference later
*
* Parameters    : CSS_SELECTOR *, CSS_STYLE *
* Changes       :
* Returns       :
*
*****************************************************************************/
static void StoreStyleRule(CSS_SELECTOR *selector, CSS_STYLE *style)
{
	HTML_TAG_CLASS_LIST *htmlTagClassList;
	CSS_HTML_STYLE *newHtmlStyle;

	/* For each selector element */
	while (selector != NULL)
	{
		/* Get the HTML tag class list */
		htmlTagClassList = selector->tagClassList;

		/* NON generic class; specific to a particular HTML tag
		   i.e. HTML tag set on first element */
		if (htmlTagClassList->htmlTag != INVALID_HTML_TAG)
		{
			/* Create HTML style structure if required */
			if (f_HtmlTagCssStyleIndex[htmlTagClassList->htmlTag] == NULL)
			{
				newHtmlStyle = BROWSER_malloc(sizeof(CSS_HTML_STYLE));

				if (newHtmlStyle)
				{
					newHtmlStyle->genericStyle = NULL;
					newHtmlStyle->classStyles = NULL;
#ifdef CONTEXTUAL_STYLES_SUPPORTED
					newHtmlStyle->contextStyles = NULL;
#endif

					f_HtmlTagCssStyleIndex[htmlTagClassList->htmlTag] = newHtmlStyle;
				}
				else
				{
					Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"StoreStyleRule: newHtmlStyle");

					/* Abandon storing this style */
					continue;
				}
			}

			/* Contextual style i.e. more than 1 list element */
			if (htmlTagClassList->next)
			{
#ifdef CONTEXTUAL_STYLES_SUPPORTED
				AddContextStyle(&f_HtmlTagCssStyleIndex[htmlTagClassList->htmlTag]->contextStyles,
					htmlTagClassList, style);
#endif
			}
			/* Class style */
			else if (htmlTagClassList->szClassName)
			{
				InsertClassStyle(&f_HtmlTagCssStyleIndex[htmlTagClassList->htmlTag]->classStyles,
					htmlTagClassList->szClassName, style);
			}
			/* Generic style */
			else
			{
				/* Cascade with existing style */
				if (f_HtmlTagCssStyleIndex[htmlTagClassList->htmlTag]->genericStyle)
				{
					CascadeStyle(f_HtmlTagCssStyleIndex[htmlTagClassList->htmlTag]->genericStyle, style, FALSE);
				}
				/* Store initial style */
				else
				{
					f_HtmlTagCssStyleIndex[htmlTagClassList->htmlTag]->genericStyle =
						CopyStyle(style);
				}
			}
		}
		/* Generic class style i.e. not specific to a HTML tag */
		else
		{
			/* Contextual style */
			if (htmlTagClassList->next)
			{
#ifdef CONTEXTUAL_STYLES_SUPPORTED
				AddContextStyle(&f_GenCssContextStylesList, htmlTagClassList, style);
#endif
			}
			/* Class style */
			else
			{
				InsertClassStyle(&f_GenCssClassStylesTree, htmlTagClassList->szClassName, style);
			}
		}

		selector = selector->next;
	}
}


/*****************************************************************************
*
* Function Name : GetKeyword
* Description   : Extracts an alpha numeric keyword pointed to within a NULL
*                 terminated string.  The current location within the string
*                 is updated appropriately.  Keywords are converted to upper
*                 case.
*
* Parameters    : UBYTE **, UBYTE *
* Changes       :
* Returns       :
*
*****************************************************************************/
static void GetKeyword(UBYTE **szData, UBYTE *keyword)
{
    UBYTE c = 0;
	int i = 0;

	/* Eat any white space */
	while ( IS_WHITE_SPACE(**szData) ) { (*szData)++; }

	/* Copy alpha numeric name characters */
    for ( i = 0; i < MAX_NAME-1; i++ )
    {
		/* Get next character */
        c = **szData;

        if (c == '\0') break;

		/* Character is alpha numeric */
		if ( isalnum(c) || c == '_' || c == '-' )
		{
			/* Build up keyword */
			*keyword++ = (UBYTE)toupper(c);
		}
		else
		{
			break;
		}
		(*szData)++;
    }
    *keyword = '\0';
}


/*****************************************************************************
*
* Function Name : GetPropertyValue
* Description   : Extracts a CSS style property value pointed to within a NULL
*                 terminated string.  The current location within the string
*                 is updated appropriately.  Multiple white spaces; spaces
*                 after commas and speach marks are ignored.
*
* Parameters    : UBYTE **, UBYTE *
* Changes       :
* Returns       :
*
*****************************************************************************/
static void GetPropertyValue(UBYTE **szData, UBYTE *value)
{
    UBYTE c = 0, last;
	int i;

	/* Eat any white space */
	while ( IS_WHITE_SPACE(**szData) ) { (*szData)++; }

	/* Copy alpha numeric name characters */
    for ( i = 0; i < MAX_NAME-1; i++ )
    {
		last = c;

		/* Get next character */
        c = **szData;

        /* End of value encountered */
		if (c == '\0' || c == ';' || c == '}' || c == '!')
			break;

		/* Ignore multiple white space; space after comma and speech marks */
		if ( !( ( IS_WHITE_SPACE(c) &&
			    ( IS_WHITE_SPACE(last) || (last && *(value-1) == ',' ) ) )
			   || c == '\'' || c == '\"' ) )
		{
			*value++ = (UBYTE)toupper(c);
		}
		(*szData)++;
    }

	/* Remove single trailing white space */
	if ( IS_WHITE_SPACE(last) )
		--value;

    *value = '\0';
}


/*****************************************************************************
*
* Function Name : AddTagClass
* Description   : Adds an HTML tag class name pair to the front of a HTML tag
*                 class list
*
* Parameters    : HTML_TAG, UBYTE *, HTML_TAG_CLASS_LIST **
* Changes       :
* Returns       :
*
*****************************************************************************/
static void AddTagClass(HTML_TAG htmlTag, UBYTE *szClassName, HTML_TAG_CLASS_LIST **list)
{
	HTML_TAG_CLASS_LIST *newList;

	/* Append HTML tag/Class name to start of list */
	newList = BROWSER_malloc(sizeof(HTML_TAG_CLASS_LIST));

	if ( newList )
	{
		newList->htmlTag = htmlTag;

		if (szClassName)
		{
			newList->szClassName = BROWSER_malloc(strlen((char *)szClassName)+1);

			if ( newList->szClassName )
			{
				strcpy((char *)newList->szClassName, (char *)szClassName);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"AddTagClass: newList->szClassName");
			}
		}
		else
		{
			newList->szClassName = NULL;
		}

		newList->next = *list;
		*list = newList;
	}
	else
	{
		Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"AddHtmlTagClass: newList");
	}
}


/*****************************************************************************
*
* Function Name : AddSelectorElem
* Description   : Adds an element (i.e. HTML tag class list) to the front of
*                 a CSS selector object
*
* Parameters    : HTML_TAG_CLASS_LIST *, CSS_SELECTOR **
* Changes       :
* Returns       :
*
*****************************************************************************/
static void AddSelectorElement(HTML_TAG_CLASS_LIST *tagClassList, CSS_SELECTOR **selector)
{
	CSS_SELECTOR *newSelector;

	newSelector = BROWSER_malloc(sizeof(CSS_SELECTOR));

	if ( newSelector )
	{
		newSelector->tagClassList = tagClassList;

		newSelector->next = *selector;
		*selector = newSelector;
	}
	else
	{
		Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"AddContext: newList");
	}
}


/*****************************************************************************
*
* Function Name : SetUbyteProp
* Description   : Sets a style byte property
*
* Parameters    : CSS_UBYTE_PROP **, UBYTE, BOOLEAN, USHORT
* Changes       :
* Returns       : BOOLEAN
*
*****************************************************************************/
static BOOLEAN SetUbyteProp(CSS_UBYTE_PROP **property, ULONG value, BOOLEAN bImportant,
					 USHORT defCount)
{
	BOOLEAN bSuccess = FALSE;

	if (!*property)
	{
		*property = BROWSER_malloc(sizeof(CSS_UBYTE_PROP));
	}

	if (*property)
	{
		(*property)->value = value;
		(*property)->bImportant = bImportant;
		(*property)->defCount = defCount;

		bSuccess = TRUE;
	}
	else
	{
		Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"SetUbyteProp: *property");
	}

	return bSuccess;
}


/*****************************************************************************
*
* Function Name : SetStringProp
* Description   : Sets a style string property
*
* Parameters    : CSS_STRING_PROP **, UBYTE *, BOOLEAN, USHORT
* Changes       :
* Returns       : BOOLEAN
*
*****************************************************************************/
static BOOLEAN SetStringProp(CSS_STRING_PROP **property, UBYTE *szValue, BOOLEAN bImportant,
					  USHORT defCount)
{
	BOOLEAN bSuccess = FALSE;

	if (!*property)
	{
		*property = BROWSER_malloc(sizeof(CSS_STRING_PROP));
	}

	if (*property)
	{
		/* Copy value */
		if (szValue)
		{
			(*property)->szValue = BROWSER_malloc(strlen((char *)szValue)+1);

			if ( (*property)->szValue )
			{
				strcpy((char *)(*property)->szValue, (char *)szValue);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"SetStringProp: (*property)->szValue");
			}
		}
		(*property)->bImportant = bImportant;
		(*property)->defCount = defCount;

		bSuccess = TRUE;
	}
	else
	{
		Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"SetStringProp: *property");
	}

	return bSuccess;
}


/*****************************************************************************
*
* Function Name : SetAlignProp
* Description   : Sets a style alignment property
*
* Parameters    : CSS_ALIGN_PROP **, HORIZONTAL_ALIGNMENT, BOOLEAN, USHORT
* Changes       :
* Returns       :
*
*****************************************************************************/
static BOOLEAN SetAlignProp(CSS_ALIGN_PROP **property, HORIZONTAL_ALIGNMENT value, BOOLEAN bImportant,
					 USHORT defCount)
{
	BOOLEAN bSuccess = FALSE;

	if (!*property)
	{
		*property = BROWSER_malloc(sizeof(CSS_ALIGN_PROP));
	}

	if (*property)
	{
		(*property)->value = value;
		(*property)->bImportant = bImportant;
		(*property)->defCount = defCount;

		bSuccess = TRUE;
	}
	else
	{
		Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"SetAlignProp: *property");
	}

	return bSuccess;
}


/*****************************************************************************
*
* Function Name : ProcessPropNameValue
* Description   : Processes a property name value pair that has just been read
*                 and cascades it with an existing style
*
* Parameters    : UBYTE *, UBYTE *, BOOLEAN, CSS_STYLE *
* Changes       :
* Returns       : BOOLEAN
*
*****************************************************************************/
static BOOLEAN ProcessPropNameValue(UBYTE *szPropName, UBYTE *szPropValue, BOOLEAN bImportant,
							 CSS_STYLE *style)
{
	BOOLEAN bSuccess = FALSE;

	if ( style != NULL )
	{
		if (!strcmp((char *)szPropName, "FONT"))
		{
			bSuccess = ProcessFontPropValue(szPropValue, bImportant, style);
		}
		else if (!strcmp((char *)szPropName, "FONT-FAMILY"))
		{
			if ( bImportant || !(style->fontFamily && style->fontFamily->bImportant) )
			{
				UBYTE *commaPtr = NULL;
				UBYTE *szNewValue = NULL;

				/* Search for occurance of comma */
				commaPtr = (UBYTE *)strchr((char *)szPropValue, (int)',');

				/* Multiple font names */
				if ( commaPtr )
				{
					szNewValue = BROWSER_malloc((size_t)(commaPtr-szPropValue+1));

					if ( szNewValue )
					{
						strncpy((char *)szNewValue, (char *)szPropValue, (size_t)(commaPtr - szPropValue));
						szNewValue[commaPtr-szPropValue] = '\0';

						bSuccess = SetStringProp(&style->fontFamily, szNewValue, bImportant, 0);

						BROWSER_free(szNewValue);
						szNewValue = NULL;
					}
					else
					{
						Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"ProcessPropNameValue: szNewValue");
					}
				}
				else
				{
					bSuccess = SetStringProp(&style->fontFamily, szPropValue, bImportant, 0);
				}
			}
		}
		else if (!strcmp((char *)szPropName, "FONT-STYLE"))
		{
			if (bImportant || !(style->fontStyle && style->fontStyle->bImportant))
			{
				UBYTE fontStyle;

				if (!strcmp((char *)szPropValue, "ITALIC"))
				{
					fontStyle = FONT_STYLE_ITALIC;
				}
				else if (!strcmp((char *)szPropValue, "NORMAL"))
				{
					fontStyle = FONT_STYLE_NORMAL;
				}
				else
				{
					return bSuccess;
				}
				bSuccess = SetUbyteProp(&style->fontStyle, (ULONG)fontStyle, bImportant, 0);
			}
		}
		else if (!strcmp((char *)szPropName, "FONT-SIZE"))
		{
			if (bImportant || !(style->fontSize && style->fontSize->bImportant))
			{
				UBYTE fontSize;

				if (GetFontSizeFromSizeString(szPropValue, &fontSize))
				{
					bSuccess = SetUbyteProp(&style->fontSize, (ULONG)fontSize, bImportant, 0);
				}
			}
		}
		else if (!strcmp((char *)szPropName, "COLOR"))
		{
			if (bImportant || !(style->color && style->color->bImportant))
			{
				ULONG colour;

				/* Convert to lower case to prevent colour names being ignored */
				StringToLower(szPropValue);

				/* Will always get a colour */
				colour = ColourStringToTrueColour(szPropValue);

				bSuccess = SetUbyteProp(&style->color, colour, bImportant, 0);
			}
		}
		else if (!strcmp((char *)szPropName, "BACKGROUND-COLOR"))
		{
			if (bImportant || !(style->bgColor && style->bgColor->bImportant))
			{
				ULONG bgColour;

				/* Convert to lower case to prevent colour names being ignored */
				StringToLower(szPropValue);

					/* Will always get a colour */
				bgColour = ColourStringToTrueColour(szPropValue);

				bSuccess = SetUbyteProp(&style->bgColor, bgColour, bImportant, 0);
			}
		}
		else if (!strcmp((char *)szPropName, "FONT-WEIGHT"))
		{
			if (bImportant || !(style->fontWeight && style->fontWeight->bImportant))
			{
				UBYTE fontWeight;

				if (!strcmp((char *)szPropValue, "BOLD") ||
					!strcmp((char *)szPropValue, "BOLDER"))
				{
					fontWeight = FONT_STYLE_BOLD;
				}
				else if (!strcmp((char *)szPropValue, "NORMAL") ||
					     !strcmp((char *)szPropValue, "LIGHTER"))
				{
					fontWeight = FONT_STYLE_NORMAL;
				}
				else
				{
					return bSuccess;
				}
				bSuccess = SetUbyteProp(&style->fontWeight, (ULONG)fontWeight, bImportant, 0);
			}
		}
		else if ( !strcmp((char *)szPropName, "TEXT-ALIGN" ))
		{
			if (bImportant || !(style->textAlign && style->textAlign->bImportant))
			{
				HORIZONTAL_ALIGNMENT textAlign;

				if (!strcmp((char *)szPropValue, "CENTER"))
				{
					textAlign = HA_CENTER;
				}
				else if (!strcmp((char *)szPropValue, "RIGHT"))
				{
					textAlign = HA_RIGHT;
				}
				else if (!strcmp((char *)szPropValue, "LEFT"))
				{
					textAlign = HA_LEFT;
				}
				else
				{
					return bSuccess;
				}
				bSuccess = SetAlignProp(&style->textAlign, textAlign, bImportant, 0);
			}
		}
	}
	return bSuccess;
}


/*****************************************************************************
*
* Function Name : ProcessFontPropValue
* Description   : Validates a "font" property value and cascades it with an
*                 existing style
*
* Parameters    : UBYTE *, BOOLEAN, CSS_STYLE *
* Changes       :
* Returns       :
*
*****************************************************************************/
static BOOLEAN ProcessFontPropValue(UBYTE *szValue, BOOLEAN bImportant, CSS_STYLE *style)
{
	BOOLEAN bSuccess = FALSE;

	BOOLEAN bFinished = FALSE;
	BOOLEAN bDoneFontStyle = FALSE, bDoneFontWeight = FALSE, bDoneFontSize = FALSE;
	UBYTE fontSize = 0;

	UBYTE name[MAX_NAME+1];
	int i;

	if (style != NULL)
	{
		do
		{
			if (!bDoneFontSize)
			{
				/* Get next property value token */
				for ( i = 0; i < MAX_NAME-1; i++ )
				{
					if (IS_WHITE_SPACE(*szValue) )
					{
						szValue++;
						break;
					}
					else if (*szValue == '\0')
					{
						bFinished = TRUE;
						break;
					}
					name[i] = *(szValue++);
				}
				name[i] = '\0';

				if (!bDoneFontStyle &&
					!strcmp((char *)name, "ITALIC"))
				{
                    bSuccess = (BOOLEAN)(SetUbyteProp(&style->fontStyle, FONT_STYLE_ITALIC, bImportant, 0) || bSuccess);
					bDoneFontStyle = TRUE;
				}
				else if (!bDoneFontWeight &&
				         (!strcmp((char *)name, "BOLD") ||
						  !strcmp((char *)name, "BOLDER") ||
						  !strcmp((char *)name, "LIGHTER")))
				{
					UBYTE fontWeight =
						!strcmp((char *)name, "LIGHTER") ? FONT_STYLE_NORMAL : FONT_STYLE_BOLD;

                    bSuccess = (BOOLEAN)(SetUbyteProp(&style->fontWeight, (ULONG)fontWeight,  bImportant, 0) || bSuccess);

					bDoneFontWeight = TRUE;
				}
				else
				{
					UBYTE *namePtr = NULL;

					/* Ignore any line spacing */
					if ((namePtr = (UBYTE *)strchr((char *)name, '/')) != NULL)
						*namePtr = '\0';

					if (GetFontSizeFromSizeString(name, &fontSize))
						bDoneFontSize = TRUE;
				}
				/* Otherwise ignore what ever it is */
			}
			/* Handle font family */
			else
			{
				UBYTE *commaPtr = NULL;
				UBYTE *szFirstFont = NULL;

				/* Set font size */
                bSuccess = (BOOLEAN)(SetUbyteProp(&style->fontSize, (ULONG)fontSize, bImportant, 0) || bSuccess);

				commaPtr = (UBYTE *)strchr((char *)szValue, (int)',');
				if (commaPtr)
				{
					szFirstFont = BROWSER_malloc((size_t)(commaPtr-szValue+1));
					if (szFirstFont)
					{
						strncpy((char *)szFirstFont, (char *)szValue, (size_t)(commaPtr-szValue));
						szFirstFont[commaPtr-szValue] = '\0';

                        bSuccess = (BOOLEAN)(SetStringProp(&style->fontFamily, szFirstFont, bImportant, 0) || bSuccess);

						BROWSER_free(szFirstFont);
						szFirstFont = NULL;
					}
					else
					{
						Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"ProcessFontPropValue: szFirstFont");
					}
				}
				else
				{
                    bSuccess = (BOOLEAN)(SetStringProp(&style->fontFamily, szValue, bImportant, 0) || bSuccess);
				}
				bFinished = TRUE;
			}
		}
		while (!bFinished);
	}

	return bSuccess;
}


/*****************************************************************************
*
* Function Name : GetFontSizeFromSizeString
* Description   : Determines the font size from a font-size property string
*
* Parameters    : UBYTE *, UBYTE *
* Changes       :
* Returns       : BOOLEAN
*
*****************************************************************************/
static BOOLEAN GetFontSizeFromSizeString(UBYTE *string, UBYTE *fontSize)
{
	BOOLEAN bSuccess = FALSE;

	if (!strcmp((char *)string, "SMALL"))
	{
		*fontSize = HTML_FONT_SIZE_3;
		bSuccess = TRUE;
	}
	else if (!strcmp((char *)string, "MEDIUM"))
	{
		*fontSize = HTML_FONT_SIZE_4;
		bSuccess = TRUE;
	}
	else if (!strcmp((char *)string, "LARGE"))
	{
		*fontSize = HTML_FONT_SIZE_5;
		bSuccess = TRUE;
	}
	else if (!strcmp((char *)string, "X-SMALL"))
	{
		*fontSize = HTML_FONT_SIZE_2;
		bSuccess = TRUE;
	}
	else if (!strcmp((char *)string, "X-LARGE"))
	{
		*fontSize = HTML_FONT_SIZE_6;
		bSuccess = TRUE;
	}
	else if (!strcmp((char *)string, "XX-SMALL"))
	{
		*fontSize = HTML_FONT_SIZE_1;
		bSuccess = TRUE;
	}
	else if (!strcmp((char *)string, "XX-LARGE"))
	{
		*fontSize = HTML_FONT_SIZE_7;
		bSuccess = TRUE;
	}
	else if (isdigit(*string))
	{
		UBYTE *tmpString = NULL;

		/* Point size */
		tmpString = (UBYTE *)strstr((char *)string, "PT");
		if (tmpString && *(tmpString+2) == '\0')
		{
			*fontSize = (UBYTE)atoi((char *)string);
		}
		/* Font size 1 - 7 */
		else
		{
			*fontSize = GetPointSizeFromFontSize((UBYTE)atoi((char *)string));
		}
		bSuccess = TRUE;
	}
	return bSuccess;
}


/*****************************************************************************
*
* Function Name : CascadeStyle
* Description   : Cascades two styles; the second style is assumed to have
*                 a higher weighting unless bUseDefCounts is set to deal with
*                 styles with equal weights
*
* Parameters    : CSS_STYLE **, CSS_STYLE *, BOOLEAN
* Changes       :
* Returns       :
*
*****************************************************************************/
static void CascadeStyle(CSS_STYLE *targetStyle, CSS_STYLE *otherStyle, BOOLEAN bUseDefCount)
{
	/* Must have two styles to cascade */
	if (targetStyle && otherStyle)
	{
		/* Text colour */
		if (otherStyle->color)
		{
			CascadeUbyteProp(&targetStyle->color, otherStyle->color, bUseDefCount);
		}

		/* Background colour */
		if (otherStyle->bgColor)
		{
			CascadeUbyteProp(&targetStyle->bgColor, otherStyle->bgColor, bUseDefCount);
		}

		/* Font family */
		if (otherStyle->fontFamily)
		{
			CascadeStringProp(&targetStyle->fontFamily, otherStyle->fontFamily, bUseDefCount);
		}

		/* Font size */
		if (otherStyle->fontSize)
		{
			CascadeUbyteProp(&targetStyle->fontSize, otherStyle->fontSize, bUseDefCount);
		}

		/* Font style */
		if (otherStyle->fontStyle)
		{
			CascadeUbyteProp(&targetStyle->fontStyle, otherStyle->fontStyle, bUseDefCount);
		}

		/* Font weight */
		if (otherStyle->fontWeight)
		{
			CascadeUbyteProp(&targetStyle->fontWeight, otherStyle->fontWeight, bUseDefCount);
		}

		/* Text align */
		if (otherStyle->textAlign)
		{
			CascadeAlignProp(&targetStyle->textAlign, otherStyle->textAlign, bUseDefCount);
		}
	}
}


/*****************************************************************************
*
* Function Name : CascadeUbyteProp
* Description   : Cascades two style byte properties
*
* Parameters    : CSS_UBYTE_PROP **, CSS_UBYTE_PROP *, BOOLEAN
* Changes       :
* Returns       :
*
*****************************************************************************/
static void CascadeUbyteProp(CSS_UBYTE_PROP **property1, CSS_UBYTE_PROP *property2,
					  BOOLEAN bUseDefCount)
{
	if (property2)
	{
		if (*property1)
		{
			/* Property2 will overwrite property1 */
			if (DoCascade(property2, *property1, PT_UBYTE, bUseDefCount))
			{
				SetUbyteProp(property1, property2->value, property2->bImportant,
					property2->defCount);
			}
		}
		else
		{
			*property1 = BROWSER_malloc(sizeof(CSS_UBYTE_PROP));

			if (*property1)
			{
				SetUbyteProp(property1, property2->value, property2->bImportant,
					property2->defCount);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"CascadeUbyteProp: *property1");
			}
		}
	}
}


/*****************************************************************************
*
* Function Name : CascadeStringProp
* Description   : Cascades two style string properties
*
* Parameters    : CSS_STRING_PROP **, CSS_STRING_PROP *, BOOLEAN
* Changes       :
* Returns       :
*
*****************************************************************************/
static void CascadeStringProp(CSS_STRING_PROP **property1, CSS_STRING_PROP *property2,
					   BOOLEAN bUseDefCount)
{
	if (property2)
	{
		if (*property1)
		{
			/* Property2 will overwrite property1 */
			if (DoCascade(property2, *property1, PT_STRING, bUseDefCount))
			{
				/* Free any existing target value */
				if ((*property1)->szValue)
					BROWSER_free((*property1)->szValue);

				SetStringProp(property1, property2->szValue, property2->bImportant,
					property2->defCount);
			}
		}
		else
		{
			*property1 = BROWSER_malloc(sizeof(CSS_STRING_PROP));

			if (*property1)
			{
				SetStringProp(property1, property2->szValue, property2->bImportant,
					property2->defCount);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"CascadeStringProp: *property1");
			}
		}
	}
}


/*****************************************************************************
*
* Function Name : CascadeAlignProp
* Description   : Cascades two style alignment properties
*
* Parameters    : CSS_ALIGN_PROP **, CSS_ALIGN_PROP *, BOOLEAN
* Changes       :
* Returns       :
*
*****************************************************************************/
static void CascadeAlignProp(CSS_ALIGN_PROP **property1, CSS_ALIGN_PROP *property2, BOOLEAN bUseDefCount)
{
	if (property2)
	{
		if (*property1)
		{
			/* Property2 will overwrite property1 */
			if (DoCascade(property2, *property1, PT_ALIGNMENT, bUseDefCount))
			{
				SetAlignProp(property1, property2->value, property2->bImportant,
					property2->defCount);
			}
		}
		else
		{
			*property1 = BROWSER_malloc(sizeof(CSS_ALIGN_PROP));

			if (*property1)
			{
				SetAlignProp(property1, property2->value, property2->bImportant,
					property2->defCount);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"CascadeAlignProp: *property1");
			}
		}
	}
}


/*****************************************************************************
*
* Function Name : DoCascade
* Description   : Determines whether property1 should cascade over property2
*
* Parameters    : void *, void *, PROPERTY_TYPE, BOOLEAN
* Changes       :
* Returns       : BOOLEAN
*
*****************************************************************************/
static BOOLEAN DoCascade(void *property1, void *property2, PROPERTY_TYPE type,
						 BOOLEAN bUseDefCount)
{
	BOOLEAN bDoCascade = FALSE;

	if (property1 && property2)
	{
		BOOLEAN bImportant1 = FALSE, bImportant2 = FALSE;
		USHORT defCount1 = 0, defCount2 = 0;

		switch(type)
		{
			case PT_UBYTE:

				bImportant1 = ((CSS_UBYTE_PROP *)property1)->bImportant;
				bImportant2 = ((CSS_UBYTE_PROP *)property2)->bImportant;
				if (bUseDefCount)
				{
					defCount1 = ((CSS_UBYTE_PROP *)property1)->defCount;
					defCount2 = ((CSS_UBYTE_PROP *)property2)->defCount;
				}
				break;

			case PT_STRING:

				bImportant1 = ((CSS_STRING_PROP *)property1)->bImportant;
				bImportant2 = ((CSS_STRING_PROP *)property2)->bImportant;
				if (bUseDefCount)
				{
					defCount1 = ((CSS_STRING_PROP *)property1)->defCount;
					defCount2 = ((CSS_STRING_PROP *)property2)->defCount;
				}
				break;

			case PT_ALIGNMENT:

				bImportant1 = ((CSS_ALIGN_PROP *)property1)->bImportant;
				bImportant2 = ((CSS_ALIGN_PROP *)property2)->bImportant;
				if (bUseDefCount)
				{
					defCount1 = ((CSS_ALIGN_PROP *)property1)->defCount;
					defCount2 = ((CSS_ALIGN_PROP *)property2)->defCount;
				}
				break;
		}

		/* Use definition count for properties with same weight */
		if (bUseDefCount)
		{
			if ((bImportant1 && !bImportant2) ||
			    ((!bImportant2 || (bImportant1 && bImportant2)) &&
				  defCount1>defCount2))
			{
				bDoCascade = TRUE;
			}
		}
		/* Assume property2 has higher weighting */
		else
		{
			if ((bImportant1 && !bImportant2) ||
			    (!bImportant2 || (bImportant1 && bImportant2)))
			{
				bDoCascade = TRUE;
			}
		}
	}
	return bDoCascade;
}


/*****************************************************************************
*
* Function Name : GetStyleSettings
* Description   : Converts a CSS style into seperate style settings
*
* Parameters    : CSS_STYLE *, UBYTE *, UBYTE *, UBYTE **, UBYTE *, UBYTE *,
*                 HORIZONTAL_ALIGNMENT *
* Changes       :
* Returns       :
*
*****************************************************************************/
static void GetStyleSettings(CSS_STYLE *style, ULONG *textColour, ULONG *bgColour,
							 UBYTE **szFontFaceName, UBYTE *pointSize, UBYTE *fontStyle,
							 HORIZONTAL_ALIGNMENT *alignment)
{
	if (style)
	{
		if (style->color)
		{
			*textColour = style->color->value;
		}
		if (style->bgColor)
		{
			*bgColour = style->bgColor->value;
		}
		if (style->fontFamily)
		{
			*szFontFaceName = BROWSER_malloc(strlen((char *)style->fontFamily->szValue)+1);

			if (*szFontFaceName)
			{
				strcpy((char *)*szFontFaceName, (char *)style->fontFamily->szValue);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"GetStyleSettings: *szFontFaceName");
			}
		}
		if (style->fontSize)
		{
			*pointSize = (UBYTE)style->fontSize->value;
		}
		if (style->fontStyle)
		{
			/* Set italic */
			if (style->fontStyle->value == FONT_STYLE_ITALIC)
			{
				*fontStyle |= FONT_STYLE_ITALIC;
			}
			/* Normal */
			else
			{
				/* Unset italic */
				if (*fontStyle & FONT_STYLE_ITALIC)
					*fontStyle ^= FONT_STYLE_ITALIC;
			}
		}
		if (style->fontWeight)
		{
			/* Set bold */
			if (style->fontWeight->value == FONT_STYLE_BOLD)
			{
				*fontStyle |= FONT_STYLE_BOLD;
			}
			/* Normal */
			else
			{
				/* Unset bold */
				if (*fontStyle & FONT_STYLE_BOLD)
					*fontStyle ^= FONT_STYLE_BOLD;
			}
		}
		if (style->textAlign)
		{
            *alignment = style->textAlign->value;
		}
	}
}


/*****************************************************************************
*
* Function Name : LookupCssStyle
* Description   : Finds all CSS styles relevant to a particular HTML tag
*                 class name pair and cascades them into a single style which
*                 is returned.  Class names must be upper case.
*
* Parameters    : HTML_TAG, UBYTE *
* Changes       :
* Returns       : CSS_STYLE *
*
*****************************************************************************/
static CSS_STYLE *LookupCssStyle(HTML_TAG htmlTag, UBYTE *szClassNames)
{
	CSS_STYLE *genClassStyle = NULL, *tagClassStyle = NULL, *style = NULL;
	CSS_CASCADE_LIST *stylesList = NULL, *tmpStylesList = NULL;
#ifdef CONTEXTUAL_STYLES_SUPPORTED
	USHORT tagCount, classCount;
	CSS_CONTEXT_STYLE_LIST *contextList = NULL;
#endif

	/* Get styles specific to HTML tag */
	if (f_HtmlTagCssStyleIndex[htmlTag])
	{
		/* HTML tag generic style i.e. 1 HTML tag, 0 class names */
		if (f_HtmlTagCssStyleIndex[htmlTag]->genericStyle)
		{
			AddStyleToCascade(&stylesList, f_HtmlTagCssStyleIndex[htmlTag]->genericStyle, 1, 0);
		}

#ifdef CONTEXTUAL_STYLES_SUPPORTED
		/* HTML tag contextual styles i.e. x HTML tags, y class names */
		if (f_HtmlTagCssStyleIndex[htmlTag]->contextStyles)
		{
			contextList = f_HtmlTagCssStyleIndex[htmlTag]->contextStyles;

			do
			{
				if (MatchStyleContext(contextList->context))
				{
					GetClassTagCounts(contextList->context, &classCount, &tagCount);
					AddStyleToCascade(&stylesList, contextList->style, tagCount, classCount);
				}
				contextList = contextList->next;
			}
			while (contextList);
		}
#endif /* CONTEXTUAL_STYLES_SUPPORTED */
	}

	/* Get any class styles - we need class names as well as either class styles
	   specific to this HTML tag or generic class styles */
	if (szClassNames && ((f_HtmlTagCssStyleIndex[htmlTag] && f_HtmlTagCssStyleIndex[htmlTag]->classStyles) ||
		f_GenCssClassStylesTree))
	{
		UBYTE *startPtr = NULL;
		UBYTE *endPtr = szClassNames;
		UBYTE *szNextClass = NULL;
		ULONG size = 0;

		/* While there may still be class names to extract */
		do
		{
			/* Eat any leading white space */
			while (IS_WHITE_SPACE(*endPtr))
			{
				endPtr++;
			}

			/* Jump out if there are no more characters left */
			if (*endPtr == '\0')
			{
				break;
			}
			startPtr = endPtr;

			/* Move end pointer to end of current keyword */
			do
			{
				endPtr++;
			}
			while (!IS_WHITE_SPACE(*endPtr) && *endPtr != '\0');

			size = (ULONG)(endPtr - startPtr);
            szNextClass = BROWSER_malloc((size_t)size + 1);

			/* Enough memory to extract class name */
			if (szNextClass)
			{
                strncpy((char *)szNextClass, (char *)startPtr, (size_t) size);
				szNextClass[size] = '\0';

				/* Must have generic class style data */
				if (f_GenCssClassStylesTree)
				{
					genClassStyle = GetClassStyle(f_GenCssClassStylesTree, szNextClass);

					if (genClassStyle)
					{
						AddStyleToCascade(&stylesList, genClassStyle, 0, 1);
					}
				}

				/* Must have class style data specific to this HTML tag */
				if (f_HtmlTagCssStyleIndex[htmlTag] && f_HtmlTagCssStyleIndex[htmlTag]->classStyles)
				{
					tagClassStyle = GetClassStyle(f_HtmlTagCssStyleIndex[htmlTag]->classStyles, szNextClass);

					if (tagClassStyle)
					{
						AddStyleToCascade(&stylesList, tagClassStyle, 1, 1);
					}
				}

				BROWSER_free(szNextClass);
			}
			/* Out of memory */
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"LookupCssStyle: szNextClass");
			}
		}
		while (*endPtr != '\0');
	}

#ifdef CONTEXTUAL_STYLES_SUPPORTED
	/* Generic contextual styles i.e. x HTML tags, y class names */
	if (f_GenCssContextStylesList)
	{
		contextList = f_GenCssContextStylesList;

		do
		{
			if (MatchStyleContext(contextList->context))
			{
				GetClassTagCounts(contextList->context, &classCount, &tagCount);
				AddStyleToCascade(&stylesList, contextList->style, tagCount, classCount);
			}
			contextList = contextList->next;
		}
		while (contextList);
	}
#endif /* CONTEXTUAL_STYLES_SUPPORTED */

	/* We have styles to cascade */
	if (stylesList)
	{
		/* Sort styles by their weight */
		SortByWeight(&stylesList);

		/* Cascade styles */
		style = CascadeStylesList(stylesList);

		/* Free styles list */
		do
		{
			tmpStylesList = stylesList;
			stylesList = stylesList->next;
			BROWSER_free(tmpStylesList);
		}
		while (stylesList);
	}

	return style;
}


/*****************************************************************************
*
* Function Name : MatchStyleContext
* Description   : Determines whether a given context (i.e. list of HTML tag
*                 class names) is valid for the current HTML style stack
*
* Parameters    : HTML_TAG_CLASS_LIST *
* Changes       :
* Returns       : BOOLEAN
*
*****************************************************************************/
static BOOLEAN MatchStyleContext(HTML_TAG_CLASS_LIST *context)
{
	int i;
	BOOLEAN bMatch = FALSE;

	if (context)
	{
		for (i = ts_level; i > 0; i--)
		{
			/* HTML tag */
			if (context->htmlTag != INVALID_HTML_TAG)
			{
				if (context->htmlTag == ts_stack[i].htmlTag)
				{
					/* and class name */
					if (context->szClassName)
					{
						if (ts_stack[i].szClassName &&
							!strcmp((char *)context->szClassName,
								(char *)ts_stack[i].szClassName))
						{
							context = context->next;
						}
					}
					/* Just HTML tag */
					else
					{
						context = context->next;
					}
				}
			}
			/* Just class name */
			else if (context->szClassName)
			{
				if (ts_stack[i].szClassName &&
					!strcmp((char *)context->szClassName,
						(char *)ts_stack[i].szClassName))
				{
					context = context->next;
				}
			}

			if (!context)
			{
				bMatch = TRUE;
				break;
			}
		}
	}

	return bMatch;
}


/*****************************************************************************
*
* Function Name : GetClassTagCounts
* Description   : Counts the number of classes and HTML tags that are present
*                 within a particular context i.e. HTML tag class list
*
* Parameters    : HTML_TAG_CLASS_LIST *, USHORT *, USHORT *
* Changes       :
* Returns       :
*
*****************************************************************************/
static void GetClassTagCounts(HTML_TAG_CLASS_LIST *context, USHORT *numOfClasses,
					   USHORT *numOfTags)
{
	USHORT classCount = 0, tagCount = 0;

	while (context)
	{
		if (context->htmlTag != INVALID_HTML_TAG)
		{
			tagCount++;
		}

		if (context->szClassName)
		{
			classCount++;
		}

		context = context->next;
	}

	*numOfClasses = classCount;
	*numOfTags = tagCount;
}


/*****************************************************************************
*
* Function Name : AddStyleToCascade
* Description   : Adds a style to a style cascade list; the number of HTML
*                 tags and class names in the style selector must be provided
*                 so that the style can be weighted
*
* Parameters    : CSS_STYLE *, USHORT, USHORT
* Changes       :
* Returns       : CSS_CASCADE_LIST *
*
*****************************************************************************/
static void AddStyleToCascade(CSS_CASCADE_LIST **list, CSS_STYLE *style, USHORT tagCount,
							  USHORT classCount)
{
	CSS_CASCADE_LIST *newList = NULL;

	if (style)
	{
		newList = BROWSER_malloc(sizeof(CSS_CASCADE_LIST));

		if (newList)
		{
			newList->style = style;
			newList->classCount = classCount;
			newList->htmlTagCount = tagCount;
			newList->next = *list;

			*list = newList;
		}
		else
		{
			Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"AddStyleToCascade: newList");
		}
	}
}


/*****************************************************************************
*
* Function Name : SortByWeight
* Description   : Sorts the cascading order of styles in a cascade list by
*                 looking at their weighting
*
* Parameters    : CSS_CASCADE_LIST **
* Changes       :
* Returns       :
*
*****************************************************************************/
static void SortByWeight(CSS_CASCADE_LIST **stylesList)
{
	BOOLEAN bInOrder = FALSE;
	CSS_CASCADE_LIST *last = NULL, *style1 = NULL, *style2 = NULL;

	if (*stylesList)
	{
		while (!bInOrder)
		{
			bInOrder = TRUE;
			last = NULL;
			style2 = *stylesList;

			while (style2->next)
			{
				style1 = style2;
				style2 = style2->next;

				/* Style 1 more specific than style 2 */
				if (style1->classCount > style2->classCount ||
					(style1->classCount == style2->classCount &&
					 style1->htmlTagCount > style2->htmlTagCount))
				{
					bInOrder = FALSE;

					/* Swap styles */
					if (last)
					{
						last->next = style2;
					}
					else
					{
						*stylesList = style2;
					}
					style1->next = style2->next;
					style2->next = style1;
				}
				last = style1;
			}
		}
	}
}


/*****************************************************************************
*
* Function Name : CascadeStylesList
* Description   : Cascades styles in a style cascade list
*
* Parameters    : CSS_CASCADE_LIST *
* Changes       :
* Returns       : CSS_STYLE *
*
*****************************************************************************/
static CSS_STYLE *CascadeStylesList(CSS_CASCADE_LIST *stylesList)
{
	CSS_STYLE *style = NULL;
	CSS_STYLE *tmpStyle = NULL;
	CSS_CASCADE_LIST *tmpList = NULL;

	if (stylesList)
	{
		style = BROWSER_malloc(sizeof(CSS_STYLE));

		if (style)
		{
			InitStyle(style);

			do
			{
				/* Weighting of next style is identical */
				if (stylesList->next &&
					stylesList->classCount == stylesList->next->classCount &&
					stylesList->htmlTagCount == stylesList->next->htmlTagCount)
				{
					/* Take a copy of the current style */
					tmpStyle = CopyStyle(stylesList->style);

					if (tmpStyle)
					{
						tmpList = stylesList->next;

						do
						{
							/* Cascade equally weighted styles with copy */
							CascadeStyle(tmpStyle, tmpList->style, TRUE);

							tmpList = tmpList->next;
						}
						while (tmpList &&
							   stylesList->classCount == tmpList->classCount &&
							   stylesList->htmlTagCount == tmpList->htmlTagCount);

						/* Now cascade resulting style with main style as normal */
						CascadeStyle(style, tmpStyle, FALSE);

						/* Free temporary copy */
						FreeStyle(tmpStyle);
						tmpStyle = NULL;

						stylesList = tmpList;
						continue;
					}
				}
				else
				{
					CascadeStyle(style, stylesList->style, FALSE);
				}

				stylesList = stylesList->next;
			}
			while (stylesList);
		}
		else
		{
			Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"CascadeStylesList: style");
		}
	}

	return style;
}


#ifdef CONTEXTUAL_STYLES_SUPPORTED
/*****************************************************************************
*
* Function Name : FreeContextStyles
* Description   : Frees memory allocated to a CSS contextual style list
*
* Parameters    : CSS_CONTEXT_STYLE_LIST *
* Changes       :
* Returns       :
*
*****************************************************************************/
static void FreeContextStyles(CSS_CONTEXT_STYLE_LIST *styleList)
{
	CSS_CONTEXT_STYLE_LIST *next = NULL;

	while ( styleList != NULL ) {

		next = styleList;
		styleList = styleList->next;

		FreeStyle( next->style );
		FreeTagClassList( next->context );

		BROWSER_free(next);
	}
}


/*****************************************************************************
*
* Function Name : AddContextStyle
* Description   : Inserts a contextual style into a contextual style list in
*                 order of context complexity i.e. the simplest context first
*                 (fewest number of HTML tag class elements)
*
* Parameters    : CSS_CONTEXT_STYLE_LIST **, HTML_TAG_CLASS_LIST *,
*                 CSS_STYLE *
* Changes       :
* Returns       :
*
*****************************************************************************/
static void AddContextStyle(CSS_CONTEXT_STYLE_LIST **list, HTML_TAG_CLASS_LIST *context,
					 CSS_STYLE *style)
{
	CSS_CONTEXT_STYLE_LIST *newList, *tmpListPtr;
	BOOLEAN bCascadeStyle = FALSE;

	if (context && style)
	{
		if (*list)
		{
			tmpListPtr = *list;

			do
			{
				/* Cascade with existing contextual style */
				if (MatchTagClassLists(tmpListPtr->context, context))
				{
					CascadeStyle(tmpListPtr->style, style, FALSE);
					bCascadeStyle = TRUE;
					break;
				}

				tmpListPtr = tmpListPtr->next;
			}
			while (tmpListPtr);
		}

		/* Create new contextual style entry */
		if (!bCascadeStyle)
		{
			newList = BROWSER_malloc(sizeof(CSS_CONTEXT_STYLE_LIST));

			if (newList)
			{
				newList->style = CopyStyle(style);
				newList->context = CopyTagClassList(context);
				newList->next = *list;

				*list = newList;
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"AddContextStyle: newList");
			}
		}
	}
}
#endif /* CONTEXTUAL_STYLES_SUPPORTED */
#endif /* CSS_SUPPORTED */

