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
*  Task/Module Name    :  Javascript form objects
*  File Name           :  jsform.c
*  Author              :  Ben Ross
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:   gibsonw  $$Date:   Oct 26 2004 16:27:02  $
*
******************************************************************************/

#include <stdio.h>

#include "brow_cfg.h"

#ifdef FORMS_INCLUDED

#include "type.h"
#include "apitype.h"

#include "jsapi.h"

#include "frame.h"
#include "browser.h"
#include "actobj.h"
#include "form.h"
#include "jsform.h"
#include "javascr.h"

/* FORM OBJECT */

static JSBool FormJSReset(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool FormJSSubmit(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);

#define JSPROP_FORM (JSPROP_PERMANENT | JSPROP_READONLY)

static JSFunctionSpec form_methods[] = {    
    {"reset",	 FormJSReset,  0, 0, 0},
    {"submit",  FormJSSubmit, 0, 0, 0},
    {0}
};

static JSClass form_class = {
    "form", JSCLASS_HAS_PRIVATE,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   JS_FinalizeStub,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};

/*****************************************************************************
*
* Function Name :   FormJSReset
* Description   :   Handles the reset method for a form
*
* Parameters    :   cx   - Current Java Script Context
*                   obj  - Pointer to form object that we are reseting
*                   argc - Number of arguments
*                   atgv - Array of pointers to arguments
*                   rval - Pointer to return value
* Changes       :
* Returns       :   
*
*****************************************************************************/

static JSBool FormJSReset(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
   FORM_TAG form;

   form = JS_GetPrivate( cx, obj );
   MessageToForm( form, FM_RESET, 0, NULL );
   *rval = JSVAL_TRUE;

	return(JS_TRUE);
}

/*****************************************************************************
*
* Function Name :   FormJSSubmit
* Description   :   Handles the reset method for a form
*
* Parameters    :   cx   - Current Java Script Context
*                   obj  - Pointer to form object that we are reseting
*                   argc - Number of arguments
*                   atgv - Array of pointers to arguments
*                   rval - Pointer to return value
* Returns       :   JSBool
*
*****************************************************************************/

static JSBool FormJSSubmit(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
   FORM_TAG form;

   form = JS_GetPrivate( cx, obj );
   MessageToForm( form, FM_SUBMIT, 0, NULL );
   *rval = JSVAL_TRUE;

	return(JS_TRUE);
}

/*****************************************************************************
*
* Function Name :   AddJSFormObject
* Description   :   Adds a form object to the document
*
* Parameters    :   cx          - JavaScript context
*                   frame       - Frame of the document that we are adding 
*                               the form to
*                   form_name   - Pointer to the forms name
*                   form_action - Pointer to the forms action
*                   form_target - Pointer to the forms target
*                   data      - TAG of the forms data
* Returns       :   JSObject *
*
*****************************************************************************/
JSObject *AddJSFormObject( JSContext *cx, FRAME *frame, UBYTE *form_name, UBYTE *form_action, UBYTE *form_target, FORM_TAG data )
{
    JSObject *form_obj;
    jsval rval;
    JSObject *document_form_array;
    jsuint length;
    JSObject *elementsArrayObject;

    if (!frame->jsobjDocument)
    {
        /* Create the document object first */
        CreateJSDocumentObject(cx, frame);
    }
    if (!frame->jsobjDocument)
    {
        return NULL;
    }

    /* create a new form object */
    form_obj = JS_NewObject( cx, &form_class, NULL, frame->jsobjDocument);

    if ( form_obj != NULL)
    {
        /* Set the form tag as the private data */
        JS_SetPrivate( cx, form_obj, data);

        if (form_name)
        {
            /* define the name property of the form object */
            JS_DefineProperty( cx, form_obj, "name", STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)form_name)), NULL, NULL, JSPROP_PERMANENT | JSPROP_READONLY);
            /* add a new property to the document object named 'form_name' */
            JS_DefineProperty( cx, frame->jsobjDocument, (char *)form_name, OBJECT_TO_JSVAL(form_obj), NULL, NULL, JSPROP_FORM);
        }

        if (form_action)
        {
            /* define the action property of the form object */
            JS_DefineProperty( cx, form_obj, "action", STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)form_action)), NULL, NULL, JSPROP_FORM);
        }

        if (form_target)
        {
            /* define the target property of the form object */
            JS_DefineProperty( cx, form_obj, "target", STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)form_target)), NULL, NULL, JSPROP_FORM);
        }

        /* Add the elements array */
        elementsArrayObject = JS_NewArrayObject(cx, 0, NULL);
        if (elementsArrayObject)
        {
            JS_DefineProperty(cx, form_obj, "elements", OBJECT_TO_JSVAL(elementsArrayObject), NULL, NULL, JSPROP_FORM);
        }

        /* Add the methods       */
        JS_DefineFunctions(cx, form_obj, form_methods);

        /* Add the js Form object to the document.forms array */
        if (JS_GetProperty( cx, frame->jsobjDocument, "forms", &rval))
        {
            if (!JSVAL_IS_OBJECT(rval))
            {
                /* The array doesn't exist (yet) - create it */
                document_form_array = JS_NewArrayObject(cx, 0, NULL);
                if (document_form_array)
                {
                    JS_DefineProperty(cx, frame->jsobjDocument, "forms", OBJECT_TO_JSVAL(document_form_array), NULL, NULL, JSPROP_PERMANENT);
                }
            }
            else
            {
                document_form_array = JSVAL_TO_OBJECT(rval);
            }
            if (document_form_array && JS_IsArrayObject(cx, document_form_array))
            {
                if (JS_GetArrayLength(cx, document_form_array, &length))
                {
                    JS_DefineElement(cx, document_form_array, (jsint)length, OBJECT_TO_JSVAL(form_obj), NULL, NULL, JSPROP_READONLY);
                }

				if (form_name)
				{
					/* add a new property to the document forms array named 'form_name' */
					JS_DefineProperty( cx, document_form_array, (char *)form_name, OBJECT_TO_JSVAL(form_obj), NULL, NULL, JSPROP_READONLY);
				}
            }
        }
    }

    return form_obj;
}

#endif /* FORMS_INCLUDED */
