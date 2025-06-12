extern "C" {
#include "systemutil_tbx.h"
#include "systemutil_tbx_algo.h"
#include "systemutil_hash_md5.h"
}
#include "abr_wrapper_cache_manager.hpp"
#include "avcu_common.h"
#include "safe_lib.h"

#define _4K (1 << 12)
#define ALIGNMENT_MASK(alignment) (alignment - 1)
#define ALIGN_DOWN_4K(val) (val & ~ALIGNMENT_MASK(_4K))
/**< wrapper for AVCU_MEM_Free due to difference in return signature expected by context create function. */
SYSTEM_STATUS AVCU_CM_Free( void *ptr)
{
    AVCU_MEM_free(ptr);
    return SYSTEMUTIL_STATUS_OK;
}

namespace AbrWrapper {

#define DATA_LENGTH_FROM_INDEX(index)   strtol(index.substr(OFFSET_FIELD_SIZE, LENGTH_FIELD_SIZE).c_str(), NULL, 16)
#define DATA_OFFSET_FROM_INDEX(index)   strtoll(index.substr(0, OFFSET_FIELD_SIZE).c_str(), NULL, 16)

#define CACHE_READ_INTERIM_BUFFER_SIZE (32768)
#define CACHE_INDEX_SEARCH_RANGE (25)

    // Predicate for removing cancelled cache entries from the list
    bool entryIsCancelled (const CacheManager::CACHE_ENTRY& entry) { return (entry.status == CacheManager::WRITE_CANCELLED); };

    CacheManager::CacheManager(porting::string cacheFolder,
            CircularBuffer * buffer,
            WorkerController * workerController,
            ABR_STREAM_TYPE type,
            CacheFileSystemAccessor* fsAccessor,
            bool isDownload)
        : m_cacheFolderName(cacheFolder)
        , m_pBuffer(buffer)
        , m_workerController(workerController)
        , m_throttler(NULL)
        , m_cbNotification(NULL)
        , m_cbHeader(NULL)
        , m_cbWrite(NULL)
        , m_indexFile(NULL)
        , m_dataFile(NULL)
        , m_dataFileOffset(0)
        , m_fsAccessor(fsAccessor)
        , m_currentCacheIndexRead(NULL)
        , m_cbUserData(NULL)
        , m_notificationCallback(NULL)
        , m_headerCallback(NULL)
        , m_writeCallback(NULL)
        , m_interimBufferSize(0)
        , m_interimBuffer(NULL)
        , m_cacheMode(CACHE_WRITE)
        , m_indexBuffer(NULL)
        , m_indexReadPtr(NULL)
        , m_indexReadLimit(NULL)
        , m_diskError(0u)
        , m_currentCacheReadRemainingLength(0U)
        , m_isDownload(isDownload)
        , m_xferId(0U)
    {
        DIAG_DECLARE_FUNCTION("CacheManager");

        porting::string streamType;

        porting::string indexFileName;
        porting::string dataFileName;

        // Form up the filenames based on the stream type we're operating on.
        switch(type)
        {
            case ABR_STREAM_VIDEO :
                streamType = "Video";
                break;
            case ABR_STREAM_AUDIO :
                streamType = "Audio";
                break;
            case ABR_STREAM_SUBTITLE :
                streamType = "Subs";
                break;
            default :
                streamType = "???";
                DIAG_LOG_WARN(gAvcuSegmentId, ("Unknown stream type %d will result in incorrect cache operation", type));
                break;
        }

        indexFileName = m_cacheFolderName;
        indexFileName.append(m_fsAccessor->get_separator());
        indexFileName.append(streamType);
        indexFileName.append("Idx.txt");

        dataFileName = m_cacheFolderName;
        dataFileName.append(m_fsAccessor->get_separator());
        dataFileName.append(streamType);
        dataFileName.append("Dat.STR");

        m_throttler = ThrottlerFactory::createThrottlerInstance(buffer->size(), type);
        if (!m_throttler) {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to create disk throttler instance"));
        }

        int open_file_error;
        m_indexFile = m_fsAccessor->open(indexFileName, &open_file_error);
        if (m_indexFile)
        {
            m_dataFile = m_fsAccessor->open(dataFileName, &open_file_error);
        }

        if (open_file_error)
        {
            /* exit constructor, allow HTTP Manager to raise disk failure notofication */
            m_diskError = -open_file_error;
            return;
        }

        if (EOK != memset_s(&m_mpdFile, sizeof(m_mpdFile), 0, sizeof(m_mpdFile))) {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to initialise MPD file handle"));
        }
        if (EOK != memset_s(&m_systemUtilCtx, sizeof(m_systemUtilCtx), 0, sizeof(m_systemUtilCtx))) {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to initialise SYSTEMUITL_CTX memory"));
        }

        if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_CTX_ContextCreate(&m_systemUtilCtx, AVCU_MEM_malloc, AVCU_CM_Free, NULL, NULL)))
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("SYSTEMUTIL_CTX_ContextCreate failed"));
        }
        else
        {
            if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HASH_MD5_Init()))
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("SYSTEMUTIL_HASH_MD5_Init failed"));
            }
            if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_TBX_ALGO_Init()))
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("SYSTEMUTIL_TBX_ALGO_Init failed"));
            }
        }

        // Set the interim buffer to be a quarter of the circular buffer, aligned to the file
        // system alignment constraints
        uint32_t alignment = m_fsAccessor->getAlignmentInBytes();
        m_interimBufferSize = CACHE_READ_INTERIM_BUFFER_SIZE;
        m_interimBufferSize -= (m_interimBufferSize % alignment);

        m_interimBuffer = reinterpret_cast<char*>(AVCU_MEM_mallocAligned(m_interimBufferSize, alignment));
        if (!m_interimBuffer) {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to create buffer for cache data read - will be unable to read from cache"));
        }

        m_indexBuffer = reinterpret_cast<char*>(AVCU_MEM_malloc(INDEX_READ_BUFFER_SIZE));
        if (!m_indexBuffer) {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to create buffer for cache index read - will be unable to read from cache"));
        } else {
            m_indexReadPtr = m_indexBuffer;
        }

        validateCache();
    }

    CacheManager::~CacheManager()
    {
        // Flush any completed cache entries to disk before we
        // close the file handles.
        FlushToDisk(true);

        if (m_indexFile)
        {
            m_fsAccessor->close(m_indexFile);
        }
        if (m_dataFile)
        {
            m_fsAccessor->close(m_dataFile);
        }

        (void)SYSTEMUTIL_TBX_ALGO_Term();
        (void)SYSTEMUTIL_HASH_MD5_Term();
        (void)SYSTEMUTIL_CTX_ContextDestroy(m_systemUtilCtx);

        if (m_currentCacheIndexRead != NULL) {
            delete m_currentCacheIndexRead;
            m_currentCacheIndexRead = NULL;
        }
        if (m_throttler != NULL) {
            delete m_throttler;
            m_throttler = NULL;
        }
        if (m_interimBuffer != NULL) {
            AVCU_MEM_free(m_interimBuffer);
        }
        if (m_indexBuffer != NULL) {
            AVCU_MEM_free(m_indexBuffer);
        }
    }

    CacheManager::MD5Hash::MD5Hash(const porting::string & str, SYSTEMUTIL_CTX_Context systemUtilCtx) {
        SYSTEMUTIL_HASH_MD5_Context_t md5Context;
        DIAG_DECLARE_FUNCTION("MD5Hash::MD5Hash");
        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HASH_MD5_CreateContext(&md5Context, systemUtilCtx)))
        {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to create MD5 hashing context"));
        }
        else
        {
            if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HASH_MD5_Update(md5Context, (uint8_t *)str.c_str(), (uint32_t)str.size())))
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to update MD5 hash"));
            }
            else
            {
                if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HASH_MD5_Final(md5Context, m_digest)))
                {
                    DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to finalise MD5 hash"));
                }
            }
            (void)SYSTEMUTIL_HASH_MD5_DestroyContext(&md5Context, systemUtilCtx);
        }
    }

    CacheManager::CacheIndexEntry::CacheIndexEntry(uint64_t offset, uint32_t length, uint64_t rangeOffset, MD5Hash &md5)
    {
        push_back(&offset, sizeof(offset));
        push_back(&length, sizeof(length));
        push_back(&rangeOffset, sizeof(rangeOffset));
        push_back(md5.digest(), SYSTEMUTIL_HASH_MD5_DIGEST_SIZE);
    }

    CacheManager::CacheIndexEntry::CacheIndexEntry(uint8_t *entry)
    {
        push_back(entry, CACHE_INDEX_ENTRY_LENGTH);
        pop_back(&property.crc, sizeof(property.crc));
        pop_back(property.digest, SYSTEMUTIL_HASH_MD5_DIGEST_SIZE);
        pop_back(&property.rangeOffset, sizeof(property.rangeOffset));
        pop_back(&property.length, sizeof(property.length));
        pop_back(&property.offset, sizeof(property.offset));
        // restore contents of vector omitting CRC field in order
        // to prime m_contents for CRC re-calculation in ::validateCache()
        push_back(entry, CACHE_INDEX_ENTRY_LENGTH - sizeof(property.crc));
    }

    void CacheManager::CacheIndexEntry::appendCRC(uint32_t crc)
    {
        push_back(&crc, sizeof(crc));
    }

    void CacheManager::CacheIndexEntry::push_back(void *val, size_t sz)
    {
        m_contents.insert(m_contents.end(), static_cast<uint8_t *>(val), static_cast<uint8_t *>(val) + sz);
    }

    void CacheManager::CacheIndexEntry::pop_back(void *pbyte, size_t sz)
    {
        memcpy_s(pbyte, sz, m_contents.data() + m_contents.size() - sz, sz);
        m_contents.erase(m_contents.end() - sz, m_contents.end());
    }

    bool CacheManager::CacheIndexEntry::matching_url_md5(MD5Hash &md5)
    {
        int diff;
        (void)memcmp_s(property.digest, SYSTEMUTIL_HASH_MD5_DIGEST_SIZE, md5.digest(), SYSTEMUTIL_HASH_MD5_DIGEST_SIZE, &diff);
        return diff == 0;
    }

    bool CacheManager::isMPDFile(const porting::string & url)
    {
        bool isMPD = false;
        if ((url.rfind(".mpd") != porting::string::npos) ||
                (url.rfind(".MPD") != porting::string::npos)) {
            isMPD = true;
        }
        return isMPD;
    }

    void CacheManager::getMPDFileNameOnDisk(porting::string & url)
    {
        size_t queryStrings = url.find("?");
        if (queryStrings != porting::string::npos) {
            url.erase(queryStrings, url.size() - queryStrings);
        }
        size_t lastSlash = url.rfind("/");
        porting::string mpdFileName = m_cacheFolderName;
        mpdFileName.append(m_fsAccessor->get_separator());
        if (lastSlash == porting::string::npos) {
            mpdFileName.append(url);
        } else {
            mpdFileName.append(url.substr(lastSlash + 1, url.size() - lastSlash));
        }
        url.assign(mpdFileName);
    }

    void CacheManager::StartCacheWrite(const porting::string & url, uint64_t rangeOffset)
    {
        CACHE_ENTRY newEntry;

        // Stash the URL that we're starting download of.
        newEntry.url = url;
        newEntry.rangeOffset = rangeOffset;

        m_cacheEntries.push_back(newEntry);

        // For an MPD file we will create the file here
        // We will strip off everything but the filename.
        if (isMPDFile(m_cacheEntries.back().url)) {
            int open_file_error;
            getMPDFileNameOnDisk(m_cacheEntries.back().url);
            m_mpdFile = m_fsAccessor->open(m_cacheEntries.back().url, &open_file_error);
            m_cacheEntries.back().isMPD = true;
            m_diskError = -open_file_error;
        }
    }

    uint32_t CacheManager::AddCacheEntry(const CircularBuffer::Allocation& allocation)
    {
        DIAG_DECLARE_FUNCTION("AddCacheEntry");
        m_diskError = 0u;
        // If the current cache entry is an MPD file then we will
        // flush this data directly to disk since it is not stored in the
        // circular buffer.
        if (m_cacheEntries.back().isMPD) {
            int32_t written = m_fsAccessor->write(m_mpdFile, allocation.m_data, allocation.m_data_size);
            if (written != static_cast<int32_t>(allocation.m_data_size)) {
                if (0 > written)
                {
                    /* 'written' contains -ve FS write error */
                    m_diskError = -written;
                    DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to write data for MPD file - error(%d)", m_diskError));
                }
                else
                {
                    DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to complete data write for MPD file"));
                }
            }
        } else {
            // Add this entry to our vector of things that are currently
            // in the circular buffer awaiting flushing to disk.
            m_cacheEntries.back().allocations.push_back(allocation);
            m_pBuffer->add_reference(allocation.m_data, allocation.m_data_size);
        }
        return m_diskError;
    }

    void CacheManager::EndCacheWrite(WRITE_STATUS writeStatus)
    {
        if (!m_cacheEntries.empty())
        {
            // If we've finished caching the MPD file we will close it now.
            if (m_cacheEntries.back().isMPD) {
                m_fsAccessor->close(m_mpdFile);
                m_mpdFile = NULL;
                m_cacheEntries.pop_back();
            } else {
                // Update the status of the entry if it has completed.
                m_cacheEntries.back().status = writeStatus;
            }
            removeCancelledEntries();
        }
    }

    uint32_t CacheManager::writeIndexEntriesToDisk(uint8_t *start_address, uint32_t size)
    {
        uint8_t *end_address = start_address + size;
        uint64_t offset = m_dataFileOffset;
        bool stop_processing = false;
        m_diskError = 0u;

        DIAG_DECLARE_FUNCTION("writeIndexEntriesToDisk");


        while (!m_cacheEntries.empty() && !stop_processing)
        {
            if (!m_cacheEntries.front().cacheWritePointCalculated)
            {
                // Calculate location of the entry on the disk (offset in the output file).
                m_cacheEntries.front().cacheWritePoint = offset;
                m_cacheEntries.front().cacheWritePointCalculated = true;
            }

            // Discard allocations that have been fully written to the disk.
            while (!m_cacheEntries.front().allocations.empty() && !stop_processing)
            {
                uint8_t *allocation_end_address = m_cacheEntries.front().allocations.front().m_data + m_cacheEntries.front().allocations.front().m_data_size;

                if ((end_address < allocation_end_address))
                {
                    // Just part of the allocation has been written to disk. Do not remove it from the list.
                    // Remaining data will be written next time flush is called.
                    m_cacheEntries.front().currentAllocationReadOffset = end_address - m_cacheEntries.front().allocations.front().m_data;

                    DIAG_LOG_INFO(gAvcuSegmentId, ("Set offset to %d (end addr %p m_data %p)", m_cacheEntries.front().currentAllocationReadOffset , end_address , m_cacheEntries.front().allocations.front().m_data));
                    stop_processing = true;

                    break;
                }

                // Allocation has been fully written to the disk. Remember number of bytes written and remove it from the list.
                m_pBuffer->release_content(m_cacheEntries.front().allocations.front().m_data,
                        m_cacheEntries.front().allocations.front().m_data_size);

                m_cacheEntries.front().cacheWriteLength += m_cacheEntries.front().allocations.front().m_data_size;
                m_cacheEntries.front().allocations.pop_front();
                m_cacheEntries.front().currentAllocationReadOffset = 0u;

                if ((end_address == allocation_end_address))
                {
                    // All data has been written exit the loop.
                    stop_processing = true;
                }
            }

            // Write index entry to the disk if all allocations have been written to the disk.
            if (m_cacheEntries.front().allocations.empty())
            {
                // Incomplete entries will not have an index entry written for them.
                if (m_cacheEntries.front().status == WRITE_COMPLETE)
                {
                    int32_t written;
                    // Get rid of the entry - the fragment has been fully downloaded and all allocations has been wrritten to the disk.
                    CacheManager::CacheIndexEntry  indexEntry = createCacheIndexEntry();

                    written = m_fsAccessor->write(m_indexFile, (unsigned char *)indexEntry.data(), indexEntry.data_size());
                    if (static_cast<int32_t>(indexEntry.data_size()) != written) {
                        if (0 > written)
                        {
                            /* write() has failed, 'written' contains -ve file system error status */
                            m_diskError = -written;
                            DIAG_LOG_ERROR(gAvcuSegmentId, ("Disk write failure - error(%d)", m_diskError));
                            stop_processing = true;
                        }
                        else
                        {
                            DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to write cache index entry to disk"));
                        }
                    }

                    offset += m_cacheEntries.front().cacheWriteLength;

                    m_dataFileOffset = offset;

                    m_cacheEntries.pop_front();
                }
                else
                {
                    // Need to break out of the loop...
                    stop_processing = true;
                }
            }
        }
        return m_diskError;
    }

    CircularBuffer::Allocation& CacheManager::getBackAllocation()
    {
        porting::list<CACHE_ENTRY>::reverse_iterator rit;

        for (rit = m_cacheEntries.rbegin(); rit != m_cacheEntries.rend(); ++rit)
        {
            if (!rit->allocations.empty())
            {
                break;
            }
        }

        return rit->allocations.back();
    }

    bool CacheManager::checkBufferWrapUp()
    {
        if (!m_cacheEntries.front().allocations.empty())
        {
            CircularBuffer::Allocation &last_allocation = getBackAllocation();

            return (m_cacheEntries.front().allocations.front().m_data > last_allocation.m_data);
        }

        return false;
    }

    uint32_t CacheManager::FlushToDisk(bool allow_unaligned_writes)
    {
        m_throttler->delayFlushToDiskIfRequired();
        uint32_t ret = FlushToDiskNonThrottled(allow_unaligned_writes);
        m_throttler->signalFlushToDiskCompleted();
        return ret;
    }

    uint32_t CacheManager::FlushToDiskNonThrottled(bool allow_unaligned_writes)
    {
        uint8_t *start_address = NULL;
        uint32_t size = 0u;
        m_diskError = 0u;

        DIAG_DECLARE_FUNCTION("FlushToDisk");

        Utils::Lock::ScopedLock lock(m_lock);

        if (m_cacheMode != CACHE_WRITE)
        {
            // If we're going to write to the disk and we've previously been reading from
            // it (in the case of restarting a download) we'd better ensure that we're writing
            // to the end of the files.
            m_diskError = -m_fsAccessor->seek(m_dataFile, 0, CacheFileSystemAccessor::WRITE_ORIGIN_END);
            if (!m_diskError)
            {
                m_diskError = -m_fsAccessor->seek(m_indexFile, 0, CacheFileSystemAccessor::WRITE_ORIGIN_END);
            }
        }

        if (!m_diskError)
        {
            m_cacheMode = CACHE_WRITE;
            if (!m_cacheEntries.empty())
            {
                if (!m_cacheEntries.front().allocations.empty())
                {
                    if (checkBufferWrapUp())
                    {
                        bool wrapUpFound = false;

                        // Cache wrap up detected. Buffer is filled in following way:
                        //     [ X X _ _ _ _ X X X X ]
                        //
                        // Write data from the end of the buffer. After writing the buffer will look as follow:
                        //     [ X X _ _ _ _ _ _ _ _ ]
                        //
                        start_address = m_cacheEntries.front().allocations.front().m_data + m_cacheEntries.front().currentAllocationReadOffset;

                        // Calculate number of bytes to write
                        for (porting::list<CACHE_ENTRY>::iterator it = m_cacheEntries.begin(); ((it != m_cacheEntries.end()) && !wrapUpFound) ; ++it)
                        {
                            for (porting::list<CircularBuffer::Allocation>::iterator allocationsIt = it->allocations.begin(); allocationsIt != it->allocations.end(); allocationsIt++)
                            {
                                if (start_address >= allocationsIt->m_data + allocationsIt->m_data_size)
                                {
                                    wrapUpFound = true;
                                    break;
                                }

                                size = (allocationsIt->m_data + allocationsIt->m_data_size) - start_address;
                            }
                        }

                        DIAG_LOG_INFO(gAvcuSegmentId, ("start address %p (front.m_data %p offset %d) size %d ",
                                    start_address, m_cacheEntries.front().allocations.front().m_data , m_cacheEntries.front().currentAllocationReadOffset,
                                    size));

                        if ((start_address != NULL) && (size > 0u))
                        {
                            DIAG_LOG_INFO(gAvcuSegmentId, ("Writing %u bytes @ disk file offset %llu from circular buffer (address: %p) to disk file m_dataFile %p", ALIGN_DOWN_4K(size), m_fsAccessor->tell(m_dataFile), start_address, m_dataFile));

                            // The size is expected to be an integer multiple of the alignemnt constraint, so we expect
                            // this size to be written.
                            int32_t written = m_fsAccessor->write(m_dataFile, start_address, size);
                            if (0 > written)
                            {
                                /* write() has failed, 'written' contains -ve file system error status */
                                m_diskError = -written;
                                DIAG_LOG_ERROR(gAvcuSegmentId, ("Disk write failure - error(%d)", m_diskError));
                            }
                            else
                            {
                                m_diskError = writeIndexEntriesToDisk(start_address, size);
                            }
                        }
                    }
                }
            }
        }

        // Simple case. Write from start to end ensuring 4k alignment. Buffer is filled in one of the following ways:
        //  a)  [ X X X X X X _ _ _ _ ]
        //  b)  [ _ _ X X X X X X _ _ ]
        //  c)  [ _ _ _ _ X X X X X X ]
        //
        if (!m_diskError && !m_cacheEntries.empty())
        {
            if (!m_cacheEntries.front().allocations.empty())
            {
                 CircularBuffer::Allocation &last_allocation = getBackAllocation();

                start_address = m_cacheEntries.front().allocations.front().m_data + m_cacheEntries.front().currentAllocationReadOffset;

                size = (last_allocation.m_data + last_allocation.m_data_size) - start_address;

                DIAG_LOG_INFO(gAvcuSegmentId, ("start address %p (front.m_data %p offset %d) size %d (end.m_data %p end.size %d) buffer size %d",
                            start_address, m_cacheEntries.front().allocations.front().m_data , m_cacheEntries.front().currentAllocationReadOffset,
                            size, last_allocation.m_data , last_allocation.m_data_size, m_pBuffer->size()));

                if (size > 0u)
                {
                    DIAG_LOG_INFO(gAvcuSegmentId, ("Writing %u bytes @ disk file offset %llu from circular buffer (address: %p) to disk file m_dataFile %p", ALIGN_DOWN_4K(size), m_fsAccessor->tell(m_dataFile), start_address, m_dataFile));

                    int32_t written_size = m_fsAccessor->write(m_dataFile, start_address, size, allow_unaligned_writes);

                    if (written_size < 0 )
                    {
                        /* write() has failed, 'written_size' contains -ve file system error status */
                        m_diskError = -written_size;
                        DIAG_LOG_ERROR(gAvcuSegmentId, ("Write failed with error %d", m_diskError));
                    }
                    else if (written_size > 0)
                    {
                        m_diskError = writeIndexEntriesToDisk(start_address, written_size);
                    }
                    else
                    {
                        // No data was written (because the amount to write was less than the fsAccessor's alignment
                        // constraints)
                    }
                }
            }
            else
            {
                m_diskError = writeIndexEntriesToDisk(NULL, 0u);
            }
        }
        return m_diskError;
    }

    void CacheManager::searchIndexRange(MD5Hash &digest, uint32_t range, bool & matchFound)
    {
        while (!matchFound &&
                range &&
                readNextIndexEntry()) {
            matchFound = m_currentCacheIndexRead->matching_url_md5(digest);
            range--;
        }
    }

    bool CacheManager::CacheRead(const porting::string & url, uint64_t offset, uint64_t length)
    {
        DIAG_DECLARE_FUNCTION("CacheRead");

        bool entryFound = false;
        int open_file_error = 0;

        Utils::Lock::ScopedLock lock(m_lock);

        m_cacheMode = CACHE_READ;
        m_diskError = 0;

        // Check whether we are being asked for an MPD file or a data fragment.
        if (isMPDFile(url)) {
            porting::string mpdFileOnDisk(url);
            getMPDFileNameOnDisk(mpdFileOnDisk);
            // For MPD files, try to open the file on disk.
            // Open the file read only so that if we fail to open the file we will get
            // an error (NULL file handle) so that we know we don't have this file present
            // in the cache.
            if (NULL != (m_mpdFile = m_fsAccessor->open(mpdFileOnDisk, &open_file_error, CacheFileSystemAccessor::READ_ONLY))) {
                entryFound = true;
            }
            else
            {
                if (open_file_error)
                {
                    DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to open mpd file, path = \"%s\"", mpdFileOnDisk.c_str()));
                    m_diskError = -open_file_error;
                }
            }
        } else {

            // Check whether the url MD5 hash is present in the index file.
            //
            // Current use-case (resume download) assumes that we will be asked to read from
            // cache starting from the first fragment and progressing sequentially until the
            // last fragment in the index.
            MD5Hash digest(url, m_systemUtilCtx);

            uint32_t forwardSearchLimit, forwardSearchLeftovers, backwardSearchLimit, backwardSearchLeftovers;
            // Set up the limit for our searches
            if (!m_indexReadPtr) {
                // If the current m_indexReadPtr is NULL then the first read of an index will
                // fetch a new block from disk.
                // Do this now, so we can set our search limits accordingly.
                // Seek to the start of the file before we search in case we had previously read off the end of the
                // file and need to start searching from the start.
                int32_t seekRetVal;
                if (0 == (seekRetVal = m_fsAccessor->seek(m_indexFile, 0, CacheFileSystemAccessor::READ_ORIGIN_BEGIN)))
                {
                    searchIndexRange(digest, 1, entryFound);
                }
                else
                {
                    if (seekRetVal < 0)
                    {
                        m_diskError = -seekRetVal;
                    }
                }
            }

            if (!m_diskError) {
                forwardSearchLimit = (m_indexReadLimit - m_indexReadPtr) / CACHE_INDEX_ENTRY_LENGTH;
                forwardSearchLimit = porting::min(forwardSearchLimit, static_cast<uint32_t>(CACHE_INDEX_SEARCH_RANGE));
                forwardSearchLeftovers = CACHE_INDEX_SEARCH_RANGE - forwardSearchLimit;
                backwardSearchLimit = ((m_indexReadPtr - m_indexBuffer) / CACHE_INDEX_ENTRY_LENGTH);
                backwardSearchLimit = porting::min(backwardSearchLimit, static_cast<uint32_t>(CACHE_INDEX_SEARCH_RANGE));
                backwardSearchLeftovers = CACHE_INDEX_SEARCH_RANGE - backwardSearchLimit;

                // If m_indexReadPtr is still NULL then the index file is empty so there's no
                // point searching further.
                if (m_indexReadPtr != NULL) {
                    // First, search forward for <search range> indices, or until we reach the end of our
                    // buffer of indices.
                    if (!entryFound) {
                        searchIndexRange(digest, forwardSearchLimit, entryFound);
                    }

                    // Next, search backwards for <search rannge> indices, or until we reach the end of our
                    // buffer of indices.
                    if (!entryFound) {
                        // Nudge the read pointer back to the beginning of the search range
                        m_indexReadPtr -= forwardSearchLimit * CACHE_INDEX_ENTRY_LENGTH;
                        m_indexReadPtr -= backwardSearchLimit * CACHE_INDEX_ENTRY_LENGTH;

                        searchIndexRange(digest, backwardSearchLimit, entryFound);
                    }
                    // If we need to search into an adjacent block try and do that now.
                    if (!entryFound && forwardSearchLeftovers) {
                        // Setting m_indexReadPtr to the limit will cause readNextIndexEntry to
                        // read the next block from the file system.
                        m_indexReadPtr = m_indexReadLimit = NULL;

                        searchIndexRange(digest, forwardSearchLeftovers, entryFound);
                    }

                    if (!m_diskError && !entryFound && backwardSearchLeftovers) {
                        int32_t seekRetVal;
                        // Seek backwards to the start of the previous block (two buffers)
                        if (0 == (seekRetVal = m_fsAccessor->seek(m_indexFile, -2 * INDEX_READ_BUFFER_SIZE, CacheFileSystemAccessor::READ_ORIGIN_CUR)))
                        {
                            // next read of an index will access the file system
                            m_indexReadPtr = m_indexReadLimit = NULL;
                            // Search range is less than the number of indices in a buffer so we know
                            // the next read will not be within our search range.
                            readNextIndexEntry();

                            if (m_indexReadPtr != NULL)
                            {
                                // Now set the read pointer to the start of the seach range
                                m_indexReadPtr = m_indexReadLimit;
                                m_indexReadPtr -= (backwardSearchLeftovers * CACHE_INDEX_ENTRY_LENGTH);

                                searchIndexRange(digest, backwardSearchLeftovers, entryFound);
                            }
                        }
                        else
                        {   
                            if (seekRetVal < 0)
                            {
                                m_diskError = -seekRetVal;
                            }
                        }
                    }

                    // If we've been unable to find the index in +- <search range> we will go back to the
                    // start of the index file and search the whole thing.
                    if (!m_diskError && !entryFound) {
                        int32_t seekRetVal = m_fsAccessor->seek(m_indexFile, 0, CacheFileSystemAccessor::READ_ORIGIN_BEGIN);
                        if (seekRetVal < 0)
                        {
                            m_diskError = -seekRetVal;
                        }
                        else
                        {
                             m_indexReadPtr = m_indexReadLimit = NULL;

                            while (!entryFound && readNextIndexEntry()) {
                                entryFound = m_currentCacheIndexRead->matching_url_md5(digest);
                            }
                        }
                    }
                }
            }
        }

        // If we've found the entry we will send a message to the worker thread so that
        // it can feed the data to the HttpManager instance using the registered callbacks
        // from the context of the worker thread.
        // This needs to be dislocated from this thread context in order to avoid deadlocks
        // when calling back in to the HttpManager class with the data.
        if (m_diskError != 0) {
            uint32_t dummyHandle = 0u;
            m_notificationCallback(&dummyHandle, HTTP_API_ASYNC_EVENT_ERROR, HTTP_API_E_WRITE_ERROR, m_cbUserData);
        }
        else if (entryFound) {
            if (m_currentCacheIndexRead != NULL) {
               DIAG_LOG_INFO(gAvcuSegmentId, ("Entry found in cache for url %s segment_offset %llu segment_length %d", url.c_str(), m_currentCacheIndexRead->offset(), m_currentCacheIndexRead->length()));
            }

            if (!m_interimBuffer || !m_headerCallback || !m_notificationCallback || !m_writeCallback) {
                DIAG_LOG_WARN(gAvcuSegmentId, ("HTTP callbacks not registered or no read buffer - unable to deliver %s from cache", url.c_str()));
                entryFound = false;
            } else {
                // Adjust the index read entry to account for the requested range and offset (if any)
                // If we have an offset, adjust the index entry offset by that amount - single file
                // assets will have an offset stored with each index entry while fragmented assets will
                // have an offset of 0 for each index entry.
                if (offset) {
                    m_currentCacheIndexRead->addToFileOffset(offset - m_currentCacheIndexRead->rangeOffset());
                }
                if (length) {
                    m_currentCacheIndexRead->setLength(static_cast<uint32_t>(length));
                }

                // Set up a new transfer Id for this transfer
                m_xferId++;
                // Ensure that we start from the start of the requested data in the case that a previous
                // transfer was cancelled in order to start this one.
                m_currentCacheReadRemainingLength = 0;
                if(!SYSTEM_STATUS_IS_OK(m_workerController->handle_cache_read(this, m_xferId)))
                {
                    DIAG_LOG_WARN(gAvcuSegmentId, ("Failed to dislocate read to worker context - unable to deliver %s from cache", url.c_str()));
                    entryFound = false;
                }
            }
        } else {
            if (m_currentCacheIndexRead != NULL) {
                delete m_currentCacheIndexRead;
                m_currentCacheIndexRead = NULL;
            }
            DIAG_LOG_INFO(gAvcuSegmentId, ("Entry not found in cache for url %s", url.c_str()));
        }

        return entryFound;
    }

    void CacheManager::RegisterHttpCallbacks(CACHE_MGR_HTTP_CALLBACKS * callbacks)
    {
        m_cbUserData = callbacks->userData;
        m_notificationCallback = callbacks->notificationCallback;
        m_headerCallback = callbacks->headerCallback;
        m_writeCallback = callbacks->writeCallback;
    }

    bool CacheManager::readNextIndexEntry()
    {
        unsigned char * readData = reinterpret_cast<unsigned char *>(m_indexBuffer);
        bool indexEntryAvailable = false;

        DIAG_DECLARE_FUNCTION("readNextIndexEntry");

        m_diskError = 0u;

        // If we've not got data in our index buffer we will fill it with data from
        // the index file.
        if (m_indexReadPtr >= m_indexReadLimit) {
            // Ask for as many bytes as we can fit and the file system accessor will tell
            // us how many bytes we actually got.
            int32_t bytesRead = m_fsAccessor->read(m_indexFile,
                        &readData,
                        INDEX_READ_BUFFER_SIZE,
                        INDEX_READ_BUFFER_SIZE);
            // If we got no data we can't read anything.
            if (bytesRead <= 0) {
                m_indexReadPtr = m_indexReadLimit = NULL;
                if ((m_isDownload == false) && (bytesRead < 0))
                {
                    m_diskError = -bytesRead;
                }
            } else {
                // If we didn't get a full buffer then set the upper limit so we know when
                // we've run though our local index entries
                m_indexReadLimit = m_indexBuffer + bytesRead;
                // Reset the index read pointer
                m_indexReadPtr = m_indexBuffer;
            }
        }

        if (m_indexReadPtr)  {
            if (m_currentCacheIndexRead != NULL) {
                delete m_currentCacheIndexRead;
                m_currentCacheIndexRead = NULL;
            }
            // +1 for null terminator
            m_currentCacheIndexRead = new CacheIndexEntry(reinterpret_cast<uint8_t *>(m_indexReadPtr));
            if (m_currentCacheIndexRead) {
                m_indexReadPtr += CACHE_INDEX_ENTRY_LENGTH;
                indexEntryAvailable = true;
            }
        }

        return indexEntryAvailable;
    }

    bool CacheManager::supplyDataFromFile(CacheFileSystemAccessor::ACCESSOR_HANDLE file, uint32_t & dataLength, bool isDataFragment)
    {
        DIAG_DECLARE_FUNCTION("supplyDataFromFile");

        bool readSuccess = true;
        m_diskError = 0u;

        // Read as much data as will fill our interim buffer or the circular buffer
        // (whichever is smaller).
        uint32_t requestedSize = porting::min(static_cast<uint32_t>(m_pBuffer->available_capacity()), m_interimBufferSize);
        // For MPD file transfers the data doesn't go into the circular buffer so we're limited
        // only to the interim buffer size
        if (!isDataFragment) {
            requestedSize = m_interimBufferSize;
        } else {
            // If there's no space in the circular buffer we will stop trying to read and will post a message
            // back to the worker thread to retry a bit later
            if (!requestedSize) {

                DIAG_LOG_INFO(gAvcuSegmentId, ("No space remaining in buffer - rescheduling read to wait for space"));
                readSuccess = false;
            }
        }

        if (readSuccess) {
            // Ensure that we're not trying to read more data than is left.
            requestedSize = porting::min(requestedSize, dataLength);
            unsigned char * readData = reinterpret_cast<unsigned char *>(m_interimBuffer);
            int32_t readSize;
            if (m_isDownload) {
                // If we're in a download connection type then we don't want to actually read the
                // data from disk, rather we just want to make a callback with some dummy data and then
                // tell the ABR client that we've completed downloading the fragment - the ABR client will discard
                // any data it receives without parsing it anyway so we can feed it whatever garbage we want
                // in this case.
                readSize = static_cast<int32_t>(requestedSize);
                memset_s(readData, readSize, 0, readSize);
            } else {
                // Check how much was actually read from the data file - may be less than we asked for
                // in the case of FS accessor having to deal with FS alignment.
                readSize = m_fsAccessor->read(file,
                        &readData,
                        requestedSize,
                        m_interimBufferSize);
            }
            if (readSize <= 0) {
                DIAG_LOG_WARN(gAvcuSegmentId, ("Failed to read %d bytes of data - unable to read from cache", requestedSize));
                readSuccess = false;
                /* read() has failed, 'readSize' contains -ve file system error status */
                m_diskError = -readSize;

                // Set the dataLength parameter to zero so that the calling function will know that there is no
                // more data that can be read
                dataLength = 0;
            } else {
                uint32_t uReadSize = static_cast<uint32_t>(readSize);
                // Send the data to the HttpManager instance.
                // This call will block until sufficient space is available in the
                // circular buffer.
                if (uReadSize != m_writeCallback(reinterpret_cast<char *>(readData), uReadSize, 1, m_cbUserData)) {
                    // Need to handle a return of 0 here as this can be a cancel, in which case we need to return a "write error"
                    // notification to the HttpManager instance so that the ABR client knows the transfer is cancelled.
                    if (uReadSize != 0) {
                        DIAG_LOG_WARN(gAvcuSegmentId, ("Failed to send %d bytes of data to HttpManager (instead sent %d - unexpected value) - unable to read from cache", readSize, uReadSize));
                    }
                    dataLength = 0;
                    readSuccess = false;
                } else {
                    // Adjust the amount of data that remains
                    if (m_isDownload) {
                        // No need to bother with more than one write callback in the download case - just enough to ensure
                        // the ABR client creates a MISSING fragment for this data.
                        dataLength = 0;
                    } else {
                        dataLength -= readSize;
                    }
                }
            }
        }
        return readSuccess;
    }

    void CacheManager::circular_buffer_space_notification()
    {
        DIAG_DECLARE_FUNCTION("circular_buffer_space_notification");

        Utils::Lock::ScopedLock lock(m_lock);

        if (m_currentCacheIndexRead)
        {
            if(!SYSTEM_STATUS_IS_OK(m_workerController->handle_cache_read(this, m_xferId)))
            {
                uint32_t dummyHandle;
                DIAG_LOG_WARN(gAvcuSegmentId, ("Failed to dislocate read of remaining data to worker context - unable to deliver content from cache"));
                m_notificationCallback(&dummyHandle, HTTP_API_ASYNC_EVENT_ERROR, HTTP_API_E_COULDNT_CONNECT, m_cbUserData);

                // Delete the current cache index read entry as we are done with this
                // now.
                delete m_currentCacheIndexRead;
                m_currentCacheIndexRead = NULL;
                m_currentCacheReadRemainingLength = 0;
            }
        }
    }

    void CacheManager::DeliverDataFromCache(uint32_t xferId)
    {
        DIAG_DECLARE_FUNCTION("DeliverDataFromCache");

        Utils::Lock::ScopedLock lock(m_lock);

        bool dataRead = false;
        uint32_t dummyHandle;

        // Check that the message to deliver is for the current transfer and not a
        // message hanging over from a previous transfer.
        if (xferId == m_xferId) {
            if (m_currentCacheIndexRead) {
                // If we've not delivered data for the current index entry yet we will
                // set up the remaining data length for the entry and will send a
                // header callback for it.
                if (!m_currentCacheReadRemainingLength) {
                    // Extract the size of the entry from the index string and create a
                    // Content-Length HTTP header field with that value - should be the
                    // only header field we really need to send to the ABR client for it
                    // to be happy.
                    porting::string header("Content-Length:");
                    m_currentCacheReadRemainingLength = m_currentCacheIndexRead->length();
                    char length[16];
                    uint32_t contentLength = m_currentCacheReadRemainingLength;

                    if (m_isDownload) {
                        // For download, cache manager is delivering partial data from cache so make sure that content length and
                        // delivered data length are in sync otherwise abr client is treating it as an error.
                        if (contentLength > porting::min(static_cast<uint32_t>(m_pBuffer->available_capacity()), m_interimBufferSize)) {
                            contentLength = porting::min(static_cast<uint32_t>(m_pBuffer->available_capacity()), m_interimBufferSize);
                        }
                    }

                    if (snprintf(length, sizeof(length), "%d", contentLength) < 0) {
                        DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to construct header callback - unable to read from cache at offset %llu and length %lu", m_currentCacheIndexRead->offset(), contentLength));
                    } else {
                        header.append(length);

                        // Send the header field to the HttpManager instance
                        m_headerCallback(header.c_str(), header.length(), 1, m_cbUserData);
                        // Send a "\r\n" string to indicate the end of the headers
                        header.assign("\r\n");
                        m_headerCallback(header.c_str(), header.length(), 1, m_cbUserData);

                        if (!m_isDownload) {
                            // Now seek to the offset position in the data file
                            int seekRetVal = m_fsAccessor->seek(m_dataFile, m_currentCacheIndexRead->offset(), CacheFileSystemAccessor::READ_ORIGIN_BEGIN);
                            if (0 != seekRetVal) {
                                DIAG_LOG_WARN(gAvcuSegmentId, ("Failed to seek to start of data - unable to read from cache at offset %llu and length %lu", m_currentCacheIndexRead->offset(), m_currentCacheIndexRead->length()));
                                m_currentCacheReadRemainingLength = 0;
                                if (seekRetVal < 0) {
                                    m_diskError = -seekRetVal;
                                }
                            }
                        }
                    }
                }

                if (m_currentCacheReadRemainingLength) {
                    // Now extract the data from the container file and send that to the
                    // HttpManager instance.
                    dataRead = supplyDataFromFile(m_dataFile, m_currentCacheReadRemainingLength);
                }

                // If we've read all data for the entry we will send a notification callback
                if (!m_currentCacheReadRemainingLength) {

                    // Send a notification callback to the HttpManager instance to
                    // indicate whether the data was read successfully or not.
                    if (dataRead) {
                        m_notificationCallback(&dummyHandle, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, HTTP_API_E_OK, m_cbUserData);
                    } else {
                        m_notificationCallback(&dummyHandle, HTTP_API_ASYNC_EVENT_ERROR, HTTP_API_E_WRITE_ERROR, m_cbUserData);
                    }

                    // Delete the current cache index read entry as we are done with this
                    // now.
                    delete m_currentCacheIndexRead;
                    m_currentCacheIndexRead = NULL;
                } else {
                    if (!dataRead) {
                        // If the circular buffer is full, wait for a notification that some
                        // space is available and then post a message back to the worker to
                        // continue reading.
                        m_pBuffer->set_availability_notifier(this);
                    } else {
                        // If there is still space in the circular buffer post a message
                        // to the worker thread to read the next buffer full of data.
                        if(!SYSTEM_STATUS_IS_OK(m_workerController->handle_cache_read(this, m_xferId)))
                        {
                            uint32_t dummyHandle;
                            DIAG_LOG_WARN(gAvcuSegmentId, ("Failed to dislocate read of remaining data to worker context - unable to deliver MPD file from cache"));
                            m_notificationCallback(&dummyHandle, HTTP_API_ASYNC_EVENT_ERROR, HTTP_API_E_COULDNT_CONNECT, m_cbUserData);
                            // Delete the current cache index read entry as we are done with this
                            // now.
                            delete m_currentCacheIndexRead;
                            m_currentCacheIndexRead = NULL;
                            m_currentCacheReadRemainingLength = 0;

                        }
                    }
                }

            } else {
                // If we're not reading a fragment that we've found in the index we use the
                // existence of a valid MPD file handle to indicate that we're reading the MPD
                // file from disk
                if (m_mpdFile != NULL) {
                    // If we've not delivered data for the mpd file yet we will
                    // set up the remaining data length for the entry and will send a
                    // header callback for it.
                    if (!m_currentCacheReadRemainingLength) {

                        // Get the size of the MPD file - we may need to allocate a buffer of this size
                        // in order to send the data to the ABR client as we don't use the circular buffer
                        // for MPD file transfers.
                        int64_t mpdSize = m_fsAccessor->get_size(m_mpdFile);

                        if (mpdSize < 0) {
                            DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to get MPD file size - unable to read from cache for MPD file"));
                        } else {
                            m_currentCacheReadRemainingLength = (uint32_t) mpdSize;

                            // Create the header callback
                            porting::string header("Content-Length:");
                            char length[16];

                            if (snprintf(length, sizeof(length), "%d", m_currentCacheReadRemainingLength ) < 0) {
                                DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to construct header callback - unable to read from cache for MPD file"));
                                m_currentCacheReadRemainingLength = 0;
                            } else {
                                header.append(length);

                                // Send the header field to the HttpManager instance
                                m_headerCallback(header.c_str(), header.length(), 1, m_cbUserData);
                                // Send a "\r\n" string to indicate the end of the headers
                                header.assign("\r\n");
                                m_headerCallback(header.c_str(), header.length(), 1, m_cbUserData);
                            }
                        }
                    }


                    if (m_currentCacheReadRemainingLength) {
                        // Now extract the data from the MPD file and send that to the
                        // HttpManager instance.
                        dataRead = supplyDataFromFile(m_mpdFile, m_currentCacheReadRemainingLength , false);
                    }

                    // If we've read all data for the entry we will send a notification callback
                    if (!m_currentCacheReadRemainingLength) {
                        // Send a notification callback to the HttpManager instance to
                        // indicate whether the data was read successfully or not.
                        if (dataRead) {
                            m_notificationCallback(&dummyHandle, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, HTTP_API_E_OK, m_cbUserData);
                        } else {
                            m_notificationCallback(&dummyHandle, HTTP_API_ASYNC_EVENT_ERROR, HTTP_API_E_WRITE_ERROR, m_cbUserData);
                        }

                        // We're done with the read now so we'll close the MPD file
                        // and set the file pointer back to NULL so we know it's not valid
                        m_fsAccessor->close(m_mpdFile);
                        m_mpdFile = NULL;
                    } else {
                        if(!SYSTEM_STATUS_IS_OK(m_workerController->handle_cache_read(this, m_xferId)))
                        {
                            uint32_t dummyHandle;
                            DIAG_LOG_WARN(gAvcuSegmentId, ("Failed to dislocate read of remaining data to worker context - unable to deliver MPD file from cache"));
                            m_notificationCallback(&dummyHandle, HTTP_API_ASYNC_EVENT_ERROR, HTTP_API_E_COULDNT_CONNECT, m_cbUserData);

                            // We're done with the read now so we'll close the MPD file
                            // and set the file pointer back to NULL so we know it's not valid
                            m_fsAccessor->close(m_mpdFile);
                            m_mpdFile = NULL;
                            m_currentCacheReadRemainingLength = 0;
                        }
                    }
                }
            }
        }
        else
        {
            DIAG_LOG_INFO(gAvcuSegmentId, ("m_xferId mismatch expected m_xferId (%d) passed m_xferId (%d)",   m_xferId, xferId));

        }
    }

    void CacheManager::CancelRead()
    {
        Utils::Lock::ScopedLock lock(m_lock);

        if (m_currentCacheIndexRead) {
            // If there is a read in progress, cancel it and send a notification
            // to the HttpManager that the transfer has been cancelled.
            if (m_notificationCallback) {
                uint32_t dummyHandle;
                m_notificationCallback(&dummyHandle, HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED, HTTP_API_E_OK, m_cbUserData);
            }
            // Delete the current cache index read entry as we are done with this
            // now.
            delete m_currentCacheIndexRead;
            m_currentCacheIndexRead = NULL;
        }
    }

    CacheManager::CacheIndexEntry CacheManager::createCacheIndexEntry()
    {
        uint32_t crc = 0;
        DIAG_DECLARE_FUNCTION("createCacheIndexEntry");
        // Entry length will be size of url plus data offset (64 bits), data length (32 bits) and CRC (32 bits)
        MD5Hash digest(m_cacheEntries.front().url, m_systemUtilCtx);

        CacheIndexEntry indexEntry(m_cacheEntries.front().cacheWritePoint, m_cacheEntries.front().cacheWriteLength, m_cacheEntries.front().rangeOffset, digest);

       DIAG_LOG_INFO(gAvcuSegmentId, ("createCacheIndexEntry:: URL (%s) offset (%llu) length (%lu)", m_cacheEntries.front().url.c_str(), m_cacheEntries.front().cacheWritePoint, m_cacheEntries.front().cacheWriteLength));

        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_TBX_ALGO_ComputeCRC32(
                        m_systemUtilCtx,
                        SYSTEMUTIL_TBX_CRC32_ALGO_NORMAL,
                        indexEntry.data(),
                        indexEntry.data_size(),
                        &crc))) {
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to generate CRC - cache entry will not be readable"));
        }
        indexEntry.appendCRC(crc);

        return indexEntry;
    }

    void CacheManager::removeCancelledEntries()
    {
        DIAG_DECLARE_FUNCTION("removeCancelledEntries");
        m_diskError = 0u;
        for (porting::list<CACHE_ENTRY>::iterator it = m_cacheEntries.begin();
                it != m_cacheEntries.end();
                it++)
        {
            if (it->status == WRITE_CANCELLED) {
                // Remove references into the circular buffer for any data
                // we're currently tracking for this entry
                while (!it->allocations.empty()) {
                    m_pBuffer->release_content(it->allocations.back().m_data,
                            it->allocations.back().m_data_size);
                    it->allocations.pop_back();
                }
                // Rewind the write point in the data file back by the amount
                // of data that has already been cached for this entry.
                if ((it->cacheWriteLength) || (it->currentAllocationReadOffset)) {
                    m_diskError = -m_fsAccessor->seek(m_dataFile, -1 * (int64_t)(it->cacheWriteLength + it->currentAllocationReadOffset) , CacheFileSystemAccessor::WRITE_ORIGIN_CUR);
                    if (0 != m_diskError) {
                        DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to erase cancelled entry from data file - cache may contain garbage"));
                    } else {
                        m_dataFileOffset = m_fsAccessor->tell(m_dataFile);
                        DIAG_LOG_INFO(gAvcuSegmentId, ("m_dataFileOffset after removing cancelled enteries (%llu)", m_dataFileOffset));
                        // set file size @ m_dataFileOffset.
                        m_diskError = -m_fsAccessor->truncate(m_dataFile, m_dataFileOffset);
                        if (0 != m_diskError) {
                            DIAG_LOG_ERROR(gAvcuSegmentId, ("truncate failed for file size (%llu)", m_dataFileOffset));
                        }
                    }
                }
            }
        }
        m_cacheEntries.remove_if(entryIsCancelled);
    }

    void CacheManager::validateCache()
    {
        DIAG_DECLARE_FUNCTION("validateCache");
        bool entryValid = true;
        porting::string currentCacheIndexString;
        uint32_t validIndexLength = 0;
        uint64_t validDataLength = 0;

        Utils::Lock::ScopedLock lock(m_lock);

        m_cacheMode = CACHE_READ;

        // Get the size of the data file so we can check that index entries are valid
        uint64_t dataFileSize = m_fsAccessor->get_size(m_dataFile);
        uint64_t dataRangeUpperLimit;

        // Iterate through all entries in the cache until we either reach
        // the end of the file or find an invalid entry.
        // Read the index entry
        while (entryValid && readNextIndexEntry()) {
            // Generate the CRC for the cache entry afresh
            // CacheIndexEntry constructor ensures that m_currentCacheIndexRead->data() and
            // m_currentCacheIndexRead->data_size() pertain to an index stripped of its CRC
            uint32_t crc = 0;
            if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_TBX_ALGO_ComputeCRC32(
                            m_systemUtilCtx,
                            SYSTEMUTIL_TBX_CRC32_ALGO_NORMAL,
                            m_currentCacheIndexRead->data(),
                            m_currentCacheIndexRead->data_size(),
                            &crc))) {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to generate CRC - cache cannot be validated"));
                entryValid = false;
            } else {

                // Check the CRC of the index against the one read
                if (crc != m_currentCacheIndexRead->crc()) {
                    DIAG_LOG_WARN(gAvcuSegmentId, ("Generated CRC does not match cache entry - truncating cache"));
                    entryValid = false;
                } else {
                    // Check the range from the index is valid in the data file by adding the length to
                    // the offset from the index entry
                    dataRangeUpperLimit = m_currentCacheIndexRead->offset() + m_currentCacheIndexRead->length();
                    if (dataRangeUpperLimit > dataFileSize) {
                        DIAG_LOG_WARN(gAvcuSegmentId, ("Data range for cache entry not available in cache - truncating cache"));
                        entryValid = false;
                    }
                }

                // If the entry was valid, stash it as the "last known good" entry.
                if (entryValid) {
                    validDataLength = dataRangeUpperLimit;
                    validIndexLength += CACHE_INDEX_ENTRY_LENGTH;
                }
            }
        }
        // If either test has failed, truncate both index and data files to
        // the last known good entry.
        if (!entryValid) {
            m_fsAccessor->truncate(m_indexFile, validIndexLength);
            m_fsAccessor->truncate(m_dataFile, validDataLength);
        }

        if (!m_diskError)
        {   
            // Seek back to the start of the index and data files ready for
            // accessing them.
            m_fsAccessor->seek(m_indexFile, 0, CacheFileSystemAccessor::READ_ORIGIN_BEGIN);
            m_indexReadPtr = m_indexReadLimit = NULL;
            // In case of power failure while flushing the data to disk, we might have written partial sector.
            // Aligning the data file to sector boundary so that all further writes are sector aligned.
            m_diskError = -m_fsAccessor->seek(m_dataFile, 0, CacheFileSystemAccessor::WRITE_ORIGIN_END);

            // For pause/resume and reboot, we need to update our data file offset to the end point of the data file.
            //  so that we write from that offset onwards.
            m_dataFileOffset = m_fsAccessor->get_size(m_dataFile);
        }

        // Tidy up
        if (m_currentCacheIndexRead != NULL) {
            delete m_currentCacheIndexRead;
            m_currentCacheIndexRead = NULL;
        }
    }

}; // namespace AbrWrapper
