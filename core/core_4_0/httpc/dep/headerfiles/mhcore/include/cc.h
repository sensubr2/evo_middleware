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
*  Project Name:       A3
*  Task/Module Name:   ClosedCaptionStack
*  File Name:          CC.h
*  Author:             Andy Bolt
*  Creation Date:      12 April 2005
*
*  Description:
*  Closed caption API for Core
*
******************************************************************************
*
*   Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
*  $Revision:   1.9  $$Author:   powerd  $$Date:   Sep 19 2006 17:33:30  $
*
******************************************************************************/
 
#ifndef CLOSEDCAPTIONS_H
#define CLOSEDCAPTIONS_H

#ifdef __cplusplus
extern "C" {
#endif

/** Closed Captions return codes. */
typedef enum ClosedCaptions_ErrorCode_tag
{
    eOK = 0,        /**< action was successful */
    eNOT_OK = 1     /**< action failed */
} ClosedCaptions_ErrorCodeT;

/** closed captions running state */
typedef enum ClosedCaptions_State_tag
{
    eClosedCaptions_StateT_Reset=0, /* reset */
    eClosedCaptions_StateT_Stop,    /* stopped */
    eClosedCaptions_StateT_Start    /* started */
} ClosedCaptions_StateT;

typedef enum ClosedCaptions_Display_Modes
{
    ClosedCaptions_RollUp_Mode=0,
    ClosedCaptions_PopOn_Mode,
    ClosedCaptions_PaintOn_Mode
}ClosedCaptions_DispModes;

typedef struct ClosedCaptions_PopOn
{
    BOOLEAN Control_Command_RCL;
    BOOLEAN Control_Command_ENM;
    BOOLEAN Control_Command_EDM;
    BOOLEAN Control_Command_EOC;
    BOOLEAN PopOn_PAC;
}ClosedCaptions_PopOn;

/*==========================================================================
Public function prototypes.
=========================================================================*/

/*---------------------------------------------------------------------------*/
/**
 * CCS_SetState sets the state of the Closed Caption decoder 
 */

/****************************************************************************
*
*  Function Name : CCS_SetState
*  Description   : This function sets the caption stack state
*
*  Arguments In  : tState  - state to set caption stack in to
*                  
*  Modifies      : none
*  Returns       : eOK     - successful
*                  eNOT_OK - failure
*    
******************************************************************************/
ClosedCaptions_ErrorCodeT CCS_SetState(ClosedCaptions_StateT tState);

/****************************************************************************
*
*  Function Name : CCS_Reset
*  Description   : This function resets resets the closed caption stack
*
*  Arguments In  : none
*                  
*  Modifies      : none
*  Returns       : eOK     - successful
*                  eNOT_OK - failure
*    
******************************************************************************/
ClosedCaptions_ErrorCodeT CCS_Reset(void);

/****************************************************************************
*
*  Function Name : CCS_SetServiceId
*  Description   : This function sets the caption service to decode
*
*  Arguments In  : tServiceType - service type (608 vs 708)
*                  ubServiceID  - service id
*                  tAspectRatio - aspect ratio
*                  
*  Modifies      : none
*  Returns       : eOK     - successful
*                  eNOT_OK - failure
*    
******************************************************************************/
ClosedCaptions_ErrorCodeT CCS_SetServiceId(CC_SERVICE_TYPE tServiceType, 
                                           UBYTE           ubServiceID,
                                           CC_ASPECT_RATIO tAspectRatio,
                                           UBYTE    ubServiceId708,
                                           UBYTE    ubServiceId608);

/****************************************************************************
*
*  Function Name : CCS_SetAspectRatio
*  Description   : This function sets the aspect ratio of the device to ensure
*                  correct positioning of the characters
*                   
*  Arguments In  : tAspectRatio - aspect ratio
*                  
*  Modifies      : none
*  Returns       : eOK     - successful
*                  eNOT_OK - failure
*    
******************************************************************************/
ClosedCaptions_ErrorCodeT CCS_SetAspectRatio(CC_ASPECT_RATIO tAspectRatio); 

/****************************************************************************
*
*  Function Name : CCS_ResetSniffer
*  Description   : Resets sniffer to make sure on next check service monitor 
*                  will get an type change event
*
*  Arguments In  : none
*                  
*  Modifies      : none
*  Returns       : none
*    
******************************************************************************/
extern void CCS_ResetSniffer(void);


/****************************************************************************
 *
 *  Function Name : CCS_DisplayEnable
 *  Description   : Enables or disables the rendered display of CC.
 *                  This function does not affect the decoding of CC data.
 *
 *                  On Disabling:
 *                  All open graphics windows are closed and no further 
 *                  display updates are made.
 *
 *                  On Enabling:
 *                  The current CC state is fully restored to the display.
 *
 *  Arguments In  : bEnabled        Boolean TRUE or FALSE setting.
 *                   
 *  Modifies      : 
 *  Returns       : void
 *    
 ******************************************************************************/
extern void CCS_DisplayEnable(BOOLEAN bEnabled);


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
extern void CCS_FrameSyncEventNotify(void);

extern void NDS_ClientGraphics_Test1(void);
extern void NDS_ClientGraphics_Test2(void);
extern TAG ccgfxGetCurrentWindowTag();

extern STATUS CCTask_Initialise(void);

extern void ProcessCCMessage(OSMsg *sdf_msg);
extern void ProcessCCTaskMessages(OSMsg *pstSubtitleMsg, BOOLEAN bClosedCaptionsInitialised);

extern void CC_GetDisplayMode(ClosedCaptions_DispModes *disp_mode);
extern void CC_GetPopOnDisplayLines(int *disp_lines);
extern void CC_SetPopOn_ControlCommands(UBYTE ubByte2, BOOLEAN set);
extern void CC_GetPopOn_ControlCommands(UBYTE ubByte2, BOOLEAN *set);



#ifdef __cplusplus
}
#endif

#endif

