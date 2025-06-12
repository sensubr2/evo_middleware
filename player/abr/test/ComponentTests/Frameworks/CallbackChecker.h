/*
 * Copyright (c) 2013: Cisco Systems Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in Cisco Systems Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with Cisco Systems Limited. Use of this material without an express
 * licence from Cisco Systems Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */
#ifndef CALLBACKCHECKER_H
#define CALLBACKCHECKER_H

#include "AbrCommon.h"
#include "ConsumerCallback.h"
#include "Primitive.h"
#include "CallbackProxy.h"

#include "gtest/gtest.h"

#include <iostream>
#include <sstream>
#include <string>
#include <typeinfo>

// helper for logging stl strings to non-stl logging functions
#ifdef ABR_NO_STL
#define LOG_STL_MESSAGE(x) LOG_MESSAGE(abr::porting::string((std::string() + x).c_str()))
#else
#define LOG_STL_MESSAGE(x) LOG_MESSAGE(x)
#endif

namespace abr {


struct ExactlyOne { enum { MIN = 1, MAX = 1, SWAP = 0 }; };
struct ExactlyOne_Swappable { enum { MIN = 1, MAX = 1, SWAP = 1 }; };
struct UptoOne { enum { MIN = 0, MAX = 1, SWAP = 0 }; };
struct AnyAmount { enum { MIN = 0, MAX = -1, SWAP = 0 }; };
struct AtLeastOne { enum { MIN = 1, MAX = -1, SWAP = 0 }; };
template<int Min, int Max>
struct Range{ enum { MIN = Min, MAX = Max, SWAP = 0 }; };
struct None { enum { MIN = -1, MAX = 0, SWAP = 0 }; };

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
};

struct CheckEqual {
    template<typename T>
    bool operator()(const T &expected, const T &actual) {
        return (expected == actual);
    }
};

struct CheckNotEqual {
    template<typename T>
    bool operator()(const T &expected, const T &actual) {
        return !(expected == actual);
    }
};

struct CheckNonZero {
    template<typename T>
    bool operator()(const T &expected, const T &actual) {
        return (actual != 0);
    }
};

template<typename T1, typename Policy>
struct Param1Check : virtual MatchCallback1Param<T1> {
    ::testing::AssertionResult operator()(bool * result, const T1 expected1, const T1 actual1) {
        *result = true;
        if (Policy()(expected1, actual1))
            return ::testing::AssertionSuccess()
                << "Policy " << toString(Policy())
                << " check SUCCESS"
                << " : expected " << TypeName(expected1) << " " << toString(expected1)
                << " : received " << TypeName(actual1) << " " << toString(actual1);
        else {
            *result = false;
            return ::testing::AssertionFailure()
                << "Policy " << toString(Policy())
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
                << "PolicyP1 " << toString(PolicyP1())
                << " check FAILURE"
                << " : expected " << TypeName(expected1) << " " << toString(expected1)
                << " : received " << TypeName(actual1) << " " << toString(actual1);
        else if (!PolicyP2()(expected2, actual2))
            return ::testing::AssertionFailure()
                << "PolicyP2 " << toString(PolicyP2())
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
                << "PolicyP1 " << toString(PolicyP1())
                << " check FAILURE"
                << " : expected " << TypeName(expected1) << " " << toString(expected1)
                << " : received " << TypeName(actual1) << " " << toString(actual1);
        else if (!PolicyP2()(expected2, actual2))
            return ::testing::AssertionFailure()
                << "PolicyP2 " << toString(PolicyP2())
                << " check FAILURE"
                << " : expected " << TypeName(expected2) << " " << toString(expected2)
                << " : received " << TypeName(actual2) << " " << toString(actual2);
        else if (!PolicyP3()(expected3, actual3))
            return ::testing::AssertionFailure()
                << "PolicyP3 " << toString(PolicyP3())
                << " check FAILURE"
                << " : expected " << TypeName(expected3) << " " << toString(expected3)
                << " : received " << TypeName(actual3) << " " << toString(actual3);
        else {
            *result = true;
            return ::testing::AssertionSuccess() << "Policy check success";
        }
    }
};

template<typename T1, typename T2, typename T3, typename T4, typename PolicyP1, typename PolicyP2, typename PolicyP3, typename PolicyP4>
struct Param4Check : virtual MatchCallback4Params<T1, T2, T3, T4> {
    ::testing::AssertionResult operator()(bool * result, const T1 expected1, const T1 actual1, const T2 expected2, const T2 actual2, const T3 expected3, const T3 actual3, const T4 expected4, const T4 actual4) {
        *result = false;
        if (!PolicyP1()(expected1, actual1))
            return ::testing::AssertionFailure()
                << "PolicyP1 " << toString(PolicyP1())
                << " check FAILURE"
                << " : expected " << TypeName(expected1) << " " << toString(expected1)
                << " : received " << TypeName(actual1) << " " << toString(actual1);
        else if (!PolicyP2()(expected2, actual2))
            return ::testing::AssertionFailure()
                << "PolicyP2 " << toString(PolicyP2())
                << " check FAILURE"
                << " : expected " << TypeName(expected2) << " " << toString(expected2)
                << " : received " << TypeName(actual2) << " " << toString(actual2);
        else if (!PolicyP3()(expected3, actual3))
            return ::testing::AssertionFailure()
                << "PolicyP3 " << toString(PolicyP3())
                << " check FAILURE"
                << " : expected " << TypeName(expected3) << " " << toString(expected3)
                << " : received " << TypeName(actual3) << " " << toString(actual3);
        else if (!PolicyP4()(expected4, actual4))
            return ::testing::AssertionFailure()
                << "PolicyP4 " << toString(PolicyP4())
                << " check FAILURE"
                << " : expected " << TypeName(expected4) << " " << toString(expected4)
                << " : received " << TypeName(actual4) << " " << toString(actual4);
        else {
            *result = true;
            return ::testing::AssertionSuccess() << "Policy check success";
        }
    }
};

template<typename T1, typename T2, typename T3, typename T4, typename T5, typename PolicyP1, typename PolicyP2, typename PolicyP3, typename PolicyP4, typename PolicyP5>
struct Param5Check : virtual MatchCallback5Params<T1, T2, T3, T4, T5> {
    ::testing::AssertionResult operator()(bool * result, const T1 expected1, const T1 actual1, const T2 expected2, const T2 actual2, const T3 expected3, const T3 actual3, const T4 expected4, const T4 actual4, const T5 expected5, const T5 actual5) {
        *result = false;
        if (!PolicyP1()(expected1, actual1))
            return ::testing::AssertionFailure()
                << "PolicyP1 " << toString(PolicyP1())
                << " check FAILURE"
                << " : expected " << TypeName(expected1) << " " << toString(expected1)
                << " : received " << TypeName(actual1) << " " << toString(actual1);
        else if (!PolicyP2()(expected2, actual2))
            return ::testing::AssertionFailure()
                << "PolicyP2 " << toString(PolicyP2())
                << " check FAILURE"
                << " : expected " << TypeName(expected2) << " " << toString(expected2)
                << " : received " << TypeName(actual2) << " " << toString(actual2);
        else if (!PolicyP3()(expected3, actual3))
            return ::testing::AssertionFailure()
                << "PolicyP3 " << toString(PolicyP3())
                << " check FAILURE"
                << " : expected " << TypeName(expected3) << " " << toString(expected3)
                << " : received " << TypeName(actual3) << " " << toString(actual3);
        else if (!PolicyP4()(expected4, actual4))
            return ::testing::AssertionFailure()
                << "PolicyP4 " << toString(PolicyP4())
                << " check FAILURE"
                << " : expected " << TypeName(expected4) << " " << toString(expected4)
                << " : received " << TypeName(actual4) << " " << toString(actual4);
        else if (!PolicyP5()(expected5, actual5))
            return ::testing::AssertionFailure()
                << "PolicyP5 " << toString(PolicyP5())
                << " check FAILURE"
                << " : expected " << TypeName(expected5) << " " << toString(expected5)
                << " : received " << TypeName(actual5) << " " << toString(actual5);
        else {
            *result = true;
            return ::testing::AssertionSuccess() << "Policy check success";
        }
    }
};


struct Functor
{
    virtual void operator()()=0;
    virtual ~Functor(){}
};

static struct _NullFunctor_: public Functor
{
    virtual inline void operator()(){}
}NullFunctor;

template<typename T>
std::string toString(const T &v) {
    std::string s(typeid(v).name());
    return s;
}

template<typename T>
std::string TypeName(const T &v) {
    std::string s(typeid(v).name());
    return s;
}


template<typename T>
std::string toStandardString(const T &v) {
    std::stringstream s;
    s << v;
    return s.str();
}

template<>
std::string toString<int>(const int &v);

template<>
std::string toString<unsigned long>(const unsigned long &v);

template<>
std::string toString<ABR_STATUS>(const ABR_STATUS &v);

template<>
std::string toString<ABR_DELIVERY_MODE>(const ABR_DELIVERY_MODE &v);

template<>
std::string toString<ABR_RENDER_TYPE>(const ABR_RENDER_TYPE &v);

struct CallbackChecker {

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
    private:
        void setUpContextImpl(){}
        virtual bool checkParameterConstraintsImpl(const ReceivedCallback &actual) = 0;
        virtual void printCallbackParamsImpl() = 0;
    };

    struct ReceivedCallback0 : ReceivedCallback {
        bool checkParameterConstraintsImpl(const ReceivedCallback &actual) {
            return true;
        }
        void printCallbackParamsImpl() {}
    };

    template<typename T1>
    struct ReceivedCallback1 : public ReceivedCallback {
        ReceivedCallback1(T1 t1) : m_param1(t1) {}
        template<typename MatchPolicy>
        ReceivedCallback1(const MatchPolicy &matchPolicy, T1 t1) : m_matchPolicy(new MatchPolicy(matchPolicy)), m_param1(t1) {}
        bool checkParameterConstraintsImpl(const ReceivedCallback &actual) {
            bool result;
            SCOPED_TRACE("ReceivedCallback1");
            EXPECT_TRUE((*m_matchPolicy)(&result, m_param1, static_cast<const ReceivedCallback1<T1> *>(&actual)->m_param1));
            return result;
        }
        void printCallbackParamsImpl() {
            LOG_STL_MESSAGE( toString(m_param1) );
        }
        abr::porting::shared_ptr<MatchCallback1Param<T1> > m_matchPolicy;
        T1 m_param1;
    };

    template<typename T1, typename T2>
    struct ReceivedCallback2 : public ReceivedCallback {
        ReceivedCallback2(T1 t1, T2 t2) : m_param1(t1), m_param2(t2) {}
        template<typename MatchPolicy>
        ReceivedCallback2(const MatchPolicy &matchPolicy, T1 t1, T2 t2) : m_matchPolicy(new MatchPolicy(matchPolicy)), m_param1(t1), m_param2(t2) {}
        bool checkParameterConstraintsImpl(const ReceivedCallback &actual) {
            bool result;
            SCOPED_TRACE("ReceivedCallback2");
            EXPECT_TRUE((*m_matchPolicy)(
                    &result,
                    m_param1, static_cast<const ReceivedCallback2<T1, T2> *>(&actual)->m_param1,
                    m_param2, static_cast<const ReceivedCallback2<T1, T2> *>(&actual)->m_param2));
            return result;

        }
        void printCallbackParamsImpl() {
            LOG_STL_MESSAGE( toString(m_param1) + ", " + toString(m_param2) );
        }
        abr::porting::shared_ptr<MatchCallback2Params<T1, T2> > m_matchPolicy;
        T1 m_param1;
        T2 m_param2;
    };


    template<typename T1, typename T2, typename T3>
    struct ReceivedCallback3 : public ReceivedCallback {
        ReceivedCallback3(T1 t1, T2 t2, T3 t3) : m_param1(t1), m_param2(t2), m_param3(t3) {}
        template<typename MatchPolicy>
        ReceivedCallback3(const MatchPolicy &matchPolicy, T1 t1, T2 t2, T3 t3) : m_matchPolicy(new MatchPolicy(matchPolicy)), m_param1(t1), m_param2(t2), m_param3(t3) {}
        bool checkParameterConstraintsImpl(const ReceivedCallback &actual) {
            bool result;
            SCOPED_TRACE("ReceivedCallback3");
            EXPECT_TRUE((*m_matchPolicy)(
                    &result,
                    m_param1, static_cast<const ReceivedCallback3<T1, T2, T3> *>(&actual)->m_param1,
                    m_param2, static_cast<const ReceivedCallback3<T1, T2, T3> *>(&actual)->m_param2,
                    m_param3, static_cast<const ReceivedCallback3<T1, T2, T3> *>(&actual)->m_param3));
            return result;
        }
        void printCallbackParamsImpl() {
            LOG_STL_MESSAGE( toString(m_param1) + ", " + toString(m_param2) + ", " + toString(m_param3) );
        }
        abr::porting::shared_ptr<MatchCallback3Params<T1, T2, T3> > m_matchPolicy;
        T1 m_param1;
        T2 m_param2;
        T3 m_param3;
    };

    template<typename T1, typename T2, typename T3, typename T4>
    struct ReceivedCallback4 : public ReceivedCallback {
        ReceivedCallback4(T1 t1, T2 t2, T3 t3, T4 t4) : m_param1(t1), m_param2(t2), m_param3(t3), m_param4(t4) {}
        template<typename MatchPolicy>
        ReceivedCallback4(const MatchPolicy &matchPolicy, T1 t1, T2 t2, T3 t3, T4 t4) : m_matchPolicy(new MatchPolicy(matchPolicy)), m_param1(t1), m_param2(t2), m_param3(t3), m_param4(t4) {}
        bool checkParameterConstraintsImpl(const ReceivedCallback &actual) {
            bool result;
            SCOPED_TRACE("ReceivedCallback4");
            EXPECT_TRUE((*m_matchPolicy)(
                    &result,
                    m_param1, static_cast<const ReceivedCallback4<T1, T2, T3, T4> *>(&actual)->m_param1,
                    m_param2, static_cast<const ReceivedCallback4<T1, T2, T3, T4> *>(&actual)->m_param2,
                    m_param3, static_cast<const ReceivedCallback4<T1, T2, T3, T4> *>(&actual)->m_param3,
                    m_param4, static_cast<const ReceivedCallback4<T1, T2, T3, T4> *>(&actual)->m_param4));
            return result;
        }
        void printCallbackParamsImpl() {
            LOG_STL_MESSAGE( toString(m_param1) + ", " + toString(m_param2) + ", " + toString(m_param3) + ", " + toString(m_param4) );
        }
        abr::porting::shared_ptr<MatchCallback4Params<T1, T2, T3, T4> > m_matchPolicy;
        T1 m_param1;
        T2 m_param2;
        T3 m_param3;
        T4 m_param4;
    };

    template<typename T1, typename T2, typename T3, typename T4, typename T5>
    struct ReceivedCallback5 : public ReceivedCallback {
        ReceivedCallback5(T1 t1, T2 t2, T3 t3, T4 t4, T5 t5) : m_param1(t1), m_param2(t2), m_param3(t3), m_param4(t4), m_param5(t5) {}
        template<typename MatchPolicy>
        ReceivedCallback5(const MatchPolicy &matchPolicy, T1 t1, T2 t2, T3 t3, T4 t4, T5 t5) : m_matchPolicy(new MatchPolicy(matchPolicy)), m_param1(t1), m_param2(t2), m_param3(t3), m_param4(t4), m_param5(t5) {}
        bool checkParameterConstraintsImpl(const ReceivedCallback &actual) {
            bool result;
            SCOPED_TRACE("ReceivedCallback5");
            EXPECT_TRUE((*m_matchPolicy)(
                    &result,
                    m_param1, static_cast<const ReceivedCallback5<T1, T2, T3, T4, T5> *>(&actual)->m_param1,
                    m_param2, static_cast<const ReceivedCallback5<T1, T2, T3, T4, T5> *>(&actual)->m_param2,
                    m_param3, static_cast<const ReceivedCallback5<T1, T2, T3, T4, T5> *>(&actual)->m_param3,
                    m_param4, static_cast<const ReceivedCallback5<T1, T2, T3, T4, T5> *>(&actual)->m_param4,
                    m_param5, static_cast<const ReceivedCallback5<T1, T2, T3, T4, T5> *>(&actual)->m_param5));
            return result;
        }
        void printCallbackParamsImpl() {
            LOG_STL_MESSAGE( toString(m_param1) + ", " + toString(m_param2) + ", " + toString(m_param3) + ", " + toString(m_param4) + ", " + toString(m_param5) );
        }
        abr::porting::shared_ptr<MatchCallback5Params<T1, T2, T3, T4, T5> > m_matchPolicy;
        T1 m_param1;
        T2 m_param2;
        T3 m_param3;
        T4 m_param4;
        T5 m_param5;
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
    };

    struct ReceivedHandleStatistics : ReceivedCallback1<const ABR_FEEDBACK_DETAIL *const> {
        ReceivedHandleStatistics(const ABR_FEEDBACK_DETAIL *const feedbackDetail) : ReceivedCallback1<const ABR_FEEDBACK_DETAIL *const>(feedbackDetail) {}
        template<typename MatchPolicy>
        ReceivedHandleStatistics(const MatchPolicy &matchPolicy, const ABR_FEEDBACK_DETAIL *const feedbackDetail) : ReceivedCallback1<const ABR_FEEDBACK_DETAIL *const>(matchPolicy, feedbackDetail) {}
    };

    struct ReceivedCheckUrlProximity : ReceivedCallback2<const char *, int *> {
        ReceivedCheckUrlProximity(const char *url, int *localThreshold) : ReceivedCallback2<const char *, int *>(url, localThreshold) {}
        template<typename MatchPolicy>
        ReceivedCheckUrlProximity(const MatchPolicy &matchPolicy, const char *url, int *localThreshold) : ReceivedCallback2<const char *, int *>(matchPolicy, url, localThreshold) {}
    };

    struct ReceivedHandleProximityChange : ReceivedCallback2<int, int> {
        ReceivedHandleProximityChange(int oldProximity, int newProximity) : ReceivedCallback2<int, int>(oldProximity, newProximity) {}
        template<typename MatchPolicy>
        ReceivedHandleProximityChange(const MatchPolicy &matchPolicy, int oldProximity, int newProximity) : ReceivedCallback2<int, int>(matchPolicy, oldProximity, newProximity) {}
    };

    struct ReceivedHandleStartOfData : ReceivedCallback0 {

    };

    struct ReceivedHandleStartOfAssetDownload : ReceivedCallback1<const ABR_ASSET_INFO*> {
        ReceivedHandleStartOfAssetDownload(const ABR_ASSET_INFO * assetInfo, Functor& functor = NullFunctor)
            : ReceivedCallback1<const ABR_ASSET_INFO *>(assetInfo),m_functor(functor) {}

        template<typename MatchPolicy>
        ReceivedHandleStartOfAssetDownload(const MatchPolicy &matchPolicy, const ABR_ASSET_INFO * assetInfo, Functor& functor = NullFunctor)
            : ReceivedCallback1<const ABR_ASSET_INFO *>(matchPolicy, assetInfo),m_functor(functor) {}

        void setUpContextImpl(){
            m_functor();
        }
        Functor& m_functor;
    };

    struct ReceivedHandleEndOfAssetDownload : ReceivedCallback0 {

    };


    struct ReceivedHandleStartOfChunk : ReceivedCallback1<ABR_CHUNK_INFO> {
        ReceivedHandleStartOfChunk(ABR_CHUNK_INFO chunkInfo, Functor& functor = NullFunctor)
            : ReceivedCallback1<ABR_CHUNK_INFO>(chunkInfo),m_functor(functor) {}

        template<typename MatchPolicy>
        ReceivedHandleStartOfChunk(const MatchPolicy &matchPolicy, ABR_CHUNK_INFO chunkInfo, Functor& functor = NullFunctor)
            : ReceivedCallback1<ABR_CHUNK_INFO>(matchPolicy, chunkInfo),m_functor(functor) {}

        void setUpContextImpl(){
            m_functor();
        }
        Functor& m_functor;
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

    };

    struct ReceivedRenderData : ReceivedCallback1<const ABR_RENDER_TYPE> {
        ReceivedRenderData(const ABR_RENDER_TYPE renderData) : ReceivedCallback1<const ABR_RENDER_TYPE>(renderData) {}
        template<typename MatchPolicy>
        ReceivedRenderData(const MatchPolicy &matchPolicy, const ABR_RENDER_TYPE renderData) : ReceivedCallback1<const ABR_RENDER_TYPE>(matchPolicy, renderData) {}
    };

    struct ReceivedHandleEndOfChunk : ReceivedCallback0 {
        ReceivedHandleEndOfChunk(Functor& functor = NullFunctor)
            : m_functor(functor){}
        void setUpContextImpl(){
            m_functor();
        }

        Functor& m_functor;
    };

    struct ReceivedHandleEndOfContent : ReceivedCallback0 {
        ReceivedHandleEndOfContent(Functor& functor = NullFunctor)
            : m_functor(functor){}
        void setUpContextImpl(){
            m_functor();
        }

        Functor& m_functor;
    };

    struct ReceivedHandleStreamingReady : ReceivedCallback3<const ABR_CHUNK_INFO * const, const int, const int> {

        ReceivedHandleStreamingReady(const ABR_CHUNK_INFO * const chunkInfo, const int followingFlush, const int followingEcmPsiChange,Functor& functor = NullFunctor)
            : ReceivedCallback3<const ABR_CHUNK_INFO * const, const int, const int>(chunkInfo, followingFlush, followingEcmPsiChange),m_functor(functor) {
        }

        template<typename MatchPolicy>
        ReceivedHandleStreamingReady(const MatchPolicy &matchPolicy,const ABR_CHUNK_INFO * const chunkInfo, const int followingFlush, const int followingEcmPsiChange, Functor& functor = NullFunctor)
            : ReceivedCallback3<const ABR_CHUNK_INFO * const, const int, const int>(matchPolicy, chunkInfo, followingFlush, followingEcmPsiChange),m_functor(functor) {
        }

        void setUpContextImpl(){
            m_functor();
        }

        Functor& m_functor;
    };

    struct ReceivedHandleRefreshSubchannels : ReceivedCallback3<ABR_SUBCHANNEL_DETAIL *, const int, const unsigned long> {

        ReceivedHandleRefreshSubchannels(ABR_SUBCHANNEL_DETAIL *subchannels, const int noOfSubchans, const unsigned long chunkDurationMs,Functor& functor = NullFunctor)
            : ReceivedCallback3<ABR_SUBCHANNEL_DETAIL *, const int, const unsigned long>(subchannels, noOfSubchans, chunkDurationMs),m_functor(functor) {
        }

        template<typename MatchPolicy>
        ReceivedHandleRefreshSubchannels(const MatchPolicy &matchPolicy,ABR_SUBCHANNEL_DETAIL *subchannels, const int noOfSubchans, const unsigned long chunkDurationMs, Functor& functor = NullFunctor)
            : ReceivedCallback3<ABR_SUBCHANNEL_DETAIL *, const int, const unsigned long>(matchPolicy, subchannels, noOfSubchans, chunkDurationMs),m_functor(functor) {
        }

        void setUpContextImpl(){
            m_functor();
        }

        Functor& m_functor;
    };

    struct ReceivedHandleRefreshStreams : ReceivedCallback2<ABR_STREAM_DETAIL*, const int> {

        ReceivedHandleRefreshStreams(ABR_STREAM_DETAIL *streams, const int noOfStreams,Functor& functor = NullFunctor)
            : ReceivedCallback2<ABR_STREAM_DETAIL *, const int>(streams, noOfStreams),m_functor(functor) {
        }

        template<typename MatchPolicy>
        ReceivedHandleRefreshStreams(const MatchPolicy &matchPolicy,ABR_STREAM_DETAIL *streams, const int noOfStreams, Functor& functor = NullFunctor)
            : ReceivedCallback2<ABR_STREAM_DETAIL *, const int>(matchPolicy, streams, noOfStreams),m_functor(functor) {
        }

        void setUpContextImpl(){
            m_functor();
        }

        Functor& m_functor;
    };

    struct ReceivedHandleInitialContentUnavailable : ReceivedCallback0 {
        ReceivedHandleInitialContentUnavailable(Functor& functor = NullFunctor)
          : m_functor(functor){}
        void setUpContextImpl(){
            m_functor();
        }

        Functor& m_functor;
    };

    struct ReceivedHandleDeliveryModeChangeCompleteNotification : ReceivedCallback2<const ABR_DELIVERY_MODE, const ABR_DELIVERY_MODE> {
        ReceivedHandleDeliveryModeChangeCompleteNotification(const ABR_DELIVERY_MODE oldDeliveryMode, const ABR_DELIVERY_MODE newDeliveryMode,Functor& functor = NullFunctor)
            : ReceivedCallback2<const ABR_DELIVERY_MODE, const ABR_DELIVERY_MODE>(oldDeliveryMode, newDeliveryMode),m_functor(functor) {}

        template<typename MatchPolicy>
        ReceivedHandleDeliveryModeChangeCompleteNotification(const MatchPolicy &matchPolicy, const ABR_DELIVERY_MODE oldDeliveryMode, const ABR_DELIVERY_MODE newDeliveryMode,Functor& functor = NullFunctor)
            : ReceivedCallback2<const ABR_DELIVERY_MODE, const ABR_DELIVERY_MODE>(matchPolicy, oldDeliveryMode, newDeliveryMode),m_functor(functor) {}
        void setUpContextImpl(){
            m_functor();
        }

        Functor& m_functor;
    };

    struct ReceivedHandleFlushCompleteNotification : ReceivedCallback0 {
        ReceivedHandleFlushCompleteNotification(Functor& functor = NullFunctor):m_functor(functor) {}
        void setUpContextImpl(){
            m_functor();
        }

        Functor& m_functor;
    };

    struct ReceivedPreProcessChunk : ReceivedCallback2<ABR_CIRCULAR_BUFFER_ENTRY *const, const ABR_PREPROCESS_INFO *const> {
        ReceivedPreProcessChunk(ABR_CIRCULAR_BUFFER_ENTRY *const chunk, const ABR_PREPROCESS_INFO *const preProcessInfo) : ReceivedCallback2<ABR_CIRCULAR_BUFFER_ENTRY *const, const ABR_PREPROCESS_INFO *const>(chunk, preProcessInfo) {}
        template<typename MatchPolicy>
        ReceivedPreProcessChunk(const MatchPolicy &matchPolicy, ABR_CIRCULAR_BUFFER_ENTRY *const chunk, const ABR_PREPROCESS_INFO *const preProcessInfo) : ReceivedCallback2<ABR_CIRCULAR_BUFFER_ENTRY *const, const ABR_PREPROCESS_INFO *const>(matchPolicy, chunk, preProcessInfo) {}
    };

    struct ReceivedHandleDelayStart : ReceivedCallback1<ABR_CHUNK_INFO> {
        ReceivedHandleDelayStart(ABR_CHUNK_INFO chunkInfo) : ReceivedCallback1<ABR_CHUNK_INFO>(chunkInfo) {}
        template<typename MatchPolicy>
        ReceivedHandleDelayStart(const MatchPolicy &matchPolicy, ABR_CHUNK_INFO chunkInfo) : ReceivedCallback1<ABR_CHUNK_INFO>(matchPolicy, chunkInfo) {}
    };

    struct ReceivedPersistFullManifest : ReceivedCallback3<const char *, const int, const char *> {
        ReceivedPersistFullManifest(const char *data, const int length, const char *manifestUrl) : ReceivedCallback3<const char *, const int, const char *>(data, length, manifestUrl) {}
        template<typename MatchPolicy>
        ReceivedPersistFullManifest(const MatchPolicy &matchPolicy, const char *data, const int length, const char *manifestUrl) : ReceivedCallback3<const char *, const int, const char *>(matchPolicy, data, length, manifestUrl) {}
    };

    struct ReceivedPersistFullSegment : ReceivedCallback5<const unsigned char *, const unsigned long, const ABR_CHUNK_INFO *, ABR_SEGMENT_INFO *, const ABR_DOWNLOAD_PROGRESS *> {
        ReceivedPersistFullSegment(const unsigned char *data, const unsigned long dataLength, const ABR_CHUNK_INFO *chunkInfo, ABR_SEGMENT_INFO *segmentInfo, const ABR_DOWNLOAD_PROGRESS *downloadProgress) : ReceivedCallback5<const unsigned char *, const unsigned long, const ABR_CHUNK_INFO *, ABR_SEGMENT_INFO *, const ABR_DOWNLOAD_PROGRESS *>(data, dataLength, chunkInfo, segmentInfo, downloadProgress) {}
        template<typename MatchPolicy>
        ReceivedPersistFullSegment(const MatchPolicy &matchPolicy, const unsigned char *data, const unsigned long dataLength, const ABR_CHUNK_INFO *chunkInfo, ABR_SEGMENT_INFO *segmentInfo, const ABR_DOWNLOAD_PROGRESS *downloadProgress) : ReceivedCallback5<const unsigned char *, const unsigned long, const ABR_CHUNK_INFO *, ABR_SEGMENT_INFO *, const ABR_DOWNLOAD_PROGRESS *>(matchPolicy, data, dataLength, chunkInfo, segmentInfo, downloadProgress) {}
    };

    struct ExpectedCallback {
        ExpectedCallback(abr::porting::shared_ptr<ReceivedCallback> callback, const int minimumCallbacks, const int maximumCallbacks, bool canSwapWithNext, int timeoutMs) :
            m_callback(callback),
            m_minimumCallbacks(minimumCallbacks),
            m_maximumCallbacks(maximumCallbacks),
            m_canSwapWithNext(canSwapWithNext),
            m_callbacksReceived(0),
            m_timeoutMs(timeoutMs),
            m_completed(false) {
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

        int getMinimumCallbacks() const {
            return m_minimumCallbacks;
        }

        int getCallbacksReceived() const {
            return m_callbacksReceived;
        }

        bool swappable() {
            return m_canSwapWithNext;
        }

        void setSwappable(bool isSwappable) {
            m_canSwapWithNext = isSwappable;
        }

        int getTimeoutMs() const {
            return m_timeoutMs;
        }

        void setCompleted() {
            m_completed = true;
        }

        bool isComplete() const {
            return m_completed;
        }   
    private:
        abr::porting::shared_ptr<ReceivedCallback> m_callback;
        const int m_minimumCallbacks;
        const int m_maximumCallbacks;
        bool m_canSwapWithNext;
        int m_callbacksReceived;
        int m_timeoutMs;
        bool m_completed;
    };

    abr::porting::list<abr::porting::shared_ptr<ExpectedCallback> > m_callbacksExpected;
    abr::porting::vector<abr::porting::shared_ptr<ReceivedCallback> > m_receivedCallbacks;
    // list for storing the received callback that are going to be processed in the next cycle of expectation.
    abr::porting::list<abr::porting::shared_ptr<ReceivedCallback> > m_receptionDelayedReceivedCallbacks;

    abr::porting::mutex m;
    abr::porting::condition c;
    Primitive<int> m_expectationCount;
    Primitive<int> m_callbackDiscardCount;

    template<typename HowMany>
    void addExpectation(abr::porting::shared_ptr<ReceivedCallback> callback, int timeoutMs = 1000) {
        abr::porting::mutex::scoped_lock l(m);
        abr::porting::shared_ptr<ExpectedCallback> expectedCallback(new ExpectedCallback(callback, HowMany::MIN, HowMany::MAX, HowMany::SWAP, timeoutMs));
        m_callbacksExpected.push_back(expectedCallback);
        ++m_expectationCount;
        LOG_MESSAGE("Scheduling expectation " + abr::porting::lexical_cast<abr::porting::string>(m_expectationCount) + ": " + typeid(*callback).name() + " with timeout " + abr::porting::lexical_cast<abr::porting::string>(timeoutMs));
    }

    void removeFrontCallback() {
        // let awaitExpectations() know we have finished with this callback
        m_callbacksExpected.front()->setCompleted();
        // remove from list of expected callbacks, next expectation will be checked
        m_callbacksExpected.pop_front();
        ++m_callbackDiscardCount;
    }

    ~CallbackChecker() {
        while(!m_receptionDelayedReceivedCallbacks.empty()) {
            abr::porting::shared_ptr<ReceivedCallback>  cb = m_receptionDelayedReceivedCallbacks.front();
            m_receptionDelayedReceivedCallbacks.pop_front();
            ADD_FAILURE() << "Unexpected callback has been received " << typeid(*cb).name();
        }
    }

    void callbackReceived(abr::porting::shared_ptr<ReceivedCallback> callback) {
        abr::porting::mutex::scoped_lock l(m);

        if (m_callbacksExpected.empty()) {
            //ignore Statistics
            if (&typeid(*callback) != &typeid(ReceivedHandleStatistics)) {
                LOG_MESSAGE ("Received Posible unexpected callback " +
                              typeid(*callback).name());
                m_receptionDelayedReceivedCallbacks.push_back(callback);
            }

        } else {
            while(!m_receptionDelayedReceivedCallbacks.empty()) {
                abr::porting::shared_ptr<ReceivedCallback>  cb = m_receptionDelayedReceivedCallbacks.front();
                internalCallbackReceived(cb);
                m_receptionDelayedReceivedCallbacks.pop_front();
            }
            internalCallbackReceived(callback);
        }
    }

    void internalCallbackReceived(abr::porting::shared_ptr<ReceivedCallback> callback) {
        // doesn't hold lock, only call from functions already holding lock

        m_receivedCallbacks.push_back(callback);
        SCOPED_TRACE(testing::Message() << "callbackReceived = " << typeid(*callback).name());

        // Ignore handle statistics callbacks.
        if (&typeid(*callback) != &typeid(ReceivedHandleStatistics)) {
            bool tryNext = true;
            while (tryNext) {
                tryNext = false;
                if (m_callbacksExpected.empty()) {
                    ADD_FAILURE() << "Received unexpected callback " << typeid(*callback).name();
                    LOG_MESSAGE( "Actual call list" );
                    printCallList();
                } else if (&typeid(*m_callbacksExpected.front()->getCallback()) == &typeid(*callback)) {
                    bool popped = false;
                    LOG_MESSAGE("Received expected callback: " + typeid(*m_callbacksExpected.front()->getCallback()).name());
                    if (!m_callbacksExpected.front()->getCallback()->checkParameterConstraints(*callback)) {
                        if (m_callbacksExpected.front()->callbackCountSatisfied()) {
                            LOG_WARNING("Received expected callback but parameter values differ.  Callback count has been satisfied, so moving on.  "
                                "Finished with callback " +
                                abr::porting::lexical_cast<abr::porting::string>(m_callbackDiscardCount + 1) + ": " +
                                typeid(*m_callbacksExpected.front()->getCallback()).name() +
                                ", called " +
                                porting::lexical_cast<porting::string>(m_callbacksExpected.front()->getCallbacksReceived()) +
                                " times.");
                            tryNext = true;
                        } else {
                            ADD_FAILURE() << "Parameter check for callback " << m_callbackDiscardCount + 1 << ": " << typeid(*callback).name() << " failed.";
                            printCallList();
                        }
                        removeFrontCallback();
                        popped = true;
                    } else {
                        m_callbacksExpected.front()->incrementCallbackCount();

                        if (m_callbacksExpected.front()->callbackCountExceeded()) {
                            ADD_FAILURE() << "Exceeded callback count for callback " << m_callbackDiscardCount + 1 << ": " << typeid(*callback).name() <<
                                ", expected maximum call count of " << toString(m_callbacksExpected.front()->getMaximumCallbacks()) <<
                                ".";
                            removeFrontCallback();
                            popped = true;
                        }
                    }

                    // Remove the callback if we think we've had enough of them, otherwise if the next callback
                    // is of the same type it could cause a failure.
                    if (!popped && m_callbacksExpected.front()->callbackDoneWith()) {
                        removeFrontCallback();
                    }
                    // Expected callback.
                    c.notify_one();
                } else {
                    if (m_callbacksExpected.front()->callbackCountSatisfied()) {
                        LOG_MESSAGE(
                            "Finished with callback " +
                            abr::porting::lexical_cast<abr::porting::string>(m_callbackDiscardCount + 1) +
                            ": " +
                            typeid(*m_callbacksExpected.front()->getCallback()).name() +
                            ", called " +
                            porting::lexical_cast<porting::string>(m_callbacksExpected.front()->getCallbacksReceived()) +
                            " times.");
                        removeFrontCallback();
                        tryNext = true;
                    } else {
                        // If the callback is swappable, we will try switching it with the next expected callback and going round the loop again.
                        if (m_callbacksExpected.front()->swappable()) {
                            LOG_MESSAGE("Swappable callback: " + typeid(*m_callbacksExpected.front()->getCallback()).name() + " - Different callback received so SWAPPING!");
                            abr::porting::list<abr::porting::shared_ptr<ExpectedCallback> >::iterator swapPos = m_callbacksExpected.begin();
                            swapPos++;
                            swapPos++;
                            m_callbacksExpected.front()->setSwappable(false);
                            m_callbacksExpected.insert(swapPos, m_callbacksExpected.front());
                            m_callbacksExpected.pop_front();
                            tryNext = true;
                        } else {
                            // Wrong callback type.
                            ADD_FAILURE() << "On callback " << m_callbackDiscardCount + 1 << " received " << typeid(*callback).name() << ", expected " << typeid(*m_callbacksExpected.front()->getCallback()).name();
                            printCallList();
                        }
                    }
                }
            }
        }
    }

    int awaitExpectations() {

        abr::porting::mutex::scoped_lock l(m);
        bool callbacksComplete;

        do {
            callbacksComplete = true;
            // get first expected callback that hasn't been completed, should be the first in the list
            abr::porting::shared_ptr<ExpectedCallback> incompleteCallback;
            for (abr::porting::list<abr::porting::shared_ptr<ExpectedCallback> >::const_iterator iter = m_callbacksExpected.begin();
                 iter != m_callbacksExpected.end(); ++iter) {

                callbacksComplete = (*iter)->isComplete();
                if(!callbacksComplete) {
                    // If there is one more expected but satisfied callback, then it's completed.
                    if(m_callbacksExpected.size() == 1 && (*iter)->callbackCountSatisfied()) {
                        callbacksComplete = true;
                        break;
                    }
                    incompleteCallback = *iter;
                    break;
                }
            }
            // wait for incomplete callback to be called
            if(!callbacksComplete) {
                struct predicate : public porting::ConditionPredicate::Predicate {
                    abr::porting::shared_ptr<ExpectedCallback> self;
                    predicate(abr::porting::shared_ptr<ExpectedCallback> _self):self(_self) {}
                    bool operator ()() {
                        return !self.get() || self->isComplete();
                    }
                };
                predicate p(incompleteCallback);
                const porting::string name = typeid(*incompleteCallback->getCallback()).name();
                const int callbacksReceivedBeforeWait = incompleteCallback->getCallbacksReceived();
                LOG_MESSAGE("Waiting for callback " + name);
                bool waitTimedOut = !c.timed_wait(l, porting::milliseconds(incompleteCallback->getTimeoutMs()), porting::ConditionPredicate(p));
                if (!waitTimedOut) {
                    // callback was completed while we were waiting, may have been called or next callback may have arrived
                    LOG_MESSAGE("Expected callback " + name + " has been completed " + (waitTimedOut ? "after wait timed out." : "during our wait."));
                } else if(incompleteCallback->getCallbacksReceived() == callbacksReceivedBeforeWait) {
                    // no new callbacks were made while we were waiting, see if it arrives if we wait for another 10 seconds
                    LOG_MESSAGE("Expected callback " + name + " has not been invoked within " +
                        abr::porting::lexical_cast<abr::porting::string>(incompleteCallback->getTimeoutMs()) +
                        " ms. Waiting 10 seconds more to see what happens.");

                    waitTimedOut = !c.timed_wait(l, porting::milliseconds(10000), porting::ConditionPredicate(p));
                    if (!waitTimedOut) {
                        LOG_ERROR("Expected callback " + name + " has been completed while we were waiting for second time (timeout is too short!)");
                    } else if(incompleteCallback->getCallbacksReceived() == callbacksReceivedBeforeWait) {
                        ADD_FAILURE() << "Expected callback " <<
                            name.c_str() <<
                            " has not been invoked within " << 
                            abr::porting::lexical_cast<abr::porting::string>(incompleteCallback->getTimeoutMs()).c_str() << 
                            " + 10000 ms.";

                        // Only return if this callback is not optional. Otherwise continue checking the remaining callbacks.
                        if(incompleteCallback->getMinimumCallbacks() != 0) {
                            return 1;
                        } else {
                            m_callbacksExpected.pop_front();
                        }
                    } else {
                        LOG_ERROR("Callback arrived while we were waiting for second time (Expectation not completed) (timeout is too short!): " + name);
                    }
                } else {
                    LOG_MESSAGE("Callback arrived while we were waiting (Expectation not completed): " + name);
                }
            }
        } while (!callbacksComplete);
        return 0;
    }

    template<typename T>
    porting::vector<const T*> getCallbackRecordsWithoutLock() {
        // doesn't hold lock, only call from functions already holding lock
        porting::vector<const T*> callbackRecords;

        for (
            abr::porting::vector<abr::porting::shared_ptr<ReceivedCallback> > ::const_iterator i = m_receivedCallbacks.begin();
            i != m_receivedCallbacks.end(); ++i) {
            if (&typeid(T) == &typeid(*i->get())) {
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

        int count = 0;
        for (
            abr::porting::vector<abr::porting::shared_ptr<ReceivedCallback> > ::const_iterator i = m_receivedCallbacks.begin();
            i != m_receivedCallbacks.end(); ++i) {
                ++count;
                std::string callbackName = typeid(*i->get()).name();
                callbackName = callbackName.substr(24);
                LOG_MESSAGE( porting::lexical_cast<porting::string>(count) +  ": " + callbackName.c_str() );
                (*i)->printCallbackParams();
        }
    }

    //
    // From ConsumerStatusCallback
    //
    void handleStatusNotification(const ABR_STATUS status) {
        callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedHandleStatusNotification(status)));
    }

    void handleStatistics(const ABR_FEEDBACK_DETAIL *const feedback) {
        callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedHandleStatistics(feedback)));
    }

    int checkUrlProximity(const char *url, int *localThreshold) {
        callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedCheckUrlProximity(url, localThreshold)));
        return 0;
    }

    ABR_HANDLE_PROXIMITY_CHANGE_RETURNS handleProximityChange(const int oldProximity, const int newProximity) {
        callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedHandleProximityChange(oldProximity, newProximity)));
        return ABR_HANDLE_PROXIMITY_CHANGE_CONTINUE_PLAYBACK;
    }

    //
    // From Network
    //
    void handleEndOfAssetDownload() {
        callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedHandleEndOfAssetDownload()));
    }

    //
    // From DelivererCallback
    //
    void handleStartOfChunk(const ABR_CHUNK_INFO &chunkInfo) {
        callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedHandleStartOfChunk(chunkInfo)));
    }

    void handleData(const unsigned char *const ts, const unsigned long tsLength, const unsigned int streamFlags) {
        callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedHandleData(ts, tsLength)));
    }

    void handleEndOfChunk() {
        callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedHandleEndOfChunk()));
    }

    void handleInitialContentUnavailable() {
        callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedHandleInitialContentUnavailable()));
    }

    int preProcessChunk(ABR_CIRCULAR_BUFFER_ENTRY *const chunk, ABR_PREPROCESS_INFO *preProcessInfo) {
        callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedPreProcessChunk(chunk, preProcessInfo)));
        return PREPROCESSING_NOT_DONE;
    }

    bool handleDelayStart(const ABR_CHUNK_INFO &chunkInfo) {
        callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedHandleDelayStart(chunkInfo)));
        return true;
    }


#ifdef COMPILE_GENERIC_DEMUX_CLASSES
    //
    // From DemuxDelivererCallback
    //
    void handleAudio(const ABR_PES *const pes, const unsigned int streamFlags) {
    }

    void handleDemuxDataAvailable(const ABR_H264_NAL *const nals, const unsigned long nalCount, const ABR_AUDIO_SPECIFIC_CONFIG *const audioSpecificConfig) {
    }

    void handleH264Video(const ABR_PES *const pes, const ABR_H264_NAL *const nals, const unsigned long nalCount) {
    }

    void handleTick(const ABR_PTS_90_KHZ tick) {
    }

#endif

    //
    // From DownloadCallback
    //
    ABR_PERSIST_FULL_MANIFEST_RETURNS persistFullManifest(const char *data, const int length, const char *manifestUrl) {
        callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedPersistFullManifest(data, length, manifestUrl)));
        return ABR_PERSIST_FULL_MANIFEST_SUCCESS;
    }

    ABR_PERSIST_FULL_SEGMENT_RETURNS persistFullSegment(const unsigned char *data, const unsigned long dataLength, const ABR_CHUNK_INFO *chunkInfo, ABR_SEGMENT_INFO *segmentInfo, const ABR_DOWNLOAD_PROGRESS *downloadProgress) {
        callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedPersistFullSegment(data, dataLength, chunkInfo, segmentInfo, downloadProgress)));
        return ABR_PERSIST_FULL_SEGMENT_SUCCESS;
    }

    struct handleRefreshSubchannels : public CallbackProxy4<ABR_REFRESH_SUBCHANNELS, ABR_SESSION, ABR_SUBCHANNEL_DETAIL *, const int, const unsigned long> {
        CallbackChecker * m_pCallbackChecker;

        handleRefreshSubchannels(CallbackChecker * checker) : m_pCallbackChecker(checker) {}

        void execute(ABR_SESSION session, ABR_SUBCHANNEL_DETAIL *subchannels, const int noOfSubchans, const unsigned long chunkDurationMs) {
            m_pCallbackChecker->callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedHandleRefreshSubchannels(subchannels, noOfSubchans, chunkDurationMs)));
        }
    };

    struct handleRefreshStreams : public CallbackProxy3<ABR_REFRESH_STREAMS, ABR_SESSION, ABR_STREAM_DETAIL *, const int> {
        CallbackChecker * m_pCallbackChecker;

        handleRefreshStreams(CallbackChecker * checker) : m_pCallbackChecker(checker) {}

        void execute(ABR_SESSION session, ABR_STREAM_DETAIL *streams, const int noOfStreams) {
            m_pCallbackChecker->callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedHandleRefreshStreams(streams, noOfStreams)));
        }
    };

    struct handleStartOfAssetDownload : public CallbackProxy2<ABR_START_OF_ASSET_DOWNLOAD, ABR_SESSION, const ABR_ASSET_INFO*> {
        CallbackChecker * m_pCallbackChecker;

        handleStartOfAssetDownload(CallbackChecker * checker) : m_pCallbackChecker(checker) {}

        void execute(ABR_SESSION session, const ABR_ASSET_INFO* assetInfo) {
            m_pCallbackChecker->callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedHandleStartOfAssetDownload(assetInfo)));
        }
    };

    struct startOfContent : public CallbackProxy1<ABR_START_OF_CONTENT, ABR_SESSION>  {
        CallbackChecker * m_pCallbackChecker;

        startOfContent(CallbackChecker * checker) : m_pCallbackChecker(checker) {}

        void execute(ABR_SESSION session) {
            m_pCallbackChecker->callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedHandleStartOfData()));
        }
    };

    struct handleStreamingReady : public CallbackProxy4<ABR_STREAMING_READY, ABR_SESSION, const ABR_CHUNK_INFO * const, const int, const int> {
        CallbackChecker * m_pCallbackChecker;

        handleStreamingReady(CallbackChecker * checker) : m_pCallbackChecker(checker) {}

        void execute(ABR_SESSION session, const ABR_CHUNK_INFO * const chunkInfo, const int followingFlush, const int followingEcmPsiChange) {
            m_pCallbackChecker->callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedHandleStreamingReady(chunkInfo, followingFlush, followingEcmPsiChange)));
        }
    };

    struct handlePersistFullManifest : public CallbackProxy4<ABR_PERSIST_FULL_MANIFEST, ABR_SESSION, const char *, const int, const char *> {
        CallbackChecker * m_pCallbackChecker;

        handlePersistFullManifest(CallbackChecker * checker) : m_pCallbackChecker(checker) {}

        void execute(ABR_SESSION session, const char * data, const int dataLength, const char * manifestUri) {
            m_pCallbackChecker->callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedPersistFullManifest(data, dataLength, manifestUri)));
        }
    };

    struct handlePersistFullManifestCounter : public CallbackProxy4<ABR_PERSIST_FULL_MANIFEST, ABR_SESSION, const char *, const int, const char *> {
        int* m_manifestCounter;

        handlePersistFullManifestCounter(int* manifestCounter) {
            m_manifestCounter = manifestCounter;
        }

        void execute(ABR_SESSION session, const char * data, const int dataLength, const char * manifestUri) {
            (*m_manifestCounter)++;
        }
    };

    struct handleAssetDetailChangeCounter : public CallbackProxy2<ABR_START_OF_ASSET_DOWNLOAD, ABR_SESSION, const ABR_ASSET_INFO*> {
        unsigned int m_duration;
        int* m_assetDurationChangedCounter;
        int* m_assetTypeChangedCounter;
        ABR_ASSET_TYPE m_assetType;

        handleAssetDetailChangeCounter(int* assetDurationChangedCounter, int* endTagAddedCounter) : m_duration(0), m_assetType(ABR_ASSET_TYPE_GROWING_VOD) {
            m_assetDurationChangedCounter = assetDurationChangedCounter;
            m_assetTypeChangedCounter = endTagAddedCounter;
        }

        void execute(ABR_SESSION session, const ABR_ASSET_INFO * assetInfo) {
            if (m_assetDurationChangedCounter != NULL && m_duration != assetInfo->_assetDurationMs) { // _handleAssetDetailChange was called because asset duration has changed
                (*m_assetDurationChangedCounter)++;
                m_duration = assetInfo->_assetDurationMs;
            }
            if (m_assetTypeChangedCounter != NULL && m_assetType != assetInfo->_assetType) { // _handleAssetDetailChange was called because asset type has changed
                (*m_assetTypeChangedCounter)++;
                m_assetType = assetInfo->_assetType;
            }
        }
    };

    struct handlePersistFullSegment : public CallbackProxy6<ABR_PERSIST_FULL_SEGMENT, ABR_SESSION, const unsigned char *, const unsigned long, const ABR_CHUNK_INFO *, ABR_SEGMENT_INFO *, const ABR_DOWNLOAD_PROGRESS *> {
        CallbackChecker * m_pCallbackChecker;

        handlePersistFullSegment(CallbackChecker * checker) : m_pCallbackChecker(checker) {}

        void execute(ABR_SESSION session, const unsigned char * data, const unsigned long dataLength, const ABR_CHUNK_INFO * chunkInfo, ABR_SEGMENT_INFO * segmentInfo, const ABR_DOWNLOAD_PROGRESS * downloadProgress) {
            m_pCallbackChecker->callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedPersistFullSegment(data, dataLength, chunkInfo, segmentInfo, downloadProgress)));
        }
    };

    struct handlePersistFullSegmentData : public CallbackProxy6<ABR_PERSIST_FULL_SEGMENT, ABR_SESSION, const unsigned char *, const unsigned long, const ABR_CHUNK_INFO *, ABR_SEGMENT_INFO *, const ABR_DOWNLOAD_PROGRESS *> {
        unsigned int m_segmentIndex;
        abr::porting::string* m_segmentURL;
        bool sameSegmentSeenTwice;
        ABR_PROTOCOL_TYPE m_protocolType;

        handlePersistFullSegmentData(abr::porting::string* url, ABR_PROTOCOL_TYPE protocolType) {
            m_segmentIndex = 0;
            m_segmentURL = url;
            sameSegmentSeenTwice = false;
            m_protocolType = protocolType;
        }

        void execute(ABR_SESSION session, const unsigned char * data, const unsigned long dataLength, const ABR_CHUNK_INFO * chunkInfo, ABR_SEGMENT_INFO * segmentInfo, const ABR_DOWNLOAD_PROGRESS * downloadProgress) {
            SCOPED_TRACE("PersistFullSegment");

            EXPECT_STREQ(m_segmentURL->c_str(), segmentInfo->_segmentURL);

            if ((m_protocolType == ABR_PROTOCOL_TYPE_NDS) ||
                (m_protocolType == ABR_PROTOCOL_TYPE_ISOBMFF_FILE)) {
                if (segmentInfo->_segmentIndex == m_segmentIndex) {
                    sameSegmentSeenTwice = false;
                    m_segmentIndex++;
                } else if ((m_segmentIndex > 0) && (segmentInfo->_segmentIndex == (m_segmentIndex - 1)) && !sameSegmentSeenTwice) {
                    sameSegmentSeenTwice = true;

                    if (segmentInfo->_segmentType != ABR_PERSIST_SEGMENT_MULTIPART_LAST) {
                        GTEST_NONFATAL_FAILURE_("Failure in PersistFullSegment: segment index and type invalid.") << " url is: " << segmentInfo->_segmentURL;
                    }
                } else {
                    GTEST_NONFATAL_FAILURE_("Failure in PersistFullSegment: segment index invalid.") << " url is: " << segmentInfo->_segmentURL;
                }
            }
        }
    };

    struct handleDeliveryModeChangeCompleteNotification : public CallbackProxy3<ABR_DELIVERY_MODE_CHANGE_COMPLETE_NOTIFICATION, ABR_SESSION, const enum ABR_DELIVERY_MODE, const enum ABR_DELIVERY_MODE> {
        CallbackChecker * m_pCallbackChecker;

        handleDeliveryModeChangeCompleteNotification(CallbackChecker * checker) : m_pCallbackChecker(checker) {}

        void execute(ABR_SESSION session, const ABR_DELIVERY_MODE oldDeliveryMode, const ABR_DELIVERY_MODE newDeliveryMode) {
            m_pCallbackChecker->callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedHandleDeliveryModeChangeCompleteNotification(oldDeliveryMode, newDeliveryMode)));
        }
    };

    struct handleEndOfContent : public CallbackProxy1<ABR_END_OF_CONTENT, ABR_SESSION> {
        CallbackChecker * m_pCallbackChecker;

        handleEndOfContent(CallbackChecker * checker) : m_pCallbackChecker(checker) {}

        void execute(ABR_SESSION session) {
            m_pCallbackChecker->callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedHandleEndOfContent()));
        }
    };

    struct handleFlushCompleteNotification: public CallbackProxy1<ABR_FLUSH_COMPLETE_NOTIFICATION, ABR_SESSION> {
        CallbackChecker * m_pCallbackChecker;

        handleFlushCompleteNotification(CallbackChecker * checker) : m_pCallbackChecker(checker) {}

        void execute(ABR_SESSION session) {
            m_pCallbackChecker->callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedHandleFlushCompleteNotification()));
        }
    };

    struct handleRenderData: public CallbackProxy2<ABR_RENDER_DATA, ABR_SESSION, const ABR_RENDER_TYPE> {
        CallbackChecker * m_pCallbackChecker;

        handleRenderData(CallbackChecker * checker) : m_pCallbackChecker(checker) {}

        void execute(ABR_SESSION session, const ABR_RENDER_TYPE renderType) {
            m_pCallbackChecker->callbackReceived(abr::porting::shared_ptr<ReceivedCallback>(new ReceivedRenderData(renderType)));
        }
    };
};


} // namespace abr


#endif

