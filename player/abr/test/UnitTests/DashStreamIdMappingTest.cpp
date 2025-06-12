#include "DashStreamIdMappingTest.h"

#include "AbrCommon.h"
#include <DashMPD.h>

namespace abr {
namespace dash {

struct TestAdaptationSetId {
    porting::string m_id;
    porting::string m_contentType;
    porting::string m_lang;
    porting::string m_codec;
    uint32_t        m_flags;
    TestAdaptationSetId(porting::string id,
                        porting::string contentType,
                        porting::string lang,
                        porting::string codec,
                        uint32_t flags)
        : m_id(id), m_contentType(contentType), m_lang(lang), m_codec(codec), m_flags(flags) {}

    DashAdaptationSetID mkAsId();
};

typedef porting::vector<porting::pair<TestAdaptationSetId, unsigned short> >::iterator TestStreamIterator;

DashAdaptationSetID TestAdaptationSetId::mkAsId() {
    DashAdaptationSetID asid;
    asid.m_codec = m_codec;
    asid.m_contentType = m_contentType;
    asid.m_lang = m_lang;
    asid.m_id = m_id;
    asid.m_flags = m_flags;
    return asid;
};

// Loads mapper with or without reference first pass map (refMap) with streams specified by 
// collection from b to e of (TestAdaptationSetId, index). The index entry can be optionally
// (if check=true) verified against the index returned by addAdaptationSet().
void loadMapWithReference(DashStreamIdMap &mapper, porting::string periodId, DashStreamIdMap *refMap,
                          TestStreamIterator b, TestStreamIterator e, bool check=false) {
    for(TestStreamIterator stream = b; stream != e; stream++) {
        DashAdaptationSetID asid = stream->first.mkAsId();
        DashAdaptationSetKey key(asid);
        unsigned short index = mapper.addAdaptationSet(key, periodId, refMap);
        if (check) {
            EXPECT_EQ(index, stream->second);
        }
    }
};

// Test for fourCC trimming, basic mapping.
TEST_F(DashStreamIdMappingTest, testAddToEmpty) {
    porting::vector<porting::pair<TestAdaptationSetId, unsigned short> > streams =
        porting::list_of<porting::pair<TestAdaptationSetId, unsigned short> >
        (porting::make_pair(TestAdaptationSetId("as1", "text",  "eng", "stpp",        0x200), 0))
        (porting::make_pair(TestAdaptationSetId("as2", "ttml",  "may", "stpp",        0x200), 1))
        (porting::make_pair(TestAdaptationSetId("as3", "audio", "eng", "mp4a.40.2",   0x200), 2))
        (porting::make_pair(TestAdaptationSetId("as4", "audio", "eng", "ac-3",        0x200), 3))
        (porting::make_pair(TestAdaptationSetId("as5", "audio", "may", "mp4a.20.6",   0x200), 4))
        (porting::make_pair(TestAdaptationSetId("as6", "video", "",    "avc1.64001D", 0x200), 5))
        ;
    DashStreamIdMap mapper;
    loadMapWithReference(mapper, "__period1", NULL, streams.begin(), streams.end(), true);
}

// Test for 'stable' id mapping as new period's adaptation sets are mapped.
TEST_F(DashStreamIdMappingTest, testPeriodChangeSimple) {
    porting::vector<porting::pair<TestAdaptationSetId, unsigned short> > streamsP1 =
        porting::list_of<porting::pair<TestAdaptationSetId, unsigned short> >
        (porting::make_pair(TestAdaptationSetId("as1", "text",  "eng", "stpp",        0x200), 0))
        (porting::make_pair(TestAdaptationSetId("as2", "ttml",  "may", "stpp",        0x200), 1))
        (porting::make_pair(TestAdaptationSetId("as3", "audio", "eng", "mp4a.40.2",   0x200), 2))
        (porting::make_pair(TestAdaptationSetId("as4", "audio", "eng", "ac-3",        0x200), 3))
        (porting::make_pair(TestAdaptationSetId("as5", "audio", "may", "mp4a.20.6",   0x200), 4))
        (porting::make_pair(TestAdaptationSetId("as6", "video", "",    "avc1.64001D", 0x200), 5))
        ;

    porting::vector<porting::pair<TestAdaptationSetId, unsigned short> > streamsP2 =
        porting::list_of<porting::pair<TestAdaptationSetId, unsigned short> >
        (porting::make_pair(TestAdaptationSetId("1", "video", "",    "avc1.42002c", 0x200), 5))
        (porting::make_pair(TestAdaptationSetId("2", "audio", "eng", "mp4a.20.2",   0x200), 2))
        (porting::make_pair(TestAdaptationSetId("3", "audio", "may", "mp4a.40.6",   0x200), 4))
        (porting::make_pair(TestAdaptationSetId("4", "audio", "eng", "ac-3",        0x200), 3))
        (porting::make_pair(TestAdaptationSetId("5", "ttml",  "may", "stpp",        0x200), 1))
        (porting::make_pair(TestAdaptationSetId("6", "text",  "eng", "stpp",        0x200), 0))
        ;

    DashStreamIdMap mapper;
    loadMapWithReference(mapper, "__period1", NULL, streamsP1.begin(), streamsP1.end(), true);

    // New Period stream info overwrites the map.
    loadMapWithReference(mapper, "__period2", NULL, streamsP2.begin(), streamsP2.end(), true);
}

// When upcoming period has fewer adaptation sets.
TEST_F(DashStreamIdMappingTest, testPeriodChangeHighToLowStreamCount) {
    porting::vector<porting::pair<TestAdaptationSetId, unsigned short> > streamsP1 =
        porting::list_of<porting::pair<TestAdaptationSetId, unsigned short> >
        (porting::make_pair(TestAdaptationSetId("as1", "text",  "eng", "stpp",        0x200), 0))
        (porting::make_pair(TestAdaptationSetId("as2", "ttml",  "may", "stpp",        0x200), 1))
        (porting::make_pair(TestAdaptationSetId("as3", "audio", "eng", "mp4a.40.2",   0x200), 2))
        (porting::make_pair(TestAdaptationSetId("as4", "audio", "eng", "ac-3",        0x200), 3))
        (porting::make_pair(TestAdaptationSetId("as5", "audio", "may", "mp4a.20.6",   0x200), 4))
        (porting::make_pair(TestAdaptationSetId("as6", "video", "",    "avc1.64001D", 0x200), 5))
        ;

    porting::vector<porting::pair<TestAdaptationSetId, unsigned short> > streamsP2 =
        porting::list_of<porting::pair<TestAdaptationSetId, unsigned short> >
        (porting::make_pair(TestAdaptationSetId("1", "video", "",    "avc1.42002c", 0x200), 5))
        (porting::make_pair(TestAdaptationSetId("2", "audio", "eng", "mp4a.20.2",   0x200), 2))
        (porting::make_pair(TestAdaptationSetId("5", "ttml",  "may", "stpp",        0x200), 1))
        ;

    DashStreamIdMap mapper;
    loadMapWithReference(mapper, "__period1", NULL, streamsP1.begin(), streamsP1.end(), true);

    // New Period stream info overwrites the map.
    loadMapWithReference(mapper, "__period2", NULL, streamsP2.begin(), streamsP2.end(), true);

    // Make forward map with new period as basis, the stale stream entries should not be counted.
    mapper.makeStreamIdToKeyMap("__period2");
    EXPECT_EQ(mapper.m_idToKey.size(), (size_t)3);
}

TEST_F(DashStreamIdMappingTest, testPeriodChangeFlagCollapse) {
    porting::vector<porting::pair<TestAdaptationSetId, unsigned short> > streamsP1 =
        porting::list_of<porting::pair<TestAdaptationSetId, unsigned short> >
        (porting::make_pair(TestAdaptationSetId("as3", "audio", "eng", "mp4a.40.2",   0x200), 0))
        (porting::make_pair(TestAdaptationSetId("as4", "audio", "eng", "ac-3",        0x200), 1))
        (porting::make_pair(TestAdaptationSetId("as5", "audio", "may", "mp4a.20.6",   0x200), 2))
        ;

    porting::vector<porting::pair<TestAdaptationSetId, unsigned short> > streamsP2 =
        porting::list_of<porting::pair<TestAdaptationSetId, unsigned short> >
        // This replaces the existing stream with (flags = 0x200) - There is no stream in new period
        // with flags = 0x200 that we should prevent this pigeon-hole-ing.
        (porting::make_pair(TestAdaptationSetId("2", "audio", "eng", "mp4a.20.2",   0x0),   0))
        (porting::make_pair(TestAdaptationSetId("4", "audio", "may", "mp4a.40.6",   0x200), 2))
        (porting::make_pair(TestAdaptationSetId("5", "audio", "eng", "ac-3",        0x200), 1))
        ;

    DashStreamIdMap mapper, refMap;
    loadMapWithReference(mapper, "__period1", NULL, streamsP1.begin(), streamsP1.end(), true);

    // Load first pass map.
    loadMapWithReference(refMap, "__period2", NULL, streamsP2.begin(), streamsP2.end(), false);

    // New Period stream info overwrites the map using first pass map to avoid folding adaptation sets
    // with non-exact flags when exact flag match might be coming available.
    loadMapWithReference(mapper, "__period2", &refMap, streamsP2.begin(), streamsP2.end(), true);
}

TEST_F(DashStreamIdMappingTest, testPeriodChangeFlagCollapseAvoidance) {
    porting::vector<porting::pair<TestAdaptationSetId, unsigned short> > streamsP1 =
        porting::list_of<porting::pair<TestAdaptationSetId, unsigned short> >
        (porting::make_pair(TestAdaptationSetId("as3", "audio", "eng", "mp4a.40.2",   0x200), 0))
        (porting::make_pair(TestAdaptationSetId("as4", "audio", "eng", "ac-3",        0x200), 1))
        (porting::make_pair(TestAdaptationSetId("as5", "audio", "may", "mp4a.20.6",   0x200), 2))
        ;

    porting::vector<porting::pair<TestAdaptationSetId, unsigned short> > streamsP2 =
        porting::list_of<porting::pair<TestAdaptationSetId, unsigned short> >
        // Folding of this (flags = 0x0) into existing index 0 (flags = 0x200) is avoided since there is
        // another stream with matching primary key but flags = 0x200 which should be placed at index 0.
        (porting::make_pair(TestAdaptationSetId("2", "audio", "eng", "mp4a.20.2",   0x0),   3))
        (porting::make_pair(TestAdaptationSetId("3", "audio", "eng", "mp4a.20.2",   0x200), 0))
        (porting::make_pair(TestAdaptationSetId("4", "audio", "may", "mp4a.40.6",   0x200), 2))
        (porting::make_pair(TestAdaptationSetId("5", "audio", "eng", "ac-3",        0x200), 1))
        ;

    DashStreamIdMap mapper, refMap;
    loadMapWithReference(mapper, "__period1", NULL, streamsP1.begin(), streamsP1.end(), true);

    // Load first pass map.
    loadMapWithReference(refMap, "__period2", NULL, streamsP2.begin(), streamsP2.end(), false);

    // New Period stream info overwrites the map using first pass map to avoid folding adaptation sets
    // with non-exact flags when exact flag match might be coming available.
    loadMapWithReference(mapper, "__period2", &refMap, streamsP2.begin(), streamsP2.end(), true);
}

TEST_F(DashStreamIdMappingTest, testAdditionWithOnlyAdaptationSetIdDBasedDiscrimination) {
    porting::vector<porting::pair<TestAdaptationSetId, unsigned short> > streams =
        porting::list_of<porting::pair<TestAdaptationSetId, unsigned short> >
        (porting::make_pair(TestAdaptationSetId("as3",       "audio", "eng", "mp4a.40.2",   0x200), 0))
        (porting::make_pair(TestAdaptationSetId("as4",       "audio", "eng", "ac-3",        0x200), 1))
        (porting::make_pair(TestAdaptationSetId("as4_other", "audio", "eng", "ac-3",        0x200), 2))
        (porting::make_pair(TestAdaptationSetId("as5",       "audio", "may", "mp4a.20.6",   0x200), 3))
        ;

    DashStreamIdMap mapper;
    loadMapWithReference(mapper, "__period1", NULL, streams.begin(), streams.end(), true);
}

} // namespace dash
} // namespace abr


