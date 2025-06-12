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
#ifndef SYNCCONTEXTFACTORY_H
#define SYNCCONTEXTFACTORY_H

#include "AbrCommon.h"
#include "Primitive.h"

namespace legacy_abr {

class SyncContext;

/**
 * A factory for generation of synchronisation contexts (flush or abandon).
 */
class SyncContextFactory : private porting::noncopyable {
public:
    /**
     * Create a new synchronisation context.
     * @return New synchronisation context.
     */
    SyncContext newContext();

    /**
     * Create a null synchronisation context (for non-flush chunks).
     * @return A null synchronisation context.
     */
    SyncContext nullContext();

    /**
     * Handle notification from a synchronisation context that the action (flush or abandon) is complete.
     * @param context The context which has completed.
     */
    void notifyComplete(const SyncContext &context);

    /**
     * Wait for completion notification for a synchronisation context.
     * @param context The synchronisation context to wait for completion.
     */
    void waitForCompletion(const SyncContext &context);

    void setName(porting::string name) {
        m_name = name;
    }

private:
    /// The last synchronisation context ID issued.
    Primitive<unsigned long> m_lastIssuedId;
    /// The last context ID that notified action completion.
    Primitive<unsigned long> m_lastNotifiedId;
    /// A mutex for member access.
    mutable porting::mutex m_stateMutex;
    /// Condition for notifying of action completion.
    mutable porting::condition m_actionCompleteCondition;
    /// Name for the factory, used for loggin
    porting::string m_name;
};

} // namespace abr

#endif

