/*
 * Copyright (c) 2015: NDS Limited 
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
#ifndef DASHROUTINGINFO_H
#define DASHROUTINGINFO_H
#include "DashAdaptationSetID.h"
#include "DashRepresentation.h"

namespace abr {
namespace dash {

    struct PeriodID : public NotAllocatable
    {
        porting::string m_id;
    };
    /**
     * This class is used by DashFileParser and the other classes under it's hierarchy.
     * Nearly most of the case DashAdaptationSetID and RepresentationID are used together
     * to findout the right SegmentInfo object, so it is much safer not to use them separately.
     * If you have to operate some function with only DashAdaptationSetID, there is another constructor
     * for it.
     */
    class DashRoutingInfo {
    public:
        /**
         * Default constructor
         */
        DashRoutingInfo() {}
        /**
         * Create DashRoutingInfo with adaptation set ID only
         */
        explicit DashRoutingInfo(const DashAdaptationSetID& adapId, bool iframeAdaptationsOnly = false) :
            m_adaptationSetID(adapId), m_iframeAdaptationsOnly(iframeAdaptationsOnly) {
        }

        /**
         * Create DashRoutingInfo with adaptation set ID and representation ID
         */
        DashRoutingInfo(const DashAdaptationSetID& adapId, const RepresentationID& repId, bool iframeAdaptationsOnly = false) :
            m_adaptationSetID(adapId), m_representationID(repId), m_iframeAdaptationsOnly(iframeAdaptationsOnly) {
        }

        DashRoutingInfo(const PeriodID& periodId, const DashAdaptationSetID& adapId, const RepresentationID& repId, bool iframeAdaptationsOnly = false) :
            m_periodID(periodId), m_adaptationSetID(adapId), m_representationID(repId), m_iframeAdaptationsOnly(iframeAdaptationsOnly) {}

        const PeriodID& getPeriodId() const { return m_periodID; }

        /**
         * @returns reference to adaptation set id
         */ 
        const DashAdaptationSetID& getAdapId() const { return m_adaptationSetID; }
        /**
         * @returns reference to representation id
         */
        const RepresentationID& getRepId() const { return m_representationID; }
        /**
         * @param[in] Set the status for IframeAdaptations.
         */
        void setIframeAdaptationsOnly(bool iframeOnly) { m_iframeAdaptationsOnly = iframeOnly; }
        /**
         * @returns status of IframeAdaptations.
         */
        bool getIframeAdaptationsOnly() const { return m_iframeAdaptationsOnly; }
        /**
         * @param[in] routingInfo the one to compare with this one
         * @return true if the given rountingInfo is equal to this one
         */
        bool operator== (const DashRoutingInfo& routingInfo) {
            return routingInfo.getPeriodId().m_id == getPeriodId().m_id &&
                   routingInfo.getAdapId().m_id == getAdapId().m_id &&
                   routingInfo.getAdapId().m_contentType == getAdapId().m_contentType &&
                   routingInfo.getAdapId().m_lang == getAdapId().m_lang &&
                   routingInfo.getAdapId().m_codec == getAdapId().m_codec &&
                   routingInfo.getRepId().m_id == getRepId().m_id &&
                   routingInfo.getRepId().m_bandwidth == getRepId().m_bandwidth &&
                   routingInfo.m_iframeAdaptationsOnly == this->m_iframeAdaptationsOnly;
        }

        porting::string toString() {
            return "P:[" + m_periodID.m_id + "]," +
                "A:[" + m_adaptationSetID.toString() + "],"
                "R:[" + m_representationID.toString() + "]";
        }
        
    private:
        PeriodID               m_periodID;
        DashAdaptationSetID    m_adaptationSetID;
        RepresentationID       m_representationID;
        Primitive<bool, false> m_iframeAdaptationsOnly;
    };

} // namespace dash
} // namespace abr

#endif
