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
*  File Name:                 transmux.h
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
*  $Revision:   1.3  $$Author:   parryr  $$Date:   Jan 15 2007 16:30:00  $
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

/*==========================================================================
Conditional compilation directives.
*=========================================================================*/

#ifndef CCM_TRANSPORTMUX_H
#define CCM_TRANSPORTMUX_H

#define CCM_TRANSPORTMUX_DECREMENT_VAL  1
#define CCM_TRANSPORTMUX_INCREMENT_VAL  3
#define CCM_TRANSPORTMUX_MAX_VAL        250
#define CCM_TRANSPORTMUX_THRESHOLD_VAL  80

/*==========================================================================
Global 'lint' directives.
*=========================================================================*/

/*==========================================================================
Header files.
=========================================================================*/

/* Implementation Headers. */

/* Module-scope Headers. */

/*==========================================================================
Constant definitions.
=========================================================================*/

/*==========================================================================
Public macros.
=========================================================================*/

/*==========================================================================
Public error codes.
=========================================================================*/

/*==========================================================================
Public structures/unions & typedef's.
NB. All structures/unions must be typedef'd.
=========================================================================*/

/** CC packet type enum detailing values for different types or number of types found */
typedef enum CCM_TransportMux_CCType_tag
{
    CCM_TRANSPORTMUX_DVS157              = 0, /**< DVS157 packet */
    CCM_TRANSPORTMUX_A053_608            = 1, /**< A53 608 packet */
    CCM_TRANSPORTMUX_A053_DTVCC          = 2, /**< A53 DTVCC packet */
    CCM_TRANSPORTMUX_DSS_608             = 3, /**< DSS legacy stream 608 captions */ 
    CCM_TRANSPORTMUX_UNKNOWN             = 4, /**< unknown packet type */
    CCM_TRANSPORTMUX_NUMBER_CCTYPES      = 5, /**< number of cc types */
    CCM_TRANSPORTMUX_NO_MATCH            = 9 /**< no match for found packet type */
} CCM_TransportMux_CCTypeT;

/** CCM_TransportMux_StateT contains detection count for each CC type. */
typedef struct CCM_TransportMux_State_tag
{
    /* Array to hold the detection count for each different 608 CC type. */
    /* This count for each CC type is used to establish whether a certain */
    /* CC type is present in the stream by comparing the current detection */
    /* count with some preset threshold, and should the count be above the */
    /* threshold, that CC type will be declared to exist in the stream. */
    /* If the CC type does not appear, in time its count will decrease */
    /* to zero and it will be considered not to exist in the stream. */
    ULONG  atCCTypeDetectionCount[CCM_TRANSPORTMUX_NUMBER_CCTYPES]; /**< array to hold detection count for each type of closed caption transport packet */

} CCM_TransportMux_StateT;

/*==========================================================================
Public function prototypes.
=========================================================================*/

/*------------------------------------------------------------------------*/
/**
 * This function initializes each detection count value to zero.
 * @param ptState - state to initialise
 * @return eSuccess - all ok
 */
CCS_ReturnT CCM_TransportMux_tInit(CCM_TransportMux_StateT * ptState);

/*------------------------------------------------------------------------*/
/**
 * This function subtracts CCM_TRANSPORTMUX_DECREMENT_VAL from all detection 
 * count values but also ensures that no value can go less than zero.
 * @param ptState - state to initialise
 * @return eSuccess - all ok
 */
CCS_ReturnT CCM_TransportMux_tDecrementAll(CCM_TransportMux_StateT * ptState);

/*------------------------------------------------------------------------*/
/**
 * This function adds CCM_TRANSPORTMUX_INCREMENT_VAL to the detection count
 * for the given CC type such that its presence in the stream is detected.
 * It also makes sure that the detection count can not go above the maximum.
 * @param ptState - state to initialise
 * @param tCCType - type of closed caption packet
 * @return eSuccess - all ok
 */
CCS_ReturnT CCM_TransportMux_tIncrement(CCM_TransportMux_StateT * pState, CCM_TransportMux_CCTypeT tCCType);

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
UBYTE CCM_TransportMux_ubIsDetected(CCM_TransportMux_StateT * ptState, CCM_TransportMux_CCTypeT tCCType);

/*==========================================================================
End of conditional compilation directive.
==========================================================================*/

#endif  /* CCM_TRANSPORTMUX_H */

/*==========================================================================
End of File.
=========================================================================*/

