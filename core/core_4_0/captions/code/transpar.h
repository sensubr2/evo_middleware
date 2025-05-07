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
*  File Name:               transpar.h
*  Author:                  Andy Bolt
*  Creation Date:           22 March 2005
*
*  Description:
*  To parse the various 608/708 transport packets
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.3  $$Author:   kennedyl  $$Date:   Oct 04 2005 15:19:12  $
*  1.0                bolta            22/03/05  First version created
*
******************************************************************************/

/**
 * \file
 */

/**
 * \defgroup ClosedCaptionTransportParse Closed caption transport packet parser
 * \ingroup ClosedCaptionTransport
 * \brief To parse the various 608/708 transport packets
 */

/*=========================================================================
Header files.
=========================================================================*/

/*==========================================================================
Conditional compilation directives.
*=========================================================================*/

#ifndef CCM_TRANSPORTPARSE_H
#define CCM_TRANSPORTPARSE_H

#ifdef __cplusplus
extern "C" {
#endif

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

/*==========================================================================
Public function prototypes.
=========================================================================*/

 
 /****************************************************************************
 *
 *  Function Name : CCM_TransportParse_GetNextStartCode
 *  Description   : This function finds the next start code in a buffer.
 *
 *
 *  Arguments In  : pubInputCur           - input buffer w/ User Data
 *                  ulInputCurSize        - num bytes of input buffer
 *                  pulStartCodeIndex     - index of start code returned here
 *                   
 *  Modifies      :
 *  Returns       : eSuccess - all went well
 *    
 ******************************************************************************/
CCS_ReturnT CCM_TransportParse_GetNextStartCode(
    UBYTE *     pubInputCur,
    ULONG       ulInputCurSize,
    ULONG *     pulStartCodeIndex);


 /****************************************************************************
 *
 *  Function Name : CCM_TransportParse_ParseOnePicUserDataForCC
 *  Description   : This function parses a buffer containing one MPEG picture user data.
 *
 *
 *  Arguments In  : pubInputCur           - input buffer w/ User Data
 *                  ulInputCurSize        - num bytes of input buffer
 *                  pulStartCodeIndex     - index of start code returned here
 *                  ptObj - transport object
 *                  pubInputBuf           - input buffer, remaining
 *                  ulInputBufSize        - input buffer size, remaining
 *                  ulPicInfo           - picture info 
 *                  pt608BufInfo      - output buffer info for 608 type
 *                  ptDTVCCBufInfo - output buffer info for DTVCC type
 *
 *  Modifies      :
 *  Returns       : eSuccess - all went well
 *    
 ******************************************************************************/
CCS_ReturnT CCM_TransportParse_ParseOnePicUserDataForCC(
    CCM_TRANSPORT_ObjectT * ptObj,
    UBYTE *         pubInputBuf,
    ULONG           ulInputBufSize,
    ULONG           ulPicInfo,
    CCM_TRANSPORT_OutBufferInfoT *      pt608BufInfo,
    CCM_TRANSPORT_OutBufferInfoT *      ptDTVCCBufInfo,
    UBYTE * pubTypesFound);


#ifdef __cplusplus
}
#endif

#endif /* CCM_TRANSPORTPARSE_H */


