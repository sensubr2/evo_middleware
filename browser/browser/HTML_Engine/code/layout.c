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
*  Task/Module Name    :  Table layout handler
*  File Name           :  table.c (was layout.c)
*  Author              :  Ben Ross
*  Originated          :  Peter Rogers
*
*  Description         :  All layout is done by creating a 1x1 'top' table that
*                      :  everything gets rendered into.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.14.1.0  $$Author:   sujayb  $$Date:   Feb 09 2007 10:59:52  $
*
******************************************************************************/

#include <string.h>
#include <stdlib.h> /* for atoi */

#include "brow_cfg.h"

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"
#include "apigui.h"
#include "apigui32.h"
#include "apiofs.h"
#include "api_ieng.h"

#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"

#include "jsapi.h"

#include "brow_lib.h"

#include "frame.h"
#include "browser.h"
#include "events.h"
#include "frame.h"
#include "contobj.h"
#include "htmltag.h"
#include "css.h"
#include "actobj.h"
#include "form.h"
#include "table.h"
#include "iframe.h"
#include "bg_image.h"
#include "link.h"
#include "form.h"


/*
** #defines and data definitions
*/
#define MAX_ALIGN_STACK_SIZE (10)
#define MAX_RTL_STACK_SIZE	 (10)

static void DoNewLineEx(USHORT extra_space, BOOLEAN bForceYRenderPosIncrease);
extern STATUS APIDeleteObject_TrueColour(TAG obj);
/*
** Common variables for tables and table data declarations
*/
static FRAME *fpCurrentFrame;
static USHORT fXRenderPos;      /* Where is the next object to be placed? */
static USHORT fYRenderPos;

static USHORT fPrevImageHeight;
static IMAGE_ALIGN fPrevImageAlignment;
static BOOLEAN fPrevAdjustedY = FALSE;

/* Alignment of objects within the active cell. Only needed until screen_tag is created, so don't
   bother storing this stack with the rest of the information about each cell. */
static HORIZONTAL_ALIGNMENT fAlignStack[MAX_ALIGN_STACK_SIZE];
static UBYTE fAlignStackIndex;
static UBYTE fLastCellAlignIndex;   /* This stores the value of fAlignStackIndex when the last cell was started */

static BOOLEAN f_RightToLeftTextStack[MAX_ALIGN_STACK_SIZE];
static UBYTE f_RightToLeftTextStackIndex;

static USHORT fNewLineExtraSpace = INVALID_LINE_SPACE;

/*******************************************************************************
***************************** Layout related functions *************************
*******************************************************************************/

/*****************************************************************************
*
* Function Name : SetupOsdMargins
* Description   : Setup the margins for use with the OSD area. This will
*                 enforce a safe area.
*
*                 NOTE: The following globals must be setup before calling
*                 this interface:
*
*                 g_AreaXStart
*                 g_AreaYStart
*                 g_AreaWidth
*                 g_AreaHeight
*
* Arguments     : IN: top    - Top margin (pixels)
*                 IN: bottom - Bottom margin (pixels)
*                 IN: left   - Left margin (pixels)
*                 IN: right  - Right margin (pixels)
*
* Modifies      : g_TopMargin, g_BottomMargin, g_LeftMargin, g_RightMargin,
*                 g_ActiveScreenHeight, g_ActiveScreenWidth
*
* Returns       : OK if successful or ERROR otherwise
*
*****************************************************************************/
STATUS SetupOsdMargins(USHORT top, USHORT bottom, USHORT left, USHORT right)
{
    STATUS status = OK;

    /* Check the margins are valid */
    if (((top + bottom) < g_AreaHeight) && ((left + right) < g_AreaWidth))
    {
#ifdef FEATURE_OVERLAY_APP
        if (Browser_IsOverlayApplication() == TRUE)
        {
            /* No default Margin for Overly Application */
            g_TopMargin = 0;
            g_LeftMargin = 0;
            g_BottomMargin = 0;
            g_RightMargin = 0;

            g_ActiveScreenHeight = (USHORT)(g_AreaHeight);
            g_ActiveScreenWidth = (g_AreaWidth);
        }
        else
#endif /* FEATURE_OVERLAY_APP */
        {
            /* Adjust the top margin if less than the minimum */
            if (top < g_AreaYStart)
            {
                top = g_AreaYStart;
            }

            /* Setup the available OSD area */
            g_TopMargin=top - g_AreaYStart;
            g_BottomMargin=bottom + g_AreaYStart;
            g_LeftMargin=left;
            g_RightMargin=right;
            g_ActiveScreenHeight=(USHORT)(g_AreaHeight - (g_TopMargin + g_BottomMargin));
            g_ActiveScreenWidth=(g_AreaWidth - g_LeftMargin - g_RightMargin);
        }
#ifdef OUTPUT_DEBUG_INFO
        DEBUG_OutputDebugString("SetupOsdMargins() - (%d, %d, %d, %d) (%d, %d)\n",
            g_TopMargin, g_BottomMargin, g_LeftMargin, g_RightMargin,
            g_ActiveScreenWidth, g_ActiveScreenHeight);
#endif
    }
    else
    {
        status = ERROR;
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : InitLayout
 *  Description   : Initialise the 'top table' and make sure we save the frame that
 *                  we are drawing into.
 *
 *  Parameters    : frame  - pointer to frame structure to initialise
 *  Returns       : Nothing
 *
 ******************************************************************************/
void InitLayout(FRAME *frame)
{
    /* store this copy of the current frame and then clear and initialise the top table */
    fpCurrentFrame = frame;
    fpCurrentFrame->first_tag = NULL;
    fpCurrentFrame->last_tag = NULL;

    TABLE_InitTopTable(frame);

    /* CQ 3800 - clear the alignment stack when starting a new frame */
    memset(fAlignStack, 0x00, MAX_ALIGN_STACK_SIZE * sizeof(HORIZONTAL_ALIGNMENT));
    fAlignStackIndex = 0;
    fLastCellAlignIndex = 0;

    fXRenderPos = fpCurrentFrame->rect.x_start;
    fYRenderPos = fpCurrentFrame->rect.y_start;

	f_RightToLeftTextStackIndex = 0;
    fNewLineExtraSpace = INVALID_LINE_SPACE;
}

/*******************************************************************************
 *
 *  Function Name : ClearPage
 *  Description   : This function clears the background of the page to a
 *                  given colour
 *
 *  Parameters    : colour - index of colour in palette to clear frame to
 *                  clear_still_plane - whether stillplane should be cleared also
 *  Returns       : Nothing
 *
 ******************************************************************************/
void ClearPage(ULONG colour, BOOLEAN clear_still_plane)
{
	BOOLEAN bRedrawHourglass = FALSE;

	if (APPMGRIsHourGlassVisible())
	{
		if (APPMGRHideHourGlassArea(fpCurrentFrame->rect.x_start, fpCurrentFrame->rect.y_start,
									fpCurrentFrame->rect.width, fpCurrentFrame->rect.height)==OK)
		{
			bRedrawHourglass = TRUE;
		}
	}

    /* if the frame is a child frame, set the background colour by drawing a rectangle */
    if (fpCurrentFrame->parent)
    {
        ClearFrameBackground(fpCurrentFrame, colour);
    }
    else /* otherwise quickly clear the whole area to the given colour */
    {
        APIClearAreaTrueColour(tarea, colour);

        if (clear_still_plane)
        {
            /* Since this is the top frame and we need to clear any old IFrame images by now */
            IFrame_ClearAll();

            /* Invalidate the background still image */
            BgImage_InvalidateLastBgImage(TRUE);
        }
    }

    SetTableBackgroundColour(colour);

	/* CQ2218: Show hourglass only during object load time */
	if (bRedrawHourglass)
	{
		Browser_ShowHourGlass(TRUE);
	}
}

/*******************************************************************************
 *
 *  Function Name : ClearFrameBackground
 *  Description   : This function clears the background of a frame to a
 *                  given colour
 *
 *  Parameters    : frame  - pointer to frame structure for frame to clear
. *                  colour - index of colour in palette to clear frame to
 *  Returns       : Nothing
 *
 ******************************************************************************/
void ClearFrameBackground(FRAME *frame, ULONG colour)
{
    BOOLEAN bRedrawHourglass = FALSE;
    USHORT x1, x2, y1, y2;

    x1 = frame->rect.x_start;
    x2 = frame->rect.x_start + frame->rect.width;

    y1 = frame->rect.y_start;
    y2 = frame->rect.y_start + frame->rect.height;

    /* CQ21071 WG : Hide the hourglass if it falls within the area of the frame background */
    if (APPMGRIsHourGlassVisible())
    {
        if (APPMGRHideHourGlassArea(x1, y1, (USHORT)(x2 - x1 + 1), (USHORT)(y2 - y1 + 1)) == OK)
        {
            bRedrawHourglass = TRUE;
        }
    }

    /*APIDrawRectangle(tarea,  x1, x2, y1, y2, colour);*/
	APIDrawRectangleTrueColour(tarea,  x1, x2, y1, y2, colour);

    if (bRedrawHourglass)
    {
        Browser_ShowHourGlass(TRUE);
    }
}

/*******************************************************************************
 *
 *  Function Name : AddObject
 *  Description   : This function adds a new osd object to the current frame.
 *                  If the object will not fit on current line, this function
 *                  will flush current line and put on new line
 *
 *  Parameters    : o       - pointer to object constructure structure that
 *                            has been filled in exept for position (x and y)
 *                  leading - amount of leading space the object requires
 *                  i_align - alignment of image if it is an image else IA_TEXT
 *                  type    - type of object being created
 *                  border  - border required
 *  Returns       : Nothing
 *
 ******************************************************************************/
TAG AddObject(void *o, SHORT leading, IMAGE_ALIGN i_align, TAG_TYPE type, USHORT border)
{
    USHORT left_margin=0;
    USHORT right_margin=0;
    BOOLEAN bObjectFits = FALSE;
    TAG ReturnTag = NULL;
    USHORT CellEndPos;
    OSDOBJ_TRUECOLOUR_C *obj=(OSDOBJ_TRUECOLOUR_C*)o;
    SCREEN_TAG *pst;
    TABLE_STATE state;
	STATUS trueColourChange=ERROR;

    if (TABLE_GetCurrentTableState() == OUT_OF_SPACE)
    {
        TABLE_IgnoreRemainderOfTable(FALSE);
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("Bottom of frame reached - cannot draw any more objects from page %s.\n", fpCurrentFrame->szSrc);
#endif
	}
	else if (TABLE_GetCurrentTableState() != IGNORE)
    {
        /* we have had a new line request, so action it before adding the object */
        if (fNewLineExtraSpace != INVALID_LINE_SPACE)
        {
            DoNewLine(fNewLineExtraSpace);
        }

        if (GetCurrentMargin( fYRenderPos, &left_margin, &right_margin ) == FALSE)
        {
#ifdef REPORT_WARNINGS
            Browser_ReportWarning("Unable to GetCurrentMargin.\n");
#endif
            return NULL;
        }

        CellEndPos = TABLE_GetRightEdgeOfCell();
        CellEndPos -= right_margin;

        state = TABLE_GetCurrentTableState();
        /*
        ** Check to see if there is going to be space on the current line:
        **                          - for progressive rendering use current state.
        **                          - for autolayout use the data from the cells in the table.
        */
        if (state == BODY_PROGRESSIVE || state == TOP || state==CAPTION_PROGRESSIVE)
        {
            /* If no room on this line for object and either no room on blank line for
            ** object or not allowed to use a new line give up.
            */
            if ( /* No room this line */
                    ( (obj->width + fXRenderPos) > CellEndPos )
                 && ( /* no room on new line */
                     (obj->width + left_margin + right_margin > TABLE_GetCurrentCellUsableWidth())
                    )
                )
            {
                /* Not enough space to draw object in table. */
#ifdef REPORT_WARNINGS
                USHORT rowIndex, colIndex;

                TABLE_GetCurrentCellIndices(&rowIndex, &colIndex);
                if (state == TOP)
                    Browser_ReportWarning("No space available for object in page %s.\n", fpCurrentFrame->szSrc);
                else
                    Browser_ReportWarning("Cannot fit object into Table. Page %s, column %d, row %d.\n", fpCurrentFrame->szSrc, colIndex+1, rowIndex+1);
#endif
            } else {
                bObjectFits = TRUE;
            }

        }
        else if (state == BODY_AUTOLAYOUT || state == BODY_AUTOLAYOUT_NO_COLS || state==CAPTION_AUTOLAYOUT)
        {
            /*
            ** If no room on this line for object and either no room on blank line for
            ** object or not allowed to use a new line try to increase the column width.
            */
            if ( obj->width > (TABLE_GetCurrentCellUsableWidth() - right_margin - left_margin))
            {
                /* Object width needs to expand the cell width to make it fit! */
                if (IncreaseCurrentColumnWidth((USHORT)(obj->width + right_margin + left_margin)) != TRUE)
                {
#ifdef REPORT_WARNINGS
                    USHORT rowIndex, colIndex;

                    TABLE_GetCurrentCellIndices(&rowIndex, &colIndex);
                    Browser_ReportWarning("Cannot make space in Table for object on Page %s, column %d, row %d.\n", fpCurrentFrame->szSrc, colIndex+1, rowIndex+1);
#endif
                } else {  /* Managed to increase column width to fit object in */
                    bObjectFits = TRUE;
                    /* Update the CellEndPos for the rest of the processing */
                    CellEndPos = TABLE_GetRightEdgeOfCell();
                    CellEndPos -= right_margin;
                }
            } else { /* Object fits with no changes */
                bObjectFits = TRUE;
            }

        }

        if (bObjectFits == TRUE)
        {
            /* CQ8644 WG : If the object cannot fit on the current line then force
               a new line and reset the current line spacing.  This will allow us
               to successfully set the line spacing using the height of the object. */

            /*
            ** Align the object to get it drawing in the correct place and ammend the
            ** drawing position (margin).
            */
            if ( obj->width + fXRenderPos > CellEndPos )
            {
                /* We need to start a new line to draw this object on */
                DoNewLine( 0 );
            }

            /* Reset the current line spacing if we are at the start of the line */
            if (TABLE_AtStartOfLine() == TRUE)
            {
                SetCurrentLineSpacing(0);
            }

            if (i_align == IA_TEXT)
            {
                /* We don't want to set the line spacing on the height of an image (the only object that
                ** doesn't have IA_TEXT!! */
                SetCurrentLineSpacing(obj->height);
            }

            /* increase the height of this row if necessary */
            IncreaseCurrentRowHeight((USHORT)obj->height);

            if ( i_align == IA_LEFT || i_align == IA_RIGHT )
            {
                /* Add a new margin so that we don't draw over the image */
                obj->y = fYRenderPos;

                /* Must align IFrame images */
                if (type==TT_IFRAMEIMAGE)
                {
                    USHORT new_y = obj->y;

                    AdjustIFrameAlignment(&new_y, IFRAME_IMAGE_Y_ALIGNMENT, g_AreaYStart);
                    /* compensate for the top horizontal border */
                    new_y -= obj->format->border_width;

                    if (new_y != obj->y)
                    {
                        fYRenderPos += (USHORT)(new_y - obj->y);
                        obj->y = new_y;
                    }
                }

                CreateNewMargin(i_align, obj->y, obj->width, obj->height, &(obj->x));
                if (i_align == IA_LEFT)
                {
                    fXRenderPos += obj->width;
                }

            }
            else
            {
                obj->x = fXRenderPos + border;
                fXRenderPos += obj->width + border;

                if (i_align != IA_TEXT)
                {
                    /* CQ5515 WG : Only store the necessary details of this image if the image
                       height is greater than any previous image height and greater than the
                       current line spacing */
                    if ((fPrevImageHeight < obj->height) && (obj->height > GetCurrentLineSpacing()))
                    {
                        fPrevImageHeight = obj->height;
                        fPrevImageAlignment = i_align;
                        fPrevAdjustedY = FALSE;
                        SetCurrentLineSpacing(0);
                    }
                }
                else if (fPrevImageHeight!=(USHORT)0 && fPrevAdjustedY == FALSE)
                {
                    /* The last image to be rendered into a cell had an alignment option, so make
                    ** sure that we render the text into the correct place.
                    */
                    if ((fPrevImageAlignment==IA_BOTTOM) && (fPrevImageHeight>obj->height))
                    {
                        fYRenderPos += fPrevImageHeight - obj->height;
                    } else if (fPrevImageAlignment == IA_MIDDLE && (fPrevImageHeight>obj->height)) {
                        fYRenderPos += (USHORT)( (fPrevImageHeight - GetCurrentLineSpacing() )/2);
                    }
                    fPrevAdjustedY = TRUE;
                }

                obj->y = (USHORT)(fYRenderPos);

                /* Must align IFrame images */
                if (type==TT_IFRAMEIMAGE)
                {
                    USHORT new_y = obj->y;

                    AdjustIFrameAlignment(&new_y, IFRAME_IMAGE_Y_ALIGNMENT, g_AreaYStart);
                    /* compensate for the top horizontal border */
                    new_y -= obj->format->border_width;

                    if (new_y != obj->y)
                    {
                        fYRenderPos += (USHORT)(new_y - obj->y);
                        obj->y = new_y;
                    }
                }
            }


            /*
            ** Make sure that it won't go outside the current frame and then create the
            ** screen tag and add it to the frame.
            */
            if((obj->y + obj->height) <= fpCurrentFrame->rect.height + fpCurrentFrame->rect.y_start)
            {
                /* NewTag() allocates memory for this tag and adds it to the list of tags associated with the
                ** active frame (so that it can be deleted).
                */
                pst = NewTag(type);
                if(pst)
                {
                    /* Set the alignment and width correctly */
                    /* The Alignment order of precedence is element_within_a_cell->cell->column->row->table->default */
                    if ( i_align == IA_LEFT || i_align == IA_RIGHT )
                    {
                        pst->align = HA_IGNORE;
                    }
                    else if ( fAlignStackIndex != 0 && fAlignStackIndex>fLastCellAlignIndex)
                    {
                        /* fLastCellAlignIndex is used as we only want changes since the cell was created */
                        pst->align = fAlignStack[ fAlignStackIndex-1 ];
                    }

                    pst->width = obj->width;
					trueColourChange = APICreateObject_TrueColour(obj, &pst->tag);
                    /* Create the object */
					if ( trueColourChange== OK)
					{
						APISetOSDObjectArea( pst->tag, tarea);
						ReturnTag = pst->tag;

                        /* Add this tag to the current cell and make sure we are not at the start of a line. */
                        TABLE_AddObjectToCell(pst, GetCurrentForm());
					}
#ifdef REPORT_WARNINGS
					/* Must be out of memory */
					else
					{
						Browser_ReportWarning("Unable to create OSD object.  Maybe out of memory.\n");
					}
#endif
				}
            }
            else
            {
                /* Otherwise, disallow all further objects */
                TABLE_IgnoreRemainderOfTable(TRUE);
            }
        }
	}/* !IGNORE */

    return ReturnTag;
}

/*******************************************************************************
 *
 *  Function Name : DeleteObjects
 *  Description   : This function deletes all the osd objects in the frame
 *
 *  Parameters    : frame - pointer to frame structure
 *  Returns       : Nothing
 *
 ******************************************************************************/
void DeleteObjects(FRAME *frame)
{
    /* Make sure that we clear up any memory that we have allocated */
   SCREEN_TAG *st, *temp;

   st = frame->first_tag;
   while(st)
   {
      temp = st->next;

      APIDeleteObject_TrueColour(st->tag);

      BROWSER_free(st);
      st = temp;
   }

   frame->first_tag = NULL;
   frame->last_tag = NULL;

   TABLE_RemoveObjectsFromCell();
}

/*******************************************************************************
 *
 *  Function Name : AtStartOfLine
 *  Description   : This function checks to see if we are at the start of a line
 *                  i.e. is a NewLine() call required?
 *                  NOTE: a new cell means that we are at the start of a line, no
 *                        matter where the cell is on the line!
 *
 *  Parameters    : None
 *  Returns       : BOOLEAN - TRUE if at start of line else FALSE
 *
 ******************************************************************************/
BOOLEAN AtStartOfLine(void)
{
    BOOLEAN bStartOfLine=FALSE;

    if (TABLE_AtStartOfLine() || fNewLineExtraSpace!=INVALID_LINE_SPACE)
    {
        bStartOfLine = TRUE;
    }

    return bStartOfLine;
}

/*******************************************************************************
 *
 *  Function Name : NewLine
 *  Description   : We have received a request to start a new line.
 *
 *  Parameters    : extra_space - addtional space to add to the default line height
 *  Returns       : Nothing
 *
 ******************************************************************************/
void NewLine(USHORT extra_space)
{
    NewLineEx(extra_space, FALSE);
}

/*****************************************************************************
*
* Function Name : NewLineEx
* Description   : Extended interface for starting a new line.
*
* Arguments     : IN: extra_space              - Extra vertical space to
*                                                include in line break
*                 IN: bForceYRenderPosIncrease - Flag that indicates whether
*                                                to force an increase in the Y
*                                                render position. This should
*                                                be set when inserting a line
*                                                break for a <BR> tag that has
*                                                been encountered in the HTML
*                                                source.
* Modifies      :
* Returns       :
*
*****************************************************************************/
void NewLineEx(USHORT extra_space, BOOLEAN bForceYRenderPosIncrease)
{
    if (TABLE_GetCurrentTableState() != TOP)
    {
        /* we are in an HTML table, so store the request and only action it if there */
        /* is something else to add to this cell.                                    */
        if (fNewLineExtraSpace == INVALID_LINE_SPACE)
        {
            fNewLineExtraSpace = extra_space;
        } else {
            fNewLineExtraSpace += extra_space + GetCurrentLineSpacing();
        }
    } else {
        DoNewLineEx(extra_space, bForceYRenderPosIncrease);
    }
}

/*******************************************************************************
 *
 *  Function Name : DoNewLine
 *  Description   : Inserts a new line into the output.  If this is the 'top' table
 *                  or a progressive table, then draw this line.
 *
 *  Parameters    : extra_space - addtional space to add to the default line height
 *  Returns       : Nothing
 *
 ******************************************************************************/
void DoNewLine(USHORT extra_space)
{
    DoNewLineEx(extra_space, FALSE);
}

/*****************************************************************************
*
* Function Name : DoNewLineEx
* Description   : Extended interface for inserting a new line into the output.
*
* Arguments     : IN: extra_space              - Extra vertical space to
*                                                include in line break
*                 IN: bForceYRenderPosIncrease - Flag that indicates whether
*                                                to force an increase in the Y
*                                                render position. This should
*                                                be set when inserting a line
*                                                break for a <BR> tag that has
*                                                been encountered in the HTML
*                                                source.
* Modifies      :
* Returns       :
*
*****************************************************************************/
static void DoNewLineEx(USHORT extra_space, BOOLEAN bForceYRenderPosIncrease)
{
    USHORT left_margin;
    TABLE_STATE tableState = TABLE_GetCurrentTableState();

    /* Must be within a table cell */
    if (tableState != IGNORE)
    {
        USHORT lineSpacing;

        if (extra_space == INVALID_LINE_SPACE)
        {
            if (fNewLineExtraSpace==INVALID_LINE_SPACE)
            {
                extra_space = (USHORT)0;
            } else {
                extra_space = fNewLineExtraSpace;
            }
        }

        /* Clear the last NewLine request */
        fNewLineExtraSpace = INVALID_LINE_SPACE;

        if (tableState == TOP || tableState == BODY_PROGRESSIVE)
        {
            /* Draw what objects we can from this cell */
            DrawCurrentCell();
        }

        lineSpacing = GetCurrentLineSpacing();

        if (fPrevImageHeight != 0)
        {
            /* we have come to the end of a line after a IA_TOP, IA_MIDDLE or IA_BOTTOM image
            ** so make sure that the next line is rendered below the image and reset the PrevImageHeight.
            ** If the lineSpacing is 0 then the last object was an image, so make sure that
            ** we leave enough space on this line for the image (only IA_LEFT or IA_RIGHT create margins).
            ** For IA_BOTTOM there should be no adjustment.
            */
            if (lineSpacing == 0)
            {   /* We have not drawn any text since the last image, so increase the line spacing
                ** beyond the bottom of the image.
                */
                extra_space += fPrevImageHeight;
            } else if (fPrevImageAlignment == IA_TOP) {
                extra_space += fPrevImageHeight - lineSpacing;
            } else if (fPrevImageAlignment == IA_MIDDLE) {
                extra_space += (USHORT)( (fPrevImageHeight - lineSpacing)/2 );
            }
            fPrevImageHeight = 0;
        }
        /* If both the previous image height and the line spacing are set
           to zero and we need to force a Y render position increase then
           we need to set the default line spacing. The default line
           spacing will then be used to increment the Y render position. */
        else if (bForceYRenderPosIncrease && (lineSpacing == 0))
        {
            lineSpacing = DEFAULT_LINE_SPACING;
            SetCurrentLineSpacing(lineSpacing);
        }

        extra_space += lineSpacing;
        fYRenderPos += extra_space;

        GetCurrentMargin( fYRenderPos, &left_margin, NULL );

        fXRenderPos = TABLE_GetCellStartPosition();
        fXRenderPos += left_margin;

        /* disallow further objects if we have gone past the end of the frame */
        if (fYRenderPos > (fpCurrentFrame->rect.y_start + fpCurrentFrame->rect.height))
        {
            TABLE_IgnoreRemainderOfTable(TRUE);
        }

        TABLE_StartedNewLine();
    }
}

/*******************************************************************************
 *
 *  Function Name : GetSpareWidth
 *  Description   : This function calculates the space left on the current line
 *
 *  Parameters    : None
 *  Returns       : Space left on current line
 *
 ******************************************************************************/
USHORT GetSpareWidth(void)
{
    USHORT right_margin;
    USHORT left_margin;
    USHORT ret_val = 0;
    USHORT CellEndPos=0;
    TABLE_STATE tableState;

    /* Must be within a table cell */
    if (TABLE_GetCurrentTableState() != IGNORE)
    {
        tableState = TABLE_GetCurrentTableState();

        GetCurrentMargin( fYRenderPos, &left_margin, &right_margin );

        if (tableState==BODY_AUTOLAYOUT_NO_COLS || tableState==BODY_AUTOLAYOUT || fNewLineExtraSpace!=INVALID_LINE_SPACE)
        {   /* We don't know the width of the columns yet, so pretend that we have got loads of space */
            /* OR a new line has been requested, so we have the full cell width to play with! */
            GetCurrentMargin( fYRenderPos, &left_margin, &right_margin );
            ret_val = TABLE_GetCurrentCellMaxWidth() - left_margin - right_margin;
        }
        else
        {
            CellEndPos = TABLE_GetRightEdgeOfCell();
            CellEndPos -= right_margin;

            ret_val = CellEndPos - fXRenderPos;
        }
    }
    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : AtEndOfPage
 *  Description   : This function checks to see if we are at the end of the page
 *                   - is there space for a NewLine()?
 *
 *  Parameters    : None
 *  Returns       : BOOLEAN - TRUE if at end of page else FALSE
 *
 ******************************************************************************/
BOOLEAN AtEndOfPage(void)
{
    if (TABLE_GetCurrentTableState() != IGNORE)
    {
        return (BOOLEAN)( (fYRenderPos + GetCurrentLineSpacing()) > (fpCurrentFrame->rect.height + fpCurrentFrame->rect.y_start) );
    } else {
        return TRUE;
    }
}


/*******************************************************************************
 *
 *  Function Name : PushAlignment
 *  Description   : This function is called to set the current alignment
 *
 *  Parameters    : align   - Required alignment
 *  Returns       : STATUS - success status
 *
 ******************************************************************************/
STATUS PushAlignment( HORIZONTAL_ALIGNMENT align )
{
    if (fAlignStackIndex < MAX_ALIGN_STACK_SIZE)
    {
        fAlignStack[fAlignStackIndex++] = align;
    }
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : PopAlignment
 *  Description   : This function is called to return to previous alignment
 *
 *  Parameters    : None
 *  Returns       : STATUS - success status
 *
 ******************************************************************************/
STATUS PopAlignment( void )
{
    if (fAlignStackIndex > 0)
    {
        fAlignStack[--fAlignStackIndex] = HA_UNDEFINED;
        if (fAlignStackIndex<fLastCellAlignIndex)
        {
            /* We must have finished a cell/table and we currently have no way of
            ** handling this for nested tables, so for now - just reset the value.
            ** Only side effects will be within the current cell.
            */
            fLastCellAlignIndex = 0;
        }
    }

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : GetCurrentAlignment
 *  Description   : This function returns the current alignment
 *
 *  Parameters    : None
 *  Returns       : Current alignment value
 *
 ******************************************************************************/
HORIZONTAL_ALIGNMENT GetCurrentAlignment( void )
{
    return fAlignStack[ (fAlignStackIndex>0 ? fAlignStackIndex-1 : 0) ];
}

/*******************************************************************************
 *
 *  Function Name : PushRTLText
 *  Description   : This function is called to set the text direction
 *
 *  Parameters    : bRTLText   - FALSE = Left-To-Right, TRUE = Right-To_Left
 *  Returns       : STATUS - success status
 *
 ******************************************************************************/
STATUS PushRTLText( BOOLEAN bRTLText )
{
    if (f_RightToLeftTextStackIndex < MAX_RTL_STACK_SIZE)
    {
        f_RightToLeftTextStack[f_RightToLeftTextStackIndex++] = bRTLText;
    }
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : PopRTLText
 *  Description   : This function is called to return to previous text direction
 *
 *  Parameters    : None
 *  Returns       : STATUS - success status
 *
 ******************************************************************************/
STATUS PopRTLText( void )
{
    if (f_RightToLeftTextStackIndex > 0)
    {
        f_RightToLeftTextStack[--f_RightToLeftTextStackIndex] = FALSE;
    }

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : GetCurrentRTLText
 *  Description   : This function returns the current text direction
 *
 *  Parameters    : None
 *  Returns       : FALSE = Left-To-Right, TRUE = Right-To-Left
 *
 ******************************************************************************/
BOOLEAN GetCurrentRTLText( void )
{
    return f_RightToLeftTextStack[ (f_RightToLeftTextStackIndex > 0 ? (f_RightToLeftTextStackIndex - 1) : 0) ];
}


/*****************************************************************************
*
* Function Name :   DrawHorizontalRule
* Description   :   Draw a horizontal line (rule)
*
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
void DrawHorizontalRule(UBYTE *widthStr, USHORT size)
{
    static OSDOBJFORMAT_TRUECOLOUR HorizRuleFormat = { BDR_DROP_SDW2, 0, 0, 2, 0};
    HORIZONTAL_ALIGNMENT align = GetCurrentAlignment();
    IMAGE_ALIGN iAlign = IA_MIDDLE;
    OSDOBJ_TRUECOLOUR_C gen_obj = {OSDOBJ_TYPE_GENERIC_TRUECOLOUR};
    UBYTE pointSize;
    ULONG textColour;

    if (TABLE_GetCurrentTableState() == OUT_OF_SPACE)
    {
        TABLE_IgnoreRemainderOfTable(FALSE);
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("Bottom of frame reached - cannot draw any more objects from page %s.\n", fpCurrentFrame->szSrc);
#endif
	} else {
		/* Set rule colour */
		GetCurrentTextPointSizeAndColour(&pointSize, &textColour);
		HorizRuleFormat.border_colour1 = HorizRuleFormat.border_colour2 = textColour;
		HorizRuleFormat.fill_colour = textColour;

		SetCurrentLineSpacing(0);
		DoNewLine(HR_TOP_SPACE);

		gen_obj.width = (USHORT)GetSpareWidth();
		if (widthStr && *widthStr)
		{
			if(widthStr[strlen((char *)widthStr)-1] == '%')
			{
				gen_obj.width = (USHORT)( (atoi((char *)widthStr) * gen_obj.width) / 100);
			}
			else
			{
				USHORT width = (USHORT)atoi((char *)widthStr);
				gen_obj.width = (width < gen_obj.width ? width : gen_obj.width);
			}
		}

		gen_obj.height = (HorizRuleFormat.border_width*2)+size;
		gen_obj.format = &HorizRuleFormat;

		if (align == HA_RIGHT)
		{
			iAlign = IA_RIGHT;
		}
		else if (align == HA_LEFT)
		{
			iAlign = IA_LEFT;
		}
		else
		{
			PushAlignment(HA_CENTER);
			iAlign = IA_TEXT;
		}

		AddObject(&gen_obj, 0, iAlign, TT_HRULE, 0);

		if (iAlign == IA_TEXT)
		{
			PopAlignment();
		}

		DoNewLine(HR_BTM_SPACE);
	}
}

/*****************************************************************************
*
* Function Name :   GetCurrentIFramePosition
* Description   :   Return the current drawing position and alignments.
*
*
* Parameters    :
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS GetCurrentIFramePosition(USHORT *x, USHORT *y, UBYTE x_alignment, UBYTE y_alignment)
{
    if (x)
    {
        *x = fXRenderPos;
        if (x_alignment)
        {
            AdjustIFrameAlignment(x, x_alignment, g_AreaXStart);
        }
    }
    if (y)
    {
        *y = fYRenderPos;
        if (y_alignment)
        {
            AdjustIFrameAlignment(y, y_alignment, g_AreaYStart);
        }
    }

    return(OK);
}

/*****************************************************************************
*
* Function Name :   DrawSpacer
* Description   :   Draw a spacer
*
*
* Parameters    :
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS DrawSpacer(USHORT width, USHORT height)
{
	STATUS status=ERROR;

	if (width && height)
	{
		static OSDOBJFORMAT_TRUECOLOUR spacer_format = { BDR_BACK_GND, 0, 0, 2, 0};
		OSDOBJ_TRUECOLOUR_C gen_obj = {OSDOBJ_TYPE_GENERIC_TRUECOLOUR};
		ULONG bg_colour, text_colour;
		TAG tag;

		GetTextColours(&text_colour, NULL, NULL, &bg_colour);

		spacer_format.border_colour1 = spacer_format.border_colour2 = text_colour;
		spacer_format.fill_colour = bg_colour;

		gen_obj.width = (USHORT)GetSpareWidth();
		if (width < gen_obj.width)
		{
			gen_obj.width = width;
		}
		gen_obj.height = height;
		gen_obj.format = &spacer_format;

		tag = AddObject(&gen_obj, 0, IA_BOTTOM, TT_SPACER, 0);

		if( g_bAnchorOn ) /* need to refer back to this */
		{
			AddLinkElement(tag);
		}

		status = OK;
	}
	return(status);
}


/*******************************************************************************
 *  Function Name : AdjustIFrameAlignment
 *  Description   : Determines the X or Y alignment of an iFrame given a current
 *                  X or Y rendering coordinate respectively
 *
 *  Parameters    : posn    - Current position (contents is changed if necessary for retrun)
 *  Returns       : Nothing
 ******************************************************************************/
void AdjustIFrameAlignment(USHORT *posn, UBYTE alignment, USHORT offset)
{
    USHORT alignError;
    USHORT coord = (*posn + offset);

    alignError = (coord % alignment);

    if (alignError && TABLE_GetCurrentTableState() != IGNORE)
    {
#if defined(OUTPUT_DEBUG_INFO) && defined(OUTPUT_ALIGNMENT_STATS)
        DEBUG_OutputDebugString("AdjustAlignment: aligning by %u pixels from %u with offset %u\n", (USHORT)(alignment - alignError), *var, offset);
#endif
#ifdef REPORT_WARNINGS
			Browser_ReportWarning("Adjusting I-Frame alignment to %u pixel boundary\n", (USHORT)alignment);
#endif
        *posn += (USHORT)(alignment - alignError);
    }
}


/*******************************************************************************
 *  Function Name : NewTag
 *  Description   : This function is called Create a new tag for an object in the current frame.
 *                  The tag is added to the list held by the frame and so is destroyed with the frame.
 *
 *  Parameters    : type    - Type of tag to create.
 *  Returns       : Nothing
 ******************************************************************************/
SCREEN_TAG *NewTag(TAG_TYPE type)
{
   SCREEN_TAG *st = NULL;

   if (TABLE_GetCurrentTableState() != IGNORE)
   {
       st = (SCREEN_TAG *)BROWSER_malloc(sizeof(SCREEN_TAG));
       if(st)
       {
          memset(st, 0, sizeof(SCREEN_TAG));
          st->align = HA_UNDEFINED;
          st->type = type;
          st->next = NULL;

          if(!fpCurrentFrame->first_tag)
          {
             fpCurrentFrame->first_tag = st;
          }
          if(fpCurrentFrame->last_tag)
          {
             fpCurrentFrame->last_tag->next = st;
          }
          fpCurrentFrame->last_tag = st;
       }
       else
       {
          Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"NewTag");
          TABLE_IgnoreRemainderOfTable(FALSE);
       }
   }

   return(st);
}



/*******************************************************************************
 *  Function Name : LAYOUT_StartedNewCell
 *  Description   : This function is called when a new cell is started in a table so
 *                  that we can reset the x and y rendering positions.
 *
 *  Parameters    :
 *  Returns       : Nothing
 ******************************************************************************/
void LAYOUT_StartedNewCell(USHORT newX, USHORT newY)
{
    USHORT left;

    fYRenderPos = newY;
    fXRenderPos = newX;

    GetCurrentMargin(fYRenderPos, &left, NULL);
    fXRenderPos += left;

    fPrevImageAlignment = IA_TEXT;
    fPrevImageHeight = (USHORT)0;

    fLastCellAlignIndex = fAlignStackIndex;
}

/*******************************************************************************
 *  Function Name : LAYOUT_GetCurrentRenderingPositions
 *  Description   : This function is called to retreive the current rendering position(s).
 *                  Either one or both positions can be retreived.
 *
 *  Parameters    :
 *  Returns       : Nothing
 ******************************************************************************/
void LAYOUT_GetCurrentRenderingPositions(USHORT *x, USHORT *y)
{
    if (x!=NULL)
    {
        *x = fXRenderPos;
    }

    if (y!=NULL)
    {
        *y = fYRenderPos;
    }
}

/*******************************************************************************
 *  Function Name : LAYOUT_IncreaseYRenderPosition
 *  Description   : Change the y rendering position.  Offset can be negative to
 *                  move the y rendering position back up the page to allow text
 *                  to flow beside a table.
 *
 *  Parameters    :
 *  Returns       : Nothing
 ******************************************************************************/
void LAYOUT_IncreaseYRenderPosition(SHORT offset)
{
    /* Make the adjustment and then check that we are still in the frame! */
    fYRenderPos = (USHORT)(fYRenderPos + offset);

    if (fYRenderPos > (fpCurrentFrame->rect.y_start + fpCurrentFrame->rect.height))
    {
        TABLE_IgnoreRemainderOfTable(TRUE);
    }
}


/*******************************************************************************
 *  Function Name : LAYOUT_ClearRemainingImageHeights
 *  Description   : Clear the static that stores the height of any previous images.
 *
 *  Parameters    :
 *  Returns       : Nothing
 ******************************************************************************/
void LAYOUT_ClearRemainingImageHeights(USHORT *imageHeight)
{
    if (fPrevAdjustedY == FALSE && imageHeight!=NULL)
    {
        *imageHeight = fPrevImageHeight;
        fPrevAdjustedY = TRUE;
    }

    fPrevImageAlignment = IA_TEXT;
    fPrevImageHeight = (USHORT)0;
}


/*******************************************************************************
 *  Function Name : LAYOUT_ClearNewLineRequest
 *  Description   : Clear any previous new line request.
 *
 *  Parameters    :
 *  Returns       : Nothing
 ******************************************************************************/
void LAYOUT_ClearNewLineRequest(void)
{
    fNewLineExtraSpace = INVALID_LINE_SPACE;
}
/*****************************************************************************
******************************* Static Functions *****************************
*****************************************************************************/


