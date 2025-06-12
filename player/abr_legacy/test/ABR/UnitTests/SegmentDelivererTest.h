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
#ifndef SEGMENTDELIVERERTEST_H
#define SEGMENTDELIVERERTEST_H

#include "AbrCommon.h"
#include "SegmentDeliverer.h"
#include "SubtitleSegmentParser.h"

#include "gtest/gtest.h"

namespace abr {

class Chunk;
class SegmentCount;

namespace deliverer {

namespace paced {

struct TsSegment;

struct ConfigStruct {
    ABR_SESSION_CONFIG m_config;

    ConfigStruct();
};

class SegmentDelivererTest : public ::testing::Test {
public:
    SegmentDelivererTest();

protected:
    void testDelayStart(); // Not implemented :(
    void testDeliveryDelayedAfterLateDelayStart(); // Not implemented :(

    struct CircularBufferTestCleanup
    {
        CircularBufferTestCleanup() : m_buf() {}
        CircularBufferTestCleanup(ABR_CIRCULAR_BUFFER_ENTRY buffer) : m_buf(buffer) {}
        ~CircularBufferTestCleanup() {
            free(m_buf.p_buff);
            m_buf.p_buff = NULL;
            free(m_buf.p_buff_aux);
            m_buf.p_buff_aux = NULL;
        }
        operator ABR_CIRCULAR_BUFFER_ENTRY&() { return m_buf; }
    private:
        ABR_CIRCULAR_BUFFER_ENTRY m_buf;

        CircularBufferTestCleanup(const CircularBufferTestCleanup& );
        CircularBufferTestCleanup& operator=(const CircularBufferTestCleanup&);
    };

    static void loadChunk(CircularBufferTestCleanup &cbCleaner, abr::porting::shared_ptr<DownloadableSegment> &downloadableSegment, 
                          paced::SegmentDeliverer &segmentDeliverer, 
                          abr::porting::shared_ptr<Chunk> &chunk, 
                          const bool isFirst,
                          const DurationMs durationMs);

    void generateSegments(CircularBufferTestCleanup &cbCleaner, 
                          abr::porting::shared_ptr<DownloadableSegment> &downloadableSegment,
                          abr::porting::shared_ptr<Chunk> &chunk, 
                          const DurationMs estimatedChunkDuration, 
                          iso13818_1::PCR pcr, 
                          iso13818_1::PCR pts, 
                          const bool isFirst,
                          const bool addEcmSwitch);

    void fakeTSPacket(char * pPkt, 
                      unsigned short pid, 
                      iso13818_1::PCR pcr, 
                      iso13818_1::PCR pts);

    porting::string makePath(short segmentId);
    porting::string makePath(porting::string baseUrl, short segmentId);

    ConfigStruct m_config;

    SystemCounter m_systemCounter;
    deliverer::DeliveryClock m_deliveryClock;
    BandwidthPolicy m_bandwidthPolicy;
    DeliveryQueue m_deliveryQueue;
    StreamStatistics m_streamStatistics;

    trick_mode::TrickModeConfiguration m_trickModeConfiguration;


};

} // namespace paced

} // namespace deliverer

} // namespace abr

#endif
