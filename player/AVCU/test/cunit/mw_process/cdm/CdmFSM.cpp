/*
 * =====================================================================================
 *
 *       Filename:  CdmFSM.cpp
 *
 *    Description:
 *
 *        Version:  1.0
 *        Created:  05/10/2016 01:58:58 PM
 *       Revision:  none
 *       Compiler:  gcc
 *
 *         Author:  Ivan Di Prima, idiprima@cisco.com
 *   Organization:  Cisco
 *
 * =====================================================================================
 */



#ifdef __cplusplus
extern "C"
{
#endif
    /* includes of c header files */
#include <stdio.h>
#include "diag.h"
#include "diag_log.h"
#include "systemstring.h"
#include "systemlang.h"
#include "memman_api.h"

#include "avcu_cdm_api.h"
#include "avcu_cdm_server.h"
#include "avcu_cdm_server_ipc.h"
#include "avcu_cdm_common.h"
#include "avcu_test_common.h"

#ifdef __cplusplus
}
#endif

#include <new>
#include <string>
#include "avcu_cdm_test_common.hpp"
#include "avcu_cdm_decrypter.hpp"
#include "avcu_cdm_clearkey.hpp"
#include "avcu_cdm_statemachine.hpp"
#include "CdmFSMTest.hpp"

#define CDM_TEST_FSM_NUM_TRANSITIONS    (5*5)

/*****************************************************************************\
  \Variables
\*****************************************************************************/
AVCU_TEST_DEFINE_LOGGING_ID
int32_t CdmFSMTest::m_count = 0; /* num of class inst */

typedef struct _FSMTests
{
    CdmFSMTest    *CdmFSM;  /* test class inst */
    std::string   title;    /* test title */
} FSMTests;

/* **********************************
 *  CDM clearkey callbacks
 * **********************************/
void ckcb3 (AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
            const void *userData,
            AVCU_CDM_API_EventType eventType,
            const uint8_t *licenseRequestData,
            uint32_t licenseRequestLen)
{
    DIAG_DECLARE_FUNCTION("ckcb3");
    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);

    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("callback1 called"));
}

void ckcb4 (AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
            const void *userData,
            AVCU_CDM_API_EventType eventType,
            const uint8_t *licenseRequestData,
            uint32_t licenseRequestLen)
{
    DIAG_DECLARE_FUNCTION("ckcb4");
    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);

    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("callback2 called"));
}

/* **********************************
 *  Test_CdmFSM
 * **********************************/
SYSTEM_STATUS Test_CdmFSM(void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;
    int num_inst = 0;
    const uint8_t medstr[] = MEDIA_KEY_SYSTEM_CLEARKEY_NAME;
    const char *initstr1 = (const char*)AVCU_CDM_TEST_INITDATA_1;
    //const uint8_t initstr2[] = "init 2";
    //const uint8_t initstr3[] = "init 3";
    const uint8_t appstr1[] = "app 1";
    //const uint8_t appstr2[] = "app 2";
    //const uint8_t appstr3[] = "app 3";
    const char *licestr1 = AVCU_CDM_TEST_LICENSE_REQUEST_1;
    //const uint8_t licestr2[] = "lice 2";
    //const uint8_t licestr3[] = "lice 3";
    //const uint8_t licestr4[] = "lice 4";

    DIAG_DECLARE_FUNCTION("Test_CdmFSM");
    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);

    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("TEST #3A - FSM Legal states"));

    CdmFSMTestInit* FSMTestInit;

    /* init tests */
    FSMTestInit = new CdmFSMTestInit(medstr, (const uint8_t*) initstr1, appstr1, (const uint8_t*) licestr1, &ckcb3, &ckcb4);
    FSMTests FSM[CDM_TEST_FSM_NUM_TRANSITIONS];

    FSM[0].title = "Start->Pending";
    FSM[0].CdmFSM = new CdmFSMTest(CDMCPP::CdmDecrypterSessionEvent_RequestLicense,
                                   FSMTestInit->GetStartInst(),
                                   CDMCPP::CdmDecrypterStateId_Pending,
                                   FSMTestInit->GetRunMessage());

    FSM[1].title = "Pending->Ready";
    FSM[1].CdmFSM = new CdmFSMTest(CDMCPP::CdmDecrypterSessionEvent_Update,
                                   FSMTestInit->GetPendInst(),
                                   CDMCPP::CdmDecrypterStateId_Ready,
                                   FSMTestInit->GetUpdateMessage());

    FSM[2].title = "Ready->Close";
    FSM[2].CdmFSM = new CdmFSMTest(CDMCPP::CdmDecrypterSessionEvent_Close,
                                   FSMTestInit->GetReadyInst(),
                                   CDMCPP::CdmDecrypterStateId_Close,
                                   FSMTestInit->GetRunMessage());

    FSM[3].title = "Close->Remove";
    FSM[3].CdmFSM = new CdmFSMTest(CDMCPP::CdmDecrypterSessionEvent_Remove,
                                   FSMTestInit->GetCloseInst(),
                                   CDMCPP::CdmDecrypterStateId_Last,
                                   FSMTestInit->GetRunMessage());

    /*  run tests */
    num_inst = CdmFSMTest::GetCount();
    for( int i = 0; i < num_inst; i++ )
    {
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Testing: %s", FSM[i].title.c_str()));
        FSM[i].CdmFSM->Run(FSMTestInit->GetSess());
    }

    /* Clean-up */
    for( int i = 0; i < num_inst; i++ )
    {
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Cleaning: %s", FSM[i].title.c_str()));
        delete FSM[i].CdmFSM;
    }
    AVCU_CDM_CHECK_TRUE(CdmFSMTest::GetCount() == 0);

    delete FSMTestInit;


#if 0 //removing this for now, will need to be added when use ipc mocks is okay

    /*  init tests */
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("TEST #3B - FSM Error states"));

    FSMTestInit = new CdmFSMTestInit(medstr, (const uint8_t*) initstr1, appstr1, (const uint8_t*) licestr1, &ckcb3, &ckcb4);

    FSM[0].title = "Start->Error";
    FSM[0].CdmFSM = new CdmFSMTest(CDMCPP::CdmDecrypterSessionEvent_Error,
                                   FSMTestInit->GetStartInst(),
                                   CDMCPP::CdmDecrypterStateId_Error,
                                   FSMTestInit->GetRunMessage());

    FSM[1].title = "Error->Pending";
    FSM[1].CdmFSM = new CdmFSMTest(CDMCPP::CdmDecrypterSessionEvent_RequestLicense,
                                   FSMTestInit->GetErrInst(),
                                   CDMCPP::CdmDecrypterStateId_Pending,
                                   FSMTestInit->GetRunMessage());

    FSM[2].title = "Error->Update";
    FSM[2].CdmFSM = new CdmFSMTest(CDMCPP::CdmDecrypterSessionEvent_Update,
                                   FSMTestInit->GetErrInst(),
                                   CDMCPP::CdmDecrypterStateId_Pending, /* this exit state is unchnaged to the previous */
                                   FSMTestInit->GetUpdateMessage());

    FSM[3].title = "Error->Error";
    FSM[3].CdmFSM = new CdmFSMTest(CDMCPP::CdmDecrypterSessionEvent_Error,
                                   FSMTestInit->GetErrInst(),
                                   CDMCPP::CdmDecrypterStateId_Pending, /* this exit state is unchnaged to the previous */
                                   FSMTestInit->GetRunMessage());

    FSM[4].title = "Error->Close";
    FSM[4].CdmFSM = new CdmFSMTest(CDMCPP::CdmDecrypterSessionEvent_Close,
                                   FSMTestInit->GetErrInst(),
                                   CDMCPP::CdmDecrypterStateId_Close,
                                   FSMTestInit->GetRunMessage());

    FSM[5].title = "Error->Remove";
    FSM[5].CdmFSM = new CdmFSMTest(CDMCPP::CdmDecrypterSessionEvent_Remove,
                                   FSMTestInit->GetErrInst(),
                                   CDMCPP::CdmDecrypterStateId_Close,
                                   FSMTestInit->GetRunMessage());

    /*  run tests */
    num_inst = CdmFSMTest::GetCount();
    for( int i = 0; i < num_inst; i++ )
    {
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Testing: %s", FSM[i].title.c_str()));
        FSM[i].CdmFSM->Run(FSMTestInit->GetSess());
    }

    /* Clean-up */
    for( int i = 0; i < num_inst; i++ )
    {
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Cleaning: %s", FSM[i].title.c_str()));
        delete FSM[i].CdmFSM;
    }
    AVCU_CDM_CHECK_TRUE(CdmFSMTest::GetCount() == 0);

    delete FSMTestInit;

#endif

    DIAG_LOG_FN_EXIT(AVCU_TEST_LoggingId, status);
    DIAG_LOG_RETURN(AVCU_TEST_LoggingId, ("End"));
    return status;
}



