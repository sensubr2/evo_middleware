#ifndef ABR_WRAPPER_CACHE_MANAGER_H_
#define ABR_WRAPPER_CACHE_MANAGER_H_

#include "ABR.h"

#include "avcu_common_porting_stl.h"
#include "avcu_mem.h"

#include "abr_wrapper_circular_buffer.hpp"
#include "abr_wrapper_cache_file_system_accessor.hpp"
#include "abr_wrapper_worker_controller.hpp"
#include "abr_wrapper_throttler.hpp"

extern "C" {
#include "systemutil_ctx.h"
#include "systemutil_hash_md5.h"
#include "http_api_async.h"
}

#define MD5_HASH_FIELD_SIZE (16) // 16 byte md5 digest length
#define OFFSET_FIELD_SIZE (8) // 64 bits for offset
#define LENGTH_FIELD_SIZE (4) // 32 bits for entry length
#define RANGE_OFFSET_FIELD_SIZE (8) // 64 bits for offset
#define CRC_SIZE (4) // 32 bit CRC
#define CACHE_INDEX_ENTRY_LENGTH (OFFSET_FIELD_SIZE + LENGTH_FIELD_SIZE + RANGE_OFFSET_FIELD_SIZE + MD5_HASH_FIELD_SIZE + CRC_SIZE)

#define INDEX_READ_BUFFER_SIZE (128 * CACHE_INDEX_ENTRY_LENGTH)

using namespace avcu;

namespace AbrWrapper {
    // A class to manage reading and writing to disk content that is accessed by HTTP
    // transfer by the ABR client, with the purpose of allowing download and local
    // playback of ABR content at a particular bitrate
    class CacheManager : public AvailabilityNotifier, public AVCUAllocation {

        public:
            typedef void (*NOTIFICATION_CALLBACK) (HTTP_API_Handle_t *sessionHandle, HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status, void * userData);
            typedef size_t (*HEADER_CALLBACK) (const char * p_header_data, size_t data_size, size_t nitems, void * userData);
            typedef size_t (*WRITE_CALLBACK) (char* p_data, size_t data_size, size_t nitems, void * userData);

            typedef enum
            {
                WRITE_STARTED,
                WRITE_COMPLETE,
                WRITE_CANCELLED
            } WRITE_STATUS;

            typedef struct
            {
                void * userData;
                NOTIFICATION_CALLBACK notificationCallback;
                HEADER_CALLBACK headerCallback;
                WRITE_CALLBACK writeCallback;
            } CACHE_MGR_HTTP_CALLBACKS;

            // Class to hold data about entries in the cache
            typedef struct CacheEntry
            {
                porting::string url;
                porting::list<CircularBuffer::Allocation> allocations;

                uint64_t cacheWritePoint;
                uint32_t cacheWriteLength;
                bool     cacheWritePointCalculated;

                uint32_t currentAllocationReadOffset;

                WRITE_STATUS status;
                bool isMPD;
                uint64_t rangeOffset;

                CacheEntry()
                    : cacheWritePoint(0)
                    , cacheWriteLength(0)
                    , cacheWritePointCalculated(false)
                    , currentAllocationReadOffset(0)
                    , status(WRITE_STARTED)
                    , isMPD(false)
                    , rangeOffset(0)
                {}

            } CACHE_ENTRY;


#ifndef FEATURE_VOD_DLD_SUPPORT
            CacheManager(porting::string cacheFolder,
                    CircularBuffer * buffer,
                    WorkerController * workerController,
                    ABR_STREAM_TYPE type,
                    CacheFileSystemAccessor* fsAccessor,
                    bool isDownload) {}

            virtual ~CacheManager() {}

            // Empty versions of methods to allow the class to be compiled without
            // causing too much memory increase and without having to spread conditional
            // compilation everywhere in the code.
           void SetCallbacks( NOTIFICATION_CALLBACK cbNotification,
                    HEADER_CALLBACK cbHeader,
                    WRITE_CALLBACK cbWrite) {}

            void StartCacheWrite(porting::string url, uint64_t rangeOffset) {}

            uint32_t AddCacheEntry(const CircularBuffer::Allocation& allocation) { return 0; }

            void EndCacheWrite(WRITE_STATUS writeStatus) {}

            uint32_t FlushToDisk(bool allow_unaligned_writes = false) { return 0; }

            bool CacheRead(porting::string url, uint64_t offset, uint64_t length) {return false; }

            void RegisterHttpCallbacks(CACHE_MGR_HTTP_CALLBACKS * callbacks) {}

            void DeliverDataFromCache(uint32_t xferId) {}

            void CancelRead() {}

            void circular_buffer_space_notification() {}

            uint32_t fsAccessorDiskError() { return 0; };
#else
            class MD5Hash{
                public:
                    // Calculate 16byte MD5 hash and copy into m_digest
                    MD5Hash(const porting::string & str, SYSTEMUTIL_CTX_Context systemUtilCtx);
                    ~MD5Hash() {}
                    uint8_t *digest() { return m_digest; }
                private:
                    uint8_t m_digest[SYSTEMUTIL_HASH_MD5_DIGEST_SIZE];
            };

            class CacheIndexEntry {
                public:
                    CacheIndexEntry(uint64_t offset, uint32_t length, uint64_t rangeOffset, MD5Hash &md5);
                    CacheIndexEntry(uint8_t *entry);
                    ~CacheIndexEntry() {}

                    void appendCRC(uint32_t crc);

                    void push_back(void *val, size_t sz);
                    void pop_back(void *val, size_t sz);

                    /* accessor functions */
                    uint8_t *data() { return &m_contents[0]; };
                    uint32_t data_size() { return m_contents.size(); };
                    uint64_t offset() { return property.offset; };
                    uint64_t rangeOffset() { return property.rangeOffset; };
                    uint32_t length() { return property.length; };
                    uint32_t crc() { return property.crc; };

                    void addToFileOffset(uint64_t adjustment) { property.offset += adjustment; }
                    void setLength(uint32_t newLength) { property.length = newLength; }

                    bool matching_url_md5(MD5Hash &md5);
                private:

                    std::vector<uint8_t> m_contents;
                    struct {
                        uint64_t offset;
                        uint32_t length;
                        uint64_t rangeOffset;
                        uint8_t digest[SYSTEMUTIL_HASH_MD5_DIGEST_SIZE];
                        uint32_t crc;
                    } property;
            };

            CacheManager(porting::string cacheFolder,
                    CircularBuffer * buffer,
                    WorkerController * workerController,
                    ABR_STREAM_TYPE type,
                    CacheFileSystemAccessor* fsAccessor,
                    bool isDownload);

            virtual ~CacheManager();

            // Set the callbacks to be used when reading data from the
            // cache - will be called by the relevant HttpManager instance.
            void SetCallbacks( NOTIFICATION_CALLBACK cbNotification,
                    HEADER_CALLBACK cbHeader,
                    WRITE_CALLBACK cbWrite);

            // Start a write of data to the cache
            // Records the URL of the asset that is starting
            // to be cached
            void StartCacheWrite(const porting::string & url, uint64_t rangeOffset);

            // Add data from the circular buffer to the current
            // cache entry.
            // Prerequisite is a call to StartCacheWrite
            // Returns zero for success or a non-zero file system error code to report disk write failure.
            uint32_t AddCacheEntry(const CircularBuffer::Allocation& allocation);

            // Record the end of an asset that is being cached
            void EndCacheWrite(WRITE_STATUS writeStatus);

            // Flush all cached data from circular buffer to disk
            // Can be used to free up space in the circular buffer if there
            // is not sufficient space to store a downloaded fragment
            // Returns zero for success or a non-zero file system error code to report disk write failure.
            uint32_t FlushToDisk(bool allow_unaligned_writes = false);

            // Attempt to read a range of data for a URL from the cache.
            // If the range offset and length are both 0 the whole URL will be returned
            // Returns false if data for the supplied URL is not present
            // in the cache.
            // Returns true if data for the supplied URL is present in the
            // cache, and in this case will start transferring the data via
            // the supplied callbacks
            bool CacheRead(const porting::string & url, uint64_t offset, uint64_t length);

            // Register HTTP callbacks for the CacheManager instance to use
            // in order to provide data from the cache back to the HttpManager
            // instance that is using it.
            void RegisterHttpCallbacks(CACHE_MGR_HTTP_CALLBACKS * callbacks);

            // Deliver data from the cache to the HttpManager instance that
            // has registered callbacks with this instance.
            // This method is called in the context of the worker controller
            // thread in order to dislocated delivery of the data from the
            // ABR client thread context that requests the transfer (thus
            // avoiding deadlock issues when delivering data).
            void DeliverDataFromCache(uint32_t xferId);

            // Cancel any pending read operation (if any) that has been begun
            // by a CacheRead call. Used to ensure data is not attempted to be
            // delivered from the WorkerController context if the HttpManager
            // instance has decided the transfer needs to be cancelled.
            void CancelRead();

            // Callback method that the CircularBuffer instance can call to notify
            // this instance that there is some space available in the buffer
            void circular_buffer_space_notification();

            // Accessor method to disk error raised by FS accessor whenever
            // a disk operation fails
            uint32_t fsAccessorDiskError() { return m_diskError; };

        private:
            typedef enum {
                CACHE_WRITE,
                CACHE_READ
            } CACHE_ACCESS_MODE;

            // Create a cache index entry for the cache entry that has just been
            // flushed to disk.
            CacheIndexEntry createCacheIndexEntry();

            // Remove all cache entries that have been flagged as cancelled and
            // rewrite the data write pointer so that any data for those entries
            // that was writted to disk will be overwritten.
            void removeCancelledEntries();

            // Write information about fully downloaded entries and successfully written data to the index file.
            // Returns zero for success or a non-zero file system error code to report disk write failure.
            uint32_t writeIndexEntriesToDisk(uint8_t *start_address, uint32_t size);

            bool checkBufferWrapUp();

            bool readNextIndexEntry();

            // Iterate through the list of allocations in reverse order
            // to find and return last added allocation.
            // Caller must ensure there is at least one allocation cached, before calling this function.
            CircularBuffer::Allocation& getBackAllocation();

            // Read all index entries and check their CRC values - truncate index and data files
            // if CRC values do not match. Also check data range from index is valid in data file,
            // and truncate both files if it is not.
            void validateCache(void);

            // Check whether a URL is for an MPD file or not
            bool isMPDFile(const porting::string & url);

            // Get the filename on disk for the supplied MPD file URL
            void getMPDFileNameOnDisk(porting::string & url);

            // Read data of the specified length from the file and supply it to the
            // registered "write" callback.
            // Returns true if the specified amount of data was successfully supplied to the
            // write callback.
            bool supplyDataFromFile(CacheFileSystemAccessor::ACCESSOR_HANDLE file, uint32_t & dataLength, bool isDataFragment = true);

            // Call readNextIndexEntry repeatedly over a range of entries until either the end
            // of the range is reached or the entry is found
            void searchIndexRange(MD5Hash &digest, uint32_t range, bool & matchFound);

            uint32_t FlushToDiskNonThrottled(bool allow_unaligned_writes);

            porting::string m_cacheFolderName;
            CircularBuffer * m_pBuffer;
            WorkerController * m_workerController;
            Throttler *m_throttler;
            NOTIFICATION_CALLBACK m_cbNotification;
            HEADER_CALLBACK m_cbHeader;
            WRITE_CALLBACK m_cbWrite;

            CacheFileSystemAccessor::ACCESSOR_HANDLE m_indexFile;
            CacheFileSystemAccessor::ACCESSOR_HANDLE m_dataFile;
            CacheFileSystemAccessor::ACCESSOR_HANDLE m_mpdFile;

            uint64_t m_dataFileOffset;

            porting::list<CACHE_ENTRY> m_cacheEntries;

            CacheFileSystemAccessor * m_fsAccessor;

            CacheIndexEntry *m_currentCacheIndexRead;

            SYSTEMUTIL_CTX_Context m_systemUtilCtx;

            void * m_cbUserData;
            NOTIFICATION_CALLBACK m_notificationCallback;
            HEADER_CALLBACK m_headerCallback;
            WRITE_CALLBACK m_writeCallback;

            uint32_t m_interimBufferSize;
            char * m_interimBuffer;
            CACHE_ACCESS_MODE m_cacheMode;
            Utils::Lock m_lock;
            char * m_indexBuffer;
            char * m_indexReadPtr;
            char * m_indexReadLimit;
            uint32_t m_diskError; // non-zero file system error code following a disk failure
            uint32_t m_currentCacheReadRemainingLength;
            bool m_isDownload;
            uint32_t m_xferId;
#endif //FEATURE_VOD_DLD_SUPPORT
    };
};

#endif //ABR_WRAPPER_CACHE_MANAGER_H_
