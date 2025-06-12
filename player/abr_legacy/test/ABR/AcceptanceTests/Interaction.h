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

#ifndef __INTERACTION_H__
#define __INTERACTION_H__

namespace abr {
namespace test {

class Expectation;
class Sequence;

/**
 * A group of expectations.
 * Where a high-level interaction exists that comprises many expectations it is deemed
 * an interaction. Interactions can be added to sequences to avoid having to repeatedly
 * add expectations.
 *
 * For example, download of a file comprises many expectations so it is convenient to 
 * express this using a single object that generates all of those expectations.
 */
class Interaction {
public:
    /**
     * Add the contents of the interaction to the sequence specified.
     * @return the last expectation added to the sequence.
     */
    virtual Expectation *addToSequence(Sequence *sequence) = 0;
    virtual ~Interaction();
};

/**
 * Convenience class that wraps a single expectation in an interaction.
 */
template<bool IS_DEMUX_INTERACTION, class T>
class TrivialInteraction : public Interaction {
public:
    TrivialInteraction(T *const t) 
        : m_t(t) {
    }
    /**
     * Depending on template argument add the wrapped expecatation to the correct collection in the sequence.
     */
    virtual Expectation *addToSequence(Sequence *sequence) {
        if(IS_DEMUX_INTERACTION) {
            sequence->addDemuxFacingEvent(m_t);
        } else {
            sequence->addNetworkFacingEvent(m_t);
        }
        return m_t;
    }
private:
    T *const m_t;
};

} //namespace test
} //namespace abr

#endif //__INTERACTION_H__
