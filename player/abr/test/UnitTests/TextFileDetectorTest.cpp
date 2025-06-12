/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "GtestHelper.h"
#include "gtest/gtest.h"

#include "TextFileDetector.h"
#include <fstream>

namespace abr {

    struct TextFileConfig
    {
        int readBufferSize;

        TextFileConfig(int bufferSize)
            : readBufferSize(bufferSize)
        {}
    };

    class TextFileDetectorTest : public ::testing::TestWithParam<TextFileConfig> {
        static const porting::string test_path;
    public:
        TextFileDetectorTest() {}
        ~TextFileDetectorTest() {}

        bool processData(const char * const start, size_t length) {
            m_detector.reset();
            const char * pos = start;
            size_t sizeRemaining = length;
            while (sizeRemaining > 0) {
                size_t block = porting::min<size_t>(GetParam().readBufferSize, sizeRemaining);
                if (m_detector.addData(pos, pos + block)) {
                    return true;
                }
                pos += block;
                sizeRemaining -= block;
            }
            return m_detector.endOfData();
        }

        bool processData(const porting::vector<char>& data) {
            return processData(&data[0], data.size());
        }
        bool processData(const porting::string& data) {
            return processData(data.c_str(), data.size());
        }

        porting::vector<char> loadFile(const std::string& filename) const {
            return test::loadDocumentFromFile(test_path + filename);
        }
        
        static const porting::string utf8bom;
    protected:
        TextFileDetector m_detector;
    private:
    };

    const porting::string TextFileDetectorTest::test_path = "../UnitTests/TestData/";
    const porting::string TextFileDetectorTest::utf8bom = "\xEF\xBB\xBF";
    
    TEST_P(TextFileDetectorTest, detectUtf8_bom) {
        EXPECT_TRUE(m_detector.isUnknown());
        porting::string text = utf8bom + "utf-8.";
        EXPECT_FALSE(processData(text));

        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_FALSE(m_detector.isBinary());
        EXPECT_TRUE(m_detector.isText());
        EXPECT_TRUE(m_detector.isText_UTF8());
    }

    TEST_P(TextFileDetectorTest, detectUtf8_noBom_xml) {
        EXPECT_TRUE(m_detector.isUnknown());
        porting::string text = "<?xml><test/>";
        EXPECT_FALSE(processData(text));

        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_FALSE(m_detector.isBinary());
        EXPECT_TRUE(m_detector.isText());
        EXPECT_TRUE(m_detector.isText_UTF8());
    }

    TEST_P(TextFileDetectorTest, detectUtf8_noBom_m3u8) {
        EXPECT_TRUE(m_detector.isUnknown());
        porting::string text = "#EXTM3U\ntest";
        EXPECT_FALSE(processData(text));

        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_FALSE(m_detector.isBinary());
        EXPECT_TRUE(m_detector.isText());
        EXPECT_TRUE(m_detector.isText_UTF8());
    }

    TEST_P(TextFileDetectorTest, detectUtf8_noBom_unknown) {
        EXPECT_TRUE(m_detector.isUnknown());
        porting::string text = "WEBVTT\ntest";
        EXPECT_FALSE(processData(text));

        EXPECT_TRUE(m_detector.isUnknown());
        EXPECT_FALSE(m_detector.isBinary());
        EXPECT_FALSE(m_detector.isText());
        EXPECT_FALSE(m_detector.isText_UTF8());
    }
    TEST_P(TextFileDetectorTest, detectUtf8_incompleteBytes) {
        EXPECT_TRUE(m_detector.isUnknown());
        // continuation without start
        porting::string text = utf8bom + "WEBVTT\n\x80";
        EXPECT_TRUE(processData(text));
        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_TRUE(m_detector.isBinary());
        EXPECT_FALSE(m_detector.isText());
        EXPECT_FALSE(m_detector.isText_UTF8());
        m_detector.reset();

        // start without continuation
        text = utf8bom + "WEBVTT\n\xC0 \xC1 \xC2";
        EXPECT_TRUE(processData(text));
        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_TRUE(m_detector.isBinary());
        EXPECT_FALSE(m_detector.isText());
        EXPECT_FALSE(m_detector.isText_UTF8());
        m_detector.reset();
        // start without continuation
        text = utf8bom + "WEBVTT\n\xC0\x80 \xC2";
        EXPECT_TRUE(processData(text));
        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_TRUE(m_detector.isBinary());
        EXPECT_FALSE(m_detector.isText());
        EXPECT_FALSE(m_detector.isText_UTF8());
        m_detector.reset();

        text = utf8bom + "WEBVTT\n\xE0 \xE1 \xE2";
        EXPECT_TRUE(processData(text));
        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_TRUE(m_detector.isBinary());
        EXPECT_FALSE(m_detector.isText());
        EXPECT_FALSE(m_detector.isText_UTF8());
        m_detector.reset();

        text = utf8bom + "WEBVTT\n\xF0 \xF1 \xF2";
        EXPECT_TRUE(processData(text));
        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_TRUE(m_detector.isBinary());
        EXPECT_FALSE(m_detector.isText());
        EXPECT_FALSE(m_detector.isText_UTF8());
        m_detector.reset();
        text = utf8bom + "WEBVTT\n\xF0\x80 \xF1 \xF2";
        EXPECT_TRUE(processData(text));
        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_TRUE(m_detector.isBinary());
        EXPECT_FALSE(m_detector.isText());
        EXPECT_FALSE(m_detector.isText_UTF8());
        m_detector.reset();
        text = utf8bom + "WEBVTT\n\xF0\x80\x80 \xF1 \xF2";
        EXPECT_TRUE(processData(text));
        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_TRUE(m_detector.isBinary());
        EXPECT_FALSE(m_detector.isText());
        EXPECT_FALSE(m_detector.isText_UTF8());
        m_detector.reset();
    }

    TEST_P(TextFileDetectorTest, detectUtf8_invalidTripleByte) {
        EXPECT_TRUE(m_detector.isUnknown());

        // three byte encoding of 0 (invalid, use 1 byte)
        porting::string text = utf8bom + "WEBVTT\n\xE0\x80\x80";
        EXPECT_TRUE(processData(text));
        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_TRUE(m_detector.isBinary());
        EXPECT_FALSE(m_detector.isText());
        EXPECT_FALSE(m_detector.isText_UTF8());
        m_detector.reset();

        // three byte encoding of U+07FF (invalid, use 2 bytes)
        text = utf8bom + "WEBVTT\n\xE0\x9F\xBF";
        EXPECT_TRUE(processData(text));
        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_TRUE(m_detector.isBinary());
        EXPECT_FALSE(m_detector.isText());
        EXPECT_FALSE(m_detector.isText_UTF8());
        m_detector.reset();

        // three byte encoding of U+0800 (valid)
        text = utf8bom + "WEBVTT\n\xE0\xA0\x80";
        EXPECT_FALSE(processData(text));
        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_FALSE(m_detector.isBinary());
        EXPECT_TRUE(m_detector.isText());
        EXPECT_TRUE(m_detector.isText_UTF8());
        m_detector.reset();

        // three byte encoding of U+FFFF (valid)
        text = utf8bom + "WEBVTT\n\xEF\xBF\xBF";
        EXPECT_FALSE(processData(text));
        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_FALSE(m_detector.isBinary());
        EXPECT_TRUE(m_detector.isText());
        EXPECT_TRUE(m_detector.isText_UTF8());
        m_detector.reset();

        // UTF-16 surrogates (U+D800-U+DFFF) are invalid in UTF-8
        // three byte encoding of U+D800 (invalid)
        text = utf8bom + "WEBVTT\n\xED\xA0\x80";
        EXPECT_TRUE(processData(text));
        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_TRUE(m_detector.isBinary());
        EXPECT_FALSE(m_detector.isText());
        EXPECT_FALSE(m_detector.isText_UTF8());
        m_detector.reset();

        // three byte encoding of U+DFFF (invalid)
        text = utf8bom + "WEBVTT\n\xED\xBF\xBF";
        EXPECT_TRUE(processData(text));
        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_TRUE(m_detector.isBinary());
        EXPECT_FALSE(m_detector.isText());
        EXPECT_FALSE(m_detector.isText_UTF8());
        m_detector.reset();

        // three byte encoding of U+E000 (valid)
        text = utf8bom + "WEBVTT\n\xEE\x80\x80";
        EXPECT_FALSE(processData(text));
        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_FALSE(m_detector.isBinary());
        EXPECT_TRUE(m_detector.isText());
        EXPECT_TRUE(m_detector.isText_UTF8());
        m_detector.reset();
    }


    TEST_P(TextFileDetectorTest, detectUtf8_invalidQuadByte) {
        EXPECT_TRUE(m_detector.isUnknown());

        // four byte encoding of 0 (invalid, use 1 byte)
        porting::string text = utf8bom + "WEBVTT\n\xF0\x80\x80\x80";
        EXPECT_TRUE(processData(text));
        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_TRUE(m_detector.isBinary());
        EXPECT_FALSE(m_detector.isText());
        EXPECT_FALSE(m_detector.isText_UTF8());
        m_detector.reset();

        // four byte encoding of U+FFFF (invalid, use 3 bytes)
        text = utf8bom + "WEBVTT\n\xF0\x8F\xBF\xBF";
        EXPECT_TRUE(processData(text));
        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_TRUE(m_detector.isBinary());
        EXPECT_FALSE(m_detector.isText());
        EXPECT_FALSE(m_detector.isText_UTF8());
        m_detector.reset();

        // four byte encoding of U+10000 (valid)
        text = utf8bom + "WEBVTT\n\xF0\x90\x80\x80";
        EXPECT_FALSE(processData(text));
        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_FALSE(m_detector.isBinary());
        EXPECT_TRUE(m_detector.isText());
        EXPECT_TRUE(m_detector.isText_UTF8());
        m_detector.reset();

        // four byte encoding of U+10FFFF (valid)
        text = utf8bom + "WEBVTT\n\xF4\x8F\xBF\xBF";
        EXPECT_FALSE(processData(text));
        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_FALSE(m_detector.isBinary());
        EXPECT_TRUE(m_detector.isText());
        EXPECT_TRUE(m_detector.isText_UTF8());
        m_detector.reset();

        // four byte encoding of U+110000 (invalid)
        text = utf8bom + "WEBVTT\n\xF4\x90\x80\x80";
        EXPECT_TRUE(processData(text));
        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_TRUE(m_detector.isBinary());
        EXPECT_FALSE(m_detector.isText());
        EXPECT_FALSE(m_detector.isText_UTF8());
        m_detector.reset();

        // UTF-16 surrogates (U+D800-U+DFFF) are invalid in UTF-8
        // four byte encoding of U+D800 (invalid)
        text = utf8bom + "WEBVTT\n\xF0\x8D\xA0\x80";
        EXPECT_TRUE(processData(text));
        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_TRUE(m_detector.isBinary());
        EXPECT_FALSE(m_detector.isText());
        EXPECT_FALSE(m_detector.isText_UTF8());
        m_detector.reset();
    }

    TEST_P(TextFileDetectorTest, detectUtf16_bom) {
        EXPECT_TRUE(m_detector.isUnknown());
        const char text_le[] = { '\xFF', '\xFE', 'u', '\00', 't', '\00', 'f', '\00', '1', '\00', '6', '\00' };
        const size_t len_le = sizeof(text_le);
        EXPECT_FALSE(processData(text_le, len_le));

        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_FALSE(m_detector.isBinary());
        EXPECT_TRUE(m_detector.isText());
        EXPECT_TRUE(m_detector.isText_UTF16());
        EXPECT_TRUE(m_detector.isText_UTF16_LE());
        m_detector.reset();

        const char text_be[] = { '\xFE', '\xFF', '\00', 'u', '\00', 't', '\00', 'f', '\00', '1', '\00', '6' };
        const size_t len_be = sizeof(text_be);
        EXPECT_FALSE(processData(text_be, len_be));

        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_FALSE(m_detector.isBinary());
        EXPECT_TRUE(m_detector.isText());
        EXPECT_TRUE(m_detector.isText_UTF16());
        EXPECT_TRUE(m_detector.isText_UTF16_BE());
        m_detector.reset();
    }

    TEST_P(TextFileDetectorTest, detectUtf16_noBom_xml) {
        EXPECT_TRUE(m_detector.isUnknown());
        const char text_le[] = { '<', '\00', '?', '\00', 'x', '\00', 'm', '\00', 'l', '\00', '>', '\x00' };
        const size_t len_le = sizeof(text_le);
        EXPECT_FALSE(processData(text_le, len_le));

        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_FALSE(m_detector.isBinary());
        EXPECT_TRUE(m_detector.isText());
        EXPECT_TRUE(m_detector.isText_UTF16());
        EXPECT_TRUE(m_detector.isText_UTF16_LE());
        m_detector.reset();

        const char text_be[] = { '\x00', '<', '\00', '?', '\00', 'x', '\00', 'm', '\00', 'l', '\00', '>' };
        const size_t len_be = sizeof(text_be);
        EXPECT_FALSE(processData(text_be, len_be));

        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_FALSE(m_detector.isBinary());
        EXPECT_TRUE(m_detector.isText());
        EXPECT_TRUE(m_detector.isText_UTF16());
        EXPECT_TRUE(m_detector.isText_UTF16_BE());
        m_detector.reset();
    }

    TEST_P(TextFileDetectorTest, detectUtf32_bom) {
        EXPECT_TRUE(m_detector.isUnknown());
        const char text_le[] = { '\xFF', '\xFE', '\00', '\00', 'u', '\00', '\00', '\00', 't', '\00', '\00', '\00', 'f', '\00', '\00', '\00', '3', '\00', '\00', '\00', '2', '\00', '\00', '\00' };
        const size_t len_le = sizeof(text_le);
        EXPECT_FALSE(processData(text_le, len_le));

        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_FALSE(m_detector.isBinary());
        EXPECT_TRUE(m_detector.isText());
        EXPECT_TRUE(m_detector.isText_UTF32());
        EXPECT_TRUE(m_detector.isText_UTF32_LE());
        m_detector.reset();

        const char text_be[] = { '\00', '\00', '\xFE', '\xFF', '\00', '\00', '\00', 'u', '\00', '\00', '\00', 't', '\00', '\00', '\00', 'f', '\00', '\00', '\00', '3', '\00', '\00', '\00', '2' };
        const size_t len_be = sizeof(text_be);
        EXPECT_FALSE(processData(text_be, len_be));

        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_FALSE(m_detector.isBinary());
        EXPECT_TRUE(m_detector.isText());
        EXPECT_TRUE(m_detector.isText_UTF32());
        EXPECT_TRUE(m_detector.isText_UTF32_BE());
        m_detector.reset();
    }

    TEST_P(TextFileDetectorTest, detectUtf32_noBom_xml) {
        EXPECT_TRUE(m_detector.isUnknown());
        const char text_le[] = { '<', '\00', '\00', '\00', '?', '\00', '\00', '\00', 'x', '\00', '\00', '\00', 'm', '\00', '\00', '\00', 'l', '\00', '\00', '\00', '>', '\00', '\00', '\x00' };
        const size_t len_le = sizeof(text_le);
        EXPECT_FALSE(processData(text_le, len_le));

        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_FALSE(m_detector.isBinary());
        EXPECT_TRUE(m_detector.isText());
        EXPECT_TRUE(m_detector.isText_UTF32());
        EXPECT_TRUE(m_detector.isText_UTF32_LE());
        m_detector.reset();

        const char text_be[] = { '\00', '\00', '\x00', '<', '\00', '\00', '\00', '?', '\00', '\00', '\00', 'x', '\00', '\00', '\00', 'm', '\00', '\00', '\00', 'l', '\00', '\00', '\00', '>' };
        const size_t len_be = sizeof(text_be);
        EXPECT_FALSE(processData(text_be, len_be));

        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_FALSE(m_detector.isBinary());
        EXPECT_TRUE(m_detector.isText());
        EXPECT_TRUE(m_detector.isText_UTF32());
        EXPECT_TRUE(m_detector.isText_UTF32_BE());
        m_detector.reset();
    }

    TEST_P(TextFileDetectorTest, parseM3u8) {
        porting::vector<char> playlist = loadFile("m3u8/UnrecognizedAttributeValues/backtothefuture.m3u8");
        ASSERT_FALSE(playlist.empty());

        EXPECT_FALSE(processData(playlist));

        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_FALSE(m_detector.isBinary());
        EXPECT_TRUE(m_detector.isText());
        EXPECT_TRUE(m_detector.isText_UTF8());
        m_detector.reset();

        porting::vector<char> playlist2 = loadFile("m3u8/WebVTTSubs/2000.m3u8");
        ASSERT_FALSE(playlist2.empty());

        EXPECT_FALSE(processData(playlist2));

        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_FALSE(m_detector.isBinary());
        EXPECT_TRUE(m_detector.isText());
        EXPECT_TRUE(m_detector.isText_UTF8());
        m_detector.reset();
    }

    TEST_P(TextFileDetectorTest, parseMPD) {
        porting::vector<char> ebu_tt_subtitle = loadFile("mpd/ebu_tt_subtitle.mpd");
        ASSERT_FALSE(ebu_tt_subtitle.empty());

        EXPECT_FALSE(processData(ebu_tt_subtitle));

        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_FALSE(m_detector.isBinary());
        EXPECT_TRUE(m_detector.isText());
        EXPECT_TRUE(m_detector.isText_UTF8());
        m_detector.reset();

        porting::vector<char> validManifest = loadFile("mpd/validManifest.mpd");
        ASSERT_FALSE(validManifest.empty());

        EXPECT_FALSE(processData(validManifest));

        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_FALSE(m_detector.isBinary());
        EXPECT_TRUE(m_detector.isText());
        EXPECT_TRUE(m_detector.isText_UTF8());
        m_detector.reset();
    }

    TEST_P(TextFileDetectorTest, parseMp4) {
        porting::vector<char> Transformers_750Init = loadFile("dash-isobmff/Transformers_750-Init.mp4");
        ASSERT_FALSE(Transformers_750Init.empty());

        EXPECT_TRUE(processData(Transformers_750Init));

        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_TRUE(m_detector.isBinary());
        EXPECT_FALSE(m_detector.isText());
        m_detector.reset();

        Transformers_750Init.resize(48);
        EXPECT_TRUE(processData(Transformers_750Init));

        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_TRUE(m_detector.isBinary());
        EXPECT_FALSE(m_detector.isText());
        m_detector.reset();

        porting::vector<char> audio0 = loadFile("dash-isobmff/audio0-1.mp4a");
        ASSERT_FALSE(audio0.empty());

        EXPECT_TRUE(processData(audio0));

        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_TRUE(m_detector.isBinary());
        EXPECT_FALSE(m_detector.isText());
        m_detector.reset();
    }

    TEST_P(TextFileDetectorTest, parseTS) {
        porting::vector<char> LumpySmallContent = loadFile("LumpySmallContent.ts");
        ASSERT_FALSE(LumpySmallContent.empty());

        EXPECT_TRUE(processData(LumpySmallContent));

        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_TRUE(m_detector.isBinary());
        EXPECT_FALSE(m_detector.isText());
        m_detector.reset();

        porting::vector<char> offset_patpmt = loadFile("offset_patpmt.ts");
        ASSERT_FALSE(offset_patpmt.empty());

        EXPECT_TRUE(processData(offset_patpmt));

        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_TRUE(m_detector.isBinary());
        EXPECT_FALSE(m_detector.isText());
        m_detector.reset();

        porting::vector<char> zero = loadFile("00000000.ts");
        ASSERT_FALSE(zero.empty());

        EXPECT_TRUE(processData(zero));

        EXPECT_FALSE(m_detector.isUnknown());
        EXPECT_TRUE(m_detector.isBinary());
        EXPECT_FALSE(m_detector.isText());
        m_detector.reset();
    }

    static const porting::vector<TextFileConfig> testConfigs = porting::list_of<TextFileConfig>(1)(2)(3)(4)(8)(1024);
    INSTANTIATE_TEST_CASE_P(TextFileDetectorTest, TextFileDetectorTest, testing::ValuesIn(testConfigs));

} // namespace abr
