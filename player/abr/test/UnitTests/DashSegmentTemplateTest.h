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
#ifndef DASHSEGMENTTEMPLATETEST_H
#define DASHSEGMENTTEMPLATETEST_H

#include "DashMPD.h"
#include "DashSegmentTemplate.h"
#include "UsefulAssert.h"
#include "UriCombine.h"
#include "DashSegmentInfo.h"

#include "gtest/gtest.h"

namespace abr {

namespace dash {

    typedef porting::shared_ptr<DashSegmentInfo> DashSegmentInfoPtr;

    class DashSegmentTemplateTest : public ::testing::Test {
    public:
        DashSegmentTemplateTest();
        static uint64_t getSegmentCountFromInfo(DashSegmentInfoPtr segmentInfo)
        {
           return segmentInfo->getSegmentCount();
        }
    protected:
        DashSegmentTemplate m_dashSegmentTemplate;

        void setMedia(const porting::string &str);

        void setInitialization(const porting::string &str);

        bool areIdentifiersValid();

        bool isInitializationValid();

        // Setup MPD attribs
        void setMpdAssetType(DashMPD& mpd, ABR_ASSET_TYPE assetType) { mpd.m_assetType = assetType; }
        void setMpdAvailabilityStartTime(DashMPD& mpd, UtcTimeInstant ast) { mpd.m_availabilityStartTimeMs = ast; };
        void setMpdNow(DashMPD& mpd, UtcTimeInstant now) { mpd.m_nowMs = now; }
        void setMpdLiveElapsedAvailabilityMs(DashMPD& mpd, DurationMs elapsedAvailability) { mpd.m_liveElapsedAvailabilityMs = elapsedAvailability; }

    };

}   // namespace dash

}   // namespace abr

#endif

