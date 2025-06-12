/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "gtest/gtest.h"
#include "GuardedMemoryAllocator.h"

#include "BitScatterCursor.h"

namespace abr {

class BitScatterCursorTest : public ::testing::Test {
public:
    BitScatterCursorTest();
    ~BitScatterCursorTest();
protected:
    ScatterCursor m_baseCursor;
private:
    GuardedBuffer m_allocator1;
    GuardedBuffer m_allocator2;
    GuardedBuffer m_allocator3;
};

    
    // Check segmentation wrapping with only a ts packet of space and junk data
    // arrange memory layout so that bytes after ts packet are not accessible (Access Violation)
    // Tests try to process various broken packets to ensure the packet bounds are not exceeded
    BitScatterCursorTest::BitScatterCursorTest() : m_allocator1(75), m_allocator2(75), m_allocator3(75) {
        m_baseCursor.addBuffer(m_allocator1.get(), m_allocator1.length());
        m_baseCursor.addBuffer(m_allocator2.get(), m_allocator2.length());
        m_baseCursor.addBuffer(m_allocator3.get(), m_allocator3.length());
        for(size_t i = 0; i < m_allocator1.length(); ++i) {
            m_allocator1.get()[i] = static_cast<unsigned char>(i & 0xFF);
        }
        memset(m_allocator2.get(), 0xAA, m_allocator2.length());
        memset(m_allocator3.get(), 0xCC, m_allocator3.length());
    }
    BitScatterCursorTest::~BitScatterCursorTest() {}

    TEST_F(BitScatterCursorTest, scatterCursorBitparsing) {
        BitScatterCursor bitCursor(m_baseCursor);

        EXPECT_EQ(m_baseCursor.getLength(), bitCursor.getByteLength());
        EXPECT_EQ(m_baseCursor.getRemainingBytes(), bitCursor.getRemainingBytes());
        for(unsigned int i = 0; i < 75; ++i) {
            SCOPED_TRACE(testing::Message() << "Byte " << i);
            EXPECT_EQ(i, bitCursor.getNextNBits(8));
        }
        EXPECT_EQ(m_baseCursor.getRemainingBytes() - 75, bitCursor.getRemainingBytes());
        EXPECT_EQ(0xAAu, bitCursor.getNextNBits(8));
        EXPECT_EQ(1u, bitCursor.getNextBit());
        EXPECT_EQ(0x55u, bitCursor.getNextNBits(8));
        
        EXPECT_EQ(0u, bitCursor.getNextBit());
        EXPECT_EQ(1u, bitCursor.getNextBit());
        EXPECT_EQ(0u, bitCursor.getNextBit());
        EXPECT_EQ(1u, bitCursor.getNextBit());
        EXPECT_EQ(0x55u, bitCursor.getNextNBits(8));

        bitCursor.moveToByteBoundary();
                        
        EXPECT_EQ(0xAAAAu, bitCursor.getNextNBits(16));
        EXPECT_EQ(0xAAAAAAAAu, bitCursor.getNextNBits(32));
        EXPECT_EQ(0xAAAAAAAAAAAAAAAAull, bitCursor.getNextNBits(64));
        EXPECT_EQ(m_baseCursor.getRemainingBytes() - 93, bitCursor.getRemainingBytes());

        bitCursor.move((bitCursor.getRemainingBytes() - 76) * 8);
        EXPECT_EQ(0xAACCu, bitCursor.getNextNBits(16));
        EXPECT_EQ(1u, bitCursor.getNextBit());
        EXPECT_EQ(1u, bitCursor.getNextBit());
        EXPECT_EQ(0x33u, bitCursor.getNextNBits(8));

        bitCursor.moveToByteBoundary();
        EXPECT_GT(bitCursor.getRemainingBytes(), 2u);
        // move to position two from end
        bitCursor.move((bitCursor.getRemainingBytes() - 2) * 8);
        EXPECT_EQ(2u, bitCursor.getRemainingBytes());
        // move to position at last byte
        bitCursor.move(8);
        EXPECT_EQ(1u, bitCursor.getRemainingBytes());
        // move to position at end
        bitCursor.move(8);
        EXPECT_EQ(0u, bitCursor.getRemainingBytes());
    }

    
    TEST_F(BitScatterCursorTest, tsPacketParsing) {
        {
            WrScatterCursor writer(m_baseCursor);
            writer.put8(0x47);
            writer.put8(0x41); // PUSI
            writer.put8(0x00); // video
            writer.put8(0x10); // Only Payload
            writer.put8(0x00); 
            writer.put8(0x00); 
            writer.put8(0x01); 
            writer.put8(0xe0); // video
            writer.put8(0x00); // size
            writer.put8(0x00); 
            writer.put8(0x81); // PTS start
            writer.put8(0x80);
            writer.put8(0x05);
            writer.put8(0x21);
            writer.put8(0x00);
            writer.put8(0xcf);
            writer.put8(0x83);
            writer.put8(0x7f);
        }

        BitScatterCursor bitCursor(m_baseCursor);

        const uint8_t SYNC_BYTE = BitCursorReader<8>(bitCursor);
        const uint8_t TRANSPORT_ERROR_INDICATOR = BitCursorReader<1>(bitCursor);
        const uint8_t PAYLOAD_UNIT_START_INDICATOR = BitCursorReader<1>(bitCursor);
        const uint8_t TRANSPORT_PRIORITY = BitCursorReader<1>(bitCursor);
        const uint16_t PID = BitCursorReader<13>(bitCursor);
        const uint8_t TRANSPORT_SCRAMBLING_CONTROL = BitCursorReader<2>(bitCursor);
        const uint8_t ADAPTATION_FIELD_CONTROL = BitCursorReader<2>(bitCursor);
        const uint8_t CONTINUITY_COUNTER = BitCursorReader<4>(bitCursor);

        EXPECT_EQ(0x47u, SYNC_BYTE);
        EXPECT_EQ(1, ADAPTATION_FIELD_CONTROL);

        (void)SYNC_BYTE;
        (void)TRANSPORT_ERROR_INDICATOR;
        (void)PAYLOAD_UNIT_START_INDICATOR;
        (void)TRANSPORT_PRIORITY;
        (void)PID;
        (void)TRANSPORT_SCRAMBLING_CONTROL;
        (void)ADAPTATION_FIELD_CONTROL;
        (void)CONTINUITY_COUNTER;

    }

}   // namespace abr
