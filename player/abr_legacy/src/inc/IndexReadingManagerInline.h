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
#ifndef INDEXREADINGMANAGERINLINE_H
#define INDEXREADINGMANAGERINLINE_H

#include "IndexReadingManager.h"
#include "IndexManagerStructures.h"
#include "PreprocessInfo.h"

namespace legacy_abr {

template<typename StorageType>
IndexReadingManager<StorageType>::IndexReadingManager() {
}

template<typename StorageType>
IndexReadingManager<StorageType>::IndexReadingManager(StorageType &chunk, const unsigned long chunkLength) {
    initialize(chunk, chunkLength);
}

template<typename StorageType>
IndexReadingManager<StorageType>::~IndexReadingManager() {
}

template<typename StorageType>
void IndexReadingManager<StorageType>::initialize(StorageType &chunk, const unsigned long chunkLength) {
    m_chunk = chunk;
    m_chunkLength = chunkLength;

    // Attempt to resolve the encryption state if we don't already know it
    if (m_encryptionState == ENCRYPTION_STATE_UNKNOWN) {
        if (getEncryptionState(false) == ENCRYPTION_STATE_FILE) {
            getPlaintextFragmentIdentifier(m_chunk, m_PlaintextFragmentID);
        }
    }
}

template<typename StorageType>
void IndexReadingManager<StorageType>::initialize(EncryptionState encryptionState) {
    m_encryptionState = encryptionState;
}

template<typename StorageType>
EncryptionState IndexReadingManager<StorageType>::getEncryptionState(const bool reEvaluateState) {

    if (reEvaluateState) {
        m_encryptionState = ENCRYPTION_STATE_UNKNOWN;
    }

    if (m_encryptionState == ENCRYPTION_STATE_UNKNOWN) {
        bool tooShort = false;

        // Check sync bytes.
        // If a bad syncbyte is found it stands for file is encrypted
        for (unsigned int i = 0 ; i < MAX_CHECKING_SYNCBYTE_NUM && !tooShort && m_encryptionState != ENCRYPTION_STATE_FILE; ++i) {
            const unsigned long nextSyncByte = i * legacy_iso13818_1::TS_PACKET_SIZE;
            tooShort = nextSyncByte >= m_chunkLength;

            if (!tooShort && m_chunk[nextSyncByte] != 0x47) {
                // We don't have a sync byte here, so either the chunk is junk or encrypted.
                m_encryptionState = ENCRYPTION_STATE_FILE;
            }
        }

        // If it still doesnt look encrypted then lets say so
        if (!tooShort && m_encryptionState == ENCRYPTION_STATE_UNKNOWN) {
            m_encryptionState = ENCRYPTION_STATE_CLEAR;
        }
     }

     return m_encryptionState;
}

template<typename StorageType>
bool IndexReadingManager<StorageType>::autoParse(const bool skipIndexParsing, const bool isDownloadFile) {

    // Initialisee the return value
    bool result = true;

    enum {
        NULL_PACKET_PID = 0x1fff,
        // Assume that we work on only small-medium sections of files.
        MAX_NULL_PACKETS = 10
    };

    // this function is called from DownloadableSegment every time a subsegment is received. The first time through
    // it will have to parse from the beginning of the segment but thereafter it must continue from where it left off
    //      1. for efficiency
    //      2. the decryption of subsegments gradually wipes out the plaintext fragments so we can no longer parse
    //         from the beginning
    //
    // Therefore - we need to do some initialisation if no indexes have yet been found
    if (m_idxData.m_indexes.empty() && m_TLVPairList.empty()) {

        // Initialise the static data
        m_willBeLocalised = isDownloadFile && getEncryptionState(false) == ENCRYPTION_STATE_FILE;
        m_skipIndexParsing = skipIndexParsing;
        m_accumulationMode = true;

        // parse the first index
        result = parseFromPATPacket(m_chunk);
        if (!result && !skipIndexParsing) {
            LOG_WARNING("Index parsing from PAT packet failed.");
        }
    } else {
        // Keep track of the last index that was processed
        m_lastIndexProcessed = m_idxData.m_indexes.size();
    }

    if (result) {

        // if the first index has been found, read next indexes in NULL packets
        if (!m_idxData.m_indexes.empty()) {
            // Each index stores the distance to the next index in packets as
            // a field in the index.  Keep a cumulative index offset to
            // calculate where the next index will lay.
            unsigned long cumulativeIndexPacketOffset = m_idxData.m_indexes.rbegin()->m_fields.get<IndexData::Index::NEXT_INDEX_DATA_PACKET_OFFSET>().m_data.m_value;

            // Keep reading indices until the index points beyond the chunk or
            // we fail to parse an index.
            while (m_idxData.m_indexes.rbegin()->m_fields.get<IndexData::Index::NEXT_INDEX_DATA_PACKET_OFFSET>().m_data.m_value > 0
                && cumulativeIndexPacketOffset < m_chunkLength/legacy_iso13818_1::TS_PACKET_SIZE
                && result) {
                result = parseFromNullPacket((m_chunk + cumulativeIndexPacketOffset * legacy_iso13818_1::TS_PACKET_SIZE).toStartOfPacket(), m_idxData.m_indexes.rbegin()->m_fields.get<IndexData::Index::NEXT_INDEX_DATA_PACKET_OFFSET>().m_data.m_value);

                // Belt and braces: Check that we aren't fooled into a hideous loop by identifying the wrong type of indexing
                ++m_nullPacketsRead;
                if (m_nullPacketsRead > MAX_NULL_PACKETS) {
                    LOG_ERROR("Maximum number of null packets exceeded.  Marking index as invalid.");
                    result = false;
                }

                if (result) {
                    enum {
                        NO_VALID_OFFSETS = 0,
                        RELATIVE_OFFSET_IS_VALID = 1,
                        ABSOLUTE_OFFSET_IS_VALID = 2,
                        ABSOLUTE_OR_RELATIVE_IS_VALID = RELATIVE_OFFSET_IS_VALID | ABSOLUTE_OFFSET_IS_VALID
                    };

                    int validOffsetTypes = NO_VALID_OFFSETS;

                    // Can the absolute index fit in the packet.  If not, then we are out of indices.
                    if (m_idxData.m_indexes.rbegin()->m_fields.get<IndexData::Index::NEXT_INDEX_DATA_PACKET_OFFSET>().m_data.m_value < m_chunkLength / legacy_iso13818_1::TS_PACKET_SIZE) {

                        // Index may be either absolute or relative index.  Check if it can be relative.
                        if (cumulativeIndexPacketOffset + m_idxData.m_indexes.rbegin()->m_fields.get<IndexData::Index::NEXT_INDEX_DATA_PACKET_OFFSET>().m_data.m_value < m_chunkLength / legacy_iso13818_1::TS_PACKET_SIZE) {
                            validOffsetTypes = ABSOLUTE_OR_RELATIVE_IS_VALID;

                        // Index can only be absolute. Check it points further into the packet than the previous index.
                        } else if (cumulativeIndexPacketOffset < m_idxData.m_indexes.rbegin()->m_fields.get<IndexData::Index::NEXT_INDEX_DATA_PACKET_OFFSET>().m_data.m_value) {
                            validOffsetTypes = ABSOLUTE_OFFSET_IS_VALID;
                        } else {
                            LOG_MESSAGE("Not valid.  Index would have to be absolute but index is before previous index.");
                        }

                        // See if we can locate the next index...
                        bool wasFound = false;
                        if (getEncryptionState(false) == ENCRYPTION_STATE_FILE) {

                            // Test the relative offset theory
                            if ((validOffsetTypes & RELATIVE_OFFSET_IS_VALID) == RELATIVE_OFFSET_IS_VALID) {
                                findPlaintextFragment((m_chunk + ((cumulativeIndexPacketOffset + m_idxData.m_indexes.rbegin()->m_fields.get<IndexData::Index::NEXT_INDEX_DATA_PACKET_OFFSET>().m_data.m_value) * legacy_iso13818_1::TS_PACKET_SIZE)).toStartOfPacket(), cumulativeIndexPacketOffset + m_idxData.m_indexes.rbegin()->m_fields.get<IndexData::Index::NEXT_INDEX_DATA_PACKET_OFFSET>().m_data.m_value, wasFound);
                                if(!wasFound) {
                                    validOffsetTypes &= ~RELATIVE_OFFSET_IS_VALID;
                                }
                            }

                            // Test the absolute offset theory
                            if ((validOffsetTypes & ABSOLUTE_OFFSET_IS_VALID) == ABSOLUTE_OFFSET_IS_VALID) {
                                findPlaintextFragment((m_chunk + (m_idxData.m_indexes.rbegin()->m_fields.get<IndexData::Index::NEXT_INDEX_DATA_PACKET_OFFSET>().m_data.m_value * legacy_iso13818_1::TS_PACKET_SIZE)).toStartOfPacket(), m_idxData.m_indexes.rbegin()->m_fields.get<IndexData::Index::NEXT_INDEX_DATA_PACKET_OFFSET>().m_data.m_value, wasFound);
                                if(!wasFound){
                                    validOffsetTypes &= ~ABSOLUTE_OFFSET_IS_VALID;
                                }
                            }
                        } else {
                            if ((validOffsetTypes & RELATIVE_OFFSET_IS_VALID) == RELATIVE_OFFSET_IS_VALID) {
                                legacy_iso13818_1::TSPacketNonModifiable relativePacket(reinterpret_cast<unsigned char*>(&(m_chunk + cumulativeIndexPacketOffset + m_idxData.m_indexes.rbegin()->m_fields.get<IndexData::Index::NEXT_INDEX_DATA_PACKET_OFFSET>().m_data.m_value * legacy_iso13818_1::TS_PACKET_SIZE).toStartOfPacket()[0]));
                                if (relativePacket.getPID() != NULL_PACKET_PID) {
                                    validOffsetTypes &= ~RELATIVE_OFFSET_IS_VALID;
                                }
                            }

                            if ((validOffsetTypes & ABSOLUTE_OFFSET_IS_VALID) == ABSOLUTE_OFFSET_IS_VALID) {
                                legacy_iso13818_1::TSPacketNonModifiable absolutePacket(reinterpret_cast<unsigned char*>(&(m_chunk + m_idxData.m_indexes.rbegin()->m_fields.get<IndexData::Index::NEXT_INDEX_DATA_PACKET_OFFSET>().m_data.m_value * legacy_iso13818_1::TS_PACKET_SIZE).toStartOfPacket()[0]));
                                if (absolutePacket.getPID() != NULL_PACKET_PID) {
                                    validOffsetTypes &= ~ABSOLUTE_OFFSET_IS_VALID;
                                }
                            }
                        }

                        switch (validOffsetTypes) {
                            case ABSOLUTE_OR_RELATIVE_IS_VALID:
                            case RELATIVE_OFFSET_IS_VALID:
                                LOG_LOW("Null packet PID found in expected place.  Assuming version 2.0+ relative index offsets.");
                                cumulativeIndexPacketOffset += m_idxData.m_indexes.rbegin()->m_fields.get<IndexData::Index::NEXT_INDEX_DATA_PACKET_OFFSET>().m_data.m_value;
                                break;
                            case ABSOLUTE_OFFSET_IS_VALID:
                                LOG_LOW("Null packet PID not in expected place.  Assuming version 1.0 absolute index offsets.");
                                cumulativeIndexPacketOffset = m_idxData.m_indexes.rbegin()->m_fields.get<IndexData::Index::NEXT_INDEX_DATA_PACKET_OFFSET>().m_data.m_value;
                                break;
                            case NO_VALID_OFFSETS:
                                LOG_LOW("Null packet offset for both relative and absolute indices point to non-null packets (or are out of range).");
                                cumulativeIndexPacketOffset += m_idxData.m_indexes.rbegin()->m_fields.get<IndexData::Index::NEXT_INDEX_DATA_PACKET_OFFSET>().m_data.m_value;
                                break;
                            default:
                                LOG_ERROR("Logic error in IndexReadingManagerInline.h, reached default case in switch statement.");
                                break;
                        }
                    } else {
                        LOG_LOW("Null packet offset is out of chunk range.  No more indices.");
                        cumulativeIndexPacketOffset = m_idxData.m_indexes.rbegin()->m_fields.get<IndexData::Index::NEXT_INDEX_DATA_PACKET_OFFSET>().m_data.m_value;
                    }
                } else {
                    LOG_WARNING("Index parsing from null packet failed.");
                }
            }
        }

        if (result) {

            //for all indexes since the last one processed, process all index entries
            for (unsigned int i = m_lastIndexProcessed; i < m_idxData.m_indexes.size(); i++) {
                for (legacy_abr::porting::vector<IndexData::Index::IndexEntry>::iterator entryIter = m_idxData.m_indexes[i].m_indexEntries.begin();
                    entryIter != m_idxData.m_indexes[i].m_indexEntries.end();
                    ++entryIter) {
                    if (entryIter->m_fields.get<IndexData::Index::IndexEntry::INDEX_ENTRY_TYPE>().m_data.m_value == IET_PlaintextFragment) {
                        handlePlaintextEntry(entryIter);
                    }

                }
            }
        } else {
            // Failed to parse the index successfully.  Throw away
            // any partial data.
            m_idxData.clear();
        }
    }

    LOG_LOW("Indexes parsed " + (result ? "ok " : "failed") + ":");
    for (porting::vector<IndexData::Index>::const_iterator indexI = m_idxData.m_indexes.begin(); indexI != m_idxData.m_indexes.end(); ++indexI) {
        LOG_LOW(" - Index:");
        LOG_LOW("   - ms counter=" + porting::lexical_cast<porting::string>(indexI->m_fields.get<IndexData::Index::MILLISECOND_COUNTER>().m_data.m_value));
        LOG_LOW("   - frame count=" + porting::lexical_cast<porting::string>(indexI->m_fields.get<IndexData::Index::FRAME_COUNT>().m_data.m_value));
        LOG_LOW("   - index duration=" + porting::lexical_cast<porting::string>(indexI->m_fields.get<IndexData::Index::INDEX_DURATION>().m_data.m_value));
        LOG_LOW("   - next idx packet offset=" + porting::lexical_cast<porting::string>(indexI->m_fields.get<IndexData::Index::NEXT_INDEX_DATA_PACKET_OFFSET>().m_data.m_value));
        LOG_LOW("   - index loop count=" + porting::lexical_cast<porting::string>(indexI->m_fields.get<IndexData::Index::INDEX_LOOP_COUNT>().m_data.m_value));
        for (porting::vector<IndexData::Index::IndexEntry>::const_iterator i = indexI->m_indexEntries.begin(); i != indexI->m_indexEntries.end(); ++i) {
            LOG_LOW(
                "   - IndexData: timestamp=" + porting::lexical_cast<porting::string>(i->m_fields.get<IndexData::Index::IndexEntry::INDEX_TIMESTAMP>().m_data.m_value) + ", "
                " packet offset=" + porting::lexical_cast<porting::string>(i->m_fields.get<IndexData::Index::IndexEntry::INDEX_PACKET_OFFSET>().m_data.m_value) + ", "
                " entry type=" + porting::lexical_cast<porting::string>(i->m_fields.get<IndexData::Index::IndexEntry::INDEX_ENTRY_TYPE>().m_data.m_value));
        }
    }
    LOG_LOW("End indices.");

    m_parsedOk = result;

    if(m_skipIndexParsing && !m_willBeLocalised) {
        LOG_MESSAGE("Thou shall not use untrustworthy indexes.");
        m_idxData.clear();
    }

    return result;
}

template<typename StorageType>
void IndexReadingManager<StorageType>::handlePlaintextEntry(legacy_abr::porting::vector<IndexData::Index::IndexEntry>::iterator iter){
    if(m_chunk + iter->m_fields.get<IndexData::Index::IndexEntry::INDEX_PACKET_OFFSET>().m_data.m_value * legacy_iso13818_1::TS_PACKET_SIZE <= m_chunk.getSize()){
        StorageType start = findPlaintextFragment(
            m_chunk + iter->m_fields.get<IndexData::Index::IndexEntry::INDEX_PACKET_OFFSET>().m_data.m_value * legacy_iso13818_1::TS_PACKET_SIZE
            , iter->m_fields.get<IndexData::Index::IndexEntry::INDEX_PACKET_OFFSET>().m_data.m_value);
        if (start != NULL) {
            unsigned char ptLength = start[0];
            const int lengthFieldSizeInBytes = 2;
            start += 1;     // move from the length field to the start of the data.
            while (ptLength > 0) {
                if (static_cast<unsigned char>(start[1]) > 0) {
                    m_TLVPairList.push_back(TLVPair());
                    TLVPair& tlvPair = m_TLVPairList.back();
                    tlvPair.first = static_cast<PlaintextFragment::ExtType>(start[0]);
                    if(tlvPair.first == PlaintextFragment::ExtType_IV) {
                        //take note of the IV offset, as we will need to replace it if we plan to localise.
                        m_IVOffset = start.getOffset();
                    }
                    legacy_abr::porting::vector<unsigned char> temp;
                    for (int counter = 0; counter < static_cast<int>(start[1]) ; ++counter) {
                        temp.push_back(start[lengthFieldSizeInBytes + counter]);
                    }
                    tlvPair.second = temp;

                    ptLength	-= (static_cast<unsigned char>(start[1]) + lengthFieldSizeInBytes);
                    start		+= (start[1] + lengthFieldSizeInBytes);
                    if (start.eof()) {
                        LOG_ERROR(__FUNCTION__ + " buffer overflow - assuming corrupt entry and discarding");
                        ptLength = 0;
                    }
                } else {
                    // A corrupt entry could get us here so log an error and quit the loop
                    LOG_ERROR("IndexReadingManager::handlePlaintextEntry Corrupt entry encountered.");
                    ptLength = 0;
                }
            }
        }
    }
}

template<typename StorageType>
bool IndexReadingManager<StorageType>::parseFromPATPacket(StorageType &packet) {

    bool result = false;
    if (getEncryptionState(false) == ENCRYPTION_STATE_FILE) {
        StorageType firstIndex = findPlaintextFragment(packet, 0);	// PAT is always first
        if (firstIndex != NULL) {
            if (parseFrom(firstIndex+1)) {
                result = true;
            } else {
                LOG_WARNING("File level encryption, could not parse from plain text fragment.");
            }
        } else {
            LOG_WARNING("File level encryption, could not find plain text fragment.");
        }
    } else if (!m_skipIndexParsing) {
        unsigned short  indexBufferSize = 0;
        indexBufferSize = IndexManager::findIndexSpaceFromPATPacket(packet);
        if (indexBufferSize > 0) {
            if (parseFrom(packet)) {
                result = true;
            } else {
                LOG_WARNING("Not file level encryption.  Parsing index from PAT failed.");
            }
        } else {
            LOG_WARNING("Not file level encyption.  Index buffer size is zero.");
        }
    } else {
        LOG_MESSAGE("Not file level encryption.  Skipping index parsing.");
    }
    return result;
}

template<typename StorageType>
bool IndexReadingManager<StorageType>::parseFromNullPacket(const StorageType &packet, const unsigned long packetOffset) {
    bool result = false;
    if (getEncryptionState(false) == ENCRYPTION_STATE_FILE) {
        if(packetOffset > 0) {
            StorageType nextIndex = findPlaintextFragment(packet, packetOffset);
            if (nextIndex != NULL) {
                if (parseFrom(nextIndex+1)) {
                    result = true;
                }
            }
        }
    } else if(!m_skipIndexParsing) {
        StorageType	pIndexBuffer = packet;
        unsigned short  indexBufferSize = 0;
        indexBufferSize = IndexManager::findIndexSpaceFromNullPacket(pIndexBuffer);
        if (indexBufferSize > 0) {
            if (parseFrom(pIndexBuffer)) {
               result = true;
            }
        }
    } else {
        // other cases ignored: klocwork requires at least a comment in the final else in an if-else-if chain
    }
    return result;
}

template<typename StorageType>
unsigned long IndexReadingManager<StorageType>::parseFrom(const StorageType &buffer) {
    StorageType ptr = buffer;
    m_privHdr.parse(ptr);

    if (m_privHdr.m_fields.get<IndexPrivateSection::TABLE_ID>().m_data.m_value == EXPECTED_TABLE_ID) {
        ptr += IndexPrivateSection::m_size;
        if (ptr.eof()) {
            LOG_ERROR(__FUNCTION__ + " buffer overflow - parse failue");
            return 0;
        } else {
            // parse index data
            unsigned int increment = m_idxData.readDataFrom(ptr);
            if (increment) {
                ptr += increment;
            } else {
                LOG_ERROR(__FUNCTION__ + " Unable to read indices");
                ptr = buffer;
            }
        }
    }

    return (unsigned long)(ptr-buffer);
}

template<typename StorageType>
static bool isChecksumValid(const StorageType &data) {
    bool result = false;
    unsigned char ptLength = data[PlaintextFragment::IDSize];
    // Compare Checksum
    const unsigned char * pTmp = (unsigned char*)&data[0] ;
    short checkSum  = (static_cast<short>(*(pTmp + PlaintextFragment::HdrSize + ptLength))) << 8;
    checkSum |= (static_cast<short>(*(pTmp + PlaintextFragment::HdrSize + ptLength + 1)));
    short expectedCheckSum = IndexManager::getPlaintextFragmentCheckSum(&data[0], PlaintextFragment::HdrSize + ptLength);
    if ((checkSum + expectedCheckSum) == 0) {
        result = true;
    }

    return result;
}


template<typename StorageType>
StorageType IndexReadingManager<StorageType>::findPlaintextFragment(StorageType packet, const unsigned long packetOffset) {
    bool wasFound = false;
    StorageType plaintextStart = findPlaintextFragment(packet, packetOffset, wasFound);
    return (wasFound ? plaintextStart : StorageType());
}

template<typename StorageType>
StorageType IndexReadingManager<StorageType>::findPlaintextFragment(StorageType packet, const unsigned long packetOffset, bool &wasFound) {
    wasFound = false;
    StorageType alignedStart = packet - (packetOffset * legacy_iso13818_1::TS_PACKET_SIZE) % AES128CBC_BLOCKSIZE + AES128CBC_BLOCKSIZE;
    while (alignedStart < packet + legacy_iso13818_1::TS_PACKET_SIZE && !wasFound && !alignedStart.eof()) {
        if(memcmp(&(alignedStart[0]), reinterpret_cast<const void*>(&m_PlaintextFragmentID), PlaintextFragment::IDSize) == 0) {
            if(isChecksumValid(alignedStart)) {
                alignedStart += PlaintextFragment::IDSize;
                if (alignedStart.eof()) {
                    LOG_ERROR(__FUNCTION__ + " buffer overflow");
                }
                wasFound = true;
                if(m_willBeLocalised){
                    persistPlaintext(alignedStart);
                }
            }else {
                LOG_ERROR("Plaintext fragment found, but checksum was invalid.");
                alignedStart += AES128CBC_BLOCKSIZE;
            }
            wasFound = true;
            if(m_willBeLocalised){
                persistPlaintext(alignedStart);
            }
        } else {
            alignedStart += AES128CBC_BLOCKSIZE;
        }
    }
    return alignedStart;
}

template<typename StorageType>
void IndexReadingManager<StorageType>::getIndexData(porting::vector<IndexData::Index> &indexes) const {
    indexes = m_idxData.m_indexes;
}

template<typename StorageType>
EncryptionState IndexReadingManager<StorageType>::getEncryptionData(char &polarity, porting::vector<unsigned char> &iv) {

    // if we have not already parsed out the  IV and polarity then attempt to find them now...
    if (m_iv.empty() && m_encryptionState == ENCRYPTION_STATE_FILE) {

       for (TLVPairList::const_iterator iter = m_TLVPairList.begin();
            iter != m_TLVPairList.end();
            ++iter) {

            switch (iter->first) {
                case PlaintextFragment::ExtType_IV:
                    m_iv = iter->second;
                    break;

                case PlaintextFragment::ExtType_RECM:
                    if (iter->second.size() != 0) {
                        const unsigned char oddPolarityIndicator = 0x81;
                        const unsigned char evenPolarityIndicator = 0x80;
                        const unsigned char polarityValue = iter->second[0];
                        if (polarityValue == oddPolarityIndicator) {
                            m_polarity = 1;
                        } else if (polarityValue == evenPolarityIndicator) {
                            polarity = 0;
                        } else {
                            LOG_ERROR("RECM Table ID does not equal 0x80 or 0x81");
                        }
                    } else {
                        LOG_ERROR("No polarity set");
                    }
                    break;

                default:
                  // ignore default case: klocwork requires at least a comment in the default block
                  break;
            }
        }
    }

    // Set the return values
    iv = m_iv;
    polarity = m_polarity;

    return m_encryptionState;
}

template<typename StorageType>
unsigned long IndexReadingManager<StorageType>::getTotalChunkDuration() {
    unsigned long duration = 0;
    for (legacy_abr::porting::vector<IndexData::Index>::iterator indexIter = m_idxData.m_indexes.begin();
        indexIter != m_idxData.m_indexes.end();
        ++indexIter) {
        duration += indexIter->m_fields.get<IndexData::Index::INDEX_DURATION>().m_data.m_value;
    }
    return duration;

}

template<typename StorageType>
bool IndexReadingManager<StorageType>::getParsedOk() const {
    return m_parsedOk;
}

template<typename StorageType>
void IndexReadingManager<StorageType>::updatePlaintext(const PreprocessInfo &preprocessInfo) {

    if(m_willBeLocalised) {

        // Generate an up to date plaintext identifier.
        getPlaintextFragmentIdentifier(m_chunk, m_PlaintextFragmentID);

        for(porting::list<PlaintextEntry>::const_iterator ptIter = m_persistedPlaintexts.begin();
            ptIter != m_persistedPlaintexts.end();
            ++ptIter) {

            StorageType ptPoint = m_chunk;
            ptPoint.setOffset(ptIter->first);
            // insert plaintext id in previous 8 bytes
            for (size_t counter = 0; counter < PlaintextFragment::IDSize; ++counter) {
                (m_chunk + (ptPoint.getOffset() - PlaintextFragment::IDSize + counter))[0] = m_PlaintextFragmentID.id[counter];

            }

            // reinstate the plaintext.
            int charToReplace = 0;
            for(porting::vector<unsigned char>::const_iterator charIter = ptIter->second.begin();
                charIter != ptIter->second.end();
                ++charIter) {

                ptPoint[charToReplace] = *charIter;
                ++charToReplace;
            }
            // if we have an IV offset, and it falls in this plaintext fragment, update it.
            if ((m_IVOffset != -1) &&
                static_cast<long>(ptPoint.getOffset()) <= m_IVOffset &&
                static_cast<long>(ptPoint.getOffset() + ptIter->second.size()) > m_IVOffset) {

                // IV belongs in here. Overwrite it.
                StorageType start = m_chunk;
                start.setOffset(m_IVOffset);
                unsigned int ivSize = static_cast<unsigned int>(start[1]);
                if (ivSize == preprocessInfo.m_iv.size()) {
                    for (unsigned int counter = 0; counter < ivSize ; ++counter) {
                        enum {lengthFieldSize = 2};
                        start[lengthFieldSize + counter] = preprocessInfo.m_iv[counter];
                    }
                } else {
                    LOG_ERROR("IV's do not match size!!!");
                }
            }

            //update checksum
            updateChecksum(ptPoint - PlaintextFragment::IDSize);
        }
    }
}

template<typename StorageType>
void IndexReadingManager<StorageType>::persistPlaintext(StorageType storage) {

    const unsigned char plaintextSize = storage[0];
    int counter = 0;
    porting::vector<unsigned char> plaintext;
    while (counter <= static_cast<int>(plaintextSize)) {
        plaintext.push_back(storage[counter]);
        ++counter;
    }

    LOG_MESSAGE("plaintext size is " + porting::lexical_cast<porting::string>(static_cast<int>(plaintextSize)) + " we are storing a total of "
        + porting::lexical_cast<porting::string>(plaintext.size()));
    m_persistedPlaintexts.push_back(PlaintextEntry());
    m_persistedPlaintexts.back().first = storage.getOffset();
    m_persistedPlaintexts.back().second = plaintext;

}

template<typename StorageType>
void IndexReadingManager<StorageType>::updateChecksum(StorageType storage) {

    unsigned char ptLength = storage[PlaintextFragment::IDSize];
    short checkSum = 0 - IndexManager::getPlaintextFragmentCheckSum(&storage[0], PlaintextFragment::HdrSize + ptLength);
    unsigned char checkSum1 = static_cast<unsigned char>(checkSum >> 8);
    unsigned char checkSum2 = static_cast<unsigned char>(checkSum);
    (storage + PlaintextFragment::HdrSize + ptLength)[0] = checkSum1;
    (storage + PlaintextFragment::HdrSize + ptLength)[1] = checkSum2;

}

} //abr

#endif
