/*****************************************************************************
*  Copyright (c) 1997-2000  : NDS Ltd.
*
*  P R O P R I E T A R Layout_YPos        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  Table global structures and enums
*  File Name           :  table.h
*  Author              :  Ben Ross
*  Originated          :  Ben Ross
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.30.1.0  $$Author:   sujayb  $$Date:   Feb 09 2007 11:09:18  $
*
******************************************************************************/

#ifndef _TABLE_H
#define _TABLE_H

#define HR_TOP_SPACE 8
#define HR_BTM_SPACE 8

#define DEFAULT_LINE_SPACING    (28)
#define INVALID_LINE_SPACE      (0xFFFF) /* Use this to see if we had a new line request. */


typedef enum _border_type {
   BT_UNDEFINED = 0,
   BT_VOID,
   BT_ABOVE,
   BT_BELOW,
   BT_HSIDES,
   BT_VSIDES,
   BT_LHS,
   BT_RHS,
   BT_BOX
} BORDER_TYPE;

typedef enum _rule_type {
   RT_UNDEFINED = 0,
   RT_NONE,
   RT_GROUPS,
   RT_ROWS,
   RT_COLS,
   RT_ALL
} RULE_TYPE;

typedef enum _caption_position{
   CP_UNDEFINED = 0,
   CP_LEFT,
   CP_RIGHT,
   CP_TOP,
   CP_BOTTOM
} CAPTION_POSITION;

typedef enum _width_specification {
   WS_UNDEFINED = 0,
   WS_ABSOLUTE,
   WS_PERCENTAGE,
   WS_PROPORTIONAL
} WIDTH_SPECIFICATION;

typedef struct screen_tag_t
{
    TAG tag;
    TAG_TYPE type;
    HORIZONTAL_ALIGNMENT align;
    USHORT width;
    USHORT border;
    struct screen_tag_t *next;
} SCREEN_TAG;

typedef enum _table_state {
   START,               /* In start of table */
   COLUMNS,             /* In columns definition */
   CAPTION_PROGRESSIVE, /* In caption */
   CAPTION_AUTOLAYOUT,  /* In caption */
   BODY_PROGRESSIVE,    /* In body */
   BODY_AUTOLAYOUT_NO_COLS, /* In 1st row, so not sure how many columns we have yet! */
   BODY_AUTOLAYOUT,     /* In body but not enough info supplied to render the table progressively */
   END_AUTOLAYOUT,      /* We have got to the end of an AUTOLAYOUT table */
   TOP,                 /* Special state this is the top table i.e. the whole frame */
   IGNORE,              /* The current table should be ignored - probably out of frame */
   OUT_OF_SPACE			/* We have reached teh end of the frame - if anything else is added, display a warning */
} TABLE_STATE;




/*
      Functions in layout.c
*/
extern STATUS SetupOsdMargins(USHORT top, USHORT bottom, USHORT left, USHORT right);
extern BOOLEAN AtStartOfLine(void);
extern BOOLEAN AtEndOfPage(void);
extern void InitLayout(FRAME *frame);

/*void ClearPage(UBYTE colour, BOOLEAN clear_still_plane);*/
void ClearPage(ULONG colour, BOOLEAN clear_still_plane);

/*extern void ClearFrameBackground(FRAME *frame, UBYTE colour);*/
extern void ClearFrameBackground(FRAME *frame, ULONG colour);

extern TAG AddObject(void *obj, SHORT l, IMAGE_ALIGN i_align, TAG_TYPE type, USHORT border);
extern void DeleteObjects(FRAME *frame);
extern void NewLine(USHORT extra_space);
extern void NewLineEx(USHORT extra_space, BOOLEAN bForceYRenderPosIncrease);
extern USHORT GetSpareWidth(void);

extern STATUS PushAlignment( HORIZONTAL_ALIGNMENT align );
extern STATUS PopAlignment( void );
extern HORIZONTAL_ALIGNMENT GetCurrentAlignment( void );

extern STATUS PushRTLText( BOOLEAN bRTLText );
extern STATUS PopRTLText( void );
extern BOOLEAN GetCurrentRTLText( void );

extern void DrawHorizontalRule(UBYTE *widthStr, USHORT size);
extern STATUS GetCurrentIFramePosition(USHORT *x, USHORT *y, UBYTE x_alignment, UBYTE y_alignment);
extern STATUS DrawSpacer(USHORT width, USHORT height);

/* defined in layout.h - only to be used by table.c */
SCREEN_TAG *NewTag(TAG_TYPE type);
void AdjustIFrameAlignment(USHORT *posn, UBYTE alignment, USHORT offset);
void DoNewLine(USHORT extra_space);
void LAYOUT_StartedNewCell(USHORT newX, USHORT newY);
void LAYOUT_GetCurrentRenderingPositions(USHORT *x, USHORT *y);
void LAYOUT_IncreaseYRenderPosition(SHORT Offset);
void LAYOUT_ClearRemainingImageHeights(USHORT *imageHeight);
void LAYOUT_ClearNewLineRequest(void);  /* Called at the end of a table or a cell */

/*
      Functions in table.c - for handling HTML tables.
*/
/*extern STATUS CreateTable( USHORT       width, 
                           WIDTH_SPECIFICATION width_spec,
						   USHORT		height,
                           USHORT       border, 
                           BORDER_TYPE  border_type, 
                           RULE_TYPE    rule_type, 
                           UBYTE        cell_spacing, 
                           UBYTE        cell_padding,
                           UBYTE        bg_colour,
                           HORIZONTAL_ALIGNMENT h_align);*/
                           
extern STATUS CreateTable( USHORT       width, 
                           WIDTH_SPECIFICATION width_spec,
						   USHORT		height,
                           USHORT       border, 
                           BORDER_TYPE  border_type, 
                           RULE_TYPE    rule_type, 
                           UBYTE        cell_spacing, 
                           UBYTE        cell_padding,
                           ULONG        bg_colour,
                           HORIZONTAL_ALIGNMENT h_align);

/*extern void SetTableBackgroundColour(UBYTE bg_colour);*/
extern void SetTableBackgroundColour(ULONG bg_colour);

extern STATUS FinishedTable( void );

extern STATUS ColumnGroup( USHORT width, 
                           WIDTH_SPECIFICATION width_spec, 
                           USHORT span, 
                           HORIZONTAL_ALIGNMENT align );
extern STATUS FinishColumnGroup( void );
extern STATUS Column( USHORT width, 
                      WIDTH_SPECIFICATION width_spec, 
                      USHORT span, 
                      HORIZONTAL_ALIGNMENT align );

extern STATUS TableCaption( FRAME *frame, CAPTION_POSITION position );

extern STATUS BodyGroup( void );
extern STATUS EndBodyGroup( void );

extern STATUS TableRow( HORIZONTAL_ALIGNMENT align );

extern STATUS CellData( HORIZONTAL_ALIGNMENT align, 
                        USHORT rowspan, 
                        USHORT colspan, 
                        BOOLEAN header,
                        ULONG bg_color,
						USHORT width, 
						WIDTH_SPECIFICATION width_spec,
						USHORT height,
                        WIDTH_SPECIFICATION height_spec);

extern void CleanUpTables( void );


/* Defined in table.c, should only be used by layout.c */
BOOLEAN GetCurrentMargin(USHORT y, USHORT *left, USHORT *right);
BOOLEAN IncreaseCurrentColumnWidth(USHORT NewObjWidth);
STATUS  IncreaseCurrentRowHeight(USHORT ObjectHeight);
void    CreateNewMargin(IMAGE_ALIGN i_align, USHORT y_pos, USHORT width, USHORT height, USHORT *x_pos);
void    DrawCurrentCell( void );
USHORT  TABLE_GetCurrentCellUsableWidth( void );
STATUS  TABLE_InitTopTable(FRAME *pFrame);
TABLE_STATE TABLE_GetCurrentTableState(void);
void    TABLE_IgnoreRemainderOfTable(BOOLEAN endOfFrame);
USHORT  TABLE_GetCellStartPosition(void);
USHORT  TABLE_GetRightEdgeOfCell(void);
STATUS  TABLE_AddObjectToCell(SCREEN_TAG *pTag, FORM_TAG form);
void    TABLE_RemoveObjectsFromCell(void);
BOOLEAN TABLE_AtStartOfLine(void);
void    TABLE_StartedNewLine(void);
void    TABLE_GetCurrentCellIndices(USHORT *pRow, USHORT *pCol);
USHORT  TABLE_GetCurrentCellMaxWidth(void);
#endif /* _TABLE_H */
