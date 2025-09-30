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
*  File Name           :  fm_check.c
*  Author              :
*  Originated          :  Ben Ross
*
*  Description         : Handle check box AND radio button form elements
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.52.1.0  $$Author:   sujayb  $$Date:   Feb 09 2007 10:21:34  $
*
******************************************************************************/

#include <string.h>

#include "brow_cfg.h"

#ifdef FORMS_INCLUDED

#include "type.h"
#include "apitype.h"
#include "apievent.h"
#include "apiofs.h"
#include "apigui.h"
#include "apigui32.h"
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
#include "css.h"
#include "table.h"
#include "eventhdl.h"
#include "fontman.h"
#include "bpalette.h"

#define DEFAULT_CHECKBOX_VALUE    ("on")

typedef struct _checkbox_input {
    TAG obj_tag;
    FORM_TYPE type;

   UBYTE colour_map[2];
    UBYTE *name;
    UBYTE *value;
    BOOLEAN checked_at_start;
    BOOLEAN highlighted;
    FORM_TAG form;
} CHECK_INPUT;

static void CreateCheckControl(UBYTE *ip_name, UBYTE *ip_value, FORM_TYPE type, UBYTE fieldFlags, JAVASCRIPT_CAPTURED_EVENTS *js_events);
static void HighlightFormCheckbox(TAG obj_tag);
static void DehighlightFormCheckbox(TAG obj_tag);
static void DeleteFormCheckbox(TAG obj_tag);
static STATUS EventHdlFormCheckbox(TAG obj_tag, ULONG event, ULONG eventMask, void *payload);
static STATUS FormCheckboxHandler( CONTROL_TAG control_data, FORM_MESSAGE msg, USHORT msg_qualifier, void *msg_data);
static STATUS UpdateCheckbox(CHECK_INPUT *psi, BOOLEAN bCheck);

static const ACTOBJ_METHODS form_checkbox_methods = { HighlightFormCheckbox, DehighlightFormCheckbox, DeleteFormCheckbox, EventHdlFormCheckbox };

static const UBYTE checkbox_unchecked_data[] = {
    0x8c,0x8c,0x15,0xa1,0x40,0x15,0xa1,0x40,0x15,0xa1,
    0x40,0x15,0xa1,0x40,0x15,0xa1,0x40,0x15,0xa1,0x40,
    0x15,0xa1,0x40,0x15,0xa1,0x40,0x15,0xa1,0x40,0x15,
    0xa1,0x40,0x15,0xa1,0x40,0x15,0xa1,0x40,0x8c,0x8c
    /*
    11111111111111111
    11111111111111111
    11000000000000011
    11000000000000011
    11000000000000011
    11000000000000011
    11000000000000011
    11000000000000011
    11000000000000011
    11000000000000011
    11000000000000011
    11000000000000011
    11000000000000011
    11000000000000011
    11111111111111111
    11111111111111111
    */
};
static const BITMAP bmp_checkbox_unchecked = {17, 16, BPP1, BMP_CMPR_RL1, checkbox_unchecked_data};

static const UBYTE checkbox_checked_data[] = {
    0xff,0xff,0x80,0xff,0xff,0x80,0xf0,0x07,0x80,0xd8,0x0d,0x80,
    0xcc,0x19,0x80,0xc6,0x31,0x80,0xc3,0x61,0x80,0xc1,0xc1,0x80,
    0xc1,0xc1,0x80,0xc3,0x61,0x80,0xc6,0x31,0x80,0xcc,0x19,0x80,
    0xd8,0x0d,0x80,0xf0,0x07,0x80,0xff,0xff,0x80,0xff,0xff,0x80
    /*
    11111111111111111
    11111111111111111
    11110000000001111
    11011000000011011
    11001100000110011
    11000110001100011
    11000011011000011
    11000001110000011
    11000001110000011
    11000011011000011
    11000110001100011
    11001100000110011
    11011000000011011
    11110000000001111
    11111111111111111
    11111111111111111
    */
};
static const BITMAP bmp_checkbox_checked = {17, 16, BPP1, BMP_CMPR_NONE, checkbox_checked_data};

static const UBYTE radio_unchecked_data[] = {
    0x07,0xe0,0x1f,0xf8,0x38,0x1c,0x70,0x0e,0x60,0x06,
    0xc0,0x03,0xc0,0x03,0xc0,0x03,0xc0,0x03,0xc0,0x03,
    0xc0,0x03,0x60,0x06,0x70,0x0e,0x38,0x1c,0x1f,0xf8,
    0x07,0xe0
    /*
    0000011111100000
    0001111111111000
    0011100000011100
    0111000000001110
    0110000000000110
    1100000000000011
    1100000000000011
    1100000000000011
    1100000000000011
    1100000000000011
    1100000000000011
    0110000000000110
    0111000000001110
    0011100000011100
    0001111111111000
    0000011111100000
    */
};
static const BITMAP bmp_radio_unchecked = {16, 16, BPP1, BMP_CMPR_NONE, radio_unchecked_data};

static const UBYTE radio_checked_data[] = {
    0x07,0xe0,0x1f,0xf8,0x38,0x1c,0x73,0xce,0x67,0xe6,
    0xcf,0xf3,0xdf,0xfb,0xdf,0xfb,0xdf,0xfb,0xdf,0xfb,
    0xcf,0xf3,0x67,0xe6,0x73,0xce,0x38,0x1c,0x1f,0xf8,
    0x07,0xe0
    /*
    0000011111100000
    0001111111111000
    0011100000011100
    0111001111001110
    0110011111100110
    1100111111110011
    1101111111111011
    1101111111111011
    1101111111111011
    1101111111111011
    1100111111110011
    0110011111100110
    0111001111001110
    0011100000011100
    0001111111111000
    0000011111100000
    */
};
static const BITMAP bmp_radio_checked = {16, 16, BPP1, BMP_CMPR_NONE, radio_checked_data};


/*******************************************************************************
*
*  Function Name : CreateCheckbox
*  Description   : This function creates a check box from the given data
*
*  Parameters    : ip_name    - checkbox name
*                  ip_value   - checkbox value if it is check. Can be NULL in
*                               which case the default value of ON is used
*                  fieldFlags - Field flags. The following flags are supported:
*                               FF_FLAG_DISABLED, FF_FLAG_CHECKED
*                  js_events  - events captured for java script
*  Returns       : STATUS
*
******************************************************************************/
STATUS CreateCheckbox(UBYTE *ip_name, UBYTE *ip_value, UBYTE fieldFlags, JAVASCRIPT_CAPTURED_EVENTS *js_events)
{
    CreateCheckControl(ip_name, ip_value, FT_CHECKBOX, fieldFlags, js_events);
    return OK;
}

/*******************************************************************************
*
*  Function Name : CreateRadioButton
*  Description   : This function creates a check box from the given data
*
*  Parameters    : ip_name    - checkbox name
*                  ip_value   - checkbox value if it is check. Can be NULL in
*                               which case the default value of ON is used
*                  fieldFlags - Field flags. The following flags are supported:
*                               FF_FLAG_DISABLED, FF_FLAG_CHECKED
*                  js_events  - events captured for java script
*  Returns       : STATUS
*
******************************************************************************/
STATUS CreateRadioButton(UBYTE *ip_name, UBYTE *ip_value, UBYTE fieldFlags, JAVASCRIPT_CAPTURED_EVENTS *js_events)
{
    CreateCheckControl(ip_name, ip_value, FT_RADIO, fieldFlags, js_events);
    return OK;
}

/*******************************************************************************
*
*  Function Name : CreateCheckControl
*  Description   : This function creates a check box from the given data
*
*  Parameters    : ip_name    - checkbox name
*                  ip_value   - checkbox value if it is check. Can be NULL in
*                               which case the default value of ON is used
*                  type       - control type
*                  fieldFlags - Field flags. The following flags are supported:
*                               FF_FLAG_DISABLED, FF_FLAG_CHECKED
*                  js_events  - events captured for java script
*  Returns       : Nothing
*
******************************************************************************/
static void CreateCheckControl(UBYTE *ip_name, UBYTE *ip_value, FORM_TYPE type, UBYTE fieldFlags, JAVASCRIPT_CAPTURED_EVENTS *js_events)
{
    OSDOBJCHECKBOX_TRUECOLOUR_C cb_obj = { OSDOBJ_TYPE_CHECK_BOX_TRUECOLOUR};
    CHECK_INPUT *pci = NULL;
    OSDOBJFORMAT_TRUECOLOUR*normal_format;
    USHORT height;
    ACTOBJ *actobj;
    const BITMAP *bmp_checked;
    const BITMAP *bmp_unchecked;
    USHORT length;
    FRAME *frame;
    ULONG text_colour;
    USHORT line_spacing;
    
    MessageToForm( GetCurrentForm(), FM_FRAME, 0, &frame);
    if ( frame && (GetCurrentForm() != NULL ))
    {
        length = sizeof(CHECK_INPUT);
        if ( ip_name != NULL )
        {
            length += (USHORT)(strlen((char *) ip_name) + 1);
        }
        if ( ip_value != NULL )
        {
            length += (USHORT)(strlen((char *) ip_value) + 1);
        }
        
        pci = (CHECK_INPUT *)BROWSER_malloc( length );
        if (pci != NULL)
        {
            USHORT border;
            FONT_FORMAT_TRUECOLOUR*pff;
            
            normal_format = GetCurrentObjectFormat();
            GetCurrentTextPointSizeAndColour(NULL, &text_colour);
            line_spacing = GetCurrentLineSpacing();

            /* CQ16615 WG : Ensure that we have a current line spacing set as this effects
               the Y position of the checkbox */
            if (line_spacing == 0)
            {
                pff = GetCurrentFontFormat();

                if (pff != NULL)
                {
                    line_spacing = CalculateFontLineSpacing(pff);
                }
            }
            
            if (normal_format->border_width < DEFAULT_BORDER_WIDTH)
            {
                border = DEFAULT_BORDER_WIDTH;
            }
            else
            {
                border = normal_format->border_width;
            }

		
/*            pci->colour_map[0] = normal_format->fill_colour;
               pci->colour_map[1] = text_colour;*/

		/*This has to be palette index*/
            pci->colour_map[0] = NearestColourRGBA((UBYTE) ((normal_format->fill_colour>>16)&0xff), (UBYTE)((normal_format->fill_colour>>8)&0xff), (UBYTE)((normal_format->fill_colour)&0xff),(UBYTE)((normal_format->fill_colour>>24)&0xff));
            pci->colour_map[1] = NearestColourRGBA((UBYTE)((text_colour>>16)&0xff), (UBYTE)((text_colour>>8)&0xff),(UBYTE)((text_colour)&0xff),(UBYTE)((text_colour>>24)&0xff));

            if ( type == FT_CHECKBOX )
            {
                bmp_checked = &bmp_checkbox_checked;
                bmp_unchecked = &bmp_checkbox_unchecked;
            }
            else
            {
                bmp_checked = &bmp_radio_checked;
                bmp_unchecked = &bmp_radio_unchecked;
            }
            
            if (line_spacing > (bmp_checked->height + (border * 2)))
            {
                height = line_spacing;
            }
            else
            {
                height = (USHORT)(bmp_checked->height + (border * 2));
            }
            
            cb_obj.width = (USHORT)(bmp_checked->width + (border * 2));
            cb_obj.height = height;
            cb_obj.format = normal_format;
            cb_obj.x_offset = border;
            if (bmp_checked->height > height)
            {
                cb_obj.y_offset = 0;
            }
            else
            {
                cb_obj.y_offset = (height - bmp_checked->height) / 2;
            }
            cb_obj.scale = SF_1_1;
            cb_obj.bm_set = bmp_checked;
            cb_obj.bm_clear = bmp_unchecked;


            cb_obj.cm_set = pci->colour_map;
            cb_obj.cm_clear = pci->colour_map;
            
            pci->obj_tag = AddObject(&cb_obj, normal_format->border_width, IA_TEXT, TT_STRING, 0);
            
            if ( pci->obj_tag != NULL )
            {
                if ( ip_name != NULL )
                {
                    pci->name = (UBYTE *)(pci+1);
                    strcpy( (char *)pci->name, (char *)ip_name );
                }
                else
                {
                    pci->name = NULL;
                }
                if ( ip_value != NULL )
                {
                    pci->value = (UBYTE *)(pci+1);
                    if ( pci->name != NULL)
                    {
                        pci->value += strlen((char *) pci->name ) + 1;
                    }
                    strcpy( (char *)pci->value, (char *)ip_value );
                }
                else
                {
                    pci->value = NULL;
                }
                
                pci->checked_at_start = FF_FLAG_SET(fieldFlags, FF_FLAG_CHECKED);
                pci->form = GetCurrentForm();
                pci->type = type;
                pci->highlighted = FALSE;
                
                APISetCheckBoxState(pci->obj_tag, pci->checked_at_start);
                actobj = AddActobj(pci->obj_tag, pci, &form_checkbox_methods,
                    (UBYTE)((!FF_FLAG_SET(fieldFlags, FF_FLAG_DISABLED) ? 0 : AOFLAG_DISABLED) | AOFLAG_CALL_BROWSER_EVENT_HANDLER_FIRST),
                    FALSE, FALSE);
                FormRegisterControl( (CONTROL_TAG)pci, FormCheckboxHandler, actobj, js_events );
            }
            else
            {
                BROWSER_free( pci );
                pci = NULL;
            }
        }
        else
        {
            Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"CreateCheckControl: pci");
        }
    }
}

/*******************************************************************************
*
*  Function Name : HighlightFormCheckbox
*  Description   : This function is called by the active object manager when
*                  the control recieves focus
*
*  Parameters    : data - pointer to data identifying the checkbox
*  Returns       : Nothing
*
******************************************************************************/
static void HighlightFormCheckbox(void *data)
{
    CHECK_INPUT *pci = data;
    
    if ( pci->obj_tag != NULL )
    {
        SetActiveForm( pci->form );
        pci->highlighted = TRUE;

		/* Fire Javascript onFocus event */
		JavascriptEventHandler( EV_BROWSER_ONFOCUS, NULL);

        /* CQ10278 WG : Firing the JavaScript event handler will cause the
           radio box to be re-drawn.  Because the object highlight for a radio
           box is drawn within the boundaries of the OSD object the highlight
           must be drawn after the onfocus event handler is invoked otherwise
           it will be hidden. */
        HighlightOSDObject(pci->obj_tag);
    }
}

/*******************************************************************************
*
*  Function Name : DehighlightFormCheckbox
*  Description   : This function is called by the active object manager when
*                  the control looses focus
*
*  Parameters    : data - pointer to data identifying the checkbox
*  Returns       : Nothing
*
******************************************************************************/
static void DehighlightFormCheckbox(void *data)
{
    CHECK_INPUT *pci = data;
    
    if ( pci->obj_tag != NULL )
    {
        DehighlightOSDObject(pci->obj_tag);
        SetActiveForm( NULL );
        pci->highlighted = FALSE;

        /* Fire Javascript onBlur event */
        JavascriptEventHandler( EV_BROWSER_ONBLUR, NULL);
    }
}

/*******************************************************************************
*
*  Function Name : DeleteFormCheckbox
*  Description   : This function is called by the active object manager when
*                  the control is being deleted
*
*  Parameters    : data - pointer to data identifying the checkbox
*  Returns       : Nothing
*
******************************************************************************/
static void DeleteFormCheckbox(void *data)
{  
    CHECK_INPUT *pci = data;
    
    BROWSER_free( pci );
}

/*******************************************************************************
*
*  Function Name : EventHdlFormCheckbox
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
static STATUS EventHdlFormCheckbox(void *data, ULONG event, ULONG eventMask, void *payload)
{
    STATUS status;
    CHECK_INPUT *pci = data;
    BOOLEAN state;
    
    switch(event)
    {
        case EV_IR_KEY_SELECT:
        case EV_FP_KEY_SELECT:
            /* HTML4, sec 17.2.1 */
            if ( pci->type == FT_CHECKBOX )
            {
                APIGetCheckBoxState( pci->obj_tag, &state );
                state = (BOOLEAN)!state;
                APISetCheckBoxState( pci->obj_tag, state );
            }
            else
            {
                MessageToForm( pci->form, FM_RADIO_CHECKED, 0, pci->name );
                APISetCheckBoxState( pci->obj_tag, TRUE );
            }
            APIDrawOSDObject(pci->obj_tag, DR_ALL);
            if (pci->highlighted)
            {
                /* Only draw the highlight if this checkbox currently has focus (the check
                   box state can be manipulated by JavaScript, but we don't allways want to 
                   turn the highlight on) */
                HighlightFormCheckbox(pci);
            }
            /* CQ16256 WG : Return status OK to prevent the Browser keypress handler
               from returning STATUS_DEFER_DEFAULT which would cause the event to be
               passed back to the EPG and interactive to be shutdown */
            status = OK;
            break;
        
        default:
            status = ActobjDefaultHandler(data, event, eventMask, payload);
            break;
    }
    
    return status;
}

/*******************************************************************************
*
*  Function Name : FormCheckboxHandler
*  Description   : This function is called by the form manager to send
*                  messages to this control
*
*  Parameters    : control_data  - pointer to data identifying the checkbox
*                  msg           - enum identifying the message
*                  msg_qualifier - Some extra quantiy for the message 
*                                  where required
*                  msg_data      - pointer to message data
*  Returns       : STATUS - OK for success
*
******************************************************************************/
static STATUS FormCheckboxHandler( CONTROL_TAG control_data, FORM_MESSAGE msg, USHORT msg_qualifier, void *msg_data)
{
    ULONG length = 0;
    CHECK_INPUT *pci = (CHECK_INPUT *)control_data;
    BOOLEAN bChecked = FALSE;
    FORM_POST_DATA *formData = NULL;
    STATUS status = OK;
    
    switch( msg )
    {
        case FM_TYPE:
            *((FORM_TYPE *)msg_data) = pci->type;
            break;
        
        case FM_NAME:
            *((UBYTE **)msg_data) = pci->name;
            break;
        
        case FM_VALUE:
            if ( msg_qualifier == FALSE )
            {
                *((UBYTE **)msg_data) = pci->value;
            }
            break;
        
        case FM_CHECK:
            if ( msg_qualifier == FALSE )
            {
                APIGetCheckBoxState( pci->obj_tag, (BOOLEAN *)msg_data );
            }
            else
            {
                if ( pci->type == FT_RADIO )
                {
                    MessageToForm( pci->form, FM_RADIO_CHECKED, 0, pci->name );
                    UpdateCheckbox(pci, TRUE);
                }
                else
                {
                    UpdateCheckbox(pci, *(BOOLEAN *)msg_data);
                }
            }
            break;
        
        case FM_DEFAULT:
            *(BOOLEAN *)msg_data = pci->checked_at_start;
            break;
        
        case FM_SUBMIT:
        
        /* HTML sec 17.13.2 : only check boxes and radio buttons with a name and 
            that are ON are submitted */
            if (pci->name && *(pci->name))
            {
                if (APIGetCheckBoxState( pci->obj_tag, &bChecked) == OK)
                {
                    if (bChecked)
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
                            length = URLEncodeString(pci->name, formData->dataPtr);
                            formData->dataPtr += length;
                        
                            *(formData->dataPtr)++ = '=';
                        
                            /* Fill in the field value */
                            if (pci->value && *(pci->value))
                            {
                                length = URLEncodeString(pci->value, formData->dataPtr);
                                formData->dataPtr += length;
                            }
                            else
                            {
                                /* Use default field value */
                                strcat((char *)formData->data, DEFAULT_CHECKBOX_VALUE);
                                formData->dataPtr += strlen(DEFAULT_CHECKBOX_VALUE);
                            }
                        }
                        else
                        {
                            status = ERROR;
                        }
                    }
                }
            }
            break;
        
        case FM_QUERY_SUBMIT_LENGTH:
        
            /* Need a name to submit the value */
            if (pci->name && *(pci->name))
            {
                if (APIGetCheckBoxState(pci->obj_tag, &bChecked) == OK)
                {
                    if (bChecked)
                    {
                        length = GetURLEncodedLength(pci->name);
                    
                        /* If the field has a value */
                        if (pci->value && *(pci->value))
                        {
                            length += GetURLEncodedLength(pci->value);
                        }
                        /* Otherwise use the default value */
                        else
                        {
                            length += GetURLEncodedLength((UBYTE *)DEFAULT_CHECKBOX_VALUE);
                        }
                    
                        /* Will need both & and = if other fields proceed
                        this field, otherwise will just need a = to
                        seperate the field name and value */
                        length += (*((ULONG *)msg_data)) ? 2 : 1;
                    
                        /* Update data length */
                        *((ULONG *)msg_data) += length;
                    }
                }
            }
            break;
        
        case FM_RADIO_CHECKED:

            /* CQ11223 WG : Check that our check box has a name and we have been supplied a name
               before we do a string comparison */
            if ((pci->name != NULL) && (msg_data != NULL))
            {
                if ( (pci->type == FT_RADIO) &&
                    (strcmp( (char *)pci->name, (char *)msg_data ) == 0) )
                {
                    UpdateCheckbox(pci, FALSE);
                }
            }
            break;
        
        case FM_RESET:
            {
                UpdateCheckbox(pci, pci->checked_at_start);
            }
            break;
        
        case FM_CLICK:
            EventHdlFormCheckbox( control_data, EV_IR_KEY_SELECT, EVENT_MASK_NONE, NULL);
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

/*******************************************************************************
*
*  Function Name : UpdateCheckbox
*  Description   : This function updates the value of the checkbox object
*                          
*  Parameters    : pci    - pointer to control data
*                  bCheck  - set check
*                  
*  Returns       : STATUS
*
******************************************************************************/
static STATUS UpdateCheckbox(CHECK_INPUT *pci, BOOLEAN bCheck)
{
    STATUS status;
    
    status = APISetCheckBoxState( pci->obj_tag, bCheck );
    status |= APIDrawOSDObject( pci->obj_tag, DR_ALL);
    
    return(status);
}

#endif /* FORMS_INCLUDED */
