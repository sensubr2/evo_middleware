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
*  Task/Module Name:        ClosedCaptionDataFilter
*  File Name:               Packet.h
*  Author:                  Andy Bolt
*  Creation Date:           18 March 2005
*
*  Description:
* To decode the 708 closed caption triplets, and strip out packet headers passing on
* service packets to next layer.
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.5  $$Author:   parryr  $$Date:   Feb 01 2007 17:27:52  $
*  1.0                bolta            18/03/05  First version created
*
******************************************************************************/

#ifndef CCM_PACKET_H
#define CCM_PACKET_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * \file
 */

/**
 * \defgroup ClosedCaptionPacket Closed Captions Packet Processing Layer
 * \ingroup ClosedCaptionDataFilter
 * \brief Processes closed captions packets
 */

/*=========================================================================
Header files.
=========================================================================*/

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

/*==========================================================================
Public function prototypes.
=========================================================================*/

/* enable DTVCC packet sequence number checking */
/* ULive01494891 : 708_CC data is seen hardly.*/
#ifndef CORE_CONFIG_DISABLE_DTVCC_SEQUENCE_NUMBER_CHECK
#define CHECK_DTVCC_SEQUENCE_NUMBER 1
#endif

/* ----------------------------------------------------------------------*/
/**
 * This function resets the packet layer
 */
void CCM_PACKET_Reset(void);

/*-----------------------------------------------------------------------*/
/**
 * This function finds and strips off the packet headers, and hands on the packet contents
 * for processing by the service layer.
 *
 * This function reads the input stream and outputs complete
 * DTVCC packets, not including the packet header.
 * 
 * The input stream format is that produced by DccTransport_Process and
 * contains byte triplets (cc_type,cc_data1,cc_data2).
 * 
 * This version of the function does not consume the input and generate
 * output for partial packets.  Only when the input contains one complete
 * packet will the input be consumed and the output generated.  The output
 * may contain multiple complete packets.
 *
 * @param ptInBuf - input buffer (incl packet headers)
 * @param ptOutBuf - output buffer (less packet headers)
 * @return eSuccess - all went well
 * @return eErrorNoMemory - no room left in buffer for processing
 */
CCS_ReturnT CCM_PACKET_Process(CCS_UtilitiesByteBufferDataT ptInBuf, 
                               CCS_UtilitiesByteBufferDataT ptOutBuf,
                               BOOLEAN active);



#ifdef __cplusplus
}
#endif

#endif /* CCM_PACKET_H */


