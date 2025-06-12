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

#pragma once
#include "EncryptionState.h"
#include "IndexManager.h"
#include "ContiguousBuffer.h"
#include "Primitive.h"

namespace legacy_abr {

/// Forward declarations
struct PreprocessInfo;


template<typename StorageType>
class IndexReadingManager : public IndexManager {
public:
    typedef porting::pair<PlaintextFragment::ExtType, porting::vector<unsigned char> > TLVPair;
    typedef porting::list<TLVPair> TLVPairList;
    typedef porting::pair<unsigned long, porting::vector<unsigned char> > PlaintextEntry;

    /**
     * Create a null instance of index reading manager.
     * Use initialize to finish construction and make object useful.
     */
    IndexReadingManager();

    /**
     * Constructor
     * @param[IN] _chunk pointer to the target chunk
     * @param[IN] _chunkLength length of the chunk
     */
    IndexReadingManager(StorageType &chunk, const unsigned long chunkLength);

    /**
     * Destructor.
     */
    virtual ~IndexReadingManager();

    /**
     * Initialize the index reading manager with the chunk it will process.
     * @param chunk The chunk to process.
     * @param chunkLength The length of the chunk to process.
     */
    void initialize(StorageType &chunk, const unsigned long chunkLength);

    /**
     * Stub initializer for non-TS payload downloaded segments.
     * @param[in] encryptionState state to which we'll force the decryption engine.
     */
    void initialize(EncryptionState encryptionState);

    /**
     * Start parsing the embedded indexes and extended plaintext fragment.
     * param[in] skipIndexParsing true if indexes will be ignored (i.e. when forcing PCR segmentation).
     * param[in] isDownloadFile true if file is for download, not playback.
     * @return    Returns true if success
     */
    bool autoParse(const bool skipIndexParsing, const bool isDownloadFile);

    /**
     * Get index_data() of index_private_section. Will be invalid before parsing.
     * @param indexes reference to IndexData structure to be populated
     */
    void getIndexData(porting::vector<IndexData::Index> &indexes) const;
    
    /**
     * Get the encryption data
     * @param[out] polarity The polarity of the encryption (not modified if the encryption state is unknown or clear)
     * @param[out] iv The initialisation vector (not modified if the encryption state is unknown or clear)
     * @return The current encryption state
     */
    EncryptionState getEncryptionData(char &polarity, porting::vector<unsigned char> &iv);

    /**
     * Get the total size of the chunk by accumulating the indexSizeInMs values.
     * @return the total size of the chunk in MS.
     */
    unsigned long getTotalChunkDuration();

    /**
     * Return if the chunk has been successfully parsed.
     * @return True if the chunk has been successfully parsed.
     */
    bool getParsedOk() const;

    /**
     * Update plaintext fragment.
     * @param[in] preprocessInfo struct containing the new IV.
     */
    void updatePlaintext(const PreprocessInfo &preprocessInfo);

    /**
     * Get the encryption state of the associated segment
     * @reEvaluateState A flag indicating that we should re-parse the content rather than take the stored encryption status
     * @return The encryption state of the associated segment
     */
    EncryptionState getEncryptionState(const bool reEvaluateState);
    
private:

    /**
     * Handles a plaintext entry once its been found
     * @param [in] iter the iterator of index entries
     */
    void handlePlaintextEntry(legacy_abr::porting::vector<IndexData::Index::IndexEntry>::iterator iter);

    /**
     * Helper method to parse MPEG2 header and PAT
     * @param[IN] _packet A pointer to the target packet
     * @return Return true if success
     */
    bool parseFromPATPacket(StorageType &packet);

    /**
     * Helper method to parse MPEG2 header and NULL packet
     * @param[IN] _packet A pointer to the target packet
     * @param[IN] _packetOffset An offset of the packet (must be given for file level encrypted chunk)
     * @return Return true if success
     */
    bool parseFromNullPacket(const StorageType &packet, const unsigned long packetOffset = 0);
    
    /**
     * Get index information from the given buffer
     * @param[IN] _buffer A pointer to a index data in binary form
     * @return Read size
     */
    virtual unsigned long parseFrom(const StorageType &buffer);
    
    /**
     * Find a plaintext fragment in a packet
     * @param[IN] _packet Target packet
     * @param[IN] _packetOffset offset of the packet
     * @return Starting point of a plaintext fragment in the packet
     */
    StorageType findPlaintextFragment(StorageType packet, const unsigned long packetOffset);

     /**
     * Find a plaintext fragment in a packet
     * @param[IN] _packet Target packet
     * @param[IN] _packetOffset offset of the packet
     * @param[IN] wasFound True if a new plaintext fragment was found.
     * @return Starting point of a plaintext fragment in the packet
     */
    StorageType findPlaintextFragment(StorageType packet, const unsigned long packetOffset, bool &wasFound);
    
    /**
     * Store the plaintext fragments so they can be restored after localistation.
     * @param[in] storage The container containing the current chunk.
     */
    void persistPlaintext(StorageType storage);

    /**
     * Update the checksum of the plaintext currently pointed at.
     * @param[in] storageType the container containing the chunk.
     */
    void updateChecksum(StorageType storageType);

    /**
     * Chunk pointer and length
     */
    StorageType m_chunk;
    Primitive<unsigned long> m_chunkLength;
    
    /**
     * check newly parsed index will be merged on the previous one
     * So if you turn on this, you will be able to execute serial
     * parseFromXXXPacket() and get the result at the end of process
     * autoParse() will automatically turn on this flag.
     */
    Primitive<bool> m_accumulationMode;        
    
    /** 
     * A member to hold the known encryption level of the file
     */
    Primitive<EncryptionState, ENCRYPTION_STATE_UNKNOWN> m_encryptionState;
    
    /**
     * A list of plaintext fragments
     */
    TLVPairList m_TLVPairList;
    
    /**
     * Plaintext Fragment Identifier
     */
    PlaintextFragment::ID m_PlaintextFragmentID;
    
    /**
     * A flag to stop us parsing the indexes if they will be ingnored anyway.
     */
    bool m_skipIndexParsing;

    /**
     * A flag to indicate if the chunk has been parsed successfully.
     */
    Primitive<bool> m_parsedOk;
    
    /**
     * Location of embedded initialisation vector : -1 if doesn't exist
     */
    Primitive<long, -1> m_IVOffset;
    
    /**
     * List of the maintained plaintext fragments.
     */
    porting::list<PlaintextEntry> m_persistedPlaintexts;

    /**
     * Will the chunk this irm is associated with be localised.
     */
    Primitive<bool> m_willBeLocalised;
    
    /// Holds the polarity of the current chunk
    Primitive<char> m_polarity;
    
    /// Holds the IV of the current chunk
    porting::vector<unsigned char> m_iv;
    
    /// Keeps track of how many null packets have been parsed
    Primitive<unsigned int> m_nullPacketsRead;
    
    // Keep track of the last index parsed
    Primitive<unsigned int> m_lastIndexProcessed;
};

} //abr

#include "IndexReadingManagerInline.h"

