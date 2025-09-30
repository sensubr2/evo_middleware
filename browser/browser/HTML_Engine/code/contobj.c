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
*  Task/Module Name    :  Content object handler
*  File Name           :  contobj.c
*  Author              :  Steve Taylor
*  Originated          :  Peter Rogers
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.96  $$Author:   gibsonw  $$Date:   Mar 10 2005 13:06:06  $
*
******************************************************************************/

#include <string.h>
#include <stdio.h>
#include <ctype.h> /* for tolower */

#include "brow_cfg.h"

#if API >= 40
#include "xtvtypes.h"
#endif


#include "type.h"
#include "apitype.h"
#include "apiofs.h"
#include "apigui.h"
#include "api_ieng.h"

#include "jsapi.h"

#include "brow_lib.h"

#include "hditype.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"

#include "appmgr.h"

#include "frame.h"
#include "browser.h"
#include "contobj.h"
#include "htmlpars.h"

/* define three possible sizes of temp HTML buffer (for document.write) */
/* if the first allocation fails, try the next one etc. */
#define MAX_TEMP_HTML_BUFFER_BYTES1	(16384)
#define MAX_TEMP_HTML_BUFFER_BYTES2	(8192)
#define MAX_TEMP_HTML_BUFFER_BYTES3	(4096)

/* Hexadecimal character to decimal number conversions */
#define HEX_TO_DEC(c) (((c) >= '0' && (c) <= '9') ? (c) - '0' : \
                       (((c) >= 'A' && (c) <= 'F') ? (c) - 'A' + 10 : \
                        (((c) >= 'a' && (c) <= 'f') ? (c) - 'a' + 10 : 3)))

/* CQ6736 WG: Pre-determined URL encoded lengths of ASCII characters.
   Ensure the encoded length of a space character is 1 as it will
   be converted to '+' not %20 during encoding. */
static const UBYTE f_urlEncodedCharLen[256] =
/*   0 1 2 3 4 5 6 7 8 9 A B C D E F */
   { 3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
	 3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
	 1,1,3,3,1,3,3,1,1,1,1,3,1,1,1,3, /*  !"#$%&'()*+,-./	 */
     1,1,1,1,1,1,1,1,1,1,3,3,3,3,3,3, /* 0123456789:;<=>?	 */
	 3,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1, /* @ABCDEFGHIJKLMNO  */
	 1,1,1,1,1,1,1,1,1,1,1,3,3,3,3,1, /* PQRSTUVWXYZ[\]^_	 */
	 3,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1, /* `abcdefghijklmno	 */
	 1,1,1,1,1,1,1,1,1,1,1,3,3,3,3,3, /* pqrstuvwxyz{\}~	DEL */
	 3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
	 3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
	 3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
	 3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
	 3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
	 3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
	 3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
	 3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3 };

/* this buffer can have dynamic HTML put in it */
/* and is read in pref. to the main frame buffer until empty */
static ULONG temp_html_buffer_level=0;
static ULONG temp_html_buffer_size=0;
static UBYTE *temp_html_buffer=NULL;
static UBYTE *temp_html_buffer_p=NULL;

typedef struct content_obj_list_item
{
    CONTENT_OBJ *content_obj;
    struct content_obj_list_item *next;
} CONTENT_OBJ_LIST_ITEM;

#ifdef FEATURE_APPLICATION_SIGNING

static CONTENT_OBJ_LIST_ITEM_PENDING *f_ContentObjectListPending = NULL;
#endif

static CONTENT_OBJ_LIST_ITEM *f_ContentObjectList=NULL;

/* Used for monitoring DSMCC object updates */
typedef struct monitored_object_list_item
{
    FRAME *frame;
    TAG tag;
    struct monitored_object_list_item *next;
} MONITORED_OBJECT_LIST_ITEM;

static MONITORED_OBJECT_LIST_ITEM *f_MonitoredObjectList = NULL;

static void ResetLocalHTMLBuffer(void);
static BOOLEAN GetContentRequestHtmlDecodePauseStatus(CONTENT_TYPE type);
static CONTENT_OBJ *RequestContentObjectAppSignNotRequired(UBYTE *szFullName, CONTENT_TYPE content_type);
static STATUS RetryContentObjectAppSignNotRequired(void);



#ifdef FEATURE_APPLICATION_SIGNING
static CONTENT_OBJ *RequestContentObjectAppSignRequired(UBYTE *szFullName, CONTENT_TYPE content_type);
static STATUS      RetryContentObjectAppSignRequired(void);
static STATUS      UpdatePendingObjectListDifferentSecurityContext(UBYTE *full_name, CONTENT_TYPE content_type, CONTENT_OBJ *content_obj);
static void        FreeContentObjectDiffSecurityContext(CONTENT_OBJ *obj);

#endif/*FEATURE_APPLICATION_SIGNING*/





/**********************************************************
*  Function Name  : SplitURL
*  
*  Parameters     : Pointer to scheme type variable or NULL if not required
*					Pointers to required strings or NULL if string not required
*
*  Description    : Split up a URL of the form:
*
*                   scheme:[//hostname[:port]]/pathname[[#hash] | [?search]]
*
*                   NB: Returned strings are dynamically allocated and must be freed
*
***********************************************************/

void SplitURL(UBYTE *szFullURL, URL_SCHEME_TYPE *url_scheme_type, 
		   	     UBYTE **szScheme, UBYTE **szHostname, UBYTE **szPort, 
                 UBYTE **szPathname, UBYTE **szSearch, UBYTE **szHash)
{
	ULONG scheme_len	=	0;
	ULONG hostname_len	=	0;
	ULONG port_len		=	0;
	ULONG path_len		=	0;
	ULONG search_len	=	0;
	ULONG hash_len		=	0;

	UBYTE *scheme		=	NULL;
	UBYTE *hostname		=	NULL;
	UBYTE *port			=	NULL;
	UBYTE *path			=	NULL;
	UBYTE *search		=   NULL;
	UBYTE *hash			=	NULL;

	/* Parse pass one, get lengths of elements */

	APIDecodeURL( szFullURL, NULL, NULL, &scheme_len, NULL, &hostname_len, NULL, &port_len, NULL, &path_len, NULL, &search_len, NULL, &hash_len );

	/* Allocate storage required to store elements */

	if ( szScheme )
	{
		if ( scheme_len )
		{
            scheme = BROWSER_malloc( (size_t)scheme_len + 1 );
			*szScheme = scheme;
			if ( scheme == NULL )
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"SplitURL: *szScheme");
			}
		} else {
			*szScheme = NULL;
		}
	}

	if ( szHostname )
	{
		if ( hostname_len )
		{
            hostname = BROWSER_malloc( (size_t) hostname_len + 1 );
			*szHostname = hostname;
			if ( hostname == NULL )
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"SplitURL: *szHostname");
			}
		} else {
			*szHostname = NULL;
		}
	}

	if ( szPort )
	{
		if ( port_len )
		{
            port = BROWSER_malloc( (size_t) port_len + 1 );
			*szPort = port;
			if ( port == NULL )
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"SplitURL: *szPort");
			}
		} else {
			*szPort = NULL;
		}
	}

	if ( szPathname )
	{
		if ( path_len )
		{
            path = BROWSER_malloc( (size_t) path_len + 1 );
			*szPathname = path;
			if ( path == NULL )
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"SplitURL: *szPathname");
			}
		} else {
			*szPathname = NULL;
		}
	}

	if ( szSearch )
	{
		if ( search_len )
		{
            search = BROWSER_malloc( (size_t) search_len + 1 );
			*szSearch = search;
			if ( search == NULL )
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"SplitURL: *szSearch");
			}
		} else {
			*szSearch = NULL;
		}
	}

	if ( szHash )
	{
		if ( hash_len )
		{
            hash = BROWSER_malloc( (size_t) hash_len + 1 );
			*szHash = hash;
			if ( hash == NULL )
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"SplitURL: *szHash");
			}
		} else {
			*szHash = NULL;
		}
	}

	/* Second pass on the parsing, read elements to memory store */

	APIDecodeURL( szFullURL, url_scheme_type, scheme, NULL, hostname, NULL, port, NULL, path, NULL, search, NULL, hash, NULL );
}

/**********************************************************
*  Function Name : UpdatePendingObjectList
*  
*  Parameters    : 
*
*  Description   : update the global f_ContentObjectList with the specified
*                  content object.
*                  
***********************************************************/
static STATUS UpdatePendingObjectList(UBYTE *full_name, CONTENT_TYPE content_type, CONTENT_OBJ *content_obj)
{
    STATUS ret;
    CONTENT_OBJ_LIST_ITEM *new_list_item;

    content_obj->content_type = content_type;
    content_obj->data = NULL;
    content_obj->data_ptr = NULL;
    content_obj->szSrc = full_name;
    content_obj->data_requested = TRUE;
    content_obj->retry_acquisition = FALSE;	/* added by K.C 16 June */

    /* insert the new content object into the list of outstanding requests */
    new_list_item = BROWSER_malloc((size_t) sizeof(CONTENT_OBJ_LIST_ITEM));
    if (new_list_item)
    {
		CONTENT_OBJ_LIST_ITEM *tmp = f_ContentObjectList;
		
        new_list_item->content_obj = content_obj;
        new_list_item->next = NULL;

		while (tmp && tmp->next)
		{
			tmp = tmp->next;
		}
		if (tmp)
		{
			tmp->next = new_list_item;
		}
		else
		{
	        f_ContentObjectList = new_list_item;
		}

        ret = OK;
    }
    else
    {
        Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"UpdatePendingObjectList new_list_item");
        ret = ERROR;
    }
    return ret;
}

/**********************************************************
*  Function Name : AddContentObject
*  
*  Parameters    : 
*
*  Description   : Add a content object to the list of pending requests. No OFS
*                  calls are made BUT the object will be received through 
*                  EV_OFS_OBJECT_ACQUIRED. Used for instance to handle the result 
*                  of a APIOfsPostData().
*		URL format  
*		http://<host>[:<port>]/<path>?<searchpart> 
*		dsmcc://service_ref/path 
*		file://[<host>|"localhost"]/<path>  
*                  
***********************************************************/
CONTENT_OBJ *AddContentObject(UBYTE *szFullName, CONTENT_TYPE content_type, OBJ_TAG object_tag)
{
    CONTENT_OBJ             *content_obj=NULL;
    UBYTE                   *full_name;

#if defined(OUTPUT_DEBUG_INFO) && defined(OUTPUT_OBJECT_INFO)
    DEBUG_OutputDebugString("AddContentObject(%s, %d)\n", szFullName, content_type);
#endif
#ifdef OUTPUT_PROFILE_TIMING
    DEBUG_OutputProfileTiming("AddContentObject IN");
#endif

    full_name = (UBYTE *)BROWSER_malloc((size_t) (strlen((char *)szFullName)+1));
    if (full_name != NULL)
    {
        strcpy((char *)full_name, (char *)szFullName);

        content_obj = BROWSER_malloc(sizeof(CONTENT_OBJ));
        content_obj->object_tag = object_tag;
        if (content_obj != NULL)
        {
            UpdatePendingObjectList(full_name, content_type, content_obj);
        }
        else
        {
            Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"AddContentObject content_obj");
			BROWSER_free (full_name);
            full_name = NULL;
        }
    }
    else
    {
        Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"AddContentObject full_name");
    }

#ifdef OUTPUT_PROFILE_TIMING
    DEBUG_OutputProfileTiming("AddContentObject OUT");
#endif

    return(content_obj);
}

/**********************************************************
*  Function Name : RequestContentObject
*  
*  Parameters    : 
*
*  Description   : 
*		URL format  
*		http://<host>[:<port>]/<path>?<searchpart> 
*		dsmcc://service_ref/path 
*		file://[<host>|"localhost"]/<path>  
*                  
***********************************************************/
CONTENT_OBJ *RequestContentObject(UBYTE *szFullName, CONTENT_TYPE content_type)
{
    CONTENT_OBJ *content_obj=NULL;

#ifdef FEATURE_APPLICATION_SIGNING
    BOOLEAN hashfile_required = FALSE;
	APPMGRGetHashfileConfiguration(&hashfile_required);
	if(hashfile_required == FALSE)
	{
		content_obj = RequestContentObjectAppSignNotRequired(szFullName, content_type);
	}
	else
	{
		content_obj = RequestContentObjectAppSignRequired(szFullName, content_type);
	}
 #else
    content_obj = RequestContentObjectAppSignNotRequired(szFullName, content_type);
 #endif /*FEATURE_APPLICATION_SIGNING*/
    return(content_obj);
}

/*****************************************************************************
*
* Function Name :   RetryContentObject
* Description   :   retry object marked for acquisition 
*
* Parameters    :   
* Changes       :
* Returns       :  status
*
*****************************************************************************/
STATUS RetryContentObject(void)
{
    STATUS status = NOT_OK;
#ifdef FEATURE_APPLICATION_SIGNING

    BOOLEAN hashfile_required = FALSE;
    APPMGRGetHashfileConfiguration(&hashfile_required);
	if(hashfile_required == FALSE)
	{
		status  = RetryContentObjectAppSignNotRequired();
	}
	else
	{
		status  = RetryContentObjectAppSignRequired();
	}
#else
   status  = RetryContentObjectAppSignNotRequired();
#endif/*FEATURE_APPLICATION_SIGNING*/
    return(status);
}

/**********************************************************
*  Function Name : PeekContentObject
*  
*  Parameters    : ObjectTag
*
*  Description   : Retrieve a content object without removing
*                  it from the pending list.
*                  
***********************************************************/
CONTENT_OBJ *PeekContentObject(OBJ_TAG ObjectTag)
{
    CONTENT_OBJ *ret = NULL;
    CONTENT_OBJ_LIST_ITEM *current_ptr=f_ContentObjectList;

    while (current_ptr)
    {
        if (current_ptr->content_obj->object_tag == ObjectTag)
        {
            ret = current_ptr->content_obj;
            break; /* out of the while loop */
        }
        current_ptr = current_ptr->next;
    }

    return ret;
}


/**********************************************************
*  Function Name : GetContentObject
*  
*  Parameters    : 
*
*  Description   : 
*                  
***********************************************************/
CONTENT_OBJ *GetContentObject(OBJ_TAG ObjectTag)
{
    CONTENT_OBJ *ret = NULL;
    CONTENT_OBJ_LIST_ITEM *current_ptr=f_ContentObjectList;
    CONTENT_OBJ_LIST_ITEM *last_ptr=NULL;

    while(current_ptr)
    {
        if (current_ptr->content_obj->object_tag == ObjectTag)
        {
            ret = current_ptr->content_obj;

            if (ret != NULL)
            {
                /* CQ25281 WG : Enquire whether decoding of all HTML would have been paused
                   until this object was either acquired or not acquired from the OFS */
                BOOLEAN bWouldPauseHtmlDecode = GetContentRequestHtmlDecodePauseStatus(ret->content_type);

                /* Allow HTML decode to resume if paused for the request of this object */
                if (bWouldPauseHtmlDecode)
                {
                    SetHtmlDecodePauseStatus(FALSE);
                }
            }

            /* Remove the content object from the pending list */
            if (last_ptr)
            {
                last_ptr->next = current_ptr->next;
            }
            else
            {
                f_ContentObjectList = current_ptr->next;
            }
            BROWSER_free(current_ptr);
            current_ptr = NULL;
            break; /* out of the while loop */
        }
        last_ptr=current_ptr;
        current_ptr = current_ptr->next;
    }

    return ret;
}

/**********************************************************
*  Function Name : ClearAllPendingContentObjects
*  
*  Parameters    : 
*
*  Description   : 
*                  
***********************************************************/
void ClearAllPendingContentObjects(void)
{
    while(f_ContentObjectList)
    {
        /* Remove the content object from the pending list */
        if (f_ContentObjectList->content_obj)
        {
            FreeContentObject(f_ContentObjectList->content_obj);
        }
    }
}

/**********************************************************
*  Function Name : ContentObjectsPending
*  
*  Parameters    : 
*
*  Description   : Are we waiting for any content objects to load?
*                  
***********************************************************/
BOOLEAN ContentObjectsPending(void)
{
	return(f_ContentObjectList ? TRUE : FALSE);
}

/*****************************************************************************
*
* Function Name : ContentObjTypePending
* Description   : Determines whether we are waiting to receive a given content
*                 object type from the OFS.
*
* Arguments     : IN: type - Content object type
* Modifies      :
* Returns       : TRUE if we are waiting for this content object type or
*                 FALSE otherwise
*
*****************************************************************************/
BOOLEAN ContentObjTypePending(CONTENT_TYPE type)
{
    BOOLEAN rc = FALSE;
    CONTENT_OBJ_LIST_ITEM *entry = f_ContentObjectList;

    while (entry != NULL)
    {
        if (entry->content_obj->content_type == type)
        {
            rc = TRUE;
            break;
        }
        entry = entry->next;
    }
	return rc;
}

/**********************************************************
*  Function Name : FreeContentObject
*  
*  Parameters    : 
*
*  Description   : 
*                  
***********************************************************/
void FreeContentObject(CONTENT_OBJ *obj)
{
    CONTENT_OBJ_LIST_ITEM *temp;
    CONTENT_OBJ_LIST_ITEM *prev=NULL;
    CONTENT_OBJ_LIST_ITEM *ptr=f_ContentObjectList;

    if(obj)
    {    
        obj->data_available = FALSE;
        obj->data_requested = FALSE;
        obj->data = NULL;
        obj->data_ptr = NULL;

        if (obj->content_type == CT_HTML)
        {
			/* As we are freeing an HTML object, reset the document.write buffer */
	        ResetLocalHTMLBuffer();

			if ((obj->frame) && (obj->frame->content_obj))
			{
				obj->frame->content_obj = NULL;
				obj->frame=NULL;
			}
        }

        if (obj->szSrc)
        {
            BROWSER_free(obj->szSrc);
            obj->szSrc = NULL;
        }
        
        if(obj->object_tag)
        {
            APIOfsObjectClose(obj->object_tag);
            obj->object_tag = 0;
        }

        while (ptr)
        {
            if (ptr->content_obj && (ptr->content_obj==obj))
            {
                break; /* out of the while loop */
            }
            prev=ptr;
            ptr=ptr->next;
        }

        if (ptr) /* found obj in pending content object list - remove it! */
        {
            temp = ptr->next;
            BROWSER_free(ptr);
            ptr = NULL;
            if (prev)
            {
                prev->next = temp;
            }
            else
            {
                f_ContentObjectList = temp;
            }
        }

        BROWSER_free(obj);
    }
}

/**********************************************************
*  Function Name : ReturnCharacter
*  
*  Parameters    : 
*
*  Description   : this can only be done once per stream
*                  
***********************************************************/
void ReturnCharacter(FRAME *frame, UBYTE c)
{
    /* Can only return char to buffer if it was there in the first place */

    if ((temp_html_buffer_level) && (*(temp_html_buffer_p - 1) == c))
    {
        temp_html_buffer_level++;
        temp_html_buffer_p--;
    }
    else if ((frame->content_obj->data_ptr > frame->content_obj->data)
                && (*(frame->content_obj->data_ptr - 1) == c))
    {
        frame->content_obj->data_ptr--;
    }
}


/**********************************************************
*  Function Name : ResetLocalHTMLBuffer
*  
*  Parameters    : 
*
*  Description   : 
*                  
***********************************************************/
static void ResetLocalHTMLBuffer(void)
{
	temp_html_buffer_level = 0;

	/* Free the dynamically allocated buffer */
	if (temp_html_buffer)
	{
		BROWSER_free(temp_html_buffer);
		temp_html_buffer = NULL;
		temp_html_buffer_p = NULL;
		temp_html_buffer_size = 0;
	}
}

/**********************************************************
*  Function Name : GetCharacter
*  
*  Parameters    : FRAME and pointer to return character
*
*  Description   : 
*                  
***********************************************************/
BOOLEAN GetCharacter(FRAME *frame, UBYTE *c)
{
    if (frame->content_obj)
    {
        /* Read from the temporary buffer first */
        if(temp_html_buffer_level)
        {
            temp_html_buffer_level--;
			*c = *(temp_html_buffer_p++);
            return(TRUE);
        }
		/* CQ8292 WG : Check that we are not about to return a character
		   beyond the length of the content object data */
        else if(frame->content_obj->data && frame->content_obj->data_ptr && ((ULONG)(frame->content_obj->data_ptr - frame->content_obj->data)<frame->content_obj->size))
        {
			*c = (UBYTE)*(frame->content_obj->data_ptr++);
            return (TRUE);
        }
    }

    /* If you get here, there's no data left in buffer */
	*c = 0;
    return (FALSE);
}


/**********************************************************
*  Function Name : FillContentObject
*  
*  Parameters    : Content Object
*
*  Description   : Read the data into a buffer in the content object
*                  
***********************************************************/
STATUS FillContentObject(CONTENT_OBJ *obj, PL_OFS_OBJECT_ACQUIRED *pl)
{
    STATUS status=ERROR;

    if (pl->obj_ptr != NULL)
    {
        obj->data = pl->obj_ptr;
        obj->data_ptr = obj->data;
        obj->size = pl->object_size;
        status = OK;
    }
    else
    {
        status = NOT_OK; /* allow caller to recover - something must have failed in the Core */
    }

    return(status);
}

/**********************************************************
*  Function Name  : WriteTempHTMLBuffer
*  
*  Parameters     : 
*
*  Description    : assumes there is space and that there 
*					are no nested call to this ie the 
*					buffer is assumed to be empty before
***********************************************************/
void WriteTempHTMLBuffer(FRAME *frame, UBYTE *temp_html)
{		
	size_t temp_len = 0;

	if (frame && frame->content_obj)
	{
		if ((!temp_html_buffer) || (temp_html_buffer_level == 0))  /* there is nothing in the buffer at present */
		{
			/* Allocate a buffer if we don't already have one */
			if (!temp_html_buffer)
			{
				temp_html_buffer_size  = 0;

				/* Try three times with different buffer sizes, in case memory allocation fails */
				temp_html_buffer = BROWSER_malloc((size_t)  ( MAX_TEMP_HTML_BUFFER_BYTES1 + 1));
				if (temp_html_buffer)
				{
					temp_html_buffer_size = MAX_TEMP_HTML_BUFFER_BYTES1;
				}
				else
				{
					temp_html_buffer = BROWSER_malloc(MAX_TEMP_HTML_BUFFER_BYTES2 + 1);
					if (temp_html_buffer)
					{
						temp_html_buffer_size = MAX_TEMP_HTML_BUFFER_BYTES2;
					}
					else
					{
						temp_html_buffer = BROWSER_malloc(MAX_TEMP_HTML_BUFFER_BYTES3 + 1);
						if (temp_html_buffer)
						{
							temp_html_buffer_size = MAX_TEMP_HTML_BUFFER_BYTES3;
						}
						else
						{
							Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"WriteTempHTMLBuffer: temp_html_buffer");
						}
					}
				}
			}
			temp_html_buffer_p = temp_html_buffer; /* set pointer to begining */
			if (temp_html_buffer_p)
			{
				*temp_html_buffer_p = '\0';		
			}
		}

		if (temp_html_buffer_p && temp_html && *temp_html)
		{
			temp_len = strlen((char *)temp_html);
			
			if((temp_html_buffer_level + temp_len) < temp_html_buffer_size) /* there is space to copy this in */
			{				
				memcpy(temp_html_buffer + temp_html_buffer_level, temp_html, temp_len);
				*(temp_html_buffer + temp_html_buffer_level + temp_len) = '\0';
				temp_html_buffer_level += temp_len;		
			}			
			/* st240401 - cq2258 */
#ifdef REPORT_WARNINGS
			else
			{
				Browser_ReportWarning("document.write buffer full - ignoring characters until end of script\n");
			}
#endif
		}
	}
#ifdef REPORT_WARNINGS
	else
	{
		Browser_ReportWarning("document.write not supported after page load complete\n");
	}
#endif
}

/**********************************************************
*  Function Name  : EatWhiteSpace
*  
*  Description    : Reads characters until character is not white space.
*                   Next character read after return will be the first non-white space character
*					
*  Parameters     : 
*
*  Returns        : 
*					
***********************************************************/
void EatWhiteSpace(FRAME *frame)
{
    UBYTE c;
    BOOLEAN bFinished = FALSE;
    
    do
    {
		if (GetCharacter(frame, &c) == FALSE)
        {
            bFinished = TRUE;
        }
        else if(!IS_WHITE_SPACE(c))
        {
            ReturnCharacter(frame, c);
            bFinished = TRUE;
        }
    } while (!bFinished);
}

/* read chars until the specified character is found */
/* this will then be the next character read */
/**********************************************************
*  Function Name  : EatToEndTag
*  
*  Description    : Reads characters until END_TAG found
*                   Next character read after return will be the next char after END_TAG
*					
*  Parameters     : 
*
*  Returns        : 
*					
***********************************************************/
void EatToEndTag(FRAME *frame)
{
    UBYTE cc;
    BOOLEAN bFinished = FALSE;
    
    do
    {
		if (GetCharacter(frame, &cc) == FALSE)
        {
            bFinished = TRUE;
        }
        else if(cc == END_TAG)
        {
            ReturnCharacter(frame, cc);
            bFinished = TRUE;
        }                
    } while (!bFinished);
}

/*****************************************************************************
*
* Function Name : RequestPreloadObject
* Description   : Requests that a given OFS object is pre-loaded
*
* Arguments     : IN: szUrl - Pointer to a URL string that identifies the OFS
*                             object to preload
* Modifies      :
* Returns       : 
*
*****************************************************************************/
void RequestPreloadObject(UBYTE *szUrl)
{
    if (szUrl != NULL)
    {
#if defined(OUTPUT_DEBUG_INFO) && defined(OUTPUT_OBJECT_INFO)
        STATUS status = 
#endif
    
        /* Issue a pre-load request */
        APIOfsObjectPreload(szUrl);

#if defined(OUTPUT_DEBUG_INFO) && defined(OUTPUT_OBJECT_INFO)
        DEBUG_OutputDebugString("RequestPreloadObject: APIOfsPreloadObject(%s) => %d\n", szUrl, status);
#endif
    }
}

/*****************************************************************************
*
* Function Name : URLDecodeString
* Description   : URL decodes a given string e.g. %22such%20as%20this%21%22
*
* Parameters    : input  - Pointer to start of input string
*                 length - Number of characters to decode from input string
* Changes       :
* Returns       : UBYTE * - Decoded string
*
*****************************************************************************/
UBYTE *URLDecodeString(const UBYTE *input, ULONG length)
{
    UBYTE *inPtr = (UBYTE *)input;
    UBYTE *outPtr = NULL;
    UBYTE *szOutput = NULL;
    UBYTE *endBoundPos = NULL;
    ULONG encodedCharCount = 0;
    UBYTE c = 0;

    /* Must have a pointer to an input string and a length
       to decode */
    if (input && length)
    {
        /* Determine position of end string boundary so
           we don't have to keep calculating it */
        endBoundPos = (UBYTE *)input + length;

        /* Determine the number of encoded characters within
           the string */
        do
        {
            if (*(inPtr++) == '%')
            {
                ++encodedCharCount;
            }
        }
        while (inPtr < endBoundPos);

        /* Allocate the maximum amount of memory required to store
           the decoded string */
        szOutput = BROWSER_malloc((size_t)(length - (2 * encodedCharCount) + 1));

        if (szOutput)
        {
            inPtr = (UBYTE *)input;
            outPtr = szOutput;

            /* Copy each character from the input string converting any
               encoded characters appropriately */
            do
            {
                c = *(inPtr++);

                /* Start of encoded character... two hex digits should follow */
                if (c == '%')
                {
                    if (inPtr < endBoundPos)
                    {
                        c = HEX_TO_DEC(*inPtr);

                        if (++inPtr < endBoundPos)
                        {
                            c = (UBYTE)((c << 4) | HEX_TO_DEC(*inPtr));
                            ++inPtr;
                        }
                    }
                }
                /* Encoded space character */
                else if (c == '+')
                {
                    c = ' ';
                }
                *(outPtr++) = c;
            }
            while (inPtr < endBoundPos);

            /* Add null terminator to output */
            *outPtr = '\0';
        }
    }
    return szOutput;
}

/*****************************************************************************
*
* Function Name : GetURLEncodedLength
* Description   : Determines the length of an unencoded string if it were URL
*                 encoded i.e. any characters that need encoding will require
*                 three bytes instead of one.
*
* Parameters    : szInput - Pointer to the unencoded string
* Changes       :
* Returns       : ULONG - Encoded string length
*
*****************************************************************************/
ULONG GetURLEncodedLength(const UBYTE *szInput)
{
    ULONG length = 0;
    UBYTE *inPtr = (UBYTE *)szInput;

    if (szInput)
    {
        while (*inPtr != '\0')
        {
            /* CQ6736 WG: Use the pre-determined URL encoded character
               length mappings to determine the length */
            length += f_urlEncodedCharLen[*(inPtr++)];
        }
    }
    return length;
}

/*****************************************************************************
*
* Function Name : URLEncodeString
* Description   : URL encodes a given string e.g. "a test" => %22a+test%22
*
* Parameters    : szInput - Pointer to start of input string
*                 output - Pointer to output buffer to write encoded string
* Changes       :
* Returns       : Number of characters written to the output buffer
*
*****************************************************************************/
ULONG URLEncodeString(const UBYTE *szInput, UBYTE *output)
{
    const UBYTE *hexChars = (UBYTE *)"0123456789ABCDEF";
    const UBYTE *inPtr = szInput;
    ULONG numBytes = 0;
    UBYTE *outPtr = output;
    UBYTE c;

    if (szInput && output)
    {
        while ((c = *inPtr++) != '\0')
        {
            if (f_urlEncodedCharLen[c] == 1)
            {
                *outPtr = (c == ' ') ? '+' : c;
            }
            /* Character needs encoding to %xx format */
            else
            {
                *outPtr++ = '%';
                *outPtr++ = (UBYTE)hexChars[c >> 4];	/* High nibble */
                *outPtr = (UBYTE)hexChars[c & 0x0f];	/* Low nibble */
            }
            ++outPtr;
        }
        numBytes = (ULONG)(outPtr - output);
    }
    return numBytes;
}

/*****************************************************************************
*
* Function Name : StartMonitoringObjUpdates
* Description   : Starts monitoring updates for the content object associated
*                 with a given frame object
*
* Parameters    : FRAME *
* Changes       : f_MonitoredObjectList
* Returns       : OK on success, ERROR otherwise
*
*****************************************************************************/
STATUS StartMonitoringObjUpdates(FRAME *frame)
{
    STATUS status = ERROR;
    TAG objectTag;
    MONITORED_OBJECT_LIST_ITEM *entry = NULL;

    /* Need a frame and an associated URI */
    if (frame && frame->szSrc)
    {
        /* Monitor object updates */
        if (APIOfsStartMonitoringObject(frame->szSrc, &objectTag) == OK)
        {
            /* Record that we are monitoring udpates for this object */
            entry = BROWSER_malloc((size_t) sizeof(MONITORED_OBJECT_LIST_ITEM));
            if (entry)
            {
                /* Set the monitored object entry */
                entry->frame = frame;
                entry->tag = objectTag;
                entry->next = f_MonitoredObjectList;

                /* Flag that we are monitoring updates to the
                   content object for this frame */
                frame->bMonitoringUpdates = TRUE;

                f_MonitoredObjectList = entry;
                status = OK;
            }
            /* Out of memory */
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"StartMonitoringObjUpdates: entry");
            }
        }
#ifdef REPORT_WARNINGS
        else
        {
            Browser_ReportWarning("Failed to start monitoring object updates (%s)\n",
                frame->szSrc);
        }
#endif
    }
    return status;
}

/*****************************************************************************
*
* Function Name : StopMonitoringObjUpdates
* Description   : Stops monitoring updates for the content object associated
*                 with a given frame object
*
* Parameters    : FRAME *
* Changes       : f_MonitoredObjectList
* Returns       : OK on success, ERROR otherwise
*
*****************************************************************************/
STATUS StopMonitoringObjUpdates(FRAME *frame)
{
    STATUS status = ERROR;
    MONITORED_OBJECT_LIST_ITEM *currentObj = f_MonitoredObjectList;
    MONITORED_OBJECT_LIST_ITEM *lastObj = NULL;

    /* Need a frame reference and at least one item in the
       monitored object list */
    if (frame && currentObj)
    {
        do
        {
            /* If we have found the associated object in the monitored
               object list */
            if (currentObj->frame == frame)
            {
                /* Send notification that we would like to stop
                   monitoring this object */
                if (APIOfsStopMonitoringObject(currentObj->tag) == OK)
                {
                    status = OK;
                }
#ifdef REPORT_WARNINGS
                else
                {
                    Browser_ReportWarning("Failed to stop monitoring object updates (%d)\n",
                        currentObj->tag);
                }
#endif
                /* Remove entry from monitored object list regardless of
                   whether the notification was successful */
                if (lastObj)
                {
                    lastObj->next = currentObj->next;
                }
                else
                {
                    f_MonitoredObjectList = currentObj->next;
                }

                /* Free the object entry */
                BROWSER_free(currentObj);
                currentObj = NULL;
            }
            else
            {
                lastObj = currentObj;
                currentObj = currentObj->next;
            }
        }
        while (currentObj != NULL);
    }
    return status;
}

/*****************************************************************************
*
* Function Name : VerifyObjUpdateNotification
* Description   : Verifies whether an object update notification is valid
*                 and should be acted on i.e. whether we have a record of
*                 monitoring updates for the object.  A pointer to the
*                 associated frame object is passed back if the notification
*                 is valid.
*
* Parameters    : TAG - Object tag assocaited with the notification
* Changes       : 
* Returns       : OK if the notification is valid, ERROR otherwise
*
*****************************************************************************/
STATUS VerifyObjUpdateNotification(TAG tag, FRAME **frame)
{
    STATUS status = ERROR;
    MONITORED_OBJECT_LIST_ITEM *currentObj = f_MonitoredObjectList;

    while (currentObj)
    {
        if (currentObj->tag == tag)
        {
            *frame = currentObj->frame;

            status = OK;
            break;
        }
        currentObj = currentObj->next;
    }

    return status;
}

/**********************************************************
*  Function Name  : StringToLower
*  
*  Parameters     : 
*
*  Description    : Changes all characters in string to lower case
***********************************************************/
void StringToLower( UBYTE *string )
{
   while( *string )
   {
      *string = (UBYTE)tolower( *string );
      string++;
   }
}

/*****************************************************************************
*
* Function Name : IsStringNumeric
* Description   : Determines whether a given string is numeric i.e. made up
*                 entirely of digits
*
* Parameters    : UBYTE *
* Changes       :
* Returns       : TRUE if numeric; FALSE otherwise
*
*****************************************************************************/
BOOLEAN IsStringNumeric(UBYTE *szString)
{
    BOOLEAN bNumeric = TRUE;
    UBYTE *ptr = szString;

    /* Must have an input string */
    if (ptr && *ptr)
    {
        do
        {
            /* Check whether each character is a digit */
            if (!isdigit(*ptr++))
            {
                bNumeric = FALSE;
                break;
            }
        }
        while (*ptr);
    }
    else
    {
        bNumeric = FALSE;
    }
    return bNumeric;
}

/*****************************************************************************
*
* Function Name : StringsEqualNoCaseMaxLen
* Description   : This is a bit like strnicmp (which isn't supported by the
*                 embedded compilers...)  Returns TRUE if a case insensitive
*                 match occurs for the input strings.
*
* Parameters    : string1, string2 and maximum compare length
* Changes       :
* Returns       : BOOLEAN (TRUE if strings compare up to max length)
*
*****************************************************************************/
BOOLEAN StringsEqualNoCaseMaxLen(const UBYTE *string1, const UBYTE *string2, size_t maxlen)
{
	if (maxlen)
	{
		while (*string1 && *string2 && (tolower(*(string1++)) == tolower((*string2++))) && (--maxlen))
			; /* loop until NULL char or chars don't compare */
	}
    
    return ( (!maxlen || (!(*string1) && !(*string2))) ? TRUE : FALSE);
}

/*****************************************************************************
*
* Function Name : GetContentRequestHtmlDecodePauseStatus
* Description   : Gets the HTML decode pause status that is assocaited with
*                 a given type of content object request.
*
* Parameters    : IN : type - Content type of request
* Changes       :
* Returns       : TRUE if HTML decoding should be paused until the given
*                 object type has been received from the OFS or FALSE
*                 otherwise
*
*****************************************************************************/
static BOOLEAN GetContentRequestHtmlDecodePauseStatus(CONTENT_TYPE type)
{
    BOOLEAN bPause = FALSE;

    switch(type)
    {
        /* These content objects may effect the layout of a particular HTML
           page. Decoding of HTML must be paused when these objects are
           requested and then resumed once they have either been acquired or
           not acquired from the OFS. Unlike images it is only possible to
           request one of these objects at any one time. */
        case CT_JAVASCRIPT:
        case CT_DOWNLOADEDFONT:
        case CT_DOWNLOADED_HOURGLASS:

            bPause = TRUE;
            break;

        default:
            break;
    }
    return bPause;
}
/*****************************************************************************
*
* Function Name : RequestContentObjectAppSignNotRequired
* Description   : It creates a content object for requested file and send a
*                 request to core.
*
* Parameters    : IN : UBYTE *szFullName - requested file name
*                 IN : CONTENT_TYPE content_type tpe of requested object
* Changes       :
* Returns       : CONTENT_OBJ * created object.
*
*****************************************************************************/

static CONTENT_OBJ *RequestContentObjectAppSignNotRequired(UBYTE *szFullName, CONTENT_TYPE content_type)
{
    CONTENT_OBJ *content_obj=NULL;
    STATUS status;
    UBYTE *full_name;
    ULONG size=0;

#if defined(OUTPUT_DEBUG_INFO) && defined(OUTPUT_OBJECT_INFO)
    DEBUG_OutputDebugString("RequestContentObject(%s, %d)\n", szFullName, content_type);
#endif
#ifdef OUTPUT_PROFILE_TIMING
    DEBUG_OutputProfileTiming("RequestContentObject IN");
#endif

    full_name = (UBYTE *)BROWSER_malloc((size_t) strlen((char *)szFullName)+1);
    if (full_name)
    {
        strcpy((char *)full_name, (char *)szFullName);

        content_obj = BROWSER_malloc(sizeof(CONTENT_OBJ));
        if (content_obj)
        {
            memset(content_obj, 0, sizeof(CONTENT_OBJ));

            status = APIOfsObjectOpen(full_name, (UBYTE *)"r", size, &content_obj->object_tag);

            if (status==OK)
            {
                /* CQ25281 WG : Flag whether we need to pause decoding of all HTML content
                   until this object has either been acquired or not acquired by the OFS */
                BOOLEAN bWouldPauseHtmlDecode = GetContentRequestHtmlDecodePauseStatus(content_type);

                if (bWouldPauseHtmlDecode)
                {
                    SetHtmlDecodePauseStatus(TRUE);
                }

                status = UpdatePendingObjectList(full_name, content_type, content_obj);
            }
            else
            {
                BROWSER_free(content_obj);
                content_obj = NULL;

#ifdef OUTPUT_DEBUG_INFO
                DEBUG_OutputDebugString("APIOfsObjectOpen(..., %s, ...) returned %u - ignoring request\n",
                                            (char *)full_name, status);
#endif
				Browser_ReportError(ERROR_FILE_OPEN_ERROR, (UBYTE*)"RequestContentObject APIOfsObjectOpen");

                BROWSER_free(full_name);
                full_name = NULL;
            }
        }
        else
        {
            Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"RequestContentObject content_obj");
			BROWSER_free (full_name);
            full_name = NULL;
        }
    }
    else
    {
        Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"RequestContentObject full_name");
    }

#ifdef OUTPUT_PROFILE_TIMING
    DEBUG_OutputProfileTiming("RequestContentObject OUT");
#endif

    return(content_obj);
}

/*****************************************************************************
*
* Function Name : RetryContentObjectAppSignNotRequired
* Description   : It rerequest to core to acquire a file/content object if previous request has got failed.
*                 request to core.
*
* Parameters    : IN : void
* Changes       :
* Returns       : status: OK if successfuly send the request.
*
*****************************************************************************/


static STATUS RetryContentObjectAppSignNotRequired(void)
{
    STATUS status = NOT_OK;
    ULONG size = 0;
    CONTENT_OBJ *retry_item = NULL;
    CONTENT_OBJ_LIST_ITEM *current_ptr=f_ContentObjectList;

    while(current_ptr)
    {
        if (current_ptr->content_obj->retry_acquisition == TRUE)
        {
            retry_item = current_ptr->content_obj;
            retry_item->retry_acquisition = FALSE;
            status = APIOfsObjectOpen(retry_item->szSrc, (UBYTE *)"r", size, &retry_item->object_tag);
            break; /* out of the while loop */
        }
        current_ptr = current_ptr->next;
    }
    return(status);
}


#ifdef FEATURE_APPLICATION_SIGNING


/*****************************************************************************
*
* Function Name : RequestContentObjectAppSignRequired
* Description   : It creates a content object for requested file and send a
*                 request to core. If requested file is from other security context
*                 it stored the content object into pending list
*
* Parameters    : IN : UBYTE *szFullName - requested file name
*                 IN : CONTENT_TYPE content_type tpe of requested object
* Changes       :
* Returns       : CONTENT_OBJ * created object.
*
*****************************************************************************/


static CONTENT_OBJ *RequestContentObjectAppSignRequired(UBYTE *szFullName, CONTENT_TYPE content_type)
{
	HASHFILE_STATUS hashfile_status = HASHFILE_INVALID;
    CONTENT_OBJ *content_obj=NULL;
    STATUS status;
    UBYTE *full_name;
    ULONG size=0;

#if defined(OUTPUT_DEBUG_INFO) && defined(OUTPUT_OBJECT_INFO)
    DEBUG_OutputDebugString("RequestContentObject(%s, %d)\n", szFullName, content_type);
#endif
#ifdef OUTPUT_PROFILE_TIMING
    DEBUG_OutputProfileTiming("RequestContentObject IN");
#endif

	status = APIGetHashfileStatus(&hashfile_status);
	if(HASHFILE_VALID == hashfile_status )
	{

    	full_name = (UBYTE *)BROWSER_malloc((size_t) strlen((char *)szFullName)+1);
    	if (NULL != full_name)
    	{
        	strcpy((char *)full_name, (char *)szFullName);

        	content_obj = BROWSER_malloc(sizeof(CONTENT_OBJ));
        	if (content_obj)
        	{
        		BOOLEAN isSameContext = TRUE;
            	memset(content_obj, 0, sizeof(CONTENT_OBJ));


				isSameContext = APIIsSameStartTriggerContext(full_name);
				if(TRUE == isSameContext ) /*send a OFS request*/
				{
				 
            		status = APIOfsObjectOpen(full_name, (UBYTE *)"r", size, &content_obj->object_tag);
            		if ( OK == status)
            		{
                		/* CQ25281 WG : Flag whether we need to pause decoding of all HTML content
                   		until this object has either been acquired or not acquired by the OFS */
                		BOOLEAN bWouldPauseHtmlDecode = GetContentRequestHtmlDecodePauseStatus(content_type);

                		if (bWouldPauseHtmlDecode)
                		{
                    		SetHtmlDecodePauseStatus(TRUE);
                		}

                		status = UpdatePendingObjectList(full_name, content_type, content_obj);
            		}
            		else
            		{
                		BROWSER_free(content_obj);
                		content_obj = NULL;

#ifdef OUTPUT_DEBUG_INFO
               		 	DEBUG_OutputDebugString("APIOfsObjectOpen(..., %s, ...) returned %u - ignoring request\n",
                                            (char *)full_name, status);
#endif
						Browser_ReportError(ERROR_FILE_OPEN_ERROR, (UBYTE*)"RequestContentObject APIOfsObjectOpen");

        	        	BROWSER_free(full_name);
            	    	full_name = NULL;
            		}
				}
				else
				{
					BOOLEAN send = FALSE;
				  	status = UpdatePendingObjectListDifferentSecurityContext(full_name, content_type, content_obj);
					send = IsNewVerificationRequestRequired();
					if(send)
					{
						sendNewHashFileRequest();
					}
				}
        	}
        	else
        	{
            	Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"RequestContentObject content_obj");
				BROWSER_free (full_name);
            	full_name = NULL;
        	}
    	}
    	else
    	{
        	Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"RequestContentObject full_name");
    	}

	}
	else if(HASHFILE_ACQUISITION_IN_PROGRESS == hashfile_status )
	{
	    full_name = (UBYTE *)BROWSER_malloc((size_t) (strlen((char *)szFullName)+1));
    	if (full_name)
    	{
        	strcpy((char *)full_name, (char *)szFullName);

        	content_obj = BROWSER_malloc((size_t)sizeof(CONTENT_OBJ));
        	if (content_obj)
        	{
        	  memset(content_obj, 0, sizeof(CONTENT_OBJ));
			  status = UpdatePendingObjectListDifferentSecurityContext(full_name, content_type, content_obj);
        	}
			else
        	{
            	Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"RequestContentObject content_obj");
				BROWSER_free (full_name);
            	full_name = NULL;
        	}
    	}
		else
		{
			Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"RequestContentObject full_name");
		}

	}
	else
	{
         Browser_ReportError(ERROR_APPLICATION_SIGNATURE, (UBYTE*)"RequestContentObject HashFile_Invalid");
	}
#ifdef OUTPUT_PROFILE_TIMING
    	DEBUG_OutputProfileTiming("RequestContentObject OUT");
#endif

    return(content_obj);
}


/*****************************************************************************
*
* Function Name : RetryContentObjectAppSignRequired
* Description   : It rerequest to core to acquire a file/content object if previous request has got failed.
*                 request to core.
*
* Parameters    : IN : void
* Changes       :
* Returns       : status: OK if successfuly send the request.
*
*****************************************************************************/


static STATUS RetryContentObjectAppSignRequired(void)
{
    STATUS status = NOT_OK;
    ULONG size = 0;
    CONTENT_OBJ *retry_item = NULL;
    HASHFILE_STATUS hashfile_status = HASHFILE_INVALID;
    CONTENT_OBJ_LIST_ITEM *current_ptr=f_ContentObjectList;

    APIGetHashfileStatus(&hashfile_status);

    if(HASHFILE_VALID == hashfile_status)
    {

        while(current_ptr)
        {
            if (current_ptr->content_obj->retry_acquisition == TRUE)
            {
                retry_item = current_ptr->content_obj;
                retry_item->retry_acquisition = FALSE;
                status = APIOfsObjectOpen(retry_item->szSrc, (UBYTE *)"r", size, &retry_item->object_tag);
            
                break; /* out of the while loop */
            }
            current_ptr = current_ptr->next;
        }
    }
    return(status);
}



/*****************************************************************************
*
* Function Name : UpdatePendingObjectListDifferentSecurityContext
* Description   : It stores content object list of different security context for future request
*
* Parameters    : IN : UBYTE *full_name - requested file name
*                 IN : CONTENT_TYPE content_type tpe of requested object
*                 IN : CONTENT_OBJ *content_obj: content object need to save.
* Changes       :
* Returns       : STATUS : OK for sucsess.
*
*****************************************************************************/


static STATUS UpdatePendingObjectListDifferentSecurityContext(UBYTE *full_name, CONTENT_TYPE content_type, CONTENT_OBJ *content_obj)
{
    STATUS ret;
    CONTENT_OBJ_LIST_ITEM_PENDING *new_list_item;

    content_obj->content_type = content_type;
    content_obj->data = NULL;
    content_obj->data_ptr = NULL;
    content_obj->szSrc = full_name;
    content_obj->data_requested = FALSE;
    content_obj->retry_acquisition = FALSE;

    /* insert the new content object into the list of outstanding requests */
    new_list_item = (CONTENT_OBJ_LIST_ITEM_PENDING *)BROWSER_malloc((size_t) sizeof(CONTENT_OBJ_LIST_ITEM_PENDING));
    if (new_list_item)
    {
		CONTENT_OBJ_LIST_ITEM_PENDING *tmp = f_ContentObjectListPending;

        new_list_item->content_obj = content_obj;
        new_list_item->next = NULL;
		new_list_item->hash_file_requested = FALSE;
		new_list_item->send_ofs_request= FALSE;
		while (tmp && tmp->next)
		{
			tmp = tmp->next;
		}
		if (tmp)
		{
			tmp->next = new_list_item;
		}
		else
		{
	        f_ContentObjectListPending = new_list_item;
		}

        ret = OK;
    }
    else
    {
        Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"UpdatePendingObjectListDifferentSecurityContext new_list_item");
        ret = ERROR;
    }
    return ret;
}

/*****************************************************************************
*
* Function Name : IsNewVerificationRequestRequired
* Description   : check if new hash file is required
*
* Parameters    : IN :void
* Changes       :
* Returns       : BOOLEAN : TRUE if new hash file is required.
*
*****************************************************************************/

BOOLEAN IsNewVerificationRequestRequired(void)
{
   BOOLEAN ret = FALSE;
	if(NULL == f_ContentObjectList)
	{
      if((f_ContentObjectListPending != NULL) && f_ContentObjectListPending->hash_file_requested != TRUE)
      {
		ret = TRUE;
	  }
	}

   return ret;
}

/*****************************************************************************
*
* Function Name : sendNewHashFileRequest
* Description   : send new hash file request
*
* Parameters    : IN :void
* Changes       :
* Returns       : void
*
*****************************************************************************/



void sendNewHashFileRequest(void)
{
    STATUS status = ERROR;
	if((  NULL  != f_ContentObjectListPending ) && ( NULL != f_ContentObjectListPending->content_obj))
	{
		APPMGRSetApplicationSigningAction(ACTION_ACQURE_APP_FILE);
		f_ContentObjectListPending->hash_file_requested = TRUE;
		status = APIInitAppVerification(f_ContentObjectListPending->content_obj->szSrc);

		if(OK != status )
		{
			f_ContentObjectListPending->hash_file_requested = FALSE;
			APPMGRSetApplicationSigningAction(ACTION_DO_NOTHING);
			Browser_ReportError(BROWSER_ERROR,(UBYTE *)"Unable To send Hash File Request");
		}
	}
}

/*****************************************************************************
*
* Function Name : sendPendingContentObjectRequest
* Description   : request to core to acquire the pending content object.
*
* Parameters    : IN :UBYTE *szURL : hash file URL
* Changes       :
* Returns       : void
*
*****************************************************************************/



void sendPendingContentObjectRequest(UBYTE *szURL)
{
	CONTENT_OBJ_LIST_ITEM_PENDING *pendingCBList = f_ContentObjectListPending;
	CONTENT_OBJ_LIST_ITEM_PENDING *temp = NULL;
	STATUS  status = ERROR;
  
	while( NULL != pendingCBList )
	{
		BOOLEAN isSameContext = TRUE;
        if(pendingCBList->content_obj)
        {
    		isSameContext = APIIsSameStartTriggerContext(pendingCBList->content_obj->szSrc);
    		if(isSameContext == TRUE) /*send a OFS request*/
    		{
    			status = APIOfsObjectOpen(pendingCBList->content_obj->szSrc, (UBYTE *)"r", 0, &(pendingCBList->content_obj->object_tag));
                 
    			if (status==OK)
    			{
    				/* CQ25281 WG : Flag whether we need to pause decoding of all HTML content
    				until this object has either been acquired or not acquired by the OFS */

    				BOOLEAN bWouldPauseHtmlDecode = GetContentRequestHtmlDecodePauseStatus(pendingCBList->content_obj->content_type);

    				if (bWouldPauseHtmlDecode)
    				{
    					SetHtmlDecodePauseStatus(TRUE);
    				}

    				status = UpdatePendingObjectList(pendingCBList->content_obj->szSrc, pendingCBList->content_obj->content_type, pendingCBList->content_obj);
    				 
    				pendingCBList->content_obj        = NULL;
    				 
    				pendingCBList->send_ofs_request   = TRUE;
                    

    			}
    		 }
           }

		pendingCBList = pendingCBList->next;

	}
	pendingCBList = f_ContentObjectListPending;
	while(NULL != pendingCBList)
	{
		if(TRUE == pendingCBList->send_ofs_request  )
		{
				if(pendingCBList == f_ContentObjectListPending)
				{
					f_ContentObjectListPending = f_ContentObjectListPending->next;

				}
				temp = pendingCBList->next;
                pendingCBList->next = NULL;
				BROWSER_free(pendingCBList);
				pendingCBList = temp ;

		}
        else
        {
            
		         pendingCBList = pendingCBList->next;
            
        }
	}

}


/**********************************************************
*  Function Name : ClearAllPendingContObjDiffSecurityContext
*
*  Parameters    : void
*
*  Description   : clear all the list and allocated memory
*
***********************************************************/
void ClearAllPendingContObjDiffSecurityContext(void)
{
   CONTENT_OBJ_LIST_ITEM_PENDING *tmp = f_ContentObjectListPending;
    while(f_ContentObjectListPending)
    {
        /* Remove the content object from the pending list */
        if (f_ContentObjectListPending->content_obj)
        {
            FreeContentObjectDiffSecurityContext(f_ContentObjectListPending->content_obj);
        }
           tmp = f_ContentObjectListPending->next;
           f_ContentObjectListPending->next = NULL;
           BROWSER_free(f_ContentObjectListPending);
           f_ContentObjectListPending = tmp;
    }
    
}



/**********************************************************
*  Function Name : FreeContentObjectDiffSecurityContext
*
*  Parameters    : CONTENT_OBJ *
*
*  Description   : clear the allocated memory for content object. 
*
***********************************************************/
void FreeContentObjectDiffSecurityContext(CONTENT_OBJ *obj)
{
    if(obj)
    {
        obj->data_available = FALSE;
        obj->data_requested = FALSE;
        obj->data = NULL;
        obj->data_ptr = NULL;

        if (obj->content_type == CT_HTML)
        {
			/* As we are freeing an HTML object, reset the document.write buffer */
	        ResetLocalHTMLBuffer();

			if ((obj->frame) && (obj->frame->content_obj))
			{
				obj->frame->content_obj = NULL;
			}
        }

        if (obj->szSrc)
        {
            BROWSER_free(obj->szSrc);
            obj->szSrc = NULL;
        }

        if(obj->object_tag)
        {
            APIOfsObjectClose(obj->object_tag);
            obj->object_tag = 0;
        }


        BROWSER_free(obj);
    }
}


#endif /*FEATURE_APPLICATION_SIGNING*/


