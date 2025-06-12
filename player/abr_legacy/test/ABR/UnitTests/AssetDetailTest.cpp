#include "AssetDetailTest.h"


namespace abr {

/**
 * Trivial stub to allow instantiation and checks of base class
 */
struct AssetDetailStub : AssetDetail {
    AssetDetailStub(const bool enableVirtualLivePoint) : AssetDetail(enableVirtualLivePoint) {
    }
    virtual DurationMs getAssetDurationMs() const {
        return 0;
    }
    virtual DurationMs getAccurateSegmentDurationMs(const MediaSequenceType mediaSequenceNo) const {
        return 0;
    }
    virtual SeekResponse getSeekPosition(const SeekRequest &seekRequest) const {
        return SeekResponse();
    }
    virtual int getCurrentPosition(const PositionResolutionData &positionResolutionData) const {
        return 0;
    }
    virtual ABR_ASSET_TYPE getAssetType() const {
        return ABR_ASSET_TYPE_VOD;
    }
    virtual AssetTimeline::TimelineReferencePoint getReferencePoint() const {
        return AssetTimeline::TimelineReferencePoint();
    }
    virtual void restoreReferencePoint(const AssetTimeline::TimelineReferencePoint &referencePoint) {
    }
};

TEST_F(AssetDetailTest, checkBasicTruths ) {
    AssetDetailStub noDetails(true);
    ASSERT_TRUE(noDetails.getSubchannelDetails().empty());
    ABR_SUBCHANNEL_DETAIL detail = { true, 40, 0, 0};
    porting::vector<ABR_SUBCHANNEL_DETAIL> details = porting::list_of<ABR_SUBCHANNEL_DETAIL>(detail);
    noDetails.setSubchannelDetails(details);
    EXPECT_EQ(details.size(), noDetails.getSubchannelDetails().size());
    //change the detail, confirm that it was copied (i.e. it should appear stale)
    detail._canBeSelected = false;
    EXPECT_NE(noDetails.getSubchannelDetails().front()._canBeSelected, detail._canBeSelected);
    AssetDetail::NonTransientData data;
    data.m_containsNonTransientData = false;
    data.m_isAtVirtualLivePoint = false;
    //check that data isn't modified
    noDetails.getNonTransientData(data);
    ASSERT_FALSE(data.m_containsNonTransientData);
    ASSERT_FALSE(data.m_isAtVirtualLivePoint);
    //restore and get, check it has no impact
    noDetails.restoreNonTransientData(data);
    noDetails.getNonTransientData(data);
    ASSERT_FALSE(data.m_containsNonTransientData);
    ASSERT_FALSE(data.m_isAtVirtualLivePoint);

    ASSERT_TRUE(noDetails.handleDeliveryModeChanged(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_PAUSED));
}


TEST_F(AssetDetailTest, checkSubChannelOrder ) {

    ABR_SUBCHANNEL_DETAIL detail[] = {
        { true, 40, 0, 0},
        { true, 10, 0, 0},
        { true, 60, 0, 0},
        { true, 80, 0, 0},
        { true, 20, 0, 0},
        { true, 5, 0, 0}
    };

    AssetDetailStub noDetails(true);
    ASSERT_TRUE(noDetails.getSubchannelDetails().empty());
    porting::vector<ABR_SUBCHANNEL_DETAIL> details = porting::vector<ABR_SUBCHANNEL_DETAIL>(detail,detail+6);
    noDetails.setSubchannelDetails(details);
    porting::vector<ABR_SUBCHANNEL_DETAIL> orderd_details = noDetails.getSubchannelDetails();
    unsigned long rates[] = {5,10,20,40,60,80};
    int i = 0;
    for(porting::vector<ABR_SUBCHANNEL_DETAIL>::iterator it = orderd_details.begin();
        it < orderd_details.end();
        ++it,++i) {
        ASSERT_LT(i,6);
        EXPECT_EQ(it->_bitrate,rates[i]);
    }

}


}
