/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "GtestHelper.h"
#include "gtest/gtest.h"

#include "H264PictureFinder.h"

using namespace iso14996_10;

iso14996_10::NALS findPictures(const abr::porting::vector<unsigned char>& data, size_t bytes1, size_t bytes2)
{
    H264PictureFinder finder;
    bool select1 = true;
    const unsigned char* dataPos = &data[0];
    size_t remainingBytes = data.size();
    while (remainingBytes > 0) {
        size_t numBytes = abr::porting::min<size_t>(select1 ? bytes1 : bytes2, remainingBytes);
        select1 = !select1;
        if (numBytes > 0) {
            const unsigned char* buffer = dataPos;
            unsigned long len = numBytes;
            finder.handlePayload(buffer, len);
            dataPos += numBytes;
            remainingBytes -= numBytes;
        }
    }
    return finder.current()->m_nals;
}

/**
 * H264PictureFinder is the only user of the StartCodeFinder
 * Test that it gives reasonable results even if we provide the data in different sized blocks
 * Expect the same amount of data found per-nal not matter how the payload is sliced and diced
 */
TEST(H264PictureFinderUnitTest, H264PictureFinderUsageRealNals) {
    const unsigned char startCode[] = { 0, 0, 0, 1 };
    const unsigned char sps[] = {
        0x67, 0x64, 0x00, 0x28, 0xac, 0xe4, 0x01, 0xe0, 0x08, 0x9f, 0x97, 0x01, 0x48, 0x80, 0x00, 0x00,
        0x03, 0x00, 0x80, 0x00, 0x00, 0x19, 0x71, 0x40, 0x00, 0x16, 0xe3, 0x60, 0x00, 0x2d, 0xc6, 0xf3,
        0x51, 0x80, 0x7c, 0x60, 0xc4, 0x48
    };
    const unsigned char pps[] = {
        0x68, 0xeb, 0xec, 0xb2, 0x2c
    };
    const unsigned char aud[] = {
        0x09, 0x10
    };
    const unsigned char nal6[] = {
        0x06, 0x00, 0x06, 0x8D, 0x2F, 0x00, 0x8C, 0xA0, 0x40, 0x80
    };
    const unsigned char nalTypes[] = { 0x67, 0x68, 0x09, 0x06 };
    const size_t nalLengths[] = { sizeof(sps) - 1, sizeof(pps) - 1, sizeof(aud) - 1, sizeof(nal6) - 1 };

    abr::porting::vector<unsigned char> data;
    data.insert(data.end(), startCode, startCode + sizeof(startCode));
    data.insert(data.end(), sps, sps + sizeof(sps));
    data.insert(data.end(), startCode, startCode + sizeof(startCode));
    data.insert(data.end(), pps, pps + sizeof(pps));
    data.insert(data.end(), startCode, startCode + sizeof(startCode));
    data.insert(data.end(), aud, aud + sizeof(aud));
    data.insert(data.end(), startCode, startCode + sizeof(startCode));
    data.insert(data.end(), nal6, nal6 + sizeof(nal6));

    for (size_t bytes1 = 1; bytes1 <= data.size(); ++bytes1) {
        for (size_t bytes2 = 0; bytes2 <= data.size() - bytes1; ++bytes2) {
            std::stringstream ss;
            ss << "bytes1=" << bytes1 << ",bytes2=" << bytes2;
            LOG_MILESTONE("Processing " + abr::porting::lexical_cast<abr::porting::string>(data.size()) + " with " + ss.str());
            SCOPED_TRACE(ss.str());
            iso14996_10::NALS nals = findPictures(data, bytes1, bytes2);

            EXPECT_EQ(4u, nals.size());
            const unsigned char* expectedNalType = nalTypes;
            const size_t* expectedNalLength = nalLengths;
            for (NALS::const_iterator it = nals.begin(); it != nals.end(); ++it) {
                EXPECT_FALSE(it->m_data.empty());
                EXPECT_EQ(*expectedNalType++, it->m_nalTypeByte);
                size_t dataLen = 0;
                for (iso13818_1::TS_PAYLOAD_PORTIONS::const_iterator p = it->m_data.begin(); p != it->m_data.end(); ++p) {
                    EXPECT_GT(p->_dataLength, 0u);
                    EXPECT_LT(p->_dataLength, 50u);
                    dataLen += p->_dataLength;
                }
                EXPECT_EQ(*expectedNalLength++, dataLen);
            }
        }
    }
}
