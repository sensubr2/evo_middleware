/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "GtestHelper.h"
#include "gtest/gtest.h"

#include "OnDiskWebContent.h"
#include "AsyncNetworkFacingInterface.h"

namespace abr {
    namespace test {
        namespace {
            // Amount of data to deliver in one piece
            const size_t BlockSize = 4096 * 8;
        }

        OnDiskContentProvider::OnDiskContentProvider(const porting::string& baseUrl,
                              const porting::string& baseDirectory)
            : m_baseUrl(baseUrl)
            , m_baseDirectory(baseDirectory)
            , m_filesize(0)
        {
            m_tempBuffer.reserve(BlockSize);
        }

        void OnDiskContentProvider::startingDownloadRequest(AbsoluteTimeValue now, const porting::string& url) {
            if (url.find(m_baseUrl) == 0) {
                porting::string filename = m_baseDirectory + url.substr(m_baseUrl.size());
                size_t query = filename.find('?');
                if (query != std::string::npos) {
                    filename = filename.substr(0, query);
                }
                m_file.open(filename.c_str(), std::ios::binary | std::ios::in);
                m_file.seekg(0, std::ios::end);
                std::streampos endPos = m_file.tellg();
                m_file.seekg(0, std::ios::beg);
                m_filesize = static_cast<abr_uint64_t>(endPos);
            }
        }

        int OnDiskContentProvider::getResponseStatusCode() { return (m_file.is_open() ? 200 : 404); }

        abr_uint64_t OnDiskContentProvider::getContentLength() { return m_filesize; }

        ABR_ASYNC_RESULT OnDiskContentProvider::getTransferResult() { return ABR_ASYNC_RESULT_COMPLETE; }

        ABR_HTTP_TRANSFER_PIECE OnDiskContentProvider::getNextPiece(bool allocateData, const abr_uint64_t startPosition, const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided) {
            ABR_HTTP_TRANSFER_PIECE piece = { NULL };
            piece.dataByteCount = getNextPieceSize(startPosition, requestSize, alreadyProvided);
            if (allocateData) {
                piece.data = new unsigned char[piece.dataByteCount];
                m_file.seekg(startPosition + alreadyProvided);
                m_file.read(reinterpret_cast<char*>(piece.data), piece.dataByteCount);
            } else {
                m_tempBuffer.resize(piece.dataByteCount);
                piece.data = &m_tempBuffer[0];
                m_file.seekg(startPosition + alreadyProvided);
                m_file.read(reinterpret_cast<char*>(piece.data), piece.dataByteCount);
            }
            return piece;
        }
        size_t OnDiskContentProvider::getNextPieceSize(const abr_uint64_t startPosition, const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided) {
            size_t dataByteCount = 0;
            dataByteCount = static_cast<size_t>(m_filesize - startPosition - alreadyProvided);
            if (dataByteCount > BlockSize) {
                dataByteCount = BlockSize;
            }
            if ((requestSize > 0) && (alreadyProvided + dataByteCount > requestSize)) {
                dataByteCount = static_cast<size_t>(requestSize - alreadyProvided);
            }
            assert(dataByteCount != 0);
            return dataByteCount;
        }
        bool OnDiskContentProvider::gotAllData(const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided) {
            if (requestSize == 0) {
                return alreadyProvided == m_filesize;
            } else {
                return alreadyProvided == requestSize;
            }
        }

        IContentProvider::Ptr OnDiskContentProvider::clone() {
            porting::shared_ptr< OnDiskContentProvider > ptr(new OnDiskContentProvider(m_baseUrl, m_baseDirectory));
            return ptr;
        }
    } // namespace test
}// namespace abr
