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
*  Task/Module Name    :  Link Element handler
*  File Name           :  linkelem.c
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
*  $Revision:   1.22  $$Author:   gibsonw  $$Date:   Oct 26 2004 16:27:04  $
*
******************************************************************************/

#include <string.h> /* for memcpy */

#include "type.h"
#include "apitype.h"
#include "apigui.h"
#include "apiofs.h"		/* #include'd for brow_lib.h */

#include "jsapi.h"

#include "brow_lib.h"

#include "frame.h"
#include "browser.h"
#include "actobj.h"
#include "link.h"

void AddLinkElement(TAG tag)
{
    LINK *current_link;
    LINK_ELEM *link_elem, *le;
    
    current_link = GetCurrentLink();
    
    link_elem = (LINK_ELEM *)BROWSER_malloc(sizeof(LINK_ELEM));
    if(link_elem)
    {
        link_elem->tagObj = tag;
        link_elem->next = NULL;        

		if (current_link != NULL)
		{
			if (current_link->element != NULL)  /* this is not the first element */
			{
				le = current_link->element;
				while(le->next)  /* walk to end of list */
				{
					le = le->next;
				}
				le->next = link_elem;
			}
			else
			{
				current_link->element = link_elem;
			}
		}
    }
    else
    {
        Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"AddLinkElement: link_elem");
    }
}

/* frees all the link element associated starting at this point in the linked list */
void ClearAllLinkElements(LINK_ELEM *le)
{
    LINK_ELEM *temp;
            
    while(le)  /* walk to end of list */
    {
        temp = le->next;
        BROWSER_free(le);
        le = temp;            
    }            
}

void HighlightLinkElement(TAG tag)
{    
	HighlightOSDObject(tag);
}

void DehighlightLinkElement(TAG tag)
{    
	DehighlightOSDObject(tag);
}

