/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef CONTENTEVENTQUEUE_H
#define CONTENTEVENTQUEUE_H

#include "PortableObjects.h"
#include "AbrCommon.h" // for DurationMs

namespace abr {

    class CancellableWorkFunctor;

    // Forward declarations, see ContentActions.h and ContentState.h

    struct ContentState;
    struct Action;

    /**
     * Every event in the state machine results in an EventResult object
     * Each event can result in a new State to transition to.
     * Each event can provide a post event action to be performed before any other events are processed
     * An event can do neither of these things if there is nothing more to do
     * Post event actions can queue new events, which is not possible within the state machine event handler directly
     */
    struct EventResult {
    private:
        struct EventResultRef
        {
            ContentState* state;
            Action* action;

            EventResultRef() : state(NULL), action(NULL) {}
        };
        mutable EventResultRef m_ref;
    public:
        /**
         * @returns true if getNewState() will return a valid pointer
         */
        bool hasNewState() const;

        /**
         * @returns true if getPostEventAction() will return a valid pointer
         */
        bool hasPostEventAction() const;

        /**
         * Non-owning access to stored state
         * @pre hasNewState() == true
         * @returns Pointer to stored State
         */
        ContentState* getNewState() const;

        /**
         * Ownership transfering access to stored state
         * @pre hasNewState() == true
         * @returns Pointer to stored State, releases internal ownership
         * @post hasNewState() == false
         */
        ContentState* releaseNewState();

        /**
         * Non-owning access to stored action
         * @pre hasPostEventAction() == true
         * @returns Pointer to stored Action
         */
        Action* getPostEventAction() const;

        /**
         * Ownership transfering access to stored action
         * @pre hasPostEventAction() == true
         * @returns Pointer to stored Action, releases internal ownership
         * @post hasPostEventAction() == false
         */
        Action* releasePostEventAction();

        /**
         * Assigns ownership of provided State to this object and releases any previously stored State
         * @param state State to take ownership of
         * @post hasNewState() == true
         */
        void setNewState(ContentState* state);

        /**
         * Assigns ownership of provided Action to this object and releases any previously stored Action
         * @param action Action to take ownership of
         * @post hasPostEventAction() == true
         */
        void setPostEventAction(Action* action);

        /**
         * Destroys stored State, if any
         * @post hasNewState() == false
         */
        void resetNewState();

        /**
         * Destroys stored Action, if any
         * @post hasPostEventAction() == false
         */
        void resetPostEventAction();

        /**
         * Constructor for null result, no new state or action
         * @post hasNewState() == false
         * @post hasPostEventAction() == false
         */
        EventResult();

        /**
         * Constructor for State transition
         * @param state State to take ownership of
         * @post hasNewState() == true
         * @post hasPostEventAction() == false
         */
        EventResult(ContentState* state);

        /**
         * Constructor for post-event handling action
         * @param action Action to take ownership of
         * @post hasNewState() == false
         * @post hasPostEventAction() == true
         */
        EventResult(Action* action);

        /**
         * Constructor for State transition with  post-event, post-transition handling action
         * @param state State to take ownership of
         * @param action Action to take ownership of
         * @post hasNewState() == true
         * @post hasPostEventAction() == true
         */
        EventResult(ContentState* state, Action* action);

        /**
         * Copy-constructor
         * @param o EventResult to MOVE ownership from
         * @note ownership is transferred from other EventResult
         * @TODO_TechDebt: replace with move constructor when C++11 available
         * @post o.hasNewState() == false
         * @post o.hasPostEventAction() == false
         */
        EventResult(const EventResult& o);

        /**
         * Assignment operator
         * @param o EventResult to MOVE ownership from
         * @returns self
         * @note ownership is transferred from other EventResult
         * @post o.hasNewState() == false
         * @post o.hasPostEventAction() == false
         */
        EventResult& operator=(const EventResult& o);

        /**
         * Destructor, destroys any owned state or action
         */
        ~EventResult();
    };


    class EventVisitor;

    /**
     * An event is a notification of a change or request for a new activity
     * EventVisitor uses double-dispatch pattern to provide specific handling of derived event types
     */
    class Event : public Allocatable {
    protected:
        /**
         * Event class can not be used directly, must create derived types
         */
        Event() {}
    public:
        /**
         * @returns Name suitable for logging
         */
        virtual const porting::string getName() const { return "Unknown Event"; }

        virtual EventResult accept(EventVisitor& v) = 0;
        virtual ~Event() {}
    };

    /**
     * An event queue stores events and handles them in the order received
     */
    struct IEventQueue {
        /**
         * @param event Event to add to queue, may be processed immediately or after some delay, may be processed on a different thread
         */
        virtual void queueEvent(const porting::shared_ptr<Event>& event) = 0;
    };

    /**
     * A delayed-event queue stores events and handles them after given time has elapsed, order of events may differ from order of enqueing calls
     */
    struct IDelayedEventQueue : public IEventQueue {
        /**
         * @brief queues a delayed event using relative time
         * @param delay Time that must elapse before event can be dispatched
         * @param event Event to add to queue
         * @returns a reference to the queued task, with a cancel() function to skip execution
         */
        virtual porting::shared_ptr<CancellableWorkFunctor> queueDelayedEvent(DurationMs delay, const porting::shared_ptr<Event>& event) = 0;

        /*
         * @brief gets the current time.
         * @return the current time
         */
        virtual AbsoluteTimeValue getCurrentTime() const = 0;

        /*
         * @brief queues a delayed event using an absolute time instead of relative time to keep events occurring at a regular rate.
         * @param absoluteTime  is the absolute time for the event
         * @param event is the event to be queued
         */
        virtual porting::shared_ptr<CancellableWorkFunctor> queueTimedEvent(AbsoluteTimeValue absoluteTime, const porting::shared_ptr<Event>& event) = 0;
    };
}

#endif // CONTENTEVENTQUEUE_H
