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
*  Task/Module Name    :    CC State
*  File Name           :    ccstate.c
*  Author              :    Luc Kennedy-Lamb
*  Creation Date       :    Wed 06 April 2005
*
*  Description         :    Closed Captioning State Machine
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.10  $$Author:   charreta  $$Date:   Feb 23 2007 16:04:18  $
*
******************************************************************************/

#include <string.h>
#include <stdio.h>
#include "type.h"
#include "ucos.h"
#include "apitype.h"
#include "cctypes.h"
#include "xtvtypes.h"
#include "apigui.h"
#include "apicc.h"
#include "gfxwrap.h"
#include "ccstate.h"
#include "ccdebug.h"
#include "ccrender.h"

#include <stdarg.h>
#include "coredbg.h"

/* Structure containing the background state */
static CC_STATE _background_state;

/* Background state mutex sempahore */
static OS_EVENT *_background_state_sem = 0;


/****************************************************************************
 *
 *  Function Name : ccStateInit
 *  Description   : Initialises the decoding state (background state).
 *                  Can be called repeatedly to re-initialise the state.
 *
 *  Arguments In  : 
 *                   
 *  Modifies      :
 *  Returns       : OK      Initialisation successful.
 *                  ERROR   Unspecified error occurred.
 *    
 ******************************************************************************/
STATUS ccStateInit(void)
{
    STATUS ret = OK;

    /* First time init? */
    if (_background_state_sem == 0)
    {
        /* Create the background state struct mutex semaphore which is initialised 
         * unlocked
         */
        (void)memset(&_background_state, 0, sizeof(_background_state));
        _background_state_sem = OSSemCreate(1);
        if (_background_state_sem == 0)
        {
            ret = ERROR;
        }
    }
    else
    {
        /* Re-init */

        (void)ccStateGet();
        (void)memset(&_background_state, 0, sizeof(_background_state));
        ccStateRelease();
    }

    return ret;
}


/****************************************************************************
 *
 *  Function Name : ccStateGet
 *  Description   : Locks a mutex on the CC state cache and returns
 *                  a pointer to the state structure.  While the mutex is 
 *                  locked no other thread can gain access to it.
 *
 *  Arguments In  : 
 *                  
 *                   
 *  Modifies      :
 *  Returns       : CC_STATE pointer
 *    
 ******************************************************************************/
CC_STATE *ccStateGet(void)
{
    UBYTE ubError;

    OSSemPend(_background_state_sem, OS_NO_TIMEOUT, &ubError);

    return &_background_state;
}


/****************************************************************************
 *
 *  Function Name : ccStateGetUnlocked
 *  Description   : Retrieves a pointer to the internal CC state structure.
 *                  No lock is made on the CC_STATE as the caller must
 *                  assume the state has already been locked.
 *
 *  Arguments In  : 
 *                  
 *                   
 *  Modifies      :
 *  Returns       : CC_STATE pointer
 *    
 ******************************************************************************/
CC_STATE *ccStateGetUnlocked(void)
{
    return &_background_state;
}

 
/****************************************************************************
 *
 *  Function Name : ccStateRelease
 *  Description   : Unlocks the mutex on the CC state cache, allowing
 *                  other tasks access to it.
 *
 *  Arguments In  : 
 *                  
 *                   
 *  Modifies      :
 *  Returns       : CC_STATE pointer
 *    
 ******************************************************************************/
void ccStateRelease(void)
{
    OS_STATUS status;
    
    status = OSSemPost(_background_state_sem);
    if (status != OS_NO_ERR)
    {
        CC_DBG((MW_LOG_ERROR, __FILE__, "ccStateRelease", __LINE__,
                    "OSSemPost returned %04x", status));
    }
}


/****************************************************************************
 *
 *  Function Name : ccStateSetAspectRatio
 *  Description   : Sets the aspect ratio for the background state.
 *
 *  Arguments In  : aspect_ratio    Enum value for the aspect ratio:
 *                                  eIntendedDisplayAspectRatio_4_3  
 *                                  eIntendedDisplayAspectRatio_16_9 
 *                                  eIntendedDisplayAspectRatio_NONE
 *                   
 *  Modifies      :
 *  Returns       : CC_STATE pointer
 *    
 ******************************************************************************/
void ccStateSetAspectRatio(CCS_CLIENTGRAPHICS_IntendedDisplayAspectRatioT aspect_ratio)
{
    CC_STATE *state = ccStateGet();

    CC_DBG((MW_LOG_DEBUG, __FILE__, "ccStateSetAspectRatio", __LINE__,
                "aspect_ratio %d", aspect_ratio));
    
    if (state->aspect_ratio != aspect_ratio)
    {
        int n;

        /* Ensure all unknown aspect ratios resolve to 16:9. */
        if (aspect_ratio != eIntendedDisplayAspectRatio_4_3)
        {
            aspect_ratio = eIntendedDisplayAspectRatio_16_9;
        }

        state->aspect_ratio = aspect_ratio;

        /* Redraw all window positions */
        for (n = 0; n < CC_MAX_WINDOWS; n++)
        {
            state->windows[n].draw_flags |= CC_DRAW_WINDOW_DIMENSIONS | CC_DRAW_ROW;
        }

        ccRenderFlagUpdate();
    }

    ccStateRelease();
}

