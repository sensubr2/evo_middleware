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
*  Task/Module Name    :  Forms List Handler
*  File Name           :  fm_list.c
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
*  $Revision:   1.53.1.0  $$Author:   sujayb  $$Date:   Feb 09 2007 10:22:14  $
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
#include "eventhdl.h"
#include "css.h"
#include "table.h"
#include "fontman.h"

typedef struct _list_entry
{
	UBYTE *value;
	UBYTE *text;
} LIST_ENTRY ;

typedef struct _list_data
{
   UBYTE *name;
   LIST_CONTROL control;
   TAG list_tag;
   USHORT no_lines;
   TAG *text_tag;
   USHORT no_entries;
   USHORT default_entry;
   LIST_ENTRY *entry;
   BOOLEAN active;
   FORM_TAG form;
} LIST_DATA;

static JAVASCRIPT_CAPTURED_EVENTS *current_list_js_events = NULL;
static USHORT index_when_focused; /* The selected index of the current list */
                                  /* as it recieved focus */

static LIST_DATA *current_list = NULL;
static USHORT widest_option;


static void HighlightList(void *data);
static void DehighlightList(void *data);
static void DeleteList(void *data);
static STATUS EventHdlList(void *data, ULONG event, ULONG eventMask, void *payload);
static STATUS FormListHandler( CONTROL_TAG control_data, FORM_MESSAGE msg, USHORT msg_qualifier, void *msg_data);
static USHORT ListLengthReporter(TAG list_tag);
static STATUS ListCallback(TAG tag, ULONG msg, void *payload);

static const ACTOBJ_METHODS list_methods = { HighlightList, DehighlightList, DeleteList, EventHdlList };


/*******************************************************************************
*
*  Function Name : CreateList
*  Descrippion   : This function creates a password input from the given data
*
*  Parameters    : size     - list size
*                  sel_name - List name
*  Returns       : STATUS
*
******************************************************************************/
STATUS CreateList(UBYTE *sel_name, USHORT size, JAVASCRIPT_CAPTURED_EVENTS *js_events)
{
    if ( GetCurrentForm() != NULL )
    {
        if ( current_list == NULL )
        {
            if( size == 0 ) 
            {
                size = 1;
            }
            
            current_list = (LIST_DATA *)BROWSER_malloc( sizeof( LIST_DATA ));
            if ( current_list != NULL )
            {
                current_list->name  = StringToDynamicMemory( sel_name );
                current_list->list_tag = NULL;
                current_list->text_tag = NULL;
                current_list->no_lines = size;
                current_list->no_entries = 0;
                current_list->entry = NULL;
                current_list->default_entry = 0;
                current_list->form = GetCurrentForm( );
                current_list_js_events = js_events;
                
                widest_option = 0;
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"CreateList: current_list");
            }
        }
    }
    
    return OK;
}

/*******************************************************************************
*
*  Function Name : EndList
*  Descrippion   : This function is called when we have got to the end of a list
*
*  Parameters    : None
*  Returns       : STATUS
*
******************************************************************************/
STATUS EndList(void)
{
    USHORT i;
    OSDOBJLISTSTRINGFONT_TRUECOLOUR_C list_obj = { OSDOBJ_TYPE_STRING_FONT_TRUECOLOUR_LIST };
    FONT_FORMAT_TRUECOLOUR*pff;
    OSDOBJFORMAT_TRUECOLOUR*normal_format;
    ACTOBJ *actobj;
    USHORT border_width = 0;

    if ( current_list != NULL && current_list->no_entries != 0)
    {
        normal_format = GetCurrentObjectFormat();
        pff = GetCurrentFontFormat();

        /* Determine the border width */
        border_width = normal_format->border_width < DEFAULT_BORDER_WIDTH ? DEFAULT_BORDER_WIDTH : normal_format->border_width;
        
        /* common properties for list objects */
        list_obj.width = widest_option + (USHORT)(2 * border_width);  /* need temp value to create object with */
        list_obj.height = GetCurrentLineSpacing();
		if (!list_obj.height)
		{
			list_obj.height = CalculateFontLineSpacing(pff);
		}

        list_obj.format = normal_format;        
        list_obj.font_format = pff;
        
        /* Set the margins for the list object */
        list_obj.lm = border_width;
        list_obj.rm = border_width;
        list_obj.tm = border_width;
        list_obj.bm = border_width;

        list_obj.Callback = ListCallback;    
        
        current_list->text_tag = (TAG *)BROWSER_malloc( sizeof( TAG ) * current_list->no_lines); 
        if ( current_list->text_tag == NULL )
        {
            Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"EndList: current_list->text_tag");
            DeleteList( current_list );
        }
        else
        {
            /* create an object for each row of the list */
            for(i=0; i<current_list->no_lines; i++)  
            {
                if ( i != 0 || AtStartOfLine() == FALSE )
                {
                    NewLine(0);  /* force each row onto a new line */
                }
                current_list->text_tag[i] = AddObject(&list_obj, normal_format->border_width, IA_TEXT, TT_STRING, 0);	
                
                if ( current_list->text_tag[i] != NULL )
                {
                    APISetListObjExtraData( current_list->text_tag[i], &current_list, sizeof( LIST_DATA * ) );
                }
                else
                {
                    current_list->no_lines = i;
                }
            }		
            
            /* set-up Core current_list->control structure */
            current_list->control.obj_group = current_list->text_tag;
            current_list->control.group_size = current_list->no_lines;
            current_list->control.initial_highlight = 0;
            current_list->control.initial_index = current_list->default_entry;
            current_list->control.ListLength = ListLengthReporter;
            current_list->control.h_v = FALSE;  /* vertical list */
            current_list->control.spacing = GetCurrentLineSpacing();
            current_list->control.list_algorithm = LST_ALG_MOVING_EDGE_FIRST;
            current_list->active = FALSE;
            
            APICreateList(&current_list->control, &current_list->list_tag);	
            actobj = AddActobj(current_list->text_tag[0], current_list, &list_methods, 0, FALSE, FALSE);
            
            for(i=0; i<current_list->no_lines; i++)
            {	
                APIDrawOSDObject(current_list->text_tag[i], DR_ALL);
            }
            
            FormRegisterControl( (CONTROL_TAG)current_list, FormListHandler, actobj, current_list_js_events);
            current_list_js_events = NULL;
            current_list = NULL;
        }
    }
    
    return OK;
}

/*******************************************************************************
*
*  Function Name : AddOption
*  Descrippion   : This function is called when we have got a list entry
*
*  Parameters    : None
*  Returns       : STATUS
*
******************************************************************************/
STATUS AddOption( UBYTE *option_value, BOOLEAN sel_selected )
{
    UBYTE *ptext;	
    UBYTE text[MAX_OPTION_TEXT];
    USHORT str_width;
    FONT_FORMAT_TRUECOLOUR*pff;
    LIST_ENTRY *entry;
    FRAME *frame;
    
    MessageToForm( GetCurrentForm(), FM_FRAME, 0, &frame);
    
    if ( current_list != NULL )
    {
		UBYTE tmp_c;
        ptext = text;

		GetCharacter(frame, &tmp_c);
        
        while( (ptext-text) < MAX_OPTION_TEXT )
        {
			GetCharacter(frame, ptext);
            if(*ptext == '<') /* pull the text string out until reach a start of tag character */
            {
                ReturnCharacter(frame, *ptext);
                *(ptext++) = '\0';			
                break;
            }
            else
            {
                ptext++;
            }
        }
        if ( (ptext-text) == MAX_OPTION_TEXT )
        {
            text[MAX_OPTION_TEXT-1] = '\0';
        }
        
        if ( current_list->no_entries == 0 )
        {
            current_list->entry = BROWSER_malloc( sizeof( LIST_ENTRY ));
        }
        else
        {
            current_list->entry = BROWSER_realloc( current_list->entry,
                sizeof( LIST_ENTRY ) * ( current_list->no_entries + 1 ) );
        }
        
        if ( current_list->entry == NULL )
        {
            Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"AddOption: current_list->entry");
            DeleteList( current_list );
        }
        else
        {
            entry = &current_list->entry[ current_list->no_entries ];
            entry->value = StringToDynamicMemory( option_value );
            entry->text  = StringToDynamicMemory( text );
            if ( sel_selected != FALSE )
            {
                current_list->default_entry = current_list->no_entries;
            }
            
            current_list->no_entries++;
            
            /* determine widest option for list box width
            ...assuming the HTML style has already been set */
            pff = GetCurrentFontFormat();
            
            APIStringFontWidthTruecolour((UBYTE *)text, pff, (USHORT *)&str_width);
            
            if(str_width > widest_option) 
            {
                widest_option = str_width;
            }
        }
    }
    
    return OK;
}

/*******************************************************************************
*
*  Function Name : EndOption
*  Descrippion   : This function is called when we have got to the 
*                  end of a list entry
*
*  Parameters    : None
*  Returns       : STATUS
*
******************************************************************************/
STATUS EndOption(void)
{
    /* nothing required */
    return OK;
}

/*******************************************************************************
*
*  Function Name : CleanUpLists
*  Descrippion   : This function is called when we have had an error and
*                  we want to make sure that we leave everything clean
*
*  Parameters    : None
*  Returns       : Nothing
*
******************************************************************************/
void CleanUpLists(void)
{
    if (current_list != NULL)
    {
        DeleteList( current_list );
    }
}

/*******************************************************************************
*
*  Function Name : HighlightList
*  Description   : This function is called by the active object manager when
*                  the list recieves focus
*
*  Parameters    : data - pointer to data identifying the list
*  Returns       : Nothing
*
******************************************************************************/
static void HighlightList(void *data)
{
    TAG tag;
    LIST_DATA *list = data;
    
    if( list->list_tag != NULL )
    {
        APIGetCurrentListItem( list->list_tag, &tag);
        if ( tag != NULL)
        {
            HighlightOSDObject(tag);
        }
        list->active = TRUE;
        SetActiveForm( list->form );
        APIGetListPos( list->list_tag, &index_when_focused );
        /* Fire Javascript onFocus event */
        JavascriptEventHandler( EV_BROWSER_ONFOCUS, NULL);
    }
}

/*******************************************************************************
*
*  Function Name : DehighlightList
*  Description   : This function is called by the active object manager when
*                  the list looses focus
*
*  Parameters    : data - pointer to data identifying the list
*  Returns       : Nothing
*
******************************************************************************/
static void DehighlightList(void *data)
{
    TAG tag;
    LIST_DATA *list = (LIST_DATA *)data;
/*    OSDOBJFORMAT *pf;*/
	 OSDOBJFORMAT_TRUECOLOUR*pf;
    USHORT index_now;
    
    if( list->list_tag != NULL )
    {
        APIGetCurrentListItem(list->list_tag, &tag);
        if ( tag != NULL)
        {
           /* APIGetOSDObjectFormat(tag, (const OSDOBJFORMAT **)&pf);*/
              APIGetOSDObjectFormatTrueColour(tag, (const OSDOBJFORMAT_TRUECOLOUR**)&pf);		   
            pf->border_colour1 = pf->fill_colour;
	   /*APISetOSDObjectFormat( tag, pf);*/
	      APISetOSDObjectFormatTrueColour( tag, pf);	   
            APIDrawOSDObject( tag, DR_ALL);
        }
        list->active = FALSE;
        SetActiveForm( NULL );
        APIGetListPos( list->list_tag, &index_now );
        if ( index_when_focused != index_now )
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
*  Function Name : DeleteList
*  Description   : This function is called by the active object manager when
*                  the list is being deleted
*
*  Parameters    : data - pointer to data identifying the list
*  Returns       : Nothing
*
******************************************************************************/
static void DeleteList(void *data)
{
    LIST_DATA *list = data;
    USHORT i;
    
    if ( list->list_tag != NULL )
    {
        APIDeleteList(list->list_tag);
    }
    
    if ( list->text_tag != NULL )
    {
        for (i=0; i<list->no_lines; i++)
        {
            APIDeleteObject_TrueColour( list->text_tag[i] );
        }
        
        BROWSER_free( list->text_tag );
        list->text_tag = NULL;
    }
    if ( list->entry != NULL)
    {
        for (i=0; i<list->no_entries; i++)
        {
            if ( list->entry[i].value )
            {
                BROWSER_free( list->entry[i].value );
                list->entry[i].value = NULL;
            }
            if ( list->entry[i].text )
            {
                BROWSER_free( list->entry[i].text );
                list->entry[i].text = NULL;
            }
        }
        BROWSER_free( list->entry );
        list->entry = NULL;
    }
    if ( list->name != NULL)
    {
        BROWSER_free( list->name );
        list->name = NULL;
    }
    
    BROWSER_free( list );
}

/*******************************************************************************
*
*  Function Name : EventHdlList
*  Description   : This function is called by the active object manager when
*                  the list is being sent an event
*
*  Parameters    : data - pointer to data identifying the list
*                  event     - event we are recieving
*                  eventMask - The mask for this event type
*                  payload   - Pointer to the event payload
*  Returns       : STATUS
*
******************************************************************************/
static STATUS EventHdlList( void *data, ULONG event, ULONG eventMask, void *payload)
{
    STATUS status=STATUS_CONTINUE;
    LIST_DATA *list = data;
    
    switch(event)
    {
        case EV_IR_KEY_CHANNEL_UP:
        case EV_FP_KEY_CHANNEL_UP:
            status = APIListManHandleEvent( list->list_tag, EV_LM_PREV_ITEM, NULL);
            break;
        
        case EV_IR_KEY_CHANNEL_DN:
        case EV_FP_KEY_CHANNEL_DN:
            status = APIListManHandleEvent( list->list_tag, EV_LM_NEXT_ITEM, NULL);			
            break;		
        
        default:
            status = ActobjDefaultHandler( data, event, eventMask, payload);
            break;
    }
    return status;
}

/*******************************************************************************
*
*  Function Name : FormListHandler
*  Description   : This function is called by the form manager to send
*                  messages to this control
*
*  Parameters    : control_data - pointer to data identifying the checkbox
*                  msg          - enum identifying the message
*                  msg_qualifier - Some extra quantiy for the message 
*                                  where required
*                  msg_data     - pointer to message data
*  Returns       : STATUS - OK for success
*
******************************************************************************/
static STATUS FormListHandler( CONTROL_TAG control_data, FORM_MESSAGE msg, USHORT msg_qualifier, void *msg_data)
{
    ULONG length;
    LIST_DATA *list = (LIST_DATA *)control_data;
    USHORT entry;
    FORM_POST_DATA *formData = NULL;
    STATUS status = OK;
    
    switch( msg )
    {
        case FM_NAME:
            *((UBYTE **)msg_data) = list->name;
            break;
        
        case FM_TYPE:
            *((FORM_TYPE *)msg_data) = FT_SELECT;
            break;
        
        case FM_LENGTH:
            *((USHORT *)msg_data) = list->no_entries;
            break;
        
        case FM_SELECTEDINDEX:
            if ( msg_qualifier == FALSE )
            {
                APIGetListPos( list->list_tag, (USHORT *)msg_data );
            }
            else
            {
                APISetListPos( list->list_tag, *(USHORT *)msg_data );
            }
            break;
        
        case FM_ENTRY_GET:
            if ( msg_qualifier < list->no_entries )
            {
                *((UBYTE **)msg_data) = list->entry[msg_qualifier].value;
            }
            break;
        
        case FM_ENTRY_SET:
            if ( msg_qualifier < list->no_entries )
            {
                if ( list->entry[msg_qualifier].value != NULL )
                {
                    BROWSER_free( list->entry[msg_qualifier].value );
                    list->entry[msg_qualifier].value = NULL;
                }
            
                list->entry[msg_qualifier].value = StringToDynamicMemory( (UBYTE *)msg_data );
            }
            break;
        
        case FM_TEXT_GET:
            if ( msg_qualifier < list->no_entries )
                *((UBYTE **)msg_data) = list->entry[msg_qualifier].text;
            break;
        
        case FM_TEXT_SET:
#if 0
            /*      Very hard to redraw the list so we will disable this for now */
            if ( msg_qualifier < list->no_entries )
            {
                if ( list->entry[msg_qualifier].text != NULL )
                {
                    BROWSER_free( list->entry[msg_qualifier].text );
                    list->entry[msg_qualifier].text = NULL;
                }
            
                list->entry[msg_qualifier].text = StringToDynamicMemory( (UBYTE *)msg_data );
                /* ??? Code to update the list */
            }
#endif
            break;
        
        case FM_SELECTED:
            if ( msg_qualifier < list->no_entries &&
                (APIGetListPos( list->list_tag, &entry ) == OK) &&
                entry == msg_qualifier )
                *((BOOLEAN *)msg_data) = TRUE;
            else
                *((BOOLEAN *)msg_data) = FALSE;
            break;
        
        case FM_DEFAULT:
            if ( msg_qualifier < list->no_entries &&
                list->default_entry == msg_qualifier )
                *((BOOLEAN *)msg_data) = TRUE;
            else
                *((BOOLEAN *)msg_data) = FALSE;
            break;
        
        case FM_SELECT:
            if ( (*(BOOLEAN *)msg_data) != FALSE )
            {
                if ( msg_qualifier < list->no_entries)
                    APISetListPos( list->list_tag, msg_qualifier );
            }
            break;
        
        case FM_SUBMIT:
        
            /* HTML4 sec 17.13.2 */
            if (list->name && *(list->name))
            {
                /* Get the currently selected entry */
                if (APIGetListPos( list->list_tag, &entry ) == OK)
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
                        length = URLEncodeString(list->name, formData->dataPtr);
                        formData->dataPtr += length;
                    
                        *(formData->dataPtr)++ = '=';
                    
                        /* Fill in the field value */
                        if (list->entry[entry].value && *(list->entry[entry].value))
                        {
                            length = URLEncodeString(list->entry[entry].value,
                                formData->dataPtr);
                            formData->dataPtr += length;
                        }
                        else
                        {
                            length = URLEncodeString(list->entry[entry].text,
                                formData->dataPtr);
                            formData->dataPtr += length;
                        }
                    }
                    else
                    {
                        status = ERROR;
                    }
                }
            }
            break;
        
        case FM_QUERY_SUBMIT_LENGTH:
        
            /* Need a name to submit the value */
            if (list->name && *(list->name))
            {
                /* Must have a list item selected */
                if (APIGetListPos(list->list_tag, &entry) == OK)
                {
                    length = GetURLEncodedLength(list->name);
                
                    /* Get the length of the value */
                    if (list->entry[entry].value && *(list->entry[entry].value))
                    {
                        length += GetURLEncodedLength(list->entry[entry].value);
                    }
                    else if (list->entry[entry].text && *(list->entry[entry].text))
                    {
                        length += GetURLEncodedLength(list->entry[entry].text);
                    }
                
                    /* Will need both & and = if other fields proceed
                    this field, otherwise will just need a = to
                    seperate the field name and value */
                    length += (*((ULONG *)msg_data)) ? 2 : 1;
                
                    *((ULONG *)msg_data) += length;
                }
            }
            break;
        
        case FM_RESET:
            APISetListPos( list->list_tag, list->default_entry );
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
        
        default:
            status = FE_MESSAGE_NOT_HANDLED;
            break;
    }

    return status;
}

/*******************************************************************************
*
*  Function Name : ListLengthReporter
*  Description   : This function is called by the osd list object manager when
*                  it wants to know the size of the list
*
*  Parameters    : list_tag - the tag identifying the list we are interested in
*  Returns       : Nothing
*
******************************************************************************/
static USHORT ListLengthReporter( TAG list_tag )
{
    LIST_DATA *list;
    TAG item;
    
    if (current_list && (current_list->list_tag == list_tag))
    {
        list = current_list;
    }
    else
    {
        APIGetCurrentListItem( list_tag, &item );
        APIGetListObjExtraData( item, &list, sizeof( LIST_DATA * ));
    }
    
    if ( list != NULL )
    {
        return( list->no_entries );
    }
    else
    {
        return( 1 );
    }
}

/*******************************************************************************
*
*  Function Name : ListCallback
*  Description   : This function is called by the osd list object manager when
*                  to send a message to the list
*
*  Parameters    : tag     - the tag identifying the list item we are interested in
*                  msg     - message we are recieving
*                  patload - message payload
*  Returns       : Nothing
*
******************************************************************************/

static STATUS ListCallback( TAG tag, ULONG msg, void *payload )
{
    USHORT lst_index;
    STATUS status;
    LIST_DATA *list;
    OSDOBJFORMAT_TRUECOLOUR *pf;
    
    APIGetListObjExtraData( tag, &list, sizeof( LIST_DATA * ));
    
    switch(msg)
    {
        case EV_IR_KEY_SELECT:
        case EV_FP_KEY_SELECT:
            status=LM_HANDLED_OK;
            break;
        
        case LMMSG_SET_DATA:
            lst_index = ((LMPL_SET_DATA*)payload)->list_index;
            if(lst_index == SET_DATA_NULL)
            {
                APISetStringFontObjText(tag, (const UBYTE *)"");
            }
            else
            {
                APISetStringFontObjText(tag, (const UBYTE *)(list->entry[lst_index].text));
            }
            if(!(((LMPL_SET_DATA*)payload)->init))
            {
                APIDrawOSDObject( tag, DR_ALL );
            }
            status=LM_HANDLED_OK;
            break;
        
        case LMMSG_LOSE_FOCUS:
/*            APIGetOSDObjectFormat(tag, (const OSDOBJFORMAT **)&pf);*/
		APIGetOSDObjectFormatTrueColour(tag, (const OSDOBJFORMAT_TRUECOLOUR**)&pf);

            pf->border_colour1 = pf->fill_colour;

/*            APISetOSDObjectFormat( tag, pf);*/
            APISetOSDObjectFormatTrueColour( tag, pf);

            if(((LMPL_GAIN_FOCUS*)payload)->ok_draw_obj)
            {
                APIDrawOSDObject( tag, DR_ALL );
            }
            status=LM_HANDLED_OK;
            break;
        
        case LMMSG_GAIN_FOCUS:         
/*            APIGetOSDObjectFormat(tag, (const OSDOBJFORMAT **)&pf);*/
            APIGetOSDObjectFormatTrueColour(tag, (const OSDOBJFORMAT_TRUECOLOUR**)&pf);
            if ( list->active == FALSE )
            {
                pf->border_colour1 = pf->fill_colour;
              /*  APISetOSDObjectFormat(tag, pf);*/
		APISetOSDObjectFormatTrueColour(tag, pf);
            }
            else
            {
                pf->border_colour1 = pf->border_colour2;
                /*APISetOSDObjectFormat(tag, pf);*/
			APISetOSDObjectFormatTrueColour(tag, pf);	
                pf->border_colour1 = pf->fill_colour;
            }
            if(((LMPL_GAIN_FOCUS*)payload)->ok_draw_obj)
            {
                /*APIDrawOSDObject(tag, DR_ALL);*/
			APISetOSDObjectFormatTrueColour(tag, pf);
                pf->border_colour1 = pf->fill_colour;
            }
            status=LM_HANDLED_OK;
            break;
        
        default:
            status=LM_NOT_HANDLED;
            break;
    }
    
    return(status);
}

#endif /* FORMS_INCLUDED */
