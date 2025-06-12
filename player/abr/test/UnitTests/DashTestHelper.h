/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef DASHTESTHELPER_H
#define DASHTESTHELPER_H

#include "PlaylistGeneratorBase.h"
#include "AbrCommon.h"
#include "Uri.h"
#include "DashConstants.h"
#include "PortableObjectsXML.h"
#include "UtcTimeInstant.h"

// General utilities for testing DASH capabilities

namespace abr {

    /// Generates playlists for tests with consistent naming scheme
    class DashPlaylistGenerator : public PlaylistGenerator
    {
        void addAdaptationSet(porting::XMLNode &period,
                              const porting::string& id,
                              const porting::string& contentType,
                              const porting::string& mimeType,
                              const porting::string& lang,
                              const porting::vector<BitsPerSecond>& bitrates,
                              unsigned int numberOfSegments,
                              const porting::vector<DurationNanos>& segmentDuration,
                              unsigned int segmentNumber,
                              bool hasInitSegment,
                              bool nameIncludesBandwidth) const;

        bool m_useTimeInTemplate;
        porting::vector<DurationMs> m_segmentDurations;

    public:
        DashPlaylistGenerator(ABR_ASSET_TYPE type, const Uri &baseUri) : PlaylistGenerator(type, -1, baseUri), m_useTimeInTemplate(false) {}

        virtual PlaylistGenerator::Ptr clone() const {
            DashPlaylistGenerator *generator = new DashPlaylistGenerator(*this);
            return PlaylistGenerator::Ptr(generator);
        }

        void enableTimeBasedTemplate(const porting::vector<DurationMs>& segmentDuration) {
            m_useTimeInTemplate = true;
            m_segmentDurations = segmentDuration;
        }

        UriPair getManifestUri() const {
            return getUriPair(Uri("Manifest.mpd"));
        }

        Uri getVideoBaseUri(BitsPerSecond bitrate) const { return m_baseUri / Uri(porting::string("video_") + porting::lexical_cast<porting::string>(bitrate)); }
        Uri getAudioBaseUri(const porting::string& language) const { return m_baseUri / Uri(porting::string("audio_") + language); }
        Uri getSubtitleBaseUri(const porting::string& language) const { return m_baseUri / Uri(porting::string("text_") + language); }

        Uri getSegmentUri(ABR_STREAM_TYPE type, unsigned int sequenceNumber) const;

        UriPair getVideoSegmentUriPair(unsigned int sequenceNumber, BitsPerSecond bitrate) const;
        UriPair getAudioSegmentUriPair(unsigned int sequenceNumber, BitsPerSecond bitrate, const porting::string& language) const;
        UriPair getSubtitleSegmentUriPair(unsigned int sequenceNumber, const porting::string& language) const;

        UriPair getInitUriPair(const porting::string& contentType, const porting::string& lang, BitsPerSecond bitrate) const;

        porting::string makeManifest(
            const porting::vector<BitsPerSecond>& bitrates,
            const porting::vector<porting::string>& audioLanguages,
            const porting::vector<BitsPerSecond>& audioBitrates,
            const porting::vector<porting::string>& subtitleLanguages,
            unsigned int numberOfSegments,
            const porting::vector<DurationNanos>& segmentDuration,
            unsigned int segmentNumber = 1,
            time_t epochStartTime = 0) const;

    };

} // namespace abr


#endif // DASHTESTHELPER_H
