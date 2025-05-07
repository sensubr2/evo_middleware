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
*  File Name:                 trans.h
*  Author:                      Andy Bolt
*  Creation Date:           18 March 2005
*
*  Description:
*  To decode the 608 and 708 closed caption data from the user data packets.
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.6  $$Author:   parryr  $$Date:   Jan 15 2007 16:25:20  $
*  1.0                bolta            21/03/05  First version created
*
******************************************************************************/

#ifndef CCM_TRANSPORT_H
#define CCM_TRANSPORT_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * \file
 */

/**
 * \defgroup ClosedCaptionTransport Closed Captions Transport Processing Layer
 * \ingroup ClosedCaptionDataFilter
 * \brief Extracts 608 and 708 closed caption data from user data packets
 */

/*=========================================================================
Header files.
=========================================================================*/

/*==========================================================================
Constant definitions.
=========================================================================*/

/* These are bitmasks used for DccTransport_QueryDetectedFormats */
#define CC_TRANSPORT_TYPE_DVS157                 1 /**< DVS157 closed caption format */
#define CC_TRANSPORT_TYPE_A53_608                2 /**< A53 608 closed caption format */
#define CC_TRANSPORT_TYPE_A53_DTVCC           4 /**< A53 708 closed caption format */
#define CC_TRANSPORT_TYPE_UNKNOWN              8 /**< unknown closed caption format */

/* Field Indicator */
#define CC_TRANSPORT_608_FIELD_TOP               1 /**< 608 CC top field */
#define CC_TRANSPORT_608_FIELD_BOTTOM         2 /**< 608 CC bottom field */

/* bitmasks for presence of 608 or 708 */
#define CC_TRANSPORT_608_PRESENT   0x01         /**< 608 data has been found */
#define CC_TRANSPORT_608LA_PRESENT 0x02         /**< DTVLA-style 608 data has been found */
#define CC_TRANSPORT_708_PRESENT   0x04         /**< 708 data has been found */

/* bitmasks for showing presence of language services */
#define CC_TRANSPORT_FOUND_SERVICE_1 0x10 /* 608-LA service 1 */
#define CC_TRANSPORT_FOUND_SERVICE_2 0x20 /* 608-LA service 2 */
#define CC_TRANSPORT_FOUND_SERVICE_3 0x40 /* 608-LA service 4 */
#define CC_TRANSPORT_FOUND_SERVICE_4 0x80 /* 608-LA service 8 */

/* max value for caption-type counters */
#define TRANSPORT_MAX_PACKET_COUNT 100          /**< max packet count for both CC counters */

/* delay for transport timer */
#define TRANSPORT_TIMER_DELAY_MS (1000)         /**> 1000ms delay for transport timer */
#define TRANSPORT_RESET_PACKET_COUNT (30)       /**< Number of Transport Timer Events Before Reset of Counters */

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

/** struct holding number of 708 and 608 packets seen since last time counters were reset */
typedef struct TRANSPORT_PACKET_COUNT_tag
{
    UBYTE ubNum708Packets;
    UBYTE ubNum608Packets;
    UBYTE ubNum608LAPackets;
    UBYTE ubNum608LAPacketsService1;
    UBYTE ubNum608LAPacketsService2;
    UBYTE ubNum608LAPacketsService3;
    UBYTE ubNum608LAPacketsService4;
} TRANSPORT_PACKET_COUNT_t;

/** transport instance */
typedef struct TRANSPORT_INSTANCE_tag
{
    USHORT                                  usInstance;
    UBYTE                                     ubTimerId;
    BOOLEAN                                 bSnifferEnabled;
    TRANSPORT_PACKET_COUNT_t tPacketCount;
} TRANSPORT_INSTANCE_t;

/** enum detailing which type of 608 CC data is to be extracted */
 typedef enum CCM_TRANSPORT_CC608_tag
 {
    CCM_TRANSPORT_eCC608_A53                = 0, /**< A53 only */
    CCM_TRANSPORT_eCC608_DVS157          = 1, /**< DVS157 only */
    CCM_TRANSPORT_eCC608_A53Preferred  = 2  /**< A53 if present, else DVS157 */
 } CCM_TRANSPORT_CC608_t;
 
/********************************************
 *
 * Structure:       DCC_TRANSPORT_OBJECT
 *
 * Description:
 *
 *   The DCC_TRANSPORT_OBJECT structure holds the
 *   state for an MPEG Picture User Data parsing
 *   session.
 *
 ********************************************/
typedef struct CCM_TRANSPORT_Object_tag
{
    CCM_TRANSPORT_CC608_t tCC608Type; /**< which type of 608 CC for output */

    CCM_TransportMux_StateT tCC608MuxState; /**< state variable to keep track of which type of 608 CC data is present in the stream */
    
} CCM_TRANSPORT_ObjectT;
 
/*
 * The DCC_OUTBUT_INFO structure holds the
 * information related to an output buffer.
 */
typedef struct CCM_TRANSPORT_OutBufferInfo_tag
{
    UBYTE *         pubOutputBuf; /**< buffer into which output bytes are processed */

    ULONG           ulOutputBufSize; /**< size of output buffer */

    ULONG           ulOutputBytesProduced; /**< number of output bytes produced */

    CCS_ReturnT CCError; /**< if an error occurs but can be recovered from it is indicated here */
    
} CCM_TRANSPORT_OutBufferInfoT;

/*==========================================================================
Public function prototypes.
=========================================================================*/

/*------------------------------------------------------------------------*/
/**
 * Initialises a given MPEG 608 transport stream
 * @param ptObj - object to initialise
 * @param t608OutputType - specifies type of 608 output
 * @return eSuccess - all ok
 * @return eErrorBadParameter - failure to execute function completely
 */
CCS_ReturnT CCM_TRANSPORT_Init(CCM_TRANSPORT_ObjectT * ptObj, 
                                                         CCM_TRANSPORT_CC608_t t608OutputType);


/*-----------------------------------------------------------------------*/
/**
 * Reads the input buffer and copies CC data to the output buffer(s).  This 
 * function parses the looking for DTVCC Closed Captioning data or the type 
 * of 608 CC data specified in the DccTransport_Init function.  This function 
 * scans up to InputBufSize bytes of the pInputBuf buffer.  The parsing logic 
 * looks for Picture User Data start_codes, namely, the byte sequence 00 00 01 B2.  
 *
 * If multiple Picture User Data areas are found, each will be processed in order, 
 * and the CC bytes extracted from each will be copied to the output buffer(s).  If 
 * DTVCC Closed Captioning data is found and if pDTVCCBufInfo is not NULL, then 
 * DTVCC data is parsed and copied to pDTVCCBufInfo.  
 *
 * If p608BufInfo is not NULL, then this function will copy 608 Closed Captioning 
 * data according to the OutputType argument in the DccTransport_Init( ) call:
 *
 *    CC608_A53:           Only valid CC bytes from ATSC A/53 will be output.
 *    CC608_DVS157:        Only valid CC Bytes from DVS157 will be output.
 *    CC608_A53Preferred:  This function will track the presence of both A53 
 *                         and DVS157 formats.  If only one format is detected, 
 *                         it will be output.  If both formats are detected, A53 
 *                         will be output.  This algorithm uses a sliding window 
 *                         approach.
 *
 * @param ptObj - transport object
 * @param pubInputBuf - input buffer
 * @param ulInputBufSize - size of input buffer
 * @param ulPicInfo - picture info
 * @param pt608BufInfo - 608 data
 * @param ptDTVCCBufInfo - 708 data
 * @return eSuccess - all ok
 * @return eErrorBadParameter - failure to execute function completely
 */
CCS_ReturnT CCM_TRANSPORT_Process(CCM_TRANSPORT_ObjectT *  ptObj,
    UBYTE *         pubInputBuf,
    ULONG           ulInputBufSize,
    ULONG           ulPicInfo,
    CCM_TRANSPORT_OutBufferInfoT *       pt608BufInfo,
    CCM_TRANSPORT_OutBufferInfoT *       ptDTVCCBufInfo);

/*------------------------------------------------------------------------*/
/**
 * This function retrieves a bitmask representing which formats have been
 * detected in the stream.  This is useful because on any call to 
 * DccTransport_Process, the caller cannot merely look at the number of bytes
 * output for each output buffer to determine the detected formats.
 * @param ptObj - transport object
 * @param pulDetectedFormats - mask for detected formats
 * @return eSuccess - all ok
 * @return eErrorBadParameter - failure to execute function completely
 */
CCS_ReturnT CCM_TRANSPORT_QueryDetectedFormats(
                                                                   CCM_TRANSPORT_ObjectT *  ptObj,
                                                                   ULONG *          pulDetectedFormats);


/*------------------------------------------------------------------------*/
/**
 * This function resets 608/708 packet counts
 */
void TRANSPORT_ResetPacketCount(void);



/*------------------------------------------------------------------------*/
/**
 * This function returns the 708 or 608 packet counts
 */
TRANSPORT_PACKET_COUNT_t  * TRANSPORT_GetPacketCount(void);



/*------------------------------------------------------------------------*/
/**
 * This function resets transport timer
 *
 * The resetID parm causes the transport timer ID to be cleared and a new timer
 * acquired. This must be used if the timer has expired, otherwise there is a
 * risk that another task has been allocated that timer ID, and we would reset 
 * their timer. (CQ121036)
 */
CCS_ReturnT TRANSPORT_RestartTimer(BOOLEAN resetID);

/****************************************************************************
*
*  Function Name : TRANSPORT_IncrementPacketCounter
*  Description   : This function resets the packet counters
*
*  Arguments In  : CCS_DecoderCaptionServiceTypeT tServiceType
*                  UBYTE ubServicesFound
*                  
*  Modifies      : none
*  Returns       : None
*    
******************************************************************************/
void TRANSPORT_IncrementPacketCounter(CCS_DecoderCaptionServiceTypeT tServiceType, 
                                          UBYTE ubServicesFound);


#ifdef __cplusplus
}
#endif

#endif /* CCM_TRANSPORT_H */


