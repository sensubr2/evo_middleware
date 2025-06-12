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
#include "BandwidthPolicyState.h"

#include "AbrCommon.h"
#include "PortableObjects.h"

namespace abr {
    using ::SelectionState;

BandwidthPolicyState::BandwidthPolicyState(ConsumerStatusCallback& callbacks): 
    m_callbacks(callbacks) {
    
}


BandwidthPolicyState::operator SelectionState() const {
    return m_currentState;
}

bool BandwidthPolicyState::transitionTo(const SelectionState state) {
    static porting::map<SelectionState, porting::string>
        stateLabels = porting::map_list_of<SelectionState, porting::string>
            (ABR_SELECTION_STATE_PRE_FLIGHT, "PRE-FLIGHT")
            (ABR_SELECTION_STATE_TRANSITION, "TRANSITION")
            (ABR_SELECTION_STATE_BUFFER_FILL, "BUFFER-FILL")
            (ABR_SELECTION_STATE_LOOKAHEAD, "LOOKAHEAD");

    bool transitionOk = false;

    switch (static_cast<SelectionState>(m_currentState)) {
        case ABR_SELECTION_STATE_PRE_FLIGHT:
            transitionOk = (state == ABR_SELECTION_STATE_TRANSITION || 
                            state == ABR_SELECTION_STATE_BUFFER_FILL);
            break;
        case ABR_SELECTION_STATE_TRANSITION:
            // technically all states can be reached from transition
            transitionOk = true;
            break;
        case ABR_SELECTION_STATE_BUFFER_FILL:
            transitionOk = (state == ABR_SELECTION_STATE_PRE_FLIGHT ||
                            state == ABR_SELECTION_STATE_LOOKAHEAD);
            break;
        case ABR_SELECTION_STATE_LOOKAHEAD:
            transitionOk = (state == ABR_SELECTION_STATE_BUFFER_FILL ||
                            state == ABR_SELECTION_STATE_PRE_FLIGHT);
            break;
        default:
            // default case required for MISRA compliance - if this is an error it needs to be handled as such
            break;
    }

    if (transitionOk) {
        LOG_PROD_MILESTONE("Transitioning from state " + stateLabels[m_currentState] + " to " + stateLabels[state]);
        // Transition state is an internal helper state, for external purposes it is part of buffer fill.
        SelectionState notifyState = state == ABR_SELECTION_STATE_TRANSITION ? ABR_SELECTION_STATE_BUFFER_FILL : state;
        if (notifyState != m_currentState) {
            m_callbacks.selectionStateChangeNotification(m_currentState, notifyState);
        }
        m_currentState = state;
    }
    else if (m_currentState == state) {
        LOG_LOW("Already in state " + stateLabels[m_currentState]);
    } else {
        LOG_ERROR("Cannot transition from state " + stateLabels[m_currentState] + " to " + stateLabels[state]);
    }

    return transitionOk;
}

bool BandwidthPolicyState::inPreFlight() {
    return m_currentState == ABR_SELECTION_STATE_PRE_FLIGHT;
}

bool BandwidthPolicyState::inTransition() {
    return m_currentState == ABR_SELECTION_STATE_TRANSITION;
}

bool BandwidthPolicyState::inBufferFill() {
    return m_currentState == ABR_SELECTION_STATE_BUFFER_FILL;
}

bool BandwidthPolicyState::inLookahead() {
    return m_currentState == ABR_SELECTION_STATE_LOOKAHEAD;
}
SelectionState BandwidthPolicyState::getState() {
    return m_currentState;
}

} // namespace abr // LCOV_EXCL_LINE
