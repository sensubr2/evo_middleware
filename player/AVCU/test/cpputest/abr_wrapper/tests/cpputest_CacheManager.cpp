#include "CppUTest/TestHarness.h"
#include "CppUTestExt/MockSupport.h"

#include "abr_wrapper_cache_manager.hpp"
#include "CacheFileSystemAccessorImpl.hpp"

#include "abr_wrapper_worker_controller.hpp"

#include "http_api.fff.h"
#include "systemutil_api.fff.h"
#include "systemutil_api.local.fff.h"
#include "systemitc_api.fff.h"

#include <iostream>


#define CACHE_DIR "MyRecordings\\Asset01"

namespace AbrWrapper {

typedef enum {
    VIDEO_INDEX,
    VIDEO_DATA,
    AUDIO_INDEX,
    AUDIO_DATA,
    SUBS_INDEX,
    SUBS_DATA,
} FILE_TYPE;

typedef std::map<FILE_TYPE, porting::string> FILENAME_MAPPER;
typedef std::map<FILE_TYPE, CacheFileSystemAccessor::ACCESSOR_HANDLE> FILE_MAPPER;

class TEST_GROUP_CppUTestGroupCacheManager * testInstance;

SYSTEM_STATUS GetXferIdFromEvent(SYSTEMITC_API_QUEUE * queue, uintptr_t message, const void * payload, size_t payload_size);

TEST_GROUP(CacheManager)
{
    void setup()
    {
        FFF_RESET;

        m_testFilenameMap[VIDEO_INDEX] = porting::string(CACHE_DIR).append("\\VideoIdx.txt");
        m_testFilenameMap[VIDEO_DATA] = porting::string(CACHE_DIR).append("\\VideoDat.STR");
        m_testFilenameMap[AUDIO_INDEX] = porting::string(CACHE_DIR).append("\\AudioIdx.txt");
        m_testFilenameMap[AUDIO_DATA] = porting::string(CACHE_DIR).append("\\AudioDat.STR");
        m_testFilenameMap[SUBS_INDEX] = porting::string(CACHE_DIR).append("\\SubsIdx.txt");
        m_testFilenameMap[SUBS_DATA] = porting::string(CACHE_DIR).append("\\SubsDat.STR");

        for (FILENAME_MAPPER::iterator it = m_testFilenameMap.begin();
                it != m_testFilenameMap.end(); it++) {
            m_testFileMap[it->first] = &m_testFilenameMap[it->first];
        }

        m_bufferSize = 1024;

        mock().installComparator("int64_t", m_int64_t_Comparator);

        m_fsAccessor = new CacheFileSystemAccessorImpl(porting::string(CACHE_DIR));

        SYSTEMITC_API_PostEvent_fake.custom_fake = GetXferIdFromEvent;

        testInstance = this;
    }

    void teardown()
    {
        delete m_fsAccessor;

        mock().checkExpectations();
        mock().removeAllComparatorsAndCopiers();
        mock().clear();

    }

    std::pair<FILE_TYPE, FILE_TYPE> getFileTypesForStreamType(ABR_STREAM_TYPE streamType)
    {
        std::pair<FILE_TYPE, FILE_TYPE> fileTypes;

        switch (streamType) {
            default:
            case ABR_STREAM_VIDEO:
                fileTypes.first = VIDEO_INDEX;
                fileTypes.second = VIDEO_DATA;
                break;
            case ABR_STREAM_AUDIO:
                fileTypes.first = AUDIO_INDEX;
                fileTypes.second = AUDIO_DATA;
                break;
            case ABR_STREAM_SUBTITLE:
                fileTypes.first = SUBS_INDEX;
                fileTypes.second  = SUBS_DATA;
                break;
        }
        return fileTypes;
    }

    void checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_TYPE streamType, bool isDownload = true, bool cacheHasErrors = false)
    {
        std::pair<FILE_TYPE, FILE_TYPE> fileTypes = getFileTypesForStreamType(streamType);

        mock("fs").expectOneCall("getAlignmentInBytes");

        // Names must be 8.3 format
        mock("fs").expectOneCall("open")
            .withParameter("filename", m_testFilenameMap[fileTypes.first].c_str())
            .ignoreOtherParameters()
            .andReturnValue(m_testFileMap[fileTypes.first]);

        mock("fs").expectOneCall("open")
            .withParameter("filename", m_testFilenameMap[fileTypes.second].c_str())
            .ignoreOtherParameters()
            .andReturnValue(m_testFileMap[fileTypes.second]);

        mock("fs").expectOneCall("getAlignmentInBytes");

        // Expect attempt to validate cache
        mock("fs").expectOneCall("get_size")
            .withParameter("file", m_testFileMap[fileTypes.second]);

        if (!cacheHasErrors) {
            // Iterate through the current cache entries and expect the CacheManager instance
            // to read each one

            if (!m_cachedUrls.empty()) {
                expectIndexRead();
            }

            // One more attempt to read beyond the end of the file (on EOF 0 bytes will be returned).
            mock("fs").expectOneCall("read")
                .withParameter("size", INDEX_READ_BUFFER_SIZE)
                .withParameter("file", m_testFileMap[fileTypes.first])
                .andReturnValue(0);

            // Both files then seek back to start
            int64_t offset = 0;
            mock("fs").expectOneCall("seek")
                .withParameter("file", m_testFileMap[fileTypes.first])
                .withParameterOfType("int64_t", "offset", &offset)
                .withParameter("mode", CacheFileSystemAccessor::READ_ORIGIN_BEGIN);

            mock("fs").expectOneCall("seek")
                .withParameter("file", m_testFileMap[fileTypes.second])
                .withParameterOfType("int64_t", "offset", &offset)
                .withParameter("mode", CacheFileSystemAccessor::WRITE_ORIGIN_END)
                .andReturnValue(-900);

            // Expect get_size call to update the data file offset for pause/resume use-case.
            mock("fs").expectOneCall("get_size")
                .withParameter("file", m_testFileMap[fileTypes.second]);
        }

        m_cacheInReadMode = true;

        // set index file handle with file system accessor mock.
        // Currenly only setting index file handle.
        m_fsAccessor->setFileHandle(m_testFileMap[fileTypes.first], m_testFilenameMap[fileTypes.first].c_str());

        // Create of cache manager needs a circular buffer instance and a
        // folder in which to access the cache files.
        m_alignedBuffer = reinterpret_cast<unsigned char *>(AVCU_MEM_mallocAligned(m_bufferSize, m_fsAccessor->getAlignmentInBytes()));
        m_circularBuffer = new CircularBuffer(m_alignedBuffer , m_bufferSize);
        m_CacheManager = new CacheManager(porting::string(CACHE_DIR),  m_circularBuffer, &m_workerController, streamType, m_fsAccessor, isDownload);

        if (!cacheHasErrors)
        {
            uint32_t error = m_CacheManager->fsAccessorDiskError();
            CHECK_EQUAL(900, error);
        }
        mock().checkExpectations();
    }

    void checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_TYPE streamType)
    {
        expectSeekToEndOnWriteAfterRead(streamType);

        std::pair<FILE_TYPE, FILE_TYPE> fileTypes = getFileTypesForStreamType(streamType);

        // When the instance is destroyed any files that were opened will
        // need to be closed.
        mock("fs").expectOneCall("close")
            .withParameter("file",  m_testFileMap[fileTypes.first]);

        mock("fs").expectOneCall("close")
            .withParameter("file",  m_testFileMap[fileTypes.second]);

        // Cache manager should flush content on destructor
        delete m_CacheManager;

        CHECK_TRUE(m_circularBuffer->is_empty());

        delete m_circularBuffer;
        AVCU_MEM_free(m_alignedBuffer);
    }

    typedef enum {
        FORWARDS,
        BACKWARDS,
        BACKWARDS_IN_FIRST_BLOCK,
        FROM_START
    } INDEX_SEARCH_TYPE;

    void expectIndexRead(INDEX_SEARCH_TYPE searchType = FORWARDS)
    {
        static int64_t backwards_seek = -256 * CACHE_INDEX_ENTRY_LENGTH;
        static int64_t file_start = 0;
        switch (searchType) {
            default:
            case FORWARDS :
                mock("fs").expectOneCall("read")
                    .withParameter("size", INDEX_READ_BUFFER_SIZE)
                    .withParameter("file", m_testFileMap[VIDEO_INDEX]);
                break;
            case BACKWARDS :
                mock("fs").expectOneCall("seek")
                    .withParameter("file", m_testFileMap[VIDEO_INDEX])
                    .withParameterOfType("int64_t", "offset", &backwards_seek )
                    .withParameter("mode", CacheFileSystemAccessor::READ_ORIGIN_CUR);

                mock("fs").expectOneCall("read")
                    .withParameter("size", INDEX_READ_BUFFER_SIZE)
                    .withParameter("file", m_testFileMap[VIDEO_INDEX]);
                break;
            case BACKWARDS_IN_FIRST_BLOCK :
                mock("fs").expectOneCall("seek")
                    .withParameter("file", m_testFileMap[VIDEO_INDEX])
                    .withParameterOfType("int64_t", "offset", &backwards_seek )
                    .withParameter("mode", CacheFileSystemAccessor::READ_ORIGIN_CUR)
                    .andReturnValue(0);
                mock("fs").expectOneCall("read")
                    .withParameter("size", INDEX_READ_BUFFER_SIZE)
                    .withParameter("file", m_testFileMap[VIDEO_INDEX]);
                break;
            case FROM_START :
                mock("fs").expectOneCall("seek")
                    .withParameter("file", m_testFileMap[VIDEO_INDEX])
                    .withParameterOfType("int64_t", "offset", &file_start)
                    .withParameter("mode", CacheFileSystemAccessor::READ_ORIGIN_BEGIN);

                mock("fs").expectOneCall("read")
                    .withParameter("size", INDEX_READ_BUFFER_SIZE)
                    .withParameter("file", m_testFileMap[VIDEO_INDEX]);
                break;

        }
    }



    void expectDataDelivery(unsigned char * data, int size, int alignment)
    {
        mock("fs").expectOneCall("read")
            .withParameter("file", m_testFileMap[VIDEO_DATA])
            .withParameter("size", size)
            .andReturnValue(size);

        mock().expectOneCall("writeCallback")
            .withParameter("size", size)
            .withParameter("nmemb", 1)
            .withParameter("data", data, size);
    }

    void expectSeekToEndOnWriteAfterRead(ABR_STREAM_TYPE streamType = ABR_STREAM_VIDEO, bool withInitialDiskFailure = false)
    {
        if (m_cacheInReadMode) {
            std::pair<FILE_TYPE, FILE_TYPE> fileTypes = getFileTypesForStreamType(streamType);

            static int64_t expOffset = 0LL;
            mock("fs").expectOneCall("seek")
                .withParameter("file", m_testFileMap[fileTypes.second])
                .withParameterOfType("int64_t", "offset", &expOffset)
                .withParameter("mode", CacheFileSystemAccessor::WRITE_ORIGIN_END);
            mock("fs").expectOneCall("seek")
                .withParameter("file", m_testFileMap[fileTypes.first])
                .withParameterOfType("int64_t", "offset", &expOffset)
                .withParameter("mode", CacheFileSystemAccessor::WRITE_ORIGIN_END);
            m_cacheInReadMode = false;
        }
    }

    void addEntriesToTheIndexFile()
    {
        // Create cache index entries which span multiple blocks in the index file.
        uint64_t offset = 0;
        uint64_t length = 10;
        porting::string index("indexNeedsToBeALong-ishStringForTestMD5Implementation");

        for (int i = 0; i < (128 * 2) + 10; i++) {
            char num[10];
            snprintf(num, sizeof(num), "%d", i);

            m_fsAccessor->addCurrentCacheIndexEntry(m_testFileMap[VIDEO_INDEX], index + porting::string(num), offset, length);
            offset += length;
        }
    }

    FILE_MAPPER m_testFileMap;
    FILENAME_MAPPER m_testFilenameMap;
    CacheFileSystemAccessorImpl*m_fsAccessor;
    CircularBuffer * m_circularBuffer;
    uint32_t m_bufferSize;
    CacheManager * m_CacheManager;
    int64_t_Comparator m_int64_t_Comparator;
    WorkerController m_workerController;
    unsigned char * m_alignedBuffer;
    porting::vector<porting::string> m_cachedUrls;
    bool m_cacheInReadMode;
    uint32_t m_xferId;
};

SYSTEM_STATUS GetXferIdFromEvent(SYSTEMITC_API_QUEUE * queue, uintptr_t message, const void * payload, size_t payload_size)
{
    if (message == WorkerController::ITC_MSG_ID_CACHE_READ) {
        testInstance->m_xferId = ((WorkerController::ITC_Payload *)payload)->cache_read_payload.xferId;
    }

    return SYSTEMITC_OK;
}

TEST(CacheManager, createAndDestoyVideoInstance)
{
    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
}

TEST(CacheManager, createAndDestoyAudioInstance)
{
    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_AUDIO);

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_AUDIO);
}

TEST(CacheManager, createAndDestoySubsInstance)
{
    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_SUBTITLE);

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_SUBTITLE);
}

TEST(CacheManager, failToOpenIndexFile)
{
    CacheFileSystemAccessor::ACCESSOR_HANDLE null_handle = (CacheFileSystemAccessor::ACCESSOR_HANDLE) 0;

    mock("fs").expectOneCall("getAlignmentInBytes");
    // test a failure to open the MPD file
    mock().setData("fs_open_error_code", -298);
    mock("fs").expectOneCall("open")
        .withParameter("filename", m_testFilenameMap[VIDEO_INDEX].c_str())
        .withParameter("accessMode", CacheFileSystemAccessor::RW_CREATE)
        .andReturnValue(null_handle);

    /* expect no other calls */
    m_alignedBuffer = reinterpret_cast<unsigned char *>(AVCU_MEM_mallocAligned(m_bufferSize, m_fsAccessor->getAlignmentInBytes()));
    m_circularBuffer = new CircularBuffer(m_alignedBuffer , m_bufferSize);
    CacheManager *cache_manager = new CacheManager(porting::string(CACHE_DIR), m_circularBuffer, &m_workerController, ABR_STREAM_VIDEO, m_fsAccessor, true);

    /* open() error in cache_manager */
    uint32_t open_error = cache_manager->fsAccessorDiskError();
    CHECK_EQUAL(open_error, 298);

    delete cache_manager;
}

TEST(CacheManager, failToOpenDataFile)
{
    CacheFileSystemAccessor::ACCESSOR_HANDLE null_handle = (CacheFileSystemAccessor::ACCESSOR_HANDLE) 0;

    mock("fs").expectOneCall("getAlignmentInBytes");
    // test a failure to open the MPD file
    mock("fs").expectOneCall("open")
            .withParameter("filename", m_testFilenameMap[VIDEO_INDEX].c_str())
            .withParameter("accessMode", CacheFileSystemAccessor::RW_CREATE)
            .andReturnValue(m_testFileMap[VIDEO_INDEX]);

    mock().setData("fs_open_error_code", -567);
        mock("fs").expectOneCall("open")
            .withParameter("filename", m_testFilenameMap[VIDEO_DATA].c_str())
            .withParameter("accessMode", CacheFileSystemAccessor::RW_CREATE)
            .andReturnValue(null_handle);

    /* expect no other calls */
    m_alignedBuffer = reinterpret_cast<unsigned char *>(AVCU_MEM_mallocAligned(m_bufferSize, m_fsAccessor->getAlignmentInBytes()));
    m_circularBuffer = new CircularBuffer(m_alignedBuffer , m_bufferSize);
    CacheManager *cache_manager = new CacheManager(porting::string(CACHE_DIR), m_circularBuffer, &m_workerController, ABR_STREAM_VIDEO, m_fsAccessor, true);

    /* open() error in cache_manager */
    uint32_t open_error = cache_manager->fsAccessorDiskError();
    CHECK_EQUAL(open_error, 567);

    mock("fs").expectOneCall("close")
        .withParameter("file",  m_testFileMap[VIDEO_INDEX]);

    delete cache_manager;
}

TEST(CacheManager, writeMPDFileToDisk)
{
    unsigned char mpdContents[] = "This is not really a valid MPD file";
    CircularBuffer::Allocation allocation;
    CacheFileSystemAccessor::ACCESSOR_HANDLE mpdFile = (CacheFileSystemAccessor::ACCESSOR_HANDLE) 0x12345678;

    m_fsAccessor->setAlignmentInBytes(1);

    // Create a cache manager instance
    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);

    // Expect that an MPD file has been created on disk
    mock("fs").expectOneCall("open")
        .withParameter("filename", "MyRecordings\\Asset01\\asset01.mpd")
        .withParameter("accessMode", CacheFileSystemAccessor::RW_CREATE)
        .andReturnValue(mpdFile);

    // Start cache write for an MPD file
    m_CacheManager->StartCacheWrite(porting::string("http://some.random.server.com/streams/asset01.mpd"), 0);
    // Expect that the size of the MPD file is equal to the number of bytes
    // that were present in the circular buffer
    mock("fs").expectOneCall("write")
        .withParameter("size", sizeof(mpdContents))
        .withParameter("buffer", mpdContents)
        .withParameter("file", mpdFile);
    allocation.m_data = mpdContents;
    allocation.m_data_size = sizeof(mpdContents);
    // Notify the cache manager of some writes - MPD files don't get
    // downloaded to the circular buffer so we'll just give a pointer to
    // the local char array
    m_CacheManager->AddCacheEntry(allocation);

    // Expect the MPD file to be closed when the end of cache write is notified
    mock("fs").expectOneCall("close")
        .withParameter("file",  mpdFile);
    // End cache write for the MPD file
    m_CacheManager->EndCacheWrite(CacheManager::WRITE_COMPLETE);

    // Expect that no index file or data file have been created on disk
    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
   }

TEST(CacheManager, writeMPDFileToDiskWithDiskError)
{
    unsigned char mpdContents[] = "This is not really a valid MPD file";
    CircularBuffer::Allocation allocation;
    CacheFileSystemAccessor::ACCESSOR_HANDLE mpdFile = (CacheFileSystemAccessor::ACCESSOR_HANDLE) 0x12345678;
    CacheFileSystemAccessor::ACCESSOR_HANDLE null_handle = (CacheFileSystemAccessor::ACCESSOR_HANDLE) 0;

    m_fsAccessor->setAlignmentInBytes(1);

    // Create a cache manager instance
    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);

    // Expect that an MPD file has been created on disk
    mock().setData("fs_open_error_code", -123);
    mock("fs").expectOneCall("open")
        .withParameter("filename", "MyRecordings\\Asset01\\asset01.mpd")
        .withParameter("accessMode", CacheFileSystemAccessor::RW_CREATE)
        .andReturnValue(null_handle);

    // Start cache write for an MPD file
    m_CacheManager->StartCacheWrite(porting::string("http://some.random.server.com/streams/asset01.mpd"), 0);
    // Expect that the size of the MPD file is equal to the number of bytes
    // that were present in the circular buffer

    /* open() error in cache_manager */
    uint32_t open_error = m_CacheManager->fsAccessorDiskError();
    CHECK_EQUAL(open_error, 123);

    // Expect that an MPD file has been created on disk
    mock("fs").expectOneCall("open")
        .withParameter("filename", "MyRecordings\\Asset01\\asset01.mpd")
        .withParameter("accessMode", CacheFileSystemAccessor::RW_CREATE)
        .andReturnValue(mpdFile);

    // Start cache write for an MPD file
    m_CacheManager->StartCacheWrite(porting::string("http://some.random.server.com/streams/asset01.mpd"), 0);
    // Expect that the size of the MPD file is equal to the number of bytes
    // that were present in the circular buffer
    mock("fs").expectOneCall("write")
        .withParameter("size", sizeof(mpdContents))
        .withParameter("buffer", mpdContents)
        .withParameter("file", mpdFile)
        .andReturnValue(-201); // make ->write() return error code

    allocation.m_data = mpdContents;
    allocation.m_data_size = sizeof(mpdContents);
    // Notify the cache manager of some writes - MPD files don't get
    // downloaded to the circular buffer so we'll just give a pointer to
    // the local char array
    uint32_t status = m_CacheManager->AddCacheEntry(allocation);

    /* check ->AddCacheEntry() returns non-zero */
    CHECK_EQUAL(status, 201);

    status = m_CacheManager->fsAccessorDiskError();

    CHECK_EQUAL(status, 201);

    // Expect the MPD file to be closed when the end of cache write is notified
    mock("fs").expectOneCall("close")
        .withParameter("file",  mpdFile);
    // End cache write for the MPD file with status WRITE_CANCELLED */
    m_CacheManager->EndCacheWrite(CacheManager::WRITE_CANCELLED);

    // Expect that no index file or data file have been created on disk
    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
}

TEST(CacheManager, writeMultipleFragmentsSmallerThanCircularBufferSize)
{
    porting::string frag1("A spoon full of");
    porting::string frag2("sugar makes the");
    porting::string frag3("medicine go down");

    CircularBuffer::Allocation allocations1[2];
    CircularBuffer::Allocation allocations2[2];
    CircularBuffer::Allocation allocations3[2];

    m_fsAccessor->setAlignmentInBytes(1);

    // Create a cache manager instance
    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);

    // Start cache write for the first file
    porting::string url1 = "http://some.random.server.com/streams/video_bitrate/fragment01.mp4";
    m_CacheManager->StartCacheWrite(url1, 0);
    // Log our expected index file entry with the fsAccessor
    m_fsAccessor->addExpectedCacheIndexEntry(m_testFileMap[VIDEO_INDEX], url1, 0, frag1.size());
    // Write the data
    m_circularBuffer->store_content((const unsigned char *)frag1.c_str(), frag1.size(), allocations1);
    m_CacheManager->AddCacheEntry(allocations1[0]);
    // End cache write
    m_CacheManager->EndCacheWrite(CacheManager::WRITE_COMPLETE);
    m_circularBuffer->release_content(allocations1[0].m_data, allocations1[0].m_data_size);
    CHECK_FALSE(m_circularBuffer->is_empty());

    // Start cache write for the second file
    porting::string url2 = "http://some.random.server.com/streams/video_bitrate/fragment002.mp4";
    m_CacheManager->StartCacheWrite(url2, 0);
    // Log our expected index file entry with the fsAccessor
    m_fsAccessor->addExpectedCacheIndexEntry(m_testFileMap[VIDEO_INDEX], url2, frag1.size(), frag2.size());
    // Write the data
    m_circularBuffer->store_content((const unsigned char *)frag2.c_str(), frag2.size(), allocations2);
    m_CacheManager->AddCacheEntry(allocations2[0]);
    // End cache write
    m_CacheManager->EndCacheWrite(CacheManager::WRITE_COMPLETE);
    m_circularBuffer->release_content(allocations2[0].m_data, allocations2[0].m_data_size);
    CHECK_FALSE(m_circularBuffer->is_empty());

    // Start cache write for the third file
    porting::string url3 = "http://some.random.server.com/streams/video_bitrate/fragment0003.mp4";
    m_CacheManager->StartCacheWrite(url3, 0);
    // Log our expected index file entry with the fsAccessor
    m_fsAccessor->addExpectedCacheIndexEntry(m_testFileMap[VIDEO_INDEX], url3, frag1.size() + frag2.size(), frag3.size());
    // Write the data
    m_circularBuffer->store_content((const unsigned char *)frag3.c_str(), frag3.size(), allocations3);
    m_CacheManager->AddCacheEntry(allocations3[0]);
    // End cache write
    m_CacheManager->EndCacheWrite(CacheManager::WRITE_COMPLETE);
    m_circularBuffer->release_content(allocations3[0].m_data, allocations3[0].m_data_size);
    CHECK_FALSE(m_circularBuffer->is_empty());

    {
        // Expect that the data file will have had all three entries added to it
        // contiguously.
        // Expect that the index file will have had three entries written to it,
        // one for each fragment.
        mock().strictOrder();
        expectSeekToEndOnWriteAfterRead();
        // Expect data file to be written before index file is updated
        mock("fs").expectOneCall("write")
            .withParameter("size", frag1.size() + frag2.size() + frag3.size())
            .withParameter("buffer", allocations1[0].m_data)
            .withParameter("file", m_testFileMap[VIDEO_DATA]);

        mock("fs").expectOneCall("write")
            .withParameter("size", CACHE_INDEX_ENTRY_LENGTH)
            .withParameter("file", m_testFileMap[VIDEO_INDEX])
            .ignoreOtherParameters();

        mock("fs").expectOneCall("write")
            .withParameter("size", CACHE_INDEX_ENTRY_LENGTH)
            .withParameter("file", m_testFileMap[VIDEO_INDEX])
            .ignoreOtherParameters();

        mock("fs").expectOneCall("write")
            .withParameter("size", CACHE_INDEX_ENTRY_LENGTH)
            .withParameter("file", m_testFileMap[VIDEO_INDEX])
            .ignoreOtherParameters();
    }


    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
}

// There is a restriction in the ABR client currently that means that a complete
// fragment must be able to be downloaded into the circular buffer in order for it
// to be delivered - until a resolution is found for this the use case of fragment
// being larger than circular buffer is not valid
TEST(CacheManager, writeSingleFragmentLargerThanCircularBufferSize)
{
    porting::string largeFrag("This string of text is too long to fit into a titchy sized circular buffer");

    CircularBuffer::Allocation allocations1[2];
    CircularBuffer::Allocation allocations2[2];

    mock().strictOrder();

    m_fsAccessor->setAlignmentInBytes(1);
    // Create a cache manager instance with a titchy buffer
    m_bufferSize = (largeFrag.size() * 2) / 3;
    uint32_t firstWriteSize = m_bufferSize - 5;
    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
    // Start a cache write
    porting::string url1 = "http://some.random.server.com/streams/video_bitrate/fragment01.mp4";
    m_CacheManager->StartCacheWrite(url1, 0);
    // Log our expected index file entry with the fsAccessor
    m_fsAccessor->addExpectedCacheIndexEntry(m_testFileMap[VIDEO_INDEX], url1, 0, largeFrag.size());
    // Push some data to the circular buffer - not quite enough to
    // fill it yet though.
    m_circularBuffer->store_content((const unsigned char *)largeFrag.substr(0, firstWriteSize).c_str(), firstWriteSize, allocations1);
    m_CacheManager->AddCacheEntry(allocations1[0]);

    m_circularBuffer->release_content(allocations1[0].m_data, allocations1[0].m_data_size);

    CHECK_FALSE(m_circularBuffer->signal_availability(largeFrag.size() - firstWriteSize, NULL, NULL));

    // Flush the cache contents to disk
    expectSeekToEndOnWriteAfterRead();

    // Make an explicit call to flush the cache (as per HttpManager) and
    // expect that the first chunk will be flushed to disk.
    mock("fs").expectOneCall("write")
        .withParameter("size", firstWriteSize)
        .withParameter("buffer", allocations1[0].m_data)
        .withParameter("file", m_testFileMap[VIDEO_DATA]);

    m_CacheManager->FlushToDisk();

    mock().checkExpectations();

    // There should now be space in the buffer
    CHECK_TRUE(m_circularBuffer->signal_availability(largeFrag.size() - firstWriteSize, NULL, NULL));

    m_circularBuffer->store_content((const unsigned char *)largeFrag.substr(firstWriteSize, largeFrag.size() - firstWriteSize).c_str(), largeFrag.size() - firstWriteSize, allocations2);
    m_CacheManager->AddCacheEntry(allocations2[0]);

    // End the cache write once the remaining data has been written
    // to the circular buffer
    m_CacheManager->EndCacheWrite(CacheManager::WRITE_COMPLETE);
    // Expect that the index and the remaining data get flushed to
    // disk when the cache manager instance is destroyed.
    mock("fs").expectOneCall("write")
        .withParameter("size", allocations2[0].m_data_size)
        .withParameter("buffer", allocations2[0].m_data)
        .withParameter("file", m_testFileMap[VIDEO_DATA]);

    mock("fs").expectOneCall("write")
        .withParameter("size", CACHE_INDEX_ENTRY_LENGTH)
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .ignoreOtherParameters();

    m_circularBuffer->release_content(allocations2[0].m_data, allocations2[0].m_data_size);

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
}

// This test case is to test the use-case of partial allocation being written to disk due to fs alignment
// and then request got cancelled. In this case, disk file offset should be seek back to the size of partial allocation and didn't resulted into hole in disk file.

// Test case steps
// a. Assume aligment of 8 bytes.
// b. fragment size = 29 bytes.
// c. deliver partial fragment, let us say 19 bytes.
// d. Call flushToDisk(allow_unaligned_write = false). This would have written only 16 bytes to disk instead of 19 bytes.
// e. Cancel the download.
// f. expect seek of (-16) bytes.

TEST(CacheManager, cancelledEntryRewindsDiskOffsetWithAlignmentAndWithoutHole)
{
    uint8_t fsAlignment = 8;
    // make sure fragment size > alignment size (I.e 8 bytes).
    porting::string cancelledFrag("This little piggy stayed home");

    CircularBuffer::Allocation cancelledAllocation[2];

    // set the alignment to 8 bytes.
    m_fsAccessor->setAlignmentInBytes(fsAlignment);

    mock().strictOrder();

    // Create a cache manager instance
    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
    // Start a cache write
    porting::string url1 = "http://some.random.server.com/streams/video_bitrate/fragment01.mp4";
    m_CacheManager->StartCacheWrite(url1, 0);
    // Add all data for the transfer
    // Make sure we are storing data not aligned to alignment bytes.
    m_circularBuffer->store_content((const unsigned char *)cancelledFrag.substr(0, cancelledFrag.size()-10).c_str(), cancelledFrag.size()-10, cancelledAllocation);
    m_CacheManager->AddCacheEntry(cancelledAllocation[0]);

    expectSeekToEndOnWriteAfterRead();
    // Expect that the first transfer index and data are written to disk
    // First fragment data and part of the second fragment data will be written
    mock("fs").expectOneCall("write")
        .withParameter("size", ((cancelledFrag.size() - 10)))
        .withParameter("buffer", cancelledAllocation[0].m_data)
        .withParameter("file", m_testFileMap[VIDEO_DATA]);
    // Flush the cache contents to disk
    m_CacheManager->FlushToDisk();

    // Expect a seek on the data file to rewind data
    int64_t seekOffset = (-1 * (int64_t )((cancelledFrag.size() - 10) - ((cancelledFrag.size() - 10)%fsAlignment)));
    mock("fs").expectOneCall("seek")
        .withParameterOfType("int64_t", "offset", &seekOffset)
        .withParameter("mode", CacheFileSystemAccessor::WRITE_ORIGIN_CUR)
        .withParameter("file", m_testFileMap[VIDEO_DATA]);
    // expect tell to update the data file offset.
    mock("fs").expectOneCall("tell")
        .withParameter("file", m_testFileMap[VIDEO_DATA]);
    // expect set_size to update the file size.
    int64_t expIndexTruncate = 0;
    mock("fs").expectOneCall("truncate")
        .withParameter("file", m_testFileMap[VIDEO_DATA])
        .withParameterOfType("int64_t", "offset", &expIndexTruncate);

    // Flag the second write as being cancelled
    m_circularBuffer->release_content(cancelledAllocation[0].m_data, cancelledAllocation[0].m_data_size);
    m_CacheManager->EndCacheWrite(CacheManager::WRITE_CANCELLED);

    CHECK_TRUE(m_circularBuffer->is_empty());

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
}

// This test case is to test the use-case of partial allocation being written to disk due to fs alignment
// and then request got cancelled. In this case, disk file offset should be seek back to the size of partial allocation but resulted into hole 
// in disk file due to FS alignment.

// Test case steps
// a. Assume aligment of 16 bytes.
// b. fragment1 size = 35 bytes.
// c. fragment1 downloaded successfully.
// b. Cancelled fargment size = 29 bytes.
// e. Deliver partial fragment, let us say 19 bytes.
// f. Call flushToDisk(allow_unaligned_write = false). This would attempt to write (35 + 19 = 54 bytes) but will only write 48 bytes due to FS alignment.
// e. Cancel the download.
// f. expect seek of (-13) bytes as only 13 bytes of cancelled fragment were written to disk. But since FS seek takes care of FS alignment, it would create
//    a hole in disk file of 13 bytes. Next fragment should get written @ disk file offset - 48.
// g. fragment2 size = 16 bytes.
// h. fragment2 downloaded successfully.
// i. Call flushToDisk(allow_unaligned_write = false). This would flush fragment2 to disk.
// j. fragment2 should get flushed @ offset = 48.

TEST(CacheManager, cancelledEntryRewindsDiskOffsetWithAlignmentAndHole)
{
    uint32_t diskFileOffset = 0;
    porting::string frag1("This little piggy went to market !!");
    porting::string cancelledFrag("This little piggy stayed home");
    porting::string frag3("The little piggy");

    CircularBuffer::Allocation allocations1[2];
    CircularBuffer::Allocation allocations2[2];
    CircularBuffer::Allocation cancelledAllocation[2];
    CircularBuffer::Allocation allocations3[2];

    m_fsAccessor->setAlignmentInBytes(16);

    mock().strictOrder();

    // Create a cache manager instance
    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
    // Start a cache write
    porting::string url1 = "http://some.random.server.com/streams/video_bitrate/fragment01.mp4";
    m_CacheManager->StartCacheWrite(url1, 0);
    m_fsAccessor->addExpectedCacheIndexEntry(m_testFileMap[VIDEO_INDEX], url1, 0, frag1.size());
    // Add all data for the transfer
    m_circularBuffer->store_content((const unsigned char *)frag1.c_str(), frag1.size(), allocations1);
    m_CacheManager->AddCacheEntry(allocations1[0]);
    // Complete the cache write
    m_CacheManager->EndCacheWrite(CacheManager::WRITE_COMPLETE);
    // Start a second cache write
    porting::string url2 = "http://some.random.server.com/streams/video_bitrate/fragment02.mp4";
    m_CacheManager->StartCacheWrite(url2, 0);
    // Add some data for the transfer
    m_circularBuffer->store_content((const unsigned char *)cancelledFrag.substr(0, cancelledFrag.size()-10).c_str(), cancelledFrag.size()-10, allocations2);
    m_CacheManager->AddCacheEntry(allocations2[0]);
    // Flush the cache contents to disk
    expectSeekToEndOnWriteAfterRead();
    // Expect that the first transfer index and data are written to disk
    // First fragment data and part of the second fragment data will be written
    mock("fs").expectOneCall("write")
        .withParameter("size", frag1.size() + cancelledFrag.size() - 10)
        .withParameter("buffer", allocations1[0].m_data)
        .withParameter("file", m_testFileMap[VIDEO_DATA]);
    // First fragment cache entry will be written
    mock("fs").expectOneCall("write")
        .withParameter("size", CACHE_INDEX_ENTRY_LENGTH)
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .ignoreOtherParameters();

    m_CacheManager->FlushToDisk();
    // Add some more data for the second transfer
    m_circularBuffer->store_content((const unsigned char *)cancelledFrag.substr(cancelledFrag.size()-10, cancelledFrag.size()).c_str(), 10, cancelledAllocation);
    m_CacheManager->AddCacheEntry(cancelledAllocation[0]);
    // Expect a seek of 13 bytes on the data file to rewind data as only 13 bytes of cancelled fragment would have been written due to FS aligment.
    // (35+19=54). FS alignment = 16 bytes, number of bytes written to disk = 48 bytes (35 of fragment 1 + 13 bytes of cacelled fragment).
    int64_t seekOffset = (-1 * (int64_t )(13));
    mock("fs").expectOneCall("seek")
        .withParameterOfType("int64_t", "offset", &seekOffset)
        .withParameter("mode", CacheFileSystemAccessor::WRITE_ORIGIN_CUR)
        .withParameter("file", m_testFileMap[VIDEO_DATA]);

    // expect tell to update the data file offset.
    mock("fs").expectOneCall("tell")
        .withParameter("file", m_testFileMap[VIDEO_DATA]);

    // expect set_size to update the file size.
    int64_t expIndexTruncate = 48;
    mock("fs").expectOneCall("truncate")
        .withParameter("file", m_testFileMap[VIDEO_DATA])
        .withParameterOfType("int64_t", "offset", &expIndexTruncate);

    // Flag the second write as being cancelled
    m_circularBuffer->release_content(cancelledAllocation[0].m_data, cancelledAllocation[0].m_data_size);
    m_CacheManager->EndCacheWrite(CacheManager::WRITE_CANCELLED);
    // Expect that the circular buffer will be empty
    m_circularBuffer->release_content(allocations1[0].m_data, allocations1[0].m_data_size);
    m_circularBuffer->release_content(allocations2[0].m_data, allocations2[0].m_data_size);
    CHECK_TRUE(m_circularBuffer->is_empty());

    // next fragment should be written @ disk file offset 48.
    mock("fs").expectOneCall("tell")
        .withParameter("file", m_testFileMap[VIDEO_DATA]);
    diskFileOffset = m_fsAccessor->tell(m_testFileMap[VIDEO_DATA]);
    CHECK_EQUAL(48, diskFileOffset)

     // Start a third cache write
    porting::string url3 = "http://some.random.server.com/streams/video_bitrate/fragment03.mp4";
    m_CacheManager->StartCacheWrite(url3, 0);
    // expect cache entry @ diskFileOffset = 48.
    m_fsAccessor->addExpectedCacheIndexEntry(m_testFileMap[VIDEO_INDEX], url3, diskFileOffset, frag3.size());
    // Add some data for the transfer
    m_circularBuffer->store_content((const unsigned char *)frag3.c_str(), frag3.size(), allocations3);
    m_CacheManager->AddCacheEntry(allocations3[0]);
    // Flag the third write as being complete
    m_CacheManager->EndCacheWrite(CacheManager::WRITE_COMPLETE);
    // Expect that the third transfer index and data are written to disk
    // with the data of first and third transfers contiguous in the disk file.
    mock("fs").expectOneCall("write")
        .withParameter("size", frag3.size())
        .withParameter("buffer", allocations3[0].m_data)
        .withParameter("file", m_testFileMap[VIDEO_DATA]);
    mock("fs").expectOneCall("write")
        .withParameter("size", CACHE_INDEX_ENTRY_LENGTH)
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .ignoreOtherParameters();

    m_circularBuffer->release_content(allocations3[0].m_data, allocations3[0].m_data_size);

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
}


TEST(CacheManager, cancelledEntryRewindsDiskOffset)
{
    porting::string frag1("This little piggy went to market");
    porting::string cancelledFrag("This little piggy stayed home");
    porting::string frag3("This little piggy went \"wee wee wee\"");

    CircularBuffer::Allocation allocations1[2];
    CircularBuffer::Allocation allocations2[2];
    CircularBuffer::Allocation cancelledAllocation[2];
    CircularBuffer::Allocation allocations3[2];

    m_fsAccessor->setAlignmentInBytes(1);

    mock().strictOrder();

    // Create a cache manager instance
    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
    // Start a cache write
    porting::string url1 = "http://some.random.server.com/streams/video_bitrate/fragment01.mp4";
    m_CacheManager->StartCacheWrite(url1, 0);
    m_fsAccessor->addExpectedCacheIndexEntry(m_testFileMap[VIDEO_INDEX], url1, 0, frag1.size());
    // Add all data for the transfer
    m_circularBuffer->store_content((const unsigned char *)frag1.c_str(), frag1.size(), allocations1);
    m_CacheManager->AddCacheEntry(allocations1[0]);
    // Complete the cache write
    m_CacheManager->EndCacheWrite(CacheManager::WRITE_COMPLETE);
    // Start a second cache write
    porting::string url2 = "http://some.random.server.com/streams/video_bitrate/fragment02.mp4";
    m_CacheManager->StartCacheWrite(url2, 0);
    // Add some data for the transfer
    m_circularBuffer->store_content((const unsigned char *)cancelledFrag.substr(0, cancelledFrag.size()-10).c_str(), cancelledFrag.size()-10, allocations2);
    m_CacheManager->AddCacheEntry(allocations2[0]);
    // Flush the cache contents to disk
    expectSeekToEndOnWriteAfterRead();
    // Expect that the first transfer index and data are written to disk
    // First fragment data and part of the second fragment data will be written
    mock("fs").expectOneCall("write")
        .withParameter("size", frag1.size() + cancelledFrag.size() - 10)
        .withParameter("buffer", allocations1[0].m_data)
        .withParameter("file", m_testFileMap[VIDEO_DATA]);
    // First fragment cache entry will be written
    mock("fs").expectOneCall("write")
        .withParameter("size", CACHE_INDEX_ENTRY_LENGTH)
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .ignoreOtherParameters();

    m_CacheManager->FlushToDisk();
    // Add some more data for the second transfer
    m_circularBuffer->store_content((const unsigned char *)cancelledFrag.substr(cancelledFrag.size()-10, cancelledFrag.size()).c_str(), 10, cancelledAllocation);
    m_CacheManager->AddCacheEntry(cancelledAllocation[0]);
    // Expect a seek on the data file to rewind data
    int64_t seekOffset = (-1 * (int64_t )(cancelledFrag.size()-10));
    mock("fs").expectOneCall("seek")
        .withParameterOfType("int64_t", "offset", &seekOffset)
        .withParameter("mode", CacheFileSystemAccessor::WRITE_ORIGIN_CUR)
        .withParameter("file", m_testFileMap[VIDEO_DATA]);

    // expect tell to update the data file offset.
    mock("fs").expectOneCall("tell")
        .withParameter("file", m_testFileMap[VIDEO_DATA]);

    // expect set_size to update the file size.
    int64_t expIndexTruncate = frag1.size();
    mock("fs").expectOneCall("truncate")
        .withParameter("file", m_testFileMap[VIDEO_DATA])
        .withParameterOfType("int64_t", "offset", &expIndexTruncate);

    // Flag the second write as being cancelled
    m_circularBuffer->release_content(cancelledAllocation[0].m_data, cancelledAllocation[0].m_data_size);
    m_CacheManager->EndCacheWrite(CacheManager::WRITE_CANCELLED);
    // Expect that the circular buffer will be empty
    m_circularBuffer->release_content(allocations1[0].m_data, allocations1[0].m_data_size);
    m_circularBuffer->release_content(allocations2[0].m_data, allocations2[0].m_data_size);
    CHECK_TRUE(m_circularBuffer->is_empty());
    // Start a third cache write
    porting::string url3 = "http://some.random.server.com/streams/video_bitrate/fragment03.mp4";
    m_CacheManager->StartCacheWrite(url3, 0);

    m_fsAccessor->addExpectedCacheIndexEntry(m_testFileMap[VIDEO_INDEX], url3, frag1.size(), frag3.size());
    // Add some data for the transfer
    m_circularBuffer->store_content((const unsigned char *)frag3.c_str(), frag3.size(), allocations3);
    m_CacheManager->AddCacheEntry(allocations3[0]);
    // Flag the third write as being complete
    m_CacheManager->EndCacheWrite(CacheManager::WRITE_COMPLETE);
    // Expect that the third transfer index and data are written to disk
    // with the data of first and third transfers contiguous in the disk file.
    mock("fs").expectOneCall("write")
        .withParameter("size", frag3.size())
        .withParameter("buffer", allocations3[0].m_data)
        .withParameter("file", m_testFileMap[VIDEO_DATA]);
    mock("fs").expectOneCall("write")
        .withParameter("size", CACHE_INDEX_ENTRY_LENGTH)
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .ignoreOtherParameters();

    m_circularBuffer->release_content(allocations3[0].m_data, allocations3[0].m_data_size);

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
}

TEST(CacheManager, cancelledEntryRewindsDiskOffsetWithDiskSeekError)
{
    porting::string frag1("This little piggy went to market");
    porting::string cancelledFrag("This little piggy stayed home");
    porting::string frag3("This little piggy went \"wee wee wee\"");

    CircularBuffer::Allocation allocations1[2];
    CircularBuffer::Allocation allocations2[2];
    CircularBuffer::Allocation cancelledAllocation[2];
    CircularBuffer::Allocation allocations3[2];

    m_fsAccessor->setAlignmentInBytes(1);

    mock().strictOrder();

    // Create a cache manager instance
    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
    // Start a cache write
    porting::string url1 = "http://some.random.server.com/streams/video_bitrate/fragment01.mp4";
    m_CacheManager->StartCacheWrite(url1, 0);
    m_fsAccessor->addExpectedCacheIndexEntry(m_testFileMap[VIDEO_INDEX], url1, 0, frag1.size());
    // Add all data for the transfer
    m_circularBuffer->store_content((const unsigned char *)frag1.c_str(), frag1.size(), allocations1);
    m_CacheManager->AddCacheEntry(allocations1[0]);
    // Complete the cache write
    m_CacheManager->EndCacheWrite(CacheManager::WRITE_COMPLETE);
    // Start a second cache write
    porting::string url2 = "http://some.random.server.com/streams/video_bitrate/fragment02.mp4";
    m_CacheManager->StartCacheWrite(url2, 0);
    // Add some data for the transfer
    m_circularBuffer->store_content((const unsigned char *)cancelledFrag.substr(0, cancelledFrag.size()-10).c_str(), cancelledFrag.size()-10, allocations2);
    m_CacheManager->AddCacheEntry(allocations2[0]);
    // Flush the cache contents to disk
    expectSeekToEndOnWriteAfterRead();
    // Expect that the first transfer index and data are written to disk
    // First fragment data and part of the second fragment data will be written
    mock("fs").expectOneCall("write")
        .withParameter("size", frag1.size() + cancelledFrag.size() - 10)
        .withParameter("buffer", allocations1[0].m_data)
        .withParameter("file", m_testFileMap[VIDEO_DATA]);
    // First fragment cache entry will be written
    mock("fs").expectOneCall("write")
        .withParameter("size", CACHE_INDEX_ENTRY_LENGTH)
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .ignoreOtherParameters();

    m_CacheManager->FlushToDisk();
    // Add some more data for the second transfer
    m_circularBuffer->store_content((const unsigned char *)cancelledFrag.substr(cancelledFrag.size()-10, cancelledFrag.size()).c_str(), 10, cancelledAllocation);
    m_CacheManager->AddCacheEntry(cancelledAllocation[0]);
    // Expect a seek on the data file to rewind data
    int64_t seekOffset = (-1 * (int64_t )(cancelledFrag.size()-10));
    mock("fs").expectOneCall("seek")
        .withParameterOfType("int64_t", "offset", &seekOffset)
        .withParameter("mode", CacheFileSystemAccessor::WRITE_ORIGIN_CUR)
        .withParameter("file", m_testFileMap[VIDEO_DATA])
        .andReturnValue(-892);
    // Flag the second write as being cancelled
    m_circularBuffer->release_content(cancelledAllocation[0].m_data, cancelledAllocation[0].m_data_size);
    m_CacheManager->EndCacheWrite(CacheManager::WRITE_CANCELLED);

    CHECK_EQUAL(892, m_CacheManager->fsAccessorDiskError())
    // Expect that the circular buffer will be empty
    m_circularBuffer->release_content(allocations1[0].m_data, allocations1[0].m_data_size);
    m_circularBuffer->release_content(allocations2[0].m_data, allocations2[0].m_data_size);
    CHECK_TRUE(m_circularBuffer->is_empty());

    m_circularBuffer->release_content(allocations3[0].m_data, allocations3[0].m_data_size);

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
}

TEST(CacheManager, flushFragmentWithDiskError)
{
    porting::string fragment("This little piggy went to market");
    porting::string failed_frag("Further data that will fail a write to disk");

    CircularBuffer::Allocation allocations1[2];
    CircularBuffer::Allocation allocations2[2];

    m_fsAccessor->setAlignmentInBytes(1);

    mock().strictOrder();

    // Create a cache manager instance
    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
    // Start a cache write
    porting::string url1 = "http://some.random.server.com/streams/video_bitrate/fragment01.mp4";
    m_CacheManager->StartCacheWrite(url1, 0);
    m_fsAccessor->addExpectedCacheIndexEntry(m_testFileMap[VIDEO_INDEX], url1, 0, fragment.size());
    // Add all data for the transfer
    m_circularBuffer->store_content((const unsigned char *)fragment.c_str(), fragment.size(), allocations1);
    m_CacheManager->AddCacheEntry(allocations1[0]);
    // Complete the cache write
    m_CacheManager->EndCacheWrite(CacheManager::WRITE_COMPLETE);

    expectSeekToEndOnWriteAfterRead();

    mock("fs").expectOneCall("write")
        .withParameter("size", fragment.size())
        .withParameter("buffer", allocations1[0].m_data)
        .withParameter("file", m_testFileMap[VIDEO_DATA])
        .andReturnValue(-201); // make ->write() return error code

    uint32_t status = m_CacheManager->FlushToDisk();

    CHECK_FALSE(status == 0);

     m_CacheManager->EndCacheWrite(CacheManager::WRITE_CANCELLED);

     m_circularBuffer->release_content(allocations1[0].m_data, allocations1[0].m_data_size);

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);

    // Create a cache manager instance
    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
    // Start a cache write
    m_CacheManager->StartCacheWrite(url1, 0);
    // Add all data for the transfer
    m_circularBuffer->store_content((const unsigned char *)fragment.c_str(), fragment.size(), allocations2);
    m_CacheManager->AddCacheEntry(allocations2[0]);
    // Complete the cache write
    m_CacheManager->EndCacheWrite(CacheManager::WRITE_COMPLETE);

    expectSeekToEndOnWriteAfterRead();

    mock("fs").expectOneCall("write")
        .withParameter("size", fragment.size())
        .withParameter("buffer", allocations2[0].m_data)
        .withParameter("file", m_testFileMap[VIDEO_DATA]);

    mock("fs").expectOneCall("write")
        .withParameter("size", CACHE_INDEX_ENTRY_LENGTH)
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .ignoreOtherParameters()
        .andReturnValue(-688); // make ->write() return error code

    status = m_CacheManager->FlushToDisk();

    CHECK_EQUAL(status, 688);

    status = m_CacheManager->fsAccessorDiskError();

    CHECK_EQUAL(status, 688);

    m_CacheManager->EndCacheWrite(CacheManager::WRITE_CANCELLED);

    m_circularBuffer->release_content(allocations2[0].m_data, allocations2[0].m_data_size);

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
}

TEST(CacheManager, writeWrapUp)
{
    porting::string frag1("AAAAA");            // 5 bytes
    porting::string frag2("BBBBBBBBBB");       // 10 bytes
    porting::string frag3("CCCCCDDDDDDDDDD");  // 15 bytes

    CircularBuffer::Allocation allocations1[2];
    CircularBuffer::Allocation allocations2[2];
    CircularBuffer::Allocation allocations3[2];

    m_fsAccessor->setAlignmentInBytes(10);

    mock().strictOrder();

    // Create a cache manager instance with a titchy buffer
    m_bufferSize = 20;

    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);

    //
    // Complete download of a 1'st fragment.
    //
    porting::string url1 = "http://some.random.server.com/streams/video_bitrate/fragment01.mp4";
    m_CacheManager->StartCacheWrite(url1, 0);
    // Log our expected index file entry with the fsAccessor
    m_fsAccessor->addExpectedCacheIndexEntry(m_testFileMap[VIDEO_INDEX], url1, 0, frag1.size());
    // Push some data to the circular buffer - not quite enough to
    // fill it yet though.
    m_circularBuffer->store_content((const unsigned char *)frag1.c_str(), frag1.size(), allocations1);
    m_CacheManager->AddCacheEntry(allocations1[0]);

    m_CacheManager->EndCacheWrite(CacheManager::WRITE_COMPLETE);

    //
    // Start download of a 2'nd fragment - in progress
    //
    porting::string url2 = "http://some.random.server.com/streams/video_bitrate/fragment002.mp4";
    m_CacheManager->StartCacheWrite(url2, 0);
    // Log our expected index file entry with the fsAccessor
    m_fsAccessor->addExpectedCacheIndexEntry(m_testFileMap[VIDEO_INDEX], url2, frag1.size(), frag2.size());
    // Push some data to the circular buffer - not quite enough to
    // fill it yet though.
    m_circularBuffer->store_content((const unsigned char *)frag2.c_str(), frag2.size(), allocations2);
    m_CacheManager->AddCacheEntry(allocations2[0]);

    //
    // Flush data from circular buffer to the disk.
    //
    // Circullar buffer content (15 bytes):
    //     [A A A A A B B B B B B B B B B _ _ _ _ _]
    //
    // Alignment is 10, so expect just 10 bytes to be written. Remaining 5 will stay in the buffer. After write the buffer will look as follow:
    //     [_ _ _ _ _ _ _ _ _ _ B B B B B _ _ _ _ _]
    //
    expectSeekToEndOnWriteAfterRead();

    mock("fs").expectOneCall("write")
        .withParameter("size", 15)
        .withParameter("buffer", allocations1[0].m_data)
        .withParameter("file", m_testFileMap[VIDEO_DATA]);

    mock("fs").expectOneCall("write")
        .withParameter("size", CACHE_INDEX_ENTRY_LENGTH)
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .ignoreOtherParameters();

    m_circularBuffer->release_content(allocations1[0].m_data, allocations1[0].m_data_size);
    m_CacheManager->FlushToDisk();
    CHECK_TRUE(m_circularBuffer->signal_availability((m_bufferSize - frag2.size()), NULL, NULL));

    //
    // Mark 2'nd fragment as completed and download 3'rd fragment.
    //
    m_CacheManager->EndCacheWrite(CacheManager::WRITE_COMPLETE);

    porting::string url3 = "http://some.random.server.com/streams/video_bitrate/fragment0003.mp4";
    m_CacheManager->StartCacheWrite(url3, 0);
    // Log our expected index file entry with the fsAccessor
    m_fsAccessor->addExpectedCacheIndexEntry(m_testFileMap[VIDEO_INDEX], url3, (frag1.size() + frag2.size()), frag3.size());
    // Push some data to the circular buffer - not quite enough to
    // fill it yet though.
    m_circularBuffer->store_content((const unsigned char *)frag3.c_str(), frag3.size(), allocations3);
    m_CacheManager->AddCacheEntry(allocations3[0]);
    m_CacheManager->AddCacheEntry(allocations3[1]);
    m_CacheManager->EndCacheWrite(CacheManager::WRITE_COMPLETE);

    //
    // Flush data from circular buffer to the disk.
    //
    // Circullar buffer content (20 bytes):
    //     [D D D D D D D D D D B B B B B C C C C C]
    //
    // Alignment is 10, so expect 20 bytes to be written.
    //
    mock("fs").expectOneCall("write")
        .withParameter("size", 10)
        .withParameter("buffer", allocations2[0].m_data + 5)
        .withParameter("file", m_testFileMap[VIDEO_DATA]);

    mock("fs").expectOneCall("write")
        .withParameter("size", CACHE_INDEX_ENTRY_LENGTH)
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .ignoreOtherParameters();

    mock("fs").expectOneCall("write")
        .withParameter("size", 10)
        .withParameter("buffer", allocations3[1].m_data)
        .withParameter("file", m_testFileMap[VIDEO_DATA]);

    mock("fs").expectOneCall("write")
        .withParameter("size", CACHE_INDEX_ENTRY_LENGTH)
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .ignoreOtherParameters();

    m_CacheManager->FlushToDisk();

    m_circularBuffer->release_content(allocations2[0].m_data, allocations2[0].m_data_size);
    m_circularBuffer->release_content(allocations3[0].m_data, allocations3[0].m_data_size);
    m_circularBuffer->release_content(allocations3[1].m_data, allocations3[1].m_data_size);

    CHECK_TRUE(m_circularBuffer->signal_availability((m_bufferSize), NULL, NULL));
    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
}

TEST(CacheManager, splitAllocationWhenWritingToDiskToEnsureRequiredAlignment)
{
    porting::string frag1_portion1("AAAAAA");   // 6
    porting::string frag1_portion2("BBBBB");    // 5
    porting::string frag1_portion3("CC");       // 2
    porting::string frag1_portion4("DDD");      // 3
    porting::string frag1_portion5("EEEEEEEE"); // 8

    CircularBuffer::Allocation allocations1[2];
    CircularBuffer::Allocation allocations2[2];
    CircularBuffer::Allocation allocations3[2];
    CircularBuffer::Allocation allocations4[2];
    CircularBuffer::Allocation allocations5[2];

    m_fsAccessor->setAlignmentInBytes(8);

    mock().strictOrder();

    // Create a cache manager instance with a titchy buffer
    m_bufferSize = frag1_portion1.size() + frag1_portion2.size() + frag1_portion3.size() + frag1_portion4.size();

    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);

    //
    // Start download of a 1'st fragment.
    //
    porting::string url1 = "http://some.random.server.com/streams/video_bitrate/fragment01.mp4";
    m_CacheManager->StartCacheWrite(url1, 0);
    // Log our expected index file entry with the fsAccessor
    m_fsAccessor->addExpectedCacheIndexEntry(m_testFileMap[VIDEO_INDEX], url1, 0, frag1_portion1.size() + frag1_portion2.size() + frag1_portion3.size() + frag1_portion4.size() + frag1_portion5.size());
    // Push some data to the circular buffer
    m_circularBuffer->store_content((const unsigned char *)frag1_portion1.c_str(), frag1_portion1.size(), allocations1);
    m_CacheManager->AddCacheEntry(allocations1[0]);

    m_circularBuffer->store_content((const unsigned char *)frag1_portion2.c_str(), frag1_portion2.size(), allocations2);
    m_CacheManager->AddCacheEntry(allocations2[0]);

    m_circularBuffer->store_content((const unsigned char *)frag1_portion3.c_str(), frag1_portion3.size(), allocations3);
    m_CacheManager->AddCacheEntry(allocations3[0]);

    //
    // Flush data from circular buffer to the disk.
    //
    // Circullar buffer content (16 bytes):
    //     [A A A A A A B B B B B C C _ _ _]
    //
    // Alignment is 8. Expect 8 bytes to be written to the disk (A A A A A A B B), but only 6 bytes should be released in the circulat buffer.
    // - 1'st fragment: Fully written to the disk, allocation is expected to be released.
    // - 2'nd fragment: Partially written to the disk, allocation cannot be released.
    // - 3'rd fragment: No data written, stays in the circular buffer.
    //
    // Buffer after flush:
    //     [_ _ _ _ _ _ B B B B B C C _ _ _]
    //
    expectSeekToEndOnWriteAfterRead();

    mock("fs").expectOneCall("write")
        .withParameter("size", 13)
        .withParameter("buffer", allocations1[0].m_data)
        .withParameter("file", m_testFileMap[VIDEO_DATA]);

    // Simulate release of first fragment from ABR (so we can check the cache manager also releases
    // the allocation when it has been delivered)
    m_circularBuffer->release_content(allocations1[0].m_data, allocations1[0].m_data_size);
    m_circularBuffer->release_content(allocations2[0].m_data, allocations2[0].m_data_size);
    m_CacheManager->FlushToDisk();
    CHECK_TRUE(m_circularBuffer->signal_availability((m_bufferSize - frag1_portion2.size() - frag1_portion3.size()), NULL, NULL));

    //
    // More data gets downloaded.
    //
    // Circullar buffer content (16 bytes):
    //     [_ _ _ _ _ _ B B B B B C C D D D]
    //
    // Alignment is 8, so expect 8 bytes to be written. After write the buffer should be empty.
    //
    m_circularBuffer->store_content((const unsigned char *)frag1_portion4.c_str(), frag1_portion4.size(), allocations4);
    m_CacheManager->AddCacheEntry(allocations4[0]);

    // Simulate release of the rest of the fragments
    m_circularBuffer->release_content(allocations3[0].m_data, allocations3[0].m_data_size);
    m_circularBuffer->release_content(allocations4[0].m_data, allocations4[0].m_data_size);

    mock("fs").expectOneCall("write")
        .withParameter("size", 8)
        .withParameter("buffer", allocations2[0].m_data + 2)
        .withParameter("file", m_testFileMap[VIDEO_DATA]);
    m_CacheManager->FlushToDisk();
    CHECK_TRUE(m_circularBuffer->signal_availability(m_bufferSize, NULL, NULL));

    //
    // More data gets downloaded.
    //
    // Circullar buffer content (16 bytes):
    //     [E E E E E E E E _ _ _ _ _ _ _ _]
    //
    // Alignment is 8, so expect 8 bytes to be written. After write the buffer should be empty.
    //

    m_circularBuffer->store_content((const unsigned char *)frag1_portion5.c_str(), frag1_portion5.size(), allocations5);
    m_CacheManager->AddCacheEntry(allocations5[0]);
    // Simulate release of the rest of the fragments
    m_circularBuffer->release_content(allocations5[0].m_data, allocations5[0].m_data_size);

    mock("fs").expectOneCall("write")
        .withParameter("size", 8)
        .withParameter("buffer", allocations1[0].m_data)
        .withParameter("file", m_testFileMap[VIDEO_DATA]);
    m_CacheManager->FlushToDisk();
    CHECK_TRUE(m_circularBuffer->signal_availability(m_bufferSize, NULL, NULL));

    //
    // Complete download and expect index entry to be written.
    //
    m_CacheManager->EndCacheWrite(CacheManager::WRITE_COMPLETE);

    mock("fs").expectOneCall("write")
        .withParameter("size", CACHE_INDEX_ENTRY_LENGTH)
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .ignoreOtherParameters();

    CHECK_TRUE(m_circularBuffer->signal_availability(m_bufferSize, NULL, NULL));

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
}

TEST(CacheManager, writeToDiskLastEntryStartedButNoAllocationsAdded)
{
    porting::string frag1("Complete fragment");

    CircularBuffer::Allocation allocations1[2];

    m_fsAccessor->setAlignmentInBytes(1);

    m_bufferSize = 2 * frag1.size();

    // Create a cache manager instance
    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);

    //
    // Download 1'st fragment
    //
    porting::string url1 = "http://some.random.server.com/streams/video_bitrate/fragment01.mp4";
    m_CacheManager->StartCacheWrite(url1, 0);
    m_circularBuffer->store_content((const unsigned char *)frag1.c_str(), frag1.size(), allocations1);
    m_CacheManager->AddCacheEntry(allocations1[0]);
    // Simulate release of the rest of the fragments
    m_circularBuffer->release_content(allocations1[0].m_data, allocations1[0].m_data_size);
    m_CacheManager->EndCacheWrite(CacheManager::WRITE_COMPLETE);

    //
    // Start download of 2'nd fragment (no data downloaded)
    //
    porting::string url2 = "http://some.random.server.com/streams/video_bitrate/fragment002.mp4";
    m_CacheManager->StartCacheWrite(url2, 0);


    //
    // Flush to disk. Expect first entry to be written to the disk.
    //
    mock().strictOrder();

    expectSeekToEndOnWriteAfterRead();

    mock("fs").expectOneCall("write")
        .withParameter("size", frag1.size())
        .withParameter("buffer", allocations1[0].m_data)
        .withParameter("file", m_testFileMap[VIDEO_DATA]);

    m_fsAccessor->addExpectedCacheIndexEntry(m_testFileMap[VIDEO_INDEX], url1, 0, frag1.size());
    mock("fs").expectOneCall("write")
        .withParameter("size", CACHE_INDEX_ENTRY_LENGTH)
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .ignoreOtherParameters();

    m_CacheManager->FlushToDisk();
    CHECK_TRUE(m_circularBuffer->signal_availability(m_bufferSize, NULL, NULL));

    //
    // Cleanup. Cancel 2'nd entry, so it can be removed from the list.
    //
    m_CacheManager->EndCacheWrite(CacheManager::WRITE_CANCELLED);

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
}

TEST(CacheManager, queryForFragmentThatIsNotPresentInIndex)
{
    mock("fs").strictOrder();

    porting::string index1("http://some.server/an/asset/file1.mp4");
    porting::string index2("http://some.server/an/asset/thisisfile2.mp4");
    porting::string index3("http://some.server/an/asset/herecomesfile3.mp4");

    m_fsAccessor->addCurrentCacheIndexEntry(m_testFileMap[VIDEO_INDEX], index1, 0, 1000);
    m_cachedUrls.push_back(index1);
    m_fsAccessor->addCurrentCacheIndexEntry(m_testFileMap[VIDEO_INDEX], index2, 1000, 500);
    m_cachedUrls.push_back(index2);
    m_fsAccessor->addCurrentCacheIndexEntry(m_testFileMap[VIDEO_INDEX], index3, 1500, 250);
    m_cachedUrls.push_back(index3);

    unsigned char fileContents1[1750];

    int fileSize = 0;
    porting::string data("This is some dummy data");
    while (fileSize <= 1750) {
        memcpy(&fileContents1[fileSize], data.c_str(), porting::min(data.size(), static_cast<size_t>(1750-fileSize)) );
        fileSize += data.size();
    }
    m_fsAccessor->setFileContents(m_testFileMap[VIDEO_DATA], fileContents1, sizeof(fileContents1));

    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);

    // Expect that we will access the whole of the index file searching
    // for the entry (going sequentially from start to end)
    expectIndexRead(FROM_START);
    // Another read to try and do "forwards leftovers"
    expectIndexRead();
    // Seek backwards to try and do "backwards leftovers"
    expectIndexRead(BACKWARDS_IN_FIRST_BLOCK);
    // Go back to the start, read the first block up to the end of file
    expectIndexRead(FROM_START);
    expectIndexRead();

    CHECK_FALSE(m_CacheManager->CacheRead("this string is not present in the index", 0, 0));

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
}

static size_t writeCallbackAddingToCache(char* data, size_t size, size_t nmemb, void* outstream)
{
    CircularBuffer::Allocation allocations[2];

    memset(allocations, 0, sizeof(allocations));

    testInstance->m_circularBuffer->store_content((unsigned char *)data, size * nmemb, allocations);


    // Free the data pointer on the cache manager
    return mock().actualCall("writeCallback")
        .withParameter("data", reinterpret_cast<unsigned char *>(data), size * nmemb)
        .withParameter("size", size)
        .withParameter("nmemb", nmemb)
        .returnIntValueOrDefault(size*nmemb);
}

static size_t writeCallback(char* data, size_t size, size_t nmemb, void* outstream)
{

    // Free the data pointer on the cache manager
    return mock().actualCall("writeCallback")
        .withParameter("data", reinterpret_cast<unsigned char *>(data), size * nmemb)
        .withParameter("size", size)
        .withParameter("nmemb", nmemb)
        .returnIntValueOrDefault(size*nmemb);
}


static size_t headerCallback(const char *ptr, size_t size, size_t nmemb, void *outstream)
{
    return mock().actualCall("headerCallback")
        .withStringParameter("ptr", ptr)
        .withParameter("size", size)
        .withParameter("nmemb", nmemb)
        .returnIntValueOrDefault(size*nmemb);
}

static void notificationCallback(HTTP_API_Handle_t *sessionHandle,
        HTTP_API_ASYNC_Event_t event,
        SYSTEM_STATUS status,
        void *userData)
{
    sessionHandle = NULL;
    mock().actualCall("notificationCallback")
        .withParameter("event", event)
        .withParameter("status", status);
}



TEST(CacheManager, deliverDataForFragmentPresentInIndex)
{
    porting::string index1("http://some.server/an/asset/file1.mp4");

    m_fsAccessor->addCurrentCacheIndexEntry(m_testFileMap[VIDEO_INDEX], index1, 0, 1000);
    m_cachedUrls.push_back(index1);

    m_bufferSize = 768;

    uint32_t fsAlignment = 256;
    m_fsAccessor->setAlignmentInBytes(fsAlignment);

    unsigned char fileContents1[1000];

    int fileSize = 0;
    porting::string data("This is some dummy data");
    while (fileSize <= 1000) {
        memcpy(&fileContents1[fileSize], data.c_str(), porting::min(data.size(), static_cast<size_t>(1000-fileSize)) );
        fileSize += data.size();
    }
    m_fsAccessor->setFileContents(m_testFileMap[VIDEO_DATA], fileContents1, sizeof(fileContents1));

    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO, false);

    // Register callbacks for the CacheManager instance to deliver data to.

    CacheManager::CACHE_MGR_HTTP_CALLBACKS cacheCallbacks;

    cacheCallbacks.notificationCallback = notificationCallback;
    cacheCallbacks.headerCallback = headerCallback;
    cacheCallbacks.writeCallback = writeCallback;

    m_CacheManager->RegisterHttpCallbacks(&cacheCallbacks);

    mock().strictOrder();

    // CacheManager will check that the entry exists in the index file.
    expectIndexRead(FROM_START);

    CHECK_TRUE(m_CacheManager->CacheRead(index1, 0, 0));
    LONGS_EQUAL(1, SYSTEMITC_API_PostEvent_fake.call_count);

    // CacheManager will send a header callback;
    porting::string expectedHeader1("Content-Length:1000");
    porting::string expectedHeader2("\r\n");
    mock().expectOneCall("headerCallback")
        .withStringParameter("ptr", expectedHeader1.c_str())
        .withParameter("size", expectedHeader1.size())
        .withParameter("nmemb", 1);
    mock().expectOneCall("headerCallback")
        .withStringParameter("ptr", expectedHeader2.c_str())
        .withParameter("size", expectedHeader2.size())
        .withParameter("nmemb", 1);
    // CacheManager will seek to the start of the fragment in the data file
    int64_t expOffset = 0LL;
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_testFileMap[VIDEO_DATA])
        .withParameterOfType("int64_t", "offset", &expOffset)
        .withParameter("mode", CacheFileSystemAccessor::READ_ORIGIN_BEGIN);
    // Expect data to be read in multiples of FS quantum and in blocks of size
    // less than the available space in the circular buffer.
    // Data block size is 1000, so if we say the FS quantum is 256 bytes and cache size is
    // 768 bytes then we should have two write callbacks (and will have to free cache
    // data in between in order to signal space is available).
    // CacheManager creates an internal buffer that is 32kB in size for reading from cache
    expectDataDelivery(&fileContents1[0], 768, fsAlignment);
    expectDataDelivery(&fileContents1[768], 232, fsAlignment);
    // Expect an end of transfer notification at the end of transfer
    mock().expectOneCall("notificationCallback")
        .withParameter("event", HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED)
        .withParameter("status", HTTP_API_E_OK);

    // Simulate worker thread calling in to CacheManager to deliver the data
    m_CacheManager->DeliverDataFromCache(m_xferId);

    // Another read is required as the data is larger than the circular buffer size
    LONGS_EQUAL(2, SYSTEMITC_API_PostEvent_fake.call_count);
    m_CacheManager->DeliverDataFromCache(m_xferId);

    // Check that we don't get any callbacks when the attempt to read an asset that
    // is not present in the cache.
    CHECK_EQUAL(0, HTTP_API_GetInfo_fake.call_count);

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
}

TEST(CacheManager, dataDeliveryFailsDueToReadFailure)
{
    porting::string index1("http://some.server/an/asset/file1.mp4");

    m_fsAccessor->addCurrentCacheIndexEntry(m_testFileMap[VIDEO_INDEX], index1, 0, 1000);
    m_cachedUrls.push_back(index1);

    m_bufferSize = 768;

    uint32_t fsAlignment = 256;
    m_fsAccessor->setAlignmentInBytes(fsAlignment);

    unsigned char fileContents1[1000];

    int fileSize = 0;
    porting::string data("This is some dummy data");
    while (fileSize <= 1000) {
        memcpy(&fileContents1[fileSize], data.c_str(), porting::min(data.size(), static_cast<size_t>(1000-fileSize)) );
        fileSize += data.size();
    }
    m_fsAccessor->setFileContents(m_testFileMap[VIDEO_DATA], fileContents1, sizeof(fileContents1));


    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO, false);

    // Register callbacks for the CacheManager instance to deliver data to.

    CacheManager::CACHE_MGR_HTTP_CALLBACKS cacheCallbacks;

    cacheCallbacks.notificationCallback = notificationCallback;
    cacheCallbacks.headerCallback = headerCallback;
    cacheCallbacks.writeCallback = writeCallback;

    m_CacheManager->RegisterHttpCallbacks(&cacheCallbacks);

    mock().strictOrder();

    // CacheManager will check that the entry exists in the index file.
    expectIndexRead(FROM_START);

    CHECK_TRUE(m_CacheManager->CacheRead(index1, 0, 0));
    LONGS_EQUAL(1, SYSTEMITC_API_PostEvent_fake.call_count);

    // CacheManager will send a header callback;
    porting::string expectedHeader1("Content-Length:1000");
    porting::string expectedHeader2("\r\n");
    mock().expectOneCall("headerCallback")
        .withStringParameter("ptr", expectedHeader1.c_str())
        .withParameter("size", expectedHeader1.size())
        .withParameter("nmemb", 1);
    mock().expectOneCall("headerCallback")
        .withStringParameter("ptr", expectedHeader2.c_str())
        .withParameter("size", expectedHeader2.size())
        .withParameter("nmemb", 1);
    // CacheManager will seek to the start of the fragment in the data file
    int64_t expOffset = 0LL;
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_testFileMap[VIDEO_DATA])
        .withParameterOfType("int64_t", "offset", &expOffset)
        .withParameter("mode", CacheFileSystemAccessor::READ_ORIGIN_BEGIN);

    // Expect read failure
    mock("fs").expectOneCall("read")
        .withParameter("file", m_testFileMap[VIDEO_DATA])
        .withParameter("size", 768)
        .andReturnValue(-301);

    // Expect error notification
    mock().expectOneCall("notificationCallback")
        .withParameter("event", HTTP_API_ASYNC_EVENT_ERROR)
        .withParameter("status", HTTP_API_E_WRITE_ERROR);

    // Simulate worker thread calling in to CacheManager to deliver the data
    m_CacheManager->DeliverDataFromCache(m_xferId);

    uint32_t open_error = m_CacheManager->fsAccessorDiskError();
    CHECK_EQUAL(open_error, 301);

    // Simulate worker thread calling in to CacheManager to deliver the data
    m_CacheManager->DeliverDataFromCache(m_xferId);

    // Another read is required as the data is larger than the circular buffer size
    LONGS_EQUAL(1, SYSTEMITC_API_PostEvent_fake.call_count);
    m_CacheManager->DeliverDataFromCache(m_xferId);

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
}

TEST(CacheManager, dataDeliveryFailsDueToSeekFailure)
{
    porting::string index1("http://some.server/an/asset/file1.mp4");

    m_fsAccessor->addCurrentCacheIndexEntry(m_testFileMap[VIDEO_INDEX], index1, 0, 1000);
    m_cachedUrls.push_back(index1);

    m_bufferSize = 768;

    uint32_t fsAlignment = 256;
    m_fsAccessor->setAlignmentInBytes(fsAlignment);

    unsigned char fileContents1[1000];

    int fileSize = 0;
    porting::string data("This is some dummy data");
    while (fileSize <= 1000) {
        memcpy(&fileContents1[fileSize], data.c_str(), porting::min(data.size(), static_cast<size_t>(1000-fileSize)) );
        fileSize += data.size();
    }
    m_fsAccessor->setFileContents(m_testFileMap[VIDEO_DATA], fileContents1, sizeof(fileContents1));

    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO, false);

    // Register callbacks for the CacheManager instance to deliver data to.

    CacheManager::CACHE_MGR_HTTP_CALLBACKS cacheCallbacks;

    cacheCallbacks.notificationCallback = notificationCallback;
    cacheCallbacks.headerCallback = headerCallback;
    cacheCallbacks.writeCallback = writeCallback;

    m_CacheManager->RegisterHttpCallbacks(&cacheCallbacks);

    mock().strictOrder();

    // CacheManager will check that the entry exists in the index file.
    expectIndexRead(FROM_START);

    CHECK_TRUE(m_CacheManager->CacheRead(index1, 0, 0));
    LONGS_EQUAL(1, SYSTEMITC_API_PostEvent_fake.call_count);

    // CacheManager will send a header callback;
    porting::string expectedHeader1("Content-Length:1000");
    porting::string expectedHeader2("\r\n");
    mock().expectOneCall("headerCallback")
        .withStringParameter("ptr", expectedHeader1.c_str())
        .withParameter("size", expectedHeader1.size())
        .withParameter("nmemb", 1);
    mock().expectOneCall("headerCallback")
        .withStringParameter("ptr", expectedHeader2.c_str())
        .withParameter("size", expectedHeader2.size())
        .withParameter("nmemb", 1);
    // CacheManager will seek to the start of the fragment in the data file
    int64_t expOffset = 0LL;
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_testFileMap[VIDEO_DATA])
        .withParameterOfType("int64_t", "offset", &expOffset)
        .withParameter("mode", CacheFileSystemAccessor::READ_ORIGIN_BEGIN)
        .andReturnValue(-101);

    // Expect an end of transfer notification at the end of transfer
    mock().expectOneCall("notificationCallback")
        .withParameter("event", HTTP_API_ASYNC_EVENT_ERROR)
        .withParameter("status", HTTP_API_E_WRITE_ERROR);

    // Simulate worker thread calling in to CacheManager to deliver the data
    m_CacheManager->DeliverDataFromCache(m_xferId);

    uint32_t open_error = m_CacheManager->fsAccessorDiskError();
    CHECK_EQUAL(open_error, 101);

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
}


// This test is to check the below use-case.
// 1. Box got rebooted while flush to disk was in progress.
// 2. Box was rebooted with partially written data but no corresponding index entry.
// 3. Further writes to cache should happen at sector boundary.

TEST(CacheManager, rebootWithPartiallyWrittenDataAndNoEntryInIndexFileAndThenStoreFragment)
{
    uint32_t fsAlignment = 256;
    unsigned char fileContents1[1024];
    unsigned char test_data[600];
    porting::string index1("http://some.server/asset/file1.mp4");

    m_fsAccessor->setAlignmentInBytes(fsAlignment);

    // Write dummy data to simulate the use-case reboot while writing the data to disk.
    m_fsAccessor->setFileContents(m_testFileMap[VIDEO_DATA], test_data, sizeof(test_data));

    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);

    // We have partial data of 600 bytes so the next fragment write should happen at an offset of 768 (mulitple of 256 bytes)
    m_fsAccessor->addExpectedCacheIndexEntry(m_testFileMap[VIDEO_INDEX], index1, 768, 256);

    // CacheManager will check that the entry exists in the index file.
    expectIndexRead(FROM_START);

    // issue downlad request for file1.mp4.
    CHECK_FALSE(m_CacheManager->CacheRead(index1, 0, 0));

    // Start cache write for the new entry
    m_CacheManager->StartCacheWrite(index1, 0);

    CircularBuffer::Allocation allocations1[2];
    memset(&fileContents1[768], 0xAA, 256);
    m_circularBuffer->store_content((const unsigned char *)&fileContents1[768], 256, allocations1);
    m_CacheManager->AddCacheEntry(allocations1[0]);

    m_CacheManager->EndCacheWrite(CacheManager::WRITE_COMPLETE);

    m_circularBuffer->release_content(allocations1[0].m_data, allocations1[0].m_data_size);

    mock("fs").expectOneCall("write")
        .withParameter("size", CACHE_INDEX_ENTRY_LENGTH)
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .ignoreOtherParameters();

    mock("fs").expectOneCall("write")
        .withParameter("size", 256)
        .withParameter("file", m_testFileMap[VIDEO_DATA])
        .ignoreOtherParameters();

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);

    // Check the expectations here for things like locals that contain offsets that will go out
    // of scope when we exit the test method
    mock().checkExpectations();
}

// This test is to ensure that fragment start offset = previous fragment start offset + previous segment size.
TEST(CacheManager, validateFragmentStartOffsetWhileWritingDataToDisk)
{
    porting::string index1("http://some.server/an/asset/file1.mp4");
    porting::string index2("http://some.server/an/asset/thisisfile2.mp4");
    porting::string index3("http://some.server/an/asset/herecomesfile3.mp4");

    uint32_t fsAlignment = 256;
    m_fsAccessor->setAlignmentInBytes(fsAlignment);
    unsigned char fileContents1[1750];

    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);

    // CacheManager will check that the entry exists in the index file.
    expectIndexRead(FROM_START);

    // issue download request for file1.mp4.
    CHECK_FALSE(m_CacheManager->CacheRead(index1, 0, 0));

    // Start cache write for the new entry
    m_CacheManager->StartCacheWrite(index1, 0);

    // Assume fragment file1.mp4 size is 700 bytes. Expect an entry with fragment start offset (0) and size (700).
    m_fsAccessor->addExpectedCacheIndexEntry(m_testFileMap[VIDEO_INDEX], index1, 0, 700);

    CircularBuffer::Allocation allocations1[2];
    memset(&fileContents1[0], 0xAA, 700);
    m_circularBuffer->store_content((const unsigned char *)&fileContents1[0], 700, allocations1);
    m_CacheManager->AddCacheEntry(allocations1[0]);

    m_CacheManager->EndCacheWrite(CacheManager::WRITE_COMPLETE);

    // CacheManager will check that the entry exists in the index file.
    expectIndexRead(FROM_START);

    // issue downlad request for thisisfile2.mp4.
    CHECK_FALSE(m_CacheManager->CacheRead(index2, 0, 0));

    // Start cache write for the new entry
    m_CacheManager->StartCacheWrite(index2, 0);

    // Assume fragment thisfile2.mp4 size is 700 bytes. Expect an entry with fragment start offset (700) and size (700).
    m_fsAccessor->addExpectedCacheIndexEntry(m_testFileMap[VIDEO_INDEX], index2, 700, 700);

    CircularBuffer::Allocation allocations2[2];

    //received chunk of 324 bytes.
    memset(&fileContents1[700], 0xBB, 324);
    m_circularBuffer->store_content((const unsigned char *)&fileContents1[700], 324, allocations2);
    m_CacheManager->AddCacheEntry(allocations2[0]);

    expectSeekToEndOnWriteAfterRead();

    mock("fs").expectOneCall("write")
        .withParameter("size", 1024)
        .withParameter("buffer", allocations1[0].m_data)
        .withParameter("file", m_testFileMap[VIDEO_DATA]);

    mock("fs").expectOneCall("write")
        .withParameter("size", CACHE_INDEX_ENTRY_LENGTH)
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .ignoreOtherParameters();

    //not enough space in the circular buffer, flush the data to disk. This should write 1024 bytes of data to disk.
    m_CacheManager->FlushToDisk(false);

    //release circular buffer allocations.
    m_circularBuffer->release_content(allocations1[0].m_data, allocations1[0].m_data_size);
    m_circularBuffer->release_content(allocations2[0].m_data, allocations1[0].m_data_size);

    //received remaining 376 bytes of fragment thisfile2.mp4.
    memset(&fileContents1[1024], 0xCC, 376);
    m_circularBuffer->store_content((const unsigned char *)&fileContents1[1024], 376, allocations1);
    m_CacheManager->AddCacheEntry(allocations1[0]);

    m_CacheManager->EndCacheWrite(CacheManager::WRITE_COMPLETE);

    // CacheManager will check that the entry exists in the index file.
    expectIndexRead(FROM_START);

    // issue downlad request for herecomesfile3.mp4.
    CHECK_FALSE(m_CacheManager->CacheRead(index3, 0, 0));
    m_cacheInReadMode = true;

    mock().checkExpectations();

    // Start cache write for the new entry
    m_CacheManager->StartCacheWrite(index3, 0);

    // Assume fragment herecomesfile3.mp4 size is 350 bytes. Expect an entry with fragment start offset (1400) and size (350).
    m_fsAccessor->addExpectedCacheIndexEntry(m_testFileMap[VIDEO_INDEX], index3, 1400, 350);

    //received chunk of 350 bytes.
    memset(&fileContents1[1400], 0xDD, 350);
    m_circularBuffer->store_content((const unsigned char *)&fileContents1[1400], 350, allocations2);
    m_CacheManager->AddCacheEntry(allocations2[0]);

    m_CacheManager->EndCacheWrite(CacheManager::WRITE_COMPLETE);

    m_circularBuffer->release_content(allocations1[0].m_data, allocations1[0].m_data_size);
    m_circularBuffer->release_content(allocations2[0].m_data, allocations2[0].m_data_size);

    mock("fs").expectOneCall("write")
        .withParameter("size", 726)
        .withParameter("buffer", allocations1[0].m_data)
        .withParameter("file", m_testFileMap[VIDEO_DATA]);

    mock("fs").expectOneCall("write")
        .withParameter("size", CACHE_INDEX_ENTRY_LENGTH)
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .ignoreOtherParameters();

    mock("fs").expectOneCall("write")
        .withParameter("size", CACHE_INDEX_ENTRY_LENGTH)
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .ignoreOtherParameters();

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);

    // Check the expectations here for things like locals that contain offsets that will go out
    // of scope when we exit the test method
    mock().checkExpectations();
}

// Disable the test. This covers PDL use which is not supported.
IGNORE_TEST(CacheManager, deliverDataForAllFragmentsPresentInIndexThenWriteUncachedDataToDisk)
{
    SYSTEMUTIL_SYNC_GetTime_fake.return_val = SYSTEMUTIL_STATUS_OK;

    porting::string index1("http://some.server/an/asset/file1.mp4");
    porting::string index2("http://some.server/an/asset/thisisfile2.mp4");
    porting::string index3("http://some.server/an/asset/herecomesfile3.mp4");
    porting::string index4("http://some.server/an/asset/file4hasnotbeencached.mp4");

    m_fsAccessor->addCurrentCacheIndexEntry(m_testFileMap[VIDEO_INDEX], index1, 0, 1000);
    m_cachedUrls.push_back(index1);
    m_fsAccessor->addCurrentCacheIndexEntry(m_testFileMap[VIDEO_INDEX], index2, 1000, 500);
    m_cachedUrls.push_back(index2);
    m_fsAccessor->addCurrentCacheIndexEntry(m_testFileMap[VIDEO_INDEX], index3, 1500, 250);
    m_cachedUrls.push_back(index3);

    m_bufferSize = 768;
    uint32_t fsAlignment = 256;
    m_fsAccessor->setAlignmentInBytes(fsAlignment);

    unsigned char fileContents1[1750];

    int fileSize = 0;
    porting::string data("This is some dummy data");
    while (fileSize <= 1750) {
        memcpy(&fileContents1[fileSize], data.c_str(), porting::min(data.size(), static_cast<size_t>(1750-fileSize)) );
        fileSize += data.size();
    }
    m_fsAccessor->setFileContents(m_testFileMap[VIDEO_DATA], fileContents1, sizeof(fileContents1));

    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO, false);

    // Register callbacks for the CacheManager instance to deliver data to.

    CacheManager::CACHE_MGR_HTTP_CALLBACKS cacheCallbacks;

    cacheCallbacks.notificationCallback = notificationCallback;
    cacheCallbacks.headerCallback = headerCallback;
    cacheCallbacks.writeCallback = writeCallbackAddingToCache;

    m_CacheManager->RegisterHttpCallbacks(&cacheCallbacks);

    mock().strictOrder();

    // CacheManager will check that the entry exists in the index file.
    expectIndexRead(FROM_START);

    CHECK_TRUE(m_CacheManager->CacheRead(index1, 0, 0));
    LONGS_EQUAL(1, SYSTEMITC_API_PostEvent_fake.call_count);

    // CacheManager will send a header callback;
    porting::string expectedHeader1("Content-Length:1000");
    porting::string expectedHeader2("\r\n");
    mock().expectOneCall("headerCallback")
        .withStringParameter("ptr", expectedHeader1.c_str())
        .withParameter("size", expectedHeader1.size())
        .withParameter("nmemb", 1);
    mock().expectOneCall("headerCallback")
        .withStringParameter("ptr", expectedHeader2.c_str())
        .withParameter("size", expectedHeader2.size())
        .withParameter("nmemb", 1);
    // CacheManager will seek to the start of the fragment in the data file
    int64_t expOffset = 0LL;
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_testFileMap[VIDEO_DATA])
        .withParameterOfType("int64_t", "offset", &expOffset)
        .withParameter("mode", CacheFileSystemAccessor::READ_ORIGIN_BEGIN);
    // Expect data to be read in multiples of FS quantum and in blocks of size
    // less than the available space in the circular buffer.
    // Data block size is 1000, so if we say the FS quantum is 256 bytes and cache size is
    // 768 bytes then we should have two write callbacks (and will have to free cache
    // data in between in order to signal space is available).
    // CacheManager creates an internal buffer that is 32kB in size for reading from cache
    expectDataDelivery(&fileContents1[0], 768, fsAlignment);

    // Simulate worker thread calling in to CacheManager to deliver the data
    m_CacheManager->DeliverDataFromCache(m_xferId);

    // One buffers-worth of data will be read and a message posted to read the next.
    LONGS_EQUAL(2, SYSTEMITC_API_PostEvent_fake.call_count);

    // The first delivery will have filled the circular buffer, so we now need to empty it and
    // make another callback from the worker thread in order to deliver the remainder of the data.
    CHECK_TRUE(m_circularBuffer->is_full());
    // First, another call from the worker controller while there is still no space in the buffer
    // - nothing should get read.
    m_CacheManager->DeliverDataFromCache(m_xferId);

    LONGS_EQUAL(2, SYSTEMITC_API_PostEvent_fake.call_count);

    mock().checkExpectations();

    // Now flush the circular buffer and supply another delivery call - expect the remainder of the
    // data to be read.
    m_circularBuffer->release_content(m_alignedBuffer, m_circularBuffer->size());
    // Another read message will be posted back to the worker controller because we
    // were not able to read all the data in one hit
    LONGS_EQUAL(3, SYSTEMITC_API_PostEvent_fake.call_count);

    expectDataDelivery(&fileContents1[768], 232, fsAlignment);
    // Expect an end of transfer notification at the end of transfer
    mock().expectOneCall("notificationCallback")
        .withParameter("event", HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED)
        .withParameter("status", HTTP_API_E_OK);

    m_CacheManager->DeliverDataFromCache(m_xferId);
    LONGS_EQUAL(3, SYSTEMITC_API_PostEvent_fake.call_count);

    mock().checkExpectations();

    // Reset the write callback (and clear the circular buffer) now we've
    // checked behaviour of read when the circular buffer is full
    cacheCallbacks.notificationCallback = notificationCallback;
    cacheCallbacks.headerCallback = headerCallback;
    cacheCallbacks.writeCallback = writeCallback;

    m_circularBuffer->release_content(m_alignedBuffer, m_circularBuffer->size());
    m_CacheManager->RegisterHttpCallbacks(&cacheCallbacks);

    CHECK_TRUE(m_CacheManager->CacheRead(index2, 0, 0));

    //
    // CacheManager will send a header callback;
    expectedHeader1.assign("Content-Length:500");
    mock().expectOneCall("headerCallback")
        .withStringParameter("ptr", expectedHeader1.c_str())
        .withParameter("size", expectedHeader1.size())
        .withParameter("nmemb", 1);
    mock().expectOneCall("headerCallback")
        .withStringParameter("ptr", expectedHeader2.c_str())
        .withParameter("size", expectedHeader2.size())
        .withParameter("nmemb", 1);
    // CacheManager will seek to the start of the fragment in the data file
    expOffset = 1000LL;
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_testFileMap[VIDEO_DATA])
        .withParameterOfType("int64_t", "offset", &expOffset)
        .withParameter("mode", CacheFileSystemAccessor::READ_ORIGIN_BEGIN);
    // Expect data to be read in multiples of FS quantum and in blocks of size
    // less than the available space in the circular buffer.
    // Data block size is 1000, so if we say the FS quantum is 256 bytes and cache size is
    // 768 bytes then we should have two write callbacks (and will have to free cache
    // data in between in order to signal space is available).
    // CacheManager creates an internal buffer that is 32kB in size for reading from cache
    expectDataDelivery(&fileContents1[1000], 500, fsAlignment);
    // Expect an end of transfer notification at the end of transfer
    mock().expectOneCall("notificationCallback")
        .withParameter("event", HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED)
        .withParameter("status", HTTP_API_E_OK);

    // Simulate worker thread calling in to CacheManager to deliver the data
    m_CacheManager->DeliverDataFromCache(m_xferId);

    CHECK_TRUE(m_CacheManager->CacheRead(index3, 0, 0));

    mock().checkExpectations();
    //
    // CacheManager will send a header callback;
    expectedHeader1.assign("Content-Length:250");
    mock().expectOneCall("headerCallback")
        .withStringParameter("ptr", expectedHeader1.c_str())
        .withParameter("size", expectedHeader1.size())
        .withParameter("nmemb", 1);
    mock().expectOneCall("headerCallback")
        .withStringParameter("ptr", expectedHeader2.c_str())
        .withParameter("size", expectedHeader2.size())
        .withParameter("nmemb", 1);
    // CacheManager will seek to the start of the fragment in the data file
    expOffset = 1500LL;
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_testFileMap[VIDEO_DATA])
        .withParameterOfType("int64_t", "offset", &expOffset)
        .withParameter("mode", CacheFileSystemAccessor::READ_ORIGIN_BEGIN);
    // Expect data to be read in multiples of FS quantum and in blocks of size
    // less than the available space in the circular buffer.
    // Data block size is 1000, so if we say the FS quantum is 256 bytes and cache size is
    // 768 bytes then we should have two write callbacks (and will have to free cache
    // data in between in order to signal space is available).
    // CacheManager creates an internal buffer that is 32kB in size for reading from cache
    expectDataDelivery(&fileContents1[1500], 250, fsAlignment);
    // Expect an end of transfer notification at the end of transfer
    mock().expectOneCall("notificationCallback")
        .withParameter("event", HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED)
        .withParameter("status", HTTP_API_E_OK);

    // Simulate worker thread calling in to CacheManager to deliver the data
    m_CacheManager->DeliverDataFromCache(m_xferId);


    // Check that we don't get any callbacks when the attempt to read an asset that
    // is not present in the cache.
    CHECK_EQUAL(0, HTTP_API_GetInfo_fake.call_count);

    // Fourth fragment not from cache
    mock("fs").expectOneCall("read")
        .withParameter("size", INDEX_READ_BUFFER_SIZE)
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .andReturnValue(-1);

    expectIndexRead(BACKWARDS_IN_FIRST_BLOCK);
    expectIndexRead(FROM_START);
    expectIndexRead();
    CHECK_FALSE(m_CacheManager->CacheRead(index4, 0, 0));

    mock().checkExpectations();

    // Start cache write for the new entry - we will expect to seek to the end of the
    // index file in order to put our new entry at the end.

    m_CacheManager->StartCacheWrite(index4, 0);

    porting::string frag1("Here is some data...");
    // Data should be written at the end of all the data in the file, which will be aligned
    // to the FS quantum of 256 bytes so we expect the entry to be written to 1792
    m_fsAccessor->addExpectedCacheIndexEntry(m_testFileMap[VIDEO_INDEX], index4, 1792, frag1.size());

    CircularBuffer::Allocation allocations1[2];
    m_circularBuffer->store_content((const unsigned char *)frag1.c_str(), frag1.size(), allocations1);
    m_CacheManager->AddCacheEntry(allocations1[0]);

    m_CacheManager->EndCacheWrite(CacheManager::WRITE_COMPLETE);
    m_circularBuffer->release_content(allocations1[0].m_data, allocations1[0].m_data_size);

    // CacheManager will seek to the end of the index and data files on FlushToDisk call
    // after having read from the cache.
    expectSeekToEndOnWriteAfterRead();

    mock("fs").expectOneCall("write")
        .withParameter("size", frag1.size())
        .withParameter("buffer", allocations1[0].m_data)
        .withParameter("file", m_testFileMap[VIDEO_DATA]);

    mock("fs").expectOneCall("write")
        .withParameter("size", CACHE_INDEX_ENTRY_LENGTH)
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .ignoreOtherParameters();


    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);

    // Check the expectations here for things like locals that contain offsets that will go out
    // of scope when we exit the test method
    mock().checkExpectations();
}

TEST(CacheManager, cancelDeliveryOfFragmentData)
{
    porting::string index1("http://some.server/an/asset/file1.mp4");

    m_fsAccessor->addCurrentCacheIndexEntry(m_testFileMap[VIDEO_INDEX], index1, 0, 1000);
    m_cachedUrls.push_back(index1);

    unsigned char fileContents1[1000];

    int fileSize = 0;
    porting::string data("This is some dummy data");
    while (fileSize <= 1000) {
        memcpy(&fileContents1[fileSize], data.c_str(), porting::min(data.size(), static_cast<size_t>(1000-fileSize)) );
        fileSize += data.size();
    }
    m_fsAccessor->setFileContents(m_testFileMap[VIDEO_DATA], fileContents1, sizeof(fileContents1));


    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);

    // Register callbacks for the CacheManager instance to deliver data to.

    CacheManager::CACHE_MGR_HTTP_CALLBACKS cacheCallbacks;

    cacheCallbacks.notificationCallback = notificationCallback;
    cacheCallbacks.headerCallback = headerCallback;
    cacheCallbacks.writeCallback = writeCallback;

    m_CacheManager->RegisterHttpCallbacks(&cacheCallbacks);

    mock().strictOrder();

    // CacheManager will check that the entry exists in the index file.
    expectIndexRead(FROM_START);

    // Start a cache read
    CHECK_TRUE(m_CacheManager->CacheRead(index1, 0, 0));

    mock().expectOneCall("notificationCallback")
        .withParameter("event", HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED)
        .withParameter("status", HTTP_API_E_OK);


    // Call CacheManager to cancel the read
    m_CacheManager->CancelRead();

    uint32_t oldXferId = m_xferId;

    // Issue another read for the same fragment - should be found in the local
    // buffer so no need to read index from disk
    CHECK_TRUE(m_CacheManager->CacheRead(index1, 0, 0));

    // Simulate message from worker controller gets actioned after cancel
    m_CacheManager->DeliverDataFromCache(oldXferId);

    // Expect that no data will be delivered.
    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
}

TEST(CacheManager, truncateIndexAndDataFileOnCRCFailure)
{
    // Create some cache index entries.

    porting::string url1("http://some.server/an/asset/file1.mp4");
    porting::string url2("http://some.server/an/asset/thisisfile2.mp4");
    porting::string url3("http://some.server/an/asset/herecomesfile3.mp4");

    m_fsAccessor->addCurrentCacheIndexEntry(m_testFileMap[VIDEO_INDEX], url1, 0, 1000);
    m_cachedUrls.push_back(url1);
    m_fsAccessor->addCurrentCacheIndexEntry(m_testFileMap[VIDEO_INDEX], url2, 1000, 500);
    m_cachedUrls.push_back(url2);
    m_fsAccessor->addCurrentCacheIndexEntry(m_testFileMap[VIDEO_INDEX], url3, 1500, 250);
    m_cachedUrls.push_back(url3);

    unsigned char fileContents1[1750];

    int fileSize = 0;
    porting::string data("This is some dummy data");
    while (fileSize <= 1750) {
        memcpy(&fileContents1[fileSize], data.c_str(), porting::min(data.size(), static_cast<size_t>(1750-fileSize)) );
        fileSize += data.size();
    }
    m_fsAccessor->setFileContents(m_testFileMap[VIDEO_DATA], fileContents1, sizeof(fileContents1));

    // If an index entry generates a different CRC to the one contained
    // in the file expect that the index file will be truncate to the last
    // good entry and the data file will be truncated to the last good
    // entry.
    CacheFileSystemAccessorImpl::RawIndexEntry indexEntry2(url2, 1000, 500);
    m_fsAccessor->removeCRCForEntry(indexEntry2);

    // Expect the CacheManager will validate the CRC of each entry
    // when the instance is created.
    expectIndexRead();

    CacheFileSystemAccessorImpl::RawIndexEntry indexEntry1(url1, 0, 1000);
    int64_t expIndexTruncate = indexEntry1.size();
    mock("fs").expectOneCall("truncate")
        .withParameterOfType("int64_t", "offset", &expIndexTruncate)
        .withParameter("file", m_testFileMap[VIDEO_INDEX]);

    int64_t expDataTruncate = 1000;
    mock("fs").expectOneCall("truncate")
        .withParameterOfType("int64_t", "offset", &expDataTruncate)
        .withParameter("file", m_testFileMap[VIDEO_DATA]);

    // Both files then seek back to start
    int64_t offset = 0;
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .withParameterOfType("int64_t", "offset", &offset)
        .withParameter("mode", CacheFileSystemAccessor::READ_ORIGIN_BEGIN);

    mock("fs").expectOneCall("seek")
        .withParameter("file", m_testFileMap[VIDEO_DATA])
        .withParameterOfType("int64_t", "offset", &offset)
        .withParameter("mode", CacheFileSystemAccessor::WRITE_ORIGIN_END);


    // Expect get_size call to update the data file offset for pause/resume and reboot use-case.
    mock("fs").expectOneCall("get_size")
        .withParameter("file", m_testFileMap[VIDEO_DATA]);

    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO, true, true);

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
}

TEST(CacheManager, truncateIndexAndDataFileOnInvalidDataRange)
{
    // Create some cache index entries.

    porting::string url1("http://some.server/an/asset/file1.mp4");
    porting::string url2("http://some.server/an/asset/thisisfile2.mp4");
    porting::string url3("http://some.server/an/asset/herecomesfile3.mp4");

    m_fsAccessor->addCurrentCacheIndexEntry(m_testFileMap[VIDEO_INDEX], url1, 0, 1000);
    m_cachedUrls.push_back(url1);
    m_fsAccessor->addCurrentCacheIndexEntry(m_testFileMap[VIDEO_INDEX], url2, 1000, 500);
    m_cachedUrls.push_back(url2);
    m_fsAccessor->addCurrentCacheIndexEntry(m_testFileMap[VIDEO_INDEX], url3, 1500, 250);
    m_cachedUrls.push_back(url3);


    // Our data file does not contain all the data for the third cache entry, so the cache
    // should be truncated after the second entry.
    unsigned char fileContents1[1600];

    int fileSize = 0;
    porting::string data("This is some dummy data");
    while (fileSize <= 1600) {
        memcpy(&fileContents1[fileSize], data.c_str(), porting::min(data.size(), static_cast<size_t>(1600-fileSize)) );
        fileSize += data.size();
    }
    m_fsAccessor->setFileContents(m_testFileMap[VIDEO_DATA], fileContents1, sizeof(fileContents1));

    // Expect the CacheManager will validate the CRC of each entry
    // when the instance is created.
    expectIndexRead();

    CacheFileSystemAccessorImpl::RawIndexEntry indexEntry1(url1, 0, 1000);
    CacheFileSystemAccessorImpl::RawIndexEntry indexEntry2(url2, 1000, 500);
    int64_t expIndexTruncate = indexEntry1.size() + indexEntry2.size();
    mock("fs").expectOneCall("truncate")
        .withParameterOfType("int64_t", "offset", &expIndexTruncate)
        .withParameter("file", m_testFileMap[VIDEO_INDEX]);

    int64_t expDataTruncate = 1500;
    mock("fs").expectOneCall("truncate")
        .withParameterOfType("int64_t", "offset", &expDataTruncate)
        .withParameter("file", m_testFileMap[VIDEO_DATA]);

    // Both files then seek back to start
    int64_t offset = 0;
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .withParameterOfType("int64_t", "offset", &offset)
        .withParameter("mode", CacheFileSystemAccessor::READ_ORIGIN_BEGIN);

    mock("fs").expectOneCall("seek")
        .withParameter("file", m_testFileMap[VIDEO_DATA])
        .withParameterOfType("int64_t", "offset", &offset)
        .withParameter("mode", CacheFileSystemAccessor::WRITE_ORIGIN_END);

    // Expect get_size call to update the data file offset for pause/resume use-case.
    mock("fs").expectOneCall("get_size")
        .withParameter("file", m_testFileMap[VIDEO_DATA]);

    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO, true, true);

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
}

TEST(CacheManager, cacheValidationForPlaybackSession_DiskErrorCausedByFailureToReadFromIndexFile)
{
    // Read of the index file during cache validation fails.
    mock("fs").expectOneCall("read")
        .withParameter("size", INDEX_READ_BUFFER_SIZE)
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .andReturnValue(-444);

    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO, false, true);

    // Expect disk error
    CHECK_EQUAL(444, m_CacheManager->fsAccessorDiskError());

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
}

TEST(CacheManager, readMPDFileFromDisk)
{
    unsigned char mpdContents[] = "This is not really a valid MPD file";
    CacheFileSystemAccessor::ACCESSOR_HANDLE mpdFile = (CacheFileSystemAccessor::ACCESSOR_HANDLE) 0x12345678;
    porting::string mpdFileName("MyRecordings\\Asset01\\asset01.mpd");
    porting::string mpdFileUrl("http://SomeServer/HasAnAsset/ThatWeWant/ToStream/asset01.mpd?AndItHasAQueryString=WithAValue");

    uint32_t fsAlignment = 256;
    m_fsAccessor->setAlignmentInBytes(fsAlignment);

    m_fsAccessor->setFileContents(mpdFile, mpdContents, sizeof(mpdContents), false);

    // Create a cache manager instance
    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO, false);

    CacheManager::CACHE_MGR_HTTP_CALLBACKS cacheCallbacks;

    cacheCallbacks.notificationCallback = notificationCallback;
    cacheCallbacks.headerCallback = headerCallback;
    cacheCallbacks.writeCallback = writeCallback;

    m_CacheManager->RegisterHttpCallbacks(&cacheCallbacks);

    mock().strictOrder();

    // Expect that an MPD file has been read from
    mock("fs").expectOneCall("open")
        .withParameter("filename", mpdFileName.c_str())
        .withParameter("accessMode", CacheFileSystemAccessor::READ_ONLY)
        .andReturnValue(mpdFile);

    mock("fs").expectOneCall("get_size")
        .withParameter("file", mpdFile);

    CHECK_TRUE(m_CacheManager->CacheRead(mpdFileUrl, 0, 0));

    mock("fs").expectOneCall("read")
        .withParameter("file", mpdFile)
        .withParameter("size", sizeof(mpdContents))
        .andReturnValue((int)sizeof(mpdContents));


    porting::string expectedHeader1("Content-Length:36");
    porting::string expectedHeader2("\r\n");
    mock().expectOneCall("headerCallback")
        .withStringParameter("ptr", expectedHeader1.c_str())
        .withParameter("size", expectedHeader1.size())
        .withParameter("nmemb", 1);
    mock().expectOneCall("headerCallback")
        .withStringParameter("ptr", expectedHeader2.c_str())
        .withParameter("size", expectedHeader2.size())
        .withParameter("nmemb", 1);

    mock().expectOneCall("writeCallback")
        .withParameter("size", sizeof(mpdContents))
        .withParameter("nmemb", 1)
        .ignoreOtherParameters();

    mock().expectOneCall("notificationCallback")
        .withParameter("event", HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED)
        .withParameter("status", HTTP_API_E_OK);

    mock("fs").expectOneCall("close")
        .withParameter("file", mpdFile);

    m_CacheManager->DeliverDataFromCache(m_xferId);

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
}

TEST(CacheManager, readMPDFileFromDiskFailsDueToReadError)
{
    unsigned char mpdContents[] = "This is not really a valid MPD file";
    CacheFileSystemAccessor::ACCESSOR_HANDLE mpdFile = (CacheFileSystemAccessor::ACCESSOR_HANDLE) 0x12345678;
    porting::string mpdFileName("MyRecordings\\Asset01\\asset01.mpd");
    porting::string mpdFileUrl("http://SomeServer/HasAnAsset/ThatWeWant/ToStream/asset01.mpd?AndItHasAQueryString=WithAValue");

    uint32_t fsAlignment = 256;
    m_fsAccessor->setAlignmentInBytes(fsAlignment);

    m_fsAccessor->setFileContents(mpdFile, mpdContents, sizeof(mpdContents), false);

    // Create a cache manager instance
    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO, false);

    CacheManager::CACHE_MGR_HTTP_CALLBACKS cacheCallbacks;

    cacheCallbacks.notificationCallback = notificationCallback;
    cacheCallbacks.headerCallback = headerCallback;
    cacheCallbacks.writeCallback = writeCallback;

    m_CacheManager->RegisterHttpCallbacks(&cacheCallbacks);

    mock().strictOrder();

    // Expect that an MPD file has been read from
    mock("fs").expectOneCall("open")
        .withParameter("filename", mpdFileName.c_str())
        .withParameter("accessMode", CacheFileSystemAccessor::READ_ONLY)
        .andReturnValue(mpdFile);

    mock("fs").expectOneCall("get_size")
        .withParameter("file", mpdFile);

    CHECK_TRUE(m_CacheManager->CacheRead(mpdFileUrl, 0, 0));

    mock("fs").expectOneCall("read")
        .withParameter("file", mpdFile)
        .withParameter("size", sizeof(mpdContents))
        .andReturnValue(-298);

    porting::string expectedHeader1("Content-Length:36");
    porting::string expectedHeader2("\r\n");
    mock().expectOneCall("headerCallback")
        .withStringParameter("ptr", expectedHeader1.c_str())
        .withParameter("size", expectedHeader1.size())
        .withParameter("nmemb", 1);
    mock().expectOneCall("headerCallback")
        .withStringParameter("ptr", expectedHeader2.c_str())
        .withParameter("size", expectedHeader2.size())
        .withParameter("nmemb", 1);

    mock().expectOneCall("notificationCallback")
        .withParameter("event", HTTP_API_ASYNC_EVENT_ERROR)
        .withParameter("status", HTTP_API_E_WRITE_ERROR);

    mock("fs").expectOneCall("close")
        .withParameter("file", mpdFile);

    m_CacheManager->DeliverDataFromCache(m_xferId);

    uint32_t open_error = m_CacheManager->fsAccessorDiskError();
    CHECK_EQUAL(open_error, 298);

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
}


TEST(CacheManager, readMPDFileFromDiskFailsDueToOpenError)
{
    CacheFileSystemAccessor::ACCESSOR_HANDLE null_handle = (CacheFileSystemAccessor::ACCESSOR_HANDLE) 0;
    porting::string mpdFileName("MyRecordings\\Asset01\\asset01.mpd");
    porting::string mpdFileUrl("http://SomeServer/HasAnAsset/ThatWeWant/ToStream/asset01.mpd?AndItHasAQueryString=WithAValue");

    // Create a cache manager instance
    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO, false);

    // Register callbacks with cache manager
    CacheManager::CACHE_MGR_HTTP_CALLBACKS cacheCallbacks = { NULL, notificationCallback, headerCallback, writeCallback };
    m_CacheManager->RegisterHttpCallbacks(&cacheCallbacks);

    // Attempt to open an mpd file fails
    mock().setData("fs_open_error_code", -298);

    mock("fs").expectOneCall("open")
        .withParameter("filename", mpdFileName.c_str())
        .withParameter("accessMode", CacheFileSystemAccessor::READ_ONLY)
        .andReturnValue(null_handle);

    // Expect disk error notification
    mock().expectOneCall("notificationCallback")
        .withParameter("event", HTTP_API_ASYNC_EVENT_ERROR)
        .withParameter("status", HTTP_API_E_WRITE_ERROR);

    CHECK_FALSE(m_CacheManager->CacheRead(mpdFileUrl, 0, 0));

    // Make sure correct error code gets returned
    uint32_t open_error = m_CacheManager->fsAccessorDiskError();
    CHECK_EQUAL(298, open_error);

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
}

TEST(CacheManager, readMPDFileThatIsLargerThanInterimBufferFromDisk)
{
    CacheFileSystemAccessor::ACCESSOR_HANDLE mpdFile = (CacheFileSystemAccessor::ACCESSOR_HANDLE) 0x12345678;
    porting::string mpdFileName("MyRecordings\\Asset01\\asset01.mpd");
    porting::string mpdFileUrl("http://SomeServer/HasAnAsset/ThatWeWant/ToStream/asset01.mpd?AndItHasAQueryString=WithAValue");

    uint32_t fsAlignment = 256;
    m_fsAccessor->setAlignmentInBytes(fsAlignment);

    m_fsAccessor->setFileContents(mpdFile, NULL, 65792, false);
    // Create a cache manager instance
    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO, false);

    CacheManager::CACHE_MGR_HTTP_CALLBACKS cacheCallbacks;

    cacheCallbacks.notificationCallback = notificationCallback;
    cacheCallbacks.headerCallback = headerCallback;
    cacheCallbacks.writeCallback = writeCallback;

    m_CacheManager->RegisterHttpCallbacks(&cacheCallbacks);

    mock().strictOrder();

    // Expect that an MPD file has been read from
    mock("fs").expectOneCall("open")
        .withParameter("filename", mpdFileName.c_str())
        .withParameter("accessMode", CacheFileSystemAccessor::READ_ONLY)
        .andReturnValue(mpdFile);

    mock("fs").expectOneCall("get_size")
        .withParameter("file", mpdFile);

    CHECK_TRUE(m_CacheManager->CacheRead(mpdFileUrl, 0, 0));

    LONGS_EQUAL(1, SYSTEMITC_API_PostEvent_fake.call_count);

    mock("fs").expectOneCall("read")
        .withParameter("file", mpdFile)
        .withParameter("size", 32768)
        .andReturnValue(32768);

    porting::string expectedHeader1("Content-Length:65792");
    porting::string expectedHeader2("\r\n");
    mock().expectOneCall("headerCallback")
        .withStringParameter("ptr", expectedHeader1.c_str())
        .withParameter("size", expectedHeader1.size())
        .withParameter("nmemb", 1);
    mock().expectOneCall("headerCallback")
        .withStringParameter("ptr", expectedHeader2.c_str())
        .withParameter("size", expectedHeader2.size())
        .withParameter("nmemb", 1);

    mock().expectOneCall("writeCallback")
        .withParameter("size", 32768)
        .withParameter("nmemb", 1)
        .ignoreOtherParameters();



    m_CacheManager->DeliverDataFromCache(m_xferId);

    // There will have been a message posted to do another read since the
    // MPD file is larger than the interim buffer size.
    LONGS_EQUAL(2, SYSTEMITC_API_PostEvent_fake.call_count);

    mock("fs").expectOneCall("read")
        .withParameter("file", mpdFile)
        .withParameter("size", 32768)
        .andReturnValue(32768);

    mock().expectOneCall("writeCallback")
        .withParameter("size", 32768)
        .withParameter("nmemb", 1)
        .ignoreOtherParameters();


    m_CacheManager->DeliverDataFromCache(m_xferId);

    LONGS_EQUAL(3, SYSTEMITC_API_PostEvent_fake.call_count);

    mock("fs").expectOneCall("read")
        .withParameter("file", mpdFile)
        .withParameter("size", 256)
        .andReturnValue(256);

    mock().expectOneCall("writeCallback")
        .withParameter("size", 256)
        .withParameter("nmemb", 1)
        .ignoreOtherParameters();

    mock().expectOneCall("notificationCallback")
        .withParameter("event", HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED)
        .withParameter("status", HTTP_API_E_OK);

    mock("fs").expectOneCall("close")
        .withParameter("file", mpdFile);

    m_CacheManager->DeliverDataFromCache(m_xferId);

    LONGS_EQUAL(3, SYSTEMITC_API_PostEvent_fake.call_count);

    // Expect that no index file or data file have been created on disk
    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
}

TEST(CacheManager, SeekForwardsAndBackwardsAcrossBlocks)
{
    // Create a cache manager instance
    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);

    // Register callbacks for the CacheManager instance to deliver data to.

    CacheManager::CACHE_MGR_HTTP_CALLBACKS cacheCallbacks;

    cacheCallbacks.notificationCallback = notificationCallback;
    cacheCallbacks.headerCallback = headerCallback;
    cacheCallbacks.writeCallback = writeCallback;

    m_CacheManager->RegisterHttpCallbacks(&cacheCallbacks);

    mock().strictOrder();

    // Create cache index entries which span multiple blocks in the index file.
    uint64_t offset = 0;
    uint64_t length = 10;
    porting::string index("indexNeedsToBeALong-ishStringForTestMD5Implementation");

    for (int i = 0; i < (128 * 2) + 10; i++) {
        char num[10];
        snprintf(num, sizeof(num), "%d", i);

        m_fsAccessor->addCurrentCacheIndexEntry(m_testFileMap[VIDEO_INDEX], index + porting::string(num), offset, length);
        offset += length;
    }

    // Read index 1
    expectIndexRead(FROM_START);
    CHECK_TRUE(m_CacheManager->CacheRead(index + porting::string("1"), 0, 0));


    // Search for an index not in the search range (+-25 entries) - expect to search
    // in the current block, attempt to read the previous block (which should fail on
    // the call to seek backwards) and then we will seek to the start of the index file,
    // read the first block (fail to find the enty) then read the next block to find the index.
    expectIndexRead(BACKWARDS_IN_FIRST_BLOCK);
    expectIndexRead(FROM_START);
    expectIndexRead();

    CHECK_TRUE(m_CacheManager->CacheRead(index + porting::string("132"), 0, 0));

    // Search forwards in the search range (+-25) and expect success without
    // any further file system reads
    CHECK_TRUE(m_CacheManager->CacheRead(index + porting::string("133"), 0, 0));
    CHECK_TRUE(m_CacheManager->CacheRead(index + porting::string("158"), 0, 0));
    // Search backwards in the search range (+-25) and expect success without any
    // further file system reads.
    CHECK_TRUE(m_CacheManager->CacheRead(index + porting::string("157"), 0, 0));
    CHECK_TRUE(m_CacheManager->CacheRead(index + porting::string("133"), 0, 0));

    // Search backwards in the search range into the previous block
    expectIndexRead(BACKWARDS);

    CHECK_TRUE(m_CacheManager->CacheRead(index + porting::string("120"), 0, 0));

    // Search forwards in the search range into the next block
    expectIndexRead();

    CHECK_TRUE(m_CacheManager->CacheRead(index + porting::string("130"), 0, 0));
    mock().checkExpectations();

    // Search into the very last block
    // This will cause a read of the previous block and then a reset
    // to search from the start
    expectIndexRead(BACKWARDS);
    expectIndexRead(FROM_START);
    expectIndexRead();
    expectIndexRead();

    CHECK_TRUE(m_CacheManager->CacheRead(index + porting::string("256"), 0, 0));

    // Search off the end of the index file - expect failure
    // This will cause a read of the previous block and then a reset
    // to search from the start
    // Attempt to read beyond end of file.
    expectIndexRead();
    // Attempt to read the previous block
    expectIndexRead(BACKWARDS);
    // Back to the start of the file
    expectIndexRead(FROM_START);
    // Read all the rest of the valid blocks
    expectIndexRead();
    expectIndexRead();
    // One last read to try and get more data beyond the last block
    expectIndexRead();

    CHECK_FALSE(m_CacheManager->CacheRead(index + porting::string("270"), 0, 0));

    mock().checkExpectations();

    // Now try and find a valid entry again - since we're off the end
    // of the file we will expect an initial read followed by a backwards seek
    // and then searching forwards to find then entry.

    expectIndexRead(FROM_START);
    expectIndexRead(BACKWARDS_IN_FIRST_BLOCK);
    expectIndexRead(FROM_START);
    expectIndexRead();
    expectIndexRead();

    CHECK_TRUE(m_CacheManager->CacheRead(index + porting::string("256"), 0, 0));

    // Go back to the start (via searching forwards and backwards in the search range)
    expectIndexRead();
    expectIndexRead(BACKWARDS);
    expectIndexRead(FROM_START);
    CHECK_TRUE(m_CacheManager->CacheRead(index + porting::string("0"), 0, 0));
    CHECK_TRUE(m_CacheManager->CacheRead(index + porting::string("1"), 0, 0));
    CHECK_TRUE(m_CacheManager->CacheRead(index + porting::string("2"), 0, 0));

    mock().checkExpectations();
    // Search in the same block but outside the search range - will attempt
    // to read back into the previous block and then will go back to the
    // start and search to the current block again
    expectIndexRead(BACKWARDS_IN_FIRST_BLOCK);
    expectIndexRead(FROM_START);
    CHECK_TRUE(m_CacheManager->CacheRead(index + porting::string("100"), 0, 0));

    mock().checkExpectations();

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
}

TEST(CacheManager, FlushToDiskWithDiskErrorsWhenSeekingToEndOfIndexAndStreamDataFiles)
{
    porting::string index("something");

    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
    // Start a cache write
    m_CacheManager->StartCacheWrite(index, 0);

    static int64_t expOffset = 0LL;
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_testFileMap[VIDEO_DATA])
        .withParameterOfType("int64_t", "offset", &expOffset)
        .withParameter("mode", CacheFileSystemAccessor::WRITE_ORIGIN_END)
        .andReturnValue(-88);

    uint32_t status = m_CacheManager->FlushToDisk();
    CHECK_EQUAL(status, 88);
    uint32_t open_error = m_CacheManager->fsAccessorDiskError();
    CHECK_EQUAL(open_error, 88);

    mock("fs").expectOneCall("seek")
        .withParameter("file", m_testFileMap[VIDEO_DATA])
        .withParameterOfType("int64_t", "offset", &expOffset)
        .withParameter("mode", CacheFileSystemAccessor::WRITE_ORIGIN_END);

    mock("fs").expectOneCall("seek")
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .withParameterOfType("int64_t", "offset", &expOffset)
        .withParameter("mode", CacheFileSystemAccessor::WRITE_ORIGIN_END)
        .andReturnValue(-777);;

    status = m_CacheManager->FlushToDisk();
    CHECK_EQUAL(status, 777);

    open_error = m_CacheManager->fsAccessorDiskError();
    CHECK_EQUAL(777, open_error);

    /* continue with test */
    expectSeekToEndOnWriteAfterRead();
    // Call FlushToDisk
    m_CacheManager->FlushToDisk();

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
}

TEST(CacheManager, diskErrorOnAttemptToReadSecondBlockFromIndexFile)
{
    mock("fs").strictOrder();

    // Create a cache manager instance
    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO, false);

    // Register callbacks with cache manager
    CacheManager::CACHE_MGR_HTTP_CALLBACKS cacheCallbacks = { NULL, notificationCallback, headerCallback, writeCallback };
    m_CacheManager->RegisterHttpCallbacks(&cacheCallbacks);

    // Test will be performing operations on index file, so add entries to it.
    addEntriesToTheIndexFile();

    // #########################################################################################
    // # Request read of fragment number 120 just to move read pointers away from the beginning
    // # of the index file.
    // #########################################################################################

    // First read request will seek index file to the beginning.
    int64_t seek_position = 0;
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .withParameterOfType("int64_t", "offset", &seek_position )
        .withParameter("mode", CacheFileSystemAccessor::READ_ORIGIN_BEGIN);

    mock("fs").expectOneCall("read") // Fetch BLOCK_1.
        .withParameter("size", INDEX_READ_BUFFER_SIZE)
        .withParameter("file", m_testFileMap[VIDEO_INDEX]);

    // Entry was not found (it's within BLOCK_1, but not within initial search limit).
    //
    // We will try to search previous block. Algorithm will try to seek to the beginning of the previous block but it will be moved
    // to the beginning of the index file instead. This is because current block is actually the first block in this file.
    //
    // This time we will search entries from the end of BLOCK_1.
    int64_t backwards_seek = -256 * CACHE_INDEX_ENTRY_LENGTH;
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .withParameterOfType("int64_t", "offset", &backwards_seek )
        .withParameter("mode", CacheFileSystemAccessor::READ_ORIGIN_CUR)
        .andReturnValue(0);

    mock("fs").expectOneCall("read") // Fetch BLOCK_1.
        .withParameter("size", INDEX_READ_BUFFER_SIZE)
        .withParameter("file", m_testFileMap[VIDEO_INDEX]);

    CHECK_TRUE(m_CacheManager->CacheRead("indexNeedsToBeALong-ishStringForTestMD5Implementation120", 0, 0));
    mock().checkExpectations();

    // #########################################################################################
    // # Attempt to read another block fails due to disk error.
    // #########################################################################################

    // Failure to fetch second block from the disk
    mock("fs").expectOneCall("read")
        .withParameter("size", INDEX_READ_BUFFER_SIZE)
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .andReturnValue(-102); // disk failure

    // Expect disk error notification.
    mock().expectOneCall("notificationCallback")
        .withParameter("event", HTTP_API_ASYNC_EVENT_ERROR)
        .withParameter("status", HTTP_API_E_WRITE_ERROR);

    CHECK_FALSE(m_CacheManager->CacheRead("indexNeedsToBeALong-ishStringForTestMD5Implementation420", 0, 0));

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
}

TEST(CacheManager, SearchOnWholeFileFails_DiskErrorOnAttemptToReadDataFromBeginningOfIndexFile)
{
    mock("fs").strictOrder();

    // Create a cache manager instance
    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO, false);

    // Register callbacks with cache manager
    CacheManager::CACHE_MGR_HTTP_CALLBACKS cacheCallbacks = { NULL, notificationCallback, headerCallback, writeCallback };
    m_CacheManager->RegisterHttpCallbacks(&cacheCallbacks);

    // Test will be performing operations on index file, so add entries to it.
    addEntriesToTheIndexFile();

    // First read request will seek index file to the beginning.
    int64_t seek_position = 0;
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .withParameterOfType("int64_t", "offset", &seek_position )
        .withParameter("mode", CacheFileSystemAccessor::READ_ORIGIN_BEGIN);

    mock("fs").expectOneCall("read") // Fetch BLOCK_1.
        .withParameter("size", INDEX_READ_BUFFER_SIZE)
        .withParameter("file", m_testFileMap[VIDEO_INDEX]);

    // Entry was not found (it's within BLOCK_1, but not within initial search limit).
    //
    // We will try to search previous block. Algorithm will try to seek to the beginning of the previous block but it will be moved
    // to the beginning of the index file instead. This is because current block is actually the first block in this file.
    //
    // This time we will search entries from the end of BLOCK_1.
    int64_t backwards_seek = -256 * CACHE_INDEX_ENTRY_LENGTH;
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .withParameterOfType("int64_t", "offset", &backwards_seek )
        .withParameter("mode", CacheFileSystemAccessor::READ_ORIGIN_CUR)
        .andReturnValue(0);

    mock("fs").expectOneCall("read") // Fetch BLOCK_1.
        .withParameter("size", INDEX_READ_BUFFER_SIZE)
        .withParameter("file", m_testFileMap[VIDEO_INDEX]);

    // So far we searched BLOCK_1 twice. We will search it again, as our algorithm will perform a search on a whole file staring
    // from the beginning. This time we will search the whole block though.
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .withParameterOfType("int64_t", "offset", &seek_position )
        .withParameter("mode", CacheFileSystemAccessor::READ_ORIGIN_BEGIN);

    // Failure to fetch BLOCK_1 from the disk
    mock("fs").expectOneCall("read")
        .withParameter("size", INDEX_READ_BUFFER_SIZE)
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .andReturnValue(-104); // disk failure

    // Expect disk error notification.
    mock().expectOneCall("notificationCallback")
        .withParameter("event", HTTP_API_ASYNC_EVENT_ERROR)
        .withParameter("status", HTTP_API_E_WRITE_ERROR);

    CHECK_FALSE(m_CacheManager->CacheRead("indexNeedsToBeALong-ishStringForTestMD5Implementation/not-there.mp4", 0, 0));
    mock().checkExpectations();

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
}

TEST(CacheManager, SearchOnWholeFileFails_DiskErrorOnAttemptToSeekToBeginningOfIndexFile)
{
    mock("fs").strictOrder();

    // Create a cache manager instance
    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO, false);

    // Register callbacks with cache manager
    CacheManager::CACHE_MGR_HTTP_CALLBACKS cacheCallbacks = { NULL, notificationCallback, headerCallback, writeCallback };
    m_CacheManager->RegisterHttpCallbacks(&cacheCallbacks);

    // Test will be performing operations on index file, so add entries to it.
    addEntriesToTheIndexFile();

    // First read request will seek index file to the beginning.
    int64_t seek_position = 0;
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .withParameterOfType("int64_t", "offset", &seek_position )
        .withParameter("mode", CacheFileSystemAccessor::READ_ORIGIN_BEGIN);

    mock("fs").expectOneCall("read") // Fetch BLOCK_1.
        .withParameter("size", INDEX_READ_BUFFER_SIZE)
        .withParameter("file", m_testFileMap[VIDEO_INDEX]);

    // Entry was not found.
    //
    // We will try to search previous block. Algorithm will try to seek to the beginning of the previous block but it will be moved
    // to the beginning of the index file instead. This is because current block is actually the first block in this file.
    //
    // This time we will search entries from the end of BLOCK_1.
    int64_t backwards_seek = -256 * CACHE_INDEX_ENTRY_LENGTH;
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .withParameterOfType("int64_t", "offset", &backwards_seek )
        .withParameter("mode", CacheFileSystemAccessor::READ_ORIGIN_CUR)
        .andReturnValue(0);

    mock("fs").expectOneCall("read") // Fetch BLOCK_1.
        .withParameter("size", INDEX_READ_BUFFER_SIZE)
        .withParameter("file", m_testFileMap[VIDEO_INDEX]);

    // So far we searched BLOCK_1 twice. We will search it again, as our algorithm will perform a search on a whole file staring
    // from the beginning. This time we will search the whole block though.
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .withParameterOfType("int64_t", "offset", &seek_position )
        .withParameter("mode", CacheFileSystemAccessor::READ_ORIGIN_BEGIN)
        .andReturnValue(-204);

    // Expect disk error notification.
    mock().expectOneCall("notificationCallback")
        .withParameter("event", HTTP_API_ASYNC_EVENT_ERROR)
        .withParameter("status", HTTP_API_E_WRITE_ERROR);

    CHECK_FALSE(m_CacheManager->CacheRead("indexNeedsToBeALong-ishStringForTestMD5Implementation/not-there.mp4", 0, 0));
    mock().checkExpectations();

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
}

TEST(CacheManager, BackwardSearchFails_DiskErrorOnAttemptToReadPreviousBlock)
{
    mock("fs").strictOrder();

    // Create a cache manager instance
    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO, false);

    // Register callbacks with cache manager
    CacheManager::CACHE_MGR_HTTP_CALLBACKS cacheCallbacks = { NULL, notificationCallback, headerCallback, writeCallback };
    m_CacheManager->RegisterHttpCallbacks(&cacheCallbacks);

    // Test will be performing operations on index file, so add entries to it.
    addEntriesToTheIndexFile();

    // First read request will seek index file to the beginning.
    int64_t seek_position = 0;
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .withParameterOfType("int64_t", "offset", &seek_position )
        .withParameter("mode", CacheFileSystemAccessor::READ_ORIGIN_BEGIN);

    mock("fs").expectOneCall("read") // Fetch BLOCK_1.
        .withParameter("size", INDEX_READ_BUFFER_SIZE)
        .withParameter("file", m_testFileMap[VIDEO_INDEX]);

    // Entry was not found (it's within BLOCK_1, but not within initial search limit).
    //
    // We will try to search previous block. Algorithm will try to seek to the beginning of the previous block but it will be moved
    // to the beginning of the index file instead. This is because current block is actually the first block in this file.
    //
    // This time we will search entries from the end of BLOCK_1.
    int64_t backwards_seek = -256 * CACHE_INDEX_ENTRY_LENGTH;
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .withParameterOfType("int64_t", "offset", &backwards_seek )
        .withParameter("mode", CacheFileSystemAccessor::READ_ORIGIN_CUR)
        .andReturnValue(0);

    mock("fs").expectOneCall("read") // Fetch BLOCK_1.
        .withParameter("size", INDEX_READ_BUFFER_SIZE)
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .andReturnValue(-105);

    // Expect disk error notification.
    mock().expectOneCall("notificationCallback")
        .withParameter("event", HTTP_API_ASYNC_EVENT_ERROR)
        .withParameter("status", HTTP_API_E_WRITE_ERROR);

    CHECK_FALSE(m_CacheManager->CacheRead("indexNeedsToBeALong-ishStringForTestMD5Implementation120", 0, 0));
    mock().checkExpectations();

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
}

TEST(CacheManager, BackwardSearchFails_DiskErrorOnAttemptToSeekToBeginningOfPreviousBlock)
{
    mock("fs").strictOrder();

    // Create a cache manager instance
    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO, false);

    // Register callbacks with cache manager
    CacheManager::CACHE_MGR_HTTP_CALLBACKS cacheCallbacks = { NULL, notificationCallback, headerCallback, writeCallback };
    m_CacheManager->RegisterHttpCallbacks(&cacheCallbacks);

    // Test will be performing operations on index file, so add entries to it.
    addEntriesToTheIndexFile();

    // First read request will seek index file to the beginning.
    int64_t seek_position = 0;
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .withParameterOfType("int64_t", "offset", &seek_position )
        .withParameter("mode", CacheFileSystemAccessor::READ_ORIGIN_BEGIN);

    // Fetch BLOCK_1.
    mock("fs").expectOneCall("read")
        .withParameter("size", INDEX_READ_BUFFER_SIZE)
        .withParameter("file", m_testFileMap[VIDEO_INDEX]);

    // Entry was not found (it's within BLOCK_1, but not within initial search limit).
    //
    // We will try to search previous block. In order to do so we will try to seek
    // to the beginning of the previous block, but seek will fail.
    int64_t backwards_seek = -256 * CACHE_INDEX_ENTRY_LENGTH;
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .withParameterOfType("int64_t", "offset", &backwards_seek )
        .withParameter("mode", CacheFileSystemAccessor::READ_ORIGIN_CUR)
        .andReturnValue(-205);

    // Expect disk error notification.
    mock().expectOneCall("notificationCallback")
        .withParameter("event", HTTP_API_ASYNC_EVENT_ERROR)
        .withParameter("status", HTTP_API_E_WRITE_ERROR);

    CHECK_FALSE(m_CacheManager->CacheRead("indexNeedsToBeALong-ishStringForTestMD5Implementation120", 0, 0));
    mock().checkExpectations();

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
}

TEST(CacheManager, FirstCacheReadFails_DiskErrorOnAttemptToReadDataFromBeginningOfIndexFile)
{
    mock("fs").strictOrder();

    // Create a cache manager instance
    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO, false);

    // Register callbacks with cache manager
    CacheManager::CACHE_MGR_HTTP_CALLBACKS cacheCallbacks = { NULL, notificationCallback, headerCallback, writeCallback };
    m_CacheManager->RegisterHttpCallbacks(&cacheCallbacks);

    // Test will be performing operations on index file, so add entries to it.
    addEntriesToTheIndexFile();

    // First read request will seek index file to the beginning.
    int64_t seek_position = 0;
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .withParameterOfType("int64_t", "offset", &seek_position )
        .withParameter("mode", CacheFileSystemAccessor::READ_ORIGIN_BEGIN);

    // Fetching block of data fails.
    mock("fs").expectOneCall("read")
        .withParameter("size", INDEX_READ_BUFFER_SIZE)
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .andReturnValue(-106);

    // Expect disk error notification.
    mock().expectOneCall("notificationCallback")
        .withParameter("event", HTTP_API_ASYNC_EVENT_ERROR)
        .withParameter("status", HTTP_API_E_WRITE_ERROR);

    CHECK_FALSE(m_CacheManager->CacheRead("indexNeedsToBeALong-ishStringForTestMD5Implementation120", 0, 0));
    mock().checkExpectations();

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
}

TEST(CacheManager, FirstCacheReadFails_DiskErrorOnAttemptToSeekToBeginningOfIndexFile)
{
    mock("fs").strictOrder();

    // Create a cache manager instance
    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO, false);

    // Register callbacks with cache manager
    CacheManager::CACHE_MGR_HTTP_CALLBACKS cacheCallbacks = { NULL, notificationCallback, headerCallback, writeCallback };
    m_CacheManager->RegisterHttpCallbacks(&cacheCallbacks);

    // Test will be performing operations on index file, so add entries to it.
    addEntriesToTheIndexFile();

    // First read request will seek index file to the beginning.
    int64_t seek_position = 0;
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_testFileMap[VIDEO_INDEX])
        .withParameterOfType("int64_t", "offset", &seek_position )
        .withParameter("mode", CacheFileSystemAccessor::READ_ORIGIN_BEGIN)
        .andReturnValue(-206);

    // Expect disk error notification.
    mock().expectOneCall("notificationCallback")
        .withParameter("event", HTTP_API_ASYNC_EVENT_ERROR)
        .withParameter("status", HTTP_API_E_WRITE_ERROR);

    CHECK_FALSE(m_CacheManager->CacheRead("indexNeedsToBeALong-ishStringForTestMD5Implementation120", 0, 0));
    mock().checkExpectations();

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
}

TEST(CacheManager, FlushToDiskWithNoDataAddedToCacheEntry)
{
    porting::string index("something");

    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
    // Start a cache write
    m_CacheManager->StartCacheWrite(index, 0);

    {
        static int64_t expOffset = 0LL;
        mock("fs").expectOneCall("seek")
            .withParameter("file", m_testFileMap[VIDEO_DATA])
            .withParameterOfType("int64_t", "offset", &expOffset)
            .withParameter("mode", CacheFileSystemAccessor::WRITE_ORIGIN_END)
            .andReturnValue(-88);

        m_CacheManager->FlushToDisk();

        uint32_t open_error = m_CacheManager->fsAccessorDiskError();
        CHECK_EQUAL(open_error, 88);

        mock("fs").expectOneCall("seek")
            .withParameter("file", m_testFileMap[VIDEO_DATA])
            .withParameterOfType("int64_t", "offset", &expOffset)
            .withParameter("mode", CacheFileSystemAccessor::WRITE_ORIGIN_END);

        mock("fs").expectOneCall("seek")
            .withParameter("file", m_testFileMap[VIDEO_INDEX])
            .withParameterOfType("int64_t", "offset", &expOffset)
            .withParameter("mode", CacheFileSystemAccessor::WRITE_ORIGIN_END)
            .andReturnValue(-777);;

        m_CacheManager->FlushToDisk();

        open_error = m_CacheManager->fsAccessorDiskError();
        CHECK_EQUAL(777, open_error);
    }

    expectSeekToEndOnWriteAfterRead();
    // Call FlushToDisk
    m_CacheManager->FlushToDisk();

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
}

TEST(CacheManager, StoreRangeRequestOffsetInIndex)
{
    CircularBuffer::Allocation allocations1[2];
    uint32_t offset = 12345;
    porting::string frag1("Random test data");

    m_fsAccessor->setAlignmentInBytes(1);

    // Create a cache manager instance
    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);

    // Add index entries that contain a range offset
    porting::string url1 = "38000 Bitrate/6000000 19";
    m_CacheManager->StartCacheWrite(url1, offset);
    // Verify that the offset is stored in the cache index entry
    m_fsAccessor->addExpectedCacheIndexEntry(m_testFileMap[VIDEO_INDEX], url1, 0, frag1.size(), offset);

    // Write the data
    m_circularBuffer->store_content((const unsigned char *)frag1.c_str(), frag1.size(), allocations1);
    m_CacheManager->AddCacheEntry(allocations1[0]);
    // End cache write
    m_CacheManager->EndCacheWrite(CacheManager::WRITE_COMPLETE);
    m_circularBuffer->release_content(allocations1[0].m_data, allocations1[0].m_data_size);

    {
        mock().strictOrder();
        expectSeekToEndOnWriteAfterRead();
        // Expect data file to be written before index file is updated
        mock("fs").expectOneCall("write")
            .withParameter("size", frag1.size())
            .withParameter("buffer", allocations1[0].m_data)
            .withParameter("file", m_testFileMap[VIDEO_DATA]);

        mock("fs").expectOneCall("write")
            .withParameter("size", CACHE_INDEX_ENTRY_LENGTH)
            .withParameter("file", m_testFileMap[VIDEO_INDEX])
            .ignoreOtherParameters();
    }

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
 }

TEST(CacheManager, SupplyDataForRangeRequestMultipleFragmentAsset)
{
    // Seed cache with index entries containing no range offset (i.e. they
    // were not fetched using a ranged GET request).
    uint32_t fsAlignment = 1;

    porting::string url1("http://some.server/an/asset/file1.mp4");
    porting::string url2("http://some.server/an/asset/thisisfile2.mp4");
    porting::string url3("http://some.server/an/asset/herecomesfile3.mp4");

    m_fsAccessor->addCurrentCacheIndexEntry(m_testFileMap[VIDEO_INDEX], url1, 0, 1000);
    m_cachedUrls.push_back(url1);
    m_fsAccessor->addCurrentCacheIndexEntry(m_testFileMap[VIDEO_INDEX], url2, 1000, 500);
    m_cachedUrls.push_back(url2);
    m_fsAccessor->addCurrentCacheIndexEntry(m_testFileMap[VIDEO_INDEX], url3, 1500, 250);
    m_cachedUrls.push_back(url3);

    unsigned char fileContents1[1750];

    int fileSize = 0;
    porting::string data("This is some dummy data");
    while (fileSize <= 1750) {
        memcpy(&fileContents1[fileSize], data.c_str(), porting::min(data.size(), static_cast<size_t>(1750-fileSize)) );
        fileSize += data.size();
    }
    m_fsAccessor->setFileContents(m_testFileMap[VIDEO_DATA], fileContents1, sizeof(fileContents1));

    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO, false);

    // Register callbacks for the CacheManager instance to deliver data to.

    CacheManager::CACHE_MGR_HTTP_CALLBACKS cacheCallbacks;

    cacheCallbacks.notificationCallback = notificationCallback;
    cacheCallbacks.headerCallback = headerCallback;
    cacheCallbacks.writeCallback = writeCallback;

    m_CacheManager->RegisterHttpCallbacks(&cacheCallbacks);

    mock().strictOrder();

    // Make a ranged GET request at the start of one fragment
    expectIndexRead(FROM_START);

    CHECK_TRUE(m_CacheManager->CacheRead(url1, 0, 500));
    LONGS_EQUAL(1, SYSTEMITC_API_PostEvent_fake.call_count);

    // CacheManager will send a header callback;
    porting::string expectedHeader1("Content-Length:500");
    porting::string expectedHeader2("\r\n");
    mock().expectOneCall("headerCallback")
        .withStringParameter("ptr", expectedHeader1.c_str())
        .withParameter("size", expectedHeader1.size())
        .withParameter("nmemb", 1);
    mock().expectOneCall("headerCallback")
        .withStringParameter("ptr", expectedHeader2.c_str())
        .withParameter("size", expectedHeader2.size())
        .withParameter("nmemb", 1);
    // CacheManager will seek to the start of the fragment in the data file
    int64_t expOffset = 0LL;
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_testFileMap[VIDEO_DATA])
        .withParameterOfType("int64_t", "offset", &expOffset)
        .withParameter("mode", CacheFileSystemAccessor::READ_ORIGIN_BEGIN);

    expectDataDelivery(&fileContents1[0], 500, fsAlignment);

    mock().expectOneCall("notificationCallback")
        .withParameter("event", HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED)
        .withParameter("status", HTTP_API_E_OK);

    // Simulate worker thread calling in to CacheManager to deliver the data
    m_CacheManager->DeliverDataFromCache(m_xferId);

    // Make a ranged GET request part way through one fragment
    CHECK_TRUE(m_CacheManager->CacheRead(url2, 100, 200));
    LONGS_EQUAL(2, SYSTEMITC_API_PostEvent_fake.call_count);

    // CacheManager will send a header callback;
    expectedHeader1.assign("Content-Length:200");
    mock().expectOneCall("headerCallback")
        .withStringParameter("ptr", expectedHeader1.c_str())
        .withParameter("size", expectedHeader1.size())
        .withParameter("nmemb", 1);
    mock().expectOneCall("headerCallback")
        .withStringParameter("ptr", expectedHeader2.c_str())
        .withParameter("size", expectedHeader2.size())
        .withParameter("nmemb", 1);
    // CacheManager will seek to the offset within the fragment in the data file
    expOffset = 1100LL;
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_testFileMap[VIDEO_DATA])
        .withParameterOfType("int64_t", "offset", &expOffset)
        .withParameter("mode", CacheFileSystemAccessor::READ_ORIGIN_BEGIN);

    expectDataDelivery(&fileContents1[1100], 200, fsAlignment);

    mock().expectOneCall("notificationCallback")
        .withParameter("event", HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED)
        .withParameter("status", HTTP_API_E_OK);

    // Simulate worker thread calling in to CacheManager to deliver the data
    m_CacheManager->DeliverDataFromCache(m_xferId);

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);

}

TEST(CacheManager, SupplyDataForRangeRequestSingleFileAsset)
{
    // Seed cache with index entries containing a range offset (i.e. they
    // were fetched using a ranged GET request so are of a single file asset)
    uint32_t fsAlignment = 1;

    porting::string url1("http://some.server/an/asset/file1.mp4");
    porting::string url2("http://some.server/an/asset/thisisfile2.mp4");
    porting::string url3("http://some.server/an/asset/herecomesfile3.mp4");

    m_fsAccessor->addCurrentCacheIndexEntry(m_testFileMap[VIDEO_INDEX], url1, 0, 1000, 5000);
    m_cachedUrls.push_back(url1);
    m_fsAccessor->addCurrentCacheIndexEntry(m_testFileMap[VIDEO_INDEX], url2, 1000, 500, 5500);
    m_cachedUrls.push_back(url2);
    m_fsAccessor->addCurrentCacheIndexEntry(m_testFileMap[VIDEO_INDEX], url3, 1500, 250, 6000);
    m_cachedUrls.push_back(url3);

    unsigned char fileContents1[1750];

    int fileSize = 0;
    porting::string data("This is some dummy data");
    while (fileSize <= 1750) {
        memcpy(&fileContents1[fileSize], data.c_str(), porting::min(data.size(), static_cast<size_t>(1750-fileSize)) );
        fileSize += data.size();
    }
    m_fsAccessor->setFileContents(m_testFileMap[VIDEO_DATA], fileContents1, sizeof(fileContents1));

    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO, false);

    // Register callbacks for the CacheManager instance to deliver data to.

    CacheManager::CACHE_MGR_HTTP_CALLBACKS cacheCallbacks;

    cacheCallbacks.notificationCallback = notificationCallback;
    cacheCallbacks.headerCallback = headerCallback;
    cacheCallbacks.writeCallback = writeCallback;

    m_CacheManager->RegisterHttpCallbacks(&cacheCallbacks);

    mock().strictOrder();

    // Make a ranged GET request at the start of one fragment (not starting at
    // offset 0)
    expectIndexRead(FROM_START);

    CHECK_TRUE(m_CacheManager->CacheRead(url1, 5000, 500));
    LONGS_EQUAL(1, SYSTEMITC_API_PostEvent_fake.call_count);

    // CacheManager will send a header callback;
    porting::string expectedHeader1("Content-Length:500");
    porting::string expectedHeader2("\r\n");
    mock().expectOneCall("headerCallback")
        .withStringParameter("ptr", expectedHeader1.c_str())
        .withParameter("size", expectedHeader1.size())
        .withParameter("nmemb", 1);
    mock().expectOneCall("headerCallback")
        .withStringParameter("ptr", expectedHeader2.c_str())
        .withParameter("size", expectedHeader2.size())
        .withParameter("nmemb", 1);
    // CacheManager will seek to the start of the fragment in the data file
    int64_t expOffset = 0LL;
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_testFileMap[VIDEO_DATA])
        .withParameterOfType("int64_t", "offset", &expOffset)
        .withParameter("mode", CacheFileSystemAccessor::READ_ORIGIN_BEGIN);

    expectDataDelivery(&fileContents1[0], 500, fsAlignment);

    mock().expectOneCall("notificationCallback")
        .withParameter("event", HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED)
        .withParameter("status", HTTP_API_E_OK);

    // Simulate worker thread calling in to CacheManager to deliver the data
    m_CacheManager->DeliverDataFromCache(m_xferId);

    // Make a ranged GET request part way through one fragment (not starting at
    // offset 0)
    CHECK_TRUE(m_CacheManager->CacheRead(url2, 5700, 200));
    LONGS_EQUAL(2, SYSTEMITC_API_PostEvent_fake.call_count);

    // CacheManager will send a header callback;
    expectedHeader1.assign("Content-Length:200");
    mock().expectOneCall("headerCallback")
        .withStringParameter("ptr", expectedHeader1.c_str())
        .withParameter("size", expectedHeader1.size())
        .withParameter("nmemb", 1);
    mock().expectOneCall("headerCallback")
        .withStringParameter("ptr", expectedHeader2.c_str())
        .withParameter("size", expectedHeader2.size())
        .withParameter("nmemb", 1);
    // CacheManager will seek to the offset within the fragment in the data file
    expOffset = 1200LL;
    mock("fs").expectOneCall("seek")
        .withParameter("file", m_testFileMap[VIDEO_DATA])
        .withParameterOfType("int64_t", "offset", &expOffset)
        .withParameter("mode", CacheFileSystemAccessor::READ_ORIGIN_BEGIN);

    expectDataDelivery(&fileContents1[1200], 200, fsAlignment);

    mock().expectOneCall("notificationCallback")
        .withParameter("event", HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED)
        .withParameter("status", HTTP_API_E_OK);

    // Simulate worker thread calling in to CacheManager to deliver the data
    m_CacheManager->DeliverDataFromCache(m_xferId);

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);

}

// Test case to deliver dummy fragment data from cache during download.
TEST(CacheManager, deliverDummyDataForFragmentDuringDownload)
{
    porting::string index1("http://some.server/an/asset/file1.mp4");

    m_fsAccessor->addCurrentCacheIndexEntry(m_testFileMap[VIDEO_INDEX], index1, 0, 1000);
    m_cachedUrls.push_back(index1);

    // circular buffer size is less than actual fragment size.

    m_bufferSize = 500;

    uint32_t fsAlignment = 1;
    m_fsAccessor->setAlignmentInBytes(fsAlignment);

    unsigned char fileContents1[1000];

    int fileSize = 0;
    porting::string data("This is some dummy data");
    while (fileSize <= 1000) {
        memcpy(&fileContents1[fileSize], data.c_str(), porting::min(data.size(), static_cast<size_t>(1000-fileSize)) );
        fileSize += data.size();
    }
    m_fsAccessor->setFileContents(m_testFileMap[VIDEO_DATA], fileContents1, sizeof(fileContents1));

    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO, true);

    // Register callbacks for the CacheManager instance to deliver data to.

    CacheManager::CACHE_MGR_HTTP_CALLBACKS cacheCallbacks;

    cacheCallbacks.notificationCallback = notificationCallback;
    cacheCallbacks.headerCallback = headerCallback;
    cacheCallbacks.writeCallback = writeCallback;

    m_CacheManager->RegisterHttpCallbacks(&cacheCallbacks);

    mock().strictOrder();

    // CacheManager will check that the entry exists in the index file.
    expectIndexRead(FROM_START);

    CHECK_TRUE(m_CacheManager->CacheRead(index1, 0, 0));
    LONGS_EQUAL(1, SYSTEMITC_API_PostEvent_fake.call_count);

    // CacheManager will send a header callback;
    // expect http header Content-Length - 500 bytes instead of 1000 bytes.
    porting::string expectedHeader1("Content-Length:500");
    porting::string expectedHeader2("\r\n");
    mock().expectOneCall("headerCallback")
        .withStringParameter("ptr", expectedHeader1.c_str())
        .withParameter("size", expectedHeader1.size())
        .withParameter("nmemb", 1);
    mock().expectOneCall("headerCallback")
        .withStringParameter("ptr", expectedHeader2.c_str())
        .withParameter("size", expectedHeader2.size())
        .withParameter("nmemb", 1);
    // Expect only 500 bytes of data to be read during download.
    unsigned char dummyData[500] = {0};
    mock().expectOneCall("writeCallback")
        .withParameter("size", sizeof(dummyData))
        .withParameter("nmemb", 1)
        .withParameter("data", dummyData, sizeof(dummyData));
    // Expect an end of transfer notification at the end of transfer
    mock().expectOneCall("notificationCallback")
        .withParameter("event", HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED)
        .withParameter("status", HTTP_API_E_OK);

    // Simulate worker thread calling in to CacheManager to deliver the data
    m_CacheManager->DeliverDataFromCache(m_xferId);

    CHECK_EQUAL(0, HTTP_API_GetInfo_fake.call_count);

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
}

TEST(CacheManager, deliverDummyDataForFragmentDuringDownloadAndCircularBufferSizeGreaterThanFragmentSize)
{
    porting::string index1("http://some.server/an/asset/file1.mp4");

    m_fsAccessor->addCurrentCacheIndexEntry(m_testFileMap[VIDEO_INDEX], index1, 0, 250);
    m_cachedUrls.push_back(index1);

    // circular buffer size is greater than actual fragment size.

    m_bufferSize = 500;

    uint32_t fsAlignment = 1;
    m_fsAccessor->setAlignmentInBytes(fsAlignment);

    unsigned char fileContents1[250];

    int fileSize = 0;
    porting::string data("This is some dummy data");
    while (fileSize < 250) {
        memcpy(&fileContents1[fileSize], data.c_str(), porting::min(data.size(), static_cast<size_t>(250-fileSize)) );
        fileSize += data.size();
    }
    m_fsAccessor->setFileContents(m_testFileMap[VIDEO_DATA], fileContents1, sizeof(fileContents1));

    checkCreateExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO, true);

    // Register callbacks for the CacheManager instance to deliver data to.

    CacheManager::CACHE_MGR_HTTP_CALLBACKS cacheCallbacks;

    cacheCallbacks.notificationCallback = notificationCallback;
    cacheCallbacks.headerCallback = headerCallback;
    cacheCallbacks.writeCallback = writeCallback;

    m_CacheManager->RegisterHttpCallbacks(&cacheCallbacks);

    mock().strictOrder();

    // CacheManager will check that the entry exists in the index file.
    expectIndexRead(FROM_START);

    CHECK_TRUE(m_CacheManager->CacheRead(index1, 0, 0));
    LONGS_EQUAL(1, SYSTEMITC_API_PostEvent_fake.call_count);

    // CacheManager will send a header callback;
    // expect http header Content-Length - 250.
    porting::string expectedHeader1("Content-Length:250");
    porting::string expectedHeader2("\r\n");
    mock().expectOneCall("headerCallback")
        .withStringParameter("ptr", expectedHeader1.c_str())
        .withParameter("size", expectedHeader1.size())
        .withParameter("nmemb", 1);
    mock().expectOneCall("headerCallback")
        .withStringParameter("ptr", expectedHeader2.c_str())
        .withParameter("size", expectedHeader2.size())
        .withParameter("nmemb", 1);
    // Expect only 250 bytes of data to be read during download.
    unsigned char dummyData[250] = {0};
    mock().expectOneCall("writeCallback")
        .withParameter("size", sizeof(dummyData))
        .withParameter("nmemb", 1)
        .withParameter("data", dummyData, sizeof(dummyData));
    // Expect an end of transfer notification at the end of transfer
    mock().expectOneCall("notificationCallback")
        .withParameter("event", HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED)
        .withParameter("status", HTTP_API_E_OK);

    // Simulate worker thread calling in to CacheManager to deliver the data
    m_CacheManager->DeliverDataFromCache(m_xferId);

    CHECK_EQUAL(0, HTTP_API_GetInfo_fake.call_count);

    checkDestroyExpectationsForCacheOfStreamType(ABR_STREAM_VIDEO);
}

}  // namespace AbrWrapper

