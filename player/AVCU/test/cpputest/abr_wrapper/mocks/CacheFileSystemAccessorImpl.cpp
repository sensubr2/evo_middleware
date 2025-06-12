#include "CppUTestExt/MockSupport.h"
#include "CacheFileSystemAccessorImpl.hpp"

#include "systemutil_tbx.h"
#include "abr_wrapper_cache_manager.hpp"

extern "C"
{
#include "systemutil_ctx.h"
#include "systemutil_tbx_algo.h"

    uint32_t crcVals[10];
    int currentCRC;
    void * p_fsAccessorImpl;

    SYSTEM_STATUS SYSTEMUTIL_TBX_ALGO_ComputeCRC32(SYSTEMUTIL_CTX_Context ctx,
            SYSTEMUTIL_TBX_CRC32_Algo type,
            const uint8_t* data,
            uint32_t data_len,
            uint32_t* crc32)
    {


        *crc32 = static_cast<AbrWrapper::CacheFileSystemAccessorImpl*>(p_fsAccessorImpl)->getCRCForEntry(AbrWrapper::CacheFileSystemAccessorImpl::RawIndexEntry(data)) ;

        return SYSTEMUTIL_STATUS_OK;
    }

}

namespace AbrWrapper {

#define IS_ALIGNED(buffer)  (reinterpret_cast<intptr_t>(buffer) % m_alignment == 0)
#define ALIGN_DOWN(val)     (val - (val % m_alignment))
#define ALIGN_UP(val)       ( (val % m_alignment) ? ALIGN_DOWN(val) + m_alignment : val )

    CacheFileSystemAccessorImpl::CacheFileSystemAccessorImpl(porting::string pathToCacheFolder)
        : m_dummyCRC(0xBEEF)
          , m_indexFileHandle(NULL)
          , m_dataFileHandle(NULL)
          , m_crcEntry(0)
          , m_currentCacheIndexEntries(NULL)
          , m_currentDataFile(NULL)
          , m_alignment(4096)
          , m_currentCacheIndexSize(0)
    {
        p_fsAccessorImpl = this;
        currentCRC = 0;
    }

    CacheFileSystemAccessor::ACCESSOR_HANDLE CacheFileSystemAccessorImpl::open(porting::string filename, int *fs_error, ACCESS_MODE accessMode)
    {
        CacheFileSystemAccessor::ACCESSOR_HANDLE new_handle;
        new_handle = mock("fs").actualCall("open")
            .withParameter("filename", filename.c_str())
            .withParameter("accessMode", accessMode)
            .returnPointerValueOrDefault(NULL);

        /* if (new_handle == NULL) then need to return a non-zero error code */
        *fs_error = (new_handle == NULL) ? mock().getData("fs_open_error_code").getIntValue() : 0;

        return new_handle;
    }

    void CacheFileSystemAccessorImpl::close(ACCESSOR_HANDLE file)
    {
        mock("fs").actualCall("close")
            .withParameter("file", file);
    }

    int32_t CacheFileSystemAccessorImpl::write(ACCESSOR_HANDLE file, unsigned char * buffer, uint32_t size, bool isEOF)
    {
        uint32_t bytesWritten = (isEOF) ? size : ALIGN_DOWN(size);

        int return_val = mock("fs").actualCall("write")
                            .withParameter("file", file)
                            .withPointerParameter("buffer", buffer)
                            .withParameter("size", size)
                            .returnIntValueOrDefault((int)bytesWritten);

        if (return_val > 0)
        {
            if ((file == m_indexFileHandle) && (!m_expectedCacheIndexEntries.empty()))
            {
                MEMCMP_EQUAL(m_expectedCacheIndexEntries.front().data(), (const char *)buffer, 32);
                m_expectedCacheIndexEntries.pop_front();
            }

            if (m_fileData.find(file) == m_fileData.end()) {
                m_fileData[file].writeOffset = bytesWritten;
            } else {
                m_fileData[file].writeOffset += bytesWritten;
            }

            if (m_fileData[file].writeOffset > m_fileData[file].fileLength) {
                m_fileData[file].fileLength = m_fileData[file].writeOffset;
            }
        }
        return return_val;
    }

    uint32_t CacheFileSystemAccessorImpl::getAlignmentInBytes()
    {
        return mock("fs").actualCall("getAlignmentInBytes")
            .returnUnsignedIntValueOrDefault(m_alignment);
    }

    const char * CacheFileSystemAccessorImpl::getPathToCacheFolder()
    {
        mock("fs").actualCall("getPathToCacheFolder");

        return NULL;
    }

    uint64_t CacheFileSystemAccessorImpl::tell(ACCESSOR_HANDLE file)
    {
        mock("fs").actualCall("tell")
            .withParameter("file", file);

        if (m_fileData.find(file) == m_fileData.end()) {
            return 0;
        } else {
            return porting::max(m_fileData[file].writeOffset, m_fileData[file].readOffset);
        }
    }

    int CacheFileSystemAccessorImpl::seek(ACCESSOR_HANDLE file, int64_t offset, SEEK_MODE mode)
    {
        int64_t alignedDownOffset = ALIGN_DOWN(offset);
        int64_t alignedUpOffset = ALIGN_UP(offset);
        switch (mode) {
            // For read modes we just take the raw offset
            case READ_ORIGIN_BEGIN :
                m_fileData[file].readOffset = offset;
                break;
            case READ_ORIGIN_CUR :
                if ((offset < 0) && m_fileData[file].readOffset < abs(offset))
                {
                    m_fileData[file].readOffset = 0;
                }
                else
                {
                    m_fileData[file].readOffset += offset;
                }
                break;
            case READ_ORIGIN_END :
                CHECK_TRUE(offset <= 0);
                m_fileData[file].readOffset = m_fileData[file].fileLength + offset;
                break;
            case WRITE_ORIGIN_BEGIN :
                m_fileData[file].writeOffset = alignedUpOffset;
                break;
            case WRITE_ORIGIN_CUR :
                m_fileData[file].writeOffset += (offset > 0) ? alignedUpOffset : alignedDownOffset;
                break;
            case WRITE_ORIGIN_END :
                CHECK_TRUE(offset <= 0);
                m_fileData[file].writeOffset = ALIGN_UP(m_fileData[file].fileLength) + alignedDownOffset;
                break;
            default:

                break;
        }

        if (m_fileData[file].writeOffset > m_fileData[file].fileLength) {
            m_fileData[file].fileLength = m_fileData[file].writeOffset;
        }

        return mock("fs").actualCall("seek")
            .withParameter("file", file)
            .withParameterOfType("int64_t", "offset", &offset)
            .withParameter("mode", mode)
            .returnIntValueOrDefault(0);
    }

    // Form up an index entry for the given URL
    void CacheFileSystemAccessorImpl::addExpectedCacheIndexEntry(ACCESSOR_HANDLE file, porting::string url, uint64_t offset, uint32_t size, uint64_t rangeOffset)
    {
        m_expectedCacheIndexEntries.push_back(RawIndexEntry(url, offset, size, rangeOffset));

        // CRC will be added at end of data (32 bits)
        if (0 == getCRCForEntry(m_expectedCacheIndexEntries.back())) {
            m_dummyCRC = ((m_dummyCRC & 0x8000) >> 15) | (m_dummyCRC << 1);
            m_crcVals[m_expectedCacheIndexEntries.back()] = m_dummyCRC;
        }
        m_expectedCacheIndexEntries.back().setCRC(m_dummyCRC);

        m_indexFileHandle = file;
    }

    void CacheFileSystemAccessorImpl::addCurrentCacheIndexEntry(ACCESSOR_HANDLE file, porting::string url, uint64_t offset, uint32_t size, uint64_t rangeOffset)
    {
        RawIndexEntry newEntry(url, offset, size, rangeOffset);

        // CRC will be added at end of data (32 bits)
        if (0 == getCRCForEntry(newEntry)) {
            m_dummyCRC = ((m_dummyCRC & 0x8000) >> 15) | (m_dummyCRC << 1);
            m_crcVals[newEntry] = m_dummyCRC;
        }

        newEntry.setCRC(m_dummyCRC);

        m_currentCacheIndexEntries = reinterpret_cast<char *>(realloc(m_currentCacheIndexEntries, m_currentCacheIndexSize + newEntry.size()));
        memcpy(&m_currentCacheIndexEntries[m_currentCacheIndexSize], newEntry.data(), newEntry.size());
        m_currentCacheIndexSize += newEntry.size();

        m_indexFileHandle = file;
    }

    int32_t CacheFileSystemAccessorImpl::read(ACCESSOR_HANDLE file, unsigned char ** buffer, uint32_t requestSize, uint32_t bufferSize)
    {
        if (file == m_dataFileHandle) {
            // buffer has to be aligned to FS alignment constrainti for data read.
            CHECK_TRUE_TEXT(IS_ALIGNED(*buffer), "Buffer is not aligned to FS constraint for READ");
        }

        int32_t bytesRead = -1;

        if ((file == m_indexFileHandle) && (m_currentCacheIndexEntries)) {
            if (m_fileData[file].readOffset < m_currentCacheIndexSize ) {
                // Read size is the min of the requested size and the number of bytes left in the
                // index file
                bytesRead = porting::min(static_cast<uint64_t>(requestSize), m_currentCacheIndexSize - m_fileData[file].readOffset);
                memcpy(*buffer, &m_currentCacheIndexEntries[m_fileData[file].readOffset], bytesRead);
                m_fileData[file].readOffset += bytesRead;
            }
        } else if ((file != m_indexFileHandle) && (m_currentDataFile)) {
            // Data file reads are aligned;
            bytesRead = ALIGN_UP( (requestSize + (requestSize  % m_alignment)) );
            // Read is done from an aligned address in the data file
            memcpy(*buffer, &m_currentDataFile[ALIGN_DOWN(m_fileData[file].readOffset)], bytesRead);
            // If our current read point is not aligned we need to adjust the buffer pointer.
            *buffer += m_fileData[file].readOffset % m_alignment;
            m_fileData[file].readOffset = ALIGN_DOWN(m_fileData[file].readOffset) + bytesRead;
        }

        return mock("fs").actualCall("read")
            .withParameter("file", file)
            .withParameter("size", requestSize)
            .returnIntValueOrDefault(bytesRead);
    }

    void CacheFileSystemAccessorImpl::setFileContents(ACCESSOR_HANDLE file, unsigned char * data, size_t size, bool isDataFile)
    {
        if (isDataFile) {
            m_dataFileHandle = file;
            m_currentDataFile = data;
        }
        m_fileData[file].fileLength = size;
    }

    uint64_t CacheFileSystemAccessorImpl::get_size(ACCESSOR_HANDLE file)
    {
        mock("fs").actualCall("get_size")
            .withParameter("file", file);

        if (m_fileData.find(file) == m_fileData.end()) {
            return 0;
        } else {
            return m_fileData[file].fileLength;
        }
    }

    int CacheFileSystemAccessorImpl::truncate(ACCESSOR_HANDLE file, int64_t offset)
    {
        return mock("fs").actualCall("truncate")
            .withParameter("file", file)
            .withParameterOfType("int64_t", "offset", &offset)
            .returnIntValueOrDefault(0);
    }

    void CacheFileSystemAccessorImpl::setFileHandle(ACCESSOR_HANDLE handle, porting::string filename)
    {
        if ((filename.find("VideoIdx") != porting::string::npos) ||
            (filename.find("AudioIdx") != porting::string::npos) ||
            (filename.find("SubsIdx") != porting::string::npos))
        {
            m_indexFileHandle  = handle;
        }
    }
}
