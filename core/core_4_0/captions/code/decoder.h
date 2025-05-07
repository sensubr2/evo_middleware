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
*  File Name:                 decoder.h
*  Author:                      Andy Bolt
*  Creation Date:           22 March 2005
*
*  Description:
*  To decode closed captions data from transport packets and pass on required service to rendering task.
*
******************************************************************************
Last Modification  (Ref. PVCS for Modification History)
$Revision:   1.5  $$Author:   parryr  $$Date:   Oct 09 2006 14:26:04  $
=========================================================================*/
/**
 * \file
 */

/**
 * \defgroup ClosedCaptionDecoder Closed caption decoder
 * \ingroup ClosedCaptionDataFilter
 * \brief To decode closed captions data from transport packets and pass on required service to rendering task.
 */

/*==========================================================================
Conditional compilation directives.
*=========================================================================*/

#ifndef CCS_DECODER_H
#define CCS_DECODER_H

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

/** decoder closed caption type */
typedef enum DecoderCaptionType_tag
{
    eCaptionType_A53 = 0,           /**< ATSC A/53 output. */
    eCaptionType_DVS157,            /**< DVS157 output. */
    eCaptionType_Both_A53Preferred  /**< Both ATSC A/53 and DVS157 output. A/53 preferred. */
} CCS_DecoderCaptionTypeT;

/** aspect ratio type */
typedef enum CCS_DecoderCaptionAspectRatio_tag
{
    eCaptionAspectRatio_16_9 = 0,      /**< 16:9 */
    eCaptionAspectRatio_4_3,            /**< 4:3 */
    eCaptionAspectRatio_NONE          /**< no aspect ratio set */
} CCS_DecoderCaptionAspectRatioTypeT;

/** caption service type */
typedef enum CCS_DecoderCaptionServiceType_tag
{
    eCaptionServiceType_708 = 0,      /**< 708 (DTV CC) Service. */
    eCaptionServiceType_608,          /**< 608 (NTSC Line 21) CC Service. */
    eCaptionServiceType_608LA,        /**< DTVLA-style 608 captions */
    eCaptionServiceType_NONE          /**< no service i.e. disabled */
} CCS_DecoderCaptionServiceTypeT;

/** closed caption service status */
typedef enum CCS_DecoderCaptionServiceStatus_tag
{
    eCaptionServiceStatus_NotSet = 0, /**< not set */
    eCaptionServiceStatus_Present, /**< closed captions are present */
    eCaptionServiceStatus_NotPresent /**< not present */
} CCS_DecoderCaptionServiceStatusT;

/** signal data */
typedef struct CCS_CaptionSignalData_tag
{
    UBYTE  *pubPictureCodingExt; /**< picture coding extension data */
    USHORT usPictureCodingSize; /**< picture coding size */
    UBYTE  *pubUserData; /**< user data */
    USHORT usUserDataSize; /**< user data size */
} CCS_CaptionSignalDataT;

/*==========================================================================
Public function prototypes.
=========================================================================*/

/*--------------------------------------------------------------------------*/
/**
 * Initialises the CC Stack Decoder to decode DTV CC Signal data.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
 */
CCS_ReturnT DecoderInitialise(void);

/*--------------------------------------------------------------------------*/
/**
 * Terminates the use of CC Stack Decoder.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
 */
CCS_ReturnT DecoderTerminate(void);

/*--------------------------------------------------------------------------*/
/**
 * Sets the CC decoder to filter on specific CC type. ATSC A/53 is the default CC type.
 * @param tCaptionType         - Caption type.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
 */
CCS_ReturnT DecoderSetCaptionFormat(CCS_DecoderCaptionTypeT tCaptionType);

/*--------------------------------------------------------------------------*/
/**
 * Configure the CC decoder to decode CC data on service type and Id.
 * @param tServiceType         - Close caption service type.
 * @param ubServiceId          - Close caption service to decode.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
 */
CCS_ReturnT DecoderSetCaptionService(CCS_DecoderCaptionServiceTypeT tServiceType, 
                                     UBYTE ubServiceId,
                                     UBYTE ubLanguageType,
                                     UBYTE ubServiceId708,
                                     UBYTE ubServiceId608);

/*--------------------------------------------------------------------------*/
/**
 * Reports the CC service decoded by the CC decoder.
 * @param ptServiceType        - Close caption service to decode.
 * @param pubServiceId         - service id
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
 */
CCS_ReturnT DecoderGetCaptionService(CCS_DecoderCaptionServiceTypeT *ptServiceType, 
                                                 UBYTE *pubServiceId);

/*--------------------------------------------------------------------------*/
/**
 * Process the CC signal to decode selected CC service.
 * @param ptCaptionData - pointer to caption data
 * @param posEventQueue - pointer to event queue for posting service data to
 * @param ubDestinationTaskId - task id of destination task to send service data to
 * @param ulMessageId - id of mesage to send with service data contained in
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
 */
CCS_ReturnT DecoderProcessCCSignal(CCS_CaptionSignalDataT *ptCaptionData,
                                               OS_EVENT                   *posEventQueue,
                                               UBYTE                      ubDestinationTaskId,
                                               ULONG                      ulMessageId);

/*--------------------------------------------------------------------------*/
/**
 * Reset CC decoder.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
 */
CCS_ReturnT DecoderReset(BOOLEAN bResetTransportLayer);

/*--------------------------------------------------------------------------*/
/**
 * Set new service status.
 * @param tCCStatus - status of closed captions
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
 */
CCS_ReturnT DecoderSetServiceStatus(CCS_DecoderCaptionServiceStatusT tCCStatus);

/*==========================================================================
End of conditional compilation directive.
==========================================================================*/

#endif  /* CCS_DECODER_H */

/*==========================================================================
End of File.
=========================================================================*/

