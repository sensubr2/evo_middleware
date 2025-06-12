// Copyright (c) 2019 Synamedia. All rights reserved.
#include "UriCombine.h"
#include "URICombineTest.h"
#include "GtestHelper.h"

namespace abr {

//This test case contains all the tests suggested RFC 3986 section 5.4.1
TEST_F(UriCombineTest, testNormalURICombine) {
    porting::string baseUrl("http://a/b/c/d;p?q#f");
    UriCombine uriCombine;
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl, "g:h"),     "g:h");
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl, "g"),       "http://a/b/c/g");
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl, "./g"),     "http://a/b/c/g");
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl, "g/"),      "http://a/b/c/g/");
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl, "/g"),      "http://a/g");
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl, "//g"),     "http://g");
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl, "?y"),      "http://a/b/c/d;p?y");
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl, "g?y"),     "http://a/b/c/g?y");
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl, "g?y/./x"), "http://a/b/c/g?y/./x");
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl, "#s"),      "http://a/b/c/d;p?q#s");
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl, "g#s"),     "http://a/b/c/g#s");
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl, "g#s/./x"), "http://a/b/c/g#s/./x");
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl, "g?y#s"),   "http://a/b/c/g?y#s");
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl, ";x"),      "http://a/b/c/d;x");
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl, "g;x"),     "http://a/b/c/g;x");
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl, "g;x?y#s"), "http://a/b/c/g;x?y#s");
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl, "."),       "http://a/b/c/");
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl, "./"),      "http://a/b/c/");
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl, ".."),      "http://a/b/");
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl, "../"),     "http://a/b/");
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl, "../g"),    "http://a/b/g");
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl, "../.."),   "http://a/");
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl, "../../"),  "http://a/");
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl, "../../g"), "http://a/g");
}

//This test case contains all the tests suggested RFC 3986 section 5.4.2
TEST_F(UriCombineTest, testAbnormalURICombine) {
    porting::string baseUrl("http://a/b/c/d;p?q#f");
    UriCombine uriCombine;
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl, ""),              "http://a/b/c/d;p?q#f");
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl, "../../../g"),    "http://a/../g");
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl, "../../../../g"), "http://a/../../g");
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl, "/./g"),          "http://a/./g");
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl, "/../g"),         "http://a/../g");
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl, "g."),            "http://a/b/c/g.");
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl, ".g"),            "http://a/b/c/.g");
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl, "g.."),           "http://a/b/c/g..");
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl, "..g"),           "http://a/b/c/..g");
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl, "./../g"),        "http://a/b/g");
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl, "./g/."),         "http://a/b/c/g/");
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl, "g/./h"),         "http://a/b/c/g/h");
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl, "g/../h"),        "http://a/b/c/h");

    porting::string baseUrl1("");
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl1, "http://a/b/c/d;p?q#f"), "http://a/b/c/d;p?q#f");

    // Based on field example.
    porting::string baseUrl2("http://95.91.188.206/wp/live.vtv-preprod.vodafone.de/100005156/vxfmt=dp/manifest.mpd?device_profile=DASH_HZN_NGRSSP_FULLHD");
    EXPECT_EQ(uriCombine.concatenateURIs(baseUrl2, "../vxfmt=dp,vxsid=6-1425029231413737806/manifest.mpd?start_time=2021-08-06T07:06:00Z"),
              "http://95.91.188.206/wp/live.vtv-preprod.vodafone.de/100005156/vxfmt=dp,vxsid=6-1425029231413737806/manifest.mpd?start_time=2021-08-06T07:06:00Z");

     // Valid 'scheme' for RHS URL - which becomes result of concatenate.
    EXPECT_EQ(uriCombine.concatenateURIs("ding/dong","h-.+tps://t.com/moneyfest.mpd"), "h-.+tps://t.com/moneyfest.mpd");

    // Invalid 'scheme' for RHS URL (gets placed as leaf item entirely)
    EXPECT_EQ(uriCombine.concatenateURIs("ding/dong","-.+tps://t.com/moneyfest.mpd"), "ding/-.+tps://t.com/moneyfest.mpd");
    EXPECT_EQ(uriCombine.concatenateURIs("ding/dong","http*://t.com/moneyfest.mpd"), "ding/http*://t.com/moneyfest.mpd");
}

}
