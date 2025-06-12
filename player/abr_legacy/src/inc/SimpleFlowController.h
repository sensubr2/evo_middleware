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
#ifndef SIMPLEFLOWCONTROLLER_H
#define SIMPLEFLOWCONTROLLER_H

#include "Primitive.h"

namespace legacy_abr {
namespace deliverer {

/**
 * Use to fulfil the template in PacedDeliverer::isReadyToDeliverSegment().
 * This decision is not based on the underlying stream at all (no bursting).
 * Instead, the state will immediately "unblock" and enter the flowing state.
 * For a stream-based decision @see TsFlowController.
 */
template<typename SegmentType>
class SimpleFlowController : private NotAllocatable {
public:
    enum FLOW_STATE{ 
        BLOCKING, //unused but necessary to fulfil template
        UNBLOCKED, //used on first call to canFlow()
        FLOWING //used to indicate content is flowing
    } ;

    /**
     * Restore the state back to not-flowing.
     */
    void reset() {
        *this = SimpleFlowController();
    }
    /**
     * Honour the state machine used for streaming based decisions and transition from UNBLOCKED to FLOWING immediately.
     * @param[in] checkTime The time to check (unused in this call).
     * @param[in] segment The segment to check (unused).
     * @return UNBLOCKED on first call, then FLOWING.
     */
    FLOW_STATE canFlow(const legacy_iso13818_1::PCR& checkTime, const SegmentType &segment) {
        FLOW_STATE state = FLOWING;
        if(!isFlowing()) {
            state = UNBLOCKED;
            m_isFlowing = true;
        }
        return state;
    }
    /**
     * @return true if canFlow() has been called and the transition from UNBLOCKED to FLOWING has happened.
     */
    bool isFlowing() const {
        return m_isFlowing;
    }
    /**
     * The return value is not used by the AccessUnitDeliverer during initialiseDeliveryTime().
     */ 
    const legacy_iso13818_1::PCR& getFlowTransitionPoint() const {
        return m_firstPcr;
    }
    /**
     * Unreachable code but required to satisfy template definition.
     */
    bool findFlowTransitionPoint(const SegmentType &segment) {
        if (!m_firstPcr.isValid()) {
            m_firstPcr = segment.pcr;
        }
        return m_firstPcr.isValid();
    }
private:
    ///Indicates if the initial transition from UNBLOCKED to FLOWING has happened or not.
    Primitive<bool> m_isFlowing;
    ///The PCR value of the first segment presented to findFlowTransitionPoint.
    legacy_iso13818_1::PCR m_firstPcr;
};

} //namespace deliverer
} //namespace abr

#endif

