/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef CONTENTSTATE_H
#define CONTENTSTATE_H

#include "ContentCommonTypes.h"
#include "ContentEventVisitor.h"

namespace abr {

    struct StateContext;

    struct ContentState : public EventVisitor, public Allocatable {
    protected:
        porting::shared_ptr<StateContext> m_ctx;

        ContentState(porting::shared_ptr<StateContext>& ctx);

    public:

        virtual ~ContentState();

        /**
         * Attaches a Http Client handle to a particular pool
         * @param[in] handle Http Handle that the StateContext will own
         * @param[in] pool Pool that this handle can be used with
         */
        void linkHttpHandleToPool(const HttpHandleWrapper::Ptr& handle, MemoryPoolType pool);

        /**
         * Name of the state, for logging and debugging
         * @returns Http Handle that the caller will own/destroy
         */
        virtual const porting::string getName() const = 0;

        /// @returns true if this is ShutdownState, Shutdown state can not be transitioned to another state
        virtual bool isShutdownState() const { return false; }

        /**
         * Creates a new clone state
         * @returns a new clone state
         */
        virtual ContentState* cloneState() = 0;

        /**
         * Called if no handler was configured for this event by derived classes (@TODO_TechDebt remove and let compiler complain?)
         */
        EventResult unhandled(Event& event);

        /**
         * Called if derived classes are not prepared to handle an event
         * Implies a logic error during state transition or incorrect implementation
         */
        EventResult invalidInCurrentState(Event& event);

        /// accepts event and does nothing
        EventResult ignore(Event& event);

        /** 
         * Returns true if the shutdown is complete by checking if the current state 
         * is shutdown and the protocol has been destroyed.
         */
        bool isShutdownComplete() const;
    };
} // namespace abr

#endif // CONTENTSTATE_H
