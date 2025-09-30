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
*  File Name           :  fm_bttn.c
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
*  $Revision:   1.57.1.0  $$Author:   sujayb  $$Date:   Feb 09 2007 10:19:58  $
*
******************************************************************************/

#include <string.h>

#include "brow_cfg.h"

#ifdef FORMS_INCLUDED

#include "type.h"
#include "apitype.h"
#include "apiofs.h"
#include "apigui.h"
#include "apigui32.h"
#include "apievent.h"
#include "api_ieng.h"

#include "jsapi.h"

#include "brow_lib.h"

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
#include "image.h"
#include "fontman.h"
#include "htmltext.h"
#include "htmlpars.h"

/* Void button pixel size */
#define VOID_BUTTON_PIXEL_SIZE         (0)

static void CreateGenericButton(UBYTE *ip_name, UBYTE *ip_value, USHORT ip_size, FORM_TYPE type, UBYTE fieldFlags, JAVASCRIPT_CAPTURED_EVENTS *js_events);
static void HighlightFormButton(void *);
static void DehighlightFormButton(void *);
static void DeleteFormButton(void *);
static STATUS EventHdlFormButton(void *, ULONG event, ULONG eventMask, void *payload);
static STATUS FormButtonHandler( CONTROL_TAG control_data, FORM_MESSAGE msg, USHORT msg_qualifier, void *msg_data);
static UBYTE *GetDefaultButtonValue(FORM_TYPE type);

static const ACTOBJ_METHODS form_button_methods = { HighlightFormButton, DehighlightFormButton, DeleteFormButton, EventHdlFormButton };

static struct _image_saved_data {
    UBYTE *name;
    BOOLEAN disabled;
    JAVASCRIPT_CAPTURED_EVENTS *js_events;
} image_saved_data;

typedef struct _button_input {
    TAG obj_tag;
    FORM_TYPE type;
    UBYTE *name;
    UBYTE *value;
    FORM_TAG form;
    BOOLEAN  pressed;
} BUTTON_INPUT;


/*******************************************************************************
*
*  Function Name : CreateButton
*  Description   : This function creates a button from the given data
*
*  Parameters    : ip_name    - button name
*                  ip_value   - button text
*                  ip_size    - button pixel size
*                  fieldFlags - Field flags. The following flags are supported:
*                               FF_FLAG_DISABLED
*                  js_events  - pointer to the event structure for events 
*                               we wish to capture
*  Returns       : STATUS
*
******************************************************************************/
STATUS CreateButton(UBYTE *ip_name,
                    UBYTE *ip_value,
                    USHORT ip_size,
                    UBYTE fieldFlags,
                    struct javascript_captured_events_t *js_events)
{
    CreateGenericButton(ip_name, ip_value, ip_size, FT_BUTTON, fieldFlags, js_events);
    
    return OK;
}

/*******************************************************************************
*
*  Function Name : CreateResetButton
*  Description   : This function creates a reset button from the given data
*
*  Parameters    : ip_name    - reset button name
*                  ip_value   - reset button text
*                  ip_size    - button pixel width
*                  fieldFlags - Field flags. The following flags are supported:
*                               FF_FLAG_DISABLED
*                  js_events  - pointer to the event structure for events 
*                               we wish to capture
*  Returns       : STATUS
*
******************************************************************************/
STATUS CreateResetButton(UBYTE *ip_name,
                         UBYTE *ip_value,
                         USHORT ip_size,
                         UBYTE fieldFlags,
                         JAVASCRIPT_CAPTURED_EVENTS *js_events)
{
    CreateGenericButton(ip_name, ip_value, ip_size, FT_RESET, fieldFlags, js_events);
    
    return OK;
}

/*******************************************************************************
*
*  Function Name : CreateSubmitButton
*  Description   : This function creates a submit button from the given data
*
*  Parameters    : ip_name    - submit button name
*                  ip_value   - submit button text
*                  ip_size    - button pixel width
*                  fieldFlags - Field flags. The following flags are supported:
*                               FF_FLAG_DISABLED
*                  js_events  - pointer to the event structure for events 
*                               we wish to capture
*  Returns       : STATUS
*
******************************************************************************/
STATUS CreateSubmitButton(UBYTE *ip_name,
                          UBYTE *ip_value,
                          USHORT ip_size,
                          UBYTE fieldFlags,
                          JAVASCRIPT_CAPTURED_EVENTS *js_events)
{
    CreateGenericButton( ip_name, ip_value, ip_size, FT_SUBMIT, fieldFlags, js_events );
    
    return OK;
}

/*******************************************************************************
*
*  Function Name : CreateImageButton
*  Description   : This function creates a button from the given data
*
*  Parameters    : ip_name    - button name
*                  ip_value   - button text
*                  fieldFlags - Field flags. The following flags are supported:
*                               FF_FLAG_DISABLED
*                  js_events  - pointer to the event structure for events 
*                               we wish to capture
*  Returns       : STATUS
*
******************************************************************************/
STATUS CreateImageButton(FRAME *frame, UBYTE *ip_name, UBYTE *ip_src, IMAGE_ALIGN ip_align, UBYTE fieldFlags, JAVASCRIPT_CAPTURED_EVENTS *js_events)
{
    STATUS status = OK;
    
    if ( (GetCurrentForm() != NULL) && (ip_src != NULL) )
    {
        image_saved_data.name = StringToDynamicMemory( ip_name );
        image_saved_data.disabled = FF_FLAG_SET(fieldFlags, FF_FLAG_DISABLED);
        image_saved_data.js_events = js_events;
        
        status =  Image_AddBitmap(frame, ip_src, NULL, (UBYTE *)"[BUTTON]", NULL, 0, 0, 0, ip_align, TRUE, NULL);
    }
    
    return status;
}

/*******************************************************************************
*
*  Function Name : FinishImageButton
*  Description   : This function finishes off creation of the image button
*
*  Parameters    : tag - tag of the osd object
*  Returns       : Nothing
*
******************************************************************************/
void FinishImageButton( TAG tag )
{
    BUTTON_INPUT *pbi = NULL;
    ACTOBJ *actobj;
    USHORT length;
    
    length = sizeof(BUTTON_INPUT);
    if ( image_saved_data.name != NULL )
    {
        length += (USHORT)(strlen((char *) image_saved_data.name ) + 1);
    }
    pbi = (BUTTON_INPUT *)BROWSER_malloc( length );
    if (pbi)
    {
        pbi->obj_tag = tag;
        
        if ( image_saved_data.name != NULL )
        {
            pbi->name = (UBYTE *)(pbi+1);
            strcpy( (char *)pbi->name, (char *)image_saved_data.name );
            BROWSER_free( image_saved_data.name );
            image_saved_data.name = NULL;
        }
        else
        {
            pbi->name = NULL;
        }
        
        pbi->value     = NULL;
        pbi->type      = FT_IMAGE;
        pbi->form      = GetCurrentForm();
        pbi->pressed   = FALSE;
        
        actobj = AddActobj( tag, pbi, &form_button_methods, 
            (UBYTE)((image_saved_data.disabled == FALSE) ? 0 : AOFLAG_DISABLED), FALSE, FALSE);
        FormRegisterControl( (CONTROL_TAG)pbi, FormButtonHandler, actobj, image_saved_data.js_events );
    }
    else
    {
        Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"FinishImageButton: pbi");
    }
}

/*******************************************************************************
*
*  Function Name : CreateGenericButton
*  Description   : This function handles creation for all buttons
*
*  Parameters    : ip_name    - submit button name
*                  ip_value   - submit button text
*                  type       - type of button that we are creating
*                  fieldFlags - Field flags. The following flags are supported:
*                               FF_FLAG_DISABLED
*                  js_events  - pointer to the event structure for events 
*                               we wish to capture
*  Returns       : STATUS
*
******************************************************************************/
static void CreateGenericButton(UBYTE *ip_name,
                                UBYTE *ip_value,
                                USHORT ip_size,
                                FORM_TYPE type,
                                UBYTE fieldFlags,
                                JAVASCRIPT_CAPTURED_EVENTS *js_events)
{
    FONT_FORMAT_TRUECOLOUR*pff;
    USHORT pixel_width;     
    OSDOBJSTRINGFONT_TRUECOLOUR_C str_obj = { OSDOBJ_TYPE_STRING_FONT_TRUECOLOUR };
    OSDOBJFORMAT_TRUECOLOUR*normal_format;
    BUTTON_INPUT *pbi = NULL;
    ACTOBJ *actobj;
    USHORT length;
    USHORT  value_length=0;
    UBYTE   value_buf[(MAX_CHARS_LINE*2)+2] = {'\0','\0'};  /* This should match the buffer size used for text translation */
    UBYTE   *pbuf = value_buf;
    UBYTE   current_charset;
    
    if ( GetCurrentForm() != NULL )
    {
        current_charset = GetCurrentCharset();
        length = sizeof(BUTTON_INPUT);
        if ( ip_name != NULL )
        {
            length += (USHORT)(strlen((char *) ip_name) + 1);
        }
        
        if ( ip_value != NULL )
        {
            /* Get the length of the raw value string */
            value_length = (USHORT)strlen((char *)ip_value);

            /* If the value length is greater than the available space in our buffer
               then truncate the value length accordingly */
            if ((value_length + 2) > sizeof(value_buf))
            {
                value_length = sizeof(value_buf) - 2;
            }

            /* For non ANSI character sets */
            if (current_charset != CHARSET_ANSI)
            {
                /* Copy the raw value string into our buffer as a DVB string
                   i.e. prefixed with a character set byte */
                pbuf[0] = current_charset;
                memcpy(&pbuf[1], ip_value, value_length);
                pbuf[value_length + 1] = '\0';
            }
            else
            {
                pbuf = ip_value;
            }

#ifdef REPORT_WARNINGS
            {
            
                USHORT status;
            /* deal with character references in string */
            status = ProcessHTMLString(pbuf);
                if(status != OK)
                Browser_ReportWarning(" ProcessHTMLString status:%d \n",status);

            /* then (possibly) translate to the visual format ready for display */
            status = Text_TranslateTextBuffer(&pbuf, sizeof(value_buf), GetCurrentRTLText());
                if(status != OK)
                Browser_ReportWarning(" Text_TranslateTextBuffer status:%d \n",status);
            }
#else
            /* deal with character references in string */
            ProcessHTMLString(pbuf);
            /* then (possibly) translate to the visual format ready for display */
            Text_TranslateTextBuffer(&pbuf, sizeof(value_buf), GetCurrentRTLText());
#endif

            /* Must now call APIStrLen to re-get the length of value, as it could have changed */
            APIStrLen (pbuf, &value_length);
            length += value_length;
        }
        else
        {
            /* CQ8159 WG : If no value has been specified for this button then get the
               default constant string value. DO NOT pass this value to ProcessHTMLString()
               as it will be modified thus causing a crash on certain STBs. e.g. QNS box */
            pbuf = GetDefaultButtonValue(type);

            if (pbuf != NULL)
            {
                APIStrLen(pbuf, &value_length);
                length += value_length;
            }
        }
        
        pbi = (BUTTON_INPUT *)BROWSER_malloc( length );
        if (pbi)
        {
            USHORT border;
            
            normal_format = GetCurrentObjectFormat();
            pff = GetCurrentFontFormat();
            
            if (normal_format->border_width < DEFAULT_BORDER_WIDTH)
            {
                border = DEFAULT_BORDER_WIDTH;
            }
            else
            {
                border = normal_format->border_width;
            }
            
            APIStringFontWidthTruecolour((UBYTE *)pbuf, pff, (USHORT *)&pixel_width);

            /* CQ11786 WG : Use the supplied button pixel size if it is wider
               than the width of visible button text */
            if ((ip_size != VOID_BUTTON_PIXEL_SIZE) && (ip_size > pixel_width))
            {
                str_obj.width = (USHORT)(ip_size + (2 * border));
                str_obj.lm = str_obj.rm = ((ip_size - pixel_width) / 2) + border;
                str_obj.tm = str_obj.bm = border;
            }
            else
            {
                str_obj.width = (USHORT)(pixel_width + (2 * border));
                str_obj.lm = str_obj.rm = str_obj.tm = str_obj.bm = border;
            }
            
            str_obj.height = CalculateFontLineSpacing(pff);
            str_obj.format = normal_format;
            str_obj.font_format = pff;
            
            pbi->obj_tag = AddObject(&str_obj, normal_format->border_width, IA_TEXT, TT_STRING, 0);
            
            if( pbi->obj_tag != NULL )
            {
                if ( ip_name != NULL )
                {
                    pbi->name = (UBYTE *)(pbi+1);
                    strcpy( (char *)pbi->name, (char *)ip_name );
                }
                else
                {
                    pbi->name = NULL;
                }
                
                if ( pbuf != NULL )
                {
                    pbi->value = (UBYTE *)(pbi+1);
                    if ( pbi->name != NULL)
                    {
                        pbi->value += strlen((char *) pbi->name ) + 1;
                    }
                    APIStrCpy (pbi->value,pbuf);
                }
                else
                {
                    pbi->value = NULL;
                }
                
                pbi->type      = type;
                pbi->form      = GetCurrentForm();
                pbi->pressed   = FALSE;
                
                APISetStringFontObjText( pbi->obj_tag, (const UBYTE *)pbuf );
                actobj = AddActobj( pbi->obj_tag, pbi, &form_button_methods, 
                    (UBYTE)((!FF_FLAG_SET(fieldFlags, FF_FLAG_DISABLED)) ? 0 : AOFLAG_DISABLED), FALSE, FALSE);
                FormRegisterControl( (CONTROL_TAG)pbi, FormButtonHandler, actobj, js_events );
            }
            else
            {
                BROWSER_free(pbi);
                pbi = NULL;
            }
        }
        else
        {
            Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"CreateGenericButton: pbi");
        }
    }
}

/*******************************************************************************
*
*  Function Name : HighlightFormButton
*  Description   : This function is called by the active object manager when
*                  the button recieves focus
*
*  Parameters    : data - pointer to data identifying the checkbox
*  Returns       : Nothing
*
******************************************************************************/

static void HighlightFormButton(void *data)
{
    BUTTON_INPUT *pbi = data;
    
    if ( pbi->obj_tag != NULL)
    {
        HighlightOSDObject(pbi->obj_tag);
        SetActiveForm( pbi->form );

		/* Fire Javascript onFocus event */
		JavascriptEventHandler( EV_BROWSER_ONFOCUS, NULL);
    }
}

/*******************************************************************************
*
*  Function Name : DehighlightFormButton
*  Description   : This function is called by the active object manager when
*                  the button looses focus
*
*  Parameters    : data - pointer to data identifying the checkbox
*  Returns       : Nothing
*
******************************************************************************/

static void DehighlightFormButton(void *data)
{
    BUTTON_INPUT *pbi = data;
    
    if ( pbi->obj_tag != NULL)
    {
        DehighlightOSDObject(pbi->obj_tag);
        SetActiveForm( NULL );

        /* Fire Javascript onBlur event */
        JavascriptEventHandler( EV_BROWSER_ONBLUR, NULL);
    }
}

/*******************************************************************************
*
*  Function Name : DeleteFormButton
*  Description   : This function is called by the active object manager when
*                  the button is being deleted
*
*  Parameters    : data - pointer to data identifying the checkbox
*  Returns       : Nothing
*
******************************************************************************/

static void DeleteFormButton(void *data)
{  
    BUTTON_INPUT *pbi = data;
    
    BROWSER_free( pbi );
}


/*******************************************************************************
*
*  Function Name : EventHdlFormButton
*  Description   : This function is called by the active object manager when
*                  the reset button has recieved an event
*
*  Parameters    : data      - pointer to data identifying the checkbox
*                  event     - event we are recieving
*                  eventMask - The mask for this event type
*                  payload   - Pointer to the event payload
*  Returns       : STATUS
*
******************************************************************************/
static STATUS EventHdlFormButton(void *data, ULONG event, ULONG eventMask, void *payload)
{
    BUTTON_INPUT *pbi = data;
    STATUS status;
    
    switch( event )
    {
        case EV_IR_KEY_SELECT:
        case EV_FP_KEY_SELECT:
            if ( pbi->type == FT_RESET )
            {
                /* Fire Javascript onReset event */
                JavascriptEventHandler( EV_BROWSER_ONRESET, NULL);
            }
            else if (( pbi->type == FT_SUBMIT ) || ( pbi->type == FT_IMAGE ))
            {
                pbi->pressed = TRUE;
                /* Fire Javascript onReset event */
                JavascriptEventHandler( EV_BROWSER_ONSUBMIT, NULL);
            }
            /* CQ16259 WG : Return status OK to prevent the Browser keypress handler
               from returning STATUS_DEFER_DEFAULT which would cause the event to be
               passed back to the EPG and interactive to be shutdown */
            status = OK;
            break;
        
        default:
            status = ActobjDefaultHandler( data, event, eventMask, payload );
            break;
    }
    
    return status;
}

/*******************************************************************************
*
*  Function Name : FormButtonHandler
*  Description   : This function is called by the form manager to handle
*                  messages to the button
*
*  Parameters    : control_data - pointer to data identifying the text field
*                  msg          - enum identifying the message
*                  msg_qualifier - Some extra quantiy for the message 
*                                  where required
*                  msg_data     - pointer to message data
*  Returns       : STATUS - OK for sucessful
*
******************************************************************************/
static STATUS FormButtonHandler( CONTROL_TAG control_data, FORM_MESSAGE msg, USHORT msg_qualifier, void *msg_data)
{
    ULONG length = 0;
    BUTTON_INPUT *pbi = (BUTTON_INPUT *)control_data;
    FORM_POST_DATA *formData = NULL;
    STATUS status = OK;
    
    switch( msg )
    {
        case FM_TYPE:
            *((FORM_TYPE *)msg_data) = pbi->type;
            break;
        
        case FM_NAME:
            *((UBYTE **)msg_data) = pbi->name;
            break;
        
        case FM_VALUE:
            if ( msg_qualifier == FALSE )
            {
                *((UBYTE **)msg_data) = pbi->value;
            }
            break;
        
        case FM_SUBMIT:
            if ((pbi->type == FT_SUBMIT) || (pbi->type == FT_IMAGE))
            {
                /* HTML4 sec 17.13.2 */
                if (pbi->name && *(pbi->name) && pbi->pressed)
                {
                    formData = (FORM_POST_DATA *)msg_data;
                
                    if (formData && formData->data)
                    {
                        /* If we're not the first element to fill in data */
                        if (formData->dataPtr != formData->data)
                        {
                            *(formData->dataPtr)++ = '&';
                        }
                    
						if (pbi->type == FT_SUBMIT)
						{
							/* Fill in the field name */
							length = URLEncodeString(pbi->name, formData->dataPtr);
							formData->dataPtr += length;
                    
							*(formData->dataPtr)++ = '=';
                    
							/* Fill in the field value */
							if (pbi->value && *(pbi->value))
							{
								length = URLEncodeString(pbi->value, formData->dataPtr);
								formData->dataPtr += length;
							}
						}
						else
						{
							/* Fill in the field name (for x coord) */
							length = URLEncodeString(pbi->name, formData->dataPtr);
							formData->dataPtr += length;
							*(formData->dataPtr)++ = '.';
							*(formData->dataPtr)++ = 'x';
							*(formData->dataPtr)++ = '=';
							*(formData->dataPtr)++ = '0';

							*(formData->dataPtr)++ = '&';

							/* Fill in the field name (for y coord) */
							length = URLEncodeString(pbi->name, formData->dataPtr);
							formData->dataPtr += length;
							*(formData->dataPtr)++ = '.';
							*(formData->dataPtr)++ = 'y';
							*(formData->dataPtr)++ = '=';
							*(formData->dataPtr)++ = '0';
						}
                    }
                    else
                    {
                        status = ERROR;
                    }
                    pbi->pressed = FALSE;
                }
            }
            break;
        
        case FM_QUERY_SUBMIT_LENGTH:
        
            if ((pbi->type == FT_SUBMIT) || (pbi->type == FT_IMAGE))
            {
                /* Need a name to submit the value */
                if (pbi->name && *(pbi->name))
                {
                    length = GetURLEncodedLength(pbi->name);

					if (pbi->type == FT_SUBMIT)
					{
						if (pbi->value && *(pbi->value))
						{
							length += GetURLEncodedLength(pbi->value);
						}
					}
					else
					{
						/* the submit data for an image button is Name.x=x&Name.y=y */
						/* We will set x=y=0 for now as we can't click inside the image anyway! */
						length *= 2; /* enough space for Name to appear twice */
						length += 8; /* enough for .x=0 and .y=0 */
						length += 1; /* add the & in the middle also */
					}
                
					/* Will need both & and = if other fields proceed
					this field, otherwise will just need a = to
					seperate the field name and value */
					length += (*((ULONG *)msg_data)) ? 2 : 1;

                    /* Update message data length */
                    *((ULONG *)msg_data) += length;
                }
            }
            break;
        
        case FM_CLICK:
            EventHdlFormButton( control_data, EV_IR_KEY_SELECT, EVENT_MASK_NONE, NULL);
            break;
        
        case FM_FOCUS:
            SetActobj(control_data);
            break;
    
        case FM_BLUR:
            /* CQ10992 WG : Ensure that we blur the active object rather than clearing
               it. Clearing an active object will fail to invoke the onblur event handler
               for the widget if we are currently rendering the page. */
            BlurActObj( control_data );
            break;

        default:
            status = FE_MESSAGE_NOT_HANDLED;
            break;
    }
    
    return status;
}

/*****************************************************************************
*
* Function Name : GetDefaultButtonValue
* Description   : Gets the default value for a given button type
*
* Parameters    : type - Type of button
* Changes       :
* Returns       : UBYTE * - Pointer to the default value or NULL if no value
*                 could be found.
*
*****************************************************************************/
UBYTE *GetDefaultButtonValue(FORM_TYPE type)
{
    UBYTE *szValue = NULL;

    switch(type)
    {
        case FT_SUBMIT:
            szValue = (UBYTE *)"Submit Query";
            break;

        case FT_RESET:
            szValue = (UBYTE *)"Reset Form";
            break;

        case FT_BUTTON:
            szValue = (UBYTE *)"Button";
            break;

        default:
            break;
    }
    return szValue;
}

#endif /* FORMS_INCLUDED */
