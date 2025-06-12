/*
 * Copyright (c) 2017: NDS Limited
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

/**
*******************************************************************************
 * Header associated with the ISO-BMFF Box class.  This class contains the
 * methods and data which are associated with each "box" contained in a DASH
 * ISO-BMFF file (otherwise known as a fragment)
 *
 * There are two primary files that contain the methods and routines which
 * support and comprise the IsoBmffBox class.  The first is IsoBmffBox, the
 * second is IsoBmffBoxDefs.  The former contains base infrastructure and
 * factory classes.  The later (this file) contains methods that are
 * specific to individual box types.
 *
 * @file IsoBmffBoxDefs.h
 * @date February 8, 2013
 *
 * $Id: $
 *
********************************************************************************
 */

#ifndef ISOBMFF_ENCRYPTION_DEFS_H
#define ISOBMFF_ENCRYPTION_DEFS_H

#include "AbrCommon.h"
#include "PortableObjects.h"
#include "VectorMap.h"
#include "ScatterCursor.h"
#include "IsoBmffBox.h"
#include "PCR.h"
#include "InitializationVector.h"

/**
 * iso23001: Common encryption in ISO base media file format files; Part 7
 */
namespace iso23001_7 {

    using namespace abr;
    using namespace iso14496_12;

    /**
     * Storage for 16-byte Key ID values
     */
    struct KeyId {
        uint8_t _data[16];

        /**
         * Zero-initialised constructor
         */
        KeyId() {
            memset(_data, 0, 16);
        }

        /**
         * Copies Key ID value into vector
         * @param v Target vector, will be size == 16 after this call
         */
        void toVector(std::vector<uint8_t>& v) const {
            v.assign(_data, _data + 16);
        }
    };

    /**
     * Accessor for structure in the Sample Group Descriptor Box
     * Defined in section 6 of ISO 23001-7
     * These values override the default values providied by the 'tenc' box
     * Different samples can have different entries
     * This is most useful with Pattern based encryption or constant IV, neither of which have been implemented here
     */
    class CencSampleEncryptionInformationGroupEntry {
    public:
        CencSampleEncryptionInformationGroupEntry(ScatterCursor& cursor);

        // @return the IV size to be used per sample.
        uint8_t getPerSampleIVSize() const { return m_perSampleIVSize;}
        // @return the KeyId to be used per sample.
        KeyId getKeyId() { return m_KID; }
        // @return the default isProtected flag to be used per sample.
        uint8_t getProtected() const { return m_isProtected; }
        // @return the number of encrypted blocks
        uint8_t getCryptByteCount() const { return m_cryptByteBlock; }
        // @return the number of non encrypted blocks
        uint8_t getSkipByteBlock() const { return m_skipByteBlock; }
        // @return the IV per sample
        abr::crypt::InitializationVector getPerSampleIV() const { return m_constantIV; }
    private:
        // For use in CENC only
        Primitive<uint8_t> m_cryptByteBlock;
        Primitive<uint8_t> m_skipByteBlock;
        Primitive<uint8_t> m_constantIVSize;
        abr::crypt::InitializationVector m_constantIV;

        // For use in both CENC & PIFF
        Primitive<uint8_t> m_isProtected; // This can also be know as Algorithm ID, 0:clear, 1:CTR, 2:CBC.
        Primitive<uint8_t> m_perSampleIVSize;
        KeyId m_KID;
    };

/**
 * The protected system specific header box.
 * Contains information specific the the encryption system being used.
 */
class Pssh : public Leaf {
public:
    /**
     * Constructor to be used by IsoBmffBox factory.
     * @param ScatterCursor for access to underlying memory (reference)
     * @param boxSz Box size discovered in box header
     * @param hdrSz Size of box header legal values are 8 or 16 (extended header)
     * @param cursor Pointer to start of box within larger data buffer
     * @param fb Pointer to IsoBmffFragment that this box is part of
     * @param parent Pointer to parent box.  Null if this is top level box
     */
    Pssh(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent);

    /**
     * Simple destructor
     */
    ~Pssh() {};

    // Creates a box of type pssh.
    static IsoBmffBox* createBox(ScatterCursor &cursor, int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new Pssh(cursor, boxSz, hdrSz, parent);
    }

    uint8_t* getSystemId(uint8_t& size) {
        size = 16; return m_systemId;
    }

    ScatterCursor getPsshData() const { return m_dataBlock; }
private:
    // The unique identifier for the encryption system being used.
    uint8_t m_systemId[16];
    // They keys available to be used on this content.
    porting::vector<KeyId> m_keyIds;

    ScatterCursor m_dataBlock;
};

/**
 * The track encryption box.
 * This holds information specific to the entire track, such as default values, or algorithm type
 */

class Tenc : public Leaf {
public:
    /**
     * Constructor to be used by IsoBmffBox factory.
     * @param ScatterCursor for access to underlying memory (reference)
     * @param boxSz Box size discovered in box header
     * @param hdrSz Size of box header legal values are 8 or 16 (extended header)
     * @param cursor Pointer to start of box within larger data buffer
     * @param fb Pointer to IsoBmffFragment that this box is part of
     * @param parent Pointer to parent box.  Null if this is top level box
     */
    Tenc(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent);

    /**
     * Simple destructor
     */
    ~Tenc() {};

    static IsoBmffBox* createBox(ScatterCursor &cursor, int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new Tenc(cursor, boxSz, hdrSz, parent);
    }

    // @return the default IV size to be used per sample.
    uint8_t getDefaultPerSampleIVSize() const { return m_defaultPerSampleIVSize;}
    // @return the default keyId to be used per sample.
    KeyId getDefaultKeyId() {return m_defaultKID; }
    // @return the default isProtected flag to be used per sample.
    uint8_t getDefaultProtected() const { return m_isProtected; }
    // More getters will need to be added as more things are used
private:
    // For use in CENC only
    Primitive<uint8_t> m_defaultCryptByteBlock;
    Primitive<uint8_t> m_defaultSkipByteBlock;
    Primitive<uint8_t> m_defaultConstantIVSize;
    abr::crypt::InitializationVector m_defaultConstantIV;

    // For use in both CENC & PIFF
    Primitive<uint8_t> m_isProtected; // This can also be know as Algorithm ID, 0:clear, 1:CTR, 2:CBC.
    Primitive<uint8_t> m_defaultPerSampleIVSize;
    KeyId m_defaultKID;

};

//Small structure to describe the format of each subsample data portion
struct SencSubSampleEntry {
    Primitive<uint16_t> _bytesOfClearData;
    Primitive<uint32_t> _bytesOfEncryptedData;
};

// Small structure to describe each sample
struct SencSample {
    // The IV used to decrypt this sample
    abr::crypt::InitializationVector m_initializationVector;
    // The size of the entirity of this sample
    Primitive<uint32_t> m_sampleSize;
    // The subsample portions that comprise this sample
    porting::vector<SencSubSampleEntry> _entries;

    /**
     * Helper for parsing data via SampleAuxiliaryInformation
     * aligned(8) class CencSampleAuxiliaryDataFormat
     * {
     *    unsigned int(IV_size*8) InitializationVector;
     *    if ( sample_info_size > IV_size )
     *    {
     *       unsigned int(16) subsample_count;
     *       {
     *          unsigned int(16) BytesOfClearData;
     *          unsigned int(32) BytesOfEncryptedData;
     *       } [ subsample_count ]
     *    }
     * }
     *
     * @param[in] sc Buffer containing the data for this SampleAuxiliaryInformation
     * @param[in] IV_size Number of bytes used for the initialization vector
     * @param[in] sample_info_size Number of bytes used for the whole block of SampleAuxiliaryInformation
     * @returns true if the amount of data in the subsample data matches the full sample length, false indicates a mismatch between sample and subsample
     */
    bool parseFromSampleAuxiliaryData(ScatterCursor &sc, uint8_t IV_size, uint8_t sample_info_size, uint32_t sizeOfSample);
};

/**
 * The Sample encryption box.
 * Used to provide all the information specific to a each sample.
 */
class Senc : public Leaf {
public:
    /**
     * Constructor to be used by IsoBmffBox factory.
     * @param ScatterCursor for access to underlying memory (reference)
     * @param boxSz Box size discovered in box header
     * @param hdrSz Size of box header legal values are 8 or 16 (extended header)
     * @param cursor Pointer to start of box within larger data buffer
     * @param fb Pointer to IsoBmffFragment that this box is part of
     * @param parent Pointer to parent box.  Null if this is top level box
     */
    Senc(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent);

    /**
     * Simple destructor
     */
    ~Senc() {};

    static IsoBmffBox* createBox(ScatterCursor &cursor, int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new Senc(cursor, boxSz, hdrSz, parent);
    }

    // @Returns the algorithmId (not encrypted, CBC, CTR)
    uint32_t getAlgorithmId() const { return m_algorithmId;}
    // @return the IV size used for each sample
    uint8_t getIVSize() const {return m_IVSize;}
    // @return the keyId for these samples
    KeyId getKeyId() { return m_KID; }
    // @return true if subsample encryption is used in the current fragment
    bool isSubsampleEncryption() const { return m_subSampleEncryption;}
    // @return the 'n'th SencSample structure, or an empty one if not available
    SencSample getSencSampleAt(size_t offset) { return offset < m_samples.size() ? m_samples[offset] : SencSample();}
private:
    // The algorithmId (not encrypted, CBC, CTR)
    Primitive<uint32_t> m_algorithmId;
    // The IV size for these samples
    Primitive<uint8_t> m_IVSize;
    // The KeyId for these samples
    KeyId m_KID;
    // If these samples are sub-sample encrypted
    Primitive<bool> m_subSampleEncryption;
    // Container of all the samples
    porting::vector<SencSample> m_samples;
};

/**
* Struct used to describe an encrypted sample
* See ABR_CENC for details
*/
struct CENC : public abr::Allocatable {

    Primitive<unsigned char, 1> _flags; // We currently support this mode
    KeyId _keyId;
    uint32_t _schemeType;
    Primitive<unsigned char, 0> _encryptedBlockCount;
    Primitive<unsigned char, 0> _skipBlockCount;
    Primitive<unsigned char, 0> _ivSize;
    abr::crypt::InitializationVector _iv;

    struct NalLength {
        Primitive<uint32_t, 0> length;
        Primitive<uint8_t, 0> type;
        Primitive<bool, false> toCombineWithNext;
    };

    struct SubSample {
        Primitive<unsigned short, 0> _clearByteCount;
        Primitive<unsigned int, 0> _encryptedByteCount;
        NalLength _nalLength;
    };
    porting::list<SubSample> subSamples;

    CENC() {}

    CENC(const CENC& cenc) {
        _flags = cenc._flags;
        _keyId = cenc._keyId;
        _schemeType = cenc._schemeType;
        _encryptedBlockCount = cenc._encryptedBlockCount;
        _skipBlockCount = cenc._skipBlockCount;
        _ivSize = cenc._ivSize;
        _iv = cenc._iv;
        subSamples = cenc.subSamples;
    }

    /**
     * Add clear bytes to SubSamples in the CENC member structure in order to reflect changes in the samples buffer
     * @param[in] it is the iterator of the subSamples list where the clear bytes subSample will be added
     * @param[in] clearBytesToAdd is the total number of clear bytes that we'll create subSamples for
     * @param[in] nalLength contains the length of NAL after the start code and the NAL type of the new subsample
     */
    void addClearSubSamples(porting::list<SubSample>::iterator it, uint64_t clearBytesToAdd, NalLength* nalLength = NULL);

    /**
     * Add clear bytes to SubSamples in the CENC member structure in order to reflect changes in the samples buffer
     * @param[in] cursorOffset is the offset of the sample cursor's current position where the clear bytes will be added
     * @param[in] clearBytesToAdd is the total number of clear bytes that we'll create subSamples for
     * @param[in] nalLength contains the length of NAL after the start code and the NAL type of the new subsample
     */
    void addClearSubSamples(uint32_t cursorOffset, uint64_t clearBytesToAdd, NalLength* nalLength = NULL);

    /**
     * Subtract bytes from SubSamples in the CENC member structure to reflect changes in the samples buffer
     * @param[in] cursorOffset is the offset of the sample cursor's current position where the bytes will be subtracted
     * @param[in] skipBytes is the number of bytes to subtract from the original subSample
     */
    void subtractBytesFromSubSamples(uint32_t cursorOffset, uint32_t skipBytes);

    /**
    * Split a SubSample in the CENC member structure into two subSamples to reflect changes in the samples buffer
    * @param[in] cursorOffset is the offset of the sample cursor's current position that shows the subSample to be split
    * @param[in] firstSubSampleBytes is the number of bytes of the first subSample
    */
    void splitSubSamples(uint32_t cursorOffset, uint32_t firstSubSampleBytes);

    /**
     * Converts an iso23001_7::CENC object to ABR_CENC and ABR_NAL_LENGTH
     * @param[out] dstCenc is the ABR_CENC output
     * @param[out] dstSubSamples are the subSamples of the CENC structure
     * @param[out] dstNalLengths is the nal lengths output
     */
    void assignToAbrCencAndNalLengths(ABR_CENC& dstCenc, porting::vector<ABR_CENC::SubSample>& dstSubSamples, porting::vector<ABR_NAL_LENGTH>* dstNalLengths = NULL);

    /**
     * Sets the NAL types of the subsamples based on the cursor's data
     * @param[in] codec base class that will understand nal formatting depending on use of h264 or H265 encoding (different nal structures used)
     * @param[in] cursor the input cursor
     */
    void setNalTypes(iso14496_12::IsoCodec* codec, const ScatterCursor& cursor);
};

} // namespace iso23001_7

#endif /* ISOBMFF_ENCRYPTION_DEFS_H_ */
