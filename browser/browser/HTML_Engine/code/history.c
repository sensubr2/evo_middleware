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
*  Task/Module Name    :  Page History handler
*  File Name           :  history.c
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
*  $Revision:   1.34  $$Author:   michaelp  $$Date:   Jan 14 2005 09:42:40  $
*
******************************************************************************/

#include <string.h>

#include "brow_cfg.h"

#include "type.h"
#include "apitype.h"
#include "apiinit.h"
#include "apigui.h"

#include "apiofs.h"

#include "jsapi.h"

#include "brow_lib.h"

#include "frame.h"
#include "browser.h"
#include "page.h"
#include "history.h"

typedef struct history_t
{
    UBYTE *szSrc;
    UBYTE *szTarget;
} HISTORY_ITEM;

#define HISTORY_DEPTH 10
#define ISTOPFRAME(target)  ((!target) || (target && *target && !strcmp((char *)target, "_top")))

/* used as circular buffer to enable HISTORY_DEPTH 'backs' */
static HISTORY_ITEM f_HistoryBuffer[HISTORY_DEPTH];

/* all these are % HISTORY_DEPTH */
static UBYTE f_CurrentMark=HISTORY_DEPTH;   /* Startup condition */
static UBYTE f_BackMark=0;              /* oldest page that can be returned to */
static UBYTE f_LastTopFrame=HISTORY_DEPTH;

static void FindLastTopFrame(void);
static void RemoveCurrentEntry(void);
static void SaveHistoryEntry(UBYTE entry, UBYTE *page, UBYTE *target);
static void ClearHistoryEntry(UBYTE entry);
static void ShiftLastTopFrame(void);
static void MakeSpaceInBuffer(void);

#ifdef OUTPUT_HISTORY_INFO
static void DEBUG_DumpHistory(void);
#endif

void History_SaveCurrentPage(UBYTE *page, UBYTE *target)
{    
    if((f_CurrentMark != HISTORY_DEPTH) && ((f_CurrentMark+1) % HISTORY_DEPTH) == f_BackMark) /* wrapping around */
    {
        if (f_BackMark == f_LastTopFrame)
        {
            /* Special case: need to keep the last top frame for reference */
            /*               so shift the last top frame forward in the history buffer */
            ShiftLastTopFrame();
			++f_BackMark;
			f_BackMark%=HISTORY_DEPTH;
        }
        else
        {
			MakeSpaceInBuffer();
        }
    }

    if (f_CurrentMark!=HISTORY_DEPTH) /* Check for startup condition of impossible value */
    {
        f_CurrentMark++;
        f_CurrentMark %= HISTORY_DEPTH;
    }
    else
    {
        f_CurrentMark = 0;
    }

    if (ISTOPFRAME(target))
    {
        f_LastTopFrame = f_CurrentMark;
    }

    SaveHistoryEntry(f_CurrentMark, page, target);

#ifdef OUTPUT_HISTORY_INFO
    DEBUG_DumpHistory();
#endif
}

BOOLEAN History_GoBack(void)
{
    BOOLEAN ret = TRUE;

    if((f_CurrentMark!=HISTORY_DEPTH) && (f_CurrentMark != f_BackMark))  /* still space to go back */
    {

		UBYTE TempMark;
		UBYTE *Target;
		Target = BROWSER_malloc(strlen((char *)f_HistoryBuffer[f_CurrentMark].szTarget)+1);
		if (Target)
		{
			strcpy((char *)Target, (char *)f_HistoryBuffer[f_CurrentMark].szTarget);
		} else {
			Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"History_GoBack: Target");
		}
		
		RemoveCurrentEntry();

		if (ISTOPFRAME(Target))
		{
			if (f_LastTopFrame != HISTORY_DEPTH)
			{
				GoToNewPage(f_HistoryBuffer[f_LastTopFrame].szSrc, NULL, f_HistoryBuffer[f_LastTopFrame].szTarget, FALSE);
			}
		} else {
			/* We are just moving back within a framed page */
			TempMark = f_CurrentMark+HISTORY_DEPTH;
			while( !ISTOPFRAME(f_HistoryBuffer[TempMark%HISTORY_DEPTH].szTarget)
                    && Target
				    && (strcmp((char*)(f_HistoryBuffer[TempMark%HISTORY_DEPTH].szTarget),(char*)Target))
				    && ((TempMark%HISTORY_DEPTH)!=f_BackMark))
			{
				--TempMark;
				if ( (TempMark%HISTORY_DEPTH)==f_LastTopFrame )
				{	/* This was the last change for the given frame */
					Target = BROWSER_realloc(Target, strlen((char *)f_HistoryBuffer[f_CurrentMark].szTarget)+1);
					if (Target)
					{
						strcpy((char *)Target, (char *)f_HistoryBuffer[f_CurrentMark].szTarget);
					} 
                    else 
                    {
						Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"History_GoBack: Target");
					}
					RemoveCurrentEntry();
					TempMark = f_CurrentMark+HISTORY_DEPTH;
				}
			}

	        GoToNewPage(f_HistoryBuffer[TempMark%HISTORY_DEPTH].szSrc, NULL, f_HistoryBuffer[TempMark%HISTORY_DEPTH].szTarget, FALSE);

			if ( ISTOPFRAME(f_HistoryBuffer[(f_CurrentMark+(HISTORY_DEPTH-1))%HISTORY_DEPTH].szTarget) )
			{   /* we don't want to redraw the top frame when we get back to it in the list */
				RemoveCurrentEntry();
			}
		}
#ifdef OUTPUT_HISTORY_INFO
        DEBUG_DumpHistory();
#endif

		BROWSER_free(Target);
	}
    else /* No further back to go*/
    {
        ret = FALSE;
        /* try and exit the browser - there might be a calling application to go to */
        APISetMarkerEvent(MARKER_EXIT_BROWSER);
#ifdef OUTPUT_DEBUG_INFO
        DEBUG_OutputDebugString("History_GoBack - called APISetMarkerEvent(MARKER_EXIT_BROWSER)\n");
#endif
    }
    return (ret);
}

static void RemoveCurrentEntry(void)
{
    ClearHistoryEntry(f_CurrentMark);
    if (f_LastTopFrame == f_CurrentMark)
    {
        FindLastTopFrame();
    }
    if (f_CurrentMark == f_BackMark)
    {
        f_CurrentMark = HISTORY_DEPTH;
    }
    else
    {
        f_CurrentMark = f_CurrentMark+(HISTORY_DEPTH-1);
        f_CurrentMark %= HISTORY_DEPTH;
    }
}


void History_ClearBuffer(void)
{
    UBYTE i;

    for (i=0; i<HISTORY_DEPTH; i++)
    {
        ClearHistoryEntry(i);
    }

    f_CurrentMark=HISTORY_DEPTH;   /* Startup condition */
    f_BackMark=0;              /* oldest page that can be returned to */
    f_LastTopFrame=HISTORY_DEPTH;
}

static void ClearHistoryEntry(UBYTE entry)
{
	entry %= HISTORY_DEPTH;
    if (f_HistoryBuffer[entry].szSrc)
    {
        BROWSER_free(f_HistoryBuffer[entry].szSrc);
        f_HistoryBuffer[entry].szSrc=NULL;
    }
    if (f_HistoryBuffer[entry].szTarget)
    {
        BROWSER_free(f_HistoryBuffer[entry].szTarget);
        f_HistoryBuffer[entry].szTarget=NULL;
    }
}

static void SaveHistoryEntry(UBYTE entry, UBYTE *page, UBYTE *target)
{
    if (page && *page)
    {
        f_HistoryBuffer[entry].szSrc = BROWSER_malloc(strlen((char *)page)+1);
        if (f_HistoryBuffer[entry].szSrc)
        {
            strcpy((char *)f_HistoryBuffer[entry].szSrc, (char *)page);

            if (target && *target)
            {
                f_HistoryBuffer[entry].szTarget = BROWSER_malloc(strlen((char *)target)+1);
                if (f_HistoryBuffer[entry].szTarget)
                {
                    strcpy((char *)f_HistoryBuffer[entry].szTarget, (char *)target);
                }
                else
                {
                    Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"SaveHistoryEntry: f_HistoryBuffer[entry].szTarget");
                }
            }
            else
            {
                f_HistoryBuffer[entry].szTarget=NULL;
            }
        }
        else
        {
            Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"SaveHistoryEntry: f_HistoryBuffer[entry].szSrc");
        }
    }
}

static void FindLastTopFrame(void)
{
	if(f_LastTopFrame!=HISTORY_DEPTH)
	{
		UBYTE i=f_CurrentMark+(HISTORY_DEPTH-1);
		while( !ISTOPFRAME(f_HistoryBuffer[i%HISTORY_DEPTH].szTarget) && (i%HISTORY_DEPTH)!=f_BackMark)
		{
			--i;
		}

		/* If a frame wasn't found set the marker to HISTORY_DEPTH */
		if (f_HistoryBuffer[i%HISTORY_DEPTH].szTarget == NULL)
		{
			f_LastTopFrame = HISTORY_DEPTH;
		} else {
			f_LastTopFrame = i%HISTORY_DEPTH;
		}
		
	}
}

/* Remove all history entries in the _top frame that is at the back of the history buffer */
/* If it is two top frames together, then remove the last top frame.					  */
static void MakeSpaceInBuffer(void)
{
	if( ISTOPFRAME(f_HistoryBuffer[(f_BackMark+1)%HISTORY_DEPTH].szTarget))
	{
		/* Simple case - remove the back mark and return! */
		ClearHistoryEntry((UBYTE)(f_BackMark % HISTORY_DEPTH));
		++f_BackMark;
		f_BackMark%=HISTORY_DEPTH;
	} else {
		/* Delete all of the non top frame changes until the next top frame */
		/* Now move the last top frame to this point.						*/
		UBYTE i = f_BackMark+1;
		while (!ISTOPFRAME(f_HistoryBuffer[i%HISTORY_DEPTH].szTarget))
		{
			ClearHistoryEntry((UBYTE)(i%HISTORY_DEPTH));
			++i;
		}
		--i;
		f_HistoryBuffer[i % HISTORY_DEPTH].szSrc = f_HistoryBuffer[f_BackMark % HISTORY_DEPTH].szSrc;
		f_HistoryBuffer[i % HISTORY_DEPTH].szTarget = f_HistoryBuffer[f_BackMark % HISTORY_DEPTH].szTarget;
		f_HistoryBuffer[f_BackMark].szSrc = NULL;
		f_HistoryBuffer[f_BackMark].szTarget = NULL;
		
		f_BackMark = i % HISTORY_DEPTH;
		
	}

}


static void ShiftLastTopFrame(void)
{
    ClearHistoryEntry((UBYTE)(f_LastTopFrame+1));
    
	f_HistoryBuffer[(f_LastTopFrame+1) % HISTORY_DEPTH].szSrc = f_HistoryBuffer[f_LastTopFrame % HISTORY_DEPTH].szSrc;
    f_HistoryBuffer[(f_LastTopFrame+1) % HISTORY_DEPTH].szTarget = f_HistoryBuffer[f_LastTopFrame % HISTORY_DEPTH].szTarget;
	f_HistoryBuffer[f_LastTopFrame].szSrc = NULL;
    f_HistoryBuffer[f_LastTopFrame].szTarget = NULL;

    f_LastTopFrame++;
    f_LastTopFrame %= HISTORY_DEPTH;
}


/*
** We need to be able to know if this is the first time that this frame has changed.
** Returns TRUE if it is the first change and needs to be recorded as an extra entry.
*/
BOOLEAN History_FirstChange(UBYTE *target)
{
	UBYTE i=f_LastTopFrame;

	if(f_LastTopFrame == HISTORY_DEPTH) /* History list is empty */
		return FALSE;

	while( strcmp((char*)(f_HistoryBuffer[i%HISTORY_DEPTH].szTarget),(char*)target) && (i%HISTORY_DEPTH)!=f_CurrentMark)
	{
		++i;
	}

	return (BOOLEAN)strcmp((char*)(f_HistoryBuffer[i%HISTORY_DEPTH].szTarget),(char*)target);
}

void History_Replace(void)
{
    UBYTE *szCurrentPage = f_HistoryBuffer[f_CurrentMark].szSrc;

    if ((f_CurrentMark!=HISTORY_DEPTH)
        && szCurrentPage && *szCurrentPage)
    {
        RemoveCurrentEntry();
    }
}


#ifdef OUTPUT_HISTORY_INFO
static void DEBUG_DumpHistory(void)
{
#ifdef OUTPUT_DEBUG_INFO
    UBYTE i;

    DEBUG_OutputDebugString("Dumping HISTORY...\n");

    for (i=0; i<HISTORY_DEPTH; i++)
    {
        DEBUG_OutputDebugString("  %c%c%c (%2d) %s [%s]\n", (i==f_CurrentMark ? 'C' : ' '), 
                                                 (i==f_BackMark ? 'B' : ' '), 
                                                 (i==f_LastTopFrame ? 'T' : ' '), 
                                                 i,
                                                 f_HistoryBuffer[i].szSrc, 
                                                 f_HistoryBuffer[i].szTarget);
    }
#endif
}
#endif

