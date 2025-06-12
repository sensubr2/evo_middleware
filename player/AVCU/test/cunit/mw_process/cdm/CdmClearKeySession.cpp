/*
 * =====================================================================================
 *
 *       Filename:  CdmClearKeySession.cpp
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
#include "avcu_cdm_common.h"
#include "avcu_test_common.h"
#include "avcu_test_common_cdm.h"
#include "avcu_cdm_server.h"

#ifdef __cplusplus
}
#endif

#include <new>
#include "avcu_cdm_test_common.hpp"
#include "avcu_cdm_clearkey.hpp"
#include "avcu_cdm_decrypter.hpp"

/*****************************************************************************\
  \Variables
\*****************************************************************************/
AVCU_TEST_DEFINE_LOGGING_ID

/* **********************************
 *  CDM clearkey callbacks
 * **********************************/
void ckcb1 (AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
            const void *userData,
            AVCU_CDM_API_EventType eventType,
            const uint8_t *licenseRequestData,
            uint32_t licenseRequestLen)
{
    DIAG_DECLARE_FUNCTION("ckcb1");
    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);

    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("callback1 called"));
}

void ckcb2 (AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
            const void *userData,
            AVCU_CDM_API_EventType eventType,
            const uint8_t *licenseRequestData,
            uint32_t licenseRequestLen)
{
    DIAG_DECLARE_FUNCTION("ckcb2");
    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);

    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("callback2 called"));
}

/* **********************************
 *  Test_CdmClearKeySession
 * **********************************/
SYSTEM_STATUS Test_CdmClearKeySession(void)
{
    CDMCPP::CdmClearKeySession * sess1 = 0;
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;
    const uint8_t medstr1[] = MEDIA_KEY_SYSTEM_CLEARKEY_NAME;
    const uint8_t medstr2[] = "not.clearkey.w3c.org";
    const uint8_t medstr3[] = MEDIA_KEY_SYSTEM_CLEARKEY_NAME;
    const char *initstr1 = (const char*)AVCU_CDM_TEST_INITDATA_1;
    const char *initstr2 = (const char*)AVCU_CDM_TEST_INITDATA_2;
    const char *initstr3 = (const char*)AVCU_CDM_TEST_INITDATA_3;
    const uint8_t appstr1[] = "app 1";
    const uint8_t appstr2[] = "app 2";
    const uint8_t appstr3[] = "app 3";
    const char *licestr1 = AVCU_CDM_TEST_LICENSE_REQUEST_1;
    const char *licestr2 = AVCU_CDM_TEST_LICENSE_REQUEST_2;
    const char *licestr3 = AVCU_CDM_TEST_LICENSE_REQUEST_3;
    const char *licestr4 = AVCU_CDM_TEST_LICENSE_REQUEST_1;
    ACVU_CDM_RAW_DATA licenseRequest = {};
    AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle = AVCU_CDM_API_INSTANCE_HANDLE_ILLEGAL;
    uint32_t cdmStatus = 0;

    SYSTEMSTRING_Handle medHdl, medHdl3, initHdl1, initHdl2, initHdl3, initHdl4, appHdl1, appHdl2, appHdl3, appHdl4, liceHdl3, liceHdl4;
    AVCU_CDM_API_EventType event1, event2;

    DIAG_DECLARE_FUNCTION("Test_CdmClearKeySession");
    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);


    status = SYSTEMSTRING_Init();
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));

    /* test for the good case of clearkey session class */
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("TEST #1A - Single Session good case"));
    status = SYSTEMSTRING_Create(appstr1,
                                 strlen((char*)appstr1),
                                 SYSTEMSTRING_ENCODING_ISO_8859_1,
                                 SYSTEMLANG_ISO639_any,
                                 true,
                                 &appHdl1);
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));

    status = SYSTEMSTRING_Create(appstr2,
                                 strlen((char*)appstr2),
                                 SYSTEMSTRING_ENCODING_ISO_8859_1,
                                 SYSTEMLANG_ISO639_any,
                                 true,
                                 &appHdl2);
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));

    status = SYSTEMSTRING_Create(medstr1,
                                 strlen((char*)medstr1),
                                 SYSTEMSTRING_ENCODING_ISO_8859_1,
                                 SYSTEMLANG_ISO639_any,
                                 true,
                                 &medHdl);
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));

    /* Create CDM instance */
    status = AVCU_CDM_Server_CreateInstance(AVCU_CDM_TEST_AVCU_SESSION_ID_1, NULL, &cdmInstanceHandle);
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));

    /* TEST */
    sess1 =  new CDMCPP::CdmClearKeySession();
    status = sess1->CreateSession(cdmInstanceHandle, (const uint8_t*)AVCU_CDM_TEST_INITDATA_1, AVCU_CDM_TEST_INITDATA_1_LEN, appHdl1);
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));

    event1 = AVCU_CDM_API_EventType_KeyError;
    status = sess1->RequestLicense(&ckcb1, &event1, &licenseRequest);
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));
    AVCU_CDM_CHECK_TRUE(strcmp((const char*)licenseRequest.pData, licestr1) == 0U);
    AVCU_CDM_CHECK_TRUE(event1 == AVCU_CDM_API_EventType_KeyMessage);
    memset(licenseRequest.pData, 0, licenseRequest.size);

    event1 = AVCU_CDM_API_EventType_KeyError;
    status = sess1->UpdateDecrypter((const uint8_t*)licestr1, strlen((char*)licestr1), &ckcb1, &event1, &cdmStatus);
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));
    AVCU_CDM_CHECK_TRUE(event1 == AVCU_CDM_API_EventType_KeyReady);


    status = sess1->RemoveDecrypter();
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));
    delete sess1;

    /* test for the other remaining caeses of clearkey session class */
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("TEST #1B - Single Session other cases"));
    status = SYSTEMSTRING_Create(appstr1,
                                 strlen((char*)appstr1),
                                 SYSTEMSTRING_ENCODING_ISO_8859_1,
                                 SYSTEMLANG_ISO639_any,
                                 true,
                                 &appHdl1);
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));

    status = SYSTEMSTRING_Create(medstr1,
                                 strlen((char*)medstr1),
                                 SYSTEMSTRING_ENCODING_ISO_8859_1,
                                 SYSTEMLANG_ISO639_any,
                                 true,
                                 &medHdl);
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));

    sess1 =  new CDMCPP::CdmClearKeySession();
    status = sess1->CreateSession(cdmInstanceHandle, (const uint8_t*)AVCU_CDM_TEST_INITDATA_1, AVCU_CDM_TEST_INITDATA_1_LEN, appHdl1);
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));

    status = SYSTEMSTRING_Create(appstr2,
                                 strlen((char*)appstr2),
                                 SYSTEMSTRING_ENCODING_ISO_8859_1,
                                 SYSTEMLANG_ISO639_any,
                                 true,
                                 &appHdl2);
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));

    event1 = AVCU_CDM_API_EventType_UNDEF;

    status = sess1->RequestLicense(&ckcb1, &event1, &licenseRequest);
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));
    AVCU_CDM_CHECK_TRUE(strcmp((const char*)licenseRequest.pData, licestr1) == 0U);
    AVCU_CDM_CHECK_TRUE(event1 == AVCU_CDM_API_EventType_KeyMessage);
    memset(licenseRequest.pData, 0, licenseRequest.size);

    event1 = AVCU_CDM_API_EventType_UNDEF;

    status = sess1->RequestLicense(&ckcb1, &event1, &licenseRequest);
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));
    AVCU_CDM_CHECK_TRUE(strcmp((const char*)licenseRequest.pData, licestr1) == 0U);
    AVCU_CDM_CHECK_TRUE(event1 == AVCU_CDM_API_EventType_KeyMessage);
    memset(licenseRequest.pData, 0, licenseRequest.size);

    event1 = AVCU_CDM_API_EventType_UNDEF;

    status = sess1->UpdateDecrypter((const uint8_t*)licestr2, strlen((char*)licestr2), &ckcb1, &event1, &cdmStatus);
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));
    AVCU_CDM_CHECK_TRUE(event1 == AVCU_CDM_API_EventType_KeyReady);

    status = SYSTEMSTRING_Create((const uint8_t*)licestr3,
                                 strlen((char*)licestr3),
                                 SYSTEMSTRING_ENCODING_ISO_8859_1,
                                 SYSTEMLANG_ISO639_any,
                                 true,
                                 &liceHdl3);
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));

    event1 = AVCU_CDM_API_EventType_UNDEF;

    status = sess1->UpdateDecrypter((const uint8_t*)licestr3, strlen((char*)licestr3), &ckcb1, &event1, &cdmStatus);
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));
    AVCU_CDM_CHECK_TRUE(event1 == AVCU_CDM_API_EventType_KeyReady);

    /* test error cases */
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("TEST #1C - Single Session Invalid params cases"));

    event1 = AVCU_CDM_API_EventType_UNDEF;

    status = sess1->UpdateDecrypter(NULL, 0u, &ckcb1, &event1, &cdmStatus);
    AVCU_CDM_CHECK_TRUE(!SYSTEM_STATUS_IS_OK(status));
    AVCU_CDM_CHECK_TRUE(event1 == AVCU_CDM_API_EventType_KeyError);

    event1 = AVCU_CDM_API_EventType_UNDEF;

    status = sess1->RequestLicense(&ckcb1, &event1, NULL);
    AVCU_CDM_CHECK_TRUE(!SYSTEM_STATUS_IS_OK(status));
    AVCU_CDM_CHECK_TRUE(strcmp((const char*)licenseRequest.pData, licestr1) != 0U);
    AVCU_CDM_CHECK_TRUE(event1 == AVCU_CDM_API_EventType_KeyError);
    memset(licenseRequest.pData, 0, licenseRequest.size);

    delete sess1;

    /* fail instantiation */
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("TEST #1D - Fail class instantiation"));
    status = SYSTEMSTRING_Create(appstr1,
                                 strlen((char*)appstr1),
                                 SYSTEMSTRING_ENCODING_ISO_8859_1,
                                 SYSTEMLANG_ISO639_any,
                                 true,
                                 &appHdl1);
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));

    status = SYSTEMSTRING_Create(medstr2,
                                 strlen((char*)medstr2),
                                 SYSTEMSTRING_ENCODING_ISO_8859_1,
                                 SYSTEMLANG_ISO639_any,
                                 true,
                                 &medHdl);
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));

    sess1 =  new CDMCPP::CdmClearKeySession();
    status = sess1->CreateSession(cdmInstanceHandle, (const uint8_t*)AVCU_CDM_TEST_INITDATA_1, AVCU_CDM_TEST_INITDATA_1_LEN, appHdl1);

    AVCU_CDM_CHECK_TRUE(!SYSTEM_STATUS_IS_OK(status));


    /* in this test we instatiate 2 sessions and and then we run and update them
     * indipendently in a pseudo-random manner */
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("TEST #2A - Multiple Sessions"));

    CDMCPP::CdmClearKeySession* sess2 =  new CDMCPP::CdmClearKeySession();
    CDMCPP::CdmClearKeySession* sess4 =  new  CDMCPP::CdmClearKeySession();

    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Create Session 1"));
    status = SYSTEMSTRING_Create(appstr1,
                                 strlen((char*)appstr1),
                                 SYSTEMSTRING_ENCODING_ISO_8859_1,
                                 SYSTEMLANG_ISO639_any,
                                 true,
                                 &appHdl1);
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));

    status = SYSTEMSTRING_Create(medstr1,
                                 strlen((char*)medstr1),
                                 SYSTEMSTRING_ENCODING_ISO_8859_1,
                                 SYSTEMLANG_ISO639_any,
                                 true,
                                 &medHdl);
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));

    status = sess2->CreateSession(cdmInstanceHandle, (const uint8_t*)AVCU_CDM_TEST_INITDATA_1, AVCU_CDM_TEST_INITDATA_1_LEN, appHdl1);
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));


    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Create Session 2"));
    status = SYSTEMSTRING_Create(medstr3,
                                 strlen((char*)medstr3),
                                 SYSTEMSTRING_ENCODING_ISO_8859_1,
                                 SYSTEMLANG_ISO639_any,
                                 true,
                                 &medHdl3);
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));

    status = SYSTEMSTRING_Create(appstr2,
                                 strlen((char*)appstr2),
                                 SYSTEMSTRING_ENCODING_ISO_8859_1,
                                 SYSTEMLANG_ISO639_any,
                                 true,
                                 &appHdl2);

    status = sess4->CreateSession(cdmInstanceHandle, (const uint8_t*)AVCU_CDM_TEST_INITDATA_2, AVCU_CDM_TEST_INITDATA_2_LEN, appHdl2);
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));

    status = SYSTEMSTRING_Create(appstr2,
                                 strlen((char*)appstr2),
                                 SYSTEMSTRING_ENCODING_ISO_8859_1,
                                 SYSTEMLANG_ISO639_any,
                                 true,
                                 &appHdl4);

    event1 = AVCU_CDM_API_EventType_UNDEF;

    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Run Session 2"));
    status = sess4->RequestLicense(&ckcb2, &event2, &licenseRequest);
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));
    AVCU_CDM_CHECK_TRUE(strcmp((const char*)licenseRequest.pData, licestr2) == 0U);
    AVCU_CDM_CHECK_TRUE(event2 == AVCU_CDM_API_EventType_KeyMessage);
    memset(licenseRequest.pData, 0, licenseRequest.size);

    status = SYSTEMSTRING_Create(appstr3,
                                 strlen((char*)appstr3),
                                 SYSTEMSTRING_ENCODING_ISO_8859_1,
                                 SYSTEMLANG_ISO639_any,
                                 true,
                                 &appHdl3);
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));

    event1 = AVCU_CDM_API_EventType_UNDEF;

    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Run Session 1"));
    status = sess2->RequestLicense(&ckcb1, &event1, &licenseRequest);
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));
    AVCU_CDM_CHECK_TRUE(strcmp((const char*)licenseRequest.pData, licestr1) == 0U);
    AVCU_CDM_CHECK_TRUE(event1 == AVCU_CDM_API_EventType_KeyMessage);
    memset(licenseRequest.pData, 0, licenseRequest.size);

    event1 = AVCU_CDM_API_EventType_UNDEF;
    event2 = AVCU_CDM_API_EventType_UNDEF;

    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Update Session 1"));
    status = sess2->UpdateDecrypter((const uint8_t*)licestr2, strlen((char*)licestr2), &ckcb1, &event1, &cdmStatus);
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));
    AVCU_CDM_CHECK_TRUE(event1 == AVCU_CDM_API_EventType_KeyReady);

    event1 = AVCU_CDM_API_EventType_UNDEF;
    event2 = AVCU_CDM_API_EventType_UNDEF;

    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Update Session 2"));
    status = sess4->UpdateDecrypter((const uint8_t*)licestr3, strlen((char*)licestr3), &ckcb2, &event2, &cdmStatus);
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));
    AVCU_CDM_CHECK_TRUE(event2 == AVCU_CDM_API_EventType_KeyReady);

    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Destroy Session 2"));

    status = sess4->RemoveDecrypter();
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));
    delete sess4;

    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Update Session 1"));
    status = SYSTEMSTRING_Create((const uint8_t*)licestr4,
                                 strlen((char*)licestr4),
                                 SYSTEMSTRING_ENCODING_ISO_8859_1,
                                 SYSTEMLANG_ISO639_any,
                                 true,
                                 &liceHdl4);
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));

    event1 = AVCU_CDM_API_EventType_UNDEF;

    status = sess2->UpdateDecrypter((const uint8_t*)licestr4, strlen((char*)licestr4), &ckcb1, &event1, &cdmStatus);
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));
    AVCU_CDM_CHECK_TRUE(event1 == AVCU_CDM_API_EventType_KeyReady);

    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Destroy Session 1"));
    status = sess2->RemoveDecrypter();
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));
    delete sess2;

    /* Destroy CDM instance */
    AVCU_CDM_Server_DestroyInstance(cdmInstanceHandle);

    status = SYSTEMSTRING_Term();
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));

    DIAG_LOG_FN_EXIT(AVCU_TEST_LoggingId, status);
    DIAG_LOG_RETURN(AVCU_TEST_LoggingId, ("End"));
    return status;
}



