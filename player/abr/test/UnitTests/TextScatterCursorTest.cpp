/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "gtest/gtest.h"

#include "TextScatterCursor.h"

namespace abr {

class TextScatterCursorTest : public ::testing::Test {
public:
    TextScatterCursorTest();
    ~TextScatterCursorTest();
protected:
    ScatterCursor m_baseCursor;
    porting::string m_baseText;
private:
};

    TextScatterCursorTest::TextScatterCursorTest()
        : m_baseText(
        "Hello World!\n"
        "line 2  \n"
        "\n"
        "line 4"
        )
    {
        m_baseCursor.addBuffer(reinterpret_cast<const uint8_t*>(m_baseText.data()), m_baseText.size());
    }
    TextScatterCursorTest::~TextScatterCursorTest() {}
    
    TEST_F(TextScatterCursorTest, lineIterator) {
        TextScatterCursor textCursor(m_baseCursor);
        TextScatterCursor::LineIterator it = textCursor.begin();
        EXPECT_NE(textCursor.end(), it);
        EXPECT_EQ(porting::string("Hello World!"), it->asString());
        ++it;
        EXPECT_EQ(porting::string("line 2  "), it->asString());
        ++it;
        EXPECT_EQ(0u, it->size());
        ++it;
        EXPECT_EQ(porting::string("line 4"), it->asString());
        ++it;
        EXPECT_EQ(textCursor.end(), it);
    }

    TEST_F(TextScatterCursorTest, rangeLimits) {
        StringScatterCursor stringCursor(m_baseCursor);
        StringScatterCursor hello(stringCursor, 5);
        EXPECT_EQ(porting::string("Hello"), hello.asString());
        StringScatterCursor llo = hello.substring(2);
        EXPECT_EQ(3u, llo.size());
        EXPECT_EQ(porting::string("llo"), llo.asString());
        StringScatterCursor offEnd = hello.substring(10);
        EXPECT_TRUE(offEnd.empty());
    }
    TEST_F(TextScatterCursorTest, trim) {
        ScatterCursor restOfText = m_baseCursor;
        StringScatterCursor line = TextScatterCursor::getLine(restOfText);
        EXPECT_EQ(porting::string("Hello World!"), line.asString());
        line = TextScatterCursor::getLine(restOfText);
        EXPECT_EQ(porting::string("line 2  "), line.asString());
        const StringScatterCursor num = line.substring(4);
        const StringScatterCursor trimmed = num.trim();

        EXPECT_LT(trimmed.size(), num.size());
        EXPECT_EQ(porting::string("2"), trimmed.asString());

        int value = 0;
        EXPECT_FALSE(num.asInt(value));
        EXPECT_EQ(1, trimmed.numDigits());
        EXPECT_TRUE(trimmed.asInt(value));
        EXPECT_EQ(2, value);
    }
    
    TEST_F(TextScatterCursorTest, beginsWith) {
        ScatterCursor restOfText = m_baseCursor;
        const StringScatterCursor line = TextScatterCursor::getLine(restOfText);
        EXPECT_FALSE(line.beginsWith('A'));
        EXPECT_FALSE(line.beginsWith('k'));
        EXPECT_TRUE(line.beginsWith('H'));

        EXPECT_FALSE(line.beginsWith("Test"));
        EXPECT_FALSE(line.beginsWith("Hello World, how are you?"));
        EXPECT_TRUE(line.beginsWith("Hello"));
    }

    TEST_F(TextScatterCursorTest, find) {
        ScatterCursor restOfText = m_baseCursor;
        const StringScatterCursor line = TextScatterCursor::getLine(restOfText);
        EXPECT_EQ(-1, line.find('A'));
        EXPECT_EQ(-1, line.find('k'));
        EXPECT_EQ(0, line.find('H'));
        EXPECT_EQ(6, line.find('W'));

        EXPECT_EQ(-1, line.find("Test"));
        EXPECT_EQ(-1, line.find("Hello World, how are you?"));
        EXPECT_EQ(0, line.find("Hello"));
        EXPECT_EQ(6, line.find("World"));
    }
}   // namespace abr
