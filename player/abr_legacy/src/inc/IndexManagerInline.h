/*
 * Copyright (c) 2012: NDS Limited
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
#ifndef INDEXREADINGMANAGER_H
#define INDEXREADINGMANAGER_H

#include "BitstreamBuffer.h"
#include "BitstreamParser.h"
#include "EmptyDecodingProfile.h"

namespace legacy_abr {

/**
 * Calculate bitmask -- use shift of all values before it + 1.
 */
template<size_t shifts>
struct BITMASK_RIGHT {
    enum { VALUE =( static_cast<porting::uint64_t>(BITMASK_RIGHT<shifts - 1>::VALUE) << 1) | 1 };
};

/**
 * 1 provides terminator.
 */
template<>
struct BITMASK_RIGHT<1> {
    enum { VALUE = 1 };
};

/**
 * Zero requires no recursion.
 */
template<>
struct BITMASK_RIGHT<0> {
    enum { VALUE = 0 };
};

template<typename StorageType>
void IndexManager::getPlaintextFragmentIdentifier(const StorageType chunk, PlaintextFragment::ID& id) {
    // calculate plaintext identifier
    // copy first 8 bytes
    for (int counter = 0; counter <PLAINTEXT_IDENTIFIER_SIZE; ++counter) {
        id.id[counter] = chunk[counter];
    }
    // XOR following three sets of 8 bytes
    for (unsigned int i = 1 ; i <= 3 ; ++i) {
        for (unsigned int j = 0 ; j < PLAINTEXT_IDENTIFIER_SIZE ; ++j) {
            id.id[j] ^= chunk[PLAINTEXT_IDENTIFIER_SIZE*i+j];
        }
    }
}

template<typename StorageType>
bool IndexPrivateSection::parse(const StorageType buffer) {
    bitstream::BitstreamParser<bitstream::BitstreamBuffer<const char*> > parser(bitstream::make_buffer(buffer, m_size));
    return !parser.eof() && parser.parseAll(m_fields);
}

template<typename StorageType>
unsigned int IndexData::readDataFrom(const StorageType buffer) {
    unsigned int readSize = 0;
    Index newIndex;
    bitstream::BitstreamParser<bitstream::BitstreamBuffer<const char*> > parser(bitstream::make_buffer(buffer, Index::m_size));
    if(!parser.eof() && parser.parseAll(newIndex.m_fields)) {

        readSize += Index::m_size;

        // parse index data entries

        for (unsigned int i = 0 ; i < newIndex.m_fields.get<Index::INDEX_LOOP_COUNT>().m_data.m_value; ++i) {
            Index::IndexEntry newEntry;
            int parsedSize = newEntry.parse(buffer+readSize);
            if (parsedSize) {
                readSize += parsedSize;
                newIndex.m_indexEntries.push_back(newEntry);
            } else {
                LOG_WARNING(__FUNCTION__ + " buffer overflow on index " + porting::lexical_cast<porting::string>(i) + " will return 0");
                readSize = 0;
                break;
            }
        }
        if (readSize) {
            m_indexes.push_back(newIndex);
        }
    }
    return readSize;
}

template<typename StorageType>
int IndexData::Index::IndexEntry::parse(const StorageType buffer) {
    bitstream::BitstreamParser<bitstream::BitstreamBuffer<const char*> > parser(bitstream::make_buffer(buffer, m_size));
    if(!parser.eof() && parser.parseAll(m_fields)) {
        return m_size;
    }
    return 0;
}

template<typename StorageType>
unsigned short IndexManager::findIndexSpaceFromPATPacket(StorageType& buffer) {
    unsigned short  indexBufferSize = 0;
    const legacy_iso13818_1::TSPacketNonModifiable ts(reinterpret_cast<const unsigned char*>(&buffer[0]));
    unsigned char* c = ts.getSectionData(indexBufferSize);
    if (c != 0 && indexBufferSize > 3) {
        // read the length of section
        unsigned short length = 0;
        length  = (unsigned short)(((unsigned short)(c[1]&BITMASK_RIGHT<4>::VALUE))<<8);
        length |= (unsigned short)(c[2]);
        c += 1 + 2 + length;    // size of pointer field + unsigned short + length

        indexBufferSize    = (unsigned short)(legacy_iso13818_1::TS_PACKET_SIZE - (c - ts.getData()));
        buffer += c - ts.getData();
        // Handle overflow
        if (buffer.eof()) {
            LOG_ERROR(__FUNCTION__ + " Buffer overflow - setting indexBufferSize to 0");
            indexBufferSize = 0;
        }
    } else {
        indexBufferSize = 0;
    }
    return indexBufferSize;
}

template<typename StorageType>
unsigned short IndexManager::findIndexSpaceFromNullPacket(StorageType& buffer) {
    unsigned short indexBufferSize = legacy_iso13818_1::TS_PAYLOAD_SIZE;
    buffer += legacy_iso13818_1::TS_HEADER_SIZE;
    if (buffer.eof()) {
        LOG_ERROR(__FUNCTION__ + " Buffer overflow - setting indexBufferSize to 0");
        indexBufferSize = 0;
    }
    return indexBufferSize;
}

template<typename StorageType>
short IndexManager::getPlaintextFragmentCheckSum(const StorageType data, const unsigned short length) {
    short checkSum = 0;
    for (unsigned short i = 0 ; i < length; ++i) {
        checkSum += (unsigned char)data[i];
    }
    return checkSum;
}

}

#endif

