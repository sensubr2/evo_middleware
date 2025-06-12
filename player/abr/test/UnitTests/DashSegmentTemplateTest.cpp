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

#include "UtcTimeInstant.h"
#ifdef ABR_ENABLE_DASH_MPD_SUPPORT

#include "DashMPD.h"
#include "DashPeriod.h"
#include "DashAdaptationSet.h"
#include "PortableObjectsXML.h"
#include "DashSegmentTemplateTest.h"


namespace abr {

namespace dash {

DashSegmentTemplateTest::DashSegmentTemplateTest() {
    m_dashSegmentTemplate.m_timeline.resize(200);
    m_dashSegmentTemplate.m_timeline[123].duration = 802;
    m_dashSegmentTemplate.m_timeline[123].time = 98765;
    m_dashSegmentTemplate.m_initialization = "init.mp4";
}

void DashSegmentTemplateTest::setMedia(const porting::string &str) {
    m_dashSegmentTemplate.m_media = str;
}

void DashSegmentTemplateTest::setInitialization(const porting::string &str) {
    m_dashSegmentTemplate.m_initialization = str;
}

bool DashSegmentTemplateTest::areIdentifiersValid() {
    return m_dashSegmentTemplate.areIdentifiersValid(m_dashSegmentTemplate.m_media);
}

bool DashSegmentTemplateTest::isInitializationValid() {
    return m_dashSegmentTemplate.isInitializationValid(m_dashSegmentTemplate.m_initialization);
}

TEST_F(DashSegmentTemplateTest, testGenerateURI) {

    /************ TEST DATA **********************/

    
    abr::porting::string baseURL = "http://testurl";

    SegmentRequestInfo segmentRequestInfo;
    segmentRequestInfo.bandwidth = 1234567890123456LL;
    segmentRequestInfo.representationID = "TEST_REPRESENTATION_ID";
    segmentRequestInfo.segmentIndex = 123;

    // Key of map is the string to replace. Pair contains the replaced string and a boolean 
    // that shows if media has been identified as invalid in DashSegmentTemplate constructor
    porting::map<porting::string, porting::pair<porting::string, bool> > testData;
    testData["$$a$$$$b$$$$$$c"] = porting::make_pair<porting::string, bool>("http://testurl/$a$$b$$$c", true);
    testData["$RepresentationID$"] = porting::make_pair<porting::string, bool>("http://testurl/TEST_REPRESENTATION_ID", true);
    testData["$RepresentationID%010$"] = porting::make_pair<porting::string, bool>("", false); // not accepted format
    testData["$RepresentationID%0-2$"] = porting::make_pair<porting::string, bool>("", false); // not accepted format
    testData["$Number$"] = porting::make_pair<porting::string, bool>("http://testurl/124", true);
    testData["$Number%$"] = porting::make_pair<porting::string, bool>("", false); // not accepted as '0d' is missing
    testData["$Numberd$"] = porting::make_pair<porting::string, bool>("", false); // not accepted as '$0' is missing
    testData["$Number0$"] = porting::make_pair<porting::string, bool>("", false); // not accepted as '$d' is missing
    testData["$Number%0$"] = porting::make_pair<porting::string, bool>("", false); // not accepted as 'd' is missing
    testData["$Number%0d$"] = porting::make_pair<porting::string, bool>("http://testurl/124", true);
    testData["$Number%02d$"] = porting::make_pair<porting::string, bool>("http://testurl/124", true);
    testData["$Number%02$"] = porting::make_pair<porting::string, bool>("", false); // not accepted as 'd' is missing
    testData["$Number%010d$"] = porting::make_pair<porting::string, bool>("http://testurl/0000000124", true);
    testData["$Number%010d$.m4s"] = porting::make_pair<porting::string, bool>("http://testurl/0000000124.m4s", true);
    testData["$Number%06d$.m4s"] = porting::make_pair<porting::string, bool>("http://testurl/000124.m4s", true);
    testData["$Number%0-5d$.m4s"] = porting::make_pair<porting::string, bool>("", false); // not accepted
    testData["$Number%-5d$.m4s"] = porting::make_pair<porting::string, bool>("", false); // not accepted
    testData["$Number-5d$.m4s"] = porting::make_pair<porting::string, bool>("", false); // not accepted
    testData["$Number%-5$.m4s"] = porting::make_pair<porting::string, bool>("", false); // not accepted
    testData["$Number%01001d$.m4s"] = porting::make_pair<porting::string, bool>("", false); // we only accept until 1000 padding characters
    testData["$Bandwidth$"] = porting::make_pair<porting::string, bool>("http://testurl/1234567890123456", true);
    testData["$Bandwidth02d$"] = porting::make_pair<porting::string, bool>("", false); // not accepted as '%' is missing
    testData["$Bandwidth%2d$"] = porting::make_pair<porting::string, bool>("", false); // not accepted as '0' is missing
    testData["$Bandwidth%02$"] = porting::make_pair<porting::string, bool>("", false); // not accepted as 'd' is missing
    testData["$Bandwidth2d$"] = porting::make_pair<porting::string, bool>("", false); // not accepted as '%0' is missing
    testData["$Bandwidth2$"] = porting::make_pair<porting::string, bool>("", false); // not accepted as '%0d' is missing
    testData["$Bandwidth%0-2d$"] = porting::make_pair<porting::string, bool>("", false); // not accepted
    testData["$Bandwidth%01001d$.m4s"] = porting::make_pair<porting::string, bool>("", false); // we only accept until 1000 padding characters
    testData["$Time$"] = porting::make_pair<porting::string, bool>("http://testurl/98765", true);
    testData["$Time%010d$"] = porting::make_pair<porting::string, bool>("http://testurl/0000098765", true);
    testData["$Time%0-10d$"] = porting::make_pair<porting::string, bool>("", false); // not accepted
    testData["$Time%2d$"] = porting::make_pair<porting::string, bool>("", false); // not accepted as '0' is missing
    testData["$Time%02$"] = porting::make_pair<porting::string, bool>("", false); // not accepted as 'd' is missing
    testData["$Time2d$"] = porting::make_pair<porting::string, bool>("", false); // not accepted as '%0' is missing
    testData["$Time2$"] = porting::make_pair<porting::string, bool>("", false); // not accepted as '%0d' is missing
    testData["$Time%01001d$.m4s"] = porting::make_pair<porting::string, bool>("", false); // we only accept until 1000 padding characters
    testData["$RepresentationID$$Number$$Bandwidth$.mpd"] = porting::make_pair<porting::string, bool>("http://testurl/TEST_REPRESENTATION_ID1241234567890123456.mpd", true);
    testData["$RepresentationID$-$Bandwidth$-$Time$.mpd"] = porting::make_pair<porting::string, bool>("http://testurl/TEST_REPRESENTATION_ID-1234567890123456-98765.mpd", true);
    testData["$RepresentationID$-$Bandwidth$-$Number$-$Time$.mpd"] = porting::make_pair<porting::string, bool>("http://testurl/TEST_REPRESENTATION_ID-1234567890123456-124-98765.mpd", true);
    testData["Test$RepresentationID$$Number$$Bandwidth$Test.mpd"] = porting::make_pair<porting::string, bool>("http://testurl/TestTEST_REPRESENTATION_ID1241234567890123456Test.mpd", true);
    testData["Test/$RepresentationID$/$Number%010d$/$Bandwidth$/Test.mpd"] = porting::make_pair<porting::string, bool>("http://testurl/Test/TEST_REPRESENTATION_ID/0000000124/1234567890123456/Test.mpd", true);
    testData["RepresentationID$$Number$Bandwidth$.mpd"] = porting::make_pair<porting::string, bool>("http://testurl/RepresentationID$124Bandwidth$.mpd", true);
    testData["$$$RepresentationID$$Bandwidth$.mpd"] = porting::make_pair<porting::string, bool>("http://testurl/$TEST_REPRESENTATION_ID1234567890123456.mpd", true);
    testData["$RepresentationID$Bandwidth$.mpd"] = porting::make_pair<porting::string, bool>("", false);
    testData["RepresentationIDBandwidth.mpd"] = porting::make_pair<porting::string, bool>("http://testurl/RepresentationIDBandwidth.mpd", true);
    testData["RepresentationID$Bandwidth.mpd"] = porting::make_pair<porting::string, bool>("", false);
    testData[""] = porting::make_pair<porting::string, bool>("", false);
    testData["start$$Number"] = porting::make_pair<porting::string, bool>("http://testurl/start$Number", true);
    testData["$Number%00d$"] = porting::make_pair<porting::string, bool>("http://testurl/124", true);
    testData["$Time$-$Number%06d$.m4s"] = porting::make_pair<porting::string, bool>("http://testurl/98765-000124.m4s", true);
    testData["$Time%06d$-$Number$.m4s"] = porting::make_pair<porting::string, bool>("http://testurl/098765-124.m4s", true);
    testData["$Time%08d$-$Number%06d$.m4s"] = porting::make_pair<porting::string, bool>("http://testurl/00098765-000124.m4s", true);
    testData["$Number%0999d$"] = porting::make_pair<porting::string, bool>("http://testurl/000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000124", true);
    testData["$RepresentationID$_%26_init.mp4"] = porting::make_pair<porting::string, bool>("http://testurl/TEST_REPRESENTATION_ID_%26_init.mp4", true);//for issue of % in outside the template
    testData["$RepresentationID$_$Bandwidth$_%26_init.mp4"] = porting::make_pair<porting::string, bool>("http://testurl/TEST_REPRESENTATION_ID_1234567890123456_%26_init.mp4", true);
    testData["$RepresentationID$_$Bandwidth$_t10000000_init.mp4?device_profile=dash_cenc_nagra%26seg_size=2"] = porting::make_pair<porting::string, bool>("http://testurl/TEST_REPRESENTATION_ID_1234567890123456_t10000000_init.mp4?device_profile=dash_cenc_nagra%26seg_size=2", true);
    testData["$RepresentationID$_$Bandwidth$_t$Time$.mp4?device_profile=dash_cenc_nagra%26seg_size=2"] = porting::make_pair<porting::string, bool>("http://testurl/TEST_REPRESENTATION_ID_1234567890123456_t98765.mp4?device_profile=dash_cenc_nagra%26seg_size=2", true);
    testData["$RepresentationID$_$Bandwidth%016d$_$Time%010d$.mp4?device_profile=dash_cenc_nagra%26seg_size=2"] = porting::make_pair<porting::string, bool>("http://testurl/TEST_REPRESENTATION_ID_1234567890123456_0000098765.mp4?device_profile=dash_cenc_nagra%26seg_size=2", true);
    testData["$Bandwidth%017d$"] = porting::make_pair<porting::string, bool>("http://testurl/01234567890123456", true);
    testData["$RepresentationID$_$Bandwidth%016d$_t10000000_init.mp4?device_profile=dash_cenc_nagra%26seg_size=2"] = porting::make_pair<porting::string, bool>("http://testurl/TEST_REPRESENTATION_ID_1234567890123456_t10000000_init.mp4?device_profile=dash_cenc_nagra%26seg_size=2", true);
    testData["$RepresentationID$_$Bandwidth%016d$_t10000000_init.mp4?device_profile=dash_cenc_nagra%%%%%%26seg_size=2"] = porting::make_pair<porting::string, bool>("http://testurl/TEST_REPRESENTATION_ID_1234567890123456_t10000000_init.mp4?device_profile=dash_cenc_nagra%%%%%%26seg_size=2", true);
    testData["$RepresentationID$_$Bandwidth%016d$_t10000000_init.mp4?device_profile=dash_cenc_nagra26seg_size=2"] = porting::make_pair<porting::string, bool>("http://testurl/TEST_REPRESENTATION_ID_1234567890123456_t10000000_init.mp4?device_profile=dash_cenc_nagra26seg_size=2", true);
    testData["$RepresentationID$_%$Bandwidth%016d$%_t10000000_init.mp4?device_profile=dash_cenc_nagra%26seg_size=2"] = porting::make_pair<porting::string, bool>("http://testurl/TEST_REPRESENTATION_ID_%1234567890123456%_t10000000_init.mp4?device_profile=dash_cenc_nagra%26seg_size=2", true);
    testData["%$RepresentationID$%_%$Bandwidth%020d$%_t10000000_init%%%%%.mp4?device_profile%=%dash_cenc_nagra%seg_size=2"] = porting::make_pair<porting::string, bool>("http://testurl/%TEST_REPRESENTATION_ID%_%00001234567890123456%_t10000000_init%%%%%.mp4?device_profile%=%dash_cenc_nagra%seg_size=2", true);
    /*******************************************/

    for (porting::map<porting::string, porting::pair<porting::string, bool> >::iterator iter = testData.begin(); iter != testData.end(); ++iter) {
        setMedia(iter->first);
        // Compare segment URI
        {
            bool isValid = areIdentifiersValid();
            EXPECT_EQ(iter->second.second, isValid);
            if (isValid) {
                bool valid = false;
                abr::ByteRangeUri uri = m_dashSegmentTemplate.generateURI(segmentRequestInfo, valid);
                // generateURI returns relative path only so we need to set the absolute path using baseURL
                uri.setAbsoluteUri(Uri(UriCombine::concatenateURIs(baseURL, uri.getRelativeUri())));
                porting::string uriToCompare = uri.getAbsoluteUri().toString();
                EXPECT_STREQ(iter->second.first.c_str(), uriToCompare.c_str());
            }
        }
        // Compare initURI
        {
            abr::ByteRangeUri uri = m_dashSegmentTemplate.generateInitURI(segmentRequestInfo);
            uri.setAbsoluteUri(Uri(UriCombine::concatenateURIs(baseURL, uri.getRelativeUri())));
            porting::string uriToCompare = uri.getAbsoluteUri().toString();
            EXPECT_STREQ("http://testurl/init.mp4", uriToCompare.c_str());
        }
        // check if indexURI is empty
        {
            EXPECT_TRUE(m_dashSegmentTemplate.isIndexSegmentReady());
            abr::ByteRangeUri uri = m_dashSegmentTemplate.generateIndexURI(segmentRequestInfo);
            EXPECT_TRUE(uri.getRelativeUri().empty());
        }
        porting::shared_ptr< abr::porting::vector<char> > bulkData(new abr::porting::vector<char>());
        EXPECT_FALSE(m_dashSegmentTemplate.setIndexSegment(bulkData));
    }

    testData.clear();
    segmentRequestInfo.representationID = "$Number$";
    testData["Test$RepresentationID$/$Number$/$Bandwidth$Test.mpd"] = porting::make_pair<porting::string, bool>("http://testurl/Test$Number$/124/1234567890123456Test.mpd", true);
    setMedia("Test$RepresentationID$/$Number$/$Bandwidth$Test.mpd");
    bool valid = false;
    abr::ByteRangeUri uri = m_dashSegmentTemplate.generateURI(segmentRequestInfo, valid);
    uri.setAbsoluteUri(Uri(UriCombine::concatenateURIs(baseURL, uri.getRelativeUri())));
    EXPECT_EQ(testData.begin()->second.second, areIdentifiersValid());
    porting::string uriToCompare = uri.getAbsoluteUri().toString();
    EXPECT_STREQ(testData.begin()->second.first.c_str(), uriToCompare.c_str());
}

TEST_F(DashSegmentTemplateTest, testInitValues) {
    porting::string identifierStr("Test/$RepresentationID$/$Number%010d$/$Bandwidth$/Test.mpd");

    setInitialization("$RepresentationID$init.mp4");
    setMedia(identifierStr);
    EXPECT_TRUE(isInitializationValid());

    setInitialization("$Bandwidth$init.mp4");
    setMedia(identifierStr);
    EXPECT_TRUE(isInitializationValid());

    setInitialization("$Number$init.mp4");
    setMedia(identifierStr);
    EXPECT_FALSE(isInitializationValid());

    setInitialization("$Time$init.mp4");
    setMedia(identifierStr);
    EXPECT_FALSE(isInitializationValid());

    setInitialization("$RepresentationID$$Bandwidth$init.mp4");
    setMedia(identifierStr);
    EXPECT_TRUE(isInitializationValid());

    setInitialization("$RepresentationID$$Number$init.mp4");
    setMedia(identifierStr);
    EXPECT_FALSE(isInitializationValid());

    setInitialization("$Bandwidth$$Time$init.mp4");
    setMedia(identifierStr);
    EXPECT_FALSE(isInitializationValid());

    setInitialization("$Bandwidth$$Time$init.mp4");
    setMedia(identifierStr);
    EXPECT_FALSE(isInitializationValid());

    setInitialization("$Number$$Time$init.mp4");
    setMedia(identifierStr);
    EXPECT_FALSE(isInitializationValid());

    setInitialization("init.mp4");
    setMedia(identifierStr);
    EXPECT_TRUE(isInitializationValid());

    setInitialization("");
    setMedia(identifierStr);
    EXPECT_TRUE(isInitializationValid());
}

void testSegmentCount(porting::string mpd, uint64_t expectedSegCount)
{
    porting::XMLDocument xmlDoc;
    EXPECT_TRUE(xmlDoc.load(mpd));
    porting::XMLNode mpdNode = xmlDoc.findChild(constants::nodeNameMPD, constants::xmlns, porting::XmlNsCaseInsensitive);
    porting::XMLNode periodNode = mpdNode.findChild(constants::nodeNamePeriod, constants::xmlns, porting::XmlNsCaseInsensitive);
    DashMPD dashMPD("", 0);
    DashPeriod dashPeriod(dashMPD, periodNode, "0", 0, 0);
    EXPECT_EQ(DashSegmentTemplateTest::getSegmentCountFromInfo(dashPeriod.getSegmentInfo()), expectedSegCount);
}

TEST_F(DashSegmentTemplateTest, testSegmentCountRemainingDurationThreshold) {

    porting::string mpd_prefix("<?xml version=\"1.0\" encoding=\"utf-8\"?>"
        "<MPD xmlns=\"urn:mpeg:dash:schema:mpd:2011\" minBufferTime=\"PT5S\" type=\"static\" mediaPresentationDuration=\"PT0H9M54.00S\" profiles=\"urn:mpeg:dash:profile:isoff-on-demand:2011, http://dashif.org/guidelines/dash264\">"
    );
    porting::string mpd_suffix("<SegmentTemplate duration = \"6000\" initialization = \"$RepresentationID$/video/init.mp4\" media = \"$RepresentationID$_184201/segment_$Number$.m4s\" startNumber = \"0\" timescale = \"1000\" />"
        "</Period>"
        "</MPD>"
    );

    // Count smaller segment if remaining duration is greater than 50ms
    // expected segment count 21
    testSegmentCount(mpd_prefix + "<Period id=\"0\" duration=\"PT120.055S\">" + mpd_suffix, 21);

    // do not Count smaller segment if remaining duration is less than to 50ms
    // expected segment count 20
    testSegmentCount(mpd_prefix + "<Period id=\"0\" duration=\"PT120.030S\">" + mpd_suffix, 20);
}

TEST_F(DashSegmentTemplateTest, testFillerElementAddition) {
    using namespace porting;

    string mpdPrefix = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>"
       "<MPD xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\" xmlns:dolby=\"http://www.dolby.com/ns/online/DASH\" xmlns=\"urn:mpeg:dash:schema:mpd:2011\" profiles=\"urn:hbbtv:dash:profile:isoff-live:2012,urn:dvb:dash:profile:dvb-dash:2014,urn:mpeg:dash:profile:isoff-live:2011\" type=\"dynamic\" availabilityStartTime=\"1970-01-01T00:00:00.000Z\" publishTime=\"2024-02-07T08:19:05.073Z\" minimumUpdatePeriod=\"PT6.00S\" minBufferTime=\"PT8.00S\" timeShiftBufferDepth=\"PT60.00S\" suggestedPresentationDelay=\"PT10.00S\" maxSegmentDuration=\"PT8.00S\" xmlns:cenc=\"urn:mpeg:cenc:2013\" xmlns:mspr=\"urn:microsoft:playready\">"
       "<Period id=\"2024-02-07T08:16:07.233Z\" start=\"PT1707293767.233S\">"
       "<SegmentTemplate timescale=\"90000\" presentationTimeOffset=\"153656439050970\" availabilityTimeOffset=\"0\" startNumber=\"160673923\" media=\"$RepresentationID$-$Time$.mp4\" initialization=\"init_$RepresentationID$-init.mp4\">"
       "<SegmentTimeline>"
       "<S d=\"540000\" r=\"6\" t=\"153656449656598\" />"
       "<S d=\"540000\" r=\"0\" t=\"";
    // Adds a t value inbetween (in timescale units - 90000 * seconds.
    string mpdSuffix =
       "\" />"
       "</SegmentTimeline>"
       "</SegmentTemplate>"
       "</Period>"
       "</MPD>";

    vector<pair<uint64_t, uint64_t> > testcases =
        list_of<pair<uint64_t, uint64_t> >
        // 6s, 6s, 6s, 6s, 6s, 6s, 6s, <- 200ms ->, 6s : Too close to be worth adding filler. 200 is abritrary.
        (make_pair(153656449656598LL + (7 * 6 * 90000) + (200*90), 8))
        // 6s, 6s, 6s, 6s, 6s, 6s, 6s, <- 12000ms ->, 6s (From sample), this add a filler segment.
        (make_pair(153656454516598LL, 9));

    for (vector<pair<uint64_t, uint64_t> >::const_iterator test = testcases.begin(); test != testcases.end(); ++test) {
        XMLDocument xmlDoc;
        string mpd = mpdPrefix + lexical_cast<string>(test->first) + mpdSuffix;

        EXPECT_TRUE(xmlDoc.load(mpd));

        XMLNode mpdNode = xmlDoc.findChild(constants::nodeNameMPD, constants::xmlns, XmlNsCaseInsensitive);
        XMLNode periodNode = mpdNode.findChild(constants::nodeNamePeriod, constants::xmlns, XmlNsCaseInsensitive);

        DashMPD dashMPD("", 0);
        setMpdAssetType(dashMPD, ABR_ASSET_TYPE_LIVE);
        setMpdAvailabilityStartTime(dashMPD, UtcTimeInstant("1970-01-01T00:00:00.000Z"));
        setMpdLiveElapsedAvailabilityMs(dashMPD, UtcTimeInstant("2024-02-07T08:19:05.073Z")() -
                                                 UtcTimeInstant("1970-01-01T00:00:00.000Z")());

        DashPeriod dashPeriod(dashMPD, periodNode, "0", 0, 0);
        EXPECT_EQ(DashSegmentTemplateTest::getSegmentCountFromInfo(dashPeriod.getSegmentInfo()), test->second);
    }
}

}   // namespace dash

}   // namespace abr

#endif  // ABR_ENABLE_DASH_MPD_SUPPORT

