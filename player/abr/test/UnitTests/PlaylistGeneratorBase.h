/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef PLAYLIST_GENERATOR_BASE_H
#define PLAYLIST_GENERATOR_BASE_H

#include "AbrCommon.h"
#include "Uri.h"

// Base for classes that generate HLS or DASH playlists

namespace abr {

    class PlaylistGenerator
    {
    protected:
        const ABR_ASSET_TYPE m_assetType;
        const unsigned int m_maximumSize;
        const Uri m_baseUri;

        UriPair getUriPair(const Uri& relativeUri) const {
            return make_pair(m_baseUri / relativeUri, relativeUri);
        }

        PlaylistGenerator(ABR_ASSET_TYPE type, unsigned int maximumSize, const Uri &baseUri)
            : m_assetType(type)
            , m_maximumSize(maximumSize)
            , m_baseUri(baseUri)
        {}
    public:
        virtual ~PlaylistGenerator() {}

        typedef porting::shared_ptr<PlaylistGenerator> Ptr;
        virtual Ptr clone() const = 0;

        Uri getBaseUri() const { return m_baseUri; }
        ABR_ASSET_TYPE getAssetType() const { return m_assetType; }
        unsigned int getMaximumSize() const { return m_maximumSize; }
        bool isAtMaximumSize(unsigned int numberOfSegments) const { return numberOfSegments >= m_maximumSize; }

        virtual Uri getVideoBaseUri(BitsPerSecond bitrate) const = 0;
        virtual Uri getAudioBaseUri(const porting::string& language) const = 0;
        virtual Uri getSubtitleBaseUri(const porting::string& language) const = 0;

        virtual UriPair getVideoSegmentUriPair(unsigned int sequenceNumber, BitsPerSecond bitrate) const = 0;
        virtual UriPair getAudioSegmentUriPair(unsigned int sequenceNumber, BitsPerSecond bitrate, const porting::string& language) const = 0;
        virtual UriPair getSubtitleSegmentUriPair(unsigned int sequenceNumber, const porting::string& language) const = 0;
    };

} // namespace abr

#endif // PLAYLIST_GENERATOR_BASE_H
