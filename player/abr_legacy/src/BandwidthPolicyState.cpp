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

namespace legacy_abr {

BandwidthPolicyState::operator State() const {
    return m_currentState;
}

bool BandwidthPolicyState::transitionTo(const State state) {
    static porting::map<State, porting::string>
        stateLabels = porting::map_list_of<State, porting::string>
            (INITIAL_TUNE, "INITIAL_TUNE")
            (INITIAL_TUNE_2ND_CHUNK, "INITIAL_TUNE_2ND_CHUNK")
            (INITIAL_TUNE_3RD_CHUNK, "INITIAL_TUNE_3RD_CHUNK")
            (CHANNEL_CHANGE_1ST_CHUNK, "CHANNEL_CHANGE_1ST_CHUNK")
            (CHANNEL_CHANGE_SUBSEQUENT_CHUNKS, "CHANNEL_CHANGE_SUBSEQUENT_CHUNKS")
            (NORMAL_PLAYBACK, "NORMAL_PLAYBACK");

    bool transitionOk = false;

    switch (static_cast<State>(m_currentState)) {
        case INITIAL_TUNE:
            transitionOk = (state == INITIAL_TUNE_2ND_CHUNK);
            break;
        case INITIAL_TUNE_2ND_CHUNK:
            transitionOk = (state == INITIAL_TUNE_3RD_CHUNK);
            break;
        case INITIAL_TUNE_3RD_CHUNK:
            transitionOk = (state == NORMAL_PLAYBACK);
            break;
        case CHANNEL_CHANGE_1ST_CHUNK:
            transitionOk = (state == CHANNEL_CHANGE_SUBSEQUENT_CHUNKS || 
                            state == NORMAL_PLAYBACK);
            break;
        case CHANNEL_CHANGE_SUBSEQUENT_CHUNKS:
            transitionOk = (state == NORMAL_PLAYBACK);
            break;
        case NORMAL_PLAYBACK:
            transitionOk = (state == CHANNEL_CHANGE_1ST_CHUNK);
            break;
        default:
            // default case required for MISRA compliance - if this is an error it needs to be handled as such
            break;
    }

    // We can always go to CHANNEL_CHANGE_1ST_CHUNK and also
    // to INITIAL_TUNE if we are afte restore
    if (state == INITIAL_TUNE || state == CHANNEL_CHANGE_1ST_CHUNK) {
        transitionOk = true;
    }

    if (transitionOk) {
        LOG_MILESTONE("Transitioning from state " + stateLabels[m_currentState] + " to " + stateLabels[state]);
        m_currentState = state;
    } else {
        LOG_ERROR("Cannot transition from state " + stateLabels[m_currentState] + " to " + stateLabels[state]);
    }

    return transitionOk;
}

} // namespace legacy_abr
