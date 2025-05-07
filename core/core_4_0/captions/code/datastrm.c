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
$Revision:   1.1  $$Author:   JOSEPHG  $$Date:   May 23 2005 16:11:16  $
=========================================================================*/

/*=========================================================================
Header files.
=========================================================================*/

/* Implimentation Headers. */

/* Module-scope Headers. */
#include "type.h" 
#include "ucos.h"

#include "cctypes.h"
#include "datastrm.h"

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

static CCS_ReturnT PRV_GetNextBit(UBYTE  *pubStream,
                                      UBYTE  *pubBitData,
                                      USHORT *pusByteOffset,
                                      UBYTE  *pubBitOffset);

/*=========================================================================
Definitions of local (file scope) functions.
=========================================================================*/

static CCS_ReturnT PRV_GetNextBit(UBYTE  *pubStream,
                                      UBYTE  *pubBitData,
                                      USHORT *pusByteOffset,
                                      UBYTE  *pubBitOffset)
{
    CCS_ReturnT tReturn = eSuccess;

    if ((pubStream     != NULL) &&
        (pubBitData    != NULL) &&
        (pusByteOffset != NULL) &&
        (pubBitOffset  != NULL))
    {
        if (*pubBitOffset < 8)
        {
            *pubBitData = (pubStream[*pusByteOffset] & (0x80 >> *pubBitOffset)) ? (1) : (0);

            /* Update bit position. */
            *pubBitOffset = *pubBitOffset + 1;

            if (*pubBitOffset == 8)
            {
                /* Out of range bit offset, reset bit offset and increment byte offset. */
                *pubBitOffset  = 0;
                *pusByteOffset = *pusByteOffset + 1;
            }
        }
        else
        {
            /* Invalid bit offset. */
            tReturn = eErrorCommandNotDone;
        }
    }
    else
    {
        /* Invalid parameter. */
        tReturn = eErrorBadParameter;
    }

    return tReturn;
}

/*=========================================================================
Definitions of external linkage (i.e. public) functions.
=========================================================================*/

/*--------------------------------------------------------------------------
Function Name: CCM_DataStreamExtractBit
*/
CCS_ReturnT CCM_DataStreamExtractBit(UBYTE  *pubDataStream,
                                         UBYTE  *pubBitValue,
                                         USHORT *pusByteOffset,
                                         UBYTE  *pubBitOffset)
{
    CCS_ReturnT tReturn = eSuccess;

    tReturn = PRV_GetNextBit(pubDataStream,
                             pubBitValue,
                             pusByteOffset,
                             pubBitOffset);

    return tReturn;
}

/*--------------------------------------------------------------------------
Function Name: CCM_DataStreamExtractBits
*/
CCS_ReturnT CCM_DataStreamExtractBits(UBYTE  *pubDataStream,
                                          UBYTE  ubBitsToExtract,
                                          ULONG  *pulBitStream,
                                          USHORT *pusByteOffset,
                                          UBYTE  *pubBitOffset)
{
    CCS_ReturnT tReturn = eSuccess;

    if ((pubDataStream != NULL) &&        
        (pulBitStream  != NULL) &&
        (pusByteOffset != NULL) &&
        (pubBitOffset  != NULL))
    {
        if ((ubBitsToExtract > 0) && (ubBitsToExtract <= 32))
        {
            UBYTE ubProcessBitIndex = 0;

            *pulBitStream = 0;

            do
            {
                UBYTE ubBitValue;

                /* Get next bit from data stream. */
                tReturn = PRV_GetNextBit(pubDataStream,
                                         &ubBitValue,
                                         pusByteOffset,
                                         pubBitOffset);

                if (tReturn == eSuccess)
                {
                    *pulBitStream = (*pulBitStream << 0x01) | ubBitValue;

                    ubProcessBitIndex++;
                }

            } while ((tReturn == eSuccess) && (ubProcessBitIndex < ubBitsToExtract));
        }
        else
        {
            /* Invalid parameter. */
            tReturn = eErrorBadParameter;
        }
    }
    else
    {
        /* Invalid parameter. */
        tReturn = eErrorBadParameter;
    }

    return tReturn;
}

/*=========================================================================
End of File.
=========================================================================*/
