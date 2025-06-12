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

#include "Primitive.h"

namespace legacy_abr {

/**
 * Represents the current state of the bandwidth policy and logs the 
 * transitions between them.
 */
class BandwidthPolicyState {
public:
    /**
     * An enumeration detailing the states the bandwidth policy can be in.
     */
    enum State {
        /// Currently tuning to the first channel for the first time.
        INITIAL_TUNE,
        /// Currently downloading second chunk after an initial tune.
        INITIAL_TUNE_2ND_CHUNK,
        /// Currently downloading third chunk after an initial tune.
        INITIAL_TUNE_3RD_CHUNK,
        /// Currently downloading the first chunk after a channel change.
        CHANNEL_CHANGE_1ST_CHUNK,
        /// Downloading 2nd chunk onwards after channel change, but not yet 
        /// using normal playback policies.
        CHANNEL_CHANGE_SUBSEQUENT_CHUNKS,
        /// Currently downloading using normal playback bandwidth selection.
        NORMAL_PLAYBACK
    };

    enum {
        /// The number of chunks after channel change before we should move to normal playback.
        CHUNKS_AFTER_CHANNEL_CHANGE_UNTIL_NORMAL_PLAYBACK = 5
    };

    /**
     * Return the underlying state.
     * @return The current bandwidth policy state.
     */
    operator State() const;

    /**
     * Transition to a new state.
     * @param state The new state.
     * @return True if the state transition is successful.
     */
    bool transitionTo(const State state);

private:
    /// The current state of the bandwidth policy.
    Primitive<State, INITIAL_TUNE> m_currentState;
};

} // namespace legacy_abr

#endif
