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
*  Task/Module Name:   ClosedCaptionDataFilter
*  File Name:          Packet.c
*  Author:             Andy Bolt
*  Creation Date:      18 March 2005
*
*  Description:
*  To decode the 708 closed caption triplets, and strip out packet headers passing on
*  service packets to next layer.
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.17  $$Author:   parryr  $$Date:   Oct 31 2007 12:06:48  $
*  1.0                bolta            18/03/05  First version created
*
******************************************************************************/

/*=========================================================================
Header files.
=========================================================================*/

#include <stdio.h>
#include <stdarg.h>

#include "type.h" 
#include "ucos.h"
#include "apixdbg.h"
#include "cctypes.h"
#include "ccdebug.h"
#include "ccutil.h"
#include "ccbuffer.h"
#include "packet.h"
#include "hditype.h"
#include "hdivideo.h"
#include "decoder.h"
#include "control.h"
#include "datafilt.h"
#include "coredbg.h"

/*==========================================================================
File scope constant definitions.
=========================================================================*/

#define CCM_Packet_ATSC_DTVCCPacketStart 0x03 /**< ATSC header tag */

/*==========================================================================
File scope macros.
=========================================================================*/

/*=========================================================================
Private (i.e. file scope) structures/unions & typedef's.
NB. All structures/unions must be typedef'd.
=========================================================================*/

/** CC packet processing states */
typedef enum
 {
    eCCM_PACKET_LookingForHeader,  /**< looking for header state */
    eCCM_PACKET_CollectingPacket,  /**< collecting packet after found header */
    eCCM_PACKET_Done               /**< all done */
 } CCM_PACKET_STATE_t;

/*=========================================================================
File scope function prototypes.
=========================================================================*/

/*=========================================================================
Local (i.e. static ) variables.
=========================================================================*/

/* indicator that this is the first packet so can not check sequence number */
/* versus previous value. */
static BOOLEAN f_bFirstPacket = TRUE;
/* static store of sequence number to allow checking present versus previous. */
static UBYTE f_ubLastSequenceNumber = 0xff;

/* static variables needed by packet processing because DTVCC packets may span */
/* more than one user_data packet. */
static CCM_PACKET_STATE_t f_tState = eCCM_PACKET_LookingForHeader;
static ULONG              f_ulPacketDataSize = 0;
static ULONG              f_ulOutputBytesThisPkt = 0;

/*=========================================================================
Definitions of local (file scope) functions.
=========================================================================*/

/*=========================================================================
Definitions of external linkage (i.e. public) functions.
=========================================================================*/

/* ----------------------------------------------------------------------*/
/**
 * This function resets the packet layer
 */
void CCM_PACKET_Reset(void)
{
    f_bFirstPacket = TRUE;

    f_tState = eCCM_PACKET_LookingForHeader;
    f_ulPacketDataSize = 0;
    f_ulOutputBytesThisPkt = 0;
}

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
                               BOOLEAN active)
{
    CCS_ReturnT               tReturn = eSuccess;
    ULONG                     ulInputBufTriplets;
    ULONG                     ulCurTriplet;
    UBYTE                     ubPacketSizeCode;
    UBYTE                     * pubCurTriplet;
#ifdef CHECK_DTVCC_SEQUENCE_NUMBER
    UBYTE                     ubSequenceNumber;
#endif
    
    /* Validate Arguments */
    if ((ptInBuf == NULL) || (ptOutBuf == NULL))
    {
        tReturn = eErrorBadParameter;
    }
    else if ((ptInBuf->bInUse == FALSE) || (ptOutBuf->bInUse == FALSE))
    {
        tReturn = eErrorBadParameter;
    }
    else
    {
        ulInputBufTriplets = ptInBuf->ulBufferBytesUsed / 3;

        tReturn = CCM_CCByteBufferResetPeekPtr(ptInBuf);

        if (tReturn == eSuccess)
        {
            tReturn = CCM_CCByteBufferResetPokePtr(ptOutBuf);
        }

        for ( ulCurTriplet=0 ; (ulCurTriplet < ulInputBufTriplets) && (tReturn == eSuccess); ulCurTriplet++ )
        {
            tReturn = CCM_CCByteBufferReadChunk(ptInBuf, 3, &pubCurTriplet);

            if (tReturn == eSuccess)
            {
                switch ( f_tState )
                {
                    case eCCM_PACKET_LookingForHeader:
                    {
                        f_ulOutputBytesThisPkt = 0 ;
                        if ( pubCurTriplet[0] == CCM_Packet_ATSC_DTVCCPacketStart )
                        {
                            tReturn = CCM_CCByteBufferUpdateWritePtr(ptOutBuf);
                            if (tReturn != eSuccess)
                            {
                                CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCM_PACKET_Process", "ERROR updating write ptr after packet start"));
                            }
                            tReturn = CCM_CCByteBufferResetPokePtr(ptOutBuf);
                            if (tReturn != eSuccess)
                            {
                            
                                CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCM_PACKET_Process", "ERROR updating resetting poke ptr after packet start"));
                            }
                            
#ifdef CHECK_DTVCC_SEQUENCE_NUMBER
                            ubSequenceNumber = (pubCurTriplet[1] & 0xC0) >> 6;
                            
                            if (f_bFirstPacket == TRUE)
                            {
                                f_bFirstPacket = FALSE;
                            }
                            else
                            {
                                /* check sequence number */
                                if ( ((ubSequenceNumber == 0) && (f_ubLastSequenceNumber != 3))
                                     || ((ubSequenceNumber != 0) && (ubSequenceNumber - f_ubLastSequenceNumber) != 1) )
                                    {
                                    if (active == TRUE)
                                    {
                                        CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCM_PACKET_Process", "OUT OF SEQUENCE, RESETTING STACK now %d last %d",
                                            ubSequenceNumber,f_ubLastSequenceNumber));
                                        CCS_Control_ResetCCStatus(eCCS_CONTROL_RESET_COLD, FALSE);
                                    }
                                }
                            }
                            f_ubLastSequenceNumber = ubSequenceNumber;
#endif
                            
                            ubPacketSizeCode = pubCurTriplet[1] & 0x3F ;
                            if (ubPacketSizeCode == 0)
                            {
                                ubPacketSizeCode = 64 ;
                            }
                            f_ulPacketDataSize = ((ULONG)ubPacketSizeCode * 2) - 1;

                            if ( f_ulPacketDataSize > ptOutBuf->ulBufferBytesFree)
                            {
                                CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCM_PACKET_Process", "NO ROOM LEFT IN OUTPUT BUFFER, data size %ul, bytes free %ul",
                                        f_ulPacketDataSize,ptOutBuf->ulBufferBytesFree));
                            }
                            else
                            {
                                /* export third byte of header triplet which is packet data */
                                tReturn = CCM_CCByteBufferWriteByte(ptOutBuf, pubCurTriplet[2]);
                                f_ulOutputBytesThisPkt++ ;
                                f_tState = eCCM_PACKET_CollectingPacket ;
                            }
                        }
                        else
                        {
                            tReturn = CCM_CCByteBufferUpdateReadPtr(ptInBuf);
                        }
                    }
                    break;

                    case eCCM_PACKET_CollectingPacket :
                    {
                        /* put in check here when in collecting packet state just in case the DTVCC packet length */
                        /* is wrong in which case need to look for the DTVCC pkt start to know that we have reached */
                        /* the end of a DTVCC packet. */
                        if ( pubCurTriplet[0] == CCM_Packet_ATSC_DTVCCPacketStart )
                        {
                            f_ulOutputBytesThisPkt = 0;
                            tReturn = CCM_CCByteBufferUpdateWritePtr(ptOutBuf);
                            if (tReturn != eSuccess)
                            {
                                CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCM_PACKET_Process", "ERROR updating write ptr after collecting & packet start"));
                            }
                            tReturn = CCM_CCByteBufferResetPokePtr(ptOutBuf);
                            if (tReturn != eSuccess)
                            {
                                CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCM_PACKET_Process", "ERROR updating resetting poke ptr after collecting & packet start"));
                            }
                            
#ifdef CHECK_DTVCC_SEQUENCE_NUMBER
                            ubSequenceNumber = (pubCurTriplet[1] & 0xC0) >> 6;
                            
                            if (f_bFirstPacket == TRUE)
                            {
                                f_bFirstPacket = FALSE;
                            }
                            else
                            {
                                /* check sequence number */
                                if ( ((ubSequenceNumber == 0) && (f_ubLastSequenceNumber != 3))
                                     || ((ubSequenceNumber != 0) && (ubSequenceNumber - f_ubLastSequenceNumber) != 1) )
                                {
                                    if (active == TRUE)
                                    {
                                        CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCM_PACKET_Process", "OUT OF SEQUENCE, RESETTING STACK now %d last %d",
                                            ubSequenceNumber,f_ubLastSequenceNumber));
                                    
                                        CCS_Control_ResetCCStatus(eCCS_CONTROL_RESET_COLD, FALSE);
                                    }
                                }
                            }
                            f_ubLastSequenceNumber = ubSequenceNumber;
#endif
                            
                            ubPacketSizeCode = pubCurTriplet[1] & 0x3F ;
                            if (ubPacketSizeCode == 0)
                            {
                                ubPacketSizeCode = 64 ;
                            }
                            f_ulPacketDataSize = ((ULONG)ubPacketSizeCode * 2) - 1;

                            if ( f_ulPacketDataSize > ptOutBuf->ulBufferBytesFree)
                            {
                                tReturn = eErrorNoMemory;
                                f_tState = eCCM_PACKET_Done;
                                CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCM_PACKET_Process", "NO ROOM LEFT IN OUTPUT BUFFER, data size, bytes free",
                                        f_ulPacketDataSize,ptOutBuf->ulBufferBytesFree));
                            }
                            else
                            {
                                /* export third byte of header triplet which is packet data */
                                tReturn = CCM_CCByteBufferWriteByte(ptOutBuf, pubCurTriplet[2]);
                                f_ulOutputBytesThisPkt++ ;

                                f_tState = eCCM_PACKET_CollectingPacket ;
                            }
                        }
                        else
                        {
                            tReturn = CCM_CCByteBufferWriteByte(ptOutBuf, pubCurTriplet[1]);
                            tReturn = CCM_CCByteBufferWriteByte(ptOutBuf, pubCurTriplet[2]);
                            f_ulOutputBytesThisPkt += 2 ;
                        }
                    }
                    break;

                    default:
                        break;
                        
                }
            }

            /*
             * Process sequential states.
             */
            if ((f_tState == eCCM_PACKET_CollectingPacket) && (f_ulOutputBytesThisPkt >= f_ulPacketDataSize))
            {                
                f_tState = eCCM_PACKET_LookingForHeader;
            }

            if ( f_tState == eCCM_PACKET_Done )
            {
                break;
            }
        } /* for (each triplet) */

        tReturn = CCM_CCByteBufferUpdateReadPtr(ptInBuf);
        if (tReturn != eSuccess)
        {
            CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCM_PACKET_Process", "ERROR updating ptInBuf read ptr"));
        }

        tReturn = CCM_CCByteBufferUpdateWritePtr(ptOutBuf);
        if (tReturn != eSuccess)
        {
            CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCM_PACKET_Process", "ERROR updating ptOutBuf write ptr"));
        }

    }

    return tReturn;

}

