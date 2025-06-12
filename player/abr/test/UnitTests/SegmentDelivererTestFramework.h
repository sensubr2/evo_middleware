/*
 * Copyright (c) 2011: NDS Limited 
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
#ifndef SEGMENTDELIVERERTESTFRAMEWORK_H
#define SEGMENTDELIVERERTESTFRAMEWORK_H

#include "AbrCommon.h"
#include "ConsumerCallback.h"
#include "Primitive.h"

#include "gtest/gtest.h"

#include <iostream>
#include <sstream>
#include <string>

#include "NoRttiHelpers.h"

namespace abr {

namespace deliverer {

namespace unpaced {


struct Functor
{
    virtual void operator()()=0;
    virtual ~Functor(){}
};

static struct _NullFunctor_: public Functor
{
    virtual inline void operator()(){}
}NullFunctor;


struct ExactlyOne { enum { MIN = 1, MAX = 1 }; };
struct ExactlyOne_Swappable { enum { MIN = 1, MAX = 1, SWAP = 1 }; };
struct UptoOne { enum { MIN = 0, MAX = 1 }; };
struct AnyAmount { enum { MIN = 0, MAX = -1 }; };
struct AtLeastOne { enum { MIN = 1, MAX = -1 }; };
template<int Min, int Max>
struct Range{ enum { MIN = Min, MAX = Max }; };
struct None{ enum { MIN = -1, MAX = 0 }; };

template<typename T1>
struct MatchCallback1Param {
    virtual ~MatchCallback1Param() {}
    virtual ::testing::AssertionResult operator()(bool * result, const T1 expected1, const T1 actual1) = 0;
};

template<typename T1, typename T2>
struct MatchCallback2Params {
    virtual ~MatchCallback2Params() {}
    virtual ::testing::AssertionResult operator()(bool * result, const T1 expected1, const T1 actual1, const T2 expected2, const T2 actual2) = 0;
};

template<typename T1, typename T2, typename T3>
struct MatchCallback3Params {
    virtual ~MatchCallback3Params() {}
    virtual ::testing::AssertionResult operator()(bool * result, const T1 expected1, const T1 actual1, const T2 expected2, const T2 actual2, const T3 expected3, const T3 actual3) = 0;
};

template<typename T1, typename T2, typename T3, typename T4>
struct MatchCallback4Params {
    virtual ~MatchCallback4Params() {}
    virtual ::testing::AssertionResult operator()(bool * result, const T1 expected1, const T1 actual1, const T2 expected2, const T2 actual2, const T3 expected3, const T3 actual3, const T4 expected4, const T4 actual4) = 0;
};

template<typename T1, typename T2, typename T3, typename T4, typename T5>
struct MatchCallback5Params {
    virtual ~MatchCallback5Params() {}
    virtual ::testing::AssertionResult operator()(bool * result, const T1 expected1, const T1 actual1, const T2 expected2, const T2 actual2, const T3 expected3, const T3 actual3, const T4 expected4, const T4 actual4, const T5 expected5, const T5 actual5) = 0;
};

struct DontCheck {
    template<typename T>
    bool operator()(const T &expected, const T &actual) {
        return true;
    }
    TYPENAME_IMPL(DontCheck)
};

struct CheckEqual {
    template<typename T>
    bool operator()(const T &expected, const T &actual) {
        return (expected == actual);
    }
    TYPENAME_IMPL(CheckEqual)
};

struct CheckNotEqual {
    template<typename T>
    bool operator()(const T &expected, const T &actual) {
        return !(expected == actual);
    }
    TYPENAME_IMPL(CheckNotEqual)
};

struct CheckNonZero {
    template<typename T>
    bool operator()(const T &expected, const T &actual) {
        return (actual != 0);
    }
    TYPENAME_IMPL(CheckNonZero)
};

struct CheckContentsEqual {
    template<typename T>
    bool operator()(const T* expected, const T* actual) {
        if(expected != NULL && actual != NULL) {
            return (0 == memcmp((void*)expected, (void*)actual, sizeof(expected)));
        } else {
            return false;
        }
    }
    TYPENAME_IMPL(CheckContentsEqual)
};

struct CheckContentsNotEqual {
    template<typename T>
    bool operator()(const T* expected, const T* actual) {
        if(expected != NULL && actual != NULL) {
            return (0 != memcmp((void*)expected, (void*)actual, sizeof(expected)));
        } else {
            return false;
        }
    }
    TYPENAME_IMPL(CheckContentsNotEqual)
};

struct CheckNotNull {
    template<typename T>
    bool operator()(const T* expected, const T* actual) {
            return actual != NULL;
    }
    TYPENAME_IMPL(CheckNotNull)
};

struct CheckNull {
    template<typename T>
    bool operator()(const T* expected, const T* actual) {
            return actual == NULL;
    }
    TYPENAME_IMPL(CheckNull)
};

struct CheckPsiChangedFlag {
    bool operator()(const ABR_CHUNK_INFO * const expected, const ABR_CHUNK_INFO * const actual) {
        return (expected->_psiChangedFlag == actual->_psiChangedFlag);
    }
    TYPENAME_IMPL(CheckPsiChangedFlag)
};

template<typename T1, typename Policy>
struct Param1Check : virtual MatchCallback1Param<T1> {
    ::testing::AssertionResult operator()(bool * result, const T1 expected1, const T1 actual1) {
        *result = true;
        if (Policy()(expected1, actual1))
            return ::testing::AssertionSuccess() 
                << "Policy " << TypeName(Policy()) 
                << " check SUCCESS"
                << " : expected " << TypeName(expected1) << " " << toString(expected1) 
                << " : received " << TypeName(actual1) << " " << toString(actual1);
        else {
            *result = false;
            return ::testing::AssertionFailure() 
                << "Policy " << TypeName(Policy()) 
                << " check FAILURE" 
                << " : expected " << TypeName(expected1) << " " << toString(expected1) 
                << " : received " << TypeName(actual1) << " " << toString(actual1);
        }
    }
};

template<typename T1, typename T2, typename PolicyP1, typename PolicyP2>
struct Param2Check : virtual MatchCallback2Params<T1, T2> {
    ::testing::AssertionResult operator()(bool * result, const T1 expected1, const T1 actual1, const T2 expected2, const T2 actual2) {
        *result = false;
        if (!PolicyP1()(expected1, actual1))
            return ::testing::AssertionFailure() 
                << "PolicyP1 " << TypeName(PolicyP1()) 
                << " check FAILURE"
                << " : expected " << TypeName(expected1) << " " << toString(expected1) 
                << " : received " << TypeName(actual1) << " " << toString(actual1);
        else if (!PolicyP2()(expected2, actual2))
            return ::testing::AssertionFailure() 
                << "PolicyP2 " << TypeName(PolicyP2()) 
                << " check FAILURE" 
                << " : expected " << TypeName(expected2) << " " << toString(expected2) 
                << " : received " << TypeName(actual2) << " " << toString(actual2);
        else {
            *result = true;
            return ::testing::AssertionSuccess() << "Policy check success";
        }
    }
};

template<typename T1, typename T2, typename T3, typename PolicyP1, typename PolicyP2, typename PolicyP3>
struct Param3Check : virtual MatchCallback3Params<T1, T2, T3> {
    ::testing::AssertionResult operator()(bool * result, const T1 expected1, const T1 actual1, const T2 expected2, const T2 actual2, const T3 expected3, const T3 actual3) {
        *result = false;
        if (!PolicyP1()(expected1, actual1))
            return ::testing::AssertionFailure() 
                << "PolicyP1 " << TypeName(PolicyP1()) 
                << " check FAILURE"
                << " : expected " << TypeName(expected1) << " " << toString(expected1) 
                << " : received " << TypeName(actual1) << " " << toString(actual1);
        else if (!PolicyP2()(expected2, actual2))
            return ::testing::AssertionFailure() 
                << "PolicyP2 " << TypeName(PolicyP2()) 
                << " check FAILURE" 
                << " : expected " << TypeName(expected2) << " " << toString(expected2) 
                << " : received " << TypeName(actual2) << " " << toString(actual2);
        else if (!PolicyP3()(expected3, actual3))
            return ::testing::AssertionFailure() 
                << "PolicyP3 " << TypeName(PolicyP3()) 
                << " check FAILURE"
                << " : expected " << TypeName(expected3) << " " << toString(expected3) 
                << " : received " << TypeName(actual3) << " " << toString(actual3);
        else {
            *result = true;
            return ::testing::AssertionSuccess() << "Policy check success";
        }
    }
};

template<typename T1, typename PolicyP1, typename T2, typename PolicyP2, typename T3, typename PolicyP3, typename T4, typename PolicyP4>
struct Param4Check : virtual MatchCallback4Params<T1, T2, T3, T4> {
    ::testing::AssertionResult operator()(bool * result, const T1 expected1, const T1 actual1, const T2 expected2, const T2 actual2, const T3 expected3, const T3 actual3, const T4 expected4, const T4 actual4) {
        *result = false;
        if (!PolicyP1()(expected1, actual1))
            return ::testing::AssertionFailure() 
                << "PolicyP1 " << TypeName(PolicyP1()) 
                << " check FAILURE" 
                << " : expected " << TypeName(expected1) << " " << toString(expected1) 
                << " : received " << TypeName(actual1) << " " << toString(actual1);
        else if (!PolicyP2()(expected2, actual2))
            return ::testing::AssertionFailure() 
                << "PolicyP2 " << TypeName(PolicyP2()) 
                << " check FAILURE"
                << " : expected " << TypeName(expected2) << " " << toString(expected2) 
                << " : received " << TypeName(actual2) << " " << toString(actual2);
        else if (!PolicyP3()(expected3, actual3))
            return ::testing::AssertionFailure() 
                << "PolicyP3 " << TypeName(PolicyP3()) 
                << " check FAILURE"
                << " : expected " << TypeName(expected3) << " " << toString(expected3) 
                << " : received " << TypeName(actual3) << " " << toString(actual3);
        else if (!PolicyP4()(expected4, actual4))
            return ::testing::AssertionFailure() 
                << "PolicyP4 " << TypeName(PolicyP4()) 
                << " check FAILURE"
                << " : expected " << TypeName(expected4) << " " << toString(expected4) 
                << " : received " << TypeName(actual4) << " " << toString(actual4);
        else {
            *result = true;
            return ::testing::AssertionSuccess() << "Policy check success";
        }
    }
};

template<typename T1, typename PolicyP1, typename T2, typename PolicyP2, typename T3, typename PolicyP3, typename T4, typename PolicyP4, typename T5, typename PolicyP5>
struct Param5Check : virtual MatchCallback5Params<T1, T2, T3, T4, T5> {
    ::testing::AssertionResult operator()(bool * result, const T1 expected1, const T1 actual1, const T2 expected2, const T2 actual2, const T3 expected3, const T3 actual3, const T4 expected4, const T4 actual4, const T5 expected5, const T5 actual5) {
        *result = false;
        if (!PolicyP1()(expected1, actual1))
            return ::testing::AssertionFailure() 
                << "PolicyP1 " << TypeName(PolicyP1()) 
                << " check FAILURE"
                << " : expected " << TypeName(expected1) << " " << toString(expected1) 
                << " : received " << TypeName(actual1) << " " << toString(actual1);
        else if (!PolicyP2()(expected2, actual2))
            return ::testing::AssertionFailure() 
                << "PolicyP2 " << TypeName(PolicyP2()) 
                << " check FAILURE"
                << " : expected " << TypeName(expected2) << " " << toString(expected2) 
                << " : received " << TypeName(actual2) << " " << toString(actual2);
        else if (!PolicyP3()(expected3, actual3))
            return ::testing::AssertionFailure() 
                << "PolicyP3 " << TypeName(PolicyP3()) 
                << " check FAILURE"
                << " : expected " << TypeName(expected3) << " " << toString(expected3) 
                << " : received " << TypeName(actual3) << " " << toString(actual3);
        else if (!PolicyP4()(expected4, actual4))
            return ::testing::AssertionFailure() 
                << "PolicyP4 " << TypeName(PolicyP4()) 
                << " check FAILURE"
                << " : expected " << TypeName(expected4) << " " << toString(expected4) 
                << " : received " << TypeName(actual4) << " " << toString(actual4);
        else if (!PolicyP5()(expected5, actual5))
            return ::testing::AssertionFailure() 
                << "PolicyP5 " << TypeName(PolicyP5()) 
                << " check FAILURE"
                << " : expected " << TypeName(expected5) << " " << toString(expected5) 
                << " : received " << TypeName(actual5) << " " << toString(actual5);
        else {
            *result = true;
            return ::testing::AssertionSuccess() << "Policy check success";
        }
    }
};

}
}
// get back to abr namespace

namespace deliverer {

namespace unpaced {

struct DelivererCallbackStub : DelivererCallback {
    struct ReceivedCallback {
        virtual ~ReceivedCallback() {}
        bool checkParameterConstraints(const ReceivedCallback &actual){
            bool ret = checkParameterConstraintsImpl(actual);
            if (ret)
                setUpContext();
            return ret;
        };
        void setUpContext(){
            setUpContextImpl();
        }
        void printCallbackParams(){
            printCallbackParamsImpl();
        }
        TYPENAME_IMPL(ReceivedCallback)
    private:
        virtual void setUpContextImpl(){}
        virtual bool checkParameterConstraintsImpl(const ReceivedCallback &actual) = 0;
        virtual void printCallbackParamsImpl() = 0;
    };

    struct ReceivedCallback0 : ReceivedCallback {
        virtual bool checkParameterConstraintsImpl(const ReceivedCallback &actual) {
            return true;
        }
        virtual void printCallbackParamsImpl() { LOG_MESSAGE("Params:"); }
        TYPENAME_IMPL(ReceivedCallback0)
    };

    template<typename T1>
    struct ReceivedCallback1 : public ReceivedCallback {
        ReceivedCallback1(T1 t1) : m_param1(t1) {}
        template<typename MatchPolicy>
        ReceivedCallback1(const MatchPolicy &matchPolicy, T1 t1) : m_matchPolicy(new MatchPolicy(matchPolicy)), m_param1(t1) {}
        virtual bool checkParameterConstraintsImpl(const ReceivedCallback &actual) {
            bool result;
            SCOPED_TRACE(TypeName(this));
            EXPECT_TRUE((*m_matchPolicy)(&result, m_param1, static_cast<const ReceivedCallback1<T1> *>(&actual)->m_param1));
            return result;
        }
        virtual void printCallbackParamsImpl() {
            LOG_MESSAGE( "Params: " + toString(m_param1) );
        }
        abr::porting::shared_ptr<MatchCallback1Param<T1> > m_matchPolicy;
        T1 m_param1;
        TYPENAME_IMPL(ReceivedCallback1)
    };

    template<typename T1, typename T2>
    struct ReceivedCallback2 : public ReceivedCallback {
        ReceivedCallback2(T1 t1, T2 t2) : m_param1(t1), m_param2(t2) {}
        template<typename MatchPolicy>
        ReceivedCallback2(const MatchPolicy &matchPolicy, T1 t1, T2 t2) : m_matchPolicy(new MatchPolicy(matchPolicy)), m_param1(t1), m_param2(t2) {}
        virtual bool checkParameterConstraintsImpl(const ReceivedCallback &actual) {
            bool result;
            SCOPED_TRACE(TypeName(this));
            EXPECT_TRUE((*m_matchPolicy)(
                    &result,
                    m_param1, static_cast<const ReceivedCallback2<T1, T2> *>(&actual)->m_param1,
                    m_param2, static_cast<const ReceivedCallback2<T1, T2> *>(&actual)->m_param2));
            return result;
        }
        virtual void printCallbackParamsImpl() {
            LOG_MESSAGE( "Params: " + toString(m_param1) + ", " + toString(m_param2));
        }
        abr::porting::shared_ptr<MatchCallback2Params<T1, T2> > m_matchPolicy;
        T1 m_param1;
        T2 m_param2;
        TYPENAME_IMPL(ReceivedCallback2)
    };


    template<typename T1, typename T2, typename T3>
    struct ReceivedCallback3 : public ReceivedCallback {
        ReceivedCallback3(T1 t1, T2 t2, T3 t3) : m_param1(t1), m_param2(t2), m_param3(t3) {}
        template<typename MatchPolicy>
        ReceivedCallback3(const MatchPolicy &matchPolicy, T1 t1, T2 t2, T3 t3) : m_matchPolicy(new MatchPolicy(matchPolicy)), m_param1(t1), m_param2(t2), m_param3(t3) {}
        virtual bool checkParameterConstraintsImpl(const ReceivedCallback &actual) {
            bool result;
            SCOPED_TRACE(TypeName(this));
            EXPECT_TRUE((*m_matchPolicy)(
                    &result,
                    m_param1, static_cast<const ReceivedCallback3<T1, T2, T3> *>(&actual)->m_param1,
                    m_param2, static_cast<const ReceivedCallback3<T1, T2, T3> *>(&actual)->m_param2,
                    m_param3, static_cast<const ReceivedCallback3<T1, T2, T3> *>(&actual)->m_param3));
            return result;
        }
        virtual void printCallbackParamsImpl() {
            LOG_MESSAGE( "Params: " + toString(m_param1) + ", " + toString(m_param2) + ", " + toString(m_param3));
        }
        abr::porting::shared_ptr<MatchCallback3Params<T1, T2, T3> > m_matchPolicy;
        T1 m_param1;
        T2 m_param2;
        T3 m_param3;
        TYPENAME_IMPL(ReceivedCallback3)
    };

    template<typename T1, typename T2, typename T3, typename T4>
    struct ReceivedCallback4 : public ReceivedCallback {
        ReceivedCallback4(T1 t1, T2 t2, T3 t3, T4 t4) : m_param1(t1), m_param2(t2), m_param3(t3), m_param4(t4) {}
        template<typename MatchPolicy>
        ReceivedCallback4(const MatchPolicy &matchPolicy, T1 t1, T2 t2, T3 t3, T4 t4) : m_matchPolicy(new MatchPolicy(matchPolicy)), m_param1(t1), m_param2(t2), m_param3(t3), m_param4(t4) {}
        virtual bool checkParameterConstraintsImpl(const ReceivedCallback &actual) {
            bool result;
            SCOPED_TRACE(TypeName(this));
            EXPECT_TRUE((*m_matchPolicy)(
                    &result,
                    m_param1, static_cast<const ReceivedCallback4<T1, T2, T3, T4> *>(&actual)->m_param1,
                    m_param2, static_cast<const ReceivedCallback4<T1, T2, T3, T4> *>(&actual)->m_param2,
                    m_param3, static_cast<const ReceivedCallback4<T1, T2, T3, T4> *>(&actual)->m_param3,
                    m_param4, static_cast<const ReceivedCallback4<T1, T2, T3, T4> *>(&actual)->m_param4));
            return result;
        }
        virtual void printCallbackParamsImpl() {
            LOG_MESSAGE( "Params: " + toString(m_param1) + ", " + toString(m_param2) + ", " + toString(m_param3) + ", " + toString(m_param4));
        }
        abr::porting::shared_ptr<MatchCallback4Params<T1, T2, T3, T4> > m_matchPolicy;
        T1 m_param1;
        T2 m_param2;
        T3 m_param3;
        T4 m_param4;
        TYPENAME_IMPL(ReceivedCallback4)
    };

    template<typename T1, typename T2, typename T3, typename T4, typename T5>
    struct ReceivedCallback5 : public ReceivedCallback {
        ReceivedCallback5(T1 t1, T2 t2, T3 t3, T4 t4, T5 t5) : m_param1(t1), m_param2(t2), m_param3(t3), m_param4(t4), m_param5(t5) {}
        template<typename MatchPolicy>
        ReceivedCallback5(const MatchPolicy &matchPolicy, T1 t1, T2 t2, T3 t3, T4 t4, T5 t5) : m_matchPolicy(new MatchPolicy(matchPolicy)), m_param1(t1), m_param2(t2), m_param3(t3), m_param4(t4), m_param5(t5) {}
        virtual bool checkParameterConstraintsImpl(const ReceivedCallback &actual) {
            bool result;
            SCOPED_TRACE(TypeName(this));
            EXPECT_TRUE((*m_matchPolicy)(
                    &result,
                    m_param1, static_cast<const ReceivedCallback5<T1, T2, T3, T4, T5> *>(&actual)->m_param1,
                    m_param2, static_cast<const ReceivedCallback5<T1, T2, T3, T4, T5> *>(&actual)->m_param2,
                    m_param3, static_cast<const ReceivedCallback5<T1, T2, T3, T4, T5> *>(&actual)->m_param3,
                    m_param4, static_cast<const ReceivedCallback5<T1, T2, T3, T4, T5> *>(&actual)->m_param4,
                    m_param5, static_cast<const ReceivedCallback5<T1, T2, T3, T4, T5> *>(&actual)->m_param5));
            return result;
        }
        virtual void printCallbackParamsImpl() {
            LOG_MESSAGE( "Params: " + toString(m_param1) + ", " + toString(m_param2) + ", " + toString(m_param3) + ", " + toString(m_param4) + ", " + toString(m_param5));
        }
        abr::porting::shared_ptr<MatchCallback5Params<T1, T2, T3, T4, T5> > m_matchPolicy;
        T1 m_param1;
        T2 m_param2;
        T3 m_param3;
        T4 m_param4;
        T5 m_param5;
        TYPENAME_IMPL(ReceivedCallback5)
    };

    struct ReceivedHandleStatusNotification : public ReceivedCallback1<ABR_STATUS> {
        ReceivedHandleStatusNotification(ABR_STATUS t1,Functor& functor = NullFunctor)
            : ReceivedCallback1<ABR_STATUS>(t1),m_functor(functor) {}
        template<typename MatchPolicy>
        ReceivedHandleStatusNotification(const MatchPolicy &matchPolicy, ABR_STATUS t1,Functor& functor = NullFunctor)
            : ReceivedCallback1<ABR_STATUS>(matchPolicy, t1),m_functor(functor) {}
        void setUpContextImpl(){
            m_functor();
        }

        Functor& m_functor;
        TYPENAME_IMPL(ReceivedHandleStatusNotification)
    };

    struct ReceivedHandleStatistics : ReceivedCallback1<ABR_FEEDBACK_DETAIL> {
        ReceivedHandleStatistics(ABR_FEEDBACK_DETAIL feedbackDetail) : ReceivedCallback1<ABR_FEEDBACK_DETAIL>(feedbackDetail) {}
        template<typename MatchPolicy>
        ReceivedHandleStatistics(const MatchPolicy &matchPolicy, ABR_FEEDBACK_DETAIL feedbackDetail) : ReceivedCallback1<ABR_FEEDBACK_DETAIL>(matchPolicy, feedbackDetail) {}
        TYPENAME_IMPL(ReceivedHandleStatistics)
    };

    struct ReceivedCheckUrlProximity : ReceivedCallback2<const char *, int *> {
        ReceivedCheckUrlProximity(const char *url, int *localThreshold) : ReceivedCallback2<const char *, int *>(url, localThreshold) {}
        template<typename MatchPolicy>
        ReceivedCheckUrlProximity(const MatchPolicy &matchPolicy, const char *url, int *localThreshold) : ReceivedCallback2<const char *, int *>(matchPolicy, url, localThreshold) {}
        TYPENAME_IMPL(ReceivedCheckUrlProximity)
    };

    struct ReceivedHandleProximityChange : ReceivedCallback2<int, int> {
        ReceivedHandleProximityChange(int oldProximity, int newProximity) : ReceivedCallback2<int, int>(oldProximity, newProximity) {}
        template<typename MatchPolicy>
        ReceivedHandleProximityChange(const MatchPolicy &matchPolicy, int oldProximity, int newProximity) : ReceivedCallback2<int, int>(matchPolicy, oldProximity, newProximity) {}
        TYPENAME_IMPL(ReceivedHandleProximityChange)
    };

    struct ReceivedSelectionStateChange : ReceivedCallback2<SelectionState, SelectionState> {
        ReceivedSelectionStateChange(SelectionState oldState, SelectionState newState) : ReceivedCallback2<SelectionState, SelectionState>(oldState, newState) {}
        template<typename MatchPolicy>
        ReceivedSelectionStateChange(const MatchPolicy& matchPolicy, SelectionState oldState, SelectionState newState) : ReceivedCallback2<SelectionState, SelectionState>(matchPolicy, oldState, newState) {}
        TYPENAME_IMPL(ReceivedSelectionStateChange)
    };

    struct ReceivedHandleStartOfData : ReceivedCallback0 {
        TYPENAME_IMPL(ReceivedHandleStartOfData)
    };

    struct ReceivedHandleStartOfChunk : ReceivedCallback1<const ABR_CHUNK_INFO *const> {
        ReceivedHandleStartOfChunk(const ABR_CHUNK_INFO *const chunkInfo, Functor& functor = NullFunctor)
            : ReceivedCallback1<const ABR_CHUNK_INFO *const>(chunkInfo),m_functor(functor) {}

        template<typename MatchPolicy>
        ReceivedHandleStartOfChunk(const MatchPolicy &matchPolicy, const ABR_CHUNK_INFO *const chunkInfo, Functor& functor = NullFunctor)
            : ReceivedCallback1<const ABR_CHUNK_INFO *const>(matchPolicy, chunkInfo),m_functor(functor) {}

        void setUpContextImpl(){
            m_functor();
        }
        Functor& m_functor;
        TYPENAME_IMPL(ReceivedHandleStartOfChunk)
    };

    struct ReceivedHandleData : ReceivedCallback2<const unsigned char *const, const unsigned long> {
        ReceivedHandleData(const unsigned char *const ts, const unsigned long tsLength, Functor& functor = NullFunctor)
            : ReceivedCallback2<const unsigned char *const, const unsigned long>(ts, tsLength),m_functor(functor) {}
        template<typename MatchPolicy>
        ReceivedHandleData(const MatchPolicy &matchPolicy, const unsigned char *const ts, const unsigned long tsLength, Functor& functor = NullFunctor)
            : ReceivedCallback2<const unsigned char *const, const unsigned long>(matchPolicy, ts, tsLength),m_functor(functor) {}
        
        void setUpContextImpl(){
            m_functor();
        }

        Functor& m_functor;
        TYPENAME_IMPL(ReceivedHandleData)
    };

    struct ReceivedHandleAllPes : ReceivedCallback1<const ABR_PES *const> {
        ReceivedHandleAllPes(const ABR_PES *const pes, Functor& functor = NullFunctor) 
            : ReceivedCallback1<const ABR_PES *const>(pes), m_functor(functor) {}
        template<typename MatchPolicy>
        ReceivedHandleAllPes(const MatchPolicy &matchPolicy, const ABR_PES *const pes, Functor& functor = NullFunctor) 
            : ReceivedCallback1<const ABR_PES *const>(matchPolicy, pes), m_functor(functor) {}
        void setUpContextImpl(){
            m_functor();
        }

        Functor& m_functor;
        TYPENAME_IMPL(ReceivedHandleAllPes)
    };

    struct ReceivedRenderData : ReceivedCallback1<ABR_RENDER_TYPE> {
        ReceivedRenderData(const ABR_RENDER_TYPE renderData) : ReceivedCallback1<ABR_RENDER_TYPE>(renderData) {}
        template<typename MatchPolicy>
        ReceivedRenderData(const MatchPolicy &matchPolicy, const ABR_RENDER_TYPE renderData) : ReceivedCallback1<ABR_RENDER_TYPE>(matchPolicy, renderData) {}
        TYPENAME_IMPL(ReceivedRenderData)
    };

    struct ReceivedHandleEndOfChunk : ReceivedCallback0 {
        ReceivedHandleEndOfChunk(Functor& functor = NullFunctor)
            : m_functor(functor){}
        void setUpContextImpl(){
            m_functor();
        }

        Functor& m_functor;
        TYPENAME_IMPL(ReceivedHandleEndOfChunk)
    };

    struct ReceivedHandleEndOfData : ReceivedCallback0 {
        ReceivedHandleEndOfData(Functor& functor = NullFunctor)
            : m_functor(functor){}
        void setUpContextImpl(){
            m_functor();
        }

        Functor& m_functor;
        TYPENAME_IMPL(ReceivedHandleEndOfData)
    };

    struct ReceivedHandleStreamingReady : ReceivedCallback3<ABR_CHUNK_INFO, bool, bool> {

        ReceivedHandleStreamingReady(ABR_CHUNK_INFO chunkInfo, bool followingFlush, bool followingEcmPsiChange,Functor& functor = NullFunctor)
            : ReceivedCallback3<ABR_CHUNK_INFO, bool, bool>(chunkInfo, followingFlush, followingEcmPsiChange),m_functor(functor) {
        }

        template<typename MatchPolicy>
        ReceivedHandleStreamingReady(const MatchPolicy &matchPolicy,ABR_CHUNK_INFO chunkInfo, bool followingFlush, bool followingEcmPsiChange, Functor& functor = NullFunctor)
            : ReceivedCallback3<ABR_CHUNK_INFO, bool, bool>(matchPolicy, chunkInfo, followingFlush, followingEcmPsiChange),m_functor(functor) {
        }

        void setUpContextImpl(){
            m_functor();
        }

        Functor& m_functor;
        TYPENAME_IMPL(ReceivedHandleStreamingReady)
    };


    struct ReceivedHandleInitialContentUnavailable : ReceivedCallback0 {
        ReceivedHandleInitialContentUnavailable(Functor& functor = NullFunctor)
          : m_functor(functor){}
        void setUpContextImpl(){
            m_functor();
        }

        Functor& m_functor;
        TYPENAME_IMPL(ReceivedHandleInitialContentUnavailable)
    };

    struct ReceivedHandleDeliveryModeChangeCompleteNotification : ReceivedCallback2<ABR_DELIVERY_MODE, ABR_DELIVERY_MODE> {
        ReceivedHandleDeliveryModeChangeCompleteNotification(const ABR_DELIVERY_MODE oldDeliveryMode, const ABR_DELIVERY_MODE newDeliveryMode,Functor& functor = NullFunctor)
            : ReceivedCallback2<ABR_DELIVERY_MODE, ABR_DELIVERY_MODE>(oldDeliveryMode, newDeliveryMode),m_functor(functor) {}

        template<typename MatchPolicy>
        ReceivedHandleDeliveryModeChangeCompleteNotification(const MatchPolicy &matchPolicy, const ABR_DELIVERY_MODE oldDeliveryMode, const ABR_DELIVERY_MODE newDeliveryMode,Functor& functor = NullFunctor)
            : ReceivedCallback2<ABR_DELIVERY_MODE, ABR_DELIVERY_MODE>(matchPolicy, oldDeliveryMode, newDeliveryMode),m_functor(functor) {}
        void setUpContextImpl(){
            m_functor();
        }

        Functor& m_functor;
        TYPENAME_IMPL(ReceivedHandleDeliveryModeChangeCompleteNotification)
    };

    struct ReceivedHandleFlushCompleteNotification : ReceivedCallback0 {
        ReceivedHandleFlushCompleteNotification(Functor& functor = NullFunctor):m_functor(functor) {}
        void setUpContextImpl(){
            m_functor();
        }

        Functor& m_functor;
        TYPENAME_IMPL(ReceivedHandleFlushCompleteNotification)
    };

    struct ReceivedPreProcessChunk : ReceivedCallback2<ABR_CIRCULAR_BUFFER_ENTRY *const, ABR_PREPROCESS_INFO *> {
        ReceivedPreProcessChunk(ABR_CIRCULAR_BUFFER_ENTRY *const chunk, ABR_PREPROCESS_INFO *preProcessInfo) : ReceivedCallback2<ABR_CIRCULAR_BUFFER_ENTRY *const, ABR_PREPROCESS_INFO *>(chunk, preProcessInfo) {}
        template<typename MatchPolicy>
        ReceivedPreProcessChunk(const MatchPolicy &matchPolicy, ABR_CIRCULAR_BUFFER_ENTRY *const chunk, ABR_PREPROCESS_INFO *preProcessInfo) : ReceivedCallback2<ABR_CIRCULAR_BUFFER_ENTRY *const, ABR_PREPROCESS_INFO *>(matchPolicy, chunk, preProcessInfo) {}
        TYPENAME_IMPL(ReceivedPreProcessChunk)
    };

    struct ReceivedHandleDelayStart : ReceivedCallback1<ABR_CHUNK_INFO> {
        ReceivedHandleDelayStart(ABR_CHUNK_INFO chunkInfo) : ReceivedCallback1<ABR_CHUNK_INFO>(chunkInfo) {}
        template<typename MatchPolicy>
        ReceivedHandleDelayStart(const MatchPolicy &matchPolicy, ABR_CHUNK_INFO chunkInfo) : ReceivedCallback1<ABR_CHUNK_INFO>(matchPolicy, chunkInfo) {}
        TYPENAME_IMPL(ReceivedHandleDelayStart)
    };

    struct ReceivedHandleFlushChunkTokens : ReceivedCallback2<ABR_CHUNK_TOKEN_ENTRY*, const int> {
        ReceivedHandleFlushChunkTokens(ABR_CHUNK_TOKEN_ENTRY* tokens, const int tokenCount) : ReceivedCallback2<ABR_CHUNK_TOKEN_ENTRY*, const int>(tokens, tokenCount) {}
        template<typename MatchPolicy>
        ReceivedHandleFlushChunkTokens(const MatchPolicy &matchPolicy, ABR_CHUNK_TOKEN_ENTRY* tokens, const int tokenCount) : ReceivedCallback2<ABR_CHUNK_TOKEN_ENTRY*, const int>(matchPolicy, tokens, tokenCount) {}
        TYPENAME_IMPL(ReceivedHandleFlushChunkTokens)
    };

    struct ReceivedHandleDemuxDataAvailable : ReceivedCallback3<const ABR_H264_NAL *const,
                                                                const unsigned long,
                                                                const ABR_AUDIO_SPECIFIC_CONFIG *const> {
        ReceivedHandleDemuxDataAvailable(const ABR_H264_NAL *const nals,
                                         const unsigned long nalCount,
                                         const ABR_AUDIO_SPECIFIC_CONFIG *const audioSpecificConfig,
                                         Functor &functor = NullFunctor)
            : ReceivedCallback3<const ABR_H264_NAL *const,
                                const unsigned long,
                                const ABR_AUDIO_SPECIFIC_CONFIG *const>(nals,
                                                                        nalCount,
                                                                        audioSpecificConfig)
            , m_functor(functor) {}

        template<typename MatchPolicy>
        ReceivedHandleDemuxDataAvailable(const MatchPolicy &matchPolicy,
                                         const ABR_H264_NAL *const nals,
                                         const unsigned long nalCount,
                                         const ABR_AUDIO_SPECIFIC_CONFIG *const audioSpecificConfig,
                                         Functor &functor = NullFunctor)
            : ReceivedCallback3<const ABR_H264_NAL *const,
                                const unsigned long,
                                const ABR_AUDIO_SPECIFIC_CONFIG *const>(matchPolicy,
                                                                        nals,
                                                                        nalCount,
                                                                        audioSpecificConfig)
            , m_functor(functor) {}

        void setUpContextImpl() {
            m_functor();
        }

        Functor &m_functor;
        TYPENAME_IMPL(ReceivedHandleDemuxDataAvailable)
    };

    struct ReceivedHandleAudio : ReceivedCallback1<const ABR_PES *const> {
        ReceivedHandleAudio(const ABR_PES *const pes, Functor &functor = NullFunctor)
            : ReceivedCallback1<const ABR_PES *const>(pes)
            , m_functor(functor) {}

        template<typename MatchPolicy>
        ReceivedHandleAudio(const MatchPolicy &matchPolicy,
                            const ABR_PES *const pes,
                            Functor &functor = NullFunctor)
            : ReceivedCallback1<const ABR_PES *const>(matchPolicy, pes)
            , m_functor(functor) {}

        void setUpContextImpl() {
            m_functor();
        }

        Functor &m_functor;
        TYPENAME_IMPL(ReceivedHandleAudio)
    };


    struct ReceivedHandleH264Video : ReceivedCallback3<const ABR_PES *const,
                                                       const ABR_H264_NAL *const,
                                                       const unsigned long> {
        ReceivedHandleH264Video(const ABR_PES *const pes,
                                const ABR_H264_NAL *const nals,
                                const unsigned long nalCount,
                                Functor &functor = NullFunctor)
            : ReceivedCallback3<const ABR_PES *const,
                                const ABR_H264_NAL *const,
                                const unsigned long>(pes, nals, nalCount)
            , m_functor(functor) {};

        template<typename MatchPolicy>
        ReceivedHandleH264Video(const MatchPolicy &matchPolicy,
                                const ABR_PES *const pes,
                                const ABR_H264_NAL *const nals,
                                const unsigned long nalCount,
                                Functor &functor = NullFunctor)
            : ReceivedCallback3<const ABR_PES *const,
                                const ABR_H264_NAL *const,
                                const unsigned long>(matchPolicy, pes, nals, nalCount)
            , m_functor(functor) {}

        void setUpContextImpl() {
            m_functor();
        }

        Functor &m_functor;
        TYPENAME_IMPL(ReceivedHandleH264Video)
    };

    struct ReceivedHandleTick : ReceivedCallback1<const ABR_PTS_90_KHZ> {
        ReceivedHandleTick(const ABR_PTS_90_KHZ tick, Functor &functor = NullFunctor)
            : ReceivedCallback1<const ABR_PTS_90_KHZ>(tick)
            , m_functor(functor) {}

        template<typename MatchPolicy>
        ReceivedHandleTick(const MatchPolicy &matchPolicy,
                           const ABR_PTS_90_KHZ tick,
                           Functor &functor = NullFunctor)
            : ReceivedCallback1<const ABR_PTS_90_KHZ>(matchPolicy, tick)
            , m_functor(functor) {}

        void setUpContextImpl() {
            m_functor();
        }

        Functor &m_functor;
        TYPENAME_IMPL(ReceivedHandleTick)
    };

    struct ExpectedCallback {
        ExpectedCallback(abr::porting::shared_ptr<ReceivedCallback> callback, const int minimumCallbacks, const int maximumCallbacks) :
            m_callback(callback),
            m_minimumCallbacks(minimumCallbacks),
            m_maximumCallbacks(maximumCallbacks),
            m_callbacksReceived(0) {
        }

        abr::porting::shared_ptr<ReceivedCallback> getCallback() {
            return m_callback;
        }
        
        void incrementCallbackCount() {
            ++m_callbacksReceived;
        }
        
        bool callbackCountExceeded() const {
            return m_callbacksReceived > m_maximumCallbacks && m_maximumCallbacks != -1;
        }

        bool callbackCountSatisfied() const {
            return m_callbacksReceived >= m_minimumCallbacks;
        }

        bool callbackDoneWith() const {
            return m_callbacksReceived == m_maximumCallbacks && m_maximumCallbacks != -1;
        }

        int getMaximumCallbacks() const {
            return m_maximumCallbacks;
        }

        int getCallbacksReceived() const {
            return m_callbacksReceived;
        }
    private:
        abr::porting::shared_ptr<ReceivedCallback> m_callback;
        const int m_minimumCallbacks;
        const int m_maximumCallbacks;

        int m_callbacksReceived;
    };

    abr::porting::list<abr::porting::shared_ptr<ExpectedCallback> > m_callbacksExpected;
    abr::porting::vector<abr::porting::shared_ptr<ReceivedCallback> > m_receivedCallbacks;

private:
    abr::porting::mutex m;
    abr::porting::condition c;
    Primitive<int> m_expectationCount;
    Primitive<int> m_callbackDiscardCount;

public:
    template<typename HowMany>
    void addExpectation(abr::porting::shared_ptr<ReceivedCallback> callback) {
        abr::porting::mutex::scoped_lock l(m);
        m_callbacksExpected.push_back(abr::porting::shared_ptr<ExpectedCallback>(new ExpectedCallback(callback, HowMany::MIN, HowMany::MAX)));
        ++m_expectationCount;
        LOG_MESSAGE("Scheduling expectation " + abr::porting::lexical_cast<abr::porting::string>(m_expectationCount) + ": " + toPortingString(TypeName(*callback)));
    }

    void callbackReceived(abr::porting::shared_ptr<ReceivedCallback> callback) {
        abr::porting::mutex::scoped_lock l(m);
        bool pauseForOtherThreads = false;
        m_receivedCallbacks.push_back(callback);

        SCOPED_TRACE(testing::Message() << "callbackReceived = " << TypeName(*callback));

        // Ignore handle statistics callbacks.
        if (TypeName(*callback) != TypeName<ReceivedHandleStatistics>()) {

            bool tryNext = true;
            while (tryNext) {
                tryNext = false;
                if (m_callbacksExpected.empty()) {
                    ADD_FAILURE() << "Received unexpected callback " << TypeName(*callback);
                    LOG_MESSAGE( "Actual call list" );
                    printCallList();
                } else if (TypeName(*m_callbacksExpected.front()->getCallback()) == TypeName(*callback)) {
                    bool popped = false;
                    if (!m_callbacksExpected.front()->getCallback()->checkParameterConstraints(*callback)) {
                        if (m_callbacksExpected.front()->callbackCountSatisfied()) {
                            LOG_WARNING("Received expected callback but parameter values differ.  Callback count has been satisfied, so moving on.  "
                                "Finished with callback " + 
                                abr::porting::lexical_cast<abr::porting::string>(m_callbackDiscardCount + 1) + ": " +
                                toPortingString(TypeName(*m_callbacksExpected.front()->getCallback())) +
                                ", called " +
                                porting::lexical_cast<porting::string>(m_callbacksExpected.front()->getCallbacksReceived()) +
                                " times.");
                            tryNext = true;
                        } else {
                            ADD_FAILURE() << "Parameter check for callback " << m_callbackDiscardCount + 1 << ": " << TypeName(*callback) << " failed.";
                            printCallList();
                        }
                        m_callbacksExpected.pop_front();
                        ++m_callbackDiscardCount;
                        popped = true;
                    } else {
                        m_callbacksExpected.front()->incrementCallbackCount();
                    }
                    if (m_callbacksExpected.size()>0){
                        if (m_callbacksExpected.front()->callbackCountExceeded()) {
                            ADD_FAILURE() << "Exceeded callback count for callback " << m_callbackDiscardCount + 1 << ": " << TypeName(*callback) <<
                                ", expected maximum call count of " << toString(m_callbacksExpected.front()->getMaximumCallbacks()) <<
                                ".";
                            m_callbacksExpected.pop_front();
                            ++m_callbackDiscardCount;
                            popped = true;
                        }

                        // Remove the callback if we think we've had enough of them, otherwise if the next callback
                        // is of the same type it could cause a failure.
                        LOG_MESSAGE("Received expected callback: " + toPortingString(TypeName(*m_callbacksExpected.front()->getCallback())));
                        if (!popped && m_callbacksExpected.front()->callbackDoneWith()) {
                            m_callbacksExpected.pop_front();
                            ++m_callbackDiscardCount;
                        }
                    }
                    // Expected callback.
                    c.notify_one();
                    pauseForOtherThreads = true;
                } else {
                    if (m_callbacksExpected.front()->callbackCountSatisfied()) {
                        LOG_MESSAGE(
                            "Finished with callback " +
                            abr::porting::lexical_cast<abr::porting::string>(m_callbackDiscardCount + 1) +
                            ": " +
                            toPortingString(TypeName(*m_callbacksExpected.front()->getCallback())) +
                            ", called " +
                            porting::lexical_cast<porting::string>(m_callbacksExpected.front()->getCallbacksReceived()) +
                            " times.");
                        m_callbacksExpected.pop_front();
                        ++m_callbackDiscardCount;
                        tryNext = true;
                        // Expected callback is satisfied
                        c.notify_one();
                        pauseForOtherThreads = true;
                    } else {
                        // Wrong callback type.
                        ADD_FAILURE() << "On callback " << m_callbackDiscardCount + 1
                            << " received " << TypeName(*callback)
                            << ", expected " << TypeName(*m_callbacksExpected.front()->getCallback());
                        printCallList();
                    }
                }
            }
        }
        // give other test threads a chance to wake up and see the expected callback arrived
        if(pauseForOtherThreads) {
            l.unlock();
            porting::sleep(5);
        }
    }

    int awaitExpectations(unsigned int timetoSleep=5000) {
        porting::mutex::scoped_lock l(m);
        bool callbacksSatisfied;
        do {
            callbacksSatisfied = true;
            porting::shared_ptr<ExpectedCallback> exp_call;
            for (
                porting::list<porting::shared_ptr<ExpectedCallback> > ::const_iterator i = m_callbacksExpected.begin();
                callbacksSatisfied && (i != m_callbacksExpected.end()); ++i) {
                callbacksSatisfied = (*i)->callbackCountSatisfied();
                exp_call = *i;
            }

            if (!callbacksSatisfied) {
                struct predicate : public porting::ConditionPredicate::Predicate {
                    porting::shared_ptr<ExpectedCallback> self;
                    predicate(porting::shared_ptr<ExpectedCallback> _self) : self(_self) {}
                    bool operator ()() {
                        const bool stop_waiting = self.get() == NULL || self->callbackCountSatisfied();
                        if (!stop_waiting) {
                            const porting::string name = toPortingString( TypeName(*self->getCallback()));
                            LOG_MESSAGE("Waiting for callback: " + name);
                        }
                        return stop_waiting;
                    }
                };

                predicate p(exp_call);
                if (!c.timed_wait(l, porting::milliseconds(timetoSleep), porting::ConditionPredicate(p))){
                    const porting::string name = toPortingString( TypeName(*exp_call->getCallback()));
                    LOG_MESSAGE("Expected callback didn't arrive : " + name);
                    return 1;
                }
            }
        } while (!callbacksSatisfied);
        return 0;
    }

    template<typename T>
    porting::vector<const T*> getCallbackRecordsWithoutLock() {
        // doesn't hold lock, only call from functions already holding lock
        porting::vector<const T*> callbackRecords;

        for (
            abr::porting::vector<abr::porting::shared_ptr<ReceivedCallback> > ::const_iterator i = m_receivedCallbacks.begin();
            i != m_receivedCallbacks.end(); ++i) {
            if (TypeName<T>() == TypeName(*i->get())) {
                callbackRecords.push_back(static_cast<const T*>(i->get()));
            }
        }

        return callbackRecords;
    }

    template<typename T>
    porting::vector<const T*> getCallbackRecordsWithLock() {
        abr::porting::mutex::scoped_lock l(m);
        return getCallbackRecordsWithoutLock<T>();
    }

    void printCallList() {
        // doesn't hold lock, only call from functions already holding lock
        LOG_MESSAGE( porting::lexical_cast<porting::string>(m_receivedCallbacks.size()) + " callbacks received:" );

        static const bool suppressRepeats = true; // flag to enable hiding repeated callbacks to help debug callback problems
        std::string prevCallbackName;
        int repeatCount = 0;
        abr::porting::shared_ptr<ReceivedCallback> prevCallback;
        int count = 0;
        for (
            abr::porting::vector<abr::porting::shared_ptr<ReceivedCallback> > ::const_iterator i = m_receivedCallbacks.begin();
            i != m_receivedCallbacks.end(); ++i) {
                ++count;
                std::string callbackName = TypeName(*i->get());
//                callbackName = callbackName.substr(53);
                if(suppressRepeats && callbackName == prevCallbackName) {
                    ++repeatCount;
                } else {
                    if(repeatCount > 0) {
                        if(repeatCount == 1) {
                            LOG_MESSAGE( porting::lexical_cast<porting::string>(count) + ": " + prevCallbackName.c_str() );
                            prevCallback->printCallbackParams();
                        } else {
                            LOG_MESSAGE( "Repeat["+ porting::lexical_cast<porting::string>(repeatCount) +"]: " + prevCallbackName.c_str() );
                        }
                    }

                    LOG_MESSAGE( porting::lexical_cast<porting::string>(count) + ": " + callbackName.c_str() );
                    (*i)->printCallbackParams();

                    prevCallbackName = callbackName;
                    prevCallback = *i;
                    repeatCount = 0;
                }
        }
    }

    //
    // From ConsumerStatusCallback
    //
    virtual void handleStatusNotification(const ABR_STATUS status) {
        callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedHandleStatusNotification(status)));
    }

    virtual void handleStatistics(ABR_FEEDBACK_DETAIL &feedback) {
        callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedHandleStatistics(feedback)));
    }

    virtual int checkUrlProximity(const char *url, int *localThreshold) {
        callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedCheckUrlProximity(url, localThreshold)));
        return 0;
    }
    
    virtual ABR_HANDLE_PROXIMITY_CHANGE_RETURNS handleProximityChange(const int oldProximity, const int newProximity) {
        callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedHandleProximityChange(oldProximity, newProximity)));
        return ABR_HANDLE_PROXIMITY_CHANGE_CONTINUE_PLAYBACK;
    }

    virtual void selectionStateChangeNotification(SelectionState oldState, SelectionState newState) {
        callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedSelectionStateChange(oldState, newState)));
    }

    //
    // From DelivererCallback
    //
    virtual void handleStartOfData() {
        callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedHandleStartOfData()));
    }

    virtual void handleStartOfChunk(const ABR_CHUNK_INFO * chunkInfo) {
        callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedHandleStartOfChunk(chunkInfo)));
    }

    virtual void handleData(const unsigned char *const ts, const unsigned long tsLength, const unsigned int streamFlags) {
        callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedHandleData(ts, tsLength)));
    }

    virtual void renderData(const ABR_RENDER_TYPE renderType) {
        callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedRenderData(renderType)));
    }

    virtual void handleEndOfChunk() {
        callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedHandleEndOfChunk()));
    }

    virtual void handleEndOfData() {
        callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedHandleEndOfData()));
    }

    virtual void handleStreamingReady(const ABR_CHUNK_INFO &chunkInfo, const bool followingFlush, const bool followingEcmPsiChange) {
        callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedHandleStreamingReady(chunkInfo, followingFlush, followingEcmPsiChange)));
    }

    virtual void handleInitialContentUnavailable() {
        callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedHandleInitialContentUnavailable()));
    }

    virtual void handleDeliveryModeChangeCompleteNotification(const ABR_DELIVERY_MODE oldDeliveryMode, const ABR_DELIVERY_MODE newDeliveryMode) {
        callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedHandleDeliveryModeChangeCompleteNotification(oldDeliveryMode, newDeliveryMode)));
    }

    virtual void handleFlushCompleteNotification() {
        callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedHandleFlushCompleteNotification()));
    }

    virtual int preProcessChunk(ABR_CIRCULAR_BUFFER_ENTRY *const chunk, ABR_PREPROCESS_INFO *preProcessInfo) {
        callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedPreProcessChunk(chunk, preProcessInfo)));
        return PREPROCESSING_NOT_DONE;
    }

    virtual bool handleDelayStart(const ABR_CHUNK_INFO &chunkInfo) { 
        callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedHandleDelayStart(chunkInfo)));
        return true;
    }

    virtual void handleFlushChunkTokens(ABR_CHUNK_TOKEN_ENTRY *tokens, const int tokenCount)  { 
        callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedHandleFlushChunkTokens(tokens, tokenCount)));
    }
    //
    // From DemuxDelivererCallback
    //
    virtual void handleAudio(const ABR_PES *const pes, const unsigned int streamFlags) {
        callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedHandleAudio(pes)));
    }

    virtual void handleAllPes(const ABR_PES *const pes, const unsigned int streamFlags) {
        callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedHandleAllPes(pes)));
    }
    
    virtual void handleDemuxDataAvailable(const ABR_H264_NAL *const nals,
                                          const unsigned long nalCount,
                                          const ABR_AUDIO_SPECIFIC_CONFIG *const audioSpecificConfig) {
        callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(
                             new ReceivedHandleDemuxDataAvailable(nals, nalCount, audioSpecificConfig)));
    }

    virtual void handleH264Video(const ABR_PES *const pes,
                                 const ABR_H264_NAL *const nals,
                                 const unsigned long nalCount) {
        callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(
                             new ReceivedHandleH264Video(pes, nals, nalCount)));
    }

    virtual void handleTick(const ABR_PTS_90_KHZ tick) {
        callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedHandleTick(tick)));
    }

};

} // namespace paced

} // namespace deliverer

// define typename functions for failure logging

DEFINE_TYPE_NAME(ABR_PES)
DEFINE_TYPE_NAME(ABR_CHUNK_INFO)
DEFINE_TYPE_NAME(ABR_DOWNLOAD_PROGRESS)
DEFINE_TYPE_NAME(ABR_SEGMENT_INFO)
DEFINE_TYPE_NAME(ABR_PREPROCESS_INFO)
DEFINE_TYPE_NAME(ABR_CIRCULAR_BUFFER_ENTRY)
DEFINE_TYPE_NAME(ABR_DELIVERY_MODE)
DEFINE_TYPE_NAME(ABR_STATUS)
DEFINE_TYPE_NAME(ABR_FEEDBACK_DETAIL)
DEFINE_TYPE_NAME(ABR_CHUNK_TOKEN_ENTRY)
DEFINE_TYPE_NAME(SelectionState)

DEFINE_TO_STANDARD_STRING(ABR_STATUS)
DEFINE_TO_STANDARD_STRING(ABR_DELIVERY_MODE)

template<>
inline std::string toString<ABR_RENDER_TYPE>(const ABR_RENDER_TYPE &v) {
    switch(v)
    {
    case ABR_RENDER_TYPE_STEP:
        return "ABR_RENDER_TYPE_STEP";
        break;
    case ABR_RENDER_TYPE_PLAY:
        return "ABR_RENDER_TYPE_PLAY";
        break;
    case ABR_RENDER_TYPE_STOP:
        return "ABR_RENDER_TYPE_STOP";
        break;
    default:
        return "ABR_RENDER_TYPE(unknown)";
        break;
    }
}

} // namespace abr

#endif

