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
*  Task/Module Name    :  Javascript form entry objects
*  File Name           :  jsfmentr.c
*  Author              :  Ben Ross
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.16  $$Author:   gibsonw  $$Date:   Oct 26 2004 16:27:02  $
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
#include "events.h"
#include "form.h"
#include "jsform.h"

/* ENTRY OBJECT - for each entry in a list */

static JSBool EntryGetProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool EntrySetProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static void EntryFinalise(JSContext *cx, JSObject *obj);

typedef struct _entry_private_data {
   FORM_TAG form;
   USHORT cix;
   USHORT eix;
} ENTRY_PRIVATE_DATA;

enum entry_tinyid 
{
    ENTRY_PROP_TEXT      = -1,
    ENTRY_PROP_VALUE     = -2,
    ENTRY_PROP_SELECTED  = -3,
    ENTRY_PROP_INDEX     = -4,
    ENTRY_PROP_DEFAULT   = -5
};

static JSPropertySpec jsFormEntryStaticProperties[] = {
	{ "text",            ENTRY_PROP_TEXT,     JSPROP_PERMANENT, NULL, NULL },
	{ "value",           ENTRY_PROP_VALUE,    JSPROP_PERMANENT, NULL, NULL },
	{ "selected",        ENTRY_PROP_SELECTED, JSPROP_PERMANENT, NULL, NULL },
	{ "index",           ENTRY_PROP_INDEX,    JSPROP_PERMANENT | JSPROP_READONLY, NULL, NULL },
	{ "defaultSelected", ENTRY_PROP_DEFAULT,  JSPROP_PERMANENT | JSPROP_READONLY, NULL, NULL },
	{ 0  }
};

static JSClass entry_class = {
    "entry", JSCLASS_HAS_PRIVATE,
    JS_PropertyStub,  JS_PropertyStub,  EntryGetProperty,    EntrySetProperty,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,      EntryFinalise,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};


/*****************************************************************************
*
* Function Name :   AddJSEntryObjects
* Description   :   Adds a control object to the form
*
* Parameters    :   cx          - JavaScript context
*                   frame       - Frame of the document that we are adding 
*                                 the form to
*                   form_name   - Pointer to the forms name
*                   data        - TAG of the forms data
*                   control_obj - Pointer to the control object
*                   cix         - index of the control on the form
*                   type         - Control type
* Returns       :   JSObject *
*
*****************************************************************************/
JSObject *AddJSEntryObjects( JSContext *cx, FRAME *frame, UBYTE *form_name, FORM_TAG data, JSObject *control_obj, USHORT cix)
{
	JSObject *entry_obj = NULL;
	JSObject *entry_array_obj = NULL;
	jsval rval;
   ENTRY_PRIVATE_DATA *epdata;
   jsuint length;
   USHORT entry;
   USHORT no_entries;

   MessageToControl( data, cix, FM_LENGTH, 0, &no_entries);

   /* Add the js Form object to the document.forms array */
   if (JS_GetProperty( cx, control_obj, "options", &rval))
   {
      entry_array_obj = JSVAL_TO_OBJECT(rval);
      if (JS_IsArrayObject(cx, entry_array_obj))
      {
         for( entry=0; entry<no_entries; entry++)
         {
            epdata = JS_malloc( cx, sizeof ( ENTRY_PRIVATE_DATA ));

            if ( epdata != NULL )
            {
               /* create a new input object */
         	   entry_obj = JS_NewObject(cx, &entry_class, NULL, control_obj);
	   
               if ( entry_obj != NULL)
               {
                  epdata->form = data;
                  epdata->cix  = cix;
                  epdata->eix  = entry;

                  /* Set the control private data staructure as the private data */
                  JS_SetPrivate( cx, entry_obj, epdata);
                  JS_DefineProperties( cx, entry_obj, jsFormEntryStaticProperties );

                  if (JS_GetArrayLength( cx, entry_array_obj, &length))
                  {
                     JS_DefineElement( cx, entry_array_obj, (jsint)length, OBJECT_TO_JSVAL(entry_obj), NULL, NULL, 0);
                  }
               }
               else
               {
                  JS_free( cx, epdata );
               }
            }
         }
      }
   }

   return(entry_obj);	
}


/*****************************************************************************
*
* Function Name :   EntryFinalise
* Description   :   Called when the javascript interpreter deletes the entry
*                   object
*
* Parameters    :   cx  - Current Java Script Context
*                   obj - Pointer to object we are getting the property for
* Returns       :   JSBool
*
*****************************************************************************/

static void EntryFinalise(JSContext *cx, JSObject *obj)
{
   ENTRY_PRIVATE_DATA *epdata;

   epdata = JS_GetPrivate( cx, obj );
   if ( epdata != NULL )
      JS_free( cx, epdata );
}


/*****************************************************************************
*
* Function Name :   EntryGetProperty
* Description   :   Called when the javascript interpreter gets a property
*                   of the entry object
*
* Parameters    :   cx  - Current Java Script Context
*                   obj - Pointer to object we are getting the property for
*                   id  - Id of the property we are getting
*                   vp  - Pointer to place to store the property value
* Returns       :   JSBool
*
*****************************************************************************/

static JSBool EntryGetProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
   jsint slot;
   JSBool jsbRetVal=JS_TRUE;
   ENTRY_PRIVATE_DATA *epdata;
   JSString *jsstr;
   UBYTE *string_val;
   BOOLEAN bool_val;

   epdata = JS_GetPrivate( cx, obj );

   if (epdata != NULL &&
       JSVAL_IS_INT(id))
   {
      slot = JSVAL_TO_INT(id);
      
      switch (slot) 
      {
      case ENTRY_PROP_TEXT:
         if (MessageToControl( epdata->form, epdata->cix, FM_TEXT_GET, epdata->eix, &string_val) == OK)
         {
            jsstr = JS_NewStringCopyZ( cx, (char *)string_val );
            *vp = STRING_TO_JSVAL( jsstr );
         }
         else
            jsbRetVal=JS_FALSE;
         break;

      case ENTRY_PROP_VALUE:
         if (MessageToControl( epdata->form, epdata->cix, FM_ENTRY_GET, epdata->eix, &string_val) == OK)
         {
            jsstr = JS_NewStringCopyZ( cx, (char *)string_val );
            *vp = STRING_TO_JSVAL( jsstr );
         }
         else
            jsbRetVal=JS_FALSE;
         break;

      case ENTRY_PROP_SELECTED:
         if (MessageToControl( epdata->form, epdata->cix, FM_SELECTED, epdata->eix, &bool_val) == OK)
            *vp = BOOLEAN_TO_JSVAL( bool_val );
         else
            jsbRetVal=JS_FALSE;
         break;

      case ENTRY_PROP_DEFAULT:
         if (MessageToControl( epdata->form, epdata->cix, FM_DEFAULT, epdata->eix, &bool_val) == OK)
            *vp = BOOLEAN_TO_JSVAL( bool_val );
         else
            jsbRetVal=JS_FALSE;
         break;

      case ENTRY_PROP_INDEX:
         *vp = INT_TO_JSVAL( epdata->eix );
         break;

      default:
         break;
      }
   }
   
   return(jsbRetVal);
}


/*****************************************************************************
*
* Function Name :   EntrySetProperty
* Description   :   Called when the javascript interpreter sets a property
*                   of the entry object
*
* Parameters    :   cx  - Current Java Script Context
*                   obj - Pointer to object we are getting the property for
*                   id  - Id of the property we are getting
*                   vp  - Pointer to place to store the property value
* Returns       :   JSBool
*
*****************************************************************************/

static JSBool EntrySetProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
   jsint slot;
   JSBool jsbRetVal=JS_TRUE;
   ENTRY_PRIVATE_DATA *epdata;
   UBYTE *string_val;
   BOOLEAN bool_val;

   epdata = JS_GetPrivate( cx, obj );

   if (epdata != NULL &&
       JSVAL_IS_INT(id))
   {
      slot = JSVAL_TO_INT(id);
      
      switch (slot) 
      {
      case ENTRY_PROP_TEXT:
         if ( JSVAL_IS_STRING( *vp ))
         {
            string_val = (UBYTE *)JS_GetStringBytes( JSVAL_TO_STRING (*vp) );
            if (MessageToControl( epdata->form, epdata->cix, FM_TEXT_SET, epdata->eix, string_val) != OK)
               jsbRetVal=JS_FALSE;
         }
         break;

      case ENTRY_PROP_VALUE:
         if ( JSVAL_IS_STRING( *vp ))
         {
            string_val = (UBYTE *)JS_GetStringBytes( JSVAL_TO_STRING (*vp) );
            if (MessageToControl( epdata->form, epdata->cix, FM_ENTRY_SET, epdata->eix, string_val) != OK)
               jsbRetVal=JS_FALSE;
         }
         break;

      case ENTRY_PROP_SELECTED:
         if ( JSVAL_IS_BOOLEAN( *vp ))
         {
            bool_val = (BOOLEAN)JSVAL_TO_BOOLEAN( *vp );
            if (MessageToControl( epdata->form, epdata->cix, FM_SELECT, epdata->eix, &bool_val) != OK)
               jsbRetVal=JS_FALSE;
         }
         break;

      default:
         break;
      }
   }
   
   return(jsbRetVal);
}

#endif /* FORMS_INCLUDED */
