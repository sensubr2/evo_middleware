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
#ifndef M3U8URIBUILDER_H
#define M3U8URIBUILDER_H

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "DecryptionKey.h"
#include "EncryptionMethod.h"
#include "M3u8MediaSource.h"
#include "M3u8MediaSourceUriTagData.h"
#include "M3u8PlaylistUriTagData.h"
#include "M3u8RepresentationSet.h"
#include "PortableObjects.h"
#include "Primitive.h"
#include "Uri.h"
#include "ExtMediaStreamData.h"

namespace abr {

namespace m3u8 {

/// Forward declaration of referenced error handler.
struct M3u8ParserErrorHandler;

/**
 * Create a new builder for URI's.
 * The builder associates tag data with their relevant URI types and publishes
 * URI data to their relevant containers.
 */
class M3u8UriBuilder : private porting::noncopyable {
public:
    /**
     * Create a new builder for M3u8 URI's.
     * @param mediaSourceSet The media source set to populate.
     * @param representationSet The representation set to populate.
     * @param errorHandler The error handler to publish errors and warnings to.
     * @param tagMap The tag map to use for tag resolution.
     */
    M3u8UriBuilder(
        porting::shared_ptr<M3u8MediaSourceSet> &mediaSourceSet,
        M3u8RepresentationSet &representationSet,
        M3u8ParserErrorHandler &errorHandler,
        M3u8Tag::TagMapType &tagMap);

    /**
     * Return the URI data as a media source URI, first switching to url type
     * MEDIA if required.
     * An error will be raised if switching to MEDIA violates the constraints
     * of tags already handled.
     * @return A reference to the URI data.
     */
    M3u8MediaSourceUriTagData &asMediaSourceUri();

    /**
     * Return the URI data as a playlist URI, first switching to url type 
     * PLAYLIST if required.
     * An error will be raised if switching to PLAYLIST violates the 
     * constraints of tags already handled.
     * @return A reference to the URI data.
     */
    M3u8PlaylistUriTagData &asPlaylistUri();

    /**
     * Return the URI data as a ext media URI, first switching to url type 
     * EXT media if required.
     * An error will be raised if switching to EXT Media violates the 
     * constraints of tags already handled.
     * @return A reference to the URI data.
     */
    M3u8PlaylistUriTagData &asExtMediaUri();

    /**
     * Commit the URI.
     * @param[in] uriDetails The URI to commit.
     * @param[in] mediaInitSectionDetails The URI details of the initialization section.
     * @param[in,out] The media sequence number to use and update as necessary.
     * @param[in] targetDurationMs The target duration from the playlist.
     * @param[in] versionNumber The version number from the playlist.
     * @param[in] iframesOnly I-frame only state from the playlist.
     * @param[in] isFirstAfterDiscontinuity shows if this uri follows a discontinuity tag
     */
    void commit(porting::shared_ptr<ByteRangeUri>& uriDetails, 
                porting::shared_ptr<ByteRangeUri>& mediaInitSectionDetails,
                int &mediaSequence, 
                const DurationMs targetDurationMs, 
                const int versionNumber, 
                const bool iframesOnly,
                const bool isFirstAfterDiscontinuity = false,
                const int discontinuitySequence = 0);

    /**
     * Handle reaching the end of the document.
     * An error will be raised if the end of document is reached before 
     * expected.
     */
    void handleEndOfDocument();

    /**
     * Associate encryption data with any content URI's published after this
     * point.
     * @param encryptionMethod The method of encryption for content that follows.
     * @param uri The URI of the encryption key to retrieve.
     * @param decodedIv The initialization vector to use.
     */
    void associateDecryptKey(const crypt::EncryptionMethod encryptionMethod, const Uri &uri, crypt::InitializationVector &decodedIv);
    /**
     * Append DRM metadata entry to the latest DecryptKey (key tag content)
     * @param keyTagParams Key tag string
     */
    void appendKeyTagString(const StringOverlay& keyTagParams);
    /**
     * Return by reference the storage for the identified document type.
     * @return A reference to the identified document type.
     */
    const URL_TYPE &getDocumentTypeRef() const;

    /**
     * Get the type of the current URL being read.
     * @return The type of current URL.
     */
    URL_TYPE getCurrentUrlType() const;

private:
    /**
     * Set the type of the current URL being read.
     * An error will be raised if type transitions are conflicting.
     * @param currentUrlType The type of current URL.
     */
    void setCurrentUrlType(const URL_TYPE currentUrlType);

    /// Indicates the identified type of this document.
    Primitive<URL_TYPE, URL_TYPE_UNKNOWN> m_documentType;
    /// A reference to data for compiling a media source entry.
    M3u8MediaSourceUriTagData m_mediaSourceTagData;
    /// A reference to data for compiling a playlist entry.
    M3u8PlaylistUriTagData m_playlistTagData;
    /// A reference to the error handler to use for publishing errors.
    M3u8ParserErrorHandler &m_errorHandler;
    struct {    
        /// The current active decryption key being used.
        porting::shared_ptr<crypt::DecryptionKey> m_keyData;
        /// Whether the IV has been derived from the sequence.
        Primitive<bool> m_ivFromSequence;
    } m_activeDecryptionKey;
    /// KeyTags for the current URI
    crypt::DecryptionKey::KeyTagStrings m_newKeyTagStrings;

};

} // namespace m3u8

} // namespace abr

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT

#endif

