/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "gtest/gtest.h"
#include "GtestHelper.h"

#include "ResponseHandler.h"

#include "TestUrlBuilder.h"

namespace abr {

class ResponseHandlerTest : public ::testing::Test {
public:
    ResponseHandlerTest();
    ~ResponseHandlerTest();
protected:
    ResponseHandler m_handler;
};

ResponseHandlerTest::ResponseHandlerTest() : m_handler(10) {
}
ResponseHandlerTest::~ResponseHandlerTest() {
}

// structure for testing redirection
struct TestData
{
    porting::string originalChannel;
    porting::string originalMasterPlaylist;

    porting::string locationHeaderValue;

    porting::string newChannel;
    porting::string newMasterPlaylist;

    porting::string subchannelPlaylist;
};

void testRedirection(ResponseHandler& handler, const TestData& data) {
    // get new UrlBuilder
    handler.initialiseUrlBuilder(NULL);

    UriPair masterTarget = make_pair(Uri(data.originalChannel + data.originalMasterPlaylist), Uri());
    UriRedirection masterState;
    EXPECT_EQ(0, masterState.m_redirectionCounter);
    EXPECT_EQ(Ok, handler.getRedirectedUrl(masterTarget, "", true, masterState));
    EXPECT_EQ(masterState.m_sourceUri, static_cast<const porting::string&>(masterTarget.absoluteUri));
    EXPECT_EQ(masterState.m_tokenisedUri, static_cast<const porting::string&>(masterTarget.absoluteUri)); // no redirection yet

    // redirect here
    EXPECT_EQ(true, handler.handleRedirectionResponse(masterState, data.locationHeaderValue));
    EXPECT_EQ(masterState.m_sourceUri, static_cast<const porting::string&>(masterTarget.absoluteUri));
    EXPECT_EQ(masterState.m_tokenisedUri, data.newChannel + data.newMasterPlaylist); // redirected
    EXPECT_EQ(1, masterState.m_redirectionCounter); // redirect recorded

    // finalise redirection
    handler.documentTransferComplete(masterState);

    // child request, uses original master playlist name as parent
    UriPair childTarget = make_pair(Uri(data.originalChannel + data.subchannelPlaylist), Uri(data.subchannelPlaylist));
    UriRedirection childState;
    EXPECT_EQ(Ok, handler.getRedirectedUrl(childTarget, data.originalChannel + data.originalMasterPlaylist, true, childState));

    EXPECT_EQ(childState.m_sourceUri, static_cast<const porting::string&>(childTarget.absoluteUri));
    EXPECT_EQ(childState.m_tokenisedUri, data.newChannel + data.subchannelPlaylist); // subchannel follows redirection of master
    EXPECT_EQ(0, childState.m_redirectionCounter); // doesn't count as a separate redirect
}

/// Location has absolute url, redirects to different host
TEST_F(ResponseHandlerTest, SimpleRedirect) {

    TestData data;
    data.originalChannel = "http://unittest.example.com/channel/";
    data.originalMasterPlaylist = "master.m3u8";

    data.newChannel = "http://unittest2.example.com/channel2/";
    data.newMasterPlaylist = "main.m3u8";

    data.locationHeaderValue = data.newChannel + data.newMasterPlaylist;

    data.subchannelPlaylist = "subchannel/playlist.m3u8";

    testRedirection(m_handler, data);
}

/// Location Url is absolute on same host
TEST_F(ResponseHandlerTest, SameHostRedirect) {

    TestData data;
    data.originalChannel = "http://unittest.example.com/channel/";
    data.originalMasterPlaylist = "master.m3u8";

    data.newChannel = "http://unittest.example.com/channel2/";
    data.newMasterPlaylist = "main.m3u8";

    data.locationHeaderValue = porting::string("/channel2/") + data.newMasterPlaylist;

    data.subchannelPlaylist = "subchannel/playlist.m3u8";

    testRedirection(m_handler, data);
}

/// Location Url is relative to original url
TEST_F(ResponseHandlerTest, RelativeRedirect) {

    TestData data;
    data.originalChannel = "http://unittest.example.com/channel/";
    data.originalMasterPlaylist = "master.m3u8";

    data.newChannel = data.originalChannel;
    data.newMasterPlaylist = "main.m3u8";

    data.locationHeaderValue = data.newMasterPlaylist;

    data.subchannelPlaylist = "subchannel/playlist.m3u8";

    testRedirection(m_handler, data);
}

TEST_F(ResponseHandlerTest, RedirectedUri) {
    // get new UrlBuilder
    m_handler.initialiseUrlBuilder(NULL);

    UriRedirection testUri;
    testUri.m_redirectedUri = "://schema/old";
    EXPECT_TRUE(m_handler.handleRedirectionResponse(testUri, "/new"));
    EXPECT_TRUE(testUri.m_redirectedUri.compare("://schema/new") == 0);

    testUri.m_redirectedUri = "://schema";
    EXPECT_TRUE(m_handler.handleRedirectionResponse(testUri, "/new"));
    EXPECT_TRUE(testUri.m_redirectedUri.compare("://schema/new") == 0);

    testUri.m_redirectedUri = "old";
    EXPECT_FALSE(m_handler.handleRedirectionResponse(testUri, "/new"));
    EXPECT_TRUE(testUri.m_redirectedUri.compare("old") == 0);

    testUri.m_redirectedUri = "o/ld";
    EXPECT_FALSE(m_handler.handleRedirectionResponse(testUri, "/new"));
    EXPECT_TRUE(testUri.m_redirectedUri.compare("o/ld") == 0);

    // ------- No slash in new uri -------

    testUri.m_redirectedUri = "://schema/old";
    EXPECT_TRUE(m_handler.handleRedirectionResponse(testUri, "new"));
    EXPECT_TRUE(testUri.m_redirectedUri.compare("://schema/new") == 0);

    testUri.m_redirectedUri = "schema/old";
    EXPECT_FALSE(m_handler.handleRedirectionResponse(testUri, "new"));
    EXPECT_TRUE(testUri.m_redirectedUri.compare("schema/old") == 0);

    testUri.m_redirectedUri = "/old";
    EXPECT_FALSE(m_handler.handleRedirectionResponse(testUri, "new"));
    EXPECT_TRUE(testUri.m_redirectedUri.compare("/old") == 0);

    testUri.m_redirectedUri = "old";
    EXPECT_FALSE(m_handler.handleRedirectionResponse(testUri, "new"));
    EXPECT_TRUE(testUri.m_redirectedUri.compare("old") == 0);

    // ----- New url with schema -----

    testUri.m_redirectionCounter = 0; // Carry on

    testUri.m_redirectedUri = "://schema/old";
    EXPECT_TRUE(m_handler.handleRedirectionResponse(testUri, "://newschema/new"));
    EXPECT_TRUE(testUri.m_redirectedUri.compare("://newschema/new") == 0);

    testUri.m_redirectedUri = "schema/old";
    EXPECT_TRUE(m_handler.handleRedirectionResponse(testUri, "://newschema/new"));
    EXPECT_TRUE(testUri.m_redirectedUri.compare("://newschema/new") == 0);

    testUri.m_redirectedUri = "/old";
    EXPECT_TRUE(m_handler.handleRedirectionResponse(testUri, "://newschema/new"));
    EXPECT_TRUE(testUri.m_redirectedUri.compare("://newschema/new") == 0);

    testUri.m_redirectedUri = "old";
    EXPECT_TRUE(m_handler.handleRedirectionResponse(testUri, "://newschema/new"));
    EXPECT_TRUE(testUri.m_redirectedUri.compare("://newschema/new") == 0);
}

/// UriRedirection state has too many redirects recorded
TEST_F(ResponseHandlerTest, RedirectionLoopsTriggerErrors) {

    TestData data;
    data.originalChannel = "http://unittest.example.com/channel/";
    data.originalMasterPlaylist = "master.m3u8";

    data.newChannel = "http://unittest2.example.com/channel2/";
    data.newMasterPlaylist = "main.m3u8";

    data.locationHeaderValue = data.newChannel + data.newMasterPlaylist;

    // get new UrlBuilder
    m_handler.initialiseUrlBuilder(NULL);

    UriPair masterTarget = make_pair(Uri(data.originalChannel + data.originalMasterPlaylist), Uri());
    UriRedirection masterState;
    masterState.m_redirectionCounter = 999; // too many redirects
    EXPECT_EQ(Ok, m_handler.getRedirectedUrl(masterTarget, "", true, masterState));
    EXPECT_EQ(masterState.m_sourceUri, static_cast<const porting::string&>(masterTarget.absoluteUri));
    EXPECT_EQ(masterState.m_tokenisedUri, static_cast<const porting::string&>(masterTarget.absoluteUri)); // no redirection yet

    // redirect fails due to number of previous redirects
    EXPECT_FALSE(m_handler.handleRedirectionResponse(masterState, data.locationHeaderValue));
}

/// Use CDN tokens in with redirection
TEST_F(ResponseHandlerTest, CdnRedirect) {

    const porting::string base = "http://unittest";
    const porting::string base2 = "http://cdntest";
    const porting::string token = "?token";
    const porting::string token2 = "?token2";

    const porting::string originalChannel = "/channel/";
    const porting::string newChannel = "http://unittest2.example.com/channel2/";

    const porting::string masterPlaylist = "master.m3u8";
    const porting::string subchannelPlaylist = "subchannel/playlist.m3u8";

    TestUrlBuilder::Helper helper;
    helper.builder->changeBaseAndToken(base, token);

    // get new UrlBuilder using helper
    m_handler.initialiseUrlBuilder(NULL);

    UriPair masterTarget = make_pair(Uri(originalChannel + masterPlaylist), Uri());
    UriRedirection masterState;
    EXPECT_EQ(StateChanged, m_handler.getRedirectedUrl(masterTarget, "", true, masterState));
    EXPECT_EQ(Ok, m_handler.getRedirectedUrl(masterTarget, "", true, masterState));
    EXPECT_EQ(masterState.m_sourceUri, base + originalChannel + masterPlaylist);
    EXPECT_EQ(masterState.m_redirectedUri, base + originalChannel + masterPlaylist);
    EXPECT_EQ(masterState.m_tokenisedUri, base + originalChannel + masterPlaylist + token); // no redirection yet

    // redirect here
    EXPECT_TRUE(m_handler.handleRedirectionResponse(masterState, newChannel + masterPlaylist));
    EXPECT_EQ(masterState.m_sourceUri, base + originalChannel + masterPlaylist);
    EXPECT_EQ(masterState.m_redirectedUri, newChannel + masterPlaylist);
    EXPECT_EQ(masterState.m_tokenisedUri, newChannel + masterPlaylist + token); // redirected

    // finalise redirection
    m_handler.documentTransferComplete(masterState);

    // child request
    UriPair childTarget = make_pair(Uri(originalChannel + subchannelPlaylist), Uri(subchannelPlaylist));
    UriRedirection childState;
    EXPECT_EQ(Ok, m_handler.getRedirectedUrl(childTarget, originalChannel + masterPlaylist, true, childState));

    EXPECT_EQ(childState.m_sourceUri, base + originalChannel + subchannelPlaylist);
    EXPECT_EQ(childState.m_redirectedUri, newChannel + subchannelPlaylist);
    EXPECT_EQ(childState.m_tokenisedUri, newChannel + subchannelPlaylist + token); // subchannel follows redirection of master

    m_handler.documentTransferComplete(childState);

    // change UrlBuilder state
    helper.builder->changeBaseAndToken(base2, token2);
    EXPECT_EQ(StateChanged, m_handler.getRedirectedUrl(childTarget, originalChannel + masterPlaylist, true, childState));
    m_handler.resetRedirectionState();
    EXPECT_EQ(Ok, m_handler.getRedirectedUrl(childTarget, originalChannel + masterPlaylist, true, childState));

    EXPECT_EQ(childState.m_sourceUri, base2 + originalChannel + subchannelPlaylist);
    EXPECT_EQ(childState.m_redirectedUri, base2 + originalChannel + subchannelPlaylist);
    EXPECT_EQ(childState.m_tokenisedUri, base2 + originalChannel + subchannelPlaylist + token2); // subchannel follows redirection of master

}

}
