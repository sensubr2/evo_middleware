#include "CppUTestExt/MockSupport.h"
#include "CacheFileSystemAccessorImpl.hpp"

#include "systemutil_tbx.h"
#include "abr_wrapper_cache_manager.hpp"

extern "C"
{
#include "systemutil_ctx.h"
#include "systemutil_tbx_algo.h"

}

    static char *hex2str(char *str, int str_len, uint8_t *hex, int hex_len)
    {
        char *pstr = str;
        for (int i = 0; i < hex_len; i++)
        {
            pstr += snprintf(pstr, str_len > (pstr - str) ? str_len - (pstr - str) : 0, "%02x", hex[i]);
        }
        return str;
    }

namespace AbrWrapper {

    CacheFileSystemAccessorImpl::CacheFileSystemAccessorImpl()
    {
    }

    CacheFileSystemAccessor::ACCESSOR_HANDLE CacheFileSystemAccessorImpl::open(std::string filename, int *fs_error, ACCESS_MODE accessMode)
    {
        *fs_error = 0;
        return mock("fs").actualCall("open")
            .withParameter("filename", filename.c_str())
            .withParameter("accessMode", accessMode)
            .returnPointerValueOrDefault(NULL);
    }

    void CacheFileSystemAccessorImpl::close(ACCESSOR_HANDLE file)
    {
        if (m_fileData.find(file) != m_fileData.end()) {
            m_fileData[file].readOffset = 0;
            m_fileData[file].writeOffset = 0;
        }

        mock("fs").actualCall("close")
            .withParameter("file", file);
    }

    int32_t CacheFileSystemAccessorImpl::write(ACCESSOR_HANDLE file, unsigned char * buffer, uint32_t size, bool isEOF)
    {
        uint32_t bytesWritten = size;

        if (m_fileData.find(file) == m_fileData.end()) {
            m_fileData[file].fileData = new unsigned char[bytesWritten];
            memcpy(m_fileData[file].fileData, buffer, bytesWritten);
            m_fileData[file].writeOffset = bytesWritten;
        } else {
            unsigned char * newContents = new unsigned char[m_fileData[file].fileLength + size];
            memcpy(newContents, m_fileData[file].fileData, m_fileData[file].fileLength);

            memcpy(&newContents[m_fileData[file].fileLength], buffer, bytesWritten);
            delete[] m_fileData[file].fileData;
            m_fileData[file].fileData = newContents;
            m_fileData[file].writeOffset += bytesWritten;
        }

        if (m_fileData[file].writeOffset > m_fileData[file].fileLength) {
            m_fileData[file].fileLength = m_fileData[file].writeOffset;
        }


        return mock("fs").actualCall("write")
            .withParameter("file", file)
            .withPointerParameter("buffer", buffer)
            .withParameter("size", size)
            .returnUnsignedIntValueOrDefault(bytesWritten);
    }

    uint32_t CacheFileSystemAccessorImpl::getAlignmentInBytes()
    {
        return mock("fs").actualCall("getAlignmentInBytes")
            .returnUnsignedIntValueOrDefault(1);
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
        switch (mode) {
            // For read modes we just take the raw offset
            case READ_ORIGIN_BEGIN :
                m_fileData[file].readOffset = offset;
                break;
            case READ_ORIGIN_CUR :
                m_fileData[file].readOffset += offset;
                break;
            case READ_ORIGIN_END :
                CHECK_TRUE(offset <= 0);
                m_fileData[file].readOffset = m_fileData[file].fileLength + offset;
                break;
            case WRITE_ORIGIN_BEGIN :
                m_fileData[file].writeOffset = offset;
                break;
            case WRITE_ORIGIN_CUR :
                m_fileData[file].writeOffset += offset;
                break;
            case WRITE_ORIGIN_END :
                CHECK_TRUE(offset <= 0);
                m_fileData[file].writeOffset = offset;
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

    int32_t CacheFileSystemAccessorImpl::read(ACCESSOR_HANDLE file, unsigned char ** buffer, uint32_t requestSize, uint32_t bufferSize)
    {
        int32_t bytesRead = -1;

        if (m_fileData[file].fileData) {
            bytesRead = porting::min(static_cast<uint64_t>(requestSize), m_fileData[file].fileLength - m_fileData[file].readOffset);
            memcpy(*buffer, &m_fileData[file].fileData[m_fileData[file].readOffset], bytesRead);
            m_fileData[file].readOffset += bytesRead;
        }

        return mock("fs").actualCall("read")
            .withParameter("file", file)
            .withParameter("size", requestSize)
            .returnIntValueOrDefault(bytesRead);
    }

    void CacheFileSystemAccessorImpl::setFileContents(ACCESSOR_HANDLE file, unsigned char * data, size_t size)
    {
        m_fileData[file].fileLength = size;
        if (m_fileData[file].fileData) {
            delete[] m_fileData[file].fileData;
        }
        m_fileData[file].fileData = new unsigned char[size];
        memcpy(m_fileData[file].fileData, data, size);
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

    bool CacheFileSystemAccessorImpl::remove(std::string filename)
    {
        return mock("fs").actualCall("remove")
            .withParameter("filename", filename.c_str())
            .returnBoolValueOrDefault(true);

    }

    void CacheFileSystemAccessorImpl::list_files(porting::string folder, porting::vector<porting::string> * files)
    {
        files->assign(m_fileList.begin(), m_fileList.end());

        mock("fs").actualCall("list_files")
            .withParameter("folder", folder.c_str());
    }

    void CacheFileSystemAccessorImpl::setFolderContents(std::vector<std::string> & files)
    {
        m_fileList.assign(files.begin(), files.end());
    }
}
