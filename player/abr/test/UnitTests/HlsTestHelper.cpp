/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "HlsTestHelper.h"
#include "TSPacket.h"

// General utilities for testing HLS capabilities

namespace abr {

        UriPair HlsPlaylistGenerator::getVideoPlaylistUri(BitsPerSecond bitrate) const {
            return getUriPair(Uri("vid") / porting::lexical_cast<porting::string>(bitrate / 1000) / "playlist.m3u8");
        }

        UriPair HlsPlaylistGenerator::getAudioPlaylistUri(const porting::string& language, bool firstAudioInVideoStream) const {
            return (firstAudioInVideoStream) ? UriPair() : getUriPair(Uri("audio") / language / "playlist.m3u8");
        }

        UriPair HlsPlaylistGenerator::getSubtitlePlaylistUri(const porting::string& language) const {
            return getUriPair(Uri("sub") / language / "playlist.m3u8");
        }

        Uri HlsPlaylistGenerator::getSegmentUri(ABR_STREAM_TYPE type, unsigned int sequenceNumber) const {
            Uri uri;
            if (m_singleFileAsset) {
                switch (type) {
                case ABR_STREAM_VIDEO:
                    uri = Uri("all.ts");
                    break;
                case ABR_STREAM_AUDIO:
                    uri = Uri("all.aac");
                    break;
                case ABR_STREAM_SUBTITLE:
                    uri = Uri("all.webvtt");
                    break;
                default:
                    LOG_ERROR("Unsupported stream type");
                    break;
                }
            } else {
                switch (type) {
                case ABR_STREAM_VIDEO:
                    uri = Uri(porting::lexical_cast<porting::string>(sequenceNumber) + ".ts");
                    break;
                case ABR_STREAM_AUDIO:
                    uri = Uri(porting::lexical_cast<porting::string>(sequenceNumber) + ".aac");
                    break;
                case ABR_STREAM_SUBTITLE:
                    uri = Uri(porting::lexical_cast<porting::string>(sequenceNumber) + ".webvtt");
                    break;
                default:
                    LOG_ERROR("Unsupported stream type");
                    break;
                }
            }
            return uri;
        }

        UriPair HlsPlaylistGenerator::getVideoSegmentUriPair(unsigned int sequenceNumber, BitsPerSecond bitrate) const {
            Uri uri = getSegmentUri(ABR_STREAM_VIDEO, sequenceNumber);
            return make_pair(m_baseUri / "vid" / porting::lexical_cast<porting::string>(bitrate / 1000) / uri, uri);
        }

        UriPair HlsPlaylistGenerator::getAudioSegmentUriPair(unsigned int sequenceNumber, BitsPerSecond bitrate, const porting::string& language) const {
            Uri uri = getSegmentUri(ABR_STREAM_AUDIO, sequenceNumber);
            return make_pair(m_baseUri / "audio" / language / uri, uri);
        }

        UriPair HlsPlaylistGenerator::getSubtitleSegmentUriPair(unsigned int sequenceNumber, const porting::string& language) const {
            Uri uri = getSegmentUri(ABR_STREAM_SUBTITLE, sequenceNumber);
            return make_pair(m_baseUri / "sub" / language / uri, uri);
        }

        porting::string HlsPlaylistGenerator::makeMasterPlaylist(
            const porting::vector<BitsPerSecond>& bitrates,
            const porting::vector<porting::string>& audioLanguages,
            const porting::vector<porting::string>& subtitleLanguages,
            bool firstAudioInVideoStream) const
        {
            porting::string playlist;
            playlist += "#EXTM3U\n";

            bool subtitleGroup = !subtitleLanguages.empty();
            int counter = 1;
            for (porting::vector<porting::string>::const_iterator subtitle = subtitleLanguages.begin(); subtitle != subtitleLanguages.end(); ++subtitle) {
                const bool isFirst = (counter == 1);
                porting::string line = "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\"";
                if (isFirst) {
                    line += ",DEFAULT=YES";
                } else {
                    line += ",DEFAULT=NO";
                }
                line += ",AUTOSELECT=YES,FORCED=NO";
                line += porting::string(",NAME=\"") + porting::lexical_cast<porting::string>(counter++) + "\"";
                line += porting::string(",LANGUAGE=\"") + *subtitle + "\"";

                line += porting::string(",URI=\"");
                line += getSubtitlePlaylistUri(*subtitle).relativeUri;
                line += "\"";
                line += "\n";

                playlist += line;
            }

            bool audioGroup = !audioLanguages.empty();
            counter = 1;
            for (porting::vector<porting::string>::const_iterator audio = audioLanguages.begin(); audio != audioLanguages.end(); ++audio) {
                const bool isFirst = (counter == 1);
                porting::string line = "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\"";
                if (isFirst) {
                    line += ",DEFAULT=YES";
                } else {
                    line += ",DEFAULT=NO";
                }
                line += ",AUTOSELECT=YES";
                line += porting::string(",NAME=\"") + porting::lexical_cast<porting::string>(counter++) + "\"";
                line += porting::string(",LANGUAGE=\"") + *audio + "\"";
                if (isFirst && firstAudioInVideoStream) {
                    // no URI in tag
                } else {
                    line += porting::string(",URI=\"");
                    line += getAudioPlaylistUri(*audio, false).relativeUri;
                    line += "\"";
                }
                line += "\n";

                playlist += line;
            }

            for (porting::vector<BitsPerSecond>::const_iterator bitrate = bitrates.begin(); bitrate != bitrates.end(); ++bitrate) {
                porting::string line = "#EXT-X-STREAM-INF:PROGRAM-ID=1";
                line += porting::string(",BANDWIDTH=") + porting::lexical_cast<porting::string>(*bitrate);
                line += porting::string(",RESOLUTION=1280x720");
                if (audioGroup) {
                    line += ",AUDIO=\"audio\"";
                }
                if (subtitleGroup) {
                    line += ",SUBTITLES=\"subs\"";
                }
                line += "\n";
                line += getVideoPlaylistUri(*bitrate).relativeUri;
                line += "\n";

                playlist += line;
            }

            if (m_extXStart.enableTag && m_extXStart.hasTimeOffset && m_extXStart.inMasterPlaylist) {
                porting::string line = "#EXT-X-START:TIME-OFFSET=";
                line += porting::lexical_cast<porting::string>(m_extXStart.timeOffset / 1000.0);
                if (m_extXStart.hasCiscoTargetTuningTime) {
                    line += ",CISCO-TARGET-TUNING-TIME=";
                    line += porting::lexical_cast<porting::string>(m_extXStart.ciscoTargetTuningTime / 1000.0);
                }
                line += "\n";
                playlist += line;
            }

            return playlist;
        }

        porting::string HlsPlaylistGenerator::makePlaylist(ABR_STREAM_TYPE type, unsigned int numberOfSegments, int segmentDurationSeconds, BitsPerSecond bitrate, AssetEncryptionState encryptionState, unsigned int segmentNumber) const {
            porting::vector<DurationNanos> vectorDuration;
            vectorDuration.push_back(abr::DurationHelpers::Secs(segmentDurationSeconds));
            return makePlaylist(type, numberOfSegments, vectorDuration, bitrate, segmentDurationSeconds, encryptionState, segmentNumber);
        }

        porting::string HlsPlaylistGenerator::makePlaylist(ABR_STREAM_TYPE type, unsigned int numberOfSegments, const porting::vector<DurationNanos>& segmentDuration, BitsPerSecond bitrate, unsigned int targetDuration, AssetEncryptionState encryptionState, unsigned int segmentNumber, porting::string dateTime) const {
            unsigned int numberOfSegmentsInPlaylist = numberOfSegments;
            bool endlist = (m_assetType == ABR_ASSET_TYPE_VOD);
            if (m_assetType == ABR_ASSET_TYPE_GROWING_VOD) {
                LOG_ASSERT(segmentNumber == 1, "Growing VOD needs fixed starting point");
                numberOfSegmentsInPlaylist = segmentNumber - 1 + numberOfSegments;
                if (isAtMaximumSize(numberOfSegmentsInPlaylist)) {
                    numberOfSegmentsInPlaylist = getMaximumSize();
                    endlist = true;
                }
            }

            porting::string playlist;
            playlist += "#EXTM3U\n";
            if (m_singleFileAsset) {
                playlist += porting::string("#EXT-X-VERSION:4\n");
            } else {
                playlist += porting::string("#EXT-X-VERSION:3\n");
            }
            playlist += porting::string("#EXT-X-TARGETDURATION:") + porting::lexical_cast<porting::string>(porting::max(1u, targetDuration)) + "\n";
            playlist += porting::string("#EXT-X-MEDIA-SEQUENCE:") + porting::lexical_cast<porting::string>(segmentNumber) + "\n";
            if (m_assetType == ABR_ASSET_TYPE_GROWING_VOD) {
                playlist += "#EXT-X-PLAYLIST-TYPE:EVENT\n";
            }

            if (m_extXStart.enableTag && m_extXStart.hasTimeOffset) {
                porting::string line = "#EXT-X-START:TIME-OFFSET=";
                line += durationMsToStringSeconds(m_extXStart.timeOffset);
                if (m_extXStart.hasCiscoTargetTuningTime) {
                    line += ",CISCO-TARGET-TUNING-TIME=";
                    line += durationMsToStringSeconds(m_extXStart.ciscoTargetTuningTime);
                }
                line += "\n";
                playlist += line;
            }

            if (encryptionState == EncryptedAsset && (type == ABR_STREAM_VIDEO || type == ABR_STREAM_AUDIO)) {
                playlist += "#EXT-X-KEY:METHOD=AES-128,URI=\"8012345678\"\n";
            }

            if (dateTime.length() > 0) {
                playlist += "#EXT-X-PROGRAM-DATE-TIME:" + dateTime + "\n";
            }

            if (type == ABR_STREAM_SUBTITLE && m_singleFileAsset) {
                // one giant subtitle file for the whole asset
                // may not be realistic, but need better WebVTT generator for anything else

                DurationNanos totalDuration = 0;
                for (unsigned int segNum = 0; segNum != numberOfSegmentsInPlaylist; ++segNum) {
                    const DurationNanos duration = segmentDuration[segNum % segmentDuration.size()];
                    totalDuration += duration;
                }

                porting::string line = "#EXTINF:";
                line += durationNanosToStringSeconds(totalDuration, 0, 3);
                line += ",\n";
                line += getSegmentUri(type, 0);
                line += "\n";
                playlist += line;
            } else {
                bool sentLicense = false;
                porting::int64_t byteOffset = 0;
                for (unsigned int segNum = 0; segNum != numberOfSegmentsInPlaylist; ++segNum) {
                    const DurationNanos duration = segmentDuration[segNum % segmentDuration.size()];
                    const porting::int64_t byteCount = iso13818_1::roundDownToPacketSize(iso13818_1::TS_PACKET_SIZE + ((bitrate * abr::DurationHelpers::nanosToMillis(duration)) / (BITS_IN_BYTE * MILLISECONDS_IN_SECOND)));
                    if (m_singleFileAsset) {
                        porting::string line = "#EXT-X-BYTERANGE:";
                        line += porting::lexical_cast<porting::string>(byteCount);
                        line += "@";
                        line += porting::lexical_cast<porting::string>(byteOffset);
                        line += "\n";
                        playlist += line;
                        byteOffset += byteCount;
                    }

                    porting::string line = "#EXTINF:";
                    line += durationNanosToStringSeconds(duration);
                    line += ",\n";
                    line += getSegmentUri(type, segmentNumber + segNum);
                    if (!m_csmLicense.empty() && !sentLicense) {
                        line += "?X-VGDRM-License=";
                        line += m_csmLicense;
                        sentLicense = true;
                    }
                    line += "\n";
                    playlist += line;
                }
            }
            if (endlist) {
                playlist += "#EXT-X-ENDLIST\n";
            }
            return playlist;
        }

        porting::int64_t HlsPlaylistGenerator::getTotalAssetSize(unsigned int numberOfSegments, const porting::vector<DurationNanos>& segmentDuration, BitsPerSecond bitrate) const {
            unsigned int numberOfSegmentsInPlaylist = numberOfSegments;
            if (m_assetType == ABR_ASSET_TYPE_GROWING_VOD) {
                numberOfSegmentsInPlaylist = getMaximumSize();
            }
            porting::int64_t byteOffset = 0;
            for (unsigned int segNum = 0; segNum != numberOfSegmentsInPlaylist; ++segNum) {
                const DurationNanos duration = segmentDuration[segNum % segmentDuration.size()];
                const porting::int64_t byteCount = iso13818_1::roundDownToPacketSize(iso13818_1::TS_PACKET_SIZE + ((bitrate * abr::DurationHelpers::nanosToMillis(duration)) / (BITS_IN_BYTE * MILLISECONDS_IN_SECOND)));
                if (m_singleFileAsset) {
                    byteOffset += byteCount;
                }
            }
            return byteOffset;
        }

} // namespace abr
