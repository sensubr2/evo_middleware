/*****************************************************************************
*  Copyright (c) 2014  : CISCO Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO Systems. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Evolution Metadata Program
*  Task/Module Name    : Data provider
*  File Name           : stub_dbo_cmdc_autocomplete_handler.c
*  Author              : Dilip Kumar
*  Creation Date       :
*
*  Description         : Stubs for CMDC-Plugin Auto-Complete handlers.
*                        This file will be compiled only for one-way boxes
*                        and these functions shouldn't be invoked at all.
*
******************************************************************************/
/**
 * include files
 */
#include "diag_log.h"
#include "dbo_cmdc_log.h"

/**
 * Function prototypes
 */
void DBO_CMDC_ProcessStartAutocompleteRequest(void   *handler_param);
void DBO_CMDC_ProcessStopAutocompleteRequest(void   *handler_param);
void DBO_CMDC_ProcessDestroyAutocompleteRequest(void   *handler_param);

/**
 * Function Implementations
 */
void DBO_CMDC_ProcessStartAutocompleteRequest(void   *handler_param)
{
    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    DBO_CMDC_LOG_FATAL(("This is Stub for Non-Connected boxes. This function shouldn't be invoked"));

    DBO_CMDC_LOG_FN_EXIT(0);
    return;
}


void DBO_CMDC_ProcessStopAutocompleteRequest(void   *handler_param)
{
    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    DBO_CMDC_LOG_FATAL(("This is Stub for Non-Connected boxes. This function shouldn't be invoked"));

    DBO_CMDC_LOG_FN_EXIT(0);
    return;
}


void DBO_CMDC_ProcessDestroyAutocompleteRequest(void   *handler_param)
{
    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    DBO_CMDC_LOG_FATAL(("This is Stub for Non-Connected boxes. This function shouldn't be invoked"));

    DBO_CMDC_LOG_FN_EXIT(0);
    return;
}

