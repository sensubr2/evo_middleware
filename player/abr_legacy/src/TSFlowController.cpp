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
#include "TSFlowController.h"

namespace legacy_abr { namespace deliverer { namespace paced {

TSFlowController::TSFlowController(void)
    : m_isFlowing(false)
{
}

TSFlowController::~TSFlowController(void)
{
}
/**
 * Resets the object to the blocking state.
 */
void TSFlowController::reset() {
    m_isFlowing = false;
    m_cpb.invalidate();
}
/**
 * Checks the state of the flow at the given time.
 * Note that the state is persistent across calls and time is assumed to increase.
 * The caller is responsisble for specifying the PCR to check so that it can select the
 * appropriate reference if there are many in the buffer.
 * @param[in] checkTime        The PCR to check.
 * @param[in] ts            The TS buffer (used to find video PTS if not already found).
 * @param[in] tsLength        The length of the TS buffer.
 */
TSFlowController::FLOW_STATE TSFlowController::canFlow(const legacy_iso13818_1::PCR& checkTime, const TsSegment &segment) {
    FLOW_STATE s = BLOCKING;
    //Assume the normal case will be that all is flowing.
    if(m_isFlowing) {
        s = FLOWING;
    } else {
        //If not flowing, the next most typical case is that the video PTS has been found
        //but the PCR has not yet reached it.
        if (!m_cpb.isValid()) {
          //Least likely case is that the video PTS hasn't been found.
          (void) findFlowTransitionPoint(segment);
        }
        if(m_cpb.isValid()) {
            if(checkTime > m_cpb) {
                //The PCR has reached the PTS so unblock.
                s = UNBLOCKED;
                m_isFlowing = true;
            }
        }
    }
    return s;
}
/**
 * Indicates whether things are flowing or not.
 */
bool TSFlowController::isFlowing() const {
    return m_isFlowing;
}
/**
 * The timestamp at which the flow transitions from BLOCKING to FLOWING.
 */
const legacy_iso13818_1::PCR& TSFlowController::getFlowTransitionPoint() const {
    return m_cpb;
}

bool TSFlowController::findFlowTransitionPoint(const TsSegment &segment) {
    if(segment.pacingIsDerivedFromPcr) {
        //This is a trivial search assuming that there is a single video PID.
        //It doesn't search the PSI but just searches for the correct streamType
        //in the PES header stream ID.
        const unsigned long maxLength = legacy_iso13818_1::roundDownToPacketSize(segment.tsLength);
        if(segment.ts != 0) {
            if(maxLength > 0 && maxLength == segment.tsLength) {
                for(unsigned long x = 0; x < maxLength && !m_cpb.isValid(); x += legacy_iso13818_1::TS_PACKET_SIZE) {
                    const legacy_iso13818_1::TSPacket p(segment.ts + x);
                    unsigned short len = 0;
                    unsigned char streamType = 0;
                    legacy_iso13818_1::PCR pts;
                    if(!p.checkSyncByte()) {
                        LOG_LOW("TsSegment has bad sync byte, can't find flow transition point");
                        break;
                    }
                    if(p.parsePesHeader(&len, &streamType, &pts)) {
                        if(streamType == legacy_iso13818_1::STREAM_TYPE_VIDEO && pts.isValid()) {
                            //adjust the position by the same offset as the correction from the originalPcr
                            m_cpb = pts + segment.pcr - segment.originalPcr;
                        }
                    }
                }
            } else {
                LOG_LOW("TsSegment has bad length " + porting::lexical_cast<porting::string>(segment.tsLength) + ", not a multiple of " + porting::lexical_cast<porting::string>(legacy_iso13818_1::TS_PACKET_SIZE));
            }
        }
    } else {
        LOG_LOW("Pacing not derived from PCR, not looking for PCR-PTS gap");
        m_cpb = segment.pcr;
    }
    return m_cpb.isValid();
}


} // namespace paced
} // namespace deliverer
} // namespace legacy_abr
