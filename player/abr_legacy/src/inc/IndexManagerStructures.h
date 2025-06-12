/*
 * Copyright (c) 2011: NDS Limited 
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any 
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

#ifndef INDEXMANAGERSTRUCTURES_H
#define INDEXMANAGERSTRUCTURES_H

#include "AbrCommon.h"
#include "BitstreamLocalStorage.h"
#include "TSPacket.h"
#include "TSPacketNonModifiable.h"
#include "BitstreamParser.h"
#include "BitstreamStructures.h"

/**
 * Definitions, structures and a base class related to Embedded Index
 */
#ifndef PLAINTEXT_IDENTIFIER_SIZE
#define PLAINTEXT_IDENTIFIER_SIZE 8
#endif

#ifndef PLAINTEXT_HEADER_SIZE
// identifier + length (1 byte)
#define PLAINTEXT_HEADER_SIZE PLAINTEXT_IDENTIFIER_SIZE+1
#endif

#ifndef PLAINTEXT_EXTEND_HEADER_SIZE
#define PLAINTEXT_EXTEND_HEADER_SIZE 2
#endif


#ifndef PLAINTEXT_CHECKSUM_SIZE
#define PLAINTEXT_CHECKSUM_SIZE 2
#endif

#ifndef AES126CBC_BLOCKSIZE
#define AES126CBC_BLOCKSIZE 16
#endif

#ifndef EXPECTED_TABLE_ID
#define EXPECTED_TABLE_ID 0x99
#endif

namespace legacy_abr {

// SSPIP-ICD-032_Linear_streaming_protocol.docx
// 5.2.1
struct IndexPrivateSection: private NotAllocatable {
public:
    static const unsigned short m_size = 3;           // total size of this data in bytes

    enum Fields {
        TABLE_ID,
        SECTION_SYNTAX_INDICATOR,
        PRIVATE_INDICATOR,
        RESERVED,
        PRIVATE_SECTION_LENGTH
    };

    typedef bitstream::Field5<
        bitstream::LocalStorage,
        Fields,
        bitstream::Uimsbf<8>, TABLE_ID,
        bitstream::Uimsbf<1>, SECTION_SYNTAX_INDICATOR,
        bitstream::Uimsbf<1>, PRIVATE_INDICATOR,
        bitstream::Uimsbf<2>, RESERVED,
        bitstream::Uimsbf<12>, PRIVATE_SECTION_LENGTH
    > Type;

    Type m_fields;
 
    /*
     * Parse the bitstream from the current location.
     * @param in buffer: the storage type containing the chunk, pointing at the current offset.
     */
    template<typename StorageType>
    bool parse(const StorageType buffer);

    /*
     * Read IndexPrivateSection from the given memory address
     * @param    [IN]    buffer    Buffer where the data will be read from
     */
    template<typename StorageType>
    void readDataFrom(const StorageType buffer);
};

// SSPIP-ICD-032_Linear_streaming_protocol.docx
// 5.2.2
struct IndexData : private NotAllocatable {

    struct Index {

        struct IndexEntry {

            static const unsigned short m_size = 6;     // total size of this group of data in bytes 

            enum Fields {
                INDEX_TIMESTAMP,
                INDEX_PACKET_OFFSET,
                INDEX_ENTRY_TYPE
            };

            typedef bitstream::Field3<
                bitstream::LocalStorage,
                Fields,
                bitstream::Uimsbf<21>, INDEX_TIMESTAMP,
                bitstream::Uimsbf<22>, INDEX_PACKET_OFFSET,
                bitstream::Uimsbf<5>, INDEX_ENTRY_TYPE
            > Type;

            Type m_fields;

            /*
             * Read Index from the given memory address
             * @param    [IN]    buffer    Buffer where the data will be read from
             * @return    Read size
             */
            template<typename StorageType>
            int parse(const StorageType buffer);
        };

        /** 
         * Collection of index stuct objects.
         */
        legacy_abr::porting::vector<IndexEntry>  m_indexEntries;

        static const unsigned short m_size = 12;                    // total size of this data group in bytes (in index)

        enum Fields {
            MILLISECOND_COUNTER,
            FRAME_COUNT,
            INDEX_DURATION,
            NEXT_INDEX_DATA_PACKET_OFFSET,
            INDEX_LOOP_COUNT
        };

        typedef bitstream::Field5<
            bitstream::LocalStorage,
            Fields,
            bitstream::Uimsbf<32>, MILLISECOND_COUNTER,           // 32 bits per Index
            bitstream::Uimsbf<16>, FRAME_COUNT,                   // 16 bits per Index, larger after merge
            bitstream::Uimsbf<21>, INDEX_DURATION,                // 21 bits per Index, larger after merge
            bitstream::Uimsbf<22>, NEXT_INDEX_DATA_PACKET_OFFSET, // 22 bits per Index, larger after merge
            bitstream::Uimsbf<5>, INDEX_LOOP_COUNT                // 5 bits per Index, larger after merge
        > Type;

        Type m_fields;

    };

    /** 
     * Clear the values currently being held in member variables.
     */
    void clear();

    /*
     * Read data from the given buffer and return the actual read size
     *
     * @param    [IN]    buffer    Buffer where the data will be read from
     * @return    Read size
     */
    template<typename StorageType>
    unsigned int readDataFrom(const StorageType buffer);

    legacy_abr::porting::vector<Index> m_indexes;

};


// SSPIP-ICD-032_Linear_streaming_protocol.docx
// 5.2.2.4 Table 7
enum IndexEntryType {
    IET_Undefined            = -1,
    IET_PCR_Discontinuity    = 0,
    IET_PAT_Upversion        = 1,
    IET_PMT_Upversion        = 2,
    IET_XECM_Changed        = 3,
    IET_IFrame_Start        = 4,
    IET_IFrame_End            = 5,
    IET_DisplayTime_Of_FF    = 6, // display time of the first frame
    IET_PlaintextFragment    = 7,
    IET_Marker                = 8,
    IET_EndOfIndexType        = 9
};


/**
 * Definitions, structures and a base class related to Embedded Index
 */
namespace PlaintextFragment {
    static const unsigned int IDSize            = 8;
    static const unsigned int HdrSize            = IDSize+1;
    static const unsigned int ExtendedHdrSize    = 2;
    static const unsigned int ChecksumSize        = 2;
    struct ID {
        unsigned char id[IDSize];
    };
    enum ExtType {
        ExtType_Undefined        = -1,
        ExtType_RECM            = 0,
        ExtType_ECM                = 1,
        ExtType_IV                = 2,
        ExtType_EndOfEPTFType    = 3
    };
}

}// abr

#endif

