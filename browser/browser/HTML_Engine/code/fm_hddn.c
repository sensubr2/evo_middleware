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
*  File Name           :  fm_hddn.c
*  Author              :
*  Originated          :  Ben Ross
*
*  Descriphion         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.29  $$Author:   gibsonw  $$Date:   Oct 26 2004 16:26:58  $
*
******************************************************************************/

#include <string.h>

#include "brow_cfg.h"

#ifdef FORMS_INCLUDED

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
#include "actobj.h"
#include "events.h"
#include "form.h"

static void DeleteFormHidden(TAG obj_tag);
static STATUS FormHiddenHandler( CONTROL_TAG control_data, FORM_MESSAGE msg, USHORT msg_qualifier, void *msg_data);

static const ACTOBJ_METHODS form_hidden_methods = { NULL, NULL, DeleteFormHidden, NULL };

typedef struct _hidden_input {
    UBYTE *name;
    UBYTE *value;
} HIDDEN_INPUT;


/*******************************************************************************
*
*  Function Name : CreateHiddenField
*  Descriphion   : This function creates a hidden input from the given data
*
*  Parameters    : ip_name    - hidden input name
*                  ip_value   - hidden input initial value
*  Returns       : STATUS
*
******************************************************************************/
STATUS CreateHiddenField(UBYTE *ip_name, UBYTE *ip_value)
{
    HIDDEN_INPUT *phi = NULL;
    ACTOBJ *actobj;
    
    if ( GetCurrentForm() != NULL )
    {
        phi = (HIDDEN_INPUT *)BROWSER_malloc(sizeof(HIDDEN_INPUT));
        if (phi)
        {
            phi->name  = StringToDynamicMemory( ip_name );
            phi->value = StringToDynamicMemory( ip_value );
            
            actobj = AddActobj( NULL, phi, &form_hidden_methods, AOFLAG_DISABLED, FALSE, FALSE );
            FormRegisterControl( (CONTROL_TAG)phi, FormHiddenHandler, actobj, NULL );
        }
        else
        {
            Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"CreateHiddenField: phi");
        }
    }
    
    return OK;
}

/*******************************************************************************
*
*  Function Name : DeleteFormHidden
*  Descriphion   : This function is called by the active object manager when
*                  the hidden input is being deleted
*
*  Parameters    : data - pointer to data identifying the checkbox
*  Returns       : Nothing
*
******************************************************************************/
static void DeleteFormHidden(void *data)
{  
    HIDDEN_INPUT *phi = data;
    
    if ( phi->name )
    {
        BROWSER_free( phi->name );
        phi->name = NULL;
    }
    if ( phi->value )
    {
        BROWSER_free( phi->value );
        phi->value = NULL;
    }
    BROWSER_free( phi );
}

/*******************************************************************************
*
*  Function Name : FormHiddenHandler
*  Descriphion   : This function is called by the form manager to add the
*                  hidden inputs name value pair to the url
*
*  Parameters    : control_data - pointer to data identifying the hidden field
*                  msg          - enum identifying the message
*                  msg_qualifier - Some extra quantiy for the message 
*                                  where required
*                  msg_data     - pointer to message data
*  Returns       : STATUS - OK for sucessful
*
******************************************************************************/
static STATUS FormHiddenHandler( CONTROL_TAG control_data, FORM_MESSAGE msg, USHORT msg_qualifier, void *msg_data)
{
    ULONG length = 0;
    HIDDEN_INPUT *phi = (HIDDEN_INPUT *)control_data;
    FORM_POST_DATA *formData = NULL;
    STATUS status = OK;
    
    switch( msg )
    {
        case FM_TYPE:
            *((FORM_TYPE *)msg_data) = FT_HIDDEN;
            break;
        
        case FM_NAME:
            *((UBYTE **)msg_data) = phi->name;
            break;
        
        case FM_VALUE:
            if ( msg_qualifier == FALSE )
            {
                /* get */
                *((UBYTE **)msg_data) = phi->value;
            }
            /* st270401 - cq2260 */
            else
            {
                /* set */
                if (phi->value)
                {
                    BROWSER_free(phi->value);
                    phi->value = NULL;
                }
                phi->value = StringToDynamicMemory( *(UBYTE **)msg_data );
            }
            break;
        
        case FM_SUBMIT:
        
            /* HTML4 sec 17.13.2 */
            if (phi->name && *(phi->name))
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
                    length = URLEncodeString(phi->name, formData->dataPtr);
                    formData->dataPtr += length;
                
                    *(formData->dataPtr)++ = '=';
                
                    /* Fill in the field value */
                    if (phi->value && *(phi->value))
                    {
                        length = URLEncodeString(phi->value, formData->dataPtr);
                        formData->dataPtr += length;
                    }
                }
                else
                {
                    status = ERROR;
                }
            }
            break;
        
        case FM_QUERY_SUBMIT_LENGTH:
        
            /* Need a name to submit the value */
            if (phi->name && *(phi->name))
            {
                length = GetURLEncodedLength(phi->name);
            
                if (phi->value && *(phi->value))
                {
                    length += GetURLEncodedLength(phi->value);
                }
            
                /* Will need both & and = if other fields proceed
                this field, otherwise will just need a = to
                seperate the field name and value */
                length += (*((ULONG *)msg_data)) ? 2 : 1;
            
                /* Update message data length */
                *((ULONG *)msg_data) += length;
            }
            break;
        
        default:
            status = FE_MESSAGE_NOT_HANDLED;
            break;
    }
    
    return status;
}

#endif /* FORMS_INCLUDED */
