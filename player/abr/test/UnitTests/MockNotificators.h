/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef MOCKNOTIFICATORS_H
#define MOCKNOTIFICATORS_H

#include "GtestHelper.h"
#include "gmock/gmock.h"

#include "IFragmentRequesterProgressNotificator.h"
#include "IDocumentRequesterProgressNotificator.h"

namespace abr {
    struct MockDocumentRequesterProgressNotificator : public IDocumentRequesterProgressNotificator {
        MOCK_METHOD1(documentTransferStarting, void(const AbsoluteTimeValue startTime));
        MOCK_METHOD2(documentTransferComplete, void(const AbsoluteTimeValue completionTime, const porting::vector<char>& document));
        MOCK_METHOD3(documentTransferFailed, void(const AbsoluteTimeValue completionTime, ABR_ASYNC_RESULT reason, int statusCode));
    };

    struct MockFragmentRequesterProgressNotificator : public IFragmentRequesterProgressNotificator {
        MOCK_CONST_METHOD0(getSegmentCount, porting::shared_ptr<SegmentCount> ());

        MOCK_METHOD1(fragmentTransferStarting, void(const AbsoluteTimeValue startTime));
        MOCK_METHOD4(handleNextPiece, bool (const AbsoluteTimeValue, const PreprocessInfo&, const Pts90KHzValue, const int));
        MOCK_METHOD9(fragmentTransferComplete, void (const AbsoluteTimeValue, const HttpHandleWrapper::Ptr& , const Fragment&, const BitsPerSecond, const BitsPerSecond, const Padding&, const porting::shared_ptr<CsmLicense>&, crypt::InitializationVector ivOverride, bool httpDiscontinuityRaised));
        MOCK_METHOD6(fragmentTransferFailed, void (const AbsoluteTimeValue, const HttpHandleWrapper::Ptr&, ABR_ASYNC_RESULT, int, const porting::shared_ptr<CsmLicense>&, bool fragmentSizeIssue));

        MOCK_CONST_METHOD0(requestUpdatesObservedTransferRate, bool ());
        MOCK_CONST_METHOD0(requestFixedTimeoutDuration, DurationMs ());

        MOCK_METHOD1(addStreamDetails, void(const porting::vector<ABR_STREAM_DETAIL>&));
    };
} // namespace abr

#endif // MOCKNOTIFICATORS_H
