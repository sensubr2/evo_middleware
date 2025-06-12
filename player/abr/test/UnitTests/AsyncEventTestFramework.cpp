/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "AsyncEventTestFramework.h"
#include "AsyncNetworkFacingTestHelper.h"

namespace abr {
    namespace test {

        void EventExecutor::setActiveClient(size_t id) {
            while (id >= m_eventLists.size()) {
                m_eventLists.push_back(EventList());
            }
            m_activeClient = id;
        }

        void EventExecutor::addEvent(Event::Ptr e) {
            m_eventLists[m_activeClient].insert(EventList::value_type((e->triggerTime < m_clock + 10 ? m_clock + 10 : e->triggerTime), e));
        }

        bool EventExecutor::flushEvents() {
            bool discardedEvents = !m_eventLists[m_activeClient].empty();
            m_eventLists[m_activeClient].clear();
            return discardedEvents;
        }

        void EventExecutor::executeNextCallEvent() {
            porting::shared_ptr<Event> nextCallEvent;

            for(EventList::iterator it = m_eventLists[m_activeClient].begin(); it != m_eventLists[m_activeClient].end(); it++)
            {
                if (it->first == TRIGGER_BY_CALL) {
                    nextCallEvent = it->second;
                    m_eventLists[m_activeClient].erase(it);
                    break; // found the next trigger by call event so we can stop now
                }
            }

            if (nextCallEvent) {
                nextCallEvent->setExecutorAndTime(this, m_clock);
                (*nextCallEvent)();
            } else {
                LOG_ERROR("TEST ERROR: TRIGGER_BY_CALL event missing from event queue");
            }
        }

        void EventExecutor::executeEvents() {
            bool moreEvents = !m_eventLists[m_activeClient].empty();
            // loops in case processing an event triggers another event due now
            // slight danger of never exiting!
            // not optimised, should try to avoid scanning whole list of events
            while(moreEvents) {
                EventList eventsToExecute;
                // move active/due events to second list, so we can add new events
                for(EventList::iterator it = m_eventLists[m_activeClient].begin(); it != m_eventLists[m_activeClient].end();) {
                    if(it->first <= m_clock) {
                        eventsToExecute.insert(*it);
                        m_eventLists[m_activeClient].erase(it);
                        it = m_eventLists[m_activeClient].begin();
                    } else {
                        // events are time ordered so we can stop now
                        break;
                    }
                }

                if(!eventsToExecute.empty()) {
                    for(EventList::iterator it = eventsToExecute.begin(); it != eventsToExecute.end(); ++it) {
                        it->second->setExecutorAndTime(this, m_clock);
                        (*it->second)();
                    }
                    eventsToExecute.clear();
                    moreEvents = !m_eventLists[m_activeClient].empty();
                } else {
                    // last pass through the event queue found no pending events, we are done and can advance the clock
                    moreEvents = false;
                }
            }
        }
    } // namespace test
} // namespace abr
