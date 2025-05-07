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
*  File Name:                 CCS_Control.c
*  Author:                      Andy Bolt
*  Creation Date:           18 March 2005
*
*  Description:
*  Provides control functions for interacting across the CC stack and into core beyond.
*
******************************************************************************
Last Modification  (Ref. PVCS for Modification History)
$Revision:   1.10  $$Author:   parsonsn  $$Date:   Dec 19 2007 09:10:26  $
=========================================================================*/

/**
 * \file
 */

/**
 * \defgroup ClosedCaptionControl Closed Captions Control Functions
 * \ingroup ClosedCaptionDataFilter
 * \brief Provides control functions for interacting across the CC stack and into core beyond.
 */

/*=========================================================================
Header files.
=========================================================================*/

#include <stdio.h>
#include <string.h>
#include "type.h" 
#include "xtvtypes.h"
/* HDI includes */
#include "hditype.h"
#include "device.h"
#include "apitype.h" 
#include "apixdbg.h"
#include "apisvm.h"

#include "ucos.h"
#include "hditype.h"
#include "hdievent.h"
#include "cctypes.h"
#include "coretask.h"

#include "ccdebug.h"
#include "ccutil.h"
#include "decoder.h"
#include "transcod.h"
#include "transmux.h"
#include "control.h"

#include "hdivideo.h"
#include "ccevent.h"

#include "svmevent.h"

#include <stdarg.h>
#include "ccdebug.h"
#include "coredbg.h"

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

static BOOLEAN f_gbProcessingClosedCaptions = FALSE; /**< flag indicating whether processing closed captions */

/*=========================================================================
Definitions of local (file scope) functions.
=========================================================================*/

/*=========================================================================
Definitions of external linkage (i.e. public) functions.
=========================================================================*/

/*-----------------------------------------------------------------*/
/**
 * Sets initialisation status of closed captions
 * @param bStatus - true means init succeeded, false means it failed
 */
void CCS_Control_SetClosedCaptionsInitStatus(BOOLEAN bStatus)
{
    if (bStatus == TRUE)
    {
        f_gbProcessingClosedCaptions = TRUE;
    }
    else
    {
        f_gbProcessingClosedCaptions = FALSE;
    }
}

/*------------------------------------------------------------------------------*/
/**
 * Starts processing of closed captions
 */
void CCS_Control_EnableClosedCaptions(void)
{   
    if (f_gbProcessingClosedCaptions == TRUE)
    {
        CCS_CONTROL_ResetTypeT tResetType = eCCS_CONTROL_RESET_COLD;

        /* Enable decoding */
        /* NOTE: pict_code_ext are false */
        (void) OSQEasyPost((void*)&tResetType, 
                    sizeof(tResetType), 
                    SUB_EV_QUEUE, 
                    OSGetTaskID(), 
                    SUB_TASK, 
                    CC_EV_RESET);
    }
    else
    {
        CCS_DecoderCaptionServiceTypeT tServiceType;
        UBYTE                              ubServiceId;

        /* Get current service. */
        (void) DecoderGetCaptionService(&tServiceType, &ubServiceId);

         /* CQ 101542 - Reset is too viscious, causes CC to stop even on recoverable error */
        (void) CCS_Control_CaptionErrorNotification(TRUE, ubServiceId, tServiceType);
    }
}

/*--------------------------------------------------------------------------*/
/**
 * Stops processing of closed captions
 *
 */
void CCS_Control_DisableClosedCaptions(void)
{
    /* Disable further decoding */
    /* Not supported */
}

/*-----------------------------------------------------------------------*/
/**
 * Sets fields of structure back to disabled values and resets 'transport mux'

    bResetTransportLayer - controls resetting of packet processing

 */
void CCS_Control_ResetCCStatus(CCS_CONTROL_ResetTypeT tControlResetType, BOOLEAN bResetTransportLayer)
{
    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCS_Control_ResetCCStatus", "Entered"));

    (void) DecoderReset(bResetTransportLayer); 

    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCS_Control_ResetCCStatus", "Notifying CC_EV_RESET to SUB_Q"));

    (void) OSQEasyPost((void*)&tControlResetType, 
                sizeof(tControlResetType), 
                SUB_EV_QUEUE, 
                OSGetTaskID(), 
                SUB_TASK, 
                CC_EV_RESET);
}

/*------------------------------------------------------------------------*/
/**
 * Sends an error message to service monitor
 */
void CCS_Control_SendCCErrorMessageToSVM(void)
{
    SDF_PL_CC_SERVICE_ID               tEventPayload;
    CCS_DecoderCaptionServiceTypeT tServiceType;
    UBYTE                              ubServiceId;

    /* Get current service. */
    (void) DecoderGetCaptionService(&tServiceType, &ubServiceId);

    tEventPayload.service_id = ubServiceId;
    tEventPayload.type = (tServiceType == eCaptionServiceType_708) ? 
                         (CC_TYPE_DTVCC) : 
                         (CC_TYPE_LINE21);
     CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCS_Control_SendCCErrorMessageToSVM", "Notifying SVM_EV_CC_ERROR to SVM_Q"));

    (void) OSQEasyPost(&tEventPayload, 
                sizeof(tEventPayload), 
                SVM_EV_QUEUE, 
                OSGetTaskID(), 
                SVM_TASK, 
                SVM_EV_CC_ERROR);
}

/*--------------------------------------------------------------------------*/
/**
 * Notifies the client of the change in caption service.
 * @param tStatus              - Service status.
 * @param ubServiceId          - Service Id.
 * @param tServiceType         - Service type.
 * @return eSuccess             - Command successfully done.
*/
CCS_ReturnT CCS_Control_CaptionServiceNotification(CCS_DecoderCaptionServiceStatusT tStatus,
                                                                                UBYTE                                            ubServiceId,
                                                                                CCS_DecoderCaptionServiceTypeT   tServiceType)
{
    if (tStatus == eCaptionServiceStatus_Present)
    {
        /* CC Service present, post event to SVM. */

        CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCS_Control_CaptionServiceNotification", "Notifying SVM_EV_CC_PRESENT to SVM_Q"));
        (void) OSQEasyPost(NULL, 
                    0u, 
                    SVM_EV_QUEUE, 
                    OSGetTaskID(), 
                    SVM_TASK, 
                    SVM_EV_CC_PRESENT);
    }
    else
    {

    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCS_Control_CaptionServiceNotification", "Notifying SVM_EV_CC_NOT_PRESENT to SVM_Q"));
        /* CC Service not present, post event to SVM. */
        (void) OSQEasyPost(NULL,
                    0u, 
                    SVM_EV_QUEUE, 
                    OSGetTaskID(), 
                    SVM_TASK, 
                    SVM_EV_CC_NOT_PRESENT);
    }
    
    return eSuccess;
}


/*--------------------------------------------------------------------------*/
/**
 * Notifies the client of a decoding error.
 * @param ubServiceId          - Service Id.
 * @param tServiceType         - Service type.
 * @return eSuccess             - Command successfully done.
 */
 /* CQ 101542 - Reset is too viscious, causes CC to stop even on recoverable error */
CCS_ReturnT CCS_Control_CaptionErrorNotification(BOOLEAN                        bInformClient, 
                                                 UBYTE                          ubServiceId,
                                                 CCS_DecoderCaptionServiceTypeT tServiceType)
{
    CCS_ReturnT tReturn = eSuccess;

    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCS_Control_CaptionErrorNotification", "########## CC Error #########"));
    /* Reset the CC system */
    CCS_Control_ResetCCStatus(eCCS_CONTROL_RESET_COLD, TRUE);

    /* This is only true if we tried to Turn On CC for the client, but failed */
    if (bInformClient == TRUE)
    {
        CCS_Control_DisableClosedCaptions();
        CCS_Control_SendCCErrorMessageToSVM();
    }
    return tReturn;
}
