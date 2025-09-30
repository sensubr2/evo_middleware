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
*  File Name           :  form.c
*  Author              :  
*  Originated          :  Peter Rogers
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.52  $$Author:   gibsonw  $$Date:   Oct 26 2004 16:26:58  $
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

#include "jsapi.h"

#include "brow_lib.h"

#include "frame.h"
#include "browser.h"
#include "actobj.h"
#include "page.h"
#include "events.h"
#include "form.h"
#include "jsform.h"
#include "javascr.h"
#include "eventhdl.h"

/* HTML 4.0 Specification, section 17.13.1 */
#define QUERY_STRING_DATA_SEPERATOR     ('?')

typedef struct _control_data {
   CONTROL_TAG data;
   STATUS (*handler)( CONTROL_TAG, FORM_MESSAGE, USHORT, void *);
   JAVASCRIPT_CAPTURED_EVENTS *javascriptCapturedEvents;
} CONTROL_DATA;

typedef struct _form_data {
   FRAME *frame;
   UBYTE *name;
   UBYTE *action;
   UBYTE *target;
   USHORT no_controls;
   CONTROL_DATA *control;
   JSObject *jsObject;
   JAVASCRIPT_CAPTURED_EVENTS *javascriptCapturedEvents;
   BOOLEAN bUseGetMethod;
} FORM_DATA;

static FORM_DATA *current_form = NULL;
static FORM_DATA *active_form = NULL;

static void DeleteForm( void *data );
static void MessageToAllControls( FORM_DATA *form, FORM_MESSAGE message, USHORT msg_qualifier, void *msg_data );
static void SubmitForm( FORM_DATA *form );

static const ACTOBJ_METHODS form_methods = { NULL, NULL, DeleteForm, NULL };


/*******************************************************************************
*
*  Function Name : CreateForm
*  Description   : This function creates a form.  It fails if we are already
*                  in the process of creating a form
*
*  Parameters    : form_action   - pointer to URL to go to when form is submitted
*                  form_name     - name of the form
*                  form_target   - target HTML frame
*                  bUseGetMethod - flag denoting use of the GET method of data
*                                  transfer; if set to false the POST method
*                                  of data transfer will be used
*                  javascriptCapturedEvents - JavaScript events to capture
*  Returns       : Nothing
*
******************************************************************************/
STATUS CreateForm(FRAME *frame, UBYTE *form_action, UBYTE *form_name, UBYTE *form_target,
                  BOOLEAN bUseGetMethod, JAVASCRIPT_CAPTURED_EVENTS *javascriptCapturedEvents)
{
    USHORT length;
    ACTOBJ *form_act_obj;
    UBYTE fullFormAction[MAX_HREF+1]={0};
    UBYTE *tmpPtr = NULL;
    USHORT actionLength = 0;
    
    if (current_form == NULL)
    {
        if ( form_action   == NULL &&
            frame->szSrc  != NULL &&
            *frame->szSrc != '\0'    )
        {
            form_action = frame->szSrc;
        }
        
        length = sizeof(FORM_DATA);
        if ( form_action != NULL )
        {
            ResolveURL(frame, form_action, fullFormAction);
            
            /* If we are using the GET method of data transfer then ignore any characters
               after and including the ? character within an action URI.  This data must
               not be sent when the form is submitted. */
            if (bUseGetMethod)
            {
                tmpPtr = (UBYTE *)strchr((char *)fullFormAction, QUERY_STRING_DATA_SEPERATOR);
            }

            actionLength = (tmpPtr != NULL) ? (USHORT)(tmpPtr - fullFormAction) : (USHORT)strlen((char *)fullFormAction);
            length += actionLength + 1;
        }
        if ( form_name != NULL )
        {
            length += (USHORT)strlen((char *) form_name ) + 1;
        }
        if ( form_target != NULL )
        {
            length += (USHORT)strlen((char *) form_target ) + 1;
        }
        
        current_form = (FORM_DATA *)BROWSER_malloc( length );
        if (current_form)
        {
            memset(current_form, 0, sizeof(FORM_DATA));
        }
        else
        {
            Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"CreateForm: current_form");
            return ERROR;
        }
        
        current_form->no_controls = 0;
        if (form_action)
        {
            current_form->action = (UBYTE *)(current_form + 1);
            if (actionLength > 0)
            {
                strncpy((char *)current_form->action, (char *)fullFormAction, actionLength);
                current_form->action[actionLength] = '\0';
            }
        }
        if (form_name)
        {
            current_form->name = (UBYTE *)(current_form + 1);
            if ( current_form->action )
            {
                current_form->name += strlen((char *) current_form->action ) + 1;
            }
            strcpy( (char *)current_form->name, (char *)form_name );
        }
        if (form_target)
        {
            current_form->target = (UBYTE *)(current_form + 1);
            if ( current_form->action )
            {
                current_form->target += strlen((char *) current_form->action ) + 1;
            }
            if ( form_name )
            {
                current_form->target += strlen((char *) form_name ) + 1;
            }
            strcpy( (char *)current_form->target, (char *)form_target );
        }
        current_form->frame = frame;

        /* Fill in the method of data transfer */
        current_form->bUseGetMethod = bUseGetMethod;

        current_form->javascriptCapturedEvents = javascriptCapturedEvents;
        
        form_act_obj = AddActobj( NULL, current_form, &form_methods, AOFLAG_DISABLED, FALSE, FALSE);
        
        if (g_JavascriptContext)
        {
            /* Create a JS form object */
            form_act_obj->jsObject = AddJSFormObject( g_JavascriptContext, frame, current_form->name, current_form->action, current_form->target, (FORM_TAG)current_form );
            if (form_act_obj->jsObject)
            {
                JS_AddRoot( g_JavascriptContext, &form_act_obj->jsObject );
                
                CompileBrowserCapturedEvents( g_JavascriptContext, form_act_obj->jsObject, javascriptCapturedEvents );
                current_form->jsObject = form_act_obj->jsObject;
            }
        }
    }
#ifdef REPORT_WARNINGS
	else
	{
		/* CQ5495 - report warning on nested forms as we don't currently support them */
		Browser_ReportWarning("Nested FORM elements not supported\n");
	}
#endif
    
    return OK;
}

/*******************************************************************************
*
*  Function Name : EndForm
*  Description   : This function is called when wqe have finished creating 
*                  the form.  This indicates that the form is compelete and
*                  that there are no more controls
*
*  Parameters    : None
*  Returns       : Nothing
*
******************************************************************************/
STATUS EndForm(void)
{
    if (current_form != NULL)
    {
        /* the list is deleted by the active object manager! 
        ** CleanUpLists( );
        */
        current_form = NULL;
    }
    
    return OK;
}

/*******************************************************************************
*
*  Function Name : FormRegisiterControl
*  Description   : This function is used to register a control as part of the
*                  form we are currently creating
*
*  Parameters    : control_data - Pointer to control data
*                  handler      - Pointer to function to handle messages 
*                                 to control
*  Returns       : Nothing
*
******************************************************************************/
STATUS FormRegisterControl( CONTROL_TAG control_data, 
                           STATUS (*handler)( CONTROL_TAG, FORM_MESSAGE, USHORT, void *),
                           ACTOBJ *control_act_obj,
                           JAVASCRIPT_CAPTURED_EVENTS *javascriptCapturedEvents)
{
    CONTROL_DATA *cd;
    STATUS status = FE_NOT_IN_FORM;
    
    if (current_form != NULL)
    {
        if (current_form->no_controls == 0)
        {
            current_form->control = BROWSER_malloc( sizeof( CONTROL_DATA ) );
        }
        else
        {
            current_form->control = BROWSER_realloc( current_form->control, sizeof( CONTROL_DATA ) * ( current_form->no_controls + 1 ) );
        }
        
        cd = &current_form->control[ current_form->no_controls];
        cd->data = control_data;
        cd->handler = handler;
        cd->javascriptCapturedEvents = javascriptCapturedEvents;
        current_form->no_controls++;
        
        if (g_JavascriptContext)
        {
            /* Create a JS link object (actually a location object) */
            control_act_obj->jsObject = AddJSControlObject( g_JavascriptContext, current_form->frame, 
                current_form->name, 
                (FORM_TAG)current_form, 
                (USHORT)(current_form->no_controls-1));
            
            if (control_act_obj->jsObject)
            {
                JS_AddRoot( g_JavascriptContext, &control_act_obj->jsObject );
                
                CompileBrowserCapturedEvents( g_JavascriptContext, control_act_obj->jsObject, javascriptCapturedEvents );
            }
        }
        
        status = OK;
    }
    
    return status;
}

/*******************************************************************************
*
*  Function Name : GetCurrentForm
*  Description   : This function returns a pointer to the data for the current
*                  form
*
*  Parameters    : None
*  Returns       : FORM_TAG - pointer to current form data
*
******************************************************************************/
FORM_TAG GetCurrentForm(void)
{
    return( (FORM_TAG)current_form );
}

/*******************************************************************************
*
*  Function Name : DeleteForm
*  Description   : This function is called by the active object handlers to
*                  delete the form identified by data
*
*  Parameters    : data - pointer to the form data to delete
*  Returns       : Nothing
*
******************************************************************************/
static void DeleteForm( void *data )
{
    FORM_DATA *form = data;
    
    if ( form->no_controls != 0 )
    {
        USHORT cix;
        for (cix=0; cix<form->no_controls; cix++)
        {
            if (form->control[cix].javascriptCapturedEvents)
            {
                /* Clear the list of events */
                ClearJavascriptCapturedEventsList(form->control[cix].javascriptCapturedEvents);
                form->control[cix].javascriptCapturedEvents = NULL;
            }
        }
        BROWSER_free( form->control );
        form->control = NULL;
    }
    if (form->javascriptCapturedEvents)
    {
        ClearJavascriptCapturedEventsList(form->javascriptCapturedEvents);
        form->javascriptCapturedEvents = NULL;
    }
    BROWSER_free( form );
    active_form = NULL;
}

/*******************************************************************************
*
*  Function Name : StringToDynamicMemory
*  Description   : This function allocates enough memory to hold the given
*                  string and returns a pointer to it.
*
*  Parameters    : string - the string to place in memory
*  Returns       : UBYTE * - pointer to the memory containting the string
*
******************************************************************************/
UBYTE *StringToDynamicMemory( const UBYTE *string )
{
    UBYTE *mem;
    
    if (string != NULL)
    {
        mem = BROWSER_malloc( strlen((char *) string ) + 1 );
        if ( mem  != NULL )
        {
            strcpy( (char *)mem, (char *)string );
        }
    }
    else
    {
        mem = NULL;
    }
    
    return mem;
}

/*******************************************************************************
*
*  Function Name : MessageToForm
*  Description   : This function sends a message to a form
*
*  Parameters    : form_data    - pointer to form data to who the messaage 
*                                 will be sent
*                  message      - Message to send
*                  msg_data - pointer to data that is part of message
*  Returns       : Nothing
*
******************************************************************************/
STATUS MessageToForm( FORM_TAG form_data, FORM_MESSAGE message, USHORT msg_qualifier, void *msg_data )
{
    STATUS status = OK;
    
    if (form_data)
    {
        switch(message)
        {
            case FM_RESET:
                MessageToAllControls( (FORM_DATA *)form_data, message, msg_qualifier, msg_data );
                break;
            
            case FM_RADIO_CHECKED:
                MessageToAllControls( (FORM_DATA *)form_data, message, msg_qualifier, msg_data );
                break;
            
            case FM_SUBMIT:
                SubmitForm( (FORM_DATA *)form_data );
                break;
            
            case FM_FRAME:
                *((FRAME **)msg_data) = ((FORM_DATA *)form_data)->frame;
                break;
            
            case FM_NAME:
                *((UBYTE **)msg_data) = ((FORM_DATA *)form_data)->name;
                break;
            
            case FM_ACTION:
                *((UBYTE **)msg_data) = ((FORM_DATA *)form_data)->action;
                break;
            
            case FM_TARGET:
                *((UBYTE **)msg_data) = ((FORM_DATA *)form_data)->target;
                break;

            case FM_DISPLAY_INITIAL_VALUE:
                MessageToAllControls( (FORM_DATA *)form_data, message, msg_qualifier, msg_data );
                break;

            default:
                status = FE_MESSAGE_NOT_HANDLED;
                break;
        }
    }
    
    return status;
}

/*******************************************************************************
*
*  Function Name : MessageToAllControls
*  Description   : This function sends a message to all the controls on the form
*
*  Parameters    : form_data    - pointer to form data to whose controls the messaage 
*                                 will be sent
*                  message      - Message to send to controls
*                  msg_data - pointer to data that is part of message
*  Returns       : Nothing
*
******************************************************************************/
static void MessageToAllControls( FORM_DATA *form, FORM_MESSAGE message, USHORT msg_qualifier, void *msg_data )
{
    USHORT cix;
    
    for (cix=0; cix<form->no_controls; cix++)
    {
        if ( form->control[cix].handler != NULL )
        {
            (void)(*form->control[cix].handler)( form->control[cix].data, message, msg_qualifier, msg_data );
        }
    }
}

/*******************************************************************************
*
*  Function Name : MessageToControl
*  Description   : This function sends a message to all the controls on the form
*
*  Parameters    : form_data    - pointer to form data to whose controls the messaage 
*                                 will be sent
*                  cix          - Index of control that will be receiving the message
*                  message      - Message to send to controls
*                  msg_data - pointer to data that is part of message
*  Returns       : Nothing
*
******************************************************************************/
STATUS MessageToControl( FORM_TAG form_data, USHORT cix, FORM_MESSAGE message, USHORT msg_qualifier, void *msg_data )
{
    FORM_DATA *form = (FORM_DATA *)form_data;
    STATUS status;
    
    if (cix<form->no_controls)
    {
        if ( form->control[cix].handler != NULL )
        {
            status = (*form->control[cix].handler)( form->control[cix].data, message, msg_qualifier, msg_data );
        }
        else
        {
            status = FE_MESSAGE_NOT_HANDLED;
        }
    }
    else
    {
        status = FE_UNKNOWN_CONTROL;
    }
    
    return status;
}

/*******************************************************************************
*
*  Function Name : EventHdlForm
*  Description   : This function is called by the active object manager when
*                  the form has recieved events
*
*  Parameters    : data      - pointer to data identifying the checkbox
*                  event     - event we are recieving
*                  eventMask - The mask for this event type
*                  payload   - Pointer to the event payload
*  Returns       : STATUS
*
******************************************************************************/
STATUS FormEvent(ULONG event, ULONG eventMask, void *payload)
{
    if ( active_form != NULL )
    {
        if ( event == EV_BROWSER_ONRESET )
        {
            MessageToForm( (FORM_TAG)active_form, FM_RESET, 0, NULL );
        }
        else if ( event == EV_BROWSER_ONSUBMIT )
        {
            MessageToForm( (FORM_TAG)active_form, FM_SUBMIT, 0, NULL );
        }
    }
    
    return OK;
}

/*******************************************************************************
*
*  Function Name : SetActiveForm
*  Description   : This function sets the active form
*
*  Parameters    : data - pointer to form that is active
*  Returns       : Nothing
*
******************************************************************************/
void SetActiveForm( FORM_TAG form )
{
    active_form = (FORM_DATA *)form;
}

/*******************************************************************************
*
*  Function Name : GetActiveFormJSObject
*  Description   : This function returns the jsObject of the active form
*
*  Parameters    : None
*  Returns       : jsObject of active form
*
******************************************************************************/
JSObject *GetActiveFormJSObject( void )
{
    if ( active_form )
    {
        return active_form->jsObject;
    }
    else
    {
        return NULL;
    }
}

/*******************************************************************************
*
*  Function Name : GetActiveFormFrame
*  Description   : This function returns the frame of the active form
*
*  Parameters    : None
*  Returns       : frame of active form
*
******************************************************************************/
FRAME *GetActiveFormFrame( void )
{
    if ( active_form )
    {
        return active_form->frame;
    }
    else
    {
        return NULL;
    }
}
/*******************************************************************************
*
*  Function Name : SubmitForm
*  Description   : This function creates the url that we wish to continue to
*
*  Parameters    : data pointer to form data to submit
*  Returns       : Nothing
*
******************************************************************************/
static void SubmitForm(FORM_DATA *form)
{
    ULONG length = 0;
    ULONG dataSize = 0;
    FORM_POST_DATA *formData = NULL;
    UBYTE *szGetActionURI = NULL;
    UBYTE *szTargetFrame = NULL;
    FRAME *targetFrame = NULL;
    OBJ_TAG tag;

    if (form)
    {
        /* Determine the length of the buffer to allocate for form data
        by querying the length of data to be submitted */
        MessageToAllControls(form, FM_QUERY_SUBMIT_LENGTH, 0, &dataSize);
    
        /* If form data will be sent*/
        if (dataSize)
        {
            /* Allocate memory for a structure to hold this data */
            formData = BROWSER_malloc(sizeof(FORM_POST_DATA));
        
            if (formData)
            {
                /* Allocate memory for text buffer to hold form data */
                formData->data = BROWSER_malloc((size_t)dataSize + 1);
            
                if (formData->data)
                {
                    /* Initialise text buffer */
                    memset(formData->data, 0, (size_t)dataSize + 1);
                
                    /* Point data pointer to start of text buffer */
                    formData->dataPtr = formData->data;
                
                    /* Allow form elements to fill in form data */
                    MessageToAllControls(form, FM_SUBMIT, 0, formData);
                }
                else
                {
                    Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"SubmitForm: formData->data");
                }
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"SubmitForm: formData");
            }
        }

        /* CQ7246 WG : If there is a target frame name available then use this
           to specify which frame the resulting page should be displayed in.
           Otherwise use the frame reference for this form. */
        if (form->target != NULL)
        {
            szTargetFrame = form->target;
        }
        else
        {
            targetFrame = form->frame;
        }

        /* Send data using the GET method of data transfer */
        if (form->bUseGetMethod)
        {
            /* If we have form data to submit */
            if (formData && formData->data)
            {
                length = strlen((char *)form->action);
                length += strlen((char *)formData->data);

                /* Must allow for the ? character which seperates the
                   form data from the URI */
                szGetActionURI = BROWSER_malloc((size_t)length + 2);

                if (szGetActionURI)
                {
                    memset(szGetActionURI, 0, (size_t)length + 2);

                    strcat((char *)szGetActionURI, (char *)form->action);
                    strcat((char *)szGetActionURI, "?");
                    strcat((char *)szGetActionURI, (char *)formData->data);

                    GoToNewPage(szGetActionURI, targetFrame, szTargetFrame, TRUE);

                    BROWSER_free(szGetActionURI);
                }
            }
            /* Otherwise no data will be submitted */
            else
            {
                GoToNewPage(form->action, targetFrame, szTargetFrame, TRUE);
            }
        }
        /* Otherwise use the POST method of data transfer */
        else
        {
            /* If we successfully posted the data */
            if (APIOfsPostData(form->action,
                (formData && formData->data) ? dataSize : 0,
                (formData && formData->data) ? formData->data : NULL, &tag) == OK)
            {
                /* Inform the browser that a new page is to be loaded, but NOT to request
                the content for it, as this comes from the OFS. This makes sure that the
                history etc is correct. */
                GoToNewPageNoRequest (form->action, targetFrame, szTargetFrame, TRUE, tag);
            }
            /* Otherwise we failed... probably an invalid URI */
            else
            {
#ifdef REPORT_WARNINGS
                Browser_ReportWarning("Failed to POST form data\n");
#endif
            }
        }

        /* Free any form data */
        if (formData)
        {
            if (formData->data)
            {
                BROWSER_free(formData->data);
                formData->data = NULL;
            }

            BROWSER_free(formData);
            formData = NULL;
        }
    }
}

#endif /* FORMS_INCLUDED */
