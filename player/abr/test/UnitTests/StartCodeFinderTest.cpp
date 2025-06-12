/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "GtestHelper.h"
#include "gtest/gtest.h"

#include "StartCodeFinder.h"

using namespace iso13818_1;

TEST(StartCodeFinderTest, StartCodeAtStartOfBuffer) {
    const unsigned char buffer[23] = { 
        0, 0, 1, 9, 9, 9, 9, 
        0, 0, 1, 8, 8, 8, 8, 
        0, 0, 0, 0, 0, 1, 7, 7, 7
    };
    const unsigned long bufferLen = sizeof(buffer);
    const unsigned char * const firstStartCode = buffer + 0;
    const unsigned char * const firstPayload = firstStartCode + 3;
    const unsigned char * const secondStartCode = buffer + 7;
    const unsigned char * const secondPayload = secondStartCode + 3;
    const unsigned char * const thirdStartCode = buffer + 14;
    const unsigned char * const thirdPayload = thirdStartCode + 6;
    //const unsigned char * const bufferEnd = buffer + bufferLen;
    // happy case
    {
        SCOPED_TRACE("StartCode Happy Case");
        StartCodeFinder finder;
        const unsigned char *searchStart = firstStartCode;
        unsigned long searchLen = bufferLen;
        unsigned long startCodeLen = 0;
        EXPECT_TRUE(finder.findNextStartCode(searchStart, searchLen, startCodeLen));
        EXPECT_EQ(reinterpret_cast<const void*>(firstPayload), reinterpret_cast<const void*>(searchStart));
        EXPECT_EQ(bufferLen - 3, searchLen);

        EXPECT_TRUE(finder.findNextStartCode(searchStart, searchLen, startCodeLen));
        EXPECT_EQ(reinterpret_cast<const void*>(secondPayload), reinterpret_cast<const void*>(searchStart));
        EXPECT_EQ(bufferLen - 7 - 3, searchLen);

        EXPECT_TRUE(finder.findNextStartCode(searchStart, searchLen, startCodeLen));
        EXPECT_EQ(reinterpret_cast<const void*>(thirdPayload), reinterpret_cast<const void*>(searchStart));
        EXPECT_EQ(bufferLen - 14 - 6, searchLen);

        EXPECT_FALSE(finder.findNextStartCode(searchStart, searchLen, startCodeLen));
        EXPECT_EQ(reinterpret_cast<const void*>(thirdPayload), reinterpret_cast<const void*>(searchStart));
        EXPECT_EQ(bufferLen - 14 - 6, searchLen);
    }
    // 1 byte at a time
    {
        SCOPED_TRACE("1 byte");
        StartCodeFinder finder;
        const unsigned char *searchStart = firstStartCode;
        unsigned long searchLen = 1;
        unsigned long startCodeLen = 0;
        EXPECT_FALSE(finder.findNextStartCode(searchStart, searchLen, startCodeLen));
        EXPECT_EQ(reinterpret_cast<const void*>(firstStartCode), reinterpret_cast<const void*>(searchStart));
        EXPECT_EQ(1u, searchLen);

        searchStart = firstStartCode + 1;
        searchLen = 1;
        EXPECT_FALSE(finder.findNextStartCode(searchStart, searchLen, startCodeLen));
        EXPECT_EQ(reinterpret_cast<const void*>(firstStartCode + 1), reinterpret_cast<const void*>(searchStart));
        EXPECT_EQ(1u, searchLen);

        searchStart = firstStartCode + 2;
        searchLen = 1;
        EXPECT_FALSE(finder.findNextStartCode(searchStart, searchLen, startCodeLen));
        EXPECT_EQ(reinterpret_cast<const void*>(firstStartCode + 2), reinterpret_cast<const void*>(searchStart));
        EXPECT_EQ(0u, searchLen);

        searchStart = firstStartCode + 3;
        searchLen = 1;
        EXPECT_TRUE(finder.findNextStartCode(searchStart, searchLen, startCodeLen));
        EXPECT_EQ(reinterpret_cast<const void*>(firstPayload), reinterpret_cast<const void*>(searchStart));
        EXPECT_EQ(1u, searchLen);
    }
    // 2 bytes at a time
    {
        SCOPED_TRACE("2 bytes");
        StartCodeFinder finder;
        const unsigned char *searchStart = firstStartCode;
        unsigned long searchLen = 2;
        unsigned long startCodeLen = 0;
        EXPECT_FALSE(finder.findNextStartCode(searchStart, searchLen, startCodeLen));
        EXPECT_EQ(reinterpret_cast<const void*>(firstStartCode), reinterpret_cast<const void*>(searchStart));
        EXPECT_EQ(2u, searchLen);

        searchStart = firstStartCode + 2;
        searchLen = 2;
        EXPECT_TRUE(finder.findNextStartCode(searchStart, searchLen, startCodeLen));
        EXPECT_EQ(reinterpret_cast<const void*>(firstPayload), reinterpret_cast<const void*>(searchStart));
        EXPECT_EQ(1u, searchLen);

        searchStart = firstStartCode + 4;
        searchLen = 2;
        EXPECT_FALSE(finder.findNextStartCode(searchStart, searchLen, startCodeLen));
        EXPECT_EQ(reinterpret_cast<const void*>(firstStartCode + 4), reinterpret_cast<const void*>(searchStart));
        EXPECT_EQ(2u, searchLen);

        searchStart = firstStartCode + 6;
        searchLen = 2;
        EXPECT_FALSE(finder.findNextStartCode(searchStart, searchLen, startCodeLen));
        EXPECT_EQ(reinterpret_cast<const void*>(firstStartCode + 6), reinterpret_cast<const void*>(searchStart));
        EXPECT_EQ(2u, searchLen);

        searchStart = firstStartCode + 8;
        searchLen = 2;
        EXPECT_FALSE(finder.findNextStartCode(searchStart, searchLen, startCodeLen));
        EXPECT_EQ(reinterpret_cast<const void*>(firstStartCode + 8), reinterpret_cast<const void*>(searchStart));
        EXPECT_EQ(0u, searchLen);

        searchStart = firstStartCode + 10;
        searchLen = 2;
        EXPECT_TRUE(finder.findNextStartCode(searchStart, searchLen, startCodeLen));
        EXPECT_EQ(reinterpret_cast<const void*>(secondPayload), reinterpret_cast<const void*>(searchStart));
        EXPECT_EQ(2u, searchLen);
    }
    // 3 bytes at a time
    {
        SCOPED_TRACE("3 bytes");
        StartCodeFinder finder;
        const unsigned char *searchStart = firstStartCode;
        unsigned long searchLen = 3;
        unsigned long startCodeLen = 0;
        EXPECT_FALSE(finder.findNextStartCode(searchStart, searchLen, startCodeLen));
        EXPECT_EQ(reinterpret_cast<const void*>(firstStartCode), reinterpret_cast<const void*>(searchStart));
        EXPECT_EQ(0u, searchLen);

        searchStart = firstStartCode + 3;
        searchLen = 3;
        EXPECT_TRUE(finder.findNextStartCode(searchStart, searchLen, startCodeLen));
        EXPECT_EQ(reinterpret_cast<const void*>(firstPayload), reinterpret_cast<const void*>(searchStart));
        EXPECT_EQ(3u, searchLen);

        searchStart = firstStartCode + 6;
        searchLen = 3;
        EXPECT_FALSE(finder.findNextStartCode(searchStart, searchLen, startCodeLen));
        EXPECT_EQ(reinterpret_cast<const void*>(firstStartCode + 6), reinterpret_cast<const void*>(searchStart));
        EXPECT_EQ(3u, searchLen);

        searchStart = firstStartCode + 9;
        searchLen = 3;
        EXPECT_TRUE(finder.findNextStartCode(searchStart, searchLen, startCodeLen));
        EXPECT_EQ(reinterpret_cast<const void*>(secondPayload), reinterpret_cast<const void*>(searchStart));
        EXPECT_EQ(2u, searchLen);
    }
    // 4 bytes at a time
    {
        SCOPED_TRACE("4 bytes");
        StartCodeFinder finder;
        const unsigned char *searchStart = firstStartCode;
        unsigned long searchLen = 4;
        unsigned long startCodeLen = 0;
        EXPECT_TRUE(finder.findNextStartCode(searchStart, searchLen, startCodeLen));
        EXPECT_EQ(reinterpret_cast<const void*>(firstPayload), reinterpret_cast<const void*>(searchStart));
        EXPECT_EQ(1u, searchLen);

        searchStart = firstStartCode + 4;
        searchLen = 4;
        EXPECT_FALSE(finder.findNextStartCode(searchStart, searchLen, startCodeLen));
        EXPECT_EQ(reinterpret_cast<const void*>(firstStartCode + 4), reinterpret_cast<const void*>(searchStart));
        EXPECT_EQ(4u, searchLen);

        searchStart = firstStartCode + 8;
        searchLen = 4;
        EXPECT_TRUE(finder.findNextStartCode(searchStart, searchLen, startCodeLen));
        EXPECT_EQ(reinterpret_cast<const void*>(secondPayload), reinterpret_cast<const void*>(searchStart));
        EXPECT_EQ(2u, searchLen);
    }
}
