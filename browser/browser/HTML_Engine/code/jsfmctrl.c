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
*  Task/Module Name    :  Javascript control objects
*  File Name           :  jsfmctrl.c
*  Author              :  Ben Ross
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.32  $$Author:   gibsonw  $$Date:   Oct 26 2004 16:27:02  $
*
******************************************************************************/

#include <stdio.h>
#include <stdlib.h>

#include "brow_cfg.h"

#ifdef FORMS_INCLUDED

#include "type.h"
#include "apitype.h"

#include "jsapi.h"

#include "frame.h"
#include "browser.h"

#include "actobj.h"
#include "events.h"
#include "form.h"
#include "jsform.h"
#include "browser.h"

/* CONTROL OBJECT */

static JSBool ControlFocus(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool ControlBlur(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool ControlClick(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static void ControlFinalise(JSContext *cx, JSObject *obj);
static JSBool ControlGetProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool ControlSetProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);

typedef struct _control_private_data {
   FORM_TAG form;
   JSObject *jsform;
   USHORT cix;
} CONTROL_PRIVATE_DATA;

static JSFunctionSpec text_methods[] =
{
   {"focus",  ControlFocus,  0, 0, 0},
   {"blur",   ControlBlur,   0, 0, 0},
   {0}
};

static JSFunctionSpec button_methods[] =
{
   {"click",  ControlClick,  0, 0, 0},
   {0}
};

enum control_tinyid 
{
   CONTROL_PROP_NAME       = -1,
   CONTROL_PROP_TYPE       = -2,
   CONTROL_PROP_FORM       = -3,
   CONTROL_PROP_VALUE      = -4,
   CONTROL_PROP_DEFVALUE   = -5,
   CONTROL_PROP_CHECKED    = -6,
   CONTROL_PROP_DEFCHECK   = -7,
   CONTROL_PROP_SELECTED   = -8,
   CONTROL_PROP_LENGTH     = -9,
   CONTROL_PROP_MINIMUM    = -10,
   CONTROL_PROP_MAXIMUM    = -11,
   CONTROL_PROP_DIR        = -12
};

static JSPropertySpec control_properties[] = {
   { "name", CONTROL_PROP_NAME, JSPROP_PERMANENT | JSPROP_READONLY, NULL, NULL },
   { "type", CONTROL_PROP_TYPE, JSPROP_PERMANENT | JSPROP_READONLY, NULL, NULL },
   { "form", CONTROL_PROP_FORM, JSPROP_PERMANENT | JSPROP_READONLY, NULL, NULL },
   { 0  }
};

/* This applies to text, textarea and password controls */
static JSPropertySpec text_properties[] = {
   { "value",        CONTROL_PROP_VALUE,     JSPROP_PERMANENT, NULL, NULL },
   { "defaultValue", CONTROL_PROP_DEFVALUE,  JSPROP_PERMANENT | JSPROP_READONLY, NULL, NULL },
   { "dir",          CONTROL_PROP_DIR,       JSPROP_PERMANENT, NULL, NULL },
   { 0  }
};

/* This applies to hidden controls */
/* st270401 - cq2260 */
static JSPropertySpec hidden_properties[] = {
   { "value",        CONTROL_PROP_VALUE,     JSPROP_PERMANENT, NULL, NULL },
   { 0  }
};

/* This applies to button, reset, submit and image controls  */
static JSPropertySpec button_properties[] = {
   { "value",        CONTROL_PROP_VALUE,  JSPROP_PERMANENT | JSPROP_READONLY, NULL, NULL },
   { 0  }
};

/* This applies to checkbox and radio controls */
static JSPropertySpec checkbox_properties[] = {
   { "value",           CONTROL_PROP_VALUE,     JSPROP_PERMANENT | JSPROP_READONLY, NULL, NULL },
   { "checked",         CONTROL_PROP_CHECKED,   JSPROP_PERMANENT, NULL, NULL },
   { "defaultChecked",  CONTROL_PROP_DEFCHECK,  JSPROP_PERMANENT | JSPROP_READONLY, NULL, NULL },
   { 0  }
};

/* This applies to select controls */
static JSPropertySpec select_properties[] = {
   { "selectedIndex",   CONTROL_PROP_SELECTED, JSPROP_PERMANENT, NULL, NULL },
   { "length",          CONTROL_PROP_LENGTH,   JSPROP_PERMANENT, NULL, NULL },
   { 0  }
};

static JSPropertySpec scale_properties[] = {
   { "value",           CONTROL_PROP_VALUE,     JSPROP_PERMANENT, NULL, NULL },
   { "defaultValue",    CONTROL_PROP_DEFVALUE,  JSPROP_PERMANENT | JSPROP_READONLY, NULL, NULL },
   { "minimum",         CONTROL_PROP_MINIMUM,   JSPROP_PERMANENT, NULL, NULL },
   { "maximum",         CONTROL_PROP_MAXIMUM,   JSPROP_PERMANENT, NULL, NULL },
   { 0  }
};

static JSClass control_class = {
	"control", JSCLASS_HAS_PRIVATE,
	JS_PropertyStub,  JS_PropertyStub,  ControlGetProperty,  ControlSetProperty,
	JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,      ControlFinalise,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};

/*****************************************************************************
*
* Function Name :   ControlFocus
* Description   :   Sets the focus on the control that it is called for
*
* Parameters    :   cx   - Current Java Script Context
*                   obj  - Pointer to control object that is receiving focus
*                   argc - Number of arguments
*                   atgv - Array of pointers to arguments
*                   rval - Pointer to return value
* Changes       :
* Returns       :   
*
*****************************************************************************/

static JSBool ControlFocus(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
   CONTROL_PRIVATE_DATA *cpdata;
   
   cpdata = JS_GetPrivate( cx, obj );
   MessageToControl( cpdata->form, cpdata->cix, FM_FOCUS, 0, NULL);

   *rval = JSVAL_TRUE;
   return(JS_TRUE);
}

/*****************************************************************************
*
* Function Name :   ControlBlur
* Description   :   Removes the focus on the control that it is called for
*
* Parameters    :   cx   - Current Java Script Context
*                   obj  - Pointer to control object that is loosing focus
*                   argc - Number of arguments
*                   atgv - Array of pointers to arguments
*                   rval - Pointer to return value
* Changes       :
* Returns       :   
*
*****************************************************************************/

static JSBool ControlBlur(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
   CONTROL_PRIVATE_DATA *cpdata;
   
   cpdata = JS_GetPrivate( cx, obj );
   MessageToControl( cpdata->form, cpdata->cix, FM_BLUR, 0, NULL);

   *rval = JSVAL_TRUE;
   return(JS_TRUE);
}

/*****************************************************************************
*
* Function Name :   ControlClick
* Description   :   Sends a click message to the control
*
* Parameters    :   cx   - Current Java Script Context
*                   obj  - Pointer to control object that is loosing focus
*                   argc - Number of arguments
*                   atgv - Array of pointers to arguments
*                   rval - Pointer to return value
* Changes       :
* Returns       :   
*
*****************************************************************************/

static JSBool ControlClick(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    CONTROL_PRIVATE_DATA *cpdata;
    BOOLEAN bSendMsgToControl = TRUE;
    JSBool jsbSuccess;
    jsval returnVal;
   
    jsbSuccess = JS_CallFunctionName(cx, obj, "onclick", 0, NULL, &returnVal);

    if (jsbSuccess == JS_TRUE)
    {
        bSendMsgToControl = (BOOLEAN)JSVAL_TO_BOOLEAN(returnVal);
    }

    if (bSendMsgToControl)
    {
        cpdata = JS_GetPrivate(cx, obj);

        SetActiveForm(cpdata->form);

        MessageToControl(cpdata->form, cpdata->cix, FM_CLICK, 0, NULL);
    }

    *rval = JSVAL_TRUE;
    return(JS_TRUE);
}

/*****************************************************************************
*
* Function Name :   ControlGetProperty
* Description   :   Called when the javascript interpreter gets a property
*                   of the control object
*
* Parameters    :   cx  - Current Java Script Context
*                   obj - Pointer to object we are getting the property for
*                   id  - Id of the property we are getting
*                   vp  - Pointer to place to store the property value
* Returns       :   JSBool
*
*****************************************************************************/

static JSBool ControlGetProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    jsint slot;
    JSBool jsbRetVal = JS_TRUE;
    CONTROL_PRIVATE_DATA *cpdata;
    JSString *jsstr;
    UBYTE *string_val;
    BOOLEAN bool_val;
    int int_val;
    USHORT ushort_val;
    
    if (JSVAL_IS_INT(id))
    {
        /* Initialise the return value to undefined */
        *vp = JSVAL_VOID;

        cpdata = JS_GetPrivate(cx, obj);

        if (cpdata != NULL)
        {
            slot = JSVAL_TO_INT(id);
        
            switch (slot) 
            {
                case CONTROL_PROP_TYPE:
                    if (MessageToControl( cpdata->form, cpdata->cix, FM_TYPE, 0, &int_val) == OK)
                    {
                        switch( int_val )
                        {
                            case FT_TEXT:     *vp = STRING_TO_JSVAL(JS_NewStringCopyZ( cx, "text"));      break;
                            case FT_PASSWORD: *vp = STRING_TO_JSVAL(JS_NewStringCopyZ( cx, "password"));  break;
                            case FT_TEXTAREA: *vp = STRING_TO_JSVAL(JS_NewStringCopyZ( cx, "textarea"));  break;
                            case FT_HIDDEN:   *vp = STRING_TO_JSVAL(JS_NewStringCopyZ( cx, "hidden"));    break;
                            case FT_BUTTON:   *vp = STRING_TO_JSVAL(JS_NewStringCopyZ( cx, "button"));    break;
                            case FT_SUBMIT:   *vp = STRING_TO_JSVAL(JS_NewStringCopyZ( cx, "submit"));    break;
                            case FT_RESET:    *vp = STRING_TO_JSVAL(JS_NewStringCopyZ( cx, "reset"));     break;
                            case FT_IMAGE:    *vp = STRING_TO_JSVAL(JS_NewStringCopyZ( cx, "image"));     break;
                            case FT_CHECKBOX: *vp = STRING_TO_JSVAL(JS_NewStringCopyZ( cx, "checkbox"));  break;
                            case FT_RADIO:    *vp = STRING_TO_JSVAL(JS_NewStringCopyZ( cx, "radio"));     break;
                            case FT_SELECT:   *vp = STRING_TO_JSVAL(JS_NewStringCopyZ( cx, "select-one"));break;
                            case FT_SCALE:    *vp = STRING_TO_JSVAL(JS_NewStringCopyZ( cx, "scale"));     break;
                            default:          *vp = JSVAL_NULL;    break;
                        }
                    }
                    else
                    {
                        jsbRetVal = JS_FALSE;
                    }
                    break;
            
                case CONTROL_PROP_NAME:
                    if (MessageToControl( cpdata->form, cpdata->cix, FM_NAME, 0, &string_val) == OK)
                    {
                        jsstr = JS_NewStringCopyZ( cx, (char *)string_val );
                        *vp = STRING_TO_JSVAL( jsstr );
                    }
                    else
                    {
                        jsbRetVal = JS_FALSE;
                    }
                    break;
            
                case CONTROL_PROP_FORM:
                    *vp = OBJECT_TO_JSVAL( cpdata->jsform );
                    break;
            
                case CONTROL_PROP_VALUE:
                    if (MessageToControl( cpdata->form, cpdata->cix, FM_TYPE, 0, &int_val) == OK)
                    {
                        if ( int_val != FT_SCALE )
                        {
                            if (MessageToControl( cpdata->form, cpdata->cix, FM_VALUE, FALSE, &string_val) == OK)
                            {
                                jsstr = JS_NewStringCopyZ( cx, (char *)string_val );
                                *vp = STRING_TO_JSVAL( jsstr );
                            }
                        }
                        else
                        {
                            if (MessageToControl( cpdata->form, cpdata->cix, FM_VALUE, FALSE, &ushort_val) == OK)
                            {
                                *vp = INT_TO_JSVAL( ushort_val );
                            }
                        }
                    }
                    else
                    {
                        jsbRetVal = JS_FALSE;
                    }
                    break;
            
                case CONTROL_PROP_DEFVALUE:
                    if (MessageToControl( cpdata->form, cpdata->cix, FM_TYPE, 0, &int_val) == OK)
                    {
                        if ( int_val != FT_SCALE )
                        {
                            if (MessageToControl( cpdata->form, cpdata->cix, FM_DEFAULT, FALSE, &string_val) == OK)
                            {
                                jsstr = JS_NewStringCopyZ( cx, (char *)string_val );
                                *vp = STRING_TO_JSVAL( jsstr );
                            }
                        }
                        else
                        {
                            if (MessageToControl( cpdata->form, cpdata->cix, FM_DEFAULT, FALSE, &ushort_val) == OK)
                            {
                                *vp = INT_TO_JSVAL( ushort_val );
                            }
                        }
                    }
                    else
                    {
                        jsbRetVal = JS_FALSE;
                    }
                    break;
            
                case CONTROL_PROP_MINIMUM:
                    if (MessageToControl( cpdata->form, cpdata->cix, FM_MINVALUE, FALSE, &ushort_val) == OK)
                    {
                        *vp = INT_TO_JSVAL( ushort_val );
                    }
                    else
                    {
                        jsbRetVal = JS_FALSE;
                    }
                    break;
            
                case CONTROL_PROP_MAXIMUM:
                    if (MessageToControl( cpdata->form, cpdata->cix, FM_MAXVALUE, FALSE, &ushort_val) == OK)
                    {
                        *vp = INT_TO_JSVAL( ushort_val );
                    }
                    else
                    {
                        jsbRetVal = JS_FALSE;
                    }
                    break;
            
                case CONTROL_PROP_CHECKED:
                    if (MessageToControl( cpdata->form, cpdata->cix, FM_CHECK, FALSE, &bool_val) == OK)
                    {
                        *vp = BOOLEAN_TO_JSVAL( bool_val );
                    }
                    else
                    {
                        jsbRetVal = JS_FALSE;
                    }
                    break;
            
                case CONTROL_PROP_DEFCHECK:
                    if (MessageToControl( cpdata->form, cpdata->cix, FM_DEFAULT, FALSE, &bool_val) == OK)
                    {
                        *vp = BOOLEAN_TO_JSVAL( bool_val );
                    }
                    else
                    {
                        jsbRetVal = JS_FALSE;
                    }
                    break;
            
                case CONTROL_PROP_LENGTH:
                    if (MessageToControl( cpdata->form, cpdata->cix, FM_LENGTH, FALSE, &ushort_val) == OK)
                    {
                        *vp = INT_TO_JSVAL( ushort_val );
                    }
                    else
                    {
                        jsbRetVal = JS_FALSE;
                    }
                    break;
            
                case CONTROL_PROP_SELECTED:
                    if (MessageToControl( cpdata->form, cpdata->cix, FM_SELECTEDINDEX, FALSE, &ushort_val) == OK)
                    {
                        *vp = INT_TO_JSVAL( ushort_val );
                    }
                    else
                    {
                        jsbRetVal = JS_FALSE;
                    }
                    break;

                case CONTROL_PROP_DIR:
                    if (MessageToControl( cpdata->form, cpdata->cix, FM_DIR, FALSE, &string_val) == OK)
                    {
                        jsstr = JS_NewStringCopyZ(cx, (char *)string_val);
                        *vp = STRING_TO_JSVAL(jsstr);
                    }
                    else
                    {
                        jsbRetVal = JS_FALSE;
                    }
                    break;

                default:
                    break;
            }
        }
    }

    return(jsbRetVal);
}


/*****************************************************************************
*
* Function Name :   ControlSetProperty
* Description   :   Called when the javascript interpreter sets a property
*                   of the control object
*
* Parameters    :   cx  - Current Java Script Context
*                   obj - Pointer to object we are getting the property for
*                   id  - Id of the property we are getting
*                   vp  - Pointer to place to store the property value
* Returns       :   JSBool
*
*****************************************************************************/

static JSBool ControlSetProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
   jsint slot;
   JSBool jsbRetVal=JS_TRUE;
   CONTROL_PRIVATE_DATA *cpdata;
   UBYTE *szValue = NULL;
   BOOLEAN bValue = FALSE;
   JSBool jsBoolean = JS_FALSE;
   USHORT ushort_val;
   int int_val;
   
   cpdata = JS_GetPrivate( cx, obj );
   
   if (cpdata != NULL && JSVAL_IS_INT(id))
   {
      slot = JSVAL_TO_INT(id);
      
      switch (slot) 
      {
      case CONTROL_PROP_VALUE:
         if (MessageToControl( cpdata->form, cpdata->cix, FM_TYPE, 0, &int_val) == OK)
         {
            if ( int_val == FT_SCALE )
            {
               if (JS_ValueToUint16(cx, *vp, (uint16 *)&ushort_val) == JS_TRUE)
               {
                  if (MessageToControl( cpdata->form, cpdata->cix, FM_VALUE, TRUE, &ushort_val) != OK)
                  {
                     jsbRetVal=JS_FALSE;
                  }
               }
            }
            else
            {
               szValue = (UBYTE *)JS_GetStringBytes(JS_ValueToString(cx, *vp));
               if (szValue)
               {
                  if (MessageToControl( cpdata->form, cpdata->cix, FM_VALUE, TRUE, &szValue) != OK)
                  {
                     jsbRetVal=JS_FALSE;
                  }
               }
            }
         }
         else
         {
            jsbRetVal=JS_FALSE;
         }
         break;
         
      case CONTROL_PROP_MINIMUM:

         /* Convert the value to an unsigned 16 bit integer */
         if (JS_ValueToUint16(cx, *vp, (uint16 *)&ushort_val) == JS_TRUE)
         {
            if (MessageToControl( cpdata->form, cpdata->cix, FM_MINVALUE, TRUE, &ushort_val) != OK)
            {
               jsbRetVal=JS_FALSE;
            }
         }
         break;
         
      case CONTROL_PROP_MAXIMUM:

         /* Convert the value to an unsigned 16 bit integer */
         if (JS_ValueToUint16(cx, *vp, (uint16 *)&ushort_val) == JS_TRUE)
         {
            if (MessageToControl( cpdata->form, cpdata->cix, FM_MAXVALUE, TRUE, &ushort_val) != OK)
            {
               jsbRetVal=JS_FALSE;
            }
         }
         break;
         
      case CONTROL_PROP_CHECKED:

         /* Convert the value to an unsigned 16 bit integer */
         if (JS_ValueToBoolean(cx, *vp, &jsBoolean) == JS_TRUE)
         {
            bValue = (BOOLEAN)jsBoolean;
            if (MessageToControl( cpdata->form, cpdata->cix, FM_CHECK, TRUE, &bValue) != OK)
            {
               jsbRetVal=JS_FALSE;
            }
         }
         break;
         
      case CONTROL_PROP_LENGTH:
         if (MessageToControl( cpdata->form, cpdata->cix, FM_LENGTH, 0, &ushort_val) == OK)
            *vp = INT_TO_JSVAL( ushort_val );
         else
            jsbRetVal=JS_FALSE;
         break;

      case CONTROL_PROP_SELECTED:
         
         /* Convert the value to an unsigned 16 bit integer */
         if (JS_ValueToUint16(cx, *vp, (uint16 *)&ushort_val) == JS_TRUE)
         {
            if (MessageToControl( cpdata->form, cpdata->cix, FM_SELECTEDINDEX, TRUE, &ushort_val) != OK)
            {
               jsbRetVal=JS_FALSE;
            }
         }
         break;
    case CONTROL_PROP_DIR:
        szValue = (UBYTE *)JS_GetStringBytes(JS_ValueToString(cx, *vp));
        if (szValue)
        {
            if (MessageToControl( cpdata->form, cpdata->cix, FM_DIR, TRUE, &szValue) != OK)
            {
                jsbRetVal=JS_FALSE;
            }
        }
        break;
            
         
      default:
         break;
      }
   }
   
   return(jsbRetVal);
}

/*****************************************************************************
*
* Function Name :   ControlFinalise
* Description   :   Called when the javascript interpreter gets a property
*                   of the control object
*
* Parameters    :   cx  - Current Java Script Context
*                   obj - Pointer to object we are getting the property for
* Returns       :   JSBool
*
*****************************************************************************/
static void ControlFinalise(JSContext *cx, JSObject *obj)
{
   CONTROL_PRIVATE_DATA *cpdata;
   
   cpdata = JS_GetPrivate( cx, obj );
   if ( cpdata != NULL )
   {
      JS_free( cx, cpdata );
   }
}


/*****************************************************************************
*
* Function Name :   AddJSControlObject
* Description   :   Adds a control object to the form
*
* Parameters    :   cx        - JavaScript context
*                   frame     - Frame of the document that we are adding 
*                               the form to
*                   form_name - Pointer to the forms name
*                   data      - TAG of the forms data
*                   cis       - index of the control on the form
*                   type      - Control type
* Returns       :   JSObject *
*
*****************************************************************************/
JSObject *AddJSControlObject( JSContext *cx, FRAME *frame, UBYTE *form_name, FORM_TAG data, USHORT cix)
{
   JSObject *control_obj = NULL;
   JSObject *form_obj;
   jsval rval;
   CONTROL_PRIVATE_DATA *cpdata;
   FORM_TYPE type;
   UBYTE *control_name;
   JSObject *object_array=NULL;
   jsuint length;
   
   /* Don't try and create JavaScript object if form has no name identifier */
   if (!form_name || !*form_name)
   {
       return NULL;
   }

   /* Get the form object */
   JS_GetProperty( cx, frame->jsobjDocument, (char *)form_name, &rval);
   form_obj = JSVAL_TO_OBJECT( rval );
   
   cpdata = JS_malloc( cx, sizeof ( CONTROL_PRIVATE_DATA ));
   
   if ( cpdata != NULL )
   {
      /* create a new input object */
      control_obj = JS_NewObject(cx, &control_class, NULL, form_obj);
      
      if ( control_obj != NULL)
      {
         cpdata->form = data;
         cpdata->jsform = form_obj;
         cpdata->cix  = cix;
         
         /* Set the control private data staructure as the private data */
         JS_SetPrivate( cx, control_obj, cpdata);
         
         MessageToControl( data, cix, FM_TYPE, 0, &type);
         MessageToControl( data, cix, FM_NAME, 0, &control_name);

         JS_DefineProperties( cx, control_obj, control_properties );
         
         switch( type )
         {
         case FT_TEXT:
         case FT_PASSWORD:
         case FT_TEXTAREA:
            JS_DefineProperties( cx, control_obj, text_properties );
            /* Add the methods       */
            JS_DefineFunctions(cx, control_obj, text_methods);
            break;
            
         case FT_HIDDEN:
			/* st270401 - cq2260 */
            JS_DefineProperties( cx, control_obj, hidden_properties );
            break;
            
         case FT_BUTTON:
         case FT_SUBMIT:
         case FT_RESET:
         case FT_IMAGE:
            JS_DefineProperties( cx, control_obj, button_properties );

            /* Add the click method */
            JS_DefineFunctions(cx, control_obj, button_methods);

			/* Add blur and focus methods */
			JS_DefineFunctions(cx, control_obj, text_methods);
            break;
            
         case FT_CHECKBOX:
         case FT_RADIO:
            JS_DefineProperties( cx, control_obj, checkbox_properties );

            /* Add the click method */
            JS_DefineFunctions(cx, control_obj, button_methods);

			/* Add blur and focus methods */
			JS_DefineFunctions(cx, control_obj, text_methods);
            break;
            
         case FT_SELECT:
            JS_DefineProperties( cx, control_obj, select_properties );
            /* Add the methods       */
            JS_DefineFunctions(cx, control_obj, text_methods);
            object_array = JS_NewArrayObject( cx, 0, NULL);
            if (object_array)
            {
               JS_DefineProperty( cx, control_obj, "options", OBJECT_TO_JSVAL(object_array), NULL, NULL, JSPROP_PERMANENT);
               AddJSEntryObjects( cx, frame, form_name, data, control_obj, cix);
            }
            break;
            
         case FT_SCALE:
            JS_DefineProperties( cx, control_obj, scale_properties );
            /* Add the methods       */
            JS_DefineFunctions(cx, control_obj, text_methods);
            break;

		 case FT_FORM:
         default:
            break;
         }
         
         if ( control_name != NULL && control_name[0] != '\0' )
         {
            /* add a new property to the form object named 'control_name' */
            if ((type == FT_RADIO) || (type == FT_CHECKBOX))
            {
                /* For RADIO and CHECKBOX buttons, we build an array of buttons. Each button in a button group has the same name
                   but can be referenced from JS by array index. From the Netscape JS ref (page 437):
                
                    You access a set of buttons by accessing the Form.elements array (either by number or by using the value 
                    of the NAME attribute). To access the individual radio buttons in that set, you use the returned object 
                    array. For example, if your document has a form called emp with a set of radio buttons whose NAME 
                    attribute is "dept", you would access the individual buttons as document.emp.dept[0], document.emp.dept[1], 
                    and so on.
                */

                /* Search for a form property that matches the control name */
                if (JS_GetProperty( cx, form_obj, (char *)control_name, &rval))
                {
                    /* If no match was found then create a new array object and define
                       it as a property of the form using the control name */
                    if (JSVAL_IS_VOID(rval))
                    {
                        object_array = JS_NewArrayObject( cx, 0, NULL);

                        JS_DefineProperty(cx,
                                          form_obj,
                                          (char *)control_name,
                                          OBJECT_TO_JSVAL(object_array),
                                          NULL,
                                          NULL,
                                          JSPROP_PERMANENT | JSPROP_READONLY);
                    }
                    /* If the match is an object then use this as the array
                       object to store the new control object */
                    else if (JSVAL_IS_OBJECT(rval))
                    {
                        object_array = JSVAL_TO_OBJECT(rval);
                    }

                    if (object_array != NULL)
                    {
                        /* If we are dealing with an array object */
                        if (JS_IsArrayObject(cx, object_array))
                        {
                            /* Get the array length */
                            if (JS_GetArrayLength( cx, object_array, &length))
                            {
                                /* Add the new control object as the next element */
                                JS_DefineElement( cx, object_array, (jsint)length, OBJECT_TO_JSVAL(control_obj), NULL, NULL, JSPROP_PERMANENT | JSPROP_READONLY);
                            }
                        }
                    }
                }
            }
            else
            {
               /* add a new property to the form object named 'control_name' */
               JS_DefineProperty( cx, form_obj, (char *)control_name, OBJECT_TO_JSVAL(control_obj), NULL, NULL, JSPROP_PERMANENT | JSPROP_READONLY);
            }
         }
         
         /* Add the js form control object to the document.forms.elements array */
         if (JS_GetProperty( cx, form_obj, "elements", &rval))
         {
            object_array = JSVAL_TO_OBJECT(rval);
            if (JS_IsArrayObject(cx, object_array))
            {
               if (JS_GetArrayLength( cx, object_array, &length))
               {
                  JS_DefineElement( cx, object_array, (jsint)length, OBJECT_TO_JSVAL(control_obj), NULL, NULL, JSPROP_PERMANENT | JSPROP_READONLY);
               }

			   /* Must have a control name */
			   if ( control_name != NULL && control_name[0] != '\0' )
			   {
                  /* Added the form control as a property of the document.forms.elements array as well... */
                  JS_DefineProperty(cx, object_array, (char *)control_name, OBJECT_TO_JSVAL(control_obj), NULL, NULL, JSPROP_PERMANENT | JSPROP_READONLY);
			   }
            }
         }
      }
      else
      {
         JS_free( cx, cpdata );
      }
    }
    
    return(control_obj);	
}

#endif /* FORMS_INCLUDED */
