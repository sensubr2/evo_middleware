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
*  Project Name:            A3   
*  Task/Module Name:   ClosedCaptionDataFilter
*  File Name:                 CCM_TransportMux.c
*  Author:                      Andy Bolt
*  Creation Date:           22 March 2005
*
*  Description:
*  To decode the various 608/708 transport packet types in the closed caption transport packets
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.6  $$Author:   teeceh  $$Date:   05 Dec 2005 14:13:36  $
*  1.0                bolta            22/03/05  First version created
*
******************************************************************************/

/**
 * \file
 */

/**
 * \defgroup ClosedCaptionTransportMux Closed caption transport mux functionality
 * \ingroup ClosedCaptionTransport
 * \brief To decode the various 608/708 transport packet types in the closed caption transport packets
 */

/*=========================================================================
Header files.
=========================================================================*/

/* Implementation Headers. */

/* Module-scope Headers. */
#include "type.h" 
#include "apitype.h"
#include "cctypes.h"
#include "transmux.h"

#define MAX(a,b)        (((a)>(b)) ? (a) : (b)) /**< macro returns max of two args */

#define MIN(a,b)        (((a)<(b)) ? (a) : (b)) /**< macro returns min of two args */

/*==========================================================================
File scope constant definitions.
=========================================================================*/

/*==========================================================================
File scope macros.
=========================================================================*/

/*=========================================================================
Private (i.e. file scope) structures/unions & typedef's.
NB. All structures/unions must be typedef'd.
=========================================================================*/

/*=========================================================================
File scope function prototypes.
=========================================================================*/

/*=========================================================================
Local (i.e. static ) variables.
=========================================================================*/

/*=========================================================================
Definitions of local (file scope) functions.
=========================================================================*/

/*=========================================================================
Definitions of external linkage (i.e. public) functions.
=========================================================================*/

/*------------------------------------------------------------------------*/
/**
 * This function initializes each detection count value to zero.
 * @param ptState - state to initialise
 * @return eSuccess - all ok
 */
CCS_ReturnT CCM_TransportMux_tInit(CCM_TransportMux_StateT * ptState)
{
    ULONG tCCType = 0;

    for (tCCType = 0; tCCType < (ULONG)CCM_TRANSPORTMUX_NUMBER_CCTYPES; tCCType++)
    {
        ptState->atCCTypeDetectionCount[tCCType] = CCM_TRANSPORTMUX_MAX_VAL;
    }

    return eSuccess;
}

/*------------------------------------------------------------------------*/
/**
 * This function subtracts CCM_TRANSPORTMUX_DECREMENT_VAL from all detection 
 * count values but also ensures that no value can go less than zero.
 * @param ptState - state to initialise
 * @return eSuccess - all ok
 */
CCS_ReturnT CCM_TransportMux_tDecrementAll(CCM_TransportMux_StateT * ptState)
{
    ULONG tCCType = 0;

    for (tCCType = 0; tCCType < (ULONG)CCM_TRANSPORTMUX_NUMBER_CCTYPES; tCCType++)
    {
        /* decrement detection count for cc type. */
        /* NB. Use MAX macro with 0 as one arg to ensure resulting value never less than 0. */
        ptState->atCCTypeDetectionCount[tCCType] = 
            MAX(0, (LONG)(ptState->atCCTypeDetectionCount[tCCType] - (ULONG)CCM_TRANSPORTMUX_DECREMENT_VAL));
        }

    return eSuccess;
}

/*------------------------------------------------------------------------*/
/**
 * This function adds CCM_TRANSPORTMUX_INCREMENT_VAL to the detection count
 * for the given CC type such that its presence in the stream is detected.
 * It also makes sure that the detection count can not go above the maximum.
 * @param ptState - state to initialise
 * @param tCCType - type of closed caption packet
 * @return eSuccess - all ok
 */
CCS_ReturnT CCM_TransportMux_tIncrement(CCM_TransportMux_StateT * ptState, CCM_TransportMux_CCTypeT tCCType)
{
    /* increment detection count for cc type. */
    /* NB. Use MIN with one arg as threshold to ensure resulting value never more than max value. */
    ptState->atCCTypeDetectionCount[tCCType] = 
        MIN(CCM_TRANSPORTMUX_MAX_VAL, (ptState->atCCTypeDetectionCount[tCCType] + CCM_TRANSPORTMUX_INCREMENT_VAL));

    return eSuccess;
}

/*------------------------------------------------------------------------*/
/**
 * This function compares the detection count for a given CC type with the
 * threshold value, and if the count is equal to or higher than threshold
 * it returns 1 to signify that that CC type exists in the stream. Else it
 * returns 0.
 * @param ptState - state to initialise
 * @param tCCType - type of closed caption packet
 * @return 1 - if cc type exists in the stream
 * @return 0 - if the cc type does not exist
 */
UBYTE CCM_TransportMux_ubIsDetected(CCM_TransportMux_StateT * ptState, CCM_TransportMux_CCTypeT tCCType)
{
    if ( ptState->atCCTypeDetectionCount[tCCType] >= CCM_TRANSPORTMUX_THRESHOLD_VAL )
    {
        return(1);
    }
    else
    {
        return(0);
    }
}

/*=========================================================================
End of File.
=========================================================================*/
