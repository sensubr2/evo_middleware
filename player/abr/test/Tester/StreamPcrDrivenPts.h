#ifndef STREAMPCRDRIVENPTS_H
#define STREAMPCRDRIVENPTS_H

#include "ClockProvider.h"
#include "DeliverProxy.h"
#include "PCR.h"
#include "PortableObjects.h"
#include "Primitive.h"
#include "TSPacketSC.h"

#include <list>

struct BufferLevelChangeListener {
public:
  virtual ~BufferLevelChangeListener() {}

  virtual void handleBufferLevelChange(const int newBufferLevelMs) = 0;
};

class StreamPcrDrivenPts : public ClockProvider, public DeliverProxy {
public:
    StreamPcrDrivenPts() : m_sc(0), m_pcrModulo(0), m_addPtsAtEdgeOfSegment(true) {
    }

    virtual ABR_PTS_90_KHZ lastDisplayedPts() {
        bool changed = false;
        using namespace abr;
        porting::mutex::scoped_lock lock(m_deliveryDataMutex);
        porting::string hist = "";
        ABR_CHUNK_TOKEN deliveryTokenUsed = 0;
        // Nom up the delivery data that should have been presented.
        while (!m_deliveryData.empty() && (m_deliveryData.front().m_presentationTime < m_sc.get())) {
            DurationMs pt = m_deliveryData.front().m_presentationTime;
            m_lastValue = m_deliveryData.front().m_pcr.getBase();
            deliveryTokenUsed = m_deliveryData.front().m_sourceToken;
            m_deliveryData.pop_front();
            hist += "["+ porting::lexical_cast<porting::string>(m_lastValue) + "@"+ porting::lexical_cast<porting::string>(pt)+"], ";
            changed = true;
        }

        if (deliveryTokenUsed > 0) {
            hist += abr::porting::lexical_cast<porting::string>(deliveryTokenUsed);
        }

        using namespace abr;
        LOG_LOW(
            "Clock query: now have " +
            abr::porting::lexical_cast<porting::string>(m_deliveryData.size()) +
            " pcrs containing approx. " +
            abr::porting::lexical_cast<porting::string>(getDeliveryBufferDurationMsLockHeld()) +
            "ms of data.");

        if (!hist.empty()) {
            LOG_LOW("lastDisplayedPts(): sim: " + hist);

        }
        if (changed) {
            notify(getDeliveryBufferDurationMsLockHeld());
        }
        return m_lastValue;
    }

#ifdef ABR_USE_STREAM_FLAGS
    virtual void handleData(ABR_SESSION session, const char *const data, const unsigned long dataLength, const unsigned int streamFlags) {
#else
    virtual void handleData(ABR_SESSION session, const char *const data, const unsigned long dataLength) {
#endif
        abr::porting::mutex::scoped_lock lock(m_deliveryDataMutex);

        abr::ScatterCursor cursor = abr::ScatterCursor::makeCursor(data, dataLength);
        while (cursor.getRemainingBytes() >= iso13818_1::TS_PACKET_SIZE) {
            iso13818_1::TSPacketSC packet(cursor);
            iso13818_1::PCR pcr = packet.getPcr();
            if (pcr.isValid()) {
                if (m_deliveryData.empty()) {
                    m_deliveryData.push_back(DeliveryData(m_sc.get(), pcr));
                }
                else {
                    iso13818_1::PCR pcrDelta = pcr + m_pcrModulo - m_deliveryData.back().m_pcr;

                    m_deliveryData.push_back(
                        DeliveryData(
                            m_deliveryData.back().m_presentationTime + pcrDelta.toMilliseconds(), pcr)
                        );

                    m_pcrModulo = pcrDelta - (iso13818_1::PCR().fromMilliseconds(pcrDelta.toMilliseconds()));
                }
            }
            cursor.move(iso13818_1::TS_PACKET_SIZE);
        }

        using namespace abr;
        LOG_LOW(
            "Received " +
            abr::porting::lexical_cast<porting::string>(dataLength) +
            " bytes of data, now have " +
            abr::porting::lexical_cast<porting::string>(m_deliveryData.size()) +
            " pcrs containing approx. " +
            abr::porting::lexical_cast<porting::string>(getDeliveryBufferDurationMsLockHeld()) +
            "ms of data.");
        notify(getDeliveryBufferDurationMsLockHeld());
    }

    virtual void setIdToUse(const int id) {
        m_idToUse = static_cast<abr_uint16_t>(id);
        m_lastChunkStreamId = 0xFFFF;
    }

    virtual void setInitialPtsValue(ABR_PTS_90_KHZ initVal) {
        LOG_WARNING("Setting initial PTS has no effect in this clock type!");
    };

#ifdef ABR_USE_STREAM_FLAGS
    virtual void handlePes(ABR_SESSION session, const ABR_PES *const pes, const unsigned int streamFlags) {
#else
    virtual void handlePes(ABR_SESSION session, const ABR_PES *const pes) {
#endif
        using namespace abr;
        abr::porting::mutex::scoped_lock lock(m_deliveryDataMutex);
        if (pes->_pts != ABR_PTS_90_KHZ_UNDEFINED)
        {
            iso13818_1::PCR pcr = iso13818_1::PCR(pes->_pts, 0);
            // Audio and video PES can sometimes come out of sync in the tests, so it is better to only use one of them to avoid timing issues.
            if ((pes->_id == m_idToUse) && pcr.isValid()) {
                if (m_addPtsAtEdgeOfSegment && (pcr > m_segmentEdgePts)) {
                    // The 'edge' is supposed to be the last in the sgement of its getting added via EoC callback.
                    // So not adding a new value beyond this segments far edge (If the whole 'ADD_EDGE' is ON).
                    LOG_LOW("Not adding delivery data outside segment range "
                            + "(sample PTS=" + porting::lexical_cast<porting::string>(pcr.getBase())
                            + ", edge PTS = " + porting::lexical_cast<porting::string>(m_segmentEdgePts.getBase()));
                } else {
                    addDeliveryPtsItemLocksHeld(pcr);
                }
            }
        }

        LOG_LOW(
            "Now have " +
            abr::porting::lexical_cast<porting::string>(m_deliveryData.size()) +
            " pcrs containing approx. " +
            abr::porting::lexical_cast<porting::string>(getDeliveryBufferDurationMsLockHeld()) +
            "ms of data.");

        notify(getDeliveryBufferDurationMsLockHeld());
    }

    virtual void resetClock() {
        abr::porting::mutex::scoped_lock lock(m_deliveryDataMutex);
        m_deliveryData.clear();
    }

    virtual ClockType::TypeId getType(){ return ClockType::STREAMPCRDRIVENPTS; }

    void addListener(BufferLevelChangeListener *listener) {
        m_listeners.push_back(listener);
    }

    virtual void handleStartOfChunk(ABR_SESSION s, const ABR_CHUNK_INFO *const chunkInfo) {
        using namespace abr;
        if (chunkInfo->_info.streamId != m_idToUse)
            return;

        m_lastChunkStreamId = chunkInfo->_info.streamId;
        m_lastChunkToken = chunkInfo->_token;
        m_segmentEdgePts = iso13818_1::PCR(chunkInfo->_firstPTS, 0) + iso13818_1::PCR().fromMilliseconds(chunkInfo->_segmentDuration);

        LOG_LOW("handleEndOfChunk: Noting down details for 'edge' delivery PTS ("
                + porting::lexical_cast<porting::string>(m_segmentEdgePts.getBase())
                + ") with token " + porting::lexical_cast<porting::string>(m_lastChunkToken));
    }

    virtual void handleEndOfChunk(ABR_SESSION s) {
        using namespace abr;
        if (m_lastChunkStreamId != m_idToUse)
            return;

        if (!m_addPtsAtEdgeOfSegment)
            return;

        abr::porting::mutex::scoped_lock lock(m_deliveryDataMutex);

        LOG_LOW("handleEndOfChunk: Adding 'edge' of segment entry. (PTS = " +
                porting::lexical_cast<porting::string>(m_segmentEdgePts.getBase()) + ").");

        addDeliveryPtsItemLocksHeld(m_segmentEdgePts);

        LOG_LOW(
            "Now have " +
            porting::lexical_cast<porting::string>(m_deliveryData.size()) +
            " pcrs containing approx. " +
            porting::lexical_cast<porting::string>(getDeliveryBufferDurationMsLockHeld()) +
            "ms of data. (EDGE)");

        notify(getDeliveryBufferDurationMsLockHeld());
    }

    // Set the m_addPtsAtEdgeOfSegment option to given value.
    void setAddPtsAtEdgeOfSegment(bool pAddPtsAtEdgeOfSegment) {
        m_addPtsAtEdgeOfSegment = pAddPtsAtEdgeOfSegment;
    }

private:
    void addDeliveryPtsItemLocksHeld(iso13818_1::PCR pcr) {
        if (m_deliveryData.empty()) {
            m_deliveryData.push_back(DeliveryData(m_sc.get(), pcr, m_lastChunkToken));
        } else {
            // We could have out-of-order frames delivered (e.g. for HSS) so we need to find where to put them in our list.
            bool inserted = false;

            // Originally the following insertion-sort did forward scan - has been moved
            // to backward scan to add the period-jump deliveries at correct position with
            // fewer/simpler exceptional flow.
            // TODO: Remove 40ms (and probably the 500ms) values and add some other thumaturgical thing here
            // as well as at getDeliveryBufferDurationMsLockHeld().
            std::list<DeliveryData>::reverse_iterator it = m_deliveryData.rbegin();
            int insertDistance = 0;
            for (; (it != m_deliveryData.rend()) && !inserted && (insertDistance < 20); it++, insertDistance++) {
                if (it->m_pcr < pcr) {
                    iso13818_1::PCR pcrDelta;

                    std::list<DeliveryData>::reverse_iterator prev = it;
                    if (prev == m_deliveryData.rbegin()) {
                        pcrDelta = pcr - prev->m_pcr;
                        DurationMs ptDelta = pcrDelta.toMilliseconds();
                        if (ptDelta > 500) {
                            // This is so that on large drops the lastDisplayedPts() does not wait too long
                            // to consider a PTS value as 'displayed'.
                            ptDelta = 40;
                        }
                        m_deliveryData
                            .push_back(DeliveryData(prev->m_presentationTime + ptDelta, pcr, m_lastChunkToken));
                    } else {
                        pcrDelta = pcr - it->m_pcr;
                        m_deliveryData
                            .insert(it.base(),
                                    DeliveryData(it->m_presentationTime + pcrDelta.toMilliseconds(), pcr, m_lastChunkToken));
                    }
                    m_pcrModulo = pcrDelta - (iso13818_1::PCR().fromMilliseconds(pcrDelta.toMilliseconds()));
                    inserted = true;
                }
            }
            // If not added and we hit the 'beginning' of the delivery data (searching for position)
            if (!inserted && (it == m_deliveryData.rend()) && (insertDistance < 20)) {
                iso13818_1::PCR pcrDelta = m_deliveryData.front().m_pcr - pcr;
                DurationMs ptDelta = pcrDelta.toMilliseconds();
                m_deliveryData
                    .push_front(DeliveryData(m_deliveryData.front().m_presentationTime - ptDelta, pcr, m_lastChunkToken));
                m_pcrModulo = pcrDelta - (iso13818_1::PCR().fromMilliseconds(pcrDelta.toMilliseconds()));
                inserted = true;
            }
            // We scanned backwards too far (20 deliveries - arbitrary - found backward jumps 5 deliveries away)
            // for the new delivery to be locally discontinous one which is supposed to be positioned
            // correctly. So we just bolt it to newest 'end' instead.
            if (!inserted) {
                iso13818_1::PCR pcrDelta = pcr - m_deliveryData.back().m_pcr;
                DurationMs ptDelta = pcrDelta.toMilliseconds();
                if ((ptDelta < 0) || (ptDelta > 500)) {
                    // This is so that on large changes the lastDisplayedPts() does not wait too long
                    // to consider a PTS as 'displayed'.
                    ptDelta = 40;
                }
                m_deliveryData
                    .push_back(DeliveryData(m_deliveryData.back().m_presentationTime + ptDelta, pcr, m_lastChunkToken));
                m_pcrModulo = pcrDelta - (iso13818_1::PCR().fromMilliseconds(pcrDelta.toMilliseconds()));
            }
        }
    }

    int getDeliveryBufferDurationMsLockHeld() const {
        using namespace abr;
        if (m_deliveryData.empty()) {
                return 0;
        }
#ifdef ABR_DEBUG_BUILD
        DurationMs bl = (m_deliveryData.back().m_pcr - m_deliveryData.front().m_pcr).toMilliseconds();
#endif
        DurationMs blFromSum = 0;

        iso13818_1::PCR lastMax(0);

        std::list<DeliveryData>::const_iterator it = m_deliveryData.begin();
        for (; (it != m_deliveryData.end()); it++) {
            std::list<DeliveryData>::const_iterator next = it; next++;
            if (next != m_deliveryData.end()) {
                if (it->m_pcr >= lastMax) {
                    lastMax = it->m_pcr;
                }
                DurationMs diff = (next->m_pcr - lastMax).toMilliseconds();
                if (next->m_pcr >= lastMax) {
                    blFromSum += diff;
                } else {
                    if (diff < -500) {
                        lastMax = iso13818_1::PCR(0);
                    }
                }
            }
        }
        LOG_LOW("getDeliveryBufferDurationMsLockHeld(): bs="
                + porting::lexical_cast<porting::string>(bl) + " bsFromSum="
                + porting::lexical_cast<porting::string>(blFromSum));
        return blFromSum;
    }

    struct DeliveryData {
        DeliveryData(const AbsoluteTimeValue presentationTime, const iso13818_1::PCR &pcr, ABR_CHUNK_TOKEN token=0) :
            m_presentationTime(presentationTime),
            m_pcr(pcr),
            m_sourceToken(token) {
        }

        AbsoluteTimeValue m_presentationTime;
        iso13818_1::PCR m_pcr;
        ABR_CHUNK_TOKEN m_sourceToken; // 0 is 'unset', real values start at 65536.
    };

    void notify(const int newBufferLevelMs) const {
        for(std::list<BufferLevelChangeListener*>::const_iterator i = m_listeners.begin(); i != m_listeners.end(); ++i) {
            (*i)->handleBufferLevelChange(newBufferLevelMs);
        }
    }

    abr::SystemCounter m_sc;

    abr::porting::mutex m_deliveryDataMutex;

    std::list<DeliveryData> m_deliveryData;

    Primitive<ABR_PTS_90_KHZ, ABR_PTS_90_KHZ_UNDEFINED> m_lastValue;

    iso13818_1::PCR m_pcrModulo;

    // This adds the segments edge as a DeliveryData item so that is could possibly
    // appear as an LDPTS value. If the option is not enabled in multiperiod streams
    // the trailing PTS of samples is slightly more closer to how the decoder could give
    // (probably some other magic at work in the STB)
    bool m_addPtsAtEdgeOfSegment;

    std::list<BufferLevelChangeListener*> m_listeners;

    static const ABR_PTS_90_KHZ m_invalidValue = static_cast<ABR_PTS_90_KHZ>(-1);
    ///Default ID for stream matching is zero but can be overridden
    Primitive<abr_uint16_t> m_idToUse;
    Primitive<abr_uint16_t, 0xFFFF> m_lastChunkStreamId;
    Primitive<ABR_CHUNK_TOKEN, 0> m_lastChunkToken;
    iso13818_1::PCR m_segmentEdgePts;
};

#endif
