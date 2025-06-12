/*
 * Copyright (c) 2014: Cisco Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in Cisco Limited and
 * may not be used except in accordance with the terms of the license that you
 * have entered into with Cisco Limited. Use of this material without an express
 * license from Cisco Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

#include "HttpAsyncContentDownload.h"

#include "PortableObjects.h"

#include "AbrCommon.h"

#include "HttpTestControls.h"

struct ReceivedPieces {
    OBJECT_TYPE objectType;
    abr::porting::list<ABR_HTTP_TRANSFER_PIECE> pieces;
};

size_t getSize(const ReceivedPieces& data) {
    size_t size = 0;
    for(abr::porting::list<ABR_HTTP_TRANSFER_PIECE>::const_iterator piece = data.pieces.begin();
        piece != data.pieces.end();
        ++piece)
    {
        size += piece->dataByteCount;
    }
    return size;
}

template<bool FreeForwards>
void FreeReceivedPieces(ABR_SESSION s, const ABR_HTTP_HANDLE h, ReceivedPieces& data) {
    assert(h != ABR_INVALID_HTTP_HANDLE);
    assert(!data.pieces.empty());
    
    size_t totalFreedSynchronously = 0;
    while(!data.pieces.empty()) {
        ABR_HTTP_TRANSFER_PIECE piece;
        if(FreeForwards) {
            piece = data.pieces.front();
            data.pieces.pop_front();
        } else {
            piece = data.pieces.back();
            data.pieces.pop_back();
        }
        
        if(::AbrAsyncFreeObjectData(h, data.objectType, &piece) == ABR_ASYNC_ACTION_COMPLETED_IMMEDIATELY) {
            totalFreedSynchronously += piece.dataByteCount;
        }
    }

    if(totalFreedSynchronously > 0) {
        ::AbrAsyncObjectDataFreed(s, h, data.objectType, totalFreedSynchronously);
    }

    assert(data.pieces.empty());
}

#define FreeReceivedPiecesForwards FreeReceivedPieces<true>
#define FreeReceivedPiecesBackwards FreeReceivedPieces<false>

#include <fstream>
void writeToDisk(const abr::porting::string &filename, const ReceivedPieces& data) {
    std::ofstream file(filename.c_str(), std::ios::binary | std::ios::out);
    for(abr::porting::list<ABR_HTTP_TRANSFER_PIECE>::const_iterator piece = data.pieces.begin(); piece != data.pieces.end(); ++piece) {
        file.write(reinterpret_cast<char*>(piece->data), piece->dataByteCount);
    }
    file.close();
}

static abr::porting::mutex g_filenameMutex;
int counter = 0;

abr::porting::string makeFilename() {
    abr::porting::mutex::scoped_lock lock(g_filenameMutex);
    ++counter;
    return abr::porting::string("file_") + abr::porting::lexical_cast<abr::porting::string>(counter);
}

abr::porting::string getDownloadRate(size_t bytesDownloaded, unsigned long millisecondsElapsed) {
    double rate = (8000.0 * bytesDownloaded) / millisecondsElapsed;
    char result[50];

    if(rate > 1000000000) {
        abr::porting::abr_sprintf(result, "%.3f Gb/s", rate/1000000000);
    } else if(rate > 1000000) {
        abr::porting::abr_sprintf(result, "%.3f Mb/s", rate/1000000);
    } else if(rate > 1000) {
        abr::porting::abr_sprintf(result, "%.3f Kb/s", rate/1000);
    } else {
        abr::porting::abr_sprintf(result, "%.0f b/s", rate);
    }
    return result;
}

struct Session;
abr::porting::mutex g_downloadCompleteMutex;
abr::porting::condition g_downloadCompleteCondition;

struct HandleDetails : private abr::porting::noncopyable
{
    abr::porting::mutex m;
    abr::porting::condition cv;

    Session *session;
    ABR_HTTP_HANDLE httpHandle;
    MemoryPoolType poolType;
    int supportedUsage;

    bool downloadInProgress;
    bool downloadComplete;
    bool waitingForMemorySpace;
    bool waitingForUpdate;
    int lastResponseCode;
    int lastCompleteReason;
    long expectedDownloadSize;
    unsigned long downloadStartTime;
    unsigned long headersCompleteTime;
    unsigned long downloadCompleteTime;

    ReceivedPieces partialDownload;
    abr::porting::list<ReceivedPieces> completedDownloads;
    abr::porting::string playlistDownload;
    
    abr::porting::mutex allocationMutex;
    size_t allocatedAmount[2];

    bool cancelNextDownloadAfterHeaders;
    bool cancelNextDownloadAfterSomeData;

    const bool isCircular() const {
        return (supportedUsage & ABR_HTTP_POOL_IS_CIRCULAR) == ABR_HTTP_POOL_IS_CIRCULAR;
    }
    
    HandleDetails()
        : session(NULL)
        , httpHandle(ABR_INVALID_HTTP_HANDLE)
        , poolType(static_cast<MemoryPoolType>(0))
        , supportedUsage(0)
        , downloadInProgress(false)
        , downloadComplete(false)
        , waitingForMemorySpace(false)
        , waitingForUpdate(false)
        , lastResponseCode(0)
        , lastCompleteReason(ABR_ASYNC_RESULT_COMPLETE)
        , expectedDownloadSize(0)
        , cancelNextDownloadAfterHeaders(false)
        , cancelNextDownloadAfterSomeData(false)
    {
        allocatedAmount[MEMORY_POOL] = 0;
        allocatedAmount[INTERMEDIATE_BUFFER] = 0;
    }

    ~HandleDetails() {
        assert(httpHandle == ABR_INVALID_HTTP_HANDLE);
        assert(partialDownload.pieces.empty());
        assert(completedDownloads.empty());
    }

    void create(const unsigned long maximumMemoryPoolSize) {
        abr::porting::mutex::scoped_lock l(m);
        
        assert(httpHandle == ABR_INVALID_HTTP_HANDLE);

        httpHandle = ::AbrAsyncCreateHttpContentDownload(reinterpret_cast<ABR_SESSION>(this), maximumMemoryPoolSize, poolType, &supportedUsage);
        
        assert(httpHandle != ABR_INVALID_HTTP_HANDLE);
        LOG_MILESTONE("Created download handle " + abr::porting::lexical_cast<abr::porting::string>(httpHandle));
    }

    void destroy() {
        abr::porting::mutex::scoped_lock l(m);
        
        LOG_MILESTONE("Destroying download handle " + abr::porting::lexical_cast<abr::porting::string>(httpHandle));

        assert(httpHandle != ABR_INVALID_HTTP_HANDLE);
        assert(downloadInProgress == false);
        
        ::AbrAsyncDestroyHttpContentDownload(httpHandle);
        httpHandle = ABR_INVALID_HTTP_HANDLE;
    }

    ABR_ASYNC_ACTION_RESULT beginDownload(const abr::porting::string& url, bool usePlaylistBuffer, abr_uint64_t offset = 0, abr_uint64_t length = 0) {
        abr::porting::mutex::scoped_lock l(m);
        
        LOG_MILESTONE("Starting download of \"" + url + "\" handle " + abr::porting::lexical_cast<abr::porting::string>(httpHandle));
        assert(httpHandle != ABR_INVALID_HTTP_HANDLE);
        assert(downloadInProgress == false);
        assert(partialDownload.pieces.empty());

        downloadComplete = false;
        downloadInProgress = true;
        waitingForMemorySpace = false;
        waitingForUpdate = false;
        lastResponseCode = 0;
        lastCompleteReason = ABR_ASYNC_RESULT_COMPLETE;
        expectedDownloadSize = 0;
        downloadStartTime = abr::porting::getMillisecondCounter();
        headersCompleteTime = downloadStartTime;
        downloadCompleteTime = downloadStartTime;
        partialDownload.objectType = (usePlaylistBuffer ? INTERMEDIATE_BUFFER : MEMORY_POOL);
        playlistDownload.clear();

        DOWNLOAD_REQUEST_DETAIL requestDetails = {NULL};
        requestDetails.objectUrl = url.c_str();
        requestDetails.startPosition = offset;
        requestDetails.requestSize = length;
        requestDetails.contentEncoding = (usePlaylistBuffer ? HttpCompressionGzip : HttpCompressionIdentity);

        return AbrAsyncIssueHttpRequest(
            httpHandle,
            partialDownload.objectType,
            &requestDetails);
    }

    size_t responseReceived(const int statusCode) {
        abr::porting::mutex::scoped_lock l(m);
        assert(downloadInProgress);
        lastResponseCode = statusCode;

        headersCompleteTime = abr::porting::getMillisecondCounter();

        expectedDownloadSize = -1;
        const char *lengthStr = NULL;
        if(AbrGetResponseHeader(httpHandle, "Content-Length", &lengthStr) == ABR_HEADER_PRESENT) {
            expectedDownloadSize = abr::porting::lexical_cast<long, abr::porting::string>(lengthStr);
        }

        LOG_MILESTONE("Got response " + abr::porting::lexical_cast<abr::porting::string>(statusCode) +
            " expected download size " + abr::porting::lexical_cast<abr::porting::string>(expectedDownloadSize) +
            " handle " + abr::porting::lexical_cast<abr::porting::string>(httpHandle));
        if(cancelNextDownloadAfterHeaders) {
            LOG_MILESTONE("Cancelling after headers");
            return 0;
        } else {
            if(statusCode >= 200 && statusCode <= 299) {
                return 64 * 1024;
            } else {
                return 0;
            }
        }
    }

    void dataReceived(ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status) {
        abr::porting::mutex::scoped_lock l(m);

        assert(downloadInProgress);
        if(objectData != NULL) {
            assert(status != ABR_ASYNC_PROGRESS_WAITING_FOR_SPACE);
            assert(waitingForMemorySpace == false);
            {
                abr::porting::mutex::scoped_lock allocationLock(allocationMutex);
                allocatedAmount[partialDownload.objectType] += objectData->dataByteCount;
            }
            if(partialDownload.objectType == INTERMEDIATE_BUFFER) {
                playlistDownload += abr::porting::string(reinterpret_cast<const char*>(objectData->data), objectData->dataByteCount);
            } else {
                if(!partialDownload.pieces.empty() && isCircular()) {
                    // try coalescing
                    ABR_HTTP_TRANSFER_PIECE &old = partialDownload.pieces.back();
                    const unsigned char *oldEnd = old.data + old.dataByteCount;
                    if(oldEnd == objectData->data) {
                        // old end and new start are the same point, extend old piece to cover new part
                        old.dataByteCount += objectData->dataByteCount;
                    } else {
                        // old end is different, need to store separately
                        partialDownload.pieces.push_back(*objectData);
                    }
                } else {
                    partialDownload.pieces.push_back(*objectData);
                }
            }
        } else {
            assert(status != ABR_ASYNC_PROGRESS_MORE_DATA_TO_COME);
        }
        if(status == ABR_ASYNC_PROGRESS_WAITING_FOR_SPACE) {
            LOG_MILESTONE("Download paused, waiting for more space handle " + abr::porting::lexical_cast<abr::porting::string>(httpHandle));
            waitingForMemorySpace = true;
            l.unlock();
            // do on main thread instead?
            LOG_MILESTONE("Freeing oldest download");
            freeFirstDownload();
        } else if(status == ABR_ASYNC_PROGRESS_MORE_DATA_TO_COME) {
            waitingForMemorySpace = false;
        } else {
            waitingForUpdate = false;
            waitingForMemorySpace = false;
        }

        if(cancelNextDownloadAfterSomeData && !partialDownload.pieces.empty()) {
            LOG_MILESTONE("Cancelling download");
            ::AbrAsyncCancelHttpRequest(httpHandle);
        }
    }

    void transferComplete(const ABR_ASYNC_RESULT reason) {
        abr::porting::mutex::scoped_lock lock(g_downloadCompleteMutex);
        abr::porting::mutex::scoped_lock l(m);
        assert(downloadInProgress);

        downloadInProgress = false;
        downloadComplete = true;
        lastCompleteReason = reason;
        downloadCompleteTime = abr::porting::getMillisecondCounter();

        if(cancelNextDownloadAfterHeaders || cancelNextDownloadAfterSomeData) {
            assert(reason == ABR_ASYNC_RESULT_CANCELLED);
        }

        if(reason == ABR_ASYNC_RESULT_COMPLETE) {
            size_t downloadSize = getSize(partialDownload);
            if(partialDownload.objectType == INTERMEDIATE_BUFFER) {
                downloadSize = playlistDownload.size();
            }

            LOG_MILESTONE("Download completed (headers: " + abr::porting::lexical_cast<abr::porting::string>(headersCompleteTime - downloadStartTime) +
                "ms, body: " + abr::porting::lexical_cast<abr::porting::string>(downloadCompleteTime - headersCompleteTime) +
                "ms) " + abr::porting::lexical_cast<abr::porting::string>(httpHandle));
            LOG_MESSAGE("Expected: " + abr::porting::lexical_cast<abr::porting::string>(expectedDownloadSize)
                + " bytes, got: " + abr::porting::lexical_cast<abr::porting::string>(downloadSize)
                + " bytes in " + abr::porting::lexical_cast<abr::porting::string>(downloadCompleteTime - downloadStartTime)
                + "ms (overall rate: " + getDownloadRate(downloadSize, downloadCompleteTime - downloadStartTime)
                + ", body rate: " + getDownloadRate(downloadSize, downloadCompleteTime - headersCompleteTime)
                + ")");

            writeToDisk(makeFilename(), partialDownload);
            if(!partialDownload.pieces.empty()) {
                completedDownloads.push_back(partialDownload);
                partialDownload.pieces.clear();
            }
        } else {
            LOG_MILESTONE("Download failed (reason: " + abr::porting::lexical_cast<abr::porting::string>(reason) + ") " + abr::porting::lexical_cast<abr::porting::string>(httpHandle));
            if(!partialDownload.pieces.empty()) {
                FreeReceivedPiecesBackwards(reinterpret_cast<ABR_SESSION>(this), httpHandle, partialDownload);
            }
        }
        cancelNextDownloadAfterHeaders = false;
        cancelNextDownloadAfterSomeData = false;
        cv.notify_all();
        g_downloadCompleteCondition.notify_all();
    }

    void dataFreed(const OBJECT_TYPE type, const size_t sizeFreed) {
        abr::porting::mutex::scoped_lock allocationLock(allocationMutex);
        assert(allocatedAmount[type] >= sizeFreed);
        allocatedAmount[type] -= sizeFreed;
        LOG_MILESTONE("Freed data (freed: " + abr::porting::lexical_cast<abr::porting::string>(sizeFreed) +
            ", allocated: " + abr::porting::lexical_cast<abr::porting::string>(allocatedAmount[type]) +
            ") for handle " + abr::porting::lexical_cast<abr::porting::string>(httpHandle));
    }
    
    bool isDownloadComplete() {
        abr::porting::mutex::scoped_lock l(m);
        if(!downloadComplete) {
            assert(downloadInProgress);
        }
        return downloadComplete;
    }

    bool waitForDownloadComplete(unsigned long timeoutMs) {
        abr::porting::mutex::scoped_lock l(m);
        if(!downloadComplete) {
            assert(downloadInProgress);
            if(timeoutMs > 0) {
                abr::porting::milliseconds startTime(abr::porting::getMillisecondCounter());
                while(!downloadComplete) {
                    abr::porting::milliseconds now(abr::porting::getMillisecondCounter());
#ifdef ABR_NO_BOOST
                    abr::porting::milliseconds remaining = now - startTime + timeoutMs;
#else
                    abr::porting::milliseconds remaining((now - startTime + abr::porting::milliseconds(timeoutMs)).total_milliseconds());
#endif
                    cv.timed_wait(l, remaining);
                }
            } else {
                while(!downloadComplete) {
                    cv.wait(l);
                }
            }
        }
        return downloadComplete;
    }

    void freeFirstDownload() {
        abr::porting::mutex::scoped_lock l(m);

        assert(httpHandle != ABR_INVALID_HTTP_HANDLE);
        if(!completedDownloads.empty()) {
            FreeReceivedPiecesForwards(reinterpret_cast<ABR_SESSION>(this), httpHandle, completedDownloads.front());
            completedDownloads.pop_front();
        }
    }

    void freePartialDownload() {
        abr::porting::mutex::scoped_lock l(m);

        assert(httpHandle != ABR_INVALID_HTTP_HANDLE);
        assert(downloadInProgress == false);

        if(!partialDownload.pieces.empty()) {
            FreeReceivedPiecesBackwards(reinterpret_cast<ABR_SESSION>(this), httpHandle, partialDownload);
        }
        assert(partialDownload.pieces.empty());
    }

    void freeAll() {
        abr::porting::mutex::scoped_lock l(m);
        
        assert(httpHandle != ABR_INVALID_HTTP_HANDLE);
        assert(downloadInProgress == false);

        while(!completedDownloads.empty()) {
            FreeReceivedPiecesForwards(reinterpret_cast<ABR_SESSION>(this), httpHandle, completedDownloads.front());
            completedDownloads.pop_front();
        }
        if(!partialDownload.pieces.empty()) {
            FreeReceivedPiecesBackwards(reinterpret_cast<ABR_SESSION>(this), httpHandle, partialDownload);
        }
    }
};

#ifdef __cplusplus
extern "C" {
#endif

size_t AbrAsyncHttpResponseReceived(ABR_SESSION s, ABR_HTTP_HANDLE h, const int statusCode) {
    HandleDetails* hd = reinterpret_cast<HandleDetails*>(s);
    return hd->responseReceived(statusCode);
}

void AbrAsyncHttpDataReceived(ABR_SESSION s, ABR_HTTP_HANDLE h, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status) {
    HandleDetails* hd = reinterpret_cast<HandleDetails*>(s);
    hd->dataReceived(objectData, status);
}

void AbrAsyncTransferComplete(ABR_SESSION s, ABR_HTTP_HANDLE h, const ABR_ASYNC_RESULT reason) {
    HandleDetails* hd = reinterpret_cast<HandleDetails*>(s);
    hd->transferComplete(reason);
}

void AbrAsyncObjectDataFreed(ABR_SESSION s, ABR_HTTP_HANDLE h, const OBJECT_TYPE type, const size_t sizeFreed) {
    HandleDetails* hd = reinterpret_cast<HandleDetails*>(s);
    hd->dataFreed(type, sizeFreed);
}

#ifdef __cplusplus
};
#endif

struct Session
{
    HandleDetails handles[3];

    Session() {
        LOG_MILESTONE("Creating Session");
        for(int i = 0; i < 3; ++i) {
            handles[i].poolType = static_cast<MemoryPoolType>(i);
            handles[i].session = this;
        }
    }

    ~Session() {
        LOG_MILESTONE("Destroying Session");
    }

    void createHttpHandle(const unsigned long maximumMemoryPoolSize, const MemoryPoolType memoryPoolType) {
        LOG_MILESTONE("Creating Handle " + abr::porting::lexical_cast<abr::porting::string>(memoryPoolType));
        handles[memoryPoolType].create(maximumMemoryPoolSize);
    }

    void destroyHttpHandle(const MemoryPoolType memoryPoolType) {
        LOG_MILESTONE("Destroying Handle " + abr::porting::lexical_cast<abr::porting::string>(memoryPoolType));
        handles[memoryPoolType].freeAll();
        handles[memoryPoolType].destroy();
        LOG_MILESTONE("Destroyed Handle " + abr::porting::lexical_cast<abr::porting::string>(memoryPoolType));
    }

    void beginDownload(const abr::porting::string& url, bool usePlaylistBuffer, const MemoryPoolType memoryPoolType, abr_uint64_t offset = 0, abr_uint64_t length = 0) {
        LOG_MILESTONE("Begin download of " + url + " with handle " + abr::porting::lexical_cast<abr::porting::string>(memoryPoolType));
        ABR_ASYNC_ACTION_RESULT result = ABR_ASYNC_ACTION_INVALID_HANDLE;
        result = handles[memoryPoolType].beginDownload(url, usePlaylistBuffer, offset, length);
        assert(result == ABR_ASYNC_ACTION_PENDING);
    }

    bool queryDownloadComplete(const MemoryPoolType memoryPoolType) {
        return handles[memoryPoolType].isDownloadComplete();
    }

    bool waitForDownloadComplete(unsigned long timeoutMs, const MemoryPoolType memoryPoolType) {
        LOG_MILESTONE("Waiting for download to complete for Handle " + abr::porting::lexical_cast<abr::porting::string>(memoryPoolType));
        return handles[memoryPoolType].waitForDownloadComplete(timeoutMs);
    }
    
    void freeFirstDownload(const MemoryPoolType memoryPoolType) {
        LOG_MILESTONE("Freeing oldest download for Handle " + abr::porting::lexical_cast<abr::porting::string>(memoryPoolType));
        handles[memoryPoolType].freeFirstDownload();
    }

    void freeDownloads(const MemoryPoolType memoryPoolType) {
        LOG_MILESTONE("Freeing all downloads for Handle " + abr::porting::lexical_cast<abr::porting::string>(memoryPoolType));
        handles[memoryPoolType].freeAll();
    }
};

#include <iostream>
static abr::porting::mutex mutex;

void stdOutLogger(const char *file, const int line, const int logLevel, const char *logEntry) {
    abr::porting::mutex::scoped_lock lock(mutex);

    static unsigned long startTime = abr::porting::getMillisecondCounter();
    static abr::porting::vector<const char*> logLevelLabels =
            abr::porting::list_of<const char*>("Issue")("Problem")("Milestone")("Message")("Trace");

    std::cout << "[" << (abr::porting::getMillisecondCounter() - startTime) << "] " << file << ":" << line << " " << logLevelLabels[logLevel] << ":" << logEntry;
}

struct actions {
    abr::porting::string url;
    OBJECT_TYPE type;
    abr_uint64_t offset;
    abr_uint64_t length;
};

#include <string>
#include <vector>

abr::porting::vector<abr::porting::list<actions> > parseCommands(const abr::porting::string& filename) {
    std::ifstream file(filename.c_str());
    std::string line;
    int lineNo = 0;
    abr::porting::vector<abr::porting::list<actions> > results;
    while(std::getline(file, line)) {
        ++lineNo;
        if(!line.empty()) {
            if(line[0] == '#') {
                // comment
            } else {
                std::vector<std::string::size_type> commaPositions;
                std::string::size_type offset = line.find(',');
                while(offset != std::string::npos) {
                    commaPositions.push_back(offset);
                    offset = line.find(',', offset + 1);
                }

                if(commaPositions.size() >= 2) {
                    abr::porting::string url = abr::porting::string(line.substr(0, commaPositions[0]).c_str());
                    abr::porting::string pool = abr::porting::string(line.substr(commaPositions[0] + 1, commaPositions[1] - commaPositions[0] - 1).c_str());
                    abr::porting::string type;
                    if(commaPositions.size() > 2) {
                        type = abr::porting::string(line.substr(commaPositions[1] + 1, commaPositions[2] - commaPositions[1] - 1).c_str());
                    } else {
                        type = abr::porting::string(line.substr(commaPositions[1] + 1).c_str());
                    }
                    abr::porting::string offset = "0";
                    abr::porting::string length = "0";
                    if(commaPositions.size() > 3) {
                        offset = abr::porting::string(line.substr(commaPositions[2] + 1, commaPositions[3] - commaPositions[2] - 1).c_str());
                        if(commaPositions.size() > 4) {
                            length = abr::porting::string(line.substr(commaPositions[3] + 1, commaPositions[4] - commaPositions[3] - 1).c_str());
                        } else {
                            length = abr::porting::string(line.substr(commaPositions[3] + 1).c_str());
                        }
                    }
                    abr::porting::trim(url);
                    abr::porting::trim(pool);
                    abr::porting::trim(type);
                    abr::porting::trim(offset);
                    abr::porting::trim(length);

                    actions a;
                    a.url = url;
                    int poolVal = abr::porting::lexical_cast<int, abr::porting::string>(pool);
                    results.resize(poolVal+1);
                    a.type = static_cast<OBJECT_TYPE>(abr::porting::lexical_cast<int, abr::porting::string>(type.c_str()));
                    a.offset = abr::porting::lexical_cast<int, abr::porting::string>(offset);
                    a.length = abr::porting::lexical_cast<long, abr::porting::string>(length);
                    results[poolVal].push_back(a);
                } else {
                    // error not enough ','
                    LOG_ERROR("Need more commas, line " + abr::porting::lexical_cast<abr::porting::string>(lineNo));
                }
            }
        }
    }
    return results;
}

void doCommandProcessing(const abr::porting::string& filename, size_t poolSize) {
    LOG_MILESTONE("Using command file: " + filename);
    abr::porting::vector<abr::porting::list<actions> > actionList = parseCommands(filename);
    Session session;
    if(actionList.size() <= 3) {
        LOG_MILESTONE("Creating Pools (size: " + abr::porting::lexical_cast<abr::porting::string>(poolSize) + ") for downloads");
        for(size_t i = 0; i < actionList.size(); ++i) {
            session.createHttpHandle(poolSize, static_cast<MemoryPoolType>(i));
        }

        abr::porting::vector<bool> activeDownload(actionList.size(), false);
        size_t actionListTotalSize = 0;
        for(size_t i = 0; i < actionList.size(); ++i) {
            actionListTotalSize += actionList[i].size();
        }
        size_t pendingDownloads = 0;
        while(actionListTotalSize > 0 || pendingDownloads > 0) {
            
            size_t activeActionsSize = 0;
            for(size_t i = 0; i < actionList.size(); ++i) {
                if(!activeDownload[i] && !actionList[i].empty()) {
                    actions a = actionList[i].front();
                    actionList[i].pop_front();
                    session.beginDownload(a.url, a.type != 0, static_cast<MemoryPoolType>(i), a.offset, a.length);
                    activeDownload[i] = true;
                }
                if(activeDownload[i]) {
                    ++activeActionsSize;
                }
            }

            {
                abr::porting::mutex::scoped_lock lock(g_downloadCompleteMutex);
                pendingDownloads = 0;
                int moreWork = 0;
                for(size_t i = 0; i < actionList.size(); ++i) {
                    if(activeDownload[i]) {
                        if(session.queryDownloadComplete(static_cast<MemoryPoolType>(i))) {
                            activeDownload[i] = false;
                        } else {
                            ++pendingDownloads;
                        }
                        if(!actionList[i].empty()) {
                            ++moreWork;
                        }
                    }
                }
                if(pendingDownloads == activeActionsSize || (moreWork == 0 && pendingDownloads > 0)) {
                    g_downloadCompleteCondition.wait(lock);
                }
            }

            actionListTotalSize = 0;
            for(size_t i = 0; i < actionList.size(); ++i) {
                actionListTotalSize += actionList[i].size();
            }
        }

        for(size_t i = 0; i < actionList.size(); ++i) {
            session.freeDownloads(static_cast<MemoryPoolType>(i));
            session.destroyHttpHandle(static_cast<MemoryPoolType>(i));
        }
    } else {
        LOG_ERROR("No more than 3 pools supported");
    }
}

void doSelfTests(size_t poolSize) {
    Session session;

    LOG_MILESTONE("Creating a pool");
    session.createHttpHandle(poolSize, VideoMemoryPool);
    LOG_MILESTONE("Destroying a pool");
    session.destroyHttpHandle(VideoMemoryPool);

    abr::porting::string url1 = "http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/2000/000000A0.ts";
    abr::porting::string url2 = "http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/2000/000000A1.ts";
    abr::porting::string url3 = "http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/2000/000000A2.ts";
    abr::porting::string url4 = "http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/2000.m3u8";

    LOG_MILESTONE("Creating Pools for downloads");
    session.createHttpHandle(poolSize, VideoMemoryPool);
    session.createHttpHandle(poolSize, AudioMemoryPool);
    session.createHttpHandle(poolSize, SubtitleMemoryPool);
    
    LOG_MILESTONE("Download to intermediate buffer");
    session.beginDownload(url4, true, VideoMemoryPool);
    session.waitForDownloadComplete(60 * 1000, VideoMemoryPool);

    LOG_MILESTONE("Starting 3 parallel downloads");
    session.beginDownload(url1, false, VideoMemoryPool);
    session.beginDownload(url2, false, AudioMemoryPool);
    session.beginDownload(url3, false, SubtitleMemoryPool);
    
    LOG_MILESTONE("Waiting for downloads to complete");
    session.waitForDownloadComplete(60 * 1000, VideoMemoryPool);
    
    LOG_MILESTONE("Starting another download");
    session.beginDownload(url2, false, VideoMemoryPool);
    LOG_MILESTONE("Waiting for download to complete");
    session.waitForDownloadComplete(60 * 1000, VideoMemoryPool);
    
    LOG_MILESTONE("Freeing first download");
    session.freeFirstDownload(VideoMemoryPool);
    
    LOG_MILESTONE("Starting another download");
    session.beginDownload(url3, false, VideoMemoryPool);


    LOG_MILESTONE("Waiting for download to complete");
    session.waitForDownloadComplete(60 * 1000, VideoMemoryPool);
    
    LOG_MILESTONE("Starting another download");
    session.beginDownload(url1, false, VideoMemoryPool);
    LOG_MILESTONE("Waiting for download to complete");
    session.waitForDownloadComplete(60 * 1000, VideoMemoryPool);
    
    LOG_MILESTONE("Starting another download (cancel after data)");
    session.handles[0].cancelNextDownloadAfterSomeData = true;
    session.beginDownload(url2, false, VideoMemoryPool);
    LOG_MILESTONE("Waiting for download to complete");
    session.waitForDownloadComplete(60 * 1000, VideoMemoryPool);
    
    LOG_MILESTONE("Starting another download (cancel after headers)");
    session.handles[0].cancelNextDownloadAfterHeaders = true;
    session.beginDownload(url3, false, VideoMemoryPool);
    LOG_MILESTONE("Waiting for download to complete");
    session.waitForDownloadComplete(60 * 1000, VideoMemoryPool);

    LOG_MILESTONE("Starting another download (cancel immediately)");
    session.handles[0].cancelNextDownloadAfterHeaders = true;
    session.handles[0].cancelNextDownloadAfterSomeData = true;
    session.beginDownload(url3, false, VideoMemoryPool);

    ::AbrAsyncCancelHttpRequest(session.handles[0].httpHandle);

    LOG_MILESTONE("Waiting for download to complete");
    session.waitForDownloadComplete(60 * 1000, VideoMemoryPool);

    session.waitForDownloadComplete(60 * 1000, SubtitleMemoryPool);
    session.waitForDownloadComplete(60 * 1000, AudioMemoryPool);

    LOG_MILESTONE("Freeing all downloads");
    session.freeDownloads(SubtitleMemoryPool);
    session.freeDownloads(AudioMemoryPool);
    session.freeDownloads(VideoMemoryPool);
    
    LOG_MILESTONE("Destroying handles");
    session.destroyHttpHandle(SubtitleMemoryPool);
    session.destroyHttpHandle(AudioMemoryPool);
    session.destroyHttpHandle(VideoMemoryPool);
}

int main(int argc, const char *argv[]) {
    static const size_t defaultPoolSize = 4 * 1024 * 1024;
    ::AbrSetLogger(stdOutLogger);

    if(argc > 1) {
        abr::porting::string commandFile(argv[1]);
        size_t poolSize = defaultPoolSize;
        if(argc > 2) {
            abr::porting::string poolSizeStr(argv[2]);
            abr::porting::trim(poolSizeStr);
            poolSize = abr::porting::lexical_cast<long>(poolSizeStr);
        }
        doCommandProcessing(commandFile, poolSize);
    } else {
        LOG_MILESTONE("Using Circular Buffer");
        TestEnableHttpAsyncControl(ABR_TEST_HTTP_USE_CIRCULAR_MEMORY | ABR_TEST_HTTP_FREE_ALWAYS_SYNC);
        doSelfTests(defaultPoolSize);
        LOG_MILESTONE("Using Async frees");
        TestEnableHttpAsyncControl(ABR_TEST_HTTP_USE_CIRCULAR_MEMORY | ABR_TEST_HTTP_FREE_ALWAYS_ASYNC);
        doSelfTests(defaultPoolSize);
        LOG_MILESTONE("Using Malloc Buffer");
        TestEnableHttpAsyncControl(ABR_TEST_HTTP_USE_MALLOC_MEMORY | ABR_TEST_HTTP_FREE_ALWAYS_SYNC);
        doSelfTests(defaultPoolSize);
        LOG_MILESTONE("Using Async frees");
        TestEnableHttpAsyncControl(ABR_TEST_HTTP_USE_MALLOC_MEMORY | ABR_TEST_HTTP_FREE_ALWAYS_ASYNC);
        doSelfTests(defaultPoolSize);
    }
    LOG_MILESTONE("Exiting");
    return 0;
}
