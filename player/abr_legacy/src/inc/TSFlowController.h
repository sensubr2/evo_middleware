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
#ifndef TSFLOWCONTROLLER_H
#define TSFLOWCONTROLLER_H

#include "AbrCommon.h"
#include "TSPacket.h"
#include "TsSegment.h"

namespace legacy_abr { namespace deliverer { namespace paced {

/**
 * Only allows the flow of data once the stream's PCR has reached the first video PTS.
 */
class TSFlowController : private NotAllocatable {
public:
    enum FLOW_STATE{ BLOCKING, UNBLOCKED, FLOWING } ;

    TSFlowController(void);

    ~TSFlowController(void);
    /**
     * Resets the object to the blocking state.
     */
    void reset();
    /**
     * Checks the state of the flow at the given time.
     * Note that the state is persistent across calls and time is assumed to increase.
     * The caller is responsisble for specifying the PCR to check so that it can select the
     * appropriate reference if there are many in the buffer.
     * @param[in] checkTime The PCR to check.
     * @param[in] ts The TS buffer (used to find video PTS if not already found).
     * @param[in] tsLength The length of the TS buffer.
     */
    FLOW_STATE canFlow(const legacy_iso13818_1::PCR& checkTime, const TsSegment &segment);
    /**
     * Indicates whether things are flowing or not.
     */
    bool isFlowing() const;
    /**
     * The timestamp at which the flow transitions from BLOCKING to FLOWING.
     */
    const legacy_iso13818_1::PCR& getFlowTransitionPoint() const;

    bool findFlowTransitionPoint(const TsSegment &segment);
private:
    legacy_iso13818_1::PCR        m_cpb;
    bool                m_isFlowing;
};

} // namespace paced
} // namespace deliverer
} // namespace abr

#endif
