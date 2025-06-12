/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef IFRAGMENTREQUESTERPROGRESSNOTIFICATOR_H
#define IFRAGMENTREQUESTERPROGRESSNOTIFICATOR_H

#include "ABR.h"
#include "AbrCommon.h"
#include "PortableObjects.h"
#include "HttpHandleWrapper.h"
#include "ContentCommonTypes.h"
#include "PreprocessInfo.h"
#include "SegmentCount.h"

namespace abr {
    // interface to be implemented for which is interested in
    // in the progress of the fragment Download
    class IFragmentRequesterProgressNotificator {
    public:
        virtual ~IFragmentRequesterProgressNotificator() {}
        virtual porting::shared_ptr<SegmentCount> getSegmentCount() const = 0;
        virtual bool requestUpdatesObservedTransferRate() const = 0;
        virtual DurationMs requestFixedTimeoutDuration() const = 0;
        virtual void fragmentTransferStarting(const AbsoluteTimeValue arrivedTime) = 0;
        virtual bool handleNextPiece(const AbsoluteTimeValue arrivedTime, const PreprocessInfo& preProcessingInfo, const Pts90KHzValue referencePts, const int preprocessResult) = 0;
        virtual void fragmentTransferComplete(const AbsoluteTimeValue arrivedTime, const HttpHandleWrapper::Ptr& handle, const Fragment& fragment, const BitsPerSecond transferRate, const BitsPerSecond xBitrate, const Padding& padding, const porting::shared_ptr<CsmLicense>& csmLicense, crypt::InitializationVector ivOverride, bool httpDiscontinuityRaised) = 0;
        virtual void fragmentTransferFailed(const AbsoluteTimeValue completionTime, const HttpHandleWrapper::Ptr& handle, ABR_ASYNC_RESULT reason, int statusCode, const porting::shared_ptr<CsmLicense>& csmLicense, bool fragmentSizeIssue = false) = 0;
        
        virtual void addStreamDetails(const porting::vector<ABR_STREAM_DETAIL>& streamDetails) = 0;
    };
}

#endif // IFRAGMENTREQUESTERPROGRESSNOTIFICATOR_H
