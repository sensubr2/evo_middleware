/*
Copyright (c) 2002	: NDS - News Digital Systems
---------------------------------------------------------------------------
P R O P R I E T A R Y	 &	  C O N F I D E N T I A L
---------------------------------------------------------------------------
The copyright of this document is vested in DigiMedia Vision Ltd. without
whose prior written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.
*/

/*
---------------------------------------------------------------------------
File:		datastrm.h
Purpose:	Provides generic functionality for extracting data bits from 
            byte streams.
---------------------------------------------------------------------------
Last Modification  (Ref. PVCS for Modification History)
$Revision:   1.0  $$Author:   bolta  $$Date:   Apr 25 2005 10:45:46  $
=========================================================================*/

/*==========================================================================
Conditional compilation directives.
*=========================================================================*/

#ifndef CCM_DATASTREAM_H
#define CCM_DATASTREAM_H

/*==========================================================================
Global 'lint' directives.
*=========================================================================*/

/*==========================================================================
Header files.
=========================================================================*/

/* Implimentation Headers. */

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

/*--------------------------------------------------------------------------
Function Name: CCM_DataStreamExtractBit
Description:   Requests next bit from the stream. MSB first.
Parameters:    pubDataStream        - Data stream.
               pubBitValue          - Bit value (0 or 1).
               pusByteOffset        - Byte offset into the data stream.
               pubBitOffset         - Bit offset into the current byte.
Returns:       eSuccess             - Command successfully done.
               eErrorBadParameter   - Invalid parameter.
               eErrorCommandNotDone - Failed to perform requested command.
*/
CCS_ReturnT CCM_DataStreamExtractBit(UBYTE  *pubDataStream,
                                         UBYTE  *pubBitValue,
                                         USHORT *pusByteOffset,
                                         UBYTE  *pubBitOffset);

/*--------------------------------------------------------------------------
Function Name: CCM_DataStreamExtractBits
Description:   Requests to extract n bits from the stream. Where n id greater then zero
               and n is less then or equal to 32. MSB first.
Parameters:    pubDataStream        - Data stream.
               ubBitsToExtract      - Number of bits to extract.
               pulBitStream         - Requested bit stream.
               pusByteOffset        - Byte offset into the data stream.
               pubBitOffset         - Bit offset into the current byte.
Returns:       eSuccess             - Command successfully done.
               eErrorBadParameter   - Invalid parameter.
               eErrorCommandNotDone - Failed to perform requested command.
*/
CCS_ReturnT CCM_DataStreamExtractBits(UBYTE  *pubDataStream,
                                          UBYTE  ubBitsToExtract,
                                          ULONG  *pulBitStream,
                                          USHORT *pusByteOffset,
                                          UBYTE  *pubBitOffset);

/*==========================================================================
End of conditional compilation directive.
==========================================================================*/

#endif  /* CCM_DATASTREAM_H */

/*==========================================================================
End of File.
=========================================================================*/

