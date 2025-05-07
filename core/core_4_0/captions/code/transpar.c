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
*  File Name:               TransPar.c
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
*  $Revision:   1.17  $$Author:   ParryR  $$Date:   Jul 25 2007 12:08:28  $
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

#include "type.h"
#include "apitype.h"
#include "apixdbg.h"

#include "cctypes.h"

#include "ucos.h"


#include "transmux.h"
#include "decoder.h"
#include "trans.h"
#include "datastrm.h"
#include "transpar.h"
#include "ccdebug.h"

#include <stdarg.h>
#include "coredbg.h"

#define CCM_TRANSPORT_PARSE_DETECTED_608      1 /**< 608 packet detected */
#define CCM_TRANSPORT_PARSE_DETECTED_608LA    2 /**< 608LA packet detected */
#define CCM_TRANSPORT_PARSE_DETECTED_DTVCC    4 /**< DTVCC packet detected */

/*==========================================================================
File scope constant definitions.
=========================================================================*/

/*==========================================================================
File scope macros.
=========================================================================*/

 /* ATSC bit flags and defines : for clarity */ 

#define ATSC_A53E_CC_VALID (0x04)
#define ATSC_A53E_CC_MARKER_BITS (0xF8)
#define ATSC_A53E_CC_COUNT (0x1F)
#define ATSC_A53E_TYPE_CC_DATA (0x03)
#define ATSC_A53E_CC_PROCESS_DATA_FLAG (0x40)
#define ATSC_A53E_CC_ADDITOINAL_DATA_FLAG (0x20)
#define ATSC_A53E_CC_DATA_TYPE_OFFSET (0x04)

#define ATSC_A53E_CC_TYPE (0x03)

#define ATSC_A53E_DTVCC_TYPE (0x02)
#define ATSC_A53E_DTVCC_START_PCKT (0x02)
#define ATSC_A53E_DTVCC_DATA_PCKT  (0x00)

#define ATSC_A53E_NTSC_TYPE (0x00)
#define ATSC_A53E_NTSC_FIELD_2 (0x02)
#define ATSC_A53E_NTSC_FIELD_1 (0x00)
#define ATSC_IDENTIFIER (0x47413934)

/*=========================================================================
Private (i.e. file scope) structures/unions & typedef's.
NB. All structures/unions must be typedef'd.
=========================================================================*/

/*=========================================================================
File scope function prototypes.
=========================================================================*/

/****************************************************************************
 *
 *  Function Name : PRV_TransportParse_ParseDSSPictureUserData
 *  Description   : This function parses a buffer of MPEG picture user data, looking for
 *                  valid CC bytes.  It assumes that the user data is in the legacy dss format.
 *
 *  Arguments In  : pubInputBuf         - user data to parse
 *                  ulInputBufSize      - num bytes of user data
 *                  pt608BufInfo       - found 608 bytes go here if not NULL
 *                  
 *                   
 *  Modifies      :
 *  Returns       : bitmask of CCM_TRANSPORT_PARSE_DETECTED_608 or not detected
 *    
 ******************************************************************************/
ULONG PRV_TransportParse_ParseDSSPictureUserData(
                UBYTE *     pubInputBuf, 
                ULONG       ulInputBufSize, 
                CCM_TRANSPORT_OutBufferInfoT *  pt608BufInfo,
                UBYTE * pubTypesFound);

/****************************************************************************
 *
 *  Function Name : PRV_TransportParse_ParseATSC053PictureUserData
 *  Description   : This function parses a buffer of MPEG picture user data, looking for
 *                  valid CC bytes.  It assumes that the user data is in the ATSC 053
 *                  format.
 *
 *  Arguments In  : pubInputBuf         - user data to parse
 *                  pt608BufInfo       - found 608 bytes go here if not NULL
 *                  ptDTVCCBufInfo       - found DTVCC bytes go here if not NULL
 *                  
 *                   
 *  Modifies      :
 *  Returns       : bitmask of CCM_TRANSPORT_PARSE_DETECTED_608 and/or CCM_TRANSPORT_PARSE_DETECTED_DTVCC
 *    
 ******************************************************************************/
ULONG PRV_TransportParse_ParseATSC053PictureUserData(
                UBYTE *     pubInputBuf, 
                CCM_TRANSPORT_OutBufferInfoT *  pt608BufInfo, 
                CCM_TRANSPORT_OutBufferInfoT *  ptDTVCCBufInfo,
                UBYTE * pubTypesFound);


 /****************************************************************************
  *
  *  Function Name : PRV_TransportParse_SEIUserData
  *  Description   : This function parses a buffer of MPEG picture user data, looking for
  *                  valid CC bytes.  It assumes that the user data is in the ATSC 053
  *                  format.
  *
  *  Arguments In  : pubInputBuf         - user data to parse
  *                  pt608BufInfo        - found 608 bytes go here if not NULL
  *                  ptDTVCCBufInfo      - found DTVCC bytes go here if not NULL
  *                  pubTypesFound  - mask of the various types found in the stream
  *                  
  *  Modifies      :
  *  Returns       : bitmask of CCM_TRANSPORT_PARSE_DETECTED_608 
  *                           and/or CCM_TRANSPORT_PARSE_DETECTED_DTVCC
  *    
  ******************************************************************************/
 
 ULONG PRV_TransportParse_ParseSEIUserData(
                 UBYTE *     pubInputBuf, 
                 CCM_TRANSPORT_OutBufferInfoT *  pt608BufInfo, 
                 CCM_TRANSPORT_OutBufferInfoT *  ptDTVCCBufInfo,
                 UBYTE * pubTypesFound);


 /****************************************************************************
 *
 *  Function Name : PRV_TransportParse_ParseDVS157PictureUserData
 *  Description   : This function parses a buffer of MPEG picture user data, looking for
 *                  valid CC bytes.  It assumes that the user data is in the DVS 157
 *                  format. 
 *
 *  Arguments In  : pubInputBuf         - user data to parse
 *                  ulInputBufSize      - num bytes of user data
 *                  ulPicInfo           - pic info from MPEG library
 *                  pt608BufInfo        - found 608 bytes go here if not NULL
 *                  
 *                   
 *  Modifies      :
 *  Returns       : bitmask of CCM_TRANSPORT_PARSE_DETECTED_608 
 *    
 ******************************************************************************/
ULONG PRV_TransportParse_ParseDVS157PictureUserData(
            UBYTE *     pubInputBuf, 
            ULONG       ulPicInfo, 
            CCM_TRANSPORT_OutBufferInfoT *  pt608BufInfo,
            UBYTE * pubTypesFound);

 /****************************************************************************
 *
 *  Function Name : PRV_TransportParse_GetFieldFromPictureInfo
 *  Description   : urns field from picture info
 *
 *
 *  Arguments In  : pubBuf - data buffer
 *                  pusByteOff - byte offset
 *                  pubBitOff - bit offset
 *                  ulNumBytes - number of bytes in buffer
 *                  
 *                   
 *  Modifies      :
 *  Returns       : field
 *    
 ******************************************************************************/

UBYTE PRV_TransportParse_GetFieldFromPictureInfo(
                    ULONG ulMainPicInfo,
                    ULONG ulIndex,
                    ULONG ulNumPairs);

 /****************************************************************************
 *
 *  Function Name : PRV_TransportParse_NextStartCode
 *  Description   : Gets next start code
 *
 *
 *  Arguments In  : pubBuf - data buffer
 *                  pusByteOff - byte offset
 *                  pubBitOff - bit offset
 *                  ulNumBytes - number of bytes in buffer
 *                  
 *                   
 *  Modifies      :
 *  Returns       : eSuccess - all went ok
 *    
 ******************************************************************************/
CCS_ReturnT PRV_TransportParse_NextStartCode(
                    UBYTE * pubBuf, 
                    USHORT * pusByteOff, 
                    UBYTE * pubBitOff, 
                    ULONG ulNumBytes);

/*=========================================================================
Local (i.e. static ) variables.
=========================================================================*/

/*=========================================================================
Definitions of local (file scope) functions.
=========================================================================*/

/****************************************************************************
 *
 *  Function Name : PRV_TransportParse_NextStartCode
 *  Description   : Gets next start code
 *
 *
 *  Arguments In  : pubBuf - data buffer
 *                  pusByteOff - byte offset
 *                  pubBitOff - bit offset
 *                  ulNumBytes - number of bytes in buffer
 *                  
 *                   
 *  Modifies      :
 *  Returns       : eSuccess - all went ok
 *    
 ******************************************************************************/

CCS_ReturnT PRV_TransportParse_NextStartCode(
                     UBYTE * pubBuf, 
                     USHORT * pusByteOff, 
                     UBYTE * pubBitOff, 
                     ULONG ulNumBytes)
{
    UBYTE ubBitValue;
    ULONG ulBitStream;
    USHORT usByteOffOld;
    CCS_ReturnT tReturn = eSuccess;

    
    /* first, get byte aligned */
    while ( *pubBitOff != 0)
    {
        tReturn = CCM_DataStreamExtractBit(pubBuf, &ubBitValue, pusByteOff, pubBitOff);
        if(tReturn)
        {
            return tReturn;
        }
    }

    /* search for the StartCode pattern, 0x000001 */
    usByteOffOld = *pusByteOff;
    (void) CCM_DataStreamExtractBits(pubBuf, 24, &ulBitStream, pusByteOff, pubBitOff);

    while (ulBitStream != 0x000001)
    {
        *pusByteOff = usByteOffOld;

        /* Advance 1 byte through the buffer : consume one byte */
        tReturn = CCM_DataStreamExtractBits(pubBuf, 8, &ulBitStream, pusByteOff, pubBitOff);
        usByteOffOld = *pusByteOff;
        if(tReturn)
        {
            return tReturn;
        }
        
        /* the - 3 matches the number of whole bytes read below and stops us searching past the end of the buffer */
        /* Need to prevent an overflow when the numBytes is below 0 */
        /* NOTE: This is effectively the main breakout point if we ended up scanning a corrupt */
        /* or empty buffer. */
        if (ulNumBytes < 3 ||
            usByteOffOld >= ulNumBytes - 3)
        {
            /* gone too far */
            return eErrorCommandNotDone;
        }

        tReturn = CCM_DataStreamExtractBits(pubBuf, 24, &ulBitStream, pusByteOff, pubBitOff);
        if(tReturn)
        {
            return tReturn;
        }
    }
    
    return eSuccess;
}

/*------------------------------------------------------------------------*/
/****************************************************************************
 *
 *  Function Name : PRV_TransportParse_ParseATSC053PictureUserData
 *  Description   : This function parses a buffer of MPEG picture user data, looking for
 *                  valid CC bytes.  It assumes that the user data is in the ATSC 053
 *                  format.
 *
 *  Arguments In  : pubInputBuf         - user data to parse
 *                  pt608BufInfo        - found 608 bytes go here if not NULL
 *                  ptDTVCCBufInfo      - found DTVCC bytes go here if not NULL
 *                  pubTypesFound  - mask of the various types found in the stream
 *                  
 *  Modifies      :
 *  Returns       : bitmask of CCM_TRANSPORT_PARSE_DETECTED_608 and/or CCM_TRANSPORT_PARSE_DETECTED_DTVCC
 *    
 ******************************************************************************/
ULONG PRV_TransportParse_ParseATSC053PictureUserData(
                UBYTE *     pubInputBuf, 
                CCM_TRANSPORT_OutBufferInfoT *  pt608BufInfo, 
                CCM_TRANSPORT_OutBufferInfoT *  ptDTVCCBufInfo,
                UBYTE * pubTypesFound)
{
    ULONG       ulRetCode = 0;     
    ULONG i;              /* index into pubInputBuf */
    ULONG ulNumCCPairs;     /* pairs in user data, not all nec. valid */
    UBYTE ubCCType;
    UBYTE ubDTVCCType;
    BOOLEAN bFound608 = FALSE;
    BOOLEAN bFound708 = FALSE;
    
    i = ATSC_A53E_CC_DATA_TYPE_OFFSET;

    /* process user_data_type 0x03 - byte wide value */
    if (pubInputBuf[i] == ATSC_A53E_TYPE_CC_DATA)
    {
        ULONG j;
        /* Step past the data type code */ 
        i++;
        /* if process_cc_data_flag !=set, return */
        if ( ! (pubInputBuf[i] & ATSC_A53E_CC_PROCESS_DATA_FLAG) ) 
        {
            return(ulRetCode);
        }

        /* get the number of triplets */
        ulNumCCPairs = ((ULONG)pubInputBuf[i]) & ATSC_A53E_CC_COUNT;
        i++;    /* skip CC data control byte */
        i++;    /* skip the reserved byte */ 
        for (j = 0; j < ulNumCCPairs; j++)
        {
            if ( (pubInputBuf[i] & ATSC_A53E_CC_MARKER_BITS) != ATSC_A53E_CC_MARKER_BITS )
            {
                /* ulMarker bits not correct */
            }

            /* Check here as the data can be marked as invalid  */ 
            if ( !(pubInputBuf[i] & ATSC_A53E_CC_VALID) )
            {
                /* if cc_valid != 1, continue to next pair  / triplet */
                i += 3;
                continue;
            }

            /* 00 - NTSC field 1
               01 - NTSC field 2
               10 - DTVCC DATA pckt
               11 - DTVCC START pckt
            */ 
            ubCCType     = pubInputBuf[i] & ATSC_A53E_CC_TYPE;
            ubDTVCCType  = pubInputBuf[i] & ATSC_A53E_DTVCC_TYPE;

            /* notify the presence of 608/708 triplets */
            if (ubDTVCCType)
            {
                if ( !bFound708 )
                {
                    bFound708 = TRUE;
                }
            }
            else
            {
                if ( !bFound608 )
                {
                    bFound608 = TRUE;
                }
            }
            
            if ( ubDTVCCType )
            {
                /*
                 * For DTVCC, output 3 bytes
                 *     [0]: ulCCType
                 *     [1]: DTVCC Byte[0]
                 *     [2]: DTVCC Byte[1]
                 */
                ulRetCode |= CCM_TRANSPORT_PARSE_DETECTED_DTVCC;

                if ( ptDTVCCBufInfo )
                {
                    /* make sure we have enough room */
                    if ( (ptDTVCCBufInfo->ulOutputBytesProduced + 3) > ptDTVCCBufInfo->ulOutputBufSize )
                    {
                        /* not enough room, error */
                        ptDTVCCBufInfo->CCError = eErrorNoMemory;
                    }
                    else
                    {
                        ptDTVCCBufInfo->pubOutputBuf[ (ptDTVCCBufInfo->ulOutputBytesProduced) + 0 ] = ubCCType;
                        ptDTVCCBufInfo->pubOutputBuf[ (ptDTVCCBufInfo->ulOutputBytesProduced) + 1 ] = pubInputBuf[i+1];
                        ptDTVCCBufInfo->pubOutputBuf[ (ptDTVCCBufInfo->ulOutputBytesProduced) + 2 ] = pubInputBuf[i+2];
                        ptDTVCCBufInfo->ulOutputBytesProduced += 3;
                    }
                }
            }
            else
            { 
                /*
                 * For 608, output 3 bytes
                 *     [0]: field
                 *     [1]: CC Byte[0]
                 *     [2]: CC Byte[1]
                 */
                ulRetCode |= CCM_TRANSPORT_PARSE_DETECTED_608;

                if ( pt608BufInfo )
                {
                    /* make sure we have enough room */
                    if ( (pt608BufInfo->ulOutputBytesProduced + 3) > pt608BufInfo->ulOutputBufSize )
                    {
                        /* not enough room, error */
                        pt608BufInfo->CCError = eErrorNoMemory;
                    }
                    else
                    {
                        pt608BufInfo->pubOutputBuf[ (pt608BufInfo->ulOutputBytesProduced) + 0 ] = ubCCType + 1;
                        pt608BufInfo->pubOutputBuf[ (pt608BufInfo->ulOutputBytesProduced) + 1 ] = pubInputBuf[i+1];
                        pt608BufInfo->pubOutputBuf[ (pt608BufInfo->ulOutputBytesProduced) + 2 ] = pubInputBuf[i+2];
                        pt608BufInfo->ulOutputBytesProduced += 3;
                    }
                }
            }

            /* Next triplet */ 
            i += 3;
        }
    }

    /* state which CC types have been found */
    *pubTypesFound = 0;

    if ( bFound608 )
    {
        *pubTypesFound |= CC_TRANSPORT_608_PRESENT;
    }

    if ( bFound708 )
    {
        *pubTypesFound |= CC_TRANSPORT_708_PRESENT;
    }
    
    return ulRetCode;
    
}

/****************************************************************************
 *
 *  Function Name : PRV_TransportParse_SEIUserData
 *  Description   : This function parses a buffer of MPEG_4 picture user data, looking for
 *                  valid CC bytes.  It assumes that the cc_data is in the ATSC 053
 *                  format.
 *
 *      NOTE: there is some confusion over te exact bit patterns before the cc_data
 *                  here we have gone for the version matches the SEI data in the HD streams
 *
 *  Arguments In  : pubInputBuf         - user data to parse
 *                  pt608BufInfo        - found 608 bytes go here if not NULL
 *                  ptDTVCCBufInfo      - found DTVCC bytes go here if not NULL
 *                  pubTypesFound  - mask of the various types found in the stream
 *                  
 *  Modifies      :
 *  Returns       : bitmask of CCM_TRANSPORT_PARSE_DETECTED_608 
 *                           and/or CCM_TRANSPORT_PARSE_DETECTED_DTVCC
 *    
 ******************************************************************************/

ULONG PRV_TransportParse_ParseSEIUserData(
                UBYTE *     pubInputBuf, 
                CCM_TRANSPORT_OutBufferInfoT *  pt608BufInfo, 
                CCM_TRANSPORT_OutBufferInfoT *  ptDTVCCBufInfo,
                UBYTE * pubTypesFound)
{
    ULONG       ulRetCode = 0;     
    USHORT i;              /* index into pubInputBuf */
    UBYTE ubNumCCPairs;     /* pairs in user data, not all nec. valid */
    UBYTE ubCCType;
    UBYTE ubDTVCCType;
    BOOLEAN bFound608 = FALSE;
    BOOLEAN bFound708 = FALSE;
    BOOLEAN is_dtv_specific = TRUE;

    /* this is extra to the ATSC A/53E data standards */ 
    UBYTE user_data_code_length = 0;
    UBYTE user_data_code_type = 0;
    UBYTE user_data_guessed_length = 0;
    UBYTE itu_t_t35_country_code = 0;
    USHORT itu_t_t35_manufacturer_code = 0;
    UBYTE itu_t_t35_payload_size = 0;   /* Really unsure about this but all the initial data is unused */
    
    /* 
    *  step past the initial header data should be just 0x04 
    *  get extra informatio for reference - not actually used later
    */  
    i = 0x01; 
    itu_t_t35_payload_size          = pubInputBuf [i++];
    itu_t_t35_country_code          = pubInputBuf [i++];
    itu_t_t35_manufacturer_code     = pubInputBuf [i++]<<8;
    itu_t_t35_manufacturer_code     |= pubInputBuf [i++];

    user_data_code_length = user_data_code_length; /* lint */
    user_data_code_type = user_data_code_type; /* lint */
    user_data_guessed_length = user_data_guessed_length; /* lint */
    itu_t_t35_country_code = itu_t_t35_country_code; /* lint */
    itu_t_t35_manufacturer_code = itu_t_t35_manufacturer_code; /* lint */
    itu_t_t35_payload_size = itu_t_t35_payload_size; /* lint */

    /* Although MPEG_4 this is going to be 053 after this point */
   
    if(ATSC_IDENTIFIER == ((pubInputBuf[i] << 24) | (pubInputBuf[i+1] << 16) | (pubInputBuf[i+2] << 8) | (pubInputBuf[i+3])))
    {
        /* 
         * In case of H.264, MPEG 4 ,  atsc identifier is inserted after the manufacture code
         * Skip the atsc identifier
         */
        is_dtv_specific = FALSE;
        i += 4;
    }
   
    if ((user_data_code_type = pubInputBuf[i]) == ATSC_A53E_TYPE_CC_DATA)
    {
        USHORT j;
        /* Step past the data type code */ 
        i++;

        /* extra BYTE for length here in SEI data stream, atsc goes straight to the cc_data */ 
        /* This seems to contradict the cc_count in the next byte */ 
        if (is_dtv_specific)
        {
            /* user data code will be present only in case of dtv specific cc stream */
            user_data_code_length = pubInputBuf [i];
            i++;
        }
        
        /* if process_cc_data_flag !=set, return */
        /* Use the ATSC A/53E standard for now */
        /* So Check the bit 6 rather than 8 here */
        if ( (pubInputBuf[i] & 0x40)  == 0x00)
        {
            return(ulRetCode);
        }

        /* This should be 7 bits here and 5 in ATSC 053. */
/*         ubNumCCPairs = pubInputBuf[i] & 0x7F; */
        /* Use the ATSC A/53E standard for now */
        ubNumCCPairs = pubInputBuf[i] & 0x1F;
        i++;    /* skip CC data control byte */

        /* This is actually present */
        /* Use the ATSC A/53E standard for now */
        i++;    /* skip the reserved byte */ 

        /* Fom here EIA 708/608 */
        for (j = 0; j < ubNumCCPairs; j++)
        {
            if ( (pubInputBuf[i] & 0xF8) != 0xF8 )
            {
                /* Marker bits not correct but so what fw */
            }

            /* Check here as the data can be marked as invalid  */ 
            if ( !(pubInputBuf[i] & ATSC_A53E_CC_VALID) ) 
            {
                /* if cc_valid != 1, continue to next pair  / triplet */
                i += 3;
                continue;
            }

            /* 00 - NTSC field 1
               01 - NTSC field 2
               10 - DTVCC DATA pckt
               11 - DTVCC START pckt
            */ 
            ubCCType     = pubInputBuf[i] & ATSC_A53E_CC_TYPE;
            ubDTVCCType  = pubInputBuf[i] & ATSC_A53E_DTVCC_TYPE;

            /* notify the presence of 608/708 triplets */
            if (ubDTVCCType)
            {
                if ( !bFound708 )
                {
                    bFound708 = TRUE;
                }
            }
            else
            {
                if ( !bFound608 )
                {
                    bFound608 = TRUE;
                }
            }
            
            if ( ubDTVCCType )
            {
                /*
                 * For DTVCC, output 3 bytes
                 *     [0]: ulCCType
                 *     [1]: DTVCC Byte[0]
                 *     [2]: DTVCC Byte[1]
                 */
                ulRetCode |= CCM_TRANSPORT_PARSE_DETECTED_DTVCC;

                if ( ptDTVCCBufInfo )
                {
                    /* make sure we have enough room */
                    if ( (ptDTVCCBufInfo->ulOutputBytesProduced + 3) > ptDTVCCBufInfo->ulOutputBufSize )
                    {
                        /* not enough room, error */
                        ptDTVCCBufInfo->CCError = eErrorNoMemory;
                    }
                    else
                    {
                        ptDTVCCBufInfo->pubOutputBuf[ (ptDTVCCBufInfo->ulOutputBytesProduced) + 0 ] = ubCCType;
                        ptDTVCCBufInfo->pubOutputBuf[ (ptDTVCCBufInfo->ulOutputBytesProduced) + 1 ] = pubInputBuf[i+1];
                        ptDTVCCBufInfo->pubOutputBuf[ (ptDTVCCBufInfo->ulOutputBytesProduced) + 2 ] = pubInputBuf[i+2];
                        ptDTVCCBufInfo->ulOutputBytesProduced += 3;
                    }
                }
            }
            else
            { 
                /*
                 * For 608, output 3 bytes
                 *     [0]: field
                 *     [1]: CC Byte[0]
                 *     [2]: CC Byte[1]
                 */
                ulRetCode |= CCM_TRANSPORT_PARSE_DETECTED_608;

                if ( pt608BufInfo )
                {
                    /* make sure we have enough room */
                    if ( (pt608BufInfo->ulOutputBytesProduced + 3) > pt608BufInfo->ulOutputBufSize )
                    {
                        /* not enough room, error */
                        pt608BufInfo->CCError = eErrorNoMemory;
                    }
                    else
                    {
                        pt608BufInfo->pubOutputBuf[ (pt608BufInfo->ulOutputBytesProduced) + 0 ] = ubCCType + 1;
                        pt608BufInfo->pubOutputBuf[ (pt608BufInfo->ulOutputBytesProduced) + 1 ] = pubInputBuf[i+1];
                        pt608BufInfo->pubOutputBuf[ (pt608BufInfo->ulOutputBytesProduced) + 2 ] = pubInputBuf[i+2];
                        pt608BufInfo->ulOutputBytesProduced += 3;
                    }
                }
            }

            /* Next triplet */ 
            i += 3;
        }
    }

    /* state which CC types have been found */
    *pubTypesFound = 0;

    if ( bFound608 )
    {
        *pubTypesFound |= CC_TRANSPORT_608_PRESENT;
    }

    if ( bFound708 )
    {
        *pubTypesFound |= CC_TRANSPORT_708_PRESENT;
    }
    
    return ulRetCode;
    
}

/****************************************************************************
 *
 *  Function Name : PRV_TransportParse_ParseDVS157PictureUserData
 *  Description   : This function parses a buffer of MPEG picture user data, looking for
 *                  valid CC bytes.  It assumes that the user data is in the DVS 157
 *                  format. 
 *
 *  Arguments In  : pubInputBuf         - user data to parse
 *                  ulInputBufSize      - num bytes of user data
 *                  ulPicInfo           - pic info from MPEG library
 *                  pt608BufInfo        - found 608 bytes go here if not NULL
 *                  
 *                   
 *  Modifies      :
 *  Returns       : bitmask of CCM_TRANSPORT_PARSE_DETECTED_608 
 *    
 ******************************************************************************/
ULONG PRV_TransportParse_ParseDVS157PictureUserData(
            UBYTE *     pubInputBuf, 
            ULONG       ulPicInfo, 
            CCM_TRANSPORT_OutBufferInfoT *  pt608BufInfo,
            UBYTE * pubTypesFound)
{
    ULONG ulRetCode = 0;
    USHORT usByteOff = 0;
    UBYTE ubBitOff = 0;
    ULONG ulReturnedBitStream = 0;
    ULONG ulFieldNum;
    ULONG ulLineOffset;
/*    ULONG ulPriority; */
/*    ULONG ulMarker; */
    UBYTE ubCCData[2];
    UBYTE reverse_bit = 0;
    
    ULONG ulNumCCPairs;      /* pairs in user data, not all nec. valid */
    BOOLEAN bFound608 = FALSE;
    

    /* process user_data_type 0x03 */
    (void) CCM_DataStreamExtractBits(pubInputBuf, 8, &ulReturnedBitStream, &usByteOff, &ubBitOff);
    if (ulReturnedBitStream == 0x03)
    {
        ULONG j;

        /* ignore the next 7 bits */
        (void) CCM_DataStreamExtractBits(pubInputBuf, 7, &ulReturnedBitStream, &usByteOff, &ubBitOff);

        /* check vbi_data_flag */
        (void) CCM_DataStreamExtractBits(pubInputBuf, 1, &ulReturnedBitStream, &usByteOff, &ubBitOff);
        if (ulReturnedBitStream != 1)
        {
            /* vbi_data_flag not set, get out */
            ulRetCode = (ULONG)eErrorCommandNotDone;
            return ulRetCode;
        }

        /* the next 5 bits are the cc_count */
        (void) CCM_DataStreamExtractBits(pubInputBuf, 5, &ulReturnedBitStream, &usByteOff, &ubBitOff);
        ulNumCCPairs = ulReturnedBitStream;
        
        for ( j=0; j < ulNumCCPairs; j++ )
        {
            /* cc_ulPriority:  2 bits */
            (void) CCM_DataStreamExtractBits(pubInputBuf, 2, &ulReturnedBitStream, &usByteOff, &ubBitOff);
            /* ulPriority = ulReturnedBitStream; */

            /* ulFieldNumber:  2 bits */
            (void) CCM_DataStreamExtractBits(pubInputBuf, 2, &ulReturnedBitStream, &usByteOff, &ubBitOff);
            ulFieldNum = ulReturnedBitStream;

            /* ulLineOffset:  5 bits */
            (void) CCM_DataStreamExtractBits(pubInputBuf, 5, &ulReturnedBitStream, &usByteOff, &ubBitOff);
            ulLineOffset = ulReturnedBitStream;

            /* ubCCData_1[1:8]   8 bits (bit reversed) */
            (void) CCM_DataStreamExtractBits(pubInputBuf, 8, &ulReturnedBitStream, &usByteOff, &ubBitOff);
            ubCCData[0] = (UBYTE)ulReturnedBitStream;
            reverse_bit = ((ubCCData[0]  & 0x01) << 7) |
                            ((ubCCData[0] & 0x02) << 5) |
                            ((ubCCData[0] & 0x04) << 3) |
                            ((ubCCData[0] & 0x08) << 1) |
                            ((ubCCData[0] & 0x10) >> 1) |
                            ((ubCCData[0] & 0x20) >> 3) |
                            ((ubCCData[0] & 0x40) >> 5) |
                            ((ubCCData[0] & 0x80) >> 7);
            ubCCData[0] = (UBYTE)reverse_bit;

            reverse_bit = 0;
            /* ubCCData_2[1:8]   8 bits (bit reversed) */
            (void) CCM_DataStreamExtractBits(pubInputBuf, 8, &ulReturnedBitStream, &usByteOff, &ubBitOff);
            ubCCData[1] = (UBYTE)ulReturnedBitStream;
            reverse_bit = ((ubCCData[1]  & 0x01) << 7) |
                            ((ubCCData[1] & 0x02) << 5) |
                            ((ubCCData[1] & 0x04) << 3) |
                            ((ubCCData[1] & 0x08) << 1) |
                            ((ubCCData[1] & 0x10) >> 1) |
                            ((ubCCData[1] & 0x20) >> 3) |
                            ((ubCCData[1] & 0x40) >> 5) |
                            ((ubCCData[1] & 0x80) >> 7);
            ubCCData[1] = (UBYTE)reverse_bit;

            /* ulMarker_bit:  1 bits */
            (void) CCM_DataStreamExtractBits(pubInputBuf, 1, &ulReturnedBitStream, &usByteOff, &ubBitOff);
            /* ulMarker = ulReturnedBitStream; */

            if ( ulFieldNum != 0   &&   ulLineOffset == 11 )
            {
                
                /* notify the presence of 608 */
                if ( !bFound608 )
                {
                    bFound608 = TRUE;
                }

                ulRetCode |= CCM_TRANSPORT_PARSE_DETECTED_608;

                if ( pt608BufInfo )
                {
                    /* make sure we have enough room */
                    if ( (pt608BufInfo->ulOutputBytesProduced + 3) > pt608BufInfo->ulOutputBufSize )
                    {
                        /* not enough room, error */
                        pt608BufInfo->CCError = eErrorNoMemory;
                    }
                    else
                    {
                        pt608BufInfo->pubOutputBuf[ (pt608BufInfo->ulOutputBytesProduced) + 0 ] = PRV_TransportParse_GetFieldFromPictureInfo(ulPicInfo,j,ulNumCCPairs);
                        pt608BufInfo->pubOutputBuf[ (pt608BufInfo->ulOutputBytesProduced) + 1 ] = ubCCData[0];
                        pt608BufInfo->pubOutputBuf[ (pt608BufInfo->ulOutputBytesProduced) + 2 ] = ubCCData[1];
                        pt608BufInfo->ulOutputBytesProduced += 3;
                    }
                }
            }

        } /* for each pair */
        
    } /* if type == 03 */

    /* state which CC types have been found */
    *pubTypesFound = 0;

    if ( bFound608 )
    {
        *pubTypesFound |= CC_TRANSPORT_608_PRESENT;
    }

    return ulRetCode;
    
}

/****************************************************************************
 *
 *  Function Name : PRV_TransportParse_ParseDSSPictureUserData
 *  Description   : This function parses a buffer of MPEG picture user data, looking for
 *                  valid CC bytes.  It assumes that the user data is in the legacy dss format.
 *
 *  Arguments In  : pubInputBuf         - user data to parse
 *                  ulInputBufSize      - num bytes of user data
 *                  pt608BufInfo        - found 608 bytes go here if not NULL
 *                  pubTypesFound       - byte holding type of caption found in stream info
 *                 
 *  Modifies      :
 *  Returns       : bitmask of CCM_TRANSPORT_PARSE_DETECTED_608 or not detected
 *    
 ******************************************************************************/

ULONG PRV_TransportParse_ParseDSSPictureUserData(
                UBYTE *     pubInputBuf, 
                ULONG       ulInputBufSize, 
                CCM_TRANSPORT_OutBufferInfoT *  pt608BufInfo,
                UBYTE * pubTypesFound)
{
    ULONG  ulRetCode = 0;
    UBYTE  ubUserDataLength = 0;
    UBYTE  ubUserDataType = 0;
    ULONG  i = 0;

    BOOLEAN bFound608 = FALSE;
    BOOLEAN breakLoop = FALSE;
#ifdef CAPTIONS_DTVLA_USED
    BOOLEAN bFound608LA = FALSE;
    UBYTE ubServicesFound = 0x00;
#endif

    while (i < ulInputBufSize)
    {
        if ((pubInputBuf[i] == 0x00) && (pubInputBuf[i+1] == 0x00) && (pubInputBuf[i+2] == 0x01))
        {
            breakLoop = TRUE;
        }
        else
        {
            /* Note 0xff is a valid value for Data Length so don't add 1 to it!
            ** This means that we now actually have one more data byte than
            ** indicated by ubUserDataLength */
            ubUserDataLength = pubInputBuf[i];
            ubUserDataType = pubInputBuf[i+1];

            if ( (i + (ULONG)ubUserDataLength + 1UL) > ulInputBufSize)
            {
                CCTRANS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PRV_TransportParse_ParseDSSPictureUserData", "ubUserDataLength [%d] + %d > ulInputBufSize [%d], buffer processing aborted!",
                    ubUserDataLength, i, ulInputBufSize));
                breakLoop = TRUE;
            }
        }
        
        /* MISRA only allows one break per loop, so here it is */
        if (breakLoop == TRUE)
        {
            break;
        }

#ifdef CAPTIONS_DTVLA_USED
        if (ubUserDataType == 0x10)
        {
            /* type 0x10 means its DTVLA-style 608 captions */
            if (pt608BufInfo)
            {
                UBYTE ubNumberOfTriplets;
                UBYTE ubTripletCount;
                ULONG ulDataOffset;

                ulDataOffset = i + 2;

                /* calculate total number of triplets from user_data_length */
                ubNumberOfTriplets = (ubUserDataLength) / 3;

                /* loop through to grab each triplet */
                for (ubTripletCount = 0; ubTripletCount < ubNumberOfTriplets; ubTripletCount++)
                {
                    /* make sure we have enough room */
                    if ( (pt608BufInfo->ulOutputBytesProduced + 3) > pt608BufInfo->ulOutputBufSize )
                    {
                        /* not enough room, error */
                        CCTRANS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PRV_TransportParse_ParseDSSPictureUserData", "ERROR, no room left in pt608BufInfo"));
                        pt608BufInfo->CCError = eErrorNoMemory;
                    }
                    else
                    {
                        /* check which service is present by looking in first byte of triplet */
                        /* remember to mask off top bit */
                        switch (pubInputBuf[ulDataOffset] & 0x7f)
                        {
                        case 0x01:
                            ubServicesFound |= CC_TRANSPORT_FOUND_SERVICE_1;
                            break;
                        case 0x02:
                            ubServicesFound |= CC_TRANSPORT_FOUND_SERVICE_2;
                            break;
                        case 0x03:
                            ubServicesFound |= CC_TRANSPORT_FOUND_SERVICE_3;
                            break;
                        case 0x04:
                            ubServicesFound |= CC_TRANSPORT_FOUND_SERVICE_4;
                            break;
                        default:
                            break;
                        }

                        /* mask off marker bit from first byte of triplet */
                        pt608BufInfo->pubOutputBuf[ (pt608BufInfo->ulOutputBytesProduced) + 0 ] = pubInputBuf[ulDataOffset++] & 0x7f;
                        pt608BufInfo->pubOutputBuf[ (pt608BufInfo->ulOutputBytesProduced) + 1 ] = pubInputBuf[ulDataOffset++];
                        pt608BufInfo->pubOutputBuf[ (pt608BufInfo->ulOutputBytesProduced) + 2 ] = pubInputBuf[ulDataOffset++];

                        CCTRANS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PRV_TransportParse_ParseDSSPictureUserData", "608 triplet 0x%x 0x%x 0x%x",
                                        pt608BufInfo->pubOutputBuf[ (pt608BufInfo->ulOutputBytesProduced) + 0 ],
                                        pt608BufInfo->pubOutputBuf[ (pt608BufInfo->ulOutputBytesProduced) + 1 ],
                                        pt608BufInfo->pubOutputBuf[ (pt608BufInfo->ulOutputBytesProduced) + 2 ]));

                        pt608BufInfo->ulOutputBytesProduced += 3;
                    }
                }
            }
            else
            {
                CCTRANS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PRV_TransportParse_ParseDSSPictureUserData", "ERROR - pt608BufInfo NULL"));
            }

            ulRetCode |= CCM_TRANSPORT_PARSE_DETECTED_608LA;
            bFound608LA = TRUE;
        }
        else if (ubUserDataType == 0x09)
#else
        if (ubUserDataType == 0x09)
#endif /* COREOPTIONS_L */
        {
            /* type 0x09 MEANS its legacy DSS stream with EIA-608 captions */
            if (pt608BufInfo)
            {
#ifndef CAPTIONS_DTVLA_USED
                ULONG ulDataOffset;
                /* Skip Over type and length + first byte of triplet, we don't use the first byte */
                ulDataOffset = i + 2;
                /* make sure we have enough room */
                if ( (pt608BufInfo->ulOutputBytesProduced + 3) > pt608BufInfo->ulOutputBufSize )
                {
                    /* not enough room, error */
                    CCTRANS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PRV_TransportParse_ParseDSSPictureUserData", "ERROR - no room left in pt608BufInfo"));
                    pt608BufInfo->CCError = eErrorNoMemory;
                }
                else
                {

                    pt608BufInfo->pubOutputBuf[ (pt608BufInfo->ulOutputBytesProduced) + 0 ] = 1;
                    pt608BufInfo->pubOutputBuf[ (pt608BufInfo->ulOutputBytesProduced) + 1 ] = pubInputBuf[ulDataOffset++];
                    pt608BufInfo->pubOutputBuf[ (pt608BufInfo->ulOutputBytesProduced) + 2 ] = pubInputBuf[ulDataOffset++];
                  
                    pt608BufInfo->ulOutputBytesProduced += 3;
                }
#endif /* COREOPTIONS_L */
            }
            else
            {
                CCTRANS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PRV_TransportParse_ParseDSSPictureUserData", "ERROR - pt608BufInfo NULL"));
            }

            ulRetCode |= CCM_TRANSPORT_PARSE_DETECTED_608;
            bFound608 = TRUE;
        }

        /* user_data_length INCLUDES user_data_type byte so we need to add  */
        /* ONE byte to it to calculate the number of bytes to skip over */
        i += (ULONG)ubUserDataLength;
        i++;

    }

    /* state which CC types have been found */
    *pubTypesFound = 0;

    if (bFound608 == TRUE)
    {
        *pubTypesFound |= CC_TRANSPORT_608_PRESENT;
    }

#ifdef CAPTIONS_DTVLA_USED
    if (bFound608LA == TRUE)
    {
        *pubTypesFound |= CC_TRANSPORT_608LA_PRESENT;
        /* add in service detection */
        *pubTypesFound |= ubServicesFound;
    }
#endif

    return ulRetCode;
    
}

/****************************************************************************
 *
 *  Function Name : PRV_TransportParse_GetFieldFromPictureInfo
 *  Description   : urns field from picture info
 *
 *
 *  Arguments In  : pubBuf - data buffer
 *                  pusByteOff - byte offset
 *                  pubBitOff - bit offset
 *                  ulNumBytes - number of bytes in buffer
 *                  
 *                   
 *  Modifies      :
 *  Returns       : field
 *    
 ******************************************************************************/

UBYTE PRV_TransportParse_GetFieldFromPictureInfo(
                    ULONG ulMainPicInfo,
                    ULONG ulIndex,
                    ULONG ulNumPairs)
{
    if ( (ulMainPicInfo & 3) == 1 )
    {
        return(CC_TRANSPORT_608_FIELD_TOP);
    }
    else if ( (ulMainPicInfo & 3) == 2 )
    {
        return(CC_TRANSPORT_608_FIELD_BOTTOM);
    }
    else if ( (ulMainPicInfo & 3) == 3 )
    {
            /* progressive frame */
            
        if ( (ulNumPairs == 1) || (ulNumPairs==2 && (ulMainPicInfo & 0x10)) ) /* 0x10 means repeat first field */
        {
                /* this is very strange */
            return(CC_TRANSPORT_608_FIELD_TOP);
        }
        else
        {
            switch ( ulMainPicInfo & 0x30 )
            {
                case 0x00:
                    /* bottom field first, repeat first field = 0 */
                    return( ulIndex ? CC_TRANSPORT_608_FIELD_TOP: CC_TRANSPORT_608_FIELD_BOTTOM );
                case 0x10:
                    /* bottom field first, repeat first field = 1 */
                    return( (ulIndex==1) ? CC_TRANSPORT_608_FIELD_TOP: CC_TRANSPORT_608_FIELD_BOTTOM );
                case 0x20:
                    /* top    field first, repeat first field = 0 */
                    return( ulIndex ? CC_TRANSPORT_608_FIELD_BOTTOM: CC_TRANSPORT_608_FIELD_TOP );
                case 0x30:
                    /* top    field first, repeat first field = 1 */
                    return( (ulIndex==1) ? CC_TRANSPORT_608_FIELD_BOTTOM: CC_TRANSPORT_608_FIELD_TOP );
                default:
                    break;
            }
        }
    }
    
    return(CC_TRANSPORT_608_FIELD_BOTTOM);
}

/*=========================================================================
Definitions of external linkage (i.e. public) functions.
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
 *                   
 *  Modifies      :
 *  Returns       : eSuccess - all went well
 *    
 ******************************************************************************/

CCS_ReturnT CCM_TransportParse_GetNextStartCode(
    UBYTE *     pubInputCur,
    ULONG       ulInputCurSize,
    ULONG *     pulStartCodeIndex)
{
    USHORT usByteOff = 0;
    UBYTE ubBitOff = 0;
    ULONG ulReturnedBitStream = 0;
    CCS_ReturnT tReturn = eSuccess;

    if ( pubInputCur == NULL  || pulStartCodeIndex == NULL )
    {
        return eErrorBadParameter;
    }
    
    do
    {

        tReturn = PRV_TransportParse_NextStartCode (pubInputCur, &usByteOff, &ubBitOff, ulInputCurSize);

        if (tReturn == eSuccess)
        {

            /* byte offset is incremented by PRV_TransportParse_NextStartCode by 3 bytes */
            /* so need to jump back three bytes to record position of 000001 start code */
            *pulStartCodeIndex = (ULONG)usByteOff - 3;

            tReturn = CCM_DataStreamExtractBits (pubInputCur, 8, &ulReturnedBitStream, &usByteOff, &ubBitOff);
        }
        CCTRANS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCM_TransportParse_GetNextStartCode", "ulReturnedBitStream - 0x%X", ulReturnedBitStream));
    } 
    while (ulReturnedBitStream != 0xB2 && /* ATSC 053 stream */ 
           ulReturnedBitStream != 0x06 && /* SEI information for extra HD CC  */ 
           tReturn == eSuccess
		  );

    return tReturn;
    
}

 /****************************************************************************
 *
 *  Function Name : CCM_TransportParse_ParseOnePicUserDataForCC
 *  Description   : This function parses a buffer containing one MPEG picture user data.
 *
 *
 *  Arguments In  : ptObj - transport object
 *                  pubInputBuf           - input buffer, remaining
 *                  ulPicInfo           - picture info
 *                  pt608BufInfo      - output buffer info for 608 type
 *                  ptDTVCCBufInfo - output buffer info for DTVCC type
 *                  
 *                   
 *  Modifies      :
 *  Returns       : eSuccess - all went well
 *    
 ******************************************************************************/
 
CCS_ReturnT CCM_TransportParse_ParseOnePicUserDataForCC(
    CCM_TRANSPORT_ObjectT * ptObj,              /* transport session object */
    UBYTE *         pubInputBuf,            /* input buffer, remaining */
    ULONG           ulInputBufSize,
    ULONG           ulPicInfo,          /* picture info */
    CCM_TRANSPORT_OutBufferInfoT *      pt608BufInfo,        /* output buffer info for 608 type */
    CCM_TRANSPORT_OutBufferInfoT *      ptDTVCCBufInfo,      /* output buffer info for DTVCC type */
    UBYTE * pubTypesFound)
{
    CCM_TRANSPORT_OutBufferInfoT *      p608Output;
    int                                 f608Output_A53 = 0;
    int                                 f608Output_DVS157 = 0;
    ULONG                               ret;

    /* Decide up front which 608 type we'll output. */
    switch ( ptObj->tCC608Type )
    {
        case CCM_TRANSPORT_eCC608_A53:
            f608Output_A53 = 1;
            break;

        case CCM_TRANSPORT_eCC608_DVS157:
            f608Output_DVS157 = 1;
            break;

        case CCM_TRANSPORT_eCC608_A53Preferred:
            if ( CCM_TransportMux_ubIsDetected(&ptObj->tCC608MuxState, CCM_TRANSPORTMUX_A053_608) )
            {
                f608Output_A53 = 1;
            }
            else if ( CCM_TransportMux_ubIsDetected(&ptObj->tCC608MuxState, CCM_TRANSPORTMUX_DVS157) )
            {
                f608Output_DVS157 = 1;
            }
            else
            {
                /* Select A53 Just in case it's there, but just below the threshold */
                f608Output_A53 = 1;
            }
                
            break;
    }
    
    /***********************************
     * check for DVS 157, DIGICIPHER II
     ***********************************/
    if ((pubInputBuf[0] == 0x03) && ((pubInputBuf[1] & 0xf0) == 0x80))
    {
        if ( f608Output_DVS157 )
        {
            (void) PRV_TransportParse_ParseDVS157PictureUserData(pubInputBuf, ulPicInfo, pt608BufInfo, pubTypesFound);
        }
        (void) CCM_TransportMux_tIncrement(&ptObj->tCC608MuxState, CCM_TRANSPORTMUX_DVS157);
    }
    /*******************************************************************/
    /* check for SEI MPEG-4 A53, EIA-708 - user_data_registered_itu_t_t35=0x04                               */
    /*******************************************************************/
    else if ( pubInputBuf[0] == 0x04)
    {


        /* NOTE: below this is conditionally setup here we are always setting it - possible issue*/ 
        p608Output = pt608BufInfo;

        /* parse, ret indicates what the A53 data actually contained */
        ret = PRV_TransportParse_ParseSEIUserData (pubInputBuf, p608Output, ptDTVCCBufInfo, pubTypesFound);
        
        /* accumulate */
        if ( ret & CCM_TRANSPORT_PARSE_DETECTED_608 )
        {
            (void) CCM_TransportMux_tIncrement (&ptObj->tCC608MuxState, CCM_TRANSPORTMUX_A053_608);
        }
        if ( ret & CCM_TRANSPORT_PARSE_DETECTED_DTVCC )
        {
            (void) CCM_TransportMux_tIncrement (&ptObj->tCC608MuxState, CCM_TRANSPORTMUX_A053_DTVCC);
        }

    }
    /*******************************************************************/
    /* check for ATSC A53, EIA-708                                     */
    /*******************************************************************/
    else if ( pubInputBuf[0] == 0x47        /* first 4 bytes are 47 41 39 34 */
          &&  pubInputBuf[1] == 0x41
          &&  pubInputBuf[2] == 0x39
          &&  pubInputBuf[3] == 0x34
            )
    {
        if ( f608Output_A53 )
        {
            p608Output = pt608BufInfo;
        }
        else
        {
            /*
             * Even if we're not outputting this 
             * type of 608 CC data, we still need
             * to parse the A53 data because it may
             * contain DTVCC data.
             */
            p608Output = NULL; /* this means ignore 608 CC data when parsing */
        }

        /* parse, ret indicates what the A53 data actually contained */
        ret = PRV_TransportParse_ParseATSC053PictureUserData(pubInputBuf, p608Output, ptDTVCCBufInfo, pubTypesFound);

        /* accumulate */
        if ( ret & CCM_TRANSPORT_PARSE_DETECTED_608 )
        {
            (void) CCM_TransportMux_tIncrement(&ptObj->tCC608MuxState, CCM_TRANSPORTMUX_A053_608);
        }
        if ( ret & CCM_TRANSPORT_PARSE_DETECTED_DTVCC )
        {
            (void) CCM_TransportMux_tIncrement(&ptObj->tCC608MuxState, CCM_TRANSPORTMUX_A053_DTVCC);
        }
            
    }

    /*************************************/
    /* check for legacy DirecTV dss type */
    /*************************************/
    else
    {
        p608Output = pt608BufInfo;

        ret = PRV_TransportParse_ParseDSSPictureUserData(pubInputBuf,
                                                         ulInputBufSize,
                                                         p608Output,
                                                         pubTypesFound);
        
        if ( ret & CCM_TRANSPORT_PARSE_DETECTED_608 )
        {
            (void) CCM_TransportMux_tIncrement(&ptObj->tCC608MuxState, CCM_TRANSPORTMUX_DSS_608);
        }
        else
        {
            (void) CCM_TransportMux_tIncrement(&ptObj->tCC608MuxState, CCM_TRANSPORTMUX_UNKNOWN);
        }

    }
    
    return eSuccess;

}


