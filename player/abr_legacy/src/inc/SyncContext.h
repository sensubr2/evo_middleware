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
#ifndef SYNCCONTEXT_H
#define SYNCCONTEXT_H

#include "AbrCommon.h"
#include "Primitive.h"

namespace legacy_abr{

class SyncContextFactory;
struct DelivererCallback;

/**
 * Represents the context of a single action (flush or abandon) from the receiver to the 
 * deliverer. When the contextId > 0, a caller can block until the action has
 * completed. Synchronisation context of 0 represents a null context, which cannot be
 * waited on for completion notification.
 *
 * Since the context is copy safe, a caller may wait on a copy whilst it is
 * signalled on another separate copy. Synchronisation is acheived through the
 * owning factory.
 
 */
class SyncContext : private NotAllocatable {
public:
    /**
     * Create a null synchronisation context, with a null owner and context id of 0.
     */
    SyncContext();

    /**
     * copy contructor.
     */
    SyncContext(const SyncContext& sc);


    /**
     * Create a real synchronisation context.
     * Callers may notify or wait on action completion using this instance or
     * a copy of the context.
     * @param owner A reference to the owning factory.
     * @param contextId The context ID of this synchronisation context.
     */
    SyncContext(SyncContextFactory &owner, const unsigned long contextId);

    /**
     * Wait for completion notification for this context.
     * Blocks until completion notification is received.
     */
    void waitForCompletion();

    /**
     * Notify that the action has been completed.
     * @param delivererCallback The deliverer callback to notify of action completion.
     */
    void notifyComplete(DelivererCallback &delivererCallback);

    /**
     * Notify that the action has been completed.
     */
    void notifyComplete();

    /**
     * Return the ID of this context.
     * @return the ID of this context.
     */
    unsigned long getId() const;
    
    /**
     * Set our flag indicating that the host app should be notified when the action (flushing) completes
     * (if this sync context is used for flushing).
     */
    void setNotifyHost();

private:
    /// The owning factory of this context, or null if it's a null context.
    SyncContextFactory *m_owner;
    /// The id of this context, or 0 if it's a null context.
    Primitive<unsigned long> m_contextId;
    /// A flag indicating if the host app should be notified of flush completion in the notifyComplete() method
    Primitive<bool, false> m_notifyHost;
};

} // namespace abr

#endif

