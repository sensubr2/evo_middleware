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

#ifndef __SEQUENCE_H__
#define __SEQUENCE_H__

#include <list>
#include <map>
#include <string>
#include "Expectation.h"
#include "PortableObjects.h"

namespace abr {
namespace test {

/**
 * A sequence defines the expected API calls for a given use case.
 * It could be represented as a sequence diagram.
 *
 * Separate collections are managed for network facing (i.e. http download APIs) and demux facing 
 * (callbacks) events. Implicitly, these events can happen in parallel and their interleaving may
 * not be predictable. Events specific to either collection will occur in the order they are added.
 */
class Sequence {
public:
    /**
     * Construct a sequence.
     * Construction of a sequence automatically registers it as a test sequence. It is expected
     * that sequences shall be created as static singletons (only need to run each sequence once).
     */
    Sequence(const char *const sequenceName);
    /**
     * Destroy and unregister this sequence.
     */
    ~Sequence();
    /**
     * Add the specified expectation to the sequence as a network facing event.
     * Such an event will execute only on the receiver thread.
     */
    void addNetworkFacingEvent(const abr::test::Expectation *const expectation, const bool setGuard = false);
    /**
     * Add the specified expectation to the sequence as a demux facing event.
     * These events can run either on the receiver or deliverer thread.
     */
    void addDemuxFacingEvent(const abr::test::Expectation *const expectation);
    /**
     * See if the expectation specified matches the next in the network expectation collection.
     */
    const Expectation *const matchNetworkExpectation(const char *const file, const int line, const Expectation &l);
    /**
     * See if the expectation specified matches the next in the demux expectation collection.
     */
    const Expectation *const matchDemuxExpectation(const char *const file, const int line, const Expectation &l);
    /**
     * @return the system clock time according to progress through the sequence
     */
    ABR_PTS_90_KHZ getNextTime();
    /**
     * Move time on by the amount specified.
     */
    void advanceTime(const int amount = 0);
    /**
     * Indicates whether the sequence is completed or not.
     */
    bool isComplete() const;
    /**
     *
     */
    void cancelDownload();
    void addStop(const unsigned long time);
    /**
     * Entry point for executing all sequences registered.
     */
    static void executeAll();
protected:
    /**
     * Helper class for easing specification of sequences.
     */
    class Chain {
    public:
        Chain(Sequence &s) : m_s(s) {
        }
        /**
         * Add the specified interaction to the sequence.
         * The interaction is saved and deleted later for readability in the sequence definition code.
         */
        template<class I>
        Chain &operator<< (I *i) {
            i->addToSequence(&m_s);
            m_s.m_interactions.push_back(i);
            return *this;
        }
    private:
        Sequence &m_s;
    };

    friend Chain;

    Chain chain();

    ABR_SESSION m_session;
    /**
     *
     */
    struct Guard {
        ABR_PTS_90_KHZ m_time;
        const Expectation *m_associatedExpectation;
        abr::porting::condition m_condition;
        bool m_isWaiting;
    };
    /** */
    std::list<Guard *> m_guards;
    struct AppThreadGuard : public Guard {
        enum Action { EXIT, STOP } m_action;
        bool m_mustWaitOnReceiverThread;
    };
    std::list<AppThreadGuard *> m_appGuards;
    abr::porting::mutex m_guardMutex;

private:
    /**
     * Derived classes shall record all expectations for their sequence.
     */
    virtual void record(const std::string &baseURI) = 0;
    /**
     * Run the ABR session to check that the expectations are met.
     */
    virtual void run();
    /**
     * Record the expectations and then run this sequence.
     */
    void execute();
    /**
     * Check if the expectation specified is next in the recorded sequence (from the queue specified)
     */
    const Expectation *const  matchExpectation(Expectation::Queue &q, const char *const file, const int line, const Expectation &l);
    /**
     * Check if the sequence has finished (called once the expectation sequence changes.
     */
    void checkFinished();
    /**
     * Abandon the current sequence regardless of its progress so far.
     */
    void abandon();
    /**
     * Create a session (allow derived to specify different creation options).
     */
    virtual ABR_SESSION createSession();
    /** The sequence name */
    const char *const m_sequenceName;
    /** Network facing expectations */
    Expectation::Queue m_networkExpectations;
    /** Demux facing expectations */
    Expectation::Queue m_demuxExpectations;
    /** The interactions associated with this sequence (stored for clean up later).*/
    std::list<Interaction *> m_interactions;
    /** Indicates whether the sequence is completed or not ... if it is, further API calls are ignored */
    bool m_finished;
    /** The current position in the sequence timeline */
    ABR_PTS_90_KHZ m_time;
    /** */
    bool m_isReceiverThreadWaiting;
};

/**
 * Helper function that tests whether a network-facing expectation is fulfilled.
 * If it is, a pointer to the recorded expectation is returned so that the API can return information to the library (if needed).
 */
template<class E>
const E *testNetworkExpectation(const char *const file, const int line, const E &l, const ABR_HTTP_HANDLE h) {
    const Expectation *r = (h != 0) ? reinterpret_cast<Sequence *>(h)->matchNetworkExpectation(file, line, l) : 0;
    return r != 0 ? static_cast<const E *const>(r) : 0;
}

/** Macro helper for network expectations */
#define CHECK(e, h) abr::test::testNetworkExpectation(__FILE__, __LINE__, e, h)

/**
 * Helper function that tests whether a demux-facing expectation is fulfilled.
 * If it is, a pointer to the recorded expectation is returned so that the API can return information to the library (if needed).
 */
template<class E>
const E *testDemuxExpectation(const char *const file, const int line, const E &l, const ABR_HTTP_HANDLE h) {
    const Expectation *r = (h != 0) ? reinterpret_cast<Sequence *>(h)->matchDemuxExpectation(file, line, l) : 0;
    return r != 0 ? static_cast<const E *const>(r) : 0;
}

/** Macro helper for demux expectations */
#define CHECK_DEMUX(e, h) abr::test::testDemuxExpectation(__FILE__, __LINE__, e, h)

} //namespace test
} //namespace abr

#endif //__SEQUENCE_H__
