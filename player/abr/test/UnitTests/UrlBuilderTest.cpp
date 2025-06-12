/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "UrlBuilderTest.h"
#include "GtestHelper.h"

#include <fstream>

namespace abr {

// Test that new redirection details are added and removed correctly
TEST_F(UrlBuilderTest, testSetRedirectionDetails) {
    m_urlBuilder.clearMap();

    porting::string base1 = "http://base1/";
    porting::string base2 = "http://base2/";
    porting::string base3 = "http://base3/";

    porting::string filename1 = "filename1";
    porting::string filename2 = "filename2";
    porting::string filename3 = "filename3";

    porting::string output, expected;

    // A redirection entry is added to the map and used in the getRedirectedUrl() method.
    m_urlBuilder.setRedirectionDetails(base1 + filename1, base2 + filename2);

    output = m_urlBuilder.getRedirectedUrl(base1 + filename1, "", base1 + filename1, true);
    expected = base2 + filename2;
    EXPECT_EQ(expected, output);


    // Existing map entry is changed.
    m_urlBuilder.setRedirectionDetails(base1 + filename1, base3 + filename3);

    output = m_urlBuilder.getRedirectedUrl(base1 + filename1, "", base1 + filename1, true);
    expected = base3 + filename3;
    EXPECT_EQ(expected, output);


    // Existing map entry is removed.
    m_urlBuilder.setRedirectionDetails(base1 + filename1, ""); // the second parameter is empty to indicate that we want to delete an entry.

    output = m_urlBuilder.getRedirectedUrl(base1 + filename1, "", base1 + filename1, true);
    expected = base1 + filename1; // the redirection entry was not found
    EXPECT_EQ(expected, output);
}


// Test the getRedirectedUrl() method
TEST_F(UrlBuilderTest, testGetRedirectedUrl) {
    m_urlBuilder.clearMap();

    porting::string output, expected;

    //Redirection map "http://base/content1/master_A.m3u8" -> "http://redirect/content2/master_B.m3u8"

    porting::string base1 = "http://base/content1/";
    porting::string base2 = "http://redirect/content2/";

    porting::string masterA = "master_A.m3u8";
    porting::string masterB = "master_B.m3u8";

    m_urlBuilder.setRedirectionDetails(base1 + masterA, base2 + masterB);


    // getRedirectedUrl("http://base/content1/master_A.m3u8", "", "http://base/content1/master_A.m3u8", true) returns "http://redirect/content2/master_B.m3u8"
    output = m_urlBuilder.getRedirectedUrl(base1 + masterA, "", base1 + masterA, true);
    expected = base2 + masterB; 
    EXPECT_EQ(expected, output);

    // getRedirectedUrl("http://base/content1/HLS1/sub1.m3u8", "http://base/content1/master_A.m3u8", "HLS1/sub1.m3u8", true) returns "http://redirect/content2/HLS1/sub1.m3u8"
    output = m_urlBuilder.getRedirectedUrl(base1 + "HLS1/sub1.m3u8", base1 + masterA, "HLS1/sub1.m3u8", true);
    expected = base2 + "HLS1/sub1.m3u8"; 
    EXPECT_EQ(expected, output);

    // getRedirectedUrl("http://base/content1/HLS1/1.ts", "http://base/content1/HLS1/sub1.m3u8", "1.ts", false) returns "http://redirect/content2/HLS1/1.ts"
    output = m_urlBuilder.getRedirectedUrl(base1 + "HLS1/1.ts", base1 + "HLS1/sub1.m3u8", "1.ts", false);
    expected = base2 + "HLS1/1.ts"; 
    EXPECT_EQ(expected, output);


    // Redirection map "http://base/content1/HLS1/sub1.m3u8" -> "http://redirect/content2/HLS1/sub1.m3u8"

    m_urlBuilder.clearMap();

    porting::string master = "master.m3u8";

    m_urlBuilder.setRedirectionDetails(base1 + "HLS1/sub1.m3u8", base2 + "HLS1/sub1.m3u8");

    // getRedirectedUrl("http://base/content1/master.m3u8", "", "http://base/content1/master.m3u8", true) returns "http://base/content1/master.m3u8"
    output = m_urlBuilder.getRedirectedUrl(base1 + master, "",  base1 + master, true);
    expected = base1 + master; 
    EXPECT_EQ(expected, output);

    // getRedirectedUrl("http://base/content1/HLS1/sub1.m3u8", "http://base/content1/master.m3u8", "HLS1/sub1.m3u8", true) returns "http://redirect/content2/HLS1/sub1.m3u8"
    output = m_urlBuilder.getRedirectedUrl(base1 + "HLS1/sub1.m3u8", base1 + master, "HLS1/sub1.m3u8", true);
    expected = base2 + "HLS1/sub1.m3u8"; 
    EXPECT_EQ(expected, output);

    // getRedirectedUrl("http://base/content1/HLS1/1.ts", "http://base/content1/HLS1/sub1.m3u8", "1.ts", false) returns "http://redirect/content2/HLS1/1.ts"
    output = m_urlBuilder.getRedirectedUrl(base1 + "HLS1/1.ts", base1 + "HLS1/sub1.m3u8", "1.ts", false);
    expected = base2 + "HLS1/1.ts"; 
    EXPECT_EQ(expected, output);
}

} // namespace abr

