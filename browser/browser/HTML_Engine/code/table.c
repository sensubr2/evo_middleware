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
*  $Revision:   1.129.1.0  $$Author:   sujayb  $$Date:   Feb 09 2007 11:03:12  $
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
#include "contobj.h"
#include "bpalette.h"
#include "htmltag.h"
#include "css.h"
#include "actobj.h"
#include "form.h"
#include "table.h"
#include "iframe.h"
#include "video.h"


/*
** #defines and data definitions
*/
#define RULE_WIDTH              (2)    /* Width of rules    */
#define MAX_CAPTION_LENGTH      (100)  /* Maximum length of table captions that we support */
/*TODO #define SPACE_BETWEEN_TABLE_AND_CAPTION (2) */ /* well, what do you think!!  */
#define SPACE_AFTER_TABLE       (4)    /* Amount of extra space after the end of a table */

#define ROW_FLG_GROUP_START     0x01  /* Indicates that this row is the start of a group */
#define ROW_FLG_GROUP_END       0x02  /* Indicates that this row is the end of a group */

#define CELL_FLG_GROUP_END      0x01  /* Indicates column is the end of a group (used when drawing rules) */
#define CELL_FLG_PERCENTAGE     0x02  /* Indicates cell has a percentage width */
#define CELL_FLG_PROPORTIONAL   0x04  /* Indicates cell has a proptional width */
#define CELL_FLG_GROUP_START    0x08  /* Indicates column is the start of a group (used when drawing rules) */
#define CELL_FLG_DONT_EXPAND    0x10  /* Width was specifed on TH/TD tag with ColSpan==1, so     */
                                      /*    don't increment this column at the end of the table. */
#define DEFAULT_EMPTY_COL_WIDTH (1)   /* Default width of an empty column for auto layout tables (this should never be zero) */

typedef struct _margin {
   struct _margin *next;
   BOOLEAN left;
   USHORT size;
   USHORT start;
   USHORT end;
} MARGIN;

typedef struct _cell_data {
   MARGIN *Margins;                /* what margins are there? */
   SCREEN_TAG *pCellContents;      /* Tags of items still to be rendered for this cell */
   HORIZONTAL_ALIGNMENT Align;     /* Alignment options */
   FORM_TAG FormTag;               /* CQ5444 - The form that the objects in this cell relate to */
   USHORT StartRow;                /* 0 based start row of the table*/
   USHORT StartCol;                /* 0 based start column of the table*/
   USHORT RowSpan;                 /* how many rows does it span */
   USHORT ColSpan;                 /* columns spanned */
   /*UBYTE BgColour;*/                 /* Colour of the background of the cell */
   ULONG BgColour;                 /* Colour of the background of the cell */
   UBYTE NumObjects;
} CELL_DATA;

typedef struct _row_span {
    CELL_DATA *pCell;
    USHORT RemainingRows;
    USHORT RemainingHeight;
} ROW_SPAN;

typedef struct _col_defaults {
    HORIZONTAL_ALIGNMENT Align;     /* Default alignment for this column */
    USHORT StartPosX;               /* X position of the left side of the column */
    USHORT Width;                   /* Width of this column, 0 if unknown */
    UBYTE  Flags;                   /* Flags for this column (see CELL_FLG... above) */
} COL_DEFAULT;

typedef struct _table_row {
    CELL_DATA *Cells;               /* Pointer to the cells that are in this row. */
    HORIZONTAL_ALIGNMENT Align;     /* Default alignment for the row. */
    USHORT StartPosY;               /* Y position of the top side of the row. */
    USHORT Height;                  /* Max height of the cells in this row. */
    USHORT RemainingWidth;          /* How much space is avaiable outside the cells on this row */
    USHORT NumCells;                /* Number of cells on this row. */
    UBYTE Flags;                    /* Flags for the row (See ROW_FLG... above) */
} TABLE_ROW;

typedef struct _embedded_table {
    struct _table   *pTable;
    SCREEN_TAG      *pScrTag;
} EMBEDDED_TABLE;

/*
** Table structure and enum definitions and #defines
*/
typedef struct _table {
	struct _table   *pPrevious;         /* Parent Table */
    struct _table   *pNext;             /* Next Table - used for AUTOLAYOUT */
    EMBEDDED_TABLE  *pAllSubTables;     /* Pointer to all allocated table structures */
	COL_DEFAULT     *ColumnDefaults;    /* Defaults for columns (used for Progressive rendering) */
    TABLE_ROW       *Rows;              /* All of the Rows in this table */
    CELL_DATA       *pCurrentCell;       /* the current cell !! */
    ROW_SPAN        *RowSpans;          /* Keep track of the row spans. */
	UBYTE           *Caption;           /* If it has a caption - the text will be here! */
	CAPTION_POSITION CaptionPos;        /* Where does the caption get placed? */
    BORDER_TYPE     BorderType;         /* What borders does this table have? */
	RULE_TYPE       RuleType;           /* and what rules? */
	TABLE_STATE     State;              /* what state is the table in? */
	BOOLEAN         StartOfLine;        /* Do we need to put a new line break in? */
    BOOLEAN         BodyGroup;          /* The next row is the start of a body group */
    HORIZONTAL_ALIGNMENT align;         /* alignment attribute for the table */
    USHORT          NumSubTables;       /* How many sub tables are there? */
	USHORT          Border;             /* What size(width) are the borders? */
	USHORT          Table_x;            /* position of the left side of the table */
	USHORT          Table_y;            /* top of the table */
    USHORT          SpecifiedTableWidth;/* The width specified on the CreateTable() call */
	USHORT          TableWidth;         /* width of the table!! */
	UBYTE           CellSpacing;        /* spacing between the cells */
    UBYTE           CellPadding;        /* padding inside the cells */
	UBYTE           NumColumns;         /* number of columns */
    UBYTE           NumRows;            /* Number of Rows */
    UBYTE           NumRowSpans;        /* Number of Row Spans */
    UBYTE           CurrentRowIndex;    /* 0 based row index */
    UBYTE           CurrentColIndex;    /* 0 based col index */
    /*UBYTE           BgColour;*/           /* background colour of the table */
    ULONG           BgColour;           /* background colour of the table */
} TABLE;


/*
** static function prototypes
*/
static void InitialiseTable(TABLE *pTable);
static void CreateCell( TABLE *pTable,
                        HORIZONTAL_ALIGNMENT align,
                        USHORT rowspan,
				        USHORT colspan,
				        BOOLEAN header,
				        ULONG bg_colour,
				        USHORT width,
				        WIDTH_SPECIFICATION width_spec,
				        USHORT height,
                        WIDTH_SPECIFICATION height_spec);
static void CreateColumns(TABLE *pTable,
                         USHORT width,
                         WIDTH_SPECIFICATION width_spec,
                         USHORT span,
                         HORIZONTAL_ALIGNMENT align,
                         BOOLEAN group);
static void CreateRow(TABLE *pTable, HORIZONTAL_ALIGNMENT align);

static BOOLEAN IncreaseColumnWidth(TABLE *pTable, USHORT NewObjWidth);
static BOOLEAN IncreaseRowHeight(TABLE *pTable, USHORT NewHeight, BOOLEAN incCurrent);
static USHORT GetCellWidth(TABLE *pTable, CELL_DATA *pCell );
static USHORT GetCellHeight(TABLE *pTable, CELL_DATA *pCell );
static BOOLEAN CalculateColumnWidths(TABLE *pTable);

static void DrawCell(CELL_DATA *pCell);
static void DrawRow(TABLE_ROW *pCell );

static BOOLEAN StartTableBody( void );
static void EndCell( void );
static void CleanCurrentTable( void );
static void CleanTable( TABLE *pTable );
static void AdjustColIndex( void );
static void DrawRules( void );
static UBYTE NextColumnIndex( void );
static void AddSubTable(TABLE *pTable, TABLE *pNewTable);
static void AddNewMargin(TABLE *pTable, IMAGE_ALIGN i_align, USHORT y_pos, USHORT width, USHORT height, USHORT *x_pos);
static BOOLEAN GetMargin( TABLE *pTable, USHORT y, USHORT *left, USHORT *right);
/*TODO static void AddCaption( BOOLEAN at_top );*/

/*
** Common variables for tables and table data declarations
*/
static TABLE fTopTable = {0,};
static TABLE *fpCurrentTable;
static FRAME *fpCurrentFrame;

static BOOLEAN fIgnoreTable = FALSE;
static COL_DEFAULT fColGroupValues;
static BOOLEAN fbColGroupActive;
static BOOLEAN fbColAddedToGroup;


/******************************************************************************
**************************** HTML Table Handling functions ********************
******************************************************************************/

STATUS TABLE_InitTopTable(FRAME *pFrame)
{
    /*
    ** The concept of a 'top' table is used to help the layout of objects on the screen.  This
    ** code has to work for HTML tables as well as 'normal' HTML pages, so we just create
    ** a 'top' table and treat a normal HTML page as a table with only one cell!!
    ** The 'top' table is a 1x1 table (has one cell) so we create it here as there will
    ** not be a call to CellData() for it.
    */
    fpCurrentTable = &fTopTable;
    fpCurrentFrame = pFrame;

    CleanUpTables();                /* Clear the memory allocated to any previous tables */

    InitialiseTable(fpCurrentTable);/* clear the 'top table' */

	fTopTable.State = TOP;

    CreateRow(&fTopTable, HA_UNDEFINED);
    CreateColumns(&fTopTable, fTopTable.TableWidth, WS_ABSOLUTE, 1, HA_UNDEFINED, FALSE);
    CreateCell(&fTopTable, HA_UNDEFINED, 1, 1, FALSE, fTopTable.BgColour, fTopTable.TableWidth, WS_ABSOLUTE, 0, WS_ABSOLUTE);
    /* Now we have a 1x1 table that we can add objects to etc... as if it was a normal HTML table. */

    return OK;
}


TABLE_STATE TABLE_GetCurrentTableState(void)
{
    TABLE_STATE state = IGNORE;

    if (fpCurrentTable!=NULL && fIgnoreTable==FALSE)
    {
        state = fpCurrentTable->State;
    }

    return state;
}

void TABLE_IgnoreRemainderOfTable(BOOLEAN endOfFrame)
{
    if (fpCurrentTable!=NULL)
    {
		if (endOfFrame==TRUE)
		{
			fpCurrentTable->State = OUT_OF_SPACE;
		} else {
			fpCurrentTable->State = IGNORE;
			g_bInBody = FALSE;
		}
    }
}

USHORT TABLE_GetCellStartPosition(void)
{
    USHORT startPos = 0;

    if (fpCurrentTable!=NULL)
    {
        startPos = (USHORT)(fpCurrentTable->ColumnDefaults[fpCurrentTable->CurrentColIndex].StartPosX
                                + fpCurrentTable->CellPadding);
    }

    return startPos;
}

USHORT TABLE_GetRightEdgeOfCell(void)
{
    USHORT ret = 0;

    if (fpCurrentTable!=NULL && fpCurrentTable->pCurrentCell!=NULL)
    {
        /* GetCurrentCellWidth() includes any spans; ColumnDefaults.Width is only the width of this column! */
        ret = (USHORT)(fpCurrentTable->ColumnDefaults[fpCurrentTable->CurrentColIndex].StartPosX +
                                    GetCellWidth(fpCurrentTable, fpCurrentTable->pCurrentCell));
    }

    return ret;
}


STATUS TABLE_AddObjectToCell(SCREEN_TAG *pTag, FORM_TAG form)
{
    STATUS status = ERROR;

    if (fpCurrentTable!=NULL && fpCurrentTable->pCurrentCell!=NULL)
    {
        /* If we haven't decided on an alignment yet - use the cell default */
        if (pTag->align == HA_UNDEFINED)
        {
            pTag->align = fpCurrentTable->pCurrentCell->Align;
        }

        /* CQ 5444 - store the FormTag of form objects in this cell */
        if (pTag->type==TT_TEXTAREA && fpCurrentTable->pCurrentCell->FormTag==NULL)
        {
            fpCurrentTable->pCurrentCell->FormTag = form;
        }

        /* The linked list is maintained by the frame and so we only store the first item in the cell */
    	if (fpCurrentTable->pCurrentCell->pCellContents == NULL)
		{
			fpCurrentTable->pCurrentCell->pCellContents = pTag;
		}
		fpCurrentTable->pCurrentCell->NumObjects++;
		fpCurrentTable->StartOfLine = FALSE;

        if (fpCurrentTable->State == BODY_AUTOLAYOUT || fpCurrentTable->State == BODY_AUTOLAYOUT_NO_COLS)
        {
            /*
            ** If the object width is less than the current column width and the current column width
            ** was found using a column span, reset the width and move the spare width across.
            */
            if ((fpCurrentTable->ColumnDefaults[fpCurrentTable->CurrentColIndex].Width >= pTag->width) &&
                  ((fpCurrentTable->ColumnDefaults[fpCurrentTable->CurrentColIndex].Flags & CELL_FLG_DONT_EXPAND)==0))
            {
                int j=fpCurrentTable->CurrentColIndex;
                int MaxIndex = fpCurrentTable->CurrentColIndex + fpCurrentTable->pCurrentCell->ColSpan;

                for (; (j<MaxIndex) && ((j+1)<fpCurrentTable->NumColumns); ++j)
                {
                    if (fpCurrentTable->ColumnDefaults[j+1].Width != 0)
                    {
                        break;
                    }
                }

                if (j==MaxIndex)
                {
                    /* The current column_default width was set with a col_span, so adjust accordingly. */
                    fpCurrentTable->ColumnDefaults[j].Width +=
                        fpCurrentTable->ColumnDefaults[fpCurrentTable->CurrentColIndex].Width - pTag->width;
                    fpCurrentTable->ColumnDefaults[fpCurrentTable->CurrentColIndex].Width = pTag->width;
                }
            }
        }
        status = OK;
	}

    return status;
}


void TABLE_RemoveObjectsFromCell(void)
{
   if (fpCurrentTable!=NULL && fpCurrentTable->pCurrentCell!=NULL)
   {
       fpCurrentTable->pCurrentCell->pCellContents = NULL;
       fpCurrentTable->pCurrentCell->NumObjects = 0;
   }
}


BOOLEAN TABLE_AtStartOfLine(void)
{
    BOOLEAN start = FALSE;

    if (fpCurrentTable!=NULL)
    {
        start = fpCurrentTable->StartOfLine;
    }

    return start;
}

void TABLE_StartedNewLine(void)
{
    if (fpCurrentTable!=NULL)
    {
        fpCurrentTable->StartOfLine = TRUE;
    }
}


void TABLE_GetCurrentCellIndices(USHORT *pRow, USHORT *pCol)
{
    if (pRow!=NULL)
    {
        *pRow = fpCurrentTable->CurrentRowIndex;
    }

    if (pCol!=NULL)
    {
        *pCol = fpCurrentTable->CurrentColIndex;
    }
}

/*******************************************************************************
 *
 *  Function Name : CreateTable
 *  Description   : This function is called when a TABLE tag is seen
 *
 *  Parameters    : width        - Table width if 0 default to frame width
 *                  width_spec   - Whether the width is absolute or percentage
 *                  border       - Border width
 *                  border_type  - Border type. If undefined and border !0
 *                                 default to BT_BOX, if undefined and border
 *                                 0 set to BT_VOID
 *                  rule_type    - Type of rule to use, if undefined and border
 *                                 0 set to FT_NONE, if undefined and border !0
 *                                 set to FT_ALL
 *                  cell_spacing - Celling spacing value
 *                  cell_padding - Celling padding value
 *                  bg_colour    - table background colour
 *  Returns       : STATUS - success status
 *
 ******************************************************************************/
STATUS CreateTable( USHORT       width,
					WIDTH_SPECIFICATION width_spec,
					USHORT       height,
					USHORT       border,
					BORDER_TYPE  border_type,
					RULE_TYPE    rule_type,
					UBYTE        cell_spacing,
					UBYTE        cell_padding,
					ULONG        bg_colour,
                    HORIZONTAL_ALIGNMENT h_align)
{
    TABLE *new_table;
    SCREEN_TAG *pst;
    STATUS status = ERROR;
    USHORT leftMargin=(USHORT)0;
    USHORT rightMargin=(USHORT)0;

    /* If we are ignoring the table */
    if (fIgnoreTable)
    {
        /* Prevent an error status from being returned */
        status = OK;
    }
    else
    {
        if ( fpCurrentTable->State == BODY_PROGRESSIVE ||
             fpCurrentTable->State == BODY_AUTOLAYOUT ||
             fpCurrentTable->State == BODY_AUTOLAYOUT_NO_COLS ||
             fpCurrentTable->State == TOP )
        {
            new_table = BROWSER_malloc( sizeof( TABLE ));
            if ( new_table != NULL )
            {
                status = OK;

                InitialiseTable (new_table);
                AddSubTable(fpCurrentTable, new_table);

                if ( fpCurrentTable->StartOfLine == FALSE )
                {   /* We should always start a table on a new line. */
                    /* Calling this with INVALID_LINE_SPACE means we use the previous requested extra
                    ** space, or 0 extra space.
                    */
                    DoNewLine( INVALID_LINE_SPACE );
                }

                /* Position the new table and link it to the 'parent' table */
                new_table->pPrevious = fpCurrentTable;

                if ( border!=0 )
                {   /* If a border width was specified, ensure that we have valid border and rule types */
                    if ( border_type==BT_UNDEFINED )
                        border_type = BT_BOX;
                    if ( rule_type==RT_UNDEFINED )
                        rule_type = RT_ALL;
                }
                else
                {   /* 0 border, so border type is void and rules=none */
                    border_type = BT_VOID;
                    if ( rule_type==RT_UNDEFINED )
                        rule_type = RT_NONE;
                }

                if (rule_type!=RT_NONE && cell_spacing<RULE_WIDTH)
                {
                    cell_spacing=RULE_WIDTH;
                }

	            /*
                ** Set the values that we have been given for this new table.
                */
                new_table->align = h_align;             /* is used at end_table unless height is specified. */
                new_table->CellSpacing = cell_spacing;
                new_table->CellPadding = cell_padding;
                new_table->BgColour = bg_colour;
                new_table->BorderType = border_type;
	            new_table->RuleType = rule_type;
                new_table->Border = (border==1 ? RULE_WIDTH : border);
                LAYOUT_IncreaseYRenderPosition((SHORT)(new_table->Border));
	            LAYOUT_GetCurrentRenderingPositions(NULL, &(new_table->Table_y));
                GetMargin(fpCurrentTable, new_table->Table_y, &leftMargin, &rightMargin);
	            new_table->Table_x = fpCurrentTable->ColumnDefaults[fpCurrentTable->CurrentColIndex].StartPosX +
                                        fpCurrentTable->CellPadding + new_table->Border + leftMargin;
                new_table->SpecifiedTableWidth = width;
	            new_table->TableWidth = GetCellWidth(fpCurrentTable, fpCurrentTable->pCurrentCell) -
                                        (2*fpCurrentTable->CellPadding) - leftMargin - rightMargin;
                if (width!=0)
                {
                    if (width_spec == WS_PERCENTAGE)
                    {
                        USHORT new_width = (USHORT)(((new_table->TableWidth - (new_table->Border *2)) * width) / 100);
                        width = new_width;
                        new_table->SpecifiedTableWidth = new_width;
                    }

                    if ((width <= new_table->TableWidth))
                    {
                        new_table->TableWidth = width;
                    } else {
                        if (IncreaseColumnWidth(fpCurrentTable, (USHORT)(width+(2*new_table->Border))) == TRUE)
                        {
                            new_table->TableWidth = width;
                        } else {
#ifdef REPORT_WARNINGS
                            Browser_ReportWarning("Reducing width of table on page %s to fit in page.\n", fpCurrentFrame->szSrc);
#endif
                            width = new_table->TableWidth;
                            new_table->SpecifiedTableWidth = width;
                        }
                    }
                }

                /*
                ** Now that we have our best guess at the table width check the positioning of it, based on
                ** the current alignment.
                */
                if ((height>0) && (h_align==HA_LEFT || h_align==HA_RIGHT))
                {
                    /* Add a margin to the cell that we are adding the table to. */
                    /* Note - Table_y is yRenderPos + border, so add the margin to include the border */
                    AddNewMargin(fpCurrentTable,
                                 h_align==HA_LEFT?IA_LEFT:IA_RIGHT,
                                 (USHORT)(new_table->Table_y - new_table->Border),
                                 (USHORT)(new_table->TableWidth + (2*new_table->Border)),
                                 height,
                                 &(new_table->Table_x));
                    new_table->Table_x += new_table->Border;
                    new_table->align = HA_IGNORE;       /* undefine this to confirm that we have */
                                                        /* already created a margin              */
                }
                else if (h_align == HA_RIGHT)
                {
	                new_table->Table_x = fpCurrentTable->ColumnDefaults[fpCurrentTable->CurrentColIndex].StartPosX +
                                         (GetCellWidth(fpCurrentTable, fpCurrentTable->pCurrentCell)) - (new_table->TableWidth) - rightMargin;
                }
                else if (h_align == HA_CENTER || GetCurrentAlignment() == HA_CENTER)
                {
	                new_table->Table_x = fpCurrentTable->ColumnDefaults[fpCurrentTable->CurrentColIndex].StartPosX +
                                         (GetCellWidth(fpCurrentTable, fpCurrentTable->pCurrentCell)/2) - (new_table->TableWidth/2);
                }
                else if (GetCurrentAlignment() == HA_RIGHT)
                {
	                new_table->Table_x = fpCurrentTable->ColumnDefaults[fpCurrentTable->CurrentColIndex].StartPosX +
                                         (GetCellWidth(fpCurrentTable, fpCurrentTable->pCurrentCell)) - (new_table->TableWidth) - rightMargin;
                }

                /* CQ3014 - Items in a cell should be left aligned, regardless of previous tags */
                PushAlignment(HA_LEFT);

                if (fIgnoreTable == FALSE)
                {
                    /* Draw in the background if we have been given a height. */
			        if (height)
			        {
			            USHORT x1, x2, y1, y2;
                        BOOLEAN bRedrawHourglass=FALSE;

			            x1 = new_table->Table_x;
			            x2 = x1 + new_table->TableWidth;
						if (x2 >(fpCurrentFrame->rect.x_start + fpCurrentFrame->rect.width))
						{
							x2 = (fpCurrentFrame->rect.x_start + fpCurrentFrame->rect.width); 
						}

			            y1 = new_table->Table_y;
			            y2 = y1 + height;
						if (y2 >(fpCurrentFrame->rect.y_start + fpCurrentFrame->rect.height))
						{
							y2 = (fpCurrentFrame->rect.y_start + fpCurrentFrame->rect.height); 
						}

                        if (APPMGRIsHourGlassVisible())
                        {
                            if (APPMGRHideHourGlassArea(x1, y1, (USHORT)(x2-x1+1), (USHORT)(y2-y1+1))==OK)
	                        {
		                        bRedrawHourglass=TRUE;
	                        }
                        }
			            APIDrawRectangleTrueColour(tarea,  x1, x2, y1, y2, new_table->BgColour);
                        if (bRedrawHourglass)
                        {
	                        Browser_ShowHourGlass(TRUE);
                        }
			        }

                    /*
                    ** If we are using AUTOLAYOUT to render this table then we need to add a new screen tag to
                    ** the current table to let it know that there is a table to render inside this cell, when it
                    ** tries to render the AUTOLAYOUT table.
                    */
                    if (fpCurrentTable->State == BODY_AUTOLAYOUT || fpCurrentTable->State == BODY_AUTOLAYOUT_NO_COLS)
                    {
                        pst = NewTag(TT_TABLE);
                        if (pst != NULL)
                        {
                            pst->align = GetCurrentAlignment();
                            pst->width = (USHORT)(new_table->TableWidth + (2*new_table->Border));
                            fpCurrentTable->pNext = new_table;
                            fpCurrentTable->pAllSubTables[fpCurrentTable->NumSubTables-1].pScrTag = pst;

                            if (fpCurrentTable->pCurrentCell != NULL)
                            {
                                fpCurrentTable->pCurrentCell->pCellContents = pst;
                            }
                            fpCurrentTable->pCurrentCell->NumObjects++;
                        } else {
                            Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"CreateTable: NewTag(TT_TABLE)");
                            fIgnoreTable = TRUE;
                            fpCurrentTable->State = IGNORE;
                            status = ERROR;
                        }
                    }
                } /* fIgnoreTable == FALSE */

                /* Set the Current Table pointer to the new table so that the HTML that gets decoded gets
                ** added to the correct table!! */
                fpCurrentTable = new_table;
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"CreateTable: new_table");
                fIgnoreTable = TRUE;
                fpCurrentTable->State = IGNORE;
            }
        }
        else
        {
            Browser_ReportError(ERROR_HTML_TAG_ERROR, (UBYTE*)"CreateTable: Current Table has no cells.  Ignoring current table.");
            fIgnoreTable = TRUE;
            fpCurrentTable->State = IGNORE;
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : SetTableBackgroundColour
 *  Description   : This function is called to set the background colour of the current table
 *
 *  Parameters    : Background colour palette index
 *  Returns       :
 *
 ******************************************************************************/
void SetTableBackgroundColour(ULONG bg_colour)
{
    if (fpCurrentTable && fIgnoreTable==FALSE)
    {
        if (fpCurrentTable->pCurrentCell)
        {
            fpCurrentTable->pCurrentCell->BgColour = bg_colour;
        }
        fpCurrentTable->BgColour = bg_colour;
    }
}

/*******************************************************************************
 *
 *  Function Name : FinishedTable
 *  Description   : This function is called when a /TABLE tag is seen
 *
 *  Parameters    : None
 *  Returns       : STATUS - success status
 *
 ******************************************************************************/
STATUS FinishedTable( void )
{
    UBYTE i=0;
    UBYTE ColsToExpand=0;
    USHORT TotalCellWidth = 0;
    USHORT NextColStartX = 0;
    USHORT TotalHeight = 0;
    int HighestRowSpanRemainder = 0;
    SHORT AlignmentOffset=0;
    USHORT CurrentYPos=0;
    BOOLEAN bRedrawHourglass=FALSE;

    if (fIgnoreTable==FALSE)
    {
        if (fpCurrentTable!=NULL && fpCurrentTable!=&fTopTable)
        {
            if (fpCurrentTable->State == BODY_AUTOLAYOUT_NO_COLS)
            {
                /* This must be a single row table, so calculate the column widths and change the state. */
                CalculateColumnWidths(fpCurrentTable);
            }

            /* CQ2714 - Make sure that we finish off the previous cell! */
            if (fpCurrentTable->pPrevious != NULL && fpCurrentTable->pPrevious->State!=END_AUTOLAYOUT)
            {
                /* If we are rendering a subtable of an autolayout table, this has been called already */
                EndCell();
            }

            /* Find any rowspans that expire on this row and ensure that the row is high enough. */
            for (i=0; i<fpCurrentTable->NumRowSpans; ++i)
            {
                if (fpCurrentTable->RowSpans[i].RemainingRows==1)
                {
                    fpCurrentTable->RowSpans[i].RemainingRows = 0;
                    if (fpCurrentTable->RowSpans[i].RemainingHeight > HighestRowSpanRemainder)
                    {
                        HighestRowSpanRemainder = fpCurrentTable->RowSpans[i].RemainingHeight;
                    }
                    fpCurrentTable->RowSpans[i].RemainingHeight = 0;
                }
            }
            IncreaseRowHeight(fpCurrentTable, (USHORT)HighestRowSpanRemainder, TRUE);

            TotalHeight = (USHORT)fpCurrentTable->CellSpacing; /* The spacing at the top of the table */
            /* Calculate the real table height and set the row height of the previous table. */
            for (i=0; i<fpCurrentTable->NumRows; ++i)
            {
                TotalHeight += fpCurrentTable->Rows[i].Height + fpCurrentTable->CellSpacing;
            }

            if (fpCurrentTable->pPrevious->State != END_AUTOLAYOUT)
            {
    /*TODO            AddCaption(FALSE);*/
                /* Set the width and height of this table in the cell of the previous table */
                IncreaseRowHeight(fpCurrentTable->pPrevious, (USHORT)(TotalHeight + (2*fpCurrentTable->pPrevious->CellPadding)+(2*fpCurrentTable->Border)), FALSE);
                if (GetCellWidth(fpCurrentTable->pPrevious, fpCurrentTable->pPrevious->pCurrentCell) < fpCurrentTable->TableWidth+(2*fpCurrentTable->Border) )
                {
                    IncreaseColumnWidth(fpCurrentTable->pPrevious, (USHORT)(fpCurrentTable->TableWidth+(2*fpCurrentTable->Border)));
                }
            }

            /*
            ** For AUTOLAYOUT tables, change the table state and ensure that the rows/columns and objects have
            ** correct positioning, then draw the background and draw each row.
            ** Beware: Tables embedded in AUTOLAYOUT tables should not be drawn until the parent table is drawn!
            */
            if (fpCurrentTable->State == BODY_AUTOLAYOUT)
            {
                if (fpCurrentTable->pPrevious->State!=BODY_AUTOLAYOUT && fpCurrentTable->pPrevious->State!=BODY_AUTOLAYOUT_NO_COLS)
                {
                    fpCurrentTable->State = END_AUTOLAYOUT;

                    /* Calculate the total cell width so that the table width is known                   */
                    /* The table alignment can then be set and finally the columns positioned correctly. */
                    TotalCellWidth = fpCurrentTable->CellSpacing;
                    for (i=0; i<fpCurrentTable->NumColumns; i++)
                    {
                        TotalCellWidth += fpCurrentTable->ColumnDefaults[i].Width + fpCurrentTable->CellSpacing;
                        /* Count how many cols to share any spare width between */
                        if ((fpCurrentTable->ColumnDefaults[i].Flags & CELL_FLG_DONT_EXPAND)==0)
                        {
                            ++ColsToExpand;
                        }
                    }

                    /* If the width calculated is greater than the specified width (in the TABLE tag) then
                    ** increase the width as necessary, otherwise use the width specified.
                    */
                    if (fpCurrentTable->SpecifiedTableWidth < TotalCellWidth)
                    {
                        fpCurrentTable->TableWidth = TotalCellWidth;
                    }
                    /* Otherwise the actual table width is less than the specified width
                       so we have some spare width to play with */
                    else
                    {
                        /* Count how many columns to include and calculate the incremental width for each one */
                        USHORT AdditionalWidth = 0;
                        UBYTE Remainders = 0;

                        /* We would prefer to share the spare width with columns that only contain
                           cells with no explicit width specified (i.e. CELL_FLG_DONT_EXPAND flag NOT set).
                           However if no such columns exist then the spare width will be shared evenly
                           amoungst all columns
                           [fix for Defect 2253 Browser iADK] */
                        AdditionalWidth = (fpCurrentTable->SpecifiedTableWidth - TotalCellWidth)/(ColsToExpand ? ColsToExpand : fpCurrentTable->NumColumns);
                        Remainders = (fpCurrentTable->SpecifiedTableWidth - TotalCellWidth)%(ColsToExpand ? ColsToExpand : fpCurrentTable->NumColumns);

                        for (i=0; i<fpCurrentTable->NumColumns; ++i)
                        {
                            /* Either there are no columns to expand in which case we are expanding
                               all columns anyway or this column can be expanded
                               [fix for Defect 2253 Browser iADK] */
                            if ((ColsToExpand == 0) ||
                                (fpCurrentTable->ColumnDefaults[i].Flags & CELL_FLG_DONT_EXPAND)==0)
                            {
                                fpCurrentTable->ColumnDefaults[i].Width+=AdditionalWidth;

                                if (Remainders>0)
                                {   /* Make sure we catch the remainder as well! */
                                    fpCurrentTable->ColumnDefaults[i].Width++;
                                    Remainders--;
                                }
                            }
                        } /* for each column */

                        fpCurrentTable->TableWidth = fpCurrentTable->SpecifiedTableWidth;
                    }

                    /* One last check for alignment so that we draw the table in the correct place. */
                    /* Priority Order of alignment: table_tag -> Paragraph alignment */
                    if (fpCurrentTable->align == HA_LEFT || fpCurrentTable->align == HA_RIGHT)
                    {
                        /* Note - Table_y is yRenderPos + border, so add the margin to include the border */
                        AddNewMargin(fpCurrentTable->pPrevious,
                             fpCurrentTable->align==HA_LEFT?IA_LEFT:IA_RIGHT,
                             (USHORT)(fpCurrentTable->Table_y - fpCurrentTable->Border),
                             (USHORT)(fpCurrentTable->TableWidth + (2*fpCurrentTable->Border)),
                             (USHORT)(TotalHeight + (2*fpCurrentTable->pPrevious->CellPadding)+(2*fpCurrentTable->Border)),
                             &(fpCurrentTable->Table_x));
                        fpCurrentTable->Table_x+=fpCurrentTable->Border;
                        fpCurrentTable->align = HA_IGNORE;
                    }
                    else if (GetCurrentAlignment()==HA_CENTER || fpCurrentTable->align==HA_CENTER)
                    {
	                    fpCurrentTable->Table_x = fpCurrentTable->pPrevious->ColumnDefaults[fpCurrentTable->pPrevious->pCurrentCell->StartCol].StartPosX +
                                             (GetCellWidth(fpCurrentTable->pPrevious, fpCurrentTable->pPrevious->pCurrentCell)/2) - (fpCurrentTable->TableWidth/2);
                    }
                    /* CENTER alignment is done in CreateTable() */
                    else if (GetCurrentAlignment()==HA_RIGHT && fpCurrentTable->align==HA_UNDEFINED)
                    {
	                    fpCurrentTable->Table_x = fpCurrentTable->pPrevious->ColumnDefaults[fpCurrentTable->pPrevious->pCurrentCell->StartCol].StartPosX +
                                                    GetCellWidth(fpCurrentTable->pPrevious, fpCurrentTable->pPrevious->pCurrentCell) -
                                                    fpCurrentTable->TableWidth;
                    }

                    /* Change the starting position for the columns, the object positions will be changed before rendering. */
                    NextColStartX = fpCurrentTable->Table_x + fpCurrentTable->CellSpacing;
                    for (i=0; i<fpCurrentTable->NumColumns; ++i)
                    {
                        if (fpCurrentTable->ColumnDefaults[i].StartPosX != NextColStartX)
                        {
                            fpCurrentTable->ColumnDefaults[i].StartPosX = NextColStartX;
                        }
                        NextColStartX += fpCurrentTable->ColumnDefaults[i].Width + fpCurrentTable->CellSpacing;
                    }

                    /* Draw the background then draw each row. */
                    if (fpCurrentTable->BgColour != fpCurrentFrame->bg_colour)
                    {
                        if (APPMGRIsHourGlassVisible())
                        {
                            if (APPMGRHideHourGlassArea(fpCurrentTable->Table_x, fpCurrentTable->Table_y,
								                        fpCurrentTable->TableWidth, TotalHeight)==OK)
	                        {
		                        bRedrawHourglass=TRUE;
	                        }
                        }
                        APIDrawRectangleTrueColour(tarea,  (USHORT)fpCurrentTable->Table_x,
                                                 (USHORT)(fpCurrentTable->Table_x + fpCurrentTable->TableWidth),
                                                 (USHORT)fpCurrentTable->Table_y,
                                                 (USHORT)(fpCurrentTable->Table_y + TotalHeight),
                                                 fpCurrentTable->BgColour);
                        if (bRedrawHourglass)
                        {
	                        Browser_ShowHourGlass(TRUE);
                        }
                    }

                    for (i=0; i<fpCurrentTable->NumRows; ++i)
                    {
                        /* This will cause each cell to be drawn too!! */
                        DrawRow(&fpCurrentTable->Rows[i]);
                    }

                    /* Draw the lines that make up the border of the table and the rules around the cells */
                    if ( !(fpCurrentTable->BorderType==BT_VOID && fpCurrentTable->RuleType==RT_NONE) )
                    {
                        DrawRules();
                    }

                    if (fpCurrentTable->pPrevious!=NULL && fpCurrentTable->pPrevious->State==TOP)
                    {
                        /* Need to check for margins that start at the top of this table to see if  */
                        /* we need to reset the y position or not.                                  */
                        if (fpCurrentTable->align == HA_IGNORE)
                        {
                            /* We did have a HA_LEFT or HA_RIGHT, so we should allow wrapping around the table */
                            AlignmentOffset = (SHORT)(fpCurrentTable->Table_y - GetCurrentLineSpacing() - fpCurrentTable->Border);
                        }
                        else
                        {
                            /* Set the rendering position to below the table */
                            AlignmentOffset = (SHORT)(fpCurrentTable->Table_y + TotalHeight + fpCurrentTable->Border + SPACE_AFTER_TABLE - GetCurrentLineSpacing());
                        }
                        LAYOUT_GetCurrentRenderingPositions(NULL, &CurrentYPos);
                        AlignmentOffset -= (SHORT)CurrentYPos;
                        LAYOUT_IncreaseYRenderPosition( AlignmentOffset );
                    }

                    /* Release any memory associated with the current table and start pointing to the previous one!*/
                    CleanCurrentTable();
                    DoNewLine(0);
                } else {
                    /* As we will not be cleaning up this table, make sure we set the CurrentTable Pointer correctly.*/
                    if (fpCurrentTable->pPrevious->pNext == fpCurrentTable)
                    {
                        fpCurrentTable = fpCurrentTable->pPrevious;
        #ifdef REPORT_WARNINGS
                    } else {
                        Browser_ReportWarning("Table nesting incorrect.\n");
        #endif
                    }
                }
            } else if (fpCurrentTable->State == BODY_PROGRESSIVE) {
                /* The EndCell() at the start of this Function ensures that everything is rendered, so
                ** Draw the lines that make up the border of the table and the rules around the cells.
                */
                if ( !(fpCurrentTable->BorderType==BT_VOID && fpCurrentTable->RuleType==RT_NONE) )
                {
                    DrawRules();
                }

                if (fpCurrentTable->pPrevious!=NULL && fpCurrentTable->pPrevious->State==TOP)
                {
                    /* Need to check for margins that start at the top of this table to see if  */
                    /* we need to reset the y position or not.                                  */
                    if (fpCurrentTable->align == HA_IGNORE)
                    {
                        /* We did have a HA_LEFT or HA_RIGHT, so we should allow wrapping around the table */
                        AlignmentOffset = (SHORT)(fpCurrentTable->Table_y - GetCurrentLineSpacing());
                    }
                    else
                    {
                        /* Set the rendering position to below the table */
                        AlignmentOffset = (SHORT)(TotalHeight + fpCurrentTable->Table_y + fpCurrentTable->Border + SPACE_AFTER_TABLE - GetCurrentLineSpacing());
                    }
                    LAYOUT_GetCurrentRenderingPositions(NULL, &CurrentYPos);
                    AlignmentOffset -= (SHORT)CurrentYPos;
                    LAYOUT_IncreaseYRenderPosition( AlignmentOffset );
                }

                /* Release any memory associated with the current table and start pointing to the previous one!*/
                CleanCurrentTable();
                DoNewLine(0);
            } /* AUTOLAYOUT */

            /* CQ3014 - Remove the forced LEFT alignment that was set at the start of this table. */
            PopAlignment();
            LAYOUT_ClearRemainingImageHeights((USHORT *)NULL);
        }
#ifdef REPORT_WARNINGS
        else /* fpCurrentTable!=NULL && fpCurrentTable->pPrevious!=&fTopTable */
        {
            /* If we get here then we have found a </table> in an incorrect place. */
            Browser_ReportWarning("</TABLE> found without matching <TABLE>.\n");
        }
#endif
    } else {
        /* Release any memory associated with the current table and start pointing to the previous one!*/
        CleanCurrentTable();
        /* CQ3014 - Remove the forced LEFT alignment that was set at the start of this table. */
        PopAlignment();
		if (fpCurrentTable->State != IGNORE)
		{
			fIgnoreTable = FALSE;
		}
    } /* fIgnoreTable == FALSE  */

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : ColumnGroup
 *  Description   : This function is called when a COLGROUP tag is seen
 *
 *  Parameters    : width        - Default cell width for this columnn group
 *                  width_spec   - What width represents
 *                                 absolute/percentage/proportional
 *                  span         - Number of cells that have the default width
 *                  align        - Default alignment
 *                                 0 set to FT_NONE, if undefined and border !0
 *                                 set to FT_ALL
 *                  cell_spacing - Celling spacing value
 *                  cell_padding - Celling padding value
 *  Returns       : STATUS - success status
 *
 ******************************************************************************/
STATUS ColumnGroup( USHORT width,
					WIDTH_SPECIFICATION width_spec,
					USHORT span,
					HORIZONTAL_ALIGNMENT align )
{
    /* Make sure the table is in the correct state. */
    if (fIgnoreTable==FALSE)
    {
        if ((fpCurrentTable!=NULL) &&
            (fpCurrentTable->State==START || fpCurrentTable->State==COLUMNS ||
                fpCurrentTable->State==CAPTION_AUTOLAYOUT || fpCurrentTable->State==CAPTION_PROGRESSIVE))
        {
            /*
            ** If the span attribute was not specified then the number of columns in this group is the
            ** number of COL tags found before the start of the table or the end of the colgroup.
            ** The default is 1 if no COL tags are found before the end of the colgroup.
            */
            FinishColumnGroup();    /* Make sure that we have finished the last column group */

            if (span > 1)
            {
                CreateColumns(fpCurrentTable, width, width_spec, span, align, TRUE);
            } else {
                fbColGroupActive = TRUE;
                fbColAddedToGroup = FALSE;

                if (width != 0)
                {
                    if (width_spec == WS_PROPORTIONAL)
                    {
                        fColGroupValues.Flags = CELL_FLG_PROPORTIONAL;
                    } else if (width_spec == WS_PERCENTAGE) {
                        fColGroupValues.Flags = CELL_FLG_PERCENTAGE;
                    } else {
                        width += 2*fpCurrentTable->CellPadding;
                        fColGroupValues.Flags = 0;
                    }
                    fColGroupValues.Width = width;
                }
                fColGroupValues.Align = align;
            }
            fpCurrentTable->State = COLUMNS;
        } else {
            Browser_ReportError(ERROR_HTML_TAG_ERROR, (UBYTE*)"ColumnGroup: <COLGROUP> tag found when not expected.");
            fIgnoreTable = TRUE;
            fpCurrentTable->State = IGNORE;
        }
    }
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : FinishColumnGroup
 *  Description   : This function is called when a /COLGROUP tag is see
 *
 *  Parameters    : None
 *  Returns       : STATUS - success status
 *
 ******************************************************************************/
STATUS FinishColumnGroup( void )
{
    if (fbColAddedToGroup == FALSE && fbColGroupActive == TRUE)
    {
        WIDTH_SPECIFICATION width_spec;

        /* We need to add one column for this colgroup */
        if (fColGroupValues.Flags == CELL_FLG_PROPORTIONAL)
        {
            width_spec = WS_PROPORTIONAL;
        } else if (fColGroupValues.Flags == CELL_FLG_PERCENTAGE) {
            width_spec = WS_PERCENTAGE;
        } else {
            width_spec = WS_ABSOLUTE;
        }

        CreateColumns(fpCurrentTable, fColGroupValues.Width, width_spec, (UBYTE)1, fColGroupValues.Align, TRUE);
    }
    fbColGroupActive = FALSE;
    fColGroupValues.Flags = 0;
    fColGroupValues.Width = 0;
    fColGroupValues.Align = HA_UNDEFINED;
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : Column
 *  Description   : This function is called when a COL tag is seen
 *
 *  Parameters    : width        - Default cell width for this columnn group
 *                  width_spec   - What width represents
 *                                 absolute/percentage/proportional
 *                  span         - Number of cells that have the default width
 *                  align        - Default column alignment
 *                                 0 set to FT_NONE, if undefined and border !0
 *                                 set to FT_ALL
 *  Returns       : STATUS - success status
 *
 ******************************************************************************/
STATUS Column(	USHORT width,
				WIDTH_SPECIFICATION width_spec,
				USHORT span,
				HORIZONTAL_ALIGNMENT align )
{
    if (fIgnoreTable==FALSE)
    {
        /* Make sure the table is in the correct state. (for AUTOLAYOUT we call CreateColumns() directly) */
        if ((fpCurrentTable != NULL) &&
            (fpCurrentTable->State==START || fpCurrentTable->State==COLUMNS ||
                fpCurrentTable->State==CAPTION_AUTOLAYOUT || fpCurrentTable->State==CAPTION_PROGRESSIVE))
        {
            if (fbColGroupActive==TRUE)
            {
                fbColAddedToGroup = TRUE;
                if (fColGroupValues.Width!=0)
                {
                    width = fColGroupValues.Width;
                    if (fColGroupValues.Flags == CELL_FLG_PROPORTIONAL)
                    {
                        width_spec = WS_PROPORTIONAL;
                    } else if (fColGroupValues.Flags == CELL_FLG_PERCENTAGE) {
                        width_spec = WS_PERCENTAGE;
                    } else {
                        width_spec = WS_ABSOLUTE;
                    }
                }

                if (fColGroupValues.Align != HA_UNDEFINED)
                {
                    align = fColGroupValues.Align;
                }
            }

            CreateColumns(fpCurrentTable, width, width_spec, span, align, FALSE);

            fpCurrentTable->State = COLUMNS;
        } else {
            Browser_ReportError(ERROR_HTML_TAG_ERROR, (UBYTE*)"Column: <COL> tag found when not expected.");
            fIgnoreTable = TRUE;
            fpCurrentTable->State = IGNORE;
        }
    }
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : TableCaption
 *  Description   : This function is call when we have a CAPTION tag
 *
 *  Parameters    : position - place to put the caption
 *  Returns       : STATUS - success status
 *
 ******************************************************************************/
STATUS TableCaption( FRAME *frame, CAPTION_POSITION position )
{
    UBYTE *write_ptr;
    UBYTE c;

    if ( fpCurrentTable!=NULL && fIgnoreTable==FALSE)
    {
        /*
        ** Allocate the memory for the caption text and then copy it out of the frame, charachter at a time.
        */
        fpCurrentTable->Caption = BROWSER_malloc( MAX_CAPTION_LENGTH + 1 );
        if (fpCurrentTable->Caption != NULL )
        {
            fpCurrentTable->CaptionPos = position;

			GetCharacter(frame, &c); /* Skip '>' */

            write_ptr = fpCurrentTable->Caption;

            for( ;; )
            {
				GetCharacter(frame, &c);

                if ( c == '<' )
                    break;
                else if ( (write_ptr - fpCurrentTable->Caption) < MAX_CAPTION_LENGTH + 1)
                {
                    *write_ptr = c;
                    write_ptr++;
                }
            }

            ReturnCharacter( frame, c );
            *(write_ptr) = '\0';
#ifdef REPORT_WARNINGS
            Browser_ReportWarning("Captions are not currently supported for tables.\n");
#endif
        }
        else
        {
            Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TableCaption: current_table->caption");
            fIgnoreTable = TRUE;
            fpCurrentTable->State = IGNORE;
        }
    }

    return OK;
}


/*******************************************************************************
 *
 *  Function Name : BodyGroup
 *  Description   : This function is call when we have a TBODY tag
 *
 *  Parameters    : None
 *  Returns       : STATUS - success status
 *
 ******************************************************************************/
STATUS BodyGroup( void )
{
    /*
    ** Used to mark a horizontal line in the table when the rule type is groups.
    */
    fpCurrentTable->BodyGroup = TRUE;
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : EndBodyGroup
 *  Description   : This function is call when we have a /TBODY tag
 *
 *  Parameters    : None
 *  Returns       : STATUS - success status
 *
 ******************************************************************************/
STATUS EndBodyGroup( void )
{
    fpCurrentTable->BodyGroup = TRUE;

    return OK;
}


/*******************************************************************************
 *
 *  Function Name : TableRow
 *  Description   : This function is called when a TR tag is seen
 *
 *  Parameters    : align - Default row alignment
 *                          0 set to FT_NONE, if undefined and border !0
 *                          set to FT_ALL
 *  Returns       : STATUS - success status
 *
 ******************************************************************************/
STATUS TableRow( HORIZONTAL_ALIGNMENT align )
{
    STATUS status = OK;
    int i=0;
    int HighestRowSpanRemainder = 0;
    USHORT CurrentYPos=(USHORT)0;

    if (fIgnoreTable==FALSE)
    {
        /* Make sure the table is in the correct state. */
        if (fpCurrentTable != NULL && fpCurrentTable != &fTopTable)
        {
            /* if we are starting a new row, make sure that we have finished the last one. */
            EndCell();

            if(fpCurrentTable->State==START || fpCurrentTable->State==COLUMNS ||
                    fpCurrentTable->State==CAPTION_AUTOLAYOUT || fpCurrentTable->State==CAPTION_PROGRESSIVE)
            {
                /*
                ** We need to make sure we are ready to start the table body and work out whether this is a
                ** PROGRESSIVE table or an AUTOLAYOUT table...
                */
                status = (StartTableBody() == TRUE ? OK : ERROR);
            }
            else if (fpCurrentTable->State==BODY_AUTOLAYOUT_NO_COLS || fpCurrentTable->State==BODY_AUTOLAYOUT)
            {
                CalculateColumnWidths(fpCurrentTable);
            }

            /* Find any rowspans that expire on this row and ensure that the row is high enough. */
            for (i=0; i<fpCurrentTable->NumRowSpans; ++i)
            {
                if (fpCurrentTable->RowSpans[i].RemainingRows==1)
                {
                    fpCurrentTable->RowSpans[i].RemainingRows = 0;
                    if (fpCurrentTable->RowSpans[i].RemainingHeight > HighestRowSpanRemainder)
                    {
                        HighestRowSpanRemainder = fpCurrentTable->RowSpans[i].RemainingHeight;
                    }
                    fpCurrentTable->RowSpans[i].RemainingHeight = 0;
                }
            }

            if (HighestRowSpanRemainder!=0)
            {
                IncreaseRowHeight(fpCurrentTable, (USHORT)HighestRowSpanRemainder, TRUE);
            }


            if (fpCurrentTable->Rows!=NULL)
            {   /* If there is a row already, move the rendering position on to the next row
                ** The Extra height (added to the current rendering position) is the height of the row less
                ** the top cellPadding (already taken into account with the current rendering position).
                */
                USHORT ExtraHeight =    fpCurrentTable->Rows[fpCurrentTable->CurrentRowIndex].StartPosY +
                                        fpCurrentTable->Rows[fpCurrentTable->CurrentRowIndex].Height +
                                        fpCurrentTable->CellSpacing;

                LAYOUT_GetCurrentRenderingPositions(NULL, &CurrentYPos);
                ExtraHeight -= CurrentYPos;

                if (ExtraHeight < HighestRowSpanRemainder)
                {
                    ExtraHeight = (USHORT)HighestRowSpanRemainder;
                }

                DoNewLine( (USHORT)(ExtraHeight - GetCurrentLineSpacing()) );
            }

            /* Modify the RowSpans to remove the height of this row. */
            for (i=0; i<fpCurrentTable->NumRowSpans; ++i)
            {
                if (fpCurrentTable->RowSpans[i].RemainingRows>0)
                {
                    fpCurrentTable->RowSpans[i].RemainingRows--;
                    if (fpCurrentTable->RowSpans[i].RemainingHeight >
                            fpCurrentTable->Rows[fpCurrentTable->CurrentRowIndex].Height + fpCurrentTable->CellSpacing)
                    {
                        fpCurrentTable->RowSpans[i].RemainingHeight -=
                            (fpCurrentTable->Rows[fpCurrentTable->CurrentRowIndex].Height + fpCurrentTable->CellSpacing);
                    } else {
                        fpCurrentTable->RowSpans[i].RemainingHeight = 0;
                    }
                }
            }

            CreateRow(fpCurrentTable, align);

            /* As we are starting a new row, reset the CurrentColIndex, the row index is set in CreateRow() */
            fpCurrentTable->CurrentColIndex = 0;
        } else {
#ifdef REPORT_WARNINGS
            Browser_ReportWarning("<TR> or <TBODY> tag found outside a <TABLE> tag - ignoring contents.\n");
#endif
            fIgnoreTable = TRUE;
            fpCurrentTable->State = IGNORE;
        }
    }

    return status;
}

/*******************************************************************************
 *  Function Name : CellData
 *  Description   : This function is called when a TD(or TH) tag is seen
 *
 *  Parameters    : align   - Default row alignment
 *                            0 set to FT_NONE, if undefined and border !0
 *                            set to FT_ALL
 *                  rowspan - number of cells this cell spans horizontally
 *                  colspan - number of cells this cell spans vertically
 *                  header  - set if this is a header cell
 *					width	- the width of this cell
 *					width_spec-  how the width is specified.
 *  Returns       : STATUS - success status
 ******************************************************************************/
STATUS CellData(	HORIZONTAL_ALIGNMENT align,
					USHORT rowspan,
					USHORT colspan,
					BOOLEAN header,
					ULONG bg_colour,
					USHORT width,
					WIDTH_SPECIFICATION width_spec,
					USHORT height,
                    WIDTH_SPECIFICATION height_spec)
{
    /*
    ** Make sure the last cell is finished off.
    ** Check that we have enough columns.
    ** Create the cell.
    ** Draw the background rectangle for PROGRESSIVE cells.
    */
    if (fpCurrentTable && fIgnoreTable==FALSE &&
        ((fpCurrentTable->State == BODY_PROGRESSIVE) ||
         (fpCurrentTable->State == BODY_AUTOLAYOUT) ||
         (fpCurrentTable->State == BODY_AUTOLAYOUT_NO_COLS) ||
         StartTableBody()
        ))
    {
        EndCell();

        if (rowspan == 0)
        {
            rowspan = 1;
        }

        if (colspan == 0)
        {
            colspan = 1;
        }

        if (fpCurrentTable->NumColumns < NextColumnIndex() + colspan)
        {
            /* There are not enough columns, so we can try to create another before creating the cell */
            /* We need to divide the width by the number of columns, otherwise we will end up with
            ** 'ColSpan' columns, each 'width' wide!
            */
            if (fpCurrentTable->State==BODY_PROGRESSIVE && fpCurrentTable->CurrentRowIndex>0)
            {
                /* We cannot create extra columns after the first row - tables have fixed numbers of columns */
#ifdef REPORT_WARNINGS
                Browser_ReportWarning("Cannot create extra column (too many cells in one row?) - page %s.", fpCurrentFrame->szSrc);
#endif
                fIgnoreTable = TRUE;
            } else {
                CreateColumns(fpCurrentTable, width, width_spec, (USHORT)1, HA_UNDEFINED, FALSE);
                /* If we are spanning columns, assign the complete width to the first column and
                ** create the following columns with a width of 0.
                */
                if (colspan>1)
                {
                    CreateColumns(fpCurrentTable, (USHORT)0, WS_ABSOLUTE, (USHORT)(colspan-1), HA_UNDEFINED, FALSE);
                }
            }
        }

        /* Creating the cell also increments the CurrentColIndex field to the correct column index
        ** and sets the alignment correctly. */
        CreateCell(fpCurrentTable, align, rowspan, colspan, header, bg_colour, width, width_spec, height, height_spec);

        if (fpCurrentTable->State == BODY_PROGRESSIVE && height != 0)
        {
            /* Try to draw the background colour for this cell before we add the objects to it */
            USHORT x1, x2, y1, y2;

            LAYOUT_GetCurrentRenderingPositions(&x1, &y1);
            x1 -= fpCurrentTable->CellPadding;
            y1 -= fpCurrentTable->CellPadding;
            x2 = x1 + fpCurrentTable->ColumnDefaults[fpCurrentTable->CurrentColIndex].Width;
            y2 = y1 + height;

            /* Check to see if there is space to draw this in this frame */
            if (y2 <= (fpCurrentFrame->rect.height + fpCurrentFrame->rect.y_start) )
            {
                BOOLEAN bRedrawHourglass=FALSE;
                IncreaseRowHeight(fpCurrentTable, height, FALSE);

                if (APPMGRIsHourGlassVisible())
                {
                    if (APPMGRHideHourGlassArea(x1, y1, (USHORT)(x2-x1), (USHORT)(y2-y1))==OK)
	                {
		                bRedrawHourglass=TRUE;
	                }
                }
                APIDrawRectangleTrueColour(tarea,  x1, x2, y1, y2, bg_colour);
                if (bRedrawHourglass)
                {
	                Browser_ShowHourGlass(TRUE);
                }
            }
            else
            {
                fpCurrentTable->State = OUT_OF_SPACE;
            }
        }
    }
    return OK;
}

/*******************************************************************************
 *  Function Name : CleanUpTables
 *  Description   : This function is called when the frame unloads to make sure
 *                  that all allocated memory is discarded.  This will be in the
 *                  case of something having stopped the HTML renderer.  DeleteObjects()
 *                  takes care of the OSD objects that we created.
 *
 *  Parameters    : None
 *  Returns       : Nothing
 ******************************************************************************/
void CleanUpTables( void )
{
    /* This is only called from InitLayout or AbortPage, so clean the top table  and sub tables. */
    fIgnoreTable = FALSE;
    CleanTable(&fTopTable);

    fpCurrentTable = &fTopTable;
}


/*****************************************************************************
******************************* Static Functions *****************************
*****************************************************************************/

/*****************************************************************************
*
* Function Name :   InitialiseTable
* Description   :   Clear the fields of the table structure ready for a new table.
*
*
* Parameters    :
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
static void InitialiseTable(TABLE *pTable)
{
    if (fpCurrentFrame != NULL)
    {
        /* Set all to NULL/0 and then set the relevant ones to sensible values! */
        memset(pTable, 0, sizeof(TABLE));

        pTable->align = HA_UNDEFINED;
	    pTable->StartOfLine = TRUE;
        pTable->BorderType = BT_VOID;
	    pTable->RuleType = RT_NONE;
	    pTable->Table_x = fpCurrentFrame->rect.x_start;
	    pTable->Table_y = fpCurrentFrame->rect.y_start;
	    pTable->TableWidth = fpCurrentFrame->rect.width;
	    pTable->State = START;
	    pTable->CaptionPos = CP_UNDEFINED;
        pTable->BgColour = fpCurrentFrame->bg_colour;
        pTable->BodyGroup = FALSE;

        FinishColumnGroup();
    }
}

/*******************************************************************************
 *
 *  Function Name : GetCurrentMargin
 *  Description   : This function is called get the current margins.  It also
 *                  discards any margin structures that are obsolete
 *
 *  Parameters    : y     - y position to get margins for.
 *                          Must be >= current_table->y_position
 *                  left  - pointer to place to store left margin size
 *                  right - pointer to place to store right margin size
 *  Returns       : BOOLEAN - TRUE = ok
 *
 ******************************************************************************/
BOOLEAN GetCurrentMargin( USHORT y, USHORT *left, USHORT *right )
{
    return GetMargin(fpCurrentTable, y, left, right);
}


/*******************************************************************************
 *
 *  Function Name : GetMargin
 *  Description   : This function is called get the current margins.  It also
 *                  discards any margin structures that are obsolete
 *
 *  Parameters    : y     - y position to get margins for.
 *                          Must be >= current_table->y_position
 *                  left  - pointer to place to store left margin size
 *                  right - pointer to place to store right margin size
 *  Returns       : BOOLEAN - TRUE = ok
 *
 ******************************************************************************/
static BOOLEAN GetMargin( TABLE *pTable, USHORT y, USHORT *left, USHORT *right )
{
   MARGIN **current;
   BOOLEAN ok = FALSE;

   /* Must be within a table cell */
   if (pTable != NULL && pTable->pCurrentCell != NULL
       && fIgnoreTable==FALSE)
   {
      if (left != NULL)  (*left) = 0;
      if (right != NULL) (*right) = 0;

      current = &(pTable->pCurrentCell->Margins);

      while ( (*current) != NULL )
      {
         if ( (*current)->end < y )
         {
            current = &((*current)->next);
         }
         else
         {  /* for each margin that has an effect in the area of interest, store the largest margin */
            if ( (*current)->start <= y &&
                 (*current)->end   >= y   )
            {
               if ( (*current)->left == FALSE )
               {
                  if (right != NULL && (*right) < (*current)->size )
                  {
                     (*right) = (*current)->size;
                  }
               }
               else
               {
                  if (left != NULL && (*left) < (*current)->size )
                     (*left) = (*current)->size;
               }
            }
            current = &(*current)->next;
         }
      }
      ok = TRUE;
   }

   return ok;
}


/*******************************************************************************
 *
 *  Function Name : CreateCell
 *  Description   : This function allocates memory for a new cell. DeleteObjects()
 *                  frees that memory.  We also initialse the cell to default values.
 *
 *  Parameters    : pTable  - pointer to the table to add the cell to.
 *  Returns       : BOOLEAN - TRUE = ok
 *
 ******************************************************************************/
static void CreateCell( TABLE *pTable,
                        HORIZONTAL_ALIGNMENT align,
                        USHORT rowspan,
				        USHORT colspan,
				        BOOLEAN header,
				        ULONG bg_colour,
				        USHORT width,
				        WIDTH_SPECIFICATION width_spec,
				        USHORT height,
                        WIDTH_SPECIFICATION height_spec)
{
    CELL_DATA *pNewCell = NULL;
    USHORT CellWidth = 0;
    UBYTE i=0;

    if (fIgnoreTable==FALSE)
    {
        if ((pTable != NULL) && (pTable->Rows != NULL))
        {
            /* Must have a row before we can add a cell! */
            if (pTable->Rows[pTable->CurrentRowIndex].Cells != NULL)
            {
                /* This row already has cells, find out where this one should go. */
                pTable->Rows[pTable->CurrentRowIndex].Cells =
                    BROWSER_realloc( pTable->Rows[pTable->CurrentRowIndex].Cells,
                                     (++(pTable->Rows[pTable->CurrentRowIndex].NumCells)) * sizeof(CELL_DATA));
                if (pTable->Rows[pTable->CurrentRowIndex].Cells != NULL)
                {
                    pNewCell = &(pTable->Rows[pTable->CurrentRowIndex].Cells[pTable->Rows[pTable->CurrentRowIndex].NumCells-1]);
                    pTable->CurrentColIndex++;
                    AdjustColIndex();
                }
            } else {
                /* First cell on this row */
                pTable->Rows[pTable->CurrentRowIndex].Cells = BROWSER_malloc(sizeof(CELL_DATA));
               pNewCell = pTable->Rows[pTable->CurrentRowIndex].Cells;
                pTable->Rows[pTable->CurrentRowIndex].NumCells = 1;
                pTable->CurrentColIndex=0;
                AdjustColIndex();
            }

            pTable->pCurrentCell = pNewCell;

            if (pNewCell == NULL)
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"CreateCell: newCell");
                pTable->Rows[pTable->CurrentRowIndex].NumCells = 0;
                fIgnoreTable=TRUE;
                pTable->State = IGNORE;
            } else {

                /*
                ** We have created a new cell and it has been added to the table, so lets
                ** initialise the cell.
                */
                pNewCell->StartRow = pTable->CurrentRowIndex;
                pNewCell->StartCol = pTable->CurrentColIndex;
                pNewCell->BgColour = bg_colour;
                pNewCell->Margins = NULL;
                pNewCell->pCellContents = NULL;
                pNewCell->NumObjects = 0;
                pNewCell->ColSpan = colspan;
                pNewCell->RowSpan = rowspan;
                pNewCell->FormTag = GetCurrentForm();   /* CQ5444 - initialise the form tag */

                if (rowspan > 1)
                {   /* We have a rowspan, so allocate the memory and fill in the structure. */
                    if (pTable->RowSpans != NULL)
                    {
                        pTable->RowSpans = BROWSER_realloc(pTable->RowSpans,
                                                      ++(pTable->NumRowSpans)*sizeof(ROW_SPAN));
                    } else {
                        pTable->RowSpans = BROWSER_malloc(sizeof(ROW_SPAN));
                        pTable->NumRowSpans = 1;
                    }

                    if (pTable->RowSpans != NULL)
                    {
                        pTable->RowSpans[pTable->NumRowSpans-1].pCell = pNewCell;
                        pTable->RowSpans[pTable->NumRowSpans-1].RemainingRows = rowspan;
                        pTable->RowSpans[pTable->NumRowSpans-1].RemainingHeight = height;
                    } else {
                        Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"CreateCell: RowSpan");
                        fIgnoreTable=TRUE;
                        pTable->State = IGNORE;
                    }

                }

                /* Store the specified width. */
                if (width_spec == WS_PERCENTAGE)
                {
                    /* Only Percentage or pixel values are allowed (passed from htmltag.c) */
                    width = (USHORT)((width * pTable->TableWidth)/100);
                }

                /* If we have a cell of a specified width that doesn't span any columns then */
                /* this should be taken as a definate width for this column.                 */
                if (width != 0 && colspan == 1)
                {
                    pTable->ColumnDefaults[pTable->CurrentColIndex].Flags |= CELL_FLG_DONT_EXPAND;
                }

                if (width!=0 && pTable->ColumnDefaults[pTable->CurrentColIndex].Width >= width)
                {
                    /*
                    ** We have a cell with a specified width, so adjust autolayout
                    ** tables to make sure that the info is recorded.
                    */
                    if (pTable->State == BODY_AUTOLAYOUT)
                    {
                        int j=pTable->CurrentColIndex;
                        colspan += pTable->CurrentColIndex;

                        for (; (j<colspan) && ((j+1)<pTable->NumColumns); ++j)
                        {
                            if (pTable->ColumnDefaults[j+1].Width != 0)
                            {
                                break;
                            }
                        }

                        if (j==colspan)
                        {
                            /* The current column_default width was set with a col_span, so adjust accordingly. */
                            pTable->ColumnDefaults[j].Width +=
                                pTable->ColumnDefaults[pTable->CurrentColIndex].Width - width;
                            pTable->ColumnDefaults[pTable->CurrentColIndex].Width = width;
                        }
                        colspan -= pTable->CurrentColIndex;
                    }
                }

                if (height_spec == WS_PERCENTAGE)
                {
                    /* Only Percentage or pixel values are allowed (passed from htmltag.c) */
                    height = (USHORT)((height * fpCurrentFrame->rect.height)/100);
                }

                IncreaseRowHeight(pTable, height, FALSE);
                /* Work out the correct alignment option to use in order of precedence */
                /* The Alignment order of precedence is element_within_a_cell->cell->column->row->table->default */
                if ( align != HA_UNDEFINED )
                {
                    pNewCell->Align = align;
                }
                else if (pTable->ColumnDefaults[pTable->CurrentColIndex].Align != HA_UNDEFINED )
                {
                    pNewCell->Align = pTable->ColumnDefaults[pTable->CurrentColIndex].Align;
                }
                else if ( pTable->Rows[pTable->CurrentRowIndex].Align != HA_UNDEFINED )
                {
                    pNewCell->Align = pTable->Rows[pTable->CurrentRowIndex].Align;
                }
                else if ( header == FALSE )
                {
                    pNewCell->Align = GetCurrentAlignment();
                }
                else
                {
                    pNewCell->Align = HA_CENTER;
                }

                /* We need to add the details of this cell to the column and row */
                /* Work out the width of this cell (including the spans) and check that it fits!! */
                for (i=0; i<pNewCell->ColSpan; ++i)
	            {
		            CellWidth += pTable->ColumnDefaults[pNewCell->StartCol + i].Width;
	            }

                if (CellWidth < width+(2*pTable->CellPadding))
                {
                    IncreaseColumnWidth(pTable, width);
                }

                /* Remove the width of this cell (plus and CellSpacings that it spans) from the remaining row width */
                pTable->Rows[pTable->CurrentRowIndex].RemainingWidth -= (USHORT)(CellWidth + (colspan*pTable->CellSpacing));

                /* Reset the XRendering Position for the new cell and set the StartOfLine to be true! */
                LAYOUT_StartedNewCell((USHORT)(pTable->ColumnDefaults[pTable->CurrentColIndex].StartPosX + pTable->CellPadding),
                                        (USHORT)(pTable->Rows[pTable->CurrentRowIndex].StartPosY + pTable->CellPadding));

                pTable->StartOfLine = TRUE;
            }
        } else {
#ifdef REPORT_WARNINGS
            Browser_ReportWarning("Cell tag (<TD> or <TH>) found before <TBODY> or <TR> tag on Page %s.\n", fpCurrentFrame->szSrc);
#endif
            fIgnoreTable=TRUE;
        } /* pTable != NULL */
    } /* fIgnoreTable==FALSE */
}



/*******************************************************************************
 *
 *  Function Name : CreateColumns
 *  Description   : This function allocates memory for a new default cell. DeleteObjects()
 *                  frees that memory.
 *
 *  Parameters    : pTable  - pointer to the table to add the cell to.
 *  Returns       : BOOLEAN - TRUE = ok
 *
 ******************************************************************************/
static void CreateColumns(TABLE *pTable,
                         USHORT width,
                         WIDTH_SPECIFICATION width_spec,
                         USHORT span,
                         HORIZONTAL_ALIGNMENT align,
                         BOOLEAN group)
{
    UBYTE Flags = 0;
    USHORT i=0;
    USHORT usedWidth=0;

    if (fIgnoreTable==FALSE)
    {
        /*
        ** We can only create a column if we are before the body of a PROGRESSIVE table, or
        ** in the first row of an AUTOLAYOUT table.
        */
        if (pTable!=NULL && pTable->State!=BODY_PROGRESSIVE)
        {
            /*
            ** a span in this context means that there are <span> columns that have the
            ** same attributes
            */
            if (width == 0 && pTable->State!=BODY_AUTOLAYOUT && pTable->State!=BODY_AUTOLAYOUT_NO_COLS)
            {   /* The width was not specified in the HTML tag, so it is PROPORTIONAL width 1 by default */
                width = 1;
                width_spec = WS_PROPORTIONAL;
            }

            if (width_spec == WS_PROPORTIONAL)
            {
                Flags = CELL_FLG_PROPORTIONAL;
            } else if (width_spec == WS_PERCENTAGE) {
                Flags = CELL_FLG_PERCENTAGE;
            } else {
                width += 2*fpCurrentTable->CellPadding;
                Flags = 0;
            }

            if (span == 0)
            {   /* if span is not specified, then its default is 1 */
                span = 1;
            }

            /* Calculate the width used by the columns so far and ensure that the table
            ** width is large enough to accomodate the extra column.  If not, create the
            ** column with as much space as possible - its width will be increased when
            ** the cell is created or objects are added.
            */
            usedWidth = pTable->CellSpacing;
            for (i=0; i<pTable->NumColumns; ++i)
            {
                usedWidth += pTable->ColumnDefaults[i].Width + pTable->CellSpacing;
            }

            if (usedWidth + width > pTable->TableWidth)
            {
                width = (USHORT)(pTable->TableWidth - usedWidth);
            }

            if (pTable->ColumnDefaults!=NULL)
            {
                /* This table already has a column. */
                pTable->ColumnDefaults =
                    BROWSER_realloc( pTable->ColumnDefaults,
                                     (pTable->NumColumns+span) * sizeof(COL_DEFAULT));
            } else {
                pTable->ColumnDefaults = BROWSER_malloc(span * sizeof(COL_DEFAULT));
            }

            if (pTable->ColumnDefaults!=NULL)
            {
                for (i = pTable->NumColumns; i < pTable->NumColumns + span; i++ )
                {
                    /* StartPosX will be assigned correctly when we have the data about all of the columns */
                    /* (at the end of the first row (for AUTOLAYOUT), or the start of the first row for PROGRESSIVE */
                    pTable->ColumnDefaults[i].StartPosX = (i==0 ? pTable->Table_x + pTable->CellSpacing
                                                                : pTable->ColumnDefaults[i-1].StartPosX + pTable->ColumnDefaults[i-1].Width + pTable->CellSpacing);
                    pTable->ColumnDefaults[i].Width = width;
                    pTable->ColumnDefaults[i].Align = align;
                    pTable->ColumnDefaults[i].Flags = Flags;
                }

                if (group == TRUE)
                {   /* Mark the first and last of these as a group */
                    pTable->ColumnDefaults[pTable->NumColumns].Flags |= CELL_FLG_GROUP_START;
/*    TODO?                pTable->ColumnDefaults[i-1].Flags |= CELL_FLG_GROUP_END;*/
                }

                pTable->NumColumns+=(UBYTE)span;

            } else {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"CreateColumns: ColumnDefaults");
                fIgnoreTable=TRUE;
                pTable->State = IGNORE;
            }
        } else {/* pTable != NULL */
            /* This is because we have probably found too many cells in one row (either after the body of
            ** a progressive table, or after the first row of an AUTOLAYOUT table).
            */
#ifdef REPORT_WARNINGS
            Browser_ReportWarning("Cannot create extra column (too many cells in one row?) - page %s.", fpCurrentFrame->szSrc);
#endif
            fIgnoreTable = TRUE;
        }
    } /* fIgnoreTable==FALSE */
}


/*******************************************************************************
 *  Function Name : CreateRow
 *  Description   : This function allocates memory for a new default row. DeleteObjects()
 *                  frees that memory.
 *
 *  Parameters    : pTable  - pointer to the table to add the row to.
 *                  align   - default alignment for the row.
 *  Returns       : BOOLEAN - TRUE = ok
 ******************************************************************************/
static void CreateRow(TABLE *pTable, HORIZONTAL_ALIGNMENT align)
{
    /*
    ** We can only create a row if we are in the body of a table
    */
    if (pTable!=NULL && fIgnoreTable==FALSE &&
        (pTable->State!=START || pTable->State!=COLUMNS) )
    {
        if (pTable->Rows != NULL)
        {
            /* This table already has at least 1 row. */
            pTable->Rows =
                BROWSER_realloc( pTable->Rows, (pTable->NumRows+1) * sizeof(TABLE_ROW));
            pTable->CurrentRowIndex++;
        } else {
            pTable->Rows = BROWSER_malloc(sizeof(TABLE_ROW));
            pTable->CurrentRowIndex = 0;
        }

        if (pTable->Rows != NULL)
        {
            LAYOUT_GetCurrentRenderingPositions(NULL, &(pTable->Rows[pTable->NumRows].StartPosY));
            pTable->Rows[pTable->NumRows].Height = 0;
            pTable->Rows[pTable->NumRows].RemainingWidth = pTable->TableWidth - pTable->CellSpacing;
            pTable->Rows[pTable->NumRows].NumCells = 0;
            pTable->Rows[pTable->NumRows].Align = align;
            pTable->Rows[pTable->NumRows].Cells = NULL;
            SetCurrentLineSpacing(0);

            if (fpCurrentTable->BodyGroup == TRUE)
            {
                pTable->Rows[pTable->NumRows].Flags = ROW_FLG_GROUP_START;
                fpCurrentTable->BodyGroup = FALSE;
            } else {
                pTable->Rows[pTable->NumRows].Flags = (UBYTE)0;
            }

            pTable->NumRows++;
        } else {
            Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"CreateRow: Rows");
            fIgnoreTable = TRUE;
            pTable->State = IGNORE;
        }
    }
}


/*******************************************************************************
 *  Function Name : CalculateColumnWidths
 *  Description   : This function calculates the widths of each column.
 *
 *  Parameters    : pTable  - pointer to the table.
 *  Returns       : BOOLEAN - TRUE = ok
 ******************************************************************************/
static BOOLEAN CalculateColumnWidths(TABLE *pTable)
{
    BOOLEAN Succeeded = FALSE;
    UBYTE i;
    USHORT TotalCellWidth=0;
    SHORT SpareWidth=0;
    USHORT NumProportions=0;
    USHORT UsableTableWidth=0;

    /*
    ** We go through each DefaultColumn definition and calculate the number of proportional columns,
    ** change the percentage widths to absolute widths and add up the total with (absolute + percentage)
    ** columns to enable us to resolve the proportional widths.
    */
    if (fIgnoreTable==FALSE)
    {
        UsableTableWidth = pTable->TableWidth - ((pTable->NumColumns+1)*pTable->CellSpacing);
        for (i=0; i<pTable->NumColumns; ++i)
        {
            if (pTable->ColumnDefaults[i].Flags & CELL_FLG_PERCENTAGE)
            {
                pTable->ColumnDefaults[i].Width = (USHORT)((pTable->ColumnDefaults[i].Width * UsableTableWidth) / 100);
                pTable->ColumnDefaults[i].Flags &= ~CELL_FLG_PERCENTAGE;

                TotalCellWidth += pTable->ColumnDefaults[i].Width;
            }
            else if (pTable->ColumnDefaults[i].Flags & CELL_FLG_PROPORTIONAL)
            {
                NumProportions += pTable->ColumnDefaults[i].Width;
            }
            else
            {
                TotalCellWidth += pTable->ColumnDefaults[i].Width;
            }
        }

        SpareWidth = (SHORT)(pTable->TableWidth - TotalCellWidth - ((pTable->NumColumns+1)*pTable->CellSpacing));

        /* Resolve the Proportional widths */
        if ((NumProportions > 0) && (SpareWidth > 0))
        {
            for (i=0; i<pTable->NumColumns; ++i)
            {
                if (pTable->ColumnDefaults[i].Flags & CELL_FLG_PROPORTIONAL)
                {
                    pTable->ColumnDefaults[i].Width = (USHORT)((pTable->ColumnDefaults[i].Width * SpareWidth) / NumProportions);
                    pTable->ColumnDefaults[i].Flags &= ~CELL_FLG_PROPORTIONAL;

                    TotalCellWidth += pTable->ColumnDefaults[i].Width;
                }
            }
            SpareWidth = (SHORT)(pTable->TableWidth - TotalCellWidth - ((pTable->NumColumns+1)*pTable->CellSpacing));
        }
        /* CQ2506 */
        else if (NumProportions==0 && pTable->SpecifiedTableWidth==0 &&
            pTable->State!=BODY_PROGRESSIVE && pTable->State!=BODY_AUTOLAYOUT && pTable->State!=BODY_AUTOLAYOUT_NO_COLS)
        {
            /* If there are no proportional widths then we can set the specified table width */
            pTable->SpecifiedTableWidth = (USHORT)(TotalCellWidth + ((pTable->NumColumns+1)*pTable->CellSpacing));
            pTable->TableWidth = pTable->SpecifiedTableWidth;
            SpareWidth=0;
        }

        if (SpareWidth < 0)
        {
            /* Warn the user and try to decrease the width of the last column */
            if (-1*SpareWidth < pTable->ColumnDefaults[pTable->NumColumns-1].Width)
            {
                pTable->ColumnDefaults[pTable->NumColumns-1].Width -= (USHORT)(-1*SpareWidth);
                SpareWidth = 0;
#ifdef REPORT_WARNINGS
                Browser_ReportWarning("Decreasing width of last column to fit table! (Page %s).\n", fpCurrentFrame->szSrc);
#endif
            } else {
#ifdef REPORT_WARNINGS
                Browser_ReportWarning("Columns are too wide to fit in the table.  Ignoring table on page %s.\n", fpCurrentFrame->szSrc);
#endif
                fIgnoreTable = TRUE;
                pTable->State = IGNORE;
            }
        }

        /* Make sure that the ColumnDefaults values are correct! */
        if (SpareWidth >= 0)
        {
            /* CQ12606 WG : Check whether any column defaults exist before we try accessing
               them.  If the table contains no cells then no column defaults will be setup. */
            if (pTable->ColumnDefaults != NULL)
            {
                pTable->ColumnDefaults[0].StartPosX = pTable->Table_x + pTable->CellSpacing;

                for (i=1; i<pTable->NumColumns; ++i)
                {
                    pTable->ColumnDefaults[i].StartPosX = pTable->ColumnDefaults[i-1].StartPosX +
                                                            pTable->ColumnDefaults[i-1].Width +
                                                            pTable->CellSpacing;
                }

                if (SpareWidth > 0 && pTable->State!=BODY_AUTOLAYOUT && pTable->State!=BODY_AUTOLAYOUT_NO_COLS)
                {
                    /* For progressive tables, make sure that the full table width is used by
                    ** the columns.
                    */
                    pTable->ColumnDefaults[i-1].Width += (USHORT)SpareWidth;
                }

                if (pTable->State==BODY_AUTOLAYOUT_NO_COLS)
                {
                    pTable->State = BODY_AUTOLAYOUT;
                }

                if (pTable->Rows && pTable->pCurrentCell)
                {
                    pTable->Rows[pTable->pCurrentCell->StartRow].RemainingWidth =
                              (USHORT)(pTable->TableWidth -
                                        (pTable->ColumnDefaults[pTable->pCurrentCell->StartCol].StartPosX +
                                         pTable->ColumnDefaults[pTable->pCurrentCell->StartCol].Width -
                                         pTable->Table_x));
                }
                Succeeded = TRUE;
            }
        }
    }/* fIngnoreTable == FALSE */


    return Succeeded;
}



/*******************************************************************************
 *  Function Name : IncreaseColumnWidth
 *  Description   : This function increases the width of the current column.  This is only
 *                  possible for AUTOLAYOUT type tables.
 *
 *  Parameters    : pTable  - pointer to the table to add the row to.
 *                  width   - The width of the object that needs to fit into this cell.
 *  Returns       : BOOLEAN - TRUE = ok
 ******************************************************************************/
BOOLEAN IncreaseCurrentColumnWidth(USHORT NewObjWidth)
{
    return IncreaseColumnWidth(fpCurrentTable, NewObjWidth);
}

/*******************************************************************************
 *  Function Name : IncreaseColumnWidth
 *  Description   : This function increases the width of the current column.  This is only
 *                  possible for AUTOLAYOUT type tables.
 *
 *  Parameters    : pTable  - pointer to the table to add the row to.
 *                  width   - The width of the object that needs to fit into this cell.
 *  Returns       : BOOLEAN - TRUE = ok
 ******************************************************************************/
static BOOLEAN IncreaseColumnWidth(TABLE *pTable, USHORT NewObjWidth)
{
    BOOLEAN Succeeded = FALSE;
	UBYTE i;
	USHORT CellWidth = 0;
    USHORT ExtraWidth = 0;
    USHORT ObjectWidth = 0;
	USHORT ObjHeight = 0;
	USHORT CurrentY;
	USHORT y=0;
	USHORT x=0;

	USHORT MinRemainingSpace = 0xFFFF;
    SCREEN_TAG *pScrTag = NULL;

    if ( (pTable != NULL) && (pTable->pCurrentCell!=NULL) && fIgnoreTable==FALSE &&
           (pTable->State==BODY_AUTOLAYOUT || pTable->State==BODY_AUTOLAYOUT_NO_COLS) )
    {
        CellWidth = GetCellWidth(pTable, pTable->pCurrentCell) - (2*pTable->CellPadding);

		/* Need to take into account existing objects in this cell */
		LAYOUT_GetCurrentRenderingPositions(NULL, &CurrentY);

        /*
        ** Get the width of the existing objects in this line, not including objects
        ** in the cell that have been wrapped to the line below.
		** Images, tables, etc... can be ignored as they will have margins created for them.
        */
        for (	i=0, pScrTag=pTable->pCurrentCell->pCellContents;
				i<pTable->pCurrentCell->NumObjects && pScrTag!=NULL;
				++i, pScrTag=pScrTag->next)
        {
			if (pScrTag->type==TT_STRING ||
				pScrTag->type==TT_SPACER ||
				pScrTag->type==TT_TEXTAREA ||
				pScrTag->type==TT_MARQUEE)
			{
				/* Get the Height and position of the object.  'x' is used as garbage in these calls. */
				/* The return STATUS is being ignored.  It should only return an error for TT_TABLE type
				** objects and they will not pass through this code. */
				APIGetOSDObjectSize(pScrTag->tag, &ObjHeight, &x);
				APIGetOSDObjectPos(pScrTag->tag, &x, &y);

				/* If this object is in the same line as the current position then add the width */
				if (y<=CurrentY && y+ObjHeight>CurrentY )
				{
					ObjectWidth += pScrTag->width;
				}
			}
        }

        if (CellWidth < NewObjWidth + ObjectWidth)
        {
            /*
            ** We really do need to increase the width.
            ** Find the smallest RemainingWidth and check that we have enough space to increase the width.
            ** The positioning of the objects is completed before drawing them, so we just need to adjust
            ** the columns.
            */
            ExtraWidth = (NewObjWidth + ObjectWidth) - CellWidth;

            for (i=0; i<pTable->NumRows; ++i)
            {
                if (MinRemainingSpace > pTable->Rows[i].RemainingWidth)
                {
                    MinRemainingSpace = pTable->Rows[i].RemainingWidth;
                }
            }

            if (ExtraWidth > MinRemainingSpace)
            {
                if (CellWidth < NewObjWidth)
                {
                    /* Make sure we can fit the new object onto a new line */
                    ExtraWidth = NewObjWidth - CellWidth;
                } else {
                    ExtraWidth = 0;
                }
            }

            if (ExtraWidth <= MinRemainingSpace)
            {
                /*
                ** If there are already default column widths then distribute the extra width
                ** over the columns in the span, otherwise assign the full width to the first
                ** column and leave the following columns with 0 width.
                */
                pTable->Rows[pTable->CurrentRowIndex].RemainingWidth -= ExtraWidth;

                if (pTable->ColumnDefaults[pTable->CurrentColIndex].Width != 0)
                {
                    UBYTE NumColumnsToIncrement = (UBYTE)(ExtraWidth % pTable->pCurrentCell->ColSpan);

                    ExtraWidth /= pTable->pCurrentCell->ColSpan;
                    for (i=0; i<pTable->pCurrentCell->ColSpan; ++i)
                    {
                        pTable->ColumnDefaults[pTable->CurrentColIndex+i].Width += ExtraWidth;
                        if (i < NumColumnsToIncrement)
                        {
                            pTable->ColumnDefaults[pTable->CurrentColIndex+i].Width++;
                        }
                    }
                } else {
                        pTable->ColumnDefaults[pTable->CurrentColIndex].Width = ExtraWidth;
                }

                Succeeded = TRUE;
            } else {
                /*
                ** If this table is in a cell of a AUTOLAYOUT table, then it might be possible to
                ** increase the width of the parent column and hence the width of this table...
                */
                if (pTable->pPrevious->State == BODY_AUTOLAYOUT || pTable->pPrevious->State == BODY_AUTOLAYOUT_NO_COLS)
                {
                    if (IncreaseColumnWidth(pTable->pPrevious, (USHORT)(pTable->pPrevious->ColumnDefaults[pTable->pPrevious->pCurrentCell->StartCol].Width +
                                                               ExtraWidth - MinRemainingSpace))==TRUE)
                    {
                        UBYTE NumColumnsToIncrement = (UBYTE)(ExtraWidth % pTable->pCurrentCell->ColSpan);

                        pTable->TableWidth = GetCellWidth(pTable->pPrevious, pTable->pPrevious->pCurrentCell) - 2*pTable->pPrevious->CellPadding;
                        pTable->Rows[pTable->CurrentRowIndex].RemainingWidth =
                                  (USHORT)(pTable->TableWidth -
                                            (pTable->ColumnDefaults[pTable->CurrentColIndex].StartPosX +
                                             pTable->ColumnDefaults[pTable->CurrentColIndex].Width -
                                             pTable->Table_x));

                        if (pTable->Rows[pTable->CurrentRowIndex].RemainingWidth >= ExtraWidth)
                        {
                            pTable->Rows[pTable->CurrentRowIndex].RemainingWidth -= ExtraWidth;

                            ExtraWidth /= pTable->pCurrentCell->ColSpan;
                            for (i=0; i<pTable->pCurrentCell->ColSpan; ++i)
                            {
                                pTable->ColumnDefaults[pTable->CurrentColIndex+i].Width += ExtraWidth;
                                if (i < NumColumnsToIncrement)
                                {
                                    pTable->ColumnDefaults[pTable->CurrentColIndex+i].Width++;
                                }
                            }
                            Succeeded = TRUE;
                        }
                    } else {
#ifdef REPORT_WARNINGS
                        Browser_ReportWarning("Cannot fit objects into cell. (Page: %s, Column: %d, Row: %d)\n", fpCurrentFrame->szSrc, pTable->pPrevious->CurrentColIndex+1, pTable->pPrevious->CurrentRowIndex+1);
#endif
                    }
                } else {
#ifdef REPORT_WARNINGS
                    Browser_ReportWarning("Objects too big to fit into cell. (Page: %s, Column: %d, Row: %d)\n", fpCurrentFrame->szSrc, pTable->CurrentColIndex+1, pTable->CurrentRowIndex+1);
#endif
                }
            }
        } /* CellWidth < NewObjWidth */
    }

    return Succeeded;
}


/*******************************************************************************
 *  Function Name : GetCurrentCellWidth
 *  Description   : This function calculates the width of the current cell.
 *
 *  Parameters    : None
 *  Returns       : Nothing
 ******************************************************************************/
USHORT TABLE_GetCurrentCellUsableWidth(void)
{
    USHORT width = 0;

    if (fpCurrentTable!=NULL && fpCurrentTable->pCurrentCell!=NULL)
    {
        width = GetCellWidth(fpCurrentTable, fpCurrentTable->pCurrentCell);
    }

	/* Take the cell padding off the width of the column. */
	if (width > 2*fpCurrentTable->CellPadding)
	{
		width -= 2*fpCurrentTable->CellPadding;
	} else {
		width = 0;
	}

    return width;
}


/*******************************************************************************
 *  Function Name : TABLE_GetCurrentCellMaxWidth
 *  Description   : This function calculates the maximum width available for items
 *                  to be rendered into this cell.  For autolayout tables, GetCellWidth
 *                  returns the minimum cell width, so we need to add the smallest
 *                  remainingWidth from the rows that this cell spans.
 *
 *  Parameters    : None
 *  Returns       : Nothing
 ******************************************************************************/
USHORT  TABLE_GetCurrentCellMaxWidth(void)
{
    USHORT width = 0;
    USHORT minRemainingSpace=0xFFFF;
    UBYTE i=0;

    if (fpCurrentTable!=NULL && fpCurrentTable->pCurrentCell!=NULL)
    {
        width = GetCellWidth(fpCurrentTable, fpCurrentTable->pCurrentCell);
        width -= (2*fpCurrentTable->CellPadding);
    }

    if (fpCurrentTable->State==BODY_AUTOLAYOUT || fpCurrentTable->State==BODY_AUTOLAYOUT_NO_COLS)
    {
        for(i=0; i<fpCurrentTable->pCurrentCell->RowSpan; ++i)
        {
            if(i+fpCurrentTable->pCurrentCell->StartRow < fpCurrentTable->NumRows)
            {
                if (fpCurrentTable->Rows[i+fpCurrentTable->pCurrentCell->StartRow].RemainingWidth < minRemainingSpace)
                {
                    minRemainingSpace = fpCurrentTable->Rows[i+fpCurrentTable->pCurrentCell->StartRow].RemainingWidth;
                }
            }
        }

        if (fpCurrentTable->pCurrentCell->ColSpan!=1 ||
              (fpCurrentTable->ColumnDefaults[fpCurrentTable->pCurrentCell->StartCol].Flags&CELL_FLG_DONT_EXPAND)==0)
        {
            width += minRemainingSpace;
        }
    }

    return width;
}


/*******************************************************************************
 *  Function Name : GetCellWidth
 *  Description   : This function calculates the width of this cell (including any spans)
 *
 *  Parameters    : None
 *  Returns       : Nothing
 ******************************************************************************/
static USHORT GetCellWidth( TABLE *pTable, CELL_DATA *pCell )
{
	UBYTE i;
	USHORT CellWidth = 0;

    if (fIgnoreTable==FALSE)
    {
        if (pTable->State == CAPTION_PROGRESSIVE || pTable->State == CAPTION_AUTOLAYOUT)
        {
            CellWidth = pTable->TableWidth;
            /* There must be at least one cell, so reduce this by 2* cell spacing and padding */
            CellWidth -= 2*(fpCurrentTable->CellSpacing+fpCurrentTable->CellPadding);
        }
        else
        {
            for (i=0; i<pCell->ColSpan; ++i)
	        {
		        CellWidth += pTable->ColumnDefaults[pCell->StartCol+i].Width + pTable->CellSpacing;
	        }
        }
    }

    return (CellWidth>0 ? (CellWidth-pTable->CellSpacing) : 0);
}


/*******************************************************************************
 *  Function Name : DrawRow
 *  Description   : This function draws objects from the current cell.
 *
 *  Parameters    : None
 *  Returns       : Nothing
 ******************************************************************************/
static void DrawRow( TABLE_ROW *pRow )
{
    UBYTE i;

    if (fIgnoreTable==FALSE)
    {
        for( i=0; i<pRow->NumCells; ++i)
        {
            DrawCell( &(pRow->Cells[i]) );
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : DrawCurrentCell
 *  Description   : This function draws objects from the current cell.
 *
 *  Parameters    : None
 *  Returns       : Nothing
 *
 ******************************************************************************/
void DrawCurrentCell( void )
{
    if (fpCurrentTable != NULL)
    {
        DrawCell(fpCurrentTable->pCurrentCell);
    }
}

/*******************************************************************************
 *
 *  Function Name : DrawCell
 *  Description   : This function draws objects from the given cell.
 *
 *  Parameters    : None
 *  Returns       : Nothing
 *
 ******************************************************************************/
static void DrawCell( CELL_DATA *pCell )
{
    SCREEN_TAG *pScreenTag = NULL;
    USHORT ObjectsDrawn = 0;
    USHORT NumObjectsThisRow = 0;
    USHORT x=0;
    USHORT y=0;
    USHORT RowY;
    USHORT PreviousObjHeight=0;
    USHORT PreviousObjY=0xFFFF; /* Make sure that we start off by including an object! */

    USHORT LeftMargin=0;
    USHORT RightMargin=0;

    USHORT LeftSideOfCell=0;
    USHORT UsableCellWidth=0;

    USHORT LeftWidth=0;
    USHORT CenterWidth=0;
    USHORT RightWidth=0;

    USHORT LeftPos=0;
    USHORT CenterPos=0;
    USHORT RightPos=0;

    UBYTE i=0;
    USHORT j=0;

    STATUS status;
    FORM_TAG currentForm = NULL;
    BOOLEAN bRedrawHourglass=FALSE;

    /* Check that there is something to draw and we have a valid cell */
    if (pCell == NULL || fIgnoreTable==TRUE || pCell->pCellContents==NULL)
    {
        return;
    }

    if (APPMGRIsHourGlassVisible())
    {
        USHORT TotalHeight;
        USHORT RowIndex;
        TotalHeight = (USHORT)fpCurrentTable->CellSpacing; /* The spacing at the top of the table */
        /* Calculate the real table height and set the row height of the previous table. */
        for (RowIndex=0; RowIndex<fpCurrentTable->NumRows; ++RowIndex)
        {
            TotalHeight += fpCurrentTable->Rows[RowIndex].Height + fpCurrentTable->CellSpacing;
        }
        if (APPMGRHideHourGlassArea(fpCurrentTable->Table_x, fpCurrentTable->Table_y,
                                      fpCurrentTable->TableWidth, TotalHeight)==OK)
	    {
		    bRedrawHourglass=TRUE;
	    }
    }

    pScreenTag = pCell->pCellContents;
    /* Draw the background for the current cell */
    if (fpCurrentTable->BgColour != fpCurrentFrame->bg_colour || pCell->BgColour != fpCurrentFrame->bg_colour)
    {
        /* CQ 2693 - draw from the current rendering position for progressive tables and only draw
        **  the background for the height of this line (as every line is drawn separately).
        */
        if (fpCurrentTable->State == BODY_PROGRESSIVE || fpCurrentTable->State == TOP)
        {
            LAYOUT_GetCurrentRenderingPositions(NULL, &y);

            if (y==fpCurrentTable->Rows[pCell->StartRow].StartPosY+fpCurrentTable->CellPadding)
            {
                /* If we are on the first line of the cell, draw the complete background (i.e. CellHeight),
				** otherwise only draw the height of the new line.
                */
                y = fpCurrentTable->Rows[pCell->StartRow].StartPosY;
				APIDrawRectangleTrueColour(tarea,  (USHORT)fpCurrentTable->ColumnDefaults[pCell->StartCol].StartPosX,
										 (USHORT)(fpCurrentTable->ColumnDefaults[pCell->StartCol].StartPosX + GetCellWidth(fpCurrentTable, pCell)),
										 (USHORT)y,
										 (USHORT)(y + GetCellHeight(fpCurrentTable, pCell)),
										 pCell->BgColour);
            } else {
				APIDrawRectangleTrueColour(tarea,  (USHORT)fpCurrentTable->ColumnDefaults[pCell->StartCol].StartPosX,
										 (USHORT)(fpCurrentTable->ColumnDefaults[pCell->StartCol].StartPosX + GetCellWidth(fpCurrentTable, pCell)),
										 (USHORT)y,
										 (USHORT)(y + GetCurrentLineSpacing() + fpCurrentTable->CellPadding),
										 pCell->BgColour);
			}
        } else {
            APIDrawRectangleTrueColour(tarea,  (USHORT)fpCurrentTable->ColumnDefaults[pCell->StartCol].StartPosX,
                                     (USHORT)(fpCurrentTable->ColumnDefaults[pCell->StartCol].StartPosX + GetCellWidth(fpCurrentTable, pCell)),
                                     (USHORT)fpCurrentTable->Rows[pCell->StartRow].StartPosY,
                                     (USHORT)(fpCurrentTable->Rows[pCell->StartRow].StartPosY + GetCellHeight(fpCurrentTable, pCell)),
                                     pCell->BgColour);
        }
    }


    while (ObjectsDrawn != pCell->NumObjects && pScreenTag!=NULL)
    {
        /* get the Position of the first object, so that we know what vertical
        ** position we are drawing to, then get the margins for that position.
        */
        if (APIGetOSDObjectPos( pScreenTag->tag, &x, &y )!=OK)
		{
            if (pScreenTag->type == TT_TABLE)
            {
                y = fpCurrentTable->Rows[pCell->StartRow].StartPosY;
            } else {
#ifdef REPORT_WARNINGS
                Browser_ReportWarning("DrawCell() - invalid tag - ignoring cell contents.\n");
#endif
			    break;
            }
        }

        GetMargin( fpCurrentTable, y, &LeftMargin, &RightMargin );

        LeftSideOfCell = fpCurrentTable->ColumnDefaults[pCell->StartCol].StartPosX
            + fpCurrentTable->CellPadding
            + LeftMargin;

        UsableCellWidth = GetCellWidth(fpCurrentTable, pCell)
                            - (fpCurrentTable->CellPadding * 2)
                            - RightMargin
                            - LeftMargin;

        /* Initialse these for each 'line of objects' */
        LeftWidth=0;
        RightWidth=0;
        CenterWidth=0;
        PreviousObjY=0xFFFF;

        /*
        ** ---------Calculate the widths of the objects according to their alignment---------
        ** y<PrevY+PrevHieght because we only want the objects on ONE line, not including objects
        ** in the cell that have been wrapped to the line below.
        */
        for (i = 0, RowY = y;
             (y<PreviousObjY+PreviousObjHeight) && (ObjectsDrawn+i<pCell->NumObjects);
             ++i)
        {
            switch( pScreenTag->align )
            {
                case HA_CENTER:
                    CenterWidth += pScreenTag->width;
                    break;

                case HA_RIGHT:
                    RightWidth += pScreenTag->width;
                    break;

                case HA_LEFT:
                case HA_UNDEFINED:
                default:
                    LeftWidth += pScreenTag->width;
                    break;

                case HA_IGNORE:
                    break;
            }

            /* Get the Height of the object as well.  'x' is used as garbage in this call. */
            if (APIGetOSDObjectSize(pScreenTag->tag, &PreviousObjHeight, &x)!=OK)
            {
                /* For tables, set the Height to the Row height */
                PreviousObjHeight = fpCurrentTable->Rows[pCell->StartRow].Height;
            }
            PreviousObjY = y;

            pScreenTag = pScreenTag->next;
            if (pScreenTag!=NULL)
            {
                if (APIGetOSDObjectPos( pScreenTag->tag, &x, &y )!=OK)
                {
                    /* This is just for a sanity check that the objects in this row really fit inside it!
                    ** The API Call will fail for object embedded tables, as there is no OSD tag.
                    */
                    y = PreviousObjY;
                }
            } else {
                ++i;
                break;
            }
        }

        /*
        ** Now that we have the widths, reset the y position and the rendering positions
        ** the different alignments!
        */
        y = RowY;

        LeftPos = LeftSideOfCell;

        RightPos = LeftSideOfCell
            + UsableCellWidth /* Plus usable width of cell */
            - RightWidth;      /* Minus space use on right */

        CenterPos = LeftSideOfCell
            + UsableCellWidth/2 /* Plus 1/2 usable width of cell */
            - CenterWidth/2;     /* Minus 1/2 space used in center */

        /* Make sure objects don't overlap */
        if ( CenterPos < LeftWidth+LeftPos )
        {
            CenterPos = LeftWidth+LeftPos;
        }

        /* Set the number of objects on this line. */
        NumObjectsThisRow = i;

        /*
        ** Actually reset the position of the objects and then render them before getting
        ** the objects from the next line.
        */
        for (i=0, pScreenTag=pCell->pCellContents; i<NumObjectsThisRow && pScreenTag!=NULL; ++i, pScreenTag = pScreenTag->next)
        {
            /* Make sure the x_position of the objects is correct before rendering them... */
            if (pScreenTag->type != TT_TABLE)
            {
                /* Set the OSD object positions correctly, for each alignment option. (TABLES are not OSD objects) */
                APIGetOSDObjectPos( pScreenTag->tag, &x, &y );
                if ( pScreenTag->align == HA_CENTER )
                {
                    /* Must align IFrame images */
                    if (pScreenTag->type==TT_IFRAMEIMAGE)
                    {
                        AdjustIFrameAlignment(&CenterPos, IFRAME_IMAGE_X_ALIGNMENT, g_AreaXStart);
                    }
                    APISetOSDObjectPos( pScreenTag->tag, CenterPos, y);
                    CenterPos += pScreenTag->width;
                }
                else if ( pScreenTag->align == HA_RIGHT )
                {
                    /* Must align IFrame images */
                    if (pScreenTag->type==TT_IFRAMEIMAGE)
                    {
                        AdjustIFrameAlignment(&RightPos, IFRAME_IMAGE_X_ALIGNMENT, g_AreaXStart);
                    }
                    APISetOSDObjectPos( pScreenTag->tag, RightPos, y);
                    RightPos += pScreenTag->width;
                }
                else if (pScreenTag->align != HA_IGNORE)
                {
                    /* Must align IFrame images */
                    if (pScreenTag->type==TT_IFRAMEIMAGE)
                    {
                        AdjustIFrameAlignment(&LeftPos, IFRAME_IMAGE_X_ALIGNMENT, g_AreaXStart);
                    }
			        LeftPos += (USHORT)pScreenTag->border;
                    APISetOSDObjectPos( pScreenTag->tag, LeftPos, y);
                    LeftPos += pScreenTag->width;
                }
                else
                {
                    /* HA_IGNORE - must be in a margin! */
                    if (x < LeftSideOfCell)
                    {
                        /* must be in the left margin */
                        APISetOSDObjectPos( pScreenTag->tag, (USHORT)(LeftSideOfCell - LeftMargin), y);
                        LeftMargin -= pScreenTag->width;
                    } else {
                        RightMargin -= pScreenTag->width;
                        APISetOSDObjectPos( pScreenTag->tag, (USHORT)(LeftSideOfCell + UsableCellWidth + RightMargin), y);
                    }
                }
            } else {
                /* Find the correct table in the array of sub tables and THEN set the size and position! */
                for (j=0; j<fpCurrentTable->NumSubTables; ++j)
                {
                    if (fpCurrentTable->pAllSubTables[j].pScrTag == pScreenTag)
                    {
                        break;
                    }
                }

                if (j<fpCurrentTable->NumSubTables && fpCurrentTable->pAllSubTables[j].pTable!=NULL)
                {
                    if (pScreenTag->align == HA_CENTER)
                    {
                        fpCurrentTable->pAllSubTables[j].pTable->Table_x = CenterPos + fpCurrentTable->pAllSubTables[j].pTable->Border;
                        CenterPos += pScreenTag->width;
                    } else if (pScreenTag->align == HA_RIGHT) {
                        fpCurrentTable->pAllSubTables[j].pTable->Table_x = RightPos + fpCurrentTable->pAllSubTables[j].pTable->Border;
                        RightPos += pScreenTag->width;
                    } else if (pScreenTag->align != HA_IGNORE) {
                        fpCurrentTable->pAllSubTables[j].pTable->Table_x = LeftPos + fpCurrentTable->pAllSubTables[j].pTable->Border;
                        LeftPos += pScreenTag->width;
                    }
                    fpCurrentTable->pAllSubTables[j].pTable->TableWidth = pScreenTag->width;
                }
            } /* if Tag Type != TT_TABLE */

            /* Now we can actually render the objects! */
            if((pScreenTag->type == TT_STRING)
			    || (pScreenTag->type == TT_HRULE)
			    || (pScreenTag->type == TT_MARQUEE)
			    || (pScreenTag->type == TT_SPACER)
			    )
            {
                APIDrawOSDObject( pScreenTag->tag, DR_ALL );
            }
            else if(pScreenTag->type == TT_VIDEO)
            {
                USHORT x_start, y_start, height, width;
                status = APIGetOSDObjectPos(pScreenTag->tag, &x_start, &y_start);
                status |= APIGetOSDObjectSize(pScreenTag->tag, &height, &width);
                if (status==OK)
                {
                    /* Set the video output window to the size of the current object */
                    Video_ShowWindow(fpCurrentFrame, x_start, y_start, width, height, fpCurrentFrame->bg_colour, TRUE);
                }
            }

#if defined(OUTPUT_DEBUG_INFO) && defined(OUTPUT_IFRAME_INFO)
            else if (pScreenTag->type==TT_IFRAMEIMAGE)
            {
                USHORT x_start, y_start, height, width;
                status = APIGetOSDObjectPos(pScreenTag->tag, &x_start, &y_start);
                status |= APIGetOSDObjectSize(pScreenTag->tag, &height, &width);
                if (status==OK)
                {
                    DEBUG_OutputDebugString("DrawCell: Adding IFrame image (%u, %u) (%u x %u)\n", x_start, y_start, width, height);
                }
            }
#endif
#if 0
		    else if (pScreenTag->type == TT_SPACER)
		    {
                USHORT x_start, y_start, height, width;
			    UBYTE bg_colour;
			    OSDOBJFORMAT_TRUECOLOUR *pf;

                GetTextColours(NULL, NULL, NULL, &bg_colour);

                status = APIGetOSDObjectPos(pScreenTag->tag, &x_start, &y_start);
			    status |= APIGetOSDObjectFormat(pScreenTag->tag, (const OSDOBJFORMAT **)&pf);
                status |= APIGetOSDObjectSize(pspScreenTagt->tag, &height, &width);
			    status |= APIDrawRectangle(tarea,  x_start, (USHORT)(x_start + width), y_start, (USHORT)(y_start + height), pf->fill_colour);
		    }
#endif
		    else if (pScreenTag->type == TT_TABLE)
		    {
                /* Draw the table and clean up all of the memory associated with it... */
                /* The matching table should have been found in the earlier loop. */
                if (j<fpCurrentTable->NumSubTables && fpCurrentTable->pAllSubTables[j].pTable!=NULL)
                {
                    fpCurrentTable = fpCurrentTable->pAllSubTables[j].pTable;
                    FinishedTable();  /* Makes sure that the table is drawn and resets
                                      ** fpCurrentTable to this table */
                }
            }
            else if (pScreenTag->type == TT_TEXTAREA)
            {
                /* CQ2657 : Display the initial value */
                /* CQ 5444 - even for autolayout tables!
                ** </form> clears the current form and so use the formTag that was stored for this cell.
                */
                currentForm = GetCurrentForm();
                if (currentForm == NULL)
                {
                    currentForm = pCell->FormTag;
                }

                if (currentForm!=NULL)
                {
                    status = MessageToForm( currentForm, FM_DISPLAY_INITIAL_VALUE, 0, pScreenTag->tag );
                }
            } /* if pScreenTag->type == ... */
        } /* for each object on this line */

        ObjectsDrawn+=NumObjectsThisRow;
        pCell->pCellContents = pScreenTag;
    } /* while() */
    if (bRedrawHourglass)
    {
	    Browser_ShowHourGlass(TRUE);
    }
}


/*******************************************************************************
 *  Function Name : StartTableBody
 *  Description   : This function checks the column widths, and start positions
 *                  and works out what state the table should go into.
 *
 *  Parameters    : None
 *  Returns       : Nothing
 ******************************************************************************/
static BOOLEAN StartTableBody( void )
{
    BOOLEAN ret = FALSE;

    if (fpCurrentTable!=NULL && fIgnoreTable==FALSE)
    {
        if (fpCurrentTable != &fTopTable)
        {
/*TODO        AddCaption(TRUE);*/
            FinishColumnGroup();

            if (fpCurrentTable->pPrevious->State==BODY_AUTOLAYOUT || fpCurrentTable->pPrevious->State==BODY_AUTOLAYOUT_NO_COLS)
            {
                /* if the parent table is an autolayout table, then this one needs to be autolayout too */
                if (fpCurrentTable->State==CAPTION_AUTOLAYOUT ||
                    fpCurrentTable->State==START)
                {
                    fpCurrentTable->State = BODY_AUTOLAYOUT_NO_COLS;
                    ret = TRUE;
                } else {
                    /* We have had columns defined already so we must be looking at a progressive table */
                    fpCurrentTable->State = BODY_AUTOLAYOUT;
                    ret = TRUE;
                }
            } else {
                if (fpCurrentTable->State==CAPTION_AUTOLAYOUT ||
                    fpCurrentTable->State==START)
                {
                    fpCurrentTable->State = BODY_AUTOLAYOUT_NO_COLS;
                    ret = TRUE;
                } else {
                    /* We have had columns defined already so we must be looking at a progressive table */
                    if (fpCurrentTable->State==CAPTION_PROGRESSIVE)
                    {
                        EndCell();
                    }
                    ret = CalculateColumnWidths(fpCurrentTable);
                    fpCurrentTable->State = BODY_PROGRESSIVE;
                }
            }

            LAYOUT_IncreaseYRenderPosition((SHORT)(fpCurrentTable->CellSpacing));
#ifdef REPORT_WARNINGS
        } else {
            Browser_ReportWarning("<TR>, <TD> or <TH> tag found outside <TABLE> tag - ignoring contents.\n");
#endif
        }
    }
    return ret;
}


/*******************************************************************************
 *  Function Name : EndCell
 *  Description   : This function finishes off a cell
 *
 *  Parameters    : None
 *  Returns       : Nothing
 ******************************************************************************/
static void EndCell( void )
{
    USHORT CurrentYPos;
    USHORT imageHeight=0;

    if (fpCurrentTable!=NULL && fpCurrentTable->Rows!=NULL && fIgnoreTable==FALSE && fpCurrentTable->ColumnDefaults!=NULL)
    {
        /* Clear the last NewLine request */
        LAYOUT_ClearNewLineRequest();

        /* We should at least have a cell!! */
        if (fpCurrentTable->State == TOP || fpCurrentTable->State == BODY_PROGRESSIVE)
        {
            DrawCell(fpCurrentTable->pCurrentCell);
        }
        /* CQ6707 WG : If we are handling an autolayout table and the current
           cell has no content then check the current default column width. If
           this is set to zero then set it to the default empty column width to
           prevent it from being mistaken as a colspan column.  NOTE: Columns
           in a colspan group that follow the initial colspan column have their
           default width set to zero. */
        else if ((fpCurrentTable->State == BODY_AUTOLAYOUT) ||
                 (fpCurrentTable->State == BODY_AUTOLAYOUT_NO_COLS))
        {
            if ((fpCurrentTable->pCurrentCell != NULL) &&
                (fpCurrentTable->pCurrentCell->pCellContents == NULL))
            {
                if (fpCurrentTable->ColumnDefaults[fpCurrentTable->CurrentColIndex].Width == 0)
                {
                    fpCurrentTable->ColumnDefaults[fpCurrentTable->CurrentColIndex].Width = DEFAULT_EMPTY_COL_WIDTH;
                }
            }
        }

        LAYOUT_GetCurrentRenderingPositions(NULL, &CurrentYPos);
        LAYOUT_ClearRemainingImageHeights(&imageHeight);

        /* If we haven't adjusted for the image already, make sure we allow enough space for it. */
        if (imageHeight > GetCurrentLineSpacing())
        {
            IncreaseRowHeight(fpCurrentTable, (USHORT)(CurrentYPos + imageHeight + fpCurrentTable->CellPadding -
                                fpCurrentTable->Rows[fpCurrentTable->CurrentRowIndex].StartPosY), FALSE);
        } else {
            IncreaseRowHeight(fpCurrentTable, (USHORT)(CurrentYPos + GetCurrentLineSpacing() + fpCurrentTable->CellPadding -
                                fpCurrentTable->Rows[fpCurrentTable->CurrentRowIndex].StartPosY), FALSE);
        }

        SetCurrentLineSpacing(0);
    }

    return;
}



/*******************************************************************************
 *  Function Name : CleanCurrentTable
 *  Description   : This function releases all of the memory associated with the
 *                  current table and changes the pointer to the previous table.
 *
 *  Parameters    : None
 *  Returns       : Nothing
 ******************************************************************************/
static void CleanCurrentTable( void )
{
    UBYTE i=0;
    TABLE* pPrevTable = NULL;

    if ( fpCurrentTable!=NULL && fpCurrentTable!=&fTopTable)
    {
        /* The table that we are clearing is in the SubTable list of the previous table */
        for (i=0; i<fpCurrentTable->pPrevious->NumSubTables; ++i)
        {
            if (fpCurrentTable->pPrevious->pAllSubTables[i].pTable == fpCurrentTable)
            {
                fpCurrentTable->pPrevious->pAllSubTables[i].pTable=NULL;

                if (fpCurrentTable->pPrevious->pAllSubTables[i].pScrTag!=NULL)
                {
                    /* invalidate the screen tag, set tag==0 and type anything other than TT_TABLE */
                    fpCurrentTable->pPrevious->pAllSubTables[i].pScrTag->tag = (TAG)0;
                    fpCurrentTable->pPrevious->pAllSubTables[i].pScrTag->type = TT_HRULE;
                }
            }
        }

        /* Check that the Next pointer is invalidated */
        if (fpCurrentTable->pPrevious->pNext == fpCurrentTable)
        {
            fpCurrentTable->pPrevious->pNext = NULL;
        }

        pPrevTable = fpCurrentTable->pPrevious;

        /* Reset the previous cell image height - Added to fix Defect 2689 IRD - Browser */
        LAYOUT_ClearRemainingImageHeights((USHORT *)NULL);

        CleanTable(fpCurrentTable);
        /* Free the memory for the table that we have just cleared! */
        BROWSER_free(fpCurrentTable);

        fpCurrentTable = pPrevTable;

		/* The following call will check for a valid position within the frame */
		LAYOUT_IncreaseYRenderPosition(0);
    }
}



/*******************************************************************************
 *  Function Name : CleanTable
 *  Description   : This function releases all of the memory associated with the
 *                  given table.
 *
 *  Parameters    : None
 *  Returns       : Nothing
 ******************************************************************************/
static void CleanTable( TABLE *pTable )
{
    unsigned int i=0;
    unsigned int j=0;

    if ( pTable != NULL )
    {
        /* Make sure we clean up all subtables.  This should be done when they are
        ** rendered, but in the case of AbortPage(), they never get rendered! */
        for (i=0; i<pTable->NumSubTables; ++i)
        {
            if (pTable->pAllSubTables[i].pTable!=NULL)
            {
                CleanTable(pTable->pAllSubTables[i].pTable);
                BROWSER_free(pTable->pAllSubTables[i].pTable);
                pTable->pAllSubTables[i].pTable = NULL;
            }
        }

        if(pTable->pAllSubTables!=NULL)
        {
            BROWSER_free(pTable->pAllSubTables);
            pTable->pAllSubTables = NULL;
            pTable->NumSubTables = 0;
        }

        /* Clear all of the default columns */
        if (pTable->ColumnDefaults != NULL)
        {
            BROWSER_free(pTable->ColumnDefaults);
            pTable->ColumnDefaults = NULL;
        }

        /* Clear all of the rows and cells */
        if (pTable->Rows!=NULL)
        {
            for (i=0; i<pTable->NumRows; ++i)
            {
                if (pTable->Rows[i].Cells != NULL)
                {
                    for (j=0; j<pTable->Rows[i].NumCells; ++j)
                    {
                        /* Clear all of the Margins */
                        while(pTable->Rows[i].Cells[j].Margins)
                        {
                            MARGIN *tmp = pTable->Rows[i].Cells[j].Margins->next;
                            BROWSER_free(pTable->Rows[i].Cells[j].Margins);
                            pTable->Rows[i].Cells[j].Margins = tmp;
                        }
                    }

                    BROWSER_free(pTable->Rows[i].Cells);
                    pTable->Rows[i].Cells = NULL;
                }
            }

            BROWSER_free(pTable->Rows);
            pTable->Rows = NULL;

            /* We must have released the current cell! */
            pTable->pCurrentCell = NULL;

            if (pTable->RowSpans!=NULL)
            {
                BROWSER_free(pTable->RowSpans);
                pTable->RowSpans = NULL;
            }
        }

        /* Clear the caption */
        if (pTable->Caption != NULL)
        {
            BROWSER_free(pTable->Caption);
            pTable->Caption = NULL;
        }

        fIgnoreTable = FALSE;
    }
}



/*******************************************************************************
 *  Function Name : AdjustColIndex
 *  Description   : This function uses the current column and row indexes and
 *                  checks for any spans that might change the column index.
 *                  It is only called from CreateCell() to determine where the
 *                  correct position is in the table for the new cell.
 *
 *  Parameters    : None
 *  Returns       : Nothing
 ******************************************************************************/
static void AdjustColIndex( void )
{
    int i=0;
    unsigned int j=0;
    UBYTE LastColOfSpan = 0;
    UBYTE LastRowIndex = 0;

    if (fIgnoreTable==FALSE)
    {
        /* Check the ColSpans of the previous cell in this row */
        if (fpCurrentTable->CurrentColIndex != 0)
        {
            /* i will be the index of the last cell in the current row */
            i = (SHORT)(fpCurrentTable->Rows[fpCurrentTable->CurrentRowIndex].NumCells - 2); /* 2 because it is 1 based and it has already been incremented for this new cell */
            if (fpCurrentTable->Rows[fpCurrentTable->CurrentRowIndex].Cells[i].ColSpan > 1)
            {
                fpCurrentTable->CurrentColIndex +=
                        (UBYTE)(fpCurrentTable->Rows[fpCurrentTable->CurrentRowIndex].Cells[i].ColSpan-1);
            }
        }

        /* Now check each cell of all previous rows for rowspans that might affect the position of this cell.
        ** If a cell is found that is immediately above the current position for this one, then we can stop looking!
        */
        if (fpCurrentTable->NumRows > 1)
        {
            for (i=0; i<fpCurrentTable->NumRows-1; ++i)  /* NumRows-1 because we have already checked the row we are on and NumRows is 1 based */
            {
                for (j=0; j<fpCurrentTable->Rows[i].NumCells; ++j)
                {
                    /* see if above cell covers the current column */
                    LastColOfSpan = (UBYTE)(fpCurrentTable->Rows[i].Cells[j].StartCol +
                                                    fpCurrentTable->Rows[i].Cells[j].ColSpan - 1);

                    if ( (fpCurrentTable->Rows[i].Cells[j].StartCol <= fpCurrentTable->CurrentColIndex) &&
                         (LastColOfSpan >= fpCurrentTable->CurrentColIndex) )
                    {
                        /* we have found a cell that is above the CurrentColIndex - check for RowSpans */
                        LastRowIndex = (UBYTE)(fpCurrentTable->Rows[i].Cells[j].RowSpan - 1 +
                                                        fpCurrentTable->Rows[i].Cells[j].StartRow);

                        if ( LastRowIndex >= fpCurrentTable->CurrentRowIndex)
                        {
                            fpCurrentTable->CurrentColIndex += (UBYTE)(fpCurrentTable->Rows[i].Cells[j].ColSpan);
                            /* As we have changed the ColIndex, we need to start the search again! */
                            i=-1;
                            break;
                        } else {
                            break;
                        }
                    }

                }/* for each cell */
            } /* for each row */
        } /* more than 1 row! */
    } /* fIgnoreTable==FALSE */
}


/*******************************************************************************
 *  Function Name : DrawRules
 *  Description   : Draws the border and rules on a table.
 *
 *  Parameters    : None
 *  Returns       : Nothing
 ******************************************************************************/
static void DrawRules( void )
{
    /* Start from the top of the table and draw the cells one at a time!
    ** Each cell is responsible for every line around it.  If the Cellspacing is greater than
    ** twice the line width (greater than 4) then all four lines must be drawn for each cell.
    ** Otherwise each cell draws the top and left lines and they form a grid.
    ** Once we have drawn the rules, draw the border.
    **
    ** For each cell and the border, the lines are drawn outside the space allocated for that cell/table!
    */

    USHORT x1 = 0;
    USHORT x2 = 0;
    USHORT y1 = 0;
    USHORT y2 = 0;

    USHORT SingleRowBottom = 0;  /* We store the 'y2' of a single row so that we can draw rowspans correctly. */
    UBYTE LastRowIndex=0;        /* If RowSpans are specified, where does the last one come to? */
    UBYTE CellIndex=0;           /* Cell Index for the cell that we are in on this row */
    UBYTE RowIndex=0;            /* The row that we are currently processing */

    UBYTE flags = 0;

    USHORT TableHeight=fpCurrentTable->CellSpacing;   /* Calculate the table height for use when drawing borders (below)*/

    LINE_FORMAT lf = { LINE_NORM, RULE_WIDTH };
    BOOLEAN DrawAllSides = (BOOLEAN)(fpCurrentTable->CellSpacing > RULE_WIDTH);
    BOOLEAN bRedrawHourglass=FALSE;

    if (fIgnoreTable==FALSE)
    {
        if (APPMGRIsHourGlassVisible())
        {
            USHORT TotalHeight;
            TotalHeight = (USHORT)fpCurrentTable->CellSpacing; /* The spacing at the top of the table */
            /* Calculate the real table height and set the row height of the previous table. */
            for (RowIndex=0; RowIndex<fpCurrentTable->NumRows; ++RowIndex)
            {
                TotalHeight += fpCurrentTable->Rows[RowIndex].Height + fpCurrentTable->CellSpacing;
            }
            if (APPMGRHideHourGlassArea(fpCurrentTable->Table_x, fpCurrentTable->Table_y,
                                          fpCurrentTable->TableWidth, TotalHeight)==OK)
	        {
		        bRedrawHourglass=TRUE;
	        }
        }
        for (RowIndex=0; RowIndex < fpCurrentTable->NumRows; RowIndex++)
        {
            y1 = fpCurrentTable->Rows[RowIndex].StartPosY - lf.line_width;
            y2 = (USHORT)(y1 + fpCurrentTable->Rows[RowIndex].Height + lf.line_width);
            SingleRowBottom = y2;

            TableHeight += fpCurrentTable->Rows[RowIndex].Height + fpCurrentTable->CellSpacing;

            for (CellIndex = 0; CellIndex < fpCurrentTable->Rows[RowIndex].NumCells; ++CellIndex)
            {
                x1 = fpCurrentTable->ColumnDefaults[fpCurrentTable->Rows[RowIndex].Cells[CellIndex].StartCol].StartPosX - lf.line_width;
                x2 = (USHORT)(x1 + GetCellWidth(fpCurrentTable, &(fpCurrentTable->Rows[RowIndex].Cells[CellIndex])) + lf.line_width );
                if (fpCurrentTable->Rows[RowIndex].Cells[CellIndex].RowSpan > 1)
                {
                    y2 = (USHORT)(y1 + lf.line_width +
                           GetCellHeight(fpCurrentTable, &(fpCurrentTable->Rows[RowIndex].Cells[CellIndex])) );
                } else {
                    y2 = SingleRowBottom;
                }
                LastRowIndex = (UBYTE)(RowIndex + fpCurrentTable->Rows[RowIndex].Cells[CellIndex].RowSpan - 1);

                /* Draw the horizontal rules */
                flags = fpCurrentTable->Rows[RowIndex].Flags;
                if ( fpCurrentTable->RuleType == RT_ALL || fpCurrentTable->RuleType == RT_ROWS )
                {
                    APIDrawLineTrueColour(tarea, x1, x2, y1, y1, g_GreyColourIndex, &lf);
                    if (DrawAllSides || (LastRowIndex==fpCurrentTable->NumRows-1) )
                    {   /* Large CellSpacing or on the last row, so draw the bottom of this cell */
                        APIDrawLineTrueColour(tarea, x1, (USHORT)(x2+lf.line_width), y2, y2, g_GreyColourIndex, &lf);
                    }
                } else if (fpCurrentTable->RuleType == RT_GROUPS && (flags & ROW_FLG_GROUP_START))
                {
                    APIDrawLineTrueColour(tarea, x1, x2, y1, y1, g_GreyColourIndex, &lf);
                } else if (fpCurrentTable->RuleType == RT_GROUPS && (flags & ROW_FLG_GROUP_END))
                {
                    APIDrawLineTrueColour(tarea, x1, (USHORT)(x2+lf.line_width), y2, y2, g_GreyColourIndex, &lf);
                }

                /* Draw the vertical rules */
                flags = fpCurrentTable->ColumnDefaults[fpCurrentTable->Rows[RowIndex].Cells[CellIndex].StartCol].Flags;

                if ( fpCurrentTable->RuleType == RT_ALL || fpCurrentTable->RuleType == RT_COLS )
                {
                    APIDrawLineTrueColour(tarea, x1, x1, y1, y2, g_GreyColourIndex, &lf);
                    if (DrawAllSides || (CellIndex==fpCurrentTable->Rows[RowIndex].NumCells-1))
                    {   /* Large CellSpacing or on the last col, so draw the right of this cell */
                        APIDrawLineTrueColour(tarea, x2, x2, y1, (USHORT)(y2+lf.line_width), g_GreyColourIndex, &lf);
                    }
                } else if (fpCurrentTable->RuleType == RT_GROUPS && ( flags & CELL_FLG_GROUP_START))
                {
                    APIDrawLineTrueColour(tarea, x1, x1, y1, y2, g_GreyColourIndex, &lf);
                } else if (fpCurrentTable->RuleType == RT_GROUPS && ( flags & CELL_FLG_GROUP_END))
                {
                    APIDrawLineTrueColour(tarea, x2, x2, y1, (USHORT)(y2+lf.line_width), g_GreyColourIndex, &lf);
                }
            } /* For each Cell */
        }  /* For Each Row */


        /* Now we draw the border */
        if (fpCurrentTable->Border!=0 && fpCurrentTable->BorderType!=BT_VOID)
        {
            lf.line_width = fpCurrentTable->Border;

            y1 = fpCurrentTable->Table_y - lf.line_width;
            y2 = y1 + TableHeight + lf.line_width;

            x1 = fpCurrentTable->Table_x - lf.line_width;
            x2 = x1 + fpCurrentTable->TableWidth + lf.line_width;

            /* Horizontal borders */
            if (fpCurrentTable->BorderType==BT_ABOVE ||
                fpCurrentTable->BorderType==BT_HSIDES ||
                fpCurrentTable->BorderType==BT_BOX)
            {
                APIDrawLineTrueColour(tarea, x1, x2, y1, y1, g_GreyColourIndex, &lf);
            }
            if (fpCurrentTable->BorderType==BT_BELOW ||
                fpCurrentTable->BorderType==BT_HSIDES ||
                fpCurrentTable->BorderType==BT_BOX)
            {
                APIDrawLineTrueColour(tarea, x1, (USHORT)(x2+lf.line_width), y2, y2, g_GreyColourIndex, &lf);
            }

            /* Vertical borders */
            if (fpCurrentTable->BorderType==BT_LHS ||
                fpCurrentTable->BorderType==BT_VSIDES ||
                fpCurrentTable->BorderType==BT_BOX)
            {
                APIDrawLineTrueColour(tarea, x1, x1, y1, y2, g_GreyColourIndex, &lf);
            }
            if (fpCurrentTable->BorderType==BT_RHS ||
                fpCurrentTable->BorderType==BT_VSIDES ||
                fpCurrentTable->BorderType==BT_BOX)
            {
                APIDrawLineTrueColour(tarea, x2, x2, y1, (USHORT)(y2+lf.line_width), g_GreyColourIndex, &lf);
            }
        } /* if (borders) */
        if (bRedrawHourglass)
        {
	        Browser_ShowHourGlass(TRUE);
        }
    } /* fIgnoreTable==FALSE */
}

/*******************************************************************************
 *  Function Name : NextColumnIndex
 *  Description   : Calculates what the index would be of the next column.
 *
 *  Parameters    : None
 *  Returns       : Nothing
 ******************************************************************************/
static UBYTE NextColumnIndex( void )
{
    UBYTE RetVal = 0;

    if (fpCurrentTable!=NULL &&
        fpCurrentTable->Rows!=NULL &&
        fpCurrentTable->Rows[fpCurrentTable->CurrentRowIndex].NumCells>0 &&
        fIgnoreTable==FALSE)
    {
        USHORT CellIndex=fpCurrentTable->Rows[fpCurrentTable->CurrentRowIndex].NumCells - 1;

        RetVal = (UBYTE)(fpCurrentTable->Rows[fpCurrentTable->CurrentRowIndex].Cells[CellIndex].StartCol +
                            fpCurrentTable->Rows[fpCurrentTable->CurrentRowIndex].Cells[CellIndex].ColSpan);
    }

    return RetVal;
}



/*******************************************************************************
 *  Function Name : GetCellHeight
 *  Description   : This function calculates the height of this cell (including any spans)
 *
 *  Parameters    : None
 *  Returns       : Nothing
 ******************************************************************************/
static USHORT GetCellHeight( TABLE *pTable, CELL_DATA *pCell )
{
	UBYTE i;
	USHORT CellHeight = 0;

    if (fIgnoreTable==FALSE)
    {
        if (pTable->State == BODY_PROGRESSIVE && (pCell->StartRow+pCell->RowSpan > pTable->NumRows))
        {
            CellHeight = pTable->Rows[pCell->StartRow].Height + pTable->CellSpacing;
            if (pCell->RowSpan > 1)
            {
                /* Use however much of the table that we have so far.... */
                if (pTable->CurrentRowIndex > pCell->StartRow)
                {
	                for (i=1; (i<pCell->RowSpan) && (pCell->StartRow+i<pTable->NumRows); ++i)
	                {
                        CellHeight += pTable->Rows[pCell->StartRow+i].Height + pTable->CellSpacing;
                    }
                }

                /* ... then switch to the RowSpans in the Table. */
	            for (i=0; i<pTable->NumRowSpans; ++i)
	            {
                    if ((pTable->RowSpans[i].pCell->StartRow + pTable->RowSpans[i].pCell->RowSpan)
                            == (pTable->CurrentRowIndex + pCell->RowSpan))
                    {
                        CellHeight = pTable->RowSpans[i].RemainingHeight + pTable->CellSpacing;
                        break;
                    }
                    else if ((pTable->RowSpans[i].pCell->StartRow + pTable->RowSpans[i].pCell->RowSpan)
                                == pCell->StartRow + pCell->RowSpan)
                    {
		                CellHeight += pTable->RowSpans[i].RemainingHeight + pTable->CellSpacing;
                        break;
                    }
	            }
            }
        } else {
	        for (i=0; (i<pCell->RowSpan) && (pCell->StartRow+i<pTable->NumRows); ++i)
	        {
		        CellHeight += pTable->Rows[pCell->StartRow+i].Height + pTable->CellSpacing;
	        }
        }

    }

    return (CellHeight>0 ? (CellHeight-pTable->CellSpacing) : 0);
}

/*******************************************************************************
 *  Function Name : IncreaseCurrentRowHeight
 *  Description   : Increases the height of the current row (including any spans)
 *
 *  Parameters    : None
 *  Returns       : Nothing
 ******************************************************************************/
STATUS IncreaseCurrentRowHeight(USHORT objHeight)
{
    if (fpCurrentTable != NULL)
    {
        IncreaseRowHeight(fpCurrentTable, (USHORT)(objHeight + 2*fpCurrentTable->CellPadding), FALSE);
    }
    return OK;
}

/*******************************************************************************
 *  Function Name : IncreaseRowHeight
 *  Description   : Increases the height of this row (including any spans)
 *
 *  Parameters    : pTable - pointer to the table to have the current row increased.
 *                  NewHeight - the new height for this row.
 *                  includeCurrent - draw the background of the current cell as well as
                                the previous cells.
 *  Returns       : Nothing
 ******************************************************************************/
static BOOLEAN IncreaseRowHeight( TABLE *pTable, USHORT NewHeight, BOOLEAN includeCurrent)
{
    USHORT ExtraHeight = NewHeight;
    USHORT i=0;
    USHORT y=0;
    USHORT x=0;
    USHORT numCells;

    if (fIgnoreTable==FALSE && pTable->pCurrentCell)
    {
        if (NewHeight > GetCellHeight(pTable, pTable->pCurrentCell))
        {
            /* If we are in a progressive table and have already drawn some backgrounds,
            ** draw the extra background to allow for the extra height!
            */
            if (pTable->State==BODY_PROGRESSIVE && pTable->pCurrentCell->RowSpan==1)
            {
                if (includeCurrent==TRUE)
                {   /* include the current cell as we have reached the end of the row */
                    numCells = pTable->Rows[pTable->CurrentRowIndex].NumCells;
                } else {
                    /* exclude the current cell from the calculations */
                    numCells = pTable->Rows[pTable->CurrentRowIndex].NumCells-1;
                }

                y = (USHORT)(pTable->Rows[pTable->CurrentRowIndex].StartPosY + pTable->Rows[pTable->CurrentRowIndex].Height);
                for (i=0; i<numCells; i++)
                {
                    if (pTable->BgColour!=fpCurrentFrame->bg_colour || pTable->Rows[pTable->CurrentRowIndex].Cells[i].BgColour!=fpCurrentFrame->bg_colour)
                    {
                        BOOLEAN bRedrawHourglass=FALSE;
                        USHORT width,height;
                        x = pTable->ColumnDefaults[pTable->Rows[pTable->CurrentRowIndex].Cells[i].StartCol].StartPosX;
                        width = (USHORT)(GetCellWidth(pTable, &(pTable->Rows[pTable->CurrentRowIndex].Cells[i])));
                        height = (USHORT)((ExtraHeight - pTable->Rows[pTable->CurrentRowIndex].Height));
                        if (APPMGRIsHourGlassVisible())
                        {
                            if (APPMGRHideHourGlassArea(x, y,
                                                          width, height)==OK)
	                        {
		                        bRedrawHourglass=TRUE;
	                        }
                        }
                        APIDrawRectangleTrueColour(tarea, x, (USHORT)(x+width),
                                                y, (USHORT)(y+height),
                                                pTable->Rows[pTable->CurrentRowIndex].Cells[i].BgColour);
                        if (bRedrawHourglass)
                        {
	                        Browser_ShowHourGlass(TRUE);
                        }
                    }
                }
            }

            if (pTable->pCurrentCell->RowSpan>1)
            {
                /* As we are in a cell with a row span, we update the height of the RowSpan */
                /* This is still the RemainingHeight because we are still in the cell that
                ** created the RowSpan.
                */
                if (NewHeight > pTable->RowSpans[pTable->NumRowSpans-1].RemainingHeight)
                {
                    pTable->RowSpans[pTable->NumRowSpans-1].RemainingHeight = NewHeight;
                }
            } else {
                pTable->Rows[pTable->CurrentRowIndex].Height = ExtraHeight;
            }
        }
    }

    return TRUE;
}


/*******************************************************************************
 *  Function Name : AddSubTable
 *  Description   : Adds a sub table to pTable.
 *
 *  Parameters    : None
 *  Returns       : Nothing
 ******************************************************************************/
static void AddSubTable( TABLE *pTable, TABLE *pNewTable)
{
    if (fIgnoreTable==FALSE)
    {
        if (pTable->pAllSubTables == NULL)
        {
            pTable->pAllSubTables = BROWSER_malloc(sizeof(EMBEDDED_TABLE));
            pTable->NumSubTables = 1;
        } else {
            pTable->pAllSubTables = BROWSER_realloc(pTable->pAllSubTables,
                                                ++(pTable->NumSubTables)*sizeof(EMBEDDED_TABLE));
        }

        if (pTable->pAllSubTables!=NULL)
        {
            pTable->pAllSubTables[pTable->NumSubTables-1].pTable = pNewTable;
            pTable->pAllSubTables[pTable->NumSubTables-1].pScrTag = NULL;
        } else {
            Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"AddSubTable: Adding an embedded table.");
            fIgnoreTable=TRUE;
            pTable->State = IGNORE;
        }
    }

    return;
}


void CreateNewMargin(IMAGE_ALIGN i_align, USHORT y_pos, USHORT width, USHORT height, USHORT *x_pos)
{
    if (fpCurrentTable != NULL)
    {
        AddNewMargin(fpCurrentTable, i_align, y_pos, width, height, x_pos);
    }
}

/*******************************************************************************
 *  Function Name : AddNewMargin
 *  Description   : Adds a new margin to the table cell.
 *
 *  Parameters    : None
 *  Returns       : Nothing
 ******************************************************************************/
static void AddNewMargin(TABLE *pTable, IMAGE_ALIGN i_align, USHORT y_pos, USHORT width, USHORT height, USHORT *x_pos)
{
    MARGIN *new_margin=NULL;
    USHORT left_margin=0;
    USHORT right_margin=0;

    GetMargin( pTable, y_pos, &left_margin, &right_margin );

    if ( i_align == IA_LEFT )
    {
        *x_pos = pTable->ColumnDefaults[pTable->CurrentColIndex].StartPosX
            + pTable->CellPadding
            + left_margin;
    }
    else
    {
        *x_pos = pTable->ColumnDefaults[pTable->CurrentColIndex].StartPosX
            + GetCellWidth(pTable, pTable->pCurrentCell)
            - pTable->CellPadding
            - right_margin
            - width;
    }

    new_margin =BROWSER_malloc( sizeof( MARGIN ));
    if ( new_margin )
    {
        memset(new_margin, 0, sizeof(MARGIN));
        new_margin->start = y_pos;
        new_margin->end = y_pos + height;
        if ( i_align == IA_LEFT )
        {
            new_margin->size = width + left_margin;
            new_margin->left = TRUE;
        }
        else
        {
            new_margin->size = width + right_margin;
            new_margin->left = FALSE;
        }

        new_margin->next = pTable->pCurrentCell->Margins;
        pTable->pCurrentCell->Margins = new_margin;
    }
    else
    {
        Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"AddNewMargin: new_margin");
        fIgnoreTable = TRUE;
        pTable->pCurrentCell->Margins = NULL;
        pTable->State = IGNORE;
    }
}

#if 0 /* TODO */
/*******************************************************************************
 *  Function Name : AddCaption
 *  Description   : This function handles starting the table body
 *
 *  Parameters    : at_top - Set if we are at the top of the table
 *  Returns       : Nothing
 ******************************************************************************/
static void AddCaption( BOOLEAN at_top )
{
    UBYTE Alignment = HA_UNDEFINED;

    if ( fpCurrentTable->CaptionPos != CP_UNDEFINED                          &&
        fpCurrentTable->Caption != NULL                                      &&
        *fpCurrentTable->Caption != '\0'                                     &&
        ( ( fpCurrentTable->CaptionPos != CP_BOTTOM && at_top != FALSE ) ||
          ( fpCurrentTable->CaptionPos == CP_BOTTOM && at_top == FALSE )   )  )
    {
        /*
        ** We Create a new cell on a new row.  The cell spans all of the columns and gets
        ** the caption text inserted into it.
        */
        CreateRow(fpCurrentTable, HA_UNDEFINED);

        /* Set up the alignment for this cell */
        if (fpCurrentTable->CaptionPos==CP_TOP || fpCurrentTable->CaptionPos==CP_BOTTOM)
        {
            Alignment = HA_CENTER;
        } else if (fpCurrentTable->CaptionPos==CP_LEFT) {
            Alignment = HA_LEFT;
        } else if (fpCurrentTable->CaptionPos==CP_RIGHT) {
            Alignment = HA_RIGHT;
        }

        if (fpCurrentTable->State == START)
        {   /* If we don't have any columns, then we need at least 1 for the cell to be created in */
            fpCurrentTable->State = CAPTION_AUTOLAYOUT;
            CreateColumns(fpCurrentTable, fpCurrentTable->TableWidth, WS_ABSOLUTE, 1, HA_UNDEFINED, FALSE);
            CreateCell(fpCurrentTable,
                        Alignment,
                        1,
                        1,
                        FALSE,
                        fpCurrentTable->BgColour,
                        fpCurrentTable->TableWidth,
                        WS_ABSOLUTE,
                        1);
        } else if (fpCurrentTable->State == COLUMNS) {
            fpCurrentTable->State = CAPTION_PROGRESSIVE;
            CreateCell(fpCurrentTable,
                        Alignment,
                        fpCurrentTable->NumColumns,
                        1,
                        FALSE,
                        fpCurrentTable->BgColour,
                        fpCurrentTable->TableWidth,
                        WS_ABSOLUTE,
                        1);
        }

        if ( at_top == FALSE )
        {
            LAYOUT_IncreaseYRenderPosition((SHORT)(SPACE_BETWEEN_TABLE_AND_CAPTION));
            fpCurrentTable->Rows[fpCurrentTable->CurrentRowIndex].Height += SPACE_BETWEEN_TABLE_AND_CAPTION;
        }

        BrowserDrawText(fpCurrentTable->Caption);

        if ( at_top != FALSE )
        {
            LAYOUT_IncreaseYRenderPosition((SHORT)(SPACE_BETWEEN_TABLE_AND_CAPTION));
            fpCurrentTable->Rows[fpCurrentTable->CurrentRowIndex].Height += SPACE_BETWEEN_TABLE_AND_CAPTION;
        }
   }
}

#endif /* TODO */

