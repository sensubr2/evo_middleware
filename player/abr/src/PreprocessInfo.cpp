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

#include "PreprocessInfo.h"
#include "Base64String.h"

namespace abr {

    bool EncryptionFlags::isSet(int original, ABR_ENCRYPTION_FLAGS flag) {
        return (original & flag) == flag;
    }

    ABR_ENCRYPTION_FLAGS EncryptionFlags::setFlag(int original, ABR_ENCRYPTION_FLAGS flag) {
        return static_cast<ABR_ENCRYPTION_FLAGS>(original | flag);
    }

    ABR_ENCRYPTION_FLAGS EncryptionFlags::clearFlag(int original, ABR_ENCRYPTION_FLAGS flag) {
        return static_cast<ABR_ENCRYPTION_FLAGS>(original & ~flag);
    }

    bool EncryptionFlags::isFirstSection(int original) {
        return isSet(original, ABR_FIRST_ENCRYPTED_SECTION);
    }

    bool EncryptionFlags::isLastSection(int original) {
        return isSet(original, ABR_LAST_ENCRYPTED_SECTION);
    }

    bool EncryptionFlags::isClear(int original) {
        return (original == ABR_CLEAR_FLAGS_ENCRYPTED_SECTION);
    }

    ABR_ENCRYPTION_FLAGS EncryptionFlags::setFirstSection(int original) {
        return ABR_FIRST_ENCRYPTED_SECTION;
    }

    ABR_ENCRYPTION_FLAGS EncryptionFlags::setMiddleSection(int original) {
        return ABR_MIDDLE_ENCRYPTED_SECTION;
    }

    ABR_ENCRYPTION_FLAGS EncryptionFlags::setLastSection(int original) {
        return setFlag(
            clearFlag(original, ABR_MIDDLE_ENCRYPTED_SECTION),
            ABR_LAST_ENCRYPTED_SECTION);
    }

    ABR_ENCRYPTION_FLAGS EncryptionFlags::setClear(int original) {
        return ABR_CLEAR_FLAGS_ENCRYPTED_SECTION;
    }

    ABR_ENCRYPTION_FLAGS EncryptionFlags::ensureEncryptedNotLast(int original) {
        int flagsWithoutLast = clearFlag(original, ABR_LAST_ENCRYPTED_SECTION);
        // Original could be:
        //  FIRST, MIDDLE -> flagsWithoutLast == original
        //  LAST, CLEAR -> flagsWithoutLast == CLEAR
        //  FIRST | LAST -> flagsWithoutLast == FIRST
        // flagsWithoutLast could be:
        //  FIRST, MIDDLE -> return same
        //  CLEAR -> return MIDDLE
        return isClear(flagsWithoutLast)
            ? setMiddleSection(flagsWithoutLast)
            : static_cast<ABR_ENCRYPTION_FLAGS>(flagsWithoutLast);
    }

    porting::string EncryptionFlags::toString(int flags) {
        porting::string str;
#ifdef ABR_ENABLE_LOGGING
        if (isSet(flags, ABR_FIRST_ENCRYPTED_SECTION)) {
            str += "FIRST_SECTION";
        }
        if (isSet(flags, ABR_MIDDLE_ENCRYPTED_SECTION)) {
            if (!str.empty()) {
                str += " | ";
            }
            str += "MIDDLE_SECTION";
        }
        if (isSet(flags, ABR_LAST_ENCRYPTED_SECTION)) {
            if (!str.empty()) {
                str += " | ";
            }
            str += "LAST_SECTION";
        }
        if (str.empty()) {
            if (isClear(flags)) {
                str += "CLEAR_SECTION";
            } else {
                str = porting::lexical_cast<porting::string>(flags);
            }
        }
#endif
        return str;
    }


PreprocessInfo::PreprocessInfo() {
}

PreprocessInfo::PreprocessInfo(const PreprocessInfo& other) {
    clone(other);
}

void PreprocessInfo::clone(const PreprocessInfo& other) {
    m_encryptionMethod = other.m_encryptionMethod;
    m_oddPolarity = other.m_oddPolarity;
    m_iv = other.m_iv;
    m_sectionInfoFlag = other.m_sectionInfoFlag;
    m_referencePts = other.m_referencePts;
    m_subtitleMappingPts = other.m_subtitleMappingPts;
    m_streamId = other.m_streamId;
    m_partialData = other.m_partialData;
    m_keyUri = other.m_keyUri;
    m_csmLicense = other.m_csmLicense;
    m_csmLicenseStr = other.m_csmLicenseStr;
    m_keyId = other.m_keyId;
    m_keyTags = other.m_keyTags;
    m_psshBoxes = other.m_psshBoxes;
    // DRM Metadata entries must be copied via updateMetadataToExpose()
    // in order to generate correct m_drmMetadataToExpose.
    // m_drmMetadataToExpose will be generated in the function therefore
    // we don't need to copy it explicitly.
    m_drmMetadataToExposeIsStale = true;
    m_drmMetadataToExpose.clear();
    m_drmMetadataLengthsToExpose.clear();
    m_drmMetadataTypesToExpose.clear();
}

void PreprocessInfo::cloneDrmMetadata(const PreprocessInfo& other) {
    m_drmMetadataToExposeIsStale = true;
    m_drmMetadataToExpose.clear();
    m_drmMetadataLengthsToExpose.clear();
    m_drmMetadataTypesToExpose.clear();

    m_csmLicense = other.m_csmLicense;
    m_csmLicenseStr = other.m_csmLicenseStr;
    m_keyId = other.m_keyId;
    m_keyTags = other.m_keyTags;
    m_psshBoxes = other.m_psshBoxes;
}

PreprocessInfo& PreprocessInfo::updateAfterPreprocess(const ABR_PREPROCESS_INFO * const afterPreprocess) {
    LOG_ASSERT(afterPreprocess != NULL, "Must not get NULL preprocess result");
    if (afterPreprocess != NULL) {
        LOG_ASSERT(getStreamID() == afterPreprocess->streamId, "Matching preprocess streamId required");
        // copy reference PTS if it is valid
        if (afterPreprocess->referencePts != ABR_PTS_90_KHZ_UNDEFINED) {
            setReferencePts(afterPreprocess->referencePts);
        }
        // Copy the initialisation vector, it may have changed for bulk-encrypted content
#ifdef ABR_INTERNAL_DRM_HANDLING
        const unsigned int ivSize = afterPreprocess->initialisationVectorLength;
        if (ivSize > 0 && afterPreprocess->initialisationVector != NULL) {
            m_iv.assign(afterPreprocess->initialisationVector, afterPreprocess->initialisationVector + ivSize);
        }
#else
        const unsigned int ivSize = afterPreprocess->initialisationVectorOverrideLength;
        if (ivSize > 0 && afterPreprocess->initialisationVectorOverride) {
            m_iv.assign(afterPreprocess->initialisationVectorOverride, afterPreprocess->initialisationVectorOverride + ivSize);
        }
#endif
    }
    return *this;
}

PreprocessInfo PreprocessInfo::updateAfterPreprocess(const PreprocessInfo& original, const ABR_PREPROCESS_INFO * const afterPreprocess) {
    PreprocessInfo updated = original;
    updated.updateAfterPreprocess(afterPreprocess);
    return updated;
}

PreprocessInfo::operator ABR_PREPROCESS_INFO() const {
    ABR_PREPROCESS_INFO info;
#ifdef ABR_INTERNAL_DRM_HANDLING
    info.ecmPolarity = static_cast<char>(m_oddPolarity ? 1 : 0);
    info.initialisationVector = m_iv.empty() ? NULL : &m_iv[0];
    info.initialisationVectorLength = static_cast<int>(m_iv.size());
    info.keyId = m_keyId.empty() ? NULL : const_cast<unsigned char*>(&m_keyId[0]);
    info.keyIdLength = static_cast<int>(m_keyId.size());
#else
    updateMetadataToExpose();
    if(!m_drmMetadataToExpose.empty()) {
        info.drmMetadataEntries = const_cast<char**>(&(m_drmMetadataToExpose[0]));
        info.drmMetadataLengths = &m_drmMetadataLengthsToExpose[0];
        info.drmMetadataTypes = &m_drmMetadataTypesToExpose[0];
        info.drmMetadataEntriesCount = static_cast<int>(m_drmMetadataToExpose.size());
    } else {
        info.drmMetadataEntries = NULL;
        info.drmMetadataEntriesCount = 0;
    }
    // Copy IV only for the first encrypted section
    if(!m_iv.empty() && isFirstEncryptedSection()) {
        info.initialisationVectorOverride = &m_iv[0];
        info.initialisationVectorOverrideLength = static_cast<int>(m_iv.size());
    } else {
        info.initialisationVectorOverride = NULL;
        info.initialisationVectorOverrideLength = 0;
    }
#endif
    info.sectionInfoFlag = m_sectionInfoFlag;
    info.referencePts = m_referencePts;
    info.streamId = m_streamId;
    return info;
}

void PreprocessInfo::clear() {
    m_iv.clear();
    m_referencePts.initialise();
    m_subtitleMappingPts.initialise();
    m_keyUri = Uri();
    m_drmMetadataToExposeIsStale = false;
    m_drmMetadataToExpose.clear();
    m_drmMetadataLengthsToExpose.clear();
    m_drmMetadataTypesToExpose.clear();
    m_keyTags.clear();
    m_keyId.clear();
    m_psshBoxes.clear();
    m_csmLicenseStr.clear();
    m_csmLicense.reset();
    // need to clear anything else?
    // only used when ChunkPreprocessor gets an async preprocessing notification with a NULL pointer to a ABR_PREPROCESS_INFO
}

bool PreprocessInfo::isInitialised() {
#ifdef ABR_INTERNAL_DRM_HANDLING
    return (!m_iv.empty() || m_referencePts != ABR_PTS_90_KHZ_UNDEFINED || m_oddPolarity == true);
#else
    return (!m_iv.empty() || m_referencePts != ABR_PTS_90_KHZ_UNDEFINED ||
            !m_keyTags.empty() || !m_csmLicenseStr.empty() ||
            !m_keyId.empty() || !m_psshBoxes.empty());
#endif
}

bool PreprocessInfo::handlingPartialData() {
    return m_partialData.isEnabled();
}

bool PreprocessInfo::isFirstEncryptedSection() const {
    return EncryptionFlags::isFirstSection(m_sectionInfoFlag);
}

bool PreprocessInfo::isLastEncryptedSection() const {
    return EncryptionFlags::isLastSection(m_sectionInfoFlag);
}

PartialData& PreprocessInfo::getPartialData() {
    return m_partialData;
}

crypt::EncryptionMethod PreprocessInfo::getEncryptionMethod() const {
    return m_encryptionMethod;
}

void PreprocessInfo::setEncryptionMethod(crypt::EncryptionMethod method) {
    m_encryptionMethod = method;
}

void PreprocessInfo::setPolarity(bool isOdd) {
    m_oddPolarity = isOdd;
}

int PreprocessInfo::getSectionInfoFlag() const {
    return m_sectionInfoFlag;
}

void PreprocessInfo::applySectionInfoFlag(ABR_ENCRYPTION_FLAGS flag) {
    // Disable the mutually exclusive flags and set the given flag
    switch(flag) {
    case ABR_CLEAR_FLAGS_ENCRYPTED_SECTION:
        m_sectionInfoFlag = EncryptionFlags::setClear(m_sectionInfoFlag);
        break;
    case ABR_FIRST_ENCRYPTED_SECTION:
        m_sectionInfoFlag = EncryptionFlags::setFirstSection(m_sectionInfoFlag);
        break;
    case ABR_MIDDLE_ENCRYPTED_SECTION:
        m_sectionInfoFlag = EncryptionFlags::setMiddleSection(m_sectionInfoFlag);
        break;
    case ABR_LAST_ENCRYPTED_SECTION:
        m_sectionInfoFlag = EncryptionFlags::setLastSection(m_sectionInfoFlag);
        break;
    default:
        // Do nothing
        break;
    }
}

bool PreprocessInfo::isReferencePtsUndefined() const {
    return m_referencePts == ABR_PTS_90_KHZ_UNDEFINED;
}

ABR_PTS_90_KHZ PreprocessInfo::getReferencePts() const {
    return m_referencePts;
}

void PreprocessInfo::setReferencePts(ABR_PTS_90_KHZ pts) {
    m_referencePts = pts;
}

bool PreprocessInfo::isSubtitleMappingPtsUndefined() const {
    return m_subtitleMappingPts == ABR_PTS_90_KHZ_UNDEFINED;
}

ABR_PTS_90_KHZ PreprocessInfo::getSubtitleMappingPts() const {
    return m_subtitleMappingPts;
}

void PreprocessInfo::setSubtitleMappingPts(ABR_PTS_90_KHZ pts) {
    m_subtitleMappingPts = pts;
}

int PreprocessInfo::getStreamID() const {
    return m_streamId;
}

void PreprocessInfo::setStreamID(int id) {
    m_streamId = id;
}

const crypt::InitializationVector& PreprocessInfo::getIV() const {
    return m_iv;
}

void PreprocessInfo::setIV(const crypt::InitializationVector& newIV, bool forceOverride) {
#ifdef ABR_INTERNAL_DRM_HANDLING
    m_iv = newIV;
#else
    // Set the IV only for the first fragment (IV derivated from the playlist)
    if(m_iv.empty() || forceOverride) {
        m_iv = newIV;

    }
#endif
}

void PreprocessInfo::setIV(const unsigned char* bytes, size_t length) {
#ifdef ABR_INTERNAL_DRM_HANDLING
    m_iv.assign(bytes, bytes+length);
#else
    // Set the IV only for the first fragment (IV derivated from the playlist)
    if(m_iv.empty()) {
        m_iv.assign(bytes, bytes+length);
    }
#endif
}

const Uri& PreprocessInfo::getKeyUri() const {
    return m_keyUri;
}

void PreprocessInfo::setKeyUri(const Uri& keyUri) {
    m_keyUri = keyUri;
}

void PreprocessInfo::updateMetadataToExpose() const {
    const size_t keyIdCount = m_keyId.empty() ? 0 : 1;
    const size_t psshCount = m_psshBoxes.size();
    const size_t keyTagCount = m_keyTags.size();
    const size_t licenseCount = m_csmLicenseStr.empty() ? 0 : 1;

    if (m_drmMetadataToExposeIsStale) {
        m_drmMetadataToExpose.clear();
        m_drmMetadataLengthsToExpose.clear();
        m_drmMetadataTypesToExpose.clear();
        if (keyIdCount + psshCount > 0) {
            // DASH
            m_drmMetadataToExpose.resize(keyIdCount + psshCount + 1);
            m_drmMetadataLengthsToExpose.resize(keyIdCount + psshCount + 1);
            m_drmMetadataTypesToExpose.resize(keyIdCount + psshCount + 1);
            // DASH_KEYID first
            if (keyIdCount) {
                m_drmMetadataToExpose[0] = const_cast<char*>(reinterpret_cast<const char*>(&m_keyId[0]));
                m_drmMetadataLengthsToExpose[0] = 16;
                m_drmMetadataTypesToExpose[0] = ABR_DRM_METADATA_CENC_KEYID;
            }
            // then PSSH boxes
            for (size_t i = 0; i < psshCount; ++i) {
                m_drmMetadataToExpose[i + keyIdCount] = m_psshBoxes[i].getData();
                m_drmMetadataLengthsToExpose[i + keyIdCount] = m_psshBoxes[i].getLength();
                m_drmMetadataTypesToExpose[i + keyIdCount] = ABR_DRM_METADATA_CENC_PSSH_BOX;
            }
            // then CENC algorithm
            static porting::string cencAlgorithm("cenc");
            // This should be taken from the scheme_type field of the "schm" box in the future
            m_drmMetadataToExpose[keyIdCount + psshCount] = const_cast<char*>(cencAlgorithm.c_str());
            m_drmMetadataLengthsToExpose[keyIdCount + psshCount] = 4;
            m_drmMetadataTypesToExpose[keyIdCount + psshCount] = ABR_DRM_METADATA_CENC_ALGORITHM;

        } else if (keyTagCount + licenseCount > 0) {
            // HLS
            m_drmMetadataToExpose.resize(keyTagCount + licenseCount);
            m_drmMetadataLengthsToExpose.resize(keyTagCount + licenseCount);
            m_drmMetadataTypesToExpose.resize(keyTagCount + licenseCount);
            // HLS Keytags first
            for (size_t i = 0; i < keyTagCount; ++i) {
                m_drmMetadataToExpose[i] = const_cast<char*>(m_keyTags[i].c_str());
                m_drmMetadataLengthsToExpose[i] = static_cast<int>(m_keyTags[i].length());
                m_drmMetadataTypesToExpose[i] = ABR_DRM_METADATA_HLS_KEY;
            }
            // then CSM License boxes
            if (licenseCount) {
                m_drmMetadataToExpose[keyTagCount] = const_cast<char*>(m_csmLicenseStr.c_str());
                m_drmMetadataLengthsToExpose[keyTagCount] = static_cast<int>(m_csmLicenseStr.length());
                m_drmMetadataTypesToExpose[keyTagCount] = ABR_DRM_METADATA_HLS_LICENSE;
            }
        } else {
            // nothing to do
        }
    }
    m_drmMetadataToExposeIsStale = false;
}

void PreprocessInfo::setKeyTags(const porting::vector<porting::string>& keyTags) {
    m_keyTags = keyTags;
    m_drmMetadataToExposeIsStale = true;
}

void PreprocessInfo::setKid(unsigned char* kid, size_t kidLength) {
    m_keyId.assign(kid, kid + kidLength);
    m_drmMetadataToExposeIsStale = true;
}

PreprocessInfo::ContiguousBox::ContiguousBox()
    : m_sourceBoxIsContiguous(false)
    , m_data(NULL)
{

}
PreprocessInfo::ContiguousBox::ContiguousBox(const ScatterCursor& box)
    : m_sourceBox(box)
    , m_sourceBoxIsContiguous(false)
    , m_data(NULL)
{
    ScatterListEntry block = m_sourceBox.getContiguousBlock();
    if (block.m_length == m_sourceBox.getRemainingBytes()) {
        // 99% of the time, the PSSH comes from the init segment and is contiguous
        m_sourceBoxIsContiguous = true;
        m_data = reinterpret_cast<const char*>(block.m_basePointer);
    } else {
        m_sourceBox.getBytesAsVector(m_contiguousStorage);
        m_data = &m_contiguousStorage[0];
    }
}

PreprocessInfo::ContiguousBox::ContiguousBox(const char* boxData, porting::uint64_t length)
    : m_sourceBoxIsContiguous(false)
    , m_data(NULL)
{
    if (length != 0) {
        m_contiguousStorage.assign(boxData, boxData + length);
        m_data = &m_contiguousStorage[0];
    }
}

PreprocessInfo::ContiguousBox::ContiguousBox(const ContiguousBox& other)
    : m_sourceBox(other.m_sourceBox)
    , m_sourceBoxIsContiguous(other.m_sourceBoxIsContiguous)
    , m_contiguousStorage(other.m_contiguousStorage)
{
    if (m_sourceBoxIsContiguous) {
        ScatterListEntry block = m_sourceBox.getContiguousBlock();
        m_data = reinterpret_cast<const char*>(block.m_basePointer);
    } else {
        m_data = &m_contiguousStorage[0];
    }
}

PreprocessInfo::ContiguousBox& PreprocessInfo::ContiguousBox::operator=(const ContiguousBox& other) {
    m_sourceBox = other.m_sourceBox;
    m_sourceBoxIsContiguous = other.m_sourceBoxIsContiguous;
    m_contiguousStorage = other.m_contiguousStorage;
    if (m_sourceBoxIsContiguous) {
        ScatterListEntry block = m_sourceBox.getContiguousBlock();
        m_data = reinterpret_cast<const char*>(block.m_basePointer);
    } else {
        m_data = &m_contiguousStorage[0];
    }
    return *this;
}

PreprocessInfo::ContiguousBox::~ContiguousBox() {
}

char* PreprocessInfo::ContiguousBox::getData() const {
    return const_cast<char*>(m_data);
}
int PreprocessInfo::ContiguousBox::getLength() const {
    return static_cast<int>((m_sourceBoxIsContiguous ? m_sourceBox.getRemainingBytes() : m_contiguousStorage.size()));
}

void PreprocessInfo::borrowPsshBoxes(const porting::vector<ScatterCursor>& psshBoxes) {
    m_psshBoxes.clear();
    for (porting::vector<ScatterCursor>::const_iterator pssh = psshBoxes.begin(); pssh != psshBoxes.end(); ++pssh) {
        m_psshBoxes.push_back(ContiguousBox(*pssh));
    }
    m_drmMetadataToExposeIsStale = true;
}

void PreprocessInfo::copyPsshBoxes(const porting::vector<porting::vector<char> >& psshBoxes) {
    m_psshBoxes.clear();
    for (porting::vector<porting::vector<char> >::const_iterator pssh = psshBoxes.begin(); pssh != psshBoxes.end(); ++pssh) {
        m_psshBoxes.push_back(ContiguousBox(&(*pssh)[0], pssh->size()));
    }
    m_drmMetadataToExposeIsStale = true;
}

bool PreprocessInfo::addCsmLicenseToDrmMetadata() {
    if(m_csmLicenseStr.empty() && m_csmLicense) {
        bool licenseUsed;
        porting::string license = m_csmLicense->getLicenseForStartOfChunk(licenseUsed);
        if(!licenseUsed) {
            m_csmLicenseStr = license;
            m_drmMetadataToExposeIsStale = true;
        }
    }
    return !m_csmLicenseStr.empty();
}

} // namespace abr // LCOV_EXCL_LINE
