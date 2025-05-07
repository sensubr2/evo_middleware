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
*  Task/Module Name    :    CC Display Task
*  File Name           :    ccdisp.c
*  Author              :    Luc Kennedy-Lamb
*  Creation Date       :    Thu 07 April 2005
*
*  Description         :    Closed Captioning Display Task
*                      :    
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.31  $$Author:   parsonsn  $$Date:   Sep 20 2007 16:14:22  $
*
******************************************************************************/

#include "type.h"
#include <stdio.h>
#include <string.h>
#include "apitype.h"
#include "ucos.h"

#include "cctypes.h"
#include "xtvtypes.h"
#include "apigui.h"
#include "apicc.h"
#include "gfxwrap.h"
#include "ccstate.h"
#include "ccif.h"
#include "ccdisp.h"
#include "ccrender.h"
#include "decoder.h"
#include "ccdebug.h"
#include "hditype.h"
#include "hdivideo.h"
/*#include "servmon.h"*/

#include <stdarg.h>
#include "coredbg.h"

/******************************************
 *
 * Constants
 *
 ******************************************/

/* core task synchronisation semaphore */
extern OS_EVENT *task_sync_sem;

/* Divider for the frame sync signal to switch the flash phase. */
#define FLASH_DIVIDER       15

/* NULL window ID */
#define INVALID_WINDOW -1

/* CC_DISP_SEM_TIMEOUT is the tick timeout for the display task run semaphore.
 * This is usually OS_NO_TIMEOUT to wait indefinitely because the semaphore
 * is released by the frame sync timer.
 * In HDI implementations where the frame sync timer callback doesn't work, a
 * timeout is specified to simulate the timer. */

#ifdef CAPTIONS_DTVLA_USED 
#define CC_DISP_SEM_TIMEOUT    4
#else
#define CC_DISP_SEM_TIMEOUT    OS_NO_TIMEOUT
#endif

/******************************************
 *
 * Typedefs
 *
 ******************************************/

typedef struct cc_row_info_cache
{
    CC_RENDER_SEQUENCE sequence;
    UBYTE height;

} CC_ROW_INFO_CACHE;

typedef struct cc_display_window
{
    /* Display window handle */
    CCIF_WINDOW_HANDLE hWindow;

    /* Dimensions */
    SHORT x, y, w, h;

    /* Visibility flag */
    BOOLEAN visible;

    UBYTE priority;

    /* Is is behind a higher priority window */
    CC_OBSCURED_STATUS obscured;

    /* Scroll state */
    USHORT scroll_row_unique_id;
    UBYTE top_scroll_offset;            /* Pixel rows */
    UBYTE bottom_scroll_offset;         /* Pixel rows */

    /* Row sequence/height cache
     * This information is used to optimise the painting of a window
     * to the minimum required */
    CC_ROW_INFO_CACHE row_info_cache[CCGFX_NUM_TEXT_SEGMENTS];

} CC_DISPLAY_WINDOW;


/* Fast blanking modes of operation. */
typedef enum
{
    eFAST_BLANK_OFF,
    eFAST_BLANK_REQUEST,
    eFAST_BLANK_ON
    
} FAST_BLANK_MODE;


/******************************************
 *
 * Static Local Variables
 *
 ******************************************/

/* Display Storage State */
static struct display
{
    /* f_ccDisplayTask sync sempahore */
    OS_EVENT *display_sync_sem;

    /* Pointer to the render storage currently being displayed. */
    CC_RENDER_STORE *render_store;

    /* Array of graphics windows */
    CC_DISPLAY_WINDOW windows[CC_MAX_WINDOWS];

    /* Flash state */
    BOOLEAN bFlashed, bPreviousFlashed;
    int flash_divide_counter;

    /* Copy of the last render store sequence number that was displayed */
    CC_RENDER_SEQUENCE last_sequence;

    /* Copy of the last onscured sequence number that was evaluated */
    CC_RENDER_SEQUENCE last_obscured_sequence;

    /* Flags if a full window draw is being forced.
     * This flag is set when all rows in a window must be painted.
     * This flag is set on a window by window basis. */
    BOOLEAN full_draw;

    /* Flags for fast screen blanking. */
    FAST_BLANK_MODE fast_blank;
    OS_EVENT *fast_blank_sem;

} f_display;



/******************************************
 *
 * Global Variables
 *
 ******************************************/



/******************************************
 *
 * Static local functions
 *
 ******************************************/

static void f_UpdateWindow(CC_RENDER_WINDOW *wnd, int wndID);
static void f_PaintWindow(CC_RENDER_WINDOW *wnd, int wndID);
static void f_CalcWindowCoords(int wndID, CC_RENDER_WINDOW *wnd, SHORT *x, SHORT *y, SHORT *w, SHORT *h);
static void f_ResetZOrder(CC_DISPLAY_WINDOW *dwnd);
static void f_CloseWindow(CC_DISPLAY_WINDOW *dwnd);
static CCIFRET f_wndIDfromHandle(CCIF_WINDOW_HANDLE hWindow, int * idx);
static void f_UpdateObscured(void);


/******************************************
 *
 * API
 *
 ******************************************/


/****************************************************************************
 *
 *  Function Name : ccDisplayInit
 *  Description   : Initialises the display for CC.  This function
 *                  must be called once at initialisation time.
 *
 *  Arguments In  : 
 *                   
 *  Modifies      : 
 *  Returns       : OK      Initialisation success
 *                  ERROR   Unspecified error during initialisation.
 *    
 ******************************************************************************/
STATUS ccDisplayInit(void)
{
    STATUS ret = OK;
    LONG dvError;

    /* First time init? */
    if (GetCCIfBridge(CCIF_GET_CLIENT_HANDLE)->GetClientHandle() == 0)
    {
        ret = GetCCIfBridge(CCIF_INITIALISE)->Initialise();
        if (ret == OK)
        {
            dvError = GetCCIfBridge(CCIF_CONNECT_APPLICATION)->ConnectApplication();
            if (dvError != ERR_CCIF_OK)
            {
                CC_DBG((MW_LOG_ERROR, __FILE__, "ccDisplayInit", __LINE__,
                        "ERROR - failed to connect to renderer - errcode = %d", dvError));
                ret = ERROR;
            }

			/* Prashanth */
            /*ret = SVM_EnableFrameTick(TRUE, closed_caption_ticks);*/
            if (ret != OK)
            {
                CC_DBG((MW_LOG_NOTICE, __FILE__, "ccDisplayInit", __LINE__,
                        "HDIEnableFrameTick(TRUE) returned = %d", ret));
            }
        }
        else
        {
            CC_DBG((MW_LOG_WARNING, __FILE__, "ccDisplayInit", __LINE__,
                    "caVinciInit(): returned ERROR"));
            ret = ERROR;
        }
    }

    return ret;
}


/****************************************************************************
 *
 *  Function Name : CCS_FrameSyncEventNotify
 *  Description   : Provides the essential clock tick to CC for display
 *                  processing.  This function must be called on every
 *                  frame sync clock pulse.
 *                  
 *                  It is possible for this function to be called from within
 *                  an ISR context and is therefore designed to be ISR safe.
 *
 *  Arguments In  : 
 *                  
 *                   
 *  Modifies      : 
 *  Returns       : 
 *    
 ******************************************************************************/
void CCS_FrameSyncEventNotify(void)
{
    if (f_display.display_sync_sem)
    {
        /* Post semaphore to start execution in f_ccDisplayTask */
        OS_STATUS status = OSSemPost(f_display.display_sync_sem);

        if (status != OS_NO_ERR)
        {
            CC_DBG((MW_LOG_NOTICE, __FILE__, "CCS_FrameSyncEventNotify", __LINE__,
                    "OSSemPost failed code 0x%04x", status));
        }
    }
}


#ifdef CLOSED_CAPTIONING_DEBUG      /* CC debug support */
#include "gfxwrap.h"
#include "apievent.h"
#include "cctypes.h"
#include "decoder.h"
#include "control.h"
#include "ccdecod.h"

#include "type.h" 
#include "xtype.h"
#include "tv_core.h"
#include "apitype.h"
#include "apisienq.h"
#include "ucos.h" 
#include "coretask.h"
#include "hditype.h"
#include "hdiscart.h"
#include "hdidemux.h"
#include "hx_vcr.h"
#include "hdievent.h"
#include "apisvm.h"
#include "database.h"
#include "xt_t048.h"
#include "sienq.h"
#include "\Core_4_2\servmon\code\svmcmpnt.h"
#include "xconn.h"
#include "dbmevent.h"
#include "\Core_4_2\servmon\code\intevent.h"
#include "\Core_4_2\servmon\code\svmxconn.h"
#include "ca_core.h"
#include "\Core_4_2\servmon\code\res_mang.h"
#include "\Core_4_2\servmon\code\compctrl.h"
#include "svmevent.h"
#include "dvb.h"
#include "xtvtypes.h"
#include "apigui.h"
#include "apicc.h"
#include "svmccaps.h"
#include "cc.h"
#include "apirtc.h"
#include "rtc.h"
#include "\Core_4_2\servmon\code\servctrl.h"
#include "sienq.h"


extern const unsigned char C70_1E1[125784];
extern const unsigned char C65_1E1[127368];
extern const unsigned char C73_201[125928];
extern const unsigned char C68_1F1[125784];
extern const unsigned char C72_1F1[125856];


unsigned char const *f_TestData = 0;
static ULONG f_TestDataLength = 0;
static ULONG f_TestDataPosition = 0;

BOOLEAN g_VideoUserDataFeedEnabled = FALSE;

static ULONG f_LastKey = 0;
static UBYTE f_PlaybackSpeedKeys[3];
static UBYTE f_PlaybackSpeedKeysReceived = 0;
static int g_PlaybackSpeed = 100;

static void ccDebugManager(void)
{
    static int bStaticInit = 0;
    static ULONG count = 0;
    extern TAG f_hdi_tag[];
    static stCCS_CG_PenColourT pen_colour;
    ISO639 lang;
    static unsigned long srvCounter = 0;

    memcpy(lang.lang,"SPA",3);

    if (!bStaticInit && (f_hdi_tag[0] != 0))
    {
        /* DEBUG */
        stCCS_CG_WindowDefT stWindowDef;
        stCCS_CG_PenColourT pen_colour;
        HDI_STATUS status;
        int i;
        extern MODULE closed_caption_module;
        MODULE *self = & closed_caption_module;
        XCONNECTION xconn = self->pdc->cons.pcc->xconnection;
        
        OSTimeDly(2000);
        /* ccSetAllowablePaletteEntries(1, 255); */
        APICCaptionSelectionMode(CC_SELECT_BY_DTVLA_LANG);
        APIEnableClosedCaptioningInsertion(xconn, TRUE);
        APICCaptionDisplayEnable(TRUE, 0);
        APICCaptionLangPreference(CC_LANG_PREF2,lang,CC_EASY_READ_OFF);

        /*status = HDIEnableVideoUserDataXt(0, VIDEO_USER_DATA_3, TRUE);*/
        CC_DBG((MW_LOG_DEBUG, __FILE__, "ccDebugManager", __LINE__,
                "HDIEnableVideoUserDataXt(0, VIDEO_USER_DATA_3, FALSE) returned 0x%04x", status));
        
        OSTimeDly(500);
        
        CC_DBG((MW_LOG_DEBUG, __FILE__, "ccDebugManager", __LINE__,
                "TEST:Artificial window creation"));
        if (0)
/*      for (i = 0; i < 8; i++) */
/*      for (i = 0; i < 1; i++) */
        {
            stWindowDef.ubWindowIdentifier = i;
            stWindowDef.ubPriority = i;
            stWindowDef.ubAnchorPointId = 0;
            stWindowDef.bUseRelativeCoordinates = 1;
            stWindowDef.ubAnchorVerticalPosition = i*10;
            stWindowDef.ubAnchorHorizontalPosition = i*10;
            stWindowDef.ubRowCount = i;
            stWindowDef.ubColumnCount = 10;
            stWindowDef.bRowLocked = 1;
            stWindowDef.bColumnLocked = 1;
            stWindowDef.bVisible = 1;
            stWindowDef.ubWindowStyleId = 0;
            stWindowDef.ubPenStyleId = 0;
            NDS2_ClientGraphics_CreateWindow(&stWindowDef);
            pen_colour.ubBackgroundColor = CC_COLOR_RED + i * 3;
            pen_colour.ubBackgroundOpacity = oSolid;
            pen_colour.ubForegroundColor = CC_COLOR_BLUE + i * 2;
            pen_colour.ubForegroundOpacity = oFlash;
            pen_colour.ubEdgeColor = CC_COLOR_RED;
            NDS2_ClientGraphics_SetPenColor(&pen_colour);
            NDS2_ClientGraphics_RenderCharacter('H');
            NDS2_ClientGraphics_RenderCharacter('e');
            NDS2_ClientGraphics_RenderCharacter('l');
            NDS2_ClientGraphics_RenderCharacter('l');
            NDS2_ClientGraphics_RenderCharacter('o');
            NDS2_ClientGraphics_RenderCharacter(' ');
            NDS2_ClientGraphics_RenderCharacter('W');
            NDS2_ClientGraphics_RenderCharacter('o');
            NDS2_ClientGraphics_RenderCharacter('r');
            NDS2_ClientGraphics_RenderCharacter('l');
            NDS2_ClientGraphics_RenderCharacter('d');
        }

        /* Force test data to run after boot */
        /* f_TestData = C65_1E1; */
        /* f_TestDataLength = sizeof(C65_1E1); */
        
        bStaticInit = 1;
    }
    if (0) /* (bStaticInit == 1) */
    {
        if ((++count % 72) == 0)
        {
            if ((count % 144) == 0)
            {
                pen_colour.ubBackgroundColor = CC_COLOR_RED;
                pen_colour.ubBackgroundOpacity = oSolid;
                pen_colour.ubForegroundColor = CC_COLOR_BLUE;
                pen_colour.ubForegroundOpacity = oFlash;
                pen_colour.ubEdgeColor = CC_COLOR_RED;
                NDS2_ClientGraphics_SetPenColor(&pen_colour);
                NDS2_ClientGraphics_RenderCharacter('\r');
                NDS2_ClientGraphics_RenderCharacter('C');
                NDS2_ClientGraphics_RenderCharacter('a');
                NDS2_ClientGraphics_RenderCharacter('p');
                NDS2_ClientGraphics_RenderCharacter('t');
                NDS2_ClientGraphics_RenderCharacter('i');
                NDS2_ClientGraphics_RenderCharacter('o');
                NDS2_ClientGraphics_RenderCharacter('n');
                NDS2_ClientGraphics_RenderCharacter('s');
            }
            else
            {
                pen_colour.ubBackgroundColor = CC_COLOR_GREEN;
                pen_colour.ubBackgroundOpacity = oSolid;
                pen_colour.ubForegroundColor = CC_COLOR_YELLOW;
                pen_colour.ubForegroundOpacity = oSolid;
                pen_colour.ubEdgeColor = CC_COLOR_RED;
                pen_colour.ubForegroundOpacity = oSolid;
                NDS2_ClientGraphics_SetPenColor(&pen_colour);
                NDS2_ClientGraphics_RenderCharacter('\r');
                NDS2_ClientGraphics_RenderCharacter('T');
                NDS2_ClientGraphics_RenderCharacter('e');
                NDS2_ClientGraphics_RenderCharacter('s');
                NDS2_ClientGraphics_RenderCharacter('t');
                NDS2_ClientGraphics_RenderCharacter(' ');
                NDS2_ClientGraphics_RenderCharacter('l');
                NDS2_ClientGraphics_RenderCharacter('i');
                NDS2_ClientGraphics_RenderCharacter('n');
                NDS2_ClientGraphics_RenderCharacter('e');
            }
        }
    }
    
/* Service Change Test */
/*
    if((srvCounter++ % 250) == 0)
    {
        static srvChgCounter = 0;

        switch(++srvChgCounter)
        {
            case 0:
            memcpy(lang.lang,"ENG",3);
            break;
            
            case 1:
            memcpy(lang.lang,"SPA",3);
            break;
            
            case 2:
            memcpy(lang.lang,"POR",3);
            break;
            
            case 3:
            memcpy(lang.lang,"OLA",3);
            srvChgCounter = 0;
            break;
        }

        APICCaptionLangPreference(CC_LANG_PREF2,lang,CC_EASY_READ_OFF);
    }
*/    


#if 1
    /************************
    * Test data packet feed.
    ************************/

    if (f_TestData)
    {
        static UBYTE ATSC_user_data_header[] = 
        {
            0x00, 0x00, 0x01, 0xB2,
            0x47, 0x41, 0x39, 0x34, 0x03
        };


        static UBYTE dummy_pict_coding_extns[] =
        {
            0x00, 0x00, 0x01, 0xB5,    /* extension_start_code 32 bslbf */
            0x8F,                      /* extension_start_code_identifier 4 uimsbf */
                                       /* f_code[0][0] (forward horizontal) 4 uimsbf */
            0xFF,                      /* f_code[0][1] (forward vertical) 4 uimsbf */
                                       /* f_code[1][0] (backward horizontal) 4 uimsbf */
            0xF1,                      /* f_code[1][1] (backward vertical) 4 uimsbf */
                                       /* intra_dc_precision 2 uimsbf */
                                       /* ##picture_structure 2 uimsbf */
                                                /* 1 = 608 FIELD TOP */
                                                /* 2 = 608 FIELD BOTTOM */
                                                /* 3 = PROGRESSIVE FRAME */
            0x00,                      /* ##top_field_first 1 uimsbf */
                                       /* frame_pred_frame_dct 1 uimsbf */
                                       /* concealment_motion_vectors 1 uimsbf */
                                       /* q_scale_type 1 uimsbf */
                                       /* intra_vlc_format 1 uimsbf */
                                       /* alternate_scan 1 uimsbf */
                                       /* ##repeat_first_field 1 uimsbf */
                                       /* chroma_420_type 1 uimsbf */
            0x00                       /* progressive_frame 1 uimsbf */
                                       /* composite_display_flag 1 uimsbf */
        };
        static ULONG counter = 0;
        static ULONG counter_last_100_step = 0;
        static ULONG counter_last_100_feed_count = 0;
        static ULONG counter_last_100_modulo = 0;
        counter++;
        if (counter / 100 != counter_last_100_step)
        {
            counter_last_100_step = counter / 100;
            counter_last_100_feed_count = 0;
        }
        counter_last_100_modulo = counter % 100;
        if ((counter_last_100_modulo * g_PlaybackSpeed) / 99 > counter_last_100_feed_count)
        if (f_TestDataPosition + 4 < f_TestDataLength)
        {
            ULONG i;
            counter_last_100_feed_count++;

            for (i = f_TestDataPosition + 1; i + 4 < f_TestDataLength; i++)
            {
                if ((f_TestData[i] == 0x00)
                    && (f_TestData[i + 1] == 0x00)
                    && (f_TestData[i + 2] == 0x01)
                    && (f_TestData[i + 3] == 0xB2))
                {
                    static VIDEO_USER_DATA_BUFFER data_buffer;
                    HDI_STATUS rv = 0;
                
                    rv = CORERequestVideoUserDataTransferXt(0, 
                        VIDEO_USER_DATA_3, 
                        sizeof(dummy_pict_coding_extns),
                        (USHORT)(i - f_TestDataPosition), 
                        &data_buffer);
                

                    if (rv == 0)
                    {
                        int x;
                        CC_DBG((MW_LOG_DEBUG, __FILE__, "ccDebugManager", __LINE__,
                                "Packet feed %d bytes", i - f_TestDataPosition));

                        /* copy in user data */
                        memcpy(data_buffer.user_data.write_p, f_TestData + f_TestDataPosition, data_buffer.user_data.main_transfer_size);
                        if (data_buffer.user_data.additional_transfer_size > 0)
                        {
                            memcpy(data_buffer.user_data.buffer_start_p, f_TestData + f_TestDataPosition + data_buffer.user_data.main_transfer_size, data_buffer.user_data.additional_transfer_size);
                        }

                        /* Copy extension data into transfer buffers */
                        memcpy(data_buffer.pict_coding_ext.write_p, dummy_pict_coding_extns, data_buffer.pict_coding_ext.main_transfer_size);
                        if (data_buffer.pict_coding_ext.additional_transfer_size > 0)
                        {
                            memcpy(data_buffer.pict_coding_ext.buffer_start_p, &(dummy_pict_coding_extns[data_buffer.pict_coding_ext.main_transfer_size]), data_buffer.pict_coding_ext.additional_transfer_size);
                        }

                    }
                    else
                    {
                        CC_DBG((MW_LOG_DEBUG, __FILE__, "ccDebugManager", __LINE__,
                                "Missed CORERequestVideoUserDataTransferXt ec=0x%08x", rv));
                    }

                    /* call stack to say data is ready and complete transactions */
                    COREVideoUserDataTransferredXt(0, VIDEO_USER_DATA_3);
                    break;
                }
            }
            f_TestDataPosition = i;
        }

        if (f_TestDataPosition + 4 >= f_TestDataLength)
        {
            f_TestDataPosition = 0;
            /* f_TestData = 0; */
        }
    }
#endif  /* Packet feed debug */
}
#endif /* CLOSED_CAPTIONING_DEBUG */


/****************************************************************************
 *
 *  Function Name : ccDisplayTask
 *  Description   : The CC display task waits for frame sync display events
 *                  before checking the CC state for rendering actions
 *                  and updating the OSD graphics display.
 *
 *  Arguments In  : pdata       Not used.
 *                  
 *                   
 *  Modifies      : CC state flags and OSD graphics display.
 *  Returns       : Never
 *    
 ******************************************************************************/
void ccDisplayTask(void *pdata)
{
    UBYTE ubError;
    SHORT i; 
    UBYTE err;
    CCS_DecoderCaptionServiceTypeT tServiceType;
    UBYTE                          ubServiceId;

    /* pend on task_sync_sem to ensure synchronisation with all core tasks */
    OSSemPend(task_sync_sem, 0,  &err);
    (void)OSSemPost(task_sync_sem);
    
    CC_DBG((MW_LOG_DEBUG, __FILE__, "ccDisplayTask", __LINE__,
            "f_ccDisplayTask() running"));

    (void)pdata;    /* For LINT */

    /* Create the semaphore already locked. */
    f_display.display_sync_sem = OSSemCreate(0);
    f_display.fast_blank_sem = OSSemCreate(0);

    for (;;)
    {
        OSSemPend(f_display.display_sync_sem, CC_DISP_SEM_TIMEOUT, &ubError);

#ifdef CLOSED_CAPTIONING_DEBUG
        ccDebugManager();
#endif /* CLOSED_CAPTIONING_DEBUG */

        /* Increment the flash phase count */
        if (++f_display.flash_divide_counter >= FLASH_DIVIDER)
        {
            f_display.flash_divide_counter = 0;
            f_display.bFlashed ^= 1;
        }

        switch (f_display.fast_blank)
        {
        case eFAST_BLANK_ON:
            /* Nothing to do here.  The display is already blanked. */
            continue;

        case eFAST_BLANK_REQUEST:
            /* Close all windows and signal back that blanking is complete. */
            GetCCIfBridge(CCIF_BEGIN_UPDATE)->BeginUpdate(GetCCIfBridge(CCIF_GET_CLIENT_HANDLE)->GetClientHandle());
            for (i = 0; i < CC_MAX_WINDOWS; i++)
            {
                f_CloseWindow(&f_display.windows[i]);
            }
            GetCCIfBridge(CCIF_FINISH_UPDATE)->FinishUpdate(GetCCIfBridge(CCIF_GET_CLIENT_HANDLE)->GetClientHandle());
            f_display.fast_blank = eFAST_BLANK_ON;
            (void)OSSemPost(f_display.fast_blank_sem);
            continue;

        case eFAST_BLANK_OFF:
        default:
            /* Continue on */
            break;
        }

        /* Gain exclusive access to the render storage */
        f_display.render_store = ccRenderGetStorage();

        if (f_display.render_store != NULL)
        {
            /* New render sequence number? 
             * OR 
             * Does the render store contain flashing rows and 
             * we are at a flash transition? */
            if ((f_display.last_sequence != f_display.render_store->sequence)
                || ((f_display.render_store->contents & CC_CONTENTS_FLASH) && (f_display.bFlashed != f_display.bPreviousFlashed))
                || (f_display.render_store->contents & CC_CONTENTS_SCROLL))
            {
                if (f_display.last_obscured_sequence !=
                    f_display.render_store->obscured_sequence)
                {
                    /* The Renderer has changed the obscured sequence number. 
                       We need to Check to see if any windows are obscured by
                       higher priorty ones */

                    /* Get current service. Only do overlap checks for 708 CC */
                    (void) DecoderGetCaptionService(&tServiceType, &ubServiceId);
                    if (tServiceType == eCaptionServiceType_708)                
                    {
                    f_UpdateObscured();
                    f_display.last_obscured_sequence =
                    f_display.render_store->obscured_sequence;
                }
                }

                GetCCIfBridge(CCIF_BEGIN_UPDATE)->BeginUpdate(GetCCIfBridge(CCIF_GET_CLIENT_HANDLE)->GetClientHandle());

                /* Check all windows for display flags */
                for (i = 0; (i < CC_MAX_WINDOWS); i++)
                {
                    f_UpdateWindow(&f_display.render_store->windows[i], i);
                }

                GetCCIfBridge(CCIF_FINISH_UPDATE)->FinishUpdate(GetCCIfBridge(CCIF_GET_CLIENT_HANDLE)->GetClientHandle());
            }
        }

        /* Release exclusive access to the render storage */
        ccRenderReleaseStorage();

        /* Update the previous flash state */
        f_display.bPreviousFlashed = f_display.bFlashed;

        /* Update the render sequence number just displayed */
        f_display.last_sequence = f_display.render_store->sequence;
    }
}

/*****************************************************************************
 *
 *   CCIFRET f_wndIDfromHandle(CCIF_WINDOW_HANDLE hWindow, int *idx)
 *
 * Get the Window ID within the APP from a [c|d]aVinci Window handle
 *
 * PARAMS:
 *      hWindow     The graphics window handle
 *      idx         Return value ptr to the Window ID [index] within CC stack
 * Returns: 
 *      ERR_CCIF_OK if index retreived
 *
 *****************************************************************************/
 
CCIFRET f_wndIDfromHandle(CCIF_WINDOW_HANDLE hWindow, int *idx)
{
    int i = 0;
    CCIFRET rv = ERR_CCIF_FAILED;
    for (i = 0; i < CC_MAX_WINDOWS; i ++)
    {
        if (f_display.windows[i].hWindow == hWindow)
        {
            if (idx != NULL)
            {
                *idx = i;
                rv = ERR_CCIF_OK;
            }
            break;
        }
    }
    return rv;
}

/*****************************************************************************/
static void f_CloseWindow(CC_DISPLAY_WINDOW *dwnd)
{
    /* Does the window handle exist? */
    if (dwnd->hWindow != 0)
    {
        (void)GetCCIfBridge(CCIF_DESTROY_WINDOW)->DestroyWindow(GetCCIfBridge(CCIF_GET_CLIENT_HANDLE)->GetClientHandle(), 
            &dwnd->hWindow);
        dwnd->hWindow = 0;
        dwnd->visible = 0;
        (void)memset(&dwnd->row_info_cache[0], 0, sizeof(dwnd->row_info_cache));
    }
}

/*****************************************************************************/
static void f_UpdateWindow(CC_RENDER_WINDOW *wnd, int wndID)
{
    LONG dvError = ERR_CCIF_OK;
    SHORT x, y, w, h;
    CC_DISPLAY_WINDOW *dwnd = &f_display.windows[wndID];
    BOOLEAN reallyVisible;

    /*******************************/
    /* Is this window NOT defined? */
    if (wnd->is_defined == 0)
    {
        f_CloseWindow(dwnd);
    }
    else /* Window is defined */
    {
        f_display.full_draw = GetCCIfBridge(CCIF_FULL_DRAW)->FullDraw();

        if ((wnd->visible == TRUE) && (dwnd->obscured == CC_UNOBSCURED))
        {
            reallyVisible = TRUE;
        }
        else
        {
            reallyVisible = FALSE;
        }
        
        /**********************************/
        /* Is the window not yet created? */
        if (dwnd->hWindow == 0)
        {
            f_CalcWindowCoords(wndID, 
                                wnd, 
                                &dwnd->x, 
                                &dwnd->y, 
                                &dwnd->w, 
                                &dwnd->h);
            dvError = GetCCIfBridge(CCIF_CREATE_WINDOW)->CreateWindow(GetCCIfBridge(CCIF_GET_CLIENT_HANDLE)->GetClientHandle(),
                                            0,  /* parent wnd */
                                            dwnd->x, 
                                            dwnd->y, 
                                            dwnd->w, 
                                            dwnd->h,
                                            0UL, wndID,
                                            &dwnd->hWindow );
            if (dvError == ERR_CCIF_OK)
            {
                /* Store the window priority */
                dwnd->priority = wnd->priority;
                CC_DBG((MW_LOG_OTHER, __FILE__, "f_UpdateWindow", __LINE__,
                        "*** ccdisp: created window with priority = %d", wnd->priority));

                /* Insert into the z-order, based on the window priority */
                if (dwnd->priority > 0)
                {
                    f_ResetZOrder(dwnd);
                }

                /* Immediately hide the window if flagged as hidden */
                if (reallyVisible == FALSE)
                {
                    (void)GetCCIfBridge(CCIF_HIDE_WINDOW)->HideWindow(GetCCIfBridge(CCIF_GET_CLIENT_HANDLE)->GetClientHandle(),
                        dwnd->hWindow);
                }
                else
                {
                    (void)GetCCIfBridge(CCIF_SHOW_WINDOW)->ShowWindow(GetCCIfBridge(CCIF_GET_CLIENT_HANDLE)->GetClientHandle(),
                        dwnd->hWindow);
                }

                f_display.full_draw = dwnd->visible = reallyVisible;
            }
        }
        /*****************************/
        /* Window visibility change? */
        else if (dwnd->visible != reallyVisible)
        {
            if (reallyVisible == TRUE)
            {
                (void)GetCCIfBridge(CCIF_SHOW_WINDOW)->ShowWindow(GetCCIfBridge(CCIF_GET_CLIENT_HANDLE)->GetClientHandle(), 
                    dwnd->hWindow); 
                f_display.full_draw = TRUE;
            }
            else
            {
                (void)GetCCIfBridge(CCIF_HIDE_WINDOW)->HideWindow(GetCCIfBridge(CCIF_GET_CLIENT_HANDLE)->GetClientHandle(), 
                    dwnd->hWindow); 
            }

            dwnd->visible = reallyVisible;
        }

        if (dvError == ERR_CCIF_OK)
        {
            /**************************/
            /* Process scroll offsets */
            if (wnd->scroll_flag)
            {
                CC_RENDER_ROW *top_row = wnd->first_row;
                CC_RENDER_ROW *bottom_row = wnd->last_row;

                /* If the top row has changed, always reset the scroll offset */
                if (dwnd->scroll_row_unique_id != top_row->unique_id)
                {
                    dwnd->top_scroll_offset = 0;
                    dwnd->bottom_scroll_offset = 0;
                    dwnd->scroll_row_unique_id = top_row->unique_id;
                    f_display.full_draw = TRUE;
                }

                /* Increment the top scroll offset if possible */
                if (dwnd->top_scroll_offset < top_row->attr->height)
                {
                    dwnd->top_scroll_offset += top_row->attr->scroll_increment;

                    if (dwnd->top_scroll_offset > top_row->attr->height)
                    {
                        dwnd->top_scroll_offset = top_row->attr->height;
                    }
                    f_display.full_draw = TRUE;
                }

                /* Increment the bottom scroll offset if possible */
                if (dwnd->bottom_scroll_offset < bottom_row->attr->height)
                {
                    dwnd->bottom_scroll_offset += bottom_row->attr->scroll_increment;

                    if (dwnd->bottom_scroll_offset > bottom_row->attr->height)
                    {
                        dwnd->bottom_scroll_offset = bottom_row->attr->height;
                    }
                    f_display.full_draw = TRUE;
                }
            }
            

            /*****************************************/
            /* Has the window position/size changed? */
            f_CalcWindowCoords(wndID, wnd, &x, &y, &w, &h);
            if ((x != dwnd->x)
                || (y != dwnd->y)
                || (w != dwnd->w)
                || (h != dwnd->h))
            {
                /* If the width changes, then stop any scroll operation */
                if ((dwnd->w != w) 
                    && (wnd->scroll_flag == TRUE) 
                    && (dwnd->top_scroll_offset != wnd->first_row->attr->height))
                {
                    dwnd->top_scroll_offset = wnd->first_row->attr->height;

                    /* The coords must be recalculated after this */
                    f_CalcWindowCoords(wndID, wnd, &x, &y, &w, &h);
                }
                dwnd->x = x;
                dwnd->y = y;
                dwnd->w = w;
                dwnd->h = h;
                (void)GetCCIfBridge(CCIF_MOVE_WINDOW)->MoveWindow(GetCCIfBridge(CCIF_GET_CLIENT_HANDLE)->GetClientHandle(), 
                                    dwnd->hWindow,
                                    x, y, w, h);
                f_display.full_draw = TRUE;
            }

            /* Has the window priority changed? */
            if (dwnd->priority != wnd->priority)
            {
                dwnd->priority = wnd->priority;
                f_ResetZOrder(dwnd);
            }

            /* Have we flagged a full draw of the window 
             * (just created or made visible) */
            if ((f_display.full_draw == TRUE) 
                || ((wnd->contains_flashing == TRUE) && (f_display.bFlashed != f_display.bPreviousFlashed))
                || (((wnd->draw_flags & CC_DRAW_ROW) == CC_DRAW_ROW) && (f_display.last_sequence != f_display.render_store->sequence)))
            {
                f_PaintWindow(wnd, wndID);
            }
        }
    }
}


/*****************************************************************************/
/* Resets the Z-order position of the specified display window. */
static void f_ResetZOrder(CC_DISPLAY_WINDOW *dwnd)
{
    LONG dvError;
    CCIF_WINDOW_HANDLE w, wnd_after = 0;
    int idx;

    dvError = GetCCIfBridge(CCIF_GET_FIRST_WINDOW)->GetFirstWindow(GetCCIfBridge(CCIF_GET_CLIENT_HANDLE)->GetClientHandle(), &w);
    while ((dvError == 0) && (w != 0))
    {
        if (w != dwnd->hWindow)
        {
            /* Get the index number of the display window array element */
            dvError= f_wndIDfromHandle(w, &idx);

            if ((dvError == ERR_CCIF_OK) && (f_display.windows[idx].priority >= dwnd->priority))
            {
                break;
            }

            wnd_after = w;
        }
        dvError = GetCCIfBridge(CCIF_GET_NEXT_WINDOW)->GetNextWindow(GetCCIfBridge(CCIF_GET_CLIENT_HANDLE)->GetClientHandle(), w, &w);
    }

    if (wnd_after != 0)
    {
        (void)GetCCIfBridge(CCIF_SET_Z_ORDER)->SetZOrder(GetCCIfBridge(CCIF_GET_CLIENT_HANDLE)->GetClientHandle(), 
            dwnd->hWindow, 
            wnd_after, CCIF_Z_ORDER_AFTER);
    }
    else
    {
        (void)GetCCIfBridge(CCIF_SET_Z_ORDER)->SetZOrder(GetCCIfBridge(CCIF_GET_CLIENT_HANDLE)->GetClientHandle(), 
            dwnd->hWindow, 
            0, CCIF_Z_ORDER_TOP);
    }
}


/*****************************************************************************/
/* Paints the specified window to the display */
static void f_PaintWindow(CC_RENDER_WINDOW *wnd, int wndID)
{
    CC_DISPLAY_WINDOW *dwnd = &f_display.windows[wndID];
    int i;
    LONG dvError;
    CCIF_CANVAS_HANDLE canvas;
    CCIF_LONG x, y, w, h;
    LONG current_top = 0;
    CC_RENDER_ROW *render_row = wnd->first_row;
    UBYTE *pBitmap;
    UBYTE this_top_offset;
    UBYTE this_bottom_offset;


    /******************/
    /* Paint all rows */
    dvError = GetCCIfBridge(CCIF_BEGIN_PAINT)->BeginPaint(GetCCIfBridge(CCIF_GET_CLIENT_HANDLE)->GetClientHandle(), 
        dwnd->hWindow, 
        &canvas, 
        &x, &y, &w, &h ); 
    if (dvError == ERR_CCIF_OK)
    {
        /* Loop all render rows and copy to window bitmap */
        for (i = 0; i < wnd->render_row_count; i++, render_row = render_row->next)
        {
            if (render_row == 0)
            {
                CC_DBG((MW_LOG_DEBUG, __FILE__, "f_PaintWindow", __LINE__,
                        "*** f_PaintWindow missing CC_RENDER_ROW %d", i));
                break;
            }

            /* Check for scroll offset */
            if ((wnd->scroll_flag == TRUE) && (i == 0))
            {
                /* Completely scrolled out of sight? */
                if (dwnd->top_scroll_offset >= render_row->attr->height)
                {
                    /* Ignore this row */
                    continue;
                }
                this_top_offset = dwnd->top_scroll_offset;
                this_bottom_offset = 0;
            }
            else if ((wnd->scroll_flag == TRUE) && (i == wnd->render_row_count - 1))
            {
                this_top_offset = 0;
                this_bottom_offset = render_row->attr->height - dwnd->bottom_scroll_offset;
            }
            else
            {
                this_top_offset = 0;
                this_bottom_offset = 0;
            }

            /* Choose which bitmap to display if flashing */
            if ((render_row->pBitmapFlash != 0) && (f_display.bFlashed == TRUE))
            {
                pBitmap = render_row->pBitmapFlash;
            }
            else
            {
                pBitmap = render_row->pBitmap;
            }

            if ((pBitmap != 0) 
                && ((f_display.full_draw == TRUE)
                    || (dwnd->row_info_cache[i].sequence != render_row->sequence)
                    || ((f_display.bFlashed != f_display.bPreviousFlashed) && (render_row->pBitmapFlash != 0))))
            {

                /* Blit to the window canvas */
                (void)GetCCIfBridge(CCIF_BLIT_PALETTE_IMAGE_DATA_2D)->BlitPaletteImageData2D( 
                    GetCCIfBridge(CCIF_GET_CLIENT_HANDLE)->GetClientHandle(), 
                    canvas, 
                    0, 
                    current_top, 
                    (LONG)render_row->width, 
                    current_top + (LONG)render_row->attr->height - (LONG)this_top_offset - (LONG)this_bottom_offset, 
                    pBitmap + ((render_row->attr->top + this_top_offset) * render_row->width), 
                    (ULONG)render_row->width, 
                    (ULONG)render_row->width, 
                    (ULONG)render_row->attr->height - (ULONG)this_top_offset - (ULONG)this_bottom_offset, 
                    0, 
                    0); 

                /* If the row height has changed since the last time, force
                 * all remaining rows to be painted too. */
                if ((f_display.full_draw == FALSE)
                    && (dwnd->row_info_cache[i].height != render_row->attr->height))
                {
                    f_display.full_draw = TRUE;
                }

                /* Cache the row's info for optimised painting next time */
                dwnd->row_info_cache[i].sequence = render_row->sequence;
                dwnd->row_info_cache[i].height = render_row->attr->height;
            }

            current_top += (LONG)render_row->attr->height - (LONG)this_top_offset;
        }

        (void)GetCCIfBridge(CCIF_END_PAINT)->EndPaint(GetCCIfBridge(CCIF_GET_CLIENT_HANDLE)->GetClientHandle(), 
            dwnd->hWindow);
    }
}


/*****************************************************************************/
static void f_CalcWindowCoords(int wndID, CC_RENDER_WINDOW *wnd, SHORT *px, SHORT *py, SHORT *pw, SHORT *ph)
{
    CC_DISPLAY_WINDOW *dwnd = &f_display.windows[wndID];
    int i;
    CC_RENDER_ROW *render_row = wnd->first_row;
    SHORT x = 0, y = 0, w = 0, h = 0;

    /* WIDTH: Calculate the window width */
    w = (SHORT)wnd->width;

    /* HEIGHT: Calculate the window height, based on the number of rows displayed */
    for (i = 0; (i < wnd->render_row_count) && (render_row != 0); i++)
    {
        if (wnd->scroll_flag == TRUE)
        {
            if (i == 0)
            {
                h += (SHORT)render_row->attr->height - (SHORT)dwnd->top_scroll_offset;
            }
            else if (i + 1 == wnd->render_row_count)
            {
                h += (SHORT)dwnd->bottom_scroll_offset;
            }
            else
            {
                h += (SHORT)render_row->attr->height;
            }
        }
        else
        {
            h += (SHORT)render_row->attr->height;
        }
        render_row = render_row->next;
    }


    /*
     * compute COLUMN X of upper left corner of window
     */
    switch ( wnd->anchor_point )
    {
    case ap_0_UpperLeft :
    case ap_3_MidLeft :
    case ap_6_LowerLeft :
    default:
        x = wnd->anchor_x;
        break;

    case ap_1_UpperCenter :
    case ap_4_MidCenter :
    case ap_7_LowerCenter :
        x = wnd->anchor_x - (w / 2);
        break;

    case ap_2_UpperRight :
    case ap_5_MidRight :
    case ap_8_LowerRight :
        x = wnd->anchor_x - w;
        break;
    }

    /*
     * compute ROW Y of upper left corner of window
     */
    switch ( wnd->anchor_point )
    {
    case ap_0_UpperLeft :
    case ap_1_UpperCenter :
    case ap_2_UpperRight :
    default:
        y = wnd->anchor_y;
        break;

    case ap_3_MidLeft :
    case ap_4_MidCenter :
    case ap_5_MidRight :
        y = wnd->anchor_y - (h / 2);
        break;

    case ap_6_LowerLeft :
    case ap_7_LowerCenter :
    case ap_8_LowerRight :
        y = wnd->anchor_y - h;
        break;
    }

    /* Move the window if outside of the safe area. */
    if (x < SAFE_X)
    {
        x = SAFE_X;
    }
    else if ((x + w) > (SAFE_X + SAFE_W))
    {
        x = (SAFE_X + SAFE_W) - w;
        /* If this happens, just trap the problem, the CC will extend the screen... */
        if (x < SAFE_X)
        {
            x = SAFE_X;
        }
    }
    if (y < SAFE_Y)
    {
        y = SAFE_Y;
    }
    else if ((y + h) > (SAFE_Y + SAFE_H))
    {
        y = (SAFE_Y + SAFE_H) - h;
        /* If this happens, just trap the problem, the CC will extend the screen... */
        if (y < SAFE_Y)
        {
            y = SAFE_Y;
        }
    }

#ifndef CAPTIONS_DTVLA_USED /* for DTVLA, this would add junk pixels to end of line */
    /* Add margins left and right margins to improve legibility. */
    w += 2 * CC_TEXT_X_MARGIN;
    x -= CC_TEXT_X_MARGIN;
#endif

    *ph = h;
    *pw = w;
    *px = x;
    *py = y;
    
}


/****************************************************************************
 *
 *  Function Name : ccDisplayFastBlank
 *  Description   : Blanks the display as soon as possible.  This function
 *                  sets an internal flag inside the display task which
 *                  blanks the screen at teh next frame sync. 
 *                  This function does not return until the screen has been
 *                  blanked.
 *
 *  Arguments In  : bEnabled    FALSE if synchronous fast blanking is to be
 *                              performed.
 *                              TRUE if the display is being re-enabled.
 *
 *  Modifies      : 
 *
 *  Returns       : 
 *    
 ******************************************************************************/
void ccDisplayFastBlank(BOOLEAN bEnabled)
{
    UBYTE ubError;

    if (bEnabled == FALSE)
    {
        f_display.fast_blank = eFAST_BLANK_REQUEST;

        /* Wait for the blanking to be signalled back */
        OSSemPend(f_display.fast_blank_sem, 100, &ubError);
    }
    else
    {
        f_display.fast_blank = eFAST_BLANK_OFF;
    }
}


#ifdef CAPTIONS_DTVLA_USED
/****************************************************************************
 *
 *  Function Name : ccDisplayRedrawFullScreen
 *  Description   : Forces the whole screen to be redrawn.  This function
 *                  calls a new caVinci function, added to force a full
 *                  screen redraw. 
 *
 *
 *  Modifies      : 
 *
 *  Returns       : 
 *    
 ******************************************************************************/
void ccDisplayRedrawFullScreen(void)
{
    LONG dvError;
    dvError = caVinci_ForceUpdateFullScreen(GetCCIfBridge(CCIF_GET_CLIENT_HANDLE)->GetClientHandle());
    if(dvError != ERR_CAVINCI_OK)
    {
        CC_DBG((MW_LOG_DEBUG, __FILE__, "ccDisplayRedrawFullScreen", __LINE__,
                "caVinci_ForceUpdateFullScreen returned %u", dvError));
    }
}
#endif


/*****************************************************************************/
/* Checks whether two windows intersect each other */
static BOOLEAN f_Intersects(int w1, int w2)
{
    BOOLEAN intersect = FALSE;
    SHORT w1x, w1y, w1w, w1h;
    SHORT w2x, w2y, w2w, w2h;
    SHORT ix, iy, iw, ih;       /* Coords of intersect rect */

    /* Work out the window coordinates */
    f_CalcWindowCoords(w1, &f_display.render_store->windows[w1],
                       &w1x, &w1y, &w1w, &w1h); 
    f_CalcWindowCoords(w2, &f_display.render_store->windows[w2],
                       &w2x, &w2y, &w2w, &w2h); 

    /* Check Y-dimension first, as they're more likely to be distinct there */
    if (w1y < w2y)
    {
        iy = w2y;
    }
    else
    {
        iy = w1y;
    }
    
    if ( (w1y + w1h) > (w2y + w2h))
    {
        ih = (w2y + w2h) - iy;
    }
    else
    {
        ih = (w1y + w1h) - iy;
    }

    if (ih > 0)
    {
        /* Windows intersect in the y dimension */
        if (w1x < w2x)
        {
            ix = w2x;
        }
        else
        {
            ix = w1x;
        }
    
        if ( (w1x + w1w) > (w2x + w2w) )
        {
            iw = (w2x + w2w) - ix;
        }
        else
        {
            iw = (w1x + w1w) - ix;
        }
    
        if (iw > 0)
        {
            /* Intersect in the x dimension too*/
            intersect = TRUE;
        }
    }
    
    return intersect;
}

/*****************************************************************************/
/* Determines if w1 is higher priority than w2, also considering creation time*/
static BOOLEAN f_HigherPriority(int w1, int w2)
{
    CC_RENDER_WINDOW * rwindows = f_display.render_store->windows;
    BOOLEAN result = FALSE;

    if (rwindows[w1].priority < rwindows[w2].priority)
    {
        /* w1 has higher (numerically lower) priority */
        result = TRUE;
    }
    else if (rwindows[w1].priority == rwindows[w2].priority)
    {
        /* Windows have same priority. Older window takes precedence */
        if ( ((LONG)rwindows[w2].serial - (LONG)rwindows[w1].serial) > 0)
        {
            /* W1 has lower window # => older => higher effective priority */
            result = TRUE;
        }
    }

    return result;
}


/*****************************************************************************/
/* Checks which windows are obscured by higher priority ones and updates them
**
** This algorithm runs through the windows in priority order.  My previous
** attempt naively compared each windo with every other window.  The problem
** with this was that windows could end up being marked as obscured if they
** were obscured by a window that was itself obscured. This is not correct, as
** in that case there would be no overlap at the higher priority window would
** not actually be displayed.
*/
static void f_UpdateObscured(void)
{
    CC_RENDER_WINDOW *  rwindows = f_display.render_store->windows;
    CC_DISPLAY_WINDOW * dwindows = f_display.windows;
    CC_OBSCURED_STATUS obscured;
    int i, count;
    int w;
    int wp;

    CC_DBG((MW_LOG_OTHER, __FILE__, "f_UpdateObscured", __LINE__,
            "*** Evalutating obscured windows ***"));
  
    /* Find out how many windows we have, and mark them as undetermined */
    count = 0;
    for (w = 0; w < CC_MAX_WINDOWS; w++)
    {
        if ( (rwindows[w].is_defined == TRUE)
             && (rwindows[w].visible == TRUE) )
        {
            dwindows[w].obscured = CC_UNDETERMINED;
            count++;
        }
    }

    for (i = 0; i < count; i++)
    {
        /* Find the highest priority unevaluated window */
        wp = INVALID_WINDOW;
        for (w = 0; w < CC_MAX_WINDOWS; w++)
        {
            if ( (rwindows[w].is_defined == TRUE)
                 && (rwindows[w].visible == TRUE) )
            {
                if (dwindows[w].obscured == CC_UNDETERMINED)
                {
                    if ( (wp == INVALID_WINDOW) || (f_HigherPriority(w, wp) == TRUE) )
                    {
                        /* Highest so far. Remember this one */
                        wp = w;
                    }
                }
            }
        }

        CC_DBG((MW_LOG_OTHER, __FILE__, "f_UpdateObscured", __LINE__,
                "  Evaluating window %d (pri %d serial# %d)",
            wp, rwindows[wp].priority, rwindows[wp].serial));

        obscured = CC_UNOBSCURED;
        /* Check to see if any of the higher priority unobscured windows intersect it */
        for (w = 0; w < CC_MAX_WINDOWS; w++)
        {
            if ( (rwindows[w].is_defined == TRUE)
                 && (rwindows[w].visible == TRUE) )
            {
                if (dwindows[w].obscured == CC_UNOBSCURED)
                {
                    /* This window has a higher priority as it has already been evaluated */
                    if (f_Intersects(wp, w) == TRUE)
                    {
                        CC_DBG((MW_LOG_OTHER, __FILE__, "f_UpdateObscured", __LINE__,
                                "    Window %d (p%d #%d) obscured by window %d (p%d #%d)",
                                         wp, rwindows[wp].priority, rwindows[wp].serial,
                                         w, rwindows[w].priority, rwindows[w].serial));
                        obscured = CC_OBSCURED;

                        if (dwindows[wp].hWindow != 0)
                        {
                            /* Hide the window now, as hiding later can cause redraw problems */
                            (void)GetCCIfBridge(CCIF_HIDE_WINDOW)->HideWindow(
                                GetCCIfBridge(CCIF_GET_CLIENT_HANDLE)->GetClientHandle(),
                                dwindows[wp].hWindow);
                        }
                    }
                }
            }
        }
        dwindows[wp].obscured = obscured;
    }
}
