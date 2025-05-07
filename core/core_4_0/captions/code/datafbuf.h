/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  Subtitle Data Filter Buffer
*  File Name           :  datafbuf.h
*  Author              :  Andy Hayes
*  Originated          :  17/02/96 19:49:46
*
*  Description         :  Definitions for the Subtitle Data Filter Buffer object,
*                      :  which forms the interface between the DCHIP and the subtitle module.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.5  $$Author:   kennedyl  $$Date:   Sep 28 2005 12:31:34  $
*
******************************************************************************/

#ifndef CCS_SDF_INCLUDED
#define CCS_SDF_INCLUDED


#define SDF_BUFFER_SIZE 24576   /* 24 kbytes */
#define VUD_BUFF_SIZE   2048    /* 2 kbytes  */
#define PICT_EXT_BUFF_SIZE 128  /* TODO - pick sensible buffer sizes!!!! */


/* Definitions of object types - SHOULD BE IN SUBTITLE HEADER **************** */



typedef enum CCS_SDF_BUFFER_ErrorCode_tag
{
    eCCS_SDF_OK = 0, /**< ok */
    eCCS_SDF_ERROR_NOT_OK, /**< not ok */
    eCCS_SDF_ERROR_FEATURE_NOT_SUPPORTED,
    eCCS_SDF_ERROR_FEATURE_NOT_IMPLEMENTED,
    eCCS_SDF_ERROR_BAD_PARAMETER,
    eCCS_SDF_ERROR_NO_SPACE,
    eCCS_SDF_ERROR_INCOMPLETE_TRANSFER,
    eCCS_SDF_ERROR_RESET_IN_PROGRESS        /* CQ63617 */
} CCS_SDF_BUFFER_ErrorCode_t;


typedef struct CCS_SDF_BUFFER_tag
{
    USHORT usBufferSize;
    USHORT usSpace;
    USHORT usReadIndex;
    USHORT usWriteIndex;
    USHORT usNextPacketStartIndex;
    BOOLEAN bHasBufferOverflowed;
    UBYTE *pubData;
    BOOLEAN bIsDataTransferCompleteNeedPend;
    USHORT usBytesPending;
} CCS_SDF_BUFFER_t;

/****************************************************************************
*
*  Function Name : CCS_SDF_BUFFER_tStopTransfer
*  Description   : Halts transfer of user data
*                  CQ63617
*
*  Arguments In  : None
*                 
*  Modifies      : None
*  Returns       : OK
*                  NOT_OK
*    
******************************************************************************/
CCS_ReturnT CCS_SDF_BUFFER_tStopTransfer(void);

/****************************************************************************
*
*  Function Name : CCS_SDF_BUFFER_tResumeTransfer
*  Description   : Resumes transfer of user data
*                  CQ63617
*
*  Arguments In  : None
*                 
*  Modifies      : None
*  Returns       : OK
*                  NOT_OK
*    
******************************************************************************/
CCS_ReturnT CCS_SDF_BUFFER_tResumeTransfer(void);

CCS_SDF_BUFFER_ErrorCode_t PRV_SDF_BUFFER_tGetNextDataFrame(VIDEO_USER_DATA_BUFFER *ptVUDBuffer,
                                                                                        UBYTE *pubPictCodingExt, 
                                                                                        USHORT *pusPictCodingExtBufferSize,
                                                                                        UBYTE *pubUserData, 
                                                                                        USHORT *pusUserDataBufferSize);

CCS_ReturnT CCS_SDF_BUFFER_tRequestVideoUserDataTransfer(DEVICE_NO decoder,
                                               VIDEO_USER_DATA data_field,
                                               USHORT pict_length,
                                               USHORT ud_length,
                                               VIDEO_USER_DATA_BUFFER *buffer_params_p);

CCS_ReturnT CCS_SDF_BUFFER_tVideoUserDataTransferred(DEVICE_NO decoder,
                                                                                         VIDEO_USER_DATA user_data_field);

/*******************************************************************************
 * Function Name : CCS_SDF_BUFFER_tReset
 * Description   : resets the data filter video user data and pict ext data buffers
*                  CQ63617
 * Parameters    : none
 * Changes       :
 * Returns       : eCCS_SDF_OK - reset successful
 *                 eCCS_SDF_ERROR_NOT_OK - reset was unsuccessful
 *
 ******************************************************************************/
CCS_SDF_BUFFER_ErrorCode_t CCS_SDF_BUFFER_tReset(void);

#endif

