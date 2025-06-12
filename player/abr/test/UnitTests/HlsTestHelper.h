/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef HLSTESTHELPER_H
#define HLSTESTHELPER_H

#include "PlaylistGeneratorBase.h"
#include "AbrCommon.h"
#include "Uri.h"
#include "TSPacket.h"

// General utilities for testing HLS capabilities

namespace abr {

    /**
     * Options that control the EXT-X-START tag
     */
    struct ExtXStart
    {
        Primitive<bool> enableTag;
        Primitive<bool> inMasterPlaylist;

        Primitive<bool> hasTimeOffset;
        Primitive<DurationMs> timeOffset;

        Primitive<bool> hasCiscoTargetTuningTime;
        Primitive<DurationMs> ciscoTargetTuningTime;
    };

    /// Generates playlists for tests with consistent naming scheme
    class HlsPlaylistGenerator : public PlaylistGenerator
    {
        const bool m_singleFileAsset;
        const porting::string m_csmLicense;

        ExtXStart m_extXStart;

    public:
        enum AssetFileType {
            MultiFileAsset,
            SingleFileAsset
        };
        enum AssetEncryptionState {
            EncryptedAsset,
            UnencryptedAsset
        };

        /**
         * Constructor
         * @param type Type of asset, Live, VOD or Growing VOD
         * @param baseUri Base uri that all playlist and segment urls start with
         * @param maximumSize Maximum size of Grwoing VOD playlist before it becomes a VOD playlist
         * @param assetFileType Normal Multi-file asset or single-file (byte-range) VOD asset
         * @param csmLicense CSM license to attach to responses to simulate CSM behaviour
         */
        HlsPlaylistGenerator(ABR_ASSET_TYPE type, const Uri &baseUri, unsigned int maximumSize = ((unsigned int)-1), AssetFileType assetFileType = MultiFileAsset, const porting::string& csmLicense = porting::string())
            : PlaylistGenerator(type, maximumSize, baseUri)
            , m_singleFileAsset((type == ABR_ASSET_TYPE_VOD) && (assetFileType == SingleFileAsset))
            , m_csmLicense(csmLicense)
        {}

        virtual PlaylistGenerator::Ptr clone() const {
            HlsPlaylistGenerator *generator = new HlsPlaylistGenerator(*this);
            return PlaylistGenerator::Ptr(generator);
        }

        void configureExtXStartTag(const ExtXStart& tagConfig) {
            m_extXStart = tagConfig;
        }

        bool isSingleFileAsset() const { return m_singleFileAsset; }

        UriPair getMasterPlaylistUri() const {
            return getUriPair(Uri("master.m3u8"));
        }

        Uri getVideoBaseUri(BitsPerSecond bitrate) const { return m_baseUri / Uri("vid") / porting::lexical_cast<porting::string>(bitrate/1000); }
        Uri getAudioBaseUri(const porting::string& language) const { return m_baseUri / Uri("audio") / language; }
        Uri getSubtitleBaseUri(const porting::string& language) const { return m_baseUri / Uri("sub") / language; }

        UriPair getVideoPlaylistUri(BitsPerSecond bitrate) const;
        UriPair getAudioPlaylistUri(const porting::string& language, bool firstAudioInVideoStream) const;
        UriPair getSubtitlePlaylistUri(const porting::string& language) const;

        Uri getSegmentUri(ABR_STREAM_TYPE type, unsigned int sequenceNumber) const;

        UriPair getVideoSegmentUriPair(unsigned int sequenceNumber, BitsPerSecond bitrate) const;
        UriPair getAudioSegmentUriPair(unsigned int sequenceNumber, BitsPerSecond bitrate, const porting::string& language) const;
        UriPair getSubtitleSegmentUriPair(unsigned int sequenceNumber, const porting::string& language) const;

        porting::string makeMasterPlaylist(
            const porting::vector<BitsPerSecond>& bitrates,
            const porting::vector<porting::string>& audioLanguages,
            const porting::vector<porting::string>& subtitleLanguages,
            bool firstAudioInVideoStream = false) const;

        porting::string makePlaylist(ABR_STREAM_TYPE type, unsigned int numberOfSegments, int segmentDurationSeconds, BitsPerSecond bitrate, AssetEncryptionState encryptionState, unsigned int segmentNumber = 1) const;

        porting::string makePlaylist(ABR_STREAM_TYPE type, unsigned int numberOfSegments, const porting::vector<DurationNanos>& segmentDuration, BitsPerSecond bitrate, unsigned int targetDuration, AssetEncryptionState encryptionState, unsigned int segmentNumber = 1, porting::string dateTime = "") const;

        porting::int64_t getTotalAssetSize(unsigned int numberOfSegments, const porting::vector<DurationNanos>& segmentDuration, BitsPerSecond bitrate) const;

    };

} // namespace abr

#endif // HLSTESTHELPER_H
