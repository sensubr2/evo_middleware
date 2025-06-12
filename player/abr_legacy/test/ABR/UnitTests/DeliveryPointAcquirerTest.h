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
#ifndef DELIVERYPOINTERACQUIRERTEST_H
#define DELIVERYPOINTERACQUIRERTEST_H

#include "GroupedSegmentList.h"

#include "Chunk.h"
#include "DecryptionKey.h"
#include "DeliveryMode.h"
#include "DeliveryPointAcquirer.h"
#include "DownloadableSegment.h"
#include "GroupedSegmentList.h"
#include "Segmenter.h"
#include "SystemCounter.h"
#include "TSFlowController.h"
#include "TsSegment.h"

#include "gtest/gtest.h"

namespace abr {

namespace deliverer {

namespace paced {

struct TsSegment;

} // namespace paced

// pesky macros :(
enum InitializationState {
    DISCARDING_SEEK,
    ACQUIRING_PCR_PTS_GAP,
    ACQUIRING_BURST,
    DELIVERING
};

// are pesky. :( :(
enum HandleSegmentResult {
    PROVIDE_NEXT_SEGMENT,
    NEED_MORE_SEGMENTS,
    READY_FOR_DELIVERY
};

class DeliveryPointAcquirerTest : public ::testing::Test {
public:

    DeliveryPointAcquirerTest();

protected:
    void checkInitialState(DeliveryPointAcquirer<paced::TSFlowController, paced::TsSegment> &dpa);

    iso13818_1::PCR getFirstSeenPcr(DeliveryPointAcquirer<paced::TSFlowController, paced::TsSegment> &dpa);

    void checkInitializationState(DeliveryPointAcquirer<paced::TSFlowController, paced::TsSegment> &dpa, enum InitializationState state);

    bool isValidTransitionPoint(DeliveryPointAcquirer<paced::TSFlowController, paced::TsSegment> &dpa);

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

    static void loadSegments(CircularBufferTestCleanup &cbCleaner, const int chunkId, GroupedSegmentList<paced::TsSegment> &segmentList, const bool isFirst);

    bool m_isDeliverable;
};

class DeliveryPointAcquirerVariedTsTest 
    : public DeliveryPointAcquirerTest,
      public ::testing::WithParamInterface<abr::porting::uint64_t *> {
};

} // namespace deliverer

} // namespace abr

#endif
