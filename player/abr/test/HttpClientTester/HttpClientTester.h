/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "HttpAsyncContentDownload.h"
#include "PortableObjects.h"

#ifndef HTTP_CLIENT_TESTER
#define HTTP_CLIENT_TESTER

struct Session;

struct ReceivedPieces {
    OBJECT_TYPE objectType;
    abr::porting::list<ABR_HTTP_TRANSFER_PIECE> pieces;
};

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

    const bool isCircular() const;
    
    HandleDetails();

    ~HandleDetails();

    void create(const unsigned long maximumMemoryPoolSize);

    void destroy();

    ABR_ASYNC_ACTION_RESULT beginDownload(const abr::porting::string& url, bool usePlaylistBuffer, abr_uint64_t offset = 0, abr_uint64_t length = 0);

    size_t responseReceived(const int statusCode);

    void dataReceived(ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status);

    void transferComplete(const ABR_ASYNC_RESULT reason);

    void dataFreed(const OBJECT_TYPE type, const size_t sizeFreed);
    
    bool isDownloadComplete();

    bool waitForDownloadComplete(unsigned long timeoutMs);

    void freeFirstDownload();

    void freePartialDownload();

    void freeAll();
};

#endif // HTTP_CLIENT_TESTER
