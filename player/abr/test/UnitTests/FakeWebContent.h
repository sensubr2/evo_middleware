/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef FAKEWEBCONTENT_H
#define FAKEWEBCONTENT_H

#include "FakeAsyncDownloadRequest.h"
#include "IsoBmffBoxHelper.h"

namespace abr {
    namespace test {
        
        struct CommonContentProvider : public IContentProvider
        {
        protected:
            std::list< std::pair<std::string, std::string> > m_extraHeaders;

            CommonContentProvider()
            {}
        public:
            void addCustomHeader(const std::string& name, const std::string& value) {
                m_extraHeaders.push_back(std::make_pair(name, value));
            }

            virtual void startingDownloadRequest(AbsoluteTimeValue now, const porting::string& url) {}
            virtual void setExtraHeaders(IHttpHeaderSetter& headerSetter) {
                for (std::list< std::pair<std::string, std::string> >::const_iterator header = m_extraHeaders.begin(); header != m_extraHeaders.end(); ++header) {
                    headerSetter.setHeader(header->first, header->second);
                }
            }
            virtual bool noLatency() { return false; }
            virtual int getResponseStatusCode() { return 200; }
            virtual ABR_ASYNC_RESULT getTransferResult() { return ABR_ASYNC_RESULT_COMPLETE; }
        };

        struct StaticContentProvider : public CommonContentProvider
        {
            const porting::string m_content;

            StaticContentProvider(const porting::string& content)
                : m_content(content)
            {}

            virtual abr_uint64_t getContentLength() { return m_content.size(); }

            virtual ABR_HTTP_TRANSFER_PIECE getNextPiece(bool allocateData, const abr_uint64_t startPosition, const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided);
            virtual size_t getNextPieceSize(const abr_uint64_t startPosition, const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided);
            virtual bool gotAllData(const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided);

            virtual IContentProvider::Ptr clone();
        };

        class DurationAndBitrate
        {
            const DurationMs m_segmentDuration;
            const BitsPerSecond m_segmentBitrate;
        public:
            DurationAndBitrate(DurationMs segmentDuration, BitsPerSecond segmentBitrate)
                : m_segmentDuration(segmentDuration)
                , m_segmentBitrate(segmentBitrate)
            {
                LOG_ASSERT(m_segmentDuration > 0, "Segment duration can not be zero");
                LOG_ASSERT(m_segmentBitrate > 0, "Segment bitrate can not be zero");
            }

            DurationMs getDuration() const { return m_segmentDuration; }
            BitsPerSecond getBitrate() const { return m_segmentBitrate; }
            abr_uint64_t getLength() const { return (m_segmentDuration * m_segmentBitrate) / (BITS_IN_BYTE * MILLISECONDS_IN_SECOND); }
        };
        class DurationAndLength
        {
            const DurationMs m_segmentDuration;
            const abr_uint64_t m_segmentLength;
        public:
            DurationAndLength(DurationMs segmentDuration, abr_uint64_t segmentLength)
                : m_segmentDuration(segmentDuration)
                , m_segmentLength(segmentLength)
            {
                LOG_ASSERT(m_segmentDuration > 0, "Segment duration can not be zero");
                LOG_ASSERT(m_segmentLength > 0, "Segment length can not be zero");
            }

            DurationMs getDuration() const { return m_segmentDuration; }
            BitsPerSecond getBitrate() const { return (m_segmentLength * BITS_IN_BYTE * MILLISECONDS_IN_SECOND) / m_segmentDuration; }
            abr_uint64_t getLength() const { return m_segmentLength; }
        };

        struct TsContentProvider : public CommonContentProvider
        {
            const DurationMs m_segmentDuration;
            const abr_uint64_t m_segmentLength;
            const ABR_STREAM_TYPE m_streamType;
            const ABR_PTS_90_KHZ m_segmentPts;

            TsContentProvider(const DurationAndBitrate& segment, ABR_STREAM_TYPE streamType, ABR_PTS_90_KHZ segmentPts)
                : m_segmentDuration(segment.getDuration())
                , m_segmentLength(segment.getLength())
                , m_streamType(streamType)
                , m_segmentPts(segmentPts)
            {}

            TsContentProvider(const DurationAndLength& segment, ABR_STREAM_TYPE streamType, ABR_PTS_90_KHZ segmentPts)
                : m_segmentDuration(segment.getDuration())
                , m_segmentLength(segment.getLength())
                , m_streamType(streamType)
                , m_segmentPts(segmentPts)
            {}
            
            virtual abr_uint64_t getContentLength() { return m_segmentLength; }

            virtual ABR_HTTP_TRANSFER_PIECE getNextPiece(bool allocateData, const abr_uint64_t startPosition, const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided);
            virtual size_t getNextPieceSize(const abr_uint64_t startPosition, const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided);
            virtual bool gotAllData(const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided);

            virtual IContentProvider::Ptr clone();
        };

        struct WebVTTContentProvider : public StaticContentProvider
        {
            const DurationMs m_segmentDuration;
            const ABR_PTS_90_KHZ m_firstPts;
            const DurationMs m_segmentTimestamp;

            static porting::string generateWebVTT(DurationMs segmentDuration, ABR_PTS_90_KHZ firstPts, DurationMs segmentTimestamp);

            WebVTTContentProvider(DurationMs segmentDuration, ABR_PTS_90_KHZ firstPts, DurationMs segmentTimestamp);
            WebVTTContentProvider(DurationMs segmentDuration, ABR_PTS_90_KHZ firstPts, DurationMs segmentTimestamp, const porting::string &webVTT);

            virtual IContentProvider::Ptr clone();
        };

        struct IsoBmffBaseContentProvider : public CommonContentProvider
        {
        protected:
            bool m_builtFragment;
            std::vector<unsigned char> m_data;

            void finalise(IsoFrag* fragment);
        public:
            IsoBmffBaseContentProvider()
                : m_builtFragment(false)
            {}

            ~IsoBmffBaseContentProvider() {
            }

            virtual int getResponseStatusCode() { return (!m_builtFragment) ? 404 : 200; }
            virtual abr_uint64_t getContentLength() { return m_data.size(); }

            virtual ABR_HTTP_TRANSFER_PIECE getNextPiece(bool allocateData, const abr_uint64_t startPosition, const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided);
            virtual size_t getNextPieceSize(const abr_uint64_t startPosition, const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided);
            virtual bool gotAllData(const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided);
        };

        struct IsoBmffInitContentProvider : public IsoBmffBaseContentProvider
        {
        private:
            void buildInitBoxes();

            const ABR_STREAM_TYPE m_streamType;
        public:
            IsoBmffInitContentProvider(ABR_STREAM_TYPE streamType)
                : m_streamType(streamType)
            {
            }

            virtual void startingDownloadRequest(AbsoluteTimeValue now, const porting::string& url) {
                if (!m_builtFragment) {
                    buildInitBoxes();
                }
                IsoBmffBaseContentProvider::startingDownloadRequest(now, url);
            }

            virtual IContentProvider::Ptr clone() {
                porting::shared_ptr< IsoBmffInitContentProvider > ptr(new IsoBmffInitContentProvider(m_streamType));
                ptr->m_extraHeaders = m_extraHeaders;
                return ptr;
            }

        };

        struct IsoBmffSegContentProvider : public IsoBmffBaseContentProvider
        {
        private:
            void buildSegBoxes(DurationMs duration, abr_uint32_t length);

            const DurationMs m_segmentDuration;
            const uint32_t m_segmentLength;
            const ABR_STREAM_TYPE m_streamType;
            const ABR_PTS_90_KHZ m_segmentPts;
        public:
            IsoBmffSegContentProvider(const DurationAndBitrate& segment, ABR_STREAM_TYPE streamType, ABR_PTS_90_KHZ segmentPts)
                : m_segmentDuration(segment.getDuration())
                , m_segmentLength(static_cast<uint32_t>(segment.getLength()))
                , m_streamType(streamType)
                , m_segmentPts(segmentPts)
            {
            }
            IsoBmffSegContentProvider(const DurationAndLength& segment, ABR_STREAM_TYPE streamType, ABR_PTS_90_KHZ segmentPts)
                : m_segmentDuration(segment.getDuration())
                , m_segmentLength(static_cast<uint32_t>(segment.getLength()))
                , m_streamType(streamType)
                , m_segmentPts(segmentPts)
            {
            }

            virtual void startingDownloadRequest(AbsoluteTimeValue now, const porting::string& url) {
                if (!m_builtFragment) {
                    buildSegBoxes(m_segmentDuration, m_segmentLength);
                }
                IsoBmffBaseContentProvider::startingDownloadRequest(now, url);
            }

            virtual ABR_HTTP_TRANSFER_PIECE getNextPiece(bool allocateData, const abr_uint64_t startPosition, const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided);

            virtual IContentProvider::Ptr clone() {
                porting::shared_ptr< IsoBmffSegContentProvider > ptr(new IsoBmffSegContentProvider(DurationAndLength(m_segmentDuration, m_segmentLength), m_streamType, m_segmentPts));
                ptr->m_extraHeaders = m_extraHeaders;
                return ptr;
            }

        };

        template<ABR_ASYNC_RESULT TransferResult = ABR_ASYNC_RESULT_CANCELLED>
        struct ErrorContentProvider : public CommonContentProvider
        {
            const int m_statusCode;

            ErrorContentProvider(int statusCode)
                : m_statusCode(statusCode)
            {}

            virtual bool noLatency() { return true; }

            virtual int getResponseStatusCode() { return m_statusCode; }
            virtual abr_uint64_t getContentLength() { return 0; }

            virtual ABR_ASYNC_RESULT getTransferResult() { return TransferResult; }
            
            virtual ABR_HTTP_TRANSFER_PIECE getNextPiece(bool allocateData, const abr_uint64_t startPosition, const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided) {
                ABR_HTTP_TRANSFER_PIECE piece = {NULL, 0};
                return piece;
            }
            virtual size_t getNextPieceSize(const abr_uint64_t startPosition, const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided) {
                return 0;
            }
            virtual bool gotAllData(const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided) {
                return true;
            }

            virtual IContentProvider::Ptr clone() {
                porting::shared_ptr< ErrorContentProvider<TransferResult> > ptr(new ErrorContentProvider<TransferResult>(m_statusCode));
                ptr->m_extraHeaders = m_extraHeaders;
                return ptr;
            }
        };

    } // namespace test
}// namespace abr

#endif // FAKEWEBCONTENT_H
