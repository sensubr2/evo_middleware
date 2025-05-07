/*****************************************************************************
*  Copyright (c) 1995 - 2004  : NDS Limited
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
*  Project Name     :    A3
*  Task/Module Name :    ClosedCaptionSubtitleTask
*  File Name        :    CCTask.c
*  Author           :    Andy Bolt
*  Creation Date    :    1 April 2005
*
*  Description      :    Subtitle main task
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.15  $$Author:   charreta  $$Date:   Feb 23 2007 16:04:18  $
*
******************************************************************************/

/**
 * \file
 */

/**
 * \defgroup ClosedCaptionMainTask
 * \ingroup ClosedCaptionStack
 * \brief Main control block for closed caption stack and processing/decoding closed caption commands
 */

/*=========================================================================
Header files.
=========================================================================*/

#include <stdio.h>
#include <string.h>
#include "type.h"
#include "ucos.h"
#include "coretask.h"
#include "apitype.h"
#include "apixdbg.h"
#include "apirtc.h"

#include "hditype.h"
#include "hdievent.h"
#include "rtc.h"

#include "cctypes.h"
#include "ca_core.h"
#include "hdivideo.h"
#include "ccbuffer.h"
#include "ccutil.h"
#include "ccevent.h"
#include "xtvtypes.h"
#include "apigui.h"
#include "apicc.h"
#include "gfxwrap.h"
#include "decoder.h"
#include "control.h"
#include "parser.h"
#include "cctask.h"
#include "timer.h"
#include "packet.h"
#include "ccdebug.h"
#include "datafilt.h"
#include "ccdecod.h"
#include "ndsgfx.h"
#include "cc.h"

#include <stdarg.h>
#include "coredbg.h"

/*==========================================================================
File scope constant definitions.
=========================================================================*/

/*==========================================================================
File scope macros.
=========================================================================*/

/* none */

/*=========================================================================
Private (i.e. file scope) structures/unions & typedef's.
NB. All structures/unions must be typedef'd.
=========================================================================*/


/*=========================================================================
File scope function prototypes.
=========================================================================*/

/* none */

/*=========================================================================
Local (i.e. static ) variables.
=========================================================================*/

extern OS_EVENT *SUB_EV_QUEUE;

/*=========================================================================
Definitions of local (file scope) functions.
=========================================================================*/

/*---------------------------------------------------------------------------*/
/**
 * Initialise the closed caption stack, including both tasks. NB. Function call order must be unchanged.
 */
/*STATUS CCTask_Initialise(void);*/

/*=========================================================================
Definitions of external linkage (i.e. public) functions.
=========================================================================*/
#if 0
/****************************************************************************
*
*  Function Name : CCSTask
*  Description   : obtains messages using OSQPend and despatches them to the relevant service routine
*
*  Arguments In  : data - pointer to task data
*
*  Modifies      : none
*  Returns       : none
*
******************************************************************************/
void CCSTask(void *data)
{
    CCS_ReturnT tRetVal = eSuccess;
    OSMsg             *pstSubtitleMsg;
    UBYTE             ubError;
    BOOLEAN  bClosedCaptionsInitialised = TRUE;

    OSSemPend(task_sync_sem, 0,  &ubError);
    (void) OSSemPost(task_sync_sem);

    tRetVal = CCTask_Initialise();
#endif

/****************************************************************************
*
*  Function Name : ProcessCCTaskMessages
*  Description   :
*
*  Arguments In  : OSMsg *pstSubtitleMsg, BOOLEAN bClosedCaptionsInitialised
*
*  Modifies      : none
*  Returns       : none
*
******************************************************************************/
void ProcessCCTaskMessages(OSMsg *pstSubtitleMsg, BOOLEAN bClosedCaptionsInitialised)
{
    ULONG            ulTaskEvent;
    void             *pstPayload;
	ulTaskEvent = pstSubtitleMsg->msg_ev;
    pstPayload = pstSubtitleMsg->msg_pl;

    switch (ulTaskEvent)     /* task event interpreter */
    {
        case CC_EV_SIBUF_TIMER_EXPIRED:
        {

            /* Just fire the event, the Timer Code has already cleared the data... */
            /* Nothing Can Be Done If This Fails */
            /* AJP Destroy The Timer */
            (void) CCS_ParserTimerExpired();
        }
        break;

        case CC_EV_CODING_DATA_READY:
            if (bClosedCaptionsInitialised == TRUE)
            {
                CC_PL_CODING_DATA_READY *ptCCServiceData = (CC_PL_CODING_DATA_READY *) pstPayload;

                /* Process closed caption data. */
                (void) CCS_ParserProcessCaptionData(ptCCServiceData);
            }
            break;

        case CC_EV_RESET:
        {
            CCS_CONTROL_ResetTypeT tResetType = *(CCS_CONTROL_ResetTypeT*) pstPayload;

            CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCSTask", "CC_EV_RESET (subtitle task)"));

            if (tResetType == eCCS_CONTROL_RESET_WARM)
            {
                (void) CCS_ParserReset(CCS_PARSER_RESET_WARM);
            }
            else
            {
                (void) CCS_ParserReset(CCS_PARSER_RESET_COLD);
            }

#ifdef CHECK_DTVCC_SEQUENCE_NUMBER
            CCM_PACKET_Reset();
#endif
         }
         break;

         case CC_EV_RENDER_OSD:
            CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCSTask"," CC_EV_RENDER_OSD"));
            (void) CCS_ClientGraphics_RenderOSD(eCC_SET_RENDOR_OSD);
            break;

         case CC_EV_RENDER_EPG_NOTIFY:
            CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCSTask"," CC_EV_RENDER_EPG_NOTIFY"));
            (void) CCS_ClientGraphics_RenderOSD(eCC_SET_RENDOR_EPG);
            break;

         case CC_EV_AUTO_DELETE_TIMER_EXPIRED:
             {
                 ULONG timer_id = (((EV_PL_TIMER_TIMEOUT*)pstPayload)->TimerId);
                CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CCSTask", "CC_EV_AUTO_DELETE_TIMER_EXPIRED: timer_id=%u",timer_id));

                (void) CCS_ClientGraphics_AutoDeleteOnTimer(timer_id);
             }
             break;

         default:
            break;
        }
}

/****************************************************************************
*
*  Function Name : CCTask_Initialise
*  Description   : Initialise the closed caption stack, including both tasks.
*                  NB. Function call order must be unchanged
*
*  Arguments In  : none
*
*  Modifies      : none
*  Returns       : eSuccess
*                  eErrorCommandNotDone
*
******************************************************************************/
STATUS CCTask_Initialise(void)
{
    STATUS tRetVal = NOT_OK;
    stCCS_CG_InitT stInitParams;
    stCCS_CG_VectorTableT stVectorTable;

    /* initialise the data filter task */
    DataFilter_InitialiseCCDecoder();

    /* initialise graphics rendering function vector table */
    stInitParams.tRenderOSDOption = eCC_SET_RENDOR_EPG;
    stInitParams.tIntendedDisplayAspectRatio = eIntendedDisplayAspectRatio_16_9;

    stVectorTable.pfInit = NDS_ClientGraphics_Init;
    stVectorTable.pfOpen = NDS_ClientGraphics_Open;
    stVectorTable.pfClose = NDS_ClientGraphics_Close;
    stVectorTable.pfDefineWindow = NDS_ClientGraphics_CreateWindow;
    stVectorTable.pfSetCurrentWindow = NDS_ClientGraphics_SetActiveWindow;
    stVectorTable.pfDeleteWindow = NDS_ClientGraphics_DestroyWindow;
    stVectorTable.pfClearWindow = NDS_ClientGraphics_ClearWindow;
    stVectorTable.pfSetWindowAttr = NDS_ClientGraphics_SetWindowAttributes;
    stVectorTable.pfShowWindow = NDS_ClientGraphics_ShowWindow;
    stVectorTable.pfHideWindow = NDS_ClientGraphics_HideWindow;
    stVectorTable.pfToggleWindow = NDS_ClientGraphics_ToggleWindow;
    stVectorTable.pfSetPenAttr = NDS_ClientGraphics_SetPenAttributes;
    stVectorTable.pfSetPenColour = NDS_ClientGraphics_SetPenColor;
    stVectorTable.pfSetPenLocation = NDS_ClientGraphics_SetPenLocation;
    stVectorTable.pfNotifyFlash = NDS_ClientGraphics_NotifyFlashPeriod;
    stVectorTable.pfRenderChar = NDS_ClientGraphics_RenderCharacter;
    stVectorTable.pfRenderOSD = NDS_ClientGraphics_RenderOSD;
    stVectorTable.pfSetDisplayAttributes = NDS_ClientGraphics_SetDisplayAttributes;
    stVectorTable.pfGetDisplayAttributes = 0;
    stVectorTable.pfSetGraphicsAttributes = NDS_ClientGraphics_SetGraphicsAttributes;
    stVectorTable.pfAutoDeleteOnTimer = NDS_ClientGraphics_AutoDeleteOnTimer;

    /* initialise the client graphics (done here for now, later done by app) */
    if (CCS_ClientGraphics_Init(&stInitParams, &stVectorTable) == eSuccess)
    {
        /* Initialise CC Parser. */
        if (CCS_ParserInitialise() == eSuccess)
        {
            tRetVal = OK;
        }
    }

    return tRetVal;
}

/*******************************************************************************
 *  Function Name : CCDestroyAllWindows
 ******************************************************************************/
/*---------------------------------------------------------------------------*/
/**
 * Destroy All Closed Caption Windows.
 */
void CCDestroyAllWindows()
{
    UBYTE ubWindowIndex;
    /* Delete all defined caption windows. */

    for (ubWindowIndex = 0; ubWindowIndex < 8; ubWindowIndex++)
    {
        CCS_ClientGraphics_DestroyWindow(ubWindowIndex);
    }
}
/*******************************************************************************
 *  Function Name : CCM_DisableOverides
 ******************************************************************************/
/*---------------------------------------------------------------------------*/
/**
 * Select Disable All Closed Caption Overides.
 */
CCS_ReturnT CCS_DisableOverides(void)
{
    CCS_ReturnT returnT = eSuccess;
    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCS_DisableOverides", "Notifying CC_EV_DISABLE_ALL_OVERRIDES to SUB_Q"));
    if(OSQEasyPost(NULL, 0, SUB_EV_QUEUE, OSGetTaskID(), SUB_TASK, CC_EV_DISABLE_ALL_OVERRIDES) != OS_NO_ERR)
    {
        returnT = eErrorCommandNotDone;
    }
    return returnT;
}

/*******************************************************************************
 *  Function Name : CCS_ConfigureBorderStyle
 ******************************************************************************/
/*---------------------------------------------------------------------------*/
/**
 * Select Configure Window Border Style
 * @param borderStyle - border style
 */

CCS_ReturnT CCS_ConfigureBorderStyle(APICC_CONFIG_PARAMS * params)
{
    CCS_ReturnT returnT = eSuccess;
    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCS_DisableOverides", "Notifying CC_EV_CONFIGURE_BORDER to SUB_Q"));

    if(OSQEasyPost((void*)params, sizeof(APICC_CONFIG_PARAMS), SUB_EV_QUEUE, OSGetTaskID(), SUB_TASK, CC_EV_CONFIGURE_BORDER) != OS_NO_ERR)
    {
        returnT = eErrorCommandNotDone;
    }

    return returnT;
}

/*******************************************************************************
 *  Function Name : CCS_ConfigureFGOpacity
 ******************************************************************************/
/*---------------------------------------------------------------------------*/
/**
 * Select Configure Foreground Opacity
 * @param cfg_opacity Foreground Opacity
 */
CCS_ReturnT  CCS_ConfigureFGOpacity(APICC_CONFIG_PARAMS * params)
{
    CCS_ReturnT returnT = eSuccess;
    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CCS_ConfigureFGOpacity", "Notifying CC_EV_CONFIGURE_FG_OPACITY to SUB_Q"));

    if(OSQEasyPost((void*)params,sizeof(APICC_CONFIG_PARAMS), SUB_EV_QUEUE, OSGetTaskID(), SUB_TASK, CC_EV_CONFIGURE_FG_OPACITY) != OS_NO_ERR)
    {
        returnT = eErrorCommandNotDone;
    }

    return returnT;
}

/*******************************************************************************
 *  Function Name : CCS_ConfigureBGOpacity
 ******************************************************************************/
/*---------------------------------------------------------------------------*/
/**
 * Select Configure Foreground Opacity
 * @param cfg_opacity Background Opacity
 */
CCS_ReturnT  CCS_ConfigureBGOpacity(APICC_CONFIG_PARAMS * params)
{
    CCS_ReturnT returnT = eSuccess;
    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCS_ConfigureBGOpacity"," Notifying CC_EV_CONFIGURE_BG_OPACITY to SUB_Q"));

    if(OSQEasyPost((void*)params, sizeof(APICC_CONFIG_PARAMS), SUB_EV_QUEUE, OSGetTaskID(), SUB_TASK, CC_EV_CONFIGURE_BG_OPACITY) != OS_NO_ERR)
    {
        returnT = eErrorCommandNotDone;
    }

    return returnT;
}

/*******************************************************************************
 *  Function Name : CCS_ConfigureWindowOpacity
 ******************************************************************************/
/*---------------------------------------------------------------------------*/
/**
 * Select Configure window Opacity
 */
CCS_ReturnT  CCS_ConfigureWindowOpacity(APICC_CONFIG_PARAMS * params)
{
    CCS_ReturnT returnT = eSuccess;

    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCS_ConfigureWindowOpacity", "Notifying CC_EV_CONFIGURE_WND_OPACITY to SUB_Q"));

    if(OSQEasyPost((void*)params, sizeof(APICC_CONFIG_PARAMS), SUB_EV_QUEUE, OSGetTaskID(), SUB_TASK, CC_EV_CONFIGURE_WND_OPACITY) != OS_NO_ERR)
    {
        returnT = eErrorCommandNotDone;
    }

    return returnT;
}

/*******************************************************************************
 *  Function Name : CCS_ConfigureFGColour
 ******************************************************************************/
/*---------------------------------------------------------------------------*/
/**
 * Select Configure Foreground Opacity
 * @param cfg_col Foreground Colour
 */
CCS_ReturnT  CCS_ConfigureFGColour(APICC_CONFIG_PARAMS * params)
{
    CCS_ReturnT returnT = eSuccess;
    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCS_ConfigureFGColour" , "Notifying CC_EV_CONFIGURE_FG_COLOUR to SUB_Q"));

    if(OSQEasyPost((void*)params, sizeof(APICC_CONFIG_PARAMS), SUB_EV_QUEUE, OSGetTaskID(), SUB_TASK, CC_EV_CONFIGURE_FG_COLOUR) != OS_NO_ERR)
    {
        returnT = eErrorCommandNotDone;
    }

    return returnT;
}

/*******************************************************************************
 *  Function Name : CCS_ConfigureBGColour
 ******************************************************************************/
/*---------------------------------------------------------------------------*/
/**
 * Select Configure Background Colour
 * @param cfg_col Background Colour
 */
CCS_ReturnT  CCS_ConfigureBGColour(APICC_CONFIG_PARAMS * params)
{
    CCS_ReturnT returnT = eSuccess;
    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCS_ConfigureBGColour", "Notifying CC_EV_CONFIGURE_BG_COLOUR to SUB_Q"));

    if(OSQEasyPost((void*)params, sizeof(APICC_CONFIG_PARAMS), SUB_EV_QUEUE, OSGetTaskID(), SUB_TASK, CC_EV_CONFIGURE_BG_COLOUR) != OS_NO_ERR)
    {
        returnT = eErrorCommandNotDone;
    }

    return returnT;
}

/*******************************************************************************
 *  Function Name : CCS_ConfigureWindowColour
 ******************************************************************************/
/*---------------------------------------------------------------------------*/
/**
 * Select Configure window Colour
 */
CCS_ReturnT  CCS_ConfigureWindowColour(APICC_CONFIG_PARAMS * params)
{
    CCS_ReturnT returnT = eSuccess;
    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCS_ConfigureWindowColour", "Notifying CC_EV_CONFIGURE_WND_COLOUR to SUB_Q"));

    if(OSQEasyPost((void*)params, sizeof(APICC_CONFIG_PARAMS), SUB_EV_QUEUE, OSGetTaskID(), SUB_TASK, CC_EV_CONFIGURE_WND_COLOUR) != OS_NO_ERR)
    {
        returnT = eErrorCommandNotDone;
    }

    return returnT;
}

/*******************************************************************************
 *  Function Name : CCS_ConfigurePenSize
 ******************************************************************************/
/*---------------------------------------------------------------------------*/
/**
 * Select Configure PenSize
 * @param cfg_pen - Pen Size
 */
CCS_ReturnT  CCS_ConfigurePenSize(APICC_CONFIG_PARAMS * params)
{
    CCS_ReturnT returnT = eSuccess;
    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCS_ConfigurePenSize","Notifying CC_EV_CONFIGURE_PEN_SIZE to SUB_Q"));

    if(OSQEasyPost((void*)params, sizeof(APICC_CONFIG_PARAMS), SUB_EV_QUEUE, OSGetTaskID(), SUB_TASK, CC_EV_CONFIGURE_PEN_SIZE) != OS_NO_ERR)
    {
        returnT = eErrorCommandNotDone;
    }

    return returnT;
}

/*******************************************************************************
 *  Function Name : CCS_ConfigureFontStyle
 ******************************************************************************/
/*---------------------------------------------------------------------------*/
/**
 * Select Configure Font Style
 * @param cfg_font - Font Style
 */
CCS_ReturnT  CCS_ConfigureFontStyle(APICC_CONFIG_PARAMS * params)
{
    CCS_ReturnT returnT = eSuccess;
    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCS_ConfigureFontStyle","Notifying CC_EV_CONFIGURE_CURRENT_FONT to SUB_Q"));

    if(OSQEasyPost((void*)params, sizeof(APICC_CONFIG_PARAMS), SUB_EV_QUEUE, OSGetTaskID(), SUB_TASK, CC_EV_CONFIGURE_CURRENT_FONT) != OS_NO_ERR)
    {
        returnT = eErrorCommandNotDone;
    }

    return returnT;
}


