/*
 * Copyright (c) 2012: NDS Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */
#ifndef SSPKWRAPPERTEST_H
#define SSPKWRAPPERTEST_H

#include "gtest/gtest.h"

namespace abr {

class SSPKWrapperTest : public ::testing::TestWithParam<const char *> {
protected:
    SSPKWrapperTest();
    void AsyncPreProcessor(void);
    void ActivateAsyncPreProcessor(void);

public:
    /* access to test the setNextSource method of the AbrBridgeSmoothStream class */
    void SetNextSource(const porting::string &uri);

    /* access to check the value of the m_playreadyCustomData member of the AbrBridgeSmoothStream class */
    const char * getPlayreadyCustomData(void);

    /* thread synchronisation */
    static porting::condition m_TestCondition;
    static porting::mutex m_TestMutex;
    static bool m_newDecryptData;
    static bool m_PreProcessingActive;
    static porting::condition m_pesCBCondition;
    static porting::mutex m_pesCBMutex;
    static bool m_pesReceived;

    static ABR_PTS_90_KHZ m_currentPts;

private:
    // An auto pointer to the test thread.
    porting::auto_ptr<WorkThread<porting::shared_ptr<WorkFunctor> > > m_thread;

    /* Nested functor class to test Decrypt Pending functionality */
    class doAsyncPreProcessRequest : public WorkFunctor {

    public:

        /* Constructor */
        doAsyncPreProcessRequest(SSPKWrapperTest *pSSPKWrapperTest) : m_pSSPKWrapperTest(pSSPKWrapperTest) {}

        /* Function call operator. */
        void operator()();

    protected:

        /*
         * Access to the SSPKWrapperTest member
         * @return A pointer to the SSPKWrapperTest member
         */
        SSPKWrapperTest *getSSPKWrapperTest() { return m_pSSPKWrapperTest; }

    private:

        /// The SSPKWrapperTest instance
        SSPKWrapperTest * const m_pSSPKWrapperTest;
    };
};

} // namespace abr

#endif
