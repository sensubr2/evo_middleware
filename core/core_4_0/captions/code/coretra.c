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
*  Task/Module Name:   ClosedCaptionCoreTransfer
*  File Name:                 CCS_CoreTransfer.c
*  Author:                      Andy Bolt
*  Creation Date:           22 March 2005
*
*  Description:
*  Functions provided to HDI for passing user data to closed captions module.
*
******************************************************************************
Last Modification  (Ref. PVCS for Modification History)
$Revision:   1.2  $$Author:   kennedyl  $$Date:   Sep 28 2005 12:31:32  $
=========================================================================*/

/**
 * \file
 */

/**
 * \defgroup ClosedCaptionCoreTransfer Closed caption core transfer functions
 * \ingroup ClosedCaptionStack
 * \brief Functions provided to HDI for passing user data to closed captions module.
 */

/*=========================================================================
Header files.
=========================================================================*/

#include <stdio.h>
#include <string.h>
#include "type.h" 
#include "ucos.h"
#include "hditype.h"
#include "hdievent.h"
#include "apitype.h"
#include "apixdbg.h"
#include "cctypes.h"
#include "datafbuf.h"
#include "ccutil.h"
#include "transcod.h"
#include "transmux.h"
#include "hdivideo.h"
#include "coredbg.h"

/*==========================================================================
File scope constant definitions.
=========================================================================*/

/*==========================================================================
File scope macros.
=========================================================================*/

#define MAX_VUD_TRANSFER_SIZE 512u
#define NULL_TERMNATOR_SIZE sizeof('\0')
#define BUFFER_WRAP_INDICATOR (UBYTE)('+')
#define PRINT_CHARS_PER_DATA_BYTE 3u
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
 #ifdef VIDEO_USER_DATA_DEBUG
/* define a buffer to hold a printable string version of the video user data */
static UBYTE print_user_data[(MAX_VUD_TRANSFER_SIZE*PRINT_CHARS_PER_DATA_BYTE)+NULL_TERMNATOR_SIZE];
static VIDEO_USER_DATA_BUFFER *ubuff;
#endif

/*=========================================================================
Definitions of local (file scope) functions.
=========================================================================*/

/*=========================================================================
Definitions of external linkage (i.e. public) functions.
=========================================================================*/

/*************************************************/
/* Function Name : CORERequestVideoUserDataTransferXt */
/*************************************************/
/*-----------------------------------------------------------------*/
/**
 * Called by drivers to request a circular buffer region into which new video user data data can be copied.
 * @param decoder             - Video decoder number (always 0 for Core 3.1)
 * @param data_field           - Defines which of the 3 user data fields contained in a video_sequence is being passed
 * @param pict_length         - Number of bytes of picture coding extension data
 * @param ud_length           - Number of bytes of video user data
 * @param buffer_params_p - pointer to video user data buffer
 * @return HDI_STATUS
 */

HDI_STATUS CORERequestVideoUserDataTransferXt(DEVICE_NO decoder,
                                               VIDEO_USER_DATA data_field,
                                               USHORT pict_length,
                                               USHORT ud_length,
                                               VIDEO_USER_DATA_BUFFER *buffer_params_p)
{

    CCS_ReturnT tRetVal = eSuccess;
    HDI_STATUS status = (HDI_STATUS)OK;

    tRetVal = CCS_SDF_BUFFER_tRequestVideoUserDataTransfer(decoder, data_field, pict_length, ud_length, buffer_params_p);
#ifdef VIDEO_USER_DATA_DEBUG
    CoreDebug("VUD length = %d", ud_length);
    ubuff = buffer_params_p; /* save a copy of the buffer pointer about to be returned by core - used below */
#endif

    switch (tRetVal)
    {
    case eSuccess:
        status = (HDI_STATUS)OK;
        break;
    case eErrorNoMemory:
        status = (HDI_STATUS)NO_SPACE;
        CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORERequestVideoUserDataTransferXt", "NO_SPACE"));
        break;
    case eErrorBadParameter:
        status = (HDI_STATUS)PARAMETER_ERROR;
        CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORERequestVideoUserDataTransferXt", "PARAMETER_ERROR"));
        break;
    case eErrorCommandNotDone:
    default:
        status = (HDI_STATUS)NOT_OK;
        CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORERequestVideoUserDataTransferXt", "NOT_OK"));
    }

    return status;
}


/*********************************************/
/* Function Name : COREVideoUserDataTransferredXt */
/*********************************************/
/*-----------------------------------------------------------------------*/
/**
 * Called by drivers to indicate that the data has now been copied into the specified region of the buffer. Sends a notification event to the SDF task so that the data can be further processed.
 * @param decoder            - Video decoder number
 * @param user_data_field  - Defines which of the 3 user data fields contained in a video_sequence is being passed
 * @return HDI_STATUS
 */
 
HDI_STATUS COREVideoUserDataTransferredXt(DEVICE_NO decoder,
                                                   VIDEO_USER_DATA user_data_field)

{
    CCS_ReturnT tRetVal = eSuccess;

#ifdef VIDEO_USER_DATA_DEBUG
    USHORT i,j;

    /* Convert the data bytes to printable ASCII characters plus a space to make string more readable */
    for(i = 0u; i < ubuff->user_data.main_transfer_size;i++)
    {
        nds_snprintf((char *)&print_user_data[i*PRINT_CHARS_PER_DATA_BYTE],
            PRINT_CHARS_PER_DATA_BYTE+NULL_TERMNATOR_SIZE,
            "%02x ",  ubuff->user_data.write_p[i]);
    }

    j=i; /*record current debug buffer position in j */

    for(i = 0; i < ubuff->user_data.additional_transfer_size;i++)
    {
        nds_snprintf((char *)&print_user_data[(i+j)*PRINT_CHARS_PER_DATA_BYTE],
            PRINT_CHARS_PER_DATA_BYTE+NULL_TERMNATOR_SIZE,
            "%02x ",  ubuff->user_data.buffer_start_p[i]);
    }

    /* If buffer wrapped, indicate where the wrap occured on the space after the previous character */
    if(ubuff->user_data.additional_transfer_size > 0u)
    {
        print_user_data[(j*PRINT_CHARS_PER_DATA_BYTE)-1u]=BUFFER_WRAP_INDICATOR;
    }

    print_user_data[(i+j)*PRINT_CHARS_PER_DATA_BYTE]='\0'; /* NULL terminate the string */
    VUD_DBG((MW_LOG_NOTICE, "", "", 0u , "VUD: %s", print_user_data));
#endif

/*    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREVideoUserDataTransferredXt", "dec - %d, user_data_fld - %d", decoder, user_data_field)); */
    tRetVal = CCS_SDF_BUFFER_tVideoUserDataTransferred(decoder, user_data_field);

    if (tRetVal != eSuccess)
    {
        return NOT_OK;
    }

    return OK;
}



