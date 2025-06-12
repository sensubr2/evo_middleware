
#include "StringOverlay.h"
#include "StringOverlayTest.h"

namespace abr{

StringOverlayTest::StringOverlayTest() : 
    noComma("bobDave"),
    noCommaSo(noComma.c_str(), noComma.length()),
    comma("bob,Dave"),
    commaSo(comma.c_str(), comma.length()),
    commaQuote("\"bob,Dave\""),
    commaQuoteSo(commaQuote.c_str(), commaQuote.length()),
    realLifeExample("VIDEO=\"test\",CODECS=\"mp4a.40.2, avc1.4d401e\",AUDIO=\"main\""),
    realLifeExampleSo(realLifeExample.c_str(), realLifeExample.length()),
    absoluteUrl("http://a/b/c/d;p?q#s"),
    absoluteUrlSo(absoluteUrl.c_str(), absoluteUrl.length())
{
}

TEST_F(StringOverlayTest, testFind){

    const char* retVal = noCommaSo.find(',');
    EXPECT_EQ(noCommaSo.end(),retVal);

    retVal = commaSo.find(',');
    EXPECT_EQ(',',*retVal);

    retVal = commaQuoteSo.find(',');
    EXPECT_EQ(',',*retVal);

    const char* startPoint = realLifeExampleSo.begin();
    int tokensFound = 0;
    while (startPoint != realLifeExampleSo.end()) {
        ++startPoint;
        startPoint = realLifeExampleSo.find(',', startPoint);
        ++tokensFound;
    }
    EXPECT_EQ(4, tokensFound);
}

TEST_F(StringOverlayTest, testFindStr){

    const char* retVal = noCommaSo.find("Bob");
    EXPECT_EQ(noCommaSo.end(),retVal);
    retVal = noCommaSo.find("bob");
    EXPECT_EQ(noCommaSo.begin(),retVal);
    retVal = noCommaSo.find("David");
    EXPECT_EQ(noCommaSo.end(),retVal);

    retVal = commaSo.find("Dave");
    EXPECT_EQ('D', *retVal);

    retVal = commaQuoteSo.find("Dave");
    EXPECT_EQ('D', *retVal);

    retVal = realLifeExampleSo.find("CODECS=");
    EXPECT_EQ('C', *retVal);
    retVal = realLifeExampleSo.find("CODECX=");
    EXPECT_EQ(realLifeExampleSo.end(), retVal);
}

TEST_F(StringOverlayTest, testFindOutsideQuotes) {

    const char* retVal = noCommaSo.findOutsideQuotes(',');
    EXPECT_EQ(noCommaSo.end(),retVal);

    retVal = commaSo.findOutsideQuotes(',');
    EXPECT_EQ(',',*retVal);

    retVal = commaQuoteSo.findOutsideQuotes(',');
    EXPECT_EQ(commaQuoteSo.end(),retVal);

    const char* startPoint = realLifeExampleSo.begin();
    int tokensFound = 0;
    while (startPoint != realLifeExampleSo.end()) {
        ++startPoint;
        startPoint = realLifeExampleSo.findOutsideQuotes(',', startPoint);
        ++tokensFound;
    }
    EXPECT_EQ(3, tokensFound);

}

TEST_F(StringOverlayTest, testRemovePrefixandSuffix) {

    absoluteUrlSo.remove_prefix(7);
    EXPECT_EQ(absoluteUrlSo.str(), "a/b/c/d;p?q#s");
    absoluteUrlSo.remove_suffix(2);
    EXPECT_EQ(absoluteUrlSo.str(), "a/b/c/d;p?q");
    //Now request to remove beyond size of the string
    absoluteUrlSo.remove_prefix(100);
    EXPECT_EQ(absoluteUrlSo.str(), "");
}

}

