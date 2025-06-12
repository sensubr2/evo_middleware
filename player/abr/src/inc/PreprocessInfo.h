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
#ifndef PREPROCESSINFO_H
#define PREPROCESSINFO_H

#include "ABR.h"
#include "EncryptionMethod.h"
#include "InitializationVector.h"
#include "Primitive.h"
#include "ByteRangeUri.h"
#include "PaddingInfo.h"
#include "Uri.h"
#include "CsmLicense.h"
#include "ScatterCursor.h"

namespace abr {

    /**
     * A collection of helper functions for ABR_ENCRYPTION_FLAGS
     */
    struct EncryptionFlags
    {
        /**
         * @param original Combination of one or more ABR_ENCRYPTION_FLAGS
         * @param flag Flag to test for
         * @returns true if flag is set in original, eg (original & flag) == flag
         */
        static bool isSet(int original, ABR_ENCRYPTION_FLAGS flag);
        /**
         * @param original Combination of one or more ABR_ENCRYPTION_FLAGS
         * @param flag Flag to add
         * @returns Combination of original and flag, eg (original | flag)
         */
        static ABR_ENCRYPTION_FLAGS setFlag(int original, ABR_ENCRYPTION_FLAGS flag);
        /**
         * @param original Combination of one or more ABR_ENCRYPTION_FLAGS
         * @param flag Flag to remove
         * @returns Combination of original and flag, eg (original | ~flag)
         */
        static ABR_ENCRYPTION_FLAGS clearFlag(int original, ABR_ENCRYPTION_FLAGS flag);
        
        /**
         * @param original Combination of one or more ABR_ENCRYPTION_FLAGS
         * @returns True if ABR_FIRST_ENCRYPTED_SECTION is present
         */
        static bool isFirstSection(int original);
        /**
         * @param original Combination of one or more ABR_ENCRYPTION_FLAGS
         * @returns True if ABR_LAST_ENCRYPTED_SECTION is present
         */
        static bool isLastSection(int original);
        /**
         * @param original Combination of one or more ABR_ENCRYPTION_FLAGS
         * @returns True if no flags are present, eg ABR_CLEAR_FLAGS_ENCRYPTED_SECTION
         */
        static bool isClear(int original);

        /**
         * @param original Combination of one or more ABR_ENCRYPTION_FLAGS
         * @returns ABR_FIRST_ENCRYPTED_SECTION
         */
        static ABR_ENCRYPTION_FLAGS setFirstSection(int original);
        /**
         * @param original Combination of one or more ABR_ENCRYPTION_FLAGS
         * @returns original without ABR_FIRST_ENCRYPTED_SECTION or ABR_LAST_ENCRYPTED_SECTION but with ABR_MIDDLE_ENCRYPTED_SECTION
         */
        static ABR_ENCRYPTION_FLAGS setMiddleSection(int original);
        /**
         * @param original Combination of one or more ABR_ENCRYPTION_FLAGS
         * @returns original without ABR_MIDDLE_ENCRYPTED_SECTION but with ABR_LAST_ENCRYPTED_SECTION
         */
        static ABR_ENCRYPTION_FLAGS setLastSection(int original);
        /**
         * @param original Combination of one or more ABR_ENCRYPTION_FLAGS
         * @returns ABR_CLEAR_FLAGS_ENCRYPTED_SECTION
         */
        static ABR_ENCRYPTION_FLAGS setClear(int original);

        /**
         * @param original Combination of one or more ABR_ENCRYPTION_FLAGS
         * @returns original without ABR_LAST_ENCRYPTED_SECTION, may be first or middle
         */
        static ABR_ENCRYPTION_FLAGS ensureEncryptedNotLast(int original);

        /**
         * @param flags Combination of one or more ABR_ENCRYPTION_FLAGS
         * @returns string describing flags for logging
         */
        static porting::string toString(int flags);
    };
        

/**
 * A structure to hold preprocess information
 */
struct PreprocessInfo {
    
    /**
     * Default constructor
     */
    PreprocessInfo();

    /**
     * copy constructor. This copy constructor will perform a deep copy.
     */
    PreprocessInfo(const PreprocessInfo& other);
    
    /**
     * Clone data from other. This function will perform a deep copy.
     */
    void clone(const PreprocessInfo& other);

    /**
     * Clone the items that make up drmMetadataEntries from other. This function will perform a deep copy.
     */
    void cloneDrmMetadata(const PreprocessInfo& other);

    /**
     * Copies required values from results of preprocess callback
     * @param afterPreprocess Structure returned from preprocess call or notification of async preprocess complete
     * @returns reference to this object
     */
    PreprocessInfo& updateAfterPreprocess(const ABR_PREPROCESS_INFO * const afterPreprocess);
    /**
    * Copies required values from results of preprocess callback
    * @param original Original object before preprocess call
    * @param afterPreprocess Structure returned from preprocess call or notification of async preprocess complete
    * @returns new Preprocess object
    */
    static PreprocessInfo updateAfterPreprocess(const PreprocessInfo& original, const ABR_PREPROCESS_INFO * const afterPreprocess);
    /**
     * Destructor
     */
    ~PreprocessInfo() {
    };
    /**
     * Conversion operator for API equivilent.
     * @return ABR_PREPROCESS_INFO representation of this struct.
     */
    operator ABR_PREPROCESS_INFO() const;
    /**
     * A method to clear the data
     */
    void clear();
    /// Check if the initial values are set. This function is not for a general purpose.
    bool isInitialised();

    /// Check if the context handles partial data only like i-frame only trick mode.
    bool handlingPartialData();
    /// Check section type
    bool isFirstEncryptedSection() const;
    /// Check section type
    bool isLastEncryptedSection() const;
    /// Get reference to PartialData object
    PartialData& getPartialData();
    /// Get encryption method
    crypt::EncryptionMethod getEncryptionMethod() const;
    /// Set encryption method
    void setEncryptionMethod(crypt::EncryptionMethod method);
    /// Set polarity
    void setPolarity(bool isOdd);
    /// Get section info flag
    int getSectionInfoFlag() const;
    /**
     * Apply section info flag to the exisiting flags.
     * ABR_FIRST_ENCRYPTED_SECTION and ABR_END_ENCRYPTED_SECTION can be set together.
     * If you set ABR_MIDDLE_ENCRYPTED_SECTION, FIRST and END will be disabled, vice versa
     */
    void applySectionInfoFlag(ABR_ENCRYPTION_FLAGS flag);
    /// Check if the reference PTS is ABR_PTS_90_KHZ_UNDEFINED
    bool isReferencePtsUndefined() const;
    /// Get the reference PTS
    ABR_PTS_90_KHZ getReferencePts() const;
    /// Set the reference PTS
    void setReferencePts(ABR_PTS_90_KHZ pts);
    /// Check if the subtitle mapping PTS is ABR_PTS_90_KHZ_UNDEFINED
    bool isSubtitleMappingPtsUndefined() const;
    /// Get the subtitle mapping PTS
    ABR_PTS_90_KHZ getSubtitleMappingPts() const;
    /// Set the subtitle mapping PTS
    void setSubtitleMappingPts(ABR_PTS_90_KHZ pts);
    /// Get Stream ID
    int getStreamID() const;
    /// Set Stream ID
    void setStreamID(int id);
    /// Get IV
    const crypt::InitializationVector& getIV() const;
    /// Set IV from another InitializationVector
    void setIV(const crypt::InitializationVector& newIV, bool forceOverride = false);
    /// Set IV from a character array
    void setIV(const unsigned char* bytes, size_t length);
    /// Get Key URI
    const Uri& getKeyUri() const;
    /// Set Key URI
    void setKeyUri(const Uri& keyUri);
    /// Set the Keyid
    void setKid(unsigned char* kid, size_t kidLength);
    /**
     * Set the pssh boxes - note that this is a shallow copy and the box data is still owned by the segment parser!
     * In the unlikely event that the ScatterCursor is not contiguous, we will copy anyway
     */
    void borrowPsshBoxes(const porting::vector<ScatterCursor>& psshBoxes);
    /// set pssh boxes, with copy
    void copyPsshBoxes(const porting::vector<porting::vector<char> >& psshBoxes);

    /// Set CSM License
    void setCsmLicense(const porting::shared_ptr<CsmLicense>& license) { m_csmLicense = license; }
    /// get CSM License
    const porting::shared_ptr<CsmLicense>& getCsmLicense() const { return m_csmLicense; }
    /**
     * Ensures that if the CSM License has been provided, that it is in the Drm Metadata structure
     * Checks that the license is present, and that it is only added to one Start-of-Chunk
     * @returns true if the license has been added (even if compiled without Drm Metadata support)
     */
    bool addCsmLicenseToDrmMetadata();

    /// Set the HLS key tags from the playlist
    void setKeyTags(const porting::vector<porting::string>& keyTags);

private:
    /**
     * Assign operator overloading
     */
    void operator=(const PreprocessInfo& other);
    /// The encryption method marked in the downloadable segment.
    Primitive<crypt::EncryptionMethod, crypt::ENCRYPTION_METHOD_UNKNOWN> m_encryptionMethod;
    /// Current ECM polarity.
    Primitive<bool> m_oddPolarity;
    /// Current IV value.
    crypt::InitializationVector m_iv;
    /// Current section info flag.
    Primitive<int, ABR_CLEAR_FLAGS_ENCRYPTED_SECTION> m_sectionInfoFlag;
    /// The first pts from the segment
    Primitive<ABR_PTS_90_KHZ, ABR_PTS_90_KHZ_UNDEFINED> m_referencePts;
    /// Pts used in mapping to subtitle caption time in WebVTT
    Primitive<ABR_PTS_90_KHZ, ABR_PTS_90_KHZ_UNDEFINED> m_subtitleMappingPts;
    /// The stream Id
    Primitive<int, 0> m_streamId;
    /// Information about the byte readjustment after the decryption
    PartialData m_partialData;
    /// The uri needed to retrieve the decryption key
    Uri m_keyUri;

    // dash
    porting::vector<unsigned char> m_keyId;

    /// Helper class that provides a contiguous buffer if ScatterCursor points to multiple blocks
    class ContiguousBox {
        ScatterCursor m_sourceBox;
        bool m_sourceBoxIsContiguous;
        const char* m_data;
        porting::vector<char> m_contiguousStorage;
    public:
        ContiguousBox();
        ContiguousBox(const ScatterCursor& box);
        ContiguousBox(const char* boxData, porting::uint64_t length);
        ContiguousBox(const ContiguousBox& other);
        ContiguousBox& operator=(const ContiguousBox& other);
        ~ContiguousBox();

        char* getData() const;
        int getLength() const;
    };
    /// list of pssh box data
    porting::vector<ContiguousBox> m_psshBoxes;

    //hls
    porting::vector<porting::string> m_keyTags;
    /// The license provided via CSM Http Header
    porting::shared_ptr<CsmLicense> m_csmLicense;
    /// String to pass to ABR_PREPROCESS_INFO drmMetadataEntry as the HLS license 
    porting::string m_csmLicenseStr;

    /// Array of DRM Metadata entries to expose via the C interface
    mutable porting::vector<char*> m_drmMetadataToExpose;
    mutable porting::vector<int> m_drmMetadataLengthsToExpose;
    mutable porting::vector<int> m_drmMetadataTypesToExpose;
    /// Flag that controls if updateMetadataToExpose() needs to update m_drmMetadata* vectors
    mutable Primitive<bool> m_drmMetadataToExposeIsStale;
    /// updates the m_drmMetadata* vectors - note mutates const object
    void updateMetadataToExpose() const;
};

}   // namespace abr

#endif

