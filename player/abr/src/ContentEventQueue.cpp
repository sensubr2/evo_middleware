/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "ContentEventQueue.h"
#include "ContentState.h"
#include "ContentActions.h"

namespace abr {

    bool EventResult::hasNewState() const { return m_ref.state != NULL; }

    bool EventResult::hasPostEventAction() const { return m_ref.action != NULL; }

    ContentState* EventResult::getNewState() const { return m_ref.state; }

    ContentState* EventResult::releaseNewState() {
        ContentState* state = m_ref.state;
        m_ref.state = NULL;
        return state;
    }

    Action* EventResult::getPostEventAction() const { return m_ref.action; }

    Action* EventResult::releasePostEventAction() { 
        Action* action = m_ref.action;
        m_ref.action = NULL;
        return action;
    }

    void EventResult::setNewState(ContentState* state) {
        resetNewState();
        m_ref.state = state;
    }

    void EventResult::setPostEventAction(Action* action) {
        resetPostEventAction();
        m_ref.action = action;
    }

    void EventResult::resetNewState() {
        if(m_ref.state != NULL) {
            delete m_ref.state;
            m_ref.state = NULL;
        }
    }

    void EventResult::resetPostEventAction() {
        if(m_ref.action != NULL) {
            delete m_ref.action;
            m_ref.action = NULL;
        }
    }

    EventResult::EventResult() {}

    EventResult::EventResult(ContentState* state) {
        setNewState(state);
    }

    EventResult::EventResult(Action* action) {
        setPostEventAction(action);
    }

    EventResult::EventResult(ContentState* state, Action* action) {
        setNewState(state);
        setPostEventAction(action);
    }

    EventResult::EventResult(const EventResult& o) {
        setNewState(o.m_ref.state);
        o.m_ref.state = NULL;
        setPostEventAction(o.m_ref.action);
        o.m_ref.action = NULL;
    }

    EventResult& EventResult::operator=(const EventResult& o) {
        if(m_ref.state != o.m_ref.state) {
            setNewState(o.m_ref.state);
            o.m_ref.state = NULL;
        }
        if(m_ref.action != o.m_ref.action) {
            setPostEventAction(o.m_ref.action);
            o.m_ref.action = NULL;
        }
        return *this;
    }

    EventResult::~EventResult() {
        resetNewState();
        resetPostEventAction();
    }
} // namespace abr // LCOV_EXCL_LINE
