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
*  File Name           :    ccdisp.h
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
*  $Revision:   1.7  $$Author:   parsonsn  $$Date:   Apr 11 2007 14:54:54  $
*
******************************************************************************/

#ifndef CC_DISPLAY_H_INCLUDED
#define CC_DISPLAY_H_INCLUDED

#ifdef __cplusplus
extern "C" {
#endif


/******************************************
 *
 * Constants
 *
 ******************************************/



/******************************************
 *
 * Global Variables
 *
 ******************************************/



/******************************************
 *
 * API
 *
 ******************************************/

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
extern void ccDisplayTask(void *pdata);

/****************************************************************************
 *
 *  Function Name : ccDisplayInit
 *  Description   : Initialises the display for CC.  This function
 *                  must be called only once at initialisation time.
 *
 *  Arguments In  : 
 *                   
 *  Modifies      : 
 *  Returns       : OK      Initialisation success
 *                  ERROR   Unspecified error during initialisation.
 *    
 ******************************************************************************/
extern STATUS ccDisplayInit(void);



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
extern void ccDisplayFastBlank(BOOLEAN bEnabled);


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
extern void ccDisplayRedrawFullScreen(void);
#endif


#ifdef __cplusplus
};
#endif

#endif /* CC_DISPLAY_H_INCLUDED */
