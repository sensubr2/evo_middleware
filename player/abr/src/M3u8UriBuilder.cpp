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
#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "M3u8UriBuilder.h"

#include "InitializationVector.h"
#include "IntType.h"
#include "M3u8ParserErrorHandler.h"

namespace abr {

namespace m3u8 {

M3u8UriBuilder::M3u8UriBuilder(
    porting::shared_ptr<M3u8MediaSourceSet> &mediaSourceSet,
    M3u8RepresentationSet &representationSet,
    M3u8ParserErrorHandler &errorHandler,
    M3u8Tag::TagMapType &tagMap) :
        m_mediaSourceTagData(mediaSourceSet, errorHandler),
        m_playlistTagData(representationSet, errorHandler, tagMap),
        m_errorHandler(errorHandler) {
}

M3u8MediaSourceUriTagData &M3u8UriBuilder::asMediaSourceUri() {
    setCurrentUrlType(URL_TYPE_MEDIA_PLAYLIST);
    return m_mediaSourceTagData;
}

M3u8PlaylistUriTagData &M3u8UriBuilder::asPlaylistUri() {
    setCurrentUrlType(URL_TYPE_MASTER_PLAYLIST);
    return m_playlistTagData;
}

M3u8PlaylistUriTagData &M3u8UriBuilder::asExtMediaUri() {
    setCurrentUrlType(URL_TYPE_MASTER_PLAYLIST);
    return m_playlistTagData;
}

void M3u8UriBuilder::commit(porting::shared_ptr<ByteRangeUri>& uriDetails, 
                            porting::shared_ptr<ByteRangeUri>& mediaInitSectionDetails,
                            int &mediaSequence, 
                            const DurationMs targetDurationMs, 
                            const int versionNumber, 
                            const bool iframesOnly,
                            const bool isFirstAfterDiscontinuity,
                            const int discontinuitySequence) {

    switch (static_cast<URL_TYPE>(m_documentType)) {
        case URL_TYPE_MEDIA_PLAYLIST:
            /* For now we check the extension of the segment to decide if it's fMP4. This might not be
             * enough as the content might not use any extension. Only way to reliably know the format
             * would be to decide after we've downloaded the first few bytes.
             */
            if (uriDetails.get() && 
                ("mp4" == uriDetails->getAbsoluteUri().getExtension() || "m4s" == uriDetails->getAbsoluteUri().getExtension()) &&
                (!mediaInitSectionDetails.get() || mediaInitSectionDetails->getAbsoluteUri().empty())) {
                // From spec: "Each fMP4 segment in a media playlist MUST have an EXT-X-MAP tag applied to it."
                m_errorHandler.logM3u8Error("Found fMP4 segment without init section defined by EXT-X-MAP tag.");
                break;
            }

            // If no decryption key is active, then we are implicitly using decryption type NONE.
            if (!m_activeDecryptionKey.m_keyData.get()) {
                crypt::InitializationVector iv;
                m_activeDecryptionKey.m_keyData.reset(new crypt::DecryptionKey(crypt::ENCRYPTION_METHOD_NONE, Uri(""), iv));
                m_activeDecryptionKey.m_ivFromSequence = false;
            } else if (m_activeDecryptionKey.m_ivFromSequence) {
                crypt::InitializationVector iv(
                    IntType<crypt::InitializationVector::IV_ENCODING_SEQUENCE_NUMBER>(),
                    mediaSequence);
                porting::shared_ptr<crypt::DecryptionKey> sameKeyWithNewIV(new crypt::DecryptionKey(
                        m_activeDecryptionKey.m_keyData->m_encryptionMethod,
                        m_activeDecryptionKey.m_keyData->m_keyUri,
                        iv,
                        m_activeDecryptionKey.m_keyData->m_keyTagStrings));
                // Set the "same key with new IV" to the active key
                m_activeDecryptionKey.m_keyData = sameKeyWithNewIV;
            } else {
                // MISRA requirement to terminate if-else-if with an unconditional else
            }

            if(!m_newKeyTagStrings.empty()) {
                porting::shared_ptr<crypt::DecryptionKey> sameKeyWithNewStrings(new crypt::DecryptionKey(
                        m_activeDecryptionKey.m_keyData->m_encryptionMethod,
                        m_activeDecryptionKey.m_keyData->m_keyUri,
                        m_activeDecryptionKey.m_keyData->m_initializationVector,
                        m_newKeyTagStrings));
                m_activeDecryptionKey.m_keyData = sameKeyWithNewStrings;
                m_newKeyTagStrings.clear();
            }

            m_mediaSourceTagData.commit(uriDetails, 
                    mediaInitSectionDetails,
                    mediaSequence, 
                    m_activeDecryptionKey.m_keyData, 
                    targetDurationMs, 
                    versionNumber, 
                    iframesOnly, 
                    isFirstAfterDiscontinuity,
                    discontinuitySequence);
            break;
        case URL_TYPE_MASTER_PLAYLIST:
            m_playlistTagData.commit(uriDetails, versionNumber);
            break;
        case URL_TYPE_UNKNOWN:
            m_errorHandler.logM3u8Error("Found URI but no associated EXTINF or EXT-X-STREAM-INF tag.");
            break;
        default:
            // default case required for MISRA compliance - if this is an error it needs to be handled as such
            break;
    }
}

void M3u8UriBuilder::handleEndOfDocument() {
    if (m_mediaSourceTagData.empty() && m_playlistTagData.empty()) {
        m_errorHandler.logM3u8Error("Playlist contains neither representation data nor media source data.");
    }
}

void M3u8UriBuilder::setCurrentUrlType(const URL_TYPE currentUrlType) {
    if (m_documentType == currentUrlType || m_documentType == URL_TYPE_UNKNOWN) {
        // Okay.
        m_documentType = currentUrlType;
    } else {
        m_errorHandler.logM3u8Error("Playlist contains a mix of representation data and media source data.");
    }
}

URL_TYPE M3u8UriBuilder::getCurrentUrlType() const {
    return m_documentType;
}

void M3u8UriBuilder::associateDecryptKey(const crypt::EncryptionMethod encryptionMethod, const Uri &uri, crypt::InitializationVector &decodedIv) {
    crypt::DecryptionKey newKey(encryptionMethod, uri, decodedIv);

    m_activeDecryptionKey.m_ivFromSequence = 
        newKey.m_initializationVector.empty() &&
        newKey.m_encryptionMethod != crypt::ENCRYPTION_METHOD_NONE;

    // If we don't yet have a key or the key has changed then use the new key.
    if (!m_activeDecryptionKey.m_keyData.get() || newKey != *m_activeDecryptionKey.m_keyData) {
        m_activeDecryptionKey.m_keyData.reset(new crypt::DecryptionKey(newKey));
    }
}

void M3u8UriBuilder::appendKeyTagString(const StringOverlay& fullKeyTagParams) {
    porting::string fullKeyTagString("#EXT-X-KEY:");
    fullKeyTagString += fullKeyTagParams.str();
    // Compare if the tag string is duplicated. Only insert if it is not.
    // std::set is not feasible because the order of the key tag is critical.
    if(porting::find(m_newKeyTagStrings.begin(), m_newKeyTagStrings.end(), fullKeyTagString) == m_newKeyTagStrings.end()) {
        m_newKeyTagStrings.push_back(fullKeyTagString);
    }
}

const URL_TYPE &M3u8UriBuilder::getDocumentTypeRef() const {
    return m_documentType;
}

} // namespace m3u8

} // namespace abr // LCOV_EXCL_LINE

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT
