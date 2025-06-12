/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef ONDISKWEBCONTENT_H
#define ONDISKWEBCONTENT_H

#include "FakeAsyncDownloadRequest.h"
#include "FakeWebContent.h"
#include <fstream>

namespace abr {
    namespace test {
        struct OnDiskContentProvider : public CommonContentProvider
        {
            const porting::string m_baseUrl;
            const porting::string m_baseDirectory;
            std::fstream m_file;
            abr_uint64_t m_filesize;
            porting::vector<unsigned char> m_tempBuffer;

            OnDiskContentProvider(const porting::string& baseUrl,
                                  const porting::string& baseDirectory);

            virtual void startingDownloadRequest(AbsoluteTimeValue now, const porting::string& url);

            virtual int getResponseStatusCode();

            virtual abr_uint64_t getContentLength();

            virtual ABR_ASYNC_RESULT getTransferResult();

            virtual ABR_HTTP_TRANSFER_PIECE getNextPiece(bool allocateData, const abr_uint64_t startPosition, const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided);
            virtual size_t getNextPieceSize(const abr_uint64_t startPosition, const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided);
            virtual bool gotAllData(const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided);

            virtual IContentProvider::Ptr clone();
        };
    } // namespace test
}// namespace abr

#endif // ONDISKWEBCONTENT_H
