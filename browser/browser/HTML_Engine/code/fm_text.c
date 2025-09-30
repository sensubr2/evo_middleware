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
*  Task/Module Name    :  Forms Handler
*  File Name           :  fm_text.c
*  Author              :
*  Originated          :  Ben Ross
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.107.1.0  $$Author:   sujayb  $$Date:   Feb 09 2007 10:24:14  $
*
******************************************************************************/

/* JamesW, 23/5/01
   NOTE : A design review has occured on textareas that changes their operation.
   RCH left,right,up & down used to navigate the cursor within the textarea. The
   new navigation scheme uses the cursor keys to navigate between active obj's on
   the page, except left which will delete the character to the left of the cursor.

   If a full keyboard is used, then the cursor keys on this keyboard will navigate
   within the textarea. The RCH style cursor keys on the keyboard (if present) will
   behave in an identical manner to the keys on the RCH

   Until the HDI&API have been implemented for full keyboard support, the code to
   navigate within the textarea has been removed with the use of
   #ifdef FULL_KEYBOARD_SUPPORT blocks. */

/* Note this file actually handles password and text and text area form items */

#include "brow_cfg.h"

#ifdef FORMS_INCLUDED

#include <string.h> /* for memset,memcpy */

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"
#include "apievent.h"

#include "apiofs.h"

#include "apigui.h"
#include "apigui32.h"

#ifdef FULL_KEYBOARD_SUPPORT
#include "apikeybd.h"
#endif

#include "api_ieng.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"

#include "jsapi.h"

#include "brow_lib.h"

#ifdef FULL_KEYBOARD_SUPPORT
#include "inputdev.h"
#endif

#include "frame.h"
#include "browser.h"
#include "contobj.h"
#include "actobj.h"
#include "htmltag.h"
#include "events.h"
#include "form.h"
#include "eventhdl.h"
#include "css.h"
#include "table.h"
#include "fontman.h"
#include "htmltext.h"
#include "htmlpars.h"
#include "charset.h"

/* CONSTANTS */
#define DEFAULT_COLUMNS                 (20)
#define DEFAULT_ROWS                    (4)

#define MAX_LINES                       (100)

/* The width to use for the cursor */
#define DEFAULT_CURSOR_WIDTH            (8)

/* Bits in the flags field of TEXT_INPUT */
#define TEXTINPUT_FLAG_RTL              (0x01)
#define TEXTINPUT_FLAG_READONLY         (0x02)
#define TEXTINPUT_FLAG_UNICODE          (0x04)
#define TEXTINPUT_FLAG_HIGHLIGHTED      (0x08)
#define TEXTINPUT_FLAG_DIRTY            (0x10)

/******************************************************************************
*  Macro Name  : TEXTINPUT_CURRENT_VALUE_BUFFER_SIZE
*  Description : Determines the size of a textarea's current value buffer.
*  Parameters  : pti - Pointer to a TEXT_INPUT structure with the max_len
*                      member set accordingly
*  Returns     : Size of current value buffer in bytes
******************************************************************************/
#define TEXTINPUT_CURRENT_VALUE_BUFFER_SIZE(pti)    (isUnicode(pti) ? (pti->max_len * 2) + 3 : pti->max_len + 1)

/* Text direction values */
static const UBYTE TEXTINPUT_DIR_RTL_TEXT[] = {"rtl\0"};
static const UBYTE TEXTINPUT_DIR_LTR_TEXT[] = {"ltr\0"};


/* TYPE DEFINITIONS */
typedef struct _text_input {
    UBYTE       *name;
    UBYTE       *current_value;         /* Internal representation of the current value (e.g. ANSI, UCS-2) */
    UBYTE       *initial_value;         /* Internal representation of the initial value (e.g. ANSI, UCS-2) */
    UBYTE       *external_value;        /* The 'user friendly' version of the current value (e.g. ANSI, UTF-8) */
    FONT_FORMAT_TRUECOLOUR* pff;                   /* The font used to render the text */
    FORM_TAG    form;
    TAG         obj_tag;
    FORM_TYPE   type;
    USHORT      max_len;
    USHORT      current_char_y;         /* current line number */
    USHORT      line_starts[MAX_LINES]; /* The (byte) offset in the string of the beginning of each displayed line (0 based) */
    USHORT      border;                 /* Width (pixels) of border. NOTE, this border is merely a
                                           place for the highlight to go when object gets focus. */
    USHORT      rows;                   /* Number of rows this input object created with */
    USHORT      star_width;             /* Width of the '*' for password fields */
    USHORT      text_height;
    USHORT      external_value_length;  /* Length (in chars) of the external representation buffer (if any) */

    USHORT      cursor_width;           /* Pixel width of any cursor used in this control. If the control is readonly or disabled, there is no cursor width */
    UBYTE       flags;                  /* flags is a bitfield as follows :
                                           bit      purpose
                                           0        text is RTL
                                           1        text field is readonly
                                           2        text is unicode
                                           3        text field has highlight
                                           4        text field is dirty - redraw whole contents */
} TEXT_INPUT;

#ifdef FULL_KEYBOARD_SUPPORT
typedef enum {
    TAD_UP,
    TAD_DOWN,
    TAD_LEFT,
    TAD_RIGHT
} TEXT_AREA_DIRECTION;
#endif /*FULL_KEYBOARD_SUPPORT*/

typedef enum {
    TACO_DRAW,
    TACO_DELETE
} TEXT_AREA_CURSOR_OPERATION;

/* FUNCTION PROTOTYPES */
static void CreateField(UBYTE *name, UBYTE *value, USHORT columns, USHORT rows, USHORT max_len, USHORT pixelWidth, FORM_TYPE type, UBYTE fieldFlags, JAVASCRIPT_CAPTURED_EVENTS *javascriptCapturedEvents);
static void HighlightFormText(TAG obj_tag);
static void DehighlightFormText(TAG obj_tag);
static void DeleteFormText(TAG obj_tag);
static STATUS EventHdlFormText(TAG obj_tag, ULONG event, ULONG eventMask, void *payload);
static STATUS FormTextHandler( CONTROL_TAG control_data, FORM_MESSAGE msg, USHORT msg_qualifier, void *msg_data);

static BOOLEAN GetDigitFromEvent( ULONG event, UBYTE *digit );

static const ACTOBJ_METHODS form_text_methods = { HighlightFormText, DehighlightFormText, DeleteFormText, EventHdlFormText };
static STATUS TextAreaDrawAllText(TEXT_INPUT *pti);
static STATUS TextAreaDrawCurrentLine(TEXT_INPUT *pti);
static STATUS TextAreaBackspace(TEXT_INPUT *pti);
static STATUS TextAreaInsertChar(TEXT_INPUT *pti, UBYTE character);
static STATUS TextAreaDoCursor(TEXT_INPUT *pti, TEXT_AREA_CURSOR_OPERATION operation);
static STATUS TextAreaGetCurrentLineWidth(TEXT_INPUT *pti, USHORT *width);
static STATUS TextAreaGetLineLen(TEXT_INPUT *pti, USHORT lineNumber, USHORT *len);
static USHORT TextAreaGetLineCount(TEXT_INPUT *pti);
static STATUS TextAreaRefresh(TEXT_INPUT *pti);
static STATUS TextAreaPositionCursorAtEnd(TEXT_INPUT *pti);
static STATUS TextAreaRoomToInsertChar (TEXT_INPUT *pti, UBYTE character,
                                        BOOLEAN *bSpaceAvailable,
                                        BOOLEAN *bInsertionWillCauseWrap);
static STATUS TextAreaSetText(TEXT_INPUT *pti, UBYTE *szText, BOOLEAN bUpdateInitialValue);
static STATUS TextAreaGetLine (TEXT_INPUT *pti, USHORT lineNumber, UBYTE *line_buf, BOOLEAN *bLastLine);
static STATUS TextAreaGetStringLength(TEXT_INPUT *pti, UBYTE *szString, USHORT *length);
static STATUS TextAreaGetStringWidth (TEXT_INPUT *pti, UBYTE *szString, USHORT *width);
static STATUS TextAreaGetUCS2StringLength(UBYTE *ucs2String, USHORT *length);
static STATUS TextAreaGenerateExternalValue(TEXT_INPUT *pti);
#ifdef FULL_KEYBOARD_SUPPORT
static STATUS TextAreaNavigate (TEXT_INPUT *pti, TEXT_AREA_DIRECTION direction);
#endif /* FULL_KEYBOARD_SUPPORT */
static STATUS TextAreaAllocateCurrentValueBuffer(TEXT_INPUT *pti);
static USHORT getAsciiCharacterWidth(FONT_FORMAT_TRUECOLOUR*pff, UBYTE ascii);
static USHORT getAverageCharacterWidth(FONT_FORMAT_TRUECOLOUR*pff);
static USHORT getSmallestCharacterWidth(FONT_FORMAT_TRUECOLOUR*pff);
static void setRtl(TEXT_INPUT *pti, BOOLEAN value);
static void setReadonly(TEXT_INPUT *pti, BOOLEAN value);
static void setUnicode(TEXT_INPUT *pti, BOOLEAN value);
static void setHighlighted(TEXT_INPUT *pti, BOOLEAN value);
static void setDirty(TEXT_INPUT *pti, BOOLEAN value);
static BOOLEAN isRtl(TEXT_INPUT *pti);
static BOOLEAN isReadonly(TEXT_INPUT *pti);
static BOOLEAN isUnicode(TEXT_INPUT *pti);
static BOOLEAN isHighlighted(TEXT_INPUT *pti);
static BOOLEAN isDirty(TEXT_INPUT *pti);
static STATUS TextAreaRenderPasswordText(TEXT_INPUT *pti, UBYTE *buffer, USHORT buffer_length, TAG area_tag, USHORT stringarea_width, USHORT stringarea_x_offset, USHORT stringarea_y_offset);
static STATUS TextAreaGetPasswordDisplayString(TEXT_INPUT *pti, UBYTE *buffer, USHORT buffer_length, USHORT stringarea_width, USHORT *string_length);
static STATUS TextAreaRenderString(TEXT_INPUT *pti, UBYTE *text, TAG area_tag, USHORT textarea_width, USHORT stringarea_x_offset, USHORT stringarea_y_offset);
static STATUS TextAreaCalculateLineStarts(TEXT_INPUT *pti, UBYTE *szTextString);
static STATUS TextAreaRemoveNewLines(TEXT_INPUT *pti, UBYTE *input_text, UBYTE *output_buffer, USHORT output_buffer_size);

/* GLOBAL VARIABLES */
static UBYTE *contents_before_editing = NULL;

static TEXT_INPUT *fCurrentTextArea = NULL;


/** Get width of an ascii character for a given font. Returns 0xFFFF if the character didn't exist
    or some other error stopped us from getting charwidth. */
static USHORT getAsciiCharacterWidth( FONT_FORMAT_TRUECOLOUR *pff, UBYTE ascii )
{
    UBYTE   lineBuffer[5];
    USHORT  rc = 0;

    if (pff->core_font->char_set == CHARSET_UNICODE)
    {
        lineBuffer[0] = CHARSET_UNICODE;
        lineBuffer[1] = '\0';        /* code page */
        lineBuffer[2] = ascii;
        lineBuffer[3] = '\0';
        lineBuffer[4] = '\0';
    } else if (pff->core_font->char_set != CHARSET_ANSI)
    {
        lineBuffer[0] = pff->core_font->char_set;
        lineBuffer[1] = ascii;
        lineBuffer[2] = '\0';
    } else {
        /* simple ANSI case */
        lineBuffer[0] = ascii;
        lineBuffer[1] = '\0';
    }

    if ( APIStringFontWidthTruecolour(lineBuffer, pff, &rc) != OK )
    {
        /* urrrgh. This is bad. Originally, we used to say if we can't get the charwidth of 'n' for
           an average char we would guess at 75% of pointsize.
           As far as I can see, this can only fail, if we're calling this on a font which doesn't
           contain the character we requested. Return error code for now and deal with it later. */
        rc = 0xFFFF;
    }
    return rc;
}

/**
 * Get the "average" width of a character. We'll get the width of the 'n' character if
 * possible - should that fail, assume 75% of pointsize.
 */
static USHORT getAverageCharacterWidth( FONT_FORMAT_TRUECOLOUR*pff )
{
    USHORT rc = 0;

    if ( pff != NULL )
    {
        rc = getAsciiCharacterWidth( pff, (UBYTE)'n' );
        if ( rc == 0xFFFF )
        {
            rc = ( pff->point_size * 75 ) / 100;
        }
    }
    return rc;
}

/**
 * Get the smallest character width for the given font.
 */
static USHORT getSmallestCharacterWidth( FONT_FORMAT_TRUECOLOUR *pff )
{
    USHORT rc = getAsciiCharacterWidth( pff, (UBYTE)'.' );
    if ( rc == 0xFFFF )
    {
        /* no period in charset, I guess we could assume the smallest character is 2 pixels */
        rc = 2;
    }
    return rc;
}

/* Helper functions to manipulate the flags field of a TEXT_INPUT structure */
static void setRtl(TEXT_INPUT *pti, BOOLEAN value)
{
    if (value)
    {
        pti->flags |= TEXTINPUT_FLAG_RTL;
    }
    else
    {
        pti->flags &= ~TEXTINPUT_FLAG_RTL;
    }
}

static void setReadonly(TEXT_INPUT *pti, BOOLEAN value)
{
    if (value)
    {
        pti->flags |= TEXTINPUT_FLAG_READONLY;
    }
    else
    {
        pti->flags &= ~TEXTINPUT_FLAG_READONLY;
    }
}

static void setUnicode(TEXT_INPUT *pti, BOOLEAN value)
{
    if (value)
    {
        pti->flags |= TEXTINPUT_FLAG_UNICODE;
    }
    else
    {
        pti->flags &= ~TEXTINPUT_FLAG_UNICODE;
    }
}

static void setHighlighted(TEXT_INPUT *pti, BOOLEAN value)
{
    if (value)
    {
        pti->flags |= TEXTINPUT_FLAG_HIGHLIGHTED;
    }
    else
    {
        pti->flags &= ~TEXTINPUT_FLAG_HIGHLIGHTED;
    }
}

static void setDirty(TEXT_INPUT *pti, BOOLEAN value)
{
    if (value)
    {
        pti->flags |= TEXTINPUT_FLAG_DIRTY;
    }
    else
    {
        pti->flags &= ~TEXTINPUT_FLAG_DIRTY;
    }
}

static BOOLEAN isRtl(TEXT_INPUT *pti)
{
    return (BOOLEAN)(pti->flags & TEXTINPUT_FLAG_RTL);
}

static BOOLEAN isReadonly(TEXT_INPUT *pti)
{
    return (BOOLEAN)(pti->flags & TEXTINPUT_FLAG_READONLY);
}

static BOOLEAN isUnicode(TEXT_INPUT *pti)
{
    return (BOOLEAN)(pti->flags & TEXTINPUT_FLAG_UNICODE);
}

static BOOLEAN isHighlighted(TEXT_INPUT *pti)
{
    return (BOOLEAN)(pti->flags & TEXTINPUT_FLAG_HIGHLIGHTED);
}

static BOOLEAN isDirty(TEXT_INPUT *pti)
{
    return (BOOLEAN)(pti->flags & TEXTINPUT_FLAG_DIRTY);
}

/*******************************************************************************
*
*  Function Name : TextAreaAllocateCurrentValueBuffer
*  Description   : Allocate the pti->current_value field and clear buffer
*
*  Parameters    :
*
*  Returns       : OK, ERROR
*
******************************************************************************/
static STATUS TextAreaAllocateCurrentValueBuffer(TEXT_INPUT *pti)
{
    STATUS status = ERROR;
    if (pti != NULL)
    {
        /* allocate the current value... pti->max_len is num of chars, NOT bytes! */
        pti->current_value = BROWSER_malloc(TEXTINPUT_CURRENT_VALUE_BUFFER_SIZE(pti));

        if (pti->current_value != NULL)
        {
            /* initialise current_value to zero so that it is NULL terminated correctly */
            memset (pti->current_value, 0, TEXTINPUT_CURRENT_VALUE_BUFFER_SIZE(pti));
            status = OK;
        }
        else
        {
            /* failed to malloc, so error */
            Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TextAreaAllocateCurrentValueBuffer: pti->current_value");
        }
    }
    return status;
}

/*******************************************************************************
*
*  Function Name : TextAreaGetUCS2StringLength
*  Description   : Calculate the number of CHARACTERS in a given raw UCS2 string
*                  with no DVB prefix
*
*  Parameters    :
*
*  Returns       : OK, ERROR
*
******************************************************************************/
static STATUS TextAreaGetUCS2StringLength(UBYTE *ucs2String, USHORT *length)
{
    STATUS ret = OK;
    UBYTE *src_ptr = ucs2String;
    if ((ucs2String != NULL) && (length != NULL))
    {
        *length = 0;
        while ((src_ptr[0] != '\0') || (src_ptr[1] != '\0'))
        {
            (*length)++;
            src_ptr += 2;
        }
    }
    else
    {
        ret = ERROR;
    }
    return ret;
}

/*******************************************************************************
*
*  Function Name : TextAreaGetStringLength
*  Description   : Calculate the number of CHARACTERS in a given string. Exclude any
*                  NULL terminators, DVB prefix bytes, etc. from the count.
*                  The supplied string may or may not have the correct DVB prefix byte.
*
*  Parameters    :
*
*  Returns       : OK, ERROR
*
******************************************************************************/
STATUS TextAreaGetStringLength(TEXT_INPUT *pti, UBYTE *szString, USHORT *length)
{
    STATUS  ret = OK;
    UBYTE   charset;
    UBYTE   *line_buf=NULL;
    USHORT  buf_size=0;

    if ((szString != NULL) && (length != NULL) && (pti != NULL))
    {
        *length = 0;
        charset = GetCurrentCharset();
        if ((charset == CHARSET_UNICODE) && (szString[0] != CHARSET_UNICODE))
        {
            /* This is not a DVB prefixed string and wer'e in UNICODE mode. Assume that
               this is in fact a raw UCS-2 string */
            ret = TextAreaGetUCS2StringLength(szString, length);
        }
        else if (charset != CHARSET_ANSI)
        {
            switch (szString[0])
            {
                case CHARSET_ANSI:
                    /* Have been supplied a string with a DVB ANSI prefix byte */
                    APIStrLen(szString,length);
                    /* The returned length will include the DVB prefix and the NULL terminator */
                    if (*length >= 2)
                    {
                        *length-=2;
                    }
                    /* Special case handling : could get passed an empty string, which would be picked
                       up as an ANSI string. Deal with this case here */
                    else if (*length == 1)
                    {
                        *length = 0;
                    }
                    break;
                case CHARSET_UNICODE:
                    /* Have been supplied a string with a DVB UNICODE prefix byte */
                    APIStrLen (szString,length);
                    /* The returned length will include the DVB prefix and the NULL terminators */
                    if (*length>=3)
                    {
                        (*length)-=3;
                    }
                    *length /= 2;    /* need to return num of chars, not bytes */
                    break;
                case CHARSET_CYRILLIC:
                case CHARSET_ARABIC:
                case CHARSET_GREEK:
                case CHARSET_HEBREW:
                case CHARSET_LATIN5:
                case CHARSET_8859:
                case CHARSET_GB2312:
                case CHARSET_REVERSED_HEBREW:
                    /* Have been supplied a string with a DVB prefix byte */
                    APIStrLen (szString,length);
                    /* The returned length will include the DVB prefix and the NULL terminator */
                    if (*length>=2)
                    {
                        (*length)-=2;
                    }
                    break;
                default:
                    /* Have been supplied a string WITHOUT a DVB prefix byte */
                    /* Prefix the string with the current charset in order to let APIStrLen() do its thing correctly */
                    buf_size = (USHORT)((pti->max_len*2)+3);  /* allow for UNICODE string with DVB prefix and 2 NULL terminators */
                    line_buf = BROWSER_malloc (buf_size); /* allocate (probably) far more than we need to be safe... */
                    if (line_buf != NULL)
                    {
                        memset (line_buf,0,(buf_size));
                        line_buf[0] = charset;

                       /* memcpy (&line_buf[1],szString,(buf_size-1)); CQ:168994 */
                        APIStrnCpy(&line_buf[1],(const UBYTE *)szString,(buf_size-1));

                        APIStrLen(line_buf,length);
                        if (charset == CHARSET_UNICODE)
                        {
                            if (*length>=3)
                            {
                                (*length)-=3;   /* DVB prefix + 2 NULL terminators */
                            }
                        }
                        else
                        {
                            if (*length>=2)
                            {
                                (*length)-=2;   /* DVB prefix + 1 NULL terminator */
                            }
                        }
                        BROWSER_free (line_buf);
                    }
                    else
                    {
                        Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TextAreaGetStringLength: line_buf");
                        ret = ERROR;
                    }
                    break;
            } /* switch DVB prefix */
        }
        else
        {
            /* current charset is ANSI */
            APIStrLen (szString,length);
            if (*length != 0)
            {
                (*length)--;
            }
        }
    }
    else
    {
        /* passed a NULL parameter */
        ret = ERROR;
    }
    return ret;
}

/*******************************************************************************
*
*  Function Name : CreateTextField
*  Description   : This function creates a text input from the given data
*
*  Parameters    : frame      - frame in which field to be created
*                  ip_name    - text input name
*                  ip_value   - text input initial value
*                  ip_size    - Size of the displayed field
*                  ip_max_len - maximum number of characters that the field
*                               can hold
*                  pixelWidth - Pixel width of field. If set this will prevent
*                               the field from being sized according to the
*                               ip_size argument.
*                  fieldFlags - Field flags. The following flags are supported:
*                               FF_FLAG_DISABLED, FF_FLAG_READONLY
*  Returns       : STATUS
*
******************************************************************************/
STATUS CreateTextField(UBYTE *ip_name, UBYTE *ip_value, USHORT ip_size, USHORT ip_max_len, USHORT pixelWidth, UBYTE fieldFlags, JAVASCRIPT_CAPTURED_EVENTS *javascriptCapturedEvents)
{
    CreateField(ip_name, ip_value, ip_size, 1, ip_max_len, pixelWidth, FT_TEXT, fieldFlags, javascriptCapturedEvents);
    return OK;
}

/*******************************************************************************
*
*  Function Name : CreatePasswordField
*  Description   : This function creates a password input from the given data
*
*  Parameters    : ip_name    - password input name
*                  ip_value   - password input initial value
*                  ip_size    - Size of the displayed field
*                  ip_max_len - maximum number of characters that the field
*                               can hold
*                  fieldFlags - Field flags. The following flags are supported:
*                               FF_FLAG_DISABLED, FF_FLAG_READONLY
*  Returns       : STATUS
*
******************************************************************************/
STATUS CreatePasswordField(UBYTE *ip_name, UBYTE *ip_value, USHORT ip_size, USHORT ip_max_len, UBYTE fieldFlags, JAVASCRIPT_CAPTURED_EVENTS *javascriptCapturedEvents)
{
    CreateField(ip_name, ip_value, ip_size, 1, ip_max_len, 0, FT_PASSWORD, fieldFlags, javascriptCapturedEvents);
    return OK;
}

/*******************************************************************************
*
*  Function Name : CreateTextArea
*  Description   : This function creates a text area from the given data
*
*  Parameters    : ta_name    - text area name
*                  ta_rows    - Number of rows in the text area
*                  ta_columns - Number of columns
*                  fieldFlags - Field flags. The following flags are supported:
*                               FF_FLAG_DISABLED, FF_FLAG_READONLY
*
*  Returns       : STATUS
*
******************************************************************************/
STATUS CreateTextArea(UBYTE *ta_name, USHORT ta_rows, USHORT ta_columns, UBYTE fieldFlags, JAVASCRIPT_CAPTURED_EVENTS *javascriptCapturedEvents)
{
    /* Create text field - max_len=0xFFFF to indicate that max_len not specified (max_len=0 means no chars allowed) */
    CreateField(ta_name, NULL, ta_columns, ta_rows, 0xFFFF, 0, FT_TEXTAREA, fieldFlags, javascriptCapturedEvents );
    return OK;
}

/*******************************************************************************
*
*  Function Name : EndTextArea
*  Description   : This function is called at the end of the text area
*
*  Parameters    : None
*  Returns       : STATUS
*
******************************************************************************/
STATUS EndTextArea( void )
{
    fCurrentTextArea = NULL;
    return OK;
}

/*******************************************************************************
*
*  Function Name : CreateField
*  Description   : Generic creation function
*
*  Parameters    : name       - control name
*                  value      - initial value can be NULL
*                  columns    - Number of columns in display field can be 0
*                  rows       - Number of rows in display field can be 0
*                  max_len    - maximum number of characters that the field
*                               can hold. can be 0. use 0xFFFF to indicate not specified.
*                  pixelWidth - Pixel width of field.
*                  type       - control type
*                  fieldFlags - Field flags. The following fields are supported:
*                               FF_FLAG_DISABLED, FF_FLAG_READONLY
*                  javascriptCapturedEvents - pointer to captured events for this object
*  Returns       : Nothing
*
******************************************************************************/

static void CreateField(UBYTE *name, UBYTE *value, USHORT columns, USHORT rows, USHORT max_len, USHORT pixelWidth, FORM_TYPE type, UBYTE fieldFlags, JAVASCRIPT_CAPTURED_EVENTS *javascriptCapturedEvents)
{
    OSDOBJGENERIC_TRUECOLOUR_C ta_obj = { OSDOBJ_TYPE_GENERIC_TRUECOLOUR };
    OSDOBJFORMAT_TRUECOLOUR *normal_format;
    TEXT_INPUT  *pti = NULL;
    FRAME       *frame;
    ACTOBJ      *actobj;
    BOOLEAN     bCreatedField = FALSE;
    STATUS      status;

    if ( GetCurrentForm() != NULL )
    {
        MessageToForm( GetCurrentForm(), FM_FRAME, 0, &frame );

        pti = (TEXT_INPUT *)BROWSER_malloc(sizeof(TEXT_INPUT));
        if (pti != NULL)
        {
            pti->flags = 0;
            /* Default to dirty text field so that all text is drawn */
            setDirty (pti, TRUE);
            pti->initial_value = NULL;
            pti->current_value = NULL;
            pti->external_value = NULL;
            pti->external_value_length = 0;
            memset (pti->line_starts, 0, sizeof (pti->line_starts));
            pti->current_char_y = 0;
            normal_format = GetCurrentObjectFormat();
            pti->pff = GetCurrentFontFormat();

            if (normal_format && pti->pff && pti->pff->core_font)
            {
                pti->text_height = (USHORT)CalculateFontLineSpacing(pti->pff);
                setRtl(pti, GetCurrentRTLText());
                setReadonly(pti, FF_FLAG_SET(fieldFlags, FF_FLAG_READONLY));
                setUnicode(pti, FALSE);

                if (FF_FLAG_SET(fieldFlags, FF_FLAG_READONLY) ||
                    FF_FLAG_SET(fieldFlags, FF_FLAG_DISABLED))
                {
                    pti->cursor_width = 0;
                }
                else
                {
                    pti->cursor_width = DEFAULT_CURSOR_WIDTH;
                }

                /* Default rows as necessary */
                if ( rows == 0 )
                {
                    rows    = DEFAULT_ROWS;
                }

                /* Get the width of the '*' char for password fields - create buffer in format
                   appropriate for the character set used to render this form widget */
                pti->star_width = getAsciiCharacterWidth( pti->pff, (UBYTE)'*' );

                /* W3C specifies that the visible width of the TEXTAREA object
                is columns * "average character width" */

                pti->rows = rows;

                if (pixelWidth != 0)
                {
                    ta_obj.width = pixelWidth;
                }
                else
                {
                    USHORT width = 0;

                    if (type == FT_PASSWORD)
                    {
                        width = pti->star_width;
                    }
                    else
                    {
                        width = getAverageCharacterWidth( pti->pff );
                    }

                    if ( columns == 0 )
                    {
                        /*
                           For single line TEXT fields only.

                           If we specified an initial value, but no SIZE attribute, we will
                           make the necessary modifications to ensure that the initial value
                           will visibly fit into the control.
                        */

                        if ( ( value == NULL ) || ( type != FT_TEXT ) )
                        {
                            ta_obj.width = width * DEFAULT_COLUMNS;
                        } else {
                            /* single line text with initial value */
                            USHORT lineWidth = 0;

                            if ( APIStringFontWidthTruecolour (value, pti->pff, &lineWidth) == OK )
                            {
                                ta_obj.width = lineWidth;
                            } else {
                                /* Failed to get width of string - just use original default behaviour */
                                ta_obj.width = width * DEFAULT_COLUMNS;
                            }
                        }
                    } else {
                        /* Columns set (SIZE attribute) */
                        ta_obj.width = width * columns;
                    }
                }

                /* "Columns", is invalid from here */

                /* if max_len wasn't specified, calculate it as the number of smallest font characters
                   we *could* fit in the area width */

                if ( max_len == 0xFFFF )
                {
                    pti->max_len = ta_obj.width / getSmallestCharacterWidth( pti->pff ) * rows;
                } else {
                    pti->max_len = max_len;
                }

                if (normal_format->border_width < DEFAULT_BORDER_WIDTH)
                {
                    pti->border = DEFAULT_BORDER_WIDTH;
                }
                else
                {
                    pti->border = normal_format->border_width;
                }
                /* Add the width of a border to the textarea width, to allow for the object to be highlighted */
                ta_obj.width += (USHORT)(pti->border*2);
                /* Add the width of the cursor too, to allow for that to be displayed */
                ta_obj.width += pti->cursor_width;
                if (ta_obj.width > frame->rect.width)
                {
                    /* If the textarea object is too wide for the page, scale it to fit the page */
                    ta_obj.width = frame->rect.width;
                }
                ta_obj.height = (USHORT)(pti->text_height * rows);
                ta_obj.format = normal_format;

                pti->type = type;
                pti->form = GetCurrentForm( );

                pti->obj_tag = AddObject(&ta_obj, 0, IA_TEXT, TT_TEXTAREA, 0);

                if( pti->obj_tag != NULL )
                {
                    pti->name = StringToDynamicMemory( name );

                    if (GetCurrentCharset() == CHARSET_UNICODE)
                    {
                        setUnicode(pti, TRUE);
                    }

                    if ( type != FT_TEXTAREA )
                    {
                        /* CQ2655 This is a single line text field. Range check so that no more text than the size
                           of the text field can be displayed (until horizontal scrolling is supported). */
                        /* Ensure that the text will fit into the text field */
                        if ((value != NULL) && (*value != '\0'))
                        {
                            /* Deal with any HTML character references */
                            status = ProcessHTMLString(value);

                            if (status == OK)
                            {
                                TextAreaSetText(pti, value, TRUE);
                            }
                        }
                    }

                    actobj = AddActobj( pti->obj_tag, pti, &form_text_methods,
                        (UBYTE)(!FF_FLAG_SET(fieldFlags, FF_FLAG_DISABLED) ? 0 : AOFLAG_DISABLED), FALSE, FALSE);
                    FormRegisterControl( (CONTROL_TAG)pti, FormTextHandler, actobj, javascriptCapturedEvents );

                    /* Flag that we have successfully created the text field */
                    bCreatedField = TRUE;
                }
                else
                {
#ifdef REPORT_WARNINGS
                    Browser_ReportWarning("Failed to create Form field - font problem\n");
#endif
                    BROWSER_free(pti);
                    pti = NULL;
                }
            }
            else
            {
#ifdef REPORT_WARNINGS
                Browser_ReportWarning("Failed to create Form field - probably a size failure\n");
#endif
                BROWSER_free(pti);
                pti = NULL;
            }
        }
        else
        {
            Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"CreateField: pti");
        }
    }

    /* CQ 3870 - Set the current text field appropriately.  This must
                 be set to NULL if we have failed to create the field.*/
    fCurrentTextArea = bCreatedField ? pti : NULL;
}

/*******************************************************************************
*
*  Function Name : HighlightFormText
*  Description   : This function is called by the active object manager when
*                  the control recieves focus
*
*  Parameters    : data - pointer to data identifying the checkbox
*  Returns       : Nothing
*
******************************************************************************/
static void HighlightFormText(void *data)
{
    TEXT_INPUT *pti = data;

    if (pti != NULL)
    {
        if( pti->obj_tag != NULL )
        {
            HighlightOSDObject(pti->obj_tag);
            SetActiveForm( pti->form );
            if (contents_before_editing==NULL)
            {
                contents_before_editing = StringToDynamicMemory( pti->current_value );
            }
            /* Fire Javascript onFocus event */
            JavascriptEventHandler( EV_BROWSER_ONFOCUS, NULL);

            /* CQ2691 */
            if (!isReadonly(pti))
            {
                TextAreaPositionCursorAtEnd(pti);
            }
            setHighlighted(pti, TRUE);
        } /* pti->obj_tag != NULL */
    } /* if (pti != NULL) */
}

/*******************************************************************************
*
*  Function Name : DehighlightFormText
*  Description   : This function is called by the active object manager when
*                  the control looses focus
*
*  Parameters    : data - pointer to data identifying the checkbox
*  Returns       : Nothing
*
******************************************************************************/
static void DehighlightFormText(void *data)
{
    TEXT_INPUT *pti = data;
    BOOLEAN bMatch = FALSE;

    if (pti != NULL)
    {
        if( pti->obj_tag != NULL )
        {
            DehighlightOSDObject(pti->obj_tag);

            SetActiveForm( NULL );
            /* CQ2743 : only check if we actually have text to compare. */
            if ((contents_before_editing != NULL) && (pti->current_value != NULL))
            {
                /* CQ17478 WG : Check to see whether the value before editing
                   matches the current value */
                APIStrCmp(contents_before_editing, pti->current_value, &bMatch);

                /* We do it like this because we need to finish handling
                our memory before kicking off any events */
                BROWSER_free( contents_before_editing );
                contents_before_editing = NULL;
            }

            /* If the field contents has changed */
            if (!bMatch)
            {
                /* Fire Javascript onChange event */
                JavascriptEventHandler( EV_BROWSER_ONCHANGE, NULL);
            }
            /* Fire Javascript onBlur event */
            JavascriptEventHandler( EV_BROWSER_ONBLUR, NULL);

            /* CQ2691 */
            if (!isReadonly(pti))
            {
                /* Remove the cursor on de-highlight of the textarea object */
                TextAreaDoCursor (pti, TACO_DELETE);
            }
            setHighlighted(pti, FALSE);
        }
    } /* if (pti != NULL) */
}

/*******************************************************************************
*
*  Function Name : DeleteFormText
*  Description   : This function is called by the active object manager when
*                  the control is being deleted
*
*  Parameters    : data - pointer to data identifying the checkbox
*  Returns       : Nothing
*
******************************************************************************/

static void DeleteFormText(void *data)
{
    TEXT_INPUT *pti = data;
    if (pti != NULL)
    {
        if ( contents_before_editing != NULL )
        {
            BROWSER_free( contents_before_editing );
            contents_before_editing = NULL;
        }

        if ( pti->name )
        {
            BROWSER_free( pti->name );
            pti->name = NULL;
        }
        if ( pti->initial_value )
        {
            BROWSER_free( pti->initial_value );
            pti->initial_value = NULL;
        }
        if ( pti->current_value )
        {
            BROWSER_free( pti->current_value );
            pti->current_value = NULL;
        }
        if (pti->external_value != NULL)
        {
            BROWSER_free (pti->external_value);
            pti->external_value = NULL;
        }
        BROWSER_free( pti );
    }
}

/*******************************************************************************
*
*  Function Name : TextAreaBackspace
*  Description   : Delete previous character
*
*  Parameters    : pti : Pointer to the relevant textarea
*  Returns       : STATUS
*
******************************************************************************/
static STATUS TextAreaBackspace(TEXT_INPUT *pti)
{
    USHORT  length = 0;
    STATUS  status = OK;
    USHORT  lineCountBeforeDeletion;
    USHORT  lineCountAfterDeletion;

    if (pti != NULL)
    {
        if (pti->current_value != NULL)
        {
            status = TextAreaGetStringLength(pti,pti->current_value, &length);
            if (status == OK)
            {
                if (length > 0)
                {
                    /* Delete the old cursor */
                    TextAreaDoCursor (pti, TACO_DELETE);
                    TextAreaCalculateLineStarts(pti, pti->current_value);
                    lineCountBeforeDeletion = TextAreaGetLineCount(pti);
                    /* Delete the char from the string and render the new string */
                    if (isUnicode(pti))
                    {
                        /* length is number of chars, not bytes */
                        pti->current_value[(length*2)-1] = '\0';    /* replace the char with a terminator */
                        pti->current_value[(length*2)-2] = '\0';    /* replace the char with a terminator */
                    }
                    else
                    {
                        pti->current_value[length-1] = '\0';    /* replace the char with a terminator */
                    }
                    TextAreaCalculateLineStarts(pti, pti->current_value);
                    lineCountAfterDeletion = TextAreaGetLineCount(pti);
                    if ((lineCountBeforeDeletion != lineCountAfterDeletion) || (pti->current_char_y == 0))
                    {
                        status = TextAreaDrawAllText(pti);
                    }
                    else
                    {
                        status = TextAreaDrawCurrentLine(pti);
                    }
                    status = TextAreaPositionCursorAtEnd(pti);
                }
                else
                {
                    /* Length == 0, therefore cannot delete characters, defer handling to default handler */
                    status = STATUS_DEFER_DEFAULT;
                }
            }
            else
            {
                /* failed to get string length */
                status = ERROR;
            }
        }
        else
        {
            /* no current value, so can't delete previous character! */
            status = STATUS_DEFER_DEFAULT;
        }
    } /* if (pti != NULL) */
    else
    {
        /* passed NULL pti */
        status = ERROR;
    }
    return status;
}

/*******************************************************************************
*
*  Function Name : TextAreaRoomToInsertChar
*  Description   : TODO : description
*
*
*  Parameters    : IN  : pti              : Pointer to the relevant textarea
*                  IN  : character        : character to insert
*                  OUT : space_available  : TRUE if space to insert the specified character
*  Returns       : OK, ERROR
*
******************************************************************************/
static STATUS TextAreaRoomToInsertChar (TEXT_INPUT *pti, UBYTE character,
                                        BOOLEAN *bSpaceAvailable,
                                        BOOLEAN *bInsertionWillCauseWrap)
{
    STATUS  ret;
    STATUS  status;
    USHORT  cur_line_width;
    USHORT  total_length;
    USHORT  char_width;
    USHORT  obj_height;
    USHORT  obj_width;
    UBYTE   charset;
    UBYTE   line_buf[5];

    *bSpaceAvailable = FALSE;
    *bInsertionWillCauseWrap = FALSE;
    if (pti != NULL)
    {
        if (pti->current_value != NULL)
        {
            status = APIGetOSDObjectSize(pti->obj_tag, &obj_height, &obj_width);
            if (status == OK)
            {
                status = TextAreaGetStringLength(pti,pti->current_value,&total_length);
                if (status == OK)
                {
                    status = TextAreaGetCurrentLineWidth (pti, &cur_line_width);
                    if (status == OK)
                    {
                        obj_width -= (USHORT)(pti->border*2);
                        charset = GetCurrentCharset();
                        if (pti->type == FT_PASSWORD)
                        {
                            char_width = pti->star_width;
                            status = OK;
                        }
                        else
                        {
                            if (charset == CHARSET_ANSI)
                            {
                                line_buf[0] = character;
                                line_buf[1] = '\0';
                            }
                            else
                            {
                                if (isUnicode(pti))
                                {
                                    line_buf[0] = CHARSET_UNICODE;
                                    line_buf[1] = '\0';
                                    line_buf[2] = character;
                                    line_buf[3] = '\0';
                                    line_buf[4] = '\0';
                                }
                                else
                                {
                                    line_buf[0] = charset;
                                    line_buf[1] = character;
                                    line_buf[2] = '\0';
                                }
                            }
                            status = APIStringFontWidthTruecolour (line_buf, pti->pff, &char_width);
                        }
                        if (status == OK)
                        {
                            /* need to make sure that space for one more char in the string
                               AND the NULL terminator. Also do a check if we are on the last (or only) line that
                               there is space for the character and the cursor */
                            /* st240401 - cq2235 */
                            if (total_length < pti->max_len)
                            {
                                if ( (pti->current_char_y == (pti->rows - 1))
                                    && ((cur_line_width + char_width + pti->cursor_width) <= obj_width)
                                   )
                                {
                                    /* on the last (or only) line and there is sufficient space available */
                                    *bSpaceAvailable = TRUE;
                                }
                                else if (pti->current_char_y < (pti->rows - 1))
                                {
                                    /* more lines available within the field */
                                    *bSpaceAvailable = TRUE;
                                    if ((cur_line_width + char_width + pti->cursor_width) > obj_width)
                                    {
                                        *bInsertionWillCauseWrap = TRUE;
                                    }
                                }
                            }
                            ret = OK;
                        }
                        else
                        {
                            /* failed to get char width */
                            ret = ERROR;
                        }
                    }
                    else
                    {
                        /* failed to get line width */
                        ret = ERROR;
                    }
                }
                else
                {
                    /* failed to get string length */
                    ret = ERROR;
                }
            }
            else
            {
                /* failed to get object size */
                ret = ERROR;
            }
        }
        else
        {
            /* no current value */
            ret = ERROR;
        }
    }
    else
    {
        /* passed NULL pti */
        ret = ERROR;
    }
    return ret;
}

/*******************************************************************************
*
*  Function Name : TextAreaInsertChar
*  Description   : Add the given character to the end of the text input buffer.
*                  NOTE : Does not currently handle addition of 16 bit characters.
*
*
*  Parameters    : pti       : Pointer to the relevant textarea
*                  character : character to insert
*  Returns       : STATUS
*
******************************************************************************/
static STATUS TextAreaInsertChar(TEXT_INPUT *pti, UBYTE character)
{
    USHORT  total_length = 0;
    BOOLEAN room_to_insert;
    BOOLEAN bWillWrap;
    STATUS  status;

    if (pti != NULL)
    {
        if (pti->current_value != NULL)
        {
            status = TextAreaGetStringLength(pti,pti->current_value, &total_length);
        }
        else
        {
            /* Attempting to insert char into textarea with no current value string.
               Must create a default value string here */
            status = TextAreaAllocateCurrentValueBuffer(pti);
        }
        if (status == OK)
        {
            status = TextAreaRoomToInsertChar(pti, character, &room_to_insert, &bWillWrap);
            if ((status == OK) && room_to_insert)
            {
                /* delete the old cursor */
                status = TextAreaDoCursor (pti, TACO_DELETE);
                if (status == OK)
                {
                    /* Add the character at the end of the string */
                    if (isUnicode(pti))
                    {
                        /* For unicode total length is number of chars, not bytes */
                        pti->current_value[(total_length*2)] = '\0';
                        pti->current_value[(total_length*2)+1] = character;
                        pti->current_value[(total_length*2)+2] = '\0';
                        pti->current_value[(total_length*2)+3] = '\0';
                    }
                    else
                    {
                        pti->current_value[total_length] = character;
                        pti->current_value[total_length+1] = '\0';
                    }
                    /* display the updated string */
                    if (bWillWrap)
                    {
                        status = TextAreaDrawAllText (pti);
                    }
                    else
                    {
                        status = TextAreaDrawCurrentLine (pti);
                    }
                    if (status != OK)
                    {
                        /* failed to draw the text */
                        status = ERROR;
                    }
                    /* redraw the cursor */
                    TextAreaPositionCursorAtEnd(pti);
                }
                else
                {
                    /* failed to delete old cursor */
                    status = ERROR;
                }
            }
            else
            {
                /* no space left in the string. This is OK */
                status = OK;
            }
        }
        else
        {
            /* failed to get length of current value (or create new string on emptry TEXTAREA) */
            status = ERROR;
        }
    }
    else
    {
        /* passed NULL pti */
        status = ERROR;
    }
    return status;
}

/*******************************************************************************
*
*  Function Name : TextAreaGetLineLen
*  Description   : TODO : description
*
*
*  Parameters    : pti : IN : Pointer to the relevant textarea
*                  len : OUT : The length of the current line, in chars
*  Returns       : STATUS
*
******************************************************************************/
static STATUS TextAreaGetLineLen(TEXT_INPUT *pti, USHORT lineNumber, USHORT *len)
{
    STATUS  status;
    static UBYTE   line_buf[(MAX_CHARS_LINE * 2)+2]; /* to allow for unicode string */

    if (pti != NULL)
    {
        if (pti->current_value != NULL)
        {
            memset (line_buf, 0, sizeof(line_buf));
            status = TextAreaGetLine (pti, lineNumber, line_buf, NULL);
            if (status == OK)
            {
                status = TextAreaGetStringLength(pti,line_buf, len);
            }
            else
            {
                /* failed to copy current line into line buffer */
                *len = 0;
                status = ERROR;
            }
        }
        else
        {
            /* no current value, so must be 0. Which is OK */
            *len = 0;
            status = OK;
        }
    }
    else
    {
        *len = 0;
        status = ERROR;
    }
    return status;
}

/*******************************************************************************
*
*  Function Name : TextAreaGetLineCount
*  Description   : TODO : description
*
*
*  Parameters    : pti : IN : Pointer to the relevant textarea
*  Returns       : line count
*
******************************************************************************/
static USHORT TextAreaGetLineCount(TEXT_INPUT *pti)
{
    USHORT  line_counter=0;

    if (pti != NULL)
    {
        while (pti->line_starts[line_counter+1] != 0)
        {
            line_counter++;
        }
        /* line_starts gives the start of each line. if line_starts[0], [1] and [2] are set it
           means we have 3 lines. However, the count above will only pick up two lines, so add
           one now. */
        line_counter++;
    }
    else
    {
        /* NULL pti supplied.. */
    }
    return line_counter;
}

/*******************************************************************************
*
*  Function Name : TextAreaGetLine
*  Description   : Extract the specified line of text from the pti current value buffer.
*
*
*  Parameters    : pti        : IN : Pointer to the relevant textarea
*                  lineNumber : IN : line number offset (0 based)
*                  line_buf   : OUT : buffer in which to place line (will be DVB string)
*                  bLastLine  : OUT : is this the last line? (or NULL)
*  Returns       : STATUS
*
******************************************************************************/
static STATUS TextAreaGetLine (TEXT_INPUT *pti, USHORT lineNumber, UBYTE *line_buf, BOOLEAN *bLastLine)
{
    UBYTE  charset;
    STATUS status = OK;
    USHORT length;

    if (bLastLine != NULL)
    {
        *bLastLine = FALSE;
    }
    if (pti != NULL)
    {
        charset = GetCurrentCharset();
        if (pti->line_starts[lineNumber+1] != 0)
        {
            /* There is a line beyond this one, so copy from the beginning of the
               current line upto the beginning of the next */
            /* CQ2656 : must prefix string correctly before calling API string functions */
            length = (USHORT)((pti->line_starts[lineNumber + 1] - pti->line_starts[lineNumber]));

            if (charset == CHARSET_UNICODE)
            {
                if ((pti->current_value[pti->line_starts[lineNumber] + length - 2] == '\0') &&
                    (pti->current_value[pti->line_starts[lineNumber] + length - 1] == ' '))
                {
                    length -= 2;
                }
                /* The contents of the textarea is just raw UCS2 unicode, therefore we cannot
                   use the API string copy routines as the strings will not be DVB prefixed. */
                line_buf[0] = charset;
                memcpy (&line_buf[1], &pti->current_value[pti->line_starts[lineNumber]], length);
                line_buf[length + 1] = '\0';
                line_buf[length + 2] = '\0';
            }
            else
            {
                /* CQ16478 WG : Ensure we ignore any trailing space character */
                if (pti->current_value[pti->line_starts[lineNumber] + length - 1] == ' ')
                {
                    --length;
                }

                if (charset == CHARSET_ANSI)
                {
                    strncpy((char *)line_buf, (char *)&pti->current_value[pti->line_starts[lineNumber]], length);
                    line_buf[length] = '\0';
                }
                else
                {
                    /* A (non-ANSI) DVB charset */
                    line_buf[0] = charset;

                    strncpy((char *)&line_buf[1], (char *)&pti->current_value[pti->line_starts[lineNumber]], length);
                    line_buf[length + 1] = '\0';
                }
            }
        }
        else
        {
            /* st0401 - cq2240 */
            if ((isUnicode(pti) && pti->current_value[0] == '\0' && pti->current_value[1] == '\0') ||
                (!isUnicode(pti) && pti->current_value[0] == '\0'))
            {
                line_buf[0] = '\0';
                line_buf[1] = '\0';
            }
            else
            {
                /* Just determine the width of the current line as this is the last line */
                /* CQ2656 : must prefix string correctly before calling API string functions */
                if (charset == CHARSET_ANSI)
                {
                    APIStrCpy (line_buf, &pti->current_value[pti->line_starts[lineNumber]]);
                }
                else if (charset == CHARSET_UNICODE)
                {
                    /* The contents of the textarea is just raw UCS2 unicode, therefore we cannot
                       use the API string copy routines as the strings will not be prefixed. */
                    status = TextAreaGetStringLength (pti, &pti->current_value[pti->line_starts[lineNumber]], &length);
                    if (status == OK)
                    {
                        line_buf[0] = charset;
                        memcpy (&line_buf[1], &pti->current_value[pti->line_starts[lineNumber]], length*2);
                    }
                    line_buf[(length*2)+1] = '\0';
                    line_buf[(length*2)+2] = '\0';
                }
                else
                {
                    line_buf[0] = charset;
                    APIStrCpy (&line_buf[1], &pti->current_value[pti->line_starts[lineNumber]]);
                }
            }
            if (bLastLine != NULL)
            {
                *bLastLine = TRUE;
            }
        }
    }
    else
    {
        /* NULL pti */
        status = ERROR;
    }
    return status;
}

/*******************************************************************************
*
*  Function Name : TextAreaGetStringWidth
*  Description   : TODO : description
*
*
*  Parameters    : pti        : IN : Pointer to the relevant textarea
*                  szString   : IN : string to get width of (DVB string)
*                  width      : OUT : width of the string (pixels)
*  Returns       : STATUS
*
******************************************************************************/
static STATUS TextAreaGetStringWidth (TEXT_INPUT *pti, UBYTE *szString, USHORT *width)
{
    STATUS  status = OK;
    UBYTE   *ptext = NULL;
    static UBYTE line_buf[(MAX_CHARS_LINE * 2)+2]; /* to allow for unicode string */

    if ((pti != NULL) && (szString != NULL) && (width != NULL))
    {
        ptext = line_buf;
        memset (ptext, 0, sizeof(line_buf));
        APIStrCpy (ptext, szString);
        if (!isUnicode(pti))
        {
            /* Don't do text translation for UNICODE (the UTF-8 to UCS-2 translation
               is done at form creation) */
            Text_TranslateTextBuffer(&ptext, sizeof(line_buf), isRtl(pti));
        }
        APIStringFontWidthTruecolour (ptext, pti->pff, width);
    }
    else
    {
        /* passed a NULL param */
        status = ERROR;
    }
    return status;
}

/*******************************************************************************
*
*  Function Name : TextAreaGetCurrentLineWidth
*  Description   : TODO : description
*
*
*  Parameters    : pti : IN :       Pointer to the relevant textarea
*                  width : OUT :      The width of the current line in pixels
*  Returns       : OK, ERROR
*
******************************************************************************/
static STATUS TextAreaGetCurrentLineWidth(TEXT_INPUT *pti, USHORT *width)
{
    STATUS status = OK;
    static UBYTE  line_buf[(MAX_CHARS_LINE * 2)+2]; /* to allow for unicode string */
    USHORT stringarea_width;
    USHORT line_len;
    USHORT dummy;

    if ((pti != NULL) && (width != NULL))
    {
        if (pti->current_value != NULL)
        {
            memset (line_buf, 0, sizeof(line_buf));
            if ( pti->type == FT_PASSWORD )
            {
                status = APIGetOSDObjectSize(pti->obj_tag, &dummy, &stringarea_width);

                if (status == OK)
                {
                    stringarea_width -= (USHORT)(2 * pti->border);
                    TextAreaGetPasswordDisplayString(pti, line_buf, sizeof(line_buf), stringarea_width, &line_len);
                    *width = (USHORT)(pti->star_width * line_len);
                }
            }
            else
            {
                TextAreaGetLine (pti, pti->current_char_y, line_buf, NULL);
                /* Determine the width of the current line */
                TextAreaGetStringWidth (pti, line_buf, width);
            }
        }
        else
        {
            /* no current value */
            *width = 0;
            status = OK;
        }
    }
    else
    {
        /* passed NULL param */
        status = ERROR;
    }
    return status;
}

/*******************************************************************************
*
*  Function Name : TextAreaDoCursor
*  Description   : TODO : description + support for cursor inplaces other than at EOS??
*
*
*  Parameters    : pti : Pointer to the relevant textarea
*                  operation : Operation to perform - draw or delete
*  Returns       : OK, ERROR
*
******************************************************************************/
static STATUS TextAreaDoCursor(TEXT_INPUT *pti, TEXT_AREA_CURSOR_OPERATION operation)
{
    STATUS          ret = ERROR;
    TAG             area_tag;
    UBYTE           line_buf[4];
    USHORT          char_width;
    FONT_FORMAT_TRUECOLOUR temp_ff;
    STATUS          status;
    USHORT          cursor_pixel_x = 0;
    USHORT          cursor_pixel_y = 0;
    USHORT          cur_line_width;

    if (pti != NULL)
    {
        status = APIGetOSDObjectArea(pti->obj_tag, &area_tag);
        if (status == OK)
        {
            char_width = pti->cursor_width;
            line_buf[0] = ' ';
            line_buf[1] = '\0';

            APIGetOSDObjectPos(pti->obj_tag, &cursor_pixel_x, &cursor_pixel_y);
            if (!isRtl(pti))
            {
                TextAreaGetCurrentLineWidth(pti, &cur_line_width);
                cursor_pixel_x += cur_line_width;
            }
            cursor_pixel_y += (USHORT)(pti->current_char_y*pti->text_height);
            cursor_pixel_x += pti->border;
            cursor_pixel_y += pti->border;

            switch (operation)
            {
                case TACO_DRAW:
                    /* Make a copy of the current font format, then reverse the FG and BG colours */
                    temp_ff = *pti->pff;
                    temp_ff.bg_colour = pti->pff->fg_colour;
                    temp_ff.fg_colour = pti->pff->bg_colour;
                    /* Draw the character at the cursor position using the inverted text colours */
                    status = APIDrawTextFontTrueColour(area_tag,
                        cursor_pixel_x,
                        cursor_pixel_y,
                        char_width,
                        pti->text_height,
                        line_buf,
                        &temp_ff);
                    if (status == OK)
                    {
                        ret = OK;
                    }
                    break;
                case TACO_DELETE:
                    /* Draw the character at the cursor position using the normal text colours */
                    status = APIDrawTextFontTrueColour(area_tag,
                        cursor_pixel_x,
                        cursor_pixel_y,
                        char_width,
                        pti->text_height,
                        line_buf,
                        pti->pff);
                    if (status == OK)
                    {
                        ret = OK;
                    }
                    break;
                default:
                    ret = ERROR;
                    break;
            } /* switch */
        }
        else
        {
            /* failed to get object area */
            ret = ERROR;
        }
    }
    else
    {
        /* passed NULL pti */
        ret = ERROR;
    }
    return ret;
}

/*******************************************************************************
*
*  Function Name : TextAreaPositionCursorAtEnd
*  Description   : Position the cursor at the end of the text
*
*  Parameters    : pti : Pointer to the relevant textarea
*  Returns       : OK, ERROR
*
******************************************************************************/
static STATUS TextAreaPositionCursorAtEnd(TEXT_INPUT *pti)
{
    STATUS  ret = ERROR;
    USHORT last_visible_line_num;

    if (pti != NULL)
    {
        /* Display the cursor on highlight of the textarea object @ the end of the text */
        last_visible_line_num = TextAreaGetLineCount(pti);

        /* CQ13897 WG : Because it is possible to store more text in the field
           than can be displayed we need to check whether the number of lines
           of text exceeds the number of rows in the field. */
        if (last_visible_line_num > pti->rows)
        {
            last_visible_line_num = pti->rows;
        }
        pti->current_char_y = last_visible_line_num - 1;

        ret = TextAreaDoCursor (pti, TACO_DRAW);
    }
    return ret;
}

/*******************************************************************************
*
*  Function Name : TextAreaRefresh
*  Description   : Clean and re-draw the text area/text input field. Called on
*                  FM_RESET and FM_VALUE messages.
*
*  Parameters    : pti : Pointer to the relevant textarea
*  Returns       : OK, ERROR
*
******************************************************************************/
static STATUS TextAreaRefresh(TEXT_INPUT *pti)
{
    STATUS   ret = ERROR;

    if (pti != NULL)
    {
        if (isDirty(pti))
        {
            /* Re-draw all the text  */
            TextAreaDrawAllText(pti);
        }
        else
        {
            TextAreaDrawCurrentLine(pti);
            /* reset the dirty flag */
            setDirty(pti, TRUE);
        }
        /* CQ2691 */
        if (!isReadonly(pti))
        {
            /* CQ6829 : only render cursor if text field has highlight */
            if (isHighlighted(pti))
            {
                TextAreaPositionCursorAtEnd (pti);
            }
        }
        ret = OK;
    }
    else
    {
        /* pased NULL pti */
        ret = ERROR;
    }
    return ret;
}

/*******************************************************************************
*
*  Function Name : EventHdlFormText
*  Description   : This function is called by the active object manager when
*                  the control has recieved an event
*
*  Parameters    : data      - pointer to data identifying the checkbox
*                  event     - event we are recieving
*                  eventMask - The mask for this event type
*                  payload   - Pointer to the event payload
*  Returns       : STATUS
*
******************************************************************************/
static STATUS EventHdlFormText(void *data, ULONG event, ULONG eventMask, void *payload)
{
    TEXT_INPUT *pti = data;
    STATUS status=STATUS_CONTINUE;
    ULONG  translation;
    UBYTE  character;

    /* JCW Oct 2000 - support full keyboard */
    switch (event)
    {
        case EV_IR_KEY_SELECT:
        case EV_FP_KEY_SELECT:

            /* CQ16268 WG : Return status OK to prevent the Browser keypress handler
               from returning STATUS_DEFER_DEFAULT which would cause the event to be
               passed back to the EPG and interactive to be shutdown */
            status = OK;
            break;

        case EV_IR_KEY_ZERO:
        case EV_FP_KEY_ZERO:
        case EV_IR_KEY_ONE:
        case EV_FP_KEY_ONE:
        case EV_IR_KEY_TWO:
        case EV_FP_KEY_TWO:
        case EV_IR_KEY_THREE:
        case EV_FP_KEY_THREE:
        case EV_IR_KEY_FOUR:
        case EV_FP_KEY_FOUR:
        case EV_IR_KEY_FIVE:
        case EV_FP_KEY_FIVE:
        case EV_IR_KEY_SIX:
        case EV_FP_KEY_SIX:
        case EV_IR_KEY_SEVEN:
        case EV_FP_KEY_SEVEN:
        case EV_IR_KEY_EIGHT:
        case EV_FP_KEY_EIGHT:
        case EV_IR_KEY_NINE:
        case EV_FP_KEY_NINE:
            if (pti != NULL)
            {
                /* CQ2691 : can't edit readonly fields! */
                if (!isReadonly(pti))
                {
                    if ( GetDigitFromEvent( event, &character ))
                    {
                        TextAreaInsertChar(pti, character);
                    }
                }
                status = OK;  /* CQ6907 We've handled this in the form so don't send it any further */
            }
            break;

#ifndef FULL_KEYBOARD_SUPPORT
        case EV_IR_KEY_LEFT:
        case EV_FP_KEY_LEFT:
        case EV_IR_KEYBOARD_KEY_BACKSPACE:
        case EV_IR_KEYBOARD_KEY_LEFT:

            if (pti != NULL)
            {
                if (isReadonly(pti))
                {
                    /* CQ2691 : can't edit readonly fields! */
                    status = STATUS_DEFER_DEFAULT;
                }
                else
                {
                    status = TextAreaBackspace(pti);
                }
                if (status == STATUS_DEFER_DEFAULT)
                {
                    status = ActobjDefaultHandler( data, event, eventMask, payload );
                }
            }
            else
            {
                /* Passed a NULL pti, so do default navigation behaviour */
                status = ActobjDefaultHandler( data, event, eventMask, payload );
            }
            break;
#endif /*!FULL_KEYBOARD_SUPPORT*/

#ifdef FULL_KEYBOARD_SUPPORT
        case EV_IR_KEY_LEFT:
        case EV_FP_KEY_LEFT:
            if (pti != NULL
            {
                if (isReadonly(pti))
                {
                    /* CQ2691 : can't edit readonly fields! */
                    status = STATUS_DEFER_DEFAULT;
                }
                else
                {
                    status = TextAreaNavigate (pti, TAD_LEFT);
                }
                if (status == STATUS_DEFER_DEFAULT)
                {
                    status = ActobjDefaultHandler( data, event, eventMask, payload );
                }
            }
            else
            {
                /* Passed a NULL pti, so do default navigation behaviour */
                status = ActobjDefaultHandler( data, event, eventMask, payload );
            }
            break;
        case EV_IR_KEY_RIGHT:
        case EV_FP_KEY_RIGHT:
            if (pti != NULL)
            {
                if (isReadonly(pti))
                {
                    /* CQ2691 : can't edit readonly fields! */
                    status = STATUS_DEFER_DEFAULT;
                }
                else
                {
                    status = TextAreaNavigate (pti, TAD_RIGHT);
                }
                if (status == STATUS_DEFER_DEFAULT)
                {
                    status = ActobjDefaultHandler( data, event, eventMask, payload );
                }
            }
            else
            {
                /* Passed a NULL pti, so do default navigation behaviour */
                status = ActobjDefaultHandler( data, event, eventMask, payload );
            }
            break;
        case EV_IR_KEY_UP:
        case EV_FP_KEY_UP:
            if (pti != NULL)
            {
                if (isReadonly(pti))
                {
                    /* CQ2691 : can't edit readonly fields! */
                    status = STATUS_DEFER_DEFAULT;
                }
                else
                {
                    status = TextAreaNavigate (pti, TAD_UP);
                }
                if (status == STATUS_DEFER_DEFAULT)
                {
                    status = ActobjDefaultHandler( data, event, eventMask, payload );
                }
            }
            else
            {
                /* Passed a NULL pti, so do default navigation behaviour */
                status = ActobjDefaultHandler( data, event, eventMask, payload );
            }
            break;
        case EV_IR_KEY_DOWN:
        case EV_FP_KEY_DOWN:
            if (pti != NULL)
            {
                if (isReadonly(pti))
                {
                    /* CQ2691 : can't edit readonly fields! */
                    status = STATUS_DEFER_DEFAULT;
                }
                else
                {
                    status = TextAreaNavigate (pti, TAD_DOWN);
                }
                if (status == STATUS_DEFER_DEFAULT)
                {
                    status = ActobjDefaultHandler( data, event, eventMask, payload );
                }
            }
            else
            {
                /* Passed a NULL pti, so do default navigation behaviour */
                status = ActobjDefaultHandler( data, event, eventMask, payload );
            }
            break;
#endif /*FULL_KEYBOARD_SUPPORT*/
        default:
            if (((event >= EV_IR_KEYBOARD_KEY_001) && (event <= EV_IR_KEYBOARD_KEY_193))
                || (event == EV_IR_KEYBOARD_KEY_SPACE))
            {
                if (pti != NULL)
                {
                    if (!isReadonly(pti))
                    {
                        status = APPMGRTranslateKeyboardKey(event, &translation);
                        if (translation <= 0xFFFF)
                        {
                            /* Only insert char if valid UNICODE, (< 0xFFFF), i.e. not an
                               action key */
                            if (status == OK)
                            {
                                character = (UBYTE)translation;
                                TextAreaInsertChar(pti, character);
                            }
                        }
                    }
                    status = OK;  /* CQ6907 We've handled this in the form so don't send it any further */
                }
            }
            else
            {
                status = ActobjDefaultHandler( data, event, eventMask, payload );
            }
            break;
    }

    return status;
}

/*******************************************************************************
*
*  Function Name : TextAreaGenerateExternalValue
*  Description   : Fill in the external representation of the specified text area/field.
                   performs UCS2 to UTF8 conversion.
*
*  Parameters    : pti : Pointer to the relevant textarea
*  Returns       : OK, ERROR
*
******************************************************************************/
static STATUS TextAreaGenerateExternalValue(TEXT_INPUT *pti)
{
    STATUS          status = OK;
    USHORT          buf_size = 0;
    BOOLEAN         b_resize_buffer = FALSE;
    status = TextAreaGetStringLength(pti, pti->current_value, &buf_size);
    if (status == OK)
    {
        /* TextAreaGetStringLength() gives num chars, so multiply by 3 to get bytes
           (UTF8 is max 3 bytes per char) */
        buf_size *= 3;
        if (buf_size > pti->external_value_length)
        {
            pti->external_value_length = buf_size;
            b_resize_buffer = TRUE;
        }
        if (pti->external_value != NULL)
        {
            if (b_resize_buffer == TRUE)
            {
                /* If we already have an external representation, then resize it */
                pti->external_value = BROWSER_realloc(pti->external_value, buf_size);
            }
        }
        else
        {
            /* Create a new external representation buffer */
            pti->external_value = BROWSER_malloc(buf_size);
            memset (pti->external_value,0,buf_size);
        }
        if (pti->external_value != NULL)
        {
            status = ConvertUCS2ToUTF8(pti->current_value, pti->external_value, buf_size, isRtl(pti));
        }
        else
        {
            /* failed on alloc or realloc */
            status = ERROR;
        }
    }
    return status;
}

/*******************************************************************************
*
*  Function Name : FormTextHandler
*  Description   : This function is called by the form manager when the
*                  control had recieved an event
*
*  Parameters    : control_data  - pointer to data identifying the control
*                  msg           - enum identifying the message
*                  msg_qualifier - Some extra quantiy for the message
*                                  where required
*                  msg_data      - pointer to message data
*  Returns       : STATUS - OK for sucessful, or ERROR
*
******************************************************************************/
static STATUS FormTextHandler( CONTROL_TAG control_data, FORM_MESSAGE msg, USHORT msg_qualifier, void *msg_data)
{
    ULONG           length = 0;
    TEXT_INPUT      *pti = (TEXT_INPUT *)control_data;
    FORM_POST_DATA  *formData = NULL;
    STATUS          status = OK;
    USHORT          init_length = 0;

    switch( msg )
    {
        case FM_TYPE:
            if ((pti != NULL) && (msg_data != NULL))
            {
                *((FORM_TYPE *)msg_data) = pti->type;
            }
            else
            {
                status = ERROR;
            }
            break;

        case FM_NAME:
            if ((pti != NULL) && (msg_data != NULL))
            {
                *((UBYTE **)msg_data) = pti->name;
            }
            else
            {
                status = ERROR;
            }
            break;

        case FM_VALUE:
            if ((pti != NULL) && (msg_data != NULL))
            {
                if ( msg_qualifier == FALSE )
                {
                    /* get */
                    if (isUnicode(pti))
                    {
                        status = TextAreaGenerateExternalValue(pti);
                        if (status == OK)
                        {
                            *((UBYTE **)msg_data) = pti->external_value;
                        }
                        else
                        {
                            *((UBYTE **)msg_data) = NULL;
                        }
                    }
                    else
                    {
                        /* Not UNICODE, so just set ptr to contents (no need for conversion) */
                        *((UBYTE **)msg_data) = pti->current_value;
                    }
                }
                else
                {
                    /* set */
                    if (pti->current_value == NULL)
                    {
                        /* will get here if trying to set text into a text area that has no text in it currently */
                        status = TextAreaAllocateCurrentValueBuffer(pti);
                    }
                    if (pti->current_value != NULL)
                    {
                        TextAreaSetText(pti, *(UBYTE **)msg_data, FALSE);
                        TextAreaRefresh(pti);
                    }
                }
            }
            else
            {
                status = ERROR;
            }
            break;

        case FM_DEFAULT:
            if ((pti != NULL) && (msg_data != NULL))
            {
                *((UBYTE **)msg_data) = pti->initial_value;
            }
            else
            {
                status = ERROR;
            }
            break;

        case FM_SUBMIT:
            if ((pti != NULL) && (msg_data != NULL))
            {
                /* HTML4 sec 17.13.2 */
                if (pti->name && *(pti->name))
                {
                    formData = (FORM_POST_DATA *)msg_data;

                    if (formData && formData->data)
                    {
                        /* If we're not the first element to fill in data */
                        if (formData->dataPtr != formData->data)
                        {
                            *(formData->dataPtr)++ = '&';
                        }

                        /* Fill in the field name */
                        length = URLEncodeString(pti->name, formData->dataPtr);
                        formData->dataPtr += length;

                        *(formData->dataPtr)++ = '=';

                        /* Fill in the field value */
                        if (isUnicode(pti))
                        {
                            /* Use the external representation of this field which will have been set
                               up in the handling of QUERY_SUBMIT_LENGTH (below) */
                            if (pti->external_value && *(pti->external_value))
                            {
                                length = URLEncodeString(pti->external_value, formData->dataPtr);
                                formData->dataPtr += length;
                            }
                        }
                        else
                        {
                            if (pti->current_value && *(pti->current_value))
                            {
                                length = URLEncodeString(pti->current_value, formData->dataPtr);
                                formData->dataPtr += length;
                            }
                        }
                    }
                    else
                    {
                        status = ERROR;
                    }
                }
                else
                {
                    status = ERROR;
                }
            }
            else
            {
                status = ERROR;
            }
            break;

        case FM_QUERY_SUBMIT_LENGTH:
            if ((pti != NULL) && (msg_data != NULL))
            {
                /* Need a name to submit the value */
                if (pti->name && *(pti->name))
                {
                    length = GetURLEncodedLength(pti->name);

                    /* Include the length of any value */
                    if (isUnicode(pti))
                    {
                        /* Do UCS-2 to UTF-8 coding first */
                        status = TextAreaGenerateExternalValue(pti);
                        if (status == OK)
                        {
                            if (pti->external_value && *(pti->external_value))
                            {
                                length += GetURLEncodedLength(pti->external_value);
                            }
                        }
                    }
                    else
                    {
                        if (pti->current_value && *(pti->current_value))
                        {
                            length += GetURLEncodedLength(pti->current_value);
                        }
                    }

                    /* Will need both & and = if other fields proceed
                    this field, otherwise will just need a = to
                    seperate the field name and value */
                    length += (*((ULONG *)msg_data)) ? 2 : 1;

                    *((ULONG *)msg_data) += length;
                }
            }
            else
            {
                status = ERROR;
            }
            break;

        case FM_RESET:
            if (pti != NULL)
            {
                if (pti->current_value != NULL)
                {
                    pti->current_value[0] = '\0';
                    pti->current_value[1] = '\0';
                    if ( pti->initial_value != NULL)
                    {
                        if (isUnicode(pti))
                        {
                            status = TextAreaGetUCS2StringLength(pti->initial_value, &init_length);
                            if (status == OK)
                            {
                                /* copy raw UCS2 bytes. multiply by 2 because UNICODE */
                                memcpy (pti->current_value, pti->initial_value, (init_length*2)+2);
                            }
                        }
                        else
                        {
                            status = APIStrCpy( pti->current_value, pti->initial_value );
                        }
                    }
                    TextAreaRefresh(pti);
                }
                else
                {
                    status = ERROR;
                }
            }
            else
            {
                status = ERROR;
            }
            break;

        case FM_FOCUS:
            SetActobj( control_data );
            break;

        case FM_BLUR:
            /* CQ10992 WG : Ensure that we blur the active object rather than clearing
               it. Clearing an active object will fail to invoke the onblur event handler
               for the widget if we are currently rendering the page. */
            BlurActObj( control_data );
            break;
        case FM_DISPLAY_INITIAL_VALUE:
            /* CQ2657 : Display the initial value once the textarea / text input has been placed by the
               tables layout engine */
            /* draw the initial text only if the object tag matches or is NULL */
            if (msg_data == NULL || msg_data == pti->obj_tag)
            {
                TextAreaDrawAllText(pti);
            }
            break;
        case FM_DIR:
            /* Set the direction of the text within this text field */
            if ((pti != NULL) && (msg_data != NULL))
            {
                if ( msg_qualifier == FALSE )
                {
                    /* get */
                    if (pti->flags & TEXTINPUT_FLAG_RTL)
                    {
                        *((UBYTE **)msg_data) = (UBYTE *)TEXTINPUT_DIR_RTL_TEXT;
                    }
                    else
                    {
                        *((UBYTE **)msg_data) = (UBYTE *)TEXTINPUT_DIR_LTR_TEXT;
                    }
                }
                else
                {
                    /* set */
                    BOOLEAN bEqual;

                    bEqual = StringsEqualNoCaseMaxLen(*(UBYTE **)msg_data, (UBYTE *)TEXTINPUT_DIR_RTL_TEXT, sizeof(TEXTINPUT_DIR_RTL_TEXT));

                    if (bEqual)
                    {
                        if (!isRtl(pti))
                        {
                            setRtl(pti, TRUE);
                            TextAreaRefresh(pti);
                        }
                    }
                    else
                    {
                        bEqual = StringsEqualNoCaseMaxLen(*(UBYTE **)msg_data, (UBYTE *)TEXTINPUT_DIR_LTR_TEXT, sizeof(TEXTINPUT_DIR_LTR_TEXT));

                        if (bEqual)
                        {
                            if (isRtl(pti))
                            {
                                setRtl(pti, FALSE);
                                TextAreaRefresh(pti);
                            }
                        }
                    }
                }
            }
            else
            {
                status = ERROR;
            }
            break;

        default:
            status = FE_MESSAGE_NOT_HANDLED;
            break;
    }

    return status;
}

/*******************************************************************************
*
*  Function Name : TextAreaCalculateLineStarts
*  Description   : Calculate the offset within the supplied string for each line.
*                  Note that the line offsets are based on the visible representation
*                  of the text. This could be different to the storage format in the
*                  case of Arabic for instance.
*
*  Parameters    : pti          : IN : text widget
*                  szTextString : IN : text to calculate against
*  Returns       : STATUS   (OK for sucessful, or ERROR)
*
******************************************************************************/
static STATUS TextAreaCalculateLineStarts(TEXT_INPUT *pti, UBYTE *szTextString)
{
    STATUS              status = OK;
    USHORT              textarea_width, textarea_height;
    static UBYTE        line_buf[(MAX_CHARS_LINE * 2)+2]; /* to allow for unicode string */
    BOOLEAN             bCharsLeft;
    BROWSER_MODIFY_TEXT_BUFFER_FN PostModifyTextBufferFn = NULL;
    BROWSER_MODIFY_TEXT_BUFFER_FN PreModifyTextBufferFn = NULL;
    UBYTE               *ptext = szTextString;
    UBYTE               *original_ptext;
    USHORT              line_index = 0;
    USHORT              process_len=0;
    UBYTE               charset;
    UBYTE               *preProcessedText = NULL;
    UBYTE               wordwrap_flags;

    charset = GetCurrentCharset();

    memset (pti->line_starts, 0, sizeof (pti->line_starts));

    if (pti->type != FT_PASSWORD)
    {
        APPMGRGetTextModifiers(GetCurrentCharset(), &PreModifyTextBufferFn, &PostModifyTextBufferFn);

        if (pti != NULL)
        {
            status = APIGetOSDObjectSize(pti->obj_tag, &textarea_height, &textarea_width);
            if (status == OK)
            {
                textarea_width -= (USHORT)(pti->border*2);
                textarea_height -= (USHORT)(pti->border*2);
                /* pre-process the text before word wrapping it - but only if not UNICODE as this is
                   already converted. */
                if (!isUnicode(pti))
                {
                    if (PreModifyTextBufferFn)
                    {
                        if (APIStrLen(ptext, &process_len)==OK)
                        {
                            process_len = (USHORT)((process_len * 2) + 2); /* just in case it turns into Unicode... */
                            preProcessedText = BROWSER_malloc(process_len);
                            if (preProcessedText != NULL)
                            {
                                PreModifyTextBufferFn(ptext, preProcessedText, process_len, isRtl(pti));
                                ptext = preProcessedText;
                            }
                            else
                            {
                                Browser_ReportError(ERROR_NO_MEMORY_LEFT,
                                                    (UBYTE*)"TextAreaCalculateLineStarts: preProcessedText");
                            }
                        }
                    }
                }
                original_ptext = ptext; /* Store the ptext ptr before the wordwrap functions modify it */

                /* Start with setting the offset for the start of the second line of text
                   as the offset for the first line will always be zero */
                for (line_index = 1; line_index <= pti->rows; line_index++)
                {
                    /* CQ13960 WG : We are always at the start of a line when wrapping text within a textarea */
                    wordwrap_flags = WORDFIT_FLAG_STARTOFLINE;

                    if (line_index == pti->rows)
                    {
                        wordwrap_flags |= WORDFIT_FLAG_NOWRAP;
                    }

                    memset (line_buf, 0, sizeof(line_buf));

                    /* fits as many words as possible onto this line and update ptext for the next line */
                    /* word fit functions return 0 when all chars used up */
                    /* it is possible to have unicode text without the textarea itself being unicode. this is the
                       case for instance with Arabic where the visual form is in Unicode */
                    if ((original_ptext[0]==DVB_UNICODE_PRE) || isUnicode(pti))
                    {
                        /* CQ2754 : when fitting text, leave room for the cursor too */
                        /* CQ13942 WG : We are always at the start of a line when wrapping text within a textarea */
                        bCharsLeft = BrowserWordFitUnicode(&ptext,
                                                           line_buf,
                                                           (USHORT)(MAX_CHARS_LINE * 2),
                                                           (USHORT)(textarea_width - pti->cursor_width ),
                                                           wordwrap_flags,
                                                           (const FONT_FORMAT_TRUECOLOUR*)pti->pff);
                        if (bCharsLeft)
                        {
                            if (charset == CHARSET_ARABIC)
                            {
                                /* CQ6148 : This is a special case for Arabic text. Whilst the
                                   text is in pti->current_value it is in storage format (8 bit).
                                   What we are calculating here is the offset within this buffer
                                   of the beginning of each line which must relate to the storage
                                   format. However, text translation will cause the 8 bit storage
                                   format to become 16 bit unicode visual format. Therefore we
                                   must divide the ptr difference by 2. */
                                pti->line_starts[line_index] = (USHORT)(ptext - original_ptext)/2;
                            }
                            else
                            {
                                pti->line_starts[line_index] = (USHORT)(ptext - original_ptext);
                            }

                            /* CQ6098/5811 WG : If we have just calculated the start position of the
                               line of text immediately after the last line in the textarea (i.e. the
                               end position of the last line in the textarea) then check for a
                               trailing new line character and update the offset to truncate it */
                            if (line_index == pti->rows)
                            {
                                /* Check for double byte newline character */
                                if ((*(original_ptext + pti->line_starts[line_index] - 2) == 0x00) &&
                                    (*(original_ptext + pti->line_starts[line_index] - 1) == 0x0A))
                                {
                                    pti->line_starts[line_index] -= 2;
                                }
                            }
                        }
                        else
                        {
                            /* No more characters to process */
                            break;
                        }
                    }
                    else
                    {
                        /* CQ2754 : when fitting text, leave room for the cursor too */
                        bCharsLeft = BrowserWordFit(&ptext,
                                                    line_buf,
                                                    (USHORT)(MAX_CHARS_LINE),
                                                    (USHORT)(textarea_width - pti->cursor_width),
                                                    wordwrap_flags,
                                                    (const FONT_FORMAT_TRUECOLOUR*)pti->pff);
                        if (bCharsLeft)
                        {
                            /* CQ6098/5811 WG : If we have just calculated the start position of the
                               line of text immediately after the last line in the textarea (i.e. the
                               end position of the last line in the textarea) then check for a
                               trailing new line character and update the offset to truncate it */
                            pti->line_starts[line_index] = (USHORT)(ptext - original_ptext);
                            if (line_index == pti->rows)
                            {
                                if (*(original_ptext + pti->line_starts[line_index] - 1) == 0x0A)
                                {
                                    --pti->line_starts[line_index];
                                }
                            }
                        }
                        else
                        {
                            /* No more characters to process */
                            break;
                        }
                    }
                } /* for(line_index... */
                if (preProcessedText != NULL)
                {
                    BROWSER_free(preProcessedText);
                }
            }
            else
            {
                /* failed to get GUI object size */
                status = ERROR;
            }
        }
    }
    else
    {
        /* This is a PASSWORD field, it can only have one line. status is therefore OK. line_starts is cleared at entry */
        status = OK;
    }
    return status;
}

/*****************************************************************************
*
* Function Name :   TextAreaDrawAllText
* Description   :   Split string and render in the entry field area
*
* Parameters    :   IN  : pti : Pointer to the text area control
* Changes       :
* Returns       :   OK, ERROR
*
*****************************************************************************/
static STATUS TextAreaDrawAllText(TEXT_INPUT *pti)
{
    STATUS              status;
    USHORT              textarea_width, textarea_height;
    USHORT              pixel_x = 0;
    USHORT              pixel_y = 0;
    static UBYTE        line_buf[(MAX_CHARS_LINE * 2)+2]; /* to allow for unicode string */
    BOOLEAN             bLastLine = FALSE;
    TAG                 area_tag = 0;
    USHORT              current_char_y = 0;
    STATUS              ret;
    UBYTE               *ptext;

    Browser_ShowHourGlass(FALSE);
    if (pti != NULL)
    {
        status = APIGetOSDObjectSize(pti->obj_tag, &textarea_height, &textarea_width);
        if (status == OK)
        {
            status = APIGetOSDObjectArea(pti->obj_tag, &area_tag);
            if (status == OK)
            {
                status = APIGetOSDObjectPos(pti->obj_tag, &pixel_x, &pixel_y);
            }
        }
        if (status == OK)
        {
            pixel_x += pti->border;
            pixel_y += pti->border;

            /* If this text box is highlighted */
            if (isHighlighted(pti))
            {
                /* Clear the field by filling a rectangle the size of the text box but
                   excluding the field border */
                APIDrawRectangleTrueColour(area_tag,
                                 (USHORT)(pixel_x),                                        /* x1 */
                                 (USHORT)(pixel_x + (textarea_width - (pti->border*2))),   /* x2 */
                                 (USHORT)(pixel_y),                                        /* y1 */
                                 (USHORT)(pixel_y + (textarea_height - (pti->border*2))),  /* y2 */
                                 pti->pff->bg_colour);
            }
            else
            {
                /* CQ6146 WG : Draw the OSD object that represents the whole text
                   area (including border) to clear the field */
                APIDrawOSDObject(pti->obj_tag, DR_ALL);
            }

            if (pti->current_value != NULL)
            {
                TextAreaCalculateLineStarts(pti, pti->current_value);

                if (isRtl(pti))
                {
                    /* Need to position the text, because the cursor is displayed on the LEFT for RTL text */
                    pixel_x += pti->cursor_width;
                }

                textarea_width -= (USHORT)(pti->border*2);
                textarea_height -= (USHORT)(pti->border*2);

                if (pti->type == FT_PASSWORD)
                {
                    TextAreaRenderPasswordText(pti, line_buf, sizeof(line_buf), area_tag, textarea_width, pixel_x, pixel_y);
                }
                else
                {
                    do
                    {
                        memset (line_buf, 0, sizeof(line_buf));
                        ptext = line_buf;

                        status = TextAreaGetLine (pti, current_char_y, ptext, &bLastLine);

                        if (status == OK)
                        {
                            /* Only translate text if this is NOT unicode.... UTF8-UCS2 translation done already.. */
                            if (ptext[0] != CHARSET_UNICODE)
                            {
                                Text_TranslateTextBuffer(&ptext, sizeof(line_buf), isRtl(pti));
                            }
                        }

                        /* Ensure we have some text to render on this line */
                        if(((ptext[0] == DVB_UNICODE_PRE) && (ptext[1] || ptext[2])) ||
                           ((ptext[0] != DVB_UNICODE_PRE) && ptext[0]))
                        {
                            TextAreaRenderString(pti, ptext, area_tag, textarea_width, pixel_x, pixel_y);
                        }

                        if (!bLastLine)
                        {
                            current_char_y++;
                            pixel_y += pti->text_height;
                        }
                    }
                    while(!bLastLine && (current_char_y < pti->rows));
                }

                pti->current_char_y = TextAreaGetLineCount(pti) - 1;
            }
            ret = OK;
        }
        else
        {
            /* failed to get object size OR area OR position */
            ret = ERROR;
        }
    }
    else
    {
        /* passed NULL pti */
        ret = ERROR;
    }
    Browser_ShowHourGlass(TRUE);
    return ret;
}

/*****************************************************************************
*
* Function Name :   TextAreaDrawCurrentLine
* Description   :   Re-draw the current line.
*
* Parameters    :   IN  : pti : Pointer to the text area control
* Changes       :
* Returns       :   OK, ERROR
*
*****************************************************************************/
static STATUS TextAreaDrawCurrentLine(TEXT_INPUT *pti)
{
    STATUS              status;
    USHORT              textarea_width, textarea_height;
    USHORT              pixel_x = 0;
    USHORT              pixel_y = 0;
    static UBYTE        line_buf[(MAX_CHARS_LINE * 2)+2]; /* to allow for unicode string */
    BOOLEAN             bLastLine = FALSE;
    TAG                 area_tag = 0;
    STATUS              ret;
    UBYTE               *ptext;

    Browser_ShowHourGlass(FALSE);
    if (pti != NULL)
    {
        status = APIGetOSDObjectSize(pti->obj_tag, &textarea_height, &textarea_width);
        if (status == OK)
        {
            status = APIGetOSDObjectArea(pti->obj_tag, &area_tag);
            if (status == OK)
            {
                status = APIGetOSDObjectPos(pti->obj_tag, &pixel_x, &pixel_y);
            }
        }
        if (status == OK)
        {
            pixel_x += pti->border;
            pixel_y += pti->border;

            if (pti->current_value != NULL)
            {
                TextAreaCalculateLineStarts(pti, pti->current_value);

                if (isRtl(pti))
                {
                    /* Need to position the text, because the cursor is displayed on the LEFT for RTL text */
                    pixel_x += pti->cursor_width;
                }

                textarea_width -= (USHORT)(pti->border*2);

                if (pti->type == FT_PASSWORD)
                {
                    TextAreaRenderPasswordText(pti, line_buf, sizeof(line_buf), area_tag, textarea_width, pixel_x, pixel_y);
                }
                else
                {
                    memset (line_buf, 0, sizeof(line_buf));
                    ptext = line_buf;

                    status = TextAreaGetLine (pti, pti->current_char_y, ptext, &bLastLine);

                    if (status == OK)
                    {
                        /* Only translate text if this is NOT unicode.... UTF8-UCS2 translation done already.. */
                        if (ptext[0] != CHARSET_UNICODE)
                        {
                            Text_TranslateTextBuffer(&ptext, sizeof(line_buf), isRtl(pti));
                        }
                    }

                    pixel_y += pti->text_height * pti->current_char_y;

                    /* CQ17111 WG : Always the clear the area relating to the current line regardless
                       of whether we have any text to render on this line. */
                    if (isRtl(pti))
                    {
                        APIDrawRectangleTrueColour(area_tag,
                                         (USHORT)(pixel_x),                                        /* x1 */
                                         (USHORT)(pixel_x + textarea_width - pti->cursor_width),   /* x2 */
                                         (USHORT)(pixel_y),                                        /* y1 */
                                         (USHORT)((pixel_y + pti->text_height) - (pti->border*2)),  /* y2 */
                                         pti->pff->bg_colour);
                    }
                    else
                    {
                        APIDrawRectangleTrueColour(area_tag,
                                         (USHORT)(pixel_x),                                        /* x1 */
                                         (USHORT)(pixel_x + textarea_width),   /* x2 */
                                         (USHORT)(pixel_y),                                        /* y1 */
                                         (USHORT)((pixel_y + pti->text_height) - (pti->border*2)),  /* y2 */
                                         pti->pff->bg_colour);
                    }

                    /* Ensure we have some text to render on this line */
                    if(((ptext[0] == DVB_UNICODE_PRE) && (ptext[1] || ptext[2])) ||
                       ((ptext[0] != DVB_UNICODE_PRE) && ptext[0]))
                    {
                        TextAreaRenderString(pti, ptext, area_tag, textarea_width, pixel_x, pixel_y);
                    }
                }

                pti->current_char_y = TextAreaGetLineCount(pti) - 1;
            }
            ret = OK;
        }
        else
        {
            /* failed to get object size OR area OR position */
            ret = ERROR;
        }
    }
    else
    {
        /* passed NULL pti */
        ret = ERROR;
    }
    Browser_ShowHourGlass(TRUE);
    return ret;
}

/*******************************************************************************
*
*  Function Name : GetDigitFromEvent
*  Description   : This function returns the value of a digit given the event
*
*  Parameters    : event - Event we are recieving
*                  digit - Pointer to place to store digit
*  Returns       : BOOLEAN
*
******************************************************************************/

static BOOLEAN GetDigitFromEvent( ULONG event, UBYTE *digit )
{
    BOOLEAN ret = TRUE;

    switch(event)
    {
        case EV_IR_KEY_ZERO:
        case EV_FP_KEY_ZERO:
            *digit = '0';
            break;

        case EV_IR_KEY_ONE:
        case EV_FP_KEY_ONE:
            *digit = '1';
            break;

        case EV_IR_KEY_TWO:
        case EV_FP_KEY_TWO:
            *digit = '2';
            break;

        case EV_IR_KEY_THREE:
        case EV_FP_KEY_THREE:
            *digit = '3';
            break;

        case EV_IR_KEY_FOUR:
        case EV_FP_KEY_FOUR:
            *digit = '4';
            break;

        case EV_IR_KEY_FIVE:
        case EV_FP_KEY_FIVE:
            *digit = '5';
            break;

        case EV_IR_KEY_SIX:
        case EV_FP_KEY_SIX:
            *digit = '6';
            break;

        case EV_IR_KEY_SEVEN:
        case EV_FP_KEY_SEVEN:
            *digit = '7';
            break;

        case EV_IR_KEY_EIGHT:
        case EV_FP_KEY_EIGHT:
            *digit = '8';
            break;

        case EV_IR_KEY_NINE:
        case EV_FP_KEY_NINE:
            *digit = '9';
            break;

        default:
            ret = FALSE;
            break;
    }

    return ret;
}

/*****************************************************************************
*
* Function Name :   TextAreaSetText
* Description   :   Set supplied text into given TEXT_INPUT current buffer
*
* Parameters    :   IN : pti: TEXT_INPUT object to update
*                   IN : szText: text to set
*                   IN : updateInitialValue: if TRUE, set both current value & initial value.
*                                            otherwise, just update current value.
* Changes       :
* Returns       :   OK - dealt with the text
*                   ERROR - should have dealt with the text but couldn't
*
*****************************************************************************/
static STATUS TextAreaSetText(TEXT_INPUT *pti, UBYTE *szText, BOOLEAN bUpdateInitialValue)
{
    UBYTE       *pNewText = szText;
    STATUS      status = OK;
    USHORT      numChars;
#ifdef REPORT_WARNINGS
    BOOLEAN     truncated = FALSE;
#endif
    USHORT      len=0;
    BROWSER_MODIFY_TEXT_BUFFER_FN PostModifyTextBufferFn = NULL;
    BROWSER_MODIFY_TEXT_BUFFER_FN PreModifyTextBufferFn = NULL;
    USHORT      process_len;
    UBYTE       *preProcessedText = NULL;

    if (pti != NULL)
    {
        if (szText && *szText)
        {
            if (pti->current_value == NULL)
            {
                /* Don't have a current value string, so malloc one */
                status = TextAreaAllocateCurrentValueBuffer(pti);
            }

            if (status == OK)
            {
                /* translate UTF-8 to UCS-2 */
                if (isUnicode(pti))
                {
                    APPMGRGetTextModifiers(GetCurrentCharset(), &PreModifyTextBufferFn, &PostModifyTextBufferFn);
                    if (PreModifyTextBufferFn != NULL)
                    {
                        if (APIStrLen(pNewText, &process_len)==OK)
                        {
                            process_len = (USHORT)((process_len * 2) + 2); /* just in case it turns into Unicode... */
                            preProcessedText = BROWSER_malloc(process_len);
                            if (preProcessedText != NULL)
                            {
                                PreModifyTextBufferFn(pNewText, preProcessedText, process_len, isRtl(pti));
                                pNewText = preProcessedText;
                            }
                            else
                            {
                                Browser_ReportError(ERROR_NO_MEMORY_LEFT,
                                                    (UBYTE*)"TextAreaSetText: preProcessedText");
                            }
                        }
                    }
                }
                if (!bUpdateInitialValue)
                {
                    USHORT  currentLen;
                    USHORT  newLen;
                    USHORT  currentLines;
                    USHORT  newLines;
                    BOOLEAN bStringsDifferentByOneCharOrSame = FALSE;

                    status = APIStrLen(pNewText, &newLen);
                    if (status == OK)
                    {
                        status = APIStrLen(pti->current_value, &currentLen);
                    }
                    if (status == OK)
                    {
                        /* APIStrLen returns str length + DVB prefix + NULL(s). Note that the current value string
                           does not have a DVB prefix. */
                        newLen--;
                        currentLen--;
                        if (DVB_PREFIX(pNewText[0]) != 0)
                        {
                            /* If the new string includes a DVB prefix subtract it from the string length*/
                            newLen--;
                        }
                        if (DVB_PREFIX(pNewText[0]) == CHARSET_UNICODE)
                        {
                            /* If the new string is Unicode APIStrLen will return 2 NULL bytes length. Compensate for
                               the second one now */
                            newLen--;
                        }
                        if ((newLen == currentLen + 1) || (newLen == currentLen))
                        {
                            /* When doing memcmp skip the DVB prefix if present */
                            if (memcmp(pti->current_value,
                                       DVB_PREFIX(pNewText[0]) == 0 ? pNewText : &pNewText[1],
                                       currentLen)==0)
                            {
                                bStringsDifferentByOneCharOrSame = TRUE;
                            }
                        }
                        else if (newLen == currentLen - 1)
                        {
                            if (memcmp(pti->current_value,
                                       DVB_PREFIX(pNewText[0]) == 0 ? pNewText : &pNewText[1],
                                       newLen)==0)
                            {
                                bStringsDifferentByOneCharOrSame = TRUE;
                            }
                        }
                        if (bStringsDifferentByOneCharOrSame)
                        {
                            currentLines = TextAreaGetLineCount(pti);
                            TextAreaCalculateLineStarts(pti, pNewText);
                            newLines = TextAreaGetLineCount(pti);
                            if (currentLines == newLines)
                            {
                                /* Setting of text is only 1 char different and it will not cause
                                   a word wrap so clear the dirty flag */
                                setDirty (pti, FALSE);
                            }
                        }
                    }
                }

                /* pNewText is the textarea text to set - possibly translated from UTF8 to UCS2 */
                if(((pNewText[0]==DVB_UNICODE_PRE) && (pNewText[1] || pNewText[2])) || pNewText[0])
                {
                    UBYTE *original_current_value = pti->current_value;
                    TextAreaGetStringLength(pti, pNewText, &numChars);

                    if (isUnicode(pti))
                    {
                        /* The UTF-8 to UCS-2 conversion adds the DVB unicode prefix. Remove it now.
                           Note : numChars is the number of characters in pNewText, not BYTES.
                           pNewText is "correctly" formatted with the DVB prefix and the double NULL
                           termination.
                           It's OK to modify this buffer as the UTF8-UCS2 conversion above took a
                           copy of the string - this memmove will work on that copy */
                        memmove (pNewText,&pNewText[1],(numChars*2)+2);
                    }

                    /* Remove any new line characters if this is not a multi line textarea */
                    if (pti->type != FT_TEXTAREA)
                    {
                        /* Use the current value buffer to store the modified string */
                        status = TextAreaRemoveNewLines(pti,
                                                        pNewText,
                                                        pti->current_value,
                                                        (USHORT)(TEXTINPUT_CURRENT_VALUE_BUFFER_SIZE(pti)));

                        if (status == OK)
                        {
                            pNewText = pti->current_value;
                            TextAreaGetStringLength(pti, pNewText, &numChars);
                        }
                    }

                    /* If this is a password field then don't bother calculating how many
                       characters from the new text string will fit into the field as all
                       characters will be replaced with * characters when rendering the field. */
                    if (pti->type != FT_PASSWORD)
                    {
                        TextAreaCalculateLineStarts(pti, pNewText);
                        /* Check that the text will fit into the area. Check that text will actually fit! (word wrapping, 'W''s, etc. etc.) */
                        if (TextAreaGetLineCount(pti) > pti->rows)
                        {
                            /* Temporarily set the new string as the current value */
                            pti->current_value = pNewText;

                            /* Determine the total number of characters that will fit into the text area.
                               This involves adding the length of text in the last row to the number of
                               characters preceeding the last row i.e. to take into account any new line
                               or space characters between lines (that won't get reported by
                               TextAreaGetLineLen()). */
                            TextAreaGetLineLen (pti, (USHORT)(pti->rows - 1), &len);
							if ((pti->rows > 0) && (pti->rows <= MAX_LINES))
							{
								if (isUnicode(pti))
								{
									numChars = (pti->line_starts[pti->rows - 1] / 2) + len;
								}
								else
								{
									numChars = pti->line_starts[pti->rows - 1] + len;
								}
							}
                            pti->current_value = original_current_value;
#ifdef REPORT_WARNINGS
                            truncated = TRUE;
#endif
                        }
                    }
                    /* CQ2655 : truncate the initial text to the maximum size supported by the textarea. */
                    if (numChars > pti->max_len)
                    {
                        numChars = pti->max_len;
#ifdef REPORT_WARNINGS
                        truncated = TRUE;
#endif
                    }

                    if (bUpdateInitialValue == TRUE)
                    {
                        if (pti->initial_value == NULL)
                        {
                            if (isUnicode(pti))
                            {
                                pti->initial_value = (UBYTE *)BROWSER_malloc((numChars*2)+2);
                            }
                            else
                            {
                                pti->initial_value = (UBYTE *)BROWSER_malloc(numChars+1);
                            }
                        }
                        if (pti->initial_value != NULL)
                        {
                            if (isUnicode(pti))
                            {
                                memcpy(pti->initial_value, pNewText, (USHORT)(numChars * 2));
                                pti->initial_value[numChars * 2] = '\0';
                                pti->initial_value[(numChars * 2) + 1] = '\0';

                            }
                            else
                            {
                                memcpy(pti->initial_value, pNewText, (USHORT)numChars);
                                pti->initial_value[numChars] = '\0';
                            }
                            status = OK;
                        }
                        else
                        {
                            Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TextArea_CurrentSetText: pti->initial_value");
                        }
                    } /* if (bUpdateInitialValue) */

                    if (bUpdateInitialValue)
                    {
                        /* Initial value has been updated, so just take a copy of that */
                        if (pti->initial_value != NULL)
                        {
                            if (isUnicode(pti))
                            {
                                memcpy (pti->current_value, pti->initial_value, (USHORT)(numChars * 2) + 2);
                            }
                            else
                            {
                                strcpy((char *)pti->current_value, (char *)pti->initial_value);
                            }
                        }
                    }
                    else
                    {
                        /* use the supplied text */
                        if (isUnicode(pti))
                        {
                            memcpy(pti->current_value, pNewText, (USHORT)(numChars * 2));
                            pti->current_value[(numChars * 2)] = '\0';
                            pti->current_value[(numChars * 2) + 1] = '\0';
                        }
                        else
                        {
                            memcpy(pti->current_value, pNewText, (USHORT)numChars);
                            pti->current_value[numChars] = '\0';
                        }
                    }
#ifdef REPORT_WARNINGS
                    if (truncated)
                    {
                        Browser_ReportWarning("Truncating text for TEXTAREA to \"%s\"\n",
                            bUpdateInitialValue ? pti->initial_value : pti->current_value);
                    }
#endif
                }
                if (preProcessedText != NULL)
                {
                    BROWSER_free (preProcessedText);
                }
            } /* if (status == OK) */
        } /* if (szText && &szText) */
        else
        {
            /* no text supplied. TODO : clear current contents?? */
            if (pti->current_value != NULL)
            {
                pti->current_value[0] = '\0';
                pti->current_value[1] = '\0';
            }
            if (bUpdateInitialValue)
            {
                if (pti->initial_value)
                {
                    pti->initial_value[0] = '\0';
                    pti->initial_value[1] = '\0';
                }
            }
        }
    }
    else
    {
        /* NULL TEXT_INPUT pointer supplied */
        status = ERROR;
    }

    return status;
}

/*****************************************************************************
*
* Function Name :   TextArea_CurrentSetText
* Description   :   Set current textarea text from html page into local buffer
*
* Parameters    :   IN : szText: text from HTML page (may need decoding etc.)
* Changes       :
* Returns       :   OK - dealt with the text
*                   ERROR - should have dealt with the text but couldn't
*                   STATUS_DEFER_DEFAULT - I don't want the text, deal with it elsewhere
*
*****************************************************************************/
STATUS TextArea_CurrentSetText(UBYTE *szText)
{
    return TextAreaSetText(fCurrentTextArea, szText, TRUE);
}

/*****************************************************************************
*
* Function Name : TextAreaRenderPasswordText
* Description   : Renders the text for a password field
*
* Parameters    : pti                 - Pointer to the textarea object
*                 buffer              - Pointer to a buffer for processing text
*                 buffer_length       - Length of buffer provided
*                 area_tag            - OSD area tag associated with text area
*                 stringarea_width    - Width available within the text area
*                                       for rendering text
*                 stringarea_x_offset - X offset of area within the text area
*                                       for rendering text
*                 stringarea_y_offset - Y offset of area within the text area
*                                       for rendering text
* Changes       :
* Returns       : OK if successful, ERROR otherwise
*
*****************************************************************************/
static STATUS TextAreaRenderPasswordText(TEXT_INPUT *pti,
                                         UBYTE *buffer,
                                         USHORT buffer_length,
                                         TAG area_tag,
                                         USHORT stringarea_width,
                                         USHORT stringarea_x_offset,
                                         USHORT stringarea_y_offset)
{
    STATUS status = ERROR;
    USHORT length;

    Browser_ShowHourGlass(FALSE);
    if ((pti != NULL) && (buffer != NULL))
    {
        status = TextAreaGetPasswordDisplayString(pti,
                                                  buffer,
                                                  buffer_length,
                                                  stringarea_width,
                                                  &length);

        if (status == OK)
        {
            /* Don't bother trying to render an empty string */
            if (length > 0)
            {
                status = TextAreaRenderString(pti,
                                              buffer,
                                              area_tag,
                                              stringarea_width,
                                              stringarea_x_offset,
                                              stringarea_y_offset);
            }
        }
    }
    Browser_ShowHourGlass(TRUE);
    return status;
}

/*****************************************************************************
*
* Function Name : TextAreaGetPasswordDisplayString
* Description   : Gets the string of text to be displayed for a password
*                 field. This will be determined from the current value buffer
*                 for the field by replacing all characters with * characters.
*                 The resulting string may then be tuncated to fit within
*                 the text area width available.
*
* Parameters    : pti              - Pointer to the textarea object
*                 buffer           - Pointer to a buffer for processing text
*                 buffer_length    - Length of buffer provided
*                 stringarea_width - Width available within the text area for
*                                    rendering text
*                 string_length    - Pointer to a USHORT for returning the
*                                    number of characters within the string
*                                    obtained
* Changes       :
* Returns       : OK if successful, ERROR otherwise
*
*****************************************************************************/
static STATUS TextAreaGetPasswordDisplayString(TEXT_INPUT *pti,
                                               UBYTE *buffer,
                                               USHORT buffer_length,
                                               USHORT stringarea_width,
                                               USHORT *string_length)
{
    STATUS status = ERROR;
    USHORT star_count;
    USHORT line_len;
    USHORT i;

    if ((pti != NULL) && (buffer != NULL) && (string_length != NULL))
    {
        /* Calling this without determining the line starts will give us the total
           length of text in the current value buffer */
        status = TextAreaGetLineLen(pti, 0, &line_len);

        if (status == OK)
        {
            star_count = stringarea_width / pti->star_width;

            if (line_len < star_count)
            {
                star_count = line_len;
            }
            *string_length = star_count;

            if (pti->pff->core_font->char_set == CHARSET_UNICODE)
            {
                if (((star_count * 2) + 2) < buffer_length)
                {
                    buffer[0] = CHARSET_UNICODE;

                    for (i = 0; i < star_count; i++)
                    {
                        buffer[(i * 2) + 1] = '\0';
                        buffer[(i * 2) + 2] = (UBYTE)'*';
                    }
                    buffer[(star_count * 2) + 1] = '\0';
                    buffer[(star_count * 2) + 2] = '\0';
                }
                else
                {
                    status = ERROR;
                }
            }
            else if (pti->pff->core_font->char_set != CHARSET_ANSI)
            {
                if ((star_count + 1) < buffer_length)
                {
                    buffer[0] = pti->pff->core_font->char_set;
                    memset (&buffer[1], '*', star_count);
                    buffer[star_count + 1] = '\0';
                }
                else
                {
                    status = ERROR;
                }
            }
            else
            {
                if (star_count < buffer_length)
                {
                    memset(buffer, '*', star_count);
                    buffer[star_count] = '\0';
                }
                else
                {
                    status = ERROR;
                }
            }
        }
    }
    return status;
}

/*****************************************************************************
*
* Function Name : TextAreaRenderString
* Description   : Renders a given string within a text area object.
*
* Parameters    : pti                 - Pointer to the textarea object
*                 text                - Text to display
*                 area_tag            - Area tag associated with the textarea
*
*                 The following arguments relate to the area within the
*                 textarea object that is available for rendering string
*                 characters:
*
*                 stringarea_width    - Width of area
*                 stringarea_x_offset - X offset of area
*                 stringarea_y_offset - Y offset of area
* Changes       :
* Returns       : OK if successful, ERROR otherwise
*
*****************************************************************************/
static STATUS TextAreaRenderString(TEXT_INPUT *pti,
                                   UBYTE *text,
                                   TAG area_tag,
                                   USHORT stringarea_width,
                                   USHORT stringarea_x_offset,
                                   USHORT stringarea_y_offset)
{
    STATUS status = ERROR;
    USHORT text_width;
    USHORT text_x_pos;
    SHORT text_offset;

    if ((pti != NULL) && (text != NULL))
    {
        if(((text[0] == DVB_UNICODE_PRE) && (text[1] || text[2])) ||
           ((text[0] != DVB_UNICODE_PRE) && (text[0])))
        {
            status = APIStringFontWidthTruecolour(text, pti->pff, &text_width);

            if((status == OK) && (text_width != 0))
            {
                if (isRtl(pti))
                {
                    /* CQ3741 - For RTL text, need to display the text right aligned within the text field */
                    /* Note that stringarea_width has already had the width of borders subtracted */
                    text_offset = (SHORT)(stringarea_width - text_width - pti->cursor_width);

                    if (text_offset < 0)
                    {
                        /* sanity check - always display text after cursor */
                        text_offset = 0;
                    }
                    text_x_pos = (USHORT)(stringarea_x_offset + text_offset);
                }
                else
                {
                    text_x_pos = stringarea_x_offset;
                }

                status = APIDrawTextFontTrueColour(area_tag,
                                         (USHORT)text_x_pos,
                                         (USHORT)stringarea_y_offset,
                                         text_width,
                                         (USHORT)pti->text_height,
                                         text,
                                         pti->pff);
            }
        }
    }

    return status;
}

/*****************************************************************************
*
* Function Name : TextAreaRemoveNewLines
* Description   : Removes all new line characters that exist within a given
*                 text string that is associated with a particular text input
*                 field.  The modified string is copied into an output buffer.
*
* Parameters    : pti                - Pointer to text input field structure
*                 input_text         - Input text to process
*                 output_buffer      - Output buffer to place modified text
*                 output_buffer_size - Size of output buffer in bytes
* Changes       :
* Returns       : OK if successful, ERROR otherwise
*
*****************************************************************************/
static STATUS TextAreaRemoveNewLines(TEXT_INPUT *pti, UBYTE *input_text, UBYTE *output_buffer,
                                     USHORT output_buffer_size)
{
    STATUS status = ERROR;
    USHORT max_bytes_left;

    UBYTE *in_ptr;
    UBYTE *out_ptr;

    if ((pti != NULL) && (input_text != NULL) && (output_buffer != NULL))
    {
        in_ptr = input_text;
        out_ptr = output_buffer;

        if (isUnicode(pti))
        {
            if (output_buffer_size >= 2)
            {
                /* Allow for double NULL terminator */
                max_bytes_left = (USHORT)(output_buffer_size - 2);

                /* While there are bytes to read from our input string and there is space
                   left in our output buffer */
                while (((in_ptr[0] != '\0') || (in_ptr[1] != '\0')) && (max_bytes_left >= 2))
                {
                    /* Write the character to the output buffer if it is not a new line */
                    if (((in_ptr[0] != 0x00) || (in_ptr[1] != 0x0A)))
                    {
                        *out_ptr++ = in_ptr[0];
                        *out_ptr++ = in_ptr[1];

                        max_bytes_left -= 2;
                    }
                    in_ptr += 2;
                }
                *out_ptr++ = '\0';
                *out_ptr = '\0';

                status = OK;
            }
        }
        else
        {
            if (output_buffer_size)
            {
                /* Allow for single NULL terminator */
                max_bytes_left = (USHORT)(output_buffer_size - 1);

                /* While there are bytes to read from our input string and there is space
                   left in our output buffer */
                while ((*in_ptr != '\0') && max_bytes_left)
                {
                    /* Write the character to the output buffer if it is not a new line */
                    if (*in_ptr != 0x0A)
                    {
                        *out_ptr++ = *in_ptr;
                        --max_bytes_left;
                    }
                    ++in_ptr;
                }
                *out_ptr = '\0';

                status = OK;
            }
        }
    }
    return status;
}

#endif /* FORMS_INCLUDED */
