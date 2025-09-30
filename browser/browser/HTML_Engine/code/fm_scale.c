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
*  File Name           :  fm_scale.c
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
*  $Revision:   1.37.1.0  $$Author:   sujayb  $$Date:   Feb 09 2007 10:23:40  $
*
******************************************************************************/

#include <string.h>

#include "brow_cfg.h"

#if defined(FORMS_INCLUDED) && defined(SCALE_FORM_ELEMENTS_SUPPORTED)

#include "type.h"
#include "apitype.h"
#include "apievent.h"
#include "apiofs.h"
#include "apigui.h"
#include "apigui32.h"

#include "jsapi.h"

#include "brow_lib.h"

#include "browser.h"
#include "contobj.h"
#include "frame.h"
#include "actobj.h"
#include "htmltag.h"
#include "events.h"
#include "form.h"
#include "eventhdl.h"
#include "css.h"
#include "table.h"

/* Note this actually handles password and text and text area form items */

#define DEFAULT_SIZE                200
#define MAX_HORIZONTAL_SIZE         700
#define MAX_VERTICAL_SIZE           500
#define SHORTSIDE_DIVIDER           20
#define SHORTSIDE_MAX               25
#define SHORTSIDE_MIN               10
#define ACTIVE_MARK_WIDTH           3
#define INACTIVE_MARK_WIDTH         2
#define SHORTSIDE(size)             ((((size)/SHORTSIDE_DIVIDER)<SHORTSIDE_MAX) ? ((((size)/SHORTSIDE_DIVIDER)>SHORTSIDE_MIN) ? ((size)/SHORTSIDE_DIVIDER) : SHORTSIDE_MIN) : SHORTSIDE_MAX)

typedef struct _scale_input {
    TAG obj_tag;
    UBYTE *name;
    USHORT current_value;
    USHORT initial_value;
    USHORT min;
    USHORT max;
    USHORT size;
    FORM_TAG form;
} SCALE_INPUT;

static USHORT value_when_focused; /* The value of the current scale as it recieved focus */

static void HighlightFormScale(TAG obj_tag);
static void DehighlightFormScale(TAG obj_tag);
static void DeleteFormScale(TAG obj_tag);
static STATUS EventHdlFormScale(TAG obj_tag, ULONG event, ULONG eventMask, void *payload);
static STATUS FormScaleHandler( CONTROL_TAG control_data, FORM_MESSAGE msg, USHORT msg_qualifier, void *msg_data);
static USHORT ValueToScale( SCALE_INPUT *psi, USHORT value );
static STATUS UpdateScale(SCALE_INPUT *psi);

static const ACTOBJ_METHODS form_scale_methods = { HighlightFormScale, DehighlightFormScale, DeleteFormScale, EventHdlFormScale };


/*******************************************************************************
*
*  Function Name : CreateScale
*  Description   : Generic creation function
*
*  Parameters    : name       - control name
*                  value      - initial value
*                  min        - Scale minimum
*                  max        - Scale maximum
*                  horizontal - Set for a horizontal scale
*                  scroll     - Set for a scroll scale else you get a progress scale
*                  disabled   - Set if the item is disabled
*                  js_events - pointer to captured events for this object
*  Returns       : STATUS
*
******************************************************************************/
STATUS CreateScale(UBYTE *name, USHORT size, USHORT value, USHORT min, USHORT max, BOOLEAN horizontal, BOOLEAN scroll, BOOLEAN disabled, JAVASCRIPT_CAPTURED_EVENTS *js_events )
{
    OSDOBJSCALE_TRUECOLOUR_C scale_obj = { OSDOBJ_TYPE_LINEAR_SCALE_TRUECOLOUR};
    OSDOBJFORMAT_TRUECOLOUR*normal_format;
    SCALE_INPUT *psi = NULL;
    ACTOBJ *actobj;
    USHORT length;
    FRAME *frame;
    ULONG text_colour;
    
    MessageToForm( GetCurrentForm(), FM_FRAME, 0, &frame);
    
    if ( GetCurrentForm() != NULL )
    {
        length = sizeof(SCALE_INPUT);
        if ( name != NULL )
        {
            length += (USHORT)(strlen((char *) name ) + 1);
        }
        psi = (SCALE_INPUT *)BROWSER_malloc(length);
        if (psi)
        {
            normal_format = GetCurrentObjectFormat();
            GetCurrentTextPointSizeAndColour(NULL, &text_colour);
            
            if (size == 0 )
            {
                size = DEFAULT_SIZE;
            }
            
            if ( horizontal != FALSE )
            {
                if ( size > MAX_HORIZONTAL_SIZE )
                {
                    size = MAX_HORIZONTAL_SIZE;
                }
                scale_obj.width  = size;
                scale_obj.height = SHORTSIDE( size );
            }
            else
            {
                if ( size > MAX_VERTICAL_SIZE )
                {
                    size = MAX_VERTICAL_SIZE;
                }
                scale_obj.width  = SHORTSIDE( size );
                scale_obj.height = size;
            }
            
            scale_obj.format = normal_format;
            scale_obj.colour1 = frame->bg_colour;
            scale_obj.colour2 = text_colour;
            scale_obj.period = (ACTIVE_MARK_WIDTH+1);
            scale_obj.act_mark_wid   = ACTIVE_MARK_WIDTH;
            scale_obj.inact_mark_wid = INACTIVE_MARK_WIDTH;
            
            switch( ( horizontal == 0 ? 0x02 : 0x00 ) | ( scroll == 0 ? 0x01 : 0x00 ) )
            {
                case 0x00: 
                    scale_obj.pattern = LIN_SCL_H_SCROLL; 
                    break; 
                case 0x01: 
                    scale_obj.pattern = LIN_SCL_H_PROG;   
                    break;
                case 0x02: 
                    scale_obj.pattern = LIN_SCL_V_SCROLL; 
                    break;
                case 0x03: 
                    scale_obj.pattern = LIN_SCL_V_PROG;   
                    break;
                default: 
                    break;
            }
            
            psi->obj_tag = AddObject(&scale_obj, normal_format->border_width, IA_TEXT, TT_STRING, 0);
            
            if( psi->obj_tag != NULL )
            {
                if ( name != NULL )
                {
                    psi->name = (UBYTE *)( psi + 1 );
                    strcpy( (char *)psi->name,  (char *)name );
                }
                psi->min = min;
                psi->max = max;
                psi->size = size;
                psi->form = GetCurrentForm( );
                psi->current_value = psi->initial_value = value;
                APISetScale( psi->obj_tag, ValueToScale( psi, value ));
                
                actobj = AddActobj( psi->obj_tag, psi, &form_scale_methods, 
                    (UBYTE)((disabled != FALSE) ? AOFLAG_DISABLED : 0), FALSE, FALSE );
                FormRegisterControl( (CONTROL_TAG)psi, FormScaleHandler, actobj, js_events );
            }
            else
            {
                BROWSER_free(psi);
                psi = NULL;
            }
        }
        else
        {
            Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"CreateScale: psi");
        }
    }
    
    return OK;
}

/*******************************************************************************
*
*  Function Name : HighlightFormScale
*  Description   : This function is called by the active object manager when
*                  the control recieves focus
*
*  Parameters    : data - pointer to data identifying the checkbox
*  Returns       : Nothing
*
******************************************************************************/
static void HighlightFormScale(void *data)
{
    SCALE_INPUT *psi = data;
    
    if( psi->obj_tag != NULL )
    {
        HighlightOSDObject(psi->obj_tag);
        SetActiveForm( psi->form );
        value_when_focused = psi->current_value;
        /* Fire Javascript onFocus event */
        JavascriptEventHandler( EV_BROWSER_ONFOCUS, NULL);
    }
}

/*******************************************************************************
*
*  Function Name : DehighlightFormScale
*  Description   : This function is called by the active object manager when
*                  the control looses focus
*
*  Parameters    : data - pointer to data identifying the checkbox
*  Returns       : Nothing
*
******************************************************************************/
static void DehighlightFormScale(void *data)
{
    SCALE_INPUT *psi = data;
    
    if( psi->obj_tag != NULL )
    {
        DehighlightOSDObject(psi->obj_tag);
        SetActiveForm( NULL );
        if ( value_when_focused != psi->current_value )
        {
            /* Fire Javascript onChange event */
            JavascriptEventHandler( EV_BROWSER_ONCHANGE, NULL);
        }
        /* Fire Javascript onBlur event */
        JavascriptEventHandler( EV_BROWSER_ONBLUR, NULL);
    }
}

/*******************************************************************************
*
*  Function Name : DeleteFormScale
*  Description   : This function is called by the active object manager when
*                  the control is being deleted
*
*  Parameters    : data - pointer to data identifying the checkbox
*  Returns       : Nothing
*
******************************************************************************/
static void DeleteFormScale(void *data)
{  
    SCALE_INPUT *psi = data;
    
    BROWSER_free( psi );
}

/*******************************************************************************
*
*  Function Name : EventHdlFormScale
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
static STATUS EventHdlFormScale(void *data, ULONG event, ULONG eventMask, void *payload)
{
    SCALE_INPUT *psi = data;
    STATUS status=STATUS_CONTINUE;
    
    switch( event )
    {
        case EV_IR_KEY_LEFT:
        case EV_FP_KEY_LEFT:
            if ( psi->current_value > psi->min )
            {
                psi->current_value--;
                UpdateScale(psi);
            }
            break;
        
        case EV_IR_KEY_RIGHT:
        case EV_FP_KEY_RIGHT:
            if ( psi->current_value < psi->max )
            {
                psi->current_value++;
                UpdateScale(psi);
            }
            break;
        
        default:
            status = ActobjDefaultHandler( data, event, eventMask, payload );
            break;
    }
    
    return status;
}

/*******************************************************************************
*
*  Function Name : FormScaleHandler
*  Description   : This function is called by the form manager when the
*                  control had recieved an event
*                          
*  Parameters    : control_data  - pointer to data identifying the control
*                  msg           - enum identifying the message
*                  msg_qualifier - Some extra quantiy for the message 
*                                  where required
*                  msg_data      - pointer to message data
*  Returns       : STATUS - OK for sucessful
*
******************************************************************************/
static STATUS FormScaleHandler( CONTROL_TAG control_data, FORM_MESSAGE msg, USHORT msg_qualifier, void *msg_data)
{
    ULONG length = 0;
    SCALE_INPUT *psi = (SCALE_INPUT *)control_data;
    UBYTE szText[10] = "";
    FORM_POST_DATA *formData = NULL;
    STATUS status = OK;
    
    switch( msg )
    {
        case FM_TYPE:
            *((FORM_TYPE *)msg_data) = FT_SCALE;
            break;
        
        case FM_NAME:
            *((UBYTE **)msg_data) = psi->name;
            break;
        
        case FM_VALUE:
            if ( msg_qualifier == FALSE )
            {
                *((USHORT *)msg_data) = psi->current_value;
            }
            else
            {
                psi->current_value = *((USHORT *)msg_data);
                UpdateScale(psi);
            }
            break;
        
        case FM_DEFAULT:
            *((USHORT *)msg_data) = psi->initial_value;
            break;
        
        case FM_MINVALUE:
            if ( msg_qualifier == FALSE )
            {
                *((USHORT *)msg_data) = psi->min;
            }
            else
            {
                psi->min = *((USHORT *)msg_data);
                UpdateScale(psi);
            }
            break;
        
        case FM_MAXVALUE:
            if ( msg_qualifier == FALSE )
            {
                *((USHORT *)msg_data) = psi->max;
            }
            else
            {
                psi->max = *((USHORT *)msg_data);
                UpdateScale(psi);
            }
            break;
        
        case FM_SUBMIT:
        
            /* HTML4 sec 17.13.2 */
            if (psi->name && *(psi->name))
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
                    length = URLEncodeString(psi->name, formData->dataPtr);
                    formData->dataPtr += length;
                
                    *(formData->dataPtr)++ = '=';
                
                    /* Convert psi->current_value to a string */
                    APISprintf (0, szText, (const UBYTE *)"%d", psi->current_value);
                
                    /* Don't need to encode this as it is a number */
                    strcat((char *)formData->data, (char *)szText);
                    formData->dataPtr += strlen((char *)szText);
                }
                else
                {
                    status = ERROR;
                }
            }
            break;
        
        case FM_QUERY_SUBMIT_LENGTH:
        
            /* Need a name to submit the value */
            if (psi->name && *(psi->name))
            {
                length = GetURLEncodedLength(psi->name);
            
                /* psi->current_value is an USHORT. Calculate how many chars
                needed to store this value in a string */
                APISprintf (0, szText, (const UBYTE *)"%d", psi->current_value);
            
                /* Don't need to encode this as it is a number */
                length += strlen((char *)szText);
            
                /* Will need both & and = if other fields proceed
                this field, otherwise will just need a = to
                seperate the field name and value */
                length += (*((ULONG *)msg_data)) ? 2 : 1;
            
                *((ULONG *)msg_data) += length;
            }
            break;
        
        case FM_RESET:
            psi->current_value = psi->initial_value;
            UpdateScale(psi);
            break;
        
        case FM_FOCUS:
            SetActobj( control_data );
            break;
        
        case FM_BLUR:
            ClearActobj( control_data );
            break;
        
        default:
            status = FE_MESSAGE_NOT_HANDLED;
            break;
    }
    
    return status;
}

/*******************************************************************************
*
*  Function Name : ValueToScale
*  Description   : This function converts from the current value to the 
*                  osd object value
*                          
*  Parameters    : psi    - pointer to control data
*                  value  - value to set scale to
*  Returns       : USHORT - osd object value
*
******************************************************************************/
static USHORT ValueToScale( SCALE_INPUT *psi, USHORT value )
{
    USHORT ret;
    
    if ( value <= psi->min )
    {
        value = psi->min;
        ret = 0;
    }
    else if ( value >= psi->max )
    {
        value = psi->max;
        ret = psi->size;
    }
    else
    {
        ret = (USHORT)(((LONG)value - psi->min) * (psi->size) / (psi->max - psi->min));
    }
    
    return ret;
}

/*******************************************************************************
*
*  Function Name : UpdateScale
*  Description   : This function updates the value of the scale object
*                          
*  Parameters    : psi    - pointer to control data
*                  
*  Returns       : STATUS
*
******************************************************************************/
static STATUS UpdateScale(SCALE_INPUT *psi)
{
    STATUS status;
    
    status = APISetScale( psi->obj_tag, ValueToScale( psi, psi->current_value ));
    status |= APIDrawOSDObject( psi->obj_tag, DR_ALL );
    
    return status;
}

#endif /* FORMS_INCLUDED && SCALE_FORM_ELEMENTS_SUPPORTED */
