/*
 * =====================================================================================
 *
 *       Filename:  CdmFSM.hpp
 *
 *    Description:
 *
 *        Version:  1.0
 *        Created:  05/24/2016 02:42:14 PM
 *       Revision:  none
 *       Compiler:  gcc
 *
 *         Author:  Ivan Di Prima
 *   Organization:  Cisco
 *
 * =====================================================================================
 */

#ifndef _CDM_FSM_TEST_HPP_
#define _CDM_FSM_TEST_HPP_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#ifdef __cplusplus
extern "C"
{
#endif
    /* includes of c header files */
//#include <stdint.h>
#include "system_common.h"
#include "avcu_cdm_ipc_common.h"
#include "avcu_test_common_cdm.h"
#ifdef __cplusplus
}
#endif

#include "avcu_cdm_decrypter.hpp"
#include "avcu_cdm_clearkey.hpp"
#include "avcu_cdm_statemachine.hpp"


AVCU_TEST_DEFINE_LOGGING_ID
/***************************************************************************** \
  \Class Init
\*****************************************************************************/
#ifdef __cplusplus
class CdmFSMTestInit
{
    public:
        CdmFSMTestInit();
        CdmFSMTestInit(const uint8_t *medstr, const uint8_t *initstr, const uint8_t *appstr, const uint8_t *licestr, AVCU_CDM_API_SessionCallback  cb_run, AVCU_CDM_API_SessionCallback cb_upd);
        ~CdmFSMTestInit();
        CDMCPP::CdmDecrypterStateStart*      GetStartInst(void)  { return m_start; }
        CDMCPP::CdmDecrypterStatePending*    GetPendInst(void) { return m_pend; }
        CDMCPP::CdmDecrypterStateError*      GetErrInst(void)    { return m_err; }
        CDMCPP::CdmDecrypterStateClose*      GetCloseInst(void)  { return m_close; }
        CDMCPP::CdmDecrypterStateReady*      GetReadyInst(void)  { return m_ready; }
        AVCU_CDM_IPC_MESSAGE*                GetRunMessage(void)  { return m_msg_run; }
        AVCU_CDM_IPC_MESSAGE*                GetUpdateMessage(void)  { return m_msg_upd; }
        CDMCPP::CdmClearKeySession*          GetSess(void)  { return m_sess; }
        static MEMMAN_API_MemoryPoolHandle*  GetMemPool(void) { return m_MemPool;}
        void * operator new(size_t size)
        {
            DIAG_DECLARE_FUNCTION("CdmFSMTestInit::new overload");
            DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);

            SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;
            void   *ptr = NULL;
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


            if(m_MemPool != NULL)
            {
                ptr = MEMMAN_API_AllocStaticP(m_MemPool, size);
                AVCU_CDM_CHECK_TRUE(ptr != NULL);
                if(ptr != NULL)
                {
                    DIAG_LOG_FN_EXIT(AVCU_TEST_LoggingId, status);
                    return ptr;
                }
            }

            DIAG_LOG_FN_EXIT(AVCU_TEST_LoggingId, AVCU_CDM_API_STATUS_ERROR);
        };
        void operator delete(void* mem_ptr) {(void)MEMMAN_API_FreeStaticP(m_MemPool, mem_ptr);};
    private:
        CDMCPP::CdmDecrypterStateStart*      m_start;
        CDMCPP::CdmDecrypterStatePending*    m_pend;
        CDMCPP::CdmDecrypterStateError*      m_err;
        CDMCPP::CdmDecrypterStateClose*      m_close;
        CDMCPP::CdmDecrypterStateReady*      m_ready;
        CDMCPP::CdmClearKeySession*          m_sess;
        AVCU_CDM_IPC_MESSAGE*                m_msg_run;
        AVCU_CDM_IPC_MESSAGE*                m_msg_upd;
        AVCU_CDM_API_DECRYPTER_HANDLE        m_decHdl;
        AVCU_CDM_API_INSTANCE_HANDLE         m_instHdl;
        SYSTEMSTRING_Handle                  m_medHdl, m_initHdl, m_appHdl;
        static MEMMAN_API_MemoryPoolHandle*  m_MemPool;
};

/***************************************************************************** \
  \Class Test
\*****************************************************************************/
class CdmFSMTest
{
    friend class CdmFSMTestInit;
    public:
        CdmFSMTest() {}
        ~CdmFSMTest();
        CdmFSMTest(CDMCPP::CdmDecrypterSessionEvent event,
                   CDMCPP::CdmDecrypterState*       state_inst,
                   CDMCPP::CdmDecrypterStateId      exp_state,
                   AVCU_CDM_IPC_MESSAGE*            msg) :
                   m_event(event), m_state_inst(state_inst), m_exp_state(exp_state), m_msg(msg) { m_count++; }
        void Run(CDMCPP::CdmClearKeySession* sess);
        static int32_t GetCount() {return m_count;}
        void * operator new(size_t size)
        {
            DIAG_DECLARE_FUNCTION("CdmFSMTest::new overload");
            DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);
            void   *ptr = NULL;

            MEMMAN_API_MemoryPoolHandle* pool = CdmFSMTestInit::GetMemPool();
            if(pool != NULL)
            {
                ptr = MEMMAN_API_AllocStaticP(pool, size);
                AVCU_CDM_CHECK_TRUE(ptr != NULL);
                if(ptr != NULL)
                {
                    DIAG_LOG_FN_EXIT(AVCU_TEST_LoggingId, AVCU_CDM_API_STATUS_OK);
                    return ptr;
                }
            }

            DIAG_LOG_FN_EXIT(AVCU_TEST_LoggingId, AVCU_CDM_API_STATUS_ERROR);
        };
        void operator delete(void* mem_ptr) {(void)MEMMAN_API_FreeStaticP(CdmFSMTestInit::GetMemPool(), mem_ptr);};
    private:
        static int32_t                          m_count;
        CDMCPP::CdmDecrypterSessionEvent        m_event;
        CDMCPP::CdmDecrypterState*              m_state_inst;
        CDMCPP::CdmDecrypterStateId             m_exp_state;
        AVCU_CDM_IPC_MESSAGE*                   m_msg;
};

#endif //__cplusplus

#endif //_CDM_FSM_TEST_HPP_
