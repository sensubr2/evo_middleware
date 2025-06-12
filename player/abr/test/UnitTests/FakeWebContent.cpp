/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "GtestHelper.h"
#include "gtest/gtest.h"

#include "FakeWebContent.h"
#include "AsyncNetworkFacingInterface.h"

namespace abr {
    namespace test {
        namespace {
            // Amount of data to deliver in one piece
            const size_t BlockSize = 4096 * 8;
        }

        ABR_HTTP_TRANSFER_PIECE StaticContentProvider::getNextPiece(bool allocateData, const abr_uint64_t startPosition, const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided) {
            ABR_HTTP_TRANSFER_PIECE piece = {NULL};
            piece.dataByteCount = getNextPieceSize(startPosition, requestSize, alreadyProvided);
            unsigned char* data = const_cast<unsigned char*>(reinterpret_cast<const unsigned char*>(m_content.c_str()) + startPosition + alreadyProvided);
            if(allocateData) {
                piece.data = new unsigned char[piece.dataByteCount];
                memcpy(piece.data, data, piece.dataByteCount);
            } else {
                piece.data = data;
            }
            return piece;
        }

        size_t StaticContentProvider::getNextPieceSize(const abr_uint64_t startPosition, const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided) {
            size_t dataByteCount = 0;
            dataByteCount = static_cast<size_t>(m_content.length() - startPosition - alreadyProvided);
            if(dataByteCount > BlockSize) {
                dataByteCount = BlockSize;
            }
            if((requestSize > 0) && (alreadyProvided + dataByteCount > requestSize)) {
                dataByteCount = static_cast<size_t>(requestSize - alreadyProvided);
            }
            assert(dataByteCount != 0);
            return dataByteCount;
        }

        bool StaticContentProvider::gotAllData(const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided) {
            if(requestSize == 0) {
                return alreadyProvided == m_content.length();
            } else {
                return alreadyProvided == requestSize;
            }
        }

        IContentProvider::Ptr StaticContentProvider::clone() {
            porting::shared_ptr<StaticContentProvider> ptr(new StaticContentProvider(m_content));
            ptr->m_extraHeaders = m_extraHeaders;
            return ptr;
        }

        ABR_HTTP_TRANSFER_PIECE TsContentProvider::getNextPiece(bool allocateData, const abr_uint64_t startPosition, const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided) {
            ABR_HTTP_TRANSFER_PIECE piece = {NULL};
            if(allocateData) {
                piece.dataByteCount = getNextPieceSize(startPosition, requestSize, alreadyProvided);
                piece.data = new unsigned char[piece.dataByteCount];
                memset(piece.data, 0xEE, piece.dataByteCount);
                if(startPosition == 0) {
                    GetAsyncTestSingleton()->setStreamPts(m_streamType, m_segmentPts);
                } else {
                    iso13818_1::PCR pts(m_segmentPts, 0);
                    pts += iso13818_1::PCR().fromMilliseconds(static_cast<unsigned long>((m_segmentDuration *  startPosition) / getContentLength()));
                    GetAsyncTestSingleton()->setStreamPts(m_streamType, pts.getBase());
                }
            }
            return piece;
        }

        size_t TsContentProvider::getNextPieceSize(const abr_uint64_t startPosition, const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided) {
            size_t dataByteCount = 0;
            dataByteCount = static_cast<size_t>(getContentLength() - startPosition - alreadyProvided);
            if(dataByteCount > BlockSize) {
                dataByteCount = BlockSize;
            }
            if((requestSize > 0) && (alreadyProvided + dataByteCount > requestSize)) {
                dataByteCount = static_cast<size_t>(requestSize - alreadyProvided);
            }
            assert(dataByteCount != 0);
            return dataByteCount;
        }

        bool TsContentProvider::gotAllData(const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided) {
            if(requestSize == 0) {
                return alreadyProvided == getContentLength();
            } else {
                return alreadyProvided == requestSize;
            }
        }

        IContentProvider::Ptr TsContentProvider::clone() {
            porting::shared_ptr<TsContentProvider> ptr(new TsContentProvider(DurationAndLength(m_segmentDuration, m_segmentLength), m_streamType, m_segmentPts));
            ptr->m_extraHeaders = m_extraHeaders;
            return ptr;
        }

        porting::string WebVTTContentProvider::generateWebVTT(DurationMs segmentDuration, ABR_PTS_90_KHZ firstPts, DurationMs segmentTimestamp) {
            char startBuffer[50];
            char endBuffer[50];
            sprintf(startBuffer, "%.3f", segmentTimestamp / 1000.0);
            sprintf(endBuffer, "%.3f", (segmentTimestamp + segmentDuration/2) / 1000.0);

            porting::string webVTTContent = porting::string("WEBVTT\nX-TIMESTAMP-MAP=MPEGTS:") + porting::lexical_cast<porting::string>(firstPts) + ",LOCAL:00:00.000\n"
                "\n"
                + porting::string(startBuffer) + " --> " + porting::string(endBuffer) + "\n"
                + "  Test caption\n\n"
                ;
            return webVTTContent;
        }

        WebVTTContentProvider::WebVTTContentProvider(DurationMs segmentDuration, ABR_PTS_90_KHZ firstPts, DurationMs segmentTimestamp)
            : StaticContentProvider(generateWebVTT(segmentDuration, firstPts, segmentTimestamp))
            , m_segmentDuration(segmentDuration)
            , m_firstPts(firstPts)
            , m_segmentTimestamp(segmentTimestamp)
        {
        }

        WebVTTContentProvider::WebVTTContentProvider(DurationMs segmentDuration, ABR_PTS_90_KHZ firstPts, DurationMs segmentTimestamp, const porting::string &webVTT)
            : StaticContentProvider(webVTT)
            , m_segmentDuration(segmentDuration)
            , m_firstPts(firstPts)
            , m_segmentTimestamp(segmentTimestamp)
        {
        }

        IContentProvider::Ptr WebVTTContentProvider::clone() {
            porting::shared_ptr<WebVTTContentProvider> ptr(new WebVTTContentProvider(m_segmentDuration, m_firstPts, m_segmentTimestamp, m_content));
            ptr->m_extraHeaders = m_extraHeaders;
            return ptr;
        }

        void IsoBmffBaseContentProvider::finalise(IsoFrag* fragment) {
            if (fragment != NULL && !fragment->isBuilt()) {
                m_data.resize(fragment->getBoxLength());
                fragment->reset();

                memset(&m_data[0], '<', m_data.size());

                if (!fragment->build(&m_data[0], m_data.size())) {
                    fragment->clearBuilt();
                    m_data.resize(0);
                    m_builtFragment = false;
                } else {
                    m_builtFragment = true;
                }
            }
        }

        ABR_HTTP_TRANSFER_PIECE IsoBmffBaseContentProvider::getNextPiece(bool allocateData, const abr_uint64_t startPosition, const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided) {
            ABR_HTTP_TRANSFER_PIECE piece = { NULL };
            piece.dataByteCount = getNextPieceSize(startPosition, requestSize, alreadyProvided);
            unsigned char* data = &m_data[0] + startPosition + alreadyProvided;
            if (allocateData) {
                piece.data = new unsigned char[piece.dataByteCount];
                memcpy(piece.data, data, piece.dataByteCount);
            } else {
                piece.data = data;
            }
            return piece;
        }

        size_t IsoBmffBaseContentProvider::getNextPieceSize(const abr_uint64_t startPosition, const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided) {
            size_t dataByteCount = 0;
            dataByteCount = static_cast<size_t>(m_data.size() - startPosition - alreadyProvided);
            if (dataByteCount > BlockSize) {
                dataByteCount = BlockSize;
            }
            if ((requestSize > 0) && (alreadyProvided + dataByteCount > requestSize)) {
                dataByteCount = static_cast<size_t>(requestSize - alreadyProvided);
            }
            assert(dataByteCount != 0);
            return dataByteCount;
        }

        bool IsoBmffBaseContentProvider::gotAllData(const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided) {
            if (requestSize == 0) {
                return alreadyProvided == m_data.size();
            } else {
                return alreadyProvided == requestSize;
            }
        }

        void IsoBmffInitContentProvider::buildInitBoxes() {
            vIsoBox *topBox = new vIsoBox;
            vIsoBox *moovBox = new vIsoBox;
            vIsoBox *mvexBoxes = new vIsoBox;
            vIsoBox *trakBoxes = new vIsoBox;
            vIsoBox *mdiaBoxes = new vIsoBox;
            IsoFrag *testFrag = new IsoFrag(topBox);

            topBox->push_back(new IsoBox("ftyp", 24));
            topBox->push_back(new IsoBox("moov", moovBox));
            {
                moovBox->push_back(new MvhdBox(1, 0, 1000));
                moovBox->push_back(new IsoBox("mvex", mvexBoxes));
                moovBox->push_back(new IsoBox("trak", trakBoxes));
                {   // top->moov->trak boxes
                    trakBoxes->push_back(new IsoBox("tkhd", 16));
                    trakBoxes->push_back(new IsoBox("mdia", mdiaBoxes));
                    {   // top->moov->trak->mdia boxes
                        mdiaBoxes->push_back(new MdhdBox(1, 0, 1000));
                        mdiaBoxes->push_back(new HdlrBox(m_streamType));
                    }
                }

                {   // top->moov->mvex boxes
                    mvexBoxes->push_back(new IsoBox("trex", 16));
                }
            }

            // Final step - sweep the hierarchy and setup node-length's
            testFrag->setLengths();
            finalise(testFrag);
            delete testFrag;
        }

        void IsoBmffSegContentProvider::buildSegBoxes(DurationMs duration, abr_uint32_t length) {
            vIsoBox *topBox = new vIsoBox;
            vIsoBox *moofBox = new vIsoBox;
            vIsoBox *trafBox = new vIsoBox;
            IsoFrag *testFrag = new IsoFrag(topBox);

            int samples = static_cast<int>(duration / 40); // 25 samples per second
            if (samples < 1) {
                samples = 1;
            }
            TrunBox *trun = NULL;
            topBox->push_back(new IsoBox("styp", 28));
            topBox->push_back(new IsoBox("moof", moofBox));
            {
                moofBox->push_back(new IsoBox("mfhd", 16));
                moofBox->push_back(new IsoBox("traf", trafBox));
                {
                    trafBox->push_back(new IsoBox("tfhd", 16));
                    uint32_t trnFlags =
                        (iso14496_12::Trun::FIRST_SAMPLE_FLAGS_PRESENT |
                         iso14496_12::Trun::SAMPLE_DURATION_PRESENT |
                         iso14496_12::Trun::SAMPLE_SIZE_PRESENT |
                         iso14496_12::Trun::SAMPLE_FLAGS_PRESENT);
                    trun = new TrunBox(0, trnFlags, samples);
                    trun->setFirstSampleFlags(0x2000000);
                    trafBox->push_back(trun);
                    trafBox->push_back(new IsoBox("sdtp", 454));
                    iso13818_1::PCR pts(m_segmentPts, 0);

                    trafBox->push_back(new TfdtBox(pts.toMilliseconds()));
                }
            }
            // ensure that the segment is always large enough to include our headers and 1 byte of data
            // really low bitrates have enough overhead that we could have a target byte length less than the boxes we have already constructed
            const uint32_t minimumLength = 8 + 28 + testFrag->setLengths();
            uint32_t remainingLength = (length <= minimumLength) ? 9 : (length - 28 - testFrag->setLengths());
            trun->setSampleDetails(static_cast<uint32_t>(duration), remainingLength-8);
            topBox->push_back(new IsoBox("mdat", remainingLength));

            // Final step - sweep the hierarchy and setup node-length's
            testFrag->setLengths();
            finalise(testFrag);
            delete testFrag;
        }

        ABR_HTTP_TRANSFER_PIECE IsoBmffSegContentProvider::getNextPiece(bool allocateData, const abr_uint64_t startPosition, const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided) {
            if (startPosition == 0) {
                GetAsyncTestSingleton()->setStreamPts(m_streamType, m_segmentPts);
            } else {
                iso13818_1::PCR pts(m_segmentPts, 0);
                pts += iso13818_1::PCR().fromMilliseconds(static_cast<unsigned long>((m_segmentDuration *  startPosition) / getContentLength()));
                GetAsyncTestSingleton()->setStreamPts(m_streamType, pts.getBase());
            }
            return IsoBmffBaseContentProvider::getNextPiece(allocateData, startPosition, requestSize, alreadyProvided);
        }
    } // namespace test
}// namespace abr
