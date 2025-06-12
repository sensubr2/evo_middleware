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
#ifndef BANDWIDTHPOLICYSTATE_H
#define BANDWIDTHPOLICYSTATE_H

#include "ABR.h"
#include "AbrCommon.h"
#include "ConsumerCallback.h"

#include "Primitive.h"

namespace abr {

/**
 * Represents the current state of the bandwidth policy and logs the 
 * transitions between them.
 */
class BandwidthPolicyState {
public:
    BandwidthPolicyState(ConsumerStatusCallback& callbacks);

    /**
     * Return the underlying state.
     * @return The current bandwidth policy state.
     */
    operator SelectionState() const;

    /**
     * Transition to a new state.
     * @param state The new state.
     * @return True if the state transition is successful.
     */
    bool transitionTo(const SelectionState state);

    /**
     * @return True if current state is pre-flight
     */
    bool inPreFlight();

    /**
     * @return True if current state is transition
     */
    bool inTransition();

    /**
     * @return True if current state is buffer fill
     */
    bool inBufferFill();

    /**
     * @return True if current state is lookahead
     */
    bool inLookahead();

    /**
     * @return the current state.
     */
    SelectionState getState();

private:
    // The current state of the bandwidth policy.
    Primitive<SelectionState, ABR_SELECTION_STATE_PRE_FLIGHT> m_currentState;
    // Callback interface to raise state change.
    ConsumerStatusCallback& m_callbacks;
};

} // namespace abr

#endif
