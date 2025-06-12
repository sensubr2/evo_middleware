#ifndef __TS_PACKET_MOCK_H__
#define __TS_PACKET_MOCK_H__

#include "TSPacket.h"
#include "AbrCommon.h"

#include "BitstreamBuffer.h"

namespace iso13818_1 { namespace test {

    class TsPacketMockData;

/**
 * Provides a binding between a stream of data apparently divided into 188 bytes (like a TS).
 * This is hidden from the user of TSPacket by using the TsMock.
 */
struct TsPacketMockBuffer {
    //treat the data as a raw TS (even though it isn't)
    unsigned char _bytes[iso13818_1::TS_PACKET_SIZE];
};

class TsPacketMock {
public:
    template<size_t Offset, size_t Bits, typename T>
    class alignedAccess {
        bitstream::BitstreamBuffer<unsigned char*> &m_base;

        struct ValueType : bitstream::BasicStorageType {
            static const size_t SIZE_BITS = Bits;
            T m_value;
        };

        ValueType m_value;

        alignedAccess& operator=(alignedAccess& other);
        alignedAccess(const alignedAccess& other);
    public:
        alignedAccess(bitstream::BitstreamBuffer<unsigned char*> &parent) : m_base(parent), m_value() {
        }
        ~alignedAccess() {
        }

        alignedAccess& operator=(T c) {
            m_value.m_value = c;
            m_base.write(Offset, m_value);
            return *this;
        }

        operator T() {
            m_base.read(Offset, m_value);
            return m_value.m_value;
        }
    };

    // embed values at start of buffer
    // doesn't match real packet layout exactly (this is a mock)

    static const unsigned int PidSize = 16;
    static const unsigned int TscSize = 8;
    static const unsigned int PcrSize = 64;
    static const unsigned int StreamTypeSize = 8;
    static const unsigned int PesLengthSize = 16;
    static const unsigned int FlagsSize = 16;
    static const unsigned int PesHeaderSize = 8;
    static const unsigned int PtsSize = 64;
    static const unsigned int TableIdSize = 8;
    static const unsigned int TableUnusedSize = 8;
    static const unsigned int TableSectionLengthSize = 8;
    static const unsigned int TableCrcSize = 32;

    static const unsigned int PidStart = 0;
    static const unsigned int TscStart = PidStart + PidSize;
    static const unsigned int PcrStart = TscStart + TscSize;
    static const unsigned int StreamTypeStart = PcrStart + PcrSize;
    static const unsigned int PesLengthStart = StreamTypeStart + StreamTypeSize;
    static const unsigned int FlagsStart = PesLengthStart + PesLengthSize;
    static const unsigned int PesHeaderStart = FlagsStart + FlagsSize;
    static const unsigned int PtsStart = PesHeaderStart + PesHeaderSize;
    static const unsigned int TableIdStart = PtsStart + PtsSize;
    static const unsigned int TableUnusedStart = TableIdStart + TableIdSize;
    static const unsigned int TableSectionLengthStart = TableUnusedStart + TableUnusedSize;
    static const unsigned int TableCrcStart = TableSectionLengthStart + TableSectionLengthSize;

    typedef alignedAccess<PidStart, PidSize, unsigned short> Pid;
    typedef alignedAccess<TscStart, TscSize, unsigned char> Tsc;
    typedef alignedAccess<PcrStart, PcrSize, iso13818_1::PCR::PCR_BASE_TYPE> Pcr;
    typedef alignedAccess<StreamTypeStart, StreamTypeSize, unsigned char> StreamType;
    typedef alignedAccess<PesLengthStart, PesLengthSize, unsigned short> PesLength;
    typedef alignedAccess<FlagsStart, FlagsSize, unsigned short> Flags;
    typedef alignedAccess<PesHeaderStart, PesHeaderSize, unsigned char> PesHeader;
    typedef alignedAccess<PtsStart, PtsSize, iso13818_1::PCR::PCR_BASE_TYPE> Pts;
    typedef alignedAccess<TableIdStart, TableIdSize, unsigned char> TableId;
    typedef alignedAccess<TableUnusedStart, TableUnusedSize, unsigned char> TableUnused;
    typedef alignedAccess<TableSectionLengthStart, TableSectionLengthSize, unsigned char> TableSectionLength;
    typedef alignedAccess<TableCrcStart, TableCrcSize, unsigned char> TableCrc;

    // embed internal data at end of buffer

    static const unsigned int PayloadPtrSize = sizeof(unsigned char*) * BITS_IN_BYTE;
    static const unsigned int PayloadLengthSize = BITS_IN_BYTE;
    static const unsigned int MockDataPtrSize = sizeof(TsPacketMockData*) * BITS_IN_BYTE;
    static const unsigned int MockDataPtrStart = iso13818_1::TS_PACKET_SIZE * BITS_IN_BYTE - MockDataPtrSize;
    static const unsigned int PayloadLengthStart = MockDataPtrStart - PayloadLengthSize;
    static const unsigned int PayloadPtrStart = PayloadLengthStart - PayloadPtrSize;

    typedef alignedAccess<PayloadPtrStart, PayloadPtrSize, unsigned char*> PayloadPtr;
    typedef alignedAccess<PayloadLengthStart, PayloadLengthSize, unsigned char> PayloadLength;
    typedef alignedAccess<MockDataPtrStart, MockDataPtrSize, TsPacketMockData*> MockDataPtr;

    Pid pid;
    Tsc tsc;

    class AF {
        AF(const AF& other);
    public:
        Pcr pcr;
        AF(bitstream::BitstreamBuffer<unsigned char*> &parent) 
            : pcr(parent)
        {}
    };
    AF af;

    //pes header is present if stream type != 0
    class Pes {
        Pes(const Pes& other);
    public:
        StreamType streamType;
        PesLength pesLength; //length of stream, not header
        Flags flags;
        PesHeader pesHeader;
        Pts pts;

        Pes(bitstream::BitstreamBuffer<unsigned char*> &parent)
            : streamType(parent)
            , pesLength(parent)
            , flags(parent)
            , pesHeader(parent)
            , pts(parent)
        {}
    };
    Pes pes;

    //section structure that is syntactically valid but contains no real data
    //the length field must be zero so that a parser will reach the crc.
    class Section {
        Section(const Section& other);
    public:
        TableId id;
        TableUnused unused;
        TableSectionLength sectionLength;
        TableCrc crc;

        Section(bitstream::BitstreamBuffer<unsigned char*> &parent)
            : id(parent)
            , unused(parent)
            , sectionLength(parent)
            , crc(parent)
        {}
    };
    Section section;

    PayloadPtr payload;
    PayloadLength payloadLength;
    MockDataPtr mockData;

    TsPacketMock(bitstream::BitstreamBuffer<unsigned char*> &parent) 
        : pid(parent)
        , tsc(parent)
        , af(parent)
        , pes(parent)
        , section(parent)
        , payload(parent)
        , payloadLength(parent)
        , mockData(parent)
    {}
};

}}


#endif
