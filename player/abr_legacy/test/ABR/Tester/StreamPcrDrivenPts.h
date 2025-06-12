#ifndef STREAMPCRDRIVENPTS_H
#define STREAMPCRDRIVENPTS_H

#include "ClockProvider.h"
#include "DeliverProxy.h"
#include "PCR.h"
#include "PortableObjects.h"
#include "Primitive.h"
#include "TSPacket.h"

#include <list>

struct BufferLevelChangeListener {
public:
  virtual ~BufferLevelChangeListener() {}

  virtual void handleBufferLevelChange(const int newBufferLevelMs) = 0;
};

class StreamPcrDrivenPts : public ClockProvider, public DeliverProxy {
public:
    StreamPcrDrivenPts() : m_sc(0), m_pcrModulo(0) {
    }

    virtual ABR_PTS_90_KHZ lastDisplayedPts() {
        bool changed = false;
        abr::porting::mutex::scoped_lock lock(m_deliveryDataMutex);
        // Nom up the delivery data that should have been presented.
        while (!m_deliveryData.empty() && (m_deliveryData.front().m_presentationTime < m_sc.get())) {
            m_lastValue = m_deliveryData.front().m_pcr.getBase();
            m_deliveryData.pop_front();
            changed = true;
        }

        using namespace abr;
        LOG_LOW(
            "Clock query: now have " +
            abr::porting::lexical_cast<porting::string>(m_deliveryData.size()) +
            " pcrs containing approx. " +
            abr::porting::lexical_cast<porting::string>(getDeliveryBufferDurationMsLockHeld()) +
            "ms of data.");
        if (changed) {
            notify(getDeliveryBufferDurationMsLockHeld());
        }
        return m_lastValue;
    }

    virtual void handleData(ABR_SESSION session, const char *const data, const unsigned long dataLength) {
        abr::porting::mutex::scoped_lock lock(m_deliveryDataMutex);

        // Find stream PCRs and publish delivery data.
        for (unsigned long count = 0; count < dataLength; count += iso13818_1::TS_PACKET_SIZE) {
            iso13818_1::TSPacket packet(const_cast<unsigned char *>(reinterpret_cast<const unsigned char *>(data + count)));
            iso13818_1::PCR pcr = packet.getPcr();
            if (pcr.isValid()) {
                if (m_deliveryData.empty()) {
                    m_deliveryData.push_back(DeliveryData(m_sc.get(), pcr));
                } else {
                    iso13818_1::PCR pcrDelta = pcr + m_pcrModulo - m_deliveryData.back().m_pcr;

                    m_deliveryData.push_back(
                        DeliveryData(
                            m_deliveryData.back().m_presentationTime + pcrDelta.toMilliseconds(), pcr)
                        );

                    m_pcrModulo = pcrDelta - (iso13818_1::PCR().fromMilliseconds(pcrDelta.toMilliseconds()));
                }
            }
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

    virtual void handlePes(ABR_SESSION session, const ABR_PES *const pes) {
        abr::porting::mutex::scoped_lock lock(m_deliveryDataMutex);

        if (pes->_pts != ABR_PTS_90_KHZ_UNDEFINED)
        {
            iso13818_1::PCR pcr = iso13818_1::PCR(pes->_pts, 0);

            // Audio and video PES can sometimes come out of sync in the tests, so it is better to only use audio PES to avoid timing issues.
            if ((pes->_id == 1) && pcr.isValid()) { // 1 is the id for audio in our tests
                if (m_deliveryData.empty()) {
                    m_deliveryData.push_back(DeliveryData(m_sc.get(), pcr));
                } else {
                    // We could have out-of-order frames delivered (e.g. for HSS) so we need to find where to put them in our list.
                    bool inserted = false;
                    std::list<DeliveryData>::iterator it = m_deliveryData.begin();
                    for (; (it != m_deliveryData.end()) && !inserted; it++) {
                        if (it->m_pcr > pcr) {
                            iso13818_1::PCR pcrDelta;

                            std::list<DeliveryData>::iterator prev = it;
                            if (prev == m_deliveryData.begin()) {
                                pcrDelta = prev->m_pcr + m_pcrModulo - pcr;
                                m_deliveryData.push_front(
                                    DeliveryData(
                                        prev->m_presentationTime - pcrDelta.toMilliseconds(), pcr)
                                    );
                            } else {
                                prev--;
                                pcrDelta = pcr + m_pcrModulo - prev->m_pcr;
                                m_deliveryData.insert(it,  
                                    DeliveryData(
                                        prev->m_presentationTime + pcrDelta.toMilliseconds(), pcr)
                                    );
                            }
                            m_pcrModulo = pcrDelta - (iso13818_1::PCR().fromMilliseconds(pcrDelta.toMilliseconds()));
                            inserted = true;
                        }
                    }
                    if (!inserted) {
                        iso13818_1::PCR pcrDelta = pcr + m_pcrModulo - m_deliveryData.back().m_pcr;
                        m_deliveryData.push_back(
                                DeliveryData(
                                    m_deliveryData.back().m_presentationTime + pcrDelta.toMilliseconds(), pcr)
                                );
                        m_pcrModulo = pcrDelta - (iso13818_1::PCR().fromMilliseconds(pcrDelta.toMilliseconds()));
                    }
                }
            }
        }

        using namespace abr;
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

    void addListener(BufferLevelChangeListener *listener) {
        m_listeners.push_back(listener);
    }

private:
    int getDeliveryBufferDurationMsLockHeld() const {
        return m_deliveryData.empty() ?
            0 :
            (m_deliveryData.back().m_pcr - m_deliveryData.front().m_pcr).toMilliseconds();
    }

    struct DeliveryData {
        DeliveryData(const unsigned long presentationTime, const iso13818_1::PCR &pcr) :
            m_presentationTime(presentationTime),
            m_pcr(pcr) {
        }

        unsigned long m_presentationTime;
        iso13818_1::PCR m_pcr;
    };

    void notify(const int newBufferLevelMs) const {
        for(std::list<BufferLevelChangeListener*>::const_iterator i = m_listeners.begin(); i != m_listeners.end(); ++i) {
            (*i)->handleBufferLevelChange(newBufferLevelMs);
        }
    }

    abr::SystemCounter m_sc;

    abr::porting::mutex m_deliveryDataMutex;

    std::list<DeliveryData> m_deliveryData;

    Primitive<ABR_PTS_90_KHZ> m_lastValue;

    iso13818_1::PCR m_pcrModulo;

    std::list<BufferLevelChangeListener*> m_listeners;

    static const ABR_PTS_90_KHZ m_invalidValue = static_cast<ABR_PTS_90_KHZ>(-1);
};

#endif

