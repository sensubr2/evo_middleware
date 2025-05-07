/*****************************************************************************
*  Copyright (c) 1995 - 2005  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation is vested in NDS Limited 
*  and may not be used except in accordance with the terms of the licence that you 
*  have entered into with NDS Limited. 
*  Use of this material without an express licence from NDS Limited shall be an  
*  infringement of copyright and any other intellectual property rights that may
*  be incorporated with this material.
******************************************************************************
*
*  Project Name        :    Closed Captioning
*  Task/Module Name    :    CC Render Task
*  File Name           :    ccrender.h
*  Author              :    Luc Kennedy-Lamb
*  Creation Date       :    Tue 12 April 2005
*
*  Description         :    Closed Captioning Render Task
*                      :    This task takes a snapshot of the current CC state
*                      :    and renders row bitmaps into the renderer bitmap
*                      :    storage for the display task to use.
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.14  $$Author:   parsonsn  $$Date:   Apr 11 2007 14:54:54  $
*
******************************************************************************/

#ifndef CC_RENDER_H_INCLUDED
#define CC_RENDER_H_INCLUDED

#ifdef __cplusplus
extern "C" {
#endif

/******************************************
 *
 * Constants
 *
 ******************************************/

#define OSD_W 720U       /**< OSD width */
#define OSD_H 480U       /**< OSD height */

#define SAFE_X 72U        /**< X margin of safe area */
#define SAFE_Y 48U        /**< Y margin of safe area */
#define SAFE_W 576U       /**< Width of safe area */
#define SAFE_H 384U       /**< Height of safe area */
#define X_CELLS_4_3 160U  /**< Number of cells in x direction in 4:3 mode */
#define X_CELLS_16_9 210U /**< Number of cells in x direction in 16:9 mode */

#ifdef CAPTIONS_DTVLA_USED
#define Y_CELLS 65U       /**< number of cells in y direction */
#define Y_CELLS_SCALE 75U /**< scale number of cells in y direction */
#else
#define Y_CELLS 75U       /**< number of cells in y direction */
#endif

#define CC_MAX_ROWS 15U   /**< maximum number of supported rows per window */


/* Defines the row height for CC_RENDER_ROW bitmaps.
 * All rows use the maximum height (large font height), but only
 * a portion of these rows may be used in smaller font sizes. */
#define CC_ROW_HEIGHT_SMALL         19U
#define CC_ROW_HEIGHT_REGULAR       25U
#define CC_ROW_HEIGHT_LARGE         30U
#define CC_RENDER_ROW_HEIGHT        CC_ROW_HEIGHT_LARGE

/* Defines the left and right X margins for the text. 
 * This is required because some character glyphs extend beyond the 
 * character cell start/end and therefore the first/last character cells
 * need padding on the start and end of each row. */
#define CC_TEXT_X_MARGIN    (4U)


 
/******************************************
 *
 * Typedefs
 *
 ******************************************/

/* Defines the render sequence type - used for sequencing updates inside
 * the render storage */
typedef int CC_RENDER_SEQUENCE;

/* Bitwise flags to indicate the contents of the render store.
 * The display task check these flags to quickly determine if any display
 * actions are required. */
typedef enum 
{
    CC_CONTENTS_FLASH = 1,
    CC_CONTENTS_SCROLL = 2
    
} CC_RENDER_CONTENTS;

/* Used to mark whether a window is obcured, unobscured, or not yet determined */
typedef enum
{
    CC_UNOBSCURED,
    CC_OBSCURED,
    CC_UNDETERMINED
} CC_OBSCURED_STATUS;

/* Defines the font specific attributes for a rendered row. */
typedef struct cc_render_row_attr
{
    /* Specifies the 0 index top pixel row to be displayed for this render row.
     * Note: This value is 0 for the large font size and > 0 for other 
     * font sizes. */
    UBYTE top;

    /* The height of the row in pixel rows.  
     * Depends on the largest font size. */
    UBYTE height;

    /* The scroll increment.  This is 1 scan line for small and regular fonts 
     * and a value of 2 scan lines for large fonts. */
    UBYTE scroll_increment;

} CC_RENDER_ROW_ATTR;


/* Defines a single rendered row.  There shall usually be one or more rows
 * specified for a window. */
typedef struct cc_render_row
{
    /* Double linked list */
    struct cc_render_row *next, *prev;

    /* Pixel bitmap data buffers */
    UBYTE *pBitmap;
    UBYTE *pBitmapFlash;

    /* Pixel width (and stride) */
    USHORT width;

    /* Unique identifier for this row.  Each new row is given a unique ID to
     * ensure the display task can differentiate between different rows 
     * generated by the render task when performing scrolling. */
    USHORT unique_id;

    /* Rolling sequence number of the updated render row */
    CC_RENDER_SEQUENCE sequence;

    /* Pointer to a const structure of render row attributes.  The attributes
     * are switched depending on the largest font size in the row. */
    const CC_RENDER_ROW_ATTR *attr;

} CC_RENDER_ROW;


/* Defines a rendered window state */
typedef struct cc_render_window
{
    /* Anchor point for the window */
    UBYTE anchor_point;
    SHORT anchor_x, anchor_y;

    /* Pixel width of window */
    USHORT width;

    /* Display z-order priority */
    UBYTE priority;

    /* Counter to keep track of creation time */
    ULONG serial;

    /* Reflects the creation state of the window 
     * TRUE = created */
    BOOLEAN is_defined;

    /* Reflects the visibility of the window 
     * TRUE = visible on display */
    BOOLEAN visible;

    /* Bit-wise draw update flags */
    ULONG draw_flags;

    /* Scroll active flag.  When TRUE, the display task should interpret
     * this window as scrolling and attempt to scroll off the top row. */
    BOOLEAN scroll_flag;

    /* Set to TRUE when at least one row contains a flashing character */
    BOOLEAN contains_flashing;

    /* Keeps a copy of the last line_scroll_counter when it last updated the 
     * render store from CC_STATE */
    USHORT last_line_scroll_counter;

    /* Number of render rows */
    USHORT render_row_count;

    /* Double linked list of the rendered rows */
    CC_RENDER_ROW *first_row;
    CC_RENDER_ROW *last_row;

} CC_RENDER_WINDOW;


/* Render Storage */
typedef struct cc_render_store
{
    OS_EVENT *mutex;

    /* Rolling sequence number of the updated render store */
    CC_RENDER_SEQUENCE sequence;

    /* Flags to indicate the contents of the render store */
    CC_RENDER_CONTENTS contents;

    /* Array of graphics windows */
    CC_RENDER_WINDOW windows[CC_MAX_WINDOWS];

    /* This number is incremented every time window overlaps need re-checking*/
    CC_RENDER_SEQUENCE obscured_sequence;
} CC_RENDER_STORE;




/******************************************
 *
 * Global Variables
 *
 ******************************************/

extern APICC_CONFIG_PARAMS g_cc_config_visual_attributes;


/******************************************
 *
 * API
 *
 ******************************************/

/****************************************************************************
 *
 *  Function Name : ccRenderInit
 *  Description   : Initialised the render display for CC.  This function
 *                  must be called at initialisation time.
 *
 *  Arguments In  : 
 *                   
 *  Modifies      : 
 *  Returns       : OK      Initialisation success
 *                  ERROR   Unspecified error during initialisation.
 *    
 ******************************************************************************/
extern STATUS ccRenderInit(void);


/****************************************************************************
 *
 *  Function Name : ccRenderFlagUpdate
 *  Description   : Informs the render task that an update to the CC state
 *                  has been made and a render request is made.
 *
 *                  Note: This function assumes that the CC_STATE is locked
 *                        for access as it modifies an internal count inside
 *                        the structure.
 *
 *  Arguments In  : 
 *                   
 *  Modifies      : 
 *  Returns       : 
 *    
 ******************************************************************************/
extern void ccRenderFlagUpdate(void);


/****************************************************************************
 *
 *  Function Name : ccRenderGetStorage
 *  Description   : Gets the latest complete render storage structure.
 *                  This function is called by the display task at every
 *                  frame sync to check if the display needs updating.
 *
 *                  The caller must call ccRenderReleaseStorage() when it
 *                  has finished with the storage to ensure the mutex
 *                  protection is released.
 *
 *  Arguments In  : 
 *                   
 *  Modifies      : 
 *  Returns       : Pointer to the locked render storage.
 *    
 ******************************************************************************/
extern CC_RENDER_STORE *ccRenderGetStorage(void);


/****************************************************************************
 *
 *  Function Name : ccRenderReleaseStorage
 *  Description   : Releases access to a render storage structure which
 *                  was previously obtained by a call to ccRenderGetStorage().
 *
 *  Arguments In  : 
 *                   
 *  Modifies      : 
 *  Returns       : 
 *    
 ******************************************************************************/
extern void ccRenderReleaseStorage(void);

/****************************************************************************
 *
 *  Function Name : ccRenderTask
 *  Description   : The CC render task waits for an update event from the
 *                  EIA-708 decoder and then updates the render bitmap
 *                  storage.
 *
 *  Arguments In  : pdata       Not used.
 *                  
 *                   
 *  Modifies      : CC render storage
 *  Returns       : Never
 *    
 ******************************************************************************/
extern void ccRenderTask(void *pdata);


/****************************************************************************
 *
 *  Function Name : ccRenderGetWndAttribs
 *  Description   : Gets the window attributes for the specified window.
 *                  The window attributes may be overridden.
 *
 *  Arguments In  : wnd     Pointer to a CC_WINDOW structure
 *                   
 *  Modifies      :
 *  Returns       : Pointer to the window attributes structure to use.
 *    
 ******************************************************************************/
extern CC_WINDOW_ATTR *ccRenderGetWndAttribs(CC_WINDOW *wnd);


/****************************************************************************
 *
 *  Function Name : ccRenderRedrawAll
 *  Description   : Forces the re-render of all windows.
 *                  Called when a user visual override is made.
 *
 *  Arguments In  : 
 *                   
 *  Modifies      :
 *  Returns       : 
 *    
 ******************************************************************************/
extern void ccRenderRedrawAll(void);


#ifdef __cplusplus
};
#endif

#endif /* CC_RENDER_H_INCLUDED */
