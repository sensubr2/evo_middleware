/*
 * =====================================================================================
 *
 *       Filename:  CdmFSMTest.cpp
 *
 *    Description:
 *
 *        Version:  1.0
 *        Created:  05/24/2016 02:49:57 PM
 *       Revision:  none
 *       Compiler:  gcc
 *
 *         Author:  Ivan Di Prima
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
#include "avcu_test_common_cdm.h"

#ifdef __cplusplus
}
#endif

#include "CdmFSMTest.hpp"
#include "avcu_cdm_clearkey.hpp"
#include "avcu_cdm_decrypter.hpp"


AVCU_TEST_DEFINE_LOGGING_ID

MEMMAN_API_MemoryPoolHandle* CdmFSMTestInit::m_MemPool = NULL;

/* **********************************************************
 * Init Class functions
 * *********************************************************/
CdmFSMTestInit::CdmFSMTestInit(const uint8_t *medstr, const uint8_t *initstr, const uint8_t *appstr, const uint8_t *licestr, AVCU_CDM_API_SessionCallback  cb_run, AVCU_CDM_API_SessionCallback cb_upd)
{
    uint32_t lic_strlen = 0;

    DIAG_DECLARE_FUNCTION("CdmFSMTestInit(...)");
    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);

    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    if(m_MemPool == NULL)
    {
        status = MEMMAN_API_Init();
        AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));

        status = MEMMAN_API_MemoryPoolCreateP(&m_MemPool,
                                              "AVCU_CDM_TESTS",                   /* name of memory pool */
                                              0u,                                 /* flags (reserved for future use) */
                                              NULL,                               /* Let MemMan decide address */
                                              1024,                                /* chunk size is given size */
                                              MEMMAN_API_MEMORY_POOL_NO_CHUNK,    /* no need to grow */
                                              NULL);
        AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));
    }

    status = SYSTEMSTRING_Init();
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));

    status = SYSTEMSTRING_Create(appstr,
                                 strlen((char*)appstr),
                                 SYSTEMSTRING_ENCODING_ISO_8859_1,
                                 SYSTEMLANG_ISO639_any,
                                 true,
                                 &m_appHdl);
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));

    status = SYSTEMSTRING_Create(medstr,
                                 strlen((char*)medstr),
                                 SYSTEMSTRING_ENCODING_ISO_8859_1,
                                 SYSTEMLANG_ISO639_any,
                                 true,
                                 &m_medHdl);
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));

    status = AVCU_CDM_Server_CreateInstance(AVCU_CDM_TEST_AVCU_SESSION_ID_1, NULL, &m_instHdl);
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));

    m_sess =  new CDMCPP::CdmClearKeySession();
    status = m_sess->CreateSession(m_instHdl, initstr, strlen((char*)initstr), m_appHdl);
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));

    m_start = new CDMCPP::CdmDecrypterStateStart(m_sess);
    m_pend  = new CDMCPP::CdmDecrypterStatePending(m_sess);
    m_err   = new CDMCPP::CdmDecrypterStateError(m_sess);
    m_close = new CDMCPP::CdmDecrypterStateClose(m_sess);
    m_ready = new CDMCPP::CdmDecrypterStateReady(m_sess);

    //status = AVCU_CDM_Server_CreateDecrypterInstance(m_instHdl, m_medHdl, m_initHdl, m_appHdl, &m_decHdl);
    AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));

    lic_strlen = strlen((char*)licestr);
    m_msg_run = new AVCU_CDM_IPC_MESSAGE;
    m_msg_upd = new AVCU_CDM_IPC_MESSAGE + AVCU_CDM_WORD_ALIGNED_SZ(lic_strlen);

    m_msg_run->type.msgToServer_type = AVCU_CDM_IPC_MSG_TO_SVR_MEDIA_KEY_REMOVE;
    m_msg_run->payload.generateKeyInfo.cdmDecrypterHandle = (AVCU_CDM_API_DECRYPTER_HANDLE) m_decHdl;
    m_msg_run->payload.generateKeyInfo.cdmSessionCallback = cb_run;

    m_msg_upd->payload.mediaKeyUpdateInfo.cdmDecrypterHandle = (AVCU_CDM_API_DECRYPTER_HANDLE) m_decHdl;
    m_msg_upd->payload.mediaKeyUpdateInfo.licenseDataBuff.pBuf = &m_msg_upd->payload.mediaKeyUpdateInfo.vszMem.varSzDataBuff[0];
    strncpy((char*)m_msg_upd->payload.mediaKeyUpdateInfo.licenseDataBuff.pBuf, (const char*)licestr, (size_t)lic_strlen);
    m_msg_upd->payload.mediaKeyUpdateInfo.licenseDataBuff.szData = lic_strlen;
    m_msg_upd->payload.mediaKeyUpdateInfo.cdmSessionCallback = cb_upd;

    DIAG_LOG_FN_EXIT(AVCU_TEST_LoggingId, status);
}

CdmFSMTestInit::CdmFSMTestInit()
{
    DIAG_DECLARE_FUNCTION("CdmFSMTestInit()");
    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);

    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    if(m_MemPool == NULL)
    {
        status = MEMMAN_API_Init();
        AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));

        status = MEMMAN_API_MemoryPoolCreateP(&m_MemPool,
                                              "AVCU_CDM_TESTS",                   /* name of memory pool */
                                              0u,                                 /* flags (reserved for future use) */
                                              NULL,                               /* Let MemMan decide address */
                                              1024,                                /* chunk size is given size */
                                              MEMMAN_API_MEMORY_POOL_NO_CHUNK,    /* no need to grow */
                                              NULL);
        AVCU_CDM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));
    }

    DIAG_LOG_FN_EXIT(AVCU_TEST_LoggingId, status);
}


CdmFSMTestInit::~CdmFSMTestInit()
{
    /* we do not destroy SYSTEMSTRINGs as they are destroyed in CDM */
    delete m_start;
    delete m_pend;
    delete m_err;
    delete m_close;
    delete m_ready;
    delete m_sess;
    delete m_msg_run;
    if(m_MemPool != NULL)
    {
        MEMMAN_API_MemoryPoolDestroyP(m_MemPool);
        MEMMAN_API_Term();
        m_MemPool = NULL;
    }
}


/* **********************************************************
 * Test Class functions
 * *********************************************************/
CdmFSMTest::~CdmFSMTest()
{
    m_state_inst = NULL;
    m_exp_state = CDMCPP::CdmDecrypterStateId_Error;
    m_event = CDMCPP::CdmDecrypterSessionEvent_Error;
    m_msg = NULL;
    --m_count;
}

void CdmFSMTest::Run(CDMCPP::CdmClearKeySession* sess)
{
    DIAG_DECLARE_FUNCTION("CdmFSMTest::Run");
    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);
    m_state_inst->handleStateEvent(m_event, (const uint8_t *)m_msg, (uint32_t)sizeof(AVCU_CDM_IPC_MESSAGE));
    AVCU_CDM_CHECK_TRUE(sess->GetCurrentState() == m_exp_state);
    DIAG_LOG_FN_EXIT(AVCU_TEST_LoggingId, 0);
}

