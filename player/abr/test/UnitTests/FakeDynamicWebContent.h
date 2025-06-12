/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef FAKEDYNAMICWEBCONTENT_H
#define FAKEDYNAMICWEBCONTENT_H

#include "FakeAsyncDownloadRequest.h"
#include "FakeWebContent.h"
#include "HlsTestHelper.h"
#include "DashTestHelper.h"
#include "PCR.h"

namespace abr {
    namespace test {


        struct IDynamicContentBlob
        {
            virtual ~IDynamicContentBlob() {}

            virtual porting::shared_ptr<IContentProvider> getProviderForRequest(AbsoluteTimeValue now, const porting::string& url) = 0;
        };

        struct DynamicContentProvider : public IContentProvider
        {
            porting::shared_ptr<IDynamicContentBlob> m_blob;
            porting::shared_ptr<IContentProvider> m_internalProvider;

            DynamicContentProvider(porting::shared_ptr<IDynamicContentBlob> blob)
                : m_blob(blob)
            {}

            virtual void startingDownloadRequest(AbsoluteTimeValue now, const porting::string& url) {
                m_internalProvider = m_blob->getProviderForRequest(now, url);
            }
            virtual void setExtraHeaders(IHttpHeaderSetter& headerSetter) {
                m_internalProvider->setExtraHeaders(headerSetter);
            }

            virtual bool noLatency() { return m_internalProvider->noLatency(); }

            virtual int getResponseStatusCode() { return m_internalProvider->getResponseStatusCode(); }
            virtual abr_uint64_t getContentLength() { return m_internalProvider->getContentLength(); }

            virtual ABR_ASYNC_RESULT getTransferResult() { return m_internalProvider->getTransferResult(); }

            virtual ABR_HTTP_TRANSFER_PIECE getNextPiece(bool allocateData, const abr_uint64_t startPosition, const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided) {
                return m_internalProvider->getNextPiece(allocateData, startPosition, requestSize, alreadyProvided);
            }
            virtual size_t getNextPieceSize(const abr_uint64_t startPosition, const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided) {
                return m_internalProvider->getNextPieceSize(startPosition, requestSize, alreadyProvided);
            }
            virtual bool gotAllData(const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided) {
                return m_internalProvider->gotAllData(requestSize, alreadyProvided);
            }

            virtual IContentProvider::Ptr clone() {
                porting::shared_ptr< DynamicContentProvider > ptr(new DynamicContentProvider(m_blob));
                return ptr;
            }
        };

        struct DynamicPlaylistBlob : public IDynamicContentBlob
        {
            const HlsPlaylistGenerator m_generator;
            const ABR_STREAM_TYPE m_streamType;
            const unsigned int m_numberOfSegments;
            const porting::vector<DurationNanos> m_segmentDurations;
            const unsigned int m_targetDuration;
            const unsigned int m_startingSegmentNumber;
            const BitsPerSecond m_bitrate;
            const HlsPlaylistGenerator::AssetEncryptionState m_encryptionState;
            const DurationMs m_updatePlaylistDuration;
            const AbsoluteTimeValue m_playlistStartDateTime;

            DynamicPlaylistBlob(const HlsPlaylistGenerator& generator,
                ABR_STREAM_TYPE type,
                unsigned int numberOfSegments,
                const porting::vector<DurationNanos>& segmentDuration,
                unsigned int targetDuration,
                unsigned int segmentNumber,
                BitsPerSecond bitrate,
                DurationMs updatePlaylistDuration,
                const AbsoluteTimeValue playlistStartDateTime = (AbsoluteTimeValue)(-1))
                : m_generator(generator)
                , m_streamType(type)
                , m_numberOfSegments(numberOfSegments)
                , m_segmentDurations(segmentDuration)
                , m_targetDuration(targetDuration)
                , m_startingSegmentNumber(segmentNumber)
                , m_bitrate(bitrate)
                , m_encryptionState(HlsPlaylistGenerator::UnencryptedAsset)
                , m_updatePlaylistDuration(updatePlaylistDuration)
                , m_playlistStartDateTime(playlistStartDateTime)
            {
            }

            virtual porting::shared_ptr<IContentProvider> getProviderForRequest(AbsoluteTimeValue now, const porting::string& url);
        };

        struct DynamicManifestBlob : public IDynamicContentBlob
        {
            const DashPlaylistGenerator m_generator;
            const porting::vector<BitsPerSecond> m_bitrates;
            const porting::vector<porting::string> m_audioLanguages;
            const porting::vector<BitsPerSecond> m_audioBitrates;
            const porting::vector<porting::string> m_subtitleLanguages;
            const unsigned int m_numberOfSegments;
            const porting::vector<DurationNanos> m_segmentDurations;
            const unsigned int m_startingSegmentNumber;

            DynamicManifestBlob(const DashPlaylistGenerator& generator,
                                const porting::vector<BitsPerSecond>& bitrates,
                                const porting::vector<porting::string>& audioLanguages,
                                const porting::vector<BitsPerSecond>& audioBitrates,
                                const porting::vector<porting::string>& subtitleLanguages,
                                unsigned int numberOfSegments,
                                const porting::vector<DurationNanos>& segmentDuration,
                                unsigned int segmentNumber)
                : m_generator(generator)
                , m_bitrates(bitrates)
                , m_audioLanguages(audioLanguages)
                , m_audioBitrates(audioBitrates)
                , m_subtitleLanguages(subtitleLanguages)
                , m_numberOfSegments(numberOfSegments)
                , m_segmentDurations(segmentDuration)
                , m_startingSegmentNumber(segmentNumber)
            {
            }

            virtual porting::shared_ptr<IContentProvider> getProviderForRequest(AbsoluteTimeValue now, const porting::string& url);
        };

        struct DynamicTSBlob : public IDynamicContentBlob
        {
            const PlaylistGenerator::Ptr m_generator;
            const unsigned int m_numberOfSegments;
            const porting::vector<DurationNanos> m_segmentDurations;
            const unsigned int m_startingSegmentNumber;
            const BitsPerSecond m_bitrate;
            const BitsPerSecond m_audioBitrate;
            const iso13818_1::PCR m_firstPts;

            DynamicTSBlob(const PlaylistGenerator& generator,
                unsigned int numberOfSegments,
                const porting::vector<DurationNanos>& segmentDuration,
                unsigned int segmentNumber,
                BitsPerSecond bitrate,
                BitsPerSecond audioBitrate,
                const iso13818_1::PCR& firstPts)
                : m_generator(generator.clone())
                , m_numberOfSegments(numberOfSegments)
                , m_segmentDurations(segmentDuration)
                , m_startingSegmentNumber(segmentNumber)
                , m_bitrate(bitrate)
                , m_audioBitrate(audioBitrate)
                , m_firstPts(firstPts)
            {
            }

            virtual porting::shared_ptr<IContentProvider> getProviderForRequest(AbsoluteTimeValue now, const porting::string& url);
        };

        struct DynamicAacBlob : public IDynamicContentBlob
        {
            const PlaylistGenerator::Ptr m_generator;
            const unsigned int m_numberOfSegments;
            const porting::vector<DurationNanos> m_segmentDurations;
            const unsigned int m_startingSegmentNumber;
            const porting::string m_language;
            const BitsPerSecond m_audioBitrate;
            const iso13818_1::PCR m_firstPts;

            DynamicAacBlob(const PlaylistGenerator& generator,
                unsigned int numberOfSegments,
                const porting::vector<DurationNanos>& segmentDuration,
                unsigned int segmentNumber,
                const porting::string& language,
                BitsPerSecond audioBitrate,
                const iso13818_1::PCR& firstPts)
                : m_generator(generator.clone())
                , m_numberOfSegments(numberOfSegments)
                , m_segmentDurations(segmentDuration)
                , m_startingSegmentNumber(segmentNumber)
                , m_language(language)
                , m_audioBitrate(audioBitrate)
                , m_firstPts(firstPts)
            {
            }

            virtual porting::shared_ptr<IContentProvider> getProviderForRequest(AbsoluteTimeValue now, const porting::string& url);
        };

        struct DynamicWebVTTBlob : public IDynamicContentBlob
        {
            const PlaylistGenerator::Ptr m_generator;
            const unsigned int m_numberOfSegments;
            const porting::vector<DurationNanos> m_segmentDurations;
            const unsigned int m_startingSegmentNumber;
            const porting::string m_language;
            const iso13818_1::PCR m_firstPts;

            DynamicWebVTTBlob(const PlaylistGenerator& generator,
                unsigned int numberOfSegments,
                const porting::vector<DurationNanos>& segmentDuration,
                unsigned int segmentNumber,
                const porting::string& language,
                const iso13818_1::PCR& firstPts)
                : m_generator(generator.clone())
                , m_numberOfSegments(numberOfSegments)
                , m_segmentDurations(segmentDuration)
                , m_startingSegmentNumber(segmentNumber)
                , m_language(language)
                , m_firstPts(firstPts)
            {
            }

            virtual porting::shared_ptr<IContentProvider> getProviderForRequest(AbsoluteTimeValue now, const porting::string& url);
        };

        struct DynamicIsoBmffSegBlob : public IDynamicContentBlob
        {
            const PlaylistGenerator::Ptr m_generator;
            const ABR_STREAM_TYPE m_streamType;
            const unsigned int m_numberOfSegments;
            const porting::vector<DurationNanos> m_segmentDurations;
            const unsigned int m_startingSegmentNumber;
            const BitsPerSecond m_bitrate;
            const porting::string m_language;
            const iso13818_1::PCR m_firstPts;

            DynamicIsoBmffSegBlob(const PlaylistGenerator& generator,
                          ABR_STREAM_TYPE streamType,
                          unsigned int numberOfSegments,
                          const porting::vector<DurationNanos>& segmentDuration,
                          unsigned int segmentNumber,
                          BitsPerSecond bitrate,
                          const porting::string& language,
                          const iso13818_1::PCR& firstPts)
                : m_generator(generator.clone())
                , m_streamType(streamType)
                , m_numberOfSegments(numberOfSegments)
                , m_segmentDurations(segmentDuration)
                , m_startingSegmentNumber(segmentNumber)
                , m_bitrate(bitrate)
                , m_language(language)
                , m_firstPts(firstPts)
            {
            }

            virtual porting::shared_ptr<IContentProvider> getProviderForRequest(AbsoluteTimeValue now, const porting::string& url);
        };

    } // namespace test
}// namespace abr

#endif // FAKEDYNAMICWEBCONTENT_H
