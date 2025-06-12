/*Copyright (c) CISCO 2016

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifdef __cplusplus
extern "C"
{
#endif
/* includes of c header files */
#include "avcu_test_common.h"
#include "avcu_cdm_mem.h"
#include <stdio.h>
#include "diag.h"
#include "diag_log.h"
#include "memman_api.h"
#include <CUnit.h>

#ifdef __cplusplus
}
#endif

#include <new>
#include "avcu_cdm_test_common.hpp"
#include "cdmi_imp.h"

using namespace PRCDMi;

/*****************************************************************************\
  \Variables
\*****************************************************************************/
AVCU_TEST_DEFINE_LOGGING_ID

/* **********************************
 *  Test_CdmPlayReadySession
 * **********************************/
SYSTEM_STATUS Test_CdmPlayReadySession(void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    CMediaKeySession *pMediaKeySession = NULL;
    void *temp_p = NULL;

    DIAG_DECLARE_FUNCTION("Test_CdmPlayReadySession");
    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);

    temp_p = AVCU_CDM_MEM_malloc(sizeof(CMediaKeySession));
    if(temp_p != NULL)
    {
        pMediaKeySession = new(temp_p) CMediaKeySession();
    }

    if(pMediaKeySession == NULL)
    {
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("MediaKeySession Creation Failed"));
    }
    else
    {
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("MediaKeySession Creation Succeeded pMediaKeySession %#x", pMediaKeySession));
        status = AVCU_CDM_API_STATUS_OK;

        pMediaKeySession->~CMediaKeySession(); 
        AVCU_CDM_MEM_free(temp_p);
    }

    DIAG_LOG_FN_EXIT(AVCU_TEST_LoggingId, status);
    DIAG_LOG_RETURN(AVCU_TEST_LoggingId, ("End"));

    return status;
}



