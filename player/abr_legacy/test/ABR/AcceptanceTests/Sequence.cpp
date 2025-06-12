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

#include "AcceptanceTests.h"
#include "DeliveryQueue.h"
#include "Interaction.h"
#include "MockCallbacks.h"
#include "Sequence.h"
#include "SystemCounterMock.h"
#include <set>

namespace abr {
namespace test {

typedef std::set<Sequence *> SEQUENCES;
static SEQUENCES *sequences = 0;

void Sequence::executeAll() {
    for(SEQUENCES::iterator n=sequences->begin();n!=sequences->end();++n) {
        (*n)->execute();
    }
}

Sequence::Sequence(const char *const sequenceName)
: m_sequenceName(sequenceName)
, m_finished(false)
, m_time(0) 
, m_isReceiverThreadWaiting(false) {
    if(sequences == 0) {
        sequences = new SEQUENCES;
    }
    sequences->insert(this);
}

Sequence::~Sequence() {
    while(!m_interactions.empty()) {
        delete m_interactions.front();
        m_interactions.pop_front();
    }
    sequences->erase(this);
    if(sequences->empty()) {
        delete sequences;
        sequences = 0;
    }
}

static const std::string base("testing");

void Sequence::execute() {
    setActiveSequence(this);
    LOGF("Recording '%s' sequence ...", m_sequenceName);
    record(base);
    Expectation::Queue copies[] = { m_networkExpectations, m_demuxExpectations };
    LOGF("Running '%s' sequence ...", m_sequenceName);
    checkFinished();
    run();
    LOGF("Completed '%s' sequence", m_sequenceName);
    for(int x=0;x<2;++x) {
        while(!copies[x].empty()) {
            delete copies[x].front();
            copies[x].pop();
        }
    }
    setActiveSequence(0);
}

void Sequence::addNetworkFacingEvent(const abr::test::Expectation *const expectation, const bool setGuard) {
    m_networkExpectations.push(expectation);
    if(setGuard) {
        Guard *guard = new Guard;
        guard->m_associatedExpectation = expectation;
        guard->m_isWaiting = false;
        guard->m_time = 0;
        m_guards.push_back(guard);
    }
}

void Sequence::addDemuxFacingEvent(const abr::test::Expectation *const expectation) {
    m_demuxExpectations.push(expectation);
}

ABR_SESSION Sequence::createSession() {
    ABR_SESSION_CONFIG config;
    memset(&config, 0, sizeof(config));
    config._userData = (ABR_USER_DATA)this;
    return ::AbrCreateSession(call, config);
}

void Sequence::addStop(const unsigned long time) {
//    m_timeOfStop.reset(new unsigned long(time));
    if(!m_demuxExpectations.empty()) {
        AppThreadGuard *guard = new AppThreadGuard;
        guard->m_associatedExpectation = m_demuxExpectations.back();
        guard->m_isWaiting = false;
        guard->m_mustWaitOnReceiverThread = true;
        guard->m_time = time;
        guard->m_action = AppThreadGuard::STOP;
        m_appGuards.push_back(guard);
    }
}

void Sequence::run() {
    DeliveryQueue q;
    m_session = createSession();
    if(m_session != 0) {
		::AbrSetSourceURI(m_session, base.c_str(), ABR_SEEK_LIVE, ABR_POSITION_START_POINT);
        int counter = 0;
        while(!isComplete() && counter++ < 10) {
            //@todo wait on condition to see if an API needs to be called
            if(m_appGuards.empty()) {
                deliverySleep(q, 1000, false);
            } else {
                AppThreadGuard *atg = 0;
                {
                    porting::mutex::scoped_lock lock(m_guardMutex);
                    atg = m_appGuards.front();
                    atg->m_isWaiting = true;
                    //only wait on the guard condition if the receiver thread is waiting
                    //or the guard does not need to wait on the receiver thread
                    if(!atg->m_mustWaitOnReceiverThread || m_isReceiverThreadWaiting) {
                        if(atg->m_condition.timed_wait(lock, 1000) != 0) {
                            atg = 0;
                        }
                    } else {
                        atg = 0;
                    }
                }
                if(atg != 0) {
                    if(atg->m_action == AppThreadGuard::STOP) {
                        ::AbrStop(m_session, ABR_STOP_FULLY);
                    }
                    porting::mutex::scoped_lock lock(m_guardMutex);
                    m_appGuards.pop_front();
                } else {
                    deliverySleep(q, 1000, false);
                }
            }
        }
        if(!isComplete()) {
            const Expectation *e = 0;
            if(!m_networkExpectations.empty()) {
                e = m_networkExpectations.front();
            } else if(!m_demuxExpectations.empty()) {
                e = m_demuxExpectations.front();
            }
            logf(__FILE__, __LINE__, 0, "error : aborted whilst waiting for %s(%s) in '%s' sequence", 
                getMockName(*e), e->describe().c_str(), m_sequenceName);
            reportExpectationDifference();
        }
        ::AbrDestroySession(m_session);
    }
}

bool Sequence::isComplete() const {
    return m_finished;
}

void Sequence::abandon() {
    while(!m_networkExpectations.empty()) {
        m_networkExpectations.pop();
    }
    while(!m_demuxExpectations.empty()) {
        m_demuxExpectations.pop();
    }
    m_finished = true;
}

void Sequence::checkFinished() {
    m_finished = m_networkExpectations.empty() && m_demuxExpectations.empty();
}

ABR_PTS_90_KHZ Sequence::getNextTime() {
    return m_time;
}

void Sequence::advanceTime(const int amount) {
    if(m_time == ABR_PTS_90_KHZ_UNDEFINED) {
        m_time = 0;
    } else {
        //Block the calling thread (delivery thread) according to "guards" in the sequence
        //against which certain things must be allowed to happen on the receiver thread.
        //Remember that the sequence is running as fast as possible so the delivery thread is
        //not sleeping. These guards are used to ensure that the receiver gets time to
        //execute its expectations.
//        if(m_timeOfStop.get() == 0 || *m_timeOfStop > m_time) {
        porting::mutex::scoped_lock lock(m_guardMutex);
        if(m_appGuards.empty() || m_appGuards.front()->m_time > m_time) {
            m_time += amount == 0 ? 40 : amount;
        }
    }
    //@todo check if time has reached point at which an API must be called ...
}

const Expectation *const Sequence::matchExpectation(Expectation::Queue &q, const char *const file, const int line, const Expectation &l) {
    const Expectation *ret = 0;
    if(!q.empty()) {
        const Expectation *const r = q.front();
        if(r != 0) {
            if(l.isMet(*r)) {
                ret = r;
                q.pop();
                r->completed(this);
                logf(file, line, 0, "completed : (%I64u) %s(%s) in '%s' sequence", m_time, getMockName(*r), r->describe().c_str(), m_sequenceName);
                checkFinished();
            } else {
                logf(file, line, 0, "error : (%I64u) %s(%s) != %s(%s) in '%s' sequence", m_time,
                    getMockName(l), l.describe().c_str(), getMockName(*r), r->describe().c_str(), m_sequenceName);

                reportExpectationDifference();

                abandon();
            }
        }
    } else if(!m_finished) {
        logf(file, line, 0, "error : (%I64u) unexpected %s(%s) in '%s' sequence", m_time,
            getMockName(l), l.describe().c_str(), m_sequenceName);
        abandon();
        reportExpectationDifference();
    }
    return ret;
}

void Sequence::cancelDownload() {
    //To reach here, the cancel expectation will have been met.
    //On this basis, the download thread will be blocked waiting 
    porting::mutex::scoped_lock lock(m_guardMutex);
    if(!m_guards.empty()) {
        if(m_guards.front()->m_isWaiting) {
            LOGF("Signalled app guard for cancelDownload");
            m_guards.front()->m_condition.notify_all();
        }
    }
}

const Expectation *const  Sequence::matchNetworkExpectation(const char *const file, const int line, const Expectation &l) {
    const Expectation *const r = m_networkExpectations.empty() ? 0 : matchExpectation(m_networkExpectations, file, line, l);
    //Network expectations can block on guards that are either time based or that can be released from the
    //application thread through cancelDownload().
    porting::mutex::scoped_lock lock(m_guardMutex);
    //now wait on any guards in place on this thread 
    if(!m_guards.empty() && r != 0) {
        if(m_guards.front()->m_associatedExpectation == r) {
            m_isReceiverThreadWaiting = true;
            m_guards.front()->m_isWaiting = true;
            LOGF("Waiting on guard against %s", r->describe().c_str());
            m_guards.front()->m_condition.wait(lock);
            LOGF("Finished waiting on guard against %s", r->describe().c_str());
            m_guards.pop_front();
            m_isReceiverThreadWaiting = false;
        }
    }
    return r;
}

const Expectation *const  Sequence::matchDemuxExpectation(const char *const file, const int line, const Expectation &l) {
    const Expectation *const r = matchExpectation(m_demuxExpectations, file, line, l);
    porting::mutex::scoped_lock lock(m_guardMutex);
    //Application guards block the app thread until the associated expectation is reached.
    //Currently, only demux facing expectations can release the app thread
    if(!m_appGuards.empty() && r != 0) {
        if(m_appGuards.front()->m_associatedExpectation == r) {
            if(m_appGuards.front()->m_isWaiting) {
                LOGF("Signalled guard against %s", r->describe().c_str());
                m_appGuards.front()->m_condition.notify_one();
            } else {
                LOGF("Discarded guard against %s", r->describe().c_str());
                m_appGuards.pop_front();
            }
        }
    }
    return r;
}


Sequence::Chain Sequence::chain() {
    return Chain(*this);
}

} //namespace test
} //namespace abr

