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
*  File Name           :  sdfbuff.c
*  Author              :  Andy Hayes
*  Originated          :  17/02/96 19:43:28
*
*  Description         :  This module contains methods added to the generic Data Filter Buffer 
*                      :  class for the Subtitle Data Filter Buffer 
*                      
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.10  $$Author:   charreta  $$Date:   Feb 23 2007 16:04:18  $
*
******************************************************************************/


#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "type.h"
#include "ucos.h"
#include "apitype.h"
#include "apixdbg.h"

#include "hditype.h"
#include "hdivideo.h"

#include "cctypes.h"
#include "datafbuf.h"
#include "ccdebug.h"
#include "decoder.h"
#include "datafilt.h"

#include "xtvtypes.h"
#include "apitype.h"
#include "apigui.h"
#include "apicc.h"
#include "cc.h"

#include <stdarg.h>
#include "coredbg.h"

CCS_SDF_BUFFER_ErrorCode_t PRV_SDF_BUFFER_tReqTransferIn(CCS_SDF_BUFFER_t *ptSDFVUDBuffer,
                                                                        CCS_SDF_BUFFER_t *ptSDFPictExtBuffer,
                                                                        USHORT usVUDLength, USHORT usPictExtLength,
                                                                        VIDEO_USER_DATA_BUFFER *ptVUDBuffer);

CCS_SDF_BUFFER_ErrorCode_t PRV_SDF_BUFFER_tReqTransferPointer(CCS_SDF_BUFFER_t *ptSDFBuffer, USHORT ulLength, 
                                                                              PACKET_TRANSFER_PARAMS *packet_blocks);

CCS_SDF_BUFFER_ErrorCode_t PRV_SDF_BUFFER_tUserDataBufferTransferredIn(CCS_SDF_BUFFER_t *ptSDFVUDBuffer,
                                                             CCS_SDF_BUFFER_t *ptSDFPictExtBuffer);

CCS_SDF_BUFFER_ErrorCode_t PRV_SDF_BUFFER_tBufferDataTransferredIn (CCS_SDF_BUFFER_t *ptSDFBuffer);

CCS_SDF_BUFFER_ErrorCode_t PRV_SDF_BUFFER_tResetBuffer(CCS_SDF_BUFFER_t *ptSDFBuffer);

static VIDEO_USER_DATA_BUFFER f_gtBufferParams = {{NULL, 0, NULL, 0}, {NULL, 0, NULL, 0}}; /**< video user data buffer */

static BOOLEAN f_gbTransferInProgress = FALSE; /**< transfer in progress flag */

static BOOLEAN f_gbTransferStopped = FALSE; /* flag used to stop user data transfer until reset has finished */

static UBYTE f_gaubVUDBufferData[VUD_BUFF_SIZE]; /**< video user data */

static UBYTE f_gaubPictExtBufferData[PICT_EXT_BUFF_SIZE]; /**< picture extension data */

/** video user data buffer */
static CCS_SDF_BUFFER_t f_tVUDBuffer =
{
    VUD_BUFF_SIZE,
    VUD_BUFF_SIZE,
    0,
    0,
    0,
    FALSE,
    f_gaubVUDBufferData,
    FALSE,
    0
};

/** picture extension buffer */
static CCS_SDF_BUFFER_t f_tPictExtBuffer =
{
    PICT_EXT_BUFF_SIZE,
    PICT_EXT_BUFF_SIZE,
    0,
    0,
    0,
    FALSE,
    f_gaubPictExtBufferData,
    FALSE,
    0
};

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
CCS_ReturnT CCS_SDF_BUFFER_tStopTransfer(void)
{
    f_gbTransferStopped = TRUE;

    return eSuccess;
}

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
CCS_ReturnT CCS_SDF_BUFFER_tResumeTransfer(void)
{
    f_gbTransferStopped = FALSE;

    return eSuccess;
}

/****************************************************************************
*
*  Function Name : CCS_SDF_BUFFER_tRequestVideoUserDataTransfer
*  Description   : Requests user_data transfer pointers
*
*  Arguments In  : None
*                 
*  Modifies      : None
*  Returns       : OK
*                  NOT_OK
*    
******************************************************************************/
CCS_ReturnT CCS_SDF_BUFFER_tRequestVideoUserDataTransfer(DEVICE_NO decoder,
                                                         VIDEO_USER_DATA data_field,
                                                         USHORT pict_length,
                                                         USHORT ud_length,
                                                         VIDEO_USER_DATA_BUFFER *buffer_params_p)
{
    CCS_SDF_BUFFER_ErrorCode_t tRetVal = eCCS_SDF_OK;
    CCS_ReturnT CCSRetVal = eSuccess;

    if (buffer_params_p == NULL)
    {
        tRetVal = eCCS_SDF_ERROR_BAD_PARAMETER;
    }
    else if ((data_field == VIDEO_USER_DATA_3) && (decoder == 0))
    {
        if (f_gbTransferInProgress == TRUE)
        {
            tRetVal = eCCS_SDF_ERROR_INCOMPLETE_TRANSFER;
        }
        else if (f_gbTransferStopped == TRUE)
        {
            tRetVal = eCCS_SDF_ERROR_RESET_IN_PROGRESS;
        }
        else
        {
            tRetVal = PRV_SDF_BUFFER_tReqTransferIn(&f_tVUDBuffer, &f_tPictExtBuffer, ud_length, pict_length, buffer_params_p);
            if (tRetVal == eCCS_SDF_OK)
            {
                f_gbTransferInProgress = TRUE;
                CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCS_SDF_BUFFER_tRequestVideoUserDataTransfer", "user buff 0x%X, tx_sz %d, wr_ptr 0x%X, data_field %d, pic_len %d, ud_len %d",
                    buffer_params_p->user_data.buffer_start_p, buffer_params_p->user_data.main_transfer_size, buffer_params_p->user_data.write_p, data_field, pict_length, ud_length));
                memcpy(&f_gtBufferParams, buffer_params_p, sizeof(f_gtBufferParams));
            }
        }
    }
    else
    {
        tRetVal = eCCS_SDF_ERROR_BAD_PARAMETER;
    }

    switch (tRetVal)
    {
    case eCCS_SDF_OK:
        CCSRetVal = eSuccess;
        break;
    case eCCS_SDF_ERROR_NO_SPACE:
        CCSRetVal = eErrorNoMemory;
        break;
    case eCCS_SDF_ERROR_BAD_PARAMETER:
        CCSRetVal = eErrorBadParameter;
        break;
    case eCCS_SDF_ERROR_INCOMPLETE_TRANSFER:
    case eCCS_SDF_ERROR_RESET_IN_PROGRESS:
    default:
        CCSRetVal = eErrorCommandNotDone;
    }

    return CCSRetVal;
}

/****************************************************************************
*
*  Function Name : CCS_SDF_BUFFER_tVideoUserDataTransferred
*  Description   : user data has been transferred
*
*  Arguments In  : None
*                 
*  Modifies      : None
*  Returns       : OK
*                  NOT_OK
*    
******************************************************************************/
CCS_ReturnT CCS_SDF_BUFFER_tVideoUserDataTransferred(DEVICE_NO decoder,
                                                     VIDEO_USER_DATA user_data_field)

{
    CCS_SDF_BUFFER_ErrorCode_t tRetVal = eCCS_SDF_OK;
    CCS_ReturnT     tRetVal2 = eErrorCommandNotDone;

    /* Update circular buffers */
    if ((decoder == 0) && (user_data_field == VIDEO_USER_DATA_3))
    {
        if (f_gbTransferInProgress == TRUE)
        {
            f_gbTransferInProgress = FALSE;
            tRetVal = PRV_SDF_BUFFER_tUserDataBufferTransferredIn(&f_tVUDBuffer, &f_tPictExtBuffer);
        }
        else
        {
            tRetVal = eCCS_SDF_ERROR_INCOMPLETE_TRANSFER;
        }
    }
    else
    {
        tRetVal = eCCS_SDF_ERROR_BAD_PARAMETER;
    }

    /* Send event to SDF task */
    if (tRetVal == eCCS_SDF_OK)
    {
        /* transfer video user data then reset global buffer */
        CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCS_SDF_BUFFER_tVideoUserDataTransferred", "transfer video user data to CC Decoding task."));
        tRetVal2 = CCS_VUD_Transfer(&f_gtBufferParams, sizeof(f_gtBufferParams));
        if (tRetVal2 != eSuccess)
        {
            CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCS_SDF_BUFFER_tVideoUserDataTransferred", "Vid txfr failed"));
            (void) CCS_SDF_BUFFER_tStopTransfer();
            (void) CCS_Reset();
        }

        tRetVal2 = eSuccess;
    }

    /* clear video user data buffer */
    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCS_SDF_BUFFER_tVideoUserDataTransferred", "Clearing video user data buffer"));
    (void) memset(&f_gtBufferParams, 0, sizeof(f_gtBufferParams));

    return tRetVal2;
    
}


/*******************************************************************************
 * Function Name : CCFiltBufReqTransferIn
 * Description   : Sets up the transfer in for the user data and picture coding
 *                 extensions buffers.
 * Parameters    : ptSDFVUDBuffer           Video user data circular buffer
 *                 pict_ext_buff    Picture coding extensions circular buffer
 *                 usVUDLength      Number of bytes of video user data
 *                 usPictExtLength      Number of bytes of picture coding extensions
 *                 ptVUDBuffer       The members of this structure are updated
 *                                  with the relevant pointers and transfer
 *                                  sizes.
 * Changes       :
 * Returns       : OK, INCOMPLETE_TRANSFER, NO_SPACE
 *
 ******************************************************************************/
CCS_SDF_BUFFER_ErrorCode_t PRV_SDF_BUFFER_tReqTransferIn(CCS_SDF_BUFFER_t *ptSDFVUDBuffer,
                                          CCS_SDF_BUFFER_t *ptSDFPictExtBuffer,
                                          USHORT usVUDLength, USHORT usPictExtLength,
                                          VIDEO_USER_DATA_BUFFER *ptVUDBuffer)
{
    CCS_SDF_BUFFER_ErrorCode_t tRetVal = eCCS_SDF_OK;

    tRetVal = PRV_SDF_BUFFER_tReqTransferPointer(ptSDFVUDBuffer, usVUDLength, &(ptVUDBuffer->user_data));

    if (tRetVal == eCCS_SDF_OK)
    {
        tRetVal = PRV_SDF_BUFFER_tReqTransferPointer(ptSDFPictExtBuffer, usPictExtLength, &(ptVUDBuffer->pict_coding_ext));
    }

    if (tRetVal != eCCS_SDF_OK)
    {
        /* prevent future transfers until reset has been done - off message queue! */
        (void) CCS_SDF_BUFFER_tStopTransfer();
        (void) CCS_Reset();             /* CQ63617: Buffer reset */
    }

    return tRetVal;
}

/*******************************************************************************
 *
 *  Function Name : DfiltbufReqTransferIn
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *    
 ******************************************************************************/

CCS_SDF_BUFFER_ErrorCode_t PRV_SDF_BUFFER_tReqTransferPointer(CCS_SDF_BUFFER_t *ptSDFBuffer,
                                                              USHORT ulLength, 
                                                                              PACKET_TRANSFER_PARAMS *packet_blocks)
{
    USHORT usBytesToEndOfBuffer = 0;

    if (ptSDFBuffer->bIsDataTransferCompleteNeedPend == TRUE)
    {
        return eCCS_SDF_ERROR_INCOMPLETE_TRANSFER;
    }

    if (ulLength > ptSDFBuffer->usSpace)
    {
        ptSDFBuffer->bHasBufferOverflowed = TRUE;
        return eCCS_SDF_ERROR_NO_SPACE;
    }
    else
    {
        usBytesToEndOfBuffer = ptSDFBuffer->usBufferSize - ptSDFBuffer->usWriteIndex;
        
        packet_blocks->write_p = ptSDFBuffer->pubData + ptSDFBuffer->usWriteIndex;

        if (ulLength > usBytesToEndOfBuffer)  /* Payload wraps around start of buffer */
        {
            packet_blocks->main_transfer_size = usBytesToEndOfBuffer;
            packet_blocks->buffer_start_p = ptSDFBuffer->pubData;
            packet_blocks->additional_transfer_size = ulLength - usBytesToEndOfBuffer;
        }
        else
        {
            packet_blocks->main_transfer_size = ulLength;
            packet_blocks->buffer_start_p = NULL;
            packet_blocks->additional_transfer_size = 0;
        }

        ptSDFBuffer->bIsDataTransferCompleteNeedPend = TRUE;
        ptSDFBuffer->usBytesPending = ulLength;
    }

    return eCCS_SDF_OK;
}

/*******************************************************************************
 * Function Name : PRV_SDF_BUFFER_tUserDataBufferTransferredIn
 * Description   : Completes the data transfer in for the user data and picture
 *                 coding extensions buffers.
 * Parameters    : ptSDFVUDBuffer           Video user data circular buffer
 *                 ptSDFPictExtBuffer       Picture coding extensions circular buffer
 * Changes       :
 * Returns       : OK, INCOMPLETE_TRANSFER, ERROR
 *
 ******************************************************************************/
CCS_SDF_BUFFER_ErrorCode_t PRV_SDF_BUFFER_tUserDataBufferTransferredIn(CCS_SDF_BUFFER_t *ptSDFVUDBuffer,
                                                             CCS_SDF_BUFFER_t *ptSDFPictExtBuffer)
{
    CCS_SDF_BUFFER_ErrorCode_t tRetVal = eCCS_SDF_OK;
    
    tRetVal = PRV_SDF_BUFFER_tBufferDataTransferredIn(ptSDFVUDBuffer);
    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PRV_SDF_BUFFER_tUserDataBufferTransferredIn", "Vid User Data: data - 0x%X, buf_size %d, buffer overflow - %d",
        ptSDFVUDBuffer->pubData, ptSDFVUDBuffer->usBufferSize, ptSDFVUDBuffer->bHasBufferOverflowed));

    if (tRetVal == eCCS_SDF_OK)
    {
        tRetVal = PRV_SDF_BUFFER_tBufferDataTransferredIn(ptSDFPictExtBuffer);
    }

    return tRetVal;
}

CCS_SDF_BUFFER_ErrorCode_t PRV_SDF_BUFFER_tBufferDataTransferredIn (CCS_SDF_BUFFER_t *ptSDFBuffer)
{
    USHORT usBytesTransferred;

    if (ptSDFBuffer->bIsDataTransferCompleteNeedPend == FALSE)
    {
        return eCCS_SDF_ERROR_INCOMPLETE_TRANSFER;   
    }
    
    usBytesTransferred = ptSDFBuffer->usBytesPending;
    
    ptSDFBuffer->usWriteIndex += usBytesTransferred;
    ptSDFBuffer->usWriteIndex %= ptSDFBuffer->usBufferSize;
    ptSDFBuffer->usSpace -= usBytesTransferred;
    ptSDFBuffer->bIsDataTransferCompleteNeedPend = FALSE;
    ptSDFBuffer->usBytesPending = 0;

    /* range check remember we are unsigned so below 0 we go very hi.*/
    if (ptSDFBuffer->usSpace > ptSDFBuffer->usBufferSize)
    {
        /* If we fail reset and exit with error */
        (void) PRV_SDF_BUFFER_tResetBuffer(ptSDFBuffer);

        return eCCS_SDF_ERROR_NOT_OK;
    }
    else
    {
        return eCCS_SDF_OK;
    }
}

/*******************************************************************************
 *
 *  Function Name : PRV_SDF_BUFFER_tResetBuffer
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *    
 ******************************************************************************/

CCS_SDF_BUFFER_ErrorCode_t PRV_SDF_BUFFER_tResetBuffer(CCS_SDF_BUFFER_t *ptSDFBuffer)
{
    ptSDFBuffer->usSpace = ptSDFBuffer->usBufferSize;
    ptSDFBuffer->usReadIndex = 0;
    ptSDFBuffer->usWriteIndex = 0;
    ptSDFBuffer->usNextPacketStartIndex = 0;
    ptSDFBuffer->bHasBufferOverflowed = FALSE;
    ptSDFBuffer->bIsDataTransferCompleteNeedPend = FALSE;
    ptSDFBuffer->usBytesPending = 0;

    return eCCS_SDF_OK;
}

/*******************************************************************************
 * Function Name : CCS_SDF_BUFFER_tReset
 * Description   : resets the data filter video user data and pict ext data buffers
 * Parameters    : none
 * Changes       :
 * Returns       : eCCS_SDF_OK - reset successful
 *                 eCCS_SDF_ERROR_NOT_OK - reset was unsuccessful
 *
 ******************************************************************************/
CCS_SDF_BUFFER_ErrorCode_t CCS_SDF_BUFFER_tReset(void)
{
    CCS_SDF_BUFFER_ErrorCode_t tRetVal1 = eCCS_SDF_OK;
    CCS_SDF_BUFFER_ErrorCode_t tRetVal2 = eCCS_SDF_OK;

    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCS_SDF_BUFFER_tReset", "Entered"));

    tRetVal1 = PRV_SDF_BUFFER_tResetBuffer(&f_tVUDBuffer);
    tRetVal2 = PRV_SDF_BUFFER_tResetBuffer(&f_tPictExtBuffer);

    if ((tRetVal1 == eCCS_SDF_OK) && (tRetVal2 == eCCS_SDF_OK))
    {
        return eCCS_SDF_OK;
    }
    else
    {
        return eCCS_SDF_ERROR_NOT_OK;
    }
}

/*******************************************************************************
 * Function Name : CCFiltBufGetNextDataFrame
 * Description   : Gets the specified 'frame' of data from the two circular
 *                 buffers, i.e. the video user data and picture coding
 *                 extension data that were written to the buffers in a
 *                 single transfer from the drivers - which corresponds to the
 *                 data from one extension_and_user_data field in a video frame.
 * Parameters    : ptVUDBuffer       Defines the region of the two buffers to
 *                                  extract the data from.
 *                 ptSDFVUDBuffer           Video user data circular buffer
 *                 pict_ext_buff    Picture coding extensions circular buffer
 *                 pict_coding_ect  Buffer to write pict coding extension into
 *                 pusPictCodingExtBufferSize  Size of pict buffer on input,
 *                                            bytes written on return.
 *                 pubUserData        Buffer to write video user data into
 *                 pusUserDataBufferSize  Size of vud buffer on input, bytes
 *                                      written on return.
 * Changes       :
 * Returns       : OK, NO_SPACE
 *
 ******************************************************************************/
CCS_SDF_BUFFER_ErrorCode_t PRV_SDF_BUFFER_tGetNextDataFrame(VIDEO_USER_DATA_BUFFER *ptVUDBuffer,
                                                                                        UBYTE *pubPictCodingExt, 
                                                                                        USHORT *pusPictCodingExtBufferSize,
                                                                                        UBYTE *pubUserData, 
                                                                                        USHORT *pusUserDataBufferSize)
{
    CCS_SDF_BUFFER_ErrorCode_t tRetVal = eCCS_SDF_OK;
    USHORT usTransferSize;
    USHORT usMaxTransferBufferSize;
    CCS_SDF_BUFFER_t *ptSDFVUDBuffer = &f_tVUDBuffer;
    CCS_SDF_BUFFER_t *ptSDFPictExtBuffer = &f_tPictExtBuffer;

    /* Get video user data */
    /* We can only handle a certain amount of data. Which is limited to typically 256 here.     */
    /* It is up to the parsing to get the information correctly out of the buffer as the first  */
    /* blocks are likely to be correct even if we cut the end off                               */ 
    usMaxTransferBufferSize = *pusUserDataBufferSize;
    /* Preset this to the absolute max value */
    usTransferSize = usMaxTransferBufferSize;

    /* Copy either the amount present or the max allowed */ 
    if ( ptVUDBuffer->user_data.main_transfer_size <= usMaxTransferBufferSize)
    {
        usTransferSize = ptVUDBuffer->user_data.main_transfer_size;
    }
    memcpy(pubUserData, ptVUDBuffer->user_data.write_p, usTransferSize);

    /* If there is space left then we can transfer any additional data  */
    /* We don't want to have to parse it here to see what is present    */
    if ((ptVUDBuffer->user_data.additional_transfer_size > 0) && 
         (usTransferSize < usMaxTransferBufferSize))
    {
        USHORT usAdditionalTransferSize = usMaxTransferBufferSize -  usTransferSize;

        if (usAdditionalTransferSize > ptVUDBuffer->user_data.additional_transfer_size)
        {
            usAdditionalTransferSize = ptVUDBuffer->user_data.additional_transfer_size;
        }
            
        memcpy( &(pubUserData[ptVUDBuffer->user_data.main_transfer_size]), 
                       ptVUDBuffer->user_data.buffer_start_p, 
                       usAdditionalTransferSize);

        usTransferSize += usAdditionalTransferSize;
    }

    *pusUserDataBufferSize = usTransferSize;

    ptSDFVUDBuffer->usReadIndex += usTransferSize;
    ptSDFVUDBuffer->usReadIndex %= ptSDFVUDBuffer->usBufferSize;
    ptSDFVUDBuffer->usSpace += usTransferSize;

    /* range check */
    if (ptSDFVUDBuffer->usSpace > ptSDFVUDBuffer->usBufferSize)
    {
        /* If we fail reset and exit with error */
        PRV_SDF_BUFFER_tResetBuffer(ptSDFVUDBuffer);
        CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PRV_SDF_BUFFER_tGetNextDataFrame", "ERROR - resetting vud buff (range check failed)"));
    }

    /* Get picture coding extension */
    /* We never request this at present but will hit the same problem */
    if (tRetVal == eCCS_SDF_OK)
    {
        usTransferSize = ptVUDBuffer->pict_coding_ext.main_transfer_size + ptVUDBuffer->pict_coding_ext.additional_transfer_size;
        if (usTransferSize > *pusPictCodingExtBufferSize)
        {
            tRetVal = eCCS_SDF_ERROR_NO_SPACE;
        }
        else
        {
            memcpy(pubPictCodingExt, ptVUDBuffer->pict_coding_ext.write_p, ptVUDBuffer->pict_coding_ext.main_transfer_size);
            if (ptVUDBuffer->pict_coding_ext.additional_transfer_size > 0)
            {
                memcpy(&(pubPictCodingExt[ptVUDBuffer->pict_coding_ext.main_transfer_size]), ptVUDBuffer->pict_coding_ext.buffer_start_p, ptVUDBuffer->pict_coding_ext.additional_transfer_size);
            }

            *pusPictCodingExtBufferSize = usTransferSize;
            ptSDFPictExtBuffer->usReadIndex += usTransferSize;
            ptSDFPictExtBuffer->usReadIndex %= ptSDFPictExtBuffer->usBufferSize;
            ptSDFPictExtBuffer->usSpace += usTransferSize;

            /* range check */
            if (ptSDFPictExtBuffer->usSpace > ptSDFPictExtBuffer->usBufferSize)
            {
                /* If we fail reset and exit with error */
                PRV_SDF_BUFFER_tResetBuffer(ptSDFPictExtBuffer);
                CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PRV_SDF_BUFFER_tGetNextDataFrame", "ERROR - resetting pict ext buffer (range check failed)"));
            }
        }
    }

    if (tRetVal != eCCS_SDF_OK)
    {
        CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PRV_SDF_BUFFER_tGetNextDataFrame", "ERROR: Resetting CC buffers"));
        PRV_SDF_BUFFER_tResetBuffer(ptSDFPictExtBuffer);
        PRV_SDF_BUFFER_tResetBuffer(ptSDFVUDBuffer);
    }

    return tRetVal;
}


